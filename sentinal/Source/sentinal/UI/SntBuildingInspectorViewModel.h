// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SntBuildingInspectorView.h"
#include "SntEntityId.h"
#include "UObject/Object.h"
#include "SntBuildingInspectorViewModel.generated.h"

class USntUIModelSubsystem;

/**
 * Read-only presentation view-model for the building inspector.
 *
 * Holds a by-value FSntBuildingInspectorView refreshed from the USntUIModelSubsystem
 * query seam and exposes it to UMG via BlueprintPure getters. Pure presentation: it
 * never mutates the registry, never retains a record pointer across frames (the view
 * is copied each refresh), reads ONLY through the query seam (never ASntBuilding /
 * USntWorldBindingComponent display state or USntSimulationSubsystem arrays), and
 * submits no commands in Phase 1. The selecting code supplies the FSntEntityId query
 * key (obtained from the selected ISntSelectable's USntWorldBindingComponent::GetRuntimeId()).
 */
UCLASS(BlueprintType)
class SENTINAL_API USntBuildingInspectorViewModel : public UObject
{
	GENERATED_BODY()

public:
	/** Bind the read-only query seam (the owning GameInstance's USntUIModelSubsystem). */
	void Initialize(USntUIModelSubsystem* InUIModel);

	/** Refresh the inspector from the selected building's entity id (invalid/unknown id clears). */
	void RefreshFromSelection(FSntEntityId SelectedId);

	/** Clear the inspector (no selection / deselect / non-building / multi-select). */
	void Clear();

	UFUNCTION(BlueprintPure, Category = "Sentinal|UI")
	bool HasValidView() const { return CurrentView.bValid; }

	UFUNCTION(BlueprintPure, Category = "Sentinal|UI")
	FText GetDisplayName() const { return CurrentView.DisplayName; }

	UFUNCTION(BlueprintPure, Category = "Sentinal|UI")
	FText GetTypeText() const { return CurrentView.TypeText; }

	UFUNCTION(BlueprintPure, Category = "Sentinal|UI")
	FText GetStatusText() const { return CurrentView.StatusText; }

	UFUNCTION(BlueprintPure, Category = "Sentinal|UI")
	FText GetDebugIdText() const { return CurrentView.DebugIdText; }

	/** Whole resolved view, for the C++ inspector widget to render. */
	const FSntBuildingInspectorView& GetView() const { return CurrentView; }

private:
	TWeakObjectPtr<USntUIModelSubsystem> UIModel;

	FSntBuildingInspectorView CurrentView;
};
