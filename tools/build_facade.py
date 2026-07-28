"""Author M_Snt_Facade: procedural world-space WINDOW GRID material (base color + emissive
lit windows) so a scaled SM_Cube reads as a building. Per-district instances. Tests on a
tower + screenshot. Correct pin names: single-input = "None"; WorldPosition outputs XYZ/Z.
Run: python tools/build_facade.py
"""
import snt, json

MT = "editor_toolset.toolsets.material.MaterialTools"
MIT = "editor_toolset.toolsets.material_instance.MaterialInstanceTools"
AT = "editor_toolset.toolsets.asset.AssetTools"
FOLDER = "/Game/Sentinal/CityKit/Materials"
MATNAME = "M_Snt_Facade"
MATREF = f"{FOLDER}/{MATNAME}.{MATNAME}"
MO = {"refPath": MATREF}

# de-toy: LitFraction cut to 0.10 across all districts so only a FEW windows read lit (was 0.22-0.60,
# which combined with GlowIntensity 7 blew the towers to glowing-white toy blocks).
DISTRICTS = {
    "Downtown":    ((0.20, 0.24, 0.32), (1.00, 0.85, 0.55), 0.10),
    "Commercial":  ((0.22, 0.30, 0.42), (0.70, 0.85, 1.00), 0.10),
    "Civic":       ((0.52, 0.52, 0.50), (1.00, 0.90, 0.70), 0.10),
    "Residential": ((0.40, 0.26, 0.20), (1.00, 0.80, 0.50), 0.10),
    "Industrial":  ((0.22, 0.20, 0.18), (1.00, 0.60, 0.30), 0.10),
    "Slum":        ((0.18, 0.16, 0.15), (0.90, 0.50, 0.25), 0.10),
}

def R(x):
    if isinstance(x, dict): return x.get("refPath")
    if isinstance(x, list): return R(x[0]) if x else None
    return x

# --- clean slate: remove test actor + delete old material/instances ---
snt.remove_by_label("FacadeTest")
for name in [f"MI_Snt_Facade_{d}" for d in DISTRICTS] + [MATNAME]:
    try: snt.call(AT, "delete", {"path": f"{FOLDER}/{name}"})
    except Exception as e: print("del", name, ":", str(e)[:60])

# --- create master ---
snt.call(MT, "create_material", {"folder_path": FOLDER, "asset_name": MATNAME})
print("material:", MATREF)

_cc = {}
def cls(s):
    if s in _cc: return _cc[s]
    res = snt.rv(snt.call(MT, "list_expression_classes", {"material_or_function": MO, "search": s}))
    for e in (res if isinstance(res, list) else [res]):
        p = R(e)
        if p and p.split(".")[-1].endswith("MaterialExpression" + s):
            _cc[s] = p; return p
    raise RuntimeError(f"class {s} not found: {json.dumps(res)[:160]}")
def add(s, x, y, props=None):
    ref = R(snt.rv(snt.call(MT, "add_expression", {"material_or_function": MO, "expression_class": {"refPath": cls(s)}, "x": x, "y": y})))
    if props: snt.set_props(ref, props)
    return ref
def wire(a, ao, b, bi):
    snt.call(MT, "connect_expressions", {"from_expression": {"refPath": a}, "from_output_name": ao, "to_expression": {"refPath": b}, "to_input_name": bi})
def out(e, prop):
    snt.call(MT, "connect_to_output", {"expression": {"refPath": e}, "output_name": "", "material_property": prop})

IN = "None"  # single-input pin name (verified at runtime)

wp = add("WorldPosition", -1800, 1000)
mH = add("ComponentMask", -1560, 950, {"R": True, "G": False, "B": False, "A": False})
wire(wp, "XYZ", mH, IN)                                   # X -> column axis
winSize = add("ScalarParameter", -1560, 760, {"ParameterName": "WindowSizeXY", "Group": "Facade", "DefaultValue": 150.0})
floorH = add("ScalarParameter", -1560, 1320, {"ParameterName": "FloorHeight", "Group": "Facade", "DefaultValue": 320.0})
dH = add("Divide", -1320, 950); wire(mH, "", dH, "A"); wire(winSize, "", dH, "B")
fH = add("Frac", -1140, 950); wire(dH, "", fH, IN)
dV = add("Divide", -1320, 1150); wire(wp, "Z", dV, "A"); wire(floorH, "", dV, "B")   # Z -> floor axis
fV = add("Frac", -1140, 1150); wire(dV, "", fV, IN)

def band(f, y):
    sub = add("Add", -940, y, {"ConstB": -0.5}); wire(f, "", sub, "A")
    ab = add("Abs", -780, y); wire(sub, "", ab, IN)
    mul = add("Multiply", -620, y, {"ConstB": 2.0}); wire(ab, "", mul, "A")
    inv = add("OneMinus", -460, y); wire(mul, "", inv, IN)
    return inv
bH = band(fH, 950); bV = band(fV, 1150)
winMask = add("Multiply", -260, 1050); wire(bH, "", winMask, "A"); wire(bV, "", winMask, "B")

facadeCol = add("VectorParameter", -940, 380, {"ParameterName": "FacadeColor", "Group": "District", "DefaultValue": {"r": 0.30, "g": 0.34, "b": 0.40, "a": 1.0}})
glowCol = add("VectorParameter", -940, 1650, {"ParameterName": "GlowColor", "Group": "District", "DefaultValue": {"r": 1.0, "g": 0.85, "b": 0.55, "a": 1.0}})
mullion = add("ScalarParameter", -260, 560, {"ParameterName": "MullionDarken", "Group": "Facade", "DefaultValue": 0.45})  # de-toy: darker mullions = real glass, not a stark grid
glowInt = add("ScalarParameter", -260, 1780, {"ParameterName": "GlowIntensity", "Group": "Lights", "DefaultValue": 1.1})  # de-toy: was 7.0 -> blew windows to glowing white
litFrac = add("ScalarParameter", -260, 1880, {"ParameterName": "LitFraction", "Group": "Lights", "DefaultValue": 0.45})
rough = add("ScalarParameter", -260, 300, {"ParameterName": "Roughness", "Group": "Surface", "DefaultValue": 0.45})
metal = add("ScalarParameter", -260, 200, {"ParameterName": "Metallic", "Group": "Surface", "DefaultValue": 0.0})

dark = add("Multiply", 0, 450); wire(facadeCol, "", dark, "A"); wire(mullion, "", dark, "B")
baseLerp = add("LinearInterpolate", 220, 500); wire(dark, "", baseLerp, "A"); wire(facadeCol, "", baseLerp, "B"); wire(winMask, "", baseLerp, "Alpha")
out(baseLerp, "MP_BaseColor")
e1 = add("Multiply", 0, 1720); wire(winMask, "", e1, "A"); wire(litFrac, "", e1, "B")
e2 = add("Multiply", 160, 1720); wire(e1, "", e2, "A"); wire(glowInt, "", e2, "B")
e3 = add("Multiply", 320, 1680); wire(glowCol, "", e3, "A"); wire(e2, "", e3, "B")
out(e3, "MP_EmissiveColor")
out(rough, "MP_Roughness"); out(metal, "MP_Metallic")

snt.call(MT, "layout_expressions", {"material_or_function": MO})
try:
    snt.call(MT, "recompile", {"material_or_function": MO}); print("RECOMPILE OK")
except Exception as e:
    print("RECOMPILE ERROR:", str(e)[:400])

# --- district instances ---
mis = {}
for name, (fc, gc, lit) in DISTRICTS.items():
    asset = f"MI_Snt_Facade_{name}"; ref = f"{FOLDER}/{asset}.{asset}"
    snt.call(MIT, "create", {"folder_path": FOLDER, "asset_name": asset, "parent": MO})
    snt.call(MIT, "set_vector_parameter", {"instance": {"refPath": ref}, "name": "FacadeColor", "value": {"r": fc[0], "g": fc[1], "b": fc[2], "a": 1.0}})
    snt.call(MIT, "set_vector_parameter", {"instance": {"refPath": ref}, "name": "GlowColor", "value": {"r": gc[0], "g": gc[1], "b": gc[2], "a": 1.0}})
    snt.call(MIT, "set_scalar_parameter", {"instance": {"refPath": ref}, "name": "LitFraction", "value": lit})
    mis[name] = ref; print("MI", name)

# --- test on a tower ---
t = snt.spawn_asset("/Game/LevelPrototyping/Meshes/SM_Cube", name="FacadeTest", location={"x": 0, "y": 0, "z": 0}, scale={"x": 8, "y": 8, "z": 34})
snt.set_material(t, mis["Commercial"])
snt.set_cam({"x": -1900, "y": -1900, "z": 1500}, {"pitch": -18.0, "yaw": 45.0, "roll": 0.0})
print("shot:", snt.shot("facade_test"))
print("DONE")
