// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntSimulationSubsystem.h"

#include "sentinal.h"

void USntSimulationSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// One central allocator shared by both registries, so building + vehicle ids never collide.
	BuildingRegistry.SetSharedAllocator(IdAllocator);
	VehicleRegistry.SetSharedAllocator(IdAllocator);

	// Own the authoritative fixed-step clock (quantum from config) and drive it from a SINGLE per-frame
	// hook. FTSTicker is the one authoritative tick source — no authoritative system uses Actor Tick.
	SimClock = FSntSimClock(FSntSimClockConfig::FromGameIni());
	TickHandle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateUObject(this, &USntSimulationSubsystem::TickAdvance));
}

void USntSimulationSubsystem::Deinitialize()
{
	// Remove the single tick hook so the callback never fires on a torn-down subsystem.
	if (TickHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
		TickHandle.Reset();
	}

	Super::Deinitialize();
}

bool USntSimulationSubsystem::TickAdvance(float DeltaSeconds)
{
	// The only bridge from render time to the authoritative clock: when not paused, advance and run the
	// fixed-step body once per accumulated whole tick (catch-up), scaled by the current speed level;
	// nothing while paused or while no whole tick accrues.
	AdvanceAndStep(SimClock, static_cast<double>(DeltaSeconds), bSimPaused, SpeedMultiplier(SimSpeed),
		[this](int64 Tick) { StepSimulation(Tick); });
	return true; // keep ticking
}

int32 USntSimulationSubsystem::SpeedMultiplier(ESntSimSpeed Speed)
{
	switch (Speed)
	{
	case ESntSimSpeed::Double:    return 2;
	case ESntSimSpeed::Quadruple: return 4;
	case ESntSimSpeed::Normal:
	default:                      return 1;
	}
}

int64 USntSimulationSubsystem::AdvanceAndStep(
	FSntSimClock& InOutClock, double DeltaSeconds, bool bPaused, int32 SpeedMultiplier, TFunctionRef<void(int64)> StepFn)
{
	// Paused => zero step bodies and a frozen clock: we never touch the driver, so neither the tick count
	// nor the sub-tick remainder changes, and unpausing resumes cleanly (DoD#1).
	if (bPaused)
	{
		return 0;
	}

	// Speed scales the COUNT of fixed ticks released this frame (AdvanceScaled multiplies the released
	// whole ticks, never the quantum), so e.g. 2x runs exactly twice the 1x ticks for the same real time.
	const int64 BeforeTick = InOutClock.GetCurrentTick();
	const int64 TicksThisFrame = FSntSimClockDriver::AdvanceScaled(InOutClock, DeltaSeconds, SpeedMultiplier);
	for (int64 Step = 1; Step <= TicksThisFrame; ++Step)
	{
		StepFn(BeforeTick + Step); // ascending tick order; each step receives its own tick number
	}
	return TicksThisFrame;
}

#if !UE_BUILD_SHIPPING
int64 USntSimulationSubsystem::StepTicks(int32 NumTicks)
{
	if (NumTicks <= 0)
	{
		return 0;
	}

	const int32 ClampedTicks = FMath::Min(NumTicks, MaxStepTicksPerCommand);
	if (ClampedTicks != NumTicks)
	{
		UE_LOG(Logsentinal, Warning,
			TEXT("Snt sim step request clamped from %d to %d ticks."),
			NumTicks,
			ClampedTicks);
	}

	SetSimPaused(true);
	const int64 TickBeforeStep = SimClock.GetCurrentTick();
	for (int32 Step = 0; Step < ClampedTicks; ++Step)
	{
		if (FSntSimClockDriver::StepWholeTicks(SimClock, 1) != 1)
		{
			break;
		}
		StepSimulation(SimClock.GetCurrentTick());
	}
	SetSimPaused(true);
	return SimClock.GetCurrentTick() - TickBeforeStep;
}
#endif

void USntSimulationSubsystem::StepSimulation(int64 Tick)
{
#if !UE_BUILD_SHIPPING
	++StepBodyExecutionCount;
#endif

	// One authoritative fixed-step. Intentionally empty in P2-2.1.2 — this is the single point where
	// Phase-2+ scheduled systems (commands due this tick, route movement, production, ...) will run, in
	// the ADR-0002 processing order. No registry mutation is introduced by this task.
	(void)Tick;
}

FSntEntityId USntSimulationSubsystem::RegisterBuilding(const FSntBuildingRecord& Defaults)
{
	return BuildingRegistry.RegisterBuilding(Defaults);
}

FSntEntityId USntSimulationSubsystem::ResolveOrRegisterByStableKey(
	const FName& Key,
	const FSntBuildingRecord& Defaults)
{
	return BuildingRegistry.ResolveOrRegisterByStableKey(Key, Defaults);
}

const FSntBuildingRecord* USntSimulationSubsystem::FindBuilding(FSntEntityId Id) const
{
	return BuildingRegistry.FindBuilding(Id);
}

bool USntSimulationSubsystem::UnregisterBuilding(FSntEntityId Id)
{
	return BuildingRegistry.UnregisterBuilding(Id);
}

int32 USntSimulationSubsystem::NumBuildings() const
{
	return BuildingRegistry.Num();
}

FSntEntityId USntSimulationSubsystem::RegisterVehicle(const FSntVehicleRecord& Defaults)
{
	return VehicleRegistry.RegisterVehicle(Defaults);
}

FSntEntityId USntSimulationSubsystem::ResolveOrRegisterVehicleByStableKey(
	const FName& Key,
	const FSntVehicleRecord& Defaults)
{
	return VehicleRegistry.ResolveOrRegisterByStableKey(Key, Defaults);
}

const FSntVehicleRecord* USntSimulationSubsystem::FindVehicle(FSntEntityId Id) const
{
	return VehicleRegistry.FindVehicle(Id);
}

bool USntSimulationSubsystem::UnregisterVehicle(FSntEntityId Id)
{
	return VehicleRegistry.UnregisterVehicle(Id);
}

int32 USntSimulationSubsystem::NumVehicles() const
{
	return VehicleRegistry.Num();
}

// Internal record-update seam (passkey-gated; see FSntSimulationWriteAccess in the header).
// Phase-2's command dispatcher wires to these same methods; the write stays inside the registry service.
bool USntSimulationSubsystem::SetBuildingStatus(FSntSimulationWriteAccess, FSntEntityId Id, ESntBuildingStatus NewStatus)
{
	return BuildingRegistry.SetBuildingStatus(Id, NewStatus);
}

bool USntSimulationSubsystem::SetVehicleStatus(FSntSimulationWriteAccess, FSntEntityId Id, ESntVehicleStatus NewStatus)
{
	return VehicleRegistry.SetVehicleStatus(Id, NewStatus);
}
