#if WITH_DEV_AUTOMATION_TESTS

#include "StrategyPlayerController.h"

#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraSystem.h"
#include "Misc/AutomationTest.h"
#include "UObject/Class.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UnrealType.h"

namespace
{
constexpr const TCHAR* CursorFeedbackControllerClassPath =
	TEXT("/Game/Variant_Strategy/Blueprints/BP_SntCityPlayerController.BP_SntCityPlayerController_C");

const UObject* GetObjectPropertyValue(const UClass* Class, const UObject* Object, const TCHAR* PropertyName)
{
	const FObjectPropertyBase* Property = FindFProperty<FObjectPropertyBase>(Class, PropertyName);
	return Property != nullptr ? Property->GetObjectPropertyValue_InContainer(Object) : nullptr;
}

void TestCursorRouting(FAutomationTestBase& Test)
{
	UNiagaraSystem* SuccessSentinel = NewObject<UNiagaraSystem>(GetTransientPackage());
	UNiagaraSystem* FailureSentinel = NewObject<UNiagaraSystem>(GetTransientPackage());
	Test.TestNotNull(TEXT("Success FX sentinel constructs"), SuccessSentinel);
	Test.TestNotNull(TEXT("Failure FX sentinel constructs"), FailureSentinel);
	Test.TestTrue(TEXT("Sentinels are distinct objects"), SuccessSentinel != FailureSentinel);
	Test.TestTrue(TEXT("bPositive=true routes to the success FX"),
		AStrategyPlayerController::ChooseCursorFX(true, SuccessSentinel, FailureSentinel) == SuccessSentinel);
	Test.TestTrue(TEXT("bPositive=false routes to the failure FX"),
		AStrategyPlayerController::ChooseCursorFX(false, SuccessSentinel, FailureSentinel) == FailureSentinel);
	Test.TestTrue(TEXT("Null success FX with bPositive=true stays null"),
		AStrategyPlayerController::ChooseCursorFX(true, nullptr, FailureSentinel) == nullptr);
	Test.TestTrue(TEXT("Null failure FX with bPositive=false stays null"),
		AStrategyPlayerController::ChooseCursorFX(false, SuccessSentinel, nullptr) == nullptr);
	const FLinearColor SuccessColor = AStrategyPlayerController::ChooseCursorFlashColor(true);
	const FLinearColor FailureColor = AStrategyPlayerController::ChooseCursorFlashColor(false);
	Test.TestTrue(TEXT("Success flash is visibly green"),
		SuccessColor.G > SuccessColor.R * 5.0f && SuccessColor.G > SuccessColor.B * 5.0f);
	Test.TestTrue(TEXT("Failure flash is visibly red"),
		FailureColor.R > FailureColor.G * 5.0f && FailureColor.R > FailureColor.B * 5.0f);
	Test.TestEqual(TEXT("Success flash is fully opaque"), SuccessColor.A, 1.0f);
	Test.TestEqual(TEXT("Failure flash is fully opaque"), FailureColor.A, 1.0f);
}

void TestNativeNiagaraDefaults(FAutomationTestBase& Test, const AStrategyPlayerController& CDO)
{
	const UNiagaraSystem* SuccessFX = CDO.GetCursorSelectSuccessFX();
	const UNiagaraSystem* FailureFX = CDO.GetCursorSelectFailureFX();
	Test.TestNotNull(TEXT("CDO ships a non-null success cursor FX"), SuccessFX);
	Test.TestNotNull(TEXT("CDO ships a non-null failure cursor FX"), FailureFX);
	if (SuccessFX != nullptr)
	{
		Test.TestTrue(TEXT("Success cursor FX is a UNiagaraSystem"), SuccessFX->IsA<UNiagaraSystem>());
		Test.TestTrue(TEXT("Success field is wired to the FX_Cursor_Success asset"),
			SuccessFX->GetPathName().Contains(TEXT("FX_Cursor_Success")));
	}
	if (FailureFX != nullptr)
	{
		Test.TestTrue(TEXT("Failure cursor FX is a UNiagaraSystem"), FailureFX->IsA<UNiagaraSystem>());
		Test.TestTrue(TEXT("Failure field is wired to the FX_Cursor_Failure asset"),
			FailureFX->GetPathName().Contains(TEXT("FX_Cursor_Failure")));
	}
	Test.TestTrue(TEXT("Success and failure cursor FX are distinct assets"), SuccessFX != FailureFX);
	return;
}

void TestNativeFlashMeshDefaults(FAutomationTestBase& Test, const AStrategyPlayerController& CDO)
{
	const UStaticMesh* FlashMesh = CDO.GetCursorFeedbackFlashMesh();
	Test.TestNotNull(TEXT("CDO ships a non-null cursor flash mesh"), FlashMesh);
	if (FlashMesh != nullptr)
	{
		Test.TestTrue(TEXT("Flash uses the proven top-down SM_CircularGlow mesh"),
			FlashMesh->GetPathName().Contains(TEXT("SM_CircularGlow")));
	}

	const UMaterialInterface* FlashMaterial = CDO.GetCursorFeedbackFlashMaterial();
	Test.TestNotNull(TEXT("CDO ships a non-null flash material"), FlashMaterial);
	if (FlashMaterial != nullptr)
	{
		Test.TestTrue(TEXT("Flash material uses the genuinely tintable M_FlatCol content"),
			FlashMaterial->GetPathName().Contains(TEXT("M_FlatCol")));
	}
}

bool TestNativeControllerDefaults(FAutomationTestBase& Test)
{
	const AStrategyPlayerController* CDO = GetDefault<AStrategyPlayerController>();
	Test.TestNotNull(TEXT("AStrategyPlayerController CDO exists"), CDO);
	if (CDO == nullptr)
	{
		return false;
	}
	TestNativeNiagaraDefaults(Test, *CDO);
	TestNativeFlashMeshDefaults(Test, *CDO);
	return true;
}

void TestDeployedAssetField(
	FAutomationTestBase& Test,
	const UClass* ControllerClass,
	const UObject* ControllerCDO,
	const TCHAR* PropertyName,
	const UClass* ExpectedClass,
	const TCHAR* ExpectedAssetName)
{
	const UObject* Asset = GetObjectPropertyValue(ControllerClass, ControllerCDO, PropertyName);
	Test.TestNotNull(FString::Printf(TEXT("Deployed %s field is non-null"), PropertyName), Asset);
	Test.TestTrue(FString::Printf(TEXT("Deployed %s field has the expected type"), PropertyName),
		Asset != nullptr && Asset->IsA(ExpectedClass));
	Test.TestTrue(FString::Printf(TEXT("Deployed %s field resolves %s"), PropertyName, ExpectedAssetName),
		Asset != nullptr && Asset->GetPathName().Contains(ExpectedAssetName));
}

void TestDeployedControllerDefaults(FAutomationTestBase& Test)
{
	UClass* ControllerClass = LoadObject<UClass>(nullptr, CursorFeedbackControllerClassPath);
	Test.TestNotNull(TEXT("Deployed BP_SntCityPlayerController class resolves"), ControllerClass);
	if (ControllerClass == nullptr)
	{
		return;
	}

	Test.TestTrue(TEXT("Deployed controller derives from AStrategyPlayerController"),
		ControllerClass->IsChildOf(AStrategyPlayerController::StaticClass()));
	const UObject* ControllerCDO = ControllerClass->GetDefaultObject();
	Test.TestNotNull(TEXT("Deployed BP_SntCityPlayerController CDO resolves"), ControllerCDO);
	if (ControllerCDO == nullptr)
	{
		return;
	}

	TestDeployedAssetField(Test, ControllerClass, ControllerCDO, TEXT("CursorSelectSuccessFX"),
		UNiagaraSystem::StaticClass(), TEXT("FX_Cursor_Success"));
	TestDeployedAssetField(Test, ControllerClass, ControllerCDO, TEXT("CursorSelectFailureFX"),
		UNiagaraSystem::StaticClass(), TEXT("FX_Cursor_Failure"));
	TestDeployedAssetField(Test, ControllerClass, ControllerCDO, TEXT("CursorFeedbackFlashMesh"),
		UStaticMesh::StaticClass(), TEXT("SM_CircularGlow"));
	TestDeployedAssetField(Test, ControllerClass, ControllerCDO, TEXT("CursorFeedbackFlashMaterial"),
		UMaterialInterface::StaticClass(), TEXT("M_FlatCol"));
}

void TestOrthoReadableSpawnTransform(FAutomationTestBase& Test)
{
	const FVector ClickLocation(125.0, -250.0, 40.0);
	const FTransform SpawnTransform =
		AStrategyPlayerController::MakeCursorFeedbackSpawnTransform(ClickLocation);
	Test.TestEqual(TEXT("Feedback keeps the click X coordinate"), SpawnTransform.GetLocation().X, ClickLocation.X);
	Test.TestEqual(TEXT("Feedback keeps the click Y coordinate"), SpawnTransform.GetLocation().Y, ClickLocation.Y);
	Test.TestEqual(TEXT("Feedback is lifted 24 cm above the clicked surface"),
		SpawnTransform.GetLocation().Z, ClickLocation.Z + 24.0);
	Test.TestEqual(TEXT("Feedback uses a prominent uniform scale"), SpawnTransform.GetScale3D(), FVector(6.0));
	Test.TestTrue(TEXT("Feedback stays flat in the ground plane"),
		SpawnTransform.GetRotation().Equals(FQuat::Identity));
}
}

// Headless smoke test for the H-3.5a cursor success/failure FX seam. The visual burst
// (UNiagaraFunctionLibrary::SpawnSystemAtLocation) needs a live world + RHI and is verified
// separately by screenshot; here we prove the two pure, world-free contracts that decide
// WHICH FX plays:
//   (1) ChooseCursorFX routing - success FX on a valid select, failure FX otherwise, and
//       null-safe (a missing field stays null so the guarded spawn becomes a no-op), and
//   (2) the controller CDO ships non-null Niagara FX defaults - guarding the known
//       "empty FX field ships" regression (mem:gotcha-p1012-look-content). AStrategyPlayerController
//       is UCLASS(abstract) but GetDefault<>() still yields a CDO with the constructor
//       FObjectFinder defaults applied.
// No SpawnSystemAtLocation is called, so the test is safe under -nullrhi.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntCursorFeedbackFXTest,
	"Sentinal.City.CursorSelectFeedbackFX",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntCursorFeedbackFXTest::RunTest(const FString& Parameters)
{
	TestCursorRouting(*this);
	if (!TestNativeControllerDefaults(*this))
	{
		return false;
	}
	TestDeployedControllerDefaults(*this);
	TestOrthoReadableSpawnTransform(*this);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
