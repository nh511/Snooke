using UnrealBuildTool;
public class SnookerGame : ModuleRules
{
    public SnookerGame(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bEnableExceptions = true; // Match the STL ABI of the interaction logger and shot draft.
        PublicDependencyModuleNames.Add("SnookerPhysicsCore"); // ShotInput::ValidateFor lives in the core DLL.
        PublicDependencyModuleNames.Add("SlateCore");
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "EnhancedInput", "InputCore", "UMG", "SnookerPhysicsUE" });
    }
}
