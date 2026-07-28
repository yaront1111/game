// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntVehicleRegistry.h"

FSntEntityId FSntVehicleRegistry::RegisterVehicle(const FSntVehicleRecord& Defaults)
{
	if (!Defaults.StableWorldEntityKey.IsNone())
	{
		if (const FSntEntityId* ExistingId = IdByStableWorldEntityKey.Find(Defaults.StableWorldEntityKey))
		{
			return *ExistingId;
		}
	}

	FSntVehicleRecord StoredRecord = Defaults;
	StoredRecord.Id = Allocator().AllocateNext();

	const int32 NewIndex = Records.Add(StoredRecord);
	IndexById.Add(StoredRecord.Id, NewIndex);
	if (!StoredRecord.StableWorldEntityKey.IsNone())
	{
		IdByStableWorldEntityKey.Add(StoredRecord.StableWorldEntityKey, StoredRecord.Id);
	}
	return StoredRecord.Id;
}

FSntEntityId FSntVehicleRegistry::ResolveOrRegisterByStableKey(const FName& Key, const FSntVehicleRecord& Defaults)
{
	if (!Key.IsNone())
	{
		if (const FSntEntityId* ExistingId = IdByStableWorldEntityKey.Find(Key))
		{
			return *ExistingId;
		}
	}

	FSntVehicleRecord RecordDefaults = Defaults;
	RecordDefaults.StableWorldEntityKey = Key;
	return RegisterVehicle(RecordDefaults);
}

const FSntVehicleRecord* FSntVehicleRegistry::FindVehicle(FSntEntityId Id) const
{
	const int32* Index = IndexById.Find(Id);
	return Index != nullptr && Records.IsValidIndex(*Index) ? &Records[*Index] : nullptr;
}

bool FSntVehicleRegistry::UnregisterVehicle(FSntEntityId Id)
{
	const int32* Index = IndexById.Find(Id);
	if (Index == nullptr || !Records.IsValidIndex(*Index))
	{
		return false;
	}

	const int32 RemovedIndex = *Index;
	const FSntVehicleRecord RemovedRecord = Records[RemovedIndex];
	if (!RemovedRecord.StableWorldEntityKey.IsNone())
	{
		IdByStableWorldEntityKey.Remove(RemovedRecord.StableWorldEntityKey);
	}

	Records.RemoveAtSwap(RemovedIndex, 1, EAllowShrinking::No);
	IndexById.Remove(Id);
	if (Records.IsValidIndex(RemovedIndex))
	{
		IndexById.FindOrAdd(Records[RemovedIndex].Id) = RemovedIndex;
	}
	return true;
}

bool FSntVehicleRegistry::SetVehicleStatus(FSntEntityId Id, ESntVehicleStatus NewStatus)
{
	const int32* Index = IndexById.Find(Id);
	if (Index == nullptr || !Records.IsValidIndex(*Index))
	{
		return false;
	}

	Records[*Index].Status = NewStatus;
	return true;
}

int32 FSntVehicleRegistry::Num() const
{
	return Records.Num();
}
