# ADR-0011: Simulation threading / off-game-thread policy

- **Status:** Proposed
- **Date:** 2026-06-24
- **Decision owners:** project lead / architects
- **PRD refs:** §27.19, §28.2, §28.5, §27.7, §42; builds on ADR-0001, ADR-0002

## Context

§28.2 sets an authoritative-sim budget (≈ ≤4 ms average / ≤8 ms 95th-percentile per fixed step at
100k records / 3k vehicles). That is unreachable on the game thread alone at full-city scale.
Deciding the threading model *after* the registries/services exist forces a re-entrancy retrofit
across every system, so the **policy** must be decided in Phase 2 even though the heavy parallelism
lands much later (M2+). The fixed-step clock (ADR-0002) gives a natural batching boundary, and the
data-oriented registries (no per-record tick objects, §28.5) make a clean read/write split feasible.

## Decision

The authoritative simulation is **single-writer per fixed step** with a single cross-thread publish
boundary:

- **One logical owner advances the step.** Registries are mutated only inside the step and only
  through command/transaction services (ADR-0010) — never concurrently, never via locks-around-shared-mutable-arrays.
- **Parallel reads, serial writes.** Heavy embarrassingly-parallel *read* work within a step (route
  planning, audits, pricing, faction utility scoring over disjoint data) MAY run on worker threads
  (UE::Tasks / ParallelFor), but results are **applied single-threaded** at the system's defined
  point in the step order. No system reads another's registry while it is being written.
- **The step may run off the game thread**, provided the *only* cross-thread handoff is a
  **published, immutable snapshot / event batch** produced at end-of-step (copy or pointer-swap,
  never shared mutable access). Representation/UI runs on the game thread and consumes that batch —
  it never reaches into live registries from another thread.
- **Determinism is preserved under parallelism:** parallel work must yield identical results
  regardless of thread scheduling (deterministic reductions, no order-dependent float accumulation),
  guarded by the determinism hash (ADR-0002 / Phase-2 rail).
- Engine ECS/Mass remains **representation-only** (ADR-0001, ADR-0005) and never owns authoritative
  state, even when it caches visible entities on worker threads in Phase 7.

## Consequences

- The §28.2 budget becomes reachable by parallelizing reads while keeping writes serial and
  deterministic.
- Every service is authored with an explicit read-parallel vs write-serial split and no hidden
  shared state; the end-of-step publish is the single cross-thread contract.
- **Obligation:** new systems declare their read/write phases; tests assert thread-scheduling-independent
  results (run a step single-threaded and multi-threaded → identical hash).
- UI/representation is always one step behind the authoritative state (it reads the published batch)
  — acceptable and already implied by the representation model (ADR-0001).

## Alternatives considered

- **Everything on the game thread.** Rejected: misses §28.2 at city scale.
- **Free-threaded registries guarded by locks.** Rejected: lock contention + nondeterministic
  ordering defeats hashing; high complexity.
- **Mass/ECS for the authoritative layer.** Rejected: Mass is representation-only (ADR-0001/0005);
  making it authoritative violates the locked authority model.

## Migration / rollback

Author Phase-2 services thread-aware (clear read/write phases, no hidden shared state) even while
running **single-threaded initially**; flip on the off-thread step + parallel reads only when a
profile shows a §28.2 budget breach. If parallelism introduces nondeterminism that can't be removed,
fall back to single-threaded stepping — the step order and publish boundary are unchanged, so it is a
perf regression, **not** a correctness or save-format change.
