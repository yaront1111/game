// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntCityCameraPawn.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"

namespace
{
constexpr float ZoomTargetSnapTolerance = 0.001f;

bool TryGetEdgeScrollInput(
	APlayerController* PlayerController,
	float BorderPx,
	FVector2D& OutInput)
{
	OutInput = FVector2D::ZeroVector;
	if (PlayerController == nullptr || BorderPx <= 0.0f)
	{
		return false;
	}

	int32 SizeX = 0;
	int32 SizeY = 0;
	PlayerController->GetViewportSize(SizeX, SizeY);
	if (SizeX <= 0 || SizeY <= 0)
	{
		return false;
	}

	float MouseX = 0.0f;
	float MouseY = 0.0f;
	if (!PlayerController->GetMousePosition(MouseX, MouseY))
	{
		return false;
	}

	OutInput.X = MouseX <= BorderPx ? -1.0f : (MouseX >= SizeX - BorderPx ? 1.0f : 0.0f);
	OutInput.Y = MouseY <= BorderPx ? 1.0f : (MouseY >= SizeY - BorderPx ? -1.0f : 0.0f);
	return !OutInput.IsNearlyZero();
}
}

ASntCityCameraPawn::ASntCityCameraPawn()
{
	TargetOrthoWidth = HomeOrthoWidth;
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
	FVector2D EdgeInput;
	if (bEdgeScrollEnabled && TryGetEdgeScrollInput(PlayerController, EdgeScrollBorderPx, EdgeInput))
	{
		FRotator PanRotation = PlayerController->GetControlRotation();
		PanRotation.Pitch = 0.0f;
		PanRotation.Roll = 0.0f;

		AddMovementInput(PanRotation.Vector(), EdgeInput.Y * EdgeScrollSpeed);
		AddMovementInput(
			FRotationMatrix(PanRotation).GetScaledAxis(EAxis::Y),
			EdgeInput.X * EdgeScrollSpeed);
	}

	if (bClampToBounds)
	{
		SetActorLocation(ClampToBounds(GetActorLocation(), PanBoundsMin, PanBoundsMax));
	}
}

void ASntCityCameraPawn::SetZoomModifier(float Value)
{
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
	SetCameraYaw(CurrentRotation.Yaw + YawDeltaDegrees);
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
	AddCameraYaw(ComputeRotateYawDelta(AxisValue, DeltaSeconds, RotateSpeed));
}

void ASntCityCameraPawn::ResetView()
{
	SetActorLocation(HomeLocation);
	SetCameraYaw(HomeYaw);
	SetZoomModifier(HomeOrthoWidth);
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
