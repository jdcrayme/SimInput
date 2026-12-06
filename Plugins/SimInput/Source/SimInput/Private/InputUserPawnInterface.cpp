// Copyright (c) 2025-2026 Joshua Craymer
// SPDX-License-Identifier: MIT

#include "InputUserPawnInterface.h"

// GetInputMappingContexts_Implementation is supplied inline by UHT as an empty
// array (see InputUserPawnInterface.generated.h). A second definition here
// fails with C2084. GetInputMappingContextsPure is not a UFUNCTION, so its
// empty default lives here and a pawn can implement the interface without
// overriding either accessor.
const TArray<UInputMappingContext*> IInputUserPawnInterface::GetInputMappingContextsPure() const
{
	return {};
}
