#include "ReditusMovementPrompt.h"
#include "RediitRoomView.h"
#include "ReditusPartyRosterView.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "ReditusTutorialPrivate.h"
#include "../Overworld/ReditusFieldRules.h"
#include "../Overworld/ReditusDialoguePatrol.h"
#include "../Overworld/ReditusOverworldEncounterComponent.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BrainComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameInstance.h"
#include "Engine/Level.h"
#include "Engine/DataTable.h"
#include "Engine/LevelScriptActor.h"
#include "Engine/TriggerVolume.h"
#include "ReditusStoryQuestLibrary.h"
#include "ReditusQuestSubsystem.h"
#include "Engine/Texture2D.h"
#include "MapIconComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

#define LOCTEXT_NAMESPACE "ReditusFieldLesson"

namespace ReditusField
{
    enum class EStep : uint8 { AwaitControl, Switch, Pursuit, Retreat, Approach };

    static bool Flag(const UObject* Object, FName Name, bool Fallback=false)
    {
        auto* P=IsValid(Object) ? FindFProperty<FBoolProperty>(Object->GetClass(),Name) : nullptr;
        return P ? P->GetPropertyValue_InContainer(Object) : Fallback;
    }

    static UObject* Reference(UObject* Object, FName Name)
    {
        auto* P=IsValid(Object) ? FindFProperty<FObjectPropertyBase>(Object->GetClass(),Name) : nullptr;
        return P ? P->GetObjectPropertyValue_InContainer(Object) : nullptr;
    }

    static int32 Mode(const UObject* Object, FName Name)
    {
        auto* P=IsValid(Object) ? FindFProperty<FByteProperty>(Object->GetClass(),Name) : nullptr;
        return P ? P->GetPropertyValue_InContainer(Object) : INDEX_NONE;
    }

    static bool InField(APlayerController* PC)
    {
        return IsValid(PC) && Mode(PC,TEXT("gameState"))==0 && !Flag(PC,TEXT("isInputBlocked")) &&
            !Flag(PC,TEXT("IsMainMenu")) && !PC->bCinematicMode && !UGameplayStatics::IsGamePaused(PC) &&
            IsValid(PC->GetPawn()) && !PC->GetPawn()->IsHidden() && PC->GetPawn()==Reference(PC,TEXT("exploreCharacter"));
    }

    static const TArray<FName>& Names(APlayerController* PC, FName Field)
    {
        static const TArray<FName> Empty;
        auto* P=FindFProperty<FArrayProperty>(PC->GetClass(),Field);
        if (!P || !CastField<FNameProperty>(P->Inner)) return Empty;
        return *P->ContainerPtrToValuePtr<TArray<FName>>(PC);
    }

    // The map uses region IDs for pins and site names for the destination list.
    // BP_DeepHeremusFastTravel already announces the cave and adds the site.
    static bool CheckShelterTravel(APlayerController* PC, bool bOutside, bool bInside)
    {
        static const FName Site(TEXT("Deep Heremus Cave"));
        static const FName Region(TEXT("DeepHeremus"));
        auto* Field=FindFProperty<FArrayProperty>(PC->GetClass(),TEXT("FastTravelSites"));
        if (!Field || !CastField<FNameProperty>(Field->Inner)) return true;
        auto& Sites=*Field->ContainerPtrToValuePtr<TArray<FName>>(PC);
        // Old saves inside the shelter may have missed the outdoor trigger.
        // Elsewhere, only repair saves that already discovered this specific site.
        if (bInside) Sites.AddUnique(Site);
        if (!Sites.Contains(Site)) return !bOutside;
        Sites.AddUnique(Region);
        if (bInside || bOutside)
            if (auto* Allowed=FindFProperty<FBoolProperty>(PC->GetClass(),TEXT("Can Fast Travel?")))
                Allowed->SetPropertyValue_InContainer(PC,true);
        return true;
    }

    static const TArray<FName>& Party(APlayerController* PC)
    {
        return Names(PC,TEXT("ActivePartyCharacterIDs"));
    }

    static void MarkLeader(APawn& Pawn)
    {
        const auto Marker=MarkerForPawn(Pawn.GetClass()->GetFName());
        if (Marker.IsNone()) return;
        auto* Icon=Cast<UMapIconComponent>(Reference(&Pawn,TEXT("MapIcon")));
        if (!Icon) Icon=Pawn.FindComponentByClass<UMapIconComponent>();
        if (!Icon) return;
        // Only the first front-facing frame of each idle flipbook belongs on
        // the map. The plug-in accepts a whole texture, not a sprite atlas.
        const FString Name=TEXT("T_Leader_")+Marker.ToString();
        const FString Path=TEXT("/Game/Art/Interface/Leaders/")+Name+TEXT(".")+Name;
        if (auto* Texture=LoadObject<UTexture2D>(nullptr,*Path))
        {
            Icon->SetIconRotates(false);
            Icon->SetIconDrawColor(FLinearColor::White);
            Icon->SetIconSize(42.f,EIconSizeUnit::ScreenSpace);
            Icon->SetIconTexture(Texture);
            Icon->SetIconVisible(true);
        }
    }

    static bool AirloftLeads(APlayerController* PC)
    {
        const auto Active=Party(PC);
        return Active.Num() && Active[0]==TEXT("Airloft") && Flag(PC,TEXT("CanCloak")) &&
            PC->GetPawn()==Reference(PC,TEXT("exploreCharacter"));
    }

    static int32* AirloftStat(APlayerController* PC, const FString& Name)
    {
        auto* Map=FindFProperty<FMapProperty>(PC->GetClass(),TEXT("PlayerUnitDataID"));
        auto* Value=Map ? CastField<FStructProperty>(Map->ValueProp) : nullptr;
        if (!Value || !CastField<FNameProperty>(Map->KeyProp)) return nullptr;
        FScriptMapHelper Units(Map,Map->ContainerPtrToValuePtr<void>(PC));
        const FName ID(TEXT("Airloft"));
        auto* Data=Units.FindValueFromHash(&ID);
        if (Data)
            for (TFieldIterator<FIntProperty> It(Value->Struct); It; ++It)
                if (It->GetName()==Name || It->GetName().StartsWith(Name+TEXT("_")))
                    return It->ContainerPtrToValuePtr<int32>(Data);
        return nullptr;
    }

    static FKey Binding(APlayerController* PC, FName Action, bool bPad)
    {
        if (PC->PlayerInput)
            for (const auto& Map:PC->PlayerInput->GetKeysForAction(Action))
                if (Map.Key.IsGamepadKey()==bPad) return Map.Key;
        if (Action==TEXT("SwitchCharacters")) return bPad ? EKeys::Gamepad_LeftTrigger : EKeys::Tab;
        if (Action==TEXT("Jump")) return bPad ? EKeys::Gamepad_FaceButton_Bottom : EKeys::SpaceBar;
        return bPad ? EKeys::Gamepad_RightShoulder : EKeys::C;
    }

    static FText KeyText(FKey Key)
    {
        if (Key==EKeys::Gamepad_LeftTrigger) return LOCTEXT("LT","LT");
        if (Key==EKeys::Gamepad_RightShoulder) return LOCTEXT("RB","RB");
        if (Key==EKeys::Gamepad_FaceButton_Bottom) return LOCTEXT("PadA","A");
        if (Key==EKeys::SpaceBar) return LOCTEXT("JumpSpace","Space");
        return ReditusMovementPrompt::BindingCaption(Key);
    }

    static bool Swap(APlayerController* PC, FName From, FName To)
    {
        UFunction* Event=PC->FindFunction(TEXT("SwapPartyMembers"));
        if (!Event || From.IsNone() || To.IsNone() || From==To) return false;
        auto* A=FindFProperty<FNameProperty>(Event,TEXT("playerUnit1"));
        auto* B=FindFProperty<FNameProperty>(Event,TEXT("playerUnit2"));
        if (!A || !B) return false;
        // Let ShowPartyLeader rebuild the pawn, equipment, overlaps and passive skills.
        FStructOnScope Params(Event);
        A->SetPropertyValue_InContainer(Params.GetStructMemory(),From);
        B->SetPropertyValue_InContainer(Params.GetStructMemory(),To);
        PC->ProcessEvent(Event,Params.GetStructMemory());
        const auto Updated=Party(PC);
        return Updated.Num() && Updated[0]==To && IsValid(PC->GetPawn());
    }

    // A short, walkable straight run on the player's floor. Do not require a
    // rebuilt navmesh or send the target through a wall or across a drop.
    static bool Runway(ACharacter* Player, ACharacter* Target, FVector& Start, FVector& End)
    {
        auto* World=Player->GetWorld();
        const auto Origin=Player->GetActorLocation();
        const auto* Capsule=Target->GetCapsuleComponent();
        const float Radius=Capsule->GetScaledCapsuleRadius();
        const float Half=Capsule->GetScaledCapsuleHalfHeight();
        const float Base=Origin.Z-Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        FCollisionQueryParams Query(SCENE_QUERY_STAT(ReditusCloakRun),false,Player);
        Query.AddIgnoredActor(Target);
        const auto Shape=FCollisionShape::MakeCapsule(Radius+6.f,Half+4.f);
        const FVector Toward=(Target->GetActorLocation()-Origin).GetSafeNormal2D();
        if (Toward.IsNearlyZero()) return false;
        for (float Angle:{0.f,45.f,-45.f,90.f,-90.f,135.f,-135.f,180.f})
        {
            const FVector Axis=Toward.RotateAngleAxis(Angle,FVector::UpVector);
            FVector Last=FVector(Origin.X,Origin.Y,Base+Half+10.f);
            int32 Steps=0;
            for (int32 I=1; I<=10; ++I)
            {
                const FVector Point=FVector(Origin.X,Origin.Y,Base)+Axis*(I*55.f);
                FHitResult Floor, Wall;
                if (!World->LineTraceSingleByChannel(Floor,Point+FVector(0,0,65),Point-FVector(0,0,65),ECC_Pawn,Query) ||
                    Floor.ImpactNormal.Z<.75f) break;
                const auto Next=Floor.ImpactPoint+FVector(0,0,Half+10.f);
                if (FMath::Abs(Next.Z-Last.Z)>22.f || World->SweepSingleByChannel(Wall,Last,Next,
                    FQuat::Identity,ECC_Pawn,Shape,Query)) break;
                Last=Next;
                if (I==4) End=Next;
                Steps=I;
            }
            if (Steps>=7)
            {
                Start=Last;
                return true;
            }
        }
        return false;
    }
}

struct FReditusFieldLesson
{
    using EStep=ReditusField::EStep;
    EStep Step=EStep::AwaitControl;
    TWeakObjectPtr<APlayerController> Controller;
    TWeakObjectPtr<ACharacter> Enemy;
    TWeakObjectPtr<UReditusOverworldEncounterComponent> Encounter;
    TWeakObjectPtr<AAIController> AI;
    TWeakObjectPtr<UReditusMovementPromptWidget> Prompt;
    TArray<TWeakObjectPtr<UCharacterMovementComponent>> WaitingPatrols;
    FTransform Original;
    FVector FarPoint, NearPoint;
    ReditusField::FRearRun Run;
    float Elapsed=0.f, RetryTime=0.f, OldSpeed=0.f;
    bool bHolding=false, bPausedBrain=false, bCommitted=false;
    FName Displayed;
    bool bPad=false;

    void Hold(bool bHold)
    {
        if (bHolding==bHold || !Controller.IsValid()) return;
        bHolding=bHold;
        Controller->SetIgnoreMoveInput(bHold);
        if (bHold && Controller->GetPawn() && Controller->GetPawn()->GetMovementComponent())
            Controller->GetPawn()->GetMovementComponent()->StopMovementImmediately();
    }

    void Show(FName Id, const FText& Caption, const FText& Key, bool bGamepad)
    {
        if (!Prompt.IsValid())
        {
            auto* Widget=CreateWidget<UReditusMovementPromptWidget>(Controller.Get());
            if (!Widget) return;
            Widget->AddToPlayerScreen(45);
            Prompt=Widget;
        }
        else if (Displayed==Id && bPad==bGamepad && Prompt->IsInViewport()) return;
        if (!Prompt->IsInViewport()) Prompt->AddToPlayerScreen(45);
        Displayed=Id;
        bPad=bGamepad;
        Prompt->SetFieldPrompt(Caption,Key);
    }

    void Stop()
    {
        Hold(false);
        for (auto& Movement:WaitingPatrols)
            if (Movement.IsValid() && Movement->GetWorld() && !Movement->GetWorld()->bIsTearingDown)
                Movement->SetComponentTickEnabled(true);
        WaitingPatrols.Reset();
        if (Prompt.IsValid()) Prompt->RemoveFromParent();
        if (Encounter.IsValid()) Encounter->GuideApproach(false);
        if (Enemy.IsValid())
        {
            auto* Movement=Enemy->GetCharacterMovement();
            Movement->StopMovementImmediately();
            Movement->MaxWalkSpeed=OldSpeed;
            if (!bCommitted && !ReditusField::Flag(Enemy.Get(),TEXT("isStartingBattle")) && !Enemy->GetWorld()->bIsTearingDown)
                Enemy->TeleportTo(Original.GetLocation(),Original.Rotator());
        }
        if (bPausedBrain && AI.IsValid() && AI->GetBrainComponent() && !AI->GetWorld()->bIsTearingDown)
            AI->GetBrainComponent()->ResumeLogic(TEXT("Cloak lesson ended"));
    }

    bool SelectTarget(ACharacter* Player);
    bool Advance(bool bGamepad, float Delta);
};

bool FReditusFieldLesson::SelectTarget(ACharacter* Player)
{
    using namespace ReditusField;
    TArray<ACharacter*> Candidates;
    const FVector Here=Player->GetActorLocation();
    for (TActorIterator<ACharacter> It(Player->GetWorld()); It; ++It)
    {
        ACharacter* NPC=*It;
        const FVector Offset=NPC->GetActorLocation()-Here;
        if (NPC==Player || NPC->IsHidden() || !NPC->GetActorEnableCollision() ||
            FMath::Abs(Offset.Z)>160.f || Offset.SizeSquared2D()>FMath::Square(3000.f)) continue;
        auto* Component=NPC->FindComponentByClass<UReditusOverworldEncounterComponent>();
        auto* BrainOwner=Cast<AAIController>(NPC->GetController());
        if (!Component || !Component->Enabled || !Component->AutoStartRearEncounter || !BrainOwner ||
            !IsValid(Reference(NPC,TEXT("battle"))) || !NPC->FindFunction(TEXT("Ambushed")) ||
            Flag(NPC,TEXT("isStartingBattle")) || NPC->ActorHasTag(TEXT("RuinsLookout")) ||
            (BrainOwner->GetBrainComponent() && BrainOwner->GetBrainComponent()->IsPaused())) continue;
        Candidates.Add(NPC);
    }
    Candidates.Sort([Here](const ACharacter& A, const ACharacter& B)
    {
        return FVector::DistSquared2D(Here,A.GetActorLocation())<FVector::DistSquared2D(Here,B.GetActorLocation());
    });

    for (auto* Target:Candidates)
    {
        if (!Runway(Player,Target,FarPoint,NearPoint)) continue;
        Original=Target->GetActorTransform();
        const FRotator Look=(Here-FarPoint).GetSafeNormal2D().Rotation();
        if (!Target->TeleportTo(FarPoint,Look)) continue;
        auto* Owner=Cast<AAIController>(Target->GetController());
        auto* Component=Target->FindComponentByClass<UReditusOverworldEncounterComponent>();
        if (!IsValid(Owner) || !IsValid(Component))
        {
            if (IsValid(Target)) Target->TeleportTo(Original.GetLocation(),Original.Rotator());
            continue;
        }
        Enemy=Target;
        Encounter=Component;
        Encounter->GuideApproach(true);
        AI=Owner;
        AI->StopMovement();
        AI->ClearFocus(EAIFocusPriority::Gameplay);
        if (auto* Brain=AI->GetBrainComponent())
        {
            bPausedBrain=Brain->IsRunning();
            if (bPausedBrain) Brain->PauseLogic(TEXT("Airloft pursuit"));
        }
        auto* Movement=Target->GetCharacterMovement();
        OldSpeed=Movement->MaxWalkSpeed;
        Movement->MaxWalkSpeed=180.f;
        Movement->StopMovementImmediately();
        // An unrelated pursuer can otherwise start a battle while the switch
        // card holds the player in place. Keep local patrols at their posts
        // even when a cloak event restarts their behavior trees.
        for (TActorIterator<ACharacter> It(Player->GetWorld()); It; ++It)
        {
            ACharacter* Other=*It;
            if (Other==Target || Other==Player || Other->IsHidden() ||
                FVector::DistSquared(Other->GetActorLocation(),Here)>FMath::Square(3000.f) ||
                !Other->FindComponentByClass<UReditusOverworldEncounterComponent>()) continue;
            auto* Patrol=Other->GetCharacterMovement();
            if (!Patrol || !Patrol->IsComponentTickEnabled()) continue;
            Patrol->StopMovementImmediately();
            Patrol->SetComponentTickEnabled(false);
            WaitingPatrols.Add(Patrol);
        }
        auto* Board=AI->GetBlackboardComponent();
        if (Board && Board->GetBlackboardAsset())
        {
            Board->SetValueAsBool(TEXT("CanSeePlayer"),true);
            Board->SetValueAsVector(TEXT("TargetLocation"),Here);
            Board->SetValueAsEnum(TEXT("ChaseStatus"),2);
        }
        return true;
    }
    return false;
}

bool FReditusFieldLesson::Advance(bool bGamepad, float Delta)
{
    using namespace ReditusField;
    auto* PC=Controller.Get();
    if (!PC || (Step!=EStep::AwaitControl && !PC->GetPawn())) return false;
    if (UReditusDialoguePatrol::IsHeld(PC->GetWorld()) || !InField(PC) || (!bHolding && PC->IsMoveInputIgnored()))
    {
        if (Prompt.IsValid()) Prompt->SetVisibility(ESlateVisibility::Collapsed);
        Displayed=NAME_None;
        return true;
    }

    auto* Player=Cast<ACharacter>(PC->GetPawn());
    if (!Player || Mode(PC,TEXT("exploreCharacterMode"))!=1 || !Flag(PC,TEXT("CanSwap"),true)) return false;
    // Possessing Airloft clears the controller's input ignore count.
    // Reapply only the lost hold until the enemy has turned its back.
    if (bHolding && !PC->IsMoveInputIgnored()) PC->SetIgnoreMoveInput(true);
    Elapsed+=Delta;
    if (Step==EStep::AwaitControl)
    {
        // The encounter can close before the sequence and possession handoff.
        const auto* Health=AirloftStat(PC,TEXT("currentHP"));
        if (Elapsed<.55f || !Player->GetCharacterMovement()->IsMovingOnGround() ||
            !Party(PC).Contains(TEXT("Airloft")) || !Health || *Health<=0 || Flag(PC,TEXT("IsCloaked")))
            return Elapsed<15.f;
        if (!SelectTarget(Player)) return false;
        Hold(true);
        Step=EStep::Switch;
        Elapsed=0.f;
    }
    if (Step==EStep::Switch)
    {
        if (!Enemy.IsValid() || !AI.IsValid() || !Encounter.IsValid()) return false;
        if (!AirloftLeads(PC))
        {
            if (Party(PC).Num()<2 || !Party(PC).Contains(TEXT("Airloft"))) return false;
            Show(TEXT("Switch"),LOCTEXT("Switch","Explore Skills depend on your leader.\nSwitch to Airloft to use Cloak."),
                KeyText(Binding(PC,TEXT("SwitchCharacters"),bGamepad)),bGamepad);
            return true;
        }
        if (!Player->GetCharacterMovement()->IsMovingOnGround()) return Elapsed<15.f;
        auto* MP=AirloftStat(PC,TEXT("curentMP"));
        if (!MP) return false;
        // A depleted party must still be able to pay for one mandatory cast.
        if (*MP<5) *MP=5;
        Step=EStep::Pursuit;
        Elapsed=0.f;
    }
    if (!Enemy.IsValid() || !Encounter.IsValid() || !AI.IsValid() || AI->GetPawn()!=Enemy.Get() ||
        !AirloftLeads(PC) || Flag(Enemy.Get(),TEXT("isStartingBattle"))) return false;

    auto* Target=Enemy.Get();
    auto* Movement=Target->GetCharacterMovement();
    const auto Location=Target->GetActorLocation();
    const bool bHidden=Flag(PC,TEXT("IsCloaked"));
    if (Step==EStep::Pursuit && (bHidden || Encounter->LostSightDuringLesson()))
    {
        if (!Encounter->LostSightDuringLesson())
            UReditusOverworldLibrary::SetCloakedPlayerAwareness(AI.Get(),true);
        // Cloaking restarts the behavior tree, so take back just this NPC.
        if (auto* Brain=AI->GetBrainComponent())
            if (!Brain->IsPaused() && Brain->IsRunning())
            {
                bPausedBrain=true;
                Brain->PauseLogic(TEXT("Airloft retreat"));
            }
        AI->StopMovement();
        Movement->StopMovementImmediately();
        Movement->MaxWalkSpeed=245.f;
        Step=EStep::Retreat;
        Elapsed=0.f;
    }

    if (Step==EStep::Pursuit || Step==EStep::Retreat)
    {
        const bool bChase=Step==EStep::Pursuit;
        const FVector Axis=(FarPoint-NearPoint).GetSafeNormal2D();
        const FVector Direction=bChase ? -Axis : Axis;
        const float Distance=FVector::DotProduct((bChase ? NearPoint : FarPoint)-Location,Direction);
        AI->SetControlRotation(Direction.Rotation());
        Target->SetActorRotation(Direction.Rotation());
        if (Distance>12.f && Elapsed<3.5f) Target->AddMovementInput(Direction,1.f,true);
        else Movement->StopMovementImmediately();
        if (bChase)
        {
            Show(TEXT("Chase"),LOCTEXT("Chase","You’re being chased! Hold Cloak to hide.\nStay still while hidden. Costs 5 MP."),
                KeyText(Binding(PC,TEXT("Cloak"),bGamepad)),bGamepad);
            return true;
        }
        Show(TEXT("Retreat"),LOCTEXT("Retreat","It lost sight of you! Release Cloak to move.\nYou can also use it from Explore Skills."),
            KeyText(Binding(PC,TEXT("Cloak"),bGamepad)),bGamepad);
        if (Elapsed<.85f || (Distance>12.f && Elapsed<3.5f) || bHidden) return true;
        if (FVector::Dist2D(Player->GetActorLocation(),Location)<Encounter->ContactRange()+60.f) return false;
        Run.Begin(Player->GetActorLocation(),Location);
        Encounter->GuideApproach(true,Run.Forward);
        Movement->MaxWalkSpeed=0.f;
        Step=EStep::Approach;
        Hold(false);
    }

    AI->SetControlRotation(Run.Forward.Rotation());
    Target->SetActorRotation(Run.Forward.Rotation());
    Movement->StopMovementImmediately();
    const FVector At=Player->GetActorLocation();
    if (Run.NeedsRetry(At,Location))
    {
        Player->GetCharacterMovement()->StopMovementImmediately();
        if (!Player->TeleportTo(Run.Start,Player->GetActorRotation())) return false;
        Run.Begin(Player->GetActorLocation(),Location);
        RetryTime=1.6f;
    }
    else
    {
        // The ordinary enemy has a generous auto-start cone. For this lesson
        // wait until the two capsules actually meet, with a small input margin.
        const float Contact=Player->GetCapsuleComponent()->GetScaledCapsuleRadius()+
            Target->GetCapsuleComponent()->GetScaledCapsuleRadius()+14.f;
        if (FVector::DistSquared2D(At,Location)<=FMath::Square(Contact) &&
            Encounter->IsRearAmbush(Player) && Encounter->TryStartRearAmbush())
        {
            bCommitted=true;
            return false;
        }
    }
    RetryTime-=Delta;
    const auto Move=bGamepad ? LOCTEXT("Stick","Left stick") : LOCTEXT("Move","WASD");
    if (RetryTime>0.f)
        Show(TEXT("Retry"),LOCTEXT("Retry","Try again. Walk straight into its back.\nYou don’t need to cloak again."),Move,bGamepad);
    else
        Show(TEXT("Approach"),LOCTEXT("Approach","Ambush! Walk up behind the waiting enemy.\nTouch its back to start with the advantage."),Move,bGamepad);
    return true;
}

namespace ReditusField
{
    // The jailor's dialogue already records a paid reward in pre-journal saves.
    static bool HasUnclaimedGuardReward(APlayerController* PC)
    {
        auto* Map=FindFProperty<FMapProperty>(PC->GetClass(),TEXT("StoryBasedBools"));
        if (!Map) return false;
        auto* Key=CastField<FByteProperty>(Map->KeyProp);
        auto* Value=CastField<FBoolProperty>(Map->ValueProp);
        if (!Key || !Key->Enum || !Value) return false;
        const int64 Number=Key->Enum->GetValueByNameString(TEXT("NewEnumerator22"));
        if (Number<0 || Number>255) return false;
        const uint8 Id=uint8(Number);
        FScriptMapHelper View(Map,Map->ContainerPtrToValuePtr<void>(PC));
        const auto* Entry=View.FindValueFromHash(&Id);
        return !Entry || !Value->GetPropertyValue(Entry);
    }

    static void StartFollowUp(APlayerController* PC, FName Previous, FName Next)
    {
        auto* System=UReditusQuestSubsystem::GetQuestSystem(PC);
        if (!System) return;
        FDataTableRowHandle Quest;
        Quest.DataTable=LoadObject<UDataTable>(nullptr,TEXT("/Game/Reditus/Story/DT_QuestCatalog.DT_QuestCatalog"));
        Quest.RowName=Previous;
        FReditusQuestSnapshot Snapshot;
        if (!System->ReadQuest(Quest,Snapshot) || Snapshot.State!=EReditusQuestState::Completed) return;
        Quest.RowName=Next;
        if (System->ReadQuest(Quest,Snapshot) && Snapshot.State==EReditusQuestState::Available)
            UReditusStoryQuestLibrary::AddStoryQuest(PC,Quest);
    }

    static void CheckGuardReport(APlayerController* PC)
    {
        if (HasUnclaimedGuardReward(PC))
            StartFollowUp(PC,TEXT("Story_SideQuests_WedgeQuests_ReturnWedge"),TEXT("Story_SideQuests_WedgeQuests_ReportBack"));
    }
}

struct FReditusCaveProgress
{
    TWeakObjectPtr<APlayerController> Owner;
    TWeakObjectPtr<UReditusMovementPromptWidget> Hint;
    TWeakObjectPtr<UUserWidget> RescuePartyScreen;
    // The short shelf behind the lava jump sits below the takeoff ramp.
    // Hide only the ramp between this player's sprite and camera.
    TWeakObjectPtr<AActor> HiddenRamp;

    void UpdateRampView(APlayerController* PC)
    {
        AActor* Blocker=nullptr;
        auto* Pawn=PC->GetPawn();
        if (IsValid(Pawn) && Pawn==ReditusField::Reference(PC,TEXT("exploreCharacter")) && !PC->bCinematicMode)
        {
            const FVector P=Pawn->GetActorLocation();
            if (P.X>18500.f && P.X<19600.f && P.Y<-22750.f && P.Y>-23300.f && P.Z<-7760.f && P.Z>-8070.f)
            {
                FVector Eye;
                FRotator Look;
                PC->GetPlayerViewPoint(Eye,Look);
                FHitResult Hit;
                const FCollisionQueryParams Query(NAME_None,false,Pawn);
                if (PC->GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0,0,18),Eye,ECC_Pawn,Query) &&
                    Hit.GetActor() && Hit.GetActor()->GetFName()==TEXT("TileMap_Terrain"))
                    Blocker=Hit.GetActor();
            }
        }
        if (Blocker==HiddenRamp.Get()) return;
        if (HiddenRamp.IsValid()) PC->HiddenActors.Remove(HiddenRamp.Get());
        HiddenRamp.Reset();
        if (Blocker && !PC->HiddenActors.Contains(Blocker))
        {
            HiddenRamp=Blocker;
            PC->HiddenActors.Add(Blocker);
        }
    }

    bool bCheckedReport=false;
    bool bObservedParty=false, bHadMacy=false, bTeachJump=false;
    float Seconds=0.f;
    FName Page;

    void Hide()
    {
        if (Hint.IsValid()) Hint->RemoveFromParent();
        Hint.Reset();
        Page=NAME_None;
    }

    void Tick(APlayerController* PC, bool bGamepad, float Delta, bool bSkipTutorials)
    {
        using namespace ReditusField;
        UpdateRampView(PC);
        // Both the pause menu and the pedestal check this same permission.
        // Discovery is a separate overlap, so locking it cannot prevent discovery.
        auto* CanTravel=FindFProperty<FBoolProperty>(PC->GetClass(),TEXT("Can Fast Travel?"));
        if (CanTravel)
        {
            const bool bOpen=BarracksDiscovered(Names(PC,TEXT("FastTravelSites")));
            if (bOpen && !bCheckedReport && InField(PC))
            {
                bCheckedReport=true;
                CheckGuardReport(PC);
            }
            if (CanTravel->GetPropertyValue_InContainer(PC)!=bOpen) CanTravel->SetPropertyValue_InContainer(PC,bOpen);
        }
        // SaveMacy already unlocks her, gives her equipment and opens Party.
        // Observe the actual recruitment, never grant her twice on a load.
        const auto& Active=Party(PC);
        const bool bInParty=Active.Contains(TEXT("Macy"));
        const bool bRecruited=bInParty || Names(PC,TEXT("ReservePartyMemberIDs")).Contains(TEXT("Macy")) ||
            Names(PC,TEXT("UnlockedPartyCharacterIDs")).Contains(TEXT("Macy"));
        if (!bSkipTutorials && bObservedParty && !bHadMacy && bRecruited)
        {
            bTeachJump=true;
            Seconds=0.f;
            // The rescue opens Party directly while the controller still reports Explore.
            // Give the player the full lesson after they finish arranging the party.
            TArray<UUserWidget*> Screens;
            UWidgetBlueprintLibrary::GetAllWidgetsOfClass(PC,Screens,UUserWidget::StaticClass(),true);
            for (auto* Screen : Screens)
            {
                if (IsValid(Screen) && Screen->GetClass()->GetFName()==TEXT("BP_PartyUI_C") &&
                    Screen->GetOwningPlayer()==PC)
                {
                    RescuePartyScreen=Screen;
                    break;
                }
            }
        }
        if (Active.Num() && InField(PC)) bObservedParty=true;
        bHadMacy=bRecruited;
        if (bSkipTutorials && bTeachJump)
        {
            bTeachJump=false;
            Hide();
        }
        if (!bTeachJump) return;
        if (!InField(PC) || Flag(PC,TEXT("IsSequence")) || PC->IsMoveInputIgnored() || !bRecruited ||
            (RescuePartyScreen.IsValid() && RescuePartyScreen->IsInViewport() && RescuePartyScreen->IsVisible()))
        {
            Hide();
            return;
        }
        Seconds+=Delta;
        auto* Character=Cast<ACharacter>(PC->GetPawn());
        const bool bLeads=Character && Active.Num() && Active[0]==TEXT("Macy") &&
            MarkerForPawn(Character->GetClass()->GetFName())==TEXT("Macy");
        if (bLeads && Character->JumpCurrentCount>=2) Seconds=FMath::Max(Seconds,10.f);
        if (Seconds>18.f) { Hide(); bTeachJump=false; return; }
        if (Seconds<.6f) return;
        const bool bExplain=bLeads || Seconds>=7.f;
        const FName Next=bExplain ? TEXT("Jump") : bInParty ? TEXT("SwitchCharacters") : TEXT("OpenMenu");
        const auto Key=Binding(PC,Next,bGamepad);
        if (Hint.IsValid() && Page==Key.GetFName() && Hint->IsInViewport()) return;
        if (!Hint.IsValid()) Hint=CreateWidget<UReditusMovementPromptWidget>(PC);
        if (!Hint.IsValid()) return;
        if (!Hint->IsInViewport()) Hint->AddToPlayerScreen(45);
        Page=Key.GetFName();
        const FText Caption=bExplain ?
            LOCTEXT("DoubleJump","With Macy leading, jump again in midair.\nRevisit high ledges you passed earlier.") :
            bInParty ? LOCTEXT("MacyLead","Macy joined! Switch to her in the field\nto try her double jump.") :
            LOCTEXT("MacyReserve","Macy joined! Put her in the lead from Party\nto use her double jump.");
        Hint->SetFieldPrompt(Caption,KeyText(Key));
    }
};

void UReditusMovementPromptSubsystem::QueueCloakLesson(APlayerController& Player)
{
    if (AreTutorialsSuppressed() || FieldLesson || Player.GetLocalPlayer()!=GetLocalPlayer() ||
        UGameplayStatics::GetCurrentLevelName(&Player,true)!=TEXT("Heremus")) return;
    FieldLesson=MakeShared<FReditusFieldLesson>();
    FieldLesson->Controller=&Player;
}

void UReditusMovementPromptSubsystem::EndFieldLesson()
{
    if (FieldLesson)
    {
        const auto Old=MoveTemp(FieldLesson);
        Old->Stop();
    }
}

void UReditusMovementPromptSubsystem::SwitchLeader()
{
    bPendingLeaderSwitch=true;
}

void UReditusMovementPromptSubsystem::CheckRobotJoin(APlayerController* PC)
{
    using namespace ReditusField;
    if (PromotionPrompt.IsValid() || !InField(PC) || Mode(PC,TEXT("exploreCharacterMode"))!=1) return;
    if (Names(PC,TEXT("UnlockedPartyCharacterIDs")).Num()-Party(PC).Num() <=
        UReditusPartyRosterView::GetReserveCapacity(PC)) return;
    PendingRecruit=UReditusPartyRosterView::PendingRobot(PC,PromotionChoices);
    if (PendingRecruit.IsNone()) return;

    // The camp core tutorial can open its inventory while gameState is Explore.
    TArray<UUserWidget*> Screens;
    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(PC,Screens,UUserWidget::StaticClass(),true);
    for (auto* Screen : Screens)
    {
        if (!IsValid(Screen) || !Screen->IsVisible()) continue;
        const FName Type=Screen->GetClass()->GetFName();
        if (Type==TEXT("BP_ItemDetails_C") || Type==TEXT("BP_InfoDialogue_C") ||
            Type==TEXT("BP_PauseMenu_C") || Type==TEXT("DemoDialogueWidget_C")) return;
    }
    auto* Widget=CreateWidget<UReditusMovementPromptWidget>(PC);
    if (!Widget || !Widget->AddToPlayerScreen(110)) return;
    PromotionPrompt=Widget;
    PromotionIndex=0;
    Widget->PreviousTargetRequested.BindUObject(this,&UReditusMovementPromptSubsystem::CyclePromotion,-1);
    Widget->NextTargetRequested.BindUObject(this,&UReditusMovementPromptSubsystem::CyclePromotion,1);
    Widget->ContinueRequested.BindUObject(this,&UReditusMovementPromptSubsystem::ConfirmPromotion);
    bPausedForPromotion=UGameplayStatics::SetGamePaused(PC,true);
    CyclePromotion(0);
}

void UReditusMovementPromptSubsystem::CyclePromotion(int32 Step)
{
    if (!PromotionPrompt.IsValid() || !PromotionChoices.Num()) return;
    PromotionIndex=(PromotionIndex+Step+PromotionChoices.Num())%PromotionChoices.Num();
    const FText Caption=FText::Format(LOCTEXT("PromoteReserve",
        "{0} joined! Reserve is full.\nMove to active party    {1}   ({2}/{3})"),
        UReditusPartyRosterView::GetDisplayName(PendingRecruit),
        UReditusPartyRosterView::GetDisplayName(PromotionChoices[PromotionIndex]),
        FText::AsNumber(PromotionIndex+1),FText::AsNumber(PromotionChoices.Num()));
    PromotionPrompt->SetGuidedPrompt(Caption,nullptr,
        bLastInputWasGamepad ? LOCTEXT("PromotePad","A") : LOCTEXT("PromoteEnter","Enter"),true);
}

void UReditusMovementPromptSubsystem::ConfirmPromotion()
{
    if (!PromotionPrompt.IsValid() || !PromotionChoices.IsValidIndex(PromotionIndex)) return;
    auto* PC=PromotionPrompt->GetOwningPlayer();
    const FName Selected=PromotionChoices[PromotionIndex];
    const FName Recruit=PendingRecruit;
    ClosePromotion();
    // The Party event rebuilds the field pawn. Invoke it after releasing our pause.
    if (IsValid(PC) && UReditusPartyRosterView::PromoteForRobot(PC,Recruit,Selected)) LeaderCycle.Reset();
}

void UReditusMovementPromptSubsystem::ClosePromotion()
{
    if (auto* Widget=PromotionPrompt.Get()) Widget->RemoveFromParent();
    PromotionPrompt.Reset();
    PromotionChoices.Reset();
    PendingRecruit=NAME_None;
    if (bPausedForPromotion && GetWorld()) UGameplayStatics::SetGamePaused(GetWorld(),false);
    bPausedForPromotion=false;
}

bool UReditusMovementPromptSubsystem::HandleFieldKey(const FKeyEvent& Event)
{
    using namespace ReditusField;
    if (PromotionPrompt.IsValid())
    {
        const auto K=Event.GetKey();
        if (K==EKeys::Escape || Event.IsAltDown() || Event.IsControlDown()) return false;
        if (Event.IsRepeat()) return true;
        if (K==EKeys::Left || K==EKeys::A || K==EKeys::Gamepad_DPad_Left) CyclePromotion(-1);
        else if (K==EKeys::Right || K==EKeys::D || K==EKeys::Gamepad_DPad_Right) CyclePromotion(1);
        else if (K==EKeys::Enter || K==EKeys::E || K==EKeys::Gamepad_FaceButton_Bottom) ConfirmPromotion();
        return true;
    }
    auto* PC=GetLocalPlayer()->GetPlayerController(GetWorld());
    if (!PC || !BoundFieldInput.IsValid() || PC->InputComponent!=BoundFieldInput.Get()) return false;
    const auto Key=Event.GetKey();
    // Keep Tab out of Slate focus navigation in the field. Let menus and
    // modified shortcuts retain normal navigation and key handling.
    if (Key==EKeys::Tab && !Event.IsShiftDown() && !Event.IsControlDown() && !Event.IsAltDown() &&
        InField(PC) && Binding(PC,TEXT("SwitchCharacters"),false)==Key)
    {
        if (!Event.IsRepeat()) SwitchLeader();
        return true;
    }
    if (FieldLesson && Key==Binding(PC,TEXT("Cloak"),Key.IsGamepadKey()) && InField(PC))
        return FieldLesson->Step!=EStep::Pursuit;
    return false;
}

namespace
{
    void FinishCampDeparture(ULevel* Camp)
    {
        // Remove only the camp script's west-gate callback. Keep the door and other triggers live.
        auto* Gate=FindObject<ATriggerVolume>(Camp,TEXT("TriggerVolume32_3"));
        if (Gate && Camp->GetLevelScriptActor())
            Gate->OnActorBeginOverlap.RemoveAll(Camp->GetLevelScriptActor());
    }
}

void UReditusMovementPromptSubsystem::OnDepartureStandInRemoved(AActor* StandIn)
{
    // Both answer sequences destroy this stand-in when they return control.
    if (StandIn && StandIn->GetWorld()==GetWorld() && StandIn->GetLevel())
        FinishCampDeparture(StandIn->GetLevel());
}

void UReditusMovementPromptSubsystem::WatchCampDeparture(UWorld* World)
{
    auto* Camp=World->PersistentLevel;
    if (!Camp) return;
    // After a save/load, the stand-ins exist again even if the rose was already requested.
    FDataTableRowHandle Rose;
    Rose.DataTable=LoadObject<UDataTable>(nullptr,TEXT("/Game/Reditus/Story/DT_QuestCatalog.DT_QuestCatalog"));
    Rose.RowName=TEXT("Story_CampSideQuests_HeremusRose");
    uint8 Status=0;
    UReditusStoryQuestLibrary::GetStoryQuestStatus(World,Rose,Status);
    if (Status>=2 || ReditusField::Flag(World->GetGameInstance(),TEXT("MacySaved")))
    {
        FinishCampDeparture(Camp);
        return;
    }
    if (auto* StandIn=FindObject<AActor>(Camp,TEXT("AugustusLeftIdle2_25")))
        StandIn->OnDestroyed.AddUniqueDynamic(this,&UReditusMovementPromptSubsystem::OnDepartureStandInRemoved);
}

void UReditusMovementPromptSubsystem::TickField(UWorld* World, ELevelTick TickType, float DeltaSeconds)
{
    using namespace ReditusField;
    if (!World || !World->IsGameWorld() || World!=GetWorld() || TickType==LEVELTICK_ViewportsOnly) return;
    auto* PC=GetLocalPlayer()->GetPlayerController(World);
    if (bPausedForPromotion && (!PromotionPrompt.IsValid() || PromotionPrompt->GetOwningPlayer()!=PC))
        ClosePromotion();
    if (CaveProgress && (!IsValid(PC) || CaveProgress->Owner.Get()!=PC))
    {
        CaveProgress->Hide();
        CaveProgress.Reset();
    }
    if (FieldLesson && (!IsValid(PC) || FieldLesson->Controller.Get()!=PC)) EndFieldLesson();
    auto* Input=IsValid(PC) ? PC->InputComponent : nullptr;
    if (!Input) { bPendingLeaderSwitch=false; return; }
    if (Input!=BoundFieldInput.Get())
    {
        BoundFieldInput=Input;
        MarkedLeader.Reset();
        const FString LevelName=UGameplayStatics::GetCurrentLevelName(World,true);
        const bool bCampV2=LevelName==TEXT("RediitCampV2") || LevelName==TEXT("NewRediitCampV2");
        bCheckCampDeparture=LevelName==TEXT("RediitCamp") || bCampV2;
        CampRoomView.Reset();
        if (bCampV2 || LevelName==TEXT("RediitCampOverlook"))
            CampRoomView=MakeShared<FRediitRoomView>(PC);
        TravelCheck=LevelName==TEXT("DeepHeremus") ? ETravelCheck::Approach :
            LevelName==TEXT("SilkHollowCamp") ? ETravelCheck::Inside : ETravelCheck::Restore;
        if (LevelName==TEXT("BanditCave") && !CaveProgress)
        {
            CaveProgress=MakeShared<FReditusCaveProgress>();
            CaveProgress->Owner=PC;
        }
        LeaderCycle.Reset();
        bPendingLeaderSwitch=false;
        // The controller's raw One event unlocks Augustus and removes Odin in
        // debug games. It must not fire alongside the normal Attack action.
        if (PC->FindFunction(TEXT("SwapPartyMembers")) && FindFProperty<FBoolProperty>(PC->GetClass(),TEXT("is Debug")))
        {
            for (auto& Raw : Input->KeyBindings)
            {
                if (Raw.KeyEvent==IE_Pressed && Raw.Chord==FInputChord(EKeys::One))
                {
                    Raw.Chord.bCtrl=true;
                    Raw.Chord.bAlt=true;
                }
            }
        }
        // Replace only the broken Pressed branch. Keep project key mappings,
        // controller input priority and every other Blueprint action intact.
        if (PC->FindFunction(TEXT("SwapPartyMembers")))
            for (int32 I=0; I<Input->GetNumActionBindings(); ++I)
            {
                auto& Action=Input->GetActionBinding(I);
                if (Action.GetActionName()==TEXT("SwitchCharacters") && Action.KeyEvent==IE_Pressed)
                    Action.ActionDelegate.BindDelegate(this,&UReditusMovementPromptSubsystem::SwitchLeader);
            }
    }
    if (TravelCheck!=ETravelCheck::Done && InField(PC) &&
        CheckShelterTravel(PC,TravelCheck==ETravelCheck::Approach,TravelCheck==ETravelCheck::Inside))
        TravelCheck=ETravelCheck::Done;
    if (CampRoomView.IsValid())
    {
        if (CampRoomView->Controller.Get()!=PC) CampRoomView.Reset();
        else CampRoomView->Tick(PC->GetPawn(), PC->bCinematicMode || Flag(PC,TEXT("IsSequence")) ||
            Mode(PC,TEXT("gameState"))!=0, DeltaSeconds);
    }
    if (bCheckCampDeparture && InField(PC))
    {
        bCheckCampDeparture=false;
        // Saves made with an uncompiled recipe graph missed the start event.
        // CraftTutorial2 still owns delivery and unlocks the forge on completion.
        StartFollowUp(PC,TEXT("Story_CampSideQuests_HerdsmanWorksAtNightQuest"),TEXT("Story_SideQuests_RediitCamp_Q_FindRecipe"));
        if (BarracksDiscovered(Names(PC,TEXT("FastTravelSites")))) CheckGuardReport(PC);
        WatchCampDeparture(World);
    }
    CheckRobotJoin(PC);
    if (PromotionPrompt.IsValid()) { bPendingLeaderSwitch=false; return; }
    if (bPendingLeaderSwitch)
    {
        bPendingLeaderSwitch=false;
        const bool bTeach=FieldLesson && FieldLesson->Step==EStep::Switch;
        if ((!FieldLesson || bTeach) && InField(PC) && (bTeach || !PC->IsMoveInputIgnored()) &&
            Flag(PC,TEXT("CanSwap"),true) && !Flag(PC,TEXT("IsCloaked")) && Mode(PC,TEXT("exploreCharacterMode"))==1)
        {
            const auto Active=Party(PC);
            const auto Next=NextLeader(Active,LeaderCycle,bTeach);
            if (!Next.IsNone() && !Swap(PC,Active[0],Next)) EndFieldLesson();
        }
    }
    if (FieldLesson && !FieldLesson->Advance(bLastInputWasGamepad,DeltaSeconds)) EndFieldLesson();
    auto* Pawn=PC->GetPawn();
    if (IsValid(Pawn) && MarkedLeader.Get()!=Pawn && Pawn==Reference(PC,TEXT("exploreCharacter")))
    {
        MarkLeader(*Pawn);
        MarkedLeader=Pawn;
    }
    if (CaveProgress && DeferredTravelOverlaps.Num() && InField(PC))
    {
        // Wait through loading and the pause menu. SetGenerateOverlapEvents checks
        // existing overlaps too, so loading at the Barracks still discovers it.
        for (auto& Pending : DeferredTravelOverlaps)
            if (auto* Component=Pending.Get()) Component->SetGenerateOverlapEvents(true);
        DeferredTravelOverlaps.Reset();
    }
    if (CaveProgress) CaveProgress->Tick(PC,bLastInputWasGamepad,DeltaSeconds,AreTutorialsSuppressed());
}

#undef LOCTEXT_NAMESPACE

