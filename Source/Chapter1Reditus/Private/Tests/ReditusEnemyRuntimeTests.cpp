#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../ReditusEnemyRuntimeLibrary.h"
#include "../../ReditusDifficultyRules.h"
#include "../../ReditusDataLibrary.h"
#include "../../ReditusEnemyPhaseComponent.h"
#include "../../Data/ReditusEnemyRows.h"
#include "../../Overworld/ReditusEliteAuraComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/DataTable.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "UObject/UnrealType.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "PaperSpriteComponent.h"
#include "PaperSprite.h"
#include "UObject/UObjectIterator.h"
#include "UObject/StructOnScope.h"
#include "UObject/Script.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusEnemyRowReferencesTest, "Reditus.Enemies.Runtime.RowReferences",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FReditusEnemyRowReferencesTest::RunTest(const FString& Parameters)
{
    auto* Skills = LoadObject<UDataTable>(nullptr, *ReditusEnemyRows::CatalogPath(TEXT("DT_Skills")));
    auto* Items = LoadObject<UDataTable>(nullptr, *ReditusEnemyRows::CatalogPath(TEXT("DT_UsableItems")));
    if (!TestNotNull(TEXT("Skill catalog"), Skills) || !TestNotNull(TEXT("Usable-item catalog"), Items)) return false;

    FReditusEnemyDefinition Authored;
    auto& Skill = Authored.Skills.AddDefaulted_GetRef();
    Skill.Skill.DataTable = Skills;
    Skill.Skill.RowName = TEXT("BlackSpray");
    Skill.Weight = 2.5f;
    auto& Phase = Authored.Phases.AddDefaulted_GetRef();
    Phase.SpecialSkill = Skill.Skill;
    Phase.Skills.Add(Skill);
    auto& Drop = Authored.Drops.AddDefaulted_GetRef();
    Drop.Item.DataTable = Items;
    Drop.Item.RowName = TEXT("FecalMatter");
    Drop.DropChancePercent = 1.f;
    Drop.MinQuantity = 2;
    Drop.MaxQuantity = 4;

    auto* Enemies = NewObject<UDataTable>();
    Enemies->RowStruct = FReditusEnemyDefinition::StaticStruct();
    const FName EnemyName(TEXT("RowReferenceTest"));
    Enemies->AddRow(EnemyName, Authored);
    FReditusEnemyDefinition Loaded;
    if (!TestTrue(TEXT("Enemy definition lookup"), UReditusDataLibrary::GetEnemyDefinition(Enemies, EnemyName, Loaded))) return false;
    TestEqual(TEXT("Base skill uses the row handle"), UReditusEnemyRuntimeLibrary::GetEnemySkillRowName(Loaded.Skills[0]), FName(TEXT("BlackSpray")));
    TestEqual(TEXT("Phase skill uses the row handle"), ReditusEnemyRows::ResolveSkillName(Loaded.Phases[0].Skills[0].Skill), FName(TEXT("BlackSpray")));
    TestEqual(TEXT("Charged skill uses the row handle"), ReditusEnemyRows::ResolveSkillName(Loaded.Phases[0].SpecialSkill), FName(TEXT("BlackSpray")));
    TestEqual(TEXT("Relative skill weight is preserved"), Loaded.Skills[0].Weight, 2.5f);
    TestEqual(TEXT("Item lookup uses the selected row"), Loaded.Drops[0].Item.RowName, FName(TEXT("FecalMatter")));
    EReditusEnemyDropType Kind;
    TestTrue(TEXT("Drop routes to the usable item inventory"),
        ReditusEnemyRows::ResolveItemKind(Loaded.Drops[0].Item, Kind) && Kind == EReditusEnemyDropType::UsableItem);

    const FRandomStream Random(42);
    TestEqual(TEXT("A 2% roll misses a 1% drop"), ReditusEnemyRows::RollDropQuantity(Drop, .02f, Random), 0);
    TestTrue(TEXT("A winning roll observes the quantity bounds"),
        FMath::IsWithinInclusive(ReditusEnemyRows::RollDropQuantity(Drop, .005f, Random), 2, 4));
    Drop.DropChancePercent = 100.f;
    TestTrue(TEXT("A 100% drop is guaranteed"), ReditusEnemyRows::RollDropQuantity(Drop, 1.f, Random) >= 2);

    FReditusEnemySkillEntry WrongCatalog;
    WrongCatalog.Skill = Drop.Item;
    TArray<FReditusEnemySkillEntry> InvalidSkills{WrongCatalog};
    ReditusEnemyRows::ValidateSkillWeights(InvalidSkills);
    TestEqual(TEXT("Invalid skill catalog cannot create an extra normal attack"), InvalidSkills[0].Weight, 0.f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusEnemyExperienceTest,"Reditus.Enemies.Runtime.LevelExperience",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FReditusEnemyExperienceTest::RunTest(const FString& Parameters)
{
    for (int32 Level:{1,2,5,10,99}) TestEqual(TEXT("Default preserves old base XP times level"),
        UReditusEnemyRuntimeLibrary::CalculateLevelExperience(20,Level),20*Level);
    TestEqual(TEXT("Editable 15% growth at level five"),UReditusEnemyRuntimeLibrary::CalculateLevelExperience(20,5,0.15f),32);
    TestEqual(TEXT("Editable 15% growth at level ten"),UReditusEnemyRuntimeLibrary::CalculateLevelExperience(20,10,0.15f),47);
    TestEqual(TEXT("Disabled scaling keeps authored base"),UReditusEnemyRuntimeLibrary::CalculateLevelExperience(20,99,1.f,false),20);
    TestEqual(TEXT("Invalid level is treated as one"),UReditusEnemyRuntimeLibrary::CalculateLevelExperience(20,-3),20);
    TestEqual(TEXT("Zero reward remains zero"),UReditusEnemyRuntimeLibrary::CalculateLevelExperience(0,99),0);
    TestEqual(TEXT("Negative rewards never subtract experience"),UReditusEnemyRuntimeLibrary::CalculateLevelExperience(-20,99),0);
    TestEqual(TEXT("Large level rewards saturate"),UReditusEnemyRuntimeLibrary::CalculateLevelExperience(MAX_int32,99),MAX_int32);
    TestEqual(TEXT("Encounter reward cannot overflow"),UReditusEnemyRuntimeLibrary::CombineExperience(MAX_int32,99),MAX_int32);
    TestEqual(TEXT("Mixed levels add individual rewards"),UReditusEnemyRuntimeLibrary::CombineExperience(
        UReditusEnemyRuntimeLibrary::CalculateLevelExperience(20,1,0.15f),UReditusEnemyRuntimeLibrary::CalculateLevelExperience(20,5,0.15f)),52);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusEnemyRewardParityTest,"Reditus.Enemies.Runtime.RewardParity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FReditusEnemyRewardParityTest::RunTest(const FString& Parameters)
{
    const auto* Table = LoadObject<UDataTable>(nullptr, *ReditusEnemyRows::CatalogPath(TEXT("DT_Enemies")));
    if (!TestTrue(TEXT("Enemy reward catalog"), Table && Table->GetRowStruct() == FReditusEnemyDefinition::StaticStruct()))
        return false;
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("Reward test world"), World)) return false;
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    int32 Checked = 0;
    for (FName ID : Table->GetRowNames())
    {
        const auto* Row = Table->FindRow<FReditusEnemyDefinition>(ID, TEXT("XP parity"));
        if (!Row || !Row->LegacyEnemyActorClass.IsValid()) continue;
        const FString Label = ID.ToString();
        auto* Class = Row->LegacyEnemyActorClass.TryLoadClass<AActor>();
        if (!TestNotNull(Label + TEXT(" class"), Class)) continue;
        auto* Unit = World->SpawnActor<AActor>(Class, FTransform::Identity, Params);
        const auto* Easy = FindFProperty<FBoolProperty>(Class, TEXT("Easy Difficulty "));
        const auto* Fixed = FindFProperty<FBoolProperty>(Class, TEXT("OnlyNormalDifficulty"));
        const auto* XP = FindFProperty<FIntProperty>(Class, TEXT("expReward"));
        const auto* Level = FindFProperty<FIntProperty>(Class, TEXT("level"));
        if (!TestTrue(Label + TEXT(" fields"), Unit && Easy && Fixed && XP && Level)) continue;
        const int32 Base = XP->GetPropertyValue_InContainer(Unit);
        TestEqual(Label + TEXT(" table and class XP match"), Base, Row->ExpReward);
        TestEqual(Label + TEXT(" difficulty exemption"), Fixed->GetPropertyValue_InContainer(Unit), Row->bIgnoreDifficultyScaling);
        for (int32 EnemyLevel : {1, 3, 6, 10, 99})
        {
            Level->SetPropertyValue_InContainer(Unit, EnemyLevel);
            Easy->SetPropertyValue_InContainer(Unit, true);
            const int32 Expected = UReditusEnemyRuntimeLibrary::CalculateLevelExperience(Base, EnemyLevel);
            TestEqual(Label + TEXT(" Easy"), UReditusEnemyRuntimeLibrary::GetEnemyExperience(Unit), Expected);
            Easy->SetPropertyValue_InContainer(Unit, false);
            TestEqual(Label + TEXT(" Hard"), UReditusEnemyRuntimeLibrary::GetEnemyExperience(Unit), Expected);
        }
        TestEqual(Label + TEXT(" repeated reads preserve the base reward"), XP->GetPropertyValue_InContainer(Unit), Base);
        ++Checked;
    }
    AddInfo(FString::Printf(TEXT("Verified %d enemy reward pairs on both difficulties at levels 1, 3, 6, 10 and 99."), Checked));
    return TestTrue(TEXT("Checked mapped enemy classes"), Checked > 0);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusEasyEnemyTest,"Reditus.Enemies.Runtime.EasyDefense",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FReditusEasyEnemyTest::RunTest(const FString&)
{
    UClass* Class=LoadClass<AActor>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/EnemyUnits/BP_EnemyUnitBase.BP_EnemyUnitBase_C"));
    if (!Class) return false;
    UWorld* World=UWorld::CreateWorld(EWorldType::Game,false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    ON_SCOPE_EXIT {World->DestroyWorld(false);GEngine->DestroyWorldContext(World);};
    auto* Unit=World->SpawnActor<AActor>(Class);
    auto* Easy=FindFProperty<FBoolProperty>(Class,TEXT("Easy Difficulty "));
    auto* Fixed=FindFProperty<FBoolProperty>(Class,TEXT("OnlyNormalDifficulty"));
    auto* Defense=FindFProperty<FIntProperty>(Class,TEXT("defense"));
    if (!TestTrue(TEXT("Live enemy stat bindings"),Unit && Easy && Fixed && Defense)) return false;
    Defense->SetPropertyValue_InContainer(Unit,31);
    Easy->SetPropertyValue_InContainer(Unit,false);
    UReditusDifficultyRules::FinalizeEnemyDefense(Unit);
    TestEqual(TEXT("Standard"),Defense->GetPropertyValue_InContainer(Unit),31);
    Easy->SetPropertyValue_InContainer(Unit,true);
    Fixed->SetPropertyValue_InContainer(Unit,true);
    UReditusDifficultyRules::FinalizeEnemyDefense(Unit);
    TestEqual(TEXT("Exempt"),Defense->GetPropertyValue_InContainer(Unit),31);
    Fixed->SetPropertyValue_InContainer(Unit,false);
    UReditusDifficultyRules::FinalizeEnemyDefense(Unit);
    UReditusDifficultyRules::FinalizeEnemyDefense(Unit);
    TestEqual(TEXT("Once per actor"),Defense->GetPropertyValue_InContainer(Unit),25);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusEnemyPhasesRuntimeTest,"Reditus.Enemies.Runtime.AllEnemyPhases",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FReditusEnemyPhasesRuntimeTest::RunTest(const FString& Parameters)
{
    UClass* Class=LoadClass<AActor>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/EnemyUnits/BP_EnemyUnitBase.BP_EnemyUnitBase_C"));
    if (!TestNotNull(TEXT("Actual enemy Blueprint"),Class)) return false;
    UWorld* World=UWorld::CreateWorld(EWorldType::Game,false);GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    ON_SCOPE_EXIT {World->DestroyWorld(false);GEngine->DestroyWorldContext(World);};
    FActorSpawnParameters Spawn;Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AActor* Enemy=World->SpawnActor<AActor>(Class,FTransform::Identity,Spawn);
    auto* Phases=Enemy ? Enemy->FindComponentByClass<UReditusEnemyPhaseComponent>() : nullptr;
    if (!TestNotNull(TEXT("Shared phase component installed on all enemies"),Phases)) return false;
    auto* Elite=FindFProperty<FBoolProperty>(Class,TEXT("IsElite"));
    if (!TestNotNull(TEXT("Enemy class exposes elite flag"),Elite)) return false;
    Elite->SetPropertyValue_InContainer(Enemy,false);
    FReditusEnemyDefinition Definition;Definition.ElementAffinity.Add(EReditusElementAffinity::Fire,EReditusElementResponse::Weak);
    FReditusEnemySkillEntry Original;Original.Skill=ReditusEnemyRows::MakeSkillHandle(TEXT("DoubleHit"));Original.Weight=1.f;Definition.Skills.Add(Original);
    FReditusEnemyPhase HP;HP.PhaseID=TEXT("Harden");HP.Trigger=EReditusEnemyPhaseTrigger::HPBelowPercent;HP.TriggerValue=50;
    HP.ElementAffinityOverride.Add(EReditusElementAffinity::Fire,EReditusElementResponse::Resist);
    HP.SkillMode=EReditusEnemyPhaseSkillMode::Replace;
    FReditusEnemySkillEntry Next;Next.Skill=ReditusEnemyRows::MakeSkillHandle(TEXT("Fire3"));Next.Weight=2.f;HP.Skills.Add(Next);
    FReditusEnemyPhase Stagger;Stagger.Trigger=EReditusEnemyPhaseTrigger::StaggerCountAtLeast;Stagger.TriggerValue=2;Stagger.PhaseID=TEXT("BrokenTwice");
    FReditusEnemyPhase Turn;Turn.Trigger=EReditusEnemyPhaseTrigger::TurnNumberAtLeast;Turn.TriggerValue=3;Turn.PhaseID=TEXT("ThirdTurn");
    FReditusEnemyPhase Custom;Custom.Trigger=EReditusEnemyPhaseTrigger::Custom;Custom.PhaseID=TEXT("Scripted");
    Definition.Phases={HP,Stagger,Turn,Custom};
    UReditusEnemyRuntimeLibrary::InitializeDefinitionRuntime(Enemy,Definition);
    TestFalse(TEXT("Normal enemy remains non-elite"),Elite->GetPropertyValue_InContainer(Enemy));
    TestFalse(TEXT("No early HP phase"),Phases->NotifyHPChanged(51,100));
    TestTrue(TEXT("Normal enemy enters HP phase at threshold"),Phases->NotifyHPChanged(50,100));
    const auto* Map=FindFProperty<FMapProperty>(Class,TEXT("Element Affinity"));
    const auto* Native=FindFProperty<FMapProperty>(Phases->GetClass(),TEXT("CurrentElementAffinity"));
    if (!TestTrue(TEXT("Live combat affinity map matches native phase type"),Map && Map->SameType(Native))) return false;
    TMap<EReditusElementAffinity,EReditusElementResponse> Actual;
    Map->CopyCompleteValue(&Actual,Map->ContainerPtrToValuePtr<void>(Enemy));
    TestTrue(TEXT("Phase resistance reaches the actual combatant"),Actual.FindRef(EReditusElementAffinity::Fire)==EReditusElementResponse::Resist);
    const auto* Weights=FindFProperty<FMapProperty>(Class,TEXT("Enemy Skill Weights by ID"));
    if (!TestNotNull(TEXT("Actual enemy ID selector map"),Weights)) return false;
    FScriptMapHelper Skills(Weights,Weights->ContainerPtrToValuePtr<void>(Enemy));
    const FName Fire(TEXT("Fire3")),Old(TEXT("DoubleHit"));
    TestTrue(TEXT("Replacement reaches live AI candidate map"),Skills.FindMapIndexWithKey(&Fire)!=INDEX_NONE);
    TestTrue(TEXT("Old skill removed by Replace"),Skills.FindMapIndexWithKey(&Old)==INDEX_NONE);
    TestFalse(TEXT("First stagger does not skip count"),Phases->NotifyEnemyStaggered());
    TestFalse(TEXT("First recovery does not meet count"),Phases->NotifyStaggerRecoveryComplete());
    TestFalse(TEXT("Second stagger waits for recovery"),Phases->NotifyEnemyStaggered());
    TestTrue(TEXT("Second recovery enters next phase"),Phases->NotifyStaggerRecoveryComplete());
    TestFalse(TEXT("No early turn phase"),Phases->NotifyTurnStarted(2));
    TestTrue(TEXT("Turn three phase"),Phases->NotifyTurnStarted(3));
    TestFalse(TEXT("Duplicate turn notification cannot retrigger"),Phases->NotifyTurnStarted(3));
    TestFalse(TEXT("Wrong custom ID rejected"),Phases->TriggerCustomPhase(TEXT("Wrong")));
    TestTrue(TEXT("Correct custom phase"),Phases->TriggerCustomPhase(TEXT("Scripted")));
    TestFalse(TEXT("No repeated terminal phase"),Phases->ForceNextPhase());
    Definition.bIsElite=true;UReditusEnemyRuntimeLibrary::InitializeDefinitionRuntime(Enemy,Definition);
    TestTrue(TEXT("Table elite flag reaches runtime enemy"),Elite->GetPropertyValue_InContainer(Enemy));
    TestEqual(TEXT("New encounter resets phase cursor"),Phases->CurrentPhaseIndex,-1);
    TestEqual(TEXT("New encounter resets stagger counter"),Phases->TotalStaggerCount,0);
    TestTrue(TEXT("Elite uses the same HP trigger"),Phases->NotifyHPChanged(49,100));
    Phases->Phases={HP};Phases->InitializeFromOwner();
    TestTrue(TEXT("Class defaults can author phases without a table row"),Phases->NotifyHPChanged(49,100));
    // Exercise the automatic observer, not only explicit Notify calls.
    UClass* ControllerClass=LoadClass<AActor>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleController.BP_BattleController_C"));
    AActor* Controller=ControllerClass ? World->SpawnActor<AActor>(ControllerClass,FTransform::Identity,Spawn) : nullptr;
    auto* ControllerField=FindFProperty<FObjectPropertyBase>(Class,TEXT("battleController"));
    if (!TestTrue(TEXT("Live combat owner exists"),Controller && ControllerField)) return false;
    ControllerField->SetObjectPropertyValue_InContainer(Enemy,Controller);
    FindFProperty<FIntProperty>(Class,TEXT("maxHP"))->SetPropertyValue_InContainer(Enemy,100);
    FindFProperty<FIntProperty>(Class,TEXT("currentHP"))->SetPropertyValue_InContainer(Enemy,49);
    Definition.Phases={HP};Phases->InitializeFromEnemyDefinition(Definition);
    Phases->TickComponent(0.016f,LEVELTICK_All,nullptr);
    TestEqual(TEXT("HP observer enters the phase automatically"),Phases->CurrentPhaseIndex,0);
    Definition.Phases={Stagger};Definition.Phases[0].Trigger=EReditusEnemyPhaseTrigger::AfterStagger;
    Phases->InitializeFromEnemyDefinition(Definition);
    auto* Staggered=FindFProperty<FBoolProperty>(Class,TEXT("Staggered"));
    if (!TestNotNull(TEXT("Existing stagger flag"),Staggered)) return false;
    Staggered->SetPropertyValue_InContainer(Enemy,true);
    Phases->TickComponent(0.016f,LEVELTICK_All,nullptr);Phases->TickComponent(0.016f,LEVELTICK_All,nullptr);
    TestEqual(TEXT("Observer sees an actual stagger once"),Phases->TotalStaggerCount,1);
    TestEqual(TEXT("Phase remains unchanged throughout stagger"),Phases->CurrentPhaseIndex,-1);
    TestFalse(TEXT("Manual recovery cannot bypass a held stagger"),Phases->NotifyStaggerRecoveryComplete());
    UClass* BuffType=LoadClass<UObject>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Skills/Buffs/BP_Staggered.BP_Staggered_C"));
    auto* BuffMap=FindFProperty<FMapProperty>(Class,TEXT("activeBuffs"));
    auto* BuffValue=BuffMap ? CastField<FObjectPropertyBase>(BuffMap->ValueProp) : nullptr;
    if (!TestTrue(TEXT("Actual stagger buff and active-buff map load"),BuffType && BuffValue)) return false;
    UObject* Buff=BuffType->IsChildOf(AActor::StaticClass()) ? static_cast<UObject*>(World->SpawnActor<AActor>(BuffType,FTransform::Identity,Spawn)) : NewObject<UObject>(Enemy,BuffType);
    if (!TestNotNull(TEXT("Actual stagger instance"),Buff)) return false;
    FScriptMapHelper Buffs(BuffMap,BuffMap->ContainerPtrToValuePtr<void>(Enemy));
    const int32 BuffIndex=Buffs.AddDefaultValue_Invalid_NeedsRehash();
    BuffValue->SetObjectPropertyValue(Buffs.GetValuePtr(BuffIndex),Buff);Buffs.Rehash();
    Staggered->SetPropertyValue_InContainer(Enemy,false);
    Phases->TickComponent(0.016f,LEVELTICK_All,nullptr);
    TestEqual(TEXT("Cleared flag still waits for the real stagger buff to end"),Phases->CurrentPhaseIndex,-1);
    Buffs.EmptyValues();
    Phases->TickComponent(0.016f,LEVELTICK_All,nullptr);
    TestEqual(TEXT("Recovery observer enters the phase automatically"),Phases->CurrentPhaseIndex,0);
    TestFalse(TEXT("Repeated recovery cannot repeat a phase"),Phases->NotifyStaggerRecoveryComplete());
    Phases->Phases={HP};Definition.Phases={FReditusEnemyPhase()};Phases->InitializeFromEnemyDefinition(Definition);
    TestTrue(TEXT("Empty imported row does not mask class phase"),Phases->NotifyHPChanged(40,100));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusEnemyPhaseSkillPoolTest,"Reditus.Enemies.Runtime.PhaseSkillSelection",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FReditusEnemyPhaseSkillPoolTest::RunTest(const FString& Parameters)
{
    UClass* Class=LoadClass<AActor>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/EnemyUnits/BP_EnemyUnitBase.BP_EnemyUnitBase_C"));
    UClass* Legacy=LoadClass<AActor>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Skills/BP_DoubleHit.BP_DoubleHit_C"));
    if (!TestTrue(TEXT("Actual legacy skill and enemy load"),Class && Legacy)) return false;
    UWorld* World=UWorld::CreateWorld(EWorldType::Game,false);GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    ON_SCOPE_EXIT {World->DestroyWorld(false);GEngine->DestroyWorldContext(World);};
    FActorSpawnParameters Spawn;Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AActor* Enemy=World->SpawnActor<AActor>(Class,FTransform::Identity,Spawn);
    auto* Phases=Enemy ? Enemy->FindComponentByClass<UReditusEnemyPhaseComponent>() : nullptr;
    UFunction* Select=Enemy ? Enemy->FindFunction(TEXT("GetRandomSkillByID")) : nullptr;
    if (!TestTrue(TEXT("Phase component and original Blueprint selector exist"),Phases && Select)) return false;
    auto* Result=FindFProperty<FNameProperty>(Select,TEXT("Skill"));
    UFunction* SelectLegacy=Enemy->FindFunction(TEXT("GetRandomSkill"));
    auto* Current=SelectLegacy ? FindFProperty<FClassProperty>(SelectLegacy,TEXT("skill")) : nullptr;
    auto* MP=FindFProperty<FIntProperty>(Class,TEXT("currentMP"));
    const bool bOutput=TestNotNull(TEXT("Blueprint selector Skill name output"),Result);
    const bool bCurrent=TestNotNull(TEXT("Blueprint legacy selector class output"),Current);
    const bool bMP=TestNotNull(TEXT("Enemy currentMP integer field"),MP);
    if (!bOutput || !bCurrent || !bMP) return false;
    MP->SetPropertyValue_InContainer(Enemy,9999);
    FEditorScriptExecutionGuard AllowBlueprints;
    FReditusEnemyDefinition Definition;
    FReditusEnemySkillEntry Old;Old.LegacySkillClass=FSoftClassPath(Legacy);Old.Weight=1.f;Definition.Skills={Old};
    FReditusEnemyPhase Phase;Phase.Trigger=EReditusEnemyPhaseTrigger::HPBelowPercent;Phase.TriggerValue=50;
    Phase.SkillMode=EReditusEnemyPhaseSkillMode::Add;
    FReditusEnemySkillEntry Added;Added.Skill=ReditusEnemyRows::MakeSkillHandle(TEXT("Fire3"));Added.Weight=1.f;Phase.Skills={Added};Definition.Phases={Phase};
    Phases->InitializeFromEnemyDefinition(Definition);Phases->NotifyHPChanged(40,100);
    int32 IDs=0,Classes=0;
    for (int32 I=0;I<128;++I)
    {
        FStructOnScope Args(Select);Enemy->ProcessEvent(Select,Args.GetStructMemory());
        const FName ID=Result->GetPropertyValue_InContainer(Args.GetStructMemory());
        if (ID==TEXT("Fire3")) ++IDs;
        else if (ID.IsNone())
        {
            FStructOnScope LegacyArgs(SelectLegacy);Enemy->ProcessEvent(SelectLegacy,LegacyArgs.GetStructMemory());
            if (Current->GetObjectPropertyValue_InContainer(LegacyArgs.GetStructMemory())==Legacy) ++Classes;
            else {AddError(TEXT("Legacy phase choice did not reach the real Blueprint fallback"));break;}
        }
        else {AddError(TEXT("Phase returned an unauthored skill"));break;}
    }
    TestTrue(TEXT("Add preserves selectable legacy attacks beside table IDs"),IDs>0 && Classes>0 && IDs+Classes==128);
    // With no affordable skills, the caller must not reuse the previous legacy choice.
    MP->SetPropertyValue_InContainer(Enemy,0);
    Phase.SkillMode=EReditusEnemyPhaseSkillMode::Replace;Phase.Skills={Added};Definition.Phases={Phase};
    Phases->InitializeFromEnemyDefinition(Definition);Phases->NotifyHPChanged(40,100);
    FStructOnScope Args(Select);Enemy->ProcessEvent(Select,Args.GetStructMemory());
    TestTrue(TEXT("Insufficient MP falls back to a regular attack"),Result->GetPropertyValue_InContainer(Args.GetStructMemory()).IsNone());
    FStructOnScope LegacyArgs(SelectLegacy);Enemy->ProcessEvent(SelectLegacy,LegacyArgs.GetStructMemory());
    TestNull(TEXT("Regular attack reaches the Blueprint fallback"),Current->GetObjectPropertyValue_InContainer(LegacyArgs.GetStructMemory()));

    // A charge also works with KeepCurrentSkills; selecting/previewing it is not execution.
    Phase.SkillMode=EReditusEnemyPhaseSkillMode::KeepCurrent;Phase.SpecialSkill=ReditusEnemyRows::MakeSkillHandle(TEXT("Fire3"));
    Phase.SpecialSkillDelayTurns=2;Phase.ElementAffinityOverride.Add(EReditusElementAffinity::Fire,EReditusElementResponse::Absorb);
    Definition.Phases={Phase};Phases->InitializeFromEnemyDefinition(Definition);Phases->NotifyHPChanged(40,100);
    TestTrue(TEXT("Combined phase announces weaknesses and charge"),Phases->LastNotification.ToString().Contains(TEXT("Weaknesses changed")) && Phases->LastNotification.ToString().Contains(TEXT("building power")));
    TestEqual(TEXT("Charge starts with authored own-turn delay"),Phases->SpecialSkillTurnsRemaining,2);
    Phases->NotifyTurnStarted(1);Phases->NotifyTurnStarted(1);
    TestEqual(TEXT("Duplicate turn cannot advance charge"),Phases->SpecialSkillTurnsRemaining,1);
    TestFalse(TEXT("Special is not ready a turn early"),Phases->IsSpecialSkillReady());
    Phases->NotifyTurnStarted(2);
    TestTrue(TEXT("Special becomes ready on its second own turn"),Phases->IsSpecialSkillReady());
    FName ChargedID;
    TestFalse(TEXT("Unaffordable special leaves the ordinary selector in charge"),UReditusEnemyRuntimeLibrary::TrySelectPhaseSkill(Enemy,ChargedID));
    TestTrue(TEXT("Lack of MP retains pending charge"),Phases->IsSpecialSkillReady());
    auto* LegacyMap=FindFProperty<FMapProperty>(Class,TEXT("skills"));
    auto* LegacyKey=LegacyMap ? CastField<FClassProperty>(LegacyMap->KeyProp) : nullptr;
    auto* LegacyWeight=LegacyMap ? CastField<FFloatProperty>(LegacyMap->ValueProp) : nullptr;
    if (!TestTrue(TEXT("Legacy skill pool fields"),LegacyKey && LegacyWeight)) return false;
    FScriptMapHelper OriginalLegacy(LegacyMap,LegacyMap->ContainerPtrToValuePtr<void>(Enemy));OriginalLegacy.EmptyValues();
    for (UClass* Key:{Legacy,static_cast<UClass*>(nullptr)})
    {
        const int32 Index=OriginalLegacy.AddDefaultValue_Invalid_NeedsRehash();
        LegacyKey->SetObjectPropertyValue(OriginalLegacy.GetKeyPtr(Index),Key);LegacyWeight->SetPropertyValue(OriginalLegacy.GetValuePtr(Index),2.f);
    }
    OriginalLegacy.Rehash();
    MP->SetPropertyValue_InContainer(Enemy,9999);
    TestTrue(TEXT("Charged skill selected through existing pipeline"),UReditusEnemyRuntimeLibrary::TrySelectPhaseSkill(Enemy,ChargedID));
    TestEqual(TEXT("Authored special ID"),ChargedID,FName(TEXT("Fire3")));
    TestTrue(TEXT("Selection does not consume charge"),Phases->IsSpecialSkillReady());
    TestFalse(TEXT("Other committed skills do not consume charge"),Phases->NotifyActionExecuting(TEXT("DoubleHit"),nullptr));
    TestTrue(TEXT("Executing matching action consumes charge once"),Phases->NotifyActionExecuting(ChargedID,nullptr));
    TestFalse(TEXT("Multi-hit callback cannot consume twice"),Phases->NotifyActionExecuting(ChargedID,nullptr));
    TestEqual(TEXT("Completion clears charge countdown"),Phases->SpecialSkillTurnsRemaining,0);
    TestEqual(TEXT("Charged ID restores the preexisting legacy pool"),OriginalLegacy.Num(),2);
    Phase.SpecialSkill=FDataTableRowHandle();Phase.SpecialSkillClass=FSoftClassPath(Legacy);Phase.SpecialSkillDelayTurns=1;
    Definition.Phases={Phase};Phases->InitializeFromEnemyDefinition(Definition);Phases->NotifyHPChanged(40,100);Phases->NotifyTurnStarted(1);
    TestTrue(TEXT("Charged legacy skill uses the existing fallback"),UReditusEnemyRuntimeLibrary::TrySelectPhaseSkill(Enemy,ChargedID) && ChargedID.IsNone());
    FStructOnScope ChargedLegacy(SelectLegacy);Enemy->ProcessEvent(SelectLegacy,ChargedLegacy.GetStructMemory());
    TestEqual(TEXT("Exact charged class reaches Blueprint"),Current->GetObjectPropertyValue_InContainer(ChargedLegacy.GetStructMemory()),static_cast<UObject*>(Legacy));
    TestTrue(TEXT("Charged class consumes on execution"),Phases->NotifyActionExecuting(NAME_None,Legacy));
    TestEqual(TEXT("Charged class restores the preexisting legacy pool"),OriginalLegacy.Num(),2);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusEliteAuraSourcesTest,"Reditus.Enemies.Runtime.EliteSourcesAndAura",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FReditusEliteAuraSourcesTest::RunTest(const FString& Parameters)
{
    UClass* NPCClass=LoadClass<AActor>(nullptr,TEXT("/Game/OverworldBlueprints/NPCs/MovingEnemyNpc/EnemyNPC.EnemyNPC_C"));
    UClass* EnemyClass=LoadClass<AActor>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/EnemyUnits/BP_EnemyUnitBase.BP_EnemyUnitBase_C"));
    if (!TestTrue(TEXT("Actual NPC and enemy classes load"),NPCClass && EnemyClass)) return false;
    auto* NPCFlag=FindFProperty<FBoolProperty>(NPCClass,TEXT("IsElite"));
    auto* ClassFlag=FindFProperty<FBoolProperty>(EnemyClass,TEXT("IsElite"));
    if (!TestTrue(TEXT("Elite flags are editable in NPC Details and enemy class defaults"),NPCFlag && ClassFlag &&
        NPCFlag->HasAnyPropertyFlags(CPF_Edit) && !NPCFlag->HasAnyPropertyFlags(CPF_DisableEditOnInstance))) return false;
    UWorld* World=UWorld::CreateWorld(EWorldType::Game,false);GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    ON_SCOPE_EXIT {World->DestroyWorld(false);GEngine->DestroyWorldContext(World);};
    FActorSpawnParameters Spawn;Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AActor* NPC=World->SpawnActor<AActor>(NPCClass,FTransform::Identity,Spawn);
    if (!TestNotNull(TEXT("Transient actual enemy NPC"),NPC)) return false;
    TestNotNull(TEXT("Aura component installed once on shared NPC"),NPC->FindComponentByClass<UReditusEliteAuraComponent>());
    auto* Table=NewObject<UDataTable>();Table->RowStruct=FReditusEnemyDefinition::StaticStruct();
    FReditusEnemyDefinition Row;Row.LegacyEnemyActorClass=FSoftClassPath(EnemyClass);Row.ExpReward=20;
    const FName ID(TEXT("EliteSourceProbe"));Table->AddRow(ID,Row);
    auto* Array=FindFProperty<FArrayProperty>(NPCClass,TEXT("TableEnemySpawns"));
    const auto* Struct=Array ? CastField<FStructProperty>(Array->Inner) : nullptr;
    if (!TestNotNull(TEXT("Existing table spawn entry structure"),Struct)) return false;
    FScriptArrayHelper Entries(Array,Array->ContainerPtrToValuePtr<void>(NPC));Entries.Resize(1);
    FStructProperty* EnemyRow=nullptr;
    for (TFieldIterator<FStructProperty> It(Struct->Struct);It;++It)
        if (It->Struct==FDataTableRowHandle::StaticStruct()) EnemyRow=*It;
    if (!TestNotNull(TEXT("Actual spawn entry row handle"),EnemyRow)) return false;
    auto* Handle=EnemyRow->ContainerPtrToValuePtr<FDataTableRowHandle>(Entries.GetRawPtr(0));
    Handle->DataTable=Table;Handle->RowName=ID;
    NPCFlag->SetPropertyValue_InContainer(NPC,false);
    const bool OriginalClassFlag=ClassFlag->GetPropertyValue_InContainer(EnemyClass->GetDefaultObject());
    ON_SCOPE_EXIT {ClassFlag->SetPropertyValue_InContainer(EnemyClass->GetDefaultObject(),OriginalClassFlag);};
    ClassFlag->SetPropertyValue_InContainer(EnemyClass->GetDefaultObject(),false);
    TestFalse(TEXT("Normal definition does not glow"),UReditusEnemyRuntimeLibrary::IsEncounterElite(NPC,Table));
    Row.bIsElite=true;Table->AddRow(ID,Row);
    TestTrue(TEXT("Definition elite flag drives roaming identification"),UReditusEnemyRuntimeLibrary::IsEncounterElite(NPC,Table));
    Row.bIsElite=false;Table->AddRow(ID,Row);
    ClassFlag->SetPropertyValue_InContainer(EnemyClass->GetDefaultObject(),true);
    TestTrue(TEXT("Class elite flag also drives table-backed roaming identification"),UReditusEnemyRuntimeLibrary::IsEncounterElite(NPC,Table));
    ClassFlag->SetPropertyValue_InContainer(EnemyClass->GetDefaultObject(),false);
    NPCFlag->SetPropertyValue_InContainer(NPC,true);
    TestTrue(TEXT("Manual NPC elite flag is an explicit override"),UReditusEnemyRuntimeLibrary::IsEncounterElite(NPC,Table));
    TestEqual(TEXT("Elite identification never changes authored reward"),Table->FindRow<FReditusEnemyDefinition>(ID,TEXT("Elite source test"))->ExpReward,20);

    // A synthetic rendering owner avoids animation/AI/save side effects while using a real loaded flipbook.
    UPaperFlipbook* Flipbook=nullptr;
    for (TObjectIterator<UPaperFlipbook> It;It;++It) if (!It->IsTemplate() && It->GetNumFrames()>0) {Flipbook=*It;break;}
    if (!TestNotNull(TEXT("A project flipbook is loaded"),Flipbook)) return false;
    AActor* Visual=World->SpawnActor<AActor>(AActor::StaticClass(),FTransform::Identity,Spawn);
    auto* Sprite=NewObject<UPaperFlipbookComponent>(Visual,TEXT("Pixel2D"));Visual->AddInstanceComponent(Sprite);
    Visual->SetRootComponent(Sprite);Sprite->RegisterComponent();Sprite->SetFlipbook(Flipbook);Sprite->SetPlaybackPosition(0.f,false);
    auto* Aura=NewObject<UReditusEliteAuraComponent>(Visual);Visual->AddInstanceComponent(Aura);Aura->RegisterComponent();
    auto* OriginalMaterial=Sprite->GetMaterial(0);
    Aura->IsElite=true;Aura->RefreshAura();Aura->RefreshAura();
    TestTrue(TEXT("Installed material renders an elite outline"),Aura->IsAuraVisible());
    TArray<UPaperFlipbookComponent*> Sprites;Visual->GetComponents(Sprites);
    TestEqual(TEXT("Source animation is not duplicated or scaled"),Sprites.Num(),1);
    TArray<UPaperSpriteComponent*> Outlines;Visual->GetComponents(Outlines);
    if (!TestEqual(TEXT("Repeated refresh creates exactly one outline renderer"),Outlines.Num(),1)) return false;
    UPaperSprite* Frame=Flipbook->GetSpriteAtTime(0,true);
    UPaperSprite* Geometry=Outlines[0]->GetSprite();
    if (!TestNotNull(TEXT("Padded frame geometry"),Geometry)) return false;
    TestEqual(TEXT("Full quad leaves room beyond tight sprite geometry"),Geometry->BakedRenderData.Num(),6);
    TestTrue(TEXT("Padding covers glow beyond the original silhouette"),Geometry->GetRenderBounds().BoxExtent.X>Frame->GetRenderBounds().BoxExtent.X && Geometry->GetRenderBounds().BoxExtent.Z>Frame->GetRenderBounds().BoxExtent.Z);
    for (int32 I=0;I<32;++I) Aura->RefreshAura();
    TestTrue(TEXT("Repeated frame reuses its geometry"),Outlines[0]->GetSprite()==Geometry);
    TestTrue(TEXT("Outline renderer uses unit scale"),Outlines[0]->GetRelativeScale3D().Equals(FVector::OneVector));
    Aura->OutlineWidth=5;Aura->RefreshAura();
    TestTrue(TEXT("Width edits rebuild the padded geometry"),Outlines[0]->GetSprite()!=Geometry);
    // A rotated atlas mapping must retain its pivot and UV orientation when padded.
    auto* Rotated=DuplicateObject<UPaperSprite>(Frame,GetTransientPackage());
    Rotated->BakedRenderData={FVector4(0,0,.2f,.4f),FVector4(10,0,.2f,.3f),FVector4(10,10,.3f,.3f)};
    auto* Padded=UReditusEliteAuraComponent::CreateOutlineGeometry(Rotated,3,GetTransientPackage());
    if (!TestNotNull(TEXT("Rotated atlas frame is supported"),Padded)) return false;
    for (const auto& V:Padded->BakedRenderData)
        if (!FMath::IsNearlyEqual(V.Z,.2f+V.Y*.01f,1.e-5f) || !FMath::IsNearlyEqual(V.W,.4f-V.X*.01f,1.e-5f))
        {AddError(FString::Printf(TEXT("Padding changed atlas UV orientation at (%g,%g): (%g,%g)"),V.X,V.Y,V.Z,V.W));break;}
    TestTrue(TEXT("Original sprite material remains intact"),Sprite->GetMaterial(0)==OriginalMaterial);
    Aura->IsElite=false;Aura->RefreshAura();TestFalse(TEXT("Turning elite off hides its aura"),Aura->IsAuraVisible());
    return true;
}
#endif
