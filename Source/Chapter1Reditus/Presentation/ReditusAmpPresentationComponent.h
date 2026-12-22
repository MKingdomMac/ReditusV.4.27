#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Camera/CameraModifier.h"
#include "ReditusAmpPresentationComponent.generated.h"

class UReditusAmpPresentationComponent;
class UPointLightComponent;
class UPostProcessComponent;
class UMaterialInstanceDynamic;
struct FReditusAmpPresentationState;
struct FReditusATBAction;

UCLASS()
class CHAPTER1REDITUS_API UReditusAmpCameraModifier : public UCameraModifier
{
    GENERATED_BODY()
public:
    UPROPERTY(Transient) UReditusAmpPresentationComponent* Presenter=nullptr;
    virtual bool ModifyCamera(float DeltaTime,FMinimalViewInfo& InOutPOV) override;
};

/** Presentation only: observes the existing AMP draft/action; never spends AMP or starts skills. */
UCLASS(ClassGroup=(Reditus),meta=(BlueprintSpawnableComponent))
class CHAPTER1REDITUS_API UReditusAmpPresentationComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UReditusAmpPresentationComponent();
    virtual ~UReditusAmpPresentationComponent() override;
    virtual void TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* ThisTickFunction) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AMP Presentation") bool Enabled=true;
    /** Fraction of background light removed at AMP 3. The visible battle sprites keep their colors. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AMP Presentation|Lighting",meta=(ClampMin="0",ClampMax="0.95")) float WorldDimming=0.78f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AMP Presentation|Lighting",meta=(ClampMin="1",ClampMax="12")) float ParticleBrightness=7.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AMP Presentation|Lighting") bool DimEnvironmentLights=true;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AMP Presentation|Lighting",meta=(ClampMin="0",ClampMax="0.9")) float EnvironmentLightDimming=0.35f;
    /** Additional exposure reduction for the background only. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AMP Presentation|Lighting",meta=(ClampMin="0",ClampMax="3")) float ExposureReductionStops=0.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AMP Presentation|Lighting",meta=(ClampMin="0",ClampMax="5")) float AmpBloomIntensity=2.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AMP Presentation|Particles",meta=(ClampMin="0",ClampMax="1")) float ParticleScaleBoost=0.3f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AMP Presentation|Lighting",meta=(ClampMin="0")) float LocalLightIntensity=1800.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AMP Presentation|Lighting",meta=(ClampMin="1")) float LocalLightRadius=650.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AMP Presentation|Lighting") FLinearColor LocalLightColor=FLinearColor(0.2f,0.5f,1.f);
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AMP Presentation|Lighting") bool LocalLightShadows=true;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AMP Presentation|Camera",meta=(ClampMin="-40",ClampMax="40")) float OrbitDegrees=22.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AMP Presentation|Camera",meta=(ClampMin="0.25",ClampMax="10")) float OrbitSeconds=2.2f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AMP Presentation|Camera",meta=(ClampMin="0",ClampMax="15")) float Level2OrbitDegrees=6.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AMP Presentation|Camera",meta=(ClampMin="0.25",ClampMax="10")) float Level2OrbitSeconds=1.2f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AMP Presentation|Camera",meta=(ClampMin="0.1",ClampMax="5")) float CameraReturnSeconds=0.85f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AMP Presentation|Camera",meta=(ClampMin="0",ClampMax="0.2")) float CameraPushIn=0.08f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AMP Presentation|Camera") bool FaceBattleSprites=true;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AMP Presentation|Camera") TSoftClassPtr<AActor> BattleCameraClass;
    /** Fits the depth of field to this encounter's visible sprites, including KO sprites. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Battle Camera|Focus") bool KeepBattleSpritesSharp=true;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Battle Camera|Focus",meta=(ClampMin="0",ClampMax="200",Units="cm")) float FocusPadding=25.f;
    /** Extra scenery blur at 1080p, in pixels. Zero keeps just the camera's native depth of field. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Battle Camera|Focus",meta=(ClampMin="0",ClampMax="10",EditCondition="KeepBattleSpritesSharp")) float TiltShiftRadius=5.f;
    /** Depth beyond the formation at which the background reaches full blur. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Battle Camera|Focus",meta=(ClampMin="1",ClampMax="3000",Units="cm",EditCondition="KeepBattleSpritesSharp")) float TiltShiftFalloff=380.f;
    /** Maximum native depth of field blur on the sprites. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Battle Camera|Focus",meta=(ClampMin="0.1",ClampMax="2")) float SpriteBlurRadiusPixels=0.35f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Battle Camera|Focus",meta=(ClampMin="0.7",ClampMax="32")) float MinimumFocusFStop=2.8f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Battle Camera|Focus",meta=(ClampMin="0.7",ClampMax="32")) float MaximumFocusFStop=32.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Battle Camera|Focus",meta=(ClampMin="0",ClampMax="3",Units="s")) float FocusBlendSeconds=0.3f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AMP Presentation|Blending",meta=(ClampMin="0.01")) float BlendInSeconds=0.45f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AMP Presentation|Blending",meta=(ClampMin="0.01")) float BlendOutSeconds=0.65f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Ambush Cue") bool EnableAmbushCue=true;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Ambush Cue",meta=(ClampMin="0.1",ClampMax="2")) float AmbushCueSeconds=0.65f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Ambush Cue",meta=(ClampMin="0",ClampMax="0.8")) float AmbushTintStrength=0.45f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Ambush Cue") FLinearColor AmbushColor=FLinearColor(1.f,0.07f,0.025f);
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Ambush Cue",meta=(ClampMin="0")) float AmbushLightIntensity=3500.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Ambush Cue",meta=(ClampMin="1")) float AmbushLightRadius=650.f;
    UPROPERTY(BlueprintReadOnly,Transient,Category="Ambush Cue") float AmbushCueAmount=0.f;
    UPROPERTY(BlueprintReadOnly,Transient,Category="AMP Presentation") float PresentationAmount=0.f;
    UPROPERTY(BlueprintReadOnly,Transient,Category="AMP Presentation") float AppliedOrbitDegrees=0.f;
    UPROPERTY(BlueprintReadOnly,Transient,Category="AMP Presentation") AActor* FocusUnit=nullptr;

    bool ApplyCamera(FMinimalViewInfo& POV);
    void ApplyBattleFocus(float DeltaTime,FMinimalViewInfo& POV);
    /** Called once through the shared ATB dispatcher after confirmation/validation. */
    bool PrepareActionCamera(const FReditusATBAction& Action);
    static bool IsCinematicAction(const FReditusATBAction& Action);
    void PlayRearAmbushContactCue(AActor* Enemy);
    void ResetActionCameraHistory();
    UFUNCTION(BlueprintCallable,Category="AMP Presentation") void ResetPresentation();

private:
    bool CanPresent() const;
    bool CanOrbitCamera() const;
    void RestoreVisuals();
    void RestoreCameraVisuals();
    void RestoreParticles();
    void RestoreEnvironmentLights();
    void UpdateEnvironmentLights(float Strength);
    void UpdateAmbushCue(float DeltaTime);
    void ClearAmbushCue();
    TWeakObjectPtr<AActor> AmbushContactEnemy;
    float AmbushElapsed=-1.f;
    UPROPERTY(Transient) UMaterialInstanceDynamic* BattleTiltShift=nullptr;
    bool TriedTiltShift=false;
    float TiltNear=0.f;
    float TiltFar=0.f;
    float BattleFocusDistance=0.f;
    float BattleFocusFStop=0.f;
    TWeakObjectPtr<AActor> FocusEncounter;
    TArray<TWeakObjectPtr<AActor>> FocusCombatants;
    TSharedPtr<FReditusAmpPresentationState> State;
    UPROPERTY(Transient) UReditusAmpCameraModifier* Modifier=nullptr;
    UPROPERTY(Transient) UPointLightComponent* FocusLight=nullptr;
    UPROPERTY(Transient) UPostProcessComponent* WorldGrade=nullptr;
    UPROPERTY(Transient) TArray<UMaterialInstanceDynamic*> ParticleMaterials;
    UPROPERTY(Transient) UPostProcessComponent* AmbushGrade=nullptr;
    UPROPERTY(Transient) TArray<UPointLightComponent*> AmbushLights;
};
