// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntSelectionLabelLayout.h"

bool FSntSelectionLabelLayout::ShouldCollapseToBadge(const int32 NumLabels, const int32 MaxIndividual)
{
	return NumLabels > MaxIndividual;
}

void FSntSelectionLabelLayout::DeOverlapAnchorsByY(TArray<FVector2D>& InOutAnchors, const double MinVerticalGap)
{
	const int32 Num = InOutAnchors.Num();
	if (Num < 2 || MinVerticalGap <= 0.0)
	{
		return;
	}

	// Visit anchors in ascending-Y order WITHOUT reordering the array, so each label still maps
	// to its anchor by index after the pass. Tie-break equal Y by original index for determinism.
	TArray<int32> Order;
	Order.Reserve(Num);
	for (int32 Index = 0; Index < Num; ++Index)
	{
		Order.Add(Index);
	}
	Order.Sort([&InOutAnchors](const int32 A, const int32 B)
	{
		const double Ya = InOutAnchors[A].Y;
		const double Yb = InOutAnchors[B].Y;
		if (Ya != Yb)
		{
			return Ya < Yb;
		}
		return A < B;
	});

	bool bHavePrevious = false;
	double PreviousY = 0.0;
	for (const int32 Index : Order)
	{
		double& Y = InOutAnchors[Index].Y; // X intentionally untouched.
		if (bHavePrevious && Y < PreviousY + MinVerticalGap)
		{
			Y = PreviousY + MinVerticalGap;
		}
		PreviousY = Y;
		bHavePrevious = true;
	}
}

FVector2D FSntSelectionLabelLayout::CentroidAnchor(const TArray<FVector2D>& Anchors)
{
	if (Anchors.Num() == 0)
	{
		return FVector2D::ZeroVector;
	}

	FVector2D Sum(0.0, 0.0);
	for (const FVector2D& Anchor : Anchors)
	{
		Sum += Anchor;
	}
	return Sum / static_cast<double>(Anchors.Num());
}
