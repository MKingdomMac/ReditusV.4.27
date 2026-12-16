#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ReditusOverworldEncounterComponent.generated.h"

class AAIController;
class UAIPerceptionComponent;
class UTextRenderComponent;

/** Keeps the original EnemyNPC battle entry; only decides whether an approach is from behind. */
UCLASS(ClassGroup=(Reditus),meta=(BlueprintSpawnableComponent))
class CHAPTER1REDITUS_API UReditusOverworldEncounterComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UReditusOverworldEncounterComponent();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* Function) override;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Rear Ambush") bool Enabled=true;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Rear Ambush") bool AutoStartRearEncounter=true;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Rear Ambush",meta=(ClampMin="1")) float RearApproachRange=180.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Rear Ambush",meta=(ClampMin="1",ClampMax="89")) float RearHalfAngleDegrees=75.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Rear Ambush",meta=(ClampMin="0")) float MaximumHeightDifference=90.f;
    /** Time to finish a rear approach if an unaware patrol turns during the last few steps. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Rear Ambush",meta=(ClampMin="0",ClampMax="0.5")) float RearApproachGraceSeconds=0.30f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Rear Ambush") bool RequireClearPath=true;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Enemy Level Label") bool ShowLevelLabel=true;
    /** Zero uses the highest configured enemy spawn level in this encounter. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Enemy Level Label",meta=(ClampMin="0")) int32 LevelOverride=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Enemy Level Label",meta=(ClampMin="0")) float LevelLabelHeight=18.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Enemy Level Label",meta=(ClampMin="1")) float LevelLabelSize=16.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Enemy Level Label") FColor LevelLabelColor=FColor(220,225,230,175);
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Enemy Level Label",meta=(ClampMin="0")) float LevelLabelDistance=2500.f;
    UFUNCTION(BlueprintPure,Category="Reditus|Overworld") int32 GetEncounterLevel() const;
    UFUNCTION(BlueprintPure,Category="Reditus|Overworld") bool GetEncounterLevelRange(int32& Minimum,int32& Maximum) const;

    UFUNCTION(BlueprintPure,Category="Reditus|Overworld",meta=(AdvancedDisplay="Player")) bool IsRearAmbush(AActor* Player=nullptr) const;
    UFUNCTION(BlueprintCallable,Category="Reditus|Overworld") bool TryStartRearAmbush();
    // The field lesson owns pursuit and contact until it hands off to the normal battle.
    void GuideApproach(bool bGuided, FVector FacingDirection = FVector::ZeroVector);
    bool LostSightDuringLesson() const { return bGuidedCloakSeen; }
    static bool IsInsideRearApproach(FVector EnemyLocation,FVector Forward,FVector PlayerLocation,
        float Range,float HalfAngle,float Height);
    // Legacy EnemyNPC overrides the range to 60 cm, inside its normal battle trigger.
    float ContactRange() const { return FMath::Max(100.f,RearApproachRange); }

private:
    friend class UReditusOverworldLibrary;
    friend class FReditusOverworldEncounterTest;
    bool bGuidedCloakSeen=false;
    void UpdateLevelLabel();
    UPROPERTY(Transient) UTextRenderComponent* LevelText=nullptr;
    int32 LastDisplayedLevel=INDEX_NONE;
    bool HasClearPath(AActor* Player) const;
    void UpdateClosingRun(APawn* Player);
    void ReleaseSight();
    TWeakObjectPtr<UAIPerceptionComponent> HeldSight;
    FVector ApproachFacing=FVector::ZeroVector;
    bool CanStartEncounter(AActor* Player) const;
    FVector Facing() const;
    FVector LastMovingFacing=FVector::ZeroVector;
    TWeakObjectPtr<AActor> LastRearPlayer;
    double LastRearTime=-1.e20;
    bool EncounterRequested=false;
    bool bGuidedApproach=false;
    FVector GuidedFacing=FVector::ZeroVector;
};

UCLASS()
class CHAPTER1REDITUS_API UReditusOverworldLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    /** Called by the existing AIControllerBase Cloaked event after its Blueprint flag is set. */
    UFUNCTION(BlueprintCallable,Category="Reditus|Overworld",meta=(DefaultToSelf="Controller"))
    static void SetCloakedPlayerAwareness(AAIController* Controller,bool Cloaked);
    /** Re-evaluate at battle entry so a previous overlap cannot ambush a later frontal encounter. */
    UFUNCTION(BlueprintCallable,Category="Reditus|Overworld",meta=(DefaultToSelf="Enemy"))
    static void RefreshRearAmbush(AActor* Enemy);
};
