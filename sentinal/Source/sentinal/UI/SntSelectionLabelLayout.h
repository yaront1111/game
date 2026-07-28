// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/**
 * Pure, world/canvas-free layout math for the selected-entity world labels (H-4.2).
 *
 * Deliberately lives OUTSIDE ASntCityHUD so the testable label-placement logic is
 * collision-isolated from the HUD's DrawHUD/audio code and unit-testable with no HUD,
 * UCanvas, or UWorld. Every function is deterministic and side-effect-free
 * (DeOverlapAnchorsByY mutates only its in/out array's Y components). Anchors are
 * screen-space pixel coordinates (FVector2D), where +Y points DOWN the screen.
 *
 * Non-UObject by design: no reflection is needed and a plain struct keeps the math
 * trivially testable. The Snt prefix marks it as project (not template) code.
 */
struct FSntSelectionLabelLayout
{
	/**
	 * True when there are more individual labels than we want to draw, so the caller should
	 * collapse the selection to a single count badge instead. Strict greater-than: exactly
	 * MaxIndividual labels still draw individually.
	 */
	static bool ShouldCollapseToBadge(int32 NumLabels, int32 MaxIndividual);

	/**
	 * Push overlapping anchors downward (increasing Y) so no two are within MinVerticalGap
	 * of each other vertically. Anchors are visited in ascending-Y order, but the array is
	 * NOT reordered and X is preserved — so the caller's label<->anchor correspondence (by
	 * index) survives the pass; only Y values change. No-op for <2 anchors or a non-positive gap.
	 */
	static void DeOverlapAnchorsByY(TArray<FVector2D>& InOutAnchors, double MinVerticalGap);

	/** Component-wise average of the anchors (the count-badge position); ZeroVector if empty. */
	static FVector2D CentroidAnchor(const TArray<FVector2D>& Anchors);
};
