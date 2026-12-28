#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ReditusHeremusRose.generated.h"

class UMaterialInterface;
class UPaperFlipbookComponent;
class ULevelSequencePlayer;

USTRUCT(BlueprintType)
struct CHAPTER1REDITUS_API FReditusRoseProgress
{
    GENERATED_BODY()

    UPROPERTY(SaveGame, BlueprintReadOnly, Category="Heremus Rose") float ScentSeconds = 0;
    UPROPERTY(SaveGame, BlueprintReadOnly, Category="Heremus Rose") bool bPicked = false;
    UPROPERTY(SaveGame, BlueprintReadOnly, Category="Heremus Rose") bool bLeftBank = false;
    UPROPERTY(SaveGame, BlueprintReadOnly, Category="Heremus Rose") bool bBoarmaugDefeated = false;
};

// The oasis streams into Deep Heremus. Keep the timer with the party and the
// encounter with its streamed level. No pawn or costume is replaced.
UCLASS()
class CHAPTER1REDITUS_API UReditusHeremusRose : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    UFUNCTION(BlueprintCallable, Category="Heremus Rose", meta=(DefaultToSelf="Item"))
    static void ApplyBoarScent(AActor* Item, UMaterialInterface* Coating);

    UFUNCTION(BlueprintCallable, Category="Heremus Rose", meta=(DefaultToSelf="Rose"))
    static void RegisterNorthRose(AActor* Rose, bool AllowSkipPicking = true, bool AllowSkipEncounter = true);

    UFUNCTION(BlueprintCallable, Category="Heremus Rose", meta=(DefaultToSelf="Rose"))
    static void PickNorthRose(AActor* Rose);

private:
    FReditusRoseProgress* Progress() const;
    void TickRose(UWorld* World, ELevelTick TickType, float DeltaSeconds);
    void UpdateCostumes(UWorld* World, bool bCovered);
    void ReleaseCostumes();
    void StartScene(bool bSafe, bool bReturn);
    UFUNCTION() void FinishScene();
    bool StartBattle();
    UFUNCTION() void BattleOver(uint8 Result);
    void UnbindBattle();

    FDelegateHandle TickHandle;
    TWeakObjectPtr<ULevel> Oasis;
    TWeakObjectPtr<AActor> Plant;
    bool bAllowSkipPicking = true;
    bool bAllowSkipEncounter = true;
    TWeakObjectPtr<AActor> Battle;
    UPROPERTY(Transient) ULevelSequencePlayer* Scene = nullptr;
    UPROPERTY(Transient) UMaterialInterface* ScentMaterial = nullptr;
    UPROPERTY(Transient) TMap<UPaperFlipbookComponent*, UMaterialInterface*> Previous;
    FVector Site = FVector::ZeroVector;
    float CheckDelay = 0;
    bool bPicking = false;
    bool bCheckLegacy = false;
    void WorldCleanup(UWorld* World, bool, bool);
    FDelegateHandle CleanupHandle;
    bool bSawDialogue = false;
};
