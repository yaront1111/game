// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntSelectionLabelLayout.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntSelectionLabelLayoutTest,
	"Sentinal.UI.SelectionLabelLayout.CollapseDeOverlapCentroid",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntSelectionLabelLayoutTest::RunTest(const FString& Parameters)
{
	// FVector2D is double-based under LWC, so all comparisons use the double TestEqual overload
	// with an explicit tolerance (mem:gotcha-ue-automation-test-float-double-tolerance).
	const double Tol = 1.e-6;

	// --- ShouldCollapseToBadge: strict greater-than (boundary-sensitive, mutation-resistant). ---
	TestTrue(TEXT("7 > 6 collapses"), FSntSelectionLabelLayout::ShouldCollapseToBadge(7, 6));
	TestFalse(TEXT("6 == 6 does NOT collapse (boundary)"), FSntSelectionLabelLayout::ShouldCollapseToBadge(6, 6));
	TestFalse(TEXT("0 < 6 does NOT collapse"), FSntSelectionLabelLayout::ShouldCollapseToBadge(0, 6));
	TestTrue(TEXT("8 > 6 collapses (above boundary)"), FSntSelectionLabelLayout::ShouldCollapseToBadge(8, 6));

	// --- DeOverlapAnchorsByY: three anchors sharing a Y => no two overlap, X preserved, order kept. ---
	{
		const double Gap = 20.0;
		TArray<FVector2D> Anchors;
		Anchors.Add(FVector2D(5.0, 100.0));
		Anchors.Add(FVector2D(15.0, 100.0));
		Anchors.Add(FVector2D(25.0, 100.0));
		FSntSelectionLabelLayout::DeOverlapAnchorsByY(Anchors, Gap);

		// X preserved per index (array order intact, so label<->anchor correspondence survives).
		TestEqual(TEXT("X[0] preserved"), Anchors[0].X, 5.0, Tol);
		TestEqual(TEXT("X[1] preserved"), Anchors[1].X, 15.0, Tol);
		TestEqual(TEXT("X[2] preserved"), Anchors[2].X, 25.0, Tol);

		// No two anchors overlap vertically: sort the resulting Ys and check consecutive gaps.
		TArray<double> Ys;
		for (const FVector2D& Anchor : Anchors)
		{
			Ys.Add(Anchor.Y);
		}
		Ys.Sort();
		TestTrue(TEXT("gap 0->1 >= MinVerticalGap"), (Ys[1] - Ys[0]) >= Gap - Tol);
		TestTrue(TEXT("gap 1->2 >= MinVerticalGap"), (Ys[2] - Ys[1]) >= Gap - Tol);

		// The lowest (smallest-Y) anchor stays put — nothing above it to push it down.
		TestEqual(TEXT("lowest Y unchanged"), Ys[0], 100.0, Tol);
		// Tightest legal packing: exactly one gap each => 100, 120, 140.
		TestEqual(TEXT("middle Y is one gap below lowest"), Ys[1], 120.0, Tol);
		TestEqual(TEXT("top Y is two gaps below lowest"), Ys[2], 140.0, Tol);
	}

	// --- DeOverlapAnchorsByY: already-separated anchors are left untouched. ---
	{
		TArray<FVector2D> Anchors;
		Anchors.Add(FVector2D(0.0, 0.0));
		Anchors.Add(FVector2D(0.0, 50.0));
		FSntSelectionLabelLayout::DeOverlapAnchorsByY(Anchors, 10.0);
		TestEqual(TEXT("separated Y[0] unchanged"), Anchors[0].Y, 0.0, Tol);
		TestEqual(TEXT("separated Y[1] unchanged"), Anchors[1].Y, 50.0, Tol);
	}

	// --- DeOverlapAnchorsByY: a non-positive gap is a no-op (defensive). ---
	{
		TArray<FVector2D> Anchors;
		Anchors.Add(FVector2D(1.0, 7.0));
		Anchors.Add(FVector2D(2.0, 7.0));
		FSntSelectionLabelLayout::DeOverlapAnchorsByY(Anchors, 0.0);
		TestEqual(TEXT("zero-gap leaves Y[0]"), Anchors[0].Y, 7.0, Tol);
		TestEqual(TEXT("zero-gap leaves Y[1]"), Anchors[1].Y, 7.0, Tol);
	}

	// --- CentroidAnchor: component-wise average; empty => ZeroVector. ---
	{
		TArray<FVector2D> Anchors;
		Anchors.Add(FVector2D(0.0, 0.0));
		Anchors.Add(FVector2D(10.0, 0.0));
		Anchors.Add(FVector2D(20.0, 0.0));
		const FVector2D Centroid = FSntSelectionLabelLayout::CentroidAnchor(Anchors);
		TestEqual(TEXT("centroid X == 10"), Centroid.X, 10.0, Tol);
		TestEqual(TEXT("centroid Y == 0"), Centroid.Y, 0.0, Tol);

		const FVector2D Empty = FSntSelectionLabelLayout::CentroidAnchor(TArray<FVector2D>());
		TestEqual(TEXT("empty centroid X == 0 (ZeroVector)"), Empty.X, 0.0, Tol);
		TestEqual(TEXT("empty centroid Y == 0 (ZeroVector)"), Empty.Y, 0.0, Tol);
	}

	// --- CentroidAnchor: averages both components, not just X (mutation-resistant). ---
	{
		TArray<FVector2D> Anchors;
		Anchors.Add(FVector2D(0.0, 4.0));
		Anchors.Add(FVector2D(8.0, 12.0));
		const FVector2D Centroid = FSntSelectionLabelLayout::CentroidAnchor(Anchors);
		TestEqual(TEXT("centroid X == 4"), Centroid.X, 4.0, Tol);
		TestEqual(TEXT("centroid Y == 8"), Centroid.Y, 8.0, Tol);
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
