using UnrealBuildTool;

// Tells Unreal which engine parts our game code uses.
public class DeusVult : ModuleRules
{
	public DeusVult(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Lets files in sub-folders (like Tests/) include headers from this folder.
		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput", // keyboard and mouse controls
			"AIModule",      // the enemies' (empty) AI controller that lets them walk
		});
	}
}
