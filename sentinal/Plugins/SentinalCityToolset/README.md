# Sentinal City Toolset

A small, **drop-in Unreal Engine 5.8 editor plugin** that gives an AI agent (Claude Code, or
any Model Context Protocol client) high-level, one-call tools for building a good-looking,
dense, retro-future **strategy-city** — lighting/post "look" presets, a diorama camera, district
block placement, and a screenshot-assess-iterate loop.

It is **dev tooling only** — editor-only, nothing ships in a packaged game — and it is
self-contained so it can be **published as its own repository** independent of any game project.

> Status: **v0.1 scaffold.** The agent-skill *knowledge* (the look recipe in `Docs/`) is usable
> now. The executable `tool_call` functions are being finalized against the live UE 5.8 Toolset
> Registry API on first editor connect (see **Status & roadmap**).

## Why this exists

UE's official "Unreal MCP" (the `ModelContextProtocol` + `ToolsetRegistry` + `EditorToolset`
plugins) already exposes ~250 *primitive* editor tools (spawn actor, set property, create
material, capture viewport, …). That's powerful but low-level: making a scene "look like a
city" still takes dozens of fiddly calls. This plugin adds a thin **Sentinal** toolset that
packages those primitives into a handful of art-directed, repeatable operations, plus an
**agent skill** that teaches the agent *what good looks like* and how to iterate on it with
screenshots.

## How it works

- It rides on Unreal's **official** Model Context Protocol server — no third-party MCP server,
  no Remote Control wiring required by consumers.
- On editor startup, `Content/Python/init_unreal.py` registers a `ToolsetDefinition` whose
  `tool_call` functions delegate to the engine's `EditorToolset` (SceneTools / ActorTools /
  MaterialTools) and `UEditorAppToolset` (camera + screenshots).
- MCP clients reach the tools through the standard `list_toolsets` → `describe_toolset` →
  `call_tool` flow (tool-search mode), or as flat tools when `bEnableToolSearch=false`.

## Planned tools

| Tool | What it does |
|---|---|
| `apply_city_look_preset(time_of_day="golden_hour")` | Builds/updates the 6-actor outdoor lighting rig (Directional sun, Sky Atmosphere, Sky Light, Exponential Height Fog, optional Volumetric Cloud) + a single cinematic Post Process Volume, per `Docs/city-look-recipe.md`. |
| `set_diorama_camera()` | Switches the city camera to perspective (~34° FOV, −35° pitch, 45° yaw) for the "beautiful miniature" read. |
| `place_district_block(district, size, x, y)` | Drops a CityKit block at a grid cell with the district's accent material. |
| `fix_city_gamemode()` | Ensures the city GameMode is active so no template character/mannequin spawns. |
| `screenshot(label)` | Captures the active viewport to `Saved/Screenshots/` for the assess-iterate loop. |

## Agent skill

`apply the Sentinal city look` — encodes the art direction (palette, lighting/post values,
camera framing, modular massing & density rules) and a **max-3-cycle screenshot → assess →
adjust** loop. See `Docs/city-look-recipe.md`.

## Requirements

- Unreal Engine **5.8** (Experimental MCP/Toolset plugins).
- Enabled in the host project: `ModelContextProtocol`, `ToolsetRegistry`, `EditorToolset`,
  `PythonScriptPlugin` (this plugin lists the last three as dependencies).

## Install

1. Copy the `SentinalCityToolset/` folder into your project's `Plugins/` directory.
2. Enable it (and the requirements above) in your `.uproject` or via Editor → Plugins; restart.
3. Start the MCP server (Editor MCP panel, or `ModelContextProtocol.StartServer`), then point
   your MCP client at `http://127.0.0.1:8000/mcp`. Run `ModelContextProtocol.RefreshTools`
   after edits.

## Security

The MCP server is **loopback-only** by design (Origin-validated to localhost). Keep it that
way — do not expose the port beyond the local machine.

## Status & roadmap

- [x] Plugin scaffold + dependency wiring + look recipe (knowledge).
- [ ] Finalize `tool_call` signatures against the live UE 5.8 Toolset Registry API.
- [ ] Implement `apply_city_look_preset` over `EditorToolset` + `UEditorAppToolset`.
- [ ] `set_diorama_camera`, `place_district_block`, `fix_city_gamemode`, `screenshot`.
- [ ] Register the look recipe as a formal `@agent_skill`.

## License

MIT — see `LICENSE`.
