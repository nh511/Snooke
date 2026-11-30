#include <Snooker/Validation/DebugOptions.h>

#include <array>
#include <iostream>
#include <utility>

#define CHECK(Value) do { if (!(Value)) { std::cerr << "FAIL debug options line " << __LINE__ << ": " << #Value << '\n'; return 1; } } while (false)

int main()
{
    using namespace Snooker;
    constexpr std::array<DebugFlag, 5> flags = {DebugFlag::Trajectory, DebugFlag::CollisionPoints,
        DebugFlag::ContactNormals, DebugFlag::SleepingState, DebugFlag::PhysicsStepCount};
    DebugOptions options;std::string error;
    CHECK(options.IsEmpty());
    CHECK(DebugOptions::Parse("trajectory,collisions,normals,sleep,steps",options,&error));
    CHECK(options.IsAll());
    CHECK(options.Serialize()=="snooker-debug-v1 trajectory,collision-points,contact-normals,sleeping,physics-steps");
    CHECK(DebugOptions::Parse("none",options,&error));CHECK(options.IsEmpty());
    CHECK(DebugOptions::Parse("all",options,&error));CHECK(options.IsAll());
    for (std::uint32_t mask = 0; mask < 32; ++mask) {
        DebugOptions expected;expected.Mask = mask;
        const auto names = expected.Names();
        CHECK(DebugOptions::Parse(names.empty() ? "none" : names, options, &error));
        CHECK(options.Mask == mask);
        CHECK(options.IsEmpty() == (mask == 0));
        CHECK(options.IsAll() == (mask == 31));
        CHECK(options.Serialize() == "snooker-debug-v1 " + names);
        for (const auto flag : flags) {
            CHECK(options.Enabled(flag) == ((mask & static_cast<std::uint32_t>(flag)) != 0));
            auto changed = options;
            changed.Set(flag, false);CHECK(!changed.Enabled(flag));
            CHECK(changed.Mask == (mask & ~static_cast<std::uint32_t>(flag)));
            changed.Set(flag);CHECK(changed.Enabled(flag));
            CHECK(changed.Mask == (mask | static_cast<std::uint32_t>(flag)));
        }
    }
    for (const auto& alias : std::array<std::pair<const char*, DebugFlag>, 15>{{
        {"trajectory", DebugFlag::Trajectory}, {"paths", DebugFlag::Trajectory},
        {"collision-points", DebugFlag::CollisionPoints}, {"collisions", DebugFlag::CollisionPoints}, {"contacts", DebugFlag::CollisionPoints},
        {"contact-normals", DebugFlag::ContactNormals}, {"normals", DebugFlag::ContactNormals}, {"contact-normal", DebugFlag::ContactNormals},
        {"sleeping", DebugFlag::SleepingState}, {"sleep", DebugFlag::SleepingState}, {"sleeping-state", DebugFlag::SleepingState},
        {"physics-steps", DebugFlag::PhysicsStepCount}, {"steps", DebugFlag::PhysicsStepCount}, {"step-count", DebugFlag::PhysicsStepCount},
        {"TRAJECTORY", DebugFlag::Trajectory}}}) {
        CHECK(DebugOptions::Parse(alias.first, options, &error));
        CHECK(options.Mask == static_cast<std::uint32_t>(alias.second));
    }
    CHECK(DebugOptions::Parse("ALL,none,trajectory",options,&error));CHECK(options.Mask == 1);
    CHECK(DebugOptions::Parse("trajectory,trajectory",options,&error));CHECK(options.Mask == 1);
    CHECK(DebugOptions::Parse("trajectory,all,none",options,&error));CHECK(options.IsEmpty());
    CHECK(DebugOptions::Parse("none,all",options,&error));CHECK(options.IsAll());
    const auto saved=options.Serialize();
    for (const auto invalid : {"", "unknown", "trajectory,,steps", ",trajectory", "trajectory,",
                              "trajectory,unknown", "trajectory;steps", " trajectory", "all,unknown,none"}) {
        error.clear();CHECK(!DebugOptions::Parse(invalid,options,&error));
        CHECK(!error.empty());CHECK(options.Serialize()==saved);
    }
    std::cout<<"PASS all 32 debug masks, canonical names, aliases, aggregate order and unchanged rejection\n";return 0;
}
