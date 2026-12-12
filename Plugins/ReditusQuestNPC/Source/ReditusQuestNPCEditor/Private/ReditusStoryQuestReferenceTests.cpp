#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "ReditusStoryQuestReferences.h"
#include "ReditusStoryQuestLibrary.h"
#include "ReditusQuestSubsystem.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "K2Node_CallFunction.h"
#include "K2Node_CustomEvent.h"
#include "K2Node_VariableSet.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "UObject/Script.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusStoryQuestReferenceTest,"Reditus.Quests.StoryMigration.CompiledReferencesAndNotice",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FReditusStoryQuestReferenceTest::RunTest(const FString& Parameters)
{
    const auto Quest=ReditusStoryQuestReferences::FindMigratedQuest(TEXT("Story_MainQuests_AugustusGoesHomeQuestBp"));
    if (!TestNotNull(TEXT("Mountain2 quest resolves through its exact migration row"),Quest.DataTable)) return false;
    TStrongObjectPtr<UGameInstance> Instance(NewObject<UGameInstance>(GEngine));
    Instance->InitializeStandalone(FName(*FString::Printf(TEXT("ReditusQuestReference_%s"),*FGuid::NewGuid().ToString(EGuidFormats::Digits))));
    UWorld* World=Instance->GetWorld();
    ON_SCOPE_EXIT { Instance->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false); };
    auto* System=Instance->GetSubsystem<UReditusQuestSubsystem>();
    if (!TestNotNull(TEXT("Isolated quest runtime"),System)) return false;
    FEditorScriptExecutionGuard Scripts;
    for (int32 Split=0;Split<2;++Split)
    {
        System->ResetQuestStateForNewGame();
        TStrongObjectPtr<UBlueprint> BP(FKismetEditorUtilities::CreateBlueprint(AActor::StaticClass(),GetTransientPackage(),
            MakeUniqueObjectName(GetTransientPackage(),UBlueprint::StaticClass(),TEXT("QuestReferenceFixture")),
            BPTYPE_Normal,UBlueprint::StaticClass(),UBlueprintGeneratedClass::StaticClass()));
        if (!TestTrue(TEXT("Fixture Blueprint has an event graph"),BP.IsValid() && BP->UbergraphPages.Num())) return false;
        FEdGraphPinType Bool;Bool.PinCategory=UEdGraphSchema_K2::PC_Boolean;
        if (!TestTrue(TEXT("Fixture retains the real AddStoryQuest result"),FBlueprintEditorUtils::AddMemberVariable(BP.Get(),TEXT("Started"),Bool))) return false;
        auto* Graph=BP->UbergraphPages[0];const auto* Schema=CastChecked<UEdGraphSchema_K2>(Graph->GetSchema());
        auto* Event=NewObject<UK2Node_CustomEvent>(Graph);Graph->AddNode(Event,false,false);Event->CreateNewGuid();
        Event->CustomFunctionName=TEXT("TryStart");Event->AllocateDefaultPins();
        auto* Call=NewObject<UK2Node_CallFunction>(Graph);Graph->AddNode(Call,false,false);Call->CreateNewGuid();
        Call->SetFromFunction(UReditusStoryQuestLibrary::StaticClass()->FindFunctionByName(TEXT("AddStoryQuest")));Call->AllocateDefaultPins();
        auto* Set=NewObject<UK2Node_VariableSet>(Graph);Graph->AddNode(Set,false,false);Set->CreateNewGuid();
        Set->VariableReference.SetSelfMember(TEXT("Started"));Set->AllocateDefaultPins();
        auto Connect=[&](UEdGraphPin* A,UEdGraphPin* B) { return TestTrue(TEXT("Fixture graph connection"),A && B && Schema->TryCreateConnection(A,B)); };
        if (!Connect(Event->FindPin(UEdGraphSchema_K2::PN_Then),Call->FindPin(UEdGraphSchema_K2::PN_Execute)) ||
            !Connect(Call->FindPin(UEdGraphSchema_K2::PN_Then),Set->FindPin(UEdGraphSchema_K2::PN_Execute)) ||
            !Connect(Call->FindPin(UEdGraphSchema_K2::PN_ReturnValue),Set->FindPin(TEXT("Started")))) return false;
        auto* Input=Call->FindPin(TEXT("Quest"));
        Input->DefaultValue=TEXT("(DataTable=None,RowName=\"Story_MainQuests_AugustusGoesHomeQuestBp\")");
        if (Split)
        {
            Schema->SplitPin(Input,false);
            // Reproduce Mountain2's post-restart row loss while preserving the
            // original migrated parent identity for checked recovery.
            for (auto* Child:Input->SubPins) if (Child->PinName==TEXT("Quest_RowName")) Schema->TrySetDefaultValue(*Child,TEXT("None"));
        }
        TestFalse(TEXT("Old migrated missing-table input is rejected"),ReditusStoryQuestReferences::Inspect(Input).Valid);
        const auto Recovered=ReditusStoryQuestReferences::RecoverMigratedQuest(Input);
        TestTrue(TEXT("Recovery uses the exact original migration identity"),Recovered==Quest);
        FString Error;if (!TestTrue(TEXT("Repair a literal or reloaded split input: ")+Error,ReditusStoryQuestReferences::Write(Input,Recovered,Error))) return false;
        TestEqual(TEXT("Editable values use the persistent Make handle form"),Input->SubPins.Num(),0);
        FKismetEditorUtilities::CompileBlueprint(BP.Get());
        if (!TestTrue(TEXT("Repaired real Blueprint compiles"),BP->Status!=BS_Error)) return false;
        TestTrue(TEXT("Reference survives Blueprint compilation"),ReditusStoryQuestReferences::Inspect(Call->FindPin(TEXT("Quest"))).Valid);
        FActorSpawnParameters Spawn;Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* Actor=World->SpawnActor<AActor>(BP->GeneratedClass,FTransform::Identity,Spawn);
        if (!TestNotNull(TEXT("Compiled graph actor"),Actor)) return false;
        UFunction* Function=Actor->FindFunction(TEXT("TryStart"));
        if (!TestNotNull(TEXT("Compiled entry point"),Function)) return false;
        Actor->ProcessEvent(Function,nullptr);
        auto* Started=FindFProperty<FBoolProperty>(Actor->GetClass(),TEXT("Started"));
        TestTrue(TEXT("Compiled AddStoryQuest returns success"),Started && Started->GetPropertyValue_InContainer(Actor));
        FReditusQuestSnapshot Snapshot;
        TestTrue(TEXT("Mountain2 quest exists in the runtime"),System->ReadQuest(Quest,Snapshot));
        TestEqual(TEXT("Mountain2 quest is active"),Snapshot.State,EReditusQuestState::Active);
        auto* Notices=FindFProperty<FArrayProperty>(System->GetClass(),TEXT("PendingHUDNotices"));
        const auto* Queue=Notices ? Notices->ContainerPtrToValuePtr<TArray<FReditusQuestNotification>>(System) : nullptr;
        TestTrue(TEXT("Compiled start queues the correct Added notification"),Queue && Queue->ContainsByPredicate([&](const FReditusQuestNotification& N)
            { return N.Quest==Quest && N.Kind==EReditusQuestNoticeKind::Added && !N.Title.IsEmpty(); }));
        // A second execution must not duplicate either the quest or Added notice.
        const int32 Before=Queue ? Queue->Num() : 0;Actor->ProcessEvent(Function,nullptr);
        TestFalse(TEXT("Duplicate start returns false"),Started->GetPropertyValue_InContainer(Actor));
        TestEqual(TEXT("Duplicate start creates no second notice"),Queue ? Queue->Num() : -1,Before);
        Actor->Destroy();
    }
    return true;
}
#endif
