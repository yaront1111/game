# ADR-0005: UE experimental-feature policy

- **Status:** Accepted
- **Date:** 2026-06-20
- **Decision owners:** project lead
- **PRD refs:** §8 (AI tooling), §27.15, §32, §41

## Context

The project uses UE 5.8 systems of varying maturity. The enabled MCP plugins
(`ModelContextProtocol`, `MCPClientToolset`) are **Experimental**; PCG, Mass*, ZoneGraph,
SmartObjects are available at varying stability. Experimental features can change behavior or
APIs across engine updates, and must never become an authoritative gameplay dependency.

## Decision

- Authoritative simulation logic **must not depend on any Experimental feature.** Experimental
  systems are used only behind **adapter boundaries** with a defined fallback.
- **Before relying on any Experimental feature for shipping**, write an ADR documenting the
  fallback behavior.
- **Unreal MCP is local development tooling only** — never a runtime/shipping dependency. Keep
  it bound to loopback; issue editor tool calls **serially**; all MCP-driven changes are
  source-controlled and reviewed (PRD §32).
- **No runtime LLM dependency** in the simulation or POC; authored templates first (PRD §22.4).
- An AI agent **must not** upgrade the engine or add third-party/marketplace plugins without an
  approved ADR.

## Consequences

- The simulation stays portable across engine point releases.
- Enabling each heavyweight system (Mass/ZoneGraph/SmartObjects/PCG for authority-adjacent use)
  is gated behind its own ADR + adapter + fallback.
- MCP and any future generative tooling accelerate *development*, never *runtime*.

## Alternatives considered

- **Adopt Experimental features directly in core systems.** Rejected: §41 "Experimental UE
  feature changes" risk; would couple saves/determinism to unstable behavior.

## Migration / rollback

Per-feature: if an Experimental dependency destabilizes, fall back to the documented adapter
alternative without touching authoritative state or save schema.
