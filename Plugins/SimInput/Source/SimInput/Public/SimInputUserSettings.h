// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "UserSettings/EnhancedInputUserSettings.h"
#include "SimInputUserSettings.generated.h"

/**
 * 
 */
UCLASS()
class SIMINPUT_API USimInputUserSettings : public UEnhancedInputUserSettings
{
	GENERATED_BODY()
	
public:
	USimInputUserSettings();
	
	// Data Table asset holding input contexts and priorities
	UPROPERTY(EditDefaultsOnly, Category="Input")
	TArray<UInputMappingContext*> DefaultContexts;
		
	void RegisterDefaultContexts();
		
private:
};
