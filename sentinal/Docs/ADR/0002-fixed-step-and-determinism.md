# ADR-0002: Fixed-step clock & determinism

- **Status:** Accepted
- **Date:** 2026-06-20
- **Decision owners:** project lead
- **PRD refs:** §9.4, §27.7, §27.8, §27.9, §29.3, §42

## Context

The simulation must produce identical results for a given seed + command sequence regardless of
render frame rate or time-acceleration, to enable determinism tests, regression reproduction,
and trustworthy save/load. Render-`DeltaSeconds`-driven logic and global RNG break this.

## Decision

Authoritative simulation advances on an **integer fixed-step clock**, decoupled from rendering.

- Base tick quantum ~**100 ms** of simulation time; time is a signed 64-bit tick count.
- **Pause** stops command execution and scheduled advancement (except explicitly pause-safe
  UI/debug work); speed levels advance a deterministic number of fixed ticks.
- Each step follows a **stable processing order** (commands → due scheduled tasks → route
  movement → handling/transfers → production → incidents/evidence → faction reactions → publish
  event batch → determinism hash in dev → representation/UI consume). Reordering requires a new
  ADR + determinism tests.
- **Named deterministic RNG streams** seeded by campaign seed + stable context (system, entity,
  decision sequence). Never global `rand()`/`FMath::Rand`. Visual-only randomness may be
  nondeterministic if it cannot affect simulation.

## Consequences

- Determinism tests (PRD §29.3) and replay/debug (§27.21) become possible.
- All authoritative systems must schedule work via the clock, not Tick.
- Phase 1's presentation (camera/HUD) is exempt — it's not authoritative. The clock matters
  once Phase 1's shell starts feeding the sim (Phase 2).

## Alternatives considered

- **Variable timestep with accumulators.** Rejected: float drift defeats determinism/hashing.
- **Per-actor Tick for economy.** Rejected: nondeterministic ordering, scale cost (§28.5).

## Migration / rollback

Establish the clock before authoritative systems land. Changing the quantum or step order later
is a schema-affecting change requiring a migration + re-baselined determinism hashes.
