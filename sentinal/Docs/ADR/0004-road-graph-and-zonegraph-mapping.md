# ADR-0004: Project road graph ↔ ZoneGraph mapping

- **Status:** Proposed
- **Date:** 2026-06-20
- **Decision owners:** project lead
- **PRD refs:** §11.1, §14, §15, §27.16, §41

## Context

Shipments route over a city road network and must survive saves and editor/ZoneGraph rebuilds.
ZoneGraph (an available, not-yet-enabled plugin) handles local lane geometry/flow, but its
lanes are not stable identifiers and a rebuild could silently invalidate saved routes.

## Decision

The project owns a **stable strategic road graph** as the routing authority:

- `RoadNode` (stable id, position, junction/access metadata) and `RoadEdge` (stable id,
  from/to, length, direction, capacity, base speed, allowed vehicle tags, condition/blockage,
  risk/territory, **ZoneGraph lane mapping**).
- Route plans reference **project edge ids + a graph version**, never raw ZoneGraph lanes.
- A cook/editor build step **validates or rebuilds the ZoneGraph↔edge mapping while preserving
  stable project edge ids**; a ZoneGraph rebuild must not silently invalidate saved routes.

**Phase 1 does not enable ZoneGraph.** Ambient traffic uses NavMesh + EQS (already wired). This
ADR is **Proposed** and is ratified when strategic routing/traffic work begins.

## Consequences

- Saved routes are robust to visual lane regeneration.
- Enabling ZoneGraph/Mass becomes a deliberate, testable step (see ADR-0005) with a mapping
  validator, not a drive-by plugin toggle.

## Alternatives considered

- **Route directly on ZoneGraph lanes.** Rejected: lanes aren't stable ids; rebuilds break
  saves (§41 risk row).
- **Pure NavMesh routing for shipments.** Rejected for strategic logistics: no stable
  edge identity, capacity, congestion, or blockage semantics the economy needs.

## Migration / rollback

Adopt before persistent shipment routes exist. If ZoneGraph proves unsuitable, the strategic
graph stands alone (NavMesh/spline lane following) without changing saved route identity.
