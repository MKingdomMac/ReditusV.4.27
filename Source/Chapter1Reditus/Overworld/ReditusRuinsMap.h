#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Subsystems/WorldSubsystem.h"
#include "ReditusRuinsMap.generated.h"

class UMapViewComponent;
class AAIController;

struct FRuinsSight
{
    FVector Eye;
    TArray<FVector> Rim;
    bool bAlert = false;
};

UCLASS()
class CHAPTER1REDITUS_API UReditusRuinsMap : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;
    virtual void Deinitialize() override;
    TArray<FRuinsSight> Sight;

private:
    float NextRead = 0.f;
    float NextSearch = 0.f;
    TWeakObjectPtr<class ATriggerVolume> WatchArea;
    TArray<TWeakObjectPtr<APawn>> Guards;
    TArray<TWeakObjectPtr<class UReditusSightLayer>> Layers;
    void AttachLayers(APlayerController* PC);
    TMap<TWeakObjectPtr<class UMapIconComponent>, TWeakObjectPtr<class UWidgetComponent>> ServiceMarkers;
    void UpdateServiceMarkers(APlayerController* PC, APawn* Player);
};

UCLASS()
class CHAPTER1REDITUS_API UReditusSightLayer : public UUserWidget
{
    GENERATED_BODY()
public:
    TWeakObjectPtr<UUserWidget> Mini;
    virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull,
        FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override;
};

UCLASS()
class CHAPTER1REDITUS_API UReditusRuinsChecks : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    // Both the live confirmation and the existing load handler remove the chest's prompt billboard.
    UFUNCTION(BlueprintPure, Category="Reditus|Ruins")
    static bool HasRecoveredFind(AActor* Cache);
};

