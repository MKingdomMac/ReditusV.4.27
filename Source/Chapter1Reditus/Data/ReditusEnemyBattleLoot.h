#pragma once

#include "Components/ActorComponent.h"
#include "ReditusEnemyBattleLoot.generated.h"

/** Encounter-local rewards whose inventory categories have no legacy battle drop maps. */
UCLASS()
class UReditusEnemyBattleLoot : public UActorComponent
{
    GENERATED_BODY()

public:
    TMap<FName, int32> KeyItems;
    TArray<FName> Recipes;
};
