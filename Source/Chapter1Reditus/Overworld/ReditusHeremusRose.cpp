#include "ReditusHeremusRose.h"
#include "ReditusQuestSubsystem.h"
#include "ReditusStoryQuestLibrary.h"
#include "Engine/World.h"
#include "Engine/Level.h"
#include "Engine/GameInstance.h"
#include "Engine/DataTable.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Blueprint/UserWidget.h"
#include "DialogueUserWidget.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"
#include "UObject/UObjectIterator.h"
#include "Materials/MaterialInterface.h"
#include "PaperFlipbookComponent.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"

namespace Rose
{
    static const FName ItemID(TEXT("DesertRose"));
    UObject* Object(UObject* Owner, FName Field)
    {
        auto* P = IsValid(Owner) ? FindFProperty<FObjectPropertyBase>(Owner->GetClass(), Field) : nullptr;
        return P ? P->GetObjectPropertyValue_InContainer(Owner) : nullptr;
    }
    bool Flag(UObject* Owner, FName Field)
    {
        auto* P = IsValid(Owner) ? FindFProperty<FBoolProperty>(Owner->GetClass(), Field) : nullptr;
        return P && P->GetPropertyValue_InContainer(Owner);
    }
    bool HasRose(APlayerController* PC)
    {
        auto* Map = PC ? FindFProperty<FMapProperty>(PC->GetClass(), TEXT("KeyItems")) : nullptr;
        return Map && CastField<FNameProperty>(Map->KeyProp) && CastField<FIntProperty>(Map->ValueProp)
            && Map->ContainerPtrToValuePtr<TMap<FName,int32>>(PC)->FindRef(ItemID)>0;
    }
    bool GiveRose(APlayerController* PC)
    {
        if (HasRose(PC)) return true;
        auto* Event = PC->FindFunction(TEXT("AddKeyItem"));
        auto* Key = Event ? FindFProperty<FNameProperty>(Event, TEXT("Key Item")) : nullptr;
        auto* Amount = Event ? FindFProperty<FIntProperty>(Event, TEXT("amount")) : nullptr;
        if (!Key || !Amount) return false;
        FStructOnScope Args(Event);
        Key->SetPropertyValue_InContainer(Args.GetStructMemory(), ItemID);
        Amount->SetPropertyValue_InContainer(Args.GetStructMemory(), 1);
        PC->ProcessEvent(Event, Args.GetStructMemory());
        UReditusStoryQuestLibrary::RefreshStoryQuestInventory(PC);
        return HasRose(PC);
    }
    bool Talking(UWorld* W)
    {
        for (TObjectIterator<UDialogueUserWidget> It; It; ++It)
            if (It->GetWorld()==W && It->IsInViewport() && It->IsVisible()) return true;
        return false;
    }
    UReditusHeremusRose* Subsystem(AActor* Actor)
    {
        auto* GI=IsValid(Actor) ? Actor->GetGameInstance() : nullptr;
        return GI ? GI->GetSubsystem<UReditusHeremusRose>() : nullptr;
    }
}

void UReditusHeremusRose::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    CleanupHandle = FWorldDelegates::OnWorldCleanup.AddUObject(this,&UReditusHeremusRose::WorldCleanup);
    TickHandle = FWorldDelegates::OnWorldPostActorTick.AddUObject(this, &UReditusHeremusRose::TickRose);
}

void UReditusHeremusRose::Deinitialize()
{
    FWorldDelegates::OnWorldCleanup.Remove(CleanupHandle);
    FWorldDelegates::OnWorldPostActorTick.Remove(TickHandle);
    if (Scene) Scene->OnFinished.RemoveAll(this);
    ReleaseCostumes();
    UnbindBattle();
    Super::Deinitialize();
}

FReditusRoseProgress* UReditusHeremusRose::Progress() const
{
    auto* Save = Rose::Object(GetGameInstance(), TEXT("jRPGSaveGame"));
    auto* P = Save ? FindFProperty<FStructProperty>(Save->GetClass(), TEXT("RoseProgress")) : nullptr;
    return P && P->Struct==FReditusRoseProgress::StaticStruct() ? P->ContainerPtrToValuePtr<FReditusRoseProgress>(Save) : nullptr;
}

void UReditusHeremusRose::ApplyBoarScent(AActor* Item, UMaterialInterface* Coating)
{
    auto* Self = Rose::Subsystem(Item);
    if (Self && !Rose::Object(Self->GetGameInstance(), TEXT("jRPGSaveGame")))
    {
        auto* GI=Self->GetGameInstance();
        auto* Save=FindFProperty<FObjectPropertyBase>(GI->GetClass(),TEXT("jRPGSaveGame"));
        if (Save && Save->PropertyClass && FindFProperty<FStructProperty>(Save->PropertyClass,TEXT("RoseProgress")))
            Save->SetObjectPropertyValue_InContainer(GI,NewObject<UObject>(GI, Save->PropertyClass));
    }
    auto* Data = Self ? Self->Progress() : nullptr;
    if (!Data || !Coating)
    {
        UE_LOG(LogTemp,Error,TEXT("Heremus Rose: missing save or coating material"));
        return;
    }
    // BP_UsableItemBase.Use already removes exactly one item.
    Self->ScentMaterial = Coating;
    Data->ScentSeconds = 600.f;
    Self->UpdateCostumes(Item->GetWorld(), true);
}

void UReditusHeremusRose::ReleaseCostumes()
{
    for (const auto& Pair : Previous)
        if (IsValid(Pair.Key) && Pair.Key->GetMaterial(0)==ScentMaterial)
            Pair.Key->SetMaterial(0,Pair.Value);
    Previous.Reset();
}

void UReditusHeremusRose::UpdateCostumes(UWorld* W, bool bCovered)
{
    if (!bCovered) { ReleaseCostumes(); return; }
    if (!ScentMaterial)
        ScentMaterial = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/DeepHeremus/M_RoseScent.M_RoseScent"));
    if (!ScentMaterial) return;
    TSet<UPaperFlipbookComponent*> Targets;
    auto Coat = [&](AActor* A, FName Key)
    {
        auto* Sprite=Cast<UPaperFlipbookComponent>(Rose::Object(A, Key));
        if (!Sprite) return;
        Targets.Add(Sprite);
        if (Sprite->GetMaterial(0)!=ScentMaterial)
        {
            Previous.Add(Sprite, Sprite->OverrideMaterials.IsValidIndex(0) ? Sprite->OverrideMaterials[0] : nullptr);
            Sprite->SetMaterial(0,ScentMaterial);
        }
    };
    for (TActorIterator<APawn> It(W); It; ++It)
    {
        const auto* Field = FindFProperty<FNameProperty>(It->GetClass(), TEXT("CharacterID"));
        FName ID = Field ? Field->GetPropertyValue_InContainer(*It) : NAME_None;
        // Existing exploration pawns can leave CharacterID unset. Follow their
        // ancestry so costume variants inherit the effect without a sprite swap.
        if (ID.IsNone())
            for (auto* Type=It->GetClass(); Type; Type=Type->GetSuperClass())
            {
                if (Type->GetFName()=="BP_AugustusCharacter_C") { ID="Augustus"; break; }
                if (Type->GetFName()=="BP_CaeserCharacter_C") { ID="Caeser"; break; }
            }
        if (ID=="Augustus" || ID=="Caeser") Coat(*It,TEXT("Pixel2D"));
    }
    if (auto* Level=Oasis.Get())
        for (auto* A:Level->Actors)
            if (IsValid(A) && (A->GetClass()->GetFName()=="BP_AugustusSequenceActor_C" ||
                A->GetClass()->GetFName()=="BP_CaeserSequenceActor_C")) Coat(A,TEXT("PaperFlipbook"));
    for (auto It=Previous.CreateIterator();It;++It)
        if (!Targets.Contains(It.Key()))
        {
            if (IsValid(It.Key()) && It.Key()->GetMaterial(0)==ScentMaterial) It.Key()->SetMaterial(0,It.Value());
            It.RemoveCurrent();
        }
}

void UReditusHeremusRose::WorldCleanup(UWorld* World, bool, bool)
{
    if (World->GetGameInstance()!=GetGameInstance()) return;
    if (Scene) Scene->OnFinished.RemoveAll(this);
    Scene=nullptr;
    UnbindBattle();
    ReleaseCostumes();
    Plant.Reset();
    Oasis.Reset();
    bPicking=false;
}

void UReditusHeremusRose::RegisterNorthRose(AActor* Rose, bool AllowSkipPicking, bool AllowSkipEncounter)
{
    auto* Self=Rose::Subsystem(Rose);
    if (!Self) return;
    Self->Plant=Rose;
    Self->bAllowSkipPicking=AllowSkipPicking;
    Self->bAllowSkipEncounter=AllowSkipEncounter;
    Self->Site=Rose->GetActorLocation();
    Self->Oasis=Rose->GetLevel();
    // The three original layout guides on the bank are separate from both
    // sets of Sequencer actors. Leave them available to the level editor.
    for (const TCHAR* Name : {TEXT("AugustusDisappointedIdle_2"),TEXT("CaeserAleadyLookingDown_FB_5"),TEXT("DroneIdleMoving_FB_8")})
        if (auto* Guide=FindObject<AActor>(Rose->GetLevel(),Name)) Guide->SetActorHiddenInGame(true);
    Self->bCheckLegacy=true;
    Self->CheckDelay=0;
}

void UReditusHeremusRose::PickNorthRose(AActor* Rose)
{
    auto* Self=Rose::Subsystem(Rose);
    if (!Self || Self->Plant.Get()!=Rose || Self->Scene || Self->Battle.IsValid()) return;
    const auto* Data=Self->Progress();
    if (!Data || Data->bPicked || Rose::HasRose(Rose->GetWorld()->GetFirstPlayerController())) return;
    if (Data->ScentSeconds>0.f) Self->StartScene(true,false);
    else if (!Data->bBoarmaugDefeated) Self->StartScene(false,false);
}

void UReditusHeremusRose::TickRose(UWorld* W, ELevelTick Type, float DT)
{
    if (W!=GetWorld() || !W->IsGameWorld() || W->bIsTearingDown || W->IsPaused()
        || Type==LEVELTICK_ViewportsOnly || DT<=0) return;
    auto* Data=Progress();
    if (!Data) return;
    if (Data->ScentSeconds>0.f)
    {
        Data->ScentSeconds=FMath::Max(0.f,Data->ScentSeconds-DT);
        if (Data->ScentSeconds<=0.f && !bPicking) ReleaseCostumes();
    }
    if (Scene && Scene->IsPaused())
    {
        // Some dialogue widgets dismiss on a gamepad or mouse, without a Play key release.
        if (Rose::Talking(W)) bSawDialogue=true;
        else if (bSawDialogue) { bSawDialogue=false; Scene->Play(); }
    }
    else bSawDialogue=false;
    CheckDelay-=DT;
    if (CheckDelay>0.f) return;
    CheckDelay=.12f;
    if (Data->ScentSeconds>0 || bPicking || Previous.Num()) UpdateCostumes(W,Data->ScentSeconds>0 || bPicking);
    auto* PC=W->GetFirstPlayerController();
    if (!Oasis.IsValid() || !Plant.IsValid() || !PC || !PC->GetPawn() || Scene || Battle.IsValid()) return;
    if (bCheckLegacy)
    {
        bCheckLegacy=false;
        if (!Data->bPicked)
        {
            uint8 Status=0;
            FDataTableRowHandle Quest;
            Quest.DataTable=LoadObject<UDataTable>(nullptr,TEXT("/Game/Reditus/Story/DT_QuestCatalog.DT_QuestCatalog"));
            Quest.RowName="Story_CampSideQuests_HeremusRose";
            if (Quest.DataTable) UReditusStoryQuestLibrary::GetStoryQuestStatus(PC,Quest,Status);
            if (Rose::HasRose(PC) || Status==3 || Status==4) Data->bPicked=true;
        }
        if (Data->bPicked)
        {
            Plant->SetActorEnableCollision(false);
            Plant->SetActorHiddenInGame(true);
        }
    }
    if (!Data->bPicked || Data->bBoarmaugDefeated) return;
    const auto* State=FindFProperty<FByteProperty>(PC->GetClass(),TEXT("gameState"));
    if (!PC->InputEnabled() || (State && State->GetPropertyValue_InContainer(PC)!=0) || Rose::Flag(PC,"IsSequence")) return;
    const FVector Offset=PC->GetPawn()->GetActorLocation()-Site;
    if (Offset.Size2D()>1000) Data->bLeftBank=true;
    if (Data->bLeftBank && Offset.Size2D()<520 && FMath::Abs(Offset.Z)<260 && !Rose::Talking(W))
    {
        // Test on entry. Neither expiry nor a save/load beside the plant is a return.
        Data->bLeftBank=false;
        if (Data->ScentSeconds<=0) StartScene(false,true);
    }
}

void UReditusHeremusRose::StartScene(bool bSafe, bool bReturn)
{
    auto* PC=GetWorld()->GetFirstPlayerController();
    auto* Actor=FindObject<ALevelSequenceActor>(Oasis.Get(),bSafe ? TEXT("SmellingShitty") : TEXT("NotSmellingShitty"));
    auto* Play=PC ? PC->FindFunction(TEXT("PlayLevelSequence")) : nullptr;
    auto* Target=Play ? FindFProperty<FObjectPropertyBase>(Play,TEXT("LevelSequenceActor")) : nullptr;
    auto* Done=Play ? FindFProperty<FDelegateProperty>(Play,TEXT("EventOnFinished")) : nullptr;
    auto* AllowSkip=Play ? FindFProperty<FBoolProperty>(Play,TEXT("AllowSkip")) : nullptr;
    if (!Actor || !Actor->GetSequencePlayer() || !AllowSkip || !Target || !Done || !PC->FindFunction(TEXT("SequenceFinished")) || Rose::Flag(PC,"IsSequence"))
    {
        UE_LOG(LogTemp,Error,TEXT("Heremus Rose: missing oasis sequence or controller binding"));
        return;
    }
    Scene=Actor->GetSequencePlayer();
    bPicking=bSafe;
    bSawDialogue=false;
    UpdateCostumes(GetWorld(),bSafe);
    // On a later visit just play the charge, without the first discovery dialogue.
    if (!bSafe) Scene->SetFrameRange(bReturn ? 240 : 0,bReturn ? 76 : 316);
    Scene->SetPlaybackPosition(FMovieSceneSequencePlaybackParams(Scene->GetStartTime().Time,EUpdatePositionMethod::Jump));
    FStructOnScope Args(Play);
    AllowSkip->SetPropertyValue_InContainer(Args.GetStructMemory(),bSafe ? bAllowSkipPicking : bAllowSkipEncounter);
    Target->SetObjectPropertyValue_InContainer(Args.GetStructMemory(),Actor);
    Done->ContainerPtrToValuePtr<FScriptDelegate>(Args.GetStructMemory())->BindUFunction(this,
        GET_FUNCTION_NAME_CHECKED(UReditusHeremusRose,FinishScene));
    if (auto* System=UReditusQuestSubsystem::GetQuestSystem(PC)) System->DeferQuestNoticesForSequence(Scene);
    PC->ProcessEvent(Play,Args.GetStructMemory());
}

void UReditusHeremusRose::FinishScene()
{
    if (!Scene) return;
    Scene->OnFinished.RemoveAll(this);
    Scene=nullptr;
    bool bSafe=bPicking;
    bPicking=false;
    auto* PC=GetWorld()->GetFirstPlayerController();
    auto* Data=Progress();
    if (!PC || !Data) return;
    if (auto* Level=Oasis.Get())
        for (AActor* A:Level->Actors)
            if (IsValid(A) && A->GetClass()->GetName().EndsWith("SequenceActor_C"))
                A->SetActorHiddenInGame(true);
    if (bSafe)
    {
        if (Rose::GiveRose(PC))
        {
            Data->bPicked=true;
            Data->bLeftBank=false;
            if (Plant.IsValid())
            {
                Plant->SetActorEnableCollision(false);
                Plant->SetActorHiddenInGame(true);
            }
        }
        else UE_LOG(LogTemp,Error,TEXT("Heremus Rose: key item grant failed"));
        if (Data->ScentSeconds<=0) ReleaseCostumes();
    }
    if (auto* Done=PC->FindFunction(TEXT("SequenceFinished")))
    {
        FStructOnScope Args(Done);
        if (auto* P=FindFProperty<FBoolProperty>(Done,TEXT("NoAutosave")))
            P->SetPropertyValue_InContainer(Args.GetStructMemory(),!bSafe || !Data->bPicked);
        PC->ProcessEvent(Done,Args.GetStructMemory());
    }
    if (!bSafe && !StartBattle())
    {
        Data->bLeftBank=Data->bPicked;
        UE_LOG(LogTemp,Error,TEXT("Heremus Rose: unable to start Boarmaug at Rose Viaduct"));
    }
}

bool UReditusHeremusRose::StartBattle()
{
    auto* Arena=FindObject<AActor>(GetWorld()->PersistentLevel,TEXT("DHRoseViaductBattleScene"));
    auto* Event=Arena ? FindFProperty<FMulticastDelegateProperty>(Arena->GetClass(),TEXT("OnBattleOver")) : nullptr;
    auto* Start=Arena ? Arena->FindFunction(TEXT("StartBattle")) : nullptr;
    if (!Start && Arena) Start=Arena->FindFunction(TEXT("Start Battle"));
    auto* Spawns=Start ? FindFProperty<FArrayProperty>(Start,TEXT("TableEnemySpawns")) : nullptr;
    auto* Entry=Spawns ? CastField<FStructProperty>(Spawns->Inner) : nullptr;
    auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Enemies.DT_Enemies"));
    if (!Event || !Entry || !Table || !Table->FindRowUnchecked("Boarmaug")) return false;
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
                Handle.RowName="Boarmaug";
                bBound=true;
            }
        }
        else if (auto* Level=CastField<FIntProperty>(*It))
            if (It->GetName().StartsWith("Level")) Level->SetPropertyValue_InContainer(Slot,1);
    }
    if (!bBound) return false;
    if (auto* Flee=FindFProperty<FBoolProperty>(Start,TEXT("Can Flee From?")))
        Flee->SetPropertyValue_InContainer(Args.GetStructMemory(),false);
    Battle=Arena;
    FScriptDelegate D;
    D.BindUFunction(this,GET_FUNCTION_NAME_CHECKED(UReditusHeremusRose,BattleOver));
    Event->AddDelegate(D,Arena);
    Arena->ProcessEvent(Start,Args.GetStructMemory());
    return true;
}

void UReditusHeremusRose::UnbindBattle()
{
    auto* Arena=Battle.Get();
    if (Arena)
        if (auto* Event=FindFProperty<FMulticastDelegateProperty>(Arena->GetClass(),TEXT("OnBattleOver")))
        {
            FScriptDelegate D;
            D.BindUFunction(this,GET_FUNCTION_NAME_CHECKED(UReditusHeremusRose,BattleOver));
            Event->RemoveDelegate(D,Arena);
        }
    Battle.Reset();
}

void UReditusHeremusRose::BattleOver(uint8 Result)
{
    UnbindBattle();
    if (Result==0)
        if (auto* Data=Progress()) Data->bBoarmaugDefeated=true;
}
