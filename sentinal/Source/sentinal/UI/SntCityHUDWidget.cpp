// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntCityHUDWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Internationalization/StringTable.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "SntBuildingInspectorView.h"
#include "SntBuildingInspectorWidget.h"
#include "SntBuildingRecord.h"
#include "SntBuildingTypes.h"

#define LOCTEXT_NAMESPACE "SntCityHUD"

namespace
{
	// Canonical ST_CityHUD string-table ID (full object path; see SntBuildingInspectorView.cpp).
	const FName GCityHudStringTableId(TEXT("/Game/Sentinal/UI/ST_CityHUD.ST_CityHUD"));

	FText ResolveTableText(const FName Key, const FText& Fallback)
	{
		if (Key.IsNone())
		{
			return Fallback;
		}

		FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(GCityHudStringTableId);
		if (!Table.IsValid())
		{
			LoadObject<UStringTable>(nullptr, *GCityHudStringTableId.ToString());
			Table = FStringTableRegistry::Get().FindStringTable(GCityHudStringTableId);
		}

		FString SourceString;
		if (Table.IsValid() && Table->GetSourceString(Key.ToString(), SourceString))
		{
			return FText::FromStringTable(GCityHudStringTableId, Key.ToString());
		}
		return Fallback;
	}

	FText StatusFallbackText(const ESntBuildingStatus Status)
	{
		switch (Status)
		{
		case ESntBuildingStatus::Active:    return LOCTEXT("Status.Active", "Active");
		case ESntBuildingStatus::Damaged:   return LOCTEXT("Status.Damaged", "Damaged");
		case ESntBuildingStatus::Destroyed: return LOCTEXT("Status.Destroyed", "Destroyed");
		default:                            return LOCTEXT("Status.Unknown", "Unknown");
		}
	}

	FName StatusTableKey(const ESntBuildingStatus Status)
	{
		switch (Status)
		{
		case ESntBuildingStatus::Active:    return FName(TEXT("Status.Active"));
		case ESntBuildingStatus::Damaged:   return FName(TEXT("Status.Damaged"));
		case ESntBuildingStatus::Destroyed: return FName(TEXT("Status.Destroyed"));
		default:                            return FName(TEXT("Status.Unknown"));
		}
	}
}

FSntSelectionSummary USntCityHUDWidget::BuildSummaryFromRecord(const FSntBuildingRecord& Record)
{
	FSntSelectionSummary Summary;
	Summary.bHasSelection = true;
	Summary.DisplayName = ResolveTableText(Record.DisplayNameKey, LOCTEXT("Summary.UnnamedBuilding", "Unnamed Building"));
	Summary.StatusText = ResolveTableText(StatusTableKey(Record.Status), StatusFallbackText(Record.Status));
	Summary.TypeText = Record.DefinitionTag.IsNone()
		? LOCTEXT("Summary.UnknownType", "Unknown Type")
		: FText::FromName(Record.DefinitionTag);
	return Summary;
}

FText USntCityHUDWidget::GetPlaceholderText(FName Key)
{
	return ResolveTableText(Key, FText::GetEmpty());
}

TSharedRef<SWidget> USntCityHUDWidget::RebuildWidget()
{
	if (WidgetTree != nullptr && ClockSpeedText == nullptr)
	{
		BuildLayout();
	}
	return Super::RebuildWidget();
}

void USntCityHUDWidget::BuildLayout()
{
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	WidgetTree->RootWidget = Root;

	BuildTopBar(*Root);
	BuildInspectorSlot(*Root);

	// A HUD overlay must never capture mouse input, or world clicks / box-select break.
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void USntCityHUDWidget::BuildTopBar(UCanvasPanel& Root)
{
	UHorizontalBox* TopBar = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("TopBar"));

	ClockSpeedText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ClockSpeedText"));
	CreditsText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("CreditsText"));
	AlertCountText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("AlertCountText"));

	for (UTextBlock* Block : { ClockSpeedText.Get(), CreditsText.Get(), AlertCountText.Get() })
	{
		if (UHorizontalBoxSlot* BoxSlot = TopBar->AddChildToHorizontalBox(Block))
		{
			BoxSlot->SetPadding(FMargin(12.f, 6.f));
		}
	}

	if (UCanvasPanelSlot* TopSlot = Root.AddChildToCanvas(TopBar))
	{
		TopSlot->SetAnchors(FAnchors(0.f, 0.f));
		TopSlot->SetAlignment(FVector2D(0.f, 0.f));
		TopSlot->SetAutoSize(true);
		TopSlot->SetPosition(FVector2D(20.f, 16.f));
	}
}

void USntCityHUDWidget::BuildInspectorSlot(UCanvasPanel& Root)
{
	if (InspectorWidgetClass == nullptr)
	{
		return;
	}

	InspectorWidget = WidgetTree->ConstructWidget<USntBuildingInspectorWidget>(InspectorWidgetClass, TEXT("Inspector"));
	if (InspectorWidget == nullptr)
	{
		return;
	}

	if (UCanvasPanelSlot* InspectorSlot = Root.AddChildToCanvas(InspectorWidget))
	{
		InspectorSlot->SetAnchors(FAnchors(0.f, 1.f));
		InspectorSlot->SetAlignment(FVector2D(0.f, 1.f));
		InspectorSlot->SetAutoSize(true);
		InspectorSlot->SetPosition(FVector2D(20.f, -20.f));
	}
}

void USntCityHUDWidget::SetClockSpeedText(const FText& Text)
{
	if (ClockSpeedText != nullptr)
	{
		ClockSpeedText->SetText(Text);
	}
}

void USntCityHUDWidget::SetCreditsText(const FText& Text)
{
	if (CreditsText != nullptr)
	{
		CreditsText->SetText(Text);
	}
}

void USntCityHUDWidget::SetAlertCountText(const FText& Text)
{
	if (AlertCountText != nullptr)
	{
		AlertCountText->SetText(Text);
	}
}

void USntCityHUDWidget::SetInspectorView(const FSntBuildingInspectorView& View)
{
	if (InspectorWidget != nullptr)
	{
		InspectorWidget->SetView(View);
	}
}

void USntCityHUDWidget::ClearInspector()
{
	if (InspectorWidget != nullptr)
	{
		InspectorWidget->ClearView();
	}
}

#undef LOCTEXT_NAMESPACE
