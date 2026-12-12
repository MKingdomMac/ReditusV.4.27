#include "AssetRegistryModule.h"
#include "Dom/JsonObject.h"
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "Engine/Level.h"
#include "Engine/LevelScriptBlueprint.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UObject/UnrealType.h"

namespace ReditusQuestNPCEditor { TSharedRef<FJsonObject> ExportBlueprint(const TCHAR* Path); }

void AuditReditusStoryMigration()
{
    if (GEditor && GEditor->PlayWorld) { UE_LOG(LogTemp, Error, TEXT("Stop Play before auditing story assets.")); return; }
    const FString Folder = FPaths::ProjectSavedDir() / TEXT("Temp/ReditusMigration");
    IFileManager::Get().MakeDirectory(*Folder, true);
    TSet<FString> Paths;
    FString SeedText;
    TArray<TSharedPtr<FJsonValue>> Seed;
    if (FFileHelper::LoadFileToString(SeedText, *(Folder / TEXT("legacy_quest_seed.json"))) &&
        FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(SeedText), Seed))
        for (const auto& Entry : Seed) Paths.Add(Entry->AsObject()->GetStringField(TEXT("path")));
    for (const TCHAR* Path : {
        TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/PlayerUnits/BP_PlayerUnitBase.BP_PlayerUnitBase"),
        TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/BP_UnitBase.BP_UnitBase"),
        TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleController.BP_BattleController"),
        TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Skills/HeroSkills/Odin/Bp_Fire3.Bp_Fire3")}) Paths.Add(Path);
    auto& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
    TArray<FAssetData> Assets;
    Registry.GetAssetsByPath(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Quests"), Assets, true);
    for (const auto& Asset : Assets) if (Asset.AssetClass == TEXT("Blueprint")) Paths.Add(Asset.ObjectPath.ToString());
    Registry.GetAssetsByClass(TEXT("LevelSequence"), Assets, true);
    for (const auto& Asset : Assets)
        if (Asset.PackageName.ToString().StartsWith(TEXT("/Game/")))
            if (auto* Sequence = Asset.GetAsset())
                if (auto* Field = FindFProperty<FObjectPropertyBase>(Sequence->GetClass(), TEXT("DirectorBlueprint")))
                    if (auto* BP = Cast<UBlueprint>(Field->GetObjectPropertyValue_InContainer(Sequence))) Paths.Add(BP->GetPathName());

    auto Document = MakeShared<FJsonObject>();
    TArray<TSharedPtr<FJsonValue>> Blueprints, Levels;
    Registry.GetAssetsByClass(UWorld::StaticClass()->GetFName(), Assets, true);
    for (const auto& Asset : Assets)
    {
        if (!Asset.PackageName.ToString().StartsWith(TEXT("/Game/maps/"))) continue;
        auto* World = Cast<UWorld>(Asset.GetAsset());
        if (!World || !World->PersistentLevel) continue;
        auto Level = MakeShared<FJsonObject>();
        Level->SetStringField(TEXT("Path"), World->GetPathName());
        if (UBlueprint* BP = World->PersistentLevel->GetLevelScriptBlueprint(true)) Paths.Add(BP->GetPathName());
        TArray<TSharedPtr<FJsonValue>> Actors;
        for (auto* Actor : World->PersistentLevel->Actors)
        {
            if (!Actor) continue;
            auto J = MakeShared<FJsonObject>();
            J->SetStringField(TEXT("Path"), Actor->GetPathName());
            J->SetStringField(TEXT("Class"), Actor->GetClass()->GetPathName());
            auto Values = MakeShared<FJsonObject>();
            for (TFieldIterator<FProperty> It(Actor->GetClass()); It; ++It)
                if (It->HasAnyPropertyFlags(CPF_Edit))
                {
                    FString Value;
                    It->ExportTextItem(Value, It->ContainerPtrToValuePtr<void>(Actor), nullptr, Actor, PPF_None);
                    if (It->GetName().Contains(TEXT("quest"), ESearchCase::IgnoreCase) || Value.Contains(TEXT("/Blueprints/Quests/")))
                        Values->SetStringField(It->GetName(), Value);
                }
            if (Values->Values.Num()) { J->SetObjectField(TEXT("Values"), Values); Actors.Add(MakeShared<FJsonValueObject>(J)); }
        }
        Level->SetArrayField(TEXT("QuestActors"), Actors); Levels.Add(MakeShared<FJsonValueObject>(Level));
    }
    for (const FString& Path : Paths) Blueprints.Add(MakeShared<FJsonValueObject>(ReditusQuestNPCEditor::ExportBlueprint(*Path)));
    Document->SetArrayField(TEXT("Blueprints"), Blueprints);
    Document->SetArrayField(TEXT("Levels"), Levels);
    FString Text;
    FJsonSerializer::Serialize(Document, TJsonWriterFactory<>::Create(&Text));
    FFileHelper::SaveStringToFile(Text, *(Folder / TEXT("current_story_audit.json")));
    UE_LOG(LogTemp, Display, TEXT("REDITUS_STORY_AUDIT_COMPLETE: %d Blueprints, %d maps. No assets modified."), Blueprints.Num(), Levels.Num());
}

static FAutoConsoleCommand ReditusStoryAuditCommand(TEXT("Reditus.AuditStoryMigration"),
    TEXT("Read-only quest, level Blueprint and sequence-director audit in Saved/Temp/ReditusMigration."),
    FConsoleCommandDelegate::CreateStatic(&AuditReditusStoryMigration));
