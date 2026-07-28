#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Containers/Array.h"
#include "SntSimClock.h"
#include "SntSimulationSubsystem.h"

// The subsystem's per-frame hook converts render delta into whole fixed steps and runs the step body
// once per accrued tick (catch-up). AdvanceAndStep is the pure, world-free core of that loop, so the
// fixed-step behaviour is unit-testable without a GameInstance/world.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntClockAdvanceHookTest,
	"Sentinal.Simulation.ClockAdvanceHook.CatchUp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntClockAdvanceHookTest::RunTest(const FString& Parameters)
{
	const FSntSimClockConfig Config; // default 100 ms quantum
	FSntSimClock Clock(Config);

	// (a) A single long delta covering K=5 quanta runs the step body EXACTLY 5 times, in tick order 1..5.
	TArray<int64> Steps;
	const int64 Ticks = USntSimulationSubsystem::AdvanceAndStep(
		Clock, 0.55, /*bPaused*/ false, /*SpeedMultiplier*/ 1, [&Steps](int64 Tick) { Steps.Add(Tick); });
	TestEqual(TEXT("0.55s over a 100ms quantum advances 5 whole ticks"), Ticks, int64(5));
	TestEqual(TEXT("Step body ran exactly 5 times"), Steps.Num(), 5);
	TestEqual(TEXT("Clock landed on tick 5"), Clock.GetCurrentTick(), int64(5));
	bool bAscending = (Steps.Num() == 5);
	for (int32 Index = 0; Index < Steps.Num(); ++Index)
	{
		bAscending = bAscending && (Steps[Index] == static_cast<int64>(Index + 1));
	}
	TestTrue(TEXT("Step body ran for ticks 1,2,3,4,5 in ascending order"), bAscending);

	// (b) Zero whole ticks accrued -> the step body runs ZERO times; the remainder carries (50ms+40ms=90ms<100ms).
	TArray<int64> NoSteps;
	const int64 ZeroTicks = USntSimulationSubsystem::AdvanceAndStep(
		Clock, 0.04, /*bPaused*/ false, /*SpeedMultiplier*/ 1, [&NoSteps](int64 Tick) { NoSteps.Add(Tick); });
	TestEqual(TEXT("0.04s accrues no whole tick"), ZeroTicks, int64(0));
	TestEqual(TEXT("Step body did not run"), NoSteps.Num(), 0);
	TestEqual(TEXT("Clock stays on tick 5"), Clock.GetCurrentTick(), int64(5));

	// (c) Cross-frame catch-up continuity: carried 90ms + 70ms = 160ms -> exactly 1 tick, numbered 6.
	TArray<int64> NextStep;
	const int64 OneTick = USntSimulationSubsystem::AdvanceAndStep(
		Clock, 0.07, /*bPaused*/ false, /*SpeedMultiplier*/ 1, [&NextStep](int64 Tick) { NextStep.Add(Tick); });
	TestEqual(TEXT("0.07s after the carry releases exactly 1 tick"), OneTick, int64(1));
	TestEqual(TEXT("Step body ran once"), NextStep.Num(), 1);
	TestEqual(TEXT("The released tick is numbered 6 (continues from 5)"),
		NextStep.IsValidIndex(0) ? NextStep[0] : static_cast<int64>(-1), int64(6));
	TestEqual(TEXT("Clock advanced to tick 6"), Clock.GetCurrentTick(), int64(6));

	return true;
}

#endif
