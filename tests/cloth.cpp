#include <Snooker/Physics/ClothFriction.h>
#include <iostream>
#include <limits>
int main()
{
    using namespace Snooker;
    const ClothProfile fast{"cloth-fast-v1","dry",0.2,0.008,0.005,0.001,0.01,0.0001,0.25};
    auto slow=fast; slow.ParameterVersion="cloth-slow-v1"; slow.Condition="damp"; slow.Sliding=0.25; slow.Rolling=0.02;
    if(!fast.IsValid() || !slow.IsValid() || !(slow.Rolling>fast.Rolling)) return 1;

    BallState initial;
    initial.Id = 1;
    initial.Sleeping = false;
    initial.LinearVelocityMetersPerSecond = {1, 0, 0};
    auto dryBall = initial;
    auto dampBall = initial;
    const ClothEnvironment environment;
    constexpr Seconds timeStep = 0.01;
    if (!ApplySlidingFriction(dryBall, fast, environment, timeStep) ||
        !ApplySlidingFriction(dampBall, slow, environment, timeStep)) {
        std::cerr << "Could not apply both cloth profiles to the same sliding ball\n";
        return 1;
    }
    const auto drySpeed = dryBall.LinearVelocityMetersPerSecond.X;
    const auto dampSpeed = dampBall.LinearVelocityMetersPerSecond.X;
    if (!(0 < dampSpeed && dampSpeed < drySpeed && drySpeed < initial.LinearVelocityMetersPerSecond.X)) {
        std::cerr << "Unexpected speeds after cloth switch: dry=" << drySpeed << " damp=" << dampSpeed << '\n';
        return 1;
    }
    std::cout << "Sliding speed after 0.01 s: dry=" << drySpeed << ", damp=" << dampSpeed << " m/s\n";

    auto invalid=fast; invalid.Sliding=-1; if(invalid.IsValid()) return 1;
    invalid=fast; invalid.Spin=std::numeric_limits<double>::quiet_NaN(); if(invalid.IsValid()) return 1;
    invalid=fast; invalid.ParameterVersion=""; if(invalid.IsValid()) return 1;
    invalid=fast; invalid.SleepDuration=-1; if(invalid.IsValid()) return 1;
    std::cout << "PASS independently switchable cloth conditions, version, friction and sleep parameter bounds\n";
}
