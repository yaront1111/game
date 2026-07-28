// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Simulation/SntBuildingTypes.h"
#include "SntSelectableActor.h"
#include "SntBuilding.generated.h"

class USntWorldBindingComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class USceneComponent;

/**
 * Selectable building representation bound to an authoritative record.
 *
 * The greybox silhouette (podium + setback tower + parapet + a district roof
 * feature) is composed in C++ from the authored shape parameters, so the look
 * lives in reviewable source rather than a hand-authored Blueprint graph.
 * This Actor owns no persistent building state; query `WorldBindingComponent`
 * for the record id and then read the simulation registry.
 */
UCLASS(Blueprintable)
class SENTINAL_API ASntBuilding : public ASntSelectableActor
{
	GENERATED_BODY()

public:
	ASntBuilding();

	virtual void OnConstruction(const FTransform& Transform) override;

	USntWorldBindingComponent* GetWorldBindingComponent() const;

	/** Re-derive the silhouette from the current shape parameters. */
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Sentinal|Shape")
	void RebuildVisual();

	/** Saturated, visually-distinct parapet accent color per district, readable from the top-down
	 *  play camera. C++-defined (not asset/per-instance) so it survives a build_city.py regen; static
	 *  and pure so the 6-distinct-identity contract is unit-testable without a world. */
	static FLinearColor DistrictAccent(ESntDistrict In);

	/** Pure, deterministic massing decision: does this building get a second (tapered) setback?
	 *  Keyed by district + height + a Hash01 gate so silhouettes vary within and across districts;
	 *  static + pure so it is unit-testable without a world. Visual-only (never feeds a record). */
	static bool ShouldSecondSetback(ESntDistrict In, float HeightUnits, float SetbackHash);

	/** Deterministic visual-only hash in [0,1); mirrors tools/build_city.py hsh() byte-for-byte so a
	 *  regen reproduces the same silhouettes. Public + static so the mirror is unit-testable. */
	static float Hash01(int32 A, int32 B);

protected:
#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	// --- authored shape parameters (drive the C++ composition) ---
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sentinal|Shape")
	ESntDistrict District = ESntDistrict::Residential;

	/** Total building height in greybox units (1 unit = 100 cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sentinal|Shape", meta = (ClampMin = "1.0"))
	float HeightUnits = 6.0f;

	/** Square footprint edge length in greybox units. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sentinal|Shape", meta = (ClampMin = "1.0"))
	float FootprintUnits = 8.0f;

	/** Deterministic seed for per-building silhouette variation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sentinal|Shape")
	int32 ShapeSeed = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sentinal|Binding")
	TObjectPtr<USntWorldBindingComponent> WorldBindingComponent;

	// Generated silhouette pieces. The inherited root MeshComponent is the podium.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sentinal|Shape")
	TObjectPtr<USceneComponent> PivotRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sentinal|Shape")
	TObjectPtr<UStaticMeshComponent> TowerComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sentinal|Shape")
	TObjectPtr<UStaticMeshComponent> SetbackComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sentinal|Shape")
	TObjectPtr<UStaticMeshComponent> CapComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sentinal|Shape")
	TObjectPtr<UStaticMeshComponent> FeatureComponent;

private:
	UMaterialInterface* FacadeFor(ESntDistrict In) const;

	// Kit references resolved once in the constructor.
	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CylinderMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> RoofMaterial;

	// Facade material instances indexed by ESntDistrict.
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInterface>> FacadeMaterials;

	// Glossy glass curtain-wall used for Downtown towers + tall Commercial (reads as a real tower).
	UPROPERTY()
	TObjectPtr<UMaterialInterface> GlassMaterial;
};
