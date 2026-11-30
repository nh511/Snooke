#include "SnookerUEDebug.h"

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "String/LexFromString.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include <Snooker/Math/SnookerUnits.h>
#include <Snooker/Service/ISnookerPhysicsService.h>

namespace
{
bool ReadFile(const FString& Filename, FString& Text, FString& Error)
{
    const int64 Bytes = IFileManager::Get().FileSize(*Filename);
    if (Bytes < 0 || Bytes > 64 * 1024 * 1024 || !FFileHelper::LoadFileToString(Text, *Filename))
    {
        Error = TEXT("Missing, unreadable or over 64 MiB: ") + Filename;
        return false;
    }
    return true;
}

bool ReadJson(const FString& Filename, TSharedPtr<FJsonObject>& Object, FString& Error)
{
    FString Text;
    if (!ReadFile(Filename, Text, Error)) return false;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Object) || !Object.IsValid())
    {
        Error = TEXT("Invalid JSON: ") + Filename;
        return false;
    }
    return true;
}

bool VectorField(const FJsonObject& Object, const TCHAR* Name, FVector& Output, bool bPosition)
{
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    if (!Object.TryGetArrayField(Name, Values) || Values->Num() != 3) return false;
    double X, Y, Z;
    if (!(*Values)[0]->TryGetNumber(X) || !(*Values)[1]->TryGetNumber(Y) || !(*Values)[2]->TryGetNumber(Z) ||
        !FMath::IsFinite(X) || !FMath::IsFinite(Y) || !FMath::IsFinite(Z)) return false;
    const auto Mapped = bPosition ? Snooker::CorePositionToUECentimeters({X, Y, Z}) : Snooker::CoreDirectionToUE({X, Y, Z});
    Output = FVector(Mapped.X, Mapped.Y, Mapped.Z);
    return true;
}

bool Fail(FString& Error, const TCHAR* Message) { Error = Message; return false; }
}
#endif

bool SnookerUE::LoadDebugExportDirectory(const FString& Directory, FDebugFrame& Frame,
    Snooker::DebugOptions& Options, FString& Error)
{
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
    // Parse transactionally: never replace a previously displayed frame/options with partial files.
    FDebugFrame Candidate;
    Snooker::DebugOptions CandidateOptions;
    TSharedPtr<FJsonObject> Debug, Viewer;
    if (!ReadJson(FPaths::Combine(Directory, TEXT("debug.json")), Debug, Error) ||
        !ReadJson(FPaths::Combine(Directory, TEXT("viewer.json")), Viewer, Error)) return false;
    FString Schema, Serialized;
    uint32 Mask = 0;
    const TArray<TSharedPtr<FJsonValue>>* Enabled = nullptr;
    if (!Debug->TryGetStringField(TEXT("schema"), Schema) || Schema != TEXT("snooker-debug-v1") ||
        !Debug->TryGetNumberField(TEXT("mask"), Mask) ||
        !Debug->TryGetArrayField(TEXT("enabled"), Enabled) ||
        !Debug->TryGetStringField(TEXT("serialized"), Serialized))
        return Fail(Error, TEXT("Invalid snooker-debug-v1 metadata"));
    FString Names;
    for (const auto& Value : *Enabled)
    {
        FString Name;
        if (!Value->TryGetString(Name)) return Fail(Error, TEXT("Invalid debug enabled list"));
        if (!Names.IsEmpty()) Names += TEXT(",");
        Names += Name;
    }
    std::string CoreError;
    if (!Snooker::DebugOptions::Parse(TCHAR_TO_UTF8(*(Names.IsEmpty() ? FString(TEXT("none")) : Names)), CandidateOptions, &CoreError) ||
        CandidateOptions.Mask != Mask || Serialized != UTF8_TO_TCHAR(CandidateOptions.Serialize().c_str()))
        return Fail(Error, TEXT("debug.json does not match the core DebugOptions protocol"));
    const TSharedPtr<FJsonObject>* Final = nullptr;
    const TArray<TSharedPtr<FJsonValue>>* Balls = nullptr;
    const TArray<TSharedPtr<FJsonValue>>* Events = nullptr;
    if (!Viewer->TryGetStringField(TEXT("schema"), Schema) || Schema != TEXT("snooker-result-v1") ||
        !Viewer->TryGetObjectField(TEXT("final"), Final) ||
        !(*Final)->TryGetNumberField(TEXT("step"), Candidate.PhysicsStep) ||
        !(*Final)->TryGetArrayField(TEXT("balls"), Balls) || Balls->IsEmpty() || Balls->Num() > 128 ||
        !Viewer->TryGetArrayField(TEXT("events"), Events) || Events->Num() > 100000)
        return Fail(Error, TEXT("Invalid snooker-result-v1 final frame or events"));
    for (const auto& Value : *Balls)
    {
        const TSharedPtr<FJsonObject>* Ball = nullptr;
        FDebugSleepingMarker Marker;
        double Radius;
        if (!Value->TryGetObject(Ball) || !VectorField(**Ball, TEXT("position"), Marker.Position, true) ||
            !(*Ball)->TryGetNumberField(TEXT("radius"), Radius) || !FMath::IsFinite(Radius) || Radius <= 0 || Radius > 1 ||
            !(*Ball)->TryGetBoolField(TEXT("sleeping"), Marker.bSleeping))
            return Fail(Error, TEXT("Invalid final ball diagnostic"));
        Marker.Radius = static_cast<float>(Snooker::MetersToCentimeters(Radius));
        Candidate.Sleeping.Add(Marker);
    }
    for (const auto& Value : *Events)
    {
        const TSharedPtr<FJsonObject>* Event = nullptr;
        uint32 Kind;
        if (!Value->TryGetObject(Event) || !(*Event)->TryGetNumberField(TEXT("kind"), Kind))
            return Fail(Error, TEXT("Invalid event diagnostic"));
        const auto EventKind = static_cast<Snooker::PhysicsEventKind>(Kind);
        if (EventKind != Snooker::PhysicsEventKind::BallBall && EventKind != Snooker::PhysicsEventKind::Cushion &&
            EventKind != Snooker::PhysicsEventKind::Jaw && EventKind != Snooker::PhysicsEventKind::PocketContact) continue;
        FDebugContact Contact;
        if (!VectorField(**Event, TEXT("point"), Contact.Point, true) || !VectorField(**Event, TEXT("normal"), Contact.Normal, false) ||
            !Contact.Normal.Normalize()) return Fail(Error, TEXT("Invalid contact diagnostic"));
        Candidate.Contacts.Add(Contact);
    }
    FString Csv;
    if (!ReadFile(FPaths::Combine(Directory, TEXT("trajectory.csv")), Csv, Error)) return false;
    TArray<FString> Rows;
    Csv.ParseIntoArrayLines(Rows, false);
    const FString Header = TEXT("step,time_s,id,x_m,y_m,z_m,vx_mps,vy_mps,vz_mps,wx_radps,wy_radps,wz_radps,sleeping,pocket_state,pocket_id,pot_emitted,event_count");
    if (Rows.Num() < 2 || Rows.Num() > 500000 || Rows[0] != Header)
        return Fail(Error, TEXT("Invalid or excessive trajectory.csv rows"));
    TMap<uint32, FVector> Previous;
    uint64 LastStep = 0;
    for (int32 Index = 1; Index < Rows.Num(); ++Index)
    {
        if (Rows[Index].IsEmpty()) continue;
        TArray<FString> Fields;
        Rows[Index].ParseIntoArray(Fields, TEXT(","), false);
        uint64 Step;
        uint32 BallId;
        double X, Y, Z;
        if (Fields.Num() != 17 || !LexTryParseString(Step, *Fields[0]) || Step < LastStep ||
            !LexTryParseString(BallId, *Fields[2]) || !LexTryParseString(X, *Fields[3]) ||
            !LexTryParseString(Y, *Fields[4]) || !LexTryParseString(Z, *Fields[5]) ||
            !FMath::IsFinite(X) || !FMath::IsFinite(Y) || !FMath::IsFinite(Z))
            return Fail(Error, TEXT("Invalid trajectory sample"));
        const auto Position = Snooker::CorePositionToUECentimeters({X, Y, Z});
        const FVector Current(Position.X, Position.Y, Position.Z);
        if (const auto* Prior = Previous.Find(BallId))
            if (!Prior->Equals(Current, 1.e-8)) Candidate.Trajectory.Add({*Prior, Current});
        Previous.Add(BallId, Current);
        LastStep = Step;
        if (Candidate.Trajectory.Num() > 100000) return Fail(Error, TEXT("Too many trajectory diagnostic segments"));
    }
    if (LastStep != Candidate.PhysicsStep || Previous.Num() != Candidate.Sleeping.Num())
        return Fail(Error, TEXT("Trajectory and final diagnostic frame disagree"));
    Frame = MoveTemp(Candidate);
    Options = CandidateOptions;
    Error.Reset();
    return true;
#else
    Error = TEXT("Snooker diagnostics are disabled in Shipping/Test");
    return false;
#endif
}
