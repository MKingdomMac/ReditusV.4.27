#include "ReditusBoxInput.h"
#include "Components/ActorComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "KeyState.h"
#include "UObject/UnrealType.h"

namespace ReditusBoxes
{
    enum EDirection { Up, Down, Left, Right };

    AActor* Actor(UObject* Owner, FName Name)
    {
        auto* P = IsValid(Owner) ? FindFProperty<FObjectPropertyBase>(Owner->GetClass(), Name) : nullptr;
        return P ? Cast<AActor>(P->GetObjectPropertyValue_InContainer(Owner)) : nullptr;
    }

    bool Flag(UObject* Owner, FName Name)
    {
        auto* P = FindFProperty<FBoolProperty>(Owner->GetClass(), Name);
        return P && P->GetPropertyValue_InContainer(Owner);
    }

    int32 Cardinal(const FVector& V)
    {
        if (FMath::Abs(V.X) >= FMath::Abs(V.Y)) return V.X < 0 ? Left : Right;
        return V.Y < 0 ? Up : Down;
    }

    // Read the queued events before Interact can run in the same frame. Preserve
    // the most recent facing through a release, braking and blocked movement.
    int32 ReadFacing(UPlayerInput* Input, int32 Previous)
    {
        uint32 Newest = 0;
        int32 Choice = Previous;
        float Strength = .25f;
        for (const bool Horizontal : {false, true})
        {
            const FName Axis = Horizontal ? TEXT("MoveRight") : TEXT("MoveDown");
            for (const auto& Map : Input->GetKeysForAxis(Axis))
            {
                auto* State = Input->GetKeyState(Map.Key);
                if (!State || Map.Scale == 0.f) continue;
                const auto& Presses = State->EventAccumulator[IE_Pressed];
                const bool Fresh = Presses.Num() != 0;
                const bool Held = State->bDown && !State->EventAccumulator[IE_Released].Num();
                const float Value = Map.Scale * (Map.Key.IsAnalog()
                    ? (State->SampleCountAccumulator ? State->RawValueAccumulator.X : State->RawValue.X)
                    : ((Fresh || Held) ? 1.f : 0.f));
                const int32 Dir = Horizontal ? (Value > 0.f ? Right : Left) : (Value > 0.f ? Up : Down);
                if (FMath::Abs(Value) <= .25f) continue;
                if ((Fresh && Presses.Last() >= Newest) ||
                    (!Newest && (FMath::Abs(Value) > Strength ||
                     (FMath::Abs(Value) == Strength && Dir == Previous))))
                {
                    if (Fresh) Newest = Presses.Last();
                    Choice = Dir;
                    Strength = FMath::Abs(Value);
                }
            }
        }
        return Choice;
    }
}

void UReditusBoxInput::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    if (GetWorld()->IsGameWorld())
        FWorldDelegates::OnWorldPreActorTick.AddUObject(this, &UReditusBoxInput::UpdateBoxes);
}

void UReditusBoxInput::Deinitialize()
{
    FWorldDelegates::OnWorldPreActorTick.RemoveAll(this);
    Super::Deinitialize();
}

void UReditusBoxInput::UpdateBoxes(UWorld* W, ELevelTick Type, float)
{
    using namespace ReditusBoxes;
    if (W != GetWorld() || Type != LEVELTICK_All || W->IsPaused()) return;
    auto* PC = W->GetFirstPlayerController();
    if (!PC || !PC->PlayerInput) return;
    AActor* Who = Actor(PC, TEXT("exploreCharacter"));
    if (!IsValid(Who)) return;
    if (Who != Carrier.Get())
    {
        Carrier = Who;
        Box.Reset();
        Push.Reset();
        TInlineComponentArray<UActorComponent*> Components(Who);
        for (auto* Component : Components)
            if (FindFProperty<FObjectPropertyBase>(Component->GetClass(), TEXT("GrabbedPushActor")))
            {
                Push = Component;
                break;
            }
    }
    auto* Held = Actor(Push.Get(), TEXT("GrabbedPushActor"));
    if (!IsValid(Held)) { Box.Reset(); return; }
    const bool Start = Box.Get() != Held;
    Box = Held;
    if (Flag(PC, TEXT("IsLiftingState")) || Flag(Held, TEXT("IsLifting")))
    {
        auto* Dir = FindFProperty<FByteProperty>(Who->GetClass(), TEXT("E_PlayerDirection"));
        if (!Dir) return;
        if (Start) Facing = Dir->GetPropertyValue_InContainer(Who);
        Facing = ReadFacing(PC->PlayerInput, Facing);
        if (Facing != INDEX_NONE) Dir->SetPropertyValue_InContainer(Who, uint8(Facing));
        return;
    }
    if (!Flag(PC, TEXT("IsPushingState"))) return;
    // Pixel2D enters the directional ready state first. Both movement axes
    // write this value, so repair it from actual displacement after both ran.
    auto* State = FindFProperty<FByteProperty>(PC->GetClass(), TEXT("PushDirections"));
    if (!State || !State->Enum) return;
    const FVector Position = Held->GetActorLocation();
    if (Start) Facing = Cardinal(Position - Who->GetActorLocation());
    const bool Moving = !Start && (Position - LastPosition).SizeSquared2D() > .0001f;
    LastPosition = Position;
    static const FName Ready[] = {TEXT("NewEnumerator8"), TEXT("NewEnumerator7"),
                                   TEXT("NewEnumerator5"), TEXT("NewEnumerator6")};
    if (Facing < 0 || Facing > 3) return;
    const FName Desired = Moving ? FName(TEXT("NewEnumerator9")) : Ready[Facing];
    const int64 Value = State->Enum->GetValueByName(Desired);
    if (Value != INDEX_NONE) State->SetPropertyValue_InContainer(PC, uint8(Value));
}
