// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SntCityHUDWidget.generated.h"

struct FSntBuildingRecord;
struct FSntBuildingInspectorView;
class UTextBlock;
class UCanvasPanel;
class UBorder;
class USntBuildingInspectorWidget;

/**
 * Read-only view-model for the selected-entity summary (P1-009). Retained because the
 * P1-009 summary test + the world-space overlay resolver use it; the selected-entity
 * panel itself is now the embedded building inspector (P1-010).
 */
USTRUCT(BlueprintType)
struct FSntSelectionSummary
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Sentinal|HUD")
	FText DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Sentinal|HUD")
	FText TypeText;

	UPROPERTY(BlueprintReadOnly, Category = "Sentinal|HUD")
	FText StatusText;

	UPROPERTY(BlueprintReadOnly, Category = "Sentinal|HUD")
	bool bHasSelection = false;
};

/**
 * Phase-1 city HUD widget base (pure view). The layout is built in C++ in
 * RebuildWidget (the MCP toolsets expose no UMG widget-tree authoring), so
 * WBP_CityHUD is a thin reparent-only Widget Blueprint. It hosts a persistent top
 * bar (clock/speed, credits, alert-count) and embeds the building inspector
 * (WBP_BuildingInspector / USntBuildingInspectorWidget) in the selected-entity area
 * (P1-010). Holds NO authoritative data; the whole widget is HitTestInvisible so it
 * never blocks world clicks / box-select.
 */
UCLASS(abstract)
class SENTINAL_API USntCityHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * Pure: derive an FText summary from a building record (P1-009 resolver, ST_CityHUD).
	 * Used by the P1-009 headless summary test; kept as a UMG-free, headless-testable mapper.
	 */
	static FSntSelectionSummary BuildSummaryFromRecord(const FSntBuildingRecord& Record);

	/** Resolve a top-bar placeholder value (FText) from the ST_CityHUD string table. */
	static FText GetPlaceholderText(FName Key);

	/** Top-bar placeholders (FText pushed by the HUD; Phase-2 clock/economy/alert systems push live values here). */
	UFUNCTION(BlueprintCallable, Category = "Sentinal|HUD")
	void SetClockSpeedText(const FText& Text);

	UFUNCTION(BlueprintCallable, Category = "Sentinal|HUD")
	void SetCreditsText(const FText& Text);

	UFUNCTION(BlueprintCallable, Category = "Sentinal|HUD")
	void SetAlertCountText(const FText& Text);

	/** Selected-entity area: show the building inspector populated from a resolved view, or hide it. */
	void SetInspectorView(const FSntBuildingInspectorView& View);
	void ClearInspector();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	/** WBP_BuildingInspector class to embed in the selected-entity area. */
	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<USntBuildingInspectorWidget> InspectorWidgetClass;

private:
	void BuildLayout();
	void BuildTopBar(UCanvasPanel& Root);
	void BuildInspectorSlot(UCanvasPanel& Root);

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ClockSpeedText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CreditsText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> AlertCountText;

	/** Glass backing panel behind the top bar (style only; inherits the HUD's HitTestInvisible). */
	UPROPERTY(Transient)
	TObjectPtr<UBorder> TopBarPanel;

	UPROPERTY(Transient)
	TObjectPtr<USntBuildingInspectorWidget> InspectorWidget;
};
