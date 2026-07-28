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
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "SntCityCameraPawn.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/World.h"

namespace
{
/** Resolve an actor under the cursor to its ISntSelectable view, or an empty interface when it does
 *  not implement the contract. Mirrors AStrategyPlayerController's click-select resolution (same
 *  USntSelectable check + Cast) so hover and click agree on what is selectable. Uniquely named to
 *  avoid an anonymous-namespace symbol clash with the base controller's helper under unity builds. */
TScriptInterface<ISntSelectable> MakeHoverSelectable(UObject* Object)
{
	TScriptInterface<ISntSelectable> Selectable;
	if (Object == nullptr || !Object->GetClass()->ImplementsInterface(USntSelectable::StaticClass()))
	{
		return Selectable;
	}

	ISntSelectable* Interface = Cast<ISntSelectable>(Object);
	if (Interface != nullptr)
	{
		Selectable.SetObject(Object);
		Selectable.SetInterface(Interface);
	}
	return Selectable;
}
}

ASntCityPlayerController::ASntCityPlayerController()
{
	// Data-driven hover cue default — the ONLY place the asset path appears (DoD #4). A missing
	// asset leaves the field null (caught by the headless CDO test); the play call is null-guarded.
	static ConstructorHelpers::FObjectFinder<USoundBase> HoverFinder(
		TEXT("/Game/Sentinal/Audio/SW_Snt_Hover.SW_Snt_Hover"));
	if (HoverFinder.Succeeded())
	{
		HoverCueSound = HoverFinder.Object;
	}
}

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
		EnhancedInputComponent->BindAction(
			RotateCameraAction,
			ETriggerEvent::Completed,
			this,
			&ASntCityPlayerController::SnapRotationOnRelease);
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

void ASntCityPlayerController::SnapRotationOnRelease(const FInputActionValue& Value)
{
	// On rotate-input release, settle the camera on the nearest rotation increment (eased in by the pawn).
	if (CityCameraPawn != nullptr)
	{
		CityCameraPawn->SnapRotationToIncrement();
	}
}

void ASntCityPlayerController::ComputeHoverTransition(
	const TScriptInterface<ISntSelectable>& Prev,
	const TScriptInterface<ISntSelectable>& New,
	TScriptInterface<ISntSelectable>& OutToUnhover,
	TScriptInterface<ISntSelectable>& OutToHover)
{
	// Diff by underlying UObject identity. When the hovered object is unchanged there is no
	// transition; when it changes we emit exactly one exit (Prev) and one enter (New), either of
	// which may be null (null Prev = entering from empty space; null New = leaving to empty space).
	if (Prev.GetObject() == New.GetObject())
	{
		OutToUnhover = TScriptInterface<ISntSelectable>();
		OutToHover = TScriptInterface<ISntSelectable>();
		return;
	}

	OutToUnhover = Prev;
	OutToHover = New;
}

void ASntCityPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	// Hover is a local-player presentation concern. PlayerTick already only runs for controllers
	// with a UPlayer, but gate explicitly so the per-frame cursor trace stays city local-PC only.
	if (IsLocalPlayerController())
	{
		UpdateHover();
	}
}

void ASntCityPlayerController::UpdateHover()
{
	// If the hovered actor was destroyed since last frame, drop it WITHOUT firing a verb on the stale
	// object (silent exit), so OnSntUnhovered is never called on a dead pointer.
	if (CurrentHovered.GetObject() != nullptr && !IsValid(CurrentHovered.GetObject()))
	{
		CurrentHovered = TScriptInterface<ISntSelectable>();
	}

	// Cursor trace on the same channel as click-select. No blocking hit (empty space, a
	// non-selectable, or no cursor) resolves to null, which cleanly exits the current hover.
	FHitResult Hit;
	GetHitResultUnderCursorByChannel(SelectionTraceChannel, false, Hit);
	const TScriptInterface<ISntSelectable> NewHovered =
		Hit.bBlockingHit ? MakeHoverSelectable(Hit.GetActor()) : TScriptInterface<ISntSelectable>();

	// Emit at most one exit + one enter for the single current hover, then commit. READ-ONLY: only
	// the presentation On* verbs are called here; no record or selection-set mutation.
	TScriptInterface<ISntSelectable> ToUnhover;
	TScriptInterface<ISntSelectable> ToHover;
	ComputeHoverTransition(CurrentHovered, NewHovered, ToUnhover, ToHover);

	if (ToUnhover.GetInterface() != nullptr)
	{
		ToUnhover->OnSntUnhovered();
	}
	if (ToHover.GetInterface() != nullptr)
	{
		ToHover->OnSntHovered();
		// Presentation tick on hover-enter only (CurrentHovered de-dupes), null-guarded.
		if (HoverCueSound != nullptr)
		{
			UGameplayStatics::PlaySound2D(this, HoverCueSound);
		}
	}

	CurrentHovered = NewHovered;
}
