#include "ReditusEliteAuraComponent.h"
#include "../ReditusEnemyRuntimeLibrary.h"
#include "Engine/DataTable.h"
#include "PaperFlipbookComponent.h"
#include "PaperFlipbook.h"
#include "PaperSprite.h"
#include "PaperSpriteComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"

UReditusEliteAuraComponent::UReditusEliteAuraComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
    bTickInEditor = true;
    AuraMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Reditus/Overworld/M_EliteAura.M_EliteAura")));
    EnemyDefinitions = TSoftObjectPtr<UDataTable>(FSoftObjectPath(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Enemies.DT_Enemies")));
}

bool UReditusEliteAuraComponent::IsEliteEncounter() const
{
    return IsElite || UReditusEnemyRuntimeLibrary::IsEncounterElite(GetOwner(),EnemyDefinitions.LoadSynchronous());
}

void UReditusEliteAuraComponent::RefreshAura()
{
    AActor* Owner = GetOwner();
    if (IsTemplate() || !IsValid(Owner) || !GetWorld()) return;
    UPaperFlipbookComponent* Source = nullptr;
    TInlineComponentArray<UPaperFlipbookComponent*> Sprites(Owner);
    for (auto* Sprite : Sprites)
        if (Sprite->GetFName() == SpriteComponentName) { Source = Sprite; break; }
    const bool Visible = IsEliteEncounter() && Source && Source->IsVisible() && !Owner->IsHidden() && Source->GetFlipbook();
    if (!Visible) { if (Aura) Aura->SetVisibility(false); return; }
    UPaperSprite* Frame=Source->GetFlipbook()->GetSpriteAtTime(Source->GetPlaybackPosition(),true);
    auto* Material = AuraMaterial.LoadSynchronous();
    UTexture2D* Texture=Frame ? Frame->GetBakedTexture() : nullptr;
    if (!Material || !Texture || Frame->BakedRenderData.Num()==0) { if (Aura) Aura->SetVisibility(false); return; }
    if (!Aura)
    {
        Aura = NewObject<UPaperSpriteComponent>(Owner, NAME_None, RF_Transient | RF_TextExportTransient);
        Aura->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Aura->SetGenerateOverlapEvents(false);
        Aura->SetCanEverAffectNavigation(false);
        Aura->SetCastShadow(false);
        Aura->SetupAttachment(Source);
        Aura->RegisterComponent();
    }
    if (!DynamicMaterial || AppliedMaterial.Get() != Material)
    {
        DynamicMaterial = UMaterialInstanceDynamic::Create(Material, this);
        AppliedMaterial = Material;
        Aura->SetMaterial(0, DynamicMaterial);
    }
    DynamicMaterial->SetVectorParameterValue(TEXT("AuraColor"), AuraColor);
    DynamicMaterial->SetScalarParameterValue(TEXT("AuraOpacity"), FMath::Clamp(AuraOpacity, 0.f, 1.f));
    const float LegacyWidth=FMath::Clamp(AuraScale,1.f,2.f)/1.14f;
    const float Width=FMath::Clamp(OutlineWidth,.5f,8.f)*LegacyWidth,Glow=FMath::Clamp(GlowWidth,0.f,16.f)*LegacyWidth;
    const int32 Padding=FMath::CeilToInt(Width+Glow)+1;
    if (CachedPadding!=Padding) {FrameGeometry.Empty();CachedPadding=Padding;}
    UPaperSprite*& Geometry=FrameGeometry.FindOrAdd(Frame);
    if (!Geometry) Geometry=CreateOutlineGeometry(Frame,float(Padding),this);
    if (!Geometry) {Aura->SetVisibility(false);return;}
    Aura->SetSprite(Geometry);Aura->SetRelativeScale3D(FVector::OneVector);Aura->SetRelativeLocation(FVector::ZeroVector);
    Aura->SetHiddenInGame(Source->bHiddenInGame);
    FVector2D Min(1,1),Max(0,0);
    for (const auto& V:Frame->BakedRenderData) {Min.X=FMath::Min(Min.X,V.Z);Min.Y=FMath::Min(Min.Y,V.W);Max.X=FMath::Max(Max.X,V.Z);Max.Y=FMath::Max(Max.Y,V.W);}
    DynamicMaterial->SetTextureParameterValue(TEXT("AuraTexture"),Texture);
    DynamicMaterial->SetVectorParameterValue(TEXT("FrameUVMin"),FLinearColor(Min.X,Min.Y,0,0));
    DynamicMaterial->SetVectorParameterValue(TEXT("FrameUVMax"),FLinearColor(Max.X,Max.Y,0,0));
    FIntPoint TextureSize(Texture->GetSizeX(), Texture->GetSizeY());
    // Headless editor runs can load sprite frames without platform texture data.
    if (TextureSize.X <= 0 || TextureSize.Y <= 0)
    {
        TextureSize = Texture->GetImportedSize();
    }
    if (TextureSize.X <= 0 || TextureSize.Y <= 0)
    {
        Aura->SetVisibility(false);
        return;
    }
    DynamicMaterial->SetVectorParameterValue(TEXT("TexelSize"),FLinearColor(1.f/TextureSize.X,1.f/TextureSize.Y,0,0));
    DynamicMaterial->SetScalarParameterValue(TEXT("OutlineWidth"),Width);DynamicMaterial->SetScalarParameterValue(TEXT("GlowWidth"),Glow);
    const float Pulse = 1.f + FMath::Clamp(PulseAmount, 0.f, .25f) * FMath::Sin(GetWorld()->GetTimeSeconds() * FMath::Max(0.f, PulseSpeed));
    DynamicMaterial->SetScalarParameterValue(TEXT("AuraBrightness"),FMath::Max(0.f,AuraBrightness)*Pulse);
    if (const auto* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0))
    {
        const FVector Normal = Source->GetRightVector();
        const float Side = FVector::DotProduct(Camera->GetCameraLocation() - Source->GetComponentLocation(), Normal) >= 0.f ? 1.f : -1.f;
        Aura->SetWorldLocation(Source->GetComponentLocation() - Normal * Side * 1.5f);
    }
    // Sort the silhouette behind the original without changing the source material or transform.
    Aura->SetTranslucentSortPriority(Source->TranslucencySortPriority - 1);
    Aura->SetVisibility(true);
}

bool UReditusEliteAuraComponent::IsAuraVisible() const { return Aura && Aura->IsVisible(); }

void UReditusEliteAuraComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Function)
{
    Super::TickComponent(DeltaTime, TickType, Function);
    RefreshAura();
}

void UReditusEliteAuraComponent::OnUnregister()
{
    if (Aura) { Aura->DestroyComponent(); Aura = nullptr; }
    DynamicMaterial = nullptr;
    AppliedMaterial.Reset();
    FrameGeometry.Empty();CachedPadding=-1;
    Super::OnUnregister();
}
