// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SntEntityIdAllocator.h"
#include "SntSnapshot.h"
#include "SntVehicleRecord.h"

/**
 * Plain C++ authoritative vehicle store. Mirrors FSntBuildingRegistry: records as
 * structs in a contiguous id-indexed array; only service methods are exposed (no
 * mutable array handle). Id allocation is redirected to the simulation subsystem's
 * shared central allocator so vehicle ids never collide with building ids.
 */
class SENTINAL_API FSntVehicleRegistry
{
public:
	/** Record FNames require an FName-aware archive (for example FMemoryArchive);
	 *  FArchive's base FName operator is a no-op. */
	SNT_SNAPSHOT_CONTRACT(FSntVehicleRegistry, 1, 1);

	FSntEntityId RegisterVehicle(const FSntVehicleRecord& Defaults);
	FSntEntityId ResolveOrRegisterByStableKey(const FName& Key, const FSntVehicleRecord& Defaults);
	const FSntVehicleRecord* FindVehicle(FSntEntityId Id) const;
	bool UnregisterVehicle(FSntEntityId Id);

	/** Set an existing record's status in place; returns false (no insert) on unknown id. */
	bool SetVehicleStatus(FSntEntityId Id, ESntVehicleStatus NewStatus);

	int32 Num() const;

	/** Redirect id allocation to a shared central allocator so building + vehicle ids never collide. */
	void SetSharedAllocator(FSntEntityIdAllocator& InAllocator) { SharedAllocator = &InAllocator; }

	/**
	 * Snapshot payload excludes IdAllocator and SharedAllocator. ADR-0003 makes the subsystem allocator
	 * the separately-persisted canonical counter, and raw pointers are never persistable. The owning
	 * subsystem must call SetSharedAllocator again after loading this registry.
	 */

private:
	FSntEntityIdAllocator& Allocator() { return SharedAllocator != nullptr ? *SharedAllocator : IdAllocator; }

	TArray<FSntVehicleRecord> Records;
	TMap<FSntEntityId, int32> IndexById;
	TMap<FName, FSntEntityId> IdByStableWorldEntityKey;
	FSntEntityIdAllocator IdAllocator;
	FSntEntityIdAllocator* SharedAllocator = nullptr;
};
