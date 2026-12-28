#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/DataTable.h"
#include "Dialogue.h"
#include "ReditusHouseChallenge.generated.h"

class UDialogueUserWidget;
class ALevelSequenceActor;
class UPaperFlipbook;
class UPaperFlipbookComponent;
class UUserWidget;

UCLASS(EditInlineNew, meta=(DisplayName="Follow His Hissness outside"))
class CHAPTER1REDITUS_API UHouseChallengeEvent : public UDialogueEvents
{
    GENERATED_BODY()
public:
    virtual void RecieveEventTriggered_Implementation(APlayerController* Player,AActor* NPCActor) override;
};

/** The cat's two story shots surround a standard on-level battle. */
UCLASS()
class CHAPTER1REDITUS_API AReditusHouseChallenge : public AActor
{
    GENERATED_BODY()
public:
    AReditusHouseChallenge();
    virtual void BeginPlay() override;
    virtual void Tick(float Seconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY(EditInstanceOnly,Category="House") AActor* Cat;
    UPROPERTY(EditInstanceOnly,Category="House") AActor* CatInteraction;
    UPROPERTY(EditInstanceOnly,Category="House") AActor* Arena;
    UPROPERTY(EditInstanceOnly,Category="House") ALevelSequenceActor* Chase;
    UPROPERTY(EditInstanceOnly,Category="House") ALevelSequenceActor* Aftermath;
    UPROPERTY(EditInstanceOnly,Category="House") UDialogue* Defeat;
    UPROPERTY(EditInstanceOnly,Category="House") TSubclassOf<UUserWidget> DialogueClass;
    UPROPERTY(EditInstanceOnly,Category="House") FDataTableRowHandle Quest;
    UPROPERTY(EditInstanceOnly,Category="House") UPaperFlipbook* Fever;
    UPROPERTY(EditInstanceOnly,Category="House") UPaperFlipbook* Rake;
    UPROPERTY(EditInstanceOnly,Category="House") UPaperFlipbook* Seated;
    UPROPERTY(EditInstanceOnly,Category="House") FVector Outside=FVector(-443,140,52);
    void Follow(APlayerController* Player);
    static AReditusHouseChallenge* FindRunning(AActor* Encounter);
    void RecordDefeat();
    bool IsReturningFromDefeat() const { return Step==EStep::Returning; }
private:
    enum class EStep : uint8 { Home, Asking, Reply, Leaving, Fighting, Lost, Returning, Landing, Lines };
    EStep Step=EStep::Home;
    float Elapsed=0.f;
    bool Locked=false;
    bool WasHidden=false;
    TWeakObjectPtr<AActor> BattleLens;
    TWeakObjectPtr<UPaperFlipbookComponent> Pouncer;
    FVector Rest;
    void UpdateBattle();
    void Land();
    TWeakObjectPtr<APlayerController> Player;
    TWeakObjectPtr<APawn> Explorer;
    TWeakObjectPtr<UDialogueUserWidget> Conversation;
    void Enter(EStep Next);
    bool PlayShot(ALevelSequenceActor* Scene);
    bool StartBattle();
    void Lock(bool Hold);
    void Finish();
    void UnbindBattle();
    bool SayLines(UDialogue* Dialogue, AActor* Speaker);
    UFUNCTION() void AskCat();
    void ResetInteraction();
    UFUNCTION() void BattleOver(uint8 Result);
};

