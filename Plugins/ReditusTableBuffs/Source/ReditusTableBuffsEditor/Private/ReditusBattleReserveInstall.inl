// Compiled into the pause-menu editor installer.

    bool InstallBattleReserveList(UBlueprint* Picker, bool& bChanged)
    {
        auto* Loop = In(Picker, TEXT("F7853A244EE0F36E55FE6F8242AE2438"));
        auto* Input = Pin(Loop, TEXT("Array"));
        auto* Source = TracePartyLink(Input);
        if (!Source) return false;
        if (IsCall(Source->GetOwningNode(), TEXT("GetReserveCharacterIDs"))) return true;
        auto* Keys = In(Picker, TEXT("0796FBB24A444881255FBF9BD31B6F5D"));
        auto* Player = SingleLink(Pin(In(Picker, TEXT("F61EB2F94C270AE58343F596AA553118")), UEdGraphSchema_K2::PN_Self));
        if (Source->GetOwningNode() != Keys || !Player || !SingleLink(Input)) return false;

        FPartyGraph Graph(Loop, 160);
        auto* Reserves = Graph.ReadRoster(TEXT("GetReserveCharacterIDs"), Player);
        Disconnect(SingleLink(Input), Input);
        Graph.Wire(Pin(Reserves, UEdGraphSchema_K2::PN_ReturnValue), Input);
        if (!Graph.bOK) return false;
        bChanged = true;
        return true;
    }

    bool InstallBattleReserveFlow(UBlueprint* Battle, UBlueprint* Controller, bool& bChanged)
    {
        const FName OwnerName(TEXT("Unit To Destroy"));
        auto* Show = FindPartyEvent(Battle, TEXT("ShowPartyMembers"));
        auto* Confirm = FindPartyEvent(Battle, TEXT("UnitSwitchedHandler"));
        auto* Cancel = FindPartyEvent(Battle, TEXT("OnUnitSwitchCancelled"));
        auto* StoreOwner = In(Battle, TEXT("533DA3594A74C166CC8C668B29F0F8CE"));
        auto* Hide = In(Battle, TEXT("3B68E2A74FD559BB763A7EA6B9934929"));
        auto* Save = In(Battle, TEXT("19425EEF4E7BEA42E3EA7F86CAFB1D23"));
        auto* Swap = In(Battle, TEXT("082D5EC549005EDDB3D2628FF35F02BE"));
        auto* Spawn = In(Battle, TEXT("C90477BB4F8616CDBEBA36B9AFF0BD67"));
        auto* Register = In(Battle, TEXT("5B420BFF45815E42E31A9989D5F90094"));
        auto* Destroy = In(Battle, TEXT("BB1A108041F18C5A0B5129BB127D7438"));
        auto* OldOwner = Pin(In(Battle, TEXT("87E2922B46EF24E2BEA6B9A1CF4F174C")), TEXT("currentAttackingUnit"));
        auto* CancelCast = Pin(In(Battle, TEXT("9EC3678D45099605FD9217931AB64220")), TEXT("Object"));
        auto* CancelClearUI = In(Battle, TEXT("FB3C0B13476D20691730508F62253D74"));
        auto* CancelHide = In(Battle, TEXT("1205DADE4AAFA8E65973E89B47CF2125"));
        auto* CancelResume = SingleLink(FPartyGraph::Then(CancelHide));
        auto* CancelEnd = FPartyGraph::Then(In(Battle, TEXT("7F599CC44E8B3FCDD73AD183AD823009")));
        auto* Refresh = Cast<UK2Node_CallFunction>(In(Battle, TEXT("F87E73B1431545DDD91453A2059D279E")));
        auto* OpenedBy = Pin(Show, TEXT("Player Unit Base"));
        auto* Picker = SingleLink(FPartyGraph::Then(Show));

        if (Picker && Picker->GetOwningNode() == StoreOwner &&
            TracePartyLink(Pin(StoreOwner, OwnerName)) == OpenedBy)
        {
            auto* Choice = TracePartyLink(FPartyGraph::Then(Confirm));
            auto* Check = Choice ? TracePartyLink(Pin(Choice->GetOwningNode(), TEXT("Condition"))) : nullptr;
            return Check && IsCall(Check->GetOwningNode(), TEXT("CanEnterBattleFromReserve"));
        }

        const auto Exec = [](UEdGraphNode* Node) { return Pin(Node, UEdGraphSchema_K2::PN_Execute); };
        auto* BeforeHide = SingleLink(Exec(Hide));
        auto* OldOwnerOutput = Pin(StoreOwner, TEXT("Output_Get"));
        auto* NewUnit = Pin(Spawn, TEXT("NewUnit"));
        auto* IncomingID = Pin(Confirm, TEXT("UnitToSwitch"));
        auto* Player = SingleLink(Pin(Swap, UEdGraphSchema_K2::PN_Self));
        auto* RestOfLegacySwap = SingleLink(FPartyGraph::Then(Register));
        auto* LegacyAfterDestroy = SingleLink(FPartyGraph::Then(Destroy));
        UClass* PlayerClass = Controller->GeneratedClass;
        if (!OpenedBy || !Picker || !OldOwner || !OldOwnerOutput || !NewUnit || !IncomingID || !Player ||
            !PlayerClass || !BeforeHide || !RestOfLegacySwap || !LegacyAfterDestroy || !CancelResume || !CancelEnd ||
            !Refresh || !Refresh->GetTargetFunction() || !SingleLink(CancelCast) ||
            SingleLink(FPartyGraph::Then(Hide)) != Exec(StoreOwner) ||
            SingleLink(FPartyGraph::Then(StoreOwner)) != Exec(Save) ||
            SingleLink(FPartyGraph::Then(Swap)) != Exec(Spawn) ||
            SingleLink(FPartyGraph::Then(Spawn)) != Exec(Register) ||
            SingleLink(Pin(StoreOwner, OwnerName)) != OldOwner ||
            SingleLink(FPartyGraph::Then(Cancel)) != Exec(CancelClearUI) ||
            SingleLink(FPartyGraph::Then(CancelClearUI)) != Exec(CancelHide) ||
            CancelEnd->LinkedTo.Num() != 0)
            return false;

        FPartyGraph Graph(Confirm, 320);
        auto* Owner = Graph.Get(OwnerName);
        Disconnect(OldOwner, Pin(StoreOwner, OwnerName));
        Graph.Wire(OpenedBy, Pin(StoreOwner, OwnerName));
        // Use the ally that opened the picker for the swap transform, ID and cancel.
        for (auto* Previous : {OldOwner, OldOwnerOutput})
        {
            const auto Links = Previous->LinkedTo;
            for (auto* Link : Links)
            {
                Disconnect(Previous, Link);
                Graph.Wire(Owner, Link);
            }
        }
        Disconnect(SingleLink(CancelCast), CancelCast);
        Graph.Wire(Owner, CancelCast);
        Disconnect(FPartyGraph::Then(Show), Picker);
        Disconnect(FPartyGraph::Then(Hide), Exec(StoreOwner));
        Disconnect(FPartyGraph::Then(StoreOwner), Exec(Save));
        Graph.Exec(FPartyGraph::Then(Show), StoreOwner);
        Graph.Wire(FPartyGraph::Then(StoreOwner), Picker);

        auto* Check = Graph.Call(RosterFunction(TEXT("CanEnterBattleFromReserve")));
        Graph.Feed(Graph.Self(), Check, TEXT("BattleController"));
        Graph.Feed(IncomingID, Check, TEXT("CharacterID"));
        auto* Abort = Graph.Call(BlueprintFunction(Battle, TEXT("OnUnitSwitchCancelled")), true);
        Disconnect(BeforeHide, Exec(Hide));
        auto* Eligible = Graph.Branch(BeforeHide, Pin(Check, UEdGraphSchema_K2::PN_ReturnValue));
        Graph.Exec(Pin(Eligible, TEXT("else")), Abort);
        Graph.Exec(FPartyGraph::Then(Eligible), Hide);
        // The existing spawn function leaves the encounter arrays alone on failure.
        Disconnect(FPartyGraph::Then(Swap), Exec(Spawn));
        Disconnect(FPartyGraph::Then(Spawn), Exec(Register));
        Graph.Exec(FPartyGraph::Then(Hide), Spawn);
        auto* Valid = Graph.Call(UKismetSystemLibrary::StaticClass()->FindFunctionByName(TEXT("IsValid")));
        Graph.Feed(NewUnit, Valid, TEXT("Object"));
        auto* Spawned = Graph.Branch(FPartyGraph::Then(Spawn), Pin(Valid, UEdGraphSchema_K2::PN_ReturnValue));
        Graph.Exec(Pin(Spawned, TEXT("else")), Abort);
        Graph.Exec(FPartyGraph::Then(Spawned), Save);

        auto* Keep = Graph.Call<UK2Node_CallArrayFunction>(UKismetArrayLibrary::StaticClass()->FindFunctionByName(TEXT("Array_AddUnique")));
        Graph.Feed(Graph.Get(TEXT("UnlockedPartyCharacterIDs"), PlayerClass, Player), Keep, TEXT("TargetArray"));
        Graph.Feed(TracePartyLink(Pin(Swap, TEXT("OutPlayerUnitID"))), Keep, TEXT("NewItem"));
        Graph.Exec(FPartyGraph::Then(Swap), Keep);
        Graph.Exec(FPartyGraph::Then(Keep), Register);

        Disconnect(FPartyGraph::Then(Register), RestOfLegacySwap);
        auto* Finish = Graph.Call(RosterFunction(TEXT("FinishBattleReserveTurn")));
        Graph.Feed(Graph.Self(), Finish, TEXT("BattleController"));
        Graph.Feed(Owner, Finish, TEXT("Outgoing"));
        Graph.Feed(NewUnit, Finish, TEXT("Incoming"));
        Graph.Exec(FPartyGraph::Then(Register), Finish);
        auto* Native = Pin(Finish, UEdGraphSchema_K2::PN_ReturnValue);
        auto* Turn = Graph.Branch(FPartyGraph::Then(Finish), Native);
        Graph.Exec(FPartyGraph::Then(Turn), Destroy);
        Graph.Wire(Pin(Turn, TEXT("else")), RestOfLegacySwap);
        Disconnect(FPartyGraph::Then(Destroy), LegacyAfterDestroy);
        auto* Clear = Graph.Variable<UK2Node_VariableSet>(OwnerName);
        Graph.Exec(FPartyGraph::Then(Destroy), Clear);
        auto* Resume = Graph.Branch(FPartyGraph::Then(Clear), Native);
        auto* RefreshNow = Graph.Call(Refresh->GetTargetFunction());
        Graph.Feed(SingleLink(Pin(Refresh, UEdGraphSchema_K2::PN_Self)), RefreshNow, UEdGraphSchema_K2::PN_Self);
        Graph.Exec(FPartyGraph::Then(Resume), RefreshNow);
        Graph.Wire(Pin(Resume, TEXT("else")), LegacyAfterDestroy);

        Disconnect(FPartyGraph::Then(Cancel), Exec(CancelClearUI));
        Disconnect(FPartyGraph::Then(CancelClearUI), Exec(CancelHide));
        Disconnect(FPartyGraph::Then(CancelHide), CancelResume);
        Graph.Exec(FPartyGraph::Then(Cancel), CancelHide);
        auto* ResumeLegacy = Graph.Call(RosterFunction(TEXT("ShouldResumeLegacyReserveTurn")));
        Graph.Feed(Graph.Self(), ResumeLegacy, TEXT("BattleController"));
        auto* CancelRoute = Graph.Branch(FPartyGraph::Then(CancelHide), Pin(ResumeLegacy, UEdGraphSchema_K2::PN_ReturnValue));
        Graph.Exec(FPartyGraph::Then(CancelRoute), CancelClearUI);
        Graph.Wire(FPartyGraph::Then(CancelClearUI), CancelResume);
        auto* ClearCancelled = Graph.Variable<UK2Node_VariableSet>(OwnerName);
        Graph.Exec(Pin(CancelRoute, TEXT("else")), ClearCancelled);
        Graph.Exec(CancelEnd, ClearCancelled);
        if (!Graph.bOK) return false;
        bChanged = true;
        return true;
    }

    bool InstallBattleReserveSwap(UBlueprint* Controller, TArray<UBlueprint*>& Changed)
    {
        auto* Battle = LoadObject<UBlueprint>(nullptr, BattleControllerPath);
        auto* Picker = LoadUI(TEXT("Dialogues"), TEXT("BP_ChangeMemberDialogue"));
        auto* Base = LoadObject<UBlueprint>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleBase.BP_BattleBase"));
        if (!Battle || !Picker || !Base) return false;
        Battle->Modify();
        Picker->Modify();
        bool bBattleChanged = false, bPickerChanged = false;
        if (!InstallBattleReserveFlow(Battle, Controller, bBattleChanged) || !InstallBattleReserveList(Picker, bPickerChanged))
            return false;

        auto* Spawn = FindNode(Base->FunctionGraphs, TEXT("4FA562B34B1D95364DAD69A6A5B6CB04"));
        auto* Collision = Pin(Spawn, TEXT("CollisionHandlingOverride"));
        if (!Collision || Collision->LinkedTo.Num() != 0) return false;
        if (Collision->DefaultValue != TEXT("AlwaysSpawn"))
        {
            // The reserve takes the live ally's position before the old actor is taken out.
            Base->Modify();
            Spawn->Modify();
            Collision->DefaultValue = TEXT("AlwaysSpawn");
            Changed.AddUnique(Base);
        }
        if (bBattleChanged) Changed.AddUnique(Battle);
        if (bPickerChanged) Changed.AddUnique(Picker);
        return true;
    }
