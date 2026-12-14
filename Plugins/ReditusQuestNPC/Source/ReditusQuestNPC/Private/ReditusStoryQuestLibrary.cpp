#include "ReditusStoryQuestLibrary.h"
#include "ReditusQuestCatalog.h"
#include "ReditusQuestNPCComponent.h"
#include "ReditusQuestSubsystem.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SaveGame.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

bool UReditusStoryQuestLibrary::OpenQuestNPCDialogue(AActor* NPC)
{
    auto* Component = IsValid(NPC) ? NPC->FindComponentByClass<UReditusQuestNPCComponent>() : nullptr;
    return Component && Component->InteractWithPlayer(UGameplayStatics::GetPlayerController(NPC, 0));
}

namespace
{
    std::string StoryID(FName Name) { return std::string(TCHAR_TO_UTF8(*Name.ToString().ToLower())); }
    std::string StoryKey(const FString& Key) { return std::string(TCHAR_TO_UTF8(*Key)); }
    bool SameQuest(FDataTableRowHandle A, FDataTableRowHandle B)
    { return ReditusQuestCatalog::Canonical(A) == ReditusQuestCatalog::Canonical(B); }

    void LegacyNotice(UObject* Context, FName EventName, FDataTableRowHandle Quest)
    {
        auto* Player = UGameplayStatics::GetPlayerController(Context, 0);
        auto* Table = UReditusStoryQuestLibrary::Registry();
        auto* Field = Player ? FindFProperty<FMulticastDelegateProperty>(Player->GetClass(), EventName) : nullptr;
        if (!Field || !Table) return;
        for (const auto& Pair : Table->GetRowMap())
        {
            const auto& Row = *reinterpret_cast<const FReditusStoryQuestMigrationRow*>(Pair.Value);
            if (!SameQuest(Row.Quest, Quest)) continue;
            UClass* Original = Row.OriginalQuest.LoadSynchronous();
            if (!Original) return;
            FStructOnScope Args(Field->SignatureFunction);
            for (TFieldIterator<FProperty> It(Field->SignatureFunction); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
                if (auto* ClassField = CastField<FClassProperty>(*It))
                    ClassField->SetObjectPropertyValue_InContainer(Args.GetStructMemory(), Original);
            Field->ContainerPtrToValuePtr<FMulticastScriptDelegate>(Player)->ProcessMulticastDelegate<UObject>(Args.GetStructMemory());
            return;
        }
    }

    const FReditusQuestTaskDefinition* StoryTask(FDataTableRowHandle Quest, FName* StageID=nullptr)
    {
        const auto* Definition = ReditusQuestCatalog::Definition(Quest);
        if (!Definition) return nullptr;
        for (const auto& Stage : Definition->Stages)
            for (const auto& Task : Stage.Objectives)
                if (Task.ObjectiveID == TEXT("StoryProgress"))
                { if (StageID) *StageID = Stage.StageID; return &Task; }
        return nullptr;
    }
}

UDataTable* UReditusStoryQuestLibrary::Registry()
{
    auto* Table = LoadObject<UDataTable>(nullptr,
        TEXT("/Game/Reditus/Story/DT_StoryQuestMigration.DT_StoryQuestMigration"), nullptr, LOAD_NoWarn | LOAD_Quiet);
    return Table && Table->GetRowStruct() == FReditusStoryQuestMigrationRow::StaticStruct() ? Table : nullptr;
}

const FReditusStoryQuestMigrationRow* UReditusStoryQuestLibrary::FindMigration(UClass* OriginalQuest)
{
    auto* Table = Registry(); if (!OriginalQuest || !Table) return nullptr;
    const FSoftObjectPath Path(OriginalQuest);
    for (const auto& Pair : Table->GetRowMap())
    {
        const auto* Row = reinterpret_cast<const FReditusStoryQuestMigrationRow*>(Pair.Value);
        if (Row->OriginalQuest.ToSoftObjectPath() == Path) return Row;
    }
    return nullptr;
}

FDataTableRowHandle UReditusStoryQuestLibrary::ResolveStoryQuest(TSubclassOf<AActor> OriginalQuest)
{
    const auto* Row = FindMigration(OriginalQuest.Get());
    return Row ? Row->Quest : FDataTableRowHandle();
}

bool UReditusStoryQuestLibrary::AddStoryQuest(UObject* Context, FDataTableRowHandle Quest)
{
    auto* System = UReditusQuestSubsystem::GetQuestSystem(Context);
    if (!System || !System->StartQuest(Quest)) return false;
    LegacyNotice(Context, TEXT("QuestAdded"), Quest);
    return true;
}

bool UReditusStoryQuestLibrary::UpdateStoryQuest(UObject* Context, FDataTableRowHandle Quest,
    int32 Progress, bool Absolute, bool IgnoreNotification, bool AutoDeliver)
{
    auto* System = UReditusQuestSubsystem::GetQuestSystem(Context);
    if (!System || System->bImporting || !System->Prepare(Quest)) return false;
    const auto* Task = StoryTask(Quest); if (!Task) return false;
    const bool Before = System->ShowQuestNotifications;
    TGuardValue<bool> Notices(System->ShowQuestNotifications, Before && !IgnoreNotification);
    bool Changed = false;
    if (Task->Kind == EReditusQuestObjectiveKind::CollectItem || Task->Kind == EReditusQuestObjectiveKind::CollectAnyRecipe)
        Changed = System->RefreshQuestInventory(UGameplayStatics::GetPlayerController(Context, 0));
    else
    {
        Changed = System->Runtime.SetStoryCounter(StoryKey(System->Key(Quest)), StoryID(Task->ObjectiveID), Progress, Absolute);
        System->FlushChanges();
    }
    if (AutoDeliver)
    {
        FReditusQuestSnapshot Snapshot;
        if (System->ReadQuest(Quest, Snapshot) && Snapshot.State == EReditusQuestState::ReadyToDeliver)
            Changed = DeliverStoryQuest(Context, Quest, false) || Changed;
    }
    return Changed;
}

bool UReditusStoryQuestLibrary::DeliverStoryQuest(UObject* Context, FDataTableRowHandle Quest, bool ShowRewards)
{
    auto* System = UReditusQuestSubsystem::GetQuestSystem(Context);
    if (!System || !System->TurnInDialogueQuest(Quest, UGameplayStatics::GetPlayerController(Context, 0))) return false;
    FReditusQuestSnapshot Snapshot;
    if (System->ReadQuest(Quest, Snapshot) && Snapshot.State == EReditusQuestState::Completed)
        LegacyNotice(Context, TEXT("QuestDelivered"), Quest);
    // The catalog HUD presents completion/reward text. No second reward transaction.
    (void)ShowRewards;
    return true;
}

void UReditusStoryQuestLibrary::GetStoryQuestStatus(UObject* Context, FDataTableRowHandle Quest, uint8& Status)
{
    Status = 0;
    if (!Quest.DataTable || Quest.RowName.IsNone()) return;
    auto* System = UReditusQuestSubsystem::GetQuestSystem(Context);
    FReditusQuestSnapshot Snapshot;
    if (!System || !System->ReadQuest(Quest, Snapshot)) return;
    switch (Snapshot.State)
    {
    case EReditusQuestState::Available: Status=1; break;
    case EReditusQuestState::Active: Status=2; break;
    case EReditusQuestState::ReadyToDeliver: Status=3; break;
    case EReditusQuestState::Completed: Status=4; break;
    default: break;
    }
}

void UReditusStoryQuestLibrary::IsStoryQuestAvailable(UObject* Context, FDataTableRowHandle Quest, bool& Available)
{ uint8 Status=0; GetStoryQuestStatus(Context, Quest, Status); Available=Status==1; }

void UReditusStoryQuestLibrary::GetStoryQuestProgress(UObject* Context, TSubclassOf<AActor> Original, int32& Value, bool& Found)
{
    Value=0; Found=false;
    auto* System = UReditusQuestSubsystem::GetQuestSystem(Context);
    const auto Quest = ResolveStoryQuest(Original);
    if (!System || !Quest.DataTable || Quest.RowName.IsNone() || !System->Prepare(Quest)) return;
    const auto* Record = System->Runtime.FindRecord(StoryKey(System->Key(Quest)));
    FName Stage;
    const auto* Task = StoryTask(Quest, &Stage);
    if (!Record || !Task) return;
    Found = Record->Status == ReditusQuestRuntime::State::Active || Record->Status == ReditusQuestRuntime::State::Ready;
    Value = Record->Status == ReditusQuestRuntime::State::Completed ? Task->RequiredCount
        : System->Runtime.GetCount(StoryKey(System->Key(Quest)), StoryID(Stage), StoryID(Task->ObjectiveID));
}

bool UReditusStoryQuestLibrary::IsStoryQuestCompleted(UObject* Context, TSubclassOf<AActor> Original)
{ uint8 Status=0; GetStoryQuestStatus(Context, ResolveStoryQuest(Original), Status); return Status==4; }

void UReditusStoryQuestLibrary::RefreshStoryQuestInventory(UObject* Context)
{
    if (auto* System = UReditusQuestSubsystem::GetQuestSystem(Context))
        System->RefreshQuestInventory(UGameplayStatics::GetPlayerController(Context, 0));
}

void UReditusStoryQuestLibrary::ReportStoryEnemyDefeated(UObject* Context, AActor* Unit)
{
    auto* System = UReditusQuestSubsystem::GetQuestSystem(Context);
    if (!System || !IsValid(Unit)) return;
    const TWeakObjectPtr<AActor> ActorKey(Unit);
    FName* Existing = System->DefeatEventIDs.Find(ActorKey);
    const FName Event = Existing ? *Existing : FName(*FGuid::NewGuid().ToString());
    if (!Existing) System->DefeatEventIDs.Add(ActorKey, Event);
    System->ReportQuestEvent(EReditusQuestObjectiveKind::DefeatEnemy, FName(*Unit->GetClass()->GetPathName()), Event, 1);
}

bool UReditusStoryQuestLibrary::WriteStoryQuestSave(UObject* Context, USaveGame* Save)
{
    auto* System = UReditusQuestSubsystem::GetQuestSystem(Context);
    return System && IsValid(Save) && System->WriteQuestStateToSave(Save);
}

bool UReditusStoryQuestLibrary::ReadStoryQuestSave(UObject* Context, USaveGame* Save)
{
    auto* System = UReditusQuestSubsystem::GetQuestSystem(Context);
    auto* StateField = IsValid(Save) ? FindFProperty<FStructProperty>(Save->GetClass(), TEXT("QuestState")) : nullptr;
    if (!System || !StateField || StateField->Struct != FReditusQuestSaveData::StaticStruct()) return false;
    FReditusQuestSaveData Data = *StateField->ContainerPtrToValuePtr<FReditusQuestSaveData>(Save);
    auto AddLegacy = [&](UClass* Original, int32 Count, bool Completed)
    {
        auto Quest = ResolveStoryQuest(Original);
        if (!Quest.DataTable || Data.Quests.ContainsByPredicate([&](const FReditusQuestSavedRecord& R) { return SameQuest(R.Quest, Quest); })) return;
        FName StageID;
        const auto* Task = StoryTask(Quest, &StageID);
        const auto* Definition = ReditusQuestCatalog::Definition(Quest);
        if (!Task || !Definition) return;
        FReditusQuestSavedRecord Record;
        Record.Quest=Quest; Record.DefinitionVersion=Definition->DefinitionVersion; Record.StageID=StageID;
        Count=FMath::Clamp(Count,0,Task->RequiredCount);
        Record.State=Completed ? EReditusQuestState::Completed : Count>=Task->RequiredCount ? EReditusQuestState::ReadyToDeliver : EReditusQuestState::Active;
        Record.VisitedStages.Add(StageID);
        FReditusQuestSavedCounter Counter;
        Counter.StageID=StageID; Counter.ObjectiveID=Task->ObjectiveID; Counter.Count=Completed ? Task->RequiredCount : Count;
        Record.Counters.Add(Counter);
        if (Completed || Count>=Task->RequiredCount)
        { Record.ReachedStages.Add(StageID); Record.ReachedObjectives.Add(FName(*(StageID.ToString()+TEXT("/")+Task->ObjectiveID.ToString()))); }
        Data.Quests.Add(Record);
    };
    auto* Completed = FindFProperty<FArrayProperty>(Save->GetClass(), TEXT("completedQuests"));
    auto* CompletedClass = Completed ? CastField<FClassProperty>(Completed->Inner) : nullptr;
    if (CompletedClass)
    {
        FScriptArrayHelper Values(Completed, Completed->ContainerPtrToValuePtr<void>(Save));
        for (int32 I=0; I<Values.Num(); ++I) AddLegacy(Cast<UClass>(CompletedClass->GetObjectPropertyValue(Values.GetRawPtr(I))), 0, true);
    }
    auto* Active = FindFProperty<FMapProperty>(Save->GetClass(), TEXT("activeQuests"));
    auto* ActiveClass = Active ? CastField<FClassProperty>(Active->KeyProp) : nullptr;
    auto* ActiveCount = Active ? CastField<FIntProperty>(Active->ValueProp) : nullptr;
    if (ActiveClass && ActiveCount)
    {
        FScriptMapHelper Values(Active, Active->ContainerPtrToValuePtr<void>(Save));
        for (int32 I=0; I<Values.GetMaxIndex(); ++I) if (Values.IsValidIndex(I))
            AddLegacy(Cast<UClass>(ActiveClass->GetObjectPropertyValue(Values.GetKeyPtr(I))), ActiveCount->GetPropertyValue(Values.GetValuePtr(I)), false);
    }
    FText Error;
    if (!System->ImportQuestState(Data, Error))
    { UE_LOG(LogTemp, Error, TEXT("Story quest save could not be loaded: %s"), *Error.ToString()); return false; }
    return true;
}

void UReditusStoryQuestLibrary::ResetStoryQuests(UObject* Context)
{ if (auto* System = UReditusQuestSubsystem::GetQuestSystem(Context)) System->ResetQuestStateForNewGame(); }
