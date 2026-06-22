// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "StrategyPlayerController.h"
#include "SntCityPlayerController.generated.h"

class ASntCityCameraPawn;
class UInputAction;
struct FInputActionValue;

/**
 * City-shell input controller that reuses the Strategy template bindings while
 * adding city-only rotate input. Camera behavior stays authoritative in the
 * possessed ASntCityCameraPawn; this class only forwards Enhanced Input values.
 */
UCLASS(abstract)
class SENTINAL_API ASntCityPlayerController : public AStrategyPlayerController
{
	GENERATED_BODY()

public:
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;

protected:
	/** Input action for rotating the city camera around the vertical axis. */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* RotateCameraAction = nullptr;

private:
	void RotateCamera(const FInputActionValue& Value);

	TObjectPtr<ASntCityCameraPawn> CityCameraPawn;
};
