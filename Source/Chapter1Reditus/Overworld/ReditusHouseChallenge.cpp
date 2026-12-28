#include "ReditusHouseChallenge.h"
#include "ReditusQuestSubsystem.h"
#include "DialogueUserWidget.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "PaperFlipbookComponent.h"
#include "PaperFlipbook.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

namespace HouseBattle
{
    static AActor* Ref(UObject* Owner,FName Name)
    {
        auto* F=IsValid(Owner)?FindFProperty<FObjectPropertyBase>(Owner->GetClass(),Name):nullptr;
        return F?Cast<AActor>(F->GetObjectPropertyValue_InContainer(Owner)):nullptr;
    }
    static AActor* Slot(AActor* Stage,FName Side,int Index)
    {
        auto* F=FindFProperty<FArrayProperty>(Stage->GetClass(),Side);
        auto* Elem=F?CastField<FObjectPropertyBase>(F->Inner):nullptr;
        if (!Elem) return nullptr;
        FScriptArrayHelper List(F,F->ContainerPtrToValuePtr<void>(Stage));
        return Index<List.Num()?Cast<AActor>(Elem->GetObjectPropertyValue(List.GetRawPtr(Index))):nullptr;
    }
}
void AReditusHouseChallenge::BeginPlay()
{
    Super::BeginPlay();
    // The controller targets BP_InteractionDetector actors. A cat character
    // on its own only implements the dialogue interface.
    if (IsValid(CatInteraction))
    {
        if (auto* Event=FindFProperty<FMulticastDelegateProperty>(CatInteraction->GetClass(),TEXT("OnInteracted")))
        {
            FScriptDelegate Handler;
            Handler.BindUFunction(this,GET_FUNCTION_NAME_CHECKED(AReditusHouseChallenge,AskCat));
            Event->AddDelegate(Handler,CatInteraction);
        }
    }
}
void AReditusHouseChallenge::ResetInteraction()
{
    if (IsValid(CatInteraction))
        if (auto* Reset=CatInteraction->FindFunction(TEXT("EnableInteraction")))
            CatInteraction->ProcessEvent(Reset,nullptr);
}
void AReditusHouseChallenge::AskCat()
{
    if (Step!=EStep::Home) return;
    APlayerController* PC=GetWorld()->GetFirstPlayerController();
    const auto* Field=IsValid(Cat)?FindFProperty<FObjectPropertyBase>(Cat->GetClass(),TEXT("Dialogue")):nullptr;
    auto* Invitation=Field?Cast<UDialogue>(Field->GetObjectPropertyValue_InContainer(Cat)):nullptr;
    if (!PC || !PC->GetPawn() || !Invitation || Cat->IsHidden() || PC->IsMoveInputIgnored())
    {
        ResetInteraction();
        return;
    }
    Player=PC;
    Enter(EStep::Asking);
    if (!SayLines(Invitation,Cat))
    {
        Enter(EStep::Home);
        ResetInteraction();
    }
}
void AReditusHouseChallenge::Land()
{
    if (Pouncer.IsValid()) Pouncer->SetRelativeLocation(Rest);
    Pouncer.Reset();
}
void AReditusHouseChallenge::UpdateBattle()
{
    using namespace HouseBattle;
    auto* PC=Player.Get();
    auto* Controller=Ref(PC,TEXT("battleController"));
    if (!PC || !Controller || Ref(Controller,TEXT("currentBattle"))!=Arena) return;
    if (!PC->GetPawn() && BattleLens.IsValid() && PC->GetViewTarget()==PC)
        PC->SetViewTarget(BattleLens.Get());
    auto* Boss=Slot(Arena,TEXT("enemyUnits"),0);
    if (!Boss) return;
    auto* Sprite=Boss->FindComponentByClass<UPaperFlipbookComponent>();
    TInlineComponentArray<UPaperFlipbookComponent*> Sprites(Boss);
    for (auto* Part:Sprites)
        if (Part->GetFlipbook() && Part->GetFlipbook()->GetName().StartsWith(TEXT("F_RC2_Hiss")) &&
            Part->GetFlipbook()->GetFName()!=TEXT("F_RC2_HissFever")) { Sprite=Part;break; }
    if (!Sprite || !Sprite->GetFlipbook() || Sprite->GetFlipbook()->GetFName()!=TEXT("F_RC2_HissBite"))
    {
        Land();
        return;
    }
    auto* Victim=Ref(Controller,TEXT("currentTargetUnit"));
    if (!Victim) return;
    if (!Pouncer.IsValid()) {Rest=Sprite->GetRelativeLocation();Pouncer=Sprite;}
    const float Time=Sprite->GetPlaybackPosition();
    const float T=FMath::Clamp(Time<=.39f ? (Time-.06f)/.33f : (.77f-Time)/.38f,0.f,1.f);
    const auto Origin=Sprite->GetAttachParent()?Sprite->GetAttachParent()->GetComponentTransform().TransformPosition(Rest):Rest;
    auto Aim=Victim->GetActorLocation()+FVector(-145,10,55);
    auto P=FMath::Lerp(Origin,Aim,T);
    P.Z+=4.f*72.f*T*(1.f-T);
    Sprite->SetWorldLocation(P);
}

AReditusHouseChallenge::AReditusHouseChallenge()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
}
void UHouseChallengeEvent::RecieveEventTriggered_Implementation(APlayerController* PC,AActor* NPC)
{
    UWorld* World=PC? PC->GetWorld() : NPC? NPC->GetWorld() : nullptr;
    if (!World) return;
    for (TActorIterator<AReditusHouseChallenge> It(World);It;++It)
        if (!NPC || NPC==It->Cat)
        {
            It->Follow(PC?PC:World->GetFirstPlayerController());
            return;
        }
}
void AReditusHouseChallenge::Enter(EStep Next)
{
    Step=Next;
    Elapsed=0.f;
    SetActorTickEnabled(Next!=EStep::Home);
}
void AReditusHouseChallenge::Follow(APlayerController* PC)
{
    if ((Step!=EStep::Home && Step!=EStep::Asking) || !PC || !PC->GetPawn() || !IsValid(Cat) || !IsValid(Arena) || !Chase || !Aftermath) return;
    Player=PC;
    Explorer=PC->GetPawn();
    WasHidden=Explorer->IsHidden();
    if (Step==EStep::Home)
    {
        const auto* Field=FindFProperty<FObjectPropertyBase>(Cat->GetClass(),TEXT("DialogueWidget"));
        Conversation=Field?Cast<UDialogueUserWidget>(Field->GetObjectPropertyValue_InContainer(Cat)):nullptr;
    }
    if (auto* Q=UReditusQuestSubsystem::GetQuestSystem(PC)) Q->StartQuest(Quest);
    Enter(EStep::Reply);
}
void AReditusHouseChallenge::Lock(bool Hold)
{
    auto* PC=Player.Get();
    if (!PC || Locked==Hold) return;
    Locked=Hold;
    PC->SetIgnoreMoveInput(Hold);
    PC->SetIgnoreLookInput(Hold);
    if (Hold && PC->GetPawn())
    {
        PC->StopMovement();
        PC->GetPawn()->ConsumeMovementInputVector();
        if (auto* Move=PC->GetPawn()->GetMovementComponent()) Move->StopMovementImmediately();
    }
}
bool AReditusHouseChallenge::PlayShot(ALevelSequenceActor* Scene)
{
    auto* Shot=IsValid(Scene)? Scene->GetSequencePlayer():nullptr;
    if (!IsValid(Shot)) return false;
    Shot->SetPlaybackPosition(FMovieSceneSequencePlaybackParams(FFrameTime(0),EUpdatePositionMethod::Jump));
    Shot->Play();
    return true;
}
bool AReditusHouseChallenge::StartBattle()
{
    auto* Event=Arena ? FindFProperty<FMulticastDelegateProperty>(Arena->GetClass(),TEXT("OnBattleOver")) : nullptr;
    auto* Start=Arena ? Arena->FindFunction(TEXT("StartBattle")) : nullptr;
    if (!Start && Arena) Start=Arena->FindFunction(TEXT("Start Battle"));
    auto* Spawns=Start ? FindFProperty<FArrayProperty>(Start,TEXT("TableEnemySpawns")) : nullptr;
    auto* Entry=Spawns ? CastField<FStructProperty>(Spawns->Inner) : nullptr;
    auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Enemies.DT_Enemies"));
    if (!Event || !Entry || !Table || !Table->FindRowUnchecked("HisHissness")) return false;
    FStructOnScope Args(Start);
    FScriptArrayHelper Slots(Spawns,Spawns->ContainerPtrToValuePtr<void>(Args.GetStructMemory()));
    uint8* Slot=Slots.GetRawPtr(Slots.AddValue());
    bool bBound=false;
    for (TFieldIterator<FProperty> It(Entry->Struct); It; ++It)
    {
        if (auto* Row=CastField<FStructProperty>(*It))
        {
            if (Row->Struct==FDataTableRowHandle::StaticStruct())
            {
                auto& Handle=*Row->ContainerPtrToValuePtr<FDataTableRowHandle>(Slot);
                Handle.DataTable=Table;
                Handle.RowName="HisHissness";
                bBound=true;
            }
        }
        else if (auto* Level=CastField<FIntProperty>(*It))
            if (It->GetName().StartsWith("Level")) Level->SetPropertyValue_InContainer(Slot,1);
    }
    if (!bBound) return false;
    if (auto* Flee=FindFProperty<FBoolProperty>(Start,TEXT("Can Flee From?")))
        Flee->SetPropertyValue_InContainer(Args.GetStructMemory(),false);
    UnbindBattle();
    FScriptDelegate D;
    D.BindUFunction(this,GET_FUNCTION_NAME_CHECKED(AReditusHouseChallenge,BattleOver));
    Event->AddDelegate(D,Arena);
    // Use the editor-authored camera for recovery if possession drops during the blend.
    BattleLens=HouseBattle::Ref(Arena,TEXT("staticCamera"));
    Arena->ProcessEvent(Start,Args.GetStructMemory());
    return true;
}

void AReditusHouseChallenge::UnbindBattle()
{
    if (Arena)
        if (auto* Event=FindFProperty<FMulticastDelegateProperty>(Arena->GetClass(),TEXT("OnBattleOver")))
        {
            FScriptDelegate D;
            D.BindUFunction(this,GET_FUNCTION_NAME_CHECKED(AReditusHouseChallenge,BattleOver));
            Event->RemoveDelegate(D,Arena);
        }
}


AReditusHouseChallenge* AReditusHouseChallenge::FindRunning(AActor* Encounter)
{
    if (IsValid(Encounter) && Encounter->ActorHasTag(TEXT("RC_HisHissness")))
        for (TActorIterator<AReditusHouseChallenge> It(Encounter->GetWorld());It;++It)
            if (It->Arena==Encounter && It->Step>=EStep::Fighting && It->Step<=EStep::Returning) return *It;
    return nullptr;
}
void AReditusHouseChallenge::RecordDefeat()
{
    if (Step!=EStep::Fighting) return;
    Enter(EStep::Lost);
}
void AReditusHouseChallenge::BattleOver(uint8 Result)
{
    if (Step==EStep::Fighting || Step==EStep::Lost)
    {
        if (Result!=1) { Finish(); return; }
        RecordDefeat();
    }
}
bool AReditusHouseChallenge::SayLines(UDialogue* Dialogue, AActor* Speaker)
{
    if (!Dialogue || !DialogueClass || !Player.IsValid()) return false;
    auto* Widget=Cast<UDialogueUserWidget>(CreateWidget<UUserWidget>(Player.Get(),DialogueClass));
    auto* Input=Widget? FindFProperty<FObjectPropertyBase>(Widget->GetClass(),TEXT("InDialogue")):nullptr;
    if (!Input || !Dialogue->IsA(Input->PropertyClass)) return false;
    Input->SetObjectPropertyValue_InContainer(Widget,Dialogue);
    Widget->NPCActor=Speaker;
    Conversation=Widget;
    Widget->AddToViewport(40);
    return Widget->IsInViewport();
}
void AReditusHouseChallenge::Tick(float Seconds)
{
    Super::Tick(Seconds);
    auto* PC=Player.Get();
    if (!PC) { Finish(); return; }
    Elapsed+=Seconds;
    const bool Talking=Conversation.IsValid() && Conversation->IsInViewport();
    switch (Step)
    {
    case EStep::Asking:
        // Declining leaves the quest untouched and the prompt reusable.
        if (!Talking && Elapsed>.18f)
        {
            Conversation.Reset();
            Enter(EStep::Home);
            ResetInteraction();
        }
        break;
    case EStep::Reply:
        if (Talking || Elapsed<.18f) break;
        Lock(true);
        if (Explorer.IsValid())
        {
            Explorer->SetActorLocation(Outside,false,nullptr,ETeleportType::TeleportPhysics);
            Explorer->SetActorHiddenInGame(true);
        }
        Cat->SetActorHiddenInGame(true);
        Enter(EStep::Leaving);
        PlayShot(Chase);
        break;
    case EStep::Leaving:
        if (Chase->GetSequencePlayer() && Chase->GetSequencePlayer()->IsPlaying() && Elapsed<8.f) break;
        if (Explorer.IsValid()) Explorer->SetActorHiddenInGame(WasHidden);
        Lock(false);
        Enter(EStep::Fighting);
        if (!StartBattle()) Finish();
        break;
    case EStep::Fighting:
        UpdateBattle();
        break;
    case EStep::Lost:
        if (Elapsed<.7f) break;
        Enter(EStep::Returning);
        Land();
        if (auto* Controller=HouseBattle::Ref(PC,TEXT("battleController")))
        {
            if (!PC->GetPawn())
                if (auto* Exit=Controller->FindFunction(TEXT("SwitchToExploreMode")))
                {
                    FStructOnScope Params(Exit);
                    Controller->ProcessEvent(Exit,Params.GetStructMemory());
                }
            UE_LOG(LogTemp,Display,TEXT("Camp story return: %s, pawn %s, original %s"),*GetNameSafe(Controller),*GetNameSafe(PC->GetPawn()),*GetNameSafe(Explorer.Get()));
        }
        break;
    case EStep::Returning:
        if (Elapsed<.6f) break;
        if (!PC->GetPawn() && Explorer.IsValid())
        {
            PC->Possess(Explorer.Get());
            if (auto* Over=PC->FindFunction(TEXT("OnBattleOver")))
            {
                FStructOnScope Params(Over);
                PC->ProcessEvent(Over,Params.GetStructMemory());
            }
        }
        Lock(true);
        // Explore mode may respawn the party leader. Hide the actual new pawn
        // for the shot, even if the camera manager restores actor visibility.
        Explorer=PC->GetPawn();
        if (Explorer.IsValid())
        {
            Explorer->SetActorLocation(Outside,false,nullptr,ETeleportType::TeleportPhysics);
            PC->HiddenActors.AddUnique(Explorer.Get());
        }
        Enter(EStep::Landing);
        PlayShot(Aftermath);
        break;
    case EStep::Landing:
        if (Elapsed<1.45f) break;
        if (auto* Shot=Aftermath->GetSequencePlayer()) Shot->Pause();
        Enter(EStep::Lines);
        if (!SayLines(Defeat,this)) Finish();
        break;
    case EStep::Lines:
        if (Elapsed>.1f && !Talking) Finish();
        break;
    default: break;
    }
}
void AReditusHouseChallenge::Finish()
{
    if (Step==EStep::Home) return;
    Land();
    UnbindBattle();
    if (IsValid(Aftermath) && Aftermath->GetSequencePlayer()) Aftermath->GetSequencePlayer()->Stop();
    if (IsValid(Chase) && Chase->GetSequencePlayer()) Chase->GetSequencePlayer()->Stop();
    if (IsValid(Cat))
    {
        Cat->SetActorHiddenInGame(false);
        if (auto* Sprite=Cat->FindComponentByClass<UPaperFlipbookComponent>())
            if (Seated) Sprite->SetFlipbook(Seated);
    }
    if (Explorer.IsValid()) Explorer->SetActorHiddenInGame(WasHidden);
    Lock(false);
    if (Player.IsValid() && Player->GetPawn())
    {
        if (Explorer.IsValid()) Player->HiddenActors.RemoveSingle(Explorer.Get());
        Player->SetViewTarget(Player->GetPawn());
        Player->SetInputMode(FInputModeGameOnly());
    }
    Conversation.Reset();
    Enter(EStep::Home);
    ResetInteraction();
}
void AReditusHouseChallenge::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Step!=EStep::Home)
    {
        if (Player.IsValid() && Explorer.IsValid()) Player->HiddenActors.RemoveSingle(Explorer.Get());
        Lock(false);
        if (IsValid(Arena)) UnbindBattle();
    }
    if (IsValid(CatInteraction))
        if (auto* Event=FindFProperty<FMulticastDelegateProperty>(CatInteraction->GetClass(),TEXT("OnInteracted")))
        {
            FScriptDelegate Handler;
            Handler.BindUFunction(this,GET_FUNCTION_NAME_CHECKED(AReditusHouseChallenge,AskCat));
            Event->RemoveDelegate(Handler,CatInteraction);
        }
    Super::EndPlay(Reason);
}
