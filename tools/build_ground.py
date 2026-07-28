"""Author the procedural ground-detail materials used by LVL_City.

The project-owned parent uses world-space procedural noise, so large scaled
planes retain visible detail without a third-party texture dependency. Road
instances add a local-UV dashed centre line without extra geometry;
park/plaza instances turn the lane mask off. Run with the editor MCP endpoint
on :8000:

    python tools/build_ground.py
"""

import json

import ground_material_graph as graph
import snt


MT = "editor_toolset.toolsets.material.MaterialTools"
MIT = "editor_toolset.toolsets.material_instance.MaterialInstanceTools"
AT = "editor_toolset.toolsets.asset.AssetTools"
FOLDER = "/Game/Sentinal/CityKit/Materials"
MATNAME = "M_Snt_Ground"
MATREF = f"{FOLDER}/{MATNAME}.{MATNAME}"
MATOBJ = {"refPath": MATREF}

# name -> tint, detail scale (cm), roughness, road axis, lane opacity
# Axis 0: vertical road (U is across, world Y is along).
# Axis 1: horizontal road (V is across, world X is along).
INSTANCES = {
    "RoadTexV": ((0.18, 0.17, 0.16), 420.0, 0.92, 0.0, 1.0),
    "RoadTexH": ((0.18, 0.17, 0.16), 420.0, 0.92, 1.0, 1.0),
    "ParkTex": ((0.25, 0.56, 0.24), 360.0, 0.96, 0.0, 0.0),
    "PlazaTex": ((0.66, 0.62, 0.56), 300.0, 0.88, 0.0, 0.0),
}


def ref_path(value):
    if isinstance(value, dict):
        return value.get("refPath")
    if isinstance(value, list):
        return ref_path(value[0]) if value else None
    return value


_classes = {}


def expression_class(short_name):
    if short_name in _classes:
        return _classes[short_name]
    result = snt.rv(
        snt.call(
            MT,
            "list_expression_classes",
            {"material_or_function": MATOBJ, "search": short_name},
        )
    )
    for entry in result if isinstance(result, list) else [result]:
        path = ref_path(entry)
        if path and path.split(".")[-1].endswith(
            "MaterialExpression" + short_name
        ):
            _classes[short_name] = path
            return path
    raise RuntimeError(f"Material expression class not found: {short_name}")


def add(short_name, x, y, properties=None):
    result = snt.rv(
        snt.call(
            MT,
            "add_expression",
            {
                "material_or_function": MATOBJ,
                "expression_class": {"refPath": expression_class(short_name)},
                "x": x,
                "y": y,
            },
        )
    )
    path = ref_path(result)
    if properties:
        snt.set_props(path, properties)
    return path


def wire(source, output_name, target, input_name):
    snt.call(
        MT,
        "connect_expressions",
        {
            "from_expression": {"refPath": source},
            "from_output_name": output_name,
            "to_expression": {"refPath": target},
            "to_input_name": input_name,
        },
    )


def output(expression, material_property, output_name=""):
    snt.call(
        MT,
        "connect_to_output",
        {
            "expression": {"refPath": expression},
            "output_name": output_name,
            "material_property": material_property,
        },
    )


def create_instances():
    for name, (tint, scale, roughness, axis, lane_opacity) in INSTANCES.items():
        asset_name = f"MI_Snt_{name}"
        asset_path = f"{FOLDER}/{asset_name}"
        ref = f"{FOLDER}/{asset_name}.{asset_name}"
        instance = {"refPath": ref}
        if snt.rv(snt.call(AT, "exists", {"path": asset_path})):
            snt.call(MIT, "set_parent", {"instance": instance, "parent": MATOBJ})
            snt.call(MIT, "clear_parameters", {"instance": instance})
        else:
            snt.call(
                MIT,
                "create",
                {"folder_path": FOLDER, "asset_name": asset_name, "parent": MATOBJ},
            )
        snt.call(
            MIT,
            "set_vector_parameter",
            {
                "instance": instance,
                "name": "SurfaceTint",
                "value": {"r": tint[0], "g": tint[1], "b": tint[2], "a": 1.0},
            },
        )
        for parameter, value in (
            ("DetailScale", scale),
            ("Roughness", roughness),
            ("RoadAxis", axis),
            ("LaneOpacity", lane_opacity),
        ):
            snt.call(
                MIT,
                "set_scalar_parameter",
                {"instance": instance, "name": parameter, "value": value},
            )
        print("instance:", asset_name)


def ensure_empty_parent():
    if not snt.rv(snt.call(AT, "exists", {"path": f"{FOLDER}/{MATNAME}"})):
        snt.call(
            MT,
            "create_material",
            {"folder_path": FOLDER, "asset_name": MATNAME},
        )
        return
    expressions = snt.rv(
        snt.call(MT, "get_expressions", {"material_or_function": MATOBJ})
    )
    for expression in expressions or []:
        snt.call(
            MT,
            "delete_expression",
            {"material_or_function": MATOBJ, "expression": expression},
        )


def main():
    assets = [f"MI_Snt_{name}" for name in INSTANCES]
    ensure_empty_parent()
    world, tinted = graph.build_parent(add, wire)
    lane_mask = graph.build_lane_mask(add, wire, world)
    lane_color = add(
        "VectorParameter",
        300,
        840,
        {
            "ParameterName": "LaneColor",
            "Group": "Lane",
            "DefaultValue": {"r": 0.86, "g": 0.72, "b": 0.34, "a": 1.0},
        },
    )
    final_color = add("LinearInterpolate", 560, 660)
    wire(tinted, "", final_color, "A")
    wire(lane_color, "", final_color, "B")
    wire(lane_mask, "", final_color, "Alpha")
    roughness = add(
        "ScalarParameter",
        560,
        940,
        {"ParameterName": "Roughness", "Group": "Surface", "DefaultValue": 0.92},
    )
    output(final_color, "MP_BaseColor")
    output(roughness, "MP_Roughness")
    snt.call(MT, "layout_expressions", {"material_or_function": MATOBJ})
    snt.call(MT, "recompile", {"material_or_function": MATOBJ})
    create_instances()
    paths = [f"{FOLDER}/{MATNAME}"] + [f"{FOLDER}/{name}" for name in assets]
    snt.call(AT, "save_assets", {"asset_paths": paths})
    print(json.dumps({"saved": paths}, indent=2))


if __name__ == "__main__":
    main()
