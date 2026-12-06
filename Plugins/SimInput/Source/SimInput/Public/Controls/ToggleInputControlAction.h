// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "Templates/Function.h"
#include "ToggleInputControlAction.generated.h"

class UEnhancedInputComponent;

/**
 * Digital action that fires Callback once per press.
 * Holding the key does not repeat. Releasing arms the next press.
 */
USTRUCT(BlueprintType)
struct SIMINPUT_API FToggleInputControlAction
{
	GENERATED_BODY()

	FToggleInputControlAction() {}
	~FToggleInputControlAction() { Disconnect(); }

	explicit FToggleInputControlAction(UInputAction* Action)
	{
		InputAction = Action;
	}

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> InputAction = nullptr;

	void Connect(TWeakObjectPtr<UEnhancedInputComponent> EnhancedInputComponent, TFunction<void()> Callback);
	void Disconnect();

private:
	TWeakObjectPtr<UEnhancedInputComponent> ConnectedEnhancedInputComponent;
	TOptional<FInputBindingHandle> ActionBindingHandle1;
	TOptional<FInputBindingHandle> ActionBindingHandle2;
	TOptional<FInputBindingHandle> ActionCanceledBindingHandle;
	bool bActionStarted = false;
};
