// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SntEntityId.h"
#include "SntBuildingInspectorView.generated.h"

struct FSntBuildingRecord;
struct FSntVehicleRecord;

/**
 * Read-only, by-value presentation snapshot of a building for the inspector.
 *
 * This is the copy boundary between the simulation and the UI: it carries only
 * resolved FText (never an FSntBuildingRecord pointer into registry storage), so a
 * view-model can hold it across frames without aliasing authoritative state.
 */
USTRUCT(BlueprintType)
struct FSntBuildingInspectorView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Sentinal|UI")
	bool bValid = false;

	UPROPERTY(BlueprintReadOnly, Category = "Sentinal|UI")
	FText DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Sentinal|UI")
	FText TypeText;

	UPROPERTY(BlueprintReadOnly, Category = "Sentinal|UI")
	FText DistrictText;

	UPROPERTY(BlueprintReadOnly, Category = "Sentinal|UI")
	FText StatusText;

	/** Human-readable entity id - presentation/debug only, never a database key. */
	UPROPERTY(BlueprintReadOnly, Category = "Sentinal|UI")
	FText DebugIdText;

	/**
	 * Project an authoritative building record into a by-value presentation view,
	 * resolving every field to FText (display name via the ST_CityHUD string table).
	 * Pure + UMG-free so it is unit-testable headless.
	 */
	static FSntBuildingInspectorView FromRecord(const FSntBuildingRecord& Record, FSntEntityId Id);

	/** Project an ambient-vehicle record into the same by-value presentation view. */
	static FSntBuildingInspectorView FromVehicleRecord(const FSntVehicleRecord& Record, FSntEntityId Id);

	/** Resolve a machine definition tag to a player-facing type name, never the raw tag. */
	static FText ResolveTypeText(FName DefinitionTag);

	/**
	 * Resolve an ST_CityHUD string-table key to FText with an explicit fallback. Shared by
	 * FromRecord and the inspector widget (field labels) so all HUD text comes from one table.
	 */
	static FText ResolveCityHudText(FName Key, const FText& Fallback);
};
