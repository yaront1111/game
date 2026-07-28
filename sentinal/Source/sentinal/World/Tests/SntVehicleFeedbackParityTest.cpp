// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "SntVehicle.h"
#include "SntSelectionFeedbackComponent.h"

#include "Misc/AutomationTest.h"
#include "UObject/UObjectGlobals.h"

// Headless parity guard for H-3.4: a vehicle drives the SAME shared non-destructive indicator
// (USntSelectionFeedbackComponent) that buildings use, through the C++ ISntSelectable path — NOT the
// empty AStrategyUnit::BP_UnitSelected Blueprint event. ASntVehicle is UCLASS(abstract), so the CDO
// is used (GetMutableDefault is valid for abstract classes; its default subobjects exist). The verbs
// only toggle the component's RHI-free state bools, so this is -nullrhi/-nosound-safe (no playback,
// no rendered pixels asserted — the in-PIE/mixed-selection visual is the human screenshot).

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntVehicleFeedbackParityTest,
	"Sentinal.Selection.VehicleFeedbackParity",
	EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)

bool FSntVehicleFeedbackParityTest::RunTest(const FString& Parameters)
{
	ASntVehicle* Vehicle = GetMutableDefault<ASntVehicle>();
	TestNotNull(TEXT("ASntVehicle CDO exists"), Vehicle);
	if (Vehicle == nullptr)
	{
		return false;
	}

	// (1) The vehicle COMPOSES the shared indicator — same class buildings use (parity, no BP path).
	const USntSelectionFeedbackComponent* Feedback = Vehicle->GetFeedbackComponent();
	TestNotNull(TEXT("Vehicle composes a USntSelectionFeedbackComponent (shared building indicator)"), Feedback);
	if (Feedback == nullptr)
	{
		return false;
	}

	// (2) The C++ ISntSelectable verbs drive that component's observable state (no Blueprint needed).
	Vehicle->OnSntSelected();
	TestTrue(TEXT("OnSntSelected marks the shared indicator selected"), Feedback->IsSelected());
	TestTrue(TEXT("OnSntSelected shows the shared indicator"), Feedback->IsIndicatorVisible());

	Vehicle->OnSntDeselected();
	TestFalse(TEXT("OnSntDeselected clears selected"), Feedback->IsSelected());
	TestFalse(TEXT("OnSntDeselected hides the shared indicator"), Feedback->IsIndicatorVisible());

	Vehicle->OnSntHovered();
	TestTrue(TEXT("OnSntHovered marks the shared indicator hovered"), Feedback->IsHovered());
	TestTrue(TEXT("OnSntHovered shows the shared indicator"), Feedback->IsIndicatorVisible());

	Vehicle->OnSntUnhovered();
	TestFalse(TEXT("OnSntUnhovered clears hovered"), Feedback->IsHovered());
	TestFalse(TEXT("OnSntUnhovered hides the shared indicator"), Feedback->IsIndicatorVisible());

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
