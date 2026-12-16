#include "ReditusHackTargeting.h"
#include "../Data/ReditusEnemyRows.h"
#include "../ReditusDataLibrary.h"
#include "Engine/DataTable.h"

void ReditusHackTargeting::PrepareRecruit(AActor* Enemy)
{
    if (!IsValid(Enemy) || FindEnumField(Enemy, TEXT("E_EnemyClass"), TEXT("E_EnemyClass")).Read(Enemy) != 0)
        return;

    const auto* Recruit = FindFProperty<FNameProperty>(Enemy->GetClass(), TEXT("RecruitedUnit"));
    if (!Recruit || !Recruit->GetPropertyValue_InContainer(Enemy).IsNone()) return;

    // Class-based encounters can skip InitializeEnemyUnitBase. Use the same
    // party row as table-based spawns, leaving the encounter's stats intact.
    auto* Table = LoadObject<UDataTable>(nullptr, *ReditusEnemyRows::CatalogPath(TEXT("DT_Enemies")));
    if (!Table) return;
    const auto* ID = FindFProperty<FNameProperty>(Enemy->GetClass(), TEXT("EnemyID"));
    FName EnemyID = ID ? ID->GetPropertyValue_InContainer(Enemy) : NAME_None;
    if (EnemyID.IsNone() && !UReditusDataLibrary::FindEnemyIDForLegacyClass(Table, Enemy->GetClass(), EnemyID))
        return;
    const auto* Row = Table->FindRow<FReditusEnemyDefinition>(EnemyID, TEXT("Hack target"), false);
    if (!Row) return;
    const FName Member = ReditusEnemyRows::ResolveName(Row->RecruitedUnit, TEXT("DT_PartyMembers"), Row->RecruitedUnitID);
    if (!Member.IsNone()) Recruit->SetPropertyValue_InContainer(Enemy, Member);
}

