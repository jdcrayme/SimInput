// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#include "Controls/PressInputControlAction.h"

#include "EnhancedInputComponent.h"

void FPressInputControlAction::Connect(TWeakObjectPtr<UEnhancedInputComponent> EnhancedInputComponent, TFunction<void(bool)> Callback)
{
	if (!EnhancedInputComponent.IsValid())
	{
		return;
	}

	Disconnect();
	ConnectedEnhancedInputComponent = EnhancedInputComponent;

	UEnhancedInputComponent* PinnedInputComponent = ConnectedEnhancedInputComponent.Get();
	if (!InputAction)
	{
		return;
	}

	ActionBindingHandle1 = PinnedInputComponent->BindActionValueLambda(InputAction, ETriggerEvent::Started,
		[this, Callback](const FInputActionValue& Value)
		{
			if (!bActionStarted)
			{
				bActionStarted = true;
				Callback(true);
			}
		});

	ActionBindingHandle2 = PinnedInputComponent->BindActionValueLambda(InputAction, ETriggerEvent::Completed,
		[this, Callback](const FInputActionValue& Value)
		{
			bActionStarted = false;
			Callback(false);
		});

	// A canceled press (chord broken mid-hold, hold trigger released before its
	// threshold, ...) never fires Completed. Report the release here so a
	// consumer is not left thinking the control is still held down.
	ActionCanceledBindingHandle = PinnedInputComponent->BindActionValueLambda(InputAction, ETriggerEvent::Canceled,
		[this, Callback](const FInputActionValue& Value)
		{
			if (bActionStarted)
			{
				bActionStarted = false;
				Callback(false);
			}
		});
}

void FPressInputControlAction::Disconnect()
{
	if (UEnhancedInputComponent* PinnedInputComponent = ConnectedEnhancedInputComponent.Get())
	{
		if (ActionBindingHandle1.IsSet())
		{
			PinnedInputComponent->RemoveBinding(ActionBindingHandle1.GetValue());
		}
		if (ActionBindingHandle2.IsSet())
		{
			PinnedInputComponent->RemoveBinding(ActionBindingHandle2.GetValue());
		}
		if (ActionCanceledBindingHandle.IsSet())
		{
			PinnedInputComponent->RemoveBinding(ActionCanceledBindingHandle.GetValue());
		}
	}

	ActionBindingHandle1.Reset();
	ActionBindingHandle2.Reset();
	ActionCanceledBindingHandle.Reset();
	ConnectedEnhancedInputComponent.Reset();
	bActionStarted = false;
}
