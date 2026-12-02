// Keep the existing player-unit events editable; repair only the inspected wires.
namespace ReditusBlueprintRepair
{
    void RepairConfusionTurns()
    {
        if (!GEditor || GEditor->PlayWorld)
        {
            UE_LOG(LogReditusBlueprintRepair, Error, TEXT("Stop Play before running Reditus.RepairConfusionTurns."));
            return;
        }
        UBlueprint* Player=Load(TEXT("Units/PlayerUnits/BP_PlayerUnitBase.BP_PlayerUnitBase"));
        UBlueprint* Controller=Load(TEXT("Battle/BP_BattleController.BP_BattleController"));
        UEdGraphNode* Sequence=EventNode(Player,TEXT("B893DA224120A771FC07ACAB5129B3E5"));
        UEdGraphNode* OverdriveBranch=EventNode(Player,TEXT("9A2A3C1842F0F014CA74EAAC782F6F39"));
        UEdGraphNode* Guard=Find(Controller,TEXT("PickNextAtbCommandUnit"),TEXT("E5D6143542F9D06F83F7BFBE03AEC7DB"));
        UEdGraphNode* Unit=Find(Controller,TEXT("PickNextAtbCommandUnit"),TEXT("5FA439B44579E5C9310B4EBF463E39A7"));
        UEdGraphNode* Clock=Find(Controller,TEXT("PickNextAtbCommandUnit"),TEXT("5904477741258BDAAF54C1BAF7E4F78A"));
        UEdGraphPin* Duplicate=Pin(Sequence,TEXT("then_1"));
        UEdGraphPin* Condition=Pin(Guard,TEXT("Condition"));
        UEdGraphPin* ClockValue=Pin(Clock,TEXT("ReditusATB"));
        UEdGraphPin* UnitValue=Pin(Unit,TEXT("AsBP Player Unit Base"));
        UClass* ClockClass=ClockValue ? Cast<UClass>(ClockValue->PinType.PinSubCategoryObject.Get()) : nullptr;
        UFunction* CanCommand=ClockClass ? ClockClass->FindFunctionByName(TEXT("CanIssueCommands")) : nullptr;
        if (!Player || !Controller || !Duplicate || !Condition || !UnitValue || !CanCommand ||
            !Pin(Sequence,TEXT("then_0")) || Pin(Sequence,TEXT("then_0"))->LinkedTo.Num()!=1 ||
            (Duplicate->LinkedTo.Num()!=0 && Out(Duplicate)!=Pin(OverdriveBranch,TEXT("execute"))))
        {
            UE_LOG(LogReditusBlueprintRepair, Error, TEXT("Confusion graphs do not match the inspected wires. No edits made."));
            return;
        }
        UEdGraphNode* Existing=Owner(Source(Condition));
        const bool bGuardFixed=Calls(Existing,TEXT("CanIssueCommands")) &&
            Source(Pin(Existing,TEXT("self")))==ClockValue && Source(Pin(Existing,TEXT("Unit")))==UnitValue;
        if (!bGuardFixed && !Calls(Existing,TEXT("Greater_IntInt")))
        {
            UE_LOG(LogReditusBlueprintRepair, Error, TEXT("Command picker condition changed. No edits made."));
            return;
        }
        if (bGuardFixed && Duplicate->LinkedTo.Num()==0)
        {
            UE_LOG(LogReditusBlueprintRepair, Display, TEXT("Confusion turn repair already applied; no assets changed."));
            return;
        }
        const FString Backup=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("ReditusBlueprintRepair/ConfusionGraphs"),
            FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
        if (!IFileManager::Get().MakeDirectory(*Backup,true)) return;
        for (UBlueprint* Blueprint:{Player,Controller})
        {
            const FString Filename=FPackageName::LongPackageNameToFilename(Blueprint->GetOutermost()->GetName(),FPackageName::GetAssetPackageExtension());
            if (IFileManager::Get().Copy(*FPaths::Combine(Backup,FPaths::GetCleanFilename(Filename)),*Filename,false)!=COPY_OK)
            {
                UE_LOG(LogReditusBlueprintRepair, Error, TEXT("Could not back up %s. No edits made."),*Filename);
                return;
            }
        }
        bool Success=true;
        {
            const FScopedTransaction Transaction(NSLOCTEXT("ReditusBlueprintRepair","ConfusionTurns","Repair Confusion automatic turns"));
            Player->Modify(); Controller->Modify();
            if (Duplicate->LinkedTo.Num()) Unlink(Duplicate,Pin(OverdriveBranch,TEXT("execute")));
            if (!bGuardFixed)
            {
                UK2Node_CallFunction* Check=Call(Guard->GetGraph(),CanCommand,Guard->NodePosX-300,Guard->NodePosY+160);
                Success=Check && Link(ClockValue,Pin(Check,TEXT("self"))) && Link(UnitValue,Pin(Check,TEXT("Unit"))) &&
                    Link(Pin(Check,TEXT("ReturnValue")),Condition);
            }
            FBlueprintEditorUtils::MarkBlueprintAsModified(Player);
            FBlueprintEditorUtils::MarkBlueprintAsModified(Controller);
            Success=Success && Compile(Player) && Compile(Controller);
        }
        if (!Success)
        {
            GEditor->UndoTransaction(false);
            UE_LOG(LogReditusBlueprintRepair, Error, TEXT("Confusion repair failed; no assets saved. Backup: %s"),*Backup);
            return;
        }
        if (!UEditorLoadingAndSavingUtils::SavePackages({Player->GetOutermost(),Controller->GetOutermost()},true))
        {
            UE_LOG(LogReditusBlueprintRepair, Error, TEXT("Could not save both Confusion assets. Backup: %s"),*Backup);
            return;
        }
        UE_LOG(LogReditusBlueprintRepair, Display,
            TEXT("Confusion turns compiled and saved: command picker checks live eligibility; ConfusedUseSkill launches one skill. Backup: %s"),*Backup);
    }

    static FAutoConsoleCommand ConfusionTurnsCommand(TEXT("Reditus.RepairConfusionTurns"),
        TEXT("Back up, repair, compile and save the inspected Confusion execution and command-ownership wires."),
        FConsoleCommandDelegate::CreateStatic(&RepairConfusionTurns),ECVF_Default);
}
