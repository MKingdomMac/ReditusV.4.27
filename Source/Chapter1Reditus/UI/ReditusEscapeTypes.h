#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "ReditusEscapeTypes.generated.h"

UENUM(BlueprintType)
enum class EReditusEscapePhase : uint8 { Idle, Queued, AwaitHold, Holding, Direction, Succeeded, Failed };

UENUM(BlueprintType)
enum class EReditusEscapeDirection : uint8 { Up, Right, Down, Left };

/** One shared escape challenge. Values are copied when Run is committed. */
USTRUCT(BlueprintType)
struct CHAPTER1REDITUS_API FReditusEscapeSettings
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Escape") bool bEnabled = true;
    /** Real seconds to cross the entire bar; independent of battle speed. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timing", meta=(ClampMin="0.25")) float BarFillSeconds = 2.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timing", meta=(ClampMin="0.1")) float HoldStartTimeoutSeconds = 3.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timing", meta=(ClampMin="1", ClampMax="80")) float SuccessZonePercent = 18.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timing", meta=(ClampMin="0", ClampMax="100")) float MinimumZoneStartPercent = 20.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timing", meta=(ClampMin="0", ClampMax="100")) float MaximumZoneStartPercent = 70.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timing", meta=(ClampMin="0.1")) float DirectionResponseSeconds = 0.85f;
    /** Battle seconds: affected by the normal battle speed, paused by game pause. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Penalty", meta=(ClampMin="0")) float FailurePenaltySeconds = 10.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input") FKey KeyboardHoldKey = EKeys::SpaceBar;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input") FKey GamepadHoldKey = EKeys::Gamepad_FaceButton_Bottom;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input") FKey KeyboardUpKey = EKeys::W;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input") FKey KeyboardRightKey = EKeys::D;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input") FKey KeyboardDownKey = EKeys::S;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input") FKey KeyboardLeftKey = EKeys::A;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input", meta=(ClampMin="0.1", ClampMax="1")) float StickTriggerThreshold = 0.65f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input", meta=(ClampMin="0", ClampMax="0.9")) float StickNeutralThreshold = 0.25f;
    /** Reject diagonal ambiguity until one axis leads by this amount. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input", meta=(ClampMin="0", ClampMax="0.5")) float StickCardinalDominance = 0.15f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation", meta=(ClampMin="0.04")) float PromptFlashSeconds = 0.12f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation", meta=(ClampMin="0", ClampMax="1")) float PromptDimOpacity = 0.3f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation", meta=(ClampMin="300", ClampMax="1000")) float PanelWidth = 660.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation", meta=(ClampMin="0.2", ClampMax="0.65")) float ScreenVerticalAnchor = 0.42f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation", meta=(ClampMin="16", ClampMax="80")) float BarHeight = 32.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation", meta=(ClampMin="20", ClampMax="64")) int32 PromptFontSize = 38;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation") FLinearColor SuccessZoneColor = FLinearColor(0.95f,0.66f,0.12f,1.f);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation") FLinearColor RunnerColor = FLinearColor(0.05f,0.45f,1.f,1.f);
    /** Runner height relative to the timing bar; width keeps its pixel-art proportions. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation", meta=(ClampMin="0.75", ClampMax="2")) float RunnerScale = 1.4f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation", meta=(ClampMin="2", ClampMax="24")) float RunnerFramesPerSecond = 10.f;
};

USTRUCT(BlueprintType)
struct CHAPTER1REDITUS_API FReditusEscapeView
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Escape") EReditusEscapePhase Phase = EReditusEscapePhase::Idle;
    UPROPERTY(BlueprintReadOnly, Category="Escape") float Progress = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Escape") float ZoneStart = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Escape") float ZoneEnd = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Escape") EReditusEscapeDirection Direction = EReditusEscapeDirection::Up;
    UPROPERTY(BlueprintReadOnly, Category="Escape") float ResponseRemaining = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Escape") float RecoveryRemaining = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Escape") float PromptOpacity = 1.f;
};

/** Timing rules shared by keyboard/controller. No world, inventory, or action side effects. */
struct FReditusEscapeChallenge
{
    FReditusEscapeSettings Settings;
    FReditusEscapeView View;
    float Elapsed = 0.f;

    static float FiniteClamp(float Value, float Low, float High, float Fallback)
    { return FMath::IsFinite(Value) ? FMath::Clamp(Value,Low,High) : Fallback; }

    void Queue(const FReditusEscapeSettings& In)
    {
        Settings=In;
        Settings.BarFillSeconds=FiniteClamp(In.BarFillSeconds,0.25f,30.f,2.f);
        Settings.HoldStartTimeoutSeconds=FiniteClamp(In.HoldStartTimeoutSeconds,0.1f,30.f,3.f);
        Settings.SuccessZonePercent=FiniteClamp(In.SuccessZonePercent,1.f,80.f,18.f);
        Settings.DirectionResponseSeconds=FiniteClamp(In.DirectionResponseSeconds,0.1f,10.f,0.85f);
        Settings.FailurePenaltySeconds=FiniteClamp(In.FailurePenaltySeconds,0.f,300.f,10.f);
        Settings.StickTriggerThreshold=FiniteClamp(In.StickTriggerThreshold,0.1f,1.f,0.65f);
        Settings.StickNeutralThreshold=FiniteClamp(In.StickNeutralThreshold,0.f,Settings.StickTriggerThreshold-0.05f,0.05f);
        Settings.StickCardinalDominance=FiniteClamp(In.StickCardinalDominance,0.f,0.5f,0.15f);
        Settings.PromptFlashSeconds=FiniteClamp(In.PromptFlashSeconds,0.04f,2.f,0.12f);
        Settings.PromptDimOpacity=FiniteClamp(In.PromptDimOpacity,0.f,1.f,0.3f);
        View=FReditusEscapeView(); View.Phase=EReditusEscapePhase::Queued; Elapsed=0.f;
    }
    void Begin(float RandomFraction, EReditusEscapeDirection Direction)
    {
        if (View.Phase!=EReditusEscapePhase::Queued) return;
        const float Width=Settings.SuccessZonePercent/100.f;
        const float Low=FiniteClamp(Settings.MinimumZoneStartPercent/100.f,0.f,1.f-Width,0.2f);
        const float High=FiniteClamp(Settings.MaximumZoneStartPercent/100.f,Low,1.f-Width,Low);
        View.ZoneStart=FMath::Lerp(Low,High,FMath::Clamp(RandomFraction,0.f,1.f));
        View.ZoneEnd=View.ZoneStart+Width;
        View.Direction=Direction;
        View.Phase=EReditusEscapePhase::AwaitHold; Elapsed=0.f;
    }
    bool IsBusy() const
    { return View.Phase==EReditusEscapePhase::Queued || View.Phase==EReditusEscapePhase::AwaitHold || View.Phase==EReditusEscapePhase::Holding || View.Phase==EReditusEscapePhase::Direction; }
    void Press()
    { if (View.Phase==EReditusEscapePhase::AwaitHold) { View.Phase=EReditusEscapePhase::Holding; Elapsed=0.f; } }
    void Release()
    {
        if (View.Phase!=EReditusEscapePhase::Holding) return;
        if (View.Progress<View.ZoneStart || View.Progress>View.ZoneEnd) { Fail(); return; }
        View.Phase=EReditusEscapePhase::Direction; Elapsed=0.f;
        View.ResponseRemaining=Settings.DirectionResponseSeconds;
    }
    void Choose(EReditusEscapeDirection Direction)
    { if (View.Phase==EReditusEscapePhase::Direction) View.Phase=Direction==View.Direction ? EReditusEscapePhase::Succeeded : EReditusEscapePhase::Failed; }
    void Fail() { if (IsBusy()) View.Phase=EReditusEscapePhase::Failed; }
    void Tick(float RealSeconds)
    {
        if (!IsBusy() || View.Phase==EReditusEscapePhase::Queued) return;
        Elapsed+=FMath::Max(0.f,RealSeconds);
        if (View.Phase==EReditusEscapePhase::AwaitHold && Elapsed>=Settings.HoldStartTimeoutSeconds) Fail();
        else if (View.Phase==EReditusEscapePhase::Holding)
        {
            View.Progress=FMath::Clamp(Elapsed/Settings.BarFillSeconds,0.f,1.f);
            if (Elapsed>=Settings.BarFillSeconds) Fail();
        }
        else if (View.Phase==EReditusEscapePhase::Direction)
        {
            View.ResponseRemaining=FMath::Max(0.f,Settings.DirectionResponseSeconds-Elapsed);
            View.PromptOpacity=(static_cast<int32>(Elapsed/Settings.PromptFlashSeconds)%2) ? Settings.PromptDimOpacity : 1.f;
            if (View.ResponseRemaining<=0.f) Fail();
        }
    }
};
