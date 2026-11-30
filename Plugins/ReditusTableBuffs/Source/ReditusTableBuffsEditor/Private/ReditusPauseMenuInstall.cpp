#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphSchema_K2.h"
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "HAL/IConsoleManager.h"
#include "K2Node_CallArrayFunction.h"
#include "K2Node_CallFunction.h"
#include "K2Node_CustomEvent.h"
#include "K2Node_Event.h"
#include "K2Node_ExecutionSequence.h"
#include "K2Node_IfThenElse.h"
#include "K2Node_Knot.h"
#include "K2Node_Self.h"
#include "K2Node_SetFieldsInStruct.h"
#include "K2Node_VariableGet.h"
#include "K2Node_VariableSet.h"
#include "Kismet/BlueprintMapLibrary.h"
#include "Kismet/KismetArrayLibrary.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Misc/ScopeExit.h"
#include "ScopedTransaction.h"
#include "UObject/Class.h"
#include "UObject/UnrealType.h"

DEFINE_LOG_CATEGORY_STATIC(LogReditusPauseMenuInstall, Log, All);

namespace ReditusPauseMenuInstall
{
    const TCHAR* UIPath = TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/UI/");
    const TCHAR* ControllerPath = TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGPlayerController.BP_JRPGPlayerController");
    const TCHAR* BattleControllerPath = TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleController.BP_BattleController");
    const TCHAR* DebugGraphComment = TEXT("Reditus automatic debug Overdrive");
    const TCHAR* NoTravelDialogue = TEXT("B255FF4741CD9325D4031DA50AF4D3EF");
    const FName RootStyle(TEXT("StylePauseRoot"));
    const FName ChildStyle(TEXT("StylePauseChild"));
    const FName SelectionStyle(TEXT("RefreshPauseSelection"));
    const FName PartyLayout(TEXT("LayoutPauseParty"));
    const FName AddReserve(TEXT("CanAddHighlightedReserve"));

    UEdGraphPin* Pin(UEdGraphNode* Node, FName Name)
    {
        if (Node)
            for (auto* Ref : Node->Pins)
                if (Ref && !Ref->bOrphanedPin && Ref->PinName == Name) return Ref;
        return nullptr;
    }

    UEdGraphPin* SingleLink(UEdGraphPin* GraphPin)
    {
        return GraphPin && GraphPin->LinkedTo.Num() == 1 ? GraphPin->LinkedTo[0] : nullptr;
    }

    UEdGraphNode* FindNode(const TArray<UEdGraph*>& Graphs, const TCHAR* ID)
    {
        FGuid Parsed;
        if (!FGuid::ParseExact(ID, EGuidFormats::Digits, Parsed)) return nullptr;
        for (const UEdGraph* Graph : Graphs)
        {
            if (!Graph) continue;
            for (UEdGraphNode* Node : Graph->Nodes)
                if (Node && Node->NodeGuid == Parsed) return Node;
        }
        return nullptr;
    }

    UEdGraphNode* In(UBlueprint* Blueprint, const TCHAR* ID)
    {
        return Blueprint ? FindNode(Blueprint->UbergraphPages, ID) : nullptr;
    }

    bool IsCall(const UEdGraphNode* Node, FName Member)
    {
        const auto* Call = Cast<UK2Node_CallFunction>(Node);
        return Call && Call->FunctionReference.GetMemberName() == Member;
    }

    bool Connect(UEdGraphPin* Out, UEdGraphPin* Into)
    {
        if (!Out || !Into) return false;
        const auto* Schema = Cast<UEdGraphSchema_K2>(Out->GetOwningNode()->GetGraph()->GetSchema());
        if (!Schema) return false;
        Out->GetOwningNode()->Modify();
        Into->GetOwningNode()->Modify();
        return Schema->TryCreateConnection(Out, Into);
    }

    void Disconnect(UEdGraphPin* A, UEdGraphPin* B)
    {
        A->GetOwningNode()->Modify();
        B->GetOwningNode()->Modify();
        A->BreakLinkTo(B);
    }

    template<typename NodeType>
    NodeType* NewNode(UEdGraphNode* At, int32 X, int32 Y)
    {
        auto* Graph = At->GetGraph();
        Graph->Modify();
        auto* Node = NewObject<NodeType>(Graph, NAME_None, RF_Transactional);
        Graph->AddNode(Node, false, false);
        Node->CreateNewGuid();
        Node->NodePosX = At->NodePosX + X;
        Node->NodePosY = At->NodePosY + Y;
        return Node;
    }

    template<typename CallType = UK2Node_CallFunction>
    CallType* NewCall(UEdGraphNode* At, UFunction* Function, int32 X = 32, int32 Y = 176, bool bSelf = false)
    {
        if (!Function) return nullptr;
        auto* Call = NewNode<CallType>(At, X, Y);
        Call->SetFromFunction(Function);
        if (bSelf) Call->FunctionReference.SetSelfMember(Function->GetFName());
        Call->AllocateDefaultPins();
        return Call;
    }

    UFunction* StyleFunction(FName Member)
    {
        auto* Library = FindObject<UClass>(nullptr, TEXT("/Script/Chapter1Reditus.ReditusPauseMenuStyle"));
        return Library ? Library->FindFunctionByName(Member) : nullptr;
    }

    bool InsertCallAfter(UEdGraphPin* Then, UFunction* Function, UEdGraphPin* View, FName SelfParameter, bool& bChanged)
    {
        if (!Then || !Function || Then->LinkedTo.Num() > 1) return false;
        auto* Next = SingleLink(Then);
        if (Next && IsCall(Next->GetOwningNode(), Function->GetFName()))
        {
            return !View || SingleLink(Pin(Next->GetOwningNode(), TEXT("View"))) == View;
        }

        auto* Anchor = Then->GetOwningNode();
        auto* Call = NewCall(Anchor, Function);
        if (!Call) return false;
        if (View && !Connect(View, Pin(Call, TEXT("View")))) return false;
        if (!SelfParameter.IsNone())
        {
            auto* Self = NewNode<UK2Node_Self>(Anchor, -124, 220);
            Self->AllocateDefaultPins();
            if (!Connect(Pin(Self, UEdGraphSchema_K2::PN_Self), Pin(Call, SelfParameter))) return false;
        }
        if (Next)
        {
            Disconnect(Then, Next);
            if (!Connect(Pin(Call, UEdGraphSchema_K2::PN_Then), Next)) return false;
        }
        bChanged = true;
        return Connect(Then, Pin(Call, UEdGraphSchema_K2::PN_Execute));
    }

    bool ThemeHighlight(UBlueprint* Blueprint, bool& bChanged)
    {
        for (auto* Graph : Blueprint->UbergraphPages)
        {
            const auto Nodes = Graph->Nodes;
            for (UEdGraphNode* Node : Nodes)
            {
                auto* Event = Cast<UK2Node_CustomEvent>(Node);
                if (!Event || Event->CustomFunctionName != TEXT("Highlight")) continue;
                auto* Selection = Pin(Event, TEXT("isHighlighted"));
                auto* Then = Pin(Event, UEdGraphSchema_K2::PN_Then);
                auto* Old = SingleLink(Then);
                if (!Selection || !Old || Selection->PinType.PinCategory != UEdGraphSchema_K2::PC_Boolean) return false;
                auto* ExistingTheme = SingleLink(Pin(Old->GetOwningNode(), TEXT("then_1")));
                if (ExistingTheme && IsCall(ExistingTheme->GetOwningNode(), SelectionStyle))
                    return true;

                auto* Sequence = NewNode<UK2Node_ExecutionSequence>(Event, 128, 100);
                Sequence->AllocateDefaultPins();
                auto* Call = NewCall(Event, StyleFunction(SelectionStyle), 416, 164);
                auto* Self = NewNode<UK2Node_Self>(Event, 176, 208);
                Self->AllocateDefaultPins();
                auto* SelfPin = Pin(Self, UEdGraphSchema_K2::PN_Self);
                if (!Call ||
                    !Connect(Selection, Pin(Call, TEXT("bSelected"))) ||
                    !Connect(SelfPin, Pin(Call, TEXT("View"))))
                    return false;
                Disconnect(Then, Old);
                bChanged = true;
                return Connect(Then, Pin(Sequence, UEdGraphSchema_K2::PN_Execute)) &&
                    Connect(Pin(Sequence, TEXT("then_0")), Old) &&
                    Connect(Pin(Sequence, TEXT("then_1")), Pin(Call, UEdGraphSchema_K2::PN_Execute));
            }
        }
        return true;
    }

    bool StyleChildren(UBlueprint* Blueprint, bool& bChanged)
    {
        FGuid TravelInfo;
        FGuid::ParseExact(NoTravelDialogue, EGuidFormats::Digits, TravelInfo);
        auto Graphs = Blueprint->UbergraphPages;
        Graphs.Append(Blueprint->FunctionGraphs);
        for (auto* Graph : Graphs)
        {
            if (!Graph) continue;
            const auto Nodes = Graph->Nodes;
            for (UEdGraphNode* Node : Nodes)
            {
                if (!Node || Node->GetClass()->GetFName() != TEXT("K2Node_CreateWidget") || Node->NodeGuid == TravelInfo)
                    continue;
                const auto* Execute = Pin(Node, UEdGraphSchema_K2::PN_Execute);
                if (!Execute || Execute->LinkedTo.Num() == 0) continue;
                auto* Result = Pin(Node, UEdGraphSchema_K2::PN_ReturnValue);
                const auto* ViewClass = Result ? Cast<UClass>(Result->PinType.PinSubCategoryObject.Get()) : nullptr;
                if (!ViewClass) continue;
                const FString Name = ViewClass->GetName();
                if (Name.Contains(TEXT("FastTravel")) || Name.Contains(TEXT("Encyclopedia"))) continue;
                if (!InsertCallAfter(Pin(Node, UEdGraphSchema_K2::PN_Then), StyleFunction(ChildStyle),
                    Result, TEXT("Scope"), bChanged))
                    return false;
            }
        }
        return true;
    }

    bool FixAutoEquip(UBlueprint* Controller, bool& bChanged)
    {
        TArray<UEdGraph*> Graphs = Controller->FunctionGraphs;
        const auto Get = [&Graphs](const TCHAR* Id) { return FindNode(Graphs, Id); };
        auto* Keys = Get(TEXT("B8EB1C53438BCA5181486E81FE173060"));
        auto* FindCurrent = Get(TEXT("6DF3CBF34DB806ECE7D5D894CD8E728B"));
        auto* HaveCandidates = Get(TEXT("0165BE0941A44A7370F80A888BCFC17B"));
        auto* CandidateArray = Pin(Get(TEXT("2FC818FB4EE0157704E3328F2C9CE2A9")), TEXT("All Weapons of Class"));
        auto* Better = Get(TEXT("BE527DC74D389CD1DB58F5B60C6C4742"));
        auto* GetCurrentWeapon = Get(TEXT("CA9D3BF2470701D8218A72BCEBE366F7"));
        auto* CheckEquipped = Get(TEXT("47FB981E4FC3D477645BFE8D4860E8C9"));
        auto* GetWinner = Get(TEXT("2B520CB3498CB70287C142A408C6941F"));
        auto* EmptySlotReturn = Get(TEXT("6CAE95244D2D29FD800E0683F41D9272"));
        auto* InvalidUnitReturn = Get(TEXT("3742377B45F0980AE1CE0EA12C9B6B14"));

        auto* KeyInput = Pin(Keys, TEXT("TargetMap"));
        auto* CurrentSource = SingleLink(KeyInput);
        if (CurrentSource && IsCall(CurrentSource->GetOwningNode(), TEXT("GetEquipmentList"))) return true;

        auto* Start = SingleLink(Pin(Keys, UEdGraphSchema_K2::PN_Execute));
        auto* CurrentScore = SingleLink(Pin(Better, TEXT("A")));
        auto* CandidateScore = SingleLink(Pin(Better, TEXT("B")));
        auto* OldCondition = SingleLink(Pin(HaveCandidates, TEXT("Condition")));
        auto* OldEquipped = SingleLink(Pin(CheckEquipped, TEXT("A")));
        auto* CurrentWeapon = Pin(GetCurrentWeapon, TEXT("Current Weapon"));
        auto* Winner = Pin(GetWinner, TEXT("Strongest Weapon In Inventory"));
        auto* Filled = Pin(EmptySlotReturn, TEXT("Strongest Weapon "));
        auto* FindValid = Pin(FindCurrent, UEdGraphSchema_K2::PN_ReturnValue);
        auto* InvalidReturn = Pin(InvalidUnitReturn, UEdGraphSchema_K2::PN_Execute);
        if (!IsCall(Keys, TEXT("Map_Keys")) || !IsCall(Better, TEXT("Greater_IntInt")) || !Start || !CurrentSource ||
            !CandidateArray || !CurrentScore || !CandidateScore || !OldCondition || !OldEquipped || !CurrentWeapon ||
            !Winner || !Filled || !FindValid || !InvalidReturn || InvalidReturn->LinkedTo.Num()) return false;
        if (CurrentScore->GetOwningNode() != Get(TEXT("E8DF1930475C704CE3E541A2E43BBAEF")) ||
            CandidateScore->GetOwningNode() != Get(TEXT("C9AC72A5405767C4940DE09D91F80EBA"))) return false;

        UClass* SkeletonClass = Controller->SkeletonGeneratedClass;
        UFunction* EquipmentListFunction = SkeletonClass
            ? SkeletonClass->FindFunctionByName(FName(TEXT("GetEquipmentList")))
            : nullptr;
        auto* WeaponList = NewCall(Keys, EquipmentListFunction, -220, 132, true);
        auto* ItemType = Pin(WeaponList, TEXT("equipmentType"));
        const auto* OldWeaponValue = Pin(OldCondition->GetOwningNode(), TEXT("B"));
        if (!ItemType || !OldWeaponValue || OldWeaponValue->DefaultValue != TEXT("NewEnumerator0") ||
            ItemType->PinType.PinSubCategoryObject != OldWeaponValue->PinType.PinSubCategoryObject) return false;
        ItemType->DefaultValue = OldWeaponValue->DefaultValue;
        auto* Guard = NewNode<UK2Node_IfThenElse>(Keys, -420, 52);
        Guard->AllocateDefaultPins();
        auto* Length = NewCall<UK2Node_CallArrayFunction>(HaveCandidates,
            UKismetArrayLibrary::StaticClass()->FindFunctionByName(TEXT("Array_Length")), -252, 152);
        auto* Positive = NewCall(HaveCandidates,
            UKismetMathLibrary::StaticClass()->FindFunctionByName(TEXT("Greater_IntInt")), -74, 150);
        auto* Zero = Pin(Positive, TEXT("B"));
        if (!Zero) return false;
        Zero->DefaultValue = TEXT("0");

        Disconnect(Start, Pin(Keys, UEdGraphSchema_K2::PN_Execute));
        Disconnect(CurrentSource, KeyInput);
        Disconnect(OldCondition, Pin(HaveCandidates, TEXT("Condition")));
        Disconnect(OldEquipped, Pin(CheckEquipped, TEXT("A")));
        Disconnect(CurrentScore, Pin(Better, TEXT("A")));
        Disconnect(CandidateScore, Pin(Better, TEXT("B")));

        bChanged = true;
        return Connect(Start, Pin(Guard, UEdGraphSchema_K2::PN_Execute)) &&
            Connect(FindValid, Pin(Guard, TEXT("Condition"))) &&
            Connect(Pin(Guard, TEXT("else")), InvalidReturn) &&
            Connect(Pin(Guard, UEdGraphSchema_K2::PN_Then), Pin(WeaponList, UEdGraphSchema_K2::PN_Execute)) &&
            Connect(Pin(WeaponList, UEdGraphSchema_K2::PN_Then), Pin(Keys, UEdGraphSchema_K2::PN_Execute)) &&
            Connect(Pin(WeaponList, TEXT("allEquipment")), KeyInput) &&
            Connect(CandidateArray, Pin(Length, TEXT("TargetArray"))) &&
            Connect(Pin(Length, UEdGraphSchema_K2::PN_ReturnValue), Pin(Positive, TEXT("A"))) &&
            Connect(Pin(Positive, UEdGraphSchema_K2::PN_ReturnValue), Pin(HaveCandidates, TEXT("Condition"))) &&
            Connect(CurrentWeapon, Pin(CheckEquipped, TEXT("A"))) &&
            Connect(CandidateScore, Pin(Better, TEXT("A"))) &&
            Connect(CurrentScore, Pin(Better, TEXT("B"))) &&
            Connect(Winner, Filled);
    }

    UBlueprint* LoadUI(const TCHAR* Group, const TCHAR* Name)
    {
        const FString Folder = *Group ? FString(Group) + TEXT("/") : FString();
        const FString Path = FString::Printf(TEXT("%s%s%s.%s"), UIPath, *Folder, Name, Name);
        return LoadObject<UBlueprint>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
    }

    struct FAsset
    {
        const TCHAR* Group;
        const TCHAR* Name;
    };

    // Owners of the pause screens and of widgets that create their own entries or popups.
    const FAsset ThemeOwners[] = {
        {TEXT("MainMenu"), TEXT("BP_MenuButton")},
        {TEXT("MainMenu"), TEXT("BP_UnitButton")},
        {TEXT("MainMenu"), TEXT("BP_UnitDetailsSummary")},
        {TEXT("MainMenu"), TEXT("BP_UnitDetailsSummaryList")},
        {TEXT("MainMenu"), TEXT("BP_UnitButtonList")},
        {TEXT("MainMenu"), TEXT("BP_UnitDetails")},
        {TEXT("MainMenu"), TEXT("BP_PartyUI")},
        {TEXT("MainMenu"), TEXT("BP_WearEquipmentUI")},
        {TEXT("MainMenu"), TEXT("BP_EquipmentDetails")},
        {TEXT("MainMenu"), TEXT("BP_EquipmentComparisonUI")},
        {TEXT("MainMenu"), TEXT("BP_EquipmentComparisonSummary")},
        {TEXT("MainMenu"), TEXT("BP_ItemDetails")},
        {TEXT("MainMenu"), TEXT("BP_SkillDetails")},
        {TEXT(""), TEXT("BP_FormationsUI")},
        {TEXT("MainMenu"), TEXT("BP_QuestDetails")},
        {TEXT("MainMenu"), TEXT("BP_SaveUI")},
        {TEXT("MainMenu"), TEXT("BP_SaveButton")},
        {TEXT("MainMenu"), TEXT("BP_SavePartyList")},
        {TEXT("OptionsUI"), TEXT("BP_OptionsMenu")},
        {TEXT("OptionsUI"), TEXT("BP_VideoOptions")},
        {TEXT("OptionsUI"), TEXT("BP_SoundOptions")},
        {TEXT("OptionsUI"), TEXT("BP_ControllerWidget")},
        {TEXT("OptionsUI"), TEXT("BP_KeyboardWidget")},
        {TEXT("Dialogues"), TEXT("BP_AIVoiceActing")},
        {TEXT("Dialogues"), TEXT("BP_DesktopQuitOptions")},
        {TEXT("MainMenu"), TEXT("BP_PauseMenu")},
    };

    UEdGraphPin* TracePartyLink(UEdGraphPin* Start)
    {
        if (!Start) return nullptr;
        const FName Continue = Start->Direction == EGPD_Input ? FName(TEXT("InputPin")) : FName(TEXT("OutputPin"));
        TSet<UEdGraphNode*> Seen;
        auto* Link = SingleLink(Start);
        while (Link && !Link->bOrphanedPin)
        {
            auto* Knot = Cast<UK2Node_Knot>(Link->GetOwningNode());
            if (!Knot) return Link;
            if (Seen.Contains(Knot)) return nullptr;
            Seen.Add(Knot);
            Link = SingleLink(Pin(Knot, Continue));
        }
        return nullptr;
    }

    UEdGraphNode* FindPartyEvent(UBlueprint* Party, FName Name)
    {
        for (auto* Graph : Party->UbergraphPages)
            if (Graph)
                for (auto* Node : Graph->Nodes)
                    if (auto* Event = Cast<UK2Node_CustomEvent>(Node))
                        if (Event->CustomFunctionName == Name) return Event;
        return nullptr;
    }

    UEdGraphNode* PartyCall(UBlueprint* Party, const TCHAR* Guid, FName Name)
    {
        if (auto* Expected = In(Party, Guid))
            if (IsCall(Expected, Name)) return Expected;

        UEdGraphNode* Result = nullptr;
        for (auto* Graph : Party->UbergraphPages)
        {
            if (!Graph) continue;
            for (auto* Node : Graph->Nodes)
            {
                if (!IsCall(Node, Name)) continue;
                if (Result) return nullptr;
                Result = Node;
            }
        }
        return Result;
    }

    UEdGraphPin* CharacterIDFrom(UEdGraphNode* Anchor, FName Card)
    {
        if (!Anchor) return nullptr;
        for (auto* Node : Anchor->GetGraph()->Nodes)
        {
            const auto* Getter = Cast<UK2Node_VariableGet>(Node);
            if (!Getter || Getter->VariableReference.GetMemberName() != TEXT("CharacterID")) continue;
            auto* CardPin = TracePartyLink(Pin(Node, UEdGraphSchema_K2::PN_Self));
            const auto* Source = CardPin ? Cast<UK2Node_VariableGet>(CardPin->GetOwningNode()) : nullptr;
            if (Source && Source->VariableReference.GetMemberName() == Card)
                if (auto* ID = Pin(Node, TEXT("CharacterID"))) return ID;
        }
        return nullptr;
    }

    bool DisableLegacyActiveSlots(UBlueprint* Party, bool& bChanged)
    {
        auto* EmptySlots = FindPartyEvent(Party, TEXT("DisplayEmptySlots"));
        auto* Start = Pin(EmptySlots, UEdGraphSchema_K2::PN_Then);
        if (!Start || Start->LinkedTo.Num() == 0) return true;
        auto* Next = TracePartyLink(Start);
        auto* Loop = Next ? Next->GetOwningNode() : nullptr;
        auto* First = Pin(Loop, TEXT("FirstIndex"));
        auto* Last = Pin(Loop, TEXT("LastIndex"));
        if (!First || !Last || !Pin(Loop, TEXT("LoopBody")))
        {
            UE_LOG(LogReditusPauseMenuInstall, Error, TEXT("BP_PartyUI: DisplayEmptySlots no longer leads to its placeholder loop."));
            return false;
        }

        const auto SetBound = [&bChanged](UEdGraphPin* Bound, const TCHAR* Value)
        {
            if (Bound->LinkedTo.Num() == 0 && Bound->DefaultValue == Value) return;
            const auto Links = Bound->LinkedTo;
            Bound->GetOwningNode()->Modify();
            for (auto* Link : Links)
                if (Link) Disconnect(Link, Bound);
            Bound->DefaultValue = Value;
            bChanged = true;
        };
        // Keep the original macro callable, but make the placeholder range empty.
        SetBound(First, TEXT("1"));
        SetBound(Last, TEXT("0"));
        return true;
    }

    bool EnsurePartyID(UEdGraphPin* Input, FName Card, bool& bChanged)
    {
        if (!Input) return false;
        if (Input->LinkedTo.Num() > 0 || !FName(*Input->DefaultValue).IsNone()) return true;
        if (!Connect(CharacterIDFrom(Input->GetOwningNode(), Card), Input)) return false;
        bChanged = true;
        return true;
    }

    bool UseOccupiedPartySlots(UBlueprint* Party, bool& bChanged)
    {
        if (!DisableLegacyActiveSlots(Party, bChanged)) return false;

        auto* AddUnit = PartyCall(Party, TEXT("4ABEA0C046990BE49374B98DAEE62AE9"), TEXT("AddCharacterIDToActiveParty"));
        if (!EnsurePartyID(Pin(AddUnit, TEXT("CharacterID")), TEXT("highlightedButton"), bChanged))
        {
            UE_LOG(LogReditusPauseMenuInstall, Error, TEXT("BP_PartyUI: could not wire CharacterID for Add Character ID To Active Party."));
            return false;
        }

        auto* Anchor = In(Party, TEXT("4240C7704B59D40C9D9E3C932FB31391"));
        auto* Alive = Pin(Anchor, TEXT("else"));
        auto* Next = TracePartyLink(Alive);
        auto* Add = Pin(PartyCall(Party, TEXT("78DE20BC441AF32C729752A88811A5C3"), TEXT("AddToParty")), UEdGraphSchema_K2::PN_Execute);
        auto* Select = Pin(In(Party, TEXT("8339D123484FAFE72454A1A40BB2D81A")), UEdGraphSchema_K2::PN_Execute);
        auto* Gate = Next ? Cast<UK2Node_IfThenElse>(Next->GetOwningNode()) : nullptr;
        auto* Condition = TracePartyLink(Pin(Gate, TEXT("Condition")));
        if (Condition && IsCall(Condition->GetOwningNode(), AddReserve))
        {
            const auto Restore = [&bChanged](UEdGraphPin* Output, UEdGraphPin* Fallback)
            {
                if (!Output) return false;
                if (Output->LinkedTo.Num() > 0) return true;
                if (!Connect(Output, Fallback)) return false;
                bChanged = true;
                return true;
            };
            if (Restore(Pin(Gate, UEdGraphSchema_K2::PN_Then), Add) && Restore(Pin(Gate, TEXT("else")), Select))
                return true;
            UE_LOG(LogReditusPauseMenuInstall, Error, TEXT("BP_PartyUI: could not restore a disconnected reserve selection branch."));
            return false;
        }

        const auto* Selection = Next ? Cast<UK2Node_VariableSet>(Next->GetOwningNode()) : nullptr;
        if (!Add || !Next || (Next != Select && (!Selection || Selection->VariableReference.GetMemberName() != TEXT("selectedUnit"))))
        {
            UE_LOG(LogReditusPauseMenuInstall, Error, TEXT("BP_PartyUI: could not locate the living-unit path to AddToParty or Set selectedUnit."));
            return false;
        }

        auto* Check = NewCall(Anchor, StyleFunction(AddReserve), 152, 196);
        auto* Self = NewNode<UK2Node_Self>(Anchor, 48, 248);
        auto* Branch = NewNode<UK2Node_IfThenElse>(Anchor, 340, 96);
        Self->AllocateDefaultPins();
        Branch->AllocateDefaultPins();
        // Keep any reroute at the original execution continuation.
        auto* Continuation = SingleLink(Alive);
        Disconnect(Alive, Continuation);
        if (!Connect(Pin(Self, UEdGraphSchema_K2::PN_Self), Pin(Check, TEXT("View"))) ||
            !Connect(Pin(Check, UEdGraphSchema_K2::PN_ReturnValue), Pin(Branch, TEXT("Condition"))) ||
            !Connect(Alive, Pin(Branch, UEdGraphSchema_K2::PN_Execute)) ||
            !Connect(Pin(Branch, UEdGraphSchema_K2::PN_Then), Add) ||
            !Connect(Pin(Branch, TEXT("else")), Continuation))
        {
            UE_LOG(LogReditusPauseMenuInstall, Error, TEXT("BP_PartyUI: the Blueprint schema rejected the reserve confirmation gate."));
            return false;
        }
        bChanged = true;
        return true;
    }

    bool ConnectPartySwapIDs(UBlueprint* Party, bool& bChanged)
    {
        const auto WireSwap = [Party, &bChanged](const TCHAR* CallID, const TCHAR* BranchID, FName Leg, FName Out, FName InCard)
        {
            const FName Swap(TEXT("SwapWithNewUnit"));
            auto* Call = In(Party, CallID);
            if (!IsCall(Call, Swap))
            {
                auto* Next = TracePartyLink(Pin(In(Party, BranchID), Leg));
                Call = Next ? Next->GetOwningNode() : nullptr;
            }
            return IsCall(Call, Swap) &&
                EnsurePartyID(Pin(Call, TEXT("outUnit")), Out, bChanged) &&
                EnsurePartyID(Pin(Call, TEXT("inUnit")), InCard, bChanged);
        };
        return WireSwap(TEXT("97DD685048748EA27CE9E39443EF211A"), TEXT("E7E7918B46238A5C78518FAF76738757"),
                    UEdGraphSchema_K2::PN_Then, TEXT("highlightedButton"), TEXT("selectedUnit")) &&
               WireSwap(TEXT("9838CC174F19B542965230B06A31F6A8"), TEXT("588534C342876C890E9B58A029280C23"),
                    TEXT("else"), TEXT("selectedUnit"), TEXT("highlightedButton"));
    }

    bool RepairPartyCardIsEmpty(UBlueprint* Card, bool& bChanged)
    {
        auto* Return = FindNode(Card->FunctionGraphs, TEXT("A6C443874D194FC6884E888819AE9A16"));
        auto* Empty = Pin(Return, TEXT("isEmpty"));
        auto* Source = TracePartyLink(Empty);
        if (!Source) return false;

        const FName CompareName(TEXT("EqualEqual_NameName"));
        if (IsCall(Source->GetOwningNode(), CompareName)) return true;
        auto* Legacy = FindNode(Card->FunctionGraphs, TEXT("3C5BBCFF49CF98F888301DB79A92B76F"));
        if (Source->GetOwningNode() != Legacy) return false;

        // The old function reads its unused Not Found input, which defaults to false at the Party call sites.
        const FName CharacterID(TEXT("CharacterID"));
        auto* ID = NewNode<UK2Node_VariableGet>(Return, -455, 145);
        ID->VariableReference.SetSelfMember(CharacterID);
        ID->AllocateDefaultPins();
        auto* Compare = NewCall(Return, UKismetMathLibrary::StaticClass()->FindFunctionByName(CompareName), -245, 82);
        auto* None = Pin(Compare, TEXT("B"));
        if (!None || !Connect(Pin(ID, CharacterID), Pin(Compare, TEXT("A")))) return false;
        None->DefaultValue = TEXT("None");

        Disconnect(SingleLink(Empty), Empty);
        if (!Connect(Pin(Compare, UEdGraphSchema_K2::PN_ReturnValue), Empty)) return false;
        bChanged = true;
        return true;
    }

    bool InstallDestroyInput(UBlueprint* Party, bool& bChanged)
    {
        const FName MenuDetails(TEXT("MenuDetails"));
        UClass* Parent = Party->ParentClass;
        auto* Anchor = In(Party, TEXT("DF332963479F9C07DEF39CBC04536B54"));
        auto* Open = StyleFunction(TEXT("OpenDestroyRobotConfirmation"));
        if (!Anchor || !Parent || !Parent->FindFunctionByName(MenuDetails) || !Open) return false;

        for (auto* Node : Anchor->GetGraph()->Nodes)
            if (auto* Event = Cast<UK2Node_Event>(Node))
                if (Event->EventReference.GetMemberName() == MenuDetails)
                    return InsertCallAfter(Pin(Event, UEdGraphSchema_K2::PN_Then), Open, nullptr, TEXT("View"), bChanged);

        auto* Event = NewNode<UK2Node_Event>(Anchor, 0, 260);
        Event->EventReference.SetExternalMember(MenuDetails, Parent);
        Event->bOverrideFunction = true;
        Event->AllocateDefaultPins();
        return InsertCallAfter(Pin(Event, UEdGraphSchema_K2::PN_Then), Open, nullptr, TEXT("View"), bChanged);
    }

    bool InstallTheme(UBlueprint* Controller, TArray<UBlueprint*>& Changed)
    {
        auto* Party = LoadUI(TEXT("MainMenu"), TEXT("BP_PartyUI"));
        if (!Party) return false;
        bool bPartyChanged = false;
        Party->Modify();
        if (!UseOccupiedPartySlots(Party, bPartyChanged)) return false;
        if (!ConnectPartySwapIDs(Party, bPartyChanged))
        {
            UE_LOG(LogReditusPauseMenuInstall, Error, TEXT("BP_PartyUI: could not wire the active and reserve CharacterIDs for Swap With New Unit."));
            return false;
        }
        const auto LayoutAfter = [&bPartyChanged](UEdGraphPin* Output)
        {
            auto* Next = TracePartyLink(Output);
            return (Next && IsCall(Next->GetOwningNode(), PartyLayout)) ||
                InsertCallAfter(Output, StyleFunction(PartyLayout), nullptr, TEXT("View"), bPartyChanged);
        };
        auto* DisplayEmpty = PartyCall(Party, TEXT("8038BDEB46431198A4016F8E0DC5048C"), TEXT("DisplayEmptySlots"));
        auto* EmptyExec = Pin(DisplayEmpty, UEdGraphSchema_K2::PN_Execute);
        auto* ActiveComplete = EmptyExec && EmptyExec->LinkedTo.Num() > 0
            ? Pin(DisplayEmpty, UEdGraphSchema_K2::PN_Then)
            : Pin(In(Party, TEXT("C603E2E24D1358E2BC3985829BB8AF5A")), TEXT("Completed"));
        auto* ReserveComplete = Pin(In(Party, TEXT("D7DE73A040E9C43FA3334EB96F158347")), TEXT("Completed"));
        if (!LayoutAfter(ActiveComplete) || !LayoutAfter(ReserveComplete))
        {
            UE_LOG(LogReditusPauseMenuInstall, Error, TEXT("BP_PartyUI: could not attach the layout after the active or reserve cards are built."));
            return false;
        }
        if (!InstallDestroyInput(Party, bPartyChanged))
        {
            UE_LOG(LogReditusPauseMenuInstall, Error, TEXT("BP_PartyUI: could not connect the Menu Details input to Destroy Robot."));
            return false;
        }
        if (bPartyChanged) Changed.AddUnique(Party);

        for (const auto& Asset : ThemeOwners)
        {
            auto* Blueprint = LoadUI(Asset.Group, Asset.Name);
            if (!Blueprint)
            {
                UE_LOG(LogReditusPauseMenuInstall, Error, TEXT("Could not load %s."), Asset.Name);
                return false;
            }
            Blueprint->Modify();
            bool bChanged = false;
            if (Blueprint->GetFName() == TEXT("BP_UnitButton") && !RepairPartyCardIsEmpty(Blueprint, bChanged))
            {
                UE_LOG(LogReditusPauseMenuInstall, Error, TEXT("BP_UnitButton: could not update Is Empty to check the card's CharacterID."));
                return false;
            }
            if (!StyleChildren(Blueprint, bChanged)) return false;
            if (Blueprint->GetFName() == TEXT("BP_MenuButton") || Blueprint->GetFName() == TEXT("BP_UnitButton") ||
                Blueprint->GetFName() == TEXT("BP_UnitDetailsSummary"))
                if (!ThemeHighlight(Blueprint, bChanged)) return false;
            if (bChanged) Changed.AddUnique(Blueprint);
        }

        auto* Create = In(Controller, TEXT("2B03607A439F23D0BEF871AAE97E1EB8"));
        bool bChanged = false;
        Controller->Modify();
        if (!InsertCallAfter(Pin(Create, UEdGraphSchema_K2::PN_Then), StyleFunction(RootStyle),
            Pin(Create, UEdGraphSchema_K2::PN_ReturnValue), NAME_None, bChanged)) return false;
        if (bChanged) Changed.AddUnique(Controller);
        return true;
    }

    bool InstallDebugOverdrive(TArray<UBlueprint*>& Changed)
    {
        auto* Battle = LoadObject<UBlueprint>(nullptr, BattleControllerPath);
        auto* Startup = In(Battle, TEXT("7D36A08C41923FDE96F08E9827EF4BC8"));
        auto* Then = Pin(Startup, UEdGraphSchema_K2::PN_Then);
        auto* Existing = SingleLink(Then);
        if (!IsCall(Startup, TEXT("UpdateBattleSpeed")) || !Existing)
        {
            UE_LOG(LogReditusPauseMenuInstall, Error, TEXT("Could not locate the final Update Battle Speed call in StartBattle."));
            return false;
        }
        auto* CurrentSequence = Cast<UK2Node_ExecutionSequence>(Existing->GetOwningNode());
        if (CurrentSequence && CurrentSequence->NodeComment == DebugGraphComment)
            return SingleLink(Pin(CurrentSequence, TEXT("then_0"))) && SingleLink(Pin(CurrentSequence, TEXT("then_1")));

        auto* Library = FindObject<UClass>(nullptr, TEXT("/Script/Chapter1Reditus.ReditusBattleDebugLibrary"));
        auto* ApplyOverdrive = Library ? Library->FindFunctionByName(TEXT("ApplyDebugPartyOverdrive")) : nullptr;
        if (!ApplyOverdrive)
        {
            UE_LOG(LogReditusPauseMenuInstall, Error, TEXT("Could not find the Apply Debug Party Overdrive function. Rebuild the editor target."));
            return false;
        }

        Battle->Modify();
        bool bChanged = false;
        if (!InsertCallAfter(Then, ApplyOverdrive, nullptr, TEXT("BattleController"), bChanged))
        {
            UE_LOG(LogReditusPauseMenuInstall, Error, TEXT("Could not wire Apply Debug Party Overdrive into StartBattle."));
            return false;
        }
        if (bChanged) Changed.AddUnique(Battle);
        return true;
    }

    class FCompileLog final : public FOutputDevice
    {
    public:
        FCompileLog() { if (GLog) GLog->AddOutputDevice(this); }
        ~FCompileLog() override { if (GLog) GLog->RemoveOutputDevice(this); }
        void Serialize(const TCHAR* Message, ELogVerbosity::Type Verbosity, const FName& Category) override
        {
            if (IsInGameThread() && Verbosity == ELogVerbosity::Error && Category == TEXT("LogOutputDevice") &&
                FCString::Strstr(Message, TEXT("Ensure condition failed"))) bEnsure = true;
        }

        bool bEnsure = false;
    };

    bool CompileInstallBlueprint(UBlueprint* Blueprint, const FCompileLog& CompileLog)
    {
        UE_LOG(LogReditusPauseMenuInstall, Display, TEXT("Compiling %s."), *Blueprint->GetPathName());
        FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);
        if (!CompileLog.bEnsure)
            FKismetEditorUtilities::CompileBlueprint(Blueprint, EBlueprintCompileOptions::SkipGarbageCollection);
        if (!CompileLog.bEnsure && Blueprint->Status != BS_Error && IsValid(Blueprint->GeneratedClass)) return true;
        UE_LOG(LogReditusPauseMenuInstall, Error, TEXT("%s failed Blueprint compilation."), *Blueprint->GetName());
        return false;
    }

    #include "ReditusPartyRosterInstall.inl"
    #include "ReditusBattleReserveInstall.inl"

    bool InstallPauseMenuAssets(const FCompileLog& CompileLog)
    {
        auto* Controller = LoadObject<UBlueprint>(nullptr, ControllerPath);
        if (CompileLog.bEnsure) return false;
        if (!Controller || !StyleFunction(RootStyle))
        {
            UE_LOG(LogReditusPauseMenuInstall, Error, TEXT("The pause menu source or player controller could not be loaded."));
            return false;
        }

        bool bSuccess = false;
        {
            const FScopedTransaction Transaction(NSLOCTEXT("ReditusPauseMenu", "Install", "Install pause menu and weapon auto-equip update"));
            if (!Transaction.IsOutstanding()) return false;
            TArray<UBlueprint*> Changed;
            bool bControllerChanged = false;
            Controller->Modify();
            bSuccess = FixAutoEquip(Controller, bControllerChanged) && !CompileLog.bEnsure;
            if (!bSuccess && !CompileLog.bEnsure)
                UE_LOG(LogReditusPauseMenuInstall, Error, TEXT("The Equip Best Weapon On Unit graph does not match the export."));
            if (bSuccess)
            {
                bSuccess = KeepSwappedUnitInReserve(Controller, bControllerChanged);
                if (!bSuccess)
                    UE_LOG(LogReditusPauseMenuInstall, Error, TEXT("BP_JRPGPlayerController: could not keep the outgoing party member in Reserve."));
            }
            if (bSuccess) bSuccess = InstallTheme(Controller, Changed) && !CompileLog.bEnsure;
            if (bControllerChanged) Changed.AddUnique(Controller);
            if (bSuccess)
            {
                bSuccess = InstallPartyRoster(Controller, Changed, CompileLog) && !CompileLog.bEnsure;
                if (!bSuccess && !CompileLog.bEnsure)
                    UE_LOG(LogReditusPauseMenuInstall, Error, TEXT("Could not wire the Party roster and save graphs."));
            }
            if (bSuccess)
            {
                bSuccess = InstallBattleReserveSwap(Controller, Changed) && !CompileLog.bEnsure;
                if (!bSuccess && !CompileLog.bEnsure)
                    UE_LOG(LogReditusPauseMenuInstall, Error, TEXT("Could not wire the battle reserve picker and swap."));
            }
            if (bSuccess) bSuccess = InstallDebugOverdrive(Changed) && !CompileLog.bEnsure;
            if (bSuccess)
            {
                for (auto* Blueprint : Changed)
                {
                    if (!CompileInstallBlueprint(Blueprint, CompileLog))
                    {
                        bSuccess = false;
                        break;
                    }
                }
            }
        }
        // Undo can trigger another compile while the temporary classes are still live.
        if (CompileLog.bEnsure) return false;
        if (!bSuccess)
        {
            const bool bUndone = GEditor->UndoTransaction(false);
            UE_LOG(LogReditusPauseMenuInstall, Error, TEXT("Pause menu installation stopped. Blueprint undo %s."),
                bUndone ? TEXT("succeeded") : TEXT("failed"));
        }
        return bSuccess;
    }

    void InstallPauseMenu()
    {
        if (!GEditor || GEditor->PlayWorld)
        {
            UE_LOG(LogReditusPauseMenuInstall, Error, TEXT("Stop Play before installing the pause menu update."));
            return;
        }
        static bool bNeedsEditorRestart = false;
        if (bNeedsEditorRestart)
        {
            UE_LOG(LogReditusPauseMenuInstall, Error, TEXT("Restart the editor after the previous Blueprint compiler assertion."));
            return;
        }

        // UE 4.27's updated path moves dependent skeleton classes together.
        auto* SkeletonUpdate = IConsoleManager::Get().FindConsoleVariable(TEXT("BP.bEnableSkelReinstUpdate"));
        const bool bEnableForInstall = SkeletonUpdate && SkeletonUpdate->GetInt() == 0;
        const auto Priority = SkeletonUpdate
            ? static_cast<EConsoleVariableFlags>(SkeletonUpdate->GetFlags() & ECVF_SetByMask)
            : ECVF_SetByConstructor;
        if (bEnableForInstall) SkeletonUpdate->Set(1, Priority);
        ON_SCOPE_EXIT
        {
            if (bEnableForInstall) SkeletonUpdate->Set(0, Priority);
        };

        FCompileLog CompileLog;
        const bool bInstalled = InstallPauseMenuAssets(CompileLog);
        if (CompileLog.bEnsure)
        {
            bNeedsEditorRestart = true;
            UE_LOG(LogReditusPauseMenuInstall, Error,
                TEXT("Unreal reported a Blueprint compiler assertion. Leave this install's changes unsaved and restart the editor."));
        }
        else if (bInstalled)
        {
            UE_LOG(LogReditusPauseMenuInstall, Display, TEXT("Pause menu, Party roster, auto-equip and debug Overdrive installed. Choose Save All."));
        }
    }

    FAutoConsoleCommand InstallCommand(TEXT("Reditus.InstallPauseMenu"),
        TEXT("Theme the pause menu, size party cards, and repair weapon auto-equip."),
        FConsoleCommandDelegate::CreateStatic(&InstallPauseMenu));
}
