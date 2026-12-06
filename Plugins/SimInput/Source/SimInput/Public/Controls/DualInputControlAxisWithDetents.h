// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "Templates/Function.h"
#include "DualInputControlAxisWithDetents.generated.h"

class UEnhancedInputComponent;

/**
 * Continuous axis plus a one-shot step between Detents.
 * Axis input writes FinalValue directly (clamped to MinValue..MaxValue).
 * A positive action value steps to the next higher detent; a negative value
 * steps to the next lower one. The step rearms when the action completes.
 */
USTRUCT(BlueprintType)
struct SIMINPUT_API FDualInputControlAxisWithDetents
{
	GENERATED_BODY()

	FDualInputControlAxisWithDetents() {}
	~FDualInputControlAxisWithDetents() { Disconnect(); }

	FDualInputControlAxisWithDetents(UInputAction* Axis, UInputAction* Action, TArray<float> AxisDetents = { 0.0f, 1.0f })
	{
		InputAxis = Axis;
		InputAction = Action;
		Detents = MoveTemp(AxisDetents);
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Control")
	TArray<float> Detents = { 0.0f, 1.0f };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Control")
	float MinValue = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Control")
	float MaxValue = 1.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Control")
	float FinalValue = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> InputAxis = nullptr;

	/** Signed axis. Positive steps up one detent, negative steps down one. */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> InputAction = nullptr;

	void Connect(TWeakObjectPtr<UEnhancedInputComponent> EnhancedInputComponent, TFunction<void(float)> Callback);
	void Disconnect();

private:
	TWeakObjectPtr<UEnhancedInputComponent> ConnectedEnhancedInputComponent;

	float AxisValue = 0.0f;
	float ActionValue = 0.0f;
	bool bActionProcessed = false;

	TOptional<FInputBindingHandle> AxisBindingHandle;
	TOptional<FInputBindingHandle> ActionBindingHandle;
	TOptional<FInputBindingHandle> ActionCompletedBindingHandle;
	TOptional<FInputBindingHandle> ActionCanceledBindingHandle;
};
