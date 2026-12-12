#include "CoreMinimal.h"
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "EdGraphSchema_K2.h"
#include "UObject/UnrealType.h"
#include "Components/ActorComponent.h"
#include "FileHelpers.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionTextureObjectParameter.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionCustom.h"
#include "UObject/MetaData.h"
#include "Misc/DateTime.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "AssetRegistryModule.h"

namespace ReditusEliteAuraInstallPrivate
{
    void BuildOutlineMaterial(UMaterial* M)
    {
        M->Modify();M->Expressions.Empty();M->MaterialGraph=nullptr;
        M->BlendMode=BLEND_Translucent;M->SetShadingModel(MSM_Unlit);M->TwoSided=true;
        auto* Texture=NewObject<UMaterialExpressionTextureObjectParameter>(M);Texture->ParameterName=TEXT("AuraTexture");
        Texture->Texture=LoadObject<UTexture>(nullptr,TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
        auto* UV=NewObject<UMaterialExpressionTextureCoordinate>(M);
        auto* Min=NewObject<UMaterialExpressionVectorParameter>(M);Min->ParameterName=TEXT("FrameUVMin");Min->DefaultValue=FLinearColor(0,0,0,0);
        auto* Max=NewObject<UMaterialExpressionVectorParameter>(M);Max->ParameterName=TEXT("FrameUVMax");Max->DefaultValue=FLinearColor(1,1,0,0);
        auto* Texel=NewObject<UMaterialExpressionVectorParameter>(M);Texel->ParameterName=TEXT("TexelSize");Texel->DefaultValue=FLinearColor(1.f/256,1.f/256,0,0);
        auto* Width=NewObject<UMaterialExpressionScalarParameter>(M);Width->ParameterName=TEXT("OutlineWidth");Width->DefaultValue=2.f;
        auto* Glow=NewObject<UMaterialExpressionScalarParameter>(M);Glow->ParameterName=TEXT("GlowWidth");Glow->DefaultValue=3.f;
        auto* Opacity=NewObject<UMaterialExpressionScalarParameter>(M);Opacity->ParameterName=TEXT("AuraOpacity");Opacity->DefaultValue=.55f;
        auto* Color=NewObject<UMaterialExpressionVectorParameter>(M);Color->ParameterName=TEXT("AuraColor");Color->DefaultValue=FLinearColor(1,.025f,.01f,1);
        auto* Brightness=NewObject<UMaterialExpressionScalarParameter>(M);Brightness->ParameterName=TEXT("AuraBrightness");Brightness->DefaultValue=2.f;
        auto* Emissive=NewObject<UMaterialExpressionMultiply>(M);Emissive->A.Connect(0,Color);Emissive->B.Connect(0,Brightness);
        auto* Outline=NewObject<UMaterialExpressionCustom>(M);Outline->OutputType=CMOT_Float1;Outline->Description=TEXT("Bounded sprite alpha outline and glow");
        const auto Input=[Outline](const TCHAR* Name,UMaterialExpression* E) {FCustomInput I;I.InputName=Name;I.Input.Connect(0,E);Outline->Inputs.Add(I);};
        Outline->Inputs.Empty();Input(TEXT("AuraTex"),Texture);Input(TEXT("UV"),UV);Input(TEXT("UVMin"),Min);Input(TEXT("UVMax"),Max);
        Input(TEXT("Texel"),Texel);Input(TEXT("Width"),Width);Input(TEXT("Glow"),Glow);Input(TEXT("Opacity"),Opacity);
        Outline->Code=TEXT(R"HLSL(
struct FFrameAlpha
{
    float Read(Texture2D T, SamplerState S, float2 q, float2 lo, float2 hi, float2 pixel)
    {
        float inside=step(lo.x,q.x)*step(lo.y,q.y)*step(q.x,hi.x)*step(q.y,hi.y);
        return Texture2DSample(T,S,clamp(q,lo+pixel*.5,hi-pixel*.5)).a*inside;
    }
};
FFrameAlpha frame;
float center=frame.Read(AuraTex,AuraTexSampler,UV,UVMin.xy,UVMax.xy,Texel.xy);
float inner=center, middle=center, outer=center;
[unroll] for (int i=0;i<8;++i)
{
    float angle=i*0.78539816339;
    float2 direction=float2(cos(angle),sin(angle))*Texel.xy;
    inner=max(inner,frame.Read(AuraTex,AuraTexSampler,UV+direction*Width,UVMin.xy,UVMax.xy,Texel.xy));
    middle=max(middle,frame.Read(AuraTex,AuraTexSampler,UV+direction*(Width+Glow*.5),UVMin.xy,UVMax.xy,Texel.xy));
    outer=max(outer,frame.Read(AuraTex,AuraTexSampler,UV+direction*(Width+Glow),UVMin.xy,UVMax.xy,Texel.xy));
}
return saturate(max(inner-center,max((middle-center)*.30,(outer-center)*.12)))*Opacity;
)HLSL");
        M->Expressions={Texture,UV,Min,Max,Texel,Width,Glow,Opacity,Color,Brightness,Emissive,Outline};
        int32 Y=-700;for (auto* E:M->Expressions) {E->MaterialExpressionEditorX=-650;E->MaterialExpressionEditorY=Y;Y+=140;}
        Outline->MaterialExpressionEditorX=-200;Outline->MaterialExpressionEditorY=0;Emissive->MaterialExpressionEditorX=-200;Emissive->MaterialExpressionEditorY=-300;
        M->EmissiveColor.Connect(0,Emissive);M->Opacity.Connect(0,Outline);
        M->GetOutermost()->GetMetaData()->SetValue(M,TEXT("ReditusEliteAuraVersion"),TEXT("2"));M->PostEditChange();M->MarkPackageDirty();
    }
    void InstallEliteAura()
    {
        if (!GEditor || GEditor->PlayWorld) { UE_LOG(LogTemp, Error, TEXT("Stop Play before installing the elite aura.")); return; }
        auto* Class = LoadClass<UActorComponent>(nullptr, TEXT("/Script/Chapter1Reditus.ReditusEliteAuraComponent"));
        auto* BP = LoadObject<UBlueprint>(nullptr, TEXT("/Game/OverworldBlueprints/NPCs/MovingEnemyNpc/EnemyNPC.EnemyNPC"));
        if (!Class || !BP || !BP->SimpleConstructionScript) { UE_LOG(LogTemp, Error, TEXT("Build Development Editor and reopen Unreal before installing the elite aura.")); return; }
        USCS_Node* Existing = nullptr;
        for (auto* N : BP->SimpleConstructionScript->GetAllNodes())
            if (N && N->GetVariableName() == TEXT("ReditusEliteAura")) Existing = N;
        if (Existing && Existing->ComponentClass != Class) { UE_LOG(LogTemp, Error, TEXT("ReditusEliteAura is occupied by another component; no edits made.")); return; }
        FString Source;
        if (!FPackageName::DoesPackageExist(BP->GetOutermost()->GetName(), nullptr, &Source)) return;
        const FString Backup = FPaths::ProjectSavedDir() / TEXT("ReditusBlueprintRepair/EliteAura") / FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"));
        IFileManager::Get().MakeDirectory(*Backup, true);
        if (IFileManager::Get().Copy(*(Backup / TEXT("EnemyNPC.uasset")), *Source, false) != COPY_OK)
        { UE_LOG(LogTemp, Error, TEXT("Could not back up EnemyNPC; no edits made.")); return; }

        const FName EliteName(TEXT("IsElite"));
        if (!FindFProperty<FBoolProperty>(BP->GeneratedClass,EliteName))
        {
            FEdGraphPinType Type;Type.PinCategory=UEdGraphSchema_K2::PC_Boolean;
            if (!FBlueprintEditorUtils::AddMemberVariable(BP,EliteName,Type,TEXT("false"))) return;
            auto* Variable=BP->NewVariables.FindByPredicate([EliteName](const FBPVariableDescription& Entry){return Entry.VarName==EliteName;});
            if (Variable) {Variable->PropertyFlags|=CPF_Edit|CPF_BlueprintVisible;Variable->PropertyFlags&=~CPF_DisableEditOnInstance;Variable->Category=FText::FromString(TEXT("Elite Enemy"));}
            FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
        }
        TArray<UPackage*> Packages;
        const TCHAR* MaterialPath = TEXT("/Game/Reditus/Overworld/M_EliteAura");
        auto* M = LoadObject<UMaterial>(nullptr, TEXT("/Game/Reditus/Overworld/M_EliteAura.M_EliteAura"), nullptr, LOAD_NoWarn);
        if (!M)
        {
            UPackage* Package = CreatePackage(MaterialPath);
            M = NewObject<UMaterial>(Package, TEXT("M_EliteAura"), RF_Public | RF_Standalone | RF_Transactional);
            M->BlendMode = BLEND_Translucent;
            M->SetShadingModel(MSM_Unlit);
            M->TwoSided = true;
            auto* Texture = NewObject<UMaterialExpressionTextureSampleParameter2D>(M);
            Texture->ParameterName = TEXT("SpriteTexture");
            Texture->Texture = LoadObject<UTexture>(nullptr, TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
            auto* Color = NewObject<UMaterialExpressionVectorParameter>(M);
            Color->ParameterName = TEXT("AuraColor"); Color->DefaultValue = FLinearColor(1.f, .025f, .01f);
            auto* Brightness = NewObject<UMaterialExpressionScalarParameter>(M);
            Brightness->ParameterName = TEXT("AuraBrightness"); Brightness->DefaultValue = 2.f;
            auto* Opacity = NewObject<UMaterialExpressionScalarParameter>(M);
            Opacity->ParameterName = TEXT("AuraOpacity"); Opacity->DefaultValue = .55f;
            auto* Emissive = NewObject<UMaterialExpressionMultiply>(M);
            Emissive->A.Expression = Color; Emissive->B.Expression = Brightness;
            auto* Alpha = NewObject<UMaterialExpressionMultiply>(M);
            Alpha->A.Expression = Texture; Alpha->A.OutputIndex = 4; Alpha->B.Expression = Opacity;
            M->Expressions = {Texture, Color, Brightness, Opacity, Emissive, Alpha};
            Texture->MaterialExpressionEditorX = -500; Color->MaterialExpressionEditorX = -500; Color->MaterialExpressionEditorY = -240;
            Brightness->MaterialExpressionEditorX = -500; Brightness->MaterialExpressionEditorY = -120;
            Opacity->MaterialExpressionEditorX = -500; Opacity->MaterialExpressionEditorY = 220;
            Emissive->MaterialExpressionEditorX = -180; Emissive->MaterialExpressionEditorY = -200;
            Alpha->MaterialExpressionEditorX = -180; Alpha->MaterialExpressionEditorY = 120;
            M->EmissiveColor.Expression = Emissive; M->Opacity.Expression = Alpha;
            M->PostEditChange(); M->MarkPackageDirty(); FAssetRegistryModule::AssetCreated(M); Packages.Add(Package);
        }
        if (M->GetOutermost()->GetMetaData()->GetValue(M,TEXT("ReditusEliteAuraVersion"))!=TEXT("2"))
        {
            FString MaterialFile;
            if (FPackageName::DoesPackageExist(M->GetOutermost()->GetName(),nullptr,&MaterialFile))
                if (IFileManager::Get().Copy(*(Backup/TEXT("M_EliteAura.uasset")),*MaterialFile,false)!=COPY_OK) return;
            BuildOutlineMaterial(M);Packages.AddUnique(M->GetOutermost());
        }
        if (!Existing)
        {
            BP->Modify(); BP->SimpleConstructionScript->Modify();
            auto* N = BP->SimpleConstructionScript->CreateNode(Class, TEXT("ReditusEliteAura"));
            if (!N) return;
            BP->SimpleConstructionScript->AddNode(N);
            FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
            FKismetEditorUtilities::CompileBlueprint(BP);
            if (BP->Status == BS_Error) { UE_LOG(LogTemp, Error, TEXT("EnemyNPC compile failed; no packages saved. Backup: %s"), *Backup); return; }
            BP->MarkPackageDirty(); Packages.Add(BP->GetOutermost());
        }
        else if (BP->GetOutermost()->IsDirty())
        {
            FKismetEditorUtilities::CompileBlueprint(BP);
            if (BP->Status==BS_Error) return;
            Packages.AddUnique(BP->GetOutermost());
        }
        if (Packages.Num() && !UEditorLoadingAndSavingUtils::SavePackages(Packages, true)) return;
        UE_LOG(LogTemp, Display, TEXT("REDITUS_ELITE_AURA_SAVED: EnemyNPC > ReditusEliteAura > Is Elite (default off); editable M_EliteAura. Backup: %s"), *Backup);
    }
    FAutoConsoleCommand EliteAuraInstall(TEXT("Reditus.InstallEliteAura"),
        TEXT("Back up EnemyNPC, add the opt-in elite aura component/material, compile and save."), FConsoleCommandDelegate::CreateStatic(&InstallEliteAura));
}
