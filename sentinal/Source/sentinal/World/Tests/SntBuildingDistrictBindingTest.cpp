#if WITH_DEV_AUTOMATION_TESTS

#include "SntBuilding.h"
#include "SntSimulationSubsystem.h"
#include "SntWorldBindingComponent.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntBuildingDistrictBindingTest,
	"Sentinal.World.WorldBinding.AuthoredDistrictRegisters",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntBuildingDistrictBindingTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("Create transient game world"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	WorldWrapper.ForwardErrorMessages(this);

	UWorld* World = WorldWrapper.GetTestWorld();
	UGameInstance* GameInstance = World != nullptr ? World->GetGameInstance() : nullptr;
	USntSimulationSubsystem* Simulation =
		GameInstance != nullptr ? GameInstance->GetSubsystem<USntSimulationSubsystem>() : nullptr;
	TestNotNull(TEXT("Test world exists"), World);
	TestNotNull(TEXT("Simulation subsystem exists"), Simulation);
	if (World == nullptr || Simulation == nullptr)
	{
		return false;
	}

	const FTransform Transform(FRotator::ZeroRotator, FVector(100.0, 200.0, 25.0));
	ASntBuilding* Building = World->SpawnActorDeferred<ASntBuilding>(ASntBuilding::StaticClass(), Transform);
	TestNotNull(TEXT("Deferred building spawns"), Building);
	if (Building == nullptr)
	{
		return false;
	}

	const FEnumProperty* DistrictProperty =
		FindFProperty<FEnumProperty>(ASntBuilding::StaticClass(), TEXT("District"));
	TestNotNull(TEXT("Authored district property resolves"), DistrictProperty);
	if (DistrictProperty == nullptr)
	{
		return false;
	}
	void* DistrictValue = DistrictProperty->ContainerPtrToValuePtr<void>(Building);
	DistrictProperty->GetUnderlyingProperty()->SetIntPropertyValue(
		DistrictValue, static_cast<int64>(ESntDistrict::Industrial));
	USntWorldBindingComponent* Binding = Building->FindComponentByClass<USntWorldBindingComponent>();
	TestNotNull(TEXT("Building owns a world binding"), Binding);
	if (Binding == nullptr)
	{
		return false;
	}
	Binding->SetStableWorldEntityKey(FName(TEXT("World.Building.Industrial.Authored")));
	Building->FinishSpawning(Transform);

	TestTrue(TEXT("Test world begins play"), WorldWrapper.BeginPlayInTestWorld());
	const FSntBuildingRecord* Record = Simulation->FindBuilding(Binding->GetRuntimeId());
	TestNotNull(TEXT("Binding registered a building record"), Record);
	TestEqual(TEXT("Authored district is seeded into the authoritative record"),
		Record != nullptr ? Record->District : ESntDistrict::Downtown, ESntDistrict::Industrial);
	return Record != nullptr;
}

#endif // WITH_DEV_AUTOMATION_TESTS
