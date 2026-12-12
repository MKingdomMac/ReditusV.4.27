#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../Overworld/ReditusOverworldEncounterComponent.h"
#include "AIController.h"
#include "AISystem.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BlackboardData.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Bool.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Enum.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "UObject/Script.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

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
    }
    return true;
}
#endif
