// Fill out your copyright notice in the Description page of Project Settings.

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
