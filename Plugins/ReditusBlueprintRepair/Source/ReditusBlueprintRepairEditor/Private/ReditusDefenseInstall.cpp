#include "CoreMinimal.h"
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "AssetRegistryModule.h"
#include "EdGraphSchema_K2.h"
#include "FileHelpers.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "K2Node_CallFunction.h"
#include "K2Node_CallDelegate.h"
#include "K2Node_FunctionEntry.h"
#include "K2Node_FunctionResult.h"
#include "K2Node_IfThenElse.h"
#include "K2Node_Self.h"
#include "K2Node_VariableGet.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/DateTime.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/MetaData.h"

namespace
{
    template<class T> T* Add(UEdGraph* Graph,int32 X,int32 Y)
    {
        auto* N=NewObject<T>(Graph,NAME_None,RF_Transactional);Graph->AddNode(N,false,false);N->CreateNewGuid();N->NodePosX=X;N->NodePosY=Y;
        N->NodeComment=TEXT("Local defense squads; normal roster is preserved");return N;
    }
    UK2Node_CallFunction* Function(UEdGraph* Graph,UFunction* F,int32 X,int32 Y)
    { auto* N=Add<UK2Node_CallFunction>(Graph,X,Y);N->SetFromFunction(F);N->AllocateDefaultPins();return N; }
    bool Link(UEdGraphPin* A,UEdGraphPin* B)
    { return A && B && A->GetOwningNode()->GetGraph()->GetSchema()->TryCreateConnection(A,B); }
    UK2Node_Self* Self(UEdGraph* G,int32 X,int32 Y)
    { auto* N=Add<UK2Node_Self>(G,X,Y);N->AllocateDefaultPins();return N; }
    bool Guard(UBlueprint* BP,const TCHAR* GraphName,UFunction* Predicate,const TCHAR* ResultName)
    {
        UEdGraph* G=nullptr;for (auto* Graph:BP->FunctionGraphs) if (Graph->GetName()==GraphName) G=Graph;
        if (!G) return false;
        UK2Node_FunctionEntry* Entry=nullptr;UK2Node_FunctionResult* Result=nullptr;
        for (auto* N:G->Nodes)
        {
            if (auto* E=Cast<UK2Node_FunctionEntry>(N)) Entry=E;
            if (auto* R=Cast<UK2Node_FunctionResult>(N)) if (N->GetName()==ResultName) Result=R;
        }
        if (!Entry || !Result) return false;
        auto* Begin=Entry->FindPin(UEdGraphSchema_K2::PN_Then);const auto Next=Begin->LinkedTo;
        auto* Check=Function(G,Predicate,Entry->NodePosX+220,Entry->NodePosY+150);
        auto* Branch=Add<UK2Node_IfThenElse>(G,Entry->NodePosX+450,Entry->NodePosY);Branch->AllocateDefaultPins();
        auto* SelfNode=Self(G,Check->NodePosX-170,Check->NodePosY+150);
        Begin->BreakAllPinLinks();
        if (!Link(SelfNode->FindPin(UEdGraphSchema_K2::PN_Self),Check->FindPin(TEXT("Context"))) ||
            !Link(Check->GetReturnValuePin(),Branch->GetConditionPin()) || !Link(Begin,Branch->GetExecPin())) return false;
        for (auto* P:Next) if (!Link(Branch->GetElsePin(),P)) return false;
        if (FString(GraphName)==TEXT("RemovePartyUnitID"))
        {
            auto* Exit=Add<UK2Node_FunctionResult>(G,Branch->NodePosX+300,Branch->NodePosY-200);
            Exit->FunctionReference=Result->FunctionReference;Exit->AllocateDefaultPins();
            if (auto* Index=Exit->FindPin(TEXT("RemovedActiveInteger"))) Index->DefaultValue=TEXT("-1");
            return Link(Branch->GetThenPin(),Exit->FindPin(UEdGraphSchema_K2::PN_Execute));
        }
        return Link(Branch->GetThenPin(),Result->FindPin(UEdGraphSchema_K2::PN_Execute));
    }
    bool GuardSquadDefeat(UBlueprint* Battle,UFunction* Predicate)
    {
        for (auto* G:Battle->UbergraphPages)
            for (auto* N:TArray<UEdGraphNode*>(G->Nodes)) if (auto* Loss=Cast<UK2Node_CallDelegate>(N))
                if (Loss->DelegateReference.GetMemberName()==TEXT("OnBattleOver") && Loss->FindPin(TEXT("battleResult")) &&
                    Loss->FindPin(TEXT("battleResult"))->DefaultValue==TEXT("NewEnumerator1"))
                {
                    auto* Begin=Loss->FindPin(UEdGraphSchema_K2::PN_Execute);
                    if (!Begin || Begin->LinkedTo.Num()!=1) return false;
                    auto* Previous=Begin->LinkedTo[0];
                    auto* Check=Function(G,Predicate,N->NodePosX-500,N->NodePosY+160);
                    auto* Branch=Add<UK2Node_IfThenElse>(G,N->NodePosX-250,N->NodePosY);Branch->AllocateDefaultPins();
                    auto* SelfNode=Self(G,Check->NodePosX-180,Check->NodePosY+100);
                    auto* Flee=Add<UK2Node_CallFunction>(G,N->NodePosX,N->NodePosY-200);
                    Flee->FunctionReference.SetSelfMember(TEXT("Flee"));Flee->AllocateDefaultPins();
                    Begin->BreakAllPinLinks();
                    return Link(SelfNode->FindPin(UEdGraphSchema_K2::PN_Self),Check->FindPin(TEXT("Context"))) &&
                        Link(Check->GetReturnValuePin(),Branch->GetConditionPin()) && Link(Previous,Branch->GetExecPin()) &&
                        Link(Branch->GetElsePin(),Begin) && Link(Branch->GetThenPin(),Flee->GetExecPin());
                }
        return false;
    }
    void Install()
    {
        if (!GEditor || GEditor->PlayWorld) { UE_LOG(LogTemp,Error,TEXT("Stop Play before installing defense hooks."));return; }
        auto* Battle=LoadObject<UBlueprint>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleBase.BP_BattleBase"));
        auto* Player=LoadObject<UBlueprint>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGPlayerController.BP_JRPGPlayerController"));
        auto* Library=LoadClass<UObject>(nullptr,TEXT("/Script/Chapter1Reditus.ReditusDefenseLibrary"));
        auto* Party=Library ? Library->FindFunctionByName(TEXT("GetBattlePartyIDs")) : nullptr;
        auto* Predicate=Library ? Library->FindFunctionByName(TEXT("HasEncounterRoster")) : nullptr;
        if (!Battle || !Player || !Party || !Predicate) { UE_LOG(LogTemp,Error,TEXT("Build the defense classes before installing."));return; }
        const FName Version(TEXT("ReditusDefenseHooksVersion"));
        const FString BattleVersion=Battle->GetOutermost()->GetMetaData()->GetValue(Battle,Version);
        const FString PlayerVersion=Player->GetOutermost()->GetMetaData()->GetValue(Player,Version);
        if (BattleVersion==TEXT("2") && PlayerVersion==TEXT("2"))
        { UE_LOG(LogTemp,Display,TEXT("REDITUS_DEFENSE_HOOKS_ALREADY_INSTALLED"));return; }
        const FString Backup=FPaths::ProjectSavedDir()/TEXT("ReditusDefense")/FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"));
        IFileManager::Get().MakeDirectory(*Backup,true);
        for (auto* BP:{Battle,Player})
        { FString File;if (!FPackageName::DoesPackageExist(BP->GetOutermost()->GetName(),nullptr,&File) || IFileManager::Get().Copy(*(Backup/FPaths::GetCleanFilename(File)),*File)!=COPY_OK) return;BP->Modify(); }
        int32 Replaced=0;
        const bool RosterHooksInstalled=BattleVersion==TEXT("1") && PlayerVersion==TEXT("1");
        if (!RosterHooksInstalled)
        {
        for (auto* G:Battle->UbergraphPages)
        {
            const auto Nodes=G->Nodes;
            for (auto* N:Nodes) if (auto* Get=Cast<UK2Node_VariableGet>(N))
                if (Get->VariableReference.GetMemberName()==TEXT("ActivePartyCharacterIDs"))
                {
                    auto* Out=Get->FindPin(TEXT("ActivePartyCharacterIDs"));auto* Owner=Get->FindPin(UEdGraphSchema_K2::PN_Self);
                    if (!Out || !Owner || Owner->LinkedTo.Num()!=1) { UE_LOG(LogTemp,Error,TEXT("Unexpected battle party getter."));return; }
                    const auto Links=Out->LinkedTo;
                    auto* Local=Function(G,Party,N->NodePosX,N->NodePosY-180);
                    if (!Link(Owner->LinkedTo[0],Local->FindPin(TEXT("Controller")))) return;
                    Out->BreakAllPinLinks();
                    for (auto* Target:Links) if (!Link(Local->GetReturnValuePin(),Target)) return;
                    ++Replaced;
                }
        }
        if (Replaced!=2 || !Guard(Player,TEXT("RemovePartyUnitID"),Predicate,TEXT("K2Node_FunctionResult_0")) ||
            !Guard(Battle,TEXT("FindAvailableRobotReplacement"),Predicate,TEXT("K2Node_FunctionResult_1")))
        { UE_LOG(LogTemp,Error,TEXT("Defense hook layout differs from inspected graphs; no packages saved. Restore/reload before retrying."));return; }
        }
        if (!GuardSquadDefeat(Battle,Predicate))
        { UE_LOG(LogTemp,Error,TEXT("Defense defeat hook differs from inspected graph; no packages saved."));return; }
        TArray<UPackage*> Packages;
        for (auto* BP:{Battle,Player})
        {
            FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);FKismetEditorUtilities::CompileBlueprint(BP);
            if (BP->Status==BS_Error) { UE_LOG(LogTemp,Error,TEXT("Defense hook compile failed: %s"),*BP->GetPathName());return; }
            BP->GetOutermost()->GetMetaData()->SetValue(BP,Version,TEXT("2"));BP->MarkPackageDirty();Packages.Add(BP->GetOutermost());
        }
        if (UEditorLoadingAndSavingUtils::SavePackages(Packages,true)) UE_LOG(LogTemp,Display,TEXT("REDITUS_DEFENSE_HOOKS_SAVED: local party lookups, roster guards, and local squad defeat return. Backup %s"),*Backup);
    }
    FAutoConsoleCommand Command(TEXT("Reditus.InstallDefenseEncounter"),TEXT("Back up, compile and save local defense party lookups and roster-preservation guards."),FConsoleCommandDelegate::CreateStatic(&Install));
    void CreateDefenseBlueprint()
    {
        const FString Path(TEXT("/Game/Reditus/Defense/BP_ThreeRouteDefense"));
        if (FPackageName::DoesPackageExist(Path)) { UE_LOG(LogTemp,Display,TEXT("Defense Blueprint already exists; existing defaults preserved."));return; }
        auto* Class=LoadClass<UObject>(nullptr,TEXT("/Script/Chapter1Reditus.ReditusDefenseEncounter"));if (!Class) return;
        auto* Package=CreatePackage(*Path);
        auto* BP=FKismetEditorUtilities::CreateBlueprint(Class,Package,TEXT("BP_ThreeRouteDefense"),BPTYPE_Normal,UBlueprint::StaticClass(),UBlueprintGeneratedClass::StaticClass());
        if (!BP) return;
        FAssetRegistryModule::AssetCreated(BP);BP->MarkPackageDirty();
        if (UEditorLoadingAndSavingUtils::SavePackages({Package},true)) UE_LOG(LogTemp,Display,TEXT("REDITUS_DEFENSE_BLUEPRINT_SAVED: %s"),*Path);
    }
    FAutoConsoleCommand BlueprintCommand(TEXT("Reditus.CreateDefenseBlueprint"),TEXT("Create the editable three-route defense Blueprint without overwriting existing designer defaults."),FConsoleCommandDelegate::CreateStatic(&CreateDefenseBlueprint));
}
