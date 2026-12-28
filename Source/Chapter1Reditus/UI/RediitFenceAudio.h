#pragma once

#include "CoreMinimal.h"
#include "Components/AudioComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Sound/SoundBase.h"

// BP_LaserSimpleWall spawns its own LaserLoop_Cue at one end of the span.
// The camera is on an 800 cm boom. Give the listener the same displacement
// from the nearest point on the fence that the walking character has.
struct FRediitFenceAudio
{
    struct FSpan
    {
        TWeakObjectPtr<AActor> Wall;
        TWeakObjectPtr<UAudioComponent> Loop;
        FVector Start, End, SoundOrigin;
        float Gain=1.f;
    };
    TArray<FSpan> Spans;
    float Refresh=0.f;

    void Register(AActor* Actor)
    {
        if (Actor->GetClass()->GetFName()!=TEXT("BP_LaserSimpleWall_C")) return;
        auto* Length=FindFProperty<FFloatProperty>(Actor->GetClass(),TEXT("Length"));
        if (!Length) return;
        const float Width=Length->GetPropertyValue_InContainer(Actor);
        if (Width<=0.f) return;
        FSpan& Span=Spans.AddDefaulted_GetRef();
        Span.Wall=Actor;
        Span.Start=Actor->GetActorLocation();
        Span.End=Span.Start+FVector(Width,0.f,0.f);
    }

    void Update(APawn* Pawn,APlayerController* Player,float Delta)
    {
        Refresh-=Delta;
        if (Refresh>0.f) return;
        Refresh=.033f;
        const bool Explore=IsValid(Pawn) && Player->GetViewTarget()==Pawn && Player->PlayerCameraManager;
        const FVector P=Explore ? Pawn->GetActorLocation() : FVector::ZeroVector;
        for (auto& S:Spans)
        {
            if (!S.Wall.IsValid()) continue;
            if (!S.Loop.IsValid())
            {
                TInlineComponentArray<UAudioComponent*> Components(S.Wall.Get());
                for (auto* C:Components)
                    if (C && C->Sound && C->Sound->GetFName()==TEXT("LaserLoop_Cue"))
                    {
                        S.Loop=C;
                        S.SoundOrigin=C->GetComponentLocation();
                        // APC starts its loop silent and fades it in after BeginPlay.
                        // The cue owns the authored volume. The component multiplier
                        // at spawn can still be zero on the first field tick.
                        S.Gain=C->VolumeMultiplier>0.f ? C->VolumeMultiplier : 1.f;
                        break;
                    }
            }
            UAudioComponent* C=S.Loop.Get();
            if (!C) continue;
            const float Edge=FMath::Min(P.X-S.Start.X,S.End.X-P.X);
            const float X=FMath::Clamp(P.X,S.Start.X,S.End.X);
            const FVector Offset=FVector(X,S.Start.Y,S.SoundOrigin.Z)-P;
            // The two ramps sum to unity when crossing a join.
            const float Across=FMath::SmoothStep(-115.f,115.f,Edge);
            const float Near=1.f-FMath::SmoothStep(175.f,860.f,Offset.Size());
            const float Gain=Explore ? S.Gain*Across*Near : 0.f;
            UE_LOG(LogTemp,VeryVerbose,TEXT("Camp fence %s pawn %s view %d gain %.3f"),
                *GetNameSafe(S.Wall.Get()),*P.ToString(),Explore,Gain);
            if (Gain>0.f)
            {
                const FVector Source=Player->PlayerCameraManager->GetCameraLocation()+Offset;
                if (!Source.Equals(C->GetComponentLocation(),1.f)) C->SetWorldLocation(Source);
            }
            if (!FMath::IsNearlyEqual(C->VolumeMultiplier,Gain,.0001f)) C->SetVolumeMultiplier(Gain);
        }
    }

    ~FRediitFenceAudio()
    {
        for (auto& S:Spans)
            if (auto* C=S.Loop.Get())
            {
                C->SetWorldLocation(S.SoundOrigin);
                C->SetVolumeMultiplier(S.Gain);
            }
    }
};
