// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InputMappingContext.h"
#include "SimInputDevPawn.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSimInputPawnInterface, "SimInput.PawnInterface.ReturnsContexts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSimInputPawnInterface::RunTest(const FString& Parameters)
{
	UInputMappingContext* Context = NewObject<UInputMappingContext>(GetTransientPackage());
	ASimInputDevPawn* Pawn = NewObject<ASimInputDevPawn>(GetTransientPackage());
	Pawn->SetAdvertisedContexts({ Context });

	const IInputUserPawnInterface* AsInterface = Cast<IInputUserPawnInterface>(Pawn);
	TestNotNull(TEXT("Pawn casts to the input interface"), AsInterface);
	if (!AsInterface)
	{
		return false;
	}

	const TArray<UInputMappingContext*> FromImplementation = AsInterface->GetInputMappingContexts_Implementation();
	TestEqual(TEXT("C++ override returns the advertised context"), FromImplementation.Num(), 1);
	if (FromImplementation.Num() == 1)
	{
		TestEqual(TEXT("Override context"), FromImplementation[0], Context);
	}

	const TArray<UInputMappingContext*> FromPure = Pawn->GetInputMappingContextsPure();
	TestEqual(TEXT("Pure accessor returns the same context"), FromPure.Num(), 1);
	if (FromPure.Num() == 1)
	{
		TestEqual(TEXT("Pure context"), FromPure[0], Context);
	}

	// AActor::ProcessEvent drops calls on actors that are not in an initialized world, so Execute_
	// is empty here. Call UObject::ProcessEvent directly; that is the path Execute_ uses in play.
	UFunction* Function = Pawn->FindFunction(TEXT("GetInputMappingContexts"));
	TestNotNull(TEXT("Interface event is visible on the pawn"), Function);
	if (Function)
	{
		struct FParms
		{
			TArray<UInputMappingContext*> ReturnValue;
		};
		FParms Parms;
		Pawn->UObject::ProcessEvent(Function, &Parms);
		TestEqual(TEXT("Native interface event returns the advertised context"), Parms.ReturnValue.Num(), 1);
		if (Parms.ReturnValue.Num() == 1)
		{
			TestEqual(TEXT("Event context"), Parms.ReturnValue[0], Context);
		}
	}

	// Review D3: a pawn that does not override the event must get the interface's
	// default implementation (empty list). Before the fix this call failed to link.
	ASimInputDevBarePawn* Bare = NewObject<ASimInputDevBarePawn>(GetTransientPackage());
	TestNotNull(TEXT("Bare pawn casts to the interface"), Cast<IInputUserPawnInterface>(Bare));
	TestEqual(TEXT("Interface default returns no contexts"), Bare->GetInputMappingContexts_Implementation().Num(), 0);
	TestEqual(TEXT("Pure accessor default returns no contexts"), Bare->GetInputMappingContextsPure().Num(), 0);

	return true;
}

#endif
