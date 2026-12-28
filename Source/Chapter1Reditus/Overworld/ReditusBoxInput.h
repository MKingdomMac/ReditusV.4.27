#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ReditusBoxInput.generated.h"

// Only the currently grabbed actor participates. The Blueprint still owns
// the pickup, clearance sweep, drop timeline and character movement.
UCLASS()
class UReditusBoxInput : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
private:
    TWeakObjectPtr<AActor> Carrier, Box;
    TWeakObjectPtr<UActorComponent> Push;
    FVector LastPosition = FVector::ZeroVector;
    int32 Facing = INDEX_NONE;
    void UpdateBoxes(UWorld* World, ELevelTick Type, float Delta);
};
