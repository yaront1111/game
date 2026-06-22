// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntEntityId.h"

void FSntEntityId::Serialize(FArchive& Ar)
{
	Ar << Value;
}

FString FSntEntityId::ToString() const
{
	if (!IsValid())
	{
		return TEXT("SntEntityId(Invalid)");
	}

	return FString::Printf(TEXT("SntEntityId(%llu)"), static_cast<unsigned long long>(Value));
}
