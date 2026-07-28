#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Containers/Array.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "SntSimClock.h"

#include <limits>

namespace
{
TArray<uint8> SerializeClock(FSntSimClock Clock)
{
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	Writer << Clock;
	return Bytes;
}
}

// The pure integer accumulator is the determinism core: the SAME total elapsed must release the SAME
// whole-tick count and carry the SAME remainder regardless of how the elapsed time is chunked. (A float
// accumulator fails this at boundaries — ADR-0002 — which is why the accumulator is integer-only.)
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntSimClockAccumulatorTest,
	"Sentinal.Core.SimClock.AccumulatorChunkingInvariance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntSimClockAccumulatorTest::RunTest(const FString& Parameters)
{
	const int64 UnitsPerTick = 100000; // 100 ms expressed in microseconds

	// One large chunk: 1,050,000 us -> 10 whole ticks, 50,000 us carried.
	{
		int64 Remainder = 0;
		const int64 Ticks = FSntSimClock::AccumulateWholeTicks(Remainder, 1050000, UnitsPerTick);
		TestEqual(TEXT("Single chunk releases 10 whole ticks"), Ticks, int64(10));
		TestEqual(TEXT("Single chunk carries a 50000 us remainder"), Remainder, int64(50000));
	}

	// The same total fed as 1,050,000 size-1 chunks -> identical ticks AND remainder.
	{
		int64 Remainder = 0;
		int64 TotalTicks = 0;
		for (int32 Index = 0; Index < 1050000; ++Index)
		{
			TotalTicks += FSntSimClock::AccumulateWholeTicks(Remainder, 1, UnitsPerTick);
		}
		TestEqual(TEXT("Size-1 chunks release the same 10 ticks"), TotalTicks, int64(10));
		TestEqual(TEXT("Size-1 chunks carry the same 50000 us remainder"), Remainder, int64(50000));
	}

	// The same total fed as uneven chunks (7+99993+250000+1+699999 = 1,050,000) -> identical result.
	{
		int64 Remainder = 0;
		int64 TotalTicks = 0;
		TotalTicks += FSntSimClock::AccumulateWholeTicks(Remainder, 7, UnitsPerTick);
		TotalTicks += FSntSimClock::AccumulateWholeTicks(Remainder, 99993, UnitsPerTick);
		TotalTicks += FSntSimClock::AccumulateWholeTicks(Remainder, 250000, UnitsPerTick);
		TotalTicks += FSntSimClock::AccumulateWholeTicks(Remainder, 1, UnitsPerTick);
		TotalTicks += FSntSimClock::AccumulateWholeTicks(Remainder, 699999, UnitsPerTick);
		TestEqual(TEXT("Uneven chunks release the same 10 ticks"), TotalTicks, int64(10));
		TestEqual(TEXT("Uneven chunks carry the same 50000 us remainder"), Remainder, int64(50000));
	}

	// Guard: a non-positive quantum releases no ticks and leaves the remainder untouched (no div-by-zero).
	{
		int64 Remainder = 12345;
		const int64 ZeroQuantumTicks = FSntSimClock::AccumulateWholeTicks(Remainder, 999999, 0);
		TestEqual(TEXT("Zero quantum releases no ticks"), ZeroQuantumTicks, int64(0));
		TestEqual(TEXT("Zero quantum leaves the remainder untouched"), Remainder, int64(12345));

		int64 NegRemainder = 555;
		const int64 NegQuantumTicks = FSntSimClock::AccumulateWholeTicks(NegRemainder, 999999, -100);
		TestEqual(TEXT("Negative quantum releases no ticks"), NegQuantumTicks, int64(0));
		TestEqual(TEXT("Negative quantum leaves the remainder untouched"), NegRemainder, int64(555));
	}

	// Guard: negative elapsed is treated as zero (time never runs backward through the accumulator).
	{
		int64 Remainder = 40000;
		const int64 Ticks = FSntSimClock::AccumulateWholeTicks(Remainder, -1000000, UnitsPerTick);
		TestEqual(TEXT("Negative elapsed releases no ticks"), Ticks, int64(0));
		TestEqual(TEXT("Negative elapsed leaves the remainder unchanged"), Remainder, int64(40000));
	}

	return true;
}

// The driver is the render->sim bridge: it converts a float DeltaSeconds into whole ticks via the
// integer accumulator. The same total render time chunked across many frames must land on the same tick.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntSimClockDriverTest,
	"Sentinal.Core.SimClock.DriverFixedStep",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntSimClockDriverTest::RunTest(const FString& Parameters)
{
	FSntSimClockConfig Config;
	Config.TickQuantumMs = 100;

	// Construct-from-config: the configured quantum is adopted and the clock starts at zero.
	FSntSimClock Clock(Config);
	TestEqual(TEXT("Clock adopts the configured quantum"), Clock.GetTickQuantumMs(), 100);
	TestEqual(TEXT("Clock starts at tick 0"), Clock.GetCurrentTick(), int64(0));
	TestEqual(TEXT("Clock starts at 0 ms elapsed"), Clock.GetElapsedMs(), int64(0));
	TestEqual(TEXT("Clock starts with 0 us remainder"), Clock.GetSubTickRemainderMicros(), int64(0));

	// Single chunk: 0.95 s of render time -> 9 whole ticks (mid-tick; 1.0 s would be the 10-tick boundary,
	// chosen so float rounding can never flip the result).
	FSntSimClock SingleChunk(Config);
	const int64 SingleTicks = FSntSimClockDriver::Advance(SingleChunk, 0.95);
	TestEqual(TEXT("0.95 s advances 9 whole ticks in one chunk"), SingleTicks, int64(9));
	TestEqual(TEXT("0.95 s leaves the clock on tick 9"), SingleChunk.GetCurrentTick(), int64(9));
	TestEqual(TEXT("Tick 9 at a 100 ms quantum is 900 ms elapsed"), SingleChunk.GetElapsedMs(), int64(900));

	// The same 0.95 s fed as 60 equal sub-chunks lands on the identical tick 9 (frame-rate independence).
	FSntSimClock ManyChunks(Config);
	int64 ManyTotalTicks = 0;
	for (int32 Frame = 0; Frame < 60; ++Frame)
	{
		ManyTotalTicks += FSntSimClockDriver::Advance(ManyChunks, 0.95 / 60.0);
	}
	TestEqual(TEXT("0.95 s in 60 sub-chunks advances the same 9 ticks"), ManyTotalTicks, int64(9));
	TestEqual(TEXT("60-sub-chunk clock also lands on tick 9"), ManyChunks.GetCurrentTick(), int64(9));

	// Non-positive delta (pause / first frame / clock skew) advances nothing.
	FSntSimClock Paused(Config);
	TestEqual(TEXT("Zero delta advances no ticks"), FSntSimClockDriver::Advance(Paused, 0.0), int64(0));
	TestEqual(TEXT("Negative delta advances no ticks"), FSntSimClockDriver::Advance(Paused, -1.0), int64(0));
	TestEqual(TEXT("Paused clock stays at tick 0"), Paused.GetCurrentTick(), int64(0));

	// A corrupt timer (NaN / +Inf delta) must not advance the clock or overflow the accumulator.
	TestEqual(TEXT("NaN delta advances no ticks"),
		FSntSimClockDriver::Advance(Paused, std::numeric_limits<double>::quiet_NaN()), int64(0));
	TestEqual(TEXT("Infinite delta advances no ticks"),
		FSntSimClockDriver::Advance(Paused, std::numeric_limits<double>::infinity()), int64(0));
	TestEqual(TEXT("Huge finite delta advances no ticks"),
		FSntSimClockDriver::Advance(Paused, std::numeric_limits<double>::max()), int64(0));
	TestEqual(TEXT("Clock stays at tick 0 after corrupt deltas"), Paused.GetCurrentTick(), int64(0));

	return true;
}

// Deliberate single-stepping advances exact whole ticks without consuming or resetting real-time pacing
// residue. The driver remains the only public mutation bridge for the clock.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntSimClockStepWholeTicksTest,
	"Sentinal.Core.SimClock.StepWholeTicks",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntSimClockStepWholeTicksTest::RunTest(const FString& Parameters)
{
	FSntSimClock Clock;
	TestEqual(TEXT("Five requested whole ticks are applied"),
		FSntSimClockDriver::StepWholeTicks(Clock, 5), int64(5));
	TestEqual(TEXT("Clock advances by exactly five ticks"), Clock.GetCurrentTick(), int64(5));

	TestEqual(TEXT("Zero requested ticks is a no-op"),
		FSntSimClockDriver::StepWholeTicks(Clock, 0), int64(0));
	TestEqual(TEXT("Negative requested ticks is a no-op"),
		FSntSimClockDriver::StepWholeTicks(Clock, -3), int64(0));
	TestEqual(TEXT("Rejected requests leave the tick unchanged"), Clock.GetCurrentTick(), int64(5));

	FSntSimClock ClockWithResidue;
	FSntSimClockDriver::Advance(ClockWithResidue, 0.025);
	const int64 RemainderBeforeStep = ClockWithResidue.GetSubTickRemainderMicros();
	const int64 TickBeforeStep = ClockWithResidue.GetCurrentTick();
	TestTrue(TEXT("Fixture has a non-zero real-time pacing remainder"), RemainderBeforeStep > 0);

	TestEqual(TEXT("Three whole ticks are applied with residue present"),
		FSntSimClockDriver::StepWholeTicks(ClockWithResidue, 3), int64(3));
	TestEqual(TEXT("Single-step adds exactly three ticks"),
		ClockWithResidue.GetCurrentTick(), TickBeforeStep + 3);
	TestEqual(TEXT("Single-step leaves real-time pacing residue byte-identical"),
		ClockWithResidue.GetSubTickRemainderMicros(), RemainderBeforeStep);

	TArray<uint8> NearLimitBytes;
	FMemoryWriter NearLimitWriter(NearLimitBytes);
	uint8 Version = FSntSimClock::ClockArchiveVersion;
	int64 NearLimitTick = std::numeric_limits<int64>::max() - 2;
	int64 RemainderMicros = 17;
	int32 QuantumMs = FSntSimClockConfig::DefaultTickQuantumMs;
	int64 ConversionRemainderSubMicros = 23;
	NearLimitWriter << Version << NearLimitTick << RemainderMicros << QuantumMs << ConversionRemainderSubMicros;

	FSntSimClock NearLimitClock;
	FMemoryReader NearLimitReader(NearLimitBytes);
	NearLimitReader << NearLimitClock;
	TestFalse(TEXT("Near-limit fixture deserializes"), NearLimitReader.IsError());
	TestEqual(TEXT("Overflowing request applies only the remaining tick capacity"),
		FSntSimClockDriver::StepWholeTicks(NearLimitClock, 5), int64(2));
	TestEqual(TEXT("Whole-tick stepping clamps at int64 max"),
		NearLimitClock.GetCurrentTick(), std::numeric_limits<int64>::max());
	TestEqual(TEXT("Overflow clamp also preserves the pacing remainder"),
		NearLimitClock.GetSubTickRemainderMicros(), RemainderMicros);

	return true;
}

// The clock is born with a versioned snapshot contract (Phase-2 rail). Round-trip must restore the full
// state — including the quantum, proven by loading into a clock whose default quantum differs.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntSimClockSerializeTest,
	"Sentinal.Core.SimClock.Serialize",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntSimClockSerializeTest::RunTest(const FString& Parameters)
{
	FSntSimClockConfig Config;
	Config.TickQuantumMs = 50; // non-default (default is 100) so a restored 50 proves the quantum was loaded

	FSntSimClock Original(Config);
	FSntSimClockDriver::Advance(Original, 0.475); // 475000 us / 50000 = 9 ticks, 25000 us remainder
	TestEqual(TEXT("Pre-save tick"), Original.GetCurrentTick(), int64(9));
	TestEqual(TEXT("Pre-save remainder us"), Original.GetSubTickRemainderMicros(), int64(25000));

	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	Writer << Original;
	TestFalse(TEXT("Serialization did not error"), Writer.IsError());
	TestTrue(TEXT("Serialized clock produced bytes"), Bytes.Num() > 0);
	TestEqual(TEXT("Serialized stream leads with the version tag"),
		static_cast<int32>(Bytes[0]),
		static_cast<int32>(FSntSimClock::ClockArchiveVersion));

	FSntSimClock Restored; // default quantum 100
	TestEqual(TEXT("Fresh clock defaults to 100 ms before load"), Restored.GetTickQuantumMs(), 100);

	FMemoryReader Reader(Bytes);
	Reader << Restored;
	TestFalse(TEXT("Deserialization did not error"), Reader.IsError());
	TestEqual(TEXT("Restored quantum came from the stream (50), not the default"), Restored.GetTickQuantumMs(), 50);
	TestEqual(TEXT("Restored tick matches"), Restored.GetCurrentTick(), int64(9));
	TestEqual(TEXT("Restored remainder matches"), Restored.GetSubTickRemainderMicros(), int64(25000));
	TestEqual(TEXT("Restored elapsed ms matches (9 * 50)"), Restored.GetElapsedMs(), int64(450));

	// The sub-microsecond conversion residue affects later releases and is therefore snapshot state.
	// Two 0.6 us deltas cumulatively round to 1 us, not 2 independently rounded microseconds.
	FSntSimClock Fractional(Config);
	FSntSimClockDriver::Advance(Fractional, 0.0000006);
	TArray<uint8> FractionalBytes = SerializeClock(Fractional);
	FSntSimClock FractionalRestored(Config);
	FMemoryReader FractionalReader(FractionalBytes);
	FractionalReader << FractionalRestored;
	FSntSimClockDriver::Advance(Fractional, 0.0000006);
	FSntSimClockDriver::Advance(FractionalRestored, 0.0000006);
	TestEqual(TEXT("Cumulative sub-micro deltas release one carried microsecond"),
		Fractional.GetSubTickRemainderMicros(), int64(1));
	TestTrue(TEXT("Save/load preserves conversion residue for identical continuation"),
		SerializeClock(FractionalRestored) == SerializeClock(Fractional));

	// Version 1 snapshots predate conversion residue and migrate with a zero residue.
	TArray<uint8> LegacyBytes;
	FMemoryWriter LegacyWriter(LegacyBytes);
	uint8 LegacyVersion = 1;
	int64 LegacyTick = 3;
	int64 LegacyRemainder = 7;
	int32 LegacyQuantum = 50;
	LegacyWriter << LegacyVersion << LegacyTick << LegacyRemainder << LegacyQuantum;
	FSntSimClock LegacyRestored;
	FMemoryReader LegacyReader(LegacyBytes);
	LegacyReader << LegacyRestored;
	TestFalse(TEXT("Version 1 snapshot migration did not error"), LegacyReader.IsError());
	TestEqual(TEXT("Version 1 snapshot restores its tick"), LegacyRestored.GetCurrentTick(), LegacyTick);
	TestEqual(TEXT("Version 1 snapshot restores its remainder"),
		LegacyRestored.GetSubTickRemainderMicros(), LegacyRemainder);

	return true;
}

// The config struct carries the quantum; FromGameIni reads it from DefaultGame.ini with the documented
// default as a safe fallback.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntSimClockConfigTest,
	"Sentinal.Core.SimClock.Config",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntSimClockConfigTest::RunTest(const FString& Parameters)
{
	const FSntSimClockConfig Default;
	TestEqual(TEXT("Default quantum is the documented constant"),
		Default.TickQuantumMs, FSntSimClockConfig::DefaultTickQuantumMs);
	TestTrue(TEXT("Default quantum is positive"), Default.TickQuantumMs > 0);

	// Ini-sourced quantum is always sane (the configured value, or the default fallback) — never <= 0.
	const FSntSimClockConfig FromIni = FSntSimClockConfig::FromGameIni();
	TestTrue(TEXT("Ini-sourced quantum is positive"), FromIni.TickQuantumMs > 0);

	return true;
}

#endif
