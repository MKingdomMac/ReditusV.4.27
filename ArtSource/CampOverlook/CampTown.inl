#include "Materials/Material.h"
#include "Materials/MaterialExpressionCustom.h"
// Staging editor extension. Keep the existing tile palette, rotation and ordered block arrays.
static FAutoConsoleCommandWithWorldAndArgs TownPatch(TEXT("Camp.Town"),TEXT("V2 staging only"),
 FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* W){
    if(!W||W->IsGameWorld()||W->GetPathName()!=TEXT("/Game/maps/RediitCampV2.RediitCampV2")||Args.Num()!=1)return;
    if(Args[0]==TEXT("cloth")){
        auto* M=FindObject<UMaterial>(nullptr,TEXT("/Game/CampOverlook/Art/M_RC2_Laundry.M_RC2_Laundry"));
        if(!M)return;
        for(auto* X:M->Expressions){
            auto* N=Cast<UMaterialExpressionCustom>(X);
            if(!N || N->Description!=TEXT("Pinned cloth"))continue;
            M->Modify();M->PreEditChange(nullptr);
            M->WorldPositionOffset.Expression=N;M->WorldPositionOffset.OutputIndex=0;
            M->PostEditChange();M->MarkPackageDirty();
            UE_LOG(LogTemp,Display,TEXT("OBSERV pinned laundry"));
            return;
        }
    }
    if(Args[0]==TEXT("terrain")){
        TArray<FString> Lines;
        if(!FFileHelper::LoadFileToStringArray(Lines,*(FPaths::ProjectSavedDir()/TEXT("WestHeights.txt"))))return;
        for(TActorIterator<AActor> I(W);I;++I){
            AActor* A=*I;
            FVector Loc=A->GetActorLocation();
            if(A->ActorHasTag(TEXT("RC_Retired")) || (Loc.Z>3500 && Loc.Z<6200 && FMath::Abs(Loc.X)<4500 && A->IsA<AStaticMeshActor>())){
                A->Modify();A->bHiddenEd=true;
                if(auto* SM=Cast<AStaticMeshActor>(A))SM->GetStaticMeshComponent()->SetCastShadow(false);
            }
            if(!A->ActorHasTag(TEXT("RC_Ridge")))continue;
            auto* B=FindFProperty<FArrayProperty>(A->GetClass(),TEXT("OccupiedBlocks"));
            auto* T=FindFProperty<FArrayProperty>(A->GetClass(),TEXT("BlockTileTypes"));
            auto* R=FindFProperty<FArrayProperty>(A->GetClass(),TEXT("BlockRotations"));
            if(!B||!T||!R)return;
            auto& Pos=*B->ContainerPtrToValuePtr<TArray<FIntVector>>(A);
            auto& Type=*T->ContainerPtrToValuePtr<TArray<int32>>(A);
            auto& Rot=*R->ContainerPtrToValuePtr<TArray<uint8>>(A);
            UE_LOG(LogTemp,Display,TEXT("OBSERV base %d %d %d"),Pos.Num(),Type.Num(),Rot.Num());
            if(Pos.Num()!=Type.Num())return;
            if(Rot.Num()<Pos.Num())Rot.AddZeroed(Pos.Num()-Rot.Num());
            TSet<FIntVector> Keys(Pos);
            A->Modify();
            for(const auto& Line:Lines){
                TArray<FString> P;Line.ParseIntoArrayWS(P);
                if(P.Num()!=3)continue;
                FIntVector Key(FCString::Atoi(*P[0]),FCString::Atoi(*P[1]),FCString::Atoi(*P[2]));
                if(Keys.Contains(Key))continue;
                Keys.Add(Key);Pos.Add(Key);Type.Add(1);Rot.Add(0);
            }
            A->RerunConstructionScripts();
            UE_LOG(LogTemp,Display,TEXT("OBSERV raised %d"),Pos.Num());
        }
    }
    if(Args[0]==TEXT("doors")){
        // Bypass only the V1 zoom and tilt calls reached from village door overlaps.
        // Preserve downstream story branches, casts and visibility functions.
        auto* BP=W->PersistentLevel->GetLevelScriptBlueprint(true);
        if(!BP)return;
        TArray<UEdGraph*> Graphs;
        BP->GetAllGraphs(Graphs);
        BP->Modify();
        int32 Changes=0;
        const TSet<int32> Lengths={8,24,25,38,39,40,42,43,47,48,1,3,51,52,53,54,55,56,58,59,62,63,12,11,68,69,49,50,65};
        const TSet<int32> Tilt={34,383,337,369,373,374,375,376,377,95,379,336,381,380,382,384,389,390,391,392,394,395,396,397,398,399,400,94};
        for(auto* Graph:Graphs)for(auto* Node:Graph->Nodes){
            if(!Node)continue;
            FString Name=Node->GetName();
            const int32 Id=FCString::Atoi(*Name.Mid(Name.Find(TEXT("_"),ESearchCase::CaseSensitive,ESearchDir::FromEnd)+1));
            FString Title=Node->GetNodeTitle(ENodeTitleType::ListView).ToString();
            if(!(Name.StartsWith(TEXT("K2Node_VariableSet_")) && Lengths.Contains(Id) && Node->FindPin(TEXT("TargetArmLength"))) &&
               !(Name.StartsWith(TEXT("K2Node_CallFunction_")) && Tilt.Contains(Id) && Title.Contains(TEXT("Tilt"))))continue;
            auto* In=Node->FindPin(TEXT("execute"));auto* Out=Node->FindPin(TEXT("then"));
            if(!In||!In->LinkedTo.Num())continue;
            Graph->Modify();Node->Modify();
            auto Prev=In->LinkedTo;
            auto Next=Out?Out->LinkedTo:TArray<UEdGraphPin*>();
            In->BreakAllPinLinks(false);
            if(Out)Out->BreakAllPinLinks(false);
            for(auto* Src:Prev)for(auto* Dst:Next)Src->MakeLinkTo(Dst);
            ++Changes;
        }
        BP->Status=BS_Dirty;
        FKismetEditorUtilities::CompileBlueprint(BP);
        BP->MarkPackageDirty();
        UE_LOG(LogTemp,Display,TEXT("OBSERV door camera bypass %d status %d"),Changes,(int)BP->Status);
    }
 }));
