// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AdvancedInputKeySelector.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SWindow.h"

namespace
{
	FKeyEvent MakeKeyEvent(const FKey& Key, bool bShift = false, bool bCtrl = false, bool bAlt = false, bool bCmd = false)
	{
		const FModifierKeysState Modifiers(bShift, false, bCtrl, false, bAlt, false, bCmd, false, false);
		return FKeyEvent(Key, Modifiers, 0u, false, 0u, 0u);
	}

	FPointerEvent MakePointerEvent(const FKey& Button)
	{
		TSet<FKey> Pressed;
		Pressed.Add(Button);
		return FPointerEvent(0u, FVector2f::ZeroVector, FVector2f::ZeroVector, Pressed, Button, 0.f, FModifierKeysState());
	}

	struct FKeySelectorDriver
	{
		UAdvancedInputKeySelector* Widget = nullptr;
		TSharedPtr<SWidget> Slate;
		TSharedPtr<SWindow> Window;

		bool Open(bool bAllowModifiers, bool bAllowGamepad)
		{
			Widget = NewObject<UAdvancedInputKeySelector>(GetTransientPackage());
			Widget->SetAllowModifierKeys(bAllowModifiers);
			Widget->SetAllowGamepadKeys(bAllowGamepad);
			Slate = Widget->TakeWidget();
			return Widget && Slate.IsValid();
		}

		void Close()
		{
			if (Window.IsValid() && FSlateApplication::IsInitialized())
			{
				FSlateApplication::Get().RequestDestroyWindow(Window.ToSharedRef());
				Window.Reset();
			}
		}

		bool ShowInWindow()
		{
			if (!FSlateApplication::IsInitialized() || !Slate.IsValid())
			{
				return false;
			}
			Window = SNew(SWindow).ClientSize(FVector2D(320.0, 80.0)).SupportsMaximize(false).SupportsMinimize(false);
			Window->SetContent(Slate.ToSharedRef());
			FSlateApplication::Get().AddWindow(Window.ToSharedRef(), true);
			FSlateApplication::Get().SetKeyboardFocus(Slate, EFocusCause::SetDirectly);
			return true;
		}

		bool BeginListen()
		{
			const FGeometry Geometry;
			Slate->OnKeyDown(Geometry, MakeKeyEvent(EKeys::SpaceBar));
			Slate->OnKeyUp(Geometry, MakeKeyEvent(EKeys::SpaceBar));
			return Widget->GetIsSelectingKey();
		}

		void KeyUp(const FKey& Key, bool bShift = false, bool bCtrl = false, bool bAlt = false, bool bCmd = false)
		{
			Slate->OnKeyUp(FGeometry(), MakeKeyEvent(Key, bShift, bCtrl, bAlt, bCmd));
		}

		void KeyDown(const FKey& Key)
		{
			Slate->OnKeyDown(FGeometry(), MakeKeyEvent(Key));
		}

		void PumpAnalog(const FKey& Key, float Value)
		{
			const FAnalogInputEvent Event(Key, FModifierKeysState(), 0u, false, 0u, 0u, Value);
			FSlateApplication::Get().ProcessAnalogInputEvent(Event);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSimInputKeySelectorKeys, "SimInput.KeySelector.Keys",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSimInputKeySelectorKeys::RunTest(const FString& Parameters)
{
	{
		FKeySelectorDriver Driver;
		TestTrue(TEXT("Keyboard selector built"), Driver.Open(true, false));
		TestTrue(TEXT("Listen mode"), Driver.BeginListen());
		Driver.KeyUp(EKeys::F);
		TestEqual(TEXT("Letter key"), Driver.Widget->GetSelectedKey().Key, EKeys::F);
		TestFalse(TEXT("Listen mode ends"), Driver.Widget->GetIsSelectingKey());
	}
	{
		FKeySelectorDriver Driver;
		Driver.Open(true, false);
		Driver.BeginListen();
		Driver.KeyUp(EKeys::F, true, false, false, false);
		const FInputChord Chord = Driver.Widget->GetSelectedKey();
		TestEqual(TEXT("Chord key"), Chord.Key, EKeys::F);
		TestTrue(TEXT("Chord keeps Shift"), Chord.bShift);
	}
	{
		FKeySelectorDriver Driver;
		Driver.Open(false, false);
		Driver.BeginListen();
		Driver.KeyUp(EKeys::F, true, false, false, false);
		const FInputChord Chord = Driver.Widget->GetSelectedKey();
		TestEqual(TEXT("Key without modifiers"), Chord.Key, EKeys::F);
		TestFalse(TEXT("Shift is dropped"), Chord.bShift);
	}
	{
		FKeySelectorDriver Driver;
		Driver.Open(true, false);
		Driver.Widget->SetSelectedKey(FInputChord(EKeys::A));
		Driver.BeginListen();
		Driver.KeyUp(EKeys::Escape);
		TestEqual(TEXT("Escape keeps the previous key"), Driver.Widget->GetSelectedKey().Key, EKeys::A);
		TestFalse(TEXT("Escape leaves listen mode"), Driver.Widget->GetIsSelectingKey());
	}
	{
		FKeySelectorDriver Driver;
		Driver.Open(true, false);
		Driver.Widget->SetEscapeKeys({ EKeys::F1 });
		Driver.Widget->SetSelectedKey(FInputChord(EKeys::A));
		Driver.BeginListen();
		Driver.KeyUp(EKeys::F1);
		TestEqual(TEXT("Custom escape key cancels"), Driver.Widget->GetSelectedKey().Key, EKeys::A);
		TestFalse(TEXT("Custom escape leaves listen mode"), Driver.Widget->GetIsSelectingKey());
	}
	{
		FKeySelectorDriver Driver;
		Driver.Open(true, false);
		Driver.Widget->SetSelectedKey(FInputChord(EKeys::A));
		Driver.BeginListen();
		Driver.KeyUp(EKeys::Gamepad_FaceButton_Bottom);
		TestEqual(TEXT("Gamepad button ignored by default"), Driver.Widget->GetSelectedKey().Key, EKeys::A);
		TestTrue(TEXT("Still listening after a rejected gamepad button"), Driver.Widget->GetIsSelectingKey());
	}
	{
		FKeySelectorDriver Driver;
		Driver.Open(true, true);
		Driver.BeginListen();
		Driver.KeyUp(EKeys::Gamepad_FaceButton_Bottom);
		TestEqual(TEXT("Gamepad button captured when allowed"), Driver.Widget->GetSelectedKey().Key, EKeys::Gamepad_FaceButton_Bottom);
	}
	{
		FKeySelectorDriver Driver;
		Driver.Open(false, false);
		Driver.BeginListen();
		Driver.Slate->OnPreviewMouseButtonDown(FGeometry(), MakePointerEvent(EKeys::LeftMouseButton));
		TestEqual(TEXT("Mouse button captured"), Driver.Widget->GetSelectedKey().Key, EKeys::LeftMouseButton);
		TestFalse(TEXT("Mouse capture ends listen mode"), Driver.Widget->GetIsSelectingKey());
	}
	{
		FKeySelectorDriver Driver;
		Driver.Open(true, false);
		Driver.Widget->SetSelectedKey(FInputChord(EKeys::A));
		Driver.Slate->OnMouseButtonDown(FGeometry(), MakePointerEvent(EKeys::RightMouseButton));
		TestFalse(TEXT("Right click clears"), Driver.Widget->GetSelectedKey().Key.IsValid());
	}
	{
		FKeySelectorDriver Driver;
		Driver.Open(true, true);
		Driver.Widget->SetSelectedKey(FInputChord(EKeys::A));
		Driver.KeyDown(EKeys::Gamepad_FaceButton_Left);
		TestFalse(TEXT("Face Left clears when gamepad keys are allowed"), Driver.Widget->GetSelectedKey().Key.IsValid());
	}
	{
		FKeySelectorDriver Driver;
		Driver.Open(true, false);
		Driver.Widget->SetSelectedKey(FInputChord(EKeys::A));
		Driver.KeyDown(EKeys::Enter);
		TestEqual(TEXT("Enter does not clear"), Driver.Widget->GetSelectedKey().Key, EKeys::A);
	}
	{
		FKeySelectorDriver Driver;
		Driver.Open(true, false);
		Driver.Widget->SetSelectedKey(FInputChord(EKeys::A));
		Driver.BeginListen();
		Driver.Slate->OnFocusLost(FFocusEvent());
		TestFalse(TEXT("Focus loss ends listen mode"), Driver.Widget->GetIsSelectingKey());
		TestEqual(TEXT("Focus loss keeps the previous key"), Driver.Widget->GetSelectedKey().Key, EKeys::A);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSimInputKeySelectorAnalog, "SimInput.KeySelector.Analog",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSimInputKeySelectorAnalog::RunTest(const FString& Parameters)
{
	if (!FSlateApplication::IsInitialized())
	{
		AddError(TEXT("Slate is not initialized."));
		return false;
	}

	{
		FKeySelectorDriver Driver;
		TestTrue(TEXT("Selector built"), Driver.Open(false, false));
		TestTrue(TEXT("Selector shown"), Driver.ShowInWindow());
		TestTrue(TEXT("Listen mode"), Driver.BeginListen());
		Driver.PumpAnalog(EKeys::Gamepad_RightY, -1.f);
		Driver.PumpAnalog(EKeys::Gamepad_RightY, 1.f);
		TestFalse(TEXT("A full swing selects and leaves listen mode"), Driver.Widget->GetIsSelectingKey());
		Driver.Close();
	}

	{
		FKeySelectorDriver Driver;
		Driver.Open(false, false);
		Driver.ShowInWindow();
		Driver.BeginListen();
		Driver.PumpAnalog(EKeys::Gamepad_LeftX, 0.f);
		Driver.PumpAnalog(EKeys::Gamepad_LeftX, 0.2f);
		TestTrue(TEXT("Spread under 0.3 does not select"), Driver.Widget->GetIsSelectingKey());
		TestFalse(TEXT("No key yet"), Driver.Widget->GetSelectedKey().Key.IsValid());
		Driver.Close();
	}

	{
		FKeySelectorDriver Driver;
		Driver.Open(false, false);
		Driver.ShowInWindow();
		Driver.BeginListen();
		Driver.PumpAnalog(EKeys::Gamepad_LeftX, 0.f);
		Driver.PumpAnalog(EKeys::Gamepad_LeftY, 0.f);
		Driver.PumpAnalog(EKeys::Gamepad_LeftX, 0.2f);
		Driver.PumpAnalog(EKeys::Gamepad_LeftY, 0.8f);
		TestEqual(TEXT("Largest spread wins"), Driver.Widget->GetSelectedKey().Key, EKeys::Gamepad_LeftY);
		TestFalse(TEXT("Analog selection ends listen mode"), Driver.Widget->GetIsSelectingKey());
		Driver.Close();
	}

	{
		// Analog gamepad keys follow bAllowGamepadKeys, like button presses.
		FKeySelectorDriver Driver;
		Driver.Open(false, false);
		Driver.Widget->SetAllowGamepadKeys(false);
		Driver.ShowInWindow();
		Driver.BeginListen();
		Driver.PumpAnalog(EKeys::Gamepad_LeftTriggerAxis, 0.f);
		Driver.PumpAnalog(EKeys::Gamepad_LeftTriggerAxis, 1.f);
		TestTrue(TEXT("Analog capture is blocked while gamepad keys are disallowed"), Driver.Widget->GetIsSelectingKey());

		Driver.Widget->SetAllowGamepadKeys(true);
		Driver.PumpAnalog(EKeys::Gamepad_LeftTriggerAxis, 0.f);
		Driver.PumpAnalog(EKeys::Gamepad_LeftTriggerAxis, 1.f);
		TestEqual(TEXT("Analog capture works once gamepad keys are allowed"), Driver.Widget->GetSelectedKey().Key, EKeys::Gamepad_LeftTriggerAxis);
		TestFalse(TEXT("Analog selection ends listen mode"), Driver.Widget->GetIsSelectingKey());
		Driver.Close();
	}

	{
		// Capture history is per instance and cleared whenever listen mode ends.
		FKeySelectorDriver Driver;
		Driver.Open(false, false);
		Driver.ShowInWindow();
		Driver.BeginListen();
		Driver.PumpAnalog(EKeys::Gamepad_LeftX, 0.f);
		Driver.PumpAnalog(EKeys::Gamepad_LeftX, 0.25f);
		TestTrue(TEXT("Pre-cancel movement stays under the threshold"), Driver.Widget->GetIsSelectingKey());
		Driver.KeyUp(EKeys::Escape);
		TestFalse(TEXT("Escape cancels"), Driver.Widget->GetIsSelectingKey());

		Driver.BeginListen();
		Driver.PumpAnalog(EKeys::Gamepad_LeftX, -0.1f);
		TestTrue(TEXT("A fresh listen session has no stale history"), Driver.Widget->GetIsSelectingKey());
		TestFalse(TEXT("No key is selected from a stale spread"), Driver.Widget->GetSelectedKey().Key.IsValid());
		Driver.Close();
	}
	return true;
}

#endif
