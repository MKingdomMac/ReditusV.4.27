#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "ReditusStoryQuestLibrary.h"
#include "ReditusQuestCatalog.h"
#include "ReditusQuestSubsystem.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Blueprint.h"
#include "K2Node_CallFunction.h"
#include "K2Node_CustomEvent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SaveGame.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "UObject/Script.h"
#include "UObject/StructOnScope.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusStorySlotTest,"Reditus.Quests.StoryMigration.LoadSelectedSlot",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FReditusStorySlotTest::RunTest(const FString& Parameters)
{
    auto* Instance=LoadObject<UBlueprint>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGGameInstance.BP_JRPGGameInstance"));
    if (!TestNotNull(TEXT("Game instance"),Instance)) return false;
    int32 Readers=0;
    for (auto* Graph:Instance->UbergraphPages) for (auto* Node:Graph->Nodes)
    {
        auto* Call=Cast<UK2Node_CallFunction>(Node);
        if (!Call || Call->GetFunctionName()!=TEXT("ReadStoryQuestSave")) continue;
        ++Readers;
        auto* Save=Call->FindPin(TEXT("SaveGameObject"));
        auto* Exec=Call->FindPin(UEdGraphSchema_K2::PN_Execute);
        auto* Then=Call->FindPin(UEdGraphSchema_K2::PN_Then);
        if (!TestTrue(TEXT("A single load event executes the reader"),Exec && Exec->LinkedTo.Num()==1)) return false;
        auto* Load=Cast<UK2Node_CustomEvent>(Exec->LinkedTo[0]->GetOwningNode());
        if (!TestTrue(TEXT("LoadThisGame restores quests"),Load && Load->CustomFunctionName==TEXT("LoadThisGame"))) return false;
        TestTrue(TEXT("Read the selected campaign save"),Save && Save->LinkedTo.Num()==1 &&
            Save->LinkedTo[0]==Load->FindPin(TEXT("jRPGSaveGame")));
        TestTrue(TEXT("Continue loading after import"),Then && Then->LinkedTo.Num()==1);
    }
    TestEqual(TEXT("One import for each load"),Readers,1);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusStoryMigrationTest,"Reditus.Quests.StoryMigration.RuntimeAndSave",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FReditusStoryMigrationTest::RunTest(const FString& Parameters)
{
    auto* Mapping=UReditusStoryQuestLibrary::Registry();
    if (!TestNotNull(TEXT("Saved migration registry"),Mapping)) return false;
    TestEqual(TEXT("All audited definitions exist"),Mapping->GetRowMap().Num(),45);
    int32 Main=0,Collections=0,ItemRewards=0; TSet<FString> Identities;
    for (const auto& Pair:Mapping->GetRowMap())
    {
        const auto& Row=*reinterpret_cast<const FReditusStoryQuestMigrationRow*>(Pair.Value);
        auto* Class=Row.OriginalQuest.LoadSynchronous();
        const auto* Definition=ReditusQuestCatalog::Definition(Row.Quest);
        if (!TestNotNull(*FString::Printf(TEXT("%s original class"),*Pair.Key.ToString()),Class) ||
            !TestNotNull(*FString::Printf(TEXT("%s compiled definition"),*Pair.Key.ToString()),Definition)) return false;
        const auto* CDO=Class->GetDefaultObject();
        auto* Title=FindFProperty<FTextProperty>(Class,TEXT("name"));
        auto* Description=FindFProperty<FTextProperty>(Class,TEXT("description"));
        auto* MainFlag=FindFProperty<FBoolProperty>(Class,TEXT("IsMainQuest"));
        auto* Goal=FindFProperty<FIntProperty>(Class,TEXT("steps"));
        TestEqual(TEXT("Title preserved"),Definition->Title.ToString(),Title->GetPropertyValue_InContainer(CDO).ToString());
        TestEqual(TEXT("Description preserved"),Definition->Description.ToString(),Description->GetPropertyValue_InContainer(CDO).ToString());
        TestEqual(TEXT("Category preserved"),Definition->IsMainQuest,MainFlag->GetPropertyValue_InContainer(CDO));
        if (Definition->IsMainQuest) ++Main;
        TestEqual(TEXT("Goal preserved"),Definition->Stages[0].Objectives[0].RequiredCount,Goal->GetPropertyValue_InContainer(CDO));
        for (const auto& Stage:Definition->Stages) for (const auto& Task:Stage.Objectives)
            if (Task.Kind==EReditusQuestObjectiveKind::CollectItem)
            {
                ++Collections;
                TestTrue(TEXT("Recovered collection uses a real inventory row"),Task.ItemRow.DataTable && Task.ItemRow.DataTable->GetRowMap().Contains(Task.ItemRow.RowName));
                TestEqual(TEXT("Collection has one hand-in requirement"),Definition->TurnInItems.Num(),1);
                if (Definition->TurnInItems.Num()) TestEqual(TEXT("Collection has the original hand-in count"),Definition->TurnInItems[0].Amount,Task.RequiredCount);
            }
        ItemRewards+=Definition->Rewards.Items.Num();
        TestFalse(TEXT("Distinct classes retain distinct catalog identities"),Identities.Contains(Row.Quest.RowName.ToString()));
        Identities.Add(Row.Quest.RowName.ToString());
    }
    TestEqual(TEXT("Nine authored main quests"),Main,9);
    TestEqual(TEXT("Four saved collection requirements recovered"),Collections,4);
    TestEqual(TEXT("Fifteen saved reward entries recovered"),ItemRewards,15);
    const auto* Row=Mapping->FindRow<FReditusStoryQuestMigrationRow>(TEXT("Story_ItemQuests_PimpOutMyDroidQuest"),TEXT("Test"));
    if (!TestNotNull(TEXT("Multi-step quest with a gold reward"),Row)) return false;
    const auto* Definition=ReditusQuestCatalog::Definition(Row->Quest);
    const int32 Reward=Definition->Rewards.Gold;
    UClass* Original=Row->OriginalQuest.LoadSynchronous();
    UClass* ControllerClass=LoadClass<APlayerController>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGPlayerController.BP_JRPGPlayerController_C"));
    UClass* SaveClass=LoadClass<USaveGame>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGSaveGame.BP_JRPGSaveGame_C"));
    if (!TestTrue(TEXT("Actual player/save Blueprints load"),ControllerClass && SaveClass)) return false;
    TStrongObjectPtr<UGameInstance> Instance(NewObject<UGameInstance>(GEngine));
    Instance->InitializeStandalone(FName(*FString::Printf(TEXT("ReditusQuestMigrationTest_%s"),*FGuid::NewGuid().ToString(EGuidFormats::Digits))));
    UWorld* World=Instance->GetWorld();
    ON_SCOPE_EXIT { Instance->Shutdown(); GEngine->DestroyWorldContext(World); World->DestroyWorld(false); };
    FEditorScriptExecutionGuard Scripts;
    FActorSpawnParameters Spawn; Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Player=World->SpawnActor<APlayerController>(ControllerClass,FTransform::Identity,Spawn);
    auto* System=Instance->GetSubsystem<UReditusQuestSubsystem>();
    if (!TestTrue(TEXT("Isolated runtime and actual controller"),Player && System)) return false;
    // The standalone dummy world has not initialized actors for play, so a
    // spawned controller does not receive its usual PostInitialize registration.
    if (UGameplayStatics::GetPlayerController(World,0)!=Player) World->AddController(Player);
    TestTrue(TEXT("Fixture controller is registered as player zero"),UGameplayStatics::GetPlayerController(Player,0)==Player);
    TestTrue(TEXT("Fixture controller is local"),Player->IsLocalController());
    auto* Gold=FindFProperty<FIntProperty>(Player->GetClass(),TEXT("gold"));
    if (!TestNotNull(TEXT("Existing gold balance"),Gold)) return false;
    Gold->SetPropertyValue_InContainer(Player,0);
    auto Inventory=[&](FName Property,FName Item,int32 Amount)
    {
        auto* Map=FindFProperty<FMapProperty>(Player->GetClass(),Property);
        check(Map && CastField<FNameProperty>(Map->KeyProp) && CastField<FIntProperty>(Map->ValueProp));
        FScriptMapHelper Values(Map,Map->ContainerPtrToValuePtr<void>(Player)); Values.AddPair(&Item,&Amount);
    };
    auto Owned=[&](FName Property,FName Item)
    {
        auto* Map=FindFProperty<FMapProperty>(Player->GetClass(),Property);
        FScriptMapHelper Values(Map,Map->ContainerPtrToValuePtr<void>(Player));
        auto* Key=CastFieldChecked<FNameProperty>(Map->KeyProp); auto* Value=CastFieldChecked<FIntProperty>(Map->ValueProp);
        for (int32 I=0; I<Values.GetMaxIndex(); ++I) if (Values.IsValidIndex(I) && Key->GetPropertyValue(Values.GetKeyPtr(I))==Item)
            return Value->GetPropertyValue(Values.GetValuePtr(I));
        return 0;
    };
    auto* Retained=FindFProperty<FObjectPropertyBase>(Player->GetClass(),TEXT("StoryQuestMigration"));
    TestTrue(TEXT("Controller retains the registry as a cook reference"),Retained && Retained->GetObjectPropertyValue_InContainer(Player)==Mapping);

    auto Invoke=[&](FName Name,int32 Progress=0) -> uint8
    {
        UFunction* Function=Player->FindFunction(Name); if (!Function) { AddError(TEXT("Missing controller wrapper ")+Name.ToString()); return 255; }
        FStructOnScope Args(Function);
        for (TFieldIterator<FProperty> It(Function); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
        {
            if (It->GetFName()==TEXT("quest")) CastFieldChecked<FClassProperty>(*It)->SetObjectPropertyValue_InContainer(Args.GetStructMemory(),Original);
            if (It->GetFName()==TEXT("stepsProgress")) CastFieldChecked<FIntProperty>(*It)->SetPropertyValue_InContainer(Args.GetStructMemory(),Progress);
            if (It->GetFName()==TEXT("ignoreNotification")) CastFieldChecked<FBoolProperty>(*It)->SetPropertyValue_InContainer(Args.GetStructMemory(),true);
        }
        Player->ProcessEvent(Function,Args.GetStructMemory());
        auto* Status=FindFProperty<FByteProperty>(Function,TEXT("questStatus"));
        return Status ? Status->GetPropertyValue_InContainer(Args.GetStructMemory()) : 0;
    };
    TestEqual(TEXT("Original Blueprint getter reads catalog availability"),Invoke(TEXT("GetQuestStatus")),uint8(1));
    Invoke(TEXT("AddQuest"));
    TestEqual(TEXT("Original Blueprint add starts the native record"),Invoke(TEXT("GetQuestStatus")),uint8(2));
    auto* OldMap=FindFProperty<FMapProperty>(Player->GetClass(),TEXT("activeQuests"));
    TestEqual(TEXT("Old controller map does not own new running progress"),FScriptMapHelper(OldMap,OldMap->ContainerPtrToValuePtr<void>(Player)).Num(),0);
    Inventory(TEXT("miscItems"),TEXT("DroidSparePart"),2);
    Invoke(TEXT("UpdateQuest"),999); // Collection progress follows inventory, not an arbitrary scripted delta.
    int32 Count=0; bool Found=false;
    UReditusStoryQuestLibrary::GetStoryQuestProgress(Player,Original,Count,Found);
    TestTrue(TEXT("Native progress exists"),Found); TestEqual(TEXT("Only two owned parts count"),Count,2);
    TStrongObjectPtr<USaveGame> Save(NewObject<USaveGame>(GetTransientPackage(),SaveClass));
    TestTrue(TEXT("Write into the existing save class"),UReditusStoryQuestLibrary::WriteStoryQuestSave(Player,Save.Get()));
    TArray<uint8> Bytes; TestTrue(TEXT("Actual save archive serializes the native quest struct"),UGameplayStatics::SaveGameToMemory(Save.Get(),Bytes));
    System->ResetQuestStateForNewGame();
    TStrongObjectPtr<USaveGame> Reloaded(UGameplayStatics::LoadGameFromMemory(Bytes));
    TestTrue(TEXT("Read actual serialized state"),UReditusStoryQuestLibrary::ReadStoryQuestSave(Player,Reloaded.Get()));
    UReditusStoryQuestLibrary::GetStoryQuestProgress(Player,Original,Count,Found);
    TestTrue(TEXT("Active state survives serialization"),Found); TestEqual(TEXT("Count survives serialization"),Count,2);
    TestEqual(TEXT("Loading does not grant rewards"),Gold->GetPropertyValue_InContainer(Player),0);

    // An older save has no serialized QuestState value, so its class map supplies it.
    TStrongObjectPtr<USaveGame> Legacy(NewObject<USaveGame>(GetTransientPackage(),SaveClass));
    auto* LegacyMap=FindFProperty<FMapProperty>(SaveClass,TEXT("activeQuests"));
    FScriptMapHelper LegacyValues(LegacyMap,LegacyMap->ContainerPtrToValuePtr<void>(Legacy.Get()));
    int32 LegacyCount=2; UClass* LegacyClass=Original; LegacyValues.AddPair(&LegacyClass,&LegacyCount);
    System->ResetQuestStateForNewGame();
    TestTrue(TEXT("Older class-based saves import"),UReditusStoryQuestLibrary::ReadStoryQuestSave(Player,Legacy.Get()));
    UReditusStoryQuestLibrary::GetStoryQuestProgress(Player,Original,Count,Found);
    TestEqual(TEXT("Older save progress preserved"),Count,2);
    Inventory(TEXT("miscItems"),TEXT("DroidSparePart"),Definition->Stages[0].Objectives[0].RequiredCount);
    Invoke(TEXT("UpdateQuest"),999);
    TestEqual(TEXT("Ready state through the real Blueprint enum adapter"),Invoke(TEXT("GetQuestStatus")),uint8(3));
    Invoke(TEXT("DeliverQuest"));
    TestEqual(TEXT("Turn-in completes the native quest"),Invoke(TEXT("GetQuestStatus")),uint8(4));
    TestEqual(TEXT("Native delivery grants gold once"),Gold->GetPropertyValue_InContainer(Player),Reward);
    TestEqual(TEXT("Delivery consumes the requested parts once"),Owned(TEXT("miscItems"),TEXT("DroidSparePart")),0);
    Invoke(TEXT("DeliverQuest"));
    TestEqual(TEXT("Repeated turn-in does not duplicate rewards"),Gold->GetPropertyValue_InContainer(Player),Reward);
    TestTrue(TEXT("Completed state writes"),UReditusStoryQuestLibrary::WriteStoryQuestSave(Player,Legacy.Get()));
    System->ResetQuestStateForNewGame();
    TestTrue(TEXT("Native state takes priority over the stale compatibility map"),UReditusStoryQuestLibrary::ReadStoryQuestSave(Player,Legacy.Get()));
    TestEqual(TEXT("Completed quest stays completed after reload"),Invoke(TEXT("GetQuestStatus")),uint8(4));
    TestEqual(TEXT("Completed reload grants no second reward"),Gold->GetPropertyValue_InContainer(Player),Reward);

    const auto* Evidence=Mapping->FindRow<FReditusStoryQuestMigrationRow>(TEXT("Story_ItemQuests_FindEvidenceofHusbandQuest"),TEXT("Test"));
    if (!TestNotNull(TEXT("Recovered key-item exchange"),Evidence)) return false;
    Inventory(TEXT("KeyItems"),TEXT("WidowMaker"),1); Inventory(TEXT("equipment"),TEXT("WidowMaker"),0);
    TestTrue(TEXT("Owned evidence makes its collection ready"),System->StartQuest(Evidence->Quest));
    TestTrue(TEXT("Recovered item reward delivers"),System->TurnInDialogueQuest(Evidence->Quest,Player));
    TestEqual(TEXT("Evidence is removed from key items"),Owned(TEXT("KeyItems"),TEXT("WidowMaker")),0);
    TestEqual(TEXT("Weapon enters equipment, despite the shared row name"),Owned(TEXT("equipment"),TEXT("WidowMaker")),1);
    System->TurnInDialogueQuest(Evidence->Quest,Player);
    TestEqual(TEXT("Repeated exchange cannot duplicate its weapon"),Owned(TEXT("equipment"),TEXT("WidowMaker")),1);

    for (const auto& Pair:Mapping->GetRowMap())
    {
        const auto& Scripted=*reinterpret_cast<const FReditusStoryQuestMigrationRow*>(Pair.Value);
        const auto* D=ReditusQuestCatalog::Definition(Scripted.Quest);
        if (!D || D->Stages[0].Objectives[0].Kind!=EReditusQuestObjectiveKind::Custom) continue;
        Original=Scripted.OriginalQuest.LoadSynchronous();
        Invoke(TEXT("AddQuest")); Invoke(TEXT("UpdateQuest"),D->Stages[0].Objectives[0].RequiredCount);
        TestEqual(TEXT("Actual Blueprint update still advances scripted quests"),Invoke(TEXT("GetQuestStatus")),uint8(3));
        break;
    }
    return true;
}
#endif
