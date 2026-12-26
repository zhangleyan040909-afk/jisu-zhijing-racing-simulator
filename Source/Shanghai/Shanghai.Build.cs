using UnrealBuildTool;

public class Shanghai : ModuleRules
{
    public Shanghai(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateIncludePaths.Add(ModuleDirectory);
        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent"
        });
        RuntimeDependencies.Add("$(ProjectDir)/ThirdParty/f1-circuits/LICENSE.md", StagedFileType.NonUFS);
    }
}
