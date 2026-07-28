# Feel Audit — does the PRD earn its continuity as *feel*? (2026-06)

- **Date:** 2026-06-27
- **Anchors:** [`ADR/0012-felt-consequence-first-class.md`](ADR/0012-felt-consequence-first-class.md)
- **Status:** analysis complete; recommendations partially implemented in PRD (see *Implementation* below)

## Why this exists

Project Sentinal is the legally-distinct, modern resurrection of X-COM: Apocalypse's best
ideas. Two community retrospectives on Apocalypse (r/patientgamers
["great premise but flawed execution"](https://www.reddit.com/r/patientgamers/comments/x8z53y/),
and the r/Xcom "resurrecting Apocalypse" thread) produced one core thesis worth auditing the
PRD against.

**The thesis — "the feel is the product."** Players never praise the simulation as a system;
they remember *feelings* tied to concrete moments. The persistent simulation (records,
persistent IDs, cargo continuity, faction state, the authority model) is **invisible
plumbing**. It earns its engineering *only* insofar as it reliably **manufactures feelings at
the player-facing surface**: ownership you can lose, a world that holds a grudge, freedom to be
a menace, dread that flips to triumph, authored physical consequence, and stories you tell
about yourself.

**The acceptance test — "the stray-missile-hits-Marsec test."** In Apocalypse, a stray missile
hitting a Marsec building cut your new armor next week — combat consequence in **two
currencies at once** (funding + faction relations). That is causal continuity *becoming a
feeling* (regret, restraint, caution). For each system: what is its concrete "stray-missile"
moment — the specific player-facing payoff a player would tell a story about? If a persistence
feature can't produce one, it is continuity-for-its-own-sake.

**Verdict rubric.** `LANDS` = machinery **and** a surfaced felt moment are both specified.
`AT_RISK` = the feeling is named in vision/pillars but the spec under-specifies how it reaches
the surface, so it could ship invisible. `PLUMBING_ONLY` = machinery specified, no felt payoff.
`MISSING` = neither.

## Method

A multi-agent audit (12 system auditors → 12 adversarial verifiers → 1 synthesizer; ~1.2M
tokens). Each auditor read its PRD sections, grepped the wider PRD for how the payoff is
*surfaced*, and returned a structured verdict; each verdict was adversarially re-read by a
second agent before counting.

## Scoreboard

**0 LANDS : 11 AT_RISK : 1 PLUMBING_ONLY : 0 MISSING.**

| System | Verdict | Intended feeling |
|---|---|---|
| Combat / time / difficulty (§23, §9.4, §6.3) | **PLUMBING_ONLY** | White-knuckle dread → earned triumph — that survives optimization |
| Atmosphere: tone, art, lighting, audio (§7, §26) | AT_RISK | Anticipatory dread humming under the bright surface during calm |
| Citizens & story director (§21–22) | AT_RISK | Emergent self-stories — attachment and loss you narrate about named people |
| Physical object model + city graph (§11–12) | AT_RISK | Ownership you pre-stage / intercept / lose; player-authored geography |
| Truth, evidence & belief (§18) | AT_RISK | Paranoia — acting on a believed truth that turns out wrong |
| Alien infiltration (§19) | AT_RISK | Creeping distrust of factions you can't be sure are compromised |
| Factions: state, relationships, autonomy (§16) | AT_RISK | A world that holds a grudge that later bites you |
| Player authority & political mandate (§8, §17) | AT_RISK | The sting of constrained authority; mission-vs-mandate choice |
| Incidents, collateral & reconstruction (§20) | AT_RISK | Regret / restraint: "I shouldn't have fired near that building" |
| Production & economy (§13) | AT_RISK | Scarcity-as-pressure; the tense, costly recovery choice |
| Logistics, shipments & interception (§14–15) | AT_RISK | Gut-punch of losing a tracked convoy + a grudge toward who took it |
| Surfacing layer: City View / Inspector / Causality / Notifications (§25) | AT_RISK | Comprehended consequence that *lands* emotionally |

## Headline

The PRD names the intended feeling almost everywhere (vision §2.2/§2.3, pillars §5) and has
built the *channels* to deliver it (causality "Why?" paths, notifications, persistent scars) —
but in only **one** place does it require data to *become emotion*. Everywhere else it
specifies deep machinery and trusts feel to emerge from accurate data. That is the Apocalypse
failure mode: great systems, emotionally inert at the surface. The good news in *zero MISSING*:
this is a **conversion problem, not an architecture problem** — editable, not a rebuild.

## The templates that already work

Two patterns carry the entire emotional load and should be cloned across every system:

- **The POC disruption chain (§35.7, lines 2436–2443) + AC-10 (§36).** A bridge defense damages
  a Marsec-equivalent structure: you *gain* respect for saving the shipment but *lose* political
  trust for collateral — a two-currency, attribution-gated consequence with a visible explanation
  referencing the incident. **This is the stray-missile test, fully realized.** Its only flaw:
  it's a one-off scripted scenario, not a general rule.
- **The Causality "Why?" path (§25.4).** `Rifle price +34%` → `Bridge closure +8%` →
  `Supplier distrust surcharge +6%`, each linking back to the incident/faction. The one place a
  damaged relationship axis becomes a concrete player-facing cost. It's an *illustrative example*,
  not an AC-required driver, and inspector-gated rather than pushed as a beat.

## The dangerous gaps (ranked by centrality to the player fantasy)

1. **Continuity core — the marquee geography payoff is unspecified (§11–12).** The product's
   defining promise (§2.4), yet "geography / pre-position / stage" appears nowhere; loading bays
   and roof pads are fields tied to no player tactic. *Fix:* a physical cache/garrison verb that
   exploits building access points (incl. other factions' buildings) with a surfaced response beat.
2. **Atmosphere — no threat-driven dread dial (§7, §26).** The bright look is asserted; tone §7.3
   steers away from grim; lighting §26.3 is "desired" and audio §26.4 "placeholder," neither bound
   to threat state. *Fix:* a normative city-wide tension level that MUST scale
   lighting/palette/ambience during calm.
3. **Combat dread→triumph is absent AND mechanically undermined (§23, §9.4) — the only
   PLUMBING_ONLY.** RTS + unlimited tactical pause + per-category auto-pause with zero counterweight
   reproduces Apocalypse's exact "sensible but lost its charm" failure. *Fix:* a pause-safe
   escalation clock so deliberation costs ground.
4. **Truth/belief gap is debug-only (§18).** The one place truth and belief sit side-by-side is
   gated to dev builds (§25.6); the shipping player never feels the delta. *Fix:* a first-class
   misattribution storylet surfaced in the Incident & Evidence View.
5. **Factions record the ledger entry but never the bite (§16).** AC-10 stops at "axis changes +
   explanation"; autonomous action lives in debug; §25.5 has no "ally defected / faction refused
   you" category. *Fix:* threshold crossed → a player-facing adverse action within N days, pushed
   as a notification.
6. **Authority never says "no" (§8, §17).** Rich constraint vocabulary, but no refusal UX and
   every Why?-example is economic. *Fix:* one worked two-currency overreach beat + one hard
   rules-of-engagement refusal that blocks an order with a readable reason.
7. **Collateral has no pre-action restraint and the bite only lives in the POC (§20).** *Fix:* a
   targeting-time collateral-risk preview + a post-incident consequence card linked to the
   persistent scar.
8. **Economy surfaces explanations, not consequences (§13).** Price breakdowns, never the felt
   cost or the tense recovery *decision*. *Fix:* a forced recovery-decision card where unmet
   demand visibly costs something the player wants.
9. **Convoy loss never reaches two currencies (§14.5).** The loss surfaces as a toast + downstream
   numbers; the only grudge is the world's against *you*. *Fix:* every interception emits a "loss
   dossier" (named convoy, believed interceptor, standing grievance/reprisal hook).
10. **Self-stories deferred (§21–22).** No worked storylet, named-agent roster is a POC exclusion,
    "memorials" (§26.1) never wired to a named death. *Fix:* wire named-agent death to an obituary
    + persistent memorial + roster gap; add a storylet diversity budget.

## Cross-cutting: is the surfacing layer adequate?

**The make-or-break finding — answer: not yet, by a single fixable category error.** §25 is
specified as an *information* system, not a *feeling* system. It nails comprehension — the
Why?-path (§25.4), inspectable provenance (§25.3), overlays (§25.2), structured notifications
(§25.5) — every causal chain the §11–20 systems generate is *traceable*. But nowhere does §25
specify converting accurate data into affect: no tonal framing tying a change to player
culpability, no severity-graded dread, no emotional copy. It can be built faithfully as a clean
spreadsheet-explainer — precisely the G6 "accounting application" trap and the community's #1
complaint, "bright with no dread underneath." §26 can't rescue it: the two channels that carry
dread (lighting, audio) are "desired"/"placeholder," bound to nothing in the sim. And §25 ships
**no onboarding surface at all**, though milestone M2 demands a new player understand a crisis
"without developer explanation."

## Punch-list

1. Promote the §35.7 two-currency consequence from one-off POC to a **general rule** for
   interception-loss (§14.5) and collateral (§20). *(stray-missile test)*
2. Add a normative city-wide **tension level** that MUST drive lighting/palette/ambience during
   calm; upgrade §26.3/§26.4 from "desired/placeholder" to MUST. *(bright with no dread underneath)*
3. Add a **pause-safe escalation clock** to §23/§9.4 so pause/slow speed don't freeze the threat.
   *(optimal play must not be flatter than naive)*
4. Add a **felt-consequence framing** requirement to §25.4/§25.5 — the top causality/notification
   dramatizes the human + player stake. *(surface carries the feel)*
5. Add a **persistent objective/mandate compass** to §25 to satisfy M2's no-explanation
   onboarding bar. *(players couldn't tell what to work toward)*
6. Add a **physical pre-positioning/cache verb** to §12 exploiting building access points. *(persistent
   geography → player-authored tactics)*
7. Add **change-to-bite loops** + a new §25.5 "faction turned hostile / ally defected" category.
   *(world holds a grudge)*
8. Add one **worked end-to-end storylet** + a storylet diversity budget (§22), wire named-agent
   death to memorials, add a first-class misattribution storylet (§18/§19) outside debug.
   *(repetition kills; self-stories; paranoia)*

## Implementation status (this pass)

Punch-list items **1–5** are implemented as additive PRD clauses, anchored by ADR-0012:

| Item | PRD clause(s) added/amended |
|---|---|
| 1 | §5.8 (pillar), §14.6, §20.6 |
| 2 | §26.5, §26.3 & §26.4 (amended), §25.2 (bullet) |
| 3 | §23.4, §9.4 (amended) |
| 4 | §25.7 |
| 5 | §25.8 |

Items **6–8** remain open and should land as design tasks on the Phase-1.5 hardening track.
