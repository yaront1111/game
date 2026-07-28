// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreTypes.h"
#include "SntEntityId.h"

struct SENTINALCORE_API FSntEntityIdAllocator
{
	// Bumped only when Serialize's byte layout changes. Leads the serialized stream so older/newer
	// formats stay distinguishable: this is the versioned serialization-CONTRACT that Phase-2's
	// registry/snapshot serializers must mirror (see ADR-0003 "Serialization-contract pattern").
	static constexpr uint8 AllocatorArchiveVersion = 1;

	// Pre-increment reserves 0 as the invalid sentinel; no free-list means ids are never reused.
	FSntEntityId AllocateNext()
	{
		return FSntEntityId(++NextRaw);
	}

	// Round-trips the high-water counter behind a 1-byte version tag. The same operator both saves and
	// loads (FArchive::IsLoading() picks the direction). v1 has a single layout, so on load the version
	// byte is read and advanced past rather than branched on; Phase-2 widens this when it adds a v2.
	void Serialize(FArchive& Ar)
	{
		uint8 Version = AllocatorArchiveVersion;
		Ar << Version;
		Ar << NextRaw;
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

	// Mirrors FSntEntityId's delegating operator<< so the allocator streams through any FArchive.
	friend FArchive& operator<<(FArchive& Ar, FSntEntityIdAllocator& Allocator)
	{
		Allocator.Serialize(Ar);
		return Ar;
	}

private:
	// Highest raw id already issued; 0 = none yet. AllocateNext pre-increments, so ids are never reused.
	uint64 NextRaw = 0;
};
