#pragma once

#include "CoreMinimal.h"
#include "EngineUtils.h"
#include "Engine/PostProcessVolume.h"
#include "DialogueUserWidget.h"
#include "ReditusDialoguePresentationWidget.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "UObject/UnrealType.h"

// Rediit Camp V2 only. The sequence owns blocking and visibility. A line
// selects a held expression, never a timed turn back to an unrelated pose.
struct FRediitLineActing
{
    struct FPlayer
    {
        TWeakObjectPtr<UPaperFlipbookComponent> Part;
        FVector Previous;
        bool Held=false;
        bool Reversed=false;
        void Release()
        {
            if (Held && Part.IsValid())
            {
                if (Reversed) Part->Reverse(); else Part->Play();
            }
            Held=false;
        }
        void Update()
        {
            auto* C=Part.Get();
            if (!C) return;
            const FVector Here=C->GetComponentLocation();
            const bool Resting=Here.Equals(Previous,.015f);
            Previous=Here;
            // Only walking cycles have to stop when their marks are reached.
            // Reading a line must never stop a gesture, laugh or ambient loop.
            if (!Resting || !C->IsVisible() || C->GetOwner()->IsHidden() ||
                !C->GetOwner()->ActorHasTag(TEXT("RC_Travel")))
            {
                Release();
                return;
            }
            if (C->IsPlaying() && C->GetFlipbookLengthInFrames()>1)
            {
                Reversed=C->IsReversing();
                C->Stop();
                C->SetPlaybackPositionInFrames(0,false);
                Held=true;
            }
        }
    };
    // The seated children reuse the ordinary NPC Blueprint. It selects a
    // one-frame directional idle on BeginPlay and after an interaction.
    // Substitute only the facing at the board, never a turn towards the player.
    struct FChessSeat
    {
        TWeakObjectPtr<UPaperFlipbookComponent> Part;
        FName Idle;
        const TCHAR* BookPath;
        void Update() const
        {
            auto* C=Part.Get();
            if (!C || !C->GetFlipbook() || C->GetFlipbook()->GetFName()!=Idle) return;
            if (auto* Book=LoadObject<UPaperFlipbook>(nullptr,BookPath))
            {
                C->SetFlipbook(Book);
                C->SetLooping(true);
                C->Play();
            }
        }
    };
    TArray<FChessSeat> Chess;
    TArray<FPlayer> CastMembers;
    TWeakObjectPtr<UPaperFlipbookComponent> Pair, Supper, Augustus;
    TWeakObjectPtr<APostProcessVolume> AirloftPortrait;
    TWeakObjectPtr<AActor> Leaving, Table;
    TWeakObjectPtr<UDialogueUserWidget> Dialogue;
    TWeakObjectPtr<UWorld> World;
    FDelegateHandle Started,BeforeAdvance;
    enum class EResponse : uint8 { None, Laugh, Retort };
    EResponse Response=EResponse::None;
    float Serving=0, HandOff=0, Reaction=0, Fold=0;
    bool GaveFlower=false, AtDinner=false;
    static void Pose(UPaperFlipbookComponent* C,int32 Frame)
    {
        if (!C) return;
        if (C->IsPlaying()) C->Stop();
        // Paper2D includes the right boundary of a cel. Sample its centre.
        if (C->GetFlipbook() && C->GetFlipbookFramerate()>0)
        {
            const float Time=(Frame+.5f)/C->GetFlipbookFramerate();
            if (!FMath::IsNearlyEqual(C->GetPlaybackPosition(),Time)) C->SetPlaybackPosition(Time,false);
        }
    }
    static bool Visible(AActor* A) {return IsValid(A) && !A->IsHidden();}
    void Init(UWorld* InWorld)
    {
        World=InWorld;
        for (TActorIterator<AActor> It(InWorld);It;++It)
        {
            auto* A=*It;
            if (A->GetFName()==TEXT("GirlChild_2"))
                Chess.Add({A->FindComponentByClass<UPaperFlipbookComponent>(),TEXT("GirlChildRightIdle"),
                           TEXT("/Game/CampOverlook/Art/F_RC2_ChessGirl.F_RC2_ChessGirl")});
            if (A->GetFName()==TEXT("BoyChild_2"))
                Chess.Add({A->FindComponentByClass<UPaperFlipbookComponent>(),TEXT("BoyChildLeftIdle1"),
                           TEXT("/Game/CampOverlook/Art/F_RC2_ChessBoy.F_RC2_ChessBoy")});
            if (A->ActorHasTag(TEXT("RC_StillCast")))
            {
                TInlineComponentArray<UPaperFlipbookComponent*> Sprites(A);
                for (auto* C:Sprites)
                    if (C->GetFName()==TEXT("PaperFlipbook") || C->GetFName()==TEXT("RenderComponent"))
                        CastMembers.Add({C,C->GetComponentLocation()});
            }
            if (A->ActorHasTag(TEXT("RC_Profiles"))) Pair=A->FindComponentByClass<UPaperFlipbookComponent>();
            if (A->ActorHasTag(TEXT("RC_Counsel"))) Augustus=A->FindComponentByClass<UPaperFlipbookComponent>();
            if (A->ActorHasTag(TEXT("RC_AirloftPortrait"))) AirloftPortrait=Cast<APostProcessVolume>(A);
            if (A->ActorHasTag(TEXT("RC_Dining"))) Supper=A->FindComponentByClass<UPaperFlipbookComponent>();
            if (A->ActorHasTag(TEXT("RC_EmptyTable"))) Table=A;

            if (A->GetFName()==TEXT("AugustusFront_29")) Leaving=A;

        }
        Started=UDialogueUserWidget::OnInitializedNative().AddRaw(this,&FRediitLineActing::OnDialogue);
        BeforeAdvance=UReditusDialoguePresentationWidget::OnBeforeLineAdvance().AddRaw(this,&FRediitLineActing::OnAdvance);
    }
    void OnDialogue(UDialogueUserWidget* W)
    {
        if (W && World.IsValid() && W->GetWorld()==World.Get()) Dialogue=W;
    }
    static FName ReadLine(UDialogueUserWidget* W,int32& Id)
    {
        Id=INDEX_NONE;
        if (!W || !W->IsInViewport() || !W->IsVisible()) return NAME_None;
        const auto* Field=FindFProperty<FStructProperty>(W->GetClass(),TEXT("CurrentNode"));
        const auto* Asset=FindFProperty<FObjectPropertyBase>(W->GetClass(),TEXT("InDialogue"));
        auto* D=Asset?Asset->GetObjectPropertyValue_InContainer(W):nullptr;
        if (!D || !Field || Field->Struct!=FDialogueNode::StaticStruct()) return NAME_None;
        Id=Field->ContainerPtrToValuePtr<FDialogueNode>(W)->id;
        return D->GetFName();
    }
    void OnAdvance(UDialogueUserWidget* W,float& Seconds)
    {
        int32 Id;
        if (W!=Dialogue.Get() || !Pair.IsValid() || !Visible(Pair->GetOwner())) return;
        const FName Name=ReadLine(W,Id);
        // Sequencer already leaves a gap after each of these final nodes.
        // Arm the reaction here, without extending the existing pause.
        Reaction=0;
        Response=EResponse::None;
        if (Name==TEXT("TheresaCeaserConvo") && Id==1) Response=EResponse::Laugh;
        if (Name==TEXT("TheresaCeaserConvo1") && Id==3) Response=EResponse::Retort;
        if (Name!=TEXT("TheresaCeaserConvo2") || Id!=3 || GaveFlower) return;
        GaveFlower=true;
        HandOff=1.52f;
        Seconds=HandOff;
        Pose(Pair.Get(),4);
    }
    void Tick(float Delta)
    {
        int32 Id;
        const FName Name=ReadLine(Dialogue.Get(),Id);
        if (AirloftPortrait.IsValid()) AirloftPortrait->bEnabled=Name==TEXT("AirloftIntro");
        for (auto& Member:CastMembers) Member.Update();
        for (const auto& Seat:Chess) Seat.Update();
        if (Augustus.IsValid())
        {
            const bool Warning=Name==TEXT("TheresaCeaserConvo3") && Id==10;
            Fold=Warning ? FMath::Min(.3f,Fold+Delta) : 0.f;
            Pose(Augustus.Get(), Warning ? FMath::Clamp(1+FMath::FloorToInt(Fold*10.f),1,3) : 0);
        }
        if (Pair.IsValid())
        {
            if (!Visible(Pair->GetOwner()))
            {
                Response=EResponse::None;
                Reaction=HandOff=0;
                GaveFlower=false;
                Pose(Pair.Get(),0);
            }
            else if (HandOff>0)
            {
                HandOff=FMath::Max(0.f,HandOff-Delta);
                Pose(Pair.Get(),4+FMath::Clamp(FMath::FloorToInt((1.52f-HandOff)*9.f),0,11));
            }
            else
            {
                int32 Frame=GaveFlower?17:0;
                // Only act in the text-free interval. A new line always wins,
                // even when skipping, advancing quickly or playing at low FPS.
                if (Name.IsNone() && Response!=EResponse::None)
                {
                    Reaction+=Delta;
                    if (Response==EResponse::Laugh)
                    {
                        // A single laugh with a held crest, then a quiet settle.
                        static constexpr int32 LaughFrames[]={0,19,2,2,19,2,19,19,0};
                        const int32 Beat=FMath::FloorToInt(Reaction*5.f);
                        if (Beat<UE_ARRAY_COUNT(LaughFrames)) Frame=LaughFrames[Beat];
                        else Response=EResponse::None;
                    }
                    else if (Reaction<.22f) Frame=3;
                    else if (Reaction<1.05f) Frame=20;
                    else Response=EResponse::None;
                }
                else
                {
                    if (Reaction>0.f) Response=EResponse::None;
                    if (Name==TEXT("TheresaCeaserConvo1") && Id==1) Frame=1;
                    if (Name==TEXT("TheresaCeaserConvo2"))
                    {
                        if (Id==4 || Id==6 || Id==7 || Id==8) GaveFlower=true;
                        Frame=GaveFlower?(Id==4?16:17):0;
                    }
                }
                Pose(Pair.Get(),Frame);
            }
        }
        if (Supper.IsValid())
        {
            const bool Dining=Visible(Supper->GetOwner());
            if (Dining!=AtDinner)
            {
                if (Table.IsValid()) Table->SetActorHiddenInGame(Dining);
                AtDinner=Dining;
                Serving=0;
            }
            if (Dining)
            {
                // Cel 0 is the bare table and 16 is the separate departure
                // pose. Keep the three diners on their own clock, including
                // when the same dialogue node stays open for several bites.
                static constexpr int32 Bites[]={
                    1,1,2,3,4,5,5,6,6,7,8,1,1,1,
                    9,9,10,11,12,13,13,14,14,15,8,1,1,1,1
                };
                const float Rate=FMath::Max(1.f,Supper->GetFlipbookFramerate());
                Serving=FMath::Fmod(Serving+Delta*Rate,float(UE_ARRAY_COUNT(Bites)));
                const int32 Frame=Bites[FMath::FloorToInt(Serving)];
                Pose(Supper.Get(),Visible(Leaving.Get())?16:Frame);
            }
        }
    }
    ~FRediitLineActing()
    {
        if (AirloftPortrait.IsValid()) AirloftPortrait->bEnabled=false;
        if (Started.IsValid()) UDialogueUserWidget::OnInitializedNative().Remove(Started);
        if (BeforeAdvance.IsValid()) UReditusDialoguePresentationWidget::OnBeforeLineAdvance().Remove(BeforeAdvance);
        for (auto& Member:CastMembers) Member.Release();
        if (AtDinner && Table.IsValid()) Table->SetActorHiddenInGame(false);
    }
};

