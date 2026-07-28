// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SntBuildingRecord.h"
#include "SntEntityIdAllocator.h"
#include "SntSnapshot.h"

/**
 * Plain C++ authoritative building store.
 *
 * The registry owns records as structs in a contiguous array and exposes only
 * service methods; Actors, UI, and Blueprints never get a mutable array handle.
 */
class SENTINAL_API FSntBuildingRegistry
{
public:
	/** Record FNames require an FName-aware archive (for example FMemoryArchive);
	 *  FArchive's base FName operator is a no-op. */
	SNT_SNAPSHOT_CONTRACT(FSntBuildingRegistry, 1, 1);

	FSntEntityId RegisterBuilding(const FSntBuildingRecord& Defaults);
	FSntEntityId ResolveOrRegisterByStableKey(const FName& Key, const FSntBuildingRecord& Defaults);
	const FSntBuildingRecord* FindBuilding(FSntEntityId Id) const;
	bool UnregisterBuilding(FSntEntityId Id);

	/** Set an existing record's status in place; returns false (no insert) on unknown id. */
	bool SetBuildingStatus(FSntEntityId Id, ESntBuildingStatus NewStatus);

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

	TArray<FSntBuildingRecord> Records;
	TMap<FSntEntityId, int32> IndexById;
	TMap<FName, FSntEntityId> IdByStableWorldEntityKey;
	FSntEntityIdAllocator IdAllocator;
	FSntEntityIdAllocator* SharedAllocator = nullptr;
};
