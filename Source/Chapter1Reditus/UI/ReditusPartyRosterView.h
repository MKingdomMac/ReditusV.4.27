#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ReditusPartyRosterView.generated.h"

class UUserWidget;
class AActor;

UCLASS()
class CHAPTER1REDITUS_API UReditusPartyRosterView : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintPure, Category="Reditus|Party")
    static int32 GetReserveCapacity(UObject* Controller);

    UFUNCTION(BlueprintPure, Category="Reditus|Party")
    static TArray<FName> GetReserveCharacterIDs(UObject* Controller);

    UFUNCTION(BlueprintPure, Category="Reditus|Party")
    static bool CanEnterBattleFromReserve(AActor* BattleController, FName CharacterID);

    UFUNCTION(BlueprintPure, Category="Reditus|Party")
    static bool ShouldResumeLegacyReserveTurn(AActor* BattleController);

    UFUNCTION(BlueprintCallable, Category="Reditus|Party")
    static bool FinishBattleReserveTurn(AActor* BattleController, AActor* Outgoing, AActor* Incoming);

    UFUNCTION(BlueprintPure, Category="Reditus|Party")
    static bool CanAddActiveCharacter(UObject* Controller, FName CharacterID);

    UFUNCTION(BlueprintCallable, Category="Reditus|Party")
    static void InspectPartyJoin(UObject* Controller, FName CharacterID, bool& bCanJoin, bool& bWaitForReserve,
        bool& bRobotRosterFull, bool& bUseActiveSlot, int32& ExtraCapacityRequired);

    UFUNCTION(BlueprintPure, Category="Reditus|Party")
    static FName GetStoryCharacterReadyToJoin(UObject* Controller);

    UFUNCTION(BlueprintCallable, Category="Reditus|Party")
    static void InspectRobotRemoval(UObject* Controller, FName CharacterID, bool& bCanDestroy, bool& bWasActive,
        FName& CoreItem, int32& PreviousCoreCount);

    UFUNCTION(BlueprintPure, Category="Reditus|Party")
    static bool WasCoreAdded(UObject* Controller, FName CoreItem, int32 PreviousCoreCount);

    UFUNCTION(BlueprintCallable, Category="Reditus|Party")
    static void ShowPartyJoinNotice(UObject* Controller, FName CharacterID, bool bStoryJoin);

    UFUNCTION(BlueprintCallable, Category="Reditus|Party")
    static void ShowRecoveredCore(UObject* Controller, FName CoreItem);

    UFUNCTION(BlueprintCallable, Category="Reditus|Party")
    static void AwardVictoryRobotCores(AActor* BattleController);

    static UObject* GetController(UUserWidget* Party);
    static FName GetHighlightedCharacter(UUserWidget* Party);
    static FName GetWaitingStoryCharacter(UObject* Controller);
    static bool HasRobotGivenCore(UObject* Controller, FName CharacterID);
    static bool CanRecruitRobot(UObject* Controller);
    static FName PendingRobot(UObject* Controller, TArray<FName>& Candidates);
    static bool PromoteForRobot(UObject* Controller, FName Recruit, FName Selected);
    static FText GetDisplayName(FName CharacterID);
    static FText GetCoreDisplayName(FName CoreItem);
};
