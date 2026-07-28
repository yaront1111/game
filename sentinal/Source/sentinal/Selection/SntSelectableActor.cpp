// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntSelectableActor.h"

#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "SntSelectionFeedbackComponent.h"
#include "UObject/ConstructorHelpers.h"

ASntSelectableActor::ASntSelectableActor()
{
	PrimaryActorTick.bCanEverTick = false;

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(MeshComponent);

	// Non-destructive selection/hover indicator. It rings the actor on its own
	// channel and never touches MeshComponent's material slots, so a RebuildVisual
	// slot-0 reassignment cannot clear the highlight. Subclasses inherit it as-is.
	FeedbackComponent = CreateDefaultSubobject<USntSelectionFeedbackComponent>(TEXT("SelectionFeedback"));
	FeedbackComponent->SetupAttachment(MeshComponent);

	// Durable C++ CDO defaults for the feedback glow materials (H-3.1): set on the abstract base so
	// BOTH building subclasses inherit them with NO per-instance assignment (regen-safe). BeginPlay
	// forwards these to FeedbackComponent as overrides; they intentionally MATCH the ring's own glow
	// defaults (M_SimpleGlow selected / M_GradientGlow hover), making the actor the explicit durable
	// source with no visual change. A missing asset leaves the field null (caught by the CDO test);
	// ConfigureMaterials then simply keeps the component's own default.
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> SelectionGlowFinder(
		TEXT("/Game/LevelPrototyping/Interactable/JumpPad/Assets/Materials/M_SimpleGlow.M_SimpleGlow"));
	if (SelectionGlowFinder.Succeeded())
	{
		SelectionFeedbackMaterial = SelectionGlowFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> HoverGlowFinder(
		TEXT("/Game/LevelPrototyping/Interactable/JumpPad/Assets/Materials/M_GradientGlow.M_GradientGlow"));
	if (HoverGlowFinder.Succeeded())
	{
		HoverFeedbackMaterial = HoverGlowFinder.Object;
	}
}

void ASntSelectableActor::BeginPlay()
{
	// Forward any owner-assigned feedback materials as overrides BEFORE the
	// component's own BeginPlay builds its MIDs (Super::BeginPlay dispatches the
	// component BeginPlay), so the override is in place when the ring is assembled.
	if (FeedbackComponent != nullptr)
	{
		FeedbackComponent->ConfigureMaterials(SelectionFeedbackMaterial, HoverFeedbackMaterial);
	}

	Super::BeginPlay();
}

void ASntSelectableActor::OnSntSelected()
{
	bSntSelected = true;
	if (FeedbackComponent != nullptr)
	{
		FeedbackComponent->SetSelected(true);
	}
	BP_OnSntSelected();
}

void ASntSelectableActor::OnSntDeselected()
{
	bSntSelected = false;
	if (FeedbackComponent != nullptr)
	{
		FeedbackComponent->SetSelected(false);
	}
	BP_OnSntDeselected();
}

void ASntSelectableActor::OnSntHovered()
{
	bSntHovered = true;
	if (FeedbackComponent != nullptr)
	{
		FeedbackComponent->SetHovered(true);
	}
	BP_OnSntHovered();
}

void ASntSelectableActor::OnSntUnhovered()
{
	bSntHovered = false;
	if (FeedbackComponent != nullptr)
	{
		FeedbackComponent->SetHovered(false);
	}
	BP_OnSntUnhovered();
}
