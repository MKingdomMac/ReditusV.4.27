#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ReditusQuicksandLibrary.generated.h"

class ACharacter;

/** Focused helpers for the existing QuickSand level Blueprint; inventory and defeat flow stay authoritative. */
UCLASS()
class CHAPTER1REDITUS_API UReditusQuicksandLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    /** Actual inventory count, never the path-item button's cached amount. */
    UFUNCTION(BlueprintPure, Category="Reditus|Quicksand") static int32 GetWaypointCount(AActor* Controller);
    /** Restores saved markers without spawning a second device at an existing marker position. */
    UFUNCTION(BlueprintCallable, Category="Reditus|Quicksand") static int32 SpawnMissingWaypointDevices(AActor* Controller);
    /** Uses the feet's first blocking surface, so safe walkways take precedence over landscape overlaps. */
    UFUNCTION(BlueprintPure, Category="Reditus|Quicksand", meta=(AdvancedDisplay="ContactDistance"))
    static bool IsPlayerTouchingQuicksand(AActor* HazardSurface, ACharacter* Player = nullptr, float ContactDistance = 12.f);
};
