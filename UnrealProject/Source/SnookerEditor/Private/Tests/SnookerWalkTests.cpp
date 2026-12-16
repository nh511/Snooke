#if WITH_DEV_AUTOMATION_TESTS

#include "SnookerWalkPawn.h"
#include "SnookerPhysicsLab.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedPlayerInput.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

namespace
{
bool ToggleWalk(UWorld* World)
{
    return IConsoleManager::Get().ProcessUserConsoleInput(TEXT("Snooker.Lab.Walk"), *GLog, World);
}

class FExerciseSnookerWalk final : public IAutomationLatentCommand
{
public:
    FExerciseSnookerWalk(FAutomationTestBase& InTest, const FString& InCase) : Test(InTest), Case(InCase) {}

    virtual bool Update() override
    {
        UWorld* World = AutomationCommon::GetAnyGameWorld();
        if (!Test.TestTrue(TEXT("Live lab PIE"), World && World->WorldType == EWorldType::PIE)) return true;
        TActorIterator<ASnookerPhysicsLab> Lab(World);
        APlayerController* PC = World->GetFirstPlayerController();
        if (!Test.TestTrue(TEXT("Lab and local player"), Lab && PC && !PC->GetPawn())) return true;
        const auto Beds = Lab->GetComponentsByTag(UStaticMeshComponent::StaticClass(), TEXT("LabBed"));
        if (!Test.TestEqual(TEXT("One actual lab bed"), Beds.Num(), 1)) return true;
        const auto* Bed = CastChecked<UStaticMeshComponent>(Beds[0]);
        const FBox Bounds = Bed->Bounds.GetBox();
        Test.TestTrue(TEXT("Display mesh stays non-colliding"), Bed->GetCollisionEnabled() == ECollisionEnabled::NoCollision);

        AActor* Overhead = PC->GetViewTarget();
        Test.TestTrue(TEXT("Walk command"), ToggleWalk(World));
        auto* Pawn = Cast<ASnookerWalkPawn>(PC->GetPawn());
        auto* Input = Cast<UEnhancedPlayerInput>(PC->PlayerInput);
        if (!Test.TestNotNull(TEXT("Walk pawn possessed"), Pawn) ||
            !Test.TestNotNull(TEXT("Enhanced input"), Input)) return true;
        Test.TestTrue(TEXT("Walk view"), PC->GetViewTarget() == Pawn);
        auto* Movement = CastChecked<USnookerWalkMovement>(Pawn->GetMovementComponent());
        const auto* Capsule = CastChecked<UCapsuleComponent>(Pawn->GetRootComponent());
        const double Radius = Capsule->GetScaledCapsuleRadius();
        const FVector Start = Pawn->GetActorLocation();
        const double FloorZ = Start.Z - Capsule->GetScaledCapsuleHalfHeight();
        const bool bStanceCase = Case == TEXT("Stance") || Case == TEXT("Rail");
        APlayerCameraManager* Camera = PC->PlayerCameraManager;
        if (bStanceCase && !Test.TestNotNull(TEXT("Player camera"), Camera)) return true;
        const auto Key = [Input](FKey Button, bool bDown) {
            Input->InputKey(FInputKeyEventArgs::CreateSimulated(Button, bDown ? IE_Pressed : IE_Released,
                bDown ? 1.f : 0.f));
        };
        // Drive the possessed pawn's normal input stack and swept movement at a fixed rate.
        bool bClear = true;
        bool bCameraClear = true;
        const auto Step = [&](int32 Frames, float Dt = 1.f / 60.f) {
            for (int32 Frame = 0; Frame < Frames; ++Frame)
            {
                // TickActor also clears the accumulated mouse rotation after PlayerTick.
                PC->TickActor(Dt, LEVELTICK_All, PC->PrimaryActorTick);
                Movement->TickComponent(Dt, LEVELTICK_All, nullptr);
                const FVector P = Pawn->GetActorLocation();
                const double Distance = FVector::Dist2D(P, Bounds.GetClosestPointTo(P));
                bClear &= Distance >= Radius - 0.1 && Capsule->GetScaledCapsuleRadius() == Radius &&
                    FMath::IsNearlyEqual(P.Z - Capsule->GetScaledCapsuleHalfHeight(), FloorZ, 0.01);
                if (bStanceCase)
                {
                    Camera->UpdateCamera(Dt);
                    const FVector Eye = Camera->GetCameraLocation();
                    bCameraClear &= FVector::Dist2D(Eye, Bounds.GetClosestPointTo(Eye)) >= Radius - 0.1 &&
                        Eye.Equals(Pawn->GetPawnViewLocation(), 0.01);
                }
                else bClear &= FMath::IsNearlyEqual(P.Z, Start.Z, 0.01);
            }
        };
        const auto Speed = [Movement]() { return Movement->Velocity.Size(); };
        if (Case == TEXT("Stance"))
        {
            Key(EKeys::D, true);
            Step(15);
            const double StandingEye = Camera->GetCameraLocation().Z;
            Test.TestTrue(TEXT("Start standing at full speed"), !Pawn->IsCrouched() &&
                FMath::IsNearlyEqual(StandingEye - FloorZ, 162.5, 0.01) && FMath::IsNearlyEqual(Speed(), 180.0, 0.01));
            Key(EKeys::C, true);
            Step(1);
            Test.TestTrue(TEXT("C lowers the view and caps existing velocity immediately"), Pawn->IsCrouched() &&
                FMath::IsNearlyEqual(StandingEye - Camera->GetCameraLocation().Z, 55.0, 0.01) &&
                FMath::IsNearlyEqual(Capsule->GetScaledCapsuleHalfHeight(), 60.f) &&
                FMath::IsNearlyEqual(Speed(), 90.0, 0.01));
            const double Before = Pawn->GetActorLocation().Y;
            Step(30);
            Test.TestTrue(TEXT("Half second crouched travel"), FMath::IsNearlyEqual(Pawn->GetActorLocation().Y - Before, 45.0, 0.01));
            Key(EKeys::C, false);
            Step(15);
            Test.TestTrue(TEXT("Release restores standing view and speed"), !Pawn->IsCrouched() &&
                FMath::IsNearlyEqual(Camera->GetCameraLocation().Z, StandingEye, 0.01) &&
                FMath::IsNearlyEqual(Speed(), 180.0, 0.01));
            Key(EKeys::D, false);
            Step(15);

            Key(EKeys::C, true);
            Step(2);
            AActor* Roof = World->SpawnActor<AActor>();
            auto* Box = NewObject<UBoxComponent>(Roof);
            Roof->SetRootComponent(Box);
            Box->InitBoxExtent(FVector(50, 50, 5));
            Box->SetWorldLocation(Pawn->GetActorLocation() + FVector::UpVector * 80);
            Box->SetCollisionProfileName(TEXT("BlockAll"));
            Box->RegisterComponent();
            Key(EKeys::C, false);
            Step(3);
            Test.TestTrue(TEXT("No expansion through low ceiling"), Pawn->IsCrouched() &&
                FMath::IsNearlyEqual(Camera->GetCameraLocation().Z - FloorZ, 107.5, 0.01));
            Roof->Destroy();
            Step(2);
            Test.TestTrue(TEXT("Stand once clear without another key press"), !Pawn->IsCrouched());
        }
        else if (Case == TEXT("Rail"))
        {
            PC->SetControlRotation(FRotator(-35, 0, 0));
            Key(EKeys::C, true);
            Key(EKeys::W, true);
            Step(75);
            const auto AtRail = [&]() {
                return FMath::IsNearlyEqual(Pawn->GetActorLocation().X, Bounds.Min.X - Radius, 0.5);
            };
            Test.TestTrue(TEXT("Crouched stop at rail"), Pawn->IsCrouched() && AtRail());
            for (int32 Cycle = 0; Cycle < 3; ++Cycle)
            {
                Key(EKeys::C, false);
                Step(2);
                Test.TestTrue(TEXT("Stand against rail"), !Pawn->IsCrouched() && AtRail());
                Key(EKeys::C, true);
                Step(2);
                Test.TestTrue(TEXT("Crouch against rail"), Pawn->IsCrouched() && AtRail());
            }
            Key(EKeys::D, true);
            Step(30);
            Test.TestTrue(TEXT("Slide crouched along rail"), Pawn->GetActorLocation().Y > Start.Y + 15 && AtRail());
            Key(EKeys::D, false);
            Key(EKeys::W, false);
            Key(EKeys::C, false);
            Step(15);
            Test.TestTrue(TEXT("Standing at rail after release"), !Pawn->IsCrouched() && AtRail());
        }
        else if (Case == TEXT("Circuit"))
        {
            // Reach each side without teleporting. Include the braking distance at each turn.
            const auto Leg = [&](FKey Button, int32 Axis, double Target, double Sign) {
                Key(Button, true);
                for (int32 N = 0; N < 300 && (Target - Pawn->GetActorLocation()[Axis]) * Sign > 0; ++N) Step(1);
                Key(Button, false);
                Step(15);
                return FMath::Abs(Pawn->GetActorLocation()[Axis] - Target) < 18 && Speed() < 0.01;
            };
            Test.TestTrue(TEXT("Outside right rail"), Leg(EKeys::D, 1, Bounds.Max.Y + 80, 1));
            Test.TestTrue(TEXT("Past far end"), Leg(EKeys::W, 0, Bounds.Max.X + 80, 1));
            Test.TestTrue(TEXT("Outside left rail"), Leg(EKeys::A, 1, Bounds.Min.Y - 80, -1));
            Test.TestTrue(TEXT("Back past near end"), Leg(EKeys::S, 0, Start.X + 12, -1));
            Test.TestTrue(TEXT("Return to start"), Leg(EKeys::D, 1, Start.Y - 12, 1));
            Test.TestTrue(TEXT("Circuit closed within 6 cm"), FVector::Dist(Start, Pawn->GetActorLocation()) < 6);
        }
        else if (Case == TEXT("Blocking"))
        {
            Key(EKeys::W, true);
            Step(60);
            const FVector Contact = Pawn->GetActorLocation();
            Test.TestTrue(TEXT("Stop at actual bed edge"), FMath::IsNearlyEqual(Contact.X, Bounds.Min.X - Radius, 0.5));
            Key(EKeys::D, true);
            Step(20);
            const FVector Slide = Pawn->GetActorLocation();
            Test.TestTrue(TEXT("Diagonal contact slides along rail"), Slide.Y > Contact.Y + 20 &&
                FMath::IsNearlyEqual(Slide.X, Contact.X, 0.5));
            Key(EKeys::D, false);
            Key(EKeys::W, false);
            Step(15);

            // A real, thin blocking volume behind the player, independent of the table.
            AActor* Wall = World->SpawnActor<AActor>();
            auto* Box = NewObject<UBoxComponent>(Wall);
            Wall->SetRootComponent(Box);
            Box->InitBoxExtent(FVector(1, 200, 100));
            Box->SetWorldLocation(Start - FVector(80, 0, 0));
            Box->SetCollisionProfileName(TEXT("BlockAll"));
            Box->RegisterComponent();
            Key(EKeys::S, true);
            Step(30);
            const double WallStop = Start.X - 79 + Radius;
            Test.TestTrue(TEXT("Approaching wall at speed"), Pawn->GetActorLocation().X > WallStop + 10 &&
                Movement->Velocity.X < -170);
            Step(1, 1.f); // An unswept step would land completely beyond the wall.
            Test.TestTrue(TEXT("No penetration on hitch frame"), Pawn->GetActorLocation().X >= WallStop);
            // UE pulls long sweeps slightly back from contact. Keep walking into the wall
            // at normal frame rate to measure the sustained blocking position.
            Step(15);
            Test.TestTrue(TEXT("Still blocked while held"), FMath::IsNearlyEqual(Pawn->GetActorLocation().X, WallStop, 0.5));
            Key(EKeys::S, false);
            Step(15);
            Test.TestTrue(TEXT("Hitch cannot tunnel through 2 cm wall"),
                FMath::IsNearlyEqual(Pawn->GetActorLocation().X, WallStop, 0.5));
            Wall->Destroy();
        }
        else
        {
            Key(EKeys::A, true);
            Step(1);
            Test.TestTrue(TEXT("Accelerates gradually"), Speed() > 0 && Speed() < Movement->MaxSpeed);
            Step(15);
            Test.TestTrue(TEXT("Walking speed"), FMath::IsNearlyEqual(Speed(), 180.0, 0.01));
            Key(EKeys::S, true);
            Step(15);
            Test.TestTrue(TEXT("Diagonal speed capped"), FMath::IsNearlyEqual(Speed(), 180.0, 0.01));
            Key(EKeys::S, false);
            Key(EKeys::A, false);
            Step(1);
            Test.TestTrue(TEXT("Brakes gradually"), Speed() > 0 && Speed() < Movement->MaxSpeed);
            Step(15);
            Test.TestTrue(TEXT("Rest"), Speed() < 0.01);
            const double InitialYaw = PC->GetControlRotation().Yaw;
            Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX, IE_Axis, 12.f, 1));
            Step(1);
            Test.TestFalse(TEXT("Mouse turns the walk view"), FMath::IsNearlyEqual(PC->GetControlRotation().Yaw, InitialYaw));
            PC->SetControlRotation(FRotator(-30, 90, 0));
            auto& Interaction = Pawn->GetInteraction();
            Test.TestTrue(TEXT("Observe"), Interaction.TryAction(ESnookerPlayerAction::Observe));
            const FVector Before = Pawn->GetActorLocation();
            Key(EKeys::W, true);
            Step(10);
            const FVector After = Pawn->GetActorLocation();
            Test.TestTrue(TEXT("Walk follows yaw only"), After.Y > Before.Y + 5 && FMath::Abs(After.X - Before.X) < 0.01);
            Test.TestTrue(TEXT("Approach"), Interaction.TryAction(ESnookerPlayerAction::Approach));
            Step(10);
            Test.TestTrue(TEXT("Lock cancels held movement and inertia"), Pawn->GetActorLocation().Equals(After, 0.01) &&
                Speed() < 0.01 && Pawn->GetPendingMovementInputVector().IsNearlyZero());
            Key(EKeys::W, false);
            Step(1);
        }
        Test.TestTrue(TEXT("Capsule clear of bed and level on every step"), bClear);
        if (bStanceCase) Test.TestTrue(TEXT("Actual camera stays outside bed footprint every step"), bCameraClear);
        Test.TestTrue(TEXT("Exit walk"), ToggleWalk(World));
        PC->TickActor(1.f / 60.f, LEVELTICK_All, PC->PrimaryActorTick);
        Test.TestTrue(TEXT("Return to spectator"), !PC->GetPawn() && PC->IsInState(NAME_Spectating));
        Test.TestTrue(TEXT("Restore original lab view"), PC->GetViewTarget() == Overhead);
        return true;
    }

private:
    FAutomationTestBase& Test;
    FString Case;
};

// Re-enter after the circuit and let PIE alone tick input, movement and collision.
class FWalkToRail final : public IAutomationLatentCommand
{
public:
    explicit FWalkToRail(FAutomationTestBase& InTest) : Test(InTest) {}

    virtual bool Update() override
    {
        UWorld* World = AutomationCommon::GetAnyGameWorld();
        APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
        if (!Test.TestTrue(TEXT("PIE controller"), PC && World->WorldType == EWorldType::PIE)) return true;
        auto* Input = CastChecked<UEnhancedPlayerInput>(PC->PlayerInput);
        if (!Deadline)
        {
            if (!Test.TestTrue(TEXT("Re-enter walk"), !PC->GetPawn() && ToggleWalk(World) &&
                PC->GetPawn<ASnookerWalkPawn>())) return true;
            Start = PC->GetPawn()->GetActorLocation();
            Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W, IE_Pressed, 1.f));
            Deadline = FPlatformTime::Seconds() + 10.0;
            return false;
        }
        const auto* Pawn = PC->GetPawn<ASnookerWalkPawn>();
        if (!Test.TestNotNull(TEXT("Still possessed"), Pawn)) return true;
        const double Travel = Pawn->GetActorLocation().X - Start.X;
        const bool bStopped = Pawn->GetVelocity().IsNearlyZero();
        if ((Travel < 67.5 || !bStopped) && FPlatformTime::Seconds() < Deadline) return false;
        Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W, IE_Released, 0.f));
        Test.TestTrue(TEXT("PIE ticks reach and stop at rail"), FMath::IsNearlyEqual(Travel, 68.0, 0.5) && bStopped);
        Test.TestTrue(TEXT("Leave second walk"), ToggleWalk(World) && !PC->GetPawn());
        return true;
    }

private:
    FAutomationTestBase& Test;
    FVector Start = FVector::ZeroVector;
    double Deadline = 0;
};
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FSnookerWalkTests, "Snooker.Interaction.INT003",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

void FSnookerWalkTests::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
    Names = {TEXT("Circuit"), TEXT("Blocking"), TEXT("Control")};
    Commands = Names;
}

bool FSnookerWalkTests::RunTest(const FString& Parameters)
{
    if (!AutomationOpenMap(TEXT("/Game/Snooker/Maps/Map_PhysicsLab"), true)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FExerciseSnookerWalk(*this, Parameters));
    if (Parameters == TEXT("Circuit"))
    {
        ADD_LATENT_AUTOMATION_COMMAND(FWalkToRail(*this));
    }
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FSnookerStanceTests, "Snooker.Interaction.INT004",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

void FSnookerStanceTests::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
    Names = {TEXT("Stance"), TEXT("Rail")};
    Commands = Names;
}

bool FSnookerStanceTests::RunTest(const FString& Parameters)
{
    if (!AutomationOpenMap(TEXT("/Game/Snooker/Maps/Map_PhysicsLab"), true)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FExerciseSnookerWalk(*this, Parameters));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

#endif
