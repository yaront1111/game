// Copyright Epic Games, Inc. All Rights Reserved.

// P1-004 city input wiring intentionally keeps camera behavior in
// ASntCityCameraPawn: this controller only forwards Enhanced Input values, so
// presentation math stays in the representation pawn and no simulation record
// or camera state becomes controller-authoritative. Wheel zoom reuses the
// inherited IA_Strategy_Zoom binding (now damped by ASntCityCameraPawn in
// P1-003), so there is no IA_City_ZoomWheel or double-bind. Edge-scroll is
// pawn-driven in Tick and needs no input action. Rotate input delegates to the
// pawn's control-rotation-consistent yaw path, not the Strategy controller's
// legacy -45 degree drag-scroll helper. P1-008 owns repointing the city
// GameMode PlayerControllerClass to BP_SntCityPlayerController.

#include "SntCityPlayerController.h"

#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "SntCityCameraPawn.h"

void ASntCityPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent);
	if (IsLocalPlayerController() && EnhancedInputComponent != nullptr && RotateCameraAction != nullptr)
	{
		EnhancedInputComponent->BindAction(
			RotateCameraAction,
			ETriggerEvent::Triggered,
			this,
			&ASntCityPlayerController::RotateCamera);
	}
}

void ASntCityPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	CityCameraPawn = Cast<ASntCityCameraPawn>(InPawn);
}

void ASntCityPlayerController::RotateCamera(const FInputActionValue& Value)
{
	if (CityCameraPawn == nullptr)
	{
		return;
	}

	const UWorld* World = GetWorld();
	CityCameraPawn->RotateCamera(Value.Get<float>(), World != nullptr ? World->GetDeltaSeconds() : 0.0f);
}
