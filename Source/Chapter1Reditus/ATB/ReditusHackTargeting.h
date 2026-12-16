#pragma once

#include "GameFramework/Actor.h"
#include "UObject/UnrealType.h"

namespace ReditusHackTargeting
{
    // Populate the target identity only. The Enemy Join result owns the unlock.
    void PrepareRecruit(AActor* Enemy);

    inline FName TargetMode()
    {
        return TEXT("SingleHackRobot");
    }

    inline UObject* PlayerController(const AActor* BattleController)
    {
        const auto* Field = IsValid(BattleController) ?
            FindFProperty<FObjectPropertyBase>(BattleController->GetClass(), TEXT("jRPGPlayerController")) : nullptr;
        return Field ? Field->GetObjectPropertyValue_InContainer(BattleController) : nullptr;
    }

    struct FEnumField
    {
        const FProperty* Field = nullptr;
        const FNumericProperty* Number = nullptr;

        int64 Read(const UObject* Object) const
        {
            return Number ? Number->GetSignedIntPropertyValue(Field->ContainerPtrToValuePtr<void>(Object)) : INDEX_NONE;
        }
    };

    inline FEnumField FindEnumField(const UObject* Object, FName Field, FName EnumName)
    {
        if (!IsValid(Object)) return {};
        auto* Property = FindFProperty<FProperty>(Object->GetClass(), Field);
        if (const auto* Enum = CastField<FEnumProperty>(Property))
            return Enum->GetEnum() && Enum->GetEnum()->GetFName() == EnumName ?
                FEnumField{Enum, Enum->GetUnderlyingProperty()} : FEnumField{};
        const auto* Byte = CastField<FByteProperty>(Property);
        return Byte && Byte->Enum && Byte->Enum->GetFName() == EnumName ? FEnumField{Byte, Byte} : FEnumField{};
    }

    inline bool HasFlag(const UObject* Object, FName Field)
    {
        const auto* Flag = IsValid(Object) ? FindFProperty<FBoolProperty>(Object->GetClass(), Field) : nullptr;
        return Flag && Flag->GetPropertyValue_InContainer(Object);
    }

    inline bool CanChooseTarget(const AActor* Target, const UObject* Controller)
    {
        if (!IsValid(Target) || !IsValid(Controller)) return false;
        const auto EnemyClass = FindEnumField(Target, TEXT("E_EnemyClass"), TEXT("E_EnemyClass"));
        const auto* Health = FindFProperty<FIntProperty>(Target->GetClass(), TEXT("currentHP"));
        const auto* Recruit = FindFProperty<FNameProperty>(Target->GetClass(), TEXT("RecruitedUnit"));
        // Match Bp_Hack's checks before it opens the recruitment dialogue.
        if (EnemyClass.Read(Target) != 0 ||
            !Health || Health->GetPropertyValue_InContainer(Target) <= 0 || !Recruit ||
            HasFlag(Target, TEXT("IsDead?")) || HasFlag(Target, TEXT("IsSleeping")) ||
            HasFlag(Target, TEXT("Is Confused")) || HasFlag(Target, TEXT("IsBerserk??")) ||
            HasFlag(Target, TEXT("Is DOT"))) return false;

        const FName RecruitID = Recruit->GetPropertyValue_InContainer(Target);
        if (RecruitID.IsNone()) return false;
        const auto* Roster = FindFProperty<FMapProperty>(Controller->GetClass(), TEXT("PlayerUnitDataID"));
        const auto* Key = Roster ? CastField<FNameProperty>(Roster->KeyProp) : nullptr;
        if (!Key) return false;
        FScriptMapHelper Members(Roster, Roster->ContainerPtrToValuePtr<void>(Controller));
        for (int32 Index = 0; Index < Members.GetMaxIndex(); ++Index)
            if (Members.IsValidIndex(Index) && Key->GetPropertyValue(Members.GetKeyPtr(Index)) == RecruitID)
                return false;
        return true;
    }

    constexpr int64 BattleState = 2;
    constexpr int64 RecruitmentState = 4;

    inline UObject* ReadObject(const UObject* Owner, FName FieldName)
    {
        const auto* Field = IsValid(Owner) ? FindFProperty<FObjectPropertyBase>(Owner->GetClass(), FieldName) : nullptr;
        return Field ? Field->GetObjectPropertyValue_InContainer(Owner) : nullptr;
    }

    inline UObject* ActiveSkill(const UObject* BattleController, const UObject* Player)
    {
        UObject* Skill = ReadObject(BattleController, TEXT("currentSkill"));
        if (!IsValid(Player) || !IsValid(Skill) || !IsValid(ReadObject(BattleController, TEXT("currentBattle"))) ||
            HasFlag(BattleController, TEXT("isBattleOver"))) return nullptr;
        bool bHackClass = false;
        for (const UClass* Type = Skill->GetClass(); Type; Type = Type->GetSuperClass())
            if (Type->GetFName() == TEXT("Bp_Hack_C"))
            {
                bHackClass = true;
                break;
            }
        // The supplied Bp_Hack sets this local controller only when Event Use Skill runs.
        // A skill spawned while choosing a target has not started negotiation yet.
        if (!bHackClass || ReadObject(Skill, TEXT("battleController")) != BattleController ||
            ReadObject(Skill, TEXT("J RPGPlayer Controller")) != Player) return nullptr;
        UObject* Attacker = ReadObject(BattleController, TEXT("currentAttackingUnit"));
        if (!IsValid(Attacker) || HasFlag(Attacker, TEXT("IsDead?"))) return nullptr;
        // RecruitmentHandler clears IsHacking on Fight, Enemy Join, and RemoveEnemyFromBattle.
        // The minigame can replace the dialogue while the negotiation is still running.
        if (ReadObject(Skill, TEXT("DialogueWidget")) && !HasFlag(Attacker, TEXT("IsHacking"))) return nullptr;
        const auto* Target = Cast<AActor>(ReadObject(BattleController, TEXT("currentTargetUnit")));
        return CanChooseTarget(Target, Player) ? Skill : nullptr;
    }

    inline bool IsRecruitmentActive(const UObject* Controller)
    {
        return FindEnumField(Controller, TEXT("gameState"), TEXT("E_GameState")).Read(Controller) == RecruitmentState ||
            ActiveSkill(ReadObject(Controller, TEXT("battleController")), Controller) != nullptr;
    }

    inline bool SetRecruitmentActive(UObject* Controller, bool bActive)
    {
        const auto State = FindEnumField(Controller, TEXT("gameState"), TEXT("E_GameState"));
        const int64 Previous = bActive ? BattleState : RecruitmentState;
        if (State.Read(Controller) != Previous) return false;
        State.Number->SetIntPropertyValue(State.Field->ContainerPtrToValuePtr<void>(Controller), bActive ? RecruitmentState : BattleState);
        return true;
    }
}
