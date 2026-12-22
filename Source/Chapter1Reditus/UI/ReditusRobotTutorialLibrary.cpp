#include "ReditusRobotTutorialLibrary.h"
#include "ReditusTutorialPrivate.h"

#include "ReditusQuestSubsystem.h"
#include "ReditusStoryQuestLibrary.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/UnrealType.h"

namespace
{
    const FName CampRobotQuest(TEXT("Story_BP_HackRobotQuest"));
    const FName CoreStep(TEXT("InstallCore"));
    const FName CoreReward(TEXT("GiveBucketOfBoltsCore"));
    const FName CoreItem(TEXT("BucketofBoltsCore"));
    const FName InstalledEvent(TEXT("Reditus.CampRobot.CoreInstalled"));

    FDataTableRowHandle CampRobotRow()
    {
        FDataTableRowHandle Row;
        Row.DataTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/Reditus/Story/DT_QuestCatalog.DT_QuestCatalog"));
        Row.RowName = CampRobotQuest;
        return Row;
    }
}

bool UReditusRobotTutorialLibrary::IsCampCoreInstallPending(const UObject* Context)
{
    auto* Quests = UReditusQuestSubsystem::GetQuestSystem(Context);
    FReditusQuestSnapshot Snapshot;
    return Quests && Quests->ReadQuest(CampRobotRow(), Snapshot)
        && Snapshot.State == EReditusQuestState::Active && Snapshot.StageID == CoreStep;
}

bool UReditusRobotTutorialLibrary::ResumeCampCoreInstallation(AActor* QuestNPC)
{
    if (!IsValid(QuestNPC)) return false;
    const auto* OriginalQuest = FindFProperty<FClassProperty>(QuestNPC->GetClass(), TEXT("Quest"));
    auto* QuestClass = OriginalQuest ? Cast<UClass>(OriginalQuest->GetObjectPropertyValue_InContainer(QuestNPC)) : nullptr;
    if (!QuestClass || UReditusStoryQuestLibrary::ResolveStoryQuest(QuestClass).RowName != CampRobotQuest
        || !IsCampCoreInstallPending(QuestNPC)) return false;

    auto* Quests = UReditusQuestSubsystem::GetQuestSystem(QuestNPC);
    const auto Quest = CampRobotRow();
    if (!Quests->WasQuestStepActionApplied(Quest, CoreReward))
        Quests->RequestQuestStepAction(Quest, CoreReward, UGameplayStatics::GetPlayerController(QuestNPC, 0));
    return true;
}

bool UReditusRobotTutorialLibrary::CanCloseCampCoreInventory(const UObject* Inventory)
{
    if (!IsValid(Inventory) || !IsCampCoreInstallPending(Inventory)) return true;
    APlayerController* Player = nullptr;
    auto* Lessons = ReditusMovementPrompt::FindSubsystem(Inventory, Player);
    if (Lessons && Lessons->AreTutorialsSuppressed()) return true;
    const auto* Quests = UReditusQuestSubsystem::GetQuestSystem(Inventory);
    FDataTableRowHandle Item;
    Item.DataTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_UsableItems.DT_UsableItems"));
    Item.RowName = CoreItem;
    int32 Count = 0;
    return !Quests->GetQuestItemCount(UGameplayStatics::GetPlayerController(Inventory, 0), Item,
        EReditusQuestItemKind::Usable, Count) || Count <= 0;
}

void UReditusRobotTutorialLibrary::NotifyCampCoreInstalled(AActor* Core)
{
    if (!IsValid(Core) || Core->GetClass()->GetFName() != FName(TEXT("BP_BucketofBoltsCore_C"))
        || !IsCampCoreInstallPending(Core)) return;

    auto* Quests = UReditusQuestSubsystem::GetQuestSystem(Core);
    auto* Player = UGameplayStatics::GetPlayerController(Core, 0);
    const auto Quest = CampRobotRow();
    if (!Quests->ReportQuestEvent(EReditusQuestObjectiveKind::Custom, InstalledEvent, InstalledEvent)) return;
    if (!Quests->TurnInDialogueQuest(Quest, Player)) return;

    if (auto* Game = Core->GetGameInstance())
        if (const auto* Flag = FindFProperty<FBoolProperty>(Game->GetClass(), TEXT("HackRobot")))
            Flag->SetPropertyValue_InContainer(Game, true);
}
