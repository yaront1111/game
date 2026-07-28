// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "StrategyHUD.h"
#include "SntCityHUD.generated.h"

class USntCityHUDWidget;
class USntBuildingInspectorViewModel;
class USntUIModelSubsystem;
class AStrategyPlayerController;
class USoundBase;

/** Selection-change audio cue the HUD should emit on a selection transition. */
enum class ESntSelectionCueEvent : uint8
{
	None,
	Select,
	Deselect
};

/**
 * Phase-1 city HUD shell. Extends AStrategyHUD to reuse its DrawRect marquee
 * box-select, but spawns WBP_CityHUD (USntCityHUDWidget) instead of the Strategy
 * count widget and drives a read-only building inspector for the selected entity.
 *
 * Two deliberate base-skipping overrides (call the grandparent AHUD, not Super):
 *  - BeginPlay calls AHUD::BeginPlay() (NOT AStrategyHUD::BeginPlay, which
 *    CreateWidget+check()s a UStrategyUI this HUD does not use) and creates
 *    WBP_CityHUD + the inspector view-model.
 *  - DrawHUD calls AHUD::DrawHUD() (NOT AStrategyHUD::DrawHUD) so this HUD draws its
 *    OWN selection overlay - each selected building's record display name (FText) -
 *    instead of the base's generic per-unit "Selected" label, then re-emits the
 *    marquee. Every label drawn is FText/string-table sourced (PRD 27.23).
 *
 * Pure presentation, read-only via the Query seam (P1-010): the selected building's
 * FSntEntityId is obtained from the selectable's USntWorldBindingComponent
 * (GetRuntimeId - the id only, never its display state) and the displayed values are
 * resolved THROUGH USntUIModelSubsystem::QueryBuildingView (the registry query API),
 * never from the ASntBuilding Actor, its binding component's record, or the registry
 * arrays. The HUD never mutates a registry or submits a command; the seam keeps the
 * later Command -> Event pipeline open.
 */
UCLASS(abstract)
class SENTINAL_API ASntCityHUD : public AStrategyHUD
{
	GENERATED_BODY()

public:
	ASntCityHUD();

	virtual void BeginPlay() override;

	/** World-free routing of the select/deselect cue from the previous vs new single-selection.
	 *  Static + pure so it is unit-testable without a HUD, PC, or world (mirrors ComputeHoverTransition). */
	static ESntSelectionCueEvent ResolveSelectionCue(
		bool bPrevHadSingle, const AActor* PrevActor, bool bNewHasSingle, const AActor* NewActor);

	/** Read-only accessors for the headless CDO test (data-driven cue defaults set in the ctor). */
	const USoundBase* GetSelectCueSound() const { return SelectCueSound; }
	const USoundBase* GetDeselectCueSound() const { return DeselectCueSound; }

protected:
	virtual void DrawHUD() override;

	/** WBP_CityHUD class to spawn. */
	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<USntCityHUDWidget> CityHUDWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<USntCityHUDWidget> CityHUDWidget;

	/** Read-only inspector view-model; refreshed from the selected building via the query seam. */
	UPROPERTY(Transient)
	TObjectPtr<USntBuildingInspectorViewModel> InspectorViewModel;

	/** Cue played when a single building becomes the new selection (data-driven; ctor sets the default). */
	UPROPERTY(EditAnywhere, Category = "Audio")
	TObjectPtr<USoundBase> SelectCueSound;

	/** Cue played when the selection is cleared. */
	UPROPERTY(EditAnywhere, Category = "Audio")
	TObjectPtr<USoundBase> DeselectCueSound;

private:
	/** Push the selected-entity inspector (single building) or clear it, change-guarded. */
	void UpdateSelectionSummary(AStrategyPlayerController* PC);

	/** Play the null-guarded 2D cue for a resolved selection-cue event (no-op for None/missing asset). */
	void PlaySelectionCue(ESntSelectionCueEvent Event);

	/**
	 * Push the authoritative clock's read-only snapshot into the top bar. Reads ONLY through
	 * USntUIModelSubsystem::QuerySimClockView — this HUD never looks up USntSimulationSubsystem, holds a
	 * clock reference, or calls a clock setter (authority rail). Null-safe and pause-safe.
	 */
	void UpdateClockDisplay();

	/** Cached read-only UI query seam (the owning GameInstance's USntUIModelSubsystem). */
	TWeakObjectPtr<USntUIModelSubsystem> UIModel;

	/**
	 * Change-guard so the per-frame DrawHUD only re-pushes the inspector when the selected
	 * entity actually changes. Keyed on the selected Actor (always unique) rather than the
	 * record's StableWorldEntityKey, which may be NAME_None and would otherwise collide.
	 */
	TWeakObjectPtr<AActor> LastSummaryActor;
	bool bLastHadSelection = false;
};
