#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ReditusQuestSystemTypes.h"
#include "ReditusStoryQuestLibrary.generated.h"

class AActor;
class USaveGame;

/** Old class identities resolve to the catalog; they never own running progress. */
USTRUCT(BlueprintType)
struct REDITUSQUESTNPC_API FReditusStoryQuestMigrationRow : public FTableRowBase
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Migration") TSoftClassPtr<AActor> OriginalQuest;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Migration") FDataTableRowHandle Quest;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Migration") FName ProgressObjectiveID = TEXT("StoryProgress");
};

/** Story-script adapters for the graph/catalog quest runtime and the existing save slot. */
UCLASS()
class REDITUSQUESTNPC_API UReditusStoryQuestLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="Reditus|Story Quests", meta=(DisplayName="Open Quest NPC Dialogue"))
    static bool OpenQuestNPCDialogue(AActor* NPC);
    UFUNCTION(BlueprintPure, Category="Reditus|Story Quests|Migration")
    static FDataTableRowHandle ResolveStoryQuest(TSubclassOf<AActor> OriginalQuest);
    UFUNCTION(BlueprintCallable, Category="Reditus|Story Quests", meta=(WorldContext="WorldContextObject", DefaultToSelf="WorldContextObject"))
    static bool AddStoryQuest(UObject* WorldContextObject, FDataTableRowHandle Quest);
    UFUNCTION(BlueprintCallable, Category="Reditus|Story Quests", meta=(WorldContext="WorldContextObject", DefaultToSelf="WorldContextObject"))
    static bool UpdateStoryQuest(UObject* WorldContextObject, FDataTableRowHandle Quest, int32 stepsProgress=1,
        bool overrideProgress=false, bool ignoreNotification=false, bool IsNotDeliverable=false);
    UFUNCTION(BlueprintCallable, Category="Reditus|Story Quests", meta=(WorldContext="WorldContextObject", DefaultToSelf="WorldContextObject"))
    static bool DeliverStoryQuest(UObject* WorldContextObject, FDataTableRowHandle Quest, bool ShowQuestRewards=true);
    // Numeric status is converted to the original Blueprint enum by the installer.
    // New authoring can use the subsystem's EReditusQuestState snapshot directly.
    UFUNCTION(BlueprintCallable, Category="Reditus|Story Quests", meta=(WorldContext="WorldContextObject", DefaultToSelf="WorldContextObject"))
    static void GetStoryQuestStatus(UObject* WorldContextObject, FDataTableRowHandle Quest, uint8& questStatus);
    UFUNCTION(BlueprintCallable, Category="Reditus|Story Quests", meta=(WorldContext="WorldContextObject", DefaultToSelf="WorldContextObject"))
    static void IsStoryQuestAvailable(UObject* WorldContextObject, FDataTableRowHandle Quest, bool& isAvailable);
    UFUNCTION(BlueprintPure, Category="Reditus|Story Quests|Migration", meta=(WorldContext="WorldContextObject", DefaultToSelf="WorldContextObject"))
    static void GetStoryQuestProgress(UObject* WorldContextObject, TSubclassOf<AActor> OriginalQuest, int32& Value, bool& Found);
    UFUNCTION(BlueprintPure, Category="Reditus|Story Quests|Migration", meta=(WorldContext="WorldContextObject", DefaultToSelf="WorldContextObject"))
    static bool IsStoryQuestCompleted(UObject* WorldContextObject, TSubclassOf<AActor> OriginalQuest);
    UFUNCTION(BlueprintCallable, Category="Reditus|Story Quests", meta=(WorldContext="WorldContextObject", DefaultToSelf="WorldContextObject"))
    static void RefreshStoryQuestInventory(UObject* WorldContextObject);
    UFUNCTION(BlueprintCallable, Category="Reditus|Story Quests", meta=(WorldContext="WorldContextObject", DefaultToSelf="WorldContextObject"))
    static void ReportStoryEnemyDefeated(UObject* WorldContextObject, AActor* killedUnit);
    UFUNCTION(BlueprintCallable, Category="Reditus|Story Quests|Save", meta=(WorldContext="WorldContextObject", DefaultToSelf="WorldContextObject"))
    static bool WriteStoryQuestSave(UObject* WorldContextObject, USaveGame* SaveGameObject);
    UFUNCTION(BlueprintCallable, Category="Reditus|Story Quests|Save", meta=(WorldContext="WorldContextObject", DefaultToSelf="WorldContextObject"))
    static bool ReadStoryQuestSave(UObject* WorldContextObject, USaveGame* SaveGameObject);
    UFUNCTION(BlueprintCallable, Category="Reditus|Story Quests|Save", meta=(WorldContext="WorldContextObject", DefaultToSelf="WorldContextObject"))
    static void ResetStoryQuests(UObject* WorldContextObject);

    static UDataTable* Registry();
    static const FReditusStoryQuestMigrationRow* FindMigration(UClass* OriginalQuest);
};
