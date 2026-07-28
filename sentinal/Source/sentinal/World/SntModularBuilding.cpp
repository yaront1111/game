// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntModularBuilding.h"

#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "SntBuilding.h"
#include "UObject/ConstructorHelpers.h"
#include "World/SntWorldBindingComponent.h"

namespace
{
constexpr float SntModularUnit = 100.0f; // 1 unit = 100 cm
constexpr float BAY = 600.0f;     // 4 horizontal modules
constexpr float FH0 = 394.0f;     // ground storefront floor height
constexpr float UH = 290.0f;      // window floor height (Store_Upper_Wndws)
}

ASntModularBuilding::ASntModularBuilding()
{
	PivotRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Pivot"));
	SetRootComponent(PivotRoot);
	if (MeshComponent != nullptr)
	{
		MeshComponent->SetupAttachment(PivotRoot); // brick mass cube == selectable body
	}

	StoreHISM = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("StoreHISM"));
	StoreHISM->SetupAttachment(PivotRoot);
	UpperHISM = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("UpperHISM"));
	UpperHISM->SetupAttachment(PivotRoot);
	CorniceHISM = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("CorniceHISM"));
	CorniceHISM->SetupAttachment(PivotRoot);
	AwningHISM = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("AwningHISM"));
	AwningHISM->SetupAttachment(PivotRoot);
	ACHISM = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("ACHISM"));
	ACHISM->SetupAttachment(PivotRoot);

	WorldBindingComponent = CreateDefaultSubobject<USntWorldBindingComponent>(TEXT("WorldBinding"));

	// The mass cube carries collision so cursor traces select the whole building; the kit pieces
	// render as cheap, collision-free instances.
	if (MeshComponent != nullptr)
	{
		MeshComponent->SetCollisionObjectType(ECC_WorldStatic);
		MeshComponent->SetCollisionResponseToAllChannels(ECR_Block);
		MeshComponent->SetGenerateOverlapEvents(false);
	}
	for (UHierarchicalInstancedStaticMeshComponent* H : {ToRawPtr(StoreHISM), ToRawPtr(UpperHISM),
			ToRawPtr(CorniceHISM), ToRawPtr(AwningHISM), ToRawPtr(ACHISM)})
	{
		if (H != nullptr)
		{
			H->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			H->SetGenerateOverlapEvents(false);
		}
	}

	// Verified kit meshes (Store_Upper_Wndws windows are centre-pivot, full-bay, 290 cm tall).
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Game/LevelPrototyping/Meshes/SM_Cube.SM_Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> StoreFinder(TEXT("/Game/ModularBuildingSet/Meshes/Store_fronts/store_front_windows_intact_4x1_a.store_front_windows_intact_4x1_a"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> UpperFinder(TEXT("/Game/ModularBuildingSet/Meshes/Store_Upper_Wndws/windows_building_upper_4x1_a.windows_building_upper_4x1_a"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CorniceFinder(TEXT("/Game/ModularBuildingSet/Meshes/Upper_Roof_Trims/beam_upper_roof_trim_a_4x1.beam_upper_roof_trim_a_4x1"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> AwningFinder(TEXT("/Game/ModularBuildingSet/Meshes/Building_Deco/deco_store_awning_intact_4x1.deco_store_awning_intact_4x1"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ACFinder(TEXT("/Game/ModularBuildingSet/Meshes/Building_Deco/deco_windows_airconditioning.deco_windows_airconditioning"));
	CubeMesh = CubeFinder.Object;
	if (StoreHISM && StoreFinder.Object) { StoreHISM->SetStaticMesh(StoreFinder.Object); }
	if (UpperHISM && UpperFinder.Object) { UpperHISM->SetStaticMesh(UpperFinder.Object); }
	if (CorniceHISM && CorniceFinder.Object) { CorniceHISM->SetStaticMesh(CorniceFinder.Object); }
	if (AwningHISM && AwningFinder.Object) { AwningHISM->SetStaticMesh(AwningFinder.Object); }
	if (ACHISM && ACFinder.Object) { ACHISM->SetStaticMesh(ACFinder.Object); }

	// Brighter flat brick MICs for the mass (kit PBR brick masters are near-black at strategy distance).
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BrickRed(TEXT("/Game/Sentinal/CityKit/Materials/MI_Snt_KitBrick_Red.MI_Snt_KitBrick_Red"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BrickBeige(TEXT("/Game/Sentinal/CityKit/Materials/MI_Snt_KitBrick_Beige.MI_Snt_KitBrick_Beige"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BrickGrey(TEXT("/Game/Sentinal/CityKit/Materials/MI_Snt_KitBrick_Grey.MI_Snt_KitBrick_Grey"));
	BrickMaterials = {BrickRed.Object, BrickBeige.Object, BrickGrey.Object};

	// Flat base for the district roof-cornice accent (M_FlatCol exposes a "Base Color" param).
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FlatColFinder(TEXT("/Game/LevelPrototyping/Materials/M_FlatCol.M_FlatCol"));
	CorniceAccentBase = FlatColFinder.Object;
}

void ASntModularBuilding::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (USntWorldBindingComponent* Binding = GetWorldBindingComponent())
	{
		Binding->SetBuildingDistrict(District);
	}
	RebuildVisual();
}

#if WITH_EDITOR
void ASntModularBuilding::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	RebuildVisual();
}
#endif

float ASntModularBuilding::Hash01(int32 A, int32 B)
{
	const int64 Ha = static_cast<int64>(A) * 73856093;
	const int64 Hb = static_cast<int64>(B) * 19349663;
	const int64 Hc = (static_cast<int64>(A) * 7 + static_cast<int64>(B) * 13) * 83492791;
	return static_cast<float>((Ha ^ Hb ^ Hc) & 0xffff) / 65535.0f;
}

void ASntModularBuilding::AddPiece(UHierarchicalInstancedStaticMeshComponent* HISM, float LocalYaw, float X, float Y, float Z)
{
	if (HISM != nullptr)
	{
		HISM->AddInstance(FTransform(FRotator(0.0f, LocalYaw, 0.0f), FVector(X, Y, Z)));
	}
}

void ASntModularBuilding::RebuildVisual()
{
	if (CubeMesh == nullptr || MeshComponent == nullptr || UpperHISM == nullptr)
	{
		return;
	}

	const int32 NumBays = FMath::Clamp(Bays, 1, 10);
	const int32 NumFloors = FMath::Clamp(Floors, 1, 6);
	const int32 BuildDepth = FMath::Clamp(Depth, 1, 4);
	const float W = NumBays * BAY;
	const float D = BuildDepth * BAY;
	const float H = FH0 + NumFloors * UH;

	// Solid brick mass = volume + roof + collision body (faces are clad with windows below).
	MeshComponent->SetStaticMesh(CubeMesh);
	if (BrickMaterials.Num() > 0)
	{
		UMaterialInterface* Brick = BrickMaterials[FMath::Abs(ShapeSeed) % BrickMaterials.Num()];
		if (Brick != nullptr) { MeshComponent->SetMaterial(0, Brick); }
	}
	MeshComponent->SetRelativeScale3D(FVector(D / SntModularUnit, W / SntModularUnit, H / SntModularUnit));
	MeshComponent->SetRelativeLocation(FVector(-D / 2.0f, -W / 2.0f, 0.0f));

	for (UHierarchicalInstancedStaticMeshComponent* HISM : {ToRawPtr(StoreHISM), ToRawPtr(UpperHISM),
			ToRawPtr(CorniceHISM), ToRawPtr(AwningHISM), ToRawPtr(ACHISM)})
	{
		if (HISM != nullptr) { HISM->ClearInstances(); }
	}

	const float RoofZ = FH0 + NumFloors * UH;

	// Front (+X, yaw 0): storefront + awning at the street, windows above, cornice on top.
	for (int32 b = 0; b < NumBays; ++b)
	{
		const float bc = -W / 2.0f + (b + 0.5f) * BAY;
		if (bHasStorefront)
		{
			AddPiece(StoreHISM, 0.0f, D / 2.0f, bc, 0.0f);
			AddPiece(AwningHISM, 0.0f, D / 2.0f + 8.0f, bc, 250.0f);
		}
		for (int32 f = 0; f < NumFloors; ++f)
		{
			const float z = FH0 + f * UH;
			AddPiece(UpperHISM, 0.0f, D / 2.0f, bc, z);
			if (Hash01(ShapeSeed + b, f) > 0.62f)
			{
				AddPiece(ACHISM, 0.0f, D / 2.0f + 12.0f, bc - 150.0f, z + 55.0f);
			}
		}
		AddPiece(CorniceHISM, 0.0f, D / 2.0f, bc, RoofZ);
	}

	// Back (-X, yaw 180): windows above a plain brick ground + cornice.
	for (int32 b = 0; b < NumBays; ++b)
	{
		const float bc = -W / 2.0f + (b + 0.5f) * BAY;
		for (int32 f = 0; f < NumFloors; ++f)
		{
			AddPiece(UpperHISM, 180.0f, -D / 2.0f, bc, FH0 + f * UH);
		}
		AddPiece(CorniceHISM, 180.0f, -D / 2.0f, bc, RoofZ);
	}

	// Sides (±Y): windows along the depth + cornice. Front (+X) pieces face +X at yaw 0, so the
	// +Y side uses yaw 90 and the -Y side yaw -90.
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const float SideY = (Side == 0) ? (W / 2.0f) : (-W / 2.0f);
		const float SideYaw = (Side == 0) ? 90.0f : -90.0f;
		for (int32 dd = 0; dd < BuildDepth; ++dd)
		{
			const float dc = -D / 2.0f + (dd + 0.5f) * BAY;
			for (int32 f = 0; f < NumFloors; ++f)
			{
				AddPiece(UpperHISM, SideYaw, dc, SideY, FH0 + f * UH);
			}
			AddPiece(CorniceHISM, SideYaw, dc, SideY, RoofZ);
		}
	}

	// District identity: tint the always-visible roof cornice with the SHARED per-district accent
	// (the same C++ table ASntBuilding's Cap uses) so EVERY district — including the ~all-modular
	// Slum — reads apart at the play pitch, not just the minority greybox towers. A flat M_FlatCol
	// MID overrides the kit trim's "Base Color". Presentation only; the cornice HISM is NoCollision
	// so the navmesh is untouched; set in RebuildVisual so it survives a build_city.py regen.
	if (CorniceHISM != nullptr && CorniceAccentBase != nullptr)
	{
		if (UMaterialInstanceDynamic* CorniceMID = CorniceHISM->CreateDynamicMaterialInstance(0, CorniceAccentBase))
		{
			CorniceMID->SetVectorParameterValue(TEXT("Base Color"), ASntBuilding::DistrictAccent(District));
		}
	}
}
