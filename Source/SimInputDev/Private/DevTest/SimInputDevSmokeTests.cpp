// Smoke test: proves the dev host builds against the plugin's public API
// and mounts its content.

#include "Misc/AutomationTest.h"
#include "UObject/Class.h"
#include "UObject/Package.h"


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAutomation_Smoke, "SimInput.Smoke",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FAutomation_Smoke::RunTest(const FString& Parameters)
{
	UClass* Loaded = StaticLoadClass(UObject::StaticClass(), nullptr,
		TEXT("/SimInput/UI/WBP_StandardButton.WBP_StandardButton_C"));
	if (!Loaded)
	{
		AddError(TEXT("Failed to resolve /SimInput/UI/WBP_StandardButton"));
	}
	return true;
}
