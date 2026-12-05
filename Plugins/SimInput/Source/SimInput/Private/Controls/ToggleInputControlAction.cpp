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
	}

	ActionBindingHandle1.Reset();
	ActionBindingHandle2.Reset();
	ConnectedEnhancedInputComponent.Reset();
	bActionStarted = false;
}
