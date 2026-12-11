#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedPlayerInput.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputKeyEventArgs.h"
#include "InputMappingContext.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

namespace
{
constexpr const TCHAR* PlayerActions[] = {
    TEXT("Move"), TEXT("Look"), TEXT("Crouch"), TEXT("Approach"),
    TEXT("Aim"), TEXT("Spin"), TEXT("Pullback"), TEXT("Cancel")
};

UInputAction* LoadPlayerAction(const FString& Name)
{
    return LoadObject<UInputAction>(nullptr,
        *FString::Printf(TEXT("/Game/Snooker/Data/Input/IA_%s.IA_%s"), *Name, *Name));
}

class FExerciseSnookerInput final : public IAutomationLatentCommand
{
public:
    FExerciseSnookerInput(FAutomationTestBase& InTest, const FString& InName) : Test(InTest), Name(InName) {}

    bool Update() override
    {
        UWorld* World = AutomationCommon::GetAnyGameWorld();
        if (!Test.TestTrue(TEXT("Real PIE world"), World && World->WorldType == EWorldType::PIE)) return true;
        APlayerController* PC = World->GetFirstPlayerController();
        auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC ? PC->GetLocalPlayer() : nullptr);
        UEnhancedPlayerInput* Input = Subsystem ? Subsystem->GetPlayerInput() : nullptr;
        auto* Context = LoadObject<UInputMappingContext>(nullptr,
            TEXT("/Game/Snooker/Data/Input/IMC_Snooker.IMC_Snooker"));
        if (!Test.TestNotNull(TEXT("Local Enhanced Player Input"), Input) ||
            !Test.TestNotNull(TEXT("Saved mapping context"), Context) ||
            !Test.TestTrue(TEXT("Context applied by DefaultInput.ini"), Subsystem->HasMappingContext(Context)))
            return true;

        // Listen to actual Triggered delegates. In UE 5.8 a blocked chord can still
        // have a non-zero raw action value, even though its delegate must not fire.
        UEnhancedInputComponent* Listener = NewObject<UEnhancedInputComponent>(PC);
        TArray<FString> Fired;
        FVector2D Value = FVector2D::ZeroVector;
        ON_SCOPE_EXIT { Listener->ClearActionEventBindings(); };
        for (const TCHAR* Label : PlayerActions)
        {
            UInputAction* Action = LoadPlayerAction(Label);
            if (!Test.TestNotNull(FString(TEXT("Saved action ")) + Label, Action)) return true;
            Listener->BindActionValueLambda(Action, ETriggerEvent::Triggered,
                [&, Label](const FInputActionValue& Sample)
                {
                    Fired.Add(Label);
                    Value = FVector2D(Sample[0], Sample[1]);
                });
        }

        auto Key = [Input](FKey Button, bool bDown)
        {
            Input->InputKey(FInputKeyEventArgs::CreateSimulated(Button, bDown ? IE_Pressed : IE_Released,
                bDown ? 1.f : 0.f));
        };
        auto Frame = [&](const FString& Expected, FVector2D Want = FVector2D::ZeroVector)
        {
            Fired.Reset();
            Value = FVector2D::ZeroVector;
            Input->ProcessInputStack({Listener}, 1.f / 60.f, false);
            Test.TestEqual(TEXT("Only the expected action fires"), FString::Join(Fired, TEXT(",")), Expected);
            Test.TestTrue(FString::Printf(TEXT("%s expected %s, received %s"),
                *Expected, *Want.ToString(), *Value.ToString()), Want.Equals(Value, UE_KINDA_SMALL_NUMBER));
        };
        auto Released = [&]()
        {
            Frame(TEXT(""));
            const auto* Action = LoadPlayerAction(Name);
            const auto* Instance = Input->FindActionInstanceData(Action);
            Test.TestTrue(Name + TEXT(" completed on release"),
                Instance && Instance->GetTriggerEvent() == ETriggerEvent::Completed);
            Test.TestFalse(Name + TEXT(" cleared on release"), Input->GetActionValue(Action).IsNonZero());
        };
        auto Button = [&](FKey ButtonKey, FVector2D Want = FVector2D(1, 0))
        {
            Key(ButtonKey, true);
            Frame(Name, Want);
            Frame(Name, Want);
            Key(ButtonKey, false);
            Released();
        };

        if (Name == TEXT("Move"))
        {
            Button(EKeys::W, FVector2D(0, 1));
            Button(EKeys::S, FVector2D(0, -1));
            Button(EKeys::A, FVector2D(-1, 0));
            Button(EKeys::D, FVector2D(1, 0));
            Key(EKeys::W, true);
            Key(EKeys::D, true);
            Frame(Name, FVector2D(1, 1));
            Key(EKeys::S, true);
            Frame(Name, FVector2D(1, 0));
            Key(EKeys::W, false);
            Key(EKeys::S, false);
            Key(EKeys::D, false);
            Released();
        }
        else if (Name == TEXT("Crouch")) Button(EKeys::C);
        else if (Name == TEXT("Approach")) Button(EKeys::E);
        else if (Name == TEXT("Cancel"))
        {
            Button(EKeys::Q);
            Button(EKeys::Escape);
        }
        else
        {
            FInputAxisProperties Properties;
            if (!Test.TestTrue(TEXT("Configured mouse sensitivity"),
                Input->GetAxisProperties(EKeys::Mouse2D, Properties) && Properties.Sensitivity > 0.f))
                return true;
            auto Mouse = [Input](float X, float Y)
            {
                Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX, IE_Axis, X, 1));
                Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseY, IE_Axis, Y, 1));
            };
            const FKey Hold = Name == TEXT("Aim") ? EKeys::RightMouseButton :
                Name == TEXT("Spin") ? EKeys::MiddleMouseButton :
                Name == TEXT("Pullback") ? EKeys::LeftMouseButton : EKeys::Invalid;
            UInputAction* Gate = Hold.IsValid() ? LoadPlayerAction(Name + TEXT("Hold")) : nullptr;
            if (Hold.IsValid())
            {
                if (!Test.TestNotNull(TEXT("Saved mouse button action"), Gate)) return true;
                Key(Hold, true);
                Mouse(0, 0);
                Frame(TEXT(""));
                Test.TestTrue(TEXT("Stationary hold is distinct from dragging"), Input->GetActionValue(Gate).Get<bool>());
            }
            Mouse(3, -5);
            Frame(Name, FVector2D(3, -5) * Properties.Sensitivity);
            Mouse(-4, 2);
            Frame(Name, FVector2D(-4, 2) * Properties.Sensitivity);
            if (Hold.IsValid()) Key(Hold, false);
            Mouse(0, 0);
            Released();
            if (Gate)
            {
                const auto* Instance = Input->FindActionInstanceData(Gate);
                Test.TestTrue(TEXT("Mouse button released"), Instance &&
                    Instance->GetTriggerEvent() == ETriggerEvent::Completed && !Input->GetActionValue(Gate).Get<bool>());
            }
            Mouse(2, 0);
            Frame(TEXT("Look"), FVector2D(2, 0) * Properties.Sensitivity);
            Mouse(0, 0);
            Frame(TEXT(""));
        }
        return true;
    }

private:
    FAutomationTestBase& Test;
    FString Name;
};
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FSnookerInputKeys, "Snooker.Interaction.INT002.Keys",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

void FSnookerInputKeys::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
    for (const TCHAR* Label : PlayerActions)
    {
        Names.Add(Label);
        Commands.Add(Label);
    }
}

bool FSnookerInputKeys::RunTest(const FString& Parameters)
{
    if (!AutomationOpenMap(TEXT("/Game/Snooker/Maps/Map_FoundationExample"), true)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FExerciseSnookerInput(*this, Parameters));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerInputAssets, "Snooker.Interaction.INT002.Assets",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerInputAssets::RunTest(const FString& Parameters)
{
    auto* Context = LoadObject<UInputMappingContext>(nullptr,
        TEXT("/Game/Snooker/Data/Input/IMC_Snooker.IMC_Snooker"));
    if (!TestNotNull(TEXT("Saved mapping context"), Context)) return false;
    TestEqual(TEXT("All key mappings"), Context->GetMappings().Num(), 15);
    auto Check = [&](const FString& Name, EInputActionValueType Type)
    {
        const UInputAction* Action = LoadPlayerAction(Name);
        if (!TestNotNull(Name, Action)) return;
        TestTrue(Name + TEXT(" value type"), Action->ValueType == Type);
        TestTrue(Name + TEXT(" referenced by the saved context"), Context->GetMappings().ContainsByPredicate(
            [Action](const FEnhancedActionKeyMapping& Mapping) { return Mapping.Action == Action; }));
    };
    for (const TCHAR* Label : {TEXT("Move"), TEXT("Look"), TEXT("Aim"), TEXT("Spin"), TEXT("Pullback")})
        Check(Label, EInputActionValueType::Axis2D);
    for (const TCHAR* Label : {TEXT("Crouch"), TEXT("Approach"), TEXT("Cancel"),
            TEXT("AimHold"), TEXT("SpinHold"), TEXT("PullbackHold")})
        Check(Label, EInputActionValueType::Boolean);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
