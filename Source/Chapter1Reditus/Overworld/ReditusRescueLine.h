#pragma once
#include "CoreMinimal.h"

namespace ReditusRescue
{
    enum class Stage : uint8 { Aim, Cast, Reel, Retry, Safe };
    struct FLine
    {
        Stage State=Stage::Aim;
        float Time=0, PhaseTime=0, Aim=.5f, Tension=.27f, Progress=0, Remaining=24, Slip=0;
        bool bHeld=false;
        // Three whirlpools carry the same Felnis across the sand. The hook
        // acquires it at landing, so the cast has a small amount of lead time.
        float Target() const
        {
            const int32 Lanes[]={0,2,1,0,1,2};
            float Beat=Time/2.4f;
            int32 N=FMath::FloorToInt(Beat);
            float Alpha=FMath::SmoothStep(.7f,1.f,Beat-N);
            return .19f+.31f*FMath::Lerp(float(Lanes[N%6]),float(Lanes[(N+1)%6]),Alpha);
        }
        void Press()
        {
            if(State==Stage::Retry){*this=FLine();return;}
            if(State==Stage::Aim){State=Stage::Cast;PhaseTime=0;}
            bHeld=true;
        }
        void Step(float Dt,float Axis)
        {
            if(State==Stage::Retry || State==Stage::Safe) return;
            Time+=Dt; PhaseTime+=Dt; Remaining-=Dt;
            if(Remaining<=0){State=Stage::Retry;return;}
            if(State==Stage::Aim) Aim=FMath::Clamp(Aim+Axis*Dt*.61f,.07f,.93f);
            if(State==Stage::Cast && PhaseTime>=.36f)
            {
                State=FMath::Abs(Target()-Aim)<.095f ? Stage::Reel : Stage::Aim;
                PhaseTime=0;
            }
            if(State==Stage::Reel)
            {
                Tension=FMath::Clamp(Tension+(bHeld?.51f:-.49f)*Dt,0.f,1.f);
                if(Tension>.94f || Tension<.05f) Slip+=Dt;
                else Slip=0;
                if(Slip>.65f){State=Stage::Retry;return;}
                if(Tension>=.24f && Tension<=.79f) Progress+=Dt*.29f;
                else Progress=FMath::Max(0.f,Progress-.06f*Dt);
                if(Progress>=1.f){Progress=1.f;State=Stage::Safe;}
            }
        }
    };
}

