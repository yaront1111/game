// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntVehicleRegistry.h"

#include "SntRecordEnumGuards.h"
#include "SntSnapshot.h"

namespace
{
constexpr int64 MinVehicleRecordBytes =
	static_cast<int64>(sizeof(uint64))
	+ 3 * static_cast<int64>(sizeof(int32))
	+ 10 * static_cast<int64>(sizeof(float))
	+ static_cast<int64>(sizeof(uint8));

bool ValidateVehicleCount(FArchive& Ar, int32 Count)
{
	if (Ar.IsError() || Count < 0)
	{
		Ar.SetError();
		return false;
	}
	const int64 TotalSize = Ar.TotalSize();
	const int64 Remaining = TotalSize >= 0 ? TotalSize - Ar.Tell() : 0;
	if (TotalSize >= 0 && (Remaining < 0 || Count > Remaining / MinVehicleRecordBytes))
	{
		Ar.SetError();
		return false;
	}
	return true;
}

bool SerializeVehicleRecord(FArchive& Ar, FSntVehicleRecord& Record)
{
	Ar << Record.Id;
	Ar << Record.DefinitionTag;
	Ar << Record.DisplayNameKey;
	Ar << Record.StableWorldEntityKey;
	Ar << Record.Transform;
	uint8 StatusByte = Ar.IsLoading() ? 0 : static_cast<uint8>(Record.Status);
	Ar << StatusByte;
	if (Ar.IsError())
	{
		return false;
	}
	const ESntVehicleStatus Status = static_cast<ESntVehicleStatus>(StatusByte);
	if (!SntRecordEnumGuards::IsAuthoredValue(Status))
	{
		Ar.SetError();
		return false;
	}
	Record.Status = Status;
	return true;
}

bool ReadVehicleRecords(
	FArchive& Ar,
	int32 Count,
	TArray<FSntVehicleRecord>& LoadedRecords,
	TMap<FSntEntityId, int32>& LoadedIndexById,
	TMap<FName, FSntEntityId>& LoadedIdByStableKey)
{
	LoadedRecords.Reserve(Count);
	LoadedIndexById.Reserve(Count);
	LoadedIdByStableKey.Reserve(Count);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FSntVehicleRecord Record;
		if (!SerializeVehicleRecord(Ar, Record))
		{
			return false;
		}
		const bool bDuplicateStableKey = !Record.StableWorldEntityKey.IsNone()
			&& LoadedIdByStableKey.Contains(Record.StableWorldEntityKey);
		if (!Record.Id.IsValid() || LoadedIndexById.Contains(Record.Id) || bDuplicateStableKey)
		{
			Ar.SetError();
			return false;
		}
		LoadedIndexById.Add(Record.Id, Index);
		if (!Record.StableWorldEntityKey.IsNone())
		{
			LoadedIdByStableKey.Add(Record.StableWorldEntityKey, Record.Id);
		}
		LoadedRecords.Add(MoveTemp(Record));
	}
	return true;
}
}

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

void FSntVehicleRegistry::SerializeSnapshot(FArchive& Ar)
{
	uint8 Version = 0;
	if (!FSntSnapshotHeader::SerializeVersionTag(
			Ar, SnapshotName(), SnapshotVersion, MinSupportedSnapshotVersion, Version))
	{
		return;
	}

	int32 Count = Records.Num();
	Ar << Count;
	if (Ar.IsSaving())
	{
		for (FSntVehicleRecord& Record : Records)
		{
			if (!SerializeVehicleRecord(Ar, Record))
			{
				return;
			}
		}
		return;
	}
	if (!ValidateVehicleCount(Ar, Count))
	{
		return;
	}

	TArray<FSntVehicleRecord> LoadedRecords;
	TMap<FSntEntityId, int32> LoadedIndexById;
	TMap<FName, FSntEntityId> LoadedIdByStableKey;
	if (!ReadVehicleRecords(Ar, Count, LoadedRecords, LoadedIndexById, LoadedIdByStableKey))
	{
		return;
	}
	Records = MoveTemp(LoadedRecords);
	IndexById = MoveTemp(LoadedIndexById);
	IdByStableWorldEntityKey = MoveTemp(LoadedIdByStableKey);
}
