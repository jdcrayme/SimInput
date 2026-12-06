// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Controls/DualInputControlAxis.h"
#include "Controls/DualInputControlAxisWithDetents.h"
#include "Controls/PressInputControlAction.h"
#include "Controls/ToggleInputControlAction.h"
#include "SimInputDevMappings.h"
#include "SimInputDevControlDemo.generated.h"

class UEnhancedInputComponent;

/** Binds the shared control helpers and keeps their latest values for the harness. */
UCLASS()
class USimInputDevControlDemo : public UActorComponent
{
	GENERATED_BODY()

public:
	void Bind(UEnhancedInputComponent* Input, const FSimInputDevControlActions& Actions);

	float GetDualAxisValue() const { return DualAxis.FinalValue; }
	float GetDetentValue() const { return Detents.FinalValue; }
	bool IsPressed() const { return bPressed; }
	bool IsToggled() const { return bToggled; }

private:
	UPROPERTY()
	FDualInputControlAxis DualAxis;

	UPROPERTY()
	FPressInputControlAction Press;

	UPROPERTY()
	FToggleInputControlAction Toggle;

	UPROPERTY()
	FDualInputControlAxisWithDetents Detents;

	bool bPressed = false;
	bool bToggled = false;
};
