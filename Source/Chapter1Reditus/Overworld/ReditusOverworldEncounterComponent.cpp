#include "ReditusOverworldEncounterComponent.h"
#include "ReditusDefenseEncounter.h"
#include "../Presentation/ReditusAmpPresentationComponent.h"
#include "AIController.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PrimitiveComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInterface.h"
#include "BrainComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISense_Sight.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

namespace
{
    bool Flag(const UObject* Object,FName Name)
    { const auto* P=IsValid(Object) ? FindFProperty<FBoolProperty>(Object->GetClass(),Name) : nullptr; return P && P->GetPropertyValue_InContainer(Object); }
    void SetFlag(UObject* Object,FName Name,bool Value)
    { if (auto* P=IsValid(Object) ? FindFProperty<FBoolProperty>(Object->GetClass(),Name) : nullptr) P->SetPropertyValue_InContainer(Object,Value); }
    void PlayContactCue(AActor* Enemy)
    {
        auto* Player=UGameplayStatics::GetPlayerController(Enemy,0);
        auto* Property=Player ? FindFProperty<FObjectPropertyBase>(Player->GetClass(),TEXT("battleController")) : nullptr;
        auto* Controller=Property ? Cast<AActor>(Property->GetObjectPropertyValue_InContainer(Player)) : nullptr;
        if (auto* Presenter=Controller ? Controller->FindComponentByClass<UReditusAmpPresentationComponent>() : nullptr)
            Presenter->PlayRearAmbushContactCue(Enemy);
    }

    struct FSpawnLevels
    {
        int32 Minimum=MAX_int32,Maximum=0;
        void Add(int32 N) { if (N>0) { Minimum=FMath::Min(Minimum,N);Maximum=FMath::Max(Maximum,N); } }
    };
    void ScanSpawnLevels(const FProperty* P,const void* Data,FSpawnLevels& Out,int32 Depth=0)
    {
        if (!P || !Data || Depth>8) return;
        if (const auto* Number=CastField<FNumericProperty>(P))
        {
            FString Name=P->GetName().ToLower();Name.ReplaceInline(TEXT(" "),TEXT(""));
            for (const TCHAR* Stem:{TEXT("level"),TEXT("enemylevel"),TEXT("minlevel"),TEXT("maxlevel"),TEXT("minimumlevel"),TEXT("maximumlevel")})
                if (Name==Stem || Name.StartsWith(FString(Stem)+TEXT("_")))
                { Out.Add(Number->IsInteger() ? int32(Number->GetSignedIntPropertyValue(Data)) : FMath::RoundToInt(Number->GetFloatingPointPropertyValue(Data)));break; }
        }
        else if (const auto* Struct=CastField<FStructProperty>(P))
        {
            for (TFieldIterator<FProperty> It(Struct->Struct);It;++It) ScanSpawnLevels(*It,It->ContainerPtrToValuePtr<void>(Data),Out,Depth+1);
        }
        else if (const auto* Array=CastField<FArrayProperty>(P))
        {
            FScriptArrayHelper Entries(Array,Data);
            for (int32 I=0;I<Entries.Num();++I) ScanSpawnLevels(Array->Inner,Entries.GetRawPtr(I),Out,Depth+1);
        }
        else if (const auto* Map=CastField<FMapProperty>(P))
        {
            FScriptMapHelper Entries(Map,Data);
            for (int32 I=0;I<Entries.GetMaxIndex();++I) if (Entries.IsValidIndex(I)) ScanSpawnLevels(Map->ValueProp,Entries.GetValuePtr(I),Out,Depth+1);
        }
    }
    FSpawnLevels SpawnLevels(const UObject* Object,FName Field)
    {
        FSpawnLevels Out;
        const auto* P=IsValid(Object) ? FindFProperty<FArrayProperty>(Object->GetClass(),Field) : nullptr;
        if (P) ScanSpawnLevels(P,P->ContainerPtrToValuePtr<void>(Object),Out);
        return Out;
    }
}

UReditusOverworldEncounterComponent::UReditusOverworldEncounterComponent()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickInterval=0.03f;
    PrimaryComponentTick.TickGroup=TG_PostPhysics;
}

void UReditusOverworldEncounterComponent::BeginPlay()
{
    Super::BeginPlay();
    if (!GetOwner() || !GetWorld() || !GetWorld()->IsGameWorld()) return;
    LevelText=NewObject<UTextRenderComponent>(GetOwner(),TEXT("ReditusEnemyLevel"),RF_Transient);
    LevelText->SetupAttachment(GetOwner()->GetRootComponent());
    LevelText->SetHorizontalAlignment(EHTA_Center);
    LevelText->SetVerticalAlignment(EVRTA_TextBottom);
    LevelText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    LevelText->SetCastShadow(false);
    if (auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/DefaultTextMaterialTranslucent.DefaultTextMaterialTranslucent"))) LevelText->SetTextMaterial(Material);
    LevelText->RegisterComponent();
    UpdateLevelLabel();
}

int32 UReditusOverworldEncounterComponent::GetEncounterLevel() const
{
    int32 Minimum=0,Maximum=0;GetEncounterLevelRange(Minimum,Maximum);return Maximum;
}
bool UReditusOverworldEncounterComponent::GetEncounterLevelRange(int32& Minimum,int32& Maximum) const
{
    if (LevelOverride>0) { Minimum=Maximum=LevelOverride;return true; }
    auto Levels=SpawnLevels(GetOwner(),TEXT("TableEnemySpawns"));
    if (Levels.Maximum<=0) Levels=SpawnLevels(GetOwner(),TEXT("enemyList"));
    const auto* P=GetOwner() ? FindFProperty<FObjectPropertyBase>(GetOwner()->GetClass(),TEXT("battle")) : nullptr;
    const UObject* Battle=P ? P->GetObjectPropertyValue_InContainer(GetOwner()) : nullptr;
    if (Levels.Maximum<=0) Levels=SpawnLevels(Battle,TEXT("Table Enemy Spawns"));
    if (Levels.Maximum<=0) Levels=SpawnLevels(Battle,TEXT("enemyList"));
    Minimum=Levels.Maximum>0 ? Levels.Minimum : 0;Maximum=Levels.Maximum;return Maximum>0;
}

void UReditusOverworldEncounterComponent::UpdateLevelLabel()
{
    if (!LevelText || !GetOwner()) return;
    auto* Camera=UGameplayStatics::GetPlayerCameraManager(this,0);
    const auto* Controller=UGameplayStatics::GetPlayerController(this,0);
    const auto* State=Controller ? FindFProperty<FByteProperty>(Controller->GetClass(),TEXT("gameState")) : nullptr;
    const bool Exploring=!State || (State->Enum && State->GetPropertyValue_InContainer(Controller)==State->Enum->GetValueByNameString(TEXT("NewEnumerator0")));
    const auto* PlayerPawn=Controller ? Controller->GetPawn() : nullptr;
    const FVector Viewer=PlayerPawn ? PlayerPawn->GetActorLocation() : (Camera ? Camera->GetCameraLocation() : FVector::ZeroVector);
    const bool Near=Camera && (LevelLabelDistance<=0 || FVector::DistSquared2D(Viewer,GetOwner()->GetActorLocation())<=FMath::Square(LevelLabelDistance));
    LevelText->SetVisibility(ShowLevelLabel && Exploring && Near && !GetOwner()->IsHidden());
    if (!LevelText->IsVisible()) return;
    const int32 Level=GetEncounterLevel();
    if (LastDisplayedLevel!=Level)
    {
        LevelText->SetText(Level<=0 ? NSLOCTEXT("ReditusOverworld","UnknownEnemyLevel","Lv. ?") :
            FText::Format(NSLOCTEXT("ReditusOverworld","EnemyLevel","Lv. {0}"),FText::AsNumber(Level)));
        LastDisplayedLevel=Level;
    }
    FVector Position=GetOwner()->GetActorLocation();
    const auto* SpriteProperty=FindFProperty<FObjectPropertyBase>(GetOwner()->GetClass(),TEXT("Pixel2D"));
    const auto* Sprite=SpriteProperty ? Cast<UPrimitiveComponent>(SpriteProperty->GetObjectPropertyValue_InContainer(GetOwner())) : nullptr;
    if (Sprite) { Position=Sprite->Bounds.Origin;Position.Z+=Sprite->Bounds.BoxExtent.Z; }
    else { FVector Centre,Extent;GetOwner()->GetActorBounds(true,Centre,Extent);Position.Z=Centre.Z+Extent.Z; }
    Position.Z+=LevelLabelHeight;
    LevelText->SetWorldLocationAndRotation(Position,(Camera->GetCameraLocation()-Position).Rotation());
    LevelText->SetWorldSize(LevelLabelSize);
    LevelText->SetTextRenderColor(LevelLabelColor);
}

bool UReditusOverworldEncounterComponent::IsInsideRearApproach(FVector Enemy,FVector Forward,FVector Player,
    float Range,float HalfAngle,float Height)
{
    const FVector Offset=Player-Enemy;
    if (FMath::Abs(Offset.Z)>FMath::Max(0.f,Height) || Offset.SizeSquared2D()>FMath::Square(FMath::Max(0.f,Range))) return false;
    const FVector Direction=Offset.GetSafeNormal2D(), Facing=Forward.GetSafeNormal2D();
    if (Direction.IsNearlyZero() || Facing.IsNearlyZero()) return false;
    return FVector::DotProduct(-Facing,Direction)>=FMath::Cos(FMath::DegreesToRadians(FMath::Clamp(HalfAngle,1.f,89.f)));
}

FVector UReditusOverworldEncounterComponent::Facing() const
{
    const FVector Velocity=GetOwner()->GetVelocity().GetSafeNormal2D();
    if (!Velocity.IsNearlyZero()) return Velocity;
    return LastMovingFacing.IsNearlyZero() ? GetOwner()->GetActorForwardVector() : LastMovingFacing;
}

bool UReditusOverworldEncounterComponent::DirectRearApproach(AActor* Player) const
{
    if (!Enabled || !IsValid(Player) || !IsValid(GetOwner()) || !IsInsideRearApproach(GetOwner()->GetActorLocation(),Facing(),
        Player->GetActorLocation(),RearApproachRange,RearHalfAngleDegrees,MaximumHeightDifference)) return false;
    if (!RequireClearPath || !GetWorld()) return true;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ReditusRearApproach),false,GetOwner());
    Query.AddIgnoredActor(Player);
    FHitResult Hit;
    return !GetWorld()->LineTraceSingleByChannel(Hit,GetOwner()->GetActorLocation()+FVector(0,0,30),
        Player->GetActorLocation()+FVector(0,0,30),ECC_Visibility,Query);
}

bool UReditusOverworldEncounterComponent::IsRearAmbush(AActor* Player) const
{
    if (!Player) Player=UGameplayStatics::GetPlayerPawn(this,0);
    if (DirectRearApproach(Player)) return true;
    // A turn at contact may use a recent rear approach, never a distant/stale overlap.
    if (!Enabled || !IsValid(Player) || LastRearPlayer.Get()!=Player || !GetWorld()
        || GetWorld()->GetTimeSeconds()-LastRearTime>FMath::Clamp(RearApproachGraceSeconds,0.f,0.5f)) return false;
    const FVector Offset=Player->GetActorLocation()-GetOwner()->GetActorLocation();
    if (Offset.SizeSquared2D()>FMath::Square(FMath::Max(0.f,RearApproachRange))
        || FMath::Abs(Offset.Z)>FMath::Max(0.f,MaximumHeightDifference)) return false;
    if (RequireClearPath)
    {
        FCollisionQueryParams Query(SCENE_QUERY_STAT(ReditusRearGrace),false,GetOwner()); Query.AddIgnoredActor(Player);
        FHitResult Hit;
        if (GetWorld()->LineTraceSingleByChannel(Hit,GetOwner()->GetActorLocation()+FVector(0,0,30),
            Player->GetActorLocation()+FVector(0,0,30),ECC_Visibility,Query)) return false;
    }
    return true;
}

bool UReditusOverworldEncounterComponent::CanStartEncounter(AActor* Player) const
{
    auto* Controller=UGameplayStatics::GetPlayerController(this,0);
    if (!Controller || Controller->GetPawn()!=Player || Flag(Controller,TEXT("isInputBlocked")) || Flag(GetOwner(),TEXT("isStartingBattle"))) return false;
    const auto* State=FindFProperty<FByteProperty>(Controller->GetClass(),TEXT("gameState"));
    // E_GameState's authored Explore entry is NewEnumerator0 (do not rely on its display text).
    return State && State->Enum && State->GetPropertyValue_InContainer(Controller)==State->Enum->GetValueByNameString(TEXT("NewEnumerator0"));
}

bool UReditusOverworldEncounterComponent::TryStartRearAmbush()
{
    auto* Player=UGameplayStatics::GetPlayerPawn(this,0);
    if (EncounterRequested || !AutoStartRearEncounter || !CanStartEncounter(Player) || !IsRearAmbush(Player)) return false;
    UFunction* Entry=GetOwner()->FindFunction(TEXT("Ambushed"));
    if (!Entry) return false;
    EncounterRequested=true;
    SetFlag(GetOwner(),TEXT("IsAmbushed"),true);
    PlayContactCue(GetOwner());
    FStructOnScope Args(Entry);
    GetOwner()->ProcessEvent(Entry,Args.GetStructMemory());
    // An unavailable battle definition can refuse entry without permanently silencing this enemy.
    EncounterRequested=Flag(GetOwner(),TEXT("isStartingBattle"));
    return EncounterRequested;
}

void UReditusOverworldEncounterComponent::TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* Function)
{
    Super::TickComponent(DeltaTime,TickType,Function);
    if (!IsValid(GetOwner()) || !GetWorld() || !GetWorld()->IsGameWorld()) return;
    UpdateLevelLabel();
    const FVector Velocity=GetOwner()->GetVelocity();
    if (Velocity.SizeSquared2D()>25.f) LastMovingFacing=Velocity.GetSafeNormal2D();
    auto* Player=UGameplayStatics::GetPlayerPawn(this,0);
    if (!CanStartEncounter(Player)) return;
    if (DirectRearApproach(Player)) { LastRearPlayer=Player; LastRearTime=GetWorld()->GetTimeSeconds(); }
    SetFlag(GetOwner(),TEXT("IsAmbushed"),IsRearAmbush(Player));
    TryStartRearAmbush();
}

void UReditusOverworldLibrary::RefreshRearAmbush(AActor* Enemy)
{
    if (!IsValid(Enemy)) return;
    if (auto* Defense=AReditusDefenseEncounter::FindFor(Enemy)) Defense->BeginAttackerBattle(Enemy);
    auto* Encounter=Enemy->FindComponentByClass<UReditusOverworldEncounterComponent>();
    if (Encounter)
    {
        const bool Rear=Encounter->IsRearAmbush();
        SetFlag(Enemy,TEXT("IsAmbushed"),Rear);
        if (Rear) PlayContactCue(Enemy);
    }
}

void UReditusOverworldLibrary::SetCloakedPlayerAwareness(AAIController* Controller,bool Cloaked)
{
    if (!IsValid(Controller)) return;
    auto* Perception=Controller->FindComponentByClass<UAIPerceptionComponent>();
    if (Cloaked)
    {
        SetFlag(Controller,TEXT("IsSeen"),false);
        auto* Board=Controller->GetBlackboardComponent();
        if (Board && Board->GetBlackboardAsset())
        {
            Board->SetValueAsBool(TEXT("CanSeePlayer"),false);
            Board->ClearValue(TEXT("TargetLocation"));
            Board->SetValueAsEnum(TEXT("ChaseStatus"),0); // Authored Patrolling, not Searching/Chasing.
        }
        Controller->StopMovement(); Controller->ClearFocus(EAIFocusPriority::Gameplay);
        if (Perception)
        {
            Perception->SetSenseEnabled(UAISense_Sight::StaticClass(),false);
            if (auto* Player=UGameplayStatics::GetPlayerPawn(Controller,0)) Perception->ForgetActor(Player);
        }
        if (auto* Brain=Controller->GetBrainComponent()) Brain->RestartLogic();
        Controller->StopMovement();
    }
    else if (Perception)
    {
        // Let sight make a fresh LOS/range decision; never mark the player seen on decloak.
        if (auto* Player=UGameplayStatics::GetPlayerPawn(Controller,0)) Perception->ForgetActor(Player);
        Perception->SetSenseEnabled(UAISense_Sight::StaticClass(),true);
        Perception->RequestStimuliListenerUpdate();
    }
}
