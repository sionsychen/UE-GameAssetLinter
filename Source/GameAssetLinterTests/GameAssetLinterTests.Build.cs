using UnrealBuildTool;
using System.IO;

public class GameAssetLinterTests : ModuleRules
{
	public GameAssetLinterTests(ReadOnlyTargetRules Target)
		: base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"GameAssetLinter"
		});

		PrivateIncludePaths.Add(Path.Combine(ModuleDirectory, "../GameAssetLinter/Private"));
	}
}
