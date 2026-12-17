#include "ReditusEnemyRows.h"
#include "ReditusEnemyCombatAIComponent.h"
#include "../ReditusDataLibrary.h"
#include "GameFramework/Actor.h"
#include "UObject/UnrealType.h"

namespace
{
    const TCHAR* ItemCatalogs[] = {
        TEXT("DT_UsableItems"), TEXT("DT_MiscItems"), TEXT("DT_Equipment"),
        TEXT("DT_KeyItems"), TEXT("DT_Recipes")
    };

    bool HasRow(const FDataTableRowHandle& Handle)
    {
        return IsValid(Handle.DataTable) && !Handle.RowName.IsNone() &&
            Handle.DataTable->FindRowUnchecked(Handle.RowName) != nullptr;
    }

    FName ResolveAIProfile(const FDataTableRowHandle& Handle, FName LegacyName)
    {
        if (Handle.IsNull()) return LegacyName;
        return HasRow(Handle) && Handle.DataTable->GetRowStruct() == FReditusEnemyAIProfile::StaticStruct()
            ? Handle.RowName : NAME_None;
    }
}

FString ReditusEnemyRows::CatalogPath(const TCHAR* Catalog)
{
    return FString::Printf(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/%s.%s"), Catalog, Catalog);
}

const FReditusEnemyDefinition* ReditusEnemyRows::FindForActor(const AActor* Enemy)
{
    if (!IsValid(Enemy)) return nullptr;
    auto* Table=LoadObject<UDataTable>(nullptr,*CatalogPath(TEXT("DT_Enemies")));
    if (!Table) return nullptr;
    const auto* ID=FindFProperty<FNameProperty>(Enemy->GetClass(),TEXT("EnemyID"));
    FName RowName=ID ? ID->GetPropertyValue_InContainer(Enemy) : NAME_None;
    if (RowName.IsNone() && !UReditusDataLibrary::FindEnemyIDForLegacyClass(Table,Enemy->GetClass(),RowName))
        return nullptr;
    return Table->FindRow<FReditusEnemyDefinition>(RowName,TEXT("Enemy registration"),false);
}

FName ReditusEnemyRows::ResolveName(const FDataTableRowHandle& Handle, const TCHAR* Catalog, FName LegacyName)
{
    if (Handle.IsNull()) return LegacyName;
    return HasRow(Handle) && Handle.DataTable->GetPathName() == CatalogPath(Catalog) ? Handle.RowName : NAME_None;
}

bool ReditusEnemyRows::ResolveItemKind(const FDataTableRowHandle& Item, EReditusEnemyDropType& Kind)
{
    if (!HasRow(Item)) return false;
    const FString Path = Item.DataTable->GetPathName();
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(ItemCatalogs); ++Index)
    {
        if (Path != CatalogPath(ItemCatalogs[Index])) continue;
        Kind = static_cast<EReditusEnemyDropType>(Index);
        return true;
    }
    return false;
}

FName ReditusEnemyRows::ResolveSkillName(const FDataTableRowHandle& Skill)
{
    return ResolveName(Skill, TEXT("DT_Skills"), NAME_None);
}

FDataTableRowHandle ReditusEnemyRows::MakeSkillHandle(FName SkillName)
{
    FDataTableRowHandle Skill;
    if (!SkillName.IsNone())
    {
        Skill.DataTable = LoadObject<UDataTable>(nullptr, *CatalogPath(TEXT("DT_Skills")));
        Skill.RowName = SkillName;
    }
    return Skill;
}

void ReditusEnemyRows::ValidateSkillWeights(TArray<FReditusEnemySkillEntry>& Skills)
{
    for (auto& Entry : Skills)
    {
        // A stale handle must not turn into a weighted normal attack.
        if (!Entry.Skill.IsNull() && Entry.LegacySkillClass.IsNull() && ResolveSkillName(Entry.Skill).IsNone()) Entry.Weight = 0.f;
    }
}

void ReditusEnemyRows::ResolvePhase(FReditusEnemyPhase& Phase)
{
    ValidateSkillWeights(Phase.Skills);
    Phase.AIProfileID = ResolveAIProfile(Phase.AIProfile, Phase.AIProfileID);
}

void ReditusEnemyRows::ResolveDefinition(FReditusEnemyDefinition& Definition)
{
    ValidateSkillWeights(Definition.Skills);
    for (auto& Phase : Definition.Phases) ResolvePhase(Phase);
    Definition.AIProfileID = ResolveAIProfile(Definition.AIProfile, Definition.AIProfileID);
    Definition.ProjectileID = ResolveName(Definition.Projectile, TEXT("DT_Projectiles"), Definition.ProjectileID);
    Definition.RecruitedUnitID = ResolveName(Definition.RecruitedUnit, TEXT("DT_PartyMembers"), Definition.RecruitedUnitID);
    if (Definition.StatusImmunities.Num() != 0)
    {
        Definition.StatusImmunityIDs.Reset();
        for (const auto& Immunity : Definition.StatusImmunities)
        {
            const FName Name = ResolveName(Immunity, TEXT("DT_Buffs"), NAME_None);
            if (!Name.IsNone()) Definition.StatusImmunityIDs.AddUnique(Name);
        }
    }
}

int32 ReditusEnemyRows::RollDropQuantity(const FReditusEnemyDropEntry& Drop, float Roll, const FRandomStream& QuantityRandom)
{
    const float Chance = Drop.DropChancePercent / 100.f;
    if (!FMath::IsFinite(Chance) || Chance <= 0.f || Roll > Chance) return 0;
    const int32 Minimum = FMath::Max(0, Drop.MinQuantity);
    const int32 Maximum = FMath::Max(Minimum, Drop.MaxQuantity);
    // Use a 64-bit range so even a Blueprint-authored MAX_int32 quantity is safe.
    if (Minimum == Maximum) return Minimum;
    const int64 Range = int64(Maximum) - Minimum + 1;
    return Minimum + int32(int64(QuantityRandom.GetFraction() * double(Range)));
}
