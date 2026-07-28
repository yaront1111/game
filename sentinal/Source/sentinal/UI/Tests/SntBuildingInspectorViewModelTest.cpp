#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "SntBuildingInspectorViewModel.h"
#include "SntBuildingRecord.h"
#include "SntBuildingTypes.h"
#include "SntSimulationSubsystem.h"
#include "SntUIModelSubsystem.h"
#include "Tests/AutomationCommon.h"

// Headless (-nullrhi) smoke test for the read-only building inspector view-model:
// it must map a known FSntBuildingRecord (resolved THROUGH the USntUIModelSubsystem
// query seam) into the expected display FText, clear on an invalid id, and never
// mutate the registry. Mutation-resistant: pins resolved values so a stub fails.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntBuildingInspectorViewModelTest,
	"Sentinal.UI.BuildingInspectorViewModel.MapsKnownRecord",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntBuildingInspectorViewModelTest::RunTest(const FString& Parameters)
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

	// Seed a known record. DisplayNameKey is an ST_CityHUD key (-> "Test Tower"), so a passing
	// DisplayName assertion proves the key drove the FText through the table, not a hardcode.
	FSntBuildingRecord Seed;
	Seed.DefinitionTag = FName(TEXT("Downtown.Tower"));
	Seed.DisplayNameKey = FName(TEXT("Test.KnownBuilding"));
	Seed.Status = ESntBuildingStatus::Active;
	const FSntEntityId Id = Simulation->RegisterBuilding(Seed);
	TestTrue(TEXT("Registered building has a valid id"), Id.IsValid());

	const int32 NumBefore = Simulation->NumBuildings();

	USntBuildingInspectorViewModel* ViewModel = NewObject<USntBuildingInspectorViewModel>();
	TestNotNull(TEXT("View-model constructs"), ViewModel);
	if (ViewModel == nullptr)
	{
		return false;
	}
	ViewModel->Initialize(UIModel);

	// (1) Positive: a known record resolves to the expected display fields via the seam.
	ViewModel->RefreshFromSelection(Id);
	TestTrue(TEXT("View is valid after selecting a known building"), ViewModel->HasValidView());
	TestEqual(TEXT("DisplayName resolved from the record DisplayNameKey via ST_CityHUD"),
		ViewModel->GetDisplayName().ToString(), FString(TEXT("Test Tower")));
	TestEqual(TEXT("TypeText resolves the friendly DefinitionTag label"),
		ViewModel->GetTypeText().ToString(), FString(TEXT("Downtown Tower")));
	TestEqual(TEXT("StatusText derived from ESntBuildingStatus::Active"),
		ViewModel->GetStatusText().ToString(), FString(TEXT("Active")));
	TestEqual(TEXT("DebugIdText is the entity id presentation form"),
		ViewModel->GetDebugIdText().ToString(), Id.ToString());

	// (4) Anti-authority: the read path must not mutate the registry.
	TestEqual(TEXT("Querying the view performed no registry write"), Simulation->NumBuildings(), NumBefore);

	// (2) Negative - explicit Clear() empties everything (deselect).
	ViewModel->Clear();
	TestFalse(TEXT("View invalid after Clear"), ViewModel->HasValidView());
	TestTrue(TEXT("DisplayName empty after Clear"), ViewModel->GetDisplayName().IsEmpty());
	TestTrue(TEXT("TypeText empty after Clear"), ViewModel->GetTypeText().IsEmpty());
	TestTrue(TEXT("StatusText empty after Clear"), ViewModel->GetStatusText().IsEmpty());
	TestTrue(TEXT("DebugIdText empty after Clear"), ViewModel->GetDebugIdText().IsEmpty());

	// (3) Negative - selecting an invalid/zero id clears (non-building / no selection).
	ViewModel->RefreshFromSelection(Id);
	TestTrue(TEXT("View valid again before invalid-id refresh"), ViewModel->HasValidView());
	ViewModel->RefreshFromSelection(FSntEntityId());
	TestFalse(TEXT("Invalid id yields an invalid view"), ViewModel->HasValidView());
	TestTrue(TEXT("DisplayName empty after invalid-id refresh"), ViewModel->GetDisplayName().IsEmpty());

	// Unknown (non-registered) id also clears.
	ViewModel->RefreshFromSelection(FSntEntityId(0xFFFFFFFFull));
	TestFalse(TEXT("Unknown id yields an invalid view"), ViewModel->HasValidView());

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
