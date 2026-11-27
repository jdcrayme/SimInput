// Smoke test: proves the dev host builds against the plugin's public API
// and mounts its content.

#include "Misc/AutomationTest.h"
#include "UObject/SoftObjectPath.h"


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAutomation_Smoke, "SimInput.Smoke",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FAutomation_Smoke::RunTest(const FString& Parameters)
{
		FSoftObjectPath MenuButton(TEXT("/SimInput/UI/WBP_StandardButton.WBP_StandardButton_C"));
		UClass* Loaded = MenuButton.ResolveClass();
		if (!Loaded)
		{
			AddError(FString::Printf(TEXT("Failed to resolve %s"), *MenuButton.ToString()));
		}
	return true;
}
