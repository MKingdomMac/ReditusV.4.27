#include "CoreMinimal.h"
#include "Editor.h"
#include "Engine/DataTable.h"
#include "FileHelpers.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

namespace
{
    FString Normal(FString Name) { Name.ReplaceInline(TEXT(" "),TEXT(""));Name.ReplaceInline(TEXT("_"),TEXT(""));return Name.ToLower(); }
    FProperty* Field(const UStruct* S,const TCHAR* Name)
    {
        for (TFieldIterator<FProperty> It(S);It;++It)
            if (It->GetName().Equals(Name,ESearchCase::IgnoreCase) || It->GetName().StartsWith(FString(Name)+TEXT("_"),ESearchCase::IgnoreCase) || Normal(It->GetDisplayNameText().ToString())==Normal(Name)) return *It;
        return nullptr;
    }
    bool Enum(void* Row,FProperty* P,const TCHAR* Name)
    {
        auto* E=CastField<FEnumProperty>(P);auto* B=CastField<FByteProperty>(P);UEnum* Type=E ? E->GetEnum() : (B ? B->Enum : nullptr);
        if (!Type) return false;
        for (int32 I=0;I<Type->NumEnums();++I)
            if (Normal(Type->GetNameStringByIndex(I))==Normal(Name) || Normal(Type->GetDisplayNameTextByIndex(I).ToString())==Normal(Name))
            {
                const int64 Value=Type->GetValueByIndex(I);
                if (E) E->GetUnderlyingProperty()->SetIntPropertyValue(E->ContainerPtrToValuePtr<void>(Row),Value);
                else B->SetPropertyValue_InContainer(Row,uint8(Value));return true;
            }
        return false;
    }
    FString Export(const UDataTable* Table,const uint8* Row)
    { FString Text;Table->GetRowStruct()->ExportText(Text,Row,nullptr,nullptr,PPF_None,nullptr);return Text; }
    void Repair()
    {
        if (!GEditor || GEditor->PlayWorld) return;
        const FString Base(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/"));
        const TArray<FName> IDs={TEXT("BucketofBoltsCore"),TEXT("DesmodiusCore"),TEXT("HackedHarrierCore"),TEXT("HeremusHarrierCore"),TEXT("HeremusRoverCore")};
        TArray<UDataTable*> Tables;
        for (const TCHAR* Name:{TEXT("DT_RobotCores"),TEXT("DT_UsableItems"),TEXT("DT_ItemRegistry")})
        {
            auto* Table=LoadObject<UDataTable>(nullptr,*(Base+TEXT("DataTable/")+Name+TEXT(".")+Name));
            if (!Table || !Table->GetRowMap().Num()) { UE_LOG(LogTemp,Error,TEXT("Restore the original nonempty %s table backup before repair."),Name);return; }
            Tables.Add(Table);
        }
        const FString Backup=FPaths::ProjectSavedDir()/TEXT("ReditusCoreInstallation")/FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"))/TEXT("DirectRows");
        IFileManager::Get().MakeDirectory(*Backup,true);FString Report;
        for (auto* Table:Tables)
        {
            FString File;
            if (!FPackageName::DoesPackageExist(Table->GetOutermost()->GetName(),nullptr,&File) || IFileManager::Get().Copy(*(Backup/FPaths::GetCleanFilename(File)),*File)!=COPY_OK) return;
            TMap<FName,FString> Unchanged;
            for (const auto& Pair:Table->GetRowMap()) if (!IDs.Contains(Pair.Key)) Unchanged.Add(Pair.Key,Export(Table,Pair.Value));
            const int32 Before=Table->GetRowMap().Num();Table->Modify();
            for (FName ID:IDs)
            {
                const FString BP=TEXT("BP_")+ID.ToString();
                auto* Class=LoadClass<UObject>(nullptr,*(Base+TEXT("Items/UsableItems/RobotCores/")+BP+TEXT(".")+BP+TEXT("_C")));
                auto* Core=Class ? Class->GetDefaultObject() : nullptr;
                auto* SourceAffinity=Class ? FindFProperty<FMapProperty>(Class,TEXT("CoreAffinity")) : nullptr;
                if (!Core || !SourceAffinity || FScriptMapHelper(SourceAffinity,SourceAffinity->ContainerPtrToValuePtr<void>(Core)).Num()==0)
                { UE_LOG(LogTemp,Error,TEXT("Recover authored core defaults before repairing %s."),*ID.ToString());return; }
                FStructOnScope Row(Table->GetRowStruct());
                if (const uint8* Existing=Table->GetRowMap().FindRef(ID)) Table->GetRowStruct()->CopyScriptStruct(Row.GetStructMemory(),Existing);
                struct FCopy { const TCHAR* Key;const TCHAR* Value; };
                const FCopy Copies[]={
                    {TEXT("DisplayName"),TEXT("name")},{TEXT("Thumbnail"),TEXT("thumbnail")},
                    {TEXT("ExploreOnly"),TEXT("OnlyExploreMode")},{TEXT("UnitFilter"),TEXT("unitFilter")},{TEXT("CoreAffinity"),TEXT("CoreAffinity")}};
                for (const auto& Copy:Copies)
                {
                    auto* Target=Field(Table->GetRowStruct(),Copy.Key);auto* Source=Field(Class,Copy.Value);
                    if (!Target || !Source || !Target->SameType(Source))
                    { UE_LOG(LogTemp,Error,TEXT("Core row schema differs: %s -> %s"),Copy.Value,Copy.Key);return; }
                    Target->CopyCompleteValue(Target->ContainerPtrToValuePtr<void>(Row.GetStructMemory()),Source->ContainerPtrToValuePtr<void>(Core));
                }
                for (const auto& Pair:{TPair<const TCHAR*,bool>(TEXT("ConsumeOnUse"),true),TPair<const TCHAR*,bool>(TEXT("CanSell"),false)})
                {
                    auto* P=CastField<FBoolProperty>(Field(Table->GetRowStruct(),Pair.Key));if (!P) return;P->SetPropertyValue_InContainer(Row.GetStructMemory(),Pair.Value);
                }
                if (!Enum(Row.GetStructMemory(),Field(Table->GetRowStruct(),TEXT("Category")),TEXT("RobotCore")) ||
                    !Enum(Row.GetStructMemory(),Field(Table->GetRowStruct(),TEXT("TargetScope")),TEXT("SinglePlayerUnit")))
                { UE_LOG(LogTemp,Error,TEXT("Missing core item category or targeting enum."));return; }
                auto* Launch=Field(Table->GetRowStruct(),TEXT("UsableItemLegacyLaunch"));
                if (auto* Soft=CastField<FSoftClassProperty>(Launch)) Soft->SetPropertyValue_InContainer(Row.GetStructMemory(),FSoftObjectPtr(Class));
                else if (auto* Hard=CastField<FClassProperty>(Launch)) Hard->SetObjectPropertyValue_InContainer(Row.GetStructMemory(),Class);
                else { UE_LOG(LogTemp,Error,TEXT("Missing core legacy launch field."));return; }
                if (auto* Short=CastField<FTextProperty>(Field(Table->GetRowStruct(),TEXT("ShortDescription")))) Short->SetPropertyValue_InContainer(Row.GetStructMemory(),NSLOCTEXT("ReditusCore","Short","Installs this core's elemental affinities."));
                if (auto* Long=CastField<FTextProperty>(Field(Table->GetRowStruct(),TEXT("LongDescription")))) Long->SetPropertyValue_InContainer(Row.GetStructMemory(),NSLOCTEXT("ReditusCore","Long","Replaces the recipient's elemental affinities with this core's weaknesses and resistances. Unlisted elements are Normal."));
                // UDataTable copies the row using its own UScriptStruct; no importer or reimport metadata is involved.
                Table->AddRow(ID,*reinterpret_cast<const FTableRowBase*>(Row.GetStructMemory()));
            }
            for (const auto& Pair:Unchanged)
                if (!Table->GetRowMap().Contains(Pair.Key) || Export(Table,Table->GetRowMap().FindRef(Pair.Key))!=Pair.Value)
                { UE_LOG(LogTemp,Error,TEXT("Non-core row changed; repair not saved: %s"),*Pair.Key.ToString());return; }
            Report+=FString::Printf(TEXT("%s: %d -> %d rows; %d non-core rows exactly preserved.\n"),*Table->GetName(),Before,Table->GetRowMap().Num(),Unchanged.Num());
            Table->MarkPackageDirty();
        }
        TArray<UPackage*> Packages;for (auto* Table:Tables) Packages.Add(Table->GetOutermost());
        if (UEditorLoadingAndSavingUtils::SavePackages(Packages,true))
        {
            FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("Temp/ReditusNewObjectives/core_direct_rows_result.txt")));
            UE_LOG(LogTemp,Display,TEXT("REDITUS_CORE_ROWS_SAVED: %sBackup: %s"),*Report,*Backup);
        }
    }
    FAutoConsoleCommand Command(TEXT("Reditus.RepairCoreItemRows"),TEXT("Copy recovered core defaults into existing inventory tables, preserving every non-core row."),FConsoleCommandDelegate::CreateStatic(&Repair));
}
