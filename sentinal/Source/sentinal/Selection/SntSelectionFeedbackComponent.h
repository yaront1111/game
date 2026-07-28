// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "SntSelectionFeedbackComponent.generated.h"

class UMaterialInterface;
class UStaticMesh;

/**
 * Shared, NON-DESTRUCTIVE selection/hover indicator for city-shell selectables.
 *
 * Buildings (ASntSelectableActor : AActor) and vehicles (ASntVehicle : ACharacter)
 * are disjoint hierarchies that both implement ISntSelectable, so the shared
 * indicator is a reusable component both compose - never a base-actor method. The
 * component IS a ground glow-ring mesh (a UStaticMeshComponent in its own right):
 * it toggles its own visibility/material from the presentation selection+hover
 * bools and NEVER calls SetMaterial on the owner's mesh. Because the ring lives on
 * a separate component/channel, it does not fight RebuildVisual (which reassigns
 * the owner mesh slot-0 every OnConstruction) - a rebuild cannot clear it.
 *
 * Presentation only: it reflects the bools it is told via SetSelected/SetHovered;
 * it never reads a record or the selection set, and is never authoritative. The
 * ring is NoCollision + bCanEverAffectNavigation=false so it cannot corrupt the
 * navmesh or be picked by gameplay traces.
 */
UCLASS(ClassGroup = (Sentinal), meta = (BlueprintSpawnableComponent))
class SENTINAL_API USntSelectionFeedbackComponent : public UStaticMeshComponent
{
	GENERATED_BODY()

public:
	USntSelectionFeedbackComponent();

	/** Drive the indicator from presentation selection state. Selected outranks hover. */
	void SetSelected(bool bInSelected);

	/** Drive the indicator from presentation hover state. */
	void SetHovered(bool bInHovered);

	/** Read-only presentation state, exposed for headless tests / view-models. */
	bool IsSelected() const { return bSelected; }
	bool IsHovered() const { return bHovered; }

	/** True when the ring should be (and is set) visible: selected || hovered. */
	bool IsIndicatorVisible() const { return bSelected || bHovered; }

	/**
	 * Optional owner-supplied feedback materials. Non-null entries override the
	 * component's CDO-default glow materials, so an owner's existing
	 * SelectionFeedbackMaterial/HoverFeedbackMaterial fields (H-3.1) keep feeding
	 * the indicator. Call before BeginPlay (e.g. in the owner constructor).
	 */
	void ConfigureMaterials(UMaterialInterface* InSelectedMaterial, UMaterialInterface* InHoverMaterial);

protected:
	virtual void BeginPlay() override;

private:
	/** One-shot: re-parent to the owner root, size the ring from owner bounds. */
	void EnsureRingBuilt();

	/** Apply the current select/hover bools to ring visibility + material. */
	void RefreshIndicator();

	/** Source mesh for the ground ring (CDO default: SM_CircularGlow). */
	UPROPERTY(EditAnywhere, Category = "Sentinal|Selection")
	TObjectPtr<UStaticMesh> RingMesh;

	/** Base glow material when selected (CDO default: M_SimpleGlow). */
	UPROPERTY(EditAnywhere, Category = "Sentinal|Selection")
	TObjectPtr<UMaterialInterface> SelectedMaterial;

	/** Base glow material when hovered only (CDO default: M_GradientGlow). */
	UPROPERTY(EditAnywhere, Category = "Sentinal|Selection")
	TObjectPtr<UMaterialInterface> HoverMaterial;

	/** Ring radius = max(owner footprint half-extent) * this. */
	UPROPERTY(EditAnywhere, Category = "Sentinal|Selection", meta = (ClampMin = "0.1"))
	float RingRadiusScale = 1.25f;

	/** Lift the ring this many cm above the owner base to avoid z-fighting. */
	UPROPERTY(EditAnywhere, Category = "Sentinal|Selection")
	float RingGroundOffset = 6.0f;

	/**
	 * Hover-only ring scale (< 1) so SELECTED reads more prominent than HOVER. The
	 * JumpPad glow materials (M_SimpleGlow / M_GradientGlow) are NON-parameterized
	 * (verified via MaterialTools.get_expressions), so a runtime emissive tint is
	 * impossible. Selected vs hover instead differ by (a) base material — selected =
	 * the solid SelectedMaterial, hover = the softer gradient HoverMaterial — AND
	 * (b) this size step, which is param-free and guaranteed visible.
	 */
	UPROPERTY(EditAnywhere, Category = "Sentinal|Selection", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float HoverRingScale = 0.8f;

	/** Base ring relative scale from owner bounds; RefreshIndicator applies the state step. */
	double BaseRingScaleXY = 1.0;

	bool bSelected = false;
	bool bHovered = false;
	bool bRingBuilt = false;
};
