// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntBuilding.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "World/SntWorldBindingComponent.h"

namespace
{
constexpr float SntUnit = 100.0f; // 1 greybox unit = 100 cm

// Configure one cube piece. The kit cube has a min-corner pivot, so offset by
// half the footprint to centre it under the actor origin (matching place() in
// tools/build_city.py).
void ConfigureCube(UStaticMeshComponent* Piece, UStaticMesh* Mesh, UMaterialInterface* Mat,
	float EdgeX, float EdgeY, float ScaleZ, float ZBaseCm, bool bCollides)
{
	if (Piece == nullptr)
	{
		return;
	}
	Piece->SetStaticMesh(Mesh);
	Piece->SetMaterial(0, Mat);
	Piece->SetRelativeScale3D(FVector(EdgeX, EdgeY, ScaleZ));
	Piece->SetRelativeLocation(FVector(-0.5f * EdgeX * SntUnit, -0.5f * EdgeY * SntUnit, ZBaseCm));
	Piece->SetVisibility(true);
	Piece->SetCollisionEnabled(bCollides ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
}

// Configure the cylinder feature (centre-bottom pivot).
void ConfigureCylinder(UStaticMeshComponent* Piece, UStaticMesh* Mesh, UMaterialInterface* Mat,
	float Radius, float ScaleZ, const FVector& LocationCm)
{
	if (Piece == nullptr)
	{
		return;
	}
	Piece->SetStaticMesh(Mesh);
	Piece->SetMaterial(0, Mat);
	Piece->SetRelativeScale3D(FVector(Radius, Radius, ScaleZ));
	Piece->SetRelativeLocation(LocationCm);
	Piece->SetVisibility(true);
	Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void HidePiece(UStaticMeshComponent* Piece)
{
	if (Piece != nullptr)
	{
		Piece->SetVisibility(false);
		Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}
} // namespace

ASntBuilding::ASntBuilding()
{
	// Re-root onto an unscaled pivot so each generated piece keeps a clean,
	// independent transform (the inherited MeshComponent is scaled per-podium).
	PivotRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Pivot"));
	SetRootComponent(PivotRoot);
	if (MeshComponent != nullptr)
	{
		MeshComponent->SetupAttachment(PivotRoot);
	}

	TowerComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Tower"));
	TowerComponent->SetupAttachment(PivotRoot);
	SetbackComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Setback"));
	SetbackComponent->SetupAttachment(PivotRoot);
	CapComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cap"));
	CapComponent->SetupAttachment(PivotRoot);
	FeatureComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Feature"));
	FeatureComponent->SetupAttachment(PivotRoot);

	WorldBindingComponent = CreateDefaultSubobject<USntWorldBindingComponent>(TEXT("WorldBinding"));

	// Buildings are static representations selected by the cursor visibility
	// trace path, not by the controller's legacy ECC_Pawn overlap. The collision
	// pieces are the solid masses (podium/tower/setback); cap/feature are visual.
	for (UStaticMeshComponent* Piece : {ToRawPtr(MeshComponent), ToRawPtr(TowerComponent), ToRawPtr(SetbackComponent)})
	{
		if (Piece != nullptr)
		{
			Piece->SetCollisionObjectType(ECC_WorldStatic);
			Piece->SetCollisionResponseToAllChannels(ECR_Block);
			Piece->SetGenerateOverlapEvents(false);
		}
	}

	// Resolve the greybox kit once. Hard-reference the prototype meshes + district
	// facade material instances so the editor look is present without a stream-in.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Game/LevelPrototyping/Meshes/SM_Cube.SM_Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Game/LevelPrototyping/Meshes/SM_Cylinder.SM_Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> RoofFinder(TEXT("/Game/Sentinal/CityKit/Materials/MI_Snt_Roof.MI_Snt_Roof"));
	CubeMesh = CubeFinder.Object;
	CylinderMesh = CylinderFinder.Object;
	RoofMaterial = RoofFinder.Object;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FacadeDowntown(TEXT("/Game/Sentinal/CityKit/Materials/MI_Snt_Facade_Downtown.MI_Snt_Facade_Downtown"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FacadeCivic(TEXT("/Game/Sentinal/CityKit/Materials/MI_Snt_Facade_Civic.MI_Snt_Facade_Civic"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FacadeCommercial(TEXT("/Game/Sentinal/CityKit/Materials/MI_Snt_Facade_Commercial.MI_Snt_Facade_Commercial"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FacadeResidential(TEXT("/Game/Sentinal/CityKit/Materials/MI_Snt_Facade_Residential.MI_Snt_Facade_Residential"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FacadeIndustrial(TEXT("/Game/Sentinal/CityKit/Materials/MI_Snt_Facade_Industrial.MI_Snt_Facade_Industrial"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FacadeSlum(TEXT("/Game/Sentinal/CityKit/Materials/MI_Snt_Facade_Slum.MI_Snt_Facade_Slum"));

	// Indexed by ESntDistrict order: Downtown, Civic, Commercial, Residential, Industrial, Slum.
	FacadeMaterials = {FacadeDowntown.Object, FacadeCivic.Object, FacadeCommercial.Object,
		FacadeResidential.Object, FacadeIndustrial.Object, FacadeSlum.Object};

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Glass(TEXT("/Game/Sentinal/CityKit/Materials/MI_Snt_GlassTower.MI_Snt_GlassTower"));
	GlassMaterial = Glass.Object;
}

void ASntBuilding::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (USntWorldBindingComponent* Binding = GetWorldBindingComponent())
	{
		Binding->SetBuildingDistrict(District);
	}
	RebuildVisual();
}

#if WITH_EDITOR
void ASntBuilding::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	RebuildVisual();
}
#endif

float ASntBuilding::Hash01(int32 A, int32 B)
{
	// Mirrors tools/build_city.py hsh() so the C++ silhouette matches the recipe.
	const int64 Ha = static_cast<int64>(A) * 73856093;
	const int64 Hb = static_cast<int64>(B) * 19349663;
	const int64 Hc = (static_cast<int64>(A) * 7 + static_cast<int64>(B) * 13) * 83492791;
	const int64 Mixed = (Ha ^ Hb ^ Hc) & 0xffff;
	return static_cast<float>(Mixed) / 65535.0f;
}

UMaterialInterface* ASntBuilding::FacadeFor(ESntDistrict In) const
{
	// H-1.4: every district uses the world-space tiled emissive window grid (M_Snt_Facade, via the
	// per-district MI_Snt_Facade_* MIC). Because the grid is WORLD-SPACE, taller/wider Downtown &
	// Commercial towers automatically gain more window rows/columns — closing the old flat-slab gap
	// where those towers fell back to MI_Snt_GlassTower (flat M_FlatCol, no windows). ZERO per-window
	// meshes — one shader on the scaled SM_Cube faces (rail). GlassMaterial stays loaded but no
	// longer drives facades (retire candidate for a later cleanup pass).
	const int32 Index = static_cast<int32>(In);
	return FacadeMaterials.IsValidIndex(Index) ? ToRawPtr(FacadeMaterials[Index]) : nullptr;
}

FLinearColor ASntBuilding::DistrictAccent(ESntDistrict In)
{
	// Six saturated, visually-distinct parapet accents (one per ESntDistrict) so districts read apart
	// from the top-down play camera. This C++ const table is the single source of truth, re-applied by
	// RebuildVisual on every spawn/regen, so it survives a build_city.py regen with no asset to author.
	static const FLinearColor Accents[] = {
		FLinearColor(0.05f, 0.55f, 0.70f), // Downtown    - cyan/teal
		FLinearColor(0.90f, 0.72f, 0.16f), // Civic       - gold
		FLinearColor(0.16f, 0.38f, 0.90f), // Commercial  - blue
		FLinearColor(0.22f, 0.66f, 0.28f), // Residential - green
		FLinearColor(0.90f, 0.42f, 0.10f), // Industrial  - orange
		FLinearColor(0.62f, 0.18f, 0.60f), // Slum        - magenta
	};
	const int32 Index = static_cast<int32>(In);
	return (Index >= 0 && Index < static_cast<int32>(UE_ARRAY_COUNT(Accents))) ? Accents[Index] : FLinearColor::White;
}

bool ASntBuilding::ShouldSecondSetback(ESntDistrict In, float HeightUnits, float SetbackHash)
{
	// Pure, deterministic massing decision (visual-only; never feeds a record/authority). Downtown
	// towers always taper; Commercial & Residential taper at height behind a Hash01 gate so the
	// skyline varies within and across districts. Civic/Industrial/Slum stay blocky (return false).
	switch (In)
	{
	case ESntDistrict::Downtown:    return HeightUnits > 16.0f;
	case ESntDistrict::Commercial:  return HeightUnits > 14.0f && SetbackHash > 0.45f;
	case ESntDistrict::Residential: return HeightUnits > 18.0f && SetbackHash > 0.65f;
	default:                        return false;
	}
}

void ASntBuilding::RebuildVisual()
{
	if (CubeMesh == nullptr || MeshComponent == nullptr)
	{
		return;
	}

	const float H = FMath::Max(1.0f, HeightUnits);
	const float Fp = FMath::Max(1.0f, FootprintUnits);
	UMaterialInterface* Body = FacadeFor(District);
	const float H1 = Hash01(ShapeSeed + 7, ShapeSeed * 3 + 1);
	const float H2 = Hash01(ShapeSeed + 14, ShapeSeed * 3 + 2);

	const float PodH = FMath::Max(2.0f, H * 0.18f);
	const float Tfp = Fp * (0.78f + 0.08f * H1);
	const float TwH = FMath::Max(2.0f, H * 0.82f);

	// Podium (inherited root mesh) + setback tower.
	ConfigureCube(MeshComponent, CubeMesh, Body, Fp, Fp, PodH, 0.0f, true);
	ConfigureCube(TowerComponent, CubeMesh, Body, Tfp, Tfp, TwH, PodH * SntUnit, true);

	float RoofZ = (PodH + TwH) * SntUnit;
	float CapEdge = Tfp;

	// Hash-gated second setback for a tapered skyline (H-1.4): Downtown always (tall), plus Commercial
	// & Residential at height behind a deterministic Hash01 gate, so silhouettes differ within and
	// across districts. Pure decision lives in ShouldSecondSetback (visual-only, unit-tested).
	const float HSet = Hash01(ShapeSeed + 21, ShapeSeed * 3 + 5);
	if (ShouldSecondSetback(District, H, HSet))
	{
		const float S2 = Tfp * 0.6f;
		const float S2H = FMath::Max(2.0f, H * 0.3f);
		ConfigureCube(SetbackComponent, CubeMesh, Body, S2, S2, S2H, RoofZ, true);
		RoofZ += S2H * SntUnit;
		CapEdge = S2;
	}
	else
	{
		HidePiece(SetbackComponent);
	}

	// Parapet cap for silhouette clarity from above.
	const float CapW = CapEdge * 1.06f;
	ConfigureCube(CapComponent, CubeMesh, RoofMaterial, CapW, CapW, 0.4f, RoofZ, false);

	// Tint the always-visible parapet with the district accent so districts read apart at the play
	// pitch (the district ground-plane color is occluded there). A per-piece MID overrides
	// M_FlatCol's "Base Color" (MI_Snt_Roof's master); set here from the C++ DistrictAccent table, so
	// it is regen-safe and authors no asset. Presentation only — ESntDistrict stays metadata.
	if (CapComponent != nullptr)
	{
		if (UMaterialInstanceDynamic* CapAccentMID = CapComponent->CreateDynamicMaterialInstance(0))
		{
			CapAccentMID->SetVectorParameterValue(TEXT("Base Color"), DistrictAccent(District));
		}
	}

	// District roof feature (antenna / smokestack / civic dome).
	if ((District == ESntDistrict::Downtown || District == ESntDistrict::Commercial) && H2 > 0.4f)
	{
		ConfigureCylinder(FeatureComponent, CylinderMesh, RoofMaterial,
			0.35f, FMath::Max(3.0f, H * 0.3f), FVector(0.0f, 0.0f, RoofZ));
	}
	else if (District == ESntDistrict::Industrial)
	{
		const float StackR = FMath::Max(1.0f, Fp * 0.16f);
		ConfigureCylinder(FeatureComponent, CylinderMesh, RoofMaterial,
			StackR, FMath::Max(4.0f, H * 0.5f), FVector(Fp * 18.0f, Fp * 10.0f, RoofZ));
	}
	else if (District == ESntDistrict::Civic && H2 > 0.5f)
	{
		ConfigureCylinder(FeatureComponent, CylinderMesh, FacadeFor(ESntDistrict::Civic),
			Tfp * 0.8f, Tfp * 0.45f, FVector(0.0f, 0.0f, RoofZ));
	}
	else
	{
		HidePiece(FeatureComponent);
	}
}

USntWorldBindingComponent* ASntBuilding::GetWorldBindingComponent() const
{
	return WorldBindingComponent;
}
