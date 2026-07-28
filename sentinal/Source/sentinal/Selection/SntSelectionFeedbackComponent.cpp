// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntSelectionFeedbackComponent.h"

#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
constexpr int32 GlowMaterialSlot = 0;
}

USntSelectionFeedbackComponent::USntSelectionFeedbackComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	// A decorative ground ring: never collides, never affects navigation (per the
	// look-content gotcha - decorative planes that collide/nav-block corrupt the
	// navmesh and break vehicles), casts no shadow, and starts hidden.
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCollisionProfileName(TEXT("NoCollision"));
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
	CastShadow = false;
	bReceivesDecals = false;
	SetVisibility(false);

	// CDO-default glow content (ready assets shipped under the JumpPad folder). An
	// owner may override these via ConfigureMaterials before BeginPlay.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> RingMeshFinder(
		TEXT("/Game/LevelPrototyping/Interactable/JumpPad/Assets/Meshes/SM_CircularGlow.SM_CircularGlow"));
	RingMesh = RingMeshFinder.Object;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> SelectedFinder(
		TEXT("/Game/LevelPrototyping/Interactable/JumpPad/Assets/Materials/M_SimpleGlow.M_SimpleGlow"));
	SelectedMaterial = SelectedFinder.Object;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> HoverFinder(
		TEXT("/Game/LevelPrototyping/Interactable/JumpPad/Assets/Materials/M_GradientGlow.M_GradientGlow"));
	HoverMaterial = HoverFinder.Object;
}

void USntSelectionFeedbackComponent::ConfigureMaterials(
	UMaterialInterface* InSelectedMaterial, UMaterialInterface* InHoverMaterial)
{
	if (InSelectedMaterial != nullptr)
	{
		SelectedMaterial = InSelectedMaterial;
	}
	if (InHoverMaterial != nullptr)
	{
		HoverMaterial = InHoverMaterial;
	}
}

void USntSelectionFeedbackComponent::SetSelected(bool bInSelected)
{
	bSelected = bInSelected;
	RefreshIndicator();
}

void USntSelectionFeedbackComponent::SetHovered(bool bInHovered)
{
	bHovered = bInHovered;
	RefreshIndicator();
}

void USntSelectionFeedbackComponent::BeginPlay()
{
	Super::BeginPlay();
	EnsureRingBuilt();
	RefreshIndicator();
}

void USntSelectionFeedbackComponent::EnsureRingBuilt()
{
	if (bRingBuilt)
	{
		return;
	}
	bRingBuilt = true;

	AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr)
	{
		return;
	}

	// Re-parent to the owner's true root so the ring inherits neither a building's
	// per-podium-scaled MeshComponent (ASntBuilding re-roots onto an unscaled Pivot
	// after the base ctor) nor any other scaled attach parent.
	if (USceneComponent* Root = OwnerActor->GetRootComponent())
	{
		if (Root != this && GetAttachParent() != Root)
		{
			AttachToComponent(Root, FAttachmentTransformRules::KeepWorldTransform);
		}
	}

	// Measure the owner BEFORE assigning the ring mesh, so the ring (still mesh-less)
	// contributes nothing to the bounds it is sized from.
	FVector Origin = FVector::ZeroVector;
	FVector Extent = FVector::ZeroVector;
	OwnerActor->GetActorBounds(/*bOnlyCollidingComponents=*/false, Origin, Extent);

	// FVector components are double (UE5 LWC), so keep the ring maths in double to
	// let FMath::Max/Max3 deduce a single type and feed the double-based FVector.
	double NativeHalf = 50.0;
	if (RingMesh != nullptr)
	{
		const FBoxSphereBounds MeshBounds = RingMesh->GetBounds();
		NativeHalf = FMath::Max3(MeshBounds.BoxExtent.X, MeshBounds.BoxExtent.Y, 1.0);
		SetStaticMesh(RingMesh);
	}

	const double DesiredRadius = FMath::Max(FMath::Max(Extent.X, Extent.Y) * RingRadiusScale, 1.0);
	BaseRingScaleXY = DesiredRadius / NativeHalf;

	// Centre the ring under the bounds footprint, sitting just above the base.
	const FVector OwnerLocation = OwnerActor->GetActorLocation();
	const double BaseWorldZ = Origin.Z - Extent.Z + RingGroundOffset;
	SetRelativeLocation(FVector(
		Origin.X - OwnerLocation.X, Origin.Y - OwnerLocation.Y, BaseWorldZ - OwnerLocation.Z));
	SetRelativeRotation(FRotator::ZeroRotator);
	// The state-dependent ring material + scale are applied by RefreshIndicator.
}

void USntSelectionFeedbackComponent::RefreshIndicator()
{
	// Visibility is the authoritative, RHI-free signal (drives the headless test and
	// works even before BeginPlay assembles the ring). Selected outranks hover.
	const bool bShouldShow = bSelected || bHovered;
	SetVisibility(bShouldShow);
	if (!bShouldShow)
	{
		return;
	}

	// Selected vs hover differ by base material (the glow materials are non-parameterized,
	// so there is no runtime tint to apply) AND by ring size, so SELECTED reads more
	// prominent than HOVER. Selected = the solid SelectedMaterial at full size; hover-only
	// = the softer HoverMaterial at HoverRingScale.
	if (UMaterialInterface* DesiredMaterial = bSelected ? ToRawPtr(SelectedMaterial) : ToRawPtr(HoverMaterial))
	{
		SetMaterial(GlowMaterialSlot, DesiredMaterial);
	}
	const double Step = bSelected ? 1.0 : static_cast<double>(HoverRingScale);
	SetRelativeScale3D(FVector(BaseRingScaleXY * Step, BaseRingScaleXY * Step, 1.0));
}
