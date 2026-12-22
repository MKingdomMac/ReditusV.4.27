#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ReditusWebTrap.generated.h"

class UProceduralMeshComponent;
class UMaterialInterface;
class UDataTable;
class SWidget;
class STextBlock;

UENUM(BlueprintType)
enum class ESilkWeave : uint8 { Orb, Veil, Torn };

/** Grounded silk curtain. The ribbons are visual only. */
UCLASS()
class CHAPTER1REDITUS_API AReditusWebTrap : public AActor
{
    GENERATED_BODY()
public:
    AReditusWebTrap();
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void PreRegisterAllComponents() override;
    UPROPERTY(Transient) UProceduralMeshComponent* Filaments;
    UPROPERTY(EditAnywhere, Category="Silk") UMaterialInterface* SilkMaterial;
    UPROPERTY(EditAnywhere, Category="Silk") ESilkWeave Weave = ESilkWeave::Orb;
    UPROPERTY(EditAnywhere, Category="Silk") int32 WeaveSeed = 21;
    UPROPERTY(EditAnywhere, Category="Silk", meta=(MakeEditWidget="true")) FVector LeftTie = FVector(-130,0,155);
    UPROPERTY(EditAnywhere, Category="Silk", meta=(MakeEditWidget="true")) FVector RightTie = FVector(130,0,155);
    UFUNCTION(BlueprintCallable,CallInEditor,Category="Silk") void SpinWeb();
    UPROPERTY(EditAnywhere, Category="Silk", meta=(ClampMin="1",ClampMax="50")) int32 PressesToEscape = 12;
    UPROPERTY(EditAnywhere, Category="Silk") UDataTable* StatusTable;
    // Called only once the initial battle roster and the ATB clock are live.
    static void BeginEncounter(AActor* Battle, AActor* Enemy, const TArray<AActor*>& Party);
private:
    bool Within(ACharacter* Pawn, float Margin) const;
    void Snag(APlayerController* PC, ACharacter* Pawn);
    void Struggle();
    void Release();
    void HidePrompt();
    void ShowProgress();
    TWeakObjectPtr<APlayerController> Captured;
    TWeakObjectPtr<ACharacter> Lead;
    TSharedPtr<SWidget> Prompt;
    TSharedPtr<STextBlock> Counter;
    int32 Presses=0;
    float Transition=0.f;
    bool bSpent=false, bInContact=false;
};
