// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SimInputDevGameMode.generated.h"

class APlayerController;

/** PIE host. Builds sample mappings and opens the remap harness. */
UCLASS()
class ASimInputDevGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASimInputDevGameMode();

	virtual void PostLogin(APlayerController* NewPlayer) override;

private:
	void EnsureStage();
	void ShowHarness(APlayerController* PlayerController);
	void SetupControlDemo(APlayerController* PlayerController);
};
