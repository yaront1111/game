# Sentinal City Toolset

A small, **project-integrated Unreal Engine 5.8 editor plugin** for Sentinal-specific Model Context
Protocol tools. Today it provides a narrow PIE-selection bridge for autonomous visual evidence;
its documented retro-future city look recipe remains the source for future art-authoring tools.

It is **development tooling only**: editor-only and excluded from packaged games. The selection
bridge is intentionally Sentinal-specific: it requires the four guarded `ASntCityPlayerController`
Execs in the host game module and is not a standalone selection plugin.

> Status: **v0.2 narrow bridge.** `sentinal_city_toolset.SntDebugSelectionToolset` registers four
> fixed PIE-selection calls. The five art-authoring operations remain unimplemented; use the
> first-party primitive toolsets plus the recipe in `Docs/` for authoring.

## Why this exists

UE's official `ModelContextProtocol` + `ToolsetRegistry` + `EditorToolset` plugins expose roughly
250 primitive editor operations. Sentinal content verification also needs deterministic selection
of real record-backed PIE representations before it captures a ring, label, or inspector. The
selection bridge provides that narrow missing action without exposing a general console runner.

The plugin also carries an art-direction recipe so later high-level authoring tools can package
the primitive scene, material, lighting, camera, and screenshot operations consistently.

## How it works

- It rides on Unreal's **official** Model Context Protocol server; there is no third-party MCP
  server and no shipping dependency.
- On editor startup, `Content/Python/init_unreal.py` idempotently registers one
  `ToolsetDefinition`. Its four calls require a live PIE world and player controller zero, then
  invoke one fixed editor/non-shipping controller Exec through `UObject.call_method`.
- MCP clients use `list_toolsets` -> `describe_toolset` -> `call_tool` when tool search is enabled.
- The C++ hook resolves live selectable representations from public binding ids and const record
  queries, then drives the existing click-selection path. After a successful debug selection it
  recenters only the presentation camera on the actor bounds and requests that camera's closest
  supported zoom, keeping the real ring/label legible in autonomous evidence. It never enumerates
  or mutates a registry.

## Available PIE-selection tools

Toolset id: `sentinal_city_toolset.SntDebugSelectionToolset`.

| MCP method | Fixed controller Exec | Behavior |
|---|---|---|
| `select_first_building()` | `SntDebugSelectFirstBuilding` | Selects the lowest valid building record id; actor-path order breaks duplicate-representation ties. |
| `select_first_vehicle()` | `SntDebugSelectFirstVehicle` | Selects the lowest valid vehicle record id through the same click path. |
| `select_by_id(entity_id)` | `SntDebugSelectById` | Accepts strict decimal or `SntEntityId(n)` text and selects its live representation. |
| `clear_selection()` | `SntDebugClearSelection` | Explicitly clears the local presentation selection. |

The calls fail clearly when PIE or player controller zero is unavailable. C++ parse/lookup
failures return `false` without changing selection. The bridge never accepts a console command or
method name from its caller, and the Exec declarations/definitions are absent from Shipping builds.

If the Toolset Registry itself is unavailable inside the editor — a failed `toolset_registry`
import, or a missing/changed `unreal.uclass`/`ToolsetDefinition` API — `register()` does **not**
fail silently: it emits an `unreal.log_warning` naming the preserved cause and stating that the
four PIE-selection tools are NOT registered, so a bridge that vanishes from `list_toolsets` is
always traceable in the output log. Imported outside the editor (linting/CI) it stays quiet,
because there is no editor log sink and nothing to register.

## Planned art-authoring tools (not implemented)

| Tool | Intended behavior |
|---|---|
| `apply_city_look_preset(time_of_day="golden_hour")` | Build/update the outdoor lighting and post-process rig per `Docs/city-look-recipe.md`. |
| `set_diorama_camera()` | Apply the documented miniature-city perspective framing. |
| `place_district_block(district, size, x, y)` | Place a CityKit block with its district accent. |
| `fix_city_gamemode()` | Ensure the city GameMode is active. |
| `screenshot(label)` | Capture the active viewport for the assess/iterate loop. |

Do not call or document these five names as executable until they are implemented and verified
through `describe_toolset`.

## Agent skill

The `Docs/city-look-recipe.md` knowledge describes palette, lighting/post values, camera framing,
modular massing and density rules, plus a maximum-three-cycle screenshot/assess/adjust loop.

## Requirements

- Unreal Engine **5.8** with its Experimental MCP/Toolset plugins.
- Enabled in the host project: `ModelContextProtocol`, `ToolsetRegistry`, `EditorToolset`, and
  `PythonScriptPlugin` (this plugin lists its direct dependencies).

## Install

1. Copy `SentinalCityToolset/` into the host project's `Plugins/` directory.
2. Enable it and the requirements above in the `.uproject`, then restart the editor.
3. Start the MCP server and connect to `http://127.0.0.1:8000/mcp`.
4. Discover the toolset; after Python edits, restart or explicitly refresh/reload tools.

## Security and lifecycle

Keep the MCP server bound to **loopback only** and issue editor calls **serially**. This plugin
does not expose an arbitrary console/function executor. It is EditorOnly via its descriptor and
the host project's `TargetAllowList`; the C++ Exec hooks are also guarded out of Shipping.

Selection tools require active PIE. Automation must refuse to take over an existing PIE session,
and must stop only a session that it started.

## Status and roadmap

- [x] Plugin scaffold, dependency wiring, and look recipe knowledge.
- [x] Register the four-call `SntDebugSelectionToolset` against UE 5.8's live Registry API.
- [ ] Implement `apply_city_look_preset` over first-party editor toolsets.
- [ ] Implement `set_diorama_camera`, `place_district_block`, `fix_city_gamemode`, `screenshot`.
- [ ] Register the look recipe as a formal agent skill.

## License

MIT - see `LICENSE`.
