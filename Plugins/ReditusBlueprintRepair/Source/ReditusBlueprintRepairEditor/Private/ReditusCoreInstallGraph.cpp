#include "CoreMinimal.h"
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "EdGraphSchema_K2.h"
#include "FileHelpers.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "K2Node_CallFunction.h"
#include "K2Node_Event.h"
#include "K2Node_IfThenElse.h"
#include "K2Node_SetFieldsInStruct.h"
#include "Kismet/BlueprintMapLibrary.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/DateTime.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/MetaData.h"

namespace
{
    UEdGraphPin* FieldPin(UEdGraphNode* Node,const TCHAR* Name)
    { for (auto* P:Node->Pins) if (P->PinName.ToString().StartsWith(Name)) return P;return nullptr; }
    UK2Node_CallFunction* Call(UEdGraph* Graph,UFunction* F,int32 X,int32 Y)
    {
        auto* N=NewObject<UK2Node_CallFunction>(Graph,NAME_None,RF_Transactional);Graph->AddNode(N,false,false);N->CreateNewGuid();
        N->SetFromFunction(F);N->AllocateDefaultPins();N->NodePosX=X;N->NodePosY=Y;return N;
    }
    bool Link(UEdGraphPin* A,UEdGraphPin* B)
    { return A && B && A->GetOwningNode()->GetGraph()->GetSchema()->TryCreateConnection(A,B); }
    void Repair()
    {
        if (!GEditor || GEditor->PlayWorld) return;
        auto* BP=LoadObject<UBlueprint>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Items/UsableItems/RobotCores/BP_RobotCoreBase.BP_RobotCoreBase"));
        if (!BP) return;
        const FName Version(TEXT("ReditusCoreInstallerVersion"));
        if (BP->GetOutermost()->GetMetaData()->GetValue(BP,Version)==TEXT("1")) { UE_LOG(LogTemp,Display,TEXT("REDITUS_CORE_INSTALLER_ALREADY_REPAIRED"));return; }
        UK2Node_SetFieldsInStruct* Set=nullptr;UK2Node_Event* Event=nullptr;UK2Node_CallFunction* Find=nullptr;
        for (auto* G:BP->UbergraphPages) for (auto* N:G->Nodes)
        {
            if (N->GetName()==TEXT("K2Node_SetFieldsInStruct_4")) Set=Cast<UK2Node_SetFieldsInStruct>(N);
            if (auto* E=Cast<UK2Node_Event>(N)) if (E->EventReference.GetMemberName()==TEXT("OnUsedOutsideBattle")) Event=E;
            if (auto* C=Cast<UK2Node_CallFunction>(N)) if (N->GetName()==TEXT("K2Node_CallFunction_1")) Find=C;
        }
        if (!Set || !Event || !Find || Find->GetFunctionName()!=TEXT("Map_Find")) { UE_LOG(LogTemp,Error,TEXT("Core installer differs from inspected graph."));return; }
        auto* Affinity=FieldPin(Set,TEXT("CurrentUnitAffinity"));
        if (!Affinity || Affinity->LinkedTo.Num()!=1) return;
        auto* Source=Affinity->LinkedTo[0];
        FString File;if (!FPackageName::DoesPackageExist(BP->GetOutermost()->GetName(),nullptr,&File)) return;
        const FString Backup=FPaths::ProjectSavedDir()/TEXT("ReditusCoreInstallation")/FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"))/TEXT("InstallerGraph");
        IFileManager::Get().MakeDirectory(*Backup,true);
        if (IFileManager::Get().Copy(*(Backup/FPaths::GetCleanFilename(File)),*File)!=COPY_OK) return;
        BP->Modify();Set->Modify();
        for (auto& Property:Set->ShowPinForProperties)
            Property.bShowPin=Property.PropertyName.ToString().StartsWith(TEXT("CurrentUnitAffinity_")) || Property.PropertyName.ToString().StartsWith(TEXT("IsCoreInstalled_"));
        for (auto* P:Set->Pins) if (P->Direction==EGPD_Input && P->PinType.PinCategory!=UEdGraphSchema_K2::PC_Exec && P->PinName!=TEXT("StructRef") &&
            !P->PinName.ToString().StartsWith(TEXT("CurrentUnitAffinity_")) && !P->PinName.ToString().StartsWith(TEXT("IsCoreInstalled_"))) P->SetSavePinIfOrphaned(false);
        Set->ReconstructNode();
        auto* G=Set->GetGraph();
        auto* Length=Call(G,UBlueprintMapLibrary::StaticClass()->FindFunctionByName(TEXT("Map_Length")),Set->NodePosX-500,Set->NodePosY-400);
        auto* Positive=Call(G,UKismetMathLibrary::StaticClass()->FindFunctionByName(TEXT("Greater_IntInt")),Set->NodePosX-200,Set->NodePosY-400);
        auto* Valid=Call(G,UKismetMathLibrary::StaticClass()->FindFunctionByName(TEXT("BooleanAND")),Set->NodePosX+30,Set->NodePosY-400);
        auto* Branch=NewObject<UK2Node_IfThenElse>(G,NAME_None,RF_Transactional);G->AddNode(Branch,false,false);Branch->CreateNewGuid();Branch->AllocateDefaultPins();
        Branch->NodePosX=Set->NodePosX-300;Branch->NodePosY=Set->NodePosY;Branch->NodeComment=TEXT("Reject missing recipients and empty core maps; preserve all other unit data");
        auto* Begin=Event->FindPin(UEdGraphSchema_K2::PN_Then);Begin->BreakAllPinLinks();
        if (!Link(Source,Length->FindPin(TEXT("TargetMap"))) || !Link(Length->GetReturnValuePin(),Positive->FindPin(TEXT("A"))) ||
            !Link(Positive->GetReturnValuePin(),Valid->FindPin(TEXT("A"))) || !Link(Find->GetReturnValuePin(),Valid->FindPin(TEXT("B"))) ||
            !Link(Valid->GetReturnValuePin(),Branch->GetConditionPin()) || !Link(Begin,Branch->GetExecPin()) || !Link(Branch->GetThenPin(),Set->FindPin(UEdGraphSchema_K2::PN_Execute)))
        { UE_LOG(LogTemp,Error,TEXT("Core validation pins differ; no package saved."));return; }
        Positive->FindPin(TEXT("B"))->DefaultValue=TEXT("0");
        FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);FKismetEditorUtilities::CompileBlueprint(BP);
        if (BP->Status==BS_Error) { UE_LOG(LogTemp,Error,TEXT("Core installer failed compilation; no package saved."));return; }
        BP->GetOutermost()->GetMetaData()->SetValue(BP,Version,TEXT("1"));BP->MarkPackageDirty();
        if (UEditorLoadingAndSavingUtils::SavePackages({BP->GetOutermost()},true))
            UE_LOG(LogTemp,Display,TEXT("REDITUS_CORE_INSTALLER_SAVED: only affinity and installed flag are written; invalid targets/empty maps rejected. Backup %s"),*Backup);
    }
    FAutoConsoleCommand Command(TEXT("Reditus.RepairCoreInstaller"),TEXT("Back up and repair the existing editable Blueprint core installer without resetting unrelated unit data."),FConsoleCommandDelegate::CreateStatic(&Repair));
}
