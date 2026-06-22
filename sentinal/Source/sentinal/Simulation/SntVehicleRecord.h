// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SntEntityId.h"
#include "SntVehicleRecord.generated.h"

/**
 * Minimal Phase-1 ambient-vehicle status. Presentation/debug only - deeper route,
 * cargo, and traffic systems arrive in later phases.
 */
UENUM(BlueprintType)
enum class ESntVehicleStatus : uint8
{
	Inactive = 0,
	Roaming = 1,
	Stopped = 2
};

/**
 * Plain-data authoritative vehicle record seed. Mirrors FSntBuildingRecord: records
 * live in the simulation registry (id-indexed array), never on the ASntVehicle Actor.
 * The display name is a string-table key resolved by view-model/UI code.
 */
USTRUCT(BlueprintType)
struct SENTINAL_API FSntVehicleRecord
{
	GENERATED_BODY()

	FSntEntityId Id;
	FName DefinitionTag = NAME_None;
	FName DisplayNameKey = NAME_None;
	FTransform Transform = FTransform::Identity;
	FName StableWorldEntityKey = NAME_None;
	ESntVehicleStatus Status = ESntVehicleStatus::Inactive;
};
