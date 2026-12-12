#include "CoreMinimal.h"
#include "Dom/JsonObject.h"
#include "Editor.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Blueprint.h"
#include "FileHelpers.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "K2Node_CallFunction.h"
#include "K2Node_VariableGet.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "ScopedTransaction.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UObject/MetaData.h"
#include "UObject/StrongObjectPtr.h"

namespace ReditusQuestNPCEditor { TSharedRef<FJsonObject> ExportBlueprint(const TCHAR* Path); }
namespace ReditusBridgeRescueRepair
{
    const FName Version(TEXT("ReditusBridgeRescueVersion"));
    const FName Threshold(TEXT("ReditusBridgeRescueHealthFraction"));

    UEdGraphNode* Find(UBlueprint* BP, const TCHAR* Name)
    {
        for (auto* Graph : BP->UbergraphPages)
            for (auto* Node : Graph->Nodes) if (Node && Node->GetName() == Name) return Node;
        return nullptr;
    }

    bool Preserve(UBlueprint* BP, const FString& Root)
    {
        FString File;
        if (!FPackageName::DoesPackageExist(BP->GetOutermost()->GetName(), nullptr, &File)) return false;
        const FString Dest = Root / BP->GetOutermost()->GetName().Mid(1) + FPaths::GetExtension(File, true);
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(Dest), true);
        if (IFileManager::Get().Copy(*Dest, *File, false) != COPY_OK) return false;
        if (FPaths::GetExtension(File) == TEXT("umap"))
        {
            FString Built;
            if (FPackageName::DoesPackageExist(BP->GetOutermost()->GetName() + TEXT("_BuiltData"), nullptr, &Built))
                if (IFileManager::Get().Copy(*(FPaths::ChangeExtension(Dest, TEXT("")) + TEXT("_BuiltData.uasset")), *Built, false) != COPY_OK) return false;
        }
        FString Text;
        FJsonSerializer::Serialize(ReditusQuestNPCEditor::ExportBlueprint(*BP->GetPathName()), TJsonWriterFactory<>::Create(&Text));
        return FFileHelper::SaveStringToFile(Text, *(Dest + TEXT(".loaded.json")));
    }

    bool InstallThreshold(UBlueprint* BP)
    {
        auto* Node = Find(BP, TEXT("K2Node_CallFunction_111"));
        auto* Value = Node ? Node->FindPin(TEXT("B")) : nullptr;
        if (!Value || Value->LinkedTo.Num() || Value->PinType.PinCategory != UEdGraphSchema_K2::PC_Float) return false;
        FEdGraphPinType Type; Type.PinCategory = UEdGraphSchema_K2::PC_Float;
        if (!FBlueprintEditorUtils::AddMemberVariable(BP, Threshold, Type, Value->DefaultValue)) return false;
        const int32 Index = FBlueprintEditorUtils::FindNewVariableIndex(BP, Threshold);
        auto& Variable = BP->NewVariables[Index];
        Variable.FriendlyName = TEXT("Bridge Rescue Health Fraction");
        Variable.Category = FText::FromString(TEXT("Reditus|Story|Bridge Rescue"));
        Variable.PropertyFlags |= CPF_Edit | CPF_BlueprintVisible;
        Variable.PropertyFlags &= ~CPF_DisableEditOnInstance;
        FBlueprintEditorUtils::SetBlueprintVariableMetaData(BP, Threshold, nullptr, TEXT("ClampMin"), TEXT("0.01"));
        FBlueprintEditorUtils::SetBlueprintVariableMetaData(BP, Threshold, nullptr, TEXT("ClampMax"), TEXT("1.0"));
        FBlueprintEditorUtils::SetBlueprintVariableMetaData(BP, Threshold, nullptr, TEXT("Tooltip"),
            TEXT("Augustus's bridge rescue threshold: 0.5 means 50% HP. Used by ATB and the legacy turn check; FirstBattleCutscene arms the story event."));
        auto* Graph = Node->GetGraph(); Graph->Modify(); Node->Modify();
        auto* Getter = NewObject<UK2Node_VariableGet>(Graph, NAME_None, RF_Transactional);
        Graph->AddNode(Getter, false, false); Getter->CreateNewGuid(); Getter->PostPlacedNewNode();
        Getter->VariableReference.SetSelfMember(Threshold); Getter->AllocateDefaultPins();
        Getter->NodePosX = Node->NodePosX - 280; Getter->NodePosY = Node->NodePosY + 150;
        Getter->NodeComment = TEXT("Shared with the ATB bridge rescue; 0.5 = 50% HP");
        return Graph->GetSchema()->TryCreateConnection(Getter->FindPin(Threshold), Value);
    }

    bool RepairCaeserID(UK2Node_CallFunction* Node)
    {
        auto* ID = Node ? Node->FindPin(TEXT("CharacterID")) : nullptr;
        auto* Legacy = Node ? Node->FindPin(TEXT("playerUnit")) : nullptr;
        if (!ID || ID->LinkedTo.Num() || !Legacy || Legacy->LinkedTo.Num() || !Legacy->DefaultObject ||
            !Legacy->DefaultObject->GetPathName().Contains(TEXT("BP_CaeserPlayerUnit"))) return false;
        Node->Modify();
        Node->GetSchema()->TrySetDefaultValue(*ID, TEXT("Caeser"));
        // This is a removed function parameter, not a second runtime input.
        if (Legacy->bOrphanedPin) Node->RemovePin(Legacy);
        else { Legacy->DefaultObject = nullptr; Legacy->DefaultValue.Reset(); }
        Node->ReconstructNode();
        ID = Node->FindPin(TEXT("CharacterID"));
        return ID && ID->DefaultValue == TEXT("Caeser") && !Node->FindPin(TEXT("playerUnit"));
    }

    bool Save(UBlueprint* BP)
    {
        FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
        FKismetEditorUtilities::CompileBlueprint(BP);
        if (BP->Status == BS_Error) return false;
        BP->GetOutermost()->GetMetaData()->SetValue(BP, Version, TEXT("1"));
        BP->MarkPackageDirty();
        return UEditorLoadingAndSavingUtils::SavePackages({BP->GetOutermost()}, true);
    }

    void Repair()
    {
        if (!GEditor || GEditor->PlayWorld) { UE_LOG(LogTemp, Error, TEXT("Stop Play before repairing the bridge rescue.")); return; }
        TStrongObjectPtr<UBlueprint> Battle(LoadObject<UBlueprint>(nullptr,
            TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleController.BP_BattleController")));
        TStrongObjectPtr<UBlueprint> Level(LoadObject<UBlueprint>(nullptr, TEXT("/Game/maps/Heremus.Heremus:PersistentLevel.Heremus")));
        if (!Battle.IsValid() || !Level.IsValid()) { UE_LOG(LogTemp, Error, TEXT("Bridge rescue assets are missing.")); return; }
        const auto Done = [](UBlueprint* BP) { return FString(BP->GetOutermost()->GetMetaData()->GetValue(BP, Version)) == TEXT("1"); };
        if (Done(Battle.Get()) && Done(Level.Get())) { UE_LOG(LogTemp, Display, TEXT("REDITUS_BRIDGE_RESCUE_ALREADY_REPAIRED")); return; }
        const FString Backup = FPaths::ProjectSavedDir() / TEXT("ReditusBridge") / FDateTime::Now().ToString(TEXT("Patch_%Y%m%d_%H%M%S"));
        for (auto* BP : {Battle.Get(), Level.Get()})
            if (!Preserve(BP, Backup)) { UE_LOG(LogTemp, Error, TEXT("Could not back up loaded bridge work; no changes started.")); return; }
        const FScopedTransaction Transaction(FText::FromString(TEXT("Restore Augustus bridge rescue in ATB")));
        if (!Done(Battle.Get()))
        {
            Battle->Modify();
            if (!InstallThreshold(Battle.Get()) || !Save(Battle.Get()))
            { UE_LOG(LogTemp, Error, TEXT("Bridge threshold could not compile/save. Backup: %s"), *Backup); return; }
        }
        if (!Done(Level.Get()))
        {
            Level->Modify();
            if (!RepairCaeserID(Cast<UK2Node_CallFunction>(Find(Level.Get(), TEXT("K2Node_CallFunction_231")))) ||
                !RepairCaeserID(Cast<UK2Node_CallFunction>(Find(Level.Get(), TEXT("K2Node_CallFunction_129")))) || !Save(Level.Get()))
            { UE_LOG(LogTemp, Error, TEXT("Bridge party IDs could not compile/save. Backup: %s"), *Backup); return; }
        }
        UE_LOG(LogTemp, Display, TEXT("REDITUS_BRIDGE_RESCUE_SAVED: shared health threshold and Caeser story IDs. Backup: %s"), *Backup);
    }
}

static FAutoConsoleCommand ReditusBridgeRescueRepairCommand(TEXT("Reditus.RepairBridgeRescue"),
    TEXT("Back up loaded work, expose the existing bridge HP threshold, repair the two Caeser IDs, compile and save."),
    FConsoleCommandDelegate::CreateStatic(&ReditusBridgeRescueRepair::Repair));
