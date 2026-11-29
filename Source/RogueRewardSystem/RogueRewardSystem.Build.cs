// © at0mic Games

using UnrealBuildTool;

public class RogueRewardSystem : ModuleRules
{
	public RogueRewardSystem(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicIncludePaths.AddRange(new string[]
		{
			System.IO.Path.Combine(ModuleDirectory, "Systems", "Rewards"),
			System.IO.Path.Combine(ModuleDirectory, "UI", "Common"),
			System.IO.Path.Combine(ModuleDirectory, "UI", "Rewards"),
			System.IO.Path.Combine(ModuleDirectory, "Settings"),
		});

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"GameplayTags",
			"GameplayAbilities",
			"GameplayTasks",
			"NetCore",
			"UMG",
			"Slate",
			"SlateCore",
			"CommonUI",
			"CommonInput",
			"DeveloperSettings"
		});
	}
}
