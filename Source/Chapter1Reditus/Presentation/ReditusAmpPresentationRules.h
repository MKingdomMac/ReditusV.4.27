#pragma once

#include "CoreMinimal.h"

namespace ReditusAmpPresentation
{
    // Both designer controls apply to the background in linear HDR. Never
    // override the arena's exposure or color gain, which would tint sprites too.
    inline float BackdropDimming(float Dimming, float ExposureStops)
    {
        return 1.f - (1.f - FMath::Clamp(Dimming, 0.f, .95f)) * FMath::Exp2(-FMath::Clamp(ExposureStops, 0.f, 3.f));
    }

    inline int32 ConfirmedEffectTier(int32 CommittedAmp,bool Dispatched,bool CameraLeadIn)
    { return Dispatched || CameraLeadIn ? FMath::Clamp(CommittedAmp,0,3) : 0; }

    /** A finite-duration ease with zero velocity and acceleration at both ends. */
    struct FEnvelope
    {
        float Value = 0.f;
        float Start = 0.f;
        float Target = 0.f;
        float Elapsed = 0.f;
        float Duration = 1.f;

        void Advance(float Requested, float DeltaTime, float Seconds)
        {
            Requested = FMath::Clamp(Requested, 0.f, 1.f);
            if (Requested != Target)
            {
                Start = Value;
                Target = Requested;
                Elapsed = 0.f;
                Duration = FMath::Max(0.01f, Seconds);
            }
            Elapsed = FMath::Min(Duration, Elapsed + FMath::Max(0.f, DeltaTime));
            const float T = FMath::Clamp(Elapsed / Duration, 0.f, 1.f);
            const float Ease = T * T * T * (T * (T * 6.f - 15.f) + 10.f);
            Value = FMath::Lerp(Start, Target, Ease);
        }
    };

    struct FBlendState
    {
        FEnvelope Strength;

        void Advance(int32 Amp, float DeltaTime, float StrengthInSeconds, float StrengthOutSeconds)
        {
            const float Tier = FMath::Clamp(Amp, 0, 3) / 3.f;
            Strength.Advance(Tier, DeltaTime, Tier > Strength.Value ? StrengthInSeconds : StrengthOutSeconds);
        }
    };

    /** One confirmed action owns the camera, including its lead-in and return. */
    struct FActionCamera
    {
        FEnvelope Amount;
        int32 ActionToken = INDEX_NONE;
        int32 AmpLevel = 3;
        float Direction = 1.f;
        bool Active = false;

        bool Prepare(int32 Token, bool Enemy, int32 CommittedAmp=3)
        {
            if (Token == ActionToken)
                return !Active || (Amount.Target == 1.f && Amount.Elapsed >= Amount.Duration);
            // Finish the previous return before starting another cinematic.
            if (Active || Amount.Value > 0.f) return false;
            ActionToken = Token;
            AmpLevel = FMath::Clamp(CommittedAmp,2,3);
            Direction = Enemy ? -1.f : 1.f;
            Active = true;
            return false;
        }

        void Advance(int32 ExecutingToken, float DeltaTime, float InSeconds, float OutSeconds)
        {
            const bool Wanted = Active && ActionToken == ExecutingToken;
            if (!Wanted) Active = false;
            Amount.Advance(Wanted ? 1.f : 0.f, DeltaTime, Wanted ? InSeconds : OutSeconds);
        }

        // Foreign cameras and disabled presentation must never hold gameplay or
        // replay this same action if the battle camera returns later.
        void Abort() { Active = false; Amount = FEnvelope(); }
    };
}
