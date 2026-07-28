"""Sentinal editor helper — convenience wrappers over UE's EditorToolset that fill the
required struct params so each editor op is a single Python call. Built on tools/mcp.py.

Use from a python -c / heredoc:  import snt; print(snt.shot("baseline"))
"""
import base64
import binascii
import importlib.util
import json
import os
from pathlib import Path

_here = os.path.dirname(os.path.abspath(__file__))
_spec = importlib.util.spec_from_file_location("mcp", os.path.join(_here, "mcp.py"))
mcp = importlib.util.module_from_spec(_spec); _spec.loader.exec_module(mcp)

APP = "EditorToolset.EditorAppToolset"
SCENE = "editor_toolset.toolsets.scene.SceneTools"
ACTOR = "editor_toolset.toolsets.actor.ActorTools"
OBJ = "editor_toolset.toolsets.object.ObjectTools"

# annotations is a required UStruct on CaptureViewport; all-zeros + null filter = clean image.
NO_ANNOT = {"gridSpacing": 0, "gridExtent": 0, "gridHeight": 0,
            "maxLabelDistance": 0, "classFilter": None, "maxLabels": 0}
ID = {"x": 1, "y": 1, "z": 1}

_sid = None
def sid():
    global _sid
    if _sid is None:
        _sid = mcp.open_session()
    return _sid

def call(ts, name, args=None, timeout=240):
    r = mcp.call_tool(sid(), "call_tool",
                      {"toolset_name": ts, "tool_name": name, "arguments": args or {}}, timeout)
    if not isinstance(r, dict) or "result" not in r:
        raise RuntimeError(f"{ts}.{name}: no result")
    res = r["result"]
    if not isinstance(res, dict):
        raise RuntimeError(f"{ts}.{name}: invalid result")
    if res.get("isError"):
        raise RuntimeError(f"{ts}.{name}: " + _text(res)[:400])
    return res

def _text(res):
    return "".join(c.get("text", "") for c in res.get("content", []) if c.get("type") == "text")

def rv(res):
    try:
        return json.loads(_text(res)).get("returnValue")
    except Exception:
        return _text(res)


PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"


KEYED_IMAGE_FIELDS = ("returnValue", "image", "data", "content")


def _iter_image_data_candidates(value, data_context=False, depth=0):
    """Yield every plausible base64/data-URI image string in an MCP response.

    Yields candidates rather than returning the first one: a real response can carry a
    non-image `data` field (metadata) BEFORE the content block holding the actual PNG, so
    committing to the first candidate sight-unseen throws away a valid image. Callers must
    validate each candidate and keep going until one decodes to a PNG.
    """
    if depth > 12:
        return
    if isinstance(value, str):
        stripped = value.strip()
        if stripped.lower().startswith("data:image/") or data_context:
            yield stripped
        try:
            decoded = json.loads(stripped)
        except (TypeError, ValueError, json.JSONDecodeError):
            return
        yield from _iter_image_data_candidates(decoded, False, depth + 1)
        return
    if isinstance(value, list):
        for item in value:
            yield from _iter_image_data_candidates(item, False, depth + 1)
        return
    if not isinstance(value, dict):
        return
    if value.get("type") == "image":
        yield from _iter_image_data_candidates(value.get("data"), True, depth + 1)
    for key in KEYED_IMAGE_FIELDS:
        if key in value:
            yield from _iter_image_data_candidates(value[key], key == "data", depth + 1)
    for key, item in value.items():
        if key not in KEYED_IMAGE_FIELDS:
            yield from _iter_image_data_candidates(item, False, depth + 1)


def _decode_png_candidate(encoded):
    """Decode one candidate string, returning PNG bytes or None if it is not a valid PNG."""
    if encoded.lower().startswith("data:"):
        header, separator, encoded = encoded.partition(",")
        if not separator or ";base64" not in header.lower():
            return None
    try:
        decoded = base64.b64decode("".join(encoded.split()), validate=True)
    except (binascii.Error, ValueError):
        return None
    if len(decoded) <= len(PNG_SIGNATURE) or not decoded.startswith(PNG_SIGNATURE):
        return None
    return decoded


def _extract_png_bytes(payload):
    checked = 0
    for encoded in _iter_image_data_candidates(payload):
        checked += 1
        decoded = _decode_png_candidate(encoded)
        if decoded is not None:
            return decoded
    if checked == 0:
        raise RuntimeError("Capture returned no image data")
    # Candidates are skipped individually on purpose (a metadata field can precede the real
    # image), so report how many were rejected rather than failing with no detail at all.
    raise RuntimeError(f"Capture did not return a non-empty PNG (rejected {checked} candidate(s))")


def _write_png(payload, destination):
    out = Path(destination)
    out.parent.mkdir(parents=True, exist_ok=True)
    temporary = out.with_suffix(out.suffix + ".tmp")
    temporary.write_bytes(_extract_png_bytes(payload))
    temporary.replace(out)
    return str(out)


def capture_editor_image_to_file(destination, timeout=120):
    """Capture the full editor application and write validated PNG bytes to disk."""
    response = call(APP, "CaptureEditorImage", {}, timeout=timeout)
    return _write_png(response, destination)

# --- camera ---------------------------------------------------------------------------------
def get_cam():
    return rv(call(APP, "GetCameraTransform", {}))

def set_cam(location, rotation, scale=None):
    return call(APP, "SetCameraTransform",
                {"transform": {"location": location, "rotation": rotation, "scale": scale or ID}})

def focus(refpaths):
    return call(APP, "FocusOnActors", {"actors": [{"refPath": p} for p in refpaths]})

# --- screenshot -----------------------------------------------------------------------------
def shot(label="shot", transform=None, show_ui=False):
    xform = transform or get_cam()
    if "scale" not in xform:
        xform = dict(xform, scale=ID)
    res = call(APP, "CaptureViewport",
               {"captureTransform": xform, "annotations": NO_ANNOT, "bShowUI": show_ui})
    out = os.path.join(_here, "shots", f"{label}.png")
    return _write_png(res, out)

# --- scene ----------------------------------------------------------------------------------
def level():
    return rv(call(SCENE, "get_current_level", {}))

def visible():
    return rv(call(APP, "GetVisibleActors", {}))

def find(name="", actor_type=None, tag="", root=None, bounds=None, collision_channels=None):
    # the dispatch requires every declared param present, so send the full set
    args = {"root": root, "name": name,
            "actor_type": ({"refPath": actor_type} if actor_type else None),
            "tag": tag, "bounds": bounds, "collision_channels": collision_channels or []}
    return rv(call(SCENE, "find_actors", args))

def spawn_class(class_path, name=None, location=None, rotation=None, scale=None):
    xform = {"location": location or {"x": 0, "y": 0, "z": 0},
             "rotation": rotation or {"pitch": 0, "yaw": 0, "roll": 0}, "scale": scale or ID}
    args = {"actor_type": {"refPath": class_path}, "xform": xform}
    if name: args["name"] = name
    return rv(call(SCENE, "add_to_scene_from_class", args))

def spawn_asset(asset_path, name=None, location=None, rotation=None, scale=None):
    xform = {"location": location or {"x": 0, "y": 0, "z": 0},
             "rotation": rotation or {"pitch": 0, "yaw": 0, "roll": 0}, "scale": scale or ID}
    args = {"asset_path": asset_path, "xform": xform}
    if name: args["name"] = name
    return rv(call(SCENE, "add_to_scene_from_asset", args))


# --- objects / components / properties (for lighting + material tuning) --------------------
def get_components(actor, component_type=None):
    return rv(call(ACTOR, "get_components",
                   {"actor": {"refPath": actor},
                    "component_type": ({"refPath": component_type} if component_type else None)}))

def get_root_component(actor):
    return rv(call(ACTOR, "get_root_component", {"actor": {"refPath": actor}}))

def list_props(obj):
    return rv(call(OBJ, "list_properties", {"instance": {"refPath": obj}}))

def get_props(obj, properties):
    return rv(call(OBJ, "get_properties", {"instance": {"refPath": obj}, "properties": list(properties)}))

def set_props(obj, values):
    # values: dict -> JSON string (the tool takes a JSON string)
    if not isinstance(values, str):
        values = json.dumps(values)
    return call(OBJ, "set_properties", {"instance": {"refPath": obj}, "values": values})

def save_actor(actor):
    return call(SCENE, "save_actor", {"actor": {"refPath": ref(actor)}})

def set_folder(actor, folder_path):
    # World Outliner folder path, e.g. "City/Buildings/Downtown".
    return call(SCENE, "set_actor_folder", {"actor": {"refPath": ref(actor)}, "folder_path": folder_path})

def spawn_building(class_path, name, location, district, height, footprint, seed, key, folder):
    # Spawn a C++ ASntBuilding and push its shape params + stable key; the actor
    # composes its own greybox silhouette in OnConstruction and registers a
    # record on BeginPlay via its USntWorldBindingComponent.
    a = spawn_class(class_path, name=name, location=location)
    r = ref(a)
    set_props(r, {"District": district, "HeightUnits": float(height),
                  "FootprintUnits": float(footprint), "ShapeSeed": int(seed)})
    set_props(r + ".WorldBinding", {"StableWorldEntityKey": key})  # PostEditChangeProperty rebuilds the silhouette
    set_folder(r, folder)
    return r

# --- ref / deletion / materials / multi-shot (the bits the manual workflow kept needing) ----
def ref(x):
    return x["refPath"] if isinstance(x, dict) else x

def remove(actor):
    return call(SCENE, "remove_from_scene", {"actor": {"refPath": ref(actor)}})

def remove_by_label(substr):
    n = 0
    for a in (find(name=substr) or []):
        try:
            remove(a); n += 1
        except Exception:
            pass
    return n

def remove_by_class(class_path):
    n = 0
    for a in (find(actor_type=class_path) or []):
        try:
            remove(a); n += 1
        except Exception:
            pass
    return n

def set_material(actor, mi, index=0):
    # SM actors from spawn_asset are StaticMeshActor.StaticMeshComponent0 — predict to save a call
    try:
        set_props(ref(actor) + ".StaticMeshComponent0",
                  {"OverrideMaterials": [{"refPath": ref(mi)}]}); return True
    except Exception:
        for c in (get_components(actor) or []):
            if "staticmesh" in ref(c).lower():
                set_props(ref(c), {"OverrideMaterials": [{"refPath": ref(mi)}]}); return True
    return False

MIT = "editor_toolset.toolsets.material_instance.MaterialInstanceTools"

def mi_color(inst, rgba):
    r, g, b = rgba[0], rgba[1], rgba[2]
    a = rgba[3] if len(rgba) > 3 else 1.0
    return call(MIT, "set_vector_parameter",
                {"instance": {"refPath": ref(inst)}, "name": "Base Color",
                 "value": {"r": r, "g": g, "b": b, "a": a}})  # LinearColor, NOT x/y/z/w

def mi_create(asset_name, rgba, folder="/Game/Sentinal/CityKit/Materials",
              parent="/Game/LevelPrototyping/Materials/M_FlatCol.M_FlatCol", roughness=0.78):
    inst = ref(rv(call(MIT, "create",
                       {"folder_path": folder, "asset_name": asset_name, "parent": {"refPath": parent}})))
    mi_color(inst, rgba)
    call(MIT, "set_scalar_parameter", {"instance": {"refPath": inst}, "name": "Roughness", "value": roughness})
    return inst

def multishot(prefix, views):
    out = []
    for name, loc, rot in views:
        set_cam(loc, rot)
        out.append(shot(f"{prefix}_{name}"))
    return out


if __name__ == "__main__":
    import sys
    print("level:", level())
    print("saved:", shot(sys.argv[1] if len(sys.argv) > 1 else "shot"))
