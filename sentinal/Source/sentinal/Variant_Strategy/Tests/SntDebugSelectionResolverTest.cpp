#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING

#include "SntDebugSelectionResolver.h"

#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"

namespace
{
AActor* MakeActor(const TCHAR* BaseName)
{
	const FName UniqueName = MakeUniqueObjectName(
		GetTransientPackage(), AActor::StaticClass(), FName(BaseName));
	return NewObject<AActor>(GetTransientPackage(), UniqueName);
}

FSntDebugSelectionCandidate Candidate(AActor* Actor, uint64 Id, ESntEntityKind Kind)
{
	return {Actor, FSntEntityId(Id), Kind};
}

bool ExpectParsed(
	FAutomationTestBase& Test,
	const TCHAR* Input,
	uint64 Expected)
{
	FSntEntityId Parsed;
	const bool bParsed = FSntDebugSelectionResolver::ParseEntityId(Input, Parsed);
	Test.TestTrue(*FString::Printf(TEXT("Parse accepts '%s'"), Input), bParsed);
	Test.TestEqual(*FString::Printf(TEXT("Parse value for '%s'"), Input), Parsed.GetValue(), Expected);
	return bParsed && Parsed.GetValue() == Expected;
}

void ExpectRejected(FAutomationTestBase& Test, const TCHAR* Input)
{
	FSntEntityId Parsed(99);
	Test.TestFalse(
		*FString::Printf(TEXT("Parse rejects '%s'"), Input),
		FSntDebugSelectionResolver::ParseEntityId(Input, Parsed));
	Test.TestFalse(
		*FString::Printf(TEXT("Rejected '%s' leaves an invalid id"), Input),
		Parsed.IsValid());
}

struct FResolverFixture
{
	AActor* BuildingHigh = MakeActor(TEXT("SntResolverBuildingHigh"));
	AActor* BuildingLow = MakeActor(TEXT("SntResolverBuildingLow"));
	AActor* BuildingTieZ = MakeActor(TEXT("SntResolverTieZ"));
	AActor* BuildingTieA = MakeActor(TEXT("SntResolverTieA"));
	AActor* VehicleLow = MakeActor(TEXT("SntResolverVehicleLow"));
	AActor* VehicleHigh = MakeActor(TEXT("SntResolverVehicleHigh"));
	AActor* StaleActor = MakeActor(TEXT("SntResolverStale"));
	TArray<FSntDebugSelectionCandidate> Candidates;

	FResolverFixture()
	{
		Candidates = {
			Candidate(VehicleHigh, 90, ESntEntityKind::Vehicle),
			Candidate(BuildingTieZ, 5, ESntEntityKind::Building),
			Candidate(BuildingHigh, 80, ESntEntityKind::Building),
			Candidate(VehicleLow, 7, ESntEntityKind::Vehicle),
			Candidate(BuildingTieA, 5, ESntEntityKind::Building),
			Candidate(BuildingLow, 20, ESntEntityKind::Building),
			Candidate(nullptr, 1, ESntEntityKind::Building),
			Candidate(BuildingLow, 0, ESntEntityKind::Building),
			Candidate(StaleActor, 2, ESntEntityKind::Building),
		};
		StaleActor->MarkAsGarbage();
	}
};

void VerifyResolution(FAutomationTestBase& Test)
{
	FResolverFixture Fixture;
	Test.TestTrue(TEXT("First building uses id/path order"),
		FSntDebugSelectionResolver::ResolveFirst(Fixture.Candidates, ESntEntityKind::Building)
			== Fixture.BuildingTieA);
	Test.TestTrue(TEXT("First vehicle uses lowest id"),
		FSntDebugSelectionResolver::ResolveFirst(Fixture.Candidates, ESntEntityKind::Vehicle)
			== Fixture.VehicleLow);
	Test.TestTrue(TEXT("By-id resolves building"),
		FSntDebugSelectionResolver::ResolveById(Fixture.Candidates, FSntEntityId(80))
			== Fixture.BuildingHigh);
	Test.TestTrue(TEXT("By-id resolves vehicle"),
		FSntDebugSelectionResolver::ResolveById(Fixture.Candidates, FSntEntityId(90))
			== Fixture.VehicleHigh);
	Test.TestTrue(TEXT("By-id tie-break is lexical"),
		FSntDebugSelectionResolver::ResolveById(Fixture.Candidates, FSntEntityId(5))
			== Fixture.BuildingTieA);
	Test.TestNull(TEXT("Unknown id resolves no actor"),
		FSntDebugSelectionResolver::ResolveById(Fixture.Candidates, FSntEntityId(1234)));
	Test.TestNull(TEXT("Invalid id resolves no actor"),
		FSntDebugSelectionResolver::ResolveById(Fixture.Candidates, FSntEntityId()));
}

void VerifyParsing(FAutomationTestBase& Test)
{
	ExpectParsed(Test, TEXT("42"), 42);
	ExpectParsed(Test, TEXT("  42\t"), 42);
	ExpectParsed(Test, TEXT("SntEntityId(42)"), 42);
	ExpectParsed(Test, TEXT(" SntEntityId(42) "), 42);
	ExpectParsed(Test, TEXT("18446744073709551615"), MAX_uint64);

	const TCHAR* Rejected[] = {
		TEXT(""), TEXT("   "), TEXT("SntEntityId(Invalid)"), TEXT("0"),
		TEXT("+42"), TEXT("-42"), TEXT("42x"), TEXT("SntEntityId(42)x"),
		TEXT("SntEntityId( 42)"), TEXT("sntentityid(42)"), TEXT("18446744073709551616"),
	};
	for (const TCHAR* Input : Rejected)
	{
		ExpectRejected(Test, Input);
	}
	const FString ExcessiveWhitespace = FString::ChrN(65, TEXT(' ')) + TEXT("42");
	ExpectRejected(Test, *ExcessiveWhitespace);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntDebugSelectionResolverTest,
	"Sentinal.Selection.DebugSelectionResolver",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntDebugSelectionResolverTest::RunTest(const FString& Parameters)
{
	VerifyResolution(*this);
	VerifyParsing(*this);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
