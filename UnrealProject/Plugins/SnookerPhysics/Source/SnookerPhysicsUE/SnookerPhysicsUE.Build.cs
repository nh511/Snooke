using UnrealBuildTool;
using System.IO;
public class SnookerPhysicsUE : ModuleRules
{
    public SnookerPhysicsUE(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "SnookerPhysicsCore" });
        // FND-006 uses the existing header-only logger, not copied core sources.
        PublicIncludePaths.Add(Path.GetFullPath(Path.Combine(ModuleDirectory, "../../../../../PhysicsCore/include")));
    }
}
