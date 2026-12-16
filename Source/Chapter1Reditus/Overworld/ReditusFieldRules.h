#pragma once

#include "CoreMinimal.h"

namespace ReditusField
{
    inline bool BarracksDiscovered(const TArray<FName>& Sites)
    {
        // The placed BP_FastTravel adds this row key to the saved site list.
        return Sites.Contains(FName(TEXT("Bandit Cave Barracks")));
    }

    inline FName MarkerForPawn(FName PawnClass)
    {
        static const TMap<FName,FName> Markers={
            {TEXT("BP_AugustusCharacter_C"),TEXT("Augustus")},
            {TEXT("BP_AirloftCharacter_C"),TEXT("Airloft")},
            {TEXT("BP_CaeserCharacter_C"),TEXT("Caeser")},
            {TEXT("BP_OdinCharacter_C"),TEXT("Odin")},
            {TEXT("BP_MacyCharacter_C"),TEXT("Macy")},
            {TEXT("BP_BucketofBoltsCharacter_C"),TEXT("BucketofBolts")},
            {TEXT("BP_DesmodiusCharacter_C"),TEXT("Desmodius")},
            {TEXT("BP_HarrierCharacter_C"),TEXT("Harrier")},
            {TEXT("BP_HackedHarrierCharacter_C"),TEXT("Harrier")},
            {TEXT("BP_RoverCharacter_C"),TEXT("Rover")}
        };
        return Markers.FindRef(PawnClass);
    }

    // The Blueprint exchanges two slots. Keep the original traversal order so
    // the second press doesn't simply swap the first two members back again.
    inline FName NextLeader(const TArray<FName>& Active, TArray<FName>& Cycle, bool bTeach)
    {
        if (Active.Num()<2 || Active[0].IsNone()) return NAME_None;
        if (bTeach)
            return Active[0]!=TEXT("Airloft") && Active.Contains(TEXT("Airloft")) ? FName(TEXT("Airloft")) : NAME_None;
        if (Active.Num()!=Cycle.Num() ||
            Active.ContainsByPredicate([&](FName Name){ return !Cycle.Contains(Name); })) Cycle=Active;
        const int32 Index=Cycle.IndexOfByKey(Active[0]);
        for (int32 I=1; I<Cycle.Num(); ++I)
        {
            const FName Next=Cycle[(Index+I)%Cycle.Num()];
            if (!Next.IsNone() && Next!=Active[0]) return Next;
        }
        return NAME_None;
    }

    struct FRearRun
    {
        FVector Start=FVector::ZeroVector;
        FVector Forward=FVector::ZeroVector;
        float BestDistance=0.f;

        void Begin(FVector Player, FVector Target)
        {
            Start=Player;
            Forward=(Target-Start).GetSafeNormal2D();
            BestDistance=FVector::Dist2D(Start,Target);
        }

        bool NeedsRetry(FVector Player, FVector Target)
        {
            const FVector ToTarget=Target-Player;
            const float Remaining=ToTarget.Size2D();
            BestDistance=FMath::Min(BestDistance,Remaining);
            // Allow ordinary steering and input jitter. Backtracking even
            // halfway through the run, circling or passing the target resets it.
            const float Along=FVector::DotProduct(ToTarget,Forward);
            const float Side=FMath::Abs(ToTarget.X*Forward.Y-ToTarget.Y*Forward.X);
            return Remaining>BestDistance+65.f || Side>125.f || Along<=0.f ||
                FMath::Abs(Start.Z-Player.Z)>100.f;
        }
    };
}
