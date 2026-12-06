// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

using UnrealBuildTool;
using System.Collections.Generic;

public class SimInputDevTarget : TargetRules
{
	public SimInputDevTarget( TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.AddRange( new string[] { "SimInputDev" } );
	}
}
