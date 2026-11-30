#include "SnookerUEDebug.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
#include "Components/LineBatchComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "SnookerUELog.h"

namespace
{
using Snooker::DebugFlag;
const DebugFlag Flags[] = {DebugFlag::Trajectory, DebugFlag::CollisionPoints, DebugFlag::ContactNormals,
    DebugFlag::SleepingState, DebugFlag::PhysicsStepCount};
const TCHAR* VariableNames[] = {TEXT("Snooker.Debug.Trajectory"), TEXT("Snooker.Debug.CollisionPoints"),
    TEXT("Snooker.Debug.ContactNormals"), TEXT("Snooker.Debug.Sleeping"), TEXT("Snooker.Debug.PhysicsSteps")};
IConsoleVariable* OptionsVariable = nullptr;
IConsoleVariable* Overrides[5] = {};
IConsoleCommand* LoadCommand = nullptr;
IConsoleCommand* ClearCommand = nullptr;
IConsoleCommand* ReloadCommand = nullptr;
Snooker::DebugOptions BaseOptions;
int32 AcceptedOverrides[5] = {-1, -1, -1, -1, -1};
bool bChangingVariables = false;
struct FDrawing
{
    SnookerUE::FDebugFrame Frame;
    TStrongObjectPtr<ULineBatchComponent> Lines;
    TStrongObjectPtr<UTextRenderComponent> StepText;
};
TMap<TWeakObjectPtr<UWorld>, FDrawing> Drawings;
FDelegateHandle WorldCleanupHandle;

FString OptionText(const Snooker::DebugOptions& Options)
{
    return Options.IsEmpty() ? TEXT("none") : UTF8_TO_TCHAR(Options.Names().c_str());
}

bool ParseOptions(const FString& Text, Snooker::DebugOptions& Output, FString& Error)
{
    std::string CoreError;
    if (!Snooker::DebugOptions::Parse(TCHAR_TO_UTF8(*Text), Output, &CoreError))
    {
        Error = UTF8_TO_TCHAR(CoreError.c_str());
        return false;
    }
    return true;
}

void Render(UWorld* World, FDrawing& Drawing)
{
    if (!World || !World->Scene) return;
    auto* Lines = Drawing.Lines.Get();
    if (!Lines)
    {
        Lines = NewObject<ULineBatchComponent>(World, NAME_None, RF_Transient);
        Lines->SetComponentTickEnabled(false);
        Lines->RegisterComponentWithWorld(World);
        Drawing.Lines.Reset(Lines);
    }
    auto* Text = Drawing.StepText.Get();
    if (!Text)
    {
        Text = NewObject<UTextRenderComponent>(World, NAME_None, RF_Transient);
        Text->SetTextRenderColor(FColor::White);
        Text->SetWorldSize(5.0f);
        Text->SetHorizontalAlignment(EHTA_Left);
        // Diagnostics must remain visible in an unlit world and in scene captures.
        // UTextRenderComponent's default opaque text material is DefaultLit.
        if (auto* Material = LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Engine/EngineMaterials/UnlitText.UnlitText")))
            Text->SetTextMaterial(Material);
        else
            UE_LOG(LogSnookerValidation, Error, TEXT("Missing engine UnlitText material for Snooker debug step label"));
        Text->RegisterComponentWithWorld(World);
        Drawing.StepText.Reset(Text);
    }
    // This component belongs solely to Snooker diagnostics; never flush another system's primitives.
    Lines->Flush();
    Text->SetText(FText::GetEmpty());
    Text->SetVisibility(false);
    const auto Options = SnookerUE::GetDebugOptions();
    if (Options.Enabled(DebugFlag::Trajectory))
        for (const auto& Segment : Drawing.Frame.Trajectory)
            Lines->DrawLine(Segment.Start, Segment.End, FLinearColor(0, 1, 1), 0, 1.0f, -1.0f);
    if (Options.Enabled(DebugFlag::CollisionPoints))
        for (const auto& Contact : Drawing.Frame.Contacts)
        {
            Lines->DrawPoint(Contact.Point, FLinearColor::Red, 9.0f, 0, -1.0f);
            // World-space centimeters keep the contact marker visible in orthographic views too.
            for (const FVector Axis : {FVector(0.75, 0, 0), FVector(0, 0.75, 0), FVector(0, 0, 0.75)})
                Lines->DrawLine(Contact.Point - Axis, Contact.Point + Axis, FLinearColor::Red, 0, 1.5f, -1.0f);
        }
    if (Options.Enabled(DebugFlag::ContactNormals))
        for (const auto& Contact : Drawing.Frame.Contacts)
            Lines->DrawDirectionalArrow(Contact.Point, Contact.Point + Contact.Normal * 15.0,
                3.0f, FLinearColor::Yellow, -1.0f, 0, 1.5f);
    if (Options.Enabled(DebugFlag::SleepingState))
        for (const auto& Marker : Drawing.Frame.Sleeping)
            Lines->DrawSphere(Marker.Position, Marker.Radius, 12,
                Marker.bSleeping ? FLinearColor::Green : FLinearColor(1.0f, 0.25f, 0.0f), -1.0f, 0, 1.0f);
    if (Options.Enabled(DebugFlag::PhysicsStepCount))
    {
        Text->SetWorldLocation(Drawing.Frame.StepLabelPosition);
        Text->SetText(FText::FromString(FString::Printf(TEXT("Physics step: %llu"), Drawing.Frame.PhysicsStep)));
        Text->SetVisibility(true);
    }
}

void Redraw()
{
    for (auto Iterator = Drawings.CreateIterator(); Iterator; ++Iterator)
    {
        if (auto* World = Iterator.Key().Get()) Render(World, Iterator.Value());
        else Iterator.RemoveCurrent();
    }
}

void SetBase(const Snooker::DebugOptions& Options)
{
    TGuardValue<bool> Guard(bChangingVariables, true);
    BaseOptions = Options;
    if (OptionsVariable) OptionsVariable->Set(*OptionText(Options), ECVF_SetByConsole);
    for (int32 Index = 0; Index < 5; ++Index)
    {
        AcceptedOverrides[Index] = -1;
        if (Overrides[Index]) Overrides[Index]->Set(-1, ECVF_SetByConsole);
    }
}

void OnOptionsChanged(IConsoleVariable* Variable)
{
    if (bChangingVariables) return;
    Snooker::DebugOptions Candidate;
    FString Error;
    if (!ParseOptions(Variable->GetString(), Candidate, Error))
    {
        TGuardValue<bool> Guard(bChangingVariables, true);
        Variable->Set(*OptionText(BaseOptions), ECVF_SetByConsole);
        UE_LOG(LogSnookerValidation, Display, TEXT("Rejected Snooker.Debug.Options: %s"), *Error);
        return;
    }
    SetBase(Candidate);
    Redraw();
}

void OnOverrideChanged(IConsoleVariable* Variable)
{
    if (bChangingVariables) return;
    for (int32 Index = 0; Index < 5; ++Index)
    {
        if (Overrides[Index] != Variable) continue;
        const int32 Value = Variable->GetInt();
        if (Value < -1 || Value > 1)
        {
            TGuardValue<bool> Guard(bChangingVariables, true);
            Variable->Set(AcceptedOverrides[Index], ECVF_SetByConsole);
            UE_LOG(LogSnookerValidation, Display, TEXT("Rejected %s: expected -1, 0 or 1"), VariableNames[Index]);
            return;
        }
        AcceptedOverrides[Index] = Value;
        Redraw();
        return;
    }
}

void LoadExport(const TArray<FString>& Args, UWorld* World)
{
    if (Args.Num() != 1 || !World)
    {
        UE_LOG(LogSnookerValidation, Display, TEXT("Usage: Snooker.Debug.LoadExport <snooker_simulate-output-directory>"));
        return;
    }
    SnookerUE::FDebugFrame Frame;
    Snooker::DebugOptions Options;
    FString Error;
    if (!SnookerUE::LoadDebugExportDirectory(Args[0], Frame, Options, Error))
    {
        UE_LOG(LogSnookerValidation, Display, TEXT("Cannot load Snooker diagnostics: %s"), *Error);
        return;
    }
    SetBase(Options);
    SnookerUE::DrawDebugFrame(World, Frame);
    Redraw();
    UE_LOG(LogSnookerValidation, Display, TEXT("Loaded read-only core diagnostics: %d trajectory segments, %d contacts, %d balls, step=%llu"),
        Frame.Trajectory.Num(), Frame.Contacts.Num(), Frame.Sleeping.Num(), Frame.PhysicsStep);
}

void ClearWorld(UWorld* World) { SnookerUE::ClearDebugDrawing(World); }
void OnWorldCleanup(UWorld* World, bool bSessionEnded, bool bCleanupResources) { SnookerUE::ClearDebugDrawing(World); }
void Reload()
{
    FString Error;
    if (!SnookerUE::LoadDebugConfiguration(SnookerUE::DebugConfigurationFilename(), FCommandLine::Get(), Error))
        UE_LOG(LogSnookerValidation, Display, TEXT("Cannot reload Snooker debug configuration: %s"), *Error);
}
}
#endif

bool SnookerUE::IsDebugAvailable()
{
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
    return true;
#else
    return false;
#endif
}

FString SnookerUE::DebugConfigurationFilename()
{
    return FPaths::Combine(FPaths::ProjectConfigDir(), TEXT("DefaultSnookerDebug.ini"));
}

Snooker::DebugOptions SnookerUE::GetDebugOptions()
{
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
    auto Options = BaseOptions;
    for (int32 Index = 0; Index < 5; ++Index)
        if (AcceptedOverrides[Index] != -1) Options.Set(Flags[Index], AcceptedOverrides[Index] == 1);
    return Options;
#else
    return {};
#endif
}

bool SnookerUE::LoadDebugConfiguration(const FString& Filename, const TCHAR* CommandLine, FString& Error)
{
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
    FConfigFile File;
    File.Read(Filename);
    FString Value;
    if (!File.GetString(TEXT("Snooker.Debug"), TEXT("Options"), Value))
    {
        Error = TEXT("Missing [Snooker.Debug] Options in ") + Filename;
        return false;
    }
    Snooker::DebugOptions Candidate;
    if (!ParseOptions(Value, Candidate, Error)) return false;
    const TCHAR* Cursor = CommandLine ? CommandLine : TEXT("");
    FString Token;
    while (FParse::Token(Cursor, Token, false))
        if (Token.StartsWith(TEXT("--debug=")))
            if (!ParseOptions(Token.Mid(8), Candidate, Error)) return false;
    SetBase(Candidate);
    Redraw();
    Error.Reset();
    return true;
#else
    Error = TEXT("Snooker diagnostics are disabled in Shipping/Test");
    return false;
#endif
}

void SnookerUE::StartupDebug()
{
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
    if (OptionsVariable) return;
    FString Error;
    if (!LoadDebugConfiguration(DebugConfigurationFilename(), FCommandLine::Get(), Error))
        UE_LOG(LogSnookerValidation, Display, TEXT("Snooker diagnostics default to none: %s"), *Error);
    auto& Console = IConsoleManager::Get();
    WorldCleanupHandle = FWorldDelegates::OnWorldCleanup.AddStatic(&OnWorldCleanup);
    OptionsVariable = Console.RegisterConsoleVariable(TEXT("Snooker.Debug.Options"), *OptionText(BaseOptions),
        TEXT("Core --debug= protocol: trajectory,collision-points,contact-normals,sleeping,physics-steps,all,none. Resets category overrides."), ECVF_Default);
    OptionsVariable->SetOnChangedCallback(FConsoleVariableDelegate::CreateStatic(&OnOptionsChanged));
    for (int32 Index = 0; Index < 5; ++Index)
    {
        Overrides[Index] = Console.RegisterConsoleVariable(VariableNames[Index], -1,
            TEXT("-1 inherits Snooker.Debug.Options; 0 disables; 1 enables. Development diagnostics only."), ECVF_Default);
        Overrides[Index]->SetOnChangedCallback(FConsoleVariableDelegate::CreateStatic(&OnOverrideChanged));
    }
    LoadCommand = Console.RegisterConsoleCommand(TEXT("Snooker.Debug.LoadExport"),
        TEXT("Read-only display of a snooker_simulate directory. Loads its debug.json options; no simulation/state mutation."),
        FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&LoadExport), ECVF_Default);
    ClearCommand = Console.RegisterConsoleCommand(TEXT("Snooker.Debug.Clear"), TEXT("Remove only Snooker diagnostic display objects."),
        FConsoleCommandWithWorldDelegate::CreateStatic(&ClearWorld), ECVF_Default);
    ReloadCommand = Console.RegisterConsoleCommand(TEXT("Snooker.Debug.Reload"), TEXT("Reload DefaultSnookerDebug.ini and startup --debug= arguments."),
        FConsoleCommandDelegate::CreateStatic(&Reload), ECVF_Default);
    UE_LOG(LogSnookerValidation, Display, TEXT("Snooker debug options mask=%u names=%s config=%s"),
        BaseOptions.Mask, *OptionText(BaseOptions), *DebugConfigurationFilename());
#endif
}

void SnookerUE::ShutdownDebug()
{
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
    for (auto& Pair : Drawings)
    {
        if (auto* Component = Pair.Value.Lines.Get()) Component->DestroyComponent();
        if (auto* Component = Pair.Value.StepText.Get()) Component->DestroyComponent();
    }
    Drawings.Empty();
    FWorldDelegates::OnWorldCleanup.Remove(WorldCleanupHandle);
    auto& Console = IConsoleManager::Get();
    for (auto** Command : {&LoadCommand, &ClearCommand, &ReloadCommand})
        if (*Command) { Console.UnregisterConsoleObject(*Command); *Command = nullptr; }
    if (OptionsVariable) { Console.UnregisterConsoleObject(OptionsVariable); OptionsVariable = nullptr; }
    for (auto*& Variable : Overrides)
        if (Variable) { Console.UnregisterConsoleObject(Variable); Variable = nullptr; }
    BaseOptions = {};
#endif
}

void SnookerUE::DrawDebugFrame(UWorld* World, const FDebugFrame& Frame)
{
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
    if (!World) return;
    auto& Drawing = Drawings.FindOrAdd(World);
    Drawing.Frame = Frame;
    Render(World, Drawing);
#endif
}

void SnookerUE::ClearDebugDrawing(UWorld* World)
{
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
    if (auto* Drawing = Drawings.Find(World))
    {
        if (auto* Component = Drawing->Lines.Get()) Component->DestroyComponent();
        if (auto* Component = Drawing->StepText.Get()) Component->DestroyComponent();
        Drawings.Remove(World);
    }
#endif
}

const ULineBatchComponent* SnookerUE::GetDebugLineBatch(UWorld* World)
{
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
    if (const auto* Drawing = Drawings.Find(World)) return Drawing->Lines.Get();
#endif
    return nullptr;
}

const UTextRenderComponent* SnookerUE::GetDebugStepText(UWorld* World)
{
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
    if (const auto* Drawing = Drawings.Find(World)) return Drawing->StepText.Get();
#endif
    return nullptr;
}
