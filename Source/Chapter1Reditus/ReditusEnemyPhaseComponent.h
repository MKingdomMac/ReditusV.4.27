#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/ReditusEnemyDefinition.h"
#include "ReditusEnemyPhaseComponent.generated.h"

class UParticleSystemComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FReditusEnemyPhaseChangedSignature,
	int32, NewPhaseIndex,
	FReditusEnemyPhase, NewPhase
);

UCLASS(ClassGroup=(Reditus), meta=(BlueprintSpawnableComponent))
class CHAPTER1REDITUS_API UReditusEnemyPhaseComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UReditusEnemyPhaseComponent();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* ThisTickFunction) override;
	/** Class-based enemies author the same phase entries here; table rows supply their own entries. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Reditus|Enemy Phase")
	TArray<FReditusEnemyPhase> Phases;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Reditus|Enemy Phase") bool bObserveCombat = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Reditus|Enemy Phase|Notification", meta=(ClampMin="1", ClampMax="15")) float NotificationSeconds = 4.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Reditus|Enemy Phase|Notification") bool bPlayNotificationSound = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Reditus|Enemy Phase|Notification") TSoftObjectPtr<USoundBase> DefaultNotificationSound;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Reditus|Enemy Phase|Charge") TSoftObjectPtr<UParticleSystem> DefaultChargeParticle;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Reditus|Enemy Phase|Charge") FVector ChargeParticleOffset = FVector(0.f,0.f,40.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Reditus|Enemy Phase|Charge", meta=(ClampMin="0.01")) float ChargeParticleScale = 1.f;
	UPROPERTY(BlueprintReadOnly, Transient, Category="Reditus|Enemy Phase|Notification") FText LastNotification;
	UPROPERTY(BlueprintReadOnly, Transient, Category="Reditus|Enemy Phase|Charge") int32 SpecialSkillTurnsRemaining = 0;
	UFUNCTION(BlueprintCallable, Category="Reditus|Enemy Phase") void InitializeFromOwner();
	bool HasSkillOverride() const { return bSkillOverride; }

	UPROPERTY(BlueprintAssignable, Category = "Reditus|Enemy Phase")
	FReditusEnemyPhaseChangedSignature OnPhaseChanged;

	UPROPERTY(BlueprintReadOnly, Category = "Reditus|Enemy Phase")
	int32 CurrentPhaseIndex = -1;

	UPROPERTY(BlueprintReadOnly, Category = "Reditus|Enemy Phase")
	int32 TotalStaggerCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Reditus|Enemy Phase")
	int32 CurrentTurnNumber = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Reditus|Enemy Phase")
	TMap<EReditusElementAffinity, EReditusElementResponse> CurrentElementAffinity;

	UPROPERTY(BlueprintReadOnly, Category = "Reditus|Enemy Phase")
	TArray<FReditusEnemySkillEntry> CurrentSkills;

	UPROPERTY(BlueprintReadOnly, Category = "Reditus|Enemy Phase")
	FName CurrentAIProfileID = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "Reditus|Enemy Phase")
	FSoftClassPath CurrentSpecialBehaviorClass;

	UFUNCTION(BlueprintCallable, Category = "Reditus|Enemy Phase")
	void InitializeFromEnemyDefinition(
		const FReditusEnemyDefinition& EnemyDefinition
	);

	UFUNCTION(BlueprintCallable, Category = "Reditus|Enemy Phase")
	bool NotifyEnemyStaggered();
	/** Called automatically only after BOTH the stagger flag and buff have cleared. */
	UFUNCTION(BlueprintCallable, Category="Reditus|Enemy Phase") bool NotifyStaggerRecoveryComplete();
	UFUNCTION(BlueprintPure, Category="Reditus|Enemy Phase|Charge") bool IsSpecialSkillReady() const;
	/** Selection does not consume a charge. The action dispatcher calls this once execution begins. */
	UFUNCTION(BlueprintCallable, Category="Reditus|Enemy Phase|Charge") bool NotifyActionExecuting(FName SkillID, TSubclassOf<AActor> SkillClass);
	bool GetReadySpecialSkill(FReditusEnemySkillEntry& Skill) const;
	void PrepareSpecialSkillSelection();
	UFUNCTION(BlueprintCallable, Category="Reditus|Enemy Phase|Charge") void CancelSpecialSkill();

	UFUNCTION(BlueprintCallable, Category = "Reditus|Enemy Phase")
	bool NotifyHPChanged(
		float CurrentHP,
		float MaxHP
	);

	UFUNCTION(BlueprintCallable, Category = "Reditus|Enemy Phase")
	bool NotifyTurnStarted(
		int32 TurnNumber
	);

	UFUNCTION(BlueprintCallable, Category = "Reditus|Enemy Phase")
	bool TriggerCustomPhase(
		FName PhaseID
	);

	UFUNCTION(BlueprintCallable, Category = "Reditus|Enemy Phase")
	bool ForceNextPhase();

	UFUNCTION(BlueprintPure, Category = "Reditus|Enemy Phase")
	bool HasNextPhase() const;

	UFUNCTION(BlueprintPure, Category = "Reditus|Enemy Phase")
	bool GetCurrentPhase(
		FReditusEnemyPhase& OutPhase
	) const;

private:
	bool bInitialized = false;
	bool bSkillOverride = false;
	bool bWasStaggered = false;
	bool bAwaitingStaggerRecovery = false;
	int32 SpecialSkillDueTurn = INDEX_NONE;
	UPROPERTY(Transient) FReditusEnemySkillEntry PendingSpecialSkill;
	UPROPERTY(Transient) TArray<FReditusEnemySkillEntry> LegacySkillsBeforeSpecial;
	bool bSpecialSelectionPrepared = false;
	void RestoreSpecialSkillSelection();
	UPROPERTY(Transient) UParticleSystemComponent* ChargeEffect = nullptr;
	TWeakObjectPtr<UObject> LastStaggerBuff;
	int32 LastObservedCycle = INDEX_NONE;
	void ApplyRuntimePhase(const FReditusEnemyPhase& Phase);
	bool ObserveCombatState();
	void SetPhaseAIProfile(const FDataTableRowHandle& Profile, FName ProfileID);
	bool IsOwnerStaggered() const;
	bool EvaluateTurnPhases();
	void BeginPhasePresentation(const FReditusEnemyPhase& Phase);
	void UpdateSpecialSkillCountdown();
	void Announce(FText Message, USoundBase* Sound = nullptr);
	FString EnemyDisplayName() const;

	UPROPERTY()
	TArray<FReditusEnemyPhase> PhaseDefinitions;

	bool DoesNextPhaseMatchStagger() const;
	bool DoesNextPhaseMatchHP(float CurrentHP, float MaxHP) const;
	bool DoesNextPhaseMatchTurn(int32 TurnNumber) const;
	bool EnterNextPhase();
};
