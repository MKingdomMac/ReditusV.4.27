param(
    [string]$EngineRoot = 'D:\Engines\UE_4.27',
    [switch]$ApplyOnly
)

$ErrorActionPreference = 'Stop'
$projectRoot = $PSScriptRoot
$project = Join-Path $projectRoot 'Chapter1Reditus.uproject'
$patch = Join-Path $projectRoot 'Reditus_Pause_Menu_UE427.patch'
$upgrade = Join-Path $projectRoot 'Reditus_Pause_Menu_UE427_UnityUpgrade.patch'
$compileFix = Join-Path $projectRoot 'Reditus_Pause_Menu_UE427_CompileFix.patch'
$editorFix = Join-Path $projectRoot 'Reditus_Pause_Menu_UE427_EditorSyntaxFix.patch'
$overdriveHookFix = Join-Path $projectRoot 'Reditus_Pause_Menu_UE427_OverdriveHookFix.patch'
$overdriveArrayFix = Join-Path $projectRoot 'Reditus_Pause_Menu_UE427_OverdriveArrayFix.patch'
$reinstancingFix = Join-Path $projectRoot 'Reditus_Pause_Menu_UE427_ReinstancingFix.patch'
$characterCardFix = Join-Path $projectRoot 'Reditus_Pause_Menu_UE427_CharacterCardFix.patch'
$reserveRoster = Join-Path $projectRoot 'Reditus_Pause_Menu_UE427_ReserveRosterUpgrade.patch'
$reserveRosterCompileFix = Join-Path $projectRoot 'Reditus_Pause_Menu_UE427_ReserveRosterCompileFix.patch'
$partyWiringFix = Join-Path $projectRoot 'Reditus_Pause_Menu_UE427_PartyWiringFix.patch'
$partyControlsFix = Join-Path $projectRoot 'Reditus_Pause_Menu_UE427_PartyControlsFix.patch'
$reserveSwapFix = Join-Path $projectRoot 'Reditus_Pause_Menu_UE427_ReserveSwapFix.patch'
$reserveSwapAfterSlot = Join-Path $projectRoot 'Reditus_Pause_Menu_UE427_ReserveSwapFix_AfterSlotRename.patch'
$battleReserveFix = Join-Path $projectRoot 'Reditus_Pause_Menu_UE427_BattleReserveFix.patch'
$battleHudReserveFix = Join-Path $projectRoot 'Reditus_BattleHUD_ReservePicker_UE427.patch'
$battleHudReserveListFix = Join-Path $projectRoot 'Reditus_BattleHUD_ReserveList_UE427.patch'
$upgradePatches = @($upgrade, $compileFix, $editorFix, $overdriveHookFix, $overdriveArrayFix, $reinstancingFix, $characterCardFix, $reserveRoster, $reserveRosterCompileFix, $partyWiringFix, $partyControlsFix, $reserveSwapFix, $reserveSwapAfterSlot, $battleReserveFix)
$focusShotPatch = Join-Path $projectRoot 'Reditus_Focus_Shot_UE427_UnityFix.patch'
$focusShotSource = Join-Path $projectRoot 'Source\Chapter1Reditus\FocusShot\ReditusFocusShotSession.cpp'
$skin = Join-Path $projectRoot 'Source\Chapter1Reditus\UI\ReditusBattleHUDSkin.h'
$hudPolicy = Join-Path $projectRoot 'Source\Chapter1Reditus\UI\ReditusBattleHUDPolicy.h'
$editorPlugin = Join-Path $projectRoot 'Plugins\ReditusTableBuffs\Source\ReditusTableBuffsEditor\ReditusTableBuffsEditor.Build.cs'
$build = Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'

foreach ($file in (@($project, $patch, $focusShotPatch, $battleHudReserveFix, $battleHudReserveListFix) + $upgradePatches)) {
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) {
        throw "Missing $file. Extract the whole ZIP beside Chapter1Reditus.uproject."
    }
}
foreach ($file in @($skin, $hudPolicy, $editorPlugin)) {
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) {
        throw "Missing $file. Apply this update to the checkout with the native Battle HUD and ReditusTableBuffs."
    }
}
if (!$ApplyOnly -and !(Test-Path -LiteralPath $build -PathType Leaf)) {
    throw "Build.bat is missing at $build. Specify your UE 4.27 folder with -EngineRoot."
}
if (!(Get-Command git -ErrorAction SilentlyContinue)) {
    throw 'Git must be available in this PowerShell session.'
}

function Test-SourcePatch([string]$PatchPath, [switch]$Reverse) {
    $savedPreference = $ErrorActionPreference
    try {
        $ErrorActionPreference = 'Continue'
        $arguments = @('apply', '--ignore-space-change', '--check')
        if ($Reverse) { $arguments += '--reverse' }
        git @arguments $PatchPath 2>$null | Out-Null
        return ($LASTEXITCODE -eq 0)
    }
    finally {
        $ErrorActionPreference = $savedPreference
    }
}

Push-Location -LiteralPath $projectRoot
try {
    $pendingPatches = @()
    if (!(Test-SourcePatch $patch -Reverse)) {
        $sourcePatch = $patch
        foreach ($upgradePatch in $upgradePatches) {
            if (Test-SourcePatch $upgradePatch) {
                $sourcePatch = $upgradePatch
                break
            }
        }
        $pendingPatches += $sourcePatch
    }
    if ((Test-Path -LiteralPath $focusShotSource -PathType Leaf) -and
        (Select-String -LiteralPath $focusShotSource -Pattern '^\s*const\s+FLinearColor\s+Ink\b' -CaseSensitive -Quiet)) {
        $pendingPatches += $focusShotPatch
    }
    if (!(Test-SourcePatch $battleHudReserveFix -Reverse)) {
        if (Test-SourcePatch $battleHudReserveListFix) {
            $pendingPatches += $battleHudReserveListFix
        } else {
            $pendingPatches += $battleHudReserveFix
        }
    }
    if ($pendingPatches.Count -gt 0) {
        git apply --ignore-space-change --check @pendingPatches
        if ($LASTEXITCODE -ne 0) {
            throw 'The source check failed. See the file listed above.'
        }
        git apply --ignore-space-change @pendingPatches
        if ($LASTEXITCODE -ne 0) {
            throw 'Git could not apply the source updates.'
        }
    }
    if ($ApplyOnly) {
        if ($pendingPatches.Count -eq 0) {
            Write-Host 'The source files are already up to date.'
        } elseif ($pendingPatches.Count -eq 1 -and $pendingPatches[0] -eq $battleHudReserveListFix) {
            Write-Host 'Battle HUD reserve list ready. Stop Play and compile with Live Coding (Ctrl+Alt+F11) in Unreal.'
        } else {
            Write-Host 'Source updates ready. Open Chapter1Reditus.sln and build Chapter1Reditus with Development Editor | Win64.'
        }
        return
    }
    $logDirectory = Join-Path $projectRoot 'Saved\Logs'
    [void][System.IO.Directory]::CreateDirectory($logDirectory)
    $buildLog = Join-Path $logDirectory 'Reditus_Pause_Menu_Build.log'
    & $build Chapter1ReditusEditor Win64 Development "-Project=$project" -WaitMutex "-Log=$buildLog"
    if ($LASTEXITCODE -ne 0) {
        throw "The Unreal build returned $LASTEXITCODE. See the full build output in $buildLog."
    }
}
finally {
    Pop-Location
}

Write-Host 'Build finished. Reopen Unreal and run Reditus.InstallPauseMenu in the Output Log with Play stopped.'
Write-Host 'Choose Save All after the install command reports success.'
