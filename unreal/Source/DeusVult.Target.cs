using UnrealBuildTool;

// Builds the game itself (what players would run).
public class DeusVultTarget : TargetRules
{
	public DeusVultTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("DeusVult");
	}
}
