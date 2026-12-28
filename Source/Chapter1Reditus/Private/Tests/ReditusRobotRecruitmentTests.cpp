#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../ATB/ReditusHackTargeting.h"
#include "../../Data/ReditusEnemyRows.h"
#include "../../UI/ReditusPartyRosterView.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Misc/Paths.h"
#include "UObject/Script.h"
#include "UObject/StructOnScope.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusRobotRecruitmentTest, "Reditus.Party.RobotRecruitment",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FReditusRobotRecruitmentTest::RunTest(const FString&)
{
    auto* Controller = LoadClass<APlayerController>(nullptr,
        TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGPlayerController.BP_JRPGPlayerController_C"));
    auto* Enemies = LoadObject<UDataTable>(nullptr, *ReditusEnemyRows::CatalogPath(TEXT("DT_Enemies")));
    if (!TestTrue(TEXT("Controller and enemies load"), Controller && Enemies)) return false;
    auto* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("Recruitment world"), World)) return false;
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
    FActorSpawnParameters Spawn;
    Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* PC = World->SpawnActor<APlayerController>(Controller, FTransform::Identity, Spawn);
    if (!TestNotNull(TEXT("Party controller"), PC)) return false;
    auto* Active = FindFProperty<FArrayProperty>(Controller, TEXT("ActivePartyCharacterIDs"));
    auto* Unlocked = FindFProperty<FArrayProperty>(Controller, TEXT("UnlockedPartyCharacterIDs"));
    auto* Capacity = FindFProperty<FIntProperty>(Controller, TEXT("ReserveCapacityOverride"));
    auto* Unlock = PC->FindFunction(TEXT("UnlockCharacterID"));
    auto* CharacterID = Unlock ? FindFProperty<FNameProperty>(Unlock, TEXT("CharacterID")) : nullptr;
    if (!TestTrue(TEXT("Live roster and unlock event"), Active && CastField<FNameProperty>(Active->Inner)
        && Unlocked && CastField<FNameProperty>(Unlocked->Inner) && Capacity && CharacterID)) return false;
    auto& Front = *Active->ContainerPtrToValuePtr<TArray<FName>>(PC);
    const TArray<FName> Starting = { TEXT("Augustus"), TEXT("Caeser"), TEXT("Airloft") };
    Front = Starting;
    *Unlocked->ContainerPtrToValuePtr<TArray<FName>>(PC) = Starting;
    TestEqual(TEXT("Camp starts with no reserves"), UReditusPartyRosterView::GetReserveCharacterIDs(PC).Num(), 0);
    Capacity->SetPropertyValue_InContainer(PC, 0);
    bool CanJoin, Wait, Full, UseActive;
    int32 Extra;
    UReditusPartyRosterView::InspectPartyJoin(PC, TEXT("BucketOfBolts"), CanJoin, Wait, Full, UseActive, Extra);
    TestTrue(TEXT("Full reserve cannot spill into an open active slot"),
        !UReditusPartyRosterView::CanRecruitRobot(PC) && Full && !CanJoin && !UseActive);
    // Camp and Heremus still spawn the original classes. Newer robots can be
    // defined entirely by a table row and share BP_EnemyUnitBase.
    const TMap<FName,FString> Originals = {
        { TEXT("BucketOfBolts"), TEXT("RediitCamp/BP_BucketOfBolts") },
        { TEXT("HeremusHarrier"), TEXT("HeremusEnemyUnits/BP_HeremusHarrier") },
        { TEXT("HeremusRover"), TEXT("HeremusEnemyUnits/BP_HeremusRover") },
        { TEXT("HackedHarrier"), TEXT("BanditCaveEnemyUnits/BP_HackedHarrier") },
        { TEXT("Desmodus"), TEXT("BanditCaveEnemyUnits/BP_Desmodus") }
    };
    TArray<FName> Sources;
    Originals.GenerateKeyArray(Sources);
    for (FName EnemyID : Enemies->GetRowNames())
    {
        const auto* Row = Enemies->FindRow<FReditusEnemyDefinition>(EnemyID, TEXT("Recruitment catalog"));
        if (Row && (!Row->RecruitedUnit.IsNull() || !Row->RecruitedUnitID.IsNone())) Sources.AddUnique(EnemyID);
    }
    auto LoadEnemy = [](const FString& Path)
    {
        const FString Name = FPaths::GetCleanFilename(Path);
        return LoadClass<AActor>(nullptr, *FString::Printf(
            TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/EnemyUnits/%s.%s_C"), *Path, *Name));
    };
    Capacity->SetPropertyValue_InContainer(PC, Sources.Num()-1);
    FEditorScriptExecutionGuard ScriptGuard;
    int32 Count = 0;
    for (FName ID : Sources)
    {
        const auto* Row = Enemies->FindRow<FReditusEnemyDefinition>(ID, TEXT("Recruitment test"), false);
        const auto* Path = Originals.Find(ID);
        const bool TableOnly = !Path && Row && Row->LegacyEnemyActorClass.IsNull();
        UClass* Class = Path ? LoadEnemy(*Path) : TableOnly ? LoadEnemy(TEXT("BP_EnemyUnitBase"))
            : Row->LegacyEnemyActorClass.TryLoadClass<AActor>();
        if (!TestNotNull(ID.ToString(), Class)) return false;
        auto* Enemy = World->SpawnActor<AActor>(Class, FTransform::Identity, Spawn);
        auto* Recruit = FindFProperty<FNameProperty>(Class, TEXT("RecruitedUnit"));
        if (!TestTrue(TEXT("Enemy and recruit field"), Enemy && Recruit)) return false;
        const FName Member = Row ? ReditusEnemyRows::ResolveName(Row->RecruitedUnit, TEXT("DT_PartyMembers"), Row->RecruitedUnitID) : ID;
        const FString Source = ID.ToString();
        TestFalse(Source + TEXT(" has a valid party member"), Member.IsNone());
        if (Path) TestEqual(Source + TEXT(" maps to its own recruit"), Member, ID);
        if (TableOnly)
        {
            const auto Kind = ReditusHackTargeting::FindEnumField(Enemy, TEXT("E_EnemyClass"), TEXT("E_EnemyClass"));
            const auto* Key = FindFProperty<FNameProperty>(Class, TEXT("EnemyID"));
            if (!TestTrue(TEXT("Registered robot fields"), Kind.Number && Key && Row->EnemyClass == EReditusEnemyClass::Robotic)) return false;
            Key->SetPropertyValue_InContainer(Enemy, ID);
            Kind.Number->SetIntPropertyValue(Kind.Field->ContainerPtrToValuePtr<void>(Enemy), uint64(0));
            ReditusHackTargeting::PrepareRecruit(Enemy);
        }
        TestEqual(Source + TEXT(" has the correct recruit on spawn"), Recruit->GetPropertyValue_InContainer(Enemy), Member);
        TestTrue(Source + TEXT(" is eligible before recruitment"), ReditusHackTargeting::CanChooseTarget(Enemy, PC));
        Recruit->SetPropertyValue_InContainer(Enemy, NAME_None);
        TestFalse(TEXT("Missing recruit cannot start a deal"), ReditusHackTargeting::CanChooseTarget(Enemy, PC));
        ReditusHackTargeting::PrepareRecruit(Enemy);
        const FName Resolved = Recruit->GetPropertyValue_InContainer(Enemy);
        TestEqual(Source + TEXT(" recovers its recruit from a blank spawn"), Resolved, Member);
        TestTrue(Source + TEXT(" fits with an open active slot"), UReditusPartyRosterView::CanRecruitRobot(PC));
        TArray<FName> Choices;
        TestTrue(TEXT("No promotion before acceptance"), UReditusPartyRosterView::PendingRobot(PC, Choices).IsNone());
        TestEqual(TEXT("Targeting alone grants no recruit"), UReditusPartyRosterView::GetReserveCharacterIDs(PC).Num(), Count);
        FStructOnScope Params(Unlock);
        CharacterID->SetPropertyValue_InContainer(Params.GetStructMemory(), Resolved);
        PC->ProcessEvent(Unlock, Params.GetStructMemory());
        const auto Reserve = UReditusPartyRosterView::GetReserveCharacterIDs(PC);
        ++Count;
        TestEqual(TEXT("One new reserve"), Reserve.Num(), Count);
        TestTrue(Source + TEXT(" stays off the front line"), Reserve.Contains(Member) && Front == Starting);
        TestFalse(TEXT("Already recruited robot cannot be targeted again"), ReditusHackTargeting::CanChooseTarget(Enemy, PC));
        AddInfo(FString::Printf(TEXT("%s -> %s, reserve %d"), *Source, *Resolved.ToString(), Reserve.Num()));
    }
    TArray<FName> Choices;
    const FName NewRobot = UReditusPartyRosterView::PendingRobot(PC, Choices);
    if (!TestTrue(TEXT("Only previous reserves can move"), !NewRobot.IsNone() &&
        Choices.Num() == Count-1 && !Choices.Contains(NewRobot) && Choices.Num() > 1)) return false;
    TestFalse(TEXT("New recruit cannot take the active slot"), UReditusPartyRosterView::PromoteForRobot(PC, NewRobot, NewRobot));
    const FName Selected = Choices[1];
    TestTrue(TEXT("Player promotes the selected ally"), UReditusPartyRosterView::PromoteForRobot(PC, NewRobot, Selected));
    const auto Final = UReditusPartyRosterView::GetReserveCharacterIDs(PC);
    TestTrue(TEXT("Four active with stable leader"), Front.Num() == 4 && Front[0] == Starting[0] && Front.Last() == Selected);
    TestTrue(TEXT("New robot takes freed reserve slot"), Final.Num() == Count-1 && Final.Contains(NewRobot) && !Final.Contains(Selected));
    TestFalse(TEXT("Eight occupied slots block a new negotiation"), UReditusPartyRosterView::CanRecruitRobot(PC));
    TestTrue(TEXT("No second promotion"), UReditusPartyRosterView::PendingRobot(PC, Choices).IsNone());
    TestFalse(TEXT("Repeating the choice has no effect"), UReditusPartyRosterView::PromoteForRobot(PC, NewRobot, Selected));
    return true;
}
#endif
