#include "ReditusEnemyPhaseComponent.h"
#include "Data/ReditusEnemyRows.h"

UReditusEnemyPhaseComponent::UReditusEnemyPhaseComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
	DefaultNotificationSound = FSoftObjectPath(TEXT("/Game/Sounds/JrpgBlueprintSounds/CUE_Confirm.CUE_Confirm"));
	DefaultChargeParticle = FSoftObjectPath(TEXT("/Game/Particles/GoodParticleStatus/Particles/Buff_Status/PS_GPS_Buff_Nebula1.PS_GPS_Buff_Nebula1"));
}

void UReditusEnemyPhaseComponent::InitializeFromEnemyDefinition(
	const FReditusEnemyDefinition& EnemyDefinition)
{
	CancelSpecialSkill();
	CurrentPhaseIndex = -1;
	TotalStaggerCount = 0;
	CurrentTurnNumber = 0;

	// Some imported rows contain a single empty manual placeholder. It must not
	// hide an authored class phase, while named/manual gates remain intentional.
	const bool bHasTablePhases = EnemyDefinition.Phases.ContainsByPredicate([](const FReditusEnemyPhase& Phase)
	{
		return Phase.Trigger!=EReditusEnemyPhaseTrigger::None || !Phase.PhaseID.IsNone() ||
			Phase.ElementAffinityOverride.Num()>0 || Phase.SkillMode!=EReditusEnemyPhaseSkillMode::KeepCurrent ||
			!Phase.AIProfileID.IsNone() || !Phase.AIProfile.IsNull() || !Phase.SpecialBehaviorClass.IsNull() ||
			!Phase.SpecialSkill.IsNull() ||
			!Phase.SpecialSkillClass.IsNull() || !Phase.NotificationText.IsEmpty();
	});
	PhaseDefinitions = bHasTablePhases ? EnemyDefinition.Phases : Phases;
	for (auto& Phase : PhaseDefinitions) ReditusEnemyRows::ResolvePhase(Phase);
	CurrentElementAffinity = EnemyDefinition.ElementAffinity;
	CurrentSkills = EnemyDefinition.Skills;
	ReditusEnemyRows::ValidateSkillWeights(CurrentSkills);
	CurrentAIProfileID = EnemyDefinition.AIProfileID;
	CurrentSpecialBehaviorClass = EnemyDefinition.SpecialBehaviorClass;
	bInitialized = true;
	bSkillOverride = false;
	bWasStaggered = false; LastStaggerBuff.Reset(); LastObservedCycle=INDEX_NONE;
	bAwaitingStaggerRecovery = false;
	LastNotification=FText::GetEmpty();
	SetPhaseAIProfile(FDataTableRowHandle(), NAME_None);
}

bool UReditusEnemyPhaseComponent::HasNextPhase() const
{
	return PhaseDefinitions.IsValidIndex(CurrentPhaseIndex + 1);
}

bool UReditusEnemyPhaseComponent::GetCurrentPhase(
	FReditusEnemyPhase& OutPhase) const
{
	if (!PhaseDefinitions.IsValidIndex(CurrentPhaseIndex))
	{
		OutPhase = FReditusEnemyPhase();
		return false;
	}

	OutPhase = PhaseDefinitions[CurrentPhaseIndex];
	return true;
}

bool UReditusEnemyPhaseComponent::DoesNextPhaseMatchStagger() const
{
	if (!HasNextPhase())
	{
		return false;
	}

	const FReditusEnemyPhase& NextPhase =
		PhaseDefinitions[CurrentPhaseIndex + 1];

	switch (NextPhase.Trigger)
	{
	case EReditusEnemyPhaseTrigger::AfterStagger:
		return true;

	case EReditusEnemyPhaseTrigger::StaggerCountAtLeast:
		return static_cast<float>(TotalStaggerCount) >= NextPhase.TriggerValue;

	default:
		return false;
	}
}

bool UReditusEnemyPhaseComponent::DoesNextPhaseMatchHP(
	float CurrentHP,
	float MaxHP) const
{
	if (!HasNextPhase() || MaxHP <= 0.0f)
	{
		return false;
	}

	const FReditusEnemyPhase& NextPhase =
		PhaseDefinitions[CurrentPhaseIndex + 1];

	if (NextPhase.Trigger != EReditusEnemyPhaseTrigger::HPBelowPercent)
	{
		return false;
	}

	const float HPPercent =
		FMath::Clamp((CurrentHP / MaxHP) * 100.0f, 0.0f, 100.0f);

	return HPPercent <= NextPhase.TriggerValue;
}

bool UReditusEnemyPhaseComponent::DoesNextPhaseMatchTurn(
	int32 TurnNumber) const
{
	if (!HasNextPhase())
	{
		return false;
	}

	const FReditusEnemyPhase& NextPhase =
		PhaseDefinitions[CurrentPhaseIndex + 1];

	if (NextPhase.Trigger != EReditusEnemyPhaseTrigger::TurnNumberAtLeast)
	{
		return false;
	}

	return static_cast<float>(TurnNumber) >= NextPhase.TriggerValue;
}

bool UReditusEnemyPhaseComponent::EnterNextPhase()
{
	if (!HasNextPhase() || bAwaitingStaggerRecovery || IsOwnerStaggered())
	{
		return false;
	}

	CancelSpecialSkill();
	++CurrentPhaseIndex;

	const FReditusEnemyPhase& NewPhase =
		PhaseDefinitions[CurrentPhaseIndex];

	if (NewPhase.ElementAffinityOverride.Num() > 0)
	{
		CurrentElementAffinity = NewPhase.ElementAffinityOverride;
	}

	switch (NewPhase.SkillMode)
	{
	case EReditusEnemyPhaseSkillMode::Replace:
		CurrentSkills = NewPhase.Skills;
		break;

	case EReditusEnemyPhaseSkillMode::Add:
		CurrentSkills.Append(NewPhase.Skills);
		break;

	case EReditusEnemyPhaseSkillMode::KeepCurrent:
	default:
		break;
	}
	if (NewPhase.SkillMode != EReditusEnemyPhaseSkillMode::KeepCurrent) bSkillOverride = true;

	if (!NewPhase.AIProfileID.IsNone())
	{
		CurrentAIProfileID = NewPhase.AIProfileID;
	}

	if (!NewPhase.SpecialBehaviorClass.ToString().IsEmpty())
	{
		CurrentSpecialBehaviorClass = NewPhase.SpecialBehaviorClass;
	}

	ApplyRuntimePhase(NewPhase);
	BeginPhasePresentation(NewPhase);
	OnPhaseChanged.Broadcast(CurrentPhaseIndex, NewPhase);
	return true;
}

bool UReditusEnemyPhaseComponent::NotifyEnemyStaggered()
{
	if (!bAwaitingStaggerRecovery) ++TotalStaggerCount;
	bAwaitingStaggerRecovery=true;
	return false;
}

bool UReditusEnemyPhaseComponent::NotifyStaggerRecoveryComplete()
{
	if (!bAwaitingStaggerRecovery || IsOwnerStaggered()) return false;
	bAwaitingStaggerRecovery=false;
	// Exactly one stagger-triggered phase per completed stagger, including reapplied buffs.
	return DoesNextPhaseMatchStagger() && EnterNextPhase();
}

bool UReditusEnemyPhaseComponent::NotifyHPChanged(
	float CurrentHP,
	float MaxHP)
{
	bool bChanged = false;

	while (DoesNextPhaseMatchHP(CurrentHP, MaxHP))
	{
		if (!EnterNextPhase())
		{
			break;
		}

		bChanged = true;
	}

	return bChanged;
}

bool UReditusEnemyPhaseComponent::NotifyTurnStarted(
	int32 TurnNumber)
{
	if (!bInitialized && GetOwner()) InitializeFromOwner();
	if (TurnNumber<=CurrentTurnNumber) return false;

	// Refresh damage/stagger triggers before this turn's AI chooses an action.
	bool bChanged = ObserveCombatState();
	CurrentTurnNumber = TurnNumber;
	bChanged |= EvaluateTurnPhases();
	UpdateSpecialSkillCountdown();
	return bChanged;
}

bool UReditusEnemyPhaseComponent::EvaluateTurnPhases()
{
	bool bChanged=false;
	while (CurrentTurnNumber>0 && DoesNextPhaseMatchTurn(CurrentTurnNumber))
	{
		if (!EnterNextPhase())
		{
			break;
		}

		bChanged = true;
	}

	return bChanged;
}

bool UReditusEnemyPhaseComponent::TriggerCustomPhase(
	FName PhaseID)
{
	if (!HasNextPhase())
	{
		return false;
	}

	const FReditusEnemyPhase& NextPhase =
		PhaseDefinitions[CurrentPhaseIndex + 1];

	if (NextPhase.Trigger != EReditusEnemyPhaseTrigger::Custom)
	{
		return false;
	}

	if (!PhaseID.IsNone() && NextPhase.PhaseID != PhaseID)
	{
		return false;
	}

	return EnterNextPhase();
}

bool UReditusEnemyPhaseComponent::ForceNextPhase()
{
	return EnterNextPhase();
}
