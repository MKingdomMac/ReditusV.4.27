#include "ReditusEncyclopedia.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/NativeWidgetHost.h"
#include "Containers/Ticker.h"
#include "Engine/Font.h"
#include "Styling/CoreStyle.h"
#include "UObject/GCObject.h"
#include "UObject/UObjectIterator.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace ReditusPauseMenuStylePrivate
{
    FSlateBrush Frame(FVector2D AuthoredSize, bool bSelected, bool bPanel);
}

namespace ReditusEncyclopedia
{
    // Match BP_EncyclopediaMenu's menuButtons array. Its input bindings,
    // highlight sound, cancel event and pause-menu focus remain in charge.
    struct FTopic
    {
        const TCHAR* Item;
        const TCHAR* Section;
        const TCHAR* Title;
        const TCHAR* Lead;
        const TCHAR* Tactic;
        const TCHAR* Example;
        const TCHAR* Keys;
    };

    static const FTopic Topics[]={
        { TEXT("AMP"), TEXT("BATTLE"), TEXT("Power up with AMP"),
          TEXT("Raise AMP before you commit to an attack or skill. Each point makes the action stronger. Lower it again if you want to save points."),
          TEXT("Watch exhaustion. A powerful turn can leave a party member unable to act when you need them most."),
          TEXT("Try two points of AMP on an enemy's weakness. Keep a second attacker ready to follow up when it staggers."),
          TEXT("Raise  Q / RB        Lower  Tab / LB") },
        { TEXT("Caesar"), TEXT("TIMING"), TEXT("Chain a bonus attack"),
          TEXT("Watch Caesar as he starts his attack. When the timing prompt appears, press the indicated button for another hit."),
          TEXT("Wait for the prompt before pressing. Holding the button from the command menu can cost you the opening."),
          TEXT("A chain can help finish a staggered target. Check who has aggro first if Caesar needs to protect the party."),
          TEXT("Follow the bonus attack prompt") },
        { TEXT("Stagger"), TEXT("BATTLE"), TEXT("Break enemy stamina"),
          TEXT("The reticle shows enemy stamina. Hitting a weakness or landing a critical hit drains it. At zero, the enemy staggers."),
          TEXT("A staggered enemy cannot attack for 10 seconds. Every hit against it is critical during that window."),
          TEXT("Use Airloft's Analyze to check weaknesses. If a foe changes form, check again before spending AMP."),
          TEXT("Stagger window   10 seconds") },
        { TEXT("The forge"), TEXT("EQUIPMENT"), TEXT("Improve your equipment"),
          TEXT("Take materials and recipes to a forge. Check the ingredients and the result before committing your supplies."),
          TEXT("Shops sell base gear. Use the forge to upgrade a weapon you want to keep. Compare its result with the gear you already wear."),
          TEXT("A quest reward can save you a purchase. Check your pack for a Scrap Sword or Scrap Rifle before visiting the bazaar."),
          TEXT("Equipment    /    Materials    /    Recipes") },
        { TEXT("Explore Skills"), TEXT("EXPLORATION"), TEXT("Explore with your party"),
          TEXT("Switch leaders with Tab or LT. Augustus and Caesar can move heavy objects. With Airloft leading, hold C or RB to cloak for 5 MP."),
          TEXT("Cloak breaks pursuit. Release when the enemy turns away, then touch its back for an ambush. You can also cloak from Explore Skills."),
          TEXT("Put Macy in the lead. Jump, release, then jump again in midair to reach high ledges you passed earlier."),
          TEXT("Switch  Tab / LT        Cloak  C / RB        Jump  Space / A") },
        { TEXT("Battle icons"), TEXT("BATTLE"), TEXT("Read the battlefield"),
          TEXT("Look for the aggro marker over the ally drawing attention. The stamina display tells you how close an enemy is to stagger."),
          TEXT("Check a target with Analyze before choosing an element. A weakness takes extra damage. A resistance reduces it."),
          TEXT("A full Overdrive gauge opens a special action. Check its requirements. Some actions need another party member's gauge to be full too."),
          TEXT("Weak   150%        Resist   50%") },
        { TEXT("Robots & cores"), TEXT("PARTY"), TEXT("Robots and cores"),
          TEXT("Use Hack on a compatible robot and complete the negotiation to recruit it. Check your party and reserve space."),
          TEXT("Dismantling a recruited robot removes it from the party. Check the core you will recover before confirming. Use the core from Items outside battle."),
          TEXT("Installation consumes the core and replaces the recipient's affinities. A Heremus Rover core resists Earth and Wind but is weak to Lightning and Holy."),
          TEXT("Hack    /    Party    /    Items") },
        { TEXT("Travel & save"), TEXT("EXPLORATION"), TEXT("Plan the next leg"),
          TEXT("Look for a book on a pedestal to save your journey. Keep a save before setting out into an unfamiliar area."),
          TEXT("Fast travel is locked inside Bandit Cave until you discover the Barracks travel point near Gregorios. Walk up to it to unlock your return route."),
          TEXT("Before a long trip, check HP, MP and equipment. Keep 5 MP on Airloft if you plan to slip past an enemy."),
          TEXT("Save at the book pedestal") },
        { TEXT("Aggro"), TEXT("BATTLE"), TEXT("Draw attacks away"),
          TEXT("Hard hits and healing draw enemy attention. The marked ally is a likely target. Defending can lower the pressure on them."),
          TEXT("Use Caesar's Rage Bait to pull attention away from a vulnerable ally. Watch the marker move before you plan your next action."),
          TEXT("When Airloft hits the boar's weakness with AMP, he draws aggro. Have Caesar use Rage Bait, then prepare to block."),
          TEXT("Rage Bait   10 MP") },
        { TEXT("Block"), TEXT("TIMING"), TEXT("Build Overdrive"),
          TEXT("Watch the incoming hit. Press the block button at the timing prompt, just before the attack lands."),
          TEXT("A successful block halves the damage and builds Overdrive. Watch for a new prompt on the next incoming hit."),
          TEXT("When the gauge fills, select Overdrive. AMP can strengthen it too. Check the enemy's affinities before choosing a target."),
          TEXT("Block   Space / LB") }
    };

    class SFieldBook final : public SCompoundWidget, public FGCObject
    {
        TWeakObjectPtr<UUserWidget> Menu;
        FSlateBrush Panel, Cursor;
        FSlateColorBrush Shade{FLinearColor(.004f,.009f,.018f,.78f)};
        FSlateColorBrush Line{FLinearColor(.73f,.46f,.17f,.72f)};
        FSlateColorBrush Ink{FLinearColor(.013f,.023f,.04f,.88f)};
        const FLinearColor Gold{1.f,.74f,.32f}, Ivory{1.f,.94f,.79f}, Cool{.51f,.80f,.85f};
        TArray<UObject*> Resources;
        TSharedPtr<SVerticalBox> Page;
        int32 Current=INDEX_NONE;

        TSharedRef<STextBlock> Label(const FString& Value, int32 Size, FLinearColor Color, float Wrap=0.f) const
        {
            auto Font=Resources[0] ? FSlateFontInfo(Resources[0],Size) : FCoreStyle::GetDefaultFontStyle("Regular",Size);
            return SNew(STextBlock).Text(FText::FromString(Value)).Font(Font).ColorAndOpacity(Color)
                .WrapTextAt(Wrap).ShadowOffset(FVector2D(1.f,2.f)).ShadowColorAndOpacity(FLinearColor::Black);
        }

        int32 Index() const
        {
            if (Menu.IsValid())
                if (auto* P=FindFProperty<FIntProperty>(Menu->GetClass(),TEXT("selectedButtonIndex")))
                    return FMath::Clamp(P->GetPropertyValue_InContainer(Menu.Get()),0,int32(UE_ARRAY_COUNT(Topics))-1);
            return 0;
        }

        FReply Select(int32 I)
        {
            if (Menu.IsValid() && Index()!=I)
            {
                auto* P=FindFProperty<FIntProperty>(Menu->GetClass(),TEXT("selectedButtonIndex"));
                auto* Change=Menu->FindFunction(TEXT("ChangeHighlightedButton"));
                if (P && Change)
                {
                    P->SetPropertyValue_InContainer(Menu.Get(),I);
                    Menu->ProcessEvent(Change,nullptr);
                }
            }
            return FReply::Handled();
        }

        void DrawPage(int32 I)
        {
            Current=I;
            Page->ClearChildren();
            const FTopic& Topic=Topics[I];
            Page->AddSlot().AutoHeight()[Label(FString::Printf(TEXT("%s     /     %02d"),Topic.Section,I+1),16,Cool)];
            Page->AddSlot().AutoHeight().Padding(0,10,0,14)[Label(Topic.Title,27,Gold)];
            Page->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(2)[SNew(SImage).Image(&Line)]];
            Page->AddSlot().AutoHeight().Padding(0,16,0,20)
            [
                SNew(SBorder).BorderImage(&Ink).Padding(FMargin(16,10))[Label(Topic.Keys,17,Cool,710)]
            ];
            Page->AddSlot().AutoHeight()[Label(Topic.Lead,19,Ivory,735)];
            Page->AddSlot().AutoHeight().Padding(0,15,0,0)[Label(Topic.Tactic,19,Ivory,735)];
            Page->AddSlot().FillHeight(1.f).VAlign(VAlign_Bottom).Padding(0,12,0,0)
            [
                SNew(SBorder).BorderImage(&Ink).Padding(FMargin(18,13))
                [ SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight()[Label(TEXT("FIELD NOTE"),15,Gold)]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,5,0,0)[Label(Topic.Example,17,Ivory,690)] ]
            ];
        }

    public:
        SLATE_BEGIN_ARGS(SFieldBook) {}
        SLATE_END_ARGS()
        void Construct(const FArguments&, UUserWidget* View)
        {
            Menu=View;
            Panel=ReditusPauseMenuStylePrivate::Frame(FVector2D(64,64),false,true);
            Cursor=ReditusPauseMenuStylePrivate::Frame(FVector2D(48,48),true,false);
            Panel.TintColor=FLinearColor(1.f,1.f,1.f,.96f);
            Resources.Add(LoadObject<UFont>(nullptr,TEXT("/Game/Pixel2D/Fonts/Pixellari_Font.Pixellari_Font")));
            Resources.Add(Panel.GetResourceObject());
            Resources.Add(Cursor.GetResourceObject());
            TSharedRef<SVerticalBox> List=SNew(SVerticalBox);
            for (int32 I=0; I<int32(UE_ARRAY_COUNT(Topics)); ++I)
            {
                const FTopic& Topic=Topics[I];
                List->AddSlot().FillHeight(1.f).Padding(0,2)
                [
                    SNew(SButton).ButtonStyle(FCoreStyle::Get(),"NoBorder").IsFocusable(false)
                    .ContentPadding(0).OnClicked(this,&SFieldBook::Select,I)
                    [ SNew(SBorder).BorderImage_Lambda([this,I]()->const FSlateBrush*{return I==Current ? &Cursor : &Ink;})
                        .VAlign(VAlign_Center).Padding(FMargin(14,4))
                        [ SNew(SHorizontalBox)
                            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,14,0)
                            [Label(FString::Printf(TEXT("%02d"),I+1),16,Gold)]
                            +SHorizontalBox::Slot().VAlign(VAlign_Center)[Label(Topic.Item,20,Ivory)] ] ]
                ];
            }
            ChildSlot
            [
                SNew(SBorder).BorderImage(&Shade).Padding(18)
                [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
                    [ SNew(SBox).WidthOverride(1176).HeightOverride(682)
                        [ SNew(SVerticalBox)
                            +SVerticalBox::Slot().AutoHeight().Padding(8,0,8,10)
                            [ SNew(SHorizontalBox)
                                +SHorizontalBox::Slot()[Label(TEXT("Encyclopedia"),34,Ivory)]
                                +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                                [Label(TEXT("REDITUS     /     FIELD GUIDE"),16,Gold)] ]
                            +SVerticalBox::Slot().FillHeight(1.f)
                            [ SNew(SHorizontalBox)
                                +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(320)
                                    [SNew(SBorder).BorderImage(&Panel).Padding(16)[List]]]
                                +SHorizontalBox::Slot().Padding(14,0,0,0)
                                [SNew(SBorder).BorderImage(&Panel).Padding(FMargin(34,24))
                                    [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                                        [ SNew(SBox).WidthOverride(772).MinDesiredHeight(520)[SAssignNew(Page,SVerticalBox)] ] ]] ]
                            +SVerticalBox::Slot().AutoHeight().Padding(8,10,8,0)
                            [ SNew(SHorizontalBox)
                                +SHorizontalBox::Slot().VAlign(VAlign_Center)[Label(TEXT("Topics     W / S      D-pad      Mouse wheel"),16,Ivory)]
                                +SHorizontalBox::Slot().AutoWidth()
                                [ SNew(SButton).ButtonStyle(FCoreStyle::Get(),"NoBorder").IsFocusable(false)
                                    .OnClicked_Lambda([this](){
                                        if (Menu.IsValid()) if (auto* Close=Menu->FindFunction(TEXT("ClosePauseMenu")))
                                            Menu->ProcessEvent(Close,nullptr);
                                        return FReply::Handled();
                                    })[Label(TEXT("Back     Esc / B"),18,Gold)] ] ]
                        ]
                    ]
                ]
            ];
            DrawPage(Index());
        }

        virtual void AddReferencedObjects(FReferenceCollector& Collector) override
        {
            Collector.AddReferencedObjects(Resources);
        }
        virtual void Tick(const FGeometry& Geometry, double Time, float Delta) override
        {
            SCompoundWidget::Tick(Geometry,Time,Delta);
            if (Current!=Index()) DrawPage(Index());
        }
        virtual FReply OnMouseWheel(const FGeometry&, const FPointerEvent& Event) override
        {
            return Select(FMath::Clamp(Index()+(Event.GetWheelDelta()>0.f ? -1 : 1),0,int32(UE_ARRAY_COUNT(Topics))-1));
        }
    };

    static bool Mount(UUserWidget& View)
    {
        auto* Tree=View.WidgetTree;
        auto* Root=Tree ? Cast<UCanvasPanel>(Tree->RootWidget) : nullptr;
        if (!Root || !FindFProperty<FIntProperty>(View.GetClass(),TEXT("selectedButtonIndex")) ||
            !View.FindFunction(TEXT("ChangeHighlightedButton")) || !View.FindFunction(TEXT("ClosePauseMenu"))) return false;
        const FName Name(TEXT("ReditusFieldBook"));
        if (Tree->FindWidget(Name)) return true;
        auto* Host=Tree->ConstructWidget<UNativeWidgetHost>(UNativeWidgetHost::StaticClass(),Name);
        Host->SetContent(SNew(SFieldBook,&View));
        auto* Slot=Root->AddChildToCanvas(Host);
        if (!Slot) return false;
        Slot->SetAnchors(FAnchors(0,0,1,1));
        Slot->SetOffsets(FMargin(0));
        Slot->SetZOrder(10);
        for (auto* Child:Root->GetAllChildren())
            if (Child!=Host) Child->SetVisibility(ESlateVisibility::Collapsed);
        View.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        return true;
    }

    void Watch(UUserWidget* Pause)
    {
        if (!IsValid(Pause) || Pause->GetClass()->GetFName()!=TEXT("BP_PauseMenu_C")) return;
        // The Blueprint opens this particular page directly, bypassing the
        // normal StylePauseChild callback. Look only while its parent is hidden.
        FTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
            [Parent=TWeakObjectPtr<UUserWidget>(Pause),Book=TWeakObjectPtr<UUserWidget>()](float) mutable
            {
                if (!Parent.IsValid() || !Parent->IsInViewport()) return false;
                if (Parent->GetVisibility()!=ESlateVisibility::Hidden ||
                    (Book.IsValid() && Book->IsInViewport())) return true;
                for (TObjectIterator<UUserWidget> It; It; ++It)
                    if (It->GetClass()->GetFName()==TEXT("BP_EncyclopediaMenu_C") && It->IsInViewport() &&
                        It->GetOwningPlayer()==Parent->GetOwningPlayer() && Mount(**It))
                    {
                        Book=*It;
                        break;
                    }
                return true;
            }),.12f);
    }
}

