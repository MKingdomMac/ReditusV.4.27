#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "TileMapLayoutLibrary.generated.h"

class ATileMapTerrainActor;

/** Batch authoring for editor scripts. The saved level only needs TileMapRuntime. */
UCLASS()
class UTileMapLayoutLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    /** Append unoccupied cells in a single edit. Type zero uses BlockMesh, palette entries start at one. */
    UFUNCTION(BlueprintCallable, Category="Tile Map|Authoring")
    static bool AddTerrainCells(ATileMapTerrainActor* Terrain, const TArray<FIntVector>& Positions,
        const TArray<int32>& TileTypes, const TArray<int32>& QuarterTurns);
};
