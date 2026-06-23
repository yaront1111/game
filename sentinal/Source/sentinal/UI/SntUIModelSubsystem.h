// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SntBuildingInspectorView.h"
#include "SntEntityId.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SntUIModelSubsystem.generated.h"

/**
 * Read-only UI query seam (the Query side of the Command -> Event model). UI code
 * and view-models read building presentation views THROUGH this subsystem and never
 * touch USntSimulationSubsystem's registry arrays directly, preserving the
 * Simulation -> UI layering. Phase-1 is query-only; Command-submission methods can
 * attach to this same subsystem later without a rewrite (no seam is foreclosed).
 */
UCLASS()
class SENTINAL_API USntUIModelSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * Resolve a building's read-only presentation view by entity id. Returns false
	 * (and an invalid OutView) when the id is invalid or no record exists. Copies by
	 * value - no pointer into registry storage escapes, and the registry is not mutated.
	 */
	bool QueryBuildingView(FSntEntityId Id, FSntBuildingInspectorView& OutView) const;
};
