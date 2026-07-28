// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Simulation/SntBuildingRecord.h"
#include "SntCoreTypes.h"
#include "SntEntityId.h"
#include "SntWorldBindingComponent.generated.h"

class USntSimulationSubsystem;
struct FSntVehicleRecord;

/**
 * Presentation-world binding from an Actor to an authoritative simulation record.
 *
 * The component stores authored representation metadata plus a transient runtime id.
 * It resolves/queries records on stream-in and never owns gameplay state; EndPlay
 * clears the runtime id but NEVER unregisters the record.
 */
UCLASS(ClassGroup = (Sentinal), meta = (BlueprintSpawnableComponent))
class SENTINAL_API USntWorldBindingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USntWorldBindingComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void SetStableWorldEntityKey(FName InStableWorldEntityKey);
	FName GetStableWorldEntityKey() const;
	void SetEntityKind(ESntEntityKind InEntityKind);
	void SetBuildingDistrict(ESntDistrict InDistrict);
	FSntEntityId GetRuntimeId() const;

	/** Bound building record (valid only when EntityKind == Building). */
	const FSntBuildingRecord* GetBoundRecord() const;
	/** Bound vehicle record (valid only when EntityKind == Vehicle). */
	const FSntVehicleRecord* GetBoundVehicleRecord() const;

	/** Extractable seams for a future USntWorldRepresentationSubsystem. */
	static FSntEntityId ResolveOrRegisterBuilding(
		USntSimulationSubsystem& SimulationSubsystem,
		FName StableWorldEntityKey,
		const FTransform& OwnerTransform,
		ESntDistrict District = ESntDistrict::Downtown);

	static FSntEntityId ResolveOrRegisterVehicle(
		USntSimulationSubsystem& SimulationSubsystem,
		FName StableWorldEntityKey,
		const FTransform& OwnerTransform);

protected:
	UPROPERTY(EditAnywhere, Category = "Sentinal|Binding")
	ESntEntityKind EntityKind = ESntEntityKind::Building;

	UPROPERTY(EditAnywhere, Category = "Sentinal|Binding")
	FName StableWorldEntityKey;

private:
	void BindToSimulation();

	ESntDistrict BuildingDistrict = ESntDistrict::Downtown;
	FSntEntityId RuntimeId;
};
