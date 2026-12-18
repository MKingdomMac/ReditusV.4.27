#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../Presentation/ReditusAmpPresentationRules.h"
#include "../../Presentation/ReditusAmpSpriteMask.h"
#include "PaperFlipbookComponent.h"
#include "Materials/MaterialInterface.h"
#include "../../Presentation/ReditusAmpPresentationComponent.h"
#include "../../ATB/ReditusATBComponent.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusAmpActionCameraTest,"Reditus.Presentation.AmpConfirmedActionCamera",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FReditusAmpActionCameraTest::RunTest(const FString&)
{
    using namespace ReditusAmpPresentation;
    const float Step=1.f/60.f;
    FBlendState Effects; FActionCamera Camera;
    for (int32 I=0; I<360; ++I)
    {
        const int32 Tier=I<60 ? 1 : I<120 ? 2 : I<180 ? 3 : I<240 ? 2 : I<300 ? 1 : 0;
        Effects.Advance(Tier,Step,.45f,.65f);
        Camera.Advance(INDEX_NONE,Step,2.2f,.85f);
        if (!TestEqual(TEXT("AMP adjustment and menu preview never move the camera"),Camera.Amount.Value,0.f)) return false;
        if (I==179) TestTrue(TEXT("Environment/particles still reach full AMP strength"),FMath::IsNearlyEqual(Effects.Strength.Value,1.f));
    }
    for (auto Kind : {EReditusATBActionKind::Attack,EReditusATBActionKind::Skill,EReditusATBActionKind::Overdrive,EReditusATBActionKind::Item,EReditusATBActionKind::Defend,EReditusATBActionKind::Custom})
        for (int32 Tier=0; Tier<=3; ++Tier)
        {
            FReditusATBAction Action;Action.Kind=Kind;Action.AmpCommitted=Tier;
            const bool Expected=Tier>=2 && (Kind==EReditusATBActionKind::Attack || Kind==EReditusATBActionKind::Skill || Kind==EReditusATBActionKind::Overdrive);
            TestEqual(TEXT("Committed level-two/three Attack/Skill/Overdrive qualify"),UReditusAmpPresentationComponent::IsCinematicAction(Action),Expected);
        }
    FReditusATBAction Hack;Hack.Kind=EReditusATBActionKind::Skill;Hack.AmpCommitted=3;Hack.ActionID=TEXT("Hack");
    TestFalse(TEXT("Negotiation never triggers a combat cinematic"),UReditusAmpPresentationComponent::IsCinematicAction(Hack));
    TestFalse(TEXT("Confirmed action holds execution for its smooth lead-in"),Camera.Prepare(100,false));
    float Previous=0.f,LargestStep=0.f;
    for (int32 I=0; I<132; ++I)
    {
        Camera.Advance(100,Step,2.2f,.85f);
        LargestStep=FMath::Max(LargestStep,FMath::Abs(Camera.Amount.Value-Previous)*22.f);Previous=Camera.Amount.Value;
        if (I==14) TestTrue(TEXT("Slow eased entry"),Camera.Amount.Value<.03f);
        if (I<130) TestFalse(TEXT("Repeated dispatch checks never restart or bypass the lead-in"),Camera.Prepare(100,false));
    }
    Camera.Advance(100,Step,2.2f,.85f);
    TestTrue(TEXT("Execution is released after the configured transition"),Camera.Prepare(100,false));
    TestTrue(TEXT("No abrupt frame step"),LargestStep<.4f);
    TestEqual(TEXT("Player uses the existing direction"),Camera.Direction,1.f);
    for (int32 Hit=0; Hit<20; ++Hit)
    {
        TestTrue(TEXT("Multi-hit/AOE callbacks reuse the same completed transition"),Camera.Prepare(100,false));
        Camera.Advance(100,Step,2.2f,.85f);
        TestTrue(TEXT("Action holds its angle without repeated sweeps"),FMath::IsNearlyEqual(Camera.Amount.Value,1.f));
    }
    Camera.Advance(INDEX_NONE,Step,2.2f,.85f);
    TestTrue(TEXT("Action completion begins a smooth return"),Camera.Amount.Value>.99f);
    TestFalse(TEXT("Next cinematic cannot overlap the return"),Camera.Prepare(101,true));
    for (int32 I=0; I<60; ++I) Camera.Advance(INDEX_NONE,Step,2.2f,.85f);
    TestEqual(TEXT("Default view restored exactly"),Camera.Amount.Value,0.f);
    TestFalse(TEXT("Next enemy action begins its own lead-in"),Camera.Prepare(101,true));
    TestEqual(TEXT("Enemy rotation has the opposite sign"),Camera.Direction,-1.f);
    for (int32 I=0; I<140; ++I) Camera.Advance(101,Step,2.2f,.85f);
    TestTrue(TEXT("Enemy execution is released too"),Camera.Prepare(101,true));
    Camera.Abort();
    TestTrue(TEXT("Foreign-view abort never replays the same action"),Camera.Prepare(101,true));
    TestEqual(TEXT("Foreign view has no camera offset"),Camera.Amount.Value,0.f);
    FActionCamera Low,High;Low.Prepare(1,false);High.Prepare(1,false);
    for(int32 I=0; I<20; ++I)Low.Advance(1,.05f,2.2f,.85f);
    for(int32 I=0; I<60; ++I)High.Advance(1,Step,2.2f,.85f);
    TestTrue(TEXT("Camera timing is independent of frame rate"),FMath::IsNearlyEqual(Low.Amount.Value,High.Amount.Value,.00001f));
    FActionCamera Small; Small.Prepare(200,false,2);
    TestEqual(TEXT("Level two retains its distinct camera tier"),Small.AmpLevel,2);
    for (int32 I=0; I<73; ++I) Small.Advance(200,Step,1.2f,.85f);
    TestTrue(TEXT("Level-two lead-in completes using its configured duration"),Small.Prepare(200,false,2));
    for (int32 Tier=0; Tier<=3; ++Tier)
    {
        TestEqual(TEXT("Drafts, previews and unexecuted preparation never darken the world"),ConfirmedEffectTier(Tier,false,false),0);
        TestEqual(TEXT("A confirmed camera lead-in keeps the committed tier"),ConfirmedEffectTier(Tier,false,true),Tier);
        TestEqual(TEXT("Execution keeps its tier after AMP is consumed"),ConfirmedEffectTier(Tier,true,false),Tier);
    }
    const auto* Defaults=GetDefault<UReditusAmpPresentationComponent>();
    TestTrue(TEXT("Level-two shift is subtler than the level-three orbit"),Defaults->Level2OrbitDegrees<Defaults->OrbitDegrees);
    TestTrue(TEXT("AMP still dims the arena lights"),Defaults->DimEnvironmentLights && Defaults->EnvironmentLightDimming>0.f);
    TestTrue(TEXT("Full AMP darkens the background"),BackdropDimming(Defaults->WorldDimming,Defaults->ExposureReductionStops)>.6f);
    TestEqual(TEXT("Zero leaves the background alone"),BackdropDimming(0.f,0.f),0.f);
    TestEqual(TEXT("Each stop halves the remaining background light"),BackdropDimming(.5f,1.f),.75f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusAmpMaskTest,"Reditus.Presentation.AmpSpriteMask",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FReditusAmpMaskTest::RunTest(const FString&)
{
    using namespace ReditusAmpPresentation;
    auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Reditus/AMP/M_AMPBackdrop.M_AMPBackdrop"));
    if (!TestNotNull(TEXT("Backdrop material available"),Material)) return false;
    float Value=-1.f;
    TestTrue(TEXT("Neutral at blend start"),Material->GetScalarParameterValue(FMaterialParameterInfo(TEXT("BackdropDimming")),Value) && Value==0.f);
    TestTrue(TEXT("Stencil ID matches the material"),Material->GetScalarParameterValue(FMaterialParameterInfo(TEXT("CombatantStencil")),Value) && Value==FSpriteMask::Stencil);
    auto* Player=NewObject<UPaperFlipbookComponent>();
    auto* Enemy=NewObject<UPaperFlipbookComponent>();
    Enemy->SetRenderCustomDepth(true);
    Enemy->SetCustomDepthStencilValue(8);
    Enemy->SetCustomDepthStencilWriteMask(ERendererStencilMask::ERSM_8);
    FSpriteMask Mask;
    Mask.Include(Player); Mask.Include(Enemy); Mask.Include(Enemy);
    TestTrue(TEXT("Both sides are protected"),Player->bRenderCustomDepth && Player->CustomDepthStencilValue==FSpriteMask::Stencil && Enemy->CustomDepthStencilValue==FSpriteMask::Stencil);
    Mask.Restore(); Mask.Restore();
    TestTrue(TEXT("Clean up after the effect"),!Mask.HasSprites() && !Player->bRenderCustomDepth && Player->CustomDepthStencilValue==0);
    TestTrue(TEXT("Prior stencil restored"),Enemy->bRenderCustomDepth && Enemy->CustomDepthStencilValue==8 && Enemy->CustomDepthStencilWriteMask==ERendererStencilMask::ERSM_8);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusRearContactCueTest,"Reditus.Presentation.RearContactCue",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FReditusRearContactCueTest::RunTest(const FString&)
{
    auto* World=UWorld::CreateWorld(EWorldType::Game,false);
    if (!TestNotNull(TEXT("Cue fixture world"),World)) return false;
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
    auto* Owner=World->SpawnActor<AActor>();auto* Enemy=World->SpawnActor<AActor>();
    auto* Presenter=NewObject<UReditusAmpPresentationComponent>(Owner);
    Owner->AddInstanceComponent(Presenter);Presenter->RegisterComponent();
    Presenter->PlayRearAmbushContactCue(Enemy);
    TestEqual(TEXT("Contact cue starts immediately before ATB or a battle camera exists"),Presenter->AmbushCueAmount,1.f);
    TInlineComponentArray<UPointLightComponent*> Lights(Owner);
    TestEqual(TEXT("One contact light"),Lights.Num(),1);
    if (Lights.Num()) TestEqual(TEXT("Light reaches full configured contact strength immediately"),Lights[0]->Intensity,Presenter->AmbushLightIntensity);
    TInlineComponentArray<UPostProcessComponent*> Grades(Owner);
    TestEqual(TEXT("One contact grade"),Grades.Num(),1);
    if (Grades.Num()) TestTrue(TEXT("Red grade is visible immediately"),Grades[0]->BlendWeight>0.f);
    Presenter->TickComponent(.1f,LEVELTICK_All,nullptr);
    const float Faded=Presenter->AmbushCueAmount;
    TestTrue(TEXT("Overworld cue fades without waiting for the battle view"),Faded>0.f && Faded<1.f);
    Presenter->PlayRearAmbushContactCue(Enemy);
    TestEqual(TEXT("Rear check and battle-entry hook cannot restart the same contact"),Presenter->AmbushCueAmount,Faded);
    Presenter->TickComponent(Presenter->AmbushCueSeconds,LEVELTICK_All,nullptr);
    TestEqual(TEXT("Cue cleans up after its duration"),Presenter->AmbushCueAmount,0.f);
    Presenter->TickComponent(.1f,LEVELTICK_All,nullptr);
    TestEqual(TEXT("Later battle-view updates cannot replay a contact cue"),Presenter->AmbushCueAmount,0.f);
    return true;
}
#endif
