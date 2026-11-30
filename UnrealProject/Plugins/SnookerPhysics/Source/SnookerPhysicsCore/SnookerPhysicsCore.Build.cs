using UnrealBuildTool;
public class SnookerPhysicsCore : ModuleRules
{
    public SnookerPhysicsCore(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        // UE 5.8 headers require C++20; the standalone CMake cores remain C++17.
        CppStandard = CppStandardVersion.Cpp20;
        PrivateDependencyModuleNames.Add("Core");
        // Only module startup exists here. Shared source integration is COR-009.
    }
}
