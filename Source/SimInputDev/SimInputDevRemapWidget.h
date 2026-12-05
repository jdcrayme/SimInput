#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InputCoreTypes.h"
#include "SimInputDevRemapWidget.generated.h"

class UAdvancedInputKeySelector;
class UTextBlock;
struct FInputChord;

/** Play-mode window for capturing keys and applying them to sample player mappings. */
UCLASS()
class USimInputDevRemapWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;

private:
	UAdvancedInputKeySelector* AddCaptureRow(class UGridPanel* Grid, int32& Row, const FString& Label, bool bAllowModifiers, bool bAllowGamepad, TObjectPtr<UTextBlock>& OutValue);
	UAdvancedInputKeySelector* AddApplyRow(class UGridPanel* Grid, int32& Row, const FString& Label, bool bAllowGamepad, TObjectPtr<UTextBlock>& OutValue);
	void AddSectionTitle(class UGridPanel* Grid, int32& Row, const FString& Title);
	void AddColumnHeaders(class UGridPanel* Grid, int32& Row);
	void ApplyMapping(FName MappingName, const FInputChord& Chord, UTextBlock* ValueText);
	void RefreshAppliedValue(FName MappingName, UTextBlock* ValueText);
	class USimInputUserSettings* GetSettings() const;

	UFUNCTION()
	void OnKeyboardCaptured(FInputChord SelectedKey);
	UFUNCTION()
	void OnChordCaptured(FInputChord SelectedKey);
	UFUNCTION()
	void OnMouseCaptured(FInputChord SelectedKey);
	UFUNCTION()
	void OnGamepadCaptured(FInputChord SelectedKey);
	UFUNCTION()
	void OnAnalogCaptured(FInputChord SelectedKey);

	UFUNCTION()
	void OnJumpCaptured(FInputChord SelectedKey);
	UFUNCTION()
	void OnThrottleCaptured(FInputChord SelectedKey);
	UFUNCTION()
	void OnLookXCaptured(FInputChord SelectedKey);
	UFUNCTION()
	void OnLookYCaptured(FInputChord SelectedKey);

	UFUNCTION()
	void OnSaveClicked();
	UFUNCTION()
	void OnReloadClicked();
	UFUNCTION()
	void OnRegisterDiscoveredClicked();

	UPROPERTY()
	TObjectPtr<UTextBlock> KeyboardValue;
	UPROPERTY()
	TObjectPtr<UTextBlock> ChordValue;
	UPROPERTY()
	TObjectPtr<UTextBlock> MouseValue;
	UPROPERTY()
	TObjectPtr<UTextBlock> GamepadValue;
	UPROPERTY()
	TObjectPtr<UTextBlock> AnalogValue;

	UPROPERTY()
	TObjectPtr<UTextBlock> JumpValue;
	UPROPERTY()
	TObjectPtr<UTextBlock> ThrottleValue;
	UPROPERTY()
	TObjectPtr<UTextBlock> LookXValue;
	UPROPERTY()
	TObjectPtr<UTextBlock> LookYValue;

	UPROPERTY()
	TObjectPtr<UTextBlock> StatusText;
};
