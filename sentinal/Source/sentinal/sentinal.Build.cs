// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class sentinal : ModuleRules
{
	public sentinal(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"SentinalCore",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"NavigationSystem",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"Niagara",
			"UMG",
			"Slate"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"sentinal",
			"sentinal/Selection",
			"sentinal/Simulation",
			"sentinal/Variant_Strategy",
			"sentinal/Variant_Strategy/UI",
			"sentinal/Variant_TwinStick",
			"sentinal/Variant_TwinStick/AI",
			"sentinal/Variant_TwinStick/Gameplay",
			"sentinal/Variant_TwinStick/UI",
			"sentinal/World",
			"sentinal/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
