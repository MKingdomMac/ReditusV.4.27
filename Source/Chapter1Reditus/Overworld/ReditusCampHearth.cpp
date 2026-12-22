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
        if (Status==1) UReditusStoryQuestLibrary::AddStoryQuest(this,Quest);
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
    Count=0;
    System->GetQuestItemCount(PC,Cost.ItemRow,EReditusQuestItemKind::KeyItem,Count);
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
    // The completed quest means fuel is available. Only the dialogue cue lights the pit.
    if (!Camp) Display(bAvailable);
    else if (Status != 4) Display(false);
    if (!bAvailable) SetPrompt(false);
    SetActorTickEnabled(bAvailable);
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
    const FVector Gap=PC->GetPawn()->GetActorLocation()-GetActorLocation();
    return FMath::Abs(Gap.Z)<120 && Gap.SizeSquared2D()<=FMath::Square(Reach);
}

void AReditusCampHearth::PressInteract() { InteractWithCamp(); }

bool AReditusCampHearth::InteractWithCamp()
{
    auto* PC=GetWorld()->GetFirstPlayerController();
    if (bBusy || !InReach(PC)) return false;
    TGuardValue<bool> Lock(bBusy,true);
    auto* Inventory=CampInventory(PC);
    if (!Inventory || Item.IsNone() || Required <= 0) return false;
    if (SalvageID.IsNone())
    {
        if (Inventory->FindRef(Item)<Required) return false;
        // The quest transaction owns deduction. The conversation owns ignition.
        const bool Result=UReditusStoryQuestLibrary::DeliverStoryQuest(this,Quest,false);
        Refresh();
        return Result;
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
    if (Added) ShowFind(Before+1);
    return Added;
}

void AReditusCampHearth::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    SetPrompt(InReach(GetWorld()->GetFirstPlayerController()));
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
    const bool Ready=Count>=Required;
    if (!SalvageID.IsNone() || Ready)
    {
        const bool NeedsBinding=!InputComponent;
        EnableInput(PC);
        if (InputComponent && NeedsBinding) InputComponent->BindAction(TEXT("Interact"),IE_Pressed,this,&AReditusCampHearth::PressInteract);
        Listening=PC;
    }
    FText Label = SearchLabel;
    if (SalvageID.IsNone())
        Label = Ready ? NSLOCTEXT("ReditusHunterCamp","HandIn","Hand over the salvaged fuel")
                      : NSLOCTEXT("ReditusHunterCamp","Missing","Search the ruins for fuel");
    else if (Label.IsEmpty())
        Label = NSLOCTEXT("ReditusHunterCamp","Search","Search the wreckage");
    FString Keys;
    if (Listening.IsValid() && PC->PlayerInput)
        for (const auto& Mapping : PC->PlayerInput->GetKeysForAction(TEXT("Interact")))
        {
            if (Mapping.Key == EKeys::Gamepad_FaceButton_Bottom) Keys += TEXT("[A / Cross]  ");
            else Keys += FString::Printf(TEXT("[%s]  "), *Mapping.Key.GetDisplayName().ToString());
        }
    const FText Text = FText::Format(NSLOCTEXT("ReditusHunterCamp","Prompt","{0}{1}    {2} / {3}"),
        FText::FromString(Keys), Label, FText::AsNumber(Count), FText::AsNumber(Required));
    Prompt = MakeMessage(Text,64);
    Viewport->AddViewportWidgetContent(Prompt.ToSharedRef(),25);
}

void AReditusCampHearth::ShowFind(int32 Total)
{
    auto* Viewport = GetWorld()->GetGameViewport();
    if (!Viewport) return;
    // A fast player can search two nearby places before the first message fades.
    for (TActorIterator<AReditusCampHearth> It(GetWorld()); It; ++It)
        if (It->FindMessage) It->ClearFind();
    const FText Found = FindLabel.IsEmpty() ? NSLOCTEXT("ReditusHunterCamp","Generic","dry scraps") : FindLabel;
    const FText Text = FText::Format(NSLOCTEXT("ReditusHunterCamp","Found","Airloft found {0}    |    Fuel   {1} / {2}"),
        Found, FText::AsNumber(Total), FText::AsNumber(Required));
    FindMessage = MakeMessage(Text,116);
    Viewport->AddViewportWidgetContent(FindMessage.ToSharedRef(),25);
    GetWorldTimerManager().SetTimer(FindTimer,this,&AReditusCampHearth::ClearFind,1.7f,false);
}

void AReditusCampHearth::ClearFind()
{
    if (FindMessage)
    {
        if (auto* Viewport = GetWorld()->GetGameViewport())
            Viewport->RemoveViewportWidgetContent(FindMessage.ToSharedRef());
        FindMessage.Reset();
    }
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
    GetWorldTimerManager().ClearTimer(FindTimer);
    ClearFind();
    SetPrompt(false);
    if (System.IsValid())
    {
        System->OnQuestChanged.RemoveDynamic(this,&AReditusCampHearth::QuestChanged);
        System->OnQuestStateRestored.RemoveDynamic(this,&AReditusCampHearth::Refresh);
    }
    Super::EndPlay(Reason);
}

