#pragma once

#include "CoreMinimal.h"
#include "AITypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "ReditusDialoguePatrol.generated.h"

class UAIPerceptionComponent;
class UBrainComponent;
class UPathFollowingComponent;
class UDialogueUserWidget;

/** Shared by EnemyNPC instances. Only the overworld enemies stop, so UMG and Sequencer keep ticking. */
UCLASS()
class UReditusDialoguePatrol : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    void RegisterEnemy(APawn* Enemy);
    void UnregisterEnemy(APawn* Enemy);
    static bool IsHeld(UWorld* World);

private:
    // Empty handles mean another system already had this part of the AI stopped.
    struct FHold
    {
        TWeakObjectPtr<UBrainComponent> Brain;
        TWeakObjectPtr<UPathFollowingComponent> Path;
        TWeakObjectPtr<UAIPerceptionComponent> Sight;
        FAIRequestID Move;
        void Pause(APawn* Enemy);
        void Release();
    };
    TMap<TWeakObjectPtr<APawn>, FHold> Enemies;
    bool bHeld = false;
    void BeforeActors(UWorld* World, ELevelTick TickType, float Delta);
    void WatchDialogue(UDialogueUserWidget* Widget);
    void AfterActors(UWorld* World, ELevelTick TickType, float Delta);
    TArray<TWeakObjectPtr<UDialogueUserWidget>> Readers;
};
