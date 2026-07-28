# ADR-0010: Command-processing order & reason-code registry

- **Status:** Proposed
- **Date:** 2026-06-24
- **Decision owners:** project lead / architects
- **PRD refs:** §27.4, §27.8, §27.10, §27.11, §42; refines ADR-0002

## Context

ADR-0002 fixed the *high-level* per-step order (commands → scheduled tasks → movement →
transfers → production → incidents → faction reactions → publish → hash). Phase 2 (Epic 2.2)
implements the actual command→event dispatcher, and two contracts must be pinned **before any
second command producer exists**, because every later system binds to them:

1. The concrete, deterministic order in which buffered commands drain *within* a fixed step.
2. A stable enumerated reason-code registry that every command rejection returns — UI, tests, and
   tutorials bind to these codes.

Leaving either implicit means a later reorder/renumber silently breaks determinism hashes and every
consumer. The registry is write-once today (`Find*` return `const*`); the first mutation path
arrives here, so the boundary must be deterministic and auditable from the first command.

## Decision

Within each fixed step, `USntCommandDispatcher` drains buffered commands in a **single deterministic
order** refining ADR-0002:

- **Producer phases, in order:** (1) player/UI commands, (2) faction/AI commands, (3) story-director
  commands, (4) due scheduled-task commands — then the simulation systems exactly as ADR-0002 lists
  (movement → handling/transfers → production → incidents/evidence → faction reactions) → publish the
  immutable event batch → dev determinism hash → representation/UI consume.
- **Within a phase**, commands execute in **submission order** (stable monotonic insertion index);
  any remaining tie is broken by a **named RNG stream** (ADR-0002), never wall-clock or pointer
  identity.
- Each command returns `ESntCommandResult { Accepted, Rejected }` plus a stable machine-readable
  `ESntCommandReason` drawn from **one central, append-only enumerated registry**. The numeric value
  is the stable contract; its `FText` label is presentation. Reason codes are **never renumbered or
  reused**.
- **Accepted** commands emit ≥1 immutable ledger event (§27.10) with correlation/causation;
  **Rejected** commands emit no state change and carry exactly one reason code.
- The phase order and the reason-code registry are **versioned**. Changing the order is a
  determinism-affecting change requiring a new ADR + re-baselined determinism hashes; the registry
  may only grow.

## Consequences

- Command execution is deterministic and reproducible; the Phase-2 determinism hash guards it.
- UI / tests / tutorials bind to stable numeric reason codes, not strings — localization- and
  refactor-proof.
- **Obligation:** every new command type registers its reason codes in the central registry and
  declares which producer phase it belongs to. No command may mutate a registry outside dispatch.
- Pending commands persisted in a save reference this order/registry version — see migration.

### Implementation status

- P2-2.2.1 (`task-1aca3023`) implements the reason-code-registry half in `SentinalCore`:
  `ESntCommandReason` / `FSntCommandReasonRegistry` in `SntCommandReason.h`, and
  `ESntCommandResult` / `FSntCommand` / `FSntCommandOutcome` in `SntCommand.h`.
- The producer-phase and command-processing-order half remains open pending the P2-2.2.2
  dispatcher.
- `ESntCommandReason` is a plain `UENUM()` rather than `BlueprintType`: UE 5.8 UHT only permits
  `uint8` Blueprint enums, and preserving the ADR's append-only `uint16` headroom is more valuable
  than Blueprint exposure.

## Alternatives considered

- **Execute commands immediately on submission.** Rejected: nondeterministic intra-frame ordering;
  defeats hashing/replay (§29.3, §27.21).
- **Free-text rejection messages.** Rejected: not machine-bindable; brittle for tests/localization.
- **Per-system command queues with independent ordering.** Rejected: cross-system order becomes
  implicit and nondeterministic.

## Migration / rollback

Land with the dispatcher (Epic 2.2), before a second command producer exists. The reason-code
registry is append-only, so it only grows. Reordering producer phases later requires a new ADR,
re-baselined determinism hashes, and a save-compat review (saved pending commands reference the
order version). Rollback within Phase 2 (before persistence) is a code change with no data impact.
