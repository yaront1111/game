// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntBuildingInspectorView.h"

#include "Internationalization/StringTable.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "SntBuildingRecord.h"
#include "SntBuildingTypes.h"
#include "SntVehicleRecord.h"

// Reuse the P1-009 HUD namespace + string table so inspector text matches the HUD shell.
#define LOCTEXT_NAMESPACE "SntCityHUD"

namespace
{
	// Same ST_CityHUD table (full object path) the P1-009 HUD established.
	const FName GCityHudStringTableId(TEXT("/Game/Sentinal/UI/ST_CityHUD.ST_CityHUD"));

	FText ResolveStatusText(const ESntBuildingStatus Status)
	{
		switch (Status)
		{
		case ESntBuildingStatus::Active:    return FSntBuildingInspectorView::ResolveCityHudText(FName(TEXT("Status.Active")), LOCTEXT("Status.Active", "Active"));
		case ESntBuildingStatus::Damaged:   return FSntBuildingInspectorView::ResolveCityHudText(FName(TEXT("Status.Damaged")), LOCTEXT("Status.Damaged", "Damaged"));
		case ESntBuildingStatus::Destroyed: return FSntBuildingInspectorView::ResolveCityHudText(FName(TEXT("Status.Destroyed")), LOCTEXT("Status.Destroyed", "Destroyed"));
		default:                            return FSntBuildingInspectorView::ResolveCityHudText(FName(TEXT("Status.Unknown")), LOCTEXT("Status.Unknown", "Unknown"));
		}
	}

	FText ResolveVehicleStatusText(const ESntVehicleStatus Status)
	{
		switch (Status)
		{
		case ESntVehicleStatus::Roaming: return FSntBuildingInspectorView::ResolveCityHudText(FName(TEXT("VehicleStatus.Roaming")), LOCTEXT("VehicleStatus.Roaming", "Roaming"));
		case ESntVehicleStatus::Stopped: return FSntBuildingInspectorView::ResolveCityHudText(FName(TEXT("VehicleStatus.Stopped")), LOCTEXT("VehicleStatus.Stopped", "Stopped"));
		default:                         return FSntBuildingInspectorView::ResolveCityHudText(FName(TEXT("VehicleStatus.Inactive")), LOCTEXT("VehicleStatus.Inactive", "Inactive"));
		}
	}
}

FText FSntBuildingInspectorView::ResolveCityHudText(const FName Key, const FText& Fallback)
{
	if (Key.IsNone())
	{
		return Fallback;
	}

	FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(GCityHudStringTableId);
	if (!Table.IsValid())
	{
		// String-table assets register on load; pull it in on first use (editor/PIE/headless).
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

FSntBuildingInspectorView FSntBuildingInspectorView::FromRecord(const FSntBuildingRecord& Record, const FSntEntityId Id)
{
	FSntBuildingInspectorView View;
	View.bValid = true;

	// Display name: record carries a string-table KEY, never a literal.
	View.DisplayName = ResolveCityHudText(Record.DisplayNameKey, LOCTEXT("Summary.UnnamedBuilding", "Unnamed Building"));

	// Type: from the definition tag (reflects the record), placeholder when None.
	View.TypeText = Record.DefinitionTag.IsNone()
		? LOCTEXT("Summary.UnknownType", "Unknown Type")
		: FText::FromName(Record.DefinitionTag);

	View.StatusText = ResolveStatusText(Record.Status);

	// Presentation/debug id only - never used for lookups.
	View.DebugIdText = FText::FromString(Id.ToString());

	return View;
}

FSntBuildingInspectorView FSntBuildingInspectorView::FromVehicleRecord(const FSntVehicleRecord& Record, const FSntEntityId Id)
{
	FSntBuildingInspectorView View;
	View.bValid = true;
	View.DisplayName = ResolveCityHudText(Record.DisplayNameKey, LOCTEXT("Summary.UnnamedVehicle", "Unnamed Vehicle"));
	View.TypeText = Record.DefinitionTag.IsNone()
		? LOCTEXT("Summary.UnknownType", "Unknown Type")
		: FText::FromName(Record.DefinitionTag);
	View.StatusText = ResolveVehicleStatusText(Record.Status);
	View.DebugIdText = FText::FromString(Id.ToString());
	return View;
}

#undef LOCTEXT_NAMESPACE
