#include "TileMapLayoutLibrary.h"
#include "TileMapTerrainActor.h"
#include "Engine/World.h"
#include "ScopedTransaction.h"

bool UTileMapLayoutLibrary::AddTerrainCells(ATileMapTerrainActor* Terrain,
    const TArray<FIntVector>& Positions, const TArray<int32>& TileTypes, const TArray<int32>& QuarterTurns)
{
    if (!IsValid(Terrain) || !Terrain->GetWorld() || Terrain->GetWorld()->IsGameWorld() ||
        !Positions.Num() || Positions.Num() != TileTypes.Num() || Positions.Num() != QuarterTurns.Num())
    {
        return false;
    }

    TArray<uint8> Rotations;
    Rotations.Reserve(Positions.Num());
    for (int32 Index = 0; Index < Positions.Num(); ++Index)
    {
        const int32 Id = TileTypes[Index];
        if (Id < 0 || Id >= Terrain->GetTileTypeCount() || !Terrain->GetTileMesh(Id) ||
            QuarterTurns[Index] < 0 || QuarterTurns[Index] > 3)
        {
            return false;
        }
        Rotations.Add(static_cast<uint8>(QuarterTurns[Index]));
    }

    FScopedTransaction Transaction(NSLOCTEXT("TileMapEditor", "AddTerrainCells", "Add terrain cells"), !IsRunningCommandlet());
    Terrain->Modify(false);
    // AddBlocks validates occupied cells and duplicates before changing the persistent arrays.
    if (!Terrain->AddBlocks(Positions, TileTypes, Rotations))
    {
        Transaction.Cancel();
        return false;
    }
    Terrain->MarkPackageDirty();
    return true;
}
