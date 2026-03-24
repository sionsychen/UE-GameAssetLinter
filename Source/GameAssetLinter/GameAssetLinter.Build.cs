// Copyright (c) 2026 sion.sychen. Licensed under the MIT License.

using UnrealBuildTool;

public class GameAssetLinter : ModuleRules
{
	public GameAssetLinter(ReadOnlyTargetRules Target)
		: base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"Slate",
			"SlateCore",
			"AssetRegistry",
			"DeveloperSettings"
		});

		PrivateDependencyModuleNames.AddRange(new string[] {
			"EditorStyle",
			"UnrealEd",
			"PropertyEditor",
			"Settings",
			"LevelEditor"
		});
	}
}