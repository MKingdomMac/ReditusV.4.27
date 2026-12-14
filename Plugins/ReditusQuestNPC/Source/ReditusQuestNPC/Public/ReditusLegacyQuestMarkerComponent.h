#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataTable.h"
#include "ReditusLegacyQuestMarkerComponent.generated.h"

class UMapIconComponent;
class UWidgetComponent;

UCLASS(ClassGroup=(Reditus), meta=(BlueprintSpawnableComponent, DisplayName="Reditus Legacy Quest Marker"))
class REDITUSQUESTNPC_API UReditusLegacyQuestMarkerComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quest Marker", meta=(RowType="ReditusQuestDefinition"))
    FDataTableRowHandle Quest;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quest Marker")
    bool ShowAboveCharacter = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quest Marker",
        meta=(ToolTip="Fallback when this actor has no assigned quest or legacy quest class."))
    bool MainQuest = false;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    UFUNCTION() void UpdateMarker(UMapIconComponent* Icon);
    bool IsMainQuest() const;

    UPROPERTY(Transient) UMapIconComponent* MapIcon = nullptr;
    UPROPERTY(Transient) UWidgetComponent* HeadMarker = nullptr;
    bool bApplyingStyle = false;
};
