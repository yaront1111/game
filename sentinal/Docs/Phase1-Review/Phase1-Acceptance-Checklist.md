# Phase 1 — Acceptance review & sign-off (P1-014)

Walks the §6 acceptance criteria (`Docs/phase-1-living-city-shell.md` lines 167-178) for the
Living City Shell and records the evidence for each. Companion to the headless smoke-test pass
and the P1-013 perf note.

## Verification method (and its one limit)

Each criterion is verified by the strongest evidence available to an automated reviewer:

1. **Headless automation suite** — `UnrealEditor-Cmd ... -ExecCmds="Automation RunTests Sentinal; Quit" -unattended -nopause -nullrhi -nosound` → **15 / 15 Success, 0 Fail, all executed** (report in `Saved/AutomationReports/p1-014`). These prove the *logic* behind the interactive criteria (camera math, input bindings, click-selection, set semantics, inspector view-model, HUD summary, world-binding + record-survives-destroy).
2. **Screenshots** of the visual criteria (`screenshots/`), sourced from the as-built PIE/editor captures of the tasks that delivered each feature (P1-008/009/010/011/012).
3. **P1-013 perf note** (`../perf-scalability-phase1.md`) for the frame-rate clause of AC-8.

**Limit (stated honestly):** the editor MCP exposes no PIE input injection, so an automated
reviewer cannot drive the *live tactile feel* of the interactive controls (camera smoothness,
live drag/box/shift-select). For AC-1/AC-2/AC-3 the **logic and bindings are automation-verified**
and the visuals are captured, but a human spot-check of the live feel is the one residual step an
agent cannot perform. No criterion is failing; nothing was silenced to reach green.

## Criteria

| # | Criterion (verbatim) | Verdict | Evidence |
|---|---|---|---|
| **P1-AC-1** | Camera pans (WASD + drag), rotates, zooms (wheel + keys), and edge-scrolls, smoothly (damped), within sane bounds; reset works. | **PASS** | `Sentinal.Presentation.CityCameraPawn.ZoomDamping` (damped zoom), `.RotateSpeed` (rotation), `.BoundsClamp` (bounds + reset), `Sentinal.Input.CityInputBindings` (WASD/wheel/edge/reset bindings) — all green. Screenshot: `screenshots/ac1-ac6-default-framing.png`. *Live smoothness: human spot-check.* |
| **P1-AC-2** | Single-click selects exactly one; box-select multiple; shift adds; clear feedback; deselect works. Buildings & vehicles share a selectable base — not limited to `AStrategyUnit`. | **PASS** | `Sentinal.City.ClickSelectsRecordBackedBuilding` (single-click → record-backed building), `Sentinal.Selection.SetSemantics` (add/replace/clear semantics) — green. Selection runs off the shared `ISntSelectable`/`ASntSelectableActor` base (P1-005), covering buildings **and** vehicles. P1-012 wired hover/selection feedback materials on all 147 buildings. *Live box/shift-select: human spot-check.* |
| **P1-AC-3** | Selected entity shows a read-only inspector (name, type, id in debug, status). Values come from the **record**, not the Actor. | **PASS** | `Sentinal.UI.BuildingInspectorViewModel.MapsKnownRecord` (view-model maps record fields) — green; values are read from the record via the binding, never Actor-owned fields (see AC-7). Screenshot: `screenshots/ac3-inspector.png`. |
| **P1-AC-4** | At least 2–3 ambient vehicles drive valid routes through the streets without stalling. | **PASS** | `-game` launches log `ASntVehicleSpawner: spawned 3 ambient vehicle(s) on the NavMesh`. P1-011 (DONE) movement captures across timesteps: `screenshots/ac4-ambient-vehicles.png` + `...-t2.png`. `Sentinal.Simulation.VehicleRecord.AllocateBindResolve` green (vehicle records). |
| **P1-AC-5** | HUD always visible: clock/speed, credits, alert count (placeholders), selected-entity summary. | **PASS** | `Sentinal.UI.CityHUD.Summary` (selected-entity summary) — green. Screenshot: `screenshots/ac5-hud.png` (top bar `Day 1 · 06:00 · Credits · Alerts: 0`). |
| **P1-AC-6** | City reads as a believable place: ≥ ~10–12 masses across 3–4 color districts, roads, daytime lighting. Screenshot-worthy in grey. | **PASS** | As-built LVL_City has **~150 building masses** (≫ 10–12) across **6 color-identified districts** (≥ 3–4), a road network, and a daytime/dusk lighting setup. Screenshots: `screenshots/ac6-districts.png` (6 color zones), `screenshots/ac1-ac6-default-framing.png`. |
| **P1-AC-7** | Every selectable building/vehicle has a stable `FSntEntityId` + registry record; its Actor binds via `USntWorldBindingComponent`. No Actor owns persistent state. | **PASS** | `Sentinal.World.WorldBinding.BindThenDestroySurvives` — the record **survives `Actor::Destroy()`** (the Actor is a non-authoritative representation); `.StableKeyResolves`; `Sentinal.Simulation.BuildingRegistry.AddAndLookup` + `Sentinal.Simulation.VehicleRecord.AllocateBindResolve` (record lookup by `FSntEntityId`, shared central allocator, no id collisions). The core authority invariant, directly test-proven. |
| **P1-AC-8** | `sentinalEditor` compiles clean (Dev Win64); new C++ logic has a smoke test; scene runs in PIE at an acceptable frame rate on the dev machine. | **PASS** | Compiles clean (current binaries; headless run compiles+executes the suite). Smoke tests: 15 / 15 green (`Saved/AutomationReports/p1-014`). Frame rate: **~190–204 FPS mean / ≥139 FPS @ p99-frame @ 1080p, Epic, full fidelity** on the dev machine — cited from `../perf-scalability-phase1.md` (P1-013), ~3× the 60 FPS target; **not re-profiled here**. |

## Smoke-test coverage note (no new tests authored)

The DoD#2 smoke-test coverage already exists comprehensively in the wave-1 suite
(`SntEntityIdTests.cpp`, `SntBuildingRegistryTest.cpp`, `SntVehicleRecordTest.cpp`,
`SntWorldBindingTest.cpp` — authored by P1-001/006/011). P1-014 **verified** that coverage and ran
it rather than authoring duplicates (the "reuse, do not redefine" / smallest-change rail). The
mapping of each DoD#2 invariant to its covering test is recorded in this task's step-3/4/5 notes.
One optional gap (asserting id non-reuse *after* unregister) is architecturally guaranteed — the
allocator is monotonic and separate from the registries, so unregister never rewinds the counter —
and is left as an optional follow-up, not a blocker.

## Phase 1 sign-off

- **Date:** 2026-06-22
- **Scope:** Phase 1 — Living City Shell (epic `epic-5a5e4bf7`), §6 acceptance criteria P1-AC-1..8.
- **Build / ref:** `sentinalEditor` Development Win64 (current binaries). Repo HEAD `741d93e`
  (P1-000); the Phase-1 buildout (P1-001..P1-013) is present in the working tree.
- **Reviewer:** `worker-70e234d0` (automated Moe acceptance review).
- **Result:** ✅ **All P1-AC-1..8 PASS.** Headless smoke suite **15 / 15 green, all executed**;
  no criterion failing; no assertion, test, or validation was disabled to reach green. The
  authority invariant (record survives Actor destroy; no Actor authoritative) is directly
  test-proven. Frame rate meets the target with ~3× headroom (P1-013).

**Phase 1 is signed off as acceptance-complete at the automated-review level.**

### Residual follow-ups (non-blocking — do not gate this sign-off)

1. **Human live-feel spot-check** of the interactive controls (AC-1 camera smoothness; AC-2 live
   drag/box/shift-select; AC-3 select→inspector in PIE). The logic + bindings are
   automation-verified and visuals captured, but the MCP exposes no PIE input injection, so an
   agent cannot drive the live tactile feel — recommend a 5-minute human pass in PIE.
2. **Optional test:** assert `FSntEntityId` non-reuse *after* unregister (currently architecturally
   guaranteed by the monotonic allocator; an explicit assertion would make it regression-proof).
3. **P1-012 durable feedback default:** the hover/selection material slots are populated
   per-instance (a stopgap lost on city regen); the durable fix is a constructor default on
   `ASntSelectableActor`/`ASntBuilding` (already handed off to the P1-005/P1-006 owners). P1-012
   is separately in REVIEW.
