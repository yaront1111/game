// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreTypes.h"
#include "SntEntityId.h"
#include "SntSnapshot.h"

struct SENTINALCORE_API FSntEntityIdAllocator
{
	// Bumped only when SerializeSnapshot's byte layout changes. Leads the stream so older/newer
	// formats stay distinguishable: this is the versioned serialization-CONTRACT that Phase-2's
	// registry/snapshot serializers must mirror (see ADR-0003 "Serialization-contract pattern").
	SNT_SNAPSHOT_CONTRACT(FSntEntityIdAllocator, 1, 1);

	// Pre-increment reserves 0 as the invalid sentinel; no free-list means ids are never reused.
	FSntEntityId AllocateNext()
	{
		return FSntEntityId(++NextRaw);
	}

	// Resets to the empty state: the next AllocateNext() returns raw id 1.
	void Reset()
	{
		NextRaw = 0;
	}

	// Restores the high-water mark to a known last-issued raw id: the next AllocateNext() returns
	// InLastIssuedRaw + 1 (so SetNext(N) then AllocateNext() yields N + 1; SetNext(0) == Reset()).
	void SetNext(uint64 InLastIssuedRaw)
	{
		NextRaw = InLastIssuedRaw;
	}

private:
	// Highest raw id already issued; 0 = none yet. AllocateNext pre-increments, so ids are never reused.
	uint64 NextRaw = 0;
};
