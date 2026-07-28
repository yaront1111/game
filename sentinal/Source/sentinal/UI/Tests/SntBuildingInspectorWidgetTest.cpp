#if WITH_DEV_AUTOMATION_TESTS

#include "SntBuildingInspectorWidget.h"

#include "Components/HorizontalBox.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "SntBuildingInspectorView.h"
#include "SntBuildingRecord.h"
#include "Tests/AutomationCommon.h"
#include "UObject/UnrealType.h"

namespace
{
const TCHAR* InspectorWidgetClassPath =
	TEXT("/Game/Sentinal/UI/WBP_BuildingInspector.WBP_BuildingInspector_C");

UHorizontalBox* GetDistrictRow(const USntBuildingInspectorWidget& Widget)
{
	const FObjectPropertyBase* Property =
		FindFProperty<FObjectPropertyBase>(Widget.GetClass(), TEXT("DistrictRow"));
	return Property != nullptr
		? Cast<UHorizontalBox>(Property->GetObjectPropertyValue_InContainer(&Widget))
		: nullptr;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntBuildingInspectorDistrictRowTest,
	"Sentinal.UI.BuildingInspectorWidget.DistrictRowVisibility",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntBuildingInspectorDistrictRowTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("Create transient game world"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	WorldWrapper.ForwardErrorMessages(this);
	UWorld* World = WorldWrapper.GetTestWorld();
	UClass* InspectorClass = LoadObject<UClass>(nullptr, InspectorWidgetClassPath);
	TestNotNull(TEXT("Test world exists"), World);
	TestNotNull(TEXT("Deployed inspector class resolves"), InspectorClass);
	if (World == nullptr || InspectorClass == nullptr)
	{
		return false;
	}

	USntBuildingInspectorWidget* Widget =
		CreateWidget<USntBuildingInspectorWidget>(World, InspectorClass);
	TestNotNull(TEXT("Deployed inspector widget constructs"), Widget);
	if (Widget == nullptr)
	{
		return false;
	}
	Widget->TakeWidget();
	UHorizontalBox* DistrictRow = GetDistrictRow(*Widget);
	TestNotNull(TEXT("C++ layout creates the district row"), DistrictRow);
	if (DistrictRow == nullptr)
	{
		return false;
	}

	FSntBuildingRecord BuildingRecord;
	BuildingRecord.District = ESntDistrict::Civic;
	Widget->SetView(FSntBuildingInspectorView::FromRecord(BuildingRecord, FSntEntityId{}));
	TestEqual(TEXT("Building view shows the district row"),
		static_cast<uint8>(DistrictRow->GetVisibility()), static_cast<uint8>(ESlateVisibility::HitTestInvisible));

	FSntBuildingInspectorView VehicleView;
	VehicleView.bValid = true;
	Widget->SetView(VehicleView);
	TestEqual(TEXT("Vehicle view collapses the empty district row"),
		static_cast<uint8>(DistrictRow->GetVisibility()), static_cast<uint8>(ESlateVisibility::Collapsed));

	BuildingRecord.District = ESntDistrict::Slum;
	Widget->SetView(FSntBuildingInspectorView::FromRecord(BuildingRecord, FSntEntityId{}));
	TestEqual(TEXT("A later building view restores the district row"),
		static_cast<uint8>(DistrictRow->GetVisibility()), static_cast<uint8>(ESlateVisibility::HitTestInvisible));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
