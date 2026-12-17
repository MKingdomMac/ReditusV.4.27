#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "../../ATB/ReditusATBComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "UObject/UnrealType.h"
#include "UObject/Script.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusATBConfusionTest,"Reditus.ATB.Confusion.ControlAndActions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FReditusATBConfusionTest::RunTest(const FString& Parameters)
{
    // An isolated, unplayed world uses the actual Blueprint selectors without
    // touching the open level, party save, animation lane or player inventory.
    UClass* ControllerClass=LoadClass<AActor>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleController.BP_BattleController_C"));
    UClass* BattleClass=LoadClass<AActor>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_InteractionBattle.BP_InteractionBattle_C"));
    UClass* PlayerClass=LoadClass<AActor>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/PlayerUnits/BP_PlayerUnitBase.BP_PlayerUnitBase_C"));
    UClass* EnemyClass=LoadClass<AActor>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/EnemyUnits/BP_EnemyUnitBase.BP_EnemyUnitBase_C"));
    if (!TestTrue(TEXT("Actual legacy combat classes load"),ControllerClass && BattleClass && PlayerClass && EnemyClass)) return false;
    UWorld* World=UWorld::CreateWorld(EWorldType::Game,false);
    if (!TestNotNull(TEXT("Isolated combat test world"),World)) return false;
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
    FActorSpawnParameters Spawn;
    Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AActor* Controller=World->SpawnActor<AActor>(ControllerClass,FTransform::Identity,Spawn);
    AActor* Battle=World->SpawnActor<AActor>(BattleClass,FTransform::Identity,Spawn);
    AActor* Subject=World->SpawnActor<AActor>(PlayerClass,FTransform::Identity,Spawn);
    AActor* Ally=World->SpawnActor<AActor>(PlayerClass,FTransform::Identity,Spawn);
    AActor* Enemy=World->SpawnActor<AActor>(EnemyClass,FTransform::Identity,Spawn);
    if (!TestTrue(TEXT("Transient combatants spawn"),Controller && Battle && Subject && Ally && Enemy)) return false;
    const auto Object=[](UObject* Owner,const TCHAR* Name,UObject* Value)
    {
        auto* Field=FindFProperty<FObjectPropertyBase>(Owner->GetClass(),Name);
        if (Field) Field->SetObjectPropertyValue_InContainer(Owner,Value);
        return Field!=nullptr;
    };
    const auto Number=[](UObject* Owner,const TCHAR* Name,int32 Value)
    {
        auto* Field=FindFProperty<FIntProperty>(Owner->GetClass(),Name);
        if (Field) Field->SetPropertyValue_InContainer(Owner,Value);
        return Field!=nullptr;
    };
    const auto Flag=[](UObject* Owner,const TCHAR* Name,bool Value)
    {
        auto* Field=FindFProperty<FBoolProperty>(Owner->GetClass(),Name);
        if (Field) Field->SetPropertyValue_InContainer(Owner,Value);
        return Field!=nullptr;
    };
    const auto Actors=[](UObject* Owner,const TCHAR* Name,TArray<AActor*> Values)
    {
        auto* Field=FindFProperty<FArrayProperty>(Owner->GetClass(),Name);
        auto* Item=Field ? CastField<FObjectPropertyBase>(Field->Inner) : nullptr;
        if (!Item) return false;
        FScriptArrayHelper Array(Field,Field->ContainerPtrToValuePtr<void>(Owner));
        Array.Resize(Values.Num());
        for (int32 Index=0; Index<Values.Num(); ++Index) Item->SetObjectPropertyValue(Array.GetRawPtr(Index),Values[Index]);
        return true;
    };
    bool Setup=Object(Controller,TEXT("currentBattle"),Battle) && Actors(Battle,TEXT("playerUnits"),{Subject,Ally}) &&
        Actors(Battle,TEXT("enemyUnits"),{Enemy});
    for (AActor* Unit:{Subject,Ally,Enemy})
        Setup=Object(Unit,TEXT("battleController"),Controller) && Number(Unit,TEXT("currentHP"),100) &&
            Number(Unit,TEXT("maxHP"),100) && Number(Unit,TEXT("currentMP"),20) && Flag(Unit,TEXT("Is Confused"),false) && Setup;
    auto* Skills=FindFProperty<FArrayProperty>(Subject->GetClass(),TEXT("availableBattleSkills"));
    auto* SkillName=Skills ? CastField<FNameProperty>(Skills->Inner) : nullptr;
    if (!TestTrue(TEXT("Real selector fixture properties"),Setup && SkillName)) return false;
    FScriptArrayHelper Available(Skills,Skills->ContainerPtrToValuePtr<void>(Subject));
    Available.Resize(1);
    SkillName->SetPropertyValue(Available.GetRawPtr(0),TEXT("DoubleHit"));

    UReditusATBComponent* Clock=NewObject<UReditusATBComponent>(Controller);
    ON_SCOPE_EXIT { Clock->StopATB(); };
    Clock->Tuning.InitialGauge=1.f;
    Clock->Tuning.AmpTiming=EReditusATBAmpTiming::Disabled;
    Clock->bReadLiveSpeed=false;
    for (AActor* Unit:{Subject,Ally,Enemy}) Setup=Clock->RegisterUnit(Unit,20.f) && Setup;
    if (!TestTrue(TEXT("Combatants registered"),Setup)) return false;
    // Actor::ProcessEvent suppresses Blueprint calls in an unplayed world.
    // Allow just this isolated editor test to execute the authored selectors.
    FEditorScriptExecutionGuard AllowBlueprints;
    // Resolve start callbacks directly so no animation/UI handlers are needed.
    Clock->bRunning=true;
    ReditusATBCore::Settings Settings;
    Clock->Scheduler->Advance(0.0,Settings);
    for (int32 Index=0; Index<3; ++Index)
    {
        const auto Work=Clock->Scheduler->Poll();
        if (!TestTrue(TEXT("Initial cycle start"),Work.Kind==ReditusATBCore::WorkKind::CycleStart)) return false;
        Clock->Scheduler->CompleteStart(Work.Unit,Work.Cycle,true);
    }
    TestTrue(TEXT("Healthy player accepts manual commands"),Clock->CanIssueCommands(Subject));
    FReditusATBAction Manual;
    Manual.Unit=Subject; Manual.Targets={Enemy};
    int32 ManualToken=INDEX_NONE;
    TestTrue(TEXT("Manual choice can prepare before Confusion"),Clock->SubmitAction(Manual,ManualToken,1.f));
    Flag(Subject,TEXT("Is Confused"),true);
    TestFalse(TEXT("Confusion blocks input before the next tick"),Clock->CanIssueCommands(Subject));
    int32 Rejected=INDEX_NONE;
    TestFalse(TEXT("Direct manual submission is also rejected"),Clock->SubmitAction(Manual,Rejected));
    Clock->SynchronizeLegacyConfusion();
    FReditusATBAction Automatic;
    if (!TestTrue(TEXT("Confusion replaces pending manual choice automatically"),Clock->GetPendingAction(Subject,Automatic))) return false;
    TestTrue(TEXT("Replaced action gets a different token"),Automatic.ActionToken!=ManualToken);
    TestEqual(TEXT("Automatic command context"),Automatic.TargetMode,FName(TEXT("Confusion")));
    TestEqual(TEXT("Affordable authored skill selected"),Automatic.ActionID,FName(TEXT("DoubleHit")));
    TestTrue(TEXT("Automatic skill retains legacy class"),Automatic.Kind==EReditusATBActionKind::Skill && Automatic.LegacyClass!=nullptr);
    TestEqual(TEXT("Queuing spends no MP"),FindFProperty<FIntProperty>(Subject->GetClass(),TEXT("currentMP"))->GetPropertyValue_InContainer(Subject),20);
    Clock->SynchronizeLegacyConfusion();
    FReditusATBAction Again;
    Clock->GetPendingAction(Subject,Again);
    TestEqual(TEXT("Following ticks do not duplicate actions"),Again.ActionToken,Automatic.ActionToken);
    // Howl can select Salt Shot without ever opening the equipment-aware HUD.
    auto* Animation=FindFProperty<FByteProperty>(Subject->GetClass(),TEXT("AttackAnimation"));
    if (!TestTrue(TEXT("Salt Shot eligibility fields"),Animation && Flag(Subject,TEXT("IsRangedUnit"),true))) return false;
    Animation->SetPropertyValue_InContainer(Subject,0);
    FReditusATBAction Salt=Automatic;
    Salt.ActionID=TEXT("SaltBulletSkill");
    Salt.LegacyClass=nullptr;
    TestTrue(TEXT("Confusion permits Salt Shot with a rifle"),Clock->RevalidateActionTargets(Salt) &&
        Salt.Kind==EReditusATBActionKind::Skill && Salt.LegacyClass!=nullptr);
    Flag(Subject,TEXT("IsRangedUnit"),false);
    TestTrue(TEXT("Without a rifle Confusion uses an attack before Blueprint dispatch"),Clock->RevalidateActionTargets(Salt) &&
        Salt.Kind==EReditusATBActionKind::Attack && Salt.ActionID.IsNone() && !Salt.LegacyClass);
    TestEqual(TEXT("Fallback preserves MP"),FindFProperty<FIntProperty>(Subject->GetClass(),TEXT("currentMP"))->GetPropertyValue_InContainer(Subject),20);
    Number(Subject,TEXT("currentMP"),0);
    TestTrue(TEXT("Pending automatic target revalidates"),Clock->RevalidateActionTargets(Automatic));
    TestTrue(TEXT("Lost MP falls back to ordinary attack"),Automatic.Kind==EReditusATBActionKind::Attack && Automatic.ActionID.IsNone() && !Automatic.LegacyClass);

    bool SawAlly=false,SawEnemy=false;
    for (int32 Index=0; Index<128; ++Index)
    {
        AActor* Target=Clock->ChooseConfusedTarget(Subject);
        SawAlly|=Target==Ally;
        SawEnemy|=Target==Enemy;
    }
    TestTrue(TEXT("Blueprint Confusion targeting reaches teammates"),SawAlly);
    TestTrue(TEXT("Blueprint Confusion targeting reaches enemies"),SawEnemy);
    Flag(Subject,TEXT("Is Confused"),false);
    Clock->SynchronizeLegacyConfusion();
    TestTrue(TEXT("Cure restores manual readiness"),Clock->CanIssueCommands(Subject));
    TestFalse(TEXT("Cure clears unexecuted automatic command"),Clock->GetPendingAction(Subject,Again));

    TestTrue(TEXT("Healthy player can choose again"),Clock->SubmitAction(Manual,ManualToken,0.f));
    const auto Running=Clock->Scheduler->Poll();
    if (!TestTrue(TEXT("Manual action enters execution lane"),Running.Kind==ReditusATBCore::WorkKind::Action)) return false;
    Clock->PendingActions.FindChecked(ManualToken).bExecutionDispatched=true;
    Flag(Subject,TEXT("Is Confused"),true);
    Clock->SynchronizeLegacyConfusion();
    TestTrue(TEXT("An in-flight action keeps its completion token"),Clock->GetPendingAction(Subject,Again) && Again.ActionToken==ManualToken);
    TestFalse(TEXT("Confused actor cannot take manual control during execution"),Clock->CanIssueCommands(Subject));
    TestTrue(TEXT("In-flight action finishes through existing callback"),Clock->CompleteAction(ManualToken));
    TestFalse(TEXT("Duplicate finish callback cannot complete twice"),Clock->CompleteAction(ManualToken));
    TestTrue(TEXT("Cycle ends normally"),Clock->CompleteCycleEnd(Subject,Running.Cycle));
    Clock->Scheduler->Advance(10.0,Settings);
    const auto Next=Clock->Scheduler->Poll();
    if (!TestTrue(TEXT("Next Confusion cycle starts"),Next.Kind==ReditusATBCore::WorkKind::CycleStart)) return false;
    TestTrue(TEXT("Next cycle start completes"),Clock->CompleteCycleStart(Subject,Next.Cycle,true));
    TestTrue(TEXT("No-MP Confusion automatically queues an attack"),Clock->GetPendingAction(Subject,Again) && Again.Kind==EReditusATBActionKind::Attack);
    return true;
}

#endif
