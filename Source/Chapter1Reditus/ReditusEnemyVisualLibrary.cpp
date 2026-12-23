#include "ReditusEnemyVisualLibrary.h"

#include "Data/ReditusEnemyDefinition.h"
#include "Engine/DataTable.h"
#include "UObject/UnrealType.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"

bool UReditusEnemyVisualLibrary::ApplyEnemyPixel2DZOffset(
    USceneComponent* Pixel2DComponent,
    float ZOffset,
    FString& OutError)
{
    OutError.Reset();
    if (!IsValid(Pixel2DComponent) || Pixel2DComponent->IsTemplate())
    {
        OutError = TEXT("Pixel2D Z offset: supply the spawned enemy's visual component.");
        return false;
    }
    if (!FMath::IsFinite(ZOffset))
    {
        OutError = TEXT("Pixel2D Z offset: the row's offset must be finite.");
        return false;
    }

    AActor* Owner = Pixel2DComponent->GetOwner();
    if (Owner && Owner->GetRootComponent() == Pixel2DComponent)
    {
        OutError = TEXT("Pixel2D Z offset: use the visual child component, not the actor's root.");
        return false;
    }

    // A spawned Blueprint component's archetype retains its authored relative
    // transform. Reading that baseline avoids adding the offset again whenever
    // the enemy is initialized/refreshed more than once.
    const USceneComponent* Template = Cast<USceneComponent>(Pixel2DComponent->GetArchetype());
    if (!IsValid(Template))
    {
        OutError = TEXT("Pixel2D Z offset: the visual component has no scene-component template.");
        return false;
    }

    FVector Location = Pixel2DComponent->GetRelativeLocation();
    // The base enemy Blueprint sets EnemyID before assigning the animation.
    // Resolve once on initialization. Normal attacks do no row lookups.
    const auto* ID = Owner ? FindFProperty<FNameProperty>(Owner->GetClass(), TEXT("EnemyID")) : nullptr;
    const FName Key = ID ? ID->GetPropertyValue_InContainer(Owner) : NAME_None;
    if (!Key.IsNone())
    {
        auto* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Enemies.DT_Enemies"));
        const auto* Row = Table ? Table->FindRow<FReditusEnemyDefinition>(Key, TEXT("Enemy presentation"), false) : nullptr;
        if (Row)
        {
            if (!FMath::IsNearlyZero(Row->Pixel2DXOffset))
            {
                const auto* Parent = Pixel2DComponent->GetAttachParent();
                const FVector Shift(Row->Pixel2DXOffset,0,0);
                const auto Local = Parent
                    ? Parent->GetSocketTransform(Pixel2DComponent->GetAttachSocketName()).InverseTransformVector(Shift)
                    : Shift;
                Location.X = Template->GetRelativeLocation().X + Local.X;
                Location.Y = Template->GetRelativeLocation().Y + Local.Y;
            }
            const FName Stationary(TEXT("Reditus.AttackInPlace"));
            if (Row->bAttackInPlace) Owner->Tags.AddUnique(Stationary);
            else Owner->Tags.Remove(Stationary);
            if (!FMath::IsNearlyEqual(Row->BattleSpriteScale,1.f))
                Pixel2DComponent->SetRelativeScale3D(Template->GetRelativeScale3D() * FMath::Clamp(Row->BattleSpriteScale, .1f, 8.f));
        }
    }

    Location.Z = Template->GetRelativeLocation().Z + ZOffset;
    if (Location.ContainsNaN())
    {
        OutError = TEXT("Pixel2D Z offset: the resulting relative location is invalid.");
        return false;
    }

    Pixel2DComponent->SetRelativeLocation(
        Location, false, nullptr, ETeleportType::TeleportPhysics);
    return true;
}
