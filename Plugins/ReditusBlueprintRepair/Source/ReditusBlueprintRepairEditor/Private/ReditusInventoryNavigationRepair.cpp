#include "CoreMinimal.h"
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "EdGraphSchema_K2.h"
#include "FileHelpers.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "K2Node_CallFunction.h"
#include "K2Node_Event.h"
#include "K2Node_Self.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/DateTime.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/MetaData.h"

namespace ReditusInventoryNavigationRepair
{
    void Repair()
    {
        if (!GEditor || GEditor->PlayWorld) return;
        auto* Blueprint=LoadObject<UBlueprint>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/UI/MainMenu/BP_ItemDetails.BP_ItemDetails"));
        auto* Library=FindObject<UClass>(nullptr,TEXT("/Script/Chapter1Reditus.ReditusPauseMenuStyle"));
        auto* Function=Library ? Library->FindFunctionByName(TEXT("MoveInventorySelection")) : nullptr;
        if (!Blueprint || !Function) { UE_LOG(LogTemp,Error,TEXT("Build/restart the current inventory runtime before installing navigation.")); return; }
        const FName Version(TEXT("ReditusInventoryNavigationVersion"));
        if (Blueprint->GetOutermost()->GetMetaData()->GetValue(Blueprint,Version)==FString(TEXT("1")))
        { UE_LOG(LogTemp,Display,TEXT("REDITUS_INVENTORY_NAVIGATION_ALREADY_CURRENT")); return; }
        TArray<UK2Node_Event*> Events;
        for (auto* Graph:Blueprint->UbergraphPages) for (auto* Node:Graph->Nodes)
            if (auto* Event=Cast<UK2Node_Event>(Node))
                if (Event->EventReference.GetMemberName()==TEXT("MenuUp") || Event->EventReference.GetMemberName()==TEXT("MenuDown")) Events.Add(Event);
        if (Events.Num()!=2) { UE_LOG(LogTemp,Error,TEXT("Inventory input graph differs from the inspected Up/Down events.")); return; }
        FString File;
        if (!FPackageName::DoesPackageExist(Blueprint->GetOutermost()->GetName(),nullptr,&File)) return;
        const FString Backup=FPaths::ProjectSavedDir()/TEXT("ReditusInventoryNavigation")/FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"));
        IFileManager::Get().MakeDirectory(*Backup,true);
        if (IFileManager::Get().Copy(*(Backup/FPaths::GetCleanFilename(File)),*File)!=COPY_OK) return;
        Blueprint->Modify();
        for (auto* Event:Events)
        {
            auto* Graph=Event->GetGraph();
            auto* Schema=Graph->GetSchema();
            auto* Call=NewObject<UK2Node_CallFunction>(Graph,NAME_None,RF_Transactional);
            Graph->AddNode(Call,false,false); Call->CreateNewGuid(); Call->SetFromFunction(Function); Call->AllocateDefaultPins();
            Call->NodePosX=Event->NodePosX+300; Call->NodePosY=Event->NodePosY;
            Call->NodeComment=TEXT("Keep inventory selection inside visible rows; preserve editable detail/highlight functions");
            Call->FindPinChecked(TEXT("Direction"))->DefaultValue=Event->EventReference.GetMemberName()==TEXT("MenuUp") ? TEXT("-1") : TEXT("1");
            auto* Self=NewObject<UK2Node_Self>(Graph,NAME_None,RF_Transactional);
            Graph->AddNode(Self,false,false); Self->CreateNewGuid(); Self->AllocateDefaultPins();
            Self->NodePosX=Call->NodePosX-160; Self->NodePosY=Call->NodePosY+150;
            auto* Then=Event->FindPinChecked(UEdGraphSchema_K2::PN_Then);
            Then->BreakAllPinLinks();
            if (!Schema->TryCreateConnection(Then,Call->GetExecPin()) ||
                !Schema->TryCreateConnection(Self->FindPinChecked(UEdGraphSchema_K2::PN_Self),Call->FindPinChecked(TEXT("Inventory"))))
            { UE_LOG(LogTemp,Error,TEXT("Inventory navigation pin validation failed; no asset saved.")); return; }
        }
        FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
        FKismetEditorUtilities::CompileBlueprint(Blueprint);
        if (Blueprint->Status==BS_Error) { UE_LOG(LogTemp,Error,TEXT("Inventory navigation compile failed; no asset saved.")); return; }
        Blueprint->GetOutermost()->GetMetaData()->SetValue(Blueprint,Version,TEXT("1"));
        Blueprint->MarkPackageDirty();
        if (UEditorLoadingAndSavingUtils::SavePackages({Blueprint->GetOutermost()},true))
            UE_LOG(LogTemp,Display,TEXT("REDITUS_INVENTORY_NAVIGATION_SAVED: bounded Up/Down, hidden rows skipped, selected item scrolled into view; backup %s"),*Backup);
    }
    FAutoConsoleCommand Command(TEXT("Reditus.RepairInventoryNavigation"),TEXT("Back up and repair inventory Up/Down navigation while retaining the widget's editable functions."),FConsoleCommandDelegate::CreateStatic(&Repair));
}
