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
import remote_component_tools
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
GRASS = mat("Grass"); PARK = mat("ParkTex"); ROOF = mat("Roof")
# H-1.5: project-owned procedural ground detail plus material-baked dashed centre lines.
ROAD_V = mat("RoadTexV"); ROAD_H = mat("RoadTexH")
PLAZA = mat("PlazaTex")
KM = "/Game/ModularBuildingSet/materials"
# our district code -> ESntDistrict enumerator name (set on ASntBuilding.District)
DISTR = {"Down": "Downtown", "Civic": "Civic", "Commercial": "Commercial",
         "Residential": "Residential", "Industrial": "Industrial", "Slum": "Slum"}

def hsh(a, b):
    return (((int(a) * 73856093) ^ (int(b) * 19349663) ^ ((int(a) * 7 + int(b) * 13) * 83492791)) & 0xffff) / 65535.0

# ---- support materials (idempotent; first run creates, later runs reuse) ----
# Greybox base colors are scaled ~0.62 vs the original flat-daylight values so they keep their
# on-screen brightness for the darker ModularBuildingSet kit. NOTE (H-1.1): the play-frame exposure is
# locked at 0.35 in the cinematic block below (lower AutoExposureMin/Max == brighter; "0.85=brighter"
# here was wrong — higher reads darker under ExtendDefaultLuminanceRange).
EXTRA = {
    "Roof":     ((0.32, 0.32, 0.30, 1.0), 0.9),    # light rooftop trim
    "Wall":     ((0.17, 0.16, 0.145, 1.0), 0.95),  # defense: dark warm curtain wall, tone-distinct from buildings so the perimeter reads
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
                 ("Asphalt", (0.055, 0.052, 0.05, 1.0)), ("Curb", (0.26, 0.26, 0.27, 1.0))]:
    rough = 0.96 if nm == "Asphalt" else (0.85 if nm == "Curb" else 0.92)   # dark matte asphalt: stops mirroring the blue sky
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

def ground(name, cx, cy, sx, sy, z_base, material, folder):
    """Place presentation-only ground that never contributes collision or nav."""
    actor = place(PLANE, name, cx, cy, sx, sy, 1, z_base, material, folder=folder)
    component = snt.ref(actor) + ".StaticMeshComponent0"
    snt.set_props(component, {"bCanEverAffectNavigation": False})
    remote_component_tools.set_no_collision(component)
    return actor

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
        ground(f"Walk_V_{int(xg)}_{s}", xg, cy, SW, ln, 1.4, SIDEWALK, "City/Roads")
        ground(f"Road_V_{int(xg)}_{s}", xg, cy, RW, ln, 2.0, ROAD_V, "City/Roads")
for yg, pres in hbounds:
    for s, e in runs(pres):
        cx = (centers[s] + centers[e]) / 2; ln = (e - s + 1) * STEP / 100
        ground(f"Walk_H_{int(yg)}_{s}", cx, yg, ln, SW, 1.4, SIDEWALK, "City/Roads")
        ground(f"Road_H_{int(yg)}_{s}", cx, yg, ln, RW, 2.1, ROAD_H, "City/Roads")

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
    ground(f"Park_{int(cx)}_{int(cy)}", cx, cy, 2 * clearx / U, 2 * cleary / U,
           0.9, PARK, "City/Vegetation")
    ncol = max(2, int(2 * clearx / 880)); nrow = max(2, int(2 * cleary / 880))  # H-1.5: sparser tree pitch (760->880) for readable, inhabited-not-cluttered parks
    for a in range(ncol):
        for b in range(nrow):
            tx = cx - clearx + (a + 0.5) * (2 * clearx / ncol) + (hsh(sb + a, b) - 0.5) * 280
            ty = cy - cleary + (b + 0.5) * (2 * cleary / nrow) + (hsh(sb, b + a) - 0.5) * 280
            tree(f"Tree_{int(cx)}_{int(cy)}_{a}_{b}", tx, ty, 0.8 + 0.45 * hsh(a + sb, b)); nt += 1

def fill_plaza(cx, cy, clearx, cleary, sb):
    global nc
    ground(f"PlazaTile_{int(cx)}_{int(cy)}", cx, cy, 2 * clearx / U, 2 * cleary / U,
           0.8, PLAZA, "City/Vehicles")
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
            ground(f"Dirt_{int(cx)}_{int(cy)}", cx, cy, 2 * clearx / U, 2 * cleary / U,
                   0.5, DIRT, "City/Lots")
            building(f"Bld_{int(cx)}_{int(cy)}_shed", cx, cy, 7.0, 4.0, "Industrial", sb); nb += 1
            place(CYL, f"Dirt_{int(cx)}_{int(cy)}_tank", cx + clearx * 0.4, cy - cleary * 0.4, 4.0, 4.0, 3.0, 0.5, ROOF, folder="City/Lots")
            continue
        fill_built(cx, cy, clearx, cleary, d, sb); continue
    # singleton cell
    if d == "Industrial" and rr > 0.58:
        ground(f"Dirt_{int(cx)}_{int(cy)}", cx, cy, 2 * clearx / U, 2 * cleary / U,
               0.5, DIRT, "City/Lots")
        continue
    if d not in ("Down", "Slum") and rr > 0.84:
        fill_park(cx, cy, clearx, cleary, sb); continue
    fill_built(cx, cy, clearx, cleary, d, sb)
    if d in ("Residential", "Civic", "Commercial"):              # street trees on the frontage
        for s, (tx, ty) in enumerate([(cx - 1040, cy), (cx + 1040, cy), (cx, cy - 1040), (cx, cy + 1040)]):
            if hsh(reg["i0"] + s, reg["j0"] + s) > 0.55:  # H-1.5: preserve frontage negative space
                tree(f"Tree_st_{int(cx)}_{int(cy)}_{s}", tx, ty, 0.7); nt += 1
print("buildings:", nb, "trees:", nt, "cars:", nc, "regions:", len(regions))

# ---- district identity signs (C++ ASntDistrictSign; pure representation; one per district) ----
# A lit panel + UTextRenderComponent district name (FText from ST_CityHUD) + per-district accent,
# floated above each district's tallest buildings so the label reads at the play pitch. Spawned here
# so a regen reproduces them; the C++ actor resolves name+accent from the District prop (set_props
# fires PostEditChangeProperty -> RebuildSign). Mirrors tools/place_district_signs.py (non-regen runner).
def district_signs():
    acc = {}
    for rg in regions:
        a = acc.setdefault(rg["d"], [0.0, 0.0, 0]); a[0] += rg["cx"]; a[1] += rg["cy"]; a[2] += 1
    for d, (sx, sy, n) in acc.items():
        if n == 0: continue
        z = HR[d][1] * U + 500.0
        r = snt.ref(snt.spawn_class("/Script/sentinal.SntDistrictSign", name=f"DistrictSign_{DISTR[d]}",
                    location={"x": sx / n, "y": sy / n, "z": z}, rotation={"pitch": 0.0, "yaw": 0.0, "roll": 0.0}))
        snt.set_props(r, {"District": DISTR[d]})
        try: snt.set_folder(r, "City/Signs")
        except Exception: pass
        _throttle()
district_signs()
print("district signs placed")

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
                  {"Intensity": 15.0, "bUseTemperature": True, "Temperature": 4200.0,  # golden-dusk: warm low key (bare float, NO IntensityUnits); pairs with SkyAtmosphere
                   "LightSourceAngle": 0.6, "bAtmosphereSunLight": True,
                   "RelativeRotation": {"pitch": -26.0, "yaw": -128.0, "roll": 0.0}})  # low sun, long shadows
except Exception as e: print("sun:", str(e)[:100])
try: snt.set_props(BASE + "SkyLight_0.SkyLightComponent0",
                   {"Intensity": 2.0, "bRealTimeCapture": True, "SourceType": "SLS_CapturedScene",
                    # H-1.1b: neutralize the play-frame blue cast on shadow faces. The real-time
                    # SkyAtmosphere capture is blue; warm the captured ambient (warm LightColor) AND
                    # un-black the lower hemisphere with a warm fill so shadowed faces read warm-neutral
                    # instead of blue. Ambient color/intensity only -> perf-neutral (no new pass).
                    "bLowerHemisphereIsBlack": False,
                    "LowerHemisphereColor": {"r": 0.5, "g": 0.36, "b": 0.24, "a": 1.0},
                    "LightColor": {"r": 1.0, "g": 0.80, "b": 0.55, "a": 1.0}})
except Exception as e: print("sky:", str(e)[:100])
fog = next((snt.ref(a) for a in (snt.find(actor_type="/Script/Engine.ExponentialHeightFog") or [])), None)
if fog:
    try:
        comp = snt.get_props(fog, ["component"])
        fc = comp.get("component") if isinstance(comp, dict) else None
        if fc:
            snt.set_props(snt.ref(fc), {"FogDensity": 0.025, "FogHeightFalloff": 0.08, "StartDistance": 3000.0,
                                        "bEnableVolumetricFog": True,
                                        "FogInscatteringColor": {"r": 0.46, "g": 0.42, "b": 0.40, "a": 1.0}})  # de-void: warm haze dissolves the map edge
    except Exception as e: print("fog:", str(e)[:80])
ppv = next((snt.ref(a) for a in (snt.find() or []) if "PostProcessVolume" in snt.ref(a)), None)
if ppv:
    snt.set_props(ppv, {"Settings": {
        "bOverride_AutoExposureMethod": True, "AutoExposureMethod": "AEM_Histogram",
        "bOverride_AutoExposureBias": True, "AutoExposureBias": 0.0,
        # Exposure LOCKED (min==max). EV100 under ExtendDefaultLuminanceRange: HIGHER == DARKER
        # (mem:ue-mcp-lighting-pitfalls). de-toy: 0.45 keeps the frame readable WITHOUT blowing the
        # (now much dimmer) window emissive to white. Pairs with sun 12 + sky 2.3 + low bloom.
        "bOverride_AutoExposureMinBrightness": True, "AutoExposureMinBrightness": 0.33,
        "bOverride_AutoExposureMaxBrightness": True, "AutoExposureMaxBrightness": 0.33,
        "bOverride_AutoExposureSpeedUp": True, "AutoExposureSpeedUp": 100.0,
        "bOverride_AutoExposureSpeedDown": True, "AutoExposureSpeedDown": 100.0,
        "bOverride_BloomIntensity": True, "BloomIntensity": 0.14, "bOverride_BloomThreshold": True, "BloomThreshold": 0.4,  # de-toy: bloom was amplifying the glowing windows
        "bOverride_ColorSaturation": True, "ColorSaturation": {"x": 0.82, "y": 0.82, "z": 0.82, "w": 1.0},  # golden-dusk: restore midtone color now that the toy-glow/candy sources are tamed
        "bOverride_ColorContrast": True, "ColorContrast": {"x": 1.16, "y": 1.16, "z": 1.16, "w": 1.0},  # de-toy: more depth
        "bOverride_VignetteIntensity": True, "VignetteIntensity": 0.1,  # H-1.1: vignette cut 0.4->0.1 (DoD #2)
        "bOverride_AmbientOcclusionIntensity": True, "AmbientOcclusionIntensity": 0.95,
        "bOverride_AmbientOcclusionRadius": True, "AmbientOcclusionRadius": 90.0}})  # warmth now comes from the golden-dusk SkyAtmosphere, not a WB override

# de-void: a dark context plain extends far beyond the wall; the volumetric fog swallows its edge so
# the city sits IN a besieged plain instead of floating on a white tabletop. NoCollision + no-nav.
try:
    try: snt.mi_create("MI_Snt_Context", (0.065, 0.058, 0.05, 1.0), roughness=0.98)
    except Exception: pass
    _cp = snt.spawn_asset(PLANE, name="ContextGround", location={"x": 0, "y": 0, "z": -60},
                          scale={"x": 2400, "y": 2400, "z": 1})
    snt.set_material(_cp, mat("Context"))
    _context_component = snt.ref(_cp) + ".StaticMeshComponent0"
    snt.set_props(_context_component, {"bCanEverAffectNavigation": False})
    remote_component_tools.set_no_collision(_context_component)
    try: snt.set_folder(_cp, "City/Context")
    except Exception: pass
except Exception as e:
    print("context plain:", str(e)[:100])

# camera framing scales with the city's wall extent
OV = Wt * 1.9
views = [
    ("overview", {"x": -OV, "y": -OV, "z": OV * 0.82}, {"pitch": -36.0, "yaw": 45.0, "roll": 0.0}),
    ("mid", {"x": -OV * 0.58, "y": -OV * 0.58, "z": OV * 0.40}, {"pitch": -28.0, "yaw": 45.0, "roll": 0.0}),
    ("street", {"x": -1500, "y": -9000, "z": 1400}, {"pitch": -7.0, "yaw": 36.0, "roll": 0.0}),
]
print("shots:", snt.multishot("city", views))
print("DONE")
