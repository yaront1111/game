#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "SntBuildingRecord.h"
#include "SntSimulationSubsystem.h"
#include "SntVehicleRecord.h"
#include "Tests/AutomationCommon.h"

// Headless (-nullrhi) smoke test for vehicle record allocation + lookup through the
// USntSimulationSubsystem service API (no raw registry array access). Also asserts the
// vehicle and building registries share ONE id allocator (globally unique ids).

namespace
{
	FSntVehicleRecord MakeVehicleRecord(const FName DefinitionTag, const ESntVehicleStatus Status)
	{
		FSntVehicleRecord Record;
		Record.DefinitionTag = DefinitionTag;
		Record.DisplayNameKey = FName(TEXT("Vehicle.TestCar.DisplayName"));
		Record.Status = Status;
		Record.Transform = FTransform(FRotator(0.0, 90.0, 0.0), FVector(50.0, 60.0, 10.0), FVector::OneVector);
		return Record;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntVehicleRecordTest,
	"Sentinal.Simulation.VehicleRecord.AllocateBindResolve",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntVehicleRecordTest::RunTest(const FString& Parameters)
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

	USntSimulationSubsystem* Simulation = GameInstance->GetSubsystem<USntSimulationSubsystem>();
	TestNotNull(TEXT("USntSimulationSubsystem auto-created"), Simulation);
	if (Simulation == nullptr)
	{
		return false;
	}

	const int32 VehiclesBaseline = Simulation->NumVehicles();

	// (1) Two RegisterVehicle -> two DISTINCT non-zero valid ids.
	const FSntEntityId Id1 = Simulation->RegisterVehicle(MakeVehicleRecord(FName(TEXT("Vehicle.Def.Sedan")), ESntVehicleStatus::Roaming));
	const FSntEntityId Id2 = Simulation->RegisterVehicle(MakeVehicleRecord(FName(TEXT("Vehicle.Def.Van")), ESntVehicleStatus::Stopped));
	TestTrue(TEXT("First vehicle id valid"), Id1.IsValid());
	TestTrue(TEXT("Second vehicle id valid"), Id2.IsValid());
	TestNotEqual(TEXT("Two registers yield distinct ids"), Id1.GetValue(), Id2.GetValue());

	// (3) NumVehicles delta == +2.
	TestEqual(TEXT("NumVehicles +2 after two registers"), Simulation->NumVehicles(), VehiclesBaseline + 2);

	// (2) FindVehicle round-trips the record fields by value.
	const FSntVehicleRecord* Found = Simulation->FindVehicle(Id1);
	TestNotNull(TEXT("FindVehicle returns the first record"), Found);
	if (Found != nullptr)
	{
		TestEqual(TEXT("Record id matches"), Found->Id.GetValue(), Id1.GetValue());
		TestEqual(TEXT("DefinitionTag round-trips"), Found->DefinitionTag, FName(TEXT("Vehicle.Def.Sedan")));
		TestEqual(TEXT("Status round-trips"), static_cast<uint8>(Found->Status), static_cast<uint8>(ESntVehicleStatus::Roaming));
	}

	// (4) ResolveOrRegisterVehicleByStableKey: same key twice -> SAME id.
	const FName StableKey(TEXT("World.Vehicle.Ambient.Resolve"));
	const FSntEntityId KeyId1 = Simulation->ResolveOrRegisterVehicleByStableKey(StableKey, MakeVehicleRecord(FName(TEXT("Vehicle.Def.Bus")), ESntVehicleStatus::Roaming));
	const FSntEntityId KeyId2 = Simulation->ResolveOrRegisterVehicleByStableKey(StableKey, MakeVehicleRecord(FName(TEXT("Vehicle.Def.Bus")), ESntVehicleStatus::Stopped));
	TestTrue(TEXT("Stable-key vehicle id valid"), KeyId1.IsValid());
	TestEqual(TEXT("Same stable key resolves to the same id"), KeyId2.GetValue(), KeyId1.GetValue());

	// (DoD#2) Building + vehicle ids never collide (shared central allocator).
	FSntBuildingRecord BuildingDefaults;
	BuildingDefaults.DefinitionTag = FName(TEXT("Building.Def.TestTower"));
	BuildingDefaults.Status = ESntBuildingStatus::Active;
	const FSntEntityId BuildingId = Simulation->RegisterBuilding(BuildingDefaults);
	TestTrue(TEXT("Building id valid"), BuildingId.IsValid());
	TestNotEqual(TEXT("Building id distinct from vehicle id1"), BuildingId.GetValue(), Id1.GetValue());
	TestNotEqual(TEXT("Building id distinct from vehicle id2"), BuildingId.GetValue(), Id2.GetValue());
	TestNotEqual(TEXT("Building id distinct from stable-key vehicle id"), BuildingId.GetValue(), KeyId1.GetValue());
	// A vehicle id never resolves a building and vice-versa.
	TestNull(TEXT("Vehicle id does not resolve a building"), Simulation->FindBuilding(Id1));
	TestNull(TEXT("Building id does not resolve a vehicle"), Simulation->FindVehicle(BuildingId));

	// (5) UnregisterVehicle -> FindVehicle null, NumVehicles delta back to +1 (Id1 removed; Id2 + KeyId remain... so baseline+2).
	const int32 BeforeUnregister = Simulation->NumVehicles();
	TestTrue(TEXT("UnregisterVehicle returns true"), Simulation->UnregisterVehicle(Id1));
	TestNull(TEXT("FindVehicle null after unregister"), Simulation->FindVehicle(Id1));
	TestEqual(TEXT("NumVehicles -1 after unregister"), Simulation->NumVehicles(), BeforeUnregister - 1);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
