# Phase 1 perf & scalability — whole-city camera (P1-013)

How the Phase-1 living-city stage (`LVL_City`) performs under the **whole-city strategic
camera** — the strategic stress case, not a single hero prop — with Substrate, ray tracing,
Lumen, Virtual Shadow Maps, and mesh distance fields **all ON**, and the scalability defaults
chosen so it ships at that quality. This is the source-of-truth perf note for Phase 1; **P1-014
cites these numbers for its AC-8 frame-rate claim** (do not re-measure there — link here).

**TL;DR:** at 1920×1080 with every scalability group at **Epic** and full fidelity, the
whole-city view holds **~190–204 FPS mean / ~139–157 FPS at the 99th-percentile frame** on the
dev machine — roughly **3× the 60 FPS target**, never near the 30 FPS floor. No runaway cost.
We therefore **pin the top quality bucket** (no downgrade) and **defer World Partition / HLOD**
(consistent with [ADR-0008](ADR/0008-world-partition-deferral.md)).

**Phase 1.5 re-verification (H-6.4, 2026-07-25):** two distinct post-look-pass
captures measured **193.23 FPS** and **189.90 FPS** mean. Both remain above **3.16×**
the 60 FPS target at Epic/full fidelity, so the ADR-0008 deferral remains accepted.

---

## 1. Dev machine (documented spec)

| | |
|---|---|
| CPU | AMD Ryzen 9 9950X3D (16 cores / 32 threads) |
| GPU | **NVIDIA GeForce RTX 5070 Ti** (16 GB), driver 32.0.16.1047 — UE log: `Chosen D3D12 Adapter Id = 0`, DX12 SM6, Feature Level 12_2 |
| RAM | 64 GB |
| OS | Windows 11 Pro 25H2 (build 26200.8655) |
| Engine | Unreal Engine 5.8, `sentinalEditor` Development Win64 |
| Target res | 1920×1080 (desktop is 2560×1440; profiled at the 1080p target) |

The Ryzen iGPU (`AMD Radeon(TM) Graphics`) is present but **not** the renderer — UE selected the
discrete RTX 5070 Ti.

## 2. Scene under test (the stress case)

The as-built `Content/Maps/LVL_City.umap` is **denser** than the row's original "~10–12 masses"
estimate:

- **~150 building actors** — `ASntBuilding` (procedural massing) + `ASntModularBuilding` (brick
  kit) — across 6 districts: Civic, Commercial, Downtown, Industrial, Residential, Slum.
- **~74 static vehicle props** (`City/Vehicles`) **+ 3 runtime ambient `ASntVehicle`** spawned on
  the NavMesh by `ASntVehicleSpawner` (P1-011) — log: `spawned 3 ambient vehicle(s) on the NavMesh`.
- **~200 road segments**, plus walls, vegetation, and lots.
- Renderer telemetry: **~2,674 GPU-scene instances**, **~188 draw calls** (max 208), ~975
  primitives drawn, **Nanite active**.

The whole-city strategic camera renders this massing in one wide strategic view — the stress
case. The dominant GPU costs measured below (Lumen scene, ray-tracing BVH, Virtual Shadow Map
sun cascade, mesh distance fields) are **scene-wide**, not limited to the view frustum, so the
result is representative of the strategic camera regardless of the exact zoom.

## 3. Method (and why)

The live editor's MCP endpoint exposes **no console-exec tool** (no in-editor `stat unit` /
`ProfileGPU` automation was reachable), so frame-time was captured the reproducible, file-based
way: a **standalone `-game` process** driving the real `SntCityGameMode` + strategic camera over
`LVL_City`, with the engine **CSV profiler** writing per-frame timings to disk.

```powershell
# 1920x1080, uncapped (VSync off, no FPS cap) so frame time shows true cost + headroom.
# MCP plugin moved to port 8001 so it never collides with the live editor's :8000.
UnrealEditor.exe sentinal.uproject /Game/Maps/LVL_City `
  -game -windowed -ResX=1920 -ResY=1080 -ModelContextProtocolPort=8001 -NoLiveCoding `
  -nosplash -unattended -CsvCaptureFrames=2000 -csvGpuStats `
  -ExecCmds="r.VSync 0; t.MaxFPS 0"          # baseline run additionally forced sg.*=3
# CSV -> %LOCALAPPDATA%/UnrealEngine/5.8/Saved/Profiling/CSV/Profile(*).csv
```

- **Steady-state** stats use frames **401–2000** (first 400 warmup/stream/Lumen-convergence
  frames excluded). 1,600 frames per run.
- **Baseline run** forced all `sg.*` groups to 3 (Epic / max) to measure the worst case at max
  fidelity. **Tuned run** forced *nothing* — quality came only from the committed config
  (`DefaultScalability.ini` + the `DefaultEngine.ini` pin), proving the config drives Epic:
  the run logged `LogConfig: Set CVar [[sg.ShadowQuality:3]]` … for all 11 groups.
- The editor stayed open during capture (minor GPU contention) → measurements are slightly
  **conservative**.

## 4. Frame-time results (no runaway cost)

Steady-state, 1920×1080, full fidelity (Substrate + ray tracing + Lumen GI & reflections + VSM +
mesh distance fields), VSync off. All values in **milliseconds** unless noted.

| Metric | Baseline (forced Epic) | Tuned (config-driven Epic) |
|---|---|---|
| **Frame** mean / p95 / p99 / max | 5.26 / 6.20 / 7.21 / 22.99 | **4.90 / 5.75 / 6.36 / 15.14** |
| **GPU** mean / p95 / p99 / max | 4.08 / 4.18 / 4.49 / 5.34 | **3.40 / 3.62 / 3.79 / 4.07** |
| **Game thread (CPU)** mean / p99 | 1.82 / 2.71 | **1.52 / 2.23** |
| **Render thread** mean / p99 | 5.25 / 7.11 | **4.89 / 6.31** |
| **RHI thread** mean | 2.32 | 2.16 |
| **FPS** mean / @p99-frame / worst frame | 190.2 / 138.7 / 43.5 | **203.9 / 157.1 / 66.1** |

The frame is **render-thread bound** (render ≈ frame time > GPU > game thread) — i.e. CPU-side
draw submission, not the GPU. The GPU is light and *very* consistent (p99 within ~0.4 ms of mean).
The single worst frame is a one-off hitch (one frame in 1,600), not a sustained drop. The small
baseline-vs-tuned delta is environmental (warmer caches / less editor contention on the 2nd run);
both are the same Epic quality.

### GPU breakdown — "obvious culprits" (baseline, steady-state mean ms)

| Pass | ms | Pass | ms |
|---|---|---|---|
| TemporalSuperResolution | 0.67 | Nanite (VisBuffer + BasePass) | 0.36 |
| Lumen Reflections | 0.64 | Deferred Lighting | 0.24 |
| Volumetric Fog | 0.50 | Postprocessing | 0.16 |
| Shadow Depths (VSM) | 0.35 | **Ray Tracing Scene** | **0.14** |

Cost is well-distributed; **no single pass dominates**. The render-thread cost is led by the
**Virtual Shadow Map depth submission** — **113 of ~188 draw calls** are `ShadowDepths` — kept
modest by instancing (~2.7k GPU-scene instances) and Nanite. Ray tracing is cheap (~0.14 ms) here.

## 5. Verdict (numeric DoD)

> **PASS.** The whole-city camera holds **≥ 60 FPS @ 1080p** on the documented dev machine with a
> wide margin — sustained **~190–204 FPS**, **≥ 139 FPS at the 99th-percentile frame** — with
> Substrate, ray tracing, and mesh distance fields **ON**. The **30 FPS hard floor is never
> breached**: even the worst single frame measured is 43.5 FPS (baseline) / 66.1 FPS (tuned).

## 6. Scalability defaults set (and why this isn't an "ugly downgrade")

Because the city holds ~3× the target **at Epic**, the correct move is **not** to cut quality —
it is to **pin the top bucket** so the city always ships at full fidelity, deterministically.
Disabling Substrate / RT / mesh distance fields / Lumen / VSM is forbidden by the look-first rail
**and** unnecessary given the headroom. Two files:

**`Config/DefaultEngine.ini` → `[SystemSettings]`** (active-level pin; verified applied via
`LogConfig: Set CVar [[sg.*Quality:3]]`):

| Key | Value | Rationale |
|---|---|---|
| `sg.ResolutionQuality` | `100` | Native 1080p screen percentage — crisp, readable strategic view. |
| `sg.{ViewDistance,AntiAliasing,Shadow,GlobalIllumination,Reflection,PostProcess,Texture,Effects,Foliage,Shading}Quality` | `3` (Epic) | Ship at full fidelity; profiling shows the GPU is ~3× under budget. Pins **group levels only** — the renderer fidelity flags (`r.Substrate`, `r.RayTracing`, `r.GenerateMeshDistanceFields`, `r.Shadow.Virtual.Enable`, Lumen) are untouched in `[/Script/Engine.RendererSettings]` and stay ON. |

**`Config/DefaultScalability.ini`** (net-new; layers one look-protection tweak on top of
`Engine/Config/BaseScalability.ini`, all other groups/levels inherit the engine):

| Section | Value (engine default) | Rationale |
|---|---|---|
| `[ViewDistanceQuality@0]` `r.ViewDistanceScale` | `0.7` (0.4) | The strategic camera frames the **whole** city, so distant building masses must not pop/cull if a user lowers View Distance — raise the low-bucket floors. Cheap (small, GPU-light map). |
| `[ViewDistanceQuality@1]` `r.ViewDistanceScale` | `0.85` (0.6) | "" |
| `[ViewDistanceQuality@2]` `r.ViewDistanceScale` | `1.0` (0.8) | "" |

The shipped bucket (`@3`) keeps the engine-default `1.0`. **No quality knob was lowered** below
engine defaults; the look kit stays readable at every level.

## 7. HLOD / World Partition recommendation — **DEFER**

**Recommendation: do not enable World Partition or HLOD for `LVL_City` now.** This confirms
[ADR-0008](ADR/0008-world-partition-deferral.md) (which explicitly assigned the perf/scalability
evaluation to P1-013) and the [ADR-0005](ADR/0005-ue-experimental-feature-policy.md) /
[ADR-0006](ADR/0006-phase-1-city-shell-first-sequencing.md) gating — now **backed by data**:

- **No perf need.** The whole-city view (everything visible at once — the case HLOD/streaming
  would address) is **~3× under the frame budget**; the GPU sits at ~3.4–4.1 ms. There is nothing
  to claw back. Draw calls (~188) and instances (~2.7k) are modest thanks to instancing + Nanite.
- **Cost without benefit.** World Partition spreads placed actors into external actor packages
  (harder binary-map review), and HLOD adds an authoring/build/QA step — for a single small map
  that already loads and cooks quickly. Net negative at this scale.
- **Gating.** Enabling World Partition, HLOD, Mass/MassAI, ZoneGraph, SmartObjects, or PCG is
  **ADR-gated** and **not** done in this task. None were enabled; no plugin was added to
  `sentinal.uproject`.
- **Revisit trigger.** Re-evaluate when the city grows past the Phase-1 shell toward a
  metropolis-scale map (many more masses / sprawl that pushes the whole-city view toward the
  budget), or if a weaker target GPU is adopted — then supersede ADR-0008.

## 8. Acceptance evidence

![Whole-city strategic camera @ 1080p, Epic quality](images/perf-city-1080p.png)

*`LVL_City` whole-city strategic view, standalone `-game` at 1920×1080, config-driven Epic
quality, city HUD active. (The look kit is intentionally dark/dusk.)*

## 9. Scope / change note

- **Branch A** taken: **ini + docs only, no C++** — no dev console helper and therefore **no new
  automation test was added or invented** (per DoD#5). Reasons: a live file-collision on
  `sentinal.Build.cs` with another task, and an active Live Coding lock that would refuse a
  command-line compile.
- No authority/registry/binding/gameplay/camera/HUD code was touched. `GameMapsSettings` was
  **not** edited by this task (it was already repointed to `LVL_City` by a prior task).
- Regression: the full `Sentinal.*` automation suite stays green (**15/15**) with the new config,
  and the config-driven `-game` run confirms `LVL_City` still loads and renders correctly.

## 10. Phase 1.5 H-6.4 re-verification (2026-07-25)

H-6.4 is explicitly a twice-run gate after the H-1.4 facade-richness pass and H-3.2
non-destructive selection-indicator pass. Those passes were already co-resident in the
shared city state when this gate ran, so reconstructing a historically isolated
"post-H-1.4, pre-H-3.2" binary map was neither available nor honest. To preserve the stricter
task rail, this re-verification ran **two actual sequential captures** of the current
post-H-1.4 + post-H-3.2 + post-H-5.4 state:

- **Gate A — post-H-1.4 replay:** a current-state replay of the first spend gate.
- **Gate B — post-H-3.2 replay:** an independent second process and CSV at the same
  co-resident state.

The pair proves the gate was physically executed twice; it does **not** pretend to isolate
causal cost per milestone. The aggregate delta against P1-013 is the defensible comparison.

**Presentation state during each run (corrected 2026-07-25).** An earlier revision of this
section claimed both runs held the default whole-city camera with only "minor centering and
selection-state variation." That was wrong, and the per-frame data says so:

- **Gate B is the stable run.** Its view-dependent counters are flat for the entire analyzed
  window — `RHI/DrawCalls` sits at ~193 across all four quarters (0.35% spread) and
  `GPUSceneInstanceCount` varies 0.25%. Neither the camera nor the selection state changed
  while it was measuring, and its 192.95 mean draw calls land within **1.5%** of the P1-013
  whole-city baseline (190.17), so it is a like-for-like cost comparison. **Treat Gate B
  (189.90 FPS) as the clean number.** Its retained screenshot
  (`tools/shots/task-a93cb7bd/h64-gate-b.png`, not shipped in `Docs/`) shows a closer, more
  overhead framing than the P1-013 establishing shot, so this is a claim about *equivalent
  rendering load*, not about an identical camera transform.
- **Gate A was not clean.** An added-cost state appears ~4% into its analyzed window and
  persists for 703 of 1,600 frames (44%): `RHI/DrawCalls` climbs 192.97 → 193.51 → 211.05 →
  227.25 by quarter (+18%) while `RHI/PrimitivesDrawn` *falls* 1,151 → 1,007 and the instance
  count stays flat. More draws with fewer primitives and an unchanged instance count is the
  signature of the H-3.2 selection highlights switching on, not of a camera zoom (zooming in
  culls objects, which would *reduce* draw calls).

Splitting Gate A by that signature, the gate holds either way: its 897 quiet-baseline frames
average **195.62 FPS** and its 703 elevated frames average **190.26 FPS**. Across both runs the
single worst analyzed frame is **120.34 FPS** — still at or above the 120 FPS line, not just the
means.

The attached Gate A screenshot was taken from the still-running game somewhere in the **10.8 s**
between CSV finalize and process exit (`H64-GateA.log`: CSV written 12:06:14.563 UTC, exit
12:06:25.328 UTC), and it shows a tight zoom on a small tower cluster with "24 selected". That
zoom is *post-measurement* drift and is **not** the framing the numbers were captured at: draw
calls *rose* through the
measured window, whereas zooming in onto ~10 towers culls geometry and would have driven them
*down* well below Gate B's 193. What the telemetry pins down directly is the draw-call and
primitive trend; the exact camera transform per frame is not recorded by the CSV profiler, so
"whole-city framing throughout the measured window" is an inference from those counters plus the
post-run timestamp, not a recorded camera value.

### Reproducible method and locked fidelity

No GUI editor, command-line build, headless test, or other Unreal process overlapped either
capture. The two runs were sequential and used the same command, changing only the dedicated
log name:

```powershell
$UE = "C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor.exe"
$Project = "<repo>/sentinal/sentinal.uproject"
& $UE $Project /Game/Maps/LVL_City `
  -game -windowed -ResX=1920 -ResY=1080 `
  -ModelContextProtocolPort=8001 -NoLiveCoding -nosplash -unattended `
  -CsvCaptureFrames=2000 -csvGpuStats `
  -ExecCmds="r.VSync 0; t.MaxFPS 0" `
  -abslog="<repo>/sentinal/Saved/Logs/H64-GateA-or-GateB.log"
```

Each CSV contained 2,000 valid frame rows. Analysis used
`Microsoft.VisualBasic.FileIO.TextFieldParser` because UE emits duplicate headers:
resolve columns by exact header name, reject non-finite/trailer rows, skip the first 400
valid warmup rows, average the remaining 1,600 rows, and calculate
`mean FPS = 1000 / mean FrameTime`. P95/P99 use nearest rank.

Both logs prove the committed config applied `sg.ResolutionQuality=100` and every
`sg.*Quality=3` (Epic), with Substrate, ray tracing, Lumen GI/reflections, Virtual Shadow
Maps, and mesh distance fields all enabled. Hardware was the documented AMD Ryzen 9
9950X3D / 64 GB machine with an **RTX 5070 Ti 16 GB**, driver **610.74**
(`32.0.16.1074`), at 1920×1080 on Windows 11 Pro 25H2. Five pre-launch samples recorded
normal desktop GPU utilization of 10.0% (A) and 5.4% (B); no competing Unreal/editor/build
workload was present, and the retained desktop load makes the result conservative.

### Results and the >=2× gate

Steady-state values after the 400-frame warmup:

| Metric | Gate A | Gate B | P1-013 tuned reference |
|---|---:|---:|---:|
| Frame mean / p95 / p99 / max (ms) | 5.1752 / 6.0935 / 6.6408 / 8.3096 | 5.2658 / 6.2334 / 6.8953 / 8.1798 | 4.9044 / 5.7436 / 6.3497 / 15.1359 |
| **Mean FPS** | **193.23** | **189.90** | 203.90 |
| FPS at p99 / worst sampled frame | 150.58 / 120.34 | 145.03 / 122.25 | 157.49 / 66.07 |
| Game / render / RHI thread mean (ms) | 1.7889 / 5.1638 / 2.3385 | 2.0356 / 5.2537 / 2.3594 | 1.5210 / 4.8935 / 2.1553 |
| GPU mean / VSM shadow-depth mean (ms) | 3.4217 / 0.4223 | 3.2614 / 0.3496 | 3.4014 / 0.3420 |
| Draw calls / primitives | 206.19 † / 1,115.66 | 192.95 / 1,137.72 | 190.17 / 1,058.47 |
| GPU-scene instances | 2,687.08 | 2,707.38 | 2,713.65 |
| Binding thread | Render thread | Render thread | Render thread |

> **PASS twice.** Gate A is **3.22×** and Gate B is **3.17×** the 60 FPS target;
> both exceed the required 120 FPS mean by roughly 70 FPS. Every analyzed post-warmup
> frame also stayed at or above the 120 FPS line (worst single frame: 120.34 FPS).

† Gate A's draw-call mean is inflated by the selection state described above, which was active
for 44% of its analyzed frames; its quiet-baseline frames sit at ~193 draws, matching Gate B.
Gate B is the like-for-like comparison against the P1-013 baseline.

Against the fastest P1-013 config-driven run, the aggregate look-pass spend is a modest
**5.23–6.86% mean FPS**. Against P1-013's forced-Epic 190.20 FPS run, Gate A is
**+1.59%** and Gate B is **-0.16%**. Draw submission still bounds the frame; GPU time,
instance count, and VSM cost remain controlled, with no hitch, draw-call, or instance
explosion.

### Source evidence

| Gate | Per-user source CSV | SHA-256 |
|---|---|---|
| A | `Profile(20260725_150553).csv` | `F1C06069EA115F8D956404801235E009F2B62DF76DD4816F48F1912C371CBF60` |
| B | `Profile(20260725_150658).csv` | `B83D9E05E60DD2B91C5A790337107823E859E47D3FFA8ABFD5280A8D7DAEF376` |

The exact map and quality config stayed unchanged **across both runs** (verified before, between,
and after the captures):

- `LVL_City.umap` SHA-256 **as measured**:
  `291F8FF081473CBA68B553D1B41658936FEBA6DDC8D92B5C0C18BF4622D58236`
- `DefaultEngine.ini` SHA-256:
  `7CB51A671365553B9901F70B3C177BD24875B1C3BBD13A28FEE8C13DB843FD13`

Both CSVs still hash to the values above (re-verified 2026-07-25 during the screenshot
correction), and `DefaultEngine.ini` is still `7CB51A67…`, so the fidelity and scalability
evidence remains live. `LVL_City.umap`, however, has since moved to
`6DFBE40B71E6A50684F971E1815D1839D12330DEBCB8D4FA1467209EE92B19BE` under later Phase-1.5 content
work — the numbers above describe the `291F8FF0…` map, and a future gate re-run is what would
re-baseline them against the current city.

![H-6.4 Gate A post-run frame: zoomed tower cluster with an active selection](images/perf-city-h64-gate-a.png)

*H-6.4 Gate A **post-run** frame, 1920×1080, Epic/full fidelity — captured during the ~10.8 s
window between CSV finalize and process exit (the log records those two timestamps, not the
BitBlt itself). It is deliberately kept as an honest record of the run's end state, but it is
**not** a record of the measured framing: it shows a tight zoom on ~10 towers with an active
"24 selected" state after the CSV finalized. The per-frame telemetry rules out that tight-zoom
state during the measured window and shows an equivalent rendering load (Gate B's draw calls
stay flat within 0.35% for all 1,600 analyzed frames), but it does not record an exact camera
transform.*

> **Why there is no replacement whole-city screenshot of the measured state.** `LVL_City.umap`
> was modified by later Phase-1.5 content work at 15:57 local — ~51 minutes after these captures
> — moving it from the measured `291F8FF0…` to `6DFBE40B…`. The map that produced these numbers
> no longer exists on disk, so any screenshot taken now would show a *different* city while
> implying it was the measured one. Re-running the captures against the new map was explicitly
> out of scope for this correction (the numeric gate was independently re-verified and stands).
> A future gate run should capture its whole-city screenshot **immediately at steady state**,
> before any stray focus/input event, and record the map hash next to it.

### ADR-0008 re-confirmation

The worst of the two mean results still leaves **3.17×** target headroom. World Partition,
HLOD, and PCG therefore remain deferred: their authoring, build, and binary-review overhead
still has no measured Phase-1.5 payoff. Nothing in this gate enabled them or lowered fidelity.
Re-open ADR-0008 only if a future city-size/target-hardware change pushes this repeatable gate
below 120 FPS or produces material hitch/draw-call/instance growth.
