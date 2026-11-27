// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class SimInputDev : ModuleRules
{
	public SimInputDev(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "Engine", "SimInput", "EnhancedInput", "UMG"
		});

		PrivateDependencyModuleNames.AddRange(new string[] {
			
		});
	}
}
