"""Graph-building helpers for tools/build_ground.py."""


MASK_R = {"R": True, "G": False, "B": False, "A": False}
MASK_G = {"R": False, "G": True, "B": False, "A": False}


def scalar(add, name, group, value, x, y):
    return add(
        "ScalarParameter",
        x,
        y,
        {"ParameterName": name, "Group": group, "DefaultValue": value},
    )


def mask(add, source, output_name, channels, x, y, wire):
    result = add("ComponentMask", x, y, channels)
    wire(source, output_name, result, "None")
    return result


def build_parent(add, wire):
    world = add("WorldPosition", -1800, 780)
    detail_scale = scalar(add, "DetailScale", "Surface", 420.0, -1580, 520)
    detail_position = add("Divide", -1340, 680)
    wire(world, "XYZ", detail_position, "A")
    wire(detail_scale, "", detail_position, "B")
    noise = add(
        "Noise",
        -1080,
        620,
        {
            "Scale": 1.0,
            "Quality": 1,
            "Levels": 3,
            "OutputMin": 0.72,
            "OutputMax": 1.18,
            "bTurbulence": True,
        },
    )
    wire(detail_position, "", noise, "World Position")
    tint = add(
        "VectorParameter",
        -800,
        460,
        {
            "ParameterName": "SurfaceTint",
            "Group": "Surface",
            "DefaultValue": {"r": 0.18, "g": 0.17, "b": 0.16, "a": 1.0},
        },
    )
    tinted = add("Multiply", -520, 540)
    wire(noise, "", tinted, "A")
    wire(tint, "", tinted, "B")
    return world, tinted


def build_lane_mask(add, wire, world):
    across, along = _lane_axes(add, wire, world)
    width = _lane_width(add, wire, across)
    dashes = _lane_dashes(add, wire, along)
    width_dash = add("Multiply", 100, 1180)
    wire(width, "", width_dash, "A")
    wire(dashes, "", width_dash, "B")
    opacity = scalar(add, "LaneOpacity", "Lane", 1.0, 100, 1360)
    result = add("Multiply", 300, 1240)
    wire(width_dash, "", result, "A")
    wire(opacity, "", result, "B")
    return result


def _lane_axes(add, wire, world):
    texcoord = add("TextureCoordinate", -1800, 1260)
    uv_u = mask(add, texcoord, "", MASK_R, -1580, 1160, wire)
    uv_v = mask(add, texcoord, "", MASK_G, -1580, 1320, wire)
    world_x = mask(add, world, "XYZ", MASK_R, -1580, 1500, wire)
    world_y = mask(add, world, "XYZ", MASK_G, -1580, 1660, wire)
    axis = scalar(add, "RoadAxis", "Lane", 0.0, -1320, 1040)
    across = add("LinearInterpolate", -1080, 1220)
    wire(uv_u, "", across, "A")
    wire(uv_v, "", across, "B")
    wire(axis, "", across, "Alpha")
    along = add("LinearInterpolate", -1080, 1540)
    wire(world_y, "", along, "A")
    wire(world_x, "", along, "B")
    wire(axis, "", along, "Alpha")
    return across, along


def _lane_width(add, wire, across):
    centered = add("Add", -840, 1220, {"ConstB": -0.5})
    wire(across, "", centered, "A")
    distance = add("Abs", -660, 1220)
    wire(centered, "", distance, "None")
    half_width = scalar(add, "LaneHalfWidth", "Lane", 0.018, -840, 1060)
    delta = add("Subtract", -460, 1180)
    wire(half_width, "", delta, "A")
    wire(distance, "", delta, "B")
    feather = scalar(add, "LaneFeather", "Lane", 0.006, -460, 1020)
    normalized = add("Divide", -260, 1180)
    wire(delta, "", normalized, "A")
    wire(feather, "", normalized, "B")
    result = add("Saturate", -80, 1180)
    wire(normalized, "", result, "None")
    return result


def _lane_dashes(add, wire, along):
    period = scalar(add, "DashPeriod", "Lane", 700.0, -840, 1420)
    dash_uv = add("Divide", -660, 1540)
    wire(along, "", dash_uv, "A")
    wire(period, "", dash_uv, "B")
    fraction = add("Frac", -460, 1540)
    wire(dash_uv, "", fraction, "None")
    duty = scalar(add, "DashDuty", "Lane", 0.56, -460, 1380)
    delta = add("Subtract", -260, 1500)
    wire(duty, "", delta, "A")
    wire(fraction, "", delta, "B")
    result = add("Saturate", -80, 1500)
    wire(delta, "", result, "None")
    return result
