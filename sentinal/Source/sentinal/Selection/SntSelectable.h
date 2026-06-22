// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "SntSelectable.generated.h"

/**
 * Presentation-only selectable contract for city-shell actors.
 *
 * Implementers may toggle local hover/selection feedback, but must not own or
 * mutate persistent simulation records. Records remain authoritative; selection
 * is only a local presentation set that later systems can use to submit
 * commands or read view-models.
 *
 * Hover callbacks default to no-op so legacy presentation actors can opt into
 * selection feedback first, without inventing empty hover state. Selection has
 * two presentation paths today: cursor traces can hit static city actors, while
 * the Strategy pawn overlap remains for Pawn/Character-based units. Marquee
 * selection must gather actors and filter by USntSelectable rather than by
 * ASntSelectableActor, otherwise AStrategyUnit selectables would be dropped.
 *
 * ASntSelectableActor feedback materials are assigned by Blueprints; visible
 * building feedback is expected to be verified when P1-006 introduces real
 * selectable building actors.
 */
UINTERFACE(MinimalAPI, BlueprintType)
class USntSelectable : public UInterface
{
	GENERATED_BODY()
};

class SENTINAL_API ISntSelectable
{
	GENERATED_BODY()

public:
	virtual void OnSntSelected() = 0;
	virtual void OnSntDeselected() = 0;
	virtual void OnSntHovered() {}
	virtual void OnSntUnhovered() {}
};
