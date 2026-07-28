// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntBuildingInspectorWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "SntBuildingInspectorView.h"

#define LOCTEXT_NAMESPACE "SntCityHUD"

namespace
{
	// Inspector visual style (modern dark glass) — matches the H-4.1 top bar for HUD cohesion.
	// File-unique names (G*Inspector*/InspectorStyledFont) so a unity build never collides with the
	// identically-themed constants in SntCityHUDWidget.cpp (see mem:gotcha-unity-odr-duplicate-constants).
	const FLinearColor GInspectorGlass(0.02f, 0.03f, 0.05f, 0.7f);
	const FLinearColor GInspectorHeaderColor(0.95f, 0.97f, 1.0f, 1.0f);
	const FLinearColor GInspectorLabelColor(0.72f, 0.76f, 0.82f, 1.0f);
	const FLinearColor GInspectorValueColor(0.25f, 0.85f, 0.95f, 1.0f);
	const FLinearColor GInspectorSeparatorColor(1.0f, 1.0f, 1.0f, 0.15f);
	const FLinearColor GInspectorDebugColor(0.5f, 0.5f, 0.5f, 1.0f);

	// Restyle the block's default Roboto font in place (size + typeface) — no new font asset.
	FSlateFontInfo InspectorStyledFont(const UTextBlock& Source, const int32 Size, const FName Typeface)
	{
		FSlateFontInfo Font = Source.GetFont();
		Font.Size = Size;
		Font.TypefaceFontName = Typeface;
		return Font;
	}
}

TSharedRef<SWidget> USntBuildingInspectorWidget::RebuildWidget()
{
	if (WidgetTree != nullptr && NameText == nullptr)
	{
		BuildLayout();
	}
	return Super::RebuildWidget();
}

void USntBuildingInspectorWidget::BuildLayout()
{
	// Translucent charcoal "glass" panel hosting the rows.
	UBorder* Border = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("InspectorBorder"));
	Border->SetPadding(FMargin(14.f, 12.f));
	Border->SetBrushColor(GInspectorGlass);

	UVerticalBox* VBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("InspectorBox"));

	NameText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("InspectorName"));
	TypeText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("InspectorType"));
	DistrictText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("InspectorDistrict"));
	StatusText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("InspectorStatus"));
	DebugIdText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("InspectorDebugId"));

	// Name = panel header (bold, near-white).
	NameText->SetColorAndOpacity(FSlateColor(GInspectorHeaderColor));
	NameText->SetFont(InspectorStyledFont(*NameText, 18, FName(TEXT("Bold"))));
	VBox->AddChildToVerticalBox(NameText);

	// Hairline separator under the name.
	UImage* Separator = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("InspectorSeparator"));
	Separator->SetColorAndOpacity(GInspectorSeparatorColor);
	Separator->SetDesiredSizeOverride(FVector2D(1.f, 1.f));
	if (UVerticalBoxSlot* SepSlot = VBox->AddChildToVerticalBox(Separator))
	{
		SepSlot->SetHorizontalAlignment(HAlign_Fill);
		SepSlot->SetPadding(FMargin(0.f, 6.f));
	}

	// A static grey LABEL + its cyan VALUE block, stacked as one inspector row.
	auto AddRow = [&](const FName LabelKey, const FText& LabelFallback, UTextBlock* ValueBlock) -> UHorizontalBox*
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());

		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetText(FSntBuildingInspectorView::ResolveCityHudText(LabelKey, LabelFallback));
		Label->SetColorAndOpacity(FSlateColor(GInspectorLabelColor));
		Label->SetFont(InspectorStyledFont(*Label, 13, FName(TEXT("Regular"))));
		if (UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(Label))
		{
			LabelSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
			LabelSlot->SetVerticalAlignment(VAlign_Center);
		}

		ValueBlock->SetColorAndOpacity(FSlateColor(GInspectorValueColor));
		ValueBlock->SetFont(InspectorStyledFont(*ValueBlock, 14, FName(TEXT("Regular"))));
		if (UHorizontalBoxSlot* ValueSlot = Row->AddChildToHorizontalBox(ValueBlock))
		{
			ValueSlot->SetVerticalAlignment(VAlign_Center);
		}

		if (UVerticalBoxSlot* RowSlot = VBox->AddChildToVerticalBox(Row))
		{
			RowSlot->SetPadding(FMargin(0.f, 4.f));
		}
		return Row;
	};

	// Labels are resolved here (static siblings) so SetView only pushes the changing values.
	AddRow(FName(TEXT("Label.Type")), LOCTEXT("Label.Type", "Type"), TypeText);
	DistrictRow = AddRow(FName(TEXT("Label.District")), LOCTEXT("Label.District", "District"), DistrictText);
	AddRow(FName(TEXT("Label.Status")), LOCTEXT("Label.Status", "Status"), StatusText);

	// Human-readable id — a dim, presentation/debug-only footer row.
	DebugIdText->SetColorAndOpacity(FSlateColor(GInspectorDebugColor));
	DebugIdText->SetFont(InspectorStyledFont(*DebugIdText, 11, FName(TEXT("Regular"))));
	if (UVerticalBoxSlot* DebugSlot = VBox->AddChildToVerticalBox(DebugIdText))
	{
		DebugSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));
	}

	Border->SetContent(VBox);
	WidgetTree->RootWidget = Border;

	// Hidden until a building is selected; never blocks world clicks.
	SetVisibility(ESlateVisibility::Collapsed);
}

void USntBuildingInspectorWidget::SetView(const FSntBuildingInspectorView& View)
{
	// The grey labels are static siblings built in BuildLayout; here we push only the values.
	if (NameText != nullptr)
	{
		NameText->SetText(View.DisplayName);
	}
	if (TypeText != nullptr)
	{
		TypeText->SetText(View.TypeText);
	}
	if (DistrictText != nullptr)
	{
		DistrictText->SetText(View.DistrictText);
	}
	if (DistrictRow != nullptr)
	{
		DistrictRow->SetVisibility(View.DistrictText.IsEmpty()
			? ESlateVisibility::Collapsed
			: ESlateVisibility::HitTestInvisible);
	}
	if (StatusText != nullptr)
	{
		StatusText->SetText(View.StatusText);
	}
	if (DebugIdText != nullptr)
	{
		// The human-readable id is presentation/debug only - never shown in shipping.
#if !UE_BUILD_SHIPPING
		DebugIdText->SetText(View.DebugIdText);
		DebugIdText->SetVisibility(ESlateVisibility::HitTestInvisible);
#else
		DebugIdText->SetVisibility(ESlateVisibility::Collapsed);
#endif
	}

	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void USntBuildingInspectorWidget::ClearView()
{
	if (NameText != nullptr)
	{
		NameText->SetText(FText::GetEmpty());
	}
	if (TypeText != nullptr)
	{
		TypeText->SetText(FText::GetEmpty());
	}
	if (DistrictText != nullptr)
	{
		DistrictText->SetText(FText::GetEmpty());
	}
	if (DistrictRow != nullptr)
	{
		DistrictRow->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (StatusText != nullptr)
	{
		StatusText->SetText(FText::GetEmpty());
	}
	if (DebugIdText != nullptr)
	{
		DebugIdText->SetText(FText::GetEmpty());
	}

	SetVisibility(ESlateVisibility::Collapsed);
}

#undef LOCTEXT_NAMESPACE
