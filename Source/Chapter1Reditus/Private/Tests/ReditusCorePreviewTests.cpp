#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../UI/ReditusCorePreview.h"
#include "../../UI/ReditusElementIcon.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusCorePreviewTest, "Reditus.Items.CoreAffinityPreview", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FReditusCorePreviewTest::RunTest(const FString&)
{
    using namespace ReditusCorePreview;
    using E = EReditusElementAffinity; using R = EReditusElementResponse;
    for (const TCHAR* ID : {TEXT("BucketofBoltsCore"), TEXT("DesmodiusCore"), TEXT("HackedHarrierCore"), TEXT("HeremusHarrierCore"), TEXT("HeremusRoverCore")})
    {
        FProfile Profile;
        if (!TestTrue(ID, ReadCore(FName(ID), Profile))) return false;
        const FString BP = FString(TEXT("BP_")) + ID;
        auto* Class = LoadClass<AActor>(nullptr, *(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Items/UsableItems/RobotCores/") + BP + TEXT(".") + BP + TEXT("_C")));
        auto* Map = Class ? FindFProperty<FMapProperty>(Class, TEXT("CoreAffinity")) : nullptr;
        TestTrue(TEXT("Preview matches the actual installation class"), Map && Profile.Affinities.OrderIndependentCompareEqual(*Map->ContainerPtrToValuePtr<FAffinities>(Class->GetDefaultObject())));
        TestFalse(TEXT("Core display name is present"), Profile.DisplayName.IsEmpty());
    }
    FProfile Invalid, Bucket;
    TestFalse(TEXT("Ordinary item does not display a core preview"), ReadCore(TEXT("Potion"), Invalid));
    ReadCore(TEXT("BucketofBoltsCore"), Bucket);
    TestEqual(TEXT("Bucket core truthfully shows authored lightning weakness"), Bucket.Affinities.FindChecked(E::Lightning), R::Weak);
    const auto Rows = Compare({{E::Lightning, R::Resist}, {E::Fire, R::Absorb}, {E::Water, R::Weak}}, Bucket.Affinities);
    TestEqual(TEXT("All ten damage elements are visible"), Rows.Num(), 10);
    TestTrue(TEXT("The core preview includes Quickening"), Rows.ContainsByPredicate([](const auto& Row) { return Row.Element == E::Quickening; }));
    const auto* AffinityEnum = StaticEnum<E>();
    const int64 Quickening = static_cast<int64>(E::Quickening);
    TestEqual(TEXT("Saved affinity slot is stable"), Quickening, int64(9));
    TestEqual(TEXT("Old short name still loads"), AffinityEnum->GetValueByNameString(TEXT("All")), Quickening);
    TestEqual(TEXT("Old scoped name still loads"), AffinityEnum->GetValueByNameString(TEXT("EReditusElementAffinity::All")), Quickening);
    TestEqual(TEXT("Quickening is the new entry name"), AffinityEnum->GetNameStringByValue(Quickening), FString(TEXT("Quickening")));
    const auto Changed = Compare({{E::Quickening, R::Weak}}, {{E::Quickening, R::Resist}});
    for (const auto& Row : Changed)
        TestEqual(TEXT("Only Quickening improves"), Row.Change, Row.Element == E::Quickening ? 1 : 0);
    for (const auto& Row : Rows)
        TestNotNull(*FString::Printf(TEXT("Element %d has a HUD texture"), int32(Row.Element)), ReditusElementIcon::Load(int32(Row.Element)));
    TestNull(TEXT("An invalid element has no texture"), ReditusElementIcon::Load(INDEX_NONE));
    for (const auto& Row : Rows)
    {
        if (Row.Element == E::Lightning) TestEqual(TEXT("Resist to Weak is a drawback"), Row.Change, -1);
        if (Row.Element == E::Fire)
        {
            TestEqual(TEXT("An omitted core element replaces Absorb with Normal"), Row.After, R::Normal);
            TestEqual(TEXT("Lost absorption is a drawback"), Row.Change, -1);
        }
        if (Row.Element == E::Water) TestEqual(TEXT("Unchanged weakness is not an improvement"), Row.Change, 0);
    }
    const auto Improved = Compare({{E::Earth, R::Weak}}, {{E::Earth, R::Null}});
    for (const auto& Row : Improved) if (Row.Element == E::Earth) TestEqual(TEXT("Weak to Null improves protection"), Row.Change, 1);

    auto* Instance = NewObject<UGameInstance>(GEngine); Instance->InitializeStandalone();
    auto* World = Instance->GetWorld();
    ON_SCOPE_EXIT { Instance->Shutdown(); World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
    auto* Class = LoadClass<APlayerController>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGPlayerController.BP_JRPGPlayerController_C"));
    auto* Controller = World->SpawnActor<APlayerController>(Class);
    auto* Map = Controller ? FindFProperty<FMapProperty>(Class, TEXT("PlayerUnitDataID")) : nullptr;
    auto* Value = Map ? CastField<FStructProperty>(Map->ValueProp) : nullptr;
    if (!TestNotNull(TEXT("Existing player data schema"), Value)) return false;
    auto Field = [&](const TCHAR* Stem) -> FProperty*
    {
        for (TFieldIterator<FProperty> It(Value->Struct); It; ++It)
            if (It->GetName().StartsWith(FString(Stem) + TEXT("_"))) return *It;
        return nullptr;
    };
    auto* Installed = CastField<FBoolProperty>(Field(TEXT("IsCoreInstalled")));
    auto* Affinity = CastField<FMapProperty>(Field(TEXT("CurrentUnitAffinity")));
    if (!TestTrue(TEXT("Core state fields available"), Installed && Affinity)) return false;
    FStructOnScope State(Value->Struct);
    // A stale override must not replace the authored profile until installed.
    *Affinity->ContainerPtrToValuePtr<FAffinities>(State.GetStructMemory()) = {{E::Fire, R::Absorb}};
    Installed->SetPropertyValue_InContainer(State.GetStructMemory(), false);
    FScriptMapHelper Players(Map, Map->ContainerPtrToValuePtr<void>(Controller));
    const FName Airloft(TEXT("Airloft")); Players.AddPair(&Airloft, State.GetStructMemory());
    FProfile Character;
    TestTrue(TEXT("Unmodified character can be previewed"), ReadCharacter(Controller, Airloft, Character));
    TestEqual(TEXT("Airloft uses authored Wind weakness before any installation"), Character.Affinities.FindChecked(E::Wind), R::Weak);
    TestEqual(TEXT("Airloft uses authored Fire response rather than a stale override"), Character.Affinities.FindChecked(E::Fire), R::Normal);
    int32 Index = INDEX_NONE;
    for (int32 I = 0; I < Players.GetMaxIndex(); ++I) if (Players.IsValidIndex(I) && *reinterpret_cast<FName*>(Players.GetKeyPtr(I)) == Airloft) Index = I;
    if (!TestTrue(TEXT("Reading preserves recipient membership"), Index != INDEX_NONE)) return false;
    TestTrue(TEXT("Reading preview never mutates saved character stats"), Value->Struct->CompareScriptStruct(Players.GetValuePtr(Index), State.GetStructMemory(), 0));
    Installed->SetPropertyValue_InContainer(Players.GetValuePtr(Index), true);
    TestTrue(TEXT("Installed character can be previewed"), ReadCharacter(Controller, Airloft, Character));
    TestEqual(TEXT("Installed profile replaces character defaults"), Character.Affinities.FindChecked(E::Fire), R::Absorb);
    TestFalse(TEXT("Installed profile does not merge the old Wind weakness"), Character.Affinities.Contains(E::Wind));
    FProfile Missing; TestFalse(TEXT("Missing recipients are not invented"), ReadCharacter(Controller, TEXT("MissingCharacter"), Missing));
    return true;
}
#endif
