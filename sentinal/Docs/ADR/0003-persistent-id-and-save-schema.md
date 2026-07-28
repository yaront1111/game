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
type follows. Phase 2 delivers the contract shape, not the save/slot system: there is still no
`USaveGame`, slot orchestration, or subsystem-level save pipeline.

- **Delivered shape.** `SentinalCore/Public/SntSnapshot.h` defines
  `SNT_SNAPSHOT_CONTRACT(Type, Version, MinSupportedVersion)` and
  `FSntSnapshotHeader::SerializeVersionTag`. Each aggregate exposes
  `SerializeSnapshot(FArchive&)` plus a delegating `operator<<`. On load, the header validates the
  leading tag against `[MinSupportedSnapshotVersion, SnapshotVersion]`; an out-of-window tag calls
  `Ar.SetError()` and emits a `LogSntSnapshot` Error instead of reading past an unknown layout.
  Delivered version pairs are `FSntEntityIdAllocator` 1/1, `FSntSimClock` 2/1,
  `FSntRngStreams` 2/2, `FSntBuildingRegistry` 1/1, and `FSntVehicleRegistry` 1/1.
  `FSntEntityId` remains a leaf: it serializes only its raw payload and has no version tag.
- **Registry ownership.** Registry snapshots exclude both their fallback `IdAllocator` and raw
  `SharedAllocator` pointer. The owning subsystem persists its canonical allocator separately and
  must call `SetSharedAllocator` again on each restored registry after loading.
- **Two deliberate encodings.** `SerializeSnapshot` bytes are the SAVE format and deliberately are
  NOT the determinism-hash input. Task-dffb3e46 owns an independent canonical byte stream
  (`FSntDeterminismHasher`) so that a save-format version bump can never silently re-baseline the
  determinism hash; a future reader must NOT unify them.
- **RNG order.** `FSntRngStreams` saves entries through `GetCanonicalStreamStates()`, sorted by
  lowercase system name, then EntityId, then Sequence, so entry order does not depend on TMap or
  FName-index order. The written system string still carries whichever casing was registered first
  in the process, so RNG snapshot bytes are order-stable but not guaranteed byte-identical across
  runs—one more reason the save and hash encodings remain separate.
- **Independent version axes.** This batch creates no shared version knob. Per-type
  `SnapshotVersion`/`MinSupportedSnapshotVersion` govern saved snapshots;
  `FSntSimStepOrder::StepOrderVersion` belongs to task-8001a62a; and
  `FSntDeterminismHasher::HashFormatVersion` plus its hashed coverage word belong to
  task-dffb3e46. Bumping a `SnapshotVersion` invalidates saved snapshots only and does not
  re-baseline the determinism hash; bumping either of the other axes re-baselines recorded hashes
  and does not invalidate saves.
- **Ledger and an unassigned seam.** `FSntEventLedger` is not covered because the type does not
  exist yet (task-67dc16d2 remains BACKLOG); no placeholder ledger was invented. Its adoption is the
  three-line recipe in `SntSnapshot.h`, proven executable by
  `Sentinal.Core.SnapshotContract.MacroOnlyAdoption`. Separately, ADR-0010's consequence that
  pending commands persisted in a save reference the order/registry version has no snapshot path
  yet: the dispatcher's pending-command queue is a `TUniquePtr` of a non-reflected polymorphic base.
  That seam is unassigned and belongs to Epic 5.4.
- **ADR carve-out.** ADR-0010's `### Implementation status` block is task-8001a62a's to append to;
  every other section of ADR-0010 belongs to task-63e8777f. ADR-0002 is task-dffb3e46's; ADR-0003
  is task-a1640b14's; ADR-0011 is task-44f86378's.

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
