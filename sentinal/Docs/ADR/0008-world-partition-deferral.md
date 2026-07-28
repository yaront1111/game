# ADR-0008: Defer World Partition for LVL_City

- **Status:** Accepted
- **Date:** 2026-06-20
- **Last revalidated:** 2026-07-25 (H-6.4)
- **Decision owners:** Sentinal Phase 1 team
- **PRD refs:** SNT-700, PRD §28

## Context

P1-008 creates `LVL_City`, a small Phase-1 greybox stage with 3–4 color-identified districts,
roughly a dozen building masses, roads, NavMesh coverage, and a clean daytime lighting setup.
The map is meant to prove the living-city shell and camera/selection presentation, not to
ship a whole metropolis.

World Partition, HLOD, and large-world streaming are useful later, but they add authoring,
build, and QA overhead. They also make a small binary-map review harder by spreading placed
actors into external actor packages. Phase 1 needs the smallest coherent standard map that can
be inspected, loaded, cooked, and iterated quickly.

## Decision

Keep `Content/Maps/LVL_City.umap` as a standard non-World-Partition level for Phase 1.

Do not enable World Partition, HLOD generation, PCG, ZoneGraph, Mass, or related large-city
streaming/dressing plugins as part of P1-008. Revisit World Partition when the city grows past
the small Phase-1 shell into a whole-metropolis map where streaming cells and HLODs provide
clear value.

## Consequences

- P1-008 keeps all placed presentation Actors in one map asset, avoiding external actor package
  churn for this small greybox.
- Iteration and headless load/cook checks stay simple for the first screenshot-worthy city
  layout.
- The map must remain scoped: no procedural dressing, crowds, traffic lanes, or final-art
  expansion that would require streaming.
- A future metropolis-scale pass must explicitly re-evaluate World Partition and HLOD before
  expanding the city beyond this standard-level approach.

## Alternatives considered

- **Enable World Partition immediately.** Rejected because P1-008 is a compact hand-authored
  greybox; streaming overhead and external actor churn are not justified yet.
- **Create a separate ADR to enable HLOD/World Partition now.** Rejected because the current
  acceptance criteria only require a small playable city shell, and P1-013 owns perf/scalability
  evaluation.
- **Use procedural generation/PCG for districts.** Rejected as out of Phase-1 scope and an
  avoidable dependency before the authored city identity exists.

## 2026-07-25 revalidation — H-6.4

H-6.4 repeated the whole-city gate twice after the H-1.4 facade-richness and H-3.2
selection-indicator passes. Both passes were already co-resident, so the two runs are
honestly labeled current-state milestone replays rather than a fabricated historical A/B.
At 1920×1080, Epic scalability, and full Substrate/ray-tracing/Lumen/VSM/distance-field
fidelity on the RTX 5070 Ti, the independent 2,000-frame captures measured:

- **Gate A:** 193.23 FPS mean (5.1752 ms), 3.22× the 60 FPS target.
- **Gate B:** 189.90 FPS mean (5.2658 ms), 3.17× the 60 FPS target.

Both remained render-thread-bound, with GPU means of 3.42 ms and 3.26 ms. After discarding
400 warmup rows, every measured frame in both 1,600-frame steady-state samples remained at
or above 120 FPS. The slower mean is still roughly 70 FPS above the explicit H-6.4 gate.
Capture commands, hashes, thread/GPU breakdowns, and the per-frame presentation-state analysis
are recorded in
[the Phase-1 perf note](../perf-scalability-phase1.md#10-phase-15-h-64-re-verification-2026-07-25).
Gate B is the stable run: its view-dependent counters stay flat across the measured window,
and its 192.95 mean draw calls land within 1.5% of the P1-013 whole-city baseline, making it
an equivalent-rendering-load comparison rather than a verified identical camera transform.
Gate A carried an active selection state for 44% of its measured frames and still averaged
190.26 FPS over exactly those frames, so this decision does not rest on the cleaner half of
either capture.

**Decision re-confirmed:** keep `LVL_City` as a standard non-World-Partition map. Do not
enable World Partition, HLOD, or PCG for Phase 1.5. The measured margin has not eroded enough
to justify their authoring/build/review cost, and no fidelity setting was lowered to obtain
the result. Re-open this ADR only at the existing metropolis/target-hardware trigger or if a
repeatable whole-city gate falls below 120 FPS or develops material hitch/draw-call/instance
growth.

## Migration / rollback

No migration is required for P1-008: `LVL_City` is authored as a standard level. If a future
phase needs World Partition, create a new ADR or supersede this one, then convert a copy of the
map and validate references, HLOD settings, cook output, and streaming behavior before making
the converted map the project default.
