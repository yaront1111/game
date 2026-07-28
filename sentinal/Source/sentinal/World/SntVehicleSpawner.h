// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SntVehicleSpawner.generated.h"

class ASntVehicle;
class AStrategyUnit;

/** Outcome of the NavMesh-readiness spawn gate (the deferred-spawn-until-navmesh-ready decision). */
enum class ESntVehicleSpawnGate : uint8
{
	Spawn,
	Retry,
	GiveUp
};

/** One ambient vehicle plus the progress data the stall watchdog samples. */
USTRUCT()
struct FSntAmbientVehicle
{
	GENERATED_BODY()

	/** The spawned vehicle (this UPROPERTY keeps it alive for the spawner's lifetime). */
	UPROPERTY(Transient)
	TObjectPtr<ASntVehicle> Vehicle = nullptr;

	/** Vehicle location sampled at the previous watchdog tick. */
	FVector LastLocation = FVector::ZeroVector;

	/** Seconds the vehicle has gone without making meaningful progress. */
	float StationarySeconds = 0.0f;
};

/**
 * Places and drives a small pool of ambient vehicles. On BeginPlay it spawns
 * NumVehicles at distinct offsets, binds each vehicle's OnMoveCompleted, kicks an
 * initial roam goal, and re-issues a fresh random reachable NavMesh goal whenever a
 * vehicle finishes moving - so they loop the streets perpetually.
 *
 * A move can also fail to START: the reused AStrategyUnit move path runs an EQS query
 * whose result can be empty (a goal landing off the NavMesh), or the AI controller may
 * be momentarily absent. In that case OnMoveCompleted never broadcasts and a vehicle
 * relying solely on that callback would freeze forever. An INDEPENDENT stall watchdog
 * (a repeating timer that is NOT downstream of OnMoveCompleted) samples each vehicle's
 * progress and re-issues a goal to any that has stopped advancing, so a vehicle can
 * never dead-end. Loop logic only; it owns no authoritative state (records live on
 * USntSimulationSubsystem).
 */
UCLASS()
class SENTINAL_API ASntVehicleSpawner : public AActor
{
	GENERATED_BODY()

public:
	ASntVehicleSpawner();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Pure spawn gate (world-free, static): a NavMesh point ready => Spawn; otherwise Retry while
	 *  attempts remain, else GiveUp. Makes the deferred-spawn-until-navmesh-ready decision headless-testable. */
	static ESntVehicleSpawnGate EvaluateSpawnGate(bool bNavPointReady, int32 AttemptsSoFar, int32 MaxAttempts);

	/** Pure stall accumulator (world-free, static): progress resets the timer and returns false; sustained
	 *  no-progress that reaches StallRecoverSeconds returns true (re-issue a roam goal) and resets the timer. */
	static bool StepStallAccumulator(bool bMadeProgress, float IntervalSeconds, float StallRecoverSeconds, float& InOutStationarySeconds);

protected:
	/** How many ambient vehicles to spawn (Phase-1 target 2-3). */
	UPROPERTY(EditAnywhere, Category = "Sentinal|Traffic", meta = (ClampMin = "1", ClampMax = "8"))
	int32 NumVehicles = 3;

	UPROPERTY(EditAnywhere, Category = "Sentinal|Traffic")
	TSubclassOf<ASntVehicle> VehicleClass;

	/** Radius (cm) used to scatter spawns and pick roam goals around the spawner. */
	UPROPERTY(EditAnywhere, Category = "Sentinal|Traffic", meta = (ClampMin = "100"))
	float RoamRadius = 6000.0f;

	/** Z lift (cm) added above the projected NavMesh point at spawn so the capsule rests on the road, not embedded. */
	UPROPERTY(EditAnywhere, Category = "Sentinal|Traffic", meta = (ClampMin = "0"))
	float SpawnZLift = 90.0f;

	/** Delay (s) after BeginPlay before the first spawn attempt, giving the runtime NavMesh time to build. */
	UPROPERTY(EditAnywhere, Category = "Sentinal|Traffic", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float InitialSpawnDelaySeconds = 1.0f;

	/** Delay (s) before re-issuing a goal after a move completes, so a blocked vehicle never busy-loops. */
	UPROPERTY(EditAnywhere, Category = "Sentinal|Traffic", meta = (ClampMin = "0.05", ClampMax = "5.0"))
	float ReissueDelaySeconds = 0.25f;

	/** How often (s) the stall watchdog samples each vehicle's progress. */
	UPROPERTY(EditAnywhere, Category = "Sentinal|Traffic", meta = (ClampMin = "0.25", ClampMax = "5.0"))
	float WatchdogIntervalSeconds = 1.0f;

	/** Re-issue a fresh goal once a vehicle has failed to make progress for at least this long (s). */
	UPROPERTY(EditAnywhere, Category = "Sentinal|Traffic", meta = (ClampMin = "0.5", ClampMax = "30.0"))
	float StallRecoverSeconds = 2.0f;

	/** Minimum distance (cm) a vehicle must move per watchdog sample to count as making progress. */
	UPROPERTY(EditAnywhere, Category = "Sentinal|Traffic", meta = (ClampMin = "1.0"))
	float StallMoveThreshold = 60.0f;

private:
	/** Spawns the pool once the NavMesh is ready (deferred from BeginPlay); retries until it is. */
	void SpawnVehicles();

	UFUNCTION()
	void OnVehicleMoveCompleted(AStrategyUnit* Unit);

	void IssueRoamGoal(ASntVehicle* Vehicle);

	/** Independent safety net: re-issues a goal to any vehicle that has stopped making progress. */
	void SweepStalledVehicles();

	/** The ambient pool, each paired with its watchdog progress sample. */
	UPROPERTY(Transient)
	TArray<FSntAmbientVehicle> Vehicles;

	FTimerHandle WatchdogTimerHandle;
	FTimerHandle SpawnRetryTimerHandle;
	int32 SpawnAttempts = 0;
};
