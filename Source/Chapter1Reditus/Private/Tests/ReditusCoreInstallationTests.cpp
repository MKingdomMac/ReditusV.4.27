#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../ReditusElementDamageRules.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "UObject/StructOnScope.h"
#include "UObject/Script.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusCoreInstallationTest,"Reditus.Items.CoreInstallation",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FReditusCoreInstallationTest::RunTest(const FString&)
{
    using E=EReditusElementAffinity;using R=EReditusElementResponse;
    const TMap<FName,TMap<E,R>> Expected={
        {TEXT("BucketofBoltsCore"),{{E::Lightning,R::Weak},{E::Water,R::Weak}}},
        {TEXT("DesmodiusCore"),{{E::Lightning,R::Resist},{E::Water,R::Resist},{E::Earth,R::Weak},{E::Fire,R::Weak},{E::Holy,R::Weak}}},
        {TEXT("HackedHarrierCore"),{{E::Lightning,R::Weak},{E::Earth,R::Resist},{E::Fire,R::Resist},{E::Wind,R::Weak}}},
        {TEXT("HeremusHarrierCore"),{{E::Lightning,R::Weak},{E::Water,R::Resist},{E::Earth,R::Resist},{E::Dark,R::Weak}}},
        {TEXT("HeremusRoverCore"),{{E::Lightning,R::Weak},{E::Earth,R::Resist},{E::Wind,R::Resist},{E::Holy,R::Weak}}}
    };
    auto Field=[](const UStruct* S,const TCHAR* Stem)->FProperty*
    { for (TFieldIterator<FProperty> It(S);It;++It) if (It->GetName().Equals(Stem,ESearchCase::IgnoreCase) || It->GetName().StartsWith(FString(Stem)+TEXT("_"),ESearchCase::IgnoreCase)) return *It;return nullptr; };
    auto* Instance=NewObject<UGameInstance>(GEngine);
    Instance->InitializeStandalone();auto* World=Instance->GetWorld();
    ON_SCOPE_EXIT { Instance->Shutdown();World->DestroyWorld(false);GEngine->DestroyWorldContext(World); };
    UClass* ControllerClass=LoadClass<APlayerController>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGPlayerController.BP_JRPGPlayerController_C"));
    if (!TestNotNull(TEXT("Existing controller"),ControllerClass)) return false;
    auto* Controller=World->SpawnActor<APlayerController>(ControllerClass);
    FString PlayerError;
    if (auto* Local=Instance->CreateLocalPlayer(0,PlayerError,false)) Controller->SetPlayer(Local);
    auto* Data=Controller ? FindFProperty<FMapProperty>(ControllerClass,TEXT("PlayerUnitDataID")) : nullptr;
    auto* DataValue=Data ? CastField<FStructProperty>(Data->ValueProp) : nullptr;
    if (!TestTrue(TEXT("Current player state map"),Data && DataValue)) return false;
    FScriptMapHelper Players(Data,Data->ContainerPtrToValuePtr<void>(Controller));
    const FName Recipient(TEXT("Augustus"));
    FStructOnScope Initial(DataValue->Struct);
    auto* HP=CastField<FIntProperty>(Field(DataValue->Struct,TEXT("currentHP")));
    auto* Installed=CastField<FBoolProperty>(Field(DataValue->Struct,TEXT("IsCoreInstalled")));
    auto* Affinity=CastField<FMapProperty>(Field(DataValue->Struct,TEXT("CurrentUnitAffinity")));
    if (!TestTrue(TEXT("Recipient affinity fields preserved"),HP && Installed && Affinity)) return false;
    HP->SetPropertyValue_InContainer(Initial.GetStructMemory(),73);
    for (const auto& Pair:{TPair<const TCHAR*,int32>(TEXT("Exp"),250),TPair<const TCHAR*,int32>(TEXT("curentMP"),31)})
        if (auto* P=CastField<FIntProperty>(Field(DataValue->Struct,Pair.Key))) P->SetPropertyValue_InContainer(Initial.GetStructMemory(),Pair.Value);
    for (const TCHAR* Name:{TEXT("IsBlinded"),TEXT("HasGivenCore")})
        if (auto* P=CastField<FBoolProperty>(Field(DataValue->Struct,Name))) P->SetPropertyValue_InContainer(Initial.GetStructMemory(),true);
    Players.AddPair(&Recipient,Initial.GetStructMemory());
    // This stat fixture deliberately has no game viewport. The unchanged info
    // dialogue asks its presentation controller to set UI focus once per core.
    // Actual popup focus/consumption is checked separately in the running game.
    AddExpectedError(TEXT("SetInputMode_GameAndUI expects a valid player controller"),EAutomationExpectedErrorFlags::Contains,5);
    for (const auto& Core:Expected)
    {
        const FString ID=Core.Key.ToString();const FString BP=TEXT("BP_")+ID;
        UClass* Class=LoadClass<AActor>(nullptr,*(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Items/UsableItems/RobotCores/")+BP+TEXT(".")+BP+TEXT("_C")));
        auto* Map=Class ? FindFProperty<FMapProperty>(Class,TEXT("CoreAffinity")) : nullptr;
        if (!TestNotNull(*ID,Map)) return false;
        const auto& Defaults=*Map->ContainerPtrToValuePtr<TMap<E,R>>(Class->GetDefaultObject());
        TestTrue(*(ID+TEXT(" matches recovered authored values")),Defaults.OrderIndependentCompareEqual(Core.Value));
        for (const TCHAR* Name:{TEXT("DT_RobotCores"),TEXT("DT_UsableItems"),TEXT("DT_ItemRegistry")})
        {
            auto* Table=LoadObject<UDataTable>(nullptr,*(FString(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/"))+Name+TEXT(".")+Name));
            const uint8* Row=Table ? Table->GetRowMap().FindRef(Core.Key) : nullptr;
            if (!TestNotNull(*(ID+TEXT(" exists in ")+Name),Row)) return false;
            auto* RowAffinity=CastField<FMapProperty>(Field(Table->GetRowStruct(),TEXT("CoreAffinity")));
            auto* Consume=CastField<FBoolProperty>(Field(Table->GetRowStruct(),TEXT("ConsumeOnUse")));
            auto* Explore=CastField<FBoolProperty>(Field(Table->GetRowStruct(),TEXT("ExploreOnly")));
            TestTrue(TEXT("Core table retains its exact affinities"),RowAffinity && RowAffinity->ContainerPtrToValuePtr<TMap<E,R>>(Row)->OrderIndependentCompareEqual(Core.Value));
            TestTrue(TEXT("Core is consumed once by normal item use"),Consume && Consume->GetPropertyValue_InContainer(Row));
            TestTrue(TEXT("Core installation is overworld only"),Explore && Explore->GetPropertyValue_InContainer(Row));
        }
        auto* Item=World->SpawnActor<AActor>(Class);
        auto* Owner=FindFProperty<FObjectPropertyBase>(Class,TEXT("jRPGPlayerController"));
        auto* Use=Item->FindFunction(TEXT("OnUsedOutsideBattle"));
        if (!TestTrue(TEXT("Existing editable installer remains"),Owner && Use)) return false;
        Owner->SetObjectPropertyValue_InContainer(Item,Controller);
        FStructOnScope Args(Use);
        for (TFieldIterator<FProperty> It(Use);It && It->HasAnyPropertyFlags(CPF_Parm);++It)
            if (auto* Name=CastField<FNameProperty>(*It)) Name->SetPropertyValue_InContainer(Args.GetStructMemory(),Recipient);
        { FEditorScriptExecutionGuard Scripts;Item->ProcessEvent(Use,Args.GetStructMemory()); }
        int32 Index=INDEX_NONE;
        for (int32 I=0;I<Players.GetMaxIndex();++I) if (Players.IsValidIndex(I) && *reinterpret_cast<FName*>(Players.GetKeyPtr(I))==Recipient) Index=I;
        if (!TestTrue(TEXT("Installer retains recipient"),Index!=INDEX_NONE)) return false;
        const uint8* State=Players.GetValuePtr(Index);
        const auto& Current=*Affinity->ContainerPtrToValuePtr<TMap<E,R>>(State);
        TestTrue(*(ID+TEXT(" updates the recipient through original Blueprint event")),Current.OrderIndependentCompareEqual(Core.Value));
        TestTrue(TEXT("Installed core flag is saved"),Installed->GetPropertyValue_InContainer(State));
        TestEqual(TEXT("Installation does not reset HP"),HP->GetPropertyValue_InContainer(State),73);
        for (TFieldIterator<FProperty> It(DataValue->Struct);It;++It)
            if (*It!=Affinity && *It!=Installed) TestTrue(*FString::Printf(TEXT("Core preserves unrelated field %s"),*It->GetName()),It->Identical_InContainer(State,Initial.GetStructMemory()));
        for (const auto& Element:Core.Value)
            TestEqual(TEXT("Damage follows installed weakness/resistance"),UReditusElementDamageRules::ResolveElementalDamageFromMap(100,Current,Element.Key).Damage,Element.Value==R::Weak ? 150 : 50);
        TArray<uint8> Bytes;FMemoryWriter Writer(Bytes);FObjectAndNameAsStringProxyArchive Save(Writer,false);DataValue->Struct->SerializeItem(Save,const_cast<uint8*>(State),nullptr);
        FStructOnScope Reloaded(DataValue->Struct);FMemoryReader Reader(Bytes);FObjectAndNameAsStringProxyArchive Load(Reader,false);DataValue->Struct->SerializeItem(Load,Reloaded.GetStructMemory(),nullptr);
        TestTrue(TEXT("Recipient affinity survives state serialization"),Affinity->ContainerPtrToValuePtr<TMap<E,R>>(Reloaded.GetStructMemory())->OrderIndependentCompareEqual(Core.Value));
        Item->Destroy();
    }
    return true;
}
#endif
