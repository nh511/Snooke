#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "Snooker/Math/SnookerUnits.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerModuleLoadingTest,
    "Snooker.Foundation.FND007.ModuleLoading",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerModuleLoadingTest::RunTest(const FString& Parameters)
{
    for (const TCHAR* Name : {TEXT("SnookerGame"), TEXT("SnookerEditor"),
                             TEXT("SnookerPhysicsCore"), TEXT("SnookerPhysicsUE")})
    {
        // Check startup loading without loading a missing module on the test's behalf.
        TestTrue(FString::Printf(TEXT("%s loaded at startup"), Name),
            FModuleManager::Get().IsModuleLoaded(FName(Name)));
        const FString Filename = FModuleManager::Get().GetModuleFilename(FName(Name));
        AddInfo(FString::Printf(TEXT("%s binary: %s"), Name, *Filename));
        TestTrue(FString::Printf(TEXT("%s binary belongs to this project"), Name),
            FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(Filename),
                FPaths::ConvertRelativePathToFull(FPaths::ProjectDir())));
    }
    return true; // Automation records failed assertions independently of this return value.
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerBasicUnitsTest,
    "Snooker.Foundation.FND007.BasicUnits",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerBasicUnitsTest::RunTest(const FString& Parameters)
{
    // Compile the original header in UE; no copied implementation or service adapter.
    TestEqual(TEXT("One meter is 100 centimeters"), Snooker::MetersToCentimeters(1.0), 100.0);
    TestEqual(TEXT("Negative centimeters preserve sign"), Snooker::CentimetersToMeters(-125.0), -1.25);
    TestEqual(TEXT("Zero remains zero"), Snooker::MetersToCentimeters(0.0), 0.0);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
