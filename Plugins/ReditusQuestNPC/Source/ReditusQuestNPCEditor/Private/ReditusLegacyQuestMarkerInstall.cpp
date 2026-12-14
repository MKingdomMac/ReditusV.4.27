#include "AssetRegistry/AssetRegistryModule.h"
#include "Editor.h"
#include "EdGraph/EdGraph.h"
#include "Engine/Blueprint.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "FileHelpers.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "K2Node_MakeStruct.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "ReditusLegacyQuestMarkerComponent.h"
#include "ReditusQuestCatalog.h"
#include "ReditusQuestSystemTypes.h"

namespace
{
    bool HasLegacyMarker(UBlueprint* Blueprint)
    {
        for (UBlueprint* Current = Blueprint; Current; Current = Current->ParentClass
            ? Cast<UBlueprint>(Current->ParentClass->ClassGeneratedBy) : nullptr)
        {
            if (!Current->SimpleConstructionScript) continue;
            for (const auto* Node : Current->SimpleConstructionScript->GetAllNodes())
                if (Node->ComponentClass == UReditusLegacyQuestMarkerComponent::StaticClass()) return true;
        }
        return false;
    }

    FDataTableRowHandle FindQuest(UBlueprint& Blueprint)
    {
        // This base reads its quest class from the placed actor. Its other
        // hard-wired rows are dialogue prerequisites, not its displayed quest.
        if (Blueprint.GetFName() == TEXT("BP_MainQuestNPC")) return {};
        FDataTableRowHandle FirstSideQuest;
        TArray<UEdGraph*> Graphs;
        Blueprint.GetAllGraphs(Graphs);
        for (const auto* Graph : Graphs)
        {
            for (const auto* Node : Graph->Nodes)
            {
                const auto* MakeRow = Cast<UK2Node_MakeStruct>(Node);
                if (!MakeRow || MakeRow->StructType != FDataTableRowHandle::StaticStruct()) continue;
                const auto* TablePin = MakeRow->FindPin(TEXT("DataTable"));
                const auto* RowPin = MakeRow->FindPin(TEXT("RowName"));
                const auto* Table = TablePin ? Cast<UDataTable>(TablePin->DefaultObject) : nullptr;
                if (!RowPin || !Table || RowPin->DefaultValue.EndsWith(TEXT("_BP_QuestMountUp"))) continue;
                FDataTableRowHandle Handle;
                Handle.DataTable = Table;
                Handle.RowName = FName(*RowPin->DefaultValue);
                const auto* Definition = ReditusQuestCatalog::Definition(Handle);
                if (!Definition) continue;
                if (Definition->IsMainQuest) return Handle;
                if (FirstSideQuest.IsNull()) FirstSideQuest = Handle;
            }
        }
        return FirstSideQuest;
    }

    void InstallLegacyQuestMarkers()
    {
        if (!GEditor || GEditor->PlayWorld) return;
        auto& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
        TMap<FName, bool> Candidates;
        for (const bool bMain : {true, false})
        {
            TArray<FName> Referencers;
            Registry.GetReferencers(FName(bMain ? TEXT("/MinimapPlugin/Textures/Icons/T_Icon_Quest1") :
                TEXT("/MinimapPlugin/Textures/Icons/T_Icon_Quest2")), Referencers);
            for (FName Package : Referencers)
            {
                const FString Path = Package.ToString();
                if (Path.StartsWith(TEXT("/Game/OverworldBlueprints/NPCs/")) ||
                    Path.StartsWith(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Interactables/LevelStoryInteractables/")))
                    Candidates.FindOrAdd(Package, bMain);
            }
        }

        struct FTarget
        {
            UBlueprint* Blueprint = nullptr;
            bool Main = false;
        };
        TArray<FTarget> Targets;
        const FString Backup = FPaths::ProjectSavedDir() / TEXT("ReditusQuestMarkers") /
            FDateTime::Now().ToString(TEXT("Before_%Y%m%d_%H%M%S"));
        for (const auto& Entry : Candidates)
        {
            const FString Package = Entry.Key.ToString();
            const FString Path = Package + TEXT(".") + FPackageName::GetLongPackageAssetName(Package);
            auto* Blueprint = LoadObject<UBlueprint>(nullptr, *Path);
            if (!Blueprint || !Blueprint->SimpleConstructionScript || HasLegacyMarker(Blueprint)) continue;
            FString Source;
            if (!FPackageName::DoesPackageExist(Package, nullptr, &Source)) return;
            const FString Target = Backup / Package.Mid(1) + FPaths::GetExtension(Source, true);
            IFileManager::Get().MakeDirectory(*FPaths::GetPath(Target), true);
            if (IFileManager::Get().Copy(*Target, *Source, false) != COPY_OK) return;
            Targets.Add({Blueprint, Entry.Value});
        }
        const auto InheritanceDepth = [](const UBlueprint* Blueprint)
        {
            int32 Depth = 0;
            for (const UClass* Class = Blueprint->ParentClass; Class; Class = Class->GetSuperClass()) ++Depth;
            return Depth;
        };
        Targets.Sort([&InheritanceDepth](const FTarget& A, const FTarget& B)
        {
            return InheritanceDepth(A.Blueprint) < InheritanceDepth(B.Blueprint);
        });
        int32 Installed = 0;
        for (const auto& Target : Targets)
        {
            UBlueprint* Blueprint = Target.Blueprint;
            if (HasLegacyMarker(Blueprint)) continue;
            Blueprint->Modify();
            auto* Script = Blueprint->SimpleConstructionScript;
            Script->Modify();
            auto* Node = Script->CreateNode(UReditusLegacyQuestMarkerComponent::StaticClass(), TEXT("ReditusQuestMarker"));
            auto* Marker = CastChecked<UReditusLegacyQuestMarkerComponent>(Node->ComponentTemplate);
            Marker->Quest = FindQuest(*Blueprint);
            Marker->MainQuest = Target.Main;
            Marker->ShowAboveCharacter = Blueprint->GetPathName().StartsWith(TEXT("/Game/OverworldBlueprints/NPCs/"));
            Script->AddNode(Node);
            FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
            FKismetEditorUtilities::CompileBlueprint(Blueprint);
            if (Blueprint->Status == BS_Error ||
                !UEditorLoadingAndSavingUtils::SavePackages({Blueprint->GetOutermost()}, true))
            {
                UE_LOG(LogTemp, Error, TEXT("Could not save quest marker on %s. Backup: %s"), *Blueprint->GetPathName(), *Backup);
                return;
            }
            ++Installed;
        }
        UE_LOG(LogTemp, Display, TEXT("REDITUS_LEGACY_QUEST_MARKERS_SAVED %d. Backup: %s"), Installed, *Backup);
    }
}

static FAutoConsoleCommand InstallReditusLegacyQuestMarkers(TEXT("Reditus.InstallLegacyQuestMarkers"),
    TEXT("Add the shared quest marker to legacy quest NPC and objective Blueprint templates."),
    FConsoleCommandDelegate::CreateStatic(&InstallLegacyQuestMarkers));
