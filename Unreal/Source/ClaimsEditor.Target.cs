using UnrealBuildTool;
public class ClaimsEditorTarget : TargetRules
{
    public ClaimsEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        ExtraModuleNames.Add("Claims");
    }
}
