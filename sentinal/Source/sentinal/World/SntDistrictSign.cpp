// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntDistrictSign.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Internationalization/StringTable.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "SntDistrictSign"

namespace
{
constexpr int32 PanelMaterialSlot = 0;

// Canonical ST_CityHUD string-table id (full object path; mirrors SntCityHUDWidget.cpp).
const FName GDistrictSignStringTableId(TEXT("/Game/Sentinal/UI/ST_CityHUD.ST_CityHUD"));

const TCHAR* DistrictEnumName(const ESntDistrict District)
{
	switch (District)
	{
	case ESntDistrict::Downtown:    return TEXT("Downtown");
	case ESntDistrict::Civic:       return TEXT("Civic");
	case ESntDistrict::Commercial:  return TEXT("Commercial");
	case ESntDistrict::Residential: return TEXT("Residential");
	case ESntDistrict::Industrial:  return TEXT("Industrial");
	case ESntDistrict::Slum:        return TEXT("Slum");
	default:                        return TEXT("Unknown");
	}
}

// Localizable compile-time fallback used only when the table key is absent.
FText DistrictFallbackText(const ESntDistrict District)
{
	switch (District)
	{
	case ESntDistrict::Downtown:    return LOCTEXT("District.Downtown", "Downtown");
	case ESntDistrict::Civic:       return LOCTEXT("District.Civic", "Civic Center");
	case ESntDistrict::Commercial:  return LOCTEXT("District.Commercial", "Commercial");
	case ESntDistrict::Residential: return LOCTEXT("District.Residential", "Residential");
	case ESntDistrict::Industrial:  return LOCTEXT("District.Industrial", "Industrial");
	case ESntDistrict::Slum:        return LOCTEXT("District.Slum", "Slums");
	default:                        return LOCTEXT("District.Unknown", "District");
	}
}

// Resolve a key from ST_CityHUD, LoadObject-ing the table on first miss (mirrors the
// proven SntCityHUDWidget resolver); falls back to the localizable literal.
FText ResolveDistrictSignTableText(const FName Key, const FText& Fallback)
{
	if (Key.IsNone())
	{
		return Fallback;
	}

	FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(GDistrictSignStringTableId);
	if (!Table.IsValid())
	{
		LoadObject<UStringTable>(nullptr, *GDistrictSignStringTableId.ToString());
		Table = FStringTableRegistry::Get().FindStringTable(GDistrictSignStringTableId);
	}

	FString SourceString;
	if (Table.IsValid() && Table->GetSourceString(Key.ToString(), SourceString))
	{
		return FText::FromStringTable(GDistrictSignStringTableId, Key.ToString());
	}
	return Fallback;
}
} // namespace

FName ASntDistrictSign::DistrictNameKey(const ESntDistrict InDistrict)
{
	return FName(*FString::Printf(TEXT("District.%s"), DistrictEnumName(InDistrict)));
}

FText ASntDistrictSign::ResolveDistrictName(const ESntDistrict InDistrict)
{
	return ResolveDistrictSignTableText(DistrictNameKey(InDistrict), DistrictFallbackText(InDistrict));
}

FLinearColor ASntDistrictSign::DistrictAccent(const ESntDistrict InDistrict)
{
	// Aligned to ASntBuilding::DistrictAccent (H-1.2) so the building parapet band and
	// this sign read as ONE district color. Keep the two tables in lockstep — ideally
	// a future refactor hoists a single canonical palette (e.g. in SntBuildingTypes.h).
	switch (InDistrict)
	{
	case ESntDistrict::Downtown:    return FLinearColor(0.05f, 0.55f, 0.70f); // cyan/teal
	case ESntDistrict::Civic:       return FLinearColor(0.90f, 0.72f, 0.16f); // gold
	case ESntDistrict::Commercial:  return FLinearColor(0.16f, 0.38f, 0.90f); // blue
	case ESntDistrict::Residential: return FLinearColor(0.22f, 0.66f, 0.28f); // green
	case ESntDistrict::Industrial:  return FLinearColor(0.90f, 0.42f, 0.10f); // orange
	case ESntDistrict::Slum:        return FLinearColor(0.62f, 0.18f, 0.60f); // magenta
	default:                        return FLinearColor::White;
	}
}

ASntDistrictSign::ASntDistrictSign()
{
	PrimaryActorTick.bCanEverTick = false;

	PivotRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Pivot"));
	SetRootComponent(PivotRoot);

	// Lit accent panel — decorative only (NoCollision + no navigation effect, per the
	// look-content gotcha: decorative planes that collide/nav-block corrupt the navmesh).
	SignPanel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SignPanel"));
	SignPanel->SetupAttachment(PivotRoot);
	SignPanel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SignPanel->SetCollisionProfileName(TEXT("NoCollision"));
	SignPanel->SetGenerateOverlapEvents(false);
	SignPanel->SetCanEverAffectNavigation(false);
	SignPanel->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f)); // stand the plane upright
	SignPanel->SetRelativeScale3D(FVector(6.0f, 3.0f, 1.0f));    // ~6m x 3m billboard
	SignPanel->SetRelativeLocation(FVector(0.0f, 0.0f, 320.0f)); // lift above the streetscape

	NameText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("NameText"));
	NameText->SetupAttachment(PivotRoot);
	NameText->SetCanEverAffectNavigation(false);
	NameText->SetHorizontalAlignment(EHTA_Center);
	NameText->SetVerticalAlignment(EVRTA_TextCenter);
	NameText->SetWorldSize(150.0f);
	NameText->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f)); // face along +X (tuned in screenshots)
	NameText->SetRelativeLocation(FVector(-6.0f, 0.0f, 320.0f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneFinder(
		TEXT("/Game/LevelPrototyping/Meshes/SM_Plane.SM_Plane"));
	if (PlaneFinder.Succeeded())
	{
		SignPanel->SetStaticMesh(PlaneFinder.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> PanelMatFinder(
		TEXT("/Game/Sentinal/CityKit/Materials/MI_Snt_Wall.MI_Snt_Wall"));
	PanelMaterial = PanelMatFinder.Object;
}

void ASntDistrictSign::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RebuildSign();
}

#if WITH_EDITOR
void ASntDistrictSign::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	RebuildSign();
}
#endif

void ASntDistrictSign::RebuildSign()
{
	const FLinearColor Accent = DistrictAccent(District);

	if (NameText != nullptr)
	{
		// Name from the string table (never a literal); accent on the text is the
		// guaranteed per-district signal (no material-parameter dependency).
		NameText->SetText(ResolveDistrictName(District));
		NameText->SetTextRenderColor(Accent.ToFColor(/*bSRGB=*/true));
	}

	if (SignPanel != nullptr && PanelMaterial != nullptr)
	{
		if (PanelMID == nullptr)
		{
			PanelMID = UMaterialInstanceDynamic::Create(PanelMaterial, this);
			if (PanelMID != nullptr)
			{
				SignPanel->SetMaterial(PanelMaterialSlot, PanelMID);
			}
		}
		if (PanelMID != nullptr)
		{
			// Best-effort dark-accent backdrop; falls back to the neutral wall if the
			// param name does not match (verified/tuned in the MCP screenshot pass).
			PanelMID->SetVectorParameterValue(PanelTintParameterName, Accent * 0.22f);
		}
	}
}

#undef LOCTEXT_NAMESPACE
