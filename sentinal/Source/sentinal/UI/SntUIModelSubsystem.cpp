// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntUIModelSubsystem.h"

#include "Engine/GameInstance.h"
#include "Internationalization/StringTable.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "Misc/Timespan.h"
#include "SntBuildingRecord.h"
#include "SntSimulationSubsystem.h"
#include "SntVehicleRecord.h"

namespace
{
	// Canonical ST_CityHUD string-table id. FILE-UNIQUE name (not a shared GCityHudStringTableId) to
	// avoid a UE adaptive-unity ODR collision with the identical anonymous-namespace constants in
	// SntCityHUDWidget.cpp / SntCityHUD.cpp / SntDistrictSign.cpp — see
	// mem:gotcha-unity-odr-duplicate-constants, which this project has already been bitten by.
	const FName GSntClockViewTableId(TEXT("/Game/Sentinal/UI/ST_CityHUD.ST_CityHUD"));

	/**
	 * Resolve a required clock string-table key. Missing content fails closed to empty text; the
	 * persisted-key automation test guards the asset contract, so no player-facing fallback literal
	 * needs to live in C++.
	 */
	FText ResolveClockText(const TCHAR* Key)
	{
		FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(GSntClockViewTableId);
		if (!Table.IsValid())
		{
			// First touch in a headless/cooked context may not have pulled the asset in yet.
			LoadObject<UStringTable>(nullptr, *GSntClockViewTableId.ToString());
			Table = FStringTableRegistry::Get().FindStringTable(GSntClockViewTableId);
		}

		FString SourceString;
		if (Table.IsValid() && Table->GetSourceString(Key, SourceString))
		{
			return FText::FromStringTable(GSntClockViewTableId, Key);
		}
		return FText::GetEmpty();
	}

	/** Localized label for a discrete speed level; the default arm covers an out-of-range cast. */
	FText ResolveSpeedText(const ESntSimSpeed Speed)
	{
		switch (Speed)
		{
		case ESntSimSpeed::Normal:
			return ResolveClockText(TEXT("Clock.Speed.Normal"));
		case ESntSimSpeed::Double:
			return ResolveClockText(TEXT("Clock.Speed.Double"));
		case ESntSimSpeed::Quadruple:
			return ResolveClockText(TEXT("Clock.Speed.Quadruple"));
		default:
			return ResolveClockText(TEXT("Clock.Speed.Unknown"));
		}
	}

	/** True only for the three declared enumerators — rejects any out-of-range static_cast at the seam. */
	bool IsLegalSimSpeed(const ESntSimSpeed Speed)
	{
		switch (Speed)
		{
		case ESntSimSpeed::Normal:
		case ESntSimSpeed::Double:
		case ESntSimSpeed::Quadruple:
			return true;
		default:
			return false;
		}
	}

	/**
	 * Compose the localized top-bar summary. All arrangement and punctuation live in the FORMAT entry
	 * (named placeholders), so a translator can reorder every part without a code change — this is why
	 * it is FText::Format rather than FString concatenation.
	 */
	FText BuildClockSummary(const FSntSimClockView& View)
	{
		const FText Format = ResolveClockText(TEXT("Clock.Format.Summary"));

		FFormatNamedArguments Args;
		Args.Add(TEXT("TickLabel"), ResolveClockText(TEXT("Clock.Label.Tick")));
		Args.Add(TEXT("Tick"), FText::AsNumber(View.Tick));
		Args.Add(TEXT("TimeLabel"), ResolveClockText(TEXT("Clock.Label.SimTime")));
		Args.Add(TEXT("Time"), FText::AsTimespan(FTimespan::FromMilliseconds(static_cast<double>(View.ElapsedSimTimeMs))));
		Args.Add(TEXT("StateLabel"), ResolveClockText(TEXT("Clock.Label.State")));
		Args.Add(TEXT("State"), View.bPaused
			? ResolveClockText(TEXT("Clock.State.Paused"))
			: ResolveClockText(TEXT("Clock.State.Running")));
		Args.Add(TEXT("SpeedLabel"), ResolveClockText(TEXT("Clock.Label.Speed")));
		Args.Add(TEXT("Speed"), ResolveSpeedText(View.Speed));

		return FText::Format(Format, Args);
	}
}

bool USntUIModelSubsystem::QueryBuildingView(const FSntEntityId Id, FSntBuildingInspectorView& OutView) const
{
	OutView = FSntBuildingInspectorView();

	if (!Id.IsValid())
	{
		return false;
	}

	const UGameInstance* OwningGameInstance = GetGameInstance();
	const USntSimulationSubsystem* Simulation =
		OwningGameInstance != nullptr ? OwningGameInstance->GetSubsystem<USntSimulationSubsystem>() : nullptr;
	if (Simulation == nullptr)
	{
		return false;
	}

	// Ids are globally unique (the building + vehicle registries share one central allocator),
	// so an id resolves a building OR a vehicle, never both. Resolve into a by-value view
	// immediately; the const pointer never escapes and this read path performs no mutation.
	// (Method name retained from P1-010; it now surfaces any selectable city entity.)
	if (const FSntBuildingRecord* Building = Simulation->FindBuilding(Id))
	{
		OutView = FSntBuildingInspectorView::FromRecord(*Building, Id);
		return true;
	}
	if (const FSntVehicleRecord* Vehicle = Simulation->FindVehicle(Id))
	{
		OutView = FSntBuildingInspectorView::FromVehicleRecord(*Vehicle, Id);
		return true;
	}
	return false;
}

bool USntUIModelSubsystem::QuerySimClockView(FSntSimClockView& OutView) const
{
	// Reset FIRST so every early return leaves the caller with an explicitly invalid view rather than
	// whatever it passed in (mirrors QueryBuildingView).
	OutView = FSntSimClockView();

	const UGameInstance* OwningGameInstance = GetGameInstance();
	const USntSimulationSubsystem* Simulation =
		OwningGameInstance != nullptr ? OwningGameInstance->GetSubsystem<USntSimulationSubsystem>() : nullptr;
	if (Simulation == nullptr)
	{
		return false;
	}

	// Copy scalars out of the authoritative clock. GetSimClock() returns a const&, and it is consumed
	// entirely within this scope — no reference or pointer to it is stored on the view or escapes here.
	const FSntSimClock& Clock = Simulation->GetSimClock();
	OutView.Tick = Clock.GetCurrentTick();
	OutView.ElapsedSimTimeMs = Clock.GetElapsedMs();
	OutView.bPaused = Simulation->IsSimPaused();
	OutView.Speed = Simulation->GetSimSpeed();
	OutView.bValid = true;

	// Presentation is composed in the UI layer, not in Simulation (which must stay free of player text).
	OutView.SummaryText = BuildClockSummary(OutView);
	return true;
}

// Guard must match the declaration in SntUIModelSubsystem.h exactly or the module fails to link.
#if WITH_EDITOR
bool USntUIModelSubsystem::DevRequestSetSimPaused(const bool bInPaused)
{
	UGameInstance* OwningGameInstance = GetGameInstance();
	USntSimulationSubsystem* Simulation =
		OwningGameInstance != nullptr ? OwningGameInstance->GetSubsystem<USntSimulationSubsystem>() : nullptr;
	if (Simulation == nullptr)
	{
		return false;
	}

	// Delegate to the ONLY supported mutation path; this seam never writes clock/pause fields itself.
	Simulation->SetSimPaused(bInPaused);
	return true;
}

bool USntUIModelSubsystem::DevRequestSetSimSpeed(const ESntSimSpeed InSpeed)
{
	// Validate BEFORE resolving the simulation so an illegal value is rejected identically whether or
	// not a simulation happens to be reachable, and so no partial state change is possible.
	if (!IsLegalSimSpeed(InSpeed))
	{
		return false;
	}

	UGameInstance* OwningGameInstance = GetGameInstance();
	USntSimulationSubsystem* Simulation =
		OwningGameInstance != nullptr ? OwningGameInstance->GetSubsystem<USntSimulationSubsystem>() : nullptr;
	if (Simulation == nullptr)
	{
		return false;
	}

	Simulation->SetSimSpeed(InSpeed);
	return true;
}
#endif // WITH_EDITOR
