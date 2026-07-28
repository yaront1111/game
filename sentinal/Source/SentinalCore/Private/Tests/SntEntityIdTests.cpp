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
	FSntEntityKindTest,
	"Sentinal.Core.EntityId.Enums",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntEntityKindTest::RunTest(const FString& Parameters)
{
	// Pins the canonical authority-tier kind enum. H-5.2 consolidated the duplicate
	// representation-tier kind enum into this core ESntEntityKind and deleted the dead status enum;
	// USntWorldBindingComponent's Building-vs-Vehicle routing depends on these byte values staying stable.
	TestEqual(TEXT("Building enum value"), static_cast<int32>(ESntEntityKind::Building), 0);
	TestEqual(TEXT("Vehicle enum value"), static_cast<int32>(ESntEntityKind::Vehicle), 1);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntEntityIdAllocatorSerializeTest,
	"Sentinal.Core.EntityId.AllocatorSerialize",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntEntityIdAllocatorSerializeTest::RunTest(const FString& Parameters)
{
	// Issue five ids and remember exactly which raw values were handed out before any save.
	FSntEntityIdAllocator A;
	const FSntEntityId Pre1 = A.AllocateNext();
	const FSntEntityId Pre2 = A.AllocateNext();
	const FSntEntityId Pre3 = A.AllocateNext();
	const FSntEntityId Pre4 = A.AllocateNext();
	const FSntEntityId Pre5 = A.AllocateNext();
	TestEqual(TEXT("First pre-save raw id"), Pre1.GetValue(), uint64(1));
	TestEqual(TEXT("Second pre-save raw id"), Pre2.GetValue(), uint64(2));
	TestEqual(TEXT("Third pre-save raw id"), Pre3.GetValue(), uint64(3));
	TestEqual(TEXT("Fourth pre-save raw id"), Pre4.GetValue(), uint64(4));
	TestEqual(TEXT("Fifth pre-save raw id"), Pre5.GetValue(), uint64(5));

	TSet<uint64> PreSet;
	PreSet.Add(Pre1.GetValue());
	PreSet.Add(Pre2.GetValue());
	PreSet.Add(Pre3.GetValue());
	PreSet.Add(Pre4.GetValue());
	PreSet.Add(Pre5.GetValue());
	TestEqual(TEXT("Five distinct ids issued before save"), PreSet.Num(), 5);

	// Serialize the allocator's high-water state, then reload into a fresh instance.
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	Writer << A;
	TestFalse(TEXT("Serialization did not error"), Writer.IsError());
	TestTrue(TEXT("Serialized allocator produced bytes"), Bytes.Num() > 0);
	TestEqual(TEXT("Serialized stream leads with the version tag"),
		static_cast<int32>(Bytes[0]),
		static_cast<int32>(FSntEntityIdAllocator::AllocatorArchiveVersion));

	FSntEntityIdAllocator B;
	FMemoryReader Reader(Bytes);
	Reader << B;
	TestFalse(TEXT("Deserialization did not error"), Reader.IsError());

	// Reload continues monotonically from the saved high-water mark...
	const FSntEntityId Post1 = B.AllocateNext();
	const FSntEntityId Post2 = B.AllocateNext();
	TestEqual(TEXT("Reloaded allocation continues at 6"), Post1.GetValue(), uint64(6));
	TestEqual(TEXT("Reloaded allocation continues at 7"), Post2.GetValue(), uint64(7));

	// ...and never reissues an id that was handed out before the save (zero reuse - the core guarantee).
	TestFalse(TEXT("Post-reload id 6 was not issued before save"), PreSet.Contains(Post1.GetValue()));
	TestFalse(TEXT("Post-reload id 7 was not issued before save"), PreSet.Contains(Post2.GetValue()));

	// Reset() returns the allocator to empty: the next id is 1 again.
	FSntEntityIdAllocator C;
	C.AllocateNext();
	C.AllocateNext();
	C.Reset();
	TestEqual(TEXT("Reset restarts allocation at 1"), C.AllocateNext().GetValue(), uint64(1));

	// SetNext(N) restores a known high-water mark: the next id is N + 1.
	FSntEntityIdAllocator D;
	D.SetNext(uint64(100));
	TestEqual(TEXT("SetNext(100) yields next id 101"), D.AllocateNext().GetValue(), uint64(101));

	// Per-instance independence: mutating D above leaves a separate fresh allocator starting at 1
	// (pins that Reset/SetNext keep the counter per-instance, never static/global).
	FSntEntityIdAllocator E;
	TestEqual(TEXT("Independent allocator still starts at 1"), E.AllocateNext().GetValue(), uint64(1));

	return true;
}

#endif
