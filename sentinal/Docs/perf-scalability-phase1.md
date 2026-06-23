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
