#include "ReditusCorePreview.h"
#include "ReditusElementIcon.h"
#include "Components/Image.h"
#include "../ReditusElementDamageRules.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/GridPanel.h"
#include "Components/GridSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScaleBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Containers/Ticker.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "Styling/CoreStyle.h"
#include "UObject/UnrealType.h"

#define LOCTEXT_NAMESPACE "ReditusCorePreview"

namespace ReditusCorePreviewPrivate
{
    using namespace ReditusCorePreview;
    using E = EReditusElementAffinity;
    using R = EReditusElementResponse;

    const E Elements[] = {E::Phys, E::Water, E::Earth, E::Fire, E::Wind, E::Dark, E::Holy, E::Spirit, E::Lightning, E::Quickening};
    const FLinearColor Ivory(.96f, .92f, .83f), Gold(1.f, .82f, .46f);
    const FLinearColor Better(.48f, 1.f, .66f), Worse(1.f, .46f, .40f);

    FProperty* Field(const UStruct* Struct, const TCHAR* Stem)
    {
        if (!Struct) return nullptr;
        if (auto* Exact = FindFProperty<FProperty>(Struct, Stem)) return Exact;
        const FString Prefix = FString(Stem) + TEXT("_");
        for (TFieldIterator<FProperty> It(Struct); It; ++It)
            if (It->GetName().StartsWith(Prefix)) return *It;
        return nullptr;
    }

    UObject* Object(UObject* Owner, FName Name)
    {
        auto* Property = IsValid(Owner) ? FindFProperty<FObjectPropertyBase>(Owner->GetClass(), Name) : nullptr;
        return Property ? Property->GetObjectPropertyValue_InContainer(Owner) : nullptr;
    }

    FName Name(UObject* Owner, FName FieldName)
    {
        auto* Property = IsValid(Owner) ? FindFProperty<FNameProperty>(Owner->GetClass(), FieldName) : nullptr;
        return Property ? Property->GetPropertyValue_InContainer(Owner) : NAME_None;
    }

    UDataTable* Table(const TCHAR* ID)
    {
        static TMap<FName, TWeakObjectPtr<UDataTable>> Tables;
        auto& Cached = Tables.FindOrAdd(FName(ID));
        if (auto* Existing = Cached.Get()) return Existing;
        auto* Loaded = LoadObject<UDataTable>(nullptr, *(FString(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/")) + ID + TEXT(".") + ID));
        Cached = Loaded;
        return Loaded;
    }

    bool Affinities(const UStruct* Struct, const void* Data, const TCHAR* Stem, FAffinities& Out)
    {
        auto* Map = CastField<FMapProperty>(Field(Struct, Stem));
        if (!Map || !Data) return false;
        auto Enum = [](FProperty* Property) -> UEnum*
        {
            if (auto* P = CastField<FEnumProperty>(Property)) return P->GetEnum();
            if (auto* P = CastField<FByteProperty>(Property)) return P->Enum;
            return nullptr;
        };
        if (Enum(Map->KeyProp) != StaticEnum<E>() || Enum(Map->ValueProp) != StaticEnum<R>()) return false;
        Out = *Map->ContainerPtrToValuePtr<FAffinities>(Data);
        return true;
    }

    FText Display(const UStruct* Struct, const void* Data, FName Fallback)
    {
        auto* Text = CastField<FTextProperty>(Field(Struct, TEXT("DisplayName")));
        const FText Value = Text && Data ? Text->GetPropertyValue_InContainer(Data) : FText();
        return Value.IsEmpty() ? FText::FromName(Fallback) : Value;
    }

    int32 Rank(R Response)
    {
        switch (Response)
        {
        case R::Weak: return 0;
        case R::Normal: return 1;
        case R::Resist: return 2;
        case R::Null: return 3;
        case R::Absorb: return 4;
        default: return 1;
        }
    }

    FLinearColor ResponseColor(R Response)
    {
        return Response == R::Weak ? Worse : (Rank(Response) > Rank(R::Normal) ? Better : Ivory);
    }

    FName SelectedItem(UUserWidget* Inventory)
    {
        return Name(Object(Inventory, TEXT("highlightedItem")), TEXT("item"));
    }

    FName SelectedCharacter(UUserWidget* Picker)
    {
        // This is the picker's existing highlighted card, including its mouse and
        // keyboard navigation. Never infer identity from active-party order.
        return Name(Object(Picker, TEXT("highlightedButton_0")), TEXT("CharacterID"));
    }

    int32 Quantity(UObject* Controller, FName ID)
    {
        auto* Map = IsValid(Controller) ? FindFProperty<FMapProperty>(Controller->GetClass(), TEXT("usableItems")) : nullptr;
        if (!Map || !CastField<FNameProperty>(Map->KeyProp) || !CastField<FIntProperty>(Map->ValueProp)) return INDEX_NONE;
        FScriptMapHelper Entries(Map, Map->ContainerPtrToValuePtr<void>(Controller));
        for (int32 I = 0; I < Entries.GetMaxIndex(); ++I)
            if (Entries.IsValidIndex(I) && *reinterpret_cast<const FName*>(Entries.GetKeyPtr(I)) == ID)
                return FMath::Max(0, *reinterpret_cast<const int32*>(Entries.GetValuePtr(I)));
        return 0;
    }

    struct FRowVisibility
    {
        ESlateVisibility Visibility;
        bool Enabled;
    };

    void RefreshCoreRows(UUserWidget* Inventory, TMap<TWeakObjectPtr<UUserWidget>, FRowVisibility>& Hidden)
    {
        auto* Property = FindFProperty<FArrayProperty>(Inventory->GetClass(), TEXT("itemUIs"));
        auto* Inner = Property ? CastField<FObjectPropertyBase>(Property->Inner) : nullptr;
        auto* Cores = Table(TEXT("DT_RobotCores"));
        if (!Inner || !Cores) return;
        for (auto It = Hidden.CreateIterator(); It; ++It) if (!It.Key().IsValid()) It.RemoveCurrent();
        FScriptArrayHelper Rows(Property, Property->ContainerPtrToValuePtr<void>(Inventory));
        auto* Controller = Object(Inventory, TEXT("jRPGPlayerController"));
        for (int32 I = 0; I < Rows.Num(); ++I)
        {
            auto* Row = Cast<UUserWidget>(Inner->GetObjectPropertyValue(Rows.GetRawPtr(I)));
            const FName ID = Name(Row, TEXT("item"));
            if (!Row || !Cores->GetRowMap().Contains(ID)) continue;
            const int32 Count = Quantity(Controller, ID);
            if (Count < 0) continue;
            const TWeakObjectPtr<UUserWidget> Key(Row);
            if (Count == 0)
            {
                if (!Hidden.Contains(Key)) Hidden.Add(Key, {Row->GetVisibility(), Row->GetIsEnabled()});
                Row->SetVisibility(ESlateVisibility::Collapsed); Row->SetIsEnabled(false);
            }
            else if (const auto* Original = Hidden.Find(Key))
            {
                Row->SetVisibility(Original->Visibility); Row->SetIsEnabled(Original->Enabled); Hidden.Remove(Key);
            }
            // This is display state only. Original item use owns consumption,
            // the notice, final list rebuild and navigation-array maintenance.
            if (auto* Amount = FindFProperty<FIntProperty>(Row->GetClass(), TEXT("amount")))
                if (Amount->GetPropertyValue_InContainer(Row) != Count)
                {
                    Amount->SetPropertyValue_InContainer(Row, Count);
                    if (auto* Label = Row->WidgetTree ? Cast<UTextBlock>(Row->WidgetTree->FindWidget(TEXT("AmountText"))) : nullptr)
                        Label->SetText(FText::Format(LOCTEXT("CoreQuantity", "x {0}"), FText::AsNumber(Count)));
                }
        }
    }

    struct FPanel
    {
        TWeakObjectPtr<UBorder> Root;
        TWeakObjectPtr<UTextBlock> Title;
        TArray<TWeakObjectPtr<UTextBlock>> Current, After;
    };

    UTextBlock* Text(UWidgetTree* Tree, FName ID, const FText& Value, const FSlateFontInfo& Font, FLinearColor Color)
    {
        auto* Label = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), ID);
        Label->SetText(Value); Label->SetFont(Font); Label->SetColorAndOpacity(Color);
        Label->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, .8f));
        Label->SetShadowOffset(FVector2D(1.f, 1.f));
        return Label;
    }

    void Wrap(UTextBlock* Label, float Width)
    {
        Label->SetAutoWrapText(true);
        // UE4.27 exposes this layout property without a public runtime setter.
        // Set it before the new text widget is built into Slate.
        if (auto* Property = FindFProperty<FFloatProperty>(Label->GetClass(), TEXT("WrapTextAt")))
            Property->SetPropertyValue_InContainer(Label, Width);
    }

    FPanel Build(UUserWidget* View, bool bComparison, UUserWidget* Inventory)
    {
        FPanel Panel;
        if (!View || !View->WidgetTree) return Panel;
        auto* Tree = View->WidgetTree;
        auto* Overlay = bComparison ? nullptr : Cast<UOverlay>(Tree->FindWidget(TEXT("DetailsOverlay")));
        auto* Canvas = bComparison ? Cast<UCanvasPanel>(View->GetRootWidget()) : nullptr;
        if (!Overlay && !Canvas) return Panel;

        auto* Root = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ReditusCorePreview"));
        Root->SetBrushColor(FLinearColor(.018f, .024f, .036f, .98f));
        Root->SetPadding(FMargin(32.f, 22.f));
        Root->SetClipping(EWidgetClipping::ClipToBounds);
        // A passive panel must never intercept the original item/target inputs.
        Root->SetVisibility(ESlateVisibility::HitTestInvisible);
        if (Overlay)
        {
            auto* Slot = Overlay->AddChildToOverlay(Root);
            Slot->SetPadding(FMargin(18.f));
            Slot->SetHorizontalAlignment(HAlign_Fill); Slot->SetVerticalAlignment(VAlign_Fill);
        }
        else
        {
            auto* Slot = Canvas->AddChildToCanvas(Root);
            Slot->SetAnchors(FAnchors(.13f, .10f, .87f, .75f));
            Slot->SetOffsets(FMargin(0.f)); Slot->SetZOrder(20);
        }

        auto* Scale = Tree->ConstructWidget<UScaleBox>();
        Scale->SetStretch(EStretch::ScaleToFit); Scale->SetStretchDirection(EStretchDirection::DownOnly);
        Root->SetContent(Scale);
        auto* Column = Tree->ConstructWidget<UVerticalBox>(); Scale->SetContent(Column);
        FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", 28);
        if (Inventory && Inventory->WidgetTree)
            if (auto* Existing = Cast<UTextBlock>(Inventory->WidgetTree->FindWidget(TEXT("ItemName")))) Font = Existing->Font;
        Font.Size = 32;
        auto* Title = Text(Tree, TEXT("ReditusCorePreviewTitle"), FText(), Font, Gold);
        Wrap(Title, bComparison ? 1050.f : 570.f);
        Column->AddChildToVerticalBox(Title)->SetPadding(FMargin(0.f, 0.f, 0.f, 18.f));
        Font.Size = 24;
        auto* Hint = Text(Tree, TEXT("ReditusCorePreviewHint"), bComparison
            ? LOCTEXT("CompareHint", "Current -> After installation. Green improves protection; red reduces it.")
            : LOCTEXT("ProfileHint", "Replaces the recipient's elemental affinities with this profile."), Font, Ivory);
        Wrap(Hint, bComparison ? 1050.f : 570.f);
        Column->AddChildToVerticalBox(Hint)->SetPadding(FMargin(0.f, 0.f, 0.f, 18.f));
        auto* Grid = Tree->ConstructWidget<UGridPanel>();
        Column->AddChildToVerticalBox(Grid);
        Font.Size = 28;
        auto Cell = [&](int32 Row, int32 Col, FName ID, FText Value, FLinearColor Color)
        {
            auto* Label = Text(Tree, ID, Value, Font, Color);
            auto* Slot = Grid->AddChildToGrid(Label, Row, Col + 1);
            Slot->SetPadding(FMargin(Col ? 26.f : 0.f, 4.f, 28.f, 4.f));
            return Label;
        };
        Cell(0, 0, TEXT("ReditusCoreElementHeading"), LOCTEXT("Element", "Element"), Gold);
        if (bComparison) Cell(0, 1, TEXT("ReditusCoreCurrentHeading"), LOCTEXT("Current", "Current"), Gold);
        Cell(0, bComparison ? 2 : 1, TEXT("ReditusCoreAfterHeading"), bComparison ? LOCTEXT("After", "After") : LOCTEXT("CoreProfile", "Core profile"), Gold);
        for (int32 I = 0; I < UE_ARRAY_COUNT(Elements); ++I)
        {
            const auto Element = Elements[I];
            if (UTexture2D* Texture = ReditusElementIcon::Load(static_cast<int32>(Element)))
            {
                auto* Icon = Tree->ConstructWidget<UImage>();
                Icon->SetBrushFromTexture(Texture);
                Icon->SetBrushSize(FVector2D(36.f, 32.f));
                Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
                auto* IconSlot = Grid->AddChildToGrid(Icon, I + 1, 0);
                IconSlot->SetVerticalAlignment(VAlign_Center);
                IconSlot->SetPadding(FMargin(0.f, 0.f, 10.f, 0.f));
            }
            const FText ElementName = Element == E::Phys ? LOCTEXT("Physical", "Physical") : StaticEnum<E>()->GetDisplayNameTextByValue(static_cast<int64>(Element));
            Cell(I + 1, 0, *FString::Printf(TEXT("ReditusCoreElement%d"), I), ElementName, Ivory);
            if (bComparison) Panel.Current.Add(Cell(I + 1, 1, *FString::Printf(TEXT("ReditusCoreCurrent%d"), I), FText(), Ivory));
            Panel.After.Add(Cell(I + 1, bComparison ? 2 : 1, *FString::Printf(TEXT("ReditusCoreAfter%d"), I), FText(), Ivory));
        }
        Font.Size = 22;
        auto* Note = Text(Tree, TEXT("ReditusCorePreviewNote"), bComparison
            ? LOCTEXT("CompareNote", "Existing affinities are replaced. The core is used only when you confirm.")
            : LOCTEXT("ProfileNote", "Unlisted elements become Normal. Weaknesses are shown in red."), Font, Ivory);
        Wrap(Note, bComparison ? 1050.f : 570.f);
        Column->AddChildToVerticalBox(Note)->SetPadding(FMargin(0.f, 18.f, 0.f, 0.f));
        Panel.Root = Root; Panel.Title = Title;
        return Panel;
    }

    void Update(FPanel& Panel, const FProfile& Core, const FProfile* Character)
    {
        if (auto* Title = Panel.Title.Get()) Title->SetText(Character
            ? FText::Format(LOCTEXT("InstallTitle", "{0} - {1}"), Character->DisplayName, Core.DisplayName) : Core.DisplayName);
        const auto Rows = Compare(Character ? Character->Affinities : FAffinities(), Core.Affinities);
        for (int32 I = 0; I < Rows.Num(); ++I)
        {
            const auto& Row = Rows[I];
            auto ResponseName = [](R Value) { return StaticEnum<R>()->GetDisplayNameTextByValue(static_cast<int64>(Value)); };
            if (Panel.Current.IsValidIndex(I)) if (auto* Label = Panel.Current[I].Get())
            { Label->SetText(ResponseName(Row.Current)); Label->SetColorAndOpacity(ResponseColor(Row.Current)); }
            if (Panel.After.IsValidIndex(I)) if (auto* Label = Panel.After[I].Get())
            {
                Label->SetText(ResponseName(Row.After));
                Label->SetColorAndOpacity(Character ? (Row.Change > 0 ? Better : Row.Change < 0 ? Worse : Ivory) : ResponseColor(Row.After));
            }
        }
    }

    TSet<TWeakObjectPtr<UUserWidget>> Watched;

    void Watch(UUserWidget* Inventory, UUserWidget* Picker)
    {
        if (!IsValid(Inventory) || !Inventory->GetWorld() || !Inventory->GetWorld()->IsGameWorld()) return;
        auto* Host = Picker ? Picker : Inventory;
        const TWeakObjectPtr<UUserWidget> Key(Host);
        if (Watched.Contains(Key)) return;
        Watched.Add(Key);
        FTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
            [Key, Owner = TWeakObjectPtr<UUserWidget>(Inventory), bComparison = Picker != nullptr,
             Panel = FPanel(), LastItem = FName(), LastCharacter = FName(), LastCore = FAffinities(), LastCurrent = FAffinities(),
             Hidden = TMap<TWeakObjectPtr<UUserWidget>, FRowVisibility>(), UseSuppressed = false, UseWasEnabled = true, Waiting = 0](float) mutable
        {
            auto* View = Key.Get(); auto* Items = Owner.Get();
            if (!View || !Items || !View->GetWorld() || !View->GetWorld()->IsGameWorld()
                || (!View->GetCachedWidget().IsValid() && ++Waiting > 20))
            { Watched.Remove(Key); return false; }
            const FName Item = SelectedItem(Items);
            const FName Character = bComparison ? SelectedCharacter(View) : NAME_None;
            if (!bComparison) RefreshCoreRows(Items, Hidden);
            FProfile Core, Current;
            const bool IsCore = ReadCore(Item, Core);
            const bool Available = Quantity(Object(Items, TEXT("jRPGPlayerController")), Item) > 0;
            if (!bComparison)
                if (auto* Use = Cast<UUserWidget>(Object(Items, TEXT("BP_UseButton"))))
                {
                    if (IsCore && !Available)
                    {
                        if (!UseSuppressed) UseWasEnabled = Use->GetIsEnabled();
                        Use->SetIsEnabled(false); UseSuppressed = true;
                    }
                    else if (UseSuppressed) { Use->SetIsEnabled(UseWasEnabled); UseSuppressed = false; }
                }
            const bool bShow = IsCore && Available && (!bComparison || ReadCharacter(Object(Items, TEXT("jRPGPlayerController")), Character, Current));
            if (!bShow)
            { if (auto* Root = Panel.Root.Get()) Root->SetVisibility(ESlateVisibility::Collapsed); LastItem = NAME_None; return true; }
            const bool bNewPanel = !Panel.Root.IsValid();
            if (bNewPanel) Panel = Build(View, bComparison, Items);
            if (auto* Root = Panel.Root.Get()) Root->SetVisibility(ESlateVisibility::HitTestInvisible);
            if (bNewPanel || Item != LastItem || Character != LastCharacter || !Core.Affinities.OrderIndependentCompareEqual(LastCore)
                || !Current.Affinities.OrderIndependentCompareEqual(LastCurrent))
            {
                Update(Panel, Core, bComparison ? &Current : nullptr);
                LastItem = Item; LastCharacter = Character; LastCore = Core.Affinities; LastCurrent = Current.Affinities;
            }
            return true;
        }), .05f);
    }
}

bool ReditusCorePreview::ReadCore(FName ItemID, FProfile& Out)
{
    using namespace ReditusCorePreviewPrivate;
    Out = FProfile();
    auto* Cores = Table(TEXT("DT_RobotCores"));
    const uint8* Row = Cores && !ItemID.IsNone() ? Cores->GetRowMap().FindRef(ItemID) : nullptr;
    if (!Row) return false;
    Out.DisplayName = Display(Cores->GetRowStruct(), Row, ItemID);
    // The existing item event installs its legacy actor's CoreAffinity, not a
    // merge with the previous core. Prefer exactly that class's current defaults.
    auto* Items = Table(TEXT("DT_UsableItems"));
    const uint8* UseRow = Items ? Items->GetRowMap().FindRef(ItemID) : nullptr;
    auto* Launch = Field(UseRow ? Items->GetRowStruct() : Cores->GetRowStruct(), TEXT("UsableItemLegacyLaunch"));
    const uint8* LaunchRow = UseRow ? UseRow : Row;
    UClass* Class = nullptr;
    if (auto* Hard = CastField<FClassProperty>(Launch)) Class = Cast<UClass>(Hard->GetObjectPropertyValue_InContainer(LaunchRow));
    else if (auto* Soft = CastField<FSoftClassProperty>(Launch)) Class = Cast<UClass>(Soft->GetPropertyValue_InContainer(LaunchRow).LoadSynchronous());
    if (Class && Affinities(Class, Class->GetDefaultObject(), TEXT("CoreAffinity"), Out.Affinities)) return Out.Affinities.Num() > 0;
    return Affinities(Cores->GetRowStruct(), Row, TEXT("CoreAffinity"), Out.Affinities) && Out.Affinities.Num() > 0;
}

bool ReditusCorePreview::ReadCharacter(UObject* Controller, FName CharacterID, FProfile& Out)
{
    using namespace ReditusCorePreviewPrivate;
    Out = FProfile();
    auto* Map = IsValid(Controller) ? FindFProperty<FMapProperty>(Controller->GetClass(), TEXT("PlayerUnitDataID")) : nullptr;
    auto* Value = Map ? CastField<FStructProperty>(Map->ValueProp) : nullptr;
    if (!Value || !CastField<FNameProperty>(Map->KeyProp) || CharacterID.IsNone()) return false;
    FScriptMapHelper Players(Map, Map->ContainerPtrToValuePtr<void>(Controller));
    const uint8* State = nullptr;
    for (int32 I = 0; I < Players.GetMaxIndex(); ++I)
        if (Players.IsValidIndex(I) && *reinterpret_cast<const FName*>(Players.GetKeyPtr(I)) == CharacterID) { State = Players.GetValuePtr(I); break; }
    if (!State) return false;
    auto* Members = Table(TEXT("DT_PartyMembers"));
    const uint8* Row = Members ? Members->GetRowMap().FindRef(CharacterID) : nullptr;
    Out.DisplayName = Row ? Display(Members->GetRowStruct(), Row, CharacterID) : FText::FromName(CharacterID);
    auto* Installed = CastField<FBoolProperty>(Field(Value->Struct, TEXT("IsCoreInstalled")));
    if (Installed && Installed->GetPropertyValue_InContainer(State)) return Affinities(Value->Struct, State, TEXT("CurrentUnitAffinity"), Out.Affinities);
    // Match battle initialization: a character with no installed core uses the
    // authored character map, not its often-empty saved override field.
    return Row && Affinities(Members->GetRowStruct(), Row, TEXT("ElementAffinity"), Out.Affinities);
}

TArray<ReditusCorePreview::FRow> ReditusCorePreview::Compare(const FAffinities& Current, const FAffinities& After)
{
    using namespace ReditusCorePreviewPrivate;
    TArray<FRow> Out;
    for (auto Element : Elements)
    {
        const auto Before = UReditusElementDamageRules::GetElementResponse(Current, Element);
        const auto Next = UReditusElementDamageRules::GetElementResponse(After, Element);
        Out.Add({Element, Before, Next, FMath::Sign(Rank(Next) - Rank(Before))});
    }
    return Out;
}

void ReditusCorePreview::WatchInventory(UUserWidget* View)
{
    if (IsValid(View) && View->GetClass()->GetFName() == TEXT("BP_ItemDetails_C")) ReditusCorePreviewPrivate::Watch(View, nullptr);
}

void ReditusCorePreview::WatchTargetPicker(UUserWidget* Inventory, UUserWidget* Picker)
{
    if (IsValid(Inventory) && IsValid(Picker) && Inventory->GetClass()->GetFName() == TEXT("BP_ItemDetails_C")
        && Picker->GetClass()->GetFName() == TEXT("BP_UnitButtonList_C")) ReditusCorePreviewPrivate::Watch(Inventory, Picker);
}

#undef LOCTEXT_NAMESPACE
