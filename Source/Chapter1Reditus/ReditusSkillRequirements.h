#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UObject/UnrealType.h"

namespace ReditusSkillRequirements
{
    // Mirror BP_UnitBase.IsRangeUnit for both the command menu and automatic
    // actions. Salt Shot's rejection path cannot finish a data-driven unit's turn.
    inline bool MissingRangedWeapon(const AActor* Unit, FName Skill)
    {
        if (Skill != TEXT("SaltBulletSkill")) return false;
        if (!IsValid(Unit)) return true;
        const auto* Ranged = FindFProperty<FBoolProperty>(Unit->GetClass(), TEXT("IsRangedUnit"));
        if (Ranged && Ranged->GetPropertyValue_InContainer(Unit)) return false;
        const auto* Animation = FindFProperty<FProperty>(Unit->GetClass(), TEXT("AttackAnimation"));
        if (!Animation) return true;
        const auto* Enum = CastField<FEnumProperty>(Animation);
        const auto* Number = Enum ? Enum->GetUnderlyingProperty() : CastField<FNumericProperty>(Animation);
        return !Number || !Number->IsInteger() ||
            Number->GetSignedIntPropertyValue(Animation->ContainerPtrToValuePtr<void>(Unit)) != 2;
    }
}
