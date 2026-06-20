# Project Sentinal — Documentation

Start here. This folder holds the authored design/architecture docs and decision records.
The **PRD** ([`../prd.md`](../prd.md)) is the normative design source of truth; these docs
explain *how we're executing it* and *where we've decided to diverge*.

## Index

| Doc | What it's for |
|---|---|
| [`../prd.md`](../prd.md) | **The PRD** — product/design source of truth (normative MUST/SHOULD/MAY). |
| [`architecture-overview.md`](architecture-overview.md) | The authority model + target module map + Command/Query/Event boundaries, condensed. Read before writing systems code. |
| [`phase-1-living-city-shell.md`](phase-1-living-city-shell.md) | **Current phase** — playable greybox city + camera/selection/HUD plumbing, look-first. Goals, reuse map, acceptance, Moe-ready task breakdown. |
| [`ADR/`](ADR/) | Architecture Decision Records — one decision per file. See `ADR/_template.md`. |
| [`../../README.md`](../../README.md) | Clone, Git-LFS, build, run, and headless-test quickstart, plus known local build environment caveats. |
| [`../../CLAUDE.md`](../../CLAUDE.md) | Agent/developer quickstart: build/test commands, conventions, hard rules. |

## Architecture Decision Records

| ADR | Title | Status |
|---|---|---|
| [0001](ADR/0001-authoritative-simulation-and-representation.md) | Authoritative simulation & representation | Accepted |
| [0002](ADR/0002-fixed-step-and-determinism.md) | Fixed-step clock & determinism | Accepted |
| [0003](ADR/0003-persistent-id-and-save-schema.md) | Persistent IDs & save schema | Accepted |
| [0004](ADR/0004-road-graph-and-zonegraph-mapping.md) | Project road graph ↔ ZoneGraph mapping | Proposed |
| [0005](ADR/0005-ue-experimental-feature-policy.md) | UE experimental-feature policy | Accepted |
| [0006](ADR/0006-phase-1-city-shell-first-sequencing.md) | Phase 1 starts with the city shell (sequencing) | Accepted |

## How we work

- **Source of truth:** PRD for *what*, ADRs for *consequential how/why*, phase docs for
  *current execution*. Code never silently contradicts the PRD — divergence ⇒ ADR (PRD §0).
- **Definition of Done** (PRD §33): acceptance met · `sentinalEditor` compiles · tests pass ·
  no new invariant violations · data assets validate · player text is `FText` · authority
  boundaries respected · diff is intentional. *"Works in PIE" is not Done.*
- **Increments:** smallest coherent change, compile after each C++ batch, review the diff,
  report results honestly.
