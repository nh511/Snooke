#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include <Snooker/Service/ISnookerPhysicsService.h>
#include "SnookerPhysicsSubsystem.generated.h"

// Adapter availability is not PhysicsRunState and is not a physical fault.
UENUM(BlueprintType)
enum class ESnookerPhysicsAvailability : uint8
{
    NotInitialized,
    BackendUnavailable
};

// Native core payloads retain SI units, precision and protocol identity.
// Delegate storage is private: callers can subscribe, but cannot broadcast.
DECLARE_MULTICAST_DELEGATE_OneParam(FSnookerPhysicsEvent, const Snooker::PhysicsEvent&);
DECLARE_MULTICAST_DELEGATE_OneParam(FSnookerPhysicsFaultEvent, const Snooker::PhysicsFault&);

/** World-scoped simulation boundary. COR-009 will create/own the core service here.
 * COR-007 exposes lifecycle and subscriptions; no backend exists yet.
 * All methods and subscriptions belong to the game thread. No automatic ticking.
 */
UCLASS(BlueprintType)
class SNOOKERPHYSICSUE_API USnookerPhysicsSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    UFUNCTION(BlueprintPure, Category = "Snooker|Physics")
    ESnookerPhysicsAvailability GetAvailability() const;

    // Failure leaves all output arguments except OutError untouched.
    // COR-008 owns UE type conversion; these APIs use the original core protocol.
    bool TryBeginShot(const Snooker::PhysicsSnapshot& Initial, const Snooker::ShotInput& Input, FString& OutError);
    bool TryStep(Snooker::Seconds FrameTime, Snooker::PhysicsRunState& OutState, FString& OutError);
    bool TryGetSnapshot(Snooker::PhysicsSnapshot& OutSnapshot, FString& OutError) const;

    // Borrowed payloads are valid only during the synchronous callback.
    // Forwarding starts in COR-009: core event order, separate latched fault channel.
    FDelegateHandle AddPhysicsEventListener(const FSnookerPhysicsEvent::FDelegate& Listener);
    void RemovePhysicsEventListener(FDelegateHandle Handle);
    FDelegateHandle AddPhysicsFaultListener(const FSnookerPhysicsFaultEvent::FDelegate& Listener);
    void RemovePhysicsFaultListener(FDelegateHandle Handle);

protected:
    virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;

private:
    bool RejectUnavailable(FString& OutError) const;
    bool bInitialized = false;
    FSnookerPhysicsEvent PhysicsEvents;
    FSnookerPhysicsFaultEvent PhysicsFaults;
};
