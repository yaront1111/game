// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Containers/UnrealString.h"
#include "CoreTypes.h"
#include "Serialization/Archive.h"
#include "Templates/TypeHash.h"

struct SENTINALCORE_API FSntEntityId
{
	// Plain value type by design: simulation records are id-indexed data, not UObjects.
	FSntEntityId() = default;
	explicit constexpr FSntEntityId(uint64 InValue)
		: Value(InValue)
	{
	}

	constexpr bool IsValid() const
	{
		return Value != 0;
	}

	constexpr uint64 GetValue() const
	{
		return Value;
	}

	void Serialize(FArchive& Ar);
	FString ToString() const;

	friend bool operator==(const FSntEntityId& Left, const FSntEntityId& Right)
	{
		return Left.Value == Right.Value;
	}

	friend bool operator!=(const FSntEntityId& Left, const FSntEntityId& Right)
	{
		return !(Left == Right);
	}

	friend uint32 GetTypeHash(const FSntEntityId& EntityId)
	{
		return ::GetTypeHash(EntityId.Value);
	}

	friend FArchive& operator<<(FArchive& Ar, FSntEntityId& EntityId)
	{
		EntityId.Serialize(Ar);
		return Ar;
	}

private:
	// 0 is reserved as the invalid sentinel; FSntEntityIdAllocator pre-increments and never reuses ids.
	uint64 Value = 0;
};
