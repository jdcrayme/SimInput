// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#include "SimInputDevGameMode.h"

#include "Components/StaticMeshComponent.h"
#include "CustomInputSubsystem.h"
#include "Engine/DirectionalLight.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/DefaultPawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "InputMappingContext.h"
#include "SimInputDevControlDemo.h"
#include "SimInputDevMappings.h"
#include "SimInputDevRemapWidget.h"
#include "SimInputUserSettings.h"
#include "UObject/Package.h"

namespace
{
	const FName StageTag(TEXT("SimInputDevStage"));
}

ASimInputDevGameMode::ASimInputDevGameMode()
{
	// APawn has no camera, so Play stays on a blank view. DefaultPawn provides a camera and movement.
	DefaultPawnClass = ADefaultPawn::StaticClass();
}

void ASimInputDevGameMode::PostLogin(APlayerController* NewPlayer)
{
	// The pawn is spawned at the end of Super::PostLogin, so the start and floor have to exist first.
	EnsureStage();
	Super::PostLogin(NewPlayer);
	SetupControlDemo(NewPlayer);
	ShowHarness(NewPlayer);
}

void ASimInputDevGameMode::EnsureStage()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		if (It->ActorHasTag(StageTag))
		{
			return;
		}
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (APlayerStart* Start = World->SpawnActor<APlayerStart>(FVector(0.f, 0.f, 120.f), FRotator::ZeroRotator, Params))
	{
		Start->Tags.Add(StageTag);
	}

	if (ADirectionalLight* Light = World->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-50.f, 30.f, 0.f), Params))
	{
		Light->Tags.Add(StageTag);
	}

	if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
	{
		if (AStaticMeshActor* Floor = World->SpawnActor<AStaticMeshActor>(FVector(0.f, 0.f, -50.f), FRotator::ZeroRotator, Params))
		{
			Floor->GetStaticMeshComponent()->SetStaticMesh(Cube);
			Floor->SetActorScale3D(FVector(40.f, 40.f, 1.f));
			Floor->Tags.Add(StageTag);
		}
	}
}

void ASimInputDevGameMode::ShowHarness(APlayerController* PlayerController)
{
	if (!PlayerController)
	{
		return;
	}

	ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();
	UCustomInputSubsystem* Subsystem = LocalPlayer ? LocalPlayer->GetSubsystem<UCustomInputSubsystem>() : nullptr;
	// Player input can be missing the first time the subsystem tries to load, which skips the save slot.
	if (Subsystem)
	{
		Subsystem->InitalizeUserSettings();
	}
	USimInputUserSettings* Settings = Subsystem ? Subsystem->GetUserSettings<USimInputUserSettings>() : nullptr;

	if (Settings)
	{
		UPackage* Package = CreatePackage(TEXT("/Game/SimInputDevHarness/IMC_Harness"));
		// The remap menu discovers contexts with an asset-registry scan. Transient packages are not assets.
		Package->ClearFlags(RF_Transient);
		Package->SetDirtyFlag(false);
		if (!FindObject<UInputMappingContext>(Package, TEXT("IMC_Harness")))
		{
			UInputMappingContext* Context = FSimInputDevMappings::CreateHarnessContext(Package);
			Package->SetDirtyFlag(false);
			FSimInputDevMappings::NotifyAssetRegistry(Context);
			Settings->RegisterInputMappingContext(Context);
		}
		else if (UInputMappingContext* Existing = FindObject<UInputMappingContext>(Package, TEXT("IMC_Harness")))
		{
			Settings->RegisterInputMappingContext(Existing);
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("SimInput harness: local player has no USimInputUserSettings. Enable user settings and set UserSettingsClass."));
	}

	if (USimInputDevRemapWidget* Widget = CreateWidget<USimInputDevRemapWidget>(PlayerController))
	{
		Widget->AddToViewport(10);
	}
	PlayerController->bShowMouseCursor = true;
	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	PlayerController->SetInputMode(InputMode);
}

void ASimInputDevGameMode::SetupControlDemo(APlayerController* PlayerController)
{
	if (!PlayerController)
	{
		return;
	}

	APawn* Pawn = PlayerController->GetPawn();
	UEnhancedInputComponent* Input = Pawn ? Cast<UEnhancedInputComponent>(Pawn->InputComponent) : nullptr;
	ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();
	UCustomInputSubsystem* Subsystem = LocalPlayer ? LocalPlayer->GetSubsystem<UCustomInputSubsystem>() : nullptr;
	if (!Pawn || !Input || !Subsystem)
	{
		UE_LOG(LogTemp, Warning, TEXT("SimInput control demo: pawn is missing an Enhanced Input component."));
		return;
	}

	UPackage* Package = CreatePackage(TEXT("/Game/SimInputDevHarness/IMC_ControlHelpers"));
	Package->ClearFlags(RF_Transient);
	Package->SetDirtyFlag(false);
	const FSimInputDevControlActions Actions = FSimInputDevMappings::CreateControlHelperContext(Package);
	Package->SetDirtyFlag(false);
	if (!Actions.Context || !Actions.Axis || !Actions.Slew || !Actions.Press || !Actions.Toggle || !Actions.DetentAxis || !Actions.DetentStep)
	{
		UE_LOG(LogTemp, Warning, TEXT("SimInput control demo: failed to build IMC_ControlHelpers."));
		return;
	}

	Subsystem->RemoveMappingContext(Actions.Context);
	Subsystem->AddMappingContext(Actions.Context, 0);

	USimInputDevControlDemo* Demo = Pawn->FindComponentByClass<USimInputDevControlDemo>();
	if (!Demo)
	{
		Demo = NewObject<USimInputDevControlDemo>(Pawn, TEXT("ControlDemo"));
		Demo->RegisterComponent();
	}
	Demo->Bind(Input, Actions);
}
