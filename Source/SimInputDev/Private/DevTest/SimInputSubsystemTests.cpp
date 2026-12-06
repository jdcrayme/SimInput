// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#include "SimInputDevTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	int32& NextContextId()
	{
		static int32 Id = 0;
		return Id;
	}

	FString MakeGamePackageName()
	{
		return FString::Printf(TEXT("/Game/SimInputDevTests/IMC_%d"), ++NextContextId());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSimInputSubsystemDiscoversGameImc, "SimInput.Subsystem.DiscoversGameIMC",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSimInputSubsystemDiscoversGameImc::RunTest(const FString& Parameters)
{
	FSimInputLocalPlayerFixture Fixture;
	if (!Fixture.Start(*this))
	{
		return false;
	}

	FSimInputRegisteredContext Registered;
	Registered.Create(*MakeGamePackageName());

	TArray<UInputMappingContext*> Contexts;
	TArray<FString> ModuleNames;
	Fixture.Subsystem->GetAllIMCAssets(Contexts, ModuleNames);

	const int32 Index = Contexts.Find(Registered.Context);
	TestTrue(TEXT("Discovered the /Game context"), Index != INDEX_NONE);
	if (Index != INDEX_NONE)
	{
		TestEqual(TEXT("Module label"), ModuleNames[Index], FString(TEXT("Project")));
	}

	Registered.Destroy();
	Fixture.Stop();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSimInputSubsystemIgnoresPluginPath, "SimInput.Subsystem.IgnoresPluginPath",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSimInputSubsystemIgnoresPluginPath::RunTest(const FString& Parameters)
{
	FSimInputLocalPlayerFixture Fixture;
	if (!Fixture.Start(*this))
	{
		return false;
	}

	FSimInputRegisteredContext Hidden;
	Hidden.Create(*FString::Printf(TEXT("/SimInput/Automation/IMC_Hidden_%d"), ++NextContextId()));

	TArray<UInputMappingContext*> Contexts;
	TArray<FString> ModuleNames;
	Fixture.Subsystem->GetAllIMCAssets(Contexts, ModuleNames);
	TestFalse(TEXT("Contexts outside /Game are not discovered"), Contexts.Contains(Hidden.Context));

	Hidden.Destroy();
	Fixture.Stop();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSimInputSubsystemAppends, "SimInput.Subsystem.GetAllAppends",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSimInputSubsystemAppends::RunTest(const FString& Parameters)
{
	FSimInputLocalPlayerFixture Fixture;
	if (!Fixture.Start(*this))
	{
		return false;
	}

	FSimInputRegisteredContext Registered;
	Registered.Create(*MakeGamePackageName());

	TArray<UInputMappingContext*> Contexts;
	Contexts.Add(nullptr);
	TArray<FString> ModuleNames;
	ModuleNames.Add(TEXT("Sentinel"));
	Fixture.Subsystem->GetAllIMCAssets(Contexts, ModuleNames);

	TestEqual(TEXT("Pre-filled context is kept"), Contexts[0], static_cast<UInputMappingContext*>(nullptr));
	TestEqual(TEXT("Pre-filled module name is kept"), ModuleNames[0], FString(TEXT("Sentinel")));
	TestTrue(TEXT("Discovered context was appended"), Contexts.Contains(Registered.Context));

	Registered.Destroy();
	Fixture.Stop();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSimInputSubsystemRegister, "SimInput.Subsystem.RegisterUserSettings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSimInputSubsystemRegister::RunTest(const FString& Parameters)
{
	FSimInputLocalPlayerFixture Fixture;
	if (!Fixture.Start(*this))
	{
		return false;
	}

	USimInputUserSettings* Settings = Fixture.MakeSettings();
	FSimInputRegisteredContext Registered;
	Registered.Create(*MakeGamePackageName());

	Fixture.Subsystem->RegisterUserSettings();
	TestTrue(TEXT("Discovered context is registered"), Settings->IsMappingContextRegistered(Registered.Context));

	const int32 CountBefore = Settings->GetRegisteredInputMappingContexts().Num();
	Fixture.Subsystem->RegisterUserSettings();
	TestEqual(TEXT("A second registration does not add the context again"), Settings->GetRegisteredInputMappingContexts().Num(), CountBefore);

	Registered.Destroy();
	Fixture.Stop();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSimInputSubsystemRegisterNull, "SimInput.Subsystem.RegisterUserSettingsNullSettings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSimInputSubsystemRegisterNull::RunTest(const FString& Parameters)
{
	FSimInputLocalPlayerFixture Fixture;
	if (!Fixture.Start(*this))
	{
		return false;
	}

	TestNull(TEXT("User settings start unset"), Fixture.Subsystem->GetUserSettings());
	FSimInputRegisteredContext Registered;
	Registered.Create(*MakeGamePackageName());
	AddExpectedError(TEXT("Failed to get Enhanced Input User Settings"), EAutomationExpectedErrorFlags::Contains, 1);
	Fixture.Subsystem->RegisterUserSettings();
	TestNull(TEXT("Null settings stay null"), Fixture.Subsystem->GetUserSettings());

	Registered.Destroy();
	Fixture.Stop();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSimInputSubsystemRows, "SimInput.Subsystem.MappableRows",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSimInputSubsystemRows::RunTest(const FString& Parameters)
{
	FSimInputLocalPlayerFixture Fixture;
	if (!Fixture.Start(*this))
	{
		return false;
	}

	USimInputUserSettings* Settings = Fixture.MakeSettings();
	FSimInputRegisteredContext Registered;
	Registered.Create(*MakeGamePackageName());
	Settings->RegisterInputMappingContext(Registered.Context);

	TArray<FPlayerKeyMapping> Rows;
	Fixture.Subsystem->GetPlayerMappableActionMappingsAndCategories(Rows);

	const FPlayerKeyMapping* Jump = Rows.FindByPredicate([](const FPlayerKeyMapping& Row)
	{
		return Row.GetMappingName() == TEXT("Jump");
	});
	TestNotNull(TEXT("Jump row is returned"), Jump);
	if (Jump)
	{
		TestEqual(TEXT("Jump default key"), Jump->GetCurrentKey(), EKeys::SpaceBar);
	}

	Registered.Destroy();
	Fixture.Stop();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSimInputSubsystemRowsNull, "SimInput.Subsystem.MappableRowsNullSettings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSimInputSubsystemRowsNull::RunTest(const FString& Parameters)
{
	FSimInputLocalPlayerFixture Fixture;
	if (!Fixture.Start(*this))
	{
		return false;
	}

	FSimInputRegisteredContext Registered;
	Registered.Create(*MakeGamePackageName());

	TArray<FPlayerKeyMapping> Rows;
	Rows.Add(FPlayerKeyMapping());
	Fixture.Subsystem->GetPlayerMappableActionMappingsAndCategories(Rows);
	TestEqual(TEXT("Null settings yield an empty row list"), Rows.Num(), 0);

	Registered.Destroy();
	Fixture.Stop();
	return true;
}

#endif
