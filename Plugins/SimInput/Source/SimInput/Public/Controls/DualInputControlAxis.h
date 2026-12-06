// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "Templates/Function.h"
#include "DualInputControlAxis.generated.h"

class UEnhancedInputComponent;

/**
 * Continuous axis plus a held action that slews the same value.
 * The axis wins whenever it reports a value. The action adds
 * (held value * dt / FullChangeDurationSec), clamped to MinValue..MaxValue.
 * Connect invokes Callback with the updated value.
 */
USTRUCT(BlueprintType)
struct SIMINPUT_API FDualInputControlAxis
{
	GENERATED_BODY()

	FDualInputControlAxis() {}
	~FDualInputControlAxis() { Disconnect(); }

	FDualInputControlAxis(UInputAction* Axis, UInputAction* Action, float Min = -1.0f, float Max = 1.0f, float ChangeDurationSec = 5.0f)
	{
		InputAxis = Axis;
		InputAction = Action;
		MinValue = Min;
		MaxValue = Max;
		FullChangeDurationSec = ChangeDurationSec;
	}

	/** Seconds for the action to slew across the full MinValue..MaxValue range. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Control")
	float FullChangeDurationSec = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Control")
	float MinValue = -1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Control")
	float MaxValue = 1.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Control")
	float FinalValue = 0.0f;

	/** Continuous axis, for example a stick. */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> InputAxis = nullptr;

	/** Signed axis held to slew. Positive increases, negative decreases. */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> InputAction = nullptr;

	void Connect(TWeakObjectPtr<UEnhancedInputComponent> EnhancedInputComponent, TFunction<void(float)> Callback);
	void Disconnect();

private:
	TWeakObjectPtr<UEnhancedInputComponent> ConnectedEnhancedInputComponent;

	float AxisValue = 0.0f;
	float ActionValue = 0.0f;
	double LastActionTime = -1.0;

	TOptional<FInputBindingHandle> AxisBindingHandle;
	TOptional<FInputBindingHandle> ActionBindingHandle;
	TOptional<FInputBindingHandle> ActionCompletedBindingHandle;
	TOptional<FInputBindingHandle> ActionCanceledBindingHandle;
};
