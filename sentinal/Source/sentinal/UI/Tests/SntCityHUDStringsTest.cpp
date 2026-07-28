#if WITH_DEV_AUTOMATION_TESTS

#include "Containers/Array.h"
#include "Misc/AutomationTest.h"
#include "SntBuildingInspectorView.h"
#include "SntCityHUDWidget.h"

/*
 * Re-run the HUD/inspector localization audit whenever keys change:
 *   $paths = @('sentinal/Source/sentinal/UI',
 *     'sentinal/Source/sentinal/World/SntDistrictSign.cpp')
 *   rg -n -g '!SntCityHUDStringsTest.cpp' 'ResolveCityHudText|ResolveTableText|GetPlaceholderText|FText::FromStringTable' $paths
 *   rg -n -g '!SntCityHUDStringsTest.cpp' 'FText::FromName|FText::FromString|SetText\s*\(|DrawText\s*\(' $paths
 * Expected: no FText::FromName. The only FText::FromString sites are the non-shipping debug
 * entity ids in SntBuildingInspectorView.cpp (rendered only under !UE_BUILD_SHIPPING).
 * ReferencedCityHudKeys is the audited key list; this test proves each key resolves from
 * ST_CityHUD without relying on a fallback.
 */

namespace
{
	const TArray<FName>& ReferencedCityHudKeys()
	{
		static const TArray<FName> Keys = {
			FName(TEXT("Topbar.ClockSpeed")), FName(TEXT("Topbar.Credits")),
			FName(TEXT("Topbar.AlertCount")), FName(TEXT("Topbar.ClockSpeedLabel")),
			FName(TEXT("Topbar.CreditsLabel")), FName(TEXT("Topbar.AlertsLabel")),
			FName(TEXT("Clock.Format.Summary")), FName(TEXT("Clock.Label.Tick")),
			FName(TEXT("Clock.Label.SimTime")), FName(TEXT("Clock.Label.State")),
			FName(TEXT("Clock.Label.Speed")), FName(TEXT("Clock.State.Running")),
			FName(TEXT("Clock.State.Paused")), FName(TEXT("Clock.Speed.Normal")),
			FName(TEXT("Clock.Speed.Double")), FName(TEXT("Clock.Speed.Quadruple")),
			FName(TEXT("Clock.Speed.Unknown")),
			FName(TEXT("Label.Name")), FName(TEXT("Label.Type")),
			FName(TEXT("Label.Status")), FName(TEXT("Label.District")),
			FName(TEXT("Status.Active")), FName(TEXT("Status.Damaged")),
			FName(TEXT("Status.Destroyed")), FName(TEXT("Status.Unknown")),
			FName(TEXT("VehicleStatus.Roaming")), FName(TEXT("VehicleStatus.Stopped")),
			FName(TEXT("VehicleStatus.Inactive")),
			FName(TEXT("District.Downtown")), FName(TEXT("District.Civic")),
			FName(TEXT("District.Commercial")), FName(TEXT("District.Residential")),
			FName(TEXT("District.Industrial")), FName(TEXT("District.Slum")),
			FName(TEXT("District.Unknown")),
			FName(TEXT("Type.Downtown.Tower")), FName(TEXT("Type.Traffic.Sedan")),
			FName(TEXT("Overlay.SelectionCount")),
			FName(TEXT("Summary.NoSelection")), FName(TEXT("Summary.UnknownType")),
			FName(TEXT("Summary.UnnamedBuilding")), FName(TEXT("Summary.UnnamedVehicle")),
			FName(TEXT("Test.KnownBuilding"))};
		return Keys;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntCityHUDStringsTest,
	"Sentinal.UI.CityHUD.Strings",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntCityHUDStringsTest::RunTest(const FString& Parameters)
{
	const TArray<FName> TopBarKeys = {
		FName(TEXT("Topbar.ClockSpeed")),
		FName(TEXT("Topbar.Credits")),
		FName(TEXT("Topbar.AlertCount")),
		FName(TEXT("Topbar.ClockSpeedLabel")),
		FName(TEXT("Topbar.CreditsLabel")),
		FName(TEXT("Topbar.AlertsLabel"))};

	for (const FName Key : TopBarKeys)
	{
		const FText Resolved = USntCityHUDWidget::GetPlaceholderText(Key);
		TestFalse(*FString::Printf(TEXT("Top-bar key %s resolves non-empty"), *Key.ToString()),
			Resolved.IsEmpty());
	}

	for (const FName Key : ReferencedCityHudKeys())
	{
		const FText Resolved =
			FSntBuildingInspectorView::ResolveCityHudText(Key, FText::GetEmpty());
		TestFalse(*FString::Printf(TEXT("ST_CityHUD key %s exists"), *Key.ToString()),
			Resolved.IsEmpty());
		TestNotEqual(*FString::Printf(TEXT("ST_CityHUD key %s does not leak"), *Key.ToString()),
			Resolved.ToString(), Key.ToString());
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
