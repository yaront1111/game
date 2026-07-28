#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Containers/Array.h"
#include "Serialization/MemoryWriter.h"
#include "SntSimClock.h"
#include "SntSimulationSubsystem.h"

namespace
{
double MakeExactPartitionDeltaSeconds(int32 Frame, int32 FrameCount)
{
	constexpr int64 UnitsPerSecond = int64{1} << 24;
	const int64 Begin = (UnitsPerSecond * Frame) / FrameCount;
	const int64 End = (UnitsPerSecond * (Frame + 1)) / FrameCount;
	return static_cast<double>(End - Begin) / static_cast<double>(UnitsPerSecond);
}

int64 AdvanceExactWindow(FSntSimClock& Clock, int32 Frames, int32 Multiplier, TArray<int64>& Steps)
{
	int64 TotalTicks = 0;
	for (int32 Frame = 0; Frame < Frames; ++Frame)
	{
		TotalTicks += USntSimulationSubsystem::AdvanceAndStep(
			Clock, MakeExactPartitionDeltaSeconds(Frame, Frames), false, Multiplier,
			[&Steps](int64 Tick) { Steps.Add(Tick); });
	}
	return TotalTicks;
}

TArray<uint8> SerializeClock(FSntSimClock Clock)
{
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	Writer << Clock;
	return Bytes;
}
}

// Pause + discrete speed levels on the fixed-step advance. AdvanceAndStep is the pure, world-free core
// of the clock advance (P2-2.1.2 + P2-2.1.3), so pause/speed behaviour is unit-testable without a
// GameInstance/world.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntClockPauseSpeedTest,
	"Sentinal.Simulation.ClockPauseSpeed.PauseAndScale",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntClockPauseSpeedTest::RunTest(const FString& Parameters)
{
	const FSntSimClockConfig Config; // default 100 ms quantum

	// (a) PAUSED -> zero step bodies AND a frozen tick count (DoD#1). 0.55s would advance 5 ticks at 1x,
	// but paused must run nothing and leave the tick count at 0.
	{
		FSntSimClock Clock(Config);
		TArray<int64> Steps;
		USntSimulationSubsystem::AdvanceAndStep(
			Clock, 0.0000006, /*bPaused*/ false, 1, [&Steps](int64 Tick) { Steps.Add(Tick); });
		const TArray<uint8> StateBeforePause = SerializeClock(Clock);
		const int64 Ticks = USntSimulationSubsystem::AdvanceAndStep(
			Clock, 0.55, /*bPaused*/ true, /*SpeedMultiplier*/ 1, [&Steps](int64 Tick) { Steps.Add(Tick); });
		TestEqual(TEXT("Paused advance returns 0 ticks"), Ticks, int64(0));
		TestEqual(TEXT("Paused advance runs the step body zero times"), Steps.Num(), 0);
		TestEqual(TEXT("Paused advance leaves the tick count frozen at 0"), Clock.GetCurrentTick(), int64(0));
		TestEqual(TEXT("Paused advance preserves the seeded whole-micro remainder"),
			Clock.GetSubTickRemainderMicros(), int64(1));
		TestTrue(TEXT("Paused advance preserves all serialized clock carry state"),
			SerializeClock(Clock) == StateBeforePause);
	}

	// (b) 2x advances EXACTLY twice the ticks of 1x for the SAME elapsed real time (DoD#4). Fresh clocks,
	// identical config + delta; only the speed multiplier differs.
	FSntSimClock ClockOneX(Config);
	FSntSimClock ClockTwoX(Config);
	TArray<int64> StepsOneX;
	TArray<int64> StepsTwoX;
	const int64 TicksOneX = USntSimulationSubsystem::AdvanceAndStep(
		ClockOneX, 0.55, /*bPaused*/ false, /*SpeedMultiplier*/ 1, [&StepsOneX](int64 Tick) { StepsOneX.Add(Tick); });
	const int64 TicksTwoX = USntSimulationSubsystem::AdvanceAndStep(
		ClockTwoX, 0.55, /*bPaused*/ false, /*SpeedMultiplier*/ 2, [&StepsTwoX](int64 Tick) { StepsTwoX.Add(Tick); });

	TestEqual(TEXT("1x over a 100ms quantum advances 5 whole ticks for 0.55s"), TicksOneX, int64(5));
	TestEqual(TEXT("2x advances EXACTLY twice the 1x ticks"), TicksTwoX, int64(2) * TicksOneX);
	TestEqual(TEXT("2x runs the step body exactly twice as many times"), StepsTwoX.Num(), 2 * StepsOneX.Num());
	TestEqual(TEXT("2x clock lands on exactly twice the 1x tick count"),
		ClockTwoX.GetCurrentTick(), int64(2) * ClockOneX.GetCurrentTick());

	// 2x step bodies run for the ascending tick run 1..10 (continuity + ordering preserved under scaling).
	bool bTwoXAscending = (StepsTwoX.Num() == 10);
	for (int32 Index = 0; Index < StepsTwoX.Num(); ++Index)
	{
		bTwoXAscending = bTwoXAscending && (StepsTwoX[Index] == static_cast<int64>(Index + 1));
	}
	TestTrue(TEXT("2x step bodies run for ticks 1..10 in ascending order"), bTwoXAscending);

	// (c) The quantum is INVARIANT across speeds (DoD#2) — speed scales the COUNT, never the quantum size.
	TestEqual(TEXT("1x clock quantum is unchanged (100ms)"), ClockOneX.GetTickQuantumMs(), 100);
	TestEqual(TEXT("2x clock quantum is unchanged (100ms)"), ClockTwoX.GetTickQuantumMs(), 100);

	// Speed level -> integer multiplier is the discrete enum set (not an arbitrary float multiplier).
	TestEqual(TEXT("Normal speed multiplier is 1"), USntSimulationSubsystem::SpeedMultiplier(ESntSimSpeed::Normal), 1);
	TestEqual(TEXT("Double speed multiplier is 2"), USntSimulationSubsystem::SpeedMultiplier(ESntSimSpeed::Double), 2);
	TestEqual(TEXT("Quadruple speed multiplier is 4"), USntSimulationSubsystem::SpeedMultiplier(ESntSimSpeed::Quadruple), 4);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntClockPartitionSpeedTest,
	"Sentinal.Simulation.ClockPauseSpeed.FramePartitionScale",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntClockPartitionSpeedTest::RunTest(const FString& Parameters)
{
	const FSntSimClockConfig Config;
	for (const int32 FrameCount : {1, 30, 60})
	{
		int64 TicksBySpeed[3] = {};
		const int32 Multipliers[] = {1, 2, 4};
		for (int32 SpeedIndex = 0; SpeedIndex < 3; ++SpeedIndex)
		{
			FSntSimClock Clock(Config);
			TArray<int64> Steps;
			const int32 Multiplier = Multipliers[SpeedIndex];
			TicksBySpeed[SpeedIndex] = AdvanceExactWindow(Clock, FrameCount, Multiplier, Steps);
			const int64 ExpectedTicks = int64(10) * Multiplier;
			TestEqual(*FString::Printf(TEXT("%d frames at %dx return exact ticks"), FrameCount, Multiplier),
				TicksBySpeed[SpeedIndex], ExpectedTicks);
			TestEqual(*FString::Printf(TEXT("%d frames at %dx update the clock"), FrameCount, Multiplier),
				Clock.GetCurrentTick(), ExpectedTicks);
			TestEqual(*FString::Printf(TEXT("%d frames at %dx run every step"), FrameCount, Multiplier),
				Steps.Num(), static_cast<int32>(ExpectedTicks));
			TestEqual(*FString::Printf(TEXT("%d frames at %dx carry zero micro remainder"), FrameCount, Multiplier),
				Clock.GetSubTickRemainderMicros(), int64(0));
			TestEqual(TEXT("Speed never changes the 100ms quantum"), Clock.GetTickQuantumMs(), 100);
			for (int32 Index = 0; Index < Steps.Num(); ++Index)
			{
				TestEqual(TEXT("Scaled steps remain ascending"), Steps[Index], static_cast<int64>(Index + 1));
			}
		}
		TestEqual(TEXT("2x is exactly twice 1x for this partition"), TicksBySpeed[1], int64(2) * TicksBySpeed[0]);
		TestEqual(TEXT("4x is exactly four times 1x for this partition"), TicksBySpeed[2], int64(4) * TicksBySpeed[0]);
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
