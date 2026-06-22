// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SntBuildingRegistry.h"
#include "SntEntityIdAllocator.h"
#include "SntVehicleRegistry.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SntSimulationSubsystem.generated.h"

/**
 * GameInstance-scoped owner of the authoritative Phase-1 simulation seed.
 *
 * The subsystem owns plain C++ registries (buildings + vehicles) that survive world
 * transitions, plus a single central FSntEntityId allocator both registries draw
 * from, so building and vehicle ids are globally unique. It exposes service methods
 * only; callers cannot mutate the backing arrays directly. Per-UWorld representation
 * concerns stay in USntWorldBindingComponent today and can move to a
 * USntWorldRepresentationSubsystem later without moving the registry lifetime.
 */
UCLASS()
class SENTINAL_API USntSimulationSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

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

private:
	FSntEntityIdAllocator IdAllocator;
	FSntBuildingRegistry BuildingRegistry;
	FSntVehicleRegistry VehicleRegistry;
};
