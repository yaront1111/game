// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntSimulationSubsystem.h"

void USntSimulationSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// One central allocator shared by both registries, so building + vehicle ids never collide.
	BuildingRegistry.SetSharedAllocator(IdAllocator);
	VehicleRegistry.SetSharedAllocator(IdAllocator);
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
