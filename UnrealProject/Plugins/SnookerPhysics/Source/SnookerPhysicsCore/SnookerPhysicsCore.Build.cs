using UnrealBuildTool;
using EpicGames.Core;
using System.IO;

public class SnookerPhysicsCore : ModuleRules
{
    public SnookerPhysicsCore(ReadOnlyTargetRules Target) : base(Target)
    {
        // Keep each original translation unit isolated from UE PCHs and from
        // other core files' anonymous namespaces/macros.
        PCHUsage = PCHUsageMode.NoPCHs;
        bUseUnity = false;
        // UE 5.8 headers require C++20; the standalone CMake cores remain C++17.
        CppStandard = CppStandardVersion.Cpp20;
        bUseRTTI = false; // Neither core uses dynamic_cast or typeid.
        bEnableExceptions = true; // Match CMake /EHsc and preserve STL unwinding.
        FPSemantics = FPSemanticsMode.Precise;
        PrivateDependencyModuleNames.Add("Core");

        // The installed Editor uses the dynamic release CRT in both requested
        // configurations. A different CRT cannot share DebugOptions' STL ABI.
        if (Target.bUseStaticCRT || Target.bDebugBuildsActuallyUseDebugCRT)
        {
            throw new BuildException("SnookerPhysicsCore requires the UE dynamic release CRT/STL ABI.");
        }

        string RepositoryRoot = Path.GetFullPath(Path.Combine(ModuleDirectory, "../../../../.."));
        foreach (string CoreName in new string[] { "PhysicsCore", "RulesCore" })
        {
            string CoreRoot = Path.Combine(RepositoryRoot, CoreName);
            PublicIncludePaths.Add(Path.Combine(CoreRoot, "include"));
            // UBT 5.8 discovers/compiles these actual repository .cpp files.
            // ExternalDependencies alone would only invalidate the makefile.
            if (!ConditionalAddModuleDirectory(new DirectoryReference(Path.Combine(CoreRoot, "src"))))
            {
                throw new BuildException("Missing original Snooker source directory: " + CoreRoot);
            }
        }
        ExternalDependencies.Add(Path.Combine(RepositoryRoot, "CMakeLists.txt"));
        // Export the debug parser and COR-010 service/input transport boundary.
        // Use compiler visibility directly: original NoPCH TUs have no UE
        // DLLEXPORT/DLLIMPORT definitions. Monolithic and CMake need no export.
        if (Target.LinkType == TargetLinkType.Modular)
        {
            PublicDefinitions.Add("SNOOKER_CORE_SHARED=1");
            PrivateDefinitions.Add("SNOOKER_CORE_BUILD=1");
        }
    }
}
