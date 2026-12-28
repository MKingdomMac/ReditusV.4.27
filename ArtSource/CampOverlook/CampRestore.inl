// Staging commandlet only. Include after CampLayout.inl with UnrealEd linked.
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "Editor/UnrealEd/Public/Kismet2/KismetEditorUtilities.h"
#include "Engine/Level.h"
#include "Engine/LevelScriptBlueprint.h"
#include "Engine/LevelScriptActor.h"
#include "GameFramework/WorldSettings.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "Engine/StaticMeshActor.h"
#include "Sections/MovieScene3DTransformSection.h"
static FAutoConsoleCommandWithWorldAndArgs CourtRestore(TEXT("Camp.Restore"),TEXT("Isolated camp build only"),
 FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* W){
    if(!W||W->IsGameWorld()||Args.Num()==0||!W->GetName().EndsWith("RediitCampV2"))return;
    const FString Dir=FPaths::ProjectSavedDir();
    if(Args[0]==TEXT("gesture") && Args.Num()==2 && Args[1].StartsWith(TEXT("/Game/CampOverlook/LS_RC2_"))){
       auto* Section=FindObject<UMovieScene3DTransformSection>(nullptr,*Args[1]);
       if(!Section)return;
       Section->Modify();
       static_cast<UMovieSceneSection*>(Section)->SetBlendType(EMovieSceneBlendType::Additive);
       Section->SetMask(FMovieSceneTransformMask(EMovieSceneTransformChannel::Translation));
       Section->SetCompletionMode(EMovieSceneCompletionMode::RestoreState);
       UE_LOG(LogTemp,Display,TEXT("OBSERV additive %s"),*Args[1]);
       return;
    }
    if(Args[0]==TEXT("retarget")){
       auto BP=W->PersistentLevel->GetLevelScriptBlueprint(true);
       if(!BP)return;
       BP->Modify();
       TArray<UEdGraph*> Graphs;
       BP->GetAllGraphs(Graphs);
       const TMap<FString,FString> Dest={
           {TEXT("K2Node_CallFunction_112"),TEXT("-1582.000000,3010.000000,43.000000")},
           {TEXT("K2Node_CallFunction_252"),TEXT("0.000000,3800.000000,43.000000")},
           {TEXT("K2Node_CallFunction_312"),TEXT("-975.000000,-1637.000000,43.000000")},
           {TEXT("K2Node_CallFunction_264"),TEXT("0.000000,3800.000000,43.000000")},
           {TEXT("K2Node_CallFunction_5"),TEXT("-2540.000000,-1260.000000,43.000000")}};
       int N=0;
       for(auto G:Graphs)for(auto Node:G->Nodes){
           auto V=Node?Dest.Find(Node->GetName()):nullptr;
           if(!V)continue;
           for(auto Pin:Node->Pins)if(Pin && (Pin->PinName==TEXT("DestLocation")||Pin->PinName==TEXT("Teleport"))){
               Node->Modify();Pin->DefaultValue=*V;N++;
           }
       }
       BP->Status=BS_Dirty;
       FKismetEditorUtilities::CompileBlueprint(BP);
       BP->MarkPackageDirty();
       UE_LOG(LogTemp,Display,TEXT("OBSERV routed %d status %d"),N,(int)BP->Status);
       return;
    }
    if(Args[0]==TEXT("inspect")){
       TArray<FString> Lines;
       auto* Level=W->PersistentLevel;
       auto BP=Level->GetLevelScriptBlueprint(true);
       TArray<UEdGraph*> Graphs;
       if(BP)BP->GetAllGraphs(Graphs);
       for(auto Graph:Graphs)for(auto Node:Graph->Nodes){
          if(!Node) continue;
          FString Links;
          for(auto* P:Node->Pins){
             if(!P) continue;
             FString V=P->DefaultValue;
             if(P->DefaultObject)V=P->DefaultObject->GetPathName();
             for(auto* Link:P->LinkedTo)if(Link&&Link->GetOwningNode())V+=TEXT(">")+Link->GetOwningNode()->GetName();
             if(!V.IsEmpty())Links+=P->PinName.ToString()+TEXT("=")+V+TEXT(";");
          }
          for(TFieldIterator<FObjectPropertyBase> It(Node->GetClass());It;++It){
            auto* Obj=It->GetObjectPropertyValue_InContainer(Node);
            if(Obj&&Obj->IsA<AActor>())Links+=TEXT("@")+Obj->GetName();
          }
          Lines.Add(Graph->GetName()+TEXT("\t")+Node->GetName()+TEXT("\t")+Node->GetNodeTitle(ENodeTitleType::ListView).ToString().Replace(TEXT("\n"),TEXT(" "))+TEXT("\t")+Links);
       }
       FFileHelper::SaveStringArrayToFile(Lines,*(Dir/TEXT("StoryNodes.tsv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
       Lines.Reset();
       for(TActorIterator<AActor> It(W);It;++It){
           auto* A=*It;
           if(A->IsA<AStaticMeshActor>())continue;
           for(TFieldIterator<FProperty> F(A->GetClass());F;++F){
              if(F->GetOwnerClass()==AActor::StaticClass()||F->GetName().StartsWith(TEXT("UberGraphFrame"))||F->HasAnyPropertyFlags(CPF_Transient))continue;
              auto* Data=F->ContainerPtrToValuePtr<void>(A);
              if(F->Identical(Data,F->ContainerPtrToValuePtr<void>(A->GetClass()->GetDefaultObject()),PPF_None))continue;
              FString Val;F->ExportTextItem(Val,Data,nullptr,A,PPF_None);
              if(Val.Len()>1200)continue;
              Lines.Add(A->GetName()+TEXT("\t")+F->GetName()+TEXT("\t")+Val.Replace(TEXT("\n"),TEXT(" ")));
           }
       }
       FFileHelper::SaveStringArrayToFile(Lines,*(Dir/TEXT("StoryProps.tsv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
       UE_LOG(LogTemp,Display,TEXT("OBSERV graphs %d props %d"),Graphs.Num(),Lines.Num());
    }
    if(Args[0]==TEXT("join")){
       auto* Ext=LoadObject<UWorld>(nullptr,TEXT("/Game/CampOverlook/CourtTransfer.CourtTransfer"));
       if(!Ext||!Ext->PersistentLevel||Ext==W)return;
       auto* Src=Ext->PersistentLevel;
       auto* Dest=W->PersistentLevel;
       int32 Count=0;
       auto All=Src->Actors;
       for(auto* A:All){
           if(!IsValid(A)||A->IsA<AWorldSettings>()||A->IsA<ALevelScriptActor>()||A==Src->GetDefaultBrush()||A->HasAnyFlags(RF_Transient)) continue;
           A->UnregisterAllComponents();
           Src->Actors.RemoveSingle(A);
           FName Name=MakeUniqueObjectName(Dest,A->GetClass(),FName(*(TEXT("Court_")+A->GetName())));
           if(!A->Rename(*Name.ToString(),Dest,REN_DontCreateRedirectors|REN_NonTransactional|REN_DoNotDirty|REN_ForceNoResetLoaders))continue;
           Dest->Actors.AddUnique(A);
           A->RegisterAllComponents();
           Count++;
       }
       UE_LOG(LogTemp,Display,TEXT("OBSERV transfer %d of %d"),Count,All.Num());
    }
 }));

