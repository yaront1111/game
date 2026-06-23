#if WITH_DEV_AUTOMATION_TESTS

#include "SntSelectionTestProbe.h"
#include "StrategyPlayerController.h"

#include "Misc/AutomationTest.h"

namespace
{
using FSntSelectionSet = TArray<TScriptInterface<ISntSelectable>>;

void ApplySelection(FSntSelectionSet& SelectionSet, USntSelectableProbe* Probe, bool bAdditive)
{
	AStrategyPlayerController::ApplySelection(
		SelectionSet,
		Probe != nullptr ? Probe->AsSelectable() : TScriptInterface<ISntSelectable>(),
		bAdditive);
}

void TestOnlySelectedObject(
	FAutomationTestBase& Test,
	const FSntSelectionSet& SelectionSet,
	const USntSelectableProbe* Expected)
{
	Test.TestEqual(TEXT("Selection has exactly one entry"), SelectionSet.Num(), 1);
	if (SelectionSet.Num() == 1)
	{
		Test.TestTrue(TEXT("Selection entry is the expected object"), SelectionSet[0].GetObject() == Expected);
	}
}

void TestSetContains(
	FAutomationTestBase& Test,
	const FSntSelectionSet& SelectionSet,
	const USntSelectableProbe* Expected)
{
	const bool bContains = SelectionSet.ContainsByPredicate(
		[Expected](const TScriptInterface<ISntSelectable>& Entry)
		{
			return Entry.GetObject() == Expected;
		});
	Test.TestTrue(TEXT("Selection contains expected object"), bContains);
}

void TestReplacementSelection(FAutomationTestBase& Test)
{
	FSntSelectionSet SelectionSet;
	USntSelectableProbe* A = NewObject<USntSelectableProbe>();
	USntSelectableProbe* B = NewObject<USntSelectableProbe>();

	ApplySelection(SelectionSet, A, false);
	TestOnlySelectedObject(Test, SelectionSet, A);
	Test.TestEqual(TEXT("A selected once"), A->SelectedCount, 1);

	ApplySelection(SelectionSet, B, false);
	TestOnlySelectedObject(Test, SelectionSet, B);
	Test.TestEqual(TEXT("A deselected once when replaced"), A->DeselectedCount, 1);
	Test.TestEqual(TEXT("B selected once"), B->SelectedCount, 1);

	ApplySelection(SelectionSet, nullptr, false);
	Test.TestEqual(TEXT("Empty-space non-additive click clears selection"), SelectionSet.Num(), 0);
	Test.TestEqual(TEXT("B deselected once when selection clears"), B->DeselectedCount, 1);
}

void TestAdditiveSelection(FAutomationTestBase& Test)
{
	FSntSelectionSet SelectionSet;
	USntSelectableProbe* A = NewObject<USntSelectableProbe>();
	USntSelectableProbe* B = NewObject<USntSelectableProbe>();

	ApplySelection(SelectionSet, A, true);
	ApplySelection(SelectionSet, B, true);
	Test.TestEqual(TEXT("Additive selection keeps two entries"), SelectionSet.Num(), 2);
	TestSetContains(Test, SelectionSet, A);
	TestSetContains(Test, SelectionSet, B);
	Test.TestEqual(TEXT("A selected once additively"), A->SelectedCount, 1);
	Test.TestEqual(TEXT("B selected once additively"), B->SelectedCount, 1);

	ApplySelection(SelectionSet, A, true);
	Test.TestEqual(TEXT("Additive re-select toggles one entry off"), SelectionSet.Num(), 1);
	TestSetContains(Test, SelectionSet, B);
	Test.TestEqual(TEXT("A deselected once by additive toggle"), A->DeselectedCount, 1);

	ApplySelection(SelectionSet, nullptr, false);
	Test.TestEqual(TEXT("Deselect all clears additive selection"), SelectionSet.Num(), 0);
	Test.TestEqual(TEXT("B deselected once by clear"), B->DeselectedCount, 1);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntSelectionSemanticsTest,
	"Sentinal.Selection.SetSemantics",
	EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)

bool FSntSelectionSemanticsTest::RunTest(const FString& Parameters)
{
	TestReplacementSelection(*this);
	TestAdditiveSelection(*this);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
