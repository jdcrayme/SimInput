// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#include "SimInputDevPawn.h"

void ASimInputDevPawn::SetAdvertisedContexts(TArray<UInputMappingContext*> InContexts)
{
	AdvertisedContexts.Reset();
	for (UInputMappingContext* Context : InContexts)
	{
		AdvertisedContexts.Add(Context);
	}
}

const TArray<UInputMappingContext*> ASimInputDevPawn::GetInputMappingContexts_Implementation() const
{
	TArray<UInputMappingContext*> Result;
	Result.Reserve(AdvertisedContexts.Num());
	for (UInputMappingContext* Context : AdvertisedContexts)
	{
		Result.Add(Context);
	}
	return Result;
}

const TArray<UInputMappingContext*> ASimInputDevPawn::GetInputMappingContextsPure() const
{
	return GetInputMappingContexts_Implementation();
}
