#include "LevelSequence.h"
#include "MovieScene.h"
#include "Misc/FileHelper.h"
#include "UObject/UnrealType.h"
// Staging-only editor helper. Operates on loaded actors in the preview world.
static FAutoConsoleCommandWithWorldAndArgs RebuildCamp(TEXT("Camp.Layout"),TEXT("Apply staged tiles and sequence references"),
 FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* W){
    if(!W || W->IsGameWorld() || !W->GetPathName().StartsWith(TEXT("/Game/CampRebuild/"))) return;
    TMap<FString,AActor*> Actors;
    for(TActorIterator<AActor> It(W);It;++It) Actors.Add(It->GetName(), *It);
    TArray<FString> Lines;
    int32 Num=0;
    if(!FFileHelper::LoadFileToStringArray(Lines,*(FPaths::ProjectSavedDir()/TEXT("CampLayout.txt"))))return;
    for(const FString& Line:Lines){
       TArray<FString> T; Line.ParseIntoArrayWS(T);
       if(T.Num()<3) continue;
       if(T[0]==TEXT("seq")){
           auto* Seq=FindObject<ULevelSequence>(nullptr,*T[1]);
           if(!Seq||!Seq->GetMovieScene())continue;
           auto& Bindings=Seq->GetMovieScene()->GetBindings();
           int32 Index=FCString::Atoi(*T[2]);
           if(!Bindings.IsValidIndex(Index))continue;
           const FGuid Id=Bindings[Index].GetObjectGuid();
           Seq->Modify(); Seq->UnbindPossessableObjects(Id);
           for(int32 J=3;J<T.Num();++J)if(auto* A=Actors.FindRef(T[J])){Seq->BindPossessableObject(Id,*A,W);Num++;}
       }
       if(T[0]==TEXT("grid")){
          AActor* A=Actors.FindRef(T[1]); if(!A || A->GetClass()->GetName()!=TEXT("TileMapTerrainActor"))continue;
          auto* B=FindFProperty<FArrayProperty>(A->GetClass(),TEXT("OccupiedBlocks"));
          auto* Types=FindFProperty<FArrayProperty>(A->GetClass(),TEXT("BlockTileTypes"));
          if(!B||!Types)continue;
          A->Modify();
          auto& Positions=*B->ContainerPtrToValuePtr<TArray<FIntVector>>(A);
          auto& Indices=*Types->ContainerPtrToValuePtr<TArray<int32>>(A);
          Indices.Reset();Positions.Reset();
          for(int32 I=2;I+3<T.Num();I+=4){
             Positions.Add(FIntVector(FCString::Atoi(*T[I]),FCString::Atoi(*T[I+1]),FCString::Atoi(*T[I+2])));
             Indices.Add(FCString::Atoi(*T[I+3]));Num++;
          }
          A->RerunConstructionScripts();
       }
    }
    UE_LOG(LogTemp,Display,TEXT("OBSERV Camp rebuilt %d references and tiles"),Num);
 }));
