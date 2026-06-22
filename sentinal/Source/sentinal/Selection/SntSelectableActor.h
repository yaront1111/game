// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SntSelectable.h"
#include "SntSelectableActor.generated.h"

class UMaterialInterface;
class UStaticMeshComponent;

/**
 * Base presentation actor for selectable city-shell objects.
 *
 * This actor owns only visual feedback state. It deliberately has no entity id,
 * registry pointer, inventory, or persistent gameplay state. Feedback materials
 * are Blueprint-assigned presentation assets; this C++ base only swaps local
 * mesh material state in response to ISntSelectable callbacks.
 */
UCLASS(Abstract, Blueprintable)
class SENTINAL_API ASntSelectableActor : public AActor, public ISntSelectable
{
	GENERATED_BODY()

public:
	ASntSelectableActor();

	virtual void OnSntSelected() override;
	virtual void OnSntDeselected() override;
	virtual void OnSntHovered() override;
	virtual void OnSntUnhovered() override;

	/**
	 * Read-only presentation feedback state. Exposed for headless tests, the HUD,
	 * and read-only view-models so they can reflect the local selection/hover set
	 * without mutating it. This is presentation state only, never a record.
	 */
	bool IsSntSelected() const { return bSntSelected; }
	bool IsSntHovered() const { return bSntHovered; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MeshComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selection")
	TObjectPtr<UMaterialInterface> SelectionFeedbackMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selection")
	TObjectPtr<UMaterialInterface> HoverFeedbackMaterial;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Selection")
	bool bSntSelected = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Selection")
	bool bSntHovered = false;

	UFUNCTION(BlueprintImplementableEvent, Category = "Selection", meta = (DisplayName = "On Snt Selected"))
	void BP_OnSntSelected();

	UFUNCTION(BlueprintImplementableEvent, Category = "Selection", meta = (DisplayName = "On Snt Deselected"))
	void BP_OnSntDeselected();

	UFUNCTION(BlueprintImplementableEvent, Category = "Selection", meta = (DisplayName = "On Snt Hovered"))
	void BP_OnSntHovered();

	UFUNCTION(BlueprintImplementableEvent, Category = "Selection", meta = (DisplayName = "On Snt Unhovered"))
	void BP_OnSntUnhovered();

private:
	void CacheDefaultMaterial();
	void RefreshFeedbackMaterial();

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> CachedDefaultMaterial;

	bool bHasCachedDefaultMaterial = false;
};
