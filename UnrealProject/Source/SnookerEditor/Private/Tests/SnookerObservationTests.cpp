#if WITH_DEV_AUTOMATION_TESTS

#include "SnookerWalkPawn.h"
#include "SnookerPhysicsLab.h"
#include "SnookerPhysicsSubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedPlayerInput.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

namespace
{
class FExerciseObservation final : public IAutomationLatentCommand
{
public:
    FExerciseObservation(FAutomationTestBase& InTest, bool bInTracking) : Test(InTest), bTracking(bInTracking) {}

    virtual bool Update() override
    {
        UWorld* World = AutomationCommon::GetAnyGameWorld();
        if (!Test.TestTrue(TEXT("Live PIE"), World && World->WorldType == EWorldType::PIE)) return true;
        TActorIterator<ASnookerPhysicsLab> Lab(World);
        const auto* Physics = World->GetSubsystem<USnookerPhysicsSubsystem>();
        auto* PC = World->GetFirstPlayerController();
        if (!Test.TestTrue(TEXT("Lab and player"), Lab && Physics && PC && PC->PlayerCameraManager)) return true;
        FString Error;
        if (!Test.TestTrue(TEXT("Two-ball shot"), Lab->StartPreset(TEXT("ball-collision"), Error))) return true;
        ASnookerWalkPawn::ToggleLabWalk(World);
        auto* Pawn = Cast<ASnookerWalkPawn>(PC->GetPawn());
        auto* Input = Cast<UEnhancedPlayerInput>(PC->PlayerInput);
        if (!Test.TestTrue(TEXT("Walk camera and input"), Pawn && Input && PC->GetViewTarget() == Pawn)) return true;
        APlayerCameraManager* Camera = PC->PlayerCameraManager;
        const auto& Interaction = Pawn->GetInteraction();
        constexpr float Dt = 1.f / 60.f;
        // Drive the player only. The lab advances explicitly between observations in Tracking.
        const auto Step = [&]() {
            PC->TickActor(Dt, LEVELTICK_All, PC->PrimaryActorTick);
            Pawn->GetMovementComponent()->TickComponent(Dt, LEVELTICK_All, nullptr);
            Camera->UpdateCamera(Dt);
        };
        const auto Key = [&](FKey Button, bool bDown) {
            Input->InputKey(FInputKeyEventArgs::CreateSimulated(Button, bDown ? IE_Pressed : IE_Released,
                bDown ? 1.f : 0.f));
            Step();
        };
        const auto Press = [&](FKey Button) {
            Snooker::PhysicsSnapshot Before, Down, After;
            const bool bRead = Physics->TryGetSnapshot(Before, Error);
            Key(Button, true);
            const bool bPressed = Physics->TryGetSnapshot(Down, Error);
            Key(Button, false);
            Test.TestTrue(FString::Printf(TEXT("%s preserves the full service snapshot"), *Button.ToString()),
                bRead && bPressed && Physics->TryGetSnapshot(After, Error) &&
                Before.Serialize() == Down.Serialize() && Before.Serialize() == After.Serialize());
        };
        const auto LookingAt = [&](FName Tag) -> const UStaticMeshComponent* {
            if (Interaction.GetState() != ESnookerPlayerState::Observe) return nullptr;
            const FVector Eye = Camera->GetCameraLocation();
            if (!Eye.Equals(Pawn->GetPawnViewLocation(), 0.01)) return nullptr;
            for (const auto* Component : Lab->GetComponentsByTag(UStaticMeshComponent::StaticClass(), Tag))
            {
                const auto* Mesh = CastChecked<UStaticMeshComponent>(Component);
                const FVector Direction = (Mesh->GetComponentLocation() - Eye).GetSafeNormal();
                if (Mesh->IsVisible() && Camera->GetCameraRotation().Vector().Equals(Direction, 0.00001))
                    return Mesh;
            }
            return nullptr;
        };
        Press(EKeys::One);
        const auto* Cue = LookingAt(TEXT("Ball1"));
        if (!Test.TestNotNull(TEXT("View centered on cue ball"), Cue)) return true;
        if (!bTracking)
        {
            Press(EKeys::Two);
            const auto* ObjectBall = LookingAt(TEXT("LabBall"));
            Test.TestTrue(TEXT("View centered on object ball"), ObjectBall && ObjectBall != Cue);
            Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX, IE_Axis, 12.f, 1));
            Step();
            Test.TestTrue(TEXT("Mouse cannot dislodge the lock"), LookingAt(TEXT("LabBall")) == ObjectBall);
            const auto Cycle = [&](FKey Button, FName Tag) {
                TSet<const UStaticMeshComponent*> Seen;
                const UStaticMeshComponent* First = nullptr;
                for (int32 Index = 0; Index < 6; ++Index)
                {
                    Press(Button);
                    const auto* Mesh = LookingAt(Tag);
                    if (!Test.TestNotNull(*Tag.ToString(), Mesh)) return;
                    if (!First) First = Mesh;
                    Seen.Add(Mesh);
                }
                Test.TestEqual(TEXT("Six distinct targets"), Seen.Num(), 6);
                Press(Button);
                Test.TestTrue(TEXT("Wrap to first target"), LookingAt(Tag) == First);
            };
            Cycle(EKeys::Three, TEXT("LabPocket"));
            Cycle(EKeys::Four, TEXT("LabCushion"));
            Press(EKeys::Q);
            Test.TestTrue(TEXT("Cancel returns to walk"), Interaction.GetState() == ESnookerPlayerState::FreeWalk);
            const double Yaw = Camera->GetCameraRotation().Yaw;
            Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX, IE_Axis, 12.f, 1));
            Step();
            Test.TestFalse(TEXT("Mouse turns unlocked camera"), FMath::IsNearlyEqual(Yaw, Camera->GetCameraRotation().Yaw));
            Press(EKeys::One);
            Test.TestTrue(TEXT("Leave observation"), Pawn->GetInteraction().TryAction(ESnookerPlayerAction::Approach));
            Step();
            Press(EKeys::Three);
            Press(EKeys::Q);
            Test.TestTrue(TEXT("Observation cannot take over another phase"),
                Interaction.GetState() == ESnookerPlayerState::Approach);
        }
        else
        {
            const FVector Start = Cue->GetComponentLocation();
            const FVector Eye = Camera->GetCameraLocation();
            Key(EKeys::C, true);
            Key(EKeys::D, true);
            for (int32 Frame = 0; Frame < 12; ++Frame)
            {
                Lab->Tick(Dt);
                Step();
                Test.TestTrue(TEXT("Track the moving ball from the new eye"), LookingAt(TEXT("Ball1")) == Cue);
            }
            Test.TestTrue(TEXT("Ball moved and player crouch-walked"), !Start.Equals(Cue->GetComponentLocation(), 0.1) &&
                Pawn->IsCrouched() && FVector::Dist2D(Eye, Camera->GetCameraLocation()) > 1);
            Key(EKeys::D, false);
            Key(EKeys::C, false);
            if (!Test.TestTrue(TEXT("Replace shot"), Lab->StartPreset(TEXT("pocket"), Error))) return true;
            Step();
            Test.TestTrue(TEXT("Destroyed target releases view"), Interaction.GetState() == ESnookerPlayerState::FreeWalk);
            Press(EKeys::One);
            Press(EKeys::Two);
            Test.TestNotNull(TEXT("Absent object ball preserves cue lock"), LookingAt(TEXT("Ball1")));
            for (int32 Frame = 0; Frame < 600 && Lab->IsActorTickEnabled(); ++Frame) Lab->Tick(Dt);
            Step();
            const auto Balls = Lab->GetComponentsByTag(UStaticMeshComponent::StaticClass(), TEXT("LabBall"));
            Test.TestTrue(TEXT("Potted ball releases view"), Balls.Num() == 1 &&
                !CastChecked<UStaticMeshComponent>(Balls[0])->IsVisible() &&
                Interaction.GetState() == ESnookerPlayerState::FreeWalk);
            Press(EKeys::One);
            Test.TestTrue(TEXT("Cannot lock hidden ball"), Interaction.GetState() == ESnookerPlayerState::FreeWalk);
        }
        ASnookerWalkPawn::ToggleLabWalk(World);
        return true;
    }

private:
    FAutomationTestBase& Test;
    bool bTracking;
};
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FSnookerObservationTests, "Snooker.Interaction.INT005",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

void FSnookerObservationTests::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
    Names = {TEXT("Switch"), TEXT("Tracking")};
    Commands = Names;
}

bool FSnookerObservationTests::RunTest(const FString& Parameters)
{
    if (!AutomationOpenMap(TEXT("/Game/Snooker/Maps/Map_PhysicsLab"), true)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FExerciseObservation(*this, Parameters == TEXT("Tracking")));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

#endif
