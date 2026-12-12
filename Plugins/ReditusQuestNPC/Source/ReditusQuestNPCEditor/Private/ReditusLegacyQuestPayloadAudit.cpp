#include "CoreMinimal.h"
#include "ReditusStoryQuestLibrary.h"
#include "Dom/JsonObject.h"
#include "Engine/Blueprint.h"
#include "Engine/DataTable.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UObject/LinkerLoad.h"

// Read-only inspection of old tagged CDO fields that Unreal now skips with an
// ObjectProperty -> NameProperty warning. Never modify the linker or old asset.
namespace
{
    int32 Int(const TArray<uint8>& Bytes,int64 Offset)
    { int32 Value=0; if (Offset>=0 && Offset+4<=Bytes.Num()) FMemory::Memcpy(&Value,Bytes.GetData()+Offset,4); return Value; }
    FName Name(FLinkerLoad* Linker,const TArray<uint8>& Bytes,int64 Offset)
    {
        const int32 Index=Int(Bytes,Offset), Number=Int(Bytes,Offset+4);
        return Offset>=0 && Offset+8<=Bytes.Num() && Linker->NameMap.IsValidIndex(Index) && Number>=0 && Number<1024
            ? FName::CreateFromDisplayId(Linker->NameMap[Index],Number) : NAME_None;
    }
    FString Reference(FLinkerLoad* Linker,int32 Raw)
    {
        if (Raw<0 && Linker->ImportMap.IsValidIndex(-Raw-1)) return Linker->GetPathName(FPackageIndex::FromImport(-Raw-1));
        if (Raw>0 && Linker->ExportMap.IsValidIndex(Raw-1)) return Linker->GetPathName(FPackageIndex::FromExport(Raw-1));
        return FString();
    }
    void AuditLegacyQuestPayloads()
    {
        auto* Registry=UReditusStoryQuestLibrary::Registry(); if (!Registry) return;
        TArray<TSharedPtr<FJsonValue>> Quests; int32 Items=0, Rewards=0;
        for (const auto& Pair:Registry->GetRowMap())
        {
            const auto& Row=*reinterpret_cast<const FReditusStoryQuestMigrationRow*>(Pair.Value);
            auto* Class=Row.OriginalQuest.LoadSynchronous();
            auto* BP=Class ? Cast<UBlueprint>(Class->ClassGeneratedBy) : nullptr;
            auto* Linker=BP ? BP->GetLinker() : nullptr;
            auto J=MakeShared<FJsonObject>(); J->SetStringField(TEXT("QuestID"),Pair.Key.ToString());
            J->SetStringField(TEXT("Original"),Row.OriginalQuest.ToSoftObjectPath().ToString());
            TArray<TSharedPtr<FJsonValue>> Maps;
            FString Filename; TArray<uint8> Bytes;
            if (!Linker || !FPackageName::DoesPackageExist(BP->GetOutermost()->GetName(),nullptr,&Filename)
                || !FFileHelper::LoadFileToArray(Bytes,*Filename))
            { J->SetStringField(TEXT("Error"),TEXT("Original linker/file unavailable")); Quests.Add(MakeShared<FJsonValueObject>(J)); continue; }
            const FString CDO=TEXT("Default__")+Class->GetName();
            for (const auto& Export:Linker->ExportMap)
            {
                if (Export.ObjectName.ToString()!=CDO) continue;
                const int64 End=Export.SerialOffset+Export.SerialSize;
                if (Export.SerialOffset<0 || End>Bytes.Num()) { J->SetStringField(TEXT("Error"),TEXT("CDO payload outside source file")); break; }
                J->SetNumberField(TEXT("CDOBytes"),Export.SerialSize);
                for (int64 Offset=Export.SerialOffset; Offset+29<=End; ++Offset)
                {
                    const FName Field=Name(Linker,Bytes,Offset), Type=Name(Linker,Bytes,Offset+8);
                    if (Field.IsNone() || Int(Bytes,Offset+20)!=0) continue;
                    const int32 Size=Int(Bytes,Offset+16);
                    if (Size<0 || Size>Export.SerialSize) continue;
                    const bool Item=Field==TEXT("itemToCollect") && Type==NAME_ObjectProperty && Size==4;
                    const FString FieldName=Field.ToString();
                    const bool Map=Type==NAME_MapProperty && (FieldName.StartsWith(TEXT("equipment_"))
                        || FieldName.StartsWith(TEXT("usableItems_")) || FieldName.StartsWith(TEXT("miscItems_")) || FieldName.StartsWith(TEXT("keyItems_")))
                        && Name(Linker,Bytes,Offset+24)==NAME_ObjectProperty && Name(Linker,Bytes,Offset+32)==NAME_IntProperty;
                    if (!Item && !Map) continue;
                    const int64 Guid=Offset+(Map ? 40 : 24);
                    if (Guid>=End || Bytes[Guid]>1) continue;
                    const int64 Payload=Guid+1+(Bytes[Guid] ? 16 : 0);
                    if (Payload+Size>End) continue;
                    if (Item)
                    {
                        const FString Path=Reference(Linker,Int(Bytes,Payload));
                        if (!Path.IsEmpty()) { J->SetStringField(TEXT("SavedItemToCollect"),Path); ++Items; }
                    }
                    else if (Size>=8 && Int(Bytes,Payload)==0)
                    {
                        const int32 Count=Int(Bytes,Payload+4);
                        if (Count<0 || Count>1000 || Size!=8+Count*8) continue;
                        for (int32 I=0; I<Count; ++I)
                        {
                            const FString Path=Reference(Linker,Int(Bytes,Payload+8+I*8));
                            const int32 Amount=Int(Bytes,Payload+12+I*8);
                            if (Path.IsEmpty() || Amount<=0) continue;
                            auto M=MakeShared<FJsonObject>(); M->SetStringField(TEXT("Field"),FieldName);
                            M->SetStringField(TEXT("Item"),Path); M->SetNumberField(TEXT("Amount"),Amount);
                            Maps.Add(MakeShared<FJsonValueObject>(M)); ++Rewards;
                        }
                    }
                }
            }
            J->SetArrayField(TEXT("SavedRewardItems"),Maps); Quests.Add(MakeShared<FJsonValueObject>(J));
        }
        auto Result=MakeShared<FJsonObject>(); Result->SetArrayField(TEXT("Quests"),Quests);
        Result->SetNumberField(TEXT("RecoveredItemRequirements"),Items); Result->SetNumberField(TEXT("RecoveredRewardEntries"),Rewards);
        FString Text; FJsonSerializer::Serialize(Result,TJsonWriterFactory<>::Create(&Text));
        FFileHelper::SaveStringToFile(Text,*(FPaths::ProjectSavedDir()/TEXT("Temp/ReditusMigration/legacy_saved_payloads.json")));
        UE_LOG(LogTemp,Display,TEXT("REDITUS_LEGACY_PAYLOAD_AUDIT: %d quests, %d saved item requirements, %d saved reward entries. No assets changed."),Quests.Num(),Items,Rewards);
    }
    FAutoConsoleCommand Audit(TEXT("Reditus.AuditLegacyQuestPayloads"),TEXT("Read-only scan of saved old CDO object-typed quest requirements/rewards."),
        FConsoleCommandDelegate::CreateStatic(&AuditLegacyQuestPayloads));
}
