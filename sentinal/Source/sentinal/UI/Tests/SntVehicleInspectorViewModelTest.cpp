#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "SntBuildingInspectorViewModel.h"
#include "SntSimulationSubsystem.h"
#include "SntUIModelSubsystem.h"
#include "SntVehicleRecord.h"
#include "Tests/AutomationCommon.h"

// Headless (-nullrhi) smoke test for the VEHICLE side of the read-only inspector view-model
// (the building side is covered by SntBuildingInspectorViewModelTest.cpp). The SAME
// USntBuildingInspectorViewModel resolves a vehicle id THROUGH the USntUIModelSubsystem query
// seam (QueryBuildingView -> FindVehicle -> FromVehicleRecord) into the expected display FText,
// and the read must NOT mutate the vehicle registry (anti-authority is the point). Mutation-
// resistant: pins resolved values + the NumVehicles count so a stub or a stray write fails.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntVehicleInspectorViewModelTest,
	"Sentinal.UI.VehicleInspectorViewModel.MapsKnownRecord",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntVehicleInspectorViewModelTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("Create transient game world"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	WorldWrapper.ForwardErrorMessages(this);

	UWorld* World = WorldWrapper.GetTestWorld();
	TestNotNull(TEXT("Test world exists"), World);
	UGameInstance* GameInstance = World != nullptr ? World->GetGameInstance() : nullptr;
	TestNotNull(TEXT("Test world has a GameInstance"), GameInstance);
	if (GameInstance == nullptr)
	{
		return false;
	}

	USntSimulationSubsystem* Simulation = GameInstance->GetSubsystem<USntSimulationSubsystem>();
	USntUIModelSubsystem* UIModel = GameInstance->GetSubsystem<USntUIModelSubsystem>();
	TestNotNull(TEXT("USntSimulationSubsystem auto-created"), Simulation);
	TestNotNull(TEXT("USntUIModelSubsystem auto-created"), UIModel);
	if (Simulation == nullptr || UIModel == nullptr)
	{
		return false;
	}

	// Seed a known VEHICLE record. DisplayNameKey is the generic ST_CityHUD test key (-> "Test
	// Tower"), so a passing DisplayName assertion proves the vehicle path drove the key THROUGH
	// the table (FromVehicleRecord::ResolveCityHudText), not a hardcode. Roaming -> "Roaming".
	FSntVehicleRecord Seed;
	Seed.DefinitionTag = FName(TEXT("Traffic.Sedan"));
	Seed.DisplayNameKey = FName(TEXT("Test.KnownBuilding"));
	Seed.Status = ESntVehicleStatus::Roaming;
	const FSntEntityId Id = Simulation->RegisterVehicle(Seed);
	TestTrue(TEXT("Registered vehicle has a valid id"), Id.IsValid());

	const int32 NumBefore = Simulation->NumVehicles();

	USntBuildingInspectorViewModel* ViewModel = NewObject<USntBuildingInspectorViewModel>();
	TestNotNull(TEXT("View-model constructs"), ViewModel);
	if (ViewModel == nullptr)
	{
		return false;
	}
	ViewModel->Initialize(UIModel);

	// (1) Positive: the vehicle id resolves to the expected display fields via the SAME seam.
	ViewModel->RefreshFromSelection(Id);
	TestTrue(TEXT("View is valid after selecting a known vehicle"), ViewModel->HasValidView());
	TestEqual(TEXT("DisplayName resolved from the vehicle DisplayNameKey via ST_CityHUD"),
		ViewModel->GetDisplayName().ToString(), FString(TEXT("Test Tower")));
	TestEqual(TEXT("TypeText resolves the friendly vehicle DefinitionTag label"),
		ViewModel->GetTypeText().ToString(), FString(TEXT("Sedan")));
	TestEqual(TEXT("StatusText derived from ESntVehicleStatus::Roaming"),
		ViewModel->GetStatusText().ToString(), FString(TEXT("Roaming")));
	TestEqual(TEXT("DebugIdText is the entity id presentation form"),
		ViewModel->GetDebugIdText().ToString(), Id.ToString());

	// (DoD #1 / rail) Anti-mutation: the read path must NOT write the vehicle registry.
	TestEqual(TEXT("Querying the view performed no vehicle-registry write"),
		Simulation->NumVehicles(), NumBefore);

	// (DoD #5) No pointer escape: the view is a by-value FSntBuildingInspectorView copy, so it
	// remains independent across a follow-up Clear() + invalid-id refresh (no aliasing into
	// registry storage). Clear empties everything (deselect).
	ViewModel->Clear();
	TestFalse(TEXT("View invalid after Clear"), ViewModel->HasValidView());
	TestTrue(TEXT("DisplayName empty after Clear"), ViewModel->GetDisplayName().IsEmpty());
	TestTrue(TEXT("StatusText empty after Clear"), ViewModel->GetStatusText().IsEmpty());

	// Re-select the vehicle, then an invalid/zero id clears (deselect / non-vehicle).
	ViewModel->RefreshFromSelection(Id);
	TestTrue(TEXT("View valid again before invalid-id refresh"), ViewModel->HasValidView());
	ViewModel->RefreshFromSelection(FSntEntityId());
	TestFalse(TEXT("Invalid id yields an invalid view"), ViewModel->HasValidView());
	TestTrue(TEXT("DisplayName empty after invalid-id refresh"), ViewModel->GetDisplayName().IsEmpty());

	// Unknown (non-registered) id also clears.
	ViewModel->RefreshFromSelection(FSntEntityId(0xFFFFFFFFull));
	TestFalse(TEXT("Unknown id yields an invalid view"), ViewModel->HasValidView());

	// All reads were non-destructive: the vehicle is still registered.
	TestEqual(TEXT("Vehicle registry count unchanged after all reads"), Simulation->NumVehicles(), NumBefore);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
