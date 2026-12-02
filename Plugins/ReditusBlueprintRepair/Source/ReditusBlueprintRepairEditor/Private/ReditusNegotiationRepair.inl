// One-time editor repair. Negotiation rules remain in DemoDialogueWidget.
namespace ReditusBlueprintRepair
{
    void RepairNegotiation()
    {
        if (!GEditor || GEditor->PlayWorld)
        {
            UE_LOG(LogReditusBlueprintRepair, Error, TEXT("Stop Play before running Reditus.RepairNegotiation."));
            return;
        }
        auto* Dialogue = LoadObject<UBlueprint>(nullptr, TEXT("/DialoguePlugin/UI/DemoDialogueWidget.DemoDialogueWidget"));
        auto* Controller = Load(TEXT("Controllers/BP_JRPGPlayerController.BP_JRPGPlayerController"));
        auto* Items = LoadObject<UDataTable>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_UsableItems.DT_UsableItems"));
        UObject* Defaults = Controller && Controller->GeneratedClass ? Controller->GeneratedClass->GetDefaultObject() : nullptr;
        auto* ItemsProperty = Defaults ? FindFProperty<FArrayProperty>(Defaults->GetClass(), TEXT("Negotiation Items")) : nullptr;
        auto* ItemName = ItemsProperty ? CastField<FNameProperty>(ItemsProperty->Inner) : nullptr;
        FTextProperty* DisplayName = nullptr;
        if (Items && Items->RowStruct)
            for (TFieldIterator<FTextProperty> It(Items->RowStruct); It; ++It)
                if (It->GetName().StartsWith(TEXT("DisplayName_"))) { DisplayName = *It; break; }
        if (!Dialogue || !Defaults || !ItemName || !DisplayName)
        {
            UE_LOG(LogReditusBlueprintRepair, Error, TEXT("Negotiation assets/properties do not match the inspected project. No edits were made."));
            return;
        }
        const auto Usable = [Items, DisplayName](FName ID)
        {
            const auto* Row = Items->GetRowMap().Find(ID);
            return !ID.IsNone() && Row && !DisplayName->GetPropertyValue_InContainer(*Row).ToString().TrimStartAndEnd().IsEmpty();
        };
        FScriptArrayHelper ExistingItems(ItemsProperty, ItemsProperty->ContainerPtrToValuePtr<void>(Defaults));
        TArray<FName> OriginalItems, ValidItems;
        for (int32 Index = 0; Index < ExistingItems.Num(); ++Index)
        {
            const FName ID = ItemName->GetPropertyValue(ExistingItems.GetRawPtr(Index));
            OriginalItems.Add(ID);
            // Preserve authored order, duplicates/weights and every valid choice.
            if (Usable(ID)) ValidItems.Add(ID);
        }
        if (ValidItems.Num() == 0)
        {
            // The inspected defaults contain twelve None entries. Restore the
            // twelve ordinary usable rows; WaypointItem is not in this seed list.
            const TCHAR* SeedItems[] = { TEXT("AdvancedMedkit"), TEXT("Antidote"), TEXT("Decimator"),
                TEXT("EchoScreen"), TEXT("EmpGrenades"), TEXT("Ether"), TEXT("KwehMeat"), TEXT("Maal"),
                TEXT("Medkit"), TEXT("PheonixDown"), TEXT("Shuriken"), TEXT("Tent") };
            for (const TCHAR* ID : SeedItems)
                if (Usable(FName(ID))) ValidItems.Add(FName(ID));
        }
        if (ValidItems.Num() == 0)
        {
            UE_LOG(LogReditusBlueprintRepair, Error, TEXT("No named usable item rows are available. No edits were made."));
            return;
        }

        auto* Found = Find<UK2Node_IfThenElse>(Dialogue, TEXT("Get_demand"), TEXT("D6599AA14FB362036DFC0496763433C4"));
        auto* GoldDemand = Find<UK2Node_VariableSet>(Dialogue, TEXT("Get_demand"), TEXT("BA49958844E9A2C3AC0EEB8701601A31"));
        auto* ItemDemand = Find<UK2Node_VariableSet>(Dialogue, TEXT("Get_demand"), TEXT("B551F6EC4D1E3E9443523BB0C79E73CA"));
        auto* ItemText = Find(Dialogue, TEXT("Get_demand"), TEXT("07CD466E4ADC9EDEE21686A14F43AC1A"));
        const TCHAR* StoreGuids[] = { TEXT("DEE3291540B6F8025EC2019DC6D02897"),
            TEXT("DA9EF40E484F2D8587CBBE8743D2A762"), TEXT("C567F3FD401F8249107E8C9FB56A96E3") };
        const TCHAR* StringGuids[] = { TEXT("EDAF32494F11BECB1341AD88AA9505E0"),
            TEXT("849C66C24B2554B374B1638D283CC65F"), TEXT("32393CE344DC83E7ECF6C89968FAAE68") };
        const TCHAR* Variables[] = { TEXT("RequestedGold"), TEXT("RequestedHealth"), TEXT("RequestedMP") };
        TArray<TPair<UEdGraphPin*, UEdGraphPin*>> AmountLinks;
        for (int32 Index = 0; Index < 3; ++Index)
        {
            auto* Store = Find<UK2Node_VariableSet>(Dialogue, TEXT("Get_demand"), StoreGuids[Index]);
            auto* String = Find(Dialogue, TEXT("Get_demand"), StringGuids[Index]);
            if (!Store || Store->VariableReference.GetMemberName() != FName(Variables[Index]) ||
                !Pin(Store, TEXT("Output_Get")) || !Calls(String, TEXT("Conv_IntToString")) || !Pin(String, TEXT("InInt")))
            {
                UE_LOG(LogReditusBlueprintRepair, Error, TEXT("Get_demand amount nodes changed. No edits were made."));
                return;
            }
            AmountLinks.Emplace(Pin(Store, TEXT("Output_Get")), Pin(String, TEXT("InInt")));
        }
        UEdGraph* Graph = Found ? Found->GetGraph() : nullptr;
        const FString GuardComment(TEXT("Reditus negotiation: empty item name uses the existing gold demand"));
        UK2Node_IfThenElse* NameGuard = nullptr;
        if (Graph)
            for (UEdGraphNode* Node : Graph->Nodes)
                if (Node && Node->NodeComment == GuardComment) NameGuard = Cast<UK2Node_IfThenElse>(Node);
        auto* GoldIn = Pin(GoldDemand, TEXT("execute"));
        auto* ItemIn = Pin(ItemDemand, TEXT("execute"));
        auto* FoundThen = Pin(Found, TEXT("then"));
        auto* FoundElse = Pin(Found, TEXT("else"));
        auto* NameText = Source(Pin(ItemText, TEXT("InText")));
        if (!Graph || !GoldIn || !ItemIn || !FoundThen || !FoundElse || !NameText ||
            (Out(FoundThen) != ItemIn && (!NameGuard || Out(FoundThen) != Pin(NameGuard, TEXT("execute")))) ||
            (FoundElse->LinkedTo.Num() > 0 && Out(FoundElse) != GoldIn))
        {
            UE_LOG(LogReditusBlueprintRepair, Error, TEXT("Get_demand item branch changed. No edits were made."));
            return;
        }
        const bool DefaultsChanged = OriginalItems != ValidItems;
        bool GraphChanged = !NameGuard || Out(FoundElse) != GoldIn;
        for (const auto& Pair : AmountLinks) GraphChanged |= Source(Pair.Value) != Pair.Key;
        if (!DefaultsChanged && !GraphChanged)
        {
            UE_LOG(LogReditusBlueprintRepair, Display, TEXT("Negotiation repair already applied; no assets changed."));
            return;
        }

        const FString Backup = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("ReditusBlueprintRepair/Negotiation"),
            FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
        if (!IFileManager::Get().MakeDirectory(*Backup, true)) return;
        for (UBlueprint* Blueprint : { Dialogue, Controller })
        {
            const FString Filename = FPackageName::LongPackageNameToFilename(Blueprint->GetOutermost()->GetName(),
                FPackageName::GetAssetPackageExtension());
            if (IFileManager::Get().Copy(*FPaths::Combine(Backup, FPaths::GetCleanFilename(Filename)), *Filename, false) != COPY_OK)
            {
                UE_LOG(LogReditusBlueprintRepair, Error, TEXT("Could not back up %s. No edits were made."), *Filename);
                return;
            }
        }
        bool Success = false;
        {
            const FScopedTransaction Transaction(NSLOCTEXT("ReditusBlueprintRepair", "RepairNegotiation", "Repair negotiation demands"));
            Dialogue->Modify(); Controller->Modify(); Defaults->Modify();
            if (!NameGuard)
            {
                auto* Empty = Call(Graph, UKismetTextLibrary::StaticClass()->FindFunctionByName(TEXT("TextIsEmpty")),
                    Found->NodePosX + 256, Found->NodePosY + 192);
                NameGuard = AddNode<UK2Node_IfThenElse>(Graph, Found->NodePosX + 512, Found->NodePosY,
                    [&GuardComment](UK2Node_IfThenElse* Node)
                    { Node->NodeComment = GuardComment; Node->bCommentBubbleVisible = true; });
                Success = Link(NameText, Pin(Empty, TEXT("InText"))) &&
                    Link(Pin(Empty, TEXT("ReturnValue")), Pin(NameGuard, TEXT("Condition"))) &&
                    Link(Pin(NameGuard, TEXT("then")), GoldIn) && Link(Pin(NameGuard, TEXT("else")), ItemIn) &&
                    Link(FoundThen, Pin(NameGuard, TEXT("execute")));
            }
            else Success = true;
            Success = Success && Link(FoundElse, GoldIn);
            for (const auto& Pair : AmountLinks) Success = Success && Link(Pair.Key, Pair.Value);
            if (Success && DefaultsChanged)
            {
                ExistingItems.Resize(ValidItems.Num());
                for (int32 Index = 0; Index < ValidItems.Num(); ++Index)
                    ItemName->SetPropertyValue(ExistingItems.GetRawPtr(Index), ValidItems[Index]);
                FString DefaultValue;
                ItemsProperty->ExportText_InContainer(0, DefaultValue, Defaults, nullptr, Defaults, PPF_None);
                for (FBPVariableDescription& Variable : Controller->NewVariables)
                    if (Variable.VarName == ItemsProperty->GetFName()) Variable.DefaultValue = DefaultValue;
            }
            if (Success)
            {
                if (DefaultsChanged) FBlueprintEditorUtils::MarkBlueprintAsModified(Controller);
                FBlueprintEditorUtils::MarkBlueprintAsModified(Dialogue);
                Success = Compile(Controller) && Compile(Dialogue);
            }
        }
        if (!Success)
        {
            const bool Undone = GEditor->UndoTransaction(false);
            UE_LOG(LogReditusBlueprintRepair, Error, TEXT("Negotiation repair/compile failed; no assets saved. Undo=%d. Backup: %s"), Undone, *Backup);
            return;
        }
        if (!UEditorLoadingAndSavingUtils::SavePackages({ Controller->GetOutermost(), Dialogue->GetOutermost() }, true))
        {
            UE_LOG(LogReditusBlueprintRepair, Error, TEXT("Could not save both negotiation assets. Backup: %s"), *Backup);
            return;
        }
        UE_LOG(LogReditusBlueprintRepair, Display,
            TEXT("Negotiation repair compiled and saved: %d valid item IDs, missing/empty item fallback, stored gold/HP/MP labels. Backup: %s"),
            ValidItems.Num(), *Backup);
    }

    // A newly added static registration can be initialized by Live Coding;
    // an already loaded module does not run StartupModule again after a patch.
    static FAutoConsoleCommand NegotiationCommand(TEXT("Reditus.RepairNegotiation"),
        TEXT("Back up, repair, compile and save the existing negotiation Blueprint defaults and demand graph."),
        FConsoleCommandDelegate::CreateStatic(&RepairNegotiation), ECVF_Default);
}
