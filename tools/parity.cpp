#include "parity/PhysicsParity.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

namespace
{
std::string Read(const std::filesystem::path& Path)
{
    std::ifstream File(Path,std::ios::binary);
    if (!File) throw std::runtime_error("cannot read "+Path.string());
    return {std::istreambuf_iterator<char>(File),{}};
}
void Write(const std::filesystem::path& Path,const std::string& Text)
{
    std::ofstream File(Path,std::ios::binary);
    if (!File || !(File<<Text)) throw std::runtime_error("cannot write "+Path.string());
}
SnookerParity::Capture Load(const std::filesystem::path& Directory)
{
    SnookerParity::Capture C; std::string Error;
    if (!Snooker::PhysicsBundle::Deserialize(Read(Directory/"parameters.bundle"),C.Parameters,&Error) ||
        !Snooker::PhysicsSnapshot::Deserialize(Read(Directory/"initial.snapshot"),C.Initial,&Error) ||
        !Snooker::ShotInput::Deserialize(Read(Directory/"shot.input"),C.Input,&Error))
        throw std::runtime_error(Error);
    return C;
}
void Run(SnookerParity::Capture& C)
{
    auto Service=Snooker::CreatePhysicsService(C.Parameters,&C.Error);
    if (!Service) throw std::runtime_error("service unavailable: "+C.Error);
    C.BeginAccepted=Service->BeginShot(C.Initial,C.Input,&C.Error);
    if (!C.BeginAccepted) C.Result="Rejected";
    else
    {
        Snooker::PhysicsRunState State=Snooker::PhysicsRunState::Running;
        for (unsigned Frame=0; Frame<100000 && State==Snooker::PhysicsRunState::Running; ++Frame)
        {
            C.StepAccepted=Service->Step(C.Parameters.FixedStep,State,&C.Error);
            if (!C.StepAccepted) throw std::runtime_error("step rejected: "+C.Error);
        }
        if (State==Snooker::PhysicsRunState::Running) throw std::runtime_error("parity frame budget exhausted");
        C.Result=State==Snooker::PhysicsRunState::Settled?"Settled":"Faulted";
    }
    C.Final=Service->SaveSnapshot(); C.Events=Service->GetEvents();
    C.Fault=Service->GetFault(); C.IsSettled=Service->IsSettled();
}
void Prepare(const char* BundlePath,const std::filesystem::path& Root,const std::string& Scene)
{
    if (std::filesystem::exists(Root) && !std::filesystem::is_empty(Root)) throw std::runtime_error("prepare directory must be empty");
    const std::vector<std::string> Scenes=Scene=="all"
        ? std::vector<std::string>{"single-ball","multi-ball","pocket-pot","timeout"}
        : std::vector<std::string>{Scene};
    Snooker::PhysicsBundle Bundle; std::string Error;
    if (!Snooker::PhysicsBundle::Deserialize(Read(BundlePath),Bundle,&Error)) throw std::runtime_error(Error);
    const auto Ball=[](unsigned Id,double X,double Y) {
        Snooker::BallState B; B.Id=Id; B.PositionMeters={X,Y,B.RadiusMeters}; return B;
    };
    for (const auto& Name:Scenes)
    {
        SnookerParity::Capture C; C.Parameters=Bundle;
        std::vector<Snooker::BallState> Balls={Ball(1,-0.8,0)};
        C.Input.CueBallId=1; C.Input.ForwardSpeedMetersPerSecond=0.25;
        if (Name=="multi-ball")
        {
            Balls={Ball(1,-0.8,0),Ball(2,-0.3,0),Ball(3,0.2,0)};
            C.Input.ForwardSpeedMetersPerSecond=2.5;
        }
        else if (Name=="pocket-pot")
        {
            Balls={Ball(1,0,-0.6),Ball(2,0,-0.78)};
            C.Input.CueDirection={0,-1,0}; C.Input.ForwardSpeedMetersPerSecond=1;
        }
        else if (Name=="timeout")
        {
            C.Parameters.Version+="-cor010-timeout";
            C.Parameters.Safety.MaxSimulationTimeSeconds=0.01;
        }
        else if (Name!="single-ball") throw std::runtime_error("unsupported parity scene: "+Name);
        Snooker::PhysicsClock Clock;
        C.Initial=Snooker::PhysicsSnapshot::Capture(Clock,Balls,C.Parameters.Version,Snooker::ESnapshotPhase::BeforeShot);
        C.Initial.FixedStepSeconds=C.Parameters.FixedStep;
        const auto Directory=Root/Name; std::filesystem::create_directories(Directory);
        Write(Directory/"parameters.bundle",C.Parameters.Serialize());
        Write(Directory/"initial.snapshot",C.Initial.Serialize());
        Write(Directory/"shot.input",C.Input.Serialize());
        // Load the exact serialized files used by UE before running the reference.
        C=Load(Directory); Run(C); Write(Directory/"reference.json",SnookerParity::Export(C));
        if (Name=="timeout")
        {
            if (C.Result!="Faulted" || C.Fault.Code!=Snooker::PhysicsFaultCode::Timeout || C.IsSettled)
                throw std::runtime_error("timeout reference did not latch the expected independent fault");
        }
        else if (C.Result!="Settled" || !C.IsSettled || C.Events.empty()) throw std::runtime_error(Name+" reference did not settle");
        bool Hit=false, Rail=false, Pot=false;
        for (const auto& E:C.Events)
        {
            Hit=Hit || E.Kind==Snooker::PhysicsEventKind::BallBall;
            Rail=Rail || E.Kind==Snooker::PhysicsEventKind::Cushion;
            Pot=Pot || E.Kind==Snooker::PhysicsEventKind::Potted;
        }
        if (Name=="multi-ball" && (!Hit || !Rail)) throw std::runtime_error("multi-ball reference lacks actual ball and cushion contacts");
        if (Name=="pocket-pot" && (!Hit || !Pot)) throw std::runtime_error("pocket-pot reference lacks actual object-ball collision and pot");
        std::cout<<"PASS "<<Name<<" result="<<C.Result<<" step="<<C.Final.StepIndex<<" events="<<C.Events.size()<<'\n';
    }
}
}
int main(int Argc,char** Argv)
{
    try
    {
        if (Argc>=2 && std::string(Argv[1])=="prepare" && Argc==5)
            Prepare(Argv[2],Argv[3],Argv[4]);
        else if (Argc>=2 && std::string(Argv[1])=="run" && Argc==4)
        {
            auto C=Load(Argv[2]); Run(C); Write(Argv[3],SnookerParity::Export(C));
            std::cout<<"PASS result="<<C.Result<<" step="<<C.Final.StepIndex<<" events="<<C.Events.size()<<'\n';
        }
        else throw std::runtime_error("usage: snooker_parity prepare <bundle> <empty-root> <single-ball|multi-ball|pocket-pot|timeout|all> | run <scene-directory> <output.json>");
        return 0;
    }
    catch (const std::exception& E) { std::cerr<<"FAIL "<<E.what()<<'\n'; return 1; }
}
