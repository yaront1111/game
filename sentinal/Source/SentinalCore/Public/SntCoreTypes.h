// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SntCoreTypes.generated.h"

/**
 * Canonical entity kind for the authority tier. Representation code (e.g. USntWorldBindingComponent)
 * routes DOWNWARD through this single enum, so "is this a building or a vehicle?" has exactly one
 * definition and cannot drift across the authority/representation boundary.
 *
 * UENUM(BlueprintType) keeps it usable as an EditAnywhere UPROPERTY on the binding component;
 * reflection needs only CoreUObject (already a SentinalCore dependency) — no new module dependency.
 * This is SentinalCore's first reflected type, so SntCoreTypes.generated.h is now required.
 */
UENUM(BlueprintType)
enum class ESntEntityKind : uint8
{
	Building = 0,
	Vehicle = 1
};
