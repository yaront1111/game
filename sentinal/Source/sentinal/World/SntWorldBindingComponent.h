// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Simulation/SntBuildingRecord.h"
#include "SntEntityId.h"
#include "SntWorldBindingComponent.generated.h"

class USntSimulationSubsystem;
struct FSntVehicleRecord;

/** Which authoritative registry this representation binds to on stream-in. */
UENUM(BlueprintType)
enum class ESntWorldEntityKind : uint8
{
	Building = 0,
	Vehicle = 1
};

/**
 * Presentation-world binding from an Actor to an authoritative simulation record.
 *
 * The component stores only an authored stable key, an entity kind, and a transient
 * runtime id. It resolves/queries records on stream-in and never owns gameplay state;
 * EndPlay clears the runtime id but NEVER unregisters the record.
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
	void SetEntityKind(ESntWorldEntityKind InEntityKind);
	FSntEntityId GetRuntimeId() const;

	/** Bound building record (valid only when EntityKind == Building). */
	const FSntBuildingRecord* GetBoundRecord() const;
	/** Bound vehicle record (valid only when EntityKind == Vehicle). */
	const FSntVehicleRecord* GetBoundVehicleRecord() const;

	/** Extractable seams for a future USntWorldRepresentationSubsystem. */
	static FSntEntityId ResolveOrRegisterBuilding(
		USntSimulationSubsystem& SimulationSubsystem,
		FName StableWorldEntityKey,
		const FTransform& OwnerTransform);

	static FSntEntityId ResolveOrRegisterVehicle(
		USntSimulationSubsystem& SimulationSubsystem,
		FName StableWorldEntityKey,
		const FTransform& OwnerTransform);

protected:
	UPROPERTY(EditAnywhere, Category = "Sentinal|Binding")
	ESntWorldEntityKind EntityKind = ESntWorldEntityKind::Building;

	UPROPERTY(EditAnywhere, Category = "Sentinal|Binding")
	FName StableWorldEntityKey;

private:
	void BindToSimulation();

	FSntEntityId RuntimeId;
};
