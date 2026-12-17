#include "SnookerPlayerStateMachine.h"

#include "SnookerUELog.h"

namespace
{
using EState = ESnookerPlayerState;
using EAction = ESnookerPlayerAction;
using EAdjust = ESnookerAdjustment;
using EControl = ESnookerControl;
using EAid = ESnookerAid;

struct FPlayerStateDefinition
{
    const char* Name;
    FSnookerPlayerPermissions Permissions;
};

constexpr FPlayerStateDefinition PlayerStates[] = {
    {"FreeWalk",       {EAdjust::Move | EAdjust::Look | EAdjust::Stance,
        EControl::Player, EControl::Locked, EControl::Player, EAid::None, false}},
    {"Observe",        {EAdjust::Move | EAdjust::Look | EAdjust::Stance,
        EControl::Player, EControl::Locked, EControl::Player, EAid::Focus, false}},
    {"Approach",       {EAdjust::Stance | EAdjust::Look,
        EControl::Automatic, EControl::Automatic, EControl::Player, EAid::Stance, false}},
    {"Aiming",         {EAdjust::Aim | EAdjust::Look | EAdjust::Stance,
        EControl::Player, EControl::Player, EControl::Player, EAid::Aim, false}},
    {"SpinSelect",     {EAdjust::Spin,
        EControl::Locked, EControl::Player, EControl::Locked, EAid::Spin, false}},
    {"PracticeStroke", {EAdjust::Stroke | EAdjust::Aim | EAdjust::Spin | EAdjust::Stance,
        EControl::Player, EControl::Player, EControl::Locked, EAid::Stroke, false}},
    {"CommitShot",     {EAdjust::None,
        EControl::Locked, EControl::Automatic, EControl::Automatic, EAid::None, true}},
    {"Simulating",     {EAdjust::None,
        EControl::Locked, EControl::Locked, EControl::Automatic, EAid::None, false}},
    {"ShotReview",     {EAdjust::Look,
        EControl::Locked, EControl::Locked, EControl::Player, EAid::Result, false}},
};
static_assert(UE_ARRAY_COUNT(PlayerStates) == static_cast<uint8>(EState::ShotReview) + 1);

struct FPlayerActionEdge
{
    EState From;
    EAction Action;
    EState To;
};

constexpr FPlayerActionEdge PlayerEdges[] = {
    {EState::FreeWalk,       EAction::Observe,       EState::Observe},
    {EState::Observe,        EAction::Approach,      EState::Approach},
    {EState::Approach,       EAction::ConfirmStance, EState::Aiming},
    {EState::Aiming,         EAction::SelectSpin,    EState::SpinSelect},
    {EState::SpinSelect,     EAction::BeginPractice, EState::PracticeStroke},
    {EState::PracticeStroke, EAction::ReleaseShot,   EState::CommitShot},
    {EState::ShotReview,     EAction::DismissReview, EState::FreeWalk},
    {EState::Observe,        EAction::Cancel,        EState::FreeWalk},
    {EState::Approach,       EAction::Cancel,        EState::Observe},
    {EState::Aiming,         EAction::Cancel,        EState::Approach},
    {EState::SpinSelect,     EAction::Cancel,        EState::Aiming},
    {EState::PracticeStroke, EAction::Cancel,        EState::SpinSelect},
};

// There are no legal self-transitions. A missing edge leaves the state unchanged.
EState ResolveAction(EState From, EAction Action)
{
    for (const auto& Edge : PlayerEdges)
        if (Edge.From == From && Edge.Action == Action)
            return Edge.To;
    return From;
}
}

const FSnookerPlayerPermissions& FSnookerPlayerStateMachine::GetPermissions() const
{
    return PlayerStates[static_cast<uint8>(State)].Permissions;
}

bool FSnookerPlayerStateMachine::CanAct(ESnookerPlayerAction Action) const
{
    return ResolveAction(State, Action) != State;
}

bool FSnookerPlayerStateMachine::TryAction(ESnookerPlayerAction Action, uint64 ShotId)
{
    static constexpr const char* Names[] = {
        "Observe", "Approach", "ConfirmStance", "SelectSpin", "BeginPractice", "ReleaseShot", "DismissReview", "Cancel"
    };
    static_assert(UE_ARRAY_COUNT(Names) == static_cast<uint8>(EAction::Cancel) + 1);
    const uint8 Index = static_cast<uint8>(Action);
    return Apply(ResolveAction(State, Action), Index < UE_ARRAY_COUNT(Names) ? Names[Index] : "InvalidAction", ShotId);
}

bool FSnookerPlayerStateMachine::NotifyShotAccepted(uint64 ShotId)
{
    return Apply(State == EState::CommitShot && !ShotToken.IsValid() ? EState::Simulating : State, "ShotAccepted", ShotId);
}

bool FSnookerPlayerStateMachine::NotifyBallsStopped(uint64 ShotId)
{
    return Apply(State == EState::Simulating && !ShotToken.IsValid() ? EState::ShotReview : State, "BallsStopped", ShotId);
}

bool FSnookerPlayerStateMachine::Apply(ESnookerPlayerState Target, const char* Event, uint64 ShotId)
{
    const EState From = State;
    const bool bAccepted = From != Target;
    State = Target;
    const std::string Message = std::string("PlayerState ") + (bAccepted ? "accepted" : "rejected")
        + " from=" + PlayerStates[static_cast<uint8>(From)].Name + " event=" + Event
        + " to=" + PlayerStates[static_cast<uint8>(State)].Name;
    SnookerUE::MakeLogger().Write(Snooker::LogCategory::Interaction, Snooker::LogLevel::Info, ShotId, Message);
    return bAccepted;
}
