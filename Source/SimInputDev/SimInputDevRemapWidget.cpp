// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#include "SimInputDevRemapWidget.h"

#include "AdvancedInputKeySelector.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/GridPanel.h"
#include "Components/GridSlot.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "CustomInputSubsystem.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedPlayerInput.h"
#include "Framework/Commands/InputChord.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "SimInputDevControlDemo.h"
#include "SimInputUserSettings.h"
#include "UObject/UnrealType.h"
#include "UserSettings/EnhancedInputUserSettings.h"

namespace
{
	FString ChordToString(const FInputChord& Chord)
	{
		return Chord.Key.IsValid() ? Chord.GetInputText().ToString() : TEXT("(none)");
	}

	void SetSlotPadding(UVerticalBoxSlot* Slot)
	{
		if (Slot)
		{
			Slot->SetPadding(FMargin(4.f, 2.f));
		}
	}

	UGridSlot* PlaceInGrid(UGridPanel* Grid, UWidget* Widget, int32 Row, int32 Column, int32 ColumnSpan = 1)
	{
		UGridSlot* GridSlot = Grid->AddChildToGrid(Widget, Row, Column);
		if (GridSlot)
		{
			GridSlot->SetPadding(FMargin(8.f, 4.f));
			GridSlot->SetVerticalAlignment(VAlign_Center);
			GridSlot->SetHorizontalAlignment(HAlign_Fill);
			if (ColumnSpan > 1)
			{
				GridSlot->SetColumnSpan(ColumnSpan);
			}
		}
		return GridSlot;
	}
}

void USimInputDevRemapWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// RebuildWidget snapshots the root before NativeConstruct. Building here is what actually gets drawn.
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("HarnessPanel"));
	Panel->SetPadding(FMargin(16.f));
	Panel->SetBrushColor(FLinearColor(0.02f, 0.02f, 0.02f, 0.88f));
	WidgetTree->RootWidget = Panel;

	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("HarnessScroll"));
	Panel->SetContent(Scroll);

	UVerticalBox* Root = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("HarnessRoot"));
	Scroll->AddChild(Root);

	UGridPanel* Grid = WidgetTree->ConstructWidget<UGridPanel>(UGridPanel::StaticClass(), TEXT("HarnessGrid"));
	Grid->SetColumnFill(1, 1.f);
	SetSlotPadding(Root->AddChildToVerticalBox(Grid));

	int32 Row = 0;
	AddColumnHeaders(Grid, Row);
	AddSectionTitle(Grid, Row, TEXT("Capture"));
	AddCaptureRow(Grid, Row, TEXT("Keyboard"), true, false, KeyboardValue)->OnKeySelected.AddDynamic(this, &USimInputDevRemapWidget::OnKeyboardCaptured);
	AddCaptureRow(Grid, Row, TEXT("Chord"), true, false, ChordValue)->OnKeySelected.AddDynamic(this, &USimInputDevRemapWidget::OnChordCaptured);
	AddCaptureRow(Grid, Row, TEXT("Mouse"), false, false, MouseValue)->OnKeySelected.AddDynamic(this, &USimInputDevRemapWidget::OnMouseCaptured);
	AddCaptureRow(Grid, Row, TEXT("Gamepad button"), false, true, GamepadValue)->OnKeySelected.AddDynamic(this, &USimInputDevRemapWidget::OnGamepadCaptured);
	AddCaptureRow(Grid, Row, TEXT("Analog axis"), false, true, AnalogValue)->OnKeySelected.AddDynamic(this, &USimInputDevRemapWidget::OnAnalogCaptured);

	AddSectionTitle(Grid, Row, TEXT("Apply to player mappings"));
	AddApplyRow(Grid, Row, TEXT("Jump (Boolean)"), false, JumpValue)->OnKeySelected.AddDynamic(this, &USimInputDevRemapWidget::OnJumpCaptured);
	AddApplyRow(Grid, Row, TEXT("Throttle (Axis1D)"), true, ThrottleValue)->OnKeySelected.AddDynamic(this, &USimInputDevRemapWidget::OnThrottleCaptured);
	AddApplyRow(Grid, Row, TEXT("Look X (Axis2D)"), true, LookXValue)->OnKeySelected.AddDynamic(this, &USimInputDevRemapWidget::OnLookXCaptured);
	AddApplyRow(Grid, Row, TEXT("Look Y (Axis2D)"), true, LookYValue)->OnKeySelected.AddDynamic(this, &USimInputDevRemapWidget::OnLookYCaptured);

	RefreshAppliedValue(TEXT("Jump"), JumpValue);
	RefreshAppliedValue(TEXT("Throttle"), ThrottleValue);
	RefreshAppliedValue(TEXT("LookX"), LookXValue);
	RefreshAppliedValue(TEXT("LookY"), LookYValue);

	AddSectionTitle(Grid, Row, TEXT("Control helpers"));
	AddReadoutRow(Grid, Row, TEXT("Dual axis"), TEXT("I/K set, hold U/J to slew"), DualValue);
	AddReadoutRow(Grid, Row, TEXT("Press"), TEXT("Hold P"), PressValue);
	AddReadoutRow(Grid, Row, TEXT("Toggle"), TEXT("Tap T"), ToggleValue);
	AddReadoutRow(Grid, Row, TEXT("Detents"), TEXT("V = 1, B = 0, F/G step"), DetentValue);

	auto AddButton = [this, Root](const FString& Label, FName Name, UButton*& OutButton)
	{
		OutButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
		UTextBlock* Caption = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Caption->SetText(FText::FromString(Label));
		OutButton->AddChild(Caption);
		SetSlotPadding(Root->AddChildToVerticalBox(OutButton));
	};

	UButton* SaveButton = nullptr;
	UButton* ReloadButton = nullptr;
	UButton* RegisterButton = nullptr;
	AddButton(TEXT("Save profile"), TEXT("SaveButton"), SaveButton);
	AddButton(TEXT("Reload profile"), TEXT("ReloadButton"), ReloadButton);
	AddButton(TEXT("Register discovered /Game contexts"), TEXT("RegisterButton"), RegisterButton);
	SaveButton->OnClicked.AddDynamic(this, &USimInputDevRemapWidget::OnSaveClicked);
	ReloadButton->OnClicked.AddDynamic(this, &USimInputDevRemapWidget::OnReloadClicked);
	RegisterButton->OnClicked.AddDynamic(this, &USimInputDevRemapWidget::OnRegisterDiscoveredClicked);

	StatusText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Status"));
	StatusText->SetAutoWrapText(true);
	if (GetSettings())
	{
		const APlayerController* PlayerController = GetOwningPlayer();
		const ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
		const UCustomInputSubsystem* Subsystem = LocalPlayer ? LocalPlayer->GetSubsystem<UCustomInputSubsystem>() : nullptr;
		const UEnhancedPlayerInput* PlayerInput = Subsystem ? Subsystem->GetPlayerInput() : nullptr;
		const FString SaveSlot = PlayerInput ? PlayerInput->GetUserSettingsSaveFileName() : FString();
		const bool bHasSave = LocalPlayer && !SaveSlot.IsEmpty() && UGameplayStatics::DoesSaveGameExist(SaveSlot, LocalPlayer->GetLocalPlayerIndex());
		StatusText->SetText(FText::FromString(bHasSave
			? FString::Printf(TEXT("Loaded saved profile from slot %s. Click a row, then press a key, mouse button, or move a stick."), *SaveSlot)
			: TEXT("Click a row, then press a key, mouse button, or move a stick.")));
	}
	else
	{
		StatusText->SetText(FText::FromString(TEXT("No USimInputUserSettings on the local player. Capture still works; apply and save do not.")));
	}
	SetSlotPadding(Root->AddChildToVerticalBox(StatusText));

	UTextBlock* MenuTitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	MenuTitle->SetText(FText::FromString(TEXT("Shipped remap menu")));
	SetSlotPadding(Root->AddChildToVerticalBox(MenuTitle));
	if (UClass* MenuClass = StaticLoadClass(UUserWidget::StaticClass(), nullptr, TEXT("/SimInput/UI/WBP_InputRemappingMenu.WBP_InputRemappingMenu_C")))
	{
		if (UUserWidget* Menu = CreateWidget<UUserWidget>(GetOwningPlayer(), MenuClass))
		{
			SetSlotPadding(Root->AddChildToVerticalBox(Menu));
		}
	}
	else if (StatusText)
	{
		StatusText->SetText(FText::FromString(TEXT("Failed to load /SimInput/UI/WBP_InputRemappingMenu.")));
	}
}

void USimInputDevRemapWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const APawn* Pawn = GetOwningPlayerPawn();
	const USimInputDevControlDemo* Demo = Pawn ? Pawn->FindComponentByClass<USimInputDevControlDemo>() : nullptr;
	if (!Demo)
	{
		if (DualValue)
		{
			DualValue->SetText(FText::FromString(TEXT("(not bound)")));
		}
		return;
	}

	if (DualValue)
	{
		DualValue->SetText(FText::AsNumber(Demo->GetDualAxisValue()));
	}
	if (PressValue)
	{
		PressValue->SetText(FText::FromString(Demo->IsPressed() ? TEXT("down") : TEXT("up")));
	}
	if (ToggleValue)
	{
		ToggleValue->SetText(FText::FromString(Demo->IsToggled() ? TEXT("on") : TEXT("off")));
	}
	if (DetentValue)
	{
		DetentValue->SetText(FText::AsNumber(Demo->GetDetentValue()));
	}
}

void USimInputDevRemapWidget::AddColumnHeaders(UGridPanel* Grid, int32& Row)
{
	const FLinearColor HeaderColor(0.75f, 0.78f, 0.82f, 1.f);
	auto AddHeader = [this, Grid, Row, HeaderColor](const TCHAR* Label, int32 Column)
	{
		UTextBlock* Header = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Header->SetText(FText::FromString(Label));
		Header->SetColorAndOpacity(FSlateColor(HeaderColor));
		PlaceInGrid(Grid, Header, Row, Column);
	};
	AddHeader(TEXT("Action"), 0);
	AddHeader(TEXT("Key"), 1);
	AddHeader(TEXT("Value"), 2);
	++Row;
}

void USimInputDevRemapWidget::AddSectionTitle(UGridPanel* Grid, int32& Row, const FString& Title)
{
	UTextBlock* Header = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Header->SetText(FText::FromString(Title));
	Header->SetColorAndOpacity(FSlateColor(FLinearColor(0.9f, 0.9f, 0.9f, 1.f)));
	PlaceInGrid(Grid, Header, Row, 0, 3);
	++Row;
}

void USimInputDevRemapWidget::AddReadoutRow(UGridPanel* Grid, int32& Row, const FString& Label, const FString& Hint, TObjectPtr<UTextBlock>& OutValue)
{
	UTextBlock* Name = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Name->SetText(FText::FromString(Label));
	PlaceInGrid(Grid, Name, Row, 0);

	UTextBlock* HintText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	HintText->SetText(FText::FromString(Hint));
	HintText->SetColorAndOpacity(FSlateColor(FLinearColor(0.7f, 0.73f, 0.76f, 1.f)));
	PlaceInGrid(Grid, HintText, Row, 1);

	OutValue = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	OutValue->SetText(FText::FromString(TEXT("0")));
	PlaceInGrid(Grid, OutValue, Row, 2);
	++Row;
}

UAdvancedInputKeySelector* USimInputDevRemapWidget::AddCaptureRow(UGridPanel* Grid, int32& Row, const FString& Label, bool bAllowModifiers, bool bAllowGamepad, TObjectPtr<UTextBlock>& OutValue)
{
	UTextBlock* Name = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Name->SetText(FText::FromString(Label));
	PlaceInGrid(Grid, Name, Row, 0);

	UAdvancedInputKeySelector* Selector = WidgetTree->ConstructWidget<UAdvancedInputKeySelector>(UAdvancedInputKeySelector::StaticClass());
	Selector->SetAllowModifierKeys(bAllowModifiers);
	Selector->SetAllowGamepadKeys(bAllowGamepad);
	PlaceInGrid(Grid, Selector, Row, 1);

	OutValue = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	OutValue->SetText(FText::FromString(TEXT("(none)")));
	PlaceInGrid(Grid, OutValue, Row, 2);

	++Row;
	return Selector;
}

UAdvancedInputKeySelector* USimInputDevRemapWidget::AddApplyRow(UGridPanel* Grid, int32& Row, const FString& Label, bool bAllowGamepad, TObjectPtr<UTextBlock>& OutValue)
{
	return AddCaptureRow(Grid, Row, Label, false, bAllowGamepad, OutValue);
}

void USimInputDevRemapWidget::ApplyMapping(FName MappingName, const FInputChord& Chord, UTextBlock* ValueText)
{
	if (ValueText)
	{
		ValueText->SetText(FText::FromString(ChordToString(Chord)));
	}

	USimInputUserSettings* Settings = GetSettings();
	if (!Settings)
	{
		if (StatusText)
		{
			StatusText->SetText(FText::FromString(TEXT("Captured a key, but there is no user settings object to apply it to.")));
		}
		return;
	}

	FMapPlayerKeyArgs Args;
	Args.MappingName = MappingName;
	Args.Slot = EPlayerMappableKeySlot::First;
	Args.NewKey = Chord.Key;
	FGameplayTagContainer Failure;
	Settings->MapPlayerKey(Args, Failure);
	RefreshAppliedValue(MappingName, ValueText);

	if (StatusText)
	{
		const FString FailureText = Failure.IsEmpty() ? FString() : Failure.ToString();
		StatusText->SetText(FText::FromString(FString::Printf(TEXT("Applied %s -> %s %s"), *MappingName.ToString(), *Chord.Key.ToString(), *FailureText)));
	}
}

void USimInputDevRemapWidget::RefreshAppliedValue(FName MappingName, UTextBlock* ValueText)
{
	if (!ValueText)
	{
		return;
	}
	if (const USimInputUserSettings* Settings = GetSettings())
	{
		if (const FPlayerKeyMapping* Mapping = Settings->FindCurrentMappingForSlot(MappingName, EPlayerMappableKeySlot::First))
		{
			ValueText->SetText(FText::FromString(Mapping->GetCurrentKey().ToString()));
			return;
		}
	}
	ValueText->SetText(FText::FromString(TEXT("(unbound)")));
}

USimInputUserSettings* USimInputDevRemapWidget::GetSettings() const
{
	const APlayerController* PlayerController = GetOwningPlayer();
	const ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	const UCustomInputSubsystem* Subsystem = LocalPlayer ? LocalPlayer->GetSubsystem<UCustomInputSubsystem>() : nullptr;
	return Subsystem ? Subsystem->GetUserSettings<USimInputUserSettings>() : nullptr;
}

void USimInputDevRemapWidget::OnKeyboardCaptured(FInputChord SelectedKey) { if (KeyboardValue) { KeyboardValue->SetText(FText::FromString(ChordToString(SelectedKey))); } }
void USimInputDevRemapWidget::OnChordCaptured(FInputChord SelectedKey) { if (ChordValue) { ChordValue->SetText(FText::FromString(ChordToString(SelectedKey))); } }
void USimInputDevRemapWidget::OnMouseCaptured(FInputChord SelectedKey) { if (MouseValue) { MouseValue->SetText(FText::FromString(ChordToString(SelectedKey))); } }
void USimInputDevRemapWidget::OnGamepadCaptured(FInputChord SelectedKey) { if (GamepadValue) { GamepadValue->SetText(FText::FromString(ChordToString(SelectedKey))); } }
void USimInputDevRemapWidget::OnAnalogCaptured(FInputChord SelectedKey) { if (AnalogValue) { AnalogValue->SetText(FText::FromString(ChordToString(SelectedKey))); } }

void USimInputDevRemapWidget::OnJumpCaptured(FInputChord SelectedKey) { ApplyMapping(TEXT("Jump"), SelectedKey, JumpValue); }
void USimInputDevRemapWidget::OnThrottleCaptured(FInputChord SelectedKey) { ApplyMapping(TEXT("Throttle"), SelectedKey, ThrottleValue); }
void USimInputDevRemapWidget::OnLookXCaptured(FInputChord SelectedKey) { ApplyMapping(TEXT("LookX"), SelectedKey, LookXValue); }
void USimInputDevRemapWidget::OnLookYCaptured(FInputChord SelectedKey) { ApplyMapping(TEXT("LookY"), SelectedKey, LookYValue); }

void USimInputDevRemapWidget::OnSaveClicked()
{
	USimInputUserSettings* Settings = GetSettings();
	APlayerController* PlayerController = GetOwningPlayer();
	ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	UCustomInputSubsystem* Subsystem = LocalPlayer ? LocalPlayer->GetSubsystem<UCustomInputSubsystem>() : nullptr;
	UEnhancedPlayerInput* PlayerInput = Subsystem ? Subsystem->GetPlayerInput() : nullptr;
	if (!Settings || !LocalPlayer || !PlayerInput)
	{
		if (StatusText)
		{
			StatusText->SetText(FText::FromString(TEXT("Save failed: user settings are not ready.")));
		}
		return;
	}

	// SaveSettings no-ops when the settings object has no owning local player, and it ignores a failed write.
	Settings->Initialize(LocalPlayer);
	const FString SaveSlot = PlayerInput->GetUserSettingsSaveFileName();
	const int32 UserIndex = LocalPlayer->GetLocalPlayerIndex();
	const bool bSaved = UGameplayStatics::SaveGameToSlot(Settings, SaveSlot, UserIndex);
	if (StatusText)
	{
		StatusText->SetText(FText::FromString(bSaved
			? FString::Printf(TEXT("Saved profile to slot %s. Stop and play again to reload it."), *SaveSlot)
			: FString::Printf(TEXT("Save to slot %s failed."), *SaveSlot)));
	}
}

void USimInputDevRemapWidget::OnReloadClicked()
{
	USimInputUserSettings* Settings = GetSettings();
	APlayerController* PlayerController = GetOwningPlayer();
	ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	UCustomInputSubsystem* Subsystem = LocalPlayer ? LocalPlayer->GetSubsystem<UCustomInputSubsystem>() : nullptr;
	UEnhancedPlayerInput* PlayerInput = Subsystem ? Subsystem->GetPlayerInput() : nullptr;
	if (!Settings || !LocalPlayer || !PlayerInput)
	{
		return;
	}

	const FString SaveSlot = PlayerInput->GetUserSettingsSaveFileName();
	if (USimInputUserSettings* Loaded = Cast<USimInputUserSettings>(UGameplayStatics::LoadGameFromSlot(SaveSlot, LocalPlayer->GetLocalPlayerIndex())))
	{
		Loaded->Initialize(LocalPlayer);
		if (UInputMappingContext* Context = FindObject<UInputMappingContext>(nullptr, TEXT("/Game/SimInputDevHarness/IMC_Harness.IMC_Harness")))
		{
			Loaded->RegisterInputMappingContext(Context);
		}
		if (FObjectProperty* Property = FindFProperty<FObjectProperty>(UEnhancedInputLocalPlayerSubsystem::StaticClass(), TEXT("UserSettings")))
		{
			Property->SetObjectPropertyValue_InContainer(Subsystem, Loaded);
		}
		RefreshAppliedValue(TEXT("Jump"), JumpValue);
		RefreshAppliedValue(TEXT("Throttle"), ThrottleValue);
		RefreshAppliedValue(TEXT("LookX"), LookXValue);
		RefreshAppliedValue(TEXT("LookY"), LookYValue);
		if (StatusText)
		{
			StatusText->SetText(FText::FromString(FString::Printf(TEXT("Reloaded profile from slot %s."), *SaveSlot)));
		}
	}
	else if (StatusText)
	{
		StatusText->SetText(FText::FromString(TEXT("No saved profile was found for this local player.")));
	}
}

void USimInputDevRemapWidget::OnRegisterDiscoveredClicked()
{
	APlayerController* PlayerController = GetOwningPlayer();
	ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	if (UCustomInputSubsystem* Subsystem = LocalPlayer ? LocalPlayer->GetSubsystem<UCustomInputSubsystem>() : nullptr)
	{
		Subsystem->RegisterUserSettings();
		if (StatusText)
		{
			StatusText->SetText(FText::FromString(TEXT("RegisterUserSettings finished.")));
		}
	}
}
