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
| [`content-verification-checklist.md`](content-verification-checklist.md) | How to confirm a content asset is real via the MCP (open + parent/components/assignments + screenshot) — never file-exists/compiles alone. Adopted in R2. |
| [`perf-scalability-phase1.md`](perf-scalability-phase1.md) | **Phase-1 perf & scalability** — whole-city camera frame-time (baseline vs tuned) + dev-machine spec, the scalability defaults set, and the HLOD/World-Partition defer recommendation. P1-014 cites these numbers for AC-8. |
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
| [0007](ADR/0007-template-trim-quarantine.md) | Template trim: keep Strategy, quarantine TwinStick + TopDown character/combat | Accepted |
| [0008](ADR/0008-world-partition-deferral.md) | Defer World Partition for LVL_City | Accepted |
| [0009](ADR/0009-mcp-editor-toolsets-content-authoring.md) | First-party UE MCP editor toolsets for content authoring | Accepted |

## How we work

- **Source of truth:** PRD for *what*, ADRs for *consequential how/why*, phase docs for
  *current execution*. Code never silently contradicts the PRD — divergence ⇒ ADR (PRD §0).
- **Definition of Done** (PRD §33): acceptance met · `sentinalEditor` compiles · tests pass ·
  no new invariant violations · data assets validate · player text is `FText` · authority
  boundaries respected · diff is intentional. *"Works in PIE" is not Done.*
- **Increments:** smallest coherent change, compile after each C++ batch, review the diff,
  report results honestly.
