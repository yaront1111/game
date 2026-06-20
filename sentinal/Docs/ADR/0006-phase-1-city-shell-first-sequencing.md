# ADR-0006: Phase 1 starts with the city shell (sequencing)

- **Status:** Accepted
- **Date:** 2026-06-20
- **Decision owners:** project lead
- **PRD refs:** §0, §2, §5.7, §7.2, §27.1, §27.14, §38, §45

## Context

The PRD prescribes a **foundation-first** sequence: implement the authoritative simulation core
(SNT-000→006) *before* any city art, and explicitly warns (PRD §38): *"Do not begin with city
art, Mass traffic crowds, or combat. They can demonstrate activity while hiding a broken
authority model."* The "First AI work order" (§45) is the simulation shell, not visuals.

The project lead has instead chosen to **start with the visible city + interaction "plumbing"
(camera, selection, HUD), with the city's look as a first-class concern**, to be built upon
incrementally (potentially via the Moe task board). This inverts §38/§45. PRD §0 requires that
such a conflict be recorded as an ADR rather than silently changing the design — this is that
ADR. PRD §38 itself permits resequencing *"unless an ADR changes dependencies."*

## Decision

**Phase 1 ("Living City Shell") builds the playable greybox city + camera/selection/HUD before
the deep simulation systems** — *but* it carries the minimum authority-safe scaffolding so the
PRD's locked authority model (ADR-0001) is never violated:

1. Introduce **`SentinalCore`** with `FSntEntityId` and a **thin building/vehicle registry**
   (plain data, no UObject-per-record) now.
2. Every selectable city object (`ASntBuilding`, `ASntVehicle`) is a **representation bound to a
   record** via `USntWorldBindingComponent` — an Actor never owns persistent state.
3. Camera/selection/HUD are presentation: they **read records and (later) submit commands**;
   they never mutate registry state directly.
4. The deep systems (cargo/transactions, production, factions, incidents, economy, save/load of
   campaign state, determinism clock) are **deferred to Phase 2+**, layered onto the shell
   without rework. Heavyweight engine systems (Mass/ZoneGraph/SmartObjects/PCG, World
   Partition) remain **not enabled** until their own ADRs (see ADR-0004, ADR-0005).

Reuse the existing **Strategy template** (camera/selection/HUD/input) and the LevelPrototyping
greybox kit rather than building presentation from scratch.

## Consequences

- **Pro:** early, motivating visual target; camera/interaction feel validated immediately; a
  real stage for later systems; concrete content to test against; cheap reuse of the template.
- **Con / accepted risk:** the §38 hazard — visuals masking a weak authority model. **Mitigated**
  by the binding rule (#2) and by keeping the thin registry as the source of truth for anything
  selectable. The mitigation is itself an acceptance criterion (P1-AC-7).
- **Obligation:** no Phase-1 task may make an Actor authoritative or require a later rewrite to
  introduce records. If one appears to, stop and raise a follow-up ADR (PRD §0).
- This ADR **changes the dependency order** of PRD §38 for Phases 1–2 only; the eventual system
  set and the locked authority model (PRD §42, ADR-0001/0002/0003) are unchanged.

## Alternatives considered

- **Follow §45 exactly (sim core first, visuals later).** The PRD's recommendation; lower
  architectural risk, but defers the visual/interaction validation and motivation the lead wants
  first. Not chosen, by product call.
- **City visuals with Actor-owned state, retrofit records later.** Rejected: that *is* the §38
  failure mode and would force a painful re-architecture; violates ADR-0001.

## Migration / rollback

The shell is additive. If the city-first approach stalls, the foundation work (SNT-000→006) can
proceed in parallel/ahead without discarding Phase 1 — the `SentinalCore` ids and thin registry
introduced here are exactly the first pieces of that foundation, so the two paths converge
rather than conflict.
