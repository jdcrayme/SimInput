// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "EnhancedInputSubsystems.h"
#include "CustomInputSubsystem.generated.h"

UCLASS()
class SIMINPUT_API UCustomInputSubsystem : public UEnhancedInputLocalPlayerSubsystem
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Custom Input")
    void GetPlayerMappableActionMappingsAndCategories(TArray<FPlayerKeyMapping>& OutActionKeyMappings);

    UFUNCTION(BlueprintCallable, Category = "Custom Input")
    void GetAllIMCAssets(TArray<UInputMappingContext*>& OutIMCs, TArray<FString>& OutModuleNames);

    UFUNCTION(BlueprintCallable, Category = "Custom Input")
    void RegisterUserSettings();
};