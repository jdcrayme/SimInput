// Fill out your copyright notice in the Description page of Project Settings.


#include "SimInputUserSettings.h"

USimInputUserSettings::USimInputUserSettings()
{
}

void USimInputUserSettings::RegisterDefaultContexts()
{
	for (auto row : DefaultContexts)
		RegisterInputMappingContext(row);
	
}
