// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#include "SimInputDevMappings.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "EnhancedActionKeyMapping.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "PlayerMappableKeySettings.h"
#include "UObject/Package.h"

namespace
{
	UInputAction* CreateAction(UObject* Outer, FName Name, EInputActionValueType ValueType)
	{
		UInputAction* Action = NewObject<UInputAction>(Outer, Name, RF_Public | RF_Transactional);
		Action->ValueType = ValueType;
		return Action;
	}

	void SetMappingOverride(FEnhancedActionKeyMapping& Mapping, UObject* Outer, FName MappingName, const FString& DisplayName)
	{
		UPlayerMappableKeySettings* KeySettings = NewObject<UPlayerMappableKeySettings>(Outer);
		KeySettings->Name = MappingName;
		KeySettings->DisplayName = FText::FromString(DisplayName);
		KeySettings->DisplayCategory = FText::FromString(TEXT("Harness"));

		UScriptStruct* Struct = FEnhancedActionKeyMapping::StaticStruct();
		if (FEnumProperty* Behavior = CastField<FEnumProperty>(Struct->FindPropertyByName(TEXT("SettingBehavior"))))
		{
			void* ValuePtr = Behavior->ContainerPtrToValuePtr<void>(&Mapping);
			Behavior->GetUnderlyingProperty()->SetIntPropertyValue(ValuePtr, static_cast<int64>(EPlayerMappableKeySettingBehaviors::OverrideSettings));
		}
		if (FObjectProperty* SettingsProperty = CastField<FObjectProperty>(Struct->FindPropertyByName(TEXT("PlayerMappableKeySettings"))))
		{
			SettingsProperty->SetObjectPropertyValue_InContainer(&Mapping, KeySettings);
		}
	}
}

UInputMappingContext* FSimInputDevMappings::CreateContext(UPackage* Package, FName ContextName)
{
	return NewObject<UInputMappingContext>(Package, ContextName, RF_Public | RF_Standalone | RF_Transactional);
}

UInputAction* FSimInputDevMappings::AddBooleanMapping(UInputMappingContext* Context, FName MappingName, const FString& DisplayName, FKey DefaultKey)
{
	UInputAction* Action = CreateAction(Context, MappingName, EInputActionValueType::Boolean);
	FEnhancedActionKeyMapping& Mapping = Context->MapKey(Action, DefaultKey);
	SetMappingOverride(Mapping, Context, MappingName, DisplayName);
	return Action;
}

UInputAction* FSimInputDevMappings::AddAxis1DMapping(UInputMappingContext* Context, FName MappingName, const FString& DisplayName, FKey DefaultKey)
{
	UInputAction* Action = CreateAction(Context, MappingName, EInputActionValueType::Axis1D);
	FEnhancedActionKeyMapping& Mapping = Context->MapKey(Action, DefaultKey);
	SetMappingOverride(Mapping, Context, MappingName, DisplayName);
	return Action;
}

void FSimInputDevMappings::AddAxis2DMapping(UInputMappingContext* Context, UInputAction* Action, FName MappingName, const FString& DisplayName, FKey DefaultKey)
{
	FEnhancedActionKeyMapping& Mapping = Context->MapKey(Action, DefaultKey);
	SetMappingOverride(Mapping, Context, MappingName, DisplayName);
}

UInputMappingContext* FSimInputDevMappings::CreateHarnessContext(UPackage* Package)
{
	UInputMappingContext* Context = CreateContext(Package, TEXT("IMC_Harness"));
	AddBooleanMapping(Context, TEXT("Jump"), TEXT("Jump"), EKeys::SpaceBar);
	AddAxis1DMapping(Context, TEXT("Throttle"), TEXT("Throttle"), EKeys::Gamepad_RightTriggerAxis);

	UInputAction* Look = CreateAction(Context, TEXT("Look"), EInputActionValueType::Axis2D);
	AddAxis2DMapping(Context, Look, TEXT("LookX"), TEXT("Look X"), EKeys::Gamepad_RightX);
	AddAxis2DMapping(Context, Look, TEXT("LookY"), TEXT("Look Y"), EKeys::Gamepad_RightY);
	return Context;
}

FSimInputDevControlActions FSimInputDevMappings::CreateControlHelperContext(UPackage* Package)
{
	FSimInputDevControlActions Actions;
	Actions.Context = FindObject<UInputMappingContext>(Package, TEXT("IMC_ControlHelpers"));
	if (!Actions.Context)
	{
		Actions.Context = CreateContext(Package, TEXT("IMC_ControlHelpers"));

		auto MapAxis = [Actions](FName ActionName, FKey PositiveKey, FKey NegativeKey)
		{
			UInputAction* Action = CreateAction(Actions.Context, ActionName, EInputActionValueType::Axis1D);
			Actions.Context->MapKey(Action, PositiveKey);
			FEnhancedActionKeyMapping& Negative = Actions.Context->MapKey(Action, NegativeKey);
			Negative.Modifiers.Add(NewObject<UInputModifierNegate>(Actions.Context));
			return Action;
		};

		Actions.Axis = MapAxis(TEXT("ControlAxis"), EKeys::I, EKeys::K);
		Actions.Slew = MapAxis(TEXT("ControlSlew"), EKeys::U, EKeys::J);
		Actions.Press = AddBooleanMapping(Actions.Context, TEXT("ControlPress"), TEXT("Control Press"), EKeys::P);
		Actions.Toggle = AddBooleanMapping(Actions.Context, TEXT("ControlToggle"), TEXT("Control Toggle"), EKeys::T);
		Actions.DetentAxis = MapAxis(TEXT("DetentAxis"), EKeys::V, EKeys::B);
		Actions.DetentStep = MapAxis(TEXT("DetentStep"), EKeys::F, EKeys::G);
		NotifyAssetRegistry(Actions.Context);
		return Actions;
	}

	Actions.Axis = FindObject<UInputAction>(Actions.Context, TEXT("ControlAxis"));
	Actions.Slew = FindObject<UInputAction>(Actions.Context, TEXT("ControlSlew"));
	Actions.Press = FindObject<UInputAction>(Actions.Context, TEXT("ControlPress"));
	Actions.Toggle = FindObject<UInputAction>(Actions.Context, TEXT("ControlToggle"));
	Actions.DetentAxis = FindObject<UInputAction>(Actions.Context, TEXT("DetentAxis"));
	Actions.DetentStep = FindObject<UInputAction>(Actions.Context, TEXT("DetentStep"));
	return Actions;
}

void FSimInputDevMappings::NotifyAssetRegistry(UObject* Asset)
{
	if (Asset)
	{
		FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get().AssetCreated(Asset);
	}
}

void FSimInputDevMappings::UnnotifyAssetRegistry(UObject* Asset)
{
	if (Asset)
	{
		FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get().AssetDeleted(Asset);
	}
}
