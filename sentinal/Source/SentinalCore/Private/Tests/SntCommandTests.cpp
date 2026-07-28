#if WITH_DEV_AUTOMATION_TESTS

#include "SntCommand.h"

#include "Containers/Set.h"
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntCommandOutcomeContractTest,
	"Sentinal.Core.Command.OutcomeContract",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntCommandOutcomeContractTest::RunTest(const FString& Parameters)
{
	const FSntCommand DefaultCommand;
	const FSntCommandOutcome DefaultOutcome;
	const FSntCommandOutcome Accepted = FSntCommandOutcome::MakeAccepted();
	const FSntCommandOutcome Rejected =
		FSntCommandOutcome::MakeRejected(ESntCommandReason::InvalidCommand);

	TestFalse(TEXT("Default command correlation ID is invalid"), DefaultCommand.CorrelationId.IsValid());
	TestEqual(TEXT("Default outcome rejects"), static_cast<uint8>(DefaultOutcome.Result),
		static_cast<uint8>(ESntCommandResult::Rejected));
	TestEqual(TEXT("Default outcome has no asserted reason"), static_cast<uint16>(DefaultOutcome.Reason),
		static_cast<uint16>(ESntCommandReason::None));
	TestEqual(TEXT("Accepted outcome accepts"), static_cast<uint8>(Accepted.Result),
		static_cast<uint8>(ESntCommandResult::Accepted));
	TestEqual(TEXT("Accepted outcome reason is None"), static_cast<uint16>(Accepted.Reason),
		static_cast<uint16>(ESntCommandReason::None));
	TestEqual(TEXT("Rejected outcome rejects"), static_cast<uint8>(Rejected.Result),
		static_cast<uint8>(ESntCommandResult::Rejected));
	TestEqual(TEXT("Rejected outcome preserves stable reason"), static_cast<uint16>(Rejected.Reason),
		static_cast<uint16>(ESntCommandReason::InvalidCommand));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntCommandReasonRegistryTest,
	"Sentinal.Core.Command.ReasonRegistry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSntCommandReasonRegistryTest::RunTest(const FString& Parameters)
{
	const UEnum* ReasonEnum = StaticEnum<ESntCommandReason>();
	if (!TestNotNull(TEXT("Reason enum reflection is available"), ReasonEnum))
	{
		return false;
	}

	TSet<int64> RawCodes;
	TSet<FName> DisplayKeys;
	int32 RealEnumeratorCount = 0;
	for (int32 Index = 0; Index < ReasonEnum->NumEnums(); ++Index)
	{
		if (ReasonEnum->GetNameStringByIndex(Index).EndsWith(TEXT("_MAX")))
		{
			continue;
		}

		const int64 RawCode = ReasonEnum->GetValueByIndex(Index);
		const ESntCommandReason Reason = static_cast<ESntCommandReason>(RawCode);
		const FName DisplayKey = FSntCommandReasonRegistry::GetDisplayKey(Reason);
		const FString Enumerator = ReasonEnum->GetNameStringByIndex(Index);

		++RealEnumeratorCount;
		TestFalse(*FString::Printf(TEXT("%s has a display key"), *Enumerator), DisplayKey.IsNone());
		TestFalse(*FString::Printf(TEXT("%s has a unique raw code"), *Enumerator), RawCodes.Contains(RawCode));
		TestFalse(*FString::Printf(TEXT("%s has a unique display key"), *Enumerator),
			DisplayKeys.Contains(DisplayKey));
		RawCodes.Add(RawCode);
		DisplayKeys.Add(DisplayKey);
	}

	TestEqual(TEXT("Every real reason has one unique raw code"), RawCodes.Num(), RealEnumeratorCount);
	TestEqual(TEXT("Every real reason has one unique display key"), DisplayKeys.Num(), RealEnumeratorCount);
	TestEqual(TEXT("None uses the canonical display key"),
		FSntCommandReasonRegistry::GetDisplayKey(ESntCommandReason::None),
		FName(TEXT("Command.Reason.None")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
