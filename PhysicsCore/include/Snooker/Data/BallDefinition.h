#pragma once

#include "Snooker/Export.h"
#include "Snooker/Math/SnookerUnits.h"

#include <cstdint>
#include <string>

namespace Snooker
{
enum class EBallType : std::uint8_t
{
    Cue,
    Red,
    Yellow,
    Green,
    Brown,
    Blue,
    Pink,
    Black,
};

SNOOKER_CORE_API const char* BallTypeToString(EBallType Type);
SNOOKER_CORE_API bool TryParseBallType(const std::string& Value, EBallType& OutType);

struct BallDefinition
{
    std::uint32_t Id = 0;
    EBallType Type = EBallType::Cue;
    FSnookerVector3 InitialPositionMeters;
    Meters RadiusMeters = 0.02625;
    Kilograms MassKg = 0.142;
    std::string MaterialProfileId = "standard";

    SNOOKER_CORE_API bool IsValid(std::string* OutError = nullptr) const;
    SNOOKER_CORE_API bool operator==(const BallDefinition& Other) const;
    SNOOKER_CORE_API std::string Serialize() const;
    SNOOKER_CORE_API static bool Deserialize(const std::string& Serialized, BallDefinition& OutDefinition, std::string* OutError = nullptr);
};
using FBallDefinition = BallDefinition; // Compatibility with the original preparation API.
} // namespace Snooker
