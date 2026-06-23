# Roadmap — From the Living City Shell to a Playable Game (Phase 2 → Phase 10)

> **Status:** Proposed (2026-06-23). Authored from a full re-read of `prd.md`, the `Docs/`
> set + ADRs, and the as-built C++ (`SentinalCore`, `Simulation`, `World`, `UI`, `Selection`,
> `Variant_Strategy`). Companion to [`phase-1-living-city-shell.md`](phase-1-living-city-shell.md)
> (the shell we are building on) and [`phase-1.5-hardening-backlog.md`](phase-1.5-hardening-backlog.md)
> (making that shell *amazing*). This document is the **"reach a real game"** plan; the hardening
> backlog is the **"improve what we already built"** plan. They run as two interleaved tracks (§2).

---

## 1. Honest current-state assessment

Phase 1 delivered a **correct but inert authority skeleton** — a real stage, not a game.

**What is genuinely built and correct (do not redo):**
- `FSntEntityId` (GC-free uint64, 0 = invalid) + a monotonic central allocator (`SentinalCore`).
- Two id-indexed plain-struct registries (`FSntBuildingRecord`, `FSntVehicleRecord`) behind
  `USntSimulationSubsystem` (GameInstance-scoped, **service-only facade** — no raw array access).
- A representation-only `USntWorldBindingComponent` with the correct *"never unregister on
  EndPlay"* rule. **A test proves a building record survives `Actor::Destroy()`** — the authority
  invariant (Actors are non-authoritative representations) is real, not aspirational.
- A read-only query/view-model seam (`USntUIModelSubsystem`) the HUD/inspector read through.
- A playable greybox: ~150 buildings across 6 districts, 3 ambient NavMesh vehicles, click/box
  selection, a HUD, a read-only inspector. 15/15 headless smoke tests green.

**Why it is "not a game yet" — the entire mutation/causality/time/persistence axis is absent:**
- Every registry is **write-once**. `FindBuilding`/`FindVehicle` return `const*`; the only mutators
  are `Register*`/`Unregister*`. **There is no way to change a record's state at all.**
- **No clock** (the only "time" is wall-clock `float` in `ASntVehicleSpawner`), **no command/event
  layer, no RNG streams, no containers/inventory, no transfer transactions, no save/load.**
- Records carry only `Id / DefinitionTag / DisplayNameKey / Transform / StableWorldEntityKey /
  Status` — **no owner, container, route, or cargo.** The registry is currently *re-derived from
  placed Actors each session* — the inverse of the PRD's persistence promise.
- There is **no game loop, no goal, no threat, no win/lose.**

**Why it is "not amazing yet"** is the subject of [`phase-1.5-hardening-backlog.md`](phase-1.5-hardening-backlog.md)
(dark play-camera, per-instance selection-feedback stopgap, no hover, no outline, debug-grade HUD,
flat facades, inherited −45° drag-scroll bug, uncommitted buildout, template cruft).

**The PRD's locked gate.** The **Living Cargo POC** (PRD §35–36, AC-01…AC-16) *"must pass before
tactical combat or full city production"* (§42). The roadmap below drives to that gate first.

---

## 2. Strategy — rewrite-proof sequencing, two tracks, and the corrected Phase-2 rails

### 2.1 Two interleaved tracks (the user wants *both* "a real game" and "an amazing shell")

Do **not** do all hardening first (it delays the rewrite-proofing seams), and do **not** do all
sim-work first (the shell stays ugly). Run two tracks:

- **Track A — Sim spine:** Phase 2 onward (this document).
- **Track B — Amazing shell:** the *presentation-only* hardening backlog. None of it touches
  authority/records, so it runs fully in parallel with Track A with no merge contention.

The first place the tracks **merge** is the **First Playable Loop** (§3, milestone inside Phase 4):
the now-beautiful shell renders the first watched delivery.

### 2.2 Do these hardening *seams* first (each < 1 day) — they rewrite-proof Phase 2

Before any Phase-2 epic (these are in the hardening backlog but are ordering-critical here):
1. **Commit the P1-001…P1-013 buildout** (currently uncommitted on one commit — standing risk).
2. **Serialize the id allocator** (`H-5.3`) — establishes the serialization-contract pattern.
3. **Module-extraction readiness audit** (`H-5.5`) — `sentinal.Build.cs` has **no** inter-folder
   dependency enforcement today (Simulation/World/UI are flat include paths in ONE module), so
   catch cross-layer back-references while the surface is tiny.
4. **Consolidate the duplicate kind enums** (`H-5.2`) — `ESntEntityKind` /
   `ESntWorldEntityKind` / unused `ESntEntityStatus` before Phase 2 builds on them.
5. **Record-update seam** (`H-5.1`) — ship it **internal/friend-only**, *not* public on the
   facade, so Phase-2's dispatcher (Epic 2.2) wires to the *same* seam rather than racing a
   public mutator (a public one would be a rail violation the moment commands land).

### 2.3 Phase-2 rails (moved EARLY by the adversarial review — do not defer to Phase 5)

The single biggest ordering risk is authoring every registry with **no serialization contract** and
**no determinism guard**, then retrofitting both across the whole codebase at Phase 5. Prevent it:

- **Serialization contract as a Phase-2 rail.** Every registry is born with a
  `SerializeSnapshot(FArchive&)` + version tag from day one. Defer only the *save-file
  orchestration* (atomic write, migration framework) to its own later epic.
- **Minimal determinism-hash harness in Phase 2.** Hash clock+ledger+registries after N steps;
  assert run-to-run identical; grow the hashed surface per phase. This is the only automated guard
  that a handler used `rand()` or `DeltaSeconds` — the hardest class of bug to find late.
- **RNG streams land adjacent to the clock** (front of Phase 2), so every command handler built
  afterward already has named streams (PRD §27.9).
- **Threading / off-game-thread policy ADR in Phase 2** (PRD §27.19). §28.2's sim budget
  (≤4 ms avg @ 100k records) is unreachable on the game thread alone; deciding threading *after*
  services exist forces a re-entrancy retrofit. Decide the *policy* now even if implementation lags.
- **Definition-ID / GameplayTag validation seam** (PRD §27.12–13) before recipes/storylets
  reference definitions. Records already carry `DefinitionTag` with no validator.
- **Visibility-classification *enforcement*** is named now and built in Epic 6.2 — a query-time
  filter (with a test that a player-scope query cannot return ground-truth-only events), not just a
  field on the event (PRD §27.10, §18.1, locked constraint: ground truth stays separate).
- **Reason-code registry** is a concrete deliverable of Epic 2.2.1 (every rejection reason a stable
  code UI/tests bind to), not a side-effect.

### 2.4 The cross-cutting rail honored by every task below (stated once)

`Snt`/`SNT` prefix; all player-facing text is `FText`/string-table keys (records carry `*Key`
`FName`s, never literals); one headless `IMPLEMENT_SIMPLE_AUTOMATION_TEST` smoke test per new C++
logic unit (`-nullrhi`, `Automation RunTests Sentinal`); no engine upgrade; no un-ADR'd plugin
enablement; **no task may make an Actor/UObject authoritative, create a UObject/Actor per stored
item, or mutate a registry array outside a transaction service**; "works in PIE" is never Done
(compile + tests + invariant audit clean).

---

## 3. The phased epic roadmap

Task IDs are `<epic>.<n>`. "ADR" column flags where an Architecture Decision Record is required.
Per-task scope/DoD detail lives in the workflow analysis; this is the ordered backlog skeleton.

### PHASE 2 — The Simulation Engine (clock, RNG, commands, events) — *no player feature ships; the registry becomes mutable in an audited way for the first time*

| Epic | Tasks | Introduces | ADR |
|---|---|---|---|
| **2.1 Deterministic fixed-step clock** | `FSntSimClock` (signed 64-bit ticks, 100 ms quantum from config, render-delta→whole-ticks accumulator); advance hook on `USntSimulationSubsystem`; pause/speed state; HUD clock/speed binding (read-only + dev setter); `Snt.Sim.*` console cmds | Time axis; pause/multi-speed | ADR-0002 covers |
| **2.1b Named RNG streams** *(pulled to front)* | `FSntRngStreams` (campaign-seed + context-keyed `FRandomStream`, serializable state) | Deterministic randomness | ADR-0002 covers |
| **2.2 Command→Event bus + typed ledger** | `FSntCommand` + `ESntCommandResult` + **reason-code registry**; `USntCommandDispatcher` (fixed per-step order §27.8); `FSntEvent` + append-only `FSntEventLedger` (correlation/causation, visibility class); first registry-mutation command (`FSntSetEntityStatusCommand` → wires to the **internal** seam from `H-5.1`); ledger query + `Snt.Sim.AuditAll` skeleton | CQRS boundary; immutable ledger | **NEW ADR-0010** (command order + reason-code registry) |
| **2.3 Phase-2 rails** *(new, from review)* | Per-registry `SerializeSnapshot` convention + version tag; minimal determinism-hash harness (hash after N steps, run-to-run identical); definition-ID/tag-validation seam; **threading-policy ADR** | Rewrite-proofing | **NEW ADR-0011** (threading policy) |

> **Phase 2 ships as:** an empty city that ticks deterministically, can be paused/sped, whose every
> state change is an auditable command→event, every registry is born serializable, and a determinism
> hash guards against `rand()`/`DeltaSeconds`. The P1 city still loads identically.

### PHASE 3 — Physical Continuity Core (containers, transactions, items, lots) — *the product's defining promise made real*

| Epic | Tasks | Introduces | ADR |
|---|---|---|---|
| **3.1 Containers & transfer-transaction service** | `FSntContainer` + registry (capacity/owner/location/contents/reservation); `FSntTransferOrder` state machine (§12.6 `Requested→…→Committed` + failures); `USntTransferService` (sole mutation gateway); capacity & reservation invariants into `Snt.Sim.AuditAll`; container inspector | Inventory/container model; atomic ledgered transfers | — |
| **3.2 Unique items, cargo lots & provenance** | `FSntItemRecord` + registry (serial/manufacturer/batch/owner-vs-possessor); `FSntCargoLotRecord` + split/merge-with-lineage; one-location invariant; provenance query service; item/provenance inspector | Persistent items/lots; provenance | — |
| **3.3 Generic representation-tier system** *(new, from review — §12.3/§27.17 apply to buildings/items/lots, not just vehicles)* | Shared promote/demote machinery that preserves id/contents/condition/ownership; the §12.7 *visible-cargo* promotion (opening a truck promotes its 200 rifles); **mandatory promote/demote round-trip test** | Tiered representation (all entity classes) | — |

> **Phase 3 ships as:** debug-spawn a crate of serial-numbered rifles, move them factory→truck
> through an audited transfer with no teleportation, and trace any rifle's history. The heart of the
> product promise, testable in isolation.

### PHASE 4 — Routes, vehicles & shipments (the cargo travels) — *contains the FIRST PLAYABLE LOOP*

| Epic | Tasks | Introduces | ADR |
|---|---|---|---|
| **4.1 Project road graph & route planning** | `FSntRoadNode`/`FSntRoadEdge` + registry (stable ids, authored from `LVL_City`); route planner (A*/Dijkstra, §40.1 cost); `FSntBlockRoadEdgeCommand` (route-version bump); road-graph overlay + edge inspector | Strategic road graph (NavMesh-independent); blockage | ADR-0004 stays Proposed until ZoneGraph |
| **4.2 Vehicle representation bridge & strategic movement** | Extend `FSntVehicleRecord` with route/edge-progress/mission/cargo refs; strategic movement processor (fixed-step edge progress); `USntVehicleRepresentationBridge` (tiers 0–3 — *decomposed*: tier-select / init-from-record / write-back-approved-only / **mandatory round-trip test** asserting strategic progress is independent of Actor transform); NavMesh adapter for hero-tier last-mile (reuse `AStrategyUnit` path, Actor tracks progress not the reverse); reroute sequence | Vehicle missions; representation tiers; replaces the P1-011 roam loop | — |
| **4.3 Shipments & logistics lifecycle** | `FSntShipmentRecord` + lifecycle; handling/loading requirements (valid access point + capacity + permission + timer); shipment↔vehicle binding (real manifest = item ids); shipment inspector + city feed | Shipment lifecycle; physical loading | — |

> ### ⭐ FIRST PLAYABLE LOOP — "One Watched Delivery" (milestone inside Phase 4)
> The smallest genuinely playable loop — **much smaller than the full POC gate**. Epic path:
> `2.1 → minimal 2.2 → 3.1 → 3.2.1+3.2.4 → 4.1 → 4.2.1+4.2.2 → 4.3.2 → 6.1.4 (scripted block cmd only)`.
> - **Goal:** get one crate of debug-spawned serial rifles factory→truck→armory, watchable on the
>   map, inspectable end-to-end (provenance answers "where did it come from?").
> - **Threat:** the scripted `Snt.Incident.TriggerInterdiction` blocks the bridge mid-trip; the truck
>   reroutes or waits-with-reason.
> - **Win/lose read:** crate arrives at the armory (win) vs. route deadlocks, shipment stuck (lose).
>
> Excludes production recipes, pricing, factions/belief, save, and incident *records* — those upgrade
> this loop into the full POC gate. **This is the first demoable result; do not delay it to Phase 6.**

### PHASE 5 — Production, economy & the first chain (closes the full POC gate)

| Epic | Tasks | Introduces | ADR |
|---|---|---|---|
| **5.1 Building modules & capability** | `FSntBuildingModule` state machine; capability formula (`Base×Condition×Utility×Labor×Access×Security`, each zero → named blocker); service capacities (labor/power); capability inspector | Functional buildings | — |
| **5.2 Production / manufacturing jobs** | `FSntRecipe` definition asset; `FSntProductionJob` state machine (`WaitingInputs` names the missing lot — AC-07); output via transfer into a real container; packing job (no rifle in two containers — AC-02); production inspector + blocked-job feed | Recipe-driven production | — |
| **5.3 Money, orders & explainable pricing** | `FSntAccount` + paired debit/credit entries; `FSntOrderRecord` lifecycle; pricing model (bounded multipliers, scarcity ceiling — AC-08); price-breakdown UI; off-map imports/emergency stockpile (deadlock prevention) | Money continuity; orders; pricing | — |
| **5.4 Save-file orchestration** *(split from the monolith save epic)* | Save snapshot writer (atomic temp→replace; persists allocator `NextRaw`; uses the Phase-2 per-registry `SerializeSnapshot`); save loader + post-load `Snt.Sim.AuditAll`; schema-migration framework | Save/load; migration | **NEW ADR-0012** (save schema v1 + migration policy) |
| **5.5 POC stress & determinism** *(split out)* | §28.4 stress harness (50k records / 2k distant vehicles / 10k transfers / save round-trip); grow the Phase-2 determinism hash to full-state checkpoints (AC-13) | Capacity & determinism proof | — |

> **Phases 2–5 + a thin slice of 6 = the Living Cargo POC gate (AC-01…AC-16).** Nothing in Phases
> 7–10 starts in earnest until the gate is green (§42).

### PHASE 6 — Incidents, truth & the first autonomous agents (the POC's consequence layer)

| Epic | Tasks | Introduces | ADR |
|---|---|---|---|
| **6.1 Incidents, damage & reconstruction** | `FSntIncidentRecord` (causal event refs, losses); damage → module state (Chaos is short-lived representation only); reconstruction logistics (repair needs real material shipped/consumed — AC-11); scripted interdiction test command (AC-09); incident inspector + causal timeline | Incident system; damage-as-state | — |
| **6.2a Truth/evidence/relationship substrate** *(split)* | `FSntEvidenceRecord` (reliability/authenticity/custody/known-by); perceived-attribution model (§40.6 confidence); `FSntRelationshipState` (multi-axis, bounded accumulation); **visibility-filtered query API + test** (player scope can't read ground-truth-only) | Ground-truth/belief split; evidence | — |
| **6.2b Minimal 2-faction reaction** *(thin slice)* | City + one faction react to *known evidence* via utility-scored authored goals (debug lists considered actions); faction & evidence inspector | First reacting factions | **no LLM** (§16.5) |

> **Phases 2–6 = the green POC gate.** Goal (keep rifles flowing), threat (bridge interdiction +
> module damage), win/lose read (chain recovers / government turns on you).

### PHASE 7 — Living District vertical slice (PRD M2) — *Mass/ZoneGraph/SmartObjects ADR trigger fires HERE*

| Epic | Tasks | Introduces | ADR |
|---|---|---|---|
| **7.1 Multiple chains & faction macro-AI** | Faction state/budgets/goals (utility scoring, cooldowns, known-info gating — **no runtime generative model**, §16.5); faction decision tick; 4–6 interlocking chains (content); faction debug view (utility breakdown) | Faction macro-AI; multi-chain economy | — |
| **7.2 Mass/ZoneGraph traffic & SmartObject bays** | Enable Mass+ZoneGraph behind an adapter (NavMesh stays fallback); ZoneGraph↔stable-edge mapping; Mass tier-1 visible traffic (representation cache, write-back approved-only, 400 visible vehicles in budget); SmartObject bay reservations (sync through transfer-service reservation, not SmartObject state) | Mass (tier-1), ZoneGraph, SmartObjects — all representation-only | **NEW ADR-0013** (Mass), **ratify ADR-0004** (ZoneGraph), **NEW ADR-0014** (SmartObjects) |
| **7.3 Citizens, services & district health** | Household cohorts (no UObject per citizen); important-people registry; district metrics (public order/coverage); district/city overview UI | Cohort population; service capacities | — |
| **7.4 Module extraction & UI/causality hardening** | Extract `SentinalSimulation` / `SentinalWorld` / `SentinalUI` from the monolith (cheap *iff* `H-5.5` kept boundaries clean); causality "Why?" UI (ledger walk); seven primary screens (§25); notifications + accessibility baseline | Module split; causality UI | ADR-0006 anticipated |

> **Trigger note:** Phases 2–6 use **NavMesh+EQS only** (tens of vehicles). The Mass/ZoneGraph/
> SmartObjects ADRs fire at **M2 district scale** (§28.3: 400 visible vehicles, contended bays) —
> never before, always behind an adapter with NavMesh as documented fallback (§27.15). World
> Partition stays deferred (ADR-0008) until Phase 10.

### PHASE 8 — Crisis Simulation Alpha (PRD M3): infiltration, politics, story

| Epic | Tasks | ADR |
|---|---|---|
| **8.1 Politics & legal authority** | Political-action commands (funding/emergency budget/closures/search/seizure); player mandate (bounded, behavior-driven, *recoverable decline not surprise game-over*); consequence uses *perceived* attribution; politics & authored-template news UI (no runtime LLM) | — |
| **8.2 Alien infiltration** | Infiltration stages on people/buildings/orgs; compromise effects via the *same* command/transaction APIs (no teleport/override); detection via anomalies/evidence (no omniscient scanner); collaboration-vs-compromise; known-intel-only overlay | — |
| **8.3 Investigations & player organization** | `FSntInvestigationCase` (evidence→attribution confidence); org base/armory/fleet (records, not Actor state); procurement+funding; research seam; organization UI | — |
| **8.4 Story Director** | Storylet definition assets; director acts **via commands only** (cannot mutate beliefs/inventory directly — asserted); pressure budget/cooldowns; authored-template text (no runtime LLM) | — |

### PHASE 9 — Real-time combat integration (PRD M4) — *locked to land AFTER the POC gate (§42)*

| Epic | Tasks | ADR |
|---|---|---|
| **9.1 RTS combat core** | Squad selection + order queue + tactical pause (stops the *same* sim clock; orders drain through the *same* dispatcher — not a second tick); deterministic resolution (LoS/cover/suppression, named RNG); ammo/weapons = persistent items consumed via transactions; StateTree agent behavior *(if used)* | **NEW ADR-0015** (StateTree) if enabled |
| **9.2 Combat → city write-back** | Casualties→cohorts/hospitals; recovered artifacts→evidence + witnesses; seized cargo→org armory (transfer); battle outcomes→relationship axes + mandate | — |

### PHASE 10 — Full-City Alpha (M5) & Release Readiness (M6)

| Epic | Tasks | ADR |
|---|---|---|
| **10.1 Metropolis scale-out** | 4–6 districts / 80–150 buildings / 10–14 factions; full-capacity perf at §28 budgets; World Partition/HLOD *only if re-profiling justifies* (P1-013 showed ~3× headroom at shell scale); PCG dressing *(if used, identity-preserving)* | **NEW ADR-0016** (World Partition) if justified; **NEW ADR-0017** (PCG) if used |
| **10.2 Campaign arc, endgame & long-soak** | Covert→open escalation; win/lose conditions (failure = recoverable decline then irreversible alien control/collapse/charter-loss; win = invasion resolved); save-migration suite; §29.1 long-campaign soak | — |
| **10.3 Release readiness** | Localization (zero literal UI strings — audit); full accessibility (§6.4); audio pass; packaged Windows build validation (POC+campaign smoke in a real build, not PIE — AC-15); balance/optimization/QA | — |

---

## 4. ADR trigger summary (the only places engine features turn on)

| ADR | What | Fires at | Condition |
|---|---|---|---|
| **0010** (new) | Command-processing order + reason-code registry | Epic 2.2 | If concrete order deviates from §27.8 |
| **0011** (new) | Threading / off-game-thread policy | Phase 2 | Sim budget unreachable single-threaded (§28.2) |
| **0012** (new) | Save schema v1 + migration policy | Epic 5.4 | ADR-0003 anticipated; ratify the format |
| **0013** (new) | Mass / MassGameplay (representation tier 1) | Epic 7.2 | M2 visible-traffic budget (§28.3: 400 vehicles) |
| **0004** (ratify) | ZoneGraph ↔ stable road-edge mapping | Epic 7.2 | Same M2 trigger |
| **0014** (new) | SmartObjects for bay reservations | Epic 7.2 | Contended loading bays |
| **0015** (new) | StateTree for combat agent behavior | Epic 9.1 | Only if combat behavior uses it |
| **0016** (new) | World Partition / HLOD | Epic 10.1 | Metropolis scale *and* profiling justifies |
| **0017** (new) | PCG procedural dressing | Epic 10.1 | Only if used; must preserve entity identity |

## 5. Milestone map (to PRD §34)

- **POC gate (Living Cargo)** = Phases 2–5 + 6.1 + 6.2b. *Must be green before Phases 7–10.*
- **First Playable Loop** = a Phase-4 subset (§3) — the first demoable result, well before the gate.
- **M2 Living District** = Phase 7. **M3 Crisis Alpha** = Phase 8. **M4 Combat** = Phase 9.
- **M5 Full-City + M6 Release** = Phase 10.

## 6. Why this order is rewrite-proof

Every epic adds a *new* registry/service behind the existing command→event boundary; no task ever
returns a mutable registry handle or makes an Actor authoritative. The clock+RNG+command+event
spine (Phase 2) lands first so every later mutation is born audited; the **serialization contract +
determinism hash are Phase-2 rails** (not a Phase-5 retrofit); containers/transfers (Phase 3) land
before anything moves; save-file orchestration (5.4) lands after the registries it serializes but
before M2 scale. The first task touching the existing code's one real gap is Epic 2.2's first
mutation command — reachable *only* through dispatch, closing the write-once gap without ever
exposing a mutable handle.
