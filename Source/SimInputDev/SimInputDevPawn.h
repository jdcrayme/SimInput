#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "InputUserPawnInterface.h"
#include "SimInputDevPawn.generated.h"

/** Dev-host pawn that advertises mapping contexts through the plugin interface. */
UCLASS()
class ASimInputDevPawn : public APawn, public IInputUserPawnInterface
{
	GENERATED_BODY()

public:
	void SetAdvertisedContexts(TArray<UInputMappingContext*> InContexts);

	virtual const TArray<UInputMappingContext*> GetInputMappingContexts_Implementation() const override;
	virtual const TArray<UInputMappingContext*> GetInputMappingContextsPure() const override;

private:
	UPROPERTY()
	TArray<TObjectPtr<UInputMappingContext>> AdvertisedContexts;
};
