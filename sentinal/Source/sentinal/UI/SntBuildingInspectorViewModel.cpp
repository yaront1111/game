// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntBuildingInspectorViewModel.h"

#include "SntUIModelSubsystem.h"

void USntBuildingInspectorViewModel::Initialize(USntUIModelSubsystem* InUIModel)
{
	UIModel = InUIModel;
}

void USntBuildingInspectorViewModel::RefreshFromSelection(const FSntEntityId SelectedId)
{
	const USntUIModelSubsystem* Model = UIModel.Get();
	if (Model == nullptr)
	{
		CurrentView = FSntBuildingInspectorView();
		return;
	}

	// QueryBuildingView resets OutView and fills it on success / leaves it invalid otherwise,
	// so CurrentView ends up valid for a known building and cleared for invalid/unknown ids.
	Model->QueryBuildingView(SelectedId, CurrentView);
}

void USntBuildingInspectorViewModel::Clear()
{
	CurrentView = FSntBuildingInspectorView();
}
