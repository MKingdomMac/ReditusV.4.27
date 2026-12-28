#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../UI/ReditusEscapeTypes.h"
#include "../../UI/ReditusBattleHUDPresenterComponent.h"
#include "../../UI/ReditusBattleHUDWidget.h"
#include "../../ATB/ReditusATBComponent.h"
#include "../../ReditusEnemyPhaseComponent.h"
#include "../../Data/ReditusEnemyRows.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "UObject/UnrealType.h"
#include "UObject/Script.h"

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
    auto* NPCClass=LoadClass<AActor>(nullptr,TEXT("/Game/OverworldBlueprints/NPCs/MovingEnemyNpc/EnemyNPC.EnemyNPC_C"));
    auto* Block=NPCClass ? FindFProperty<FBoolProperty>(NPCClass,TEXT("Can'tFleeFrom")) : nullptr;
    if (!TestTrue(TEXT("Can't Flee From is optional and per NPC"),Block && Block->HasAnyPropertyFlags(CPF_Edit)
        && !Block->HasAnyPropertyFlags(CPF_DisableEditOnInstance) && !Block->GetPropertyValue_InContainer(NPCClass->GetDefaultObject()))) return false;
    auto* Allow=FindFProperty<FBoolProperty>(EncounterClass,TEXT("CanPlayerFlee"));
    if (!TestNotNull(TEXT("Dynamic encounter carries the current NPC rule"),Allow)) return false;
    auto* HUD=Presenter->HUD;
    HUD->SetEscapePresenter(Presenter);
    HUD->bAutoFocusCommandPanel=false;
    if (!TestTrue(TEXT("Native HUD initializes"),HUD->Initialize())) return false;
    HUD->BuildLayout();
    FReditusBattleHUDUnit Ready;
    Ready.Unit=Player; Ready.HP=100.f; Ready.bCanAct=true; Ready.bReadyForCommands=true;
    Presenter->HUD->SetPartySnapshot({Ready});
    Presenter->HUD->SetCommandsEnabled(true);
    Allow->SetPropertyValue_InContainer(Encounter,false);
    const auto RunCommand=EReditusHUDCommand::Run;
    const FText Denied=NSLOCTEXT("ReditusHUD","RunBlocked","You can't flee from this battle.");
    TestFalse(TEXT("Locked Run cannot execute"),HUD->CanExecuteCommand(RunCommand));
    HUD->SetAlternateCommands(true);
    HUD->MoveCommandSelection(-1,0);
    if (!TestTrue(TEXT("Run stays selectable on the alternate panel"),HUD->Buttons.IsValidIndex(HUD->SelectedCommand)
        && HUD->Buttons[HUD->SelectedCommand].Command==RunCommand && HUD->Buttons[HUD->SelectedCommand].Button->GetIsEnabled())) return false;
    bool bRouted=false;
    HUD->CommandRouter.BindLambda([&bRouted](AActor*,EReditusHUDCommand){bRouted=true;return true;});
    const FText Earlier=FText::FromString(TEXT("Earlier battle notice"));
    HUD->ShowBattleNotice(Earlier,3.f);
    HUD->Buttons[HUD->SelectedCommand].Button->OnClicked.Broadcast();
    TestTrue(TEXT("Blocked click immediately shows the battle banner"),HUD->NoticeFrame->GetVisibility()==ESlateVisibility::HitTestInvisible
        && HUD->NoticeText->GetText().EqualTo(Denied));
    HUD->AdvanceBattleNotices(1.f);
    TestTrue(TEXT("Blocked command input is consumed"),HUD->RequestCommand(RunCommand));
    HUD->AdvanceBattleNotices(1.25f);
    TestTrue(TEXT("Retry extends the notice"),HUD->CurrentBattleNotice.EqualTo(Denied));
    HUD->AdvanceBattleNotices(1.f);
    TestTrue(TEXT("Earlier notice resumes without duplicate warnings"),HUD->CurrentBattleNotice.EqualTo(Earlier));
    HUD->AdvanceBattleNotices(3.1f);
    TestTrue(TEXT("Notice clears"),HUD->CurrentBattleNotice.IsEmpty());
    TestFalse(TEXT("Blocked Run never reaches a command handler"),bRouted);
    FReditusATBAction DeniedAction;
    TestFalse(TEXT("Denied Run queues no action"),Clock->GetPendingAction(Player,DeniedAction));
    TestTrue(TEXT("The character stays ready"),Clock->CanIssueCommands(Player));
    HUD->SetAlternateCommands(false);
    TestFalse(TEXT("Direct Run cannot bypass the NPC"),Presenter->StartEscapeAttempt(Player));
    TestFalse(TEXT("Legacy Run cannot bypass the NPC"),Presenter->ExecuteLegacyCommand(Player,EReditusHUDCommand::Run));
    TestFalse(TEXT("A denied attempt has no recovery penalty"),Presenter->IsEscapeInputLocked());
    TestTrue(TEXT("A denied attempt still allows Attack"),Presenter->HUD->CanExecuteCommand(EReditusHUDCommand::Attack));
    Allow->SetPropertyValue_InContainer(Encounter,true);
    TestTrue(TEXT("The next normal NPC on the same battle restores Run"),Presenter->HUD->CanExecuteCommand(EReditusHUDCommand::Run));
    TestTrue(TEXT("Normal Run reaches the command handler"),HUD->RequestCommand(RunCommand) && bRouted);
    HUD->CommandRouter.Unbind();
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusTrainingExitTest,"Reditus.Escape.CampTraining",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FReditusTrainingExitTest::RunTest(const FString& Parameters)
{
    UWorld* World=UWorld::CreateWorld(EWorldType::Game,false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
    auto Spawn=[World](const TCHAR* Path) -> AActor*
    {
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* Type=LoadClass<AActor>(nullptr,Path);
        return Type ? World->SpawnActor<AActor>(Type,FTransform::Identity,Params) : nullptr;
    };
    auto* Controller=Spawn(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleController.BP_BattleController_C"));
    auto* PC=Spawn(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGPlayerController.BP_JRPGPlayerController_C"));
    auto* Encounter=Spawn(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_InteractionBattle.BP_InteractionBattle_C"));
    auto* Player=Spawn(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/PlayerUnits/BP_PlayerUnitBase.BP_PlayerUnitBase_C"));
    auto* Dummy=Spawn(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/EnemyUnits/RediitCamp/BP_BattleDummy.BP_BattleDummy_C"));
    auto* Bucket=Spawn(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/EnemyUnits/RediitCamp/BP_BucketOfBolts.BP_BucketOfBolts_C"));
    if (!TestTrue(TEXT("Camp battle actors loaded"),Controller && PC && Encounter && Player && Dummy && Bucket)) return false;
    auto* PCField=FindFProperty<FObjectPropertyBase>(Controller->GetClass(),TEXT("jRPGPlayerController"));
    if (!TestTrue(TEXT("Battle controller accepts the camp player controller"),PCField && PC->IsA(PCField->PropertyClass))) return false;
    PCField->SetObjectPropertyValue_InContainer(Controller,PC);
    auto* Clock=Controller->FindComponentByClass<UReditusATBComponent>();
    auto* Presenter=Controller->FindComponentByClass<UReditusBattleHUDPresenterComponent>();
    auto* Roster=FindFProperty<FArrayProperty>(Encounter->GetClass(),TEXT("enemyUnits"));
    auto* Current=FindFProperty<FObjectPropertyBase>(Controller->GetClass(),TEXT("currentBattle"));
    auto* Owner=FindFProperty<FObjectPropertyBase>(Controller->GetClass(),TEXT("ATBCommandUnit"));
    auto* Over=FindFProperty<FBoolProperty>(Controller->GetClass(),TEXT("isBattleOver"));
    auto* Result=FindFProperty<FByteProperty>(Controller->GetClass(),TEXT("battleResult"));
    if (!TestTrue(TEXT("Camp encounter has the expected battle state"),Clock && Presenter && Roster &&
        CastField<FObjectPropertyBase>(Roster->Inner) && Current && Owner && Over && Result)) return false;
    // A shared scene must fall back to the designer's marks after a dummy fight.
    auto* Scene=Spawn(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleSceneActor.BP_BattleSceneActor_C"));
    if (!TestNotNull(TEXT("Shared battle scene"),Scene)) return false;
    Scene->Tags.AddUnique(TEXT("RC_HisHissness"));
    auto Slots=[Scene](FName Key) -> TArray<AActor*>&
    {
        return *FindFProperty<FArrayProperty>(Scene->GetClass(),Key)->ContainerPtrToValuePtr<TArray<AActor*>>(Scene);
    };
    auto* Camera=Cast<AActor>(FindFProperty<FObjectPropertyBase>(Scene->GetClass(),TEXT("staticCamera"))->GetObjectPropertyValue_InContainer(Scene));
    auto& Marks=Slots(TEXT("playerSpawnLocations"));
    auto& EnemyMarks=Slots(TEXT("enemySpawnLocations"));
    if (!TestTrue(TEXT("Scene provides its own camera and markers"),Camera && Marks.Num()==4 && EnemyMarks.Num()==4 && Marks[0] && EnemyMarks[0])) return false;
    const FTransform HeroMark=Marks[0]->GetActorTransform(),FoeMark=EnemyMarks[0]->GetActorTransform(),AuthoredCamera=Camera->GetActorTransform();
    auto Original=[&]()
    {
        return Marks[0]->GetActorTransform().Equals(HeroMark) && EnemyMarks[0]->GetActorTransform().Equals(FoeMark)
            && Camera->GetActorTransform().Equals(AuthoredCamera);
    };
    auto* Character=FindFProperty<FNameProperty>(Player->GetClass(),TEXT("CharacterID"));
    const FName Previous=Character->GetPropertyValue_InContainer(Player);
    Current->SetObjectPropertyValue_InContainer(Controller,Scene);
    Slots(TEXT("enemyUnits"))={Dummy};
    Slots(TEXT("playerUnits"))={Player};
    Character->SetPropertyValue_InContainer(Player,TEXT("Augustus"));
    Presenter->TrackLegacyEncounter(Scene);
    TestTrue(TEXT("Augustus keeps the editor setup"),Original());
    Presenter->ResetTrackedEncounter();
    Character->SetPropertyValue_InContainer(Player,TEXT("Caeser"));
    Presenter->TrackLegacyEncounter(Scene);
    TestFalse(TEXT("Caesar and the practice dummy use training framing"),Original());
    Presenter->ResetTrackedEncounter();
    TestTrue(TEXT("Leaving training restores the exact scene"),Original());
    Slots(TEXT("enemyUnits"))={Bucket};
    Presenter->TrackLegacyEncounter(Scene);
    TestTrue(TEXT("Caesar against another enemy keeps the scene"),Original());
    Presenter->ResetTrackedEncounter();
    Character->SetPropertyValue_InContainer(Player,Previous);
    Slots(TEXT("enemyUnits")).Reset();
    Slots(TEXT("playerUnits")).Reset();

    auto& Enemies=*Roster->ContainerPtrToValuePtr<TArray<AActor*>>(Encounter);
    Current->SetObjectPropertyValue_InContainer(Controller,Encounter);
    Owner->SetObjectPropertyValue_InContainer(Controller,Player);
    FindFProperty<FIntProperty>(Player->GetClass(),TEXT("currentHP"))->SetPropertyValue_InContainer(Player,100);
    Clock->Tuning.InitialGauge=1.f;
    if (!TestTrue(TEXT("Training player registered"),Clock->RegisterUnit(Player,20.f))) return false;
    Clock->bRunning=true;
    ON_SCOPE_EXIT { Clock->StopATB(); };
    Clock->Scheduler->Advance(0.0,ReditusATBCore::Settings());
    const auto Work=Clock->Scheduler->Poll();
    if (!TestTrue(TEXT("Player can act"),Work.Kind==ReditusATBCore::WorkKind::CycleStart)) return false;
    Clock->Scheduler->CompleteStart(Work.Unit,Work.Cycle,true);

    auto* HUD=NewObject<UReditusBattleHUDWidget>(Controller);
    Presenter->HUD=HUD;
    HUD->bAutoFocusCommandPanel=false;
    HUD->SetEscapePresenter(Presenter);
    if (!HUD->Initialize()) return false;
    HUD->BuildLayout();
    HUD->CommandRouter.BindUObject(Presenter,&UReditusBattleHUDPresenterComponent::HandleCommand);
    HUD->OnMenuEntryChosen.AddUniqueDynamic(Presenter,&UReditusBattleHUDPresenterComponent::HandleNativeMenuChosen);
    HUD->OnMenuCancelled.AddUniqueDynamic(Presenter,&UReditusBattleHUDPresenterComponent::HandleNativeMenuCancelled);
    FReditusBattleHUDUnit Ready;
    Ready.Unit=Player; Ready.HP=100.f; Ready.bCanAct=true; Ready.bReadyForCommands=true;
    HUD->SetPartySnapshot({Ready});
    HUD->SetCommandsEnabled(true);
    Enemies={Bucket};
    TestFalse(TEXT("Bucket of Bolts is not training"),Presenter->IsTrainingBattle());
    Enemies={Dummy,Bucket};
    TestFalse(TEXT("No training exit against a mixed group"),Presenter->IsTrainingBattle());
    Enemies={Dummy};
    HUD->SetAlternateCommands(true);
    HUD->MoveCommandSelection(-1,0);
    const auto Run=EReditusHUDCommand::Run;
    if (!TestTrue(TEXT("Training action replaces Run"),HUD->Buttons.IsValidIndex(HUD->SelectedCommand) &&
        HUD->Buttons[HUD->SelectedCommand].Command==Run &&
        HUD->Buttons[HUD->SelectedCommand].Label->GetText().ToString()==TEXT("END TRAINING"))) return false;
    HUD->Buttons[HUD->SelectedCommand].Button->OnClicked.Broadcast();
    if (!TestTrue(TEXT("Two choices, keep training selected"),HUD->IsNativeListOpen() && HUD->MenuEntries.Num()==2 &&
        HUD->SelectedMenuIndex==0 && HUD->MenuEntries[0].ID==TEXT("KeepTraining"))) return false;
    HUD->ChooseSelectedMenuEntry();
    TestTrue(TEXT("Keep training closes only the prompt"),!HUD->IsMenuOpen() && Clock->CanIssueCommands(Player) && !Over->GetPropertyValue_InContainer(Controller));
    if (!TestTrue(TEXT("Reopen training prompt for Back"),HUD->RequestCommand(Run) && HUD->IsNativeListOpen())) return false;
    HUD->CancelListMenu();
    TestTrue(TEXT("Back returns to a ready character"),!HUD->IsMenuOpen() && !Presenter->NativeMenuOwner && Clock->CanIssueCommands(Player));
    if (!TestTrue(TEXT("Prompt opens before encounter change"),HUD->RequestCommand(Run) && HUD->IsNativeListOpen())) return false;
    Enemies={Bucket};
    HUD->MoveMenuSelection(1,0);
    HUD->ChooseSelectedMenuEntry();
    TestFalse(TEXT("Stale confirmation cannot exit a new fight"),Over->GetPropertyValue_InContainer(Controller));
    Enemies={Dummy};
    if (!TestTrue(TEXT("Prompt reopens on dummy"),HUD->RequestCommand(Run) && HUD->IsNativeListOpen())) return false;
    HUD->MoveMenuSelection(1,0);
    if (!TestTrue(TEXT("Confirm selects End Training"),HUD->SelectedMenuIndex==1 && HUD->MenuEntries.IsValidIndex(1) &&
        HUD->MenuEntries[1].ID==TEXT("EndTraining"))) return false;
    FEditorScriptExecutionGuard Guard;
    HUD->ChooseSelectedMenuEntry();
    TestTrue(TEXT("Training concludes through the original non-victory result"),Over->GetPropertyValue_InContainer(Controller) &&
        Result->GetPropertyValue_InContainer(Controller)==2);
    FReditusATBAction Pending;
    TestFalse(TEXT("No escape action, minigame or recovery"),HUD->IsMenuOpen() || Presenter->IsEscapeInputLocked() || Clock->GetPendingAction(Player,Pending));
    return true;
}
#endif
