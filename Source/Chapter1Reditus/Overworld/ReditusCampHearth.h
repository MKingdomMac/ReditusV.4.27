#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/DataTable.h"
#include "ReditusCampHearth.generated.h"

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

    /** Explicit dialogue cue for this visit. The hand-in alone leaves the pit cold. */
    UFUNCTION(BlueprintCallable, Category="Camp")
    bool LightCampfire();

private:
    UFUNCTION() void Refresh();
    UFUNCTION() void QuestChanged(FDataTableRowHandle Changed);
    void InitializeCamp();
    void PressInteract();
    void SetPrompt(bool Enabled);
    void ShowFind(int32 Total);
    void ClearFind();
    TSharedPtr<SWidget> MakeMessage(const FText& Text, float Bottom) const;
    bool InReach(APlayerController* PC) const;
    void Display(bool Show);

    TWeakObjectPtr<UReditusQuestSubsystem> System;
    TWeakObjectPtr<APlayerController> Listening;
    TSharedPtr<SWidget> Prompt;
    TSharedPtr<SWidget> FindMessage;
    FTimerHandle FindTimer;
    FTimerHandle StartTimer;
    bool bAvailable = false;
    bool bBusy = false;
    int32 Count = 0;
    int32 Required = 0;
    FName Item;
};

