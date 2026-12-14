#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ReditusRobotTutorialLibrary.generated.h"

class AActor;

UCLASS()
class UReditusRobotTutorialLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintPure, Category="Reditus|Tutorial", meta=(WorldContext="Context"))
    static bool IsCampCoreInstallPending(const UObject* Context);

    /** Reopens Items when the player returns to the robot before installing its core. */
    UFUNCTION(BlueprintCallable, Category="Reditus|Tutorial")
    static bool ResumeCampCoreInstallation(AActor* QuestNPC);

    UFUNCTION(BlueprintPure, Category="Reditus|Tutorial")
    static bool CanCloseCampCoreInventory(const UObject* Inventory);

    /** Called by the core only after its normal installation acknowledgement. */
    UFUNCTION(BlueprintCallable, Category="Reditus|Tutorial")
    static void NotifyCampCoreInstalled(AActor* Core);
};
