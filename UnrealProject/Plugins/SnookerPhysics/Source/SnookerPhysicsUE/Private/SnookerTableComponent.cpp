#include "SnookerTableComponent.h"
#include "SnookerPhysicsSubsystem.h"
#include "Engine/World.h"

USnookerTableComponent::USnookerTableComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void USnookerTableComponent::OnRegister()
{
    Super::OnRegister();
    PhysicsSubsystem = GetWorld() ? GetWorld()->GetSubsystem<USnookerPhysicsSubsystem>() : nullptr;
}

void USnookerTableComponent::OnUnregister()
{
    PhysicsSubsystem.Reset();
    Super::OnUnregister();
}

USnookerPhysicsSubsystem* USnookerTableComponent::GetPhysicsSubsystem() const
{
    auto* Subsystem = PhysicsSubsystem.Get();
    return IsRegistered() && Subsystem && Subsystem->GetAvailability() != ESnookerPhysicsAvailability::NotInitialized
        ? Subsystem : nullptr;
}
