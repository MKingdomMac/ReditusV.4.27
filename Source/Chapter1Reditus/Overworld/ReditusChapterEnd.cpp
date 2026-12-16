#include "ReditusChapterEnd.h"
#include "ReditusFelnisScene.h"
#include "ReditusHeremusReadthrough.h"
#include "../UI/ReditusTutorialPrivate.h"
#include "Components/SceneComponent.h"
#include "Engine/Level.h"
#include "Misc/PackageName.h"
#include "Engine/LevelScriptActor.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/SaveGame.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Styling/CoreStyle.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SOverlay.h"
#include "UObject/UnrealType.h"

bool UReditusChapterEnd::ReportToHighPriest(AActor* Priest)
{
    if (!IsValid(Priest) || !Priest->GetLevel()) return false;
    ALevelScriptActor* Scene=Priest->GetLevel()->GetLevelScriptActor();
    auto* GI=Priest->GetGameInstance();
    if (!IsValid(Scene) || !IsValid(GI)) return false;
    UFunction* Event=Scene->FindFunction(TEXT("DealtWithBandits"));
    const auto* Seen=FindFProperty<FBoolProperty>(GI->GetClass(),TEXT("DealtWithBandits"));
    if (!Seen || Seen->GetPropertyValue_InContainer(GI) || !Event || Event->NumParms!=0) return false;
    // The existing scene already handles dialogue pauses, autosave, credits
    // and return to the title. Commit the flag before dispatch to guard reentry.
    Seen->SetPropertyValue_InContainer(GI,true);
    Scene->ProcessEvent(Event,nullptr);
    return true;
}

class SQuickSandRescue final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SQuickSandRescue) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,AReditusFelnisRescue* Actor)
    {
        Owner=Actor;
#if WITH_EDITOR
        Line.bShowDialogue=Actor->bPreviewDraftScenes;
#endif
    }
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(820,484); }
    virtual bool SupportsKeyboardFocus() const override {return true;}
    virtual FReply OnKeyDown(const FGeometry&,const FKeyEvent& Event) override
    {
        FKey K=Event.GetKey();
        if(Event.IsRepeat()) return FReply::Handled();
#if WITH_EDITOR
        if(bAtBorder && Readthrough.Current())
        {
            bool Close=K==EKeys::Escape || K==EKeys::Gamepad_FaceButton_Right;
            if(K==EKeys::Left || K==EKeys::Gamepad_DPad_Left)Readthrough.Back();
            if(K==EKeys::SpaceBar || K==EKeys::Enter || K==EKeys::Gamepad_FaceButton_Bottom)Close=Readthrough.Next();
            if(Close && Owner.IsValid())Owner->CloseRescue(false);
            else Invalidate(EInvalidateWidgetReason::Paint);
            return FReply::Handled();
        }
#endif
        if(K==EKeys::Escape || K==EKeys::Gamepad_FaceButton_Right)
        {
            if(Owner.IsValid()) Owner->CloseRescue(Line.State==ReditusRescue::Stage::Safe);
        }
        else
        {
            const bool Skip=K==EKeys::LeftShift || K==EKeys::RightShift || K==EKeys::Gamepad_FaceButton_Top;
            if(Skip || K==EKeys::SpaceBar || K==EKeys::Enter || K==EKeys::Gamepad_FaceButton_Bottom)
            {
                if(Line.Confirm(Skip) && Owner.IsValid()) Owner->CloseRescue(true);
            }
        }
        return FReply::Handled();
    }
    virtual FReply OnKeyUp(const FGeometry&, const FKeyEvent& Event) override
    {
        FKey K=Event.GetKey();
        if(K==EKeys::SpaceBar || K==EKeys::Enter || K==EKeys::Gamepad_FaceButton_Bottom) Line.bHeld=false;
        if(K==EKeys::Left||K==EKeys::A||K==EKeys::Gamepad_DPad_Left||K==EKeys::Right||K==EKeys::D||K==EKeys::Gamepad_DPad_Right) KeyAxis=0;
        return FReply::Handled();
    }
    virtual FReply OnAnalogValueChanged(const FGeometry&,const FAnalogInputEvent& E) override
    {
        if(E.GetKey()==EKeys::Gamepad_LeftX) Stick=FMath::Abs(E.GetAnalogValue())>.25f ? E.GetAnalogValue() : 0;
        return FReply::Handled();
    }
    bool bActive=false;
    bool bAtBorder=false;
#if WITH_EDITOR
    bool bOfferReading=false;
    ReditusReadthrough::FScene Readthrough;
#endif
    void Advance(float Dt,APlayerController* PC)
    {
#if WITH_EDITOR
        if(bAtBorder)return;
#endif
        const auto Down=[PC](FKey K){return PC->IsInputKeyDown(K);};
        float Axis=Stick;
        if(Down(EKeys::Left)||Down(EKeys::A)||Down(EKeys::Gamepad_DPad_Left))Axis=-1;
        if(Down(EKeys::Right)||Down(EKeys::D)||Down(EKeys::Gamepad_DPad_Right))Axis=1;
        if(FMath::Abs(KeyAxis)>.1f)Axis=KeyAxis;
        Line.AdvanceTime(FMath::Min(.075f,Dt),Axis);
        Invalidate(EInvalidateWidgetReason::Paint);
    }
    virtual FReply OnPreviewKeyDown(const FGeometry& G,const FKeyEvent& E) override
    {
        auto K=E.GetKey();
        if(K==EKeys::Left || K==EKeys::A || K==EKeys::Gamepad_DPad_Left) KeyAxis=-1;
        if(K==EKeys::Right || K==EKeys::D || K==EKeys::Gamepad_DPad_Right) KeyAxis=1;
        return FReply::Unhandled();
    }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 L,const FWidgetStyle&,bool) const override
    {
        using namespace ReditusRescue;
        const auto Color=[](const TCHAR* S){return FLinearColor::FromSRGBColor(FColor::FromHex(S));};
        const auto Ink=Color(TEXT("191b29")),Gold=Color(TEXT("f2b960")),Cream=Color(TEXT("fff2d2")),
            Teal=Color(TEXT("58d9cd")),Rust=Color(TEXT("b65335")),Iron=Color(TEXT("364453"));
        const auto Box=[&](float X,float Y,float W,float H,FLinearColor C)
        {
            FSlateDrawElement::MakeBox(Out,L++,G.ToPaintGeometry(FVector2D(X,Y),FVector2D(W,H)),FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,C);
        };
        const auto Text=[&](float X,float Y,const FString& S,int Size,FLinearColor C)
        {
            FSlateDrawElement::MakeText(Out,L++,G.ToPaintGeometry(FVector2D(X,Y),FVector2D(800,36)),S,FCoreStyle::GetDefaultFontStyle("Bold",Size),ESlateDrawEffect::None,C);
        };
#if WITH_EDITOR
        if(bAtBorder && bOfferReading)
        {
            if(!bActive)
            {
                Box(117,374,586,76,Ink);Box(117,374,4,76,Gold);
                Text(139,384,TEXT("The Badlands pass is closed. Return to Deep Heremus."),14,Cream);
                Text(139,416,TEXT("T / Y     Rehearse After the Quicksand in editor"),14,Teal);
                return L;
            }
            if(const auto* Page=Readthrough.Current())
            {
                Box(20,266,780,212,Ink);Box(20,266,780,4,Gold);
                Text(40,280,Page->Shot,14,Gold);
                Text(617,282,FString::Printf(TEXT("DRAFT    %02d / %02d"),Readthrough.Index+1,Readthrough.Pages.Num()),12,Gold);
                Text(40,308,Page->Speaker,17,Page->bDirection?Gold:Teal);
                Text(40,343,Page->First,16,Cream);
                Text(40,373,Page->Second,16,Cream);
                Box(40,415,738,2,Iron);
                Text(40,435,TEXT("Left    Back"),13,Teal);
                Text(315,435,TEXT("Space / A    Next"),13,Teal);
                Text(630,435,TEXT("Esc / B    End"),13,Gold);
                return L;
            }
        }
#endif
        if(!bActive)
        {
            if(bAtBorder)
            {
                Box(126,392,568,52,Ink);Box(126,392,4,52,Gold);
                Text(148,407,TEXT("The Badlands pass is closed. Return to Deep Heremus."),14,Cream);
                return L;
            }
            Box(147,358,526,88,Ink);Box(147,358,4,88,Teal);
            Text(171,370,TEXT("Rescue Neo V"),16,Cream);
            Text(171,406,TEXT("T  /  Gamepad Y      Ready Airloft's line"),14,Teal);return L;
        }
        Box(0,0,820,484,Ink);Box(0,0,820,4,Gold);
        Text(26,15,TEXT("AIRLOFT     /     RESCUE NEO V"),17,Cream);
        const FBeat* Beat=Line.Current();
        const EGesture Gesture=Beat ? Beat->Gesture : EGesture::Idle;
        const bool Safe=Line.State==Stage::Safe;
        if(Safe) Text(649,18,TEXT("RESCUED"),14,Teal);
        else if(!Beat && Line.State!=Stage::Retry)
        {
            Text(675,18,FString::Printf(TEXT("%02d s"),FMath::Max(0,FMath::CeilToInt(Line.Remaining))),14,Line.Remaining<6?Rust:Gold);
            if(Line.State==Stage::Reel)
            {
                Text(458,18,TEXT("PULL"),12,Teal);
                Box(533,24,116,10,Iron);
                Box(533,24,116*Line.Progress,10,Teal);
            }
        }
        Box(24,57,772,277,Color(TEXT("c87c46")));
        // Distant stacks recede behind two stepped sandstone ridges.
        const auto Haze=Color(TEXT("e59a67")),Clay=Color(TEXT("aa5840")),Ochre=Color(TEXT("d9844d")),
                   Far=Color(TEXT("97515b")),Smoke=Color(TEXT("633c4b")),Sand=Color(TEXT("efaa60"));
        Box(24,57,772,74,Haze);
        Box(24,57,772,23,Color(TEXT("d5795c")));
        Box(24,80,772,12,Color(TEXT("df8961")));
        for(int I=0;I<9;I++)
        {
            const int Half=FMath::RoundToInt(FMath::Sqrt(21.f-FMath::Square(float(I-4))))*4;
            Box(553-Half,69+I*4,2*Half,4,Color(TEXT("ffe8a5")));
        }
        for(int I=0;I<193;I++)
        {
            const int Y=92+4*FMath::RoundToInt(2*FMath::Sin(I*.14f)+FMath::Sin(I*.68f));
            Box(24+I*4,Y,4,133-Y,Far);
        }
        for(int I=0;I<10;I++)
        {
            int X=42+I*29+(I>5?421:0), Height=22+(I*17)%28;
            Box(X,122-Height,9,Height,Smoke);Box(X-2,121-Height,13,4,Smoke);
            Box(X+6,126-Height,3,Height-4,Far);Box(X-7,112,33,12,Smoke);
            if(I!=5&&I!=9)Box(X,100,30,4,Smoke);
        }
        for(int I=0;I<96;I++)
        {
            const int Y=115+4*FMath::RoundToInt(1.5f*FMath::Cos(I*.27f)+FMath::Sin(I*.56f));
            Box(24+8*I,Y,8,139-Y,Clay);
        }
        Box(24,136,772,78,Ochre);Box(24,136,772,3,Sand);
        for(int I=0;I<66;I++)
        {
            const int Wave=FMath::RoundToInt(3*FMath::Sin(Line.Time*1.75f+I))*2;
            Box(36+(I*187)%690+Wave,144+(I*53)%180,9+(I%8)*6,2,I%3?Ochre:Sand);
        }
        for(float Lane:{.19f,.5f,.81f})
        {
            const float X=60+700*Lane;
            for(int I=0;I<7;I++)
            {
                const float Width=72-FMath::Square(I-3)*5;
                Box(X-Width,167+I*5,2*Width,5,I==0||I==6?Sand:I==3?Smoke:Clay);
                int Offset=FMath::RoundToInt(6*FMath::Sin(Line.Time*3+I*2))*2;
                Box(X+Offset+(I%2?-38:28),167+I*5,14,2,I%2?Gold:Rust);
            }
            Box(X-25,181,50,6,Ink);
        }
        const float T=Line.Target(),Pull=Line.Progress;
        const int32 March=Gesture==EGesture::Robot ? FMath::FloorToInt(Line.BeatTime*4)%2 : 0;
        const float Leave=Gesture==EGesture::Farewell ? FMath::Clamp((Line.BeatTime-.45f)*.62f,0.f,1.f) : 0.f;
        const float X=Safe ? 465.f+Leave*280.f+March*6 : FMath::Lerp(60+700*T,410.f,Pull);
        const float Y=Safe ? 278.f-8*March-94*Leave : FMath::Lerp(180.f+4*FMath::Sin(5*Line.Time),299.f,Pull);
        // Four-tone pixel cutout. The creature grows as the winch pulls it closer.
        const TCHAR* Fur[]={TEXT("#..........#"),TEXT("##........##"),TEXT("#o##....##o#"),TEXT("#ox######xo#"),TEXT(".#xxxxxxxx#."),TEXT(".#x*#xx#*x#."),TEXT(".#x##oo##x#."),TEXT("..#oo##oo#.."),TEXT(".oo#oooo#oo."),TEXT(".**######**.")};
        const float Px=4+FMath::FloorToFloat(Pull*2)-FMath::FloorToFloat(3*Leave);
        if(Leave<1.f)
        for(int Row=0;Row<10;Row++)for(int Col=0;Col<12;Col++)
        {
            if(Gesture==EGesture::Sink && Row>4) continue;
            TCHAR V=Fur[Row][Col];if(V!='.')Box(X+(Col-6)*Px,Y+(Row-9)*Px,Px,Px,V=='#'?Ink:V=='o'?Gold:V=='*'?Cream:Iron);
        }
        // The second Felnis waits on the near bank while Airloft draws the line in.
        Box(25,304,109,30,Smoke);Box(25,298,98,7,Gold);
        Box(42,307,24,15,Clay);Box(73,307,42,15,Clay);
        const float FriendX=Safe ? 355.f-Leave*281.f-6*March : 79.f;
        const float FriendY=Safe ? 278.f-94*Leave+6*March : 292.f;
        const float FriendPx=5.f-FMath::FloorToFloat(2*Leave);
        if(Leave<1.f)
        for(int Row=0;Row<10;Row++) for(int Col=0;Col<12;Col++)
        {
            const TCHAR V=Fur[Row][Col];
            if(V!='.')Box(FriendX+(Col-6)*FriendPx,FriendY+(Row-9)*FriendPx,FriendPx,FriendPx,V=='#'?Ink:V=='o'?Cream:V=='*'?Gold:Smoke);
        }
        if(Gesture==EGesture::Hug)
        {
            const auto Heart=Color(TEXT("ff7160"));
            for(float Mid:{X,FriendX})
            {
                const float Top=198.f+3*FMath::Sin(Line.BeatTime*4);
                Box(Mid-10,Top,8,4,Heart); Box(Mid+2,Top,8,4,Heart);
                for(int I=0;I<4;++I)Box(Mid-14+4*I,Top+4+I*4,28-8*I,4,Heart);
                Box(Mid-9,Top+4,4,4,Cream);
            }
        }
        if(Gesture==EGesture::Robot)
        {
            Box(X-4,Y-66,8,14,Iron); Box(X-6,Y-72,12,8,Teal);
            Box(FriendX+19,FriendY-20,24,6,Cream); Box(FriendX+19,FriendY-11,28,6,Gold);
        }
        Box(315,317,190,17,Smoke);Box(326,313,168,6,Gold);
        Box(362,300,96,26,Ink);Box(372,295,76,18,Iron);Box(386,292,48,9,Teal);
        for(int X0:{357,448}){
            Box(X0,286,15,39,Ink);Box(X0+3,288,9,27,Clay);Box(X0+3,291,9,5,Gold);
        }
        for(int I=0;I<6;++I)Box(380+I*11,303,7,12,I%2?Sand:Gold);
        if(Beat)
        {
            Box(24,339,772,2,Iron);
            Text(26,347,Beat->Speaker,15,Gold);
            Text(26,375,Beat->First,15,Cream);
            Text(26,402,Beat->Second,15,Cream);
            Text(26,445,TEXT("Space / A    Next"),13,Teal);
            Text(581,445,TEXT("Shift / Y    Skip scene"),13,Teal);
            return L;
        }
        if(Line.State==Stage::Aim||Line.State==Stage::Cast)
        {
            const float AimX=60+700*Line.Aim;
            Box(AimX-2,102,4,126,Teal);Box(AimX-19,207,38,4,Teal);
        }
        if(Line.State==Stage::Cast||Line.State==Stage::Reel)
        {
            float Fraction=Line.State==Stage::Cast ? Line.PhaseTime/.36f : 1.f;
            for(int I=0;I<=100;I++)
            {
                float U=Fraction*I/100;
                Box(FMath::Lerp(410.f,Line.State==Stage::Cast?60+700*Line.Aim:X,U),FMath::Lerp(292.f,Y,U)-42*FMath::Sin(U*PI)*(1-Pull),4,4,Cream);
            }
        }
        Box(24,347,772,12,Iron);
        if(Line.State==Stage::Reel)
        {
            Box(24+.24f*772,347,.55f*772,12,Teal);Box(22+772*Line.Tension,341,5,24,Cream);
            const bool Danger=Line.Slip>0;
            const TCHAR* Cue=Line.Tension>.79f ? TEXT("Release to ease the line") :
                Line.Tension<.24f ? TEXT("Hold to take up the slack") : TEXT("Keep the marker in the teal zone");
            Text(24,375,Cue,15,Danger?Gold:Cream);
            if(Danger) Box(24,407,772*FMath::Clamp(Line.Slip/.65f,0.f,1.f),4,Rust);
        }
        else
        {
            Box(24,347,FMath::Clamp(Line.Remaining/24,0.f,1.f)*772,12,Gold);
            Text(24,375,Line.State==Stage::Safe?TEXT("Neo V is safe."):
                Line.State==Stage::Retry?(Line.Remaining<=0?TEXT("Time ran out."):TEXT("The line slipped.")):
                Line.State==Stage::Cast?TEXT("Casting..."):TEXT("Aim ahead of Neo V with A / D or the left stick."),16,Cream);
        }
        Text(24,431,Safe?TEXT("Space / A    Continue"):Line.State==Stage::Retry?TEXT("Space / A    Retry"):
            Line.State==Stage::Reel?TEXT("Hold Space / A    Reel in"):TEXT("Space / A    Cast"),14,Teal);
        if(!Safe)Text(584,431,TEXT("Esc / B    Leave"),14,Gold);
        return L;
    }
private:
    TWeakObjectPtr<AReditusFelnisRescue> Owner;
    ReditusRescue::FRescueScene Line;
    float Stick=0,KeyAxis=0;
};

AReditusFelnisRescue::AReditusFelnisRescue()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("RescuePoint")));
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bTickEvenWhenPaused=true;
    SetActorEnableCollision(false);
}
void AReditusFelnisRescue::BeginPlay()
{
    Super::BeginPlay();
    // The next chapter's authored exit stays intact. Suppress its travel
    // trigger only in builds that have no destination map.
    if (!GetLevel() || FPackageName::DoesPackageExist(TEXT("/Game/maps/Badlands"))) return;
    for(AActor* Actor:GetLevel()->Actors)
    {
        if(!IsValid(Actor) || Actor->GetClass()->GetFName()!=TEXT("BP_Skinnydoornorth_C")) continue;
        const auto* Destination=FindFProperty<FNameProperty>(Actor->GetClass(),TEXT("WhereTo?"));
        const auto* Label=FindFProperty<FStrProperty>(Actor->GetClass(),TEXT("WhereTo?"));
        if(!(Destination && Destination->GetPropertyValue_InContainer(Actor)==TEXT("Badlands")) &&
           !(Label && Label->GetPropertyValue_InContainer(Actor)==TEXT("Badlands"))) continue;
        UnbuiltExit=Actor;
        Actor->SetActorEnableCollision(false);
        break;
    }
}
bool AReditusFelnisRescue::HasSetWaypoints(const UObject* Controller)
{
    if(!IsValid(Controller))return false;
    // QuickSand reads this controller map on entry and writes it after
    // AirloftFinishedDeploying, before reloading the party at the south end.
    auto* Map=FindFProperty<FMapProperty>(Controller->GetClass(),TEXT("StoryBasedBools"));
    if(!Map)return false;
    auto* Key=CastField<FByteProperty>(Map->KeyProp);
    auto* Value=CastField<FBoolProperty>(Map->ValueProp);
    if(!Key || !Value || !Key->Enum || Key->Enum->GetName()!=TEXT("E_StoryBasedBools"))return false;
    // The internal key is stable across translations of "WaypointSet".
    const int64 Number=Key->Enum->GetValueByNameString(TEXT("NewEnumerator4"));
    if(Number<0 || Number>255)return false;
    const uint8 Id=uint8(Number);
    FScriptMapHelper MapView(Map,Map->ContainerPtrToValuePtr<void>(Controller));
    const uint8* Entry=MapView.FindValueFromHash(&Id);
    return Entry && Value->GetPropertyValue(Entry);
}

bool AReditusFelnisRescue::CanStartRescue() const
{
    const auto* W=GetWorld();
    auto* PC=W?W->GetFirstPlayerController():nullptr;
    auto* Pawn=PC?PC->GetPawn():nullptr;
    if(bDone || bPlaying || !IsValid(Pawn) || !W->GetGameViewport() ||
        FVector::Dist2D(Pawn->GetActorLocation(),GetActorLocation())>PromptRadius ||
        FMath::Abs(Pawn->GetActorLocation().Z-GetActorLocation().Z)>330 ||
        UGameplayStatics::IsGamePaused(this) || PC->IsMoveInputIgnored() || !HasSetWaypoints(PC))return false;
    for(FName Name : {FName("IsSequence"),FName("InDialogue"),FName("In Dialogue"),FName("isInputBlocked"),FName("CanDeployWaypoint")})
        if(auto* B=FindFProperty<FBoolProperty>(PC->GetClass(),Name))
            if(B->GetPropertyValue_InContainer(PC))return false;
    auto* Save=ReditusMovementPrompt::FindStorySave(*W);
    auto* Flag=IsValid(Save)?FindFProperty<FBoolProperty>(Save->GetClass(),TEXT("FelnisRescued")):nullptr;
    return !Flag || !Flag->GetPropertyValue_InContainer(Save);
}

void AReditusFelnisRescue::ShowPanel()
{
    if(Layer)return;
    Panel=SNew(SQuickSandRescue,this);
    Layer=SNew(SOverlay)+SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
    [SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)[Panel.ToSharedRef()]];
    GetWorld()->GetGameViewport()->AddViewportWidgetContent(Layer.ToSharedRef(),1005);
}
bool AReditusFelnisRescue::ActivatePanel()
{
    if(!Panel || bPlaying || !FSlateApplication::IsInitialized() || !UGameplayStatics::SetGamePaused(this,true))return false;
    bPlaying=Panel->bActive=true;
    FSlateApplication::Get().SetKeyboardFocus(Panel,EFocusCause::SetDirectly);
    return true;
}
bool AReditusFelnisRescue::StartNeoVRescue()
{
    if(!CanStartRescue())return false;
    ShowPanel();
    Panel->bAtBorder=false;
    if(ActivatePanel())return true;
    ClearLayer();
    return false;
}
void AReditusFelnisRescue::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    UWorld* W=GetWorld();
    auto* PC=W?W->GetFirstPlayerController():nullptr;
    auto* Pawn=PC?PC->GetPawn():nullptr;
    auto* View=W?W->GetGameViewport():nullptr;
    if (!IsValid(Pawn)||!View){if(Layer)CloseRescue(false);return;}
    if (bPlaying)
    {
        if(!UGameplayStatics::IsGamePaused(this)){CloseRescue(false);return;}
        Panel->Advance(FApp::GetDeltaTime(),PC);
        return;
    }
    const bool AtBorder=UnbuiltExit.IsValid() &&
        FVector::DistSquared(Pawn->GetActorLocation(),UnbuiltExit->GetActorLocation())<FMath::Square(660.f);
    if(!AtBorder)
    {
        if(!bShowRescuePrompt || !CanStartRescue()){ClearLayer();return;}
        ShowPanel();
        Panel->bAtBorder=false;
        if(PC->WasInputKeyJustPressed(EKeys::T)||PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top))ActivatePanel();
        return;
    }
    auto* Save=ReditusMovementPrompt::FindStorySave(*W);
    auto* Flag=IsValid(Save)?FindFProperty<FBoolProperty>(Save->GetClass(),TEXT("FelnisRescued")):nullptr;
    bool Blocked=UGameplayStatics::IsGamePaused(this) || PC->IsMoveInputIgnored();
    for(FName Name : {FName("IsSequence"),FName("InDialogue"),FName("In Dialogue"),FName("isInputBlocked"),FName("CanDeployWaypoint")})
        if(auto* B=FindFProperty<FBoolProperty>(PC->GetClass(),Name)) Blocked|=B->GetPropertyValue_InContainer(PC);
    if(Blocked){ClearLayer();return;}
    ShowPanel();
    Panel->bAtBorder=AtBorder;
    const bool Start=PC->WasInputKeyJustPressed(EKeys::T)||PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top);
#if WITH_EDITOR
    const bool Offer=bPreviewDraftScenes && W->WorldType==EWorldType::PIE &&
        (bDone || (Flag && Flag->GetPropertyValue_InContainer(Save)));
    if(Panel->bOfferReading!=Offer)
    {
        Panel->bOfferReading=Offer;
        Panel->Invalidate(EInvalidateWidgetReason::Paint);
    }
    if(AtBorder)
    {
        if(!Offer || !Start)return;
        if(!Panel->Readthrough.Load())
        {
            UE_LOG(LogTemp,Warning,TEXT("Could not read ArtSource/Heremus/AfterTheQuicksand.md"));
            return;
        }
    }
#else
    if(AtBorder)return;
#endif
    if(Start)ActivatePanel();
}
void AReditusFelnisRescue::ClearLayer()
{
    if (Layer && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Layer.ToSharedRef());
    Layer.Reset();Panel.Reset();
}
void AReditusFelnisRescue::CloseRescue(bool bRescued)
{
    const bool bNotify=bRescued && !bDone && bPlaying;
    if(bNotify)
    {
        bDone=true;
        auto* Save=ReditusMovementPrompt::FindStorySave(*GetWorld());
        if(IsValid(Save)) if(auto* Flag=FindFProperty<FBoolProperty>(Save->GetClass(),TEXT("FelnisRescued")))
            Flag->SetPropertyValue_InContainer(Save,true);
    }
    ClearLayer();
    if(bPlaying)
    {
        bPlaying=false;
        UGameplayStatics::SetGamePaused(this,false);
        if(FSlateApplication::IsInitialized())FSlateApplication::Get().SetAllUserFocusToGameViewport();
    }
    if(bNotify)OnNeoVRescued.Broadcast();
}
void AReditusFelnisRescue::EndPlay(const EEndPlayReason::Type Reason)
{
    CloseRescue(false);
    Super::EndPlay(Reason);
}

