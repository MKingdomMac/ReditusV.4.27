#include "ReditusObservatory.h"
#include "Components/PostProcessComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/TriggerVolume.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

AReditusObservatory::AReditusObservatory()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PostPhysics;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Landing"));
    RootComponent->SetMobility(EComponentMobility::Static);
    Foundation = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Foundation"));
    Chamber = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Chamber"));
    Furnishings = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Furnishings"));
    Details = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Details"));
    for (auto* Part : {Foundation, Chamber, Furnishings, Details})
    {
        Part->SetupAttachment(RootComponent);
        Part->SetMobility(EComponentMobility::Static);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCollisionProfileName(Part == Details ? TEXT("NoCollision") : TEXT("BlockAll"));
        Part->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
        Part->SetCastShadow(false);
        Part->SetHiddenInGame(Part != Foundation);
        // Only the steps need a depth test against the sloping desert floor.
        Part->SetCustomDepthStencilValue(Part == Foundation ? 232 : 233);
    }
    Surround = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Town outside"));
    Surround->SetupAttachment(RootComponent);
    Surround->bUnbound = true;
    Surround->bEnabled = false;
    Surround->Priority = 70.f;
    // Restore the blue channel lost to the outdoor desert tint while inside.
    Surround->Settings.bOverride_SceneColorTint = true;
    Surround->Settings.SceneColorTint = FLinearColor::White;
    Surround->Settings.bOverride_BloomIntensity = true;
    Surround->Settings.BloomIntensity = .3f;
    Surround->Settings.bOverride_LensFlareIntensity = true;
    Surround->Settings.LensFlareIntensity = 0.f;

    auto* Fill = CreateDefaultSubobject<UPointLightComponent>(TEXT("Window light"));
    Fill->SetupAttachment(RootComponent);
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetRelativeLocation(FVector(-15.f, 185.f, 155.f));
    Fill->SetCastShadows(false);
    Fill->bUseInverseSquaredFalloff = false;
    Fill->SetAttenuationRadius(510.f);
    Fill->SetIntensity(2.5f);
    Fill->SetLightColor(FLinearColor(1.f, .82f, .68f));
    Fill->SetVisibility(false);
}

void AReditusObservatory::BeginPlay()
{
    Super::BeginPlay();
    if (!IsValid(Exterior) || !IsValid(Threshold) || !Chamber->GetStaticMesh())
    {
        SetActorTickEnabled(false);
        return;
    }
    if (TownShade)
    {
        Shade = UMaterialInstanceDynamic::Create(TownShade, this);
        Shade->SetScalarParameterValue(TEXT("Dusk"), 1.f);
        Surround->Settings.AddBlendable(Shade, 1.f);
    }
    MaskGlint(GetWorld()->GetFirstPlayerController());
}

// The quest owns the glint's collected/available state. Only mask it for the outside view.
void AReditusObservatory::MaskGlint(APlayerController* Controller)
{
    if (!IsValid(SearchGlint) || Controller == MaskOwner.Get()) return;
    if (MaskOwner.IsValid()) MaskOwner->HiddenActors.RemoveSingle(SearchGlint);
    MaskOwner.Reset();
    if (Controller && !Controller->HiddenActors.Contains(SearchGlint))
    {
        Controller->HiddenActors.Add(SearchGlint);
        MaskOwner = Controller;
    }
}

void AReditusObservatory::Reveal(bool Inside)
{
    bOpen = Inside;
    for (auto* Part : {Chamber, Furnishings, Details})
    {
        Part->SetHiddenInGame(!Inside);
        Part->SetRenderCustomDepth(Inside);
    }
    Foundation->SetRenderCustomDepth(Inside);
    if (auto* Fill = FindComponentByClass<UPointLightComponent>()) Fill->SetVisibility(Inside);
    if (IsValid(Exterior)) Exterior->SetActorHiddenInGame(Inside);
}

void AReditusObservatory::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    APlayerController* PC = GetWorld()->GetFirstPlayerController();
    APawn* Pawn = PC ? PC->GetPawn() : nullptr;
    // Check the player's position as well as the original Level Blueprint overlaps.
    // This also handles restoring a save inside and ignores companions crossing the door.
    const bool Inside = IsValid(Pawn) && IsValid(Threshold) &&
        Threshold->EncompassesPoint(Pawn->GetActorLocation(), bOpen ? 12.f : 0.f);
    if (Inside != bOpen) Reveal(Inside);
    if (IsValid(Exterior) && Exterior->IsHidden() != Inside) Exterior->SetActorHiddenInGame(Inside);
    MaskGlint(Inside ? nullptr : PC);

    const bool ViewingRoom = Inside && PC->GetViewTarget() == Pawn && !Pawn->IsHidden();
    const float Target = ViewingRoom ? 1.f : 0.f;
    if (!Shade || Fade == Target) return;
    Fade = FMath::FInterpConstantTo(Fade, Target, DeltaSeconds, 4.5f);
    Surround->BlendWeight = FMath::SmoothStep(0.f, 1.f, Fade);
    Surround->bEnabled = Fade > 0.f;
}

void AReditusObservatory::EndPlay(const EEndPlayReason::Type Reason)
{
    MaskGlint(nullptr);
    Surround->bEnabled = false;
    if (bOpen && IsValid(Exterior)) Exterior->SetActorHiddenInGame(false);
    Super::EndPlay(Reason);
}
