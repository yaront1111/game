"""Place one ASntDistrictSign per district at its centroid on the LIVE LVL_City.

NON-REGEN + idempotent: safe to run against the already-loaded city without the
full build_city.py clean-slate (which crashes this heavy scene). Mirrors
build_city.py's grid + district() so the centroids match. The C++ ASntDistrictSign
resolves its own name (ST_CityHUD) + accent from the District prop; set_props fires
PostEditChangeProperty -> RebuildSign. Run: python tools/place_district_signs.py
"""
import snt

STEP = 3000
N = 10
U = 100.0
centers = [(-(N - 1) / 2 + k) * STEP for k in range(N)]
half = (N - 1) / 2
CORE = max(1.0, round((N - 1) * 0.18))

# district code -> ESntDistrict enumerator name (matches build_city.py DISTR)
DISTR = {"Down": "Downtown", "Civic": "Civic", "Commercial": "Commercial",
         "Residential": "Residential", "Industrial": "Industrial", "Slum": "Slum"}
# tallest building (greybox units) per district -> float the label just above it
HR_MAX = {"Down": 34, "Commercial": 18, "Civic": 10, "Residential": 7, "Industrial": 11, "Slum": 6}


def district(i, j):
    if abs(i - half) <= CORE and abs(j - half) <= CORE:
        return "Down"
    if i >= N - 2 and j <= 1:
        return "Slum"
    if i < half and j >= half:
        return "Civic"
    if i >= half and j >= half:
        return "Commercial"
    if i < half and j < half:
        return "Residential"
    return "Industrial"


# centroid (x, y) per district = mean of its cell centers
acc = {}
for i in range(N):
    for j in range(N):
        d = district(i, j)
        a = acc.setdefault(d, [0.0, 0.0, 0])
        a[0] += centers[i]
        a[1] += centers[j]
        a[2] += 1

# idempotent: drop any prior signs first
for old in (snt.find(name="DistrictSign_") or []):
    try:
        snt.remove(old)
    except Exception:
        pass

placed = 0
for d, (sx, sy, n) in acc.items():
    if n == 0:
        continue
    cx, cy = sx / n, sy / n
    z = HR_MAX[d] * U + 500.0   # float the label just above the district's tallest buildings
    nm = f"DistrictSign_{DISTR[d]}"
    a = snt.spawn_class("/Script/sentinal.SntDistrictSign", name=nm,
                        location={"x": cx, "y": cy, "z": z},
                        rotation={"pitch": 0.0, "yaw": 0.0, "roll": 0.0})
    r = snt.ref(a)
    snt.set_props(r, {"District": DISTR[d]})   # fires PostEditChangeProperty -> RebuildSign
    try:
        snt.set_folder(r, "City/Signs")
    except Exception:
        pass
    print(f"placed {nm} at ({cx:.0f}, {cy:.0f}, {z:.0f})")
    placed += 1

print("district signs placed:", placed)
