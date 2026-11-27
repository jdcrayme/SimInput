// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class SimInput : ModuleRules
{
	public SimInput(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		
		PublicIncludePaths.AddRange(
			new string[] {
			});
				
		
		PrivateIncludePaths.AddRange(
			new string[] {
			});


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


		PrivateDependencyModuleNames.AddRange(
			new string[] {
				"CoreUObject",
				"Engine",
				"Slate",
				"SlateCore",
			});


		DynamicallyLoadedModuleNames.AddRange(
			new string[] {
			});
	}
}
