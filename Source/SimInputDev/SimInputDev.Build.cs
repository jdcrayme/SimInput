// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class SimInputDev : ModuleRules
{
	public SimInputDev(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "Engine", "SimInput", "EnhancedInput", "UMG"
		});

		PrivateDependencyModuleNames.AddRange(new string[] {
			"Slate", "SlateCore", "InputCore", "ApplicationCore", "AssetRegistry", "GameplayTags"
		});
	}
}
