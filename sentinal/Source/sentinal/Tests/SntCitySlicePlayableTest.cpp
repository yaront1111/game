#if WITH_DEV_AUTOMATION_TESTS

#include "SntCitySlicePlayableProbe.h"

#include "SntBuilding.h"
#include "SntSelectable.h"
#include "SntWorldBindingComponent.h"
#include "StrategyPlayerController.h"

#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

// Headless proof of the R3 "click a building -> it selects" milestone (the new
// city-slice logic). MCP cannot inject PIE mouse clicks, so this drives the REAL
// cursor-select code path that SelectClick uses after the cursor trace:
// AStrategyPlayerController::DoSelectCommand(loc, additive, HitActor) and
// DragSelectUnits(...) - exercised against record-backed ASntBuilding actors in a
// transient world. It asserts a placed building implements ISntSelectable, that a
// single click selects exactly one with feedback, that replacement/empty-click
// behave, that box-select takes multiple, and that each building binds a valid,
// distinct FSntEntityId. The live PIE possession + visual screenshot is captured
// separately via the editor MCP (it needs a running world + a human click).

namespace
{
TScriptInterface<ISntSelectable> AsSelectable(ASntBuilding* Building)
{
	TScriptInterface<ISntSelectable> Selectable;
	if (Building != nullptr)
	{
		Selectable.SetObject(Building);
		Selectable.SetInterface(Cast<ISntSelectable>(Building));
	}
	return Selectable;
}

ASntBuilding* SpawnBuilding(UWorld& World, const FVector& Location, const FName StableKey, const TCHAR* ActorName)
{
	FActorSpawnParameters SpawnParams;
	SpawnParams.Name = ActorName;

	ASntBuilding* Building = World.SpawnActor<ASntBuilding>(
		ASntBuilding::StaticClass(), Location, FRotator::ZeroRotator, SpawnParams);
	if (Building != nullptr)
	{
		if (USntWorldBindingComponent* Binding = Building->GetWorldBindingComponent())
		{
			Binding->SetStableWorldEntityKey(StableKey);
		}
	}
	return Building;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntCitySliceClickSelectTest,
	"Sentinal.City.ClickSelectsRecordBackedBuilding",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntCitySliceClickSelectTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("Create transient game world"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	WorldWrapper.ForwardErrorMessages(this);

	UWorld* World = WorldWrapper.GetTestWorld();
	TestNotNull(TEXT("Test world exists"), World);
	if (World == nullptr)
	{
		return false;
	}

	// Two record-backed buildings stand in for placed LVL_City hero buildings.
	ASntBuilding* BuildingA = SpawnBuilding(
		*World, FVector(0.0, 0.0, 0.0), TEXT("City.Test.ClickSelect.A"), TEXT("SntClickSelectBuildingA"));
	ASntBuilding* BuildingB = SpawnBuilding(
		*World, FVector(2000.0, 0.0, 0.0), TEXT("City.Test.ClickSelect.B"), TEXT("SntClickSelectBuildingB"));
	ASntCitySlicePlayableController* Controller = World->SpawnActor<ASntCitySlicePlayableController>();

	TestNotNull(TEXT("Building A spawns"), BuildingA);
	TestNotNull(TEXT("Building B spawns"), BuildingB);
	TestNotNull(TEXT("Probe city controller spawns"), Controller);
	if (BuildingA == nullptr || BuildingB == nullptr || Controller == nullptr)
	{
		return false;
	}

	TestTrue(TEXT("World begins play"), WorldWrapper.BeginPlayInTestWorld());
	WorldWrapper.ForwardErrorMessages(this);

	// A placed building is recognised by the cursor-trace select gate (it
	// implements ISntSelectable, exactly what DoSelectCommand/HUD filter on) and
	// is record-backed (binds a valid, distinct simulation entity id).
	TestTrue(TEXT("Placed building implements ISntSelectable"),
		BuildingA->GetClass()->ImplementsInterface(USntSelectable::StaticClass()));

	USntWorldBindingComponent* BindingA = BuildingA->GetWorldBindingComponent();
	USntWorldBindingComponent* BindingB = BuildingB->GetWorldBindingComponent();
	TestNotNull(TEXT("Building A owns a world binding component"), BindingA);
	TestNotNull(TEXT("Building B owns a world binding component"), BindingB);
	if (BindingA == nullptr || BindingB == nullptr)
	{
		return false;
	}
	TestTrue(TEXT("Building A binds a valid record id"), BindingA->GetRuntimeId().IsValid());
	TestTrue(TEXT("Building B binds a valid record id"), BindingB->GetRuntimeId().IsValid());
	TestNotEqual(TEXT("Buildings bind distinct record ids"),
		BindingA->GetRuntimeId().GetValue(), BindingB->GetRuntimeId().GetValue());

	// Single click (cursor trace -> DoSelectCommand with the hit building) selects
	// exactly one building and shows selection feedback.
	const bool bSelectedA = Controller->DoSelectCommand(BuildingA->GetActorLocation(), false, BuildingA);
	TestTrue(TEXT("Single click on a building selects it"), bSelectedA);
	TestEqual(TEXT("Exactly one building is selected"), Controller->GetSelectedUnits().Num(), 1);
	TestTrue(TEXT("Selected entry is building A"),
		Controller->GetSelectedUnits().Num() == 1 && Controller->GetSelectedUnits()[0].GetObject() == BuildingA);
	TestTrue(TEXT("Building A shows selection feedback"), BuildingA->IsSntSelected());
	TestFalse(TEXT("Building B is not selected"), BuildingB->IsSntSelected());

	// Clicking another building replaces the selection (still exactly one) and
	// moves the feedback with it.
	Controller->DoSelectCommand(BuildingB->GetActorLocation(), false, BuildingB);
	TestEqual(TEXT("Replacement keeps exactly one selected"), Controller->GetSelectedUnits().Num(), 1);
	TestTrue(TEXT("Building B now shows selection feedback"), BuildingB->IsSntSelected());
	TestFalse(TEXT("Building A feedback clears on replacement"), BuildingA->IsSntSelected());

	// Clicking empty space (no hit actor) deselects.
	Controller->DoSelectCommand(FVector(50000.0, 50000.0, 0.0), false, nullptr);
	TestEqual(TEXT("Empty-space click clears the selection"), Controller->GetSelectedUnits().Num(), 0);
	TestFalse(TEXT("Building B feedback clears on empty click"), BuildingB->IsSntSelected());

	// Box-select (marquee -> DragSelectUnits) selects multiple buildings.
	TArray<TScriptInterface<ISntSelectable>> Boxed;
	Boxed.Add(AsSelectable(BuildingA));
	Boxed.Add(AsSelectable(BuildingB));
	Controller->DragSelectUnits(Boxed);
	TestEqual(TEXT("Box-select selects both buildings"), Controller->GetSelectedUnits().Num(), 2);
	TestTrue(TEXT("Building A is selected by box-select"), BuildingA->IsSntSelected());
	TestTrue(TEXT("Building B is selected by box-select"), BuildingB->IsSntSelected());

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
