# Content-Verification Checklist

How we confirm a **content asset** (Blueprint, material, input asset, level, data table) is
real before a task that produces it is marked Done. Adopted in **R2** after several P1 content
tasks were initially judged by "the file exists / it compiled / the test passed" — the standard
that let hollow stubs through. See **ADR-0009** for the MCP authoring/inspection mechanism.

## The rule (content Definition of Done — PRD §33)

A content task is **NOT** done on "file exists / compiles / a C++ test passed." It is done only
when, **via the Unreal MCP** (editor running, loopback, serial):

1. The asset is **opened/inspected** (`describe_toolset` → `call_tool`), and
2. its **parent class / type** is confirmed correct, and
3. its **components** are present, and
4. its **mesh / material / input / property assignments** are confirmed non-empty and correct, and
5. a **screenshot is captured where the asset is visual** (mesh/material/level), and
6. the result is recorded **honestly per asset** (real vs hollow); a task whose asset is still
   empty is **not** re-closed — reopen the source task instead.

## Do NOT judge by these (they produced false verdicts in R2)

- **File size.** A `UInputAction` is legitimately ~1–2 KB; "1.4 KB" is not "hollow." A populated
  block BP and an empty one can be within a few KB of each other.
- **"Byte-identical" by eye.** Two stubs of the same size can differ only by their embedded asset
  name (same length → same size, different hash) — or, as in R2, both can be fully populated and
  identical in structure by design. Hash/size is a *hint to go look*, never a verdict.
- **A green C++ test.** `Sentinal.Input.CityInputBindings` passed while people feared the IMC was
  empty; the controller wiring compiling/binding says nothing about whether the **content asset**
  it references is populated. Open the asset.
- **One `get_properties` call.** Property names/locations differ across UE versions; an empty
  result can be a *query artifact*, not an empty asset (see calibration rule below).

## Calibrate every query against a known-good sibling

Before declaring an asset hollow because a property read came back empty, run the **same query
against a known-good asset of the same type**. In R2, `get_properties(IMC, ["Mappings"])` returned
`[]` for both the suspect `IMC_City_Mouse` **and** the shipped, working `IMC_Strategy_Mouse` — the
`[]` was the wrong property, not an empty asset. Use `list_properties` to find the real field.

Known UE 5.8 gotcha: **Input Mapping Context** mappings live in **`defaultKeyMappings`**, not the
deprecated top-level `Mappings`/`mappings` array (which reads empty even when populated).

## Per-type recipes (verified MCP verbs)

References are always `{"refPath": "<path>"}`. Blueprint asset = `/Game/…/BP_X.BP_X`; its CDO =
`/Game/…/BP_X.Default__BP_X_C`; a class = `/Script/Module.Class`.

**Blueprint (actor):**
- `BlueprintTools.get_parent` → confirm the parent class (e.g. `/Script/sentinal.SntCityCameraPawn`).
- `ActorTools.get_components {actor: <CDO>}` → confirm the expected components exist (SCS components
  are returned for the CDO).
- `ObjectTools.get_properties {instance: <component or CDO>, properties:[…]}` → confirm
  `StaticMesh`, `RelativeScale3D`, input-asset pointers, etc. are assigned (not `None`/empty).
- `BlueprintTools.get_default_object` → CDO ref for reading/writing class defaults.
- Visual evidence: **`CaptureAssetImage` does NOT support Blueprints** ("Asset type does not
  support image capture"). Instead `SceneTools.add_to_scene_from_asset` → `EditorAppToolset`
  `FocusOnActors`/`SetCameraTransform` → `CaptureViewport` → `SceneTools.remove_from_scene` →
  `find_actors` (confirm removed). Do this in a scratch level or remove + verify; never leave probes.

**Input Action / Mapping Context (non-visual):**
- `ObjectTools.get_properties` on the IA for `ValueType` + `Triggers`/`Modifiers`.
- `ObjectTools.get_properties` on the IMC for **`defaultKeyMappings`** (the populated array of
  `{action, key, triggers, modifiers}`). The property dump is the evidence (no screenshot — not visual).

**Static mesh / material / texture:** `CaptureAssetImage {assetPath}` renders a thumbnail (these
*are* supported); `StaticMeshTools`/`MaterialTools` for slot/LOD/triangle inspection.

**Level:** `SceneTools.load_level` then `EditorAppToolset.CaptureViewport`; `SceneTools.find_actors
{actor_type}` to count real content (e.g. record-backed `ASntBuilding`); `SceneTools.get_folders`
for outliner organization. Confirm record-backed selectables carry their `WorldBinding` component.

## Evidence + honesty

- Capture screenshots to **disk** (decode the base64 `CaptureViewport`/`CaptureAssetImage` result
  to a `.png`; do not pull multi-MB base64 into the agent context). Store under `tools/shots/`.
- After an MCP **edit**, re-open the asset **fresh** and confirm it is not a new byte-identical
  stub; `compile_blueprint` and save.
- Record real-vs-hollow **per asset**. Do not edit generated/engine files as a "fix," and do not
  commit machine-specific config (e.g. an auto-added `DefaultEngine.ini` `SecurityToken`).

## Companion epic rail

This checklist is paired with the epic rail: *"Content DoD = open the asset via MCP and confirm
parent class + components + mesh/material/input assignments + a screenshot where visual — never
file-exists/compiles/test-passed alone; report real-vs-hollow per asset and reopen rather than
re-close a still-empty asset."*
