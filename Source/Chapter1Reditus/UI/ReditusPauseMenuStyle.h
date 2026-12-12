#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ReditusPauseMenuStyle.generated.h"

class UUserWidget;

UCLASS()
class CHAPTER1REDITUS_API UReditusPauseMenuStyle : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Reditus|Pause Menu")
    static void MoveInventorySelection(UUserWidget* Inventory,int32 Direction);

    UFUNCTION(BlueprintCallable, Category="Reditus|Pause Menu")
    static void StylePauseRoot(UUserWidget* View);

    UFUNCTION(BlueprintCallable, Category="Reditus|Pause Menu")
    static void StylePauseChild(UUserWidget* Scope, UUserWidget* View);

    UFUNCTION(BlueprintCallable, Category="Reditus|Pause Menu")
    static void RefreshPauseSelection(UUserWidget* View, bool bSelected);

    UFUNCTION(BlueprintCallable, Category="Reditus|Pause Menu")
    static void LayoutPauseParty(UUserWidget* View);

    UFUNCTION(BlueprintCallable, Category="Reditus|Pause Menu")
    static void OpenDestroyRobotConfirmation(UUserWidget* View);

    UFUNCTION(BlueprintPure, Category="Reditus|Pause Menu")
    static bool CanAddHighlightedReserve(UUserWidget* View);
};
