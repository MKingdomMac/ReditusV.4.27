#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ReditusRefuge.generated.h"

class UCameraComponent;
class UTextRenderComponent;
class UPaperFlipbookComponent;
class UMaterialInstanceDynamic;

/** Fixed camera rooms in the same persistent level. The stair landings join the rooms. */
UCLASS()
class CHAPTER1REDITUS_API AReditusRefuge : public AActor
{
    GENERATED_BODY()
public:
    AReditusRefuge();
    virtual void Tick(float DeltaSeconds) override;
    virtual void BeginPlay() override;
    virtual void OnConstruction(const FTransform& Transform) override;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Refuge") UStaticMeshComponent* Interior;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Refuge") UCameraComponent* RoomCamera;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Refuge") UTextRenderComponent* Hint;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Refuge") UPaperFlipbookComponent* Recovery;
    UPROPERTY(EditInstanceOnly, Category="Refuge") bool UseRoomCamera=true;
    UPROPERTY(EditAnywhere, Category="Refuge", meta=(ClampMin="1800",ClampMax="2176")) float ViewWidth=2176;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Refuge") bool bNight=false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Refuge") bool bShowPatient=true;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Refuge") int32 CurrentRoom=5;
    UFUNCTION(BlueprintCallable,Category="Refuge") void SetLookoutNight(bool Night);
private:
    UPROPERTY() UStaticMeshComponent* Quilt;
    UPROPERTY() TArray<UStaticMeshComponent*> Rooms;
    UPROPERTY(Transient) UMaterialInstanceDynamic* Backdrop=nullptr;
    TWeakObjectPtr<class UUserWidget> OutdoorMap;
    float MapCheck=0.f;
    bool Entered=false;
    float Cooldown=0.f;
    bool bAtLanding=false;
    bool bLeavingStairs=false;
    void Aim(int32 Room);
    void Arrive(ACharacter* Hero,int32 Room,float X,float Y,float Height=0.f);
};

