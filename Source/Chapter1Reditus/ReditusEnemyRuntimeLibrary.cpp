#include "ReditusEnemyRuntimeLibrary.h"
#include "Data/ReditusEnemyRows.h"
#include "Data/ReditusProjectileLibrary.h"
#include "ReditusTableBuffLibrary.h"
#include "ReditusEnemyPhaseComponent.h"
#include "ATB/ReditusATBComponent.h"
#include "Engine/DataTable.h"
#include "GameFramework/Actor.h"
#include "UObject/UnrealType.h"

namespace ReditusEnemyRuntimePrivate
{
    bool Elite(const UObject* Object)
    {
        const auto* Field=IsValid(Object) ? FindFProperty<FBoolProperty>(Object->GetClass(),TEXT("IsElite")) : nullptr;
        return Field && Field->GetPropertyValue_InContainer(Object);
    }
    int32 Number(const UObject* Object,FName Name)
    {
        const auto* Field=IsValid(Object) ? FindFProperty<FNumericProperty>(Object->GetClass(),Name) : nullptr;
        return Field ? Field->IsInteger() ? int32(Field->GetSignedIntPropertyValue(Field->ContainerPtrToValuePtr<void>(Object))) :
            FMath::RoundToInt(Field->GetFloatingPointPropertyValue(Field->ContainerPtrToValuePtr<void>(Object))) : 0;
    }
    bool ClassElite(UClass* Type) { return Type && Elite(Type->GetDefaultObject()); }
    bool RowElite(const UDataTable* Table,FName ID)
    {
        const auto* Row=Table && Table->GetRowStruct()==FReditusEnemyDefinition::StaticStruct() && !ID.IsNone() ?
            Table->FindRow<FReditusEnemyDefinition>(ID,TEXT("Elite encounter preview"),false) : nullptr;
        return Row && (Row->bIsElite || ClassElite(Row->LegacyEnemyActorClass.TryLoadClass<AActor>()));
    }
    bool PositiveWeight(const FProperty* Property,const void* Data)
    {
        if (const auto* Struct=CastField<FStructProperty>(Property))
            for (TFieldIterator<FNumericProperty> It(Struct->Struct);It;++It)
                if (It->GetName().ToLower().StartsWith(TEXT("weight")))
                    return It->IsInteger() ? It->GetSignedIntPropertyValue(It->ContainerPtrToValuePtr<void>(Data))>0 :
                        It->GetFloatingPointPropertyValue(It->ContainerPtrToValuePtr<void>(Data))>0.0;
        return true;
    }
    bool HasConfiguration(const FProperty* Property,const void* Data,int32 Depth=0)
    {
        if (!Property || !Data || Depth>8) return false;
        if (const auto* Class=CastField<FClassProperty>(Property)) return Class->GetObjectPropertyValue(Data)!=nullptr;
        if (const auto* Name=CastField<FNameProperty>(Property))
            return Name->GetName().ToLower().StartsWith(TEXT("enemyid")) && !Name->GetPropertyValue(Data).IsNone();
        if (const auto* Struct=CastField<FStructProperty>(Property))
        {
            if (Struct->Struct==FDataTableRowHandle::StaticStruct()) return !static_cast<const FDataTableRowHandle*>(Data)->RowName.IsNone();
            for (TFieldIterator<FProperty> It(Struct->Struct);It;++It)
                if (HasConfiguration(*It,It->ContainerPtrToValuePtr<void>(Data),Depth+1)) return true;
        }
        if (const auto* Array=CastField<FArrayProperty>(Property))
        {
            FScriptArrayHelper Values(Array,Data);
            for (int32 I=0;I<Values.Num();++I) if (HasConfiguration(Array->Inner,Values.GetRawPtr(I),Depth+1)) return true;
        }
        if (const auto* Map=CastField<FMapProperty>(Property))
        {
            FScriptMapHelper Values(Map,Data);
            for (int32 I=0;I<Values.GetMaxIndex();++I) if (Values.IsValidIndex(I))
                if (HasConfiguration(Map->KeyProp,Values.GetKeyPtr(I),Depth+1) || HasConfiguration(Map->ValueProp,Values.GetValuePtr(I),Depth+1)) return true;
        }
        return false;
    }
    bool Scan(const FProperty* Property,const void* Data,UDataTable* Table,int32 Depth=0)
    {
        if (!Property || !Data || Depth>8 || !PositiveWeight(Property,Data)) return false;
        if (const auto* Class=CastField<FClassProperty>(Property)) return ClassElite(Cast<UClass>(Class->GetObjectPropertyValue(Data)));
        if (const auto* Name=CastField<FNameProperty>(Property))
        {
            const FString Field=Name->GetName().ToLower().Replace(TEXT(" "),TEXT(""));
            return (Field==TEXT("enemyid") || Field.StartsWith(TEXT("enemyid_"))) && RowElite(Table,Name->GetPropertyValue(Data));
        }
        if (const auto* Struct=CastField<FStructProperty>(Property))
        {
            if (Struct->Struct==FDataTableRowHandle::StaticStruct())
            {
                const auto& Handle=*static_cast<const FDataTableRowHandle*>(Data);
                return RowElite(Handle.DataTable,Handle.RowName);
            }
            for (TFieldIterator<FProperty> It(Struct->Struct);It;++It)
                if (Scan(*It,It->ContainerPtrToValuePtr<void>(Data),Table,Depth+1)) return true;
        }
        if (const auto* Array=CastField<FArrayProperty>(Property))
        {
            FScriptArrayHelper Values(Array,Data);
            for (int32 I=0;I<Values.Num();++I) if (Scan(Array->Inner,Values.GetRawPtr(I),Table,Depth+1)) return true;
        }
        if (const auto* Map=CastField<FMapProperty>(Property))
        {
            FScriptMapHelper Values(Map,Data);
            for (int32 I=0;I<Values.GetMaxIndex();++I) if (Values.IsValidIndex(I) && PositiveWeight(Map->ValueProp,Values.GetValuePtr(I)))
                if (Scan(Map->KeyProp,Values.GetKeyPtr(I),Table,Depth+1) || Scan(Map->ValueProp,Values.GetValuePtr(I),Table,Depth+1)) return true;
        }
        return false;
    }
    bool HasEliteSpawns(UObject* Object,UDataTable* Table,bool& bConfigured)
    {
        if (!IsValid(Object)) return false;
        for (const FName Name:{FName(TEXT("TableEnemySpawns")),FName(TEXT("Table Enemy Spawns")),FName(TEXT("enemyList"))})
            if (const auto* Field=FindFProperty<FProperty>(Object->GetClass(),Name))
                if (HasConfiguration(Field,Field->ContainerPtrToValuePtr<void>(Object)))
                {bConfigured=true;return Scan(Field,Field->ContainerPtrToValuePtr<void>(Object),Table);}
        return false;
    }
}

int32 UReditusEnemyRuntimeLibrary::CalculateLevelExperience(int32 BaseExperience,int32 EnemyLevel,float GrowthPerLevel,bool bScaleByLevel)
{
    if (BaseExperience<=0) return 0;
    const double Growth=bScaleByLevel && FMath::IsFinite(GrowthPerLevel) ? FMath::Max(0.0,double(GrowthPerLevel)) : 0.0;
    const double Result=BaseExperience*(1.0+Growth*FMath::Max(0.0,double(EnemyLevel)-1.0));
    return Result>=MAX_int32 ? MAX_int32 : int32(Result+0.5);
}

int32 UReditusEnemyRuntimeLibrary::GetEnemyExperience(AActor* Enemy,float GrowthPerLevel,bool bScaleByLevel)
{
    return CalculateLevelExperience(ReditusEnemyRuntimePrivate::Number(Enemy,TEXT("expReward")),
        ReditusEnemyRuntimePrivate::Number(Enemy,TEXT("level")),GrowthPerLevel,bScaleByLevel);
}

int32 UReditusEnemyRuntimeLibrary::CombineExperience(int32 CurrentTotal,int32 AdditionalExperience)
{
    return int32(FMath::Min<int64>(MAX_int32,int64(FMath::Max(0,CurrentTotal))+FMath::Max(0,AdditionalExperience)));
}

bool UReditusEnemyRuntimeLibrary::IsEncounterElite(AActor* Encounter,UDataTable* EnemyDefinitions)
{
    using namespace ReditusEnemyRuntimePrivate;
    if (!IsValid(Encounter)) return false;
    bool bConfigured=false;
    if (Elite(Encounter)) return true;
    const bool bOwnElite=HasEliteSpawns(Encounter,EnemyDefinitions,bConfigured);
    if (bConfigured) return bOwnElite;
    const auto* Battle=FindFProperty<FObjectPropertyBase>(Encounter->GetClass(),TEXT("Battle"));
    return Battle && HasEliteSpawns(Battle->GetObjectPropertyValue_InContainer(Encounter),EnemyDefinitions,bConfigured);
}

void UReditusEnemyRuntimeLibrary::InitializeDefinitionRuntime(AActor* Enemy,const FReditusEnemyDefinition& Definition)
{
    if (!IsValid(Enemy)) return;
    if (const auto* Projectile = FindFProperty<FClassProperty>(Enemy->GetClass(), TEXT("projectile")))
    {
        FReditusProjectileSettings Settings;
        UClass* ProjectileClass = nullptr;
        if (ReditusEnemyRows::ResolveName(Definition.Projectile, TEXT("DT_Projectiles"), NAME_None) != NAME_None &&
            UReditusProjectileLibrary::ReadDefinition(Definition.Projectile.DataTable,
                Definition.Projectile.RowName, Settings))
        {
            ProjectileClass = Settings.Class;
        }
        if (!ProjectileClass) ProjectileClass = Definition.LegacyProjectileClass.TryLoadClass<AActor>();
        if (ProjectileClass && ProjectileClass->IsChildOf(Projectile->MetaClass))
            Projectile->SetObjectPropertyValue_InContainer(Enemy, ProjectileClass);
    }
    const auto* Immunities = FindFProperty<FArrayProperty>(Enemy->GetClass(), TEXT("Immunities"));
    if (const auto* BuffClass = Immunities ? CastField<FClassProperty>(Immunities->Inner) : nullptr)
    {
        auto& LegacyImmunities = *Immunities->ContainerPtrToValuePtr<TArray<UClass*>>(Enemy);
        for (const auto& LegacyClass : Definition.LegacyStatusImmunityClasses)
        {
            UClass* Class = LegacyClass.TryLoadClass<AActor>();
            if (Class && Class->IsChildOf(BuffClass->MetaClass)) LegacyImmunities.AddUnique(Class);
        }
        for (const auto& Handle : Definition.StatusImmunities)
        {
            if (ReditusEnemyRows::ResolveName(Handle, TEXT("DT_Buffs"), NAME_None).IsNone()) continue;
            if (const auto* Buff = Handle.GetRow<FReditusTableBuffRow>(TEXT("Enemy status immunity")))
            {
                UClass* Class = (Buff->LegacyImmunityClass.IsNull() ? Buff->LegacyEffectClass : Buff->LegacyImmunityClass).LoadSynchronous();
                if (Class && Class->IsChildOf(BuffClass->MetaClass)) LegacyImmunities.AddUnique(Class);
            }
        }
    }
    if (auto* Flag=FindFProperty<FBoolProperty>(Enemy->GetClass(),TEXT("IsElite")))
        Flag->SetPropertyValue_InContainer(Enemy,Definition.bIsElite || Flag->GetPropertyValue_InContainer(Enemy));
    if (auto* Phases=Enemy->FindComponentByClass<UReditusEnemyPhaseComponent>()) Phases->InitializeFromEnemyDefinition(Definition);
}

void UReditusEnemyRuntimeLibrary::NotifyLegacyEnemyTurn(AActor* Enemy)
{
    if (!IsValid(Enemy)) return;
    const auto* Field=FindFProperty<FObjectPropertyBase>(Enemy->GetClass(),TEXT("battleController"));
    const auto* Controller=Field ? Cast<AActor>(Field->GetObjectPropertyValue_InContainer(Enemy)) : nullptr;
    const auto* Clock=Controller ? Controller->FindComponentByClass<UReditusATBComponent>() : nullptr;
    if (Clock && Clock->IsATBRunning()) return;
    if (auto* Phases=Enemy->FindComponentByClass<UReditusEnemyPhaseComponent>())
        if (Phases->bObserveCombat) Phases->NotifyTurnStarted(Phases->CurrentTurnNumber+1);
}
