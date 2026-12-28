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
        if (!TestTrue(TEXT("Each migrated quest has a first objective"),Definition->Stages.Num() && Definition->Stages[0].Objectives.Num())) return false;
        const auto& First=Definition->Stages[0].Objectives[0];
        if (Row.Quest.RowName==TEXT("Story_MainQuests_DeepHeremus_CollectFireWood"))
        {
            // Deep Heremus replaced the original single scripted step with a salvage collection.
            TestEqual(TEXT("Current campfire quest"),Definition->Title.ToString(),FString(TEXT("A Fire for the Night")));
            TestTrue(TEXT("Current instructions explain the return to the cave"),Definition->Description.ToString().Contains(TEXT("seven finds back to the cave")));
            TestTrue(TEXT("Salvage searches update the story counter"),First.Kind==EReditusQuestObjectiveKind::Custom && First.TargetID==Row.Quest.RowName);
            TestEqual(TEXT("Seven finds needed for the fire"),First.RequiredCount,7);
        }
        else
        {
            TestEqual(TEXT("Title preserved"),Definition->Title.ToString(),Title->GetPropertyValue_InContainer(CDO).ToString());
            TestEqual(TEXT("Description preserved"),Definition->Description.ToString(),Description->GetPropertyValue_InContainer(CDO).ToString());
            TestEqual(TEXT("Goal preserved"),First.RequiredCount,Goal->GetPropertyValue_InContainer(CDO));
        }
        TestEqual(TEXT("Category preserved"),Definition->IsMainQuest,MainFlag->GetPropertyValue_InContainer(CDO));
        if (Definition->IsMainQuest) ++Main;
        for (const auto& Stage:Definition->Stages) for (const auto& Task:Stage.Objectives)
            if (Task.Kind==EReditusQuestObjectiveKind::CollectItem)
            {
                ++Collections;
                TestTrue(TEXT("Recovered collection uses a real inventory row"),Task.ItemRow.DataTable && Task.ItemRow.DataTable->GetRowMap().Contains(Task.ItemRow.RowName));
                TestEqual(TEXT("Collection has one hand-in requirement"),Definition->TurnInItems.Num(),1);
                if (Definition->TurnInItems.Num()) TestEqual(TEXT("Collection has the original hand-in count"),Definition->TurnInItems[0].Amount,Task.RequiredCount);
            }
        if (Row.Quest.RowName==TEXT("Story_CampSideQuests_HeremusRose"))
        {
            TestTrue(TEXT("Theresa asks for a desert rose"),First.Kind==EReditusQuestObjectiveKind::CollectItem && First.ItemRow.RowName==TEXT("DesertRose"));
            TestTrue(TEXT("Theresa rewards her ribbon"),Definition->Rewards.Items.Num()==1 && Definition->Rewards.Items[0].ItemRow.RowName==TEXT("TheresasRibbon"));
        }
        for (const auto& Item:Definition->Rewards.Items)
        {
            TestTrue(TEXT("Reward resolves to a real item"),Item.ItemRow.DataTable && Item.ItemRow.DataTable->GetRowMap().Contains(Item.ItemRow.RowName) && Item.Amount>0);
            ++ItemRewards;
        }
        TestFalse(TEXT("Distinct classes retain distinct catalog identities"),Identities.Contains(Row.Quest.RowName.ToString()));
        Identities.Add(Row.Quest.RowName.ToString());
    }
    TestEqual(TEXT("Nine authored main quests"),Main,9);
    TestEqual(TEXT("Four original collections plus the Heremus rose"),Collections,5);
    TestEqual(TEXT("Authored reward entries"),ItemRewards,16);
    const auto* Row=Mapping->FindRow<FReditusStoryQuestMigrationRow>(TEXT("Story_ItemQuests_PimpOutMyDroidQuest"),TEXT("Test"));
    if (!TestNotNull(TEXT("Multi-step quest with a gold reward"),Row)) return false;
    const auto* Definition=ReditusQuestCatalog::Definition(Row->Quest);
    if (!TestTrue(TEXT("Droid quest has a collection and a single hand-in"),Definition && Definition->Stages.Num()==1
        && Definition->Stages[0].Objectives.Num()==1 && Definition->TurnInItems.Num()==1)) return false;
    const auto& Parts=Definition->Stages[0].Objectives[0];
    TestTrue(TEXT("Collect and deliver the same droid parts"),Parts.Kind==EReditusQuestObjectiveKind::CollectItem
        && Parts.ItemRow.RowName==TEXT("DroidSparePart") && Definition->TurnInItems[0].ItemRow==Parts.ItemRow);
    TestEqual(TEXT("Droid repair needs three parts"),Parts.RequiredCount,3);
    TestEqual(TEXT("Droid repair takes three parts"),Definition->TurnInItems[0].Amount,3);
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
    TestEqual(TEXT("Two parts leave the droid quest in progress"),Invoke(TEXT("GetQuestStatus")),uint8(2));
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
    Inventory(TEXT("miscItems"),TEXT("DroidSparePart"),3);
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

    // The first custom task in the registry may belong to a multi-stage quest.
    // Verify both the homecoming and the robot that gates the camp exit.
    const auto* Home=Mapping->FindRow<FReditusStoryQuestMigrationRow>(TEXT("Story_MainQuests_AugustusGoesHomeQuestBp"),TEXT("Test"));
    const auto* Robot=Mapping->FindRow<FReditusStoryQuestMigrationRow>(TEXT("Story_BP_HackRobotQuest"),TEXT("Test"));
    if (!TestTrue(TEXT("Camp story rows exist"),Home && Robot)) return false;
    Original=Home->OriginalQuest.LoadSynchronous();
    Invoke(TEXT("AddQuest"));
    Invoke(TEXT("UpdateQuest"),1);
    TestEqual(TEXT("Homecoming is ready after its scripted update"),Invoke(TEXT("GetQuestStatus")),uint8(3));
    Invoke(TEXT("DeliverQuest"));
    TestEqual(TEXT("Homecoming completed"),Invoke(TEXT("GetQuestStatus")),uint8(4));

    Original=Robot->OriginalQuest.LoadSynchronous();
    Invoke(TEXT("AddQuest"));
    Invoke(TEXT("UpdateQuest"),1);
    FReditusQuestSnapshot Pending;
    if (!TestTrue(TEXT("Robot still requires installation"),System->ReadQuest(Robot->Quest,Pending)
        && Pending.State==EReditusQuestState::Active && Pending.StageID==TEXT("InstallCore"))) return false;
    const FName Gift(TEXT("GiveBucketOfBoltsCore"));
    const int32 BeforeCore=Owned(TEXT("usableItems"),TEXT("BucketofBoltsCore"));
    TestTrue(TEXT("Core handoff"),System->RequestQuestStepAction(Robot->Quest,Gift,Player));
    System->RequestQuestStepAction(Robot->Quest,Gift,Player);
    TestEqual(TEXT("One core granted"),Owned(TEXT("usableItems"),TEXT("BucketofBoltsCore")),BeforeCore+1);
    TestEqual(TEXT("Receiving a core does not finish the quest"),Invoke(TEXT("GetQuestStatus")),uint8(2));
    const FName Installed(TEXT("Reditus.CampRobot.CoreInstalled"));
    TestTrue(TEXT("Installation event"),System->ReportQuestEvent(EReditusQuestObjectiveKind::Custom,Installed,Installed));
    Invoke(TEXT("DeliverQuest"));
    TestEqual(TEXT("Robot completed after installation"),Invoke(TEXT("GetQuestStatus")),uint8(4));

    // V2 uses the original ten supply records to guard individual gifts. The
    // side-quest row owns the journal count and the gate checks that same row.
    System->ResetQuestStateForNewGame();
    auto CampSave=System->ExportQuestState();
    CampSave.bCampSuppliesGrouped=true;
    FText LoadError;
    if (!TestTrue(TEXT("Load a V2 journal outside the camp"),System->ImportQuestState(CampSave,LoadError))) return false;
    auto Mount=Home->Quest;
    Mount.RowName=TEXT("Story_SideQuests_RediitCamp_BP_QuestMountUp");
    if (!TestTrue(TEXT("Start the camp supply quest"),System->StartQuest(Mount))) return false;
    FReditusQuestDefinition Supply;
    TArray<FReditusQuestObjectiveStatus> Tasks;
    if (!TestTrue(TEXT("One supply objective"),System->GetQuestDetails(Mount,Supply,Pending,Tasks)
        && Tasks.Num()==1 && Tasks[0].Objective.RequiredCount==10)) return false;
    TestFalse(TEXT("Mount Up is optional on the journal page"),Supply.IsMainQuest || Pending.IsMainQuest);
    FReditusQuestMarkerState Marker;
    TestTrue(TEXT("Side quest marker"),System->GetQuestNPCMarkerState(Mount,Marker) && !Marker.IsMainQuest);
    int32 Residents=0;
    for (FName RowName : Mount.DataTable->GetRowNames())
    {
        auto Resident=Mount;
        Resident.RowName=RowName;
        if (!System->IsCampSupply(Resident)) continue;
        TestTrue(TEXT("Resident marker shares the side quest title"),System->GetQuestNPCMarkerState(Resident,Marker)
            && !Marker.IsMainQuest && Marker.Title.EqualTo(Supply.Title));
        TestTrue(TEXT("Advance the common counter"),UReditusStoryQuestLibrary::UpdateStoryQuest(Player,Mount,1,false,true,true));
        ++Residents;
        if (!System->GetQuestDetails(Mount,Supply,Pending,Tasks) || Tasks.Num()!=1)
        { AddError(TEXT("The shared supply objective was lost")); return false; }
        TestEqual(TEXT("Count one visit"),Tasks[0].Count,Residents);
        TestTrue(TEXT("Only the tenth supply completes Mount Up"),Pending.State==(Residents==10
            ? EReditusQuestState::Completed : EReditusQuestState::Active));
    }
    TestEqual(TEXT("Ten grouped camp residents"),Residents,10);
    TestTrue(TEXT("Save grouping for other maps"),System->ExportQuestState().bCampSuppliesGrouped);
    return true;
}
#endif
