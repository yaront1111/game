// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Simulation/SntBuildingTypes.h"
#include "SntDistrictSign.generated.h"

class UMaterialInterface;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * District signage / billboard placeholder — PURE representation.
 *
 * A C++-defined, NON-selectable, NON-record-backed actor (derives from AActor, not
 * ASntSelectableActor): a lit accent panel plus a UTextRenderComponent showing the
 * district name. The name is an FText sourced from the ST_CityHUD string table
 * (key District.<EnumName>), never a hardcoded UI literal (PRD 27.23). One sign is
 * placed per district to anchor district identity. It owns no simulation state,
 * holds no USntWorldBindingComponent, and is wired to no record (authority rail).
 *
 * The geometry is decorative (NoCollision + no navigation effect) so it cannot be
 * selected, corrupt the navmesh, or be picked by gameplay traces.
 */
UCLASS()
class SENTINAL_API ASntDistrictSign : public AActor
{
	GENERATED_BODY()

public:
	ASntDistrictSign();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Re-derive the sign's name text + accent color from the District property. */
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Sentinal|Sign")
	void RebuildSign();

	/** String-table key for a district display name: "District.<EnumName>". */
	static FName DistrictNameKey(ESntDistrict InDistrict);

	/**
	 * Player-facing district name resolved from ST_CityHUD (LOCTEXT fallback if the
	 * key is absent). World-free + static so headless tests can pin it to the table
	 * source string rather than a hardcoded literal.
	 */
	static FText ResolveDistrictName(ESntDistrict InDistrict);

	/** Per-district accent color (sign-owned table; echoes district identity). */
	static FLinearColor DistrictAccent(ESntDistrict InDistrict);

protected:
#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	/** District identity that drives the name + accent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sentinal|Sign")
	ESntDistrict District = ESntDistrict::Downtown;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sentinal|Sign")
	TObjectPtr<USceneComponent> PivotRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sentinal|Sign")
	TObjectPtr<UStaticMeshComponent> SignPanel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sentinal|Sign")
	TObjectPtr<UTextRenderComponent> NameText;

private:
	/** Best-effort emissive/accent tint param on the panel material (see .cpp). */
	UPROPERTY(EditAnywhere, Category = "Sentinal|Sign")
	FName PanelTintParameterName = TEXT("Color");

	UPROPERTY()
	TObjectPtr<UMaterialInterface> PanelMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PanelMID;
};
