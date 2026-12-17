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
    BackendUnavailable,
    Ready
};

// Native core payloads retain SI units, precision and protocol identity.
// Delegate storage is private: callers can subscribe, but cannot broadcast.
DECLARE_MULTICAST_DELEGATE_OneParam(FSnookerPhysicsEvent, const Snooker::PhysicsEvent&);
DECLARE_MULTICAST_DELEGATE_OneParam(FSnookerPhysicsFaultEvent, const Snooker::PhysicsFault&);

/** World-scoped simulation boundary, exclusively owning the original core service.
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

    // Transactional replacement: no injected backend and no mutation on invalid config.
    // Configuration is native-only and requires an explicit successful BeginShot.
    bool TryConfigureService(const Snooker::PhysicsBundle& Bundle, FString& OutError);
    // A configured service has no live table until its first successful BeginShot.
    bool HasInitializedShot() const { check(IsInGameThread()); return bShotInitialized; }
    // Identifies a specific successful BeginShot, even across identical restarts.
    FGuid GetShotToken() const { check(IsInGameThread()); return ShotToken; }
    const Snooker::PhysicsBundle& GetParameters() const { check(IsInGameThread() && Service); return Parameters; }

    // Failure leaves all output arguments except OutError untouched.
    // COR-008 owns UE type conversion; these APIs use the original core protocol.
    bool TryBeginShot(const Snooker::PhysicsSnapshot& Initial, const Snooker::ShotInput& Input, FString& OutError);
    bool TryStep(Snooker::Seconds FrameTime, Snooker::PhysicsRunState& OutState, FString& OutError);
    bool TryGetSnapshot(Snooker::PhysicsSnapshot& OutSnapshot, FString& OutError) const;
    bool TryIsSettled(bool& OutSettled, FString& OutError) const;
    bool TryGetEvents(std::vector<Snooker::PhysicsEvent>& OutEvents, FString& OutError) const;
    bool TryGetFault(Snooker::PhysicsFault& OutFault, FString& OutError) const;

    // Borrowed payloads are valid only during the synchronous callback.
    // Core event order, exactly once per successful shot; separate latched fault channel.
    FDelegateHandle AddPhysicsEventListener(const FSnookerPhysicsEvent::FDelegate& Listener);
    void RemovePhysicsEventListener(FDelegateHandle Handle);
    FDelegateHandle AddPhysicsFaultListener(const FSnookerPhysicsFaultEvent::FDelegate& Listener);
    void RemovePhysicsFaultListener(FDelegateHandle Handle);

protected:
    virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;

private:
    bool RejectUnavailable(FString& OutError) const;
    bool CanMutate(FString& OutError) const;
    bool CanReadShot(FString& OutError) const;
    void ForwardPending();
    bool bInitialized = false;
    bool bShotInitialized = false;
    bool bInOperation = false;
    bool bFaultForwarded = false;
    std::size_t ForwardedEventCount = 0;
    FGuid ShotToken;
    Snooker::PhysicsBundle Parameters;
    std::unique_ptr<Snooker::ISnookerPhysicsService> Service;
    FSnookerPhysicsEvent PhysicsEvents;
    FSnookerPhysicsFaultEvent PhysicsFaults;
};
