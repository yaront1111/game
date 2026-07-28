#if WITH_DEV_AUTOMATION_TESTS

#include "SntCityCameraPawn.h"

#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Math/UnrealMathUtility.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

// Headless integration test: proves ASntCityCameraPawn::Tick WIRES the already-unit-tested camera
// helpers (zoom/yaw ease, smoothed ResetView, bounds clamp). A lone pawn (no controller) is enough —
// the eased zoom/yaw/reset/clamp operate on the pawn's own target fields; pan needs a controller +
// viewport and its DETECTION is covered by the edge-scroll axis test. Tick is driven directly with a
// fixed delta and asserts movement TOWARD each target (not exact convergence — the helper unit tests
// already prove convergence; this proves the Tick wiring, robustly across deltas).

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntCityCameraPawnTickIntegrationTest,
	"Sentinal.Presentation.CityCameraPawn.TickAppliesHelpers",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntCityCameraPawnTickIntegrationTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("Create transient game world"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	WorldWrapper.ForwardErrorMessages(this);

	UWorld* World = WorldWrapper.GetTestWorld();
	TestNotNull(TEXT("Test world exists"), World);
	if (World == nullptr)
	{
		return false;
	}

	ASntCityCameraPawn* Pawn = World->SpawnActor<ASntCityCameraPawn>();
	TestNotNull(TEXT("Camera pawn spawns in the transient world"), Pawn);
	if (Pawn == nullptr)
	{
		return false;
	}

	TestTrue(TEXT("World begins play"), WorldWrapper.BeginPlayInTestWorld());
	WorldWrapper.ForwardErrorMessages(this);

	UCameraComponent* Camera = Pawn->FindComponentByClass<UCameraComponent>();
	TestNotNull(TEXT("Pawn composes a camera component"), Camera);
	if (Camera == nullptr)
	{
		return false;
	}

	const float Delta = 1.0f / 60.0f;
	auto TickN = [&](const int32 N) { for (int32 i = 0; i < N; ++i) { Pawn->Tick(Delta); } };

	// (a) ZOOM: SetZoomModifier pushes TargetOrthoWidth; Tick eases OrthoWidth toward it. Pick a target
	// clearly different from the start, then assert OrthoWidth moved toward it and is not stationary.
	const float StartOrtho = Camera->OrthoWidth;
	const float ZoomTarget = FMath::IsNearlyEqual(StartOrtho, 2400.0f, 100.0f) ? 1100.0f : 2400.0f;
	Pawn->SetZoomModifier(ZoomTarget); // clamped into [MinZoom, MaxZoom]
	TickN(3);
	const float AfterZoomOrtho = Camera->OrthoWidth;
	TestTrue(TEXT("Tick eases zoom toward the target"),
		FMath::Abs(AfterZoomOrtho - ZoomTarget) < FMath::Abs(StartOrtho - ZoomTarget));
	TestFalse(TEXT("Zoom is not stationary (Tick wires StepZoom)"),
		FMath::IsNearlyEqual(AfterZoomOrtho, StartOrtho));

	// (b) ROTATION: RotateCamera sets the eased yaw target (+45 deg); Tick eases the actor yaw toward it.
	const float StartYaw = Pawn->GetActorRotation().Yaw;
	Pawn->RotateCamera(1.0f, 0.5f); // TargetYaw += RotateSpeed(90) * 0.5 = +45 deg, no instant set
	TickN(3);
	const float AfterYaw = Pawn->GetActorRotation().Yaw;
	TestTrue(TEXT("Tick eases actor yaw toward the rotate target"), AfterYaw > StartYaw);
	TestTrue(TEXT("Yaw is damped, not snapped to the +45 target in a few frames"), AfterYaw < StartYaw + 45.0f);

	// (c) BOUNDS: place the pawn well beyond the pan bound; Tick clamps it back onto the wall (ClampToBounds).
	const float Wall = ASntCityCameraPawn::SntCityWallHalfExtent;
	Pawn->SetActorLocation(FVector(Wall * 4.0f, 0.0f, 0.0f));
	TickN(1);
	TestTrue(TEXT("Tick clamps location onto the pan bound (no longer beyond the wall)"),
		Pawn->GetActorLocation().X <= Wall + 1.0f);

	// (d) RESETVIEW (DoD #3): from an off-home pose, ResetView smoothly eases location + yaw + zoom toward
	// Home* over subsequent Ticks. Push clearly off-home, snapshot, ResetView, Tick, assert all moved home.
	Pawn->SetActorLocation(FVector(5000.0f, 3000.0f, 0.0f)); // within bounds, off-home (Home defaults to origin)
	Pawn->AddCameraYaw(70.0f);                               // actor yaw + TargetYaw far from HomeYaw (0)
	Pawn->SetZoomModifier(2400.0f);                          // TargetOrtho far above HomeOrthoWidth (1500)
	TickN(5);                                                // ease ortho clearly above home + apply the pose
	const FVector PreResetLoc = Pawn->GetActorLocation();
	const float PreResetYaw = Pawn->GetActorRotation().Yaw;
	const float PreResetOrtho = Camera->OrthoWidth;
	Pawn->ResetView();
	TickN(6);
	const FVector AfterResetLoc = Pawn->GetActorLocation();
	const float AfterResetYaw = Pawn->GetActorRotation().Yaw;
	const float AfterResetOrtho = Camera->OrthoWidth;
	TestTrue(TEXT("ResetView eases location toward home on X"),
		FMath::Abs(AfterResetLoc.X) < FMath::Abs(PreResetLoc.X));
	TestTrue(TEXT("ResetView eases location toward home on Y"),
		FMath::Abs(AfterResetLoc.Y) < FMath::Abs(PreResetLoc.Y));
	TestTrue(TEXT("ResetView eases yaw toward home (shortest-path magnitude shrinks)"),
		FMath::Abs(FRotator::NormalizeAxis(AfterResetYaw)) < FMath::Abs(FRotator::NormalizeAxis(PreResetYaw)));
	TestTrue(TEXT("ResetView eases zoom back down toward the home width"),
		AfterResetOrtho < PreResetOrtho);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
