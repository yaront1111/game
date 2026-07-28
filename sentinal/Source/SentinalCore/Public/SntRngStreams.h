// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Containers/ChunkedArray.h"
#include "CoreMinimal.h"
#include "Math/RandomStream.h"
#include "SntSnapshot.h"

/**
 * Restricted, deterministic-only view onto a live named FRandomStream. FSntRngStreams::GetStream()
 * returns this instead of a raw FRandomStream& so handler code can draw numbers but can never reseed:
 * FRandomStream::Initialize()/GenerateNewSeed()/Reset() are deliberately NOT forwarded here. A named
 * stream can only ever be (re)seeded by FSntRngStreams itself, from the campaign seed + context (PRD
 * §27.9 rail: no global/time-based reseeding reachable from handler code).
 */
// Header-only/all-inline by design, so it deliberately carries NO SENTINALCORE_API: dllexporting a class
// with a reference member forces MSVC to instantiate the implicitly-DELETED copy-assignment operator.
struct FSntRngStreamHandle
{
	explicit FSntRngStreamHandle(FRandomStream& InStream)
		: Stream(InStream)
	{
	}

	float GetFraction() const { return Stream.GetFraction(); }
	uint32 GetUnsignedInt() const { return Stream.GetUnsignedInt(); }
	int32 RandRange(int32 Min, int32 Max) const { return Stream.RandRange(Min, Max); }
	FVector::FReal FRandRange(FVector::FReal Min, FVector::FReal Max) const { return Stream.FRandRange(Min, Max); }
	bool RandBool() const { return Stream.RandBool(); }

	/** Current draw position — read-only telemetry/verification, never a reseed vector. */
	int32 GetCurrentSeed() const { return Stream.GetCurrentSeed(); }

private:
	FRandomStream& Stream;
};

// Full, canonical identity of a named RNG context (system tag + entity + decision sequence). Internal to
// FSntRngStreams: TMap looks a context up by hashed bucket, then resolves same-bucket collisions via
// operator== below, so a 32-bit hash collision between two distinct contexts can never alias one mutable
// stream to both. Concretely, UE 5.8's GetTypeHash(uint64) (Templates/TypeHash.h GetTypeHash64) is
// low32 + high32*23, so e.g. EntityId 23 and 0x0000000100000000 both hash to 23 — exactly the case
// regression-tested in SntRngStreamsTests.cpp.
struct FSntRngContextKey
{
	FSntRngContextKey() = default;

	FSntRngContextKey(FName InSystem, uint64 InEntityId, int32 InSequence)
		: System(InSystem)
		, EntityId(InEntityId)
		, Sequence(InSequence)
	{
	}

	FName System;
	uint64 EntityId = 0;
	int32 Sequence = 0;

	bool operator==(const FSntRngContextKey& Other) const
	{
		return System == Other.System && EntityId == Other.EntityId && Sequence == Other.Sequence;
	}
};

// In-memory bucket hash ONLY: never persisted, never assumed stable across runs/processes (mirrors
// GetTypeHash's own documented contract). TMap always confirms identity via FSntRngContextKey::operator==,
// so a bucket collision here can never merge two distinct contexts' state.
// Deliberately a free function rather than an inline friend: the uint64/int32 hashes below resolve through
// ORDINARY unqualified lookup (fundamental types bring no ADL associated namespaces), so keeping this at
// namespace scope guarantees the global GetTypeHash overload set is visible.
inline uint32 GetTypeHash(const FSntRngContextKey& Key)
{
	uint32 Hash = GetTypeHash(Key.System);
	Hash = HashCombine(Hash, GetTypeHash(Key.EntityId));
	Hash = HashCombine(Hash, GetTypeHash(Key.Sequence));
	return Hash;
}

/** Plain snapshot/hash view of one named stream's full canonical identity and current draw position. */
struct FSntRngStreamState
{
	FName System;
	uint64 EntityId = 0;
	int32 Sequence = 0;
	int32 CurrentSeed = 0;

	bool operator==(const FSntRngStreamState& Other) const
	{
		return System == Other.System
			&& EntityId == Other.EntityId
			&& Sequence == Other.Sequence
			&& CurrentSeed == Other.CurrentSeed;
	}
};

/**
 * Named deterministic RNG provider (PRD §27.9, ADR-0002). Every authoritative random draw goes through
 * a per-context FRandomStream seeded from the campaign seed + a STABLE context key (system / entity /
 * decision sequence) — NEVER global rand()/FMath::Rand. Pulled to the front of Phase 2 so no later
 * command handler is tempted to reach for nondeterministic randomness.
 *
 * Plain serializable struct (no UObject-per-stream). Stream state round-trips through serialization so
 * draws after a save/restore continue the exact sequence — part of the Phase-2 serialization contract.
 */
struct SENTINALCORE_API FSntRngStreams
{
	// Bumped only when SerializeSnapshot's byte layout changes; leads the stream so formats distinguish
	// (the versioned serialization-contract shared with FSntEntityIdAllocator / FSntSimClock). v2 stores
	// each context's full canonical identity (system name string + entity id + sequence), not just a
	// derived 32-bit hash, so a hash collision can never merge two entries on load either — v1 (hash-only
	// identity) is not migratable and is rejected outright.
	SNT_SNAPSHOT_CONTRACT(FSntRngStreams, 2, 2);

	FSntRngStreams() = default;

	// Campaign seed is per-campaign runtime data (set at new-game), not config; everything derives from it.
	explicit FSntRngStreams(int32 InCampaignSeed)
		: CampaignSeed(InCampaignSeed)
	{
	}

	/**
	 * Stable, run-reproducible context hash from a system tag + entity id + decision sequence. Byte-
	 * explicit FNV-1a over [utf8(System.ToString()), EntityId little-endian, Sequence little-endian] — a
	 * PROJECT-OWNED mixer, deliberately never GetTypeHash/HashCombine: Templates/TypeHash.h warns "hash
	 * result values are not expected to leave the running process... or [be] consistent across multiple
	 * runs", but a derived stream seed MUST reproduce identically across separate runs (DoD: two runs,
	 * same seed + same context request order => byte-identical draws). Hashes the system NAME STRING
	 * content, never the FName itself (its numeric index is assigned per-run and is NOT stable across
	 * runs), and never pointers or frame counters (rail: stable context keys).
	 */
	static uint32 MakeContextHash(FName System, uint64 EntityId, int32 Sequence);

	/** Deterministic per-stream seed = project-owned mix(campaign seed, context hash). No global rand. */
	static int32 DeriveStreamSeed(int32 InCampaignSeed, uint32 ContextHash);

	/** The named stream for a context, lazily created + deterministically seeded on first request. Draws
	 *  from the returned handle advance (and are captured by) this provider's serializable state. Handles
	 *  remain valid while sibling contexts are added; loading new state or destroying the provider still
	 *  invalidates them. The handle exposes only deterministic draw operations — see FSntRngStreamHandle. */
	FSntRngStreamHandle GetStream(FName System, uint64 EntityId, int32 Sequence);

	int32 GetCampaignSeed() const { return CampaignSeed; }
	int32 NumStreams() const { return StreamIndexByContext.Num(); }

	/**
	 * Canonical state order consumed by both snapshot saving and task-dffb3e46's determinism hasher:
	 * lowercase System string (matching MakeContextHash normalization), then EntityId, then Sequence.
	 * Context-key identity is already case-insensitive, so two live entries cannot tie on all three.
	 * Snapshot entry ORDER is run-stable, but the written System string retains whichever casing was
	 * registered first in the process; string CONTENT is therefore not a cross-run byte guarantee.
	 */
	TArray<FSntRngStreamState> GetCanonicalStreamStates() const;

	// Round-trips campaign seed + every live stream's full context key + CURRENT position (so post-
	// restore draws continue the identical sequence). Loading is transactional: the archive is fully
	// parsed into a local scratch map first, and live state (CampaignSeed/Streams) is committed only once
	// the ENTIRE parse validates — a bad version, negative/oversized count, truncated entry, or duplicate
	// context key aborts via Ar.SetError() and leaves any pre-existing live state untouched (fail closed).
private:
	// Base campaign seed; every per-context stream derives from this + its context hash.
	int32 CampaignSeed = 0;

	// TMap stores only copyable indices. TChunkedArray owns plain FRandomStream values in separately
	// allocated chunks, so existing element addresses stay stable when either container grows. This also
	// preserves FSntRngStreams' value semantics (unlike pointer ownership inside the exported struct).
	TMap<FSntRngContextKey, int32> StreamIndexByContext;
	TChunkedArray<FRandomStream> StreamStorage;
};
