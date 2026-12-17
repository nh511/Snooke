#include <Snooker/Rules/ShotReview.h>

namespace Snooker
{
bool ReviewSettledShot(const MatchState& before, const PhysicsShotRecord& record,
    const std::vector<BallDefinition>& definitions, ShotReview& output, std::string* error)
{
    ShotReview review;
    if (!before.IsValid(error) || !BuildShotRuleInput(record, definitions, review.Physics, error))
        return false;
    if (before.Phase == FramePhase::Finished || before.ShotInProgress || before.MissPending ||
        before.CueBallInHand || before.NominationPending)
    {
        if (error) *error = "shot review requires a playable pre-shot match";
        return false;
    }

    const auto& input = review.Physics;
    if (before.FreeBallAvailable)
    {
        if (!EvaluateFreeBallShot(before, input, review.Outcome.emplace<FreeBallShotResult>(), error))
            return false;
    }
    else
    {
        FirstContactResult contact;
        CueBallFoulResult cue;
        FoulValueResult foul;
        if (!EvaluateFirstContact(before, input, contact, error) ||
            !EvaluateCueBallPotted(input, cue, error) ||
            !CalculateFoulValue(before, input, contact, cue, foul, error))
            return false;
        if (foul.Foul)
            review.Outcome = std::move(foul);
        else if (before.Phase == FramePhase::FinalColors)
        {
            if (!EvaluateFinalColor(before, input, review.Outcome.emplace<FinalColorResult>(), error))
                return false;
        }
        else if (!EvaluateShot(before, input, review.Outcome.emplace<ShotScoreResult>(), error))
            return false;
    }
    output = std::move(review);
    return true;
}
}
