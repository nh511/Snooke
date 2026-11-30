#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING && !UE_BUILD_TEST

#include "SnookerUEDebug.h"
#include "Components/LineBatchComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "RenderingThread.h"
#include "UObject/GarbageCollection.h"

namespace
{
const TCHAR* CategoryVariables[] = {TEXT("Snooker.Debug.Trajectory"), TEXT("Snooker.Debug.CollisionPoints"),
    TEXT("Snooker.Debug.ContactNormals"), TEXT("Snooker.Debug.Sleeping"), TEXT("Snooker.Debug.PhysicsSteps")};
IConsoleVariable* OptionsVariable() { return IConsoleManager::Get().FindConsoleVariable(TEXT("Snooker.Debug.Options")); }
void SetOptions(const TCHAR* Value) { OptionsVariable()->Set(Value, ECVF_SetByConsole); }
struct FScopedOptions
{
    FString Options = OptionsVariable()->GetString();
    int32 Overrides[5];
    FScopedOptions()
    {
        for (int32 Index = 0; Index < 5; ++Index)
            Overrides[Index] = IConsoleManager::Get().FindConsoleVariable(CategoryVariables[Index])->GetInt();
    }
    ~FScopedOptions()
    {
        SetOptions(*Options);
        for (int32 Index = 0; Index < 5; ++Index)
            IConsoleManager::Get().FindConsoleVariable(CategoryVariables[Index])->Set(Overrides[Index], ECVF_SetByConsole);
    }
};
struct FScopedWorld
{
    UWorld* World;
    FScopedWorld()
    {
        const UWorld::InitializationValues Initialization = UWorld::InitializationValues()
            .AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
            .CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).CreateFXSystem(false);
        World = UWorld::CreateWorld(EWorldType::GamePreview, false, NAME_None, nullptr, true,
            ERHIFeatureLevel::Num, &Initialization);
    }
    ~FScopedWorld()
    {
        SnookerUE::ClearDebugDrawing(World);
        World->DestroyWorld(false);
    }
};

SnookerUE::FDebugFrame DrawingFixture()
{
    SnookerUE::FDebugFrame Frame;
    Frame.Trajectory = {{{0, 0, 3}, {10, 0, 3}}, {{10, 0, 3}, {20, -5, 3}}};
    Frame.Contacts = {{{10, 0, 3}, {0, 1, 0}}};
    Frame.Sleeping = {{{25, 0, 3}, 2.625f, true}, {{35, 0, 3}, 2.625f, false}};
    Frame.PhysicsStep = 42;
    return Frame;
}

int32 ColoredLines(const ULineBatchComponent* Lines, const FLinearColor& Color)
{
    int32 Count = 0;
    if (Lines) for (const auto& Line : Lines->BatchedLines) if (Line.Color == Color) ++Count;
    return Count;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerDebugConfigTest,
    "Snooker.Foundation.FND008.ConfigAndCommandLine",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerDebugConfigTest::RunTest(const FString& Parameters)
{
    TestTrue(TEXT("Development/DebugGame diagnostics available"), SnookerUE::IsDebugAvailable());
    if (!TestNotNull(TEXT("Aggregate CVar registered by module startup"), OptionsVariable())) return false;
    FScopedOptions Restore;
    uint32 ExpectedStartupMask = 0;
    if (FParse::Value(FCommandLine::Get(), TEXT("SnookerDebugExpectedStartupMask="), ExpectedStartupMask))
        TestEqual(TEXT("Actual process --debug= was applied at module startup"), SnookerUE::GetDebugOptions().Mask, ExpectedStartupMask);
    const FString Filename = SnookerUE::DebugConfigurationFilename();
    TestTrue(TEXT("DefaultSnookerDebug.ini is in this project's Config"),
        FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(Filename), FPaths::ConvertRelativePathToFull(FPaths::ProjectConfigDir())));
    FConfigFile Config;
    Config.Read(Filename);
    FString Configured;
    TestTrue(TEXT("Read actual project [Snooker.Debug] Options"), Config.GetString(TEXT("Snooker.Debug"), TEXT("Options"), Configured));
    TestEqual(TEXT("Checked-in project configuration defaults to none"), Configured, FString(TEXT("none")));
    AddInfo(TEXT("Configuration read from: ") + FPaths::ConvertRelativePathToFull(Filename));
    FString Error;
    TestTrue(TEXT("Read project config without command line"), SnookerUE::LoadDebugConfiguration(Filename, TEXT(""), Error));
    TestEqual(TEXT("Configuration maps none to zero core mask"), SnookerUE::GetDebugOptions().Mask, 0u);
    TestTrue(TEXT("Command line overrides project configuration"),
        SnookerUE::LoadDebugConfiguration(Filename, TEXT("--debug=trajectory,physics-steps"), Error));
    TestEqual(TEXT("Startup canonical names map to core bits 0 and 4"), SnookerUE::GetDebugOptions().Mask, 17u);
    TestTrue(TEXT("Repeated --debug= uses existing last-list-wins CLI semantics"),
        SnookerUE::LoadDebugConfiguration(Filename, TEXT("--debug=all --debug=none --debug=normals,sleep"), Error));
    TestEqual(TEXT("Existing aliases map through the same parser"), SnookerUE::GetDebugOptions().Mask, 12u);
    TestFalse(TEXT("Unknown startup option rejected"), SnookerUE::LoadDebugConfiguration(Filename, TEXT("--debug=unknown"), Error));
    TestEqual(TEXT("Rejected startup input preserves options"), SnookerUE::GetDebugOptions().Mask, 12u);
    const FString Invalid = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("FND008-invalid.ini"));
    TestTrue(TEXT("Create isolated invalid config"), FFileHelper::SaveStringToFile(TEXT("[Snooker.Debug]\nOptions=trajectory,,steps\n"), *Invalid));
    TestFalse(TEXT("Invalid configuration rejected transactionally"), SnookerUE::LoadDebugConfiguration(Invalid, TEXT(""), Error));
    TestEqual(TEXT("Invalid config preserves effective options"), SnookerUE::GetDebugOptions().Mask, 12u);
    IFileManager::Get().Delete(*Invalid);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerDebugRuntimeTest,
    "Snooker.Foundation.FND008.RuntimeMapping",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerDebugRuntimeTest::RunTest(const FString& Parameters)
{
    if (!TestNotNull(TEXT("Options CVar exists"), OptionsVariable())) return false;
    FScopedOptions Restore;
    for (uint32 Mask = 0; Mask < 32; ++Mask)
    {
        const Snooker::DebugOptions Expected{Mask};
        const FString Names = Mask == 0 ? TEXT("none") : UTF8_TO_TCHAR(Expected.Names().c_str());
        TestTrue(TEXT("Actual UE console accepts core canonical option list"),
            IConsoleManager::Get().ProcessUserConsoleInput(*(TEXT("Snooker.Debug.Options ") + Names), *GLog, nullptr));
        TestEqual(FString::Printf(TEXT("Canonical aggregate mapping mask=%u"), Mask), SnookerUE::GetDebugOptions().Mask, Mask);
        SetOptions(TEXT("none"));
        for (int32 Index = 0; Index < 5; ++Index)
        {
            auto* Variable = IConsoleManager::Get().FindConsoleVariable(CategoryVariables[Index]);
            if (!TestNotNull(CategoryVariables[Index], Variable)) return false;
            Variable->Set((Mask & (1u << Index)) ? 1 : 0, ECVF_SetByConsole);
        }
        TestEqual(FString::Printf(TEXT("All five independent CVar overrides mask=%u"), Mask), SnookerUE::GetDebugOptions().Mask, Mask);
    }
    SetOptions(TEXT("all"));
    TestEqual(TEXT("all clears per-category overrides and enables five bits"), SnookerUE::GetDebugOptions().Mask, 31u);
    for (int32 Index = 0; Index < 5; ++Index)
    {
        auto* Variable = IConsoleManager::Get().FindConsoleVariable(CategoryVariables[Index]);
        Variable->Set(0, ECVF_SetByConsole);
        TestEqual(TEXT("Independent off preserves four other flags"), SnookerUE::GetDebugOptions().Mask, 31u & ~(1u << Index));
        Variable->Set(-1, ECVF_SetByConsole);
        TestEqual(TEXT("inherit restores base flag"), SnookerUE::GetDebugOptions().Mask, 31u);
        Variable->Set(2, ECVF_SetByConsole);
        TestEqual(TEXT("Out-of-range override rolled back"), Variable->GetInt(), -1);
        TestEqual(TEXT("Rejected numeric override preserves mask"), SnookerUE::GetDebugOptions().Mask, 31u);
    }
    for (const TCHAR* Invalid : {TEXT("unknown"), TEXT(""), TEXT("trajectory,,steps"), TEXT("none,")})
    {
        SetOptions(Invalid);
        TestEqual(TEXT("Invalid aggregate preserves core mask"), SnookerUE::GetDebugOptions().Mask, 31u);
    }
    SetOptions(TEXT("none"));
    TestEqual(TEXT("none disables every category after independent overrides"), SnookerUE::GetDebugOptions().Mask, 0u);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerDebugWorldTest,
    "Snooker.Foundation.FND008.WorldDrawing",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerDebugWorldTest::RunTest(const FString& Parameters)
{
    FScopedOptions Restore;
    FScopedWorld Scope;
    const auto Frame = DrawingFixture(); // A rendering fixture, never a simulated or authoritative ball state.
    SetOptions(TEXT("none"));
    SnookerUE::DrawDebugFrame(Scope.World, Frame);
    const auto* Lines = SnookerUE::GetDebugLineBatch(Scope.World);
    const auto* Text = SnookerUE::GetDebugStepText(Scope.World);
    if (!TestNotNull(TEXT("Real world line component"), Lines) || !TestNotNull(TEXT("Real world text component"), Text)) return false;
    TestTrue(TEXT("Drawing components are registered"), Lines->IsRegistered() && Text->IsRegistered());
    TestEqual(TEXT("none submits zero world lines"), Lines->BatchedLines.Num(), 0);
    TestEqual(TEXT("none submits zero world points"), Lines->BatchedPoints.Num(), 0);
    TestTrue(TEXT("none submits no step text"), Text->Text.IsEmpty() && !Text->IsVisible());
    for (uint32 Mask = 0; Mask < 32; ++Mask)
    {
        const Snooker::DebugOptions Expected{Mask};
        SetOptions(Mask == 0 ? TEXT("none") : UTF8_TO_TCHAR(Expected.Names().c_str()));
        TestEqual(TEXT("Trajectory geometry follows flag"), ColoredLines(Lines, FLinearColor(0, 1, 1)), (Mask & 1) ? 2 : 0);
        TestEqual(TEXT("Collision points follow flag"), Lines->BatchedPoints.Num(), (Mask & 2) ? 1 : 0);
        TestEqual(TEXT("World-space collision markers follow flag"), ColoredLines(Lines, FLinearColor::Red) > 0, (Mask & 2) != 0);
        TestEqual(TEXT("Normal arrows follow flag"), ColoredLines(Lines, FLinearColor::Yellow) > 0, (Mask & 4) != 0);
        TestEqual(TEXT("Sleeping sphere follows flag"), ColoredLines(Lines, FLinearColor::Green) > 0, (Mask & 8) != 0);
        TestEqual(TEXT("Awake sphere follows flag"), ColoredLines(Lines, FLinearColor(1, 0.25f, 0)) > 0, (Mask & 8) != 0);
        TestEqual(TEXT("Step world text visibility follows flag"), Text->IsVisible(), (Mask & 16) != 0);
        TestEqual(TEXT("Step world text is the supplied physical count"), Text->Text.ToString(),
            (Mask & 16) ? FString(TEXT("Physics step: 42")) : FString());
    }
    Scope.World->SendAllEndOfFrameUpdates();
    FlushRenderingCommands();
    CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
    TestTrue(TEXT("Loaded diagnostics survive garbage collection"),
        IsValid(Lines) && IsValid(Text) && Lines->IsRegistered() && Text->IsRegistered());
    auto* Unrelated = Scope.World->GetLineBatcher(UWorld::ELineBatcherType::WorldPersistent);
    Unrelated->DrawLine(FVector::ZeroVector, FVector(1, 2, 3), FLinearColor::White, 0, 1, -1);
    SetOptions(TEXT("none"));
    TestEqual(TEXT("Off immediately clears existing geometry without another frame submission"), Lines->BatchedLines.Num() + Lines->BatchedPoints.Num(), 0);
    TestTrue(TEXT("Off immediately hides existing step label"), Text->Text.IsEmpty() && !Text->IsVisible());
    TestEqual(TEXT("Other systems' world drawings remain"), Unrelated->BatchedLines.Num(), 1);
    SnookerUE::ClearDebugDrawing(Scope.World);
    TestNull(TEXT("Clear releases the owned line component"), SnookerUE::GetDebugLineBatch(Scope.World));
    TestNull(TEXT("Clear releases the owned text component"), SnookerUE::GetDebugStepText(Scope.World));
    TestEqual(TEXT("Explicit clear preserves unrelated drawing"), Unrelated->BatchedLines.Num(), 1);
    TestEqual(TEXT("Immutable input step unchanged"), Frame.PhysicsStep, uint64(42));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerDebugExportTest,
    "Snooker.Foundation.FND008.ExportedDiagnostics",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerDebugExportTest::RunTest(const FString& Parameters)
{
    FScopedOptions Restore;
    FString Directory;
    if (!FParse::Value(FCommandLine::Get(), TEXT("SnookerDebugExportDir="), Directory))
    {
        AddError(TEXT("Pass -SnookerDebugExportDir=<fresh snooker_simulate output>; this test requires actual core diagnostic data."));
        return false;
    }
    SnookerUE::FDebugFrame Frame;
    Snooker::DebugOptions ExportOptions;
    FString Error;
    if (!TestTrue(TEXT("Load actual core export metadata, trajectory and contacts"),
        SnookerUE::LoadDebugExportDirectory(Directory, Frame, ExportOptions, Error)))
    {
        AddError(Error);
        return false;
    }
    TestTrue(TEXT("Actual shot exported trajectory segments"), Frame.Trajectory.Num() > 0);
    TestTrue(TEXT("Actual shot exported contact points/normals"), Frame.Contacts.Num() > 0);
    TestTrue(TEXT("Actual shot exported sleeping markers"), Frame.Sleeping.Num() > 0);
    TestTrue(TEXT("Actual shot exported fixed-step count"), Frame.PhysicsStep > 0);
    TestEqual(TEXT("Driver export enabled all core diagnostic categories"), ExportOptions.Mask, 31u);
    FScopedWorld Scope;
    const FString Command = FString::Printf(TEXT("Snooker.Debug.LoadExport \"%s\""), *Directory);
    TestTrue(TEXT("Real console command loads core output into world"),
        IConsoleManager::Get().ProcessUserConsoleInput(*Command, *GLog, Scope.World));
    const auto* Lines = SnookerUE::GetDebugLineBatch(Scope.World);
    const auto* Text = SnookerUE::GetDebugStepText(Scope.World);
    if (!TestNotNull(TEXT("Loaded world lines"), Lines) || !TestNotNull(TEXT("Loaded world step label"), Text)) return false;
    TestEqual(TEXT("Core debug.json options become the active UE DebugOptions"), SnookerUE::GetDebugOptions().Mask, ExportOptions.Mask);
    TestEqual(TEXT("Actual trajectory submits world lines"), ColoredLines(Lines, FLinearColor(0, 1, 1)), Frame.Trajectory.Num());
    TestEqual(TEXT("Actual contact count submits world points"), Lines->BatchedPoints.Num(), Frame.Contacts.Num());
    TestEqual(TEXT("Actual core step rendered as world text"), Text->Text.ToString(),
        FString::Printf(TEXT("Physics step: %llu"), Frame.PhysicsStep));
    const uint64 SavedStep = Frame.PhysicsStep;
    const uint32 SavedMask = ExportOptions.Mask;
    TestFalse(TEXT("Bad export is rejected"), SnookerUE::LoadDebugExportDirectory(Directory / TEXT("missing"), Frame, ExportOptions, Error));
    TestEqual(TEXT("Bad export preserves previous immutable frame"), Frame.PhysicsStep, SavedStep);
    TestEqual(TEXT("Bad export preserves previous options"), ExportOptions.Mask, SavedMask);
    SetOptions(TEXT("none"));
    TestEqual(TEXT("Runtime none removes real-export world lines and points"), Lines->BatchedLines.Num() + Lines->BatchedPoints.Num(), 0);
    TestTrue(TEXT("Runtime none removes real-export step display"), Text->Text.IsEmpty() && !Text->IsVisible());
    SetOptions(TEXT("trajectory,contact-normals"));
    TestTrue(TEXT("Runtime combination redraws stored real-export trajectory and normals"),
        ColoredLines(Lines, FLinearColor(0, 1, 1)) > 0 && ColoredLines(Lines, FLinearColor::Yellow) > 0);
    TestEqual(TEXT("Combination leaves collision point display disabled"), Lines->BatchedPoints.Num(), 0);
    TestFalse(TEXT("Combination leaves step display disabled"), Text->IsVisible());
    AddInfo(FString::Printf(TEXT("Read-only real core export: %s; trajectories=%d contacts=%d balls=%d step=%llu"),
        *Directory, Frame.Trajectory.Num(), Frame.Contacts.Num(), Frame.Sleeping.Num(), Frame.PhysicsStep));
    return true;
}

#endif
