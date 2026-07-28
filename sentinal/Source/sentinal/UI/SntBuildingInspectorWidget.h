// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SntBuildingInspectorWidget.generated.h"

struct FSntBuildingInspectorView;
class UHorizontalBox;
class UTextBlock;

/**
 * Read-only building inspector panel. Like the rest of the city HUD it builds its
 * layout in C++ (RebuildWidget) because the MCP toolsets expose no UMG widget-tree
 * authoring, so WBP_BuildingInspector is a thin reparent-only Widget Blueprint. The
 * widget is a dumb view: it renders an already-resolved FSntBuildingInspectorView
 * pushed by the HUD and never reads records, the registry, or Actor state itself.
 */
UCLASS(abstract)
class SENTINAL_API USntBuildingInspectorWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Populate the inspector from a resolved view and show it. */
	void SetView(const FSntBuildingInspectorView& View);

	/** Empty the fields and hide the inspector. */
	void ClearView();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void BuildLayout();

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TypeText;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> DistrictRow;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DistrictText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StatusText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DebugIdText;
};
