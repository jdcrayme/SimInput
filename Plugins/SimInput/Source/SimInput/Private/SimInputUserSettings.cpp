// Fill out your copyright notice in the Description page of Project Settings.


#include "SimInputUserSettings.h"

USimInputUserSettings::USimInputUserSettings()
{
}

void USimInputUserSettings::RegisterDefaultContexts()
{
	for (UInputMappingContext* Context : DefaultContexts)
	{
		if (Context)
		{
			RegisterInputMappingContext(Context);
		}
	}
}
