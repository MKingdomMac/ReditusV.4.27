#include "ReditusProjectileLibrary.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystemComponent.h"
#include "Particles/ParticleSystem.h"
#include "Components/PointLightComponent.h"
#include "Sound/SoundBase.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

namespace ReditusProjectilePrivate
{
    const TCHAR* ProjectilePath = TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Projectiles.DT_Projectiles");
    const TCHAR* SkillPath = TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Skills.DT_Skills");
    const TCHAR* DefaultProjectilePath = TEXT("/Game/Reditus/Projectiles/BP_TableProjectile.BP_TableProjectile_C");
    UClass* BaseProjectile() { return LoadClass<AActor>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Projectiles/BP_ProjectileBase.BP_ProjectileBase_C")); }
    const FProperty* Field(const UStruct* Struct, const TCHAR* Name)
    {
        if (!Struct) return nullptr;
        for (TFieldIterator<FProperty> It(Struct); It; ++It)
            if (It->GetName().Equals(Name, ESearchCase::IgnoreCase) || It->GetName().StartsWith(FString(Name) + TEXT("_"), ESearchCase::IgnoreCase)) return *It;
        return nullptr;
    }
    UObject* Object(const UStruct* Type, const void* Data, const TCHAR* Name)
    {
        const auto* P = CastField<FObjectPropertyBase>(Field(Type, Name));
        return P && Data ? P->GetObjectPropertyValue_InContainer(Data) : nullptr;
    }
    UObject* Object(const UObject* Owner, const TCHAR* Name) { return IsValid(Owner) ? Object(Owner->GetClass(), Owner, Name) : nullptr; }
    FName Name(const UStruct* Type, const void* Data, const TCHAR* Key)
    {
        const auto* P = CastField<FNameProperty>(Field(Type, Key));
        return P && Data ? P->GetPropertyValue_InContainer(Data) : NAME_None;
    }
    float Number(const UStruct* Type, const void* Data, const TCHAR* Key, float Default)
    {
        const auto* P = CastField<FNumericProperty>(Field(Type, Key));
        if (!P || !Data) return Default;
        const void* Value = P->ContainerPtrToValuePtr<void>(Data);
        const float Result = P->IsInteger() ? float(P->GetSignedIntPropertyValue(Value)) : float(P->GetFloatingPointPropertyValue(Value));
        return FMath::IsFinite(Result) ? Result : Default;
    }
    bool Flag(const UStruct* Type, const void* Data, const TCHAR* Key, bool Default)
    {
        const auto* P = CastField<FBoolProperty>(Field(Type, Key));
        return P && Data ? P->GetPropertyValue_InContainer(Data) : Default;
    }
    template<class T> T Value(const UStruct* Type, const void* Data, const TCHAR* Key, T Default)
    {
        const auto* P = CastField<FStructProperty>(Field(Type, Key));
        return P && Data && P->Struct == TBaseStructure<T>::Get() ? *P->ContainerPtrToValuePtr<T>(Data) : Default;
    }
    void SetObject(UObject* Owner, const TCHAR* Key, UObject* Value)
    {
        auto* P = Owner ? FindFProperty<FObjectPropertyBase>(Owner->GetClass(), Key) : nullptr;
        if (P && (!Value || Value->IsA(P->PropertyClass))) P->SetObjectPropertyValue_InContainer(Owner, Value);
    }
    void Call(AActor* Owner, const TCHAR* Function)
    {
        if (!IsValid(Owner)) return;
        if (UFunction* F = Owner->FindFunction(Function)) { FStructOnScope Args(F); Owner->ProcessEvent(F, Args.GetStructMemory()); }
    }
    bool Bind(AActor* Owner, const TCHAR* Delegate, UObject* Receiver, FName Function)
    {
        auto* P = IsValid(Owner) ? FindFProperty<FMulticastDelegateProperty>(Owner->GetClass(), Delegate) : nullptr;
        if (!P || P->SignatureFunction->NumParms != 0) return false;
        FScriptDelegate Callback; Callback.BindUFunction(Receiver, Function);
        P->AddDelegate(Callback, Owner);
        return true;
    }
    void Broadcast(AActor* Owner, const TCHAR* Delegate)
    {
        auto* P = IsValid(Owner) ? FindFProperty<FMulticastDelegateProperty>(Owner->GetClass(), Delegate) : nullptr;
        if (P && P->SignatureFunction->NumParms == 0)
            if (const auto* D = P->GetMulticastDelegate(P->ContainerPtrToValuePtr<void>(Owner))) D->ProcessMulticastDelegate<UObject>(nullptr);
    }
    FVector HitLocation(AActor* Target)
    {
        const auto* Point = Cast<USceneComponent>(Object(Target, TEXT("ProjectileHitLocation")));
        return Point ? Point->GetComponentLocation() : (Target ? Target->GetActorLocation() : FVector::ZeroVector);
    }
}

bool UReditusProjectileLibrary::ReadDefinition(const UDataTable* Table, FName ID, FReditusProjectileSettings& Out)
{
    if (!IsValid(Table) || ID.IsNone() || !Table->GetRowStruct() ||
        !CastField<FFloatProperty>(ReditusProjectilePrivate::Field(Table->GetRowStruct(), TEXT("Speed"))) ||
        !CastField<FClassProperty>(ReditusProjectilePrivate::Field(Table->GetRowStruct(), TEXT("ProjectileClass")))) return false;
    const uint8* Row = Table->FindRowUnchecked(ID);
    if (!Row) return false;
    const auto* Type = Table->GetRowStruct(); Out = FReditusProjectileSettings();
    Out.Class = Cast<UClass>(ReditusProjectilePrivate::Object(Type, Row, TEXT("ProjectileClass")));
    Out.Flight = Cast<UParticleSystem>(ReditusProjectilePrivate::Object(Type, Row, TEXT("FlightEffect")));
    Out.Impact = Cast<UParticleSystem>(ReditusProjectilePrivate::Object(Type, Row, TEXT("HitEffectParticle")));
    Out.Sound = Cast<USoundBase>(ReditusProjectilePrivate::Object(Type, Row, TEXT("HitSound")));
    Out.Speed = FMath::Clamp(ReditusProjectilePrivate::Number(Type, Row, TEXT("Speed"), 600.f), 1.f, 100000.f);
    Out.Scale = ReditusProjectilePrivate::Value(Type, Row, TEXT("VisualScale"), FVector::OneVector);
    Out.Rotation = ReditusProjectilePrivate::Value(Type, Row, TEXT("VisualRotationOffset"), FRotator::ZeroRotator);
    Out.ImpactScale = ReditusProjectilePrivate::Value(Type, Row, TEXT("HitEffectScale"), FVector::OneVector);
    if (Out.Scale.ContainsNaN() || Out.Scale.IsNearlyZero()) Out.Scale = FVector::OneVector;
    if (Out.ImpactScale.ContainsNaN() || Out.ImpactScale.IsNearlyZero()) Out.ImpactScale = FVector::OneVector;
    if (Out.Rotation.ContainsNaN()) Out.Rotation = FRotator::ZeroRotator;
    Out.DestroyDelay = FMath::Clamp(ReditusProjectilePrivate::Number(Type, Row, TEXT("DestroyDelayAfterHit"), .1f), 0.f, 10.f);
    Out.FaceTarget = ReditusProjectilePrivate::Flag(Type, Row, TEXT("FaceTarget"), true);
    Out.UseLight = ReditusProjectilePrivate::Flag(Type, Row, TEXT("UsePointLight"), false);
    Out.LightColor = ReditusProjectilePrivate::Value(Type, Row, TEXT("LightColor"), FLinearColor::Red);
    Out.LightIntensity = FMath::Clamp(ReditusProjectilePrivate::Number(Type, Row, TEXT("LightIntensity"), 1000.f), 0.f, 1000000.f);
    Out.LightRadius = FMath::Clamp(ReditusProjectilePrivate::Number(Type, Row, TEXT("LIghtAttentionRadius"), 200.f), 1.f, 10000.f);
    return true;
}

FName UReditusProjectileLibrary::GetSkillProjectileID(AActor* Skill)
{
    if (!IsValid(Skill)) return NAME_None;
    const FName ID = ReditusProjectilePrivate::Name(Skill->GetClass(), Skill, TEXT("SkillID"));
    if (!ID.IsNone())
        if (const auto* Table = LoadObject<UDataTable>(nullptr, ReditusProjectilePrivate::SkillPath))
            if (const auto* Row = Table->FindRowUnchecked(ID))
            {
                const FName ProjectileID = ReditusProjectilePrivate::Name(Table->GetRowStruct(), Row, TEXT("ProjectileID"));
                if (!ProjectileID.IsNone()) return ProjectileID;
            }
    return ReditusProjectilePrivate::Name(Skill->GetClass(), Skill, TEXT("ProjectileID"));
}

AActor* UReditusProjectileLibrary::SpawnTableProjectile(UObject* Context, FName ID, FTransform Transform, AActor* Target, UDataTable* Table)
{
    UWorld* World = Context ? Context->GetWorld() : nullptr;
    FReditusProjectileSettings Settings;
    if (!World || !IsValid(Target) || !ReadDefinition(Table ? Table : LoadObject<UDataTable>(nullptr, ReditusProjectilePrivate::ProjectilePath), ID, Settings)) return nullptr;
    UClass* Base = ReditusProjectilePrivate::BaseProjectile();
    UClass* Class = Settings.Class ? Settings.Class : LoadClass<AActor>(nullptr, ReditusProjectilePrivate::DefaultProjectilePath);
    if (!Base || !Class || !Class->IsChildOf(Base) || Class->HasAnyClassFlags(CLASS_Abstract)) return nullptr;
    AActor* Shot = World->SpawnActorDeferred<AActor>(Class, Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (!Shot) return nullptr;
    ReditusProjectilePrivate::SetObject(Shot, TEXT("target"), Target);
    if (auto* Speed = FindFProperty<FFloatProperty>(Shot->GetClass(), TEXT("speed"))) Speed->SetPropertyValue_InContainer(Shot, Settings.Speed);
    ReditusProjectilePrivate::SetObject(Shot, TEXT("hitSound"), Settings.Sound);
    Shot->FinishSpawning(Transform);
    if (!IsValid(Shot) || !Shot->GetRootComponent()) { if (IsValid(Shot)) Shot->Destroy(); return nullptr; }
    if (auto* Speed = FindFProperty<FFloatProperty>(Shot->GetClass(), TEXT("speed"))) Speed->SetPropertyValue_InContainer(Shot, Settings.Speed);
    ReditusProjectilePrivate::SetObject(Shot, TEXT("hitSound"), Settings.Sound);
    auto* Visual = NewObject<UReditusProjectilePresentationComponent>(Shot);
    Shot->AddInstanceComponent(Visual); Visual->RegisterComponent(); Visual->Configure(Settings, Target);
    return Shot;
}

UReditusProjectilePresentationComponent::UReditusProjectilePresentationComponent()
{ PrimaryComponentTick.bCanEverTick = true; PrimaryComponentTick.TickGroup = TG_PostUpdateWork; }

void UReditusProjectilePresentationComponent::Configure(const FReditusProjectileSettings& S, AActor* InTarget)
{
    Target = InTarget; Impact = S.Impact; ImpactScale = S.ImpactScale; DestroyDelay = S.DestroyDelay;
    FaceTarget = S.FaceTarget; RotationOffset = S.Rotation;
    if (S.Flight)
    {
        // A selected table trail replaces inherited Cascade trails, avoiding stacked effects.
        TInlineComponentArray<UParticleSystemComponent*> Old(GetOwner());
        for (auto* P : Old) { P->DeactivateSystem(); P->SetVisibility(false); }
        Flight = UGameplayStatics::SpawnEmitterAttached(S.Flight, GetOwner()->GetRootComponent(), NAME_None,
            FVector::ZeroVector, FRotator::ZeroRotator, S.Scale, EAttachLocation::KeepRelativeOffset, true);
    }
    else GetOwner()->SetActorScale3D(GetOwner()->GetActorScale3D() * S.Scale);
    GetOwner()->AddActorLocalRotation(S.Rotation);
    if (S.UseLight)
    {
        Light = NewObject<UPointLightComponent>(GetOwner(), NAME_None, RF_Transient);
        Light->SetupAttachment(GetOwner()->GetRootComponent()); Light->SetCastShadows(false);
        Light->RegisterComponent(); Light->SetLightColor(S.LightColor);
        Light->SetIntensity(S.LightIntensity); Light->SetAttenuationRadius(S.LightRadius);
    }
    ReditusProjectilePrivate::Bind(GetOwner(), TEXT("OnProjectileHit"), this, GET_FUNCTION_NAME_CHECKED(UReditusProjectilePresentationComponent, HandleImpact));
}

void UReditusProjectilePresentationComponent::HandleImpact()
{
    if (Impacted) return;
    Impacted = true;
    if (Flight) { Flight->DeactivateSystem(); Flight->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform); }
    if (Light) Light->SetVisibility(false);
    if (Impact) UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), Impact,
        FTransform(GetOwner()->GetActorRotation(), Target.IsValid() ? ReditusProjectilePrivate::HitLocation(Target.Get()) : GetOwner()->GetActorLocation(), ImpactScale));
}

void UReditusProjectilePresentationComponent::TickComponent(float Dt, ELevelTick Tick, FActorComponentTickFunction* Fn)
{
    Super::TickComponent(Dt, Tick, Fn);
    if (!Impacted && FaceTarget && Target.IsValid())
        GetOwner()->SetActorRotation((ReditusProjectilePrivate::HitLocation(Target.Get()) - GetOwner()->GetActorLocation()).Rotation() + RotationOffset);
}

void UReditusProjectileLibrary::DestroyProjectileWhenReady(AActor* Shot)
{
    if (!IsValid(Shot)) return;
    const auto* Visual = Shot->FindComponentByClass<UReditusProjectilePresentationComponent>();
    if (Visual && Visual->HasImpacted() && Visual->GetDestroyDelay() > 0.f)
    {
        Shot->SetActorEnableCollision(false); Shot->SetActorTickEnabled(false);
        Shot->SetLifeSpan(Visual->GetDestroyDelay());
    }
    else Shot->Destroy();
}

void UReditusProjectileLibrary::ExecuteGenericTableSkill(AActor* Skill)
{
    if (!IsValid(Skill)) return;
    const UFunction* Implementation = Skill->FindFunction(TEXT("UseSkill"));
    const UClass* DeclaringClass = Implementation ? Implementation->GetOuterUClass() : nullptr;
    // Inherited generic implementations work for designer-created children. A legacy
    // override calling its formerly empty parent must not execute an additional action.
    if (!DeclaringClass || DeclaringClass->GetPathName() != TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Skills/BP_BattleTechsBase.BP_BattleTechsBase_C")) return;
    if (Skill->FindComponentByClass<UReditusTableProjectileAction>()) return;
    auto* Action = NewObject<UReditusTableProjectileAction>(Skill);
    Skill->AddInstanceComponent(Action); Action->RegisterComponent(); Action->Start();
}

UReditusTableProjectileAction::UReditusTableProjectileAction() { PrimaryComponentTick.bCanEverTick = true; }

void UReditusTableProjectileAction::Start()
{
    auto* Battle = ReditusProjectilePrivate::Object(GetOwner(), TEXT("battleController"));
    auto* Caster = Cast<AActor>(ReditusProjectilePrivate::Object(Battle, TEXT("currentAttackingUnit")));
    Target = Cast<AActor>(ReditusProjectilePrivate::Object(Battle, TEXT("currentTargetUnit")));
    const FName ID = UReditusProjectileLibrary::GetSkillProjectileID(GetOwner());
    if (ID.IsNone()) { Finish(true); return; }
    if (!Caster || !Target.IsValid()) { Finish(false); return; }
    FTransform Transform(Caster->GetActorRotation(), Caster->GetActorLocation());
    if (UFunction* F = Caster->FindFunction(TEXT("GetProjectileSpawnTransform")))
    {
        FStructOnScope Args(F); Caster->ProcessEvent(F, Args.GetStructMemory());
        Transform = ReditusProjectilePrivate::Value(F, Args.GetStructMemory(), TEXT("projectileSpawnTransform"), Transform);
    }
    const FVector Start = Transform.GetLocation();
    Projectile = UReditusProjectileLibrary::SpawnTableProjectile(this, ID, Transform, Target.Get());
    if (!Projectile.IsValid()) { UE_LOG(LogTemp, Warning, TEXT("Projectile row %s unavailable; finishing generic skill without a flight visual."), *ID.ToString()); Finish(true); return; }
    if (MaximumFlightSeconds <= 0.f)
        MaximumFlightSeconds = FVector::Distance(Start, ReditusProjectilePrivate::HitLocation(Target.Get())) / FMath::Max(1.f, ReditusProjectilePrivate::Number(Projectile->GetClass(), Projectile.Get(), TEXT("speed"), 600.f)) + 2.f;
    if (!ReditusProjectilePrivate::Bind(Projectile.Get(), TEXT("OnProjectileHit"), this, GET_FUNCTION_NAME_CHECKED(UReditusTableProjectileAction, Complete)))
    { Finish(false); return; }
    if (FVector::DistSquared(Start, ReditusProjectilePrivate::HitLocation(Target.Get())) < 1.f)
    {
        if (auto* Visual = Projectile->FindComponentByClass<UReditusProjectilePresentationComponent>()) Visual->HandleImpact();
        ReditusProjectilePrivate::Broadcast(Projectile.Get(), TEXT("OnProjectileHit"));
        if (Projectile.IsValid()) ReditusProjectilePrivate::Call(Projectile.Get(), TEXT("DestroyProjectile"));
    }
    else ReditusProjectilePrivate::Call(Projectile.Get(), TEXT("MoveProjectileToTarget"));
}

void UReditusTableProjectileAction::Finish(bool ApplySkill)
{
    if (Finished) return;
    Finished = true; SetComponentTickEnabled(false);
    AActor* Skill = GetOwner();
    // Stop through the existing Blueprint function so its ProjectileSpawned flag is cleared.
    if (Projectile.IsValid()) ReditusProjectilePrivate::Call(Projectile.Get(), TEXT("DestroyProjectile"));
    // Remove the completed action before completion can synchronously queue another AMP use.
    DestroyComponent();
    if (ApplySkill) ReditusProjectilePrivate::Call(Skill, TEXT("SkillDealsDamage"));
    ReditusProjectilePrivate::Broadcast(Skill, TEXT("OnSkillUsed"));
}

void UReditusTableProjectileAction::Complete() { Finish(Target.IsValid()); }

void UReditusTableProjectileAction::TickComponent(float Dt, ELevelTick Tick, FActorComponentTickFunction* Fn)
{
    Super::TickComponent(Dt, Tick, Fn);
    if (Finished) return;
    Elapsed += Dt;
    if (!Target.IsValid()) Finish(false);
    else if (!Projectile.IsValid() || Elapsed >= FMath::Max(.1f, MaximumFlightSeconds)) Finish(true);
}

void UReditusTableProjectileAction::OnUnregister()
{
    if (!Finished && Projectile.IsValid()) ReditusProjectilePrivate::Call(Projectile.Get(), TEXT("DestroyProjectile"));
    Super::OnUnregister();
}
