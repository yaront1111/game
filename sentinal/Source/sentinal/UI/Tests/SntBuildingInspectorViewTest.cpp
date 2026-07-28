#if WITH_DEV_AUTOMATION_TESTS

#include "SntBuildingInspectorView.h"

#include "Misc/AutomationTest.h"
#include "SntBuildingRecord.h"
#include "SntBuildingTypes.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntBuildingInspectorTypeTextTest,
	"Sentinal.UI.BuildingInspectorView.TypeTextIsFriendly",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntBuildingInspectorTypeTextTest::RunTest(const FString& Parameters)
{
	const FText Unknown = FSntBuildingInspectorView::ResolveTypeText(NAME_None);
	TestEqual(TEXT("None uses the friendly placeholder"), Unknown.ToString(), FString(TEXT("Unknown Type")));

	const FName MissingTag(TEXT("Missing.Machine.Tag"));
	const FText Missing = FSntBuildingInspectorView::ResolveTypeText(MissingTag);
	TestEqual(TEXT("Missing type key uses the friendly placeholder"), Missing.ToString(), Unknown.ToString());
	TestNotEqual(TEXT("Missing type key never exposes the raw machine tag"),
		Missing.ToString(), MissingTag.ToString());

	const FText Known = FSntBuildingInspectorView::ResolveTypeText(FName(TEXT("Downtown.Tower")));
	TestEqual(TEXT("Known type key resolves its friendly string-table value"),
		Known.ToString(), FString(TEXT("Downtown Tower")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntBuildingInspectorDistrictTextTest,
	"Sentinal.UI.BuildingInspectorView.DistrictTextIsFriendly",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntBuildingInspectorDistrictTextTest::RunTest(const FString& Parameters)
{
	struct FDistrictCase
	{
		ESntDistrict District;
		const TCHAR* Expected;
	};
	const FDistrictCase Cases[] = {
		{ESntDistrict::Downtown, TEXT("Downtown")},
		{ESntDistrict::Civic, TEXT("Civic Center")},
		{ESntDistrict::Commercial, TEXT("Commercial")},
		{ESntDistrict::Residential, TEXT("Residential")},
		{ESntDistrict::Industrial, TEXT("Industrial")},
		{ESntDistrict::Slum, TEXT("Slums")},
	};

	for (const FDistrictCase& TestCase : Cases)
	{
		FSntBuildingRecord Record;
		Record.District = TestCase.District;
		const FText DistrictText = FSntBuildingInspectorView::FromRecord(Record, FSntEntityId{}).DistrictText;
		TestFalse(TEXT("District text is never empty"), DistrictText.IsEmpty());
		TestEqual(TEXT("District resolves to its friendly string-table value"),
			DistrictText.ToString(), FString(TestCase.Expected));
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
