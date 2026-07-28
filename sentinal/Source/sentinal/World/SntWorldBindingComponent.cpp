// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntWorldBindingComponent.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Simulation/SntSimulationSubsystem.h"
#include "Simulation/SntVehicleRecord.h"

USntWorldBindingComponent::USntWorldBindingComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void USntWorldBindingComponent::BeginPlay()
{
	Super::BeginPlay();
	BindToSimulation();
}

void USntWorldBindingComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Representation teardown must never unregister the simulation record.
	// Only explicit gameplay commands may destroy authoritative state.
	RuntimeId = FSntEntityId();
	Super::EndPlay(EndPlayReason);
}

void USntWorldBindingComponent::SetStableWorldEntityKey(FName InStableWorldEntityKey)
{
	StableWorldEntityKey = InStableWorldEntityKey;
}

FName USntWorldBindingComponent::GetStableWorldEntityKey() const
{
	return StableWorldEntityKey;
}

void USntWorldBindingComponent::SetEntityKind(ESntEntityKind InEntityKind)
{
	EntityKind = InEntityKind;
}

void USntWorldBindingComponent::SetBuildingDistrict(ESntDistrict InDistrict)
{
	BuildingDistrict = InDistrict;
}

FSntEntityId USntWorldBindingComponent::GetRuntimeId() const
{
	return RuntimeId;
}

namespace
{
	const USntSimulationSubsystem* GetSimulation(const UActorComponent& Component)
	{
		const UWorld* World = Component.GetWorld();
		const UGameInstance* GameInstance = World != nullptr ? World->GetGameInstance() : nullptr;
		return GameInstance != nullptr ? GameInstance->GetSubsystem<USntSimulationSubsystem>() : nullptr;
	}
}

const FSntBuildingRecord* USntWorldBindingComponent::GetBoundRecord() const
{
	const USntSimulationSubsystem* SimulationSubsystem = GetSimulation(*this);
	return SimulationSubsystem != nullptr && RuntimeId.IsValid()
		? SimulationSubsystem->FindBuilding(RuntimeId)
		: nullptr;
}

const FSntVehicleRecord* USntWorldBindingComponent::GetBoundVehicleRecord() const
{
	const USntSimulationSubsystem* SimulationSubsystem = GetSimulation(*this);
	return SimulationSubsystem != nullptr && RuntimeId.IsValid()
		? SimulationSubsystem->FindVehicle(RuntimeId)
		: nullptr;
}

FSntEntityId USntWorldBindingComponent::ResolveOrRegisterBuilding(
	USntSimulationSubsystem& SimulationSubsystem,
	FName StableWorldEntityKey,
	const FTransform& OwnerTransform,
	ESntDistrict District)
{
	FSntBuildingRecord Defaults;
	Defaults.StableWorldEntityKey = StableWorldEntityKey;
	Defaults.Transform = OwnerTransform;
	Defaults.Status = ESntBuildingStatus::Active;
	Defaults.District = District;
	return SimulationSubsystem.ResolveOrRegisterByStableKey(StableWorldEntityKey, Defaults);
}

FSntEntityId USntWorldBindingComponent::ResolveOrRegisterVehicle(
	USntSimulationSubsystem& SimulationSubsystem,
	FName StableWorldEntityKey,
	const FTransform& OwnerTransform)
{
	FSntVehicleRecord Defaults;
	Defaults.StableWorldEntityKey = StableWorldEntityKey;
	Defaults.Transform = OwnerTransform;
	Defaults.Status = ESntVehicleStatus::Roaming;
	return SimulationSubsystem.ResolveOrRegisterVehicleByStableKey(StableWorldEntityKey, Defaults);
}

void USntWorldBindingComponent::BindToSimulation()
{
	// Per-UWorld side of the split: find the GameInstance-owned simulation, resolve this
	// representation's stable key in the right registry, and hold the transient id. The
	// registry stays authoritative; the Actor owns no persistent state.
	UWorld* World = GetWorld();
	UGameInstance* GameInstance = World != nullptr ? World->GetGameInstance() : nullptr;
	USntSimulationSubsystem* SimulationSubsystem = GameInstance != nullptr
		? GameInstance->GetSubsystem<USntSimulationSubsystem>()
		: nullptr;
	AActor* Owner = GetOwner();
	if (SimulationSubsystem == nullptr || Owner == nullptr)
	{
		return;
	}

	if (EntityKind == ESntEntityKind::Vehicle)
	{
		// Vehicles are mobile; the record transform is the spawn/binding reference, not a live
		// position to snap the Actor back to, so it is registered but not re-applied.
		RuntimeId = ResolveOrRegisterVehicle(*SimulationSubsystem, StableWorldEntityKey, Owner->GetActorTransform());
		return;
	}

	RuntimeId = ResolveOrRegisterBuilding(
		*SimulationSubsystem,
		StableWorldEntityKey,
		Owner->GetActorTransform(),
		BuildingDistrict);
	if (const FSntBuildingRecord* Record = SimulationSubsystem->FindBuilding(RuntimeId))
	{
		Owner->SetActorTransform(Record->Transform);
		UE_LOG(LogTemp, Verbose, TEXT("[SntBind] %s -> %s (registry now %d)"),
			*StableWorldEntityKey.ToString(), *RuntimeId.ToString(), SimulationSubsystem->NumBuildings());
	}
}
