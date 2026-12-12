#include "CoreMinimal.h"
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "EdGraph/EdGraph.h"
#include "EdGraphSchema_K2.h"
#include "FileHelpers.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "K2Node_CallFunction.h"
#include "K2Node_IfThenElse.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/DateTime.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"

namespace
{
    struct FOptionalCall { const TCHAR* Asset; const TCHAR* Guid; const TCHAR* Function; };
    const FOptionalCall OptionalCalls[]={
        {TEXT("Skills/HeroSkills/Odin/Bp_Fire3.Bp_Fire3"),TEXT("E48997814CC2D816507BC7891B754315"),TEXT("Deactivate")},
        {TEXT("Skills/HeroSkills/Odin/Bp_Fire3.Bp_Fire3"),TEXT("0247235247EFD14C7BF8EF8D5AACBCB4"),TEXT("Deactivate")},
        {TEXT("Skills/HeroSkills/Odin/Bp_Fire3.Bp_Fire3"),TEXT("47F70C8E4E05699BD52540A7B3A0FEC8"),TEXT("Stop")},
        {TEXT("Units/BP_UnitBase.BP_UnitBase"),TEXT("BAE14F0E4F049B8E72E511B640218923"),TEXT("K2_DestroyActor")}
    };
    void RepairOptionalEffects()
    {
        if (!GEditor || GEditor->PlayWorld) { UE_LOG(LogTemp,Error,TEXT("Stop Play before repairing optional effects.")); return; }
        TArray<UK2Node_CallFunction*> Calls; TSet<UBlueprint*> Blueprints;
        for (const auto& Expected:OptionalCalls)
        {
            const FString Path=FString(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/"))+Expected.Asset;
            auto* BP=LoadObject<UBlueprint>(nullptr,*Path);
            UK2Node_CallFunction* Found=nullptr;
            if (BP)
            {
                TArray<UEdGraph*> Graphs; BP->GetAllGraphs(Graphs);
                for (auto* G:Graphs) for (auto* Raw:G->Nodes)
                    if (Raw && Raw->NodeGuid.ToString(EGuidFormats::Digits)==Expected.Guid) Found=Cast<UK2Node_CallFunction>(Raw);
            }
            if (!Found || Found->GetFunctionName()!=Expected.Function || !Found->FindPin(UEdGraphSchema_K2::PN_Self) ||
                Found->FindPin(UEdGraphSchema_K2::PN_Self)->LinkedTo.Num()!=1)
            { UE_LOG(LogTemp,Error,TEXT("Optional effect graph differs from the inspected call %s. No edits made."),Expected.Guid); return; }
            Calls.Add(Found); Blueprints.Add(BP);
        }
        const FString Backup=FPaths::ProjectSavedDir()/TEXT("ReditusBlueprintRepair/OptionalEffects")/FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"));
        for (auto* BP:Blueprints)
        {
            const FString Source=FPackageName::LongPackageNameToFilename(BP->GetOutermost()->GetName(),FPackageName::GetAssetPackageExtension());
            const FString Dest=Backup/FPaths::GetCleanFilename(Source);
            IFileManager::Get().MakeDirectory(*Backup,true);
            if (IFileManager::Get().Copy(*Dest,*Source,false)!=COPY_OK) { UE_LOG(LogTemp,Error,TEXT("Could not back up optional effect assets.")); return; }
        }
        TSet<UBlueprint*> Changed;
        for (auto* Call:Calls)
        {
            auto* Input=Call->FindPin(UEdGraphSchema_K2::PN_Execute);
            if (Input->LinkedTo.Num()==1 && Input->LinkedTo[0]->GetOwningNode()->NodeComment==TEXT("Reditus optional effect guard")) continue;
            auto* Graph=Call->GetGraph(); auto* Schema=Graph->GetSchema();
            auto* BP=Graph->GetTypedOuter<UBlueprint>(); BP->Modify(); Graph->Modify(); Call->Modify();
            auto* Check=NewObject<UK2Node_CallFunction>(Graph,NAME_None,RF_Transactional);
            Graph->AddNode(Check,false,false); Check->CreateNewGuid();
            Check->SetFromFunction(UKismetSystemLibrary::StaticClass()->FindFunctionByName(TEXT("IsValid"))); Check->AllocateDefaultPins();
            Check->NodePosX=Call->NodePosX-430; Check->NodePosY=Call->NodePosY+110;
            auto* Guard=NewObject<UK2Node_IfThenElse>(Graph,NAME_None,RF_Transactional);
            Graph->AddNode(Guard,false,false); Guard->CreateNewGuid(); Guard->AllocateDefaultPins();
            Guard->NodePosX=Call->NodePosX-210; Guard->NodePosY=Call->NodePosY;
            Guard->NodeComment=TEXT("Reditus optional effect guard");
            const auto Incoming=Input->LinkedTo; const auto Next=Call->FindPin(UEdGraphSchema_K2::PN_Then)->LinkedTo;
            Input->BreakAllPinLinks();
            bool OK=Schema->TryCreateConnection(Call->FindPin(UEdGraphSchema_K2::PN_Self)->LinkedTo[0],Check->FindPin(TEXT("Object"))) &&
                Schema->TryCreateConnection(Check->GetReturnValuePin(),Guard->GetConditionPin()) &&
                Schema->TryCreateConnection(Guard->GetThenPin(),Input);
            for (auto* Link:Incoming) OK=Schema->TryCreateConnection(Link,Guard->GetExecPin()) && OK;
            for (auto* Link:Next) OK=Schema->TryCreateConnection(Guard->GetElsePin(),Link) && OK;
            if (!OK) { UE_LOG(LogTemp,Error,TEXT("Optional effect guard could not be wired. No assets saved; backup: %s"),*Backup); return; }
            Changed.Add(BP);
        }
        TArray<UPackage*> Packages;
        for (auto* BP:Changed)
        {
            FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP); FKismetEditorUtilities::CompileBlueprint(BP);
            if (BP->Status==BS_Error) { UE_LOG(LogTemp,Error,TEXT("Optional effect Blueprint did not compile. No assets saved; backup: %s"),*Backup); return; }
            BP->MarkPackageDirty(); Packages.Add(BP->GetOutermost());
        }
        if (Packages.Num() && !UEditorLoadingAndSavingUtils::SavePackages(Packages,true)) return;
        UE_LOG(LogTemp,Display,TEXT("REDITUS_OPTIONAL_EFFECTS_SAVED: %d Blueprints, four guarded calls; completion paths retained. Backup: %s"),Changed.Num(),*Backup);
    }
    FAutoConsoleCommand OptionalEffectsRepair(TEXT("Reditus.RepairOptionalEffects"),
        TEXT("Back up, guard the inspected optional Fire3 FX/audio and Confusion removal calls, compile and save."),
        FConsoleCommandDelegate::CreateStatic(&RepairOptionalEffects));
}
