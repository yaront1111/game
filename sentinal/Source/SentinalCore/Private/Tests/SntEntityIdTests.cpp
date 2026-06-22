#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Containers/Array.h"
#include "Containers/Set.h"
#include "SntCoreTypes.h"
#include "SntEntityId.h"
#include "SntEntityIdAllocator.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntEntityIdAllocatorTest,
	"Sentinal.Core.EntityId.Allocator",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntEntityIdAllocatorTest::RunTest(const FString& Parameters)
{
	FSntEntityIdAllocator Allocator;
	const FSntEntityId DefaultId;
	TestFalse(TEXT("Default entity id is invalid"), DefaultId.IsValid());

	const FSntEntityId First = Allocator.AllocateNext();
	const FSntEntityId Second = Allocator.AllocateNext();
	const FSntEntityId Third = Allocator.AllocateNext();

	TestEqual(TEXT("First allocated raw id"), First.GetValue(), uint64(1));
	TestEqual(TEXT("Second allocated raw id"), Second.GetValue(), uint64(2));
	TestEqual(TEXT("Third allocated raw id"), Third.GetValue(), uint64(3));
	TestTrue(TEXT("First allocated id is valid"), First.IsValid());
	TestTrue(TEXT("Second allocated id is valid"), Second.IsValid());
	TestTrue(TEXT("Third allocated id is valid"), Third.IsValid());

	TSet<FSntEntityId> UniqueIds;
	FSntEntityIdAllocator BulkAllocator;
	for (int32 Index = 0; Index < 1000; ++Index)
	{
		UniqueIds.Add(BulkAllocator.AllocateNext());
	}
	TestEqual(TEXT("Allocator returns 1000 unique ids"), UniqueIds.Num(), 1000);

	FSntEntityIdAllocator FirstAllocator;
	FSntEntityIdAllocator SecondAllocator;
	TestEqual(TEXT("First allocator starts at one"), FirstAllocator.AllocateNext().GetValue(), uint64(1));
	TestEqual(TEXT("Second allocator starts at one"), SecondAllocator.AllocateNext().GetValue(), uint64(1));

	FSntEntityId Original(uint64(42));
	TArray<uint8> SerializedBytes;
	FMemoryWriter Writer(SerializedBytes);
	Writer << Original;

	FSntEntityId RoundTripped;
	FMemoryReader Reader(SerializedBytes);
	Reader << RoundTripped;
	TestTrue(TEXT("Serialized id round-trips equality"), Original == RoundTripped);
	TestEqual(TEXT("Serialized id round-trips raw value"), RoundTripped.GetValue(), uint64(42));

	const FSntEntityId SameAsFirst(First.GetValue());
	const FSntEntityId DifferentFromFirst(uint64(99));
	TestTrue(TEXT("Ids with the same value compare equal"), First == SameAsFirst);
	TestFalse(TEXT("Ids with different values compare unequal"), First == DifferentFromFirst);
	TestEqual(TEXT("Equal ids have equal hashes"), GetTypeHash(First), GetTypeHash(SameAsFirst));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntEntityKindStatusTest,
	"Sentinal.Core.EntityId.Enums",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntEntityKindStatusTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Building enum value"), static_cast<int32>(ESntEntityKind::Building), 0);
	TestEqual(TEXT("Vehicle enum value"), static_cast<int32>(ESntEntityKind::Vehicle), 1);

	TestEqual(TEXT("Unknown status enum value"), static_cast<int32>(ESntEntityStatus::Unknown), 0);
	TestEqual(TEXT("Active status enum value"), static_cast<int32>(ESntEntityStatus::Active), 1);
	TestEqual(TEXT("Inactive status enum value"), static_cast<int32>(ESntEntityStatus::Inactive), 2);

	return true;
}

#endif
