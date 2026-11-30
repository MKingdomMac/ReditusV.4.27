#include "ReditusPartyDestroyControl.h"
#include "ReditusPartyRosterView.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

namespace ReditusPartyDestroyControlPrivate
{
    const FName DestroyEvent(TEXT("DestroyRecruitedRobot"));
    const FName InputBlocked(TEXT("isUIInputBlocked"));

    void CallNoArguments(UObject* Target, FName Name)
    {
        if (IsValid(Target))
            if (auto* Function = Target->FindFunction(Name))
                if (Function->NumParms == 0) Target->ProcessEvent(Function, nullptr);
    }

    bool CanOpen(UUserWidget* View, FName ID, FName& Core)
    {
        auto* Controller = UReditusPartyRosterView::GetController(View);
        if (!IsValid(Controller) || !Controller->FindFunction(DestroyEvent)) return false;
        bool bEligible, bActive;
        int32 PreviousCoreCount;
        UReditusPartyRosterView::InspectRobotRemoval(Controller, ID, bEligible, bActive, Core, PreviousCoreCount);
        return bEligible && (!bActive || UReditusPartyRosterView::GetWaitingStoryCharacter(Controller).IsNone());
    }

    void SetText(UObject* Object, FName Field, const FText& Value)
    {
        if (const auto* Property = FindFProperty<FTextProperty>(Object->GetClass(), Field))
            Property->SetPropertyValue_InContainer(Object, Value);
    }

    bool Bind(UUserWidget* Dialog, FName Event, UObject* Receiver, FName Callback)
    {
        auto* Function = Dialog->FindFunction(Event);
        const auto* Input = Function ? FindFProperty<FDelegateProperty>(Function, TEXT("Event")) : nullptr;
        if (!Input || !Input->SignatureFunction || Input->SignatureFunction->NumParms != 0) return false;
        FScriptDelegate Delegate;
        Delegate.BindUFunction(Receiver, Callback);
        FStructOnScope Params(Function);
        *Input->ContainerPtrToValuePtr<FScriptDelegate>(Params.GetStructMemory()) = Delegate;
        Dialog->ProcessEvent(Function, Params.GetStructMemory());
        return true;
    }
}

void UReditusPartyDestroyControl::Configure(UUserWidget* PartyView, const FSlateBrush& Normal, const FSlateBrush& Highlighted,
    const FSlateBrush& Keyboard, const FSlateBrush& Xbox, const FSlateBrush& PlayStation, FSlateFontInfo LabelFont)
{
    Party = PartyView;
    auto* Button = WidgetTree->ConstructWidget<UButton>();
    auto* Content = WidgetTree->ConstructWidget<UHorizontalBox>();
    LabelFont.Size = 17;
    const FLinearColor TextColor(1.f, 0.87f, 0.70f);
    const FMargin ShortcutPadding(0.f, 0.f, 9.f, 0.f);
    KeyboardShortcut = WidgetTree->ConstructWidget<UImage>();
    KeyboardShortcut->SetBrush(Keyboard);
    auto* KeyboardSlot = Content->AddChildToHorizontalBox(KeyboardShortcut);
    KeyboardSlot->SetPadding(ShortcutPadding);
    KeyboardSlot->SetVerticalAlignment(VAlign_Center);

    ControllerShortcuts = WidgetTree->ConstructWidget<UHorizontalBox>();
    auto* XboxIcon = WidgetTree->ConstructWidget<UImage>();
    XboxIcon->SetBrush(Xbox);
    ControllerShortcuts->AddChildToHorizontalBox(XboxIcon)->SetVerticalAlignment(VAlign_Center);
    auto* Separator = WidgetTree->ConstructWidget<UTextBlock>();
    Separator->SetText(FText::FromString(TEXT("/")));
    Separator->SetColorAndOpacity(TextColor);
    Separator->SetFont(LabelFont);
    auto* SeparatorSlot = ControllerShortcuts->AddChildToHorizontalBox(Separator);
    SeparatorSlot->SetPadding(FMargin(2.f, 0.f, 2.f, 0.f));
    SeparatorSlot->SetVerticalAlignment(VAlign_Center);
    auto* PlayStationIcon = WidgetTree->ConstructWidget<UImage>();
    PlayStationIcon->SetBrush(PlayStation);
    ControllerShortcuts->AddChildToHorizontalBox(PlayStationIcon)->SetVerticalAlignment(VAlign_Center);
    auto* ControllerSlot = Content->AddChildToHorizontalBox(ControllerShortcuts);
    ControllerSlot->SetPadding(ShortcutPadding);
    ControllerSlot->SetVerticalAlignment(VAlign_Center);
    ControllerShortcuts->SetVisibility(ESlateVisibility::Collapsed);

    auto* Text = WidgetTree->ConstructWidget<UTextBlock>();
    Text->SetText(NSLOCTEXT("ReditusParty", "DestroyAction", "Destroy Robot"));
    Text->SetColorAndOpacity(TextColor);
    Text->SetFont(LabelFont);
    Content->AddChildToHorizontalBox(Text)->SetVerticalAlignment(VAlign_Center);
    Content->SetVisibility(ESlateVisibility::HitTestInvisible);

    FButtonStyle Looks = Button->WidgetStyle;
    Looks.Normal = Looks.Disabled = Normal;
    Looks.Hovered = Looks.Pressed = Highlighted;
    Looks.NormalPadding = Looks.PressedPadding = FMargin(0.f);
    Button->SetStyle(Looks);
    auto* Fit = WidgetTree->ConstructWidget<UScaleBox>();
    Fit->SetStretch(EStretch::ScaleToFit);
    Fit->SetStretchDirection(EStretchDirection::DownOnly);
    Fit->AddChild(Content);
    if (auto* ButtonContentSlot = Cast<UButtonSlot>(Button->AddChild(Fit)))
    {
        ButtonContentSlot->SetHorizontalAlignment(HAlign_Fill);
        ButtonContentSlot->SetVerticalAlignment(VAlign_Fill);
        ButtonContentSlot->SetPadding(FMargin(12.f, 3.f, 12.f, 3.f));
    }
    Button->OnClicked.AddDynamic(this, &UReditusPartyDestroyControl::OpenConfirmation);
    WidgetTree->RootWidget = Button;
    Refresh();
}

void UReditusPartyDestroyControl::Refresh()
{
    auto* View = Party.Get();
    if (!ConfirmedCharacter.IsNone())
    {
        const auto* Dialog = Confirmation.Get();
        if (Dialog && Dialog->IsInViewport()) return;
        CloseConfirmation(true);
    }
    const auto* Controller = UReditusPartyRosterView::GetController(View);
    const auto* UsingKeyboard = IsValid(Controller) ? FindFProperty<FBoolProperty>(Controller->GetClass(), TEXT("IsUsingKeyboard")) : nullptr;
    const bool bKeyboard = !UsingKeyboard || UsingKeyboard->GetPropertyValue_InContainer(Controller);
    if (KeyboardShortcut && ControllerShortcuts && bKeyboard != bKeyboardGlyph)
    {
        bKeyboardGlyph = bKeyboard;
        KeyboardShortcut->SetVisibility(bKeyboard ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        ControllerShortcuts->SetVisibility(bKeyboard ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    }
    FName Core;
    const auto ID = UReditusPartyRosterView::GetHighlightedCharacter(View);
    SetVisibility(ReditusPartyDestroyControlPrivate::CanOpen(View, ID, Core)
        ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}

void UReditusPartyDestroyControl::OpenConfirmation()
{
    using namespace ReditusPartyDestroyControlPrivate;
    auto* View = Party.Get();
    if (!IsValid(View) || !View->GetIsEnabled() || !ConfirmedCharacter.IsNone()) return;
    const auto ID = UReditusPartyRosterView::GetHighlightedCharacter(View);
    FName Core;
    if (!CanOpen(View, ID, Core)) return;

    auto* Player = Cast<APlayerController>(UReditusPartyRosterView::GetController(View));
    if (!Player) Player = View->GetOwningPlayer();
    const TCHAR* Path = TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/UI/Dialogues/BP_YesNoDialogue.BP_YesNoDialogue_C");
    auto* Class = LoadClass<UUserWidget>(nullptr, Path);
    auto* Dialog = Class && Player ? CreateWidget<UUserWidget>(Player, Class) : nullptr;
    if (!Dialog || !Bind(Dialog, TEXT("OnYes"), this, GET_FUNCTION_NAME_CHECKED(UReditusPartyDestroyControl, ConfirmDestroy))
        || !Bind(Dialog, TEXT("OnNo"), this, GET_FUNCTION_NAME_CHECKED(UReditusPartyDestroyControl, CancelDestroy)))
    {
        UE_LOG(LogTemp, Warning, TEXT("Reditus could not open the Destroy Robot confirmation dialog."));
        return;
    }

    const FText Name = UReditusPartyRosterView::GetDisplayName(ID);
    FText Description = FText::Format(NSLOCTEXT("ReditusParty", "DestroyNoCore", "Permanently remove {0} from the party?"), Name);
    if (!Core.IsNone())
        Description = FText::Format(NSLOCTEXT("ReditusParty", "DestroyWithCore", "Permanently remove {0} and recover {1} \u00D71?"),
            Name, UReditusPartyRosterView::GetCoreDisplayName(Core));
    else if (UReditusPartyRosterView::HasRobotGivenCore(UReditusPartyRosterView::GetController(View), ID))
        Description = FText::Format(NSLOCTEXT("ReditusParty", "DestroyCoreRecovered", "Permanently remove {0}? Its core was already recovered."), Name);
    SetText(Dialog, TEXT("dialogueTitle"), NSLOCTEXT("ReditusParty", "DestroyTitle", "Destroy Robot"));
    SetText(Dialog, TEXT("dialogueText"), Description);
    if (const auto* Selected = FindFProperty<FBoolProperty>(Dialog->GetClass(), TEXT("isYesSelected")))
        Selected->SetPropertyValue_InContainer(Dialog, false);
    bPartyWasEnabled = View->GetIsEnabled();
    if (const auto* Blocked = FindFProperty<FBoolProperty>(View->GetClass(), InputBlocked))
    {
        bPartyWasBlocked = Blocked->GetPropertyValue_InContainer(View);
        Blocked->SetPropertyValue_InContainer(View, true);
    }
    View->SetIsEnabled(false);
    ConfirmedCharacter = ID;
    Confirmation = Dialog;
    Dialog->AddToViewport(85);
}

void UReditusPartyDestroyControl::ConfirmDestroy()
{
    using namespace ReditusPartyDestroyControlPrivate;
    auto* View = Party.Get();
    auto* Controller = UReditusPartyRosterView::GetController(View);
    const FName ID = ConfirmedCharacter;
    FName Core;
    if (View && CanOpen(View, ID, Core))
    {
        if (auto* Function = Controller->FindFunction(DestroyEvent))
        {
            if (const auto* Parameter = FindFProperty<FNameProperty>(Function, TEXT("CharacterID")))
            {
                FStructOnScope Params(Function);
                Parameter->SetPropertyValue_InContainer(Params.GetStructMemory(), ID);
                Controller->ProcessEvent(Function, Params.GetStructMemory());
                CallNoArguments(View, TEXT("UpdatePartyUI"));
            }
        }
    }
    CloseConfirmation(true);
}

void UReditusPartyDestroyControl::CancelDestroy()
{
    CloseConfirmation(true);
}

void UReditusPartyDestroyControl::CloseConfirmation(bool bRestoreFocus)
{
    using namespace ReditusPartyDestroyControlPrivate;
    if (ConfirmedCharacter.IsNone()) return;
    if (auto* Dialog = Confirmation.Get())
        if (Dialog->IsInViewport()) Dialog->RemoveFromParent();
    ConfirmedCharacter = NAME_None;
    Confirmation.Reset();
    if (auto* View = Party.Get())
    {
        View->SetIsEnabled(bPartyWasEnabled);
        if (const auto* Blocked = FindFProperty<FBoolProperty>(View->GetClass(), InputBlocked))
            Blocked->SetPropertyValue_InContainer(View, bPartyWasBlocked);
        if (bRestoreFocus && View->IsInViewport() && !bPartyWasBlocked)
            CallNoArguments(View, TEXT("FocusOnThisUI"));
    }
}

void UReditusPartyDestroyControl::NativeDestruct()
{
    CloseConfirmation(false);
    Super::NativeDestruct();
}
