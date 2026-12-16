#pragma once

#include "CoreMinimal.h"

class UReditusATBComponent;
class AActor;

namespace ReditusStorm
{
    struct FOpening
    {
        TWeakObjectPtr<AActor> Airloft, Caeser, Boar;
        TWeakObjectPtr<UReditusATBComponent> Clock;
        int32 OriginalHit=0;
        int64 OriginalElement=0;
        bool bBait=false;
        bool bHit=false;
        AActor* Speaker() const { return bBait ? Caeser.Get() : Airloft.Get(); }
    };

    // Only alive for the two scripted actions. No story/save flag or map edit.
    FOpening* Find(UReditusATBComponent* Clock);
    FOpening* InWorld(const UWorld* World);
    void End(UReditusATBComponent* Clock);
    int32 GuardOpeningHit(AActor* Unit,int32 RequestedHP);
}
