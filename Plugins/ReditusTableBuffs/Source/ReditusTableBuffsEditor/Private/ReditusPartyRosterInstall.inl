// Included by ReditusPauseMenuInstall.cpp inside its installer namespace.
// All roster and save mutations are authored as Blueprint nodes.

    const FName StartingReserveCapacity(TEXT("StartingReserveCapacity"));
    const FName ReserveCapacityOverride(TEXT("ReserveCapacityOverride"));
    const FName PendingStoryIDs(TEXT("PendingStoryCharacterIDs"));
    const FName SetCapacityEvent(TEXT("SetReserveCapacity"));
    const FName ResolveStoryEvent(TEXT("ResolveWaitingStoryCharacter"));
    const FName DestroyRobotEvent(TEXT("DestroyRecruitedRobot"));
    const FName PartyJoinCall(TEXT("InspectPartyJoin"));

    UFunction* BlueprintFunction(UBlueprint* Blueprint, FName Name)
    {
        if (!Blueprint) return nullptr;
        UClass* Class = Blueprint->SkeletonGeneratedClass;
        return Class ? Class->FindFunctionByName(Name) : nullptr;
    }

    UFunction* RosterFunction(FName Name)
    {
        auto* Class = FindObject<UClass>(nullptr, TEXT("/Script/Chapter1Reditus.ReditusPartyRosterView"));
        return Class ? Class->FindFunctionByName(Name) : nullptr;
    }

    FEdGraphPinType PartyPinType(FName Category, EPinContainerType Container = EPinContainerType::None)
    {
        FEdGraphPinType Type;
        Type.PinCategory = Category;
        Type.ContainerType = Container;
        return Type;
    }

    bool RosterVariable(UBlueprint* Blueprint, FName Name, const FEdGraphPinType& Type, const TCHAR* DefaultValue,
        bool bSave)
    {
        auto Get = [Blueprint, Name]()
        {
            return Blueprint->NewVariables.FindByPredicate([Name](const FBPVariableDescription& Var)
            {
                return Var.VarName == Name;
            });
        };
        auto* Variable = Get();
        if (!Variable)
        {
            if (!FBlueprintEditorUtils::AddMemberVariable(Blueprint, Name, Type, DefaultValue)) return false;
            Variable = Get();
            if (!Variable) return false;
            Variable->Category = NSLOCTEXT("ReditusPartyRoster", "RosterCategory", "Party Roster");
        }
        if (Variable->VarType.PinCategory != Type.PinCategory || Variable->VarType.ContainerType != Type.ContainerType)
            return false;
        if (bSave) Variable->PropertyFlags |= CPF_SaveGame;
        return true;
    }

    UK2Node_CustomEvent* RosterEvent(UEdGraphNode* Anchor, FName Name, int32 Y)
    {
        auto* Event = NewNode<UK2Node_CustomEvent>(Anchor, 1650, Y);
        Event->CustomFunctionName = Name;
        Event->AllocateDefaultPins();
        return Event;
    }

    struct FPartyGraph
    {
        UEdGraphNode* Anchor;
        int32 X = 260;
        int32 Y = 0;
        bool bOK = true;
        UEdGraphPin* SelfPin = nullptr;

        explicit FPartyGraph(UEdGraphNode* Source, int32 OffsetY = 0) : Anchor(Source), Y(OffsetY) {}

        template<typename T>
        T* Node(int32 OffsetY = 0)
        {
            auto* Result = NewNode<T>(Anchor, X, Y + OffsetY);
            X += 230;
            return Result;
        }

        template<typename T = UK2Node_CallFunction>
        T* Call(UFunction* Function, bool bSelf = false, int32 OffsetY = 0)
        {
            if (!Function)
            {
                bOK = false;
                return nullptr;
            }
            auto* Result = NewCall<T>(Anchor, Function, X, Y + OffsetY, bSelf);
            X += 230;
            return Result;
        }

        void Wire(UEdGraphPin* Output, UEdGraphPin* Input)
        {
            if (bOK) bOK = Connect(Output, Input);
        }

        void Feed(UEdGraphPin* Output, UEdGraphNode* Input, FName Name) { Wire(Output, Pin(Input, Name)); }

        void Exec(UEdGraphPin* Output, UEdGraphNode* Input) { Feed(Output, Input, UEdGraphSchema_K2::PN_Execute); }

        static UEdGraphPin* Then(UEdGraphNode* From) { return Pin(From, UEdGraphSchema_K2::PN_Then); }

        void Literal(UEdGraphNode* Node, FName Name, const TCHAR* Value)
        {
            auto* Input = Pin(Node, Name);
            if (!Input || Input->LinkedTo.Num() != 0) bOK = false;
            else Input->DefaultValue = Value;
        }

        UEdGraphPin* Self()
        {
            if (!SelfPin)
            {
                auto* Ref = Node<UK2Node_Self>(185);
                Ref->AllocateDefaultPins();
                SelfPin = Pin(Ref, UEdGraphSchema_K2::PN_Self);
            }
            return SelfPin;
        }

        UK2Node_CallFunction* ReadRoster(FName Function, UEdGraphPin* Controller = nullptr, UEdGraphPin* Character = nullptr)
        {
            auto* Result = Call(RosterFunction(Function), false, 140);
            Feed(Controller ? Controller : Self(), Result, TEXT("Controller"));
            if (Character) Feed(Character, Result, TEXT("CharacterID"));
            return Result;
        }

        UK2Node_IfThenElse* Branch(UEdGraphPin* From, UEdGraphPin* Condition)
        {
            auto* Branch = Node<UK2Node_IfThenElse>();
            Branch->AllocateDefaultPins();
            Feed(Condition, Branch, TEXT("Condition"));
            Exec(From, Branch);
            return Branch;
        }

        UK2Node_ExecutionSequence* Sequence(UEdGraphPin* From)
        {
            auto* Sequence = Node<UK2Node_ExecutionSequence>();
            Sequence->AllocateDefaultPins();
            Exec(From, Sequence);
            return Sequence;
        }

        template<typename T>
        T* Variable(FName Name, UClass* ExternalClass = nullptr, UEdGraphPin* Target = nullptr)
        {
            auto* Variable = Node<T>(180);
            if (ExternalClass)
                Variable->VariableReference.SetExternalMember(Name, ExternalClass);
            else
                Variable->VariableReference.SetSelfMember(Name);
            Variable->AllocateDefaultPins();
            if (Target) Feed(Target, Variable, UEdGraphSchema_K2::PN_Self);
            return Variable;
        }

        UEdGraphPin* Get(FName Name, UClass* Class = nullptr, UEdGraphPin* Target = nullptr)
        {
            return Pin(Variable<UK2Node_VariableGet>(Name, Class, Target), Name);
        }

        UEdGraphPin* Set(UEdGraphPin* From, FName Name, UEdGraphPin* Value,
            UClass* Class = nullptr, UEdGraphPin* Target = nullptr)
        {
            auto* Assignment = Variable<UK2Node_VariableSet>(Name, Class, Target);
            Exec(From, Assignment);
            Feed(Value, Assignment, Name);
            return Then(Assignment);
        }

        UEdGraphPin* ChangeArray(UEdGraphPin* From, FName Function, FName VariableName, UEdGraphPin* ID)
        {
            auto* CallNode = Call<UK2Node_CallArrayFunction>(UKismetArrayLibrary::StaticClass()->FindFunctionByName(Function));
            Exec(From, CallNode);
            Feed(Get(VariableName), CallNode, TEXT("TargetArray"));
            Feed(ID, CallNode, Function == TEXT("Array_AddUnique") ? TEXT("NewItem") : TEXT("Item"));
            return Then(CallNode);
        }

        UEdGraphPin* NameHasValue(UEdGraphPin* ID)
        {
            auto* Compare = Call(UKismetMathLibrary::StaticClass()->FindFunctionByName(TEXT("NotEqual_NameName")));
            Feed(ID, Compare, TEXT("A"));
            Literal(Compare, TEXT("B"), TEXT("None"));
            return Pin(Compare, UEdGraphSchema_K2::PN_ReturnValue);
        }

        UEdGraphPin* Positive(UEdGraphPin* Value)
        {
            auto* Compare = Call(UKismetMathLibrary::StaticClass()->FindFunctionByName(TEXT("Greater_IntInt")));
            Feed(Value, Compare, TEXT("A"));
            Literal(Compare, TEXT("B"), TEXT("0"));
            return Pin(Compare, UEdGraphSchema_K2::PN_ReturnValue);
        }
    };

    bool InstallCapacitySetter(UBlueprint* Controller, UK2Node_CustomEvent* Setter)
    {
        FPartyGraph Graph(Setter);
        auto* Max = Graph.Call(UKismetMathLibrary::StaticClass()->FindFunctionByName(TEXT("Max")));
        Graph.Feed(Pin(Setter, TEXT("NewCapacity")), Max, TEXT("A"));
        Graph.Literal(Max, TEXT("B"), TEXT("0"));
        auto* Assigned = Graph.Set(FPartyGraph::Then(Setter), ReserveCapacityOverride, Pin(Max, UEdGraphSchema_K2::PN_ReturnValue));
        Graph.Exec(Assigned, Graph.Call(BlueprintFunction(Controller, ResolveStoryEvent), true));
        return Graph.bOK;
    }

    bool InstallResolveStory(UBlueprint* Controller, UK2Node_CustomEvent* Resolve)
    {
        FPartyGraph Graph(Resolve);
        auto* Candidate = Graph.ReadRoster(TEXT("GetStoryCharacterReadyToJoin"));
        auto* ID = Pin(Candidate, UEdGraphSchema_K2::PN_ReturnValue);
        auto* HasCandidate = Graph.Branch(FPartyGraph::Then(Resolve), Graph.NameHasValue(ID));

        // Cache the pure lookup before removing the queued ID.
        const FName JoiningID(TEXT("StoryCharacterJoining"));
        auto* Store = Graph.Variable<UK2Node_VariableSet>(JoiningID);
        Graph.Exec(FPartyGraph::Then(HasCandidate), Store);
        Graph.Feed(ID, Store, JoiningID);
        auto* StoredID = Pin(Store, TEXT("Output_Get"));
        auto* Removed = Graph.ChangeArray(FPartyGraph::Then(Store), TEXT("Array_RemoveItem"), PendingStoryIDs, StoredID);
        auto* Unlock = Graph.Call(BlueprintFunction(Controller, TEXT("UnlockCharacterID")), true);
        Graph.Exec(Removed, Unlock);
        Graph.Feed(StoredID, Unlock, TEXT("CharacterID"));
        auto* Next = Graph.Call(BlueprintFunction(Controller, ResolveStoryEvent), true);
        Graph.Exec(FPartyGraph::Then(Unlock), Next);
        return Graph.bOK;
    }

    bool InstallAdmissionCheck(UBlueprint* Controller)
    {
        auto* Unlock = In(Controller, TEXT("E9C072ED44A9A68B3B1376AECDACD1DF"));
        auto* Start = FPartyGraph::Then(Unlock);
        auto* Original = SingleLink(Start);
        auto* ID = Pin(Unlock, TEXT("CharacterID"));
        auto* Add = In(Controller, TEXT("D09D6C5C47C38D517C09BFB207373693"));
        auto* AddStart = FPartyGraph::Then(Add);
        auto* OriginalAdd = SingleLink(AddStart);
        if (!Original || !ID || !OriginalAdd) return false;
        if (IsCall(Original->GetOwningNode(), PartyJoinCall)) return true;
        if (!Cast<UK2Node_CustomEvent>(Unlock) || !Cast<UK2Node_CustomEvent>(Add)) return false;

        Disconnect(Start, Original);
        FPartyGraph Check(Unlock, 420);
        auto* Inspect = Check.ReadRoster(PartyJoinCall, nullptr, ID);
        Check.Exec(Start, Inspect);
        auto* Allowed = Check.Branch(FPartyGraph::Then(Inspect), Pin(Inspect, TEXT("bCanJoin")));
        auto* CapacityPin = Pin(Inspect, TEXT("ExtraCapacityRequired"));
        auto* Expand = Check.Branch(FPartyGraph::Then(Allowed), Check.Positive(CapacityPin));
        auto* CapacitySet = Check.Set(FPartyGraph::Then(Expand), ReserveCapacityOverride, CapacityPin);

        auto* Resume = Check.Node<UK2Node_ExecutionSequence>();
        Resume->AllocateDefaultPins();
        Check.Exec(CapacitySet, Resume);
        Check.Exec(Pin(Expand, TEXT("else")), Resume);
        Check.Wire(Pin(Resume, TEXT("then_0")), Original);
        auto* UseActiveSlot = Check.Branch(Pin(Resume, TEXT("then_1")), Pin(Inspect, TEXT("bUseActiveSlot")));
        auto* AddActive = Check.Call(BlueprintFunction(Controller, TEXT("AddCharacterIDToActiveParty")), true);
        Check.Exec(FPartyGraph::Then(UseActiveSlot), AddActive);
        Check.Feed(ID, AddActive, TEXT("CharacterID"));

        auto* Wait = Check.Branch(Pin(Allowed, TEXT("else")), Pin(Inspect, TEXT("bWaitForReserve")));
        auto* Queue = Check.ChangeArray(FPartyGraph::Then(Wait), TEXT("Array_AddUnique"), PendingStoryIDs, ID);
        auto* StoryNotice = Check.ReadRoster(TEXT("ShowPartyJoinNotice"), nullptr, ID);
        Check.Exec(Queue, StoryNotice);
        Check.Literal(StoryNotice, TEXT("bStoryJoin"), TEXT("true"));
        auto* IsFull = Check.Branch(Pin(Wait, TEXT("else")), Pin(Inspect, TEXT("bRobotRosterFull")));
        auto* RobotNotice = Check.ReadRoster(TEXT("ShowPartyJoinNotice"), nullptr, ID);
        Check.Exec(FPartyGraph::Then(IsFull), RobotNotice);
        Check.Literal(RobotNotice, TEXT("bStoryJoin"), TEXT("false"));
        if (!Check.bOK) return false;

        Disconnect(AddStart, OriginalAdd);
        FPartyGraph AddGuard(Add, 420);
        auto* CanAdd = AddGuard.ReadRoster(TEXT("CanAddActiveCharacter"), nullptr, Pin(Add, TEXT("CharacterID")));
        auto* AddBranch = AddGuard.Branch(AddStart, Pin(CanAdd, UEdGraphSchema_K2::PN_ReturnValue));
        AddGuard.Wire(FPartyGraph::Then(AddBranch), OriginalAdd);
        return AddGuard.bOK;
    }

    bool InstallCoreReward(FPartyGraph& Graph, UEdGraphPin* From, UEdGraphPin* ID, UK2Node_CallFunction* Inspect,
        UK2Node_SetFieldsInStruct* OriginalFlag, FName HasGivenPin, UBlueprint* Controller)
    {
        auto* Item = Pin(Inspect, TEXT("CoreItem"));
        auto* HasCore = Graph.Branch(From, Graph.NameHasValue(Item));
        auto* Grant = Graph.Call(BlueprintFunction(Controller, TEXT("AddUsableItemToInventory")), true);
        Graph.Exec(FPartyGraph::Then(HasCore), Grant);
        Graph.Feed(Item, Grant, TEXT("usableItem"));
        Graph.Literal(Grant, TEXT("amount"), TEXT("1"));

        auto* Added = Graph.ReadRoster(TEXT("WasCoreAdded"));
        Graph.Feed(Item, Added, TEXT("CoreItem"));
        Graph.Feed(Pin(Inspect, TEXT("PreviousCoreCount")), Added, TEXT("PreviousCoreCount"));
        auto* Received = Graph.Branch(FPartyGraph::Then(Grant), Pin(Added, UEdGraphSchema_K2::PN_ReturnValue));
        auto* Data = Graph.Get(TEXT("PlayerUnitDataID"));
        auto* Lookup = Graph.Call(UBlueprintMapLibrary::StaticClass()->FindFunctionByName(TEXT("Map_Find")));
        Graph.Feed(Data, Lookup, TEXT("TargetMap"));
        Graph.Feed(ID, Lookup, TEXT("Key"));
        auto* Existing = Graph.Branch(FPartyGraph::Then(Received), Pin(Lookup, UEdGraphSchema_K2::PN_ReturnValue));

        auto* Flag = Graph.Node<UK2Node_SetFieldsInStruct>();
        Flag->StructType = OriginalFlag->StructType;
        const auto* OptionalPins = FindFProperty<FArrayProperty>(Flag->GetClass(), TEXT("ShowPinForProperties"));
        if (!OptionalPins) return false;
        OptionalPins->CopyCompleteValue_InContainer(Flag, OriginalFlag);
        Flag->AllocateDefaultPins();
        Graph.Exec(FPartyGraph::Then(Existing), Flag);
        Graph.Feed(Pin(Lookup, TEXT("Value")), Flag, TEXT("StructRef"));
        Graph.Literal(Flag, HasGivenPin, TEXT("true"));

        auto* SaveFlags = Graph.Call(UBlueprintMapLibrary::StaticClass()->FindFunctionByName(TEXT("Map_Add")));
        Graph.Exec(FPartyGraph::Then(Flag), SaveFlags);
        Graph.Feed(Data, SaveFlags, TEXT("TargetMap"));
        Graph.Feed(ID, SaveFlags, TEXT("Key"));
        Graph.Feed(Pin(Flag, TEXT("StructOut")), SaveFlags, TEXT("Value"));

        auto* Notify = Graph.ReadRoster(TEXT("ShowRecoveredCore"));
        Graph.Exec(FPartyGraph::Then(SaveFlags), Notify);
        Graph.Feed(Item, Notify, TEXT("CoreItem"));
        return Graph.bOK;
    }

    bool KeepSwappedUnitInReserve(UBlueprint* Controller, bool& bChanged)
    {
        auto* Swap = FindPartyEvent(Controller, TEXT("SwapActivePartyID"));
        auto* Outgoing = Pin(Swap, TEXT("OutPlayerUnitID"));
        auto* Replaced = FPartyGraph::Then(In(Controller, TEXT("2C051EAA422D2C42B15A3998D668CE95")));
        auto* RefreshBranch = In(Controller, TEXT("7835D47B41BFC8A27ECB5598513ED958"));
        auto* SkipRefresh = Pin(Swap, TEXT("Don't Set Explore"));
        if (!Outgoing || !Replaced || !SkipRefresh ||
            TracePartyLink(Pin(RefreshBranch, UEdGraphSchema_K2::PN_Execute)) != Replaced ||
            TracePartyLink(Pin(RefreshBranch, TEXT("Condition"))) != SkipRefresh)
            return false;

        // Normal swaps reach this branch after replacing the active slot. Battle replacement skips it.
        auto* Refresh = Pin(RefreshBranch, TEXT("else"));
        auto* Existing = SingleLink(Refresh);
        auto* First = TracePartyLink(Refresh);
        if (!Existing || !First) return false;

        const FName AddUnique(TEXT("Array_AddUnique"));
        const FName UnlockedIDs(TEXT("UnlockedPartyCharacterIDs"));
        auto* FirstNode = First->GetOwningNode();
        if (IsCall(FirstNode, AddUnique) && TracePartyLink(Pin(FirstNode, TEXT("NewItem"))) == Outgoing)
        {
            auto* Target = TracePartyLink(Pin(FirstNode, TEXT("TargetArray")));
            const auto* Getter = Target ? Cast<UK2Node_VariableGet>(Target->GetOwningNode()) : nullptr;
            if (Getter && Getter->VariableReference.GetMemberName() == UnlockedIDs) return true;
        }

        Disconnect(Refresh, Existing);
        FPartyGraph Graph(RefreshBranch, 238);
        auto* Registered = Graph.ChangeArray(Refresh, AddUnique, UnlockedIDs, Outgoing);
        Graph.Wire(Registered, Existing);
        if (!Graph.bOK) return false;
        bChanged = true;
        return true;
    }

    bool InstallDestroyRobot(UBlueprint* Controller, UBlueprint* Battle, UK2Node_CustomEvent* Destroy)
    {
        const FName FlagPin(TEXT("HasGivenCore_72_E11AB31945FF4310CF62D2821AF24C55"));
        auto* Flag = Cast<UK2Node_SetFieldsInStruct>(FindNode(Battle->FunctionGraphs,
            TEXT("94E43D084B47259A15CE03BC2098DAC6")));
        if (!Flag || !Pin(Flag, FlagPin)) return false;
        FPartyGraph Graph(Destroy);
        auto* ID = Pin(Destroy, TEXT("CharacterID"));
        auto* Check = Graph.ReadRoster(TEXT("InspectRobotRemoval"), nullptr, ID);
        Graph.Exec(FPartyGraph::Then(Destroy), Check);
        auto* Eligible = Graph.Branch(FPartyGraph::Then(Check), Pin(Check, TEXT("bCanDestroy")));
        auto* ReclaimEquipment = FPartyGraph::Then(Eligible);
        const TCHAR* SlotTypes[] = {TEXT("NewEnumerator0"), TEXT("NewEnumerator1"), TEXT("NewEnumerator4"),
            TEXT("NewEnumerator6"), TEXT("NewEnumerator7"), TEXT("NewEnumerator7")};
        for (uint32 Slot = 0; Slot < UE_ARRAY_COUNT(SlotTypes); ++Slot)
        {
            auto* RemoveEquipment = Graph.Call(BlueprintFunction(Controller, TEXT("RemoveEquipmentOnUnit")), true);
            Graph.Exec(ReclaimEquipment, RemoveEquipment);
            Graph.Feed(ID, RemoveEquipment, TEXT("playerUnit"));
            Graph.Literal(RemoveEquipment, TEXT("equipmentType"), SlotTypes[Slot]);
            Graph.Literal(RemoveEquipment, TEXT("Index 4"), Slot == UE_ARRAY_COUNT(SlotTypes) - 1 ? TEXT("true") : TEXT("false"));
            ReclaimEquipment = FPartyGraph::Then(RemoveEquipment);
        }
        auto* RemovedActive = Graph.ChangeArray(ReclaimEquipment, TEXT("Array_RemoveItem"), TEXT("ActivePartyCharacterIDs"), ID);
        auto* RemovedReserve = Graph.ChangeArray(RemovedActive, TEXT("Array_RemoveItem"), TEXT("ReservePartyMemberIDs"), ID);
        auto* RemovedUnlocked = Graph.ChangeArray(RemovedReserve, TEXT("Array_RemoveItem"), TEXT("UnlockedPartyCharacterIDs"), ID);
        auto* Sequence = Graph.Sequence(RemovedUnlocked);

        if (!InstallCoreReward(Graph, Pin(Sequence, TEXT("then_0")), ID, Check, Flag, FlagPin, Controller)) return false;
        auto* Finish = Graph.Sequence(Pin(Sequence, TEXT("then_1")));
        auto* Active = Graph.Branch(Pin(Finish, TEXT("then_0")), Pin(Check, TEXT("bWasActive")));
        auto* UpdateExplore = Graph.Call(BlueprintFunction(Controller, TEXT("SetExploreCharacter")), true);
        Graph.Literal(UpdateExplore, TEXT("SetDroneGuide"), TEXT("false"));
        Graph.Exec(FPartyGraph::Then(Active), UpdateExplore);
        Graph.Exec(Pin(Finish, TEXT("then_1")), Graph.Call(BlueprintFunction(Controller, ResolveStoryEvent), true));
        return Graph.bOK;
    }

    bool InstallRosterSaveFlow(UBlueprint* Controller, UBlueprint* Game, UBlueprint* Save)
    {
        auto* Serialize = In(Game, TEXT("0A39D0F54F448BBB4FDC4A925C42B4F6"));
        auto* Load = In(Game, TEXT("DA62CEBF434D3FCF770A50BB50C69A57"));
        auto* SaveObj = SingleLink(Pin(Serialize, TEXT("self")));
        auto* SaveFrom = SingleLink(Pin(In(Game, TEXT("8B0D9579487C8E761C826D9F2DB9FFB9")), TEXT("self")));
        auto* LoadObj = Pin(In(Game, TEXT("743B68224EF93EB2F7EEF19068FC598D")), TEXT("jRPGSaveGame"));
        auto* LoadInto = Pin(In(Game, TEXT("63C06E534132D46F78B05BBB6C91E394")), TEXT("OutputPin"));
        if (!Serialize || !Load || !SaveObj || !SaveFrom || !LoadObj || !LoadInto) return false;
        const auto Transfer = [Controller, Save](UEdGraphNode* Anchor, UEdGraphPin* Source, UEdGraphPin* Target, bool bSaving)
        {
            FPartyGraph Graph(Anchor, 250);
            auto* Previous = FPartyGraph::Then(Anchor);
            UClass* FromClass = bSaving ? Controller->GeneratedClass : Save->GeneratedClass;
            UClass* ToClass = bSaving ? Save->GeneratedClass : Controller->GeneratedClass;
            if (!FromClass || !ToClass || !Previous || Previous->LinkedTo.Num() > 1) return false;
            auto* Continue = SingleLink(Previous);
            if (Continue) Disconnect(Previous, Continue);
            for (FName Property : {ReserveCapacityOverride, PendingStoryIDs})
            {
                auto* Value = Graph.Get(Property, FromClass, Source);
                Previous = Graph.Set(Previous, Property, Value, ToClass, Target);
            }
            if (Continue) Graph.Wire(Previous, Continue);
            return Graph.bOK;
        };
        return Transfer(Serialize, SaveFrom, SaveObj, true) && Transfer(Load, LoadObj, LoadInto, false);
    }

    bool InstallReserveList(UBlueprint* Party, bool& bChanged)
    {
        auto* Loop = In(Party, TEXT("D7DE73A040E9C43FA3334EB96F158347"));
        auto* Array = Pin(Loop, TEXT("Array"));
        auto* Previous = SingleLink(Array);
        if (!Previous) return false;
        if (!IsCall(Previous->GetOwningNode(), TEXT("GetReserveCharacterIDs")))
        {
            auto* GetMap = In(Party, TEXT("207F32724CB659ED8A10A994A651A2DE"));
            auto* Controller = SingleLink(Pin(GetMap, TEXT("self")));
            if (!Controller || !IsCall(Previous->GetOwningNode(), TEXT("Map_Keys"))) return false;
            FPartyGraph Graph(Loop, 140);
            auto* Source = Graph.ReadRoster(TEXT("GetReserveCharacterIDs"), Controller);
            Disconnect(Previous, Array);
            Graph.Wire(Pin(Source, UEdGraphSchema_K2::PN_ReturnValue), Array);
            if (!Graph.bOK) return false;
            bChanged = true;
        }
        const TCHAR* ColumnMath[] = {
            TEXT("35BA549C443D095F6F4A6E8CE27F96CC"), TEXT("0F726D084F68DA58D28F3EB6BE065561"),
            TEXT("E01D7439466850A4CD040EB7F04D91F2"), TEXT("563F2A124597E875F8C962AE8261DFEA"),
            TEXT("744CB2FC494A3FEDF10123ABFFC625CE"), TEXT("2BAD2186424B37A6632A1CB316F6BB87"),
            TEXT("BA8458424DBC9B36D9E434B63103CC62"), TEXT("5FA1F1BE43E368270FA5908152FE823A"),
            TEXT("7267861F42B39DC8C6D3BE8C7BF7CAD0")
        };
        for (const TCHAR* GUID : ColumnMath)
        {
            auto* Columns = Pin(In(Party, GUID), TEXT("B"));
            if (!Columns || Columns->LinkedTo.Num() || (Columns->DefaultValue != TEXT("3") && Columns->DefaultValue != TEXT("4")))
                return false;
            if (Columns->DefaultValue == TEXT("3"))
            {
                Columns->GetOwningNode()->Modify();
                Columns->DefaultValue = TEXT("4");
                bChanged = true;
            }
        }
        return true;
    }

    bool ConnectRecruitedID(UBlueprint* Battle, TArray<UBlueprint*>& Changed)
    {
        auto* Unlock = In(Battle, TEXT("8C7838214575F684D04AC989BD034D82"));
        auto* ID = Pin(Unlock, TEXT("CharacterID"));
        auto* Recruited = Pin(In(Battle, TEXT("2B71FE964CED4FD35D0B5C87C65CBD75")), TEXT("RecruitedUnit"));
        if (!ID || !Recruited || ID->LinkedTo.Num() || ID->DefaultValue != TEXT("None")) return true;
        Battle->Modify();
        if (!Connect(Recruited, ID)) return false;
        Changed.AddUnique(Battle);
        return true;
    }

    bool InstallPartyRoster(UBlueprint* Controller, TArray<UBlueprint*>& Changed, const FCompileLog& CompileLog)
    {
        auto* Save = LoadObject<UBlueprint>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGSaveGame.BP_JRPGSaveGame"));
        auto* Game = LoadObject<UBlueprint>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGGameInstance.BP_JRPGGameInstance"));
        auto* Battle = LoadObject<UBlueprint>(nullptr, BattleControllerPath);
        auto* Party = LoadUI(TEXT("MainMenu"), TEXT("BP_PartyUI"));
        auto* Start = In(Controller, TEXT("E9C072ED44A9A68B3B1376AECDACD1DF"));
        if (!Save || !Game || !Battle || !Party || !Start) return false;
        auto* Installed = SingleLink(FPartyGraph::Then(Start));
        if (Installed && IsCall(Installed->GetOwningNode(), PartyJoinCall)) return true;

        Controller->Modify();
        Save->Modify();
        Game->Modify();
        Party->Modify();
        const auto Integer = PartyPinType(UEdGraphSchema_K2::PC_Int);
        const auto Name = PartyPinType(UEdGraphSchema_K2::PC_Name);
        const auto NameArray = PartyPinType(UEdGraphSchema_K2::PC_Name, EPinContainerType::Array);
        if (!RosterVariable(Controller, StartingReserveCapacity, Integer, TEXT("4"), false) ||
            !RosterVariable(Controller, ReserveCapacityOverride, Integer, TEXT("-1"), false) ||
            !RosterVariable(Controller, PendingStoryIDs, NameArray, TEXT("()"), false) ||
            !RosterVariable(Controller, TEXT("StoryCharacterJoining"), Name, TEXT("None"), false) ||
            !RosterVariable(Save, ReserveCapacityOverride, Integer, TEXT("-1"), true) ||
            !RosterVariable(Save, PendingStoryIDs, NameArray, TEXT("()"), true))
            return false;

        auto* SetCapacity = RosterEvent(Start, SetCapacityEvent, 1380);
        auto* Destroy = RosterEvent(Start, DestroyRobotEvent, 1860);
        auto* Resolve = RosterEvent(Start, ResolveStoryEvent, 2380);
        if (!SetCapacity->CreateUserDefinedPin(TEXT("NewCapacity"), Integer, EGPD_Output) ||
            !Destroy->CreateUserDefinedPin(TEXT("CharacterID"), Name, EGPD_Output))
            return false;
        FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Save);
        FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Controller);

        if (CompileLog.bEnsure || !InstallCapacitySetter(Controller, SetCapacity) || !InstallResolveStory(Controller, Resolve) ||
            !InstallAdmissionCheck(Controller) || !InstallDestroyRobot(Controller, Battle, Destroy))
            return false;

        // External variable nodes use the real generated classes after the new fields exist.
        if (!CompileInstallBlueprint(Save, CompileLog) || !CompileInstallBlueprint(Controller, CompileLog)) return false;
        Changed.Remove(Controller);
        bool bPartyChanged = false;
        if (!InstallRosterSaveFlow(Controller, Game, Save) || !InstallReserveList(Party, bPartyChanged) ||
            !ConnectRecruitedID(Battle, Changed)) return false;
        Changed.AddUnique(Game);
        if (bPartyChanged) Changed.AddUnique(Party);
        return true;
    }
