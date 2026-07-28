// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SntCityAmbience.generated.h"

class UAudioComponent;
class USoundBase;

/**
 * Presentation-only citywide ambient bed. A single instance is placed in LVL_City and plays a
 * non-spatialized (2D) looping city drone so the shell is not silent. Pure representation: it holds
 * NO simulation record, world binding, or entity id, drives no logic, and is never authoritative.
 * Looping comes from the assigned wave's bLooping flag, not from any audio "system" (epic rail).
 */
UCLASS()
class SENTINAL_API ASntCityAmbience : public AActor
{
	GENERATED_BODY()

public:
	ASntCityAmbience();

	/** Read-only accessors for the headless composition test. */
	const UAudioComponent* GetAmbientAudioComponent() const { return AmbientAudio; }
	const USoundBase* GetAmbientLoop() const { return AmbientLoop; }

protected:
	/** Non-spatialized 2D audio component (root); auto-activates so the bed starts on BeginPlay. */
	UPROPERTY(VisibleAnywhere, Category = "Audio")
	TObjectPtr<UAudioComponent> AmbientAudio;

	/** Looping city bed sound (data-driven; the ctor sets the default via FObjectFinder). */
	UPROPERTY(EditAnywhere, Category = "Audio")
	TObjectPtr<USoundBase> AmbientLoop;
};
