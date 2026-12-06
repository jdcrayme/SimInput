// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#include "Controls/ToggleInputControlAction.h"

#include "EnhancedInputComponent.h"

void FToggleInputControlAction::Connect(TWeakObjectPtr<UEnhancedInputComponent> EnhancedInputComponent, TFunction<void()> Callback)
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

	ActionBindingHandle1 = PinnedInputComponent->BindActionValueLambda(InputAction, ETriggerEvent::Triggered,
		[this, Callback](const FInputActionValue& Value)
		{
			if (!bActionStarted)
			{
				bActionStarted = true;
				Callback();
			}
		});

	ActionBindingHandle2 = PinnedInputComponent->BindActionValueLambda(InputAction, ETriggerEvent::Completed,
		[this](const FInputActionValue& Value)
		{
			bActionStarted = false;
		});

	// Canceled presses (chord broken mid-hold, hold trigger released early,
	// ...) never fire Completed. Rearm without toggling: the gesture did not
	// finish, so it must not count as a tap.
	ActionCanceledBindingHandle = PinnedInputComponent->BindActionValueLambda(InputAction, ETriggerEvent::Canceled,
		[this](const FInputActionValue& Value)
		{
			bActionStarted = false;
		});
}

void FToggleInputControlAction::Disconnect()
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
