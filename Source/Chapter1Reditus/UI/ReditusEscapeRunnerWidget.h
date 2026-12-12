#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "ReditusEscapeRunnerWidget.generated.h"

class SReditusEscapeRunner;

/** Original pixel runner, drawn natively at the timing bar's moving fill edge. */
UCLASS()
class CHAPTER1REDITUS_API UReditusEscapeRunnerWidget : public UWidget
{
    GENERATED_BODY()
public:
    void Configure(FLinearColor Color,float FramesPerSecond,bool bRunning);
    UFUNCTION(BlueprintPure,Category="Battle HUD|Escape") int32 GetAnimationFrame() const;
    virtual void ReleaseSlateResources(bool bReleaseChildren) override;
protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
private:
    TSharedPtr<SReditusEscapeRunner> Runner;
    FLinearColor Tint=FLinearColor(0.05f,0.45f,1.f,1.f);
    float AnimationFPS=10.f;
    bool bAnimate=false;
};
