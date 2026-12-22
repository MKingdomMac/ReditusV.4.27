#include "ReditusEnemyOverdriveComponent.h"
#include "GameFramework/Actor.h"
#include "Particles/ParticleSystem.h"
#include "UObject/UnrealType.h"

float UReditusEnemyOverdriveComponent::ResolveOverdriveGain(AActor* Unit,int32 RequestedHP,float DefaultGain)
{
    const auto* Settings=IsValid(Unit) ? Unit->FindComponentByClass<UReditusEnemyOverdriveComponent>() : nullptr;
    if (!Settings) return DefaultGain;
    if (!Settings->bChargeFromDamage || RequestedHP<=0) return 0.f;
    if (!(Settings->DamageToFillPercent>0.f)) return DefaultGain;
    auto* HP=FindFProperty<FIntProperty>(Unit->GetClass(),TEXT("currentHP"));
    auto* MaxHP=FindFProperty<FIntProperty>(Unit->GetClass(),TEXT("maxHP"));
    auto* Gauge=FindFProperty<FFloatProperty>(Unit->GetClass(),TEXT("MaxOverdrivePoints"));
    if (!HP || !MaxHP || !Gauge || MaxHP->GetPropertyValue_InContainer(Unit)<=0) return DefaultGain;
    const int32 Loss=FMath::Max(0,HP->GetPropertyValue_InContainer(Unit)-RequestedHP);
    const float FullDamage=MaxHP->GetPropertyValue_InContainer(Unit)*(Settings->DamageToFillPercent*.01f);
    return Gauge->GetPropertyValue_InContainer(Unit)*Loss/FMath::Max(1.f,FullDamage);
}

UParticleSystem* UReditusEnemyOverdriveComponent::ResolveOverdriveEffect(AActor* Unit,UParticleSystem* DefaultEffect)
{
    const auto* Settings=IsValid(Unit) ? Unit->FindComponentByClass<UReditusEnemyOverdriveComponent>() : nullptr;
    return Settings && Settings->ReadyEffect ? Settings->ReadyEffect : DefaultEffect;
}

