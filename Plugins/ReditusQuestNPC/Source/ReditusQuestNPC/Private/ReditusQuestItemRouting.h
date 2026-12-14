#pragma once

#include "ReditusQuestSystemTypes.h"
#include "GameFramework/PlayerController.h"
#include "UObject/UnrealType.h"

namespace ReditusQuestItemRouting
{
    constexpr const TCHAR* RecipeCatalogPath = TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Recipes.DT_Recipes");

    // These catalogs back the inventory maps and the unlocked-recipe list.
    // Never infer from a row name or from an editable/cached category field.
    inline bool ResolveKind(FDataTableRowHandle Row, EReditusQuestItemKind& Kind)
    {
        Kind = EReditusQuestItemKind::Misc;
        if (!Row.DataTable || Row.RowName.IsNone() || !Row.DataTable->GetRowMap().Contains(Row.RowName)) return false;
        const FName Path(*Row.DataTable->GetPathName());
        struct Catalog { const TCHAR* AssetPath; EReditusQuestItemKind InventoryKind; };
        const Catalog Catalogs[] = {
            {TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_UsableItems.DT_UsableItems"), EReditusQuestItemKind::Usable},
            {TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_MiscItems.DT_MiscItems"), EReditusQuestItemKind::Misc},
            {TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_KeyItems.DT_KeyItems"), EReditusQuestItemKind::KeyItem},
            {TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Equipment.DT_Equipment"), EReditusQuestItemKind::Equipment},
            {RecipeCatalogPath, EReditusQuestItemKind::Recipe}
        };
        for (const auto& CatalogEntry : Catalogs)
            if (Path == FName(CatalogEntry.AssetPath)) { Kind = CatalogEntry.InventoryKind; return true; }
        return false; // An unrelated table cannot borrow an inventory item's row name.
    }

    inline TArray<FName>* RecipeInventory(APlayerController& Player)
    {
        const auto* Property = FindFProperty<FArrayProperty>(Player.GetClass(), TEXT("Recipes"));
        return Property && CastField<FNameProperty>(Property->Inner)
            ? Property->ContainerPtrToValuePtr<TArray<FName>>(&Player) : nullptr;
    }

    inline bool IsValidAmount(EReditusQuestItemKind Kind, int32 Amount)
    {
        return Amount > 0 && (Kind != EReditusQuestItemKind::Recipe || Amount == 1);
    }

    inline bool NormalizeItems(TArray<FReditusQuestItemAmount>& Items)
    {
        // Validate the whole payload before changing its cached delivery fields.
        for (const auto& Item : Items)
        {
            EReditusQuestItemKind Kind;
            if (!ResolveKind(Item.ItemRow, Kind) || !IsValidAmount(Kind, Item.Amount)) return false;
        }
        for (auto& Item : Items) ResolveKind(Item.ItemRow, Item.Kind);
        return true;
    }
}
