#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "UObject/UObjectGlobals.h"
#include "Variant_Strategy/SntCityCameraPawn.h"
#include "Variant_Strategy/SntCityGameMode.h"

// Smoke test for the R3 city-slice GameMode wiring (the new C++ logic): assert the
// ASntCityGameMode CDO spawns the city camera pawn + city player controller + a HUD,
// and that no TopDown class leaks into the city path. Runtime PIE possession + click
// selection are verified separately via the MCP (they need a live PIE world).

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntCitySliceGameModeTest,
	"Sentinal.GameMode.CitySliceWiring",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntCitySliceGameModeTest::RunTest(const FString& Parameters)
{
	const ASntCityGameMode* CityGameMode = GetDefault<ASntCityGameMode>();
	TestNotNull(TEXT("ASntCityGameMode CDO resolves"), CityGameMode);
	if (CityGameMode == nullptr)
	{
		return false;
	}

	const UClass* PawnClass = CityGameMode->DefaultPawnClass.Get();
	TestNotNull(TEXT("DefaultPawnClass is set"), PawnClass);
	if (PawnClass != nullptr)
	{
		const FString PawnName = PawnClass->GetName();
		TestTrue(TEXT("DefaultPawnClass is the city camera pawn"), PawnName.Contains(TEXT("SntCityCameraPawn")));
		TestFalse(TEXT("DefaultPawnClass is not a TopDown pawn"), PawnName.Contains(TEXT("TopDown")));
		TestTrue(TEXT("DefaultPawnClass derives from ASntCityCameraPawn"),
			PawnClass->IsChildOf(ASntCityCameraPawn::StaticClass()));
	}

	const UClass* ControllerClass = CityGameMode->PlayerControllerClass.Get();
	TestNotNull(TEXT("PlayerControllerClass is set"), ControllerClass);
	if (ControllerClass != nullptr)
	{
		const FString ControllerName = ControllerClass->GetName();
		TestTrue(TEXT("PlayerControllerClass is the city controller"), ControllerName.Contains(TEXT("SntCityPlayerController")));
		TestFalse(TEXT("PlayerControllerClass is not a TopDown controller"), ControllerName.Contains(TEXT("TopDown")));
	}

	TestNotNull(TEXT("HUDClass is set (shell)"), CityGameMode->HUDClass.Get());

	// The project's GlobalDefaultGameMode config must resolve to the city GameMode
	// with no TopDown fallback (the "nothing works because TopDown still owns the
	// game" root cause). Read the raw DefaultEngine.ini value headlessly.
	FString GlobalDefaultGameMode;
	const bool bHasGlobalDefault = GConfig->GetString(
		TEXT("/Script/EngineSettings.GameMapsSettings"),
		TEXT("GlobalDefaultGameMode"),
		GlobalDefaultGameMode,
		GEngineIni);
	TestTrue(TEXT("GlobalDefaultGameMode is configured"), bHasGlobalDefault);
	TestTrue(TEXT("GlobalDefaultGameMode resolves to the city GameMode"),
		GlobalDefaultGameMode.Contains(TEXT("SntCityGameMode")));
	TestFalse(TEXT("GlobalDefaultGameMode is not a TopDown GameMode"),
		GlobalDefaultGameMode.Contains(TEXT("TopDown")));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
