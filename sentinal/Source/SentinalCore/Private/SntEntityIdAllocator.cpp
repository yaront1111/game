// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntEntityIdAllocator.h"

#include "SntSnapshot.h"

void FSntEntityIdAllocator::SerializeSnapshot(FArchive& Ar)
{
	uint8 Version = 0;
	if (!FSntSnapshotHeader::SerializeVersionTag(
			Ar, SnapshotName(), SnapshotVersion, MinSupportedSnapshotVersion, Version))
	{
		return;
	}

	Ar << NextRaw;
}
