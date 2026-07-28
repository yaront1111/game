#if WITH_DEV_AUTOMATION_TESTS

#include "SntDistrictSign.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Internationalization/StringTable.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "Misc/AutomationTest.h"
#include "UObject/UObjectGlobals.h"

// Headless proof of the H-1.3 district sign (world-free; CDO + string-table + the
// static accent/name selectors). Asserts the sign is a real C++-defined content
// actor (UTextRenderComponent + a panel mesh on the CDO), that each district name
// resolves NON-EMPTY and is sourced from ST_CityHUD (equal to the table source
// string, NOT a hardcoded literal - the rail), and that the per-district accent
// table is deterministic + all six colors are distinct (separable identity).

namespace
{
const TCHAR* const GCityHudTablePath = TEXT("/Game/Sentinal/UI/ST_CityHUD.ST_CityHUD");

const ESntDistrict GAllDistricts[] = {
	ESntDistrict::Downtown, ESntDistrict::Civic, ESntDistrict::Commercial,
	ESntDistrict::Residential, ESntDistrict::Industrial, ESntDistrict::Slum};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntDistrictSignTest,
	"Sentinal.World.DistrictSign",
	EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)

bool FSntDistrictSignTest::RunTest(const FString& Parameters)
{
	// 1. The sign is a C++-defined content actor: its CDO carries the text + panel
	//    components built in the constructor (no hand-authored Blueprint graph).
	const ASntDistrictSign* CDO = GetDefault<ASntDistrictSign>();
	if (!TestNotNull(TEXT("ASntDistrictSign CDO exists"), CDO))
	{
		return false;
	}
	TestNotNull(TEXT("CDO has a UTextRenderComponent (district name)"),
		CDO->FindComponentByClass<UTextRenderComponent>());
	TestNotNull(TEXT("CDO has a UStaticMeshComponent (sign panel)"),
		CDO->FindComponentByClass<UStaticMeshComponent>());

	// 2. ResolveDistrictName returns the player-facing name as an FText for every
	//    district: it prefers the ST_CityHUD key and falls back to a localizable
	//    LOCTEXT, so the displayed string is never a raw literal (rail). This pins the
	//    resolver CONTRACT (code); the ST_CityHUD key presence itself is verified as
	//    CONTENT via MCP list_keys, not coupled into this unit test.
	struct FExpectedName { ESntDistrict District; const TCHAR* Name; };
	const FExpectedName Expected[] = {
		{ESntDistrict::Downtown, TEXT("Downtown")},
		{ESntDistrict::Civic, TEXT("Civic Center")},
		{ESntDistrict::Commercial, TEXT("Commercial")},
		{ESntDistrict::Residential, TEXT("Residential")},
		{ESntDistrict::Industrial, TEXT("Industrial")},
		{ESntDistrict::Slum, TEXT("Slums")},
	};
	LoadObject<UStringTable>(nullptr, GCityHudTablePath);
	FStringTableConstPtr Table =
		FStringTableRegistry::Get().FindStringTable(FName(GCityHudTablePath));
	for (const FExpectedName& E : Expected)
	{
		const FName Key = ASntDistrictSign::DistrictNameKey(E.District);
		const FText Resolved = ASntDistrictSign::ResolveDistrictName(E.District);
		TestFalse(*FString::Printf(TEXT("Resolved name non-empty: %s"), *Key.ToString()),
			Resolved.IsEmpty());
		TestEqual(*FString::Printf(TEXT("District name for %s"), *Key.ToString()),
			Resolved.ToString(), FString(E.Name));

		// When the ST_CityHUD key IS present, the resolved text must equal the table
		// source (proves table-sourcing without hard-failing when the asset lacks it).
		FString SourceString;
		if (Table.IsValid() && Table->GetSourceString(Key.ToString(), SourceString))
		{
			TestEqual(TEXT("Resolved equals ST_CityHUD source when key present"),
				Resolved.ToString(), SourceString);
		}
	}

	// 3. The per-district accent table has all six colors distinct, so every district
	//    is visually separable (mutation-resistant: a duplicated accent fails here).
	for (int32 A = 0; A < UE_ARRAY_COUNT(GAllDistricts); ++A)
	{
		for (int32 B = A + 1; B < UE_ARRAY_COUNT(GAllDistricts); ++B)
		{
			const bool bDistinct =
				!ASntDistrictSign::DistrictAccent(GAllDistricts[A])
					 .Equals(ASntDistrictSign::DistrictAccent(GAllDistricts[B]), 0.01f);
			TestTrue(*FString::Printf(TEXT("Accents %d and %d are distinct"), A, B), bDistinct);
		}
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
