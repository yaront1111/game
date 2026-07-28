// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "StrategyUnit.h"
#include "SntVehicle.generated.h"

class USntWorldBindingComponent;
class UStaticMeshComponent;
class USntSelectionFeedbackComponent;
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

	/** Route selection/hover feedback through the SHARED USntSelectionFeedbackComponent indicator
	 *  (the same one buildings compose, H-3.2) instead of the empty BP_UnitSelected path — giving
	 *  building+vehicle feedback parity through one C++ path (H-3.4 DoD #1/#2). */
	virtual void OnSntSelected() override;
	virtual void OnSntDeselected() override;
	virtual void OnSntHovered() override;
	virtual void OnSntUnhovered() override;

	/** Read-only accessor for the headless parity test. */
	const USntSelectionFeedbackComponent* GetFeedbackComponent() const { return FeedbackComponent; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sentinal|Binding")
	TObjectPtr<USntWorldBindingComponent> WorldBindingComponent;

	/** Greybox body (a box scaled like a car) so ambient vehicles are visible in PIE. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sentinal|Visual")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	/** Shared non-destructive selection/hover indicator — the SAME component buildings compose
	 *  (H-3.2), giving building+vehicle feedback parity through one C++ path (no BP-only path). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sentinal|Selection")
	TObjectPtr<USntSelectionFeedbackComponent> FeedbackComponent;
};
