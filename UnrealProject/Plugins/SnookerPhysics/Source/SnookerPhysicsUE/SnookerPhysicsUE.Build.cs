using UnrealBuildTool;
public class SnookerPhysicsUE : ModuleRules
{
    public SnookerPhysicsUE(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bEnableExceptions = true; // Match the Core DLL's STL exception/unwinding ABI.
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "SnookerPhysicsCore" });
        // Original core includes and debug-parser exports come from SnookerPhysicsCore.
        if (Target.Configuration != UnrealTargetConfiguration.Shipping && Target.Configuration != UnrealTargetConfiguration.Test)
        {
            PrivateDependencyModuleNames.AddRange(new string[] { "Json", "RenderCore", "RHI" });
            if (Target.bBuildEditor)
            {
                PrivateDependencyModuleNames.Add("UnrealEd"); // Package unload/reload in editor automation.
            }
        }
    }
}
