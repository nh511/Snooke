#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "SnookerBallComponent.h"
#include "SnookerPhysicsSubsystem.h"
#include "SnookerTableComponent.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
struct FSnookerInterfaceWorld
{
    UWorld* World = nullptr;

    explicit FSnookerInterfaceWorld(EWorldType::Type Type = EWorldType::GamePreview)
    {
        const UWorld::InitializationValues Initialization = UWorld::InitializationValues()
            .AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
            .CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).CreateFXSystem(false);
        World = UWorld::CreateWorld(Type, false, NAME_None, nullptr, true,
            ERHIFeatureLevel::Num, &Initialization);
    }

    void Destroy()
    {
        if (World)
        {
            World->DestroyWorld(false);
            World = nullptr;
        }
    }

    ~FSnookerInterfaceWorld() { Destroy(); }
};

Snooker::PhysicsSnapshot SnapshotSentinel()
{
    Snooker::PhysicsSnapshot Snapshot;
    Snapshot.SchemaVersion = 73;
    Snapshot.Phase = Snooker::ESnapshotPhase::DuringStep;
    Snapshot.PhysicsParameterVersion = "cor007-output-sentinel";
    Snapshot.StepIndex = 91;
    Snapshot.SimulationTimeSeconds = 2.5;
    Snapshot.FixedStepSeconds = 0.125;
    Snapshot.AccumulatorSeconds = 0.0625;
    Snapshot.EventCount = 19;
    Snooker::BallState Ball;
    Ball.Id = 17;
    Ball.PositionMeters = {1, 2, 3};
    Snapshot.Balls.push_back(Ball);
    Snapshot.PocketStates.push_back({Snooker::PocketState::AtMouth, 4, true});
    return Snapshot;
}

bool HasSnapshotSentinel(const Snooker::PhysicsSnapshot& Snapshot)
{
    // No core .cpp or non-inline equality/serialization is linked by COR-007.
    return Snapshot.SchemaVersion == 73 && Snapshot.Phase == Snooker::ESnapshotPhase::DuringStep
        && Snapshot.PhysicsParameterVersion == "cor007-output-sentinel" && Snapshot.StepIndex == 91
        && Snapshot.SimulationTimeSeconds == 2.5 && Snapshot.FixedStepSeconds == 0.125
        && Snapshot.AccumulatorSeconds == 0.0625 && Snapshot.EventCount == 19
        && Snapshot.Balls.size() == 1 && Snapshot.Balls[0].Id == 17
        && Snapshot.Balls[0].PositionMeters.X == 1 && Snapshot.Balls[0].PositionMeters.Y == 2
        && Snapshot.Balls[0].PositionMeters.Z == 3 && Snapshot.PocketStates.size() == 1
        && Snapshot.PocketStates[0].State == Snooker::PocketState::AtMouth
        && Snapshot.PocketStates[0].PocketId == 4 && Snapshot.PocketStates[0].PotEventEmitted;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerInterfaceSubsystemLifecycle,
    "Snooker.Integration.COR007.SubsystemLifecycle",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerInterfaceSubsystemLifecycle::RunTest(const FString& Parameters)
{
    const FString ModuleFilename = FModuleManager::Get().GetModuleFilename(TEXT("SnookerPhysicsUE"));
    AddInfo(FString::Printf(TEXT("SnookerPhysicsUE binary: %s"), *ModuleFilename));
    TestTrue(TEXT("Plugin binary belongs to this project"),
        FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(ModuleFilename),
            FPaths::ConvertRelativePathToFull(FPaths::ProjectDir())));
    TestTrue(TEXT("Class default is not initialized"),
        GetDefault<USnookerPhysicsSubsystem>()->GetAvailability() == ESnookerPhysicsAvailability::NotInitialized);

    FSnookerInterfaceWorld First;
    FSnookerInterfaceWorld Second;
    if (!TestNotNull(TEXT("First real world created"), First.World)
        || !TestNotNull(TEXT("Second real world created"), Second.World)) return false;
    TStrongObjectPtr<USnookerPhysicsSubsystem> Subsystem(First.World->GetSubsystem<USnookerPhysicsSubsystem>());
    auto* Other = Second.World->GetSubsystem<USnookerPhysicsSubsystem>();
    if (!TestNotNull(TEXT("World automatically created Subsystem"), Subsystem.Get())
        || !TestNotNull(TEXT("Second world automatically created Subsystem"), Other)) return false;
    TestTrue(TEXT("World lookup returns its existing instance"),
        Subsystem.Get() == First.World->GetSubsystem<USnookerPhysicsSubsystem>());
    TestTrue(TEXT("Worlds have separate Subsystems"), Subsystem.Get() != Other);
    TestTrue(TEXT("Created Subsystem reports backend unavailable"),
        Subsystem->GetAvailability() == ESnookerPhysicsAvailability::BackendUnavailable);

    // Real listener ownership proves that world deinitialization clears both channels.
    TSharedPtr<int32> EventToken = MakeShared<int32>(1);
    TSharedPtr<int32> FaultToken = MakeShared<int32>(2);
    TWeakPtr<int32> WeakEvent = EventToken;
    TWeakPtr<int32> WeakFault = FaultToken;
    const FDelegateHandle EventHandle = Subsystem->AddPhysicsEventListener(
        FSnookerPhysicsEvent::FDelegate::CreateLambda([EventToken](const Snooker::PhysicsEvent&) {}));
    const FDelegateHandle FaultHandle = Subsystem->AddPhysicsFaultListener(
        FSnookerPhysicsFaultEvent::FDelegate::CreateLambda([FaultToken](const Snooker::PhysicsFault&) {}));
    EventToken.Reset();
    FaultToken.Reset();
    TestTrue(TEXT("Event listener accepted"), EventHandle.IsValid());
    TestTrue(TEXT("Fault listener accepted independently"), FaultHandle.IsValid());
    TestTrue(TEXT("Both listener captures retained"), WeakEvent.IsValid() && WeakFault.IsValid());

    TSharedPtr<int32> RemovedEventToken = MakeShared<int32>(3);
    TSharedPtr<int32> RemovedFaultToken = MakeShared<int32>(4);
    TWeakPtr<int32> RemovedEvent = RemovedEventToken;
    TWeakPtr<int32> RemovedFault = RemovedFaultToken;
    const FDelegateHandle RemovedEventHandle = Subsystem->AddPhysicsEventListener(
        FSnookerPhysicsEvent::FDelegate::CreateLambda([RemovedEventToken](const Snooker::PhysicsEvent&) {}));
    const FDelegateHandle RemovedFaultHandle = Subsystem->AddPhysicsFaultListener(
        FSnookerPhysicsFaultEvent::FDelegate::CreateLambda([RemovedFaultToken](const Snooker::PhysicsFault&) {}));
    RemovedEventToken.Reset();
    RemovedFaultToken.Reset();
    TestTrue(TEXT("Additional listener captures retained"), RemovedEvent.IsValid() && RemovedFault.IsValid());
    Subsystem->RemovePhysicsEventListener(RemovedEventHandle);
    TestFalse(TEXT("Removing event listener releases its capture"), RemovedEvent.IsValid());
    TestTrue(TEXT("Removing event listener preserves fault subscription"), RemovedFault.IsValid());
    Subsystem->RemovePhysicsFaultListener(RemovedFaultHandle);
    TestFalse(TEXT("Removing fault listener releases its capture"), RemovedFault.IsValid());

    First.Destroy();
    TestTrue(TEXT("Real world teardown deinitializes retained Subsystem"),
        Subsystem->GetAvailability() == ESnookerPhysicsAvailability::NotInitialized);
    TestFalse(TEXT("World teardown releases event listener"), WeakEvent.IsValid());
    TestFalse(TEXT("World teardown releases fault listener"), WeakFault.IsValid());
    TestTrue(TEXT("Other world remains initialized"),
        Other->GetAvailability() == ESnookerPhysicsAvailability::BackendUnavailable);
    TestFalse(TEXT("Deinitialized Subsystem refuses event subscriptions"),
        Subsystem->AddPhysicsEventListener(FSnookerPhysicsEvent::FDelegate::CreateLambda(
            [](const Snooker::PhysicsEvent&) {})).IsValid());
    TestFalse(TEXT("Deinitialized Subsystem refuses fault subscriptions"),
        Subsystem->AddPhysicsFaultListener(FSnookerPhysicsFaultEvent::FDelegate::CreateLambda(
            [](const Snooker::PhysicsFault&) {})).IsValid());

    for (const auto Type : {EWorldType::Game, EWorldType::PIE})
    {
        FSnookerInterfaceWorld Supported(Type);
        if (TestNotNull(TEXT("Supported world created"), Supported.World))
            TestNotNull(TEXT("Supported world automatically creates Subsystem"),
                Supported.World->GetSubsystem<USnookerPhysicsSubsystem>());
    }
    for (const auto Type : {EWorldType::Editor, EWorldType::EditorPreview})
    {
        FSnookerInterfaceWorld Unsupported(Type);
        if (TestNotNull(TEXT("Presentation-only world created"), Unsupported.World))
            TestNull(TEXT("Editor presentation world has no simulation Subsystem"),
                Unsupported.World->GetSubsystem<USnookerPhysicsSubsystem>());
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerInterfaceUnavailableBoundary,
    "Snooker.Integration.COR007.UnavailableService",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerInterfaceUnavailableBoundary::RunTest(const FString& Parameters)
{
    FSnookerInterfaceWorld Fixture;
    if (!TestNotNull(TEXT("World created"), Fixture.World)) return false;
    TStrongObjectPtr<USnookerPhysicsSubsystem> RetainedSubsystem(Fixture.World->GetSubsystem<USnookerPhysicsSubsystem>());
    auto* Subsystem = RetainedSubsystem.Get();
    if (!TestNotNull(TEXT("Subsystem created"), Subsystem)) return false;
    int32 EventCalls = 0;
    int32 FaultCalls = 0;
    const FDelegateHandle EventHandle = Subsystem->AddPhysicsEventListener(
        FSnookerPhysicsEvent::FDelegate::CreateLambda([&EventCalls](const Snooker::PhysicsEvent&) { ++EventCalls; }));
    const FDelegateHandle FaultHandle = Subsystem->AddPhysicsFaultListener(
        FSnookerPhysicsFaultEvent::FDelegate::CreateLambda([&FaultCalls](const Snooker::PhysicsFault&) { ++FaultCalls; }));

    for (int32 Phase = 0; Phase < 2; ++Phase)
    {
        Snooker::PhysicsSnapshot Snapshot = SnapshotSentinel();
        const Snooker::ShotInput Input;
        FString Error;
        TestFalse(TEXT("Unavailable service rejects BeginShot"), Subsystem->TryBeginShot(Snapshot, Input, Error));
        TestFalse(TEXT("BeginShot explains failure"), Error.IsEmpty());
        for (const auto Before : {Snooker::PhysicsRunState::Running, Snooker::PhysicsRunState::Settled,
                                Snooker::PhysicsRunState::Faulted})
        {
            Snooker::PhysicsRunState Output = Before;
            Error.Reset();
            TestFalse(TEXT("Unavailable service rejects Step"), Subsystem->TryStep(1.0 / 60.0, Output, Error));
            TestTrue(TEXT("Rejected Step preserves caller run state"), Output == Before);
            TestFalse(TEXT("Step explains failure"), Error.IsEmpty());
        }
        Error.Reset();
        TestFalse(TEXT("Unavailable service refuses a fabricated snapshot"), Subsystem->TryGetSnapshot(Snapshot, Error));
        TestTrue(TEXT("Rejected snapshot query preserves caller data"), HasSnapshotSentinel(Snapshot));
        TestFalse(TEXT("Snapshot query explains failure"), Error.IsEmpty());
        bool Settled = true;
        Error.Reset();
        TestFalse(TEXT("Unavailable service rejects IsSettled"), Subsystem->TryIsSettled(Settled, Error));
        TestTrue(TEXT("Rejected settled query preserves caller data"), Settled);
        TestFalse(TEXT("Settled query explains failure"), Error.IsEmpty());
        std::vector<Snooker::PhysicsEvent> Events(1);
        Events[0].Sequence = 73;
        Error.Reset();
        TestFalse(TEXT("Unavailable service rejects event query"), Subsystem->TryGetEvents(Events, Error));
        TestTrue(TEXT("Rejected events query preserves caller data"), Events.size() == 1 && Events[0].Sequence == 73);
        TestFalse(TEXT("Event query explains failure"), Error.IsEmpty());
        Snooker::PhysicsFault Fault;
        Fault.Code = Snooker::PhysicsFaultCode::Penetration;
        Fault.Step = 91;
        Error.Reset();
        TestFalse(TEXT("Unavailable service rejects fault query"), Subsystem->TryGetFault(Fault, Error));
        TestTrue(TEXT("Rejected fault query preserves caller data"),
            Fault.Code == Snooker::PhysicsFaultCode::Penetration && Fault.Step == 91);
        TestFalse(TEXT("Fault query explains failure"), Error.IsEmpty());
        TestEqual(TEXT("Unavailable calls emit no physical event"), EventCalls, 0);
        TestEqual(TEXT("Unavailable adapter is not a PhysicsFault"), FaultCalls, 0);
        if (Phase == 0) Fixture.Destroy();
    }
    // Removing a handle after deinitialization is harmless and needs no backend.
    Subsystem->RemovePhysicsEventListener(EventHandle);
    Subsystem->RemovePhysicsFaultListener(FaultHandle);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerInterfaceComponentLifecycle,
    "Snooker.Integration.COR007.ComponentLifecycle",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerInterfaceComponentLifecycle::RunTest(const FString& Parameters)
{
    FSnookerInterfaceWorld Fixture;
    if (!TestNotNull(TEXT("World created"), Fixture.World)) return false;
    auto* Subsystem = Fixture.World->GetSubsystem<USnookerPhysicsSubsystem>();
    AActor* Actor = Fixture.World->SpawnActor<AActor>();
    if (!TestNotNull(TEXT("Subsystem created"), Subsystem)
        || !TestNotNull(TEXT("Component owner spawned"), Actor)) return false;
    TStrongObjectPtr<USnookerBallComponent> Ball(NewObject<USnookerBallComponent>(Actor));
    TStrongObjectPtr<USnookerTableComponent> Table(NewObject<USnookerTableComponent>(Actor));
    Actor->AddInstanceComponent(Ball.Get());
    Actor->AddInstanceComponent(Table.Get());
    TestNull(TEXT("Unregistered ball has no binding"), Ball->GetPhysicsSubsystem());
    TestNull(TEXT("Unregistered table has no binding"), Table->GetPhysicsSubsystem());
    TestEqual(TEXT("Ball identity starts at zero"), Ball->GetBallId(), uint32(0));
    TestFalse(TEXT("Ball does not own a simulation tick"), Ball->PrimaryComponentTick.bCanEverTick);
    TestFalse(TEXT("Table does not own a simulation tick"), Table->PrimaryComponentTick.bCanEverTick);

    for (int32 Cycle = 0; Cycle < 2; ++Cycle)
    {
        Ball->RegisterComponent();
        Table->RegisterComponent();
        TestTrue(TEXT("Ball registered in real world"), Ball->IsRegistered());
        TestTrue(TEXT("Table registered in real world"), Table->IsRegistered());
        TestTrue(TEXT("Ball binds its world Subsystem"), Ball->GetPhysicsSubsystem() == Subsystem);
        TestTrue(TEXT("Table binds the same world Subsystem"), Table->GetPhysicsSubsystem() == Subsystem);
        Ball->UnregisterComponent();
        Table->UnregisterComponent();
        TestNull(TEXT("Unregistered ball releases binding"), Ball->GetPhysicsSubsystem());
        TestNull(TEXT("Unregistered table releases binding"), Table->GetPhysicsSubsystem());
    }

    Ball->RegisterComponent();
    Table->RegisterComponent();
    Fixture.Destroy();
    TestNull(TEXT("World teardown leaves no usable ball binding"), Ball->GetPhysicsSubsystem());
    TestNull(TEXT("World teardown leaves no usable table binding"), Table->GetPhysicsSubsystem());
    Ball->DestroyComponent();
    Table->DestroyComponent();
    TestFalse(TEXT("Destroyed ball is unregistered"), Ball->IsRegistered());
    TestFalse(TEXT("Destroyed table is unregistered"), Table->IsRegistered());
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
