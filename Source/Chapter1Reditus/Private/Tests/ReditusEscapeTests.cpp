#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../UI/ReditusEscapeTypes.h"
#include "../../UI/ReditusBattleHUDPresenterComponent.h"
#include "../../UI/ReditusBattleHUDWidget.h"
#include "../../ATB/ReditusATBComponent.h"
#include "../../ReditusEnemyPhaseComponent.h"
#include "../../Data/ReditusEnemyRows.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusEscapeRulesTest,"Reditus.Escape.TimingAndInputs",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FReditusEscapeRulesTest::RunTest(const FString& Parameters)
{
    FReditusEscapeSettings Settings;
    TestEqual(TEXT("Keyboard hold defaults to Space"),Settings.KeyboardHoldKey,EKeys::SpaceBar);
    TestEqual(TEXT("Controller hold defaults to bottom face"),Settings.GamepadHoldKey,EKeys::Gamepad_FaceButton_Bottom);
    for (int32 Index=0;Index<4;++Index)
    {
        FReditusEscapeChallenge Challenge;
        Challenge.Queue(Settings); Challenge.Begin(Index/3.f,static_cast<EReditusEscapeDirection>(Index));
        TestTrue(TEXT("Random zone fits inside bar"),Challenge.View.ZoneStart>=0.2f-KINDA_SMALL_NUMBER && Challenge.View.ZoneEnd<=1.f+KINDA_SMALL_NUMBER);
        const float Start=Challenge.View.ZoneStart, End=Challenge.View.ZoneEnd;
        Challenge.Release();
        TestTrue(TEXT("Release without a fresh hold cannot advance"),Challenge.View.Phase==EReditusEscapePhase::AwaitHold);
        Challenge.Press(); Challenge.Tick((Start+End)*0.5f*Settings.BarFillSeconds);
        Challenge.Release();
        TestTrue(TEXT("Release inside zone shows one direction"),Challenge.View.Phase==EReditusEscapePhase::Direction);
        TestEqual(TEXT("Zone never moves during an attempt"),Challenge.View.ZoneStart,Start);
        Challenge.Choose(static_cast<EReditusEscapeDirection>(Index));
        TestTrue(TEXT("Correct cardinal input wins"),Challenge.View.Phase==EReditusEscapePhase::Succeeded);
        Challenge.Tick(100.f); Challenge.Choose(static_cast<EReditusEscapeDirection>((Index+1)%4));
        TestTrue(TEXT("Resolved result cannot repeat or be changed"),Challenge.View.Phase==EReditusEscapePhase::Succeeded);
    }
    FReditusEscapeChallenge C;
    const auto Direction=[&]() { C.Queue(Settings); C.Begin(0.5f,EReditusEscapeDirection::Left); C.Press(); C.Tick((C.View.ZoneStart+C.View.ZoneEnd)*Settings.BarFillSeconds*0.5f); C.Release(); };
    C.Queue(Settings); C.Begin(0.f,EReditusEscapeDirection::Up); C.Press(); C.Release();
    TestTrue(TEXT("Early release fails"),C.View.Phase==EReditusEscapePhase::Failed);
    C.Queue(Settings); C.Begin(1.f,EReditusEscapeDirection::Up); C.Press(); C.Tick(Settings.BarFillSeconds);
    TestTrue(TEXT("Holding through end fails"),C.View.Phase==EReditusEscapePhase::Failed);
    C.Queue(Settings); C.Begin(1.f,EReditusEscapeDirection::Up); C.Tick(Settings.HoldStartTimeoutSeconds);
    TestTrue(TEXT("Never starting the hold times out"),C.View.Phase==EReditusEscapePhase::Failed);
    Direction(); C.Choose(EReditusEscapeDirection::Right);
    TestTrue(TEXT("Wrong direction fails"),C.View.Phase==EReditusEscapePhase::Failed);
    Direction(); C.Tick(Settings.DirectionResponseSeconds);
    TestTrue(TEXT("Missed direction fails"),C.View.Phase==EReditusEscapePhase::Failed);
    Settings.SuccessZonePercent=80.f; Settings.MinimumZoneStartPercent=99.f; Settings.MaximumZoneStartPercent=-1.f;
    C.Queue(Settings); C.Begin(1.f,EReditusEscapeDirection::Up);
    TestTrue(TEXT("Invalid editor ranges are clamped to a usable zone"),C.View.ZoneStart>=0.f && C.View.ZoneEnd<=1.f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusEscapeIntegrationTest,"Reditus.Escape.ActionHandoffAndRecovery",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FReditusEscapeIntegrationTest::RunTest(const FString& Parameters)
{
    UClass* ControllerClass=LoadClass<AActor>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleController.BP_BattleController_C"));
    UClass* PlayerClass=LoadClass<AActor>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/PlayerUnits/BP_PlayerUnitBase.BP_PlayerUnitBase_C"));
    UClass* EnemyClass=LoadClass<AActor>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/EnemyUnits/BP_EnemyUnitBase.BP_EnemyUnitBase_C"));
    if (!TestTrue(TEXT("Real combat classes load"),ControllerClass && PlayerClass && EnemyClass)) return false;
    UWorld* World=UWorld::CreateWorld(EWorldType::Game,false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
    FActorSpawnParameters Spawn; Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AActor* Controller=World->SpawnActor<AActor>(ControllerClass,FTransform::Identity,Spawn);
    AActor* Player=World->SpawnActor<AActor>(PlayerClass,FTransform::Identity,Spawn);
    AActor* Ally=World->SpawnActor<AActor>(PlayerClass,FTransform::Identity,Spawn);
    AActor* Enemy=World->SpawnActor<AActor>(EnemyClass,FTransform::Identity,Spawn);
    if (!TestTrue(TEXT("Transient units spawn"),Controller && Player && Ally && Enemy)) return false;
    auto* Clock=Controller->FindComponentByClass<UReditusATBComponent>();
    auto* Presenter=Controller->FindComponentByClass<UReditusBattleHUDPresenterComponent>();
    if (!TestTrue(TEXT("Real controller owns ATB and HUD components"),Clock && Presenter)) return false;
    TestEqual(TEXT("Escape presenter ticks every game frame"),Presenter->PrimaryComponentTick.TickInterval,0.f);
    const auto Flag=[](AActor* Unit,const TCHAR* Name,bool Value)
    {
        auto* Field=FindFProperty<FBoolProperty>(Unit->GetClass(),Name);
        if (Field) Field->SetPropertyValue_InContainer(Unit,Value);
        return Field && Field->GetPropertyValue_InContainer(Unit);
    };
    Clock->Tuning.InitialGauge=1.f; Clock->Tuning.AmpTiming=EReditusATBAmpTiming::Disabled; Clock->bReadLiveSpeed=false;
    for (AActor* Unit:{Player,Ally,Enemy})
    {
        FindFProperty<FIntProperty>(Unit->GetClass(),TEXT("currentHP"))->SetPropertyValue_InContainer(Unit,100);
        Flag(Unit,TEXT("Is Confused"),false);
        if (!TestTrue(TEXT("Register actual combatants"),Clock->RegisterUnit(Unit,20.f))) return false;
    }
    Clock->bRunning=true;
    ON_SCOPE_EXIT { Clock->StopATB(); };
    ReditusATBCore::Settings CoreSettings;
    Clock->Scheduler->Advance(0.0,CoreSettings);
    for (int32 Index=0;Index<3;++Index)
    {
        auto Work=Clock->Scheduler->Poll();
        if (!TestTrue(TEXT("Ready fixture"),Work.Kind==ReditusATBCore::WorkKind::CycleStart)) return false;
        Clock->Scheduler->CompleteStart(Work.Unit,Work.Cycle,true);
    }
    TestFalse(TEXT("Ready menus do not occupy the action lane"),Clock->IsActionLaneBusy());
    auto* Phases=Enemy->FindComponentByClass<UReditusEnemyPhaseComponent>();
    if (!TestNotNull(TEXT("Enemy phase component"),Phases)) return false;
    FReditusEnemyDefinition Definition;FReditusEnemyPhase Phase;
    Phase.Trigger=EReditusEnemyPhaseTrigger::Custom;Phase.PhaseID=TEXT("Charge");Phase.SpecialSkill=ReditusEnemyRows::MakeSkillHandle(TEXT("Fire3"));Phase.SpecialSkillDelayTurns=1;
    Definition.Phases={Phase};Phases->InitializeFromEnemyDefinition(Definition);Phases->TriggerCustomPhase(TEXT("Charge"));Phases->NotifyTurnStarted(1);
    FindFProperty<FIntProperty>(Enemy->GetClass(),TEXT("currentMP"))->SetPropertyValue_InContainer(Enemy,9999);
    FReditusATBAction EnemyAction; EnemyAction.Unit=Enemy; EnemyAction.Targets={Player};EnemyAction.Kind=EReditusATBActionKind::Skill;EnemyAction.ActionID=TEXT("Fire3");
    int32 EnemyToken=INDEX_NONE; TestTrue(TEXT("Enemy action submitted first"),Clock->SubmitAction(EnemyAction,EnemyToken,0.f));
    TestTrue(TEXT("An eligible enemy action blocks starting Run before dispatch"),Clock->IsActionLaneBusy());
    auto Work=Clock->Scheduler->Poll();
    TestEqual(TEXT("Enemy owns first execution"),Work.Action,EnemyToken);
    TestTrue(TEXT("An executing enemy blocks starting Run"),Clock->IsActionLaneBusy());
    TestTrue(TEXT("Special charge retained while queued"),Phases->IsSpecialSkillReady());
    Clock->DispatchActionWhenReady(EnemyToken,0.0);
    TestFalse(TEXT("Central action dispatch consumes matching charge"),Phases->IsSpecialSkillReady());
    UClass* EncounterClass=LoadClass<AActor>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_InteractionBattle.BP_InteractionBattle_C"));
    if (!TestNotNull(TEXT("Real flee encounter class loads"),EncounterClass)) return false;
    AActor* Encounter=World->SpawnActor<AActor>(EncounterClass,FTransform::Identity,Spawn);
    auto* BattleField=FindFProperty<FObjectPropertyBase>(Controller->GetClass(),TEXT("currentBattle"));
    if (!TestTrue(TEXT("Controller has its real encounter field"),Encounter && BattleField)) return false;
    BattleField->SetObjectPropertyValue_InContainer(Controller,Encounter);
    Presenter->HUD=NewObject<UReditusBattleHUDWidget>(Controller);
    TestTrue(TEXT("Busy Run is handled as a notice"),Presenter->StartEscapeAttempt(Player));
    TestFalse(TEXT("Busy Run leaves reactions and commands unlocked"),Presenter->IsEscapeInputLocked());
    TestTrue(TEXT("Busy Run keeps the command owner ready"),Clock->GetUnitState(Player).Phase==EReditusATBPhase::Ready);
    FReditusATBAction NoRun;
    TestFalse(TEXT("Busy Run commits no action token"),Clock->GetPendingAction(Player,NoRun));
    TestEqual(TEXT("Busy Run explains when to retry"),Presenter->LastRouteStatus,FString(TEXT("Wait for the current action to finish before running.")));
    FReditusATBAction Run; Run.Unit=Player; Run.Kind=EReditusATBActionKind::Custom; Run.ActionID=TEXT("Reditus.RunEscape");
    int32 RunToken=INDEX_NONE; TestTrue(TEXT("Run queues while enemy executes"),Clock->SubmitAction(Run,RunToken,0.f));
    TestFalse(TEXT("Queued Run cannot pause an unfinished enemy attack"),Clock->HoldEscapeChallenge(RunToken));
    Clock->CompleteAction(EnemyToken); Clock->CompleteCycleEnd(Enemy,Clock->GetUnitState(Enemy).CycleToken);
    Work=Clock->Scheduler->Poll(); TestEqual(TEXT("Run takes lane after enemy completion"),Work.Action,RunToken);
    TestTrue(TEXT("Only executing Run can hold clock"),Clock->HoldEscapeChallenge(RunToken));
    Clock->bPaused=true; Clock->ReleaseEscapeChallenge(RunToken); TestTrue(TEXT("Release preserves external pause"),Clock->IsBattleClockPaused());
    Clock->bPaused=false;
    FReditusATBAction AllyAction; AllyAction.Unit=Ally; AllyAction.Targets={Enemy};
    int32 AllyToken=INDEX_NONE; TestTrue(TEXT("Already committed ally intent retained"),Clock->SubmitAction(AllyAction,AllyToken,0.f));
    for (const TCHAR* Name:{TEXT("IsDefending"),TEXT("Blocked"),TEXT("Blocked Notify"),TEXT("ParryNotified")}) Flag(Ally,Name,true);
    Clock->BeginEscapeRecovery(10.f);
    TestTrue(TEXT("Failure completes Run token"),Clock->CompleteAction(RunToken));
    TestFalse(TEXT("Duplicate Run callback cannot complete another action"),Clock->CompleteAction(RunToken));
    const int32 Cycle=Clock->GetUnitState(Player).CycleToken;
    TestTrue(TEXT("Runner reaches normal CycleEnd instead of stuck Executing"),Clock->GetUnitState(Player).Phase==EReditusATBPhase::CycleEnd);
    TestTrue(TEXT("Normal cycle completion starts next runner cycle"),Clock->CompleteCycleEnd(Player,Cycle));
    TestTrue(TEXT("Runner refills after failure"),Clock->GetUnitState(Player).Phase==EReditusATBPhase::Filling);
    TestFalse(TEXT("Recovery rejects manual commands"),Clock->CanIssueCommands(Ally));
    TestTrue(TEXT("Recovery pauses queued ally preparation"),Clock->GetUnitState(Ally).bPreparationPaused);
    for (const TCHAR* Name:{TEXT("IsDefending"),TEXT("Blocked"),TEXT("Blocked Notify"),TEXT("ParryNotified")})
        TestFalse(FString::Printf(TEXT("Recovery clears %s"),Name),FindFProperty<FBoolProperty>(Ally->GetClass(),Name)->GetPropertyValue_InContainer(Ally));
    Clock->AdvanceEscapeRecovery(9.9);
    TestTrue(TEXT("Party still locked before ten battle seconds"),Clock->IsPlayerEscapeLocked(Player));
    TestTrue(TEXT("Enemy gauge fills during party recovery"),Clock->GetUnitState(Enemy).Gauge>0.9f);
    TestEqual(TEXT("Party gauge remains held"),Clock->GetUnitState(Player).Gauge,0.f);
    Clock->AdvanceEscapeRecovery(0.2);
    TestFalse(TEXT("Recovery ends at exact boundary"),Clock->IsPlayerEscapeLocked(Player));
    TestTrue(TEXT("Only unheld part of expiry frame fills player gauge"),Clock->GetUnitState(Player).Gauge>0.f && Clock->GetUnitState(Player).Gauge<0.03f);
    FReditusATBAction Kept; TestTrue(TEXT("Ally action keeps its original token"),Clock->GetPendingAction(Ally,Kept) && Kept.ActionToken==AllyToken);
    TestFalse(TEXT("Ally preparation resumes"),Clock->GetUnitState(Ally).bPreparationPaused);

    // Public input bridge uses fresh presses and analog edges; duplicate stick key events cannot win.
    Presenter->EscapeChallenge.Queue(FReditusEscapeSettings()); Presenter->EscapeChallenge.Begin(0.5f,EReditusEscapeDirection::Left);
    Presenter->HandleEscapeButton(EKeys::A,true,false);
    Presenter->HandleEscapeButton(EKeys::SpaceBar,true,false);
    Presenter->EscapeChallenge.Tick(1.1f);
    Presenter->HandleEscapeButton(EKeys::SpaceBar,false,false);
    TestTrue(TEXT("Space release enters directional phase"),Presenter->GetEscapeView().Phase==EReditusEscapePhase::Direction);
    Presenter->HandleEscapeButton(EKeys::A,true,true);
    TestTrue(TEXT("Held keyboard direction cannot auto-complete"),Presenter->GetEscapeView().Phase==EReditusEscapePhase::Direction);
    Presenter->HandleEscapeButton(EKeys::A,false,false); Presenter->HandleEscapeButton(EKeys::A,true,false);
    TestTrue(TEXT("Fresh WASD press succeeds"),Presenter->GetEscapeView().Phase==EReditusEscapePhase::Succeeded);
    Presenter->EscapeChallenge.Queue(FReditusEscapeSettings()); Presenter->EscapeChallenge.Begin(0.5f,EReditusEscapeDirection::Up);
    Presenter->HandleEscapeAxis(EKeys::Gamepad_LeftY,0.9f);
    Presenter->HandleEscapeButton(EKeys::Gamepad_FaceButton_Bottom,true,false); Presenter->EscapeChallenge.Tick(1.1f);
    Presenter->HandleEscapeButton(EKeys::Gamepad_FaceButton_Bottom,false,false);
    Presenter->HandleEscapeButton(EKeys::Gamepad_LeftStick_Up,true,false); Presenter->HandleEscapeAxis(EKeys::Gamepad_LeftY,0.95f);
    TestTrue(TEXT("Held stick and duplicate digital event do not win"),Presenter->GetEscapeView().Phase==EReditusEscapePhase::Direction);
    Presenter->HandleEscapeAxis(EKeys::Gamepad_LeftY,0.f); Presenter->HandleEscapeAxis(EKeys::Gamepad_LeftY,0.9f);
    TestTrue(TEXT("Fresh left-stick flick succeeds"),Presenter->GetEscapeView().Phase==EReditusEscapePhase::Succeeded);
    Clock->BeginEscapeRecovery(10.f); Clock->StopATB();
    TestEqual(TEXT("Battle exit clears recovery"),Clock->GetEscapeRecoveryRemaining(),0.f);
    TestFalse(TEXT("Battle exit releases challenge hold"),Clock->IsBattleClockPaused());
    return true;
}
#endif
