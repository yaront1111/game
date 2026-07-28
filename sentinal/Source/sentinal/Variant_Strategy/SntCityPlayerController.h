// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "StrategyPlayerController.h"
#include "SntSelectable.h"
#include "SntCityPlayerController.generated.h"

class ASntCityCameraPawn;
class UInputAction;
class USoundBase;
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
	ASntCityPlayerController();

	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;

	/** Per-frame cursor-trace hover dispatch. The base Strategy template does not tick, so this
	 *  city-only override resolves the selectable under the cursor and drives its hover feedback. */
	virtual void PlayerTick(float DeltaTime) override;

	/** Pure, world-free diff of the previous vs new hovered selectable. When they differ by the
	 *  underlying object it emits exactly one exit (Prev, may be null) and one enter (New, may be
	 *  null); when they match it emits neither. The interface exposes no hovered-state getter, so
	 *  this helper only diffs Prev vs New and never reads state back through the interface. Static so
	 *  the trace->hover transition is unit-testable without a controller or world. */
	static void ComputeHoverTransition(
		const TScriptInterface<ISntSelectable>& Prev,
		const TScriptInterface<ISntSelectable>& New,
		TScriptInterface<ISntSelectable>& OutToUnhover,
		TScriptInterface<ISntSelectable>& OutToHover);

	/** Read-only accessor for the headless CDO test (data-driven cue default set in the ctor). */
	const USoundBase* GetHoverCueSound() const { return HoverCueSound; }

#if WITH_EDITOR && !UE_BUILD_SHIPPING
	/** Select the lowest-id live building representation through the normal click path. */
	UFUNCTION(Exec)
	bool SntDebugSelectFirstBuilding();

	/** Select the lowest-id live vehicle representation through the normal click path. */
	UFUNCTION(Exec)
	bool SntDebugSelectFirstVehicle();

	/** Strictly parse and select one live record-backed representation by entity id. */
	UFUNCTION(Exec)
	bool SntDebugSelectById(const FString& EntityIdText);

	/** Explicitly clear the local presentation selection through the normal click path. */
	UFUNCTION(Exec)
	bool SntDebugClearSelection();
#endif // WITH_EDITOR && !UE_BUILD_SHIPPING

protected:
	/** Input action for rotating the city camera around the vertical axis. */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* RotateCameraAction = nullptr;

	/** Cue played once when the cursor enters a new selectable (data-driven; ctor sets the default). */
	UPROPERTY(EditAnywhere, Category = "Audio")
	TObjectPtr<USoundBase> HoverCueSound;

	/** City drag-scroll follows the live camera yaw instead of the base's fixed isometric angle,
	 *  so dragging moves the world in the cursor direction at any rotation. */
	virtual float GetDragScrollYawDegrees() const override { return GetControlRotation().Yaw; }

private:
	void RotateCamera(const FInputActionValue& Value);
	void SnapRotationOnRelease(const FInputActionValue& Value);

	/** Resolve the selectable under the cursor and fire the hover enter/exit verbs for this frame.
	 *  Read-only: calls only the presentation On* verbs; mutates no record or the selection set. */
	void UpdateHover();

	TObjectPtr<ASntCityCameraPawn> CityCameraPawn;

	/** The single selectable currently under the cursor, or null. Presentation-only and read-only
	 *  w.r.t. simulation records; Transient + GC-tracked so a destroyed hovered actor is detectable. */
	UPROPERTY(Transient)
	TScriptInterface<ISntSelectable> CurrentHovered;
};
