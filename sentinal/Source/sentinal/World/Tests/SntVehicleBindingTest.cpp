#if WITH_DEV_AUTOMATION_TESTS

#include "SntCoreTypes.h"
#include "SntSimulationSubsystem.h"
#include "SntVehicleRecord.h"
#include "SntVehicleSpawner.h"
#include "SntWorldBindingComponent.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

namespace
{
const FName VehicleBindStableKey(TEXT("World.Vehicle.BindSurvives.01"));
}

// Headless (-nullrhi) test for the VEHICLE binding lifecycle: bind on BeginPlay, the runtime id is
// cleared by EndPlay, and the authoritative record SURVIVES the Actor destroy (records are
// authoritative; Actors are representations). ASntVehicle is UCLASS(abstract) with no concrete C++
// subclass (and is an AI/nav ACharacter), and the entire binding lifecycle lives in
// USntWorldBindingComponent, so a vehicle-kind binding component is hosted on a plain AActor — a
// faithful, instantiable, headless-safe stand-in that exercises the exact vehicle registry path
// (ResolveOrRegisterVehicle / FindVehicle) with no roam/EQS/nav and no spurious errors.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntVehicleBindThenDestroySurvivesTest,
	"Sentinal.World.VehicleBinding.BindThenDestroySurvives",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntVehicleBindThenDestroySurvivesTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("Create transient game world"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	WorldWrapper.ForwardErrorMessages(this);

	UWorld* World = WorldWrapper.GetTestWorld();
	TestNotNull(TEXT("Test world exists"), World);
	UGameInstance* GameInstance = World != nullptr ? World->GetGameInstance() : nullptr;
	TestNotNull(TEXT("Test world has a GameInstance"), GameInstance);
	USntSimulationSubsystem* Simulation =
		GameInstance != nullptr ? GameInstance->GetSubsystem<USntSimulationSubsystem>() : nullptr;
	TestNotNull(TEXT("USntSimulationSubsystem auto-created"), Simulation);
	if (World == nullptr || Simulation == nullptr)
	{
		return false;
	}

	// Host the vehicle-kind binding on a plain AActor (no AI/nav => headless-safe).
	AActor* Host = World->SpawnActor<AActor>(AActor::StaticClass());
	TestNotNull(TEXT("Host actor spawns in the transient world"), Host);
	if (Host == nullptr)
	{
		return false;
	}

	USntWorldBindingComponent* Binding = NewObject<USntWorldBindingComponent>(Host);
	TestNotNull(TEXT("Vehicle binding component constructs"), Binding);
	if (Binding == nullptr)
	{
		return false;
	}
	Binding->SetEntityKind(ESntEntityKind::Vehicle);
	Binding->SetStableWorldEntityKey(VehicleBindStableKey);
	Binding->RegisterComponent();

	const int32 NumVehiclesBefore = Simulation->NumVehicles();

	// Begin play: the binding component's BeginPlay registers the vehicle record + holds the id.
	TestTrue(TEXT("World begins play (binds the vehicle record)"), WorldWrapper.BeginPlayInTestWorld());
	WorldWrapper.ForwardErrorMessages(this);

	const FSntEntityId BoundId = Binding->GetRuntimeId();
	TestTrue(TEXT("Vehicle binding resolves a valid runtime id"), BoundId.IsValid());

	const FSntVehicleRecord* BeforeDestroy = Simulation->FindVehicle(BoundId);
	TestNotNull(TEXT("Registry contains the bound vehicle before destroy"), BeforeDestroy);
	TestEqual(TEXT("The bind registered exactly one vehicle"), Simulation->NumVehicles(), NumVehiclesBefore + 1);
	if (BeforeDestroy != nullptr)
	{
		TestEqual(TEXT("Record id matches the binding"), BeforeDestroy->Id.GetValue(), BoundId.GetValue());
		TestEqual(TEXT("Record stable key matches the component key"),
			BeforeDestroy->StableWorldEntityKey, VehicleBindStableKey);
	}

	// AActor::Destroy() runs EndPlay synchronously, which clears the runtime id. Read it back via the
	// raw component pointer IMMEDIATELY after Destroy(), BEFORE any tick/GC — the (pending-kill) object
	// memory is still valid this frame. (A TWeakObjectPtr would already read null on pending-kill, and
	// reading after a GC tick would be use-after-free; this is the correct same-frame, pre-GC read.)
	TestTrue(TEXT("Destroying the host actor succeeds"), Host->Destroy());
	TestFalse(TEXT("EndPlay cleared the runtime id (rail: both directions)"), Binding->GetRuntimeId().IsValid());

	// A tick may now GC the destroyed actor/component; the authoritative RECORD must still survive.
	TestTrue(TEXT("Tick after destroy succeeds"), WorldWrapper.TickTestWorld());
	WorldWrapper.ForwardErrorMessages(this);

	const FSntVehicleRecord* AfterDestroy = Simulation->FindVehicle(BoundId);
	TestNotNull(TEXT("Vehicle record survives the Actor destroy (authoritative, not the Actor)"), AfterDestroy);
	if (AfterDestroy != nullptr)
	{
		TestEqual(TEXT("Surviving record keeps the same id"), AfterDestroy->Id.GetValue(), BoundId.GetValue());
		TestEqual(TEXT("Surviving record keeps the stable key"),
			AfterDestroy->StableWorldEntityKey, VehicleBindStableKey);
	}
	TestEqual(TEXT("Vehicle registry count unchanged by the destroy (record survives)"),
		Simulation->NumVehicles(), NumVehiclesBefore + 1);

	return true;
}

// Pure (no-world) guard for the deferred-spawn-until-navmesh-ready decision (DoD #3): NavMesh point
// ready => Spawn; not ready => Retry while attempts remain, else GiveUp. Mirrors the SpawnVehicles gate.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntVehicleSpawnGateTest,
	"Sentinal.World.VehicleSpawner.EvaluateSpawnGate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntVehicleSpawnGateTest::RunTest(const FString& Parameters)
{
	auto Gate = [](const bool bReady, const int32 Attempts, const int32 Max)
	{
		return static_cast<int32>(ASntVehicleSpawner::EvaluateSpawnGate(bReady, Attempts, Max));
	};

	TestEqual(TEXT("nav point ready => Spawn"), Gate(true, 0, 40), static_cast<int32>(ESntVehicleSpawnGate::Spawn));
	TestEqual(TEXT("not ready, attempts remain => Retry"), Gate(false, 5, 40), static_cast<int32>(ESntVehicleSpawnGate::Retry));
	TestEqual(TEXT("not ready, attempts just below max => Retry"), Gate(false, 39, 40), static_cast<int32>(ESntVehicleSpawnGate::Retry));
	TestEqual(TEXT("not ready, attempts == max => GiveUp"), Gate(false, 40, 40), static_cast<int32>(ESntVehicleSpawnGate::GiveUp));
	TestEqual(TEXT("not ready, attempts past max => GiveUp"), Gate(false, 41, 40), static_cast<int32>(ESntVehicleSpawnGate::GiveUp));
	TestEqual(TEXT("nav ready overrides exhausted attempts => Spawn"), Gate(true, 41, 40), static_cast<int32>(ESntVehicleSpawnGate::Spawn));
	return true;
}

// Pure (no-world) guard for the stall watchdog re-issuing a roam target (DoD #2): progress resets the
// timer and never re-issues; sustained no-progress that reaches StallRecoverSeconds returns true (re-
// issue) and resets, then re-accumulates. Mirrors the SweepStalledVehicles accumulator.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntVehicleStallAccumulatorTest,
	"Sentinal.World.VehicleSpawner.StepStallAccumulator",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntVehicleStallAccumulatorTest::RunTest(const FString& Parameters)
{
	const float Tol = 1.e-4f;

	// MOVING: progress resets the timer and never re-issues, across repeated samples.
	{
		float Stationary = 0.0f;
		TestFalse(TEXT("moving => no re-issue (1)"), ASntVehicleSpawner::StepStallAccumulator(true, 1.0f, 2.0f, Stationary));
		TestEqual(TEXT("moving keeps stationary at 0 (1)"), Stationary, 0.0f, Tol);
		TestFalse(TEXT("moving => no re-issue (2)"), ASntVehicleSpawner::StepStallAccumulator(true, 1.0f, 2.0f, Stationary));
		TestEqual(TEXT("moving keeps stationary at 0 (2)"), Stationary, 0.0f, Tol);
	}

	// STALLED: accumulate; crossing StallRecoverSeconds returns true (re-issue) AND resets; then re-accumulates.
	{
		float Stationary = 0.0f;
		TestFalse(TEXT("stall call 1: below threshold => no re-issue"),
			ASntVehicleSpawner::StepStallAccumulator(false, 1.0f, 2.0f, Stationary));
		TestEqual(TEXT("stall call 1: stationary 0->1"), Stationary, 1.0f, Tol);

		TestTrue(TEXT("stall call 2: reaches threshold => RE-ISSUE"),
			ASntVehicleSpawner::StepStallAccumulator(false, 1.0f, 2.0f, Stationary));
		TestEqual(TEXT("stall call 2: re-issue resets stationary to 0"), Stationary, 0.0f, Tol);

		TestFalse(TEXT("stall call 3: re-accumulates below threshold => no re-issue"),
			ASntVehicleSpawner::StepStallAccumulator(false, 1.0f, 2.0f, Stationary));
		TestEqual(TEXT("stall call 3: stationary 0->1 again"), Stationary, 1.0f, Tol);
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
