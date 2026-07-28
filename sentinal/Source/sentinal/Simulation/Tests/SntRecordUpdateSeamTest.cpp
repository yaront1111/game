#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "SntBuildingRecord.h"
#include "SntEntityId.h"
#include "SntSimulationSubsystem.h"
#include "SntVehicleRecord.h"
#include "Tests/AutomationCommon.h"

// Headless (-nullrhi) round-trip smoke test for the internal record-update seam: set a
// record's status through the passkey-gated USntSimulationSubsystem mutator, then read it
// back through the UNCHANGED const* Find* accessors. Also asserts the unknown-id path
// returns false without inserting (record count unchanged).

// Mints the seam passkey for the test. FSntSimulationWriteAccess friends this struct (by its
// exact global name), so it can call the otherwise-private FSntSimulationWriteAccess ctor.
// Must live at global scope to match the friend declaration in SntSimulationSubsystem.h.
struct FSntSimulationWriteAccessTestKey
{
	static FSntSimulationWriteAccess Make() { return FSntSimulationWriteAccess{}; }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntRecordUpdateSeamTest,
	"Sentinal.Simulation.RecordUpdateSeam.SetStatusRoundTrip",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntRecordUpdateSeamTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("Create transient game world"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	WorldWrapper.ForwardErrorMessages(this);

	UWorld* World = WorldWrapper.GetTestWorld();
	UGameInstance* GameInstance = World != nullptr ? World->GetGameInstance() : nullptr;
	TestNotNull(TEXT("Test world has a GameInstance"), GameInstance);
	if (GameInstance == nullptr)
	{
		return false;
	}

	USntSimulationSubsystem* Sub = GameInstance->GetSubsystem<USntSimulationSubsystem>();
	TestNotNull(TEXT("USntSimulationSubsystem auto-created"), Sub);
	if (Sub == nullptr)
	{
		return false;
	}

	const FSntSimulationWriteAccess Key = FSntSimulationWriteAccessTestKey::Make();

	// --- Building seam round-trip ---
	FSntBuildingRecord BuildingDefaults;
	BuildingDefaults.DefinitionTag = FName(TEXT("Building.Def.SeamTower"));
	BuildingDefaults.Status = ESntBuildingStatus::Active;
	const FSntEntityId BuildingId = Sub->RegisterBuilding(BuildingDefaults);
	TestTrue(TEXT("Registered building id valid"), BuildingId.IsValid());

	const int32 BuildingsBaseline = Sub->NumBuildings();

	// set on a known id -> true; read-back through the const* FindBuilding sees the new status.
	TestTrue(TEXT("SetBuildingStatus(known id) returns true"),
		Sub->SetBuildingStatus(Key, BuildingId, ESntBuildingStatus::Damaged));
	const FSntBuildingRecord* FoundBuilding = Sub->FindBuilding(BuildingId);
	TestNotNull(TEXT("FindBuilding still resolves after status set"), FoundBuilding);
	if (FoundBuilding != nullptr)
	{
		TestEqual(TEXT("Building status round-trips to Damaged"),
			static_cast<uint8>(FoundBuilding->Status), static_cast<uint8>(ESntBuildingStatus::Damaged));
	}

	// unknown id -> false, no insert (NumBuildings unchanged).
	TestFalse(TEXT("SetBuildingStatus(unknown id) returns false"),
		Sub->SetBuildingStatus(Key, FSntEntityId(), ESntBuildingStatus::Active));
	TestEqual(TEXT("NumBuildings unchanged after unknown-id set"), Sub->NumBuildings(), BuildingsBaseline);

	// --- Vehicle seam round-trip (mirrors the building path) ---
	FSntVehicleRecord VehicleDefaults;
	VehicleDefaults.DefinitionTag = FName(TEXT("Vehicle.Def.SeamSedan"));
	VehicleDefaults.Status = ESntVehicleStatus::Roaming;
	const FSntEntityId VehicleId = Sub->RegisterVehicle(VehicleDefaults);
	TestTrue(TEXT("Registered vehicle id valid"), VehicleId.IsValid());

	const int32 VehiclesBaseline = Sub->NumVehicles();

	TestTrue(TEXT("SetVehicleStatus(known id) returns true"),
		Sub->SetVehicleStatus(Key, VehicleId, ESntVehicleStatus::Stopped));
	const FSntVehicleRecord* FoundVehicle = Sub->FindVehicle(VehicleId);
	TestNotNull(TEXT("FindVehicle still resolves after status set"), FoundVehicle);
	if (FoundVehicle != nullptr)
	{
		TestEqual(TEXT("Vehicle status round-trips to Stopped"),
			static_cast<uint8>(FoundVehicle->Status), static_cast<uint8>(ESntVehicleStatus::Stopped));
	}

	TestFalse(TEXT("SetVehicleStatus(unknown id) returns false"),
		Sub->SetVehicleStatus(Key, FSntEntityId(), ESntVehicleStatus::Roaming));
	TestEqual(TEXT("NumVehicles unchanged after unknown-id set"), Sub->NumVehicles(), VehiclesBaseline);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
