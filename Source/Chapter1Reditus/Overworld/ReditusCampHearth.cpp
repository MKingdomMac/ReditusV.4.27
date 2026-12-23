#include "ReditusCampHearth.h"
#include "ReditusQuestCatalog.h"
#include "ReditusQuestSubsystem.h"
#include "ReditusStoryQuestLibrary.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "Components/InputComponent.h"
#include "Components/LightComponent.h"
#include "Components/SceneComponent.h"
#include "TimerManager.h"
#include "UObject/UnrealType.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"
#include "GameFramework/Pawn.h"

#include "Engine/GameInstance.h"
#include "UObject/StructOnScope.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "DialogueUserWidget.h"
#include "Blueprint/UserWidget.h"
#include "Engine/LevelScriptActor.h"
#include "Framework/Application/SlateApplication.h"

namespace
{
    UObject* CampSave(APlayerController* PC)
    {
        UGameInstance* GI=PC ? PC->GetGameInstance() : nullptr;
        auto* Ref=GI ? FindFProperty<FObjectPropertyBase>(GI->GetClass(),TEXT("jRPGSaveGame")) : nullptr;
        if (!Ref) return nullptr;
        UObject* Save=Ref->GetObjectPropertyValue_InContainer(GI);
        // Standalone map starts can bypass the title screen. Never reset an in-progress quest.
        if (!Save && Ref->PropertyClass && FindFProperty<FStructProperty>(Ref->PropertyClass,TEXT("CampProgress")))
        {
            Save=NewObject<UObject>(GI,Ref->PropertyClass);
            Ref->SetObjectPropertyValue_InContainer(GI,Save);
        }
        return Save;
    }

    FReditusCampProgress* Progress(APlayerController* PC)
    {
        auto* Save=CampSave(PC);
        auto* P=Save ? FindFProperty<FStructProperty>(Save->GetClass(),TEXT("CampProgress")) : nullptr;
        return P && P->Struct==FReditusCampProgress::StaticStruct() ? P->ContainerPtrToValuePtr<FReditusCampProgress>(Save) : nullptr;
    }

    TArray<FName>* PartyIDs(APlayerController* PC,FName Key)
    {
        auto* P=PC ? FindFProperty<FArrayProperty>(PC->GetClass(),Key) : nullptr;
        return P && CastField<FNameProperty>(P->Inner) ? P->ContainerPtrToValuePtr<TArray<FName>>(PC) : nullptr;
    }

    bool HasMember(UObject* Object,FName Field,FName ID)
    {
        auto* P=Object ? FindFProperty<FMapProperty>(Object->GetClass(),Field) : nullptr;
        if (!P || !CastField<FNameProperty>(P->KeyProp)) return false;
        FScriptMapHelper Map(P,P->ContainerPtrToValuePtr<void>(Object));
        return Map.FindMapIndexWithKey(&ID)!=INDEX_NONE;
    }

    bool PartyEvent(APlayerController* PC,FName Event,FName ID=NAME_None)
    {
        UFunction* Fn=PC->FindFunction(Event);
        if (!Fn) return false;
        FStructOnScope Params(Fn);
        if (!ID.IsNone())
        {
            auto* Key=FindFProperty<FNameProperty>(Fn,TEXT("CharacterID"));
            if (!Key) return false;
            Key->SetPropertyValue_InContainer(Params.GetStructMemory(),ID);
        }
        // Both JoinActiveParty and SetDroneGuide default to false. Restore slot order as a group.
        PC->ProcessEvent(Fn,Params.GetStructMemory());
        return true;
    }
}

bool UReditusCampStoryLibrary::BeginDeepHeremusIntro(APlayerController* Controller)
{
    auto* State=Progress(Controller);
    if (!State || State->bIntroComplete || State->bSolo || State->bReunited) return false;
    auto* Script=Controller->GetWorld()->GetLevelScriptActor();
    if (!Script || Script->Tags.Contains(TEXT("ReachTheCavePlaying"))) return false;
    // A pre-update save already on the fuel hunt has passed the opening.
    for (TActorIterator<AReditusCampHearth> It(Controller->GetWorld()); It; ++It)
    {
        if (It->SalvageID.IsNone()) continue;
        uint8 Status=0;
        UReditusStoryQuestLibrary::GetStoryQuestStatus(Controller,It->Quest,Status);
        if (Status>=2) { State->bIntroComplete=true; return false; }
        break;
    }
    Script->Tags.Add(TEXT("ReachTheCavePlaying"));
    UE_LOG(LogTemp,Display,TEXT("Deep Heremus: starting ReachTheCave"));
    return true;
}

void UReditusCampStoryLibrary::CompleteDeepHeremusIntro(APlayerController* Controller)
{
    if (auto* State=Progress(Controller))
    {
        State->bIntroComplete=true;
        // DemoDialogueWidget resumes any valid battle sequence after a line.
        // Retire this specific player so subsequent conversations cannot restart
        // the cave intro or reclaim the camera during a different encounter.
        auto* Field=FindFProperty<FObjectPropertyBase>(Controller->GetClass(),TEXT("battleController"));
        UObject* Battle=Field ? Field->GetObjectPropertyValue_InContainer(Controller) : nullptr;
        auto* Current=Battle ? FindFProperty<FObjectPropertyBase>(Battle->GetClass(),TEXT("CurrentLevelSequence")) : nullptr;
        if (Current)
        {
            auto* Played=Cast<ULevelSequencePlayer>(Current->GetObjectPropertyValue_InContainer(Battle));
            if (Played && Played->GetSequence() && Played->GetSequence()->GetFName()==TEXT("ReachTheCave"))
                Current->SetObjectPropertyValue_InContainer(Battle,nullptr);
        }
        UE_LOG(LogTemp,Display,TEXT("Deep Heremus: ReachTheCave completed"));
    }
}

bool AReditusCampHearth::SendAirloft()
{
    auto* PC=GetWorld()->GetFirstPlayerController();
    auto* State=Progress(PC);
    auto* Active=PartyIDs(PC,TEXT("ActivePartyCharacterIDs"));
    auto* All=PartyIDs(PC,TEXT("UnlockedPartyCharacterIDs"));
    const FName Drone(TEXT("Airloft"));
    if (!State || !Active || !All || State->bReunited) return false;
    if (State->bSolo) return true;
    if (!All->Contains(Drone) || !HasMember(PC,TEXT("PlayerUnitDataID"),Drone)) return false;
    if (!PC->FindFunction(TEXT("TemporarilyRemovePartyMember")) || !PC->FindFunction(TEXT("RestoreDepartedPartyMember"))) return false;
    State->Active=*Active;
    State->Unlocked=*All;
    State->StayingBehind.Reset();
    TArray<FName> Before=*All;
    for (FName ID : *Active) Before.AddUnique(ID);
    for (FName ID : Before)
    {
        if (ID!=Drone && (!HasMember(PC,TEXT("PlayerUnitDataID"),ID) || HasMember(CampSave(PC),TEXT("Departed Party Data"),ID)))
            return false;
    }
    State->bSolo=true;
    // Keep a valid leader throughout the controller's normal departure events.
    Active->Reset();
    Active->Add(Drone);
    for (FName ID : Before)
    {
        if (ID==Drone) continue;
        if (!PartyEvent(PC,TEXT("TemporarilyRemovePartyMember"),ID) || !HasMember(CampSave(PC),TEXT("Departed Party Data"),ID))
        {
            RejoinParty();
            return false;
        }
        State->StayingBehind.Add(ID);
    }
    PartyEvent(PC,TEXT("SetExploreCharacter"));
    UE_LOG(LogTemp,Display,TEXT("Shelter: Airloft deployed, %d members staying behind"),State->StayingBehind.Num());
    return true;
}

bool AReditusCampHearth::RejoinParty()
{
    auto* PC=GetWorld()->GetFirstPlayerController();
    auto* State=Progress(PC);
    if (!State) return false;
    if (!State->bSolo) return true;
    auto* Active=PartyIDs(PC,TEXT("ActivePartyCharacterIDs"));
    auto* All=PartyIDs(PC,TEXT("UnlockedPartyCharacterIDs"));
    if (!Active || !All) return false;
    for (FName ID : State->StayingBehind)
    {
        if (HasMember(CampSave(PC),TEXT("Departed Party Data"),ID))
            PartyEvent(PC,TEXT("RestoreDepartedPartyMember"),ID);
        if (!HasMember(PC,TEXT("PlayerUnitDataID"),ID)) return false;
    }
    for (FName ID : *All) State->Unlocked.AddUnique(ID);
    *Active=State->Active;
    *All=State->Unlocked;
    State->Active.Reset();
    State->Unlocked.Reset();
    State->StayingBehind.Reset();
    State->bSolo=false;
    PartyEvent(PC,TEXT("SetExploreCharacter"));
    UE_LOG(LogTemp,Display,TEXT("Shelter: reunited %d active, %d total"),Active->Num(),All->Num());
    return true;
}

namespace
{
    TMap<FName,int32>* CampInventory(APlayerController* PC)
    {
        auto* Map=PC?FindFProperty<FMapProperty>(PC->GetClass(),TEXT("KeyItems")):nullptr;
        if (!Map || !CastField<FNameProperty>(Map->KeyProp) || !CastField<FIntProperty>(Map->ValueProp)) return nullptr;
        return Map->ContainerPtrToValuePtr<TMap<FName,int32>>(PC);
    }
}

AReditusCampHearth::AReditusCampHearth()
{
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("CampAnchor"));
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    PrimaryActorTick.TickInterval=.09f;
    InputPriority=15;
}

void AReditusCampHearth::BeginPlay()
{
    Super::BeginPlay();
    Display(false);
    if (SalvageID.IsNone()) SetCampCast(false,false);
    System=UReditusQuestSubsystem::GetQuestSystem(this);
    if (!System.IsValid()) return;
    System->OnQuestChanged.AddDynamic(this,&AReditusCampHearth::QuestChanged);
    System->OnQuestStateRestored.AddDynamic(this,&AReditusCampHearth::Refresh);
    GetWorldTimerManager().SetTimer(StartTimer,this,&AReditusCampHearth::InitializeCamp,.35f,true);
}

void AReditusCampHearth::InitializeCamp()
{
    auto* PC=GetWorld()->GetFirstPlayerController();
    if (!PC || !PC->GetPawn() || !System.IsValid()) return;
    GetWorldTimerManager().ClearTimer(StartTimer);
    if (SalvageID.IsNone())
    {
        uint8 Status=0;
        UReditusStoryQuestLibrary::GetStoryQuestStatus(this,Quest,Status);
        auto* State=Progress(PC);
        if (!State) return;
        State->bIntroComplete=true;
        if (Status==1) UReditusStoryQuestLibrary::AddStoryQuest(this,Quest);
        SetCampCast(!State->bReunited,false);
        if (!State->bSolo && !State->bReunited && !HasCampFuel() && HasMember(PC,TEXT("PlayerUnitDataID"),TEXT("Airloft")))
        {
            SetStoryInput(true);
            Phase=EPhase::Instructions;
            PC->GetPawn()->SetActorHiddenInGame(true);
            SetCampCast(true,true);
            if (!OpenDialogue(Briefing)) AdvanceStory();
        }
    }
    Refresh();
}

void AReditusCampHearth::QuestChanged(FDataTableRowHandle Changed)
{
    if (Changed==Quest) Refresh();
}

void AReditusCampHearth::Display(bool Show)
{
    for (AActor* A : DisplayActors)
    {
        if (!IsValid(A)) continue;
        A->SetActorHiddenInGame(!Show);
        if (auto* Light=A->FindComponentByClass<ULightComponent>()) Light->SetVisibility(Show);
    }
}

void AReditusCampHearth::Refresh()
{
    auto* PC=GetWorld()->GetFirstPlayerController();
    const auto* Def=ReditusQuestCatalog::Definition(Quest);
    if (!Def || Def->TurnInItems.Num()!=1 || !System.IsValid() || !PC) return;
    const auto& Cost=Def->TurnInItems[0];
    Required=Cost.Amount;
    Item=Cost.ItemRow.RowName;
    uint8 Status=0;
    UReditusStoryQuestLibrary::GetStoryQuestStatus(this,Quest,Status);
    const bool Camp=SalvageID.IsNone();
    bAvailable=Status==2 || (Camp && Status==3);
    if (bAvailable && !Camp)
    {
        const auto Save=System->ExportQuestState();
        for (const auto& R : Save.Quests)
            if (R.Quest==Quest && R.SeenEventIDs.Contains(SalvageID)) bAvailable=false;
    }
    // Resume a hand-in interrupted after the transaction without consuming the fuel again.
    if (!Camp) Display(bAvailable);
    else if (Status != 4) Display(false);
    else if (const auto* State=Progress(PC))
    {
        bAvailable=!State->bReunited;
        if (State->bReunited) Display(true);
    }
    if (!bAvailable) SetPrompt(false);
    SetActorTickEnabled(bAvailable || Phase!=EPhase::Free);
}

bool AReditusCampHearth::HasCampFuel() const
{
    FReditusQuestSnapshot Snapshot;
    return SalvageID.IsNone() && System.IsValid() && System->ReadQuest(Quest, Snapshot)
        && Snapshot.State == EReditusQuestState::Completed;
}

bool AReditusCampHearth::LightCampfire()
{
    if (!HasCampFuel()) return false;
    Display(true);
    return true;
}

bool AReditusCampHearth::InReach(APlayerController* PC) const
{
    if (!bAvailable || !PC || !PC->IsLocalController() || !PC->InputEnabled() || PC->IsMoveInputIgnored()
        || !PC->GetPawn() || PC->GetPawn()->IsHidden() || PC->GetViewTarget()!=PC->GetPawn()
        || !System.IsValid() || System->HasNPCDialogueOpen() || System->HasQueuedQuestSequences()) return false;
    auto* Blocked = FindFProperty<FBoolProperty>(PC->GetClass(), TEXT("isInputBlocked"));
    if (Blocked && Blocked->GetPropertyValue_InContainer(PC)) return false;
    const FVector Gap=PC->GetPawn()->GetActorLocation()-GetActorLocation();
    return FMath::Abs(Gap.Z)<120 && Gap.SizeSquared2D()<=FMath::Square(Reach);
}

void AReditusCampHearth::PressInteract() { InteractWithCamp(); }

bool AReditusCampHearth::InteractWithCamp()
{
    auto* PC=GetWorld()->GetFirstPlayerController();
    if (Phase!=EPhase::Free || bBusy || !InReach(PC)) return false;
    TGuardValue<bool> Lock(bBusy,true);
    auto* Inventory=CampInventory(PC);
    if (!Inventory || Item.IsNone() || Required <= 0) return false;
    if (SalvageID.IsNone())
    {
        SetPrompt(false);
        Phase=EPhase::Choosing;
        bConfirmed=false;
        SetStoryInput(true);
        if (OpenDialogue(HandInDialogue)) return true;
        Phase=EPhase::Free;
        SetStoryInput(false);
        return false;
    }
    const int32 Before=Inventory->FindRef(Item);
    if (Before<0 || Before==MAX_int32) return false;
    Inventory->Add(Item,Before+1);
    // The quest save stores the event ID with the counter, including across map travel.
    const bool Added=System->ReportQuestEvent(EReditusQuestObjectiveKind::Custom,Quest.RowName,SalvageID,1);
    if (!Added)
    {
        if (Before) Inventory->Add(Item,Before); else Inventory->Remove(Item);
    }
    Refresh();
    if (Added) ShowFind();
    return Added;
}

void AReditusCampHearth::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* PC=GetWorld()->GetFirstPlayerController();
    if (Phase!=EPhase::Free) AdvanceStory();
    else SetPrompt(InReach(PC));
}

void AReditusCampHearth::SetPrompt(bool Enabled)
{
    auto* PC=GetWorld()->GetFirstPlayerController();
    auto* Viewport=GetWorld()->GetGameViewport();
    if (!Enabled || !PC || !Viewport)
    {
        if (Listening.IsValid()) DisableInput(Listening.Get());
        Listening.Reset();
        if (Prompt && Viewport) Viewport->RemoveViewportWidgetContent(Prompt.ToSharedRef());
        Prompt.Reset();
        return;
    }
    if (Prompt) return;
    {
        const bool NeedsBinding=!InputComponent;
        EnableInput(PC);
        if (InputComponent && NeedsBinding) InputComponent->BindAction(TEXT("Interact"),IE_Pressed,this,&AReditusCampHearth::PressInteract);
        Listening=PC;
    }
    FText Label = SearchLabel;
    if (SalvageID.IsNone())
        Label = NSLOCTEXT("ReditusHunterCamp","AskAugustus","Talk to Augustus");
    else if (Label.IsEmpty())
        Label = NSLOCTEXT("ReditusHunterCamp","Search","Search the wreckage");
    FString Keys;
    if (Listening.IsValid() && PC->PlayerInput)
        for (const auto& Mapping : PC->PlayerInput->GetKeysForAction(TEXT("Interact")))
        {
            if (Mapping.Key == EKeys::Gamepad_FaceButton_Bottom) Keys += TEXT("[A / Cross]  ");
            else Keys += FString::Printf(TEXT("[%s]  "), *Mapping.Key.GetDisplayName().ToString());
        }
    const FText Text = FText::Format(NSLOCTEXT("ReditusHunterCamp","InteractLabel","{0}{1}"),
        FText::FromString(Keys), Label);
    Prompt = MakeMessage(Text,64);
    Viewport->AddViewportWidgetContent(Prompt.ToSharedRef(),25);
}

namespace
{
    // BP_RandomFind uses this controller event while BP_ItemObtainDialogue owns focus.
    void BlockFindInput(APlayerController* PC, bool Block)
    {
        UFunction* Fn = PC->FindFunction(TEXT("BlockPlayerInput"));
        auto* Flag = Fn ? FindFProperty<FBoolProperty>(Fn, TEXT("isBlock")) : nullptr;
        if (!Flag) return;
        FStructOnScope Args(Fn);
        Flag->SetPropertyValue_InContainer(Args.GetStructMemory(), Block);
        PC->ProcessEvent(Fn, Args.GetStructMemory());
    }

    // KeyItems is an array of the project's Blueprint struct S_ChestLootEntry.
    // Resolve the authored fields rather than embedding their generated GUIDs.
    bool SetFoundKeyItem(UUserWidget* Widget, const FDataTableRowHandle& ItemRow)
    {
        auto* Class = Widget->GetClass();
        auto* Items = FindFProperty<FArrayProperty>(Class, TEXT("KeyItems"));
        auto* Entry = Items ? CastField<FStructProperty>(Items->Inner) : nullptr;
        auto* Title = FindFProperty<FTextProperty>(Class, TEXT("dialogueTitle"));
        auto* Body = FindFProperty<FTextProperty>(Class, TEXT("dialogueText"));
        if (!Entry || !Title || !Body) return false;

        FStructProperty* Row = nullptr;
        FIntProperty* Quantity = nullptr;
        for (TFieldIterator<FProperty> It(Entry->Struct); It; ++It)
        {
            const FString Name = It->GetName();
            if (Name.StartsWith(TEXT("ItemRow_"))) Row = CastField<FStructProperty>(*It);
            if (Name.StartsWith(TEXT("Quantity_"))) Quantity = CastField<FIntProperty>(*It);
        }
        if (!Row || Row->Struct != FDataTableRowHandle::StaticStruct() || !Quantity) return false;
        FScriptArrayHelper Values(Items, Items->ContainerPtrToValuePtr<void>(Widget));
        Values.Resize(1);
        auto* Value = Values.GetRawPtr(0);
        *Row->ContainerPtrToValuePtr<FDataTableRowHandle>(Value) = ItemRow;
        Quantity->SetPropertyValue_InContainer(Value, 1);
        Title->SetPropertyValue_InContainer(Widget, FText::GetEmpty());
        Body->SetPropertyValue_InContainer(Widget, NSLOCTEXT("ReditusHunterCamp","ObtainedItem","Obtained item!"));
        return true;
    }
}


void AReditusCampHearth::ShowFind()
{
    auto* PC = GetWorld()->GetFirstPlayerController();
    const auto* Def = ReditusQuestCatalog::Definition(Quest);
    if (!PC || !Def || Def->TurnInItems.Num() != 1) return;
    auto* Class = LoadClass<UUserWidget>(nullptr,
        TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/UI/Dialogues/BP_ItemObtainDialogue.BP_ItemObtainDialogue_C"));
    UUserWidget* Widget = Class ? CreateWidget<UUserWidget>(PC, Class) : nullptr;
    if (!Widget || !SetFoundKeyItem(Widget, Def->TurnInItems[0].ItemRow))
    {
        UE_LOG(LogTemp, Warning, TEXT("Shelter: could not display BP_ItemObtainDialogue for %s"), *Item.ToString());
        return;
    }

    Phase = EPhase::Found;
    Conversation = Widget;
    BlockFindInput(PC, true);
    Widget->AddToViewport();
    SetActorTickEnabled(true);
}

void AReditusCampHearth::CloseFind()
{
    if (Phase != EPhase::Found) return;
    Phase = EPhase::Free;
    Conversation = nullptr;
    if (auto* PC = GetWorld()->GetFirstPlayerController())
    {
        BlockFindInput(PC, false);
        PartyEvent(PC, TEXT("RefreshInteractions"));
        PC->SetInputMode(FInputModeGameOnly());
    }
    SetActorTickEnabled(bAvailable);
}

TSharedPtr<SWidget> AReditusCampHearth::MakeMessage(const FText& Text, float Bottom) const
{
    return SNew(SBorder).Visibility(EVisibility::HitTestInvisible)
        .BorderImage(FCoreStyle::Get().GetBrush("NoBorder")).HAlign(HAlign_Center).VAlign(VAlign_Bottom)
        .Padding(FMargin(0,0,0,Bottom))
        [ SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor(.013f,.019f,.038f,.93f)).Padding(FMargin(20,9))
            [ SNew(STextBlock).Text(Text)
                .Font(FCoreStyle::GetDefaultFontStyle("Bold",15)).ColorAndOpacity(FLinearColor(1.f,.80f,.42f)) ] ];
}

void AReditusCampHearth::EndPlay(const EEndPlayReason::Type Reason)
{
    GetWorldTimerManager().ClearTimer(StartTimer);
    if (Player) Player->OnFinished.RemoveAll(this);
    if (Conversation) Conversation->RemoveFromParent();
    SetStoryInput(false);
    CloseFind();
    SetPrompt(false);
    if (System.IsValid())
    {
        System->OnQuestChanged.RemoveDynamic(this,&AReditusCampHearth::QuestChanged);
        System->OnQuestStateRestored.RemoveDynamic(this,&AReditusCampHearth::Refresh);
    }
    Super::EndPlay(Reason);
}



void AReditusCampHearth::SetCampCast(bool Waiting,bool ShowAirloft)
{
    for (AActor* A : WaitingParty) if (IsValid(A)) A->SetActorHiddenInGame(!Waiting);
    if (IsValid(AirloftStandIn)) AirloftStandIn->SetActorHiddenInGame(!ShowAirloft);
}

void AReditusCampHearth::SetStoryInput(bool Locked)
{
    auto* PC=GetWorld()->GetFirstPlayerController();
    if (!PC || bLocked==Locked) return;
    bLocked=Locked;
    PC->SetIgnoreMoveInput(Locked);
    PC->SetIgnoreLookInput(Locked);
    if (Locked)
    {
        bPreviousCursor=PC->bShowMouseCursor;
        PC->StopMovement();
        if (PC->GetPawn()) PC->GetPawn()->ConsumeMovementInputVector();
    }
    else
    {
        PC->bShowMouseCursor=bPreviousCursor;
        PC->SetInputMode(FInputModeGameOnly());
    }
}

bool AReditusCampHearth::OpenDialogue(UDialogue* Dialogue)
{
    auto* PC=GetWorld()->GetFirstPlayerController();
    if (!Dialogue || !DialogueClass || !PC) return false;
    auto* Widget=Cast<UDialogueUserWidget>(CreateWidget<UUserWidget>(PC,DialogueClass));
    auto* Input=Widget ? FindFProperty<FObjectPropertyBase>(Widget->GetClass(),TEXT("InDialogue")) : nullptr;
    if (!Input || !Dialogue->IsA(Input->PropertyClass)) return false;
    Input->SetObjectPropertyValue_InContainer(Widget,Dialogue);
    Widget->NPCActor=this;
    Conversation=Widget;
    Widget->AddToViewport(40);
    return Widget->IsInViewport();
}

bool UReditusCampFuelCondition::IsConditionMet_Internal(APlayerController* ConsideringPlayer,AActor* NPCActor)
{
    const auto* Hearth=Cast<AReditusCampHearth>(NPCActor);
    return Hearth && Hearth->CanGiveFuel(ConsideringPlayer);
}

void UReditusCampFuelEvent::RecieveEventTriggered_Implementation(APlayerController* ConsideringPlayer,AActor* NPCActor)
{
    if (auto* Hearth=Cast<AReditusCampHearth>(NPCActor)) Hearth->ConfirmFuel(ConsideringPlayer);
}

bool AReditusCampHearth::CanGiveFuel(APlayerController* PC) const
{
    if (!PC || PC!=GetWorld()->GetFirstPlayerController() || !SalvageID.IsNone() || Phase!=EPhase::Choosing) return false;
    auto* Inventory=CampInventory(PC);
    return HasCampFuel() || (Inventory && Required>0 && Inventory->FindRef(Item)>=Required);
}

void AReditusCampHearth::ConfirmFuel(APlayerController* PC)
{
    if (!CanGiveFuel(PC)) return;
    bConfirmed=true;
    // Defer removal until the dialogue widget has finished processing the selected node.
    if (Conversation) Conversation->SetVisibility(ESlateVisibility::Collapsed);
}

bool AReditusCampHearth::StartCampSequence()
{
    auto* PC=GetWorld()->GetFirstPlayerController();
    auto* Inventory=CampInventory(PC);
    if (!Inventory || !PC->GetPawn() || !CampSequence || !CampConversation || !DialogueClass
        || (!HasCampFuel() && Inventory->FindRef(Item)<Required))
    {
        SetStoryInput(false);
        return false;
    }
    // Match the level Blueprint's Play Level Sequence node. Its finish delegate
    // restores the normal explore HUD after the party has been reassembled.
    auto* Play = PC->FindFunction(TEXT("PlayLevelSequence"));
    auto* SequenceActor = Play ? FindFProperty<FObjectPropertyBase>(Play, TEXT("LevelSequenceActor")) : nullptr;
    auto* Finish = Play ? FindFProperty<FDelegateProperty>(Play, TEXT("EventOnFinished")) : nullptr;
    if (!SequenceActor || !Finish || !PC->FindFunction(TEXT("SequenceFinished")))
    {
        UE_LOG(LogTemp, Error, TEXT("Shelter: expected JRPG controller level sequence events"));
        SetStoryInput(false);
        return false;
    }
    ALevelSequenceActor* Actor = nullptr;
    FMovieSceneSequencePlaybackSettings Settings;
    Settings.bRestoreState = true;
    Player = ULevelSequencePlayer::CreateLevelSequencePlayer(GetWorld(), CampSequence, Settings, Actor);
    if (!Player || !Actor || !Actor->IsA(SequenceActor->PropertyClass)
        || (!HasCampFuel() && !UReditusStoryQuestLibrary::DeliverStoryQuest(this, Quest, false)))
    {
        if (Actor) Actor->Destroy();
        Player = nullptr;
        SetStoryInput(false);
        Refresh();
        return false;
    }
    Phase = EPhase::Lighting;
    SetActorTickEnabled(true);
    SetCampCast(true, true);
    // Zero-initialized pins leave TeleportPlayer, DontPlay, AllowSkip and
    // Don't Hide Explore Widget off, as on the local story sequences.
    FStructOnScope Args(Play);
    SequenceActor->SetObjectPropertyValue_InContainer(Args.GetStructMemory(), Actor);
    Finish->ContainerPtrToValuePtr<FScriptDelegate>(Args.GetStructMemory())->BindUFunction(
        this, GET_FUNCTION_NAME_CHECKED(AReditusCampHearth, FinishScene));
    if (System.IsValid()) System->DeferQuestNoticesForSequence(Player);
    PC->ProcessEvent(Play, Args.GetStructMemory());
    return true;
}

void AReditusCampHearth::AdvanceStory()
{
    if (Phase==EPhase::Found)
    {
        // Both the widget's MenuConfirm and ConfirmButton remove it from the viewport.
        if (!Conversation || !Conversation->IsInViewport()) CloseFind();
        return;
    }
    if (Phase==EPhase::Choosing)
    {
        if (Conversation && Conversation->IsInViewport())
        {
            if (!bConfirmed) return;
            Conversation->RemoveFromParent();
        }
        Conversation=nullptr;
        const bool Accepted=bConfirmed;
        bConfirmed=false;
        Phase=EPhase::Free;
        if (Accepted) StartCampSequence();
        else SetStoryInput(false);
        return;
    }
    if (Phase==EPhase::Lighting && Player && Player->GetCurrentTime().AsSeconds()>=IgnitionTime)
    {
        LightCampfire();
        Player->Pause();
        Phase=EPhase::Talking;
        if (!OpenDialogue(CampConversation))
        {
            UE_LOG(LogTemp,Error,TEXT("Shelter: failed to open camp dialogue"));
            Phase=EPhase::Ending;
            Player->Play();
        }
    }
    else if ((Phase==EPhase::Talking || Phase==EPhase::Instructions) && (!Conversation || !Conversation->IsInViewport()))
    {
        Conversation=nullptr;
        if (Phase==EPhase::Talking)
        {
            Phase=EPhase::Ending;
            Player->Play();
        }
        else
        {
            Phase=EPhase::Free;
            SetCampCast(true,false);
            if (auto* PC=GetWorld()->GetFirstPlayerController())
                if (PC->GetPawn()) PC->GetPawn()->SetActorHiddenInGame(false);
            if (!SendAirloft()) UE_LOG(LogTemp,Warning,TEXT("Shelter: Airloft not in current roster"));
            SetStoryInput(false);
            Refresh();
        }
    }
}

void AReditusCampHearth::FinishScene()
{
    auto* PC=GetWorld()->GetFirstPlayerController();
    if (Phase == EPhase::Free) return;
    if (Player) Player->OnFinished.RemoveAll(this);
    Player=nullptr;
    if (PC && PC->GetPawn()) PC->GetPawn()->SetActorHiddenInGame(false);
    auto* State=Progress(PC);
    const bool Done=State && RejoinParty();
    if (Done) State->bReunited=true;
    if (PC && PC->GetPawn())
    {
        // Restoring the leader can replace the possessed Airloft pawn.
        PC->GetPawn()->SetActorHiddenInGame(false);
        PC->SetViewTarget(PC->GetPawn());
    }
    SetCampCast(!Done,false);
    SetStoryInput(false);
    Phase=EPhase::Free;
    Refresh();
    if (PC)
    {
        if (auto* Finished = PC->FindFunction(TEXT("SequenceFinished")))
        {
            FStructOnScope Args(Finished);
            // The controller restores input and the HUD. Only autosave a completed reunion.
            if (auto* NoSave = FindFProperty<FBoolProperty>(Finished, TEXT("NoAutosave")))
                NoSave->SetPropertyValue_InContainer(Args.GetStructMemory(), !Done);
            PC->ProcessEvent(Finished, Args.GetStructMemory());
        }
    }
}

