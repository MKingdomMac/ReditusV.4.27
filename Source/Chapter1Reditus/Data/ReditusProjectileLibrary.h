#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Components/ActorComponent.h"
#include "ReditusProjectileLibrary.generated.h"

class UDataTable;
class UPaperFlipbook;
class UPaperFlipbookComponent;
class UPaperZDAnimationComponent;
class UParticleSystem;
class UParticleSystemComponent;
class UPointLightComponent;
class USoundBase;

UCLASS()
class CHAPTER1REDITUS_API UReditusCatFeverAction : public UActorComponent
{
    GENERATED_BODY()
public:
    UReditusCatFeverAction();
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* ThisTickFunction) override;
    virtual void OnUnregister() override;
private:
    TArray<TWeakObjectPtr<AActor>> Targets;
    TWeakObjectPtr<UPaperFlipbookComponent> Body, Swipe;
    TArray<TWeakObjectPtr<UPaperFlipbookComponent>> Claws;
    UPROPERTY(Transient) UPaperFlipbook* Rake = nullptr;
    float Age=0.f;
    bool Hit=false;
    bool WasVisible=false;
};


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
    /** PaperZD release key. Offset is relative to the unit's battle sprite. */
    UFUNCTION(BlueprintCallable, Category="Reditus|Projectiles") static void ReleaseTableProjectile(AActor* Caster, FVector LocalOffset);
    /** The PaperZD cast key supplies the web art so it is included in the cook. */
    UFUNCTION(BlueprintCallable, Category="Reditus|Projectiles")
    static void ReleaseWebbing(AActor* Caster, UPaperFlipbook* Silk);
    /** PaperZD supplies both flipbooks on the frame the bottle leaves the hand. */
    UFUNCTION(BlueprintCallable, Category="Reditus|Projectiles")
    static void ReleasePartyFire(AActor* Caster, UPaperFlipbook* Flight, UPaperFlipbook* Burst);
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
    void HandlePartyImpact(const TArray<TWeakObjectPtr<AActor>>& Targets);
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

/** Earth Slam has no projectile. Its PaperZD landing key drives one party-wide attack. */
UCLASS()
class CHAPTER1REDITUS_API UReditusEarthSlamAction : public UActorComponent
{
    GENERATED_BODY()
public:
    UReditusEarthSlamAction();
    UFUNCTION(BlueprintPure, Category="Reditus|Battle") static bool IsEarthSlamActive(AActor* Caster);
    UFUNCTION(BlueprintCallable, Category="Reditus|Battle") static void LandEarthSlam(AActor* Caster);
    static bool WarnDefenders(AActor* Caster);
    virtual void BeginPlay() override;
    virtual void OnUnregister() override;
    virtual void TickComponent(float DeltaTime, ELevelTick Tick, FActorComponentTickFunction* Function) override;
private:
    static UReditusEarthSlamAction* Current(AActor* Caster);
    void UpdateLeap();
    void RestorePosition();
    void Impact(AActor* Caster);
    TArray<TWeakObjectPtr<AActor>> Targets;
    TWeakObjectPtr<UPaperZDAnimationComponent> Animation;
    TWeakObjectPtr<USceneComponent> Sprite;
    FVector RestPosition = FVector::ZeroVector;
    FVector Launch = FVector::ZeroVector;
    FVector Landing = FVector::ZeroVector;
    bool bMoved = false;
    bool bLanded = false;
    float Elapsed = 0.f;
};

/** The Pixel2D contact notify launches the wave. Its travel time is the guard warning. */
UCLASS()
class CHAPTER1REDITUS_API UReditusBellySlamAction : public UActorComponent
{
    GENERATED_BODY()
public:
    UReditusBellySlamAction();
    UFUNCTION(BlueprintPure, Category="Reditus|Battle") static bool IsBellySlamActive(AActor* Caster);
    UFUNCTION(BlueprintCallable, Category="Reditus|Battle") static void ReleaseBellySlam(AActor* Caster, UParticleSystem* Dust, UParticleSystem* Shockwave);
    virtual void BeginPlay() override;
    virtual void OnUnregister() override;
    virtual void TickComponent(float DeltaTime, ELevelTick Tick, FActorComponentTickFunction* Function) override;
private:
    static UReditusBellySlamAction* Current(AActor* Caster);
    void Finish(bool bAdvanceTurn);
    TWeakObjectPtr<AActor> Attacker;
    TArray<TWeakObjectPtr<AActor>> Targets;
    TArray<TWeakObjectPtr<UParticleSystemComponent>> DustPuffs;
    TArray<TWeakObjectPtr<UParticleSystemComponent>> Waves;
    FVector Origin = FVector::ZeroVector;
    float StartedAt = 0.f;
    float ReleasedAt = -1.f;
    bool bHit = false;
};

/** One action per generic skill use. The normal skill completion delegate still advances battle. */
UCLASS()
class CHAPTER1REDITUS_API UReditusTableProjectileAction : public UActorComponent
{
    GENERATED_BODY()
public:
    UReditusTableProjectileAction();
    void Start();
    void Release(AActor* Caster, FVector Offset, UPaperFlipbook* Art = nullptr, UPaperFlipbook* Burst = nullptr);
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Function) override;
    virtual void OnUnregister() override;
    UFUNCTION() void Complete();
    /** Zero derives the watchdog from distance and the row's speed. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile", meta=(ClampMin="0")) float MaximumFlightSeconds = 0.f;
private:
    void Launch(AActor* Caster, FVector Offset);
    void EndCast();
    void Finish(bool ApplySkill);
    TWeakObjectPtr<AActor> CastingUnit;
    void LaunchPartyFire(AActor* Caster, UPaperFlipbook* Flight, UPaperFlipbook* Burst);
    void AdvancePartyFire();
    bool bPartyFire = false;
    TArray<TWeakObjectPtr<AActor>> FireTargets;
    TWeakObjectPtr<AActor> FireCaster;
    FVector FireOrigin = FVector::ZeroVector;
    FVector FireLanding = FVector::ZeroVector;
    float FireDuration = 0.f;
    UPROPERTY(Transient) UPaperFlipbook* FireBurst = nullptr;
    void AdvanceWeb();
    TWeakObjectPtr<UPaperFlipbookComponent> Web;
    FVector WebOrigin = FVector::ZeroVector;
    bool bWebbing = false;
    bool bWebLanded = false;
    bool bTimedImpact = false;
    bool bWarned = false;
    bool WaitingForRelease = false;
    TWeakObjectPtr<AActor> Projectile;
    TWeakObjectPtr<AActor> Target;
    float Elapsed = 0.f;
    bool Finished = false;
};
