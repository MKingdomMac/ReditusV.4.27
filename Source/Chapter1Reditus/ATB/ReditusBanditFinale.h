#pragma once

#include "CoreMinimal.h"
#include "ReditusATBComponent.h"

// The cave uses class spawns. Keep the authored enemy row authoritative even
// when the encounter did not supply a row handle to the Blueprint initializer.
namespace ReditusBandit
{
    inline bool IsMacy(const AActor* A)
    {
        return IsValid(A) && A->GetClass()->GetFName()==TEXT("BP_MacyEnemyUnit_C");
    }
    inline bool IsHound(const AActor* A)
    {
        return IsValid(A) && A->GetClass()->GetFName()==TEXT("BP_Cerebus_C");
    }
    inline bool Protected(AActor* A)
    {
        if (!IsValid(A)) return false;
        auto* P=FindFProperty<FBoolProperty>(A->GetClass(),TEXT("IsProtected"));
        return (P && P->GetPropertyValue_InContainer(A)) ||
            A->GetComponentsByTag(UActorComponent::StaticClass(),TEXT("Reditus.TableBuff.GuardUp")).Num()>0;
    }
    inline bool ShouldLick(int32 TurnsSince, bool CanHelp, bool HasProtect, int32 MP)
    {
        return TurnsSince>=2 && CanHelp && !HasProtect && MP>=15;
    }
    inline int32 Amp(int32 Available, bool Easy, FName Skill)
    {
        // Crossbow Frenzy spends one earned point on either difficulty.
        if (Skill==TEXT("MacyOverdrive")) return Available>0 ? 1 : 0;
        return Available>=3 && !Easy ? 3 : 0;
    }
    inline void ForceSkill(FReditusATBAction& A,FName ID)
    {
        A.Kind=EReditusATBActionKind::Skill;
        A.ActionID=ID;
        A.LegacyClass=nullptr;
        A.AmpCommitted=0;
    }
}
