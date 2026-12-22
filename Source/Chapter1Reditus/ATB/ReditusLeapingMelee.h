#pragma once

#include "CoreMinimal.h"
#include "PaperZDAnimInstance.h"
#include "ReditusLeapingMelee.generated.h"

class USceneComponent;
class UPaperZDAnimSequence;

// The attack sequence drives the round trip. The existing Bite notify owns damage.
UCLASS(Abstract, Blueprintable)
class CHAPTER1REDITUS_API UReditusLeapingMelee : public UPaperZDAnimInstance
{
    GENERATED_BODY()

public:
    UPROPERTY(EditDefaultsOnly, Category="Leap")
    UPaperZDAnimSequence* LeapSequence = nullptr;

    // The sprite already contains the leg tuck, vertical lift and contact shadow.
    UFUNCTION(BlueprintCallable, Category="Battle|Movement")
    static bool UseMeleeLeap(USceneComponent* MovingMesh, FVector Destination, bool Forward);

    virtual void OnTick_Implementation(float DeltaSeconds) override;

private:
    void RestoreOrigin();

    TWeakObjectPtr<USceneComponent> Mesh;
    FVector Origin = FVector::ZeroVector;
    FVector Strike = FVector::ZeroVector;
    float Contact = 0.f;
    bool bInFlight = false;
};

