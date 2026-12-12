#include "ReditusQuicksandLibrary.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/UnrealType.h"

int32 UReditusQuicksandLibrary::GetWaypointCount(AActor* Controller)
{
    const auto* Map = IsValid(Controller) ? FindFProperty<FMapProperty>(Controller->GetClass(), TEXT("usableItems")) : nullptr;
    const auto* Key = Map ? CastField<FNameProperty>(Map->KeyProp) : nullptr;
    const auto* Count = Map ? CastField<FIntProperty>(Map->ValueProp) : nullptr;
    if (!Key || !Count) return 0;
    FScriptMapHelper Items(Map, Map->ContainerPtrToValuePtr<void>(Controller));
    const FName ID(TEXT("WaypointItem"));
    const int32 Index = Items.FindMapIndexWithKey(&ID);
    return Index == INDEX_NONE ? 0 : FMath::Max(0, Count->GetPropertyValue(Items.GetValuePtr(Index)));
}

int32 UReditusQuicksandLibrary::SpawnMissingWaypointDevices(AActor* Controller)
{
    if (!IsValid(Controller) || !Controller->GetWorld()) return 0;
    const auto* Array = FindFProperty<FArrayProperty>(Controller->GetClass(), TEXT("WaypointSpawns"));
    const auto* Entry = Array ? CastField<FStructProperty>(Array->Inner) : nullptr;
    if (!Entry || Entry->Struct != TBaseStructure<FTransform>::Get()) return 0;
    UClass* Device = LoadClass<AActor>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Interactables/BP_WaypointDevice.BP_WaypointDevice_C"));
    if (!Device) return 0;
    TArray<AActor*> Existing; UGameplayStatics::GetAllActorsOfClass(Controller, Device, Existing);
    FScriptArrayHelper Transforms(Array, Array->ContainerPtrToValuePtr<void>(Controller));
    int32 Added = 0;
    for (int32 I = 0; I < Transforms.Num(); ++I)
    {
        const auto& Transform = *reinterpret_cast<const FTransform*>(Transforms.GetRawPtr(I));
        if (!Transform.IsValid()) continue;
        bool Found = false;
        for (auto* Actor : Existing)
            if (IsValid(Actor) && Actor->GetActorLocation().Equals(Transform.GetLocation(), 1.f)) { Found = true; break; }
        if (Found) continue;
        FActorSpawnParameters Params; Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        if (auto* Actor = Controller->GetWorld()->SpawnActor<AActor>(Device, Transform, Params)) { Existing.Add(Actor); ++Added; }
    }
    return Added;
}

bool UReditusQuicksandLibrary::IsPlayerTouchingQuicksand(AActor* Surface, ACharacter* Player, float ContactDistance)
{
    if (!IsValid(Surface) || !Surface->GetWorld()) return false;
    if (auto* Current = UGameplayStatics::GetPlayerCharacter(Surface, 0)) Player = Current;
    if (!IsValid(Player) || Player->GetWorld() != Surface->GetWorld() || Player->IsActorBeingDestroyed()) return false;
    const float HalfHeight = Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const FVector Feet = Player->GetActorLocation() - FVector(0, 0, HalfHeight);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ReditusQuicksandContact), false, Player);
    // Ignore party followers and roaming pawns; test the surface that actually supports the player.
    TArray<AActor*> Pawns; UGameplayStatics::GetAllActorsOfClass(Player, APawn::StaticClass(), Pawns);
    Query.AddIgnoredActors(Pawns);
    // QuickSand's Landscape overlaps Visibility and PlayerPawn. Object queries still
    // find that physical surface; channel traces would discard the overlapping sand.
    const FCollisionObjectQueryParams Surfaces(FCollisionObjectQueryParams::AllObjects);
    const float Reach = FMath::Clamp(ContactDistance, 1.f, 100.f);
    auto FindSupport = [&](FVector Start, FVector End, bool& Found, bool AcceptSafeSupport)
    {
        FCollisionQueryParams Trace = Query;
        for (int32 I = 0; I < 32; ++I)
        {
            FHitResult Hit;
            if (!Player->GetWorld()->LineTraceSingleByObjectType(Hit, Start, End, Surfaces, Trace)) break;
            if (Hit.GetActor() == Surface) { Found = true; return true; }
            const auto* Component = Hit.GetComponent();
            if (!Component) break;
            if (AcceptSafeSupport && Component->GetCollisionResponseToChannel(Player->GetCapsuleComponent()->GetCollisionObjectType()) == ECR_Block &&
                Player->GetCharacterMovement()->IsWalkable(Hit)) { Found = true; return false; }
            Trace.AddIgnoredComponent(Component);
        }
        Found = false; return false;
    };
    bool Found = false;
    const bool Sand = FindSupport(Feet + FVector(0, 0, Reach), Feet - FVector(0, 0, Reach), Found, true);
    if (Found) return Sand;
    // Recover a player already below the thin landscape surface, without treating an overhead
    // walkway as support for a player standing on the quicksand beneath it.
    return FindSupport(Feet + FVector(0, 0, 128.f), Feet + FVector(0, 0, Reach), Found, false);
}
