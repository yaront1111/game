#if WITH_DEV_AUTOMATION_TESTS

#include "SntCityCameraPawn.h"

#include "Math/UnrealMathUtility.h"
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntCityCameraPawnZoomDampingTest,
	"Sentinal.Presentation.CityCameraPawn.ZoomDamping",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntCityCameraPawnZoomDampingTest::RunTest(const FString& Parameters)
{
	const float MinZoom = 1000.0f;
	const float MaxZoom = 2500.0f;
	const float CurrentZoom = 1500.0f;
	const float TargetZoom = 2000.0f;
	const float DeltaSeconds = 1.0f / 60.0f;
	const float InterpSpeed = 8.0f;

	const float FirstStep = ASntCityCameraPawn::StepZoom(
		CurrentZoom,
		TargetZoom,
		DeltaSeconds,
		InterpSpeed,
		MinZoom,
		MaxZoom);
	TestTrue(TEXT("Zoom step moves toward target"), FirstStep > CurrentZoom);
	TestTrue(TEXT("Zoom step does not overshoot target"), FirstStep < TargetZoom);
	TestFalse(TEXT("Zoom step is damped rather than stationary"), FMath::IsNearlyEqual(FirstStep, CurrentZoom));
	TestFalse(TEXT("Zoom step is damped rather than snapping"), FMath::IsNearlyEqual(FirstStep, TargetZoom));

	float ConvergedZoom = CurrentZoom;
	for (int32 Iteration = 0; Iteration < 120; ++Iteration)
	{
		ConvergedZoom = ASntCityCameraPawn::StepZoom(
			ConvergedZoom,
			TargetZoom,
			DeltaSeconds,
			InterpSpeed,
			MinZoom,
			MaxZoom);
	}
	TestTrue(
		TEXT("Zoom damping converges to the target"),
		FMath::IsNearlyEqual(ConvergedZoom, TargetZoom, KINDA_SMALL_NUMBER));

	const float AboveMax = ASntCityCameraPawn::StepZoom(
		2400.0f,
		4000.0f,
		1.0f,
		InterpSpeed,
		MinZoom,
		MaxZoom);
	TestEqual(TEXT("Zoom target clamps to max"), AboveMax, MaxZoom);

	const float BelowMin = ASntCityCameraPawn::StepZoom(
		1100.0f,
		-4000.0f,
		1.0f,
		InterpSpeed,
		MinZoom,
		MaxZoom);
	TestEqual(TEXT("Zoom target clamps to min"), BelowMin, MinZoom);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntCityCameraPawnBoundsTest,
	"Sentinal.Presentation.CityCameraPawn.BoundsClamp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntCityCameraPawnBoundsTest::RunTest(const FString& Parameters)
{
	const FVector MinBounds(-100.0f, -200.0f, 0.0f);
	const FVector MaxBounds(300.0f, 400.0f, 0.0f);

	const FVector Inside(10.0f, 20.0f, 900.0f);
	TestEqual(
		TEXT("Inside location remains unchanged"),
		ASntCityCameraPawn::ClampToBounds(Inside, MinBounds, MaxBounds),
		Inside);

	const FVector HighXLowY(1000.0f, -500.0f, 42.0f);
	TestEqual(
		TEXT("High X and low Y clamp while Z is preserved"),
		ASntCityCameraPawn::ClampToBounds(HighXLowY, MinBounds, MaxBounds),
		FVector(MaxBounds.X, MinBounds.Y, HighXLowY.Z));

	const FVector LowXHighY(-500.0f, 1000.0f, -99.0f);
	TestEqual(
		TEXT("Low X and high Y clamp while Z is preserved"),
		ASntCityCameraPawn::ClampToBounds(LowXHighY, MinBounds, MaxBounds),
		FVector(MinBounds.X, MaxBounds.Y, LowXHighY.Z));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntCityCameraPawnRotateSpeedTest,
	"Sentinal.Presentation.CityCameraPawn.RotateSpeed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntCityCameraPawnRotateSpeedTest::RunTest(const FString& Parameters)
{
	const FFloatProperty* RotateSpeedProperty = FindFProperty<FFloatProperty>(
		ASntCityCameraPawn::StaticClass(),
		TEXT("RotateSpeed"));
	TestTrue(TEXT("RotateSpeed is exposed as a reflected float property"), RotateSpeedProperty != nullptr);
	if (RotateSpeedProperty == nullptr)
	{
		return false;
	}

	const ASntCityCameraPawn* DefaultPawn = GetDefault<ASntCityCameraPawn>();
	const float DefaultRotateSpeed = RotateSpeedProperty->GetPropertyValue_InContainer(DefaultPawn);
	TestTrue(TEXT("Default rotate speed is positive"), DefaultRotateSpeed > 0.0f);

	const float AxisValue = 0.5f;
	const float DeltaSeconds = 0.25f;
	const float ExpectedYawDelta = AxisValue * DefaultRotateSpeed * DeltaSeconds;
	TestTrue(
		TEXT("Rotate yaw delta scales by axis, rotate speed, and delta time"),
		FMath::IsNearlyEqual(
			ASntCityCameraPawn::ComputeRotateYawDelta(AxisValue, DeltaSeconds, DefaultRotateSpeed),
			ExpectedYawDelta));

	TestEqual(
		TEXT("Zero delta time produces no yaw delta"),
		ASntCityCameraPawn::ComputeRotateYawDelta(1.0f, 0.0f, DefaultRotateSpeed),
		0.0f);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntCityCameraPanDampingTest,
	"Sentinal.Presentation.CityCameraPawn.PanDamping",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntCityCameraPanDampingTest::RunTest(const FString& Parameters)
{
	const float DeltaSeconds = 1.0f / 60.0f;
	const float InterpSpeed = 6.0f;
	const FVector2D Target(1.0, 0.0);

	// (b) A single ease-in step moves toward the target, no overshoot, damped (not stationary, not snapped).
	const FVector2D FirstStep = ASntCityCameraPawn::StepPanVelocity(
		FVector2D::ZeroVector, Target, DeltaSeconds, InterpSpeed);
	TestTrue(TEXT("Pan step moves toward target on X"), FirstStep.X > 0.0 && FirstStep.X < Target.X);
	TestTrue(TEXT("Pan step leaves the zero axis at zero"), FMath::IsNearlyEqual(FirstStep.Y, 0.0));
	TestFalse(TEXT("Pan step is damped rather than stationary"), FirstStep.Equals(FVector2D::ZeroVector));
	TestFalse(TEXT("Pan step is damped rather than snapping to target"), FirstStep.Equals(Target));

	// (a) Ease-in converges to the target velocity.
	FVector2D Converged = FVector2D::ZeroVector;
	for (int32 Iteration = 0; Iteration < 120; ++Iteration)
	{
		Converged = ASntCityCameraPawn::StepPanVelocity(Converged, Target, DeltaSeconds, InterpSpeed);
	}
	TestTrue(
		TEXT("Pan damping converges to the target velocity"),
		Converged.Equals(Target, KINDA_SMALL_NUMBER));

	// (c) Ease-out: from a moving velocity toward zero it decelerates monotonically to a stop.
	const FVector2D Moving(1.0, 0.0);
	const FVector2D EaseOutStep = ASntCityCameraPawn::StepPanVelocity(
		Moving, FVector2D::ZeroVector, DeltaSeconds, InterpSpeed);
	TestTrue(TEXT("Ease-out decelerates (magnitude decreases)"), EaseOutStep.X < Moving.X);
	TestTrue(TEXT("Ease-out does not jump to zero in one step"), EaseOutStep.X > 0.0);

	FVector2D Decel = Moving;
	double PreviousX = Decel.X + 1.0;
	bool bMonotonic = true;
	for (int32 Iteration = 0; Iteration < 240; ++Iteration)
	{
		Decel = ASntCityCameraPawn::StepPanVelocity(Decel, FVector2D::ZeroVector, DeltaSeconds, InterpSpeed);
		if (Decel.X > PreviousX)
		{
			bMonotonic = false;
			break;
		}
		PreviousX = Decel.X;
	}
	TestTrue(TEXT("Ease-out is monotonically non-increasing"), bMonotonic);
	TestTrue(TEXT("Ease-out converges to a full stop"), Decel.Equals(FVector2D::ZeroVector, KINDA_SMALL_NUMBER));

	// (d) Degenerate inputs return Current unchanged (Speed<=0 must NOT snap to target).
	const FVector2D Held(0.5, 0.3);
	TestTrue(
		TEXT("Non-positive DeltaSeconds returns Current unchanged"),
		ASntCityCameraPawn::StepPanVelocity(Held, Target, 0.0f, InterpSpeed).Equals(Held));
	TestTrue(
		TEXT("Non-positive Speed returns Current unchanged"),
		ASntCityCameraPawn::StepPanVelocity(Held, Target, DeltaSeconds, 0.0f).Equals(Held));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntCityCameraPawnBoundsDefaultsTest,
	"Sentinal.Presentation.CityCameraPawn.BoundsDefaults",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntCityCameraPawnBoundsDefaultsTest::RunTest(const FString& Parameters)
{
	const ASntCityCameraPawn* CDO = GetDefault<ASntCityCameraPawn>();
	TestNotNull(TEXT("Camera CDO exists"), CDO);
	if (CDO == nullptr)
	{
		return false;
	}

	// AC-1 sane-bounds: the pan clamp is ON by default (was false). Property is protected -> reflection.
	const FBoolProperty* ClampProperty = FindFProperty<FBoolProperty>(
		ASntCityCameraPawn::StaticClass(), TEXT("bClampToBounds"));
	TestNotNull(TEXT("bClampToBounds is a reflected bool property"), ClampProperty);
	if (ClampProperty != nullptr)
	{
		TestTrue(TEXT("bClampToBounds defaults to true"), ClampProperty->GetPropertyValue_InContainer(CDO));
	}

	// Pan bounds derive from the authored wall half-extent, not the +-100000 placeholder.
	const float Extent = ASntCityCameraPawn::SntCityWallHalfExtent;
	TestEqual(TEXT("Wall half-extent matches the authored build_city extent"), Extent, 15700.0f);

	const FStructProperty* MinProperty = FindFProperty<FStructProperty>(
		ASntCityCameraPawn::StaticClass(), TEXT("PanBoundsMin"));
	const FStructProperty* MaxProperty = FindFProperty<FStructProperty>(
		ASntCityCameraPawn::StaticClass(), TEXT("PanBoundsMax"));
	TestNotNull(TEXT("PanBoundsMin is a reflected struct property"), MinProperty);
	TestNotNull(TEXT("PanBoundsMax is a reflected struct property"), MaxProperty);
	if (MinProperty != nullptr && MaxProperty != nullptr)
	{
		const FVector MinValue = *MinProperty->ContainerPtrToValuePtr<FVector>(CDO);
		const FVector MaxValue = *MaxProperty->ContainerPtrToValuePtr<FVector>(CDO);
		TestEqual(TEXT("PanBoundsMin is the negative wall extent on X/Y"), MinValue, FVector(-Extent, -Extent, 0.0f));
		TestEqual(TEXT("PanBoundsMax is the positive wall extent on X/Y"), MaxValue, FVector(Extent, Extent, 0.0f));
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntCityCameraPawnResetYawTest,
	"Sentinal.Presentation.CityCameraPawn.ResetYawEase",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntCityCameraPawnResetYawTest::RunTest(const FString& Parameters)
{
	const float DeltaSeconds = 1.0f / 60.0f;
	const float Speed = 8.0f;

	// Single step eases toward the target (shortest path), no overshoot, damped.
	const float Step = ASntCityCameraPawn::StepYawToward(0.0f, 90.0f, DeltaSeconds, Speed);
	TestTrue(TEXT("Yaw step moves toward target without overshoot"), Step > 0.0f && Step < 90.0f);

	// Wrap-aware: 350 -> 10 takes the +20 shortest path (increases past 350 toward 370), not -340.
	const float WrapStep = ASntCityCameraPawn::StepYawToward(350.0f, 10.0f, DeltaSeconds, Speed);
	TestTrue(TEXT("Wrapping yaw eases the short way (increasing past 350)"), WrapStep > 350.0f);
	TestTrue(TEXT("Wrapping yaw does not overshoot the +20 target (370)"), WrapStep < 370.0f);

	// Converges to the target yaw.
	float Converged = 0.0f;
	for (int32 Iteration = 0; Iteration < 240; ++Iteration)
	{
		Converged = ASntCityCameraPawn::StepYawToward(Converged, 90.0f, DeltaSeconds, Speed);
	}
	TestTrue(TEXT("Yaw ease converges to the target"), FMath::IsNearlyEqual(Converged, 90.0f, 0.1f));

	// Degenerate inputs return Current unchanged.
	TestEqual(
		TEXT("Non-positive DeltaSeconds returns Current yaw"),
		ASntCityCameraPawn::StepYawToward(42.0f, 90.0f, 0.0f, Speed), 42.0f);
	TestEqual(
		TEXT("Non-positive Speed returns Current yaw"),
		ASntCityCameraPawn::StepYawToward(42.0f, 90.0f, DeltaSeconds, 0.0f), 42.0f);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntCityCameraRotationSnapTest,
	"Sentinal.Presentation.CityCameraPawn.RotationSnapAndInterp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntCityCameraRotationSnapTest::RunTest(const FString& Parameters)
{
	// SnapYawToIncrement rounds to the NEAREST multiple and normalizes to (-180, 180].
	TestEqual(TEXT("43 snaps up to 45"), ASntCityCameraPawn::SnapYawToIncrement(43.0f, 45.0f), 45.0f);
	TestEqual(TEXT("22 snaps down to 0 (nearest)"), ASntCityCameraPawn::SnapYawToIncrement(22.0f, 45.0f), 0.0f);
	TestEqual(TEXT("47 snaps to 45"), ASntCityCameraPawn::SnapYawToIncrement(47.0f, 45.0f), 45.0f);
	TestEqual(TEXT("90 stays at 90"), ASntCityCameraPawn::SnapYawToIncrement(90.0f, 45.0f), 90.0f);
	TestEqual(TEXT("358 snaps to 360 then normalizes to 0"), ASntCityCameraPawn::SnapYawToIncrement(358.0f, 45.0f), 0.0f);
	TestEqual(TEXT("-43 snaps to -45"), ASntCityCameraPawn::SnapYawToIncrement(-43.0f, 45.0f), -45.0f);
	TestEqual(TEXT("Zero increment is a no-op (normalized)"), ASntCityCameraPawn::SnapYawToIncrement(37.0f, 0.0f), 37.0f);

	const float DeltaSeconds = 1.0f / 60.0f;
	const float Speed = 8.0f;

	// StepYawToward takes the SHORT path across the +-180 wrap: 170 -> -170 eases the +20 way (toward 190),
	// never the -340 way.
	const float WrapStep = ASntCityCameraPawn::StepYawToward(170.0f, -170.0f, DeltaSeconds, Speed);
	TestTrue(TEXT("170 -> -170 eases the short way (yaw increases past 170)"), WrapStep > 170.0f);
	TestTrue(TEXT("170 -> -170 does not overshoot the +20 target (190)"), WrapStep < 190.0f);

	// Converges to the wrapped target with no residual.
	float Converged = 170.0f;
	for (int32 Iteration = 0; Iteration < 240; ++Iteration)
	{
		Converged = ASntCityCameraPawn::StepYawToward(Converged, -170.0f, DeltaSeconds, Speed);
	}
	TestTrue(
		TEXT("Yaw ease converges to the wrapped target"),
		FMath::IsNearlyEqual(FRotator::NormalizeAxis(Converged - (-170.0f)), 0.0f, 0.1f));

	// Degenerate dt returns current.
	TestEqual(
		TEXT("Non-positive dt returns current yaw"),
		ASntCityCameraPawn::StepYawToward(33.0f, 90.0f, 0.0f, Speed), 33.0f);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntCityCameraPanScaleTest,
	"Sentinal.Presentation.CityCameraPawn.PanScaleAndCorner",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntCityCameraPanScaleTest::RunTest(const FString& Parameters)
{
	// (a) Pan speed scales monotonically with OrthoWidth and is exactly 1.0 at the reference (home) zoom.
	const float Reference = 1500.0f;
	const float ScaleOut = ASntCityCameraPawn::ComputePanSpeedScale(2500.0f, Reference);
	const float ScaleHome = ASntCityCameraPawn::ComputePanSpeedScale(1500.0f, Reference);
	const float ScaleIn = ASntCityCameraPawn::ComputePanSpeedScale(1000.0f, Reference);
	TestTrue(TEXT("Pan scale grows when zoomed out (larger OrthoWidth)"), ScaleOut > ScaleHome);
	TestTrue(TEXT("Pan scale shrinks when zoomed in (smaller OrthoWidth)"), ScaleHome > ScaleIn);
	TestEqual(TEXT("Pan scale is exactly 1.0 at the reference zoom"), ScaleHome, 1.0f);

	// Degenerate reference falls back to unit scale (no div-by-zero, no surprise speed).
	TestEqual(TEXT("Zero reference falls back to unit scale"),
		ASntCityCameraPawn::ComputePanSpeedScale(2500.0f, 0.0f), 1.0f);
	TestEqual(TEXT("Negative reference falls back to unit scale"),
		ASntCityCameraPawn::ComputePanSpeedScale(2500.0f, -10.0f), 1.0f);

	// (b) Corner normalization: a diagonal corner pans at the SAME unit speed as a single edge.
	const FVector2D Corner = ASntCityCameraPawn::NormalizeEdgeScrollInput(FVector2D(1.0, 1.0));
	const FVector2D Edge = ASntCityCameraPawn::NormalizeEdgeScrollInput(FVector2D(1.0, 0.0));
	TestTrue(TEXT("Corner input is normalized to unit length"),
		FMath::IsNearlyEqual(Corner.Size(), 1.0, KINDA_SMALL_NUMBER));
	TestTrue(TEXT("Single-edge input stays unit length"),
		FMath::IsNearlyEqual(Edge.Size(), 1.0, KINDA_SMALL_NUMBER));
	TestTrue(TEXT("Corner is not faster than a single edge (no sqrt(2) diagonal)"),
		FMath::IsNearlyEqual(Corner.Size(), Edge.Size(), KINDA_SMALL_NUMBER));

	// Zero input stays zero (GetSafeNormal guard) so no NaN ever reaches AddMovementInput.
	const FVector2D Zero = ASntCityCameraPawn::NormalizeEdgeScrollInput(FVector2D::ZeroVector);
	TestTrue(TEXT("Zero edge input normalizes to zero"), Zero.IsNearlyZero());
	TestFalse(TEXT("Zero edge input contains no NaN"), Zero.ContainsNaN());

	// (c) DELIVERED pan speed: the zoom scale must reach the pawn via the movement component's MaxSpeed
	// (NOT the input vector, which UFloatingPawnMovement clamps to unit length — the prior defect capped
	// every scale > 1, so zoomed-out never panned faster than home). ComputeScaledPanMaxSpeed is that
	// delivered speed; assert it is monotonic in OrthoWidth and actually exceeds the base when zoomed out.
	const float Base = 1200.0f;
	const float SpeedOut = ASntCityCameraPawn::ComputeScaledPanMaxSpeed(Base, 2500.0f, Reference);
	const float SpeedHome = ASntCityCameraPawn::ComputeScaledPanMaxSpeed(Base, 1500.0f, Reference);
	const float SpeedIn = ASntCityCameraPawn::ComputeScaledPanMaxSpeed(Base, 1000.0f, Reference);
	TestTrue(TEXT("Delivered pan speed exceeds base when zoomed out (not capped to base)"), SpeedOut > Base);
	TestTrue(TEXT("Delivered pan speed equals base at the reference (home) zoom"),
		FMath::IsNearlyEqual(SpeedHome, Base, KINDA_SMALL_NUMBER));
	TestTrue(TEXT("Delivered pan speed is below base when zoomed in"), SpeedIn < Base);
	TestTrue(TEXT("Delivered pan speed is monotonic in OrthoWidth (out > home > in)"),
		SpeedOut > SpeedHome && SpeedHome > SpeedIn);
	TestEqual(TEXT("Zero base yields zero delivered speed"),
		ASntCityCameraPawn::ComputeScaledPanMaxSpeed(0.0f, 2500.0f, Reference), 0.0f);
	TestEqual(TEXT("Degenerate reference falls back to the base speed"),
		ASntCityCameraPawn::ComputeScaledPanMaxSpeed(Base, 2500.0f, 0.0f), Base);
	TestTrue(TEXT("Negative base floors at zero (no negative speed)"),
		ASntCityCameraPawn::ComputeScaledPanMaxSpeed(-50.0f, 2500.0f, Reference) >= 0.0f);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntCityCameraEdgeScrollTest,
	"Sentinal.Presentation.CityCameraPawn.EdgeScrollAxis",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntCityCameraEdgeScrollTest::RunTest(const FString& Parameters)
{
	const FVector2D Size(1920.0, 1080.0);
	const float Border = 20.0f;
	auto Axis = [&](const double X, const double Y, const bool bEnabled = true)
	{
		return ASntCityCameraPawn::ComputeEdgeScrollAxis(FVector2D(X, Y), Size, Border, bEnabled);
	};

	// Each border drives the correct SINGLE axis (X: left -1 / right +1; Y: top +1 / bottom -1).
	TestTrue(TEXT("left border => X -1"), Axis(10, 540).Equals(FVector2D(-1.0, 0.0)));
	TestTrue(TEXT("right border => X +1"), Axis(1910, 540).Equals(FVector2D(1.0, 0.0)));
	TestTrue(TEXT("top border => Y +1"), Axis(960, 10).Equals(FVector2D(0.0, 1.0)));
	TestTrue(TEXT("bottom border => Y -1"), Axis(960, 1070).Equals(FVector2D(0.0, -1.0)));

	// Centre => no scroll.
	TestTrue(TEXT("centre => zero"), Axis(960, 540).Equals(FVector2D::ZeroVector));

	// Corners fire BOTH axes (so a diagonal is detected; NormalizeEdgeScrollInput then unit-scales it).
	TestTrue(TEXT("top-left corner => (-1, +1)"), Axis(5, 5).Equals(FVector2D(-1.0, 1.0)));
	TestTrue(TEXT("bottom-right corner => (+1, -1)"), Axis(1915, 1075).Equals(FVector2D(1.0, -1.0)));

	// Disabled => zero regardless of cursor position (the bEdgeScrollEnabled gate).
	TestTrue(TEXT("disabled => zero at a border"), Axis(10, 540, false).Equals(FVector2D::ZeroVector));

	// Degenerate inputs => zero, no div-by-zero / NaN.
	const FVector2D ZeroViewport =
		ASntCityCameraPawn::ComputeEdgeScrollAxis(FVector2D(10, 10), FVector2D::ZeroVector, Border, true);
	TestTrue(TEXT("zero viewport => zero"), ZeroViewport.Equals(FVector2D::ZeroVector));
	TestFalse(TEXT("zero viewport produces no NaN"), ZeroViewport.ContainsNaN());
	TestTrue(TEXT("non-positive border => zero"),
		ASntCityCameraPawn::ComputeEdgeScrollAxis(FVector2D(10, 540), Size, 0.0f, true).Equals(FVector2D::ZeroVector));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
