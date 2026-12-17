#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "../../UI/ReditusPartyRosterView.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "UObject/Script.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusRobotCoreRewardTest, "Reditus.Battle.Rewards.RobotCores",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FReditusRobotCoreRewardTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("Test world"), World)) return false;
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
    auto Spawn = [&](const FString& Path) -> AActor*
    {
        const FString Package = TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/") + Path;
        UClass* Class = LoadClass<AActor>(nullptr, *(Package + TEXT(".") + FPaths::GetCleanFilename(Path) + TEXT("_C")));
        FActorSpawnParameters Options;
        Options.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        return Class ? World->SpawnActor<AActor>(Class, FTransform::Identity, Options) : nullptr;
    };
    AActor* Player = Spawn(TEXT("Controllers/BP_JRPGPlayerController"));
    AActor* Manager = Spawn(TEXT("Battle/BP_BattleController"));
    AActor* Battle = Spawn(TEXT("Battle/BP_InteractionBattle"));
    if (!TestTrue(TEXT("Battle fixtures"), Player && Manager && Battle)) return false;
    auto Set = [&](const TCHAR* Field, AActor* Actor)
    {
        auto* Property = FindFProperty<FObjectPropertyBase>(Manager->GetClass(), Field);
        if (!Property || !Actor->IsA(Property->PropertyClass)) return false;
        Property->SetObjectPropertyValue_InContainer(Manager, Actor);
        return true;
    };
    if (!TestTrue(TEXT("Battle references"), Set(TEXT("currentBattle"), Battle) && Set(TEXT("jRPGPlayerController"), Player))) return false;
    auto* Units = FindFProperty<FArrayProperty>(Battle->GetClass(), TEXT("playerUnits"));
    auto* Inventory = FindFProperty<FMapProperty>(Player->GetClass(), TEXT("usableItems"));
    auto* Rewards = FindFProperty<FMapProperty>(Battle->GetClass(), TEXT("usableItemDrops"));
    auto* Data = FindFProperty<FMapProperty>(Player->GetClass(), TEXT("PlayerUnitDataID"));
    auto* Record = Data ? CastField<FStructProperty>(Data->ValueProp) : nullptr;
    if (!TestTrue(TEXT("Roster and loot"), Units && Inventory && Rewards && Record)) return false;
    auto& Participants = *Units->ContainerPtrToValuePtr<TArray<AActor*>>(Battle);
    auto& Bag = *Inventory->ContainerPtrToValuePtr<TMap<FName,int32>>(Player);
    auto& Drops = *Rewards->ContainerPtrToValuePtr<TMap<FName,int32>>(Battle);
    FScriptMapHelper Roster(Data, Data->ContainerPtrToValuePtr<void>(Player));
    FIntProperty* Health = nullptr;
    FIntProperty* Experience = nullptr;
    for (TFieldIterator<FIntProperty> It(Record->Struct); It; ++It)
    {
        if (It->GetName().StartsWith(TEXT("currentHP_"))) Health = *It;
        if (It->GetName().StartsWith(TEXT("Exp_"))) Experience = *It;
    }
    if (!TestTrue(TEXT("Unit data"), Health && Experience)) return false;
    auto Add = [&](FName Name, int32 XP, int32 HP)
    {
        auto* Actor = Spawn(TEXT("Units/PlayerUnits/BP_PlayerUnitBase"));
        if (!Actor) return false;
        auto* ID = FindFProperty<FNameProperty>(Actor->GetClass(), TEXT("CharacterID"));
        auto* Life = FindFProperty<FIntProperty>(Actor->GetClass(), TEXT("currentHP"));
        if (!ID || !Life) return false;
        ID->SetPropertyValue_InContainer(Actor, Name);
        Life->SetPropertyValue_InContainer(Actor, HP);
        FStructOnScope Entry(Record->Struct);
        Health->SetPropertyValue_InContainer(Entry.GetStructMemory(), HP);
        Experience->SetPropertyValue_InContainer(Entry.GetStructMemory(), XP);
        Roster.AddPair(&Name, Entry.GetStructMemory());
        Participants.Add(Actor);
        return true;
    };
    FEditorScriptExecutionGuard AllowBlueprints;
    const FName Rover(TEXT("HeremusRover")), RoverCore(TEXT("HeremusRoverCore"));
    if (!TestTrue(TEXT("Mixed party"), Add(Rover, 60, 10) && Add(TEXT("Caeser"), 2800, 10)
        && Add(TEXT("Desmodus"), 2800, 0))) return false;
    UReditusPartyRosterView::AwardVictoryRobotCores(Manager);
    TestEqual(TEXT("Level two, fallen and human give nothing"), Drops.Num(), 0);
    Experience->SetPropertyValue_InContainer(Roster.FindValueFromHash(&Rover), 180);
    if (!TestTrue(TEXT("Two more qualifying robots"), Add(TEXT("HackedHarrier"), 2800, 10)
        && Add(TEXT("HeremusHarrier"), 2800, 10))) return false;
    AActor* First = Participants[0];
    Participants.Add(First); // duplicate participant must not duplicate its core
    Drops.Add(TEXT("Medkit"), 2);
    Bag.Add(RoverCore, 1);
    UReditusPartyRosterView::AwardVictoryRobotCores(Manager);
    TestEqual(TEXT("Three core gifts and pre-existing battle reward"), Drops.Num(), 4);
    TestEqual(TEXT("Existing reward preserved"), Drops.FindRef(TEXT("Medkit")), 2);
    TestEqual(TEXT("First robot earns a core at level three"), Bag.FindRef(RoverCore), 2);
    TestEqual(TEXT("Exactly one listed"), Drops.FindRef(RoverCore), 1);
    TestEqual(TEXT("Second gift"), Bag.FindRef(TEXT("HackedHarrierCore")), 1);
    TestEqual(TEXT("Third gift"), Bag.FindRef(TEXT("HeremusHarrierCore")), 1);
    TestTrue(TEXT("Core recorded on roster"), UReditusPartyRosterView::HasRobotGivenCore(Player, Rover));
    Drops.Reset();
    Bag.Remove(RoverCore);
    UReditusPartyRosterView::AwardVictoryRobotCores(Manager);
    TestEqual(TEXT("No repeat after installing a core"), Drops.Num(), 0);
    TestFalse(TEXT("No new copy in inventory"), Bag.Contains(RoverCore));
    Participants.Reset();
    if (!TestTrue(TEXT("Remaining robot types"), Add(TEXT("Desmodus"), 3000, 10) && Add(TEXT("BucketOfBolts"), 3000, 10))) return false;
    UReditusPartyRosterView::AwardVictoryRobotCores(Manager);
    TestEqual(TEXT("Desmodus uses authored spelling"), Bag.FindRef(TEXT("DesmodiusCore")), 1);
    TestEqual(TEXT("Bucket core"), Bag.FindRef(TEXT("BucketofBoltsCore")), 1);
    return true;
}
#endif
