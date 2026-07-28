// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntCityAmbience.h"

#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

ASntCityAmbience::ASntCityAmbience()
{
	// Presentation-only actor: no tick, no record. Just a single 2D audio source for the city bed.
	PrimaryActorTick.bCanEverTick = false;

	AmbientAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("AmbientAudio"));
	SetRootComponent(AmbientAudio);
	AmbientAudio->bAutoActivate = true;
	// Citywide 2D bed: no spatialization / attenuation override, so it plays uniformly everywhere.
	AmbientAudio->bAllowSpatialization = false;

	// Data-driven loop default — the ONLY place the asset path appears. A missing asset leaves the
	// field null (caught by the headless CDO test) rather than crashing CDO construction.
	static ConstructorHelpers::FObjectFinder<USoundBase> LoopFinder(
		TEXT("/Game/Sentinal/Audio/SW_Snt_CityAmbienceLoop.SW_Snt_CityAmbienceLoop"));
	if (LoopFinder.Succeeded())
	{
		AmbientLoop = LoopFinder.Object;
		AmbientAudio->SetSound(AmbientLoop);
	}
}
