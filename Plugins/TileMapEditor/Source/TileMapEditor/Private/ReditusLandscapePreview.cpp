#include "CoreMinimal.h"
#include "AssetRegistryModule.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Landscape.h"
#include "LandscapeInfo.h"
#include "LandscapeLayerInfoObject.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionLandscapeLayerBlend.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"

namespace
{
    template<class T> T* Asset(const TCHAR* Name)
    {
        const FString Path=FString(TEXT("/Game/Reditus/Landscape/"))+Name;
        if (auto* Existing=LoadObject<T>(nullptr,*(Path+TEXT(".")+Name),nullptr,LOAD_NoWarn)) return Existing;
        auto* Package=CreatePackage(*Path);auto* Object=NewObject<T>(Package,Name,RF_Public|RF_Standalone|RF_Transactional);
        FAssetRegistryModule::AssetCreated(Object);return Object;
    }
    void CreatePreview()
    {
        if (!GEditor || GEditor->PlayWorld) { UE_LOG(LogTemp,Error,TEXT("Stop Play before creating a Landscape preview."));return; }
        const FString Map(TEXT("/Game/Reditus/Landscape/L_SquareTilePreview"));
        if (FPackageName::DoesPackageExist(Map)) { UE_LOG(LogTemp,Display,TEXT("Landscape preview already exists: %s. Existing edits were preserved."),*Map);return; }
        const auto* Current=GEditor->GetEditorWorldContext().World();
        if (Current && Current->GetOutermost()->IsDirty()) { UE_LOG(LogTemp,Warning,TEXT("Save the current map before creating the separate Landscape preview."));return; }
        IFileManager::Get().MakeDirectory(*(FPaths::ProjectContentDir()/TEXT("Reditus/Landscape")),true);
        auto* Material=Asset<UMaterial>(TEXT("M_SquareTilePreview"));
        if (!Material->Expressions.Num())
        {
            auto* Blend=NewObject<UMaterialExpressionLandscapeLayerBlend>(Material);
            FLayerBlendInput Ground;Ground.LayerName=TEXT("Ground");Ground.BlendType=LB_WeightBlend;Ground.ConstLayerInput=FVector(0.12f,0.16f,0.20f);Ground.PreviewWeight=1;
            FLayerBlendInput Tile;Tile.LayerName=TEXT("Tile");Tile.BlendType=LB_WeightBlend;Tile.ConstLayerInput=FVector(0.66f,0.39f,0.12f);
            Blend->Layers={Ground,Tile};Material->Expressions.Add(Blend);Material->SetShadingModel(MSM_Unlit);Material->EmissiveColor.Expression=Blend;
            Material->PostEditChange();Material->MarkPackageDirty();
        }
        auto* GroundInfo=Asset<ULandscapeLayerInfoObject>(TEXT("LI_Ground"));GroundInfo->LayerName=TEXT("Ground");GroundInfo->bNoWeightBlend=false;GroundInfo->MarkPackageDirty();
        auto* TileInfo=Asset<ULandscapeLayerInfoObject>(TEXT("LI_Tile"));TileInfo->LayerName=TEXT("Tile");TileInfo->bNoWeightBlend=false;TileInfo->MarkPackageDirty();
        if (!UEditorLoadingAndSavingUtils::SavePackages({Material->GetOutermost(),GroundInfo->GetOutermost(),TileInfo->GetOutermost()},true)) return;
        auto* World=UEditorLoadingAndSavingUtils::NewBlankMap(false);if (!World) return;
        auto* Landscape=World->SpawnActor<ALandscape>();
        Landscape->bCanHaveLayersContent=false;Landscape->LandscapeMaterial=Material;
        Landscape->SetActorRelativeScale3D(FVector(100,100,100));
        TArray<uint16> Heights;Heights.Init(32768,64*64);
        TMap<FGuid,TArray<uint16>> HeightData;HeightData.Add(FGuid(),Heights);
        FLandscapeImportLayerInfo Ground(TEXT("Ground"));Ground.LayerInfo=GroundInfo;Ground.LayerData.Init(255,64*64);
        FLandscapeImportLayerInfo Tile(TEXT("Tile"));Tile.LayerInfo=TileInfo;Tile.LayerData.Init(0,64*64);
        TMap<FGuid,TArray<FLandscapeImportLayerInfo>> Layers;Layers.Add(FGuid(),{Ground,Tile});
        Landscape->Import(FGuid::NewGuid(),0,0,63,63,1,63,HeightData,nullptr,Layers,ELandscapeImportAlphamapType::Additive);
        if (auto* Info=Landscape->GetLandscapeInfo())
        {
            Info->UpdateLayerInfoMap(Landscape);
            for (auto* Layer:{GroundInfo,TileInfo})
            {
                Landscape->EditorLayerSettings.Add(FLandscapeEditorLayerSettings(Layer));
                const int32 Index=Info->GetLayerInfoIndex(Layer->LayerName);
                if (Info->Layers.IsValidIndex(Index)) Info->Layers[Index].LayerInfoObj=Layer;
            }
        }
        // Label changes trigger Landscape PostEditChange; import must establish its GUID first.
        Landscape->SetActorLabel(TEXT("Square Tile Landscape Preview"));
        Landscape->PostEditChange();World->MarkPackageDirty();
        if (UEditorLoadingAndSavingUtils::SaveMap(World,Map))
        {
            GEditor->SelectNone(false,true);GEditor->SelectActor(Landscape,true,true);
            UE_LOG(LogTemp,Display,TEXT("REDITUS_LANDSCAPE_PREVIEW_SAVED: %s. Use Landscape > Paint > Circle > Tile, and enable Landscape Tiles in the main toolbar."),*Map);
        }
    }
    FAutoConsoleCommand Command(TEXT("Reditus.CreateLandscapeTilePreview"),TEXT("Create a separate native Landscape map, two editable paint layers and a sample material. Preserves existing preview edits."),FConsoleCommandDelegate::CreateStatic(&CreatePreview));
}
