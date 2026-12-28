#include "ReditusProjectileLibrary.h"
#include "ReditusPartyFire.h"
#include "../ATB/ReditusATBComponent.h"
#include "Engine/DataTable.h"
#include "Camera/PlayerCameraManager.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookActor.h"
#include "PaperFlipbookComponent.h"
#include "PaperZDAnimationComponent.h"
#include "PaperZDAnimInstance.h"
#include "AnimSequences/PaperZDAnimSequence.h"
#include "AnimSequences/Players/PaperZDAnimPlayer.h"
#include "Notifies/PaperZDAnimNotify_Base.h"
#include "ReditusTableBuffLibrary.h"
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
    const FName SkillID = ReditusProjectilePrivate::Name(Skill->GetClass(), Skill, TEXT("SkillID"));
    if (SkillID==TEXT("CatScratchFever"))
    {
        if (Skill->FindComponentByClass<UReditusCatFeverAction>()) return;
        if (auto* Single=FindFProperty<FBoolProperty>(Skill->GetClass(),TEXT("OneUnitAttack?")))
            Single->SetPropertyValue_InContainer(Skill,false);
        auto* Swipe=NewObject<UReditusCatFeverAction>(Skill);
        Skill->AddInstanceComponent(Swipe);
        Swipe->RegisterComponent();
        return;
    }
    if (SkillID == TEXT("EarthSlam") || SkillID == TEXT("BellySlam"))
    {
        if (Skill->FindComponentByClass<UReditusEarthSlamAction>() ||
            Skill->FindComponentByClass<UReditusBellySlamAction>()) return;
        // The guard Blueprint uses this flag independently of the damage scope.
        if (auto* Single = FindFProperty<FBoolProperty>(Skill->GetClass(), TEXT("OneUnitAttack?")))
            Single->SetPropertyValue_InContainer(Skill, false);
        UActorComponent* Slam = SkillID == TEXT("BellySlam")
            ? static_cast<UActorComponent*>(NewObject<UReditusBellySlamAction>(Skill))
            : NewObject<UReditusEarthSlamAction>(Skill);
        Skill->AddInstanceComponent(Slam);
        Slam->RegisterComponent();
        return;
    }
    if (Skill->FindComponentByClass<UReditusTableProjectileAction>()) return;
    auto* Action = NewObject<UReditusTableProjectileAction>(Skill);
    Skill->AddInstanceComponent(Action); Action->RegisterComponent(); Action->Start();
}

UReditusEarthSlamAction::UReditusEarthSlamAction()
{
    PrimaryComponentTick.bCanEverTick = true;
}

UReditusEarthSlamAction* UReditusEarthSlamAction::Current(AActor* Caster)
{
    using namespace ReditusProjectilePrivate;
    auto* Battle = Object(Caster, TEXT("battleController"));
    if (!IsValid(Caster) || Object(Battle, TEXT("currentAttackingUnit")) != Caster) return nullptr;
    auto* Skill = Cast<AActor>(Object(Battle, TEXT("currentSkill")));
    return IsValid(Skill) ? Skill->FindComponentByClass<UReditusEarthSlamAction>() : nullptr;
}

bool UReditusEarthSlamAction::IsEarthSlamActive(AActor* Caster)
{
    return Current(Caster) != nullptr;
}

bool UReditusEarthSlamAction::WarnDefenders(AActor* Caster)
{
    auto* Action = Current(Caster);
    if (!Action) return false;
    auto* Battle = Cast<AActor>(ReditusProjectilePrivate::Object(Caster, TEXT("battleController")));
    if (!Action->bLanded)
        for (const auto& Target : Action->Targets) UReditusATBComponent::ShowBlockCue(Battle, Target.Get());
    return true;
}

void UReditusEarthSlamAction::LandEarthSlam(AActor* Caster)
{
    if (auto* Action = Current(Caster))
    {
        if (!Action->bLanded) Action->Impact(Caster);
    }
}

namespace ReditusProjectilePrivate
{
    bool CanTakeAreaHit(AActor* Victim)
    {
        return IsValid(Victim) && Number(Victim->GetClass(), Victim, TEXT("currentHP"), 0.f) > 0.f &&
            !Flag(Victim->GetClass(), Victim, TEXT("Swallowed"), false);
    }

    // Resolve once so confusion, travel, particles and damage all use the same side.
    void ResolveAreaTargets(AActor* Skill, TArray<TWeakObjectPtr<AActor>>& Targets)
    {
        auto* Resolve = Skill->FindFunction(TEXT("SkillTypeFunction"));
        auto* Scope = Field(Skill->GetClass(), TEXT("skillType"));
        auto* Input = Field(Resolve, TEXT("SkillType"));
        auto* Output = CastField<FArrayProperty>(Field(Resolve, TEXT("ResolvedTargetsResult")));
        auto* Unit = Output ? CastField<FObjectPropertyBase>(Output->Inner) : nullptr;
        if (!Input || !Scope || !Scope->SameType(Input) || !Unit)
        {
            UE_LOG(LogTemp, Warning, TEXT("Area attack needs the skill target resolver."));
            return;
        }

        FStructOnScope Args(Resolve);
        Input->CopyCompleteValue(Input->ContainerPtrToValuePtr<void>(Args.GetStructMemory()), Scope->ContainerPtrToValuePtr<void>(Skill));
        Skill->ProcessEvent(Resolve, Args.GetStructMemory());
        FScriptArrayHelper Group(Output, Output->ContainerPtrToValuePtr<void>(Args.GetStructMemory()));
        for (int32 I = 0; I < Group.Num(); ++I)
            if (auto* Victim = Cast<AActor>(Unit->GetObjectPropertyValue(Group.GetRawPtr(I))))
                Targets.AddUnique(Victim);
    }

    void DealAreaDamage(AActor* Skill, const TArray<TWeakObjectPtr<AActor>>& Targets, TFunctionRef<bool()> StillCurrent)
    {
        auto* Battle = Object(Skill, TEXT("battleController"));
        auto* Deal = Battle ? Battle->FindFunction(TEXT("DealDamage")) : nullptr;
        auto* Power = CastField<FFloatProperty>(Field(Deal, TEXT("damageMultiplier")));
        if (!Power) return;

        auto* Original = Cast<AActor>(Object(Battle, TEXT("currentTargetUnit")));
        const float Multiplier = Number(Skill->GetClass(), Skill, TEXT("Damage Multiplier"), 1.f);
        // The shared guard event resolves an area block for the whole party.
        if (Targets.Contains(Original) && IsValid(Original)) Call(Original, TEXT("Is Target Player Unit Defending"));
        for (const auto& Victim : Targets)
        {
            if (!StillCurrent()) return;
            if (!CanTakeAreaHit(Victim.Get())) continue;
            SetObject(Battle, TEXT("currentTargetUnit"), Victim.Get());
            FStructOnScope Damage(Deal);
            Power->SetPropertyValue_InContainer(Damage.GetStructMemory(), Multiplier);
            Battle->ProcessEvent(Deal, Damage.GetStructMemory());
        }
        if (StillCurrent()) SetObject(Battle, TEXT("currentTargetUnit"), IsValid(Original) ? Original : nullptr);
    }
}


UReditusCatFeverAction::UReditusCatFeverAction()
{
    PrimaryComponentTick.bCanEverTick=true;
}
void UReditusCatFeverAction::BeginPlay()
{
    Super::BeginPlay();
    using namespace ReditusProjectilePrivate;
    auto* Skill=GetOwner();
    ResolveAreaTargets(Skill,Targets);
    auto* Battle=Object(Skill,TEXT("battleController"));
    auto* Caster=Cast<AActor>(Object(Battle,TEXT("currentAttackingUnit")));
    if (!Caster) return;
    auto* Original=Cast<UPaperFlipbookComponent>(Object(Caster,TEXT("Pixel2D")));
    if (!Original) Original=Caster->FindComponentByClass<UPaperFlipbookComponent>();
    auto* Frames=LoadObject<UPaperFlipbook>(nullptr,TEXT("/Game/CampOverlook/Art/F_RC2_HissFever.F_RC2_HissFever"));
    if (!Original || !Frames) return;
    Rake=LoadObject<UPaperFlipbook>(nullptr,TEXT("/Game/CampOverlook/Art/F_RC2_HissRake.F_RC2_HissRake"));
    // PaperZD continues to own the original sprite and its regular attack notifies.
    auto* Effect=NewObject<UPaperFlipbookComponent>(Caster);
    Effect->SetupAttachment(Original);
    Effect->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Effect->SetFlipbook(Frames);
    Effect->SetMaterial(0,Original->GetMaterial(0));
    Effect->SetLooping(false);
    Effect->RegisterComponent();
    Body=Original;
    Swipe=Effect;
    WasVisible=Original->IsVisible();
    Original->SetVisibility(false,false);
    Effect->PlayFromStart();
}
void UReditusCatFeverAction::OnUnregister()
{
    for (auto& Mark : Claws) if (Mark.IsValid()) Mark->DestroyComponent();
    Claws.Reset();
    if (Swipe.IsValid()) Swipe->DestroyComponent();
    if (Body.IsValid()) Body->SetVisibility(WasVisible,false);
    Super::OnUnregister();
}
void UReditusCatFeverAction::TickComponent(float Dt,ELevelTick Tick,FActorComponentTickFunction* Fn)
{
    Super::TickComponent(Dt,Tick,Fn);
    using namespace ReditusProjectilePrivate;
    Age+=Dt;
    auto* Skill=GetOwner();
    auto* Battle=Object(Skill,TEXT("battleController"));
    auto Active=[Skill,Battle](){return IsValid(Skill) && IsValid(Battle) && Object(Battle,TEXT("currentSkill"))==Skill;};
    if (!Active()) { DestroyComponent();return; }
    if (Rake && Swipe.IsValid() && Age>=.45f && Claws.Num()==0)
    {
        for (auto& Member : Targets)
        {
            auto* Unit=Member.Get();
            if (!Unit || !CanTakeAreaHit(Unit)) continue;
            auto* Sprite=Unit->FindComponentByClass<UPaperFlipbookComponent>();
            auto* Mark=NewObject<UPaperFlipbookComponent>(GetOwner());
            Mark->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mark->SetFlipbook(Rake);
            Mark->SetMaterial(0,Swipe->GetMaterial(0));
            Mark->SetWorldLocation((Sprite ? Sprite->GetComponentLocation() : Unit->GetActorLocation())+FVector(0,32,14));
            Mark->SetLooping(false);
            Mark->RegisterComponent();
            Mark->PlayFromStart();
            Claws.Add(Mark);
        }
    }
    if (!Hit && Age>=.52f)
    {
        Hit=true;
        auto* Skills=LoadObject<UDataTable>(nullptr,SkillPath);
        for (auto& Target:Targets)
            if (Active() && CanTakeAreaHit(Target.Get()))
                UReditusTableBuffLibrary::ApplySkillBuffRows(Skill,Skills,Target.Get());
        if (Active()) DealAreaDamage(Skill,Targets,Active);
    }
    if (Age<.94f) return;
    DestroyComponent();
    if (Active()) Broadcast(Skill,TEXT("OnSkillUsed"));
}

void UReditusEarthSlamAction::BeginPlay()
{
    Super::BeginPlay();
    using namespace ReditusProjectilePrivate;
    auto* Skill = GetOwner();
    auto* Battle = Object(Skill, TEXT("battleController"));
    auto* Caster = Cast<AActor>(Object(Battle, TEXT("currentAttackingUnit")));
    if (!IsValid(Caster)) return;

    // Commit to one side before takeoff. Rolling confusion again on touchdown
    // could otherwise damage a different team from the one the spider jumped at.
    ResolveAreaTargets(Skill, Targets);
    if (!Targets.Num()) return;

    Animation = Caster->FindComponentByClass<UPaperZDAnimationComponent>();
    if (!Animation.IsValid()) return;
    Sprite = Animation->GetRenderComponent();
    if (!Sprite.IsValid()) return;
    AddTickPrerequisiteComponent(Animation.Get());
    RestPosition = Sprite->GetRelativeLocation();
    Launch = Sprite->GetComponentLocation();
    FVector Centre = FVector::ZeroVector;
    for (const auto& Target : Targets) Centre += Target->GetActorLocation();
    Centre /= Targets.Num();

    // Formation anchors share a floor. Drawing 21 plants the feet 40 pixels
    // ahead of the pivot. Align that point, including the sprite's facing.
    Landing = Launch + Centre - Caster->GetActorLocation()
        - Sprite->GetComponentTransform().TransformVector(FVector(40.f, 0.f, 0.f));
}

void UReditusEarthSlamAction::RestorePosition()
{
    if (bMoved && Sprite.IsValid()) Sprite->SetRelativeLocation(RestPosition);
    bMoved = false;
}

void UReditusEarthSlamAction::OnUnregister()
{
    RestorePosition();
    Super::OnUnregister();
}

void UReditusEarthSlamAction::UpdateLeap()
{
    const auto* Instance = Animation.IsValid() ? Animation->GetAnimInstance() : nullptr;
    const auto* Player = Instance ? Instance->GetPlayer() : nullptr;
    const auto* Sequence = Player ? Player->GetCurrentAnimSequence() : nullptr;
    if (!Sprite.IsValid() || !Sequence || Current(Sprite->GetOwner()) != this)
    {
        RestorePosition();
        return;
    }
    for (const auto* Notify : Sequence->GetAnimNotifies())
    {
        if (!Notify || Notify->Name != TEXT("LandEarthSlam") || Notify->Time <= 0.f) continue;
        // The Aseprite frames supply the rise and fall. Travel during the rise,
        // hang above the group, and plant before either particle track fires.
        const float T = Player->GetCurrentPlaybackTime();
        const float Out = FMath::SmoothStep(.27f, .79f, T / Notify->Time);
        const float Back = FMath::Clamp((T - Notify->Time - .16f) / .26f, 0.f, 1.f);
        if (Out <= 0.f || Back >= 1.f) break;
        const float Reach = Out * (1.f - FMath::SmoothStep(0.f, 1.f, Back));
        FVector Position = FMath::Lerp(Launch, Landing, Reach);
        Position.Z += 4.f * Back * (1.f - Back) * 82.f;
        Sprite->SetWorldLocation(Position);
        bMoved = true;
        return;
    }
    RestorePosition();
}

void UReditusEarthSlamAction::Impact(AActor* Caster)
{
    using namespace ReditusProjectilePrivate;
    bLanded = true;
    Elapsed = 0.f;
    if (Sprite.IsValid())
    {
        Sprite->SetWorldLocation(Landing);
        bMoved = true;
    }
    auto* Skill = GetOwner();
    DealAreaDamage(Skill, Targets, [this, Caster] { return Current(Caster) == this; });
}

void UReditusEarthSlamAction::TickComponent(float Dt, ELevelTick Tick, FActorComponentTickFunction* Fn)
{
    Super::TickComponent(Dt, Tick, Fn);
    UpdateLeap();
    Elapsed += Dt;
    // Allow the landing recovery. A missing or interrupted animation cannot
    // strand the turn or deliver a late hit after the boss is staggered.
    if (Elapsed < (bLanded ? .45f : 3.f)) return;
    AActor* Skill = GetOwner();
    auto* Battle = ReditusProjectilePrivate::Object(Skill, TEXT("battleController"));
    const bool bStillCurrent = ReditusProjectilePrivate::Object(Battle, TEXT("currentSkill")) == Skill;
    DestroyComponent();
    if (bStillCurrent) ReditusProjectilePrivate::Broadcast(Skill, TEXT("OnSkillUsed"));
}

UReditusBellySlamAction::UReditusBellySlamAction()
{
    PrimaryComponentTick.bCanEverTick = true;
}

UReditusBellySlamAction* UReditusBellySlamAction::Current(AActor* Caster)
{
    using namespace ReditusProjectilePrivate;
    if (!IsValid(Caster)) return nullptr;
    auto* Battle = Object(Caster, TEXT("battleController"));
    if (Object(Battle, TEXT("currentAttackingUnit")) != Caster) return nullptr;
    auto* Skill = Cast<AActor>(Object(Battle, TEXT("currentSkill")));
    return IsValid(Skill) ? Skill->FindComponentByClass<UReditusBellySlamAction>() : nullptr;
}

bool UReditusBellySlamAction::IsBellySlamActive(AActor* Caster)
{
    return Current(Caster) != nullptr;
}

void UReditusBellySlamAction::BeginPlay()
{
    Super::BeginPlay();
    using namespace ReditusProjectilePrivate;
    StartedAt = GetWorld()->GetTimeSeconds();
    auto* Battle = Object(GetOwner(), TEXT("battleController"));
    Attacker = Cast<AActor>(Object(Battle, TEXT("currentAttackingUnit")));
    // Resolve the target side only once, including for confused attackers.
    ResolveAreaTargets(GetOwner(), Targets);
}

void UReditusBellySlamAction::ReleaseBellySlam(AActor* Caster, UParticleSystem* Dust, UParticleSystem* Shockwave)
{
    using namespace ReditusProjectilePrivate;
    auto* Slam = Current(Caster);
    if (!Slam || Slam->ReleasedAt >= 0.f || Slam->Attacker.Get() != Caster) return;
    auto* Battle = Cast<AActor>(Object(Caster, TEXT("battleController")));
    Slam->ReleasedAt = Slam->GetWorld()->GetTimeSeconds();
    auto* Body = Cast<USceneComponent>(Object(Caster, TEXT("Pixel2D")));
    Slam->Origin = Body && Body->DoesSocketExist(TEXT("SlamImpact"))
        ? Body->GetSocketLocation(TEXT("SlamImpact")) : Caster->GetActorLocation();
    // The sprite's shadow extends below the battle floor. Keep the wave just above it.
    Slam->Origin.Z = Caster->GetActorLocation().Z + 4.f;
    if (Dust)
    {
        const auto* Camera = UGameplayStatics::GetPlayerCameraManager(Caster, 0);
        const FVector Front = Camera ? (Camera->GetCameraLocation() - Slam->Origin).GetSafeNormal2D() : FVector::RightVector;
        const FVector Across = FVector::CrossProduct(Front, FVector::UpVector);
        for (int32 I = -1; I <= 1; ++I)
        {
            const FVector Spot = Slam->Origin + Front * 38.f + Across * (I * 130.f);
            Slam->DustPuffs.Add(UGameplayStatics::SpawnEmitterAtLocation(Caster, Dust, Spot,
                FRotator::ZeroRotator, FVector(I == 0 ? .48f : .36f)));
        }
    }
    Slam->Waves.SetNum(Slam->Targets.Num());
    for (int32 Index = 0; Index < Slam->Targets.Num(); ++Index)
    {
        auto* Target = Slam->Targets[Index].Get();
        if (!CanTakeAreaHit(Target)) continue;
        UReditusATBComponent::ShowBlockCue(Battle, Target);
        if (!Shockwave) continue;
        const FRotator Facing = (Target->GetActorLocation() - Slam->Origin).GetSafeNormal2D().Rotation();
        Slam->Waves[Index] = UGameplayStatics::SpawnEmitterAtLocation(Caster, Shockwave, Slam->Origin, Facing, FVector(.8f, .8f, .25f));
    }
}

void UReditusBellySlamAction::OnUnregister()
{
    for (auto& Puff : DustPuffs)
        if (Puff.IsValid()) Puff->DestroyComponent();
    DustPuffs.Reset();
    for (auto& Wave : Waves)
        if (Wave.IsValid()) Wave->DestroyComponent();
    Waves.Reset();
    Super::OnUnregister();
}

void UReditusBellySlamAction::Finish(bool bAdvanceTurn)
{
    auto* Skill = GetOwner();
    DestroyComponent();
    if (bAdvanceTurn && IsValid(Skill)) ReditusProjectilePrivate::Broadcast(Skill, TEXT("OnSkillUsed"));
}

void UReditusBellySlamAction::TickComponent(float DeltaTime, ELevelTick Tick, FActorComponentTickFunction* Function)
{
    Super::TickComponent(DeltaTime, Tick, Function);
    using namespace ReditusProjectilePrivate;
    auto* Caster = Attacker.Get();
    if (Current(Caster) != this) { Finish(false); return; }
    if (!CanTakeAreaHit(Caster) || Flag(Caster->GetClass(), Caster, TEXT("Staggered"), false)
        || !Targets.Num()) { Finish(true); return; }
    const float Now = GetWorld()->GetTimeSeconds();
    if (ReleasedAt < 0.f)
    {
        // A missing or interrupted contact key must never cause a late hit or stall ATB.
        if (Now - StartedAt > 4.f) Finish(true);
        return;
    }
    constexpr float Travel = UReditusATBComponent::BlockCueLead;
    const float Age = Now - ReleasedAt;
    const float T = FMath::Clamp(Age / Travel, 0.f, 1.f);
    for (int32 Index = 0; !bHit && Index < Waves.Num(); ++Index)
    {
        auto* Wave = Waves[Index].Get();
        auto* Target = Targets[Index].Get();
        if (!Wave) continue;
        if (!Target) { Wave->DestroyComponent(); continue; }
        FVector Endpoint = Target->GetActorLocation();
        Endpoint.Z = Origin.Z;
        Wave->SetWorldLocation(FMath::Lerp(Origin, Endpoint, T));
        // Flatten the dome vertically to keep the travelling front below the guard icons.
        const float Radius = .8f + T * .45f;
        Wave->SetWorldScale3D(FVector(Radius, Radius, .25f));
    }
    if (!bHit && Age + KINDA_SMALL_NUMBER >= Travel)
    {
        bHit = true;
        for (auto& Puff : DustPuffs)
            if (Puff.IsValid()) Puff->DeactivateSystem();
        for (auto& Wave : Waves)
            if (Wave.IsValid()) Wave->DeactivateSystem();
        auto* Skill = GetOwner();
        DealAreaDamage(Skill, Targets, [this, Caster] { return Current(Caster) == this; });
        auto* Skills = LoadObject<UDataTable>(nullptr, SkillPath);
        for (const auto& Victim : Targets)
        {
            if (Current(Caster) != this) return;
            if (CanTakeAreaHit(Victim.Get()))
                UReditusTableBuffLibrary::ApplySkillBuffRows(Skill, Skills, Victim.Get());
        }
    }
    // The authored recovery ends one second after contact. Leave before the clip loops.
    if (Age >= .93f) Finish(true);
}

void UReditusProjectilePresentationComponent::HandlePartyImpact(const TArray<TWeakObjectPtr<AActor>>& Targets)
{
    if (Impacted) return;
    Impacted = true;
    if (Flight) Flight->DeactivateSystem();
    if (Light) Light->SetVisibility(false);
    if (auto* Sound = Cast<USoundBase>(ReditusProjectilePrivate::Object(GetOwner(), TEXT("hitSound"))))
        UGameplayStatics::PlaySoundAtLocation(this, Sound, GetOwner()->GetActorLocation());
    if (!Impact) return;
    for (const auto& Unit : Targets)
        if (ReditusProjectilePrivate::CanTakeAreaHit(Unit.Get()))
            UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), Impact,
                FTransform(FRotator::ZeroRotator, Unit->GetActorLocation() + FVector(0, 0, 16), ImpactScale));
}

UReditusTableProjectileAction::UReditusTableProjectileAction() { PrimaryComponentTick.bCanEverTick = true; }

void UReditusTableProjectileAction::Start()
{
    auto* Battle = ReditusProjectilePrivate::Object(GetOwner(), TEXT("battleController"));
    auto* Caster = Cast<AActor>(ReditusProjectilePrivate::Object(Battle, TEXT("currentAttackingUnit")));
    Target = Cast<AActor>(ReditusProjectilePrivate::Object(Battle, TEXT("currentTargetUnit")));
    const FName ID = UReditusProjectileLibrary::GetSkillProjectileID(GetOwner());
    bWebbing = ReditusProjectilePrivate::Name(GetOwner()->GetClass(), GetOwner(), TEXT("SkillID")) == TEXT("Webbing");
    if (ID.IsNone() && !bWebbing) { Finish(true); return; }
    bPartyFire = ID == TEXT("MolotovCocktail");
    if (bPartyFire)
    {
        FireCaster = Caster;
        if (auto* Single = FindFProperty<FBoolProperty>(GetOwner()->GetClass(), TEXT("OneUnitAttack?")))
            Single->SetPropertyValue_InContainer(GetOwner(), false);
    }
    if (!Caster || (!bPartyFire && !Target.IsValid())) { Finish(false); return; }
    const FName Enemy = ReditusProjectilePrivate::Name(Caster->GetClass(), Caster, TEXT("EnemyID"));
    const bool bPoisonBall = ID == TEXT("PoisonBall") || ID == TEXT("BroodlingPoisonBall");
    const bool bSkullLaser = ID == TEXT("RoboSkullDarkLaser") && Enemy == TEXT("RoboSkull");
    bTimedImpact = bPoisonBall || bSkullLaser;
    // These casts are released by their PaperZD animation notify.
    if (bPartyFire || bWebbing || bSkullLaser || (bPoisonBall && (Enemy == TEXT("SpiderBoss") || Enemy == TEXT("Broodling"))))
    {
        if (auto* Ranged = FindFProperty<FBoolProperty>(Caster->GetClass(), TEXT("RangedAttack")))
        {
            CastingUnit = Caster;
            WaitingForRelease = true;
            Ranged->SetPropertyValue_InContainer(Caster, true);
            return;
        }
    }
    if (bWebbing || bPartyFire || bSkullLaser) { Finish(false); return; }
    Launch(Caster, FVector::ZeroVector);
}

static void ReleaseAtCastKey(AActor* Caster, FVector LocalOffset, UPaperFlipbook* Art, UPaperFlipbook* Burst = nullptr)
{
    if (!IsValid(Caster)) return;
    auto* Battle = ReditusProjectilePrivate::Object(Caster, TEXT("battleController"));
    auto* Skill = Cast<AActor>(ReditusProjectilePrivate::Object(Battle, TEXT("currentSkill")));
    if (!IsValid(Skill) || ReditusProjectilePrivate::Object(Battle, TEXT("currentAttackingUnit")) != Caster) return;
    if (auto* Action = Skill->FindComponentByClass<UReditusTableProjectileAction>())
        Action->Release(Caster, LocalOffset, Art, Burst);
}

void UReditusProjectileLibrary::ReleasePartyFire(AActor* Caster, UPaperFlipbook* Flight, UPaperFlipbook* Burst)
{
    ReleaseAtCastKey(Caster, FVector::ZeroVector, Flight, Burst);
}

void UReditusProjectileLibrary::ReleaseWebbing(AActor* Caster, UPaperFlipbook* Silk)
{
    ReleaseAtCastKey(Caster, FVector::ZeroVector, Silk);
}

void UReditusProjectileLibrary::ReleaseTableProjectile(AActor* Caster, FVector LocalOffset)
{
    ReleaseAtCastKey(Caster, LocalOffset, nullptr);
}

void UReditusTableProjectileAction::Release(AActor* Caster, FVector Offset, UPaperFlipbook* Art, UPaperFlipbook* Burst)
{
    if (Finished || !WaitingForRelease || CastingUnit.Get() != Caster) return;
    // Ignore notifies belonging to a different cast on the same unit.
    if (bPartyFire != (Burst != nullptr)) return;
    WaitingForRelease = false;
    Elapsed = 0.f;
    if (bPartyFire) { LaunchPartyFire(Caster, Art, Burst); return; }
    if (!Target.IsValid()) { Finish(false); return; }
    if (bWebbing)
    {
        const auto* Sprite = Caster->FindComponentByClass<UPaperFlipbookComponent>();
        const FTransform Pose = Sprite ? Sprite->GetComponentTransform() : Caster->GetActorTransform();
        // The silk leaves the raised spinnerets on the cast key.
        WebOrigin = Pose.TransformPosition(FVector(-29, 0, 43));
        if (Art)
        {
            auto* Mesh = NewObject<UPaperFlipbookComponent>(GetOwner(), NAME_None, RF_Transient);
            Web = Mesh;
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCastShadow(false);
            Mesh->SetFlipbook(Art);
            Mesh->SetLooping(false);
            Mesh->Stop();
            Mesh->SetWorldRotation(Pose.GetRotation());
            Mesh->SetWorldLocation(WebOrigin);
            Mesh->RegisterComponent();
        }
        AdvanceWeb();
        return;
    }
    Launch(Caster, Offset);
}

void UReditusTableProjectileAction::LaunchPartyFire(AActor* Caster, UPaperFlipbook* Flight, UPaperFlipbook* Burst)
{
    using namespace ReditusProjectilePrivate;
    ResolveAreaTargets(GetOwner(), FireTargets);
    FireTargets.RemoveAll([](const TWeakObjectPtr<AActor>& Unit) { return !CanTakeAreaHit(Unit.Get()); });
    const auto* Sprite = Caster->FindComponentByClass<UPaperFlipbookComponent>();
    if (!Sprite || !Flight || !FireTargets.Num()) { Finish(false); return; }

    // The first open-hand drawing is relative to the centre of the battle sprite.
    const auto& Pose = Sprite->GetComponentTransform();
    FireOrigin = Pose.TransformPosition(FVector(2.f, 0.f, 58.f));
    for (const auto& Unit : FireTargets) FireLanding += Unit->GetActorLocation();
    FireLanding /= FireTargets.Num();
    FireBurst = Burst;
    const FName ID = UReditusProjectileLibrary::GetSkillProjectileID(GetOwner());
    Projectile = UReditusProjectileLibrary::SpawnTableProjectile(this, ID, FTransform(Pose.GetRotation(), FireOrigin), FireTargets[0].Get());
    if (!Projectile.IsValid()) { Finish(false); return; }

    Projectile->SetActorEnableCollision(false);
    // Only this action moves the bottle. Starting the single-target Blueprint
    // movement too would home in on one hero and trigger a second impact.
    const float Speed = Number(Projectile->GetClass(), Projectile.Get(), TEXT("speed"), 800.f);
    FireDuration = FMath::Clamp(FVector::Distance(FireOrigin, FireLanding) / FMath::Max(1.f, Speed), .45f, 1.6f);
    auto* Bottle = NewObject<UPaperFlipbookComponent>(Projectile.Get(), NAME_None, RF_Transient);
    Bottle->SetupAttachment(Projectile->GetRootComponent());
    Bottle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Bottle->SetCastShadow(false);
    Bottle->SetFlipbook(Flight);
    Bottle->RegisterComponent();
    Bottle->PlayFromStart();
}

void UReditusTableProjectileAction::AdvancePartyFire()
{
    using namespace ReditusProjectilePrivate;
    auto* Shot = Projectile.Get();
    if (!Shot || FireDuration <= 0.f) { Finish(false); return; }
    // The arc is driven here, so the old straight-flight overlap cannot time it.
    if (!bWarned && Elapsed < FireDuration && FireDuration - Elapsed <= UReditusATBComponent::BlockCueLead)
    {
        auto* Battle = Cast<AActor>(Object(GetOwner(), TEXT("battleController")));
        for (const auto& Defender : FireTargets) UReditusATBComponent::ShowBlockCue(Battle, Defender.Get());
        bWarned = true;
    }
    const float T = FMath::Min(1.f, Elapsed / FireDuration);
    FVector Position = FMath::Lerp(FireOrigin, FireLanding, T);
    Position.Z += 4.f * T * (1.f - T) * 132.f;
    Shot->SetActorLocation(Position);

    // Keep the art in front of the formation on the way down. Moving along
    // the view ray keeps its screen position and the actual hit point intact.
    FVector DrawOffset = FVector::ZeroVector;
    if (T > .6f)
    {
        if (auto* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0))
        {
            const FVector ToCamera = (Camera->GetCameraLocation() - Position).GetSafeNormal();
            float Depth = 0.f;
            for (const auto& Unit : FireTargets)
                if (Unit.IsValid())
                    Depth = FMath::Max(Depth, FVector::DotProduct(Unit->GetActorLocation() - FireLanding, ToCamera));
            DrawOffset = ToCamera * ((Depth + 32.f) * FMath::SmoothStep(.6f, .95f, T));
            if (auto* Bottle = Shot->FindComponentByClass<UPaperFlipbookComponent>())
                Bottle->SetWorldLocation(Position + DrawOffset);
        }
    }
    if (T < 1.f) return;

    Shot->SetActorHiddenInGame(true);
    if (auto* FX = Shot->FindComponentByClass<UReditusProjectilePresentationComponent>())
        FX->HandlePartyImpact(FireTargets);
    // A single break at the centre, with the row's fire effect at each hero.
    if (FireBurst)
    {
        const FVector Origin = FireLanding + DrawOffset + FVector(0.f, 0.f, 40.f);
        if (auto* Flash = GetWorld()->SpawnActor<APaperFlipbookActor>(Origin, Shot->GetActorRotation()))
        {
            auto* Book = Flash->GetRenderComponent();
            Book->SetMobility(EComponentMobility::Movable);
            Book->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Book->SetCastShadow(false);
            Book->SetFlipbook(FireBurst);
            Book->SetLooping(false);
            Book->PlayFromStart();
            Flash->SetLifeSpan(FMath::Max(.01f, FireBurst->GetTotalDuration()));
        }
    }
    if (auto* Pool = GetWorld()->SpawnActor<AReditusPartyFire>(FireLanding, FRotator::ZeroRotator))
        Pool->Spread(FireTargets);
    DealAreaDamage(GetOwner(), FireTargets, [this] {
        return !Finished && Object(Object(GetOwner(), TEXT("battleController")), TEXT("currentSkill")) == GetOwner();
    });
    Finish(false);
}

void UReditusTableProjectileAction::AdvanceWeb()
{
    constexpr float Flight = .84f;
    constexpr float Linger = .56f;
    const float T = FMath::Min(1.f, Elapsed / Flight);
    AActor* Victim = Target.Get();
    auto* Battle = ReditusProjectilePrivate::Object(GetOwner(), TEXT("battleController"));
    if (!Victim || ReditusProjectilePrivate::Object(Battle, TEXT("currentTargetUnit")) != Victim ||
        ReditusProjectilePrivate::Object(Battle, TEXT("currentSkill")) != GetOwner())
    {
        Finish(false);
        return;
    }
    if (auto* Mesh = Web.Get())
    {
        // Begin nearly vertical, spread above the victim, then drop the net.
        const FVector End = ReditusProjectilePrivate::HitLocation(Victim);
        const float Ease = T*T*(3.f - 2.f*T);
        FVector Position = FMath::Lerp(WebOrigin, End, Ease);
        // Keep the crest below the action banner in the standard side camera.
        Position.Z += 4.f * T * (1.f - T) * 102.f;
        if (auto* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0))
            Position += (Camera->GetCameraLocation() - Position).GetSafeNormal() * 28.f;
        Mesh->SetWorldLocation(Position);
        Mesh->SetWorldScale3D(FVector(1.f + 1.75f * FMath::SmoothStep(.4f, .92f, T)));
        Mesh->SetPlaybackPosition(Elapsed, false);
    }
    if (!bWebLanded && T >= 1.f)
    {
        bWebLanded = true;
        auto* Skills = LoadObject<UDataTable>(nullptr, ReditusProjectilePrivate::SkillPath);
        UReditusTableBuffLibrary::ApplySkillBuffRows(GetOwner(), Skills, Victim);
    }
    // This is a status action. Never enter the damage, evasion or parry paths.
    if (Elapsed >= Flight + Linger) Finish(false);
}

void UReditusTableProjectileAction::EndCast()
{
    if (CastingUnit.IsValid())
        if (auto* Ranged = FindFProperty<FBoolProperty>(CastingUnit->GetClass(), TEXT("RangedAttack")))
            Ranged->SetPropertyValue_InContainer(CastingUnit.Get(), false);
    CastingUnit.Reset();
}

void UReditusTableProjectileAction::Launch(AActor* Caster, FVector Offset)
{
    const FName ID = UReditusProjectileLibrary::GetSkillProjectileID(GetOwner());
    FTransform Transform(Caster->GetActorRotation(), Caster->GetActorLocation());
    if (UFunction* F = Caster->FindFunction(TEXT("GetProjectileSpawnTransform")))
    {
        FStructOnScope Args(F); Caster->ProcessEvent(F, Args.GetStructMemory());
        Transform = ReditusProjectilePrivate::Value(F, Args.GetStructMemory(), TEXT("projectileSpawnTransform"), Transform);
    }
    Transform.SetLocation(Transform.TransformPosition(Offset));
    const FVector Start = Transform.GetLocation();
    Projectile = UReditusProjectileLibrary::SpawnTableProjectile(this, ID, Transform, Target.Get());
    if (!Projectile.IsValid()) { UE_LOG(LogTemp, Warning, TEXT("Projectile row %s unavailable; no flight visual."), *ID.ToString()); Finish(!bTimedImpact); return; }
    // Timed shots use the timeline's OnProjectileHit delegate. Avoid a second
    // overlap warning (or a warning on a bystander) during this flight.
    if (bTimedImpact) Projectile->SetActorEnableCollision(false);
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
    EndCast();
    AActor* Skill = GetOwner();
    // Stop through the existing Blueprint function so its ProjectileSpawned flag is cleared.
    if (Projectile.IsValid()) ReditusProjectilePrivate::Call(Projectile.Get(), TEXT("DestroyProjectile"));
    // Remove the completed action before completion can synchronously queue another AMP use.
    DestroyComponent();
    if (ApplySkill) ReditusProjectilePrivate::Call(Skill, TEXT("SkillDealsDamage"));
    ReditusProjectilePrivate::Broadcast(Skill, TEXT("OnSkillUsed"));
}

void UReditusTableProjectileAction::Complete()
{
    if (Finished || !Target.IsValid()) { Finish(false); return; }
    if (!bTimedImpact) { Finish(true); return; }
    // Resolve the timed block at contact, before the Blueprint rolls damage and status.
    auto* Battle = ReditusProjectilePrivate::Object(GetOwner(), TEXT("battleController"));
    if (ReditusProjectilePrivate::Object(Battle, TEXT("currentTargetUnit")) != Target.Get()) { Finish(false); return; }
    ReditusProjectilePrivate::Call(Target.Get(), TEXT("Is Target Player Unit Defending"));
    Finish(true);
}

void UReditusTableProjectileAction::TickComponent(float Dt, ELevelTick Tick, FActorComponentTickFunction* Fn)
{
    Super::TickComponent(Dt, Tick, Fn);
    if (Finished) return;
    Elapsed += Dt;
    if (bPartyFire)
    {
        auto* Battle = ReditusProjectilePrivate::Object(GetOwner(), TEXT("battleController"));
        if (!FireCaster.IsValid() || ReditusProjectilePrivate::Object(Battle, TEXT("currentSkill")) != GetOwner() ||
            ReditusProjectilePrivate::Object(Battle, TEXT("currentAttackingUnit")) != FireCaster.Get())
        {
            // An interrupted turn must not complete another unit's action.
            DestroyComponent();
            return;
        }
    }
    if (!bPartyFire && !Target.IsValid()) Finish(false);
    else if (WaitingForRelease)
    {
        if (!CastingUnit.IsValid() || Elapsed > 2.f)
        {
            UE_LOG(LogTemp, Warning, TEXT("Table projectile skipped: no animation release for %s."), *GetNameSafe(GetOwner()));
            Finish(false);
        }
    }
    else
    {
        if (Elapsed >= .32f) EndCast();
        if (bPartyFire) { AdvancePartyFire(); return; }
        if (bWebbing) { AdvanceWeb(); return; }
        if (!Projectile.IsValid() || Elapsed >= FMath::Max(.1f, MaximumFlightSeconds)) { Finish(!bTimedImpact); return; }
    }
}

void UReditusTableProjectileAction::OnUnregister()
{
    EndCast();
    if (Web.IsValid()) Web->DestroyComponent();
    if (!Finished && Projectile.IsValid()) ReditusProjectilePrivate::Call(Projectile.Get(), TEXT("DestroyProjectile"));
    Super::OnUnregister();
}
