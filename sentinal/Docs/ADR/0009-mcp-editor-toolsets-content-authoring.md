# ADR-0009: First-party UE MCP editor toolsets for content authoring

- **Status:** Accepted
- **Date:** 2026-06-21
- **Decision owners:** Sentinal Phase 1 team / project lead
- **PRD refs:** §8 (AI tooling), §27.15, §32 (agent rules), §33 (content DoD); builds on **ADR-0005** (UE experimental-feature policy)

## Context

Phase-1 content tasks shipped hollow assets (byte-identical block Blueprints, empty input
assets) because they were marked done on "file exists / compiles." The root cause was **not**
a missing tool: it was that the UE 5.8 first-party **MCP editor-action toolsets** (the
`EditorToolset` family — scene/actor/material/lighting/screenshot/camera/PIE, ~250 tools — plus
`PCGToolset`) ship as **Experimental** plugins that **default OFF**. Only `MCPClientToolset`
(an outbound adapter with no editor-action verbs) was originally enabled, so the editor exposed
no way to place actors, set properties, or capture screenshots, and no machine-verifiable
content DoD was possible.

Two questions had to be settled: (1) **which** MCP stack to adopt — the first-party Epic
toolsets or a third-party Unreal-MCP server (e.g. `mcp-unreal`, `Autonomix`, `AgenticLink`);
and (2) how to enable the editor-action toolsets without ever making them a shipping
dependency. ADR-0005 already established that Unreal MCP is local development tooling only,
loopback-bound, serial, source-controlled, and never authoritative; this ADR is the per-feature
record ADR-0005 requires before relying on these Experimental toolsets.

## Decision

1. **Use the first-party UE 5.8 MCP editor toolsets** for all content **authoring, inspection,
   and verification**. Enable, in `sentinal.uproject`, the Epic plugins: `ModelContextProtocol`
   + `MCPClientToolset` (the server/adapter), `ToolsetRegistry`, `EditorToolset`, `PCGToolset`,
   `AIModuleToolset`, `AIAssistant`, `PythonScriptPlugin`, `RemoteControl`, plus our own
   editor-only `SentinalCityToolset`. All nine Epic plugins resolve under
   `…/UE_5.8/Engine/Plugins/Experimental/…` (and `…/VirtualProduction/RemoteControl`) — **first
   party, zero third party**.

2. **Reject third-party Unreal-MCP servers** (`mcp-unreal`, `Autonomix`, `AgenticLink`, and
   similar). Rationale: (a) they introduce **third-party IP / licensing** and a supply-chain
   surface the agent rules forbid without a separate ADR; (b) they add an **extra binary/server**
   to install and trust; (c) the first-party toolsets already cover the needed surface
   (scene/actor/object/material/static-mesh/blueprint/datatable/screenshot/PIE) and are
   maintained with the engine. No third-party plugin, binary, or server is added by this
   decision.

3. **Reaching the tools — the `call_tool` gateway.** `bEnableToolSearch=true`, so a bare
   `tools/list` shows only the gateway verbs `list_toolsets` / `describe_toolset` / `call_tool`.
   **"list shows nothing useful" ≠ "no tools."** Discover with `list_toolsets` →
   `describe_toolset <name>`, then invoke any of the ~250 tools through `call_tool`
   `{toolset_name, tool_name, arguments}`. Drivers: native MCP tools
   (`mcp__unreal__list_toolsets` / `describe_toolset` / `call_tool`) or the raw shell client
   `python tools/mcp.py`.

4. **Editor-only / dev-only / loopback boundary.** The MCP stays bound to **loopback
   `127.0.0.1:8000`**; editor calls are issued **serially** (never overlap mutations). Every
   MCP/editor-action plugin is **scoped to the Editor target only** via
   `"TargetAllowList": ["Editor"]` in `sentinal.uproject`, so **none cooks into the shipped
   `sentinal` Game build**. This is load-bearing for the three plugins that expose **Runtime**
   modules (`ModelContextProtocol`, `RemoteControl`, `PythonScriptPlugin`); the toolset plugins
   are already `EditorOnly` by descriptor and are scoped explicitly for auditability (matching
   the existing `ModelingToolsEditorMode` convention). `PCG` runtime is pulled only transitively
   by the editor-only `PCGToolset`, so it never reaches the game (consistent with ADR-0008).
   `StateTree`/`GameplayStateTree` are **not** scoped — they are genuine game-runtime deps.

5. **Authoritative game logic stays in reviewable, source-controlled C++.** The MCP authors
   **presentation/assets only** — Blueprints, materials, level placement, screenshots — never
   simulation logic, records, registries, or commands (PRD §27, ADR-0001/0005). MCP-authored
   content is committed and reviewed like any other change.

6. **Content DoD is now machine-verifiable (PRD §33).** A content task is **not** done on
   "file exists / compiles." Real DoD = open the asset via MCP, confirm parent class +
   components + mesh/material/input assignments, place it in `LVL_City`, and capture a
   screenshot as evidence.

### Verified authoring round-trip (proof, not assumption)

Proven end-to-end in `LVL_City` via `call_tool` (evidence: `tools/shots/r1_mcp_roundtrip.png`,
2038×1197 rendered frame; test actor removed; level not saved):

- `EditorAppToolset.StopPIE` — **required first**; authoring errors "Cannot create actors while
  PIE is active" (and `load_level`/`get_current_level` misbehave while PIE is active).
- `SceneTools.add_to_scene_from_class` `{actor_type:{refPath:"/Script/Engine.StaticMeshActor"},
  name, xform:{location}}` → spawned actor ref.
- `ActorTools.get_components` `{actor, component_type:{refPath:"/Script/Engine.StaticMeshComponent"}}`.
- `ObjectTools.set_properties` `{instance, values:"{\"StaticMesh\":\"/Engine/BasicShapes/Cube.Cube\"}"}`
  (`values` is a stringified JSON; object-ref props take the asset path) → verified with
  `ObjectTools.get_properties`.
- `ActorTools.set_actor_transform` `{actor, xform:{location,scale}, worldspace:true}` → verified
  with `get_actor_transform`.
- `EditorAppToolset.FocusOnActors` then `EditorAppToolset.CaptureViewport`
  `{captureTransform, annotations, bShowUI:false}` → `image/png` base64.
- `SceneTools.remove_from_scene` → verified gone with `SceneTools.find_actors`.

All object/class references use `{"refPath":"<path>"}` (class = `/Script/Module.Class`; instance
= `<pkg>.<asset>:PersistentLevel.<Actor>[.<Component>]`). The **raw** `call_tool` gateway does
**not** auto-default optional params — pass `captureTransform`/`annotations` explicitly to
`CaptureViewport`. `CaptureViewport` returns the PNG as base64 inside the result text; **decode
it to disk**, never into agent/LLM context.

### SentinalCityToolset status (honest; updated 2026-07-10)

`SentinalCityToolset` (`sentinal/Plugins/SentinalCityToolset/`) now registers exactly one
editor-only toolset: `sentinal_city_toolset.SntDebugSelectionToolset`. Its four fixed calls are
`select_first_building`, `select_first_vehicle`, `select_by_id`, and `clear_selection`. Each
requires an active PIE game world and player controller zero, then calls only its corresponding
fixed reflected `ASntCityPlayerController` Exec. The C++ declarations/definitions are guarded by
`WITH_EDITOR && !UE_BUILD_SHIPPING`; no arbitrary console/function executor or shipping
dependency was introduced.

The Exec resolver reads public representation binding ids and const `FindBuilding`/`FindVehicle`
queries, chooses deterministic id/path order, and feeds the existing click-selection path. Parse,
lookup, missing-world, and missing-controller failures do not mutate simulation state; failed C++
resolution also preserves the current local presentation selection. This narrow bridge exists only
to make real PIE ring/label/inspector evidence autonomously capturable. On a successful debug
selection, it recenters the presentation-only camera on the actor bounds and requests the camera's
configured closest zoom; this framing does not touch a simulation record or alter normal selection.

The five intended art-authoring operations - `apply_city_look_preset`, `set_diorama_camera`,
`place_district_block`, `fix_city_gamemode`, and `screenshot` - remain **not implemented** and must
not be treated as callable. The usable authoring path remains the first-party primitive toolsets
above plus the plugin's art-direction constants (`GOLDEN_HOUR`, `DIORAMA_CAMERA`,
`DISTRICT_COLORS`) and `Docs/city-look-recipe.md`. `tools/snt.py` decodes editor-image results
directly to validated PNG files; `tools/capture_selection_visuals.py` serializes PIE ownership,
fixed selection calls, capture, and cleanup without exposing image base64 to model context.

## Consequences

- Content tasks can now meet a real, screenshot-backed DoD (PRD §33); the hollow-asset failure
  mode is closed.
- No third-party server/binary/IP is introduced; the trust surface is Epic-maintained engine
  plugins on loopback only.
- The shipped game build is unaffected: the editor-action stack is excluded from the `sentinal`
  Game target by `TargetAllowList`/`EditorOnly`, and the game module declares no dependency on
  any of these plugin modules.
- Obligations: keep MCP loopback-bound and serial; never make an MCP-authored Actor authoritative;
  commit and review MCP-authored content; regenerate project files and build the editor with the
  editor **closed** after `.uproject`/module changes; keep the custom bridge fixed-name and
  EditorOnly; verify any planned art-authoring operation through `describe_toolset` before relying
  on it.

## Alternatives considered

- **Adopt a third-party Unreal-MCP server (`mcp-unreal`/`Autonomix`/`AgenticLink`).** Rejected:
  third-party IP/licensing + supply-chain + extra binary, against the agent rules; the
  first-party toolsets already cover the surface. A future change would need its own ADR.
- **Leave only `MCPClientToolset` enabled (status quo).** Rejected: it exposes no editor-action
  verbs, which is exactly what produced the hollow assets.
- **Enable the toolsets without `TargetAllowList` scoping.** Rejected: `ModelContextProtocol`,
  `RemoteControl`, and `PythonScriptPlugin` expose Runtime modules that would cook into the
  shipped game.
- **Build out `SentinalCityToolset` ops now.** Rejected for R1 scope: the first-party path is
  proven and sufficient; wiring the high-level layer is deferred to R3 (prove-on-first-use).

## Migration / rollback

Adoption is the `sentinal.uproject` plugin enablement + `TargetAllowList` scoping recorded here;
fully **reversible** by removing those plugin entries (or just the `TargetAllowList` blocks) and
regenerating project files. Backing out the MCP entirely removes only a development convenience —
no authoritative state, save schema, or shipped code depends on it. If a future need for a
third-party MCP server arises, supersede this ADR with the licensing/supply-chain analysis first.
