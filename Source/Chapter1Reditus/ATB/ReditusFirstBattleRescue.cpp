#include "ReditusFirstBattleRescue.h"

#include "ReditusATBComponent.h"
#include "../UI/ReditusBattleHUDPresenterComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "UObject/UnrealType.h"

namespace
{
    UObject* Object(const UObject* Owner, FName Name)
    {
        const auto* Field = IsValid(Owner) ? FindFProperty<FObjectPropertyBase>(Owner->GetClass(), Name) : nullptr;
        return Field ? Field->GetObjectPropertyValue_InContainer(Owner) : nullptr;
    }

    double Number(const UObject* Owner, FName Name, double Fallback = 0.0)
    {
        const auto* Field = IsValid(Owner) ? FindFProperty<FNumericProperty>(Owner->GetClass(), Name) : nullptr;
        if (!Field) return Fallback;
        const void* Value = Field->ContainerPtrToValuePtr<void>(Owner);
        return Field->IsInteger() ? Field->GetSignedIntPropertyValue(Value) : Field->GetFloatingPointPropertyValue(Value);
    }

    bool Flag(const UObject* Owner, FName Name)
    {
        const auto* Field = IsValid(Owner) ? FindFProperty<FBoolProperty>(Owner->GetClass(), Name) : nullptr;
        return Field && Field->GetPropertyValue_InContainer(Owner);
    }

    bool IsPartyMember(UObject* Encounter, AActor* Unit)
    {
        const auto* Field = IsValid(Encounter) ? FindFProperty<FArrayProperty>(Encounter->GetClass(), TEXT("playerUnits")) : nullptr;
        const auto* Item = Field ? CastField<FObjectPropertyBase>(Field->Inner) : nullptr;
        if (!Item) return false;
        FScriptArrayHelper Array(Field, Field->ContainerPtrToValuePtr<void>(Encounter));
        for (int32 Index = 0; Index < Array.Num(); ++Index)
            if (Item->GetObjectPropertyValue(Array.GetRawPtr(Index)) == Unit) return true;
        return false;
    }

    bool IsAugustus(const AActor* Unit)
    {
        const auto* ID = FindFProperty<FNameProperty>(Unit->GetClass(), TEXT("CharacterID"));
        if (ID && ID->GetPropertyValue_InContainer(Unit) == TEXT("Augustus")) return true;
        // Preserve class-based encounters, including designer subclasses.
        for (const UClass* Type = Unit->GetClass(); Type; Type = Type->GetSuperClass())
            if (Type->GetPathName() == TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/PlayerUnits/BP_AugustusPlayerUnit.BP_AugustusPlayerUnit_C")) return true;
        return false;
    }
}

bool ReditusFirstBattleRescue::TryBegin(UReditusATBComponent& Clock)
{
    AActor* Controller = Clock.GetOwner();
    if (!Clock.IsATBRunning() || !Flag(Controller, TEXT("FirstBattleCutscene")) || Flag(Controller, TEXT("isBattleOver"))) return false;
    UObject* Encounter = Object(Controller, TEXT("currentBattle"));
    AGameStateBase* State = Controller->GetWorld() ? Controller->GetWorld()->GetGameState() : nullptr;
    const auto* Event = IsValid(State) ? FindFProperty<FMulticastDelegateProperty>(State->GetClass(), TEXT("AugustusWounded")) : nullptr;
    const auto* Delegate = Event ? Event->GetMulticastDelegate(Event->ContainerPtrToValuePtr<void>(State)) : nullptr;
    // A missing level listener must never stop an otherwise playable fight.
    if (!IsValid(Encounter) || !Delegate || !Delegate->IsBound()) return false;

    double Fraction = Number(Controller, TEXT("ReditusBridgeRescueHealthFraction"), 0.5);
    Fraction = FMath::IsFinite(Fraction) ? FMath::Clamp(Fraction, 0.01, 1.0) : 0.5;
    AActor* Augustus = nullptr;
    for (const auto& View : Clock.GetUnitStates())
    {
        AActor* Unit = View.Unit;
        if (!IsValid(Unit) || !IsPartyMember(Encounter, Unit) || !IsAugustus(Unit)) continue;
        const double Health = Number(Unit, TEXT("currentHP"));
        const double Maximum = Number(Unit, TEXT("maxHP"));
        if (Health > 0.0 && Maximum > 0.0 && Health <= FMath::CeilToInt(Maximum * Fraction))
        {
            Augustus = Unit;
            break;
        }
    }
    if (!Augustus) return false;

    // Consume before cancellation/Blueprint callbacks. The authored rescue
    // sequence already rebuilds the battle with Caeser at its resume event.
    auto* Armed = FindFProperty<FBoolProperty>(Controller->GetClass(), TEXT("FirstBattleCutscene"));
    Armed->SetPropertyValue_InContainer(Controller, false);
    Clock.StopATB();
    if (auto* Attacker = FindFProperty<FObjectPropertyBase>(Controller->GetClass(), TEXT("currentAttackingUnit")))
        Attacker->SetObjectPropertyValue_InContainer(Controller, Augustus);
    if (auto* Defending = FindFProperty<FBoolProperty>(Augustus->GetClass(), TEXT("IsDefending")))
        Defending->SetPropertyValue_InContainer(Augustus, false);
    if (auto* Ailment = FindFProperty<FByteProperty>(Augustus->GetClass(), TEXT("Ailments")))
        if (Ailment->Enum)
        {
            const int64 Pose = Ailment->Enum->GetValueByName(TEXT("NewEnumerator4"));
            if (Pose != INDEX_NONE) Ailment->SetPropertyValue_InContainer(Augustus, static_cast<uint8>(Pose));
        }
    if (auto* Presenter = Controller->FindComponentByClass<UReditusBattleHUDPresenterComponent>())
        Presenter->DestroyBattleHUD();
    if (auto* Player = Cast<APlayerController>(Object(Controller, TEXT("jRPGPlayerController"))))
        Augustus->DisableInput(Player);

    UE_LOG(LogTemp, Display, TEXT("REDITUS_BRIDGE_RESCUE: %s reached %.0f%% HP; completed action lane handed to AugustusWounded."),
        *GetNameSafe(Augustus), Fraction * 100.0);
    Delegate->ProcessMulticastDelegate<UObject>(nullptr);
    return true;
}
