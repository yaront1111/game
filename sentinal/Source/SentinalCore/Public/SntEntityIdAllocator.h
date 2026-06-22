// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreTypes.h"
#include "SntEntityId.h"

struct SENTINALCORE_API FSntEntityIdAllocator
{
	// Pre-increment reserves 0 as the invalid sentinel; no free-list means ids are never reused.
	FSntEntityId AllocateNext()
	{
		return FSntEntityId(++NextRaw);
	}

private:
	uint64 NextRaw = 0;
};
