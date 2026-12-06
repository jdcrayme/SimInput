// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	bool LoadPluginClass(FAutomationTestBase& Test, const TCHAR* Path)
	{
		UClass* Loaded = StaticLoadClass(UObject::StaticClass(), nullptr, Path);
		if (!Loaded)
		{
			Test.AddError(FString::Printf(TEXT("Failed to resolve %s"), Path));
			return false;
		}
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSimInputContentSmoke, "SimInput.Smoke",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FSimInputContentSmoke::RunTest(const FString& Parameters)
{
	bool bOk = true;
	bOk &= LoadPluginClass(*this, TEXT("/SimInput/UI/WBP_StandardButton.WBP_StandardButton_C"));
	bOk &= LoadPluginClass(*this, TEXT("/SimInput/UI/WBP_InputRemappingMenu.WBP_InputRemappingMenu_C"));
	bOk &= LoadPluginClass(*this, TEXT("/SimInput/UI/WBP_InputRemappingCategory.WBP_InputRemappingCategory_C"));
	bOk &= LoadPluginClass(*this, TEXT("/SimInput/UI/WBP_InputRemappingAction.WBP_InputRemappingAction_C"));
	bOk &= LoadPluginClass(*this, TEXT("/SimInput/UI/WBP_InputRemappingSelector.WBP_InputRemappingSelector_C"));
	bOk &= LoadPluginClass(*this, TEXT("/SimInput/Blueprints/BPFL_InputFunctions.BPFL_InputFunctions_C"));
	bOk &= LoadPluginClass(*this, TEXT("/SimInput/Blueprints/BP_InputRemap.BP_InputRemap_C"));
	return bOk;
}

#endif
