#include "ReditusBattleHUDWidget.h"
#include "ReditusBattleHUDPresenterComponent.h"
#include "ReditusEscapeRunnerWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

void UReditusBattleHUDWidget::SetEscapePresenter(UReditusBattleHUDPresenterComponent* Presenter)
{ EscapePresenter=Presenter; }

bool UReditusBattleHUDWidget::ObserveEscapeButton(FKey Key, bool bPressed, bool bRepeat)
{
    if (!EscapePresenter) return false;
    // Track keys even before the prompt, preventing a held direction from completing it.
    // Outside the active game viewport, only release stale key ownership.
    if (!HasGameInputFocus(true))
    {
        if (!bPressed) EscapePresenter->ForgetEscapeButton(Key);
        return false;
    }
    const bool bOwned=EscapePresenter->IsEscapeInputLocked();
    if (bOwned && !bPressed) PressedKeys.Remove(Key);
    const bool bHandled=EscapePresenter->HandleEscapeButton(Key,bPressed,bRepeat);
    if (!bOwned) return false;
    ObserveKey(Key);
    const bool bUtility=Key==EKeys::Escape || Key==EKeys::Gamepad_Special_Right || Key==EKeys::LeftControl;
    return !bUtility || bHandled;
}

bool UReditusBattleHUDWidget::ObserveEscapeAxis(FKey Key, float Value)
{
    if (!EscapePresenter) return false;
    if (!HasGameInputFocus(true)) return false;
    const bool bOwned=EscapePresenter->IsEscapeInputLocked();
    const bool bHandled=EscapePresenter->HandleEscapeAxis(Key,Value);
    if (bOwned && FMath::Abs(Value)>0.3f) ObserveKey(Key);
    return bOwned || bHandled;
}

void UReditusBattleHUDWidget::BuildEscapeOverlay()
{
    if (!DesignCanvas) return;
    UVerticalBox* Stack=WidgetTree->ConstructWidget<UVerticalBox>();
    const auto Add=[Stack](UWidget* Child,float Spacing)
    {
        auto* ChildSlot=Stack->AddChildToVerticalBox(Child);
        ChildSlot->SetHorizontalAlignment(HAlign_Fill); ChildSlot->SetPadding(FMargin(0.f,Spacing,0.f,0.f));
    };
    EscapeTitle=MakeText(FText::FromString(TEXT("ESCAPE")),26);
    EscapeTitle->SetColorAndOpacity(Gold); EscapeTitle->SetJustification(ETextJustify::Center); Add(EscapeTitle,0.f);
    EscapeInstruction=MakeText(FText::GetEmpty(),18);
    EscapeInstruction->SetAutoWrapText(true); EscapeInstruction->SetJustification(ETextJustify::Center); Add(EscapeInstruction,10.f);
    EscapeBarSize=WidgetTree->ConstructWidget<USizeBox>(); EscapeBarSize->SetHeightOverride(32.f);
    UCanvasPanel* Bar=WidgetTree->ConstructWidget<UCanvasPanel>(); EscapeBarSize->AddChild(Bar); Add(EscapeBarSize,14.f);
    const auto Rect=[this,Bar](FLinearColor Color,float Left,float Right)
    {
        UImage* Image=WidgetTree->ConstructWidget<UImage>(); Image->SetColorAndOpacity(Color);
        auto* BarSlot=Bar->AddChildToCanvas(Image);
        BarSlot->SetAnchors(FAnchors(Left,0.f,Right,1.f)); BarSlot->SetOffsets(FMargin(0.f));
        return Image;
    };
    Rect(FLinearColor(0.025f,0.035f,0.06f,1.f),0.f,1.f);
    EscapeFill=Rect(FLinearColor(0.12f,0.35f,0.55f,1.f),0.f,0.f);
    EscapeZone=Rect(Gold,0.f,0.f);
    EscapeMarker=WidgetTree->ConstructWidget<UReditusEscapeRunnerWidget>();
    EscapeMarker->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* MarkerSlot=Bar->AddChildToCanvas(EscapeMarker);
    MarkerSlot->SetAnchors(FAnchors(0.f,0.5f));
    MarkerSlot->SetAlignment(FVector2D(0.5f,0.5f));
    EscapePrompt=MakeText(FText::GetEmpty(),38); EscapePrompt->SetJustification(ETextJustify::Center); Add(EscapePrompt,14.f);
    EscapeCountdown=MakeText(FText::GetEmpty(),18); EscapeCountdown->SetJustification(ETextJustify::Center); Add(EscapeCountdown,8.f);
    EscapePanelSize=WidgetTree->ConstructWidget<USizeBox>(); EscapePanelSize->SetWidthOverride(660.f); EscapePanelSize->AddChild(Stack);
    EscapeFrame=MakeFrame(EscapePanelSize,FMargin(20.f));
    auto* FrameSlot=DesignCanvas->AddChildToCanvas(EscapeFrame);
    FrameSlot->SetAnchors(FAnchors(0.5f,0.42f)); FrameSlot->SetAlignment(FVector2D(0.5f,0.5f));
    FrameSlot->SetAutoSize(true); FrameSlot->SetPosition(FVector2D::ZeroVector); FrameSlot->SetZOrder(100);
    EscapeFrame->SetVisibility(ESlateVisibility::Collapsed);
}

void UReditusBattleHUDWidget::SetEscapeView(const FReditusEscapeView& View,const FReditusEscapeSettings& Settings)
{
    EscapeView=View;
    if (!EscapeFrame) return;
    const bool bRecovery=View.RecoveryRemaining>0.f;
    const bool bDirection=View.Phase==EReditusEscapePhase::Direction;
    const bool bBar=View.Phase==EReditusEscapePhase::AwaitHold || View.Phase==EReditusEscapePhase::Holding;
    const bool bQueued=View.Phase==EReditusEscapePhase::Queued;
    EscapeFrame->SetVisibility(bRecovery || bDirection || bBar || bQueued ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    EscapePanelSize->SetWidthOverride(FReditusEscapeChallenge::FiniteClamp(Settings.PanelWidth,300.f,1000.f,660.f));
    auto* FrameSlot=CastChecked<UCanvasPanelSlot>(EscapeFrame->Slot);
    FrameSlot->SetAnchors(FAnchors(0.5f,FReditusEscapeChallenge::FiniteClamp(Settings.ScreenVerticalAnchor,0.2f,0.65f,0.42f)));
    const float BarHeight=FReditusEscapeChallenge::FiniteClamp(Settings.BarHeight,16.f,80.f,32.f);
    EscapeBarSize->SetHeightOverride(BarHeight);
    EscapeBarSize->SetVisibility(bBar ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    EscapePrompt->SetFont(Font(FMath::Clamp(Settings.PromptFontSize,20,64)));
    EscapePrompt->SetRenderOpacity(bDirection ? View.PromptOpacity : 1.f);
    EscapeZone->SetColorAndOpacity(Settings.SuccessZoneColor);
    auto* FillSlot=CastChecked<UCanvasPanelSlot>(EscapeFill->Slot);
    FillSlot->SetAnchors(FAnchors(0.f,0.f,View.Progress,1.f));
    auto* ZoneSlot=CastChecked<UCanvasPanelSlot>(EscapeZone->Slot);
    ZoneSlot->SetAnchors(FAnchors(View.ZoneStart,0.f,View.ZoneEnd,1.f));
    auto* MarkerSlot=CastChecked<UCanvasPanelSlot>(EscapeMarker->Slot);
    MarkerSlot->SetAnchors(FAnchors(View.Progress,0.5f));
    const float RunnerHeight=BarHeight*FReditusEscapeChallenge::FiniteClamp(Settings.RunnerScale,0.75f,2.f,1.4f);
    MarkerSlot->SetSize(FVector2D(RunnerHeight*24.f/26.f,RunnerHeight));
    MarkerSlot->SetPosition(FVector2D::ZeroVector);
    EscapeMarker->Configure(Settings.RunnerColor,Settings.RunnerFramesPerSecond,bBar);
    const bool bGamepad=InputDevice!=EReditusHUDInputDevice::KeyboardMouse;
    const FKey Hold=bGamepad ? Settings.GamepadHoldKey : Settings.KeyboardHoldKey;
    const FString HoldName=Hold==EKeys::SpaceBar ? TEXT("SPACE") : Hold==EKeys::Gamepad_FaceButton_Bottom ? TEXT("BOTTOM FACE BUTTON") : Hold.GetDisplayName().ToString().ToUpper();
    FString Title=TEXT("ESCAPE"), Instruction, Prompt, Countdown;
    if (bRecovery)
    {
        Title=TEXT("ESCAPE FAILED"); Instruction=TEXT("Party cannot act or block. Enemies are still attacking!");
        Prompt=FString::Printf(TEXT("%.1f s"),View.RecoveryRemaining);
        Countdown=TEXT("Commands return when recovery ends.");
    }
    else if (bQueued) Instruction=TEXT("Waiting for the current action to finish...");
    else if (bBar)
    {
        Instruction=FString::Printf(TEXT("Hold %s, then RELEASE inside the highlighted zone."),*HoldName);
        Prompt=View.Phase==EReditusEscapePhase::Holding ? TEXT("RELEASE IN THE ZONE") : FString::Printf(TEXT("HOLD %s"),*HoldName);
        Countdown=TEXT("Then respond to one flashing direction.");
    }
    else if (bDirection)
    {
        const TCHAR* Names[]={TEXT("UP"),TEXT("RIGHT"),TEXT("DOWN"),TEXT("LEFT")};
        const FKey Keys[]={Settings.KeyboardUpKey,Settings.KeyboardRightKey,Settings.KeyboardDownKey,Settings.KeyboardLeftKey};
        const int32 Index=static_cast<int32>(View.Direction);
        Instruction=bGamepad ? TEXT("Flick the LEFT STICK now!") : TEXT("Press the matching direction now!");
        Prompt=FString::Printf(TEXT("%s  [%s]"),Names[Index],bGamepad ? TEXT("LEFT STICK") : *Keys[Index].GetDisplayName().ToString().ToUpper());
        Countdown=FString::Printf(TEXT("%.2f s"),View.ResponseRemaining);
    }
    const auto UpdateText=[](UTextBlock* Text,const FString& Value)
    { if (Text->GetText().ToString()!=Value) Text->SetText(FText::FromString(Value)); };
    UpdateText(EscapeTitle,Title); UpdateText(EscapeInstruction,Instruction);
    UpdateText(EscapePrompt,Prompt); UpdateText(EscapeCountdown,Countdown);
}
