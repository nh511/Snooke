#include "SnookerBallComponent.h"
#include "SnookerPhysicsSubsystem.h"
#include "Engine/World.h"

USnookerBallComponent::USnookerBallComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void USnookerBallComponent::OnRegister()
{
    Super::OnRegister();
    PhysicsSubsystem = GetWorld() ? GetWorld()->GetSubsystem<USnookerPhysicsSubsystem>() : nullptr;
}

void USnookerBallComponent::OnUnregister()
{
    PhysicsSubsystem.Reset();
    Super::OnUnregister();
}

USnookerPhysicsSubsystem* USnookerBallComponent::GetPhysicsSubsystem() const
{
    auto* Subsystem = PhysicsSubsystem.Get();
    return IsRegistered() && Subsystem && Subsystem->GetAvailability() != ESnookerPhysicsAvailability::NotInitialized
        ? Subsystem : nullptr;
}
