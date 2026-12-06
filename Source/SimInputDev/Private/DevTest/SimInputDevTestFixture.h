// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#pragma once

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CustomInputSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputMappingContext.h"
#include "SimInputDevMappings.h"
#include "SimInputUserSettings.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"

struct FSimInputLocalPlayerFixture
{
	ULocalPlayer* LocalPlayer = nullptr;
	UCustomInputSubsystem* Subsystem = nullptr;

	bool Start(FAutomationTestBase& Test)
	{
		if (!GEngine)
		{
			Test.AddError(TEXT("GEngine is not available."));
			return false;
		}

		// LocalPlayer's ClassWithin is UEngine. A transient-package outer trips an ensure and skips subsystem init.
		LocalPlayer = NewObject<ULocalPlayer>(GEngine, NAME_None, RF_Transient);
		const FPlatformUserId UserId = IPlatformInputDeviceMapper::Get().GetPlatformUserForUserIndex(7);
		LocalPlayer->PlayerAdded(nullptr, UserId);
		Subsystem = LocalPlayer->GetSubsystem<UCustomInputSubsystem>();
		if (!Subsystem)
		{
			Test.AddError(TEXT("UCustomInputSubsystem was not created for the test local player."));
			Stop();
			return false;
		}
		return true;
	}

	void Stop()
	{
		if (LocalPlayer)
		{
			LocalPlayer->PlayerRemoved();
			LocalPlayer = nullptr;
			Subsystem = nullptr;
		}
	}

	USimInputUserSettings* MakeSettings() const
	{
		USimInputUserSettings* Settings = NewObject<USimInputUserSettings>(GetTransientPackage());
		Settings->Initialize(LocalPlayer);
		if (FObjectProperty* Property = FindFProperty<FObjectProperty>(UEnhancedInputLocalPlayerSubsystem::StaticClass(), TEXT("UserSettings")))
		{
			Property->SetObjectPropertyValue_InContainer(Subsystem, Settings);
		}
		return Settings;
	}
};

struct FSimInputRegisteredContext
{
	UPackage* Package = nullptr;
	UInputMappingContext* Context = nullptr;

	void Create(const TCHAR* PackageName)
	{
		Package = CreatePackage(PackageName);
		// RF_Transient on the package makes UObject::IsAsset() false, so GetAssets never sees the context.
		Package->ClearFlags(RF_Transient);
		Package->SetDirtyFlag(false);
		Package->AddToRoot();
		Context = FSimInputDevMappings::CreateHarnessContext(Package);
		Package->SetDirtyFlag(false);
		FSimInputDevMappings::NotifyAssetRegistry(Context);
	}

	void Destroy()
	{
		if (Context)
		{
			FSimInputDevMappings::UnnotifyAssetRegistry(Context);
			Context = nullptr;
		}
		if (Package)
		{
			Package->RemoveFromRoot();
			Package = nullptr;
		}
	}
};

#endif
