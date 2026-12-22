#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ReditusEnemyOverdriveComponent.generated.h"

class UParticleSystem;

/** Enemy-only settings. Attach to an enemy unit Blueprint and enable Can Enter Overdrive on the unit. */
UCLASS(ClassGroup=(Reditus), meta=(BlueprintSpawnableComponent,DisplayName="Enemy Overdrive"))
class CHAPTER1REDITUS_API UReditusEnemyOverdriveComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    /** Enemy skill row in DT_Skills. Use a hostile single-target skill that completes via OnSkillUsed. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Overdrive")
    FName SkillID;

    /** Wait for this many earned AMP points. Commit them only when the move starts. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Overdrive",meta=(ClampMin="0",ClampMax="3"))
    int32 AmpCost=1;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Overdrive")
    bool bUseWhenReady=true;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Charge")
    bool bChargeFromDamage=true;

    /** Percentage of maximum HP lost for one full gauge. Zero uses the existing unit scaling. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Charge",meta=(ClampMin="0",EditCondition="bChargeFromDamage"))
    float DamageToFillPercent=0.f;

    /** Burst on entering Overdrive. Leave empty to use the standard burst. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Effects")
    UParticleSystem* ReadyEffect=nullptr;

    UFUNCTION(BlueprintPure,Category="Reditus|Overdrive")
    static float ResolveOverdriveGain(AActor* Unit, int32 RequestedHP, float DefaultGain);

    UFUNCTION(BlueprintPure,Category="Reditus|Overdrive")
    static UParticleSystem* ResolveOverdriveEffect(AActor* Unit, UParticleSystem* DefaultEffect);
};

