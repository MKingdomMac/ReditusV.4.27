#include "CoreMinimal.h"
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/InheritableComponentHandler.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/Selection.h"
#include "EngineUtils.h"
#include "Components/ChildActorComponent.h"
#include "Camera/CameraComponent.h"
#include "AssetRegistryModule.h"
#include "EdGraphSchema_K2.h"
#include "FileHelpers.h"
#include "HAL/IConsoleManager.h"
#include "K2Node_CallParentFunction.h"
#include "K2Node_DynamicCast.h"
#include "K2Node_FunctionEntry.h"
#include "K2Node_MakeArray.h"
#include "K2Node_VariableGet.h"
#include "K2Node_VariableSet.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "UObject/MetaData.h"
#include "UObject/UnrealType.h"

// Creates an ordinary, editable child Blueprint. No new runtime class or global
// actor lookup is needed: each construction rebuilds references to its own SCS children.
namespace ReditusBattleScenePreset
{
    const TCHAR* PresetPath=TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleSceneActor");
    const TCHAR* CameraPresetPath=TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleSceneCamera");
    const FName VersionKey(TEXT("ReditusBattleScenePresetVersion"));
    struct FPart
    {
        FName ComponentName;
        FName Field;
        int32 Index=INDEX_NONE;
        AActor* Source=nullptr;
        FTransform Relative;
    };

    AActor* ActorProperty(UObject* Object,FName Name)
    {
        auto* Property=FindFProperty<FObjectPropertyBase>(Object->GetClass(),Name);
        return Property ? Cast<AActor>(Property->GetObjectPropertyValue_InContainer(Object)) : nullptr;
    }

    TArray<AActor*> ActorArray(UObject* Object,FName Name)
    {
        TArray<AActor*> Result;
        auto* Property=FindFProperty<FArrayProperty>(Object->GetClass(),Name);
        auto* Inner=Property ? CastField<FObjectPropertyBase>(Property->Inner) : nullptr;
        if (!Inner) return Result;
        FScriptArrayHelper Array(Property,Property->ContainerPtrToValuePtr<void>(Object));
        for (int32 I=0;I<Array.Num();++I) Result.Add(Cast<AActor>(Inner->GetObjectPropertyValue(Array.GetRawPtr(I))));
        return Result;
    }

    bool Collect(AActor* Reference,TArray<FPart>& Parts)
    {
        if (!Reference || Reference->GetActorScale3D().GetAbsMin()<KINDA_SMALL_NUMBER) return false;
        TSet<AActor*> Unique;
        for (FName Field:{FName(TEXT("playerSpawnLocations")),FName(TEXT("enemySpawnLocations"))})
        {
            const auto Actors=ActorArray(Reference,Field);
            if (Actors.Num()!=4) return false;
            for (int32 I=0;I<Actors.Num();++I)
            {
                auto* Actor=Actors[I];
                if (!IsValid(Actor) || Actor->GetWorld()!=Reference->GetWorld() || Unique.Contains(Actor)) return false;
                Unique.Add(Actor);
                FPart Part;
                Part.ComponentName=*FString::Printf(TEXT("%sSpawn_%02d"),Field==TEXT("playerSpawnLocations") ? TEXT("Player") : TEXT("Enemy"),I+1);
                Part.Field=Field;Part.Index=I;Part.Source=Actor;
                Part.Relative=Actor->GetActorTransform().GetRelativeTransform(Reference->GetActorTransform());
                Parts.Add(Part);
            }
        }
        for (FName Field:{FName(TEXT("staticCamera")),FName(TEXT("PlayerForwardLocation"))})
        {
            auto* Actor=ActorProperty(Reference,Field);
            if (!IsValid(Actor) || Actor->GetWorld()!=Reference->GetWorld() || Unique.Contains(Actor)) return false;
            Unique.Add(Actor);
            FPart Part;Part.ComponentName=Field==TEXT("staticCamera") ? TEXT("BattleCamera") : TEXT("PlayerForwardMarker");
            Part.Field=Field;Part.Source=Actor;
            Part.Relative=Actor->GetActorTransform().GetRelativeTransform(Reference->GetActorTransform());Parts.Add(Part);
        }
        return true;
    }

    template<class T> T* Node(UEdGraph* Graph,int32 X,int32 Y)
    {
        auto* Result=NewObject<T>(Graph,NAME_None,RF_Transactional);
        Graph->AddNode(Result,false,false);Result->CreateNewGuid();Result->NodePosX=X;Result->NodePosY=Y;
        return Result;
    }

    bool Link(UEdGraphPin* A,UEdGraphPin* B)
    {
        return A && B && A->GetOwningNode()->GetGraph()->GetSchema()->TryCreateConnection(A,B);
    }

    UEdGraphPin* ChildReference(UEdGraph* Graph,const FPart& Part,int32 Y)
    {
        auto* Component=Node<UK2Node_VariableGet>(Graph,450,Y);
        Component->VariableReference.SetSelfMember(Part.ComponentName);Component->AllocateDefaultPins();
        auto* Child=Node<UK2Node_VariableGet>(Graph,680,Y);
        Child->VariableReference.SetExternalMember(TEXT("ChildActor"),UChildActorComponent::StaticClass());Child->AllocateDefaultPins();
        auto* Cast=Node<UK2Node_DynamicCast>(Graph,920,Y);
        Cast->TargetType=Part.Source->GetClass();Cast->SetPurity(true);Cast->AllocateDefaultPins();
        if (!Link(Component->GetValuePin(),Child->FindPin(UEdGraphSchema_K2::PN_Self)) ||
            !Link(Child->GetValuePin(),Cast->GetCastSourcePin())) return nullptr;
        return Cast->GetCastResultPin();
    }

    bool Wire(UBlueprint* Blueprint,const TArray<FPart>& Parts)
    {
        auto* Graph=FBlueprintEditorUtils::FindUserConstructionScript(Blueprint);
        if (!Graph) return false;
        UK2Node_CallParentFunction* Parent=nullptr;
        for (auto* Raw:Graph->Nodes) if (auto* Call=Cast<UK2Node_CallParentFunction>(Raw)) Parent=Call;
        if (!Parent) return false;
        // Preserve the original radius/scale construction before assigning internal children.
        UEdGraphPin* Tail=Parent->GetThenPin();
        int32 Row=0;
        for (FName Field:{FName(TEXT("playerSpawnLocations")),FName(TEXT("enemySpawnLocations")),FName(TEXT("staticCamera")),FName(TEXT("PlayerForwardLocation"))})
        {
            auto* Set=Node<UK2Node_VariableSet>(Graph,1520,Row*220);
            Set->VariableReference.SetSelfMember(Field);Set->AllocateDefaultPins();
            Set->NodeComment=TEXT("Use this scene's attached actors; never keep references to the source level or another copy");
            if (!Link(Tail,Set->GetExecPin())) return false;
            Tail=Set->FindPin(UEdGraphSchema_K2::PN_Then);
            TArray<const FPart*> Matching;
            for (const auto& Part:Parts) if (Part.Field==Field) Matching.Add(&Part);
            if (Matching.Num()==4)
            {
                auto* Array=Node<UK2Node_MakeArray>(Graph,1240,Row*220);Array->NumInputs=4;Array->AllocateDefaultPins();
                if (!Link(Array->GetOutputPin(),Set->FindPin(Field))) return false;
                for (int32 I=0;I<Matching.Num();++I)
                {
                    if (!Link(ChildReference(Graph,*Matching[I],Row*220),Array->FindPin(Array->GetPinName(I)))) return false;
                    ++Row;
                }
            }
            else if (Matching.Num()==1)
            {
                if (!Link(ChildReference(Graph,*Matching[0],Row*220),Set->FindPin(Field))) return false;
                ++Row;
            }
            else return false;
        }
        return true;
    }

    UClass* CameraPresetClass(AActor* Source,TArray<UPackage*>& Packages)
    {
        if (auto* Existing=LoadObject<UBlueprint>(nullptr,*(FString(CameraPresetPath)+TEXT(".BP_BattleSceneCamera")),nullptr,LOAD_NoWarn)) return Existing->GeneratedClass;
        if (FPackageName::DoesPackageExist(CameraPresetPath)) return nullptr;
        auto* Camera=Source ? Source->FindComponentByClass<UCameraComponent>() : nullptr;
        auto* Parent=Source ? Cast<UBlueprint>(Source->GetClass()->ClassGeneratedBy) : nullptr;
        USCS_Node* CameraNode=nullptr;
        if (Camera && Parent && Parent->SimpleConstructionScript)
            for (auto* Candidate:Parent->SimpleConstructionScript->GetAllNodes())
                if (Candidate->GetVariableName()==Camera->GetFName()) CameraNode=Candidate;
        if (!Camera || !CameraNode) return nullptr;
        auto* Package=CreatePackage(CameraPresetPath);
        auto* Blueprint=FKismetEditorUtilities::CreateBlueprint(Source->GetClass(),Package,TEXT("BP_BattleSceneCamera"),BPTYPE_Normal,UBlueprint::StaticClass(),UBlueprintGeneratedClass::StaticClass());
        if (!Blueprint) return nullptr;
        auto* Override=Cast<UCameraComponent>(Blueprint->GetInheritableComponentHandler(true)->CreateOverridenComponentTemplate(FComponentKey(CameraNode)));
        if (!Override) return nullptr;
        // SCS components are reconstructed from class templates in UE4. Put the
        // source camera's editable component values in a real inherited override.
        for (TFieldIterator<FProperty> It(UCameraComponent::StaticClass());It;++It)
            if (It->HasAnyPropertyFlags(CPF_Edit) && !It->HasAnyPropertyFlags(CPF_Transient | CPF_Deprecated | CPF_EditConst))
                It->CopyCompleteValue(It->ContainerPtrToValuePtr<void>(Override),It->ContainerPtrToValuePtr<void>(Camera));
        Override->SetRelativeTransform(FTransform::Identity);
        Blueprint->BlueprintDescription=TEXT("Battle Scene preset camera. Inherited BP_Camera behavior, with BP_Camera2's editable camera component settings preserved. Position belongs to the Battle Scene Actor's BattleCamera component.");
        FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);FKismetEditorUtilities::CompileBlueprint(Blueprint);
        if (Blueprint->Status==BS_Error) return nullptr;
        Package->GetMetaData()->SetValue(Blueprint,VersionKey,TEXT("1"));
        Blueprint->MarkPackageDirty();FAssetRegistryModule::AssetCreated(Blueprint);Packages.AddUnique(Package);
        return Blueprint->GeneratedClass;
    }

    void CompleteCameraCapture(UBlueprint* Blueprint)
    {
        if (Blueprint->GetOutermost()->GetMetaData()->GetValue(Blueprint,VersionKey)!=FString(TEXT("1"))) return;
        auto* World=GEditor->GetEditorWorldContext().World();AActor* Reference=nullptr;
        for (TActorIterator<AActor> It(World);It;++It)
            if (It->GetActorLabel()==TEXT("BP_InteractionBattle2") && It->GetFolderPath()==TEXT("BATTLESCENE")) Reference=*It;
        if (!Reference || World->GetOutermost()->GetName()!=TEXT("/Game/maps/testmap")) return;
        UChildActorComponent* Component=nullptr;
        for (auto* Candidate:Blueprint->SimpleConstructionScript->GetAllNodes())
            if (Candidate->GetVariableName()==TEXT("BattleCamera")) Component=Cast<UChildActorComponent>(Candidate->ComponentTemplate);
        if (!Component) return;
        TArray<UPackage*> Packages;
        auto* CameraClass=CameraPresetClass(ActorProperty(Reference,TEXT("staticCamera")),Packages);
        if (!CameraClass) return;
        Component->Modify();Component->SetChildActorClass(CameraClass);
        FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);FKismetEditorUtilities::CompileBlueprint(Blueprint);
        if (Blueprint->Status==BS_Error) return;
        Blueprint->GetOutermost()->GetMetaData()->SetValue(Blueprint,VersionKey,TEXT("2"));
        Blueprint->MarkPackageDirty();Packages.AddUnique(Blueprint->GetOutermost());
        if (UEditorLoadingAndSavingUtils::SavePackages(Packages,true))
        { UE_LOG(LogTemp,Display,TEXT("REDITUS_BATTLE_SCENE_CAMERA_SAVED: source component settings captured in the editable BP_BattleSceneCamera inherited override.")); }
    }

    void Create()
    {
        if (!GEditor || GEditor->PlayWorld) { UE_LOG(LogTemp,Error,TEXT("Stop Play before creating the Battle Scene preset."));return; }
        if (FPackageName::DoesPackageExist(PresetPath) || FindObject<UObject>(nullptr,*(FString(PresetPath)+TEXT(".BP_BattleSceneActor"))))
        {
            auto* Existing=LoadObject<UBlueprint>(nullptr,*(FString(PresetPath)+TEXT(".BP_BattleSceneActor")));
            if (Existing) CompleteCameraCapture(Existing);
            UE_LOG(LogTemp,Display,TEXT("REDITUS_BATTLE_SCENE_EXISTS: existing designer asset preserved; no overwrite."));return;
        }
        auto* World=GEditor->GetEditorWorldContext().World();
        auto* Expected=LoadClass<AActor>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_InteractionBattle.BP_InteractionBattle_C"));
        if (!World || !Expected) return;
        TArray<AActor*> Candidates;
        for (TActorIterator<AActor> It(World,Expected);It;++It)
            if (It->GetActorLabel()==TEXT("BP_InteractionBattle2") && It->GetFolderPath()==TEXT("BATTLESCENE")) Candidates.Add(*It);
        if (Candidates.Num()!=1 || !World->GetOutermost()->GetName().Equals(TEXT("/Game/maps/testmap")))
        { UE_LOG(LogTemp,Error,TEXT("Load testmap with its original BATTLESCENE/BP_InteractionBattle2 before capturing this preset."));return; }
        auto* Reference=Candidates[0];TArray<FPart> Parts;
        if (!Collect(Reference,Parts)) { UE_LOG(LogTemp,Error,TEXT("The reference must have four valid ordered spawns per side, a static camera and a forward marker."));return; }
        USCS_Node* InheritedRoot=nullptr;
        for (UClass* Class=Expected;Class;Class=Class->GetSuperClass())
            if (auto* Parent=Cast<UBlueprint>(Class->ClassGeneratedBy)) if (Parent->SimpleConstructionScript)
                for (auto* Root:Parent->SimpleConstructionScript->GetRootNodes())
                    if (Root->GetVariableName()==Reference->GetRootComponent()->GetFName()) InheritedRoot=Root;
        if (!InheritedRoot) { UE_LOG(LogTemp,Error,TEXT("Could not resolve the inherited battle root; no assets changed."));return; }
        TArray<UPackage*> Packages;
        UClass* CameraClass=CameraPresetClass(ActorProperty(Reference,TEXT("staticCamera")),Packages);
        if (!CameraClass) return;
        auto* Package=CreatePackage(PresetPath);
        auto* Blueprint=FKismetEditorUtilities::CreateBlueprint(Expected,Package,TEXT("BP_BattleSceneActor"),BPTYPE_Normal,UBlueprint::StaticClass(),UBlueprintGeneratedClass::StaticClass());
        if (!Blueprint) return;
        Blueprint->BlueprintDescription=TEXT("Ready-to-place testmap InteractionBattle2 layout. Four ordered spawns per side, battle camera and player forward marker follow this actor. Existing BP_InteractionBattle remains the manual option.");
        for (const auto& Part:Parts)
        {
            auto* SCSNode=Blueprint->SimpleConstructionScript->CreateNode(UChildActorComponent::StaticClass(),Part.ComponentName);
            auto* Component=CastChecked<UChildActorComponent>(SCSNode->ComponentTemplate);
            if (Part.Field==TEXT("staticCamera")) Component->SetChildActorClass(CameraClass);
            else Component->SetChildActorClass(Part.Source->GetClass(),Part.Source);
            // The component holds the captured placement; the nested actor starts at its local origin.
            if (auto* Root=Component->GetChildActorTemplate()->GetRootComponent()) Root->SetRelativeTransform(FTransform::Identity);
            Component->SetRelativeTransform(Part.Relative);SCSNode->SetParent(InheritedRoot);
            SCSNode->SetMetaData(TEXT("Category"),TEXT("Battle Scene Layout"));
            Blueprint->SimpleConstructionScript->AddNode(SCSNode);
        }
        FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);FKismetEditorUtilities::CompileBlueprint(Blueprint);
        if (Blueprint->Status==BS_Error || !Wire(Blueprint,Parts))
        { UE_LOG(LogTemp,Error,TEXT("Battle Scene component/wiring validation failed; preset not saved."));return; }
        FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);FKismetEditorUtilities::CompileBlueprint(Blueprint);
        if (Blueprint->Status==BS_Error) { UE_LOG(LogTemp,Error,TEXT("Battle Scene construction did not compile; preset not saved."));return; }
        auto* Defaults=Blueprint->GeneratedClass->GetDefaultObject();
        for (FName Name:{FName(TEXT("radius")),FName(TEXT("dynamicCamera")),FName(TEXT("overrideBattleTransition")),FName(TEXT("overrideBattleTheme")),FName(TEXT("fleeChance"))})
            if (auto* Property=FindFProperty<FProperty>(Expected,Name))
                Property->CopyCompleteValue(Property->ContainerPtrToValuePtr<void>(Defaults),Property->ContainerPtrToValuePtr<void>(Reference));
        Defaults->MarkPackageDirty();
        Package->GetMetaData()->SetValue(Blueprint,VersionKey,TEXT("2"));
        Package->GetMetaData()->SetValue(Blueprint,TEXT("ReditusBattleSceneSource"),*Reference->GetPathName());
        Blueprint->MarkPackageDirty();FAssetRegistryModule::AssetCreated(Blueprint);
        Packages.AddUnique(Package);
        if (UEditorLoadingAndSavingUtils::SavePackages(Packages,true))
            UE_LOG(LogTemp,Display,TEXT("REDITUS_BATTLE_SCENE_SAVED: %s; ten owned children, editable construction, manual source and level unchanged."),PresetPath);
    }

    bool ValidateInstance(AActor* Scene,const TArray<FPart>& Parts,const FTransform& ExpectedTransform,TSet<AActor*>& Children)
    {
        if (!Scene) return false;
        bool OK=Scene->GetActorTransform().Equals(ExpectedTransform,.01f);
        if (!OK) { UE_LOG(LogTemp,Error,TEXT("Battle Scene parent transform mismatch: %s; expected %s, actual %s"),*Scene->GetName(),*ExpectedTransform.ToHumanReadableString(),*Scene->GetActorTransform().ToHumanReadableString()); }
        for (const auto& Part:Parts)
        {
            AActor* Actor=Part.Index==INDEX_NONE ? ActorProperty(Scene,Part.Field) : ActorArray(Scene,Part.Field).IsValidIndex(Part.Index) ? ActorArray(Scene,Part.Field)[Part.Index] : nullptr;
            UChildActorComponent* Component=nullptr;
            TInlineComponentArray<UChildActorComponent*> Components(Scene);
            for (auto* Candidate:Components)
                if (Candidate->GetFName()==Part.ComponentName) Component=Candidate;
            const bool Matches=Actor && Component && Component->GetChildActor()==Actor && Actor->GetParentActor()==Scene && !Children.Contains(Actor) && Actor!=Part.Source &&
                Actor->GetActorTransform().Equals(Part.Relative*ExpectedTransform,.03f);
            OK=Matches && OK;
            if (Actor) Children.Add(Actor);
            if (!Matches) UE_LOG(LogTemp,Error,TEXT("Battle Scene child mismatch: %s on %s"),*Part.ComponentName.ToString(),*Scene->GetName());
        }
        if (auto* Camera=ActorProperty(Scene,TEXT("staticCamera")))
        {
            auto* Actual=Camera->FindComponentByClass<UCameraComponent>();
            auto* Source=Parts[8].Source->FindComponentByClass<UCameraComponent>();
            const bool CameraOK=Actual && Source && FMath::IsNearlyEqual(Actual->FieldOfView,Source->FieldOfView) &&
                FMath::IsNearlyEqual(Actual->AspectRatio,Source->AspectRatio) && Actual->bConstrainAspectRatio==Source->bConstrainAspectRatio &&
                Actual->ProjectionMode==Source->ProjectionMode && FPostProcessSettings::StaticStruct()->CompareScriptStruct(&Actual->PostProcessSettings,&Source->PostProcessSettings,PPF_None);
            if (!CameraOK)
            {
                UE_LOG(LogTemp,Error,TEXT("Battle Scene camera settings mismatch on %s"),*Scene->GetName());
                if (Actual && Source) for (TFieldIterator<FProperty> It(FPostProcessSettings::StaticStruct());It;++It)
                    if (!It->Identical_InContainer(&Actual->PostProcessSettings,&Source->PostProcessSettings))
                    { UE_LOG(LogTemp,Error,TEXT("  Camera property differs: %s"),*It->GetName()); }
            }
            OK=CameraOK && OK;
        }
        return OK;
    }

    void Verify()
    {
        if (!GEditor || GEditor->PlayWorld) return;
        auto* World=GEditor->GetEditorWorldContext().World();
        AActor* Reference=nullptr;
        for (TActorIterator<AActor> It(World);It;++It) if (It->GetActorLabel()==TEXT("BP_InteractionBattle2")) Reference=*It;
        TArray<FPart> Parts;
        auto* Blueprint=LoadObject<UBlueprint>(nullptr,*(FString(PresetPath)+TEXT(".BP_BattleSceneActor")));
        if (!Blueprint || !Collect(Reference,Parts)) return;
        TSet<AActor*> Before;for (TActorIterator<AActor> It(World);It;++It) Before.Add(*It);
        const bool WasDirty=World->GetOutermost()->IsDirty();
        TArray<AActor*> Selection;GEditor->GetSelectedActors()->GetSelectedObjects<AActor>(Selection);
        FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        Params.ObjectFlags|=RF_Transactional;
        FTransform Transform=Reference->GetActorTransform();Transform.AddToTranslation(FVector(6000,0,0));
        auto* First=World->SpawnActor<AActor>(Blueprint->GeneratedClass,Transform,Params);
        if (!First) { UE_LOG(LogTemp,Error,TEXT("Could not spawn a Battle Scene test instance."));return; }
        TSet<AActor*> Children;bool OK=ValidateInstance(First,Parts,Transform,Children);
        FTransform Moved=Transform;Moved.SetLocation(Transform.GetLocation()+FVector(0,2000,150));Moved.SetRotation(FRotator(0,65,0).Quaternion());
        First->SetActorTransform(Moved);First->RerunConstructionScripts();
        Children.Empty();OK=ValidateInstance(First,Parts,Moved,Children) && OK;
        GEditor->SelectNone(false,true,false);GEditor->SelectActor(First,true,false);GEditor->edactDuplicateSelected(World->GetCurrentLevel(),false);
        TArray<AActor*> Duplicated;GEditor->GetSelectedActors()->GetSelectedObjects<AActor>(Duplicated);
        auto* Second=Duplicated.Num()==1 ? Duplicated[0] : nullptr;
        UE_LOG(LogTemp,Display,TEXT("REDITUS_BATTLE_SCENE_DUPLICATION: selected %d; new actor %s"),Duplicated.Num(),*GetNameSafe(Second));
        OK=Second && Second!=First && ValidateInstance(Second,Parts,Moved,Children) && OK;
        if (Second)
        {
            FTransform Other=Moved;Other.AddToTranslation(FVector(1800,0,0));Second->SetActorTransform(Other);Second->RerunConstructionScripts();
            Children.Empty();OK=ValidateInstance(First,Parts,Moved,Children) && ValidateInstance(Second,Parts,Other,Children) && OK;
        }
        TArray<AActor*> Temporary;for (TActorIterator<AActor> It(World);It;++It) if (!Before.Contains(*It) && !It->GetParentActor()) Temporary.Add(*It);
        GEditor->SelectNone(false,true,false);
        for (auto* Actor:Temporary) World->EditorDestroyActor(Actor,false);
        for (auto* Actor:Selection) if (IsValid(Actor)) GEditor->SelectActor(Actor,true,false);
        GEditor->NoteSelectionChange();
        TSet<AActor*> After;for (TActorIterator<AActor> It(World);It;++It) After.Add(*It);
        UE_LOG(LogTemp,Display,TEXT("REDITUS_BATTLE_SCENE_CLEANUP: before %d, after %d, owned children verified %d"),Before.Num(),After.Num(),Children.Num());
        OK=Before.Num()==After.Num() && Before.Includes(After) && OK;
        World->GetOutermost()->SetDirtyFlag(WasDirty);
        if (OK) { UE_LOG(LogTemp,Display,TEXT("REDITUS_BATTLE_SCENE_VERIFIED: ordered 4+4 spawns, camera settings, forward marker, moved/rotated construction, real editor duplication, distinct owned references, full cleanup.")); }
        else { UE_LOG(LogTemp,Error,TEXT("REDITUS_BATTLE_SCENE_VERIFICATION_FAILED; temporary actors cleaned up.")); }
    }

    FAutoConsoleCommand CreateCommand(TEXT("Reditus.CreateBattleScenePreset"),TEXT("Capture testmap BATTLESCENE/BP_InteractionBattle2 as an editable, self-contained Battle Scene Actor, without replacing the manual setup."),FConsoleCommandDelegate::CreateStatic(&Create));
    FAutoConsoleCommand VerifyCommand(TEXT("Reditus.VerifyBattleScenePreset"),TEXT("Verify placement, move/rotation, editor duplication and owned references; clean up all temporary actors."),FConsoleCommandDelegate::CreateStatic(&Verify));
}
