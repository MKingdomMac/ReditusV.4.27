#pragma once

#include "CoreMinimal.h"
#include "Components/PostProcessComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/RotatingMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

#include "Particles/ParticleSystemComponent.h"
#include "Particles/ParticleSystem.h"
#include "Kismet/GameplayStatics.h"
#include "RediitFenceAudio.h"
#include "RediitLineActing.h"
#include "MapIconComponent.h"

// Camp interiors. All doorway positions are relative to the facade.
// Keep quest visibility and Sequencer tracks independent of the local cutaway.
struct FRediitRebuildView
{
    FRediitFenceAudio FenceAudio;
    FRediitLineActing Acting;

    // The temple room lives far beyond the camp. Point at its actual entrance
    // from the street and let each icon follow its NPC once the player enters.
    TWeakObjectPtr<AActor> TempleDoor;
    struct FTempleIcon
    {
        TWeakObjectPtr<UMapIconComponent> Component;
        FVector RelativeLocation;
    };
    TArray<FTempleIcon> TempleIcons;
    void RouteTempleIcons(APawn* Pawn)
    {
        if (!TempleDoor.IsValid()) return;
        for (const auto& Entry : TempleIcons)
        {
            auto* Icon=Entry.Component.Get();
            if (!Icon || !Icon->GetOwner()) continue;
            const bool Inside=!Pawn || FVector::DistSquared(Pawn->GetActorLocation(),
                Icon->GetOwner()->GetActorLocation()) < FVector::DistSquared(Pawn->GetActorLocation(),
                TempleDoor->GetActorLocation());
            if (Inside) Icon->SetRelativeLocation(Entry.RelativeLocation);
            else Icon->SetWorldLocation(TempleDoor->GetActorLocation());
        }
    }

    TWeakObjectPtr<APlayerController> PC;
    TWeakObjectPtr<UPostProcessComponent> Surround;
    TWeakObjectPtr<UMaterialInstanceDynamic> Dusk;
    TWeakObjectPtr<USceneCaptureComponent2D> Exterior;

    // A single clean plate per visit. Sampling the live image twice would enlarge
    // the pawn and the room behind themselves. Never tick a second camera.
    void PhotographLane(AActor* Shell, APawn* Pawn)
    {
        if (!Dusk.IsValid() || !PC.IsValid() || !PC->PlayerCameraManager || !Pawn) return;
        int32 Width=0, Height=0;
        PC->GetViewportSize(Width,Height);
        if (Width<=0 || Height<=0) return;
        auto* Cap=Exterior.Get();
        if (!Cap)
        {
            Cap=NewObject<USceneCaptureComponent2D>(Pawn,NAME_None,RF_Transient);
            Cap->bCaptureEveryFrame=false;
            Cap->bCaptureOnMovement=false;
            Cap->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
            Cap->ShowFlags.SetMotionBlur(false);
            Cap->ShowFlags.SetDynamicShadows(false);
            Cap->RegisterComponent();
            Cap->SetComponentTickEnabled(false);
            Exterior=Cap;
        }
        const int32 H=FMath::Clamp(FMath::RoundToInt(896.f*Height/Width),256,1024);
        if (!Cap->TextureTarget || Cap->TextureTarget->SizeY!=H)
        {
            auto* Plate=NewObject<UTextureRenderTarget2D>(Cap);
            Plate->InitCustomFormat(896,H,PF_B8G8R8A8,false);
            Plate->ClearColor=FLinearColor::Black;
            Cap->TextureTarget=Plate;
            Dusk->SetTextureParameterValue(TEXT("Street"),Plate);
        }
        Cap->ClearHiddenComponents();
        Cap->HideActorComponents(Shell,true);
        Cap->HideActorComponents(Pawn,true);
        for (const auto& M:Marks)
            if (M.Component.IsValid()) Cap->HideComponent(M.Component.Get());
        const auto* Camera=PC->PlayerCameraManager;
        Cap->SetWorldLocationAndRotation(Camera->GetCameraLocation(),Camera->GetCameraRotation());
        Cap->FOVAngle=Camera->GetFOVAngle();
        if (Surround.IsValid()) Surround->bEnabled=false;
        Cap->CaptureScene();
        Dusk->SetScalarParameterValue(TEXT("HasStreet"),1.f);
    }
    TArray<TWeakObjectPtr<AActor>> Facades, UpperDecor, Canopies;
    TArray<TWeakObjectPtr<AActor>> StoryProps;
    TArray<TWeakObjectPtr<AActor>> Hidden, Foreground;
    TWeakObjectPtr<UParticleSystemComponent> Fire, Smoke;
    TWeakObjectPtr<UParticleSystem> FlameTemplate, SmokeTemplate;
    struct FMark
    {
        TWeakObjectPtr<UPrimitiveComponent> Component;
        int32 Stencil;
        bool Enabled;
    };
    TArray<FMark> Marks;
    TWeakObjectPtr<AActor> Active;
    TWeakObjectPtr<APawn> LastPawn;
    FVector LastPosition=FVector::ZeroVector;
    float Fade = 0.f, FieldDistance = 0.f;
    bool InHouse = false;
    bool HasSpriteFill = false;
    bool InCampV2 = false;
    TWeakObjectPtr<UStaticMeshComponent> DesertCloud;
    TArray<TWeakObjectPtr<AActor>> FlashbackBuildings;
    TWeakObjectPtr<AActor> Scaffold;
    TWeakObjectPtr<USpringArmComponent> StairArm;
    FRotator OriginalArm = FRotator::ZeroRotator;
    FVector OriginalOffset = FVector::ZeroVector;
    bool OriginalProbe = true;
    bool OriginalControl = false;

    void ReleaseTower()
    {
        if (auto* Arm=StairArm.Get())
        {
            Arm->SetRelativeRotation(OriginalArm);
            Arm->TargetOffset=OriginalOffset;
            Arm->bDoCollisionTest=OriginalProbe;
            Arm->bUsePawnControlRotation=OriginalControl;
        }
        StairArm.Reset();
    }

    void UpdateTower(APawn* Pawn, bool FieldView)
    {
        if (!FieldView || !Scaffold.IsValid() || !Pawn)
        {
            if (StairArm.IsValid()) ReleaseTower();
            return;
        }
        const FVector Local=Scaffold->GetActorTransform().InverseTransformPosition(Pawn->GetActorLocation());
        // Keep the normal field camera through the scaffold, every jump and
        // the descent. Only a deliberately held lookout may change the angle.
        const bool InWell=Local.X>-95 && Local.X<75 && Local.Y<-180 && Local.Y>-562;
        const bool Upper=Local.Z>(InWell ? 1120.f : 1220.f) && Local.Z<1760;
        const bool Stairs=Local.X>328 && Local.X<650 && Local.Y<151 && Local.Y>-630 && Local.Z>0 && Local.Z<1760;
        const bool Roof=Upper && Local.Y<0 && Local.Y>-630 && FMath::Abs(Local.X)<=328;
        if (!Stairs && !Roof)
        {
            if (StairArm.IsValid()) ReleaseTower();
            return;
        }
        // The facility is staged above the trees for the opening. Exclude
        // it only in this player's view, leaving the sequence in control.
        for (const auto& Building : FlashbackBuildings) Hide(Building.Get());
        auto* Arm=Pawn->FindComponentByClass<USpringArmComponent>();
        if (StairArm.IsValid() && Arm!=StairArm.Get()) ReleaseTower();
        if (!Arm) return;
        if (!StairArm.IsValid())
        {
            StairArm=Arm;
            OriginalArm=Arm->GetRelativeRotation();
            OriginalOffset=Arm->TargetOffset;
            OriginalProbe=Arm->bDoCollisionTest;
            OriginalControl=Arm->bUsePawnControlRotation;
        }
        Arm->bDoCollisionTest=false;
        Arm->bUsePawnControlRotation=OriginalControl;
        FRotator Aim=OriginalArm;
        Arm->TargetOffset=OriginalOffset;
        // A held reverse shot from the roof. Walking, releasing the key or a
        // change of view target hands the camera back to the player.
        if (Roof && !InWell && Pawn->GetVelocity().SizeSquared2D()<4.f &&
            (PC->IsInputKeyDown(EKeys::V) || PC->IsInputKeyDown(EKeys::Gamepad_RightThumbstick)))
        {
            // Frame the southern approach from just above the parapet. Use a
            // single pivot so moving to another roof tile cannot reveal the map edge.
            Arm->bUsePawnControlRotation=false;
            Aim=FRotator(-50.f,116.f,0.f);
            const FVector Vista=Scaffold->GetActorTransform().TransformPosition(FVector(-175.f,620.f,1240.f));
            Arm->TargetOffset=Vista-Pawn->GetActorLocation();
        }
        Arm->SetRelativeRotation(Aim);
    }

    explicit FRediitRebuildView(APlayerController* Player) : PC(Player)
    {
        AActor* Anchor = nullptr;
        const FString MapName=Player->GetWorld()->GetMapName();
        const bool Camp=MapName.EndsWith(TEXT("RediitCampV2")) && !MapName.EndsWith(TEXT("NewRediitCampV2"));
        InCampV2=Camp;
        if (Camp) Acting.Init(Player->GetWorld());
        for (TActorIterator<AActor> It(Player->GetWorld()); It; ++It)
        {
            if (Camp) FenceAudio.Register(*It);
            if (Camp && It->GetFName()==TEXT("Door_2")) TempleDoor=*It;
            if (Camp && (It->GetFName()==TEXT("CultLeader_8") || It->GetFName()==TEXT("CultWomanSecretary_2")))
                if (auto* Icon=It->FindComponentByClass<UMapIconComponent>())
                    TempleIcons.Add({Icon,Icon->GetRelativeLocation()});
            if (Camp && It->ActorHasTag(TEXT("RC_CinematicOnly"))) StoryProps.Add(*It);
            if (Camp && It->ActorHasTag(TEXT("RC_FlashbackBuilding"))) FlashbackBuildings.Add(*It);
            if (Camp && It->ActorHasTag(TEXT("RC_MillRotor")) &&
                !It->FindComponentByClass<URotatingMovementComponent>())
            {
                // A free-running axle, independent of the dialogue clock.
                auto* Motor=NewObject<URotatingMovementComponent>(*It,NAME_None,RF_Transient);
                Motor->RotationRate=FRotator(It->ActorHasTag(TEXT("RC_Dynamo")) ? -112.f : -32.f,0.f,0.f);
                Motor->bRotationInLocalSpace=true;
                Motor->SetUpdatedComponent(It->GetRootComponent());
                Motor->RegisterComponent();
            }
            if (Camp && It->ActorHasTag(TEXT("RC_SpriteLight"))) HasSpriteFill=true;
            if (It->ActorHasTag(TEXT("RC_GreatScaffold"))) Scaffold=*It;
            if (It->ActorHasTag(TEXT("RB_Hearth"))) Anchor = *It;
            if (It->ActorHasTag(TEXT("RC_Plume")))
                if (auto* FX=It->FindComponentByClass<UParticleSystemComponent>())
                {
                    if (It->ActorHasTag(TEXT("RC_Fire"))) FlameTemplate=FX->Template;
                    if (It->ActorHasTag(TEXT("RC_Smoke"))) SmokeTemplate=FX->Template;
                }
            if (It->ActorHasTag(TEXT("RB_Shell"))) Facades.Add(*It);
            if (It->ActorHasTag(TEXT("RB_Loft"))) UpperDecor.Add(*It);
            if (auto* Prop=Cast<AStaticMeshActor>(*It))
            {
                if (auto* Mesh=Prop->GetStaticMeshComponent()->GetStaticMesh())
                {
                    const auto Name=Mesh->GetFName();
                    if (Prop->ActorHasTag(TEXT("RC_MarketCanopy")) || Name==TEXT("SM_RC2_Shade") || Name==TEXT("SM_RC2_Stall0") ||
                        Name==TEXT("SM_RC2_Stall1") || Name==TEXT("SM_RC2_Stall2"))
                        Canopies.Add(Prop);
                }
            }
        }
        auto* Material = LoadObject<UMaterialInterface>(nullptr, !Player->GetWorld()->GetMapName().EndsWith(TEXT("NewRediitCampV2")) ?
            TEXT("/Game/CampOverlook/Art/M_RC2_Surround.M_RC2_Surround") :
            TEXT("/Game/CampRebuild/Art/M_RB_Surround.M_RB_Surround"));
        // Post process components check their owner's visibility. Controllers are
        // hidden in game, so attach to the permanent hearth in the preview map.
        if (!Material || !Anchor) return;
        auto* Post = NewObject<UPostProcessComponent>(Anchor);
        Post->bUnbound = true;
        Post->bEnabled = false;
        Post->Priority = 74.f;
        Post->Settings.bOverride_BloomIntensity = true;
        Post->Settings.BloomIntensity = .24f;
        auto* Shade = UMaterialInstanceDynamic::Create(Material, Post);
        Shade->SetScalarParameterValue(TEXT("Dusk"), 1.f);
        Dusk=Shade;
        Post->Settings.AddBlendable(Shade, 1.f);
        Post->RegisterComponent();
        Surround = Post;
    }
    void ShowAll()
    {
        if (PC.IsValid())
            for (auto& A : Hidden)
                if (A.IsValid()) PC->HiddenActors.RemoveSingle(A.Get());
        Hidden.Reset();
    }
    void Hide(AActor* A)
    {
        if (A && !PC->HiddenActors.Contains(A))
        {
            PC->HiddenActors.Add(A);
            Hidden.Add(A);
        }
    }
    void Unmark()
    {
        for (const auto& M : Marks)
            if (auto* Part=M.Component.Get())
            {
                Part->SetCustomDepthStencilValue(M.Stencil);
                Part->SetRenderCustomDepth(M.Enabled);
            }
        Marks.Reset();
    }
    ~FRediitRebuildView()
    {
        RouteTempleIcons(nullptr);
        StopHearth();
        ReleaseTower();
        ShowAll();
        Unmark();
        if (Surround.IsValid()) Surround->DestroyComponent();
        if (Exterior.IsValid()) Exterior->DestroyComponent();
    }
    // Share the exterior hearth effects. Only the occupied home runs emitters.
    void StopHearth()
    {
        if (Fire.IsValid()) Fire->DestroyComponent();
        if (Smoke.IsValid()) Smoke->DestroyComponent();
        Fire.Reset();
        Smoke.Reset();
    }
    static FVector Size(AActor* Shell)
    {
        if (Shell->ActorHasTag(TEXT("RB_Salvage"))) return FVector(275,345,0);
        if (Shell->ActorHasTag(TEXT("RB_Stores"))) return FVector(236,266,0);
        if (Shell->ActorHasTag(TEXT("RB_Pavilion"))) return FVector(240,456,0);
        if (Shell->ActorHasTag(TEXT("RB_Awning"))) return FVector(183,330,0);
        if (Shell->ActorHasTag(TEXT("RB_Cistern"))) return FVector(342,1216,0);
        if (Shell->ActorHasTag(TEXT("RB_Widow"))) return FVector(312,865,0);
        if (Shell->ActorHasTag(TEXT("RB_Masons"))) return FVector(350,554,0);
        if (Shell->ActorHasTag(TEXT("RB_Drones"))) return FVector(320,584,0);
        return FVector(405,646,0);
    }
    void Select(AActor* Shell, APawn* Pawn)
    {
        Unmark();
        StopHearth();
        Foreground.Reset();
        Active = Shell;
        if (!Shell) return;
        const FVector Extent=Size(Shell);
        const bool Overlook=Shell->ActorHasTag(TEXT("RB_Pavilion")) || Shell->ActorHasTag(TEXT("RB_Awning"));
        if (Overlook && Shell->ActorHasTag(TEXT("RC_Household")) &&
            !Shell->ActorHasTag(TEXT("RC_NoIndoorFire")))
        {
            const FVector Pos=Shell->GetActorLocation()+FVector(0,-86,10);
            if (FlameTemplate.IsValid())
                Fire=UGameplayStatics::SpawnEmitterAtLocation(Shell,FlameTemplate.Get(),Pos,FRotator::ZeroRotator,FVector(.32f),false);
            if (SmokeTemplate.IsValid())
                Smoke=UGameplayStatics::SpawnEmitterAtLocation(Shell,SmokeTemplate.Get(),Pos+FVector(0,0,19),FRotator::ZeroRotator,FVector(.13f),false);
        }
        for (TActorIterator<AActor> It(PC->GetWorld()); It; ++It)
        {
            // Exterior props near a house must fade with the lane, even if their pivots
            // fall inside the rectangular bounds of its footprint.
            const FVector P=It->GetActorLocation()-Shell->GetActorLocation();
            if (It->ActorHasTag(TEXT("RC_StringLights")) && FMath::Abs(P.Y)<Extent.Y+80.f &&
                FMath::Abs(P.X)<Extent.X+550.f)
            {
                Foreground.Add(*It);
                continue;
            }
            // The three drones and terminal on the street share a mesh stand
            // with the facade. Remove them from this player's cutaway as a unit.
            const bool OnServiceStand=Shell->ActorHasTag(TEXT("RC_DroneRuin")) &&
                P.Y>0.f && P.Y<155.f && *It!=Pawn &&
                (It->ActorHasTag(TEXT("RC_ServiceBench")) ||
                 It->GetClass()->GetName().StartsWith(TEXT("IdleDrone")) ||
                 It->GetClass()->GetFName()==TEXT("ComupterTerminal_C"));
            if (Shell->GetWorld()->GetMapName().EndsWith(TEXT("RediitCampV2")) && *It!=Shell &&
                (It->IsA<AStaticMeshActor>() || OnServiceStand) && !It->ActorHasTag(TEXT("RB_Detail")) &&
                FMath::Abs(P.X)<Extent.X+155.f && P.Y>-Extent.Y-40.f && P.Y<360.f &&
                FMath::Abs(P.Z)<155.f && !It->ActorHasTag(TEXT("RB_Shell")))
            {
                Foreground.Add(*It);
                continue;
            }
            if (Overlook && *It != Pawn && !It->ActorHasTag(TEXT("RB_Detail"))) continue;
            if (*It==Shell || (*It!=Pawn && (FMath::Abs(P.Z)>230.f || FMath::Abs(P.X)>Extent.X+10 ||
                P.Y>28 || P.Y < -Extent.Y-8))) continue;
            TInlineComponentArray<UPrimitiveComponent*> Parts(*It);
            for (auto* Part : Parts)
            {
                if (!Part || !Part->IsRegistered() || !Part->IsVisible() ||
                    Part->Bounds.SphereRadius>1300.f) continue;
                Marks.Add({Part,Part->CustomDepthStencilValue,!!Part->bRenderCustomDepth});
                Part->SetCustomDepthStencilValue(233);
                Part->SetRenderCustomDepth(true);
            }
        }
        if (Shell->GetWorld()->GetMapName().EndsWith(TEXT("RediitCampV2")) && !Shell->GetWorld()->GetMapName().EndsWith(TEXT("NewRediitCampV2"))) PhotographLane(Shell,Pawn);
    }
    void Tick(APawn* Pawn, bool Cinematic, float Delta)
    {
        if (!PC.IsValid()) return;
        FenceAudio.Update(Pawn,PC.Get(),Delta);
        Acting.Tick(Delta);
        if (InCampV2 && IsValid(Pawn)) RouteTempleIcons(Pawn);
        ShowAll();
        const bool Exploring=IsValid(Pawn) && PC->GetViewTarget()==Pawn;
        // Sequencer owns these during the shot. Also handle jumping to the
        // end or returning to the field without evaluating the last key.
        if (Exploring && !Cinematic)
            for (const auto& Prop:StoryProps)
                if (Prop.IsValid() && !Prop->IsHidden()) Prop->SetActorHiddenInGame(true);
        // The inherited camera plane starts both invisible and hidden in game.
        // Bind the leader's own material when entering camp or changing party lead.
        if (InCampV2 && Exploring && LastPawn.Get()!=Pawn)
        {
            DesertCloud.Reset();
            TInlineComponentArray<UStaticMeshComponent*> Planes(Pawn);
            for (auto* Plane : Planes)
                if (Plane->GetFName()==TEXT("DesertCloud"))
                {
                    DesertCloud=Plane;
                    Plane->SetVisibility(true);
                    break;
                }
        }
        // Pawns are spawned after the map loads. Match the placed cast when
        // the player takes control of a new leader. Preserve the world channels.
        if (HasSpriteFill && Exploring && LastPawn.Get()!=Pawn)
        {
            TInlineComponentArray<UPaperFlipbookComponent*> Sprites(Pawn);
            for (auto* Sprite:Sprites)
            {
                const auto Channels=Sprite->LightingChannels;
                if (Channels.bChannel0 && !Channels.bChannel2)
                    Sprite->SetLightingChannels(true,Channels.bChannel1,true);
            }
        }
        // Loot windows temporarily block input without taking the camera.
        // Keep the roof view while a modal is open on the same player.
        UpdateTower(Pawn,Exploring && (!Cinematic || StairArm.IsValid()));
        const FVector P=IsValid(Pawn) ? Pawn->GetActorLocation() : FVector::ZeroVector;
        // A wall, a roof overhang and the lane behind a house are not entrances.
        // If a save or a scripted warp starts inside, respect the interior floor.
        const bool Relocated=LastPawn.Get()!=Pawn || FVector::DistSquared(P,LastPosition)>FMath::Square(185.f);
        AActor* Room=nullptr;
        for (auto& Ref : Facades)
        {
            auto* Shell=Ref.Get();
            if (!Shell) continue;
            const FVector Local=P-Shell->GetActorLocation();
            const FVector Extent=Size(Shell);
            if (FMath::Abs(Local.Z)>220 || FMath::Abs(Local.X)>Extent.X) continue;
            const bool Occupied=Active.Get()==Shell;
            if (!Exploring || Local.Y<=-Extent.Y || Local.Y>=(Occupied ? 6.f : -9.f)) continue;
            if (!Occupied)
            {
                const FVector Prev=LastPosition-Shell->GetActorLocation();
                const bool Entered=Prev.Y>=-9.f && FMath::Abs(Local.X)<=54.f;
                const bool SpawnedInside=Relocated && Local.Y<-24.f &&
                    Local.Y>-Extent.Y+20.f && FMath::Abs(Local.X)<Extent.X-20.f;
                if (!Entered && !SpawnedInside) continue;
            }
            Room=Shell;
            Hide(Shell);
            break;
        }
        if (auto* Dust=DesertCloud.Get())
        {
            const bool Sheltered=!Exploring || Room!=nullptr;
            if (Dust->bHiddenInGame!=Sheltered) Dust->SetHiddenInGame(Sheltered);
        }
        LastPosition=P;
        LastPawn=Exploring ? Pawn : nullptr;
        // Low market roofs are between the fixed camera and the open side of the room.
        // Hide them only for the local player and restore them on the next exterior frame.
        if (Room && Exploring)
        {
            const FVector Door=Room->GetActorLocation();
            for (const auto& Ref : Canopies)
            {
                if (AActor* Roof=Ref.Get())
                {
                    const FVector Offset=Roof->GetActorLocation()-Door;
                    if (Offset.Y>0 && Offset.Y<825.f && FMath::Abs(Offset.X)<Size(Room).X+268.f)
                        Hide(Roof);
                }
            }
        }
        const bool Lodge=P.Z>29500 && P.Z<30100 && FMath::Abs(P.X-20200)<1100 && FMath::Abs(P.Y+9250)<900;
        if (Lodge && Exploring && P.Z<29774.f)
            for (auto& Ref : UpperDecor) Hide(Ref.Get());
        if (Exploring && (!Cinematic || Room || Lodge || InHouse || Active.IsValid()))
        {
            if (auto* Arm=Pawn->FindComponentByClass<USpringArmComponent>())
            {
                // The legacy overlap graph can request a 500 cm indoor arm.
                // Retain this player's last outdoor distance on both sides of the door.
                if (!Room && !Lodge && !Active.IsValid() && !InHouse && Arm->TargetArmLength>600)
                    FieldDistance=Arm->TargetArmLength;
                if (FieldDistance>0 && (Room || Lodge || InHouse || Active.IsValid() || Arm->TargetArmLength==500))
                    Arm->TargetArmLength=FieldDistance;
            }
        }
        InHouse=Lodge;
        if (!Exploring) Room=nullptr;
        if (Active.Get()!=Room) Select(Room,Pawn);
        if (Room) for (const auto& Prop:Foreground) Hide(Prop.Get());
        if (Surround.IsValid())
        {
            // Dialogue may suspend field input while the pawn still owns the view.
            Fade=FMath::FInterpConstantTo(Fade,Room ? 1.f : 0.f,Delta,5.f);
            Surround->BlendWeight=FMath::SmoothStep(0.f,1.f,Fade);
            Surround->bEnabled=Fade>0.f;
        }
    }
};
