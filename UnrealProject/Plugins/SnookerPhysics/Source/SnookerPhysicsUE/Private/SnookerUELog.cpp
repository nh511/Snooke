#include "SnookerUELog.h"

#include "Containers/StringConv.h"

DEFINE_LOG_CATEGORY(LogSnookerPhysics);
DEFINE_LOG_CATEGORY(LogSnookerRules);
DEFINE_LOG_CATEGORY(LogSnookerShot);
DEFINE_LOG_CATEGORY(LogSnookerReplay);
DEFINE_LOG_CATEGORY(LogSnookerValidation);
DEFINE_LOG_CATEGORY(LogSnookerInteraction);

namespace
{
// Bind the native category at compile time, as required by UE_LOG.
template <auto& Category>
void Forward(const Snooker::LogEntry& Entry)
{
    const auto ShotId = static_cast<unsigned long long>(Entry.ShotId);
    // UE_LOG's %s requires a terminator. The explicit byte count excluded it.
    const FUTF8ToTCHAR Message(Entry.Message.c_str());
    switch (Entry.Level)
    {
    case Snooker::LogLevel::Trace:
        UE_LOG(Category, Verbose, TEXT("[shot=%llu] %s"), ShotId, Message.Get());
        break;
    case Snooker::LogLevel::Info:
        UE_LOG(Category, Log, TEXT("[shot=%llu] %s"), ShotId, Message.Get());
        break;
    case Snooker::LogLevel::Warning:
        UE_LOG(Category, Warning, TEXT("[shot=%llu] %s"), ShotId, Message.Get());
        break;
    case Snooker::LogLevel::Error:
        UE_LOG(Category, Error, TEXT("[shot=%llu] %s"), ShotId, Message.Get());
        break;
    default:
        break;
    }
}
}

Snooker::Logger SnookerUE::MakeLogger(Snooker::LogLevel Minimum, ELogProfile Profile)
{
#if UE_BUILD_SHIPPING || UE_BUILD_TEST
    Profile = ELogProfile::Production;
#endif
    const auto Floor = Profile == ELogProfile::Production
        ? Snooker::LogLevel::Warning : Snooker::LogLevel::Trace;
    if (Minimum < Floor)
        Minimum = Floor;

    Snooker::Logger Logger([Floor](const Snooker::LogEntry& Entry)
    {
        // Keep the production floor even if a caller later lowers SetMinimum.
        if (Entry.Level < Floor)
            return;
        switch (Entry.Category)
        {
        case Snooker::LogCategory::Physics: Forward<LogSnookerPhysics>(Entry); break;
        case Snooker::LogCategory::Rules: Forward<LogSnookerRules>(Entry); break;
        case Snooker::LogCategory::Shot: Forward<LogSnookerShot>(Entry); break;
        case Snooker::LogCategory::Replay: Forward<LogSnookerReplay>(Entry); break;
        case Snooker::LogCategory::Validation: Forward<LogSnookerValidation>(Entry); break;
        case Snooker::LogCategory::Interaction: Forward<LogSnookerInteraction>(Entry); break;
        default: break;
        }
    });
    for (int Index = 0; Index < static_cast<int>(Snooker::LogCategory::Count); ++Index)
        Logger.SetMinimum(static_cast<Snooker::LogCategory>(Index), Minimum);
    return Logger;
}
