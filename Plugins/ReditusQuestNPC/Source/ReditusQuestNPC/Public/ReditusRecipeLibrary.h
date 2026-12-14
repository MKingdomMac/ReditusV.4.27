#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ReditusRecipeLibrary.generated.h"

USTRUCT(BlueprintType)
struct REDITUSQUESTNPC_API FReditusRecipeIngredient
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
    FDataTableRowHandle Item;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting", meta=(ClampMin="1"))
    int32 Quantity = 1;
};

USTRUCT(BlueprintType)
struct REDITUSQUESTNPC_API FReditusRecipeItems
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting",
        meta=(ToolTip="Choose the output from DT_UsableItems, DT_Equipment, or DT_MiscItems."))
    FDataTableRowHandle CraftedItem;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crafting")
    TArray<FReditusRecipeIngredient> Ingredients;

    UPROPERTY()
    bool bMigratedFromItemIDs = false;
};

UCLASS()
class REDITUSQUESTNPC_API UReditusRecipeLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    // The existing Blueprint receives its normal S_ItemDefinitons value.
    // The legacy ID fields in that copy are resolved from the authored handles.
    UFUNCTION(BlueprintCallable, CustomThunk, Category="Reditus|Crafting",
        meta=(CustomStructureParam="Definition", BlueprintInternalUseOnly="true"))
    static bool ReadRecipeDefinition(const UDataTable* RecipeTable, FName RecipeID, int32& Definition);
    DECLARE_FUNCTION(execReadRecipeDefinition);

    static bool ReadRecipe(const UDataTable* RecipeTable, FName RecipeID, const UScriptStruct* DefinitionType, void* Definition);
};
