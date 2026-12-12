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
#include "K2Node_Event.h"
#include "K2Node_Self.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/DateTime.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/MetaData.h"
#include "UObject/Package.h"

namespace ReditusProjectileInstallPrivate
{
    UK2Node_CallFunction* AddCall(UEdGraph* Graph, UFunction* Function, int32 X, int32 Y, const TCHAR* ObjectInput)
    {
        auto* N = NewObject<UK2Node_CallFunction>(Graph, NAME_None, RF_Transactional);
        Graph->AddNode(N, false, false); N->CreateNewGuid(); N->SetFromFunction(Function); N->AllocateDefaultPins();
        N->NodePosX = X; N->NodePosY = Y; N->NodeComment = TEXT("Optional DT_Projectiles path; legacy projectile classes retained");
        auto* Self = NewObject<UK2Node_Self>(Graph, NAME_None, RF_Transactional);
        Graph->AddNode(Self, false, false); Self->CreateNewGuid(); Self->AllocateDefaultPins();
        Self->NodePosX = X - 180; Self->NodePosY = Y + 120;
        if (!Graph->GetSchema()->TryCreateConnection(Self->FindPin(UEdGraphSchema_K2::PN_Self), N->FindPin(ObjectInput))) return nullptr;
        return N;
    }
    void InstallProjectiles()
    {
        if (!GEditor || GEditor->PlayWorld) { UE_LOG(LogTemp, Error, TEXT("Stop Play before installing table projectiles.")); return; }
        auto* Skill = LoadObject<UBlueprint>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Skills/BP_BattleTechsBase.BP_BattleTechsBase"));
        auto* Shot = LoadObject<UBlueprint>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Projectiles/BP_ProjectileBase.BP_ProjectileBase"));
        auto* Library = LoadClass<UObject>(nullptr, TEXT("/Script/Chapter1Reditus.ReditusProjectileLibrary"));
        UFunction* Execute = Library ? Library->FindFunctionByName(TEXT("ExecuteGenericTableSkill")) : nullptr;
        UFunction* Destroy = Library ? Library->FindFunctionByName(TEXT("DestroyProjectileWhenReady")) : nullptr;
        if (!Skill || !Shot || !Execute || !Destroy) { UE_LOG(LogTemp, Error, TEXT("Build Development Editor and reopen Unreal before installing table projectiles.")); return; }
        const FName Version(TEXT("ReditusTableProjectileVersion"));
        const FString SkillVersion = Skill->GetOutermost()->GetMetaData()->GetValue(Skill, Version);
        const FString ShotVersion = Shot->GetOutermost()->GetMetaData()->GetValue(Shot, Version);
        const bool SkillDone = SkillVersion == TEXT("1") || SkillVersion == TEXT("2");
        const bool ShotDone = ShotVersion == TEXT("1") || ShotVersion == TEXT("2");
        auto* Generic = LoadObject<UBlueprint>(nullptr, TEXT("/Game/Reditus/Projectiles/BP_TableProjectile.BP_TableProjectile"), nullptr, LOAD_NoWarn);
        if (Generic && (Generic->ParentClass != Shot->GeneratedClass || !Generic->GeneratedClass || Generic->GeneratedClass->HasAnyClassFlags(CLASS_Abstract)))
        { UE_LOG(LogTemp, Error, TEXT("BP_TableProjectile is occupied by an incompatible or abstract class; no edits made.")); return; }
        if (SkillVersion == TEXT("2") && ShotVersion == TEXT("2") && Generic) { UE_LOG(LogTemp, Display, TEXT("REDITUS_TABLE_PROJECTILES_ALREADY_INSTALLED")); return; }
        UEdGraphNode* Entry = nullptr; UK2Node_CallFunction* OldDestroy = nullptr;
        TArray<UEdGraph*> Graphs; Skill->GetAllGraphs(Graphs);
        for (auto* G : Graphs) for (auto* N : G->Nodes)
            if (auto* E = Cast<UK2Node_Event>(N)) if (E->EventReference.GetMemberName() == TEXT("UseSkill")) Entry = E;
        Graphs.Reset(); Shot->GetAllGraphs(Graphs);
        for (auto* G : Graphs) for (auto* N : G->Nodes)
            if (auto* C = Cast<UK2Node_CallFunction>(N)) if (C->FunctionReference.GetMemberName() == TEXT("K2_DestroyActor") && C->GetExecPin() && C->GetExecPin()->LinkedTo.Num()) OldDestroy = C;
        auto* Then = Entry ? Entry->FindPin(UEdGraphSchema_K2::PN_Then) : nullptr;
        if ((!SkillDone && (!Then || Then->LinkedTo.Num())) || (!ShotDone && !OldDestroy))
        { UE_LOG(LogTemp, Error, TEXT("Projectile graphs differ from the audited empty generic skill / existing destruction path. No edits made.")); return; }
        const FString Backup = FPaths::ProjectSavedDir() / TEXT("ReditusBlueprintRepair/TableProjectiles") / FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"));
        IFileManager::Get().MakeDirectory(*Backup, true);
        for (auto* BP : {Skill, Shot})
        {
            FString Source;
            if (!FPackageName::DoesPackageExist(BP->GetOutermost()->GetName(), nullptr, &Source) ||
                IFileManager::Get().Copy(*(Backup / FPaths::GetCleanFilename(Source)), *Source, false) != COPY_OK)
            { UE_LOG(LogTemp, Error, TEXT("Could not back up projectile Blueprints; no edits made.")); return; }
        }
        bool OK = true;
        if (!SkillDone)
        {
            Skill->Modify(); auto* N = AddCall(Entry->GetGraph(), Execute, Entry->NodePosX + 250, Entry->NodePosY, TEXT("Skill"));
            OK = N && Entry->GetGraph()->GetSchema()->TryCreateConnection(Then, N->GetExecPin());
        }
        if (!ShotDone)
        {
            Shot->Modify(); auto* N = AddCall(OldDestroy->GetGraph(), Destroy, OldDestroy->NodePosX + 100, OldDestroy->NodePosY + 180, TEXT("Projectile"));
            if (!N) OK = false;
            else
            {
                const auto Previous = OldDestroy->GetExecPin()->LinkedTo; OldDestroy->GetExecPin()->BreakAllPinLinks();
                for (auto* P : Previous) OK = OldDestroy->GetGraph()->GetSchema()->TryCreateConnection(P, N->GetExecPin()) && OK;
                OldDestroy->NodeComment = TEXT("Original destroy reference; table helper retains immediate destruction for legacy spawns");
            }
        }
        if (!OK) { UE_LOG(LogTemp, Error, TEXT("Table projectile wiring failed; no assets saved. Backup: %s"), *Backup); return; }
        TArray<UPackage*> Packages;
        if (!Generic)
        {
            auto* Package = CreatePackage(TEXT("/Game/Reditus/Projectiles/BP_TableProjectile"));
            Generic = FKismetEditorUtilities::CreateBlueprint(Shot->GeneratedClass, Package, TEXT("BP_TableProjectile"),
                BPTYPE_Normal, UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass(), TEXT("ReditusTableProjectiles"));
            if (!Generic) { UE_LOG(LogTemp, Error, TEXT("Could not create concrete table projectile; no assets saved.")); return; }
            Generic->bGenerateAbstractClass = false;
            FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Generic); FKismetEditorUtilities::CompileBlueprint(Generic);
            if (Generic->Status == BS_Error || !Generic->GeneratedClass || Generic->GeneratedClass->HasAnyClassFlags(CLASS_Abstract))
            { UE_LOG(LogTemp, Error, TEXT("Concrete table projectile compile failed; no assets saved.")); return; }
            FAssetRegistryModule::AssetCreated(Generic); Generic->MarkPackageDirty(); Packages.Add(Package);
        }
        for (auto* BP : {Skill, Shot})
        {
            FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP); FKismetEditorUtilities::CompileBlueprint(BP);
            if (BP->Status == BS_Error) { UE_LOG(LogTemp, Error, TEXT("Table projectile Blueprint compile failed; no assets saved. Backup: %s"), *Backup); return; }
            BP->GetOutermost()->GetMetaData()->SetValue(BP, Version, TEXT("2")); BP->MarkPackageDirty(); Packages.Add(BP->GetOutermost());
        }
        if (!UEditorLoadingAndSavingUtils::SavePackages(Packages, true)) return;
        UE_LOG(LogTemp, Display, TEXT("REDITUS_TABLE_PROJECTILES_SAVED: generic skill rows use DT_Projectiles; legacy skills/classes preserved. Backup: %s"), *Backup);
    }
    FAutoConsoleCommand ProjectileInstall(TEXT("Reditus.InstallTableProjectiles"),
        TEXT("Back up, connect optional table projectiles to generic skills and preserve legacy projectile cleanup; compile/save."), FConsoleCommandDelegate::CreateStatic(&InstallProjectiles));
}
