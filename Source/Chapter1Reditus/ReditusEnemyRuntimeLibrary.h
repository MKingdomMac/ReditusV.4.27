#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Data/ReditusEnemyDefinition.h"
#include "ReditusEnemyRuntimeLibrary.generated.h"

class UDataTable;
class AActor;

UCLASS()
class CHAPTER1REDITUS_API UReditusEnemyRuntimeLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    /** 1 preserves BaseXP * Level; 0.15 adds 15% per level. Never mutates the row or actor. */
    UFUNCTION(BlueprintPure, Category="Reditus|Enemies|Rewards")
    static int32 CalculateLevelExperience(int32 BaseExperience, int32 EnemyLevel, float GrowthPerLevel=1.f, bool bScaleByLevel=true);
    /** Read the initialized enemy's own level and base reward, for both spawning paths. */
    UFUNCTION(BlueprintPure, Category="Reditus|Enemies|Rewards")
    static int32 GetEnemyExperience(AActor* Enemy, float GrowthPerLevel=1.f, bool bScaleByLevel=true);
    UFUNCTION(BlueprintPure, Category="Reditus|Enemies|Rewards")
    static int32 CombineExperience(int32 CurrentTotal, int32 AdditionalExperience);
    /** True if manually flagged, or an eligible configured table/class entry is elite. */
    UFUNCTION(BlueprintPure, Category="Reditus|Enemies|Elite")
    static bool IsEncounterElite(AActor* Encounter, UDataTable* EnemyDefinitions);
    /** Called after the existing table initializer has assigned stats and skills. */
    UFUNCTION(BlueprintCallable, Category="Reditus|Enemies")
    static void InitializeDefinitionRuntime(AActor* Enemy, const FReditusEnemyDefinition& Definition);
    /** Legacy StartTurn hook; ATB turns are observed through their completed-cycle counter. */
    UFUNCTION(BlueprintCallable, Category="Reditus|Enemies|Phases")
    static void NotifyLegacyEnemyTurn(AActor* Enemy);
    /** Handles an active phase's combined ID/class pool; normal enemies keep the existing selector. */
    UFUNCTION(BlueprintCallable, Category="Reditus|Enemies|Phases")
    static bool TrySelectPhaseSkill(AActor* Enemy, FName& Skill);
};
