#include "ReditusBattleHUDPresenterComponent.h"
#include "ReditusBattleHUDWidget.h"
#include "../ATB/ReditusATBComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "UObject/UnrealType.h"

namespace
{
    UObject* EscapeObject(UObject* Object, FName Name)
    {
        const auto* Field=IsValid(Object) ? FindFProperty<FObjectPropertyBase>(Object->GetClass(),Name) : nullptr;
        return Field ? Field->GetObjectPropertyValue_InContainer(Object) : nullptr;
    }
    bool EscapeFlag(UObject* Object, FName Name)
    {
        const auto* Field=IsValid(Object) ? FindFProperty<FBoolProperty>(Object->GetClass(),Name) : nullptr;
        return Field && Field->GetPropertyValue_InContainer(Object);
    }
    UReditusATBComponent* EscapeClock(const UActorComponent* Component)
    { return IsValid(Component->GetOwner()) ? Component->GetOwner()->FindComponentByClass<UReditusATBComponent>() : nullptr; }
    bool IsStickDigital(FKey Key)
    { return Key==EKeys::Gamepad_LeftStick_Up || Key==EKeys::Gamepad_LeftStick_Right || Key==EKeys::Gamepad_LeftStick_Down || Key==EKeys::Gamepad_LeftStick_Left; }
}

FReditusEscapeView UReditusBattleHUDPresenterComponent::GetEscapeView() const
{
    FReditusEscapeView View=EscapeChallenge.View;
    if (const auto* Clock=EscapeClock(this)) View.RecoveryRemaining=Clock->GetEscapeRecoveryRemaining();
    return View;
}

bool UReditusBattleHUDPresenterComponent::IsEscapeInputLocked() const
{ return EscapeChallenge.IsBusy() || GetEscapeView().RecoveryRemaining>0.f; }

bool UReditusBattleHUDPresenterComponent::IsRunBlocked() const
{
    APlayerController* Controller=Player ? Player : UGameplayStatics::GetPlayerController(this,0);
    if (EscapeFlag(Controller,TEXT("Can'tFlee"))) return true;

    // Dynamic encounters are shared. StartBattle replaces this value on each
    // entry, before the roaming NPC disappears. Other battles have no override.
    UObject* Encounter=EscapeObject(GetOwner(),TEXT("currentBattle"));
    const auto* Allow=IsValid(Encounter) ? FindFProperty<FBoolProperty>(Encounter->GetClass(),TEXT("CanPlayerFlee")) : nullptr;
    return Allow && !Allow->GetPropertyValue_InContainer(Encounter);
}

bool UReditusBattleHUDPresenterComponent::StartEscapeAttempt(AActor* Unit)
{
    auto* Clock=EscapeClock(this);
    AActor* Encounter=Cast<AActor>(EscapeObject(GetOwner(),TEXT("currentBattle")));
    UFunction* Flee=IsValid(Encounter) ? Encounter->FindFunction(TEXT("Flee")) : nullptr;
    if (!EscapeSettings.bEnabled || !IsValid(HUD) || IsEscapeInputLocked() || !Clock ||
        !Clock->CanIssueCommands(Unit) || !Flee || Flee->NumParms!=0 ||
        IsRunBlocked() || IsTrainingBattle() || EscapeFlag(GetOwner(),TEXT("isBattleOver")))
    {
        LastRouteStatus=TEXT("Escape unavailable: encounter rule, unit readiness, or active recovery.");
        return false;
    }
    // Run owns input only once it can take the lane. A queued Run used to
    // swallow attack/block input while an earlier enemy animation still ran.
    if (Clock->IsActionLaneBusy())
    {
        LastRouteStatus=TEXT("Wait for the current action to finish before running.");
        HUD->ShowBattleNotice(FText::FromString(LastRouteStatus),1.5f);
        return true; // Handled notice; never fall through to the legacy Flee command.
    }
    FReditusATBAction Action;
    Action.Unit=Unit; Action.Kind=EReditusATBActionKind::Custom; Action.ActionID=TEXT("Reditus.RunEscape");
    int32 Token=INDEX_NONE;
    if (!Clock->SubmitAction(Action,Token,0.f)) return false;
    EscapeChallenge.Queue(EscapeSettings);
    EscapeOwner=Unit; EscapeEncounter=Encounter; EscapeActionToken=Token; EscapeHeldKey=FKey();
    ClearNativeMenu(); ClearATBListTargeting(); ClearEnemyMenuSlowdown();
    LastRouteStatus=TEXT("Run committed; waiting for the action lane.");
    PublishEscapeView();
    return true;
}

bool UReditusBattleHUDPresenterComponent::BeginEscapeExecution(AActor* Unit, int32 ActionToken)
{
    auto* Clock=EscapeClock(this);
    if (!Clock || !IsValid(HUD) || EscapeOwner.Get()!=Unit || EscapeActionToken!=ActionToken ||
        EscapeChallenge.View.Phase!=EReditusEscapePhase::Queued || !Clock->HoldEscapeChallenge(ActionToken)) return false;
    EscapeChallenge.Begin(FMath::FRand(),static_cast<EReditusEscapeDirection>(FMath::RandHelper(4)));
    bEscapeStickArmed=FMath::Max(FMath::Abs(EscapeStickX),FMath::Abs(EscapeStickY))<=EscapeChallenge.Settings.StickNeutralThreshold;
    HUD->CloseListMenu(); HUD->SetTargetSelectionActive(false); HUD->SetAlternateCommands(false);
    LastRouteStatus=TEXT("Escape bar active: hold and release inside the highlighted zone.");
    PublishEscapeView();
    return true;
}

void UReditusBattleHUDPresenterComponent::PublishEscapeView()
{
    if (IsValid(HUD)) HUD->SetEscapeView(GetEscapeView(),EscapeChallenge.Settings);
}

void UReditusBattleHUDPresenterComponent::TickEscape()
{
    auto* Clock=EscapeClock(this);
    if (EscapeChallenge.IsBusy())
    {
        FReditusATBAction Action;
        if (!Clock || !Clock->IsATBRunning() || !IsValid(EscapeOwner.Get()) || IsRunBlocked() ||
            EscapeObject(GetOwner(),TEXT("currentBattle"))!=EscapeEncounter.Get() ||
            !Clock->GetPendingAction(EscapeOwner.Get(),Action) || Action.ActionToken!=EscapeActionToken)
        {
            CancelEscapeAttempt();
            return;
        }
        if (IsValid(HUD) && HUD->HasGameInputFocus(true) && !Clock->bPaused && !UGameplayStatics::IsGamePaused(this))
        {
            if (EscapeChallenge.View.Phase==EReditusEscapePhase::Holding && !EscapeKeysDown.Contains(EscapeHeldKey)) EscapeChallenge.Fail();
            // Real frame delta, not time-dilated battle seconds. A focus loss pauses the challenge.
            EscapeChallenge.Tick(static_cast<float>(FMath::Clamp(FApp::GetDeltaTime(),0.0,0.1)));
            ResolveEscapeResult();
        }
    }
    PublishEscapeView();
}

void UReditusBattleHUDPresenterComponent::ResolveEscapeResult()
{
    const bool bSuccess=EscapeChallenge.View.Phase==EReditusEscapePhase::Succeeded;
    if ((!bSuccess && EscapeChallenge.View.Phase!=EReditusEscapePhase::Failed) || EscapeActionToken==INDEX_NONE) return;
    auto* Clock=EscapeClock(this);
    const int32 Token=EscapeActionToken;
    AActor* Encounter=EscapeEncounter.Get();
    EscapeActionToken=INDEX_NONE; EscapeOwner.Reset(); EscapeEncounter.Reset(); EscapeHeldKey=FKey();
    if (!Clock) return;
    Clock->ReleaseEscapeChallenge(Token);
    UFunction* Flee=bSuccess && IsValid(Encounter) && !IsRunBlocked() ? Encounter->FindFunction(TEXT("Flee")) : nullptr;
    const bool bCanFlee=Flee && Flee->NumParms==0;
    if (!bCanFlee)
    {
        EscapeChallenge.View.Phase=EReditusEscapePhase::Failed;
        Clock->BeginEscapeRecovery(EscapeChallenge.Settings.FailurePenaltySeconds);
    }
    // Both outcomes acknowledge the exact custom action once. Failure never enters the
    // old info-dialogue callback that could leave the runner waiting indefinitely.
    Clock->CompleteAction(Token);
    LastRouteStatus=bCanFlee ? TEXT("Escape succeeded: returning the party to exploration.") : TEXT("Escape failed: party recovery active; enemies continue.");
    PublishEscapeView();
    if (bCanFlee) Encounter->ProcessEvent(Flee,nullptr); // Existing Fled result and exit/roster cleanup.
}

void UReditusBattleHUDPresenterComponent::CancelEscapeAttempt()
{
    if (auto* Clock=EscapeClock(this))
    {
        Clock->ReleaseEscapeChallenge(EscapeActionToken);
        if (EscapeActionToken!=INDEX_NONE)
        {
            if (Clock->GetUnitState(EscapeOwner.Get()).Phase==EReditusATBPhase::Executing) Clock->CompleteAction(EscapeActionToken);
            else Clock->CancelPendingAction(EscapeOwner.Get());
        }
    }
    EscapeActionToken=INDEX_NONE; EscapeOwner.Reset(); EscapeEncounter.Reset(); EscapeHeldKey=FKey();
    EscapeChallenge=FReditusEscapeChallenge();
    EscapeKeysDown.Reset(); EscapeStickX=0.f; EscapeStickY=0.f; bEscapeStickArmed=false;
    PublishEscapeView();
}

bool UReditusBattleHUDPresenterComponent::HandleEscapeButton(FKey Key, bool bPressed, bool bRepeat)
{
    const bool bWasDown=EscapeKeysDown.Contains(Key);
    if (bPressed) EscapeKeysDown.Add(Key); else EscapeKeysDown.Remove(Key);
    const bool bOwned=EscapeChallenge.IsBusy();
    if (!bOwned) return false;
    // Leave pause and speed controls available. All other battle keys belong to this challenge.
    if (Key==EKeys::Escape || Key==EKeys::Gamepad_Special_Right || Key==EKeys::LeftControl) return false;
    const auto& Settings=EscapeChallenge.Settings;
    if (IsStickDigital(Key)) return true; // Analog cardinal edges are authoritative.
    if (Key==Settings.KeyboardHoldKey || Key==Settings.GamepadHoldKey)
    {
        if (bPressed && !bRepeat && !bWasDown && EscapeChallenge.View.Phase==EReditusEscapePhase::AwaitHold)
        { EscapeHeldKey=Key; EscapeChallenge.Press(); }
        else if (!bPressed && EscapeHeldKey==Key)
        {
            EscapeChallenge.Release(); EscapeHeldKey=FKey();
            bEscapeStickArmed=FMath::Max(FMath::Abs(EscapeStickX),FMath::Abs(EscapeStickY))<=Settings.StickNeutralThreshold;
        }
    }
    else if (bPressed && !bRepeat && !bWasDown && EscapeChallenge.View.Phase==EReditusEscapePhase::Direction)
    {
        if (Key==Settings.KeyboardUpKey) EscapeChallenge.Choose(EReditusEscapeDirection::Up);
        else if (Key==Settings.KeyboardRightKey) EscapeChallenge.Choose(EReditusEscapeDirection::Right);
        else if (Key==Settings.KeyboardDownKey) EscapeChallenge.Choose(EReditusEscapeDirection::Down);
        else if (Key==Settings.KeyboardLeftKey) EscapeChallenge.Choose(EReditusEscapeDirection::Left);
    }
    ResolveEscapeResult(); PublishEscapeView();
    return true;
}

bool UReditusBattleHUDPresenterComponent::HandleEscapeAxis(FKey Key, float Value)
{
    if (Key==EKeys::Gamepad_LeftX) EscapeStickX=FMath::Clamp(Value,-1.f,1.f);
    else if (Key==EKeys::Gamepad_LeftY) EscapeStickY=FMath::Clamp(Value,-1.f,1.f);
    else return EscapeChallenge.IsBusy();
    if (!EscapeChallenge.IsBusy()) return false;
    const auto& Settings=EscapeChallenge.Settings;
    const float X=FMath::Abs(EscapeStickX), Y=FMath::Abs(EscapeStickY);
    if (FMath::Max(X,Y)<=Settings.StickNeutralThreshold) bEscapeStickArmed=true;
    if (EscapeChallenge.View.Phase==EReditusEscapePhase::Direction && bEscapeStickArmed &&
        FMath::Max(X,Y)>=Settings.StickTriggerThreshold && FMath::Abs(X-Y)>=Settings.StickCardinalDominance)
    {
        bEscapeStickArmed=false;
        EscapeChallenge.Choose(X>Y ? (EscapeStickX>0.f ? EReditusEscapeDirection::Right : EReditusEscapeDirection::Left) :
            (EscapeStickY>0.f ? EReditusEscapeDirection::Up : EReditusEscapeDirection::Down));
        ResolveEscapeResult(); PublishEscapeView();
    }
    return true;
}
