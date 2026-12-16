using UnrealBuildTool;
public class SnookerEditor : ModuleRules
{
    public SnookerEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        // PIE observation tests compare the core's serialized snapshots across the DLL boundary.
        bEnableExceptions = true;
        PrivateDependencyModuleNames.Add("SnookerPhysicsCore");
        PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
        PrivateDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "UnrealEd", "SnookerGame", "SnookerPhysicsUE", "EnhancedInput", "InputCore" });
    }
}
