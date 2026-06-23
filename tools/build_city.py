"""LVL_City v5 — the walled retro-future strategy city, wired into the C++ sim/selection layer.

Buildings are spawned as C++ `ASntBuilding` actors: each composes its own greybox silhouette
(podium + setback tower + parapet + district roof feature) in OnConstruction from the district /
height / footprint params pushed here, and registers an authoritative FSntBuildingRecord on
BeginPlay via its USntWorldBindingComponent (keyed by StableWorldEntityKey). Roads, walls,
vegetation and vehicles stay as static representations. Every actor is filed under a World
Outliner folder ("City/..."). Idempotent (clean-slate first). Captures overview/mid/street.
Run: python tools/build_city.py
"""
import time
import snt

# Throttle spawning so the editor processes/GCs between bursts (the full regen otherwise crashes
# this heavy scene). Brief pause every N spawns.
_spawned = [0]
def _throttle():
    _spawned[0] += 1
    if _spawned[0] % 35 == 0:
        time.sleep(0.4)

PLANE = "/Game/LevelPrototyping/Meshes/SM_Plane"
CUBE = "/Game/LevelPrototyping/Meshes/SM_Cube"      # min-corner pivot
CYL = "/Game/LevelPrototyping/Meshes/SM_Cylinder"   # center-bottom pivot
SNTBLD = "/Script/sentinal.SntBuilding"             # C++ record-backed selectable building
U = 100.0
FMAT = "/Game/Sentinal/CityKit/Materials"
def mat(n): return f"{FMAT}/MI_Snt_{n}.MI_Snt_{n}"
GRASS = mat("Grass"); PARK = mat("Park"); ROOF = mat("Roof")
# readable asphalt grey for roads (the kit's Ground_Rubble/Road is too dark to read at this light)
KM = "/Game/ModularBuildingSet/materials"
ROAD = mat("Asphalt")
# our district code -> ESntDistrict enumerator name (set on ASntBuilding.District)
DISTR = {"Down": "Downtown", "Civic": "Civic", "Commercial": "Commercial",
         "Residential": "Residential", "Industrial": "Industrial", "Slum": "Slum"}

def hsh(a, b):
    return (((int(a) * 73856093) ^ (int(b) * 19349663) ^ ((int(a) * 7 + int(b) * 13) * 83492791)) & 0xffff) / 65535.0

# ---- support materials (idempotent; first run creates, later runs reuse) ----
# Greybox base colors are scaled ~0.62 vs the original flat-daylight values so they keep their
# on-screen brightness at the brighter exposure (0.85) that the darker ModularBuildingSet kit needs.
EXTRA = {
    "Roof":     ((0.32, 0.32, 0.30, 1.0), 0.9),    # light rooftop trim
    "Wall":     ((0.29, 0.28, 0.27, 1.0), 0.9),    # concrete curtain wall
    "Sidewalk": ((0.37, 0.37, 0.38, 1.0), 0.85),   # light-grey curb band
    "Dirt":     ((0.21, 0.16, 0.10, 1.0), 1.0),    # undeveloped lot
    "Trunk":    ((0.12, 0.08, 0.05, 1.0), 0.95),   # tree trunk
    "Tree":     ((0.10, 0.25, 0.11, 1.0), 0.85),   # foliage A
    "Tree2":    ((0.15, 0.31, 0.14, 1.0), 0.85),   # foliage B
    "CarRed":   ((0.37, 0.06, 0.06, 1.0), 0.40),
    "CarWhite": ((0.52, 0.53, 0.54, 1.0), 0.40),
    "CarTeal":  ((0.06, 0.28, 0.31, 1.0), 0.40),
    "CarBlue":  ((0.09, 0.14, 0.34, 1.0), 0.40),
    "CarDark":  ((0.05, 0.06, 0.07, 1.0), 0.45),
}
for nm, (rgba, rough) in EXTRA.items():
    try: snt.mi_create(f"MI_Snt_{nm}", rgba, roughness=rough)
    except Exception: pass
for nm, rgba in [("Roof", (0.32, 0.32, 0.30, 1.0)), ("Grass", (0.12, 0.26, 0.11, 1.0))]:
    try: snt.mi_color(mat(nm), rgba)
    except Exception: pass
# brighter flat brick for the modular-kit mass (kit PBR brick is near-black; ASntModularBuilding
# hard-references these MICs, so they must exist before the C++ loads them).
for nm, rgba in [("KitBrick_Red", (0.46, 0.23, 0.18, 1.0)), ("KitBrick_Beige", (0.55, 0.49, 0.39, 1.0)),
                 ("KitBrick_Grey", (0.42, 0.42, 0.44, 1.0)),
                 ("Asphalt", (0.12, 0.12, 0.125, 1.0)), ("Curb", (0.26, 0.26, 0.27, 1.0))]:
    rough = 0.82 if nm == "Asphalt" else (0.85 if nm == "Curb" else 0.92)
    try: snt.mi_create(f"MI_Snt_{nm}", rgba, roughness=rough)
    except Exception: pass
    try: snt.mi_color(mat(nm), rgba)
    except Exception: pass
WALLMAT = mat("Wall"); SIDEWALK = mat("Curb"); DIRT = mat("Dirt")   # lighter curb -> road grid reads
TRUNK = mat("Trunk"); TREE = (mat("Tree"), mat("Tree2"))
CARS = [mat("CarRed"), mat("CarWhite"), mat("CarTeal"), mat("CarBlue"), mat("CarDark")]

def place(mesh, name, cx, cy, sx, sy, sz, z_base, m, yaw=0.0, folder=None):
    if mesh == CUBE:  # min-corner pivot
        loc = {"x": cx - 0.5 * sx * U, "y": cy - 0.5 * sy * U, "z": z_base}
    else:             # plane (center) / cylinder (center-bottom)
        loc = {"x": cx, "y": cy, "z": z_base}
    a = snt.spawn_asset(mesh, name=name, location=loc, rotation={"pitch": 0.0, "yaw": yaw, "roll": 0.0},
                        scale={"x": sx, "y": sy, "z": sz})
    snt.set_material(a, m)
    if folder:
        try: snt.set_folder(a, folder)
        except Exception: pass
    _throttle()
    return a

def building(name, cx, cy, fp, H, d, seed):
    r = snt.spawn_building(SNTBLD, name, {"x": cx, "y": cy, "z": 0.0},
                           DISTR[d], H, fp, seed, name, f"City/Buildings/{DISTR[d]}")
    _throttle()
    return r

# ---- modular kit buildings (C++ ASntModularBuilding, record-backed; see modular-building-set memory) ----
SNTMOD = "/Script/sentinal.SntModularBuilding"
BAY = 600.0; FH0 = 394.0; FH = 290.0            # kit module grid (cm): bay, ground floor, window floor
MODULAR_OK = {"Commercial", "Residential", "Civic", "Industrial", "Slum"}   # never Downtown
# most low-rise is now real textured kit; only tall blocks stay greybox (glass for Down/Commercial)
MOD_CEIL = {"Commercial": 8, "Residential": 8, "Civic": 7, "Industrial": 4, "Slum": 7}
FRAC_MOD = {"Commercial": 0.85, "Residential": 0.92, "Civic": 0.75, "Industrial": 0.45, "Slum": 0.95}

def modular(name, cx, cy, yaw, d, bays, floors, depth, seed, shop):
    a = snt.spawn_class(SNTMOD, name=name, location={"x": cx, "y": cy, "z": 0.0},
                        rotation={"pitch": 0.0, "yaw": yaw, "roll": 0.0})
    r = snt.ref(a)
    snt.set_props(r, {"District": DISTR[d], "Bays": int(bays), "Floors": int(floors),
                      "Depth": int(depth), "ShapeSeed": int(seed), "bHasStorefront": bool(shop)})
    snt.set_props(r + ".WorldBinding", {"StableWorldEntityKey": name})  # registers FSntBuildingRecord on BeginPlay
    try: snt.set_folder(r, f"City/Buildings/Modular/{DISTR[d]}")
    except Exception: pass
    _throttle()
    return r

def front_yaw(ox, oy, clearx, cleary):
    # the detailed facade (+X) faces the nearest region edge (a real street wraps every region)
    cand = {0.0: clearx - ox, 180.0: clearx + ox, 90.0: cleary - oy, -90.0: cleary + oy}
    return min(cand, key=cand.get)

def tree(name, cx, cy, s=1.0):
    th = round(1.4 * s, 2)
    place(CUBE, name + "_tk", cx, cy, 0.32, 0.32, th, 0.0, TRUNK, folder="City/Vegetation")
    place(CYL, name + "_cn", cx, cy, 3.0 * s, 3.0 * s, 2.6 * s, th * U * 0.65,
          TREE[0] if hsh(cx, cy) > 0.5 else TREE[1], folder="City/Vegetation")

def car(name, cx, cy, yaw=0.0, color=None):
    color = color or CARS[int(hsh(cx, cy) * 997) % len(CARS)]
    place(CUBE, name + "_b", cx, cy, 1.9, 0.95, 0.55, 2.6, color, yaw, folder="City/Vehicles")
    place(CUBE, name + "_c", cx, cy, 1.05, 0.85, 0.45, 2.6 + 0.55 * U, color, yaw, folder="City/Vehicles")

# ---- clean slate (chunked + paced; a single bulk teardown crashes this heavy scene) ----
def _chunked_remove(actors, chunk=12, pause=0.8):
    n = 0
    for i in range(0, len(actors), chunk):
        for a in actors[i:i + chunk]:
            try: snt.remove(a); n += 1
            except Exception: pass
        time.sleep(pause)
    return n
# drop the navmesh first so 700 removals don't each trigger a Recast rebuild storm
nav = [a for a in (snt.find() or []) if any(k in snt.ref(a) for k in ["NavMeshBoundsVolume", "RecastNavMesh"])]
print("removed nav:", _chunked_remove(nav, chunk=2, pause=0.5))
print("removed SMA:", _chunked_remove(snt.find(actor_type="/Script/Engine.StaticMeshActor") or []))
print("removed SntBuilding:", _chunked_remove(snt.find(actor_type=SNTBLD) or []))
print("removed SntModular:", _chunked_remove(snt.find(actor_type=SNTMOD) or []))
for kw in ["PlazaTile", "RoadTile", "CityBlock", "Ramp", "Wall_", "Hwy_", "Bld_", "Park_",
           "Road", "Walk_", "Ground", "DbgTower", "FacadeTest", "Tree", "Car_", "Dirt_", "Bastion"]:
    _chunked_remove(snt.find(name=kw) or [], chunk=12, pause=0.3)

# ---- city dimensions (raise N for a bigger city) ----
STEP = 3000; N = 10
centers = [(-(N - 1) / 2 + k) * STEP for k in range(N)]; half = (N - 1) / 2
RING = centers[N - 1] + STEP / 2                # outer ring road
Wt = RING + 700.0                               # curtain-wall centerline half-extent
CORE = max(1.0, round((N - 1) * 0.18))          # downtown core half-width, in blocks
GSC = round((Wt + 1200) / 100)                  # ground plane scale (half-extent ~ scale*100 cm)

# ---- ground (sized to end just outside the wall) ----
place(PLANE, "SntGround", 0, 0, GSC, GSC, 1, -3.0, GRASS, folder="City")

RW = 7.0; SW = 11.0

# ---- districts ----
def district(i, j):
    if abs(i - half) <= CORE and abs(j - half) <= CORE: return "Down"
    if i >= N - 2 and j <= 1: return "Slum"
    if i < half and j >= half: return "Civic"
    if i >= half and j >= half: return "Commercial"
    if i < half and j < half: return "Residential"
    return "Industrial"
HR = {"Down": (12, 34), "Commercial": (6, 18), "Civic": (4, 10), "Residential": (3, 7),
      "Industrial": (3, 11), "Slum": (2, 6)}

# ---- irregular blocks: fuse some adjacent cells into larger superblocks so the
#      grid stops reading as even squares (downtown towers + slums stay fine-grained) ----
region = {}            # (i, j) -> region index
regions = []           # index -> bounds + district
def infree(c): return 0 <= c[0] < N and 0 <= c[1] < N and c not in region
for i in range(N):
    for j in range(N):
        if (i, j) in region: continue
        d = district(i, j); pieces = [(i, j)]
        if d not in ("Down", "Slum") and hsh(i * 9 + 1, j * 7 + 3) > 0.58:
            s = hsh(i * 5 + 2, j * 11 + 4)
            cand = ([(i + 1, j)] if s < 0.40 else                       # 2x1
                    [(i, j + 1)] if s < 0.66 else                       # 1x2
                    [(i + 1, j), (i, j + 1), (i + 1, j + 1)] if s < 0.85 else  # 2x2
                    [(i + 1, j), (i + 2, j)])                           # 3x1
            if all(infree(c) and district(*c) == d for c in cand):
                pieces += cand
        idx = len(regions)
        for c in pieces: region[c] = idx
        ii = [c[0] for c in pieces]; jj = [c[1] for c in pieces]
        regions.append({"d": d, "i0": min(ii), "i1": max(ii), "j0": min(jj), "j1": max(jj),
                        "cx": (centers[min(ii)] + centers[max(ii)]) / 2,
                        "cy": (centers[min(jj)] + centers[max(jj)]) / 2})

# ---- segmented street network: a street exists between two cells only when they
#      belong to different superblocks. Run-length merges keep each street one plane. ----
def runs(present):
    s = None
    for k, v in enumerate(list(present) + [False]):
        if v and s is None: s = k
        elif not v and s is not None: yield (s, k - 1); s = None
LO = centers[0] - STEP / 2; HI = centers[N - 1] + STEP / 2
vbounds = [(LO, [True] * N), (HI, [True] * N)] + \
          [(centers[i] + STEP / 2, [region[(i, j)] != region[(i + 1, j)] for j in range(N)]) for i in range(N - 1)]
hbounds = [(LO, [True] * N), (HI, [True] * N)] + \
          [(centers[j] + STEP / 2, [region[(i, j)] != region[(i, j + 1)] for i in range(N)]) for j in range(N - 1)]
for xg, pres in vbounds:
    for s, e in runs(pres):
        cy = (centers[s] + centers[e]) / 2; ln = (e - s + 1) * STEP / 100
        place(PLANE, f"Walk_V_{int(xg)}_{s}", xg, cy, SW, ln, 1, 1.4, SIDEWALK, folder="City/Roads")
        place(PLANE, f"Road_V_{int(xg)}_{s}", xg, cy, RW, ln, 1, 2.0, ROAD, folder="City/Roads")
for yg, pres in hbounds:
    for s, e in runs(pres):
        cx = (centers[s] + centers[e]) / 2; ln = (e - s + 1) * STEP / 100
        place(PLANE, f"Walk_H_{int(yg)}_{s}", cx, yg, ln, SW, 1, 1.4, SIDEWALK, folder="City/Roads")
        place(PLANE, f"Road_H_{int(yg)}_{s}", cx, yg, ln, RW, 1, 2.0, ROAD, folder="City/Roads")

# ---- per-region content (footprints clamped to the superblock's clear area) ----
nb = nt = nc = 0
def fill_buildings(cx, cy, clearx, cleary, d, sb):
    global nb
    pitch = 940.0 if d != "Slum" else 620.0
    ncol = max(1, int((2 * clearx) // pitch)); nrow = max(1, int((2 * cleary) // pitch))
    x0 = -(ncol - 1) / 2 * pitch; y0 = -(nrow - 1) / 2 * pitch
    lo, hi = HR[d]; fpb = 8.5 if d != "Slum" else 5.0
    for a in range(ncol):
        for b in range(nrow):
            ox = x0 + a * pitch; oy = y0 + b * pitch
            fp = round(min(fpb * (0.85 + 0.28 * hsh(sb + a * 13, sb + b * 7)),
                           2 * (clearx - abs(ox)) / U, 2 * (cleary - abs(oy)) / U), 2)
            if fp < 2.0: continue
            H = round(lo + (hi - lo) * (hsh(sb + a, sb + b * 3) ** 1.4), 1)
            building(f"Bld_{int(cx)}_{int(cy)}_{a}_{b}", cx + ox, cy + oy, fp, H, d, sb + a * 101 + b * 7)
            nb += 1

def fill_modular(cx, cy, clearx, cleary, d, sb):
    # coarser lattice of larger, record-backed modular kit buildings (one per ~block) facing a street
    global nb
    lo, hi = HR[d]; pitch = 2200.0
    ncol = max(1, int((2 * clearx) // pitch)); nrow = max(1, int((2 * cleary) // pitch))
    x0 = -(ncol - 1) / 2 * pitch; y0 = -(nrow - 1) / 2 * pitch
    for a in range(ncol):
        for b in range(nrow):
            ox = x0 + a * pitch; oy = y0 + b * pitch
            maxb = int(2 * min(clearx - abs(ox), cleary - abs(oy)) // BAY)  # bays/depth that fit the slot
            if maxb < 2: continue
            H = round(lo + (hi - lo) * (hsh(sb + a, sb + b * 3) ** 1.4), 1)
            floors = max(2, min(5, int(round((min(H, MOD_CEIL[d]) * U - FH0) / FH)) + 1))
            bays = max(2, min(6, maxb)); depth = max(1, min(2, maxb))
            modular(f"Bld_{int(cx)}_{int(cy)}_{a}_{b}", cx + ox, cy + oy, front_yaw(ox, oy, clearx, cleary),
                    d, bays, floors, depth, sb + a * 101 + b * 7, d != "Industrial"); nb += 1

def fill_built(cx, cy, clearx, cleary, d, sb):
    # whole-region choice: modular kit for eligible low-rise districts, else greybox towers/blocks
    if d in MODULAR_OK and hsh(sb * 7 + 1, sb * 3 + 2) < FRAC_MOD[d]:
        fill_modular(cx, cy, clearx, cleary, d, sb)
    else:
        fill_buildings(cx, cy, clearx, cleary, d, sb)

def fill_park(cx, cy, clearx, cleary, sb):
    global nt
    place(PLANE, f"Park_{int(cx)}_{int(cy)}", cx, cy, 2 * clearx / U, 2 * cleary / U, 1, 0.9, PARK, folder="City/Vegetation")
    ncol = max(2, int(2 * clearx / 760)); nrow = max(2, int(2 * cleary / 760))
    for a in range(ncol):
        for b in range(nrow):
            tx = cx - clearx + (a + 0.5) * (2 * clearx / ncol) + (hsh(sb + a, b) - 0.5) * 280
            ty = cy - cleary + (b + 0.5) * (2 * cleary / nrow) + (hsh(sb, b + a) - 0.5) * 280
            tree(f"Tree_{int(cx)}_{int(cy)}_{a}_{b}", tx, ty, 0.8 + 0.45 * hsh(a + sb, b)); nt += 1

def fill_plaza(cx, cy, clearx, cleary, sb):
    global nc
    place(PLANE, f"PlazaTile_{int(cx)}_{int(cy)}", cx, cy, 2 * clearx / U, 2 * cleary / U, 1, 0.8, SIDEWALK, folder="City/Vehicles")
    ncol = max(1, int(2 * clearx / 760)); nrow = max(1, int(2 * cleary / 470))
    for a in range(ncol):
        for b in range(nrow):
            px = cx - clearx + (a + 0.5) * (2 * clearx / ncol)
            py = cy - cleary + (b + 0.5) * (2 * cleary / nrow)
            car(f"Car_{int(cx)}_{int(cy)}_{a}_{b}", px, py, 90.0); nc += 1

for reg in regions:
    d = reg["d"]; cx = reg["cx"]; cy = reg["cy"]
    nx = reg["i1"] - reg["i0"] + 1; ny = reg["j1"] - reg["j0"] + 1
    merged = nx * ny > 1
    clearx = nx * STEP / 2 - (SW / 2) * U; cleary = ny * STEP / 2 - (SW / 2) * U
    sb = reg["i0"] * 101 + reg["j0"] * 7
    rr = hsh(reg["i0"] * 3 + 1, reg["j0"] * 5 + 2)
    if merged:                                   # superblocks lean toward open civic space
        if d in ("Residential", "Civic") and rr > 0.30:
            fill_park(cx, cy, clearx, cleary, sb); continue
        if d == "Commercial" and rr > 0.42:
            fill_plaza(cx, cy, clearx, cleary, sb); continue
        if d == "Industrial" and rr > 0.42:
            place(PLANE, f"Dirt_{int(cx)}_{int(cy)}", cx, cy, 2 * clearx / U, 2 * cleary / U, 1, 0.5, DIRT, folder="City/Lots")
            building(f"Bld_{int(cx)}_{int(cy)}_shed", cx, cy, 7.0, 4.0, "Industrial", sb); nb += 1
            place(CYL, f"Dirt_{int(cx)}_{int(cy)}_tank", cx + clearx * 0.4, cy - cleary * 0.4, 4.0, 4.0, 3.0, 0.5, ROOF, folder="City/Lots")
            continue
        fill_built(cx, cy, clearx, cleary, d, sb); continue
    # singleton cell
    if d == "Industrial" and rr > 0.58:
        place(PLANE, f"Dirt_{int(cx)}_{int(cy)}", cx, cy, 2 * clearx / U, 2 * cleary / U, 1, 0.5, DIRT, folder="City/Lots")
        continue
    if d not in ("Down", "Slum") and rr > 0.84:
        fill_park(cx, cy, clearx, cleary, sb); continue
    fill_built(cx, cy, clearx, cleary, d, sb)
    if d in ("Residential", "Civic", "Commercial"):              # street trees on the frontage
        for s, (tx, ty) in enumerate([(cx - 1040, cy), (cx + 1040, cy), (cx, cy - 1040), (cx, cy + 1040)]):
            if hsh(reg["i0"] + s, reg["j0"] + s) > 0.4:
                tree(f"Tree_st_{int(cx)}_{int(cy)}_{s}", tx, ty, 0.7); nt += 1
print("buildings:", nb, "trees:", nt, "cars:", nc, "regions:", len(regions))

# ---- cars cruising the ring road ----
for k, p in enumerate(range(int(-RING + 1500), int(RING), 2600)):
    car(f"Car_ring_a_{k}", p, -RING, 0.0); car(f"Car_ring_b_{k}", p, RING, 0.0)
    car(f"Car_ring_c_{k}", -RING, p, 90.0); car(f"Car_ring_d_{k}", RING, p, 90.0)

# ---- gated curtain wall + bastion towers ----
T = 3.0; WH = 7.0; GW = 850.0
GATES = [-STEP / 2, STEP / 2]
def wall_run(place_seg):
    pts = [-Wt]
    for g in sorted(GATES): pts += [g - GW, g + GW]
    pts += [Wt]
    for k in range(0, len(pts), 2):
        a, b = pts[k], pts[k + 1]
        if b - a > 1: place_seg(a, b)
wall_run(lambda a, b: place(CUBE, f"Wall_N_{int(a)}", (a + b) / 2,  Wt, (b - a) / U, T, WH, 0.0, WALLMAT, folder="City/Walls"))
wall_run(lambda a, b: place(CUBE, f"Wall_S_{int(a)}", (a + b) / 2, -Wt, (b - a) / U, T, WH, 0.0, WALLMAT, folder="City/Walls"))
wall_run(lambda a, b: place(CUBE, f"Wall_E_{int(a)}",  Wt, (a + b) / 2, T, (b - a) / U, WH, 0.0, WALLMAT, folder="City/Walls"))
wall_run(lambda a, b: place(CUBE, f"Wall_W_{int(a)}", -Wt, (a + b) / 2, T, (b - a) / U, WH, 0.0, WALLMAT, folder="City/Walls"))

def bastion(name, cx, cy):
    place(CUBE, name, cx, cy, 5.0, 5.0, WH + 3.0, 0.0, WALLMAT, folder="City/Walls")
    place(CUBE, name + "_cap", cx, cy, 5.4, 5.4, 0.6, (WH + 3.0) * U, ROOF, folder="City/Walls")
span = [-Wt + k * (2 * Wt / 6) for k in range(7)]
span = [p for p in span if all(abs(p - g) > GW + 200 for g in GATES)]
span += [g - GW - 250 for g in GATES] + [g + GW + 250 for g in GATES]
for p in sorted(set(round(v) for v in span)):
    bastion(f"Bastion_N_{int(p)}", p,  Wt); bastion(f"Bastion_S_{int(p)}", p, -Wt)
    if abs(abs(p) - Wt) > 10:
        bastion(f"Bastion_E_{int(p)}",  Wt, p); bastion(f"Bastion_W_{int(p)}", -Wt, p)
print("wall + bastions done")

# ---- cinematic golden-hour light + filmic grade (more real, less flat/cartoon) ----
BASE = "/Game/Maps/LVL_City.LVL_City:PersistentLevel."
try:
    snt.set_props(BASE + "DirectionalLight_0.LightComponent0",
                  {"Intensity": 7.0, "bUseTemperature": True, "Temperature": 5300.0,
                   "LightSourceAngle": 0.6, "bAtmosphereSunLight": True,
                   "RelativeRotation": {"pitch": -26.0, "yaw": -128.0, "roll": 0.0}})  # low sun, long shadows
except Exception as e: print("sun:", str(e)[:100])
try: snt.set_props(BASE + "SkyLight_0.SkyLightComponent0", {"Intensity": 2.0})
except Exception as e: print("sky:", str(e)[:100])
fog = next((snt.ref(a) for a in (snt.find(actor_type="/Script/Engine.ExponentialHeightFog") or [])), None)
if fog:
    try:
        comp = snt.get_props(fog, ["component"])
        fc = comp.get("component") if isinstance(comp, dict) else None
        if fc:
            snt.set_props(snt.ref(fc), {"FogDensity": 0.012, "FogHeightFalloff": 0.2, "StartDistance": 1500.0,
                                        "bEnableVolumetricFog": False})  # atmospheric haze for depth
    except Exception as e: print("fog:", str(e)[:80])
ppv = next((snt.ref(a) for a in (snt.find() or []) if "PostProcessVolume" in snt.ref(a)), None)
if ppv:
    snt.set_props(ppv, {"Settings": {
        "bOverride_AutoExposureMethod": True, "AutoExposureMethod": "AEM_Histogram",
        "bOverride_AutoExposureBias": True, "AutoExposureBias": 0.0,
        "bOverride_AutoExposureMinBrightness": True, "AutoExposureMinBrightness": 0.50,
        "bOverride_AutoExposureMaxBrightness": True, "AutoExposureMaxBrightness": 0.50,
        "bOverride_AutoExposureSpeedUp": True, "AutoExposureSpeedUp": 100.0,
        "bOverride_AutoExposureSpeedDown": True, "AutoExposureSpeedDown": 100.0,
        "bOverride_BloomIntensity": True, "BloomIntensity": 0.55, "bOverride_BloomThreshold": True, "BloomThreshold": 0.4,
        "bOverride_ColorSaturation": True, "ColorSaturation": {"x": 0.9, "y": 0.9, "z": 0.9, "w": 1.0},
        "bOverride_ColorContrast": True, "ColorContrast": {"x": 1.12, "y": 1.12, "z": 1.12, "w": 1.0},
        "bOverride_VignetteIntensity": True, "VignetteIntensity": 0.4,
        "bOverride_AmbientOcclusionIntensity": True, "AmbientOcclusionIntensity": 0.7,
        "bOverride_AmbientOcclusionRadius": True, "AmbientOcclusionRadius": 70.0}})

# camera framing scales with the city's wall extent
OV = Wt * 1.9
views = [
    ("overview", {"x": -OV, "y": -OV, "z": OV * 0.82}, {"pitch": -36.0, "yaw": 45.0, "roll": 0.0}),
    ("mid", {"x": -OV * 0.58, "y": -OV * 0.58, "z": OV * 0.40}, {"pitch": -28.0, "yaw": 45.0, "roll": 0.0}),
    ("street", {"x": -1500, "y": -9000, "z": 1400}, {"pitch": -7.0, "yaw": 36.0, "roll": 0.0}),
]
print("shots:", snt.multishot("city", views))
print("DONE")
