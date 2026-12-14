#include "ReditusEnemyRuntimeLibrary.h"
#include "Data/ReditusEnemyRows.h"
#include "ReditusEnemyPhaseComponent.h"
#include "Engine/DataTable.h"
#include "GameFramework/Actor.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

namespace ReditusEnemyPhaseSkillsPrivate
{
    const FProperty* Field(const UStruct* Type,const TCHAR* Name)
    {
        if (Type) for (TFieldIterator<FProperty> It(Type);It;++It)
            if (It->GetName()==Name || It->GetName().StartsWith(FString(Name)+TEXT("_"))) return *It;
        return nullptr;
    }
    int32 Number(const UStruct* Type,const void* Data,const TCHAR* Name)
    {
        const auto* Value=CastField<FNumericProperty>(Field(Type,Name));
        return Value && Data ? Value->IsInteger() ? int32(Value->GetSignedIntPropertyValue(Value->ContainerPtrToValuePtr<void>(Data))) :
            FMath::RoundToInt(Value->GetFloatingPointPropertyValue(Value->ContainerPtrToValuePtr<void>(Data))) : 0;
    }
    float Weight(AActor* Enemy,FName ID,UClass* Class,float Original)
    {
        UClass* Library=FindObject<UClass>(nullptr,TEXT("/Script/ReditusTableBuffs.ReditusEnemyCombatAIComponent"));
        UFunction* Function=Library ? Library->FindFunctionByName(TEXT("FilterEnemyPhaseSkillWeight")) : nullptr;
        if (!Function) return Original;
        FStructOnScope Args(Function);auto* Data=Args.GetStructMemory();
        FindFProperty<FObjectPropertyBase>(Function,TEXT("Enemy"))->SetObjectPropertyValue_InContainer(Data,Enemy);
        FindFProperty<FNameProperty>(Function,TEXT("SkillID"))->SetPropertyValue_InContainer(Data,ID);
        FindFProperty<FClassProperty>(Function,TEXT("SkillClass"))->SetObjectPropertyValue_InContainer(Data,Class);
        FindFProperty<FFloatProperty>(Function,TEXT("OriginalWeight"))->SetPropertyValue_InContainer(Data,Original);
        Library->GetDefaultObject()->ProcessEvent(Function,Data);
        return FindFProperty<FFloatProperty>(Function,TEXT("ReturnValue"))->GetPropertyValue_InContainer(Data);
    }
    void SetLegacyFallback(AActor* Enemy,UClass* Selected)
    {
        // The existing caller falls through to GetRandomSkill for a None ID. Give that
        // path exactly the chosen class (or the explicit normal-attack null class).
        auto* Field=FindFProperty<FMapProperty>(Enemy->GetClass(),TEXT("skills"));
        auto* Class=Field ? CastField<FClassProperty>(Field->KeyProp) : nullptr;
        auto* Weight=Field ? CastField<FFloatProperty>(Field->ValueProp) : nullptr;
        if (Class && Weight)
        {
            FScriptMapHelper Values(Field,Field->ContainerPtrToValuePtr<void>(Enemy));Values.EmptyValues();
            const int32 Index=Values.AddDefaultValue_Invalid_NeedsRehash();
            Class->SetObjectPropertyValue(Values.GetKeyPtr(Index),Selected);
            Weight->SetPropertyValue(Values.GetValuePtr(Index),1.f);Values.Rehash();
        }
        if (auto* Current=FindFProperty<FClassProperty>(Enemy->GetClass(),TEXT("currentSkill")))
            Current->SetObjectPropertyValue_InContainer(Enemy,Selected);
    }
}

FName UReditusEnemyRuntimeLibrary::GetEnemySkillRowName(const FReditusEnemySkillEntry& Entry)
{
    return ReditusEnemyRows::ResolveSkillName(Entry.Skill);
}

bool UReditusEnemyRuntimeLibrary::TrySelectPhaseSkill(AActor* Enemy,FName& Skill)
{
    Skill=NAME_None;
    auto* Phases=IsValid(Enemy) ? Enemy->FindComponentByClass<UReditusEnemyPhaseComponent>() : nullptr;
    if (!Phases) return false;
    using namespace ReditusEnemyPhaseSkillsPrivate;
    struct FCandidate { FName ID; UClass* Class; double Weight; };
    TArray<FCandidate> Candidates;double Total=0.0;
    const int32 MP=Number(Enemy->GetClass(),Enemy,TEXT("currentMP"));
    const auto* SkillMap=FindFProperty<FMapProperty>(Enemy->GetClass(),TEXT("skills"));
    const auto* CurrentClass=SkillMap ? CastField<FClassProperty>(SkillMap->KeyProp) : nullptr;
    const auto CandidateFor=[&](const FReditusEnemySkillEntry& Entry,FCandidate& Out)
    {
        if (!FMath::IsFinite(Entry.Weight) || Entry.Weight<=0.f) return false;
        const FName SkillName=ReditusEnemyRows::ResolveSkillName(Entry.Skill);
        UClass* Class=nullptr;int32 Cost=0;
        if (!SkillName.IsNone())
        {
            const auto* Table=Entry.Skill.DataTable;
            const uint8* Row=Table->FindRowUnchecked(SkillName);
            if (!Row) return false;
            Cost=Number(Table->GetRowStruct(),Row,TEXT("MPCost"));
            const auto* Legacy=CastField<FClassProperty>(Field(Table->GetRowStruct(),TEXT("LegacySkill")));
            Class=Legacy ? Cast<UClass>(Legacy->GetObjectPropertyValue_InContainer(Row)) : nullptr;
        }
        else if (!Entry.LegacySkillClass.IsNull())
        {
            Class=Entry.LegacySkillClass.TryLoadClass<AActor>();if (!Class) return false;
            if (CurrentClass && CurrentClass->MetaClass && !Class->IsChildOf(CurrentClass->MetaClass)) return false;
            Cost=Number(Class,Class->GetDefaultObject(),TEXT("manaRequired"));
        }
        else if (!Entry.Skill.IsNull()) return false;
        if (MP<FMath::Max(0,Cost)) return false;
        const float Adjusted=Weight(Enemy,SkillName,Class,Entry.Weight);
        if (!FMath::IsFinite(Adjusted) || Adjusted<=0.f) return false;
        Out={SkillName,Class,double(Adjusted)}; return true;
    };
    FReditusEnemySkillEntry Special; FCandidate Charged;
    if (Phases->GetReadySpecialSkill(Special) && CandidateFor(Special,Charged))
    {
        Skill=Charged.ID;
        Phases->PrepareSpecialSkillSelection();
        SetLegacyFallback(Enemy,Skill.IsNone() ? Charged.Class : nullptr);
        return true; // Charge remains pending until the action really executes.
    }
    if (!Phases->HasSkillOverride()) return false;
    for (const auto& Entry:Phases->CurrentSkills)
    {
        FCandidate Candidate;
        if (!CandidateFor(Entry,Candidate)) continue;
        Candidates.Add(Candidate);Total+=Candidate.Weight;
    }
    UClass* Selected=nullptr;
    if (Candidates.Num()>0)
    {
        double Roll=FMath::FRand()*Total;
        const FCandidate* Chosen=&Candidates.Last();
        for (const auto& Candidate:Candidates) {Roll-=Candidate.Weight;if (Roll<0.0) {Chosen=&Candidate;break;}}
        Skill=Chosen->ID;Selected=Chosen->Class;
    }
    SetLegacyFallback(Enemy,Skill.IsNone() ? Selected : nullptr);
    return true;
}
