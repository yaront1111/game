#if WITH_DEV_AUTOMATION_TESTS

#include "SntBuilding.h"
#include "Simulation/SntBuildingTypes.h"

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntDistrictAccentTest,
	"Sentinal.World.DistrictAccent",
	EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)

bool FSntDistrictAccentTest::RunTest(const FString& Parameters)
{
	const ESntDistrict Districts[] = {
		ESntDistrict::Downtown, ESntDistrict::Civic, ESntDistrict::Commercial,
		ESntDistrict::Residential, ESntDistrict::Industrial, ESntDistrict::Slum,
	};
	constexpr int32 Count = static_cast<int32>(UE_ARRAY_COUNT(Districts));

	FLinearColor Colors[Count];
	for (int32 i = 0; i < Count; ++i)
	{
		Colors[i] = ASntBuilding::DistrictAccent(Districts[i]);

		// Deterministic: the same district always yields the same accent (pins the const table).
		TestTrue(
			FString::Printf(TEXT("DistrictAccent is deterministic for district %d"), i),
			ASntBuilding::DistrictAccent(Districts[i]).Equals(Colors[i]));

		// Each valid district returns a real accent, not the out-of-range White fallback — catches an
		// enum/table index mismatch that would silently flatten a district to white.
		TestFalse(
			FString::Printf(TEXT("District %d has a real (non-fallback) accent"), i),
			Colors[i].Equals(FLinearColor::White, 0.001f));
	}

	// Every pair of districts must be visually DISTINCT so all six read apart at the play pitch.
	for (int32 i = 0; i < Count; ++i)
	{
		for (int32 j = i + 1; j < Count; ++j)
		{
			TestFalse(
				FString::Printf(TEXT("Districts %d and %d have distinct accents"), i, j),
				Colors[i].Equals(Colors[j], 0.05f));
		}
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
