#pragma once

#include "ReditusEnemyDefinition.h"

class AActor;

namespace ReditusEnemyRows
{
    FString CatalogPath(const TCHAR* Catalog);
    /** Prefer an explicit battle row. Class-only spawns must have one exact match. */
    const FReditusEnemyDefinition* FindForActor(const AActor* Enemy);
    FName ResolveName(const FDataTableRowHandle& Handle, const TCHAR* Catalog, FName LegacyName);
    bool ResolveItemKind(const FDataTableRowHandle& Item, EReditusEnemyDropType& Kind);
    FName ResolveSkillName(const FDataTableRowHandle& Skill);
    FDataTableRowHandle MakeSkillHandle(FName SkillName);
    void ValidateSkillWeights(TArray<FReditusEnemySkillEntry>& Skills);
    void ResolvePhase(FReditusEnemyPhase& Phase);
    void ResolveDefinition(FReditusEnemyDefinition& Definition);
    int32 RollDropQuantity(const FReditusEnemyDropEntry& Drop, float Roll, const FRandomStream& QuantityRandom);
}
