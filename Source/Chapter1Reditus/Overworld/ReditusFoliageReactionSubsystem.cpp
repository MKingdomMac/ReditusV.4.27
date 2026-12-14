#include "ReditusFoliageReactionSubsystem.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "UObject/UnrealType.h"

void UReditusFoliageReactionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    if (GetWorld()->IsGameWorld())
    {
        FoliageParameters = LoadObject<UMaterialParameterCollection>(nullptr,
            TEXT("/Game/StaticMeshes/HeremusFoliage/MPC_PlayerFoliage.MPC_PlayerFoliage"), nullptr, LOAD_NoWarn);
    }
}

void UReditusFoliageReactionSubsystem::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (!FoliageParameters)
    {
        return;
    }

    auto* World = GetWorld();
    const auto* Player = World->GetFirstPlayerController();
    const auto* Pawn = Player && Player->IsLocalController() ? Player->GetPawn() : nullptr;
    const auto* ExplorePawn = Player ? FindFProperty<FObjectPropertyBase>(Player->GetClass(), TEXT("exploreCharacter")) : nullptr;
    const bool bExploring = IsValid(Pawn) && !Pawn->IsHidden()
        && ExplorePawn && ExplorePawn->GetObjectPropertyValue_InContainer(Player) == Pawn;
    const FVector Position = bExploring ? Pawn->GetActorLocation() : FVector::ZeroVector;
    const FLinearColor Contact(Position.X, Position.Y, Position.Z, bExploring ? 1.f : 0.f);
    if (!Contact.Equals(LastContact, .01f))
    {
        World->GetParameterCollectionInstance(FoliageParameters)->SetVectorParameterValue(TEXT("PlayerContact"), Contact);
        LastContact = Contact;
    }
}

TStatId UReditusFoliageReactionSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UReditusFoliageReactionSubsystem, STATGROUP_Tickables);
}
