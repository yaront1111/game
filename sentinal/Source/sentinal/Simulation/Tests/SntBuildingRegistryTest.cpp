#if WITH_DEV_AUTOMATION_TESTS

#include "SntBuildingRecord.h"
#include "SntBuildingRegistry.h"

#include "Misc/AutomationTest.h"
#include "SntEntityId.h"

namespace
{
constexpr uint64 UnknownBuildingIdValue = 999999;
const FName TestDefinitionTag(TEXT("Building.Definition.TestFactory"));
const FName TestDisplayNameKey(TEXT("Building.TestFactory.DisplayName"));
const FName TestStableWorldEntityKey(TEXT("World.Building.TestFactory.01"));

FSntBuildingRecord MakeTestBuildingRecord()
{
	FSntBuildingRecord Record;
	Record.DefinitionTag = TestDefinitionTag;
	Record.DisplayNameKey = TestDisplayNameKey;
	Record.StableWorldEntityKey = TestStableWorldEntityKey;
	Record.Transform = FTransform(FRotator(0.0, 45.0, 0.0), FVector(100.0, 200.0, 30.0), FVector(2.0, 3.0, 4.0));
	Record.Status = ESntBuildingStatus::Damaged;
	return Record;
}

void TestRecordMatches(
	FAutomationTestBase& Test,
	const FSntBuildingRecord& Actual,
	const FSntEntityId ExpectedId,
	const FSntBuildingRecord& Expected)
{
	Test.TestEqual(TEXT("Stored id is the allocated id"), Actual.Id.GetValue(), ExpectedId.GetValue());
	Test.TestEqual(TEXT("DefinitionTag is preserved"), Actual.DefinitionTag, Expected.DefinitionTag);
	Test.TestEqual(TEXT("DisplayNameKey is preserved"), Actual.DisplayNameKey, Expected.DisplayNameKey);
	Test.TestEqual(TEXT("StableWorldEntityKey is preserved"), Actual.StableWorldEntityKey, Expected.StableWorldEntityKey);
	Test.TestEqual(TEXT("Status is preserved"), static_cast<uint8>(Actual.Status), static_cast<uint8>(Expected.Status));
	Test.TestTrue(TEXT("Transform is preserved"), Actual.Transform.Equals(Expected.Transform));
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntBuildingRegistryAddAndLookupTest,
	"Sentinal.Simulation.BuildingRegistry.AddAndLookup",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntBuildingRegistryAddAndLookupTest::RunTest(const FString& Parameters)
{
	FSntBuildingRegistry Registry;
	const FSntBuildingRecord Expected = MakeTestBuildingRecord();

	const FSntEntityId RegisteredId = Registry.RegisterBuilding(Expected);
	TestTrue(TEXT("RegisterBuilding returns a valid id"), RegisteredId.IsValid());
	TestNotEqual(TEXT("RegisterBuilding never returns raw value 0"), RegisteredId.GetValue(), uint64(0));
	TestEqual(TEXT("Registry has one building after register"), Registry.Num(), 1);

	const FSntBuildingRecord* Found = Registry.FindBuilding(RegisteredId);
	TestNotNull(TEXT("FindBuilding returns the registered building"), Found);
	if (Found != nullptr)
	{
		TestRecordMatches(*this, *Found, RegisteredId, Expected);
	}

	const FSntBuildingRecord* Missing = Registry.FindBuilding(FSntEntityId(UnknownBuildingIdValue));
	TestNull(TEXT("FindBuilding returns null for unknown id"), Missing);

	TestTrue(TEXT("UnregisterBuilding returns true for registered id"), Registry.UnregisterBuilding(RegisteredId));
	TestEqual(TEXT("Registry is empty after unregister"), Registry.Num(), 0);
	TestNull(TEXT("FindBuilding returns null after unregister"), Registry.FindBuilding(RegisteredId));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
