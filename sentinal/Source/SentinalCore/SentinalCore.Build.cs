// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class SentinalCore : ModuleRules
{
	public SentinalCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject"
		});
	}
}
