using UnrealBuildTool;

public class Shanghai : ModuleRules
{
    public Shanghai(ReadOnlyTargetRules Target) : base(Target)
    {
        // This small module compiles on a 16 GB development laptop without the
        // multi-gigabyte UnrealEd shared precompiled header.
        PCHUsage = PCHUsageMode.NoPCHs;
        PrivateIncludePaths.Add(ModuleDirectory);
        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent", "SlateCore", "Slate", "ImageWrapper", "RenderCore", "RHI"
        });
        if (Target.Platform == UnrealTargetPlatform.Win64) PublicSystemLibraries.AddRange(new string[] { "dinput8.lib", "dxguid.lib", "user32.lib" });
        RuntimeDependencies.Add("$(ProjectDir)/ThirdParty/f1-circuits/LICENSE.md", StagedFileType.NonUFS);
    }
}
