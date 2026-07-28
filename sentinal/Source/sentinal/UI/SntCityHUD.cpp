// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntCityHUD.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "GameFramework/HUD.h"
#include "Internationalization/StringTable.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"
#include "SntBuildingInspectorView.h"
#include "SntBuildingInspectorViewModel.h"
#include "SntCityHUDWidget.h"
#include "SntEntityId.h"
#include "SntSelectable.h"
#include "SntSelectionLabelLayout.h"
#include "SntUIModelSubsystem.h"
#include "SntWorldBindingComponent.h"
#include "StrategyPlayerController.h"

#define LOCTEXT_NAMESPACE "SntCityHUD"

namespace
{
	// Canonical ST_CityHUD string-table id (full object path; same value as SntCityHUDWidget.cpp).
	// FILE-UNIQUE name (not the shared GCityHudStringTableId) to avoid a UE adaptive-unity ODR
	// collision with the identical anonymous-namespace constant in SntCityHUDWidget.cpp /
	// SntDistrictSign.cpp (see mem:gotcha-unity-odr-duplicate-constants).
	const FName GSntSelectionLabelTableId(TEXT("/Game/Sentinal/UI/ST_CityHUD.ST_CityHUD"));

	// Resolve a string-table key to its FText, falling back to a localizable FText when the key
	// is absent. Keeps the badge label correct AND rail-compliant (always an FText) even if the
	// ST_CityHUD asset has not yet gained the key (e.g. a concurrent string-table audit owns it).
	FText ResolveSelectionLabelText(const FName Key, const FText& Fallback)
	{
		if (Key.IsNone())
		{
			return Fallback;
		}

		FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(GSntSelectionLabelTableId);
		if (!Table.IsValid())
		{
			LoadObject<UStringTable>(nullptr, *GSntSelectionLabelTableId.ToString());
			Table = FStringTableRegistry::Get().FindStringTable(GSntSelectionLabelTableId);
		}

		FString SourceString;
		if (Table.IsValid() && Table->GetSourceString(Key.ToString(), SourceString))
		{
			return FText::FromStringTable(GSntSelectionLabelTableId, Key.ToString());
		}
		return Fallback;
	}
}

ASntCityHUD::ASntCityHUD()
{
	// Data-driven cue defaults — the ONLY place an audio asset path appears in HUD logic (DoD #4).
	// A missing asset leaves the field null (caught by the headless CDO test) rather than crashing
	// CDO construction; the null is also guarded at every PlaySound2D call site.
	static ConstructorHelpers::FObjectFinder<USoundBase> SelectFinder(
		TEXT("/Game/Sentinal/Audio/SW_Snt_Select.SW_Snt_Select"));
	if (SelectFinder.Succeeded())
	{
		SelectCueSound = SelectFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> DeselectFinder(
		TEXT("/Game/Sentinal/Audio/SW_Snt_Deselect.SW_Snt_Deselect"));
	if (DeselectFinder.Succeeded())
	{
		DeselectCueSound = DeselectFinder.Object;
	}
}

ESntSelectionCueEvent ASntCityHUD::ResolveSelectionCue(
	bool bPrevHadSingle, const AActor* PrevActor, bool bNewHasSingle, const AActor* NewActor)
{
	// Newly selected, or changed to a different single building => Select.
	if (bNewHasSingle && (!bPrevHadSingle || NewActor != PrevActor))
	{
		return ESntSelectionCueEvent::Select;
	}
	// Had a single selection that is now cleared => Deselect.
	if (!bNewHasSingle && bPrevHadSingle)
	{
		return ESntSelectionCueEvent::Deselect;
	}
	// Unchanged single selection, or empty -> empty: no cue.
	return ESntSelectionCueEvent::None;
}

void ASntCityHUD::PlaySelectionCue(ESntSelectionCueEvent Event)
{
	USoundBase* Cue = nullptr;
	if (Event == ESntSelectionCueEvent::Select)
	{
		Cue = SelectCueSound;
	}
	else if (Event == ESntSelectionCueEvent::Deselect)
	{
		Cue = DeselectCueSound;
	}
	// Cues are presentation feedback only: null-guarded, react to the event, drive no logic.
	if (Cue != nullptr)
	{
		UGameplayStatics::PlaySound2D(this, Cue);
	}
}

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

	// Replace the static Topbar.ClockSpeed placeholder with the live authoritative snapshot immediately,
	// so the first rendered frame already shows real clock state instead of the Phase-1 stand-in.
	UpdateClockDisplay();
}

void ASntCityHUD::UpdateClockDisplay()
{
	if (CityHUDWidget == nullptr)
	{
		return;
	}

	// The ONLY simulation access on this path is the read-only query seam. Note this deliberately does
	// not cache the view: the clock advances every frame, so a stale snapshot would freeze the top bar.
	USntUIModelSubsystem* Model = UIModel.Get();
	FSntSimClockView View;
	if (Model != nullptr && Model->QuerySimClockView(View) && View.bValid)
	{
		CityHUDWidget->SetClockSpeedText(View.SummaryText);
		return;
	}

	// Fail closed to the existing string-table placeholder rather than blanking the field or inventing
	// text. GetPlaceholderText resolves the key with an EMPTY fallback, so no literal is introduced here.
	CityHUDWidget->SetClockSpeedText(USntCityHUDWidget::GetPlaceholderText(FName(TEXT("Topbar.ClockSpeed"))));
}

void ASntCityHUD::DrawHUD()
{
	// Call AHUD::DrawHUD directly (NOT AStrategyHUD::DrawHUD) so this HUD owns the overlay text.
	AHUD::DrawHUD();

	// Refresh the clock readout BEFORE the player-controller early return below. It depends only on the
	// GameInstance-scoped query seam, so the top bar must keep updating even when no
	// AStrategyPlayerController is available; and because pause gates only the simulation STEP body (not
	// UI reads), this stays correct and live while the sim is paused.
	UpdateClockDisplay();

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

	// World-space selection labels: anchored to each selected entity's PROJECTED BOUNDS-TOP
	// (zoom-aware, replacing the old fixed -25,+25 pixel offset), styled with a dark backing +
	// drop shadow + outline for legibility over light AND dark facades, and de-overlapped on
	// multi-select — or collapsed to one count badge when dense. Read-only over the selection
	// set (no record mutation, rail); every label is FText. The styled text needs a live Canvas.
	if (Canvas != nullptr)
	{
		const TArray<TScriptInterface<ISntSelectable>>& SelectedObjects = PC->GetSelectedUnits();
		USntUIModelSubsystem* Model = UIModel.Get();
		UFont* const LabelFont = (GEngine != nullptr) ? GEngine->GetMediumFont() : nullptr;

		// Gather an on-screen anchor + label for each selectable, kept index-aligned.
		TArray<FVector2D> Anchors;
		TArray<FText> Texts;
		Anchors.Reserve(SelectedObjects.Num());
		Texts.Reserve(SelectedObjects.Num());
		// Count EVERY valid selected entity (incl. ones that project off-screen) so the count badge
		// reports the true selection size, not just how many happen to be in view after a pan.
		int32 ValidSelectedCount = 0;

		for (const TScriptInterface<ISntSelectable>& Selectable : SelectedObjects)
		{
			AActor* Actor = Cast<AActor>(Selectable.GetObject());
			if (!IsValid(Actor))
			{
				continue;
			}
			++ValidSelectedCount;

			// Anchor = projected TOP-CENTRE of the actor bounds; the projected top moves with zoom,
			// so the offset is inherently zoom-aware (task rail) — not a hardcoded pixel offset.
			FVector Origin = FVector::ZeroVector;
			FVector BoxExtent = FVector::ZeroVector;
			Actor->GetActorBounds(false, Origin, BoxExtent);
			const FVector TopWorld = Origin + FVector(0.0, 0.0, BoxExtent.Z);

			FVector2D ScreenCoords = FVector2D::ZeroVector;
			if (!PC->ProjectWorldLocationToScreen(TopWorld, ScreenCoords, true))
			{
				continue;
			}

			// Display name resolved THROUGH the read-only query seam by id (never the Actor or its
			// binding record); LOCTEXT fallback keeps it an FText when the seam has no view.
			FText LabelText = LOCTEXT("Overlay.Selected", "Selected");
			if (Model != nullptr)
			{
				if (const USntWorldBindingComponent* Binding = Actor->FindComponentByClass<USntWorldBindingComponent>())
				{
					FSntBuildingInspectorView View;
					if (Model->QueryBuildingView(Binding->GetRuntimeId(), View))
					{
						LabelText = View.DisplayName;
					}
				}
			}

			Anchors.Add(ScreenCoords);
			Texts.Add(LabelText);
		}

		if (Anchors.Num() > 0 && LabelFont != nullptr)
		{
			// Draw one styled label (dark backing + drop shadow + outline), centred on its anchor.
			auto DrawStyledLabel = [this, LabelFont](const FText& Label, const FVector2D& Anchor)
			{
				const FString LabelString = Label.ToString();
				float TextWidth = 0.0f;
				float TextHeight = 0.0f;
				GetTextSize(LabelString, TextWidth, TextHeight, LabelFont, 1.0f);

				const float Pad = 4.0f;
				const float DrawX = static_cast<float>(Anchor.X) - TextWidth * 0.5f; // centre on the projection
				const float DrawY = static_cast<float>(Anchor.Y);

				// Dark semi-transparent backing => legible over light facades.
				DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f),
					DrawX - Pad, DrawY - Pad, TextWidth + 2.0f * Pad, TextHeight + 2.0f * Pad);

				// Drop shadow + outline => legible over dark facades.
				FCanvasTextItem TextItem(FVector2D(DrawX, DrawY), Label, LabelFont, FLinearColor::White);
				TextItem.Scale = FVector2D(1.0f, 1.0f);
				TextItem.EnableShadow(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f), FVector2D(1.5f, 1.5f));
				TextItem.bOutlined = true;
				TextItem.OutlineColor = FLinearColor(0.0f, 0.0f, 0.0f, 1.0f);
				Canvas->DrawItem(TextItem);
			};

			const int32 MaxIndividual = 6;
			if (FSntSelectionLabelLayout::ShouldCollapseToBadge(ValidSelectedCount, MaxIndividual))
			{
				// Dense multi-select: one "{N} selected" badge (true selection count) at the centroid of
				// the on-screen anchors. Format text comes from the string table with a LOCTEXT fallback
				// => FText, no literal even if the key is absent.
				const FText BadgeFormat = ResolveSelectionLabelText(
					FName(TEXT("Overlay.SelectionCount")),
					LOCTEXT("Overlay.SelectionCount", "{0} selected"));
				const FText BadgeText = FText::Format(BadgeFormat, FText::AsNumber(ValidSelectedCount));
				DrawStyledLabel(BadgeText, FSntSelectionLabelLayout::CentroidAnchor(Anchors));
			}
			else
			{
				// Push stacked labels apart so they don't overlap, then draw each (label<->anchor by index).
				float SampleWidth = 0.0f;
				float SampleHeight = 0.0f;
				GetTextSize(TEXT("Ag"), SampleWidth, SampleHeight, LabelFont, 1.0f);
				const double MinVerticalGap = static_cast<double>(SampleHeight) + 2.0 * 4.0; // line height + backing pad

				FSntSelectionLabelLayout::DeOverlapAnchorsByY(Anchors, MinVerticalGap);
				for (int32 Index = 0; Index < Anchors.Num(); ++Index)
				{
					DrawStyledLabel(Texts[Index], Anchors[Index]);
				}
			}
		}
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
		// Snapshot the prior selection BEFORE overwriting it so the cue reflects the transition.
		const bool bPrevHadSingle = bLastHadSelection;
		const AActor* PrevActor = LastSummaryActor.Get();
		bLastHadSelection = true;
		LastSummaryActor = SingleActor;
		InspectorViewModel->RefreshFromSelection(SingleId);
		CityHUDWidget->SetInspectorView(InspectorViewModel->GetView());
		PlaySelectionCue(ResolveSelectionCue(bPrevHadSingle, PrevActor, true, SingleActor));
	}
	else
	{
		if (!bLastHadSelection)
		{
			return;
		}
		const AActor* PrevActor = LastSummaryActor.Get();
		bLastHadSelection = false;
		LastSummaryActor = nullptr;
		InspectorViewModel->Clear();
		CityHUDWidget->ClearInspector();
		PlaySelectionCue(ResolveSelectionCue(true, PrevActor, false, nullptr));
	}
}

#undef LOCTEXT_NAMESPACE
