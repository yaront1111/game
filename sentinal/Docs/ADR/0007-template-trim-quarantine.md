# ADR-0007: Template trim quarantine

- **Status:** Accepted
- **Date:** 2026-06-20
- **Decision owners:** Project lead
- **PRD refs:** sections 27.2, 32.5, 42; ADR-0006

## Context

Project Sentinal was bootstrapped from Unreal template content and currently ships three
presentation paths:

- the Strategy variant, which Phase 1 extends for city camera, selection, HUD, and entity
  presentation;
- the TwinStick variant, including `Source/sentinal/Variant_TwinStick/**` and
  `Content/Variant_TwinStick/**`; and
- TopDown character/controller/game-mode template pieces, including `sentinalCharacter.*`,
  `BP_TopDownCharacter`, `BP_TopDownController`, `BP_TopDownGameMode`, and `Lvl_TopDown`.

The Phase 1 plan deliberately keeps the Strategy variant as the playable shell foundation.
PRD section 42 forbids ad-hoc bulk deletes or renames without a reference scan and reversible plan,
so removing template content now would be premature.

Reference scan evidence collected for this decision:

- `Source/sentinal/Variant_Strategy/**` has zero matches for `sentinalCharacter` or
  `TwinStick`.
- `Config/DefaultEngine.ini` still points `GameDefaultMap` and `EditorStartupMap` at
  `/Game/TopDown/Lvl_TopDown.Lvl_TopDown`, and `GlobalDefaultGameMode` at
  `/Game/TopDown/Blueprints/BP_TopDownGameMode.BP_TopDownGameMode_C`.
- A binary reference scan of `BP_TopDownGameMode.uasset` finds `DefaultPawnClass`,
  `/Game/TopDown/Blueprints/BP_TopDownCharacter`, and
  `/Game/TopDown/Blueprints/BP_TopDownController`.
- `AsentinalGameMode`, `AsentinalPlayerController`, the Strategy C++ classes, and the
  `BP_Strategy*` Blueprint assets exist and are the scaffolding to preserve.

## Decision

We will keep and extend the Strategy variant as Phase 1's foundation.

We will preserve the base `AsentinalGameMode` and `AsentinalPlayerController` scaffolding
until tracked refactors replace the template naming and behavior.

We will quarantine, but not delete or rename, the unused template paths:

- `Source/sentinal/Variant_TwinStick/**`;
- `Content/Variant_TwinStick/**`;
- `Source/sentinal/sentinalCharacter.*`;
- TopDown character/controller/game-mode assets: `BP_TopDownCharacter`,
  `BP_TopDownController`, `BP_TopDownGameMode`, and `Lvl_TopDown`; and
- TwinStick combat/pickup/projectile/spawner/UI assets under the Variant_TwinStick content
  root.

Quarantine means these paths are not part of the intended city play path, are not extended
for Phase 1 city work, and may only be removed by a later tracked task that follows the
rollback plan below.

This ADR does not repoint the default/startup map or global GameMode. P1-008 owns the
future change from the current TopDown defaults to `/Game/Maps/LVL_City` and a
Strategy-derived city GameMode. The city path resolves to Strategy/base-only after that
P1-008 repoint lands.

## Consequences

Phase 1 workers should build new city presentation on the Strategy path and should not add
new dependencies from city code, maps, or assets to TwinStick or TopDown character/combat
classes.

TopDown remains the current default editor/startup map until P1-008. That is intentional in
this task to avoid pointing the project at a not-yet-existing `LVL_City` map or taking over
P1-008 acceptance scope.

This ADR is documentation and build hygiene only. It adds no runtime behavior and no new
C++ logic, so no new automation test is required for the ADR itself. The regression
obligation is that the existing Sentinal automation suite and `sentinalEditor` build remain
green.

Because quarantined assets remain in the repository, scans and build times may still include
unused template content until the later removal task.

## Alternatives considered

Delete TwinStick and TopDown character/combat content now.

: Rejected. This violates the reversible-delete rule in PRD section 42, risks breaking hidden
  Blueprint or map references, and would mix a documentation decision with a large binary
  asset removal.

Leave all template paths undocumented.

: Rejected. Without an ADR, future work can accidentally extend TwinStick or TopDown
  character paths and make the Phase 1 Strategy foundation ambiguous.

Repoint default maps and GameMode in this task.

: Rejected. P1-008 owns `LVL_City` creation and default/startup map ownership. Repointing
  now would collide with that task and could point the editor at missing content.

## Migration / rollback

Future removal criteria:

1. P1-008 has repointed the default/startup map and GameMode to the city map and
   Strategy-derived city GameMode.
2. A binary asset reference scan over kept `Content/**` paths finds zero references from
   kept assets to quarantined TopDown/TwinStick assets.
3. Source scans find zero city-path includes/usages of `sentinalCharacter` and
   `Variant_TwinStick`.
4. `sentinalEditor` builds clean and the Sentinal automation suite passes before and after
   the removal.

Removal sequence for a later tracked task:

1. Confirm no default map, startup map, GameMode, input mapping, or kept Blueprint points at
   TopDown or TwinStick classes/assets.
2. Run and record the source and binary content reference scans.
3. Remove or replace any remaining kept Blueprint/map references.
4. Delete the quarantined TwinStick source/content, `sentinalCharacter.*`, and TopDown
   character/combat assets.
5. Remove unused `sentinal.Build.cs` include paths and dependencies that only served the
   deleted template paths.
6. Regenerate project files, rebuild `sentinalEditor`, and rerun the Sentinal automation
   suite.

Rollback is to revert the future removal commit. This ADR keeps the current task reversible
by making no asset/source deletions itself.
