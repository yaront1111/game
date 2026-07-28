// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntSimClock.h"

#include "CoreGlobals.h"
#include "Math/NumericLimits.h"
#include "Math/UnrealMathUtility.h"
#include "Misc/ConfigCacheIni.h"
#include "Serialization/Archive.h"
#include "SntSnapshot.h"

namespace
{
bool IsConvertibleDeltaSeconds(double DeltaSeconds)
{
	// Leave ample headroom for the clock's existing remainder before integer accumulation. This also
	// rejects huge-but-finite inputs that would otherwise overflow a double-to-int64 conversion.
	constexpr int64 MaxMicrosPerAdvance = MAX_int64 / 2;
	constexpr double MicrosPerSecond = 1000000.0;
	return DeltaSeconds > 0.0
		&& FMath::IsFinite(DeltaSeconds)
		&& DeltaSeconds <= static_cast<double>(MaxMicrosPerAdvance) / MicrosPerSecond;
}
}

FSntSimClockConfig FSntSimClockConfig::FromGameIni()
{
	FSntSimClockConfig Config;
	if (GConfig != nullptr)
	{
		int32 ConfiguredQuantumMs = Config.TickQuantumMs;
		if (GConfig->GetInt(TEXT("SimClock"), TEXT("TickQuantumMs"), ConfiguredQuantumMs, GGameIni)
			&& ConfiguredQuantumMs > 0)
		{
			Config.TickQuantumMs = ConfiguredQuantumMs;
		}
	}
	return Config;
}

int64 FSntSimClock::AccumulateWholeTicks(int64& InOutRemainderUnits, int64 ElapsedUnits, int64 UnitsPerTick)
{
	// No valid quantum -> no advancement, remainder untouched (guards against div-by-zero).
	if (UnitsPerTick <= 0)
	{
		return 0;
	}
	// Time never runs backward through the accumulator.
	if (ElapsedUnits < 0)
	{
		ElapsedUnits = 0;
	}

	InOutRemainderUnits += ElapsedUnits;
	const int64 WholeTicks = InOutRemainderUnits / UnitsPerTick; // floor for non-negative operands
	InOutRemainderUnits -= WholeTicks * UnitsPerTick;            // carry the sub-tick remainder forward
	return WholeTicks;
}

int64 FSntSimClock::AdvanceByMicros(int64 ElapsedMicros)
{
	const int64 MicrosPerTick = static_cast<int64>(TickQuantumMs) * 1000;
	const int64 WholeTicks = AccumulateWholeTicks(RemainderMicros, ElapsedMicros, MicrosPerTick);
	CurrentTick += WholeTicks;
	return WholeTicks;
}

int64 FSntSimClock::ConvertDeltaSecondsToMicros(double DeltaSeconds)
{
	// Keep sub-microsecond state in binary fixed point. 2^52 units per microsecond preserves the full
	// fractional precision of practical double/FTSTicker deltas without a float accumulator.
	constexpr int64 UnitsPerMicro = int64{1} << 52;
	constexpr int64 HalfMicro = UnitsPerMicro / 2;
	const double ExactMicros = DeltaSeconds * 1000000.0;
	const double WholeMicrosAsDouble = FMath::FloorToDouble(ExactMicros);
	int64 WholeMicros = static_cast<int64>(WholeMicrosAsDouble);
	int64 FractionUnits = static_cast<int64>(FMath::RoundToDouble(
		(ExactMicros - WholeMicrosAsDouble) * static_cast<double>(UnitsPerMicro)));

	// A fraction rounded exactly onto the next microsecond is normalized before adding prior residue.
	if (FractionUnits == UnitsPerMicro)
	{
		++WholeMicros;
		FractionUnits = 0;
	}

	const int64 TotalFractionUnits = ConversionRemainderSubMicros + FractionUnits;
	if (TotalFractionUnits >= HalfMicro)
	{
		++WholeMicros;
		ConversionRemainderSubMicros = TotalFractionUnits - UnitsPerMicro;
	}
	else
	{
		ConversionRemainderSubMicros = TotalFractionUnits;
	}
	return WholeMicros;
}

int64 FSntSimClock::AdvanceByMicrosScaled(int64 ElapsedMicros, int32 SpeedMultiplier)
{
	// Release whole ticks at the REAL-TIME rate first (carries the sub-tick remainder exactly as the 1x
	// path does), so pacing is identical across speeds and chunking-invariant.
	const int64 MicrosPerTick = static_cast<int64>(TickQuantumMs) * 1000;
	const int64 BaseTicks = AccumulateWholeTicks(RemainderMicros, ElapsedMicros, MicrosPerTick);

	// Then ACCELERATE by running SpeedMultiplier (>= 1, guarded) sim ticks per released real tick. The
	// quantum is never resized — only the COUNT scales — so e.g. 2x advances EXACTLY twice the 1x ticks
	// for any delta. Integer multiply keeps it deterministic.
	const int64 EffectiveTicks = BaseTicks * static_cast<int64>(FMath::Max(1, SpeedMultiplier));
	CurrentTick += EffectiveTicks;
	return EffectiveTicks;
}

int64 FSntSimClock::AdvanceByWholeTicks(int64 NumTicks)
{
	if (NumTicks <= 0)
	{
		return 0;
	}

	const int64 TicksToApply = CurrentTick > 0
		? FMath::Min(NumTicks, MAX_int64 - CurrentTick)
		: NumTicks;
	CurrentTick += TicksToApply;
	return TicksToApply;
}

void FSntSimClock::SerializeSnapshot(FArchive& Ar)
{
	uint8 Version = 0;
	if (!FSntSnapshotHeader::SerializeVersionTag(
			Ar, SnapshotName(), SnapshotVersion, MinSupportedSnapshotVersion, Version))
	{
		return;
	}

	Ar << CurrentTick;
	Ar << RemainderMicros;
	Ar << TickQuantumMs;
	if (Version >= 2)
	{
		Ar << ConversionRemainderSubMicros;
	}
	else if (Ar.IsLoading())
	{
		ConversionRemainderSubMicros = 0;
	}
}

int64 FSntSimClockDriver::Advance(FSntSimClock& Clock, double DeltaSeconds)
{
	// Ignore non-advancing or non-finite deltas (pause / first frame / clock skew, or a corrupt timer
	// feeding NaN/Inf). NaN fails the > 0 test; Inf is screened here so the micros conversion below can
	// never overflow int64.
	if (!IsConvertibleDeltaSeconds(DeltaSeconds))
	{
		return 0;
	}

	// Shared cumulative integer conversion prevents independent per-frame rounding bias.
	const int64 ElapsedMicros = Clock.ConvertDeltaSecondsToMicros(DeltaSeconds);
	return Clock.AdvanceByMicros(ElapsedMicros);
}

int64 FSntSimClockDriver::AdvanceScaled(FSntSimClock& Clock, double DeltaSeconds, int32 SpeedMultiplier)
{
	// Same render->sim guard + integer-microsecond conversion as Advance; the speed multiplier scales
	// the COUNT of released fixed ticks (in AdvanceByMicrosScaled), never the quantum (PRD §27.7).
	if (!IsConvertibleDeltaSeconds(DeltaSeconds))
	{
		return 0;
	}

	const int64 ElapsedMicros = Clock.ConvertDeltaSecondsToMicros(DeltaSeconds);
	return Clock.AdvanceByMicrosScaled(ElapsedMicros, SpeedMultiplier);
}

int64 FSntSimClockDriver::StepWholeTicks(FSntSimClock& Clock, int64 NumTicks)
{
	return Clock.AdvanceByWholeTicks(NumTicks);
}
