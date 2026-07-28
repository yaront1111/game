// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntVehicleSpawner.h"

#include "NavigationSystem.h"
#include "SntVehicle.h"
#include "SntWorldBindingComponent.h"
#include "TimerManager.h"

namespace
{
	// Cap on NavMesh-readiness retries before giving up (avoids spawning vehicles off-NavMesh).
	// Generous because PIE rebuilds the city NavMesh from scratch on start (bForceRebuildOnLoad),
	// which can take ~20-30s for this scene.
	constexpr int32 GMaxSpawnAttempts = 40;
	constexpr float GSpawnRetryIntervalSeconds = 1.0f;
}

ESntVehicleSpawnGate ASntVehicleSpawner::EvaluateSpawnGate(
	const bool bNavPointReady, const int32 AttemptsSoFar, const int32 MaxAttempts)
{
	if (bNavPointReady)
	{
		return ESntVehicleSpawnGate::Spawn;
	}
	return (AttemptsSoFar < MaxAttempts) ? ESntVehicleSpawnGate::Retry : ESntVehicleSpawnGate::GiveUp;
}

bool ASntVehicleSpawner::StepStallAccumulator(
	const bool bMadeProgress, const float IntervalSeconds, const float StallRecoverSeconds, float& InOutStationarySeconds)
{
	if (bMadeProgress)
	{
		InOutStationarySeconds = 0.0f;
		return false;
	}
	InOutStationarySeconds += IntervalSeconds;
	if (InOutStationarySeconds >= StallRecoverSeconds)
	{
		InOutStationarySeconds = 0.0f;
		return true;
	}
	return false;
}

ASntVehicleSpawner::ASntVehicleSpawner()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ASntVehicleSpawner::BeginPlay()
{
	Super::BeginPlay();

	if (GetWorld() == nullptr || VehicleClass == nullptr)
	{
		return;
	}

	// Defer the spawn so the runtime NavMesh (RuntimeGeneration=Dynamic) has time to build;
	// spawning before it is ready would drop the Character vehicles through the world.
	GetWorldTimerManager().SetTimer(
		SpawnRetryTimerHandle,
		this,
		&ASntVehicleSpawner::SpawnVehicles,
		FMath::Max(0.1f, InitialSpawnDelaySeconds),
		false);
}

void ASntVehicleSpawner::SpawnVehicles()
{
	UWorld* World = GetWorld();
	if (World == nullptr || VehicleClass == nullptr || Vehicles.Num() > 0)
	{
		return;
	}

	// Require a reachable NavMesh point before spawning. If the NavMesh has not finished
	// building, retry a few times rather than spawning off-NavMesh (which falls through).
	UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(World);
	FNavLocation Probe;
	const bool bNavPointReady =
		(NavSys != nullptr && NavSys->GetRandomReachablePointInRadius(GetActorLocation(), RoamRadius, Probe));
	const ESntVehicleSpawnGate Gate = EvaluateSpawnGate(bNavPointReady, SpawnAttempts, GMaxSpawnAttempts);
	if (Gate != ESntVehicleSpawnGate::Spawn)
	{
		// Count this not-ready pass (matches the original ++SpawnAttempts on every retry/give-up),
		// then retry until the NavMesh builds or give up once attempts are exhausted.
		++SpawnAttempts;
		if (Gate == ESntVehicleSpawnGate::Retry)
		{
			GetWorldTimerManager().SetTimer(
				SpawnRetryTimerHandle, this, &ASntVehicleSpawner::SpawnVehicles, GSpawnRetryIntervalSeconds, false);
		}
		else
		{
			UE_LOG(LogTemp, Warning,
				TEXT("ASntVehicleSpawner: NavMesh not ready after %d attempts; no ambient vehicles spawned."), SpawnAttempts);
		}
		return;
	}

	const int32 Count = FMath::Clamp(NumVehicles, 1, 8);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		// Spawn on a distinct reachable NavMesh point so vehicles start on a road, at the
		// correct ground height, and scattered (anti-pile-up). Probe is a known-good fallback.
		FNavLocation NavPoint = Probe;
		NavSys->GetRandomReachablePointInRadius(GetActorLocation(), RoamRadius, NavPoint);
		const FVector SpawnLocation = NavPoint.Location + FVector(0.0f, 0.0f, SpawnZLift);
		const FTransform SpawnTransform(GetActorRotation(), SpawnLocation);

		// Deferred spawn so the stable key is set before BeginPlay binds the record.
		ASntVehicle* Vehicle = World->SpawnActorDeferred<ASntVehicle>(
			VehicleClass,
			SpawnTransform,
			nullptr,
			nullptr,
			ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
		if (Vehicle == nullptr)
		{
			continue;
		}

		if (USntWorldBindingComponent* Binding = Vehicle->GetWorldBindingComponent())
		{
			Binding->SetStableWorldEntityKey(FName(*FString::Printf(TEXT("World.Vehicle.Ambient.%d"), Index)));
		}
		Vehicle->FinishSpawning(SpawnTransform);

		Vehicle->OnMoveCompleted.AddDynamic(this, &ASntVehicleSpawner::OnVehicleMoveCompleted);

		FSntAmbientVehicle& Entry = Vehicles.AddDefaulted_GetRef();
		Entry.Vehicle = Vehicle;
		Entry.LastLocation = Vehicle->GetActorLocation();
		Entry.StationarySeconds = 0.0f;

		IssueRoamGoal(Vehicle);
	}

	// Start the independent stall watchdog. It is NOT downstream of OnMoveCompleted, so a
	// vehicle whose move never starts (empty move query / missing AI controller) still gets
	// re-issued a goal and can never freeze permanently.
	if (Vehicles.Num() > 0)
	{
		GetWorldTimerManager().SetTimer(
			WatchdogTimerHandle,
			this,
			&ASntVehicleSpawner::SweepStalledVehicles,
			FMath::Max(0.25f, WatchdogIntervalSeconds),
			true);
	}

	UE_LOG(LogTemp, Display,
		TEXT("ASntVehicleSpawner: spawned %d ambient vehicle(s) on the NavMesh (nav-wait attempts=%d)."),
		Vehicles.Num(), SpawnAttempts);
}

void ASntVehicleSpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(WatchdogTimerHandle);
	GetWorldTimerManager().ClearTimer(SpawnRetryTimerHandle);
	Super::EndPlay(EndPlayReason);
}

void ASntVehicleSpawner::OnVehicleMoveCompleted(AStrategyUnit* Unit)
{
	ASntVehicle* Vehicle = Cast<ASntVehicle>(Unit);
	if (Vehicle == nullptr)
	{
		return;
	}

	// Snappy re-issue on a normal completion: a short delay so a blocked vehicle re-tries
	// without busy-looping or re-entering the move broadcast. The watchdog below is the
	// safety net for the case where OnMoveCompleted never fires at all.
	TWeakObjectPtr<ASntVehicle> WeakVehicle(Vehicle);
	FTimerHandle TimerHandle;
	GetWorldTimerManager().SetTimer(
		TimerHandle,
		[this, WeakVehicle]()
		{
			if (ASntVehicle* PendingVehicle = WeakVehicle.Get())
			{
				IssueRoamGoal(PendingVehicle);
			}
		},
		FMath::Max(0.05f, ReissueDelaySeconds),
		false);
}

void ASntVehicleSpawner::SweepStalledVehicles()
{
	const float MoveThresholdSq = FMath::Square(FMath::Max(1.0f, StallMoveThreshold));
	const float Interval = FMath::Max(0.25f, WatchdogIntervalSeconds);

	for (FSntAmbientVehicle& Entry : Vehicles)
	{
		ASntVehicle* Vehicle = Entry.Vehicle.Get();
		if (!IsValid(Vehicle))
		{
			continue;
		}

		const FVector CurrentLocation = Vehicle->GetActorLocation();
		const bool bMadeProgress = FVector::DistSquared(CurrentLocation, Entry.LastLocation) >= MoveThresholdSq;

		// The pure accumulator decides re-issue: progress resets the timer; sustained no-progress past
		// StallRecoverSeconds returns true and resets. Stalled => an empty move query, a goal off the
		// NavMesh, or a physical block: force a fresh goal so the vehicle resumes instead of dead-ending.
		if (StepStallAccumulator(bMadeProgress, Interval, StallRecoverSeconds, Entry.StationarySeconds))
		{
			IssueRoamGoal(Vehicle);
		}

		Entry.LastLocation = CurrentLocation;
	}
}

void ASntVehicleSpawner::IssueRoamGoal(ASntVehicle* Vehicle)
{
	if (!IsValid(Vehicle))
	{
		return;
	}

	FVector Goal = Vehicle->GetActorLocation();
	if (UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(GetWorld()))
	{
		FNavLocation Result;
		if (NavSys->GetRandomReachablePointInRadius(Vehicle->GetActorLocation(), RoamRadius, Result))
		{
			Goal = Result.Location;
		}
	}

	// MoveToLocation runs the reused NavMesh+EQS movement (AStrategyUnit). When it finishes,
	// OnMoveCompleted brings us back here for the next goal - the perpetual roam loop. If the
	// underlying query fails to start a move, the stall watchdog re-issues instead of freezing.
	Vehicle->MoveToLocation(Goal, false, TArray<AStrategyUnit*>());
}
