// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntVehicle.h"

#include "Components/StaticMeshComponent.h"
#include "SntSelectionFeedbackComponent.h"
#include "SntWorldBindingComponent.h"
#include "UObject/ConstructorHelpers.h"

ASntVehicle::ASntVehicle()
{
	// Bind to the vehicle registry (a representation only; owns no authoritative state).
	WorldBindingComponent = CreateDefaultSubobject<USntWorldBindingComponent>(TEXT("WorldBindingComponent"));
	WorldBindingComponent->SetEntityKind(ESntEntityKind::Vehicle);

	// Visible greybox body. The inherited capsule handles collision/movement; this is visual
	// only, so it disables its own collision. A box scaled to rough car proportions.
	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(RootComponent);
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetRelativeScale3D(FVector(2.0f, 1.0f, 0.6f));
	BodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -40.0f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMeshFinder.Succeeded())
	{
		BodyMesh->SetStaticMesh(CubeMeshFinder.Object);
	}

	// Parity with buildings (H-3.4): compose the SAME shared non-destructive indicator buildings use
	// (H-3.2). It self-reparents to the owner root + sizes from owner bounds in BeginPlay, and its
	// own ctor makes the glow ring NoCollision + non-navigation-affecting (mem:gotcha-p1012).
	FeedbackComponent = CreateDefaultSubobject<USntSelectionFeedbackComponent>(TEXT("SelectionFeedback"));
	FeedbackComponent->SetupAttachment(RootComponent);
}

const FSntVehicleRecord* ASntVehicle::GetBoundVehicleRecord() const
{
	return WorldBindingComponent != nullptr ? WorldBindingComponent->GetBoundVehicleRecord() : nullptr;
}

void ASntVehicle::OnSntSelected()
{
	// Keep the generic BP_UnitSelected seam (empty today), but the shared indicator now GOVERNS the
	// vehicle's selection feedback — parity with buildings, no BP-only path (H-3.4 DoD #1/#2).
	Super::OnSntSelected();
	if (FeedbackComponent != nullptr)
	{
		FeedbackComponent->SetSelected(true);
	}
}

void ASntVehicle::OnSntDeselected()
{
	Super::OnSntDeselected();
	if (FeedbackComponent != nullptr)
	{
		FeedbackComponent->SetSelected(false);
	}
}

void ASntVehicle::OnSntHovered()
{
	// Presentation tick on hover. NOTE: BodyMesh is NoCollision, so the H-3.3 cursor trace on
	// SelectionTraceChannel may not hit vehicles — making the hover TRIGGER (a collision primitive on
	// that channel) a separate follow-up; this routes the feedback once the trigger fires.
	if (FeedbackComponent != nullptr)
	{
		FeedbackComponent->SetHovered(true);
	}
}

void ASntVehicle::OnSntUnhovered()
{
	if (FeedbackComponent != nullptr)
	{
		FeedbackComponent->SetHovered(false);
	}
}
