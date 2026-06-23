// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntCityGameMode.h"

#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"

ASntCityGameMode::ASntCityGameMode()
{
	// Spawn the city camera + city controller via their thin Blueprints: the
	// controller's mapping context (IMC_City_Mouse) and the pawn's camera defaults
	// are BP-assigned (AStrategyPlayerController::BeginPlay adds MouseMappingContext),
	// so the bare C++ classes are not sufficient here.
	static ConstructorHelpers::FClassFinder<APawn> CityPawnBP(
		TEXT("/Game/Variant_Strategy/Blueprints/BP_SntCityCameraPawn"));
	if (CityPawnBP.Succeeded())
	{
		DefaultPawnClass = CityPawnBP.Class;
	}

	static ConstructorHelpers::FClassFinder<APlayerController> CityControllerBP(
		TEXT("/Game/Variant_Strategy/Blueprints/BP_SntCityPlayerController"));
	if (CityControllerBP.Succeeded())
	{
		PlayerControllerClass = CityControllerBP.Class;
	}

	// P1-009 city HUD shell: BP_SntCityHUD (ASntCityHUD) keeps the Strategy marquee
	// box-select + world-space selection overlays and adds the WBP_CityHUD top-bar plus
	// the selected-entity summary. The HUD is pure presentation - it reads records via the
	// world binding and never mutates the registry.
	static ConstructorHelpers::FClassFinder<AHUD> CityHudBP(
		TEXT("/Game/Sentinal/UI/BP_SntCityHUD"));
	if (CityHudBP.Succeeded())
	{
		HUDClass = CityHudBP.Class;
	}
}
