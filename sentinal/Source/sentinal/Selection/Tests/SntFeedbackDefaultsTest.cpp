// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "SntBuilding.h"
#include "SntModularBuilding.h"
#include "SntSelectionFeedbackComponent.h"

#include "Materials/MaterialInterface.h"
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"
#include "UObject/UObjectGlobals.h"

// Headless guard for the H-3.1 durable feedback-material defaults. The regen-fragile per-instance
// stopgap (P1-012, mem:gotcha-p1012-look-content) is killed by durable C++ CDO defaults: the
// ASntSelectableActor ctor sets SelectionFeedbackMaterial/HoverFeedbackMaterial (forwarded to the
// non-destructive USntSelectionFeedbackComponent ring in BeginPlay), and the ring itself ships
// CDO-default glow materials. This test asserts BOTH layers are non-null + correctly wired on the
// concrete building CDOs, reading the protected fields via reflection (no getter exists). So an
// empty feedback slot can never silently ship again. -nullrhi/-nosound-safe: pure CDO property
// reads, no world, no RHI, no playback.

namespace
{
	UObject* GetObjectProperty(UClass* Class, UObject* Object, const TCHAR* PropertyName)
	{
		const FObjectPropertyBase* Property = FindFProperty<FObjectPropertyBase>(Class, PropertyName);
		return Property != nullptr ? Property->GetObjectPropertyValue_InContainer(Object) : nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntFeedbackMaterialDefaultsTest,
	"Sentinal.Selection.FeedbackMaterialDefaults",
	EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)

bool FSntFeedbackMaterialDefaultsTest::RunTest(const FString& Parameters)
{
	// (1) Both concrete building CDOs ship non-null, correctly-wired feedback-material defaults,
	// inherited from the abstract ASntSelectableActor ctor — proof of the durable, regen-safe default.
	for (UClass* BuildingClass : { ASntBuilding::StaticClass(), ASntModularBuilding::StaticClass() })
	{
		UObject* CDO = BuildingClass->GetDefaultObject();
		TestNotNull(*FString::Printf(TEXT("%s CDO exists"), *BuildingClass->GetName()), CDO);
		if (CDO == nullptr)
		{
			continue;
		}

		UObject* SelectionMat = GetObjectProperty(BuildingClass, CDO, TEXT("SelectionFeedbackMaterial"));
		UObject* HoverMat = GetObjectProperty(BuildingClass, CDO, TEXT("HoverFeedbackMaterial"));
		TestNotNull(*FString::Printf(TEXT("%s ships a non-null SelectionFeedbackMaterial"), *BuildingClass->GetName()), SelectionMat);
		TestNotNull(*FString::Printf(TEXT("%s ships a non-null HoverFeedbackMaterial"), *BuildingClass->GetName()), HoverMat);

		if (SelectionMat != nullptr)
		{
			TestTrue(TEXT("SelectionFeedbackMaterial is a UMaterialInterface"),
				SelectionMat->IsA(UMaterialInterface::StaticClass()));
			TestTrue(TEXT("SelectionFeedbackMaterial is wired to M_SimpleGlow"),
				SelectionMat->GetPathName().Contains(TEXT("M_SimpleGlow")));
		}
		if (HoverMat != nullptr)
		{
			TestTrue(TEXT("HoverFeedbackMaterial is a UMaterialInterface"),
				HoverMat->IsA(UMaterialInterface::StaticClass()));
			TestTrue(TEXT("HoverFeedbackMaterial is wired to M_GradientGlow"),
				HoverMat->GetPathName().Contains(TEXT("M_GradientGlow")));
		}
	}

	// (2) The non-destructive ring component itself ships non-null CDO-default glow content — the
	// durable fallback that keeps feedback visible across a build_city.py regen even with no override.
	UClass* CompClass = USntSelectionFeedbackComponent::StaticClass();
	UObject* CompCDO = CompClass->GetDefaultObject();
	TestNotNull(TEXT("USntSelectionFeedbackComponent CDO exists"), CompCDO);
	if (CompCDO != nullptr)
	{
		TestNotNull(TEXT("Ring component ships a non-null SelectedMaterial default"),
			GetObjectProperty(CompClass, CompCDO, TEXT("SelectedMaterial")));
		TestNotNull(TEXT("Ring component ships a non-null HoverMaterial default"),
			GetObjectProperty(CompClass, CompCDO, TEXT("HoverMaterial")));
		TestNotNull(TEXT("Ring component ships a non-null RingMesh default"),
			GetObjectProperty(CompClass, CompCDO, TEXT("RingMesh")));
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
