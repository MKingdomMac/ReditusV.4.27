#include "AssetToolsModule.h"
#include "DataTableEditorUtils.h"
#include "Editor.h"
#include "EdGraph/EdGraph.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Blueprint.h"
#include "Engine/UserDefinedStruct.h"
#include "FileHelpers.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "K2Node_CallFunction.h"
#include "K2Node_GetDataTableRow.h"
#include "K2Node_IfThenElse.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Kismet2/StructureEditorUtils.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "ReditusRecipeLibrary.h"
#include "UserDefinedStructure/UserDefinedStructEditorData.h"
#include "UObject/MetaData.h"
#include "UObject/StructOnScope.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
    const TCHAR* TableFolder = TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable");
    const FName InstallVersion(TEXT("ReditusRecipeItemRows"));
    const FString IngredientsName(TEXT("RecipeItems"));

    UDataTable* LoadTable(const TCHAR* Name)
    {
        const FString Path = (FString(TableFolder) / Name) + TEXT(".") + Name;
        return LoadObject<UDataTable>(nullptr, *Path);
    }

    template <typename T>
    const T* Field(const UScriptStruct* Type, const TCHAR* Name)
    {
        if (!Type) return nullptr;
        const FString Prefix = FString(Name) + TEXT("_");
        for (TFieldIterator<T> It(Type); It; ++It)
            if (It->GetName().StartsWith(Prefix) || Type->GetAuthoredNameForField(*It) == Name) return *It;
        return nullptr;
    }

    using FTableValues = TMap<FName, TMap<FName, FString>>;
    FTableValues RecordValues(UDataTable& Table)
    {
        FTableValues Values;
        for (const auto& Row : Table.GetRowMap())
        {
            auto& Fields = Values.Add(Row.Key);
            for (TFieldIterator<FProperty> It(Table.GetRowStruct()); It; ++It)
            {
                FString Value;
                It->ExportTextItem(Value, It->ContainerPtrToValuePtr<void>(Row.Value), nullptr, &Table, PPF_None);
                Fields.Add(It->GetFName(), MoveTemp(Value));
            }
        }
        return Values;
    }

    bool HasOriginalValues(UDataTable& Table, const FTableValues& Before)
    {
        const auto After = RecordValues(Table);
        if (Before.Num() != After.Num()) return false;
        for (const auto& Row : Before)
        {
            const auto* Fields = After.Find(Row.Key);
            if (!Fields) return false;
            for (const auto& Entry : Row.Value)
            {
                const auto* Value = Fields->Find(Entry.Key);
                if (!Value || *Value != Entry.Value) return false;
            }
        }
        return true;
    }

    bool PlanItems(UDataTable& Recipes, UDataTable& Misc, UDataTable& Usable,
        UDataTable& Equipment, UDataTable& ItemRegistry, TMap<FName, FReditusRecipeItems>& Planned)
    {
        const auto* Result = Field<FNameProperty>(Recipes.GetRowStruct(), TEXT("CraftedItemID"));
        const auto* Materials = Field<FMapProperty>(Recipes.GetRowStruct(), TEXT("Recipe"));
        const auto* ItemID = Materials ? CastField<FNameProperty>(Materials->KeyProp) : nullptr;
        const auto* Count = Materials ? CastField<FIntProperty>(Materials->ValueProp) : nullptr;
        if (!Result || !ItemID || !Count) return false;
        for (const auto& Row : Recipes.GetRowMap())
        {
            auto& Items = Planned.Add(Row.Key);
            Items.bMigratedFromItemIDs = true;
            Items.CraftedItem.RowName = Result->GetPropertyValue_InContainer(Row.Value);
            if (!Items.CraftedItem.RowName.IsNone())
            {
                // Use the same table precedence as the existing forge inventory grant.
                for (auto* Catalog : {&Usable, &Misc, &Equipment})
                {
                    if (!Catalog->GetRowMap().Contains(Items.CraftedItem.RowName)) continue;
                    Items.CraftedItem.DataTable = Catalog;
                    break;
                }
                if (!Items.CraftedItem.DataTable && ItemRegistry.GetRowMap().Contains(Items.CraftedItem.RowName))
                {
                    // Preserve orphaned legacy outputs as references. They need an actual
                    // craftable catalog entry before the forge can grant the item.
                    Items.CraftedItem.DataTable = &ItemRegistry;
                    UE_LOG(LogTemp, Warning, TEXT("Recipe %s has a legacy registry output %s without a craftable row."),
                        *Row.Key.ToString(), *Items.CraftedItem.RowName.ToString());
                }
                if (!Items.CraftedItem.DataTable) return false;
            }
            FScriptMapHelper Map(Materials, Materials->ContainerPtrToValuePtr<void>(Row.Value));
            for (int32 Index = 0; Index < Map.GetMaxIndex(); ++Index)
            {
                if (!Map.IsValidIndex(Index)) continue;
                FName Name = ItemID->GetPropertyValue(Map.GetKeyPtr(Index));
                if (Name == TEXT("ArachnidAcid") && !Misc.GetRowMap().Contains(Name))
                    Name = TEXT("ArachnoidAcid");
                if (!Misc.GetRowMap().Contains(Name) || Count->GetPropertyValue(Map.GetValuePtr(Index)) <= 0)
                {
                    UE_LOG(LogTemp, Error, TEXT("Recipe %s has an invalid ingredient %s."), *Row.Key.ToString(), *Name.ToString());
                    return false;
                }
                auto& Ingredient = Items.Ingredients.AddDefaulted_GetRef();
                Ingredient.Item.DataTable = &Misc;
                Ingredient.Item.RowName = Name;
                Ingredient.Quantity = Count->GetPropertyValue(Map.GetValuePtr(Index));
            }
        }
        return true;
    }

    bool Preserve(UObject& Asset, const FString& Root)
    {
        const FString Package = Asset.GetOutermost()->GetName();
        FString Source;
        if (!FPackageName::DoesPackageExist(Package, nullptr, &Source)) return false;
        const FString Destination = Root / Package.Mid(1) + FPaths::GetExtension(Source, true);
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(Destination), true);
        return IFileManager::Get().Copy(*Destination, *Source, false) == COPY_OK;
    }

    UEdGraphNode* FindNode(UEdGraph* Graph, FName Name)
    {
        if (Graph) for (auto* Node : Graph->Nodes) if (Node->GetFName() == Name) return Node;
        return nullptr;
    }

    template <typename T>
    T* AddNode(UEdGraph& Graph, int32 X, int32 Y)
    {
        auto* Node = NewObject<T>(&Graph, NAME_None, RF_Transactional);
        Graph.AddNode(Node, false, false);
        Node->CreateNewGuid();
        Node->PostPlacedNewNode();
        Node->NodePosX = X;
        Node->NodePosY = Y;
        return Node;
    }

    bool Link(UEdGraphPin* A, UEdGraphPin* B)
    {
        return A && B && A->GetOwningNode()->GetSchema()->TryCreateConnection(A, B);
    }

    bool ReplaceLookup(UBlueprint& Library, UEdGraph& Graph, UK2Node_GetDataTableRow& Lookup, UDataTable& Recipes)
    {
        auto* ExistingRow = Lookup.FindPin(TEXT("ReturnValue"));
        auto* ExistingID = Lookup.FindPin(TEXT("RowName"));
        auto* Then = Lookup.FindPin(TEXT("then"));
        auto* NotFound = Lookup.FindPin(TEXT("RowNotFound"));
        auto* Execute = Lookup.FindPin(TEXT("execute"));
        if (!ExistingRow || !ExistingID || !Then || !NotFound || !Execute ||
            ExistingRow->LinkedTo.Num() != 1 || ExistingID->LinkedTo.Num() != 1 || Then->LinkedTo.Num() != 1 ||
            NotFound->LinkedTo.Num() != 1 || Execute->LinkedTo.Num() != 1) return false;
        auto* Read = AddNode<UK2Node_CallFunction>(Graph, Lookup.NodePosX, Lookup.NodePosY);
        Read->SetFromFunction(UReditusRecipeLibrary::StaticClass()->FindFunctionByName(TEXT("ReadRecipeDefinition")));
        Read->AllocateDefaultPins();
        auto* Out = Read->FindPin(TEXT("Definition"));
        if (!Out || !Read->FindPin(TEXT("RecipeTable"))) return false;
        Read->FindPin(TEXT("RecipeTable"))->DefaultObject = &Recipes;
        auto* Found = AddNode<UK2Node_IfThenElse>(Graph, Lookup.NodePosX + 240, Lookup.NodePosY - 150);
        Found->AllocateDefaultPins();
        auto* Entry = Execute->LinkedTo[0];
        auto* ID = ExistingID->LinkedTo[0];
        auto* Row = ExistingRow->LinkedTo[0];
        auto* Success = Then->LinkedTo[0];
        auto* Failure = NotFound->LinkedTo[0];
        FBlueprintEditorUtils::RemoveNode(&Library, &Lookup, true);
        return Link(Entry, Read->FindPin(TEXT("execute"))) && Link(ID, Read->FindPin(TEXT("RecipeID"))) &&
            Link(Out, Row) && Link(Read->FindPin(TEXT("then")), Found->GetExecPin()) &&
            Link(Read->GetReturnValuePin(), Found->GetConditionPin()) &&
            Link(Found->GetThenPin(), Success) && Link(Found->GetElsePin(), Failure);
    }

    bool GuardForge(UEdGraphNode& RecipeLookup)
    {
        auto* Then = RecipeLookup.FindPin(TEXT("then"));
        auto* Found = RecipeLookup.FindPin(TEXT("Found"));
        if (!Then || !Found || Then->LinkedTo.Num() != 1) return false;
        auto* Next = Then->LinkedTo[0];
        auto* Graph = RecipeLookup.GetGraph();
        auto* Gate = AddNode<UK2Node_IfThenElse>(*Graph, RecipeLookup.NodePosX + 300, RecipeLookup.NodePosY - 160);
        Gate->AllocateDefaultPins();
        Then->BreakLinkTo(Next);
        return Link(Then, Gate->GetExecPin()) && Link(Found, Gate->GetConditionPin()) && Link(Gate->GetThenPin(), Next);
    }

    void InstallRecipeItemRows()
    {
        if (!GEditor || GEditor->PlayWorld) return;
        auto* Recipes = LoadTable(TEXT("DT_Recipes"));
        auto* Misc = LoadTable(TEXT("DT_MiscItems"));
        auto* Usable = LoadTable(TEXT("DT_UsableItems"));
        auto* Equipment = LoadTable(TEXT("DT_Equipment"));
        auto* ItemRegistry = LoadTable(TEXT("DT_ItemRegistry"));
        auto* Type = Recipes ? Cast<UUserDefinedStruct>(const_cast<UScriptStruct*>(Recipes->GetRowStruct())) : nullptr;
        if (!Type || !Misc || !Usable || !Equipment || !ItemRegistry)
        {
            UE_LOG(LogTemp, Error, TEXT("Recipe migration could not load its item catalogs."));
            return;
        }
        if (Recipes->GetOutermost()->GetMetaData()->HasValue(Recipes, InstallVersion)) return;
        auto* Library = LoadObject<UBlueprint>(nullptr,
            TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGFunctionLibrary.BP_JRPGFunctionLibrary"));
        auto* Forge = LoadObject<UBlueprint>(nullptr,
            TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Interactables/BP_ForgeBase.BP_ForgeBase"));
        UEdGraph* RecipeGraph = nullptr;
        if (Library) for (auto* Graph : Library->FunctionGraphs)
            if (Graph->GetFName() == TEXT("GetRecipeDefinition")) RecipeGraph = Graph;
        auto* Lookup = Cast<UK2Node_GetDataTableRow>(FindNode(RecipeGraph, TEXT("K2Node_GetDataTableRow_0")));
        auto* ForgeLookup = FindNode(Forge && Forge->UbergraphPages.Num() ? Forge->UbergraphPages[0] : nullptr, TEXT("K2Node_CallFunction_53"));
        TMap<FName, FReditusRecipeItems> Planned;
        if (!Lookup || !ForgeLookup || !PlanItems(*Recipes, *Misc, *Usable, *Equipment, *ItemRegistry, Planned))
        {
            UE_LOG(LogTemp, Error, TEXT("Recipe migration could not read the existing recipe lookup, forge, or item rows."));
            return;
        }

        const FString Backup = FPaths::ProjectSavedDir() / TEXT("ReditusRecipeRows") /
            FDateTime::Now().ToString(TEXT("Before_%Y%m%d_%H%M%S"));
        TMap<UDataTable*, FTableValues> PriorValues;
        for (auto* Table : {Recipes, Misc, Usable, ItemRegistry,
            LoadTable(TEXT("DT_RobotCores")), LoadTable(TEXT("DT_KeyItems"))})
        {
            if (!Table || Table->GetRowStruct() != Type || !Preserve(*Table, Backup)) return;
            PriorValues.Add(Table, RecordValues(*Table));
            FFileHelper::SaveStringToFile(Table->GetTableAsJSON(), *(Backup / Table->GetName() + TEXT(".json")));
        }
        for (auto* Asset : {static_cast<UObject*>(Type), static_cast<UObject*>(Library), static_cast<UObject*>(Forge)})
            if (!Preserve(*Asset, Backup)) return;

        if (!Field<FStructProperty>(Type, *IngredientsName))
        {
            FEdGraphPinType PinType;
            PinType.PinCategory = UEdGraphSchema_K2::PC_Struct;
            PinType.PinSubCategoryObject = FReditusRecipeItems::StaticStruct();
            if (!FStructureEditorUtils::AddVariable(Type, PinType)) return;
            const FGuid FieldID = FStructureEditorUtils::GetVarDesc(Type).Last().VarGuid;
            if (!FStructureEditorUtils::RenameVariable(Type, FieldID, IngredientsName)) return;
        }
        const auto* Items = Field<FStructProperty>(Type, *IngredientsName);
        if (!Items || Items->Struct != FReditusRecipeItems::StaticStruct()) return;
        Recipes->Modify();
        for (const auto& Entry : Planned)
        {
            auto* Row = Recipes->GetRowMap().FindRef(Entry.Key);
            if (!Row) return;
            *Items->ContainerPtrToValuePtr<FReditusRecipeItems>(Row) = Entry.Value;
            FStructOnScope Resolved(Type);
            const bool bFound = UReditusRecipeLibrary::ReadRecipe(Recipes, Entry.Key, Type, Resolved.GetStructMemory());
            const auto* Catalog = Entry.Value.CraftedItem.DataTable;
            if (bFound != (Catalog && Catalog != ItemRegistry))
            {
                UE_LOG(LogTemp, Error, TEXT("Recipe %s failed verification. Backup: %s"), *Entry.Key.ToString(), *Backup);
                return;
            }
        }
        for (const auto& Entry : PriorValues)
        {
            if (HasOriginalValues(*Entry.Key, Entry.Value)) continue;
            UE_LOG(LogTemp, Error, TEXT("Recipe migration did not preserve existing values in %s. Backup: %s"),
                *Entry.Key->GetPathName(), *Backup);
            return;
        }
        // Struct compilation can reconstruct dependent Blueprint nodes.
        Lookup = Cast<UK2Node_GetDataTableRow>(FindNode(RecipeGraph, TEXT("K2Node_GetDataTableRow_0")));
        ForgeLookup = FindNode(Forge->UbergraphPages[0], TEXT("K2Node_CallFunction_53"));
        if (!Lookup || !ForgeLookup || !ReplaceLookup(*Library, *RecipeGraph, *Lookup, *Recipes) ||
            !GuardForge(*ForgeLookup))
        {
            UE_LOG(LogTemp, Error, TEXT("Recipe migration could not update the crafting graph. Backup: %s"), *Backup);
            return;
        }
        for (auto* Blueprint : {Library, Forge})
        {
            FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
            FKismetEditorUtilities::CompileBlueprint(Blueprint);
            if (Blueprint->Status == BS_Error)
            {
                UE_LOG(LogTemp, Error, TEXT("Recipe migration could not compile %s. Backup: %s"),
                    *Blueprint->GetPathName(), *Backup);
                return;
            }
        }
        Recipes->GetOutermost()->GetMetaData()->SetValue(Recipes, InstallVersion, TEXT("1"));
        Recipes->MarkPackageDirty();
        Type->MarkPackageDirty();
        if (UEditorLoadingAndSavingUtils::SavePackages(
            {Type->GetOutermost(), Recipes->GetOutermost(), Library->GetOutermost(), Forge->GetOutermost()}, true))
        {
            UE_LOG(LogTemp, Display, TEXT("REDITUS_RECIPE_ITEM_ROWS_SAVED %d. Backup: %s"), Planned.Num(), *Backup);
        }
    }

    void RemoveLegacyRecipeFields()
    {
        if (!GEditor || GEditor->PlayWorld) return;
        auto* Recipes = LoadTable(TEXT("DT_Recipes"));
        auto* Source = Recipes ? Cast<UUserDefinedStruct>(Recipes->RowStruct) : nullptr;
        const auto* Items = Field<FStructProperty>(Source, *IngredientsName);
        if (!Source || !Items || Items->Struct != FReditusRecipeItems::StaticStruct()) return;

        const auto* LegacyOutput = Field<FNameProperty>(Source, TEXT("CraftedItemID"));
        const auto* LegacyRecipe = Field<FMapProperty>(Source, TEXT("Recipe"));
        if (!LegacyOutput && !LegacyRecipe)
        {
            UE_LOG(LogTemp, Display, TEXT("REDITUS_RECIPE_FIELDS_ALREADY_REMOVED"));
            return;
        }
        if (!LegacyOutput || !LegacyRecipe) return;
        for (const auto& Row : Recipes->GetRowMap())
        {
            const auto& Entry = *Items->ContainerPtrToValuePtr<FReditusRecipeItems>(Row.Value);
            if (Entry.bMigratedFromItemIDs || !Entry.CraftedItem.IsNull() || Entry.Ingredients.Num() > 0) continue;
            UE_LOG(LogTemp, Error, TEXT("Recipe %s needs its recipe handles migrated before removing the old fields."),
                *Row.Key.ToString());
            return;
        }

        const FString Backup = FPaths::ProjectSavedDir() / TEXT("ReditusRecipeRows") /
            FDateTime::Now().ToString(TEXT("BeforeFieldRemoval_%Y%m%d_%H%M%S"));
        if (!Preserve(*Recipes, Backup) ||
            !FFileHelper::SaveStringToFile(Recipes->GetTableAsJSON(), *(Backup / TEXT("DT_Recipes.json"))))
        {
            UE_LOG(LogTemp, Error, TEXT("Could not back up DT_Recipes before removing its legacy fields."));
            return;
        }

        const FString Folder = FPackageName::GetLongPackagePath(Source->GetOutermost()->GetName());
        const FString Name(TEXT("S_RecipeDefinition"));
        if (FPackageName::DoesPackageExist(Folder / Name)) return;
        auto& Assets = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools")).Get();
        auto* RecipeType = Cast<UUserDefinedStruct>(Assets.DuplicateAsset(Name, Folder, Source));
        if (!RecipeType) return;
        const FName OutputName = LegacyOutput->GetFName();
        const FName RecipeName = LegacyRecipe->GetFName();
        TArray<FGuid> LegacyFields;
        for (const auto& Variable : FStructureEditorUtils::GetVarDesc(RecipeType))
        {
            if (Variable.VarName == OutputName || Variable.VarName == RecipeName)
                LegacyFields.Add(Variable.VarGuid);
        }
        if (LegacyFields.Num() != 2) return;
        for (const auto& FieldID : LegacyFields)
            if (!FStructureEditorUtils::RemoveVariable(RecipeType, FieldID)) return;

        TArray<TPair<const FProperty*, const FProperty*>> SharedFields;
        for (TFieldIterator<FProperty> Field(RecipeType); Field; ++Field)
        {
            const auto* Original = Source->FindPropertyByName(Field->GetFName());
            if (!Original || !Field->SameType(Original) || Field->ArrayDim != Original->ArrayDim) return;
            SharedFields.Emplace(Original, *Field);
        }

        auto Expected = RecordValues(*Recipes);
        for (auto& Row : Expected)
        {
            Row.Value.Remove(OutputName);
            Row.Value.Remove(RecipeName);
            if (Row.Value.Num() != SharedFields.Num()) return;
        }
        TStrongObjectPtr<UDataTable> Converted(NewObject<UDataTable>(GetTransientPackage(), NAME_None, RF_Transient));
        Converted->RowStruct = RecipeType;
        for (const auto& Row : Recipes->GetRowMap())
        {
            uint8* Destination = FDataTableEditorUtils::AddRow(Converted.Get(), Row.Key);
            if (!Destination) return;
            for (const auto& Field : SharedFields)
            {
                Field.Value->CopyCompleteValue(Field.Value->ContainerPtrToValuePtr<void>(Destination),
                    Field.Key->ContainerPtrToValuePtr<void>(Row.Value));
            }
            FStructOnScope Before(Source);
            FStructOnScope After(Source);
            const bool bBefore = UReditusRecipeLibrary::ReadRecipe(Recipes, Row.Key, Source, Before.GetStructMemory());
            const bool bAfter = UReditusRecipeLibrary::ReadRecipe(Converted.Get(), Row.Key, Source, After.GetStructMemory());
            if (bBefore != bAfter || (bBefore &&
                !Source->CompareScriptStruct(Before.GetStructMemory(), After.GetStructMemory(), PPF_None)))
            {
                UE_LOG(LogTemp, Error, TEXT("Removing legacy fields changed the crafting result for %s."),
                    *Row.Key.ToString());
                return;
            }
        }
        if (!HasOriginalValues(*Converted, Expected)) return;

        // Keep the original table object and row identities used by saves,
        // quest rewards, chest contents and shop inventories.
        Recipes->Modify();
        FDataTableEditorUtils::BroadcastPreChange(Recipes, FDataTableEditorUtils::EDataTableChangeInfo::RowList);
        const auto Problems = Recipes->CreateTableFromOtherTable(Converted.Get());
        FDataTableEditorUtils::BroadcastPostChange(Recipes, FDataTableEditorUtils::EDataTableChangeInfo::RowList);
        if (Problems.Num() != 0 || !HasOriginalValues(*Recipes, Expected)) return;
        RecipeType->MarkPackageDirty();
        Recipes->MarkPackageDirty();
        if (UEditorLoadingAndSavingUtils::SavePackages({RecipeType->GetOutermost(), Recipes->GetOutermost()}, true))
        {
            UE_LOG(LogTemp, Display, TEXT("REDITUS_RECIPE_FIELDS_REMOVED %d. Backup: %s"),
                Expected.Num(), *Backup);
        }
    }
}

static FAutoConsoleCommand InstallReditusRecipeItemRows(TEXT("Reditus.InstallRecipeItemRows"),
    TEXT("Back up existing recipe data and add the row pickers to DT_Recipes."),
    FConsoleCommandDelegate::CreateStatic(&InstallRecipeItemRows));

static FAutoConsoleCommand RemoveReditusLegacyRecipeFields(TEXT("Reditus.RemoveLegacyRecipeFields"),
    TEXT("Move DT_Recipes to its own row structure after verifying its current item references."),
    FConsoleCommandDelegate::CreateStatic(&RemoveLegacyRecipeFields));
