#include "ReditusEnemyPhaseComponent.h"
#include "Data/ReditusEnemyRows.h"
#include "ReditusEnemyCombatAIComponent.h"
#include "ATB/ReditusATBComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/UnrealType.h"

namespace ReditusEnemyPhaseRuntimePrivate
{
    double Number(const UObject* Object,FName Name)
    {
        const auto* Field=IsValid(Object) ? FindFProperty<FNumericProperty>(Object->GetClass(),Name) : nullptr;
        return Field ? Field->IsInteger() ? double(Field->GetSignedIntPropertyValue(Field->ContainerPtrToValuePtr<void>(Object))) :
            Field->GetFloatingPointPropertyValue(Field->ContainerPtrToValuePtr<void>(Object)) : 0.0;
    }
    UObject* ObjectValue(UObject* Object,FName Name)
    {
        const auto* Field=IsValid(Object) ? FindFProperty<FObjectPropertyBase>(Object->GetClass(),Name) : nullptr;
        return Field ? Field->GetObjectPropertyValue_InContainer(Object) : nullptr;
    }
    bool Flag(UObject* Object,FName Name)
    {
        const auto* Field=IsValid(Object) ? FindFProperty<FBoolProperty>(Object->GetClass(),Name) : nullptr;
        return Field && Field->GetPropertyValue_InContainer(Object);
    }
    UObject* StaggerBuff(AActor* Actor)
    {
        const auto* Field=FindFProperty<FMapProperty>(Actor->GetClass(),TEXT("activeBuffs"));
        const auto* Value=Field ? CastField<FObjectPropertyBase>(Field->ValueProp) : nullptr;
        if (!Value) return nullptr;
        FScriptMapHelper Entries(Field,Field->ContainerPtrToValuePtr<void>(Actor));
        for (int32 I=0;I<Entries.GetMaxIndex();++I) if (Entries.IsValidIndex(I))
        {
            UObject* Buff=Value->GetObjectPropertyValue(Entries.GetValuePtr(I));
            for (UClass* Type=IsValid(Buff) ? Buff->GetClass() : nullptr;Type;Type=Type->GetSuperClass())
                if (Type->GetPathName()==TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Skills/Buffs/BP_Staggered.BP_Staggered_C")) return Buff;
        }
        return nullptr;
    }
    void ReadSkillMap(AActor* Owner,FName Name,bool bIDs,TArray<FReditusEnemySkillEntry>& Out)
    {
        const auto* Field=FindFProperty<FMapProperty>(Owner->GetClass(),Name);
        const auto* Weight=Field ? CastField<FFloatProperty>(Field->ValueProp) : nullptr;
        if (!Weight) return;
        FScriptMapHelper Values(Field,Field->ContainerPtrToValuePtr<void>(Owner));
        for (int32 I=0;I<Values.GetMaxIndex();++I) if (Values.IsValidIndex(I))
        {
            FReditusEnemySkillEntry Entry; Entry.Weight=Weight->GetPropertyValue(Values.GetValuePtr(I));
            if (bIDs)
            {
                const auto* Key=CastField<FNameProperty>(Field->KeyProp); if (!Key) continue;
                Entry.Skill=ReditusEnemyRows::MakeSkillHandle(Key->GetPropertyValue(Values.GetKeyPtr(I)));
            }
            else
            {
                const auto* Key=CastField<FClassProperty>(Field->KeyProp); if (!Key) continue;
                Entry.LegacySkillClass=FSoftClassPath(Cast<UClass>(Key->GetObjectPropertyValue(Values.GetKeyPtr(I))));
            }
            Out.Add(Entry);
        }
    }
    void WriteSkillMaps(AActor* Owner,const TArray<FReditusEnemySkillEntry>& Entries,bool bLegacyOnly=false)
    {
        const bool bByID=Entries.ContainsByPredicate([](const FReditusEnemySkillEntry& Entry)
        {
            return !ReditusEnemyRows::ResolveSkillName(Entry.Skill).IsNone();
        });
        for (const bool bIDs:{false,true})
        {
            if (bIDs && bLegacyOnly) continue;
            const auto* Field=FindFProperty<FMapProperty>(Owner->GetClass(),bIDs ? TEXT("Enemy Skill Weights by ID") : TEXT("skills"));
            const auto* Weight=Field ? CastField<FFloatProperty>(Field->ValueProp) : nullptr;
            const auto* Name=Field ? CastField<FNameProperty>(Field->KeyProp) : nullptr;
            const auto* Class=Field ? CastField<FClassProperty>(Field->KeyProp) : nullptr;
            if (!Weight || (bIDs ? !Name : !Class)) continue;
            FScriptMapHelper Values(Field,Field->ContainerPtrToValuePtr<void>(Owner)); Values.EmptyValues();
            for (const auto& Entry:Entries)
            {
                if (!FMath::IsFinite(Entry.Weight) || Entry.Weight<=0.f) continue;
                const FName SkillName = ReditusEnemyRows::ResolveSkillName(Entry.Skill);
                const bool bLegacy=!Entry.LegacySkillClass.IsNull();
                if (bIDs ? (SkillName.IsNone() && (bLegacy || !bByID)) : (!SkillName.IsNone() || (!bLegacy && bByID))) continue;
                UClass* SkillClass=bIDs ? nullptr : Entry.LegacySkillClass.TryLoadClass<AActor>();
                if (!bIDs && bLegacy && !SkillClass) continue;
                // Add mode can repeat a skill already in the base list. Keep one map key and add its weight.
                const void* KeyData=bIDs ? static_cast<const void*>(&SkillName) : static_cast<const void*>(&SkillClass);
                Values.Rehash();
                const int32 Existing=Values.FindMapIndexWithKey(KeyData);
                const int32 Index=Existing!=INDEX_NONE ? Existing : Values.AddDefaultValue_Invalid_NeedsRehash();
                if (bIDs) Name->SetPropertyValue(Values.GetKeyPtr(Index),SkillName);
                else Class->SetObjectPropertyValue(Values.GetKeyPtr(Index),SkillClass);
                const float Previous=Existing!=INDEX_NONE ? Weight->GetPropertyValue(Values.GetValuePtr(Index)) : 0.f;
                Weight->SetPropertyValue(Values.GetValuePtr(Index),FMath::Min(double(MAX_flt),double(Previous)+Entry.Weight));
            }
            Values.Rehash();
        }
    }
}

void UReditusEnemyPhaseComponent::PrepareSpecialSkillSelection()
{
    if (bSpecialSelectionPrepared || !IsValid(GetOwner())) return;
    LegacySkillsBeforeSpecial.Reset();
    ReditusEnemyPhaseRuntimePrivate::ReadSkillMap(GetOwner(),TEXT("skills"),false,LegacySkillsBeforeSpecial);
    bSpecialSelectionPrepared=true;
}

void UReditusEnemyPhaseComponent::RestoreSpecialSkillSelection()
{
    if (bSpecialSelectionPrepared && IsValid(GetOwner()))
        ReditusEnemyPhaseRuntimePrivate::WriteSkillMaps(GetOwner(),LegacySkillsBeforeSpecial,true);
    bSpecialSelectionPrepared=false;LegacySkillsBeforeSpecial.Reset();
}

void UReditusEnemyPhaseComponent::BeginPlay()
{
    Super::BeginPlay();
    // The table initializer runs after SpawnActor. Lazy class initialization waits for the battle owner.
}

void UReditusEnemyPhaseComponent::InitializeFromOwner()
{
    if (!IsValid(GetOwner())) return;
    CancelSpecialSkill();
    FReditusEnemyDefinition Definition; Definition.Phases=Phases;
    const auto* Field=FindFProperty<FMapProperty>(GetOwner()->GetClass(),TEXT("Element Affinity"));
    const auto* Native=FindFProperty<FMapProperty>(StaticClass(),GET_MEMBER_NAME_CHECKED(UReditusEnemyPhaseComponent,CurrentElementAffinity));
    if (Field && Field->SameType(Native)) Field->CopyCompleteValue(&Definition.ElementAffinity,Field->ContainerPtrToValuePtr<void>(GetOwner()));
    ReditusEnemyPhaseRuntimePrivate::ReadSkillMap(GetOwner(),TEXT("Enemy Skill Weights by ID"),true,Definition.Skills);
    if (Definition.Skills.Num()==0) ReditusEnemyPhaseRuntimePrivate::ReadSkillMap(GetOwner(),TEXT("skills"),false,Definition.Skills);
    InitializeFromEnemyDefinition(Definition);
}

void UReditusEnemyPhaseComponent::SetPhaseAIProfile(const FDataTableRowHandle& Profile, FName ProfileID)
{
    auto* AI = GetOwner() ? GetOwner()->FindComponentByClass<UReditusEnemyCombatAIComponent>() : nullptr;
    if (!AI) return;
    if (Profile.IsNull()) AI->SetPhaseAIProfile(ProfileID);
    else AI->SetPhaseAIProfileRow(Profile);
}

void UReditusEnemyPhaseComponent::ApplyRuntimePhase(const FReditusEnemyPhase& Phase)
{
    AActor* Owner=GetOwner(); if (!IsValid(Owner)) return;
    if (Phase.ElementAffinityOverride.Num()>0)
    {
        auto* Field=FindFProperty<FMapProperty>(Owner->GetClass(),TEXT("Element Affinity"));
        const auto* Native=FindFProperty<FMapProperty>(StaticClass(),GET_MEMBER_NAME_CHECKED(UReditusEnemyPhaseComponent,CurrentElementAffinity));
        if (Field && Field->SameType(Native)) Field->CopyCompleteValue(Field->ContainerPtrToValuePtr<void>(Owner),&CurrentElementAffinity);
    }
    if (Phase.SkillMode!=EReditusEnemyPhaseSkillMode::KeepCurrent) ReditusEnemyPhaseRuntimePrivate::WriteSkillMaps(Owner,CurrentSkills);
    if (!Phase.AIProfileID.IsNone()) SetPhaseAIProfile(Phase.AIProfile, Phase.AIProfileID);
}

bool UReditusEnemyPhaseComponent::ObserveCombatState()
{
    using namespace ReditusEnemyPhaseRuntimePrivate;
    AActor* Owner=GetOwner();
    if (!IsValid(Owner)) return false;
    const int32 Previous=CurrentPhaseIndex;
    UObject* Buff=StaggerBuff(Owner);
    const bool bStaggered=Flag(Owner,TEXT("Staggered")) || Buff;
    if (bStaggered && !bWasStaggered) NotifyEnemyStaggered();
    if (!bStaggered && bWasStaggered) NotifyStaggerRecoveryComplete();
    bWasStaggered=bStaggered; LastStaggerBuff=Buff;
    NotifyHPChanged(Number(Owner,TEXT("currentHP")),Number(Owner,TEXT("maxHP")));
    EvaluateTurnPhases();
    return Previous!=CurrentPhaseIndex;
}

bool UReditusEnemyPhaseComponent::IsOwnerStaggered() const
{
    using namespace ReditusEnemyPhaseRuntimePrivate;
    return IsValid(GetOwner()) && (Flag(GetOwner(),TEXT("Staggered")) || StaggerBuff(GetOwner()));
}

void UReditusEnemyPhaseComponent::TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime,TickType,ThisTickFunction);
    using namespace ReditusEnemyPhaseRuntimePrivate;
    AActor* Owner=GetOwner();
    if (!bObserveCombat || !IsValid(Owner) || !GetWorld() || !GetWorld()->IsGameWorld() || UGameplayStatics::IsGamePaused(this)) return;
    auto* Controller=Cast<AActor>(ObjectValue(Owner,TEXT("battleController")));
    if (!Controller || Flag(Controller,TEXT("isBattleOver")) || Number(Owner,TEXT("currentHP"))<=0.0)
    { CancelSpecialSkill(); return; }
    const auto* Clock=Controller->FindComponentByClass<UReditusATBComponent>();
    if (Clock && Clock->IsBattleClockPaused()) return;
    if (!bInitialized) InitializeFromOwner();
    ObserveCombatState();
    if (Clock && Clock->IsATBRunning())
    {
        const auto State=Clock->GetUnitState(Owner);
        if (State.CycleToken!=INDEX_NONE && State.CycleToken!=LastObservedCycle &&
            (State.Phase==EReditusATBPhase::Ready || State.Phase==EReditusATBPhase::Preparing ||
             State.Phase==EReditusATBPhase::Queued || State.Phase==EReditusATBPhase::Executing))
        {
            LastObservedCycle=State.CycleToken;
            NotifyTurnStarted(State.CompletedCycles+1);
        }
    }
}
