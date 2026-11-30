#include "ReditusBattleDebugLibrary.h"

#include "GameFramework/Actor.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

namespace ReditusBattleDebugPrivate
{
    template<class PropertyType>
    const PropertyType* Property(const UObject* Object, FName Name)
    {
        return IsValid(Object) ? FindFProperty<PropertyType>(Object->GetClass(), Name) : nullptr;
    }

    UObject* ObjectValue(const UObject* Object, FName Name)
    {
        const auto* Field = Property<FObjectPropertyBase>(Object, Name);
        return Field ? Field->GetObjectPropertyValue_InContainer(Object) : nullptr;
    }

    void ChargeUnit(AActor* Unit, UObject* Actions)
    {
        const auto* Health = Property<FIntProperty>(Unit, TEXT("currentHP"));
        if (!Health || Health->GetPropertyValue_InContainer(Unit) <= 0) return;

        const auto* ActionWidget = Property<FObjectPropertyBase>(Unit, TEXT("actionsUI"));
        const auto* Maximum = Property<FFloatProperty>(Unit, TEXT("MaxOverdrivePoints"));
        const auto* CanEnter = Property<FBoolProperty>(Unit, TEXT("CanEnterOverdrive"));
        UFunction* SetPoints = Unit->FindFunction(TEXT("SetOverDrivePoints"));
        if (!ActionWidget || !IsValid(Actions) || !Actions->IsA(ActionWidget->PropertyClass) ||
            !Maximum || !CanEnter || !SetPoints || SetPoints->NumParms != 1) return;

        const auto* Points = FindFProperty<FFloatProperty>(SetPoints, TEXT("overdrivepoints"));
        if (!Points || !Points->HasAnyPropertyFlags(CPF_Parm) ||
            Points->HasAnyPropertyFlags(CPF_OutParm | CPF_ReturnParm)) return;

        const float Limit = Maximum->GetPropertyValue_InContainer(Unit);
        const float Full = FMath::IsFinite(Limit) && Limit > 0.f ? Limit : 1.f;
        ActionWidget->SetObjectPropertyValue_InContainer(Unit, Actions);
        if (Full != Limit) Maximum->SetPropertyValue_InContainer(Unit, Full);
        CanEnter->SetPropertyValue_InContainer(Unit, true);

        // Zero releases the existing threshold gate. Filling it calls the unit's normal Overdrive event.
        FStructOnScope Parameters(SetPoints);
        void* Memory = Parameters.GetStructMemory();
        Points->SetPropertyValue_InContainer(Memory, 0.f);
        Unit->ProcessEvent(SetPoints, Memory);
        if (!IsValid(Unit)) return;
        Points->SetPropertyValue_InContainer(Memory, Full);
        Unit->ProcessEvent(SetPoints, Memory);
    }
}

void UReditusBattleDebugLibrary::ApplyDebugPartyOverdrive(AActor* BattleController)
{
    using namespace ReditusBattleDebugPrivate;
    const auto* Player = ObjectValue(BattleController, TEXT("jRPGPlayerController"));
    const auto* Debug = Property<FBoolProperty>(Player, TEXT("is Debug"));
    if (!Debug || !Debug->GetPropertyValue_InContainer(Player)) return;

    auto* Encounter = ObjectValue(BattleController, TEXT("currentBattle"));
    auto* Actions = ObjectValue(BattleController, TEXT("BattleActionsUI"));
    const auto* Units = Property<FArrayProperty>(Encounter, TEXT("playerUnits"));
    const auto* Item = Units ? CastField<FObjectPropertyBase>(Units->Inner) : nullptr;
    if (!Item || !IsValid(Actions)) return;

    FScriptArrayHelper Array(Units, Units->ContainerPtrToValuePtr<void>(Encounter));
    TArray<AActor*> Party;
    for (int32 Index = 0; Index < Array.Num(); ++Index)
        if (auto* Unit = Cast<AActor>(Item->GetObjectPropertyValue(Array.GetRawPtr(Index)))) Party.AddUnique(Unit);
    for (auto* Unit : Party) ChargeUnit(Unit, Actions);
}
