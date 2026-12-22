#pragma once

#include "CoreMinimal.h"

namespace ReditusBattleFocus
{
    // Bounds must come from sprite renderers, never an actor's collision/FX bounds.
    inline bool IncludeBounds(const FBox& Bounds,const FVector& Camera,const FVector& Forward,float& Near,float& Far)
    {
        if (!Bounds.IsValid || Bounds.Min.ContainsNaN() || Bounds.Max.ContainsNaN()) return false;
        float Min=TNumericLimits<float>::Max(),Max=0.f;
        for (int32 I=0;I<8;++I)
        {
            const FVector Corner(I&1 ? Bounds.Max.X : Bounds.Min.X,I&2 ? Bounds.Max.Y : Bounds.Min.Y,I&4 ? Bounds.Max.Z : Bounds.Min.Z);
            const float Depth=FVector::DotProduct(Corner-Camera,Forward);
            Min=FMath::Min(Min,Depth);Max=FMath::Max(Max,Depth);
        }
        if (Max<=1.f) return false;
        Near=FMath::Min(Near,FMath::Max(1.f,Min));Far=FMath::Max(Far,Max);
        return true;
    }

    // The sharp interval expands immediately to follow an attack or an orbit.
    // Only the empty space left behind by a returning combatant eases back.
    inline void UpdateSharpRange(float Near,float Far,float Alpha,bool Reset,float& Start,float& End)
    {
        Start=Reset ? Near : FMath::Min(Near,FMath::Lerp(Start,Near,Alpha));
        End=Reset ? Far : FMath::Max(Far,FMath::Lerp(End,Far,Alpha));
    }

    inline float FocusDistance(float Near,float Far)
    { return 2.f*Near*Far/FMath::Max(1.f,Near+Far); }

    // UE's cinematic depth of field uses a physical sensor and horizontal FOV.
    // Distances in the world are cm, optical lengths below are mm.
    inline float RequiredFStop(float Near,float Far,float Focus,float FOV,float SensorWidth,float ViewWidth,float RadiusPixels)
    {
        const float Sensor=FMath::Max(1.f,SensorWidth);
        const float FocalLength=Sensor/(2.f*FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(FOV,10.f,170.f)*0.5f)));
        const float Defocus=FMath::Max(FMath::Abs(1.f-Focus/FMath::Max(1.f,Near)),FMath::Abs(1.f-Focus/FMath::Max(1.f,Far)));
        return FocalLength*FocalLength*Defocus*FMath::Max(1.f,ViewWidth)/
            (2.f*FMath::Max(1.f,Focus*10.f-FocalLength)*Sensor*FMath::Max(0.05f,RadiusPixels));
    }
}
