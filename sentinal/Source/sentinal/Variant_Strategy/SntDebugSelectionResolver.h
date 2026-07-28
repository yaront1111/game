// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SntCoreTypes.h"
#include "SntEntityId.h"

#if !UE_BUILD_SHIPPING

class AActor;

/** Read-only candidate used by the editor-only selection capture hook. */
struct FSntDebugSelectionCandidate
{
	TWeakObjectPtr<AActor> Actor;
	FSntEntityId Id;
	ESntEntityKind Kind = ESntEntityKind::Building;
};

/** Deterministic, world-free selection resolver for debug capture tooling. */
struct FSntDebugSelectionResolver
{
	static bool ParseEntityId(const FString& Text, FSntEntityId& OutId);

	static AActor* ResolveFirst(
		const TArray<FSntDebugSelectionCandidate>& Candidates,
		ESntEntityKind Kind);

	static AActor* ResolveById(
		const TArray<FSntDebugSelectionCandidate>& Candidates,
		FSntEntityId Id);
};

#endif // !UE_BUILD_SHIPPING
