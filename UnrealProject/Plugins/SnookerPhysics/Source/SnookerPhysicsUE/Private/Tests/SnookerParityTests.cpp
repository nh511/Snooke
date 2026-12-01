#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Engine/World.h"
#include "SnookerPhysicsSubsystem.h"
#include "../../../../../../../tools/parity/PhysicsParity.h"

namespace
{
struct FParityWorld
{
    UWorld* World = nullptr;
    FParityWorld()
    {
        const UWorld::InitializationValues Initialization = UWorld::InitializationValues()
            .AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
            .CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).CreateFXSystem(false);
        World = UWorld::CreateWorld(EWorldType::GamePreview, false, NAME_None, nullptr, true,
            ERHIFeatureLevel::Num, &Initialization);
    }
    ~FParityWorld() { if (World) World->DestroyWorld(false); }
};

bool ReadInput(FAutomationTestBase& Test, const FString& Directory, const TCHAR* Filename, std::string& Text)
{
    FString Loaded;
    if (!Test.TestTrue(FString(TEXT("Read CLI input ")) + Filename,
        FFileHelper::LoadFileToString(Loaded, *FPaths::Combine(Directory, Filename)))) return false;
    Text = TCHAR_TO_UTF8(*Loaded);
    return true;
}

bool LoadScene(FAutomationTestBase& Test, const FString& InputRoot, const TCHAR* Scene, SnookerParity::Capture& Capture)
{
    const FString Directory = FPaths::Combine(InputRoot, Scene);
    std::string BundleText, SnapshotText, ShotText, Error;
    if (!ReadInput(Test, Directory, TEXT("parameters.bundle"), BundleText)
        || !ReadInput(Test, Directory, TEXT("initial.snapshot"), SnapshotText)
        || !ReadInput(Test, Directory, TEXT("shot.input"), ShotText)) return false;
    if (!Test.TestTrue(TEXT("Parse identical PhysicsBundle"), Snooker::PhysicsBundle::Deserialize(BundleText, Capture.Parameters, &Error))
        || !Test.TestTrue(TEXT("Parse identical initial snapshot"), Snooker::PhysicsSnapshot::Deserialize(SnapshotText, Capture.Initial, &Error))
        || !Test.TestTrue(TEXT("Parse identical ShotInput"), Snooker::ShotInput::Deserialize(ShotText, Capture.Input, &Error)))
    {
        Test.AddError(UTF8_TO_TCHAR(Error.c_str()));
        return false;
    }
    return true;
}

bool ReadService(FAutomationTestBase& Test, USnookerPhysicsSubsystem& Subsystem, SnookerParity::Capture& Capture)
{
    FString Error;
    return Test.TestTrue(TEXT("Subsystem forwards SaveSnapshot"), Subsystem.TryGetSnapshot(Capture.Final, Error))
        && Test.TestTrue(TEXT("Subsystem forwards GetEvents"), Subsystem.TryGetEvents(Capture.Events, Error))
        && Test.TestTrue(TEXT("Subsystem forwards IsSettled"), Subsystem.TryIsSettled(Capture.IsSettled, Error))
        && Test.TestTrue(TEXT("Subsystem reads independent PhysicsFault"), Subsystem.TryGetFault(Capture.Fault, Error));
}

FString ValueText(const TSharedPtr<FJsonValue>& Value)
{
    if (!Value.IsValid()) return TEXT("<missing>");
    if (Value->Type == EJson::String) return Value->AsString();
    if (Value->Type == EJson::Number) return FString::Printf(TEXT("%.17g"), Value->AsNumber());
    return TEXT("<invalid value type>");
}

// Match the standalone comparator's ordered numeric/string field contract at tolerance zero.
// The independent process compares these exports again after Editor Automation completes.
bool CompareReference(FAutomationTestBase& Test, const FString& Reference, const FString& Actual)
{
    TSharedPtr<FJsonObject> CLI, UE;
    if (!Test.TestTrue(TEXT("Parse authoritative CLI JSON"),
            FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Reference), CLI))
        || !Test.TestTrue(TEXT("Parse UE export JSON"),
            FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Actual), UE))) return false;
    if (!Test.TestEqual(TEXT("Reference schema"), CLI->GetStringField(TEXT("schema")), FString(TEXT("snooker-parity-v1")))
        || !Test.TestEqual(TEXT("UE schema"), UE->GetStringField(TEXT("schema")), CLI->GetStringField(TEXT("schema")))
        || !Test.TestEqual(TEXT("Reference tolerance"), CLI->GetNumberField(TEXT("tolerance")), 0.0)
        || !Test.TestEqual(TEXT("UE tolerance"), UE->GetNumberField(TEXT("tolerance")), 0.0)) return false;
    const auto& Expected = CLI->GetArrayField(TEXT("fields"));
    const auto& Observed = UE->GetArrayField(TEXT("fields"));
    for (int32 Index = 0; Index < FMath::Max(Expected.Num(), Observed.Num()); ++Index)
    {
        const auto A = Expected.IsValidIndex(Index) ? Expected[Index]->AsObject() : nullptr;
        const auto B = Observed.IsValidIndex(Index) ? Observed[Index]->AsObject() : nullptr;
        const auto Location = A.IsValid() ? A : B;
        const FString Field = Location.IsValid() ? Location->GetStringField(TEXT("field")) : TEXT("fields");
        const double Step = Location.IsValid() ? Location->GetNumberField(TEXT("step")) : 0;
        const double Ball = Location.IsValid() ? Location->GetNumberField(TEXT("ball")) : 0;
        const auto AV = A.IsValid() ? A->TryGetField(TEXT("value")) : nullptr;
        const auto BV = B.IsValid() ? B->TryGetField(TEXT("value")) : nullptr;
        const bool MetadataEqual = A.IsValid() && B.IsValid()
            && A->GetStringField(TEXT("field")) == B->GetStringField(TEXT("field"))
            && A->GetNumberField(TEXT("step")) == B->GetNumberField(TEXT("step"))
            && A->GetNumberField(TEXT("ball")) == B->GetNumberField(TEXT("ball"));
        const bool ValueEqual = AV.IsValid() && BV.IsValid() && AV->Type == BV->Type
            && ((AV->Type == EJson::Number && AV->AsNumber() == BV->AsNumber())
                || (AV->Type == EJson::String && AV->AsString() == BV->AsString()));
        if (!MetadataEqual || !ValueEqual)
        {
            Test.AddError(FString::Printf(TEXT("First difference: step=%.0f ball=%.0f field=%s CLI=%s UE=%s"),
                Step, Ball, *Field, *ValueText(AV), *ValueText(BV)));
            return false;
        }
    }
    Test.AddInfo(FString::Printf(TEXT("CLI/UE parity PASS: %d ordered fields, tolerance=0"), Expected.Num()));
    return true;
}

bool RunParityScene(FAutomationTestBase& Test, const TCHAR* Scene)
{
    FString InputRoot, OutputRoot;
    if (!FParse::Value(FCommandLine::Get(), TEXT("SnookerParityInputs="), InputRoot)
        || !FParse::Value(FCommandLine::Get(), TEXT("SnookerParityOutput="), OutputRoot))
    {
        Test.AddError(TEXT("COR010 requires CLI-generated -SnookerParityInputs= and fresh -SnookerParityOutput= directories"));
        return false;
    }
    const FString InputDirectory = FPaths::Combine(InputRoot, Scene);
    const FString OutputDirectory = FPaths::Combine(OutputRoot, Scene);
    SnookerParity::Capture Capture;
    if (!LoadScene(Test, InputRoot, Scene, Capture)) return false;
    FParityWorld Fixture;
    if (!Test.TestNotNull(TEXT("Create real GamePreview world"), Fixture.World)) return false;
    auto* Subsystem = Fixture.World->GetSubsystem<USnookerPhysicsSubsystem>();
    if (!Test.TestNotNull(TEXT("World creates real Subsystem"), Subsystem)) return false;
    FString AdapterError;
    if (!Test.TestTrue(TEXT("Subsystem creates and owns original physics service"),
        Subsystem->TryConfigureService(Capture.Parameters, AdapterError)))
    {
        Test.AddError(AdapterError);
        return false;
    }
    Test.TestTrue(TEXT("Configured backend is available"), Subsystem->GetAvailability() == ESnookerPhysicsAvailability::Ready);
    std::vector<Snooker::PhysicsEvent> ForwardedEvents;
    std::vector<Snooker::PhysicsFault> ForwardedFaults;
    Subsystem->AddPhysicsEventListener(FSnookerPhysicsEvent::FDelegate::CreateLambda(
        [&ForwardedEvents](const Snooker::PhysicsEvent& Event) { ForwardedEvents.push_back(Event); }));
    Subsystem->AddPhysicsFaultListener(FSnookerPhysicsFaultEvent::FDelegate::CreateLambda(
        [&ForwardedFaults](const Snooker::PhysicsFault& Fault) { ForwardedFaults.push_back(Fault); }));
    Capture.BeginAccepted = Subsystem->TryBeginShot(Capture.Initial, Capture.Input, AdapterError);
    if (!Test.TestTrue(TEXT("Subsystem forwards BeginShot"), Capture.BeginAccepted))
    {
        Test.AddError(AdapterError);
        return false;
    }
    Snooker::PhysicsRunState State = Snooker::PhysicsRunState::Running;
    for (unsigned Frame = 0; Frame < 100000 && State == Snooker::PhysicsRunState::Running; ++Frame)
    {
        Capture.StepAccepted = Subsystem->TryStep(Capture.Parameters.FixedStep, State, AdapterError);
        if (!Capture.StepAccepted) break;
    }
    Capture.Error = TCHAR_TO_UTF8(*AdapterError);
    Capture.Result = !Capture.StepAccepted ? "Rejected" : State == Snooker::PhysicsRunState::Settled ? "Settled"
        : State == Snooker::PhysicsRunState::Faulted ? "Faulted" : "FrameBudget";
    if (!ReadService(Test, *Subsystem, Capture)) return false;
    const bool bTimeout = FCString::Strcmp(Scene, TEXT("timeout")) == 0;
    if (bTimeout)
    {
        Test.TestTrue(TEXT("Fault scenario latches core Timeout independently"),
            State == Snooker::PhysicsRunState::Faulted && Capture.Fault.Code == Snooker::PhysicsFaultCode::Timeout && !Capture.IsSettled);
        Test.TestEqual(TEXT("Exactly one physical fault notification"), uint64(ForwardedFaults.size()), uint64(1));
        if (ForwardedFaults.size() == 1)
        {
            auto Notification = Capture;
            Notification.Fault = ForwardedFaults[0];
            Test.TestTrue(TEXT("Forwarded fault payload unchanged"), SnookerParity::Export(Notification) == SnookerParity::Export(Capture));
        }
    }
    else
    {
        Test.TestTrue(TEXT("Fixed scene reaches normal Settled"), State == Snooker::PhysicsRunState::Settled && Capture.IsSettled);
        Test.TestEqual(TEXT("No physical fault broadcast for settled shot"), uint64(ForwardedFaults.size()), uint64(0));
    }
    Test.TestEqual(TEXT("All core events forwarded exactly once"), uint64(ForwardedEvents.size()), uint64(Capture.Events.size()));
    for (std::size_t Index = 0; Index < ForwardedEvents.size() && Index < Capture.Events.size(); ++Index)
    {
        Test.TestTrue(TEXT("Forwarded event payload and order unchanged"),
            ForwardedEvents[Index].Serialize() == Capture.Events[Index].Serialize()
            && ForwardedEvents[Index].NormalRelativeSpeed == Capture.Events[Index].NormalRelativeSpeed);
    }
    unsigned BallContacts = 0, CushionContacts = 0, Pots = 0;
    for (const auto& Event : Capture.Events)
    {
        BallContacts += Event.Kind == Snooker::PhysicsEventKind::BallBall;
        CushionContacts += Event.Kind == Snooker::PhysicsEventKind::Cushion;
        Pots += Event.Kind == Snooker::PhysicsEventKind::Potted;
    }
    if (FCString::Strcmp(Scene, TEXT("multi-ball")) == 0)
        Test.TestTrue(TEXT("Three-ball chain includes ball contacts and cushion contact"), BallContacts >= 2 && CushionContacts >= 1);
    if (FCString::Strcmp(Scene, TEXT("pocket-pot")) == 0)
    {
        bool bPottedState = false;
        for (const auto& Pocket : Capture.Final.PocketStates) bPottedState |= Pocket.State == Snooker::PocketState::Potted;
        Test.TestTrue(TEXT("Pocket scene has ball collision, Potted event and final pocket state"), BallContacts >= 1 && Pots >= 1 && bPottedState);
    }
    if (!Test.TestTrue(TEXT("Create isolated export directory"), IFileManager::Get().MakeDirectory(*OutputDirectory, true))) return false;
    const FString Actual = UTF8_TO_TCHAR(SnookerParity::Export(Capture).c_str());
    if (!Test.TestTrue(TEXT("Export structured UE result"), FFileHelper::SaveStringToFile(Actual,
        *FPaths::Combine(OutputDirectory, TEXT("ue.json")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))) return false;
    FString Reference;
    if (!Test.TestTrue(TEXT("Read independent CLI reference"), FFileHelper::LoadFileToString(Reference,
        *FPaths::Combine(InputDirectory, TEXT("reference.json"))))) return false;
    return CompareReference(Test, Reference, Actual);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerParitySingleBall,
    "Snooker.Integration.COR010.SingleBall",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerParitySingleBall::RunTest(const FString& Parameters)
{
    return RunParityScene(*this, TEXT("single-ball"));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerParityMultiBall,
    "Snooker.Integration.COR010.MultiBall",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerParityMultiBall::RunTest(const FString& Parameters)
{
    return RunParityScene(*this, TEXT("multi-ball"));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerParityPocketPot,
    "Snooker.Integration.COR010.PocketPot",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerParityPocketPot::RunTest(const FString& Parameters)
{
    return RunParityScene(*this, TEXT("pocket-pot"));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerParityTimeout,
    "Snooker.Integration.COR010.Timeout",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerParityTimeout::RunTest(const FString& Parameters)
{
    return RunParityScene(*this, TEXT("timeout"));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerParityBoundary,
    "Snooker.Integration.COR010.BoundaryContract",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerParityBoundary::RunTest(const FString& Parameters)
{
    FString InputRoot, OutputRoot;
    if (!FParse::Value(FCommandLine::Get(), TEXT("SnookerParityInputs="), InputRoot)
        || !FParse::Value(FCommandLine::Get(), TEXT("SnookerParityOutput="), OutputRoot))
    {
        AddError(TEXT("BoundaryContract requires the COR010 driver input/output directories"));
        return false;
    }
    SnookerParity::Capture Single, Timeout;
    if (!LoadScene(*this, InputRoot, TEXT("single-ball"), Single)
        || !LoadScene(*this, InputRoot, TEXT("timeout"), Timeout)) return false;
    FParityWorld Fixture;
    if (!TestNotNull(TEXT("Boundary world created"), Fixture.World)) return false;
    auto* Subsystem = Fixture.World->GetSubsystem<USnookerPhysicsSubsystem>();
    if (!TestNotNull(TEXT("Boundary Subsystem created"), Subsystem)) return false;
    FString Error;
    if (!TestTrue(TEXT("Configure real boundary service"), Subsystem->TryConfigureService(Single.Parameters, Error))) return false;
    Snooker::PhysicsSnapshot Unchanged;
    Unchanged.StepIndex = 73;
    TestFalse(TEXT("Configured service requires BeginShot before snapshot read"), Subsystem->TryGetSnapshot(Unchanged, Error));
    TestEqual(TEXT("Rejected pre-shot query preserves output"), uint64(Unchanged.StepIndex), uint64(73));
    TestFalse(TEXT("Pre-shot query explains rejection"), Error.IsEmpty());

    int32 EventCalls = 0, FaultCalls = 0, ReentrantShots = 0, LateEventCalls = 0;
    Subsystem->AddPhysicsFaultListener(FSnookerPhysicsFaultEvent::FDelegate::CreateLambda(
        [&FaultCalls](const Snooker::PhysicsFault&) { ++FaultCalls; }));
    Subsystem->AddPhysicsEventListener(FSnookerPhysicsEvent::FDelegate::CreateLambda(
        [this, Subsystem, &Single, &EventCalls, &ReentrantShots](const Snooker::PhysicsEvent& Event)
        {
            ++EventCalls;
            if (Event.Kind != Snooker::PhysicsEventKind::CueStrike) return;
            ++ReentrantShots;
            FString CallbackError;
            TestFalse(TEXT("Event callback cannot replace service"), Subsystem->TryConfigureService(Single.Parameters, CallbackError));
            TestFalse(TEXT("Reentrant configuration explains rejection"), CallbackError.IsEmpty());
            TestFalse(TEXT("Event callback cannot start another shot"), Subsystem->TryBeginShot(Single.Initial, Single.Input, CallbackError));
            TestFalse(TEXT("Reentrant BeginShot explains rejection"), CallbackError.IsEmpty());
            Snooker::PhysicsRunState State = Snooker::PhysicsRunState::Faulted;
            TestFalse(TEXT("Event callback cannot step the service"), Subsystem->TryStep(0, State, CallbackError));
            TestTrue(TEXT("Reentrant Step preserves output state"), State == Snooker::PhysicsRunState::Faulted);
            TestFalse(TEXT("Reentrant Step explains rejection"), CallbackError.IsEmpty());
            SnookerParity::Capture ReadOnly = Single;
            TestTrue(TEXT("Event callback may inspect completed core state"), ReadService(*this, *Subsystem, ReadOnly));
        }));
    if (!TestTrue(TEXT("Initial BeginShot succeeds"), Subsystem->TryBeginShot(Single.Initial, Single.Input, Error))) return false;
    TestEqual(TEXT("BeginShot forwards CueStrike synchronously"), EventCalls, 1);
    SnookerParity::Capture Before = Single;
    if (!ReadService(*this, *Subsystem, Before)) return false;
    const auto BeforeBytes = SnookerParity::Export(Before);
    const auto VerifyRejectedState = [this, Subsystem, &Before, &BeforeBytes, &EventCalls, &FaultCalls]()
    {
        auto After = Before;
        if (!ReadService(*this, *Subsystem, After)) return;
        TestTrue(TEXT("Rejected adapter operation preserves complete core state/events/fault"), SnookerParity::Export(After) == BeforeBytes);
        TestEqual(TEXT("Rejected operation emits no new physics event"), EventCalls, 1);
        TestEqual(TEXT("Rejected operation is not a PhysicsFault"), FaultCalls, 0);
        TestTrue(TEXT("Rejected configuration retains backend"), Subsystem->GetAvailability() == ESnookerPhysicsAvailability::Ready);
    };
    auto InvalidBundle = Single.Parameters;
    InvalidBundle.FixedStep = 0;
    TestFalse(TEXT("Invalid configuration rejected transactionally"), Subsystem->TryConfigureService(InvalidBundle, Error));
    TestFalse(TEXT("Invalid configuration explains rejection"), Error.IsEmpty());
    VerifyRejectedState();
    auto MissingBall = Single.Input;
    MissingBall.CueBallId = 0xffffffffu;
    TestFalse(TEXT("Absent cue ball rejected transactionally"), Subsystem->TryBeginShot(Single.Initial, MissingBall, Error));
    TestFalse(TEXT("Rejected shot explains rejection"), Error.IsEmpty());
    VerifyRejectedState();
    Snooker::PhysicsRunState State = Snooker::PhysicsRunState::Settled;
    TestFalse(TEXT("Negative frame time rejected transactionally"), Subsystem->TryStep(-1, State, Error));
    TestTrue(TEXT("Rejected frame preserves caller run state"), State == Snooker::PhysicsRunState::Settled);
    TestFalse(TEXT("Rejected frame explains rejection"), Error.IsEmpty());
    VerifyRejectedState();
    Subsystem->AddPhysicsEventListener(FSnookerPhysicsEvent::FDelegate::CreateLambda(
        [&LateEventCalls](const Snooker::PhysicsEvent&) { ++LateEventCalls; }));
    TestTrue(TEXT("Zero-time frame accepted"), Subsystem->TryStep(0, State, Error));
    TestEqual(TEXT("Existing subscriber receives no event replay"), EventCalls, 1);
    TestEqual(TEXT("Late subscriber receives no historical event"), LateEventCalls, 0);

    if (!TestTrue(TEXT("Configure timeout service"), Subsystem->TryConfigureService(Timeout.Parameters, Error))
        || !TestTrue(TEXT("Begin timeout shot"), Subsystem->TryBeginShot(Timeout.Initial, Timeout.Input, Error))) return false;
    const auto RunToFault = [this, Subsystem, &Timeout]()
    {
        Snooker::PhysicsRunState RunState = Snooker::PhysicsRunState::Running;
        FString StepError;
        for (unsigned Frame = 0; Frame < 1000 && RunState == Snooker::PhysicsRunState::Running; ++Frame)
            if (!TestTrue(TEXT("Timeout step accepted by core"), Subsystem->TryStep(Timeout.Parameters.FixedStep, RunState, StepError))) break;
        TestTrue(TEXT("Timeout returned through physical fault channel"), RunState == Snooker::PhysicsRunState::Faulted);
    };
    RunToFault();
    TestEqual(TEXT("First shot broadcasts its fault once"), FaultCalls, 1);
    auto FaultBefore = Timeout;
    if (!ReadService(*this, *Subsystem, FaultBefore)) return false;
    const auto FaultBytes = SnookerParity::Export(FaultBefore);
    const int32 EventsAtFault = EventCalls;
    const int32 LateEventsAtFault = LateEventCalls;
    for (const double FrameTime : {0.0, Timeout.Parameters.FixedStep})
    {
        State = Snooker::PhysicsRunState::Running;
        TestTrue(TEXT("Latched fault Step remains a successful service call"), Subsystem->TryStep(FrameTime, State, Error));
        TestTrue(TEXT("Latched fault retains Faulted result"), State == Snooker::PhysicsRunState::Faulted);
    }
    auto FaultAfter = FaultBefore;
    if (!ReadService(*this, *Subsystem, FaultAfter)) return false;
    TestTrue(TEXT("Latched fault preserves snapshot/event/fault payload"), SnookerParity::Export(FaultAfter) == FaultBytes);
    TestEqual(TEXT("Latched fault not rebroadcast"), FaultCalls, 1);
    TestEqual(TEXT("Fault repeat does not replay events"), EventCalls, EventsAtFault);
    TestEqual(TEXT("Fault repeat does not replay to late subscriber"), LateEventCalls, LateEventsAtFault);
    if (!TestTrue(TEXT("Successful new BeginShot resets latched fault"), Subsystem->TryBeginShot(Timeout.Initial, Timeout.Input, Error))) return false;
    auto Restarted = Timeout;
    if (!ReadService(*this, *Subsystem, Restarted)) return false;
    TestTrue(TEXT("Restart has no retained physical fault"), Restarted.Fault.Code == Snooker::PhysicsFaultCode::None);
    TestEqual(TEXT("Restarted event stream contains only new CueStrike"), uint64(Restarted.Events.size()), uint64(1));
    RunToFault();
    TestEqual(TEXT("Restarted shot may notify its own fault once"), FaultCalls, 2);
    TestEqual(TEXT("All three CueStrike callbacks exercised reentry contract"), ReentrantShots, 3);
    const FString Summary = FString::Printf(TEXT("{\"schema\":\"snooker-parity-boundary-v1\",\"rejectedOperations\":3,\"reentrantShots\":%d,\"faultNotifications\":%d,\"lateEventNotifications\":%d}\n"),
        ReentrantShots, FaultCalls, LateEventCalls);
    TestTrue(TEXT("Write boundary evidence"), FFileHelper::SaveStringToFile(Summary,
        *FPaths::Combine(OutputRoot, TEXT("boundary.json")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
