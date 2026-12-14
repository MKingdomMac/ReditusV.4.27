#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ReditusFoliageReactionSubsystem.generated.h"

class UMaterialParameterCollection;

/** Publishes one position per world for the pixel foliage materials. */
UCLASS()
class UReditusFoliageReactionSubsystem : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    void Initialize(FSubsystemCollectionBase& Collection) override;
    void Tick(float DeltaTime) override;
    TStatId GetStatId() const override;

private:
    UPROPERTY(Transient)
    UMaterialParameterCollection* FoliageParameters = nullptr;

    FLinearColor LastContact = FLinearColor::Transparent;
};
