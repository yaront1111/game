// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SntBuildingTypes.generated.h"

/**
 * Minimal Phase-1 building state for the record-backed city shell.
 *
 * This enum intentionally covers presentation/debug status only. Deeper
 * production, access, incident, and damage systems arrive in later phases.
 */
UENUM(BlueprintType)
enum class ESntBuildingStatus : uint8
{
	Unknown = 0,
	Active = 1,
	Damaged = 2,
	Destroyed = 3
};

/**
 * District identity for a building representation.
 *
 * Drives the C++-defined greybox silhouette (facade material + roof feature) on
 * ASntBuilding. It is presentation/definition metadata, not authoritative state.
 */
UENUM(BlueprintType)
enum class ESntDistrict : uint8
{
	Downtown = 0,
	Civic = 1,
	Commercial = 2,
	Residential = 3,
	Industrial = 4,
	Slum = 5
};
