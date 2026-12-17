#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "UObject/Script.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusBattleExperienceTest, "Reditus.Battle.Experience.FallenParty",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FReditusBattleExperienceTest::RunTest(const FString& Parameters)
{
    // Exercise the actual payout graph without running BeginPlay or loading a save.
    UClass* ControllerClass = LoadClass<AActor>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGPlayerController.BP_JRPGPlayerController_C"));
    UClass* UnitClass = LoadClass<AActor>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/PlayerUnits/BP_PlayerUnitBase.BP_PlayerUnitBase_C"));
    if (!TestTrue(TEXT("Battle payout classes load"), ControllerClass && UnitClass)) return false;
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("Test world"), World)) return false;
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
    FActorSpawnParameters Spawn;
    Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AActor* Controller = World->SpawnActor<AActor>(ControllerClass, FTransform::Identity, Spawn);
    if (!TestNotNull(TEXT("Controller"), Controller)) return false;

    UFunction* Award = Controller->FindFunction(TEXT("UpdatePlayerUnitsDataBattleOver"));
    if (!TestNotNull(TEXT("Battle payout"), Award)) return false;
    auto* Reward = FindFProperty<FIntProperty>(Award, TEXT("totalExp"));
    auto* Alive = FindFProperty<FArrayProperty>(Award, TEXT("aliveUnits"));
    auto* Dead = FindFProperty<FArrayProperty>(Award, TEXT("deadUnits"));
    auto* Unlocked = FindFProperty<FArrayProperty>(ControllerClass, TEXT("UnlockedPartyCharacterIDs"));
    auto* Active = FindFProperty<FArrayProperty>(ControllerClass, TEXT("ActivePartyCharacterIDs"));
    auto* Data = FindFProperty<FMapProperty>(ControllerClass, TEXT("PlayerUnitDataID"));
    auto* Record = Data ? CastField<FStructProperty>(Data->ValueProp) : nullptr;
    auto* ID = FindFProperty<FNameProperty>(UnitClass, TEXT("CharacterID"));
    auto* HP = FindFProperty<FIntProperty>(UnitClass, TEXT("currentHP"));
    if (!TestTrue(TEXT("Payout and roster fields"), Reward && Alive && CastField<FObjectProperty>(Alive->Inner)
        && Dead && CastField<FNameProperty>(Dead->Inner) && Unlocked && CastField<FNameProperty>(Unlocked->Inner)
        && Active && CastField<FNameProperty>(Active->Inner) && Record && CastField<FNameProperty>(Data->KeyProp)
        && ID && HP)) return false;
    FIntProperty* StoredHP = nullptr;
    FIntProperty* XP = nullptr;
    for (TFieldIterator<FIntProperty> It(Record->Struct); It; ++It)
    {
        if (It->GetName().StartsWith(TEXT("currentHP_"))) StoredHP = *It;
        if (It->GetName().StartsWith(TEXT("Exp_"))) XP = *It;
    }
    if (!TestTrue(TEXT("Stored HP and experience"), StoredHP && XP)) return false;

    const FName Survivor(TEXT("Survivor")), Fallen(TEXT("Fallen")), Down(TEXT("Down")), Absent(TEXT("Absent")), Reserve(TEXT("Reserve"));
    const FName ReserveKO(TEXT("ReserveKO")), Locked(TEXT("Locked")), SecondReserve(TEXT("HeremusRover"));
    auto& ActiveIDs = *Active->ContainerPtrToValuePtr<TArray<FName>>(Controller);
    auto& UnlockedIDs = *Unlocked->ContainerPtrToValuePtr<TArray<FName>>(Controller);
    ActiveIDs = {Survivor, Fallen, Down, Absent};
    UnlockedIDs = {Survivor, Fallen, Down, Absent, Reserve, ReserveKO, SecondReserve};
    FScriptMapHelper Roster(Data, Data->ContainerPtrToValuePtr<void>(Controller));
    for (FName Name : {Survivor, Fallen, Down, Absent, Reserve, ReserveKO, SecondReserve, Locked, FName()})
    {
        FStructOnScope Entry(Record->Struct);
        StoredHP->SetPropertyValue_InContainer(Entry.GetStructMemory(), (Name == Absent || Name == ReserveKO) ? 0 : 100);
        XP->SetPropertyValue_InContainer(Entry.GetStructMemory(), 120);
        Roster.AddPair(&Name, Entry.GetStructMemory());
    }
    auto MakeUnit = [&](FName Name, int32 Health)
    {
        AActor* Unit = World->SpawnActor<AActor>(UnitClass, FTransform::Identity, Spawn);
        if (Unit)
        {
            ID->SetPropertyValue_InContainer(Unit, Name);
            HP->SetPropertyValue_InContainer(Unit, Health);
        }
        return Unit;
    };
    AActor* Standing = MakeUnit(Survivor, 32);
    AActor* KnockedOut = MakeUnit(Down, 0);
    AActor* Revived = MakeUnit(Fallen, 3);
    if (!TestTrue(TEXT("Test party spawned"), Standing && KnockedOut && Revived)) return false;
    auto Payout = [&](TArray<AActor*> Units, TArray<FName> Defeated, int32 Amount = 25)
    {
        FStructOnScope Args(Award);
        Reward->SetPropertyValue_InContainer(Args.GetStructMemory(), Amount);
        *Alive->ContainerPtrToValuePtr<TArray<AActor*>>(Args.GetStructMemory()) = MoveTemp(Units);
        *Dead->ContainerPtrToValuePtr<TArray<FName>>(Args.GetStructMemory()) = MoveTemp(Defeated);
        FEditorScriptExecutionGuard AllowPayoutInTestWorld;
        Controller->ProcessEvent(Award, Args.GetStructMemory());
    };
    auto Read = [&](FName Name, FIntProperty* Field)
    {
        uint8* Value = Roster.FindValueFromHash(&Name);
        return Value ? Field->GetPropertyValue_InContainer(Value) : INDEX_NONE;
    };

    Payout({Standing, KnockedOut}, {Fallen});
    const int32 Gain = Read(Survivor, XP) - 120;
    AddInfo(FString::Printf(TEXT("25 XP payout. Active +%d, reserve +%d, reserve robot +%d, fallen +%d."),
        Gain, Read(Reserve, XP) - 120, Read(SecondReserve, XP) - 120, Read(Fallen, XP) - 120));
    TestEqual(TEXT("Living active character earns the full reward once"), Gain, 25);
    TestEqual(TEXT("Survivor HP synced"), Read(Survivor, StoredHP), 32);
    TestEqual(TEXT("Defeated HP synced"), Read(Fallen, StoredHP), 0);
    TestEqual(TEXT("Defeated character retains XP"), Read(Fallen, XP), 120);
    TestEqual(TEXT("Zero HP actor in battle array retains XP"), Read(Down, XP), 120);
    TestEqual(TEXT("Entered battle down and never spawned"), Read(Absent, XP), 120);
    TestEqual(TEXT("Reserve earns half, rounded down"), Read(Reserve, XP), 132);
    TestEqual(TEXT("Robot in reserve receives the same share"), Read(SecondReserve, XP), 132);
    TestEqual(TEXT("Fallen reserve earns nothing"), Read(ReserveKO, XP), 120);
    TestEqual(TEXT("Locked member earns nothing"), Read(Locked, XP), 120);

    Payout({Standing, Revived}, {});
    TestEqual(TEXT("Revival synced"), Read(Fallen, StoredHP), 3);
    TestEqual(TEXT("Revived before victory earns the same as a survivor"), Read(Fallen, XP), 120 + Gain);
    TestEqual(TEXT("Still down on next victory"), Read(Down, XP), 120);
    Payout({Standing, Revived}, {Fallen});
    TestEqual(TEXT("Dead list overrides a stale actor"), Read(Fallen, XP), 120 + Gain);
    TestEqual(TEXT("Three victories each paid exactly once"), Read(Survivor, XP), 195);
    TestEqual(TEXT("Reserve after three victories"), Read(Reserve, XP), 156);

    // A swapped-out actor may still be in the battle list. Pay using the final roster.
    AActor* Incoming = MakeUnit(Reserve, 12);
    if (!TestNotNull(TEXT("Incoming unit"), Incoming)) return false;
    ActiveIDs = {Reserve, Reserve, Down, NAME_None};
    UnlockedIDs.Append({Survivor, Reserve, SecondReserve, NAME_None});
    Payout({Standing, Standing, Incoming, Incoming}, {Fallen, Fallen}, 40);
    TestEqual(TEXT("New active earns 40 once"), Read(Reserve, XP), 196);
    TestEqual(TEXT("Outgoing member earns 20 once"), Read(Survivor, XP), 215);
    TestEqual(TEXT("Untouched robot reserve earns 20 once"), Read(SecondReserve, XP), 176);
    TestEqual(TEXT("Empty slot never earns XP"), Read(NAME_None, XP), 120);
    TestEqual(TEXT("Duplicate dead IDs never earn XP"), Read(Fallen, XP), 145);
    TestEqual(TEXT("KO stays down"), Read(ReserveKO, XP), 120);

    Payout({Incoming}, {}, 0);
    Payout({Incoming}, {}, -50);
    TestEqual(TEXT("No XP from zero or negative battle results"), Read(Reserve, XP), 196);
    TestEqual(TEXT("No reserve reward from zero or negative results"), Read(Survivor, XP), 215);
    Payout({Incoming}, {}, 1);
    TestEqual(TEXT("One XP is a single active point"), Read(Reserve, XP), 197);
    TestEqual(TEXT("No fabricated half points"), Read(SecondReserve, XP), 176);
    return true;
}

#endif
