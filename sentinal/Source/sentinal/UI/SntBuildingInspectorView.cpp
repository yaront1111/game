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
	const FName GInspectorStringTableId(TEXT("/Game/Sentinal/UI/ST_CityHUD.ST_CityHUD"));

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

	FText ResolveDistrictText(const ESntDistrict District)
	{
		switch (District)
		{
		case ESntDistrict::Downtown:    return FSntBuildingInspectorView::ResolveCityHudText(FName(TEXT("District.Downtown")), LOCTEXT("District.Downtown", "Downtown"));
		case ESntDistrict::Civic:       return FSntBuildingInspectorView::ResolveCityHudText(FName(TEXT("District.Civic")), LOCTEXT("District.Civic", "Civic Center"));
		case ESntDistrict::Commercial:  return FSntBuildingInspectorView::ResolveCityHudText(FName(TEXT("District.Commercial")), LOCTEXT("District.Commercial", "Commercial"));
		case ESntDistrict::Residential: return FSntBuildingInspectorView::ResolveCityHudText(FName(TEXT("District.Residential")), LOCTEXT("District.Residential", "Residential"));
		case ESntDistrict::Industrial:  return FSntBuildingInspectorView::ResolveCityHudText(FName(TEXT("District.Industrial")), LOCTEXT("District.Industrial", "Industrial"));
		case ESntDistrict::Slum:        return FSntBuildingInspectorView::ResolveCityHudText(FName(TEXT("District.Slum")), LOCTEXT("District.Slum", "Slums"));
		default:                        return FSntBuildingInspectorView::ResolveCityHudText(FName(TEXT("District.Unknown")), LOCTEXT("District.Unknown", "Unknown District"));
		}
	}
}

FText FSntBuildingInspectorView::ResolveCityHudText(const FName Key, const FText& Fallback)
{
	if (Key.IsNone())
	{
		return Fallback;
	}

	FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(GInspectorStringTableId);
	if (!Table.IsValid())
	{
		// String-table assets register on load; pull it in on first use (editor/PIE/headless).
		LoadObject<UStringTable>(nullptr, *GInspectorStringTableId.ToString());
		Table = FStringTableRegistry::Get().FindStringTable(GInspectorStringTableId);
	}

	FString SourceString;
	if (Table.IsValid() && Table->GetSourceString(Key.ToString(), SourceString))
	{
		return FText::FromStringTable(GInspectorStringTableId, Key.ToString());
	}
	return Fallback;
}

FText FSntBuildingInspectorView::ResolveTypeText(const FName DefinitionTag)
{
	const FText UnknownType = LOCTEXT("Summary.UnknownType", "Unknown Type");
	if (DefinitionTag.IsNone())
	{
		return UnknownType;
	}

	const FName TypeKey(*(FString(TEXT("Type.")) + DefinitionTag.ToString()));
	return ResolveCityHudText(TypeKey, UnknownType);
}

FSntBuildingInspectorView FSntBuildingInspectorView::FromRecord(const FSntBuildingRecord& Record, const FSntEntityId Id)
{
	FSntBuildingInspectorView View;
	View.bValid = true;

	// Display name: record carries a string-table KEY, never a literal.
	View.DisplayName = ResolveCityHudText(Record.DisplayNameKey, LOCTEXT("Summary.UnnamedBuilding", "Unnamed Building"));

	View.TypeText = ResolveTypeText(Record.DefinitionTag);
	View.DistrictText = ResolveDistrictText(Record.District);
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
	View.TypeText = ResolveTypeText(Record.DefinitionTag);
	View.StatusText = ResolveVehicleStatusText(Record.Status);
	View.DebugIdText = FText::FromString(Id.ToString());
	return View;
}

#undef LOCTEXT_NAMESPACE
