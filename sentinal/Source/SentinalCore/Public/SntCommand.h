// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SntCommandReason.h"
#include "SntCommand.generated.h"

/**
 * Command processing outcome (ADR-0010). BlueprintType is legal and retained here because this enum
 * uses uint8; ESntCommandReason intentionally uses reflected uint16 without BlueprintType.
 */
UENUM(BlueprintType)
enum class ESntCommandResult : uint8
{
	Accepted = 0,
	Rejected = 1
};

/**
 * Transient CQRS intent envelope. Concrete commands derive from this plain C++ base so Blueprint
 * struct pins cannot silently slice their payloads. Commands are not persisted; resulting events are.
 */
struct SENTINALCORE_API FSntCommand
{
	virtual ~FSntCommand() = default;

	/** Links this intent to the immutable events it produces. */
	FGuid CorrelationId;
};

/** Accepted/rejected result paired with its stable machine-readable reason code. */
struct SENTINALCORE_API FSntCommandOutcome
{
	/** Fail-closed default: forgotten initialization rejects rather than silently accepting. */
	ESntCommandResult Result = ESntCommandResult::Rejected;
	ESntCommandReason Reason = ESntCommandReason::None;

	static FSntCommandOutcome MakeAccepted();
	static FSntCommandOutcome MakeRejected(ESntCommandReason InReason);
};
