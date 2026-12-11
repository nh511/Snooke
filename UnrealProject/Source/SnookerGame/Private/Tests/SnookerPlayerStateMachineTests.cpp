#if WITH_DEV_AUTOMATION_TESTS

#include "SnookerPlayerStateMachine.h"
#include "Misc/AutomationTest.h"

namespace
{
using FMachine = FSnookerPlayerStateMachine;
using EPhase = ESnookerPlayerState;
using ERequest = ESnookerPlayerAction;
constexpr uint64 TestShotId = 41001;
constexpr EPhase Cycle[] = {
    EPhase::FreeWalk, EPhase::Observe, EPhase::Approach, EPhase::Aiming, EPhase::SpinSelect,
    EPhase::PracticeStroke, EPhase::CommitShot, EPhase::Simulating, EPhase::ShotReview
};
constexpr ERequest Preparation[] = {
    ERequest::Observe, ERequest::Approach, ERequest::ConfirmStance, ERequest::SelectSpin,
    ERequest::BeginPractice, ERequest::ReleaseShot
};
constexpr int32 ReleaseIndex = UE_ARRAY_COUNT(Preparation) - 1;
constexpr int32 PhaseCount = UE_ARRAY_COUNT(Cycle);

bool AdvancePlayer(FMachine& Machine, int32 Index)
{
    if (Index <= ReleaseIndex)
        return Machine.TryAction(Preparation[Index], TestShotId);
    if (Cycle[Index] == EPhase::CommitShot)
        return Machine.NotifyShotAccepted(TestShotId);
    if (Cycle[Index] == EPhase::Simulating)
        return Machine.NotifyBallsStopped(TestShotId);
    return Machine.TryAction(ERequest::DismissReview, TestShotId);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerPlayerTransitionMatrix, "Snooker.Interaction.INT001.TransitionMatrix",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerPlayerTransitionMatrix::RunTest(const FString& Parameters)
{
    FMachine Machine;
    for (int32 Index = 0; Index < PhaseCount; ++Index)
    {
        const EPhase From = Cycle[Index];
        const EPhase Next = Cycle[(Index + 1) % PhaseCount];
        TestTrue(TEXT("Reached expected phase"), Machine.GetState() == From);
        for (ERequest Request : {ERequest::Observe, ERequest::Approach, ERequest::ConfirmStance,
                 ERequest::SelectSpin, ERequest::BeginPractice, ERequest::ReleaseShot,
                 ERequest::DismissReview, ERequest::Cancel, static_cast<ERequest>(255)})
        {
            const FString Label = FString::Printf(TEXT("Phase %d, request %d"), Index, static_cast<int32>(Request));
            const bool bForward = (Index <= ReleaseIndex && Request == Preparation[Index]) ||
                (From == EPhase::ShotReview && Request == ERequest::DismissReview);
            const bool bBack = Index > 0 && Index <= ReleaseIndex && Request == ERequest::Cancel;
            const EPhase Expected = bForward ? Next : (bBack ? Cycle[Index - 1] : From);
            FMachine Probe = Machine;
            TestEqual(Label + TEXT(" permission"), Probe.CanAct(Request), bForward || bBack);
            TestTrue(Label + TEXT(" query is read-only"), Probe.GetState() == From);
            TestEqual(Label + TEXT(" result"), Probe.TryAction(Request, TestShotId), bForward || bBack);
            TestTrue(Label + TEXT(" destination"), Probe.GetState() == Expected);
        }

        FMachine Accepted = Machine;
        TestEqual(TEXT("Only a pending submission may start simulation"),
            Accepted.NotifyShotAccepted(TestShotId), From == EPhase::CommitShot);
        TestTrue(TEXT("Acceptance cannot skip phases"),
            Accepted.GetState() == (From == EPhase::CommitShot ? EPhase::Simulating : From));
        FMachine Stopped = Machine;
        TestEqual(TEXT("Only simulation may finish"),
            Stopped.NotifyBallsStopped(TestShotId), From == EPhase::Simulating);
        TestTrue(TEXT("Stop cannot skip phases"),
            Stopped.GetState() == (From == EPhase::Simulating ? EPhase::ShotReview : From));
        TestTrue(TEXT("Advance the original player"), AdvancePlayer(Machine, Index));
        TestTrue(TEXT("Expected successor"), Machine.GetState() == Next);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerPlayerCancelRecovery, "Snooker.Interaction.INT001.CancelRecovery",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerPlayerCancelRecovery::RunTest(const FString& Parameters)
{
    FMachine Machine;
    for (int32 Index = 0; Index < ReleaseIndex; ++Index)
        TestTrue(TEXT("Prepare without releasing"), AdvancePlayer(Machine, Index));
    for (int32 Index = ReleaseIndex; Index > 0; --Index)
    {
        TestTrue(TEXT("Cancel one preparation step"), Machine.TryAction(ERequest::Cancel, TestShotId));
        TestTrue(TEXT("Restore the preceding phase"), Machine.GetState() == Cycle[Index - 1]);
        TestTrue(TEXT("Restored input permission"), Machine.CanAct(Preparation[Index - 1]));
    }
    TestFalse(TEXT("No cancellation past FreeWalk"), Machine.TryAction(ERequest::Cancel, TestShotId));
    for (int32 Index = 0; Index < PhaseCount; ++Index)
    {
        if (Index > ReleaseIndex)
            TestFalse(TEXT("Release through review cannot be cancelled"), Machine.TryAction(ERequest::Cancel, TestShotId));
        TestTrue(TEXT("Re-enter and finish a complete shot"), AdvancePlayer(Machine, Index));
    }
    TestTrue(TEXT("Ready for the next observation"), Machine.CanAct(ERequest::Observe));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerPlayerPermissionsTest, "Snooker.Interaction.INT001.Permissions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerPlayerPermissionsTest::RunTest(const FString& Parameters)
{
    using A = ESnookerAdjustment;
    using C = ESnookerControl;
    using H = ESnookerAid;
    constexpr A Walking = A::Move | A::Look | A::Stance;
    constexpr FSnookerPlayerPermissions Expected[] = {
        {Walking, C::Player, C::Locked, C::Player, H::None, false},
        {Walking, C::Player, C::Locked, C::Player, H::Focus, false},
        {A::Look | A::Stance, C::Automatic, C::Automatic, C::Player, H::Stance, false},
        {A::Stance | A::Look | A::Aim, C::Player, C::Player, C::Player, H::Aim, false},
        {A::Spin, C::Locked, C::Player, C::Locked, H::Spin, false},
        {A::Stance | A::Aim | A::Spin | A::Stroke, C::Player, C::Player, C::Locked, H::Stroke, false},
        {A::None, C::Locked, C::Automatic, C::Automatic, H::None, true},
        {A::None, C::Locked, C::Locked, C::Automatic, H::None, false},
        {A::Look, C::Locked, C::Locked, C::Player, H::Result, false},
    };
    static_assert(UE_ARRAY_COUNT(Expected) == PhaseCount);
    FMachine Machine;
    for (int32 Index = 0; Index < PhaseCount; ++Index)
    {
        const FString Label = FString::Printf(TEXT("Phase %d "), Index);
        const auto& Actual = Machine.GetPermissions();
        const auto& Want = Expected[Index];
        TestTrue(Label + TEXT("continuous inputs"), Actual.Adjustments == Want.Adjustments);
        TestTrue(Label + TEXT("character"), Actual.Character == Want.Character);
        TestTrue(Label + TEXT("cue"), Actual.Cue == Want.Cue);
        TestTrue(Label + TEXT("camera"), Actual.Camera == Want.Camera);
        TestTrue(Label + TEXT("visible aid"), Actual.VisibleAid == Want.VisibleAid);
        TestEqual(Label + TEXT("service submission"), Actual.bCanSubmitShot, Want.bCanSubmitShot);
        TestTrue(Label + TEXT("advance"), AdvancePlayer(Machine, Index));
    }
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
