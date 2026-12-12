#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../Data/ReditusProjectileLibrary.h"
#include "../../Overworld/ReditusQuicksandLibrary.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "UObject/UnrealType.h"

namespace ReditusProjectileQuicksandTestsPrivate
{
    const FProperty* Field(const UStruct* S, const TCHAR* Stem)
    {
        for (TFieldIterator<FProperty> It(S); It; ++It)
            if (It->GetName() == Stem || It->GetName().StartsWith(FString(Stem) + TEXT("_"))) return *It;
        return nullptr;
    }
    UWorld* Fixture()
    {
        auto* World = UWorld::CreateWorld(EWorldType::Game, false);
        GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
        // CreateWorld already initializes its settings and physics scene in UE 4.27.
        return World;
    }
    void Close(UWorld* World) { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusProjectileRowsTest, "Reditus.Projectiles.ExistingRowsAndMinimalSetup",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FReditusProjectileRowsTest::RunTest(const FString& Parameters)
{
    auto* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Projectiles.DT_Projectiles"));
    if (!TestNotNull(TEXT("Existing Blueprint projectile table loads"), Table)) return false;
    FReditusProjectileSettings Settings;
    TestFalse(TEXT("Missing row fails safely"), UReditusProjectileLibrary::ReadDefinition(Table, TEXT("Reditus_Missing_Test_Row"), Settings));
    TestFalse(TEXT("None keeps the legacy path"), UReditusProjectileLibrary::ReadDefinition(Table, NAME_None, Settings));
    if (!TestTrue(TEXT("Actual authored Cascade projectile row reads"), UReditusProjectileLibrary::ReadDefinition(Table, TEXT("BP_FireBallProjectile"), Settings))) return false;
    TestNotNull(TEXT("Authored legacy projectile class remains selected"), Settings.Class);
    TestNotNull(TEXT("Actual Cascade flight effect reads as a particle asset"), Settings.Flight);
    const uint8* Row = Table->FindRowUnchecked(TEXT("BP_FireBallProjectile"));
    const uint32 Before = FCrc::MemCrc32(Row, Table->GetRowStruct()->GetStructureSize());
    auto* World = ReditusProjectileQuicksandTestsPrivate::Fixture(); ON_SCOPE_EXIT { ReditusProjectileQuicksandTestsPrivate::Close(World); };
    FActorSpawnParameters Params; Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Target = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform(FVector(600, 0, 0)), Params);
    auto* Shot = UReditusProjectileLibrary::SpawnTableProjectile(World, TEXT("BP_FireBallProjectile"), FTransform::Identity, Target);
    if (!TestNotNull(TEXT("Table spawns its existing legacy Blueprint class"), Shot)) return false;
    TestEqual(TEXT("Legacy projectile identity is preserved"), Shot->GetClass(), Settings.Class);
    auto* Speed = FindFProperty<FFloatProperty>(Shot->GetClass(), TEXT("speed"));
    TestTrue(TEXT("Row speed overrides the Blueprint default"), Speed && FMath::IsNearlyEqual(Speed->GetPropertyValue_InContainer(Shot), Settings.Speed));
    TestNotNull(TEXT("Configured projectile owns its presentation"), Shot->FindComponentByClass<UReditusProjectilePresentationComponent>());
    TestEqual(TEXT("Spawning leaves the authored row untouched"), FCrc::MemCrc32(Row, Table->GetRowStruct()->GetStructureSize()), Before);

    auto* Minimal = NewObject<UDataTable>(); Minimal->RowStruct = const_cast<UScriptStruct*>(Table->GetRowStruct());
    Minimal->AddRow(TEXT("Minimal"), *reinterpret_cast<const FTableRowBase*>(Row));
    auto* MinimalRow = Minimal->FindRowUnchecked(TEXT("Minimal"));
    const auto* Class = CastField<FClassProperty>(ReditusProjectileQuicksandTestsPrivate::Field(Minimal->GetRowStruct(), TEXT("ProjectileClass")));
    if (!TestNotNull(TEXT("Existing row exposes class control"), Class)) return false;
    Class->SetObjectPropertyValue_InContainer(MinimalRow, nullptr);
    auto* Generic = UReditusProjectileLibrary::SpawnTableProjectile(World, TEXT("Minimal"), FTransform::Identity, Target, Minimal);
    TestNotNull(TEXT("A Cascade row needs no custom projectile class"), Generic);
    if (Generic) TestEqual(TEXT("Blank class uses the concrete data-driven Blueprint projectile"), Generic->GetClass()->GetPathName(),
        FString(TEXT("/Game/Reditus/Projectiles/BP_TableProjectile.BP_TableProjectile_C")));
    if (Generic) Generic->Destroy(); Shot->Destroy();
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusQuicksandContactTest, "Reditus.Quicksand.SafeSurfaceAndMarkerInventory",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FReditusQuicksandContactTest::RunTest(const FString& Parameters)
{
    auto* World = ReditusProjectileQuicksandTestsPrivate::Fixture(); ON_SCOPE_EXIT { ReditusProjectileQuicksandTestsPrivate::Close(World); };
    FActorSpawnParameters Params; Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto Box = [&](FVector Location, FVector Extent)
    {
        auto* A = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Params);
        auto* C = NewObject<UBoxComponent>(A); A->SetRootComponent(C); C->SetBoxExtent(Extent);
        C->SetCollisionProfileName(TEXT("BlockAll")); C->RegisterComponent(); A->SetActorLocation(Location); return A;
    };
    auto* Hazard = Box(FVector(0, 0, -10), FVector(500, 500, 10));
    auto* Safe = Box(FVector(0, 0, 30), FVector(100, 100, 10));
    auto* Player = World->SpawnActor<ACharacter>(ACharacter::StaticClass(), FTransform::Identity, Params);
    Player->GetCapsuleComponent()->SetCollisionObjectType(ECC_GameTraceChannel4);
    auto Feet = [&](FVector P) { Player->SetActorLocation(P + FVector(0, 0, Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight())); };
    Feet(FVector(200, 0, 0)); TestTrue(TEXT("Feet in the hazard trigger the existing defeat branch"), UReditusQuicksandLibrary::IsPlayerTouchingQuicksand(Hazard, Player));
    auto* SandCollision = Cast<UBoxComponent>(Hazard->GetRootComponent());
    SandCollision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Overlap);
    SandCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    SandCollision->SetCollisionResponseToChannel(ECC_GameTraceChannel4, ECR_Overlap);
    TestTrue(TEXT("Actual QuickSand overlap responses still detect the physical sand"), UReditusQuicksandLibrary::IsPlayerTouchingQuicksand(Hazard, Player));
    auto* PlatformCollision = Cast<UBoxComponent>(Safe->GetRootComponent());
    PlatformCollision->SetCollisionObjectType(ECC_GameTraceChannel1);
    PlatformCollision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
    auto* Decoration = Box(FVector(200, 0, 6), FVector(15, 15, 3));
    Cast<UBoxComponent>(Decoration->GetRootComponent())->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
    Cast<UBoxComponent>(Decoration->GetRootComponent())->SetCollisionResponseToChannel(ECC_GameTraceChannel4, ECR_Ignore);
    TestTrue(TEXT("A decorative mesh that cannot support the player does not make sand safe"), UReditusQuicksandLibrary::IsPlayerTouchingQuicksand(Hazard, Player));
    Decoration->Destroy();
    Feet(FVector(0, 0, 40)); TestFalse(TEXT("A solid custom-channel platform stays safe even when invisible to Visibility traces"), UReditusQuicksandLibrary::IsPlayerTouchingQuicksand(Hazard, Player));
    Feet(FVector(99, 0, 40)); TestFalse(TEXT("Safe route edge remains safe while the feet are supported"), UReditusQuicksandLibrary::IsPlayerTouchingQuicksand(Hazard, Player));
    Feet(FVector(200, 0, 200)); TestFalse(TEXT("Flying above sand does not count as entering sand"), UReditusQuicksandLibrary::IsPlayerTouchingQuicksand(Hazard, Player));
    Feet(FVector(200, 0, -30)); TestTrue(TEXT("A player already sunk below a thin surface is detected"), UReditusQuicksandLibrary::IsPlayerTouchingQuicksand(Hazard, Player));
    Safe->SetActorLocation(FVector(200, 0, 40));
    TestTrue(TEXT("An overhead platform does not rescue a player already buried in sand beneath it"), UReditusQuicksandLibrary::IsPlayerTouchingQuicksand(Hazard, Player));
    Feet(FVector(600, 0, 0)); TestFalse(TEXT("Outside the hazard stays safe"), UReditusQuicksandLibrary::IsPlayerTouchingQuicksand(Hazard, Player));

    auto* Class = LoadClass<AActor>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGPlayerController.BP_JRPGPlayerController_C"));
    if (!TestNotNull(TEXT("Actual waypoint inventory owner loads"), Class)) return false;
    auto* Controller = World->SpawnActor<AActor>(Class, FTransform::Identity, Params);
    auto* Inventory = FindFProperty<FMapProperty>(Class, TEXT("usableItems"));
    if (!TestTrue(TEXT("Actual inventory is keyed by item IDs"), Controller && Inventory && CastField<FNameProperty>(Inventory->KeyProp) && CastField<FIntProperty>(Inventory->ValueProp))) return false;
    FScriptMapHelper Items(Inventory, Inventory->ContainerPtrToValuePtr<void>(Controller));
    Items.EmptyValues(); FName ID(TEXT("WaypointItem")); int32 Count = 20; Items.AddPair(&ID, &Count);
    TestEqual(TEXT("Uses the existing authored twenty markers"), UReditusQuicksandLibrary::GetWaypointCount(Controller), 20);
    Count = 0; Items.AddPair(&ID, &Count); TestEqual(TEXT("Zero inventory cannot deploy"), UReditusQuicksandLibrary::GetWaypointCount(Controller), 0);
    Count = -2; Items.AddPair(&ID, &Count); TestEqual(TEXT("Corrupt negative stock cannot bypass the limit"), UReditusQuicksandLibrary::GetWaypointCount(Controller), 0);
    Safe->Destroy();
    return true;
}
#endif
