#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ReditusPartyFire.generated.h"

class UParticleSystem;

/** Presentation only. The skill resolves its one area hit before the turn advances. */
UCLASS(Transient, NotBlueprintable, NotPlaceable)
class AReditusPartyFire final : public AActor
{
    GENERATED_BODY()

public:
    AReditusPartyFire();
    void Spread(const TArray<TWeakObjectPtr<AActor>>& Formation);
    virtual void Tick(float DeltaSeconds) override;

private:
    UPROPERTY() UParticleSystem* Flame = nullptr;
    TArray<TWeakObjectPtr<AActor>> Units;
    TArray<FVector> Spots;
    float Radius = 0.f;
    float Age = 0.f;
    bool bCooling = false;
};

