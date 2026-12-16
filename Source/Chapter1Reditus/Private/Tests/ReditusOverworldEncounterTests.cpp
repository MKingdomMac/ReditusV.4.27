#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../Overworld/ReditusOverworldEncounterComponent.h"
#include "../../Overworld/ReditusFieldRules.h"
#include "AIController.h"
#include "AISystem.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BlackboardData.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Bool.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Enum.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISense_Sight.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "UObject/Script.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusFieldLessonTest,"Reditus.Overworld.LeaderAndAmbushRetry",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FReditusFieldLessonTest::RunTest(const FString&)
{
    using namespace ReditusField;
    TestFalse(TEXT("Earlier sites do not open Bandit Cave"),BarracksDiscovered({TEXT("Heremus")}));
    TestTrue(TEXT("Discovery also unlocks return visits"),BarracksDiscovered({TEXT("Heremus"),TEXT("Bandit Cave Barracks")}));
    for (const TCHAR* Unit:{TEXT("Augustus"),TEXT("Airloft"),TEXT("Caeser"),TEXT("Odin"),TEXT("Macy"),
        TEXT("BucketofBolts"),TEXT("Harrier"),TEXT("HackedHarrier"),TEXT("Desmodius"),TEXT("Rover")})
    {
        const FName Marker=MarkerForPawn(*FString::Printf(TEXT("BP_%sCharacter_C"),Unit));
        const FString Name=TEXT("T_Leader_")+Marker.ToString();
        auto* Asset=LoadObject<UTexture2D>(nullptr,*(TEXT("/Game/Art/Interface/Leaders/")+Name+TEXT(".")+Name));
        TestTrue(*Name,Asset && Asset->Filter==TF_Nearest && Asset->GetSizeX()==Asset->GetSizeY());
    }
    TArray<FName> Roster={TEXT("Augustus"),TEXT("Caeser"),TEXT("Airloft")}, Cycle;
    TestEqual(TEXT("Lesson goes directly to Airloft"),NextLeader(Roster,Cycle,true),FName(TEXT("Airloft")));
    for (FName Expected : {FName(TEXT("Caeser")),FName(TEXT("Airloft")),FName(TEXT("Augustus"))})
    {
        const auto Next=NextLeader(Roster,Cycle,false);
        if (!TestEqual(TEXT("Cycle includes each member once"),Next,Expected)) return false;
        Roster.Swap(0,Roster.IndexOfByKey(Next));
    }
    Roster.Remove(TEXT("Caeser"));
    TestEqual(TEXT("Two member party"),NextLeader(Roster,Cycle,false),FName(TEXT("Airloft")));
    Roster.Swap(0,1);
    TestTrue(TEXT("Already Airloft"),NextLeader(Roster,Cycle,true).IsNone());
    TestEqual(TEXT("Return to Augustus"),NextLeader(Roster,Cycle,false),FName(TEXT("Augustus")));
    Roster.SetNum(1);
    TestTrue(TEXT("Solo party"),NextLeader(Roster,Cycle,false).IsNone());
    FRearRun Run;
    const FVector Start(100,200,30), Target(100,700,30);
    Run.Begin(Start,Target);
    TestFalse(TEXT("Steering allowed"),Run.NeedsRetry(Start+FVector(35,185,0),Target));
    TestFalse(TEXT("Small correction allowed"),Run.NeedsRetry(Start+FVector(35,165,0),Target));
    TestTrue(TEXT("Retreat halfway through"),Run.NeedsRetry(Start+FVector(0,90,0),Target));
    Run.Begin(Start,Target);
    TestFalse(TEXT("Return point is stable"),Run.NeedsRetry(Start,Target));
    TestTrue(TEXT("Leaving sideways"),Run.NeedsRetry(Start+FVector(145,100,0),Target));
    TestTrue(TEXT("Passing the enemy"),Run.NeedsRetry(Target+FVector(0,50,0),Target));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusOverworldEncounterTest,"Reditus.Overworld.CloakAndRearAmbush",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FReditusOverworldEncounterTest::RunTest(const FString& Parameters)
{
    const auto Rear=[](FVector Player) { return UReditusOverworldEncounterComponent::IsInsideRearApproach(
        FVector::ZeroVector,FVector::ForwardVector,Player,180.f,75.f,90.f); };
    TestTrue(TEXT("Rear contact starts within the larger approach range"),Rear(FVector(-160,0,0)));
    TestTrue(TEXT("Rear diagonal is forgiving"),Rear(FVector(-70,120,0)));
    TestFalse(TEXT("Frontal approach is never an ambush"),Rear(FVector(100,0,0)));
    TestFalse(TEXT("Pure side approach is not behind"),Rear(FVector(0,100,0)));
    TestFalse(TEXT("A distant enemy is not ambushed"),Rear(FVector(-181,0,0)));
    TestFalse(TEXT("Another floor is not ambushed"),Rear(FVector(-100,0,91)));
    TestFalse(TEXT("Coincident centres do not invent a facing"),Rear(FVector::ZeroVector));
    TestTrue(TEXT("Rear check follows a rotated enemy"),UReditusOverworldEncounterComponent::IsInsideRearApproach(
        FVector(300,400,0),FVector::RightVector,FVector(300,250,0),180,75,90));

    UWorld* World=UWorld::CreateWorld(EWorldType::Game,false);
    if (!TestNotNull(TEXT("Isolated overworld fixture"),World)) return false;
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
    World->CreateAISystem();
    if (!TestNotNull(TEXT("Fixture AI system initializes blackboard memory"),UAISystem::GetCurrentSafe(World))) return false;
    FActorSpawnParameters Spawn; Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    FEditorScriptExecutionGuard Scripts;
    for (const TCHAR* Path:{
        TEXT("/Game/OverworldBlueprints/AIControllers/OverheadEnemyAI/MediumSpeed/AIControllerMediumSpeed.AIControllerMediumSpeed_C"),
        TEXT("/Game/OverworldBlueprints/AIControllers/OverheadEnemyAI/FastSpeed/AIControllerFastSpeed.AIControllerFastSpeed_C")})
    {
        UClass* Class=LoadClass<AAIController>(nullptr,Path);
        if (!TestNotNull(TEXT("Actual overworld controller loads"),Class)) return false;
        auto* Controller=World->SpawnActor<AAIController>(Class,FTransform::Identity,Spawn);
        if (!TestNotNull(TEXT("Actual controller spawns"),Controller)) return false;
        auto* Data=NewObject<UBlackboardData>(Controller);
        auto AddKey=[&](FName Name,UBlackboardKeyType* Type) { FBlackboardEntry Entry; Entry.EntryName=Name; Entry.KeyType=Type; Data->Keys.Add(Entry); };
        AddKey(TEXT("CanSeePlayer"),NewObject<UBlackboardKeyType_Bool>(Data));
        AddKey(TEXT("TargetLocation"),NewObject<UBlackboardKeyType_Vector>(Data));
        AddKey(TEXT("ChaseStatus"),NewObject<UBlackboardKeyType_Enum>(Data));
        UBlackboardComponent* Board=nullptr;
        if (!TestTrue(TEXT("Fixture uses controller's real blackboard"),Controller->UseBlackboard(Data,Board) && Board)) return false;
        // These unplayed Blueprint actors can also own an SCS blackboard that
        // RunBehaviorTree normally initializes before the old helper reads it.
        TInlineComponentArray<UBlackboardComponent*> Boards(Controller);
        for (auto* Other:Boards) if (Other!=Board) Other->InitializeBlackboard(*Data);
        Board->SetValueAsBool(TEXT("CanSeePlayer"),true); Board->SetValueAsVector(TEXT("TargetLocation"),FVector(500,500,0));
        Board->SetValueAsEnum(TEXT("ChaseStatus"),2);
        TestTrue(TEXT("Fixture has active sight before cloaking"),Board->GetValueAsBool(TEXT("CanSeePlayer")));
        TestTrue(TEXT("Fixture remembers a valid destination before cloaking"),FAISystem::IsValidLocation(Board->GetValueAsVector(TEXT("TargetLocation"))));
        TestEqual(TEXT("Fixture is chasing before cloaking"),Board->GetValueAsEnum(TEXT("ChaseStatus")),uint8(2));
        auto* Seen=FindFProperty<FBoolProperty>(Class,TEXT("IsSeen"));
        auto* Cloaked=FindFProperty<FBoolProperty>(Class,TEXT("PlayerIsCloaked"));
        UFunction* Event=Controller->FindFunction(TEXT("Cloaked"));
        if (!TestTrue(TEXT("Original editable cloak event and flags remain"),Seen && Cloaked && Event)) return false;
        Seen->SetPropertyValue_InContainer(Controller,true);
        auto Invoke=[&](bool Value)
        {
            FStructOnScope Args(Event);
            for (TFieldIterator<FProperty> It(Event); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
                if (auto* P=CastField<FBoolProperty>(*It)) P->SetPropertyValue_InContainer(Args.GetStructMemory(),Value);
            Controller->ProcessEvent(Event,Args.GetStructMemory());
        };
        Invoke(true);
        TestTrue(TEXT("Original cloak event sets its Blueprint flag"),Cloaked->GetPropertyValue_InContainer(Controller));
        TestFalse(TEXT("Cloak clears local sight"),Seen->GetPropertyValue_InContainer(Controller));
        TestFalse(TEXT("Cloak clears blackboard sight"),Board->GetValueAsBool(TEXT("CanSeePlayer")));
        TestFalse(TEXT("Cloak forgets the old destination"),FAISystem::IsValidLocation(Board->GetValueAsVector(TEXT("TargetLocation"))));
        TestEqual(TEXT("Cloak exits remembered chase/search"),Board->GetValueAsEnum(TEXT("ChaseStatus")),uint8(0));
        Invoke(false);
        TestFalse(TEXT("Original decloak event clears its flag"),Cloaked->GetPropertyValue_InContainer(Controller));
        TestFalse(TEXT("Decloak waits for fresh sight instead of forcing detection"),Board->GetValueAsBool(TEXT("CanSeePlayer")));

        auto* Enemy=World->SpawnActor<ACharacter>(ACharacter::StaticClass(),FTransform::Identity,Spawn);
        auto* Player=World->SpawnActor<ACharacter>(ACharacter::StaticClass(),FTransform::Identity,Spawn);
        Controller->Possess(Enemy);
        auto* Encounter=NewObject<UReditusOverworldEncounterComponent>(Enemy);
        Encounter->RegisterComponent();
        Encounter->RequireClearPath=false;
        Encounter->RearApproachRange=60.f;
        auto* Sight=Controller->FindComponentByClass<UAIPerceptionComponent>();
        if (!TestNotNull(TEXT("Patrol has a sight component"),Sight)) return false;
        const auto CanSee=[&](){return Sight->GetPerceptionFilter().ShouldRespondToChannel(UAISense::GetSenseID<UAISense_Sight>());};
        auto Approach=[&](float X,float Speed)
        {
            Player->SetActorLocation(FVector(X,0,0));
            Player->GetCharacterMovement()->Velocity=FVector(Speed,0,0);
            Encounter->UpdateClosingRun(Player);
        };
        Encounter->LastMovingFacing=FVector::ForwardVector;
        Approach(74,-490);
        TestTrue(TEXT("Frontal approach retains detection"),CanSee());
        TestFalse(TEXT("Frontal contact is ordinary"),Encounter->IsRearAmbush(Player));
        Approach(-304,700);
        TestFalse(TEXT("Unseen rear sprint protects against an early sight turn"),CanSee());
        TestFalse(TEXT("Protection alone does not start a battle"),Encounter->IsRearAmbush(Player));
        Encounter->LastMovingFacing=-FVector::ForwardVector;
        Approach(-244,700);
        TestFalse(TEXT("A turning patrol has a reaction window"),CanSee());
        Approach(-74,700);
        TestTrue(TEXT("Contact after a last-second turn is a rear entry"),Encounter->IsRearAmbush(Player));
        Encounter->LastRearTime-=.51;
        Approach(-74,700);
        TestTrue(TEXT("Sight returns when grace expires"),CanSee());
        TestFalse(TEXT("Stale rear approach is rejected"),Encounter->IsRearAmbush(Player));
        Encounter->LastMovingFacing=FVector::ForwardVector;
        Approach(-300,700);
        Approach(-245,-490);
        TestTrue(TEXT("Retreat restores sight"),CanSee());
        Seen->SetPropertyValue_InContainer(Controller,true);
        Approach(-245,490);
        TestTrue(TEXT("A chase stays active"),CanSee());
        Seen->SetPropertyValue_InContainer(Controller,false);
        Approach(-210,490);
        Invoke(true);
        TestFalse(TEXT("Cloak retains ownership of sight"),CanSee());
        Invoke(false);
        TestTrue(TEXT("Cloak release restores sight"),CanSee());
        Encounter->GuideApproach(true,FVector::ForwardVector);
        Player->SetActorLocation(FVector(-91,0,0));
        TestTrue(TEXT("Guided rear reaches contact before the normal trigger"),Encounter->IsRearAmbush(Player));
        Player->SetActorLocation(FVector(-112,0,0));
        TestFalse(TEXT("Legacy range does not start distant fights"),Encounter->IsRearAmbush(Player));
        Enemy->Destroy();
        Player->Destroy();
    }
    return true;
}
#endif
