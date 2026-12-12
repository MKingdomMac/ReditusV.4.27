#include "CoreMinimal.h"
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "Components/ActorComponent.h"
#include "EdGraphSchema_K2.h"
#include "FileHelpers.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "K2Node_CallFunction.h"
#include "K2Node_CustomEvent.h"
#include "K2Node_Self.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/DateTime.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/MetaData.h"
#include "UObject/Package.h"

namespace
{
    UEdGraphNode* Node(UBlueprint* BP,const TCHAR* Guid)
    {
        TArray<UEdGraph*> Graphs; BP->GetAllGraphs(Graphs);
        for (auto* Graph:Graphs) for (auto* N:Graph->Nodes)
            if (N && N->NodeGuid.ToString(EGuidFormats::Digits)==Guid) return N;
        return nullptr;
    }
    UK2Node_CallFunction* Call(UEdGraph* Graph,UFunction* Function,int32 X,int32 Y)
    {
        auto* N=NewObject<UK2Node_CallFunction>(Graph,NAME_None,RF_Transactional);
        Graph->AddNode(N,false,false); N->CreateNewGuid(); N->SetFromFunction(Function); N->AllocateDefaultPins();
        N->NodePosX=X; N->NodePosY=Y; N->NodeComment=TEXT("Reditus cloak / rear ambush"); return N;
    }
    bool Self(UK2Node_CallFunction* N,FName Input)
    {
        auto* Graph=N->GetGraph(); auto* S=NewObject<UK2Node_Self>(Graph,NAME_None,RF_Transactional);
        Graph->AddNode(S,false,false); S->CreateNewGuid(); S->AllocateDefaultPins();
        S->NodePosX=N->NodePosX-200; S->NodePosY=N->NodePosY+120;
        return Graph->GetSchema()->TryCreateConnection(S->FindPin(UEdGraphSchema_K2::PN_Self),N->FindPin(Input));
    }
    bool After(UEdGraphPin* Output,UK2Node_CallFunction* N)
    {
        const auto Next=Output->LinkedTo; Output->BreakAllPinLinks();
        auto* Schema=N->GetGraph()->GetSchema(); bool OK=Schema->TryCreateConnection(Output,N->GetExecPin());
        for (auto* P:Next) OK=Schema->TryCreateConnection(N->GetThenPin(),P) && OK;
        return OK;
    }
    void InstallOverworldStealth()
    {
        if (!GEditor || GEditor->PlayWorld) { UE_LOG(LogTemp,Error,TEXT("Stop Play before installing overworld stealth.")); return; }
        auto* Base=LoadObject<UBlueprint>(nullptr,TEXT("/Game/OverworldBlueprints/AIControllers/OverheadEnemyAI/MediumSpeed/AIControllerBase.AIControllerBase"));
        auto* Enemy=LoadObject<UBlueprint>(nullptr,TEXT("/Game/OverworldBlueprints/NPCs/MovingEnemyNpc/EnemyNPC.EnemyNPC"));
        UClass* Component=LoadClass<UActorComponent>(nullptr,TEXT("/Script/Chapter1Reditus.ReditusOverworldEncounterComponent"));
        UClass* Library=LoadClass<UObject>(nullptr,TEXT("/Script/Chapter1Reditus.ReditusOverworldLibrary"));
        if (!Base || !Enemy || !Component || !Library || !Enemy->SimpleConstructionScript)
        { UE_LOG(LogTemp,Error,TEXT("Build the overworld classes and reopen Unreal first.")); return; }
        const FName Version(TEXT("ReditusOverworldStealthVersion"));
        if (Base->GetOutermost()->GetMetaData()->GetValue(Base,Version)==FString(TEXT("1")) &&
            Enemy->GetOutermost()->GetMetaData()->GetValue(Enemy,Version)==FString(TEXT("1")))
        { UE_LOG(LogTemp,Display,TEXT("REDITUS_OVERWORLD_STEALTH_ALREADY_INSTALLED")); return; }
        auto* CloakOn=Node(Base,TEXT("A4036C034227EF92A326A0AC62A3EFC1"));
        auto* CloakOff=Node(Base,TEXT("C1C67DE74B10316A7C88CA91025A80B7"));
        auto* Start=Node(Enemy,TEXT("23CEDCCD44D1F8DA5CEEB39F3EC400DA"));
        auto* Rear=Node(Enemy,TEXT("F6A3EE4344458FB7F4052E97342EE1B3"));
        auto* Latch=Node(Enemy,TEXT("33D0FBA047FC3676E79508A78135498D"));
        UFunction* Awareness=Library->FindFunctionByName(TEXT("SetCloakedPlayerAwareness"));
        UFunction* Refresh=Library->FindFunctionByName(TEXT("RefreshRearAmbush"));
        UFunction* StartBattle=Enemy->GeneratedClass->FindFunctionByName(TEXT("StartBattle"));
        if (!CloakOn || !CloakOff || !Start || !Rear || !Latch || !Awareness || !Refresh || !StartBattle ||
            !CloakOn->FindPin(UEdGraphSchema_K2::PN_Then) || !CloakOff->FindPin(UEdGraphSchema_K2::PN_Then) ||
            !Start->FindPin(UEdGraphSchema_K2::PN_Then) || !Rear->FindPin(UEdGraphSchema_K2::PN_Then) ||
            Latch->FindPin(UEdGraphSchema_K2::PN_Execute)->LinkedTo.Num()!=1 || Rear->FindPin(UEdGraphSchema_K2::PN_Then)->LinkedTo.Num())
        { UE_LOG(LogTemp,Error,TEXT("Overworld graphs differ from the inspected entry points. No edits made.")); return; }
        const FString Backup=FPaths::ProjectSavedDir()/TEXT("ReditusBlueprintRepair/OverworldStealth")/FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"));
        for (auto* BP:{Base,Enemy})
        {
            FString Source; if (!FPackageName::DoesPackageExist(BP->GetOutermost()->GetName(),nullptr,&Source)) return;
            IFileManager::Get().MakeDirectory(*Backup,true);
            if (IFileManager::Get().Copy(*(Backup/FPaths::GetCleanFilename(Source)),*Source,false)!=COPY_OK)
            { UE_LOG(LogTemp,Error,TEXT("Could not back up overworld Blueprint. No edits made.")); return; }
        }
        Base->Modify(); Enemy->Modify();
        bool OK=true;
        for (auto* Set:{CloakOn,CloakOff})
        {
            auto* N=Call(Set->GetGraph(),Awareness,Set->NodePosX+220,Set->NodePosY);
            N->FindPin(TEXT("Cloaked"))->DefaultValue=Set==CloakOn ? TEXT("true") : TEXT("false");
            OK=Self(N,TEXT("Controller")) && After(Set->FindPin(UEdGraphSchema_K2::PN_Then),N) && OK;
        }
        auto* N=Call(Start->GetGraph(),Refresh,Start->NodePosX+180,Start->NodePosY+100);
        OK=Self(N,TEXT("Enemy")) && After(Start->FindPin(UEdGraphSchema_K2::PN_Then),N) && OK;
        auto* Overlap=Latch->FindPin(UEdGraphSchema_K2::PN_Execute)->LinkedTo[0];
        Latch->FindPin(UEdGraphSchema_K2::PN_Execute)->BreakAllPinLinks();
        Latch->NodeComment=TEXT("Legacy overlap latch: replaced by the current rear direction check");
        N=Call(Latch->GetGraph(),Refresh,Latch->NodePosX,Latch->NodePosY+180);
        OK=Self(N,TEXT("Enemy")) && N->GetGraph()->GetSchema()->TryCreateConnection(Overlap,N->GetExecPin()) && OK;
        N=Call(Rear->GetGraph(),StartBattle,Rear->NodePosX+220,Rear->NodePosY);
        OK=Rear->GetGraph()->GetSchema()->TryCreateConnection(Rear->FindPin(UEdGraphSchema_K2::PN_Then),N->GetExecPin()) && OK;
        bool Have=false;
        for (auto* S:Enemy->SimpleConstructionScript->GetAllNodes()) if (S->ComponentClass==Component) Have=true;
        if (!Have)
        {
            auto* S=Enemy->SimpleConstructionScript->CreateNode(Component,TEXT("ReditusEncounter"));
            if (S) Enemy->SimpleConstructionScript->AddNode(S); else OK=false;
        }
        if (!OK) { UE_LOG(LogTemp,Error,TEXT("Overworld nodes could not be wired. No assets saved. Backup: %s"),*Backup); return; }
        TArray<UPackage*> Packages;
        for (auto* BP:{Base,Enemy})
        {
            FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP); FKismetEditorUtilities::CompileBlueprint(BP);
            if (BP->Status==BS_Error) { UE_LOG(LogTemp,Error,TEXT("Overworld Blueprint compile failed. No assets saved. Backup: %s"),*Backup); return; }
            BP->GetOutermost()->GetMetaData()->SetValue(BP,Version,TEXT("1")); BP->MarkPackageDirty(); Packages.Add(BP->GetOutermost());
        }
        if (!UEditorLoadingAndSavingUtils::SavePackages(Packages,true)) return;
        UE_LOG(LogTemp,Display,TEXT("REDITUS_OVERWORLD_STEALTH_SAVED: cloak awareness, directional rear entry; two editable Blueprints. Backup: %s"),*Backup);
    }
    FAutoConsoleCommand OverworldStealthInstall(TEXT("Reditus.InstallOverworldStealth"),
        TEXT("Back up and connect cloak pursuit reset and directional rear encounters, then compile/save."),
        FConsoleCommandDelegate::CreateStatic(&InstallOverworldStealth));
}
