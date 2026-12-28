#include "ReditusDialoguePatrol.h"
#include "AIController.h"
#include "Blueprint/UserWidget.h"
#include "BrainComponent.h"
#include "DialogueUserWidget.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "PaperZDAnimationComponent.h"
#include "PaperZDAnimInstance.h"
#include "UObject/UObjectIterator.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISense_Sight.h"
#include "UObject/UObjectHash.h"
#include "UObject/UnrealType.h"

namespace
{
    bool HasVisibleDialogue(UWorld* World)
    {
        // The find, info and yes/no Blueprints are standalone UMG windows. They
        // don't populate the controller's DialogueWidget or the NPC quest state.
        // Visibility can evaluate a Blueprint binding. Run it outside the UObject hash lock.
        TArray<UUserWidget*, TInlineAllocator<4>> Candidates;
        ForEachObjectOfClass(UUserWidget::StaticClass(), [&](UObject* Object)
        {
            auto* Widget = static_cast<UUserWidget*>(Object);
            if (!Widget->IsInViewport() || Widget->GetWorld() != World) return;
            if (Widget->IsA<UDialogueUserWidget>()) { Candidates.Add(Widget); return; }
            for (auto* Class = Widget->GetClass(); Class && Class != UUserWidget::StaticClass(); Class = Class->GetSuperClass())
            {
                if (Class->GetFName() == TEXT("BP_RecruitingDialogueWidget_C") ||
                    Class->GetOutermost()->GetName().StartsWith(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/UI/Dialogues/")))
                {
                    Candidates.Add(Widget);
                    return;
                }
            }
        });
        for (auto* Candidate : Candidates)
            if (IsValid(Candidate) && Candidate->IsVisible()) return true;
        return false;
    }
}

void UReditusDialoguePatrol::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    if (GetWorld()->IsGameWorld())
    {
        FWorldDelegates::OnWorldPreActorTick.AddUObject(this, &UReditusDialoguePatrol::BeforeActors);
        FWorldDelegates::OnWorldPostActorTick.AddUObject(this, &UReditusDialoguePatrol::AfterActors);
        UDialogueUserWidget::OnInitializedNative().AddUObject(this, &UReditusDialoguePatrol::WatchDialogue);
    }
}

void UReditusDialoguePatrol::Deinitialize()
{
    FWorldDelegates::OnWorldPreActorTick.RemoveAll(this);
    FWorldDelegates::OnWorldPostActorTick.RemoveAll(this);
    UDialogueUserWidget::OnInitializedNative().RemoveAll(this);
    Readers.Reset();
    Enemies.Empty();
    Super::Deinitialize();
}

void UReditusDialoguePatrol::WatchDialogue(UDialogueUserWidget* Widget)
{
    if (Widget && Widget->GetWorld()==GetWorld())
    {
        Readers.RemoveAllSwap([](const TWeakObjectPtr<UDialogueUserWidget>& W){return !W.IsValid();});
        Readers.AddUnique(Widget);
    }
}

void UReditusDialoguePatrol::AfterActors(UWorld* World, ELevelTick TickType, float Delta)
{
    if (World!=GetWorld() || World->bIsTearingDown || Delta<=0.f || World->IsPaused() ||
        !Readers.ContainsByPredicate([](const TWeakObjectPtr<UDialogueUserWidget>& W){
            return W.IsValid() && W->IsInViewport() && W->IsVisible();
        })) return;

    // Dialogue holds the story clock. Leave the world, emitters and normal
    // Paper2D loops alone. PaperZD disables native flipbook ticking on a
    // sequenced sprite, so advance only its displayed cel without evaluating
    // movement, event keys, audio or animation notifies a second time.
    TArray<ULevelSequencePlayer*, TInlineAllocator<4>> Waiting;
    for (TActorIterator<ALevelSequenceActor> It(World); It; ++It)
        if (auto* Player=It->GetSequencePlayer())
            if (Player->IsPaused()) Waiting.Add(Player);
    if (!Waiting.Num()) return;
    for (TObjectIterator<UPaperZDAnimationComponent> It; It; ++It)
    {
        if (It->GetWorld()!=World || !It->IsRegistered()) continue;
        auto* Instance=It->GetAnimInstance();
        if (!Instance || !Instance->IsDrivenBySequencer()) continue;
        auto* Sprite=Cast<UPaperFlipbookComponent>(It->GetRenderComponent());
        if (!Sprite || Sprite->IsPlaying() || !Sprite->IsVisible() || !Sprite->GetOwner() ||
            Sprite->GetOwner()->IsHidden() || Sprite->GetOwner()->ActorHasTag(TEXT("RC_Travel"))) continue;
        auto* Book=Sprite->GetFlipbook();
        if (!Book || Book->GetNumKeyFrames()<2) continue;
        // A second sequence can still be playing while the first waits.
        // Only animate a binding belonging to the paused player.
        if (!Waiting.ContainsByPredicate([&](ULevelSequencePlayer* Player) {
            return Player->GetObjectBindings(Sprite->GetOwner()).Num() ||
                   Player->GetObjectBindings(*It).Num() || Player->GetObjectBindings(Sprite).Num();
        })) continue;
        const float Length=Sprite->GetFlipbookLength();
        if (Length>KINDA_SMALL_NUMBER)
            Sprite->SetPlaybackPosition(FMath::Fmod(Sprite->GetPlaybackPosition()+Delta,Length),false);
    }
}

bool UReditusDialoguePatrol::IsHeld(UWorld* World)
{
    auto* Patrol = World ? World->GetSubsystem<UReditusDialoguePatrol>() : nullptr;
    return Patrol && Patrol->bHeld;
}

void UReditusDialoguePatrol::RegisterEnemy(APawn* Enemy)
{
    if (Enemy) Enemies.FindOrAdd(Enemy);
}

void UReditusDialoguePatrol::UnregisterEnemy(APawn* Enemy)
{
    if (!Enemy) return;
    FHold Hold;
    if (Enemies.RemoveAndCopyValue(Enemy, Hold) && bHeld && !GetWorld()->bIsTearingDown)
        Hold.Release();
}

void UReditusDialoguePatrol::BeforeActors(UWorld* World, ELevelTick TickType, float Delta)
{
    if (World != GetWorld() || World->bIsTearingDown || (!bHeld && !Enemies.Num())) return;
    const bool Open = HasVisibleDialogue(World);
    if (!Open && !bHeld) return;
    bHeld = Open;
    if (!Open)
    {
        // Resuming a path may synchronously finish a task and change the enemy list.
        TArray<FHold> Pending;
        Pending.Reserve(Enemies.Num());
        for (auto& Entry : Enemies)
        {
            Pending.Add(Entry.Value);
            Entry.Value = FHold();
        }
        for (auto& Hold : Pending) Hold.Release();
        return;
    }
    // Recheck while open for enemies spawned during dialogue and moves
    // replaced by Blueprint timers. Closing one of two windows keeps the hold.
    for (auto It = Enemies.CreateIterator(); It; ++It)
    {
        APawn* Enemy = It.Key().Get();
        if (!Enemy) { It.RemoveCurrent(); continue; }
        It.Value().Pause(Enemy);
    }
}

void UReditusDialoguePatrol::FHold::Pause(APawn* Enemy)
{
    auto* AI = Cast<AAIController>(Enemy->GetController());
    if (!AI) return;
    auto* Logic = AI->GetBrainComponent();
    if (Logic && Logic->IsRunning() && !Logic->IsPaused())
    {
        Logic->PauseLogic(TEXT("Overworld dialogue"));
        Brain = Logic;
    }
    // A paused behavior tree can still be following a path already issued.
    auto* Following = AI->GetPathFollowingComponent();
    if (Following && Following->GetStatus() == EPathFollowingStatus::Moving)
    {
        Path = Following;
        Move = Following->GetCurrentRequestId();
        Following->PauseMove(Move, EPathFollowingVelocityMode::Reset);
    }
    if (auto* Movement = Enemy->GetMovementComponent())
    {
        Movement->ConsumeInputVector();
        if (!Movement->Velocity.IsNearlyZero()) Movement->StopMovementKeepPathing();
    }
    auto* Senses = AI->FindComponentByClass<UAIPerceptionComponent>();
    const auto Channel = UAISense::GetSenseID<UAISense_Sight>();
    if (Senses && Channel.IsValid() && Senses->GetPerceptionFilter().ShouldRespondToChannel(Channel))
    {
        Sight = Senses;
        Senses->SetSenseEnabled(UAISense_Sight::StaticClass(), false);
    }
}

void UReditusDialoguePatrol::FHold::Release()
{
    if (auto* Senses = Sight.Get())
    {
        auto* AI = Senses->GetOwner();
        auto* Cloak = AI ? FindFProperty<FBoolProperty>(AI->GetClass(), TEXT("PlayerIsCloaked")) : nullptr;
        if (!Cloak || !Cloak->GetPropertyValue_InContainer(AI))
            Senses->SetSenseEnabled(UAISense_Sight::StaticClass(), true);
    }
    if (auto* Following = Path.Get())
        if (Following->GetStatus() == EPathFollowingStatus::Paused && Following->GetCurrentRequestId() == Move)
            Following->ResumeMove(Move);
    if (auto* Logic = Brain.Get())
        if (Logic->IsPaused()) Logic->ResumeLogic(TEXT("Overworld dialogue closed"));
}
