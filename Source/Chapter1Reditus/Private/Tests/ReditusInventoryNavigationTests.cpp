#if WITH_DEV_AUTOMATION_TESTS
#include "../../UI/ReditusInventoryNavigationRules.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusInventoryNavigationTest,"Reditus.Items.InventoryNavigation",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FReditusInventoryNavigationTest::RunTest(const FString&)
{
    using ReditusInventoryNavigation::Move;
    const TArray<bool> Rows={true,false,true,true,false};
    TestEqual(TEXT("Up at the first item stays on that visible item"),Move(Rows,0,-1),0);
    TestEqual(TEXT("Down skips a collapsed core row"),Move(Rows,0,1),2);
    TestEqual(TEXT("Down at the last visible item stays in the list"),Move(Rows,3,1),3);
    TestEqual(TEXT("Up skips a collapsed row too"),Move(Rows,2,-1),0);
    TestEqual(TEXT("A hidden old selection finds a visible row"),Move(Rows,1,1),2);
    TestEqual(TEXT("Stale high indexes recover to the last visible item"),Move(Rows,99,1),3);
    TestEqual(TEXT("Empty list has no target"),Move({},0,-1),INDEX_NONE);
    TestEqual(TEXT("All collapsed rows have no target"),Move({false,false},0,-1),INDEX_NONE);
    return true;
}
#endif
