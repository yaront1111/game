// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntVehicle.h"

#include "Components/StaticMeshComponent.h"
#include "SntWorldBindingComponent.h"
#include "UObject/ConstructorHelpers.h"

ASntVehicle::ASntVehicle()
{
	// Bind to the vehicle registry (a representation only; owns no authoritative state).
	WorldBindingComponent = CreateDefaultSubobject<USntWorldBindingComponent>(TEXT("WorldBindingComponent"));
	WorldBindingComponent->SetEntityKind(ESntWorldEntityKind::Vehicle);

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
}

const FSntVehicleRecord* ASntVehicle::GetBoundVehicleRecord() const
{
	return WorldBindingComponent != nullptr ? WorldBindingComponent->GetBoundVehicleRecord() : nullptr;
}
