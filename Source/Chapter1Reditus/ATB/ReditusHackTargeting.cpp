#include "ReditusHackTargeting.h"
#include "../Data/ReditusEnemyRows.h"

void ReditusHackTargeting::PrepareRecruit(AActor* Enemy)
{
    if (!IsValid(Enemy) || FindEnumField(Enemy, TEXT("E_EnemyClass"), TEXT("E_EnemyClass")).Read(Enemy) != 0)
        return;

    const auto* Recruit = FindFProperty<FNameProperty>(Enemy->GetClass(), TEXT("RecruitedUnit"));
    if (!Recruit || !Recruit->GetPropertyValue_InContainer(Enemy).IsNone()) return;

    // Class-based encounters can skip InitializeEnemyUnitBase. Use the same
    // party row as table-based spawns, leaving the encounter's stats intact.
    const auto* Row = ReditusEnemyRows::FindForActor(Enemy);
    if (!Row)
    {
        // The original camp and Heremus robots are placed by Blueprint class.
        // Never substitute a class default for a missing explicit table ID.
        const auto* ID = FindFProperty<FNameProperty>(Enemy->GetClass(), TEXT("EnemyID"));
        if (ID && !ID->GetPropertyValue_InContainer(Enemy).IsNone()) return;
        const FName Default = Recruit->GetPropertyValue_InContainer(Enemy->GetClass()->GetDefaultObject());
        if (!Default.IsNone()) Recruit->SetPropertyValue_InContainer(Enemy, Default);
        return;
    }
    const FName Member = ReditusEnemyRows::ResolveName(Row->RecruitedUnit, TEXT("DT_PartyMembers"), Row->RecruitedUnitID);
    if (!Member.IsNone()) Recruit->SetPropertyValue_InContainer(Enemy, Member);
}

