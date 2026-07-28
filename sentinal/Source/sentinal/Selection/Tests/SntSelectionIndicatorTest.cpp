#if WITH_DEV_AUTOMATION_TESTS

#include "SntSelectionFeedbackComponent.h"

#include "SntBuilding.h"
#include "SntWorldBindingComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

// Headless proof of the H-3.2 NON-DESTRUCTIVE selection indicator. Two tests:
//   1. IndicatorToggling - the component's visibility tracks the select/hover
//      bools with selected outranking hover (RHI-free: GetVisibleFlag() is a plain
//      bool, so a NewObject'd component is enough - no world, no rendering).
//   2. IndicatorNonDestructive - a real ASntBuilding in a transient world proves
//      the indicator never mutates the owner mesh's slot-0 across select/hover/
//      deselect, AND that a RebuildVisual (which reassigns slot-0) cannot clear the
//      ring (it lives on a separate component channel - the anti-fight property).

namespace
{
UStaticMeshComponent* FindComponentByName(const AActor* Actor, const FName Name)
{
	if (Actor == nullptr)
	{
		return nullptr;
	}
	for (UActorComponent* Comp : Actor->GetComponents())
	{
		if (Comp != nullptr && Comp->GetFName() == Name)
		{
			return Cast<UStaticMeshComponent>(Comp);
		}
	}
	return nullptr;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntSelectionIndicatorTogglingTest,
	"Sentinal.Selection.IndicatorToggling",
	EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)

bool FSntSelectionIndicatorTogglingTest::RunTest(const FString& Parameters)
{
	USntSelectionFeedbackComponent* Indicator = NewObject<USntSelectionFeedbackComponent>();
	if (!TestNotNull(TEXT("Indicator component constructs"), Indicator))
	{
		return false;
	}

	TestFalse(TEXT("Indicator starts hidden (logical)"), Indicator->IsIndicatorVisible());
	TestFalse(TEXT("Indicator ring starts hidden (component flag)"), Indicator->GetVisibleFlag());

	Indicator->SetSelected(true);
	TestTrue(TEXT("Selected -> indicator visible (logical)"), Indicator->IsIndicatorVisible());
	TestTrue(TEXT("Selected -> ring visible (component flag)"), Indicator->GetVisibleFlag());

	Indicator->SetSelected(false);
	TestFalse(TEXT("Deselected while not hovered -> hidden"), Indicator->IsIndicatorVisible());
	TestFalse(TEXT("Deselected while not hovered -> ring hidden"), Indicator->GetVisibleFlag());

	Indicator->SetHovered(true);
	TestTrue(TEXT("Hovered -> ring visible"), Indicator->GetVisibleFlag());

	// Selected outranks hover, and a deselect that leaves hover set stays visible.
	Indicator->SetSelected(true);
	TestTrue(TEXT("Selected while hovered -> ring visible"), Indicator->GetVisibleFlag());
	Indicator->SetSelected(false);
	TestTrue(TEXT("Deselect keeps hover -> ring still visible"), Indicator->GetVisibleFlag());
	Indicator->SetHovered(false);
	TestFalse(TEXT("Unhover after deselect -> ring hidden"), Indicator->GetVisibleFlag());

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntSelectionIndicatorNonDestructiveTest,
	"Sentinal.Selection.IndicatorNonDestructive",
	EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)

bool FSntSelectionIndicatorNonDestructiveTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("Create transient game world"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	WorldWrapper.ForwardErrorMessages(this);

	UWorld* World = WorldWrapper.GetTestWorld();
	if (!TestNotNull(TEXT("Test world exists"), World))
	{
		return false;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Name = TEXT("SntIndicatorBuilding");
	ASntBuilding* Building = World->SpawnActor<ASntBuilding>(
		ASntBuilding::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	if (!TestNotNull(TEXT("Building spawns"), Building))
	{
		return false;
	}
	if (USntWorldBindingComponent* Binding = Building->GetWorldBindingComponent())
	{
		Binding->SetStableWorldEntityKey(TEXT("Selection.Test.Indicator.A"));
	}

	TestTrue(TEXT("World begins play"), WorldWrapper.BeginPlayInTestWorld());
	WorldWrapper.ForwardErrorMessages(this);

	UStaticMeshComponent* Mesh = FindComponentByName(Building, TEXT("Mesh"));
	USntSelectionFeedbackComponent* Ring = Building->FindComponentByClass<USntSelectionFeedbackComponent>();
	if (!TestNotNull(TEXT("Building has the podium Mesh component"), Mesh) ||
		!TestNotNull(TEXT("Building owns a selection-feedback ring component"), Ring))
	{
		return false;
	}

	// The ring is its own component, distinct from the podium mesh.
	TestTrue(TEXT("Ring is not the podium mesh"), Ring != Mesh);
	TestFalse(TEXT("Ring starts hidden after build"), Ring->GetVisibleFlag());

	// Baseline: whatever RebuildVisual assigned to the podium slot-0 (the facade).
	UMaterialInterface* const BaselineSlot0 = Mesh->GetMaterial(0);

	// Selecting shows the ring but must NOT touch the podium material slot-0.
	Building->OnSntSelected();
	TestTrue(TEXT("Selected -> ring visible"), Ring->GetVisibleFlag());
	TestTrue(TEXT("Select does not mutate podium slot-0"), Mesh->GetMaterial(0) == BaselineSlot0);

	// Hovering likewise leaves slot-0 untouched.
	Building->OnSntHovered();
	TestTrue(TEXT("Hover does not mutate podium slot-0"), Mesh->GetMaterial(0) == BaselineSlot0);

	// Deselect + unhover hides the ring, still without touching slot-0.
	Building->OnSntDeselected();
	Building->OnSntUnhovered();
	TestFalse(TEXT("Deselected + unhovered -> ring hidden"), Ring->GetVisibleFlag());
	TestTrue(TEXT("Deselect does not mutate podium slot-0"), Mesh->GetMaterial(0) == BaselineSlot0);

	// Anti-fight: a RebuildVisual reassigns the podium slot-0 every call, but the
	// ring lives on a separate channel, so a rebuild cannot clear the selection.
	Building->OnSntSelected();
	TestTrue(TEXT("Re-selected -> ring visible"), Ring->GetVisibleFlag());
	Building->RebuildVisual();
	TestTrue(TEXT("Ring survives RebuildVisual (separate channel)"), Ring->GetVisibleFlag());

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
