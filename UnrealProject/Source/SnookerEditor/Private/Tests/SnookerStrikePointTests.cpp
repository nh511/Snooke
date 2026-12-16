#if WITH_DEV_AUTOMATION_TESTS

#include "SSnookerStrikePoint.h"
#include "CueProfileAsset.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EnhancedPlayerInput.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Layout/WidgetPath.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "SnookerCueAimComponent.h"
#include "SnookerPlayerStateMachine.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Widgets/SVirtualWindow.h"

namespace
{
bool ReleaseAtRest(USnookerCueAimComponent& Aim, const FSnookerPlayerStateMachine& State)
{
    constexpr double Frame = 1.0 / 60.0;
    return Aim.UpdatePullback(State, true, 0.0, 0.0, Frame) && Aim.UpdatePullback(State, false, 0.0, 0.0, Frame) &&
        Aim.GetPullbackState() == ESnookerPullbackState::Released;
}

class FExerciseStrikePoint final : public IAutomationLatentCommand
{
public:
    explicit FExerciseStrikePoint(FAutomationTestBase& InTest, bool bInTestReach = false)
        : Test(InTest), bTestReach(bInTestReach) {}

    bool Update() override
    {
        UWorld* World = AutomationCommon::GetAnyGameWorld();
        APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
        auto* Input = PC ? Cast<UEnhancedPlayerInput>(PC->PlayerInput) : nullptr;
        if (!Test.TestTrue(TEXT("PIE player"), Input && World->WorldType == EWorldType::PIE)) return true;

        auto* Aim = NewObject<USnookerCueAimComponent>(PC);
        Aim->RegisterComponent();
        ON_SCOPE_EXIT { Aim->DestroyComponent(); };
        auto* Asset = NewObject<UCueProfileAsset>();
        Snooker::CueProfile Profile;
        Snooker::BallState Ball;
        Ball.Id = 17;
        Ball.PositionMeters = {0.41, -0.22, 0.03};
        Ball.RadiusMeters = 0.03;
        const FTransform Table(FRotator(0, 63, 0), FVector(110, -205, 80));
        FString Error;
        if (!Test.TestTrue(TEXT("Start preview"), Asset->TryToCore(Profile, Error) &&
            Aim->BeginAim(*Asset, Ball, Table, Error) && Aim->GetStaticMesh())) return true;

        auto State = MakeShared<FSnookerPlayerStateMachine>();
        const auto Widget = SNew(SSnookerStrikePoint).Aim(Aim).Interaction(State).TrainingMode(bTestReach);
        const auto Window = SNew(SVirtualWindow).Size(FVector2D(260, 200));
        Window->SetContent(Widget);
        Window->SetIsFocusable(false);
        const FGeometry Geometry = FGeometry::MakeRoot(FVector2f(260, 200),
            FSlateLayoutTransform(1.5f, FVector2f(64, 96)));
        // Slate routing indexes one optional pointer position per widget, even for a flat screen.
        FWidgetAndPointer Path[] = {FArrangedWidget(Window, Geometry), FArrangedWidget(Widget, Geometry)};
        const FWidgetPath Target(MakeArrayView(Path));
        auto Click = [&](float X, float Y, FKey Button = EKeys::LeftMouseButton)
        {
            const FVector2f Screen = Geometry.LocalToAbsolute(FVector2f(X, Y));
            const TSet<FKey> Down{Button};
            const TSet<FKey> Up;
            auto& Slate = FSlateApplication::Get();
            const FReply Reply = Slate.RoutePointerDownEvent(Target,
                FPointerEvent(0, Screen, Screen, Down, Button, 0, FModifierKeysState()));
            Slate.RoutePointerUpEvent(Target, FPointerEvent(0, Screen, Screen, Up, Button, 0, FModifierKeysState()));
            return Reply.IsEventHandled();
        };

        // Independent cue-frame rotation and mesh end caps, in table centimetres.
        auto Check = [&](double Right, double Up, FRotator Angles)
        {
            const auto& Shot = *Aim->GetDraft();
            const FVector Plane = Angles.RotateVector(FVector(0, Right, Up));
            const auto& Strike = Shot.StrikePointOnBall;
            const auto& Offset = Shot.CueTipOffsetMeters;
            Test.TestTrue(TEXT("Marker"), Aim->GetStrikePoint().Equals(FVector2D(Right, Up), 1.e-6));
            Test.TestTrue(TEXT("Normalized strike"), FVector(Strike.X, -Strike.Y, Strike.Z).Equals(Plane, 1.e-6));
            Test.TestTrue(TEXT("Metric offset"), FVector(Offset.X, -Offset.Y, Offset.Z).Equals(Plane * 0.03, 1.e-8));
            Test.TestTrue(TEXT("Valid snapshot"), Shot.ValidateFor(Profile, Ball));
            const FBox Bounds = Aim->GetStaticMesh()->GetBoundingBox();
            const auto End = [&](double Z)
            {
                return Table.InverseTransformPosition(Aim->GetComponentTransform().TransformPosition(FVector(0, 0, Z)));
            };
            const FVector Tip = End(Bounds.Max.Z);
            const FVector Axis = (Tip - End(Bounds.Min.Z)).GetSafeNormal();
            const FVector Center(41, 22, 3);
            const FVector Contact = Center + 3 * (Plane - Angles.Vector() * FMath::Sqrt(1 - Right*Right - Up*Up));
            Test.TestTrue(TEXT("Actual mesh tip on near hemisphere"), Tip.Equals(Contact, 1.e-5));
            Test.TestTrue(TEXT("Shaft parallel to aim"), Axis.Equals(Angles.Vector(), 1.e-8));
        };

        using EAction = ESnookerPlayerAction;
        State->TryAction(EAction::Observe);
        State->TryAction(EAction::Approach);
        State->TryAction(EAction::ConfirmStance);
        Test.TestFalse(TEXT("Aiming locks spin"), Click(160, 60));
        Check(0, 0, FRotator::ZeroRotator);
        State->TryAction(EAction::SelectSpin);
        if (bTestReach)
        {
            using EStatus = ESnookerStrikeStatus;
            const auto Match = SNew(SSnookerStrikePoint).Aim(Aim).Interaction(State);
            Test.TestTrue(TEXT("Centre is safe"), Aim->GetStrikeStatus() == EStatus::Reachable &&
                Widget->GetFeedbackText().IsEmpty() && FMath::IsNearlyEqual(Aim->GetReachRadiusRatio(), 0.7));
            Test.TestFalse(TEXT("Cannot release in SpinSelect"), Aim->TryReleaseShot(*State).IsSet());
            Test.TestTrue(TEXT("Select a legal point"), Click(160, 60));
            State->TryAction(EAction::BeginPractice);
            Test.TestTrue(TEXT("Release before testing strike validity"), ReleaseAtRest(*Aim, *State));
            Test.TestTrue(TEXT("Diagonal exceeds radial limit"), Click(190, 40) &&
                Aim->GetStrikeStatus() == EStatus::OffsetLimit && !Aim->GetDraft()->ValidateFor(Profile, Ball));
            const FText OffsetReason = Widget->GetFeedbackText();
            Test.TestTrue(TEXT("Only training explains the offset limit"),
                OffsetReason.ToString() == TEXT("Cue offset exceeded") &&
                Match->GetFeedbackText().ToString() == TEXT("Out of reach"));
            const auto Rejected = Aim->GetDraft()->Serialize();
            Test.TestFalse(TEXT("No fallback to last valid shot"), Aim->TryReleaseShot(*State).IsSet());
            Test.TestTrue(TEXT("Still editable with no submission permission"),
                State->GetState() == ESnookerPlayerState::PracticeStroke && !State->GetPermissions().bCanSubmitShot &&
                Rejected == Aim->GetDraft()->Serialize());
            Test.TestTrue(TEXT("Below warning band"), Click(192, 100) && Widget->GetFeedbackText().IsEmpty());
            Test.TestTrue(TEXT("Near limit warns in both modes"), Click(195, 100) &&
                Aim->GetStrikeStatus() == EStatus::MiscueRisk &&
                Widget->GetFeedbackText().ToString() == TEXT("Miscue risk") &&
                Match->GetFeedbackText().EqualTo(Widget->GetFeedbackText()));
            Test.TestTrue(TEXT("Boundary selectable"), Click(200, 100));
            const auto Released = Aim->TryReleaseShot(*State);
            Test.TestTrue(TEXT("Inclusive boundary releases current validated input"),
                Released.IsSet() && Released->ValidateFor(Profile, Ball) &&
                Released->Serialize() == Aim->GetDraft()->Serialize() &&
                State->GetState() == ESnookerPlayerState::CommitShot && State->GetPermissions().bCanSubmitShot);
            Test.TestFalse(TEXT("No second release"), Aim->TryReleaseShot(*State).IsSet());
            Test.TestFalse(TEXT("Selection locked"), Click(130, 100));
            return true;
        }
        Test.TestTrue(TEXT("Upper right"), Click(160, 60));
        Check(0.3, 0.4, FRotator::ZeroRotator);
        const auto Saved = Aim->GetDraft()->Serialize();
        Test.TestFalse(TEXT("Outside disc"), Click(220, 10));
        Test.TestFalse(TEXT("Right click"), Click(130, 100, EKeys::RightMouseButton));
        Test.TestTrue(TEXT("Rejected clicks preserve draft"), Saved == Aim->GetDraft()->Serialize());
        Check(0.3, 0.4, FRotator::ZeroRotator);

        State->TryAction(EAction::BeginPractice);
        Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::RightMouseButton, IE_Pressed, 1.f));
        Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX, IE_Axis, 120.f, 1));
        Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseY, IE_Axis, 60.f, 1));
        Input->ProcessInputStack({}, 0.125f, false);
        Test.TestTrue(TEXT("Re-aim"), Aim->UpdateFromPlayer(*PC, *State, 0.125));
        Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::RightMouseButton, IE_Released, 0.f));
        Input->ProcessInputStack({}, 0.125f, false);
        const FRotator Tilt(-15, 30, 0);
        Check(0.3, 0.4, Tilt);
        Test.TestTrue(TEXT("Return to centre"), Click(130, 100));
        Check(0, 0, Tilt);
        Test.TestTrue(TEXT("Lower left"), Click(90, 130));
        Check(-0.4, -0.3, Tilt);
        Aim->EndAim();
        Test.TestFalse(TEXT("Inactive preview"), Click(160, 60));
        if (Test.TestTrue(TEXT("Restart"), Aim->BeginAim(*Asset, Ball, Table, Error)))
            Check(0, 0, FRotator::ZeroRotator);
        return true;
    }

private:
    FAutomationTestBase& Test;
    bool bTestReach;
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerStrikePointTest, "Snooker.Interaction.INT010.StrikePoint",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerStrikePointTest::RunTest(const FString&)
{
    if (!AutomationOpenMap(TEXT("/Game/Snooker/Maps/Map_FoundationExample"), true)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FExerciseStrikePoint(*this));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerStrikeReachTest, "Snooker.Interaction.INT011.Reach",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerStrikeReachTest::RunTest(const FString&)
{
    if (!AutomationOpenMap(TEXT("/Game/Snooker/Maps/Map_FoundationExample"), true)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FExerciseStrikePoint(*this, true));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerStrikeProfileTest, "Snooker.Interaction.INT011.Profiles",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerStrikeProfileTest::RunTest(const FString&)
{
    auto* Aim = NewObject<USnookerCueAimComponent>();
    auto* Asset = NewObject<UCueProfileAsset>();
    Snooker::BallState Ball;
    Ball.Id = 17;
    Ball.RadiusMeters = 0.03;
    FString Error;
    auto State = MakeShared<FSnookerPlayerStateMachine>();
    using EAction = ESnookerPlayerAction;
    State->TryAction(EAction::Observe);
    State->TryAction(EAction::Approach);
    State->TryAction(EAction::ConfirmStance);
    State->TryAction(EAction::SelectSpin);
    State->TryAction(EAction::BeginPractice);
    const auto Widget = SNew(SSnookerStrikePoint).Aim(Aim).Interaction(State).TrainingMode(true);

    Asset->MaxOffsetRadiusRatio = 0.95;
    Asset->TipRadiusMeters = 0.012;
    if (!TestTrue(TEXT("Wide tip"), Aim->BeginAim(*Asset, Ball, FTransform::Identity, Error))) return false;
    TestTrue(TEXT("Release with wide tip"), ReleaseAtRest(*Aim, *State));
    TestTrue(TEXT("Tip limits reach to 60 percent"), FMath::IsNearlyEqual(Aim->GetReachRadiusRatio(), 0.6));
    TestTrue(TEXT("Training identifies tip clearance"), Aim->SelectStrikePoint({0, -0.65}, *State) &&
        Aim->GetStrikeStatus() == ESnookerStrikeStatus::TipClearance &&
        Widget->GetFeedbackText().ToString() == TEXT("Tip overlaps rim"));
    TestFalse(TEXT("Wide tip cannot release"), Aim->TryReleaseShot(*State).IsSet());
    Aim->EndAim();
    TestTrue(TEXT("End clears feedback"), Widget->GetFeedbackText().IsEmpty());
    TestFalse(TEXT("No draft cannot release"), Aim->TryReleaseShot(*State).IsSet());
    Asset->MaxOffsetRadiusRatio = 0;
    if (!TestTrue(TEXT("Centre-only cue"), Aim->BeginAim(*Asset, Ball, FTransform::Identity, Error))) return false;
    TestTrue(TEXT("Release with centre-only cue"), ReleaseAtRest(*Aim, *State));
    TestTrue(TEXT("Any offset blocked"), Aim->SelectStrikePoint({0.001, 0}, *State) &&
        !Aim->TryReleaseShot(*State).IsSet());
    TestTrue(TEXT("Centre recovers without warning"), Aim->SelectStrikePoint({0, 0}, *State) &&
        Widget->GetFeedbackText().IsEmpty() && Aim->TryReleaseShot(*State).IsSet());
    return true;
}

#endif
