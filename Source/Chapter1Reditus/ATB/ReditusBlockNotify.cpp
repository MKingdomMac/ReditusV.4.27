#include "ReditusBlockNotify.h"
#include "ReditusATBComponent.h"
#include "../Data/ReditusProjectileLibrary.h"
#include "Components/TimelineComponent.h"
#include "PaperZDAnimationComponent.h"
#include "AnimSequences/PaperZDAnimSequence.h"
#include "AnimSequences/Players/PaperZDAnimPlayer.h"
#include "Engine/World.h"
#include "Particles/ParticleSystem.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UnrealType.h"

namespace
{
    template<typename T = AActor>
    T* BlockField(UObject* Owner, FName Name)
    {
        const auto* Field = IsValid(Owner) ? FindFProperty<FObjectPropertyBase>(Owner->GetClass(), Name) : nullptr;
        return Field ? Cast<T>(Field->GetObjectPropertyValue_InContainer(Owner)) : nullptr;
    }
}

UReditusBlockNotify::UReditusBlockNotify(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    static ConstructorHelpers::FObjectFinder<UParticleSystem> Mark(
        TEXT("/Game/Particles/GoodParticleStatus/Particles/Head_Status/PS_GPS_ExclamationMark.PS_GPS_ExclamationMark"));
    ExclamationMark = Mark.Object;
    Color = FLinearColor(1.f, .65f, .02f);
#if WITH_EDITORONLY_DATA
    bShouldFireInEditor = false;
#endif
}

void UReditusBlockNotify::OnReceiveNotify_Implementation(UPaperZDAnimInstance* OwningInstance)
{
    auto* Attacker = IsValid(OwningInstance) ? OwningInstance->GetOwningActor() : nullptr;
    auto* Battle = BlockField(Attacker, TEXT("battleController"));
    if (!Battle || BlockField(Battle, TEXT("currentAttackingUnit")) != Attacker) return;
    if (!UReditusEarthSlamAction::WarnDefenders(Attacker)) UReditusATBComponent::WarnAttackTargets(Battle);
}

void UReditusBlockNotify::WarnPlayerTargets(AActor* Attacker)
{
    auto* Battle = BlockField(Attacker, TEXT("battleController"));
    if (!Battle || BlockField(Battle, TEXT("currentAttackingUnit")) != Attacker) return;
    // Some legacy contact notifies (Perch) also called the old warning.
    // An authored warning track owns the cue even when that call still exists.
    auto* Anim = Attacker->FindComponentByClass<UPaperZDAnimationComponent>();
    const auto* Instance = Anim ? Anim->GetAnimInstance() : nullptr;
    const auto* Player = Instance ? Instance->GetPlayer() : nullptr;
    const auto* Sequence = Player ? Player->GetCurrentAnimSequence() : nullptr;
    if (Sequence)
        for (const auto* Key : Sequence->GetAnimNotifies())
            if (Key && Key->IsA<UReditusBlockNotify>()) return;
    UReditusATBComponent::WarnAttackTargets(Battle);
}

void UReditusBlockNotify::ScheduleProjectileWarning(AActor* Projectile)
{
    auto* Target = BlockField(Projectile, TEXT("target"));
    auto* Battle = BlockField(Target, TEXT("battleController"));
    auto* Attacker = BlockField(Battle, TEXT("currentAttackingUnit"));
    auto* Move = BlockField<UTimelineComponent>(Projectile, TEXT("MoveOverTime"));
    if (!IsValid(Attacker) || !Move || Move->GetPlayRate() <= 0.f) return;

    // The hit delegate runs at the end of the timeline. A fixed release notify
    // would go off too early for a distant defender or too late at close range.
    const float Duration = Move->GetTimelineLength() / Move->GetPlayRate();
    const float Delay = Duration - UReditusATBComponent::BlockCueLead;
    if (Delay <= 0.f)
    {
        // Give even very short enemy shots the full reaction window. Keep
        // the visual and timeline in sync without changing the projectile row.
        if (UReditusATBComponent::ShowBlockCue(Battle, Target) && Delay < 0.f && Duration > 0.f)
        {
            if (auto* Speed = FindFProperty<FFloatProperty>(Projectile->GetClass(), TEXT("speed")))
            {
                Speed->SetPropertyValue_InContainer(Projectile, Speed->GetPropertyValue_InContainer(Projectile)
                    * Duration / UReditusATBComponent::BlockCueLead);
                Move->SetPlayRate(Move->GetTimelineLength() / UReditusATBComponent::BlockCueLead);
            }
        }
        return;
    }
    // Bind directly to the movement timeline. Timers tick in a different phase
    // and can drift by a frame, or keep running while the shot is paused.
    auto* Cue = NewObject<UReditusProjectileBlockCue>(Projectile);
    Cue->Controller = Battle;
    Cue->Source = Attacker;
    Cue->Victim = Target;
    Cue->RegisterComponent();
    FOnTimelineEvent Event;
    Event.BindDynamic(Cue, &UReditusProjectileBlockCue::Fire);
    Move->AddEvent(Delay * Move->GetPlayRate(), Event);
}

void UReditusProjectileBlockCue::Fire()
{
    auto* Battle = Controller.Get();
    if (IsValid(Battle) && Source.IsValid() && Victim.IsValid() &&
        BlockField(Battle, TEXT("currentAttackingUnit")) == Source.Get() &&
        BlockField(GetOwner(), TEXT("target")) == Victim.Get())
    {
        UReditusATBComponent::ShowBlockCue(Battle, Victim.Get());
    }
    DestroyComponent();
}
