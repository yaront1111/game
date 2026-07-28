# Phase 1 — Living City Shell

> Status: **Active** · Owner: project lead · Engine: UE 5.8 · Predecessor: project bootstrap (template) · Successor: Phase 2 (Living Cargo systems on top of the shell)

The playable, **good-looking greybox city** + the interaction **"plumbing"** (camera,
selection, HUD) that everything else is built on top of — with the **city's look treated as
a first-class concern from day one**.

This is a deliberate sequencing choice that inverts the PRD's "foundation-first" order
(PRD §38/§45). The rationale, the guardrails, and the one rule that keeps it from breaking
the PRD's locked authority model are recorded in **[ADR-0006](ADR/0006-phase-1-city-shell-first-sequencing.md)**.
Read that ADR before starting implementation.

---

## 1. Why this phase, why now

The PRD's value proposition is a *living city*. The fastest way to (a) validate the camera
and interaction feel, (b) get a motivating visual target on screen, and (c) create a real
stage for the cargo/production/faction systems to inhabit, is to build the **city shell**
first: a navigable, attractive, selectable greybox metropolis.

The risk the PRD warns about (PRD §38: *"Do not begin with city art… they can demonstrate
activity while hiding a broken authority model"*) is **mitigated, not ignored**, by one
non-negotiable rule (see §4): the shell's visible buildings and vehicles are **representations
bound to simulation records**, never the authority themselves. We pay a small scaffolding cost
now to avoid a re-architecture later.

## 2. Goals & non-goals

**Phase 1 is done when a player can:**

1. Fly around a believable greybox city — **pan, rotate, zoom, edge-scroll**, smoothly.
2. **Select** any building or vehicle (single-click and box-select), with clear visual
   feedback, and see a **read-only inspector** of what it is and basic state.
3. Watch a few **ambient vehicles** drive real routes through the streets.
4. Read an **always-visible HUD** shell: clock/speed (placeholder), credits (placeholder),
   alert count (placeholder), selected-entity summary.
5. Do all of the above against a city that **already looks like a place** (districts,
   roads, massing, color identity, readable isometric lighting).

And under the hood:

6. Every selectable building/vehicle has a stable **`FSntEntityId`** and lives in a thin
   **registry**; its Actor is a representation bound via a world-binding component.

**Non-goals for Phase 1** (these come later, per the PRD): cargo/inventory transactions,
production, shipments/logistics, factions & relationships, incidents/evidence, economy/pricing,
save/load of sim state, alien infiltration, combat, final art, Mass crowds, full utility
networks. Keep them out — Phase 1 builds the *stage*, not the play.

## 3. What we reuse (and what we don't)

Grounded in the template survey. **Extend, don't reinvent.**

**Reuse / extend (Strategy variant):**
- `AStrategyPawn` — orthographic camera + `FloatingPawnMovement` + `SetZoomModifier()`
  (OrthoWidth 1000–2500). Base for the city camera.
- `AStrategyPlayerController` — Enhanced Input wiring; `DoSelectCommand` (click, overlap
  trace, radius 250, shift-additive); `SelectHold*` box-select via HUD;
  `DoCameraDragScrollCommand`; `ZoomCamera` (clamped). Base for city input/selection.
- `AStrategyHUD` — `DrawRect` marquee + `GetActorsInSelectionRectangle` + world-space
  selected-entity overlays via `ProjectWorldLocationToScreen`.
- `AStrategyUnit` + `EnvQueryContext_MoveGoal` — EQS + NavMesh movement with an
  `OnMoveCompleted` delegate. Base for ambient vehicles.
- Input assets: `IMC_Strategy_Mouse`, `IA_Strategy_MoveCamera/Zoom/ResetCamera`,
  `IA_Strategy_SelectClick/SelectClickAdditive/SelectHold/SelectAllDoubleClick`.

**Reuse (content / look kit):**
- `LevelPrototyping/Meshes`: `SM_Cube`, `SM_ChamferCube`, `SM_Cylinder`,
  `SM_QuarterCylinder(Outer)`, `SM_Plane`, `SM_Ramp` — city massing & roads.
- `LevelPrototyping/Materials`: `M_PrototypeGrid` + `MI_PrototypeGrid_Gray/_TopDark/_Round`,
  `M_FlatCol` (district/zone color), `MI_DefaultColorway` (default accent colorway).
- Selection/placement feedback: `SM_CursorMesh`, `M_Cursor`/`MI_Cursor_Red`,
  `M_SimpleGlow`, `M_DitherStrategy`, `FX_Cursor_Success/Failure`.

**Defer / likely remove (tracked, not ad-hoc):**
- The **TwinStick** variant (`Variant_TwinStick/*` code + content) — not relevant.
- The **TopDown character/combat** bits and `sentinalCharacter` (city game uses no player
  avatar). Keep the *base* `sentinalGameMode/PlayerController` scaffolding for now.
  See ADR-0007 for the quarantine decision and reversible removal plan.

**Available but intentionally NOT enabled yet:** MassEntity/MassGameplay/MassAI, ZoneGraph,
SmartObjects, PCG. They are the right tools for *later* (traffic crowds, lane graph, loading
bays, procedural dressing) and each enabling step deserves its own ADR. Phase 1 ambient
traffic uses plain NavMesh + EQS (already wired) to stay cheap and dependency-light.

## 4. Architecture — the one rule that keeps us PRD-safe

> **Visible city objects are representations bound to authoritative records. An Actor never
> owns persistent state.**

Concretely, Phase 1 introduces the *minimum* authority-safe scaffolding:

- **`SentinalCore` module** — `FSntEntityId` (compact `uint64`, 0 = invalid, unique, never
  reused; equality/hash/serialize) and shared enums/types. (PRD §27.5, §39.1; a subset of
  SNT-004.)
- **A thin building/vehicle registry** (plain C++ structs in arrays, indexed by id — *not*
  one UObject per record) holding `FSntBuildingRecord` / `FSntVehicleRecord` with id,
  definition tag, display-name key, world transform/binding key, and a small status. This is
  a deliberately tiny seed of the PRD's registries (PRD §27.6) — enough to prove the binding
  pattern, not the full simulation.
- **`USntWorldBindingComponent`** on each city Actor (PRD §27.14): carries a
  `StableWorldEntityKey` and the runtime `FSntEntityId`; on spawn/stream-in it *queries* its
  record and applies presentation; it does **not** store gameplay state.
- **Selection / camera / HUD are pure presentation** — perfectly fine to live as Actors,
  PlayerController, and HUD widgets. They *read* records and (later) *submit commands*; they
  never mutate registry state directly.

Module-wise: there are **two** modules today — `SentinalCore` (Core + CoreUObject) and the existing
`sentinal` presentation/game layer (camera, controller, HUD, city Actors). Within `sentinal`, the
`Simulation`/`World`/`UI`/`Selection` folder boundaries are an **unenforced convention** (one flat
include path) verified by the H-5.5 include-direction audit, not a build-graph guarantee — so
`SentinalSimulation`/`SentinalWorld`/`SentinalUI` can still be extracted later without churn (PRD §27.2).

```
Representation (Actors/HUD/Input)  --reads-->  Records (SentinalCore ids + thin registry)
        ASntBuilding ---- USntWorldBindingComponent ----> FSntBuildingRecord
        ASntVehicle  ---- USntWorldBindingComponent ----> FSntVehicleRecord
   (camera/selection/HUD never write records; later they submit Commands)
```

## 5. City "look" — first-class from the start

The look is a goal, not a polish afterthought. Guiding choices for the greybox:

- **Readable isometric massing:** city blocks as extruded `SM_Cube`/`SM_ChamferCube`,
  varied heights; roads as `SM_Plane` strips with `MI_PrototypeGrid_Gray`; building tops with
  `MI_PrototypeGrid_TopDark` for silhouette clarity from the strategic camera.
- **District identity through color:** use `M_FlatCol`/`MI_DefaultColorway` to give 3–4 districts
  distinct accent colors (PRD §7.2: faction/function identity through color & silhouette).
- **Layered verticality:** the PRD's "dense, vertical, retro-future" city — stagger building
  heights, add a couple of elevated road segments / overpasses with `SM_Ramp`.
- **Selection feedback that feels good:** `M_SimpleGlow`/decal outline on hover & selection;
  `FX_Cursor_Success/Failure` for action feedback.
- **One good lighting setup:** a clean daytime key + sky, readable shadows. Keep Substrate/RT
  on for fidelity but gate behind a **scalability/perf check** (see P1-013) — a whole-city
  view is the stress case, not a single hero prop.
- **Greybox ≠ ugly:** consistent grid scale, aligned blocks, intentional negative space
  (plazas, parks via flat colored planes). The city should read as *designed* even in grey.
- **World Partition deferred for the small Phase-1 map:** `LVL_City` stays a standard
  non-World-Partition level; revisit streaming/HLOD when the city grows past this shell
  (ADR-0008).

### P1-007 CityKit conventions

The reusable kit lives under `Content/Sentinal/CityKit/Blueprints/` and is intentionally
presentation-only.

- **Grid module:** `100 uu`, derived from the measured `SM_Cube` 100 uu footprint and
  `MI_PrototypeGrid_Gray`'s `Grid Size = 100`. All kit dimensions are integer multiples of
  this module so P1-008 map layout can snap blocks edge-to-edge.
- **Pivot/origin:** every kit Blueprint Actor uses footprint-center at ground `Z=0` as its
  origin. Visible geometry is seated on `Z=0` and extends upward only. Source mesh pivots are
  normalized per component (`SM_Cube`/`SM_Ramp` are min-corner assets; `SM_Plane` and
  `SM_ChamferCube` are centered).
- **Prefab set:** `BP_CityBlock_Low` (300×300×200 uu), `BP_CityBlock_Mid` (400×400×500 uu),
  `BP_CityBlock_High` (500×500×800 uu), `BP_RoadTile` (500×100 uu), `BP_PlazaTile`
  (500×500 uu), and `BP_Ramp` (300×100×100 uu).
- **Material scheme:** facades/ramps/roads use `MI_PrototypeGrid_Gray`; building top caps use
  `MI_PrototypeGrid_TopDark`; district/plaza accent components use `MI_DefaultColorway`
  (parented to `M_FlatCol`) and can be overridden per placed instance/district.
- **Future building seam:** massing prefabs include a top-center `BuildingMount`
  `SceneComponent` where a later `ASntBuilding` + `USntWorldBindingComponent` representation
  can be attached/bound. The kit itself never owns simulation state, inventory, labels, or a
  persistent id.

## 6. Acceptance criteria

| # | Criterion |
|---|---|
| P1-AC-1 | Camera pans (WASD + drag), **rotates**, zooms (wheel + keys), and **edge-scrolls**, smoothly (damped), within sane bounds; reset works. |
| P1-AC-2 | Single-click selects exactly one building/vehicle; box-select selects multiple; shift adds; clear visual feedback; deselect works. Buildings and vehicles share a selectable base — selection is **not** limited to `AStrategyUnit`. |
| P1-AC-3 | A selected entity shows a read-only inspector panel (name, type, id in debug, basic status). Values come from the **record**, not the Actor. |
| P1-AC-4 | At least 2–3 ambient vehicles drive valid routes through the streets without stalling. |
| P1-AC-5 | HUD shell always visible: clock/speed (placeholder), credits (placeholder), alert count (placeholder), selected-entity summary. |
| P1-AC-6 | The city map reads as a believable place: ≥ ~10–12 building masses across 3–4 color-identified districts, roads, daytime lighting. Screenshot-worthy in grey. |
| P1-AC-7 | Every selectable building/vehicle has a stable `FSntEntityId` and a registry record; its Actor binds via `USntWorldBindingComponent`. No Actor owns persistent state. |
| P1-AC-8 | `sentinalEditor` target compiles clean (Development Win64); any new C++ logic has at least a smoke automation test; the scene runs in PIE at an acceptable frame rate on the dev machine. |

## 7. Task breakdown (Moe-ready)

IDs are Phase-1-local (`P1-0xx`); the **PRD ref** column maps to the PRD backlog (§37) where a
task is a scoped subset. Sequence top-to-bottom; `dep` lists hard prerequisites.

| ID | Task | dep | PRD ref | Acceptance |
|---|---|---|---|---|
| **P1-000** | Init source control: `git init`, UE `.gitignore`, Git-LFS for `*.uasset/*.umap`, exclude `Binaries/Intermediate/Saved/DerivedDataCache`. Build README. | — | SNT-000 | Clean checkout opens & builds; binaries not tracked as text. |
| **P1-001** | Add **`SentinalCore`** module + `FSntEntityId` (uint64, 0=invalid, unique allocator, equality/hash/serialize) + base enums. Regenerate project files; editor target builds. | P1-000 | SNT-001/004 | Ids unique & serializable; smoke test passes. |
| **P1-002** | Decide & document template trim: keep+extend Strategy; quarantine TwinStick + TopDown character/combat behind a tracked removal. Don't break the build. | P1-001 | — | Editor compiles; LVL_City uses Strategy-derived classes only. |
| **P1-003** | **City camera pawn** `ASntCityCameraPawn` extends `AStrategyPawn`: add **rotation**, **edge-scroll**, zoom **damping/lerp**, configurable bounds. | P1-002 | SNT-600 (subset) | P1-AC-1. |
| **P1-004** | **City input**: new `IMC_City_Mouse` (from `IMC_Strategy_Mouse`) + actions for rotate, mouse-wheel zoom, edge-scroll; wire in `ASntCityPlayerController`. | P1-003 | SNT-600 | All camera/selection inputs bound; rebindable-ready. |
| **P1-005** | **Selectable base + selection**: `ISntSelectable` / `ASntSelectableActor`; refactor `DoSelectCommand` + box-select to target it (not `AStrategyUnit`); shift-additive; hover/selection feedback via `M_Glow`. | P1-004 | SNT-601 | P1-AC-2. |
| **P1-006** | **`ASntBuilding`** + **`USntWorldBindingComponent`** + thin **building registry** (`FSntBuildingRecord`); building binds to a record on spawn. | P1-001, P1-005 | SNT-200/202 (subset) | P1-AC-7 (buildings). |
| **P1-007** | **Greybox city block kit**: a handful of reusable building-block Blueprints/meshes (low/mid/high massing, road tile, plaza) using LevelPrototyping meshes + `MI_PrototypeGrid_*`/`M_FlatCol`. | P1-002 | SNT-700 (look subset) | Kit drag-droppable; consistent grid scale. |
| **P1-008** | **`LVL_City` map**: lay out 3–4 color-identified districts, ~10–12 buildings, road network, daytime lighting + sky; set as editor/startup map. World Partition deferred for the small Phase-1 map (ADR-0008). | P1-007 | SNT-700 | P1-AC-6. |
| **P1-009** | **HUD shell**: `ASntCityHUD` (from `AStrategyHUD`) + `WBP_CityHUD` — clock/speed/credits/alerts placeholders + selected-entity summary panel. | P1-005 | SNT-600 | P1-AC-5. |
| **P1-010** | **Building inspector** (read-only): a view-model that reads `FSntBuildingRecord` and binds to a `WBP_BuildingInspector`. No registry mutation from UI. | P1-006, P1-009 | SNT-601/602 (subset) | P1-AC-3 (buildings). |
| **P1-011** | **`ASntVehicle`** + vehicle record; an ambient-traffic spawner driving 2–3 vehicles along NavMesh/EQS routes (reuse `AStrategyUnit` movement). Vehicle is selectable + inspectable. | P1-005, P1-006 | SNT-302/308 (subset) | P1-AC-4, P1-AC-7 (vehicles). |
| **P1-012** | **Look polish pass**: hover/selection outline, cursor feedback wiring, district signage placeholders, negative-space (parks/plazas), camera framing. | P1-008, P1-005 | — | City reads as designed; selection feels good. |
| **P1-013** | **Perf/scalability check**: profile whole-city camera with Substrate/RT; set scalability defaults; evaluate HLOD; confirm acceptable PIE frame rate. | P1-008, P1-011 | §28 (subset) | Documented frame-time on dev machine; no runaway cost. |
| **P1-014** | **Smoke tests + Phase-1 review**: automation smoke test for `FSntEntityId` + registry binding; manual checklist vs §6; capture screenshots. | P1-006, P1-011 | SNT-002 | P1-AC-8; all §6 criteria checked. |

> When driving these via the Moe board, create one epic ("Phase 1 — Living City Shell") and
> one task per row, with the `dep` column as `blockedBy`. Keep each task to a small, reviewable
> diff; compile + smoke-test before marking done.

### P1-010 as-built notes (read-only inspector + UI-text convention)

- **Read-only Query seam:** `USntUIModelSubsystem` (GameInstance subsystem, `Source/sentinal/UI/`)
  exposes `QueryBuildingView(FSntEntityId, FSntBuildingInspectorView&)` — the Query side of the
  future Command → Event model. UI/view-models read building views **only** through this seam;
  they never touch `USntSimulationSubsystem`'s registry arrays, the `ASntBuilding` Actor, or its
  `USntWorldBindingComponent` record. The binding component is used solely for `GetRuntimeId()`
  (the id query key). Command-submission methods attach to this same subsystem in Phase 2 — no rewrite.
- **By-value, no aliasing:** `FSntBuildingInspectorView` (`bValid` + resolved `FText`
  name/type/status/debug-id) is copied per refresh; `USntBuildingInspectorViewModel` retains no
  `FSntBuildingRecord*` across frames and performs no registry write (covered by the
  `Sentinal.UI.BuildingInspectorViewModel.MapsKnownRecord` headless test, including a
  `NumBuildings`-unchanged anti-authority assertion).
- **UI-text convention (established P1-009, reused here):** all HUD/inspector text is `FText`
  resolved from the **`ST_CityHUD`** string table (`/Game/Sentinal/UI/ST_CityHUD`; table id is the
  full object path `…ST_CityHUD.ST_CityHUD`) — records carry a `DisplayNameKey` (a table key, never
  a literal). The resolver (`FSntBuildingInspectorView::ResolveCityHudText`) self-loads the table on
  first use so it resolves in editor/PIE/headless with no hard ref, falling back to an explicit
  `FText` when a key is missing. The human-readable id is **presentation/debug-only** (gated
  `#if !UE_BUILD_SHIPPING`), never a lookup key. P1-011's vehicle inspector should reuse this seam + table.
- **As-built deviation:** the MCP toolsets expose no UMG widget-tree authoring, so
  `WBP_BuildingInspector` is a thin reparent-only Widget Blueprint over a C++-built
  `USntBuildingInspectorWidget` (layout in `RebuildWidget`), embedded into `WBP_CityHUD` from C++.
  This matches the project's C++-defined-content / thin-Blueprint authority model.

### P1-011 as-built notes (ambient vehicles)

- **Pawn-lineage + reused movement:** `ASntVehicle` derives `AStrategyUnit` (a Character), so it
  is AI-possessable and reuses the proven NavMesh+EQS movement (`MoveToLocation` ->
  `AIController->MoveTo` -> `OnMoveCompleted`) and `ISntSelectable` with no new movement code.
  `ASntVehicleSpawner` drives the roam loop: pick a random reachable NavMesh point
  (`UNavigationSystemV1::GetRandomReachablePointInRadius`) and re-issue on `OnMoveCompleted`.
  Because the reused `OnMoveCompleted` does **not** broadcast when the move's EQS returns empty or
  the AI controller is momentarily absent (`AStrategyUnit::OnEQSFinished` returns without starting
  a move), the spawner also runs an **independent stall watchdog** — a repeating timer, *not*
  downstream of `OnMoveCompleted`, that re-issues a goal to any vehicle that stops making progress
  — so a vehicle can never dead-end. It **reuses `EnvQuery_MoveUnitAdditional`** as the roam EQS
  (`EnvQueryContext_MoveGoal` already casts `AStrategyUnit`), so no new EQS asset/context is needed.
- **Spawn on the NavMesh, deferred until it is built:** vehicles spawn on a projected reachable
  NavMesh point (`+SpawnZLift`), deferred from `BeginPlay` and retried until the runtime NavMesh
  has finished building (PIE rebuilds it on load via `bForceRebuildOnLoad`). Spawning at the
  spawner's raw location instead drops the Characters through the world — the spawner has no root
  component, so it reads world origin, which has no floor.
- **LVL_City needs a `NavMeshBoundsVolume`:** ambient traffic requires a navmesh, and LVL_City did
  **not** ship one — added in P1-011 (`NavMeshBoundsVolume_0`, centered, ±200 m XY). Without it
  `GetRandomReachablePointInRadius` always fails and no vehicle spawns or roams. (Arguably a P1-008
  deliverable; flagged for the city-map owner.)
- **Records + one central allocator:** `FSntVehicleRecord` lives in `FSntVehicleRegistry` on the
  GameInstance `USntSimulationSubsystem`, alongside buildings. Both registries draw ids from ONE
  central `FSntEntityIdAllocator` (wired in `Initialize` via `SetSharedAllocator`), so building
  and vehicle ids are globally unique and the inspector seam resolves either kind by id.
  `ASntVehicle` binds via `USntWorldBindingComponent` (`EntityKind = Vehicle`); EndPlay clears the
  runtime id but never unregisters the record. The per-UWorld binding is extractable to a
  `USntWorldRepresentationSubsystem` later.

### P1-012 as-built notes (look polish)

- **District accents = GROUND color-blocking, not building recolor.** The buildings are C++
  instances (`ASntBuilding`/`ASntModularBuilding`) whose mesh materials are re-applied by
  `RebuildVisual`, so an MCP material override on a building does not stick. Instead, district
  identity is a flat colored ground plane per district (`DistrictGround_*`, `/Engine/BasicShapes/Plane`
  + `OverrideMaterials`) using `MI_District_A..F` parented to `MI_Colorway` (`Content/TopDown/MI_Colorway`,
  param "Base Color"). The city has **6** districts (not the doc's "3–4"): a central Downtown core
  + Civic/Commercial/Residential/Industrial quadrants + a Slum corner — each a distinct accent.
  Parks/plazas (`Plaza_*`/`Park_*`, `MI_Plaza`/`MI_Park`) are the same flat-plane technique layered
  on top for negative space.
- **Hover/selection feedback was a dead default.** `ASntSelectableActor`'s `HoverFeedbackMaterial`/
  `SelectionFeedbackMaterial` slots ship EMPTY, so `RefreshFeedbackMaterial()` had nothing to swap.
  P1-012 populated them per-instance on all 147 buildings (`M_SimpleGlow` hover / `M_Cutout` select —
  `M_DitherStrategy` redirects to `M_Cutout`; `M_Glow` is TwinStick-only). This is a **content
  stopgap** — the durable fix is a C++ default in the `ASntBuilding`/`ASntSelectableActor` constructor
  (P1-005/P1-006 owners; a `build_city.py` regen re-spawns buildings with empty slots). Vehicles
  (`ASntVehicle : AStrategyUnit`) use the `BP_UnitSelected`/`Deselected` BP-event path instead, not
  these slots — separate feedback work.
- **Framing:** `PlayerStart_0` at origin (centers the symmetric layout) with yaw −45 (the Strategy
  camera's drag-scroll convention). Camera C++ (OrthoWidth/pitch on `SntCityCameraPawn`, P1-003) is
  untouched.
- **Perf:** the district/park accent MIs + per-building selection-overlay materials add to whole-city
  material complexity under Substrate/RT/Lumen+VSM — flagged for P1-013 (which already baselines
  ~190 FPS mean @ Epic/1080p, so ample headroom). Acceptance screenshots: `Saved/Screenshots/p1012_*`.

## 8. Bridge to the PRD systems (Phase 2+ preview)

Phase 1 deliberately leaves clean seams for the PRD's real systems:
- The thin registry grows into the PRD's authoritative registries (PRD §27.6); records gain
  containers, modules, inventory.
- `USntWorldBindingComponent` already matches the PRD's representation-tier bridge (PRD §27.14,
  §27.17) — vehicles later gain strategic edge/progress + tiered representation.
- Selection/HUD already submit *intents*; Phase 2 routes them through the
  **Command → Event** pipeline and the fixed-step clock (PRD §27.4, §27.7).
- Ambient NavMesh vehicles are later promoted to *purposeful* shipments on a stable strategic
  road graph (PRD §14, §27.16) — at which point ZoneGraph/Mass enablement gets its ADR.

Nothing in Phase 1 should make any of those later steps require a rewrite. If a task seems to,
stop and raise an ADR (PRD §0).
