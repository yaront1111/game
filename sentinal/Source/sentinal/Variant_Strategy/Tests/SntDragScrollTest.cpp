#if WITH_DEV_AUTOMATION_TESTS

#include "StrategyPlayerController.h"

#include "Math/UnrealMathUtility.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntDragScrollYawTest,
	"Sentinal.Presentation.CityCamera.DragScrollYaw",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntDragScrollYawTest::RunTest(const FString& Parameters)
{
	// Fixed screen drag: StartPos - CurrentPos = (40, 30). Multiplier 0.1 -> offset magnitude 5.
	// Explicit tolerance throughout: the offset components mix float (multiplier) and double (LWC
	// FVector), so the default IsNearlyEqual tolerance is too tight for a meaningful comparison.
	const FVector2D StartPos(100.0f, 40.0f);
	const FVector2D CurrentPos(60.0f, 10.0f);
	const float Mult = 0.1f;
	const FVector2D D = StartPos - CurrentPos; // (40, 30)
	const float Tol = 1.e-3f;

	const FVector Yaw0 = AStrategyPlayerController::ComputeDragScrollWorldOffset(StartPos, CurrentPos, 0.0f, Mult);
	const FVector Yaw90 = AStrategyPlayerController::ComputeDragScrollWorldOffset(StartPos, CurrentPos, 90.0f, Mult);
	const FVector Yaw180 = AStrategyPlayerController::ComputeDragScrollWorldOffset(StartPos, CurrentPos, 180.0f, Mult);
	const FVector Yaw45 = AStrategyPlayerController::ComputeDragScrollWorldOffset(StartPos, CurrentPos, -45.0f, Mult);

	// (2) Yaw 0: screen (X,Y) maps straight to world (X,Y) * mult.
	TestEqual(TEXT("Yaw 0 offset == (D.X, D.Y) * mult"), Yaw0, FVector(D.X * Mult, D.Y * Mult, 0.0f), Tol);

	// (3) Yaw 90: UE +yaw rotates (X,Y) -> (-Y,X), so the offset becomes (-D.Y, D.X) * mult and is
	// perpendicular to the Yaw 0 offset (the offset genuinely rotates with the camera yaw).
	TestEqual(TEXT("Yaw 90 offset == (-D.Y, D.X) * mult"), Yaw90, FVector(-D.Y * Mult, D.X * Mult, 0.0f), Tol);
	TestTrue(TEXT("Yaw 90 offset is perpendicular to Yaw 0 offset"),
		FMath::IsNearlyZero(FVector::DotProduct(Yaw90, Yaw0), Tol));

	// (4) Yaw 180: exact negation of the Yaw 0 offset.
	TestEqual(TEXT("Yaw 180 offset == -Yaw0 offset"), Yaw180, -Yaw0, Tol);

	// (1) Yaw -45 reproduces the legacy isometric offset (regression-pins the pre-extraction formula).
	const FVector LegacyExpected = FRotator(0.0f, -45.0f, 0.0f).RotateVector(FVector(D.X, D.Y, 0.0f)) * Mult;
	TestEqual(TEXT("Yaw -45 reproduces the legacy iso offset"), Yaw45, LegacyExpected, Tol);

	// (5a) Rotation is an isometry: magnitude is identical across all yaws (== |D| * mult).
	const float BaseMag = Yaw0.Size();
	TestEqual(TEXT("Base offset magnitude is |D| * mult"), BaseMag, static_cast<float>(D.Size()) * Mult, Tol);
	TestEqual(TEXT("Yaw 90 preserves magnitude"), static_cast<float>(Yaw90.Size()), BaseMag, Tol);
	TestEqual(TEXT("Yaw 180 preserves magnitude"), static_cast<float>(Yaw180.Size()), BaseMag, Tol);
	TestEqual(TEXT("Yaw -45 preserves magnitude"), static_cast<float>(Yaw45.Size()), BaseMag, Tol);

	// (5b) Linear in the drag multiplier: doubling the multiplier doubles the offset.
	const FVector Yaw0Double = AStrategyPlayerController::ComputeDragScrollWorldOffset(StartPos, CurrentPos, 0.0f, Mult * 2.0f);
	TestEqual(TEXT("Offset scales linearly with drag multiplier"), Yaw0Double, Yaw0 * 2.0f, Tol);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
