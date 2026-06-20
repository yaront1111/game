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
  `M_FlatCol` (district/zone color), `TopDown/MI_Colorway`.
- Selection/placement feedback: `SM_CursorMesh`, `M_Cursor`/`MI_Cursor_Red`, `M_Glow`,
  `M_SimpleGlow`, `M_DitherStrategy`, `FX_Cursor_Success/Failure`.

**Defer / likely remove (tracked, not ad-hoc):**
- The **TwinStick** variant (`Variant_TwinStick/*` code + content) — not relevant.
- The **TopDown character/combat** bits and `sentinalCharacter` (city game uses no player
  avatar). Keep the *base* `sentinalGameMode/PlayerController` scaffolding for now.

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

Module-wise, Phase 1 stays small: add `SentinalCore`; keep the existing `sentinal` module as
the presentation/game layer (camera, controller, HUD, city Actors). Folder boundaries are
kept so `SentinalSimulation`/`SentinalWorld`/`SentinalUI` can be extracted later without
churn (PRD §27.2 allows a combined bootstrap as long as boundaries are preserved).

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
- **District identity through color:** use `M_FlatCol`/`MI_Colorway` to give 3–4 districts
  distinct accent colors (PRD §7.2: faction/function identity through color & silhouette).
- **Layered verticality:** the PRD's "dense, vertical, retro-future" city — stagger building
  heights, add a couple of elevated road segments / overpasses with `SM_Ramp`.
- **Selection feedback that feels good:** `M_Glow`/decal outline on hover & selection;
  `FX_Cursor_Success/Failure` for action feedback.
- **One good lighting setup:** a clean daytime key + sky, readable shadows. Keep Substrate/RT
  on for fidelity but gate behind a **scalability/perf check** (see P1-013) — a whole-city
  view is the stress case, not a single hero prop.
- **Greybox ≠ ugly:** consistent grid scale, aligned blocks, intentional negative space
  (plazas, parks via flat colored planes). The city should read as *designed* even in grey.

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
| **P1-008** | **`LVL_City` map**: lay out 3–4 color-identified districts, ~10–12 buildings, road network, daytime lighting + sky; set as editor/startup map. Decide World Partition (likely *defer* for a small map). | P1-007 | SNT-700 | P1-AC-6. |
| **P1-009** | **HUD shell**: `ASntCityHUD` (from `AStrategyHUD`) + `WBP_CityHUD` — clock/speed/credits/alerts placeholders + selected-entity summary panel. | P1-005 | SNT-600 | P1-AC-5. |
| **P1-010** | **Building inspector** (read-only): a view-model that reads `FSntBuildingRecord` and binds to a `WBP_BuildingInspector`. No registry mutation from UI. | P1-006, P1-009 | SNT-601/602 (subset) | P1-AC-3 (buildings). |
| **P1-011** | **`ASntVehicle`** + vehicle record; an ambient-traffic spawner driving 2–3 vehicles along NavMesh/EQS routes (reuse `AStrategyUnit` movement). Vehicle is selectable + inspectable. | P1-005, P1-006 | SNT-302/308 (subset) | P1-AC-4, P1-AC-7 (vehicles). |
| **P1-012** | **Look polish pass**: hover/selection outline, cursor feedback wiring, district signage placeholders, negative-space (parks/plazas), camera framing. | P1-008, P1-005 | — | City reads as designed; selection feels good. |
| **P1-013** | **Perf/scalability check**: profile whole-city camera with Substrate/RT; set scalability defaults; evaluate HLOD; confirm acceptable PIE frame rate. | P1-008, P1-011 | §28 (subset) | Documented frame-time on dev machine; no runaway cost. |
| **P1-014** | **Smoke tests + Phase-1 review**: automation smoke test for `FSntEntityId` + registry binding; manual checklist vs §6; capture screenshots. | P1-006, P1-011 | SNT-002 | P1-AC-8; all §6 criteria checked. |

> When driving these via the Moe board, create one epic ("Phase 1 — Living City Shell") and
> one task per row, with the `dep` column as `blockedBy`. Keep each task to a small, reviewable
> diff; compile + smoke-test before marking done.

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
