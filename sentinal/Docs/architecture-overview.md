# Architecture Overview

A condensed, working reference for the technical model. The full normative spec is PRD §27.
When in doubt, the PRD wins; if code must diverge, raise an ADR (PRD §0).

## The core inversion (the rule everything hangs on)

> **The authoritative city is a persistent simulation. Unreal Actors, Mass entities, meshes,
> widgets, particles, and physics bodies are *representations* of it. Never reverse this.**

Streaming out or destroying a representation must **not** erase authoritative state. An Actor
**never** owns persistent inventory/economy/identity. (PRD §27.1, §27.14.)

## Three boundaries: Commands · Queries · Events

Systems never poke each other's internals. They talk through three explicit paths (PRD §27.4):

- **Command** — a request to change state. Returns *accepted/rejected + reason code*. An
  accepted command produces one or more ledger **events**. (`FSntCommand`.)
- **Query** — read-only access / view-model for UI and AI. No mutation.
- **Event** — an immutable record of an accepted change, with correlation + causation ids for
  causality UI, provenance, incidents, and debugging. (PRD §27.10, §39.15.)

UI/Blueprints/Actors/faction-AI **submit commands and read queries** — they never mutate
another system's arrays/maps directly.

## Identity

- **`FSntEntityId`** — compact `uint64`, `0` = invalid, unique within a save, never reused;
  equality/hash/serialize. Runtime entity ids ≠ definition asset ids (`FPrimaryAssetId`).
  Human-readable serials are presentation only. (PRD §27.5, §39.1.)
- **Definitions vs runtime state**: immutable definitions live in data assets (items,
  buildings, recipes, factions…); mutable campaign state lives in registries + save snapshots.
  Never write mutable state back into content assets. (PRD §27.12.)

## Registries (plain data, not UObjects)

High-volume state lives in contiguous arrays/structs indexed by id — **no UObject/Actor per
record** (PRD §27.6, §28.5). Minimum eventual set: entity metadata, factions, buildings &
modules, containers, unique items, cargo lots, vehicles, shipments, orders, production jobs,
road nodes/edges & routes, incidents, evidence, people, relationships, scheduled tasks.

*Phase 1* seeds only a thin building/vehicle registry — enough to prove the binding pattern.

## Determinism & time (relevant once the sim runs)

- Integer **fixed-step clock** (base quantum ~100 ms sim time; signed 64-bit tick count), not
  render `DeltaSeconds`. Pause stops command execution & scheduling; speed levels advance a
  deterministic number of fixed ticks. (PRD §27.7.)
- Non-Shipping developer controls `Snt.Sim.Pause`, `Snt.Sim.Resume`, `Snt.Sim.Speed`,
  `Snt.Sim.Step`, and `Snt.Sim.Time` all route through `USntSimulationSubsystem`; no parallel
  clock-control path exists.
- Stable per-step processing order (commands → scheduled tasks → movement → handling →
  production → incidents → faction reactions → publish events → hash). Order changes need an
  ADR + determinism tests. (PRD §27.8.)
- **Named RNG streams** seeded by campaign seed + stable context; never global `rand()`.
  Visual-only randomness may be nondeterministic. (PRD §27.9.)

## Representation tiers & world binding

A persistent object renders at one of four tiers without changing its record (PRD §12.3):
`0` record-only · `1` Mass/instanced · `2` lightweight Actor · `3` full Actor. Tier
transitions preserve id, transform/route progress, contents, condition, ownership.
`USntWorldBindingComponent` maps a placed/streamed Actor to its record (queries on stream-in,
never authoritative on stream-out). (PRD §27.14, §27.17.)

## Ownership (subsystems)

- `USntSimulationSubsystem` (`UGameInstanceSubsystem`) — owns the authoritative simulation;
  survives world transitions.
- `USntWorldRepresentationSubsystem` (`UWorldSubsystem`) — binds the current `UWorld` to
  entities.
- `USntUIModelSubsystem` — exposes read-only view-models and submits commands.
- Plain C++ registries/services hold the high-volume state. (PRD §27.3.) Names may change via
  ADR; lifetimes must not.

## Target module layout (grown into incrementally)

```
SentinalCore         IDs, time, commands, events, common types, serialization
   ↑
SentinalSimulation   authoritative registries & city systems
   ↑
SentinalWorld   SentinalUI    representation/traffic visuals · view-models, widgets, overlays
   ↑              ↑
            Sentinal          primary game module & startup orchestration

SentinalEditor / SentinalTests may depend on runtime modules — never the reverse.
```

> `SentinalCore`'s "serialization" responsibility above follows one versioned contract — see
> ADR-0003 "Serialization-contract pattern" (first implemented by `FSntEntityIdAllocator`, H-5.3).

A combined bootstrap is allowed as long as these boundaries are preserved in folders so
extraction stays cheap (PRD §27.2). **Today there are two modules:** `SentinalCore`
(Core + CoreUObject) and `sentinal`. Within `sentinal`, `Simulation`/`World`/`UI`/`Selection` are
folders on one module's flat include path, so the layer boundaries are an **unenforced convention**
verified by the H-5.5 include-direction audit (below), not a build-graph guarantee.

### Include-direction audit (H-5.5)

Because the boundaries are an unenforced convention, they are checked by a reproducible
include-direction grep, not the build graph. Layer order (low→high): `SentinalCore` < `Simulation`
< `World` < `UI` < `Variant_Strategy`/app; `Selection` is a shared lower sibling consumed sideways
by `World`+`UI`. A lower layer must never include a higher one. Re-run from
`sentinal/Source/sentinal` — **include the top-level `Tests/` folder** (easy to miss):

```text
# 1) full include inventory across every layer (classify each include by direction)
grep -rnE '^\s*#include' Simulation World UI Selection Tests Variant_Strategy --include=*.h --include=*.cpp
# 2) upward-stray filter: lower layers pulling the Strategy template's base headers
grep -rnE '#include "(StrategyUnit|StrategyPawn|StrategyHUD|StrategyPlayerController|StrategyGameMode)\.h"' \
     Simulation World UI Selection Tests --include=*.h --include=*.cpp
```

(ripgrep equivalent, used for the H-5.5 run: `rg -n '<pattern>' Simulation World UI Selection Tests -g '*.h' -g '*.cpp'`.)

**Verified result (2026-06-23).** `Simulation/` is clean (own headers + `SentinalCore` + Engine only),
so *Simulation does not include World/UI*. The codebase is **not** free of upward includes, however —
the only upward edges are inheritance from the Strategy template variant (the Phase-1 shell deliberately
extends it; see the reuse map in `CLAUDE.md`). These are the concrete structural blockers a future
`SentinalWorld`/`SentinalUI` extraction must resolve — **not** severable stray includes — so they are
recorded exceptions (gated on H-5.4 template removal), not fixed here:

- `World/SntVehicle.h` → `StrategyUnit.h` (`ASntVehicle : AStrategyUnit`)
- `UI/SntCityHUD.h` → `StrategyHUD.h` (`ASntCityHUD : AStrategyHUD`); `UI/SntCityHUD.cpp` →
  `StrategyPlayerController.h` (load-bearing cast — adds no new boundary beyond the HUD inheritance)
- test-tier (allowed; the test tier sits above all runtime layers): `Tests/SntCitySlicePlayableProbe.h`
  → `StrategyPlayerController.h` (`ASntCitySlicePlayableProbe : AStrategyPlayerController`);
  `Tests/SntCitySlicePlayableTest.cpp` and `Selection/Tests/SntSelectionTest.cpp` → `StrategyPlayerController.h`

## UE 5.8 features — use behind adapters, never as authority

World Partition / Data Layers (stream visuals, never own sim lifetime) · PCG (non-authoritative
dressing) · MassEntity/ZoneGraph (lightweight traffic, map to project-owned stable road edge
ids) · StateTree (local presentation behavior; macro AI stays custom & deterministic) ·
SmartObjects (loading bays/parking; reservations sync through project transactions) · Chaos
(hero physics / short-lived destruction; functional module state is authoritative) ·
CommonUI/UMG (submit commands, no direct mutation) · Enhanced Input (input only). Any
*Experimental* feature relied on for shipping needs a fallback ADR. (PRD §27.15, ADR-0005.)

## Invariants (dev builds check continuously; full audit on demand/save)

One location per live item/lot · capacity never exceeded · no double reservation · manifest =
container contents · routes reference valid connected edges · vehicle can carry committed cargo
· destroyed items don't return without an explicit event · ownership/possession changes are
ledgered · money debits/credits balance · loaded representations match authoritative ids.
(PRD §27.11.) Audit command: `Snt.Sim.AuditAll`.
