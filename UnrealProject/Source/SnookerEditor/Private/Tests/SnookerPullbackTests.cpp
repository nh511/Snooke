#if WITH_DEV_AUTOMATION_TESTS

#include "SnookerCueAimComponent.h"
#include "CueProfileAsset.h"
#include "Engine/World.h"
#include "EnhancedPlayerInput.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "SnookerPlayerStateMachine.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include <limits>

namespace
{
class FExercisePullback final : public IAutomationLatentCommand
{
public:
    FExercisePullback(FAutomationTestBase& InTest, bool bInPad) : Test(InTest), bPad(bInPad) {}

    bool Update() override
    {
        UWorld* World = AutomationCommon::GetAnyGameWorld();
        APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
        auto* Input = PC ? Cast<UEnhancedPlayerInput>(PC->PlayerInput) : nullptr;
        if (!Test.TestTrue(TEXT("Local PIE input"), Input && World->WorldType == EWorldType::PIE)) return true;

        auto* Aim = NewObject<USnookerCueAimComponent>(PC);
        Aim->RegisterComponent();
        ON_SCOPE_EXIT { Aim->DestroyComponent(); };
        auto* Asset = NewObject<UCueProfileAsset>();
        const double Limit = bPad ? 0.12 : 0.25;
        Asset->MaxPullbackMeters = Limit;
        Snooker::CueProfile Profile;
        Snooker::BallState Ball;
        Ball.Id = 17;
        FString Error;
        if (!Test.TestTrue(TEXT("Start preview"), Asset->TryToCore(Profile, Error) &&
            Aim->BeginAim(*Asset, Ball, FTransform::Identity, Error))) return true;

        using EAction = ESnookerPlayerAction;
        using EPull = ESnookerPullbackState;
        FSnookerPlayerStateMachine State;
        auto Mouse = [Input](bool bDown)
        {
            Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::LeftMouseButton,
                bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f));
        };
        auto Sample = [&](float Y, float Trigger, float Seconds = 1.f / 60.f)
        {
            Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX, IE_Axis, 7.f, 1));
            Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseY, IE_Axis, Y, 1));
            Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_RightTriggerAxis, IE_Axis, Trigger, 1));
            Input->ProcessInputStack({}, Seconds, false);
            Aim->UpdateFromPlayer(*PC, State, Seconds);
        };
        const auto Initial = *Aim->GetDraft();
        auto Check = [&](EPull Phase, double Expected, double ReleaseTime = 0.0, double Speed = 0.0)
        {
            const auto& Draft = *Aim->GetDraft();
            Test.TestTrue(FString::Printf(TEXT("Expected %.6f m, got %.6f m"), Expected, Draft.PullbackDistanceMeters),
                FMath::IsNearlyEqual(Draft.PullbackDistanceMeters, Expected, 1.e-9) &&
                Draft.PullbackDistanceMeters >= 0 && Draft.PullbackDistanceMeters <= Limit &&
                Draft.ValidateFor(Profile, Ball));
            auto Restored = Draft;
            Test.TestTrue(TEXT("Only release records stroke timing and speed"),
                FMath::IsNearlyEqual(Draft.InputTimeSeconds, ReleaseTime, 1.e-8) &&
                FMath::IsNearlyEqual(Draft.ForwardSpeedMetersPerSecond, Speed, 1.e-8));
            Restored.InputTimeSeconds = 0;
            Restored.ForwardSpeedMetersPerSecond = 0;
            Restored.PullbackDistanceMeters = 0;
            Test.TestTrue(TEXT("Only stroke fields changed"), Restored.Serialize() == Initial.Serialize());
            Test.TestTrue(TEXT("Expected input state"), Aim->GetPullbackState() == Phase);
            if (Phase != EPull::Released)
                Test.TestFalse(TEXT("Cannot release early"), Aim->TryReleaseShot(State).IsSet());
            Test.TestTrue(TEXT("Sampling never grants submission"), !State.GetPermissions().bCanSubmitShot);
        };

        State.TryAction(EAction::Observe);
        State.TryAction(EAction::Approach);
        State.TryAction(EAction::ConfirmStance);
        State.TryAction(EAction::SelectSpin);
        Mouse(true);
        Sample(-100, 1);
        Check(EPull::Idle, 0);
        Mouse(false);
        State.TryAction(EAction::BeginPractice);
        Sample(-100, 0.01f);
        Check(EPull::Idle, 0);

        if (bPad)
        {
            Sample(-50, 0.5f);
            Check(EPull::Held, 0.06);
            Sample(0, 0.5f, 1.f / 30.f);
            Check(EPull::Held, 0.06);
            Sample(0, 1);
            Check(EPull::Held, Limit);
            Sample(0, 0.25f);
            Check(EPull::Held, 0.03);
            Aim->UpdatePullback(State, false, 0, 2, 1.0 / 60.0);
            Check(EPull::Held, Limit);
        }
        else
        {
            Mouse(true);
            Sample(-50, 0);
            Check(EPull::Held, 0.05);
            Sample(0, 0);
            Check(EPull::Held, 0.05);
            Sample(-50, 0, 1.f / 30.f);
            Check(EPull::Held, 0.10);
            Sample(200, 0);
            Check(EPull::Held, 0);
            Sample(-500, 0);
            Check(EPull::Held, Limit);
            Mouse(false);
        }
        Test.TestFalse(TEXT("Bad sample cannot release"), Aim->UpdatePullback(State, false, 0,
            std::numeric_limits<double>::quiet_NaN(), 1.0 / 60.0));
        Check(EPull::Held, Limit);
        Sample(0, 0);
        const double Duration = 6.0 / 60.0;
        Check(EPull::Released, Limit, Duration);
        Sample(-20, 0);
        Check(EPull::Released, Limit, Duration);

        Mouse(true);
        Sample(-30, 1);
        Check(EPull::Held, 0.03);
        Mouse(false);
        Sample(0, 0.5f);
        Check(EPull::Held, Limit * 0.5);
        State.TryAction(EAction::Cancel);
        Sample(0, 0);
        Check(EPull::Idle, 0);
        State.TryAction(EAction::BeginPractice);
        Sample(0, 0);
        Check(EPull::Idle, 0);

        // Feed actual PIE axes through the frame-time path, including a timed forward step.
        if (!bPad) Mouse(true);
        Sample(-90, bPad ? 0.75f : 0.f);
        Sample(30, bPad ? 0.5f : 0.f, 0.03125f);
        Check(EPull::Held, 0.06);
        if (!bPad) Mouse(false);
        Sample(0, 0, 0.015625f);
        Check(EPull::Released, 0.06, 0.046875, 0.96);

        if (!bPad) Mouse(true);
        Sample(-60, bPad ? 0.5f : 0.f);
        Check(EPull::Held, 0.06);
        if (!bPad) Mouse(false);
        Sample(0, 0);
        Check(EPull::Released, 0.06, 1.0 / 60.0);
        Test.TestTrue(TEXT("Release alone keeps practice"), State.GetState() == ESnookerPlayerState::PracticeStroke);
        const auto Shot = Aim->TryReleaseShot(State);
        Test.TestTrue(TEXT("Explicit release returns the bounded draft once"), Shot.IsSet() &&
            Shot->Serialize() == Aim->GetDraft()->Serialize() && State.GetPermissions().bCanSubmitShot &&
            !Aim->TryReleaseShot(State).IsSet());
        Sample(-100, 1);
        Test.TestTrue(TEXT("Committed draft locked"), Shot.IsSet() && Shot->Serialize() == Aim->GetDraft()->Serialize());
        Aim->EndAim();
        Test.TestTrue(TEXT("End resets pullback"), !Aim->GetDraft() && Aim->GetPullbackState() == EPull::Idle);
        return true;
    }

private:
    FAutomationTestBase& Test;
    bool bPad;
};
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FSnookerPullbackTests, "Snooker.Interaction.INT013",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

void FSnookerPullbackTests::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
    Names = {TEXT("Mouse"), TEXT("Gamepad")};
    Commands = Names;
}

bool FSnookerPullbackTests::RunTest(const FString& Parameters)
{
    if (!AutomationOpenMap(TEXT("/Game/Snooker/Maps/Map_FoundationExample"), true)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FExercisePullback(*this, Parameters == TEXT("Gamepad")));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

#endif
