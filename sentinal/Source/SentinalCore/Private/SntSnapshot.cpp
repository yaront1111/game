// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntSnapshot.h"

DEFINE_LOG_CATEGORY(LogSntSnapshot);

bool FSntSnapshotHeader::SerializeVersionTag(
	FArchive& Ar,
	const TCHAR* SnapshotName,
	uint8 CurrentVersion,
	uint8 MinSupportedVersion,
	uint8& OutVersion)
{
	uint8 Version = CurrentVersion;
	Ar << Version;
	if (Ar.IsError())
	{
		OutVersion = 0;
		return false;
	}

	if (Ar.IsLoading() && (Version < MinSupportedVersion || Version > CurrentVersion))
	{
		UE_LOG(
			LogSntSnapshot,
			Error,
			TEXT("%s %s (got %u, supported [%u..%u])"),
			SntSnapshot::VersionRejectedLogPrefix,
			SnapshotName,
			static_cast<uint32>(Version),
			static_cast<uint32>(MinSupportedVersion),
			static_cast<uint32>(CurrentVersion));
		Ar.SetError();
		OutVersion = 0;
		return false;
	}

	OutVersion = Version;
	return true;
}
