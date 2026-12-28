#include "ReditusQuestSubsystem.h"
#include "DialogueUserWidget.h"
#include "ReditusQuestNPCReflection.h"
#include "ReditusQuestSequenceGate.h"
#include "ReditusSequenceSkip.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"
#include "UObject/UnrealType.h"

namespace
{
    bool IsSequenceInProgress(const ALevelSequenceActor& Actor)
    {
        const auto* Player = Actor.GetSequencePlayer();
        if (!IsValid(Player)) return false;
        if (Player->IsPlaying()) return true;
        if (!Player->IsPaused()) return false;
        if (!Actor.PlaybackSettings.bPauseAtEnd) return true;
        const double Position = Player->GetCurrentTime().Time.AsDecimal();
        const double End = Player->IsReversed() ? Player->GetStartTime().Time.AsDecimal()
                                                : Player->GetEndTime().Time.AsDecimal();
        return (Player->IsReversed() ? Position - End : End - Position) > 0.001;
    }
}

bool UReditusQuestSubsystem::AreQuestTimersPaused() const
{
    UWorld* World = GetTickableGameObjectWorld();
    if (!World || World->IsPaused() || PauseQuestTimers) return true;
    if ((SequencePlayer && ActiveSequence.PauseQuestTimers)
        || (QueueWorld.Get() == World && SequenceQueue.Num() > 0 && SequenceQueue[0].PauseQuestTimers))
        return true;

    // Level Blueprints, dialogue events and dynamically created actors all use
    // a Level Sequence player. Include players started outside the quest runner.
    for (TActorIterator<ALevelSequenceActor> It(World); It; ++It)
    {
        if (It->GetSequencePlayer() != SequencePlayer && IsSequenceInProgress(**It)) return true;
    }
    return false;
}

bool UReditusQuestSubsystem::CanSaveQuestState() const
{
    return !bImporting && !bFlushing && !bApplyingNPCAction && PendingNPCBattles.Num() == 0 && !HasNPCStoryWork()
        && Deliveries.Num() == 0 && !SequencePlayer && SequenceQueue.Num() == 0;
}

bool UReditusQuestSubsystem::PlayQuestLevelSequence(FReditusQuestSequence Sequence)
{
    if (bImporting || !GetTickableGameObjectWorld() || (Sequence.Sequence.IsNull() && Sequence.PlacedActorTag.IsNone())) return false;
    if (QueueWorld.Get() != GetTickableGameObjectWorld()) SequenceQueue.Empty();
    QueueWorld = GetTickableGameObjectWorld();
    SequenceQueue.Add(Sequence);
    return true;
}

void UReditusQuestSubsystem::PumpSequences()
{
    UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
    if (SequencePlayer)
    {
        if (!IsValid(SequencePlayer) || !IsValid(SequenceActor) || SequenceWorld.Get() != World)
            EndSequence(false);
        else if (SequenceDialogueWidget && !SequenceDialogueWidget->IsInViewport())
            HandleDialogueRemoved();
        return;
    }
    if (!World || !World->IsGameWorld() || SequenceQueue.Num() == 0) return;
    if (QueueWorld.Get() != World) { SequenceQueue.Empty(); return; }
    if (SequenceQueue[0].WaitForExploration && (PendingNPCBattles.Num() > 0 || bApplyingNPCAction || HasNPCDialogueOpen()
        || !ReditusQuestSequenceGate::IsExploring(UGameplayStatics::GetPlayerController(World, 0)))) return;
    for (TActorIterator<ALevelSequenceActor> It(World); It; ++It)
        if (IsSequenceInProgress(**It)) return;
    ActiveSequence = SequenceQueue[0]; SequenceQueue.RemoveAt(0);
    SequenceActor = nullptr; bOwnSequenceActor = false; bOpenedSequenceDialogue = false;
    if (!ActiveSequence.PlacedActorTag.IsNone())
    {
        const ULevelSequence* Expected = ActiveSequence.Sequence.LoadSynchronous();
        // These two authored tutorials reference the original camp by asset and tag.
        // Only accept the corresponding rebound copy in the alternate level.
        if (Expected && World->GetMapName().EndsWith(TEXT("RediitCampV2")) &&
            (Expected->GetPathName() == TEXT("/Game/Sequence/CraftTutorial.CraftTutorial") ||
             Expected->GetPathName() == TEXT("/Game/Sequence/CraftTutorial2.CraftTutorial2")))
        {
            const FString Name = Expected->GetName();
            const FString Path = World->GetMapName().EndsWith(TEXT("NewRediitCampV2"))
                ? FString::Printf(TEXT("/Game/CampRebuild/Cinematics/%s.%s"), *Name, *Name)
                : FString::Printf(TEXT("/Game/CampOverlook/LS_RC2_%s.LS_RC2_%s"), *Name, *Name);
            Expected = LoadObject<ULevelSequence>(nullptr, *Path);
        }
        int32 Matches = 0;
        for (TActorIterator<ALevelSequenceActor> It(World); It; ++It)
            if (It->ActorHasTag(ActiveSequence.PlacedActorTag)) { SequenceActor = *It; ++Matches; }
        // Never play an arbitrary actor when a tag is missing/ambiguous.
        if (Matches != 1) SequenceActor = nullptr;
        if (SequenceActor)
        {
            SequencePlayer = SequenceActor->GetSequencePlayer();
            if (!SequencePlayer || IsSequenceInProgress(*SequenceActor)
                || (!ActiveSequence.Sequence.IsNull() && (!Expected || SequenceActor->GetSequence() != Expected)))
            { SequenceActor = nullptr; SequencePlayer = nullptr; }
        }
    }
    else if (ULevelSequence* Asset = ActiveSequence.Sequence.LoadSynchronous())
    {
        FMovieSceneSequencePlaybackSettings Settings;
        Settings.bAutoPlay = false;
        Settings.bRestoreState = true;
        Settings.bDisableMovementInput = ActiveSequence.DisableMovementAndLook;
        Settings.bDisableLookAtInput = ActiveSequence.DisableMovementAndLook;
        SequencePlayer = ULevelSequencePlayer::CreateLevelSequencePlayer(World, Asset, Settings, SequenceActor);
        bOwnSequenceActor = true;
    }
    if (!SequencePlayer)
    {
        UE_LOG(LogTemp, Warning, TEXT("Quest sequence could not start. Check its asset and unique placed-actor tag in this map."));
        OnQuestSequenceFinished.Broadcast(ActiveSequence, false);
        ActiveSequence = FReditusQuestSequence();
        return;
    }
    SequenceWorld = World;
    // Publish through the actual controller member used by the approved dialogue
    // presentation, without changing that widget or invoking legacy quest logic.
    if (auto* PC = UGameplayStatics::GetPlayerController(World, 0))
    {
        if (ActiveSequence.MovePlayerBeforePlayback)
        {
            // The V2 forge moved. Its placed tutorial actors double as local
            // arrival markers so the same quest row still works in V1.
            const FVector Location = SequenceActor->ActorHasTag(TEXT("RC_ForgeArrival"))
                ? SequenceActor->GetActorLocation() : ActiveSequence.PlayerLocation;
            if (auto* Pawn = PC->GetPawn()) Pawn->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
        }
        if (auto* Property = FindFProperty<FObjectPropertyBase>(PC->GetClass(), TEXT("Current Sequence ")))
            if (SequenceActor->IsA(Property->PropertyClass))
            {
                PreviousSequenceContext = Property->GetObjectPropertyValue_InContainer(PC);
                SequenceContextController = PC;
                Property->SetObjectPropertyValue_InContainer(PC, SequenceActor);
            }
    }
    SequencePlayer->OnFinished.AddUniqueDynamic(this, &UReditusQuestSubsystem::SequenceFinished);
    SequencePlayer->OnStop.AddUniqueDynamic(this, &UReditusQuestSubsystem::SequenceStopped);
    UReditusSequenceSkipLibrary::PlayStorySequence(SequenceActor, ActiveSequence.AllowSkip);
}

bool UReditusQuestSubsystem::PlayQuestSceneDialogue(ULevelSequencePlayer* Player)
{
    auto* System = IsValid(Player) ? GetQuestSystem(Player->GetPlaybackContext()) : nullptr;
    return System && System->OpenSequenceDialogue(Player);
}

bool UReditusQuestSubsystem::OpenSequenceDialogue(ULevelSequencePlayer* Player)
{
    if (Player != SequencePlayer || bEndingSequence || bOpenedSequenceDialogue || !ActiveSequence.Dialogue) return false;
    auto* Controller = UGameplayStatics::GetPlayerController(SequenceWorld.Get(), 0);
    if (!IsValid(Controller) || !Controller->IsLocalController()) return false;
    auto* Class = LoadClass<UDialogueUserWidget>(nullptr, TEXT("/DialoguePlugin/UI/DemoDialogueWidget.DemoDialogueWidget_C"));
    auto* Widget = Class ? CreateWidget<UDialogueUserWidget>(Controller, Class) : nullptr;
    if (!Widget || !ReditusQuestNPCReflection::WriteObject(Widget, TEXT("InDialogue"), ActiveSequence.Dialogue)
        || !ReditusQuestNPCReflection::BindDialogueRemoved(Widget, this, true)) return false;

    bOpenedSequenceDialogue = true;
    SequenceDialogueWidget = Widget;
    Player->Pause();
    Widget->AddToViewport(50);
    return true;
}

void UReditusQuestSubsystem::CloseSequenceDialogue(bool RemoveWidget)
{
    if (!SequenceDialogueWidget) return;
    auto* Widget = SequenceDialogueWidget;
    SequenceDialogueWidget = nullptr;
    ReditusQuestNPCReflection::BindDialogueRemoved(Widget, this, false);
    if (RemoveWidget && Widget->IsInViewport()) Widget->RemoveFromParent();
}

void UReditusQuestSubsystem::HandleDialogueRemoved()
{
    if (!SequenceDialogueWidget || bEndingSequence) return;
    CloseSequenceDialogue(false);
    if (IsValid(SequencePlayer) && SequencePlayer->IsPaused()) SequencePlayer->Play();
}

void UReditusQuestSubsystem::HandleDialogueRemovedWithResult(uint8 RecruitmentEvents)
{
    (void)RecruitmentEvents;
    HandleDialogueRemoved();
}

void UReditusQuestSubsystem::SequenceFinished() { EndSequence(true); }
void UReditusQuestSubsystem::SequenceStopped()
{
    auto* World = SequenceWorld.Get();
    if (!World) { EndSequence(false); return; }
    // UE 4.27 emits OnStop immediately before OnFinished at the natural end.
    const TWeakObjectPtr<ULevelSequencePlayer> StoppedPlayer(SequencePlayer);
    World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this, StoppedPlayer]()
    {
        if (IsValid(SequencePlayer) && SequencePlayer == StoppedPlayer.Get()
            && !SequencePlayer->IsPlaying() && !SequencePlayer->IsPaused()) EndSequence(false);
    }));
}

void UReditusQuestSubsystem::EndSequence(bool Completed)
{
    if (bEndingSequence || !SequencePlayer) return;
    TGuardValue<bool> Guard(bEndingSequence, true);
    const auto Finished = ActiveSequence;
    Completed = Completed && (!Finished.Dialogue || (bOpenedSequenceDialogue && !SequenceDialogueWidget));
    CloseSequenceDialogue();
    auto* PreviousPlayer = SequencePlayer; auto* PreviousActor = SequenceActor;
    const bool Owned = bOwnSequenceActor;
    SequencePlayer = nullptr; SequenceActor = nullptr; bOwnSequenceActor = false;
    ActiveSequence = FReditusQuestSequence(); SequenceWorld.Reset();
    if (IsValid(PreviousPlayer))
    {
        PreviousPlayer->OnFinished.RemoveDynamic(this, &UReditusQuestSubsystem::SequenceFinished);
        PreviousPlayer->OnStop.RemoveDynamic(this, &UReditusQuestSubsystem::SequenceStopped);
        PreviousPlayer->Stop();
    }
    if (auto* PC = SequenceContextController.Get())
        if (auto* Property = FindFProperty<FObjectPropertyBase>(PC->GetClass(), TEXT("Current Sequence ")))
            if (Property->GetObjectPropertyValue_InContainer(PC) == PreviousActor)
                Property->SetObjectPropertyValue_InContainer(PC, IsValid(PreviousSequenceContext) ? PreviousSequenceContext : nullptr);
    SequenceContextController.Reset(); PreviousSequenceContext = nullptr;
    if (Owned && IsValid(PreviousActor)) PreviousActor->SetLifeSpan(0.01f);
    if (Completed && !Finished.CompletionTargetID.IsNone())
        ReportQuestEvent(EReditusQuestObjectiveKind::Custom, Finished.CompletionTargetID, FName(*FGuid::NewGuid().ToString()), 1);
    if (Completed && !Finished.StartQuestOnCompletion.IsNull()) StartQuest(Finished.StartQuestOnCompletion);
    if (Completed && !Finished.TurnInQuestOnCompletion.IsNull())
        Completed = TurnInDialogueQuest(Finished.TurnInQuestOnCompletion, UGameplayStatics::GetPlayerController(GetGameInstance(), 0));
    OnQuestSequenceFinished.Broadcast(Finished, Completed);
}
