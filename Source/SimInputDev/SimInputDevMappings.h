// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class UInputAction;
class UInputMappingContext;
class UPackage;

/** Actions for the live control-helper readout. */
struct FSimInputDevControlActions
{
	UInputMappingContext* Context = nullptr;
	UInputAction* Axis = nullptr;
	UInputAction* Slew = nullptr;
	UInputAction* Press = nullptr;
	UInputAction* Toggle = nullptr;
	UInputAction* DetentAxis = nullptr;
	UInputAction* DetentStep = nullptr;
};

/** In-memory player-mappable contexts shared by the PIE harness and automation. */
struct FSimInputDevMappings
{
	static UInputMappingContext* CreateContext(UPackage* Package, FName ContextName);

	static UInputAction* AddBooleanMapping(UInputMappingContext* Context, FName MappingName, const FString& DisplayName, FKey DefaultKey);
	static UInputAction* AddAxis1DMapping(UInputMappingContext* Context, FName MappingName, const FString& DisplayName, FKey DefaultKey);
	static void AddAxis2DMapping(UInputMappingContext* Context, UInputAction* Action, FName MappingName, const FString& DisplayName, FKey DefaultKey);

	/** Boolean Jump, Axis1D Throttle, and Axis2D LookX / LookY. */
	static UInputMappingContext* CreateHarnessContext(UPackage* Package);

	/**
	 * Axis I/K, slew U/J, press P, toggle T, detent axis V/B, detent step F/G.
	 * Reuses an existing context in the package when one is already there.
	 */
	static FSimInputDevControlActions CreateControlHelperContext(UPackage* Package);

	static void NotifyAssetRegistry(UObject* Asset);
	static void UnnotifyAssetRegistry(UObject* Asset);
};
