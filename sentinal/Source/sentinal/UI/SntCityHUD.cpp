// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntCityHUD.h"

#include "Engine/GameInstance.h"
#include "GameFramework/HUD.h"
#include "SntBuildingInspectorView.h"
#include "SntBuildingInspectorViewModel.h"
#include "SntCityHUDWidget.h"
#include "SntEntityId.h"
#include "SntSelectable.h"
#include "SntUIModelSubsystem.h"
#include "SntWorldBindingComponent.h"
#include "StrategyPlayerController.h"

#define LOCTEXT_NAMESPACE "SntCityHUD"

void ASntCityHUD::BeginPlay()
{
	// Intentionally call AHUD::BeginPlay (NOT AStrategyHUD::BeginPlay, which spawns and
	// check()s a UStrategyUI this HUD does not use).
	AHUD::BeginPlay();

	if (const UWorld* World = GetWorld())
	{
		if (UGameInstance* GameInstance = World->GetGameInstance())
		{
			UIModel = GameInstance->GetSubsystem<USntUIModelSubsystem>();
		}
	}

	InspectorViewModel = NewObject<USntBuildingInspectorViewModel>(this);
	InspectorViewModel->Initialize(UIModel.Get());

	if (CityHUDWidgetClass == nullptr)
	{
		return;
	}

	CityHUDWidget = CreateWidget<USntCityHUDWidget>(GetOwningPlayerController(), CityHUDWidgetClass);
	if (CityHUDWidget == nullptr)
	{
		return;
	}

	CityHUDWidget->AddToViewport(0);

	// Static Phase-1 top-bar placeholders - resolved from ST_CityHUD (no literals), pushed
	// through the same setters the Phase-2 clock/economy/alert systems will drive.
	CityHUDWidget->SetClockSpeedText(USntCityHUDWidget::GetPlaceholderText(FName(TEXT("Topbar.ClockSpeed"))));
	CityHUDWidget->SetCreditsText(USntCityHUDWidget::GetPlaceholderText(FName(TEXT("Topbar.Credits"))));
	CityHUDWidget->SetAlertCountText(USntCityHUDWidget::GetPlaceholderText(FName(TEXT("Topbar.AlertCount"))));
	CityHUDWidget->ClearInspector();
}

void ASntCityHUD::DrawHUD()
{
	// Call AHUD::DrawHUD directly (NOT AStrategyHUD::DrawHUD) so this HUD owns the overlay text.
	AHUD::DrawHUD();

	AStrategyPlayerController* PC = Cast<AStrategyPlayerController>(GetOwningPlayerController());
	if (PC == nullptr)
	{
		return;
	}

	// Marquee box-select (mirrors AStrategyHUD::DrawHUD; filter hits by ISntSelectable).
	if (bDrawBox)
	{
		DrawRect(SelectionBoxColor, BoxStart.X, BoxStart.Y, BoxSize.X, BoxSize.Y);

		TArray<AActor*> BoxedActors;
		GetActorsInSelectionRectangle(BoxStart, BoxCurrentPosition, BoxedActors, true);

		TArray<TScriptInterface<ISntSelectable>> BoxedSelectables;
		for (AActor* BoxedActor : BoxedActors)
		{
			if (BoxedActor != nullptr && BoxedActor->GetClass()->ImplementsInterface(USntSelectable::StaticClass()))
			{
				TScriptInterface<ISntSelectable> Selectable;
				Selectable.SetObject(BoxedActor);
				Selectable.SetInterface(Cast<ISntSelectable>(BoxedActor));
				BoxedSelectables.Add(Selectable);
			}
		}
		PC->DragSelectUnits(BoxedSelectables);
	}

	// World-space overlay: each selected building's display name, resolved THROUGH the query
	// seam by id (never the Actor or its binding component's record); FText, never a literal.
	const TArray<TScriptInterface<ISntSelectable>>& SelectedObjects = PC->GetSelectedUnits();
	USntUIModelSubsystem* Model = UIModel.Get();
	for (const TScriptInterface<ISntSelectable>& Selectable : SelectedObjects)
	{
		AActor* Actor = Cast<AActor>(Selectable.GetObject());
		if (!IsValid(Actor))
		{
			continue;
		}

		FVector2D ScreenCoords;
		if (!PC->ProjectWorldLocationToScreen(Actor->GetActorLocation(), ScreenCoords, true))
		{
			continue;
		}

		FText OverlayText = LOCTEXT("Overlay.Selected", "Selected");
		if (Model != nullptr)
		{
			if (const USntWorldBindingComponent* Binding = Actor->FindComponentByClass<USntWorldBindingComponent>())
			{
				FSntBuildingInspectorView View;
				if (Model->QueryBuildingView(Binding->GetRuntimeId(), View))
				{
					OverlayText = View.DisplayName;
				}
			}
		}
		DrawText(OverlayText.ToString(), FColor::White, ScreenCoords.X - 25.0f, ScreenCoords.Y + 25.0f, nullptr, 1.5f);
	}

	UpdateSelectionSummary(PC);
}

void ASntCityHUD::UpdateSelectionSummary(AStrategyPlayerController* PC)
{
	if (CityHUDWidget == nullptr || PC == nullptr || InspectorViewModel == nullptr)
	{
		return;
	}

	const TArray<TScriptInterface<ISntSelectable>>& SelectedObjects = PC->GetSelectedUnits();

	// Identify the single selected building by its entity id (GetRuntimeId = the id only,
	// never the binding component's display state). Records are read later via the seam.
	FSntEntityId SingleId;
	AActor* SingleActor = nullptr;
	int32 BoundCount = 0;
	for (const TScriptInterface<ISntSelectable>& Selectable : SelectedObjects)
	{
		AActor* Actor = Cast<AActor>(Selectable.GetObject());
		if (!IsValid(Actor))
		{
			continue;
		}
		if (const USntWorldBindingComponent* Binding = Actor->FindComponentByClass<USntWorldBindingComponent>())
		{
			const FSntEntityId Id = Binding->GetRuntimeId();
			if (Id.IsValid())
			{
				SingleId = Id;
				SingleActor = Actor;
				++BoundCount;
			}
		}
	}

	const bool bHasSingle = (BoundCount == 1 && SingleActor != nullptr);

	if (bHasSingle)
	{
		// Only refresh when the resolved selection changes (avoid re-querying every frame).
		if (bLastHadSelection && LastSummaryActor.Get() == SingleActor)
		{
			return;
		}
		bLastHadSelection = true;
		LastSummaryActor = SingleActor;
		InspectorViewModel->RefreshFromSelection(SingleId);
		CityHUDWidget->SetInspectorView(InspectorViewModel->GetView());
	}
	else
	{
		if (!bLastHadSelection)
		{
			return;
		}
		bLastHadSelection = false;
		LastSummaryActor = nullptr;
		InspectorViewModel->Clear();
		CityHUDWidget->ClearInspector();
	}
}

#undef LOCTEXT_NAMESPACE
