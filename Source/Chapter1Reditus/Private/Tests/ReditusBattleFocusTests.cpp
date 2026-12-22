#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../Presentation/ReditusBattleFocusRules.h"
#include "Misc/AutomationTest.h"
#include "Materials/MaterialInterface.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusBattleFocusTest,"Reditus.Presentation.BattleSpriteFocus",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FReditusBattleFocusTest::RunTest(const FString&)
{
    using namespace ReditusBattleFocus;
    float Near=TNumericLimits<float>::Max(),Far=0.f;
    TestTrue(TEXT("Front sprite contributes its rendered bounds"),IncludeBounds(FBox(FVector(620,-30,0),FVector(660,30,120)),FVector::ZeroVector,FVector::ForwardVector,Near,Far));
    TestTrue(TEXT("Far party sprite stays in the sharp range"),IncludeBounds(FBox(FVector(1010,-30,0),FVector(1080,30,120)),FVector::ZeroVector,FVector::ForwardVector,Near,Far));
    TestFalse(TEXT("A sprite behind the camera does not pull focus"),IncludeBounds(FBox(FVector(-500,-50,0),FVector(-300,50,100)),FVector::ZeroVector,FVector::ForwardVector,Near,Far));
    TestEqual(TEXT("Near depth retained"),Near,620.f);TestEqual(TEXT("Far depth retained"),Far,1080.f);
    const float Focus=FocusDistance(Near,Far);
    TestTrue(TEXT("Balanced focus lies inside the combatants"),Focus>Near && Focus<Far);
    const float Stop=RequiredFStop(Near,Far,Focus,90.f,135.f,1920.f,0.35f);
    const float FocalLength=67.5f;
    const auto Radius=[&](float Depth)
    { return FocalLength*FocalLength*FMath::Abs(1.f-Focus/Depth)*1920.f/(2.f*Stop*(Focus*10.f-FocalLength)*135.f); };
    TestTrue(TEXT("Near sprite is within subpixel blur tolerance"),Radius(Near)<=0.3501f);
    TestTrue(TEXT("Far sprite is within subpixel blur tolerance"),Radius(Far)<=0.3501f);
    TestTrue(TEXT("Background still has stronger defocus than any combatant"),Radius(3000.f)>Radius(Far)*2.f);
    TestTrue(TEXT("A stale focus during a camera move widens the sharp range"),RequiredFStop(Near,Far,Near,90.f,135.f,1920.f,0.35f)>Stop);
    TestTrue(TEXT("Higher render resolutions retain the sharpness target"),RequiredFStop(Near,Far,Focus,90.f,135.f,3840.f,0.35f)>Stop);
    float RotatedNear=TNumericLimits<float>::Max(),RotatedFar=0.f;
    TestTrue(TEXT("Rotated action camera uses its current forward axis"),IncludeBounds(FBox(FVector(-30,620,0),FVector(30,1080,120)),FVector::ZeroVector,FVector::RightVector,RotatedNear,RotatedFar));
    TestEqual(TEXT("Rotated nearest sprite"),RotatedNear,Near);TestEqual(TEXT("Rotated furthest sprite"),RotatedFar,Far);
    float Start=0.f,End=0.f;
    UpdateSharpRange(Near,Far,0.25f,true,Start,End);
    TestEqual(TEXT("Sharp foreground starts at first sprite"),Start,Near);
    TestEqual(TEXT("Sharp background ends at last sprite"),End,Far);
    UpdateSharpRange(480.f,1200.f,0.25f,false,Start,End);
    TestEqual(TEXT("Advancing sprite protected without lag"),Start,480.f);
    TestEqual(TEXT("Retreating sprite protected without lag"),End,1200.f);
    UpdateSharpRange(Near,Far,0.25f,false,Start,End);
    TestTrue(TEXT("Return eases while keeping both rows sharp"),Start>480.f && Start<Near && End<1200.f && End>Far);
    UpdateSharpRange(680.f,890.f,0.f,true,Start,End);
    TestTrue(TEXT("New encounter resets the range"),Start==680.f && End==890.f);
    auto* Lens=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Reditus/AMP/M_BattleTiltShift.M_BattleTiltShift"));
    if (!TestNotNull(TEXT("Battle tilt-shift material loads"),Lens)) return false;
    float Value=-1.f;
    for (const TCHAR* Key:{TEXT("FocusNear"),TEXT("FocusFar"),TEXT("RampDistance"),TEXT("Radius1080")})
        TestTrue(Key,Lens->GetScalarParameterValue(FMaterialParameterInfo(FName(Key)),Value));
    TestEqual(TEXT("Material is neutral outside the camera"),Value,0.f);
    return true;
}
#endif
