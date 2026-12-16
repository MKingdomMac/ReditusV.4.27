#include "ReditusDefenseEncounter.h"
#include "../UI/ReditusPartyRosterView.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "UObject/UnrealType.h"
#include "GameFramework/PlayerController.h"

namespace
{
    TSharedRef<SWidget> Text(const FText& Value,int32 Size=16,FLinearColor Color=FLinearColor::White)
    { return SNew(STextBlock).Text(Value).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"),Size)).ColorAndOpacity(Color).AutoWrapText(true); }
    TSharedRef<SWidget> Button(const FText& Label,FOnClicked Click)
    { return SNew(SButton).ContentPadding(FMargin(10,6)).OnClicked(Click)[Text(Label)]; }
}
TSharedRef<SWidget> UReditusDefenseWidget::RebuildWidget()
{
    const bool Setup=Encounter && Encounter->State==EReditusDefenseState::Setup;
    bIsFocusable=Setup;
    TSharedRef<SWidget> Panel=SNew(SBox).WidthOverride(Setup ? 1080.f : 390.f).MaxDesiredHeight(Setup ? 780.f : 250.f)
        [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"))).Padding(18).BorderBackgroundColor(FLinearColor(0.025f,0.035f,0.055f,0.97f))[SAssignNew(Content,SVerticalBox)]];
    Refresh();
    if (Encounter && Encounter->State==EReditusDefenseState::Unstarted)
        return SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
            +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0,0,0,55)[Panel];
    if (Setup) return SNew(SOverlay)
        +SOverlay::Slot()[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"))).BorderBackgroundColor(FLinearColor(0,0,0,0.65f))]
        +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[Panel];
    const TWeakObjectPtr<AReditusDefenseEncounter> Weak(Encounter);
    return SNew(SOverlay).Visibility_Lambda([Weak]
    {
        const auto* Player=Weak.IsValid() ? Weak->GetDefensePlayer() : nullptr;
        const auto* State=Player ? FindFProperty<FByteProperty>(Player->GetClass(),TEXT("gameState")) : nullptr;
        const bool Explore=Player && (!State || (State->Enum && State->GetPropertyValue_InContainer(Player)==State->Enum->GetValueByNameString(TEXT("NewEnumerator0"))));
        return Explore ? EVisibility::Visible : EVisibility::Collapsed;
    })+SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(20,85)[Panel];
}
FReply UReditusDefenseWidget::NativeOnKeyDown(const FGeometry& Geometry,const FKeyEvent& Key)
{
    if (Key.GetKey()==EKeys::Escape && Encounter && Encounter->State==EReditusDefenseState::Setup)
    { Encounter->CancelSetup();return FReply::Handled(); }
    return Super::NativeOnKeyDown(Geometry,Key);
}
void UReditusDefenseWidget::Refresh()
{
    if (!Content || !IsValid(Encounter)) return;
    Content->ClearChildren();
    const TWeakObjectPtr<AReditusDefenseEncounter> Weak(Encounter);
    const bool Setup=Encounter->State==EReditusDefenseState::Setup;
    if (Encounter->State==EReditusDefenseState::Unstarted)
    {
        Content->AddSlot().AutoHeight()[Text(NSLOCTEXT("ReditusDefense","Station","[E / A]    Defend Caeser"),22,FLinearColor(1.f,.78f,.35f))];
        Content->AddSlot().AutoHeight().Padding(0,6,0,0)[Text(NSLOCTEXT("ReditusDefense","StationHelp","Intercept all three patrols before they reach the supplies."))];
        return;
    }
    Content->AddSlot().AutoHeight().Padding(0,0,0,10)[Text(Setup ? NSLOCTEXT("ReditusDefense","Title","Deploy three squads") : NSLOCTEXT("ReditusDefense","HUDTitle","Three-route defense"),22,FLinearColor(1.f,0.78f,0.35f))];
    if (!Setup)
    {
        Content->AddSlot().AutoHeight().Padding(0,0,0,10)[SNew(STextBlock).AutoWrapText(true).Text_Lambda([Weak] { return Weak.IsValid() ? Weak->Status : FText::GetEmpty(); })];
        for (int32 I=0;I<3;++I)
        {
            Content->AddSlot().AutoHeight().Padding(0,2)
            [SNew(SButton).ContentPadding(8)
                .IsEnabled_Lambda([Weak] { return Weak.IsValid() && Weak->State==EReditusDefenseState::Running; })
                .OnClicked_Lambda([Weak,I] { if (Weak.IsValid()) Weak->SwitchSquad(I);return FReply::Handled(); })
                [SNew(STextBlock).Text_Lambda([Weak,I]
                {
                    if (!Weak.IsValid()) return FText::GetEmpty();
                    const FString Selected=Weak->SelectedSquad==I ? TEXT("> ") : TEXT("");
                    if (Weak->StageAttackers && Weak->Objective && Weak->Objective->ActorHasTag(TEXT("DefenseCasualty")))
                    {
                        const TCHAR* Direction=I==0 ? TEXT("West") : I==1 ? TEXT("North") : TEXT("East");
                        const auto Team=Weak->GetSquadUnits(I);
                        const FString Leader=Team.Num() ? Team[0].ToString() : FString();
                        const TCHAR* Progress=Weak->GetRemainingAttackers(I)>0 ? TEXT("Incoming") : TEXT("Clear");
                        return FText::FromString(FString::Printf(TEXT("%s%d   %s   /   %s   •   %s"),*Selected,I+1,Direction,*Leader,Progress));
                    }
                    return FText::FromString(FString::Printf(TEXT("%s%d: Squad %d  |  Route %d: %d remaining"),*Selected,I+1,I+1,I+1,Weak->GetRemainingAttackers(I)));
                })]];
        }
        return;
    }
    auto* Draft=Encounter->Draft;if (!Draft) return;
    Content->AddSlot().AutoHeight().Padding(0,0,0,10)[Text(FText::Format(NSLOCTEXT("ReditusDefense","Instructions","Choose from Reserve. At least one unit per squad; maximum {0}. Each unit can be used once."),FText::AsNumber(Draft->MaximumSquadSize)))];
    FText Reason;Draft->Validate(Reason);
    Content->AddSlot().AutoHeight().Padding(0,0,0,10)[Text(Reason,16,FLinearColor(1.f,0.75f,0.4f))];
    TSharedRef<SHorizontalBox> Columns=SNew(SHorizontalBox);
    for (int32 I=0;I<3;++I)
    {
        TSharedRef<SVerticalBox> Squad=SNew(SVerticalBox);
        Squad->AddSlot().AutoHeight().Padding(5)[Text(FText::Format(NSLOCTEXT("ReditusDefense","SquadTitle","Squad {0}  ({1}/{2})"),FText::AsNumber(I+1),FText::AsNumber(Draft->Squads[I].Units.Num()),FText::AsNumber(Draft->MaximumSquadSize)),18)];
        if (!Draft->Squads[I].Units.Num()) Squad->AddSlot().AutoHeight().Padding(5)[Text(NSLOCTEXT("ReditusDefense","Empty","Empty"),16,FLinearColor(0.6f,0.65f,0.7f))];
        for (FName ID:Draft->Squads[I].Units)
            Squad->AddSlot().AutoHeight().Padding(4)
            [Button(FText::Format(NSLOCTEXT("ReditusDefense","RemoveUnit","{0}  -  Remove"),UReditusPartyRosterView::GetDisplayName(ID)),FOnClicked::CreateWeakLambda(this,[this,Weak,ID]
            { if (Weak.IsValid() && Weak->Draft) { Weak->Draft->Remove(ID);Refresh(); }return FReply::Handled(); }))];
        Columns->AddSlot().FillWidth(1).Padding(4)[SNew(SBorder).Padding(8).BorderBackgroundColor(FLinearColor(0.1f,0.12f,0.16f,1))[Squad]];
    }
    Content->AddSlot().AutoHeight().Padding(0,0,0,15)[Columns];
    Content->AddSlot().AutoHeight().Padding(0,0,0,5)[Text(NSLOCTEXT("ReditusDefense","Reserve","Available reserves"),18)];
    TSharedRef<SScrollBox> Available=SNew(SScrollBox);
    for (FName ID:Draft->Eligible)
    {
        bool Used=false;for (const auto& Squad:Draft->Squads) Used=Used || Squad.Units.Contains(ID);
        if (Used) continue;
        TSharedRef<SHorizontalBox> Row=SNew(SHorizontalBox);
        Row->AddSlot().FillWidth(1).VAlign(VAlign_Center)[Text(UReditusPartyRosterView::GetDisplayName(ID))];
        for (int32 I=0;I<3;++I)
            Row->AddSlot().AutoWidth().Padding(4,0)
            [SNew(SButton).ContentPadding(FMargin(10,6)).IsEnabled(Draft->Squads[I].Units.Num()<Draft->MaximumSquadSize)
                .OnClicked_Lambda([this,Weak,ID,I] { if (Weak.IsValid() && Weak->Draft) { Weak->Draft->Assign(ID,I);Refresh(); }return FReply::Handled(); })
                [Text(FText::Format(NSLOCTEXT("ReditusDefense","Assign","To Squad {0}"),FText::AsNumber(I+1)))]];
        Available->AddSlot().Padding(4)[Row];
    }
    Content->AddSlot().FillHeight(1).MaxHeight(300)[Available];
    TSharedRef<SHorizontalBox> Actions=SNew(SHorizontalBox);
    Actions->AddSlot().FillWidth(1).Padding(4)
    [Button(NSLOCTEXT("ReditusDefense","Cancel","Cancel"),FOnClicked::CreateLambda([Weak] { if (Weak.IsValid()) Weak->CancelSetup();return FReply::Handled(); }))];
    Actions->AddSlot().FillWidth(1).Padding(4)
    [SNew(SButton).ContentPadding(FMargin(10,6)).IsEnabled_Lambda([Weak] { FText Why;return Weak.IsValid() && Weak->CanStart(Why); })
        .OnClicked_Lambda([Weak] { if (Weak.IsValid()) Weak->StartDefense();return FReply::Handled(); })[Text(NSLOCTEXT("ReditusDefense","Start","Start defense"))]];
    Content->AddSlot().AutoHeight().Padding(0,12,0,0)[Actions];
}
