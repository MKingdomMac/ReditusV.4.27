#include "ReditusEnemyPhaseComponent.h"
#include "Data/ReditusEnemyRows.h"
#include "UI/ReditusBattleHUDPresenterComponent.h"
#include "UI/ReditusBattleHUDWidget.h"
#include "Components/SceneComponent.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleSystemComponent.h"
#include "Sound/SoundBase.h"
#include "UObject/UnrealType.h"

namespace
{
    AActor* BattleOwner(AActor* Enemy)
    {
        const auto* Field=IsValid(Enemy) ? FindFProperty<FObjectPropertyBase>(Enemy->GetClass(),TEXT("battleController")) : nullptr;
        return Field ? Cast<AActor>(Field->GetObjectPropertyValue_InContainer(Enemy)) : nullptr;
    }
    FString SkillTitle(const FReditusEnemySkillEntry& Skill)
    {
        const FName SkillName=ReditusEnemyRows::ResolveSkillName(Skill.Skill);
        if (!SkillName.IsNone())
        {
            const auto* Table=Skill.Skill.DataTable;
            const uint8* Row=Table->FindRowUnchecked(SkillName);
            if (Row) for (TFieldIterator<FTextProperty> It(Table->GetRowStruct());It;++It)
                if (It->GetName().StartsWith(TEXT("DisplayName")))
                    return It->GetPropertyValue_InContainer(Row).ToString();
            return SkillName.ToString();
        }
        UClass* Class=Skill.LegacySkillClass.TryLoadClass<AActor>();
        const auto* Title=Class ? FindFProperty<FTextProperty>(Class,TEXT("title")) : nullptr;
        return Title ? Title->GetPropertyValue_InContainer(Class->GetDefaultObject()).ToString() : TEXT("a special skill");
    }
}

FString UReditusEnemyPhaseComponent::EnemyDisplayName() const
{
    const auto* Title=IsValid(GetOwner()) ? FindFProperty<FTextProperty>(GetOwner()->GetClass(),TEXT("title")) : nullptr;
    const FText Name=Title ? Title->GetPropertyValue_InContainer(GetOwner()) : FText::GetEmpty();
    return Name.IsEmpty() ? TEXT("Enemy") : Name.ToString();
}

void UReditusEnemyPhaseComponent::Announce(FText Message,USoundBase* Sound)
{
    LastNotification=Message;
    auto* Controller=BattleOwner(GetOwner());
    auto* Presenter=Controller ? Controller->FindComponentByClass<UReditusBattleHUDPresenterComponent>() : nullptr;
    if (Presenter && IsValid(Presenter->HUD)) Presenter->HUD->ShowBattleNotice(Message,NotificationSeconds);
    if (bPlayNotificationSound && Sound && GetWorld() && GetWorld()->IsGameWorld())
        UGameplayStatics::PlaySound2D(this,Sound);
}

void UReditusEnemyPhaseComponent::BeginPhasePresentation(const FReditusEnemyPhase& Phase)
{
    FString Changes;
    if (Phase.ElementAffinityOverride.Num()>0) Changes=TEXT("Weaknesses changed");
    if (Phase.SkillMode!=EReditusEnemyPhaseSkillMode::KeepCurrent)
        Changes+=(Changes.IsEmpty() ? TEXT("") : TEXT("; "))+FString(TEXT("skills changed"));
    if (!Phase.AIProfileID.IsNone() || !Phase.SpecialBehaviorClass.IsNull())
        Changes+=(Changes.IsEmpty() ? TEXT("") : TEXT("; "))+FString(TEXT("changes tactics"));
    if (!ReditusEnemyRows::ResolveSkillName(Phase.SpecialSkill).IsNone() || !Phase.SpecialSkillClass.IsNull())
    {
        PendingSpecialSkill.Skill=Phase.SpecialSkill;
        PendingSpecialSkill.LegacySkillClass=Phase.SpecialSkillClass;
        PendingSpecialSkill.Weight=1.f;
        const int32 Delay=FMath::Clamp(Phase.SpecialSkillDelayTurns,1,99);
        SpecialSkillDueTurn=int32(FMath::Min(int64(MAX_int32),int64(CurrentTurnNumber)+Delay));
        SpecialSkillTurnsRemaining=Delay;
        Changes+=(Changes.IsEmpty() ? TEXT("") : TEXT("; "))+FString::Printf(TEXT("building power: %s in %d enemy turn%s"),
            *SkillTitle(PendingSpecialSkill),Delay,Delay==1 ? TEXT("") : TEXT("s"));
        UParticleSystem* Template=Phase.ChargeParticle.IsNull() ? DefaultChargeParticle.LoadSynchronous() : Phase.ChargeParticle.LoadSynchronous();
        if (Template && IsValid(GetOwner()) && GetOwner()->GetRootComponent() && GetWorld() && GetWorld()->IsGameWorld())
            ChargeEffect=UGameplayStatics::SpawnEmitterAttached(Template,GetOwner()->GetRootComponent(),NAME_None,
                ChargeParticleOffset,FRotator::ZeroRotator,FVector(FMath::Max(0.01f,ChargeParticleScale)),
                EAttachLocation::KeepRelativeOffset,false,EPSCPoolMethod::None,true);
    }
    if (Changes.IsEmpty()) Changes=TEXT("phase changed");
    const FText Description=Phase.NotificationText.IsEmpty() ? FText::FromString(Changes) : Phase.NotificationText;
    const FText Message=FText::Format(NSLOCTEXT("ReditusEnemyPhase","Notice","{0}: {1}"),FText::FromString(EnemyDisplayName()),Description);
    USoundBase* Sound=bPlayNotificationSound ? (Phase.NotificationSound.IsNull() ? DefaultNotificationSound.LoadSynchronous() : Phase.NotificationSound.LoadSynchronous()) : nullptr;
    Announce(Message,Sound);
}

void UReditusEnemyPhaseComponent::UpdateSpecialSkillCountdown()
{
    if (SpecialSkillDueTurn==INDEX_NONE) return;
    const int32 Previous=SpecialSkillTurnsRemaining;
    SpecialSkillTurnsRemaining=FMath::Max(0,SpecialSkillDueTurn-CurrentTurnNumber);
    if (Previous==SpecialSkillTurnsRemaining) return;
    FString Message=SpecialSkillTurnsRemaining>0 ? FString::Printf(TEXT("%s: %s in %d enemy turn%s"),
        *EnemyDisplayName(),*SkillTitle(PendingSpecialSkill),SpecialSkillTurnsRemaining,SpecialSkillTurnsRemaining==1 ? TEXT("") : TEXT("s")) :
        FString::Printf(TEXT("%s: %s is ready!"),*EnemyDisplayName(),*SkillTitle(PendingSpecialSkill));
    Announce(FText::FromString(Message));
}

bool UReditusEnemyPhaseComponent::IsSpecialSkillReady() const
{ return SpecialSkillDueTurn!=INDEX_NONE && CurrentTurnNumber>=SpecialSkillDueTurn && !bAwaitingStaggerRecovery && !IsOwnerStaggered(); }

bool UReditusEnemyPhaseComponent::GetReadySpecialSkill(FReditusEnemySkillEntry& Skill) const
{
    if (!IsSpecialSkillReady()) return false;
    Skill=PendingSpecialSkill; return true;
}

bool UReditusEnemyPhaseComponent::NotifyActionExecuting(FName SkillID,TSubclassOf<AActor> SkillClass)
{
    if (!IsSpecialSkillReady()) return false;
    const FName PendingName=ReditusEnemyRows::ResolveSkillName(PendingSpecialSkill.Skill);
    const bool bMatches=!PendingName.IsNone() ? SkillID==PendingName :
        SkillClass && FSoftClassPath(SkillClass.Get())==PendingSpecialSkill.LegacySkillClass;
    if (!bMatches) return false;
    CancelSpecialSkill(); return true;
}

void UReditusEnemyPhaseComponent::CancelSpecialSkill()
{
    RestoreSpecialSkillSelection();
    SpecialSkillDueTurn=INDEX_NONE; SpecialSkillTurnsRemaining=0;
    PendingSpecialSkill=FReditusEnemySkillEntry();
    if (IsValid(ChargeEffect)) ChargeEffect->DestroyComponent();
    ChargeEffect=nullptr;
}

void UReditusEnemyPhaseComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    CancelSpecialSkill();
    Super::EndPlay(EndPlayReason);
}
