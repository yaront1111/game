#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "UObject/UnrealType.h"
#include "SntBuildingRegistry.h"
#include "SntEntityIdAllocator.h"
#include "SntRecordEnumGuards.h"
#include "SntSnapshot.h"
#include "SntVehicleRegistry.h"

namespace SntRegistrySnapshotTestPrivate
{
FSntBuildingRecord MakeBuilding(int32 Index)
{
	FSntBuildingRecord Record;
	Record.DefinitionTag = FName(*FString::Printf(TEXT("Building.Definition.%d"), Index));
	Record.DisplayNameKey = FName(*FString::Printf(TEXT("Building.Display.%d"), Index));
	Record.StableWorldEntityKey = FName(*FString::Printf(TEXT("World.Building.%d"), Index));
	Record.Transform = FTransform(
		FRotator(Index * 3.0, Index * 11.0, Index * 5.0),
		FVector(Index * 100.0, Index * 200.0, Index * 30.0),
		FVector(1.0 + Index, 2.0 + Index, 3.0 + Index));
	Record.Status = ESntBuildingStatus::Damaged;
	Record.District = Index % 2 == 0 ? ESntDistrict::Industrial : ESntDistrict::Civic;
	return Record;
}

void TestBuildingMatches(
	FAutomationTestBase& Test,
	const FSntBuildingRecord& Actual,
	const FSntBuildingRecord& Expected)
{
	Test.TestEqual(TEXT("Building id"), Actual.Id.GetValue(), Expected.Id.GetValue());
	Test.TestEqual(TEXT("Building definition"), Actual.DefinitionTag, Expected.DefinitionTag);
	Test.TestEqual(TEXT("Building display key"), Actual.DisplayNameKey, Expected.DisplayNameKey);
	Test.TestEqual(TEXT("Building stable key"), Actual.StableWorldEntityKey, Expected.StableWorldEntityKey);
	Test.TestTrue(TEXT("Building transform"), Actual.Transform.Equals(Expected.Transform));
	Test.TestEqual(TEXT("Building status"), static_cast<uint8>(Actual.Status), static_cast<uint8>(Expected.Status));
	Test.TestEqual(TEXT("Building district"), static_cast<uint8>(Actual.District), static_cast<uint8>(Expected.District));
}

void WriteBuildingRecord(
	FArchive& Ar,
	uint64 RawId,
	FName DefinitionTag,
	FName DisplayNameKey,
	FName StableKey,
	const FTransform& Transform,
	uint8 StatusByte,
	uint8 DistrictByte)
{
	FSntEntityId Id(RawId);
	FTransform MutableTransform = Transform;
	Ar << Id;
	Ar << DefinitionTag;
	Ar << DisplayNameKey;
	Ar << StableKey;
	Ar << MutableTransform;
	Ar << StatusByte;
	Ar << DistrictByte;
}

TArray<uint8> MakeBuildingHeader(int32 Count)
{
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	uint8 Version = FSntBuildingRegistry::SnapshotVersion;
	Writer << Version;
	Writer << Count;
	return Bytes;
}

FSntEntityId AddBuildingSentinel(FSntBuildingRegistry& Registry)
{
	FSntBuildingRecord Sentinel = MakeBuilding(99);
	return Registry.RegisterBuilding(Sentinel);
}

void TestBuildingRejectedBuffer(
	FAutomationTestBase& Test,
	const TCHAR* CaseName,
	TArray<uint8> Bytes)
{
	FSntBuildingRegistry Target;
	const FSntEntityId SentinelId = AddBuildingSentinel(Target);
	const FName SentinelKey(TEXT("World.Building.99"));
	FMemoryReader Reader(Bytes);
	Reader << Target;
	Test.TestTrue(*FString::Printf(TEXT("%s reports error"), CaseName), Reader.IsError());
	Test.TestEqual(*FString::Printf(TEXT("%s preserves count"), CaseName), Target.Num(), 1);
	Test.TestNotNull(*FString::Printf(TEXT("%s preserves id"), CaseName), Target.FindBuilding(SentinelId));
	Test.TestEqual(
		*FString::Printf(TEXT("%s preserves stable map"), CaseName),
		Target.ResolveOrRegisterByStableKey(SentinelKey, {}),
		SentinelId);
}

FSntVehicleRecord MakeVehicle(int32 Index)
{
	FSntVehicleRecord Record;
	Record.DefinitionTag = FName(*FString::Printf(TEXT("Vehicle.Definition.%d"), Index));
	Record.DisplayNameKey = FName(*FString::Printf(TEXT("Vehicle.Display.%d"), Index));
	Record.StableWorldEntityKey = FName(*FString::Printf(TEXT("World.Vehicle.%d"), Index));
	Record.Transform = FTransform(
		FRotator(Index * 7.0, Index * 13.0, Index * 2.0),
		FVector(Index * 80.0, Index * 120.0, Index * 10.0),
		FVector(1.0 + Index, 1.5 + Index, 2.0 + Index));
	Record.Status = Index % 2 == 0 ? ESntVehicleStatus::Roaming : ESntVehicleStatus::Stopped;
	return Record;
}

void TestVehicleMatches(
	FAutomationTestBase& Test,
	const FSntVehicleRecord& Actual,
	const FSntVehicleRecord& Expected)
{
	Test.TestEqual(TEXT("Vehicle id"), Actual.Id.GetValue(), Expected.Id.GetValue());
	Test.TestEqual(TEXT("Vehicle definition"), Actual.DefinitionTag, Expected.DefinitionTag);
	Test.TestEqual(TEXT("Vehicle display key"), Actual.DisplayNameKey, Expected.DisplayNameKey);
	Test.TestEqual(TEXT("Vehicle stable key"), Actual.StableWorldEntityKey, Expected.StableWorldEntityKey);
	Test.TestTrue(TEXT("Vehicle transform"), Actual.Transform.Equals(Expected.Transform));
	Test.TestEqual(TEXT("Vehicle status"), static_cast<uint8>(Actual.Status), static_cast<uint8>(Expected.Status));
}

void WriteVehicleRecord(
	FArchive& Ar,
	uint64 RawId,
	FName DefinitionTag,
	FName DisplayNameKey,
	FName StableKey,
	const FTransform& Transform,
	uint8 StatusByte)
{
	FSntEntityId Id(RawId);
	FTransform MutableTransform = Transform;
	Ar << Id;
	Ar << DefinitionTag;
	Ar << DisplayNameKey;
	Ar << StableKey;
	Ar << MutableTransform;
	Ar << StatusByte;
}

TArray<uint8> MakeVehicleHeader(int32 Count)
{
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	uint8 Version = FSntVehicleRegistry::SnapshotVersion;
	Writer << Version;
	Writer << Count;
	return Bytes;
}

FSntEntityId AddVehicleSentinel(FSntVehicleRegistry& Registry)
{
	return Registry.RegisterVehicle(MakeVehicle(99));
}

void TestVehicleRejectedBuffer(
	FAutomationTestBase& Test,
	const TCHAR* CaseName,
	TArray<uint8> Bytes)
{
	FSntVehicleRegistry Target;
	const FSntEntityId SentinelId = AddVehicleSentinel(Target);
	const FName SentinelKey(TEXT("World.Vehicle.99"));
	FMemoryReader Reader(Bytes);
	Reader << Target;
	Test.TestTrue(*FString::Printf(TEXT("%s reports error"), CaseName), Reader.IsError());
	Test.TestEqual(*FString::Printf(TEXT("%s preserves count"), CaseName), Target.Num(), 1);
	Test.TestNotNull(*FString::Printf(TEXT("%s preserves id"), CaseName), Target.FindVehicle(SentinelId));
	Test.TestEqual(
		*FString::Printf(TEXT("%s preserves stable map"), CaseName),
		Target.ResolveOrRegisterByStableKey(SentinelKey, {}),
		SentinelId);
}

template <typename TEnum, typename TGuard>
void TestGeneratedMaxGuard(
	FAutomationTestBase& Test,
	const TCHAR* EnumName,
	TGuard&& Guard)
{
	const UEnum* Enum = StaticEnum<TEnum>();
	Test.TestNotNull(*FString::Printf(TEXT("%s reflection metadata"), EnumName), Enum);
	if (Enum == nullptr)
	{
		return;
	}
	for (int32 Index = 0; Index < Enum->NumEnums() - 1; ++Index)
	{
		const TEnum Value = static_cast<TEnum>(Enum->GetValueByIndex(Index));
		Test.TestTrue(*FString::Printf(TEXT("%s authored value %d"), EnumName, Index), Guard(Value));
	}
	const int64 GeneratedMax = Enum->GetMaxEnumValue();
	Test.TestTrue(
		*FString::Printf(TEXT("%s reflection accepts generated max"), EnumName),
		Enum->IsValidEnumValue(GeneratedMax));
	Test.TestFalse(
		*FString::Printf(TEXT("%s guard rejects generated max"), EnumName),
		Guard(static_cast<TEnum>(GeneratedMax)));
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntBuildingRegistrySnapshotRoundTripTest,
	"Sentinal.Simulation.BuildingRegistrySnapshot.RoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntBuildingRegistrySnapshotRoundTripTest::RunTest(const FString& Parameters)
{
	using namespace SntRegistrySnapshotTestPrivate;
	FSntBuildingRegistry Source;
	TArray<FSntBuildingRecord> Expected;
	for (int32 Index = 1; Index <= 3; ++Index)
	{
		FSntBuildingRecord Record = MakeBuilding(Index);
		const FSntEntityId Id = Source.RegisterBuilding(Record);
		Record.Id = Id;
		Expected.Add(Record);
	}
	TestTrue(TEXT("RemoveAtSwap path is exercised"), Source.UnregisterBuilding(Expected[1].Id));
	Expected.RemoveAt(1);

	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	Writer << Source;
	TestFalse(TEXT("Building snapshot writes"), Writer.IsError());
	TestTrue(TEXT("Building snapshot is not empty"), !Bytes.IsEmpty());
	if (Bytes.IsEmpty())
	{
		return false;
	}
	TestEqual(TEXT("Building version is first"), Bytes[0], FSntBuildingRegistry::SnapshotVersion);
	TestTrue(TEXT("Building payload is not a stub"), Bytes.Num() > 1 + static_cast<int32>(sizeof(int32)));

	FSntBuildingRegistry Restored;
	FMemoryReader Reader(Bytes);
	Reader << Restored;
	TestFalse(TEXT("Building snapshot reads"), Reader.IsError());
	TestEqual(TEXT("Two surviving buildings restore"), Restored.Num(), 2);
	for (const FSntBuildingRecord& Record : Expected)
	{
		const FSntBuildingRecord* Found = Restored.FindBuilding(Record.Id);
		TestNotNull(TEXT("Surviving building resolves"), Found);
		if (Found != nullptr)
		{
			TestBuildingMatches(*this, *Found, Record);
		}
		const int32 CountBefore = Restored.Num();
		TestEqual(
			TEXT("Stable key map returns original id"),
			Restored.ResolveOrRegisterByStableKey(Record.StableWorldEntityKey, {}),
			Record.Id);
		TestEqual(TEXT("Stable lookup does not insert"), Restored.Num(), CountBefore);
	}
	TArray<uint8> RestoredBytes;
	FMemoryWriter RestoredWriter(RestoredBytes);
	RestoredWriter << Restored;
	TestTrue(TEXT("Building snapshot bytes round-trip identically"), RestoredBytes == Bytes);

	FSntBuildingRegistry Empty;
	TArray<uint8> EmptyBytes;
	FMemoryWriter EmptyWriter(EmptyBytes);
	EmptyWriter << Empty;
	FSntBuildingRegistry EmptyRestored;
	FMemoryReader EmptyReader(EmptyBytes);
	EmptyReader << EmptyRestored;
	TestFalse(TEXT("Empty building snapshot reads"), EmptyReader.IsError());
	TestEqual(TEXT("Empty building registry stays empty"), EmptyRestored.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntBuildingRegistrySnapshotRejectsTooNewVersionTest,
	"Sentinal.Simulation.BuildingRegistrySnapshot.RejectsTooNewVersion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntBuildingRegistrySnapshotRejectsTooNewVersionTest::RunTest(const FString& Parameters)
{
	AddExpectedErrorPlain(SntSnapshot::VersionRejectedLogPrefix, EAutomationExpectedErrorFlags::Contains, 1);
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	uint8 Version = FSntBuildingRegistry::SnapshotVersion + 1;
	int32 Count = 0;
	Writer << Version;
	Writer << Count;
	SntRegistrySnapshotTestPrivate::TestBuildingRejectedBuffer(*this, TEXT("Too-new building version"), MoveTemp(Bytes));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntBuildingRegistrySnapshotRejectsZeroVersionTest,
	"Sentinal.Simulation.BuildingRegistrySnapshot.RejectsZeroVersion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntBuildingRegistrySnapshotRejectsZeroVersionTest::RunTest(const FString& Parameters)
{
	AddExpectedErrorPlain(SntSnapshot::VersionRejectedLogPrefix, EAutomationExpectedErrorFlags::Contains, 1);
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	uint8 Version = 0;
	int32 Count = 0;
	Writer << Version;
	Writer << Count;
	SntRegistrySnapshotTestPrivate::TestBuildingRejectedBuffer(*this, TEXT("Zero building version"), MoveTemp(Bytes));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntBuildingRegistrySnapshotHostileArchiveTest,
	"Sentinal.Simulation.BuildingRegistrySnapshot.HostileArchive",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntBuildingRegistrySnapshotHostileArchiveTest::RunTest(const FString& Parameters)
{
	using namespace SntRegistrySnapshotTestPrivate;
	TestBuildingRejectedBuffer(*this, TEXT("Negative count"), MakeBuildingHeader(-1));
	TestBuildingRejectedBuffer(*this, TEXT("Oversized count"), MakeBuildingHeader(MAX_int32));

	TArray<uint8> Truncated = MakeBuildingHeader(1);
	FMemoryWriter TruncatedWriter(Truncated);
	TruncatedWriter.Seek(Truncated.Num());
	FSntEntityId Id(1);
	FName Definition(TEXT("Building.Truncated"));
	FName Display(TEXT("Building.Truncated.Display"));
	FName Stable(TEXT("World.Building.Truncated"));
	FQuat Rotation = FQuat::Identity;
	TruncatedWriter << Id;
	TruncatedWriter << Definition;
	TruncatedWriter << Display;
	TruncatedWriter << Stable;
	TruncatedWriter << Rotation;
	TestBuildingRejectedBuffer(*this, TEXT("Truncated transform"), MoveTemp(Truncated));

	const FTransform Transform(FRotator(1, 2, 3), FVector(4, 5, 6), FVector(2, 3, 4));
	TArray<uint8> DuplicateId = MakeBuildingHeader(2);
	FMemoryWriter DuplicateIdWriter(DuplicateId);
	DuplicateIdWriter.Seek(DuplicateId.Num());
	WriteBuildingRecord(DuplicateIdWriter, 10, TEXT("A"), TEXT("ADisplay"), TEXT("World.A"), Transform, 1, 1);
	WriteBuildingRecord(DuplicateIdWriter, 10, TEXT("B"), TEXT("BDisplay"), TEXT("World.B"), Transform, 2, 2);
	TestBuildingRejectedBuffer(*this, TEXT("Duplicate id"), MoveTemp(DuplicateId));

	TArray<uint8> DuplicateKey = MakeBuildingHeader(2);
	FMemoryWriter DuplicateKeyWriter(DuplicateKey);
	DuplicateKeyWriter.Seek(DuplicateKey.Num());
	WriteBuildingRecord(DuplicateKeyWriter, 10, TEXT("A"), TEXT("ADisplay"), TEXT("World.Same"), Transform, 1, 1);
	WriteBuildingRecord(DuplicateKeyWriter, 11, TEXT("B"), TEXT("BDisplay"), TEXT("World.Same"), Transform, 2, 2);
	TestBuildingRejectedBuffer(*this, TEXT("Duplicate stable key"), MoveTemp(DuplicateKey));

	TArray<uint8> BadStatus = MakeBuildingHeader(1);
	FMemoryWriter BadStatusWriter(BadStatus);
	BadStatusWriter.Seek(BadStatus.Num());
	WriteBuildingRecord(BadStatusWriter, 10, TEXT("A"), TEXT("ADisplay"), TEXT("World.A"), Transform, 200, 1);
	TestBuildingRejectedBuffer(*this, TEXT("Invalid status"), MoveTemp(BadStatus));

	TArray<uint8> BadDistrict = MakeBuildingHeader(1);
	FMemoryWriter BadDistrictWriter(BadDistrict);
	BadDistrictWriter.Seek(BadDistrict.Num());
	WriteBuildingRecord(BadDistrictWriter, 10, TEXT("A"), TEXT("ADisplay"), TEXT("World.A"), Transform, 1, 6);
	TestBuildingRejectedBuffer(*this, TEXT("Synthetic district max"), MoveTemp(BadDistrict));

	TArray<uint8> InvalidId = MakeBuildingHeader(1);
	FMemoryWriter InvalidIdWriter(InvalidId);
	InvalidIdWriter.Seek(InvalidId.Num());
	WriteBuildingRecord(InvalidIdWriter, 0, TEXT("A"), TEXT("ADisplay"), TEXT("World.A"), Transform, 1, 1);
	TestBuildingRejectedBuffer(*this, TEXT("Invalid id"), MoveTemp(InvalidId));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntVehicleRegistrySnapshotRoundTripTest,
	"Sentinal.Simulation.VehicleRegistrySnapshot.RoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntVehicleRegistrySnapshotRoundTripTest::RunTest(const FString& Parameters)
{
	using namespace SntRegistrySnapshotTestPrivate;
	FSntVehicleRegistry Source;
	TArray<FSntVehicleRecord> Expected;
	for (int32 Index = 1; Index <= 3; ++Index)
	{
		FSntVehicleRecord Record = MakeVehicle(Index);
		const FSntEntityId Id = Source.RegisterVehicle(Record);
		Record.Id = Id;
		Expected.Add(Record);
	}
	TestTrue(TEXT("RemoveAtSwap path is exercised"), Source.UnregisterVehicle(Expected[1].Id));
	Expected.RemoveAt(1);

	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	Writer << Source;
	TestFalse(TEXT("Vehicle snapshot writes"), Writer.IsError());
	TestTrue(TEXT("Vehicle snapshot is not empty"), !Bytes.IsEmpty());
	if (Bytes.IsEmpty())
	{
		return false;
	}
	TestEqual(TEXT("Vehicle version is first"), Bytes[0], FSntVehicleRegistry::SnapshotVersion);
	TestTrue(TEXT("Vehicle payload is not a stub"), Bytes.Num() > 1 + static_cast<int32>(sizeof(int32)));

	FSntVehicleRegistry Restored;
	FMemoryReader Reader(Bytes);
	Reader << Restored;
	TestFalse(TEXT("Vehicle snapshot reads"), Reader.IsError());
	TestEqual(TEXT("Two surviving vehicles restore"), Restored.Num(), 2);
	for (const FSntVehicleRecord& Record : Expected)
	{
		const FSntVehicleRecord* Found = Restored.FindVehicle(Record.Id);
		TestNotNull(TEXT("Surviving vehicle resolves"), Found);
		if (Found != nullptr)
		{
			TestVehicleMatches(*this, *Found, Record);
		}
		const int32 CountBefore = Restored.Num();
		TestEqual(
			TEXT("Stable key map returns original vehicle id"),
			Restored.ResolveOrRegisterByStableKey(Record.StableWorldEntityKey, {}),
			Record.Id);
		TestEqual(TEXT("Stable lookup does not insert vehicle"), Restored.Num(), CountBefore);
	}
	TArray<uint8> RestoredBytes;
	FMemoryWriter RestoredWriter(RestoredBytes);
	RestoredWriter << Restored;
	TestTrue(TEXT("Vehicle snapshot bytes round-trip identically"), RestoredBytes == Bytes);

	FSntVehicleRegistry Empty;
	TArray<uint8> EmptyBytes;
	FMemoryWriter EmptyWriter(EmptyBytes);
	EmptyWriter << Empty;
	FSntVehicleRegistry EmptyRestored;
	FMemoryReader EmptyReader(EmptyBytes);
	EmptyReader << EmptyRestored;
	TestFalse(TEXT("Empty vehicle snapshot reads"), EmptyReader.IsError());
	TestEqual(TEXT("Empty vehicle registry stays empty"), EmptyRestored.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntVehicleRegistrySnapshotRejectsTooNewVersionTest,
	"Sentinal.Simulation.VehicleRegistrySnapshot.RejectsTooNewVersion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntVehicleRegistrySnapshotRejectsTooNewVersionTest::RunTest(const FString& Parameters)
{
	AddExpectedErrorPlain(SntSnapshot::VersionRejectedLogPrefix, EAutomationExpectedErrorFlags::Contains, 1);
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	uint8 Version = FSntVehicleRegistry::SnapshotVersion + 1;
	int32 Count = 0;
	Writer << Version;
	Writer << Count;
	SntRegistrySnapshotTestPrivate::TestVehicleRejectedBuffer(*this, TEXT("Too-new vehicle version"), MoveTemp(Bytes));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntVehicleRegistrySnapshotRejectsZeroVersionTest,
	"Sentinal.Simulation.VehicleRegistrySnapshot.RejectsZeroVersion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntVehicleRegistrySnapshotRejectsZeroVersionTest::RunTest(const FString& Parameters)
{
	AddExpectedErrorPlain(SntSnapshot::VersionRejectedLogPrefix, EAutomationExpectedErrorFlags::Contains, 1);
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	uint8 Version = 0;
	int32 Count = 0;
	Writer << Version;
	Writer << Count;
	SntRegistrySnapshotTestPrivate::TestVehicleRejectedBuffer(*this, TEXT("Zero vehicle version"), MoveTemp(Bytes));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntVehicleRegistrySnapshotHostileArchiveTest,
	"Sentinal.Simulation.VehicleRegistrySnapshot.HostileArchive",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntVehicleRegistrySnapshotHostileArchiveTest::RunTest(const FString& Parameters)
{
	using namespace SntRegistrySnapshotTestPrivate;
	TestVehicleRejectedBuffer(*this, TEXT("Negative count"), MakeVehicleHeader(-1));
	TestVehicleRejectedBuffer(*this, TEXT("Oversized count"), MakeVehicleHeader(MAX_int32));

	TArray<uint8> Truncated = MakeVehicleHeader(1);
	FMemoryWriter TruncatedWriter(Truncated);
	TruncatedWriter.Seek(Truncated.Num());
	FSntEntityId Id(1);
	FName Definition(TEXT("Vehicle.Truncated"));
	FName Display(TEXT("Vehicle.Truncated.Display"));
	FName Stable(TEXT("World.Vehicle.Truncated"));
	FQuat Rotation = FQuat::Identity;
	TruncatedWriter << Id;
	TruncatedWriter << Definition;
	TruncatedWriter << Display;
	TruncatedWriter << Stable;
	TruncatedWriter << Rotation;
	TestVehicleRejectedBuffer(*this, TEXT("Truncated transform"), MoveTemp(Truncated));

	const FTransform Transform(FRotator(1, 2, 3), FVector(4, 5, 6), FVector(2, 3, 4));
	TArray<uint8> DuplicateId = MakeVehicleHeader(2);
	FMemoryWriter DuplicateIdWriter(DuplicateId);
	DuplicateIdWriter.Seek(DuplicateId.Num());
	WriteVehicleRecord(DuplicateIdWriter, 10, TEXT("A"), TEXT("ADisplay"), TEXT("World.A"), Transform, 1);
	WriteVehicleRecord(DuplicateIdWriter, 10, TEXT("B"), TEXT("BDisplay"), TEXT("World.B"), Transform, 2);
	TestVehicleRejectedBuffer(*this, TEXT("Duplicate id"), MoveTemp(DuplicateId));

	TArray<uint8> DuplicateKey = MakeVehicleHeader(2);
	FMemoryWriter DuplicateKeyWriter(DuplicateKey);
	DuplicateKeyWriter.Seek(DuplicateKey.Num());
	WriteVehicleRecord(DuplicateKeyWriter, 10, TEXT("A"), TEXT("ADisplay"), TEXT("World.Same"), Transform, 1);
	WriteVehicleRecord(DuplicateKeyWriter, 11, TEXT("B"), TEXT("BDisplay"), TEXT("World.Same"), Transform, 2);
	TestVehicleRejectedBuffer(*this, TEXT("Duplicate stable key"), MoveTemp(DuplicateKey));

	TArray<uint8> BadStatus = MakeVehicleHeader(1);
	FMemoryWriter BadStatusWriter(BadStatus);
	BadStatusWriter.Seek(BadStatus.Num());
	WriteVehicleRecord(BadStatusWriter, 10, TEXT("A"), TEXT("ADisplay"), TEXT("World.A"), Transform, 200);
	TestVehicleRejectedBuffer(*this, TEXT("Invalid status"), MoveTemp(BadStatus));

	TArray<uint8> GeneratedMax = MakeVehicleHeader(1);
	FMemoryWriter GeneratedMaxWriter(GeneratedMax);
	GeneratedMaxWriter.Seek(GeneratedMax.Num());
	WriteVehicleRecord(GeneratedMaxWriter, 10, TEXT("A"), TEXT("ADisplay"), TEXT("World.A"), Transform, 3);
	TestVehicleRejectedBuffer(*this, TEXT("Synthetic vehicle max"), MoveTemp(GeneratedMax));

	TArray<uint8> InvalidId = MakeVehicleHeader(1);
	FMemoryWriter InvalidIdWriter(InvalidId);
	InvalidIdWriter.Seek(InvalidId.Num());
	WriteVehicleRecord(InvalidIdWriter, 0, TEXT("A"), TEXT("ADisplay"), TEXT("World.A"), Transform, 1);
	TestVehicleRejectedBuffer(*this, TEXT("Invalid id"), MoveTemp(InvalidId));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntRegistrySnapshotAllocatorContinuityTest,
	"Sentinal.Simulation.RegistrySnapshot.AllocatorContinuity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntRegistrySnapshotAllocatorContinuityTest::RunTest(const FString& Parameters)
{
	using namespace SntRegistrySnapshotTestPrivate;
	FSntEntityIdAllocator SourceAllocator;
	FSntBuildingRegistry SourceBuildings;
	FSntVehicleRegistry SourceVehicles;
	SourceBuildings.SetSharedAllocator(SourceAllocator);
	SourceVehicles.SetSharedAllocator(SourceAllocator);
	const FSntEntityId FirstBuilding = SourceBuildings.RegisterBuilding(MakeBuilding(1));
	const FSntEntityId FirstVehicle = SourceVehicles.RegisterVehicle(MakeVehicle(1));
	const FSntEntityId SecondBuilding = SourceBuildings.RegisterBuilding(MakeBuilding(2));

	TArray<uint8> AllocatorBytes;
	TArray<uint8> BuildingBytes;
	TArray<uint8> VehicleBytes;
	FMemoryWriter AllocatorWriter(AllocatorBytes);
	FMemoryWriter BuildingWriter(BuildingBytes);
	FMemoryWriter VehicleWriter(VehicleBytes);
	AllocatorWriter << SourceAllocator;
	BuildingWriter << SourceBuildings;
	VehicleWriter << SourceVehicles;

	FSntEntityIdAllocator RestoredAllocator;
	FSntBuildingRegistry RestoredBuildings;
	FSntVehicleRegistry RestoredVehicles;
	FMemoryReader AllocatorReader(AllocatorBytes);
	FMemoryReader BuildingReader(BuildingBytes);
	FMemoryReader VehicleReader(VehicleBytes);
	AllocatorReader << RestoredAllocator;
	BuildingReader << RestoredBuildings;
	VehicleReader << RestoredVehicles;
	RestoredBuildings.SetSharedAllocator(RestoredAllocator);
	RestoredVehicles.SetSharedAllocator(RestoredAllocator);
	const FSntEntityId NewBuilding = RestoredBuildings.RegisterBuilding(MakeBuilding(3));
	const FSntEntityId NewVehicle = RestoredVehicles.RegisterVehicle(MakeVehicle(2));

	TestTrue(TEXT("Allocator snapshot restores"), !AllocatorReader.IsError());
	TestTrue(TEXT("Building snapshot restores"), !BuildingReader.IsError());
	TestTrue(TEXT("Vehicle snapshot restores"), !VehicleReader.IsError());
	TestNotEqual(TEXT("New ids differ"), NewBuilding.GetValue(), NewVehicle.GetValue());
	for (const FSntEntityId Existing : {FirstBuilding, FirstVehicle, SecondBuilding})
	{
		TestNotEqual(TEXT("New building id does not collide"), NewBuilding.GetValue(), Existing.GetValue());
		TestNotEqual(TEXT("New vehicle id does not collide"), NewVehicle.GetValue(), Existing.GetValue());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntRegistrySnapshotEnumGuardRejectsGeneratedMaxTest,
	"Sentinal.Simulation.RegistrySnapshot.EnumGuardRejectsGeneratedMax",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntRegistrySnapshotEnumGuardRejectsGeneratedMaxTest::RunTest(const FString& Parameters)
{
	using namespace SntRegistrySnapshotTestPrivate;
	TestGeneratedMaxGuard<ESntBuildingStatus>(
		*this,
		TEXT("ESntBuildingStatus"),
		[](ESntBuildingStatus Value) { return SntRecordEnumGuards::IsAuthoredValue(Value); });
	TestGeneratedMaxGuard<ESntDistrict>(
		*this,
		TEXT("ESntDistrict"),
		[](ESntDistrict Value) { return SntRecordEnumGuards::IsAuthoredValue(Value); });
	TestGeneratedMaxGuard<ESntVehicleStatus>(
		*this,
		TEXT("ESntVehicleStatus"),
		[](ESntVehicleStatus Value) { return SntRecordEnumGuards::IsAuthoredValue(Value); });
	return true;
}

#endif
