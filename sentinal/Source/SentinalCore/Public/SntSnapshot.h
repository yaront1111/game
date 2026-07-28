// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreTypes.h"
#include "Containers/UnrealString.h"
#include "Logging/LogMacros.h"
#include "Serialization/Archive.h"

SENTINALCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogSntSnapshot, Log, All);

namespace SntSnapshot
{
inline constexpr const TCHAR* VersionRejectedLogPrefix =
	TEXT("Snt snapshot rejected: unsupported version tag");
}

/**
 * Shared aggregate-snapshot header contract.
 *
 * This is intentionally a static helper plus a declaration macro, not a virtual interface: the
 * snapshot owners are copyable value types, need per-type constexpr versions, and no caller needs
 * runtime polymorphism. A CRTP base would inspect an incomplete derived type and would expose an
 * exported-struct/non-exported-template MSVC boundary. The helper keeps the one behavior that must
 * never drift — version-first validation — in ordinary exported code.
 *
 * FName archive caveat: FArchive's base FName operator is a no-op. Snapshots containing FName fields
 * require an FName-aware archive such as FMemoryArchive (which writes FName as FString).
 *
 * SerializeSnapshot bytes are the SAVE format, not the determinism-hash input. The independent
 * FSntDeterminismHasher canonical stream owned by task-dffb3e46 prevents a save-format version bump
 * from silently re-baselining hashes. DO NOT unify the two encodings; that separation is the safety
 * property.
 */
struct SENTINALCORE_API FSntSnapshotHeader
{
	static bool SerializeVersionTag(
		FArchive& Ar,
		const TCHAR* SnapshotName,
		uint8 CurrentVersion,
		uint8 MinSupportedVersion,
		uint8& OutVersion);
};

/**
 * Adopting the contract (3 lines)
 * 1. Put SNT_SNAPSHOT_CONTRACT(FSntEventLedger, 1, 1); in the type's public section.
 * 2. Define SerializeSnapshot with FSntSnapshotHeader::SerializeVersionTag as its first operation.
 * 3. Add snapshot round-trip and unsupported-version rejection tests.
 */
#define SNT_SNAPSHOT_CONTRACT(TypeName, InVersion, InMinSupportedVersion) \
	static constexpr uint8 SnapshotVersion = (InVersion); \
	static constexpr uint8 MinSupportedSnapshotVersion = (InMinSupportedVersion); \
	static const TCHAR* SnapshotName() { return TEXT(#TypeName); } \
	void SerializeSnapshot(FArchive& Ar); \
	friend FArchive& operator<<(FArchive& Ar, TypeName& Value) \
	{ \
		Value.SerializeSnapshot(Ar); \
		return Ar; \
	} \
	static_assert( \
		(InMinSupportedVersion) >= 1 && (InMinSupportedVersion) <= (InVersion), \
		"SNT_SNAPSHOT_CONTRACT: MinSupportedSnapshotVersion must be in [1, SnapshotVersion]")
