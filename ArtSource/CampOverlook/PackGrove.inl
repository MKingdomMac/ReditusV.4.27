// Staging only. Batches use ordinary native ISMs and require no plugin at runtime.
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
static FAutoConsoleCommandWithWorldAndArgs PackGrove(TEXT("Camp.PackGrove"),TEXT("Build native forest instances"),
 FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World){
    if (!World || World->IsGameWorld() || World->GetName()!=TEXT("RediitCampOverlook")) return;
    AActor* Owner=nullptr;
    TMap<FString,AActor*> ByName;
    for(TActorIterator<AActor> It(World);It;++It) {
       if(It->ActorHasTag(TEXT("RC_Greenbank"))) Owner=*It;
       if(It->ActorHasTag(TEXT("RC_Wind")) || It->ActorHasTag(TEXT("RC_PrologueBush"))) ByName.Add(It->GetName(),*It);
    }
    if (!Owner || !Owner->GetRootComponent()) return;
    TArray<FString> Lines;
    if(!FFileHelper::LoadFileToStringArray(Lines,*(FPaths::ProjectSavedDir()/TEXT("PackGrove.txt"))))return;
    Owner->Modify();
    for (const FString& Line:Lines) {
       TArray<FString> T;
       Line.ParseIntoArrayWS(T);
       if(T.Num()<4)continue;
       UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*T[1]);
       UMaterialInterface* Mat=LoadObject<UMaterialInterface>(nullptr,*T[2]);
       if(!Mesh||!Mat)return;
       auto* Batch=NewObject<UInstancedStaticMeshComponent>(Owner,*T[0],RF_Transactional);
       Owner->AddInstanceComponent(Batch);
       Batch->SetupAttachment(Owner->GetRootComponent());
       Batch->SetMobility(EComponentMobility::Static);
       Batch->SetStaticMesh(Mesh);
       Batch->SetMaterial(0,Mat);
       Batch->SetCollisionProfileName(TEXT("NoCollision"));
       Batch->SetCanEverAffectNavigation(false);
       Batch->SetCastShadow(false);
       Batch->SetGenerateOverlapEvents(false);
       Batch->SetComponentTickEnabled(false);
       for(int32 J=3; J<T.Num(); ++J){
          AActor* A=ByName.FindRef(T[J]);
          if(!A)return;
          Batch->AddInstance(A->GetActorTransform().GetRelativeTransform(Owner->GetActorTransform()));
       }
       Batch->RegisterComponent();
       UE_LOG(LogTemp,Display,TEXT("OBSERV Group %s %d"),*T[0],Batch->GetInstanceCount());
    }
    Owner->MarkPackageDirty();
 }));
