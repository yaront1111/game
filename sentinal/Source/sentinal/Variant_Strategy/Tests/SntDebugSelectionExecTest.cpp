#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR && !UE_BUILD_SHIPPING

#include "SntCityPlayerController.h"

#include "SntBuilding.h"
#include "SntCityCameraPawn.h"
#include "SntSelectionFeedbackComponent.h"
#include "SntSimulationSubsystem.h"
#include "SntVehicle.h"
#include "SntWorldBindingComponent.h"

#include "Camera/CameraComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

namespace
{
constexpr const TCHAR* ControllerClassPath =
	TEXT("/Game/Variant_Strategy/Blueprints/BP_SntCityPlayerController.BP_SntCityPlayerController_C");
constexpr const TCHAR* VehicleClassPath =
	TEXT("/Game/Sentinal/Vehicles/BP_SntVehicle.BP_SntVehicle_C");

bool SameBuildingRecord(const FSntBuildingRecord& Left, const FSntBuildingRecord& Right)
{
	return Left.Id == Right.Id
		&& Left.DefinitionTag == Right.DefinitionTag
		&& Left.DisplayNameKey == Right.DisplayNameKey
		&& Left.Transform.Equals(Right.Transform)
		&& Left.StableWorldEntityKey == Right.StableWorldEntityKey
		&& Left.Status == Right.Status
		&& Left.District == Right.District;
}

bool SameVehicleRecord(const FSntVehicleRecord& Left, const FSntVehicleRecord& Right)
{
	return Left.Id == Right.Id
		&& Left.DefinitionTag == Right.DefinitionTag
		&& Left.DisplayNameKey == Right.DisplayNameKey
		&& Left.Transform.Equals(Right.Transform)
		&& Left.StableWorldEntityKey == Right.StableWorldEntityKey
		&& Left.Status == Right.Status;
}

bool IsOnlySelected(const ASntCityPlayerController& Controller, const UObject* Expected)
{
	const TArray<TScriptInterface<ISntSelectable>>& Selected = Controller.GetSelectedUnits();
	return Selected.Num() == 1 && Selected[0].GetObject() == Expected;
}

bool IsCameraCenteredOnTarget(const ASntCityCameraPawn& CameraPawn, const AActor& Target)
{
	const UCameraComponent* Camera = CameraPawn.GetCamera();
	if (Camera == nullptr || FMath::IsNearlyZero(Camera->GetForwardVector().Z))
	{
		return false;
	}
	const FVector CameraLocation = Camera->GetComponentLocation();
	const FVector Forward = Camera->GetForwardVector();
	FVector FocusTarget;
	FVector BoundsExtent;
	Target.GetActorBounds(false, FocusTarget, BoundsExtent);
	const double Distance = (FocusTarget.Z - CameraLocation.Z) / Forward.Z;
	const FVector CenterAtTargetHeight = CameraLocation + Forward * Distance;
	return FVector2D(CenterAtTargetHeight).Equals(FVector2D(FocusTarget), 1.0);
}

ASntBuilding* SpawnBuilding(UWorld& World, const TCHAR* Name, const FVector& Location, FName Key)
{
	FActorSpawnParameters Params;
	Params.Name = Name;
	ASntBuilding* Building = World.SpawnActor<ASntBuilding>(
		ASntBuilding::StaticClass(), Location, FRotator::ZeroRotator, Params);
	if (Building != nullptr && Building->GetWorldBindingComponent() != nullptr)
	{
		Building->GetWorldBindingComponent()->SetStableWorldEntityKey(Key);
	}
	return Building;
}

struct FDebugSelectionExecFixture
{
	FTestWorldWrapper WorldWrapper;
	USntSimulationSubsystem* Simulation = nullptr;
	ASntCityPlayerController* Controller = nullptr;
	ASntCityCameraPawn* CameraPawn = nullptr;
	ASntBuilding* BuildingA = nullptr;
	ASntBuilding* BuildingB = nullptr;
	ASntVehicle* Vehicle = nullptr;
	FSntEntityId BuildingAId;
	FSntEntityId BuildingBId;
	FSntEntityId VehicleId;
	FSntBuildingRecord BuildingASnapshot;
	FSntBuildingRecord BuildingBSnapshot;
	FSntVehicleRecord VehicleSnapshot;
	int32 InitialBuildingCount = 0;
	int32 InitialVehicleCount = 0;
	double InitialCameraZ = 0.0;
	float InitialOrthoWidth = 0.0f;

	bool CreateWorldAndSpawn(FAutomationTestBase& Test);
	bool BeginPlayAndSnapshot(FAutomationTestBase& Test);
	void VerifyFirstSelection(FAutomationTestBase& Test) const;
	void VerifyByIdAndFailures(FAutomationTestBase& Test) const;
	void VerifyClearAndRecords(FAutomationTestBase& Test) const;
};

bool FDebugSelectionExecFixture::CreateWorldAndSpawn(FAutomationTestBase& Test)
{
	Test.TestTrue(TEXT("Create transient game world"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	WorldWrapper.ForwardErrorMessages(&Test);
	UWorld* World = WorldWrapper.GetTestWorld();
	UGameInstance* GameInstance = World != nullptr ? World->GetGameInstance() : nullptr;
	Simulation = GameInstance != nullptr ? GameInstance->GetSubsystem<USntSimulationSubsystem>() : nullptr;
	Test.TestNotNull(TEXT("Test world exists"), World);
	Test.TestNotNull(TEXT("Simulation subsystem exists"), Simulation);
	if (World == nullptr || Simulation == nullptr)
	{
		return false;
	}
	InitialBuildingCount = Simulation->NumBuildings();
	InitialVehicleCount = Simulation->NumVehicles();

	UClass* ControllerClass = LoadObject<UClass>(nullptr, ControllerClassPath);
	UClass* VehicleClass = LoadObject<UClass>(nullptr, VehicleClassPath);
	Test.TestNotNull(TEXT("Deployed city controller class resolves"), ControllerClass);
	Test.TestNotNull(TEXT("Deployed vehicle class resolves"), VehicleClass);
	if (ControllerClass == nullptr || VehicleClass == nullptr)
	{
		return false;
	}

	BuildingA = SpawnBuilding(*World, TEXT("SntDebugBuildingA"), FVector::ZeroVector, TEXT("Debug.Building.A"));
	BuildingB = SpawnBuilding(*World, TEXT("SntDebugBuildingB"), FVector(2000.0, 0.0, 0.0), TEXT("Debug.Building.B"));
	Vehicle = World->SpawnActor<ASntVehicle>(VehicleClass, FVector(1000.0, 1000.0, 100.0), FRotator::ZeroRotator);
	CameraPawn = World->SpawnActor<ASntCityCameraPawn>(
		ASntCityCameraPawn::StaticClass(), FVector(400.0, 500.0, 1500.0), FRotator(-45.0, 45.0, 0.0));
	Controller = World->SpawnActor<ASntCityPlayerController>(ControllerClass);
	if (Controller != nullptr && CameraPawn != nullptr)
	{
		Controller->Possess(CameraPawn);
	}
	if (Vehicle != nullptr && Vehicle->GetWorldBindingComponent() != nullptr)
	{
		Vehicle->GetWorldBindingComponent()->SetStableWorldEntityKey(TEXT("Debug.Vehicle"));
	}
	return BuildingA != nullptr && BuildingB != nullptr && Vehicle != nullptr
		&& Controller != nullptr && CameraPawn != nullptr;
}

bool FDebugSelectionExecFixture::BeginPlayAndSnapshot(FAutomationTestBase& Test)
{
	Test.TestTrue(TEXT("World begins play"), WorldWrapper.BeginPlayInTestWorld());
	WorldWrapper.ForwardErrorMessages(&Test);
	BuildingAId = BuildingA->GetWorldBindingComponent()->GetRuntimeId();
	BuildingBId = BuildingB->GetWorldBindingComponent()->GetRuntimeId();
	VehicleId = Vehicle->GetWorldBindingComponent()->GetRuntimeId();
	InitialCameraZ = CameraPawn->GetActorLocation().Z;
	InitialOrthoWidth = CameraPawn->GetCamera()->OrthoWidth;
	Test.TestTrue(TEXT("Building A id is valid"), BuildingAId.IsValid());
	Test.TestTrue(TEXT("Building B id is valid"), BuildingBId.IsValid());
	Test.TestTrue(TEXT("Vehicle id is valid"), VehicleId.IsValid());
	const FSntBuildingRecord* RecordA = Simulation->FindBuilding(BuildingAId);
	const FSntBuildingRecord* RecordB = Simulation->FindBuilding(BuildingBId);
	const FSntVehicleRecord* RecordV = Simulation->FindVehicle(VehicleId);
	Test.TestNotNull(TEXT("Building A record exists"), RecordA);
	Test.TestNotNull(TEXT("Building B record exists"), RecordB);
	Test.TestNotNull(TEXT("Vehicle record exists"), RecordV);
	if (RecordA == nullptr || RecordB == nullptr || RecordV == nullptr)
	{
		return false;
	}
	BuildingASnapshot = *RecordA;
	BuildingBSnapshot = *RecordB;
	VehicleSnapshot = *RecordV;
	return true;
}

void FDebugSelectionExecFixture::VerifyFirstSelection(FAutomationTestBase& Test) const
{
	ASntBuilding* Expected = BuildingAId.GetValue() < BuildingBId.GetValue() ? BuildingA : BuildingB;
	Test.TestTrue(TEXT("Select-first-building succeeds"), Controller->SntDebugSelectFirstBuilding());
	Test.TestTrue(TEXT("Lowest-id building is the sole selection"), IsOnlySelected(*Controller, Expected));
	Test.TestTrue(TEXT("Selected building callback state is set"), Expected->IsSntSelected());
	Test.TestTrue(
		TEXT("Debug building selection centers the presentation camera"),
		IsCameraCenteredOnTarget(*CameraPawn, *Expected));
	Test.TestEqual(TEXT("Debug framing preserves camera height"), CameraPawn->GetActorLocation().Z, InitialCameraZ);
	CameraPawn->Tick(1.0f);
	Test.TestTrue(
		TEXT("Debug framing eases toward the camera's closest supported zoom"),
		CameraPawn->GetCamera()->OrthoWidth < InitialOrthoWidth);
	const USntSelectionFeedbackComponent* BuildingRing =
		Expected->FindComponentByClass<USntSelectionFeedbackComponent>();
	Test.TestTrue(TEXT("Selected building ring is visible"),
		BuildingRing != nullptr && BuildingRing->IsSelected() && BuildingRing->IsIndicatorVisible());

	Test.TestTrue(TEXT("Select-first-vehicle succeeds"), Controller->SntDebugSelectFirstVehicle());
	Test.TestTrue(TEXT("Vehicle replaces the building selection"), IsOnlySelected(*Controller, Vehicle));
	Test.TestTrue(
		TEXT("Debug vehicle selection centers the presentation camera"),
		IsCameraCenteredOnTarget(*CameraPawn, *Vehicle));
	Test.TestFalse(TEXT("Building callback clears on replacement"), Expected->IsSntSelected());
	const USntSelectionFeedbackComponent* VehicleRing = Vehicle->GetFeedbackComponent();
	Test.TestTrue(TEXT("Vehicle ring is selected and visible"),
		VehicleRing != nullptr && VehicleRing->IsSelected() && VehicleRing->IsIndicatorVisible());
}

void FDebugSelectionExecFixture::VerifyByIdAndFailures(FAutomationTestBase& Test) const
{
	Test.TestTrue(TEXT("Wrapped building id selects"), Controller->SntDebugSelectById(BuildingBId.ToString()));
	Test.TestTrue(TEXT("By-id building is sole selection"), IsOnlySelected(*Controller, BuildingB));
	Test.TestTrue(TEXT("Decimal vehicle id selects"),
		Controller->SntDebugSelectById(FString::Printf(TEXT("%llu"), VehicleId.GetValue())));
	Test.TestTrue(TEXT("By-id vehicle is sole selection"), IsOnlySelected(*Controller, Vehicle));

	Test.AddExpectedErrorPlain(
		TEXT("Snt debug selection rejected entity id text (length="),
		EAutomationExpectedErrorFlags::Contains,
		1);
	Test.TestFalse(TEXT("Invalid text is a no-op failure"),
		Controller->SntDebugSelectById(TEXT("SntEntityId(Invalid)")));
	Test.TestTrue(TEXT("Invalid text preserves selection"), IsOnlySelected(*Controller, Vehicle));
	Test.AddExpectedError(
		TEXT("Snt debug selection 'by-id' found no live record-backed target"),
		EAutomationExpectedErrorFlags::Contains,
		1);
	Test.TestFalse(TEXT("Unknown id is a no-op failure"),
		Controller->SntDebugSelectById(TEXT("18446744073709551615")));
	Test.TestTrue(TEXT("Unknown id preserves selection"), IsOnlySelected(*Controller, Vehicle));
}

void FDebugSelectionExecFixture::VerifyClearAndRecords(FAutomationTestBase& Test) const
{
	Test.TestTrue(TEXT("Explicit clear succeeds"), Controller->SntDebugClearSelection());
	Test.TestEqual(TEXT("Explicit clear empties selection"), Controller->GetSelectedUnits().Num(), 0);
	const USntSelectionFeedbackComponent* VehicleRing = Vehicle->GetFeedbackComponent();
	Test.TestTrue(TEXT("Clear removes vehicle ring state"),
		VehicleRing != nullptr && !VehicleRing->IsSelected() && !VehicleRing->IsIndicatorVisible());
	Test.TestEqual(TEXT("Building registry count is unchanged"),
		Simulation->NumBuildings(), InitialBuildingCount + 2);
	Test.TestEqual(TEXT("Vehicle registry count is unchanged"),
		Simulation->NumVehicles(), InitialVehicleCount + 1);
	const FSntBuildingRecord* RecordA = Simulation->FindBuilding(BuildingAId);
	const FSntBuildingRecord* RecordB = Simulation->FindBuilding(BuildingBId);
	const FSntVehicleRecord* RecordV = Simulation->FindVehicle(VehicleId);
	Test.TestTrue(TEXT("Building A record is unchanged"),
		RecordA != nullptr && SameBuildingRecord(*RecordA, BuildingASnapshot));
	Test.TestTrue(TEXT("Building B record is unchanged"),
		RecordB != nullptr && SameBuildingRecord(*RecordB, BuildingBSnapshot));
	Test.TestTrue(TEXT("Vehicle record is unchanged"),
		RecordV != nullptr && SameVehicleRecord(*RecordV, VehicleSnapshot));
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntDebugSelectionExecTest,
	"Sentinal.Selection.DebugSelectionExec",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntDebugSelectionExecTest::RunTest(const FString& Parameters)
{
	FDebugSelectionExecFixture Fixture;
	if (!Fixture.CreateWorldAndSpawn(*this) || !Fixture.BeginPlayAndSnapshot(*this))
	{
		return false;
	}
	AddExpectedMessagePlain(
		TEXT(" id=SntEntityId("),
		ELogVerbosity::Display,
		EAutomationExpectedMessageFlags::Contains,
		4);
	Fixture.VerifyFirstSelection(*this);
	Fixture.VerifyByIdAndFailures(*this);
	Fixture.VerifyClearAndRecords(*this);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR && !UE_BUILD_SHIPPING
