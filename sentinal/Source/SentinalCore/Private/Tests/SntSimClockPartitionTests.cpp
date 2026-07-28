#if WITH_DEV_AUTOMATION_TESTS

#include "Containers/Array.h"
#include "Misc/AutomationTest.h"
#include "Serialization/MemoryWriter.h"
#include "SntSimClock.h"

namespace
{
double MakeExactPartitionDeltaSeconds(int32 Frame, int32 FrameCount)
{
	// FTSTicker supplies float deltas. These exactly representable 2^-24 slices telescope to 1.0.
	constexpr int64 UnitsPerSecond = int64{1} << 24;
	const int64 Begin = (UnitsPerSecond * Frame) / FrameCount;
	const int64 End = (UnitsPerSecond * (Frame + 1)) / FrameCount;
	return static_cast<double>(End - Begin) / static_cast<double>(UnitsPerSecond);
}

int64 AdvanceExactOneSecond(FSntSimClock& Clock, int32 FrameCount)
{
	int64 TotalTicks = 0;
	for (int32 Frame = 0; Frame < FrameCount; ++Frame)
	{
		TotalTicks += FSntSimClockDriver::Advance(Clock, MakeExactPartitionDeltaSeconds(Frame, FrameCount));
	}
	return TotalTicks;
}

bool SerializeClock(FSntSimClock Clock, TArray<uint8>& OutBytes)
{
	FMemoryWriter Writer(OutBytes);
	Writer << Clock;
	return !Writer.IsError();
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntSimClockPartitionTest,
	"Sentinal.Core.SimClock.DriverPartitionBoundary",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntSimClockPartitionTest::RunTest(const FString& Parameters)
{
	const FSntSimClockConfig Config;
	FSntSimClock OneFrame(Config);
	FSntSimClock ThirtyFrames(Config);
	FSntSimClock SixtyFrames(Config);
	TestEqual(TEXT("One frame releases 10 ticks"), AdvanceExactOneSecond(OneFrame, 1), int64(10));
	TestEqual(TEXT("30 partitions release 10 ticks"), AdvanceExactOneSecond(ThirtyFrames, 30), int64(10));
	TestEqual(TEXT("60 partitions release 10 ticks"), AdvanceExactOneSecond(SixtyFrames, 60), int64(10));
	TestEqual(TEXT("One-frame clock reaches tick 10"), OneFrame.GetCurrentTick(), int64(10));
	TestEqual(TEXT("30-frame clock reaches tick 10"), ThirtyFrames.GetCurrentTick(), int64(10));
	TestEqual(TEXT("60-frame clock reaches tick 10"), SixtyFrames.GetCurrentTick(), int64(10));
	TestEqual(TEXT("One-frame remainder is zero"), OneFrame.GetSubTickRemainderMicros(), int64(0));
	TestEqual(TEXT("30-frame remainder is zero"), ThirtyFrames.GetSubTickRemainderMicros(), int64(0));
	TestEqual(TEXT("60-frame remainder is zero"), SixtyFrames.GetSubTickRemainderMicros(), int64(0));

	TArray<uint8> OneFrameBytes;
	TArray<uint8> ThirtyFrameBytes;
	TArray<uint8> SixtyFrameBytes;
	TestTrue(TEXT("One-frame snapshot serializes"), SerializeClock(OneFrame, OneFrameBytes));
	TestTrue(TEXT("30-frame snapshot serializes"), SerializeClock(ThirtyFrames, ThirtyFrameBytes));
	TestTrue(TEXT("60-frame snapshot serializes"), SerializeClock(SixtyFrames, SixtyFrameBytes));
	TestTrue(TEXT("30-frame carried state equals one frame"), ThirtyFrameBytes == OneFrameBytes);
	TestTrue(TEXT("60-frame carried state equals one frame"), SixtyFrameBytes == OneFrameBytes);

	for (const int32 FrameCount : {30, 60})
	{
		FSntSimClock EqualFrames(Config);
		int64 TotalTicks = 0;
		for (int32 Frame = 0; Frame < FrameCount; ++Frame)
		{
			TotalTicks += FSntSimClockDriver::Advance(EqualFrames, 1.0 / static_cast<double>(FrameCount));
		}
		TestEqual(*FString::Printf(TEXT("%d nominal equal frames release 10 ticks"), FrameCount),
			TotalTicks, int64(10));
		TestEqual(*FString::Printf(TEXT("%d nominal equal frames carry zero micro remainder"), FrameCount),
			EqualFrames.GetSubTickRemainderMicros(), int64(0));
	}
	return true;
}

#endif
