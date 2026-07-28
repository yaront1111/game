# ADR-0012: Felt-consequence as a first-class requirement

- **Status:** Proposed
- **Date:** 2026-06-27
- **Decision owners:** project lead / design
- **PRD refs:** §2.3, §3 (G3, G6), §5.8 (new), §9.4, §14.6 (new), §20.6 (new), §23.4 (new), §25.7–25.8 (new), §26.5 (new); evidence in [`../feel-audit-2026-06.md`](../feel-audit-2026-06.md)

## Context

A community retrospective on X-COM: Apocalypse — Sentinal's spiritual reference — yields one
thesis: **players never experience the simulation; they experience the feelings it manufactures
at the surface.** Apocalypse shipped a deep, accurate living-city/faction sim and is still
remembered as "great systems, not an easy game to love," because the deep state rarely became a
felt player-facing moment.

The 2026-06 feel audit (12 systems, adversarially verified) found Sentinal's PRD is on the same
trajectory: **0 systems `LANDS`, 11 `AT_RISK`, 1 `PLUMBING_ONLY`, 0 `MISSING`.** The intended
feelings are named in the vision and pillars, and the surfacing *channels* exist (causality
"Why?" paths, notifications, persistent scars) — but the PRD requires data to *become emotion*
in exactly one place: the POC disruption chain (§35.7) + AC-10, where a defended shipment costs
political trust for collateral in two currencies at once. That pattern is a one-off demo, not a
rule. Meanwhile the surfacing layer (§25) is specified as an **information** system (everything
is *traceable*) with no requirement that any change *land emotionally* — it can be implemented
faithfully as a spreadsheet-explainer, which is the §G6 "accounting application" failure.

Left implicit, "make it feel good" stays a hope. Acceptance criteria, tests, and content tasks
have nothing to bind to, so the deep sim ships emotionally inert.

## Decision

**Felt-consequence is a first-class, normative requirement, not an emergent hope.** Concretely:

1. **Two-currency consequence is the standard, not the exception.** A consequential player action
   (a lost/defended shipment, collateral damage, an overreach) MUST, where attributable on known
   evidence, change **both** a material currency (funding/supply/asset) **and** a social currency
   (faction standing / mandate), each with a surfaced explanation referencing the incident. This
   generalizes §35.7/AC-10 from a scripted demo to a standing rule (PRD §14.6, §20.6).
2. **The surface must carry affect, not just information.** The top line of a major causality
   "Why?" or notification MUST dramatize the human and player stake (who/what is harmed, player
   culpability), severity-graded — beyond the inspectable factor list (PRD §25.7).
3. **Atmosphere is driven by threat state.** A normative city-wide *tension level* derived from
   threat/infiltration/suspicion MUST scale lighting, palette, and ambient audio — especially
   during apparent calm. §26.3/§26.4 are upgraded from "desired/placeholder" to MUST (PRD §26.5).
4. **Deliberation costs ground.** Time controls and tactical pause MUST NOT freeze the threat;
   a pause-safe escalation clock advancing on the fixed-step sim clock keeps optimal (paused) play
   from being emotionally flatter than naive play (PRD §23.4, §9.4).
5. **The player always knows what's at stake.** A persistent objective/mandate compass MUST let a
   new player understand the current crisis and a suggested next action without developer
   explanation (PRD §25.8), satisfying the M2 exit criterion.
6. **New pillar §5.8 "Consequence is felt, not just recorded"** anchors the above as design
   philosophy.

These are requirements on *surfacing and consequence*, not on the authoritative simulation. They
do **not** alter the authority model, determinism, or the command/event architecture
(ADR-0001/0002/0010): tension level, escalation clock, and framing are derived **representations**
of authoritative state, computed from the event ledger and known-intelligence — never new
authority.

## Consequences

- Content/feature tasks gain a binding bar: a system is not "done" when its machinery works, but
  when its **felt moment** is surfaced. Definition of Done (§33) gains a feel check for systems
  that carry a player-facing consequence.
- The causality/notification layer (§25) acquires an affective spec, not just an informational one;
  copy and severity become acceptance-relevant.
- **Obligation:** every new consequential command/incident declares its two-currency consequence
  and its surfaced beat. Atmosphere features bind to the tension level. Combat/time features respect
  the escalation clock.
- Tension level and escalation clock are **derived** and deterministic (computed from authoritative
  state + named RNG only); they must not become a back-channel that mutates registries.
- Risk: over-dramatized framing becomes noise. Mitigated by severity-grading and the existing
  notification/auto-pause configuration (§25.5).

## Alternatives considered

- **Leave feel emergent (status quo).** Rejected: the audit shows it does not emerge from accurate
  data on its own; this is the documented Apocalypse failure.
- **One global "juice" pass late in production.** Rejected: surfacing and two-currency consequence
  are systemic contracts other systems bind to; bolting them on late means retrofitting every
  incident/notification path.
- **Per-system, ad-hoc felt moments with no shared rule.** Rejected: inconsistent, untestable, and
  re-litigated per feature; a single normative standard is cheaper and auditable.

## Migration / rollback

Adopt as additive PRD clauses (no renumbering; all new subsections are appended) plus light
amendments to §9.4/§26.3/§26.4. No code exists yet for these surfaces, so adoption is forward-only:
the clauses become acceptance criteria for M2 and the relevant Phase-1.5/Phase-2 tasks. Rollback is
reverting the PRD clauses and this ADR; nothing downstream depends on them until M2 content begins.
Punch-list items 6–8 from the audit remain open and are tracked separately.
