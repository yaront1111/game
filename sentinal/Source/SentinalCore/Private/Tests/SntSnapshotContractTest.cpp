#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "SntEntityIdAllocator.h"
#include "SntSnapshot.h"

namespace SntSnapshotContractTestPrivate
{
struct FSntSnapshotContractProbe
{
	SNT_SNAPSHOT_CONTRACT(FSntSnapshotContractProbe, 2, 1);

	int32 Payload = 0;
	int32 ExtraPayload = 0;
};
}

void SntSnapshotContractTestPrivate::FSntSnapshotContractProbe::SerializeSnapshot(FArchive& Ar)
{
	uint8 Version = 0;
	if (!FSntSnapshotHeader::SerializeVersionTag(
			Ar, SnapshotName(), SnapshotVersion, MinSupportedSnapshotVersion, Version))
	{
		return;
	}
	Ar << Payload;
	if (Version >= 2)
	{
		Ar << ExtraPayload;
	}
	else if (Ar.IsLoading())
	{
		ExtraPayload = 0;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntSnapshotMacroOnlyAdoptionTest,
	"Sentinal.Core.SnapshotContract.MacroOnlyAdoption",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntSnapshotMacroOnlyAdoptionTest::RunTest(const FString& Parameters)
{
	using SntSnapshotContractTestPrivate::FSntSnapshotContractProbe;
	FSntSnapshotContractProbe Source;
	Source.Payload = 7;
	Source.ExtraPayload = 11;
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	Writer << Source;
	TestFalse(TEXT("Current snapshot writes without error"), Writer.IsError());
	TestTrue(TEXT("Current snapshot produces bytes"), !Bytes.IsEmpty());
	if (Bytes.IsEmpty())
	{
		return false;
	}
	TestEqual(TEXT("Version tag is the first byte"), Bytes[0], FSntSnapshotContractProbe::SnapshotVersion);

	FSntSnapshotContractProbe Restored;
	FMemoryReader Reader(Bytes);
	Reader << Restored;
	TestFalse(TEXT("Current snapshot reads without error"), Reader.IsError());
	TestEqual(TEXT("Current payload restores"), Restored.Payload, 7);
	TestEqual(TEXT("Current extra payload restores"), Restored.ExtraPayload, 11);

	TArray<uint8> LegacyBytes;
	FMemoryWriter LegacyWriter(LegacyBytes);
	uint8 LegacyVersion = 1;
	int32 LegacyPayload = 5;
	LegacyWriter << LegacyVersion;
	LegacyWriter << LegacyPayload;
	FSntSnapshotContractProbe LegacyRestored;
	LegacyRestored.ExtraPayload = 99;
	FMemoryReader LegacyReader(LegacyBytes);
	LegacyReader << LegacyRestored;
	TestFalse(TEXT("Supported v1 snapshot reads without error"), LegacyReader.IsError());
	TestEqual(TEXT("Legacy payload restores"), LegacyRestored.Payload, 5);
	TestEqual(TEXT("Legacy absent field resets"), LegacyRestored.ExtraPayload, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntSnapshotRejectsTooNewVersionTest,
	"Sentinal.Core.SnapshotContract.RejectsTooNewVersion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntSnapshotRejectsTooNewVersionTest::RunTest(const FString& Parameters)
{
	AddExpectedErrorPlain(
		SntSnapshot::VersionRejectedLogPrefix,
		EAutomationExpectedErrorFlags::Contains,
		1);
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	uint8 Version = 3;
	int32 Payload = 1;
	Writer << Version;
	Writer << Payload;
	SntSnapshotContractTestPrivate::FSntSnapshotContractProbe Target;
	FMemoryReader Reader(Bytes);
	Reader << Target;
	TestTrue(TEXT("Too-new version is rejected"), Reader.IsError());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntSnapshotRejectsZeroVersionTest,
	"Sentinal.Core.SnapshotContract.RejectsZeroVersion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntSnapshotRejectsZeroVersionTest::RunTest(const FString& Parameters)
{
	AddExpectedErrorPlain(
		SntSnapshot::VersionRejectedLogPrefix,
		EAutomationExpectedErrorFlags::Contains,
		1);
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	uint8 Version = 0;
	int32 Payload = 1;
	Writer << Version;
	Writer << Payload;
	SntSnapshotContractTestPrivate::FSntSnapshotContractProbe Target;
	FMemoryReader Reader(Bytes);
	Reader << Target;
	TestTrue(TEXT("Zero version is rejected"), Reader.IsError());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntSnapshotRejectionLeavesTargetUntouchedTest,
	"Sentinal.Core.SnapshotContract.RejectionLeavesTargetUntouched",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntSnapshotRejectionLeavesTargetUntouchedTest::RunTest(const FString& Parameters)
{
	AddExpectedErrorPlain(
		SntSnapshot::VersionRejectedLogPrefix,
		EAutomationExpectedErrorFlags::Contains,
		1);
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	uint8 Version = 99;
	int32 Payload = 1;
	Writer << Version;
	Writer << Payload;
	SntSnapshotContractTestPrivate::FSntSnapshotContractProbe Target;
	Target.Payload = 4242;
	Target.ExtraPayload = 17;
	FMemoryReader Reader(Bytes);
	Reader << Target;
	TestTrue(TEXT("Unsupported version is rejected"), Reader.IsError());
	TestEqual(TEXT("Rejected load leaves payload untouched"), Target.Payload, 4242);
	TestEqual(TEXT("Rejected load leaves extra payload untouched"), Target.ExtraPayload, 17);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntEntityIdAllocatorSnapshotRejectsUnknownVersionTest,
	"Sentinal.Core.EntityIdAllocator.SnapshotRejectsUnknownVersion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntEntityIdAllocatorSnapshotRejectsUnknownVersionTest::RunTest(const FString& Parameters)
{
	AddExpectedErrorPlain(
		SntSnapshot::VersionRejectedLogPrefix,
		EAutomationExpectedErrorFlags::Contains,
		1);
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	uint8 BadVersion = 99;
	uint64 NextRawField = 500;
	Writer << BadVersion;
	Writer << NextRawField;
	FSntEntityIdAllocator Target;
	Target.AllocateNext();
	Target.AllocateNext();
	Target.AllocateNext();
	FMemoryReader Reader(Bytes);
	Reader << Target;
	TestTrue(TEXT("Allocator rejects an unsupported version"), Reader.IsError());
	TestEqual(TEXT("Allocator high-water remains untouched"), Target.AllocateNext().GetValue(), uint64(4));
	return true;
}

#endif
