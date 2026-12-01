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
    // Future service ownership must end before Super; no callback may outlive this world.
    bInitialized = false;
    PhysicsEvents.Clear();
    PhysicsFaults.Clear();
    Super::Deinitialize();
}

ESnookerPhysicsAvailability USnookerPhysicsSubsystem::GetAvailability() const
{
    return bInitialized ? ESnookerPhysicsAvailability::BackendUnavailable : ESnookerPhysicsAvailability::NotInitialized;
}

bool USnookerPhysicsSubsystem::RejectUnavailable(FString& OutError) const
{
    check(IsInGameThread());
    OutError = bInitialized
        ? TEXT("PhysicsCore service is not connected; simulation is unavailable.")
        : TEXT("Snooker physics Subsystem is not initialized.");
    return false;
}

bool USnookerPhysicsSubsystem::TryBeginShot(const Snooker::PhysicsSnapshot&, const Snooker::ShotInput&, FString& OutError)
{
    return RejectUnavailable(OutError);
}

bool USnookerPhysicsSubsystem::TryStep(Snooker::Seconds, Snooker::PhysicsRunState&, FString& OutError)
{
    return RejectUnavailable(OutError);
}

bool USnookerPhysicsSubsystem::TryGetSnapshot(Snooker::PhysicsSnapshot&, FString& OutError) const
{
    return RejectUnavailable(OutError);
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
