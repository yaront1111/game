#if WITH_DEV_AUTOMATION_TESTS

#include "SntCityCameraPawn.h"

#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

namespace
{
// Hold the camera at a fixed zoom, run one pawn Tick, and read back the movement component's live
// MaxSpeed. SetZoomModifier aligns TargetOrthoWidth with the forced OrthoWidth so the in-Tick zoom damp
// is a no-op this frame and MaxSpeed reflects exactly this zoom (not a half-damped intermediate).
float MaxSpeedAtZoom(
	ASntCityCameraPawn& Pawn,
	UFloatingPawnMovement& Movement,
	UCameraComponent& Camera,
	const float Zoom,
	const float DeltaSeconds)
{
	Camera.SetOrthoWidth(Zoom);
	Pawn.SetZoomModifier(Zoom);
	Pawn.Tick(DeltaSeconds);
	return Movement.GetMaxSpeed();
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntCityCameraPanSpeedRuntimeTest,
	"Sentinal.Presentation.CityCameraPawn.PanSpeedScalesWithZoomAtRuntime",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntCityCameraPanSpeedRuntimeTest::RunTest(const FString& Parameters)
{
	// DoD #1 runtime proof (the check the prior attempt was missing): the zoom scale must reach the LIVE
	// movement component's MaxSpeed. The earlier defect rode the input vector, which UFloatingPawnMovement
	// clamps to unit length, so every scale > 1 was capped and zoomed-out never panned faster than home.
	// Spawn the pawn in a transient world, BeginPlay (captures BasePanMaxSpeed), then Tick at three zooms
	// and assert the live MaxSpeed is monotonic in OrthoWidth and genuinely exceeds the base zoomed out.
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
	TestNotNull(TEXT("City camera pawn spawns in the transient world"), Pawn);
	if (Pawn == nullptr)
	{
		return false;
	}

	const bool bBeganPlay = WorldWrapper.BeginPlayInTestWorld();
	WorldWrapper.ForwardErrorMessages(this);
	TestTrue(TEXT("Test world begins play (runs pawn BeginPlay -> captures BasePanMaxSpeed)"), bBeganPlay);
	if (!bBeganPlay)
	{
		return false;
	}

	UFloatingPawnMovement* Movement = Pawn->FindComponentByClass<UFloatingPawnMovement>();
	UCameraComponent* Camera = Pawn->GetCamera();
	TestNotNull(TEXT("Pawn owns a UFloatingPawnMovement"), Movement);
	TestNotNull(TEXT("Pawn owns a camera"), Camera);
	if (Movement == nullptr || Camera == nullptr)
	{
		return false;
	}

	// The configured MaxSpeed captured by BeginPlay; it is the pan speed at the reference (home) zoom.
	const float BaseMaxSpeed = Movement->GetMaxSpeed();
	TestTrue(TEXT("Movement reports a positive base MaxSpeed"), BaseMaxSpeed > 0.0f);

	const float DeltaSeconds = 1.0f / 60.0f;
	const float SpeedZoomedIn = MaxSpeedAtZoom(*Pawn, *Movement, *Camera, 1000.0f, DeltaSeconds);  // MinZoom
	const float SpeedHome = MaxSpeedAtZoom(*Pawn, *Movement, *Camera, 1500.0f, DeltaSeconds);       // reference
	const float SpeedZoomedOut = MaxSpeedAtZoom(*Pawn, *Movement, *Camera, 2500.0f, DeltaSeconds);  // MaxZoom

	TestTrue(TEXT("Zoomed-out MaxSpeed exceeds home (the unit-clamp defect capped it at home)"),
		SpeedZoomedOut > SpeedHome);
	TestTrue(TEXT("Home MaxSpeed exceeds zoomed-in"), SpeedHome > SpeedZoomedIn);
	TestTrue(TEXT("MaxSpeed at the reference zoom equals the captured base speed"),
		FMath::IsNearlyEqual(SpeedHome, BaseMaxSpeed, 0.01f));
	TestTrue(TEXT("Zoomed-out MaxSpeed genuinely exceeds the base (not clamped to it like the input vector)"),
		SpeedZoomedOut > BaseMaxSpeed);
	TestTrue(TEXT("Zoomed-out MaxSpeed scales as OrthoWidth/Reference past base (~1.667x at MaxZoom)"),
		FMath::IsNearlyEqual(SpeedZoomedOut, BaseMaxSpeed * (2500.0f / 1500.0f), 1.0f));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
