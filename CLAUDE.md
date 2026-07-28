# CLAUDE.md — Project Sentinal

Guidance for AI agents and developers working in this repository. Keep it high-signal;
update it when the architecture or workflow changes.

## What this is

**Project Sentinal** is a single-player, real-time **city-defense strategy/simulation game**
built in **Unreal Engine 5.8** (Windows / keyboard + mouse first). You command a
government-chartered, semi-independent organization defending a small, dense, *living*
retro-future city against alien infiltration. The defining promise is **physical & causal
continuity**: important goods, vehicles, weapons, and buildings have a persistent location,
owner, container, route, and history — they move through the city, they don't teleport.

- **Source of truth for design:** [`sentinal/prd.md`](sentinal/prd.md) (the PRD — read it before
  proposing architecture). The PRD is normative: MUST / MUST NOT / SHOULD / MAY have their
  RFC meanings. **Never silently rewrite the PRD to match code** — if code must diverge,
  record an ADR (see `sentinal/Docs/ADR/`).
- **IP rule:** this is an *original* work. Do **not** use X-COM (or any other protected)
  names, factions, art, audio, UI, lore, or copy. All names here are placeholders and must
  stay original.

## Where things live

The git/workspace root is `D:/projexts/sentinal`. The **Unreal project lives one level down**
in `sentinal/`.

```
D:/projexts/sentinal/            <- workspace root (this file, .moe/)
  CLAUDE.md                      <- you are here
  sentinal/                      <- the UE 5.8 project root (.uproject lives here)
    sentinal.uproject
    prd.md                       <- the PRD (design source of truth)
    Config/                      <- DefaultEngine/Input/Game .ini
    Content/                     <- assets (TopDown + Strategy + TwinStick template + greybox kit)
    Source/                      <- C++
      SentinalCore/              <- 2nd module today: IDs / types / serialization (Core + CoreUObject only)
      sentinal/                  <- the main runtime module (base + Variant_Strategy + Variant_TwinStick)
      sentinal.Target.cs, sentinalEditor.Target.cs
    Docs/                        <- design/architecture docs + ADRs (authored by us)
      README.md                  <- docs index — start here
      architecture-overview.md   <- the authority model + target module map, condensed
      phase-1-living-city-shell.md <- CURRENT phase plan + task breakdown
      ADR/                       <- Architecture Decision Records
  .moe/                          <- Moe multi-agent task board (see "Orchestration" below)
```

## Current focus — Phase 1: Living City Shell

We are **not** starting with the deep simulation. By product decision (see
**ADR-0006**), Phase 1 builds the **playable, good-looking greybox city + interaction
"plumbing"** (camera, selection, HUD) as the stage everything else is built on, with the
**city's look as a first-class concern**. The PRD's heavy systems (cargo, production,
factions, incidents) layer on *after* the shell exists.

The one hard rule that keeps this from violating the PRD's locked design: **every selectable
city thing (building, vehicle) is backed by a simulation *record*, not made authoritative by
its Actor.** Actors are *representations*. See `Docs/phase-1-living-city-shell.md` and
`Docs/architecture-overview.md`.

## Reuse map (don't reinvent the camera)

This project was bootstrapped from UE's **TopDown** template and ships **Strategy** and
**TwinStick** variants. The **Strategy variant is the foundation we extend** for Phase 1:

| Need | Reuse | File |
|---|---|---|
| Orthographic pan/zoom camera | `AStrategyPawn` (FloatingPawnMovement, `SetZoomModifier`, OrthoWidth 1000–2500) | `Source/sentinal/Variant_Strategy/StrategyPawn.*` |
| Input + click/box select + drag-scroll/zoom | `AStrategyPlayerController` (Enhanced Input) | `Source/sentinal/Variant_Strategy/StrategyPlayerController.*` |
| Marquee + world-space selection overlays | `AStrategyHUD` | `Source/sentinal/Variant_Strategy/UI/StrategyHUD.*` |
| Selectable, NavMesh+EQS-moving entity | `AStrategyUnit` | `Source/sentinal/Variant_Strategy/StrategyUnit.*` |
| Input assets | `IMC_Strategy_Mouse`, `IA_Strategy_MoveCamera/Zoom/ResetCamera/Select*` | `Content/Variant_Strategy/Input/...` |
| Greybox city kit | `SM_Cube/ChamferCube/Cylinder/Ramp/Plane`, `M_PrototypeGrid`/`MI_PrototypeGrid_*`, `M_FlatCol` | `Content/LevelPrototyping/...` |
| Selection/placement feedback | `SM_CursorMesh`, `M_Cursor`, `M_Glow`, `M_DitherStrategy`, `FX_Cursor_Success/Failure` | `Content/Cursor`, `Content/TopDown/Cursor`, `Content/LevelPrototyping/...` |

**Keep & extend:** Strategy variant + LevelPrototyping + Cursor content.
**Likely drop later:** TwinStick variant and the TopDown character/combat bits (not needed
for a city strategy game) — leave them in place for now; removal is a tracked task, not an
ad-hoc delete.

## Build / run / test (UE 5.8 at `C:/Program Files/Epic Games/UE_5.8`)

Run from a shell. The `.uproject` is `D:/projexts/sentinal/sentinal/sentinal.uproject`.
`UE=C:/Program Files/Epic Games/UE_5.8`.

```powershell
# Regenerate IDE project files (after adding/removing modules or .cpp files)
dotnet "C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll" `
  -Mode=GenerateProjectFiles -Project="D:/projexts/sentinal/sentinal/sentinal.uproject" -Game -Engine

# Build the EDITOR target (what you need for PIE / editor work) — Development Win64
& "C:/Program Files/Epic Games/UE_5.8/Engine/Build/BatchFiles/Build.bat" `
  sentinalEditor Win64 Development -Project="D:/projexts/sentinal/sentinal/sentinal.uproject" -WaitMutex

# Build the GAME target
& "C:/Program Files/Epic Games/UE_5.8/Engine/Build/BatchFiles/Build.bat" `
  sentinal Win64 Development -Project="D:/projexts/sentinal/sentinal/sentinal.uproject" -WaitMutex

# Launch the editor
& "C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor.exe" `
  "D:/projexts/sentinal/sentinal/sentinal.uproject"

# Run automation tests headless (replace filter as suites are added)
& "C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" `
  "D:/projexts/sentinal/sentinal/sentinal.uproject" `
  -ExecCmds="Automation RunTests Sentinal; Quit" -unattended -nopause -nullrhi -nosound -log `
  -ReportExportPath="D:/projexts/sentinal/sentinal/Saved/AutomationReports"

# Package a Development Windows build (later milestones)
& "C:/Program Files/Epic Games/UE_5.8/Engine/Build/BatchFiles/RunUAT.bat" `
  BuildCookRun -project="D:/projexts/sentinal/sentinal/sentinal.uproject" `
  -platform=Win64 -clientconfig=Development -cook -build -stage -package
```

Editor target name is **`sentinalEditor`**; game target is **`sentinal`**. Build settings:
`DefaultBuildSettings = V7`, `IncludeOrderVersion = Unreal5_8`. **"Works in PIE" is not Done**
— compile the target and run tests (PRD §33).

## Conventions

- **C++ naming (PRD §31.1):** new gameplay/simulation types use the **`Snt` / `SNT`** prefix:
  `USnt*` (UObject), `ASnt*` (Actor), `FSnt*` (struct), `ESnt*` (enum), `USntId` etc.
  Follow Unreal's U/A/F/E/I/T rules. Prefer explicit enums/status codes over magic bools.
  (The existing template files keep their `sentinal*` names until refactored under a task.)
- **Authority model (PRD §27, §12):** the persistent simulation is the source of truth;
  Actors/Mass/widgets/physics are *representations*. **Never** make an Actor authoritative
  over persistent state; **never** mutate inventory outside the transfer-transaction service;
  **no UObject/Actor per stored item.** State changes flow through **Commands → Events**;
  reads go through **Queries/view-models**. UI submits commands, never mutates registries.
- **Localization:** all player-facing text is `FText` / string tables — no hardcoded UI
  strings in logic (PRD §27.23).
- **Determinism:** authoritative logic uses an integer fixed-step clock and named RNG streams,
  never render `DeltaSeconds` or global `rand()` (PRD §27.7, §27.9). (Relevant once Phase 1's
  shell starts feeding the sim.)
- **Modules — target layout (PRD §27.2), grown into incrementally:**
  `SentinalCore` → `SentinalSimulation` → (`SentinalWorld`, `SentinalUI`) → `Sentinal`;
  `SentinalEditor` / `SentinalTests` may depend on runtime modules, never the reverse. Today
  there are **two** modules — `SentinalCore` (Core + CoreUObject; IDs/types/serialization) and
  `sentinal`. Within `sentinal`, the `Simulation`/`World`/`UI`/`Selection` folders share one
  module's flat `PublicIncludePaths`, so the layer boundaries are an **unenforced convention** —
  verified by the H-5.5 include-direction audit, not a build-graph guarantee. (Simulation is clean;
  the only upward edges are inheritance from the Strategy template — see architecture-overview.md.)

## Hard rules for agents (PRD §32.5, §42)

Do **not**, without an approved ADR / explicit human go-ahead:
- Upgrade the engine or add marketplace/third-party plugins.
- Make an Actor/UObject authoritative, or create one Actor/UObject per stored item.
- Mutate inventory/registry state outside the command/transaction services.
- Replace deterministic logic with an LLM call (no runtime LLM dependency).
- Disable tests/assertions/validation to make something look done.
- Mark a content/asset task done on "file exists / compiles" alone — content DoD requires an
  MCP open-asset check (parent class + components + assignments) **and** a screenshot.
- Bulk-delete or rename assets without a reference scan and a reversible plan.
- Edit generated `Intermediate/` output or engine files as a "fix".
- Commit secrets, machine-specific paths, or local MCP config.

Make the smallest coherent change; compile after each C++ batch; review the diff; report
results honestly (failing tests are reported as failing).

## Unreal MCP (editor automation) — **the live editor is scriptable**

When the editor is running it exposes an **MCP-over-HTTP** endpoint at
**`http://127.0.0.1:8000/mcp`** (JSON-RPC over streamable-HTTP/SSE:
`initialize` → `tools/list` → `tools/call`). This is **local dev tooling only**, never a
shipping dependency — keep it bound to loopback and issue editor calls **serially** (never
overlap editor mutations). Authoritative game logic still lives in reviewable,
source-controlled C++; MCP is for *content authoring, inspection, and verification*.

**Decision record & boundary:** see [`Docs/ADR/0009`](sentinal/Docs/ADR/0009-mcp-editor-toolsets-content-authoring.md)
(first-party toolsets adopted; third-party MCP servers `mcp-unreal`/`Autonomix`/`AgenticLink`
rejected; the proven `call_tool` authoring round-trip + verb names) and
[`ADR-0005`](sentinal/Docs/ADR/0005-ue-experimental-feature-policy.md). These plugins are scoped
**Editor-target-only** (`"TargetAllowList":["Editor"]` in `sentinal.uproject`) so none cooks into
the shipped game.

**Enabled plugins** (`sentinal.uproject`, Editor-target-only via `TargetAllowList`): `ModelContextProtocol` +
`MCPClientToolset` (the server), `ToolsetRegistry`, **`EditorToolset`**, `PCGToolset`,
`AIAssistant`, `AIModuleToolset`, `PythonScriptPlugin`, `RemoteControl`, and our own
**`SentinalCityToolset`** (`sentinal/Plugins/SentinalCityToolset/`).

**How to reach the ~250 editor-action tools.** `bEnableToolSearch=true`, so a bare
`tools/list` shows only the gateway verbs (`list_toolsets` / `describe_toolset` /
`call_tool`) — **"list shows nothing useful" ≠ "no tools".** The real toolsets are now
loaded and callable:

| Toolset | What it does |
|---|---|
| `SceneTools` | load levels, **place/remove actors**, level camera, outliner |
| `ActorTools` | inspect/modify transforms, labels, **components**, parent-child |
| `PrimitiveTools` / `StaticMeshTools` | add primitive geometry, mesh inspection/assignment |
| `BlueprintTools` / `ObjectTools` | open/edit Blueprints; read/set CDO & instance properties; **discover classes/subclasses** |
| `MaterialTools` / `MaterialInstanceTools` / `TextureTools` | author materials & MICs |
| `DataTableTools` / `DataAssetTools` / `StringTableTools` / `CurveTableTools` | data-driven content |
| `EditorAppToolset` | console vars, **screenshots ("asset imaging")**, selection, viewport camera, content browser, **PIE start/stop** |
| `LogsToolset` | read the output log, set log verbosity |
| `ProgrammaticToolset` | batch several tool calls via a sandboxed glue script |
| `SentinalCityToolset` | our high-level ops (`apply_city_look_preset`, `set_diorama_camera`, `place_district_block`, `fix_city_gamemode`, `screenshot`) |

**Two ways to drive it:**
- **Moe / Claude agents:** native MCP tools `mcp__unreal__list_toolsets`,
  `mcp__unreal__describe_toolset {toolset_name}`, and
  `mcp__unreal__call_tool {toolset_name, tool_name, arguments}`.
- **From a shell:** `python tools/mcp.py rpc tools/list` /
  `python tools/mcp.py call <tool> '<json>'` /
  `python tools/mcp.py batch <file.json>` — a tiny raw-socket SSE client (UE replies with
  `text/event-stream` and no `Content-Length`, which breaks `http.client`).

**Content DoD is machine-verifiable now — use it (PRD §33).** A content task is **NOT done on
"file exists / compiles."** That standard is what shipped the hollow assets
(`BP_CityBlock_Low`/`_Mid` byte-identical, empty input assets). Real DoD = **open the asset
via MCP, confirm parent class + components + mesh/material/input assignments, place it in
`LVL_City`, and capture a screenshot** as evidence. Prefer **C++-defined content** (components
+ CDO defaults in code, thin Blueprints) per the authority model so deliverables don't depend
on hand-authored Blueprint graphs.

## Orchestration — the `.moe/` task board

A **Moe** multi-agent daemon runs against this repo (`.moe/`, daemon on port 9878). It owns
epics/tasks/teams and is the **sole writer** of `.moe/`.
- **Do not read or write `.moe/` files directly** — it's daemon-owned state. Use the `moe.*`
  MCP tools *if you are a Moe-launched agent* with them available.
- If you are the top-level Claude Code session **without** `moe.*` tools, just work in the
  repo normally; the board can be synced separately.
- Memory: a Serena MCP store backs `.serena/memories/*.md` for Moe agents — use
  `list_memories`/`read_memory` to pull task-area context before exploring.

## Gotchas (from the template survey)

- **Substrate + ray tracing are ON** in `DefaultEngine.ini`, plus mesh distance fields. Great
  visuals, but profile early for a *whole-city* camera — set scalability and consider HLOD /
  World Partition before the city grows.
- **Box-select is hardcoded to `AStrategyUnit`** (`GetActorsInSelectionRectangle`). Extend to
  a shared selectable base (`ASntBuilding`/`ASntVehicle`) — don't bolt buildings onto the unit
  class.
- **Drag-scroll assumes a fixed -45° camera yaw** (`DoCameraDragScrollCommand`). If we add
  camera rotation, make drag-scroll rotation-aware (use control rotation, not a constant).
- **Camera zoom is instant** (no damping). Add lerp for feel.
- **MassAI/MassGameplay/ZoneGraph/SmartObjects are available but not enabled/linked.** Enabling
  them is a deliberate, ADR-worthy step when traffic/crowds arrive — not yet.
