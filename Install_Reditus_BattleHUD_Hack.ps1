param([switch]$ApplyOnly)

$ErrorActionPreference = 'Stop'
$projectRoot = $PSScriptRoot
$project = Join-Path $projectRoot 'Chapter1Reditus.uproject'
$hudPatches = @(
    (Join-Path $projectRoot 'Reditus_BattleHUD_Hack_Portrait_UE427.patch')
    (Join-Path $projectRoot 'Reditus_BattleHUD_Hack_Cleanup_UE427.patch')
    (Join-Path $projectRoot 'Reditus_BattleHUD_Hack_Runtime_UE427.patch')
    (Join-Path $projectRoot 'Reditus_BattleHUD_Hack_Negotiation_UE427.patch')
    (Join-Path $projectRoot 'Reditus_BattleHUD_Hack_Negotiation_Mastery_UE427.patch')
    (Join-Path $projectRoot 'Reditus_BattleHUD_Hack_UE427.patch')
    (Join-Path $projectRoot 'Reditus_BattleHUD_Hack_Mastery_UE427.patch')
)
$clockPatches = @(Get-ChildItem -LiteralPath $projectRoot -Filter 'Reditus_ATB_Hack_*_UE427.patch' -File | Sort-Object Name)

if (!(Test-Path -LiteralPath $project -PathType Leaf) -or ($hudPatches | Where-Object { !(Test-Path -LiteralPath $_ -PathType Leaf) }) -or $clockPatches.Count -eq 0) {
    throw 'Extract the entire Hack ZIP beside Chapter1Reditus.uproject.'
}
if (!(Get-Command git -ErrorAction SilentlyContinue)) {
    throw 'Git must be available in this PowerShell window.'
}

function Test-SourcePatch([string]$Path, [switch]$Reverse) {
    $previous = $ErrorActionPreference
    try {
        $ErrorActionPreference = 'Continue'
        $arguments = @('apply', '--ignore-space-change', '--check')
        if ($Reverse) { $arguments += '--reverse' }
        git @arguments $Path 2>$null | Out-Null
        return ($LASTEXITCODE -eq 0)
    }
    finally {
        $ErrorActionPreference = $previous
    }
}

Push-Location -LiteralPath $projectRoot
try {
    $pending = @()
    $hudUpdated = $false
    $hudPatch = $null
    foreach ($candidate in $hudPatches) {
        if (Test-SourcePatch $candidate -Reverse) {
            $hudUpdated = $true
            break
        }
        if (!$hudPatch -and (Test-SourcePatch $candidate)) {
            $hudPatch = $candidate
        }
    }
    if (!$hudUpdated) {
        if (!$hudPatch) {
            throw 'The HUD source differs from the supported version with the working ATB Reserve list. Send the current ReditusBattleHUDPresenterComponent.cpp and ReditusBattleHUDWidget.cpp.'
        }
        $pending += $hudPatch
    }

    $clockUpdated = $false
    $clockPatch = $null
    foreach ($candidate in $clockPatches) {
        if (Test-SourcePatch $candidate.FullName -Reverse) {
            $clockUpdated = $true
            break
        }
        if (!$clockPatch -and (Test-SourcePatch $candidate.FullName)) {
            $clockPatch = $candidate.FullName
        }
    }
    if (!$clockUpdated) {
        if (!$clockPatch) {
            throw 'The ATB source differs from the included versions. Send the current ReditusATBComponent.cpp.'
        }
        $pending += $clockPatch
    }

    if ($pending.Count -eq 0) {
        Write-Host 'The lower-left Hack speaker portrait source is already applied.'
        return
    }

    git apply --ignore-space-change --check @pending
    if ($LASTEXITCODE -ne 0) { throw 'The Hack update failed its source check.' }
    git apply --ignore-space-change @pending
    if ($LASTEXITCODE -ne 0) { throw 'Git could not apply the Hack source update.' }
    Write-Host 'Hack speaker portrait update applied. Stop Play and press Ctrl+Alt+F11 in Unreal to compile with Live Coding.'
    Write-Host 'Start a fresh battle. Output Log should show Hack negotiation v3 loaded. Recruitment cleanup runs after exploration resumes.'
}
finally {
    Pop-Location
}
