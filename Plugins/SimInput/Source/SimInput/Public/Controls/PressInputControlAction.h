// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "Templates/Function.h"
#include "PressInputControlAction.generated.h"

class UEnhancedInputComponent;

/**
 * Digital action reported as held or released.
 * Callback receives true on the press and false when the action completes.
 */
USTRUCT(BlueprintType)
struct SIMINPUT_API FPressInputControlAction
{
	GENERATED_BODY()

	FPressInputControlAction() {}
	~FPressInputControlAction() { Disconnect(); }

	explicit FPressInputControlAction(UInputAction* Action)
	{
		InputAction = Action;
	}

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> InputAction = nullptr;

	void Connect(TWeakObjectPtr<UEnhancedInputComponent> EnhancedInputComponent, TFunction<void(bool)> Callback);
	void Disconnect();

private:
	TWeakObjectPtr<UEnhancedInputComponent> ConnectedEnhancedInputComponent;
	TOptional<FInputBindingHandle> ActionBindingHandle1;
	TOptional<FInputBindingHandle> ActionBindingHandle2;
	TOptional<FInputBindingHandle> ActionCanceledBindingHandle;
	bool bActionStarted = false;
};
