// Only linked in the isolated editor helper. Do not load this into the shipped game.
#include "Serialization/ArchiveReplaceObjectRef.h"
#include "Engine/DataTable.h"
static FAutoConsoleCommandWithWorldAndArgs HouseTools(TEXT("Camp.House"),TEXT("V2 staging room"),
 FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A,UWorld* W){
    if(!W||W->IsGameWorld()||!A.Num() || !FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()).Contains(TEXT("/Observatory/Game")))return;
    TArray<FString> Lines;
    if(!FFileHelper::LoadFileToStringArray(Lines,*(FPaths::ProjectSavedDir()/TEXT("House.tsv"))))return;
    if(A[0]==TEXT("zd")){
       TMap<UObject*,UObject*> Refs;
       for(const auto& S:Lines){
          FString P,Q;
          if(!S.Split(TEXT("\t"),&P,&Q)||!Q.StartsWith("/Game/CampOverlook/Art/")) return;
          auto* Old=LoadObject<UObject>(nullptr,*P); auto* Copy=LoadObject<UObject>(nullptr,*Q);
          if(!Old||!Copy||Old==Copy)return;
          Refs.Add(Old,Copy);
       }
       int Count=0;
       for(auto& Pair:Refs){
          auto* Copy=Pair.Value;
          Copy->Modify();
          FArchiveReplaceObjectRef<UObject> Rewrite(Copy,Refs,false,true,true);
          Count+=Rewrite.GetCount();
          if(Copy->GetName()==TEXT("AZ_HissBite")){
              ForEachObjectWithOuter(Copy,[](UObject* O){
                if(auto* Time=FindFProperty<FFloatProperty>(O->GetClass(),"Time"))Time->SetPropertyValue_InContainer(O,.39f);
              },true);
          }
       }
       UE_LOG(LogTemp,Display,TEXT("OBSERV remapped %d animation links"),Count);
       return;
    }
    if(A.Num()!=3||!A[0].Equals(TEXT("row"))||(A[1]!=TEXT("HisHissness") && A[1]!=TEXT("CatScratchFever")))return;
    auto* DT=LoadObject<UDataTable>(nullptr,A[1]=="HisHissness"?TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Enemies.DT_Enemies"):TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Skills.DT_Skills"));
    if(!DT||!DT->FindRowUnchecked(FName(*A[2])))return;
    const auto* T=DT->GetRowStruct(); FStructOnScope Row(T);
    T->CopyScriptStruct(Row.GetStructMemory(),DT->FindRowUnchecked(FName(*A[2])));
    for(const auto& S:Lines){
       FString Key,V;
       if(!S.Split(TEXT("\t"),&Key,&V))return;
       FProperty* Field=nullptr;
       for(TFieldIterator<FProperty> It(T);It;++It)if(It->GetName()==Key || It->GetName().StartsWith(Key+"_")){Field=*It;break;}
       if(!Field||!Field->ImportText(*V,Field->ContainerPtrToValuePtr<void>(Row.GetStructMemory()),PPF_None,DT)){
          UE_LOG(LogTemp,Error,TEXT("OBSERV bad field %s %s"),*Key,*V);return;
       }
    }
    DT->Modify();DT->AddRow(FName(*A[1]),*reinterpret_cast<FTableRowBase*>(Row.GetStructMemory()));
    DT->MarkPackageDirty(); UE_LOG(LogTemp,Display,TEXT("OBSERV staged row %s"),*A[1]);
 }));

