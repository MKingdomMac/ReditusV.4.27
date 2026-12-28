#include "ReditusSequenceSkip.h"
#include "MovieSceneSequenceTickManager.h"
#include "Dialogue.h"
#include "LatentActions.h"
#include "TimerManager.h"
#include "ReditusQuestNPCReflection.h"
#include "ReditusQuestSequenceGate.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "MovieSceneSequencePlayer.h"
#include "MovieScene.h"
#include "MovieSceneSequence.h"
#include "Sections/MovieSceneEventTriggerSection.h"
#include "Sections/MovieSceneSubSection.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Level.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "Kismet/GameplayStatics.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "HAL/PlatformTime.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/Border.h"
#include "Components/PanelWidget.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/AudioComponent.h"
#include "UObject/UnrealType.h"
#include "UObject/StructOnScope.h"
#include "Styling/CoreStyle.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogReditusSequenceSkip, Log, All);

namespace
{
    ALevelSequenceActor* ControllerSequenceActor(const APlayerController* Controller)
    {
        if (!IsValid(Controller)) return nullptr;
        auto* Actor = Cast<ALevelSequenceActor>(ReditusQuestNPCReflection::ReadObject(
            const_cast<APlayerController*>(Controller), TEXT("Current Sequence ")));
        return IsValid(Actor) && Actor->GetWorld() == Controller->GetWorld() ? Actor : nullptr;
    }

    bool HasUnansweredChoice(APlayerController* Controller)
    {
        if (!IsValid(Controller)) return false;
        auto* Dialogue = Cast<UUserWidget>(ReditusQuestNPCReflection::ReadObject(Controller, TEXT("DialogueWidget")));
        if (!IsValid(Dialogue) || !Dialogue->IsInViewport() || !Dialogue->IsVisible()) return false;
        auto* Replies = Cast<UPanelWidget>(ReditusQuestNPCReflection::ReadObject(Dialogue, TEXT("PlayerVBox")));
        return IsValid(Replies) && Replies->GetChildrenCount() > 0;
    }

    // Walk event tracks in playback order. A jump directly to the final frame
    // bypasses the directors which open dialogue, including in nested shots.
    void CollectCinematicCues(UMovieSceneSequence* Sequence, TArray<FFrameTime>& Times, int32 Depth = 0)
    {
        auto* Scene = IsValid(Sequence) ? Sequence->GetMovieScene() : nullptr;
        if (!Scene || Depth > 16) return;
        for (auto* Section : Scene->GetAllSections())
        {
            if (!IsValid(Section) || !Section->IsActive()) continue;
            if (auto* Events = Cast<UMovieSceneEventTriggerSection>(Section))
            {
                for (FFrameNumber Key : Events->EventChannel.GetData().GetTimes())
                    if (Events->GetRange().Contains(Key)) Times.Add(FFrameTime(Key));
            }
            else if (auto* Shot = Cast<UMovieSceneSubSection>(Section))
            {
                if (!Shot->HasStartFrame() || !Shot->GetSequence()) continue;
                TArray<FFrameTime> Inner;
                CollectCinematicCues(Shot->GetSequence(), Inner, Depth + 1);
                const auto ToParent = Shot->OuterToInnerTransform().InverseFromAllFirstWarps();
                for (auto Time : Inner)
                {
                    const auto Outer = Time * ToParent;
                    if (Shot->GetRange().Contains(Outer.FloorToFrame())) Times.Add(Outer);
                }
            }
        }
    }

    bool SkipKey(const FKey& Key)
    {
        return Key == EKeys::LeftShift || Key == EKeys::RightShift || Key == EKeys::Gamepad_RightTrigger;
    }

    bool AdvancesStory(const FKey& Key, const APlayerController* Controller)
    {
        // Ignore confirm even between lines, before the next dialogue has focus.
        if (Key == EKeys::LeftMouseButton || Key == EKeys::E || Key == EKeys::Enter ||
            Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom) return true;
        if (!Controller || !Controller->PlayerInput) return false;
        // SequecePlay is the spelling of the existing action in DefaultInput.ini.
        static const FName Actions[] = { TEXT("MenuConfirm"), TEXT("Play"), TEXT("SequecePlay") };
        for (const FName& Action : Actions)
            for (const auto& Mapping : Controller->PlayerInput->GetKeysForAction(Action))
                if (Mapping.Key == Key) return true;
        return false;
    }

    const FBoolProperty* LegacyInputBlockField(APlayerController* Controller)
    {
        return IsValid(Controller) ? FindFProperty<FBoolProperty>(Controller->GetClass(), TEXT("isInputBlocked")) : nullptr;
    }

    bool IsLegacyInputBlocked(APlayerController* Controller)
    {
        const auto* Field = LegacyInputBlockField(Controller);
        return Field && Field->GetPropertyValue_InContainer(Controller);
    }

    void UnblockLegacyInput(APlayerController* Controller)
    {
        // Match the controller's existing finish event, including its mobile UI update.
        auto* Event = Controller->FindFunction(TEXT("BlockPlayerInput"));
        if (ReditusQuestNPCReflection::DelegateSignature(Event, true))
        {
            const auto* IsBlock = FindFProperty<FBoolProperty>(Event, TEXT("isBlock"));
            if (IsBlock && IsBlock->HasAnyPropertyFlags(CPF_Parm))
            {
                FStructOnScope Parameters(Event);
                IsBlock->SetPropertyValue_InContainer(Parameters.GetStructMemory(), false);
                Controller->ProcessEvent(Event, Parameters.GetStructMemory());
                return;
            }
        }
        if (const auto* Field = LegacyInputBlockField(Controller))
            Field->SetPropertyValue_InContainer(Controller, false);
    }

    void RestoreDialogueGameState(APlayerController& Controller)
    {
        const auto* State = FindFProperty<FByteProperty>(Controller.GetClass(), TEXT("gameState"));
        if (!State || !State->Enum || State->Enum->GetPathName() !=
            TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Enums/E_GameState.E_GameState")) return;

        // These are the two transitions made when DemoDialogueWidget closes normally.
        const UEnum& Enum = *State->Enum;
        const int64 Current = State->GetPropertyValue_InContainer(&Controller);
        int64 Restored = INDEX_NONE;
        if (Current == Enum.GetValueByNameString(TEXT("NewEnumerator2")))
            Restored = Enum.GetValueByNameString(TEXT("NewEnumerator0"));
        if (Current == Enum.GetValueByNameString(TEXT("NewEnumerator5")))
            Restored = Enum.GetValueByNameString(TEXT("NewEnumerator1"));
        if (Restored == INDEX_NONE) return;

        auto* Change = Controller.FindFunction(TEXT("ChangeGameState"));
        const auto* Parameter = Change ? FindFProperty<FByteProperty>(Change, TEXT("gameState")) : nullptr;
        if (!Parameter || Parameter->Enum != State->Enum || !Parameter->HasAnyPropertyFlags(CPF_Parm) ||
            ReditusQuestNPCReflection::ParameterCount(Change) != 1) return;
        FStructOnScope Parameters(Change);
        Parameter->SetPropertyValue_InContainer(Parameters.GetStructMemory(), static_cast<uint8>(Restored));
        Controller.ProcessEvent(Change, Parameters.GetStructMemory());
    }

    class FSequenceSkipInput : public IInputProcessor
    {
        TWeakObjectPtr<UReditusSequenceSkipSubsystem> Owner;
    public:
        explicit FSequenceSkipInput(UReditusSequenceSkipSubsystem* System) : Owner(System) {}
        virtual void Tick(const float DeltaTime, FSlateApplication& App, TSharedRef<ICursor> Cursor) override
        { (void)DeltaTime; (void)App; (void)Cursor; }
        virtual bool HandleKeyDownEvent(FSlateApplication& App, const FKeyEvent& Event) override
        {
            (void)App;
            if (!Owner.IsValid()) return false;
            if (!Event.IsRepeat()) Owner->ObserveInputDevice(Event.GetKey().IsGamepadKey());
            return Owner->HandleKey(Event.GetKey(), true, Event.IsRepeat());
        }
        virtual bool HandleKeyUpEvent(FSlateApplication& App, const FKeyEvent& Event) override
        { (void)App; return Owner.IsValid() && Owner->HandleKey(Event.GetKey(), false); }
        virtual bool HandleAnalogInputEvent(FSlateApplication& App, const FAnalogInputEvent& Event) override
        {
            (void)App;
            if (!Owner.IsValid()) return false;
            const FKey Key = Event.GetKey();
            const float Value = Event.GetAnalogValue();
            if (Key == EKeys::Gamepad_RightTriggerAxis) return Owner->HandleTrigger(Value);
            if (Key.IsGamepadKey())
            {
                float& Previous = AnalogValues.FindOrAdd(Key);
                if (FMath::Abs(Value) > .55f && FMath::Abs(Value - Previous) > .15f)
                    Owner->ObserveInputDevice(true);
                Previous = Value;
            }
            return false;
        }
        virtual bool HandleMouseButtonDownEvent(FSlateApplication& App, const FPointerEvent& Event) override
        {
            (void)App;
            if (Owner.IsValid()) Owner->HandleKey(Event.GetEffectingButton(), true);
            return false;
        }
    private:
        TMap<FKey, float> AnalogValues;
    };
}

void UReditusSequenceSkipNotice::PositionNotice(bool bHint)
{
    if (!NoticeSlot) return;
    // The hint shares the footer corner. Hold progress and blocked feedback
    // stay clear of subtitles at the top right.
    NoticeSlot->SetAnchors(bHint ? FAnchors(.035f, .975f) : FAnchors(.98f, .04f));
    NoticeSlot->SetAlignment(bHint ? FVector2D(0.f, 1.f) : FVector2D(1.f, 0.f));
}

void UReditusSequenceSkipNotice::SetMessage(const FText& Message)
{
    PositionNotice(false);
    Notice = Message;
    HoldProgress = -1.f;
    if (Caption) Caption->SetText(Notice);
    if (ProgressBar) ProgressBar->SetVisibility(ESlateVisibility::Collapsed);
    if (PromptGlyph) PromptGlyph->SetVisibility(ESlateVisibility::Collapsed);
    if (PromptKeycap) PromptKeycap->SetVisibility(ESlateVisibility::Collapsed);
}

void UReditusSequenceSkipNotice::SetPrompt(const FText& Binding, UTexture2D* Glyph)
{
    SetMessage(NSLOCTEXT("ReditusSequence", "SkipPrompt", "Hold to skip"));
    PositionNotice(true);
    if (!Glyph && PromptKey && PromptKeycap)
    {
        PromptKey->SetText(Binding);
        PromptKeycap->SetVisibility(ESlateVisibility::HitTestInvisible);
        return;
    }
    if (!PromptGlyph || !Glyph) return;
    FSlateBrush Brush;
    Brush.ImageSize = FVector2D(30, 24);
    Brush.SetResourceObject(Glyph);
    Brush.DrawAs = ESlateBrushDrawType::Image;
    PromptGlyph->SetBrush(Brush);
    PromptGlyph->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UReditusSequenceSkipNotice::SetProgress(float Progress)
{
    if (HoldProgress < 0.f) PositionNotice(false);
    HoldProgress = FMath::Clamp(Progress, 0.f, 1.f);
    Notice = FText::Format(NSLOCTEXT("ReditusSequence", "HoldingSkip", "Skipping... {0}%"),
        FText::AsNumber(FMath::RoundToInt(HoldProgress * 100.f)));
    if (Caption) Caption->SetText(Notice);
    if (PromptGlyph) PromptGlyph->SetVisibility(ESlateVisibility::Collapsed);
    if (PromptKeycap) PromptKeycap->SetVisibility(ESlateVisibility::Collapsed);
    if (ProgressBar)
    {
        ProgressBar->SetPercent(HoldProgress);
        ProgressBar->SetVisibility(ESlateVisibility::HitTestInvisible);
    }
}

TSharedRef<SWidget> UReditusSequenceSkipNotice::RebuildWidget()
{
    if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this);
    auto* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
    WidgetTree->RootWidget = Canvas;
    auto* Border = WidgetTree->ConstructWidget<UBorder>();
    Border->SetBrush(FSlateColorBrush(FLinearColor(.87f, .64f, .22f, .75f)));
    Border->SetPadding(FMargin(1));
    auto* Glass = WidgetTree->ConstructWidget<UBorder>();
    Glass->SetBrush(FSlateColorBrush(FLinearColor(.014f, .025f, .042f, .86f)));
    Glass->SetPadding(FMargin(24, 14));
    Border->SetContent(Glass);
    auto* Rows = WidgetTree->ConstructWidget<UVerticalBox>();
    Glass->SetContent(Rows);
    Caption = WidgetTree->ConstructWidget<UTextBlock>();
    Caption->SetText(Notice);
    Caption->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 19));
    Caption->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, .95f, .82f, 1.f)));
    Caption->SetJustification(ETextJustify::Center);
    auto* PromptRow = WidgetTree->ConstructWidget<UHorizontalBox>();
    PromptGlyph = WidgetTree->ConstructWidget<UImage>();
    PromptGlyph->SetVisibility(ESlateVisibility::Collapsed);
    auto* GlyphSlot = PromptRow->AddChildToHorizontalBox(PromptGlyph);
    GlyphSlot->SetVerticalAlignment(VAlign_Center);
    GlyphSlot->SetPadding(FMargin(0, 0, 8, 0));
    PromptKeycap = WidgetTree->ConstructWidget<UBorder>();
    PromptKeycap->SetBrush(FSlateColorBrush(FLinearColor(.13f, .19f, .28f, .95f)));
    PromptKeycap->SetPadding(FMargin(7, 3));
    PromptKeycap->SetVisibility(ESlateVisibility::Collapsed);
    PromptKey = WidgetTree->ConstructWidget<UTextBlock>();
    PromptKey->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 15));
    PromptKeycap->SetContent(PromptKey);
    auto* KeySlot = PromptRow->AddChildToHorizontalBox(PromptKeycap);
    KeySlot->SetVerticalAlignment(VAlign_Center);
    KeySlot->SetPadding(FMargin(0, 0, 8, 0));
    auto* CaptionSlot = PromptRow->AddChildToHorizontalBox(Caption);
    CaptionSlot->SetVerticalAlignment(VAlign_Center);
    Rows->AddChildToVerticalBox(PromptRow)->SetPadding(FMargin(0, 0, 0, 6));
    auto* BarBounds = WidgetTree->ConstructWidget<USizeBox>();
    BarBounds->SetWidthOverride(320);
    BarBounds->SetHeightOverride(6);
    ProgressBar = WidgetTree->ConstructWidget<UProgressBar>();
    FProgressBarStyle BarStyle;
    BarStyle.SetBackgroundImage(FSlateColorBrush(FLinearColor(.08f, .14f, .18f, .65f)));
    BarStyle.SetFillImage(FSlateColorBrush(FLinearColor(1.f, .78f, .32f, 1.f)));
    ProgressBar->WidgetStyle = BarStyle;
    ProgressBar->SetFillColorAndOpacity(FLinearColor::White);
    ProgressBar->SetPercent(FMath::Max(0.f, HoldProgress));
    ProgressBar->SetVisibility(HoldProgress >= 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    BarBounds->SetContent(ProgressBar);
    Rows->AddChildToVerticalBox(BarBounds);
    NoticeSlot = Canvas->AddChildToCanvas(Border);
    PositionNotice(false);
    NoticeSlot->SetAutoSize(true);
    SetVisibility(ESlateVisibility::HitTestInvisible);
    return Super::RebuildWidget();
}

void UReditusSequenceSkipSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    bStopped = false;
    LastTime = FPlatformTime::Seconds();
    RegisterInput();
}

void UReditusSequenceSkipSubsystem::RegisterInput()
{
    if (InputProcessor.IsValid() || !FSlateApplication::IsInitialized()) return;
    InputProcessor = MakeShared<FSequenceSkipInput>(this);
    FSlateApplication::Get().RegisterInputPreProcessor(InputProcessor, 0);
}

void UReditusSequenceSkipSubsystem::Deinitialize()
{
    bStopped = true;
    PendingInputController.Reset();
    ClearSequence();
    if (NoticeWidget) NoticeWidget->RemoveFromParent();
    NoticeWidget = nullptr;
    if (InputProcessor.IsValid() && FSlateApplication::IsInitialized())
        FSlateApplication::Get().UnregisterInputPreProcessor(InputProcessor);
    InputProcessor.Reset();
    Super::Deinitialize();
}

bool UReditusSequenceSkipSubsystem::IsTickable() const
{
    return !bStopped && !HasAnyFlags(RF_ClassDefaultObject);
}

UWorld* UReditusSequenceSkipSubsystem::GetTickableGameObjectWorld() const
{
    return GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
}

TStatId UReditusSequenceSkipSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UReditusSequenceSkipSubsystem, STATGROUP_Tickables);
}

bool UReditusSequenceSkipSubsystem::Configure(ALevelSequenceActor* Actor, bool AllowSkip, FReditusSequenceSkipHandoff Handoff, bool UsePlayerFinish, bool RestoreInputOnSkip)
{
    if (!IsValid(Actor) || Actor->GetWorld() != GetTickableGameObjectWorld() || !Actor->GetSequencePlayer())
    {
        UE_LOG(LogTemp, Warning, TEXT("Configure Level Sequence Skipping needs a valid Sequence Actor in this level."));
        return false;
    }
    auto* Controller = UGameplayStatics::GetPlayerController(GetTickableGameObjectWorld(), 0);
    if (HasActiveSequence() && SequenceActor != Actor && ControllerSequenceActor(Controller) != Actor)
        return false;
    ClearSequence();
    SequenceActor = Actor;
    SequencePlayer = Actor->GetSequencePlayer();
    OnSkipped = Handoff;
    bUsePlayerFinish = UsePlayerFinish;
    bRestoreInputOnSkip = RestoreInputOnSkip;
    bAllowSkip = AllowSkip && (bUsePlayerFinish || OnSkipped.IsBound());
    PendingInputController.Reset();
    LastUnregisteredSequence.Reset();
    bUsesControllerSequence = ControllerSequenceActor(Controller) == Actor;
    bPlaybackStarted = HasActiveSequence();
    if (IsValid(Controller) && !bPlaybackStarted)
    {
        bSequenceMayOwnMoveLock = Actor->PlaybackSettings.bDisableMovementInput && !Controller->IsMoveInputIgnored();
        bSequenceMayOwnLookLock = Actor->PlaybackSettings.bDisableLookAtInput && !Controller->IsLookInputIgnored();
    }
    bNeedTriggerRelease = LastTriggerValue > .2f || (IsValid(Controller)
        && Controller->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis) > .2f);
    if (IsValid(Controller) && Controller->IsLocalController())
    {
        Controller->bShowMouseCursor = false;
        // PlayLevelSequence just removed the previous dialogue. Its widget can
        // still own Slate focus, leaving the opening shot deaf to skip input.
        if (!bPlaybackStarted && !HasGameInputFocus())
            Controller->SetInputMode(FInputModeGameOnly());
    }
    SequencePlayer->OnPlay.AddUniqueDynamic(this, &UReditusSequenceSkipSubsystem::SequenceStarted);
    SequencePlayer->OnPlayReverse.AddUniqueDynamic(this, &UReditusSequenceSkipSubsystem::SequenceStarted);
    SequencePlayer->OnFinished.AddUniqueDynamic(this, &UReditusSequenceSkipSubsystem::SequenceEnded);
    SequencePlayer->OnStop.AddUniqueDynamic(this, &UReditusSequenceSkipSubsystem::SequenceEnded);
    if (AllowSkip && !bAllowSkip)
        UE_LOG(LogTemp, Warning, TEXT("Configure Level Sequence Skipping needs an On Skipped handoff before Allow Skip can be enabled."));
    UE_LOG(LogReditusSequenceSkip, Display, TEXT("Configured %s (Allow Skip=%d, handoff bound=%d)."),
        *GetNameSafe(Actor), AllowSkip, OnSkipped.IsBound());
    RegisterInput();
    return !AllowSkip || bAllowSkip;
}

bool UReditusSequenceSkipSubsystem::HasActiveSequence() const
{
    return IsValid(SequenceActor) && SequenceActor->GetWorld() == GetTickableGameObjectWorld()
        && IsValid(SequencePlayer) && (SequencePlayer->IsPlaying() || SequencePlayer->IsPaused());
}

bool UReditusSequenceSkipSubsystem::IsUsingGamepad() const
{
    if (bHasObservedDevice) return bUsingGamepad;
    const auto* Player = UGameplayStatics::GetPlayerController(GetTickableGameObjectWorld(), 0);
    const auto* IsKeyboard = IsValid(Player) ? FindFProperty<FBoolProperty>(Player->GetClass(), TEXT("IsUsingKeyboard")) : nullptr;
    return IsKeyboard && !IsKeyboard->GetPropertyValue_InContainer(Player);
}

UTexture2D* UReditusSequenceSkipSubsystem::GetSkipGlyph()
{
    if (!IsUsingGamepad()) return nullptr;
    if (!bTriedLoadingTriggerGlyph)
    {
        bTriedLoadingTriggerGlyph = true;
        TriggerGlyph = LoadObject<UTexture2D>(nullptr, TEXT("/Game/textures/ButtonIcons/Xbox/XboxOne_RT.XboxOne_RT"));
    }
    return TriggerGlyph;
}

void UReditusSequenceSkipSubsystem::ObserveInputDevice(bool bGamepad)
{
    if (!HasGameInputFocus() || (bHasObservedDevice && bUsingGamepad == bGamepad)) return;
    bHasObservedDevice = true;
    bUsingGamepad = bGamepad;
    // Device changes (including stick motion) never reveal a hidden prompt.
    if (NoticeWidget && NoticeSeconds > 0 && !bShowingProgress && CanSkipActiveSequence())
    {
        const double Remaining = NoticeSeconds;
        ShowSkipPrompt();
        NoticeSeconds = Remaining;
    }
}

bool UReditusSequenceSkipSubsystem::HasGameInputFocus() const
{
    if (!GetTickableGameObjectWorld() || !FSlateApplication::IsInitialized() || !FSlateApplication::Get().IsActive()) return false;
    auto* Player = UGameplayStatics::GetPlayerController(GetTickableGameObjectWorld(), 0);
    if (!IsValid(Player) || !Player->IsLocalController()) return false;
    auto* Viewport = GetGameInstance()->GetGameViewportClient();
    if (Viewport && Viewport->Viewport && Viewport->Viewport->HasFocus()) return true;
    auto* Dialogue = Cast<UUserWidget>(ReditusQuestNPCReflection::ReadObject(Player, TEXT("DialogueWidget")));
    return IsValid(Dialogue) && Dialogue->IsInViewport()
        && (Dialogue->HasUserFocus(Player) || Dialogue->HasUserFocusedDescendants(Player));
}

bool UReditusSequenceSkipSubsystem::CanCapture() const
{
    return HasActiveSequence() && HasGameInputFocus()
        && FindSequencePlayer(UGameplayStatics::GetPlayerController(GetTickableGameObjectWorld(), 0)) == SequencePlayer;
}

void UReditusSequenceSkipSubsystem::ClearSequence()
{
    ClearDialogueObservation();
    FooterDialogue.Reset();
    if (NoticeWidget) NoticeWidget->RemoveFromParent();
    NoticeWidget = nullptr;
    NoticeSeconds = 0;
    bShowingProgress = false;
    if (IsValid(SequencePlayer))
    {
        SequencePlayer->OnPlay.RemoveDynamic(this, &UReditusSequenceSkipSubsystem::SequenceStarted);
        SequencePlayer->OnPlayReverse.RemoveDynamic(this, &UReditusSequenceSkipSubsystem::SequenceStarted);
        SequencePlayer->OnFinished.RemoveDynamic(this, &UReditusSequenceSkipSubsystem::SequenceEnded);
        SequencePlayer->OnStop.RemoveDynamic(this, &UReditusSequenceSkipSubsystem::SequenceEnded);
    }
    SequenceActor = nullptr;
    SequencePlayer = nullptr;
    OnSkipped.Unbind();
    SetAutoAdvance(nullptr, false);
    bUsesControllerSequence = bPlaybackStarted = false;
    bSequenceMayOwnMoveLock = bSequenceMayOwnLookLock = false;
    bSeekingChoice = bUsePlayerFinish = false;
    CueFrames.Reset();
    bAllowSkip = false;
    bKeyHeld = bTriggerHeld = bMouseHeld = false;
    bNeedTriggerRelease = LastTriggerValue > .2f;
    HeldSeconds = 0;
}

void UReditusSequenceSkipSubsystem::SequenceStarted()
{
    bPlaybackStarted = true;
}

void UReditusSequenceSkipSubsystem::SequenceEnded()
{
    // A finish listener can already have registered or started the next scene.
    if (bPlaybackStarted && !HasActiveSequence()) ClearSequence();
}

UReditusSequenceSkipNotice* UReditusSequenceSkipSubsystem::EnsureNoticeWidget()
{
    if (!IsValid(NoticeWidget))
    {
        auto* Player = UGameplayStatics::GetPlayerController(GetTickableGameObjectWorld(), 0);
        auto* Game = GetGameInstance();
        if (!IsValid(Player) || !Player->IsLocalController() || !Game || !Game->GetGameViewportClient()) return nullptr;
        NoticeWidget = CreateWidget<UReditusSequenceSkipNotice>(Player);
    }
    if (!IsValid(NoticeWidget)) return nullptr;
    if (!NoticeWidget->IsInViewport())
    {
        NoticeWidget->AddToViewport(1000);
        if (bAllowSkip && NoticeWidget->IsInViewport())
            UE_LOG(LogReditusSequenceSkip, Display, TEXT("Skip UI shown for %s."), *GetNameSafe(SequenceActor));
    }
    return NoticeWidget->IsInViewport() ? NoticeWidget : nullptr;
}

bool UReditusSequenceSkipSubsystem::HasDialogueFooter() const
{
    auto* Dialogue = FooterDialogue.Get();
    return Dialogue && Dialogue->IsInViewport() && Dialogue->IsVisible();
}

bool UReditusSequenceSkipSubsystem::IsSkipPromptVisible() const
{
    if (!CanSkipActiveSequence() || bSeekingChoice) return false;
    if (HasDialogueFooter()) return !HasUnansweredChoice(FooterDialogue->GetOwningPlayer());
    return bShowingProgress || NoticeSeconds > 0;
}

bool UReditusSequenceSkipSubsystem::ShowSkipPrompt()
{
    if (!CanSkipActiveSequence() || HasDialogueFooter() || bShowingProgress || bSeekingChoice ||
        HasUnansweredChoice(UGameplayStatics::GetPlayerController(GetTickableGameObjectWorld(), 0))) return false;
    auto* Notice = EnsureNoticeWidget();
    if (!Notice) return false;
    const FText Binding = IsUsingGamepad() ? NSLOCTEXT("ReditusSequence", "SkipGamepad", "RT") :
        NSLOCTEXT("ReditusSequence", "SkipKeyboard", "Shift");
    Notice->SetPrompt(Binding, GetSkipGlyph());
    NoticeSeconds = 4.0;
    return true;
}

void UReditusSequenceSkipSubsystem::ShowBlockedNotice()
{
    if (auto* Notice = EnsureNoticeWidget())
        Notice->SetMessage(NSLOCTEXT("ReditusSequence", "SkipBlocked", "This scene can't be skipped."));
    bShowingProgress = false;
    NoticeSeconds = 2;
}

void UReditusSequenceSkipSubsystem::ShowHoldProgress(float Progress)
{
    if (auto* Notice = EnsureNoticeWidget()) Notice->SetProgress(Progress);
    bShowingProgress = true;
}

void UReditusSequenceSkipSubsystem::HideHoldProgress()
{
    if (!bShowingProgress) return;
    bShowingProgress = false;
    // Releasing Shift must not reveal a hint that was hidden before the hold.
    if (NoticeSeconds > 0 && ShowSkipPrompt()) return;
    if (NoticeWidget) NoticeWidget->RemoveFromParent();
    NoticeWidget = nullptr;
}

void UReditusSequenceSkipSubsystem::SetAutoAdvance(UMovieSceneSequencePlayer* Player, bool Enabled)
{
    bAutoAdvance = Enabled && IsValid(Player);
    AutoSequence = bAutoAdvance ? Player : nullptr;
    AutoWorld = bAutoAdvance ? GetTickableGameObjectWorld() : nullptr;
}

bool UReditusSequenceSkipSubsystem::IsAutoAdvanceEnabled(UMovieSceneSequencePlayer* Player) const
{
    return bAutoAdvance && IsValid(Player) && AutoSequence.Get() == Player
        && AutoWorld.IsValid() && AutoWorld.Get() == GetTickableGameObjectWorld()
        && (Player->IsPlaying() || Player->IsPaused());
}

void UReditusSequenceSkipSubsystem::DismissSequenceDialogue(APlayerController* Controller)
{
    auto* Dialogue = Cast<UUserWidget>(ReditusQuestNPCReflection::ReadObject(Controller, TEXT("DialogueWidget")));
    if (!IsValid(Dialogue) || !Dialogue->IsInViewport()) return;
    // A scene skip closes the current presentation directly. Advancing its
    // dialogue graph here would fire reply events or reopen another line.
    if (auto* Voice = Cast<UAudioComponent>(ReditusQuestNPCReflection::ReadObject(Dialogue, TEXT("Sound2D"))))
        if (IsValid(Voice)) Voice->Stop();
    Dialogue->RemoveFromParent();
    if (!IsValid(Controller)) return;
    auto* Field = FindFProperty<FObjectPropertyBase>(Controller->GetClass(), TEXT("DialogueWidget"));
    if (!Field) return;
    auto* Current = Field->GetObjectPropertyValue_InContainer(Controller);
    if (Current == Dialogue) Field->SetObjectPropertyValue_InContainer(Controller, nullptr);
    if (!IsValid(Current) || Current == Dialogue)
        RestoreDialogueGameState(*Controller);
}

void UReditusSequenceSkipSubsystem::RestoreGameplayInput()
{
    auto* Controller = PendingInputController.Get();
    PendingInputController.Reset();
    UWorld* World = GetTickableGameObjectWorld();
    if (!IsValid(Controller) || !World || World->bIsTearingDown || Controller->GetWorld() != World
        || !Controller->IsLocalController() || UGameplayStatics::GetPlayerController(World, 0) != Controller
        || IsValid(SequenceActor) || FindSequencePlayer(Controller) || !ReditusQuestSequenceGate::IsExploring(Controller)
        || UGameplayStatics::IsGamePaused(World)) return;

    const auto* Dialogue = Cast<UUserWidget>(ReditusQuestNPCReflection::ReadObject(Controller, TEXT("DialogueWidget")));
    if (IsValid(Dialogue) && Dialogue->IsInViewport() && Dialogue->IsVisible()) return;
    // Respect an input lock newly taken by the authored handoff.
    const bool bLegacyBlocked = IsLegacyInputBlocked(Controller);
    if (bLegacyBlocked && !bRestoreLegacyInput) return;
    if (bLegacyBlocked) UnblockLegacyInput(Controller);
    if (bRestoreMoveInput && Controller->IsMoveInputIgnored()) Controller->SetIgnoreMoveInput(false);
    if (bRestoreLookInput && Controller->IsLookInputIgnored()) Controller->SetIgnoreLookInput(false);

    // Restore focus after the finish graph and teardown of the old UI.
    Controller->EnableInput(Controller);
    Controller->SetInputMode(FInputModeGameOnly());
    UE_LOG(LogReditusSequenceSkip, Display, TEXT("Restored skip input: move ignored=%d, look ignored=%d, Blueprint blocked=%d."),
        Controller->IsMoveInputIgnored(), Controller->IsLookInputIgnored(), IsLegacyInputBlocked(Controller));
}

bool UReditusSequenceSkipSubsystem::BeginAttempt()
{
    HeldSeconds = 0;
    if (CanSkipActiveSequence()) { ShowHoldProgress(0); return true; }
    ShowBlockedNotice();
    return false;
}

bool UReditusSequenceSkipSubsystem::HandleKey(const FKey& Key, bool Pressed, bool Repeat)
{
    if (bSeekingChoice && Pressed) return SkipKey(Key);
    if (!SkipKey(Key))
    {
        // Preserve the regular dialogue, choice and log actions on the same press.
        if (Pressed && !Repeat && Key.IsValid() && CanSkipActiveSequence() && !HasDialogueFooter() &&
            CanCapture() && !AdvancesStory(Key, UGameplayStatics::GetPlayerController(GetTickableGameObjectWorld(), 0)))
        {
            ObserveInputDevice(Key.IsGamepadKey());
            ShowSkipPrompt();
        }
        return false;
    }
    if (!Pressed)
    {
        if (Key == EKeys::Gamepad_RightTrigger && LastTriggerValue < .2f)
            bNeedTriggerRelease = false; // Digital-only controller.
        const bool Owned = bConsumeKeyUntilRelease;
        bConsumeKeyUntilRelease = false;
        bKeyHeld = false;
        if (!bTriggerHeld && !bMouseHeld) { HeldSeconds = 0; HideHoldProgress(); }
        return Owned;
    }
    if (Repeat && bConsumeKeyUntilRelease) return true;
    if (!CanCapture()) return false;
    if (!Repeat) ObserveInputDevice(Key.IsGamepadKey());
    bConsumeKeyUntilRelease = true;
    if (Key == EKeys::Gamepad_RightTrigger && bNeedTriggerRelease) return true;
    if (HasUnansweredChoice(UGameplayStatics::GetPlayerController(GetTickableGameObjectWorld(), 0))) return true;
    if (!Repeat && Key == EKeys::Gamepad_RightTrigger && CanSkipActiveSequence() && !IsSkipPromptVisible())
    {
        // Match the analog RT path for digital-only pads. Shift is reserved
        // for the hold action. Other keys reveal the hint and pass through.
        bNeedTriggerRelease = true;
        ShowSkipPrompt();
        return true;
    }
    if (!Repeat && !bTriggerHeld) bKeyHeld = BeginAttempt();
    return true;
}

bool UReditusSequenceSkipSubsystem::HandleTrigger(float Value)
{
    if (Value > .55f && FMath::Abs(Value - LastTriggerValue) > .15f) ObserveInputDevice(true);
    LastTriggerValue = Value;
    if (Value < .2f)
    {
        const bool Owned = bTriggerHeld;
        bTriggerHeld = false;
        bNeedTriggerRelease = false;
        if (!bKeyHeld && !bMouseHeld) { HeldSeconds = 0; HideHoldProgress(); }
        return CanCapture() && Owned;
    }
    if (!CanCapture()) return false;
    if (bNeedTriggerRelease || bSeekingChoice) return Value > .2f;
    if (Value > .55f && HasUnansweredChoice(UGameplayStatics::GetPlayerController(GetTickableGameObjectWorld(), 0)))
    {
        bNeedTriggerRelease = true;
        return true;
    }
    if (Value > .55f && !bTriggerHeld)
    {
        // RT may send both a digital key and an axis event in the same frame.
        if (CanSkipActiveSequence() && !IsSkipPromptVisible())
        {
            bNeedTriggerRelease = true;
            ShowSkipPrompt();
            return true;
        }
        // Latch even for a blocked attempt so analog polling shows one notice.
        if (!bKeyHeld) BeginAttempt();
        bTriggerHeld = true;
    }
    return Value > .2f;
}

void UReditusSequenceSkipSubsystem::SetMouseHeld(bool Held)
{
    if (!Held)
    {
        bMouseHeld = false;
        if (!bKeyHeld && !bTriggerHeld) { HeldSeconds = 0; HideHoldProgress(); }
        return;
    }
    if (bSeekingChoice) return;
    ObserveInputDevice(false);
    bMouseHeld = CanCapture() && BeginAttempt();
}

void UReditusSequenceSkipSubsystem::Tick(float DeltaTime)
{
    (void)DeltaTime;
    RegisterInput();
    const double Now = FPlatformTime::Seconds();
    const double Delta = FMath::Clamp(Now - LastTime, 0.0, .25);
    LastTime = Now;
    if (NoticeWidget && !bShowingProgress)
    {
        const bool bTimedNotice = NoticeSeconds > 0;
        if (bTimedNotice) NoticeSeconds -= Delta;
        if ((bTimedNotice && NoticeSeconds <= 0) || NoticeWidget->GetWorld() != GetTickableGameObjectWorld())
        {
            NoticeWidget->RemoveFromParent();
            NoticeWidget = nullptr;
        }
    }
    if (bAutoAdvance && !IsAutoAdvanceEnabled(AutoSequence.Get()))
        SetAutoAdvance(nullptr, false);
    UWorld* World = GetTickableGameObjectWorld();
    auto* Controller = UGameplayStatics::GetPlayerController(World, 0);
    auto* CurrentActor = ControllerSequenceActor(Controller);
    if (SequenceActor && (!IsValid(SequenceActor) || SequenceActor->GetWorld() != World || !IsValid(SequencePlayer)
        || (bUsesControllerSequence && CurrentActor != SequenceActor) || (bPlaybackStarted && !HasActiveSequence())))
        ClearSequence();
    if (HasActiveSequence()) bPlaybackStarted = true;
    else if (IsValid(CurrentActor) && CurrentActor != LastUnregisteredSequence.Get()
        && FindSequencePlayer(Controller))
    {
        LastUnregisteredSequence = CurrentActor;
        UE_LOG(LogReditusSequenceSkip, Warning, TEXT("%s started without Configure Level Sequence Skipping."), *GetNameSafe(CurrentActor));
    }
    if (PendingInputController.IsValid()) RestoreGameplayInput();
    // A choice can open during the hold or via an authored play cue. Keep
    // the original replies and prevent held input from crossing the answer.
    if (HasActiveSequence() && HasUnansweredChoice(Controller))
    {
        bPlaySequenceCue = false;
        if (bSeekingChoice || IsHoldingSkip() || IsSkipPromptVisible()) StopAtChoice();
        return;
    }
    // Resuming a paused player can enqueue a delayed play or create the
    // next dialogue. Give it a complete update before seeking further.
    const bool ResumePending = bSeekingChoice && (bContinueRequested || bPlaySequenceCue);
    UpdateDialogueContinuation();
    if (ResumePending) return;
    if (!bSeekingChoice && !CanCapture())
    {
        bKeyHeld = bTriggerHeld = bMouseHeld = false;
        bNeedTriggerRelease = LastTriggerValue > .2f;
        HeldSeconds = 0;
        HideHoldProgress();
        return;
    }
    if (!bSeekingChoice)
    {
        if (!bAllowSkip || !(bKeyHeld || bTriggerHeld || bMouseHeld))
        {
            HeldSeconds = 0;
            HideHoldProgress();
            return;
        }
        HeldSeconds += Delta;
        ShowHoldProgress(FMath::Clamp(static_cast<float>(HeldSeconds), 0.f, 1.f));
        if (HeldSeconds < 1.0) return;
        bKeyHeld = bTriggerHeld = bMouseHeld = false;
        bNeedTriggerRelease = LastTriggerValue > .2f;
        HeldSeconds = 0;
        if (!CanSkipActiveSequence()) { ShowBlockedNotice(); return; }
        bSeekingChoice = true;
        NoticeSeconds = 0;
        HideHoldProgress();
        SetAutoAdvance(nullptr, false);
        CueFrames.Reset();
        auto* Sequence = SequencePlayer->GetSequence();
        CollectCinematicCues(Sequence, CueFrames);
        if (CueFrames.Num())
        {
            const auto Rate = Sequence->GetMovieScene()->GetTickResolution();
            for (auto& Frame : CueFrames)
                Frame = FFrameRate::TransformTime(Frame, Rate, SequencePlayer->GetFrameRate());
            CueFrames.Sort();
        }
    }
    if (!CanSkipActiveSequence()) { StopAtChoice(); return; }
    if (StepToNextCue(Controller)) return;
    const bool UsePlayerFinish = bUsePlayerFinish;
    const bool RestoreInputOnSkip = bRestoreInputOnSkip;
    // Take a snapshot of the original finish bindings after releasing our own
    // observer. A Stop or dialogue callback can configure the next scene.
    auto Handoff = OnSkipped;
    auto* Player = SequencePlayer;
    const TWeakObjectPtr<APlayerController> SkipController(Controller);
    const bool bRestoreNativeMove = bSequenceMayOwnMoveLock;
    const bool bRestoreNativeLook = bSequenceMayOwnLookLock;
    ClearSequence();
    auto Finished = Player->OnFinished;
    const bool bUseFinishBinding = UsePlayerFinish || Finished.Contains(Handoff);
    DismissSequenceDialogue(SkipController.Get());
    FMovieSceneSequencePlaybackParams EndPosition;
    if (IsValid(Player))
    {
        // Jump to a frame inside the playback range. Stop issues OnStop, so
        // the original finish bindings can run once after playback is stopped.
        EndPosition.Frame = FMath::Max(Player->GetStartTime().Time,
            Player->GetEndTime().Time - FFrameTime(FFrameNumber(1)));
        EndPosition.PositionType = EMovieScenePositionType::Frame;
        EndPosition.UpdateMethod = EUpdatePositionMethod::Jump;
        Player->SetPlaybackPosition(EndPosition);
        if (IsValid(Player)) Player->StopAtCurrentTime();
    }
    // Only release a movement/look lock still present after Stop. A new lock
    // taken inside the handoff can then keep its own input state.
    const bool bRestoreMove = bRestoreNativeMove && SkipController.IsValid() && SkipController->IsMoveInputIgnored();
    const bool bRestoreLook = bRestoreNativeLook && SkipController.IsValid() && SkipController->IsLookInputIgnored();
    const bool bRestoreBlueprint = IsLegacyInputBlocked(SkipController.Get());
    {
        TGuardValue<const UMovieSceneSequencePlayer*> CompletingSkip(SkippedPlayer, Player);
        if (bUseFinishBinding) Finished.Broadcast();
        else Handoff.ExecuteIfBound();
    }
    if (RestoreInputOnSkip && !IsValid(SequenceActor) && World == GetTickableGameObjectWorld() && SkipController.IsValid())
    {
        PendingInputController = SkipController;
        bRestoreLegacyInput = bRestoreBlueprint;
        bRestoreMoveInput = bRestoreMove;
        bRestoreLookInput = bRestoreLook;
    }
}

void UReditusSequenceSkipSubsystem::StopAtChoice()
{
    bSeekingChoice = false;
    bKeyHeld = bMouseHeld = bTriggerHeld = false;
    bNeedTriggerRelease = LastTriggerValue > .2f;
    HeldSeconds = 0;
    CueFrames.Reset();
    bShowingProgress = false;
    NoticeSeconds = 0;
    if (NoticeWidget) NoticeWidget->RemoveFromParent();
    NoticeWidget = nullptr;
    SetAutoAdvance(nullptr, false);
}

bool UReditusSequenceSkipSubsystem::StepToNextCue(APlayerController* Controller)
{
    // While dialogue owns the scene, its own UI can advance ordinary lines.
    // Never inject a confirm key or dismiss a reply list here.
    auto* Dialogue = Cast<UUserWidget>(ReditusQuestNPCReflection::ReadObject(Controller, TEXT("DialogueWidget")));
    if (IsValid(Dialogue) && Dialogue->IsInViewport() && Dialogue->IsVisible())
    {
        // The camp flashback has single-line title cards. Their advance is a
        // Sequencer event, so waiting for a Continue button deadlocks seeking.
        // Keep interactive scenes and any edited/branching dialogue on the
        // ordinary dialogue path, even when the next reply is still delayed.
        auto* Script = Cast<UDialogue>(ReditusQuestNPCReflection::ReadObject(Dialogue, TEXT("InDialogue")));
        if (!SequencePlayer->IsPlaying() || !IsValid(Script) || Script->Data.Num() != 2
            || HasUnansweredChoice(Controller) || !SequencePlayer->GetSequence()
            || SequencePlayer->GetSequence()->GetName() != TEXT("LS_RC2_IntroMaster")) return true;
        const auto& Card = Script->Data[1];
        if (!Card.isPlayer || Card.Links.Num() || Card.Events.Num() || Card.PlayLevelSequence) return true;
        UE_LOG(LogReditusSequenceSkip, Verbose, TEXT("Skipping narration %s"), *Script->GetName());
        ClearDialogueObservation();
        auto* World = Controller->GetWorld();
        World->GetLatentActionManager().RemoveActionsForObject(Dialogue);
        World->GetTimerManager().ClearAllTimersForObject(Dialogue);
        DismissSequenceDialogue(Controller);
        return true; // a removal callback may have changed the active sequence
    }
    if (SequencePlayer->IsPaused())
    {
        // Only resume a dialogue that was actually advanced. Other authored
        // pauses (including delayed replies) keep ownership of playback.
        return true;
    }
    const auto Current = SequencePlayer->GetCurrentTime().Time;
    const auto End = SequencePlayer->GetEndTime().Time;
    for (const auto Cue : CueFrames)
    {
        if (Cue <= Current || Cue >= End) continue;
        // Evaluation can re-enter this subsystem, start a new scene, or pause
        // for input. Re-read the player and the UI on the following tick.
        // SetPlaybackPosition evaluates immediately, outside the engine's
        // sequence tick. Finish the cue's deferred Pause/Play before a widget
        // can close or another frame can step past its dialogue.
        auto* Manager = UMovieSceneSequenceTickManager::Get(Controller);
        SequencePlayer->SetPlaybackPosition(FMovieSceneSequencePlaybackParams(Cue, EUpdatePositionMethod::Play));
        Manager->RunLatentActions();
        return true;
    }
    return false;
}

void UReditusSequenceSkipLibrary::PlayStorySequence(ALevelSequenceActor* SequenceActor, bool AllowSkip)
{
    auto* Player = IsValid(SequenceActor) ? SequenceActor->GetSequencePlayer() : nullptr;
    if (!IsValid(Player)) return;
    auto* Instance = UGameplayStatics::GetGameInstance(SequenceActor);
    auto* System = Instance ? Instance->GetSubsystem<UReditusSequenceSkipSubsystem>() : nullptr;
    if (System && !Player->IsPlaying() && !Player->IsPaused())
        System->Configure(SequenceActor, AllowSkip, {}, true);
    Player->Play();
}

bool UReditusSequenceSkipLibrary::ConfigureLevelSequenceSkipping(const UObject* WorldContextObject,
    ALevelSequenceActor* SequenceActor, FReditusSequenceSkipHandoff OnSkipped, bool AllowSkip)
{
    if (!SequenceActor)
    {
        const auto* Controller = Cast<APlayerController>(WorldContextObject);
        if (!Controller) Controller = UGameplayStatics::GetPlayerController(WorldContextObject, 0);
        SequenceActor = ControllerSequenceActor(Controller);
    }
    auto* Instance = UGameplayStatics::GetGameInstance(WorldContextObject);
    auto* System = Instance ? Instance->GetSubsystem<UReditusSequenceSkipSubsystem>() : nullptr;
    return System && System->Configure(SequenceActor, AllowSkip, OnSkipped);
}

UMovieSceneSequencePlayer* UReditusSequenceSkipSubsystem::FindSequencePlayer(APlayerController* Controller) const
{
    UWorld* World = GetTickableGameObjectWorld();
    if (!IsValid(Controller) || !Controller->IsLocalController() || Controller->GetWorld() != World)
        return nullptr;

    // An explicitly configured player also works when a future caller doesn't
    // use the JRPG controller's sequence member.
    if (auto* Actor = ControllerSequenceActor(Controller))
    {
        auto* Player = Actor->GetSequencePlayer();
        if (IsValid(Player) && (Player->IsPaused() || Player->IsPlaying()))
            return Player;
    }
    if (UGameplayStatics::GetPlayerController(World, 0) != Controller) return nullptr;
    return HasActiveSequence() ? SequencePlayer : nullptr;
}

void UReditusSequenceSkipSubsystem::ObserveDialogue(UUserWidget* Dialogue, bool PlaySequenceCue)
{
    if (!IsValid(Dialogue) || !Dialogue->IsInViewport() || !Dialogue->IsVisible()) return;
    auto* Controller = Dialogue->GetOwningPlayer();
    auto* Player = FindSequencePlayer(Controller);
    if (!Player) return;
    // The presentation owns the hint while dialogue is on screen, including
    // moving shots. Retire a temporary hint without cancelling an active hold.
    if (Player == SequencePlayer && bAllowSkip)
    {
        FooterDialogue = Dialogue;
        NoticeSeconds = 0;
        if (!bShowingProgress && NoticeWidget)
        {
            NoticeWidget->RemoveFromParent();
            NoticeWidget = nullptr;
        }
    }
    if (!Player->IsPaused() && !IsSeekingChoice()) return;
    auto* Current = Cast<UUserWidget>(ReditusQuestNPCReflection::ReadObject(Controller, TEXT("DialogueWidget")));
    if (Current != Dialogue && (IsValid(Current) && Current->IsInViewport())) return;
    if (Current != Dialogue)
    {
        if (!bUsePlayerFinish || Player != SequencePlayer) return;
        // Legacy directors may replace a widget in the same update that
        // its predecessor clears the controller's dialogue reference.
        if (bSeekingChoice && ReditusQuestNPCReflection::WriteObject(Controller, TEXT("DialogueWidget"), Dialogue))
            Dialogue->SetUserFocus(Controller);
    }

    if (ObservedDialogue.Get() != Dialogue || DialogueSequence.Get() != Player)
    {
        ClearDialogueObservation();
        ObservedDialogue = Dialogue;
        DialogueController = Controller;
        DialogueSequence = Player;
        // The last voiced reply can close via the Blueprint's timer without
        // calling the presentation again. Keep this binding beyond widget removal.
        ReditusQuestNPCReflection::BindDialogueRemoved(Dialogue, this, true);
    }
    // ToNpcReply already played this cue when it hid the dialogue for the
    // camera move. PauseSequence then reveals the SAME node for the player to
    // read. Only supply the fallback for a player the Blueprint doesn't drive.
    bPlaySequenceCue = PlaySequenceCue;
    if (PlaySequenceCue)
    {
        UObject* Battle = ReditusQuestNPCReflection::ReadObject(Controller, TEXT("battleController"));
        if (ReditusQuestNPCReflection::ReadObject(Battle, TEXT("CurrentLevelSequence")) == Player &&
            ReditusQuestNPCReflection::ReadObject(Battle, TEXT("Active Dialogue")) == Dialogue)
            bPlaySequenceCue = false;
    }
}

void UReditusSequenceSkipSubsystem::DialogueContinueRequested(UUserWidget* Dialogue)
{
    if (ObservedDialogue.Get() != Dialogue) ObserveDialogue(Dialogue, false);
    if (IsValid(Dialogue) && ObservedDialogue.Get() == Dialogue) bContinueRequested = true;
}

void UReditusSequenceSkipSubsystem::HandleDialogueRemoved()
{
    bContinueRequested = true;
}

void UReditusSequenceSkipSubsystem::HandleDialogueRemovedWithResult(uint8 RecruitmentEvents)
{
    (void)RecruitmentEvents;
    HandleDialogueRemoved();
}

void UReditusSequenceSkipSubsystem::ClearDialogueObservation()
{
    if (auto* Dialogue = ObservedDialogue.Get())
        ReditusQuestNPCReflection::BindDialogueRemoved(Dialogue, this, false);
    ObservedDialogue.Reset();
    DialogueController.Reset();
    DialogueSequence.Reset();
    bContinueRequested = false;
    bPlaySequenceCue = false;
}

void UReditusSequenceSkipSubsystem::UpdateDialogueContinuation()
{
    auto* Player = DialogueSequence.Get();
    auto* Controller = DialogueController.Get();
    if (!Player || !Player->IsPaused() || FindSequencePlayer(Controller) != Player)
    {
        if (ObservedDialogue.IsValid() || bContinueRequested || bPlaySequenceCue) ClearDialogueObservation();
        return;
    }
    auto* Dialogue = ObservedDialogue.Get();
    auto* Current = Cast<UUserWidget>(ReditusQuestNPCReflection::ReadObject(Controller, TEXT("DialogueWidget")));
    if (IsValid(Current) && Current != Dialogue && Current->IsInViewport())
    {
        ClearDialogueObservation();
        return;
    }
    const bool Visible = IsValid(Dialogue) && Dialogue->IsInViewport() && Dialogue->IsVisible();
    // Let the original graph choose/display its next line first. A different
    // visible line can still be speaking or waiting for a response.
    if (Visible && !bPlaySequenceCue) return;
    if (IsHoldingSkip()) return;
    const bool Continue = bContinueRequested || (Visible && bPlaySequenceCue);
    const bool HideForPlayCue = Visible && bPlaySequenceCue;
    ClearDialogueObservation();
    if (!Continue) return;

    if (HideForPlayCue)
    {
        // Match ToNpcReply's authored play cue for the exploration player.
        if (auto* Blocked = FindFProperty<FBoolProperty>(Dialogue->GetClass(), TEXT("isUIInputBlocked")))
            Blocked->SetPropertyValue_InContainer(Dialogue, true);
        Dialogue->SetVisibility(ESlateVisibility::Hidden);
    }
    Player->Play();
}
