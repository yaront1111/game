# Phase 1.5 — Harden & Polish the Shell ("make what we built amazing")

> **Status:** Proposed (2026-06-23). The Phase-1 shell compiles and passes 15/15 tests but is **not
> amazing yet** — the play-camera is dark, selection feedback is a regen-fragile stopgap, there's no
> hover, the HUD reads as debug text, facades are flat boxes, and the buildout is uncommitted. This
> backlog makes the **existing** shell excellent and pays down debt **without** introducing any
> Phase-2 simulation system (no commands/events/clock/RNG/containers/save/economy/factions). Tasks
> that brush that boundary (`H-5.1`, `H-5.3`) are explicitly scoped to *ready a seam, not build the
> system*. Companion to [`roadmap-to-playable-game.md`](roadmap-to-playable-game.md) — it runs as
> **Track B**, fully in parallel with the sim spine (Track A), since nothing here touches authority.

Effort: **S** < 0.5 day · **M** 0.5–1.5 days · **L** 2–4 days. Every claim below is grounded in
file:line evidence from the as-built review. Universal rails: authority model stays LOCKED (Actors/
widgets/materials are representations); `FText`/string-table for all player text (§27.23); `Snt`
prefix; no engine upgrade / no marketplace / no Mass-ZoneGraph-SmartObjects-PCG-WP without an ADR;
content DoD = MCP open-asset + confirm components/parent/assignments + screenshot (ADR-0009), never
"file exists"; prefer C++-defined content over hand-authored Blueprint graphs; suite stays green.

---

## Group 0 — Do these FIRST (ordering-critical; see roadmap §2.2)

| ID | Task | Eff | Notes |
|---|---|---|---|
| **H-0.1** | **Commit the P1-001…P1-013 buildout** in coherent reviewable commits | S/M | The entire buildout is uncommitted on one P1-000 commit — a standing risk. Compile the editor target clean from the working tree, run the suite **with `-ModelContextProtocolPort=8001` and no GUI editor open** (the headless-test MCP-port gotcha yields spurious failures otherwise), verify LFS resolves `*.uasset/*.umap`, commit only when green. No secrets/machine-paths/local MCP config. |

## Group 1 — Look & atmosphere

| ID | Task | Eff | Scope / DoD |
|---|---|---|---|
| **H-1.1** | Play-camera exposure & contrast pass *(highest visual leverage)* | S | The gameplay angle is dark/blue-cast/low-contrast (`AutoExposureMin==Max==0.50`, sun −26°, vignette 0.4, height fog — `build_city.py:348–381`). Raise locked exposure / lift key+ambient so the **gameplay-camera frame** (not top-down) is readable; reduce vignette; verify district colors read at play pitch. MCP before/after at the real play camera. Perf stays ≥3×. Honor lighting-pitfalls memory. |
| **H-1.2** | Durable, regen-safe district identity | M | District color lives on ground planes, occluded at play angle. Give each district an identity that survives `build_city.py` regen — per-district facade-trim/accent in `ASntBuilding::FacadeFor` keyed by `ESntDistrict`, or edge-lit ground treatment. C++ (durable), screenshot all 6 from the play camera. `ESntDistrict` stays presentation metadata; decorative planes stay NoCollision + non-nav-affecting. |
| **H-1.3** | District signage / billboard placeholders | M | P1-012-scoped but never built. Add a C++-defined `ASntDistrictSign` (lit plane/mesh, district-name `FText` from string table, accent color), one per district. Open-asset MCP check + per-district screenshot. Pure representation — not wired to any record. |
| **H-1.4** | Building silhouette & facade richness | L | Facades are flat colored boxes (`SntBuilding.cpp:143–217`); glass MI tints whole towers as solid slabs. Add massing/silhouette variety (per-district hash) + a window/curtain-wall **material** treatment (tiled emissive grid — **no per-window meshes**). Drive variation from the existing deterministic visual `Hash01` (keep it visual-only). Keep `build_city.py` ↔ `ASntBuilding` mirrored. Re-check perf (**gate H-6.4 runs after this**). |
| **H-1.5** | Negative-space & ground-detail polish | S/M | Roads/parks/plazas are flat colored planes. Add road lane-markings (proven textured road materials) + park/plaza ground texture & tree-density tuning. Decorative ground stays NoCollision + non-nav-affecting. No PCG. |

## Group 2 — Camera & control feel

| ID | Task | Eff | Scope / DoD |
|---|---|---|---|
| **H-2.1** | Fix inherited −45° drag-scroll to be rotation-aware | S | `DoCameraDragScrollCommand` hardcodes `FRotator(0,-45,0)` (`StrategyPlayerController.cpp:547`); since P1-003 added rotation, drag-scroll moves the wrong way once rotated. Derive drag rotation from live control/camera yaw; extract to a static helper; headless test pinning drag delta rotates by live yaw (closes the zero-coverage gap). |
| **H-2.2a** | Pan damping / inertia | M | WASD/edge-scroll pan is raw `AddMovementInput`, no ease (`SntCityCameraPawn.cpp:77`) — no RTS "weight", inconsistent with damped zoom. Add accel/decel or target-velocity lerp; static helper + headless test (ease-out converges). Camera is presentation → DeltaSeconds OK here only. |
| **H-2.2b** | Zoom-scaled pan speed + corner normalization | S | Pan speed doesn't scale with zoom; diagonal edge-scroll is √2 faster (both axes fire). Scale speed by OrthoWidth; normalize corner. Static helpers + tests (monotonic, corner normalized). *(Split from the original combined task per review.)* |
| **H-2.3** | Real pan bounds + smoothed ResetView | S/M | `bClampToBounds=false`, `PanBounds=±100000` placeholders (`SntCityCameraPawn.h:82–88`) — AC-1 "sane bounds" effectively off. Enable clamp by default; set `PanBounds` from the authored city/wall extent (not a magic number); smooth `ResetView` with the zoom interp. Extend the existing `ClampToBounds` test for default-on. |
| **H-2.4** | Rotation snap-to-45° + smoothed rotate; frame-selection | S | Rotation is instant per-frame (inconsistent with damped zoom). Add snap-to-45°/90° on release + smoothed rotate-to-target; optional double-click/F to frame selection (reads selection set only, mutates nothing). Headless test on snap/interp math. |

## Group 3 — Selection & feedback juice

| ID | Task | Eff | Scope / DoD |
|---|---|---|---|
| **H-3.1** | Durable C++ default hover/selection feedback *(residual #3 — do first)* | S | `SelectionFeedbackMaterial`/`HoverFeedbackMaterial` ship **empty** (`SntSelectableActor.h:47,50`); P1-012 set them per-instance on 147 buildings — one regen from invisible. Set both as **constructor C++ defaults** (`M_SimpleGlow`/`M_Cutout`), regen `build_city.py`, confirm via MCP open-asset + screenshot. Test asserts CDO slots non-null. |
| **H-3.2** | Replace whole-mesh swap with outline/decal ring *(top "juice" target)* | M/L | Selection replaces material slot 0 for the whole mesh (`SntSelectableActor.cpp:66–78`); crude, unreadable in a dense city, and fights `RebuildVisual`. Implement a **non-destructive** indicator — post-process custom-depth outline **or** decal/ground ring — that doesn't overwrite mesh materials. Building + vehicle share it. MCP screenshots of hover/selected in a dense cluster. **Perf gate H-6.4 runs after this.** |
| **H-3.3** | Wire hover (cursor-trace → `OnSntHovered`) | M | `ISntSelectable::OnSntHovered/OnSntUnhovered` exist but are **dead in shipping** — only the test probe calls them; no controller cursor trace. Add a per-frame cursor trace in `ASntCityPlayerController` resolving the hovered `ISntSelectable` (enter/exit bookkeeping, single current-hover); drives the H-3.2 indicator. Extract the trace→hover transition to a testable static helper + headless test. Hover is read-only. |
| **H-3.4** | Building + vehicle selection-feedback parity | S/M | Vehicles use `AStrategyUnit::BP_UnitSelected` (empty BP events) while buildings use the material/indicator path — inconsistent. Route `ASntVehicle` feedback through the same C++ `ISntSelectable` indicator. Screenshot a mixed selection. (Box/shift-select already filters both correctly — gap is only the *feedback*.) |
| **H-3.5a** | Cursor success/failure FX | S | `FX_Cursor_Success/Failure` template assets never wired in the city shell. Wire on select/invalid-click. Screenshot evidence. Presentation only. |
| **H-3.5b** | First audio pass *(split from cursor FX per review)* | M | The shell is **silent**. Add a select/deselect cue, a UI hover/click cue, and a low ambient city bed (looping). `-game` run / manual listen note. Presentation-only feedback polish — **not** a Phase-2 audio system. Data-driven asset refs. |

## Group 4 — HUD & inspector

| ID | Task | Eff | Scope / DoD |
|---|---|---|---|
| **H-4.1** | HUD top-bar visual design pass | M | Top bar is one cramped line of tiny default-font white text on no background (`SntCityHUDWidget.cpp:109–132`); `Credits` shows an empty value. Add a backing panel, real font/color/spacing/separators, a styled placeholder credits **value** ("0", display only — no economy). All `FText` from `ST_CityHUD`. C++ `RebuildWidget` + thin reparent WBP. Decode `CaptureEditorImage` base64 to disk (UMG memory). |
| **H-4.2** | Styled, anchored selected-entity world labels | S/M | Labels are unstyled `DrawHUD` white text, fixed `-25,+25` offset (`SntCityHUD.cpp:119`), illegible over light buildings, overlap on multi-select. Add shadow/outline + small backing, anchor to screen projection (zoom-aware offset), de-overlap multi-select (or collapse to a count badge). Screenshots single/multi over light & dark. |
| **H-4.3a** | Inspector styling | M | Inspector is 4 plain default-font rows (`SntBuildingInspectorWidget.cpp:22–43`) — a debug readout. Style rows (font/size/color/spacing, clearer panel). Vehicle path uses the same view. Read-only through `USntUIModelSubsystem` (by-value, no pointer escapes, no commands). |
| **H-4.3b** | Identity fields + kill the raw-FName leak *(split — a data task)* | S/M | `TypeText` falls back to the raw `DefinitionTag` FName (`SntCityHUDWidget.cpp:77–79`) — machine tags shown to the player. Map every `DefinitionTag`→friendly Type via string table; add **District** name (from `ESntDistrict`) and `DisplayNameKey`-resolved name. **Do NOT add owner/container/route/history** — those records don't exist until Phase 3 (don't fake them). |
| **H-4.4** | HUD placeholder-field test + string-table audit | S | Only the selected-entity summary is tested; clock/speed/credits/alerts placeholders are screenshot-only. Add a headless test that top-bar fields resolve to non-empty `FText` from `ST_CityHUD`; audit all HUD/inspector strings for literal/FName leaks; ensure every key has a table entry. |

## Group 5 — Code architecture & module hygiene *(ready-the-seam only; no Phase-2 systems)*

| ID | Task | Eff | Scope / DoD |
|---|---|---|---|
| **H-5.1** | Internal-only record-update seam | S/M | Registries are write-once (`Find*` return `const*`). Add a **minimal, internal/friend-only** update method (`SetBuildingStatus`/`SetVehicleStatus`) routed through the subsystem facade — the **seam only**, *not public*, so roadmap Epic 2.2's dispatcher wires to the *same* seam (a public mutator would be a rail violation once commands land). Round-trip test. **Do NOT build the Command→Event/transaction/clock/RNG system.** `Find*` stays `const*`. |
| **H-5.2** | Consolidate the three duplicate kind enums | S | `ESntEntityKind` (core), `ESntWorldEntityKind` (binding component) duplicate; `ESntEntityStatus` appears unused. Make core `ESntEntityKind` canonical, route the binding component through it (or document why a separate representation-tier enum stays), delete-or-wire `ESntEntityStatus`. Update the pinned enum-value test. Keep `SentinalCore` deps `Core`+`CoreUObject` only. |
| **H-5.3** | Serialize the id allocator state | S | `FSntEntityIdAllocator::NextRaw` is never serialized and the allocator isn't resettable — a future save would collide/regress ids. Add `Serialize(FArchive&)` + `Reset/SetNext` + a round-trip test (reload continues monotonically, no reuse). Satisfies Acceptance residual #2. **Establishes the serialization-contract pattern Phase 2 must follow** — not the save system. |
| **H-5.4** | Execute the tracked TopDown/TwinStick template removal | M | ADR-0007 quarantined `Variant_TwinStick/**`, `sentinalCharacter.*`, TopDown char/combat + `Lvl_TopDown` behind a reversible plan; P1-008 already met criterion 1. Run the 6-step removal: **reference scan first** (binary + source), reversible commit, editor builds clean, suite stays green, `SntCitySliceTest` still guards GameMode/ini. **Verify nothing city-side (e.g. the `AStrategyUnit` move-path reuse) references quarantined classes before deleting — `AStrategyUnit` itself is KEPT.** No ad-hoc bulk delete. |
| **H-5.5** | Module-extraction readiness audit *(do early — before Phase 2 adds mass)* | S | `sentinal.Build.cs` has **no** inter-folder dependency enforcement — Simulation/World/UI are flat include paths in ONE module (the "boundaries are seeded" claim is an assumption). Audit include direction (Simulation must not include World/UI; nothing includes upward); fix stray cross-layer includes; update the stale "one module" prose in the docs. **Do not extract modules** — just prove extraction stays cheap. |

## Group 6 — Test & perf safety net

| ID | Task | Eff | Scope / DoD |
|---|---|---|---|
| **H-6.1** | Vehicle binding + ambient-traffic behavior tests *(highest-value untested logic)* | M | `SntVehicleRecordTest` covers only records; the AC-4 "don't stall" logic (stall watchdog, deferred-spawn-until-navmesh-ready, roam re-issue) is proven only by a `-game` log line. `SntWorldBindingTest` spawns buildings only. Add (a) a vehicle spawn-bind-destroy test (record survives destroy, EndPlay clears runtime id), (b) a watchdog/roam-loop test via a static helper. Both green under `-nullrhi`. Use `-ModelContextProtocolPort=8001` if a GUI editor is open. |
| **H-6.2** | Camera integration + drag-scroll coverage | S/M | Edge-scroll detection, per-tick zoom/rotation application, reset, and `DoCameraDragScrollCommand` have no coverage. Add tests for the H-2.1–2.4 static helpers; minimal `FTestWorldWrapper` integration test where a world is genuinely needed. |
| **H-6.3** | Vehicle inspector + hover state-machine tests | S | The vehicle side of the inspector seam is untested; the new H-3.3 hover logic needs a test. Add a vehicle-inspector view-model test (anti-mutation: `NumVehicles` unchanged) + a hover enter/exit state-machine test. |
| **H-6.4** | Perf re-verification *(a GATE after H-1.4 and after H-3.2, not once at the end)* | S | P1-013 measured ~190–204 FPS (~3×) on the dev RTX 5070 Ti; the look passes (windows, outline post-process, signage) **spend** that headroom. Re-run the whole-city perf capture after H-1.4 and after H-3.2; confirm ≥2× over 60 FPS; update `perf-scalability-phase1.md`; re-confirm or re-open the WP/HLOD deferral (ADR-0008) if margin erodes. No WP/HLOD/PCG enablement to "fix" perf — raise the ADR instead. |

## Suggested execution order (highest leverage first)

1. **H-0.1** (commit the buildout) — immediately. Then the ordering-critical seams **H-5.3, H-5.5,
   H-5.2, H-5.1** (rewrite-proof Phase 2; each < 1 day).
2. **H-3.1** (durable feedback default) + **H-2.1** (drag-scroll fix) + **H-1.1** (play-camera
   exposure) — small, high-visibility, close open residuals.
3. **H-3.2 / H-3.3** (outline indicator + hover) — the single biggest "feel" upgrade. → **H-6.4 gate.**
4. **H-4.1 / H-4.2 / H-4.3a / H-4.3b** (HUD + inspector) — turns debug text into a game UI.
5. **H-2.2a / H-2.2b / H-2.3 / H-2.4** (camera feel) + **H-1.2 / H-1.4** (district identity + facade
   richness, → **H-6.4 gate**) — the "amazing look" pass.
6. **H-5.4** (template removal) + **H-1.3 / H-1.5 / H-3.4 / H-3.5a / H-3.5b** (polish).
7. **H-6.1 / H-6.2 / H-6.3** (close test gaps) — lock it in.

Everything here hardens or beautifies the **existing** shell; nothing introduces a Phase-2
simulation system. This is **Track B** — run it in parallel with the Track-A sim spine
([`roadmap-to-playable-game.md`](roadmap-to-playable-game.md)); the two merge at the First Playable Loop.

## Execution sequencing on the board (read this before claiming Phase-1.5 tasks)

- **The board sequences by PRIORITY, then `order`.** The per-task `order` number was assigned in
  *document layout* order, so it is only a label — do NOT read "H-1.1 = order 2" as "do the
  play-camera pass first." The rewrite-proofing seams (**H-0.1, H-5.1, H-5.2, H-5.3, H-5.5**) are
  CRITICAL/HIGH and are therefore picked up first regardless of their (higher) order numbers. There
  is no Moe API to renumber `order`/`priority` after creation, so treat priority as the real signal.
- **Single-tenant editor constraint — run editor-bound tasks in small waves (1–2 active).** ~17 of
  these tasks are editor/MCP-bound (every screenshot/content/PIE task: H-1.1–1.5, H-3.1–3.5,
  H-4.1–4.3, H-5.4, H-6.4). The dev editor is single-tenant; claiming many editor-bound tasks at
  once thrashes it — workers queue for the editor and hit the liveness-timeout (~30 min) before their
  turn (see the `editor-serialization-vs-watchdog` gotcha). The **headless** tasks parallelize freely
  and need no editor: the seams (H-5.1/5.2/5.3/5.5), the camera-math helpers (H-2.1/2.2a/2.2b/2.3/2.4
  — logic + headless test, manual feel-check is a non-blocking note), and the test tasks
  (H-6.1/6.2/6.3). **Governor throttles the editor-bound queue;** architects/workers should prefer a
  headless task when the editor is held.
