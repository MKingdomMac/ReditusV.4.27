#include "CoreMinimal.h"
#include "Editor.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Blueprint.h"
#include "FileHelpers.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "K2Node_CallFunction.h"
#include "K2Node_CreateDelegate.h"
#include "K2Node_CustomEvent.h"
#include "K2Node_IfThenElse.h"
#include "K2Node_Self.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/DateTime.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "PaperFlipbook.h"
#include "UObject/MetaData.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

namespace ReditusCaeserTutorialInstall
{
    const FName Version(TEXT("ReditusCaeserTutorialVersion"));
    const FName Impact(TEXT("ReditusCaeserBonusImpact"));
    const FName Finished(TEXT("ReditusCaeserBonusFinished"));
    const FName ApplyHit(TEXT("ApplyCaeserTimedAttackHit"));
    bool bValidLinks = true;

    template <typename T>
    T* Add(UEdGraph* Graph, FName Name, int32 X, int32 Y)
    {
        auto* Node = NewObject<T>(Graph, Name, RF_Transactional);
        Graph->AddNode(Node, false, false);
        Node->CreateNewGuid();
        Node->PostPlacedNewNode();
        Node->NodePosX = X;
        Node->NodePosY = Y;
        return Node;
    }

    UEdGraph* Graph(UBlueprint* BP, FName Name)
    {
        TArray<UEdGraph*> Graphs;
        BP->GetAllGraphs(Graphs);
        for (auto* Candidate : Graphs)
        {
            if (Candidate && Candidate->GetFName() == Name) return Candidate;
        }
        return nullptr;
    }

    UEdGraphNode* Find(UEdGraph* Graph, FName Name)
    {
        if (Graph) for (auto* Node : Graph->Nodes)
        {
            if (Node && Node->GetFName() == Name) return Node;
        }
        return nullptr;
    }

    UEdGraphPin* Pin(UEdGraphNode* Node, FName Name)
    {
        return Node ? Node->FindPin(Name) : nullptr;
    }

    void Link(UEdGraphPin* A, UEdGraphPin* B)
    {
        if (!A || !B || !A->GetOwningNode()->GetGraph()->GetSchema()->TryCreateConnection(A, B))
        {
            bValidLinks = false;
            UE_LOG(LogTemp, Error, TEXT("Caeser tutorial link failed: %s.%s to %s.%s"),
                *GetNameSafe(A ? A->GetOwningNode() : nullptr), A ? *A->PinName.ToString() : TEXT("-"),
                *GetNameSafe(B ? B->GetOwningNode() : nullptr), B ? *B->PinName.ToString() : TEXT("-"));
        }
    }

    UK2Node_CallFunction* Call(UEdGraph* Graph, UClass* Owner, FName Function, FName Name, int32 X, int32 Y)
    {
        auto* Target = Owner ? Owner->FindFunctionByName(Function) : nullptr;
        if (!Target)
        {
            bValidLinks = false;
            return nullptr;
        }
        auto* Node = Add<UK2Node_CallFunction>(Graph, Name, X, Y);
        Node->SetFromFunction(Target);
        Node->AllocateDefaultPins();
        return Node;
    }

    UK2Node_CustomEvent* Event(UEdGraph* Graph, FName Name, int32 X, int32 Y)
    {
        auto* Node = Add<UK2Node_CustomEvent>(Graph, NAME_None, X, Y);
        Node->CustomFunctionName = Name;
        Node->AllocateDefaultPins();
        return Node;
    }

    UEdGraphPin* Self(UEdGraph* Graph, FName Name, int32 X, int32 Y)
    {
        auto* Node = Add<UK2Node_Self>(Graph, Name, X, Y);
        Node->AllocateDefaultPins();
        return Pin(Node, TEXT("self"));
    }

    bool HasLink(UEdGraphPin* From, UEdGraphPin* To)
    {
        return From && To && From->LinkedTo.Contains(To);
    }

    bool Save(UBlueprint* BP, const TCHAR* InstalledVersion)
    {
        FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
        FKismetEditorUtilities::CompileBlueprint(BP);
        if (BP->Status == BS_Error) return false;
        BP->GetOutermost()->GetMetaData()->SetValue(BP, Version, InstalledVersion);
        BP->MarkPackageDirty();
        return UEditorLoadingAndSavingUtils::SavePackages({BP->GetOutermost()}, true);
    }

    bool AddSaveFlags(UBlueprint* BP)
    {
        FEdGraphPinType Bool;
        Bool.PinCategory = UEdGraphSchema_K2::PC_Boolean;
        for (const FName Name : {FName(TEXT("CaeserBonusAttackTutorialCompleted")), FName(TEXT("WeaponMasteryTutorialCompleted"))})
        {
            if (FBlueprintEditorUtils::FindNewVariableIndex(BP, Name) == INDEX_NONE &&
                !FBlueprintEditorUtils::AddMemberVariable(BP, Name, Bool, TEXT("false")))
            {
                return false;
            }
            auto& Variable = BP->NewVariables[FBlueprintEditorUtils::FindNewVariableIndex(BP, Name)];
            Variable.PropertyFlags |= CPF_SaveGame;
            Variable.Category = FText::FromString(TEXT("Tutorials"));
        }
        return true;
    }

    bool InstallUnit(UBlueprint* BP, UClass* Library)
    {
        auto* G = Graph(BP, TEXT("EventGraph"));
        auto* Cue = Pin(Find(G, TEXT("K2Node_VariableSet_163")), TEXT("then"));
        auto* Speed = Pin(Find(G, TEXT("K2Node_IfThenElse_34")), TEXT("execute"));
        auto* Accepted = Pin(Find(G, TEXT("K2Node_VariableSet_164")), TEXT("then"));
        auto* Legacy = Pin(Find(G, TEXT("K2Node_CallFunction_7")), TEXT("execute"));
        auto* Damage = Find(G, TEXT("K2Node_CallFunction_182"));
        if (!HasLink(Cue, Speed) || !HasLink(Accepted, Legacy) ||
            !HasLink(Pin(Find(G, TEXT("K2Node_CallFunction_188")), TEXT("then")), Pin(Damage, TEXT("execute"))))
        {
            return false;
        }
        auto* AtCue = Call(G, Library, TEXT("TeachCaeserBonusAtOpenWindow"), TEXT("CaeserTutorial_AtWindow"),
            Cue->GetOwningNode()->NodePosX + 260, Cue->GetOwningNode()->NodePosY - 150);
        auto* Queue = Call(G, Library, TEXT("QueueCaeserBonusAttack"), TEXT("CaeserTutorial_AcceptedPress"),
            Accepted->GetOwningNode()->NodePosX + 260, Accepted->GetOwningNode()->NodePosY - 160);
        auto* Branch = Add<UK2Node_IfThenElse>(G, TEXT("CaeserTutorial_UseAnimationImpact"), Queue->NodePosX + 280, Queue->NodePosY);
        Branch->AllocateDefaultPins();
        Pin(AtCue, TEXT("Prompt"))->DefaultTextValue = NSLOCTEXT("ReditusBattleTutorial", "CaeserBonusPrompt", "Press for a bonus attack");
        Pin(AtCue, TEXT("bTeach"))->DefaultValue = TEXT("true");
        auto* Unit = Self(G, TEXT("CaeserTutorial_Unit"), AtCue->NodePosX, AtCue->NodePosY + 200);
        Cue->BreakLinkTo(Speed);
        Link(Cue, Pin(AtCue, TEXT("execute")));
        Link(Unit, Pin(AtCue, TEXT("Attacker")));
        Link(Pin(AtCue, TEXT("then")), Speed);
        Accepted->BreakLinkTo(Legacy);
        Link(Accepted, Pin(Queue, TEXT("execute")));
        Link(Unit, Pin(Queue, TEXT("Attacker")));
        Link(Pin(Queue, TEXT("then")), Branch->GetExecPin());
        Link(Pin(Queue, TEXT("ReturnValue")), Branch->GetConditionPin());
        Link(Branch->GetElsePin(), Legacy);
        auto* Apply = Event(G, ApplyHit, Damage->NodePosX - 260, Damage->NodePosY + 185);
        Link(Pin(Apply, TEXT("then")), Pin(Damage, TEXT("execute")));
        return bValidLinks;
    }

    UObject* ReadObject(const UObject* Owner, FName Name)
    {
        auto* Field = Owner ? FindFProperty<FObjectPropertyBase>(Owner->GetClass(), Name) : nullptr;
        return Field ? Field->GetObjectPropertyValue_InContainer(Owner) : nullptr;
    }

    bool SetBonusNotifies(UEdGraphNode* Node)
    {
        const auto* Data = Node ? FindFProperty<FStructProperty>(Node->GetClass(), TEXT("Node")) : nullptr;
        const auto* Notifies = Data ? FindFProperty<FArrayProperty>(Data->Struct, TEXT("NotifyEvents")) : nullptr;
        const auto* Entry = Notifies ? CastField<FStructProperty>(Notifies->Inner) : nullptr;
        const auto* Name = Entry ? FindFProperty<FNameProperty>(Entry->Struct, TEXT("NotifyName")) : nullptr;
        const auto* Enabled = Entry ? FindFProperty<FBoolProperty>(Entry->Struct, TEXT("bEnabled")) : nullptr;
        const auto* Offset = Entry ? FindFProperty<FFloatProperty>(Entry->Struct, TEXT("NormalisedTriggerOffset")) : nullptr;
        const auto* Flipbook = Data ? FindFProperty<FObjectPropertyBase>(Data->Struct, TEXT("AssetFlipbook")) : nullptr;
        if (!Name || !Enabled || !Offset || !Flipbook) return false;
        void* AssetData = Data->ContainerPtrToValuePtr<void>(Node);
        auto* Art = Cast<UPaperFlipbook>(Flipbook->GetObjectPropertyValue_InContainer(AssetData));
        if (!Art || Art->GetTotalDuration() <= 0.f) return false;
        Node->Modify();
        FScriptArrayHelper Events(Notifies, Notifies->ContainerPtrToValuePtr<void>(AssetData));
        int32 Hit = INDEX_NONE;
        for (int32 Index = 0; Index < Events.Num(); ++Index)
        {
            const FName Current = Name->GetPropertyValue_InContainer(Events.GetRawPtr(Index));
            if (Current == TEXT("CaeserAttackNotify") || Current == TEXT("IllAttackNotify"))
            {
                Hit = Index;
                break;
            }
        }
        if (Hit == INDEX_NONE)
        {
            Hit = Events.AddValue();
            Offset->SetPropertyValue_InContainer(Events.GetRawPtr(Hit), .42f);
        }
        Name->SetPropertyValue_InContainer(Events.GetRawPtr(Hit), Impact);
        Enabled->SetPropertyValue_InContainer(Events.GetRawPtr(Hit), true);
        void* End = Events.GetRawPtr(Events.AddValue());
        Name->SetPropertyValue_InContainer(End, Finished);
        Enabled->SetPropertyValue_InContainer(End, true);
        Offset->SetPropertyValue_InContainer(End, .84f);
        UE_LOG(LogTemp, Display, TEXT("Caeser follow-up %s: %d frames, impact at %.2f, continuation at .84."),
            *Art->GetName(), Art->GetNumFrames(), Offset->GetPropertyValue_InContainer(Events.GetRawPtr(Hit)));
        return true;
    }

    bool InstallAnimation(UBlueprint* BP, UClass* UnitClass, UClass* Library)
    {
        auto* G = Graph(BP, TEXT("EventGraph"));
        auto* Unit = Pin(Find(G, TEXT("K2Node_DynamicCast_1")), TEXT("AsBP Player Unit Base"));
        auto* Machine = Graph(BP, TEXT("New Sprite State Machine"));
        auto* NormalTransition = Find(Machine, TEXT("Pixel2DAnimStateTransitionNode_178"));
        auto* AlternateTransition = Find(Machine, TEXT("Pixel2DAnimStateTransitionNode_203"));
        auto* AlternateRule = Cast<UEdGraph>(ReadObject(AlternateTransition, TEXT("BoundGraph")));
        auto* SwordOnly = Pin(Find(AlternateRule, TEXT("K2Node_CommutativeAssociativeBinaryOperator_0")), TEXT("B"));
        if (!Unit || !NormalTransition || !AlternateTransition || !SwordOnly || SwordOnly->LinkedTo.Num() != 1)
        {
            return false;
        }
        for (auto* Transition : {NormalTransition, AlternateTransition})
        {
            const auto* Priority = FindFProperty<FIntProperty>(Transition->GetClass(), TEXT("PriorityOrder"));
            if (!Priority) return false;
            Transition->Modify();
            Priority->SetPropertyValue_InContainer(Transition, 0);
        }
        // The accepted attack already identifies the character and active melee swing.
        // The alternate sword pose must also work with the data-table weapon enum.
        SwordOnly->BreakAllPinLinks();
        SwordOnly->DefaultValue = TEXT("true");
        if (!SetBonusNotifies(Find(Graph(BP, TEXT("BonusAttack_1")), TEXT("Pixel2DAnimGraphNode_AssetSprite_18"))) ||
            !SetBonusNotifies(Find(Graph(BP, TEXT("BonusAttack_1_1")), TEXT("Pixel2DAnimGraphNode_AssetSprite_17"))))
        {
            return false;
        }
        auto* Anchor = Find(G, TEXT("K2Node_PixelEvent_15"));
        const int32 X = Anchor->NodePosX;
        const int32 Y = Anchor->NodePosY + 430;
        auto* Hit = Event(G, Impact, X, Y);
        auto* Allow = Call(G, Library, TEXT("ConsumeCaeserBonusImpact"), TEXT("CaeserTutorial_ConfirmImpact"), X + 265, Y);
        auto* Branch = Add<UK2Node_IfThenElse>(G, TEXT("CaeserTutorial_ImpactOnce"), X + 560, Y);
        Branch->AllocateDefaultPins();
        auto* Damage = Call(G, UnitClass, ApplyHit, TEXT("CaeserTutorial_ApplyBonusHit"), X + 800, Y);
        Link(Pin(Hit, TEXT("then")), Pin(Allow, TEXT("execute")));
        Link(Unit, Pin(Allow, TEXT("Attacker")));
        Link(Pin(Allow, TEXT("then")), Branch->GetExecPin());
        Link(Pin(Allow, TEXT("ReturnValue")), Branch->GetConditionPin());
        Link(Branch->GetThenPin(), Pin(Damage, TEXT("execute")));
        Link(Unit, Pin(Damage, TEXT("self")));
        auto* End = Event(G, Finished, X, Y + 250);
        auto* Release = Call(G, Library, TEXT("FinishCaeserBonusAttack"), TEXT("CaeserTutorial_EndBonus"), X + 265, Y + 250);
        Link(Pin(End, TEXT("then")), Pin(Release, TEXT("execute")));
        Link(Unit, Pin(Release, TEXT("Attacker")));
        return bValidLinks;
    }

    bool AddReturnGate(UEdGraph* Graph, UClass* Library, UEdGraphPin* From, UEdGraphPin* To,
        FName EventName, FName CallName, FName DelegateName, UEdGraphPin* Controller)
    {
        if (!HasLink(From, To)) return false;
        const int32 X = To->GetOwningNode()->NodePosX;
        const int32 Y = To->GetOwningNode()->NodePosY;
        auto* Ready = Event(Graph, EventName, X - 260, Y + 150);
        auto* Wait = Call(Graph, Library, TEXT("ContinueAfterCaeserBonusAttack"), CallName, X - 440, Y - 160);
        auto* Delegate = Add<UK2Node_CreateDelegate>(Graph, DelegateName, X - 710, Y - 55);
        Delegate->AllocateDefaultPins();
        From->BreakLinkTo(To);
        Link(From, Pin(Wait, TEXT("execute")));
        Link(Controller, Pin(Wait, TEXT("BattleController")));
        Link(Controller, Delegate->GetObjectInPin());
        Link(Delegate->GetDelegateOutPin(), Pin(Wait, TEXT("ContinueAttack")));
        Delegate->SetFunction(EventName);
        Link(Pin(Ready, TEXT("then")), To);
        return bValidLinks;
    }

    bool InstallReturn(UBlueprint* BP, UClass* Library)
    {
        auto* G = Graph(BP, TEXT("EventGraph"));
        auto* Delay = Find(G, TEXT("K2Node_CallFunction_325"));
        if (!Delay) return false;
        auto* Controller = Self(G, TEXT("CaeserTutorial_Battle"), Delay->NodePosX, Delay->NodePosY - 240);
        return AddReturnGate(G, Library, Pin(Delay, TEXT("then")), Pin(Find(G, TEXT("K2Node_IfThenElse_46")), TEXT("execute")),
            TEXT("ContinueMeleeAfterCaeserBonus"), TEXT("CaeserTutorial_WaitForSlash"), TEXT("CaeserTutorial_ReturnDelegate"), Controller) &&
            AddReturnGate(G, Library, Pin(Find(G, TEXT("K2Node_Knot_131")), TEXT("OutputPin")),
                Pin(Find(G, TEXT("K2Node_CallFunction_365")), TEXT("execute")), TEXT("ReturnAfterDefeatingMeleeTarget"),
                TEXT("CaeserTutorial_WaitBeforeEarlyReturn"), TEXT("CaeserTutorial_EarlyReturnDelegate"), Controller);
    }

    bool InstallMastery(UBlueprint* BP, UClass* Library)
    {
        auto* G = Graph(BP, TEXT("Sequencer Events"));
        auto* Teach = Find(G, TEXT("CaeserTutorial_WeaponMastery"));
        if (!Teach)
        {
            auto* Start = Find(G, TEXT("K2Node_CallFunction_29"));
            auto* Equip = Find(G, TEXT("K2Node_CallFunction_31"));
            auto* Controller = Pin(Start, TEXT("self"));
            auto* Then = Pin(Start, TEXT("then"));
            auto* Equipment = Pin(Equip, TEXT("equipment"));
            if (!Controller || Controller->LinkedTo.Num() != 1 || !Then || Then->LinkedTo.Num() ||
                !Equipment || Equipment->DefaultValue != TEXT("JugarRifle"))
            {
                return false;
            }
            Teach = Call(G, Library, TEXT("QueueWeaponMasteryTutorial"), TEXT("CaeserTutorial_WeaponMastery"),
                Start->NodePosX + 330, Start->NodePosY);
            Link(Then, Pin(Teach, TEXT("execute")));
            Link(Controller->LinkedTo[0], Pin(Teach, TEXT("BattleController")));
        }
        auto* Title = Pin(Teach, TEXT("Title"));
        auto* Message = Pin(Teach, TEXT("Message"));
        if (!Title || !Message) return false;
        Teach->Modify();
        Title->DefaultTextValue = NSLOCTEXT("ReditusBattleTutorial", "EquipmentMasteryTitle", "Equipment skills");
        Message->DefaultTextValue = NSLOCTEXT("ReditusBattleTutorial", "EquipmentMasteryBody",
            "Some equipment grants skills while equipped. For example, the Jugar Rifle gives you Focus Shot.\n\n"
            "Win battles with the item equipped to earn mastery points toward its skills. Once a character earns enough points for a skill, they learn it permanently and can use it after changing equipment.");
        return bValidLinks;
    }

    void Install()
    {
        if (!GEditor || GEditor->PlayWorld) return;
        auto* Library = FindObject<UClass>(nullptr, TEXT("/Script/Chapter1Reditus.ReditusMovementPromptLibrary"));
        if (!Library || !Library->FindFunctionByName(TEXT("TeachCaeserBonusAtOpenWindow"))) return;
        const TCHAR* const Paths[] = {
            TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGSaveGame.BP_JRPGSaveGame"),
            TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/PlayerUnits/BP_PlayerUnitBase.BP_PlayerUnitBase"),
            TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/PlayerUnits/AnimBP/Caeser-AnimBattleBP.Caeser-AnimBattleBP"),
            TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleController.BP_BattleController"),
            TEXT("/Game/Sequence/AugustusAlmostDead.AugustusAlmostDead:SequenceDirector")};
        TArray<TStrongObjectPtr<UBlueprint>> Assets;
        for (const auto* Path : Paths)
        {
            auto* BP = LoadObject<UBlueprint>(nullptr, Path);
            if (!BP)
            {
                UE_LOG(LogTemp, Error, TEXT("Caeser tutorial asset missing: %s"), Path);
                return;
            }
            Assets.Emplace(BP);
        }
        const FString Backup = FPaths::ProjectSavedDir() / TEXT("ReditusBonusTutorial") /
            FDateTime::Now().ToString(TEXT("Patch_%Y%m%d_%H%M%S"));
        const auto InstalledVersion = [](int32 Index) { return Index == 4 ? TEXT("2") : TEXT("1"); };
        const auto Installed = [&InstalledVersion](const UBlueprint* BP, int32 Index)
        {
            return FString(BP->GetOutermost()->GetMetaData()->GetValue(BP, Version)) == InstalledVersion(Index);
        };
        for (int32 Index = 0; Index < Assets.Num(); ++Index)
        {
            const auto& BP = Assets[Index];
            if (Installed(BP.Get(), Index)) continue;
            FString Source;
            if (!FPackageName::DoesPackageExist(BP->GetOutermost()->GetName(), nullptr, &Source)) return;
            const FString Dest = Backup / BP->GetOutermost()->GetName().Mid(1) + FPaths::GetExtension(Source, true);
            IFileManager::Get().MakeDirectory(*FPaths::GetPath(Dest), true);
            if (IFileManager::Get().Copy(*Dest, *Source, false) != COPY_OK) return;
        }
        for (int32 Index = 0; Index < Assets.Num(); ++Index)
        {
            auto* BP = Assets[Index].Get();
            if (Installed(BP, Index)) continue;
            BP->Modify();
            bValidLinks = true;
            bool bInstalled = false;
            switch (Index)
            {
                case 0: bInstalled = AddSaveFlags(BP); break;
                case 1: bInstalled = InstallUnit(BP, Library); break;
                case 2: bInstalled = InstallAnimation(BP, Assets[1]->GeneratedClass, Library); break;
                case 3: bInstalled = InstallReturn(BP, Library); break;
                case 4: bInstalled = InstallMastery(BP, Library); break;
            }
            if (!bInstalled || !Save(BP, InstalledVersion(Index)))
            {
                UE_LOG(LogTemp, Error, TEXT("Caeser tutorial could not compile and save %s. Backup: %s"), *BP->GetPathName(), *Backup);
                return;
            }
            UE_LOG(LogTemp, Display, TEXT("Saved Caeser tutorial hooks in %s."), *BP->GetPathName());
        }
        UE_LOG(LogTemp, Display, TEXT("REDITUS_CAESER_TUTORIAL_SAVED"));
    }
}

static FAutoConsoleCommand ReditusCaeserTutorialInstallCommand(
    TEXT("Reditus.InstallCaeserTutorials"), TEXT("Install and save the editable Caeser timed attack and Jugar Rifle mastery lessons."),
    FConsoleCommandDelegate::CreateStatic(&ReditusCaeserTutorialInstall::Install));
