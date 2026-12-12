#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ReditusEliteAuraComponent.generated.h"

class UPaperFlipbookComponent;
class UPaperSpriteComponent;
class UPaperSprite;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UDataTable;

/** Optional visual identification for a roaming elite; does not change battle stats or AI. */
UCLASS(ClassGroup=(Reditus), meta=(BlueprintSpawnableComponent))
class CHAPTER1REDITUS_API UReditusEliteAuraComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UReditusEliteAuraComponent();
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Function) override;
    virtual void OnUnregister() override;

    /** Compatibility/manual visual override. Normally use EnemyNPC.IsElite or the enemy definition. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, AdvancedDisplay, Category="Elite Enemy",meta=(DisplayName="Force Elite Aura")) bool IsElite = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Elite Enemy") TSoftObjectPtr<UDataTable> EnemyDefinitions;
    UFUNCTION(BlueprintPure, Category="Reditus|Overworld") bool IsEliteEncounter() const;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Elite Enemy") FLinearColor AuraColor = FLinearColor(1.f, .025f, .01f, 1.f);
    /** Compatibility width multiplier; the original sprite is never enlarged. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, AdvancedDisplay, Category="Elite Enemy", meta=(ClampMin="1", ClampMax="2")) float AuraScale = 1.14f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Elite Enemy", meta=(ClampMin="0.5", ClampMax="8", DisplayName="Outline Width (pixels)")) float OutlineWidth = 2.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Elite Enemy", meta=(ClampMin="0", ClampMax="16", DisplayName="Glow Width (pixels)")) float GlowWidth = 3.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Elite Enemy", meta=(ClampMin="0", ClampMax="1")) float AuraOpacity = .55f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Elite Enemy", meta=(ClampMin="0", ClampMax="20")) float AuraBrightness = 2.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Elite Enemy", meta=(ClampMin="0", ClampMax=".25")) float PulseAmount = .035f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Elite Enemy", meta=(ClampMin="0", ClampMax="10")) float PulseSpeed = 2.f;
    /** The source flipbook component, normally Pixel2D. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Elite Enemy") FName SpriteComponentName = TEXT("Pixel2D");
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Elite Enemy") TSoftObjectPtr<UMaterialInterface> AuraMaterial;
    UFUNCTION(BlueprintCallable, Category="Reditus|Overworld") void RefreshAura();
    UFUNCTION(BlueprintPure, Category="Reditus|Overworld") bool IsAuraVisible() const;
    static UPaperSprite* CreateOutlineGeometry(UPaperSprite* Frame, float PaddingPixels, UObject* Outer);

private:
    UPROPERTY(Transient) UPaperSpriteComponent* Aura = nullptr;
    UPROPERTY(Transient) UMaterialInstanceDynamic* DynamicMaterial = nullptr;
    UPROPERTY(Transient) TMap<UPaperSprite*,UPaperSprite*> FrameGeometry;
    int32 CachedPadding = -1;
    TWeakObjectPtr<UMaterialInterface> AppliedMaterial;
};
