// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntSelectableActor.h"

#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"

namespace
{
constexpr int32 FeedbackMaterialSlot = 0;
}

ASntSelectableActor::ASntSelectableActor()
{
	PrimaryActorTick.bCanEverTick = false;

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(MeshComponent);
}

void ASntSelectableActor::OnSntSelected()
{
	bSntSelected = true;
	RefreshFeedbackMaterial();
	BP_OnSntSelected();
}

void ASntSelectableActor::OnSntDeselected()
{
	bSntSelected = false;
	RefreshFeedbackMaterial();
	BP_OnSntDeselected();
}

void ASntSelectableActor::OnSntHovered()
{
	bSntHovered = true;
	RefreshFeedbackMaterial();
	BP_OnSntHovered();
}

void ASntSelectableActor::OnSntUnhovered()
{
	bSntHovered = false;
	RefreshFeedbackMaterial();
	BP_OnSntUnhovered();
}

void ASntSelectableActor::CacheDefaultMaterial()
{
	if (!bHasCachedDefaultMaterial && MeshComponent != nullptr)
	{
		CachedDefaultMaterial = MeshComponent->GetMaterial(FeedbackMaterialSlot);
		bHasCachedDefaultMaterial = true;
	}
}

void ASntSelectableActor::RefreshFeedbackMaterial()
{
	if (MeshComponent == nullptr)
	{
		return;
	}

	CacheDefaultMaterial();
	if (bSntSelected && SelectionFeedbackMaterial != nullptr)
	{
		MeshComponent->SetMaterial(FeedbackMaterialSlot, SelectionFeedbackMaterial);
		return;
	}

	if (bSntHovered && HoverFeedbackMaterial != nullptr)
	{
		MeshComponent->SetMaterial(FeedbackMaterialSlot, HoverFeedbackMaterial);
		return;
	}

	MeshComponent->SetMaterial(FeedbackMaterialSlot, CachedDefaultMaterial);
}
