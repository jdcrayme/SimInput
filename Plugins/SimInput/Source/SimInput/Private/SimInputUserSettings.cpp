// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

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
