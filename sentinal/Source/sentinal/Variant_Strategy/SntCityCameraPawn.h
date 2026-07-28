// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "StrategyPawn.h"
#include "SntCityCameraPawn.generated.h"

/**
 * Presentation-only city camera pawn for the Phase 1 shell.
 *
 * SetZoomModifier is virtual on AStrategyPawn so this pawn can intercept the
 * existing Strategy controller zoom commands and damp them toward a target.
 * RotateCamera applies the designer-tunable RotateSpeed while AddCameraYaw
 * remains a raw primitive for explicit yaw deltas.
 * Camera movement derives direction from live control rotation; input bindings
 * and the controller drag-scroll -45 degree constant are handled by P1-004.
 * City-specific Blueprint wiring and authored pan bounds are left to P1-004/P1-008.
 */
UCLASS()
class SENTINAL_API ASntCityCameraPawn : public AStrategyPawn
{
	GENERATED_BODY()

public:
	ASntCityCameraPawn();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetZoomModifier(float Value) override;

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void AddCameraYaw(float YawDeltaDegrees);

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void SetCameraYaw(float YawDegrees);

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void RotateCamera(float AxisValue, float DeltaSeconds);

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void ResetView();

	static float StepZoom(
		float Current,
		float Target,
		float DeltaSeconds,
		float Speed,
		float Min,
		float Max);

	/** Ease a 2D pan input velocity toward a target (RTS accel/decel), snapping near the target. */
	static FVector2D StepPanVelocity(
		FVector2D Current,
		FVector2D Target,
		float DeltaSeconds,
		float Speed);

	/** Normalize an edge-scroll input so a diagonal corner (1,1) pans at the same unit speed as a
	 *  single edge (1,0) instead of sqrt(2) faster. Zero input stays zero (no NaN from GetSafeNormal). */
	static FVector2D NormalizeEdgeScrollInput(FVector2D Raw);

	/** Pure edge-scroll DETECTION: per-axis {-1,0,+1} from cursor px vs viewport size + border. Left
	 *  border => X<0, right => X>0, top => Y>0, bottom => Y<0; centre / disabled / non-positive border /
	 *  degenerate viewport => zero. World/viewport-free + static so the detection is headless-testable
	 *  (TryGetEdgeScrollInput reads the live cursor/viewport then calls this). */
	static FVector2D ComputeEdgeScrollAxis(FVector2D MousePx, FVector2D ViewportSize, float BorderPx, bool bEnabled);

	/** Zoom-scaled pan multiplier: OrthoWidth / ReferenceOrthoWidth (monotonic in OrthoWidth, ==1 at the
	 *  reference zoom). Falls back to 1 when ReferenceOrthoWidth <= 0. */
	static float ComputePanSpeedScale(float OrthoWidth, float ReferenceOrthoWidth);

	/** Zoom-scaled pan MAX SPEED (cm/s) for the movement component: BaseMaxSpeed * the zoom pan scale.
	 *  Delivered via MaxSpeed (which is NOT unit-clamped) instead of the input vector (which
	 *  UFloatingPawnMovement clamps to unit length, capping any scale > 1). Monotonic in OrthoWidth,
	 *  == BaseMaxSpeed at the reference zoom; a negative base floors at 0. */
	static float ComputeScaledPanMaxSpeed(float BaseMaxSpeed, float OrthoWidth, float ReferenceOrthoWidth);

	static FVector ClampToBounds(FVector Location, FVector Min, FVector Max);

	static float ComputeRotateYawDelta(float AxisValue, float DeltaSeconds, float DegreesPerSecond);

	/** Ease a yaw toward a target along the shortest signed angle (wrap-aware), snapping near it. */
	static float StepYawToward(float CurrentYaw, float TargetYaw, float DeltaSeconds, float Speed);

	/** Snap a yaw to the nearest multiple of IncrementDegrees, normalized to (-180, 180]. */
	static float SnapYawToIncrement(float Yaw, float IncrementDegrees);

	/** Snap the eased rotation target to the nearest RotationSnapDegrees (called on rotate-input release). */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void SnapRotationToIncrement();

	/**
	 * Default pan half-extent (cm) — the authored curtain-wall centerline from tools/build_city.py
	 * (RING = 15000 + 700 = 15700). Used as the default PanBounds so the camera cannot pan into the
	 * void; per-map overridable via the PanBoundsMin/Max UPROPERTYs.
	 */
	static constexpr float SntCityWallHalfExtent = 15700.0f;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Zoom", meta = (ClampMin = "0.0"))
	float ZoomInterpSpeed = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Zoom", meta = (ClampMin = "1.0"))
	float MinZoom = 1000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Zoom", meta = (ClampMin = "1.0"))
	float MaxZoom = 2500.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Camera|Zoom")
	float TargetOrthoWidth = 1500.0f;

	/** Degrees per second applied by RotateCamera for full-scale rotate input. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Rotation", meta = (ClampMin = "0.0"))
	float RotateSpeed = 90.0f;

	/** On rotate-input release the eased rotation target snaps to the nearest multiple of this (0 disables snap). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Rotation", meta = (ClampMin = "0.0"))
	float RotationSnapDegrees = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|EdgeScroll")
	bool bEdgeScrollEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|EdgeScroll", meta = (ClampMin = "0.0"))
	float EdgeScrollBorderPx = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|EdgeScroll", meta = (ClampMin = "0.0"))
	float EdgeScrollSpeed = 1.0f;

	/** Reference OrthoWidth at which edge-scroll pan is unscaled (scale = OrthoWidth / this). Defaults to
	 *  the home zoom (1500) so pan feels nominal at home and proportionally faster zoomed out. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|EdgeScroll", meta = (ClampMin = "1.0"))
	float PanZoomReferenceOrthoWidth = 1500.0f;

	/** Interp speed for pan ease-in / ease-out (RTS camera "weight"); higher = snappier, matches zoom feel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Pan", meta = (ClampMin = "0.0"))
	float PanInterpSpeed = 6.0f;

	/** Eased per-axis pan input velocity (X = strafe, Y = forward), in input units. Presentation state. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Camera|Pan")
	FVector2D CurrentPanVelocity = FVector2D::ZeroVector;

	/** Pan speed (cm/s) at the reference zoom — captured from the inherited UFloatingPawnMovement's
	 *  MaxSpeed at BeginPlay. Tick scales it by OrthoWidth and writes it back to MaxSpeed so zoomed-out
	 *  pans proportionally faster (the scale must ride MaxSpeed, not the unit-clamped input vector). */
	float BasePanMaxSpeed = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Bounds")
	bool bClampToBounds = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Bounds")
	FVector PanBoundsMin = FVector(-SntCityWallHalfExtent, -SntCityWallHalfExtent, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Bounds")
	FVector PanBoundsMax = FVector(SntCityWallHalfExtent, SntCityWallHalfExtent, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Home")
	FVector HomeLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Home")
	float HomeYaw = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Home", meta = (ClampMin = "1.0"))
	float HomeOrthoWidth = 1500.0f;

	/** The eased rotation target the camera yaw damps toward each Tick (rotate input, snap-on-release, and ResetView all set it). */
	float TargetYaw = 0.0f;

	/** Transient smoothed-ResetView state: while true, Tick eases location toward ResetTargetLocation (yaw is the always-on TargetYaw damp). */
	bool bResettingView = false;
	FVector ResetTargetLocation = FVector::ZeroVector;
};
