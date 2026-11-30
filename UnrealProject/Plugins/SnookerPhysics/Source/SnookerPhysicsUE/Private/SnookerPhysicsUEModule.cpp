#include "Modules/ModuleManager.h"
#include "HAL/IConsoleManager.h"
#include "SnookerUELog.h"
#include "SnookerUEDebug.h"

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
namespace
{
// Diagnostic records only: no ball, rules, score or service state is mutated.
void ProbeLogging(const TArray<FString>& Args)
{
    using namespace Snooker;
    const FString Mode = Args.Num() > 0 ? Args[0] : TEXT("default");
    const auto Profile = Mode == TEXT("production")
        ? SnookerUE::ELogProfile::Production : SnookerUE::ELogProfile::Development;
    auto Logger = SnookerUE::MakeLogger(Mode == TEXT("default") ? LogLevel::Info : LogLevel::Trace, Profile);
    if (Mode == TEXT("core-filter"))
    {
        Logger.SetMinimum(LogCategory::Rules, LogLevel::Off);
        Logger.SetMinimum(LogCategory::Physics, LogLevel::Warning);
    }
    if (Mode == TEXT("production"))
        Logger.SetMinimum(LogCategory::Physics, LogLevel::Trace); // Must not bypass the sink floor.
    for (int Category = 0; Category < static_cast<int>(LogCategory::Count); ++Category)
        for (int Level = 0; Level <= static_cast<int>(LogLevel::Off); ++Level)
            Logger.Write(static_cast<LogCategory>(Category), static_cast<Snooker::LogLevel>(Level), 42,
                "FND006 probe level=" + std::to_string(Level) + " UTF-8=\xe5\x87\xbb\xe7\x90\x83 100%");
}
}
#endif

class FSnookerPhysicsUEModule : public IModuleInterface
{
public:
    void StartupModule() override
    {
        SnookerUE::StartupDebug();
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
        ProbeCommand = IConsoleManager::Get().RegisterConsoleCommand(
            TEXT("Snooker.Log.Probe"),
            TEXT("Logging diagnostic: default|trace|core-filter|production. Uses shot=42; no simulation."),
            FConsoleCommandWithArgsDelegate::CreateStatic(&ProbeLogging), ECVF_Default);
#endif
    }
    void ShutdownModule() override
    {
        SnookerUE::ShutdownDebug();
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
        if (ProbeCommand)
        {
            IConsoleManager::Get().UnregisterConsoleObject(ProbeCommand);
            ProbeCommand = nullptr;
        }
#endif
    }
private:
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
    IConsoleCommand* ProbeCommand = nullptr;
#endif
};

IMPLEMENT_MODULE(FSnookerPhysicsUEModule, SnookerPhysicsUE);
