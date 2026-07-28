// Must match the guard on USntUIModelSubsystem's DevRequest* API: those methods are editor-only, so a
// test that calls them must not be compiled into a Development GAME target (where WITH_DEV_AUTOMATION_TESTS
// is still on but WITH_EDITOR is not) or the module won't link.
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "SntSimulationSubsystem.h"
#include "SntUIModelSubsystem.h"
#include "Tests/AutomationCommon.h"

// Headless (-nullrhi) parity test for the P2-2.1.4 read-only clock view seam: the HUD-facing
// FSntSimClockView must mirror the AUTHORITATIVE subsystem-owned clock exactly, the dev-only request
// path must be the sole mutation route, and the query must fail closed when no simulation is reachable.
//
// Deliberately compares the view against the SAME USntSimulationSubsystem-owned clock that
// QuerySimClockView reads (driven through the real private TickAdvance via the friended accessor
// below). Advancing a local FSntSimClock instead would be a false green, because the query never
// looks at it.

// Drives the real private tick hook. Must live at global scope to match the friend declaration in
// SntSimulationSubsystem.h (same convention as FSntSimulationWriteAccessTestKey).
struct FSntSimClockViewTestAccess
{
	static void Advance(USntSimulationSubsystem& Simulation, float DeltaSeconds)
	{
		Simulation.TickAdvance(DeltaSeconds);
	}
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntSimClockViewModelTest,
	"Sentinal.UI.SimClockViewModel.MirrorsAuthoritativeClock",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntSimClockViewModelTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("Create transient game world"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	WorldWrapper.ForwardErrorMessages(this);

	UWorld* World = WorldWrapper.GetTestWorld();
	UGameInstance* GameInstance = World != nullptr ? World->GetGameInstance() : nullptr;
	TestNotNull(TEXT("Test world has a GameInstance"), GameInstance);
	if (GameInstance == nullptr)
	{
		return false;
	}

	USntSimulationSubsystem* Simulation = GameInstance->GetSubsystem<USntSimulationSubsystem>();
	USntUIModelSubsystem* UIModel = GameInstance->GetSubsystem<USntUIModelSubsystem>();
	TestNotNull(TEXT("USntSimulationSubsystem auto-created"), Simulation);
	TestNotNull(TEXT("USntUIModelSubsystem auto-created"), UIModel);
	if (Simulation == nullptr || UIModel == nullptr)
	{
		return false;
	}

	// (1) Speed changes go ONLY through the dev request path — never a direct setter call from UI code.
	TestTrue(TEXT("Dev request accepts a legal speed (Double)"),
		UIModel->DevRequestSetSimSpeed(ESntSimSpeed::Double));
	TestTrue(TEXT("Dev request accepts unpaused"), UIModel->DevRequestSetSimPaused(false));
	TestEqual(TEXT("Simulation speed actually changed via the request path"),
		static_cast<uint8>(Simulation->GetSimSpeed()), static_cast<uint8>(ESntSimSpeed::Double));

	// Advance the REAL owned clock by more than one 100ms quantum so tick/time are non-trivially > 0.
	FSntSimClockViewTestAccess::Advance(*Simulation, 0.25f);

	FSntSimClockView View;
	TestTrue(TEXT("QuerySimClockView succeeds with a live simulation"), UIModel->QuerySimClockView(View));
	TestTrue(TEXT("View reports itself valid"), View.bValid);

	// The parity assertions: the view must equal the authoritative getters EXACTLY. Comparing against the
	// live getters (rather than hardcoded numbers) keeps this robust to quantum/config changes while still
	// failing on any projection bug.
	TestEqual(TEXT("View Tick mirrors the authoritative clock"),
		View.Tick, Simulation->GetSimClock().GetCurrentTick());
	TestEqual(TEXT("View ElapsedSimTimeMs mirrors the authoritative clock"),
		View.ElapsedSimTimeMs, Simulation->GetSimClock().GetElapsedMs());
	TestEqual(TEXT("View bPaused mirrors the authoritative pause state"),
		View.bPaused, Simulation->IsSimPaused());
	TestEqual(TEXT("View Speed mirrors the authoritative speed"),
		static_cast<uint8>(View.Speed), static_cast<uint8>(Simulation->GetSimSpeed()));

	// Guards the parity assertions above from passing trivially on a frozen 0 == 0 clock.
	TestTrue(TEXT("Advance actually released whole ticks (parity is not 0==0)"), View.Tick > 0);
	TestTrue(TEXT("Elapsed sim time advanced with the ticks"), View.ElapsedSimTimeMs > 0);
	// Localization contract (rail: no player-facing clock literal). The persisted-key audit in
	// SntCityHUDStringsTest covers each table entry; this live assertion proves the resolved summary is
	// non-empty, does not leak a key, and embeds the authoritative value.
	TestFalse(TEXT("SummaryText is populated for the HUD"), View.SummaryText.IsEmpty());
	const FString SummaryString = View.SummaryText.ToString();
	TestFalse(TEXT("SummaryText does not leak a raw string-table key"), SummaryString.Contains(TEXT("Clock.")));
	TestFalse(TEXT("SummaryText is not an unresolved-key placeholder"),
		SummaryString.Contains(TEXT("Clock.Format.Summary")));
	// The formatted summary must actually carry the live tick value, proving it is built from the view and
	// not a static placeholder string. Compared via FText::AsNumber rather than a raw %lld printf because
	// the summary is culture-formatted (a grouped "1,234" would never contain "1234").
	TestTrue(TEXT("SummaryText embeds the live tick value"),
		SummaryString.Contains(FText::AsNumber(View.Tick).ToString()));

	// (2) Pause through the request path freezes tick AND derived time across a further advance.
	TestTrue(TEXT("Dev request accepts pause"), UIModel->DevRequestSetSimPaused(true));
	FSntSimClockView PausedView;
	TestTrue(TEXT("Query succeeds while paused"), UIModel->QuerySimClockView(PausedView));
	TestTrue(TEXT("View reports paused"), PausedView.bPaused);

	const int64 TickAtPause = PausedView.Tick;
	const int64 TimeAtPause = PausedView.ElapsedSimTimeMs;
	FSntSimClockViewTestAccess::Advance(*Simulation, 0.5f);

	FSntSimClockView AfterPausedAdvance;
	TestTrue(TEXT("Query succeeds after a paused advance"), UIModel->QuerySimClockView(AfterPausedAdvance));
	TestEqual(TEXT("Tick is frozen while paused"), AfterPausedAdvance.Tick, TickAtPause);
	TestEqual(TEXT("Derived sim time is frozen while paused"), AfterPausedAdvance.ElapsedSimTimeMs, TimeAtPause);
	TestEqual(TEXT("Paused view still mirrors the authoritative clock"),
		AfterPausedAdvance.Tick, Simulation->GetSimClock().GetCurrentTick());

	// (3) An out-of-range enum cast must be rejected at the request boundary, leaving speed untouched.
	const ESntSimSpeed SpeedBeforeInvalid = Simulation->GetSimSpeed();
	TestFalse(TEXT("Dev request rejects an out-of-range speed cast"),
		UIModel->DevRequestSetSimSpeed(static_cast<ESntSimSpeed>(255)));
	TestEqual(TEXT("Rejected speed request left the authoritative speed unchanged"),
		static_cast<uint8>(Simulation->GetSimSpeed()), static_cast<uint8>(SpeedBeforeInvalid));

	// (4) Fail closed with no reachable simulation: the query must reset a PREFILLED output and return
	// false rather than leaking stale data or crashing.
	//
	// The outer MUST be a UGameInstance: UGameInstanceSubsystem declares ClassWithin=UGameInstance, so
	// NewObject<USntUIModelSubsystem>() with no outer lands in the transient package and trips a handled
	// ensure ("created in invalid Outer"), which fails the test. A BARE NewObject<UGameInstance> is never
	// Init()'d, so its subsystem collection stays empty and GetSubsystem<USntSimulationSubsystem>()
	// returns null (verified against FSubsystemCollectionBase::GetSubsystemInternal: empty SubsystemMap +
	// null Initialization falls through to nullptr without asserting). That gives a legitimately
	// simulation-less UI model without an invalid outer.
	UGameInstance* BareGameInstance = NewObject<UGameInstance>();
	USntUIModelSubsystem* Orphan =
		BareGameInstance != nullptr ? NewObject<USntUIModelSubsystem>(BareGameInstance) : nullptr;
	TestNotNull(TEXT("Simulation-less UI model constructs"), Orphan);
	if (Orphan != nullptr)
	{
		FSntSimClockView Prefilled;
		Prefilled.bValid = true;
		Prefilled.Tick = 123456;
		Prefilled.ElapsedSimTimeMs = 999999;
		Prefilled.bPaused = true;
		Prefilled.Speed = ESntSimSpeed::Quadruple;

		TestFalse(TEXT("Query fails with no reachable simulation"), Orphan->QuerySimClockView(Prefilled));
		TestFalse(TEXT("Failed query reset bValid"), Prefilled.bValid);
		TestEqual(TEXT("Failed query reset Tick"), Prefilled.Tick, static_cast<int64>(0));
		TestEqual(TEXT("Failed query reset ElapsedSimTimeMs"), Prefilled.ElapsedSimTimeMs, static_cast<int64>(0));
		TestFalse(TEXT("Failed query reset bPaused"), Prefilled.bPaused);
		TestEqual(TEXT("Failed query reset Speed to Normal"),
			static_cast<uint8>(Prefilled.Speed), static_cast<uint8>(ESntSimSpeed::Normal));

		// A dev request with no reachable simulation must no-op and report failure, not crash.
		TestFalse(TEXT("Orphan dev pause request fails closed"), Orphan->DevRequestSetSimPaused(true));
		TestFalse(TEXT("Orphan dev speed request fails closed"),
			Orphan->DevRequestSetSimSpeed(ESntSimSpeed::Double));
	}

	// (5) Anti-authority: the read path must not have mutated the authoritative clock. Unpause and confirm
	// the clock resumes from exactly where it froze rather than having drifted behind the queries.
	TestTrue(TEXT("Dev request accepts unpause"), UIModel->DevRequestSetSimPaused(false));
	TestEqual(TEXT("Clock still sits at the frozen tick after all the reads"),
		Simulation->GetSimClock().GetCurrentTick(), TickAtPause);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
