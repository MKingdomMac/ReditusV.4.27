#include "ReditusRecipeLibrary.h"

#include "UObject/UnrealType.h"

namespace
{
    const FName MiscCatalog(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_MiscItems"));
    const FName UsableCatalog(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_UsableItems"));
    const FName EquipmentCatalog(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Equipment"));

    bool ResolveItem(const FDataTableRowHandle& Item, bool bIngredient)
    {
        if (!IsValid(Item.DataTable) || Item.RowName.IsNone() || !Item.DataTable->GetRowMap().Contains(Item.RowName))
            return false;
        const FName Package = Item.DataTable->GetOutermost()->GetFName();
        return Package == MiscCatalog || (!bIngredient && (Package == UsableCatalog || Package == EquipmentCatalog));
    }

    template <typename T>
    const T* FindItemField(const UScriptStruct& Type, const TCHAR* Name)
    {
        const FString Prefix = FString(Name) + TEXT("_");
        for (TFieldIterator<T> Field(&Type); Field; ++Field)
            if (Field->GetName().StartsWith(Prefix) || Type.GetAuthoredNameForField(*Field) == Name) return *Field;
        return nullptr;
    }
}

bool UReditusRecipeLibrary::ReadRecipe(const UDataTable* Table, FName RecipeID, const UScriptStruct* Type, void* Definition)
{
    if (!IsValid(Table) || !Type || !Definition) return false;
    const UScriptStruct* SourceType = Table->GetRowStruct();
    if (!SourceType) return false;
    const uint8* Original = Table->GetRowMap().FindRef(RecipeID);
    if (!Original) return false;
    const auto* Items = FindItemField<FStructProperty>(*SourceType, TEXT("RecipeItems"));
    const auto* Row = Items && Items->Struct == FReditusRecipeItems::StaticStruct()
        ? Items->ContainerPtrToValuePtr<FReditusRecipeItems>(Original) : nullptr;
    if (!Row || (!Row->bMigratedFromItemIDs && Row->CraftedItem.IsNull() && Row->Ingredients.Num() == 0))
    {
        if (Type != SourceType) return false;
        Type->CopyScriptStruct(Definition, Original);
        return true;
    }

    // Validate the whole recipe before returning stock IDs to any caller.
    if (!ResolveItem(Row->CraftedItem, false)) return false;
    TMap<FName, int32> Amounts;
    for (const auto& Ingredient : Row->Ingredients)
    {
        if (Ingredient.Quantity <= 0 || !ResolveItem(Ingredient.Item, true)) return false;
        int32& Amount = Amounts.FindOrAdd(Ingredient.Item.RowName);
        if (Ingredient.Quantity > MAX_int32 - Amount) return false;
        Amount += Ingredient.Quantity;
    }
    const auto* OldResult = FindItemField<FNameProperty>(*Type, TEXT("CraftedItemID"));
    const auto* OldIngredients = FindItemField<FMapProperty>(*Type, TEXT("Recipe"));
    if (!OldResult || !OldIngredients || !CastField<FNameProperty>(OldIngredients->KeyProp) ||
        !CastField<FIntProperty>(OldIngredients->ValueProp)) return false;
    if (Type == SourceType)
    {
        Type->CopyScriptStruct(Definition, Original);
    }
    else
    {
        // The recipe table owns its authoring structure. Copy shared item
        // fields into the existing Blueprint output used by crafting callers.
        Type->ClearScriptStruct(Definition);
        for (TFieldIterator<FProperty> Field(Type); Field; ++Field)
        {
            const auto* Source = SourceType->FindPropertyByName(Field->GetFName());
            if (!Source || !Field->SameType(Source) || Field->ArrayDim != Source->ArrayDim) continue;
            Field->CopyCompleteValue(Field->ContainerPtrToValuePtr<void>(Definition),
                Source->ContainerPtrToValuePtr<void>(Original));
        }
    }
    OldResult->SetPropertyValue_InContainer(Definition, Row->CraftedItem.RowName);
    FScriptMapHelper Map(OldIngredients, OldIngredients->ContainerPtrToValuePtr<void>(Definition));
    Map.EmptyValues(Amounts.Num());
    for (const auto& Item : Amounts) Map.AddPair(&Item.Key, &Item.Value);
    return true;
}

bool UReditusRecipeLibrary::ReadRecipeDefinition(const UDataTable*, FName, int32&)
{
    checkNoEntry();
    return false;
}

DEFINE_FUNCTION(UReditusRecipeLibrary::execReadRecipeDefinition)
{
    P_GET_OBJECT(UDataTable, RecipeTable);
    P_GET_PROPERTY(FNameProperty, RecipeID);
    Stack.StepCompiledIn<FStructProperty>(nullptr);
    const auto* Property = CastField<FStructProperty>(Stack.MostRecentProperty);
    void* Definition = Stack.MostRecentPropertyAddress;
    P_FINISH;
    P_NATIVE_BEGIN;
    *static_cast<bool*>(RESULT_PARAM) = ReadRecipe(RecipeTable, RecipeID, Property ? Property->Struct : nullptr, Definition);
    P_NATIVE_END;
}
