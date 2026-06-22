# ADR-0008: Defer World Partition for LVL_City

- **Status:** Accepted
- **Date:** 2026-06-20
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

## Migration / rollback

No migration is required for P1-008: `LVL_City` is authored as a standard level. If a future
phase needs World Partition, create a new ADR or supersede this one, then convert a copy of the
map and validate references, HLOD settings, cook output, and streaming behavior before making
the converted map the project default.
