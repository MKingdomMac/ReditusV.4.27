#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Components/ActorComponent.h"
#include "ReditusProjectileLibrary.generated.h"

class UDataTable;
class UParticleSystem;
class UParticleSystemComponent;
class UPointLightComponent;
class USoundBase;

/** Reads the existing Blueprint row struct without converting or replacing it. */
struct CHAPTER1REDITUS_API FReditusProjectileSettings
{
    UClass* Class = nullptr;
    UParticleSystem* Flight = nullptr;
    UParticleSystem* Impact = nullptr;
    USoundBase* Sound = nullptr;
    float Speed = 600.f;
    FVector Scale = FVector::OneVector;
    FRotator Rotation = FRotator::ZeroRotator;
    FVector ImpactScale = FVector::OneVector;
    float DestroyDelay = .1f;
    bool FaceTarget = true;
    bool UseLight = false;
    FLinearColor LightColor = FLinearColor::Red;
    float LightIntensity = 1000.f;
    float LightRadius = 200.f;
};

UCLASS()
class CHAPTER1REDITUS_API UReditusProjectileLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    static bool ReadDefinition(const UDataTable* Table, FName ID, FReditusProjectileSettings& Out);
    UFUNCTION(BlueprintPure, Category="Reditus|Projectiles") static FName GetSkillProjectileID(AActor* Skill);
    /** Optional table path for custom skills. Existing class-based spawns can continue unchanged. */
    UFUNCTION(BlueprintCallable, Category="Reditus|Projectiles", meta=(WorldContext="WorldContextObject", AdvancedDisplay="ProjectileTable"))
    static AActor* SpawnTableProjectile(UObject* WorldContextObject, FName ProjectileID, FTransform Transform,
        AActor* Target, UDataTable* ProjectileTable = nullptr);
    /** Fills the previously empty generic skill UseSkill event; derived legacy skills keep their overrides. */
    UFUNCTION(BlueprintCallable, Category="Reditus|Projectiles") static void ExecuteGenericTableSkill(AActor* Skill);
    /** Preserves the Blueprint cleanup path, allowing configured flight visuals to finish after impact. */
    UFUNCTION(BlueprintCallable, Category="Reditus|Projectiles") static void DestroyProjectileWhenReady(AActor* Projectile);
};

UCLASS(ClassGroup=(Reditus), meta=(BlueprintSpawnableComponent))
class CHAPTER1REDITUS_API UReditusProjectilePresentationComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UReditusProjectilePresentationComponent();
    void Configure(const FReditusProjectileSettings& Settings, AActor* InTarget);
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Function) override;
    UFUNCTION() void HandleImpact();
    bool HasImpacted() const { return Impacted; }
    float GetDestroyDelay() const { return DestroyDelay; }
private:
    UPROPERTY(Transient) UParticleSystemComponent* Flight = nullptr;
    UPROPERTY(Transient) UPointLightComponent* Light = nullptr;
    UPROPERTY(Transient) UParticleSystem* Impact = nullptr;
    TWeakObjectPtr<AActor> Target;
    FVector ImpactScale = FVector::OneVector;
    FRotator RotationOffset = FRotator::ZeroRotator;
    float DestroyDelay = .1f;
    bool FaceTarget = false;
    bool Impacted = false;
};

/** One action per generic skill use. The normal skill completion delegate still advances battle. */
UCLASS()
class CHAPTER1REDITUS_API UReditusTableProjectileAction : public UActorComponent
{
    GENERATED_BODY()
public:
    UReditusTableProjectileAction();
    void Start();
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Function) override;
    virtual void OnUnregister() override;
    UFUNCTION() void Complete();
    /** Zero derives the watchdog from distance and the row's speed. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile", meta=(ClampMin="0")) float MaximumFlightSeconds = 0.f;
private:
    void Finish(bool ApplySkill);
    TWeakObjectPtr<AActor> Projectile;
    TWeakObjectPtr<AActor> Target;
    float Elapsed = 0.f;
    bool Finished = false;
};
