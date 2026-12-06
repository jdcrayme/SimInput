// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#include "Controls/DualInputControlAxis.h"

#include "EnhancedInputComponent.h"

namespace
{
	// A single hitched frame must not slew the value by seconds' worth of travel.
	constexpr double MaxSlewDeltaSeconds = 0.25;
}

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
					DeltaSeconds = FMath::Min(CurrentTime - LastActionTime, MaxSlewDeltaSeconds);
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

		// The integrator resets whenever the press ends (Completed, or Canceled for
		// triggers that can cancel mid-press). Without this, the first Triggered of
		// the next press ingests the whole gap between presses as one giant step.
		auto ResetSlewIntegrator = [this](const FInputActionValue&)
		{
			LastActionTime = -1.0;
		};
		ActionCompletedBindingHandle = PinnedInputComponent->BindActionValueLambda(InputAction, ETriggerEvent::Completed, ResetSlewIntegrator);
		ActionCanceledBindingHandle = PinnedInputComponent->BindActionValueLambda(InputAction, ETriggerEvent::Canceled, ResetSlewIntegrator);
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
		if (ActionCompletedBindingHandle.IsSet())
		{
			PinnedInputComponent->RemoveBinding(ActionCompletedBindingHandle.GetValue());
		}
		if (ActionCanceledBindingHandle.IsSet())
		{
			PinnedInputComponent->RemoveBinding(ActionCanceledBindingHandle.GetValue());
		}
	}

	AxisBindingHandle.Reset();
	ActionBindingHandle.Reset();
	ActionCompletedBindingHandle.Reset();
	ActionCanceledBindingHandle.Reset();
	ConnectedEnhancedInputComponent.Reset();
	LastActionTime = -1.0;
}
