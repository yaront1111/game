// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntRngStreams.h"

#include "Containers/StringConv.h"
#include "Serialization/Archive.h"

namespace SntRngStreamsPrivate
{
	struct FCanonicalSortRecord
	{
		FString SystemLower;
		FSntRngStreamState State;
	};

	// FNV-1a 32-bit, byte-explicit (no reinterpret_cast of struct memory, so it is endianness/padding
	// independent). This is the project-owned mixer backing MakeContextHash/DeriveStreamSeed — see the
	// header comment on MakeContextHash for why engine GetTypeHash/HashCombine must not be used here.
	constexpr uint32 FnvOffsetBasis32 = 2166136261u;
	constexpr uint32 FnvPrime32 = 16777619u;

	uint32 FnvAppendByte(uint32 Hash, uint8 Byte)
	{
		Hash ^= Byte;
		Hash *= FnvPrime32;
		return Hash;
	}

	uint32 FnvAppendBytes(uint32 Hash, const uint8* Data, int32 Num)
	{
		for (int32 Index = 0; Index < Num; ++Index)
		{
			Hash = FnvAppendByte(Hash, Data[Index]);
		}
		return Hash;
	}

	uint32 FnvAppendUInt32LE(uint32 Hash, uint32 Value)
	{
		for (int32 Shift = 0; Shift < 32; Shift += 8)
		{
			Hash = FnvAppendByte(Hash, static_cast<uint8>(Value >> Shift));
		}
		return Hash;
	}

	uint32 FnvAppendUInt64LE(uint32 Hash, uint64 Value)
	{
		for (int32 Shift = 0; Shift < 64; Shift += 8)
		{
			Hash = FnvAppendByte(Hash, static_cast<uint8>(Value >> Shift));
		}
		return Hash;
	}

	uint32 FnvAppendInt32LE(uint32 Hash, int32 Value)
	{
		return FnvAppendUInt32LE(Hash, static_cast<uint32>(Value));
	}

	uint32 FnvAppendString(uint32 Hash, const FString& Value)
	{
		const auto Utf8 = StringCast<UTF8CHAR>(*Value);
		return FnvAppendBytes(Hash, reinterpret_cast<const uint8*>(Utf8.Get()), Utf8.Length());
	}
}

uint32 FSntRngStreams::MakeContextHash(FName System, uint64 EntityId, int32 Sequence)
{
	using namespace SntRngStreamsPrivate;
	uint32 Hash = FnvOffsetBasis32;
	// LOWERCASED deliberately. FName comparison is case-INSENSITIVE, so FName("Traffic") == FName("TRAFFIC")
	// and both resolve to the same FSntRngContextKey / same stream. But FName::ToString() returns whichever
	// casing was registered FIRST in this process, which varies by run. Hashing the raw string would let two
	// equal keys derive different seeds depending on registration order — the same hash-vs-identity mismatch
	// class this type exists to prevent. Normalizing makes the derived seed agree with FName's own equality.
	Hash = FnvAppendString(Hash, System.ToString().ToLower());
	Hash = FnvAppendUInt64LE(Hash, EntityId);
	Hash = FnvAppendInt32LE(Hash, Sequence);
	return Hash;
}

int32 FSntRngStreams::DeriveStreamSeed(int32 InCampaignSeed, uint32 ContextHash)
{
	using namespace SntRngStreamsPrivate;
	uint32 Hash = FnvOffsetBasis32;
	Hash = FnvAppendInt32LE(Hash, InCampaignSeed);
	Hash = FnvAppendUInt32LE(Hash, ContextHash);
	return static_cast<int32>(Hash);
}

FSntRngStreamHandle FSntRngStreams::GetStream(FName System, uint64 EntityId, int32 Sequence)
{
	const FSntRngContextKey Key(System, EntityId, Sequence);
	if (const int32* ExistingIndex = StreamIndexByContext.Find(Key))
	{
		check(StreamStorage.IsValidIndex(*ExistingIndex));
		return FSntRngStreamHandle(StreamStorage[*ExistingIndex]);
	}
	// First request for this context: seed deterministically from campaign seed + context.
	const uint32 ContextHash = MakeContextHash(System, EntityId, Sequence);
	const int32 NewIndex =
		StreamStorage.Emplace(DeriveStreamSeed(CampaignSeed, ContextHash));
	StreamIndexByContext.Add(Key, NewIndex);
	return FSntRngStreamHandle(StreamStorage[NewIndex]);
}

TArray<FSntRngStreamState> FSntRngStreams::GetCanonicalStreamStates() const
{
	using namespace SntRngStreamsPrivate;
	TArray<FCanonicalSortRecord> SortRecords;
	SortRecords.Reserve(StreamIndexByContext.Num());
	for (const TPair<FSntRngContextKey, int32>& Pair : StreamIndexByContext)
	{
		check(StreamStorage.IsValidIndex(Pair.Value));
		FSntRngStreamState State;
		State.System = Pair.Key.System;
		State.EntityId = Pair.Key.EntityId;
		State.Sequence = Pair.Key.Sequence;
		State.CurrentSeed = StreamStorage[Pair.Value].GetCurrentSeed();
		SortRecords.Add({Pair.Key.System.ToString().ToLower(), MoveTemp(State)});
	}

	SortRecords.Sort([](const FCanonicalSortRecord& A, const FCanonicalSortRecord& B)
	{
		const int32 SystemComparison = A.SystemLower.Compare(B.SystemLower);
		if (SystemComparison != 0)
		{
			return SystemComparison < 0;
		}
		if (A.State.EntityId != B.State.EntityId)
		{
			return A.State.EntityId < B.State.EntityId;
		}
		return A.State.Sequence < B.State.Sequence;
	});

	TArray<FSntRngStreamState> States;
	States.Reserve(SortRecords.Num());
	for (FCanonicalSortRecord& Record : SortRecords)
	{
		States.Add(MoveTemp(Record.State));
	}
	return States;
}

void FSntRngStreams::SerializeSnapshot(FArchive& Ar)
{
	uint8 Version = 0;
	if (!FSntSnapshotHeader::SerializeVersionTag(
			Ar, SnapshotName(), SnapshotVersion, MinSupportedSnapshotVersion, Version))
	{
		return;
	}

	if (Ar.IsLoading())
	{
		int32 LoadedCampaignSeed = 0;
		Ar << LoadedCampaignSeed;

		int32 Count = 0;
		Ar << Count;

		if (Ar.IsError() || Count < 0)
		{
			Ar.SetError();
			return;
		}

		// Sanity-bound Count against remaining bytes (when the archive can report size) so a corrupt huge
		// count fails fast instead of looping toward INT32_MAX no-op reads. This is a conservative LOWER
		// bound per entry (shortest possible FString length prefix + fixed fields), so it never rejects a
		// genuinely well-formed archive.
		const int64 TotalSizeVal = Ar.TotalSize();
		if (TotalSizeVal >= 0)
		{
			// All-int64 arithmetic (no signed/unsigned mixing with size_t).
			constexpr int64 MinBytesPerEntry =
				static_cast<int64>(sizeof(int32))    // FString length prefix (an empty string is just this)
				+ static_cast<int64>(sizeof(uint64)) // EntityId
				+ static_cast<int64>(sizeof(int32))  // Sequence
				+ static_cast<int64>(sizeof(int32)); // CurrentSeed
			const int64 RemainingBytes = TotalSizeVal - Ar.Tell();
			if (RemainingBytes < 0 || Count > RemainingBytes / MinBytesPerEntry)
			{
				Ar.SetError();
				return;
			}
		}

		TMap<FSntRngContextKey, int32> LoadedIndexByContext;
		TChunkedArray<FRandomStream> LoadedStreamStorage;
		LoadedIndexByContext.Reserve(Count);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			FString SystemString;
			uint64 EntityId = 0;
			int32 Sequence = 0;
			int32 CurrentSeed = 0;
			Ar << SystemString;
			Ar << EntityId;
			Ar << Sequence;
			Ar << CurrentSeed;

			if (Ar.IsError())
			{
				// Truncated/malformed entry: fail closed without touching any pre-existing live state.
				return;
			}

			const FSntRngContextKey Key(FName(*SystemString), EntityId, Sequence);
			if (LoadedIndexByContext.Contains(Key))
			{
				// Duplicate context entry: the archive is not well-formed (our own writer never emits
				// this). Fail closed rather than silently keep the last one.
				Ar.SetError();
				return;
			}
			// Reconstruct at the SAVED position: FRandomStream(Seed) sets Seed=Seed, so the next draw
			// mutates from exactly where the original left off -> the sequence continues identically.
			const int32 LoadedIndex =
				LoadedStreamStorage.Emplace(CurrentSeed);
			LoadedIndexByContext.Add(Key, LoadedIndex);
		}

		// Whole parse validated: commit atomically. Any failure above returned before this line, so a bad
		// load never mutates live state.
		CampaignSeed = LoadedCampaignSeed;
		StreamIndexByContext = MoveTemp(LoadedIndexByContext);
		StreamStorage = MoveTemp(LoadedStreamStorage);
	}
	else
	{
		Ar << CampaignSeed;

		TArray<FSntRngStreamState> CanonicalStates = GetCanonicalStreamStates();
		int32 Count = CanonicalStates.Num();
		Ar << Count;

		for (const FSntRngStreamState& State : CanonicalStates)
		{
			FString SystemString = State.System.ToString();
			uint64 EntityId = State.EntityId;
			int32 Sequence = State.Sequence;
			int32 CurrentSeed = State.CurrentSeed;
			Ar << SystemString;
			Ar << EntityId;
			Ar << Sequence;
			Ar << CurrentSeed;
		}
	}
}
