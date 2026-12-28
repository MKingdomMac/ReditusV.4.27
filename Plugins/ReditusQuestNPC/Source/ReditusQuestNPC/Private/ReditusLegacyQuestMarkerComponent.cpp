#include "ReditusLegacyQuestMarkerComponent.h"

#include "Components/ChildActorComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "MapIconComponent.h"
#include "MapQuestMarkerLibrary.h"
#include "PaperFlipbookComponent.h"
#include "ReditusQuestCatalog.h"
#include "ReditusQuestNPCComponent.h"
#include "ReditusQuestNPCReflection.h"
#include "ReditusQuestObjectiveComponent.h"
#include "ReditusQuestSystemTypes.h"
#include "ReditusStoryQuestLibrary.h"

namespace
{
    bool IsLegacyQuestTexture(const UTexture2D* Texture)
    {
        if (!Texture) return false;
        const FString Path = Texture->GetPathName();
        return Path == TEXT("/MinimapPlugin/Textures/Icons/T_Icon_Quest1.T_Icon_Quest1") ||
            Path == TEXT("/MinimapPlugin/Textures/Icons/T_Icon_Quest2.T_Icon_Quest2");
    }

    UClass* LegacyQuestClass(AActor* Owner)
    {
        if (auto* QuestClass = Cast<UClass>(ReditusQuestNPCReflection::ReadObject(Owner, TEXT("Quest"))))
            return QuestClass;
        if (const auto* QuestActor = Cast<UChildActorComponent>(
            ReditusQuestNPCReflection::ReadObject(Owner, TEXT("QuestActor"))))
            return QuestActor->GetChildActorClass();
        return nullptr;
    }
}

void UReditusLegacyQuestMarkerComponent::BeginPlay()
{
    Super::BeginPlay();
    AActor* Owner = GetOwner();
    if (!Owner || Owner->FindComponentByClass<UReditusQuestObjectiveComponent>()) return;
    // A sequence-only NPC component (Theresa's later rose return) never
    // starts its own marker refresh. Keep the meeting's styled marker.
    if (auto* NPC = Owner->FindComponentByClass<UReditusQuestNPCComponent>())
        if (NPC->BindToOwnerInteraction) return;
    TInlineComponentArray<UMapIconComponent*> Icons(Owner);
    for (auto* Icon : Icons)
    {
        if (!IsLegacyQuestTexture(Icon->GetIconTexture())) continue;
        MapIcon = Icon;
        Icon->OnIconAppearanceChanged.AddUniqueDynamic(this, &UReditusLegacyQuestMarkerComponent::UpdateMarker);
        UpdateMarker(Icon);
        break;
    }
}

bool UReditusLegacyQuestMarkerComponent::IsMainQuest() const
{
    const auto* Definition = ReditusQuestCatalog::Definition(Quest);
    if (!Definition)
    {
        if (auto* LegacyClass = LegacyQuestClass(GetOwner()))
        {
            Definition = ReditusQuestCatalog::Definition(UReditusStoryQuestLibrary::ResolveStoryQuest(LegacyClass));
        }
    }
    return Definition ? Definition->IsMainQuest : MainQuest;
}

void UReditusLegacyQuestMarkerComponent::UpdateMarker(UMapIconComponent* Icon)
{
    if (bApplyingStyle || Icon != MapIcon || !IsValid(Icon)) return;
    TGuardValue<bool> Updating(bApplyingStyle, true);
    auto* Style = GetMutableDefault<UMapQuestMarkerStyle>();
    auto* Texture = Icon->GetIconTexture();
    if (!IsLegacyQuestTexture(Texture) && Texture != Style->Icon(true) && Texture != Style->Icon(false))
    {
        if (HeadMarker) HeadMarker->SetVisibility(false);
        return;
    }
    const bool bMain = IsMainQuest();
    const bool bVisible = Icon->IsIconVisible();
    UMapQuestMarkerLibrary::ApplyQuestMapIcon(Icon, bVisible, bMain, FText::FromName(Icon->GetIconTooltipText()));
    AActor* Owner = GetOwner();
    if (ShowAboveCharacter && Owner)
    {
        FVector Above = Owner->GetActorLocation();
        if (Quest.RowName == TEXT("Story_MainQuests_MeetTheresa") &&
            Owner->GetWorld()->GetMapName().EndsWith(TEXT("RediitCampV2")) &&
            !Owner->GetWorld()->GetMapName().EndsWith(TEXT("NewRediitCampV2")))
        {
            // Center on the lintel rather than the high minimap socket inside.
            Above += FVector(64.f, 0.f, 68.f);
        }
        else if (const auto* Sprite = Owner->FindComponentByClass<UPaperFlipbookComponent>())
            Above = Sprite->Bounds.Origin + FVector(0, 0, Sprite->Bounds.BoxExtent.Z);
        else
            Above.Z += 64.f;
        HeadMarker = UMapQuestMarkerLibrary::UpdateQuestHead(Owner, HeadMarker, Above, bVisible, bMain);
    }
    else if (HeadMarker) HeadMarker->SetVisibility(false);
}

void UReditusLegacyQuestMarkerComponent::EndPlay(const EEndPlayReason::Type Reason)
{
    if (MapIcon) MapIcon->OnIconAppearanceChanged.RemoveDynamic(this, &UReditusLegacyQuestMarkerComponent::UpdateMarker);
    if (HeadMarker) HeadMarker->DestroyComponent();
    Super::EndPlay(Reason);
}
