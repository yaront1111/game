// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntUIModelSubsystem.h"

#include "Engine/GameInstance.h"
#include "SntBuildingRecord.h"
#include "SntSimulationSubsystem.h"
#include "SntVehicleRecord.h"

bool USntUIModelSubsystem::QueryBuildingView(const FSntEntityId Id, FSntBuildingInspectorView& OutView) const
{
	OutView = FSntBuildingInspectorView();

	if (!Id.IsValid())
	{
		return false;
	}

	const UGameInstance* OwningGameInstance = GetGameInstance();
	const USntSimulationSubsystem* Simulation =
		OwningGameInstance != nullptr ? OwningGameInstance->GetSubsystem<USntSimulationSubsystem>() : nullptr;
	if (Simulation == nullptr)
	{
		return false;
	}

	// Ids are globally unique (the building + vehicle registries share one central allocator),
	// so an id resolves a building OR a vehicle, never both. Resolve into a by-value view
	// immediately; the const pointer never escapes and this read path performs no mutation.
	// (Method name retained from P1-010; it now surfaces any selectable city entity.)
	if (const FSntBuildingRecord* Building = Simulation->FindBuilding(Id))
	{
		OutView = FSntBuildingInspectorView::FromRecord(*Building, Id);
		return true;
	}
	if (const FSntVehicleRecord* Vehicle = Simulation->FindVehicle(Id))
	{
		OutView = FSntBuildingInspectorView::FromVehicleRecord(*Vehicle, Id);
		return true;
	}
	return false;
}
