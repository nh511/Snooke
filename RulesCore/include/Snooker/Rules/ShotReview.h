#pragma once

#include <Snooker/Rules/FinalColors.h>
#include <Snooker/Rules/FoulValue.h>
#include <Snooker/Rules/FreeBall.h>
#include <Snooker/Rules/ShotScoring.h>
#include <variant>

namespace Snooker
{
// Read-only review. The caller retains the frame and any pending referee decisions.
struct ShotReview
{
    ShotPhysicsResult Physics;
    std::variant<ShotScoreResult, FoulValueResult, FinalColorResult, FreeBallShotResult> Outcome;
};

SNOOKER_CORE_API bool ReviewSettledShot(const MatchState& Before, const PhysicsShotRecord& Record,
    const std::vector<BallDefinition>& Definitions, ShotReview& Output, std::string* Error = nullptr);
}
