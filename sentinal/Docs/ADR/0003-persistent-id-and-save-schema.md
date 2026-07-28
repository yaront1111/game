# ADR-0003: Persistent IDs & save schema

- **Status:** Accepted
- **Date:** 2026-06-20
- **Decision owners:** project lead
- **PRD refs:** §27.5, §27.12, §27.20, §39, §42

## Context

Entities must be referenced stably across save/load, streaming, and representation-tier changes,
without relying on Actor pointers or transient UObject paths. Definitions (immutable content)
and runtime entities (mutable campaign state) must never be conflated.

## Decision

- **`FSntEntityId`**: compact `uint64`; `0` = invalid; **unique within a save, never reused**;
  supports equality, hashing, and serialization. Allocated by a central allocator persisted in
  the save.
- **Definition ids** use stable content keys (`FPrimaryAssetId` or equivalent). **Runtime entity
  ids and definition ids are never interchangeable.**
- Human-readable **serial numbers are presentation fields**, not database keys.
- **Save format** is snapshot-authoritative, versioned from the first build: header
  (project/engine/schema version, campaign seed, timestamp, checksums) + registry snapshots +
  clock & RNG stream state + pending commands/tasks + active incidents/orders/shipments/
  production/routes + world-binding/damage state + a recent event-ledger window. Atomic write
  (temp file → replace), corruption detection, explicit migrations, **no raw Actor pointers or
  transient paths as identifiers**, and a save/load round-trip that preserves an invariant hash.

## Serialization-contract pattern

The save format above is built from one uniform serialization contract that every persisted value
type follows. **H-5.3 implements this contract for `FSntEntityIdAllocator` — the pattern only, not
the save/slot system** (no `USaveGame`, no slots, no subsystem wiring yet).

- **Shape.** Each persisted value type implements `void Serialize(FArchive&)` plus a delegating
  `friend FArchive& operator<<(FArchive& Ar, T& V) { V.Serialize(Ar); return Ar; }`, so one code
  path both saves and loads (`FArchive::IsLoading()` picks the direction) and the type streams
  through any archive (`FMemoryWriter`/`FMemoryReader`, a file archive, a compressed proxy). Integer
  byte order is normalised by `FArchive` — never hand-pack bytes.
- **Leaf vs. aggregate.** A **leaf** value type (`FSntEntityId`) serialises its raw payload directly
  (`Ar << Value`); its layout is fixed by the id contract and carries no independent version. A
  **stateful/aggregate** serialiser (`FSntEntityIdAllocator`, and every future per-registry/snapshot
  serialiser) leads with a 1-byte version tag, then the payload:
  `uint8 Version = TArchiveVersion; Ar << Version; Ar << Payload;`. The leading tag makes format
  evolution detectable: only `v1` exists today so the loader reads-and-advances the tag; once a `v2`
  layout lands the loader branches on the tag, and an unknown/newer tag is its signal to migrate or
  reject the save rather than silently misread trailing bytes.
- **Phase-2 template.** Each registry/record gains a `SerializeSnapshot(FArchive&)` following the
  aggregate rule (version tag + payload), and the save header composes those snapshots. The central
  allocator Phase-2 persists is the **subsystem's** `IdAllocator` (the canonical counter shared into
  both registries), not the registries' unused fallback instances.

## Consequences

- References survive streaming and tier changes; provenance and causality are expressible.
- A migration discipline is required from the first persisted save onward.
- Phase 1 only persists trivially (no campaign sim yet) but **introduces `FSntEntityId` now** so
  later persistence is consistent.

## Alternatives considered

- **GUIDs everywhere.** Rejected: 16 bytes × tens of thousands of records is wasteful;
  `uint64` + allocator suffices and hashes/serializes cheaply.
- **Actor/object path references.** Rejected: break on rename/stream, forbidden by §27.20.

## Migration / rollback

Id type and save header are foundational. Schema changes use versioned migrations; never
mutate content assets to carry campaign state (§27.12).
