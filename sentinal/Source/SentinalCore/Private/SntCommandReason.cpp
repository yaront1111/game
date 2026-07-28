// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntCommandReason.h"

FName FSntCommandReasonRegistry::GetDisplayKey(ESntCommandReason Reason)
{
	switch (Reason)
	{
	case ESntCommandReason::None:
		return FName(TEXT("Command.Reason.None"));
	case ESntCommandReason::Unknown:
		return FName(TEXT("Command.Reason.Unknown"));
	case ESntCommandReason::InvalidCommand:
		return FName(TEXT("Command.Reason.InvalidCommand"));
	default:
		return NAME_None;
	}
}
