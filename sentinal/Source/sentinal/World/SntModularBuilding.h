// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Simulation/SntBuildingTypes.h"
#include "SntSelectableActor.h"
#include "SntModularBuilding.generated.h"

class USntWorldBindingComponent;
class UStaticMesh;
class UMaterialInterface;
class USceneComponent;
class UHierarchicalInstancedStaticMeshComponent;

/**
 * Record-backed selectable building assembled from the ModularBuildingSet kit.
 *
 * Mirrors ASntBuilding's authority pattern (PivotRoot + inherited MeshComponent as the
 * blocking/selectable brick mass + USntWorldBindingComponent that registers an FSntBuildingRecord
 * on BeginPlay). The kit pieces are placed as HISM instances; instance rotations let one HISM per
 * mesh clad all four faces, so buildings have windows (not blank brick) on every side. Per 600 cm
 * bay: a ground storefront + awning on the street front, stacked 290 cm window floors on all faces,
 * a cornice around the roof, and scattered AC units. The actor's own yaw turns the storefront to
 * face any street.
 */
UCLASS(Blueprintable)
class SENTINAL_API ASntModularBuilding : public ASntSelectableActor
{
	GENERATED_BODY()

public:
	ASntModularBuilding();

	virtual void OnConstruction(const FTransform& Transform) override;

	USntWorldBindingComponent* GetWorldBindingComponent() const { return WorldBindingComponent; }

	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Sentinal|Modular")
	void RebuildVisual();

protected:
#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sentinal|Modular")
	ESntDistrict District = ESntDistrict::Commercial;

	/** Building width in 600 cm bays. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sentinal|Modular", meta = (ClampMin = "1", ClampMax = "10"))
	int32 Bays = 4;

	/** Window storeys above the ground floor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sentinal|Modular", meta = (ClampMin = "1", ClampMax = "6"))
	int32 Floors = 3;

	/** Building depth in 600 cm bays. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sentinal|Modular", meta = (ClampMin = "1", ClampMax = "4"))
	int32 Depth = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sentinal|Modular")
	int32 ShapeSeed = 0;

	/** Ground floor is a storefront row (false = plain brick base, e.g. industrial). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sentinal|Modular")
	bool bHasStorefront = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sentinal|Binding")
	TObjectPtr<USntWorldBindingComponent> WorldBindingComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sentinal|Modular")
	TObjectPtr<USceneComponent> PivotRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sentinal|Modular")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> StoreHISM;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sentinal|Modular")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> UpperHISM;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sentinal|Modular")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> CorniceHISM;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sentinal|Modular")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> AwningHISM;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sentinal|Modular")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> ACHISM;

private:
	static float Hash01(int32 A, int32 B);
	void AddPiece(UHierarchicalInstancedStaticMeshComponent* HISM, float LocalYaw, float X, float Y, float Z);

	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInterface>> BrickMaterials;

	/** Flat (M_FlatCol) base for the per-district roof-cornice accent MID; see RebuildVisual. */
	UPROPERTY()
	TObjectPtr<UMaterialInterface> CorniceAccentBase;
};
