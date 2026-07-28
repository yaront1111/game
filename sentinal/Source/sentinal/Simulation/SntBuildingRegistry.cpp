// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntBuildingRegistry.h"

FSntEntityId FSntBuildingRegistry::RegisterBuilding(const FSntBuildingRecord& Defaults)
{
	if (!Defaults.StableWorldEntityKey.IsNone())
	{
		if (const FSntEntityId* ExistingId = IdByStableWorldEntityKey.Find(Defaults.StableWorldEntityKey))
		{
			return *ExistingId;
		}
	}

	FSntBuildingRecord StoredRecord = Defaults;
	StoredRecord.Id = Allocator().AllocateNext();

	const int32 NewIndex = Records.Add(StoredRecord);
	IndexById.Add(StoredRecord.Id, NewIndex);
	if (!StoredRecord.StableWorldEntityKey.IsNone())
	{
		IdByStableWorldEntityKey.Add(StoredRecord.StableWorldEntityKey, StoredRecord.Id);
	}
	return StoredRecord.Id;
}

FSntEntityId FSntBuildingRegistry::ResolveOrRegisterByStableKey(
	const FName& Key,
	const FSntBuildingRecord& Defaults)
{
	if (!Key.IsNone())
	{
		if (const FSntEntityId* ExistingId = IdByStableWorldEntityKey.Find(Key))
		{
			return *ExistingId;
		}
	}

	FSntBuildingRecord RecordDefaults = Defaults;
	RecordDefaults.StableWorldEntityKey = Key;
	return RegisterBuilding(RecordDefaults);
}

const FSntBuildingRecord* FSntBuildingRegistry::FindBuilding(FSntEntityId Id) const
{
	const int32* Index = IndexById.Find(Id);
	return Index != nullptr && Records.IsValidIndex(*Index) ? &Records[*Index] : nullptr;
}

bool FSntBuildingRegistry::UnregisterBuilding(FSntEntityId Id)
{
	const int32* Index = IndexById.Find(Id);
	if (Index == nullptr || !Records.IsValidIndex(*Index))
	{
		return false;
	}

	const int32 RemovedIndex = *Index;
	const FSntBuildingRecord RemovedRecord = Records[RemovedIndex];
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

bool FSntBuildingRegistry::SetBuildingStatus(FSntEntityId Id, ESntBuildingStatus NewStatus)
{
	const int32* Index = IndexById.Find(Id);
	if (Index == nullptr || !Records.IsValidIndex(*Index))
	{
		return false;
	}

	Records[*Index].Status = NewStatus;
	return true;
}

int32 FSntBuildingRegistry::Num() const
{
	return Records.Num();
}
