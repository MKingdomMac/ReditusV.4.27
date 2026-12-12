#include "ReditusStoryQuestLibrary.h"
#include "ReditusQuestAsset.h"
#include "ReditusQuestCatalog.h"
#include "ReditusQuestGraph.h"
#include "ReditusQuestGraphCompiler.h"
#include "Dom/JsonObject.h"
#include "Editor.h"
#include "Engine/DataTable.h"
#include "Engine/Blueprint.h"
#include "EdGraphSchema_K2.h"
#include "K2Node_CallFunction.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "FileHelpers.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/MetaData.h"
#include "UObject/Package.h"

namespace
{
    bool ResolveSavedItem(const FString& Path,FReditusQuestItemAmount& Item)
    {
        const TCHAR* Catalog=nullptr;
        if (Path.Contains(TEXT("/Items/Equipment/"))) { Catalog=TEXT("DT_Equipment"); Item.Kind=EReditusQuestItemKind::Equipment; }
        else if (Path.Contains(TEXT("/Items/UsableItems/"))) { Catalog=TEXT("DT_UsableItems"); Item.Kind=EReditusQuestItemKind::Usable; }
        else if (Path.Contains(TEXT("/Items/MiscItems/"))) { Catalog=TEXT("DT_MiscItems"); Item.Kind=EReditusQuestItemKind::Misc; }
        else if (Path.Contains(TEXT("/Items/KeyItems/"))) { Catalog=TEXT("DT_KeyItems"); Item.Kind=EReditusQuestItemKind::KeyItem; }
        if (!Catalog) return false;
        auto* Class=LoadClass<UObject>(nullptr,*Path); if (!Class) return false;
        FString ID=Class->GetName(); ID.RemoveFromEnd(TEXT("_C")); ID.RemoveFromStart(TEXT("BP_"),ESearchCase::IgnoreCase);
        // This key-item catalog's existing row is WidowMaker; its equipment
        // reward has the same ID in a different, explicitly selected catalog.
        if (Class->GetFName()==TEXT("BP_WidowMakerKeyItem_C")) ID=TEXT("WidowMaker");
        const FString TablePath=FString(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/"))+Catalog+TEXT(".")+Catalog;
        Item.ItemRow.DataTable=LoadObject<UDataTable>(nullptr,*TablePath); Item.ItemRow.RowName=FName(*ID);
        return Item.ItemRow.DataTable && Item.ItemRow.DataTable->GetRowMap().Contains(Item.ItemRow.RowName);
    }
    struct FRecovery
    {
        UReditusQuestAsset* Quest=nullptr;
        UReditusQuestGraphNode* Stage=nullptr;
        FReditusQuestItemAmount Requirement;
        TArray<FReditusQuestItemAmount> Rewards;
        bool HasRequirement=false;
    };
    void RecoverStoryItemData()
    {
        if (GEditor && GEditor->PlayWorld) { UE_LOG(LogTemp,Error,TEXT("Stop Play before recovering story item data.")); return; }
        FString Text; TSharedPtr<FJsonObject> Audit;
        if (!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectSavedDir()/TEXT("Temp/ReditusMigration/legacy_saved_payloads.json"))) ||
            !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Audit)) return;
        auto* Mapping=UReditusStoryQuestLibrary::Registry(); if (!Mapping) return;
        const FName Version(TEXT("ReditusSavedItemRecovery"));
        TArray<FRecovery> Changes; TSet<UPackage*> Packages; int32 Requirements=0,RewardEntries=0;
        for (const auto& Value:Audit->GetArrayField(TEXT("Quests")))
        {
            const auto J=Value->AsObject(); const FName ID(*J->GetStringField(TEXT("QuestID")));
            const auto* Row=Mapping->FindRow<FReditusStoryQuestMigrationRow>(ID,TEXT("Saved item recovery"));
            if (!Row || Row->OriginalQuest.ToSoftObjectPath().ToString()!=J->GetStringField(TEXT("Original"))) return;
            const auto* Catalog=Row->Quest.DataTable->FindRow<FReditusQuestCatalogRow>(Row->Quest.RowName,TEXT("Saved item recovery"));
            auto* Quest=Catalog ? Catalog->GraphQuest : nullptr;
            if (!Quest || !Quest->Compiled || !Quest->EditorGraph) return;
            if (Quest->GetOutermost()->GetMetaData()->GetValue(Quest,Version)==FString(TEXT("1"))) continue;
            FString Required;
            J->TryGetStringField(TEXT("SavedItemToCollect"),Required);
            const auto& Rewards=J->GetArrayField(TEXT("SavedRewardItems"));
            if (Required.IsEmpty() && Rewards.Num()==0) continue;
            if (Quest->Settings.Rewards.Items.Num() || Quest->Settings.TurnInItems.Num())
            { UE_LOG(LogTemp,Error,TEXT("Review existing item authoring before recovery: %s"),*ID.ToString()); return; }
            FRecovery Change; Change.Quest=Quest;
            if (!Required.IsEmpty())
            {
                if (!ResolveSavedItem(Required,Change.Requirement)) { UE_LOG(LogTemp,Error,TEXT("No current catalog row for saved requirement %s"),*Required); return; }
                for (auto* N:Quest->EditorGraph->Nodes) if (auto* Stage=Cast<UReditusQuestGraphNode>(N))
                    if (Stage->Kind==EReditusQuestGraphNodeKind::Stage && Stage->Stage.Objectives.Num()==1 &&
                        Stage->Stage.Objectives[0].ObjectiveID==TEXT("StoryProgress") && Stage->Stage.Objectives[0].Kind==EReditusQuestObjectiveKind::Custom) Change.Stage=Stage;
                if (!Change.Stage) { UE_LOG(LogTemp,Error,TEXT("Review edited objective before item recovery: %s"),*ID.ToString()); return; }
                Change.Requirement.Amount=Change.Stage->Stage.Objectives[0].RequiredCount;
                Change.HasRequirement=true; ++Requirements;
            }
            for (const auto& Reward:Rewards)
            {
                const auto Saved=Reward->AsObject(); FReditusQuestItemAmount Item;
                Item.Amount=static_cast<int32>(Saved->GetNumberField(TEXT("Amount")));
                if (Item.Amount<=0 || !ResolveSavedItem(Saved->GetStringField(TEXT("Item")),Item))
                { UE_LOG(LogTemp,Error,TEXT("No current catalog row for saved reward in %s"),*ID.ToString()); return; }
                const bool Equipment=Saved->GetStringField(TEXT("Field")).StartsWith(TEXT("equipment_"));
                if (Equipment!=(Item.Kind==EReditusQuestItemKind::Equipment)) return;
                Change.Rewards.Add(Item); ++RewardEntries;
            }
            Changes.Add(Change); Packages.Add(Quest->GetOutermost()); Packages.Add(Row->Quest.DataTable->GetOutermost());
        }
        const FString Backup=FPaths::ProjectSavedDir()/TEXT("ReditusStoryMigration")/FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"))/TEXT("SavedItemRecovery");
        for (auto* Package:Packages)
        {
            FString Source; if (!FPackageName::DoesPackageExist(Package->GetName(),nullptr,&Source)) return;
            const FString Dest=Backup/Package->GetName().Mid(1)+TEXT(".uasset");
            IFileManager::Get().MakeDirectory(*FPaths::GetPath(Dest),true);
            if (IFileManager::Get().Copy(*Dest,*Source,false)!=COPY_OK) return;
        }
        for (auto& Change:Changes)
        {
            Change.Quest->Modify(); Change.Quest->Settings.Rewards.Items=Change.Rewards;
            if (Change.HasRequirement)
            {
                Change.Stage->Modify(); auto& Task=Change.Stage->Stage.Objectives[0];
                Task.Kind=EReditusQuestObjectiveKind::CollectItem; Task.ItemRow=Change.Requirement.ItemRow;
                Task.ItemKind=Change.Requirement.Kind; Task.TargetID=NAME_None;
                Change.Quest->Settings.TurnInItems.Add(Change.Requirement);
            }
            FString Error;
            if (!ReditusQuestGraphCompiler::Compile(Change.Quest,Error))
            { UE_LOG(LogTemp,Error,TEXT("Saved item recovery did not compile: %s. No packages saved. Backup: %s"),*Error,*Backup); return; }
            Change.Quest->GetOutermost()->GetMetaData()->SetValue(Change.Quest,Version,TEXT("1")); Change.Quest->MarkPackageDirty();
        }
        const auto ToSave=Packages.Array();
        if (ToSave.Num() && !UEditorLoadingAndSavingUtils::SavePackages(ToSave,true)) return;
        UE_LOG(LogTemp,Display,TEXT("REDITUS_SAVED_STORY_ITEMS_RECOVERED: %d graphs, %d collection requirements, %d reward entries, all compiled/saved. Backup: %s"),Changes.Num(),Requirements,RewardEntries,*Backup);
    }
    FAutoConsoleCommand Recover(TEXT("Reditus.RecoverStoryItemData"),TEXT("Restore checked original collection requirements and item rewards into migrated graphs; back up, compile, save."),
        FConsoleCommandDelegate::CreateStatic(&RecoverStoryItemData));

    void RepairStoryItemGifts()
    {
        if (GEditor && GEditor->PlayWorld) return;
        FString Text; TArray<TSharedPtr<FJsonValue>> Audit;
        if (!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectSavedDir()/TEXT("Temp/ReditusMigration/story_item_gift_audit.json"))) ||
            !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Audit)) return;
        struct FGift { UBlueprint* BP; UK2Node_CallFunction* Call; UEdGraphPin* Current; UEdGraphPin* Legacy; FName ID; };
        TArray<FGift> Gifts; TSet<UBlueprint*> Blueprints;
        for (const auto& Value:Audit)
        {
            const auto J=Value->AsObject(); FReditusQuestItemAmount Item;
            if (!ResolveSavedItem(J->GetStringField(TEXT("original_item")),Item)) return;
            const FString Path=J->GetStringField(TEXT("blueprint"));
            LoadPackage(nullptr,*FPackageName::ObjectPathToPackageName(Path),LOAD_None);
            auto* BP=LoadObject<UBlueprint>(nullptr,*Path); UK2Node_CallFunction* Call=nullptr;
            if (BP)
            {
                TArray<UEdGraph*> Graphs; BP->GetAllGraphs(Graphs);
                for (auto* G:Graphs) for (auto* N:G->Nodes) if (N && N->NodeGuid.ToString(EGuidFormats::Digits)==J->GetStringField(TEXT("guid"))) Call=Cast<UK2Node_CallFunction>(N);
            }
            if (!Call) { UE_LOG(LogTemp,Error,TEXT("Story gift node no longer matches the audit.")); return; }
            UEdGraphPin* Current=nullptr; UEdGraphPin* Legacy=nullptr;
            for (auto* P:Call->Pins) if (P->Direction==EGPD_Input && P->PinName==FName(*J->GetStringField(TEXT("input"))))
            {
                if (P->PinType.PinCategory==UEdGraphSchema_K2::PC_Name) Current=P;
                if (P->PinType.PinCategory==UEdGraphSchema_K2::PC_Class && P->bOrphanedPin) Legacy=P;
            }
            if (Current && FName(*Current->DefaultValue)==Item.ItemRow.RowName && !Legacy) continue;
            if (!Current || !Legacy || Current->LinkedTo.Num() || Legacy->LinkedTo.Num() ||
                !Legacy->DefaultObject || Legacy->DefaultObject->GetPathName()!=J->GetStringField(TEXT("original_item")) ||
                (!Current->DefaultValue.IsEmpty() && FName(*Current->DefaultValue)!=NAME_None))
            { UE_LOG(LogTemp,Error,TEXT("Review edited gift input before changing %s"),*Path); return; }
            Gifts.Add({BP,Call,Current,Legacy,Item.ItemRow.RowName}); Blueprints.Add(BP);
        }
        const FString Backup=FPaths::ProjectSavedDir()/TEXT("ReditusStoryMigration")/FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"))/TEXT("StoryItemGifts");
        for (auto* BP:Blueprints)
        {
            FString Source; if (!FPackageName::DoesPackageExist(BP->GetOutermost()->GetName(),nullptr,&Source)) return;
            const FString Dest=Backup/BP->GetOutermost()->GetName().Mid(1)+TEXT(".")+FPaths::GetExtension(Source);
            IFileManager::Get().MakeDirectory(*FPaths::GetPath(Dest),true);
            if (IFileManager::Get().Copy(*Dest,*Source,false)!=COPY_OK) return;
        }
        for (const auto& Gift:Gifts)
        {
            Gift.BP->Modify(); Gift.Call->Modify(); Gift.Current->DefaultValue=Gift.ID.ToString();
            Gift.Call->RemovePin(Gift.Legacy);
        }
        TArray<UPackage*> Packages;
        for (auto* BP:Blueprints)
        {
            FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP); FKismetEditorUtilities::CompileBlueprint(BP);
            if (BP->Status==BS_Error) { UE_LOG(LogTemp,Error,TEXT("Story gift did not compile; no packages saved. Backup: %s"),*Backup); return; }
            BP->MarkPackageDirty(); Packages.AddUnique(BP->GetOutermost());
        }
        if (Packages.Num() && !UEditorLoadingAndSavingUtils::SavePackages(Packages,true)) return;
        UE_LOG(LogTemp,Display,TEXT("REDITUS_STORY_ITEM_GIFTS_SAVED: %d typed item IDs in %d Blueprints/levels. Backup: %s"),Gifts.Num(),Blueprints.Num(),*Backup);
    }
    FAutoConsoleCommand Gifts(TEXT("Reditus.RepairStoryItemGifts"),TEXT("Restore audited orphaned story reward literals to checked current item IDs, then compile/save."),
        FConsoleCommandDelegate::CreateStatic(&RepairStoryItemGifts));
}
