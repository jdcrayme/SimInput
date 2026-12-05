#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class UInputAction;
class UInputMappingContext;
class UPackage;

/** In-memory player-mappable contexts shared by the PIE harness and automation. */
struct FSimInputDevMappings
{
	static UInputMappingContext* CreateContext(UPackage* Package, FName ContextName);

	static UInputAction* AddBooleanMapping(UInputMappingContext* Context, FName MappingName, const FString& DisplayName, FKey DefaultKey);
	static UInputAction* AddAxis1DMapping(UInputMappingContext* Context, FName MappingName, const FString& DisplayName, FKey DefaultKey);
	static void AddAxis2DMapping(UInputMappingContext* Context, UInputAction* Action, FName MappingName, const FString& DisplayName, FKey DefaultKey);

	/** Boolean Jump, Axis1D Throttle, and Axis2D LookX / LookY. */
	static UInputMappingContext* CreateHarnessContext(UPackage* Package);

	static void NotifyAssetRegistry(UObject* Asset);
	static void UnnotifyAssetRegistry(UObject* Asset);
};
