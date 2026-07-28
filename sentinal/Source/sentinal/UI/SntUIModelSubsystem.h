// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SntBuildingInspectorView.h"
#include "SntEntityId.h"
// ESntSimSpeed is a UENUM held BY VALUE in FSntSimClockView below, so UHT needs its full definition
// here (a forward declaration is not enough for a reflected property).
#include "SntSimulationSubsystem.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SntUIModelSubsystem.generated.h"

/**
 * Read-only, BY-VALUE snapshot of the authoritative simulation clock for HUD/UI consumption
 * (PRD §27.7, ADR-0001/0002).
 *
 * Deliberately a copy of scalars plus presentation-ready text — NOT an FSntSimClock pointer or
 * reference. Handing widgets even a const& to the authoritative clock would couple presentation to
 * authority lifetime and invite a later mutable cast; a snapshot cannot be written back at all.
 * Defaults are the "no data" state, so a failed query leaves a caller with an explicitly invalid view
 * rather than stale values.
 */
USTRUCT(BlueprintType)
struct FSntSimClockView
{
	GENERATED_BODY()

	/** False until a query succeeds — callers must check this before trusting any other field. */
	UPROPERTY(BlueprintReadOnly, Category = "Sentinal|Clock")
	bool bValid = false;

	/** Authoritative whole-tick count at the moment of the query. */
	UPROPERTY(BlueprintReadOnly, Category = "Sentinal|Clock")
	int64 Tick = 0;

	/** Derived sim time in milliseconds (whole ticks * quantum); excludes the sub-tick remainder. */
	UPROPERTY(BlueprintReadOnly, Category = "Sentinal|Clock")
	int64 ElapsedSimTimeMs = 0;

	/** Whether the authoritative advance is currently paused. */
	UPROPERTY(BlueprintReadOnly, Category = "Sentinal|Clock")
	bool bPaused = false;

	/** Current discrete speed level (the tick quantum never changes; only the count scales). */
	UPROPERTY(BlueprintReadOnly, Category = "Sentinal|Clock")
	ESntSimSpeed Speed = ESntSimSpeed::Normal;

	/** Fully localized, presentation-ready top-bar summary. Built from string-table keys — never a literal. */
	UPROPERTY(BlueprintReadOnly, Category = "Sentinal|Clock")
	FText SummaryText;
};

/**
 * Read-only UI query seam (the Query side of the Command -> Event model). UI code
 * and view-models read building presentation views THROUGH this subsystem and never
 * touch USntSimulationSubsystem's registry arrays directly, preserving the
 * Simulation -> UI layering. Phase-1 is query-only; Command-submission methods can
 * attach to this same subsystem later without a rewrite (no seam is foreclosed).
 */
UCLASS()
class SENTINAL_API USntUIModelSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * Resolve a building's read-only presentation view by entity id. Returns false
	 * (and an invalid OutView) when the id is invalid or no record exists. Copies by
	 * value - no pointer into registry storage escapes, and the registry is not mutated.
	 */
	bool QueryBuildingView(FSntEntityId Id, FSntBuildingInspectorView& OutView) const;

	/**
	 * Resolve the authoritative clock into a by-value view. Returns false (and a reset, default OutView)
	 * when no owning GameInstance / simulation subsystem is reachable — fail closed, never stale.
	 * Read-only: copies the clock's public getters and performs no mutation.
	 */
	bool QuerySimClockView(FSntSimClockView& OutView) const;

// Plain WITH_EDITOR, deliberately NOT "WITH_EDITOR && !UE_BUILD_SHIPPING": UHT's preprocessor handling
// around reflected members is limited, and UE 5.8's own runtime headers contain ZERO compound guards of
// that form versus many plain "#if WITH_EDITOR" blocks around UFUNCTIONs. WITH_EDITOR is already 0 in a
// Shipping build, so this compiles out of Shipping exactly the same way — the compound form only added
// UHT risk, not safety.
#if WITH_EDITOR
	/**
	 * DEV-ONLY pause/speed request bridge. This is NOT a shipping player control and nothing in the
	 * shipping UI calls it — declaration and definition are both compiled out of Shipping (WITH_EDITOR
	 * is 0 there), and the Blueprint nodes are DevelopmentOnly.
	 *
	 * Named "Request" deliberately: the HUD never writes clock state itself, it asks the seam. When the
	 * formal P2-2.2 command dispatcher + reason-code registry lands these become real commands; until
	 * then they delegate to the existing USntSimulationSubsystem setters rather than inventing
	 * placeholder Command/Event types. Both return false and change nothing when the request is rejected
	 * (no reachable simulation, or an out-of-range speed).
	 */
	UFUNCTION(BlueprintCallable, Category = "Sentinal|Dev", meta = (DevelopmentOnly))
	bool DevRequestSetSimPaused(bool bInPaused);

	UFUNCTION(BlueprintCallable, Category = "Sentinal|Dev", meta = (DevelopmentOnly))
	bool DevRequestSetSimSpeed(ESntSimSpeed InSpeed);
#endif
};
