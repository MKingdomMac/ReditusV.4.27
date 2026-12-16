#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/Actor.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "TimerManager.h"
#include "ReditusDefenseEncounter.generated.h"

class APawn;
class APlayerController;
class SVerticalBox;
class AReditusDefenseEncounter;

UENUM(BlueprintType)
enum class EReditusDefenseSetupMode : uint8 { FixedSquads, ReserveDraft };
UENUM(BlueprintType)
enum class EReditusDefenseState : uint8 { Unstarted, Setup, Running, Succeeded, Failed };

USTRUCT(BlueprintType)
struct FReditusDefenseSquad
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Squad") TArray<FName> Units;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Squad",meta=(MakeEditWidget=true)) FTransform StartTransform;
};

USTRUCT(BlueprintType)
struct FReditusDefenseRoute
{
    GENERATED_BODY()
    /** Existing roaming EnemyNPCs, with their existing battle definitions and levels. */
    UPROPERTY(EditInstanceOnly,BlueprintReadWrite,Category="Route") TArray<AActor*> Attackers;
    /** Ordered map actors. The encounter objective is appended as the final destination. */
    UPROPERTY(EditInstanceOnly,BlueprintReadWrite,Category="Route") TArray<AActor*> Waypoints;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Route",meta=(ClampMin="1")) float AdvanceSpeed=100.f;
};

/** Local assignment model; never writes to the controller's roster arrays. */
UCLASS(BlueprintType)
class CHAPTER1REDITUS_API UReditusDefenseDraft : public UObject
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly,Category="Defense") TArray<FReditusDefenseSquad> Squads;
    UPROPERTY(BlueprintReadOnly,Category="Defense") TArray<FName> Eligible;
    UPROPERTY(BlueprintReadOnly,Category="Defense") int32 MaximumSquadSize=4;
    UFUNCTION(BlueprintCallable,Category="Defense") void Initialize(const TArray<FName>& Reserves,const TArray<FName>& Active,int32 Maximum);
    UFUNCTION(BlueprintCallable,Category="Defense") bool Assign(FName Unit,int32 SquadIndex);
    UFUNCTION(BlueprintCallable,Category="Defense") bool Remove(FName Unit);
    UFUNCTION(BlueprintPure,Category="Defense") bool Validate(FText& Reason) const;
    UFUNCTION(BlueprintPure,Category="Defense") int32 AdditionalUnitsNeeded() const { return FMath::Max(0,3-Eligible.Num()); }
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FReditusDefenseStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FReditusDefenseSucceeded);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FReditusDefenseFailed,int32,RouteIndex,AActor*,Attacker);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FReditusDefenseSquadChanged,int32,SquadIndex);

/** Place one in the encounter map; select Fixed Squads or Reserve Draft in Details. */
UCLASS(Blueprintable)
class CHAPTER1REDITUS_API AReditusDefenseEncounter : public AActor
{
    GENERATED_BODY()
public:
    AReditusDefenseEncounter();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Defense|Setup") EReditusDefenseSetupMode SetupMode=EReditusDefenseSetupMode::FixedSquads;
    /** Exactly three squads. Transforms are relative to this encounter actor. */
    UPROPERTY(EditAnywhere,EditFixedSize,BlueprintReadWrite,Category="Defense|Setup") TArray<FReditusDefenseSquad> FixedSquads;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Defense|Setup",meta=(ClampMin="1",ClampMax="4")) int32 MaximumSquadSize=4;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Defense|Setup") bool AutoStart=false;
    /** Hold the fixed squads' attackers offstage until the scene calls RequestStart. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Defense|Setup") bool StageAttackers=false;
    /** In turn-based combat the player cannot switch squads or intercept other lanes. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Defense|Routes") bool PauseRoutesDuringBattle=false;
    UPROPERTY(EditInstanceOnly,BlueprintReadWrite,Category="Defense|Routes") AActor* Objective=nullptr;
    UPROPERTY(EditAnywhere,EditFixedSize,BlueprintReadWrite,Category="Defense|Routes") TArray<FReditusDefenseRoute> Routes;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Defense|Routes",meta=(ClampMin="1")) float ObjectiveReachRadius=80.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Defense|Routes",meta=(ClampMin="1")) float WaypointReachRadius=40.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Defense|Presentation") bool ShowSquadControls=true;

    UPROPERTY(VisibleInstanceOnly,BlueprintReadOnly,Transient,Category="Defense|Runtime") EReditusDefenseState State=EReditusDefenseState::Unstarted;
    UPROPERTY(VisibleInstanceOnly,BlueprintReadOnly,Transient,Category="Defense|Runtime") int32 SelectedSquad=0;
    UPROPERTY(VisibleInstanceOnly,BlueprintReadOnly,Transient,Category="Defense|Runtime") FText Status;
    UPROPERTY(BlueprintReadOnly,Transient,Category="Defense|Runtime") UReditusDefenseDraft* Draft=nullptr;
    UPROPERTY(BlueprintAssignable,Category="Defense") FReditusDefenseStarted OnDefenseStarted;
    UPROPERTY(BlueprintAssignable,Category="Defense") FReditusDefenseSucceeded OnDefenseSucceeded;
    UPROPERTY(BlueprintAssignable,Category="Defense") FReditusDefenseFailed OnDefenseFailed;
    UPROPERTY(BlueprintAssignable,Category="Defense") FReditusDefenseSquadChanged OnSquadChanged;

    UFUNCTION(BlueprintCallable,Category="Defense") bool RequestStart(APlayerController* Player=nullptr);
    UFUNCTION(BlueprintCallable,Category="Defense") bool StartDefense();
    UFUNCTION(BlueprintCallable,Category="Defense") void CancelSetup();
    UFUNCTION(BlueprintCallable,Category="Defense") bool SwitchSquad(int32 SquadIndex);
    UFUNCTION(BlueprintCallable,Category="Defense") void MarkAttackerDefeated(AActor* Attacker);
    UFUNCTION(BlueprintCallable,Category="Defense") void FailDefense(int32 RouteIndex,AActor* Attacker);
    UFUNCTION(BlueprintPure,Category="Defense") bool CanStart(FText& Reason) const;
    UFUNCTION(BlueprintPure,Category="Defense") TArray<FName> GetSquadUnits(int32 SquadIndex) const;
    UFUNCTION(BlueprintPure,Category="Defense") int32 GetRemainingAttackers(int32 RouteIndex) const;
    UFUNCTION(BlueprintPure,Category="Defense") APlayerController* GetDefensePlayer() const { return Player; }
    UFUNCTION(BlueprintPure,Category="Defense") bool HasLocalRoster() const;
    bool BeginAttackerBattle(AActor* Attacker);
    static AReditusDefenseEncounter* FindFor(const UObject* Context);

private:
    UPROPERTY(Transient) APlayerController* Player=nullptr;
    UPROPERTY(Transient) TArray<FReditusDefenseSquad> Assignments;
    UPROPERTY(Transient) TArray<APawn*> SquadPawns;
    UPROPERTY(Transient) TArray<APawn*> MemberPawns;
    UPROPERTY(Transient) TArray<int32> MemberSquads;
    UPROPERTY(Transient) APawn* OriginalPawn=nullptr;
    UPROPERTY(Transient) class UReditusDefenseWidget* Screen=nullptr;
    UPROPERTY(Transient) AActor* BattleActor=nullptr;
    TMap<FName,TWeakObjectPtr<UObject>> OriginalReferences;
    TArray<FName> TemporaryUnitData;
    TArray<TWeakObjectPtr<AActor>> OriginalFollowers;
    TArray<bool> FollowerWasHidden;
    TArray<bool> FollowerHadCollision;
    FTransform OriginalTransform;
    FTransform LeaderTransform;
    bool AwaitingPartyReturn=false;
    void ParkReturn();
    bool OriginalPawnHidden=false,OriginalPawnCollision=true,OriginalCursor=false;
    bool InputPushed=false,RestorePending=false;
    int32 BattleAttacker=INDEX_NONE;
    FTimerHandle AutoStartTimer;
    struct FAttacker
    {
        TWeakObjectPtr<AActor> Actor;
        int32 Route=0,NextWaypoint=0;
        bool Defeated=false,BrainWasRunning=false;
        bool Collision=true,RearAutoStart=false,HadRear=false,HadMovement=false;
        uint8 MovementMode=0,CustomMovementMode=0;
    };
    TArray<FAttacker> Attackers;
    void AdoptPawn(APawn* Pawn);
    void RestorePlayer();
    void StopRoutes();
    void HoldRoutes();
    void ReleaseHeldRoutes();
    void UpdateInput();
    void CloseScreen();
    bool SpawnSquads(FText& Error);
    APawn* SpawnMember(FName ID,const FTransform& Position);
    void FinishIfClear();
    bool Exploring() const;
    UFUNCTION() void BattleEnded(uint8 Result);
    UFUNCTION() void SelectFirst() { SwitchSquad(0); }
    UFUNCTION() void SelectSecond() { SwitchSquad(1); }
    UFUNCTION() void SelectThird() { SwitchSquad(2); }
    UFUNCTION() void IgnorePartySwitch() {}
};

UCLASS()
class CHAPTER1REDITUS_API UReditusDefenseLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintPure,Category="Defense",meta=(DefaultToSelf="Controller")) static TArray<FName> GetBattlePartyIDs(UObject* Controller);
    UFUNCTION(BlueprintPure,Category="Defense",meta=(WorldContext="Context")) static bool HasEncounterRoster(UObject* Context);
};

UCLASS()
class CHAPTER1REDITUS_API UReditusDefenseWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly,Transient,Category="Defense") AReditusDefenseEncounter* Encounter=nullptr;
    void Refresh();
protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual FReply NativeOnKeyDown(const FGeometry& Geometry,const FKeyEvent& Key) override;
private:
    TSharedPtr<SVerticalBox> Content;
};
