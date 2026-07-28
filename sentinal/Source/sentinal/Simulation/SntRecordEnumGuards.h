// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "SntBuildingTypes.h"
#include "SntVehicleRecord.h"

/**
 * Reflection-free archive guards for authored record enums.
 *
 * UEnum::IsValidEnumValue includes UHT's synthetic _MAX entry, so it would accept corrupt bytes
 * BuildingStatus=4, District=6, or VehicleStatus=3. Explicit switches accept only authored values;
 * no default label means adding an enumerator remains visible to compiler diagnostics and tests.
 */
namespace SntRecordEnumGuards
{
inline bool IsAuthoredValue(ESntBuildingStatus Value)
{
	switch (Value)
	{
	case ESntBuildingStatus::Unknown:
	case ESntBuildingStatus::Active:
	case ESntBuildingStatus::Damaged:
	case ESntBuildingStatus::Destroyed:
		return true;
	}
	return false;
}

inline bool IsAuthoredValue(ESntDistrict Value)
{
	switch (Value)
	{
	case ESntDistrict::Downtown:
	case ESntDistrict::Civic:
	case ESntDistrict::Commercial:
	case ESntDistrict::Residential:
	case ESntDistrict::Industrial:
	case ESntDistrict::Slum:
		return true;
	}
	return false;
}

inline bool IsAuthoredValue(ESntVehicleStatus Value)
{
	switch (Value)
	{
	case ESntVehicleStatus::Inactive:
	case ESntVehicleStatus::Roaming:
	case ESntVehicleStatus::Stopped:
		return true;
	}
	return false;
}
}
