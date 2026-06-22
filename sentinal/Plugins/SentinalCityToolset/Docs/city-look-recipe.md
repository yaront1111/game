# Sentinal city look — recipe (agent skill knowledge)

The art-directed target and the concrete, repeatable steps the toolset automates. This is the
single source of truth `apply_city_look_preset` and the agent skill follow.

> **North star:** a pristine *tabletop metropolis at golden hour* — a compact, dense retro-future
> downtown that reads instantly as a real city from a tilted strategy view, lit like a museum
> diorama. Warm low sun, long crisp shadows down a legible grid, four color-coded districts,
> softly emissive windows, a thin haze + gentle bloom for the tilt-shift "miniature" feel.
> Optimistic, corporate, inhabited — never a grey blockout under flat daylight.

## Order of operations (highest impact first)

Nothing else matters until **1** and **2** are right — fix the camera/GameMode and the lighting,
then materials, then density.

### 1. GameMode & camera (blocking)
- **Cause of the current bad look:** `GlobalDefaultGameMode = /Game/TopDown/Blueprints/BP_TopDownGameMode`, so the TopDown **mannequin** spawns and the city camera is never possessed.
- Create `BP_SntCityGameMode` (parent `AStrategyGameMode`/`BP_StrategyGameMode`): `DefaultPawnClass = BP_SntCityCameraPawn`, `PlayerControllerClass = BP_SntCityPlayerController`, no default character.
- Point **both** `GlobalDefaultGameMode` (DefaultEngine.ini) **and** `LVL_City` World Settings → GameMode Override at it.
- **Camera = perspective, not ortho** (ortho reads flat/diagrammatic): FOV **34°** (long lens = diorama), pitch **−35°**, yaw **45°** (classic iso 3/4). Frame the city to fill ~70% of the view at strategic zoom; map zoom to boom distance ~**3500 → 1200**.

### 2. Lighting & atmosphere (≈80% of the look) — the 6-actor outdoor rig
- **Directional Light (Sun):** Intensity ~**8**, Use Temperature **5200 K**, warm tint; **Atmosphere Sun Light = true**; pitch **−25°** (low golden hour), yaw ~**−130°** (diagonal shadows); soft source angle **0.3–0.5**; rely on Virtual Shadow Maps.
- **Sky Atmosphere:** keep; slightly warm horizon glow near the sun.
- **Sky Light:** Real-Time Capture **on**, Intensity **1.0** (cool ambient fill, drives Lumen GI); recapture after fog.
- **Exponential Height Fog:** Density **0.012–0.02**, Height Falloff **0.2**, Start Distance ~**2000**, cool blue-grey inscatter, **Volumetric Fog on** — this haze is the key tilt-shift "miniature" separator between near and far towers.
- **Volumetric Cloud:** optional thin layer; skippable for Phase 1.
- Keep a single hero **golden-hour day** for now (day/night later).

### 3. Post-process — one cinematic Post Process Volume (there is none today)
- Add **one** PPV, **Unbound (Infinite Extent)**, Priority 0.
- **Exposure:** Manual / lock Min=Max EV100 = **9.0** (stop the brightness pulsing).
- **Bloom:** Intensity **0.5–0.7**, Threshold **−1** (emissive windows glow).
- **Ambient Occlusion:** Intensity **0.5**, Radius **60–80** (grounds buildings into streets).
- **Color grading:** Saturation **~0.95**, Contrast **1.05–1.10**, white balance temp **~6200**, cool shadows / warm highlights; filmic tone curve with slightly milky blacks.
- **Vignette:** **0.3–0.4** (frames the diorama).

### 4. Materials — get off flat blue / prototype grid
- Replace flat `M_FlatCol` blue + busy `MI_PrototypeGrid_*` on the CityKit blocks with a clean **facade material**: subtle PBR base + an **emissive window-grid** pattern + a per-district color parameter (drive via Material Instance / parameter collection). Use Substrate (already on).
- Distinct, brighter **road/plaza** material (crosswalks/markings) so streets read.
- Crisp **rooftop trim** / cap color for silhouette clarity from above.

### 5. Massing, density & districts
- Build an actual **street grid** with real blocks/avenues/plazas and **almost no empty ground** — the eye must read "blocks and avenues", not "objects on a plane".
- **Vary heights** (low/mid/high CityKit blocks) for a readable skyline.
- Four color-identified districts: **Civic = blue**, **Market = amber**, **Industrial = green**, **Residential = violet** (accent color + emissive tint per district).
- Add cheap density/props (later: PCG scatter — `PCGToolset`) and negative space (parks/plazas).

## Assess–iterate loop (max 3 cycles)
After each change: `screenshot` the active viewport → assess against the north star
(Is it lit? Dense? Color-coded? Does it read as a city from the tilt?) → adjust the smallest
high-impact lever (usually lighting/post) → repeat. Stop when it reads as a believable
miniature city, not a blockout.
