#include "Controls/DualInputControlAxis.h"

#include "EnhancedInputComponent.h"

void FDualInputControlAxis::Connect(TWeakObjectPtr<UEnhancedInputComponent> EnhancedInputComponent, TFunction<void(float)> Callback)
{
	if (!EnhancedInputComponent.IsValid())
	{
		return;
	}

	Disconnect();
	ConnectedEnhancedInputComponent = EnhancedInputComponent;

	UEnhancedInputComponent* PinnedInputComponent = ConnectedEnhancedInputComponent.Get();
	if (InputAxis)
	{
		AxisBindingHandle = PinnedInputComponent->BindActionValueLambda(InputAxis, ETriggerEvent::Triggered,
			[this, Callback](const FInputActionValue& Value)
			{
				AxisValue = Value.Get<float>();
				LastAxisValue = AxisValue;
				FinalValue = FMath::Clamp(AxisValue, MinValue, MaxValue);
				Callback(FinalValue);
			});
	}

	if (InputAction)
	{
		ActionBindingHandle = PinnedInputComponent->BindActionValueLambda(InputAction, ETriggerEvent::Triggered,
			[this, Callback](const FInputActionValue& Value)
			{
				const double CurrentTime = FPlatformTime::Seconds();
				double DeltaSeconds = 0.0;
				if (LastActionTime >= 0.0)
				{
					DeltaSeconds = CurrentTime - LastActionTime;
				}
				LastActionTime = CurrentTime;

				ActionValue = Value.Get<float>();
				if (FullChangeDurationSec > KINDA_SMALL_NUMBER)
				{
					const float DeltaValue = static_cast<float>(DeltaSeconds / FullChangeDurationSec) * ActionValue;
					FinalValue = FMath::Clamp(FinalValue + DeltaValue, MinValue, MaxValue);
				}
				Callback(FinalValue);
			});
	}
}

void FDualInputControlAxis::Disconnect()
{
	if (UEnhancedInputComponent* PinnedInputComponent = ConnectedEnhancedInputComponent.Get())
	{
		if (AxisBindingHandle.IsSet())
		{
			PinnedInputComponent->RemoveBinding(AxisBindingHandle.GetValue());
		}
		if (ActionBindingHandle.IsSet())
		{
			PinnedInputComponent->RemoveBinding(ActionBindingHandle.GetValue());
		}
	}

	AxisBindingHandle.Reset();
	ActionBindingHandle.Reset();
	ConnectedEnhancedInputComponent.Reset();
	LastActionTime = -1.0;
}
