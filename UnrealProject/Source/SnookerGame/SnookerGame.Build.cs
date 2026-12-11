using UnrealBuildTool;
public class SnookerGame : ModuleRules
{
    public SnookerGame(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bEnableExceptions = true; // Match SnookerPhysicsUE for the STL-backed interaction logger.
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "EnhancedInput", "InputCore", "UMG", "SnookerPhysicsUE" });
    }
}
