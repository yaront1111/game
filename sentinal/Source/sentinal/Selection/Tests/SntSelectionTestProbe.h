// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SntSelectable.h"
#include "SntSelectionTestProbe.generated.h"

/**
 * Transient UObject probe used only by automation tests.
 *
 * UCLASS types cannot live inside SntSelectionTest.cpp because UnrealHeaderTool
 * scans headers only, so this harmless transient test type sits beside the
 * automation test and implements the real ISntSelectable contract.
 */
UCLASS(Transient)
class USntSelectableProbe : public UObject, public ISntSelectable
{
	GENERATED_BODY()

public:
	virtual void OnSntSelected() override { ++SelectedCount; }
	virtual void OnSntDeselected() override { ++DeselectedCount; }
	virtual void OnSntHovered() override { ++HoveredCount; }
	virtual void OnSntUnhovered() override { ++UnhoveredCount; }

	TScriptInterface<ISntSelectable> AsSelectable()
	{
		TScriptInterface<ISntSelectable> Interface;
		Interface.SetObject(this);
		Interface.SetInterface(this);
		return Interface;
	}

	void ResetCounters()
	{
		SelectedCount = 0;
		DeselectedCount = 0;
		HoveredCount = 0;
		UnhoveredCount = 0;
	}

	int32 SelectedCount = 0;
	int32 DeselectedCount = 0;
	int32 HoveredCount = 0;
	int32 UnhoveredCount = 0;
};
