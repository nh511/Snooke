#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING && !UE_BUILD_TEST

#include "SnookerLabTrajectoryComponent.h"
#include "SnookerPhysicsLab.h"
#include "SnookerPhysicsSubsystem.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/LineBatchComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/StringOutputDevice.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

namespace
{
class FInspectLabTrajectory final : public IAutomationLatentCommand
{
public:
    explicit FInspectLabTrajectory(FAutomationTestBase& InTest) : Test(InTest) {}

    bool Update() override
    {
        UWorld* World = AutomationCommon::GetAnyGameWorld();
        if (!Test.TestTrue(TEXT("Playing the lab in PIE"), World && World->WorldType == EWorldType::PIE)) return true;
        TActorIterator<ASnookerPhysicsLab> Lab(World);
        if (!Test.TestTrue(TEXT("Saved lab actor"), static_cast<bool>(Lab))) return true;
        auto* Trace = Lab->FindComponentByClass<USnookerLabTrajectoryComponent>();
        auto* Physics = World->GetSubsystem<USnookerPhysicsSubsystem>();
        auto* Player = World->GetFirstPlayerController();
        auto* Camera = Player ? Cast<ACameraActor>(Player->GetViewTarget()) : nullptr;
        if (!Test.TestNotNull(TEXT("Trajectory component"), Trace) ||
            !Test.TestNotNull(TEXT("World service"), Physics) ||
            !Test.TestNotNull(TEXT("Player camera"), Camera)) return true;

        auto Run = [&](const FString& Command)
        {
            FStringOutputDevice Output;
            Test.TestTrue(Command, IConsoleManager::Get().ProcessUserConsoleInput(*Command, Output, World));
        };
        if (!bStarted)
        {
            Test.TestTrue(TEXT("Diagnostics start off"), Trace->GetView() == ESnookerLabView::Off);
            Overhead = Camera->GetActorTransform();
            Run(TEXT("Snooker.Lab.Preset ball-collision"));
            Run(TEXT("Snooker.Lab.View top"));
            bStarted = true;
            Deadline = FPlatformTime::Seconds() + 90;
            return false;
        }

        FString Error;
        Snooker::PhysicsSnapshot Current;
        if (!Test.TestTrue(TEXT("Read actual shot"), Physics->TryGetSnapshot(Current, Error))) return true;
        if (Lab->IsActorTickEnabled())
        {
            if (FPlatformTime::Seconds() > Deadline)
            {
                Test.AddError(TEXT("Lab failed to settle while inspecting a historical frame"));
                return true;
            }
            // Pin an observed moving frame after impact. The service must keep advancing independently.
            if (Pinned == INDEX_NONE && Current.EventCount >= 2 && Current.SimulationTimeSeconds >= 1.2)
            {
                Pinned = Trace->GetSelectedIndex();
                Moving = Current;
                Run(FString::Printf(TEXT("Snooker.Lab.Frame %d"), Pinned));
            }
            return false;
        }

        std::vector<Snooker::PhysicsEvent> Events;
        if (!Test.TestTrue(TEXT("Recorded the collision before the shot settled"),
            Pinned > 0 && Moving.StepIndex < Current.StepIndex && Current.Phase == Snooker::ESnapshotPhase::AfterShot &&
            Physics->TryGetEvents(Events, Error) && Events.size() >= 2 && Events[1].Kind == Snooker::PhysicsEventKind::BallBall))
            return true;
        const int32 Count = Trace->GetFrameCount();
        const auto& Contact = Events[1].Point;
        const FVector Impact = Lab->GetActorTransform().TransformPosition(FVector(Contact.X, -Contact.Y, Contact.Z) * 100);
        auto* Lines = Lab->FindComponentByClass<ULineBatchComponent>();
        if (!Test.TestTrue(TEXT("Real registered trajectory batch"), Lines && Lines->IsRegistered())) return true;
        auto CheckSelection = [&]
        {
            const auto* Selected = Trace->GetSelectedSnapshot();
            Test.TestTrue(TEXT("The same recorded snapshot and cursor survive the view change"),
                Trace->GetFrameCount() == Count && Trace->GetSelectedIndex() == Pinned &&
                Selected && Selected->Serialize() == Moving.Serialize());
            for (const auto& Ball : Moving.Balls)
            {
                const FName Tag(*FString::Printf(TEXT("Ball%u"), Ball.Id));
                const auto Meshes = Lab->GetComponentsByTag(UStaticMeshComponent::StaticClass(), Tag);
                const auto& P = Ball.PositionMeters;
                Test.TestTrue(TEXT("Ball mesh follows the selected frame"),
                    Meshes.Num() == 1 && CastChecked<UStaticMeshComponent>(Meshes[0])->GetRelativeLocation().Equals(
                        FVector(P.X, -P.Y, P.Z) * 100, 1.e-4));
                const FTransform Table = Lab->GetActorTransform();
                const FVector Origin = Table.TransformPosition(FVector(P.X, -P.Y, P.Z) * 100);
                auto CheckArrow = [&](const FVector& Offset, const FLinearColor& Color)
                {
                    if (Offset.IsNearlyZero()) return;
                    const FVector End = Origin + Table.TransformVector(Offset);
                    Test.TestTrue(TEXT("Arrow starts at this ball and respects SI scale and handedness"),
                        Lines->BatchedLines.ContainsByPredicate([&](const FBatchedLine& Line)
                        {
                            return Line.Color == Color && Line.Start.Equals(Origin, 1.e-4) && Line.End.Equals(End, 1.e-4);
                        }));
                };
                const auto& V = Ball.LinearVelocityMetersPerSecond;
                const auto& W = Ball.AngularVelocityRadiansPerSecond;
                CheckArrow(FVector(V.X, -V.Y, V.Z) * 30.0, FLinearColor::White);
                CheckArrow(FVector(-W.X, W.Y, -W.Z) * 1.5, FLinearColor(1, 0.32f, 0.04f));
            }
            auto HasLine = [&](const FLinearColor& Color)
            {
                return Lines->BatchedLines.ContainsByPredicate([&](const FBatchedLine& Line)
                {
                    return Line.Color == Color && !Line.Start.Equals(Line.End);
                });
            };
            Test.TestTrue(TEXT("Paths, linear and angular arrows are drawn"),
                HasLine(FLinearColor(0, 1, 1)) && HasLine(FLinearColor::White) && HasLine(FLinearColor(1, 0.32f, 0.04f)));
            Test.TestTrue(TEXT("One point at the core collision, in world centimeters"),
                Lines->BatchedPoints.Num() == 1 && Lines->BatchedPoints[0].Position.Equals(Impact, 1.e-4));
        };
        CheckSelection();
        Run(TEXT("Snooker.Lab.View world"));
        Test.TestTrue(TEXT("Oblique player perspective"), Trace->GetView() == ESnookerLabView::World &&
            Camera->GetCameraComponent()->ProjectionMode == ECameraProjectionMode::Perspective &&
            !Camera->GetActorTransform().Equals(Overhead));
        CheckSelection();
        Run(TEXT("Snooker.Lab.View top"));
        Test.TestTrue(TEXT("Map's overhead projection restored"), Trace->GetView() == ESnookerLabView::Top &&
            Camera->GetCameraComponent()->ProjectionMode == ECameraProjectionMode::Orthographic &&
            Camera->GetActorTransform().Equals(Overhead));
        CheckSelection();
        Run(TEXT("Snooker.Lab.View timeline"));
        Run(TEXT("Snooker.Lab.Frame -1"));
        Run(FString::Printf(TEXT("Snooker.Lab.Frame %d"), Count));
        Run(TEXT("Snooker.Lab.View invalid"));
        CheckSelection();
        auto* Label = Lab->FindComponentByClass<UTextRenderComponent>();
        Test.TestTrue(TEXT("Visible timeline reports the selected step and time"), Trace->GetView() == ESnookerLabView::Timeline &&
            Label && Label->IsRegistered() && Label->IsVisible() &&
            Label->Text.ToString().Contains(FString::Printf(TEXT("Step %llu"), Moving.StepIndex)) &&
            Label->Text.ToString().Contains(FString::Printf(TEXT("%.3f"), Moving.SimulationTimeSeconds)));
        Run(TEXT("Snooker.Lab.Frame 0"));
        Test.TestTrue(TEXT("No future contact on the initial frame"),
            Trace->GetSelectedIndex() == 0 && Lines->BatchedPoints.IsEmpty());
        Run(TEXT("Snooker.Lab.Frame live"));
        Test.TestTrue(TEXT("Return to the authoritative final frame"), Trace->GetSelectedIndex() == Count - 1 &&
            Trace->GetSelectedSnapshot() && Trace->GetSelectedSnapshot()->Serialize() == Current.Serialize());
        Run(TEXT("Snooker.Lab.View off"));
        Test.TestTrue(TEXT("Off clears diagnostics"), Lines->BatchedLines.IsEmpty() && Lines->BatchedPoints.IsEmpty() &&
            Label && !Label->IsVisible());
        Snooker::PhysicsSnapshot After;
        Test.TestTrue(TEXT("Inspection leaves the service at rest"), Physics->TryGetSnapshot(After, Error) &&
            After.Serialize() == Current.Serialize() && !Lab->IsActorTickEnabled());
        Test.AddInfo(FString::Printf(TEXT("Compared frame %d of %d at step %llu across three views. Final step %llu."),
            Pinned, Count, Moving.StepIndex, Current.StepIndex));
        Run(TEXT("Snooker.Lab.Preset single-ball"));
        Test.TestTrue(TEXT("New shot replaces the trajectory"), Trace->GetFrameCount() == 1 &&
            Trace->GetSelectedSnapshot() && Trace->GetSelectedSnapshot()->Balls.size() == 1);
        return true;
    }

private:
    FAutomationTestBase& Test;
    FTransform Overhead;
    Snooker::PhysicsSnapshot Moving;
    int32 Pinned = INDEX_NONE;
    bool bStarted = false;
    double Deadline = 0;
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerLabTrajectoryViews, "Snooker.Validation.Trajectory.Views",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerLabTrajectoryViews::RunTest(const FString& Parameters)
{
    if (!TestTrue(TEXT("Open the saved lab map"), AutomationOpenMap(TEXT("/Game/Snooker/Maps/Map_PhysicsLab"), true)))
        return false;
    ADD_LATENT_AUTOMATION_COMMAND(FInspectLabTrajectory(*this));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

#endif
