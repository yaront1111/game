// Copyright Epic Games, Inc. All Rights Reserved.


#include "StrategyHUD.h"
#include "SntSelectable.h"
#include "StrategyPlayerController.h"
#include "StrategyUI.h"

namespace
{
TScriptInterface<ISntSelectable> MakeSelectableInterface(AActor* Actor)
{
	TScriptInterface<ISntSelectable> Selectable;
	if (Actor == nullptr || !Actor->GetClass()->ImplementsInterface(USntSelectable::StaticClass()))
	{
		return Selectable;
	}

	ISntSelectable* Interface = Cast<ISntSelectable>(Actor);
	if (Interface != nullptr)
	{
		Selectable.SetObject(Actor);
		Selectable.SetInterface(Interface);
	}
	return Selectable;
}
}

void AStrategyHUD::BeginPlay()
{
	Super::BeginPlay();

	// spawn the UI widget
	UIWidget = CreateWidget<UStrategyUI>(GetOwningPlayerController(), UIWidgetClass);
	check(UIWidget);

	// add the UI widget to the screen
	UIWidget->AddToViewport(0);
}

void AStrategyHUD::DragSelectUpdate(FVector2D Start, FVector2D WidthAndHeight, FVector2D CurrentPosition, bool bDraw)
{
	// copy the selection box data
	bDrawBox = bDraw;
	BoxStart = Start;
	BoxSize = WidthAndHeight;
	BoxCurrentPosition = CurrentPosition;

}

void AStrategyHUD::DrawHUD()
{
	// draw all debug information, etc.
	Super::DrawHUD();

	// ensure we have a valid player controller
	if (AStrategyPlayerController* PC = Cast<AStrategyPlayerController>(GetOwningPlayerController()))
	{
		// draw the selection box
		if (bDrawBox)
		{
			DrawRect(SelectionBoxColor, BoxStart.X, BoxStart.Y, BoxSize.X, BoxSize.Y);

			TArray<AActor*> BoxedActors;
			GetActorsInSelectionRectangle(BoxStart, BoxCurrentPosition, BoxedActors, true);

			TArray<TScriptInterface<ISntSelectable>> BoxedSelectables;
			// Filter AActor hits by interface instead of asking the marquee for
			// ASntSelectableActor, because AStrategyUnit remains an ACharacter.
			for (AActor* BoxedActor : BoxedActors)
			{
				TScriptInterface<ISntSelectable> Selectable = MakeSelectableInterface(BoxedActor);
				if (Selectable.GetObject() != nullptr && Selectable.GetInterface() != nullptr)
				{
					BoxedSelectables.Add(Selectable);
				}
			}
			PC->DragSelectUnits(BoxedSelectables);
		}

		const TArray<TScriptInterface<ISntSelectable>>& SelectedObjects = PC->GetSelectedUnits();

		// update the selection count on the UI widget
		if (UIWidget)
		{
			UIWidget->SetSelectedUnitsCount(SelectedObjects.Num());
		}

		for (const TScriptInterface<ISntSelectable>& CurrentSelectable : SelectedObjects)
		{
			AActor* CurrentActor = Cast<AActor>(CurrentSelectable.GetObject());
			if (IsValid(CurrentActor))
			{
				FVector2D ScreenCoords;

				if (PC->ProjectWorldLocationToScreen(CurrentActor->GetActorLocation(), ScreenCoords, true))
				{
					const FText SelectionText = NSLOCTEXT("SntSelection", "SelectedLabel", "Selected");
					DrawText(SelectionText.ToString(), FColor::White, ScreenCoords.X - 25.0f, ScreenCoords.Y + 25.0f, nullptr, 1.5f);
				}
			}
			
		}
	}

}
