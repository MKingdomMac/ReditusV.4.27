#include "ReditusPartyFire.h"
#include "Components/SceneComponent.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleSystemComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    constexpr float SpreadSeconds = 0.55f;
    constexpr float BurnSeconds = 2.5f;
    constexpr float TailSeconds = 1.2f;
}

AReditusPartyFire::AReditusPartyFire()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Ground")));
    static ConstructorHelpers::FObjectFinder<UParticleSystem> Fire(
        TEXT("/Game/TurnBasedJRPGTemplate/Particles/P_Fire.P_Fire"));
    Flame = Fire.Object;
    InitialLifeSpan = SpreadSeconds + BurnSeconds + TailSeconds;
}

void AReditusPartyFire::Spread(const TArray<TWeakObjectPtr<AActor>>& Formation)
{
    if (!Flame || !Formation.Num()) { Destroy(); return; }
    Units = Formation;
    // Freeze the footprint at impact. A unit taking its next turn should leave the flames behind.
    const FVector Centre = GetActorLocation();
    auto AddSpot = [this](const FVector& Offset)
    {
        for (const FVector& Other : Spots)
            if (FVector::DistSquared2D(Other, Offset) < FMath::Square(35.f)) return;
        Spots.Add(Offset);
        Radius = FMath::Max(Radius, Offset.Size2D());
    };
    AddSpot(FVector::ZeroVector);
    for (const auto& Unit : Units)
    {
        if (!Unit.IsValid()) continue;
        const FVector End = Unit->GetActorLocation() - Centre;
        const int32 Steps = FMath::Clamp(FMath::CeilToInt(End.Size2D() / 72.f), 1, 5);
        for (int32 I = 1; I <= Steps; ++I) AddSpot(End * (float(I) / Steps));
        // A staggered second row gives the pool width even in a single-file formation.
        AddSpot(End + FVector(54.f, 18.f, 0.f));
        AddSpot(End - FVector(54.f, 18.f, 0.f));
    }
}

void AReditusPartyFire::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Units.ContainsByPredicate([](const TWeakObjectPtr<AActor>& Unit) { return Unit.IsValid(); }))
    {
        Destroy();
        return;
    }
    Age += DeltaSeconds;
    if (bCooling) return;
    if (Age >= SpreadSeconds + BurnSeconds)
    {
        bCooling = true;
        TInlineComponentArray<UParticleSystemComponent*> Flames(this);
        for (auto* FX : Flames) FX->DeactivateSystem();
        return; // Existing particles fade. The actor lifespan bounds the tail.
    }

    const float Reach = Radius * FMath::Min(1.f, Age / SpreadSeconds);
    for (int32 Index = Spots.Num() - 1; Index >= 0; --Index)
    {
        const FVector Spot = Spots[Index];
        if (Spot.Size2D() > Reach) continue;
        Spots.RemoveAtSwap(Index, 1, false);
        auto* FX = NewObject<UParticleSystemComponent>(this);
        FX->SetupAttachment(GetRootComponent());
        FX->SetRelativeLocation(Spot + FVector(0.f, 0.f, 3.f));
        FX->SetRelativeScale3D(FVector(.72f, .72f, .54f));
        FX->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        FX->SetCastShadow(false);
        FX->SetTemplate(Flame);
        FX->RegisterComponent();
    }
}

