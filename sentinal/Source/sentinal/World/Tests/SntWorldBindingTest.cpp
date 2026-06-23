#if WITH_DEV_AUTOMATION_TESTS

#include "SntBuilding.h"
#include "SntBuildingRecord.h"
#include "SntSimulationSubsystem.h"
#include "SntWorldBindingComponent.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

namespace
{
const FName BindStableKey(TEXT("World.Building.BindSurvives.01"));
const FName StableResolveKey(TEXT("World.Building.Resolve.SameKey"));
const FName StableResolveOtherKey(TEXT("World.Building.Resolve.OtherKey"));

FTransform MakeBindingTransform()
{
	return FTransform(FRotator(0.0, 15.0, 0.0), FVector(320.0, 640.0, 25.0), FVector(2.0, 2.0, 3.0));
}

USntSimulationSubsystem* GetSimulationSubsystem(FAutomationTestBase& Test, UWorld* World)
{
	Test.TestNotNull(TEXT("Test world exists"), World);
	if (World == nullptr)
	{
		return nullptr;
	}

	UGameInstance* GameInstance = World->GetGameInstance();
	Test.TestNotNull(TEXT("Test world has a GameInstance"), GameInstance);
	return GameInstance != nullptr ? GameInstance->GetSubsystem<USntSimulationSubsystem>() : nullptr;
}

ASntBuilding* SpawnBuildingWithKey(UWorld& World, const FTransform& Transform, const FName StableKey)
{
	FActorSpawnParameters SpawnParams;
	SpawnParams.Name = TEXT("SntBindingTestBuilding");

	ASntBuilding* Building = World.SpawnActor<ASntBuilding>(
		ASntBuilding::StaticClass(),
		Transform.GetLocation(),
		Transform.Rotator(),
		SpawnParams);
	if (Building == nullptr)
	{
		return nullptr;
	}

	Building->SetActorScale3D(Transform.GetScale3D());
	if (USntWorldBindingComponent* Binding = Building->FindComponentByClass<USntWorldBindingComponent>())
	{
		Binding->SetStableWorldEntityKey(StableKey);
	}
	return Building;
}

bool BeginPlay(FAutomationTestBase& Test, FTestWorldWrapper& WorldWrapper)
{
	const bool bBeganPlay = WorldWrapper.BeginPlayInTestWorld();
	WorldWrapper.ForwardErrorMessages(&Test);
	return bBeganPlay;
}

bool CaptureRecordBeforeDestroy(
	FAutomationTestBase& Test,
	const USntSimulationSubsystem& Simulation,
	const ASntBuilding& Building,
	const FSntEntityId BoundId,
	FSntBuildingRecord& OutSnapshot)
{
	const FSntBuildingRecord* BeforeDestroy = Simulation.FindBuilding(BoundId);
	Test.TestNotNull(TEXT("Registry contains the bound building before destroy"), BeforeDestroy);
	if (BeforeDestroy == nullptr)
	{
		return false;
	}

	Test.TestEqual(TEXT("Record id matches binding before destroy"), BeforeDestroy->Id.GetValue(), BoundId.GetValue());
	Test.TestEqual(TEXT("Record stable key matches component key before destroy"),
		BeforeDestroy->StableWorldEntityKey,
		BindStableKey);
	Test.TestTrue(TEXT("Record transform matches building transform before destroy"),
		BeforeDestroy->Transform.Equals(Building.GetActorTransform()));

	OutSnapshot = *BeforeDestroy;
	return true;
}

bool VerifyRecordAfterDestroy(
	FAutomationTestBase& Test,
	const USntSimulationSubsystem& Simulation,
	const FSntEntityId BoundId,
	const FSntBuildingRecord& BeforeDestroy)
{
	const FSntBuildingRecord* AfterDestroy = Simulation.FindBuilding(BoundId);
	Test.TestNotNull(TEXT("Registry still contains the building record after Actor destroy"), AfterDestroy);
	if (AfterDestroy == nullptr)
	{
		return false;
	}

	Test.TestEqual(TEXT("Id survives Actor destroy"), AfterDestroy->Id.GetValue(), BeforeDestroy.Id.GetValue());
	Test.TestEqual(TEXT("DefinitionTag survives Actor destroy"), AfterDestroy->DefinitionTag, BeforeDestroy.DefinitionTag);
	Test.TestEqual(TEXT("DisplayNameKey survives Actor destroy"), AfterDestroy->DisplayNameKey, BeforeDestroy.DisplayNameKey);
	Test.TestEqual(TEXT("Stable key survives Actor destroy"), AfterDestroy->StableWorldEntityKey, BeforeDestroy.StableWorldEntityKey);
	Test.TestEqual(TEXT("Status survives Actor destroy"), static_cast<uint8>(AfterDestroy->Status), static_cast<uint8>(BeforeDestroy.Status));
	Test.TestTrue(TEXT("Transform survives Actor destroy"), AfterDestroy->Transform.Equals(BeforeDestroy.Transform));
	return true;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntWorldBindingBindThenDestroySurvivesTest,
	"Sentinal.World.WorldBinding.BindThenDestroySurvives",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntWorldBindingBindThenDestroySurvivesTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("Create transient game world"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	WorldWrapper.ForwardErrorMessages(this);

	UWorld* World = WorldWrapper.GetTestWorld();
	USntSimulationSubsystem* Simulation = GetSimulationSubsystem(*this, World);
	TestNotNull(TEXT("USntSimulationSubsystem auto-created on GameInstance"), Simulation);
	if (World == nullptr || Simulation == nullptr)
	{
		return false;
	}

	ASntBuilding* Building = SpawnBuildingWithKey(*World, MakeBindingTransform(), BindStableKey);
	TestNotNull(TEXT("ASntBuilding spawns in transient world"), Building);
	USntWorldBindingComponent* Binding = Building != nullptr
		? Building->FindComponentByClass<USntWorldBindingComponent>()
		: nullptr;
	TestNotNull(TEXT("ASntBuilding owns a USntWorldBindingComponent"), Binding);
	if (Building == nullptr || Binding == nullptr || !BeginPlay(*this, WorldWrapper))
	{
		return false;
	}

	const FSntEntityId BoundId = Binding->GetRuntimeId();
	TestTrue(TEXT("Binding resolves a valid runtime id"), BoundId.IsValid());

	FSntBuildingRecord BeforeDestroy;
	if (!CaptureRecordBeforeDestroy(*this, *Simulation, *Building, BoundId, BeforeDestroy))
	{
		return false;
	}

	TestTrue(TEXT("Destroying the Actor succeeds"), Building->Destroy());
	TestTrue(TEXT("Tick after destroy succeeds"), WorldWrapper.TickTestWorld());
	WorldWrapper.ForwardErrorMessages(this);

	return VerifyRecordAfterDestroy(*this, *Simulation, BoundId, BeforeDestroy);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntWorldBindingStableKeyResolvesTest,
	"Sentinal.World.WorldBinding.StableKeyResolves",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntWorldBindingStableKeyResolvesTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("Create transient game world"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	WorldWrapper.ForwardErrorMessages(this);

	UWorld* World = WorldWrapper.GetTestWorld();
	USntSimulationSubsystem* Simulation = GetSimulationSubsystem(*this, World);
	TestNotNull(TEXT("USntSimulationSubsystem auto-created on GameInstance"), Simulation);
	if (Simulation == nullptr)
	{
		return false;
	}

	const FTransform FirstTransform = MakeBindingTransform();
	const FTransform SecondTransform(FRotator::ZeroRotator, FVector(999.0, 888.0, 10.0), FVector::OneVector);

	const FSntEntityId FirstId = USntWorldBindingComponent::ResolveOrRegisterBuilding(
		*Simulation,
		StableResolveKey,
		FirstTransform);
	const FSntEntityId SameKeyId = USntWorldBindingComponent::ResolveOrRegisterBuilding(
		*Simulation,
		StableResolveKey,
		SecondTransform);
	const FSntEntityId OtherKeyId = USntWorldBindingComponent::ResolveOrRegisterBuilding(
		*Simulation,
		StableResolveOtherKey,
		SecondTransform);

	TestTrue(TEXT("First stable key resolves a valid id"), FirstId.IsValid());
	TestEqual(TEXT("Same stable key resolves to the same id"), SameKeyId.GetValue(), FirstId.GetValue());
	TestNotEqual(TEXT("Distinct stable key resolves to a distinct id"), OtherKeyId.GetValue(), FirstId.GetValue());
	TestEqual(TEXT("Two distinct stable keys create two records"), Simulation->NumBuildings(), 2);

	const FSntBuildingRecord* FirstRecord = Simulation->FindBuilding(FirstId);
	TestNotNull(TEXT("First stable-key record exists"), FirstRecord);
	if (FirstRecord != nullptr)
	{
		TestEqual(TEXT("Same-key resolve keeps the original stable key"), FirstRecord->StableWorldEntityKey, StableResolveKey);
		TestTrue(TEXT("Same-key resolve keeps the original transform"), FirstRecord->Transform.Equals(FirstTransform));
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
