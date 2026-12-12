#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "../../ATB/ReditusATBComponent.h"
#include "../../ATB/ReditusFirstBattleRescue.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameStateBase.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "UObject/Script.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusBridgeRescueTest, "Reditus.Story.BridgeRescue.ThresholdAndActionHandoff",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FReditusBridgeRescueTest::RunTest(const FString& Parameters)
{
    UClass* ControllerClass = LoadClass<AActor>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleController.BP_BattleController_C"));
    UClass* EncounterClass = LoadClass<AActor>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_InteractionBattle.BP_InteractionBattle_C"));
    UClass* PlayerClass = LoadClass<AActor>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/PlayerUnits/BP_PlayerUnitBase.BP_PlayerUnitBase_C"));
    UClass* LegacyAugustusClass = LoadClass<AActor>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/PlayerUnits/BP_AugustusPlayerUnit.BP_AugustusPlayerUnit_C"));
    UClass* EnemyClass = LoadClass<AActor>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/EnemyUnits/BP_EnemyUnitBase.BP_EnemyUnitBase_C"));
    UClass* StateClass = LoadClass<AGameStateBase>(nullptr, TEXT("/Game/OverworldBlueprints/SaveAndPersistentData/MyGameState.MyGameState_C"));
    if (!TestTrue(TEXT("Actual bridge combat classes load"), ControllerClass && EncounterClass && PlayerClass && LegacyAugustusClass && EnemyClass && StateClass)) return false;
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("Isolated bridge test world"), World)) return false;
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
    FActorSpawnParameters Spawn; Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AActor* Controller = World->SpawnActor<AActor>(ControllerClass, FTransform::Identity, Spawn);
    AActor* Encounter = World->SpawnActor<AActor>(EncounterClass, FTransform::Identity, Spawn);
    AActor* Augustus = World->SpawnActor<AActor>(PlayerClass, FTransform::Identity, Spawn);
    AActor* LegacyAugustus = World->SpawnActor<AActor>(LegacyAugustusClass, FTransform::Identity, Spawn);
    AActor* Enemy = World->SpawnActor<AActor>(EnemyClass, FTransform::Identity, Spawn);
    auto* State = World->SpawnActor<AGameStateBase>(StateClass, FTransform::Identity, Spawn);
    if (!TestTrue(TEXT("Actual actors spawn"), Controller && Encounter && Augustus && LegacyAugustus && Enemy && State)) return false;
    World->SetGameState(State);
    FEditorScriptExecutionGuard AllowBlueprints;
    const auto Flag = [](UObject* Owner, FName Name, bool Value)
    {
        auto* Field = FindFProperty<FBoolProperty>(Owner->GetClass(), Name);
        if (Field) Field->SetPropertyValue_InContainer(Owner, Value);
        return Field != nullptr;
    };
    const auto Integer = [](UObject* Owner, FName Name, int32 Value)
    {
        auto* Field = FindFProperty<FIntProperty>(Owner->GetClass(), Name);
        if (Field) Field->SetPropertyValue_InContainer(Owner, Value);
        return Field != nullptr;
    };
    const auto ID = [](UObject* Owner, FName Value)
    {
        auto* Field = FindFProperty<FNameProperty>(Owner->GetClass(), TEXT("CharacterID"));
        if (Field) Field->SetPropertyValue_InContainer(Owner, Value);
        return Field != nullptr;
    };
    const auto Roster = [](UObject* Owner, TArray<AActor*> Values)
    {
        auto* Field = FindFProperty<FArrayProperty>(Owner->GetClass(), TEXT("playerUnits"));
        auto* Item = Field ? CastField<FObjectPropertyBase>(Field->Inner) : nullptr;
        if (!Item) return false;
        FScriptArrayHelper Array(Field, Field->ContainerPtrToValuePtr<void>(Owner)); Array.Resize(Values.Num());
        for (int32 Index = 0; Index < Values.Num(); ++Index) Item->SetObjectPropertyValue(Array.GetRawPtr(Index), Values[Index]);
        return true;
    };
    auto* BattleField = FindFProperty<FObjectPropertyBase>(ControllerClass, TEXT("currentBattle"));
    auto* Threshold = FindFProperty<FFloatProperty>(ControllerClass, TEXT("ReditusBridgeRescueHealthFraction"));
    auto* Event = FindFProperty<FMulticastDelegateProperty>(StateClass, TEXT("AugustusWounded"));
    if (!TestTrue(TEXT("Authored story gate, editable threshold and dispatcher"), BattleField && Threshold && Event)) return false;
    BattleField->SetObjectPropertyValue_InContainer(Controller, Encounter);
    Threshold->SetPropertyValue_InContainer(Controller, 0.5f);
    bool Setup = Flag(Controller, TEXT("FirstBattleCutscene"), true) && Flag(Controller, TEXT("isBattleOver"), false) &&
        ID(Augustus, TEXT("Augustus")) && Roster(Encounter, {Augustus});
    for (AActor* Unit : {Augustus, LegacyAugustus, Enemy})
        Setup = Integer(Unit, TEXT("currentHP"), 100) && Integer(Unit, TEXT("maxHP"), 100) && Setup;
    auto* Clock = NewObject<UReditusATBComponent>(Controller);
    Controller->AddInstanceComponent(Clock);
    Clock->RegisterComponent();
    ON_SCOPE_EXIT { Clock->StopATB(); };
    Clock->bReadLiveSpeed = false;
    Clock->Tuning.AmpTiming = EReditusATBAmpTiming::Disabled;
    Clock->Tuning.ClockMultiplier = 0.f;
    Setup = Clock->RegisterUnit(Augustus) && Setup;
    Clock->bRunning = true;
    if (!TestTrue(TEXT("Story fixture is ready"), Setup)) return false;
    Integer(Augustus, TEXT("currentHP"), 50);
    TestFalse(TEXT("Missing level listener does not stop combat"), ReditusFirstBattleRescue::TryBegin(*Clock));
    TestTrue(TEXT("Clock remains running without listener"), Clock->IsATBRunning());
    AActor* Notice = World->SpawnActor<AActor>();
    FScriptDelegate Listener; Listener.BindUFunction(Notice, TEXT("K2_DestroyActor")); Event->AddDelegate(Listener, State);
    Integer(Augustus, TEXT("currentHP"), 51);
    TestFalse(TEXT("51 percent is above the authored threshold"), ReditusFirstBattleRescue::TryBegin(*Clock));
    Integer(Augustus, TEXT("currentHP"), 50); ID(Augustus, TEXT("Caeser"));
    TestFalse(TEXT("Another character cannot trigger Augustus's rescue"), ReditusFirstBattleRescue::TryBegin(*Clock));
    ID(Augustus, TEXT("Augustus")); Roster(Encounter, {});
    TestFalse(TEXT("A registered actor outside this encounter's party is ignored"), ReditusFirstBattleRescue::TryBegin(*Clock));
    Roster(Encounter, {Augustus}); Integer(Augustus, TEXT("currentHP"), 0);
    TestFalse(TEXT("A dead actor does not trigger a new rescue"), ReditusFirstBattleRescue::TryBegin(*Clock));
    Integer(Augustus, TEXT("currentHP"), 50); Threshold->SetPropertyValue_InContainer(Controller, 0.4f);
    TestFalse(TEXT("Designer threshold override is respected"), ReditusFirstBattleRescue::TryBegin(*Clock));
    Threshold->SetPropertyValue_InContainer(Controller, 0.5f);
    TestTrue(TEXT("Exactly 50 percent dispatches the actual story delegate"), ReditusFirstBattleRescue::TryBegin(*Clock));
    TestTrue(TEXT("The bound story receiver was invoked"), !IsValid(Notice));
    TestFalse(TEXT("Clock stops for the authored rescue sequence"), Clock->IsATBRunning());
    auto* Armed = FindFProperty<FBoolProperty>(ControllerClass, TEXT("FirstBattleCutscene"));
    TestFalse(TEXT("One-shot flag is consumed before callbacks"), Armed->GetPropertyValue_InContainer(Controller));
    Clock->RegisterUnit(Augustus); Clock->bRunning = true;
    TestFalse(TEXT("Subsequent ticks cannot repeat the consumed rescue"), ReditusFirstBattleRescue::TryBegin(*Clock));

    Clock->StopATB(); Clock->Tuning.InitialGauge = 1.f;
    Integer(LegacyAugustus, TEXT("currentHP"), 50); Roster(Encounter, {LegacyAugustus});
    Flag(Controller, TEXT("FirstBattleCutscene"), true);
    Notice = World->SpawnActor<AActor>(); Listener.BindUFunction(Notice, TEXT("K2_DestroyActor")); Event->ClearDelegate(State); Event->AddDelegate(Listener, State);
    if (!TestTrue(TEXT("Legacy-class Augustus and enemy register"), Clock->RegisterUnit(LegacyAugustus) && Clock->RegisterUnit(Enemy))) return false;
    Clock->bRunning = true;
    Clock->Scheduler->Advance(0.0, ReditusATBCore::Settings());
    for (int32 Index = 0; Index < 2; ++Index)
    {
        const auto Work = Clock->Scheduler->Poll();
        if (!TestTrue(TEXT("Initial cycle is acknowledged"), Work.Kind == ReditusATBCore::WorkKind::CycleStart)) return false;
        Clock->Scheduler->CompleteStart(Work.Unit, Work.Cycle, true);
    }
    FReditusATBAction Attack; Attack.Unit = Enemy; Attack.Targets = {LegacyAugustus};
    int32 Token = INDEX_NONE;
    if (!TestTrue(TEXT("Enemy action commits"), Clock->SubmitAction(Attack, Token, 0.f))) return false;
    Clock->Scheduler->Advance(0.0, ReditusATBCore::Settings());
    const auto Work = Clock->Scheduler->Poll();
    if (!TestTrue(TEXT("Enemy owns the execution lane"), Work.Kind == ReditusATBCore::WorkKind::Action)) return false;
    Clock->PendingActions[Token].bExecutionDispatched = true;
    Clock->TickComponent(0.01f, LEVELTICK_All, nullptr);
    TestTrue(TEXT("Critical HP does not interrupt an executing enemy"), Clock->IsATBRunning() && IsValid(Notice));
    TestTrue(TEXT("Enemy action completes normally"), Clock->CompleteAction(Token));
    Clock->TickComponent(0.01f, LEVELTICK_All, nullptr);
    TestTrue(TEXT("End effects retain their lane before rescue"), Clock->IsATBRunning() && IsValid(Notice));
    TestTrue(TEXT("Enemy end effects acknowledge their exact cycle"), Clock->CompleteCycleEnd(Enemy, Work.Cycle));
    Clock->TickComponent(0.01f, LEVELTICK_All, nullptr);
    TestFalse(TEXT("First idle tick hands off to the rescue"), Clock->IsATBRunning());
    TestTrue(TEXT("Legacy-class Augustus also invokes the story listener"), !IsValid(Notice));
    TestEqual(TEXT("No action tokens remain under the cutscene"), Clock->PendingActions.Num(), 0);
    return true;
}

#endif
