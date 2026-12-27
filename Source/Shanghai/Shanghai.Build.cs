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
            "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent", "Niagara", "SlateCore", "Slate", "ImageWrapper", "RenderCore", "RHI"
        });
        RuntimeDependencies.Add("$(ProjectDir)/ThirdParty/f1-circuits/LICENSE.md", StagedFileType.NonUFS);
        if (Target.Platform == UnrealTargetPlatform.Win64)
            PublicSystemLibraries.AddRange(new string[] { "dinput8.lib", "dxguid.lib" });
        for (int i=0; i<9; ++i)
        {
            if (System.IO.File.Exists(System.IO.Path.Combine(ModuleDirectory,"..","..","Builds","radio",i+".wav")))
                RuntimeDependencies.Add("$(ProjectDir)/Builds/radio/"+i+".wav",StagedFileType.NonUFS);
        }
    }
}
