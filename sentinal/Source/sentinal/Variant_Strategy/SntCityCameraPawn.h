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

	static FVector ClampToBounds(FVector Location, FVector Min, FVector Max);

	static float ComputeRotateYawDelta(float AxisValue, float DeltaSeconds, float DegreesPerSecond);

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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|EdgeScroll")
	bool bEdgeScrollEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|EdgeScroll", meta = (ClampMin = "0.0"))
	float EdgeScrollBorderPx = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|EdgeScroll", meta = (ClampMin = "0.0"))
	float EdgeScrollSpeed = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Bounds")
	bool bClampToBounds = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Bounds")
	FVector PanBoundsMin = FVector(-100000.0f, -100000.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Bounds")
	FVector PanBoundsMax = FVector(100000.0f, 100000.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Home")
	FVector HomeLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Home")
	float HomeYaw = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Home", meta = (ClampMin = "1.0"))
	float HomeOrthoWidth = 1500.0f;
};
