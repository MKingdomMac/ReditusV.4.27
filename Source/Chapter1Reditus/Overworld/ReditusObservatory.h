#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ReditusObservatory.generated.h"

class ATriggerVolume;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UPostProcessComponent;
class UStaticMeshComponent;

/** The entrance volume and original exterior remain in the DeepHeremus level. */
UCLASS()
class CHAPTER1REDITUS_API AReditusObservatory : public AActor
{
    GENERATED_BODY()
public:
    AReditusObservatory();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    UPROPERTY(EditInstanceOnly, Category="Observatory") AActor* Exterior = nullptr;
    UPROPERTY(EditInstanceOnly, Category="Observatory") ATriggerVolume* Threshold = nullptr;
    UPROPERTY(EditInstanceOnly, Category="Observatory") AActor* SearchGlint = nullptr;
    UPROPERTY(EditInstanceOnly, Category="Observatory") UMaterialInterface* TownShade = nullptr;

    UPROPERTY(VisibleAnywhere, Category="Observatory") UStaticMeshComponent* Foundation;
    UPROPERTY(VisibleAnywhere, Category="Observatory") UStaticMeshComponent* Chamber;
    UPROPERTY(VisibleAnywhere, Category="Observatory") UStaticMeshComponent* Furnishings;
    UPROPERTY(VisibleAnywhere, Category="Observatory") UStaticMeshComponent* Details;

private:
    UPROPERTY() UPostProcessComponent* Surround;
    UPROPERTY(Transient) UMaterialInstanceDynamic* Shade;
    TWeakObjectPtr<APlayerController> MaskOwner;
    float Fade = 0.f;
    bool bOpen = false;
    void Reveal(bool Inside);
    void MaskGlint(APlayerController* Controller);
};
