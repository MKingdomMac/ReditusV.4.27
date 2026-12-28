#include "SilkHollowEntrance.h"
#include "ReditusSequenceSkip.h"
#include "Engine/GameInstance.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/World.h"
#include "Engine/Level.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "MovieScene.h"
#include "MovieSceneObjectBindingID.h"
#include "PaperTileMap.h"
#include "PaperTileMapComponent.h"
#include "Particles/ParticleSystemComponent.h"
#include "Sound/SoundBase.h"
#include "UObject/UnrealType.h"
#if WITH_EDITOR
#include "Channels/MovieSceneFloatChannel.h"
#include "Channels/MovieSceneChannelProxy.h"
#include "Tracks/MovieScene3DTransformTrack.h"
#include "Sections/MovieScene3DTransformSection.h"
#endif

// The bridge streams Silk Hollow into Deep Heremus, which already owns its
// battle controller. Direct play starts the cave as a separate world instead.
class FReditusSilkHollowModule final : public FDefaultModuleImpl
{
    FDelegateHandle WorldReady;

    static void PrepareStandaloneCave(const UWorld::FActorsInitializedParams& Params)
    {
        UWorld* World = Params.World;
        if (!World || !World->IsGameWorld() || World->GetNetMode() == NM_Client ||
            UGameplayStatics::GetCurrentLevelName(World, true) != TEXT("SilkHollow"))
            return;

        // Allow the normal ChoosePlayerStart path to place the party at the
        // bridge landing when the cave is the startup map.
        if (!UGameplayStatics::GetActorOfClass(World, APlayerStart::StaticClass()))
            World->SpawnActor<APlayerStart>(FVector(0.f, -285.f, 55.f), FRotator::ZeroRotator);

        UClass* Controller = LoadClass<AActor>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleController.BP_BattleController_C"));
        if (Controller && UGameplayStatics::GetActorOfClass(World, Controller))
            return;

        FActorSpawnParameters Spawn;
        Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        Spawn.OverrideLevel = World->PersistentLevel;
        if (!Controller || !World->SpawnActor<AActor>(Controller, FTransform::Identity, Spawn))
            UE_LOG(LogTemp, Error, TEXT("Silk Hollow could not initialize its battle controller"));
    }

public:
    virtual void StartupModule() override
    {
        WorldReady = FWorldDelegates::OnWorldInitializedActors.AddStatic(&PrepareStandaloneCave);
    }

    virtual void ShutdownModule() override
    {
        FWorldDelegates::OnWorldInitializedActors.Remove(WorldReady);
    }
};

IMPLEMENT_MODULE(FReditusSilkHollowModule, ReditusSilkHollow)

namespace
{
    bool Flag(UObject* Obj,FName Name)
    {
        auto* B=FindFProperty<FBoolProperty>(Obj->GetClass(),Name);
        return B && B->GetPropertyValue_InContainer(Obj);
    }
    bool Exploring(APlayerController* PC,APawn* P)
    {
        if (!P || PC->IsMoveInputIgnored() || UGameplayStatics::IsGamePaused(PC)) return false;
        for (FName N : {FName("IsSequence"),FName("isInputBlocked"),FName("InDialogue"),FName("In Dialogue"),FName("CanDeployWaypoint")})
            if (Flag(PC,N)) return false;
        auto* State=FindFProperty<FByteProperty>(PC->GetClass(),TEXT("gameState"));
        if (State && State->Enum && State->GetPropertyValue_InContainer(PC)!=State->Enum->GetValueByNameString(TEXT("NewEnumerator0"))) return false;
        const auto* C=Cast<ACharacter>(P);
        return !C || C->GetCharacterMovement()->IsMovingOnGround();
    }
    bool Near(const FVector& P,const FVector& Target,float Radius)
    {
        return FVector::DistSquared2D(P,Target)<=FMath::Square(Radius) && FMath::Abs(P.Z-Target.Z)<172;
    }
}

ASilkHollowEntrance::ASilkHollowEntrance()
{
    Destination=TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/maps/SilkHollow.SilkHollow")));
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Centre"));
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickGroup=TG_PostPhysics;
}

bool ASilkHollowEntrance::BakeCollapse()
{
#if WITH_EDITOR
    if (!Collapse || !FallGuide || Fragments.Num()!=9 || GetWorld()->IsGameWorld()) return false;
    UMovieScene* Scene=Collapse->GetMovieScene();
    if (!Scene || Scene->GetPossessableCount()!=0) return false;
    Collapse->Modify();
    Scene->Modify();
    Scene->SetDisplayRate(FFrameRate(30,1));
    Scene->SetTickResolutionDirectly(FFrameRate(24000,1));
    Scene->SetPlaybackRange(0,72*800);
    for(int32 I=0; I<=Fragments.Num(); I++)
    {
        bool Guide=I==Fragments.Num();
        AActor* Part=Guide?FallGuide:Fragments[I];
        if (!Part) return false;
        FGuid Id=Scene->AddPossessable(Guide?TEXT("Party leader fall"):FString::Printf(TEXT("Fracture %02d"),I+1),Part->GetClass());
        Collapse->BindPossessableObject(Id,*Part,GetWorld());
        auto* Track=Scene->AddTrack<UMovieScene3DTransformTrack>(Id);
        if(!Track) return false;
        auto* Section=CastChecked<UMovieScene3DTransformSection>(Track->CreateNewSection());
        Track->AddSection(*Section);
        Section->SetRange(TRange<FFrameNumber>::All());
        auto Ch=Section->GetChannelProxy().GetChannels<FMovieSceneFloatChannel>();
        if(Ch.Num()<9) return false;
        FVector Pos=Part->GetActorLocation();
        FVector Scale=Part->GetActorScale3D();
        FRotator Rot=Part->GetActorRotation();
        auto Key=[&](int Frame,FVector Delta,FRotator Turn)
        {
            FVector L=Pos+Delta;
            FRotator R=Rot+Turn;
            float V[]={L.X,L.Y,L.Z,R.Roll,R.Pitch,R.Yaw,Scale.X,Scale.Y,Scale.Z};
            for(int j=0;j<9;j++) Ch[j]->AddLinearKey(FFrameNumber(Frame*800),V[j]);
        };
        Key(0,FVector::ZeroVector,FRotator::ZeroRotator);
        if(Guide)
        {
            for(int f=21;f<=54;f+=3)
                Key(f,FVector(0,0,-515.f*FMath::Square((f-21)/30.f)),FRotator::ZeroRotator);
        }
        else
        {
            FVector Dir=(Pos-GetActorLocation()).GetSafeNormal2D();
            int Start=I==4?13:16+((I*7)%9);
            FRotator Twist(Dir.X*65+11,(I%3-1)*39,Dir.Y*67-18);
            Key(6+I%3,FVector::ZeroVector,FRotator::ZeroRotator);
            Key(10+I%3,Dir*2.5f+FVector(0,0,2.5f),Twist*.028f);
            Key(Start,Dir*4.f,Twist*.042f);
            for(int f=3; f<=33; f+=3)
            {
                float T=f/30.f;
                Key(Start+f,Dir*(4+20*T)+FVector(0,0,-(620+I*9)*T*T),Twist*(T+.042f));
            }
        }
    }
    Collapse->MarkPackageDirty();
    return true;
#else
    return false;
#endif
}

bool ASilkHollowEntrance::RequestCave()
{
    if (IsValid(Hollow)) return true;
    if (Destination.IsNull()) return false;
    bool OK=false;
    Hollow=ULevelStreamingDynamic::LoadLevelInstanceBySoftObjectPtr(this,Destination,HollowOrigin,FRotator::ZeroRotator,OK);
    if (OK && IsValid(Hollow)) Hollow->OnLevelShown.AddUniqueDynamic(this,&ASilkHollowEntrance::PrepareEncounters);
    return OK && IsValid(Hollow);
}


// Prefer the battle scene saved in the cavern. Older maps without a local
// scene can still use the persistent level's encounter host.
void ASilkHollowEntrance::PrepareEncounters()
{
    Patrols.Reset();
    ULevel* Cave=Hollow ? Hollow->GetLoadedLevel() : nullptr;
    if (!Cave) return;
    AActor* Fallback=nullptr;
    for (AActor* Actor : Cave->Actors)
        if (IsValid(Actor) && Actor->ActorHasTag(TEXT("SilkBattleScene")))
        {
            Fallback=Actor;
            break;
        }
    for (AActor* Actor : Cave->Actors)
    {
        auto* Spider=Cast<ACharacter>(Actor);
        if (!IsValid(Spider) || !Spider->ActorHasTag(TEXT("SilkSpider"))) continue;
        auto* Battle=FindFProperty<FObjectPropertyBase>(Spider->GetClass(),TEXT("battle"));
        if (!Battle) continue;
        if (!Fallback)
            for (AActor* Candidate : GetWorld()->PersistentLevel->Actors)
                if (IsValid(Candidate) && Candidate->IsA(Battle->PropertyClass))
                {
                    Fallback=Candidate;
                    break;
                }
        if (!IsValid(Battle->GetObjectPropertyValue_InContainer(Spider)))
        {
            if (!IsValid(Fallback) || !Fallback->IsA(Battle->PropertyClass))
            {
                UE_LOG(LogTemp,Warning,TEXT("Silk Hollow has no battle host for %s"),*Spider->GetName());
                continue;
            }
            Battle->SetObjectPropertyValue_InContainer(Spider,Fallback);
        }
        // The controller starts ticking before its delayed BeginPlay assignment.
        if (AController* AI=Spider->GetController())
        {
            auto* PawnField=FindFProperty<FObjectPropertyBase>(AI->GetClass(),TEXT("MyPawn"));
            if (PawnField && Spider->IsA(PawnField->PropertyClass))
                PawnField->SetObjectPropertyValue_InContainer(AI,Spider);
        }
        FPatrol& Route=Patrols.AddDefaulted_GetRef();
        Route.Enemy=Spider;
        Route.Home=Spider->GetActorLocation();
        auto* PathField=FindFProperty<FObjectPropertyBase>(Spider->GetClass(),TEXT("PatrolPath"));
        auto* Path=PathField ? Cast<AActor>(PathField->GetObjectPropertyValue_InContainer(Spider)) : nullptr;
        if (!IsValid(Path)) continue;
        if (auto* Time=FindFProperty<FFloatProperty>(Path->GetClass(),TEXT("WaitTime")))
            Route.Pause=FMath::Max(0.f,Time->GetPropertyValue_InContainer(Path));
        auto* Points=FindFProperty<FArrayProperty>(Path->GetClass(),TEXT("PathPoints"));
        auto* Inner=Points ? CastField<FStructProperty>(Points->Inner) : nullptr;
        if (Inner && Inner->Struct==TBaseStructure<FVector>::Get())
            for (const FVector& V : *Points->ContainerPtrToValuePtr<TArray<FVector>>(Path))
                Route.Points.Add(Path->GetActorTransform().TransformPosition(V));
    }
}

// These short, open patrol loops lie outside the surface's static navigation mesh.
// Keep detection, cloak and encounter decisions on the regular EnemyNPC controller.
void ASilkHollowEntrance::MoveSpiders(APawn* Party,float Dt)
{
    for (FPatrol& Route : Patrols)
    {
        ACharacter* Spider=Route.Enemy.Get();
        if (!Spider || Spider->IsHidden() || !Spider->GetActorEnableCollision() ||
            Flag(Spider,TEXT("isStartingBattle"))) continue;
        AController* AI=Spider->GetController();
        auto* Movement=Spider->GetCharacterMovement();
        if (!IsValid(AI) || !Movement || !Movement->IsMovingOnGround()) continue;
        const FVector Target=Party->GetActorLocation();
        const bool Chase=Flag(AI,TEXT("IsSeen")) && !Flag(AI,TEXT("PlayerIsCloaked")) &&
            !Flag(AI,TEXT("ShouldNotBeSeen")) && Near(Target,Route.Home,ChaseRange) && AI->LineOfSightTo(Party);
        const FVector Here=Spider->GetActorLocation();
        FVector Goal=Target;
        if (!Chase)
        {
            if (Route.Points.Num()==0) continue;
            if (Route.Wait>0.f) { Route.Wait-=Dt; continue; }
            Goal=Route.Points[Route.Next];
            if (FVector::DistSquared2D(Goal,Here)<FMath::Square(12.f))
            {
                Route.Next=(Route.Next+1)%Route.Points.Num();
                Route.Wait=Route.Pause;
                continue;
            }
        }
        const FVector Heading=(Goal-Here).GetSafeNormal2D();
        const FVector Ahead=Here+Heading*98.f;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(SilkSpiderEdge),false,Spider);
        Query.AddIgnoredActor(Party);
        FHitResult Floor;
        if (!GetWorld()->LineTraceSingleByChannel(Floor,Ahead,Ahead-FVector(0,0,110),ECC_Pawn,Query) ||
            Floor.ImpactNormal.Z<.7f) continue;
        Movement->MaxWalkSpeed=Chase ? ChaseSpeed : PatrolSpeed;
        Spider->AddMovementInput(Heading);
    }
}


// The shared DamageOnTouch Blueprint teleports the party leader to SpawnLocationX
// and applies the game's field damage. Keep this checkpoint local to the cavern.
void ASilkHollowEntrance::RestoreSurfaceCheckpoint()
{
    if (APawn* P=CheckpointPawn.Get())
        if (auto* Loc=FindFProperty<FStructProperty>(P->GetClass(),TEXT("SpawnLocationX")))
            if (Loc->Struct==TBaseStructure<FVector>::Get())
                *Loc->ContainerPtrToValuePtr<FVector>(P)=SurfaceCheckpoint;
    CheckpointPawn.Reset();
    bHasFooting=false;
}

void ASilkHollowEntrance::TrackFooting(APawn* Party)
{
    if (CheckpointPawn.Get()!=Party) RestoreSurfaceCheckpoint();
    auto* Loc=FindFProperty<FStructProperty>(Party->GetClass(),TEXT("SpawnLocationX"));
    auto* C=Cast<ACharacter>(Party);
    if (!C || !Loc || Loc->Struct!=TBaseStructure<FVector>::Get()) return;
    auto* DestinationPoint=Loc->ContainerPtrToValuePtr<FVector>(Party);
    const float Half=C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const FVector Here=C->GetActorLocation();
    if (!CheckpointPawn.IsValid())
    {
        CheckpointPawn=Party;
        SurfaceCheckpoint=*DestinationPoint;
        LastFooting=HollowOrigin+Landing+FVector(0,0,Half+3.f);
    }
    if (C->GetCharacterMovement()->IsMovingOnGround() &&
        (!bHasFooting || FVector::DistSquared2D(Here,LastFooting)>FMath::Square(40.f)))
    {
        FCollisionQueryParams Q(SCENE_QUERY_STAT(SilkSafeFooting),false,C);
        const FVector Foot=Here-FVector(0,0,Half);
        // Require floor on every side. A capsule balanced on a lip is not safe.
        bool Supported=true;
        for (const FVector& D : {FVector(100,0,0),FVector(0,100,0),FVector(-100,0,0),FVector(0,-100,0)})
        {
            FHitResult Hit;
            if (!GetWorld()->LineTraceSingleByChannel(Hit,Foot+D+FVector(0,0,45),Foot+D-FVector(0,0,46),ECC_Pawn,Q)
                || Hit.ImpactNormal.Z<.8f || !Hit.GetActor() || Hit.GetActor()->IsA<APawn>())
            {
                Supported=false;
                break;
            }
        }
        if (Supported)
        {
            LastFooting=Here+FVector(0,0,2);
            bHasFooting=true;
        }
    }
    *DestinationPoint=LastFooting;
    // Last resort for a saved position below the recovery box.
    if (Here.Z<HollowOrigin.Z-510.f)
    {
        C->GetCharacterMovement()->StopMovementImmediately();
        C->SetActorLocation(LastFooting,false,nullptr,ETeleportType::TeleportPhysics);
    }
}

void ASilkHollowEntrance::Freeze(APlayerController* PC, APawn* P)
{
    Lead=P; LockedPC=PC;
    Before=P->GetActorLocation();
    OriginalView=PC->GetViewTarget();
    PC->SetIgnoreMoveInput(true);
    PC->SetIgnoreLookInput(true);
    if (auto* B=FindFProperty<FBoolProperty>(PC->GetClass(),TEXT("isInputBlocked")))
    {
        bWasBlocked=B->GetPropertyValue_InContainer(PC);
        B->SetPropertyValue_InContainer(PC,true);
    }
    if (ACharacter* C=Cast<ACharacter>(P))
    {
        auto* M=C->GetCharacterMovement();
        SavedMode=M->MovementMode;
        SavedCustom=M->CustomMovementMode;
        M->StopMovementImmediately();
        M->DisableMovement();
    }
    bWasColliding=P->GetActorEnableCollision();
    P->SetActorEnableCollision(false);
    bFaded=false; bFX=false; Elapsed=0;
}

void ASilkHollowEntrance::Dim()
{
    auto* PC=LockedPC.Get();
    if (PC && PC->PlayerCameraManager)
        PC->PlayerCameraManager->StartCameraFade(0.f,1.f,.36f,FLinearColor::Black,false,true);
    bFaded=true;
}

void ASilkHollowEntrance::CloseFloor()
{
    if (bCut)
    {
        if (IsValid(Terrain) && SavedTiles)
            if(auto* Map=Terrain->FindComponentByClass<UPaperTileMapComponent>()) Map->SetTileMap(SavedTiles);
        if(IsValid(Support)) Support->SetActorHiddenInGame(bWasSupportHidden);
        SavedTiles=nullptr;
        bCut=false;
    }
    if (IsValid(DustFX)) DustFX->DestroyComponent();
    DustFX=nullptr;
    if (IsValid(Player)) Player->Stop();
    if (IsValid(SequenceActor)) SequenceActor->Destroy();
    SequenceActor=nullptr; Player=nullptr;
}

void ASilkHollowEntrance::Release(bool Restore)
{
    CloseFloor();
    if (APawn* P=Lead.Get())
    {
        if (Restore) P->SetActorLocation(Before,false,nullptr,ETeleportType::TeleportPhysics);
        P->SetActorEnableCollision(bWasColliding);
        if (ACharacter* C=Cast<ACharacter>(P))
            C->GetCharacterMovement()->SetMovementMode(EMovementMode(SavedMode),SavedCustom);
    }
    if (auto* PC=LockedPC.Get())
    {
        PC->SetIgnoreMoveInput(false);
        PC->SetIgnoreLookInput(false);
        if (auto* B=FindFProperty<FBoolProperty>(PC->GetClass(),TEXT("isInputBlocked")))
            B->SetPropertyValue_InContainer(PC,bWasBlocked);
        if (FixedCamera) PC->SetViewTarget(OriginalView.IsValid() ? OriginalView.Get() : PC->GetPawn());
        if (bFaded && PC->PlayerCameraManager)
            PC->PlayerCameraManager->StartCameraFade(1.f,0.f,.43f,FLinearColor::Black,false,false);
    }
    if (IsValid(FixedCamera)) FixedCamera->Destroy();
    FixedCamera=nullptr; Lead.Reset(); LockedPC.Reset(); OriginalView.Reset();
    Phase=bWasInCave?EPhase::Underground:EPhase::WaitingForClear;
    Elapsed=0;
}

bool ASilkHollowEntrance::BeginFall(APlayerController* PC,APawn* P)
{
    if (!IsValid(Collapse) || !IsValid(Terrain) || !IsValid(Support) ||
        !IsValid(FallGuide) || Fragments.Num()!=9 || Destination.IsNull()) return false;
    for (auto* Part: Fragments) if (!IsValid(Part)) return false;
    auto* Map=Terrain->FindComponentByClass<UPaperTileMapComponent>();
    if (!Map || !Map->TileMap) return false;
    FMovieSceneSequencePlaybackSettings Settings;
    Settings.bPauseAtEnd=true;
    Settings.bRestoreState=true;
    Player=ULevelSequencePlayer::CreateLevelSequencePlayer(this,Collapse,Settings,SequenceActor);
    if (!IsValid(Player)) return false;
    FixedCamera=GetWorld()->SpawnActor<ACameraActor>(GetActorLocation()+CameraOffset,
        (FVector(0,0,22)-CameraOffset).Rotation());
    if (!FixedCamera) { CloseFloor(); return false; }
    auto* Lens=FixedCamera->GetCameraComponent();
    Lens->SetFieldOfView(62.f);
    // The exploration focal plane is behind the character from this closer angle.
    Lens->PostProcessBlendWeight=1.f;
    Lens->PostProcessSettings.bOverride_DepthOfFieldFocalDistance=true;
    Lens->PostProcessSettings.DepthOfFieldFocalDistance=0.f;
    Lens->PostProcessSettings.bOverride_DepthOfFieldScale=true;
    Lens->PostProcessSettings.DepthOfFieldScale=0.f;
    // Bring out the leader's silhouette against the shaft, local to this shot.
    auto* Fill=NewObject<UPointLightComponent>(FixedCamera);
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetWorldLocation(GetActorLocation()+FVector(-142,174,197));
    Fill->SetCastShadows(false);
    Fill->SetAttenuationRadius(550);
    Fill->SetLightColor(FLinearColor(.54f,.73f,1.f));
    Fill->SetIntensity(11500.f);
    Fill->RegisterComponent();
    SavedTiles=Map->TileMap;
    auto* Copy=DuplicateObject<UPaperTileMap>(SavedTiles,Map,NAME_None);
    if (!Copy || !Map->SetTileMap(Copy))
    {
        FixedCamera->Destroy(); FixedCamera=nullptr;
        SavedTiles=nullptr; CloseFloor(); return false;
    }
    for(int32 I=0;I<4;I++)
        for(int32 J=0;J<4;J++)
            Map->SetTile(int32(EntryTile.X)+I,int32(EntryTile.Y)+J,0,FPaperTileInfo());
    bWasSupportHidden=Support->IsHidden();
    Support->SetActorHiddenInGame(true);
    bCut=true;
    bWasInCave=false;
    Freeze(PC,P);
    GuideStart=FallGuide->GetActorLocation();
    PC->SetViewTarget(FixedCamera);
    if (Rumble) UGameplayStatics::PlaySoundAtLocation(this,Rumble,GetActorLocation(),.65f,.83f);
    Phase=EPhase::Falling;
    // This actor keeps the movement lock until the streamed cave is ready.
    if (auto* Skip=GetGameInstance()->GetSubsystem<UReditusSequenceSkipSubsystem>())
    {
        FReditusSequenceSkipHandoff Handoff;
        Handoff.BindDynamic(this,&ASilkHollowEntrance::SkipCollapse);
        Skip->Configure(SequenceActor,bAllowSkip,Handoff,false,false);
    }
    Player->Play();
    return true;
}

void ASilkHollowEntrance::SkipCollapse()
{
    if (Phase!=EPhase::Falling) return;
    if (!bFaded) Dim();
    TransferTarget=HollowOrigin+Landing;
    Phase=EPhase::Transfer;
    Elapsed=0;
    if (!RequestCave()) Release(true);
}

void ASilkHollowEntrance::Transfer(bool bEntering)
{
    APawn* P=Lead.Get();
    if (!P) { Release(true); return; }
    FHitResult Hit;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(SilkLanding),false,P);
    const FVector Up(0,0,1);
    if (!GetWorld()->LineTraceSingleByChannel(Hit,TransferTarget+Up*100,TransferTarget-Up*80,ECC_Pawn,Q) ||
        Hit.ImpactNormal.Z<.7f)
    {
        UE_LOG(LogTemp,Warning,TEXT("Silk Hollow has no safe floor at %s"),*TransferTarget.ToString());
        Release(true);
        return;
    }
    auto* Capsule=P->FindComponentByClass<UCapsuleComponent>();
    const float Height=Capsule ? Capsule->GetScaledCapsuleHalfHeight() : P->GetSimpleCollisionHalfHeight();
    FVector Goal=Hit.ImpactPoint+Up*(Height+3);
    if ((Capsule && GetWorld()->OverlapBlockingTestByChannel(Goal,FQuat::Identity,ECC_Pawn,
          FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),Height),Q)) ||
        !P->SetActorLocation(Goal,false,nullptr,ETeleportType::TeleportPhysics))
    {
        Release(true);
        return;
    }
    if (!bEntering) RestoreSurfaceCheckpoint();
    bWasInCave=bEntering;
    Release(false);
}

void ASilkHollowEntrance::Tick(float Dt)
{
    Super::Tick(Dt);
    APlayerController* PC=GetWorld()->GetFirstPlayerController();
    APawn* P=PC ? PC->GetPawn() : nullptr;
    const bool Locked=Phase==EPhase::Falling || Phase==EPhase::Transfer || Phase==EPhase::Leaving;
    if (Locked && (!P || Lead.Get()!=P || LockedPC.Get()!=PC))
    {
        Release(true);
        return;
    }
    if (!P) return;
    FVector Pos=P->GetActorLocation();
    FVector Local=Pos-HollowOrigin;
    bool InRoom=FMath::Abs(Local.X)<3700 && Local.Y>-19300 && Local.Y<370;
    Elapsed+=Dt;
    switch (Phase)
    {
    case EPhase::WaitingForClear:
        if (Elapsed>.7f && !Near(Pos,GetActorLocation(),TriggerRadius+40)) Phase=EPhase::Idle;
        break;
    case EPhase::Idle:
        if (InRoom)
        {
            // A save restored this party underground. Hold it until the floor is ready.
            if (Hollow && Hollow->IsLevelVisible()) { Phase=EPhase::Underground; Elapsed=0; break; }
            Freeze(PC,P);
            Before=ReturnPoint+FVector(0,0,P->GetSimpleCollisionHalfHeight()+3);
            TransferTarget=FVector(Pos.X,Pos.Y,HollowOrigin.Z);
            bWasInCave=false;
            Dim();
            Phase=EPhase::Transfer;
            if (!RequestCave()) Release(true);
            break;
        }
        if (Near(Pos,GetActorLocation(),TriggerRadius) && Exploring(PC,P) && !BeginFall(PC,P))
            Phase=EPhase::WaitingForClear;
        break;
    case EPhase::Falling:
        {
            if (!IsValid(Player) || !IsValid(FallGuide) || !IsValid(FixedCamera) || Elapsed>8.f)
            { Release(true); break; }
            const float Time=Player->GetCurrentTime().AsSeconds();
            if (!bFX && Time>.46f)
            {
                if (Dust) DustFX=UGameplayStatics::SpawnEmitterAtLocation(this,Dust,GetActorLocation()+FVector(0,0,20));
                bFX=true;
            }
            float Drop=GuideStart.Z-FallGuide->GetActorLocation().Z;
            P->SetActorLocation(Before-FVector(0,0,Drop),false,nullptr,ETeleportType::TeleportPhysics);
            if (!bFaded && Time>1.60f) { Dim(); FadeTime=Elapsed; }
            if (Time>=2.12f && bFaded && Elapsed-FadeTime>.38f)
            {
                TransferTarget=HollowOrigin+Landing;
                Phase=EPhase::Transfer;
                Elapsed=0;
                if (Drop<250 || !RequestCave()) Release(true);
            }
        }
        break;
    case EPhase::Transfer:
        if (IsValid(Hollow) && Hollow->IsLevelVisible() && Elapsed>.4f) Transfer(true);
        else if (Elapsed>20.f) Release(true);
        break;
    case EPhase::Underground:
        if (!InRoom) { RestoreSurfaceCheckpoint(); Phase=EPhase::Idle; bWasInCave=false; break; }
        TrackFooting(P);
        if (Exploring(PC,P)) MoveSpiders(P,Dt);
        if (Elapsed>1.f && (Near(Local,FarExit,116) || Near(Local,BackExit,111)) && Exploring(PC,P))
        {
            bWasInCave=true;
            Freeze(PC,P);
            Dim();
            TransferTarget=ReturnPoint;
            Phase=EPhase::Leaving;
        }
        break;
    case EPhase::Leaving:
        if (Elapsed>.41f) Transfer(false);
        break;
    }
}

void ASilkHollowEntrance::EndPlay(const EEndPlayReason::Type Reason)
{
    RestoreSurfaceCheckpoint();
    if (LockedPC.IsValid() || Lead.IsValid()) Release(true);
    Super::EndPlay(Reason);
}
