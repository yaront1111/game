// Copyright Epic Games, Inc. All Rights Reserved.


#include "StrategyPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "InputMappingContext.h"
#include "Camera/CameraComponent.h"
#include "StrategyPawn.h"
#include "Camera/CameraComponent.h"
#include "InputActionValue.h"
#include "StrategyHUD.h"
#include "Engine/CollisionProfile.h"
#include "Kismet/GameplayStatics.h"
#include "StrategyUnit.h"
#include "NavigationSystem.h"
#include "Engine/OverlapResult.h"
#include "InputAction.h"
#include "StrategyTouchControls.h"
#include "Widgets/Input/SVirtualJoystick.h"
#include "sentinal.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "UObject/ConstructorHelpers.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
constexpr double CursorFeedbackWorldScale = 6.0;
constexpr double CursorFeedbackZLiftCm = 24.0;
constexpr float CursorFeedbackFlashLifetimeSeconds = 0.75f;
constexpr FLinearColor CursorFeedbackSuccessColor(0.05f, 0.9f, 0.15f, 1.0f);
constexpr FLinearColor CursorFeedbackFailureColor(0.9f, 0.05f, 0.05f, 1.0f);
const FName CursorFeedbackColorParameter(TEXT("Base Color"));

bool IsUsableSelectable(const TScriptInterface<ISntSelectable>& Selectable)
{
	return Selectable.GetObject() != nullptr
		&& Selectable.GetInterface() != nullptr
		&& IsValid(Selectable.GetObject());
}

TScriptInterface<ISntSelectable> MakeSelectableInterface(UObject* Object)
{
	TScriptInterface<ISntSelectable> Selectable;
	if (Object == nullptr || !Object->GetClass()->ImplementsInterface(USntSelectable::StaticClass()))
	{
		return Selectable;
	}

	ISntSelectable* Interface = Cast<ISntSelectable>(Object);
	if (Interface != nullptr)
	{
		Selectable.SetObject(Object);
		Selectable.SetInterface(Interface);
	}
	return Selectable;
}

int32 FindSelectionIndex(
	const TArray<TScriptInterface<ISntSelectable>>& SelectionSet,
	const TScriptInterface<ISntSelectable>& Picked)
{
	UObject* PickedObject = Picked.GetObject();
	return SelectionSet.IndexOfByPredicate(
		[PickedObject](const TScriptInterface<ISntSelectable>& Entry)
		{
			return Entry.GetObject() == PickedObject;
		});
}

TArray<AStrategyUnit*> GatherSelectedUnits(const TArray<TScriptInterface<ISntSelectable>>& SelectionSet)
{
	TArray<AStrategyUnit*> Units;
	for (const TScriptInterface<ISntSelectable>& Entry : SelectionSet)
	{
		if (AStrategyUnit* Unit = Cast<AStrategyUnit>(Entry.GetObject()))
		{
			Units.Add(Unit);
		}
	}
	return Units;
}
}

AStrategyPlayerController::AStrategyPlayerController()
{
	// mouse cursor should always be shown
	bShowMouseCursor = true;

	// Editor-overridable defaults for the one-shot cursor select feedback FX. This is the
	// ONLY place an FX asset path appears: the select logic reads the UPROPERTY fields only,
	// so the FX stay data-driven (no asset paths in select logic). Mirrors the H-3.1 material
	// constructor defaults. Each assignment is guarded so a missing asset leaves a null field
	// (caught by the headless CDO test) rather than crashing CDO construction.
	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> SuccessFinder(TEXT("/Game/TopDown/Cursor/FX_Cursor_Success"));
	if (SuccessFinder.Succeeded())
	{
		CursorSelectSuccessFX = SuccessFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> FailureFinder(TEXT("/Game/TopDown/Cursor/FX_Cursor_Failure"));
	if (FailureFinder.Succeeded())
	{
		CursorSelectFailureFX = FailureFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> FlashMeshFinder(
		TEXT("/Game/LevelPrototyping/Interactable/JumpPad/Assets/Meshes/SM_CircularGlow"));
	if (FlashMeshFinder.Succeeded())
	{
		CursorFeedbackFlashMesh = FlashMeshFinder.Object;
	}

	// M_SimpleGlow/M_GradientGlow cannot be runtime-tinted (confirmed via MaterialTools.get_expressions;
	// see SntSelectionFeedbackComponent.h) - their Color/Custom Prim Switch params are wired through a
	// ParticleColor-vs-VectorParameter lerp that a plain (non-Niagara) mesh never selects away from
	// ParticleColor. M_FlatCol (the project's existing district-ground-color material) wires its
	// "Base Color" vector parameter directly to BaseColor, so it is genuinely tintable per-instance.
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FlashMaterialFinder(
		TEXT("/Game/LevelPrototyping/Materials/M_FlatCol"));
	if (FlashMaterialFinder.Succeeded())
	{
		CursorFeedbackFlashMaterial = FlashMaterialFinder.Object;
	}
}

void AStrategyPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// only spawn touch controls on local player controllers
	if (IsLocalPlayerController() && ShouldUseTouchControls())
	{
		// spawn the mobile controls widget
		MobileControlsWidget = CreateWidget<UStrategyTouchControls>(this, MobileControlsWidgetClass);

		if (MobileControlsWidget)
		{
			// add the controls to the player screen
			MobileControlsWidget->AddToPlayerScreen(0);

			// set the PC pointer on the mobile controls widget
			MobileControlsWidget->SetPlayerController(this);

		} else {

			UE_LOG(Logsentinal, Error, TEXT("Could not spawn mobile controls widget."));

		}

	}

}

void AStrategyPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// only set up input on local player controllers
	if (IsLocalPlayerController())
	{
		// add the input mapping context
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			// choose the context based on the input mode
			UInputMappingContext* ChosenContext = nullptr;

			if (ShouldUseTouchControls())
			{
				ChosenContext = TouchMappingContext;
			}
			else
			{
				ChosenContext = MouseMappingContext;
			}

			Subsystem->AddMappingContext(ChosenContext, 0);
		}

		// bind the input mappings
		if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
		{
			// Camera
			EnhancedInputComponent->BindAction(MoveCameraAction, ETriggerEvent::Triggered, this, &AStrategyPlayerController::MoveCamera);
			EnhancedInputComponent->BindAction(ZoomCameraAction, ETriggerEvent::Triggered, this, &AStrategyPlayerController::ZoomCamera);
			EnhancedInputComponent->BindAction(ResetCameraAction, ETriggerEvent::Triggered, this, &AStrategyPlayerController::ResetCamera);

			// Mouse Interaction
			EnhancedInputComponent->BindAction(SelectHoldAction, ETriggerEvent::Started, this, &AStrategyPlayerController::SelectHoldStarted);
			EnhancedInputComponent->BindAction(SelectHoldAction, ETriggerEvent::Triggered, this, &AStrategyPlayerController::SelectHoldTriggered);
			EnhancedInputComponent->BindAction(SelectHoldAction, ETriggerEvent::Completed, this, &AStrategyPlayerController::SelectHoldCompleted);
			EnhancedInputComponent->BindAction(SelectHoldAction, ETriggerEvent::Canceled, this, &AStrategyPlayerController::SelectHoldCompleted);

			EnhancedInputComponent->BindAction(SelectClickAction, ETriggerEvent::Completed, this, &AStrategyPlayerController::SelectClick);

			EnhancedInputComponent->BindAction(SelectClickAdditiveAction, ETriggerEvent::Completed, this, &AStrategyPlayerController::SelectClickAdditive);

			EnhancedInputComponent->BindAction(SelectAllDoubleClickAction, ETriggerEvent::Completed, this, &AStrategyPlayerController::SelectAllDoubleClick);

			EnhancedInputComponent->BindAction(InteractHoldAction, ETriggerEvent::Started, this, &AStrategyPlayerController::InteractHoldStarted);
			EnhancedInputComponent->BindAction(InteractHoldAction, ETriggerEvent::Triggered, this, &AStrategyPlayerController::InteractHoldTriggered);

			EnhancedInputComponent->BindAction(InteractClickAction, ETriggerEvent::Completed, this, &AStrategyPlayerController::InteractClick);

			// Touch Interaction
			EnhancedInputComponent->BindAction(TouchPrimaryHoldAction, ETriggerEvent::Started, this, &AStrategyPlayerController::TouchPrimaryHoldStarted);
			EnhancedInputComponent->BindAction(TouchPrimaryHoldAction, ETriggerEvent::Triggered, this, &AStrategyPlayerController::TouchPrimaryHoldTriggered);
			EnhancedInputComponent->BindAction(TouchPrimaryHoldAction, ETriggerEvent::Completed, this, &AStrategyPlayerController::TouchPrimaryHoldCompleted);

			EnhancedInputComponent->BindAction(TouchSecondaryAction, ETriggerEvent::Triggered, this, &AStrategyPlayerController::TouchSecondaryTriggered);
			EnhancedInputComponent->BindAction(TouchSecondaryAction, ETriggerEvent::Completed, this, &AStrategyPlayerController::TouchSecondaryCompleted);
			EnhancedInputComponent->BindAction(TouchSecondaryAction, ETriggerEvent::Canceled, this, &AStrategyPlayerController::TouchSecondaryCompleted);

		}
	}
}

void AStrategyPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// ensure we have the right pawn type
	ControlledCameraPawn = Cast<AStrategyPawn>(InPawn);
	check(ControlledCameraPawn);

	// set the zoom level from the pawn's camera
	DefaultZoom = CameraZoom = ControlledCameraPawn->GetCamera()->OrthoWidth;

	// cast the HUD pointer
	StrategyHUD = Cast<AStrategyHUD>(GetHUD());

	// if we have a touch controls widget, sync the camera zoom
	if (MobileControlsWidget)
	{
		MobileControlsWidget->BP_SetZoomPercentage(GetDefaultZoomPercentage());
	}
}

void AStrategyPlayerController::DragSelectUnits(const TArray<TScriptInterface<ISntSelectable>>& Selectables)
{
	if (Selectables.Num() > 0)
	{
		DoDeselectAllUnitsCommand();
		for (const TScriptInterface<ISntSelectable>& CurrentSelectable : Selectables)
		{
			ApplySelection(SelectedObjects, CurrentSelectable, true);
		}
	}
	else
	{
		if (SelectedObjects.Num() > 0)
		{
			DoDeselectAllUnitsCommand();
		}
	}
}

const TArray<TScriptInterface<ISntSelectable>>& AStrategyPlayerController::GetSelectedUnits() const
{
	return SelectedObjects;
}

float AStrategyPlayerController::GetDefaultZoomPercentage() const
{
	float ZoomPct = (DefaultZoom - MinZoomLevel) / (MaxZoomLevel - MinZoomLevel);
	return FMath::Clamp(ZoomPct, 0.0f, 1.0f);
}

bool AStrategyPlayerController::ShouldUseTouchControls() const
{
	// are we on a mobile platform? Should we force touch?
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}

void AStrategyPlayerController::MoveCamera(const FInputActionValue& Value)
{
	FVector2D InputVector = Value.Get<FVector2D>();

	// get the forward input component vector
	FRotator ForwardRot = GetControlRotation();
	ForwardRot.Pitch = 0.0f;

	// get the right input component vector
	FRotator RightRot = GetControlRotation();
	RightRot.Pitch = 0.0f;
	RightRot.Roll = 0.0f;

	// add the forward input
	if (ControlledCameraPawn)
	{
		ControlledCameraPawn->AddMovementInput(ForwardRot.RotateVector(FVector::ForwardVector), InputVector.X + InputVector.Y);

		// add the right input
		ControlledCameraPawn->AddMovementInput(RightRot.RotateVector(FVector::RightVector), InputVector.X - InputVector.Y);
	}
}

void AStrategyPlayerController::ZoomCamera(const FInputActionValue& Value)
{
	DoCameraModifyZoomCommand(Value.Get<float>() * ZoomScaling);
}

void AStrategyPlayerController::ResetCamera(const FInputActionValue& Value)
{
	DoCameraResetZoomCommand();
}

void AStrategyPlayerController::SelectHoldStarted(const FInputActionValue& Value)
{
	// save the box selection start position
	StartingBoxSelectionPosition = GetMouseLocationForPlayer();

}

void AStrategyPlayerController::SelectHoldTriggered(const FInputActionValue& Value)
{
	// get the current mouse position
	FVector2D SelectionPosition = GetMouseLocationForPlayer();

	// calculate the size of the selection box
	FVector2D SelectionSize = SelectionPosition - StartingBoxSelectionPosition;

	// update the selection box on the HUD
	if (StrategyHUD)
	{
		StrategyHUD->DragSelectUpdate(StartingBoxSelectionPosition, SelectionSize, SelectionPosition, true);
	}	
}

void AStrategyPlayerController::SelectHoldCompleted(const FInputActionValue& Value)
{
	// reset the drag box on the HUD
	if (StrategyHUD)
	{
		StrategyHUD->DragSelectUpdate(FVector2D::ZeroVector, FVector2D::ZeroVector, FVector2D::ZeroVector, false);
	}
}

void AStrategyPlayerController::SelectClick(const FInputActionValue& Value)
{
	// get the cursor location
	FVector CursorLocation;
	AActor* HitActor = nullptr;

	if (GetLocationUnderCursor(CursorLocation, HitActor))
	{
		// select at the cursor
		const bool bSelected = DoSelectCommand(CursorLocation, false, HitActor);

		// One-shot cursor feedback FX: success on a valid select, failure on an invalid
		// ground/non-selectable click. Fire-and-forget presentation only - runs AFTER
		// DoSelectCommand and never changes its result or the selection set.
		SpawnCursorSelectFeedback(CursorLocation, bSelected);
	}
	else
	{
		// No blocking surface under the cursor -> no world location to anchor FX; just deselect.
		ApplySelection(SelectedObjects, TScriptInterface<ISntSelectable>(), false);
	}
}

void AStrategyPlayerController::SelectClickAdditive(const FInputActionValue& Value)
{
	// get the cursor location
	FVector CursorLocation;
	AActor* HitActor = nullptr;

	if (GetLocationUnderCursor(CursorLocation, HitActor))
	{
		// additive select at the cursor
		DoSelectCommand(CursorLocation, true, HitActor);
	}
}

void AStrategyPlayerController::SelectAllDoubleClick(const FInputActionValue& Value)
{
	DoSelectAllUnitsOnScreenCommand();
}

void AStrategyPlayerController::InteractHoldStarted(const FInputActionValue& Value)
{

	// save the starting interaction position
	StartingDragScrollPosition = GetMouseLocationForPlayer();
}

void AStrategyPlayerController::InteractHoldTriggered(const FInputActionValue& Value)
{
	// do a drag scroll 
	DoCameraDragScrollCommand(GetMouseLocationForPlayer());
}

void AStrategyPlayerController::InteractClick(const FInputActionValue& Value)
{
	// get the cursor location
	FVector CursorLocation;

	// do we have a valid interaction location under the cursor?
	if (GetLocationUnderCursor(CursorLocation))
	{
		// move the selected units to the target location
		DoMoveUnitsCommand(CursorLocation);
	}
}

void AStrategyPlayerController::TouchPrimaryHoldStarted(const FInputActionValue& Value)
{
	// save the camera drag screen coords
	StartingDragScrollPosition = Value.Get<FVector2D>();

	
}

void AStrategyPlayerController::TouchPrimaryHoldTriggered(const FInputActionInstance& Instance)
{
	FVector2D InputVector = Instance.GetValue().Get<FVector2D>();

	// update the box select start position
	StartingBoxSelectionPosition = InputVector;

	if (Instance.GetElapsedTime() > TouchDragScrollHoldTime)
	{
		DoCameraDragScrollCommand(InputVector);

		// save the game time
		LastTouchDragScrollTime = GetWorld()->GetTimeSeconds();
	}
}

void AStrategyPlayerController::TouchPrimaryHoldCompleted(const FInputActionValue& Value)
{
	// ensure we don't trigger a tap input right after we finish a drag scroll
	if (GetWorld()->GetTimeSeconds() - LastTouchDragScrollTime > 0.1f)
	{
		// get the touch location in world space
		FVector TouchLocation = ProjectTouchPointToWorldSpace();

		// try to do a select command
		if (!DoSelectCommand(TouchLocation, true))
		{
			// if nothing was selected, do a move units command instead
			DoMoveUnitsCommand(TouchLocation);
		}
	}
}

void AStrategyPlayerController::TouchSecondaryTriggered(const FInputActionValue& Value)
{
	// get the touch 2 screen coords
	FVector2D SelectionPosition = Value.Get<FVector2D>();

	// calculate the size of the selection box
	FVector2D SelectionSize = SelectionPosition - StartingBoxSelectionPosition;

	// update the selection box on the HUD
	if (StrategyHUD)
	{
		StrategyHUD->DragSelectUpdate(StartingBoxSelectionPosition, SelectionSize, SelectionPosition, true);
	}
		
}

void AStrategyPlayerController::TouchSecondaryCompleted(const FInputActionValue& Value)
{
	if (StrategyHUD)
	{
		// hide the selection box
		StrategyHUD->DragSelectUpdate(FVector2D::ZeroVector, FVector2D::ZeroVector, FVector2D::ZeroVector, false);
	}
}

void AStrategyPlayerController::ApplySelection(
	TArray<TScriptInterface<ISntSelectable>>& SelectionSet,
	const TScriptInterface<ISntSelectable>& Picked,
	bool bAdditiveSelection)
{
	if (!bAdditiveSelection)
	{
		for (const TScriptInterface<ISntSelectable>& Entry : SelectionSet)
		{
			if (IsUsableSelectable(Entry))
			{
				Entry->OnSntDeselected();
			}
		}
		SelectionSet.Empty();
	}

	if (!IsUsableSelectable(Picked))
	{
		return;
	}

	const int32 ExistingIndex = FindSelectionIndex(SelectionSet, Picked);
	if (ExistingIndex != INDEX_NONE)
	{
		if (IsUsableSelectable(SelectionSet[ExistingIndex]))
		{
			SelectionSet[ExistingIndex]->OnSntDeselected();
		}
		SelectionSet.RemoveAt(ExistingIndex);
		return;
	}

	SelectionSet.Add(Picked);
	Picked->OnSntSelected();
}

bool AStrategyPlayerController::DoSelectCommand(
	const FVector& SelectLocation,
	bool bAdditiveSelection,
	AActor* HitActor)
{
	// Static city actors can be selected directly from the cursor visibility
	// trace, while existing Pawn/Character units still come from the ECC_Pawn
	// overlap below. Both paths only mutate local presentation feedback state;
	// persistent simulation records remain authoritative.
	TScriptInterface<ISntSelectable> HitSelectable = MakeSelectableInterface(HitActor);
	if (IsUsableSelectable(HitSelectable))
	{
		ApplySelection(SelectedObjects, HitSelectable, bAdditiveSelection);
		return true;
	}

	// do an overlap test at the cursor location
	TArray<FOverlapResult> OutOverlaps;

	FCollisionShape CollisionSphere;
	CollisionSphere.SetSphere(SelectionRadius);

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	FCollisionQueryParams QueryParams;

	if (GetWorld()->OverlapMultiByObjectType(OutOverlaps, SelectLocation, FQuat::Identity, ObjectParams, CollisionSphere, QueryParams))
	{
		// find the first selectable we've overlapped
		for (const FOverlapResult& CurrentOverlap : OutOverlaps)
		{
			TScriptInterface<ISntSelectable> OverlappedSelectable = MakeSelectableInterface(CurrentOverlap.GetActor());
			if (IsUsableSelectable(OverlappedSelectable))
			{
				ApplySelection(SelectedObjects, OverlappedSelectable, bAdditiveSelection);
				return true;
			}
		}
	}

	if (!bAdditiveSelection)
	{
		ApplySelection(SelectedObjects, TScriptInterface<ISntSelectable>(), false);
	}
	return false;
}

const UNiagaraSystem* AStrategyPlayerController::GetCursorSelectSuccessFX() const
{
	return CursorSelectSuccessFX;
}

const UNiagaraSystem* AStrategyPlayerController::GetCursorSelectFailureFX() const
{
	return CursorSelectFailureFX;
}

const UStaticMesh* AStrategyPlayerController::GetCursorFeedbackFlashMesh() const
{
	return CursorFeedbackFlashMesh;
}

const UMaterialInterface* AStrategyPlayerController::GetCursorFeedbackFlashMaterial() const
{
	return CursorFeedbackFlashMaterial;
}

UNiagaraSystem* AStrategyPlayerController::ChooseCursorFX(bool bPositive, UNiagaraSystem* SuccessFX, UNiagaraSystem* FailureFX)
{
	// Pure, world-free routing. Null-safe by construction: returns whichever pointer was passed
	// (possibly null), so a missing/BP-nulled FX simply yields a no-op spawn downstream.
	return bPositive ? SuccessFX : FailureFX;
}

FLinearColor AStrategyPlayerController::ChooseCursorFlashColor(bool bPositive)
{
	return bPositive ? CursorFeedbackSuccessColor : CursorFeedbackFailureColor;
}

FTransform AStrategyPlayerController::MakeCursorFeedbackSpawnTransform(const FVector& Location)
{
	const FVector LiftedLocation = Location + FVector::UpVector * CursorFeedbackZLiftCm;
	return FTransform(FQuat::Identity, LiftedLocation, FVector(CursorFeedbackWorldScale));
}

void AStrategyPlayerController::SpawnCursorSelectFeedback(const FVector& Location, bool bSelected)
{
	UWorld* World = GetWorld();
	UNiagaraSystem* FX = ChooseCursorFX(bSelected, CursorSelectSuccessFX, CursorSelectFailureFX);
	if (World == nullptr)
	{
		return;
	}
	const FTransform SpawnTransform = MakeCursorFeedbackSpawnTransform(Location);
	if (FX != nullptr)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			this, FX, SpawnTransform.GetLocation(), SpawnTransform.GetRotation().Rotator(), SpawnTransform.GetScale3D(),
			true, true, ENCPoolMethod::None, true);
	}
	UStaticMesh* FlashMesh = CursorFeedbackFlashMesh;
	if (FlashMesh == nullptr)
	{
		return;
	}
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.ObjectFlags |= RF_Transient;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AStaticMeshActor* FlashActor = World->SpawnActor<AStaticMeshActor>(
		AStaticMeshActor::StaticClass(), SpawnTransform.GetLocation(), SpawnTransform.Rotator(), SpawnParameters);
	if (FlashActor == nullptr)
	{
		return;
	}
	// Set the lifespan immediately once the actor exists, so it always self-destructs even if a
	// later step below (component lookup, material) hits an unexpected null and returns early.
	FlashActor->SetLifeSpan(CursorFeedbackFlashLifetimeSeconds);
	UStaticMeshComponent* Flash = FlashActor->GetStaticMeshComponent();
	if (Flash == nullptr)
	{
		return;
	}
	UMaterialInstanceDynamic* FlashMaterial = CursorFeedbackFlashMaterial != nullptr
		? UMaterialInstanceDynamic::Create(CursorFeedbackFlashMaterial, this) : nullptr;
	Flash->SetMobility(EComponentMobility::Movable);
	Flash->SetStaticMesh(FlashMesh);
	Flash->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Flash->SetGenerateOverlapEvents(false);
	Flash->SetCanEverAffectNavigation(false);
	Flash->SetCastShadow(false);
	Flash->SetTranslucentSortPriority(100);
	if (FlashMaterial != nullptr)
	{
		FlashMaterial->SetVectorParameterValue(CursorFeedbackColorParameter, ChooseCursorFlashColor(bSelected));
		Flash->SetMaterial(0, FlashMaterial);
	}
	FlashActor->SetActorScale3D(SpawnTransform.GetScale3D());
	FlashActor->SetActorEnableCollision(false);
}

#if WITH_EDITOR
void AStrategyPlayerController::SntDebugCursorSelectFX(bool bSuccess)
{
	// Dev-only deterministic capture hook: resolve a world location under the cursor (falling
	// back to the pawn, then the camera) and fire the REAL spawn path so the transient one-shot
	// FX can be screenshotted on demand. Presentation only; gates no game logic.
	FVector Location;
	if (!GetLocationUnderCursor(Location))
	{
		if (const APawn* ControlledPawn = GetPawn())
		{
			Location = ControlledPawn->GetActorLocation();
		}
		else if (PlayerCameraManager != nullptr)
		{
			Location = PlayerCameraManager->GetCameraLocation();
		}
		else
		{
			Location = FVector::ZeroVector;
		}
	}

	SpawnCursorSelectFeedback(Location, bSuccess);
}
#endif // WITH_EDITOR

void AStrategyPlayerController::DoSelectAllUnitsOnScreenCommand()
{
	TArray<AActor*> SelectableActors;
	UGameplayStatics::GetAllActorsWithInterface(this, USntSelectable::StaticClass(), SelectableActors);

	for (AActor* CurrentActor : SelectableActors)
	{
		if (IsValid(CurrentActor) && CurrentActor->WasRecentlyRendered(0.2f))
		{
			TScriptInterface<ISntSelectable> Selectable = MakeSelectableInterface(CurrentActor);
			if (IsUsableSelectable(Selectable) && FindSelectionIndex(SelectedObjects, Selectable) == INDEX_NONE)
			{
				ApplySelection(SelectedObjects, Selectable, true);
			}
		}
	}
}

void AStrategyPlayerController::DoDeselectAllUnitsCommand()
{
	ApplySelection(SelectedObjects, TScriptInterface<ISntSelectable>(), false);
}

void AStrategyPlayerController::DoToggleSelectAllUnitsCommand()
{
	if (SelectedObjects.Num() > 0)
	{
		DoDeselectAllUnitsCommand();
	}
	else
	{
		DoSelectAllUnitsOnScreenCommand();
	}
}

FVector AStrategyPlayerController::ComputeDragScrollWorldOffset(
	const FVector2D& StartPos,
	const FVector2D& CurrentPos,
	float YawDegrees,
	float InDragMultiplier)
{
	// on-screen movement delta, rotated into world space by the camera yaw and scaled by the drag multiplier
	const FVector2D MoveDelta = StartPos - CurrentPos;
	const FVector RotatedDelta = FRotator(0.0f, YawDegrees, 0.0f).RotateVector(FVector(MoveDelta.X, MoveDelta.Y, 0.0f));
	return RotatedDelta * InDragMultiplier;
}

float AStrategyPlayerController::GetDragScrollYawDegrees() const
{
	// Base Strategy variant keeps the fixed isometric angle; the city controller overrides this to
	// follow the live camera yaw so drag-scroll stays correct after the camera is rotated.
	return -45.0f;
}

void AStrategyPlayerController::DoCameraDragScrollCommand(const FVector2D& CurrentCursorPosition)
{
	const FVector RotatedDelta = ComputeDragScrollWorldOffset(
		StartingDragScrollPosition,
		CurrentCursorPosition,
		GetDragScrollYawDegrees(),
		DragMultiplier);

	// apply the offset to the camera pawn
	if (ControlledCameraPawn)
	{
		ControlledCameraPawn->AddActorWorldOffset(RotatedDelta);
	}
}

void AStrategyPlayerController::DoMoveUnitsCommand(const FVector& GoalLocation)
{
	const TArray<AStrategyUnit*> SelectedUnits = GatherSelectedUnits(SelectedObjects);
	if (SelectedUnits.Num() > 0)
	{
		// find the closest unit to the goal
		AStrategyUnit* ClosestUnit = GetClosestSelectedUnitToLocation(GoalLocation);

		// tell each unit to move to the location
		for (AStrategyUnit* CurrentUnit : SelectedUnits)
		{
			if (IsValid(CurrentUnit))
			{
				CurrentUnit->MoveToLocation(GoalLocation, CurrentUnit == ClosestUnit, SelectedUnits);
			}
		}

		// show positive cursor feedback
		BP_CursorFeedback(GoalLocation, true);

	}
	else
	{
		// no units selected, so just show negative cursor feedback
		BP_CursorFeedback(GoalLocation, false);
	}
}

void AStrategyPlayerController::DoCameraModifyZoomCommand(float ZoomDelta)
{
	// add the delta
	CameraZoom += ZoomDelta;

	// clamp between min and max
	CameraZoom = FMath::Clamp(CameraZoom, MinZoomLevel, MaxZoomLevel);

	// set the zoom on the camera pawn
	if (ControlledCameraPawn)
	{
		ControlledCameraPawn->SetZoomModifier(CameraZoom);
	}
}

void AStrategyPlayerController::DoCameraResetZoomCommand()
{
	// reset to default zoom
	CameraZoom = DefaultZoom;

	// set the zoom on the camera pawn
	if (ControlledCameraPawn)
	{
		ControlledCameraPawn->SetZoomModifier(CameraZoom);
	}
}

void AStrategyPlayerController::DoCameraSetZoomPercentageCommand(float Percentage)
{
	// lerp between min and max zoom
	CameraZoom = FMath::Lerp(MinZoomLevel, MaxZoomLevel, FMath::Clamp(Percentage, 0.0f, 1.0f));

	// set the zoom on the camera pawn
	if (ControlledCameraPawn)
	{
		ControlledCameraPawn->SetZoomModifier(CameraZoom);
	}
}

AStrategyUnit* AStrategyPlayerController::GetClosestSelectedUnitToLocation(FVector TargetLocation)
{
	// closest unit and distance
	AStrategyUnit* OutUnit = nullptr;
	float Closest = 0.0f;
	const TArray<AStrategyUnit*> SelectedUnits = GatherSelectedUnits(SelectedObjects);

	// process each unit on the list
	for (AStrategyUnit* CurrentUnit : SelectedUnits)
	{
		if (IsValid(CurrentUnit))
		{
			// have we selected a unit already?
			if (OutUnit != nullptr)
			{
				// calculate the squared distance to the target location
				float Dist = FVector::DistSquared2D(TargetLocation, CurrentUnit->GetActorLocation());

				// is this unit closer?
				if (Dist < Closest)
				{
					// update the closest unit and distance
					OutUnit = CurrentUnit;
					Closest = Dist;
				}

			}
			else
			{

				// no previously selected unit, so use this one
				OutUnit = CurrentUnit;

				// initialize the closest distance
				Closest = FVector::DistSquared2D(TargetLocation, CurrentUnit->GetActorLocation());
			}
		}
		
	}

	// return the selected unit
	return OutUnit;
}

FVector2D AStrategyPlayerController::GetMouseLocationForPlayer()
{
	// attempt to get the mouse position from this PC
	float MouseX, MouseY;

	if (GetMousePosition(MouseX, MouseY))
	{
		return FVector2D(MouseX, MouseY);
	}

	// return an invalid vector
	return FVector2D::ZeroVector;
}

bool AStrategyPlayerController::GetLocationUnderCursor(FVector& Location)
{
	AActor* HitActor = nullptr;
	return GetLocationUnderCursor(Location, HitActor);
}

bool AStrategyPlayerController::GetLocationUnderCursor(FVector& Location, AActor*& HitActor)
{
	// trace the visibility channel at the cursor location
	FHitResult OutHit;
	HitActor = nullptr;

	GetHitResultUnderCursorByChannel(SelectionTraceChannel, false, OutHit);

	// if there was a blocking hit, return the hit location
	if (OutHit.bBlockingHit)
	{
		Location = OutHit.Location;
		HitActor = OutHit.GetActor();
		return true;
	}

	return OutHit.bBlockingHit;
}

bool AStrategyPlayerController::GetLocationUnderFinger(FVector& Location)
{
	// trace the visibility channel at Touch 1 location
	FHitResult OutHit;

	GetHitResultUnderFingerByChannel(ETouchIndex::Touch1, SelectionTraceChannel, false, OutHit);

	// if there was a blocking hit, return the hit location
	if (OutHit.bBlockingHit)
	{
		Location = OutHit.Location;
		return true;
	}

	return OutHit.bBlockingHit;
}

FVector AStrategyPlayerController::ProjectTouchPointToWorldSpace()
{
	// get the touch coordinates for the first finger
	float TouchX, TouchY = 0.0f;
	bool bPressed = false;

	GetInputTouchState(ETouchIndex::Touch1, TouchX, TouchY, bPressed);

	FVector WorldLocation = FVector::ZeroVector;
	FVector WorldDirection = FVector::ZeroVector;

	// deproject the coords into world space
	if (DeprojectScreenPositionToWorld(TouchX, TouchY, WorldLocation, WorldDirection))
	{
		// run a line trace down the camera
		FHitResult OutHit;

		GetWorld()->LineTraceSingleByChannel(OutHit, WorldLocation, WorldLocation + WorldDirection * 10000.0f, ECC_Visibility);

		// if we hit something, return the impact point
		if (OutHit.bBlockingHit)
		{
			return OutHit.ImpactPoint;
		}
		

		// intersect with a horizontal plane and return the resulting point
		const FPlane IntersectPlane(FVector::ZeroVector, FVector::UpVector);
		return FMath::LinePlaneIntersection(WorldLocation, WorldLocation + (WorldDirection * 100000.0f), IntersectPlane);
	}

	// failed to deproject, return a zero vector
	return FVector::ZeroVector;
}
