#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Blueprint/UserWidget.h"
#include "ReditusSequenceSkip.generated.h"

class ALevelSequenceActor;
class APlayerController;
class UMovieSceneSequencePlayer;
class UBorder;
class UCanvasPanelSlot;
class UImage;
class UTextBlock;
class UProgressBar;
class UTexture2D;
class IInputProcessor;
struct FKey;

// The same no-argument handoff can be used for natural finish and authored skip.
DECLARE_DYNAMIC_DELEGATE(FReditusSequenceSkipHandoff);

UCLASS()
class REDITUSQUESTNPC_API UReditusSequenceSkipNotice : public UUserWidget
{
    GENERATED_BODY()
public:
    void SetMessage(const FText& Message);
    void SetProgress(float Progress);
    void SetPrompt(const FText& Binding, UTexture2D* Glyph);
protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
private:
    void PositionNotice(bool bHint);
    UPROPERTY(Transient) UCanvasPanelSlot* NoticeSlot = nullptr;
    FText Notice;
    UPROPERTY(Transient) UTextBlock* Caption = nullptr;
    UPROPERTY(Transient) UImage* PromptGlyph = nullptr;
    UPROPERTY(Transient) UBorder* PromptKeycap = nullptr;
    UPROPERTY(Transient) UTextBlock* PromptKey = nullptr;
    UPROPERTY(Transient) UProgressBar* ProgressBar = nullptr;
    float HoldProgress = -1.f;
};

UCLASS()
class REDITUSQUESTNPC_API UReditusSequenceSkipSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    virtual void Tick(float DeltaTime) override;
    virtual bool IsTickable() const override;
    virtual UWorld* GetTickableGameObjectWorld() const override;
    virtual TStatId GetStatId() const override;

    bool Configure(ALevelSequenceActor* Actor, bool AllowSkip, FReditusSequenceSkipHandoff Handoff, bool UsePlayerFinish = false, bool RestoreInputOnSkip = true);
    bool HasActiveSequence() const;
    bool CanSkipActiveSequence() const { return bAllowSkip && (bUsePlayerFinish || OnSkipped.IsBound()) && HasActiveSequence(); }
    bool IsSkipPromptVisible() const;
    bool IsCompletingSkipFor(const UMovieSceneSequencePlayer* Player) const { return Player && Player == SkippedPlayer; }
    bool IsSeekingChoice() const { return bSeekingChoice && HasActiveSequence(); }
    void StopAtChoice();
    bool IsUsingGamepad() const;
    void ObserveInputDevice(bool bGamepad);
    UTexture2D* GetSkipGlyph();
    UMovieSceneSequencePlayer* FindSequencePlayer(APlayerController* Controller) const;
    void ObserveDialogue(UUserWidget* Dialogue, bool PlaySequenceCue);
    void DialogueContinueRequested(UUserWidget* Dialogue);
    bool IsHoldingSkip() const { return bAllowSkip && (bKeyHeld || bTriggerHeld || bMouseHeld); }
    bool HandleKey(const FKey& Key, bool Pressed, bool Repeat = false);
    bool HandleTrigger(float Value);
    void SetMouseHeld(bool Held);
    void ShowBlockedNotice();
    void SetAutoAdvance(UMovieSceneSequencePlayer* Player, bool Enabled);
    bool IsAutoAdvanceEnabled(UMovieSceneSequencePlayer* Player) const;

private:
    bool HasDialogueFooter() const;
    bool HasGameInputFocus() const;
    bool CanCapture() const;
    bool BeginAttempt();
    void ClearSequence();
    UReditusSequenceSkipNotice* EnsureNoticeWidget();
    bool ShowSkipPrompt();
    void ShowHoldProgress(float Progress);
    void HideHoldProgress();
    void DismissSequenceDialogue(APlayerController* Controller);
    void RestoreGameplayInput();
    void RegisterInput();
    void UpdateDialogueContinuation();
    void ClearDialogueObservation();
    UFUNCTION() void SequenceStarted();
    UFUNCTION() void SequenceEnded();
    UFUNCTION() void HandleDialogueRemoved();
    UFUNCTION() void HandleDialogueRemovedWithResult(uint8 RecruitmentEvents);
    UPROPERTY(Transient) ALevelSequenceActor* SequenceActor = nullptr;
    UPROPERTY(Transient) UMovieSceneSequencePlayer* SequencePlayer = nullptr;
    UPROPERTY(Transient) FReditusSequenceSkipHandoff OnSkipped;
    UPROPERTY(Transient) UReditusSequenceSkipNotice* NoticeWidget = nullptr;
    UPROPERTY(Transient) UTexture2D* TriggerGlyph = nullptr;
    TSharedPtr<IInputProcessor> InputProcessor;
    TWeakObjectPtr<UMovieSceneSequencePlayer> AutoSequence;
    TWeakObjectPtr<UWorld> AutoWorld;
    TWeakObjectPtr<UUserWidget> FooterDialogue;
    TWeakObjectPtr<UUserWidget> ObservedDialogue;
    TWeakObjectPtr<APlayerController> DialogueController;
    TWeakObjectPtr<UMovieSceneSequencePlayer> DialogueSequence;
    TWeakObjectPtr<ALevelSequenceActor> LastUnregisteredSequence;
    TWeakObjectPtr<APlayerController> PendingInputController;
    // Valid only for the synchronous finish callbacks of a deliberate skip.
    const UMovieSceneSequencePlayer* SkippedPlayer = nullptr;
    bool bUsePlayerFinish = false;
    bool bRestoreInputOnSkip = true;
    bool bSeekingChoice = false;
    TArray<FFrameTime> CueFrames;
    bool StepToNextCue(APlayerController* Controller);
    bool bUsesControllerSequence = false;
    bool bPlaybackStarted = false;
    bool bSequenceMayOwnMoveLock = false;
    bool bSequenceMayOwnLookLock = false;
    bool bRestoreLegacyInput = false;
    bool bRestoreMoveInput = false;
    bool bRestoreLookInput = false;
    bool bContinueRequested = false;
    bool bPlaySequenceCue = false;
    bool bAutoAdvance = false;
    bool bShowingProgress = false;
    bool bConsumeKeyUntilRelease = false;
    bool bAllowSkip = false;
    bool bKeyHeld = false;
    bool bTriggerHeld = false;
    bool bMouseHeld = false;
    bool bNeedTriggerRelease = false;
    bool bStopped = false;
    bool bHasObservedDevice = false;
    bool bUsingGamepad = false;
    bool bTriedLoadingTriggerGlyph = false;
    float LastTriggerValue = 0;
    double HeldSeconds = 0;
    double NoticeSeconds = 0;
    double LastTime = 0;
};

UCLASS()
class REDITUSQUESTNPC_API UReditusSequenceSkipLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    // For older story triggers which own their own input and OnFinished bindings.
    UFUNCTION(BlueprintCallable, Category="Reditus|Cinematics", meta=(DisplayName="Play Story Sequence"))
    static void PlayStorySequence(ALevelSequenceActor* SequenceActor, bool AllowSkip = true);

    // Configure just before Play. The controller's Current Sequence can
    // supply the actor when this node is called in the controller itself.
    UFUNCTION(BlueprintCallable, Category="Reditus|Cinematics", meta=(WorldContext="WorldContextObject", DefaultToSelf="WorldContextObject", DisplayName="Configure Level Sequence Skipping"))
    static bool ConfigureLevelSequenceSkipping(const UObject* WorldContextObject, ALevelSequenceActor* SequenceActor,
        FReditusSequenceSkipHandoff OnSkipped, bool AllowSkip = false);
};
