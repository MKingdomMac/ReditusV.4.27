#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SilkHollowEntrance.generated.h"

class ACameraActor;
class ALevelSequenceActor;
class ULevelSequence;
class ULevelSequencePlayer;
class ULevelStreamingDynamic;
class UPaperTileMapComponent;
class UParticleSystem;
class USoundBase;

// Keep the existing controller, party, story flags and combat setup alive while underground.
UCLASS(Blueprintable)
class REDITUSSILKHOLLOW_API ASilkHollowEntrance : public AActor
{
    GENERATED_BODY()
public:
    ASilkHollowEntrance();
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    UPROPERTY(EditInstanceOnly, Category="Collapse") AActor* Terrain;
    UPROPERTY(EditInstanceOnly, Category="Collapse") AActor* Support;
    UPROPERTY(EditInstanceOnly, Category="Collapse") AActor* FallGuide;
    UPROPERTY(EditInstanceOnly, Category="Collapse") TArray<AActor*> Fragments;
    UFUNCTION(BlueprintCallable, Category="Collapse") bool BakeCollapse();
    UPROPERTY(EditAnywhere, Category="Collapse") ULevelSequence* Collapse;
    /** Keep the fall mandatory by default. Skipping still transfers the party. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Collapse") bool bAllowSkip = false;
    UPROPERTY(EditAnywhere, Category="Collapse") USoundBase* Rumble;
    UPROPERTY(EditAnywhere, Category="Collapse") UParticleSystem* Dust;
    UPROPERTY(EditAnywhere, Category="Collapse") FVector CameraOffset = FVector(46,478,474);
    UPROPERTY(EditAnywhere, Category="Collapse", meta=(ClampMin="20",ClampMax="110")) float TriggerRadius=76;
    UPROPERTY(EditAnywhere, Category="Cavern") TSoftObjectPtr<UWorld> Destination;
    UPROPERTY(EditAnywhere, Category="Cavern") FVector HollowOrigin=FVector(-60000,0,0);
    UPROPERTY(EditAnywhere, Category="Cavern") FVector Landing=FVector(0,-285,0);
    UPROPERTY(EditAnywhere, Category="Cavern") FVector ReturnPoint=FVector(15740,-15360,1765);
    UPROPERTY(EditAnywhere, Category="Cavern") FVector FarExit=FVector(478,-18520,0);
    UPROPERTY(EditAnywhere, Category="Cavern") FVector BackExit=FVector(0,65,0);


    UPROPERTY(EditAnywhere, Category="Cavern|Spiders", meta=(ClampMin="0")) float PatrolSpeed=200.f;
    UPROPERTY(EditAnywhere, Category="Cavern|Spiders", meta=(ClampMin="0")) float ChaseSpeed=250.f;
    UPROPERTY(EditAnywhere, Category="Cavern|Spiders", meta=(ClampMin="0")) float ChaseRange=420.f;

private:
    struct FPatrol
    {
        TWeakObjectPtr<class ACharacter> Enemy;
        FVector Home;
        TArray<FVector> Points;
        int32 Next=0;
        float Wait=0.f;
        float Pause=1.f;
    };
    TArray<FPatrol> Patrols;
    UFUNCTION() void PrepareEncounters();
    UFUNCTION() void SkipCollapse();
    void MoveSpiders(APawn* Party, float Dt);
    void TrackFooting(APawn* Party);
    void RestoreSurfaceCheckpoint();
    TWeakObjectPtr<APawn> CheckpointPawn;
    FVector SurfaceCheckpoint=FVector::ZeroVector;
    FVector LastFooting=FVector::ZeroVector;
    bool bHasFooting=false;
    enum class EPhase : uint8 { Idle, Falling, Transfer, Underground, Leaving, WaitingForClear };
    EPhase Phase=EPhase::Idle;
    UPROPERTY(Transient) ULevelStreamingDynamic* Hollow;
    UPROPERTY(Transient) ULevelSequencePlayer* Player;
    UPROPERTY(Transient) ALevelSequenceActor* SequenceActor;
    UPROPERTY(Transient) ACameraActor* FixedCamera;
    UPROPERTY(Transient) class UPaperTileMap* SavedTiles;
    TWeakObjectPtr<APawn> Lead;
    TWeakObjectPtr<APlayerController> LockedPC;
    TWeakObjectPtr<AActor> OriginalView;
    FVector Before,GuideStart,TransferTarget;
    float Elapsed=0, FadeTime=0;
    uint8 SavedMode=0, SavedCustom=0;
    bool bWasColliding=false, bWasBlocked=false, bWasSupportHidden=false;
    bool bCut=false, bFaded=false, bWasInCave=false, bFX=false;
    UPROPERTY(Transient) class UParticleSystemComponent* DustFX;
    FVector2D EntryTile=FVector2D(14,82);
    bool RequestCave();
    bool BeginFall(APlayerController* PC,APawn* Pawn);
    void Freeze(APlayerController* PC,APawn* Pawn);
    void Release(bool bRestorePosition);
    void CloseFloor();
    void Transfer(bool bEntering);
    void Dim();
};
