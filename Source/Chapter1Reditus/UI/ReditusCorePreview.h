#pragma once

#include "CoreMinimal.h"
#include "../Data/ReditusEnemyDefinition.h"

class UUserWidget;

// Read-only presentation of the same legacy core class used by item confirmation.
namespace ReditusCorePreview
{
    using FAffinities = TMap<EReditusElementAffinity, EReditusElementResponse>;

    struct FProfile
    {
        FText DisplayName;
        FAffinities Affinities;
    };

    struct FRow
    {
        EReditusElementAffinity Element;
        EReditusElementResponse Current;
        EReditusElementResponse After;
        int32 Change;
    };

    bool ReadCore(FName ItemID, FProfile& Out);
    bool ReadCharacter(UObject* Controller, FName CharacterID, FProfile& Out);
    TArray<FRow> Compare(const FAffinities& Current, const FAffinities& After);
    void WatchInventory(UUserWidget* View);
    void WatchTargetPicker(UUserWidget* Inventory, UUserWidget* Picker);
}
