// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "SntSelectionTestProbe.h"
#include "SntCityPlayerController.h"

#include "Misc/AutomationTest.h"

namespace
{
using FSntSelectable = TScriptInterface<ISntSelectable>;

// Apply one tick's worth of hover transition: diff (Current -> NewHovered) through the production
// helper and fire the returned exit/enter verbs, exactly as ASntCityPlayerController::UpdateHover
// does. Returns the new current hover so a test can chain frames.
FSntSelectable StepHover(const FSntSelectable& Current, const FSntSelectable& NewHovered)
{
	FSntSelectable ToUnhover;
	FSntSelectable ToHover;
	ASntCityPlayerController::ComputeHoverTransition(Current, NewHovered, ToUnhover, ToHover);

	if (ToUnhover.GetInterface() != nullptr)
	{
		ToUnhover->OnSntUnhovered();
	}
	if (ToHover.GetInterface() != nullptr)
	{
		ToHover->OnSntHovered();
	}
	return NewHovered;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntHoverTransitionTest,
	"Sentinal.Selection.HoverTransition",
	EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)

bool FSntHoverTransitionTest::RunTest(const FString& Parameters)
{
	USntSelectableProbe* A = NewObject<USntSelectableProbe>();
	USntSelectableProbe* B = NewObject<USntSelectableProbe>();
	const FSntSelectable None;

	FSntSelectable Current = None;

	// (a) null -> A: A enters exactly once, nothing is unhovered, A becomes the single current hover.
	Current = StepHover(Current, A->AsSelectable());
	TestEqual(TEXT("(a) A hovered once on enter"), A->HoveredCount, 1);
	TestEqual(TEXT("(a) nothing unhovered on first enter"), A->UnhoveredCount, 0);
	TestTrue(TEXT("(a) current hover is A"), Current.GetObject() == A);

	// (b) A -> A: the same object is a no-op (single-current / no-duplicate invariant); counts hold.
	Current = StepHover(Current, A->AsSelectable());
	TestEqual(TEXT("(b) A not re-hovered when unchanged"), A->HoveredCount, 1);
	TestEqual(TEXT("(b) A not unhovered when unchanged"), A->UnhoveredCount, 0);
	TestTrue(TEXT("(b) current hover still A"), Current.GetObject() == A);

	// (c) A -> B: A exits exactly once and B enters exactly once (clean swap, never two at once).
	Current = StepHover(Current, B->AsSelectable());
	TestEqual(TEXT("(c) A unhovered once when leaving"), A->UnhoveredCount, 1);
	TestEqual(TEXT("(c) A hovered total still one"), A->HoveredCount, 1);
	TestEqual(TEXT("(c) B hovered once on enter"), B->HoveredCount, 1);
	TestEqual(TEXT("(c) B not unhovered yet"), B->UnhoveredCount, 0);
	TestTrue(TEXT("(c) current hover is B"), Current.GetObject() == B);

	// (d) B -> null: B exits exactly once, nothing enters, no current hover remains.
	Current = StepHover(Current, None);
	TestEqual(TEXT("(d) B unhovered once when leaving to empty"), B->UnhoveredCount, 1);
	TestEqual(TEXT("(d) B hovered total still one"), B->HoveredCount, 1);
	TestTrue(TEXT("(d) no current hover after leaving to empty"), Current.GetObject() == nullptr);

	// Invariant: every enter is balanced by exactly one exit, so no probe is left stuck-hovered and
	// the two probes are never simultaneously held (single current-hover guarantee).
	TestEqual(TEXT("A enter/exit balanced"), A->HoveredCount - A->UnhoveredCount, 0);
	TestEqual(TEXT("B enter/exit balanced"), B->HoveredCount - B->UnhoveredCount, 0);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
