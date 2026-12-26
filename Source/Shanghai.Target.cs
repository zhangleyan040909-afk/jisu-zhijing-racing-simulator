using UnrealBuildTool;

public class ShanghaiTarget : TargetRules
{
    public ShanghaiTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Shanghai");
    }
}
