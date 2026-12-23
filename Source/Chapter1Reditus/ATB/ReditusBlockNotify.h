#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Notifies/PaperZDAnimNotify.h"
#include "ReditusBlockNotify.generated.h"

class UParticleSystem;

/** Place on the attacking sequence 0.30 seconds before a blockable contact.
 *  For moving shots the projectile timeline owns this timing instead. */
UCLASS(meta=(DisplayName="Player Block Warning"))
class CHAPTER1REDITUS_API UReditusBlockNotify : public UPaperZDAnimNotify
{
    GENERATED_BODY()
public:
    UReditusBlockNotify(const FObjectInitializer& ObjectInitializer);
    virtual void OnReceiveNotify_Implementation(UPaperZDAnimInstance* OwningInstance) override;

    // Legacy Pixel2D attacks call the same presentation as PaperZD.
    UFUNCTION(BlueprintCallable, Category="Battle|Block")
    static void WarnPlayerTargets(AActor* Attacker);

    // Called immediately after setting MoveOverTime's rate on BP_ProjectileBase.
    UFUNCTION(BlueprintCallable, Category="Battle|Block", meta=(DefaultToSelf="Projectile"))
    static void ScheduleProjectileWarning(AActor* Projectile);

    UPROPERTY()
    UParticleSystem* ExclamationMark = nullptr;
};

/** One-shot listener owned by the projectile, on the same clock as its impact. */
UCLASS(Transient)
class UReditusProjectileBlockCue : public UActorComponent
{
    GENERATED_BODY()
public:
    TWeakObjectPtr<AActor> Controller, Source, Victim;

    UFUNCTION()
    void Fire();
};
