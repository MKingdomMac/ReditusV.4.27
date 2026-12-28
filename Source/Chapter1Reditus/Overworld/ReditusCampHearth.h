#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/DataTable.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Dialogue.h"
#include "ReditusCampHearth.generated.h"

class UDialogue;
class ULevelSequence;
class ULevelSequencePlayer;
class UUserWidget;

USTRUCT(BlueprintType)
struct CHAPTER1REDITUS_API FReditusCampProgress
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, SaveGame, Category="Camp") bool bIntroComplete = false;
    UPROPERTY(BlueprintReadOnly, SaveGame, Category="Camp") bool bSolo = false;
    UPROPERTY(BlueprintReadOnly, SaveGame, Category="Camp") bool bReunited = false;
    UPROPERTY(BlueprintReadOnly, SaveGame, Category="Camp") TArray<FName> Active;
    UPROPERTY(BlueprintReadOnly, SaveGame, Category="Camp") TArray<FName> Unlocked;
    UPROPERTY(BlueprintReadOnly, SaveGame, Category="Camp") TArray<FName> StayingBehind;
};

UCLASS()
class CHAPTER1REDITUS_API UReditusCampStoryLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="Deep Heremus")
    static bool BeginDeepHeremusIntro(APlayerController* Controller);
    UFUNCTION(BlueprintCallable, Category="Deep Heremus")
    static void CompleteDeepHeremusIntro(APlayerController* Controller);
};

class SWidget;
class UReditusQuestSubsystem;

/** A camp hand-in, or one uniquely identified search site in the ruins. */
UCLASS()
class CHAPTER1REDITUS_API AReditusCampHearth : public AActor
{
    GENERATED_BODY()
public:
    AReditusCampHearth();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Camp")
    FDataTableRowHandle Quest;

    /** Leave empty for the hand-in. Each search site must keep its own stable name across saves. */
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Camp")
    FName SalvageID;

    /** Prompt shown before searching this part of the ruins. */
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Camp")
    FText SearchLabel;

    /** What this search yielded, revealed only after the inventory transaction succeeds. */
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Camp")
    FText FindLabel;

    /** The glint on a searchable ruin, or the flame and light at the finished hearth. */
    UPROPERTY(EditInstanceOnly, Category="Camp")
    TArray<AActor*> DisplayActors;

    UPROPERTY(EditInstanceOnly, Category="Camp", meta=(ClampMin="30"))
    float Reach = 145.f;

    UFUNCTION(BlueprintCallable, Category="Camp")
    bool InteractWithCamp();

    /** True at the shelter after the fuel hand-in, including on later visits. */
    UFUNCTION(BlueprintPure, Category="Camp")
    bool HasCampFuel() const;

    UPROPERTY(EditInstanceOnly, Category="Camp|Story") ULevelSequence* CampSequence = nullptr;
    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Camp|Story", meta=(DisplayName="Allow Skip (Camp Conversation)"))
    bool bAllowCampSkip = true;
    UPROPERTY(EditInstanceOnly, Category="Camp|Story") UDialogue* CampConversation = nullptr;
    UPROPERTY(EditInstanceOnly, Category="Camp|Story") UDialogue* HandInDialogue = nullptr;
    /** First entry only. Plays the exhaustion and fuel request before Airloft takes over. */
    UPROPERTY(EditInstanceOnly, Category="Camp|Story") ULevelSequence* ArrivalSequence = nullptr;
    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Camp|Story", meta=(DisplayName="Allow Skip (Arrival)"))
    bool bAllowArrivalSkip = true;
    UPROPERTY(EditInstanceOnly, Category="Camp|Story") UDialogue* Briefing = nullptr;
    UPROPERTY(EditInstanceOnly, Category="Camp|Story") TSubclassOf<UUserWidget> DialogueClass;
    UPROPERTY(EditInstanceOnly, Category="Camp|Story") TArray<AActor*> WaitingParty;
    UPROPERTY(EditInstanceOnly, Category="Camp|Story") AActor* AirloftStandIn = nullptr;
    UPROPERTY(EditInstanceOnly, Category="Camp|Story", meta=(ClampMin="0")) float IgnitionTime = 1.6f;

    /** Optional score and ambience for the marked camp sequence. */
    UPROPERTY(EditInstanceOnly, Category="Camp|Story") class USoundBase* CampTheme = nullptr;
    UPROPERTY(EditInstanceOnly, Category="Camp|Story") USoundBase* CampWind = nullptr;

    bool CanGiveFuel(APlayerController* PC) const;
    void ConfirmFuel(APlayerController* PC);

    UFUNCTION(BlueprintCallable, Category="Camp")
    bool LightCampfire();

private:
    UFUNCTION() void Refresh();
    UFUNCTION() void FinishScene();
    bool StartCampSequence(bool bArrival = false);
    bool bArriving = false;
    bool OpenDialogue(UDialogue* Dialogue);
    void AdvanceStory();
    void FollowCampLine();
    void FadeCampSound();
    UPROPERTY(Transient) class UAudioComponent* Score = nullptr;
    UPROPERTY(Transient) UAudioComponent* Storm = nullptr;
    TMap<int32, float> DialogueStarts;
    int32 LastCampLine = INDEX_NONE;
    float DialogueEnd = 0.f;
    bool bFireLit = false;
    bool bInVision = false;
    void SetStoryInput(bool Locked);
    bool SendAirloft();
    bool RejoinParty();
    void SetCampCast(bool Waiting, bool ShowAirloft);

    enum class EPhase : uint8 { Free, Found, Choosing, Opening, Talking, Ending };
    EPhase Phase = EPhase::Free;
    bool bConfirmed = false;
    bool bLocked = false;
    bool bPreviousCursor = false;
    UPROPERTY(Transient) ULevelSequencePlayer* Player = nullptr;
    UPROPERTY(Transient) UUserWidget* Conversation = nullptr;
    UFUNCTION() void QuestChanged(FDataTableRowHandle Changed);
    void InitializeCamp();
    void PressInteract();
    void SetPrompt(bool Enabled);
    void ShowFind();
    void CloseFind();
    TSharedPtr<SWidget> MakeMessage(const FText& Text, float Bottom) const;
    bool InReach(APlayerController* PC) const;
    void Display(bool Show);

    TWeakObjectPtr<UReditusQuestSubsystem> System;
    TWeakObjectPtr<APlayerController> Listening;
    TSharedPtr<SWidget> Prompt;
    FTimerHandle StartTimer;
    bool bAvailable = false;
    bool bBusy = false;
    int32 Required = 0;
    FName Item;
};



/** The dialogue's successful response requires the current quest's actual item and amount. */
UCLASS(EditInlineNew, meta=(DisplayName="Camp - Has salvaged fuel"))
class CHAPTER1REDITUS_API UReditusCampFuelCondition : public UDialogueConditions
{
    GENERATED_BODY()
public:
    virtual bool IsConditionMet_Internal(APlayerController* ConsideringPlayer, AActor* NPCActor) override;
};

/** Arm the hand-in only on the successful branch. Wait for dialogue dismissal before starting the camera. */
UCLASS(EditInlineNew, meta=(DisplayName="Camp - Give fuel to Augustus"))
class CHAPTER1REDITUS_API UReditusCampFuelEvent : public UDialogueEvents
{
    GENERATED_BODY()
public:
    virtual void RecieveEventTriggered_Implementation(APlayerController* ConsideringPlayer, AActor* NPCActor) override;
};
