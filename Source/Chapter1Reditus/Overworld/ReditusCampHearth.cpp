#include "ReditusCampHearth.h"
#include "ReditusQuestCatalog.h"
#include "ReditusQuestSubsystem.h"
#include "ReditusSequenceSkip.h"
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
#include "MovieScene.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "DialogueUserWidget.h"
#include "Blueprint/UserWidget.h"
#include "Engine/LevelScriptActor.h"
#include "Camera/PlayerCameraManager.h"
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
        auto* Script=Controller->GetWorld()->GetLevelScriptActor();
        if (!Script || !Script->Tags.Contains(TEXT("ReachTheCavePlaying")) || State->bIntroComplete) return;
        // Use the same transfer as the Deep Heremus east/west door. ChangeMap saves
        // the controller and restores its roster in the new world before the briefing.
        auto* GI=Controller->GetGameInstance();
        auto* Change=GI ? GI->FindFunction(TEXT("ChangeMap")) : nullptr;
        auto* Level=Change ? FindFProperty<FNameProperty>(Change,TEXT("LevelName")) : nullptr;
        auto* Door=GI ? FindFProperty<FNameProperty>(GI->GetClass(),TEXT(" Door ID")) : nullptr;
        if (!Level || !Door)
        {
            UE_LOG(LogTemp,Error,TEXT("Shelter: missing game instance ChangeMap or door ID"));
            return;
        }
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
        Door->SetPropertyValue_InContainer(GI,TEXT("DeepHeremus"));
        FStructOnScope Args(Change);
        Level->SetPropertyValue_InContainer(Args.GetStructMemory(),TEXT("SilkHollowCamp"));
        if (auto* Camera=Controller->PlayerCameraManager)
            Camera->SetManualCameraFade(1.f,FLinearColor::Black,false);
        UE_LOG(LogTemp,Display,TEXT("Deep Heremus: ReachTheCave completed, entering SilkHollowCamp"));
        GI->ProcessEvent(Change,Args.GetStructMemory());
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
    // Editor map starts and older saves can reach the camp without the drone.
    // Remember the real roster first so this story-only loan ends at the reunion.
    const TArray<FName> OriginalRoster=*All;
    if (!PC->FindFunction(TEXT("TemporarilyRemovePartyMember")) || !PC->FindFunction(TEXT("RestoreDepartedPartyMember"))) return false;
    if (!All->Contains(Drone) || !HasMember(PC,TEXT("PlayerUnitDataID"),Drone))
    {
        if (!PartyEvent(PC,TEXT("UnlockCharacterID"),Drone) ||
            !All->Contains(Drone) || !HasMember(PC,TEXT("PlayerUnitDataID"),Drone)) return false;
    }
    State->Active=*Active;
    State->Unlocked=OriginalRoster;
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
    for (FName ID : *All)
        if (ID!=TEXT("Airloft")) State->Unlocked.AddUnique(ID);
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
        SetCampCast(!State->bReunited,false);
        if (!State->bSolo && !State->bReunited && !HasCampFuel())
        {
            if (Status==1)
            {
                SetStoryInput(true);
                if (!StartCampSequence(true))
                    UE_LOG(LogTemp,Error,TEXT("Shelter: could not start arrival sequence"));
            }
            else if (Status==2 || Status==3)
            {
                // The old version could save an active quest before deploying Airloft.
                SendAirloft();
            }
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
    FadeCampSound();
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

bool AReditusCampHearth::StartCampSequence(bool bArrival)
{
    auto* PC=GetWorld()->GetFirstPlayerController();
    auto* Inventory=CampInventory(PC);
    auto* Sequence = bArrival ? ArrivalSequence : CampSequence;
    if (!PC || !PC->GetPawn() || !Sequence || !(bArrival ? Briefing : CampConversation) || !DialogueClass
        || (!bArrival && (!Inventory || (!HasCampFuel() && Inventory->FindRef(Item)<Required))))
    {
        SetStoryInput(false);
        return false;
    }
    // Match the level Blueprint's Play Level Sequence node. Its finish delegate
    // restores the normal explore HUD after the party has been reassembled.
    auto* Play = PC->FindFunction(TEXT("PlayLevelSequence"));
    auto* SequenceActor = Play ? FindFProperty<FObjectPropertyBase>(Play, TEXT("LevelSequenceActor")) : nullptr;
    auto* Finish = Play ? FindFProperty<FDelegateProperty>(Play, TEXT("EventOnFinished")) : nullptr;
    auto* AllowSkip = Play ? FindFProperty<FBoolProperty>(Play, TEXT("AllowSkip")) : nullptr;
    if (!SequenceActor || !Finish || !AllowSkip || !PC->FindFunction(TEXT("SequenceFinished")))
    {
        UE_LOG(LogTemp, Error, TEXT("Shelter: expected JRPG controller level sequence events"));
        SetStoryInput(false);
        return false;
    }
    ALevelSequenceActor* Actor = nullptr;
    FMovieSceneSequencePlaybackSettings Settings;
    Settings.bRestoreState = true;
    Player = ULevelSequencePlayer::CreateLevelSequencePlayer(GetWorld(), Sequence, Settings, Actor);
    if (!Player || !Actor || !Actor->IsA(SequenceActor->PropertyClass)
        || (!bArrival && !HasCampFuel() && !UReditusStoryQuestLibrary::DeliverStoryQuest(this, Quest, false)))
    {
        if (Actor) Actor->Destroy();
        Player = nullptr;
        SetStoryInput(false);
        Refresh();
        return false;
    }
    bArriving=bArrival;
    Phase = EPhase::Opening;
    SetActorTickEnabled(true);
    // The same D-number markers visible to the writer in Sequencer drive
    // the reader-paced cuts. Use the sequence tick resolution in cooked builds.
    DialogueStarts.Reset();
    LastCampLine = INDEX_NONE;
    bFireLit = bInVision = false;
    const auto* Scene = Sequence->GetMovieScene();
    DialogueEnd = Player->GetEndTime().AsSeconds();
    for (const auto& Mark : Scene->GetMarkedFrames())
    {
        const float Time = Scene->GetTickResolution().AsSeconds(Mark.FrameNumber);
        if (Mark.Label == TEXT("Outro")) DialogueEnd = Time;
        else if (Mark.Label.StartsWith(TEXT("D")) && Mark.Label.Mid(1).IsNumeric())
            DialogueStarts.Add(FCString::Atoi(*Mark.Label.Mid(1)), Time);
    }
    if (DialogueStarts.Contains(1))
    {
        SetCampCast(false, false);
        PC->GetPawn()->SetActorHiddenInGame(true);
        Display(false);
        if (!bArrival && CampTheme) Score = UGameplayStatics::CreateSound2D(this, CampTheme);
        if (CampWind) Storm = UGameplayStatics::CreateSound2D(this, CampWind);
        if (Score) Score->FadeIn(2.4f, .18f);
        if (Storm) Storm->FadeIn(1.3f, .12f);
    }
    else SetCampCast(true, true);
    // Both shelter scenes use the controller's normal finish callback on skip.
    FStructOnScope Args(Play);
    AllowSkip->SetPropertyValue_InContainer(Args.GetStructMemory(), bArrival ? bAllowArrivalSkip : bAllowCampSkip);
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
    const bool Marked = DialogueStarts.Contains(1);
    if (Phase==EPhase::Opening && Player &&
        Player->GetCurrentTime().AsSeconds() >= (Marked ? DialogueStarts.FindRef(1) : IgnitionTime))
    {
        if (!Marked) { if (!bArriving) LightCampfire(); Player->Pause(); }
        Phase=EPhase::Talking;
        if (!OpenDialogue(bArriving ? Briefing : CampConversation))
        {
            UE_LOG(LogTemp,Error,TEXT("Shelter: failed to open camp dialogue"));
            if (bArriving)
            {
                // Return control without awarding a quest the player never heard about.
                Phase=EPhase::Free;
                FadeCampSound();
                if (DialogueEnd < Player->GetEndTime().AsSeconds())
                    Player->SetPlaybackPosition(FMovieSceneSequencePlaybackParams(DialogueEnd,EUpdatePositionMethod::Jump));
                Player->Play();
                return;
            }
        }
    }
    if (Phase==EPhase::Talking && Marked && Player && Conversation && Conversation->IsInViewport())
    {
        FollowCampLine();
        return;
    }
    if (Phase==EPhase::Talking && (!Conversation || !Conversation->IsInViewport()))
    {
        Conversation=nullptr;
        Phase=EPhase::Ending;
        if (Marked)
        {
            if (!bArriving && !bFireLit) LightCampfire();
            FadeCampSound();
            if (DialogueEnd < Player->GetEndTime().AsSeconds())
                Player->SetPlaybackPosition(FMovieSceneSequencePlaybackParams(DialogueEnd,EUpdatePositionMethod::Jump));
        }
        Player->Play();
    }
}

void AReditusCampHearth::FadeCampSound()
{
    if (IsValid(Score)) Score->FadeOut(2.4f, 0.f);
    if (IsValid(Storm)) Storm->FadeOut(2.f, 0.f);
    Score = Storm = nullptr;
}

void AReditusCampHearth::FollowCampLine()
{
    // DemoDialogueWidget exposes its current dialogue node in Blueprint.
    const auto* Property = FindFProperty<FStructProperty>(Conversation->GetClass(), TEXT("CurrentNode"));
    const auto* Node = Property && Property->Struct == FDialogueNode::StaticStruct()
        ? Property->ContainerPtrToValuePtr<FDialogueNode>(Conversation) : nullptr;
    const int32 Line = Node && DialogueStarts.Contains(Node->id) ? Node->id : FMath::Max(LastCampLine, 1);
    const float Start = DialogueStarts.FindRef(Line);
    float Stop = DialogueEnd;
    for (const auto& Cue : DialogueStarts)
        if (Cue.Value > Start) Stop = FMath::Min(Stop, Cue.Value);
    // A reader pausing before a cut should see the actors, never a held fade.
    if (!bArriving && (Line == 13 || Line == 20)) Stop = FMath::Max(Start + .1f, Stop - 1.5f);
    const float Now = Player->GetCurrentTime().AsSeconds();
    if (LastCampLine != Line)
    {
        // Skip only the tail of a reading hold. Keep the score playing across seeks.
        if (Now < Start || Now >= Stop)
            Player->SetPlaybackPosition(FMovieSceneSequencePlaybackParams(Start, EUpdatePositionMethod::Jump));
        if (!Player->IsPlaying()) Player->Play();
        LastCampLine = Line;
        const bool Vision = !bArriving && Line >= 14 && Line <= 20;
        if (Vision != bInVision)
        {
            bInVision = Vision;
            if (IsValid(Score)) Score->AdjustVolume(1.7f, Vision ? .44f : .13f);
            if (IsValid(Storm)) Storm->AdjustVolume(1.5f, Vision ? .015f : .15f);
        }
    }
    else if (Player->IsPlaying() && Now >= Stop - .09f)
    {
        Player->Pause();
        if (Now >= Stop) Player->SetPlaybackPosition(FMovieSceneSequencePlaybackParams(Stop - .07f, EUpdatePositionMethod::Jump));
    }
    if (!bArriving && !bFireLit && Player->GetCurrentTime().AsSeconds() >= IgnitionTime)
        bFireLit = LightCampfire();
}

void AReditusCampHearth::FinishScene()
{
    auto* PC=GetWorld()->GetFirstPlayerController();
    if (Phase == EPhase::Free) return;
    FadeCampSound();
    auto* Skip = GetGameInstance()->GetSubsystem<UReditusSequenceSkipSubsystem>();
    if (Skip && Skip->IsCompletingSkipFor(Player))
    {
        // An intentional skip can finish before the first line or while dialogue is paused.
        if (IsValid(Conversation) && Conversation->IsInViewport()) Conversation->RemoveFromParent();
        Conversation = nullptr;
        Phase = EPhase::Ending;
    }
    if (Player) Player->OnFinished.RemoveAll(this);
    Player=nullptr;
    if (PC && PC->GetPawn()) PC->GetPawn()->SetActorHiddenInGame(false);
    auto* State=Progress(PC);
    bool Done=false;
    const bool Arrival=bArriving;
    bArriving=false;
    if (Arrival)
    {
        // Do not grant Fire for the Night on map load, on the first line, or while
        // the last line is still on screen. The sequence owns its closing beat.
        if (State && Phase==EPhase::Ending && SendAirloft())
        {
            Done=UReditusStoryQuestLibrary::AddStoryQuest(this,Quest);
            if (!Done) RejoinParty();
        }
        UE_LOG(LogTemp,Display,TEXT("Shelter: arrival finished, fuel quest started=%d"),Done);
    }
    else
    {
        Done=State && RejoinParty();
        if (Done) State->bReunited=true;
    }
    if (PC && PC->GetPawn())
    {
        // Restoring the leader can replace the possessed Airloft pawn.
        PC->GetPawn()->SetActorHiddenInGame(false);
        PC->SetViewTarget(PC->GetPawn());
    }
    SetCampCast(Arrival || !Done,false);
    SetStoryInput(false);
    Phase=EPhase::Free;
    Refresh();
    if (PC)
    {
        if (auto* Finished = PC->FindFunction(TEXT("SequenceFinished")))
        {
            FStructOnScope Args(Finished);
            // The controller restores input and the HUD. Only autosave a completed transition.
            if (auto* NoSave = FindFProperty<FBoolProperty>(Finished, TEXT("NoAutosave")))
                NoSave->SetPropertyValue_InContainer(Args.GetStructMemory(), !Done);
            PC->ProcessEvent(Finished, Args.GetStructMemory());
        }
    }
}
