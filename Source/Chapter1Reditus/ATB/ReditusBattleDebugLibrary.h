#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ReditusBattleDebugLibrary.generated.h"

class AActor;

UCLASS()
class CHAPTER1REDITUS_API UReditusBattleDebugLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Reditus|Battle Debug")
    static void ApplyDebugPartyOverdrive(AActor* BattleController);
};
