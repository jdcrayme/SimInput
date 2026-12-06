// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#include "SimInputDevControlDemo.h"

#include "EnhancedInputComponent.h"

void USimInputDevControlDemo::Bind(UEnhancedInputComponent* Input, const FSimInputDevControlActions& Actions)
{
	DualAxis.Disconnect();
	Press.Disconnect();
	Toggle.Disconnect();
	Detents.Disconnect();
	bPressed = false;
	bToggled = false;

	if (!Input)
	{
		return;
	}

	DualAxis = FDualInputControlAxis(Actions.Axis, Actions.Slew, -1.0f, 1.0f, 2.0f);
	DualAxis.Connect(Input, [](float) {});

	Press = FPressInputControlAction(Actions.Press);
	Press.Connect(Input, [this](bool bDown)
	{
		bPressed = bDown;
	});

	Toggle = FToggleInputControlAction(Actions.Toggle);
	Toggle.Connect(Input, [this]()
	{
		bToggled = !bToggled;
	});

	Detents = FDualInputControlAxisWithDetents(Actions.DetentAxis, Actions.DetentStep, { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f });
	Detents.Connect(Input, [](float) {});
}
