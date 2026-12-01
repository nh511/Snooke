using UnrealBuildTool;
using System.IO;
public class SnookerPhysicsUE : ModuleRules
{
    public SnookerPhysicsUE(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "SnookerPhysicsCore" });
        // Original public core protocol/logger headers. Simulation .cpp integration is COR-009.
        PublicIncludePaths.Add(Path.GetFullPath(Path.Combine(ModuleDirectory, "../../../../../PhysicsCore/include")));
        if (Target.Configuration != UnrealTargetConfiguration.Shipping && Target.Configuration != UnrealTargetConfiguration.Test)
        {
            PrivateDependencyModuleNames.AddRange(new string[] { "Json", "RenderCore", "RHI" });
            string CoreSources = Path.GetFullPath(Path.Combine(ModuleDirectory, "../../../../../PhysicsCore/src"));
            PrivateIncludePaths.Add(CoreSources);
            ExternalDependencies.Add(Path.Combine(CoreSources, "Validation/DebugOptions.cpp"));
        }
    }
}
