// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "StrategyPlayerController.h"
#include "SntCitySlicePlayableProbe.generated.h"

/**
 * Concrete, spawnable controller used only by the R3 city-slice automation test.
 *
 * AStrategyPlayerController and ASntCityPlayerController are UCLASS(abstract) and
 * cannot be spawned directly. This empty concrete subclass lets a headless test
 * spawn a controller and drive the REAL cursor-select path
 * (AStrategyPlayerController::DoSelectCommand / DragSelectUnits) against
 * record-backed ASntBuilding actors, without a live PIE viewport or mouse input.
 *
 * Spawned without a local player, so AStrategyPlayerController::BeginPlay and
 * SetupInputComponent (both guarded by IsLocalPlayerController()) are no-ops.
 */
UCLASS(Transient, NotBlueprintable)
class ASntCitySlicePlayableController : public AStrategyPlayerController
{
	GENERATED_BODY()
};
