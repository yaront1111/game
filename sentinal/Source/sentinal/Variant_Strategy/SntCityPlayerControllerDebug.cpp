// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntCityPlayerController.h"

#if WITH_EDITOR && !UE_BUILD_SHIPPING

#include "Camera/CameraComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "SntCityCameraPawn.h"
#include "SntDebugSelectionResolver.h"
#include "SntSimulationSubsystem.h"
#include "SntWorldBindingComponent.h"
#include "sentinal.h"

namespace
{
TArray<FSntDebugSelectionCandidate> GatherDebugSelectionCandidates(
	const ASntCityPlayerController& Controller)
{
	TArray<FSntDebugSelectionCandidate> Candidates;
	const UWorld* World = Controller.GetWorld();
	const UGameInstance* GameInstance = World != nullptr ? World->GetGameInstance() : nullptr;
	const USntSimulationSubsystem* Simulation =
		GameInstance != nullptr ? GameInstance->GetSubsystem<USntSimulationSubsystem>() : nullptr;
	if (Simulation == nullptr)
	{
		UE_LOG(Logsentinal, Warning, TEXT("Snt debug selection has no simulation subsystem."));
		return Candidates;
	}

	TArray<AActor*> SelectableActors;
	UGameplayStatics::GetAllActorsWithInterface(
		&Controller, USntSelectable::StaticClass(), SelectableActors);
	for (AActor* Actor : SelectableActors)
	{
		const USntWorldBindingComponent* Binding = IsValid(Actor)
			? Actor->FindComponentByClass<USntWorldBindingComponent>()
			: nullptr;
		const FSntEntityId Id = Binding != nullptr ? Binding->GetRuntimeId() : FSntEntityId();
		if (!Id.IsValid())
		{
			continue;
		}

		const bool bBuilding = Simulation->FindBuilding(Id) != nullptr;
		const bool bVehicle = Simulation->FindVehicle(Id) != nullptr;
		if (bBuilding != bVehicle)
		{
			Candidates.Add({Actor, Id, bBuilding ? ESntEntityKind::Building : ESntEntityKind::Vehicle});
		}
	}
	return Candidates;
}

void CenterDebugViewOnTarget(ASntCityPlayerController& Controller, const AActor& Target)
{
	APawn* ViewPawn = Controller.GetPawn();
	const UCameraComponent* Camera = IsValid(ViewPawn)
		? ViewPawn->FindComponentByClass<UCameraComponent>()
		: nullptr;
	if (Camera == nullptr)
	{
		return;
	}

	FVector FocusTarget;
	FVector BoundsExtent;
	Target.GetActorBounds(false, FocusTarget, BoundsExtent);
	const FVector Forward = Camera->GetForwardVector();
	if (FMath::IsNearlyZero(Forward.Z))
	{
		return;
	}
	const FVector CameraLocation = Camera->GetComponentLocation();
	const double Distance = (FocusTarget.Z - CameraLocation.Z) / Forward.Z;
	if (!FMath::IsFinite(Distance) || Distance <= 0.0)
	{
		return;
	}
	const FVector CurrentCenter = CameraLocation + Forward * Distance;
	const FVector CenteringDelta = FocusTarget - CurrentCenter;
	ViewPawn->SetActorLocation(
		ViewPawn->GetActorLocation() + FVector(CenteringDelta.X, CenteringDelta.Y, 0.0));
	if (ASntCityCameraPawn* CityCameraPawn = Cast<ASntCityCameraPawn>(ViewPawn))
	{
		// The pawn clamps this request to its configured closest supported zoom, then eases toward it.
		CityCameraPawn->SetZoomModifier(0.0f);
	}
}

bool SelectDebugTarget(
	ASntCityPlayerController& Controller,
	AActor* Target,
	const TCHAR* Operation)
{
	if (!IsValid(Target))
	{
		UE_LOG(Logsentinal, Warning, TEXT("Snt debug selection '%s' found no live record-backed target."), Operation);
		return false;
	}
	if (!Controller.DoSelectCommand(Target->GetActorLocation(), false, Target))
	{
		UE_LOG(Logsentinal, Warning, TEXT("Snt debug selection '%s' was rejected for %s."), Operation, *GetPathNameSafe(Target));
		return false;
	}
	if (!IsValid(Target))
	{
		UE_LOG(Logsentinal, Warning, TEXT("Snt debug selection '%s' target was destroyed during selection."), Operation);
		return false;
	}

	CenterDebugViewOnTarget(Controller, *Target);
	const USntWorldBindingComponent* Binding = Target->FindComponentByClass<USntWorldBindingComponent>();
	const FSntEntityId TargetId = Binding != nullptr ? Binding->GetRuntimeId() : FSntEntityId();
	UE_LOG(
		Logsentinal,
		Display,
		TEXT("Snt debug selection '%s' selected %s id=%s."),
		Operation,
		*GetPathNameSafe(Target),
		*TargetId.ToString());
	return true;
}
}

bool ASntCityPlayerController::SntDebugSelectFirstBuilding()
{
	const TArray<FSntDebugSelectionCandidate> Candidates = GatherDebugSelectionCandidates(*this);
	return SelectDebugTarget(
		*this,
		FSntDebugSelectionResolver::ResolveFirst(Candidates, ESntEntityKind::Building),
		TEXT("first-building"));
}

bool ASntCityPlayerController::SntDebugSelectFirstVehicle()
{
	const TArray<FSntDebugSelectionCandidate> Candidates = GatherDebugSelectionCandidates(*this);
	return SelectDebugTarget(
		*this,
		FSntDebugSelectionResolver::ResolveFirst(Candidates, ESntEntityKind::Vehicle),
		TEXT("first-vehicle"));
}

bool ASntCityPlayerController::SntDebugSelectById(const FString& EntityIdText)
{
	FSntEntityId Id;
	if (!FSntDebugSelectionResolver::ParseEntityId(EntityIdText, Id))
	{
		UE_LOG(
			Logsentinal,
			Warning,
			TEXT("Snt debug selection rejected entity id text (length=%d)."),
			EntityIdText.Len());
		return false;
	}
	const TArray<FSntDebugSelectionCandidate> Candidates = GatherDebugSelectionCandidates(*this);
	return SelectDebugTarget(
		*this,
		FSntDebugSelectionResolver::ResolveById(Candidates, Id),
		TEXT("by-id"));
}

bool ASntCityPlayerController::SntDebugClearSelection()
{
	DoDeselectAllUnitsCommand();
	UE_LOG(Logsentinal, Display, TEXT("Snt debug selection cleared."));
	return true;
}

#endif // WITH_EDITOR && !UE_BUILD_SHIPPING
