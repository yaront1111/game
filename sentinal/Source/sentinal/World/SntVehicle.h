// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "StrategyUnit.h"
#include "SntVehicle.generated.h"

class USntWorldBindingComponent;
class UStaticMeshComponent;
struct FSntVehicleRecord;

/**
 * Selectable, record-backed ambient vehicle representation.
 *
 * Derives AStrategyUnit (ACharacter) to reuse the proven NavMesh + EQS movement loop
 * (MoveToLocation -> AIController->MoveTo -> OnMoveCompleted) and the ISntSelectable
 * selection contract, so vehicles are AI-possessable, path-following, and selectable
 * through the shared selection path with minimal new code. A USntWorldBindingComponent
 * (EntityKind = Vehicle) registers/queries the authoritative FSntVehicleRecord on
 * BeginPlay. This Actor owns NO persistent state - read display fields from the record
 * via the registry, never from the Actor; the roam loop is driven by ASntVehicleSpawner.
 */
UCLASS(abstract)
class SENTINAL_API ASntVehicle : public AStrategyUnit
{
	GENERATED_BODY()

public:
	ASntVehicle();

	USntWorldBindingComponent* GetWorldBindingComponent() const { return WorldBindingComponent; }

	/** Read-only bound vehicle record via the registry (never local Actor state). */
	const FSntVehicleRecord* GetBoundVehicleRecord() const;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sentinal|Binding")
	TObjectPtr<USntWorldBindingComponent> WorldBindingComponent;

	/** Greybox body (a box scaled like a car) so ambient vehicles are visible in PIE. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sentinal|Visual")
	TObjectPtr<UStaticMeshComponent> BodyMesh;
};
