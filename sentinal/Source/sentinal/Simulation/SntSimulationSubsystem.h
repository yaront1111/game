// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "SntBuildingRegistry.h"
#include "SntEntityIdAllocator.h"
#include "SntSimClock.h"
#include "SntVehicleRegistry.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SntSimulationSubsystem.generated.h"

/**
 * Passkey granting access to the subsystem's internal record-update seam.
 *
 * The constructor is private; only the future Phase-2 command dispatcher and the seam's
 * automation test can mint one. The status mutators that take this token are therefore
 * reachable by privileged callers but are NOT a public gameplay/UI/Blueprint mutator.
 */
struct FSntSimulationWriteAccess
{
private:
	FSntSimulationWriteAccess() = default;
	friend class USntCommandDispatcher;             // Phase-2 privileged caller (forward-declared; does not exist yet)
	friend struct FSntSimulationWriteAccessTestKey; // seam round-trip automation test
};

/**
 * Discrete simulation speed levels. Acceleration runs MORE fixed ticks per real-time window — the tick
 * quantum is invariant (PRD §27.7); the multiplier scales the COUNT, never the quantum. A discrete enum
 * (not an arbitrary float multiplier) per the task rail; forward-usable by the P2-2.1.4 HUD binding.
 */
UENUM(BlueprintType)
enum class ESntSimSpeed : uint8
{
	Normal,    // 1x
	Double,    // 2x
	Quadruple  // 4x
};

/**
 * GameInstance-scoped owner of the authoritative Phase-1 simulation seed.
 *
 * The subsystem owns plain C++ registries (buildings + vehicles) that survive world
 * transitions, plus a single central FSntEntityId allocator both registries draw
 * from, so building and vehicle ids are globally unique. It exposes service methods
 * only; callers cannot mutate the backing arrays directly. Per-UWorld representation
 * concerns stay in USntWorldBindingComponent today and can move to a
 * USntWorldRepresentationSubsystem later without moving the registry lifetime.
 *
 * It also owns the authoritative fixed-step clock (FSntSimClock) and advances it from a
 * SINGLE per-frame FTSTicker hook — the one authoritative tick source. No authoritative
 * system subscribes to Actor Tick for sim time; everything schedules against this advance.
 */
UCLASS()
class SENTINAL_API USntSimulationSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// Buildings
	FSntEntityId RegisterBuilding(const FSntBuildingRecord& Defaults);
	FSntEntityId ResolveOrRegisterByStableKey(const FName& Key, const FSntBuildingRecord& Defaults);
	const FSntBuildingRecord* FindBuilding(FSntEntityId Id) const;
	bool UnregisterBuilding(FSntEntityId Id);
	int32 NumBuildings() const;

	// Vehicles (ambient traffic) - share the same central id allocator as buildings.
	FSntEntityId RegisterVehicle(const FSntVehicleRecord& Defaults);
	FSntEntityId ResolveOrRegisterVehicleByStableKey(const FName& Key, const FSntVehicleRecord& Defaults);
	const FSntVehicleRecord* FindVehicle(FSntEntityId Id) const;
	bool UnregisterVehicle(FSntEntityId Id);
	int32 NumVehicles() const;

	// Internal record-update seam — Phase-2's command dispatcher wires here; NOT public gameplay/UI API.
	// Uncallable without an FSntSimulationWriteAccess (private ctor; minted only by the friended
	// dispatcher + test key), so this is a friend-only seam, not a public mutator. No UFUNCTION by design.
	bool SetBuildingStatus(FSntSimulationWriteAccess, FSntEntityId Id, ESntBuildingStatus NewStatus);
	bool SetVehicleStatus(FSntSimulationWriteAccess, FSntEntityId Id, ESntVehicleStatus NewStatus);

	// --- Authoritative fixed-step clock + pause / speed control ---

	/** Read-only view of the authoritative clock (HUD binding / queries / tests); never a mutable handle. */
	const FSntSimClock& GetSimClock() const { return SimClock; }

	/** Whether the sim is paused — the advance runs zero step bodies and the tick count stays frozen. */
	bool IsSimPaused() const { return bSimPaused; }

	/** Current discrete speed level. */
	ESntSimSpeed GetSimSpeed() const { return SimSpeed; }

	/**
	 * Set pause / speed. These setters are the ONLY supported mutation path for the clock-driver pause /
	 * speed state — no public field a UI/Blueprint writes directly (rail). A later HUD/console task
	 * (P2-2.1.4 / P2-2.1.5) drives these. Pausing does not reset the clock; unpausing resumes at the
	 * current speed.
	 */
	void SetSimPaused(bool bInPaused) { bSimPaused = bInPaused; }
	void SetSimSpeed(ESntSimSpeed InSpeed) { SimSpeed = InSpeed; }

	/** Maps a discrete speed level to its integer fixed-tick multiplier (Normal=1, Double=2, Quadruple=4). */
	static int32 SpeedMultiplier(ESntSimSpeed Speed);

	/**
	 * Pure, world-free catch-up core. When not paused, advance InOutClock by DeltaSeconds and invoke
	 * StepFn once per fixed tick accrued, in ascending tick order (StepFn receives that step's tick
	 * number); at SpeedMultiplier M each released real tick runs M sim ticks (exactly M× the 1x count —
	 * the quantum is invariant). When bPaused, runs StepFn zero times and leaves the clock frozen.
	 * Returns the whole ticks advanced this call. Static so the loop is unit-testable without a world.
	 */
	static int64 AdvanceAndStep(FSntSimClock& InOutClock, double DeltaSeconds, bool bPaused, int32 SpeedMultiplier, TFunctionRef<void(int64)> StepFn);

#if !UE_BUILD_SHIPPING
	// Intentionally available in packaged Development builds; WITH_EDITOR would remove the primary
	// developer-console use case. Always leaves the simulation paused after applying exact whole ticks.
	int64 StepTicks(int32 NumTicks);

	// Debug-only observability for proving the authoritative step body ran. Never serialized or hashed.
	int64 GetStepBodyExecutionCount() const { return StepBodyExecutionCount; }
#endif

private:
	// The SINGLE authoritative per-frame tick hook (FTSTicker, registered in Initialize). Converts the
	// render delta to whole ticks and runs the fixed-step body once per tick. Returns true to keep ticking.
	bool TickAdvance(float DeltaSeconds);

#if WITH_DEV_AUTOMATION_TESTS
	// Lets the P2-2.1.4 view-model parity test drive the REAL private tick hook on the subsystem-OWNED
	// clock, so the test compares the UI query against the same clock the query reads. The alternatives
	// were both unacceptable: a disconnected local FSntSimClock is a false green (QuerySimClockView never
	// reads it), and pumping the process-global FTSTicker leaks side effects into sibling tests. Grants
	// only the ability to CALL TickAdvance — no mutable clock handle is exposed.
	friend struct FSntSimClockViewTestAccess;
#endif

	// One authoritative fixed-step, and the SINGLE pause boundary. Internal — never a public/UI-callable
	// facade method (rail). Empty in P2-2.1.2; Phase-2+ scheduled systems run their per-tick work here in
	// the ADR-0002 processing order.
	//
	// PAUSE-SAFE CLASSIFICATION (explicit, not implicit — DoD#5):
	//  • HALTS while paused — everything reached via StepSimulation: all authoritative scheduled systems
	//    (future command execution, route movement, production, incidents). Pause => StepSimulation runs
	//    ZERO times and the tick count is frozen (AdvanceAndStep returns before touching the driver).
	//  • PAUSE-SAFE (keeps running) — the FTSTicker hook itself still fires, and ALL work NOT invoked from
	//    StepSimulation: UI/HUD reads, debug draw, camera, selection. Pause gates only the step body.
	void StepSimulation(int64 Tick);

	FSntEntityIdAllocator IdAllocator;
	FSntBuildingRegistry BuildingRegistry;
	FSntVehicleRegistry VehicleRegistry;

	// Authoritative fixed-step clock, owned here and advanced ONLY by TickAdvance (the single hook).
	FSntSimClock SimClock;

	// Pause + discrete speed for the clock advance. Mutated ONLY through SetSimPaused / SetSimSpeed
	// (rail: not a public field a UI writes directly). Paused => zero step bodies + frozen tick; speed
	// scales the COUNT of fixed ticks per real window, never the quantum.
	bool bSimPaused = false;
	ESntSimSpeed SimSpeed = ESntSimSpeed::Normal;

	// Handle for the single FTSTicker hook; removed in Deinitialize so the callback never outlives us.
	FTSTicker::FDelegateHandle TickHandle;

#if !UE_BUILD_SHIPPING
	static constexpr int32 MaxStepTicksPerCommand = 10000;

	// Debug-only telemetry incremented inside StepSimulation. Deliberately excluded from snapshots and
	// the future determinism hash.
	int64 StepBodyExecutionCount = 0;
#endif
};
