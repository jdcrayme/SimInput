// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#include "SimInputDevTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Kismet/GameplayStatics.h"
#include "UserSettings/EnhancedInputUserSettings.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSimInputUserSettingsDefaults, "SimInput.UserSettings.RegisterDefaultContexts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSimInputUserSettingsDefaults::RunTest(const FString& Parameters)
{
	FSimInputLocalPlayerFixture Fixture;
	if (!Fixture.Start(*this))
	{
		return false;
	}

	USimInputUserSettings* Settings = Fixture.MakeSettings();
	UInputMappingContext* Context = FSimInputDevMappings::CreateHarnessContext(GetTransientPackage());
	Settings->DefaultContexts.Add(Context);
	Settings->DefaultContexts.Add(nullptr);
	Settings->RegisterDefaultContexts();

	TestTrue(TEXT("Default context is registered"), Settings->IsMappingContextRegistered(Context));
	TestFalse(TEXT("Null slot is not registered"), Settings->IsMappingContextRegistered(nullptr));

	Fixture.Stop();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSimInputRemapRoundTrip, "SimInput.Remap.MapPlayerKeyRoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSimInputRemapRoundTrip::RunTest(const FString& Parameters)
{
	FSimInputLocalPlayerFixture Fixture;
	if (!Fixture.Start(*this))
	{
		return false;
	}

	USimInputUserSettings* Settings = Fixture.MakeSettings();
	UInputMappingContext* Context = FSimInputDevMappings::CreateHarnessContext(GetTransientPackage());
	TestTrue(TEXT("Context registers"), Settings->RegisterInputMappingContext(Context));

	FMapPlayerKeyArgs Args;
	Args.MappingName = TEXT("Jump");
	Args.Slot = EPlayerMappableKeySlot::First;
	Args.NewKey = EKeys::G;
	FGameplayTagContainer Failure;
	Settings->MapPlayerKey(Args, Failure);
	TestTrue(TEXT("MapPlayerKey reports no failure"), Failure.IsEmpty());

	const FPlayerKeyMapping* Mapped = Settings->FindCurrentMappingForSlot(TEXT("Jump"), EPlayerMappableKeySlot::First);
	TestNotNull(TEXT("Jump slot exists"), Mapped);
	if (Mapped)
	{
		TestEqual(TEXT("Jump was remapped to G"), Mapped->GetCurrentKey(), EKeys::G);
	}

	const FString SlotName = TEXT("SimInputDev_AutomationProfile");
	const int32 UserIndex = 0;
	TestTrue(TEXT("Profile saved"), UGameplayStatics::SaveGameToSlot(Settings, SlotName, UserIndex));

	USimInputUserSettings* Loaded = Cast<USimInputUserSettings>(UGameplayStatics::LoadGameFromSlot(SlotName, UserIndex));
	TestNotNull(TEXT("Profile loaded"), Loaded);
	if (Loaded)
	{
		const FPlayerKeyMapping* LoadedMapping = Loaded->FindCurrentMappingForSlot(TEXT("Jump"), EPlayerMappableKeySlot::First);
		TestNotNull(TEXT("Loaded profile still has Jump"), LoadedMapping);
		if (LoadedMapping)
		{
			TestEqual(TEXT("Loaded Jump key is G"), LoadedMapping->GetCurrentKey(), EKeys::G);
		}
	}

	UGameplayStatics::DeleteGameInSlot(SlotName, UserIndex);
	Fixture.Stop();
	return true;
}

#endif
