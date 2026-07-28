// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreTypes.h"

/**
 * Configuration for the authoritative fixed-step clock. The tick quantum is CONFIGURATION
 * (DefaultGame.ini [SimClock] TickQuantumMs), never a hardcoded gameplay constant in logic
 * (PRD §27.7, ADR-0002). FromGameIni() reads it via GConfig; DefaultTickQuantumMs is the single
 * documented fallback used only when the ini key is absent or invalid.
 */
struct SENTINALCORE_API FSntSimClockConfig
{
	// ADR-0002 base quantum (~100 ms of sim time). The ONLY place this literal lives; clock logic
	// reads TickQuantumMs, never an inline 100.
	static constexpr int32 DefaultTickQuantumMs = 100;

	// Fixed-step quantum in milliseconds (must be > 0). Defaults to DefaultTickQuantumMs.
	int32 TickQuantumMs = DefaultTickQuantumMs;

	// Reads [SimClock]/TickQuantumMs from the game ini (GGameIni) via GConfig, falling back to the
	// default when GConfig is unavailable or the key is absent / non-positive.
	static FSntSimClockConfig FromGameIni();
};

/**
 * Authoritative fixed-step simulation clock (ADR-0002, PRD §27.7). A plain serializable struct — NO
 * UObject-per-clock — holding a signed int64 tick count that advances on a fixed quantum. Authoritative
 * time NEVER derives from render DeltaSeconds directly: FSntSimClockDriver is the only bridge, and it
 * converts a render delta into WHOLE ticks via INTEGER conversion + tick remainders. The conversion
 * remainder retains deterministic binary sub-microsecond units before the integer-microsecond tick
 * accumulator runs, so rounding is applied to the cumulative real-time window rather than to every
 * render frame independently. (A float accumulator is rejected by ADR-0002.)
 *
 * The clock exposes only READ accessors publicly; the tick count advances exclusively through the
 * driver — AdvanceByMicros is private and FSntSimClockDriver is its sole friend, so no UI/Blueprint
 * path can poke authoritative time.
 */
struct SENTINALCORE_API FSntSimClock
{
	// Bumped only when Serialize's byte layout changes; leads the serialized stream so older/newer
	// formats stay distinguishable. This is the versioned serialization-contract shared with
	// FSntEntityIdAllocator (a Phase-2 rail: every snapshot-able type is born with it).
	static constexpr uint8 ClockArchiveVersion = 2;

	FSntSimClock() = default;

	// Initializes the clock at tick 0 with the quantum from config (guarded to stay > 0).
	explicit FSntSimClock(const FSntSimClockConfig& Config)
		: TickQuantumMs(Config.TickQuantumMs > 0 ? Config.TickQuantumMs : FSntSimClockConfig::DefaultTickQuantumMs)
	{
	}

	// --- Read-only accessors (the only public view of clock state, besides Serialize) ---

	// Current authoritative tick (signed per ADR-0002; advances only via the driver).
	int64 GetCurrentTick() const { return CurrentTick; }

	// Fixed-step quantum in milliseconds (from config).
	int32 GetTickQuantumMs() const { return TickQuantumMs; }

	// Elapsed authoritative sim time in ms = whole ticks * quantum (excludes the sub-tick remainder).
	int64 GetElapsedMs() const { return CurrentTick * static_cast<int64>(TickQuantumMs); }

	// Sub-tick remainder carried by the accumulator, in microseconds, kept in [0, quantum*1000).
	int64 GetSubTickRemainderMicros() const { return RemainderMicros; }

	/**
	 * Pure, world-free accumulator core: add ElapsedUnits to InOutRemainderUnits and return the whole
	 * ticks released (flooring), leaving the carried remainder in InOutRemainderUnits. Integer-only, so
	 * feeding the same total in N chunks vs 1 chunk yields the IDENTICAL tick count AND remainder
	 * (integer addition + floor-division compose exactly). Guards: UnitsPerTick <= 0 returns 0 and
	 * leaves the remainder untouched (no div-by-zero); a negative ElapsedUnits is treated as 0 (time
	 * never runs backward through the accumulator).
	 */
	static int64 AccumulateWholeTicks(int64& InOutRemainderUnits, int64 ElapsedUnits, int64 UnitsPerTick);

	// Round-trips clock state behind a 1-byte version tag (the same operator saves and loads — the
	// FArchive direction is picked by FArchive::IsLoading()). Mirrors FSntEntityIdAllocator.
	void Serialize(FArchive& Ar);

	friend FArchive& operator<<(FArchive& Ar, FSntSimClock& Clock)
	{
		Clock.Serialize(Ar);
		return Ar;
	}

private:
	// Converts one valid render delta to cumulative-rounded integer microseconds while preserving the
	// signed binary sub-microsecond residue on the clock. Driver-only; invalid deltas never call it.
	int64 ConvertDeltaSecondsToMicros(double DeltaSeconds);

	// Advances the clock by an integer microsecond span via the accumulator; returns whole ticks
	// advanced. Driver-only (NOT a public mutable handle) so authoritative time cannot be poked from UI.
	int64 AdvanceByMicros(int64 ElapsedMicros);

	// Like AdvanceByMicros, but multiplies the RELEASED whole ticks by SpeedMultiplier (>= 1, guarded)
	// before advancing CurrentTick: sim time accelerates by running more fixed ticks per real window —
	// the quantum is NEVER resized (ADR-0002 / PRD §27.7). Driver-only. The remainder still accrues at
	// the real-time rate (from ElapsedMicros), so pacing stays frame-rate independent across speeds.
	int64 AdvanceByMicrosScaled(int64 ElapsedMicros, int32 SpeedMultiplier);

	// Advances by deliberately injected whole ticks. Because each requested tick is exactly one quantum,
	// this path intentionally leaves both real-time pacing remainders untouched. Driver-only.
	int64 AdvanceByWholeTicks(int64 NumTicks);

	friend struct FSntSimClockDriver;

	// Whole authoritative ticks elapsed. Signed per ADR-0002.
	int64 CurrentTick = 0;

	// Sub-tick accumulator remainder in microseconds, kept in [0, quantum*1000).
	int64 RemainderMicros = 0;

	// Render->microsecond conversion residue in fixed binary units (2^-52 microseconds), kept in
	// [-2^51, 2^51). Integer state avoids a float accumulator and is serialized because it affects when
	// a later whole microsecond is released.
	int64 ConversionRemainderSubMicros = 0;

	// Fixed-step quantum in milliseconds (from config; constant for a campaign per ADR-0002).
	int32 TickQuantumMs = FSntSimClockConfig::DefaultTickQuantumMs;
};

/**
 * The ONLY mutation bridge to the authoritative clock. Advance/AdvanceScaled convert render time into
 * whole ticks via the clock's integer accumulators. StepWholeTicks is the deterministic developer
 * single-step entry point and never consumes render-time pacing residue.
 */
struct SENTINALCORE_API FSntSimClockDriver
{
	// Advances Clock by DeltaSeconds of render time, returning the whole ticks advanced this call.
	// DeltaSeconds <= 0 (paused / first frame / clock skew) advances nothing.
	static int64 Advance(FSntSimClock& Clock, double DeltaSeconds);

	// Speed-scaled advance: like Advance, but the whole ticks released for this DeltaSeconds are
	// multiplied by SpeedMultiplier (>= 1) so the sim runs that many times more fixed ticks per real
	// window. The quantum is invariant across speeds (PRD §27.7) — only the COUNT scales. DeltaSeconds
	// <= 0 or non-finite advances nothing.
	static int64 AdvanceScaled(FSntSimClock& Clock, double DeltaSeconds, int32 SpeedMultiplier);

	// Deterministic developer single-step: applies exact whole ticks without disturbing either carried
	// real-time remainder. Non-positive requests are no-ops; overflow is clamped.
	static int64 StepWholeTicks(FSntSimClock& Clock, int64 NumTicks);
};
