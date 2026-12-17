#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "ReditusTableBuffLibrary.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "UObject/Script.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusLiveEquipmentTest, "Reditus.Equipment.LiveBattleRefresh",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FReditusLiveEquipmentTest::RunTest(const FString&)
{
    auto* PCClass = LoadClass<APlayerController>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGPlayerController.BP_JRPGPlayerController_C"));
    auto* UnitClass = LoadClass<AActor>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/PlayerUnits/BP_PlayerUnitBase.BP_PlayerUnitBase_C"));
    if (!TestTrue(TEXT("Actual equipment classes load"), PCClass && UnitClass)) return false;
    auto* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("Isolated equipment world"), World)) return false;
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
    FActorSpawnParameters Spawn; Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* PC = World->SpawnActor<APlayerController>(PCClass, FTransform::Identity, Spawn);
    auto* Unit = World->SpawnActor<AActor>(UnitClass, FTransform::Identity, Spawn);
    if (!TestTrue(TEXT("Equipment actors spawn"), PC && Unit)) return false;
    // This isolated world has not run actor BeginPlay/PostInitializeComponents.
    // Existing skill Blueprints resolve player zero through the world's roster.
    if (!World->GetFirstPlayerController()) World->AddController(PC);
    FEditorScriptExecutionGuard ScriptGuard;
    auto* Map = FindFProperty<FMapProperty>(PCClass, TEXT("PlayerUnitDataID"));
    auto* Key = Map ? CastField<FNameProperty>(Map->KeyProp) : nullptr;
    auto* Value = Map ? CastField<FStructProperty>(Map->ValueProp) : nullptr;
    auto* ID = FindFProperty<FNameProperty>(UnitClass, TEXT("CharacterID"));
    auto* Owner = FindFProperty<FObjectPropertyBase>(UnitClass, TEXT("As BP JRPGPlayer Controller"));
    if (!TestTrue(TEXT("Character data and ownership fields"), Key && Value && ID && Owner)) return false;
    FScriptMapHelper Data(Map, Map->ContainerPtrToValuePtr<void>(PC));
    const int32 Index = Data.AddDefaultValue_Invalid_NeedsRehash();
    Key->SetPropertyValue(Data.GetKeyPtr(Index), TEXT("Augustus")); Data.Rehash();
    ID->SetPropertyValue_InContainer(Unit, TEXT("Augustus")); Owner->SetObjectPropertyValue_InContainer(Unit, PC);
    const auto Integer = [Unit, UnitClass](FName Name, int32 Amount)
    { auto* P = FindFProperty<FIntProperty>(UnitClass, Name); if (P) P->SetPropertyValue_InContainer(Unit, Amount); return P != nullptr; };
    const auto Number = [Unit, UnitClass](FName Name)
    { auto* P = FindFProperty<FNumericProperty>(UnitClass, Name); return P ? P->GetSignedIntPropertyValue(P->ContainerPtrToValuePtr<void>(Unit)) : int64(-1); };
    if (!TestTrue(TEXT("Live resources initialized"), Integer(TEXT("currentHP"), 42) && Integer(TEXT("currentMP"), 37) && Integer(TEXT("CurrentAmpPointsInPlay"), 1) && Integer(TEXT("TotalAmpPoints"), 3))) return false;
    const auto Call = [PC](FName Name, FName Equipment = NAME_None)
    {
        auto* F = PC->FindFunction(Name); if (!F) return false;
        FStructOnScope Params(F);
        for (TFieldIterator<FProperty> It(F); It; ++It)
        {
            FProperty* P = *It; if (!P->HasAnyPropertyFlags(CPF_Parm)) continue;
            if (auto* N = CastField<FNameProperty>(P))
            {
                if (P->GetFName() == TEXT("characterID")) N->SetPropertyValue_InContainer(Params.GetStructMemory(), TEXT("Augustus"));
                if (P->GetFName() == TEXT("equipment")) N->SetPropertyValue_InContainer(Params.GetStructMemory(), Equipment);
            }
            if (P->GetFName() == TEXT("amount")) if (auto* I = CastField<FIntProperty>(P)) I->SetPropertyValue_InContainer(Params.GetStructMemory(), 1);
        }
        PC->ProcessEvent(F, Params.GetStructMemory()); return true;
    };
    auto* Skills = FindFProperty<FArrayProperty>(UnitClass, TEXT("availableBattleSkills"));
    auto* SkillName = Skills ? CastField<FNameProperty>(Skills->Inner) : nullptr;
    auto* Ranged = FindFProperty<FBoolProperty>(UnitClass, TEXT("IsRangedUnit"));
    if (!TestTrue(TEXT("Live weapon fields"), Skills && SkillName && Ranged)) return false;
    const auto CountFocus = [&]()
    {
        FScriptArrayHelper List(Skills, Skills->ContainerPtrToValuePtr<void>(Unit)); int32 Count = 0;
        for (int32 I = 0; I < List.Num(); ++I) if (SkillName->GetPropertyValue(List.GetRawPtr(I)) == TEXT("FocusShot")) ++Count;
        return Count;
    };
    if (!TestTrue(TEXT("Normal inventory/equip functions invoke"), Call(TEXT("AddEquipmentToInventory"), TEXT("JugarRifle")) && Call(TEXT("WearEquipmentOnUnit"), TEXT("JugarRifle")))) return false;
    TestTrue(TEXT("Rifle updates the existing actor's ranged flag"), Ranged->GetPropertyValue_InContainer(Unit));
    TestEqual(TEXT("Rifle selects the existing gun animation"), Number(TEXT("AttackAnimation")), int64(2));
    TestEqual(TEXT("Rifle grants Focus Shot once"), CountFocus(), 1);
    TestTrue(TEXT("ID-created actor retains real health and magic caps"), Number(TEXT("maxHP")) > 1 && Number(TEXT("maxMP")) > 1);
    const int64 MaxHP = Number(TEXT("maxHP"));
    TestEqual(TEXT("Live HP is retained"), Number(TEXT("currentHP")), int64(42));
    TestEqual(TEXT("Live MP is retained"), Number(TEXT("currentMP")), int64(37));
    TestEqual(TEXT("Committed AMP is retained"), Number(TEXT("CurrentAmpPointsInPlay")), int64(1));
    TestEqual(TEXT("AMP pool is retained"), Number(TEXT("TotalAmpPoints")), int64(3));
    for (int32 I = 0; I < 3; ++I) Call(TEXT("RefreshLiveEquipmentForCharacter"));
    TestEqual(TEXT("Repeated refresh does not duplicate the weapon skill"), CountFocus(), 1);
    TestEqual(TEXT("Repeated refresh keeps the stat cap"), Number(TEXT("maxHP")), MaxHP);
    Call(TEXT("AddEquipmentToInventory"), TEXT("JugarSword")); Call(TEXT("WearEquipmentOnUnit"), TEXT("JugarSword"));
    TestFalse(TEXT("Changing away from rifle clears ranged"), Ranged->GetPropertyValue_InContainer(Unit));
    TestEqual(TEXT("Changing away from rifle removes its skill"), CountFocus(), 0);
    Call(TEXT("WearEquipmentOnUnit"), TEXT("JugarRifle"));
    TestEqual(TEXT("Re-equipping restores one skill"), CountFocus(), 1);
    TestEqual(TEXT("All equipment changes retain HP"), Number(TEXT("currentHP")), int64(42));
    TestEqual(TEXT("All equipment changes retain MP"), Number(TEXT("currentMP")), int64(37));

    // Exercise the actual equip path and battle lookup, including the distinction
    // between Confusion on the sweater and Poison on the Mediocris Ring.
    auto* BattleClass = LoadClass<AActor>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleController.BP_BattleController_C"));
    auto* Confusion = LoadClass<AActor>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Skills/Buffs/BP_Confusion.BP_Confusion_C"));
    auto* Poison = LoadClass<AActor>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Skills/Buffs/BP_Poison.BP_Poison_C"));
    auto* Battle = BattleClass ? World->SpawnActor<AActor>(BattleClass, FTransform::Identity, Spawn) : nullptr;
    auto* BattleRef = FindFProperty<FObjectPropertyBase>(UnitClass, TEXT("battleController"));
    auto* PlayerRef = Battle ? FindFProperty<FObjectPropertyBase>(BattleClass, TEXT("jRPGPlayerController")) : nullptr;
    if (!TestTrue(TEXT("Status effects and battle references load"), Confusion && Poison && BattleRef && PlayerRef)) return false;
    BattleRef->SetObjectPropertyValue_InContainer(Unit, Battle);
    PlayerRef->SetObjectPropertyValue_InContainer(Battle, PC);
    const auto Applies = [Unit](UClass* Effect, float Roll)
    {
        return UReditusTableBuffLibrary::PassesLegacyBuffResistanceRoll(Unit, Effect, 0.8f, Roll);
    };
    TestTrue(TEXT("Without the sweater, Confusion passes at 0.6"), Applies(Confusion, 0.6f));
    if (!TestTrue(TEXT("Equip the Fleece Sweater"), Call(TEXT("AddEquipmentToInventory"), TEXT("Sweater")) &&
        Call(TEXT("WearEquipmentOnUnit"), TEXT("Sweater")))) return false;
    TestTrue(TEXT("Resist still allows Confusion at half the base chance"), Applies(Confusion, 0.4f));
    TestFalse(TEXT("Sweater blocks Confusion above half the base chance"), Applies(Confusion, 0.401f));
    TestTrue(TEXT("Sweater leaves Poison unchanged"), Applies(Poison, 0.6f));
    return true;
}
#endif
