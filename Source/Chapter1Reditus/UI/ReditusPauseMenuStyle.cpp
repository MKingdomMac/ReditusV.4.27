#include "ReditusPauseMenuStyle.h"
#include "ReditusEncyclopedia.h"
#include "ReditusBattleHUDSkin.h"
#include "ReditusPartyCardSizing.h"
#include "ReditusPartyDestroyControl.h"
#include "ReditusPartyRosterView.h"
#include "ReditusCorePreview.h"
#include "ReditusInventoryNavigationRules.h"
#include "ReditusPausePromptArt.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/GridPanel.h"
#include "Components/GridSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Containers/Ticker.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Layout/WidgetPath.h"
#include "Styling/CoreStyle.h"
#include "UObject/UnrealType.h"

void UReditusPauseMenuStyle::MoveInventorySelection(UUserWidget* Inventory,int32 Direction)
{
    if (!IsValid(Inventory) || Inventory->GetClass()->GetFName()!=TEXT("BP_ItemDetails_C")) return;
    auto* Array=FindFProperty<FArrayProperty>(Inventory->GetClass(),TEXT("itemUIs"));
    auto* Inner=Array ? CastField<FObjectPropertyBase>(Array->Inner) : nullptr;
    auto* Index=FindFProperty<FIntProperty>(Inventory->GetClass(),TEXT("selectedItemIndex"));
    auto* Highlight=FindFProperty<FObjectPropertyBase>(Inventory->GetClass(),TEXT("highlightedItem"));
    if (!Inner || !Index || !Highlight) return;
    FScriptArrayHelper Rows(Array,Array->ContainerPtrToValuePtr<void>(Inventory));
    TArray<bool> Visible;
    for (int32 I=0; I<Rows.Num(); ++I)
    {
        auto* Row=Cast<UWidget>(Inner->GetObjectPropertyValue(Rows.GetRawPtr(I)));
        Visible.Add(IsValid(Row) && Row->GetVisibility()!=ESlateVisibility::Collapsed && Row->GetVisibility()!=ESlateVisibility::Hidden);
    }
    const int32 Next=ReditusInventoryNavigation::Move(Visible,Index->GetPropertyValue_InContainer(Inventory),Direction);
    if (Next==INDEX_NONE) return;
    Index->SetPropertyValue_InContainer(Inventory,Next);
    const FName Event=IsValid(Highlight->GetObjectPropertyValue_InContainer(Inventory)) ? TEXT("ChangeHighlightedItem") : TEXT("HighlightSelectedItem");
    if (auto* Function=Inventory->FindFunction(Event)) Inventory->ProcessEvent(Function,nullptr);
    auto* Row=Cast<UWidget>(Inner->GetObjectPropertyValue(Rows.GetRawPtr(Next)));
    if (auto* List=Cast<UScrollBox>(Inventory->WidgetTree ? Inventory->WidgetTree->FindWidget(TEXT("ItemList")) : nullptr))
        List->ScrollWidgetIntoView(Row,false,EDescendantScrollDestination::IntoView);
}

namespace ReditusPauseMenuStylePrivate
{
    // Wheel movement uses the same bounded selection as keyboard/controller input.
    // Scope the interception to the actual inventory scroll box under the pointer.
    class FInventoryWheelInput : public IInputProcessor
    {
    public:
        TSet<TWeakObjectPtr<UUserWidget>> Views;
        virtual void Tick(float,FSlateApplication&,TSharedRef<ICursor>) override
        {
            for (auto It=Views.CreateIterator();It;++It)
                if (!It->IsValid()) It.RemoveCurrent();
        }
        virtual bool HandleMouseWheelOrGestureEvent(FSlateApplication& App,const FPointerEvent& Wheel,const FPointerEvent*) override
        {
            if (Views.Num()==0 || FMath::IsNearlyZero(Wheel.GetWheelDelta())) return false;
            const auto Path=App.LocateWindowUnderMouse(Wheel.GetScreenSpacePosition(),App.GetInteractiveTopLevelWindows());
            for (const auto& Weak:Views)
            {
                auto* View=Weak.Get();
                auto* List=View && View->WidgetTree ? Cast<UScrollBox>(View->WidgetTree->FindWidget(TEXT("ItemList"))) : nullptr;
                const auto Widget=List ? List->GetCachedWidget() : TSharedPtr<SWidget>();
                if (!Widget.IsValid() || !Path.ContainsWidget(Widget.ToSharedRef())) continue;
                const int32 Steps=FMath::Clamp(FMath::RoundToInt(FMath::Abs(Wheel.GetWheelDelta())),1,8);
                for (int32 I=0;I<Steps;++I) UReditusPauseMenuStyle::MoveInventorySelection(View,Wheel.GetWheelDelta()>0.f ? -1 : 1);
                return true;
            }
            return false;
        }
    };
    TSharedPtr<FInventoryWheelInput> InventoryWheelInput;

    void WatchInventoryWheel(UUserWidget* View)
    {
        if (View->GetClass()->GetFName()!=TEXT("BP_ItemDetails_C") || !FSlateApplication::IsInitialized()) return;
        if (!InventoryWheelInput.IsValid())
        {
            InventoryWheelInput=MakeShared<FInventoryWheelInput>();
            FSlateApplication::Get().RegisterInputPreProcessor(InventoryWheelInput);
        }
        InventoryWheelInput->Views.Add(View);
    }

    constexpr float MapOpacity = 0.80f;
    constexpr float PanelOpacity = 0.79f;
    const FLinearColor Ivory(0.96f, 0.92f, 0.83f);
    const FLinearColor Gold(1.f, 0.82f, 0.46f);
    const FLinearColor PanelFallbackColor(0.013f, 0.027f, 0.054f, PanelOpacity);

    TSet<TWeakObjectPtr<UUserWidget>> PauseViews;
    TSet<TWeakObjectPtr<UUserWidget>> PendingStyles;
    bool bHasStyleTick = false;
    TSet<TWeakObjectPtr<UImage>> PromptImages;
    TSet<TWeakObjectPtr<UUserWidget>> OpenPartyLayouts;

    bool Excluded(const UUserWidget* View)
    {
        const FString Name = View->GetClass()->GetName();
        return Name.Contains(TEXT("FastTravel")) || Name.Contains(TEXT("Encyclopedia"));
    }

    UTexture2D* MakeTexture(const ReditusHUDSkin::Image& Artwork)
    {
        auto* Texture = UTexture2D::CreateTransient(Artwork.Width, Artwork.Height, PF_B8G8R8A8);
        if (!Texture || !Texture->PlatformData || Texture->PlatformData->Mips.Num() == 0) return nullptr;
        Texture->SRGB = true;
        Texture->NeverStream = true;
        Texture->LODGroup = TEXTUREGROUP_UI;
        Texture->AddressX = TA_Clamp;
        Texture->AddressY = TA_Clamp;
        auto& Mip = Texture->PlatformData->Mips[0];
        auto* Pixels = reinterpret_cast<FColor*>(Mip.BulkData.Lock(LOCK_READ_WRITE));
        if (!Pixels)
        {
            Mip.BulkData.Unlock();
            return nullptr;
        }
        for (int32 Index = 0; Index < Artwork.Width * Artwork.Height; ++Index)
        {
            const auto& Color = Artwork.Pixels[Index];
            Pixels[Index] = FColor(Color.R, Color.G, Color.B, Color.A);
        }
        Mip.BulkData.Unlock();
        Texture->UpdateResource();
        return Texture;
    }

    UTexture2D* FrameTexture(bool bSelected, bool bPanel)
    {
        static TWeakObjectPtr<UTexture2D> Frames[3];
        auto& Cached = Frames[bPanel ? 2 : (bSelected ? 1 : 0)];
        if (auto* Existing = Cached.Get()) return Existing;
        auto Art = ReditusHUDSkin::Frame(bSelected);
        if (bPanel)
        {
            // Warm the blue fill and shadows while keeping the brass frame artwork.
            for (auto& Pixel : Art.Pixels)
            {
                if (Pixel.B <= Pixel.R) continue;
                const uint8 Shade = Pixel.G;
                Pixel.R = Shade;
                Pixel.G = static_cast<uint8>(Shade * 0.87f);
                Pixel.B = static_cast<uint8>(Shade * 0.74f);
            }
        }
        auto* Texture = MakeTexture(Art);
        Cached = Texture;
        return Texture;
    }

    FSlateBrush Frame(FVector2D AuthoredSize, bool bSelected = false, bool bPanel = false)
    {
        auto* Texture = FrameTexture(bSelected, bPanel);
        if (!Texture)
        {
            FSlateColorBrush Fallback(PanelFallbackColor);
            Fallback.ImageSize = AuthoredSize;
            return Fallback;
        }
        FSlateBrush Brush;
        Brush.SetResourceObject(Texture);
        Brush.ImageSize = AuthoredSize;
        Brush.DrawAs = ESlateBrushDrawType::Box;
        Brush.Margin = FMargin(1.f / 6.f);
        Brush.TintColor = FLinearColor(1.f, 1.f, 1.f, bSelected ? 0.88f : PanelOpacity);
        return Brush;
    }

    FSlateBrush PanelFrame(FVector2D AuthoredSize)
    {
        return Frame(AuthoredSize, false, true);
    }

    enum class EPartyFrame { Panel, Card, Selected, Defeated, DefeatedSelected, Empty };

    UTexture2D* PartyFrameTexture(EPartyFrame Type)
    {
        static TWeakObjectPtr<UTexture2D> Frames[6];
        auto& Cached = Frames[static_cast<int32>(Type)];
        if (auto* Existing = Cached.Get()) return Existing;

        using namespace ReditusHUDSkin;
        Image Art(96, 96);
        const bool bSelected = Type == EPartyFrame::Selected || Type == EPartyFrame::DefeatedSelected;
        const bool bDefeated = Type == EPartyFrame::Defeated || Type == EPartyFrame::DefeatedSelected;
        const bool bEmpty = Type == EPartyFrame::Empty;
        const bool bPanel = Type == EPartyFrame::Panel;
        const Pixel Top = bDefeated ? Pixel(52, 34, 31, 186) : Pixel(29, 24, 22, bPanel ? 160 : 169);
        const Pixel Bottom = bDefeated ? Pixel(32, 21, 20, 186) : Pixel(18, 16, 19, bPanel ? 160 : 192);
        if (!bEmpty)
            for (int32 Y = 1; Y < 95; ++Y)
                for (int32 X = 1; X < 95; ++X)
                    if (std::min(X, 95 - X) + std::min(Y, 95 - Y) >= 6)
                        Put(Art, X, Y, Mix(Top, Bottom, Y / 95.f));
        const Pixel Edge = bSelected ? Pixel(251, 207, 117) : Pixel(184, 132, 69, bEmpty ? 115 : 240);
        Outline(Art, 1, 5, Pixel(17, 13, 12, bEmpty ? 70 : 197));
        Outline(Art, 2, 4, Edge);
        if (!bEmpty) Outline(Art, 3, 4, bSelected || bPanel ? Pixel(221, 166, 81, 225) : Pixel(144, 98, 48, 197));
        if (bPanel)
        {
            Outline(Art, 5, 4, Pixel(75, 47, 24, 215));
            const Pixel Rivet(240, 193, 107, 235);
            for (int32 X : {7, 88})
                for (int32 Y : {7, 88}) Put(Art, X, Y, Rivet);
        }
        Cached = MakeTexture(Art);
        return Cached.Get();
    }

    FSlateBrush PartyFrame(FVector2D AuthoredSize, EPartyFrame Type)
    {
        auto* Art = PartyFrameTexture(Type);
        if (!Art) return Frame(AuthoredSize);
        FSlateBrush Brush;
        Brush.SetResourceObject(Art);
        Brush.ImageSize = AuthoredSize;
        Brush.DrawAs = ESlateBrushDrawType::Box;
        Brush.Margin = FMargin(1.f / 12.f);
        return Brush;
    }

    bool StylePromptImage(UImage* Image)
    {
        const auto* Resource = Image->Brush.GetResourceObject();
        if (!Resource) return false;
        ReditusPausePromptArt::FPrompt Prompt;
        if (!ReditusPausePromptArt::Decode(TCHAR_TO_UTF8(*Resource->GetName()), Prompt)) return false;
        static TMap<FName, TWeakObjectPtr<UTexture2D>> Textures;
        auto& Cached = Textures.FindOrAdd(Resource->GetFName());
        auto* Texture = Cached.Get();
        if (!Texture)
        {
            Texture = MakeTexture(ReditusPausePromptArt::Render(Prompt));
            if (!Texture) return false;
            Cached = Texture;
        }
        FSlateBrush Brush = Image->Brush;
        Brush.SetResourceObject(Texture);
        Brush.DrawAs = ESlateBrushDrawType::Image;
        Brush.TintColor = FLinearColor::White;
        Image->SetBrush(Brush);
        return true;
    }

    FSlateBrush PartyShortcut(ReditusPausePromptArt::EShape Shape, const char* Label)
    {
        FSlateBrush Brush;
        Brush.SetResourceObject(MakeTexture(ReditusPausePromptArt::Render({Shape, Label})));
        Brush.DrawAs = ESlateBrushDrawType::Image;
        Brush.ImageSize = FVector2D(25.f, 25.f);
        return Brush;
    }

    void WatchPromptImage(UImage* Image)
    {
        const bool bEmpty = PromptImages.Num() == 0;
        PromptImages.Add(TWeakObjectPtr<UImage>(Image));
        if (!bEmpty) return;
        FTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
        {
            for (auto It = PromptImages.CreateIterator(); It; ++It)
            {
                if (auto* Icon = It->Get()) StylePromptImage(Icon);
                else It.RemoveCurrent();
            }
            return PromptImages.Num() > 0;
        }), 0.15f);
    }

    template<typename WidgetType>
    WidgetType* Find(UUserWidget* View, const TCHAR* Name)
    {
        return View->WidgetTree ? Cast<WidgetType>(View->WidgetTree->FindWidget(FName(Name))) : nullptr;
    }

    UReditusPartyDestroyControl* FindDestroyControl(UUserWidget* View)
    {
        const auto* Layer = Find<UCanvasPanel>(View, TEXT("ReditusPartyPanels"));
        if (Layer)
            for (auto* Child : Layer->GetAllChildren())
                if (auto* Action = Cast<UReditusPartyDestroyControl>(Child)) return Action;
        return nullptr;
    }

    bool IsCharacterCard(const UUserWidget* View)
    {
        const FName Class = View->GetClass()->GetFName();
        return Class == TEXT("BP_UnitButton_C") || Class == TEXT("BP_UnitDetailsSummary_C");
    }

    bool IsMenuButton(const UUserWidget* View)
    {
        return View->GetClass()->GetFName() == TEXT("BP_MenuButton_C");
    }

    void StyleUnitCard(UUserWidget* View, bool bSelected)
    {
        auto* Background = Find<UImage>(View, TEXT("Background"));
        if (!Background) return;
        const auto* Original = Background->Brush.GetResourceObject();
        const bool bDefeated = Original && (Original == PartyFrameTexture(EPartyFrame::Defeated) ||
            Original == PartyFrameTexture(EPartyFrame::DefeatedSelected) || Original->GetName().Contains(TEXT("Dead")) ||
            Original->GetName().Contains(TEXT("Death")));
        const EPartyFrame Art = bDefeated ? (bSelected ? EPartyFrame::DefeatedSelected : EPartyFrame::Defeated)
            : (bSelected ? EPartyFrame::Selected : EPartyFrame::Card);
        Background->SetBrush(PartyFrame(Background->Brush.ImageSize, Art));
    }

    void StyleMenuButton(UUserWidget* View, bool bSelected)
    {
        auto* Background = Find<UImage>(View, TEXT("Background"));
        if (!Background) return;
        Background->SetBrush(Frame(Background->Brush.ImageSize, bSelected));
        Background->SetColorAndOpacity(FLinearColor::White);
        if (auto* Text = Find<UTextBlock>(View, TEXT("Text"))) Text->SetColorAndOpacity(bSelected ? Gold : Ivory);
        // The highlight event still controls the indicator's visibility.
        if (auto* Cursor = Find<UImage>(View, TEXT("SelectedImage"))) Cursor->SetRenderOpacity(0.f);
    }

    bool FullBackdrop(const UWidget* Widget)
    {
        const auto* Slot = Cast<UCanvasPanelSlot>(Widget->Slot);
        if (!Slot) return false;
        const auto Anchors = Slot->GetAnchors();
        const auto Offsets = Slot->GetOffsets();
        return (Anchors.Maximum.X - Anchors.Minimum.X >= 0.95f &&
                Anchors.Maximum.Y - Anchors.Minimum.Y >= 0.95f) ||
               (Anchors.Maximum == Anchors.Minimum && Offsets.Right >= 1500.f && Offsets.Bottom >= 800.f);
    }

    bool IsPage(const UUserWidget* View)
    {
        static const TSet<FName> Pages = {
            TEXT("BP_PauseMenu_C"), TEXT("BP_PartyUI_C"), TEXT("BP_UnitDetails_C"),
            TEXT("BP_WearEquipmentUI_C"), TEXT("BP_EquipmentDetails_C"), TEXT("BP_EquipmentComparisonUI_C"),
            TEXT("BP_ItemDetails_C"), TEXT("BP_SkillDetails_C"),
            TEXT("BP_FormationsUI_C"), TEXT("BP_QuestDetails_C"), TEXT("BP_SaveUI_C"),
            TEXT("BP_OptionsMenu_C"), TEXT("BP_VideoOptions_C"), TEXT("BP_SoundOptions_C"),
            TEXT("BP_ControllerWidget_C"), TEXT("BP_KeyboardWidget_C")
        };
        return Pages.Contains(View->GetClass()->GetFName());
    }

    bool MapArt(const UWidget* Widget, const FSlateBrush& Brush, bool bPage)
    {
        const auto* Resource = Brush.GetResourceObject();
        const FString Name = Resource ? Resource->GetName() : FString();
        const auto* Texture = Cast<UTexture2D>(Resource);
        const bool bWideBackground = Texture && Texture->GetSizeX() >= 1400 && Texture->GetSizeY() >= 750 &&
            Widget->GetName().Contains(TEXT("Background"));
        return Name.Contains(TEXT("WorldMap")) || Name.Contains(TEXT("World_Map")) ||
            Name.Contains(TEXT("MapBackground")) || Widget->GetName().Contains(TEXT("BackgroundMap")) ||
            (bPage && (FullBackdrop(Widget) || bWideBackground));
    }

    bool PanelArt(const UWidget* Widget, const FSlateBrush& Brush)
    {
        const FString Name = Widget->GetName();
        if (Name.Contains(TEXT("DamageType")) || Name.Contains(TEXT("Icon")) || Name.Contains(TEXT("Portrait"))) return false;
        if (Name.Equals(TEXT("Background")) || Name.Contains(TEXT("BackgroundPanel")) ||
            Name.Contains(TEXT("MainPanel")) || Name.Contains(TEXT("Backdrop"))) return true;
        if (const auto* Resource = Brush.GetResourceObject())
        {
            const FString Art = Resource->GetName();
            return Art.Contains(TEXT("Panel")) || Art.Contains(TEXT("Background")) || Art.Contains(TEXT("Frame"));
        }
        return false;
    }

    FVector2D ViewSize(UUserWidget* View)
    {
        const FVector2D Local = View->GetCachedGeometry().GetLocalSize();
        if (Local.X > 0.f && Local.Y > 0.f) return Local;
        const float Scale = FMath::Max(0.1f, UWidgetLayoutLibrary::GetViewportScale(View));
        return UWidgetLayoutLibrary::GetViewportSize(View) / Scale;
    }

    bool AuthoredPagePanel(const UWidget* Widget, const FSlateBrush& Brush, const FVector2D& PageSize)
    {
        const auto* Resource = Brush.GetResourceObject();
        if (!Resource || PageSize.X <= 0.f || PageSize.Y <= 0.f) return false;
        const FString Name = Widget->GetName() + Resource->GetName();
        if (Name.Contains(TEXT("Portrait")) || Name.Contains(TEXT("Thumbnail")) || Name.Contains(TEXT("Icon")) ||
            Name.Contains(TEXT("Preview")) || Name.Contains(TEXT("Controller")) || Name.Contains(TEXT("Keyboard"))) return false;
        FVector2D Size = Widget->GetCachedGeometry().GetLocalSize();
        if (const auto* Place = Cast<UCanvasPanelSlot>(Widget->Slot))
        {
            const FAnchors Anchors = Place->GetAnchors();
            const FMargin Offsets = Place->GetOffsets();
            const FVector2D Span = Anchors.Maximum - Anchors.Minimum;
            Size = FVector2D(Span.X > 0.f ? Span.X * PageSize.X - Offsets.Left - Offsets.Right : Offsets.Right,
                Span.Y > 0.f ? Span.Y * PageSize.Y - Offsets.Top - Offsets.Bottom : Offsets.Bottom);
        }
        if (Size.X <= 0.f || Size.Y <= 0.f) Size = Brush.ImageSize;
        return Size.X >= PageSize.X * 0.20f && Size.X < PageSize.X * 0.91f &&
            Size.Y >= PageSize.Y * 0.15f && Size.Y < PageSize.Y * 0.91f;
    }

    void StyleEquipment(UUserWidget* View, const TArray<UWidget*>& Children, FVector2D PageSize)
    {
        for (auto* Child : Children)
        {
            auto* Rule = Cast<UImage>(Child);
            const auto* Slot = Rule ? Cast<UCanvasPanelSlot>(Rule->Slot) : nullptr;
            if (!Slot || !Rule->Brush.GetResourceObject()) continue;
            const FVector2D Size = Slot->GetSize();
            if (Size.X < PageSize.X * 0.11f || Size.Y <= 0.f || Size.Y > 8.f) continue;
            FSlateColorBrush Brush(FLinearColor(0.62f, 0.43f, 0.19f, 0.72f));
            Brush.ImageSize = Rule->Brush.ImageSize;
            Rule->SetBrush(Brush);
            Rule->SetColorAndOpacity(FLinearColor::White);
        }
        for (const TCHAR* Title : {TEXT("UnitNameText"), TEXT("EquipmentTypeText")})
            if (auto* Text = Find<UTextBlock>(View, Title))
            {
                FSlateFontInfo Font = Text->Font;
                Font.Size = FMath::Min(Font.Size, 38);
                Text->SetFont(Font);
                Text->SetColorAndOpacity(Ivory);
            }
    }

    void StyleText(UTextBlock* Text)
    {
        const FSlateColor Current = Text->ColorAndOpacity;
        if (Current.IsColorSpecified())
        {
            const auto Color = Current.GetSpecifiedColor();
            if (Color.R >= 0.90f && Color.G >= 0.90f && Color.B >= 0.90f)
                Text->SetColorAndOpacity(FLinearColor(Ivory.R, Ivory.G, Ivory.B, Color.A));
            else if (Color.R >= 0.95f && Color.G >= 0.90f && Color.B <= 0.03f)
                Text->SetColorAndOpacity(FLinearColor(Gold.R, Gold.G, Gold.B, Color.A));
        }
        if (Text->Font.Size > 42 && (Text->GetName().Contains(TEXT("Title")) || Text->GetName().Contains(TEXT("Header"))))
        {
            FSlateFontInfo Font = Text->Font;
            Font.Size = 42;
            Text->SetFont(Font);
        }
        Text->SetShadowColorAndOpacity(FLinearColor(0.005f, 0.009f, 0.018f, 0.70f));
        Text->SetShadowOffset(FVector2D(1.f, 2.f));
    }

    void StyleWidget(UWidget* Widget, bool bPage, const FVector2D& PageSize);

    void ApplyAppearance(UUserWidget* View)
    {
        if (!IsValid(View) || !View->WidgetTree || Excluded(View)) return;
        if (IsCharacterCard(View))
        {
            const auto* Selected = Find<UImage>(View, TEXT("SelectedImage"));
            StyleUnitCard(View, Selected && Selected->IsVisible());
            return;
        }
        const bool bPage = IsPage(View);
        const bool bParty = View->GetClass()->GetFName() == TEXT("BP_PartyUI_C");
        TArray<UWidget*> Children;
        View->WidgetTree->GetAllWidgets(Children);
        const FVector2D PageSize = bPage ? ViewSize(View) : FVector2D::ZeroVector;
        for (auto* Child : Children)
        {
            if (!bParty || Cast<UUserWidget>(Child) || Cast<UTextBlock>(Child))
                StyleWidget(Child, bPage, PageSize);
            else if (auto* Image = Cast<UImage>(Child))
            {
                const bool bPrompt = StylePromptImage(Image);
                if (bPrompt || Image->GetFName() == TEXT("IconImage")) WatchPromptImage(Image);
            }
        }
        if (View->GetClass()->GetFName() == TEXT("BP_EquipmentButton_C"))
        {
            if (auto* Line = Find<UImage>(View, TEXT("Underline")))
                Line->SetRenderOpacity(0.52f);
        }
        if (View->GetClass()->GetFName() == TEXT("BP_WearEquipmentUI_C"))
            StyleEquipment(View, Children, PageSize);
        if (IsMenuButton(View))
        {
            const auto* Cursor = Find<UImage>(View, TEXT("SelectedImage"));
            StyleMenuButton(View, Cursor && Cursor->IsVisible());
        }
    }

    void StyleView(UUserWidget* View)
    {
        if (!IsValid(View) || !View->WidgetTree || Excluded(View)) return;
        const TWeakObjectPtr<UUserWidget> Key(View);
        if (PauseViews.Contains(Key)) return;
        PauseViews.Add(Key);
        ReditusEncyclopedia::Watch(View);
        ApplyAppearance(View);
        ReditusCorePreview::WatchInventory(View);
        WatchInventoryWheel(View);

        // Construct events can author brushes again as rows enter the Slate layout.
        PendingStyles.Add(Key);
        if (!bHasStyleTick)
        {
            bHasStyleTick = true;
            FTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
            {
                bHasStyleTick = false;
                const auto Batch = MoveTemp(PendingStyles);
                PendingStyles.Reset();
                for (const auto& Entry : Batch)
                    if (auto* ViewToUpdate = Entry.Get()) ApplyAppearance(ViewToUpdate);
                return false;
            }));
        }
    }

    void StyleWidget(UWidget* Widget, bool bPage, const FVector2D& PageSize)
    {
        if (auto* Child = Cast<UUserWidget>(Widget))
        {
            StyleView(Child);
        }
        else if (auto* Image = Cast<UImage>(Widget))
        {
            const bool bPrompt = StylePromptImage(Image);
            if (bPrompt || Image->GetFName() == TEXT("IconImage")) WatchPromptImage(Image);
            if (bPrompt) return;
            if (MapArt(Image, Image->Brush, bPage))
            {
                Image->SetRenderOpacity(FMath::Min(Image->GetRenderOpacity(), MapOpacity));
            }
            else if (AuthoredPagePanel(Image, Image->Brush, PageSize))
            {
                Image->SetBrush(PanelFrame(Image->Brush.ImageSize));
                Image->SetColorAndOpacity(FLinearColor::White);
            }
            else if (PanelArt(Image, Image->Brush))
            {
                const auto* Art = Image->Brush.GetResourceObject();
                if (!Art || (!Art->GetName().Contains(TEXT("Dead")) && !Art->GetName().Contains(TEXT("Death"))))
                    Image->SetBrush(Frame(Image->Brush.ImageSize));
            }
        }
        else if (auto* Border = Cast<UBorder>(Widget))
        {
            if (MapArt(Border, Border->Background, bPage))
                Border->SetBrushColor(FLinearColor(1.f, 1.f, 1.f, MapOpacity));
            else if (AuthoredPagePanel(Border, Border->Background, PageSize))
            {
                Border->SetBrush(PanelFrame(Border->Background.ImageSize));
                Border->SetBrushColor(FLinearColor::White);
            }
            else if (PanelArt(Border, Border->Background))
                Border->SetBrushColor(PanelFallbackColor);
        }
        else if (auto* Text = Cast<UTextBlock>(Widget)) StyleText(Text);
        else if (auto* Button = Cast<UButton>(Widget))
        {
            FButtonStyle Style = Button->WidgetStyle;
            if (!Style.Normal.GetResourceObject() || !PanelArt(Button, Style.Normal)) return;
            Style.Normal = Frame(Style.Normal.ImageSize);
            Style.Hovered = Frame(Style.Hovered.ImageSize, true);
            Style.Pressed = Frame(Style.Pressed.ImageSize, true);
            Button->SetStyle(Style);
        }
    }

    template <typename Func>
    void SizeCards(UUserWidget* View, UPanelWidget* Panel, ReditusPartyCardSizing::FCardSize Size, Func&& AddToPanel)
    {
        const auto Children = Panel->GetAllChildren();
        for (int32 Index = 0; Index < Children.Num(); ++Index)
        {
            auto* Box = Cast<USizeBox>(Children[Index]);
            auto* Card = Cast<UUserWidget>(Children[Index]);
            if (Box && !Cast<UScaleBox>(Box->GetContent())) continue;
            if (!Box && Card && Card->GetClass()->GetFName() == TEXT("BP_UnitButton_C"))
            {
                Box = View->WidgetTree->ConstructWidget<USizeBox>();
                auto* Scale = View->WidgetTree->ConstructWidget<UScaleBox>();
                Scale->SetStretch(EStretch::ScaleToFit);
                Scale->SetStretchDirection(EStretchDirection::DownOnly);
                Card->RemoveFromParent();
                Box->SetContent(Scale);
                auto* Slot = CastChecked<UScaleBoxSlot>(Scale->AddChild(Card));
                Slot->SetHorizontalAlignment(HAlign_Fill);
                Slot->SetVerticalAlignment(VAlign_Fill);
                AddToPanel(Box, Index);
            }
            if (Box)
            {
                Box->SetWidthOverride(Size.Width);
                Box->SetHeightOverride(Size.Height);
            }
        }
    }

    void PlacePartyWidget(UCanvasPanel* Panel, UWidget* Widget, FVector2D Position, FVector2D Size, int32 ZOrder = 1)
    {
        if (!Widget) return;
        auto* Slot = Widget->GetParent() == Panel ? Cast<UCanvasPanelSlot>(Widget->Slot) : nullptr;
        if (!Slot)
        {
            Widget->RemoveFromParent();
            Slot = Panel->AddChildToCanvas(Widget);
        }
        if (!Slot) return;
        Slot->SetAnchors(FAnchors(0.f, 0.f));
        Slot->SetAlignment(FVector2D::ZeroVector);
        Slot->SetAutoSize(false);
        Slot->SetPosition(Position);
        Slot->SetSize(Size);
        Slot->SetZOrder(ZOrder);
    }

    void ClearLegacyPartyArtwork(UUserWidget* View)
    {
        auto* Tree = View->WidgetTree;
        TArray<UWidget*> Children;
        Tree->GetAllWidgets(Children);

        for (auto* Child : Children)
        {
            if (Child->GetOuter() != Tree) continue;
            if (auto* Image = Cast<UImage>(Child))
            {
                if (Image->Brush.GetResourceObject() && MapArt(Image, Image->Brush, true))
                    Image->SetRenderOpacity(FMath::Min(Image->GetRenderOpacity(), MapOpacity));
                else if (Image->GetFName() != TEXT("IconImage") && !StylePromptImage(Image))
                    Image->SetVisibility(ESlateVisibility::Collapsed);
            }
            else if (auto* Border = Cast<UBorder>(Child))
            {
                if (Border->Background.GetResourceObject() && MapArt(Border, Border->Background, true))
                    Border->SetBrushColor(FLinearColor(1.f, 1.f, 1.f, MapOpacity));
                else
                {
                    FSlateBrush Clear;
                    Clear.DrawAs = ESlateBrushDrawType::NoDrawType;
                    Border->SetBrush(Clear);
                    Border->SetBrushColor(FLinearColor::Transparent);
                }
            }
            else if (auto* Text = Cast<UTextBlock>(Child))
            {
                const FString Caption = Text->GetText().ToString();
                if (Caption == TEXT("Party") || Caption == TEXT("All Units"))
                    Text->SetVisibility(ESlateVisibility::Collapsed);
            }
        }
    }

    UCanvasPanel* BuildPartyPanels(UUserWidget* View)
    {
        if (auto* Existing = Find<UCanvasPanel>(View, TEXT("ReditusPartyPanels"))) return Existing;
        auto* Canvas = Cast<UCanvasPanel>(View->GetRootWidget());
        if (!Canvas) return nullptr;
        auto* Tree = View->WidgetTree;
        FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", 28);
        TArray<UWidget*> Children;
        Tree->GetAllWidgets(Children);
        for (auto* Child : Children)
            if (auto* Text = Cast<UTextBlock>(Child))
                if (Text->GetText().ToString() == TEXT("Party")) Font = Text->Font;
        ClearLegacyPartyArtwork(View);

        auto* Layer = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ReditusPartyPanels"));
        Layer->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        auto* Host = Canvas->AddChildToCanvas(Layer);
        Host->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
        Host->SetOffsets(FMargin(0.f));
        Host->SetZOrder(6);

        for (const TCHAR* Name : {TEXT("ReditusPartyHeading"), TEXT("ReditusReserveHeading"), TEXT("ReditusPartyWaiting")})
        {
            auto* Label = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(Name));
            Label->SetFont(Font);
            Label->SetColorAndOpacity(Ivory);
            Label->SetVisibility(ESlateVisibility::HitTestInvisible);
            Layer->AddChildToCanvas(Label);
        }
        for (const TCHAR* Name : {TEXT("ReditusPartyFrame"), TEXT("ReditusPartyDivider")})
        {
            auto* Image = Tree->ConstructWidget<UImage>(UImage::StaticClass(), FName(Name));
            Image->SetVisibility(ESlateVisibility::HitTestInvisible);
            Layer->AddChildToCanvas(Image);
        }
        auto* Player = Cast<APlayerController>(UReditusPartyRosterView::GetController(View));
        if (!Player) Player = View->GetOwningPlayer();
        if (Player)
            if (auto* Control = CreateWidget<UReditusPartyDestroyControl>(Player, UReditusPartyDestroyControl::StaticClass(),
                TEXT("ReditusPartyDestroy")))
            {
                using ReditusPausePromptArt::EShape;
                const FVector2D ButtonSize(ReditusPartyCardSizing::DestroyButtonWidth, 40.f);
                Control->Configure(View, PartyFrame(ButtonSize, EPartyFrame::Card), PartyFrame(ButtonSize, EPartyFrame::Selected),
                    PartyShortcut(EShape::Key, "z"), PartyShortcut(EShape::Xbox, "x"), PartyShortcut(EShape::Square, ""), Font);
                Layer->AddChildToCanvas(Control);
            }
        return Layer;
    }

    void PartyLabel(UUserWidget* View, UCanvasPanel* Layer, const TCHAR* Name, const FText& Content,
        FVector2D Position, FVector2D Size, int32 FontSize, bool bVisible = true)
    {
        auto* Label = Find<UTextBlock>(View, Name);
        if (!Label) return;
        FSlateFontInfo Font = Label->Font;
        Font.Size = FontSize;
        Label->SetFont(Font);
        Label->SetText(Content);
        Label->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        PlacePartyWidget(Layer, Label, Position, Size);
    }

    void RemoveVacantSlots(UGridPanel* Grid)
    {
        for (auto* Child : Grid->GetAllChildren())
            if (Child->GetName().StartsWith(TEXT("ReditusVacantReserve")))
                Child->RemoveFromParent();
    }

    void AddVacantSlots(UUserWidget* View, UGridPanel* Grid, int32 Filled, int32 Capacity, ReditusPartyCardSizing::FCardSize Card)
    {
        using namespace ReditusPartyCardSizing;
        const auto Brush = PartyFrame(FVector2D(Card.Width, Card.Height), EPartyFrame::Empty);
        for (int32 Index = Filled; Index < Capacity; ++Index)
        {
            const FName Name = MakeUniqueObjectName(View->WidgetTree, UImage::StaticClass(), TEXT("ReditusVacantReserve"));
            auto* Empty = View->WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), Name);
            Empty->SetBrush(Brush);
            Empty->SetVisibility(ESlateVisibility::HitTestInvisible);
            if (auto* Slot = Grid->AddChildToGrid(Empty, Index / ReserveColumns, Index % ReserveColumns))
                Slot->SetPadding(FMargin(CardPadding));
        }
    }

    bool SizeParty(UUserWidget* View)
    {
        using namespace ReditusPartyCardSizing;
        auto* Active = Find<UScrollBox>(View, TEXT("PartyList"));
        auto* Reserves = Find<UScrollBox>(View, TEXT("AllUnitScrollBox"));
        auto* Grid = Find<UGridPanel>(View, TEXT("AllUnitList"));
        if (!Active || !Reserves || !Grid) return false;
        const FVector2D Page = ViewSize(View);
        if (Page.X <= 0.f || Page.Y <= 0.f) return false;

        RemoveVacantSlots(Grid);
        const int32 Filled = Grid->GetChildrenCount();
        auto* Controller = UReditusPartyRosterView::GetController(View);
        const int32 Capacity = UReditusPartyRosterView::GetReserveCapacity(Controller);
        const FName Waiting = UReditusPartyRosterView::GetWaitingStoryCharacter(Controller);
        const auto Layout = LayoutForRoster(Page.X, Page.Y, Active->GetChildrenCount(), Filled, Capacity, !Waiting.IsNone());
        auto* Panel = BuildPartyPanels(View);
        if (Panel)
        {
            const FVector2D Position(Layout.Left, Layout.Top);
            const FVector2D FrameSize(Layout.Width, Layout.Height);
            if (auto* Art = Find<UImage>(View, TEXT("ReditusPartyFrame")))
            {
                Art->SetBrush(PartyFrame(FrameSize, EPartyFrame::Panel));
                PlacePartyWidget(Panel, Art, Position, FrameSize, 0);
            }
            const float ContentX = Layout.Left + Layout.Inset;
            const float InnerWidth = Layout.Width - 2.f * Layout.Inset;
            const FVector2D TitleSize(InnerWidth, Layout.HeaderHeight);
            const int32 TitleFont = FMath::Clamp(FMath::RoundToInt(Layout.HeaderHeight * 0.62f), 15, 30);
            PartyLabel(View, Panel, TEXT("ReditusPartyHeading"), NSLOCTEXT("ReditusParty", "Active", "Active"),
                FVector2D(ContentX, Layout.Top + 7.f), TitleSize, TitleFont);
            PartyLabel(View, Panel, TEXT("ReditusReserveHeading"),
                FText::Format(NSLOCTEXT("ReditusParty", "ReserveCapacity", "Reserve  {0}/{1}"),
                    FText::AsNumber(Filled), FText::AsNumber(Capacity)),
                FVector2D(ContentX, Layout.Top + Layout.ReserveHeader + 7.f), TitleSize, TitleFont);
            PartyLabel(View, Panel, TEXT("ReditusPartyWaiting"),
                Waiting.IsNone() ? FText() :
                    FText::Format(NSLOCTEXT("ReditusParty", "MakeRoom", "{0} is waiting to join. Destroy a reserve robot to make room."),
                        UReditusPartyRosterView::GetDisplayName(Waiting)),
                FVector2D(ContentX, Layout.Top + Layout.ReserveHeader + Layout.HeaderHeight), TitleSize,
                FMath::Max(12, TitleFont * 2 / 3), !Waiting.IsNone());
            if (auto* Rule = Find<UImage>(View, TEXT("ReditusPartyDivider")))
            {
                Rule->SetBrush(FSlateColorBrush(FLinearColor(0.61f, 0.40f, 0.18f, 0.66f)));
                PlacePartyWidget(Panel, Rule, FVector2D(ContentX, Layout.Top + Layout.ReserveHeader),
                    FVector2D(InnerWidth, 1.f));
            }
            PlacePartyWidget(Panel, Active, FVector2D(ContentX, Layout.Top + Layout.ActiveTop),
                FVector2D(InnerWidth, Layout.Card.Height + 2.f * CardPadding));
            PlacePartyWidget(Panel, Reserves, FVector2D(ContentX, Layout.Top + Layout.ReserveTop),
                FVector2D(InnerWidth, Layout.ReserveHeight));
            if (auto* Control = FindDestroyControl(View))
                PlacePartyWidget(Panel, Control,
                    FVector2D(ContentX + CardPadding, Layout.Top + Layout.ReserveTop + Layout.ReserveHeight + 5.f),
                    FVector2D(FMath::Min(InnerWidth - CardPadding, DestroyButtonWidth), FMath::Max(30.f, Layout.HeaderHeight - 7.f)), 2);
        }

        Active->SetOrientation(Orient_Horizontal);
        Active->SetScrollBarVisibility(ESlateVisibility::Collapsed);
        Reserves->SetOrientation(Orient_Vertical);
        Reserves->SetScrollBarVisibility(!Panel || Layout.bReserveOverflows ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
        Reserves->SetScrollbarThickness(FVector2D(6.f, 6.f));
        Reserves->SetScrollbarPadding(FMargin(1.f));
        UWidget* GridContainer = Grid;
        while (GridContainer && GridContainer->GetParent() != Reserves)
            GridContainer = GridContainer->GetParent();
        if (auto* Content = GridContainer ? Cast<UScrollBoxSlot>(GridContainer->Slot) : nullptr)
        {
            Content->SetPadding(FMargin(0.f));
            Content->SetHorizontalAlignment(HAlign_Left);
            Content->SetVerticalAlignment(VAlign_Top);
        }
        const float Width = FMath::Max(0.f, Active->GetCachedGeometry().GetLocalSize().X);
        const auto Card = Panel ? Layout.Card : ForColumns(Width > 0.f ? Width : Page.X * 0.47f, ReserveColumns, true);
        SizeCards(View, Active, Card,
            [Active](USizeBox* CardBox, int32)
            {
                if (auto* Slot = Cast<UScrollBoxSlot>(Active->AddChild(CardBox))) Slot->SetPadding(FMargin(CardPadding));
            });
        SizeCards(View, Grid, Card,
            [Grid](USizeBox* CardBox, int32 Index)
            {
                if (auto* Slot = Grid->AddChildToGrid(CardBox, Index / ReserveColumns, Index % ReserveColumns))
                    Slot->SetPadding(FMargin(CardPadding));
            });
        AddVacantSlots(View, Grid, Filled, Capacity, Card);
        return Panel || Width > 0.f;
    }
}

bool UReditusPauseMenuStyle::CanAddHighlightedReserve(UUserWidget* View)
{
    if (!IsValid(View)) return false;
    const auto GetObject = [View](FName Name)
    {
        const auto* Field = FindFProperty<FObjectPropertyBase>(View->GetClass(), Name);
        return Field ? Field->GetObjectPropertyValue_InContainer(View) : nullptr;
    };
    const auto* Card = GetObject(TEXT("highlightedButton"));
    auto* Controller = GetObject(TEXT("jRPGPlayerController"));
    if (!IsValid(Card) || !IsValid(Controller)) return false;
    const auto* InParty = FindFProperty<FBoolProperty>(Card->GetClass(), TEXT("isInParty"));
    const auto* Character = FindFProperty<FNameProperty>(Card->GetClass(), TEXT("CharacterID"));
    const auto* Roster = FindFProperty<FArrayProperty>(Controller->GetClass(), TEXT("ActivePartyCharacterIDs"));
    const auto* RosterID = Roster ? CastField<FNameProperty>(Roster->Inner) : nullptr;
    if (!InParty || InParty->GetPropertyValue_InContainer(Card) || !Character || !RosterID) return false;
    const FName ID = Character->GetPropertyValue_InContainer(Card);
    if (ID.IsNone()) return false;
    FScriptArrayHelper Active(Roster, Roster->ContainerPtrToValuePtr<void>(Controller));
    if (Active.Num() >= ReditusPartyCardSizing::ActiveSlots) return false;
    for (int32 Index = 0; Index < Active.Num(); ++Index)
        if (RosterID->GetPropertyValue(Active.GetRawPtr(Index)) == ID) return false;
    return true;
}

void UReditusPauseMenuStyle::StylePauseRoot(UUserWidget* View)
{
    using namespace ReditusPauseMenuStylePrivate;
    for (auto It = PauseViews.CreateIterator(); It; ++It)
        if (!It->IsValid()) It.RemoveCurrent();
    StyleView(View);
}

void UReditusPauseMenuStyle::StylePauseChild(UUserWidget* Scope, UUserWidget* View)
{
    using namespace ReditusPauseMenuStylePrivate;
    if (!PauseViews.Contains(TWeakObjectPtr<UUserWidget>(Scope))) return;
    StyleView(View);
    ReditusCorePreview::WatchTargetPicker(Scope, View);
    if (IsValid(View) && View->GetClass()->GetFName() == TEXT("BP_PartyUI_C")) LayoutPauseParty(View);
}

void UReditusPauseMenuStyle::RefreshPauseSelection(UUserWidget* View, bool bSelected)
{
    using namespace ReditusPauseMenuStylePrivate;
    if (!IsValid(View) || !PauseViews.Contains(TWeakObjectPtr<UUserWidget>(View))) return;
    if (IsMenuButton(View)) StyleMenuButton(View, bSelected);
    else if (IsCharacterCard(View)) StyleUnitCard(View, bSelected);
}

void UReditusPauseMenuStyle::OpenDestroyRobotConfirmation(UUserWidget* View)
{
    using namespace ReditusPauseMenuStylePrivate;
    if (IsValid(View))
        if (auto* Control = FindDestroyControl(View))
            Control->OpenConfirmation();
}

void UReditusPauseMenuStyle::LayoutPauseParty(UUserWidget* View)
{
    using namespace ReditusPauseMenuStylePrivate;
    if (!IsValid(View) || !PauseViews.Contains(TWeakObjectPtr<UUserWidget>(View))) return;
    SizeParty(View);
    const TWeakObjectPtr<UUserWidget> Weak(View);
    if (OpenPartyLayouts.Contains(Weak)) return;
    OpenPartyLayouts.Add(Weak);
    FTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
        [Weak, Previous = FVector2D::ZeroVector, Capacity = -1, Story = FName(), Waiting = 0](float) mutable
    {
        auto* Menu = Weak.Get();
        if (!Menu || (!Menu->IsInViewport() && ++Waiting >= 10))
        {
            OpenPartyLayouts.Remove(Weak);
            return false;
        }
        if (Menu->IsInViewport()) Waiting = 0;
        const FVector2D Current = ViewSize(Menu);
        auto* Controller = UReditusPartyRosterView::GetController(Menu);
        const int32 Limit = UReditusPartyRosterView::GetReserveCapacity(Controller);
        const FName Pending = UReditusPartyRosterView::GetWaitingStoryCharacter(Controller);
        if ((Current != Previous || Limit != Capacity || Pending != Story) && SizeParty(Menu))
        {
            Previous = Current;
            Capacity = Limit;
            Story = Pending;
        }
        if (auto* Control = FindDestroyControl(Menu)) Control->Refresh();
        return true;
    }), 0.10f);
}
