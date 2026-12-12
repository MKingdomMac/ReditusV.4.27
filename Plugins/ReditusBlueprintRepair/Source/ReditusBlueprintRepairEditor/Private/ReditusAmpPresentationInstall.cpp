#include "CoreMinimal.h"
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "Components/ActorComponent.h"
#include "FileHelpers.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialInstance.h"
#include "Misc/DateTime.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleEmitter.h"
#include "Particles/ParticleLODLevel.h"
#include "Particles/ParticleModuleRequired.h"
#include "UObject/Package.h"

namespace
{
    void InstallAmpPresentation()
    {
        if (!GEditor || GEditor->PlayWorld) { UE_LOG(LogTemp,Error,TEXT("Stop Play before installing AMP presentation.")); return; }
        UClass* Class=LoadClass<UActorComponent>(nullptr,TEXT("/Script/Chapter1Reditus.ReditusAmpPresentationComponent"));
        auto* BP=LoadObject<UBlueprint>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleController.BP_BattleController"));
        if (!Class || !BP || !BP->SimpleConstructionScript) { UE_LOG(LogTemp,Error,TEXT("AMP component/controller is unavailable. Build and restart the editor first.")); return; }
        TSet<UMaterial*> Materials;
        for (const TCHAR* Name:{TEXT("PS_GPS_Buff_Nebula"),TEXT("PS_GPS_Buff_Nebula1"),TEXT("PS_GPS_Buff_Nebula2")})
        {
            const FString Path=FString(TEXT("/Game/Particles/GoodParticleStatus/Particles/Buff_Status/"))+Name+TEXT(".")+Name;
            auto* Particle=LoadObject<UParticleSystem>(nullptr,*Path);
            if (!Particle) { UE_LOG(LogTemp,Error,TEXT("Missing AMP particle %s"),*Path); return; }
            for (auto* Emitter:Particle->Emitters) if (Emitter)
                for (auto* LOD:Emitter->LODLevels) if (LOD && LOD->bEnabled && LOD->RequiredModule && LOD->RequiredModule->Material)
                {
                    auto* Material=LOD->RequiredModule->Material->GetMaterial();
                    if (Material && Material->GetOutermost()->GetName().StartsWith(TEXT("/Game/")) && Material->EmissiveColor.Expression)
                        Materials.Add(Material);
                }
        }
        const FString Backup=FPaths::ProjectSavedDir()/TEXT("ReditusAmpPresentation")/FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"));
        auto BackUp=[&](UPackage* Package) -> bool
        {
            FString Source; if (!FPackageName::DoesPackageExist(Package->GetName(),nullptr,&Source)) return false;
            const FString Dest=Backup/Package->GetName().Mid(1)+TEXT(".uasset");
            IFileManager::Get().MakeDirectory(*FPaths::GetPath(Dest),true);
            return IFileManager::Get().Copy(*Dest,*Source,false)==COPY_OK;
        };
        if (!BackUp(BP->GetOutermost())) { UE_LOG(LogTemp,Error,TEXT("Could not back up the AMP controller.")); return; }
        for (auto* M:Materials) if (!BackUp(M->GetOutermost())) { UE_LOG(LogTemp,Error,TEXT("Could not back up AMP material %s"),*M->GetPathName()); return; }
        TArray<UPackage*> Packages; int32 Added=0;
        for (auto* M:Materials)
        {
            bool Exists=false;
            for (auto* Expression:M->Expressions) if (auto* Parameter=Cast<UMaterialExpressionScalarParameter>(Expression))
                if (Parameter->ParameterName==TEXT("ReditusAMPBrightness")) Exists=true;
            if (Exists) continue;
            M->Modify(); M->PreEditChange(nullptr);
            auto* Brightness=NewObject<UMaterialExpressionScalarParameter>(M);
            Brightness->ParameterName=TEXT("ReditusAMPBrightness"); Brightness->DefaultValue=1.f;
            Brightness->Group=TEXT("AMP Presentation"); Brightness->Desc=TEXT("Per-unit AMP brightness; default 1 preserves every other use of this material.");
            Brightness->MaterialExpressionEditorX=M->EmissiveColor.Expression->MaterialExpressionEditorX+200;
            Brightness->MaterialExpressionEditorY=M->EmissiveColor.Expression->MaterialExpressionEditorY+160;
            auto* Multiply=NewObject<UMaterialExpressionMultiply>(M);
            Multiply->A=M->EmissiveColor; Multiply->B.Expression=Brightness;
            Multiply->MaterialExpressionEditorX=Brightness->MaterialExpressionEditorX+220;
            Multiply->MaterialExpressionEditorY=Brightness->MaterialExpressionEditorY-160;
            Multiply->Desc=TEXT("AMP brightness (neutral at 1)");
            M->Expressions.Add(Brightness); M->Expressions.Add(Multiply);
            M->EmissiveColor.Expression=Multiply; M->EmissiveColor.OutputIndex=0;
            M->EmissiveColor.Mask=0; M->EmissiveColor.UseConstant=false;
            M->PostEditChange(); M->MarkPackageDirty(); Packages.AddUnique(M->GetOutermost()); ++Added;
        }
        USCS_Node* Existing=nullptr;
        for (auto* N:BP->SimpleConstructionScript->GetAllNodes()) if (N && N->GetVariableName()==TEXT("ReditusAmpPresentation")) Existing=N;
        if (Existing && Existing->ComponentClass!=Class) { UE_LOG(LogTemp,Error,TEXT("AMP component name is occupied by another class.")); return; }
        if (!Existing)
        {
            BP->Modify(); BP->SimpleConstructionScript->Modify();
            auto* N=BP->SimpleConstructionScript->CreateNode(Class,TEXT("ReditusAmpPresentation"));
            BP->SimpleConstructionScript->AddNode(N);
            FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
            FKismetEditorUtilities::CompileBlueprint(BP);
            if (BP->Status==BS_Error) { UE_LOG(LogTemp,Error,TEXT("AMP controller did not compile; no packages saved. Backup: %s"),*Backup); return; }
            BP->MarkPackageDirty(); Packages.AddUnique(BP->GetOutermost());
        }
        if (Packages.Num() && !UEditorLoadingAndSavingUtils::SavePackages(Packages,true))
        { UE_LOG(LogTemp,Error,TEXT("AMP presentation could not be saved. Backup: %s"),*Backup); return; }
        UE_LOG(LogTemp,Display,TEXT("REDITUS_AMP_PRESENTATION_SAVED: editable controller component, %d new neutral-default material parameters (%d source materials). Backup: %s"),Added,Materials.Num(),*Backup);
    }
    FAutoConsoleCommand AmpPresentationInstall(TEXT("Reditus.InstallAmpPresentation"),
        TEXT("Back up and install editable AMP presentation plus neutral material brightness parameters; compile and save."),
        FConsoleCommandDelegate::CreateStatic(&InstallAmpPresentation));
}
