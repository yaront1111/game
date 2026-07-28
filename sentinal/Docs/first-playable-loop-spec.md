# First Playable Loop — "One Watched Delivery" (spec)

> **Status:** Proposed (2026-06-24). The first genuinely *playable, demoable* result on the path from
> the Phase-1 shell to a game — deliberately **much smaller than the full Living Cargo POC gate**
> (PRD §35, AC-01…AC-16). It is the first place Track A (sim spine) and Track B (amazing shell) merge.
> Companion to [`roadmap-to-playable-game.md`](roadmap-to-playable-game.md) (the milestone is called
> out inside Phase 4). PRD framing: §35.1 "watch one real chain… suffer a physical disruption."

## 1. The loop in one sentence

Debug-spawn a crate of serial-numbered rifles in a factory, watch a truck carry it across the city
road graph to the armory through audited transfers with no teleportation, block the bridge mid-route
and watch the truck reroute, and trace any rifle's provenance end-to-end — all record-backed,
deterministic, and pausable.

- **Goal:** get the crate from factory container → truck → armory container, watchable and
  inspectable on- and off-screen.
- **Threat:** a scripted bridge interdiction blocks the route mid-trip; the truck must reroute or
  wait-with-reason.
- **Win/lose read:** crate arrives at the armory (win) vs. the route deadlocks and the shipment is
  stuck with a named reason (lose).

## 2. Scope — what is IN, and what is explicitly OUT (deferred to the full POC gate)

**IN (the minimum to make the loop real):** the fixed-step clock + pause/speed; named RNG; a minimal
command→event bus + ledger; containers + the transfer-transaction service; unique serial items +
provenance query; the strategic road graph + route planner + block-edge command; the vehicle record
carrying route/cargo + strategic fixed-step movement + reroute; one loading transaction at a bay; one
scripted interdiction test command.

**OUT — deferred to the full POC gate (do NOT build these to satisfy the loop):** production recipes
(the crate is **debug-spawned**, no manufacturing — Epic 5.2); pricing/money/orders (5.3); save/load
(5.4); building-module capability (5.1); factions / belief / evidence / relationships (6.2); incident
*records* and reconstruction logistics (6.1.1–6.1.3 — the interdiction here is a bare scripted
**test command** that blocks an edge, it does not yet create an incident/evidence record); the full
representation-tier system beyond what the single hero truck needs.

## 3. The cross-phase task path (build order)

The loop is a thin diagonal slice through Phases 2–4 + one Phase-6 task. Build roughly in this order;
each is an existing board task (epic in parentheses):

1. **Clock & RNG** — `P2-2.1.1` FSntSimClock, `P2-2.1.2` advance hook, `P2-2.1.3` pause/speed,
   `P2-2.1b.1` FSntRngStreams. *(Phase 2)*
2. **Minimal command spine** — `P2-2.2.1` FSntCommand + reason codes, `P2-2.2.2` dispatcher,
   `P2-2.2.3` FSntEvent + ledger, `P2-2.2.4` first mutation command, `P2-2.2.5` `Snt.Sim.AuditAll`
   skeleton. *(Phase 2 — see ADR-0010)*
3. **Containers + transfers** — `P3-3.1.1` FSntContainer, `P3-3.1.2` transfer-order state machine,
   `P3-3.1.3` USntTransferService, `P3-3.1.4` capacity/reservation invariants. *(Phase 3)*
4. **Items + provenance** — `P3-3.2.1` FSntItemRecord (serial), `P3-3.2.3` one-location invariant,
   `P3-3.2.4` provenance query. *(Phase 3)*
5. **Road graph + routing** — `P4-4.1.1` road graph, `P4-4.1.2` route planner, `P4-4.1.3`
   block-edge command. *(Phase 4)*
6. **Vehicle carries cargo & moves** — `P4-4.2.1` extend FSntVehicleRecord (route/progress/cargo),
   `P4-4.2.2` strategic movement processor, `P4-4.2.8` reroute sequence; hero-truck representation via
   the existing tier path (`P4-4.2.3/4/5/7`). *(Phase 4)*
7. **Loading** — `P4-4.3.2` loading/handling transaction at a valid access point. *(Phase 4)*
8. **The threat** — `P6-6.1.4` scripted `Snt.Incident.TriggerInterdiction` (block an edge only).
   *(Phase 6 — the only Phase-6 task in the slice.)*
9. **Milestone tracker** — `P4-FPL` (One Watched Delivery) closes when all acceptance criteria below pass.

Track B polish (camera/HUD/selection/inspector) lands independently and makes the loop look good when
it renders; it is not a build dependency of the loop's logic.

## 4. Acceptance criteria (demoable, observable)

| # | Criterion | Proven by |
|---|---|---|
| **FPL-AC-1** | A debug command spawns N serial-numbered rifle item records into a factory output container; each has a unique `FSntEntityId`, a serial, and a provenance origin. | Headless test + inspector readout |
| **FPL-AC-2** | A transfer order moves the crate factory-container → truck-container **atomically** through `USntTransferService`; no item ever exists in two containers; the move emits ledger events. | `Snt.Sim.AuditAll` passes (one-location invariant) + ledger query |
| **FPL-AC-3** | The truck advances factory → armory by **strategic fixed-step edge progress** (deterministic), visible on the map; progress is computed independent of the Actor transform. | Headless determinism + PIE visual |
| **FPL-AC-4** | Loading happens only at a valid access point/bay after a timer (no teleport); the truck's manifest references the **real item ids**. | Headless test + inspector manifest |
| **FPL-AC-5** | `Snt.Incident.TriggerInterdiction` blocks an edge mid-route; the truck **reroutes or waits-with-reason** and never crosses the blocked edge. | PIE + headless reroute test |
| **FPL-AC-6** | On arrival a transfer moves the crate into the armory container; the **provenance query** traces a rifle factory → truck → armory. | Inspector "Why is it here?" / provenance readout |
| **FPL-AC-7** | Win read = crate in armory; lose read = no-path/deadlocked shipment surfaced with a **named reason** (no silent stall). | PIE both branches |
| **FPL-AC-8** | Clock **pause/speed** controls the whole loop; for a fixed seed + command sequence the determinism hash is identical run-to-run. | `Snt.Sim.*` + determinism-hash harness |
| **FPL-AC-9** | Every entity (crate, rifles, truck, containers) is **record-backed and inspectable on- and off-screen**; no Actor owns persistent state (record survives Actor destroy). | Inspector + the existing `WorldBinding.BindThenDestroySurvives` invariant |

## 5. Debug surface (dev-only, `Snt.*` console)

Read-only inspection stays distinct from state-mutating commands (PRD §30): e.g. `Snt.Demo.SpawnCrate
<factoryId> <count>`, `Snt.Demo.DispatchDelivery <crateId> <armoryId>` (state-mutating, route through
the dispatcher), `Snt.Incident.TriggerInterdiction <edgeId>` (the threat), and read-only
`Snt.Sim.Time`, `Snt.Sim.AuditAll`, `Snt.Provenance <itemId>`, `Snt.Ledger <correlationId>`.

## 6. Definition of "demoable"

A single PIE session, on `LVL_City`, where a human (or a scripted run) can: spawn the crate, dispatch
the delivery, watch the truck route across the city, block the bridge and watch it reroute, see the
crate arrive in the armory, and click any rifle to read its full provenance — with pause/speed working
and nothing teleporting. When all FPL-AC-1…9 pass headless **and** the PIE walkthrough is captured,
`P4-FPL` closes and the project has its first genuinely playable loop. The **full POC gate** (Phases
2–5 + 6.1 + 6.2b, AC-01…AC-16) then upgrades this loop with production, pricing, incidents, factions,
and save.
