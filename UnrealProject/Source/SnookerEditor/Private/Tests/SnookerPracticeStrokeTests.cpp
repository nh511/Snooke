#if WITH_DEV_AUTOMATION_TESTS

#include "SnookerCueAimComponent.h"
#include "CueProfileAsset.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedPlayerInput.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "SnookerPhysicsLab.h"
#include "SnookerPhysicsSubsystem.h"
#include "SnookerPlayerStateMachine.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include <Snooker/Rules/FrameSave.h>
#include <limits>

namespace
{
class FExercisePracticeStroke final : public IAutomationLatentCommand
{
public:
    FExercisePracticeStroke(FAutomationTestBase& InTest, bool bInIsolation)
        : Test(InTest), bIsolation(bInIsolation) {}

    bool Update() override
    {
        UWorld* World = AutomationCommon::GetAnyGameWorld();
        auto* PC = World ? World->GetFirstPlayerController() : nullptr;
        if (!Test.TestTrue(TEXT("PIE player"), PC && World->WorldType == EWorldType::PIE)) return true;
        auto* Aim = NewObject<USnookerCueAimComponent>(PC);
        Aim->RegisterComponent();
        ON_SCOPE_EXIT { Aim->DestroyComponent(); };

        FSnookerPlayerStateMachine State;
        using EAction = ESnookerPlayerAction;
        State.TryAction(EAction::Observe);
        State.TryAction(EAction::Approach);
        State.TryAction(EAction::ConfirmStance);
        State.TryAction(EAction::SelectSpin);
        if (bIsolation) CheckIsolation(*World, *Aim, State);
        else CheckAxis(*PC, *Aim, State);
        return true;
    }

private:
    void CheckAxis(APlayerController& PC, USnookerCueAimComponent& Aim, FSnookerPlayerStateMachine& State)
    {
        auto* Input = Cast<UEnhancedPlayerInput>(PC.PlayerInput);
        auto* Asset = NewObject<UCueProfileAsset>();
        Snooker::BallState Ball;
        Ball.Id = 17;
        Ball.PositionMeters = {0.41, -0.22, 0.02625};
        const FTransform Table(FRotator(0, 63, 0), FVector(110, -205, 80));
        FString Error;
        if (!Test.TestTrue(TEXT("Off-centre preview"), Input && Aim.BeginAim(*Asset, Ball, Table, Error) &&
            Aim.GetStaticMesh() && Aim.SelectStrikePoint({0.3, 0.4}, State))) return;
        const FTransform Rest = Aim.GetComponentTransform();
        Test.TestFalse(TEXT("SpinSelect cannot stroke"), Aim.UpdatePracticeStroke(State, 0.25));
        State.TryAction(ESnookerPlayerAction::BeginPractice);
        const auto Draft = Aim.GetDraft()->Serialize();
        const FBox Bounds = Aim.GetStaticMesh()->GetBoundingBox();
        const auto CheckEnds = [&](const FTransform& Contact, double Gap)
        {
            Test.TestTrue(TEXT("Expected tip clearance"), FMath::IsNearlyEqual(Aim.GetPracticeGapCm(), Gap, 1.e-6));
            for (double Z : {Bounds.Min.Z, Bounds.Max.Z})
            {
                const FVector End(0, 0, Z);
                const FVector Expected = Contact.TransformPosition(End) - Contact.GetUnitAxis(EAxis::Z) * Gap;
                Test.TestTrue(TEXT("Tip and butt travel on the same axis"),
                    Aim.GetComponentTransform().TransformPosition(End).Equals(Expected, 1.e-5));
            }
        };
        for (double Gap : {5.5, 10.5, 5.5, 0.5, 5.5})
        {
            Test.TestTrue(TEXT("Advance quarter cycle"), Aim.UpdatePracticeStroke(State, 0.25));
            CheckEnds(Rest, Gap);
            Test.TestTrue(TEXT("Preview preserves shot input"), Aim.GetDraft()->Serialize() == Draft);
        }
        for (double Invalid : {0.0, -0.1, std::numeric_limits<double>::quiet_NaN()})
            Test.TestFalse(TEXT("Invalid interval ignored"), Aim.UpdatePracticeStroke(State, Invalid));
        CheckEnds(Rest, 5.5);

        Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::RightMouseButton, IE_Pressed, 1.f));
        Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX, IE_Axis, 120.f, 1));
        Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseY, IE_Axis, 60.f, 1));
        Input->ProcessInputStack({}, 0.125f, false);
        Test.TestTrue(TEXT("Edit aim during practice"), Aim.UpdateFromPlayer(PC, State, 0.125));
        Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::RightMouseButton, IE_Released, 0.f));
        Input->ProcessInputStack({}, 0.125f, false);
        Test.TestTrue(TEXT("Change point mid-cycle"), Aim.SelectStrikePoint({-0.4, 0.3}, State));
        const FTransform Mid = Aim.GetComponentTransform();
        Test.TestTrue(TEXT("Follow tilted cue"), Mid.GetUnitAxis(EAxis::Z).Equals(
            Table.TransformVectorNoScale(FRotator(-15, 30, 0).Vector()), 1.e-6));
        Test.TestTrue(TEXT("Multiple periods preserve phase"), Aim.UpdatePracticeStroke(State, 2.25));
        FTransform EditedRest = Mid;
        EditedRest.AddToTranslation(Mid.GetUnitAxis(EAxis::Z) * 5.5);
        CheckEnds(EditedRest, 10.5);
        State.TryAction(ESnookerPlayerAction::Cancel);
        Test.TestFalse(TEXT("Cancel"), Aim.UpdatePracticeStroke(State, 0.0));
        Test.TestTrue(TEXT("Cancel restores edited contact"), Aim.GetPracticeGapCm() == 0.0 &&
            Aim.GetComponentTransform().Equals(EditedRest, 1.e-5));
        State.TryAction(ESnookerPlayerAction::BeginPractice);
        Test.TestTrue(TEXT("Re-entry starts a fresh cycle"), Aim.UpdatePracticeStroke(State, 0.5) &&
            FMath::IsNearlyEqual(Aim.GetPracticeGapCm(), 10.5));
        Aim.EndAim();
        Test.TestTrue(TEXT("No stale practice without draft"), !Aim.UpdatePracticeStroke(State, 0.25) &&
            Aim.GetPracticeGapCm() == 0.0 && !Aim.IsVisible());
    }

    void CheckIsolation(UWorld& World, USnookerCueAimComponent& Aim, FSnookerPlayerStateMachine& State)
    {
        TActorIterator<ASnookerPhysicsLab> Lab(&World);
        auto* Physics = World.GetSubsystem<USnookerPhysicsSubsystem>();
        FString Error;
        if (!Test.TestTrue(TEXT("Prepare two balls"), Lab && Physics && Lab->StartPreset(TEXT("ball-collision"), Error))) return;
        for (int32 Step = 0; Step < 1200 && Lab->IsActorTickEnabled(); ++Step) Lab->Tick(1.f / 60.f);
        bool bSettled = false;
        // The lab owns physics only. Keep the caller's match alongside the snapshot used for aim.
        Snooker::FrameSave Frame;
        if (!Test.TestTrue(TEXT("Start after the setup shot has finished"),
            Physics->TryIsSettled(bSettled, Error) && bSettled && Physics->TryGetSnapshot(Frame.Physics, Error) &&
            Frame.Physics.Balls.size() == 2 && Frame.Physics.Balls.front().Id == 1)) return;
        const auto Before = Frame.Physics.Serialize();
        uint8 MatchBefore[sizeof(Frame.Match)];
        FMemory::Memcpy(MatchBefore, &Frame.Match, sizeof(MatchBefore));
        int32 Events = 0;
        const auto Handle = Physics->AddPhysicsEventListener(FSnookerPhysicsEvent::FDelegate::CreateLambda(
            [&Events](const Snooker::PhysicsEvent&) { ++Events; }));
        ON_SCOPE_EXIT { Physics->RemovePhysicsEventListener(Handle); };

        if (!Test.TestTrue(TEXT("Practice from settled cue ball"),
            Aim.BeginAim(*NewObject<UCueProfileAsset>(), Frame.Physics.Balls.front(), Lab->GetActorTransform(), Error) &&
            Aim.SelectStrikePoint({0.3, 0.4}, State) && State.TryAction(ESnookerPlayerAction::BeginPractice))) return;
        const auto Draft = Aim.GetDraft()->Serialize();
        for (int32 Sample = 0; Sample < 120; ++Sample)
        {
            Snooker::PhysicsSnapshot Live;
            if (!Test.TestTrue(TEXT("Practice has no submission permission or collision"),
                Aim.UpdatePracticeStroke(State, 1.0 / 60.0) && State.GetState() == ESnookerPlayerState::PracticeStroke &&
                !State.GetPermissions().bCanSubmitShot && !Aim.IsSimulatingPhysics() &&
                Aim.GetCollisionEnabled() == ECollisionEnabled::NoCollision && Aim.GetDraft()->Serialize() == Draft) ||
                !Test.TestTrue(TEXT("No event or change to positions, velocities, spin or service clock"),
                Events == 0 && Physics->TryGetSnapshot(Live, Error) && Live.Serialize() == Before &&
                Frame.Physics.Serialize() == Before) ||
                !Test.TestTrue(TEXT("Caller match and shot history untouched"),
                FMemory::Memcmp(MatchBefore, &Frame.Match, sizeof(MatchBefore)) == 0 && Frame.Shots.empty())) return;
        }
    }

    FAutomationTestBase& Test;
    bool bIsolation;
};
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FSnookerPracticeStrokeTests, "Snooker.Interaction.INT012",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

void FSnookerPracticeStrokeTests::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
    Names = {TEXT("Axis"), TEXT("Isolation")};
    Commands = Names;
}

bool FSnookerPracticeStrokeTests::RunTest(const FString& Parameters)
{
    const bool bIsolation = Parameters == TEXT("Isolation");
    if (!AutomationOpenMap(bIsolation ? TEXT("/Game/Snooker/Maps/Map_PhysicsLab") :
        TEXT("/Game/Snooker/Maps/Map_FoundationExample"), true)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FExercisePracticeStroke(*this, bIsolation));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

#endif
