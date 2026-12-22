#include "ReditusTutorialPrivate.h"

#include "../ATB/ReditusATBComponent.h"
#include "ReditusBattleHUDPresenterComponent.h"
#include "ReditusBattleHUDWidget.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SaveGame.h"
#include "Kismet/GameplayStatics.h"
#include "Layout/WidgetPath.h"
#include "Pixel2DAnimInstance.h"
#include "Pixel2DComponent.h"
#include "UObject/UnrealType.h"

DEFINE_LOG_CATEGORY_STATIC(LogReditusCaeserBonus, Log, All);

namespace ReditusCaeserBonus
{
    UObject* ReadObject(const UObject* Owner, FName Name)
    {
        const auto* Field = IsValid(Owner) ? FindFProperty<FObjectPropertyBase>(Owner->GetClass(), Name) : nullptr;
        return Field ? Field->GetObjectPropertyValue_InContainer(Owner) : nullptr;
    }

    bool ReadFlag(const UObject& Owner, FName Name)
    {
        const auto* Field = FindFProperty<FBoolProperty>(Owner.GetClass(), Name);
        return Field && Field->GetPropertyValue_InContainer(&Owner);
    }

    bool IsAlive(const AActor* Unit)
    {
        const auto* HP = IsValid(Unit) ? FindFProperty<FIntProperty>(Unit->GetClass(), TEXT("currentHP")) : nullptr;
        return HP && HP->GetPropertyValue_InContainer(Unit) > 0;
    }

    bool IsCaeser(const AActor& Unit)
    {
        const auto* ID = FindFProperty<FNameProperty>(Unit.GetClass(), TEXT("CharacterID"));
        if (ID && !ID->GetPropertyValue_InContainer(&Unit).IsNone())
        {
            return ID->GetPropertyValue_InContainer(&Unit) == TEXT("Caeser");
        }
        for (const UClass* Type = Unit.GetClass(); Type; Type = Type->GetSuperClass())
        {
            if (Type->GetFName() == TEXT("BP_CaeserPlayerUnit_C")) return true;
        }
        return false;
    }

    bool HasBonusAnimation(const AActor& Unit)
    {
        const auto* Sprite = Unit.FindComponentByClass<UPixel2DComponent>();
        const auto* Instance = Sprite ? Sprite->AnimScriptInstance : nullptr;
        return IsValid(Instance) && Instance->FindFunction(TEXT("ReditusCaeserBonusImpact"));
    }

    struct FAttack
    {
        AActor* Controller = nullptr;
        AActor* Target = nullptr;
        int32 Token = INDEX_NONE;
    };

    FAttack ReadAttack(AActor& Unit)
    {
        auto* Controller = Cast<AActor>(ReadObject(&Unit, TEXT("battleController")));
        if (!IsAlive(&Unit) || !IsValid(Controller) || !IsValid(ReadObject(Controller, TEXT("currentBattle"))) ||
            ReadObject(Controller, TEXT("currentAttackingUnit")) != &Unit)
        {
            return {};
        }
        auto* Target = Cast<AActor>(ReadObject(Controller, TEXT("currentTargetUnit")));
        const auto* Clock = Controller->FindComponentByClass<UReditusATBComponent>();
        if (!Clock || !Clock->IsATBRunning()) return {Controller, Target};

        FReditusATBAction Pending;
        if (Clock->GetUnitState(&Unit).Phase != EReditusATBPhase::Executing ||
            !Clock->GetPendingAction(&Unit, Pending) || Pending.Kind != EReditusATBActionKind::Attack ||
            (IsValid(Target) && !Pending.Targets.Contains(Target)))
        {
            return {};
        }
        return {Controller, Target, Pending.ActionToken};
    }
}

bool UReditusMovementPromptSubsystem::HasCompletedLesson(const UWorld& World, EReditusTutorialLesson Lesson) const
{
    const auto* Save = ReditusMovementPrompt::FindStorySave(World);
    const auto* Saved = ReditusMovementPrompt::FindTutorialCompletionFlag(Save, Lesson);
    const auto& Entry = Completions[static_cast<uint8>(Lesson)];
    return (Saved && Saved->GetPropertyValue_InContainer(Save)) ||
        (Entry.bHadSave ? Entry.Save.IsValid() && Entry.Save.Get() == Save : Entry.World.Get() == &World);
}

void UReditusMovementPromptSubsystem::ShowCaeserBonusPrompt(AActor& Attacker, APlayerController& Player, const FText& Prompt)
{
    using namespace ReditusCaeserBonus;
    UWorld* World = Attacker.GetWorld();
    if (!World || AreTutorialsSuppressed() || !IsCaeser(Attacker) || !HasBonusAnimation(Attacker) || UGameplayStatics::IsGamePaused(World) ||
        CaeserBonusPrompt || TutorialDialogue || bShowingBlockPrompt || IsGuidedInputLocked() ||
        HasCompletedLesson(*World, EReditusTutorialLesson::CaeserBonusAttack))
    {
        return;
    }
    const FAttack Action = ReadAttack(Attacker);
    if (!Action.Controller || !IsAlive(Action.Target)) return;
    auto* HUD = ReditusMovementPrompt::FindLiveBattleHUD(*Action.Controller, Player);
    RegisterInputObserver();
    if (!HUD || !InputObserver.IsValid()) return;

    CaeserBonusPrompt = CreateWidget<UReditusMovementPromptWidget>(&Player);
    if (!IsValid(CaeserBonusPrompt)) return;
    BonusAttacker = &Attacker;
    BonusController = Action.Controller;
    BonusTarget = Action.Target;
    BonusActionToken = Action.Token;
    BonusHUD = HUD;
    CaeserBonusCaption = Prompt.IsEmpty() ?
        NSLOCTEXT("ReditusBattleTutorial", "CaeserBonusPrompt", "Press for a bonus attack") : Prompt;
    PreviousBonusFocus = FSlateApplication::Get().GetUserFocusedWidget(GetLocalPlayer()->GetControllerId());
    RefreshCaeserBonusGlyph();
    if (!CaeserBonusPrompt->AddToPlayerScreen(65) || !UGameplayStatics::SetGamePaused(World, true))
    {
        ResetCaeserBonusAttack(false);
        return;
    }
    BonusPauseWorld = World;
    bTeachingBonusAttack = true;
    // An early press must not exhaust the single opportunity in this lesson.
    if (const auto* Count = FindFProperty<FIntProperty>(Attacker.GetClass(), TEXT("TimedAttackPressCount")))
    {
        Count->SetPropertyValue_InContainer(&Attacker, 0);
    }
    CaeserBonusPrompt->SetUserFocus(&Player);
    UE_LOG(LogReditusCaeserBonus, Log, TEXT("Caeser bonus tutorial holding the open timed attack window."));
}

void UReditusMovementPromptSubsystem::RefreshCaeserBonusGlyph()
{
    const auto* HUD = BonusHUD.Get();
    if (!IsValid(CaeserBonusPrompt) || !HUD) return;
    const bool bGamepad = bHasObservedDevice ? bLastInputWasGamepad : HUD->GetInputDevice() == EReditusHUDInputDevice::Xbox;
    const FKey Binding = ReditusMovementPrompt::BlockKey(*HUD, bGamepad);
    if (DisplayedBonusKey == Binding) return;
    DisplayedBonusKey = Binding;
    // The compact guided prompt displays the key. Only the actual timed input accepts it.
    CaeserBonusPrompt->SetGuidedPrompt(CaeserBonusCaption, HUD->GlyphTextures.FindRef(Binding.GetFName()),
        ReditusMovementPrompt::BindingCaption(Binding), false);
}

bool UReditusMovementPromptSubsystem::HandleCaeserBonusKey(const FKey& Key, bool bPressed, bool bRepeat)
{
    if (!bPressed)
    {
        const bool bWasHeld = BonusHeldKeys.Remove(Key) > 0;
        return bWasHeld || IsValid(CaeserBonusPrompt);
    }
    if (!IsValid(CaeserBonusPrompt)) return BonusHeldKeys.Contains(Key);
    if (bRepeat || BonusHeldKeys.Contains(Key)) return true;
    BonusHeldKeys.Add(Key);

    auto* HUD = BonusHUD.Get();
    auto* Controller = BonusController.Get();
    if (HUD && Controller && Key == ReditusMovementPrompt::BlockKey(*HUD, Key.IsGamepadKey()))
    {
        HUD->ObserveKey(Key);
        if (auto* Presenter = Controller->FindComponentByClass<UReditusBattleHUDPresenterComponent>())
        {
            Presenter->ForwardGameplayInput(HUD->InputActions.TimedAttack, Key);
        }
    }
    return true;
}

void UReditusMovementPromptSubsystem::ReleaseCaeserBonusPrompt()
{
    if (IsValid(CaeserBonusPrompt))
    {
        CaeserBonusPrompt->RemoveFromParent();
        CaeserBonusPrompt = nullptr;
        if (auto* HUD = BonusHUD.Get())
        {
            if (auto* Player = HUD->GetOwningPlayer())
            {
                const auto Previous = PreviousBonusFocus.Pin();
                FWidgetPath PreviousPath;
                if (Previous.IsValid() && FSlateApplication::IsInitialized() &&
                    FSlateApplication::Get().GeneratePathToWidgetUnchecked(Previous.ToSharedRef(), PreviousPath, EVisibility::All))
                {
                    FSlateApplication::Get().SetUserFocus(GetLocalPlayer()->GetControllerId(), Previous.ToSharedRef(), EFocusCause::SetDirectly);
                }
                else if (HUD->IsInViewport()) HUD->SetUserFocus(Player);
            }
        }
    }
    PreviousBonusFocus.Reset();
    DisplayedBonusKey = FKey();
    if (auto* World = BonusPauseWorld.Get())
    {
        BonusPauseWorld.Reset();
        UGameplayStatics::SetGamePaused(World, false);
    }
}

void UReditusMovementPromptSubsystem::LatchCaeserBonusAttack(AActor& Attacker)
{
    using namespace ReditusCaeserBonus;
    const FAttack Action = ReadAttack(Attacker);
    if (!Action.Controller || !IsValid(Action.Target) || !HasBonusAnimation(Attacker) ||
        !ReadFlag(Attacker, TEXT("TimedAttackOpportunity")) || BonusDeadline > 0.f)
    {
        return;
    }
    const auto* Bonus = FindFProperty<FBoolProperty>(Attacker.GetClass(), TEXT("BonusAttack"));
    if (!Bonus) return;
    BonusAttacker = &Attacker;
    BonusController = Action.Controller;
    BonusTarget = Action.Target;
    BonusActionToken = Action.Token;
    BonusDeadline = Attacker.GetWorld()->GetTimeSeconds() + 6.f;
    Bonus->SetPropertyValue_InContainer(&Attacker, true);
    ReleaseCaeserBonusPrompt();
    UE_LOG(LogReditusCaeserBonus, Log, TEXT("Caeser accepted a timed follow-up for action %d."), BonusActionToken);
}

bool UReditusMovementPromptSubsystem::ConsumeCaeserBonusImpact(AActor& Attacker)
{
    using namespace ReditusCaeserBonus;
    if (BonusDeadline <= 0.f || BonusAttacker.Get() != &Attacker || bBonusImpactPlayed) return false;
    const FAttack Action = ReadAttack(Attacker);
    if (Action.Controller != BonusController.Get() || Action.Token != BonusActionToken) return false;
    bBonusImpactPlayed = true;
    if (bTeachingBonusAttack)
    {
        RecordTutorialCompletion(*Attacker.GetWorld(), EReditusTutorialLesson::CaeserBonusAttack);
        UE_LOG(LogReditusCaeserBonus, Log, TEXT("Caeser bonus lesson completed at the follow-up impact notify."));
    }
    return Action.Target == BonusTarget.Get() && IsAlive(Action.Target);
}

void UReditusMovementPromptSubsystem::FinishCaeserBonusAttack(AActor& Attacker)
{
    if (BonusAttacker.Get() == &Attacker && BonusDeadline > 0.f)
    {
        const auto Action = ReditusCaeserBonus::ReadAttack(Attacker);
        ResetCaeserBonusAttack(Action.Controller == BonusController.Get() && Action.Token == BonusActionToken);
    }
}

void UReditusMovementPromptSubsystem::WaitForCaeserBonusAttack(AActor& BattleController, const FReditusBattleTutorialContinued& Continue)
{
    if (BonusDeadline > 0.f && BonusController.Get() == &BattleController)
    {
        ResumeAfterBonus = Continue;
        return;
    }
    Continue.ExecuteIfBound();
}

void UReditusMovementPromptSubsystem::ResetCaeserBonusAttack(bool bContinueAttack)
{
    ReleaseCaeserBonusPrompt();
    const auto Continue = ResumeAfterBonus;
    ResumeAfterBonus.Unbind();
    if (auto* Attacker = BonusAttacker.Get())
    {
        if (const auto* Bonus = FindFProperty<FBoolProperty>(Attacker->GetClass(), TEXT("BonusAttack")))
        {
            Bonus->SetPropertyValue_InContainer(Attacker, false);
        }
    }
    BonusAttacker.Reset();
    BonusController.Reset();
    BonusTarget.Reset();
    BonusHUD.Reset();
    BonusActionToken = INDEX_NONE;
    BonusDeadline = 0.f;
    bBonusImpactPlayed = false;
    bTeachingBonusAttack = false;
    if (bContinueAttack) Continue.ExecuteIfBound();
}

void UReditusMovementPromptSubsystem::QueueWeaponMasteryTutorial(AActor& BattleController, APlayerController& Player,
    const FText& Title, const FText& Body)
{
    const UWorld* World = Player.GetWorld();
    if (!World || AreTutorialsSuppressed() || Body.IsEmpty() || HasCompletedLesson(*World, EReditusTutorialLesson::WeaponMastery)) return;
    MasteryTutorialController = &BattleController;
    MasteryTutorialEncounter = Cast<AActor>(ReditusCaeserBonus::ReadObject(&BattleController, TEXT("currentBattle")));
    MasteryTutorialPlayer = &Player;
    MasteryTutorialTitle = Title;
    MasteryTutorialBody = Body;
}

void UReditusMovementPromptSubsystem::CompleteWeaponMasteryTutorial()
{
    if (const auto* LocalPlayer = GetLocalPlayer())
    {
        if (UWorld* World = LocalPlayer->GetWorld()) RecordTutorialCompletion(*World, EReditusTutorialLesson::WeaponMastery);
    }
}

void UReditusMovementPromptSubsystem::TickCaeserTutorials()
{
    using namespace ReditusCaeserBonus;
    if (CaeserBonusPrompt || BonusDeadline > 0.f)
    {
        auto* Attacker = BonusAttacker.Get();
        const FAttack Action = Attacker ? ReadAttack(*Attacker) : FAttack{};
        if (!Action.Controller || Action.Controller != BonusController.Get() || Action.Token != BonusActionToken)
        {
            ResetCaeserBonusAttack(false);
        }
        else if (CaeserBonusPrompt)
        {
            const auto* HUD = BonusHUD.Get();
            if (!HUD || !HUD->IsInViewport() || !CaeserBonusPrompt->IsInViewport() ||
                !ReadFlag(*Attacker, TEXT("TimedAttackOpportunity")))
            {
                ResetCaeserBonusAttack(false);
            }
        }
        else if (Attacker->GetWorld()->GetTimeSeconds() >= BonusDeadline)
        {
            // A cancelled or replaced animation cannot deliver a delayed hit.
            UE_LOG(LogReditusCaeserBonus, Warning, TEXT("Caeser's bonus animation did not finish. Returning to normal combat."));
            ResetCaeserBonusAttack(true);
        }
    }

    auto* Controller = MasteryTutorialController.Get();
    auto* Player = MasteryTutorialPlayer.Get();
    if (!Controller || !Player || !MasteryTutorialEncounter.IsValid() ||
        ReadObject(Controller, TEXT("currentBattle")) != MasteryTutorialEncounter.Get() ||
        ReadFlag(*Controller, TEXT("isBattleOver")) || Controller->GetWorld() != Player->GetWorld())
    {
        MasteryTutorialController.Reset();
        return;
    }
    if (UGameplayStatics::IsGamePaused(Player)) return;
    FReditusBattleTutorialContinued OnContinued;
    OnContinued.BindDynamic(this, &UReditusMovementPromptSubsystem::CompleteWeaponMasteryTutorial);
    if (ShowBattleTutorialDialogue(*Controller, *Player, MasteryTutorialTitle, MasteryTutorialBody, OnContinued))
    {
        MasteryTutorialController.Reset();
        UE_LOG(LogReditusCaeserBonus, Log, TEXT("Weapon mastery tutorial shown after the bridge equipment change."));
    }
}

void UReditusMovementPromptLibrary::TeachCaeserBonusAtOpenWindow(AActor* Attacker, FText Prompt, bool bTeach)
{
    APlayerController* Player = nullptr;
    if (auto* System = bTeach ? ReditusMovementPrompt::FindSubsystem(Attacker, Player) : nullptr)
    {
        System->ShowCaeserBonusPrompt(*Attacker, *Player, Prompt);
    }
}

bool UReditusMovementPromptLibrary::QueueCaeserBonusAttack(AActor* Attacker)
{
    if (!IsValid(Attacker) || !ReditusCaeserBonus::IsCaeser(*Attacker)) return false;
    APlayerController* Player = nullptr;
    if (auto* System = ReditusMovementPrompt::FindSubsystem(Attacker, Player)) System->LatchCaeserBonusAttack(*Attacker);
    return true;
}

bool UReditusMovementPromptLibrary::ConsumeCaeserBonusImpact(AActor* Attacker)
{
    APlayerController* Player = nullptr;
    auto* System = ReditusMovementPrompt::FindSubsystem(Attacker, Player);
    return System && System->ConsumeCaeserBonusImpact(*Attacker);
}

void UReditusMovementPromptLibrary::FinishCaeserBonusAttack(AActor* Attacker)
{
    APlayerController* Player = nullptr;
    if (auto* System = ReditusMovementPrompt::FindSubsystem(Attacker, Player)) System->FinishCaeserBonusAttack(*Attacker);
}

void UReditusMovementPromptLibrary::ContinueAfterCaeserBonusAttack(AActor* BattleController, FReditusBattleTutorialContinued ContinueAttack)
{
    APlayerController* Player = nullptr;
    if (auto* System = ReditusMovementPrompt::FindSubsystem(BattleController, Player))
    {
        System->WaitForCaeserBonusAttack(*BattleController, ContinueAttack);
    }
    else ContinueAttack.ExecuteIfBound();
}

void UReditusMovementPromptLibrary::QueueWeaponMasteryTutorial(AActor* BattleController, FText Title, FText Message)
{
    APlayerController* Player = nullptr;
    if (auto* System = ReditusMovementPrompt::FindSubsystem(BattleController, Player))
    {
        System->QueueWeaponMasteryTutorial(*BattleController, *Player, Title, Message);
    }
}
