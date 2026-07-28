// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SntBuildingTypes.h"
#include "SntEntityId.h"
#include "SntBuildingRecord.generated.h"

/**
 * Plain-data authoritative building record seed.
 *
 * Records live in the simulation registry, not on ASntBuilding Actors. The
 * display name is a string-table key resolved by view-model/UI code later.
 */
USTRUCT(BlueprintType)
struct SENTINAL_API FSntBuildingRecord
{
	GENERATED_BODY()

	FSntEntityId Id;
	FName DefinitionTag = NAME_None;
	FName DisplayNameKey = NAME_None;
	FTransform Transform = FTransform::Identity;
	FName StableWorldEntityKey = NAME_None;
	ESntBuildingStatus Status = ESntBuildingStatus::Unknown;
	ESntDistrict District = ESntDistrict::Downtown;
};
