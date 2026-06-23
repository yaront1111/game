#if WITH_DEV_AUTOMATION_TESTS

#include "InputAction.h"
#include "InputMappingContext.h"
#include "Misc/AutomationTest.h"
#include "UObject/Class.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UnrealType.h"

namespace
{
constexpr const TCHAR* CityMouseContextPath = TEXT("/Game/Variant_Strategy/Input/IMC_City_Mouse.IMC_City_Mouse");
constexpr const TCHAR* CityRotateActionPath = TEXT("/Game/Variant_Strategy/Input/Actions/IA_City_RotateCamera.IA_City_RotateCamera");
constexpr const TCHAR* CityZoomWheelActionPath = TEXT("/Game/Variant_Strategy/Input/Actions/IA_City_ZoomWheel.IA_City_ZoomWheel");
constexpr const TCHAR* CityPlayerControllerClassPath = TEXT("/Game/Variant_Strategy/Blueprints/BP_SntCityPlayerController.BP_SntCityPlayerController_C");
constexpr const TCHAR* StrategyMoveActionPath = TEXT("/Game/Variant_Strategy/Input/Actions/IA_Strategy_MoveCamera.IA_Strategy_MoveCamera");
constexpr const TCHAR* StrategyZoomActionPath = TEXT("/Game/Variant_Strategy/Input/Actions/IA_Strategy_Zoom.IA_Strategy_Zoom");
constexpr const TCHAR* StrategyResetActionPath = TEXT("/Game/Variant_Strategy/Input/Actions/IA_Strategy_ResetCamera.IA_Strategy_ResetCamera");

struct FSntCityInputAssets
{
	const UInputMappingContext* CityMouseContext = nullptr;
	const UInputAction* CityRotateAction = nullptr;
	const UInputAction* StrategyMoveAction = nullptr;
	const UInputAction* StrategyZoomAction = nullptr;
	const UInputAction* StrategyResetAction = nullptr;
};

UObject* GetObjectPropertyValue(UClass* Class, UObject* Object, const TCHAR* PropertyName)
{
	const FObjectPropertyBase* Property = FindFProperty<FObjectPropertyBase>(Class, PropertyName);
	return Property != nullptr ? Property->GetObjectPropertyValue_InContainer(Object) : nullptr;
}

bool HasMappingForAction(const UInputMappingContext* Context, const UInputAction* Action)
{
	return Context != nullptr && Action != nullptr && Context->HasMappingForInputAction(Action);
}

FSntCityInputAssets LoadInputAssets(FAutomationTestBase& Test)
{
	FSntCityInputAssets Assets;
	Assets.CityMouseContext = LoadObject<UInputMappingContext>(nullptr, CityMouseContextPath);
	Assets.CityRotateAction = LoadObject<UInputAction>(nullptr, CityRotateActionPath);
	Assets.StrategyMoveAction = LoadObject<UInputAction>(nullptr, StrategyMoveActionPath);
	Assets.StrategyZoomAction = LoadObject<UInputAction>(nullptr, StrategyZoomActionPath);
	Assets.StrategyResetAction = LoadObject<UInputAction>(nullptr, StrategyResetActionPath);

	Test.TestNotNull(TEXT("IMC_City_Mouse resolves"), Assets.CityMouseContext);
	Test.TestNotNull(TEXT("IA_City_RotateCamera resolves"), Assets.CityRotateAction);
	Test.TestTrue(TEXT("IMC_City_Mouse maps IA_City_RotateCamera"),
		HasMappingForAction(Assets.CityMouseContext, Assets.CityRotateAction));
	return Assets;
}

void TestRotateActionShape(FAutomationTestBase& Test, const FSntCityInputAssets& Assets)
{
	const UInputAction* CityZoomWheelAction = Cast<UInputAction>(
		StaticLoadObject(UInputAction::StaticClass(), nullptr, CityZoomWheelActionPath, nullptr, LOAD_NoWarn));
	Test.TestNull(TEXT("No IA_City_ZoomWheel double-bind action exists"), CityZoomWheelAction);
	if (Assets.CityRotateAction != nullptr)
	{
		Test.TestEqual(TEXT("IA_City_RotateCamera is Axis1D"),
			Assets.CityRotateAction->ValueType,
			EInputActionValueType::Axis1D);
	}
	Test.TestTrue(TEXT("Rotate action is distinct from strategy move"),
		Assets.CityRotateAction != Assets.StrategyMoveAction);
	Test.TestTrue(TEXT("Rotate action is distinct from strategy zoom"),
		Assets.CityRotateAction != Assets.StrategyZoomAction);
	Test.TestTrue(TEXT("Rotate action is distinct from strategy reset"),
		Assets.CityRotateAction != Assets.StrategyResetAction);
}

void TestControllerDefaults(FAutomationTestBase& Test, const FSntCityInputAssets& Assets)
{
	UClass* CityControllerClass = LoadObject<UClass>(nullptr, CityPlayerControllerClassPath);
	Test.TestNotNull(TEXT("BP_SntCityPlayerController class resolves"), CityControllerClass);
	if (CityControllerClass == nullptr)
	{
		return;
	}

	UObject* CityControllerDefaults = CityControllerClass->GetDefaultObject();
	Test.TestNotNull(TEXT("BP_SntCityPlayerController default object resolves"), CityControllerDefaults);
	Test.TestTrue(TEXT("MouseMappingContext uses IMC_City_Mouse"), GetObjectPropertyValue(
		CityControllerClass, CityControllerDefaults, TEXT("MouseMappingContext")) == Assets.CityMouseContext);
	Test.TestTrue(TEXT("RotateCameraAction is assigned on BP defaults"), GetObjectPropertyValue(
		CityControllerClass, CityControllerDefaults, TEXT("RotateCameraAction")) == Assets.CityRotateAction);
	Test.TestTrue(TEXT("MoveCameraAction remains assigned"), GetObjectPropertyValue(
		CityControllerClass, CityControllerDefaults, TEXT("MoveCameraAction")) != nullptr);
	Test.TestTrue(TEXT("ZoomCameraAction remains assigned"), GetObjectPropertyValue(
		CityControllerClass, CityControllerDefaults, TEXT("ZoomCameraAction")) != nullptr);
	Test.TestTrue(TEXT("ResetCameraAction remains assigned"), GetObjectPropertyValue(
		CityControllerClass, CityControllerDefaults, TEXT("ResetCameraAction")) != nullptr);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntCityInputBindingsTest,
	"Sentinal.Input.CityInputBindings",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntCityInputBindingsTest::RunTest(const FString& Parameters)
{
	const FSntCityInputAssets Assets = LoadInputAssets(*this);
	TestRotateActionShape(*this, Assets);
	TestControllerDefaults(*this, Assets);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
