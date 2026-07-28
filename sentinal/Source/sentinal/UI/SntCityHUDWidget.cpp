// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntCityHUDWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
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

	// Top-bar visual style (modern dark glass): translucent charcoal panel, grey labels, cyan values.
	const FLinearColor GTopBarGlass(0.02f, 0.03f, 0.05f, 0.65f);
	const FLinearColor GLabelColor(0.72f, 0.76f, 0.82f, 1.0f);
	const FLinearColor GValueColor(0.25f, 0.85f, 0.95f, 1.0f);
	const FLinearColor GSeparatorColor(1.0f, 1.0f, 1.0f, 0.18f);

	// Restyle the block's default Roboto font in place (size + typeface) — no new font asset.
	FSlateFontInfo StyledFont(const UTextBlock& Source, const int32 Size, const FName Typeface)
	{
		FSlateFontInfo Font = Source.GetFont();
		Font.Size = Size;
		Font.TypefaceFontName = Typeface;
		return Font;
	}
}

FSntSelectionSummary USntCityHUDWidget::BuildSummaryFromRecord(const FSntBuildingRecord& Record)
{
	FSntSelectionSummary Summary;
	Summary.bHasSelection = true;
	Summary.DisplayName = ResolveTableText(Record.DisplayNameKey, LOCTEXT("Summary.UnnamedBuilding", "Unnamed Building"));
	Summary.StatusText = ResolveTableText(StatusTableKey(Record.Status), StatusFallbackText(Record.Status));
	Summary.TypeText = FSntBuildingInspectorView::ResolveTypeText(Record.DefinitionTag);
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

	// Seed the value blocks so the bar reads before BeginPlay pushes live values. Credits/Alerts are a
	// display-only numeric "0" (FText::AsNumber, NOT an economy value/record); clock is a table placeholder.
	// Empty fallback: stale Phase-1 fake data is superseded by the live authoritative clock that
	// ASntCityHUD::UpdateClockDisplay pushes here, and a player-facing literal on the clock path would
	// violate the rail. Topbar.ClockSpeed drives the pre-query frame when the table key is present.
	ClockSpeedText->SetText(ResolveTableText(FName(TEXT("Topbar.ClockSpeed")), FText::GetEmpty()));
	CreditsText->SetText(FText::AsNumber(0));
	AlertCountText->SetText(FText::AsNumber(0));

	// A static grey LABEL + its cyan VALUE block, grouped so they read as one field.
	auto AddField = [&](const FName LabelKey, const FText& LabelFallback, UTextBlock* ValueBlock)
	{
		UHorizontalBox* Group = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());

		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetText(ResolveTableText(LabelKey, LabelFallback));
		Label->SetColorAndOpacity(FSlateColor(GLabelColor));
		Label->SetFont(StyledFont(*Label, 14, FName(TEXT("Regular"))));
		if (UHorizontalBoxSlot* LabelSlot = Group->AddChildToHorizontalBox(Label))
		{
			LabelSlot->SetPadding(FMargin(0.f, 0.f, 6.f, 0.f));
			LabelSlot->SetVerticalAlignment(VAlign_Center);
		}

		ValueBlock->SetColorAndOpacity(FSlateColor(GValueColor));
		ValueBlock->SetFont(StyledFont(*ValueBlock, 16, FName(TEXT("Bold"))));
		if (UHorizontalBoxSlot* ValueSlot = Group->AddChildToHorizontalBox(ValueBlock))
		{
			ValueSlot->SetVerticalAlignment(VAlign_Center);
		}

		if (UHorizontalBoxSlot* GroupSlot = TopBar->AddChildToHorizontalBox(Group))
		{
			GroupSlot->SetPadding(FMargin(12.f, 6.f));
			GroupSlot->SetVerticalAlignment(VAlign_Center);
		}
	};

	// A 1px hairline separator between fields.
	auto AddSeparator = [&]()
	{
		UImage* Separator = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		Separator->SetColorAndOpacity(GSeparatorColor);
		Separator->SetDesiredSizeOverride(FVector2D(1.f, 18.f));
		if (UHorizontalBoxSlot* SepSlot = TopBar->AddChildToHorizontalBox(Separator))
		{
			SepSlot->SetVerticalAlignment(VAlign_Center);
		}
	};

	AddField(FName(TEXT("Topbar.ClockSpeedLabel")), FText::GetEmpty(), ClockSpeedText);
	AddSeparator();
	AddField(FName(TEXT("Topbar.CreditsLabel")), LOCTEXT("Topbar.CreditsLabel", "Credits"), CreditsText);
	AddSeparator();
	AddField(FName(TEXT("Topbar.AlertsLabel")), LOCTEXT("Topbar.AlertsLabel", "Alerts"), AlertCountText);

	// Translucent charcoal "glass" backing panel hosting the bar.
	TopBarPanel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TopBarPanel"));
	TopBarPanel->SetBrushColor(GTopBarGlass);
	TopBarPanel->SetPadding(FMargin(16.f, 8.f));
	TopBarPanel->SetContent(TopBar);

	if (UCanvasPanelSlot* TopSlot = Root.AddChildToCanvas(TopBarPanel))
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
