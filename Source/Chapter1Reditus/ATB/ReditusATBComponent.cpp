#include "ReditusATBComponent.h"
#include "Components/TimelineComponent.h"
#include "Pixel2DAnimInstance.h"
#include "Pixel2DAnimNode_AssetSprite.h"
#include "Pixel2DComponent.h"
#include "PaperFlipbook.h"
#include "ReditusBlockNotify.h"
#include "../ReditusWebTrap.h"
#include "../ReditusDifficultyRules.h"
#include "../ReditusSkillRequirements.h"
#include "../Presentation/ReditusAmpPresentationComponent.h"
#include "ReditusHackTargeting.h"
#include "ReditusATBCore.h"
#include "ReditusAmpRules.h"
#include "ReditusBanditFinale.h"
#include "ReditusEnemyOverdriveComponent.h"
#include "ReditusEnemyCombatAIComponent.h"
#include "ReditusFirstBattleRescue.h"
#include "../UI/ReditusBattleHUDPresenterComponent.h"
#include "../ReditusEnemyPhaseComponent.h"
#include "../Data/ReditusEnemyRows.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleSystemComponent.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UnrealType.h"
#include "UObject/StructOnScope.h"
#include "ReditusStormOpening.h"
#include "../Data/ReditusEnemyDefinition.h"
#include "../UI/ReditusTutorialPrivate.h"
#include "../UI/ReditusMovementPrompt.h"
#include "../UI/ReditusPartyRosterView.h"
#include "ReditusTableBuffLibrary.h"

namespace ReditusStorm
{
    static TMap<TWeakObjectPtr<UReditusATBComponent>,FOpening> Openings;

    FOpening* Find(UReditusATBComponent* Clock)
    {
        return Clock ? Openings.Find(Clock) : nullptr;
    }

    FOpening* InWorld(const UWorld* World)
    {
        for (auto& Pair:Openings)
            if (Pair.Key.IsValid() && Pair.Key->GetWorld()==World) return &Pair.Value;
        return nullptr;
    }

    static int32* Int(AActor* Unit,FName Name)
    {
        auto* Prop=IsValid(Unit) ? FindFProperty<FIntProperty>(Unit->GetClass(),Name) : nullptr;
        return Prop ? Prop->ContainerPtrToValuePtr<int32>(Unit) : nullptr;
    }

    static FNumericProperty* Element(AActor* Unit,void*& Storage)
    {
        auto* Field=FindFProperty<FProperty>(Unit->GetClass(),TEXT("AttackElement"));
        if (!Field) return nullptr;
        Storage=Field->ContainerPtrToValuePtr<void>(Unit);
        if (auto* Enum=CastField<FEnumProperty>(Field)) return Enum->GetUnderlyingProperty();
        return CastField<FByteProperty>(Field);
    }

    static void Restore(FOpening& State)
    {
        AActor* Air=State.Airloft.Get();
        if (!Air || State.bBait) return;
        if (int32* Hit=Int(Air,TEXT("hit"))) *Hit=State.OriginalHit;
        void* Storage=nullptr;
        if (auto* Field=Element(Air,Storage)) Field->SetIntPropertyValue(Storage,State.OriginalElement);
    }

    void End(UReditusATBComponent* Clock)
    {
        if (auto* State=Find(Clock)) Restore(*State);
        Openings.Remove(Clock);
    }

    static void Begin(UReditusATBComponent& Clock)
    {
        for (auto It=Openings.CreateIterator();It;++It) if (!It.Key().IsValid()) It.RemoveCurrent();
        auto* World=Clock.GetWorld();
        if (!World || !World->GetMapName().EndsWith(TEXT("Heremus"))) return;
        FOpening State;
        State.Clock=&Clock;
        bool bAugustus=false;
        int32 Enemies=0;
        for (const auto& View:Clock.GetUnitStates())
        {
            auto* Unit=View.Unit;
            if (!IsValid(Unit)) continue;
            auto* Character=FindFProperty<FNameProperty>(Unit->GetClass(),TEXT("CharacterID"));
            const FName ID=Character ? Character->GetPropertyValue_InContainer(Unit) : NAME_None;
            if (ID==TEXT("Airloft")) State.Airloft=Unit;
            if (ID==TEXT("Caeser")) State.Caeser=Unit;
            if (ID==TEXT("Augustus")) bAugustus=true;
            if (auto* Enemy=FindFProperty<FNameProperty>(Unit->GetClass(),TEXT("EnemyID")))
            {
                ++Enemies;
                if (Enemy->GetPropertyValue_InContainer(Unit)==TEXT("DeathBoarTutorial") ||
                    Unit->GetClass()->GetFName()==TEXT("BP_DeathBoarTutorial_C")) State.Boar=Unit;
            }
        }
        if (!State.Airloft.IsValid() || !State.Caeser.IsValid() || !State.Boar.IsValid() || !bAugustus || Enemies!=1) return;
        APlayerController* Player=nullptr;
        auto* Lessons=ReditusMovementPrompt::FindSubsystem(Clock.GetOwner(),Player);
        if (!Lessons || Lessons->AreTutorialsSuppressed() || !Player ||
            !Clock.GetOwner()->FindComponentByClass<UReditusBattleHUDPresenterComponent>()) return;
        auto* Air=State.Airloft.Get();
        auto* Hit=Int(Air,TEXT("hit"));
        auto* Capacity=Int(Air,TEXT("MaxExhaustionPoints"));
        void* Storage=nullptr;
        auto* Field=Element(Air,Storage);
        if (!Hit || !Field || !Capacity || *Capacity<2 || !Int(Air,TEXT("TotalAmpPoints")) ||
            !Int(State.Caeser.Get(),TEXT("currentMP"))) return;
        // Match Fire Shot for this opening only, including saves with another weapon.
        State.OriginalHit=*Hit;
        State.OriginalElement=Field->GetSignedIntPropertyValue(Storage);
        *Hit=FMath::Max(999,*Hit);
        Field->SetIntPropertyValue(Storage,int64(EReditusElementAffinity::Fire));
        Openings.Add(&Clock,State);
    }

    int32 GuardOpeningHit(AActor* Unit,int32 RequestedHP)
    {
        if (!IsValid(Unit) || !Openings.Num()) return RequestedHP;
        auto* State=InWorld(Unit->GetWorld());
        if (!State || State->bBait || State->Boar.Get()!=Unit) return RequestedHP;
        auto* Current=Int(Unit,TEXT("currentHP"));
        if (Current && RequestedHP<*Current && State->Clock->GetUnitState(State->Airloft.Get()).Phase==EReditusATBPhase::Executing)
        {
            State->bHit=true;
            return FMath::Max(1,RequestedHP); // Keep the tutorial target alive for Rage Bait.
        }
        return RequestedHP;
    }

    static void FinishTurn(UReditusATBComponent& Clock,AActor* Unit)
    {
        auto* State=Find(&Clock);
        if (!State || State->Speaker()!=Unit) return;
        auto* Air=State->Airloft.Get();
        auto* Tank=State->Caeser.Get();
        auto* Owner=Clock.GetOwner();
        if (!Air || !Tank || !State->Boar.IsValid()) { End(&Clock); return; }
        auto Aggro=[](AActor* Actor,FName Name)->float* {
            auto* P=FindFProperty<FFloatProperty>(Actor->GetClass(),Name);
            return P ? P->ContainerPtrToValuePtr<float>(Actor) : nullptr;
        };
        float* Total=Aggro(Owner,TEXT("Player Party Aggro"));
        float* Shooter=Aggro(Air,TEXT("Unit Aggro"));
        float* Defender=Aggro(Tank,TEXT("Unit Aggro"));
        if (!State->bBait)
        {
            if (!State->bHit) return; // A cancelled first action cannot advance the lesson.
            if (Total && Shooter)
            {
                const float Other=FMath::Max(0.f,*Total-*Shooter);
                *Shooter=FMath::Max(*Shooter,Other*5.f+1.f);
                *Total=Other+*Shooter;
            }
            Restore(*State);
            State->bBait=true;
        }
        else
        {
            if (UReditusTableBuffLibrary::GetAggroFocusTarget(Owner)!=Tank) return;
            if (Shooter && Defender)
            {
                *Defender+=*Shooter;
                *Shooter=0.f;
            }
            End(&Clock);
        }
    }
}

namespace
{
    bool IsLegacyPlayer(const AActor* Unit)
    {
        if (!IsValid(Unit)) return false;
        for (const UClass* Type=Unit->GetClass(); Type; Type=Type->GetSuperClass())
            if (Type->GetPathName()==TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/PlayerUnits/BP_PlayerUnitBase.BP_PlayerUnitBase_C")) return true;
        return false;
    }
    TArray<AActor*> ActorList(UObject* Object,FName Name)
    {
        TArray<AActor*> Result;
        auto* Field=IsValid(Object) ? FindFProperty<FArrayProperty>(Object->GetClass(),Name) : nullptr;
        const auto* Item=Field ? CastField<FObjectPropertyBase>(Field->Inner) : nullptr;
        if (!Item) return Result;
        FScriptArrayHelper Array(Field,Field->ContainerPtrToValuePtr<void>(Object));
        for (int32 Index=0; Index<Array.Num(); ++Index)
            if (auto* Actor=Cast<AActor>(Item->GetObjectPropertyValue(Array.GetRawPtr(Index)))) Result.AddUnique(Actor);
        return Result;
    }
    const FName ActiveHackTargetMode(TEXT("HackRecruitmentStarted"));

    bool BeginQueuedHack(AActor* BattleController, const FReditusATBAction& Action)
    {
        if (!IsValid(BattleController) || !IsLegacyPlayer(Action.Unit) || Action.Targets.Num()!=1 ||
            ReditusHackTargeting::HasFlag(Action.Unit,TEXT("Is Confused")) ||
            ReditusHackTargeting::HasFlag(Action.Unit,TEXT("IsBerserk??"))) return false;

        const auto* EncounterField=FindFProperty<FObjectPropertyBase>(BattleController->GetClass(),TEXT("currentBattle"));
        UObject* Encounter=EncounterField ? EncounterField->GetObjectPropertyValue_InContainer(BattleController) : nullptr;
        UObject* Player=ReditusHackTargeting::PlayerController(BattleController);
        AActor* Target=Action.Targets[0];
        // Keep the confirmed robot. If it has left battle or its status has
        // changed, return the turn instead of opening a different dialogue.
        return ActorList(Encounter,TEXT("enemyUnits")).Contains(Target) &&
            ReditusHackTargeting::CanChooseTarget(Target,Player) &&
            UReditusPartyRosterView::CanRecruitRobot(Player) &&
            ReditusHackTargeting::SetRecruitmentActive(Player,true);
    }

    void FinishQueuedHack(AActor* BattleController, const FReditusATBAction& Action)
    {
        if (Action.TargetMode==ActiveHackTargetMode)
            ReditusHackTargeting::SetRecruitmentActive(ReditusHackTargeting::PlayerController(BattleController),false);
    }

    double ReadNumber(const UObject* Object,FName PropertyName,double Fallback)
    {
        if (!IsValid(Object)) return Fallback;
        const FNumericProperty* Value=FindFProperty<FNumericProperty>(Object->GetClass(),PropertyName);
        if (!Value) return Fallback;
        const void* Address=Value->ContainerPtrToValuePtr<void>(Object);
        return Value->IsInteger() ? static_cast<double>(Value->GetSignedIntPropertyValue(Address)) : Value->GetFloatingPointPropertyValue(Address);
    }

    void InitializeMissingPlayerStaminaCap(AActor* Unit)
    {
        const auto* Maximum = FindFProperty<FIntProperty>(Unit->GetClass(), TEXT("MaxStamina"));
        const auto* Current = FindFProperty<FIntProperty>(Unit->GetClass(), TEXT("CurrentStamina"));
        if (!Maximum || !Current || Maximum->GetPropertyValue_InContainer(Unit) > 0) return;

        // InitializePlayerUnitID puts the party row's Max Stamina in CurrentStamina.
        // Legacy stagger expiry restores CurrentStamina from the separate MaxStamina field.
        const int32 StartingStamina = Current->GetPropertyValue_InContainer(Unit);
        if (StartingStamina > 0) Maximum->SetPropertyValue_InContainer(Unit, StartingStamina);
    }

    bool ReadBool(const UObject* Object,FName PropertyName)
    {
        const FBoolProperty* Value=IsValid(Object) ? FindFProperty<FBoolProperty>(Object->GetClass(),PropertyName) : nullptr;
        return Value && Value->GetPropertyValue_InContainer(Object);
    }

    const FName ConfusionActionMode(TEXT("Confusion"));

    bool IsConfusedPlayer(const AActor* Unit)
    {
        return IsLegacyPlayer(Unit) && ReadBool(Unit,TEXT("Is Confused"));
    }

    FName ChooseLegacyConfusionSkill(AActor* Unit)
    {
        // Keep the authored Blueprint's skill selection, including its attack fallback.
        UFunction* Function=Unit->FindFunction(TEXT("GetRandomSkill"));
        const auto* Result=Function ? FindFProperty<FNameProperty>(Function,TEXT("Skill")) : nullptr;
        if (!Result || Function->NumParms!=1 || !Result->HasAnyPropertyFlags(CPF_OutParm)) return NAME_None;
        FStructOnScope Params(Function);
        Unit->ProcessEvent(Function,Params.GetStructMemory());
        return Result->GetPropertyValue_InContainer(Params.GetStructMemory());
    }

    bool ResolveAffordableConfusionSkill(AActor* Unit,FName ID,TSubclassOf<AActor>& SkillClass)
    {
        if (ID.IsNone() || ReditusSkillRequirements::MissingRangedWeapon(Unit,ID)) return false;
        UClass* Library=LoadClass<UObject>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGFunctionLibrary.BP_JRPGFunctionLibrary_C"));
        UObject* Defaults=Library ? Library->GetDefaultObject() : nullptr;
        UFunction* Function=Defaults ? Defaults->FindFunction(TEXT("GetSkillDefinition")) : nullptr;
        const auto* Input=Function ? FindFProperty<FNameProperty>(Function,TEXT("Skill ID")) : nullptr;
        const auto* Context=Function ? FindFProperty<FObjectPropertyBase>(Function,TEXT("__WorldContext")) : nullptr;
        const auto* Found=Function ? FindFProperty<FBoolProperty>(Function,TEXT("Found")) : nullptr;
        const auto* Row=Function ? FindFProperty<FStructProperty>(Function,TEXT("EquipmentDefinitions")) : nullptr;
        if (!Input || !Context || !Found || !Row || Function->NumParms!=4) return false;
        FStructOnScope Params(Function);
        void* Memory=Params.GetStructMemory();
        Input->SetPropertyValue_InContainer(Memory,ID);
        Context->SetObjectPropertyValue_InContainer(Memory,Unit);
        Defaults->ProcessEvent(Function,Memory);
        if (!Found->GetPropertyValue_InContainer(Memory)) return false;

        const void* Data=Row->ContainerPtrToValuePtr<void>(Memory);
        const FIntProperty* Cost=nullptr;
        const FClassProperty* Legacy=nullptr;
        for (TFieldIterator<FProperty> It(Row->Struct); It; ++It)
        {
            const FString Name=It->GetName();
            if (Name==TEXT("MPCost") || Name.StartsWith(TEXT("MPCost_"))) Cost=CastField<FIntProperty>(*It);
            if (Name==TEXT("LegacySkill") || Name.StartsWith(TEXT("LegacySkill_"))) Legacy=CastField<FClassProperty>(*It);
        }
        UClass* Type=Legacy ? Cast<UClass>(Legacy->GetObjectPropertyValue_InContainer(Data)) : nullptr;
        if (!Cost || !Type || !Type->IsChildOf(AActor::StaticClass()) ||
            FMath::Max(0,Cost->GetPropertyValue_InContainer(Data))>ReadNumber(Unit,TEXT("currentMP"),0.0)) return false;
        // Confusion must not launch an interactive negotiation in place of an attack.
        for (const UClass* Parent=Type; Parent; Parent=Parent->GetSuperClass())
            if (Parent->GetFName()==TEXT("Bp_Hack_C")) return false;
        SkillClass=Type;
        return true;
    }

    UObject* ReadObject(UObject* Object,FName Name)
    {
        const auto* Field=IsValid(Object) ? FindFProperty<FObjectPropertyBase>(Object->GetClass(),Name) : nullptr;
        return Field ? Field->GetObjectPropertyValue_InContainer(Object) : nullptr;
    }

    // On Last Span the whole stage faces the other way. The sprite turns with it,
    // but the original attack arm still points down the default world X axis.
    // Turn only the approach markers. Their distances and unit spawns stay authored.
    void FaceHighwayAttackMarkers(AActor* Controller, AActor* Unit)
    {
        const auto* Scene=Cast<AActor>(ReadObject(Controller,TEXT("currentBattle")));
        if (!IsValid(Scene) || !Scene->ActorHasTag(TEXT("SkyroadStage")) || !IsValid(Unit)) return;
        auto* Arm=Cast<USceneComponent>(ReadObject(Unit,TEXT("AttackerLocationSpringArm")));
        const auto* Marker=Cast<USceneComponent>(ReadObject(Unit,TEXT("RangedAttackerLocation")));
        if (!Arm || !Marker) return;
        const FVector Inward=Scene->GetActorForwardVector()*(IsLegacyPlayer(Unit) ? -1.f : 1.f);
        const FVector Offset=Marker->GetComponentLocation()-Unit->GetActorLocation();
        if (FVector::DotProduct(Offset,Inward)<-KINDA_SMALL_NUMBER)
            Arm->AddWorldRotation(FRotator(0.f,180.f,0.f));
    }


    // The encounter spawns all active party members, including allies knocked
    // out in the field. They never get a turn or a new death notification.
    // Register those KOs before combat so the last living ally can end the
    // fight and Phoenix Down can find the same actors as an in-battle KO.
    void RegisterOpeningKnockouts(AActor* Controller)
    {
        UObject* Battle=ReadObject(Controller,TEXT("currentBattle"));
        const auto Party=ActorList(Battle,TEXT("playerUnits"));
        if (!Party.ContainsByPredicate([](AActor* Unit)
            { return IsLegacyPlayer(Unit) && ReadNumber(Unit,TEXT("currentHP"),0)>0; })) return;

        // Reused encounter actors can keep IDs from the previous fight. The
        // result handler writes those IDs back at zero HP after saving the
        // survivors. A field revival must win over a stale knockout record.
        auto* Dead=FindFProperty<FMapProperty>(Battle->GetClass(),TEXT("DeadCharactersByID"));
        if (Dead && CastField<FNameProperty>(Dead->KeyProp))
        {
            FScriptMapHelper Records(Dead,Dead->ContainerPtrToValuePtr<void>(Battle));
            for (AActor* Unit : Party)
            {
                if (!IsLegacyPlayer(Unit) || ReadObject(Unit,TEXT("battleController"))!=Controller ||
                    ReadNumber(Unit,TEXT("currentHP"),0)<=0) continue;
                const auto* Character=FindFProperty<FNameProperty>(Unit->GetClass(),TEXT("CharacterID"));
                const FName ID=Character ? Character->GetPropertyValue_InContainer(Unit) : NAME_None;
                if (!ID.IsNone()) Records.RemovePair(&ID);
            }
        }

        UFunction* Died=Battle->FindFunction(TEXT("OnPlayerUnitDiedHandler"));
        auto* Arg=Died ? FindFProperty<FObjectPropertyBase>(Died,TEXT("unit")) : nullptr;
        if (!Arg || Died->NumParms!=1) return;
        // Iterate a snapshot. The existing handler removes the unit from both
        // combat arrays and records its ID and transform in DeadCharactersByID.
        for (AActor* Unit : Party)
        {
            if (!IsLegacyPlayer(Unit) || !Unit->IsA(Arg->PropertyClass) ||
                ReadObject(Unit,TEXT("battleController"))!=Controller ||
                ReadNumber(Unit,TEXT("maxHP"),0)<=0 || ReadNumber(Unit,TEXT("currentHP"),1)>0 ||
                !ActorList(Battle,TEXT("playerUnits")).Contains(Unit)) continue;
            FStructOnScope Params(Died);
            Arg->SetObjectPropertyValue_InContainer(Params.GetStructMemory(),Unit);
            Battle->ProcessEvent(Died,Params.GetStructMemory());
        }
    }

    // Reviving a character spawns a new actor. Unlike a reserve swap, this
    // path can skip the Blueprint that binds the battle's death handler.
    void BindRevivedPlayer(AActor* Controller,AActor* Unit)
    {
        UObject* Battle=ReadObject(Controller,TEXT("currentBattle"));
        if (!IsValid(Battle) || ReadObject(Unit,TEXT("battleController"))!=Controller ||
            !ActorList(Battle,TEXT("playerUnits")).Contains(Unit)) return;
        const auto* Event=FindFProperty<FMulticastInlineDelegateProperty>(Unit->GetClass(),TEXT("OnUnitDied"));
        static const FName Handler(TEXT("OnPlayerUnitDiedHandler"));
        auto* Died=Battle->FindFunction(Handler);
        if (!Event || !Event->SignatureFunction || !Died || !Died->IsSignatureCompatibleWith(Event->SignatureFunction)) return;
        FScriptDelegate Binding;
        Binding.BindUFunction(Battle,Handler);
        Event->ContainerPtrToValuePtr<FMulticastScriptDelegate>(Unit)->AddUnique(Binding);
    }

    bool TryResolveProfiledEnemyAmp(const FReditusATBAction& Action, int32& Amount)
    {
        if (!IsValid(Action.Unit) || IsLegacyPlayer(Action.Unit)) return false;
        const auto* AI = Action.Unit->FindComponentByClass<UReditusEnemyCombatAIComponent>();
        if (!IsValid(AI)) return false;
        const bool bAttack = Action.Kind == EReditusATBActionKind::Attack;
        // A zero allocation is also a decision, including when saving up for a later turn.
        Amount = bAttack || Action.Kind == EReditusATBActionKind::Skill
            ? AI->ResolveEnemyAmpForAction(bAttack, Action.ActionID, Action.LegacyClass) : 0;
        return true;
    }

    const FIntProperty* FindSpendableEnemyAmp(const FReditusATBAction& Action, int32& Available)
    {
        if (Action.AmpCommitted <= 0 || !IsValid(Action.Unit)) return nullptr;
        const auto* Total = FindFProperty<FIntProperty>(Action.Unit->GetClass(), TEXT("TotalAmpPoints"));
        const auto* Capacity = FindFProperty<FIntProperty>(Action.Unit->GetClass(), TEXT("MaxExhaustionPoints"));
        if (!Total || !Capacity || Action.AmpCommitted > Capacity->GetPropertyValue_InContainer(Action.Unit)) return nullptr;
        Available = Total->GetPropertyValue_InContainer(Action.Unit);
        return Available >= Action.AmpCommitted ? Total : nullptr;
    }

    void SpendProfiledEnemyAmp(FReditusATBAction& Action)
    {
        if (!Action.bManagedEnemyAmp || Action.ManagedEnemyAmpSpent > 0) return;
        int32 Available = 0;
        if (const auto* Total = FindSpendableEnemyAmp(Action, Available))
        {
            Total->SetPropertyValue_InContainer(Action.Unit, Available - Action.AmpCommitted);
            Action.ManagedEnemyAmpSpent = Action.AmpCommitted;
        }
        else Action.AmpCommitted = 0;
    }

    void RefundProfiledEnemyAmp(const FReditusATBAction& Action)
    {
        if (!Action.bManagedEnemyAmp || Action.ManagedEnemyAmpSpent <= 0 || !IsValid(Action.Unit)) return;
        const auto* Total = FindFProperty<FIntProperty>(Action.Unit->GetClass(), TEXT("TotalAmpPoints"));
        const auto* Capacity = FindFProperty<FIntProperty>(Action.Unit->GetClass(), TEXT("MaxExhaustionPoints"));
        if (!Total || !Capacity) return;
        Total->SetPropertyValue_InContainer(Action.Unit, ReditusAmpRules::Award(Total->GetPropertyValue_InContainer(Action.Unit),
            Action.ManagedEnemyAmpSpent, Capacity->GetPropertyValue_InContainer(Action.Unit)));
    }

    bool BlocksPersonalAmp(AActor* Unit,UActorComponent* Clock,int32 CycleToken)
    {
        bool bBlocked=false;
        TInlineComponentArray<UActorComponent*> Components;
        Unit->GetComponents(Components);
        for (UActorComponent* Component:Components)
        {
            if (!IsValid(Component) || !Component->ComponentHasTag(TEXT("Reditus.TableBuff.BlockAmpGain"))) continue;
            // The game module remains independent of the optional buff plugin.
            // Verify the reflected signature before asking it to consume a turn.
            UFunction* Function=Component->FindFunction(TEXT("TryBlockAmpGain"));
            if (!Function || Function->NumParms!=3) continue;
            const auto* ClockParam=FindFProperty<FObjectPropertyBase>(Function,TEXT("Clock"));
            const auto* TokenParam=FindFProperty<FIntProperty>(Function,TEXT("CycleToken"));
            const auto* Result=CastField<FBoolProperty>(Function->GetReturnProperty());
            if (!ClockParam || ClockParam->PropertyClass!=UActorComponent::StaticClass() || !TokenParam || !Result ||
                !ClockParam->HasAnyPropertyFlags(CPF_Parm) || ClockParam->HasAnyPropertyFlags(CPF_OutParm|CPF_ReturnParm) ||
                !TokenParam->HasAnyPropertyFlags(CPF_Parm) || TokenParam->HasAnyPropertyFlags(CPF_OutParm|CPF_ReturnParm)) continue;
            FStructOnScope Params(Function);
            void* Memory=Params.GetStructMemory();
            ClockParam->SetObjectPropertyValue_InContainer(Memory,Clock);
            TokenParam->SetPropertyValue_InContainer(Memory,CycleToken);
            Component->ProcessEvent(Function,Memory);
            bBlocked=Result->GetPropertyValue_InContainer(Memory) || bBlocked;
        }
        return bBlocked;
    }
    bool IsIncapacitated(const AActor* Unit)
    {
        return ReadBool(Unit,TEXT("isStun")) || ReadBool(Unit,TEXT("IsSleeping"));
    }
    void RemoveLegacyActionEndBinding(AActor* Unit,AActor* Controller)
    {
        if (!IsValid(Unit) || !IsValid(Controller)) return;
        static const FName HandlerName(TEXT("ATB_ActionFinished"));
        UFunction* Handler=Controller->FindFunction(HandlerName);
        auto* Event=FindFProperty<FMulticastInlineDelegateProperty>(Unit->GetClass(),TEXT("OnTurnEnded"));
        if (!Handler || !Event || !Event->SignatureFunction || !Handler->IsSignatureCompatibleWith(Event->SignatureFunction)) return;
        FScriptDelegate Binding;
        Binding.BindUFunction(Controller,HandlerName);
        Event->ContainerPtrToValuePtr<FMulticastScriptDelegate>(Unit)->Remove(Binding);
    }

    TArray<TWeakObjectPtr<UObject>> LegacyStaggerBuffs(AActor* Unit)
    {
        TArray<TWeakObjectPtr<UObject>> Staggers;
        if (!IsValid(Unit)) return Staggers;
        auto* Map=FindFProperty<FMapProperty>(Unit->GetClass(),TEXT("activeBuffs"));
        auto* Value=Map ? CastField<FObjectPropertyBase>(Map->ValueProp) : nullptr;
        if (!Value) return Staggers;
        FScriptMapHelper Buffs(Map,Map->ContainerPtrToValuePtr<void>(Unit));
        // Expiry removes an entry and may destroy its actor, so iterate a snapshot.
        for (int32 Index=0; Index<Buffs.GetMaxIndex(); ++Index)
        {
            if (!Buffs.IsValidIndex(Index)) continue;
            UObject* Buff=Value->GetObjectPropertyValue(Buffs.GetValuePtr(Index));
            if (!IsValid(Buff)) continue;
            bool bStagger=false;
            for (UClass* Type=Buff->GetClass(); Type; Type=Type->GetSuperClass())
                if (Type->GetPathName()==TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Skills/Buffs/BP_Staggered.BP_Staggered_C"))
                { bStagger=true; break; }
            auto* Target=FindFProperty<FObjectPropertyBase>(Buff->GetClass(),TEXT("targetUnit"));
            if (bStagger && Target && Target->GetObjectPropertyValue_InContainer(Buff)==Unit)
                Staggers.AddUnique(TWeakObjectPtr<UObject>(Buff));
        }
        return Staggers;
    }
    void AdvanceLegacyStaggerRecovery(AActor* Unit)
    {
        for (const auto& Entry:LegacyStaggerBuffs(Unit))
        {
            UObject* Buff=Entry.Get();
            if (!Buff || ReadBool(Buff,TEXT("Permenant State")) || ReadNumber(Buff,TEXT("turnLeft"),0.0)<=0.0) continue;
            UFunction* Handler=Buff->FindFunction(TEXT("OnTurnChangedHandler"));
            if (!Handler || Handler->NumParms!=1) continue;
            FIntProperty* TurnArgument=nullptr;
            for (TFieldIterator<FProperty> It(Handler); It; ++It)
                if (It->HasAnyPropertyFlags(CPF_Parm) && !It->HasAnyPropertyFlags(CPF_OutParm|CPF_ReturnParm))
                    TurnArgument=CastField<FIntProperty>(*It);
            if (!TurnArgument) continue;
            TArray<uint8> Parameters;
            Parameters.SetNumZeroed(Handler->ParmsSize);
            // The original handler ignores currentTurn and decrements its own
            // turnLeft once, invoking its own speed/stun/stamina restoration.
            Buff->ProcessEvent(Handler,Parameters.GetData());
        }
    }
    const FName AmbushedProperty(TEXT("IsAmbushed"));

    void ClearDefendStance(AActor* Unit)
    {
        static const FName DefendingProperty(TEXT("IsDefending"));
        if (IsValid(Unit))
            if (auto* Field=FindFProperty<FBoolProperty>(Unit->GetClass(),DefendingProperty))
                Field->SetPropertyValue_InContainer(Unit,false);
    }

    void ClearAmpParticle(AActor* Unit)
    {
        if (!IsValid(Unit)) return;
        auto* Field=FindFProperty<FObjectPropertyBase>(Unit->GetClass(),TEXT("AmpParticle"));
        if (!Field || !Field->PropertyClass || !Field->PropertyClass->IsChildOf(UParticleSystemComponent::StaticClass())) return;
        auto* Particle=Cast<UParticleSystemComponent>(Field->GetObjectPropertyValue_InContainer(Unit));
        // AMP input uses this reference to decide whether it needs a fresh emitter.
        Field->SetObjectPropertyValue_InContainer(Unit,nullptr);
        if (IsValid(Particle)) Particle->DestroyComponent();
    }

    UParticleSystemComponent* PlayEnemyAmpBeat(AActor* Unit, int32 Beat,
        const TArray<UParticleSystem*>& Templates, USoundBase* Sound)
    {
        if (!IsValid(Unit)) return nullptr;
        const UWorld* World = Unit->GetWorld();
        if (!World || !World->IsGameWorld() || World->bIsTearingDown || World->GetNetMode() == NM_DedicatedServer)
            return nullptr;

        if (IsValid(Sound)) UGameplayStatics::PlaySound2D(Unit, Sound, 1.f, 1.f, 0.f, nullptr, nullptr, true);
        if (Templates.Num() == 0) return nullptr;
        UParticleSystem* Template = Templates[FMath::Clamp(Beat, 1, Templates.Num()) - 1];
        if (!IsValid(Template)) Template = Templates[0];
        if (!IsValid(Template)) return nullptr;

        const auto* Sprite = FindFProperty<FObjectPropertyBase>(Unit->GetClass(), TEXT("Pixel2D"));
        auto* Anchor = Sprite ? Cast<USceneComponent>(Sprite->GetObjectPropertyValue_InContainer(Unit)) : nullptr;
        if (!IsValid(Anchor)) Anchor = Unit->GetRootComponent();
        if (!IsValid(Anchor)) return nullptr;
        static const FName StatusSocket(TEXT("StatusSocket"));
        auto* Particle = UGameplayStatics::SpawnEmitterAttached(Template, Anchor,
            Anchor->DoesSocketExist(StatusSocket) ? StatusSocket : NAME_None, FVector::ZeroVector,
            FRotator::ZeroRotator, FVector(1.f), EAttachLocation::KeepRelativeOffset, true);
        if (IsValid(Particle)) Particle->CustomTimeDilation = 1.f + 0.25f * (Beat - 1);
        return Particle;
    }

    void ClearEnemyAmpParticle(FReditusATBAction& Action)
    {
        UParticleSystemComponent* Particle = Action.ManagedEnemyAmpParticle.Get();
        Action.ManagedEnemyAmpParticle.Reset();
        if (IsValid(Particle)) Particle->DestroyComponent();
    }

    void ClearStaggeredCommand(AActor* Unit,bool bActionRunning)
    {
        if (!IsValid(Unit)) return;
        static const FName Flags[]={TEXT("isInputBlocked"),TEXT("TargetSet"),TEXT("Confirmed")};
        for (FName Flag:Flags)
            if (auto* Field=FindFProperty<FBoolProperty>(Unit->GetClass(),Flag))
                Field->SetPropertyValue_InContainer(Unit,Flag==TEXT("isInputBlocked"));
        if (auto* Field=FindFProperty<FObjectPropertyBase>(Unit->GetClass(),TEXT("PS_GPS_Selection_02")))
            if (auto* FX=Cast<USceneComponent>(Field->GetObjectPropertyValue_InContainer(Unit)))
                if (IsValid(FX)) FX->SetVisibility(false);
        // An in-flight animation still owns its target and committed resources
        // until its existing finish/interruption callback acknowledges cleanup.
        if (bActionRunning) return;
        if (auto* Field=FindFProperty<FObjectPropertyBase>(Unit->GetClass(),TEXT("currentTarget")))
            Field->SetObjectPropertyValue_InContainer(Unit,nullptr);
        if (auto* Field=FindFProperty<FIntProperty>(Unit->GetClass(),TEXT("CurrentAmpPointsInPlay")))
            Field->SetPropertyValue_InContainer(Unit,0);
        if (IsLegacyPlayer(Unit))
        {
            // SubtractAmpPoints charges this separate value at End Turn.
            // A command forfeited before execution must not leave a charge behind.
            if (auto* Spend = FindFProperty<FIntProperty>(Unit->GetClass(), TEXT("Points to subract")))
                Spend->SetPropertyValue_InContainer(Unit, 0);
            if (auto* Boosted = FindFProperty<FBoolProperty>(Unit->GetClass(), TEXT("IsBoostedState")))
                Boosted->SetPropertyValue_InContainer(Unit, false);
        }
        ClearAmpParticle(Unit);
    }

    void ResolveAmbushFacing(AActor* Unit)
    {
        // BP_BattleBase sets this flag and faces the Pixel2D component away at spawn.
        // Restore the same facing as the ambush branch in BP_UnitBase::EndTurn.
        if (auto* Ambushed=FindFProperty<FBoolProperty>(Unit->GetClass(),AmbushedProperty))
            Ambushed->SetPropertyValue_InContainer(Unit,false);
        if (auto* Sprite=FindFProperty<FObjectPropertyBase>(Unit->GetClass(),TEXT("Pixel2D")))
            if (auto* Scene=Cast<USceneComponent>(Sprite->GetObjectPropertyValue_InContainer(Unit)))
                if (IsValid(Scene)) Scene->SetRelativeRotation(FRotator(0.f,-270.f,0.f));
    }

    bool CanResolveStartWithoutEffects(const AActor* Unit,FName HPProperty)
    {
        if (!IsValid(Unit) || !(ReadNumber(Unit,HPProperty,0.0)>0.0)) return false;
        // A surprised unit needs its first cycle to recover and cannot be made ready by this shortcut.
        if (ReadBool(Unit,AmbushedProperty)) return false;
        // Match the Reditus cycle-start adapter. Unknown unit types take the
        // normal Blueprint path instead of assuming that no effect is active.
        static const FName BlockingFlags[]={TEXT("IsRegen"),TEXT("Is DOT"),TEXT("IsSleeping"),TEXT("isStun"),TEXT("IsDead?")};
        for (FName Flag : BlockingFlags)
        {
            const auto* Property=FindFProperty<FBoolProperty>(Unit->GetClass(),Flag);
            if (!Property || Property->GetPropertyValue_InContainer(Unit)) return false;
        }
        return true;
    }
    ReditusATBCore::Settings CoreSettings(const FReditusATBTuning& Tuning,bool bFreezeStaggerGauge)
    {
        ReditusATBCore::Settings Result;
        Result.BaseFillSeconds=Tuning.BaseFillSeconds;
        Result.ReferenceSpeed=Tuning.ReferenceSpeed;
        Result.FillRateMultiplier=Tuning.FillRateMultiplier;
        Result.RefillGauge=Tuning.RefillGauge;
        Result.BlockedRecoverySeconds=Tuning.StaggerRecoveryTurnSeconds;
        Result.FreezeBlockedGauge=bFreezeStaggerGauge;
        Result.ContinueFillingDuringExecution=Tuning.bFillDuringActions;
        Result.ContinuePreparingDuringExecution=Tuning.bPrepareDuringActions;
        return Result;
    }
}

UReditusATBComponent::UReditusATBComponent()
{
    PrimaryComponentTick.bCanEverTick=true;
    Scheduler=MakeUnique<ReditusATBCore::Scheduler>();

    static ConstructorHelpers::FObjectFinderOptional<UParticleSystem> OneAmp(
        TEXT("/Game/Particles/GoodParticleStatus/Particles/Buff_Status/PS_GPS_Buff_Nebula.PS_GPS_Buff_Nebula"));
    static ConstructorHelpers::FObjectFinderOptional<UParticleSystem> TwoAmp(
        TEXT("/Game/Particles/GoodParticleStatus/Particles/Buff_Status/PS_GPS_Buff_Nebula1.PS_GPS_Buff_Nebula1"));
    static ConstructorHelpers::FObjectFinderOptional<UParticleSystem> ThreeAmp(
        TEXT("/Game/Particles/GoodParticleStatus/Particles/Buff_Status/PS_GPS_Buff_Nebula2.PS_GPS_Buff_Nebula2"));
    static ConstructorHelpers::FObjectFinderOptional<USoundBase> AmpSound(
        TEXT("/Game/Sounds/JrpgBlueprintSounds/CUE_ThunderboltHit.CUE_ThunderboltHit"));
    EnemyAmpParticleTemplates = {OneAmp.Get(), TwoAmp.Get(), ThreeAmp.Get()};
    EnemyAmpSound = AmpSound.Get();
}
UReditusATBComponent::~UReditusATBComponent() = default;

bool UReditusATBComponent::UnitAlive(AActor* Unit) const
{
    return IsValid(Unit) && (!bRemoveUnitsWithZeroHP || ReadNumber(Unit,HPProperty,1.0)>0.0);
}
AActor* UReditusATBComponent::ResolveActor(int32 UnitID) const
{
    for (const auto& Pair : UnitIDs) if (Pair.Value==UnitID) return Pair.Key;
    return nullptr;
}
void UReditusATBComponent::InitializeEnemyAffinities(AActor* Unit)
{
    auto* Field=FindFProperty<FMapProperty>(Unit->GetClass(),TEXT("Element Affinity"));
    if (!Field) return;
    auto* Phases=Unit->FindComponentByClass<UReditusEnemyPhaseComponent>();
    // A returning combatant must keep any phase change it already earned.
    if (Phases && Phases->CurrentPhaseIndex!=INDEX_NONE) return;
    const auto* Row=ReditusEnemyRows::FindForActor(Unit);
    if (!Row) return;
    if (ReditusBandit::IsHound(Unit))
    {
        HoundTurns=0;
        if (!Phases)
        {
            Phases=NewObject<UReditusEnemyPhaseComponent>(Unit);
            Unit->AddInstanceComponent(Phases);
            Phases->RegisterComponent();
        }
        Phases->InitializeFromEnemyDefinition(*Row);
    }
    // Damage and Analyze both read the live Blueprint map. An empty row leaves
    // class defaults alone. A populated row replaces stale entries in full.
    if (Row->ElementAffinity.Num()==0) return;
    auto* Map=FindFProperty<FMapProperty>(FReditusEnemyDefinition::StaticStruct(),TEXT("ElementAffinity"));
    if (!Map || !Field->SameType(Map)) return;
    Field->CopyCompleteValue(Field->ContainerPtrToValuePtr<void>(Unit),&Row->ElementAffinity);
    if (Phases) Phases->CurrentElementAffinity=Row->ElementAffinity;
}

void UReditusATBComponent::ChooseCaveAction(FReditusATBAction& Action) const
{
    AActor* Unit=Action.Unit;
    Action.bEnemyOverdrive=false;
    if (!IsValid(Unit) || IsLegacyPlayer(Unit) || !Action.TargetMode.IsNone() ||
        Action.Targets.Num()!=1 || Action.Targets[0]==Unit ||
        (Action.Kind!=EReditusATBActionKind::Skill && Action.Kind!=EReditusATBActionKind::Attack) ||
        ReadBool(Unit,TEXT("Is Confused")) || ReadBool(Unit,TEXT("IsCharmed??")) ||
        ReadBool(Unit,TEXT("IsBerserk??")) || ReadBool(Unit,TEXT("IsTaunted"))) return;
    if (const auto* OD=Unit->FindComponentByClass<UReditusEnemyOverdriveComponent>())
    {
        if (OD->bUseWhenReady && !OD->SkillID.IsNone() && ReadBool(Unit,TEXT("CanEnterOverdrive")) &&
            ReadBool(Unit,TEXT("OverdriveEntered")))
        {
            const int32 Cost=FMath::Clamp(OD->AmpCost,0,3);
            if (ReadNumber(Unit,TEXT("TotalAmpPoints"),0)<Cost) return;
            ReditusBandit::ForceSkill(Action,OD->SkillID);
            Action.bEnemyOverdrive=true;
            Action.AmpCommitted=Cost;
            return;
        }
    }
    if (!ReditusBandit::IsHound(Unit)) return;
    for (const auto& Pair:UnitIDs)
    {
        AActor* Ally=Pair.Key;
        if (!ReditusBandit::IsMacy(Ally)) continue;
        if (ReditusBandit::ShouldLick(HoundTurns,UnitAlive(Ally) && !ReadBool(Ally,TEXT("IsDead?")),
            ReditusBandit::Protected(Ally),int32(ReadNumber(Unit,TEXT("currentMP"),0))))
        {
            ReditusBandit::ForceSkill(Action,TEXT("Lick"));
            Action.Targets={Ally};
            Action.TargetMode=TEXT("CaveProtect");
        }
        return;
    }
}


bool UReditusATBComponent::RegisterUnit(AActor* Unit,float FallbackSpeed)
{
    if (bStopping || !UnitAlive(Unit) || UnitIDs.Contains(Unit) || NextUnitID==MAX_int32) return false;
    const int32 Identity=NextUnitID++;
    const double UnitSpeed=bReadLiveSpeed ? ReadNumber(Unit,SpeedProperty,FallbackSpeed) : FallbackSpeed;
    if (!Scheduler->Add(Identity,UnitSpeed,Tuning.InitialGauge)) return false;
    UnitIDs.Add(Unit,Identity);
    if (bRunning) FaceHighwayAttackMarkers(GetOwner(),Unit);
    if (!IsLegacyPlayer(Unit))
    {
        if (bRunning)
        {
            UReditusDifficultyRules::FinalizeEnemyDefense(Unit);
            ReditusHackTargeting::PrepareRecruit(Unit);
        }
        if (Unit->FindComponentByClass<UReditusEnemyOverdriveComponent>())
        {
            if (auto* Cap=ReditusStorm::Int(Unit,TEXT("MaxExhaustionPoints")))
                if (*Cap<=0) *Cap=3;
        }
        InitializeEnemyAffinities(Unit);
    }
    else
    {
        if (bRunning) BindRevivedPlayer(GetOwner(),Unit);
        InitializeMissingPlayerStaminaCap(Unit);
        auto* Health=Unit->FindComponentByClass<UReditusRollingHPComponent>();
        if (!Health)
        {
            Health=NewObject<UReditusRollingHPComponent>(Unit);
            Unit->AddInstanceComponent(Health);
            Health->RegisterComponent();
        }
        Health->InitializeBattle(this);
        RollingUnits.AddUnique(TWeakObjectPtr<UReditusRollingHPComponent>(Health));
        AddTickPrerequisiteComponent(Health);
    }
    // Fallback is a normal override only when live reads are explicitly disabled.
    if (!bReadLiveSpeed) SpeedOverrides.Add(Unit,FallbackSpeed);
    return true;
}
void UReditusATBComponent::UnregisterUnit(AActor* Unit)
{
    const int32* Found=UnitIDs.Find(Unit);
    if (!Found) return;
    const ReditusATBCore::Unit* State=Scheduler->Find(*Found);
    FReditusATBAction Removed;
    bool bCancelled=false,bHadStarted=false;
    if (State)
    {
        if (const FReditusATBAction* Action=PendingActions.Find(State->Action))
        {
            Removed=*Action; bCancelled=true;
            bHadStarted=Action->bExecutionDispatched;
            PendingActions.Remove(State->Action);
            ExecutionInterruptRequests.Remove(State->Action);
        }
    }
    EnemyStaggerSkips.Remove(*Found);
    Scheduler->Remove(*Found);
    UnitIDs.Remove(Unit); SpeedOverrides.Remove(Unit); TimingEffects.Remove(Unit);
    if (bHadStarted)
    {
        FinishQueuedHack(GetOwner(),Removed);
        RemoveLegacyActionEndBinding(Unit,GetOwner());
    }
    if (IsValid(Unit))
        if (auto* Health=Unit->FindComponentByClass<UReditusRollingHPComponent>())
        {
            RemoveTickPrerequisiteComponent(Health);
            // A dead actor stays associated with this battle until StopATB.
            // Its ordinary Heal event must still reject a missed deadline.
            if (ReadNumber(Unit,HPProperty,0.0)>0.0)
            {
                Health->FinishBattle();
                RollingUnits.Remove(TWeakObjectPtr<UReditusRollingHPComponent>(Health));
            }
        }
    ClearAmpParticle(Unit);
    ClearEnemyAmpParticle(Removed);
    if (bCancelled) OnActionCancelled.Broadcast(Removed,bHadStarted);
}
bool UReditusATBComponent::StartATB()
{
    if (bStopping || bRunning || UnitIDs.Num()==0) return false;
    if (!OnCycleStartRequested.IsBound() || !OnExecuteActionRequested.IsBound() || !OnCycleEndRequested.IsBound())
    {
        UE_LOG(LogTemp,Warning,TEXT("Reditus ATB: bind cycle-start, execute-action and cycle-end handlers before Start ATB."));
        return false;
    }
    // Some encounters register enemies before the Blueprint finishes assigning
    // difficulty and level stats. Wait until all opening units are initialized.
    TArray<AActor*> OpeningParty;
    AActor* Enemy=nullptr;
    for (const auto& Pair : UnitIDs)
        if (!IsLegacyPlayer(Pair.Key))
        {
            UReditusDifficultyRules::FinalizeEnemyDefense(Pair.Key);
            ReditusHackTargeting::PrepareRecruit(Pair.Key);
            if (!Enemy && UnitAlive(Pair.Key)) Enemy=Pair.Key;
        }
        else if (UnitAlive(Pair.Key)) OpeningParty.Add(Pair.Key);
    for (const auto& Pair : UnitIDs) FaceHighwayAttackMarkers(GetOwner(),Pair.Key);
    if (bRemoveUnitsWithZeroHP) RegisterOpeningKnockouts(GetOwner());
    bRunning=true; PulseElapsed=0.0;
    if (Enemy) AReditusWebTrap::BeginEncounter(GetOwner(),Enemy,OpeningParty);
    ReditusStorm::Begin(*this);
    if (auto* Presentation=GetOwner()->FindComponentByClass<UReditusAmpPresentationComponent>()) Presentation->ResetActionCameraHistory();
    return true;
}
void UReditusATBComponent::StopATB()
{
    if (bStopping) return;
    bStopping=true;
    ReditusStorm::End(this);
    ++ClockEpoch;
    bRunning=false;
    bEscapeChallengeHeld=false; EscapeHoldToken=INDEX_NONE; EscapeRecoveryRemaining=0.0;
    if (auto* Presentation=GetOwner()->FindComponentByClass<UReditusAmpPresentationComponent>()) Presentation->ResetActionCameraHistory();
    const TArray<FReditusATBUnitView> Before=GetUnitStates();
    TArray<FReditusATBAction> Cancelled;
    PendingActions.GenerateValueArray(Cancelled);
    EnemyStaggerSkips.Reset();
    Scheduler->Reset(); UnitIDs.Reset(); SpeedOverrides.Reset(); TimingEffects.Reset();
    PendingActions.Reset(); ExecutionInterruptRequests.Reset(); PulseElapsed=0.0;
    const auto HealthUnits=RollingUnits;
    RollingUnits.Reset();
    for (const auto& Entry:HealthUnits)
        if (auto* Health=Entry.Get())
        {
            RemoveTickPrerequisiteComponent(Health);
            Health->FinishBattle();
        }
    for (const FReditusATBUnitView& State : Before) ClearAmpParticle(State.Unit);
    for (FReditusATBAction& Action : Cancelled)
    {
        ClearEnemyAmpParticle(Action);
        const bool bHadStarted=Action.bExecutionDispatched;
        if (bHadStarted)
        {
            FinishQueuedHack(GetOwner(),Action);
            RemoveLegacyActionEndBinding(Action.Unit,GetOwner());
        }
        OnActionCancelled.Broadcast(Action,bHadStarted);
    }
    bStopping=false;
}
void UReditusATBComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    StopATB();
    Super::EndPlay(EndPlayReason);
}

bool UReditusATBComponent::IsPlayerEscapeLocked(AActor* Unit) const
{ return bRunning && EscapeRecoveryRemaining>0.0 && IsLegacyPlayer(Unit); }

bool UReditusATBComponent::IsActionLaneBusy() const
{
    if (Scheduler->ActiveWork().Kind!=ReditusATBCore::WorkKind::None) return true;
    for (const auto& Unit:Scheduler->Snapshot())
        if (Unit.State==ReditusATBCore::Phase::Queued || Unit.State==ReditusATBCore::Phase::CycleStart ||
            Unit.State==ReditusATBCore::Phase::CycleEnd) return true;
    return false;
}

bool UReditusATBComponent::HoldEscapeChallenge(int32 ActionToken)
{
    const auto Active=Scheduler->ActiveWork();
    const auto* Action=PendingActions.Find(ActionToken);
    if (!bRunning || bEscapeChallengeHeld || Active.Kind!=ReditusATBCore::WorkKind::Action ||
        Active.Action!=ActionToken || !Action || Action->ActionID!=TEXT("Reditus.RunEscape")) return false;
    EscapeHoldToken=ActionToken; bEscapeChallengeHeld=true;
    return true;
}

void UReditusATBComponent::ReleaseEscapeChallenge(int32 ActionToken)
{
    if (EscapeHoldToken!=ActionToken) return;
    EscapeHoldToken=INDEX_NONE; bEscapeChallengeHeld=false;
}

void UReditusATBComponent::BeginEscapeRecovery(float BattleSeconds)
{
    if (!bRunning) return;
    EscapeRecoveryRemaining=FMath::Max(EscapeRecoveryRemaining,
        FMath::IsFinite(BattleSeconds) ? static_cast<double>(FMath::Clamp(BattleSeconds,0.f,300.f)) : 10.0);
    for (const auto& Pair:UnitIDs)
    {
        UpdateTimingRates(Pair.Key,Pair.Value);
        if (!IsPlayerEscapeLocked(Pair.Key)) continue;
        // Forget accepted defence/timing inputs. The next enemy hit must be unblocked.
        for (const FName Name:{FName(TEXT("IsDefending")),FName(TEXT("Blocked")),FName(TEXT("Blocked Notify")),FName(TEXT("ParryNotified"))})
            if (auto* Field=FindFProperty<FBoolProperty>(Pair.Key->GetClass(),Name)) Field->SetPropertyValue_InContainer(Pair.Key,false);
    }
}

void UReditusATBComponent::AdvanceEscapeRecovery(double Elapsed)
{
    const auto Settings=CoreSettings(Tuning,bFreezeLegacyStagger);
    const double Held=FMath::Min(EscapeRecoveryRemaining,Elapsed);
    if (Held>0.0)
    {
        BeginEscapeRecovery(0.f); // Also clears any legacy block flags written since last tick.
        Scheduler->Advance(Held,Settings);
        EscapeRecoveryRemaining=FMath::Max(0.0,EscapeRecoveryRemaining-Held);
        if (EscapeRecoveryRemaining<=0.0)
            for (const auto& Pair:UnitIDs) UpdateTimingRates(Pair.Key,Pair.Value);
    }
    // Split at the expiry boundary: party gauges never gain the held portion of a frame.
    if (Elapsed>Held) Scheduler->Advance(Elapsed-Held,Settings);
}
void UReditusATBComponent::SetUnitSpeedOverride(AActor* Unit,float Speed)
{
    if (UnitIDs.Contains(Unit)) SpeedOverrides.Add(Unit,Speed);
}
void UReditusATBComponent::ClearUnitSpeedOverride(AActor* Unit)
{
    SpeedOverrides.Remove(Unit);
}
void UReditusATBComponent::UpdateTimingRates(AActor* Unit,int32 UnitID)
{
    std::vector<ReditusATBCore::TimingEffect> Effects;
    if (IsPlayerEscapeLocked(Unit))
    {
        ReditusATBCore::TimingEffect Recovery;
        Recovery.PauseGauge=true; Recovery.PausePreparation=true;
        Effects.push_back(Recovery);
    }
    if (const FReditusATBTimingEffectList* List=TimingEffects.Find(Unit))
        for (const FReditusATBTimingEffect& Effect : List->Entries)
        {
            ReditusATBCore::TimingEffect CoreEffect;
            CoreEffect.Gauge=Effect.GaugeMultiplier; CoreEffect.Preparation=Effect.PreparationMultiplier;
            CoreEffect.PauseGauge=Effect.bPauseGauge; CoreEffect.PausePreparation=Effect.bPausePreparation;
            Effects.push_back(CoreEffect);
        }
    if (Tuning.bSpeedAffectsPreparation)
    {
        const ReditusATBCore::Unit* State=Scheduler->Find(UnitID);
        ReditusATBCore::TimingEffect SpeedEffect;
        SpeedEffect.Preparation=State && Tuning.ReferenceSpeed>0.f ? State->Speed/Tuning.ReferenceSpeed : 0.0;
        Effects.push_back(SpeedEffect);
    }
    const ReditusATBCore::TimingEffect Combined=ReditusATBCore::CombineTimingEffects(Effects,Tuning.MaximumTimingMultiplier);
    Scheduler->SetRates(UnitID,Combined.Gauge,Combined.Preparation,Combined.PauseGauge,Combined.PausePreparation);
}
bool UReditusATBComponent::AddOrUpdateTimingEffect(AActor* Unit,const FReditusATBTimingEffect& Effect)
{
    const int32* ID=UnitIDs.Find(Unit);
    if (!ID || Effect.SourceID.IsNone() || !FMath::IsFinite(Effect.GaugeMultiplier) ||
        !FMath::IsFinite(Effect.PreparationMultiplier) || Effect.GaugeMultiplier<0.f || Effect.PreparationMultiplier<0.f) return false;
    FReditusATBTimingEffectList& List=TimingEffects.FindOrAdd(Unit);
    bool bReplaced=false;
    for (FReditusATBTimingEffect& Existing : List.Entries)
        if (Existing.SourceID==Effect.SourceID) { Existing=Effect; bReplaced=true; break; }
    if (!bReplaced) List.Entries.Add(Effect);
    UpdateTimingRates(Unit,*ID);
    return true;
}
bool UReditusATBComponent::RemoveTimingEffect(AActor* Unit,FName SourceID)
{
    const int32* ID=UnitIDs.Find(Unit);
    FReditusATBTimingEffectList* List=TimingEffects.Find(Unit);
    if (!ID || !List) return false;
    const int32 Removed=List->Entries.RemoveAll([SourceID](const FReditusATBTimingEffect& E) { return E.SourceID==SourceID; });
    if (List->Entries.Num()==0) TimingEffects.Remove(Unit);
    UpdateTimingRates(Unit,*ID);
    return Removed>0;
}
TArray<FReditusATBTimingEffect> UReditusATBComponent::GetTimingEffects(AActor* Unit) const
{
    const FReditusATBTimingEffectList* List=TimingEffects.Find(Unit);
    return List ? List->Entries : TArray<FReditusATBTimingEffect>();
}
void UReditusATBComponent::NotifyReady(AActor* Unit,int32 CycleToken)
{
    const auto IsStillReady=[this,Unit,CycleToken]()
    {
        if (!bRunning || !UnitAlive(Unit)) return false;
        const FReditusATBUnitView State=GetUnitState(Unit);
        return CanSubmitReadyAction(Unit) && State.CycleToken==CycleToken;
    };
    if (!IsStillReady()) return;
    if (Tuning.AmpTiming==EReditusATBAmpTiming::OnReady)
    {
        const int32* Identity=UnitIDs.Find(Unit);
        if (Identity && Scheduler->ClaimReadyAmp(*Identity,CycleToken))
        {
            RequestAmp(Unit);
            // The Blueprint callback may have stopped the clock or removed
            // the actor. Never send Ready for the old cycle in that case.
            if (!IsStillReady()) return;
        }
    }
    if (auto* Lesson=ReditusStorm::Find(this))
    {
        if (Lesson->Speaker()==Unit)
        {
            auto* Points=ReditusStorm::Int(Unit,Lesson->bBait ? TEXT("currentMP") : TEXT("TotalAmpPoints"));
            if (Points) *Points=FMath::Max(*Points,Lesson->bBait ? 10 : 2);
        }
    }
    if (IsConfusedPlayer(Unit)) QueueConfusedAction(Unit);
    else OnUnitReady.Broadcast(Unit,CycleToken);
}
bool UReditusATBComponent::PushGaugeBack(AActor* Unit,float Fraction)
{
    const int32* ID=UnitIDs.Find(Unit);
    const FReditusATBUnitView Before=GetUnitState(Unit);
    if (!bRunning || !ID || !Scheduler->PushBack(*ID,Fraction)) return false;
    if (Before.Phase==EReditusATBPhase::Ready) OnUnitReadinessLost.Broadcast(Unit,Before.CycleToken);
    return true;
}
bool UReditusATBComponent::InterruptPendingAction(AActor* Unit,float GaugePushback)
{
    FReditusATBAction Action;
    const int32* ID=UnitIDs.Find(Unit);
    if (!bRunning || !ID || !FMath::IsFinite(GaugePushback) || GaugePushback<0.f ||
        !GetPendingAction(Unit,Action) || !Action.bInterruptibleBeforeExecution || !Scheduler->CancelPending(*ID)) return false;
    // Complete cancellation and pushback before calling Blueprint, which may submit another command.
    if (GaugePushback>0.f) Scheduler->PushBack(*ID,GaugePushback);
    PendingActions.Remove(Action.ActionToken);
    OnActionCancelled.Broadcast(Action,false);
    NotifyReady(Unit,Action.CycleToken);
    return true;
}
bool UReditusATBComponent::RequestExecutionInterruption(AActor* Unit)
{
    FReditusATBAction Action;
    if (!bRunning || GetUnitState(Unit).Phase!=EReditusATBPhase::Executing || !GetPendingAction(Unit,Action) ||
        !Action.bExecutionDispatched || !Action.bInterruptibleDuringExecution || ExecutionInterruptRequests.Contains(Action.ActionToken) ||
        !OnExecutionInterruptRequested.IsBound()) return false;
    ExecutionInterruptRequests.Add(Action.ActionToken);
    OnExecutionInterruptRequested.Broadcast(Action);
    return true;
}
bool UReditusATBComponent::IsUnitStaggered(AActor* Unit) const
{
    return IsValid(Unit) && (ReadBool(Unit,TEXT("Staggered")) || LegacyStaggerBuffs(Unit).Num()>0);
}
bool UReditusATBComponent::CanIssueCommands(AActor* Unit) const
{
    return !IsConfusedPlayer(Unit) && CanSubmitReadyAction(Unit);
}
bool UReditusATBComponent::CanSubmitReadyAction(AActor* Unit) const
{
    if (!bRunning || IsBattleClockPaused() || IsPlayerEscapeLocked(Unit) || !UnitAlive(Unit) || IsIncapacitated(Unit) || IsUnitStaggered(Unit)) return false;
    const int32* Identity=UnitIDs.Find(Unit);
    const ReditusATBCore::Unit* State=Identity ? Scheduler->Find(*Identity) : nullptr;
    return State && !State->CommandBlocked && State->State==ReditusATBCore::Phase::Ready;
}

AActor* UReditusATBComponent::ChooseConfusedTarget(AActor* Unit) const
{
    UFunction* Function=Unit->FindFunction(TEXT("GetTargetUnit"));
    const auto* Confused=Function ? FindFProperty<FBoolProperty>(Function,TEXT("IsConfused")) : nullptr;
    const auto* Result=Function ? FindFProperty<FObjectPropertyBase>(Function,TEXT("targetUnit")) : nullptr;
    if (!Confused || !Result || Function->NumParms!=8 || !Result->HasAnyPropertyFlags(CPF_OutParm)) return nullptr;
    // The existing Blueprint chooses either side. Retry if it chose a unit
    // that died/left while the automatic command was waiting for the lane.
    for (int32 Attempt=0; Attempt<FMath::Max(1,UnitIDs.Num()*2); ++Attempt)
    {
        FStructOnScope Params(Function);
        Confused->SetPropertyValue_InContainer(Params.GetStructMemory(),true);
        Unit->ProcessEvent(Function,Params.GetStructMemory());
        AActor* Target=Cast<AActor>(Result->GetObjectPropertyValue_InContainer(Params.GetStructMemory()));
        if (UnitIDs.Contains(Target) && UnitAlive(Target) && !ReadBool(Target,TEXT("IsDead?"))) return Target;
    }
    return nullptr;
}

void UReditusATBComponent::QueueConfusedAction(AActor* Unit)
{
    if (!IsConfusedPlayer(Unit) || !CanSubmitReadyAction(Unit)) return;
    ClearStaggeredCommand(Unit,false);
    FReditusATBAction Action;
    Action.Unit=Unit;
    Action.TargetMode=ConfusionActionMode;
    if (AActor* Target=ChooseConfusedTarget(Unit)) Action.Targets.Add(Target);
    else
    {
        // No valid combatant: finish this opportunity instead of leaving a
        // confused unit stuck READY or repeatedly asking for player input.
        if (const int32* ID=UnitIDs.Find(Unit)) Scheduler->ForfeitCommand(*ID);
        return;
    }
    const FName SkillID=ChooseLegacyConfusionSkill(Unit);
    if (ResolveAffordableConfusionSkill(Unit,SkillID,Action.LegacyClass))
    {
        Action.Kind=EReditusATBActionKind::Skill;
        Action.ActionID=SkillID;
    }
    int32 Token=INDEX_NONE;
    SubmitReadyAction(Action,Token,-1.f);
}

void UReditusATBComponent::SynchronizeLegacyConfusion()
{
    TArray<AActor*> Units;
    UnitIDs.GenerateKeyArray(Units);
    const uint64 Epoch=ClockEpoch;
    for (AActor* Unit:Units)
    {
        if (!IsLegacyPlayer(Unit) || !UnitAlive(Unit) || !UnitIDs.Contains(Unit)) continue;
        const bool bConfused=IsConfusedPlayer(Unit);
        const bool bOwned=ReadObject(GetOwner(),TEXT("ATBCommandUnit"))==Unit ||
            ReadObject(GetOwner(),TEXT("CurrentCommandUnit"))==Unit;
        FReditusATBAction Pending;
        const bool bPending=GetPendingAction(Unit,Pending);
        if (bConfused && (!ReadBool(Unit,TEXT("isInputBlocked")) || bOwned))
        {
            if (!bPending || !Pending.bExecutionDispatched) ClearStaggeredCommand(Unit,false);
            else if (auto* Blocked=FindFProperty<FBoolProperty>(Unit->GetClass(),TEXT("isInputBlocked")))
                Blocked->SetPropertyValue_InContainer(Unit,true);
            if (auto* Player=Cast<APlayerController>(ReditusHackTargeting::PlayerController(GetOwner()))) Unit->DisableInput(Player);
            if (bOwned) OnUnitReadinessLost.Broadcast(Unit,GetUnitState(Unit).CycleToken);
            if (!bRunning || ClockEpoch!=Epoch) return;
        }
        // Replace an unexecuted manual intent on acquisition; return a queued
        // automatic intent to manual control if Confusion was cured instead.
        if (bPending && !Pending.bExecutionDispatched &&
            bConfused!=(Pending.TargetMode==ConfusionActionMode))
        {
            if (GetUnitState(Unit).Phase==EReditusATBPhase::Executing) RejectAction(Pending.ActionToken);
            else CancelPendingAction(Unit);
        }
        if (!bRunning || ClockEpoch!=Epoch) return;
        if (bConfused && CanSubmitReadyAction(Unit)) QueueConfusedAction(Unit);
        if (!bRunning || ClockEpoch!=Epoch) return;
    }
}
void UReditusATBComponent::SynchronizeLegacyStagger()
{
    struct FChangedUnit
    {
        AActor* Unit=nullptr;
        int32 Cycle=INDEX_NONE;
        bool bActionRunning=false;
        bool bCancelled=false;
        FReditusATBAction Cancelled;
    };
    TArray<FChangedUnit> Changes;
    // Update all phases before broadcasting: a handoff must not select a
    // second staggered ally that happens to appear later in the roster.
    for (const auto& Pair:UnitIDs)
    {
        const ReditusATBCore::Unit* State=Scheduler->Find(Pair.Value);
        if (!State || !UnitAlive(Pair.Key)) continue;
        const bool bHold=IsUnitStaggered(Pair.Key);
        const bool bChanged=bHold && !State->CommandBlocked;
        const int32 ActionToken=State->Action;
        const int32 Cycle=State->Cycle;
        const bool bActionRunning=State->State==ReditusATBCore::Phase::Executing ||
            (State->State==ReditusATBCore::Phase::CycleEnd && ActionToken!=INDEX_NONE);
        // A winding-up command is already the lost turn. If the enemy is still
        // filling or has already fired, carry the loss across stagger recovery.
        if (bChanged && !IsLegacyPlayer(Pair.Key))
        {
            const auto* Pending=PendingActions.Find(ActionToken);
            if (State->State==ReditusATBCore::Phase::Filling ||
                State->State==ReditusATBCore::Phase::CycleStart ||
                State->State==ReditusATBCore::Phase::CycleEnd ||
                (State->State==ReditusATBCore::Phase::Executing && Pending && Pending->bExecutionDispatched))
                EnemyStaggerSkips.Add(Pair.Value);
        }
        Scheduler->SetCommandBlocked(Pair.Value,bHold);
        const bool bForfeited=bHold && Scheduler->ForfeitCommand(Pair.Value);
        if (!bChanged && !bForfeited) continue;
        FChangedUnit& Change=Changes.AddDefaulted_GetRef();
        Change.Unit=Pair.Key; Change.Cycle=Cycle; Change.bActionRunning=bActionRunning;
        if (bForfeited)
        {
            Change.bCancelled=PendingActions.RemoveAndCopyValue(ActionToken,Change.Cancelled);
            ExecutionInterruptRequests.Remove(ActionToken);
        }
    }
    const uint64 Epoch=ClockEpoch;
    for (const FChangedUnit& Change:Changes)
    {
        const int32* Identity=UnitIDs.Find(Change.Unit);
        const ReditusATBCore::Unit* Current=Identity ? Scheduler->Find(*Identity) : nullptr;
        if (!Current || Current->Cycle!=Change.Cycle || !Current->CommandBlocked || !IsValid(Change.Unit)) continue;
        if (!IsUnitStaggered(Change.Unit)) { Scheduler->SetCommandBlocked(*Identity,false); continue; }
        ClearStaggeredCommand(Change.Unit,Change.bActionRunning);
        if (Change.bCancelled) OnActionCancelled.Broadcast(Change.Cancelled,false);
        if (!bRunning || ClockEpoch!=Epoch) return;
        if (!UnitIDs.Contains(Change.Unit) || !IsValid(Change.Unit)) continue;
        OnUnitReadinessLost.Broadcast(Change.Unit,Change.Cycle);
        if (!bRunning || ClockEpoch!=Epoch) return;
        // Never release a live animation/projectile's lane without its cleanup
        // acknowledgment. Existing interrupt-enabled actions use that handler.
        if (Change.bActionRunning) RequestExecutionInterruption(Change.Unit);
        if (!bRunning || ClockEpoch!=Epoch) return;
    }
}
void UReditusATBComponent::AdvanceFrozenStaggerRecovery()
{
    if (!bFreezeLegacyStagger || !bAdvanceLegacyStaggerOnCycleEnd) return;
    const uint64 Epoch=ClockEpoch;
    const auto Snapshot=Scheduler->Snapshot();
    for (const auto& State:Snapshot)
    {
        AActor* Unit=ResolveActor(State.ID);
        for (int32 Pulse=0; Pulse<8 && UnitAlive(Unit) && IsUnitStaggered(Unit) &&
            Scheduler->ConsumeBlockedRecovery(State.ID); ++Pulse)
        {
            AdvanceLegacyStaggerRecovery(Unit);
            if (!bRunning || IsBattleClockPaused() || ClockEpoch!=Epoch) return;
        }
        if (UnitIDs.Contains(Unit) && !IsUnitStaggered(Unit)) Scheduler->SetCommandBlocked(State.ID,false);
    }
}
FReditusATBUnitView UReditusATBComponent::GetUnitState(AActor* Unit) const
{
    FReditusATBUnitView Result;
    Result.Unit=Unit;
    const int32* Identity=UnitIDs.Find(Unit);
    const ReditusATBCore::Unit* State=Identity ? Scheduler->Find(*Identity) : nullptr;
    if (!State) return Result;
    static_assert(static_cast<int>(EReditusATBPhase::Filling)==static_cast<int>(ReditusATBCore::Phase::Filling) &&
        static_cast<int>(EReditusATBPhase::CycleStart)==static_cast<int>(ReditusATBCore::Phase::CycleStart) &&
        static_cast<int>(EReditusATBPhase::Ready)==static_cast<int>(ReditusATBCore::Phase::Ready) &&
        static_cast<int>(EReditusATBPhase::Preparing)==static_cast<int>(ReditusATBCore::Phase::Preparing) &&
        static_cast<int>(EReditusATBPhase::Queued)==static_cast<int>(ReditusATBCore::Phase::Queued) &&
        static_cast<int>(EReditusATBPhase::Executing)==static_cast<int>(ReditusATBCore::Phase::Executing) &&
        static_cast<int>(EReditusATBPhase::CycleEnd)==static_cast<int>(ReditusATBCore::Phase::CycleEnd) &&
        static_cast<int>(EReditusATBPhase::Inactive)==static_cast<int>(ReditusATBCore::Phase::Inactive),"ATB phase mapping changed");
    Result.Phase=static_cast<EReditusATBPhase>(State->State);
    Result.Gauge=static_cast<float>(State->Gauge);
    Result.CycleToken=State->Cycle;
    Result.CompletedCycles=State->CompletedCycles;
    Result.GaugeMultiplier=static_cast<float>(State->GaugeMultiplier);
    Result.PreparationMultiplier=static_cast<float>(State->PreparationMultiplier);
    const bool bStaggerHeld=bFreezeLegacyStagger && IsUnitStaggered(Unit);
    Result.bGaugePaused=(bFreezeLegacyStagger && State->CommandBlocked) || bStaggerHeld || State->PauseGauge || State->GaugeMultiplier<=0.0;
    Result.bPreparationPaused=State->CommandBlocked || bStaggerHeld || State->PausePreparation || State->PreparationMultiplier<=0.0;
    if (State->Action!=INDEX_NONE)
    {
        Result.PreparationRemaining=static_cast<float>(State->PreparationRemaining);
        Result.PreparationProgress=State->PreparationTotal>0.0 ? static_cast<float>(ReditusATBCore::Fraction(1.0-State->PreparationRemaining/State->PreparationTotal)) : 1.f;
    }
    return Result;
}
bool UReditusATBComponent::GetPendingAction(AActor* Unit,FReditusATBAction& Action) const
{
    Action=FReditusATBAction();
    const int32* ID=UnitIDs.Find(Unit);
    const ReditusATBCore::Unit* State=ID ? Scheduler->Find(*ID) : nullptr;
    const FReditusATBAction* Saved=State ? PendingActions.Find(State->Action) : nullptr;
    if (!Saved) return false;
    Action=*Saved;
    return true;
}
TArray<FReditusATBUnitView> UReditusATBComponent::GetUnitStates() const
{
    TArray<FReditusATBUnitView> Result;
    // Existing PickNextATBCommandUnit graphs consume this array. Put Ready
    // units first in arrival order, preserving all other states and party slots.
    for (const ReditusATBCore::Unit& State : Scheduler->SnapshotInCommandOrder()) Result.Add(GetUnitState(ResolveActor(State.ID)));
    return Result;
}
void UReditusATBComponent::RequestAmp(AActor* Unit)
{
    if (!bRunning || !UnitAlive(Unit) || Tuning.AmpGain<=0) return;
    const int32 CycleToken=GetUnitState(Unit).CycleToken;
    if (BlocksPersonalAmp(Unit,this,CycleToken)) return;

    // Keep the existing Blueprint callback for AMP feedback. For Reditus units,
    // the final amount is authoritative even if a legacy exhaustion gate or a
    // duplicated delegate listener remains in that callback.
    auto* Total=FindFProperty<FIntProperty>(Unit->GetClass(),TEXT("TotalAmpPoints"));
    auto* Capacity=FindFProperty<FIntProperty>(Unit->GetClass(),TEXT("MaxExhaustionPoints"));
    const bool bHasAmp=Total && Capacity;
    const int32 Expected=bHasAmp ? ReditusAmpRules::Award(Total->GetPropertyValue_InContainer(Unit),
        Tuning.AmpGain,Capacity->GetPropertyValue_InContainer(Unit)) : 0;
    const uint64 Epoch=ClockEpoch;
    OnAmpGainRequested.Broadcast(Unit,Tuning.AmpGain);
    if (bHasAmp && bRunning && Epoch==ClockEpoch && UnitAlive(Unit) &&
        GetUnitState(Unit).CycleToken==CycleToken)
        Total->SetPropertyValue_InContainer(Unit,Expected);
}
bool UReditusATBComponent::CompleteCycleStart(AActor* Unit,int32 CycleToken,bool bCanAct)
{
    if (!bRunning) return false;
    const int32* Identity=UnitIDs.Find(Unit);
    const ReditusATBCore::Unit* State=Identity ? Scheduler->Find(*Identity) : nullptr;
    const auto Active=Scheduler->ActiveWork();
    if (!State || State->Cycle!=CycleToken || Active.Kind!=ReditusATBCore::WorkKind::CycleStart ||
        Active.Unit!=*Identity || Active.Cycle!=CycleToken) return false;
    if (!UnitAlive(Unit)) { UnregisterUnit(Unit); return false; }
    const bool bFirst=State->CompletedCycles==0;
    const bool bAmbushRecovery=ReadBool(Unit,AmbushedProperty);
    if (EnemyStaggerSkips.Contains(*Identity) || bAmbushRecovery || IsIncapacitated(Unit) || IsUnitStaggered(Unit)) bCanAct=false;
    const bool bAccepted=Scheduler->CompleteStart(*Identity,CycleToken,bCanAct);
    if (!bAccepted) return false;
    EnemyStaggerSkips.Remove(*Identity);
    if (bAmbushRecovery) ResolveAmbushFacing(Unit);
    NotifyCycleStartCompleted(Unit,CycleToken,bFirst,bCanAct);
    return true;
}
void UReditusATBComponent::FinishSynchronousCycleStart(AActor* Unit,int32 CycleToken)
{
    if (!bRunning || !bFinishSynchronousLegacyCycleStart) return;
    const auto Active=Scheduler->ActiveWork();
    const int32* Identity=UnitIDs.Find(Unit);
    if (!Identity || Active.Kind!=ReditusATBCore::WorkKind::CycleStart ||
        Active.Unit!=*Identity || Active.Cycle!=CycleToken) return;
    // A lethal poison tick cannot leave a dead actor holding the start lane.
    if (!UnitAlive(Unit)) { UnregisterUnit(Unit); return; }
    // An explicit acknowledgment already changes Active, so this cannot grant
    // AMP/Ready twice. This is for the synchronous legacy status graph only.
    CompleteCycleStart(Unit,CycleToken,!IsIncapacitated(Unit) && !IsUnitStaggered(Unit));
}
bool UReditusATBComponent::RevalidateActionTargets(FReditusATBAction& Action) const
{
    if (Action.TargetMode==ConfusionActionMode)
    {
        if (Action.Targets.Num()!=1 || !UnitIDs.Contains(Action.Targets[0]) ||
            !UnitAlive(Action.Targets[0]) || ReadBool(Action.Targets[0],TEXT("IsDead?")))
        {
            AActor* Target=ChooseConfusedTarget(Action.Unit);
            if (!Target) return false;
            Action.Targets={Target};
        }
        // Recheck equipment and MP before dispatching the queued Blueprint.
        if (Action.Kind==EReditusATBActionKind::Skill &&
            !ResolveAffordableConfusionSkill(Action.Unit,Action.ActionID,Action.LegacyClass))
        {
            Action.Kind=EReditusATBActionKind::Attack;
            Action.ActionID=NAME_None;
            Action.LegacyClass=nullptr;
        }
        return true;
    }
    if (Action.TargetMode==TEXT("CaveProtect"))
    {
        AActor* Macy=Action.Targets.Num()==1 ? Action.Targets[0] : nullptr;
        return ReditusBandit::IsMacy(Macy) && UnitIDs.Contains(Macy) && UnitAlive(Macy) &&
            !ReadBool(Macy,TEXT("IsDead?")) && !ReditusBandit::Protected(Macy) &&
            ReadNumber(Action.Unit,TEXT("currentMP"),0)>=15;
    }
    static const FName LivingAlly(TEXT("SingleLivingAlly"));
    static const FName AllLivingAllies(TEXT("AllLivingAllies"));
    if (Action.TargetMode!=LivingAlly && Action.TargetMode!=AllLivingAllies) return true;
    UObject* Battle=nullptr;
    if (IsValid(GetOwner()))
        if (auto* Field=FindFProperty<FObjectPropertyBase>(GetOwner()->GetClass(),TEXT("currentBattle")))
            Battle=Field->GetObjectPropertyValue_InContainer(GetOwner());
    TArray<AActor*> Allies=ActorList(Battle,IsLegacyPlayer(Action.Unit) ? TEXT("playerUnits") : TEXT("enemyUnits"));
    // Include the registered roster too: the legacy death path can remove a
    // dead target from currentBattle before this queued action is dispatched.
    for (const auto& State:Scheduler->Snapshot())
    {
        AActor* Candidate=ResolveActor(State.ID);
        if (IsValid(Candidate) && IsLegacyPlayer(Candidate)==IsLegacyPlayer(Action.Unit)) Allies.AddUnique(Candidate);
    }
    Allies.AddUnique(Action.Unit);
    const auto Living=[this,&Allies](AActor* Candidate)
    {
        return Allies.Contains(Candidate) && UnitAlive(Candidate) && !ReadBool(Candidate,TEXT("IsDead?"));
    };
    if (Action.TargetMode==AllLivingAllies)
    {
        Action.Targets.Reset();
        for (AActor* Candidate:Allies) if (Living(Candidate)) Action.Targets.AddUnique(Candidate);
        return Action.Targets.Num()>0;
    }
    AActor* Original=Action.Targets.Num()>0 ? Action.Targets[0] : nullptr;
    if (Living(Original)) return true;
    if (!bRetargetLostLivingAlly) return false;
    const int32 Start=Allies.IndexOfByKey(Original);
    // Preserve party order, moving forward from the lost target if present.
    for (int32 Step=1; Step<=Allies.Num(); ++Step)
    {
        const int32 Index=(FMath::Max(-1,Start)+Step)%Allies.Num();
        AActor* Candidate=Allies[Index];
        if (Candidate!=Action.Unit && Living(Candidate))
        { Action.Targets.Reset(); Action.Targets.Add(Candidate); return true; }
    }
    if (Living(Action.Unit))
    { Action.Targets.Reset(); Action.Targets.Add(Action.Unit); return true; }
    return false;
}
void UReditusATBComponent::NotifyCycleStartCompleted(AActor* Unit,int32 CycleToken,bool bFirst,bool bCanAct)
{
    // Phase turn triggers must precede OnUnitReady, where the AI commits its next skill.
    if (IsValid(Unit)) if (auto* Phases=Unit->FindComponentByClass<UReditusEnemyPhaseComponent>())
        if (Phases->bObserveCombat) Phases->NotifyTurnStarted(GetUnitState(Unit).CompletedCycles+1);
    if (Tuning.AmpTiming==EReditusATBAmpTiming::PersonalCycle &&
        (!bFirst || Tuning.bAmpOnFirstCycle) && (bCanAct || Tuning.bAmpOnSkippedCycles)) RequestAmp(Unit);
    // The AMP Blueprint callback may stop the clock or remove this actor.
    if (bCanAct) NotifyReady(Unit,CycleToken);
}
float UReditusATBComponent::GetPreparationTime(const FReditusATBAction& Action) const
{
    if (!Action.ActionID.IsNone())
        if (const float* Duration=Tuning.PreparationByID.Find(Action.ActionID)) return FMath::IsFinite(*Duration) ? FMath::Max(0.f,*Duration) : 0.f;
    for (UClass* Type=Action.LegacyClass.Get(); Type && Type->IsChildOf(AActor::StaticClass()); Type=Type->GetSuperClass())
    {
        const TSubclassOf<AActor> Key(Type);
        if (const float* Duration=Tuning.PreparationByClass.Find(Key)) return FMath::IsFinite(*Duration) ? FMath::Max(0.f,*Duration) : 0.f;
    }
    float Duration=Tuning.CustomPreparation;
    switch (Action.Kind)
    {
    case EReditusATBActionKind::Attack: Duration=Tuning.AttackPreparation; break;
    case EReditusATBActionKind::Skill: Duration=Action.bEnemyOverdrive ? Tuning.OverdrivePreparation : Tuning.SkillPreparation; break;
    case EReditusATBActionKind::Item: Duration=Tuning.ItemPreparation; break;
    case EReditusATBActionKind::Overdrive: Duration=Tuning.OverdrivePreparation; break;
    case EReditusATBActionKind::Defend: Duration=Tuning.DefendPreparation; break;
    default: break;
    }
    return FMath::IsFinite(Duration) ? FMath::Max(0.f,Duration) : 0.f;
}
bool UReditusATBComponent::SubmitAction(const FReditusATBAction& Action,int32& ActionToken,float PreparationOverride)
{
    ActionToken=INDEX_NONE;
    if (!CanIssueCommands(Action.Unit)) return false;
    return SubmitReadyAction(Action,ActionToken,PreparationOverride);
}
bool UReditusATBComponent::SubmitReadyAction(const FReditusATBAction& Request,int32& ActionToken,float PreparationOverride)
{
    FReditusATBAction Action=Request;
    ChooseCaveAction(Action);
    ActionToken=INDEX_NONE;
    const int32* Identity=UnitIDs.Find(Action.Unit);
    if (!Identity || !CanSubmitReadyAction(Action.Unit) || !FMath::IsFinite(PreparationOverride)) return false;
    int32 CommittedAmp = FMath::Max(0, Action.AmpCommitted);
    if (const auto* Lesson=ReditusStorm::Find(this))
    {
        if (Action.Unit!=Lesson->Speaker() || Action.Targets.Num()!=1) return false;
        if (Lesson->bBait)
        {
            if (Action.Kind!=EReditusATBActionKind::Skill || Action.ActionID!=TEXT("RageBait") || Action.Targets[0]!=Action.Unit) return false;
        }
        else if (Action.Kind!=EReditusATBActionKind::Attack || Action.Targets[0]!=Lesson->Boar.Get() || CommittedAmp!=2) return false;
    }
    // Overdrive was priced when it was selected. Ordinary moves, including
    // Macy's, use their own matching class/profile rule exactly once.
    const bool bProfiledEnemy = Action.bEnemyOverdrive || TryResolveProfiledEnemyAmp(Action, CommittedAmp);
    const float Preparation=PreparationOverride>=0.f ? PreparationOverride : GetPreparationTime(Action);
    const int32 Token=Scheduler->Submit(*Identity,Preparation);
    if (Token<0) return false;
    FReditusATBAction Saved=Action;
    if (Saved.TargetMode.IsNone() && Saved.LegacyClass &&
        (Saved.Kind==EReditusATBActionKind::Skill || Saved.Kind==EReditusATBActionKind::Overdrive || Saved.Kind==EReditusATBActionKind::Item))
    {
        // Legacy Blueprint SubmitAction graphs predate TargetMode. Keep them
        // compatible by reading their existing class metadata, never guessing
        // healing from display names or redirecting a revival to a living actor.
        UObject* Defaults=Saved.LegacyClass->GetDefaultObject();
        const int32 SkillType=static_cast<int32>(ReadNumber(Defaults,TEXT("skillType"),INDEX_NONE));
        const int32 Filter=static_cast<int32>(ReadNumber(Defaults,TEXT("unitFilter"),INDEX_NONE));
        if (Saved.Kind==EReditusATBActionKind::Item && Filter==2) Saved.TargetMode=TEXT("SingleDeadAlly");
        else if (SkillType==1) Saved.TargetMode=TEXT("SingleLivingAlly");
        else if (SkillType==3) Saved.TargetMode=TEXT("AllLivingAllies");
    }
    Saved.ActionToken=Token; Saved.CycleToken=Scheduler->Find(*Identity)->Cycle;
    Saved.bManagedEnemyAmp = bProfiledEnemy && CommittedAmp > 0;
    Saved.bExecutionDispatched = false;
    Saved.ManagedEnemyAmpSpent = 0;
    Saved.EnemyAmpBeat = 0;
    Saved.EnemyAmpBeatTimeRemaining = 0.0;
    Saved.ManagedEnemyAmpParticle.Reset();
    Saved.AmpCommitted = CommittedAmp;
    if (Saved.TargetMode==ReditusHackTargeting::TargetMode()) Saved.AmpCommitted=0;
    PendingActions.Add(Token,Saved); ActionToken=Token;
    return true;
}
int32 UReditusATBComponent::ScaleEnemyAmpDamage(AActor* BattleController, AActor* Attacker, int32 Damage)
{
    if (Damage <= 0 || !IsValid(BattleController) || !IsValid(Attacker)) return Damage;
    const auto* Clock = BattleController->FindComponentByClass<UReditusATBComponent>();
    if (!Clock || !Clock->bRunning) return Damage;
    const auto Active = Clock->Scheduler->ActiveWork();
    const auto* Action = Active.Kind == ReditusATBCore::WorkKind::Action ? Clock->PendingActions.Find(Active.Action) : nullptr;
    if (!Action || Action->Unit != Attacker || !Action->bExecutionDispatched || Action->ManagedEnemyAmpSpent <= 0)
        return Damage;
    const double Bonus = ReditusATBCore::NonNegative(Clock->EnemyAmpDamageBonusPerPoint);
    const double Scaled = Damage * (1.0 + Bonus * Action->ManagedEnemyAmpSpent);
    return Scaled >= MAX_int32 ? MAX_int32 : static_cast<int32>(Scaled + 0.5);
}

bool UReditusATBComponent::CompleteAction(int32 ActionToken)
{
    if (!bRunning || !Scheduler->CompleteAction(ActionToken)) return false;
    ExecutionInterruptRequests.Remove(ActionToken);
    // ATB actions can bypass the legacy command nodes that turn off AMP FX.
    if (FReditusATBAction* Action=PendingActions.Find(ActionToken))
    {
        if (Action->bExecutionDispatched && ReditusBandit::IsHound(Action->Unit))
            HoundTurns=Action->ActionID==TEXT("Lick") ? 0 : FMath::Min(3,HoundTurns+1);
        FinishQueuedHack(GetOwner(),*Action);
        ClearEnemyAmpParticle(*Action);
        ClearAmpParticle(Action->Unit);
    }
    return true;
}
bool UReditusATBComponent::RejectAction(int32 ActionToken)
{
    if (!bRunning) return false;
    const FReditusATBAction* Saved=PendingActions.Find(ActionToken);
    const bool bForfeit=Saved && IsUnitStaggered(Saved->Unit);
    // Status may arrive inside Blueprint validation, before the next native
    // tick has synchronized the lock. End that cycle instead of requeueing it.
    if (!(bForfeit ? Scheduler->CompleteAction(ActionToken) : Scheduler->RejectAction(ActionToken))) return false;
    ExecutionInterruptRequests.Remove(ActionToken);
    FReditusATBAction Removed;
    if (PendingActions.RemoveAndCopyValue(ActionToken,Removed))
    {
        FinishQueuedHack(GetOwner(),Removed);
        ClearEnemyAmpParticle(Removed);
        RefundProfiledEnemyAmp(Removed);
        OnActionCancelled.Broadcast(Removed,false);
        NotifyReady(Removed.Unit,Removed.CycleToken);
    }
    return true;
}
bool UReditusATBComponent::CancelPendingAction(AActor* Unit)
{
    const int32* Identity=UnitIDs.Find(Unit);
    const ReditusATBCore::Unit* State=Identity ? Scheduler->Find(*Identity) : nullptr;
    if (!bRunning || !State) return false;
    const int32 Token=State->Action;
    if (!Scheduler->CancelPending(*Identity)) return false;
    FReditusATBAction Removed;
    if (PendingActions.RemoveAndCopyValue(Token,Removed))
    {
        OnActionCancelled.Broadcast(Removed,false);
        NotifyReady(Removed.Unit,Removed.CycleToken);
    }
    return true;
}
bool UReditusATBComponent::CompleteCycleEnd(AActor* Unit,int32 CycleToken)
{
    const int32* Identity=UnitIDs.Find(Unit);
    const ReditusATBCore::Unit* State=Identity ? Scheduler->Find(*Identity) : nullptr;
    if (!bRunning || !State) return false;
    const int32 Token=State->Action;
    const bool bFrozen=bFreezeLegacyStagger && (State->CommandBlocked || IsUnitStaggered(Unit));
    if (!Scheduler->CompleteEnd(*Identity,CycleToken,CoreSettings(Tuning,bFreezeLegacyStagger))) return false;
    ReditusStorm::FinishTurn(*this,Unit);
    PendingActions.Remove(Token);
    ExecutionInterruptRequests.Remove(Token);
    if (bAdvanceLegacyStaggerOnCycleEnd && !bFrozen) AdvanceLegacyStaggerRecovery(Unit);
    return true;
}
bool UReditusATBComponent::AdvanceEnemyAmpBuildup(FReditusATBAction& Action, double Elapsed)
{
    if (!Action.bManagedEnemyAmp || Action.AmpCommitted <= 0) return false;
    int32 Available = 0;
    if (!FindSpendableEnemyAmp(Action, Available))
    {
        Action.AmpCommitted = 0;
        ClearEnemyAmpParticle(Action);
        return false;
    }
    if (Action.EnemyAmpBeat > 0)
    {
        Action.EnemyAmpBeatTimeRemaining -= Elapsed;
        if (Action.EnemyAmpBeatTimeRemaining > 0.0) return true;
    }
    if (Action.EnemyAmpBeat >= FMath::Min(3, Action.AmpCommitted)) return false;

    // Hold the execution slot for each beat, including the final one.
    ++Action.EnemyAmpBeat;
    ClearEnemyAmpParticle(Action);
    Action.ManagedEnemyAmpParticle = PlayEnemyAmpBeat(Action.Unit, Action.EnemyAmpBeat, EnemyAmpParticleTemplates, EnemyAmpSound);
    Action.EnemyAmpBeatTimeRemaining = FMath::Max(0.05, ReditusATBCore::NonNegative(EnemyAmpBeatSeconds));
    return true;
}

void UReditusATBComponent::DispatchActionWhenReady(int32 ActionToken, double Elapsed)
{
    auto* Saved = PendingActions.Find(ActionToken);
    if (!Saved)
    {
        Scheduler->RejectAction(ActionToken);
        return;
    }
    if (Saved->bExecutionDispatched) return;

    FReditusATBAction Copy = *Saved;
    // A unit can lose its target or be disabled while its AMP is building.
    if (IsIncapacitated(Copy.Unit) || IsUnitStaggered(Copy.Unit) || !RevalidateActionTargets(Copy))
    {
        if (CompleteAction(ActionToken)) OnActionCancelled.Broadcast(Copy, false);
        return;
    }
    if (Copy.Kind==EReditusATBActionKind::Custom && Copy.ActionID==TEXT("Reditus.RunEscape"))
    {
        Saved->bExecutionDispatched=true;
        auto* Presenter=GetOwner()->FindComponentByClass<UReditusBattleHUDPresenterComponent>();
        if (!Presenter || !Presenter->BeginEscapeExecution(Copy.Unit,ActionToken)) CompleteAction(ActionToken);
        return;
    }
    // A drain during the lead-in must not turn an Overdrive into a free attack.
    if (Copy.bEnemyOverdrive && (!ReadBool(Copy.Unit,TEXT("OverdriveEntered")) ||
        ReadNumber(Copy.Unit,TEXT("TotalAmpPoints"),0)<Copy.AmpCommitted))
    {
        if (CompleteAction(ActionToken)) OnActionCancelled.Broadcast(Copy,false);
        return;
    }
    if (AdvanceEnemyAmpBuildup(*Saved, Elapsed)) return;

    // Shared by Attack, Skill and Overdrive, after committed targets are valid.
    // The pending action retains AMP while the cinematic lead-in runs; the
    // original adapter receives it only after the camera is ready. Multi-hit
    // callbacks never revisit this gate once bExecutionDispatched is true.
    if (auto* Presentation=GetOwner()->FindComponentByClass<UReditusAmpPresentationComponent>())
        if (!Presentation->PrepareActionCamera(*Saved)) return;

    Saved->Targets = MoveTemp(Copy.Targets);
    Saved->Kind = Copy.Kind;
    Saved->ActionID = Copy.ActionID;
    Saved->LegacyClass = Copy.LegacyClass;
    SpendProfiledEnemyAmp(*Saved);
    Saved->bExecutionDispatched = true;
    Copy = *Saved;
    // The legacy controller copies AmpCommitted into CurrentAmpPointsInPlay.
    // Native enemy AMP already scales each hit using the spent points.
    if (Copy.bManagedEnemyAmp) Copy.AmpCommitted = 0;
    if (Copy.TargetMode==ReditusHackTargeting::TargetMode())
    {
        FReditusATBAction* Hack=PendingActions.Find(Copy.ActionToken);
        if (!Hack || !BeginQueuedHack(GetOwner(),Copy))
        {
            RejectAction(Copy.ActionToken);
            return;
        }
        Hack->TargetMode=ActiveHackTargetMode;
    }
    if (IsValid(Copy.Unit)) if (auto* Phases=Copy.Unit->FindComponentByClass<UReditusEnemyPhaseComponent>())
        Phases->NotifyActionExecuting(Copy.ActionID,Copy.LegacyClass);
    if (Copy.bEnemyOverdrive)
    {
        if (auto* Reset=Copy.Unit->FindFunction(TEXT("ResetOverdrivePoints")))
            if (Reset->NumParms==0) Copy.Unit->ProcessEvent(Reset,nullptr);
        // ResetOverdrivePoints clears the values directly. Send zero through the
        // setter as well to update the gauge and re-arm its Do Once before a big hit.
        if (auto* SetPoints=Copy.Unit->FindFunction(TEXT("SetOverDrivePoints")))
        {
            if (SetPoints->NumParms==1 && FindFProperty<FFloatProperty>(SetPoints,TEXT("overdrivepoints")))
            {
                FStructOnScope Zero(SetPoints);
                Copy.Unit->ProcessEvent(SetPoints,Zero.GetStructMemory());
            }
        }
    }
    OnExecuteActionRequested.Broadcast(Copy);
}

void UReditusATBComponent::WarnAttackTargets(AActor* BattleController)
{
    auto* Target = Cast<AActor>(ReadObject(BattleController, TEXT("currentTargetUnit")));
    if (!IsLegacyPlayer(Target)) return;
    auto* Skill = ReadObject(BattleController, TEXT("currentSkill"));
    const auto* Single = IsValid(Skill) ? FindFProperty<FBoolProperty>(Skill->GetClass(), TEXT("OneUnitAttack?")) : nullptr;
    if (Single && !Single->GetPropertyValue_InContainer(Skill))
    {
        auto* Battle = ReadObject(BattleController, TEXT("currentBattle"));
        if (Battle)
        {
            for (auto* Player : ActorList(Battle, TEXT("playerUnits"))) ShowBlockCue(BattleController, Player);
            return;
        }
    }
    ShowBlockCue(BattleController, Target);
}

bool UReditusATBComponent::ShowBlockCue(AActor* BattleController, AActor* Defender)
{
    auto* Attacker = Cast<AActor>(ReadObject(BattleController, TEXT("currentAttackingUnit")));
    if (!IsValid(Attacker) || IsLegacyPlayer(Attacker) || !IsLegacyPlayer(Defender) ||
        ReadObject(Defender, TEXT("battleController")) != BattleController ||
        ReadNumber(Defender, TEXT("currentHP"), 0) <= 0 || ReadBool(Defender, TEXT("Swallowed"))) return false;

    // Use the defender's per-unit head marker so flying and mounted characters
    // keep the same clearance as their own targeting icon. Never use the attacker.
    auto* Anchor = Cast<USceneComponent>(ReadObject(Defender, TEXT("TargetIconWidget")));
    if (!IsValid(Anchor)) Anchor = Cast<USceneComponent>(ReadObject(Defender, TEXT("AggroIndicator")));
    if (!IsValid(Anchor)) Anchor = Defender->GetRootComponent();
    auto* Template = GetDefault<UReditusBlockNotify>()->ExclamationMark;
    if (!IsValid(Anchor) || !Template || !Defender->GetWorld()) return false;

    // Several simultaneous projectiles can share one block window.
    auto* Clock = BattleController->FindComponentByClass<UReditusATBComponent>();
    const float Now = Defender->GetWorld()->GetTimeSeconds();
    if (Clock)
    {
        if (const float* Last = Clock->LastBlockCues.Find(Defender))
            if (Now - *Last < .05f) return true;
    }
    const FVector Location = Anchor->GetComponentLocation() + FVector(0.f, 0.f, 12.f);
    auto* Mark = UGameplayStatics::SpawnEmitterAttached(Template, Anchor, NAME_None, Location,
        FRotator::ZeroRotator, FVector(2.f), EAttachLocation::KeepWorldPosition, true);
    if (Mark && Clock) Clock->LastBlockCues.Add(Defender, Now);
    return Mark != nullptr;
}

namespace
{
    // These older attacks resolve damage from movement completion, before
    // an animation contact notify could fire. Only count the attacking leg.
    UTimelineComponent* ContactMove(AActor* Actor, UObject* Skill)
    {
        if (!IsValid(Skill) || !ReadBool(Actor, TEXT("JumpAttack"))) return nullptr;
        const FName Class = Skill->GetClass()->GetFName();
        if (Class != TEXT("BP_SleepFang_C") && Class != TEXT("BP_SharkAttack_C") &&
            Class != TEXT("BP_Consume_C")) return nullptr;
        auto* Move = Cast<UTimelineComponent>(ReadObject(Actor, TEXT("MoveOverTime")));
        return Move && Move->IsPlaying() && Move->GetPlayRate() > 0.f ? Move : nullptr;
    }

    // Original Aranea, Slave Crown and the training dummy call HeremusMelee
    // directly on these contacts. Other Pixel2D tracks own their block events.
    const FPixel2DAnimNode_AssetSprite* LegacyContactNode(AActor* Actor)
    {
        auto* Sprite = Actor->FindComponentByClass<UPixel2DComponent>();
        const auto* Anim = Sprite ? Sprite->AnimScriptInstance : nullptr;
        if (!Anim || !Sprite->GetFlipbook()) return nullptr;
        const FName Class = Anim->GetClass()->GetFName();
        if (Class != TEXT("BP_AraneaBattleAnim_C") && Class != TEXT("BP_SlaveCrownAnim_C") &&
            Class != TEXT("Bp_BattleDummyAnimInstance_C")) return nullptr;
        for (TFieldIterator<FStructProperty> It(Anim->GetClass()); It; ++It)
        {
            if (It->Struct != FPixel2DAnimNode_AssetSprite::StaticStruct()) continue;
            const auto* Node = It->ContainerPtrToValuePtr<FPixel2DAnimNode_AssetSprite>(Anim);
            if (Node->AssetFlipbook == Sprite->GetFlipbook() && Node->NotifyEvents.Num()) return Node;
        }
        return nullptr;
    }
}

void UReditusATBComponent::UpdateBlockCue()
{
    auto* Attacker = Cast<AActor>(ReadObject(GetOwner(), TEXT("currentAttackingUnit")));
    auto* Target = Cast<AActor>(ReadObject(GetOwner(), TEXT("currentTargetUnit")));
    if (!IsValid(Attacker) || IsLegacyPlayer(Attacker) || !IsLegacyPlayer(Target))
    {
        CueAttacker.Reset();
        return;
    }
    UObject* Track = nullptr;
    float Time = 0.f, Next = TNumericLimits<float>::Max();
    if (auto* Move = ContactMove(Attacker, ReadObject(GetOwner(), TEXT("currentSkill"))))
    {
        Track = Move;
        Time = Move->GetPlaybackPosition() / Move->GetPlayRate();
        Next = Move->GetTimelineLength() / Move->GetPlayRate();
    }
    else if (const auto* Node = LegacyContactNode(Attacker))
    {
        Track = Node->AssetFlipbook;
        Time = Node->RelativeTimeInFlipbook;
        for (const auto& Key : Node->NotifyEvents)
        {
            if (!Key.bEnabled || (Key.NotifyName != TEXT("SlaveCrownAttack") &&
                Key.NotifyName != TEXT("DummyParryWindow"))) continue;
            const float Contact = Key.NormalisedTriggerOffset * Node->AssetFlipbook->GetTotalDuration();
            if (Contact > Time) Next = FMath::Min(Next, Contact);
        }
    }
    if (Attacker != CueAttacker.Get() || CueSequence.Get() != Track || Time < LastCuePlayback)
    {
        CueAttacker = Attacker;
        CueSequence = Track;
        LastWarnedImpact = -1.f;
    }
    LastCuePlayback = Time;
    if (Next > Time && Next > LastWarnedImpact && Next - Time <= BlockCueLead)
    {
        WarnAttackTargets(GetOwner());
        LastWarnedImpact = Next;
    }
}

void UReditusATBComponent::TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime,TickType,ThisTickFunction);
    if (!bRunning || IsBattleClockPaused()) return;
    UpdateBlockCue();
    const uint64 TickEpoch=ClockEpoch;
    auto* Lesson=ReditusStorm::Find(this);
    if (Lesson && (!UnitAlive(Lesson->Airloft.Get()) || !UnitAlive(Lesson->Caeser.Get()) ||
        !UnitAlive(Lesson->Boar.Get()) || !UnitIDs.Contains(Lesson->Speaker()) || IsConfusedPlayer(Lesson->Speaker())))
    {
        ReditusStorm::End(this);
        Lesson=nullptr;
    }
    TArray<AActor*> Removed;
    for (const auto& Pair : UnitIDs)
    {
        if (!UnitAlive(Pair.Key)) { Removed.Add(Pair.Key); continue; }
        const float* Override=SpeedOverrides.Find(Pair.Key);
        const ReditusATBCore::Unit* State=Scheduler->Find(Pair.Value);
        const double LiveSpeed=Override ? *Override : bReadLiveSpeed ? ReadNumber(Pair.Key,SpeedProperty,State ? State->Speed : 0.0) : State ? State->Speed : 0.0;
        Scheduler->SetSpeed(Pair.Value,LiveSpeed);
        UpdateTimingRates(Pair.Key,Pair.Value);
        // UpdateTimingRates restores the normal rates every tick after the lesson.
        if (Lesson)
        {
            if (auto* Entry=Scheduler->Find(Pair.Value))
            {
                if (Pair.Key!=Lesson->Speaker()) Entry->PauseGauge=true;
                else if (Entry->State==ReditusATBCore::Phase::Filling) Entry->Gauge=1.0;
            }
        }
    }
    for (AActor* Unit : Removed)
    {
        UnregisterUnit(Unit);
        if (!bRunning || IsBattleClockPaused() || ClockEpoch!=TickEpoch) return;
    }
    SynchronizeLegacyStagger();
    if (!bRunning || IsBattleClockPaused() || ClockEpoch!=TickEpoch) return;
    SynchronizeLegacyConfusion();
    if (!bRunning || IsBattleClockPaused() || ClockEpoch!=TickEpoch) return;
    // The old turn-order branch owned the bridge rescue. ATB must check the
    // same story gate before selecting new work, never during an attack/end.
    if (Scheduler->ActiveWork().Kind==ReditusATBCore::WorkKind::None &&
        ReditusFirstBattleRescue::TryBegin(*this)) return;
    const double Elapsed=ReditusATBCore::NonNegative(DeltaTime)*ReditusATBCore::NonNegative(Tuning.ClockMultiplier);
    if (!std::isfinite(Elapsed) || Elapsed<=0.0) return;
    // A pushed-back READY unit refills in the same cycle, without replaying start effects.
    TArray<FReditusATBUnitView> Before=GetUnitStates();
    AdvanceEscapeRecovery(Elapsed);
    AdvanceFrozenStaggerRecovery();
    if (!bRunning || IsBattleClockPaused() || ClockEpoch!=TickEpoch) return;
    for (const FReditusATBUnitView& State : Before)
        if (State.Phase==EReditusATBPhase::Filling)
        {
            const FReditusATBUnitView After=GetUnitState(State.Unit);
            if (After.Phase==EReditusATBPhase::Ready && After.CycleToken==State.CycleToken) NotifyReady(State.Unit,State.CycleToken);
            if (!bRunning || IsBattleClockPaused() || ClockEpoch!=TickEpoch) return;
        }
    if (!bRunning || IsBattleClockPaused() || ClockEpoch!=TickEpoch) return;
    if (Tuning.AmpTiming==EReditusATBAmpTiming::SharedPulse && FMath::IsFinite(Tuning.SharedAmpPulseSeconds) && Tuning.SharedAmpPulseSeconds>0.f)
    {
        PulseElapsed+=Elapsed;
        const double Interval=Tuning.SharedAmpPulseSeconds;
        int32 Pulses=0;
        while (PulseElapsed>=Interval && bRunning && !IsBattleClockPaused() && Pulses<FMath::Max(1,Tuning.MaxAmpPulsesPerTick))
        {
            ++Pulses;
            PulseElapsed-=Interval;
            TArray<AActor*> Recipients;
            UnitIDs.GenerateKeyArray(Recipients);
            for (AActor* Unit : Recipients)
            {
                if (UnitIDs.Contains(Unit)) RequestAmp(Unit);
                if (!bRunning || IsBattleClockPaused() || ClockEpoch!=TickEpoch) return;
            }
        }
    }
    else PulseElapsed=0.0;
    if (!bRunning || IsBattleClockPaused()) return;
    if (Tuning.bAllowEffectFreeReadinessDuringActions &&
        Scheduler->ActiveWork().Kind==ReditusATBCore::WorkKind::Action)
    {
        // Snapshot because OnUnitReady can submit an action or remove a unit.
        auto Candidates=Scheduler->Snapshot();
        std::sort(Candidates.begin(),Candidates.end(),[](const ReditusATBCore::Unit& A,const ReditusATBCore::Unit& B)
        {
            return A.EligibleAt<B.EligibleAt || (A.EligibleAt==B.EligibleAt && A.ID<B.ID);
        });
        for (const auto& Candidate : Candidates)
        {
            if (Candidate.State!=ReditusATBCore::Phase::CycleStart) continue;
            AActor* ReadyUnit=ResolveActor(Candidate.ID);
            if (!EnemyStaggerSkips.Contains(Candidate.ID) && CanResolveStartWithoutEffects(ReadyUnit,HPProperty) &&
                Scheduler->CompleteEffectFreeStartDuringAction(Candidate.ID,Candidate.Cycle))
            {
                ClearDefendStance(ReadyUnit);
                NotifyCycleStartCompleted(ReadyUnit,Candidate.Cycle,Candidate.CompletedCycles==0,true);
                if (!bRunning || IsBattleClockPaused() || ClockEpoch!=TickEpoch) return;
            }
        }
    }
    ReditusATBCore::Work Task=Scheduler->Poll();
    if (Task.Kind==ReditusATBCore::WorkKind::None)
    {
        const auto Active = Scheduler->ActiveWork();
        const auto* Action = Active.Kind == ReditusATBCore::WorkKind::Action ? PendingActions.Find(Active.Action) : nullptr;
        if (!Action || Action->bExecutionDispatched) return;
        Task = Active;
    }
    AActor* Unit=ResolveActor(Task.Unit);
    if (!UnitAlive(Unit)) { UnregisterUnit(Unit); return; }
    if (Task.Kind==ReditusATBCore::WorkKind::CycleStart)
    {
        ClearDefendStance(Unit);
        OnCycleStartRequested.Broadcast(Unit,Task.Cycle);
        if (bRunning && ClockEpoch==TickEpoch) FinishSynchronousCycleStart(Unit,Task.Cycle);
    }
    else if (Task.Kind==ReditusATBCore::WorkKind::CycleEnd) OnCycleEndRequested.Broadcast(Unit,Task.Cycle);
    else if (Task.Kind==ReditusATBCore::WorkKind::Action) DispatchActionWhenReady(Task.Action, Elapsed);
}
