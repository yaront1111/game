// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "StrategyGameMode.h"
#include "SntCityGameMode.generated.h"

/**
 * Phase-1 city-shell GameMode (Strategy-derived). Presentation-only wiring: it
 * spawns the city camera pawn and city player controller via their thin
 * Blueprints (which carry the camera defaults plus IMC_City_Mouse and the rotate
 * action), and the city HUD shell (BP_SntCityHUD / ASntCityHUD) for the marquee +
 * selection overlays plus the top-bar and selected-entity summary. No authoritative
 * simulation state lives here - records stay in the simulation subsystem.
 */
UCLASS()
class SENTINAL_API ASntCityGameMode : public AStrategyGameMode
{
	GENERATED_BODY()

public:
	ASntCityGameMode();
};
