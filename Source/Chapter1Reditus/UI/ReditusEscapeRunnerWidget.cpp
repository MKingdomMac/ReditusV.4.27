#include "ReditusEscapeRunnerWidget.h"
#include "Widgets/SLeafWidget.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

class SReditusEscapeRunner : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SReditusEscapeRunner) {} SLATE_END_ARGS()
    void Construct(const FArguments&) { SetCanTick(true); }
    void Configure(FLinearColor Color,float InFPS,bool bInRunning)
    {
        Tint=Color; FPS=FMath::IsFinite(InFPS) ? FMath::Clamp(InFPS,2.f,24.f) : 10.f;
        if (bRunning!=bInRunning) Elapsed=0.f;
        bRunning=bInRunning;
        Invalidate(EInvalidateWidgetReason::Paint);
    }
    int32 Frame() const { return bRunning ? int32(Elapsed*FPS)%8 : 2; }
    virtual void Tick(const FGeometry& Geometry,double CurrentTime,float DeltaTime) override
    {
        SLeafWidget::Tick(Geometry,CurrentTime,DeltaTime);
        if (!bRunning) return;
        const int32 Previous=Frame();
        Elapsed=FMath::Fmod(Elapsed+FMath::Max(0.f,DeltaTime),60.f);
        if (Frame()!=Previous) Invalidate(EInvalidateWidgetReason::Paint);
    }
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(24.f,26.f); }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
        int32 Layer,const FWidgetStyle& Style,bool) const override
    {
        constexpr int32 W=24,H=26;
        uint8 Body[H][W]={};
        const auto Line=[&](FVector2D A,FVector2D B,float Radius,uint8 Tone=2)
        {
            const FVector2D AB=B-A;
            for (int32 Y=0;Y<H;++Y) for (int32 X=0;X<W;++X)
            {
                const FVector2D P(X,Y);
                const float T=FMath::Clamp(FVector2D::DotProduct(P-A,AB)/FMath::Max(1.f,AB.SizeSquared()),0.f,1.f);
                if ((P-A-AB*T).SizeSquared()<=Radius*Radius) Body[Y][X]=Tone;
            }
        };
        const float Stride=FMath::Sin(Frame()*PI/4.f);
        const FVector2D Hip(10.f,14.f),Shoulder(13.f,8.f);
        // Opposite arm/leg swings, bent knees and a forward lean, in eight pixel poses.
        for (float Side:{-1.f,1.f})
        {
            const float Swing=Stride*Side;
            const uint8 Tone=Side<0.f ? 1 : 2;
            const FVector2D Elbow(13.f-4.f*Swing,11.f),Hand(13.f-7.f*Swing,7.f);
            Line(Shoulder,Elbow,1.f,Tone);Line(Elbow,Hand,1.f,Tone);
            const FVector2D Knee(10.f+4.f*Swing,18.f-2.f*FMath::Max(Swing,0.f));
            const FVector2D Foot(10.f+8.f*Swing,22.f-6.f*FMath::Max(-Swing,0.f));
            Line(Hip,Knee,1.2f,Tone);Line(Knee,Foot,1.f,Tone);Line(Foot,Foot+FVector2D(2.f,0.f),1.f,Tone);
        }
        Line(Shoulder,Hip,2.f);
        Line(FVector2D(15.f,4.f),FVector2D(15.f,5.f),2.1f);
        Line(FVector2D(14.f,6.f),Shoulder,1.f);
        const float Pixel=FMath::Min(G.GetLocalSize().X/W,G.GetLocalSize().Y/H);
        const FVector2D Origin=(G.GetLocalSize()-FVector2D(W,H)*Pixel)*0.5f;
        const FLinearColor Colors[]={FLinearColor::Transparent,FLinearColor(0.005f,0.025f,0.08f,Tint.A),FLinearColor(Tint.R*0.45f,Tint.G*0.45f,Tint.B*0.65f,Tint.A),Tint,
            FLinearColor::LerpUsingHSV(Tint,FLinearColor(0.55f,0.9f,1.f,Tint.A),0.65f)};
        const auto Shade=[&](int32 X,int32 Y)
        {
            if (Body[Y][X]) return Body[Y][X]==1 ? 2 : Y==0 || X==0 || !Body[Y-1][X-1] ? 4 : 3;
            for (int32 DY=-1;DY<=1;++DY) for (int32 DX=-1;DX<=1;++DX)
                if (X+DX>=0 && X+DX<W && Y+DY>=0 && Y+DY<H && Body[Y+DY][X+DX]) return 1;
            return 0;
        };
        // One rectangle per contiguous pixel run, without importing or sampling an image.
        const FSlateBrush* Brush=FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
        for (int32 Y=0;Y<H;++Y) for (int32 X=0;X<W;)
        {
            const int32 Color=Shade(X,Y),Start=X++;
            while (X<W && Shade(X,Y)==Color) ++X;
            if (!Color) continue;
            const FVector2D Position=Origin+FVector2D(Start,Y)*Pixel;
            FSlateDrawElement::MakeBox(Out,Layer,G.ToPaintGeometry(FVector2D((X-Start)*Pixel,Pixel),FSlateLayoutTransform(Position)),
                Brush,ESlateDrawEffect::None,Colors[Color]*Style.GetColorAndOpacityTint());
        }
        return Layer;
    }
private:
    FLinearColor Tint=FLinearColor::White;
    float FPS=10.f,Elapsed=0.f;
    bool bRunning=false;
};

void UReditusEscapeRunnerWidget::Configure(FLinearColor Color,float FramesPerSecond,bool bRunning)
{
    Tint=Color;AnimationFPS=FramesPerSecond;bAnimate=bRunning;
    if (Runner) Runner->Configure(Tint,AnimationFPS,bAnimate);
}

int32 UReditusEscapeRunnerWidget::GetAnimationFrame() const
{ return Runner ? Runner->Frame() : 0; }

TSharedRef<SWidget> UReditusEscapeRunnerWidget::RebuildWidget()
{
    // Animation must repaint inside UMG's invalidation cache even when the
    // fill position is unchanged (waiting for input or a deliberate pause).
    bIsVolatile=true;
    SAssignNew(Runner,SReditusEscapeRunner);
    Runner->Configure(Tint,AnimationFPS,bAnimate);
    return Runner.ToSharedRef();
}

void UReditusEscapeRunnerWidget::ReleaseSlateResources(bool bReleaseChildren)
{
    Super::ReleaseSlateResources(bReleaseChildren);
    Runner.Reset();
}
