#if WITH_DEV_AUTOMATION_TESTS

#include "SnookerCueAimComponent.h"
#include "CueProfileAsset.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "SnookerPhysicsLab.h"
#include "SnookerPhysicsSubsystem.h"
#include "SnookerPlayerStateMachine.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

namespace
{
class FExerciseShotReview final : public IAutomationLatentCommand
{
public:
    FExerciseShotReview(FAutomationTestBase& InTest, const FString& InCase) : Test(InTest), Case(InCase) {}

    bool Update() override
    {
        using EState = ESnookerPlayerState;
        using EAction = ESnookerPlayerAction;
        using EReview = ESnookerReviewStatus;
        using ERun = Snooker::PhysicsRunState;
        UWorld* World = AutomationCommon::GetAnyGameWorld();
        auto* PC = World ? World->GetFirstPlayerController() : nullptr;
        if (!Test.TestTrue(TEXT("PIE player"), PC && World->WorldType == EWorldType::PIE)) return true;
        TActorIterator<ASnookerPhysicsLab> Lab(World);
        auto* Physics = World->GetSubsystem<USnookerPhysicsSubsystem>();
        Snooker::PhysicsSnapshot Table;
        Snooker::PhysicsBundle Bundle;
        FString Error;
        if (!Test.TestTrue(TEXT("Two-ball opening"), Lab && Physics &&
            Snooker::PhysicsBundle::Deserialize(TCHAR_TO_UTF8(*Lab->BundleText), Bundle) &&
            Snooker::PhysicsSnapshot::Deserialize(TCHAR_TO_UTF8(*Lab->InitialSnapshots.FindChecked(TEXT("ball-collision"))), Table) &&
            Table.Balls.size() == 2)) return true;
        Lab->SetActorTickEnabled(false);
        const bool bFault = Case == TEXT("Fault");
        if (bFault) Bundle.Safety.MaxLinearSpeedMetersPerSecond = 0.01;
        if (!Test.TestTrue(TEXT("Configured real service"), Physics->TryConfigureService(Bundle, Error))) return true;

        // Explicit test fixture metadata, independent of mesh tags and ball IDs.
        std::vector<Snooker::BallDefinition> Definitions;
        for (const auto& Ball : Table.Balls)
        {
            Snooker::BallDefinition Def;
            Def.Id = Ball.Id;
            Def.Type = Definitions.empty() ? Snooker::EBallType::Cue : Snooker::EBallType::Red;
            Def.InitialPositionMeters = Ball.PositionMeters;
            Def.RadiusMeters = Ball.RadiusMeters;
            Def.MassKg = Ball.MassKg;
            Def.MaterialProfileId = Ball.MaterialProfileId;
            Definitions.push_back(Def);
        }
        auto* Aim = NewObject<USnookerCueAimComponent>(PC);
        Aim->RegisterComponent();
        ON_SCOPE_EXIT { Aim->DestroyComponent(); };
        FSnookerPlayerStateMachine State;
        Snooker::MatchState Match;
        Match.RemainingReds = 1;
        Match.Scores[0] = 17;
        Snooker::ShotReview Review;
        auto Poll = [&]() { return Aim->PollShotReview(State, Definitions, Review, Error); };
        auto Prepare = [&](const Snooker::PhysicsSnapshot& Before)
        {
            constexpr double Dt = 0.03125;
            return State.TryAction(EAction::Observe) && State.TryAction(EAction::Approach) &&
                State.TryAction(EAction::ConfirmStance) && Aim->BeginAim(*NewObject<UCueProfileAsset>(),
                Before.Balls.front(), Lab->GetActorTransform(), Error) && State.TryAction(EAction::SelectSpin) &&
                State.TryAction(EAction::BeginPractice) && Aim->UpdatePullback(State, true, -120, 0, Dt) &&
                Aim->UpdatePullback(State, true, 60, 0, Dt) && Aim->UpdatePullback(State, false, 0, 0, Dt);
        };
        int32 Strikes = 0, Stops = 0, Faults = 0;
        const auto Events = Physics->AddPhysicsEventListener(FSnookerPhysicsEvent::FDelegate::CreateLambda(
            [&](const Snooker::PhysicsEvent& Event)
            {
                if (Event.Kind == Snooker::PhysicsEventKind::CueStrike)
                {
                    ++Strikes;
                    Test.TestFalse(TEXT("No recovery inside BeginShot"), Aim->TryRecoverShot(State));
                }
                if (Event.Kind == Snooker::PhysicsEventKind::ShotSettled) ++Stops;
            }));
        const auto FaultHandle = Physics->AddPhysicsFaultListener(FSnookerPhysicsFaultEvent::FDelegate::CreateLambda(
            [&](const Snooker::PhysicsFault&) { ++Faults; }));
        ON_SCOPE_EXIT { Physics->RemovePhysicsEventListener(Events); Physics->RemovePhysicsFaultListener(FaultHandle); };
        if (!Test.TestTrue(TEXT("Released stroke"), Prepare(Table))) return true;
        if (Case == TEXT("Rejected"))
        {
            auto Bad = Table;
            Bad.PhysicsParameterVersion = "wrong-version";
            Test.TestTrue(TEXT("Rejected commit recovers once without replay"),
                !Aim->TryCommitShot(State, 16000, Match, Error, &Bad).IsSet() && !Error.IsEmpty() &&
                State.GetState() == EState::CommitShot && Aim->TryRecoverShot(State) && !Aim->GetDraft() &&
                State.GetState() == EState::FreeWalk && !Aim->TryRecoverShot(State) && Strikes == 0);
            if (!Test.TestTrue(TEXT("Fresh input after rejection"), Prepare(Table))) return true;
        }
        const auto Shot = Aim->TryCommitShot(State, 16001, Match, Error, &Table);
        if (!Test.TestTrue(FString::Printf(TEXT("Accepted opening %s"), *Error), Shot.IsSet())) return true;
        Match.Scores[0] = 99;
        Test.TestTrue(TEXT("No early stop, recovery, dismissal, new aim or second submission"),
            Poll() == EReview::Running && !State.NotifyBallsStopped(16001) && !Aim->TryRecoverShot(State) &&
            !State.TryAction(EAction::DismissReview) && !State.TryAction(EAction::Observe) &&
            !Aim->BeginAim(*NewObject<UCueProfileAsset>(), Table.Balls.front(), Lab->GetActorTransform(), Error) &&
            !Aim->TryCommitShot(State, 16002, Match, Error, &Table).IsSet() && Strikes == 1 && Stops == 0);
        if (Case == TEXT("Replaced"))
        {
            Test.TestTrue(TEXT("Identical restart invalidates the earlier submission"),
                Physics->TryConfigureService(Bundle, Error) && Physics->TryBeginShot(Table, Shot->Input, Error) &&
                Poll() == EReview::Failed && !Error.IsEmpty() && Review.Physics.Events.empty() &&
                Aim->TryRecoverShot(State) && State.GetState() == EState::FreeWalk);
            Test.TestTrue(TEXT("Replacement still running blocks submission"), Prepare(Table) &&
                !Aim->TryCommitShot(State, 16002, Match, Error, &Table).IsSet() && Strikes == 2 &&
                Aim->TryRecoverShot(State));
            return true;
        }

        ERun Run = ERun::Running;
        int32 Frames = 0;
        while (Run == ERun::Running && Frames++ < 1800)
        {
            if (!Test.TestTrue(TEXT("World step"), Physics->TryStep(1.0 / 60, Run, Error))) return true;
            if (Run == ERun::Running && !Test.TestTrue(TEXT("Locked until whole shot settles"),
                Poll() == EReview::Running && Review.Physics.Events.empty() && !Aim->TryRecoverShot(State) &&
                State.GetState() == EState::Simulating && !State.CanAct(EAction::ReleaseShot))) return true;
        }
        Test.AddInfo(FString::Printf(TEXT("%s frames=%d strikes=%d stops=%d faults=%d"), *Case, Frames, Strikes, Stops, Faults));
        if (bFault)
        {
            Snooker::PhysicsFault Fault;
            Test.TestTrue(TEXT("Latched physical fault, no score, explicit recovery"),
                Run == ERun::Faulted && Stops == 0 && Faults == 1 && Poll() == EReview::Failed &&
                Error.Contains(TEXT("PhysicsFault")) && Review.Physics.Events.empty() && Aim->TryRecoverShot(State) &&
                !Aim->TryRecoverShot(State) && !Aim->GetDraft() && State.GetState() == EState::FreeWalk &&
                Physics->TryGetFault(Fault, Error) && Fault.Code == Snooker::PhysicsFaultCode::VelocityExplosion);
            Test.TestTrue(TEXT("Explicit fresh service and a new stroke after fault"),
                Snooker::PhysicsBundle::Deserialize(TCHAR_TO_UTF8(*Lab->BundleText), Bundle) &&
                Physics->TryConfigureService(Bundle, Error) && Prepare(Table) &&
                Aim->TryCommitShot(State, 16002, Match, Error, &Table).IsSet() && Strikes == 2);
            return true;
        }
        if (!Test.TestTrue(TEXT("One real settled shot"), Run == ERun::Settled && Stops == 1 &&
            Strikes == 1 && Faults == 0 && Frames > 1)) return true;
        if (Case == TEXT("RulesRetry"))
        {
            const auto Red = Definitions.back();
            Definitions.pop_back();
            Test.TestTrue(TEXT("Missing metadata publishes nothing and stays locked"),
                Poll() == EReview::Failed && !Error.IsEmpty() && Review.Physics.Events.empty() &&
                State.GetState() == EState::Simulating && !State.CanAct(EAction::DismissReview));
            Definitions.push_back(Red);
        }
        const auto Status = Poll();
        if (!Test.TestTrue(FString::Printf(TEXT("Review after settlement %s"), *Error), Status == EReview::Ready)) return true;
        Snooker::PhysicsSnapshot Live;
        const auto& Result = Review.Physics;
        const auto* Score = std::get_if<Snooker::ShotScoreResult>(&Review.Outcome);
        const auto* Foul = std::get_if<Snooker::FoulValueResult>(&Review.Outcome);
        Test.TestTrue(TEXT("Rules use the captured match and actual world events"),
            ((Score && Score->State.Scores[0] == 17 + Score->Points) || (Foul && Foul->Foul && Foul->Points >= 4)) &&
            Match.Scores[0] == 99 && Physics->TryGetSnapshot(Live, Error) && Result.Final.Serialize() == Live.Serialize() &&
            Result.Initial.Serialize() == Shot->Before.Serialize() && !Result.Events.empty() &&
            Result.Events.back().Kind == Snooker::PhysicsEventKind::ShotSettled);
        Test.TestTrue(TEXT("One review, look only, consumed draft"),
            State.GetState() == EState::ShotReview && State.GetPermissions().VisibleAid == ESnookerAid::Result &&
            State.GetPermissions().Adjustments == ESnookerAdjustment::Look && !Aim->GetDraft() && !Aim->IsVisible() &&
            !Aim->TryRecoverShot(State) && Poll() == EReview::Inactive && !State.TryAction(EAction::Observe));
        Test.TestTrue(TEXT("Dismiss once, walk and start a fresh shot on the settled table"),
            State.TryAction(EAction::DismissReview, 16001) && State.GetState() == EState::FreeWalk &&
            !State.TryAction(EAction::DismissReview) && Prepare(Live) &&
            Aim->TryCommitShot(State, 16002, Match, Error).IsSet() && Strikes == 2 && Stops == 1);
        return true;
    }

private:
    FAutomationTestBase& Test;
    FString Case;
};
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FSnookerShotReviewTests, "Snooker.Interaction.INT016",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

void FSnookerShotReviewTests::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
    Names = {TEXT("Settled"), TEXT("Rejected"), TEXT("Fault"), TEXT("RulesRetry"), TEXT("Replaced")};
    Commands = Names;
}

bool FSnookerShotReviewTests::RunTest(const FString& Parameters)
{
    if (!AutomationOpenMap(TEXT("/Game/Snooker/Maps/Map_PhysicsLab"), true)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FExerciseShotReview(*this, Parameters));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

#endif
