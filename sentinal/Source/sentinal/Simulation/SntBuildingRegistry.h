// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SntBuildingRecord.h"
#include "SntEntityIdAllocator.h"

/**
 * Plain C++ authoritative building store.
 *
 * The registry owns records as structs in a contiguous array and exposes only
 * service methods; Actors, UI, and Blueprints never get a mutable array handle.
 */
class SENTINAL_API FSntBuildingRegistry
{
public:
	FSntEntityId RegisterBuilding(const FSntBuildingRecord& Defaults);
	FSntEntityId ResolveOrRegisterByStableKey(const FName& Key, const FSntBuildingRecord& Defaults);
	const FSntBuildingRecord* FindBuilding(FSntEntityId Id) const;
	bool UnregisterBuilding(FSntEntityId Id);

	/** Set an existing record's status in place; returns false (no insert) on unknown id. */
	bool SetBuildingStatus(FSntEntityId Id, ESntBuildingStatus NewStatus);

	int32 Num() const;

	/** Redirect id allocation to a shared central allocator so building + vehicle ids never collide. */
	void SetSharedAllocator(FSntEntityIdAllocator& InAllocator) { SharedAllocator = &InAllocator; }

private:
	FSntEntityIdAllocator& Allocator() { return SharedAllocator != nullptr ? *SharedAllocator : IdAllocator; }

	TArray<FSntBuildingRecord> Records;
	TMap<FSntEntityId, int32> IndexById;
	TMap<FName, FSntEntityId> IdByStableWorldEntityKey;
	FSntEntityIdAllocator IdAllocator;
	FSntEntityIdAllocator* SharedAllocator = nullptr;
};
