#if WITH_DEV_AUTOMATION_TESTS

#include "SntBuilding.h"
#include "Simulation/SntBuildingTypes.h"

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntBuildingMassingTest,
	"Sentinal.World.BuildingMassing",
	EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)

bool FSntBuildingMassingTest::RunTest(const FString& Parameters)
{
	// (a) DETERMINISM — Hash01 is pure, so the same (Seed) and the same massing inputs always yield
	// identical results (no clock/rand). Pins the visual-only contract.
	for (int32 Seed = 0; Seed < 8; ++Seed)
	{
		const float H1 = ASntBuilding::Hash01(Seed + 21, Seed * 3 + 5);
		TestEqual(FString::Printf(TEXT("Hash01 deterministic, seed %d"), Seed),
			ASntBuilding::Hash01(Seed + 21, Seed * 3 + 5), H1);
		TestEqual(FString::Printf(TEXT("ShouldSecondSetback deterministic, seed %d"), Seed),
			ASntBuilding::ShouldSecondSetback(ESntDistrict::Commercial, 20.0f, H1),
			ASntBuilding::ShouldSecondSetback(ESntDistrict::Commercial, 20.0f, H1));
	}

	// (b) VARIETY — across a sample of seeds, the Commercial setback decision at a taper-eligible
	// height is NOT all-identical, so the skyline isn't uniform.
	int32 TaperN = 0, BlockyN = 0;
	for (int32 Seed = 0; Seed < 64; ++Seed)
	{
		const float HSet = ASntBuilding::Hash01(Seed + 21, Seed * 3 + 5);
		if (ASntBuilding::ShouldSecondSetback(ESntDistrict::Commercial, 20.0f, HSet)) { ++TaperN; }
		else { ++BlockyN; }
	}
	TestTrue(TEXT("Commercial setback varies — some taper"), TaperN > 0);
	TestTrue(TEXT("Commercial setback varies — some stay blocky"), BlockyN > 0);

	// District/height invariants (mutation-resistant).
	TestTrue(TEXT("Downtown tall always tapers"),
		ASntBuilding::ShouldSecondSetback(ESntDistrict::Downtown, 30.0f, 0.0f));
	TestFalse(TEXT("Downtown short never tapers"),
		ASntBuilding::ShouldSecondSetback(ESntDistrict::Downtown, 5.0f, 0.99f));
	TestFalse(TEXT("Industrial never tapers"),
		ASntBuilding::ShouldSecondSetback(ESntDistrict::Industrial, 40.0f, 0.99f));
	TestFalse(TEXT("Slum never tapers"),
		ASntBuilding::ShouldSecondSetback(ESntDistrict::Slum, 40.0f, 0.99f));
	TestFalse(TEXT("Commercial below the height gate never tapers"),
		ASntBuilding::ShouldSecondSetback(ESntDistrict::Commercial, 10.0f, 0.99f));

	// (c) MIRROR — ASntBuilding::Hash01 must match tools/build_city.py hsh() byte-for-byte so a regen
	// reproduces the same silhouettes (DoD #3). Pin known inputs against the python formula.
	auto PyHsh = [](int32 A, int32 B) -> float
	{
		const int64 Mixed = ((static_cast<int64>(A) * 73856093) ^ (static_cast<int64>(B) * 19349663)
			^ ((static_cast<int64>(A) * 7 + static_cast<int64>(B) * 13) * 83492791)) & 0xffff;
		return static_cast<float>(Mixed) / 65535.0f;
	};
	const int32 PinA[] = {21, 7, 100};
	const int32 PinB[] = {5, 1, 303};
	for (int32 i = 0; i < 3; ++i)
	{
		TestEqual(FString::Printf(TEXT("Hash01 mirrors build_city.py hsh(%d,%d)"), PinA[i], PinB[i]),
			ASntBuilding::Hash01(PinA[i], PinB[i]), PyHsh(PinA[i], PinB[i]));
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
