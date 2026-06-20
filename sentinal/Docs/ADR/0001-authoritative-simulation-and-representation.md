# ADR-0001: Authoritative simulation & representation

- **Status:** Accepted
- **Date:** 2026-06-20
- **Decision owners:** project lead
- **PRD refs:** §5.1, §12, §27.1, §27.3, §27.14, §42

## Context

The product promise is *physical & causal continuity*: important goods, vehicles, weapons, and
buildings have a persistent location, owner, container, route, and history. UE makes it
tempting to store gameplay state on Actors and let World Partition stream them — which would
silently destroy state when cells unload and cannot scale to tens of thousands of records.

## Decision

The **authoritative city is a persistent simulation** held in plain-data registries and
services. Unreal **Actors, Mass entities, meshes, widgets, particles, and physics bodies are
representations** of that simulation, never its owner.

- No Actor/UObject is authoritative over persistent state.
- No UObject/Actor per stored item (PRD §28.5).
- A representation streaming out or being destroyed never erases authoritative state (only an
  explicit gameplay command destroys the represented entity).
- Ownership lifetime: `USntSimulationSubsystem` (GameInstance) owns the sim and survives world
  transitions; `USntWorldRepresentationSubsystem` (World) binds the current `UWorld`.

## Consequences

- Save/load, streaming, and scale become tractable; the city simulates while unloaded.
- Every visible city object needs a binding path to its record
  (`USntWorldBindingComponent`) — a small, upfront cost.
- Phase 1 must honor this even while building visuals first (see ADR-0006): selectable city
  objects are backed by records.

## Alternatives considered

- **Actor-owned state + World Partition persistence.** Rejected: loses state on stream-out,
  Actor/UObject explosion, fails the §28 scale targets.
- **Full-ECS for everything (Mass as the source of truth).** Rejected for authority: Mass is a
  representation/cache layer here; authoritative economy logic stays custom & deterministic.

## Migration / rollback

Foundational; rollback would invalidate the product premise. Any deviation must be a new ADR
superseding this one, with a save-migration and scale plan.
