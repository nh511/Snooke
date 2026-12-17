#include "SnookerPhysicsSubsystem.h"

bool USnookerPhysicsSubsystem::DoesSupportWorldType(EWorldType::Type WorldType) const
{
    return WorldType == EWorldType::Game || WorldType == EWorldType::PIE || WorldType == EWorldType::GamePreview;
}

void USnookerPhysicsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    check(IsInGameThread());
    Super::Initialize(Collection);
    bInitialized = true;
}

void USnookerPhysicsSubsystem::Deinitialize()
{
    check(IsInGameThread());
    bInitialized = false;
    ShotToken.Invalidate();
    bShotInitialized = false;
    PhysicsEvents.Clear();
    PhysicsFaults.Clear();
    Service.reset();
    ForwardedEventCount = 0;
    bFaultForwarded = false;
    Super::Deinitialize();
}

ESnookerPhysicsAvailability USnookerPhysicsSubsystem::GetAvailability() const
{
    check(IsInGameThread());
    if (!bInitialized) return ESnookerPhysicsAvailability::NotInitialized;
    return Service ? ESnookerPhysicsAvailability::Ready : ESnookerPhysicsAvailability::BackendUnavailable;
}

bool USnookerPhysicsSubsystem::RejectUnavailable(FString& OutError) const
{
    check(IsInGameThread());
    OutError = bInitialized
        ? TEXT("PhysicsCore service is not configured; simulation is unavailable.")
        : TEXT("Snooker physics Subsystem is not initialized.");
    return false;
}

bool USnookerPhysicsSubsystem::CanMutate(FString& OutError) const
{
    check(IsInGameThread());
    if (!bInitialized) return RejectUnavailable(OutError);
    if (bInOperation)
    {
        OutError = TEXT("Physics callbacks must not re-enter service configuration, BeginShot or Step.");
        return false;
    }
    return true;
}

bool USnookerPhysicsSubsystem::CanReadShot(FString& OutError) const
{
    check(IsInGameThread());
    if (!bInitialized || !Service) return RejectUnavailable(OutError);
    if (!bShotInitialized)
    {
        OutError = TEXT("PhysicsCore service requires a successful BeginShot before simulation queries.");
        return false;
    }
    return true;
}

bool USnookerPhysicsSubsystem::TryConfigureService(const Snooker::PhysicsBundle& Bundle, FString& OutError)
{
    if (!CanMutate(OutError)) return false;
    TGuardValue<bool> Guard(bInOperation, true);
    std::string Error;
    auto Candidate = Snooker::CreatePhysicsService(Bundle, &Error);
    if (!Candidate)
    {
        OutError = UTF8_TO_TCHAR(Error.c_str());
        return false;
    }
    Service = std::move(Candidate);
    Parameters = Bundle;
    ShotToken.Invalidate();
    bShotInitialized = false;
    ForwardedEventCount = 0;
    bFaultForwarded = false;
    OutError.Reset();
    return true;
}

bool USnookerPhysicsSubsystem::TryBeginShot(const Snooker::PhysicsSnapshot& Initial, const Snooker::ShotInput& Input, FString& OutError)
{
    if (!CanMutate(OutError)) return false;
    if (!Service) return RejectUnavailable(OutError);
    TGuardValue<bool> Guard(bInOperation, true);
    std::string Error;
    if (!Service->BeginShot(Initial, Input, &Error))
    {
        OutError = UTF8_TO_TCHAR(Error.c_str());
        return false;
    }
    bShotInitialized = true;
    ShotToken = FGuid::NewGuid();
    ForwardedEventCount = 0;
    bFaultForwarded = false;
    OutError.Reset();
    ForwardPending();
    return true;
}

bool USnookerPhysicsSubsystem::TryStep(Snooker::Seconds FrameTime, Snooker::PhysicsRunState& OutState, FString& OutError)
{
    if (!CanMutate(OutError) || !CanReadShot(OutError)) return false;
    TGuardValue<bool> Guard(bInOperation, true);
    std::string Error;
    Snooker::PhysicsRunState State;
    if (!Service->Step(FrameTime, State, &Error))
    {
        OutError = UTF8_TO_TCHAR(Error.c_str());
        return false;
    }
    OutState = State;
    // A true core return may carry a physical fault and its diagnostic message.
    OutError = UTF8_TO_TCHAR(Error.c_str());
    ForwardPending();
    return true;
}

bool USnookerPhysicsSubsystem::TryGetSnapshot(Snooker::PhysicsSnapshot& OutSnapshot, FString& OutError) const
{
    if (!CanReadShot(OutError)) return false;
    OutSnapshot = Service->SaveSnapshot();
    OutError.Reset();
    return true;
}

bool USnookerPhysicsSubsystem::TryIsSettled(bool& OutSettled, FString& OutError) const
{
    if (!CanReadShot(OutError)) return false;
    OutSettled = Service->IsSettled();
    OutError.Reset();
    return true;
}

bool USnookerPhysicsSubsystem::TryGetEvents(std::vector<Snooker::PhysicsEvent>& OutEvents, FString& OutError) const
{
    if (!CanReadShot(OutError)) return false;
    OutEvents = Service->GetEvents();
    OutError.Reset();
    return true;
}

bool USnookerPhysicsSubsystem::TryGetFault(Snooker::PhysicsFault& OutFault, FString& OutError) const
{
    if (!CanReadShot(OutError)) return false;
    OutFault = Service->GetFault();
    OutError.Reset();
    return true;
}

void USnookerPhysicsSubsystem::ForwardPending()
{
    const auto& Events = Service->GetEvents();
    // Own pending values during dispatch: a listener may tear down its world.
    const std::vector<Snooker::PhysicsEvent> Pending(Events.begin() + ForwardedEventCount, Events.end());
    ForwardedEventCount = Events.size();
    const Snooker::PhysicsFault Fault = Service->GetFault();
    const bool bNotifyFault = !bFaultForwarded && Fault.Code != Snooker::PhysicsFaultCode::None;
    bFaultForwarded = bFaultForwarded || bNotifyFault;
    for (const auto& Event : Pending) PhysicsEvents.Broadcast(Event);
    if (bNotifyFault) PhysicsFaults.Broadcast(Fault);
}

FDelegateHandle USnookerPhysicsSubsystem::AddPhysicsEventListener(const FSnookerPhysicsEvent::FDelegate& Listener)
{
    check(IsInGameThread());
    return bInitialized && Listener.IsBound() ? PhysicsEvents.Add(Listener) : FDelegateHandle();
}

void USnookerPhysicsSubsystem::RemovePhysicsEventListener(FDelegateHandle Handle)
{
    check(IsInGameThread());
    PhysicsEvents.Remove(Handle);
}

FDelegateHandle USnookerPhysicsSubsystem::AddPhysicsFaultListener(const FSnookerPhysicsFaultEvent::FDelegate& Listener)
{
    check(IsInGameThread());
    return bInitialized && Listener.IsBound() ? PhysicsFaults.Add(Listener) : FDelegateHandle();
}

void USnookerPhysicsSubsystem::RemovePhysicsFaultListener(FDelegateHandle Handle)
{
    check(IsInGameThread());
    PhysicsFaults.Remove(Handle);
}
