#include "ReditusLandscapeTiles.h"
#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "DrawDebugHelpers.h"
#include "Editor.h"
#include "EditorModeManager.h"
#include "EditorModes.h"
#include "EditorStyleSet.h"
#include "LandscapeEdMode.h"
#include "LandscapeEditorObject.h"
#include "LandscapeInfo.h"
#include "Misc/ConfigCacheIni.h"
#include "ToolMenus.h"
#include "Widgets/Input/SCheckBox.h"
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
    static FDelegateHandle Ticker;
    static FDelegateHandle MenuCallback;
    static const TCHAR* Section=TEXT("Reditus.LandscapeTiles");
    static TSet<const FLandscapeBrush*> Wrapped;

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
        bool Square() const
        {
            return Enabled && Mode->CurrentTool && FName(Mode->CurrentTool->GetToolName())==TEXT("Paint")
                && Mode->CurrentToolTarget.TargetType==ELandscapeToolTargetType::Weightmap;
        }
    public:
        FTileBrush(FEdModeLandscape* InMode,FLandscapeBrush* InOriginal):Mode(InMode),Original(InOriginal) { Wrapped.Add(this); }
        virtual ~FTileBrush() override { Wrapped.Remove(this);delete Original; }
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
        virtual TOptional<bool> InputKey(FEditorViewportClient* C,FViewport* V,FKey K,EInputEvent E) override { return Original->InputKey(C,V,K,E); }
        virtual void EnterBrush() override { Original->EnterBrush(); }
        virtual void LeaveBrush() override { Original->LeaveBrush();WasSquare=false; }
        virtual void MouseMove(float X,float Y) override { Mouse=FVector2D(X,Y);Original->MouseMove(X,Y); }
        virtual void BeginStroke(float X,float Y,FLandscapeTool* Tool) override
        { Previous=Mouse=FVector2D(X,Y);Original->BeginStroke(X,Y,Tool); }
        virtual void EndStroke() override { Original->EndStroke(); }
        virtual void Tick(FEditorViewportClient* C,float Delta) override
        {
            const bool Active=Square();
            if (Active)
            {
                if (!WasSquare) Original->LeaveBrush();
                auto* Info=Mode->CurrentToolTarget.LandscapeInfo.Get();
                auto* Proxy=Info ? Info->GetLandscapeProxy() : nullptr;
                if (Proxy)
                {
                    const FIntPoint Grid=Cell(Mouse,TileQuads)*TileQuads;
                    const FTransform Transform=Proxy->LandscapeActorToWorld();
                    FVector Corners[4];
                    for (int32 I=0;I<4;++I)
                    {
                        FVector P=Transform.TransformPosition(FVector(Grid.X+(I==1 || I==2 ? TileQuads : 0),Grid.Y+(I>=2 ? TileQuads : 0),0));
                        FHitResult Hit;FCollisionQueryParams Query(SCENE_QUERY_STAT(ReditusTilePreview),true);
                        if (Proxy->GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0,0,100000),P-FVector(0,0,100000),ECC_Visibility,Query)) P.Z=Hit.Location.Z;
                        Corners[I]=P+FVector(0,0,3);
                    }
                    for (int32 I=0;I<4;++I) DrawDebugLine(Proxy->GetWorld(),Corners[I],Corners[(I+1)%4],FColor(255,210,65),false,-1,0,2.f);
                }
            }
            else { if (WasSquare) Original->EnterBrush();Original->Tick(C,Delta); }
            WasSquare=Active;
        }
        virtual FLandscapeBrushData ApplyBrush(const TArray<FLandscapeToolInteractorPosition>& Positions) override
        {
            if (!Square()) return Original->ApplyBrush(Positions);
            auto* Info=Mode->CurrentToolTarget.LandscapeInfo.Get();
            int32 X1,Y1,X2,Y2;
            if (!Info || !Info->GetLandscapeExtent(X1,Y1,X2,Y2)) return FLandscapeBrushData();
            TSet<FIntPoint> Cells;
            for (const auto& P:Positions) { AddSegment(Cells,Previous,P.Position,TileQuads);Previous=P.Position; }
            if (!Positions.Num()) Cells.Add(Cell(Mouse,TileQuads));
            auto Data=Mask(Cells,TileQuads,FIntRect(X1,Y1,X2+1,Y2+1));
            if (Data && Mode->UISettings->bUseSelectedRegion && Info->SelectedRegion.Num())
            {
                const FIntRect Bounds=Data.GetBounds();
                for (int32 Y=Bounds.Min.Y;Y<Bounds.Max.Y;++Y) for (int32 X=Bounds.Min.X;X<Bounds.Max.X;++X)
                {
                    float Amount=Info->SelectedRegion.FindRef(FIntPoint(X,Y));
                    if (Mode->UISettings->bUseNegativeMask) Amount=1.f-Amount;
                    *Data.GetDataPtr(FIntPoint(X,Y))*=Amount;
                }
            }
            return Data;
        }
    };

    static bool Install(float)
    {
        if (auto* Mode=static_cast<FEdModeLandscape*>(GLevelEditorModeTools().GetActiveMode(FBuiltinEditorModes::EM_Landscape)))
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
        GConfig->Flush(false,GEditorPerProjectIni);
    }
    static TSharedRef<SWidget> Menu()
    {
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
            +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).AutoWrapText(true).Text(NSLOCTEXT("ReditusLandscape","Help","Landscape > Paint > Circle brush. Select a material layer and paint square cells. Native strength, Shift erase and Ctrl+Z still apply. Other tools retain their normal brushes."))]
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
        Ticker=FTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Install),0.1f);
        MenuCallback=UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateStatic(&RegisterMenu));
    }
    void Shutdown()
    {
        Enabled=false;
        FTicker::GetCoreTicker().RemoveTicker(Ticker);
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
    return true;
}
#endif
