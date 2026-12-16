#if WITH_DEV_AUTOMATION_TESTS

#include "SnookerCueAimComponent.h"
#include "CueProfileAsset.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedPlayerInput.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "SnookerPhysicsLab.h"
#include "SnookerPhysicsSubsystem.h"
#include "SnookerPlayerStateMachine.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

namespace
{
class FExerciseCommitShot final : public IAutomationLatentCommand
{
public:
    FExerciseCommitShot(FAutomationTestBase& InTest, const FString& InCase) : Test(InTest), Case(InCase) {}

    bool Update() override
    {
        UWorld* World = AutomationCommon::GetAnyGameWorld();
        auto* PC = World ? World->GetFirstPlayerController() : nullptr;
        auto* Input = PC ? Cast<UEnhancedPlayerInput>(PC->PlayerInput) : nullptr;
        if (!Test.TestTrue(TEXT("Local PIE input"), Input && World->WorldType == EWorldType::PIE)) return true;
        TActorIterator<ASnookerPhysicsLab> Lab(World);
        auto* Physics = World->GetSubsystem<USnookerPhysicsSubsystem>();
        FString Error;
        if (!Test.TestTrue(TEXT("Two-ball lab"), Lab && Physics && Lab->StartPreset(TEXT("ball-collision"), Error)))
            return true;
        for (int32 Step = 0; Step < 1200 && Lab->IsActorTickEnabled(); ++Step) Lab->Tick(1.f / 60.f);
        Snooker::PhysicsSnapshot Table;
        if (!Test.TestTrue(TEXT("Settled setup"), Physics->TryGetSnapshot(Table, Error) &&
            Table.Phase == Snooker::ESnapshotPhase::AfterShot && Table.Balls.size() == 2)) return true;
        Table.Phase = Snooker::ESnapshotPhase::BeforeShot;
        const auto Expected = Table.Serialize();
        const bool bPad = Case == TEXT("Gamepad");
        const bool bReject = Case == TEXT("Rejected");
        if (!bPad)
        {
            // Freshly configured worlds require the caller's opening table.
            Snooker::PhysicsBundle Bundle;
            if (!Test.TestTrue(TEXT("Fresh service"), Snooker::PhysicsBundle::Deserialize(
                TCHAR_TO_UTF8(*Lab->BundleText), Bundle) && Physics->TryConfigureService(Bundle, Error) &&
                !Physics->HasInitializedShot())) return true;
        }
        auto* Aim = NewObject<USnookerCueAimComponent>(PC);
        Aim->RegisterComponent();
        ON_SCOPE_EXIT { Aim->DestroyComponent(); };
        using EAction = ESnookerPlayerAction;
        using EState = ESnookerPlayerState;
        FSnookerPlayerStateMachine State;
        Snooker::MatchState Match;
        Match.Scores[0] = 23;
        constexpr uint64 ShotId = 15001;
        if (!Test.TestTrue(TEXT("Practice off centre"), Aim->BeginAim(*NewObject<UCueProfileAsset>(),
            Table.Balls.front(), Lab->GetActorTransform(), Error) && State.TryAction(EAction::Observe) &&
            State.TryAction(EAction::Approach) && State.TryAction(EAction::ConfirmStance) &&
            State.TryAction(EAction::SelectSpin) && Aim->SelectStrikePoint({0.25, 0.0}, State) &&
            State.TryAction(EAction::BeginPractice))) return true;

        // An invalid opening must be ignored when the service already owns a table.
        const auto TableVersion = Table.PhysicsParameterVersion;
        if (bPad || bReject) Table.PhysicsParameterVersion = "wrong-version";
        auto Commit = [&](FString& Reason) { return Aim->TryCommitShot(State, ShotId, Match, Reason, &Table); };
        int32 Strikes = 0;
        const auto Handle = Physics->AddPhysicsEventListener(FSnookerPhysicsEvent::FDelegate::CreateLambda(
            [&](const Snooker::PhysicsEvent& Event)
            {
                if (Event.Kind != Snooker::PhysicsEventKind::CueStrike) return;
                ++Strikes;
                FString Reason;
                Test.TestTrue(TEXT("Service emits once inside locked CommitShot"),
                    State.GetState() == EState::CommitShot && State.GetPermissions().bCanSubmitShot &&
                    State.GetPermissions().Adjustments == ESnookerAdjustment::None &&
                    !State.CanAct(EAction::Cancel) && !Commit(Reason).IsSet() &&
                    Event.Ball == Table.Balls.front().Id && Event.Impulse > 0 && Event.Sequence == Table.EventCount);
            }));
        ON_SCOPE_EXIT { Physics->RemovePhysicsEventListener(Handle); };

        auto Button = [&](FKey Key, bool bDown)
        {
            Input->InputKey(FInputKeyEventArgs::CreateSimulated(Key,
                bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f));
        };
        auto Sample = [&](float Y, float Trigger)
        {
            constexpr float Dt = 0.03125f;
            Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseY, IE_Axis, Y, 1));
            Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_RightTriggerAxis, IE_Axis, Trigger, 1));
            Input->ProcessInputStack({}, Dt, false);
            Aim->UpdateFromPlayer(*PC, State, Dt);
        };
        if (!bPad) Button(EKeys::LeftMouseButton, true);
        Sample(-120, bPad ? 0.5f : 0.f);
        Sample(60, bPad ? 0.25f : 0.f);
        Test.TestTrue(TEXT("Held input cannot submit"), !Commit(Error).IsSet() &&
            State.GetState() == EState::PracticeStroke && Strikes == 0);
        if (!bPad) Button(EKeys::LeftMouseButton, false);
        Sample(0, 0);
        const auto Draft = Aim->GetDraft()->Serialize();
        const auto Shot = Commit(Error);
        if (bReject)
        {
            Test.TestTrue(TEXT("Real service rejects a mismatched snapshot without starting simulation"),
                !Shot.IsSet() && Error.Contains(TEXT("snapshot/config mismatch")) &&
                State.GetState() == EState::CommitShot && !Physics->HasInitializedShot());
            Table.PhysicsParameterVersion = TableVersion;
            Test.TestTrue(TEXT("No implicit retry"), !Commit(Error).IsSet() && Strikes == 0 &&
                !Physics->HasInitializedShot() && State.GetState() == EState::CommitShot);
            return true;
        }
        if (!Test.TestTrue(FString::Printf(TEXT("Accepted shot (%s)"), *Error), Shot.IsSet())) return true;
        Test.TestTrue(TEXT("Snapshot preserves clock, cursor, pockets, both balls, match and input"),
            Shot->ShotId == ShotId && Shot->Before.Serialize() == Expected && Shot->Input.Serialize() == Draft &&
            Shot->MatchBefore.Scores[0] == 23 && Match.Scores[0] == 23 && !Match.ShotInProgress);
        const auto& Permissions = State.GetPermissions();
        Test.TestTrue(TEXT("No player controls or cancellation during simulation"),
            State.GetState() == EState::Simulating && !Permissions.bCanSubmitShot &&
            Permissions.Adjustments == ESnookerAdjustment::None && Permissions.Character == ESnookerControl::Locked &&
            Permissions.Cue == ESnookerControl::Locked && Permissions.Camera == ESnookerControl::Automatic &&
            !State.CanAct(EAction::Cancel) && !State.CanAct(EAction::ReleaseShot));
        Snooker::PhysicsSnapshot Live, After;
        if (!Test.TestTrue(TEXT("Core started the shot"), Physics->TryGetSnapshot(Live, Error) &&
            Live.Phase == Snooker::ESnapshotPhase::DuringStep && Live.EventCount == Table.EventCount + 1 &&
            !Live.Balls.empty() && !Live.Balls.front().Sleeping)) return true;
        Button(EKeys::RightMouseButton, true);
        Button(EKeys::LeftMouseButton, true);
        Sample(-100, 1);
        Button(EKeys::LeftMouseButton, false);
        Button(EKeys::RightMouseButton, false);
        Sample(0, 0);
        Test.TestTrue(TEXT("New aim, spin, practice and repeat submission are locked"),
            !Aim->SelectStrikePoint({0, 0}, State) && !Aim->UpdatePracticeStroke(State, 0.1) &&
            Aim->GetDraft()->Serialize() == Draft && !Commit(Error).IsSet() && Strikes == 1 &&
            Physics->TryGetSnapshot(After, Error) && Live.Serialize() == After.Serialize());
        Test.AddInfo(FString::Printf(TEXT("%s shot=15001 CueStrike=%d speed=%.6f m/s"),
            *Case, Strikes, Shot->Input.ForwardSpeedMetersPerSecond));
        return true;
    }

private:
    FAutomationTestBase& Test;
    FString Case;
};
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FSnookerCommitShotTests, "Snooker.Interaction.INT015",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

void FSnookerCommitShotTests::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
    Names = {TEXT("Mouse"), TEXT("Gamepad"), TEXT("Rejected")};
    Commands = Names;
}

bool FSnookerCommitShotTests::RunTest(const FString& Parameters)
{
    if (!AutomationOpenMap(TEXT("/Game/Snooker/Maps/Map_PhysicsLab"), true)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FExerciseCommitShot(*this, Parameters));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

#endif
