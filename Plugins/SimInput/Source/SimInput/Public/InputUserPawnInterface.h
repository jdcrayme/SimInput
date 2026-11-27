// Fill out your copyright notice in the Description page of Project Settings.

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

	// Pure C++ virtual function as an alternative
	virtual const TArray<UInputMappingContext*> GetInputMappingContextsPure() const = 0;
};