#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "HAL/IConsoleManager.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/PackageName.h"
#include "UObject/LinkerLoad.h"
#include "UObject/UnrealType.h"

namespace
{
    FString SavedAffinity(UClass* Class)
    {
        FString Out,Filename;TArray<uint8> Bytes;
        auto* BP=Cast<UBlueprint>(Class->ClassGeneratedBy);auto* Linker=BP?BP->GetLinker():nullptr;
        if (!Linker || !FPackageName::DoesPackageExist(BP->GetOutermost()->GetName(),nullptr,&Filename) || !FFileHelper::LoadFileToArray(Bytes,*Filename)) return Out;
        auto Int=[&](int64 Offset) { int32 Value=-1;if(Offset>=0 && Offset+4<=Bytes.Num())FMemory::Memcpy(&Value,Bytes.GetData()+Offset,4);return Value; };
        auto Name=[&](int64 Offset) { const int32 Index=Int(Offset),Number=Int(Offset+4);return Offset>=0 && Offset+8<=Bytes.Num() && Linker->NameMap.IsValidIndex(Index) && Number>=0 && Number<1024 ? FName::CreateFromDisplayId(Linker->NameMap[Index],Number) : NAME_None; };
        for (const auto& Export:Linker->ExportMap) if(Export.ObjectName.ToString()==TEXT("Default__")+Class->GetName())
        {
            const int64 End=Export.SerialOffset+Export.SerialSize;if(Export.SerialOffset<0 || End>Bytes.Num())continue;
            for (int64 Offset=Export.SerialOffset;Offset+41<End;++Offset)
            {
                if(Name(Offset)!=TEXT("CoreAffinity") || Name(Offset+8)!=NAME_MapProperty || Int(Offset+20)!=0)continue;
                const int32 Size=Int(Offset+16);const int64 Guid=Offset+40;
                if (Bytes[Guid]>1)continue;const int64 Payload=Guid+1+(Bytes[Guid]?16:0);
                if(Size<8 || Payload+Size>End)continue;
                Out+=FString::Printf(TEXT("SavedCoreAffinity\tKey=%s Value=%s Bytes=%d Removed=%d Count=%d\n"),*Name(Offset+24).ToString(),*Name(Offset+32).ToString(),Size,Int(Payload),Int(Payload+4));
                for(int64 P=Payload+8;P+8<=Payload+Size;++P)
                {
                    const auto Candidate=Name(P);if(Candidate.IsNone())continue;
                    float Value=0.f;if(P+12<=Payload+Size)FMemory::Memcpy(&Value,Bytes.GetData()+P+8,4);
                    Out+=FString::Printf(TEXT("SavedName\t%d\t%s\tNextFloat=%.9g\tNextName=%s\n"),int32(P-Payload),*Candidate.ToString(),Value,*Name(P+8).ToString());
                }
            }
        }
        return Out;
    }
    void AuditCoreInstallation()
    {
        const FString Folder=FPaths::ProjectSavedDir()/TEXT("Temp/ReditusNewObjectives");
        IFileManager::Get().MakeDirectory(*Folder,true);
        for (const TCHAR* Name:{TEXT("DT_RobotCores"),TEXT("DT_UsableItems"),TEXT("DT_PartyMembers"),TEXT("DT_ItemRegistry"),TEXT("DT_Enemies")})
        {
            const FString Path=FString(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/"))+Name+TEXT(".")+Name;
            if (auto* Table=LoadObject<UDataTable>(nullptr,*Path))
                FFileHelper::SaveStringToFile(Table->GetTableAsJSON(),*(Folder/(FString(Name)+TEXT(".json"))));
        }
        FString Defaults;
        for (const TCHAR* Name:{TEXT("BP_RobotCoreBase"),TEXT("BP_BucketofBoltsCore"),TEXT("BP_DesmodiusCore"),TEXT("BP_HackedHarrierCore"),TEXT("BP_HeremusHarrierCore"),TEXT("BP_HeremusRoverCore")})
        {
            const FString Path=FString(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Items/UsableItems/RobotCores/"))+Name+TEXT(".")+Name+TEXT("_C");
            auto* Class=LoadClass<UObject>(nullptr,*Path);
            if (!Class) continue;
            Defaults+=TEXT("[")+Path+TEXT("]\n");
            Defaults+=SavedAffinity(Class);
            for (TFieldIterator<FProperty> It(Class);It;++It)
                if (It->HasAnyPropertyFlags(CPF_BlueprintVisible|CPF_Edit) && It->GetOwnerStruct()->IsA<UBlueprintGeneratedClass>())
                {
                    FString Value;It->ExportTextItem(Value,It->ContainerPtrToValuePtr<void>(Class->GetDefaultObject()),nullptr,Class->GetDefaultObject(),PPF_None);
                    Defaults+=It->GetName()+TEXT("\t")+Value+TEXT("\n");
                }
        }
        for (const TCHAR* Path:{
            TEXT("/Game/OverworldBlueprints/NPCs/MovingEnemyNpc/EnemyNPC.EnemyNPC_C"),
            TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_InteractionBattle.BP_InteractionBattle_C"),
            TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/PlayerUnits/BP_PlayerUnitBase.BP_PlayerUnitBase_C")})
        {
            auto* Class=LoadClass<UObject>(nullptr,Path);if(!Class)continue;
            Defaults+=FString(TEXT("["))+Path+TEXT("]\n");
            for (TFieldIterator<FProperty> It(Class);It;++It)
                if (It->HasAnyPropertyFlags(CPF_BlueprintVisible|CPF_Edit) && It->GetOwnerStruct()->IsA<UBlueprintGeneratedClass>())
                {
                    FString Value;It->ExportTextItem(Value,It->ContainerPtrToValuePtr<void>(Class->GetDefaultObject()),nullptr,Class->GetDefaultObject(),PPF_None);
                    Defaults+=It->GetName()+TEXT("\t")+Value+TEXT("\n");
                }
        }
        FFileHelper::SaveStringToFile(Defaults,*(Folder/TEXT("core_and_encounter_defaults.txt")));
        UE_LOG(LogTemp,Display,TEXT("REDITUS_CORE_INSTALLATION_AUDIT_EXPORTED: read-only tables and original core defaults"));
    }
    FAutoConsoleCommand Audit(TEXT("Reditus.AuditCoreInstallation"),TEXT("Export current core, roster, enemy tables and core affinity defaults without editing assets."),FConsoleCommandDelegate::CreateStatic(&AuditCoreInstallation));
}
