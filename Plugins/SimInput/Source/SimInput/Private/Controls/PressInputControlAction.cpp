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
	}

	ActionBindingHandle1.Reset();
	ActionBindingHandle2.Reset();
	ConnectedEnhancedInputComponent.Reset();
	bActionStarted = false;
}
