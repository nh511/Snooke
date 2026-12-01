#if WITH_DEV_AUTOMATION_TESTS

#include <Snooker/Data/BallDefinition.h>
#include <Snooker/Rules/BallValues.h>
#include <Snooker/Validation/DebugOptions.h>
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerSharedSourceLinkageTest,
    "Snooker.Integration.COR009.SharedSourceLinkage",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerSharedSourceLinkageTest::RunTest(const FString& Parameters)
{
    TestTrue(TEXT("Core module loaded at startup"),
        FModuleManager::Get().IsModuleLoaded(TEXT("SnookerPhysicsCore")));
    const FString Filename = FModuleManager::Get().GetModuleFilename(TEXT("SnookerPhysicsCore"));
    AddInfo(FString::Printf(TEXT("Shared-source binary: %s"), *Filename));
    TestTrue(TEXT("Core DLL belongs to this isolated project"),
        FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(Filename),
            FPaths::ConvertRelativePathToFull(FPaths::ProjectDir())));

    // These are non-inline functions from the original PhysicsCore and RulesCore
    // translation units. No service, shot, solver or authoritative state is created.
    Snooker::EBallType Type = Snooker::EBallType::Cue;
    if (TestTrue(TEXT("Linked PhysicsCore parses Black"), Snooker::TryParseBallType("Black", Type)))
    {
        int Value = 0;
        TestTrue(TEXT("Linked RulesCore recognizes Black"), Snooker::TryBallValue(Type, Value));
        TestEqual(TEXT("Linked RulesCore returns seven"), Value, 7);
    }
    int Sentinel = 73;
    TestFalse(TEXT("Cue ball is not a scoring object"), Snooker::TryBallValue(Snooker::EBallType::Cue, Sentinel));
    TestEqual(TEXT("Rejected value preserves caller output"), Sentinel, 73);

    Snooker::DebugOptions Options;
    TestTrue(TEXT("Parser is linked once in Core"), Snooker::DebugOptions::Parse("trajectory,physics-steps", Options));
    TestEqual(TEXT("Original parser bits"), Options.Mask, 17u);
    return true;
}

#endif
