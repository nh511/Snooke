#if WITH_DEV_AUTOMATION_TESTS

#include "SnookerCueAimComponent.h"
#include "CueProfileAsset.h"
#include "Misc/AutomationTest.h"
#include "SnookerPlayerStateMachine.h"
#include <Snooker/Shot/CueImpulse.h>
#include <limits>

namespace
{
FSnookerPlayerStateMachine StartStrokePractice()
{
    using EAction = ESnookerPlayerAction;
    FSnookerPlayerStateMachine State;
    State.TryAction(EAction::Observe);
    State.TryAction(EAction::Approach);
    State.TryAction(EAction::ConfirmStance);
    State.TryAction(EAction::SelectSpin);
    State.TryAction(EAction::BeginPractice);
    return State;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerStrokeImpulseTest, "Snooker.Interaction.INT014.Impulse",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerStrokeImpulseTest::RunTest(const FString&)
{
    auto* Aim = NewObject<USnookerCueAimComponent>();
    auto* Asset = NewObject<UCueProfileAsset>();
    Asset->MaxPullbackMeters = 0.16;
    Snooker::CueProfile Profile;
    Snooker::BallState Ball;
    Ball.Id = 17;
    FString Error;
    if (!TestTrue(TEXT("Core profile"), Asset->TryToCore(Profile, Error))) return false;

    for (bool bPad : {false, true})
    {
        double SlowImpulse = 0;
        for (double Step : {0.04, 0.02})
        {
            auto State = StartStrokePractice();
            if (!TestTrue(TEXT("New draft"), Aim->BeginAim(*Asset, Ball, FTransform::Identity, Error))) return false;
            Aim->UpdatePullback(State, !bPad, -120, bPad ? 0.75 : 0, 0.01);
            TestTrue(TEXT("Same initial pull"), FMath::IsNearlyEqual(Aim->GetDraft()->PullbackDistanceMeters, 0.12));
            Aim->UpdatePullback(State, !bPad, 40, bPad ? 0.5 : 0, Step);
            Aim->UpdatePullback(State, !bPad, 40, bPad ? 0.25 : 0, Step);
            TestFalse(TEXT("Cannot release while moving"), Aim->TryReleaseShot(State).IsSet());
            Aim->UpdatePullback(State, false, 0, 0, 0.01);
            Aim->UpdatePullback(State, false, 0, 0, 0.5);
            const auto Shot = Aim->TryReleaseShot(State);
            if (!TestTrue(TEXT("Valid released input"), Shot.IsSet() && Shot->ValidateFor(Profile, Ball))) return false;
            TestTrue(TEXT("Same retained pull, measured speed and first release time"),
                FMath::IsNearlyEqual(Shot->PullbackDistanceMeters, 0.04) &&
                FMath::IsNearlyEqual(Shot->ForwardSpeedMetersPerSecond, 0.04 / Step) &&
                FMath::IsNearlyEqual(Shot->InputTimeSeconds, 2 * Step + 0.01) &&
                FMath::IsNearlyEqual(Aim->GetStrokeSmoothness(), 1.0));

            // Only the core changes this private copy. No world service or match is involved.
            auto Probe = Ball;
            Snooker::CueImpulseResult Result;
            if (!TestTrue(TEXT("PhysicsCore impact"), Snooker::ApplyCueImpulse(Probe, *Shot, Profile, Result))) return false;
            AddInfo(FString::Printf(TEXT("%s pull=%.3f m speed=%.3f m/s release=%.3f s impulse=%.9f N.s"),
                bPad ? TEXT("Gamepad") : TEXT("Mouse"), Shot->PullbackDistanceMeters,
                Shot->ForwardSpeedMetersPerSecond, Shot->InputTimeSeconds, Result.ImpulseNewtonSeconds));
            TestTrue(TEXT("Positive impulse"), Result.ImpulseNewtonSeconds > 0);
            if (Step == 0.04) SlowImpulse = Result.ImpulseNewtonSeconds;
            else TestTrue(TEXT("Double speed doubles uncapped impulse"),
                Result.ImpulseNewtonSeconds > SlowImpulse &&
                FMath::IsNearlyEqual(Result.ImpulseNewtonSeconds, 2 * SlowImpulse, 1.e-12));
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerStrokeSamplingTest, "Snooker.Interaction.INT014.Sampling",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerStrokeSamplingTest::RunTest(const FString&)
{
    auto* Aim = NewObject<USnookerCueAimComponent>();
    auto* Asset = NewObject<UCueProfileAsset>();
    Asset->MaxForwardSpeedMetersPerSecond = 2.5;
    Snooker::BallState Ball;
    Ball.Id = 17;
    FString Error;
    if (!TestTrue(TEXT("New draft"), Aim->BeginAim(*Asset, Ball, FTransform::Identity, Error))) return false;
    auto State = StartStrokePractice();
    auto Sample = [&](double Y, double Seconds = 0.01)
    {
        return Aim->UpdatePullback(State, true, Y, 0, Seconds);
    };
    auto Release = [&]() { return Aim->UpdatePullback(State, false, 0, 0, 0.01); };
    Sample(-120);
    Sample(0, 0.2);
    Sample(20);
    Sample(30, 0.03);
    Sample(0);
    TestFalse(TEXT("Invalid time cannot move"), Sample(10, 0));
    TestFalse(TEXT("Invalid time cannot release"),
        Aim->UpdatePullback(State, false, 0, 0, std::numeric_limits<double>::quiet_NaN()));
    TestTrue(TEXT("Peak 2, mean 1 over 50 ms with a pause"), Release() &&
        FMath::IsNearlyEqual(Aim->GetStrokeSmoothness(), 0.5) &&
        FMath::IsNearlyEqual(Aim->GetDraft()->ForwardSpeedMetersPerSecond, 1.0) &&
        FMath::IsNearlyEqual(Aim->GetDraft()->InputTimeSeconds, 0.26));

    Sample(-100);
    Sample(50);
    TestTrue(TEXT("Profile caps speed"), Release() && Aim->GetDraft()->ForwardSpeedMetersPerSecond == 2.5);
    Sample(-100);
    Sample(20);
    Sample(-10);
    TestTrue(TEXT("Reversal discards previous motion"), Release() &&
        Aim->GetDraft()->ForwardSpeedMetersPerSecond == 0 && Aim->GetStrokeSmoothness() == 0);
    Sample(-100);
    Sample(20);
    Aim->UpdatePullback(State, false, 0, 0.1, 0.01);
    TestTrue(TEXT("Device change does not produce speed"), Release() &&
        Aim->GetDraft()->ForwardSpeedMetersPerSecond == 0);
    Sample(-100);
    Sample(20);
    State.TryAction(ESnookerPlayerAction::Cancel);
    Release();
    TestTrue(TEXT("Cancel clears stroke"), Aim->GetStrokeSmoothness() == 0 &&
        Aim->GetDraft()->InputTimeSeconds == 0 && Aim->GetDraft()->ForwardSpeedMetersPerSecond == 0);
    return true;
}

#endif
