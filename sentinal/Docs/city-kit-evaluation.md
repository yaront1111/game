# City-kit licensing and technical evaluation

**Task:** P1.5-H-1.6  
**Checked:** 2026-07-25  
**Repository:** [`yaront1111/game`](https://github.com/yaront1111/game), public  
**Decision:** use the free **Quaternius Downtown City MegaKit Standard** archive as the
primary source, subject to the disposable UE 5.8 bakeoff below.

This record covers raw-source redistribution, not just permission to ship cooked game
content. Product screenshots, logos, and marketing copy are not included. This is an
engineering license audit, not legal advice.

## Non-negotiable gate

The selected raw files must be lawful to publish in this public Git/LFS repository.
[CC0 1.0 Universal](https://creativecommons.org/publicdomain/zero/1.0/) permits copying,
modification, distribution, and commercial use without permission. It does not waive
trademark, patent, privacy, or publicity rights, gives no warranty, and does not imply
endorsement.

An ordinary [Fab Standard License](https://www.fab.com/eula?lang=en) is not eligible:
it permits sharing source assets with project collaborators through a **private**
repository, but forbids standalone free redistribution. Git LFS changes storage, not
access control. No Fab asset is selected or downloaded.

## Scoring method

Scores are 0-5 for each criterion: public-repo license, useful scope, art-direction fit,
modularity, UE 5.8 path, performance risk, and reproducible acquisition. A mandatory
license or content-only failure rejects a candidate regardless of score.

| Candidate | Cost on access date | License / public raw redistribution | Content and UE path | Fit / main risk | Score | Decision |
|---|---:|---|---|---|---:|---|
| [Quaternius Downtown City MegaKit](https://quaternius.com/packs/downtowncitymegakit.html), **Standard** | **$0 USD**, name-your-own-price; 223 MB displayed | CC0; product page, [FAQ](https://quaternius.com/faq.html), itch listing, and embedded license agree. **Pass.** | 153 verified unique exports in Unreal FBX, Unity FBX, and glTF; buildings, modular facades/roofs, 3 m sidewalks, 6/12 m streets, markings, and five props. Raw content only; no plugin. Source project is not used. | Best coherent masonry/downtown match. Standard lacks lamps/benches/trees and custom Source shaders/collision. Prebuilt buildings have many material sections; final Unreal pivots remain a bakeoff gate. | **32/35** | **Primary**, bakeoff required |
| [Kenney City Kit (Roads)](https://kenney.nl/assets/city-kit-roads) + [Retro Urban](https://kenney.nl/assets/retro-urban-kit) + [Commercial](https://kenney.nl/assets/city-kit-commercial) + [Industrial](https://kenney.nl/assets/city-kit-industrial) | **$0 USD** as four individual downloads; optional donation | Each page/archive is CC0; [Kenney support](https://kenney.nl/support) confirms commercial use and no attribution requirement. **Pass.** Do not use the Kenney logo. | Generic FBX/GLB/OBJ, small atlases, no code/plugin, and no UE-native collision/LOD/Nanite setup. Modular tile families are present, but grid/pivots need import proof. Kenney [recommends GLB for Unreal](https://kenney.nl/knowledge-base/game-assets-3d/importing-3d-models-into-game-engines). | Very light and broad coverage, but four packs form a less coherent, more toy-like visual set. Exact UE 5.8 behavior still needs import proof. | **29/35** | Public-safe alternative |
| [Poly Haven](https://polyhaven.com/) selected facades, asphalt/pavers, and props | **$0 USD** public library | [All asset files are CC0](https://polyhaven.com/license), and redistribution is expressly allowed. Site text, logos, and example renders are not asset files. **Pass.** | FBX/glTF/USD/Blend and real-scale PBR maps at 1K-8K. Per-asset pivots/LODs vary. Direct pinned downloads work without a plugin; the optional UE browser is unnecessary and not allowed here. | Excellent material quality but photoreal, multi-author, and not one city kit. Example facades are 118K-175K tris with large multi-map downloads. | **24/35** | Supplementary reference only |
| Ordinary Fab environment packs | Varies | Fab Standard, absent a separate redistributable license. **Fail for public raw source.** | Often UE-native, but legal gate fails before technical evaluation. | A private asset strategy or publisher permission would be required. | Rejected | Do not acquire |
| Existing `/Game/ModularBuildingSet` | Already tracked; 765,447,262 bytes | Provenance/license unresolved. **Not established as public-safe.** | 317 UE binary assets; five hard references remain in `ASntModularBuilding`. | Binary dependency and legal uncertainty. Deleting it is outside this task and would break references. | Frozen | No new dependency |

### Score detail

| Candidate | License | Scope | Art | Modular | UE path | Perf | Repro | Total |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Quaternius Standard | 5 | 4 | 5 | 5 | 4 | 4 | 5 | **32** |
| Kenney four-pack set | 5 | 5 | 3 | 4 | 4 | 5 | 3 | **29** |
| Poly Haven selection | 5 | 3 | 3 | 4 | 4 | 2 | 3 | **24** |

Kenney loses reproducibility points because one visual result requires four independently
versioned archives. Poly Haven loses scope/performance points because it is a library of
independent high-detail assets, not a bounded city/road kit.

## Selected archive record

Official sources:

- [Quaternius product page](https://quaternius.com/packs/downtowncitymegakit.html)
- [Quaternius itch listing](https://quaternius.itch.io/downtown-city-megakit)
- [Official free-download flow](https://quaternius.itch.io/downtown-city-megakit/purchase)
- [Quaternius licensing FAQ](https://quaternius.com/faq.html)

| Field | Verified value |
|---|---|
| Product release | May 2026 |
| Standard upload timestamp | 2026-05-20 19:50 UTC |
| Archive | `Downtown City MegaKit[Standard].zip` |
| Downloaded bytes | `234,753,092` |
| SHA-256 | `5B1A945576D54CDBB4CCC9C3D52711E6D530DA74C74C586407ECC28B165335DA` |
| ZIP validation | 697 entries; 254,214,161 uncompressed bytes; CRC clean; no absolute/traversal paths, executable/script files, or encryption |
| Embedded license | `License_Standard.txt`: CC0 1.0 Universal / Public Domain Dedication |
| Cost | Standard `$0 USD`; no account, payment, or checkout |
| Unused paid tier | `Downtown City MegaKit[Source].zip`, 918 MB, **$14.99 USD minimum before tax** |

The paid Source tier was **not purchased**. It is not materially required for this task:
the selected Standard archive contains the building, road, curb/crosswalk, bollard, planter,
manhole, drain, and AC categories needed for a restrained uplift. Buying Source would require
a new human decision stating the live total including tax.

The product page advertises 315 models and Standard as 60-70% of the pack. The current
Standard ZIP has 153 unique names, duplicated into Unreal FBX, Unity FBX, and glTF families.
It also contradicts the page's generic OBJ claim: no OBJ or Blend file is present. This
record uses verified archive bytes rather than inferring edition contents from marketing.

### Static technical audit before UE import

- 153 Unreal-oriented FBX files total 6,023,804 bytes; 46 shared texture/HDR files total
  148,590,316 bytes. Most PBR maps are 2048x2048, with smaller interior maps.
- The raw archive has no code, Blueprint, plugin, project file, `UCX_` collision mesh, or
  authored glTF LOD extension. Standard therefore needs project-owned materials and explicit
  collision/nav policy.
- Sampled Unreal FBXs are binary FBX 7400. UE 5.8's
  [FBX pipeline targets FBX 2020.2](https://dev.epicgames.com/documentation/en-us/unreal-engine/fbx-static-mesh-pipeline-in-unreal-engine),
  so compatibility, normals, scale, and pivot behavior are measured rather than assumed.
- None of the candidates certifies Substrate/Lumen/Nanite behavior. They are content-only
  static-mesh inputs: project-owned Substrate-compatible wrappers are mandatory, Nanite is
  optional only after profiling, and no vendor runtime plugin is accepted.
- Representative glTF geometry:

| Asset | Approx. triangles | Material primitives | Source bounds |
|---|---:|---:|---|
| `Building_Small_1` | 18,344 | 13 | about 12.4 x 17.0 x 12.4 m |
| `Building_Medium_2_001` | 25,612 | 12 | about 15.1 x 25.0 x 13.1 m |
| `Building_Large_2` | 45,122 | 12 | about 20.3 x 28.0 x 16.3 m |
| `Street_2Lane` | 220 | 3 | about 6 x 0.15 x 12 m |
| `Street_4WayIntersection` | 892 | 3 | about 24.7 x 0.15 x 24.7 m |
| `Sidewalk_Straight_3m` | 60 | 1 | about 3 x 0.15 x 3 m |
| `Decal_Crosswalk` | 2 | 1 | about 4.5 x 5.4 m |
| `Prop_Bollard` | 190 | 1 | about 0.22 x 0.89 x 0.23 m |

The three prebuilt buildings are useful bakeoff references, not the default repeated runtime
unit: their section counts would multiply draw calls. Integration should prefer curated
facade/roof pieces in the existing bounded HISM seams and one streetscape HISM actor.

## Alternative archive evidence

All four Kenney ZIPs were freshly downloaded from the official product endpoints on the
access date. CRC/path checks passed and every archive includes `License.txt`.

| Pack/version and exact archive | Archive bytes | SHA-256 | Verified contents |
|---|---:|---|---|
| Roads 2.0 (2025-03-13), `kenney_city-kit-roads.zip` | 1,716,227 | `2C1644A293A85D98837EF788B0CBC4B9D53DFFB1280FBE9A4F927B644AABA4B0` | 72 each FBX/GLB/OBJ; roads, intersections, bridge and props |
| Retro Urban 2.0 (2025-01-29), `kenney_retro-urban-kit.zip` | 2,161,463 | `19201CBCB0D90080DFC33B54F5B4BE2089DE927C2A23274180798E7166D6B6CA` | 124 each FBX/GLB/OBJ; modular urban pieces and props |
| Commercial 2.1 (2025-07-21), `kenney_city-kit-commercial_2.1.zip` | 4,096,974 | `F8B09B081C2BB88BCC126E2DEC1CB40FD0DAD7E7E591B6C26AAEFE96FB35276B` | 41 each FBX/GLB/OBJ; buildings and small props |
| Industrial 1.0 (2025-06-25), `kenney_city-kit-industrial_1.0.zip` | 3,805,564 | `99A09FF148056678C0C3B7977AD9DBCE55D2F243E06FBFC7C28642ACCEF4DD9E` | 25 each FBX/GLB/OBJ; buildings, chimneys and tank |

Displayed "Files" counts on some Kenney pages differ from archive model counts. Archive
manifests above are authoritative for this evaluation. The optional All-in-1 bundle is
currently $19.95 USD and is neither required nor acquired.

Poly Haven is suitable only for a future tightly pinned supplement such as
[`asphalt_01`](https://polyhaven.com/a/asphalt_01),
[`square_concrete_pavers`](https://polyhaven.com/a/square_concrete_pavers), or one hero
[`street_lamp_01`](https://polyhaven.com/a/street_lamp_01). Its
[`modular_urban_apartments_facade`](https://polyhaven.com/a/modular_urban_apartments_facade)
is 118K triangles and displays a 663.38 MB 4K selection, illustrating the mismatch with
whole-city repeated geometry. No Poly Haven asset or plugin is selected for H-1.6.

## Disposable UE 5.8 bakeoff result

The selected Quaternius archive **passed** its disposable, repository-external bakeoff on
2026-07-27. Nothing from the temporary project or download was copied into this repository.
The archive was re-hashed before import, all 697 ZIP paths were checked for traversal and
absolute paths, no executable entry was present, and the embedded CC0 text was found at
`License_Standard.txt` (SHA-256
`AFAC5819301671301C41E90402D26E4ADE5E459AD58FDF77F142147410862F1F`).

The dependency-closed bakeoff subset contains 48 files (15 meshes and 26 textures plus
normal-map overrides and import metadata), totals 106,267,501 bytes, and has manifest
SHA-256 `74991729B715D7D43FAF4106A068A6E0B4706BD3C59E57AFA9BD6C2045EA65D5`.

| Gate | Fresh UE 5.8 evidence | Result |
|---|---|---|
| Content-only import | UE `5.8.0-55116800`, 15 static meshes and 26 textures; no code, plugin, engine, or project-setting dependency | Pass |
| Bounded geometry/material cost | 47,347 total LOD0 triangles and 52 material sections in the representative subset; textures are at most 2048 px | Pass, with prebuilt buildings limited to references |
| Rendering path | Lumen GI `1`, Lumen reflections `1`, Substrate `1`; four project-owned material instances resolve to one project-owned PBR parent | Pass |
| Scale and modularity | MCP measured `Building_Small_1` at about 12.46 x 14.54 x 17.03 m, `Street_4WayIntersection` at about 24.67 x 24.67 m, and `Prop_Bollard` at about 0.22 x 0.23 x 0.89 m | Pass |
| LOD / Nanite risk | Representative meshes have one imported LOD and Nanite disabled | Accept for a curated subset; generate/profile LODs during integration |
| Collision / navigation | All 15 disposable placement components were re-verified as `NoCollision` and non-nav-affecting; zero collision hazards | Pass for decorative wrappers |
| Material correctness | Raw FBX materials were not retained. The wrapper's ORM sampler initially exposed a Masks-vs-Linear-Color compile error; the reproducible bakeoff script now imports ORM textures as Masks and the final log has no material compile error | Pass after explicit wrapper fix |
| Orthographic read | An actual orthographic `CameraActor` was MCP-inspected as `ProjectionMode=Orthographic`, `OrthoWidth=10500`, 16:9; the 1920x1080 automated camera capture shows both building references, marked intersections, curbs/crosswalks, and bounded props | Pass |

The final headless inspection logged `BAKEOFF_REVERIFY_OK` with zero reported problems and
produced report SHA-256
`23B23C7BA52ED8DF65C4F3CB9109483ECC7303B722364A4C7A1A51FE7C176B21`.
MCP also opened `Building_Small_1`, inspected its 13 material slots, confirmed the road and
bollard mesh bounds/triangles/LOD/Nanite state, and resolved the red-brick instance's
BaseColor, Normal, and ORM texture assignments. The final orthographic capture SHA-256 is
`56E028CA36E21AC59CD989C60DA27BFDED3429988F1A1F270D9CFECD6B2AF0A8`;
the material-editor image after recompilation is
`EE074BC28E6926E19939D0F8869D85EFCC2E21318233D60B914DA65BD4B9E023`.
These generated reports and images remain disposable verification evidence, not shipped
content.

The Quaternius Standard pack therefore remains the selected primary source. The bakeoff
also fixes the integration policy: import a minimum subset, build project-owned materials,
keep decorative pieces collision-free/non-nav, and do not repeat the high-section prebuilt
buildings across the city.

## Integration gates

The selected archive passed the disposable gates:

1. UE 5.8 imports a dependency-closed subset without code/plugin/engine changes.
2. Scale, pivot, orientation, UVs, material slots, normals/tangents, and vertex colors are
   usable from the real orthographic game camera.
3. Wrapper materials render under Substrate/Lumen; no vendor runtime shader is required.
4. Canonical building/road bodies keep collision; decorative modules are NoCollision and
   `bCanEverAffectNavigation=false`.
5. Curated actor/component/material/texture cost stays bounded.

Only after H-1.5 is DONE may integration start from its accepted commit in an isolated
worktree and dedicated editor. Import is additive under
`/Game/ThirdParty/Quaternius/DowntownCityMegaKit`; project wrappers live under
`/Game/Sentinal/CityKit/Uplift`. The archive, temporary project, download token, Saved,
DerivedDataCache, Intermediate, and machine paths must never enter the repository.

## Re-running this audit

1. Re-open every official product/license URL above and record the access date.
2. Record the displayed edition, archive name, cost/currency, and paid-tier threshold.
3. Download through the creator's official endpoint into a temporary directory.
4. Validate ZIP paths, extensions, CRC, expanded size, then compute SHA-256.
5. Compare the archive manifest with this document; treat website/archive discrepancies as
   discrepancies, not assumptions.
6. Re-run the UE bakeoff and performance gates before changing the selected source.
