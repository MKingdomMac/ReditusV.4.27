#include "ReditusLandscapeTiles.h"
#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "DrawDebugHelpers.h"
#include "Editor.h"
#include "EditorModeManager.h"
#include "EditorModes.h"
#include "EditorStyleSet.h"
#include "EditorViewportClient.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "LandscapeComponent.h"
#include "LandscapeEdMode.h"
#include "LandscapeEditorObject.h"
#include "LandscapeInfo.h"
#include "LandscapeLayerInfoObject.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Misc/ConfigCacheIni.h"
#include "ToolMenus.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

// UE4.27 does not export these two out-of-line virtuals. A derived brush's
// construction still emits the base vtable. Supply module-local fallbacks;
// FTileBrush always overrides and delegates strokes to the original native
// brush, which owns Landscape's real transaction flag and Undo operation.
void FLandscapeBrush::BeginStroke(float,float,FLandscapeTool* Tool)
{ if (GEditor) GEditor->BeginTransaction(Tool->GetDisplayName()); }
void FLandscapeBrush::EndStroke()
{ if (GEditor) GEditor->EndTransaction(); }

namespace ReditusLandscapeTiles
{
    static bool Enabled=false;
    static int32 TileQuads=8;
    static bool JaggedPathEdge=true;
    static int32 DiagonalCut=0;
    static FDelegateHandle Ticker;
    static FDelegateHandle MenuCallback;
    static FDelegateHandle MapOpened;
    static FDelegateHandle PreSaveWorld;
    static bool RefreshOpenedMap = true;
    static const TCHAR* Section=TEXT("Reditus.LandscapeTiles");
    static const FString TileWeightmapPrefix(TEXT("SquareTileWeightmap_"));
    static const FName PathShapeLayer(TEXT("PathTileShapes"));
    static TSet<const FLandscapeBrush*> Wrapped;

    static bool IsPathShapeTarget(const FLandscapeToolTarget& Target)
    {
        const auto* Layer = Target.LayerInfo.Get();
        return Layer && Layer->LayerName == PathShapeLayer;
    }

    static float PathShapeWeight(int32 Cut, bool Jagged)
    {
        // M_RediitCamp_Landscape decodes the same byte values from the shape layer.
        const int32 Shape = Cut * 2 + int32(Jagged);
        return (16.f + 24.f * Shape + .25f) / 255.f;
    }

    static bool UsesTileWeightmap(const FLandscapeToolTarget& Target)
    {
        const auto* Layer = Target.LayerInfo.Get();
        const auto* Info = Target.LandscapeInfo.Get();
        const auto* Proxy = Info ? Info->GetLandscapeProxy() : nullptr;
        UMaterialInterface* Material = Proxy ? Proxy->GetLandscapeMaterial() : nullptr;
        UTexture* Texture = nullptr;
        return Layer && Layer->bNoWeightBlend && Material && Material->GetTextureParameterValue(
            FMaterialParameterInfo(FName(*(TileWeightmapPrefix + Layer->LayerName.ToString()))), Texture);
    }

    // Landscape can place a layer at a different texture index on each component.
    // Bind the existing weightmap under the parameter used by the tile material.
    // Landscape owns the texture contents and the LayerMask_<name> channel mask.
    static void SyncTileWeightmaps(UWorld* World)
    {
        if (!World || World->WorldType != EWorldType::Editor || !GEngine) return;

        TMap<UMaterial*, TArray<FMaterialParameterInfo>> ParametersByMaterial;
        for (TActorIterator<ALandscapeProxy> It(World); It; ++It)
        {
            for (ULandscapeComponent* Component : It->LandscapeComponents)
            {
                if (!Component) continue;

                const auto& Allocations = Component->GetWeightmapLayerAllocations();
                const auto& Weightmaps = Component->GetWeightmapTextures();
                for (UMaterialInstanceConstant* Instance : Component->MaterialInstances)
                {
                    UMaterial* Material = Instance ? Instance->GetMaterial() : nullptr;
                    if (!Material) continue;

                    auto* Parameters = ParametersByMaterial.Find(Material);
                    if (!Parameters)
                    {
                        TArray<FMaterialParameterInfo> Names;
                        TArray<FGuid> Guids;
                        Material->GetAllTextureParameterInfo(Names, Guids);
                        Names.RemoveAll([](const FMaterialParameterInfo& Parameter)
                        {
                            return Parameter.Association != GlobalParameter ||
                                !Parameter.Name.ToString().StartsWith(TileWeightmapPrefix);
                        });
                        Parameters = &ParametersByMaterial.Add(Material, MoveTemp(Names));
                    }

                    for (const FMaterialParameterInfo& Parameter : *Parameters)
                    {
                        const FName LayerName(*Parameter.Name.ToString().Mid(TileWeightmapPrefix.Len()));
                        const auto* Allocation = Allocations.FindByPredicate([LayerName](const FWeightmapLayerAllocationInfo& Entry)
                        {
                            return Entry.LayerInfo && Entry.LayerInfo->LayerName == LayerName;
                        });
                        UTexture* Texture = Allocation && Weightmaps.IsValidIndex(Allocation->WeightmapTextureIndex)
                            ? Weightmaps[Allocation->WeightmapTextureIndex] : GEngine->WeightMapPlaceholderTexture;
                        UTexture* Current = nullptr;
                        Instance->GetTextureParameterValue(Parameter, Current);
                        if (Texture && Current != Texture)
                        {
                            Instance->SetTextureParameterValueEditorOnly(Parameter, Texture);
                            Component->MarkPackageDirty();
                        }
                    }
                }
            }
        }
    }

    static FIntPoint Cell(FVector2D Position,int32 Size)
    { return FIntPoint(FMath::FloorToInt(Position.X/Size),FMath::FloorToInt(Position.Y/Size)); }

    // Sample the whole dragged segment, including intermediate cells on a fast stroke.
    static void AddSegment(TSet<FIntPoint>& Cells,FVector2D From,FVector2D To,int32 Size)
    {
        const int32 Steps=FMath::Clamp(FMath::CeilToInt((To-From).GetAbsMax()/FMath::Max(0.5f,Size*0.25f)),1,8192);
        for (int32 I=0;I<=Steps;++I) Cells.Add(Cell(FMath::Lerp(From,To,float(I)/Steps),Size));
    }

    static FLandscapeBrushData Mask(const TSet<FIntPoint>& Cells,int32 Size,FIntRect Extent)
    {
        FIntRect Bounds(0,0,0,0);
        for (const auto C:Cells)
        {
            FIntRect Tile(C*Size,(C+FIntPoint(1,1))*Size);Tile.Clip(Extent);
            if (Tile.Width()<=0 || Tile.Height()<=0) continue;
            if (Bounds.Width()<=0 || Bounds.Height()<=0) Bounds=Tile;
            else { Bounds.Min=Bounds.Min.ComponentMin(Tile.Min);Bounds.Max=Bounds.Max.ComponentMax(Tile.Max); }
        }
        if (Bounds.Width()<=0 || Bounds.Height()<=0 || int64(Bounds.Width())*Bounds.Height()>4*1024*1024) return FLandscapeBrushData();
        FLandscapeBrushData Data(Bounds);
        for (const auto C:Cells)
        {
            FIntRect Tile(C*Size,(C+FIntPoint(1,1))*Size);Tile.Clip(Bounds);
            if (Tile.Width()<=0 || Tile.Height()<=0) continue;
            for (int32 Y=Tile.Min.Y;Y<Tile.Max.Y;++Y)
                for (int32 X=Tile.Min.X;X<Tile.Max.X;++X) *Data.GetDataPtr(FIntPoint(X,Y))=1.f;
        }
        return Data;
    }

    class FTileBrush final : public FLandscapeBrush
    {
        FEdModeLandscape* Mode;
        FLandscapeBrush* Original;
        FVector2D Mouse=FVector2D::ZeroVector,Previous=FVector2D::ZeroVector;
        bool WasSquare=false;
        float PenPressure=1.f;
        struct FPaintSettings
        {
            TWeakObjectPtr<ULandscapeEditorObject> Settings;
            float Strength;
            float Target;
            bool UseTarget;
        };
        TOptional<FPaintSettings> SavedPaintSettings;

        void RestorePaintSettings()
        {
            if (!SavedPaintSettings.IsSet()) return;
            if (auto* Settings = SavedPaintSettings->Settings.Get())
            {
                Settings->ToolStrength = SavedPaintSettings->Strength;
                Settings->WeightTargetValue = SavedPaintSettings->Target;
                Settings->bUseWeightTargetValue = SavedPaintSettings->UseTarget;
            }
            SavedPaintSettings.Reset();
        }

        bool Square() const
        {
            return Enabled && Mode->CurrentTool && FName(Mode->CurrentTool->GetToolName())==TEXT("Paint")
                && Mode->CurrentToolTarget.TargetType==ELandscapeToolTargetType::Weightmap;
        }

        int32 StampSize() const
        {
            // A diagonal cuts a single quad so each painted corner is independently editable.
            return DiagonalCut != 0 && IsPathShapeTarget(Mode->CurrentToolTarget) ? 1 : TileQuads;
        }
    public:
        FTileBrush(FEdModeLandscape* InMode,FLandscapeBrush* InOriginal):Mode(InMode),Original(InOriginal) { Wrapped.Add(this); }
        virtual ~FTileBrush() override { RestorePaintSettings();Wrapped.Remove(this);delete Original; }
        void Unwrap()
        {
            for (auto& Set:Mode->LandscapeBrushSets) for (auto*& Brush:Set.Brushes) if (Brush==this) Brush=Original;
            if (Mode->CurrentBrush==this) Mode->CurrentBrush=Original;
            Original=nullptr;
        }
        virtual const TCHAR* GetBrushName() override { return Original->GetBrushName(); }
        virtual FText GetDisplayName() override { return Square() ? NSLOCTEXT("ReditusLandscape","SquareTiles","Square Tiles") : Original->GetDisplayName(); }
        virtual ELandscapeBrushType GetBrushType() override { return Original->GetBrushType(); }
        virtual UMaterialInterface* GetBrushMaterial() override { return Square() ? nullptr : Original->GetBrushMaterial(); }
        virtual TOptional<bool> InputKey(FEditorViewportClient* C,FViewport* V,FKey K,EInputEvent E) override
        {
            PenPressure = V && V->IsPenActive() ? V->GetTabletPressure() : 1.f;
            return Original->InputKey(C,V,K,E);
        }
        virtual void EnterBrush() override { Original->EnterBrush(); }
        virtual void LeaveBrush() override { RestorePaintSettings();Original->LeaveBrush();WasSquare=false; }
        virtual void MouseMove(float X,float Y) override { Mouse=FVector2D(X,Y);Original->MouseMove(X,Y); }
        virtual void BeginStroke(float X,float Y,FLandscapeTool* Tool) override
        {
            Previous=Mouse=FVector2D(X,Y);
            Original->BeginStroke(X,Y,Tool);
            if (Square() && UsesTileWeightmap(Mode->CurrentToolTarget))
            {
                auto* Settings = Mode->UISettings;
                SavedPaintSettings = FPaintSettings{Settings, Settings->ToolStrength,
                    Settings->WeightTargetValue, Settings->bUseWeightTargetValue};
            }
        }
        virtual void EndStroke() override
        {
            RestorePaintSettings();
            Original->EndStroke();
        }
        virtual void Tick(FEditorViewportClient* C,float Delta) override
        {
            PenPressure = C && C->Viewport && C->Viewport->IsPenActive() ? C->Viewport->GetTabletPressure() : 1.f;
            const bool Active=Square();
            if (Active)
            {
                if (!WasSquare) Original->LeaveBrush();
                auto* Info=Mode->CurrentToolTarget.LandscapeInfo.Get();
                auto* Proxy=Info ? Info->GetLandscapeProxy() : nullptr;
                if (Proxy)
                {
                    const int32 Size=StampSize();
                    const FIntPoint Grid=Cell(Mouse,Size)*Size;
                    const FTransform Transform=Proxy->LandscapeActorToWorld();
                    FVector Corners[4];
                    for (int32 I=0;I<4;++I)
                    {
                        FVector P=Transform.TransformPosition(FVector(Grid.X+(I==1 || I==2 ? Size : 0),Grid.Y+(I>=2 ? Size : 0),0));
                        FHitResult Hit;FCollisionQueryParams Query(SCENE_QUERY_STAT(ReditusTilePreview),true);
                        if (Proxy->GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0,0,100000),P-FVector(0,0,100000),ECC_Visibility,Query)) P.Z=Hit.Location.Z;
                        Corners[I]=P+FVector(0,0,3);
                    }
                    for (int32 I=0;I<4;++I) DrawDebugLine(Proxy->GetWorld(),Corners[I],Corners[(I+1)%4],FColor(255,210,65),false,-1,0,2.f);
                    if (DiagonalCut != 0 && IsPathShapeTarget(Mode->CurrentToolTarget))
                    {
                        // Mark the two edges of the corner being cut and the resulting diagonal.
                        const int32 RemovedCorner = DiagonalCut - 1;
                        const int32 Before = (RemovedCorner + 3) % 4;
                        const int32 After = (RemovedCorner + 1) % 4;
                        DrawDebugLine(Proxy->GetWorld(), Corners[Before], Corners[After], FColor::Cyan, false, -1, 0, 2.f);
                        DrawDebugLine(Proxy->GetWorld(), Corners[Before], Corners[RemovedCorner], FColor::Red, false, -1, 0, 1.f);
                        DrawDebugLine(Proxy->GetWorld(), Corners[RemovedCorner], Corners[After], FColor::Red, false, -1, 0, 1.f);
                    }
                }
            }
            else { if (WasSquare) Original->EnterBrush();Original->Tick(C,Delta); }
            WasSquare=Active;
        }
        virtual FLandscapeBrushData ApplyBrush(const TArray<FLandscapeToolInteractorPosition>& Positions) override
        {
            if (!Square())
            {
                RestorePaintSettings();
                return Original->ApplyBrush(Positions);
            }
            auto* Info=Mode->CurrentToolTarget.LandscapeInfo.Get();
            int32 X1,Y1,X2,Y2;
            if (!Info || !Info->GetLandscapeExtent(X1,Y1,X2,Y2)) return FLandscapeBrushData();
            const int32 Size=StampSize();
            const bool bShapeStamp = SavedPaintSettings.IsSet() && IsPathShapeTarget(Mode->CurrentToolTarget);
            TSet<FIntPoint> Cells;
            for (const auto& P:Positions) { AddSegment(Cells,Previous,P.Position,Size);Previous=P.Position; }
            if (!Positions.Num()) Cells.Add(Cell(Mouse,Size));
            auto Data=Mask(Cells,Size,FIntRect(X1,Y1,X2+1,Y2+1));
            if (Data && SavedPaintSettings.IsSet() && Positions.Num())
            {
                // Native Paint reads these settings after ApplyBrush returns.
                // Use its target value to stamp solid cells and erase with Shift.
                // Pen pressure must not interpolate between different shape codes.
                Mode->UISettings->ToolStrength = bShapeStamp && PenPressure > SMALL_NUMBER ? 1.f / PenPressure : 1.f;
                Mode->UISettings->bUseWeightTargetValue = true;
                Mode->UISettings->WeightTargetValue = Positions.Last().bModifierPressed ? 0.f :
                    (bShapeStamp ? PathShapeWeight(DiagonalCut, JaggedPathEdge) : 1.f);
            }
            if (Data && Mode->UISettings->bUseSelectedRegion && Info->SelectedRegion.Num())
            {
                const FIntRect Bounds=Data.GetBounds();
                for (int32 Y=Bounds.Min.Y;Y<Bounds.Max.Y;++Y) for (int32 X=Bounds.Min.X;X<Bounds.Max.X;++X)
                {
                    float Amount=Info->SelectedRegion.FindRef(FIntPoint(X,Y));
                    if (Mode->UISettings->bUseNegativeMask) Amount=1.f-Amount;
                    if (bShapeStamp) Amount = Amount >= .5f ? 1.f : 0.f;
                    *Data.GetDataPtr(FIntPoint(X,Y))*=Amount;
                }
            }
            return Data;
        }
    };

    static bool Install(float)
    {
        auto* Mode=static_cast<FEdModeLandscape*>(GLevelEditorModeTools().GetActiveMode(FBuiltinEditorModes::EM_Landscape));
        if (GEditor && !GEditor->PlayWorld && (Mode || RefreshOpenedMap))
        {
            SyncTileWeightmaps(GEditor->GetEditorWorldContext().World());
            RefreshOpenedMap = false;
        }
        if (Mode)
            for (auto& Set:Mode->LandscapeBrushSets) if (Set.BrushSetName==TEXT("BrushSet_Circle"))
                for (auto*& Brush:Set.Brushes) if (Brush && !Wrapped.Contains(Brush))
                {
                    auto* Replacement=new FTileBrush(Mode,Brush);
                    if (Mode->CurrentBrush==Brush) Mode->CurrentBrush=Replacement;
                    Brush=Replacement;
                }
        return true;
    }
    static void SaveSettings()
    {
        GConfig->SetBool(Section,TEXT("Enabled"),Enabled,GEditorPerProjectIni);
        GConfig->SetInt(Section,TEXT("TileQuads"),TileQuads,GEditorPerProjectIni);
        GConfig->SetBool(Section,TEXT("JaggedPathEdge"),JaggedPathEdge,GEditorPerProjectIni);
        GConfig->SetInt(Section,TEXT("PathDiagonalCut"),DiagonalCut,GEditorPerProjectIni);
        GConfig->Flush(false,GEditorPerProjectIni);
    }
    static TSharedRef<SWidget> Menu()
    {
        static const TArray<TSharedPtr<FText>> CutOptions
        {
            MakeShared<FText>(NSLOCTEXT("ReditusLandscape","CutNone","None")),
            MakeShared<FText>(NSLOCTEXT("ReditusLandscape","CutMinusXMinusY","-X, -Y corner")),
            MakeShared<FText>(NSLOCTEXT("ReditusLandscape","CutPlusXMinusY","+X, -Y corner")),
            MakeShared<FText>(NSLOCTEXT("ReditusLandscape","CutPlusXPlusY","+X, +Y corner")),
            MakeShared<FText>(NSLOCTEXT("ReditusLandscape","CutMinusXPlusY","-X, +Y corner")),
        };
        return SNew(SBox).WidthOverride(290).Padding(12)
        [SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,10)
            [SNew(SCheckBox).IsChecked_Lambda([] { return Enabled ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
                .OnCheckStateChanged_Lambda([](ECheckBoxState S) { Enabled=S==ECheckBoxState::Checked;SaveSettings(); })
                [SNew(STextBlock).Text(NSLOCTEXT("ReditusLandscape","Enable","Square grid painting"))]]
            +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(NSLOCTEXT("ReditusLandscape","Size","Tile size (Landscape quads)"))]
            +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,10)
            [SNew(SSpinBox<int32>).MinValue(1).MaxValue(256).Value_Lambda([] { return TileQuads; })
                .OnValueCommitted_Lambda([](int32 V,ETextCommit::Type) { TileQuads=FMath::Clamp(V,1,256);SaveSettings(); })]
            +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)
            [SNew(STextBlock).AutoWrapText(true).Text(NSLOCTEXT("ReditusLandscape","Help","Use Landscape Paint with a Circle brush. Shift erases the selected layer."))]
            +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,4)
            [SNew(STextBlock).AutoWrapText(true).Text(NSLOCTEXT("ReditusLandscape","PathShapesHelp","These options apply when painting the PathTileShapes layer."))]
            +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,6)
            [SNew(SCheckBox).IsEnabled_Lambda([] { return Enabled; })
                .IsChecked_Lambda([] { return JaggedPathEdge ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
                .OnCheckStateChanged_Lambda([](ECheckBoxState State) { JaggedPathEdge=State==ECheckBoxState::Checked;SaveSettings(); })
                [SNew(STextBlock).Text(NSLOCTEXT("ReditusLandscape","JaggedPathEdge","Jagged path edges"))]]
            +SVerticalBox::Slot().AutoHeight()
            [SNew(STextBlock).Text(NSLOCTEXT("ReditusLandscape","DiagonalCut","Diagonal cut"))]
            +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,6)
            [SNew(SComboBox<TSharedPtr<FText>>).IsEnabled_Lambda([] { return Enabled; })
                .OptionsSource(&CutOptions).InitiallySelectedItem(CutOptions[DiagonalCut])
                .OnGenerateWidget_Lambda([](TSharedPtr<FText> Text) { return SNew(STextBlock).Text(*Text); })
                .OnSelectionChanged_Lambda([](TSharedPtr<FText> Text,ESelectInfo::Type)
                {
                    const int32 Index = CutOptions.IndexOfByKey(Text);
                    if (Index != INDEX_NONE) { DiagonalCut=Index;SaveSettings(); }
                })
                [SNew(STextBlock).Text_Lambda([] { return *CutOptions[DiagonalCut]; })]]
            +SVerticalBox::Slot().AutoHeight()
            [SNew(STextBlock).AutoWrapText(true).Text(NSLOCTEXT("ReditusLandscape","DiagonalCutHelp","Diagonal cuts affect one landscape quad. The red sides mark the corner being removed."))]
        ];
    }
    static void RegisterMenu()
    {
        FToolMenuOwnerScoped Owner(TEXT("ReditusLandscapeTiles"));
        auto* Toolbar=UToolMenus::Get()->ExtendMenu(TEXT("LevelEditor.LevelEditorToolBar"));
        Toolbar->FindOrAddSection(TEXT("Settings")).AddEntry(FToolMenuEntry::InitComboButton(
            TEXT("ReditusLandscapeTiles"),FUIAction(),FOnGetContent::CreateStatic(&Menu),
            NSLOCTEXT("ReditusLandscape","Toolbar","Landscape Tiles"),NSLOCTEXT("ReditusLandscape","Tooltip","Configure square tile painting in native Landscape Paint mode."),FSlateIcon(FEditorStyle::GetStyleSetName(),TEXT("LevelEditor.LandscapeMode"))));
    }
    void Startup()
    {
        GConfig->GetBool(Section,TEXT("Enabled"),Enabled,GEditorPerProjectIni);
        GConfig->GetInt(Section,TEXT("TileQuads"),TileQuads,GEditorPerProjectIni);TileQuads=FMath::Clamp(TileQuads,1,256);
        GConfig->GetBool(Section,TEXT("JaggedPathEdge"),JaggedPathEdge,GEditorPerProjectIni);
        GConfig->GetInt(Section,TEXT("PathDiagonalCut"),DiagonalCut,GEditorPerProjectIni);DiagonalCut=FMath::Clamp(DiagonalCut,0,4);
        Ticker=FTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Install),0.1f);
        MenuCallback=UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateStatic(&RegisterMenu));
        MapOpened = FEditorDelegates::OnMapOpened.AddLambda([](const FString&, bool) { RefreshOpenedMap = true; });
        PreSaveWorld = FEditorDelegates::PreSaveWorld.AddLambda([](uint32, UWorld* World) { SyncTileWeightmaps(World); });
    }
    void Shutdown()
    {
        Enabled=false;
        FTicker::GetCoreTicker().RemoveTicker(Ticker);
        FEditorDelegates::OnMapOpened.Remove(MapOpened);
        FEditorDelegates::PreSaveWorld.Remove(PreSaveWorld);
        UToolMenus::UnRegisterStartupCallback(MenuCallback);
        UToolMenus::UnregisterOwner(TEXT("ReditusLandscapeTiles"));
        const auto Existing=Wrapped.Array();
        for (const auto* Brush:Existing)
        {
            auto* Tile=static_cast<FTileBrush*>(const_cast<FLandscapeBrush*>(Brush));
            Tile->Unwrap();delete Tile;
        }
    }
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusLandscapeTileTest,"Reditus.Landscape.SquareGrid",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FReditusLandscapeTileTest::RunTest(const FString&)
{
    using namespace ReditusLandscapeTiles;
    TestEqual(TEXT("Negative coordinates snap down"),Cell(FVector2D(-0.1f,7.9f),8),FIntPoint(-1,0));
    TSet<FIntPoint> Cells;AddSegment(Cells,FVector2D(1,1),FVector2D(33,1),8);
    TestEqual(TEXT("Fast drag paints all five crossed cells"),Cells.Num(),5);
    auto Data=Mask(Cells,8,FIntRect(-64,-64,64,64));
    TestTrue(TEXT("Mask is a full square strip with no circular falloff"),bool(Data));
    TestEqual(TEXT("Strip bounds"),Data.GetBounds(),FIntRect(0,0,40,8));
    TestEqual(TEXT("Tile corner receives full strength"),*Data.GetDataPtr(FIntPoint(7,7)),1.f);
    TestEqual(TEXT("Intermediate tile is filled"),*Data.GetDataPtr(FIntPoint(20,4)),1.f);
    auto Clipped=Mask(Cells,8,FIntRect(2,2,12,6));
    TestEqual(TEXT("Painting clips at Landscape bounds"),Clipped.GetBounds(),FIntRect(2,2,12,6));
    TestEqual(TEXT("Square stamp weight"), FMath::FloorToInt(255.f * PathShapeWeight(0, false)), 16);
    TestEqual(TEXT("Jagged stamp weight"), FMath::FloorToInt(255.f * PathShapeWeight(0, true)), 40);
    TestEqual(TEXT("Jagged diagonal stamp weight"), FMath::FloorToInt(255.f * PathShapeWeight(4, true)), 232);
    return true;
}
#endif
