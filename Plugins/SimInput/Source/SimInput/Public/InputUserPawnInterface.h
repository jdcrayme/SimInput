// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "InputMappingContext.h"
#include "InputUserPawnInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UInputUserPawnInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class SIMINPUT_API IInputUserPawnInterface
{
	GENERATED_BODY()

public:
	// Returns the input mapping contexts to be applied
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Input")
	const TArray<UInputMappingContext*> GetInputMappingContexts() const;

	// C++ accessor. Default returns an empty list so a pawn can implement the
	// interface without overriding this; override it to advertise real contexts.
	virtual const TArray<UInputMappingContext*> GetInputMappingContextsPure() const;
};