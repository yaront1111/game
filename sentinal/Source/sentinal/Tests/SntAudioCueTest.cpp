// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "SntCityHUD.h"
#include "SntCityPlayerController.h"
#include "SntCityAmbience.h"

#include "Components/AudioComponent.h"
#include "GameFramework/Actor.h"
#include "Sound/SoundBase.h"
#include "Misc/AutomationTest.h"
#include "UObject/Package.h"

// Headless smoke test for the H-3.5b audio cue seams. PlaySound2D needs an audio device + a live
// world, so audibility is verified by the -game listen note; here we prove the world-free contracts
// that are safe under -nullrhi -nosound (no playback is triggered):
//   (1) ResolveSelectionCue routing — Select on a new/changed single selection, Deselect on clear,
//       None when unchanged — asserted with distinct actor sentinels so it is mutation-resistant.
//   (2) The HUD / city-PC / ambient CDOs ship non-null USoundBase defaults wired to the right
//       assets (guards the "empty asset field ships" regression, mem:gotcha-p1012-look-content).
//       ASntCityHUD / ASntCityPlayerController are UCLASS(abstract) but GetDefault<>() still yields
//       a CDO with the constructor FObjectFinder defaults applied.
//   (3) The ambient actor CDO composes a UAudioComponent that auto-activates.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntAudioCueTest,
	"Sentinal.City.AudioCues",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntAudioCueTest::RunTest(const FString& Parameters)
{
	// --- (1) Pure selection-cue routing -------------------------------------------------------
	// Two distinct, non-null actor sentinels make the assertions pointer-identity (mutation-
	// resistant) and independent of any world; ResolveSelectionCue only compares pointers + null.
	AActor* A = NewObject<AActor>(GetTransientPackage());
	AActor* B = NewObject<AActor>(GetTransientPackage());
	TestNotNull(TEXT("Actor sentinel A constructs"), A);
	TestNotNull(TEXT("Actor sentinel B constructs"), B);
	TestTrue(TEXT("Sentinels are distinct objects"), A != B);

	TestTrue(TEXT("null -> single A routes to Select"),
		ASntCityHUD::ResolveSelectionCue(false, nullptr, true, A) == ESntSelectionCueEvent::Select);
	TestTrue(TEXT("single A -> cleared routes to Deselect"),
		ASntCityHUD::ResolveSelectionCue(true, A, false, nullptr) == ESntSelectionCueEvent::Deselect);
	TestTrue(TEXT("single A -> same A routes to None"),
		ASntCityHUD::ResolveSelectionCue(true, A, true, A) == ESntSelectionCueEvent::None);
	TestTrue(TEXT("single A -> different B routes to Select"),
		ASntCityHUD::ResolveSelectionCue(true, A, true, B) == ESntSelectionCueEvent::Select);
	TestTrue(TEXT("empty -> empty routes to None"),
		ASntCityHUD::ResolveSelectionCue(false, nullptr, false, nullptr) == ESntSelectionCueEvent::None);

	// --- (2) CDO non-null, correctly-wired sound defaults -------------------------------------
	const ASntCityHUD* HudCDO = GetDefault<ASntCityHUD>();
	TestNotNull(TEXT("ASntCityHUD CDO exists"), HudCDO);
	if (HudCDO != nullptr)
	{
		const USoundBase* SelectSound = HudCDO->GetSelectCueSound();
		const USoundBase* DeselectSound = HudCDO->GetDeselectCueSound();
		TestNotNull(TEXT("HUD ships a non-null select cue"), SelectSound);
		TestNotNull(TEXT("HUD ships a non-null deselect cue"), DeselectSound);
		if (SelectSound != nullptr)
		{
			TestTrue(TEXT("Select cue is a USoundBase"), SelectSound->IsA(USoundBase::StaticClass()));
			TestTrue(TEXT("Select cue wired to SW_Snt_Select"),
				SelectSound->GetPathName().Contains(TEXT("SW_Snt_Select")));
		}
		if (DeselectSound != nullptr)
		{
			TestTrue(TEXT("Deselect cue wired to SW_Snt_Deselect"),
				DeselectSound->GetPathName().Contains(TEXT("SW_Snt_Deselect")));
		}
		TestTrue(TEXT("Select and deselect cues are distinct assets"), SelectSound != DeselectSound);
	}

	const ASntCityPlayerController* PcCDO = GetDefault<ASntCityPlayerController>();
	TestNotNull(TEXT("ASntCityPlayerController CDO exists"), PcCDO);
	if (PcCDO != nullptr)
	{
		const USoundBase* HoverSound = PcCDO->GetHoverCueSound();
		TestNotNull(TEXT("PC ships a non-null hover cue"), HoverSound);
		if (HoverSound != nullptr)
		{
			TestTrue(TEXT("Hover cue is a USoundBase"), HoverSound->IsA(USoundBase::StaticClass()));
			TestTrue(TEXT("Hover cue wired to SW_Snt_Hover"),
				HoverSound->GetPathName().Contains(TEXT("SW_Snt_Hover")));
		}
	}

	// --- (3) Ambient actor CDO composition ----------------------------------------------------
	const ASntCityAmbience* AmbCDO = GetDefault<ASntCityAmbience>();
	TestNotNull(TEXT("ASntCityAmbience CDO exists"), AmbCDO);
	if (AmbCDO != nullptr)
	{
		const USoundBase* Loop = AmbCDO->GetAmbientLoop();
		TestNotNull(TEXT("Ambient ships a non-null loop sound"), Loop);
		if (Loop != nullptr)
		{
			TestTrue(TEXT("Ambient loop is a USoundBase"), Loop->IsA(USoundBase::StaticClass()));
			TestTrue(TEXT("Ambient loop wired to SW_Snt_CityAmbienceLoop"),
				Loop->GetPathName().Contains(TEXT("SW_Snt_CityAmbienceLoop")));
		}
		const UAudioComponent* Audio = AmbCDO->GetAmbientAudioComponent();
		TestNotNull(TEXT("Ambient composes a UAudioComponent"), Audio);
		if (Audio != nullptr)
		{
			TestTrue(TEXT("Ambient audio component auto-activates"), Audio->bAutoActivate);
		}
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
