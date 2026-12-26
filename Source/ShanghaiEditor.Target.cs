using UnrealBuildTool;

public class ShanghaiEditorTarget : TargetRules
{
    public ShanghaiEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Shanghai");
    }
}
