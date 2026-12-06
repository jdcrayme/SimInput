// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Controls/DualInputControlAxis.h"
#include "Controls/DualInputControlAxisWithDetents.h"
#include "Controls/PressInputControlAction.h"
#include "Controls/ToggleInputControlAction.h"
#include "EnhancedInputComponent.h"
#include "EnhancedPlayerInput.h"
#include "HAL/PlatformProcess.h"
#include "InputAction.h"

namespace
{
	UInputAction* MakeAction(EInputActionValueType ValueType, const TCHAR* Name)
	{
		UInputAction* Action = NewObject<UInputAction>(GetTransientPackage(), Name);
		Action->ValueType = ValueType;
		return Action;
	}

	void Pump(UEnhancedPlayerInput* PlayerInput, UEnhancedInputComponent* Input, float DeltaTime)
	{
		TArray<UInputComponent*> Stack;
		Stack.Add(Input);
		PlayerInput->ProcessInputStack(Stack, DeltaTime, false);
	}

	void Inject(UEnhancedPlayerInput* PlayerInput, const UInputAction* Action, float Value)
	{
		PlayerInput->InjectInputForAction(Action, FInputActionValue(Value));
	}

	void InjectBool(UEnhancedPlayerInput* PlayerInput, const UInputAction* Action, bool bValue)
	{
		PlayerInput->InjectInputForAction(Action, FInputActionValue(bValue));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSimInputControlHelpers, "SimInput.ControlHelpers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FSimInputControlHelpers::RunTest(const FString& Parameters)
{
	UEnhancedPlayerInput* PlayerInput = NewObject<UEnhancedPlayerInput>(GetTransientPackage());
	UEnhancedInputComponent* Input = NewObject<UEnhancedInputComponent>(GetTransientPackage());
	if (!PlayerInput || !Input)
	{
		AddError(TEXT("Failed to create an Enhanced Input player and component."));
		return false;
	}
	PlayerInput->AddToRoot();
	Input->AddToRoot();

	UInputAction* Axis = MakeAction(EInputActionValueType::Axis1D, TEXT("TestControlAxis"));
	UInputAction* Slew = MakeAction(EInputActionValueType::Axis1D, TEXT("TestControlSlew"));
	UInputAction* PressAction = MakeAction(EInputActionValueType::Boolean, TEXT("TestControlPress"));
	UInputAction* ToggleAction = MakeAction(EInputActionValueType::Boolean, TEXT("TestControlToggle"));
	UInputAction* DetentAxis = MakeAction(EInputActionValueType::Axis1D, TEXT("TestDetentAxis"));
	UInputAction* DetentStep = MakeAction(EInputActionValueType::Axis1D, TEXT("TestDetentStep"));

	bool bOk = true;
	float DualSeen = 0.0f;
	FDualInputControlAxis Dual(Axis, Slew, -1.0f, 1.0f, 1.0f);
	Dual.Connect(Input, [&DualSeen](float Value) { DualSeen = Value; });
	bOk &= TestEqual(TEXT("Axis, slew, slew-completed, and slew-canceled each bind one event"), Input->GetActionEventBindings().Num(), 4);

	Inject(PlayerInput, Axis, 4.0f);
	Pump(PlayerInput, Input, 0.016f);
	bOk &= TestEqual(TEXT("Axis input is clamped to MaxValue"), Dual.FinalValue, 1.0f);
	bOk &= TestEqual(TEXT("Axis callback receives the clamped value"), DualSeen, 1.0f);

	Inject(PlayerInput, Axis, -0.25f);
	Pump(PlayerInput, Input, 0.016f);
	bOk &= TestEqual(TEXT("Axis input replaces the current value"), Dual.FinalValue, -0.25f);

	const float BeforeSlew = Dual.FinalValue;
	Inject(PlayerInput, Slew, 1.0f);
	Pump(PlayerInput, Input, 0.016f);
	FPlatformProcess::Sleep(0.2f);
	Inject(PlayerInput, Slew, 1.0f);
	Pump(PlayerInput, Input, 0.016f);
	const float SlewDelta = Dual.FinalValue - BeforeSlew;
	bOk &= TestTrue(TEXT("Held slew increases the value over time"), SlewDelta > 0.05f && SlewDelta < 0.6f);

	// The integrator must reset when the press ends, so a long gap between two
	// presses is not applied as a single step on the next press.
	Inject(PlayerInput, Slew, 1.0f);
	Pump(PlayerInput, Input, 0.016f);
	Pump(PlayerInput, Input, 0.016f); // No injected value: the press completes here.
	FPlatformProcess::Sleep(0.5f);
	const float BeforeGapPress = Dual.FinalValue;
	Inject(PlayerInput, Slew, 1.0f);
	Pump(PlayerInput, Input, 0.016f);
	bOk &= TestEqual(TEXT("A re-press after a gap does not ingest the gap"), Dual.FinalValue, BeforeGapPress);

	Dual.Disconnect();
	const float AfterDisconnect = Dual.FinalValue;
	Inject(PlayerInput, Axis, 0.5f);
	Pump(PlayerInput, Input, 0.016f);
	bOk &= TestEqual(TEXT("Disconnect stops further axis updates"), Dual.FinalValue, AfterDisconnect);
	bOk &= TestEqual(TEXT("Disconnect removes the bindings"), Input->GetActionEventBindings().Num(), 0);

	bool bPressed = false;
	int32 PressEdges = 0;
	// Note: the ETriggerEvent::Canceled bindings (press reports release, toggle
	// and detents rearm) have no automation coverage here. InjectInputForAction
	// always ends actions with Completed; raising Canceled requires a trigger
	// configuration with real hold timing, e.g. a Hold trigger released before
	// its threshold. Verify those paths by hand in the PIE harness.
	FPressInputControlAction Press(PressAction);
	Press.Connect(Input, [&bPressed, &PressEdges](bool bDown)
	{
		bPressed = bDown;
		++PressEdges;
	});
	InjectBool(PlayerInput, PressAction, true);
	Pump(PlayerInput, Input, 0.016f);
	bOk &= TestTrue(TEXT("Press reports held"), bPressed);
	Pump(PlayerInput, Input, 0.016f);
	bOk &= TestTrue(TEXT("Releasing the press reports up"), !bPressed);
	bOk &= TestEqual(TEXT("Press fires on the down and the up"), PressEdges, 2);
	Press.Disconnect();

	int32 Toggles = 0;
	FToggleInputControlAction Toggle(ToggleAction);
	Toggle.Connect(Input, [&Toggles]() { ++Toggles; });
	InjectBool(PlayerInput, ToggleAction, true);
	Pump(PlayerInput, Input, 0.016f);
	InjectBool(PlayerInput, ToggleAction, true);
	Pump(PlayerInput, Input, 0.016f);
	bOk &= TestEqual(TEXT("Holding toggle does not repeat"), Toggles, 1);
	Pump(PlayerInput, Input, 0.016f);
	InjectBool(PlayerInput, ToggleAction, true);
	Pump(PlayerInput, Input, 0.016f);
	bOk &= TestEqual(TEXT("The next press toggles again"), Toggles, 2);
	Toggle.Disconnect();

	int32 DetentSteps = 0;
	FDualInputControlAxisWithDetents Detents(DetentAxis, DetentStep, { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f });
	Detents.Connect(Input, [&DetentSteps](float) { ++DetentSteps; });
	Inject(PlayerInput, DetentStep, 1.0f);
	Pump(PlayerInput, Input, 0.016f);
	bOk &= TestEqual(TEXT("Positive step moves to the next detent"), Detents.FinalValue, 0.25f);
	Inject(PlayerInput, DetentStep, 1.0f);
	Pump(PlayerInput, Input, 0.016f);
	bOk &= TestEqual(TEXT("A second trigger while held does not step again"), Detents.FinalValue, 0.25f);
	Pump(PlayerInput, Input, 0.016f);
	Inject(PlayerInput, DetentStep, 1.0f);
	Pump(PlayerInput, Input, 0.016f);
	bOk &= TestEqual(TEXT("Releasing rearms the next detent step"), Detents.FinalValue, 0.5f);

	Inject(PlayerInput, DetentAxis, 0.8f);
	Pump(PlayerInput, Input, 0.016f);
	bOk &= TestEqual(TEXT("Axis input writes through without snapping"), Detents.FinalValue, 0.8f);
	Pump(PlayerInput, Input, 0.016f);
	Inject(PlayerInput, DetentStep, 1.0f);
	Pump(PlayerInput, Input, 0.016f);
	bOk &= TestEqual(TEXT("The next step lands on the following detent"), Detents.FinalValue, 1.0f);
	Pump(PlayerInput, Input, 0.016f);
	Inject(PlayerInput, DetentStep, 1.0f);
	Pump(PlayerInput, Input, 0.016f);
	bOk &= TestEqual(TEXT("Stepping past the last detent stays there"), Detents.FinalValue, 1.0f);
	bOk &= TestTrue(TEXT("Detent callbacks ran"), DetentSteps >= 4);
	Detents.Disconnect();

	Input->RemoveFromRoot();
	PlayerInput->RemoveFromRoot();
	return bOk;
}

#endif
