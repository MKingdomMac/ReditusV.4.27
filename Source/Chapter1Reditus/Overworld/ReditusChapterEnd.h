#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ReditusChapterEnd.generated.h"

UCLASS()
class CHAPTER1REDITUS_API UReditusChapterEnd : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    /** Called only by the delivered DealWithBandits branch of the High Priest. */
    UFUNCTION(BlueprintCallable,Category="Reditus|Story",meta=(DefaultToSelf="Priest"))
    static bool ReportToHighPriest(AActor* Priest);
};

class SQuickSandRescue;
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FReditusNeoVRescued);

UCLASS()
class CHAPTER1REDITUS_API AReditusFelnisRescue : public AActor
{
    GENERATED_BODY()
public:
    AReditusFelnisRescue();
    UPROPERTY(EditAnywhere,Category="Rescue",meta=(ClampMin="100"))
    float PromptRadius=560.f;
    /** Fires after the save flag is set, input is restored and the panel is removed. */
    UPROPERTY(BlueprintAssignable,Category="Rescue")
    FReditusNeoVRescued OnNeoVRescued;
    /** Use this from an authored sequence's Finished event in place of the local button prompt. */
    UFUNCTION(BlueprintCallable,Category="Rescue")
    bool StartNeoVRescue();
    UPROPERTY(EditAnywhere,Category="Rescue")
    bool bShowRescuePrompt=true;
#if WITH_EDITORONLY_DATA
    UPROPERTY(EditAnywhere,AdvancedDisplay,Category="Rescue")
    bool bPreviewDraftScenes=false;
#endif
    static bool HasSetWaypoints(const UObject* Controller);
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    void CloseRescue(bool bRescued);
private:
    bool CanStartRescue() const;
    void ShowPanel();
    bool ActivatePanel();
    TSharedPtr<SWidget> Layer;
    TSharedPtr<SQuickSandRescue> Panel;
    TWeakObjectPtr<AActor> UnbuiltExit;
    bool bPlaying=false;
    bool bDone=false;
    void ClearLayer();
};

