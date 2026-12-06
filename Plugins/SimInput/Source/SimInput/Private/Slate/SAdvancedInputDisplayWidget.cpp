
// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#include "Slate/SAdvancedInputDisplayWidget.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"


void SAdvancedInputKeySelector::Construct(const FArguments& InArgs)
{
	SelectedKey = InArgs._SelectedKey;
	KeySelectionText = InArgs._KeySelectionText;
	NoKeySpecifiedText = InArgs._NoKeySpecifiedText;
	OnKeySelected = InArgs._OnKeySelected;
	OnIsSelectingKeyChanged = InArgs._OnIsSelectingKeyChanged;
	bAllowModifierKeys = InArgs._AllowModifierKeys;
	bAllowGamepadKeys = InArgs._AllowGamepadKeys;
	bEscapeCancelsSelection = InArgs._EscapeCancelsSelection;
	EscapeKeys = InArgs._EscapeKeys;
	bIsFocusable = InArgs._IsFocusable;

	bIsSelectingKey = false;

	ChildSlot
		[
			SAssignNew(Button, SButton)
				.ButtonStyle(InArgs._ButtonStyle)
				.IsFocusable(bIsFocusable)
				.OnClicked(this, &SAdvancedInputKeySelector::OnClicked)
				[
					SAssignNew(TextBlock, STextBlock)
						.Text(this, &SAdvancedInputKeySelector::GetSelectedKeyText)
						.TextStyle(InArgs._TextStyle)
						.Margin(Margin)
						.Justification(ETextJustify::Center)
				]
		];
}

FText SAdvancedInputKeySelector::GetSelectedKeyText() const
{
	if (bIsSelectingKey)
	{
		// While capturing an analog axis, preview the current best-guess key
		// instead of the static "..." placeholder.
		if (!AnalogPreviewText.IsEmpty())
		{
			return AnalogPreviewText;
		}
		return KeySelectionText;
	}
	else if (SelectedKey.IsSet())
	{
		if (SelectedKey.Get().Key.IsValid())
		{
			// If the key in the chord is a modifier key, print it's display name directly since the FInputChord
					// displays these as empty text.
			return SelectedKey.Get().Key.IsModifierKey()
				? SelectedKey.Get().Key.GetDisplayName()
				: SelectedKey.Get().GetInputText();
		}
	}
	return NoKeySpecifiedText;
}

FInputChord SAdvancedInputKeySelector::GetSelectedKey() const
{
	return SelectedKey.IsSet() ? SelectedKey.Get() : EKeys::Invalid;
}

void SAdvancedInputKeySelector::SetSelectedKey(TAttribute<FInputChord> InSelectedKey)
{
	if (SelectedKey.IdenticalTo(InSelectedKey) == false)
	{
		SelectedKey = InSelectedKey;
		OnKeySelected.ExecuteIfBound(SelectedKey.IsSet() ? SelectedKey.Get() : FInputChord(EKeys::Invalid));
	}
}

FMargin SAdvancedInputKeySelector::GetMargin() const
{
	return Margin.Get();
}

void SAdvancedInputKeySelector::SetMargin(TAttribute<FMargin> InMargin)
{
	Margin = InMargin;
}

void SAdvancedInputKeySelector::SetButtonStyle(const FButtonStyle* ButtonStyle)
{
	if (Button.IsValid())
	{
		Button->SetButtonStyle(ButtonStyle);
	}
}

void SAdvancedInputKeySelector::SetTextStyle(const FTextBlockStyle* InTextStyle)
{
	if (TextBlock.IsValid())
	{
		TextBlock->SetTextStyle(InTextStyle);
	}
}

FReply SAdvancedInputKeySelector::OnClicked()
{
	if (bIsSelectingKey == false)
	{
		SetIsSelectingKey(true);
		return FReply::Handled()
			.SetUserFocus(SharedThis(this), EFocusCause::SetDirectly);
	}
	return FReply::Handled();
}

void SAdvancedInputKeySelector::SelectKey(FKey Key, bool bShiftDown, bool bControllDown, bool bAltDown, bool bCommandDown)
{
	FInputChord NewSelectedKey = bAllowModifierKeys
		? FInputChord(Key, bShiftDown, bControllDown, bAltDown, bCommandDown)
		: FInputChord(Key);
	if (SelectedKey.IsBound() == false)
	{
		SelectedKey.Set(NewSelectedKey);
	}
	OnKeySelected.ExecuteIfBound(NewSelectedKey);
}

void SAdvancedInputKeySelector::SetIsSelectingKey(bool bInIsSelectingKey)
{
	if (bIsSelectingKey != bInIsSelectingKey)
	{
		bIsSelectingKey = bInIsSelectingKey;
		if (!bIsSelectingKey)
		{
			// Every exit path (selection, Escape, focus loss, mouse click)
			// clears the analog capture history so a stale spread can never
			// leak into the next listen session.
			AxisMap.Reset();
			AnalogPreviewText = FText::GetEmpty();
		}
		// Prevents certain inputs from being consumed by the button
		if (Button.IsValid())
		{
			Button->SetEnabled(!bIsSelectingKey);
		}
		OnIsSelectingKeyChanged.ExecuteIfBound();
	}
}

bool SAdvancedInputKeySelector::IsEscapeKey(const FKey& InKey) const
{
	return EscapeKeys.Contains(InKey);
}

FReply SAdvancedInputKeySelector::OnAnalogValueChanged(const FGeometry& MyGeometry, const FAnalogInputEvent& InAnalogInputEvent)
{
	// Gamepad analog keys follow the same bAllowGamepadKeys filter as button presses.
	if (!bIsSelectingKey || (InAnalogInputEvent.GetKey().IsGamepadKey() && !bAllowGamepadKeys))
	{
		return FReply::Unhandled();
	}

	// Map of axis excursions so we can see which axis has moved the most.
	const FKey EventKey = InAnalogInputEvent.GetKey();
	const float EventValue = InAnalogInputEvent.GetAnalogValue();

	if (FVector* AxisState = AxisMap.Find(EventKey))
	{
		AxisState->X = EventValue;                                   // current
		AxisState->Y = FMath::Min(AxisState->Y, EventValue); // min
		AxisState->Z = FMath::Max(AxisState->Z, EventValue); // max
	}
	else
	{
		AxisMap.Add(EventKey, FVector(EventValue, EventValue, EventValue));
	}

	FKey BestGuessKey;
	float BestGuessSpread = 0.0f;
	for (const TPair<FKey, FVector>& Axis : AxisMap)
	{
		const float Spread = FMath::Abs(Axis.Value.Y - Axis.Value.Z);
		if (Spread > BestGuessSpread)
		{
			BestGuessSpread = Spread;
			BestGuessKey = Axis.Key;
		}
	}

	if (BestGuessSpread > 0.3f)
	{
		SelectKey(BestGuessKey, false, false, false, false);
		SetIsSelectingKey(false); // Also clears AxisMap and the preview text.
		return FReply::Handled();
	}

	if (BestGuessSpread > 0.0f)
	{
		// Live preview of the current best guess. The text block's text is a
		// bound attribute (GetSelectedKeyText), so the preview has to go
		// through that getter - a direct SetText would be shadowed by it.
		AnalogPreviewText = FText::FromString(BestGuessKey.ToString());
	}

	return FReply::Handled();
}

FReply SAdvancedInputKeySelector::OnPreviewKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	if (bIsSelectingKey && (bAllowGamepadKeys || InKeyEvent.GetKey().IsGamepadKey() == false))
	{
		// While selecting keys handle all key downs to prevent contained controls from
		// interfering with key selection.
		return FReply::Handled();
	}
	return SCompoundWidget::OnPreviewKeyDown(MyGeometry, InKeyEvent);
}

FReply SAdvancedInputKeySelector::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	if (!bIsSelectingKey)
	{
		if (SelectedKey.IsSet() && SelectedKey.Get().Key.IsValid() && (bAllowGamepadKeys && InKeyEvent.GetKey() == EKeys::Gamepad_FaceButton_Left))
		{
			SetSelectedKey(FInputChord());
			return FReply::Handled();
		}
		else if (Button.IsValid())
		{
			return Button->OnKeyDown(MyGeometry, InKeyEvent);
		}
	}
	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

FReply SAdvancedInputKeySelector::OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	FKey KeyUp = InKeyEvent.GetKey();
	EModifierKey::Type ModifierKey = EModifierKey::FromBools(
		InKeyEvent.IsControlDown() && KeyUp != EKeys::LeftControl && KeyUp != EKeys::RightControl,
		InKeyEvent.IsAltDown() && KeyUp != EKeys::LeftAlt && KeyUp != EKeys::RightAlt,
		InKeyEvent.IsShiftDown() && KeyUp != EKeys::LeftShift && KeyUp != EKeys::RightShift,
		InKeyEvent.IsCommandDown() && KeyUp != EKeys::LeftCommand && KeyUp != EKeys::RightCommand);

	// Don't allow chords consisting of just modifier keys.
	if (bIsSelectingKey && (bAllowGamepadKeys || KeyUp.IsGamepadKey() == false) && (KeyUp.IsModifierKey() == false || ModifierKey == EModifierKey::None))
	{
		SetIsSelectingKey(false);

		if (bEscapeCancelsSelection && (KeyUp == EKeys::Escape || IsEscapeKey(KeyUp)))
		{
			return FReply::Handled();
		}

		SelectKey(
			KeyUp,
			ModifierKey == EModifierKey::Shift,
			ModifierKey == EModifierKey::Control,
			ModifierKey == EModifierKey::Alt,
			ModifierKey == EModifierKey::Command);
		return FReply::Handled();
	}
	else if (!bIsSelectingKey && Button.IsValid())
	{
		return Button->OnKeyUp(MyGeometry, InKeyEvent);
	}

	return SCompoundWidget::OnKeyUp(MyGeometry, InKeyEvent);
}

FReply SAdvancedInputKeySelector::OnPreviewMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (bIsSelectingKey)
	{
		SetIsSelectingKey(false);
		// TODO: Add options for enabling mouse modifiers.
		SelectKey(MouseEvent.GetEffectingButton(), false, false, false, false);
		return FReply::Handled();
	}
	return SCompoundWidget::OnPreviewMouseButtonDown(MyGeometry, MouseEvent);
}

FReply SAdvancedInputKeySelector::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (!bIsSelectingKey && SelectedKey.IsSet() && SelectedKey.Get().Key.IsValid() && MouseEvent.IsMouseButtonDown(EKeys::RightMouseButton))
	{
		SetSelectedKey(FInputChord());
		return FReply::Handled();
	}
	return SCompoundWidget::OnMouseButtonDown(MyGeometry, MouseEvent);
}

FNavigationReply SAdvancedInputKeySelector::OnNavigation(const FGeometry& MyGeometry, const FNavigationEvent& InNavigationEvent)
{
	if (Button.IsValid())
	{
		return Button->OnNavigation(MyGeometry, InNavigationEvent);
	}

	return SCompoundWidget::OnNavigation(MyGeometry, InNavigationEvent);
}

void SAdvancedInputKeySelector::OnFocusLost(const FFocusEvent& InFocusEvent)
{
	if (bIsSelectingKey)
	{
		SetIsSelectingKey(false);
	}
}

void SAdvancedInputKeySelector::SetTextBlockVisibility(EVisibility InVisibility)
{
	if (TextBlock.IsValid())
	{
		TextBlock->SetVisibility(InVisibility);
	}
}
