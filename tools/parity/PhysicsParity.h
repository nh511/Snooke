#pragma once

// COR-010 transport only. No integration, response, or presentation calculations.
#include <Snooker/Service/ISnookerPhysicsService.h>
#include <iomanip>
#include <locale>
#include <sstream>

namespace SnookerParity
{
struct Capture
{
    Snooker::PhysicsBundle Parameters;
    Snooker::PhysicsSnapshot Initial, Final;
    Snooker::ShotInput Input;
    std::vector<Snooker::PhysicsEvent> Events;
    Snooker::PhysicsFault Fault;
    std::string Result, Error;
    bool BeginAccepted = false, StepAccepted = true, IsSettled = false;
};

inline std::string Quote(const std::string& Text)
{
    std::ostringstream S;
    S << '"';
    for (unsigned char C : Text)
    {
        if (C == '"' || C == '\\') S << '\\' << char(C);
        else if (C < 32) S << "\\u00" << std::hex << std::setw(2) << std::setfill('0') << unsigned(C) << std::dec;
        else S << char(C);
    }
    S << '"';
    return S.str();
}

class Fields
{
public:
    Fields() { Stream.imbue(std::locale::classic()); Stream << std::setprecision(17); }
    template<class T> void Add(const std::string& Name, const T& Value, std::uint64_t Step=0, std::uint32_t Ball=0)
    {
        Prefix(Name, Step, Ball); Stream << Value << '}';
    }
    void Add(const std::string& Name, const std::string& Value, std::uint64_t Step=0, std::uint32_t Ball=0)
    {
        Prefix(Name, Step, Ball); Stream << Quote(Value) << '}';
    }
    void Vector(const std::string& Name, const Snooker::Vec3d& V, std::uint64_t Step, std::uint32_t Ball)
    {
        Add(Name+".x",V.X,Step,Ball); Add(Name+".y",V.Y,Step,Ball); Add(Name+".z",V.Z,Step,Ball);
    }
    void Snapshot(const std::string& Name, const Snooker::PhysicsSnapshot& S)
    {
        const auto Step=S.StepIndex;
        Add(Name+".schemaVersion",S.SchemaVersion,Step);
        Add(Name+".phase",unsigned(S.Phase),Step);
        Add(Name+".parameterVersion",S.PhysicsParameterVersion,Step);
        Add(Name+".step",S.StepIndex,Step);
        Add(Name+".time",S.SimulationTimeSeconds,Step);
        Add(Name+".fixedStep",S.FixedStepSeconds,Step);
        Add(Name+".accumulator",S.AccumulatorSeconds,Step);
        Add(Name+".eventCount",S.EventCount,Step);
        Add(Name+".ballCount",S.Balls.size(),Step);
        for (std::size_t I=0; I<S.Balls.size(); ++I)
        {
            const auto& B=S.Balls[I]; const auto N=Name+".balls["+std::to_string(I)+"]";
            const auto P=S.PocketStates.empty()?Snooker::PocketStateData{}:S.PocketStates[I];
            Add(N+".id",B.Id,Step,B.Id);
            Vector(N+".position",B.PositionMeters,Step,B.Id);
            Vector(N+".linearVelocity",B.LinearVelocityMetersPerSecond,Step,B.Id);
            Vector(N+".angularVelocity",B.AngularVelocityRadiansPerSecond,Step,B.Id);
            Add(N+".radius",B.RadiusMeters,Step,B.Id);
            Add(N+".mass",B.MassKg,Step,B.Id);
            Add(N+".material",B.MaterialProfileId,Step,B.Id);
            Add(N+".sleeping",unsigned(B.Sleeping),Step,B.Id);
            Add(N+".sleepTime",B.SleepTimeSeconds,Step,B.Id);
            Add(N+".contact.kind",unsigned(B.Contact.Kind),Step,B.Id);
            Add(N+".contact.other",B.Contact.OtherBallId,Step,B.Id);
            Vector(N+".contact.normal",B.Contact.Normal,Step,B.Id);
            Add(N+".pocket.state",unsigned(P.State),Step,B.Id);
            Add(N+".pocket.id",P.PocketId,Step,B.Id);
            Add(N+".pocket.potEmitted",unsigned(P.PotEventEmitted),Step,B.Id);
        }
        // Retain exact canonical bytes as an additional schema-completeness guard.
        Add(Name+".serialized",S.Serialize(),Step);
    }
    std::string Text() const { return Stream.str(); }
private:
    void Prefix(const std::string& Name, std::uint64_t Step, std::uint32_t Ball)
    {
        if (!First) Stream << ',';
        First=false;
        Stream << "{\"step\":" << Step << ",\"ball\":" << Ball << ",\"field\":" << Quote(Name) << ",\"value\":";
    }
    std::ostringstream Stream;
    bool First=true;
};

inline std::string Export(const Capture& C)
{
    Fields F;
    F.Add("parameters.version",C.Parameters.Version);
    F.Add("parameters.fixedStep",C.Parameters.FixedStep);
    F.Add("parameters.serialized",C.Parameters.Serialize());
    F.Snapshot("initial",C.Initial);
    const auto Step=C.Initial.StepIndex; const auto Ball=C.Input.CueBallId;
    F.Add("input.schema",std::string("legacy-unversioned-14-token-layout"),Step,Ball);
    F.Add("input.cueBallId",Ball,Step,Ball);
    F.Add("input.cueProfileId",C.Input.CueProfileId,Step,Ball);
    F.Vector("input.cueDirection",C.Input.CueDirection,Step,Ball);
    F.Vector("input.strikePoint",C.Input.StrikePointOnBall,Step,Ball);
    F.Add("input.pullback",C.Input.PullbackDistanceMeters,Step,Ball);
    F.Add("input.forwardSpeed",C.Input.ForwardSpeedMetersPerSecond,Step,Ball);
    F.Vector("input.tipOffset",C.Input.CueTipOffsetMeters,Step,Ball);
    F.Add("input.time",C.Input.InputTimeSeconds,Step,Ball);
    F.Add("input.serialized",C.Input.Serialize(),Step,Ball);
    F.Add("beginAccepted",unsigned(C.BeginAccepted),Step,Ball);
    F.Add("stepAccepted",unsigned(C.StepAccepted),C.Final.StepIndex);
    F.Add("eventCount",C.Events.size(),C.Final.StepIndex);
    for (std::size_t I=0; I<C.Events.size(); ++I)
    {
        const auto& E=C.Events[I]; const auto N="events["+std::to_string(I)+"]";
        F.Add(N+".sequence",E.Sequence,E.Step,E.Ball);
        F.Add(N+".step",E.Step,E.Step,E.Ball);
        F.Add(N+".time",E.Time,E.Step,E.Ball);
        F.Add(N+".kind",unsigned(E.Kind),E.Step,E.Ball);
        F.Add(N+".ball",E.Ball,E.Step,E.Ball);
        F.Add(N+".other",E.Other,E.Step,E.Ball);
        F.Vector(N+".point",E.Point,E.Step,E.Ball);
        F.Vector(N+".normal",E.Normal,E.Step,E.Ball);
        F.Add(N+".normalRelativeSpeed",E.NormalRelativeSpeed,E.Step,E.Ball);
        F.Add(N+".impulse",E.Impulse,E.Step,E.Ball);
    }
    F.Snapshot("final",C.Final);
    F.Add("result",C.Result,C.Final.StepIndex);
    F.Add("isSettled",unsigned(C.IsSettled),C.Final.StepIndex);
    F.Add("error",C.Error,C.Final.StepIndex);
    F.Add("fault.code",unsigned(C.Fault.Code),C.Fault.Step,C.Fault.Ball);
    if (C.Fault.Code!=Snooker::PhysicsFaultCode::None)
    {
        F.Add("fault.step",C.Fault.Step,C.Fault.Step,C.Fault.Ball);
        F.Add("fault.time",C.Fault.Time,C.Fault.Step,C.Fault.Ball);
        F.Add("fault.ball",C.Fault.Ball,C.Fault.Step,C.Fault.Ball);
        F.Add("fault.message",C.Fault.Message,C.Fault.Step,C.Fault.Ball);
        F.Snapshot("fault.snapshot",C.Fault.Snapshot);
        F.Add("fault.candidateDiagnostic",C.Fault.CandidateDiagnostic,C.Fault.Step,C.Fault.Ball);
        F.Add("fault.replayConfig",C.Fault.ReplayConfig,C.Fault.Step,C.Fault.Ball);
    }
    return "{\"schema\":\"snooker-parity-v1\",\"tolerance\":0,\"fields\":["+F.Text()+"]}\n";
}
}
