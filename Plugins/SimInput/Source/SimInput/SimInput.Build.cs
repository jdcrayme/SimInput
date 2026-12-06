// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

using UnrealBuildTool;

public class SimInput : ModuleRules
{
	public SimInput(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[] {
				"Core",
				"CoreUObject",
				"Engine",
				"InputCore",
				"EnhancedInput",
				"UMG",
				"Slate",
				"SlateCore",
				"AssetRegistry"
			});
	}
}
