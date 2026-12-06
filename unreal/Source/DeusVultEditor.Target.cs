using UnrealBuildTool;

// Builds the game code for use inside the Unreal Editor (what you use every day).
public class DeusVultEditorTarget : TargetRules
{
	public DeusVultEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("DeusVult");
	}
}
