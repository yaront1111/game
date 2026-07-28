// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntCityCameraPawn.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "GameFramework/PlayerController.h"

namespace
{
constexpr float ZoomTargetSnapTolerance = 0.001f;
constexpr float PanVelocitySnapTolerance = 0.001f;
constexpr float YawSnapToleranceDegrees = 0.01f;
constexpr float ResetLocationSnapToleranceCm = 1.0f;

bool TryGetEdgeScrollInput(
	APlayerController* PlayerController,
	float BorderPx,
	bool bEnabled,
	FVector2D& OutInput)
{
	OutInput = FVector2D::ZeroVector;
	if (PlayerController == nullptr)
	{
		return false;
	}

	int32 SizeX = 0;
	int32 SizeY = 0;
	PlayerController->GetViewportSize(SizeX, SizeY);

	float MouseX = 0.0f;
	float MouseY = 0.0f;
	if (!PlayerController->GetMousePosition(MouseX, MouseY))
	{
		return false;
	}

	// The per-axis decision is pure (cursor vs viewport + border + enabled); read live, then decide.
	OutInput = ASntCityCameraPawn::ComputeEdgeScrollAxis(
		FVector2D(MouseX, MouseY), FVector2D(SizeX, SizeY), BorderPx, bEnabled);
	return !OutInput.IsNearlyZero();
}
}

ASntCityCameraPawn::ASntCityCameraPawn()
{
	TargetOrthoWidth = HomeOrthoWidth;
}

void ASntCityCameraPawn::BeginPlay()
{
	Super::BeginPlay();
	// Start the eased rotation target at the placed yaw so there is no startup snap.
	TargetYaw = GetActorRotation().Yaw;

	// Capture the inherited movement component's configured MaxSpeed as the pan speed at the reference
	// zoom; Tick rescales MaxSpeed by OrthoWidth so zoomed-out pans proportionally faster (DoD #1). The
	// scale must ride MaxSpeed because UFloatingPawnMovement unit-clamps the input vector (capping >1).
	if (const UFloatingPawnMovement* Movement = FindComponentByClass<UFloatingPawnMovement>())
	{
		BasePanMaxSpeed = Movement->GetMaxSpeed();
	}
}

void ASntCityCameraPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UCameraComponent* CityCamera = GetCamera();
	if (CityCamera == nullptr)
	{
		return;
	}

	const float NextOrthoWidth = StepZoom(
		CityCamera->OrthoWidth,
		TargetOrthoWidth,
		DeltaSeconds,
		ZoomInterpSpeed,
		MinZoom,
		MaxZoom);
	CityCamera->SetOrthoWidth(NextOrthoWidth);

	APlayerController* PlayerController = Cast<APlayerController>(GetController());

	// Build this frame's desired pan input (zero when there is no edge input), then ease the pan
	// velocity toward it so pan accelerates in and decelerates to a stop, matching the damped zoom.
	// DeltaSeconds is used here ONLY because the camera is presentation (rail) — never in sim logic.
	// Deliver the zoom-proportional pan speed through the movement component's MaxSpeed, which is NOT
	// unit-clamped — unlike the pending input vector, which UFloatingPawnMovement clamps to unit length
	// (so a scale > 1 baked into the input is capped and zoomed-out would never pan faster). The eased
	// input below stays unit-length; MaxSpeed alone carries the OrthoWidth scale (DoD #1).
	if (BasePanMaxSpeed > 0.0f)
	{
		if (UFloatingPawnMovement* PanMovement = FindComponentByClass<UFloatingPawnMovement>())
		{
			PanMovement->MaxSpeed = ComputeScaledPanMaxSpeed(
				BasePanMaxSpeed, CityCamera->OrthoWidth, PanZoomReferenceOrthoWidth);
		}
	}

	FVector2D EdgeInput;
	FVector2D TargetPan = FVector2D::ZeroVector;
	if (TryGetEdgeScrollInput(PlayerController, EdgeScrollBorderPx, bEdgeScrollEnabled, EdgeInput))
	{
		// Normalize so a screen corner (both axes firing) pans at the same speed as a single edge. The
		// zoom scale rides MaxSpeed (above), so the input stays unit-length and is never clamped away.
		const FVector2D Dir = NormalizeEdgeScrollInput(EdgeInput);
		TargetPan = Dir * EdgeScrollSpeed;
		bResettingView = false; // a pan command interrupts an in-progress smoothed reset
	}
	CurrentPanVelocity = StepPanVelocity(CurrentPanVelocity, TargetPan, DeltaSeconds, PanInterpSpeed);

	if (!bResettingView && PlayerController != nullptr && !CurrentPanVelocity.IsNearlyZero())
	{
		FRotator PanRotation = PlayerController->GetControlRotation();
		PanRotation.Pitch = 0.0f;
		PanRotation.Roll = 0.0f;

		AddMovementInput(PanRotation.Vector(), CurrentPanVelocity.Y);
		AddMovementInput(
			FRotationMatrix(PanRotation).GetScaledAxis(EAxis::Y),
			CurrentPanVelocity.X);
	}

	// Smoothed ResetView (H-2.3): while resetting, ease location toward home (yaw is the always-on
	// TargetYaw damp below). Cleared on convergence or by the pan / rotate / zoom interrupts.
	if (bResettingView)
	{
		const FVector NewLocation = FMath::VInterpTo(
			GetActorLocation(), ResetTargetLocation, DeltaSeconds, ZoomInterpSpeed);
		SetActorLocation(NewLocation);
		if (NewLocation.Equals(ResetTargetLocation, ResetLocationSnapToleranceCm))
		{
			SetActorLocation(ResetTargetLocation);
			bResettingView = false;
		}
	}

	// Smoothed rotate-to-target (H-2.4): always ease the live yaw toward TargetYaw (rotate input,
	// snap-on-release, and ResetView all set TargetYaw). Shortest-path; presentation-only DeltaSeconds.
	{
		const float CurrentYaw = GetActorRotation().Yaw;
		const float EasedYaw = StepYawToward(CurrentYaw, TargetYaw, DeltaSeconds, ZoomInterpSpeed);
		if (!FMath::IsNearlyEqual(EasedYaw, CurrentYaw, YawSnapToleranceDegrees))
		{
			SetCameraYaw(EasedYaw);
		}
	}

	if (bClampToBounds)
	{
		SetActorLocation(ClampToBounds(GetActorLocation(), PanBoundsMin, PanBoundsMax));
	}
}

void ASntCityCameraPawn::SetZoomModifier(float Value)
{
	bResettingView = false; // a zoom command interrupts an in-progress smoothed reset
	const float LowerZoom = FMath::Min(MinZoom, MaxZoom);
	const float UpperZoom = FMath::Max(MinZoom, MaxZoom);
	TargetOrthoWidth = FMath::Clamp(Value, LowerZoom, UpperZoom);
}

void ASntCityCameraPawn::AddCameraYaw(float YawDeltaDegrees)
{
	const AController* CurrentController = GetController();
	const FRotator CurrentRotation = CurrentController != nullptr
		? CurrentController->GetControlRotation()
		: GetActorRotation();
	const float NewYaw = CurrentRotation.Yaw + YawDeltaDegrees;
	// Explicit instant yaw set: keep the eased target in sync so the Tick damp does not pull it back.
	TargetYaw = FRotator::NormalizeAxis(NewYaw);
	SetCameraYaw(NewYaw);
}

void ASntCityCameraPawn::SetCameraYaw(float YawDegrees)
{
	if (AController* CurrentController = GetController())
	{
		FRotator ControlRotation = CurrentController->GetControlRotation();
		ControlRotation.Yaw = YawDegrees;
		CurrentController->SetControlRotation(ControlRotation);
	}

	FRotator ActorRotation = GetActorRotation();
	ActorRotation.Yaw = YawDegrees;
	SetActorRotation(ActorRotation);
}

void ASntCityCameraPawn::RotateCamera(float AxisValue, float DeltaSeconds)
{
	if (AxisValue != 0.0f)
	{
		bResettingView = false; // a rotate command interrupts an in-progress smoothed reset
	}
	// Adjust the eased rotation target; Tick damps the live yaw toward it (smoothed rotate-to-target).
	TargetYaw = FRotator::NormalizeAxis(TargetYaw + ComputeRotateYawDelta(AxisValue, DeltaSeconds, RotateSpeed));
}

void ASntCityCameraPawn::SnapRotationToIncrement()
{
	// On rotate-input release, settle the eased target on the nearest increment (Tick eases the live yaw in).
	TargetYaw = SnapYawToIncrement(TargetYaw, RotationSnapDegrees);
}

void ASntCityCameraPawn::ResetView()
{
	CurrentPanVelocity = FVector2D::ZeroVector;

	// Smoothed reset: Tick eases location toward home; the always-on yaw damp eases toward TargetYaw.
	// SetZoomModifier clears bResettingView, so start the eased reset AFTER setting the zoom target.
	SetZoomModifier(HomeOrthoWidth);
	ResetTargetLocation = HomeLocation;
	TargetYaw = HomeYaw;
	bResettingView = true;
}

float ASntCityCameraPawn::StepZoom(
	float Current,
	float Target,
	float DeltaSeconds,
	float Speed,
	float Min,
	float Max)
{
	const float Lower = FMath::Min(Min, Max);
	const float Upper = FMath::Max(Min, Max);
	const float ClampedCurrent = FMath::Clamp(Current, Lower, Upper);
	const float ClampedTarget = FMath::Clamp(Target, Lower, Upper);

	if (DeltaSeconds <= 0.0f || Speed <= 0.0f)
	{
		return ClampedCurrent;
	}

	const float Interpolated = FMath::Clamp(
		FMath::FInterpTo(ClampedCurrent, ClampedTarget, DeltaSeconds, Speed),
		Lower,
		Upper);
	return FMath::IsNearlyEqual(Interpolated, ClampedTarget, ZoomTargetSnapTolerance)
		? ClampedTarget
		: Interpolated;
}

FVector2D ASntCityCameraPawn::StepPanVelocity(
	FVector2D Current,
	FVector2D Target,
	float DeltaSeconds,
	float Speed)
{
	if (DeltaSeconds <= 0.0f || Speed <= 0.0f)
	{
		return Current;
	}

	const FVector2D Interpolated = FMath::Vector2DInterpTo(Current, Target, DeltaSeconds, Speed);
	return (Interpolated - Target).IsNearlyZero(PanVelocitySnapTolerance) ? Target : Interpolated;
}

FVector2D ASntCityCameraPawn::NormalizeEdgeScrollInput(FVector2D Raw)
{
	// A corner fires both axes (length ~sqrt(2)); normalizing makes diagonal pan == single-edge pan.
	// Guard the zero vector so GetSafeNormal never feeds a NaN into AddMovementInput.
	return Raw.IsNearlyZero() ? FVector2D::ZeroVector : Raw.GetSafeNormal();
}

FVector2D ASntCityCameraPawn::ComputeEdgeScrollAxis(
	const FVector2D MousePx, const FVector2D ViewportSize, const float BorderPx, const bool bEnabled)
{
	// Guard disabled, a non-positive border, and a degenerate viewport (no div-by-zero / NaN) => no scroll.
	if (!bEnabled || BorderPx <= 0.0f || ViewportSize.X <= 0.0f || ViewportSize.Y <= 0.0f)
	{
		return FVector2D::ZeroVector;
	}

	return FVector2D(
		MousePx.X <= BorderPx ? -1.0f : (MousePx.X >= ViewportSize.X - BorderPx ? 1.0f : 0.0f),
		MousePx.Y <= BorderPx ? 1.0f : (MousePx.Y >= ViewportSize.Y - BorderPx ? -1.0f : 0.0f));
}

float ASntCityCameraPawn::ComputePanSpeedScale(float OrthoWidth, float ReferenceOrthoWidth)
{
	// Linear, monotonic in OrthoWidth, ==1 at the reference zoom; guard a non-positive reference.
	return (ReferenceOrthoWidth > 0.0f) ? FMath::Max(OrthoWidth, 0.0f) / ReferenceOrthoWidth : 1.0f;
}

float ASntCityCameraPawn::ComputeScaledPanMaxSpeed(float BaseMaxSpeed, float OrthoWidth, float ReferenceOrthoWidth)
{
	// The pan speed actually delivered to the movement component: base speed * zoom scale. Rides MaxSpeed
	// (unclamped) so a scale > 1 (zoomed out) is NOT capped the way a > 1 input vector would be. Monotonic
	// in OrthoWidth, == BaseMaxSpeed at the reference zoom; a negative base floors at 0 (no negative speed).
	return FMath::Max(BaseMaxSpeed, 0.0f) * ComputePanSpeedScale(OrthoWidth, ReferenceOrthoWidth);
}

float ASntCityCameraPawn::StepYawToward(float CurrentYaw, float TargetYaw, float DeltaSeconds, float Speed)
{
	if (DeltaSeconds <= 0.0f || Speed <= 0.0f)
	{
		return CurrentYaw;
	}

	// Shortest signed delta in [-180, 180] so 350 -> 10 turns +20 degrees, not -340.
	const float Delta = FRotator::NormalizeAxis(TargetYaw - CurrentYaw);
	if (FMath::Abs(Delta) <= YawSnapToleranceDegrees)
	{
		return CurrentYaw + Delta; // snap to the target angle
	}

	return CurrentYaw + Delta * FMath::Clamp(DeltaSeconds * Speed, 0.0f, 1.0f);
}

float ASntCityCameraPawn::SnapYawToIncrement(float Yaw, float IncrementDegrees)
{
	const float Snapped = IncrementDegrees > 0.0f ? FMath::GridSnap(Yaw, IncrementDegrees) : Yaw;
	return FRotator::NormalizeAxis(Snapped);
}

float ASntCityCameraPawn::ComputeRotateYawDelta(
	float AxisValue,
	float DeltaSeconds,
	float DegreesPerSecond)
{
	const float ClampedSpeed = FMath::Max(0.0f, DegreesPerSecond);
	if (DeltaSeconds <= 0.0f || ClampedSpeed <= 0.0f || AxisValue == 0.0f)
	{
		return 0.0f;
	}

	return AxisValue * ClampedSpeed * DeltaSeconds;
}

FVector ASntCityCameraPawn::ClampToBounds(FVector Location, FVector Min, FVector Max)
{
	const float LowerX = FMath::Min(Min.X, Max.X);
	const float UpperX = FMath::Max(Min.X, Max.X);
	const float LowerY = FMath::Min(Min.Y, Max.Y);
	const float UpperY = FMath::Max(Min.Y, Max.Y);

	return FVector(
		FMath::Clamp(Location.X, LowerX, UpperX),
		FMath::Clamp(Location.Y, LowerY, UpperY),
		Location.Z);
}
