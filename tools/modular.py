"""Assemble real buildings from /Game/ModularBuildingSet for LVL_City.

Measured module grid (see build notes): horizontal unit 150 cm, a BAY = 600 cm (4 modules);
ground storefront floor = 394 cm, each upper brick-window floor = 351 cm. Facade pieces are thin
and their detailed FRONT faces +X at yaw 0 (windows on +X). We tile bays along local +Y, stack
floors in +Z, back the facade with a brick mass cube, and rotate the whole building by `yaw` so it
can face any street. Buildings are filed under City/Buildings/Modular.

Run via build_modular.py; this module exposes `building()`.
"""
import math
import snt

MB = "/Game/ModularBuildingSet/Meshes"
MAT = "/Game/ModularBuildingSet/materials"
CUBE = "/Game/LevelPrototyping/Meshes/SM_Cube"
BAY = 600.0; FH0 = 394.0; FH = 351.0

def _m(sub): return f"{MB}/{sub}.{sub.split('/')[-1]}"
# ground storefronts (4-wide, center-pivot), variants for variety
STORE = [_m("Store_fronts/store_front_windows_intact_4x1_a"),
         _m("Store_fronts/store_front_windows_intact_4x1_b"),
         _m("Store_fronts/store_front_door_4x1_a"),
         _m("Store_fronts/store_front_shutters_4x1_a")]
# upper brick-window floors (2-wide / left-pivot; two fill one bay)
UPPER = [_m("Upper_Brick_Wndws/upper_brick_wndw_a_l_2x2"),
         _m("Upper_Brick_Wndws/upper_brick_wndw_b_l_2x2"),
         _m("Upper_Brick_Wndws/upper_brick_wndw_c_l_2x2")]
ROOF = _m("Roof_Trims/beam_roof_trim_4x1_a")
BRICKS = [f"{MAT}/Bricks_Tiles/brick_wall_red.brick_wall_red",
          f"{MAT}/Bricks_Tiles/brick_wall_beige.brick_wall_beige",
          f"{MAT}/Bricks_Tiles/brick_wall_grey.brick_wall_grey",
          f"{MAT}/Bricks_Tiles/brick_wall_orange.brick_wall_orange"]

def _h(a, b):
    return (((int(a) * 73856093) ^ (int(b) * 19349663) ^ ((int(a) * 7 + int(b) * 13) * 83492791)) & 0xffff) / 65535.0

def building(cx, cy, yaw, bays=4, floors=3, seed=0, folder="City/Buildings/Modular"):
    """Place one modular building centred at (cx,cy), front facing `yaw` degrees."""
    W = bays * BAY
    H = FH0 + floors * FH
    D = 600.0                                   # one bay deep
    th = math.radians(yaw)
    ct, st = math.cos(th), math.sin(th)
    def world(lx, ly):                          # local (front=+X, width=+Y) -> world
        return cx + lx * ct - ly * st, cy + lx * st + ly * ct
    def put(path, nm, lx, ly, z, extra_yaw=0.0, mat=None):
        wx, wy = world(lx, ly)
        a = snt.spawn_asset(path, name=nm, location={"x": wx, "y": wy, "z": z},
                            rotation={"pitch": 0.0, "yaw": yaw + extra_yaw, "roll": 0.0})
        if mat: snt.set_material(a, mat)
        try: snt.set_folder(a, folder)
        except Exception: pass
        return a
    tag = f"Mod_{int(cx)}_{int(cy)}"
    xf = D / 2                                   # facade pivot plane (front, +X local)
    # brick mass behind the facade (local x[-D/2, xf-30]); cube min-corner pivot in local frame
    mx, my = world(-D / 2, -W / 2)
    mass = snt.spawn_asset(CUBE, name=tag + "_mass", location={"x": mx, "y": my, "z": 0.0},
                           rotation={"pitch": 0.0, "yaw": yaw, "roll": 0.0},
                           scale={"x": (D - 30) / 100, "y": W / 100, "z": H / 100})
    snt.set_material(mass, BRICKS[int(_h(seed, 3) * len(BRICKS)) % len(BRICKS)])
    try: snt.set_folder(mass, folder)
    except Exception: pass
    for b in range(bays):
        bl = -W / 2 + b * BAY                    # bay left edge (local y)
        bc = bl + BAY / 2                        # bay centre
        put(STORE[int(_h(seed + b, 1) * len(STORE)) % len(STORE)], f"{tag}_st{b}", xf, bc, 0.0)
        for f in range(1, floors):
            z = FH0 + (f - 1) * FH
            up = UPPER[int(_h(seed + b, f) * len(UPPER)) % len(UPPER)]
            put(up, f"{tag}_u{b}_{f}a", xf, bl, z)
            put(up, f"{tag}_u{b}_{f}b", xf, bl + 300, z)
        put(ROOF, f"{tag}_rf{b}", xf, bc, FH0 + (floors - 1) * FH + 37)
    return tag
