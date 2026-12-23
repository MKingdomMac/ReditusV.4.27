#include "ReditusLeapingMelee.h"
#include "AnimSequences/PaperZDAnimSequence.h"
#include "AnimSequences/Players/PaperZDAnimPlayer.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "Notifies/PaperZDAnimNotify_Base.h"
#include "PaperZDAnimationComponent.h"

bool UReditusLeapingMelee::UseMeleeLeap(USceneComponent* MovingMesh, FVector Destination, bool Forward)
{
    AActor* Owner = IsValid(MovingMesh) ? MovingMesh->GetOwner() : nullptr;
    // BP_UnitBase completes OnMovedToTarget when this returns true. A stationary
    // attacker needs that callback on both legs, without translating its mesh.
    if (Owner && Owner->ActorHasTag(TEXT("Reditus.AttackInPlace"))) return true;
    const auto* Component = Owner ? Owner->FindComponentByClass<UPaperZDAnimationComponent>() : nullptr;
    auto* Leap = Component ? Cast<UReditusLeapingMelee>(Component->GetAnimInstance()) : nullptr;
    if (!Leap || !Leap->LeapSequence) return false;

    // MoveToTarget is called for both legs. Complete the ordinary movement delegate
    // immediately on each leg so the controller keeps its own block and turn logic.
    if (!Forward)
    {
        Leap->RestoreOrigin();
        return true;
    }
    for (const auto* Notify : Leap->LeapSequence->GetAnimNotifies())
    {
        if (Notify && Notify->Name == TEXT("Bite") && Notify->Time > 0.f &&
            Notify->Time < Leap->LeapSequence->GetTotalDuration())
        {
            Leap->RestoreOrigin();
            Leap->Mesh = MovingMesh;
            Leap->Origin = MovingMesh->GetRelativeLocation();
            Leap->Strike = MovingMesh->GetAttachParent()
                ? MovingMesh->GetAttachParent()->GetSocketTransform(MovingMesh->GetAttachSocketName()).InverseTransformPosition(Destination)
                : Destination;
            Leap->Contact = Notify->Time;
            return true;
        }
    }
    return false;
}

void UReditusLeapingMelee::RestoreOrigin()
{
    if (Mesh.IsValid() && bInFlight) Mesh->SetRelativeLocation(Origin);
    Mesh.Reset();
    bInFlight = false;
}

void UReditusLeapingMelee::OnTick_Implementation(float DeltaSeconds)
{
    Super::OnTick_Implementation(DeltaSeconds);
    if (!Mesh.IsValid()) return;
    const auto* Player = GetPlayer();
    if (!Player || Player->GetCurrentAnimSequence() != LeapSequence)
    {
        if (bInFlight) RestoreOrigin();
        return;
    }

    // Sample the actual animation clock, including pauses and time dilation.
    // Stay in reach for the full contact key, including at 30 fps.
    const float T = Player->GetCurrentPlaybackTime();
    const float Length = LeapSequence->GetTotalDuration();
    // Hold the opening crouch for the block cue. Keep the actual pounce
    // at its original 120 ms and the return aligned to the landing art.
    const float Depart = FMath::Max(0.f, Contact - .12f);
    const float Rebound = Contact + .04f;
    const float Land = Length - .04f;
    if (T >= Land)
    {
        RestoreOrigin();
        return;
    }
    bInFlight = true;
    const float Out = FMath::Clamp((T - Depart) / (Contact - Depart), 0.f, 1.f);
    const float Back = FMath::Clamp((T - Rebound) / FMath::Max(.001f, Land - Rebound), 0.f, 1.f);
    const float Reach = FMath::Sin(Out * HALF_PI) * FMath::Cos(Back * HALF_PI);
    Mesh->SetRelativeLocation(FMath::Lerp(Origin, Strike, Reach));
}

