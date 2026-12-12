#include "ReditusEliteAuraComponent.h"
#include "PaperSprite.h"

UPaperSprite* UReditusEliteAuraComponent::CreateOutlineGeometry(UPaperSprite* Frame,float PaddingPixels,UObject* Outer)
{
    if (!Frame || Frame->BakedRenderData.Num()<3 || !Frame->GetBakedTexture()) return nullptr;
    const auto& Data=Frame->BakedRenderData;
    const FVector2D A(Data[0].X,Data[0].Y),UV0(Data[0].Z,Data[0].W);
    FVector2D DU(0,0),DV(0,0);bool bMapping=false;
    // Preserve the baked pivot and affine atlas mapping, including rotated/trimmed frames.
    for (int32 I=1;I<Data.Num() && !bMapping;++I) for (int32 J=I+1;J<Data.Num();++J)
    {
        const FVector2D B(Data[I].X-A.X,Data[I].Y-A.Y),C(Data[J].X-A.X,Data[J].Y-A.Y);
        const float Det=B.X*C.Y-B.Y*C.X;if (FMath::Abs(Det)<KINDA_SMALL_NUMBER) continue;
        const FVector2D UB(Data[I].Z-UV0.X,Data[I].W-UV0.Y),UC(Data[J].Z-UV0.X,Data[J].W-UV0.Y);
        DU=FVector2D((UB.X*C.Y-UC.X*B.Y)/Det,(UC.X*B.X-UB.X*C.X)/Det);
        DV=FVector2D((UB.Y*C.Y-UC.Y*B.Y)/Det,(UC.Y*B.X-UB.Y*C.X)/Det);
        bMapping=true;break;
    }
    if (!bMapping) return nullptr;
    FVector2D Min(A),Max(A);
    for (const auto& V:Data) {Min.X=FMath::Min(Min.X,V.X);Min.Y=FMath::Min(Min.Y,V.Y);Max.X=FMath::Max(Max.X,V.X);Max.Y=FMath::Max(Max.Y,V.Y);}
    const float Pad=FMath::Max(0.f,PaddingPixels)*Frame->GetUnrealUnitsPerPixel();
    Min-=FVector2D(Pad,Pad);Max+=FVector2D(Pad,Pad);
    auto* Result=DuplicateObject<UPaperSprite>(Frame,Outer);
    Result->SetFlags(RF_Transient|RF_TextExportTransient);Result->ClearFlags(RF_Public|RF_Standalone);
    Result->BodySetup=nullptr;Result->AlternateMaterialSplitIndex=INDEX_NONE;Result->BakedRenderData.Reset(6);
    const FVector2D Corners[]={Min,FVector2D(Max.X,Min.Y),Max,FVector2D(Min.X,Max.Y)};
    for (const int32 I:{0,1,2,0,2,3})
    {
        const FVector2D P=Corners[I],D=P-A;
        Result->BakedRenderData.Add(FVector4(P.X,P.Y,UV0.X+FVector2D::DotProduct(DU,D),UV0.Y+FVector2D::DotProduct(DV,D)));
    }
    return Result;
}
