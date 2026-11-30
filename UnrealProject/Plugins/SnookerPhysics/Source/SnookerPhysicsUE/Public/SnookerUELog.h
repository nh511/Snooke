#pragma once

#include "Logging/LogMacros.h"
#include <Snooker/Validation/Log.h>

SNOOKERPHYSICSUE_API DECLARE_LOG_CATEGORY_EXTERN(LogSnookerPhysics, Log, All);
SNOOKERPHYSICSUE_API DECLARE_LOG_CATEGORY_EXTERN(LogSnookerRules, Log, All);
SNOOKERPHYSICSUE_API DECLARE_LOG_CATEGORY_EXTERN(LogSnookerShot, Log, All);
SNOOKERPHYSICSUE_API DECLARE_LOG_CATEGORY_EXTERN(LogSnookerReplay, Log, All);
SNOOKERPHYSICSUE_API DECLARE_LOG_CATEGORY_EXTERN(LogSnookerValidation, Log, All);
SNOOKERPHYSICSUE_API DECLARE_LOG_CATEGORY_EXTERN(LogSnookerInteraction, Log, All);

namespace SnookerUE
{
// Production is also selectable in Development to exercise the release policy.
enum class ELogProfile { Development, Production };

// Synchronous sink, with no UObject/module lifetime capture. Messages are UTF-8.
// Test/Shipping always use at least Warning; native UE category filters also apply.
SNOOKERPHYSICSUE_API Snooker::Logger MakeLogger(
    Snooker::LogLevel Minimum = Snooker::LogLevel::Info,
    ELogProfile Profile = ELogProfile::Development);
}
