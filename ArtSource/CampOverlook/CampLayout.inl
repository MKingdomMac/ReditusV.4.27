#include "LevelSequence.h"
#include "MovieScene.h"
#include "Misc/FileHelper.h"
#include "UObject/UnrealType.h"
// Staging-only editor helper. Operates on loaded actors in the preview world.
static FAutoConsoleCommandWithWorldAndArgs RebuildCamp(TEXT("Camp.Layout"),TEXT("Apply staged tiles and sequence references"),
 FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* W){
    if(!W || W->IsGameWorld()) return;
    const bool Story=W->GetPathName()==TEXT("/Game/maps/RediitCampV2.RediitCampV2");
    if(!Story && !W->GetPathName().StartsWith(TEXT("/Game/CampOverlook/"))) return;
    TMap<FString,AActor*> Actors;
    for(TActorIterator<AActor> It(W);It;++It) Actors.Add(It->GetName(), *It);
    TArray<FString> Lines;
    int32 Num=0;
    if(!FFileHelper::LoadFileToStringArray(Lines,*(FPaths::ProjectSavedDir()/TEXT("CampLayout.txt"))))return;
    for(const FString& Line:Lines){
       TArray<FString> T; Line.ParseIntoArrayWS(T);
       if(T.Num()<3 || (Story && T[0]!=TEXT("seq"))) continue;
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
       if(T[0]==TEXT("grid") || T[0]==TEXT("northgrid")){
          AActor* A=Actors.FindRef(T[1]); if(!A || A->GetClass()->GetName()!=TEXT("TileMapTerrainActor"))continue;
          auto* B=FindFProperty<FArrayProperty>(A->GetClass(),TEXT("OccupiedBlocks"));
          auto* Types=FindFProperty<FArrayProperty>(A->GetClass(),TEXT("BlockTileTypes"));
          auto* Rots=FindFProperty<FArrayProperty>(A->GetClass(),TEXT("BlockRotations"));
          if(!B||!Types||!Rots)continue;
          auto& Rotations=*Rots->ContainerPtrToValuePtr<TArray<uint8>>(A);
          const bool North=T[0]==TEXT("northgrid");
          if(North)Rotations.Reset();
          A->Modify();
          auto& Positions=*B->ContainerPtrToValuePtr<TArray<FIntVector>>(A);
          auto& Indices=*Types->ContainerPtrToValuePtr<TArray<int32>>(A);
          Indices.Reset();Positions.Reset();
          for(int32 I=2;I+3<T.Num();I+=4){
             Positions.Add(FIntVector(FCString::Atoi(*T[I]),FCString::Atoi(*T[I+1]),FCString::Atoi(*T[I+2])));
             int32 Id=FCString::Atoi(*T[I+3]);
             if(North) Rotations.Add((Id==2||Id==3)?3:0);
             Indices.Add(Id);Num++;
          }
          A->RerunConstructionScripts();
       }
    }
    UE_LOG(LogTemp,Display,TEXT("OBSERV Camp rebuilt %d references and tiles"),Num);
 }));



// Copy only the loot value data from the legacy camp into the isolated editor world.
static bool CampLootType(AActor* A){
    const FString N=A->GetClass()->GetName();
    return N==TEXT("BP_RandomFind_C")||N==TEXT("BP_Chest_C")||N==TEXT("BP_ChestLocked_C")||N==TEXT("BP_LootContainerJar_C")||N==TEXT("BP_PushPawn_Pickup_C");
}
static FAutoConsoleCommandWithWorldAndArgs GatherCamp(TEXT("Camp.Roots"),TEXT("Root pickup transfer"),
 FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* W){
   if(!W || W->IsGameWorld()||!Args.Num())return;
   const FString Dir=FPaths::ProjectSavedDir();
   if(Args[0]==TEXT("scan")){
      TArray<FString> Entries;
      for(TActorIterator<AActor> It(W);It;++It){
         auto A=*It;if(!CampLootType(A)) continue;
         for(TFieldIterator<FProperty> P(A->GetClass());P;++P){
           auto Prop=*P;
           if(Prop->GetOwnerClass()==AActor::StaticClass() || Prop->GetName().StartsWith(TEXT("UberGraphFrame")))continue;
           FString Out;
           Prop->ExportText_InContainer(0,Out,A,nullptr,A,PPF_None);
           Entries.Add(A->GetName()+TEXT("\t")+Prop->GetName()+TEXT("\t")+Out);
         }
      }
      FFileHelper::SaveStringArrayToFile(Entries,*(Dir/TEXT("HarvestItems.tsv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
   }
   if(Args[0]==TEXT("apply") && W->GetPathName().StartsWith(TEXT("/Game/CampOverlook/"))){
      TArray<FString> Entries;
      int Count=0;
      FFileHelper::LoadFileToStringArray(Entries,*(Dir/TEXT("HarvestApply.tsv")));
      for(auto S:Entries){
         TArray<FString> T;S.ParseIntoArray(T,TEXT("\t"),false);if(T.Num()!=3)continue;
         for (TActorIterator<AActor>I(W);I;++I){
            auto A=*I;
            if(A->GetName()!=T[0]||!CampLootType(A))continue;
            auto Prop=FindFProperty<FProperty>(A->GetClass(),FName(*T[1]));
            if(!Prop||(!Prop->HasAnyPropertyFlags(CPF_Edit)&&T[1]!=TEXT("DontDestroy"))||T[2].Contains(TEXT("PersistentLevel.")))continue;
            A->Modify();
            if(Prop->ImportText(*T[2],Prop->ContainerPtrToValuePtr<void>(A),PPF_None,A)) Count++;
         }
      }
      UE_LOG(LogTemp,Display,TEXT("OBSERV Finds imported %d / %d"),Count,Entries.Num());
   }
 }));

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
static FAutoConsoleCommandWithWorldAndArgs ShowRootShape(TEXT("Camp.Seed"),TEXT("Place Aseprite root meshes on loot actors"),
 FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* W){
 if(!W||W->IsGameWorld()||!W->GetPathName().StartsWith(TEXT("/Game/CampOverlook/")))return;
 int count=0;
 for(TActorIterator<AActor>I(W);I;++I){
    auto A=*I;
    if(!A->ActorHasTag(TEXT("RC_Harvest"))||A->GetClass()->GetName()!=TEXT("BP_RandomFind_C"))continue;
    if(FindObject<UStaticMeshComponent>(A,TEXT("ExposedRoot")))continue;
    int K=1;
    for(int n=1;n<=4;++n)if(A->ActorHasTag(*FString::Printf(TEXT("RC_Root%d"),n)))K=n;
    const FString Asset=FString::Printf(TEXT("/Game/CampOverlook/Art/SM_RC2_Root%d.SM_RC2_Root%d"),K,K);
    auto S=LoadObject<UStaticMesh>(nullptr,*Asset);if(!S)continue;
    A->Modify();
    auto Part=NewObject<UStaticMeshComponent>(A,TEXT("ExposedRoot"),RF_Transactional);
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetStaticMesh(S); Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetupAttachment(A->GetRootComponent());
    Part->SetRelativeLocation(FVector(0,0,-21.5));
    Part->SetCastShadow(false);
    A->AddInstanceComponent(Part);
    Part->RegisterComponent();
    count++;
 }
 UE_LOG(LogTemp,Display,TEXT("OBSERV root actors %d"),count);
}));
