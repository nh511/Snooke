#include "SnookerLabTrajectoryComponent.h"
#include "SnookerPhysicsSubsystem.h"
#include "SnookerTypeConversions.h"
#include "SnookerUELog.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/LineBatchComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"

namespace
{
bool IsContact(Snooker::PhysicsEventKind Kind)
{
    using EKind = Snooker::PhysicsEventKind;
    return Kind == EKind::BallBall || Kind == EKind::Cushion || Kind == EKind::Jaw || Kind == EKind::PocketContact;
}
}

void USnookerLabTrajectoryComponent::RecordFrame(const Snooker::PhysicsSnapshot& Snapshot,
    const USnookerPhysicsSubsystem& Physics, bool bNewShot)
{
    if (bNewShot)
    {
        Frames.clear();
        Events.clear();
        Cursor = INDEX_NONE;
    }
    // A render tick may consume zero or several fixed steps. Never fabricate intermediate states.
    if (!Frames.empty() && Frames.back().StepIndex == Snapshot.StepIndex) return;
    if (Snapshot.EventCount != Events.size())
    {
        FString Error;
        if (!Physics.TryGetEvents(Events, Error))
            UE_LOG(LogSnookerValidation, Error, TEXT("Cannot read trajectory events: %s"), *Error);
    }
    Frames.push_back(Snapshot);
    if (View != ESnookerLabView::Off && (Cursor == INDEX_NONE || View == ESnookerLabView::Timeline))
        Redraw();
}

const Snooker::PhysicsSnapshot* USnookerLabTrajectoryComponent::GetSelectedSnapshot() const
{
    return Frames.empty() ? nullptr : &Frames[GetSelectedIndex()];
}

bool USnookerLabTrajectoryComponent::SetView(ESnookerLabView NewView)
{
    if (Frames.empty()) return false;
    if ((View == ESnookerLabView::World) != (NewView == ESnookerLabView::World))
    {
        auto* Player = GetWorld()->GetFirstPlayerController();
        auto* Camera = Player ? Cast<ACameraActor>(Player->GetViewTarget()) : nullptr;
        if (!Camera) return false;
        auto* Lens = Camera->GetCameraComponent();
        if (NewView == ESnookerLabView::World)
        {
            OverheadTransform = Camera->GetActorTransform();
            OverheadFOV = Lens->FieldOfView;
            const FVector Eye = GetOwner()->GetActorTransform().TransformPosition(FVector(65, 300, 245));
            Camera->SetActorLocationAndRotation(Eye, (GetOwner()->GetActorLocation() - Eye).Rotation());
            Lens->SetProjectionMode(ECameraProjectionMode::Perspective);
            Lens->SetFieldOfView(66.0f);
        }
        else
        {
            Camera->SetActorTransform(OverheadTransform);
            Lens->SetProjectionMode(ECameraProjectionMode::Orthographic);
            Lens->SetFieldOfView(OverheadFOV);
        }
    }
    View = NewView;
    if (View == ESnookerLabView::Off) Cursor = INDEX_NONE;
    Redraw();
    return true;
}

bool USnookerLabTrajectoryComponent::SelectFrame(int32 Index)
{
    if (View == ESnookerLabView::Off || Index < INDEX_NONE || Index >= GetFrameCount()) return false;
    Cursor = Index;
    Redraw();
    return true;
}

void USnookerLabTrajectoryComponent::Redraw()
{
    if (Lines) Lines->Flush();
    if (Label) Label->SetVisibility(false);
    if (View == ESnookerLabView::Off) return;
    if (!Lines)
    {
        // Own this batch separately from Snooker.Debug.LoadExport and other worlds' diagnostics.
        Lines = NewObject<ULineBatchComponent>(GetOwner(), NAME_None, RF_Transient);
        Lines->RegisterComponent();
        Lines->SetComponentTickEnabled(false);
    }

    const FTransform Table = GetOwner()->GetActorTransform();
    const auto WorldPoint = [&Table](const Snooker::Vec3d& Position)
    {
        FVector Local = FVector::ZeroVector;
        SnookerUE::Conversions::CorePositionToUE(Position, Local);
        return Table.TransformPosition(Local);
    };
    const int32 Selected = GetSelectedIndex();
    TMap<uint32, FVector> Previous;
    for (int32 Index = 0; Index <= Selected; ++Index)
    {
        for (const auto& Ball : Frames[Index].Balls)
        {
            const FVector Point = WorldPoint(Ball.PositionMeters);
            const FVector* Start = Previous.Find(Ball.Id);
            if (Start && !Start->Equals(Point))
                Lines->DrawLine(*Start, Point, FLinearColor(0, 1, 1), 0, 1.2f, -1.0f);
            Previous.Add(Ball.Id, Point);
        }
    }
    const auto& Frame = Frames[Selected];
    for (const auto& Event : Events)
    {
        if (Event.Step > Frame.StepIndex) break;
        if (!IsContact(Event.Kind)) continue;
        const FVector Point = WorldPoint(Event.Point);
        Lines->DrawPoint(Point, FLinearColor::Red, 10.0f, 0, -1.0f);
        Lines->DrawCircle(Point, Table.GetUnitAxis(EAxis::X), Table.GetUnitAxis(EAxis::Y),
            FLinearColor::Red, 2.0f, 16, 0);
    }
    for (std::size_t I = 0; I < Frame.Balls.size(); ++I)
    {
        if (!Frame.PocketStates.empty() && Frame.PocketStates[I].State == Snooker::PocketState::Potted) continue;
        const auto& Ball = Frame.Balls[I];
        const FVector Point = WorldPoint(Ball.PositionMeters);
        FVector Velocity, Spin;
        using namespace SnookerUE::Conversions;
        if (CoreLinearVelocityToUE(Ball.LinearVelocityMetersPerSecond, Velocity) == EConversionResult::Success &&
            !Velocity.IsNearlyZero())
            Lines->DrawDirectionalArrow(Point, Point + Table.TransformVector(Velocity * 0.30),
                5.0f, FLinearColor::White, -1.0f, 0, 1.4f);
        if (CoreAxialVectorToUE(Ball.AngularVelocityRadiansPerSecond, Spin) == EConversionResult::Success &&
            !Spin.IsNearlyZero())
            Lines->DrawDirectionalArrow(Point, Point + Table.TransformVector(Spin * 1.5),
                5.0f, FLinearColor(1.0f, 0.32f, 0.04f), -1.0f, 0, 1.4f);
    }
    if (View == ESnookerLabView::Timeline) DrawTimeline(Table, Frame);
}

void USnookerLabTrajectoryComponent::DrawTimeline(const FTransform& Table, const Snooker::PhysicsSnapshot& Selected)
{
    // The map's orthographic camera shows 430 x 242 cm. Use the margin below the near rail.
    const double End = Frames.back().SimulationTimeSeconds;
    const auto Position = [&](double Time, double Offset)
    {
        const double Fraction = End > 0 ? Time / End : 0;
        return Table.TransformPosition(FVector(-178.0 + 356.0 * Fraction, 100.0 + Offset, 6));
    };
    Lines->DrawLine(Position(0, 0), Position(End, 0), FLinearColor(0.4f, 0.5f, 0.6f), 0, 1.0f, -1);
    for (const auto& Event : Events)
        if (IsContact(Event.Kind))
            Lines->DrawLine(Position(Event.Time, -3), Position(Event.Time, 3), FLinearColor::Red, 0, 1.5f, -1);
    const double Time = Selected.SimulationTimeSeconds;
    Lines->DrawLine(Position(0, 0), Position(Time, 0), FLinearColor(0, 1, 1), 0, 1.2f, -1);
    Lines->DrawLine(Position(Time, -4), Position(Time, 4), FLinearColor::White, 0, 1.8f, -1);
    if (!Label)
    {
        Label = NewObject<UTextRenderComponent>(GetOwner(), NAME_None, RF_Transient);
        Label->SetHorizontalAlignment(EHTA_Center);
        Label->SetVerticalAlignment(EVRTA_TextCenter);
        Label->SetWorldSize(8.0f);
        Label->SetTextMaterial(LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/UnlitText.UnlitText")));
        Label->RegisterComponent();
    }
    Label->SetWorldLocationAndRotation(Table.TransformPosition(FVector(0, 111, 6)),
        Table.TransformRotation(FRotator(90, 90, 0).Quaternion()));
    Label->SetText(FText::FromString(FString::Printf(TEXT("Frame %d / %d     Step %llu     %.3f / %.3f s"),
        GetSelectedIndex(), GetFrameCount() - 1, Selected.StepIndex, Time, End)));
    Label->SetVisibility(true);
}
