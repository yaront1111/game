#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Containers/Array.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "SntRngStreams.h"
#include "SntSnapshot.h"

namespace SntRngStreamsTestsPrivate
{
	// Writes one raw (System, EntityId, Sequence, CurrentSeed) entry using the exact field order/types
	// FSntRngStreams::Serialize uses per-entry — lets hostile-archive tests hand-author well-typed buffers
	// (e.g. duplicate keys) without depending on FSntRngStreams' internals.
	void WriteRawEntry(FArchive& Ar, FString System, uint64 EntityId, int32 Sequence, int32 CurrentSeed)
	{
		Ar << System;
		Ar << EntityId;
		Ar << Sequence;
		Ar << CurrentSeed;
	}

	// Draws NumDraws values from (System,EntityIdA,Sequence) while interleaving two "noise" draws from
	// (System,EntityIdB,Sequence) after each -- returns true iff A's sequence exactly matches an
	// undisturbed control that draws ONLY from A. Proves true stream independence (B never advances A),
	// not merely that two sequences differ.
	bool ContextIsIsolatedFromInterleavedDraws(int32 CampaignSeed, FName System, uint64 EntityIdA, uint64 EntityIdB, int32 Sequence, int32 NumDraws)
	{
		FSntRngStreams Alone(CampaignSeed);
		TArray<uint32> AloneDraws;
		for (int32 Index = 0; Index < NumDraws; ++Index)
		{
			AloneDraws.Add(Alone.GetStream(System, EntityIdA, Sequence).GetUnsignedInt());
		}

		FSntRngStreams Interleaved(CampaignSeed);
		for (int32 Index = 0; Index < NumDraws; ++Index)
		{
			const uint32 Draw = Interleaved.GetStream(System, EntityIdA, Sequence).GetUnsignedInt();
			if (Draw != AloneDraws[Index])
			{
				return false;
			}
			Interleaved.GetStream(System, EntityIdB, Sequence).GetUnsignedInt();
			Interleaved.GetStream(System, EntityIdB, Sequence).GetUnsignedInt();
		}
		return true;
	}
}

// Same seed + same context request order => identical draw sequences (DoD); the key/seed helpers are
// deterministic.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntRngStreamsReproducibilityTest,
	"Sentinal.Core.RngStreams.Reproducibility",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntRngStreamsReproducibilityTest::RunTest(const FString& Parameters)
{
	const FName Traffic(TEXT("Traffic"));

	FSntRngStreams A(12345);
	FSntRngStreams B(12345);
	bool bIdentical = true;
	for (int32 Index = 0; Index < 16; ++Index)
	{
		bIdentical = bIdentical && (A.GetStream(Traffic, 42, 0).GetUnsignedInt() == B.GetStream(Traffic, 42, 0).GetUnsignedInt());
	}
	TestTrue(TEXT("Same seed + context => identical draw sequence"), bIdentical);

	const uint32 CtxA = FSntRngStreams::MakeContextHash(Traffic, 42, 0);
	const uint32 CtxA2 = FSntRngStreams::MakeContextHash(Traffic, 42, 0);
	TestTrue(TEXT("MakeContextHash is deterministic for identical inputs"), CtxA == CtxA2);
	TestTrue(TEXT("MakeContextHash differs when the sequence differs"),
		CtxA != FSntRngStreams::MakeContextHash(Traffic, 42, 1));
	TestTrue(TEXT("MakeContextHash differs when the entity differs"),
		CtxA != FSntRngStreams::MakeContextHash(Traffic, 43, 0));
	TestEqual(TEXT("DeriveStreamSeed is deterministic"),
		FSntRngStreams::DeriveStreamSeed(12345, CtxA), FSntRngStreams::DeriveStreamSeed(12345, CtxA));

	return true;
}

// Exact interleaving isolation between two contexts, plus GetStream idempotency (no reseed/duplicate
// entry on repeated lookups).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntRngStreamsIndependenceTest,
	"Sentinal.Core.RngStreams.Independence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntRngStreamsIndependenceTest::RunTest(const FString& Parameters)
{
	using namespace SntRngStreamsTestsPrivate;
	const FName Traffic(TEXT("Traffic"));
	const FName Econ(TEXT("Econ"));

	TestTrue(TEXT("Context A's draw sequence is exactly unaffected by interleaved draws from context B"),
		ContextIsIsolatedFromInterleavedDraws(4242, Traffic, 1, 2, 0, 8));

	FSntRngStreams Idempotent(1);
	Idempotent.GetStream(Traffic, 42, 0);
	Idempotent.GetStream(Traffic, 42, 0);
	TestEqual(TEXT("Repeated GetStream on the same context creates exactly one entry"), Idempotent.NumStreams(), 1);
	const int32 SeedBefore = Idempotent.GetStream(Traffic, 42, 0).GetCurrentSeed();
	const int32 SeedAfter = Idempotent.GetStream(Traffic, 42, 0).GetCurrentSeed();
	TestEqual(TEXT("Repeated GetStream without drawing does not change position"), SeedAfter, SeedBefore);

	FSntRngStreams TwoContexts(1);
	TwoContexts.GetStream(Traffic, 1, 0);
	TwoContexts.GetStream(Econ, 1, 0);
	TestEqual(TEXT("Two different contexts occupy two distinct entries"), TwoContexts.NumStreams(), 2);

	return true;
}

// Regression for the exact collision QA flagged: UE 5.8 GetTypeHash(uint64) is low32 + high32*23
// (Templates/TypeHash.h GetTypeHash64), so EntityId 23 and 0x0000000100000000 both hash to 23. A
// context-identity scheme that ever used a derived hash directly as TMap identity would alias these two
// distinct contexts onto one mutable stream.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntRngStreamsCollisionRegressionTest,
	"Sentinal.Core.RngStreams.CollisionRegression",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntRngStreamsCollisionRegressionTest::RunTest(const FString& Parameters)
{
	using namespace SntRngStreamsTestsPrivate;
	const FName Traffic(TEXT("Traffic"));
	constexpr uint64 EntityLow = 23;
	constexpr uint64 EntityHigh = 0x0000000100000000ULL;

	TestTrue(TEXT("Sanity: GetTypeHash(uint64) really does collide for this pair"),
		GetTypeHash(EntityLow) == GetTypeHash(EntityHigh));

	TestTrue(TEXT("Colliding-hash contexts are fully independent streams (no cross-advance)"),
		ContextIsIsolatedFromInterleavedDraws(555, Traffic, EntityLow, EntityHigh, 0, 8));

	FSntRngStreams TwoEntities(555);
	TwoEntities.GetStream(Traffic, EntityLow, 0).GetUnsignedInt();
	TwoEntities.GetStream(Traffic, EntityHigh, 0).GetUnsignedInt();
	TestEqual(TEXT("Colliding-hash contexts occupy two distinct live stream entries"), TwoEntities.NumStreams(), 2);

	return true;
}

// A caller may naturally hold one named-stream handle while requesting other named streams.
// Growing the provider must not invalidate that earlier handle or split its draw position from
// a freshly acquired handle for the same context.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntRngStreamsHandleSurvivesSiblingGrowthTest,
	"Sentinal.Core.RngStreams.HandleSurvivesSiblingGrowth",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntRngStreamsHandleSurvivesSiblingGrowthTest::RunTest(const FString& Parameters)
{
	const FName HeldSystem(TEXT("Held"));
	const FName SiblingSystem(TEXT("Sibling"));
	constexpr int32 CampaignSeed = 13579;
	constexpr int32 SiblingCount = 4096;

	FSntRngStreams Subject(CampaignSeed);
	FSntRngStreams Control(CampaignSeed);
	FSntRngStreamHandle Held = Subject.GetStream(HeldSystem, 1, 0);
	FSntRngStreamHandle ControlHandle = Control.GetStream(HeldSystem, 1, 0);

	for (int32 Index = 0; Index < SiblingCount; ++Index)
	{
		Subject.GetStream(SiblingSystem, static_cast<uint64>(Index) + 2, Index);
	}
	TestEqual(TEXT("All sibling contexts were added"), Subject.NumStreams(), SiblingCount + 1);

	const uint32 HeldFirst = Held.GetUnsignedInt();
	const uint32 ExpectedFirst = ControlHandle.GetUnsignedInt();
	TestTrue(TEXT("Held handle remains valid after sibling map growth"), HeldFirst == ExpectedFirst);

	const uint32 FreshSecond = Subject.GetStream(HeldSystem, 1, 0).GetUnsignedInt();
	const uint32 ExpectedSecond = ControlHandle.GetUnsignedInt();
	TestTrue(TEXT("Held and freshly acquired handles share one live draw position"),
		FreshSecond == ExpectedSecond);

	return true;
}

// Campaign seed actually influences the derived stream (a global/ignored seed would let this pass by
// accident with only a single live stream in play).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntRngStreamsCampaignSeedInfluenceTest,
	"Sentinal.Core.RngStreams.CampaignSeedInfluence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntRngStreamsCampaignSeedInfluenceTest::RunTest(const FString& Parameters)
{
	const FName Traffic(TEXT("Traffic"));
	FSntRngStreams SeedA(12345);
	FSntRngStreams SeedB(99999);

	bool bAnyDifferent = false;
	for (int32 Index = 0; Index < 8; ++Index)
	{
		const uint32 DrawA = SeedA.GetStream(Traffic, 42, 0).GetUnsignedInt();
		const uint32 DrawB = SeedB.GetStream(Traffic, 42, 0).GetUnsignedInt();
		bAnyDifferent = bAnyDifferent || (DrawA != DrawB);
	}
	TestTrue(TEXT("Different campaign seeds produce different draws for the identical context"), bAnyDifferent);

	const uint32 Ctx = FSntRngStreams::MakeContextHash(Traffic, 42, 0);
	TestNotEqual(TEXT("DeriveStreamSeed itself differs by campaign seed"),
		FSntRngStreams::DeriveStreamSeed(12345, Ctx), FSntRngStreams::DeriveStreamSeed(99999, Ctx));

	return true;
}

// Pinned golden vectors for System="Traffic", EntityId=42, Sequence=0, CampaignSeed=12345 -- independently
// computed OUTSIDE this codebase (FNV-1a offset basis 2166136261 / prime 16777619 over byte-explicit LE
// fields; FRandomStream's public LCG Seed = Seed*196314165 + 907633515). This test fails immediately if
// MakeContextHash / DeriveStreamSeed / FRandomStream's draw algorithm ever silently changes, which a
// process-local-only hash (e.g. engine GetTypeHash) could do across engine versions or builds.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntRngStreamsGoldenVectorTest,
	"Sentinal.Core.RngStreams.GoldenVector",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntRngStreamsGoldenVectorTest::RunTest(const FString& Parameters)
{
	const FName System(TEXT("Traffic"));
	constexpr uint64 EntityId = 42;
	constexpr int32 Sequence = 0;
	constexpr int32 CampaignSeed = 12345;

	const uint32 Hash = FSntRngStreams::MakeContextHash(System, EntityId, Sequence);
	TestTrue(TEXT("MakeContextHash matches the pinned golden value"), Hash == 2017054508u);

	const int32 Seed = FSntRngStreams::DeriveStreamSeed(CampaignSeed, Hash);
	TestEqual(TEXT("DeriveStreamSeed matches the pinned golden value"), Seed, -1139206020);

	FSntRngStreams Streams(CampaignSeed);
	FSntRngStreamHandle Handle = Streams.GetStream(System, EntityId, Sequence);
	TestTrue(TEXT("Golden draw #1 matches"), Handle.GetUnsignedInt() == 2325701911u);
	TestTrue(TEXT("Golden draw #2 matches"), Handle.GetUnsignedInt() == 3310234926u);
	TestTrue(TEXT("Golden draw #3 matches"), Handle.GetUnsignedInt() == 4022236657u);
	TestEqual(TEXT("GetCurrentSeed after 3 golden draws"), Handle.GetCurrentSeed(), -272730639);

	return true;
}

// FName comparison is case-INSENSITIVE, so FName("Traffic") == FName("TRAFFIC") and both must resolve to
// ONE stream. FName::ToString() returns whichever casing was registered first in the process, so hashing
// the raw string would let two equal keys derive different seeds depending on run-varying registration
// order. MakeContextHash lowercases to keep the derived seed consistent with FName's own equality.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntRngStreamsSystemCaseInsensitivityTest,
	"Sentinal.Core.RngStreams.SystemCaseInsensitivity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntRngStreamsSystemCaseInsensitivityTest::RunTest(const FString& Parameters)
{
	const FName Mixed(TEXT("TrAfFiC"));
	const FName Upper(TEXT("TRAFFIC"));

	TestTrue(TEXT("Premise: differently-cased FNames compare equal"), Mixed == Upper);
	TestTrue(TEXT("MakeContextHash is case-insensitive, matching FName equality"),
		FSntRngStreams::MakeContextHash(Mixed, 42, 0) == FSntRngStreams::MakeContextHash(Upper, 42, 0));

	// Same key => one stream, and the second spelling continues the first's sequence rather than restarting.
	FSntRngStreams Streams(12345);
	const uint32 First = Streams.GetStream(Mixed, 42, 0).GetUnsignedInt();
	const uint32 Second = Streams.GetStream(Upper, 42, 0).GetUnsignedInt();
	TestEqual(TEXT("Differently-cased system tags share one stream entry"), Streams.NumStreams(), 1);
	TestTrue(TEXT("Second spelling continues the sequence (did not restart)"), First != Second);

	FSntRngStreams Control(12345);
	const uint32 CtrlFirst = Control.GetStream(Mixed, 42, 0).GetUnsignedInt();
	const uint32 CtrlSecond = Control.GetStream(Mixed, 42, 0).GetUnsignedInt();
	TestTrue(TEXT("Interleaved casing yields the identical sequence to one consistent spelling"),
		First == CtrlFirst && Second == CtrlSecond);

	return true;
}

// Stream state serializes + restores so draws after restore match the no-save case (DoD).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntRngStreamsSerializeTest,
	"Sentinal.Core.RngStreams.Serialize",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntRngStreamsSerializeTest::RunTest(const FString& Parameters)
{
	const FName Econ(TEXT("Econ"));

	// Control: a single provider draws 10 from the context (the "no save occurred" sequence).
	FSntRngStreams Control(999);
	TArray<uint32> Ctrl;
	for (int32 Index = 0; Index < 10; ++Index)
	{
		Ctrl.Add(Control.GetStream(Econ, 7, 1).GetUnsignedInt());
	}

	// Live: draw the first 5, then serialize.
	FSntRngStreams Live(999);
	TArray<uint32> Pre;
	for (int32 Index = 0; Index < 5; ++Index)
	{
		Pre.Add(Live.GetStream(Econ, 7, 1).GetUnsignedInt());
	}

	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	Writer << Live;
	TestFalse(TEXT("Serialization did not error"), Writer.IsError());
	TestTrue(TEXT("Serialized provider produced bytes"), Bytes.Num() > 0);
	TestEqual(TEXT("Serialized stream leads with the version tag"),
		static_cast<int32>(Bytes[0]), static_cast<int32>(FSntRngStreams::SnapshotVersion));

	// Restore into a fresh provider and draw the next 5.
	FSntRngStreams Restored;
	FMemoryReader Reader(Bytes);
	Reader << Restored;
	TestFalse(TEXT("Deserialization did not error"), Reader.IsError());
	TestEqual(TEXT("Restored campaign seed matches"), Restored.GetCampaignSeed(), 999);

	TArray<uint32> Post;
	for (int32 Index = 0; Index < 5; ++Index)
	{
		Post.Add(Restored.GetStream(Econ, 7, 1).GetUnsignedInt());
	}

	bool bPreMatches = true;
	bool bPostMatches = true;
	for (int32 Index = 0; Index < 5; ++Index)
	{
		bPreMatches = bPreMatches && (Pre[Index] == Ctrl[Index]);
		bPostMatches = bPostMatches && (Post[Index] == Ctrl[Index + 5]);
	}
	TestTrue(TEXT("Pre-save draws match the unsaved control"), bPreMatches);
	TestTrue(TEXT("Post-restore draws continue the identical sequence (round-trip determinism)"), bPostMatches);

	// Empty provider (no streams requested) round-trips cleanly.
	FSntRngStreams Empty(1);
	TArray<uint8> EmptyBytes;
	FMemoryWriter EmptyWriter(EmptyBytes);
	EmptyWriter << Empty;
	FSntRngStreams EmptyRestored;
	FMemoryReader EmptyReader(EmptyBytes);
	EmptyReader << EmptyRestored;
	TestEqual(TEXT("Empty provider restores its seed"), EmptyRestored.GetCampaignSeed(), 1);
	TestEqual(TEXT("Empty provider restores zero streams"), EmptyRestored.NumStreams(), 0);

	return true;
}

// Multiple contexts at UNEQUAL draw positions (including one never drawn at all) must each restore to
// their own position, not a conflated/shared one.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntRngStreamsMultiContextRestoreTest,
	"Sentinal.Core.RngStreams.MultiContextRestore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntRngStreamsMultiContextRestoreTest::RunTest(const FString& Parameters)
{
	const FName SysA(TEXT("Traffic"));
	const FName SysB(TEXT("Econ"));
	const FName SysC(TEXT("Incident"));

	FSntRngStreams Live(2468);
	for (int32 Index = 0; Index < 3; ++Index)
	{
		Live.GetStream(SysA, 1, 0).GetUnsignedInt();
	}
	for (int32 Index = 0; Index < 7; ++Index)
	{
		Live.GetStream(SysB, 2, 5).GetUnsignedInt();
	}
	Live.GetStream(SysC, 3, 0); // touched/created, zero draws
	TestEqual(TEXT("Three distinct live contexts before save"), Live.NumStreams(), 3);

	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	Writer << Live;
	TestFalse(TEXT("Multi-context save did not error"), Writer.IsError());

	FSntRngStreams Restored;
	FMemoryReader Reader(Bytes);
	Reader << Restored;
	TestFalse(TEXT("Multi-context restore did not error"), Reader.IsError());
	TestEqual(TEXT("Restored stream count matches"), Restored.NumStreams(), 3);

	TestEqual(TEXT("Context A resumes at its own position"),
		Restored.GetStream(SysA, 1, 0).GetCurrentSeed(), Live.GetStream(SysA, 1, 0).GetCurrentSeed());
	TestEqual(TEXT("Context B resumes at its own position"),
		Restored.GetStream(SysB, 2, 5).GetCurrentSeed(), Live.GetStream(SysB, 2, 5).GetCurrentSeed());
	TestEqual(TEXT("Context C (never drawn) resumes at its own position"),
		Restored.GetStream(SysC, 3, 0).GetCurrentSeed(), Live.GetStream(SysC, 3, 0).GetCurrentSeed());

	const uint32 NextA_Live = Live.GetStream(SysA, 1, 0).GetUnsignedInt();
	const uint32 NextA_Restored = Restored.GetStream(SysA, 1, 0).GetUnsignedInt();
	TestTrue(TEXT("Context A's next draw matches between live and restored"), NextA_Restored == NextA_Live);

	const uint32 NextB_Live = Live.GetStream(SysB, 2, 5).GetUnsignedInt();
	const uint32 NextB_Restored = Restored.GetStream(SysB, 2, 5).GetUnsignedInt();
	TestTrue(TEXT("Context B's next draw matches between live and restored"), NextB_Restored == NextB_Live);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntRngStreamsCanonicalStreamOrderTest,
	"Sentinal.Core.RngStreams.CanonicalStreamOrder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntRngStreamsCanonicalStreamOrderTest::RunTest(const FString& Parameters)
{
	const FSntRngContextKey Contexts[] = {
		FSntRngContextKey(TEXT("Traffic"), 1, 0),
		FSntRngContextKey(TEXT("Econ"), 2, 5),
		FSntRngContextKey(TEXT("Incident"), 3, 0),
	};
	FSntRngStreams Forward(1234);
	FSntRngStreams Reverse(1234);
	for (const FSntRngContextKey& Context : Contexts)
	{
		Forward.GetStream(Context.System, Context.EntityId, Context.Sequence);
	}
	for (int32 Index = UE_ARRAY_COUNT(Contexts) - 1; Index >= 0; --Index)
	{
		const FSntRngContextKey& Context = Contexts[Index];
		Reverse.GetStream(Context.System, Context.EntityId, Context.Sequence);
	}
	for (const FSntRngContextKey& Context : Contexts)
	{
		for (int32 Draw = 0; Draw < 3; ++Draw)
		{
			TestEqual(
				TEXT("Same context draw matches despite insertion order"),
				Forward.GetStream(Context.System, Context.EntityId, Context.Sequence).GetUnsignedInt(),
				Reverse.GetStream(Context.System, Context.EntityId, Context.Sequence).GetUnsignedInt());
		}
	}

	const TArray<FSntRngStreamState> ForwardStates = Forward.GetCanonicalStreamStates();
	const TArray<FSntRngStreamState> ReverseStates = Reverse.GetCanonicalStreamStates();
	TestEqual(TEXT("Canonical state count"), ForwardStates.Num(), 3);
	TestEqual(TEXT("Reverse canonical state count"), ReverseStates.Num(), 3);
	if (ForwardStates.Num() != 3 || ReverseStates.Num() != 3)
	{
		return false;
	}
	TestTrue(TEXT("Canonical state contents ignore insertion order"), ForwardStates == ReverseStates);
	TestEqual(TEXT("First canonical system"), ForwardStates[0].System, FName(TEXT("Econ")));
	TestEqual(TEXT("Second canonical system"), ForwardStates[1].System, FName(TEXT("Incident")));
	TestEqual(TEXT("Third canonical system"), ForwardStates[2].System, FName(TEXT("Traffic")));

	TArray<uint8> ForwardBytes;
	TArray<uint8> ReverseBytes;
	FMemoryWriter ForwardWriter(ForwardBytes);
	FMemoryWriter ReverseWriter(ReverseBytes);
	ForwardWriter << Forward;
	ReverseWriter << Reverse;
	TestTrue(TEXT("Canonical save bytes ignore insertion order"), ForwardBytes == ReverseBytes);
	return true;
}

// Wrong/unknown version byte must fail closed and leave any pre-existing live state untouched.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntRngStreamsHostileWrongVersionTest,
	"Sentinal.Core.RngStreams.HostileArchive.WrongVersion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntRngStreamsHostileWrongVersionTest::RunTest(const FString& Parameters)
{
	AddExpectedErrorPlain(
		SntSnapshot::VersionRejectedLogPrefix,
		EAutomationExpectedErrorFlags::Contains,
		1);
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	uint8 BadVersion = 99;
	int32 CampaignSeedField = 1;
	int32 Count = 0;
	Writer << BadVersion;
	Writer << CampaignSeedField;
	Writer << Count;

	const FName Sentinel(TEXT("Sentinel"));
	FSntRngStreams Target(777);
	Target.GetStream(Sentinel, 1, 0).GetUnsignedInt();
	const int32 SeedBefore = Target.GetStream(Sentinel, 1, 0).GetCurrentSeed();

	FMemoryReader Reader(Bytes);
	Reader << Target;
	TestTrue(TEXT("Wrong version byte reports a load error"), Reader.IsError());
	TestEqual(TEXT("Wrong version: campaign seed untouched"), Target.GetCampaignSeed(), 777);
	TestEqual(TEXT("Wrong version: stream count untouched"), Target.NumStreams(), 1);
	TestEqual(TEXT("Wrong version: stream position untouched"), Target.GetStream(Sentinel, 1, 0).GetCurrentSeed(), SeedBefore);

	return true;
}

// Negative count must fail closed.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntRngStreamsHostileNegativeCountTest,
	"Sentinal.Core.RngStreams.HostileArchive.NegativeCount",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntRngStreamsHostileNegativeCountTest::RunTest(const FString& Parameters)
{
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	uint8 Version = FSntRngStreams::SnapshotVersion;
	int32 CampaignSeedField = 1;
	int32 Count = -1;
	Writer << Version;
	Writer << CampaignSeedField;
	Writer << Count;

	const FName Sentinel(TEXT("Sentinel"));
	FSntRngStreams Target(777);
	Target.GetStream(Sentinel, 1, 0).GetUnsignedInt();

	FMemoryReader Reader(Bytes);
	Reader << Target;
	TestTrue(TEXT("Negative count reports a load error"), Reader.IsError());
	TestEqual(TEXT("Negative count: campaign seed untouched"), Target.GetCampaignSeed(), 777);
	TestEqual(TEXT("Negative count: stream count untouched"), Target.NumStreams(), 1);

	return true;
}

// A count wildly exceeding the archive's remaining bytes must fail fast (not loop toward INT32_MAX).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntRngStreamsHostileOversizedCountTest,
	"Sentinal.Core.RngStreams.HostileArchive.OversizedCount",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntRngStreamsHostileOversizedCountTest::RunTest(const FString& Parameters)
{
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	uint8 Version = FSntRngStreams::SnapshotVersion;
	int32 CampaignSeedField = 1;
	int32 Count = 1000000;
	Writer << Version;
	Writer << CampaignSeedField;
	Writer << Count;
	// Deliberately no entries follow: Count claims a million, the buffer holds only the header.

	const FName Sentinel(TEXT("Sentinel"));
	FSntRngStreams Target(777);
	Target.GetStream(Sentinel, 1, 0).GetUnsignedInt();

	FMemoryReader Reader(Bytes);
	Reader << Target;
	TestTrue(TEXT("Oversized count reports a load error"), Reader.IsError());
	TestEqual(TEXT("Oversized count: campaign seed untouched"), Target.GetCampaignSeed(), 777);
	TestEqual(TEXT("Oversized count: stream count untouched"), Target.NumStreams(), 1);

	return true;
}

// A truncated (mid-entry-chopped) archive must fail closed.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntRngStreamsHostileTruncatedTest,
	"Sentinal.Core.RngStreams.HostileArchive.Truncated",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntRngStreamsHostileTruncatedTest::RunTest(const FString& Parameters)
{
	FSntRngStreams Source(42);
	Source.GetStream(FName(TEXT("Traffic")), 1, 0).GetUnsignedInt();
	Source.GetStream(FName(TEXT("Econ")), 2, 0).GetUnsignedInt();

	TArray<uint8> GoodBytes;
	FMemoryWriter Writer(GoodBytes);
	Writer << Source;
	TestTrue(TEXT("Setup: valid 2-entry archive is long enough to truncate"), GoodBytes.Num() > 4);

	TArray<uint8> Truncated(GoodBytes.GetData(), GoodBytes.Num() - 4);

	const FName Sentinel(TEXT("Sentinel"));
	FSntRngStreams Target(777);
	Target.GetStream(Sentinel, 1, 0).GetUnsignedInt();

	FMemoryReader Reader(Truncated);
	Reader << Target;
	TestTrue(TEXT("Truncated archive reports a load error"), Reader.IsError());
	TestEqual(TEXT("Truncated archive: campaign seed untouched"), Target.GetCampaignSeed(), 777);
	TestEqual(TEXT("Truncated archive: stream count untouched"), Target.NumStreams(), 1);

	return true;
}

// A duplicate context entry must fail closed rather than silently keep the last one.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntRngStreamsHostileDuplicateEntryTest,
	"Sentinal.Core.RngStreams.HostileArchive.DuplicateEntry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntRngStreamsHostileDuplicateEntryTest::RunTest(const FString& Parameters)
{
	using namespace SntRngStreamsTestsPrivate;

	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	uint8 Version = FSntRngStreams::SnapshotVersion;
	int32 CampaignSeedField = 1;
	int32 Count = 2;
	Writer << Version;
	Writer << CampaignSeedField;
	Writer << Count;
	WriteRawEntry(Writer, TEXT("Traffic"), 1, 0, 111);
	WriteRawEntry(Writer, TEXT("Traffic"), 1, 0, 222); // duplicate key, different seed

	const FName Sentinel(TEXT("Sentinel"));
	FSntRngStreams Target(777);
	Target.GetStream(Sentinel, 1, 0).GetUnsignedInt();

	FMemoryReader Reader(Bytes);
	Reader << Target;
	TestTrue(TEXT("Duplicate context entry reports a load error"), Reader.IsError());
	TestEqual(TEXT("Duplicate entry: campaign seed untouched"), Target.GetCampaignSeed(), 777);
	TestEqual(TEXT("Duplicate entry: stream count untouched"), Target.NumStreams(), 1);

	return true;
}

#endif
