#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../ATB/ReditusBanditFinale.h"
#include "../../Overworld/ReditusFelnisScene.h"
#include "../../Overworld/ReditusChapterEnd.h"
#include "../../Overworld/ReditusHeremusReadthrough.h"
#include "../../ReditusEnemyPhaseComponent.h"
#include "../../Data/ReditusEnemyDefinition.h"
#include "../../Data/ReditusEnemyRows.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/DataTable.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "UObject/Script.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusHeremusReadingTest,"Reditus.Chapter.HeremusReading",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::CommandletContext | EAutomationTestFlags::EngineFilter)
bool FReditusHeremusReadingTest::RunTest(const FString&)
{
    ReditusReadthrough::FScene Story;
    if(!TestTrue(TEXT("Chapter loads"),Story.Load()))return false;
    Story.Back();
    TestEqual(TEXT("Start clamp"),Story.Index,0);
    Story.Next();
    Story.Back();
    TestEqual(TEXT("Back to first cue"),Story.Index,0);
    TSet<FString> Shots;
    int32 Wounded=INDEX_NONE,Arrived=INDEX_NONE,Directive=INDEX_NONE,Finish=0;
    while(const auto* Page=Story.Current())
    {
        Shots.Add(Page->Shot);
        TestTrue(TEXT("Two readable lines"),!Page->First.IsEmpty() && Page->First.Len()<=50 && Page->Second.Len()<=50);
        if(Page->Speaker==TEXT("Caesar") && Page->First.Contains(TEXT("I'm hit")))Wounded=Story.Index;
        if(Page->Speaker==TEXT("Neo V") && Arrived<0)Arrived=Story.Index;
        if(Page->Speaker==TEXT("Heremus A.I.") && Directive<0)Directive=Story.Index;
        if(Story.Next())++Finish;
    }
    TestEqual(TEXT("Five shots, no staging notes"),Shots.Num(),5);
    TestTrue(TEXT("Caesar, Neo V, then Guardian"),Wounded>=0 && Arrived>Wounded && Directive>Arrived);
    TestTrue(TEXT("Single finish"),Finish==1 && !Story.Next());
    TestFalse(TEXT("Malformed lines rejected"),Story.Parse({TEXT("## Shot"),TEXT("**Unnamed")}));
    TestNull(TEXT("No stale dialogue after failed load"),Story.Current());
    return !HasAnyErrors();
}
#endif

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusFelnisTest, "Reditus.Chapter.Quicksand",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::CommandletContext | EAutomationTestFlags::EngineFilter)
bool FReditusFelnisTest::RunTest(const FString&)
{
    using namespace ReditusRescue;
    for(int Rate:{30,60,120})
    {
        FRescueScene Game;
        const float Dt=1.f/Rate;
        TestNull(TEXT("Starts directly in the minigame"),Game.Current());
        for(int i=0;i<Rate/2;++i)Game.AdvanceTime(Dt,-1);
        TestFalse(TEXT("Cast is not completion"),Game.Confirm());
        for(int i=0;i<Rate*6;++i)
        {
            if(Game.Tension>.64f)Game.bHeld=false;
            if(Game.Tension<.34f)Game.Confirm();
            Game.AdvanceTime(Dt,0);
        }
        TestTrue(TEXT("Neo V is safe"),Game.State==Stage::Safe);
        TestNull(TEXT("No automatic closing dialogue"),Game.Current());
        TestTrue(TEXT("Exactly one success"),Game.Confirm() && !Game.Confirm());
    }
    for (int Rate : {30,60,120})
    {
        FRescueScene Line;
        Line.bShowDialogue=true;
        TestNotNull(TEXT("Opening scene is present"),Line.Current());
        Line.AdvanceTime(35.f,-1);
        TestTrue(TEXT("No countdown during dialogue"),Line.Remaining==24.f && Line.Aim==.5f);
        if(Rate==60)
        {
            for(int i=0;i<9;++i) TestFalse(TEXT("Intro never completes the rescue"),Line.Confirm());
        }
        else TestFalse(TEXT("Skip leads to gameplay"),Line.Confirm(true));
        TestTrue(TEXT("Ready to aim"),!Line.Current() && Line.State==Stage::Aim);
        TestFalse(TEXT("Skip cannot cast or rescue"),Line.Confirm(true));
        TestTrue(TEXT("No stray cast"),Line.State==Stage::Aim);
        const float Dt=1.f/float(Rate);
        const float First=Line.Target();
        for(int i=0;i<Rate*3;++i) Line.Step(Dt,0);
        TestTrue(TEXT("Switches pools"), Line.Target()>First+.5f);
        Line.Press();
        for(int i=0;i<Rate;++i)Line.Step(Dt,0);
        TestTrue(TEXT("Miss can recast"),Line.State==Stage::Aim);
        for(int i=0;i<Rate*24;++i)Line.Step(Dt,0);
        TestTrue(TEXT("Time runs out"),Line.State==Stage::Retry);
        Line.Press();
        for(int i=0;i<Rate/2;++i)Line.Step(Dt,-1);
        Line.Press();
        for(int i=0;i<Rate*3;++i)Line.Step(Dt,0);
        TestTrue(TEXT("Overtension slips"),Line.State==Stage::Retry);
        Line.Press();
        for(int i=0;i<Rate/2;++i)Line.Step(Dt,-1);
        Line.Press();
        for(int i=0;i<Rate*6;++i)
        {
            if(Line.Tension>.64f)Line.bHeld=false;
            if(Line.Tension<.34f)Line.Press();
            Line.Step(Dt,0);
        }
        TestTrue(TEXT("Alternating tension rescues Felnis"),Line.State==Stage::Safe);
        TestNotNull(TEXT("Success opens conversation"),Line.Current());
        if(Rate==60)
        {
            for(int i=0;i<19;++i)TestFalse(TEXT("Still talking"),Line.Confirm());
            TestTrue(TEXT("Farewell finishes rescue"),Line.Confirm());
        }
        else TestTrue(TEXT("Skipping outro keeps rescue"),Line.Confirm(true));
        TestFalse(TEXT("Only one finish"),Line.Confirm());
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusWaypointTest,"Reditus.Chapter.WaypointGate",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::CommandletContext | EAutomationTestFlags::EngineFilter)
bool FReditusWaypointTest::RunTest(const FString&)
{
    UWorld* W=UWorld::CreateWorld(EWorldType::Game,false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(W);
    ON_SCOPE_EXIT {W->DestroyWorld(false);GEngine->DestroyWorldContext(W);};
    UClass* Class=LoadClass<AActor>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGPlayerController.BP_JRPGPlayerController_C"));
    if(!TestNotNull(TEXT("Controller class"),Class))return false;
    AActor* PC=W->SpawnActor<AActor>(Class,FTransform::Identity);
    if(!TestNotNull(TEXT("Test controller"),PC))return false;
    auto* Prop=FindFProperty<FMapProperty>(Class,TEXT("StoryBasedBools"));
    if(!TestNotNull(TEXT("Live puzzle flags"),Prop))return false;
    auto* Byte=CastField<FByteProperty>(Prop->KeyProp);
    if(!TestTrue(TEXT("Story enum"),Byte && Byte->Enum && CastField<FBoolProperty>(Prop->ValueProp)))return false;
    int64 Key=Byte->Enum->GetValueByNameString(TEXT("NewEnumerator4"));
    if(!TestTrue(TEXT("Key exists"),Key>=0 && Key<=255))return false;
    TestEqual(TEXT("Same flag used by QuickSand"),Byte->Enum->GetDisplayNameTextByValue(Key).ToString(),FString("WaypointSet"));
    FScriptMapHelper Flags(Prop,Prop->ContainerPtrToValuePtr<void>(PC));
    Flags.EmptyValues();
    TestFalse(TEXT("No early rescue"),AReditusFelnisRescue::HasSetWaypoints(PC));
    uint8 Id=uint8(Key);
    for(bool Value:{false,true,false})
    {
        Flags.AddPair(&Id,&Value);
        TestEqual(TEXT("Tracks the actual waypoint state"),AReditusFelnisRescue::HasSetWaypoints(PC),Value);
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusClassAffinityTest,"Reditus.Chapter.EnemyClassAffinities",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::CommandletContext | EAutomationTestFlags::EngineFilter)
bool FReditusClassAffinityTest::RunTest(const FString&)
{
    auto* Table=LoadObject<UDataTable>(nullptr,*ReditusEnemyRows::CatalogPath(TEXT("DT_Enemies")));
    auto* Native=FindFProperty<FMapProperty>(FReditusEnemyDefinition::StaticStruct(),TEXT("ElementAffinity"));
    if (!TestTrue(TEXT("Enemy catalog and native affinity map"),Table && Native)) return false;
    UWorld* World=UWorld::CreateWorld(EWorldType::Game,false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    ON_SCOPE_EXIT {World->DestroyWorld(false);GEngine->DestroyWorldContext(World);};
    auto* Clock=NewObject<UReditusATBComponent>(World->SpawnActor<AActor>());
    Clock->bReadLiveSpeed=false;
    ON_SCOPE_EXIT {Clock->StopATB();};
    int32 Checked=0;
    for (const FName ID : Table->GetRowNames())
    {
        const auto* Row=Table->FindRow<FReditusEnemyDefinition>(ID,TEXT("EnemyClassAffinities"));
        if (!Row || Row->LegacyEnemyActorClass.IsNull() || !Row->ElementAffinity.Num()) continue;
        const FString Name=ID.ToString();
        UClass* Class=Row->LegacyEnemyActorClass.TryLoadClass<AActor>();
        if (!TestNotNull(*Name,Class)) continue;
        FActorSpawnParameters Spawn;
        Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* Unit=World->SpawnActor<AActor>(Class,FTransform::Identity,Spawn);
        auto* Map=FindFProperty<FMapProperty>(Class,TEXT("Element Affinity"));
        auto* HP=FindFProperty<FIntProperty>(Class,TEXT("currentHP"));
        if (!TestTrue(*Name,Unit && HP && Map && Native->SameType(Map))) continue;
        HP->SetPropertyValue_InContainer(Unit,100);
        // Force a class-only spawn with no inherited defaults to mask a missed copy.
        if (auto* Key=FindFProperty<FNameProperty>(Class,TEXT("EnemyID"))) Key->SetPropertyValue_InContainer(Unit,NAME_None);
        void* Live=Map->ContainerPtrToValuePtr<void>(Unit);
        FScriptMapHelper(Map,Live).EmptyValues();
        if (!TestTrue(*Name,Clock->RegisterUnit(Unit,20.f))) continue;
        TestTrue(*(Name+TEXT(" uses all table affinities")),Native->Identical(Live,&Row->ElementAffinity,PPF_None));
        TestEqual(*(Name+TEXT(" HP untouched")),HP->GetPropertyValue_InContainer(Unit),100);
        Clock->UnregisterUnit(Unit);
        ++Checked;
    }
    AddInfo(FString::Printf(TEXT("Checked %d class-only spawns with populated affinity maps"),Checked));
    return TestTrue(TEXT("Tested class spawns"),Checked>0) && !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusCaveTest,"Reditus.Chapter.CaveWaves",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::CommandletContext | EAutomationTestFlags::EngineFilter)
bool FReditusCaveTest::RunTest(const FString&)
{
    UWorld* W=UWorld::CreateWorld(EWorldType::Game,false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(W);
    ON_SCOPE_EXIT {W->DestroyWorld(false);GEngine->DestroyWorldContext(W);};
    UClass* ControllerClass=LoadClass<AActor>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleController.BP_BattleController_C"));
    if(!TestNotNull(TEXT("Battle controller class"),ControllerClass))return false;
    AActor* Host=W->SpawnActor<AActor>(ControllerClass,FTransform::Identity);
    if(!TestNotNull(TEXT("Battle controller"),Host))return false;
    auto* Clock=NewObject<UReditusATBComponent>(Host);
    Clock->bReadLiveSpeed=false;
    ON_SCOPE_EXIT {Clock->StopATB();};
    auto Spawn=[&](FString Name)->AActor*
    {
        auto* C=LoadClass<AActor>(nullptr,*(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/EnemyUnits/BanditCaveEnemyUnits/")+Name+TEXT(".")+Name+TEXT("_C")));
        if(!TestNotNull(*Name,C))return nullptr;
        FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* Unit=W->SpawnActor<AActor>(C,FTransform::Identity,Params);
        if(!TestNotNull(TEXT("Spawn"),Unit))return nullptr;
        auto* Controller=FindFProperty<FObjectPropertyBase>(C,TEXT("battleController"));
        if(!TestNotNull(TEXT("Battle controller field"),Controller))return nullptr;
        Controller->SetObjectPropertyValue_InContainer(Unit,Host);
        if(auto* Max=FindFProperty<FIntProperty>(C,"maxHP"))Max->SetPropertyValue_InContainer(Unit,1000);
        if(auto* HP=FindFProperty<FIntProperty>(C,"currentHP"))HP->SetPropertyValue_InContainer(Unit,1000);
        if(auto* MP=FindFProperty<FIntProperty>(C,"currentMP"))MP->SetPropertyValue_InContainer(Unit,100);
        TestTrue(*FString("Register "+Name),Clock->RegisterUnit(Unit,20.f));
        return Unit;
    };
    TArray<AActor*> Guards;
    for (int i=0;i<3;++i){auto* G=Spawn("BP_Reaver_2");if(!G)return false;Guards.Add(G);}
    TestEqual(TEXT("Three guards only"),Clock->UnitIDs.Num(),3);
    for(auto* Guard:Guards)Clock->UnregisterUnit(Guard);
    TestEqual(TEXT("First roster clears"),Clock->UnitIDs.Num(),0);
    Clock->Tuning.InitialGauge=1.f;
    auto* Macy=Spawn("BP_MacyEnemyUnit");
    auto* Hound=Spawn("BP_Cerebus");
    if (!Macy||!Hound)return false;
    TestEqual(TEXT("Second roster"),Clock->UnitIDs.Num(),2);
    auto* Phase=Hound->FindComponentByClass<UReditusEnemyPhaseComponent>();
    auto* Stagger=FindFProperty<FBoolProperty>(Hound->GetClass(),"Staggered");
    if(!TestTrue(TEXT("Phase observer installed"),Phase&&Stagger))return false;
    using Elem=EReditusElementAffinity;
    using Response=EReditusElementResponse;
    auto* Enemies=LoadObject<UDataTable>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Enemies.DT_Enemies"));
    const auto* MacyRow=Enemies ? Enemies->FindRow<FReditusEnemyDefinition>(TEXT("MacyEnemyUnit"),TEXT("CaveWaves")) : nullptr;
    auto* Affinities=FindFProperty<FMapProperty>(Macy->GetClass(),TEXT("Element Affinity"));
    auto* RowMap=FindFProperty<FMapProperty>(FReditusEnemyDefinition::StaticStruct(),TEXT("ElementAffinity"));
    TestTrue(TEXT("Class-spawned Macy has the table affinities used for damage and Analyze"),
        MacyRow && Affinities && RowMap && Affinities->SameType(RowMap) &&
        RowMap->Identical(Affinities->ContainerPtrToValuePtr<void>(Macy),&MacyRow->ElementAffinity,PPF_None));
    auto Has=[&](Elem E,Response R){auto* V=Phase->CurrentElementAffinity.Find(E);return V&&*V==R;};
    TestTrue(TEXT("Fire and Wind opening"),Has(Elem::Fire,Response::Weak)&&Has(Elem::Wind,Response::Weak)&&Has(Elem::Water,Response::Normal));
    Stagger->SetPropertyValue_InContainer(Hound,true);
    Phase->TickComponent(.016f,LEVELTICK_All,nullptr);
    TestEqual(TEXT("Saw actual stagger"),Phase->TotalStaggerCount,1);
    TestEqual(TEXT("No shift during stagger"),Phase->CurrentPhaseIndex,-1);
    Stagger->SetPropertyValue_InContainer(Hound,false);
    Phase->TickComponent(.016f,LEVELTICK_All,nullptr);
    TestEqual(TEXT("First recovery changes phase"),Phase->CurrentPhaseIndex,0);
    TestTrue(TEXT("Water weakness, physical and Earth resistance"),Has(Elem::Water,Response::Weak)&&Has(Elem::Phys,Response::Resist)&&Has(Elem::Earth,Response::Resist)&&Has(Elem::Fire,Response::Normal)&&Has(Elem::Wind,Response::Normal));
    auto* Map=FindFProperty<FMapProperty>(Hound->GetClass(),TEXT("Element Affinity"));
    auto* Native=FindFProperty<FMapProperty>(Phase->GetClass(),TEXT("CurrentElementAffinity"));
    TestTrue(TEXT("Actor receives phase affinities"),Map&&Native&&Map->SameType(Native)&&Map->Identical(Map->ContainerPtrToValuePtr<void>(Hound),&Phase->CurrentElementAffinity,PPF_None));
    Clock->UnregisterUnit(Hound);
    TestTrue(TEXT("Hound rejoins the action queue"),Clock->RegisterUnit(Hound,20.f));
    TestTrue(TEXT("Re-registration keeps the Water phase"),Has(Elem::Water,Response::Weak) &&
        Map && Native && Map->Identical(Map->ContainerPtrToValuePtr<void>(Hound),&Phase->CurrentElementAffinity,PPF_None));
    auto Action=[&](AActor* A){FReditusATBAction R; R.Unit=A; R.Kind=EReditusATBActionKind::Attack;R.Targets={Host};Clock->ChooseCaveAction(R);return R;};
    TestTrue(TEXT("No early Lick"),Action(Hound).Kind==EReditusATBActionKind::Attack);
    Clock->HoundTurns=2;
    auto Lick=Action(Hound);
    TestTrue(TEXT("Third action targets Macy"),Lick.ActionID=="Lick"&&Lick.Targets.Num()==1&&Lick.Targets[0]==Macy);
    auto Set=[&](const TCHAR* K,bool Value){
        auto* B=FindFProperty<FBoolProperty>(Macy->GetClass(),K);
        if(TestNotNull(K,B))B->SetPropertyValue_InContainer(Macy,Value);
    };
    Set(TEXT("IsProtected"),true);
    TestTrue(TEXT("No stacking"),Action(Hound).ActionID!="Lick");
    Set(TEXT("IsProtected"),false);
    Clock->HoundTurns=3;
    TestTrue(TEXT("Delayed Lick"),Action(Hound).ActionID=="Lick");
    TestTrue(TEXT("Macy saves ordinary AMP for three on Hard"),ReditusBandit::Amp(2,false,NAME_None)==0 &&
        ReditusBandit::Amp(3,false,NAME_None)==3 && ReditusBandit::Amp(3,true,NAME_None)==0);
    auto* Points=FindFProperty<FIntProperty>(Macy->GetClass(),TEXT("TotalAmpPoints"));
    auto* Gauge=FindFProperty<FFloatProperty>(Macy->GetClass(),TEXT("CurrentOverDrivePoints"));
    auto* Full=FindFProperty<FFloatProperty>(Macy->GetClass(),TEXT("MaxOverdrivePoints"));
    if(!TestTrue(TEXT("Macy has an Overdrive gauge and AMP"),Points && Gauge && Full && Full->GetPropertyValue_InContainer(Macy)>0)) return false;
    Points->SetPropertyValue_InContainer(Macy,0);
    Set(TEXT("OverdriveEntered"),true);
    TestTrue(TEXT("Keep Overdrive until an AMP point is available"),Action(Macy).ActionID!="MacyOverdrive");
    Set(TEXT("OverdriveEntered"),false);

    // Use real scheduler turns, without the level's camera or animation delegates.
    FEditorScriptExecutionGuard AllowEvents;
    Clock->HoundTurns=0;
    Clock->bRunning=true;
    auto Ready=[&](AActor* Actor){
        Clock->Scheduler->Advance(10.,ReditusATBCore::Settings());
        for(int32 Index=0;Index<2;++Index){
            const auto Work=Clock->Scheduler->Poll();
            if (Work.Kind==ReditusATBCore::WorkKind::None) break;
            if (Work.Kind!=ReditusATBCore::WorkKind::CycleStart ||
                !Clock->CompleteCycleStart(Clock->ResolveActor(Work.Unit),Work.Cycle,true)) return false;
        }
        return Clock->CanSubmitReadyAction(Actor);
    };
    auto RunTurn=[&](AActor* Actor,FName Expected,int32 Amp){
        FReditusATBAction Request; Request.Unit=Actor; Request.Kind=EReditusATBActionKind::Attack; Request.Targets={Host};
        int32 Token=INDEX_NONE;
        if(!Clock->SubmitReadyAction(Request,Token,0.f))return false;
        Clock->Scheduler->Advance(0.,ReditusATBCore::Settings());
        const auto Work=Clock->Scheduler->Poll();
        if(Work.Kind!=ReditusATBCore::WorkKind::Action || Work.Action!=Token)return false;
        const auto& Pending=Clock->PendingActions[Token];
        TestEqual(TEXT("Selected skill"),Pending.ActionID,Expected);
        if(Expected==TEXT("Lick"))TestTrue(TEXT("Lick targets Macy alone"),Pending.Targets.Num()==1 && Pending.Targets[0]==Macy);
        TestEqual(TEXT("AMP committed"),Pending.AmpCommitted,Amp);
        const int32 Before=Points->GetPropertyValue_InContainer(Macy);
        for(int32 i=0;i<5;++i) Clock->DispatchActionWhenReady(Token,1.);
        TestTrue(TEXT("Action dispatched"),Pending.bExecutionDispatched);
        TestEqual(TEXT("AMP charged once across callbacks"),Before-Points->GetPropertyValue_InContainer(Macy),Amp);
        TestEqual(TEXT("AMP spent for damage"),Pending.ManagedEnemyAmpSpent,Amp);
        return Clock->CompleteAction(Token) && Clock->CompleteCycleEnd(Actor,Work.Cycle);
    };
    for(int32 Turn=1;Turn<=7;++Turn){
        Set(TEXT("IsProtected"),Turn>=4 && Turn<=6);
        const FName Expected=(Turn==3 || Turn==7) ? FName(TEXT("Lick")) : NAME_None;
        if(!TestTrue(*FString::Printf(TEXT("Cerebus action %d"),Turn),Ready(Hound) && RunTurn(Hound,Expected,0)))return false;
    }
    for(bool Easy : {false,true}){
        if(!TestTrue(TEXT("Macy can act"),Ready(Macy)))return false;
        Set(TEXT("Easy Difficulty "),Easy);
        Set(TEXT("OverdriveEntered"),true);
        Gauge->SetPropertyValue_InContainer(Macy,Full->GetPropertyValue_InContainer(Macy));
        Points->SetPropertyValue_InContainer(Macy,Easy ? 1 : 3);
        if(!TestTrue(TEXT("Crossbow Frenzy spends one AMP"),RunTurn(Macy,TEXT("MacyOverdrive"),1)))return false;
        TestEqual(TEXT("Frenzy drains the full gauge"),Gauge->GetPropertyValue_InContainer(Macy),0.f);
        TestTrue(TEXT("Frenzy does not repeat on an empty gauge"),Action(Macy).ActionID!="MacyOverdrive");
    }
    Clock->HoundTurns=2;
    Clock->UnregisterUnit(Macy);
    TestTrue(TEXT("No Lick after Macy leaves"),Action(Hound).ActionID!="Lick");
    Clock->UnregisterUnit(Hound);
    return !HasAnyErrors();
}
#endif

