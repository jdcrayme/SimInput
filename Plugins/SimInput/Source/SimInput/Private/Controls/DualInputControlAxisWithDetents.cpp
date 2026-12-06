// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#include "Controls/DualInputControlAxisWithDetents.h"

#include "EnhancedInputComponent.h"

void FDualInputControlAxisWithDetents::Connect(TWeakObjectPtr<UEnhancedInputComponent> EnhancedInputComponent, TFunction<void(float)> Callback)
{
	if (Detents.Num() < 2)
	{
		UE_LOG(LogTemp, Warning, TEXT("FDualInputControlAxisWithDetents needs at least two detents (found %d); using MinValue..MaxValue instead."), Detents.Num());
		Detents = { MinValue, MaxValue };
	}
	Detents.Sort();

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
				ActionValue = Value.Get<float>();
				if (ActionValue == 0.0f)
				{
					bActionProcessed = false;
					return;
				}
				if (bActionProcessed)
				{
					return;
				}
				bActionProcessed = true;

				const float Current = FinalValue;
				// Positive values step up and negated values step down.
				// At either end of the scale, stay put.
				if (ActionValue > 0.0f)
				{
					FinalValue = MaxValue;
					for (float Detent : Detents)
					{
						if (Detent > Current + KINDA_SMALL_NUMBER)
						{
							FinalValue = Detent;
							break;
						}
					}
				}
				else
				{
					FinalValue = MinValue;
					for (int32 Index = Detents.Num() - 1; Index >= 0; --Index)
					{
						if (Detents[Index] < Current - KINDA_SMALL_NUMBER)
						{
							FinalValue = Detents[Index];
							break;
						}
					}
				}
				FinalValue = FMath::Clamp(FinalValue, MinValue, MaxValue);
				Callback(FinalValue);
			});

		// A mapping without InputTriggerDown fires Triggered every frame while held
		// and never with a zero value, so Triggered alone cannot rearm the step.
		ActionCompletedBindingHandle = PinnedInputComponent->BindActionValueLambda(InputAction, ETriggerEvent::Completed,
			[this](const FInputActionValue& Value)
			{
				bActionProcessed = false;
			});

		// Canceled presses never fire Completed; rearm so the next real press
		// can step again.
		ActionCanceledBindingHandle = PinnedInputComponent->BindActionValueLambda(InputAction, ETriggerEvent::Canceled,
			[this](const FInputActionValue& Value)
			{
				bActionProcessed = false;
			});
	}
}

void FDualInputControlAxisWithDetents::Disconnect()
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
	bActionProcessed = false;
}
