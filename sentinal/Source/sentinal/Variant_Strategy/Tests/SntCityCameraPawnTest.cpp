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

#endif // WITH_DEV_AUTOMATION_TESTS
