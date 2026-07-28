#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "SntBuildingRecord.h"
#include "SntBuildingTypes.h"
#include "SntCityHUDWidget.h"

// Headless (-nullrhi) smoke test for the PURE selection-summary derivation
// (USntCityHUDWidget::BuildSummaryFromRecord). No UMG/AHUD instantiation. Mutation-resistant.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntCityHUDSummaryTest,
	"Sentinal.UI.CityHUD.Summary",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntCityHUDSummaryTest::RunTest(const FString& Parameters)
{
	// (2) Unknown display-name key -> explicit placeholder FText: non-empty AND != raw key.
	{
		FSntBuildingRecord Record;
		Record.DisplayNameKey = FName(TEXT("Nonexistent.Key.XYZ"));
		Record.Status = ESntBuildingStatus::Active;
		const FSntSelectionSummary Summary = USntCityHUDWidget::BuildSummaryFromRecord(Record);
		TestTrue(TEXT("bHasSelection is true for a record"), Summary.bHasSelection);
		TestFalse(TEXT("Unknown-key display name is non-empty"), Summary.DisplayName.IsEmpty());
		TestNotEqual(TEXT("Unknown-key display name is not the raw key"),
			Summary.DisplayName.ToString(), FString(TEXT("Nonexistent.Key.XYZ")));
	}

	// (3) Two distinct statuses -> StatusText differs and each is non-empty.
	{
		FSntBuildingRecord ActiveRecord;
		ActiveRecord.Status = ESntBuildingStatus::Active;
		FSntBuildingRecord DamagedRecord;
		DamagedRecord.Status = ESntBuildingStatus::Damaged;
		const FText ActiveStatus = USntCityHUDWidget::BuildSummaryFromRecord(ActiveRecord).StatusText;
		const FText DamagedStatus = USntCityHUDWidget::BuildSummaryFromRecord(DamagedRecord).StatusText;
		TestFalse(TEXT("Active status text non-empty"), ActiveStatus.IsEmpty());
		TestFalse(TEXT("Damaged status text non-empty"), DamagedStatus.IsEmpty());
		TestNotEqual(TEXT("Active vs Damaged status text differ"),
			ActiveStatus.ToString(), DamagedStatus.ToString());
	}

	// (4) Missing Type.* entries use a friendly placeholder and never expose the machine tag.
	{
		FSntBuildingRecord Record;
		Record.DefinitionTag = FName(TEXT("Missing.Machine.Tag"));
		const FText TypeText = USntCityHUDWidget::BuildSummaryFromRecord(Record).TypeText;
		TestEqual(TEXT("Missing type key uses the friendly placeholder"),
			TypeText.ToString(), FString(TEXT("Unknown Type")));
		TestNotEqual(TEXT("Missing type key never exposes the raw tag"),
			TypeText.ToString(), Record.DefinitionTag.ToString());
	}

	// (1) Known key present in ST_CityHUD -> resolved from the table: non-empty, not the
	// raw key, and not the missing-key placeholder. (Requires ST_CityHUD authored in step 7.)
	{
		FSntBuildingRecord Record;
		Record.DisplayNameKey = FName(TEXT("Test.KnownBuilding"));
		const FSntSelectionSummary Summary = USntCityHUDWidget::BuildSummaryFromRecord(Record);
		TestFalse(TEXT("Known-key display name non-empty"), Summary.DisplayName.IsEmpty());
		TestNotEqual(TEXT("Known-key display name is not the raw key"),
			Summary.DisplayName.ToString(), FString(TEXT("Test.KnownBuilding")));
		TestNotEqual(TEXT("Known-key display name resolved from table (not the placeholder)"),
			Summary.DisplayName.ToString(), FString(TEXT("Unnamed Building")));
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
