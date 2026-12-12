#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../Overworld/ReditusDefenseEncounter.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Components/SceneComponent.h"
#include "GameFramework/DefaultPawn.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "UObject/StructOnScope.h"
#include "UObject/Script.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusDefenseDraftTest,"Reditus.Defense.ReserveDraft",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FReditusDefenseDraftTest::RunTest(const FString&)
{
    auto* Draft=NewObject<UReditusDefenseDraft>();
    const TArray<FName> Active={TEXT("Odin"),TEXT("Augustus")};
    const TArray<FName> Reserves={TEXT("Odin"),TEXT("R1"),TEXT("R2"),TEXT("R1"),NAME_None};
    Draft->Initialize(Reserves,Active,2);
    FText Reason;
    TestEqual(TEXT("Always starts with three empty squads"),Draft->Squads.Num(),3);
    for (const auto& Squad:Draft->Squads) TestEqual(TEXT("No automatic draft assignment"),Squad.Units.Num(),0);
    TestEqual(TEXT("Active and duplicate IDs excluded"),Draft->Eligible.Num(),2);
    TestEqual(TEXT("Insufficient reserves report exact shortage"),Draft->AdditionalUnitsNeeded(),1);
    TestFalse(TEXT("Insufficient reserves cannot start"),Draft->Validate(Reason));
    TestTrue(TEXT("Shortage is explained to player"),!Reason.IsEmpty());
    TestFalse(TEXT("Active party unit cannot be drafted"),Draft->Assign(TEXT("Odin"),0));
    Draft->Initialize({TEXT("R1"),TEXT("R2"),TEXT("R3"),TEXT("R4")},Active,2);
    TestTrue(TEXT("Assign eligible reserve"),Draft->Assign(TEXT("R1"),0));
    TestFalse(TEXT("Same unit cannot fill another squad"),Draft->Assign(TEXT("R1"),1));
    TestTrue(TEXT("Second member fits configured size"),Draft->Assign(TEXT("R2"),0));
    TestFalse(TEXT("Maximum size enforced"),Draft->Assign(TEXT("R3"),0));
    TestFalse(TEXT("Empty squads block start"),Draft->Validate(Reason));
    TestTrue(TEXT("Reserve can be unassigned"),Draft->Remove(TEXT("R2")));
    TestTrue(TEXT("Unassigned reserve can move to different squad"),Draft->Assign(TEXT("R2"),1));
    TestTrue(TEXT("Third squad filled"),Draft->Assign(TEXT("R3"),2));
    TestTrue(TEXT("Three unique nonempty squads can start"),Draft->Validate(Reason));
    Draft->Squads[2].Units.Add(TEXT("R1"));
    TestFalse(TEXT("Direct Blueprint edits are revalidated for duplicates"),Draft->Validate(Reason));
    Draft->Initialize({TEXT("R1"),TEXT("R2"),TEXT("R3")},Active,1);
    for (int32 I=0;I<3;++I) TestTrue(TEXT("Configurable one-unit squads"),Draft->Assign(Draft->Eligible[I],I));
    TestTrue(TEXT("One-unit squads are valid"),Draft->Validate(Reason));
    TestEqual(TEXT("Input roster membership and order unchanged"),Reserves[0],FName(TEXT("Odin")));
    TestEqual(TEXT("Input active party order unchanged"),Active[1],FName(TEXT("Augustus")));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusDefenseRoutesTest,"Reditus.Defense.FixedSquadsAndRoutes",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FReditusDefenseRoutesTest::RunTest(const FString&)
{
    auto* Instance=NewObject<UGameInstance>(GEngine);Instance->InitializeStandalone();auto* World=Instance->GetWorld();
    ON_SCOPE_EXIT { Instance->Shutdown();World->DestroyWorld(false);GEngine->DestroyWorldContext(World); };
    auto* PCClass=LoadClass<APlayerController>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGPlayerController.BP_JRPGPlayerController_C"));
    auto* PC=World->SpawnActor<APlayerController>(PCClass);
    if (!TestNotNull(TEXT("Original project player controller"),PC)) return false;
    const TArray<FName> Active={TEXT("Odin"),TEXT("Airloft"),TEXT("Caeser"),TEXT("Augustus")};
    const TArray<FName> Unlocked={TEXT("Odin"),TEXT("Airloft"),TEXT("Caeser"),TEXT("Augustus"),TEXT("HeremusRover")};
    auto Set=[&](FName Name,const TArray<FName>& Value)
    {
        auto* P=FindFProperty<FArrayProperty>(PCClass,Name);if (!P) return false;
        auto* Element=CastField<FNameProperty>(P->Inner);if (!Element) return false;
        FScriptArrayHelper A(P,P->ContainerPtrToValuePtr<void>(PC));A.EmptyAndAddValues(Value.Num());
        for (int32 I=0;I<Value.Num();++I) Element->SetPropertyValue(A.GetRawPtr(I),Value[I]);return true;
    };
    auto Read=[&](FName Name)
    { const auto* P=FindFProperty<FArrayProperty>(PCClass,Name);return P ? *P->ContainerPtrToValuePtr<TArray<FName>>(PC) : TArray<FName>(); };
    if (!TestTrue(TEXT("Stable roster fields"),Set(TEXT("ActivePartyCharacterIDs"),Active) && Set(TEXT("UnlockedPartyCharacterIDs"),Unlocked))) return false;
    auto* Original=World->SpawnActor<ADefaultPawn>();PC->Possess(Original);
    auto* ResultEnum=LoadObject<UEnum>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/E_BattleResult.E_BattleResult"));
    const FString Victory=ResultEnum ? ResultEnum->GetDisplayNameTextByValue(ResultEnum->GetValueByNameString(TEXT("NewEnumerator0"))).ToString() : FString();
    TestTrue(TEXT("Battle result hook uses the authored victory entry"),Victory.Contains(TEXT("Win")) || Victory.Contains(TEXT("Won")) || Victory.Contains(TEXT("Victory")));
    for (int32 Breach=0;Breach<4;++Breach)
    {
        auto* Encounter=World->SpawnActor<AReditusDefenseEncounter>();Encounter->ShowSquadControls=false;
        Encounter->FixedSquads[0].Units={TEXT("Odin")};Encounter->FixedSquads[1].Units={TEXT("Airloft")};Encounter->FixedSquads[2].Units={TEXT("Augustus")};
        auto* Goal=World->SpawnActor<AActor>();Goal->SetActorLocation(FVector(1000,0,0));Encounter->Objective=Goal;
        TArray<AActor*> Enemies;
        for (int32 I=0;I<3;++I)
        {
            auto* Enemy=World->SpawnActor<AActor>();
            // AActor without a root cannot be moved. Add a real scene root for the route fixture.
            auto* Root=NewObject<USceneComponent>(Enemy);Enemy->SetRootComponent(Root);Root->RegisterComponent();
            Enemy->SetActorLocation(FVector(-1000,(I-1)*500.f,0));Enemies.Add(Enemy);
            Encounter->Routes[I].Attackers={Enemy};Encounter->Routes[I].AdvanceSpeed=100.f;
        }
        auto* GoalRoot=NewObject<USceneComponent>(Goal);Goal->SetRootComponent(GoalRoot);GoalRoot->RegisterComponent();Goal->SetActorLocation(FVector(1000,0,0));
        TestTrue(TEXT("Fixed squads start directly"),Encounter->RequestStart(PC));
        if (!TestTrue(TEXT("Encounter is running"),Encounter->State==EReditusDefenseState::Running)) return false;
        TestNull(TEXT("Fixed mode never opens draft"),Encounter->Draft);
        TestTrue(TEXT("First battle roster is encounter-local"),UReditusDefenseLibrary::GetBattlePartyIDs(PC)==Encounter->FixedSquads[0].Units);
        const FVector Before0=Enemies[0]->GetActorLocation(),Before1=Enemies[1]->GetActorLocation(),Before2=Enemies[2]->GetActorLocation();
        Encounter->Tick(0.5f);
        TestTrue(TEXT("Route 1 advances"),Enemies[0]->GetActorLocation()!=Before0);
        TestTrue(TEXT("Route 2 advances simultaneously"),Enemies[1]->GetActorLocation()!=Before1);
        TestTrue(TEXT("Route 3 advances simultaneously"),Enemies[2]->GetActorLocation()!=Before2);
        TestTrue(TEXT("Can switch to squad 3"),Encounter->SwitchSquad(2));
        TestTrue(TEXT("Can switch to squad 2"),Encounter->SwitchSquad(1));
        TestTrue(TEXT("Selected squad supplies battle IDs"),UReditusDefenseLibrary::GetBattlePartyIDs(PC)==TArray<FName>({TEXT("Airloft")}));
        TestTrue(TEXT("Active party membership and order unchanged during defense"),Read(TEXT("ActivePartyCharacterIDs"))==Active);
        TestTrue(TEXT("Reserve roster membership and order unchanged during defense"),Read(TEXT("UnlockedPartyCharacterIDs"))==Unlocked);
        // Actual patched removal function must not permanently remove a defense casualty.
        if (auto* Remove=PC->FindFunction(TEXT("RemovePartyUnitID")))
        {
            FStructOnScope Args(Remove);
            for (TFieldIterator<FProperty> It(Remove);It && It->HasAnyPropertyFlags(CPF_Parm);++It)
                if (auto* ID=CastField<FNameProperty>(*It)) ID->SetPropertyValue_InContainer(Args.GetStructMemory(),TEXT("Odin"));
            FEditorScriptExecutionGuard Scripts;PC->ProcessEvent(Remove,Args.GetStructMemory());
        }
        TestTrue(TEXT("Defense casualty cannot change normal membership"),Read(TEXT("UnlockedPartyCharacterIDs"))==Unlocked && Read(TEXT("ActivePartyCharacterIDs"))==Active);
        if (Breach<3)
        {
            Enemies[Breach]->SetActorLocation(Goal->GetActorLocation());Encounter->Tick(0.01f);
            TestTrue(*FString::Printf(TEXT("Breach on route %d fails regardless of selected squad"),Breach+1),Encounter->State==EReditusDefenseState::Failed);
        }
        else
        {
            for (auto* Enemy:Enemies) Encounter->MarkAttackerDefeated(Enemy);
            TestTrue(TEXT("Defeating all attackers succeeds"),Encounter->State==EReditusDefenseState::Succeeded);
        }
        Encounter->Tick(0.01f);
        TestEqual(TEXT("Original pawn restored after encounter"),PC->GetPawn(),static_cast<APawn*>(Original));
        TestTrue(TEXT("Normal battle roster restored"),UReditusDefenseLibrary::GetBattlePartyIDs(PC)==Active);
        TestTrue(TEXT("Active membership/order preserved after defense"),Read(TEXT("ActivePartyCharacterIDs"))==Active);
        TestTrue(TEXT("Unlocked membership/order preserved after defense"),Read(TEXT("UnlockedPartyCharacterIDs"))==Unlocked);
        Encounter->Destroy();for (auto* Enemy:Enemies) Enemy->Destroy();Goal->Destroy();
    }
    return true;
}
#endif
