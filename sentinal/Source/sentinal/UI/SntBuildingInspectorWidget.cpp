// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntBuildingInspectorWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "SntBuildingInspectorView.h"

#define LOCTEXT_NAMESPACE "SntCityHUD"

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
	UBorder* Border = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("InspectorBorder"));
	Border->SetPadding(FMargin(10.f));
	Border->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.6f));

	UVerticalBox* VBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("InspectorBox"));
	NameText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("InspectorName"));
	TypeText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("InspectorType"));
	StatusText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("InspectorStatus"));
	DebugIdText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("InspectorDebugId"));
	VBox->AddChildToVerticalBox(NameText);
	VBox->AddChildToVerticalBox(TypeText);
	VBox->AddChildToVerticalBox(StatusText);
	VBox->AddChildToVerticalBox(DebugIdText);
	Border->SetContent(VBox);

	WidgetTree->RootWidget = Border;

	// Hidden until a building is selected; never blocks world clicks.
	SetVisibility(ESlateVisibility::Collapsed);
}

void USntBuildingInspectorWidget::SetView(const FSntBuildingInspectorView& View)
{
	const FText RowFormat = LOCTEXT("Inspector.RowFormat", "{0}: {1}");

	if (NameText != nullptr)
	{
		NameText->SetText(View.DisplayName);
	}
	if (TypeText != nullptr)
	{
		TypeText->SetText(FText::Format(RowFormat,
			FSntBuildingInspectorView::ResolveCityHudText(FName(TEXT("Label.Type")), LOCTEXT("Label.Type", "Type")),
			View.TypeText));
	}
	if (StatusText != nullptr)
	{
		StatusText->SetText(FText::Format(RowFormat,
			FSntBuildingInspectorView::ResolveCityHudText(FName(TEXT("Label.Status")), LOCTEXT("Label.Status", "Status")),
			View.StatusText));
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
