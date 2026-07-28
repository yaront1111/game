// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntCommand.h"

FSntCommandOutcome FSntCommandOutcome::MakeAccepted()
{
	FSntCommandOutcome Outcome;
	Outcome.Result = ESntCommandResult::Accepted;
	Outcome.Reason = ESntCommandReason::None;
	return Outcome;
}

FSntCommandOutcome FSntCommandOutcome::MakeRejected(ESntCommandReason InReason)
{
	ensureMsgf(
		InReason != ESntCommandReason::None,
		TEXT("Rejected command outcomes require a non-None reason code."));

	FSntCommandOutcome Outcome;
	Outcome.Result = ESntCommandResult::Rejected;
	Outcome.Reason = InReason;
	return Outcome;
}
