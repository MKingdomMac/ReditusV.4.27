#include "ReditusAmpPresentationComponent.h"
#include "ReditusAmpPresentationRules.h"
#include "ReditusAmpSpriteMask.h"
#include "ReditusBattleFocusRules.h"
#include "PaperFlipbookComponent.h"
#include "PaperSpriteComponent.h"
#include "../ATB/ReditusATBComponent.h"
#include "ReditusQuestSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/LightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MaterialShared.h"
#include "Particles/ParticleSystemComponent.h"
#include "Particles/ParticleSystem.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"

namespace
{
    const FName BrightnessParameter(TEXT("ReditusAMPBrightness"));
    UObject* Object(UObject* Owner,FName Name)
    { auto* P=IsValid(Owner) ? FindFProperty<FObjectPropertyBase>(Owner->GetClass(),Name) : nullptr; return P ? P->GetObjectPropertyValue_InContainer(Owner) : nullptr; }
    int32 Number(UObject* Owner,FName Name)
    { auto* P=IsValid(Owner) ? FindFProperty<FIntProperty>(Owner->GetClass(),Name) : nullptr; return P ? P->GetPropertyValue_InContainer(Owner) : 0; }
    bool ReadAmpFlag(UObject* Owner,FName Name)
    { auto* P=IsValid(Owner) ? FindFProperty<FBoolProperty>(Owner->GetClass(),Name) : nullptr; return P && P->GetPropertyValue_InContainer(Owner); }
    bool EnemyUnit(AActor* Unit)
    { for (UClass* Class=Unit->GetClass(); Class; Class=Class->GetSuperClass()) if (Class->GetFName()==TEXT("BP_EnemyUnitBase_C")) return true; return false; }
    USceneComponent* Visual(AActor* Unit)
    { return Cast<USceneComponent>(Object(Unit,TEXT("Pixel2D"))); }
    bool Hack(const FReditusATBAction& Action)
    { return Action.ActionID==TEXT("Hack") || (Action.LegacyClass && Action.LegacyClass->GetName().Contains(TEXT("Hack"))); }
    bool AmpCombatAction(const FReditusATBAction& Action)
    { return !Hack(Action) && (Action.Kind==EReditusATBActionKind::Attack || Action.Kind==EReditusATBActionKind::Skill || Action.Kind==EReditusATBActionKind::Overdrive); }
    struct FSpriteFrame
    { TWeakObjectPtr<USceneComponent> Sprite; TWeakObjectPtr<AActor> Unit; FRotator Relative; FRotator World; bool Ambushed=false; };
    struct FParticleFrame
    {
        TWeakObjectPtr<UParticleSystemComponent> Particle;
        TWeakObjectPtr<UParticleSystem> Template;
        TArray<TStrongObjectPtr<UMaterialInterface>> Materials;
        TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Applied;
        FVector Scale=FVector::OneVector;
        FVector AppliedScale=FVector::OneVector;
    };
    struct FEnvironmentLightFrame
    { TWeakObjectPtr<ULightComponentBase> Light; float Original=0.f; float Applied=0.f; };
    float Intensity(ULightComponentBase* Light)
    {
        if (auto* Direct=Cast<ULightComponent>(Light)) return Direct->Intensity;
        if (auto* Sky=Cast<USkyLightComponent>(Light)) return Sky->Intensity;
        return 0.f;
    }
    void SetIntensity(ULightComponentBase* Light,float Value)
    {
        if (auto* Direct=Cast<ULightComponent>(Light)) Direct->SetIntensity(Value);
        else if (auto* Sky=Cast<USkyLightComponent>(Light)) Sky->SetIntensity(Value);
    }
    void RestoreParticle(FParticleFrame& Frame)
    {
        auto* Particle=Frame.Particle.Get(); if (!Particle) return;
        if (Particle->Template==Frame.Template.Get())
            for (int32 I=0; I<Frame.Materials.Num(); ++I)
                if (Frame.Applied.IsValidIndex(I) && Frame.Applied[I].IsValid() && Particle->GetMaterial(I)==Frame.Applied[I].Get())
                    Particle->SetMaterial(I,Frame.Materials[I].Get());
        if (Particle->GetRelativeScale3D().Equals(Frame.AppliedScale)) Particle->SetRelativeScale3D(Frame.Scale);
    }
}

struct FReditusAmpPresentationState
{
    TWeakObjectPtr<UGameViewportClient> ContactViewport;
    TSharedPtr<SBorder> ContactOverlay;

    void ClearContactOverlay()
    {
        if (ContactViewport.IsValid() && ContactOverlay.IsValid())
            ContactViewport->RemoveViewportWidgetContent(ContactOverlay.ToSharedRef());
        ContactOverlay.Reset(); ContactViewport.Reset();
    }

    void SetContactOverlay(UWorld* World,FLinearColor Color)
    {
        auto* Viewport=World ? World->GetGameViewport() : nullptr;
        if (!Viewport) return;
        if (ContactViewport.Get()!=Viewport) ClearContactOverlay();
        if (!ContactOverlay.IsValid())
        {
            ContactViewport=Viewport;
            ContactOverlay=SNew(SBorder)
                .Visibility(EVisibility::HitTestInvisible)
                .Padding(0.f)
                .BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")));
            // The legacy transition displays a captured scene in UMG. World
            // post-processing alone cannot colour that image after capture.
            Viewport->AddViewportWidgetContent(ContactOverlay.ToSharedRef(),10000);
        }
        ContactOverlay->SetBorderBackgroundColor(Color);
    }

    TArray<FSpriteFrame> Sprites;
    ReditusAmpPresentation::FSpriteMask SpriteMask;
    TWeakObjectPtr<UMaterialInstanceDynamic> Backdrop;
    TArray<FParticleFrame> Particles;
    TArray<FEnvironmentLightFrame> EnvironmentLights;
    bool HaveEnvironmentLights=false;
    ReditusAmpPresentation::FBlendState Blends;
    ReditusAmpPresentation::FEnvelope ActionStrength;
    ReditusAmpPresentation::FActionCamera Camera;
    FVector Pivot=FVector::ZeroVector;
    FBox Bounds=FBox(ForceInit);
    float InitialCameraYaw=0.f;
    float CameraYaw=0.f;
    bool HaveCamera=false;
    TWeakObjectPtr<APlayerCameraManager> Manager;
};

bool UReditusAmpCameraModifier::ModifyCamera(float DeltaTime,FMinimalViewInfo& POV)
{
    if (IsValid(Presenter))
    {
        Presenter->ApplyCamera(POV);
        Presenter->ApplyBattleFocus(DeltaTime,POV); // Fit the final, potentially rotated action view.
    }
    return false;
}

void UReditusAmpPresentationComponent::ApplyBattleFocus(float DeltaTime,FMinimalViewInfo& POV)
{
    if (!KeepBattleSpritesSharp || !CanOrbitCamera())
    { BattleFocusDistance=BattleFocusFStop=0.f;return; }
    auto* Encounter=Object(GetOwner(),TEXT("currentBattle"));
    if (FocusEncounter.Get()!=Encounter)
    { FocusEncounter=Cast<AActor>(Encounter);FocusCombatants.Reset();BattleFocusDistance=BattleFocusFStop=0.f; }
    float Near=TNumericLimits<float>::Max(),Far=0.f;
    bool HaveBounds=false;
    for (const FName Name:{FName(TEXT("playerUnits")),FName(TEXT("enemyUnits")),FName(TEXT("AllUnits"))})
    {
        const auto* Array=Encounter ? FindFProperty<FArrayProperty>(Encounter->GetClass(),Name) : nullptr;
        const auto* Inner=Array ? CastField<FObjectPropertyBase>(Array->Inner) : nullptr;
        if (!Inner) continue;
        FScriptArrayHelper Units(Array,Array->ContainerPtrToValuePtr<void>(Encounter));
        for (int32 I=0;I<Units.Num();++I)
        {
            auto* Unit=Cast<AActor>(Inner->GetObjectPropertyValue(Units.GetRawPtr(I)));
            if (IsValid(Unit)) FocusCombatants.AddUnique(Unit);
        }
    }
    // Death removes units from live rosters before their visible KO sprite goes
    // away. Weak encounter-local references keep those corpses sharp as well.
    FocusCombatants.RemoveAll([](const TWeakObjectPtr<AActor>& Unit){return !Unit.IsValid();});
    for (const auto& WeakUnit:FocusCombatants)
    {
        auto* Unit=WeakUnit.Get();if (Unit->IsHidden()) continue;
        TInlineComponentArray<UPrimitiveComponent*> Components(Unit);
        for (auto* Sprite:Components)
        {
            if (!Sprite->IsRegistered() || !Sprite->IsVisible() || Sprite->bHiddenInGame ||
                (!Sprite->IsA<UPaperFlipbookComponent>() && !Sprite->IsA<UPaperSpriteComponent>())) continue;
            HaveBounds|=ReditusBattleFocus::IncludeBounds(Sprite->Bounds.GetBox(),POV.Location,POV.Rotation.Vector(),Near,Far);
        }
    }
    if (!HaveBounds) { BattleFocusDistance=BattleFocusFStop=0.f;return; }
    const float Padding=FMath::Clamp(FocusPadding,0.f,200.f);
    Near=FMath::Max(1.f,Near-Padding);Far+=Padding;
    const float Desired=ReditusBattleFocus::FocusDistance(Near,Far);
    const float Alpha=FocusBlendSeconds>0.f ? 1.f-FMath::Exp(-FMath::Max(0.f,DeltaTime)*3.f/FocusBlendSeconds) : 1.f;
    ReditusBattleFocus::UpdateSharpRange(Near,Far,Alpha,BattleFocusDistance<=0.f,TiltNear,TiltFar);
    BattleFocusDistance=BattleFocusDistance>0.f ? FMath::Lerp(BattleFocusDistance,Desired,Alpha) : Desired;
    auto* Player=UGameplayStatics::GetPlayerController(this,0);
    int32 ViewportWidth=1920,ViewportHeight=1080;
    if (Player) Player->GetViewportSize(ViewportWidth,ViewportHeight);
    const float Sensor=FMath::Clamp(POV.PostProcessSettings.DepthOfFieldSensorWidth,1.f,200.f);
    const float MinStop=FMath::Clamp(MinimumFocusFStop,0.7f,32.f),MaxStop=FMath::Clamp(MaximumFocusFStop,MinStop,32.f);
    const float Required=FMath::Clamp(ReditusBattleFocus::RequiredFStop(Near,Far,BattleFocusDistance,POV.FOV,Sensor,
        float(FMath::Max(1,ViewportWidth)),FMath::Clamp(SpriteBlurRadiusPixels,0.1f,2.f)),MinStop,MaxStop);
    // Widen the sharp range immediately when a sprite moves; ease its contraction.
    BattleFocusFStop=Required>=BattleFocusFStop ? Required : FMath::Lerp(BattleFocusFStop,Required,Alpha);
    auto& Settings=POV.PostProcessSettings;
    Settings.bOverride_DepthOfFieldFocalDistance=true;Settings.DepthOfFieldFocalDistance=BattleFocusDistance;
    Settings.bOverride_DepthOfFieldFstop=true;Settings.DepthOfFieldFstop=BattleFocusFStop;

    // A single aperture cannot strongly defocus nearby scenery while protecting
    // both rows. Apply the extra falloff only outside the current formation.
    static const auto* Quality=IConsoleManager::Get().FindConsoleVariable(TEXT("r.DepthOfFieldQuality"));
    const auto* Viewport=GetWorld()->GetGameViewport();
    if (TiltShiftRadius<=0.f || !Quality || Quality->GetInt()<=0 || !Viewport || !Viewport->EngineShowFlags.DepthOfField) return;
    if (!TriedTiltShift)
    {
        TriedTiltShift=true;
        if (auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Reditus/AMP/M_BattleTiltShift.M_BattleTiltShift")))
            BattleTiltShift=UMaterialInstanceDynamic::Create(Material,this);
    }
    if (!IsValid(BattleTiltShift)) return;
    // On the first editor run the shader may still be compiling. Skip the
    // pass instead of drawing Unreal's fallback post-process material.
    const auto* Resource=BattleTiltShift->GetMaterialResource(GetWorld()->FeatureLevel.GetValue());
    if (!Resource || !Resource->HasValidGameThreadShaderMap()) return;
    BattleTiltShift->SetScalarParameterValue(TEXT("FocusNear"),TiltNear);
    BattleTiltShift->SetScalarParameterValue(TEXT("FocusFar"),TiltFar);
    BattleTiltShift->SetScalarParameterValue(TEXT("Radius1080"),FMath::Clamp(TiltShiftRadius,0.f,10.f));
    BattleTiltShift->SetScalarParameterValue(TEXT("RampDistance"),FMath::Max(1.f,TiltShiftFalloff));
    Settings.AddBlendable(BattleTiltShift,1.f);
}

UReditusAmpPresentationComponent::UReditusAmpPresentationComponent()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
    BattleCameraClass=FSoftObjectPath(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_Camera.BP_Camera_C"));
}
UReditusAmpPresentationComponent::~UReditusAmpPresentationComponent()=default;

bool UReditusAmpPresentationComponent::CanPresent() const
{
    auto* Clock=GetOwner() ? GetOwner()->FindComponentByClass<UReditusATBComponent>() : nullptr;
    auto* Player=UGameplayStatics::GetPlayerController(this,0);
    if (!Enabled || !Clock || !Clock->IsATBRunning() || !Player || !Player->PlayerCameraManager) return false;
    if (auto* Quest=UReditusQuestSubsystem::GetQuestSystem(Player)) if (Quest->HasQueuedQuestSequences()) return false;
    auto* Dialogue=Cast<UUserWidget>(Object(Object(GetOwner(),TEXT("currentSkill")),TEXT("DialogueWidget")));
    return !Dialogue || !Dialogue->IsInViewport() || !Dialogue->IsVisible();
}

bool UReditusAmpPresentationComponent::CanOrbitCamera() const
{
    auto* Player=UGameplayStatics::GetPlayerController(this,0);
    auto* Camera=Player ? Player->GetViewTarget() : nullptr;
    auto* Class=BattleCameraClass.Get();
    return CanPresent() && Class && IsValid(Camera) && Camera->IsA(Class);
}

bool UReditusAmpPresentationComponent::ApplyCamera(FMinimalViewInfo& POV)
{
    if (!State.IsValid() || !CanPresent()) return false;
    const float CameraAmount=State->Camera.Amount.Value;
    // Match camera-specific overrides to the confirmed action's world grade.
    // Menu AMP adjustments only affect the actor's local aura.
    if (CameraAmount>0.f && CanOrbitCamera())
    {
    if (!State->HaveCamera) { State->InitialCameraYaw=POV.Rotation.Yaw; State->HaveCamera=true; }
    const bool Level2=State->Camera.AmpLevel==2;
    const float Orbit=Level2 ? Level2OrbitDegrees : OrbitDegrees;
    const float FramingScale=Level2 ? FMath::Clamp(FMath::Abs(Orbit)/FMath::Max(1.f,FMath::Abs(OrbitDegrees)),0.f,1.f) : 1.f;
    AppliedOrbitDegrees=FMath::Clamp(Orbit,-40.f,40.f)*CameraAmount*State->Camera.Direction;
    const FVector Offset=POV.Location-State->Pivot;
    POV.Location=State->Pivot+FRotator(0,AppliedOrbitDegrees,0).RotateVector(Offset)*(1.f-FMath::Clamp(CameraPushIn,0.f,0.2f)*CameraAmount*FramingScale);
    POV.Rotation.Yaw+=AppliedOrbitDegrees;
    if (State->Bounds.IsValid)
    {
        // A party outnumbers its opponent, so averaging actor positions biases
        // the pivot toward the party and can crop the opponent during an orbit.
        const float Framing=CameraAmount*FramingScale;
        FRotator Centered=(State->Pivot-POV.Location).Rotation(); Centered.Roll=POV.Rotation.Roll;
        POV.Rotation=FQuat::Slerp(POV.Rotation.Quaternion(),Centered.Quaternion(),Framing).Rotator();
        const FVector Forward=POV.Rotation.Vector();
        const FVector Right=POV.Rotation.RotateVector(FVector::RightVector);
        const FVector Up=POV.Rotation.RotateVector(FVector::UpVector);
        const float TanH=FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(POV.FOV,15.f,150.f)*0.5f));
        const float TanV=TanH/FMath::Max(1.f,POV.AspectRatio);
        float Back=0.f;
        for (int32 I=0; I<8; ++I)
        {
            const FVector Corner(I&1 ? State->Bounds.Max.X : State->Bounds.Min.X,
                I&2 ? State->Bounds.Max.Y : State->Bounds.Min.Y,I&4 ? State->Bounds.Max.Z : State->Bounds.Min.Z);
            const FVector Relative=Corner-POV.Location;
            const float Depth=FVector::DotProduct(Relative,Forward);
            Back=FMath::Max(Back,FMath::Abs(FVector::DotProduct(Relative,Right))/(TanH*0.85f)-Depth);
            Back=FMath::Max(Back,FMath::Abs(FVector::DotProduct(Relative,Up))/(TanV*0.85f)-Depth);
        }
        POV.Location-=Forward*Back*Framing;
    }
    State->CameraYaw=POV.Rotation.Yaw;
    }
    // The backdrop material handles the dimming before translucency. Keep
    // the camera's gain and exposure intact for combatants and spell effects.
    if (POV.PostProcessSettings.bOverride_BloomIntensity)
        POV.PostProcessSettings.BloomIntensity=FMath::Lerp(POV.PostProcessSettings.BloomIntensity,
            FMath::Max(POV.PostProcessSettings.BloomIntensity,AmpBloomIntensity),PresentationAmount);
    return true;
}

void UReditusAmpPresentationComponent::RestoreParticles()
{
    if (!State.IsValid()) return;
    for (auto& Frame:State->Particles) RestoreParticle(Frame);
    State->Particles.Reset(); ParticleMaterials.Reset();
}

void UReditusAmpPresentationComponent::RestoreEnvironmentLights()
{
    if (!State.IsValid()) return;
    for (auto& Frame:State->EnvironmentLights)
        if (Frame.Light.IsValid() && FMath::IsNearlyEqual(Intensity(Frame.Light.Get()),Frame.Applied,0.001f))
            SetIntensity(Frame.Light.Get(),Frame.Original);
    State->EnvironmentLights.Reset(); State->HaveEnvironmentLights=false;
}

void UReditusAmpPresentationComponent::UpdateEnvironmentLights(float Strength)
{
    if (!DimEnvironmentLights) { RestoreEnvironmentLights(); return; }
    if (!State->HaveEnvironmentLights)
    {
        TSet<AActor*> Excluded; Excluded.Add(GetOwner());
        if (auto* Clock=GetOwner()->FindComponentByClass<UReditusATBComponent>())
            for (const auto& Unit:Clock->GetUnitStates()) if (IsValid(Unit.Unit)) Excluded.Add(Unit.Unit);
        Excluded.Add(Cast<AActor>(Object(GetOwner(),TEXT("currentSkill"))));
        for (TActorIterator<AActor> It(GetWorld()); It; ++It)
        {
            if (Excluded.Contains(*It) || It->IsA<APawn>()) continue;
            TInlineComponentArray<ULightComponentBase*> Lights(*It);
            for (auto* Light:Lights)
                if (Light && Light->Mobility!=EComponentMobility::Static &&
                    (Light->IsA<ULightComponent>() || Light->IsA<USkyLightComponent>()))
                {
                    FEnvironmentLightFrame Frame; Frame.Light=Light;
                    Frame.Original=Frame.Applied=Intensity(Light); State->EnvironmentLights.Add(Frame);
                }
        }
        State->HaveEnvironmentLights=true;
    }
    const float Multiplier=1.f-FMath::Clamp(EnvironmentLightDimming,0.f,0.9f)*Strength;
    for (auto& Frame:State->EnvironmentLights) if (Frame.Light.IsValid())
    {
        const float Current=Intensity(Frame.Light.Get());
        if (!FMath::IsNearlyEqual(Current,Frame.Applied,0.001f)) Frame.Original=Current;
        Frame.Applied=Frame.Original*Multiplier;
        SetIntensity(Frame.Light.Get(),Frame.Applied);
    }
}

void UReditusAmpPresentationComponent::RestoreCameraVisuals()
{
    if (!State.IsValid()) return;
    for (auto& Frame:State->Sprites) if (Frame.Sprite.IsValid())
        if (!Frame.Unit.IsValid() || ReadAmpFlag(Frame.Unit.Get(),TEXT("IsAmbushed"))==Frame.Ambushed)
            Frame.Sprite->SetRelativeRotation(Frame.Relative);
    State->Sprites.Reset(); State->HaveCamera=false; State->Bounds=FBox(ForceInit);
    AppliedOrbitDegrees=0.f;
}

void UReditusAmpPresentationComponent::RestoreVisuals()
{
    if (State.IsValid()) State->SpriteMask.Restore();
    RestoreCameraVisuals(); RestoreParticles(); RestoreEnvironmentLights();
}

void UReditusAmpPresentationComponent::ResetPresentation()
{
    RestoreVisuals(); PresentationAmount=0.f; AppliedOrbitDegrees=0.f; FocusUnit=nullptr;
    if (State.IsValid()) State->Blends=ReditusAmpPresentation::FBlendState();
    if (State.IsValid()) State->ActionStrength=ReditusAmpPresentation::FEnvelope();
    if (State.IsValid()) State->Camera.Abort();
    if (IsValid(WorldGrade)) WorldGrade->BlendWeight=0.f;
    if (IsValid(FocusLight)) FocusLight->SetVisibility(false);
}

void UReditusAmpPresentationComponent::ClearAmbushCue()
{
    if (State.IsValid()) State->ClearContactOverlay();
    AmbushCueAmount=0.f;
    if (IsValid(AmbushGrade)) AmbushGrade->BlendWeight=0.f;
    for (auto* Light:AmbushLights) if (IsValid(Light)) Light->DestroyComponent();
    AmbushLights.Reset(); AmbushElapsed=-1.f;
    AmbushContactEnemy.Reset();
}

void UReditusAmpPresentationComponent::ResetActionCameraHistory()
{
    ResetPresentation();
    if (State.IsValid()) State->Camera=ReditusAmpPresentation::FActionCamera();
}

bool UReditusAmpPresentationComponent::IsCinematicAction(const FReditusATBAction& Action)
{
    return Action.AmpCommitted>=2 && AmpCombatAction(Action);
}

bool UReditusAmpPresentationComponent::PrepareActionCamera(const FReditusATBAction& Action)
{
    if (!IsCinematicAction(Action) || !IsValid(Action.Unit) || Action.ActionToken==INDEX_NONE) return true;
    if (!State.IsValid()) State=MakeShared<FReditusAmpPresentationState>();
    if (!BattleCameraClass.IsValid()) BattleCameraClass.LoadSynchronous();
    if (!CanOrbitCamera()) { State->Camera.Abort(); return true; }
    return State->Camera.Prepare(Action.ActionToken,EnemyUnit(Action.Unit),Action.AmpCommitted);
}

void UReditusAmpPresentationComponent::PlayRearAmbushContactCue(AActor* Enemy)
{
    if (!EnableAmbushCue || !IsValid(Enemy) || !GetWorld()) return;
    if (AmbushContactEnemy.Get()==Enemy && AmbushElapsed>=0.f) return;
    ClearAmbushCue(); AmbushContactEnemy=Enemy; AmbushElapsed=0.f;
    auto* Light=NewObject<UPointLightComponent>(GetOwner(),NAME_None,RF_Transient);
    Light->SetMobility(EComponentMobility::Movable); GetOwner()->AddInstanceComponent(Light); Light->RegisterComponent();
    Light->SetWorldLocation(Enemy->GetActorLocation()+FVector(0,0,90));
    Light->SetLightColor(AmbushColor); Light->SetAttenuationRadius(FMath::Max(1.f,AmbushLightRadius));
    Light->SetCastShadows(false); AmbushLights.Add(Light);
    if (!IsValid(AmbushGrade))
    {
        AmbushGrade=NewObject<UPostProcessComponent>(GetOwner(),NAME_None,RF_Transient);
        AmbushGrade->bUnbound=true; AmbushGrade->Priority=110.f;
        AmbushGrade->Settings.bOverride_SceneColorTint=true;
        GetOwner()->AddInstanceComponent(AmbushGrade); AmbushGrade->RegisterComponent();
    }
    AmbushCueAmount=1.f;
    AmbushGrade->Settings.SceneColorTint=AmbushColor;
    AmbushGrade->BlendWeight=FMath::Clamp(AmbushTintStrength,0.f,0.8f);
    Light->SetIntensity(FMath::Max(0.f,AmbushLightIntensity));
    if (!State.IsValid()) State=MakeShared<FReditusAmpPresentationState>();
    FLinearColor OverlayColor=AmbushColor;
    OverlayColor.A=AmbushGrade->BlendWeight;
    State->SetContactOverlay(GetWorld(),OverlayColor);
}

void UReditusAmpPresentationComponent::UpdateAmbushCue(float DeltaTime)
{
    if (!EnableAmbushCue) { ClearAmbushCue(); return; }
    if (AmbushElapsed<0.f) return;
    AmbushElapsed+=FMath::Max(0.f,DeltaTime);
    const float Progress=AmbushElapsed/FMath::Max(0.1f,AmbushCueSeconds);
    if (Progress>=1.f) { ClearAmbushCue(); return; }
    AmbushCueAmount=FMath::Square(1.f-Progress);
    AmbushGrade->Settings.SceneColorTint=AmbushColor;
    AmbushGrade->BlendWeight=AmbushCueAmount*FMath::Clamp(AmbushTintStrength,0.f,0.8f);
    FLinearColor OverlayColor=AmbushColor;
    OverlayColor.A=AmbushGrade->BlendWeight;
    State->SetContactOverlay(GetWorld(),OverlayColor);
    for (auto* Light:AmbushLights) if (IsValid(Light)) Light->SetIntensity(FMath::Max(0.f,AmbushLightIntensity)*AmbushCueAmount);
}

void UReditusAmpPresentationComponent::TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* Function)
{
    Super::TickComponent(DeltaTime,TickType,Function);
    if (!State.IsValid()) State=MakeShared<FReditusAmpPresentationState>();
    if (!BattleCameraClass.IsValid()) BattleCameraClass.LoadSynchronous();
    UpdateAmbushCue(DeltaTime);
    if (!CanPresent()) { ResetPresentation(); return; }
    if (!CanOrbitCamera()) { RestoreCameraVisuals(); State->Camera.Abort(); }
    auto* Player=UGameplayStatics::GetPlayerController(this,0);
    auto* Clock=GetOwner()->FindComponentByClass<UReditusATBComponent>();
    if (State->Manager.Get()!=Player->PlayerCameraManager)
    {
        if (State->Manager.IsValid() && IsValid(Modifier)) State->Manager->RemoveCameraModifier(Modifier);
        Modifier=Cast<UReditusAmpCameraModifier>(Player->PlayerCameraManager->AddNewCameraModifier(UReditusAmpCameraModifier::StaticClass()));
        if (Modifier) Modifier->Presenter=this;
        State->Manager=Player->PlayerCameraManager;
    }
    const auto Units=Clock->GetUnitStates();
    AActor* Focus=nullptr; int32 Amp=0,ConfirmedAmp=0; bool Executing=false; int32 ExecutingToken=INDEX_NONE;
    for (const auto& Unit:Units) if (Unit.Phase==EReditusATBPhase::Executing)
    {
        Executing=true; FReditusATBAction Action;
        if (Clock->GetPendingAction(Unit.Unit,Action) && !Hack(Action))
        {
            Focus=Unit.Unit; Amp=Action.bManagedEnemyAmp ? Action.EnemyAmpBeat : Action.AmpCommitted; ExecutingToken=Action.ActionToken;
            if (AmpCombatAction(Action)) ConfirmedAmp=ReditusAmpPresentation::ConfirmedEffectTier(Action.AmpCommitted,Action.bExecutionDispatched,
                State->Camera.Active && State->Camera.ActionToken==Action.ActionToken);
        }
        break;
    }
    if (!Executing)
    {
        auto* Command=Cast<AActor>(Object(GetOwner(),TEXT("ATBCommandUnit")));
        if (IsValid(Command) && Clock->CanIssueCommands(Command))
        { Focus=Command; Amp=Number(Command,TEXT("CurrentAmpPointsInPlay")); }
        if (Amp<=0) for (const auto& Unit:Units) if (Unit.Phase==EReditusATBPhase::Preparing || Unit.Phase==EReditusATBPhase::Queued)
        {
            FReditusATBAction Action;
            if (Clock->GetPendingAction(Unit.Unit,Action) && Action.AmpCommitted>0 && !Hack(Action))
            { Focus=Unit.Unit; Amp=Action.AmpCommitted; break; }
        }
    }
    Amp=FMath::Clamp(Amp,0,3);
    if (Amp>0 && Focus!=FocusUnit) { RestoreParticles(); FocusUnit=Focus; }
    State->Blends.Advance(Amp,DeltaTime,BlendInSeconds,BlendOutSeconds);
    const float WorldTarget=ConfirmedAmp/3.f;
    State->ActionStrength.Advance(WorldTarget,DeltaTime,WorldTarget>State->ActionStrength.Value ? BlendInSeconds : BlendOutSeconds);
    State->Camera.Advance(ExecutingToken,DeltaTime,State->Camera.AmpLevel==2 ? Level2OrbitSeconds : OrbitSeconds,CameraReturnSeconds);
    if (State->Camera.Amount.Value<=0.f && State->HaveCamera) RestoreCameraVisuals();
    PresentationAmount=State->ActionStrength.Value;
    const float AuraAmount=State->Blends.Strength.Value;
    if (Amp<=0 && AuraAmount<0.001f && PresentationAmount<0.001f && State->Camera.Amount.Value<=0.f) { ResetPresentation(); return; }
    if (!IsValid(FocusUnit) && State->Camera.Amount.Value<=0.f) { ResetPresentation(); return; }

    if (!IsValid(WorldGrade))
    {
        WorldGrade=NewObject<UPostProcessComponent>(GetOwner(),NAME_None,RF_Transient);
        WorldGrade->bUnbound=true; WorldGrade->Priority=100.f;
        WorldGrade->Settings.bOverride_BloomIntensity=true;
        if (auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Reditus/AMP/M_AMPBackdrop.M_AMPBackdrop")))
        {
            if (auto* Backdrop=UMaterialInstanceDynamic::Create(Material,WorldGrade))
            {
                State->Backdrop=Backdrop;
                Backdrop->SetScalarParameterValue(TEXT("CombatantStencil"),ReditusAmpPresentation::FSpriteMask::Stencil);
                WorldGrade->Settings.WeightedBlendables.Array.Emplace(1.f,Backdrop);
            }
        }
        GetOwner()->AddInstanceComponent(WorldGrade); WorldGrade->RegisterComponent();
    }
    WorldGrade->Settings.BloomIntensity=FMath::Max(0.f,AmpBloomIntensity);
    WorldGrade->BlendWeight=PresentationAmount;

    // BlendWeight already eases the material from its neutral default. Applying
    // the envelope to its scalar too would dim twice as slowly at low tiers.
    const float Dimming=ReditusAmpPresentation::BackdropDimming(WorldDimming,ExposureReductionStops);
    static const auto* CustomDepth=IConsoleManager::Get().FindConsoleVariable(TEXT("r.CustomDepth"));
    if (PresentationAmount>0.f && Dimming>0.f && State->Backdrop.IsValid() && CustomDepth && CustomDepth->GetInt()==3)
    {
        auto IncludeUnit=[this](AActor* Unit)
        {
            if (!IsValid(Unit) || Unit->IsHidden()) return;
            TInlineComponentArray<UPrimitiveComponent*> Parts(Unit);
            for (auto* Part:Parts)
                if (Part->IsRegistered() && Part->IsVisible() && !Part->bHiddenInGame &&
                    (Part->IsA<UPaperFlipbookComponent>() || Part->IsA<UPaperSpriteComponent>()))
                    State->SpriteMask.Include(Part);
        };
        for (const auto& Unit:Units) IncludeUnit(Unit.Unit);
        for (const auto& Unit:FocusCombatants) IncludeUnit(Unit.Get());
    }
    else State->SpriteMask.Restore();
    if (auto* Backdrop=State->Backdrop.Get())
        Backdrop->SetScalarParameterValue(TEXT("BackdropDimming"),State->SpriteMask.HasSprites() ? Dimming : 0.f);
    UpdateEnvironmentLights(PresentationAmount);
    if (!IsValid(FocusLight))
    {
        FocusLight=NewObject<UPointLightComponent>(GetOwner(),NAME_None,RF_Transient);
        FocusLight->SetMobility(EComponentMobility::Movable);
        GetOwner()->AddInstanceComponent(FocusLight); FocusLight->RegisterComponent();
    }
    FocusLight->SetVisibility(PresentationAmount>0.f); FocusLight->SetCastShadows(LocalLightShadows);
    FocusLight->SetLightColor(LocalLightColor); FocusLight->SetAttenuationRadius(FMath::Max(1.f,LocalLightRadius));
    FocusLight->SetIntensity(FMath::Max(0.f,LocalLightIntensity)*PresentationAmount);
    const FVector FocusPosition=IsValid(FocusUnit) ? FocusUnit->GetActorLocation() : State->Pivot;
    const FVector TowardCamera=(Player->PlayerCameraManager->GetCameraLocation()-FocusPosition).GetSafeNormal2D();
    FocusLight->SetWorldLocation(FocusPosition+FVector(0,0,80)+TowardCamera*FMath::Clamp(LocalLightRadius*0.25f,60.f,250.f));

    FBox Bounds(ForceInit);
    for (const auto& Unit:Units) if (IsValid(Unit.Unit))
    {
        auto* Sprite=Visual(Unit.Unit);
        if (auto* Primitive=Cast<UPrimitiveComponent>(Sprite)) Bounds+=Primitive->Bounds.GetBox();
        else Bounds+=Unit.Unit->GetActorLocation();
        if (State->Camera.Amount.Value>0.f && Sprite && !State->Sprites.ContainsByPredicate([&](const FSpriteFrame& F) { return F.Sprite.Get()==Sprite; }))
        {
            FSpriteFrame Frame; Frame.Sprite=Sprite; Frame.Unit=Unit.Unit; Frame.Ambushed=ReadAmpFlag(Unit.Unit,TEXT("IsAmbushed"));
            Frame.Relative=Sprite->GetRelativeRotation(); Frame.World=Sprite->GetComponentRotation(); State->Sprites.Add(Frame);
        }
    }
    // Snapshot framing once: rotating sprites changes their world AABBs, which
    // otherwise feeds back into the camera pivot and causes visible stepping.
    if (State->Camera.Amount.Value>0.f && !State->Bounds.IsValid && Bounds.IsValid) { State->Bounds=Bounds; State->Pivot=Bounds.GetCenter(); }
    for (auto& Frame:State->Sprites) if (Frame.Sprite.IsValid())
    {
        const bool Ambushed=Frame.Unit.IsValid() && ReadAmpFlag(Frame.Unit.Get(),TEXT("IsAmbushed"));
        if (Ambushed!=Frame.Ambushed)
        {
            // ATB recovery deliberately turns the enemy back toward the
            // party. Keep that new authored facing when the orbit ends.
            Frame.Relative=Frame.Sprite->GetRelativeRotation(); Frame.World=Frame.Sprite->GetComponentRotation(); Frame.Ambushed=Ambushed;
        }
    }
    if (FaceBattleSprites && State->HaveCamera)
    {
        for (const auto& Frame:State->Sprites) if (Frame.Sprite.IsValid())
        {
            FRotator Rotation=Frame.World;
            Rotation.Yaw+=FMath::FindDeltaAngleDegrees(State->InitialCameraYaw,State->CameraYaw);
            Frame.Sprite->SetWorldRotation(Rotation);
        }
    }
    else if (!FaceBattleSprites)
    {
        for (const auto& Frame:State->Sprites) if (Frame.Sprite.IsValid()) Frame.Sprite->SetRelativeRotation(Frame.Relative);
    }

    auto* Particle=Cast<UParticleSystemComponent>(Object(FocusUnit,TEXT("AmpParticle")));
    FReditusATBAction Pending;
    if (!Particle && Clock->GetPendingAction(FocusUnit,Pending)) Particle=Pending.ManagedEnemyAmpParticle.Get();
    int32 ParticleIndex=State->Particles.IndexOfByPredicate([&](const FParticleFrame& F) { return F.Particle.Get()==Particle; });
    if (IsValid(Particle) && ParticleIndex!=INDEX_NONE)
    {
        auto& Frame=State->Particles[ParticleIndex];
        bool Changed=Frame.Template.Get()!=Particle->Template || Frame.Materials.Num()!=Particle->GetNumMaterials();
        for (int32 I=0; !Changed && I<Frame.Materials.Num(); ++I)
            Changed=Particle->GetMaterial(I)!=(Frame.Applied[I].IsValid() ? Frame.Applied[I].Get() : Frame.Materials[I].Get());
        if (Changed)
        {
            RestoreParticle(Frame);
            for (const auto& MID:Frame.Applied) ParticleMaterials.Remove(MID.Get());
            State->Particles.RemoveAt(ParticleIndex); ParticleIndex=INDEX_NONE;
        }
    }
    if (IsValid(Particle) && ParticleIndex==INDEX_NONE)
    {
        FParticleFrame Frame; Frame.Particle=Particle; Frame.Template=Particle->Template;
        Frame.Scale=Frame.AppliedScale=Particle->GetRelativeScale3D();
        for (int32 I=0; I<Particle->GetNumMaterials(); ++I)
        {
            auto* Material=Particle->GetMaterial(I); Frame.Materials.Emplace(Material); Frame.Applied.Add(nullptr);
            float Original=1.f;
            if (Material && Material->GetScalarParameterValue(FMaterialParameterInfo(BrightnessParameter),Original))
                if (auto* MID=Particle->CreateDynamicMaterialInstance(I,Material)) { ParticleMaterials.Add(MID); Frame.Applied[I]=MID; }
        }
        State->Particles.Add(MoveTemp(Frame));
    }
    const float Brightness=FMath::Lerp(1.f,FMath::Clamp(ParticleBrightness,1.f,12.f),FMath::Pow(AuraAmount,1.25f));
    for (auto* MID:ParticleMaterials) if (IsValid(MID)) MID->SetScalarParameterValue(BrightnessParameter,Brightness);
    for (auto& Frame:State->Particles) if (Frame.Particle.IsValid())
    {
        if (!Frame.Particle->GetRelativeScale3D().Equals(Frame.AppliedScale)) Frame.Scale=Frame.Particle->GetRelativeScale3D();
        Frame.AppliedScale=Frame.Scale*(1.f+FMath::Clamp(ParticleScaleBoost,0.f,1.f)*AuraAmount);
        Frame.Particle->SetRelativeScale3D(Frame.AppliedScale);
    }
}

void UReditusAmpPresentationComponent::EndPlay(const EEndPlayReason::Type Reason)
{
    ResetPresentation();
    ClearAmbushCue();
    if (IsValid(AmbushGrade)) AmbushGrade->DestroyComponent();
    if (IsValid(Modifier)) { Modifier->Presenter=nullptr; if (State.IsValid() && State->Manager.IsValid()) State->Manager->RemoveCameraModifier(Modifier); }
    if (IsValid(WorldGrade)) WorldGrade->DestroyComponent();
    if (IsValid(FocusLight)) FocusLight->DestroyComponent();
    Super::EndPlay(Reason);
}
