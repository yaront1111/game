// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SntCommandReason.generated.h"

/**
 * Stable command rejection identity (ADR-0010). Values are append-only: never renumber, remove, or
 * reuse an assigned numeric code. Display text is presentation; authoritative logic binds to this code.
 */
// Intentionally not BlueprintType: UE 5.8 restricts BlueprintType enum bases to uint8, while this
// append-only registry keeps uint16 headroom. Plain UENUM still provides StaticEnum reflection.
UENUM()
enum class ESntCommandReason : uint16
{
	None = 0,
	Unknown = 1,
	InvalidCommand = 2
};

/**
 * Central code-to-string-table-key registry. SentinalCore owns stable keys, while presentation code
 * resolves those keys into localized FText against the appropriate string table.
 */
struct SENTINALCORE_API FSntCommandReasonRegistry
{
	static FName GetDisplayKey(ESntCommandReason Reason);
};
