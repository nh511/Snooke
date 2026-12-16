#if WITH_DEV_AUTOMATION_TESTS

#include "SnookerCueAimComponent.h"
#include "CueProfileAsset.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EnhancedPlayerInput.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "SnookerPlayerStateMachine.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

namespace
{
class FExerciseCueAim final : public IAutomationLatentCommand
{
public:
    FExerciseCueAim(FAutomationTestBase& InTest, bool bInPad) : Test(InTest), bPad(bInPad) {}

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
        if (bPad)
        {
            Asset->Id = TEXT("short");
            Asset->LengthMeters = 1.18;
            Asset->TipRadiusMeters = 0.005;
        }
        Snooker::CueProfile Profile;
        Snooker::BallState Ball;
        Ball.Id = 17;
        Ball.PositionMeters = {0.41, -0.22, 0.02625};
        const FTransform Table(FRotator(0, 63, 0), FVector(110, -205, 80));
        const FVector Center = Table.TransformPosition(FVector(41, 22, 2.625));
        FString Error;
        if (!Test.TestTrue(TEXT("Valid profile and preview"), Asset->TryToCore(Profile, Error) &&
            Aim->BeginAim(*Asset, Ball, Table, Error) && Aim->GetStaticMesh() && Aim->IsVisible() &&
            Aim->GetCollisionEnabled() == ECollisionEnabled::NoCollision && Aim->GetDraft())) return true;

        // Compare actual mesh endpoints against an independent metre/handedness calculation.
        auto Check = [&](const FVector& ExpectedLocal)
        {
            const auto& Shot = *Aim->GetDraft();
            const auto& D = Shot.CueDirection;
            const FVector Local(D.X, -D.Y, D.Z);
            const FVector Axis = Table.TransformVectorNoScale(Local);
            const FBox Bounds = Aim->GetStaticMesh()->GetBoundingBox();
            const FTransform Pose = Aim->GetComponentTransform();
            const FVector Tip = Pose.TransformPosition(FVector(0, 0, Bounds.Max.Z));
            const FVector Butt = Pose.TransformPosition(FVector(0, 0, Bounds.Min.Z));
            Test.TestTrue(TEXT("Core accepts draft with selected ball and profile"), Shot.ValidateFor(Profile, Ball));
            Test.TestTrue(FString::Printf(TEXT("Expected table direction %s, got %s"),
                *ExpectedLocal.ToString(), *Local.ToString()), Local.Equals(ExpectedLocal, 1.e-6));
            Test.TestTrue(TEXT("Butt to tip follows ShotInput"), (Tip - Butt).GetSafeNormal().Equals(Axis, 1.e-8));
            Test.TestTrue(TEXT("Tip touches cue ball"), (Tip + Axis * 2.625).Equals(Center, 1.e-5));
            Test.TestTrue(TEXT("Profile dimensions"), FMath::IsNearlyEqual((Tip - Butt).Size(),
                Profile.LengthMeters * 100, 1.e-5) && FMath::IsNearlyEqual(Pose.GetScale3D().X, Profile.TipRadiusMeters * 2));
        };
        Check(FVector::ForwardVector);

        FSnookerPlayerStateMachine State;
        using EAction = ESnookerPlayerAction;
        auto Frame = [&](float X, float Y, float Seconds)
        {
            Input->InputKey(FInputKeyEventArgs::CreateSimulated(bPad ? EKeys::Gamepad_RightX : EKeys::MouseX, IE_Axis, X, 1));
            Input->InputKey(FInputKeyEventArgs::CreateSimulated(bPad ? EKeys::Gamepad_RightY : EKeys::MouseY, IE_Axis, Y, 1));
            Input->ProcessInputStack({}, Seconds, false);
            return Aim->UpdateFromPlayer(*PC, State, Seconds);
        };
        if (!bPad)
            Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::RightMouseButton, IE_Pressed, 1.f));
        Test.TestFalse(TEXT("FreeWalk denies aim"), Frame(1, 1, 0.1f));
        Check(FVector::ForwardVector);
        State.TryAction(EAction::Observe);
        State.TryAction(EAction::Approach);
        State.TryAction(EAction::ConfirmStance);

        const float X = bPad ? 1.f : 48.f;
        const float Y = bPad ? 1.f : 24.f;
        Test.TestTrue(TEXT("Both axes move cue in Aiming"), Frame(X, Y, 0.125f));
        float DX = X, DY = Y;
        if (bPad) PC->GetInputAnalogStickState(EControllerAnalogStick::CAS_RightStick, DX, DY);
        else Test.TestTrue(TEXT("Unsmoothed displacement reaches player"),
            Input->GetRawKeyValue(EKeys::MouseX) == X && Input->GetRawKeyValue(EKeys::MouseY) == Y);
        Test.TestTrue(TEXT("Both actual axes positive"), DX > 0 && DY > 0);
        const double Factor = bPad ? 90.0 * 0.125 : 0.25;
        Check(FRotator(-DY * Factor, DX * Factor, 0).Vector());
        const auto Locked = Aim->GetDraft()->Serialize();
        State.TryAction(EAction::SelectSpin);
        Test.TestFalse(TEXT("SpinSelect freezes aim"), Frame(-X, -Y, 0.25f));
        Test.TestTrue(TEXT("Locked draft unchanged"), Locked == Aim->GetDraft()->Serialize());
        State.TryAction(EAction::BeginPractice);
        Test.TestTrue(TEXT("PracticeStroke permits aim"), Frame(-X, -Y, 0.25f));
        Check(FRotator(0, bPad ? -DX * Factor : 0.0, 0).Vector());
        if (!bPad)
            Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::RightMouseButton, IE_Released, 0.f));
        Test.TestFalse(TEXT("Released control stops aim"), Frame(bPad ? 0.f : X, 0, 0.125f));

        Asset->TipRadiusMeters = Ball.RadiusMeters;
        Test.TestFalse(TEXT("Reject unreachable centre hit"), Aim->BeginAim(*Asset, Ball, Table, Error));
        Test.TestTrue(TEXT("No stale visible cue or draft"), !Error.IsEmpty() && !Aim->GetDraft() && !Aim->IsVisible());
        return true;
    }

private:
    FAutomationTestBase& Test;
    bool bPad;
};
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FSnookerCueAimTests, "Snooker.Interaction.INT008",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

void FSnookerCueAimTests::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
    Names = {TEXT("Mouse"), TEXT("Gamepad")};
    Commands = Names;
}

bool FSnookerCueAimTests::RunTest(const FString& Parameters)
{
    if (!AutomationOpenMap(TEXT("/Game/Snooker/Maps/Map_FoundationExample"), true)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FExerciseCueAim(*this, Parameters == TEXT("Gamepad")));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

#endif
