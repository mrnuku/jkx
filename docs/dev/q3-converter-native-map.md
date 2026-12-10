# Native Raven collision and diagnostic scene export

This component extends [native model export](q3-converter-native-export.md) with
native Q4 compiler-input files. It is an incremental part of JKX-R06 in
[the roadmap](roadmap.md); material conversion, native portals and campaign entity
conversion remain separate open gates.

```
q3Convert collision <OS BSP path> <model index> <output stem>
q3Convert scene <OS BSP path> <model index> <output stem>
```

Both operations write `maps/q3convert/<stem>.map` and
`materials/q3convert/<stem>.mtr` under the active mod's writable profile. Scene
export also writes `models/q3convert/<stem>.lwo` and references it from a native
zero-origin `func_static`. Existing outputs or pending files cause rejection.
The output set is synchronized and closed before promotion. A reported failure
removes only files created by that operation, including any already promoted
members. This rollback is not a crash-atomic transaction across multiple files;
an interrupted process can leave pending/partial sets, which subsequent runs
reject rather than overwriting.
After promotion, the command registers the generated material folder through
the native declaration manager so a following compiler command can resolve the
new helpers without relying on declarations discovered before export.

## Geometry and collision semantics

Each brush is decoded through the existing bounded native geometry component.
All source sides, including duplicate and compiler bevel planes, reach the
native map compiler. Plane equations change from Raven's `normal dot point =
distance` to native `normal dot point + d = 0`; coordinates are not translated.
The native compiler decides whether a brush is geometrically valid. Brush-side
texture matrices are neutral because these are invisible collision/structural
proxies, not a reconstruction of source brush texture projection. Visible UVs
and vertex attributes belong to the separately exported render mesh.

Opaque solid proxies use an explicit opaque, shadowless helper. Non-opaque
solids keep default solid collision with translucent coverage and no shadows.
Filtered player/actor/shot/bot clips use explicit non-solid helper combinations.
None of those filtered/non-opaque helpers gets `forceOpaque`. No helper contains
a visible stage; the render mesh supplies actual visible/shadow geometry.

Stable source brush numbers are written as comments. Source portal volumes and
non-collision brushes are counted and annotated without generating blocking
proxies. They are not silently converted into opaque solids. Source portal
reconstruction, trigger/hazard/liquid behavior, source detail semantics and
surface/patch collision are not implemented by this brush-only stage. Do not use
the diagnostic scene operation as a qualified replacement for the prior native
visibility conversion. Source entities, starts, movers and gameplay are not yet
exported or activated.
The subsequent [entity-record stage](q3-converter-native-entities.md) adds native
player-start markers and complete source provenance. Campaign behavior remains
deferred; the brush-only compilation evidence below describes this earlier stage.

Processing retains one hull at a time, charges shared reference work and reserves
4 KiB for map-writing state in addition to the decoder's accounting. Output is
bounded to 512 MiB by default. Cancellation is checked while decoding and writing
sides; limits, failed writes and invalid names produce explicit failures.

## Evidence and limitations

Native fixtures cover positive/negative plane orientation, opaque/non-opaque and
filtered material assignments, source portal/non-collision accounting, model
origin, deterministic output, unchanged input, unsafe namespaces, short writes,
cancellation and memory/work/output limits. They compile the production writer
and native idList. Standalone tests mock filesystem and formatting services;
the engine build uses actual `idFile` and `idStr`.

Windows Clang 22.1.3 Release builds pass for client, dedicated server, GL renderer,
both canonical SDK DLLs and the independent JKX DLL. Fresh selected-command clangd
diagnostics and the expanded native test target pass. The full engine build also
caught the project's prohibition of raw `snprintf`; production now uses `idStr`.

A hidden engine session exported a synthetic Raven six-wall closed room plus a
quad render model with `fs_game jkx` and the quiet test CFG. The model loaded with
four vertices and two triangles. The test harness appended its known
`info_player_start` at `(0,0,48)` solely to exercise native compiler flood sealing;
this is not evidence of source entity conversion.
The same export process printed the new opaque helper through the native
material declaration path, confirming discovery of the newly generated file.

Native `dmap shadowOpt 1` accepted six world brushes and 24 unique planes. It
flooded four leaves, filled 40 outside leaves, retained four inside leaves and
produced one render area with no leak. Collision compilation reported one model,
six brushes and 12 polygons. No lights were added, so zero precomputed shadow
triangles is expected and does not qualify shadow rendering. AAS warned that no
navigation entities were present; native declaration-precache warnings were also
recorded. No gameplay, navigation or clean-warning qualification is claimed.

Dmap writes `.proc`/AAS products under its native `fs_cdpath` tool root, whereas
collision `.cm` and converter outputs are under `fs_savepath`; the first harness
check incorrectly expected all products in the latter location. Inspection of
the actual output and flood log established the compiler result. The fixed
baseline runtime and converter-export profile were reused, with no edits to the
preserved playable runtime, saves or retail files. Logs, fixture and outputs
remain ignored. Native Linux/macOS execution and retail-map compilation remain
unqualified.

## Textured world brushes in Kejim

Campaign scenes with `jk2-runners` default to `brush-world`. The converter uses the RBSP brush sides and original patch control points for the world and for inline models on gameplay entities.
For a linked planar draw surface the exporter solves the two affine texture-coordinate rows in Q4's brush basis.
Q3 rounds draw vertices to an eighth of a unit. For a brush plane with normal n the converter accepts a
point-to-plane residual up to (abs(nx) + abs(ny) + abs(nz)) / 16 + 0.0005 units. The final term allows
for floating-point roundoff. All source vertices must also fit the texture projection within 0.001 repeats.
Q4 compiles the rendered side with the converted material. Brush-world scenes write the residual geometry under
`reports/` and omit the world LWO entity from the playable map. Placed models use their existing path.

Doors, movers, breakables and statics retain their spawnargs and own their brush and patch primitives.
Their model key names the owning entity so dmap generates a named inline model. Placed MD3 assets still
use converted LWO files. On Kejim Post, 244 visible submodels contain 433 brushes and 73 patches. The
collision-only radar mover owns another four brushes. Its visible dish remains a separate model.
The 34 former external collision keys comprise 32 breakables, the start-open door and the radar mover.
Two glass hulls now compile as solid without the opaque contents bit, consistent with the retail glass flags.
The legacy world modes remain available explicitly for comparison.

Non-solid player and NPC clip brushes on movers retain their collision filter.
Kejim Post's main lift (entity 384, inline model `*152`) has four
`textures/kejim/grate02` patches inside brush 6341, an authored
`textures/system/clip` hull. Emitting that hull as opaque caulk causes dmap
to discard all four panels even though the editable map contains them.

A minimal geometry export is
`jkxQ3Convert scene <retail BSP> 0 <fresh stem> <retail GameData/base> brush-world`.

Kejim Post F8 #127 looks from (1396.5, -981.9, -472.6), pitch -14.2, yaw 63.9. The original compiled world missed
the retail `wallpanel11` at 245.70 units. Texturing the planes alone still missed. The diagnostic dmap tree attributed
opacity in front of the panel to BSP brush 2245. With the RBSP collision compiler's `noshader` bevels omitted,
the authored wall on brush 2230 survives at the retail distance. In Raven's released `kejim_post.map`, editor brushes
4174 (wall) and 4159 (adjacent fixture) each have six planes matching the native conversion.

Kejim Base #124 regained the console fascia, sloped controls and three green displays under the blue monitors.
The southern tube at (960, -1584, -8) reproduces the #125 opening. From (992, -1680, 35) along +Y, the old PROC
first intersects geometry at 120 units. The retail and candidate wall are at 72. From (992, -1580, 35) along -Y,
the distances are 148 and 28 respectively. These are two-sided triangle intersection distances.
The red strip and illuminated bench in #126 can be reproduced in multiple identical prison cells. The cell
back and side walls tested at (-960, -180, -85) match retail in both conversions. Its exact cell is unresolved.

With the eighth-grid check the `shadowOpt 1` trial compiles 12,127 textured brush sides and 963 textured patches
on Post, and 12,871 sides and 649 patches on Base. Compared with the fixed 0.05-unit check, 614 Post and 469
Base draw surfaces moved out of the world LWOs. The remaining surfaces were traced to their retail IDs:

| Residual draw surfaces | Post | Base |
| --- | ---: | ---: |
| Linked planar surface exceeds the UV fitting tolerance | 41 | 26 |
| Non-collision brush skipped | 1 | 29 |
| Planar draw surface without a linked world brush side | 0 | 223 |
| Degenerate triangles in the texture fit | 0 | 7 |
| Baked model surfaces | 9 | 2 |

The remaining LWOs contain 765 triangles on Post and 872 on Base. A material-and-position centroid
comparison against the ordinary compiled world regained 222 retail planar triangle samples on Post and
512 on Base. Another 32 and 11 respectively ceased matching. Compared specifically with the preceding
brush trial, Post gained 14 samples and lost one; Base gained one. Resolve outstanding coverage
differences before changing the default. These counts measure samples, not complete missing brush faces.
The trial used the existing campaign entities with grid lighting disabled for inspection.

### Q3 texture projection and T-junctions

The brush-world trial now retries failed texture fits in the two world axes
used for classic Q3 brush texturing. It restricts that affine projection to the
linked brush plane for the emitted brushDef3 matrix. For subdivided windings it
checks the indexed perimeter, interpolated edge coordinates and, when present,
the triangle fan's averaged center. Both texture channels must reproduce every
source vertex under the applicable compiler rule within 0.001 UV units.

| Kejim map | UV rejects recovered | Remaining mesh surfaces | Remaining mesh triangles |
| --- | ---: | ---: | ---: |
| Post | 41 of 41 | 10 | 596 |
| Base | 26 of 26 | 261 | 741 |

Post retains nine baked model surfaces and one skipped non-collision brush
surface. Base retains 223 planar surfaces without a world brush-side link, 29
on skipped non-collision brushes, seven with degenerate draw triangles, and two
baked model surfaces. All 41 recovered Post matrices were checked against the
released source map compiled with SoF2Map and T-junction insertion disabled.
The maximum difference at the original corners, accounting for the displacement
from the snapped coordinates back to the brush plane, was 0.000276 UV units.
Base was checked against the retail BSP; it lacks the independent source-map check.

Both trials compiled with native dmap. Relative to the preceding rounded-plane
trial, two additional material-matched retail triangle centroids are covered on
Post. Base coverage is identical and neither map lost a previously matched
sample. The ordinary campaign maps still use the existing conversion.

### Split brush faces

A Raven brush side can retain a link to just one of its draw surfaces. In
brush-world exports the native converter indexes unlinked planar fragments by
shader. It nominates a fragment only when one emitted side has the matching
orientation and UV projection and its convex brush contains every vertex.
The residual LWO records candidate polygon ranges in an optional Q3SG chunk
and keeps the triangles available to standalone scene exports.

The campaign helper compiles a temporary map without inline model geometry,
then subtracts the matching compiled world triangles from each candidate's
triangle footprint. Removal requires complete coverage with the original
material, facing and texture coordinates. Repeating textures permit the common
integer offset that dmap removes when grouping brush sides. Other supported
materials require the original UVs. A failed coverage check keeps the entire
fragment. The helper compiles the final map with its normal entities and model
settings and removes the temporary proof map.

On Kejim Base, 223 unlinked planar fragments had a same-material geometric
candidate. Of those, 96 belonged to skipped coolant brushes. Of the 127 with
an emitted parent, 104 passed the native sibling checks and 35 passed the
whole-triangle dmap check. Removing those 35 eliminates 87 duplicate triangles.
The residual drops from 261 surfaces / 741 triangles to 226 / 654. Surface
4004 now uses brush 1512 alongside linked surface 13552. Two 0.25-unit floor
strips (9067 and 9091) lost edge coverage in an unchecked trial and remain in
the residual. Across all 223 fragments, the final compile retained all 1,641
previously matched material/UV samples out of 2,076 sampled locations. Kejim
Post had no unlinked planar candidates and retains 10 surfaces / 596 triangles.

### Nonblocking brush faces and empty planar records

Brush-world export now writes linked convex visible faces on nonblocking source
brushes as native brush entities with collision disabled. The converter clips
each visible plane to its compiled polygon before assigning the retail texture
projection. This matters on the coolant brushes, where different draw records
share a plane. The converter also omits a planar record if every indexed
triangle has exactly zero area.

On Kejim Post the blue security-code panel (surface 12588, brush 5896) compiled
to two triangles with matching coverage in both directions. Kejim Base recovered
29 linked coolant surfaces across 16 brushes. All 69 source triangles passed
the compiled material, facing, UV and coverage check. In the reverse check,
three of the 62 compiled coolant triangles on brush 1090 extended outside the
matched retail polygons by a combined 0.352 square map units. Seven other Base
records contained only zero-area triangles (27 total).

The residual world model now contains 9 surfaces / 594 triangles on Post, all
cargo model geometry, and 190 / 558 on Base. Base retains 188 unlinked planar
surfaces and two model surfaces. Both maps compiled and loaded in the staged
trial runtime. All 12 AAS payloads matched their preceding trials after excluding
the map checksum. The Base world collision-model block also matched byte for byte.
The Post code panel is visible in game. The Base coolant capture primarily shows
the grate above the coolant, so the coolant coverage result comes from the PROC.

### Shared-edge recovery and residual reports

Brush-world conversion starts at the linked draw surface of each textured brush
side. It follows positive-length, oppositely directed edges between convex
fragments. A partial edge qualifies at a T-junction. Each wave considers the
new neighbors until the frontier is empty. Facing, the original hull and the
texture projection constrain every step. Fog membership may differ across a
seam. A constant integer UV offset is accepted on repeating textures, including
pure scrolling stages. Competing owners stay in the report. Nonblocking sides
use the convex union only when the connected pieces have disjoint interiors and
fill the union. Otherwise the linked fragment supplies the cap.

The native scene command writes `reports/<map namespace>/<stem>.surfaces.tsv`
and, if needed, `.residual.lwo`. The TSV records the source surface ID, material,
triangle count, proposed brush and side, growth wave, UV mode and disposition.
The residual LWO contains only drawable BSP triangle-soup surfaces. Planar
leftovers are recorded as `brush-fragment-discarded` regardless of ownership,
UVs or dmap coverage. A missing owner stays -1. Unconverted nonplanar,
non-mesh surfaces remain identifiable in the ledger. The normal campaign
conversion skips the extra dmap ownership proof. Shared-edge growth is retained
for constructing native nonblocking caps. The standalone OBJ inspection command
still exports the complete compiled geometry.

**Earlier strict coverage investigation.** The following results describe the
former coverage gate, before the baked-mesh filter.

Kejim Post retains nine unowned cargo surfaces (594 triangles). On Base, 206
fragment owners were proposed. The compiled coverage check passed 136 (304
triangles), including all 96 coolant fragments after seven growth waves. The
Base inspection mesh retains 70 surfaces with incomplete coverage (174 triangles)
and 19 without an owner (167 triangles). An independent reverse check flagged
three output triangles on nonblocking brush 1090 for excess coverage or UV
disagreement. Both trial maps compiled and loaded at the original capture
positions. All twelve AAS payloads matched the preceding trials after excluding
the map checksum. Campaign promotion remains open.

### Kejim Base compiled coverage diagnosis

The 70 forward failures cover 174 source triangles. Each proposed owner was
compiled again as an independent brush entity at its original coordinates.
The world was also compiled without optimization/T-junction repair and with
the additional noClipSides, noCarve and noFlood diagnostic switches. Comparing
source triangles against the compiled material over their actual overlap
separates footprint differences from normals, plane coincidence and UV errors.
Areas below are in squared game units.

| Source material | Surfaces | Result |
|---|---:|---|
| freezerwall and frosttrim05a | 2 + 16 | Complete matching projected footprint. Retail vertices depart from their own brush plane by up to 0.02139 and 0.05528 units respectively. The strict check requires 0.01 along the projection axis and a normal dot of 0.9999. |
| floor01 and snow_01 | 14 + 4 | All pass the strict check in isolation. In the world, samples from the uncovered pieces fall inside neighboring brushes on the visible side. For example surface 4086 enters brush 1518, and 4098 enters 1630 and 1631. |
| floorpanel_01 and metal | 1 + 2 | All pass in isolation. The world loses 512 and 3734.97 square units respectively. The combined clipping/carving/flood diagnostic restores them. Overlap samples identify brushes 1629/1630 for the floor panel, 4990 and 1538 for the metal. |
| metalpanel1c | 3 | All pass in isolation. In the world the uncovered projected area totals 0.6111; strict UV matching increases the unproven area to 0.8888. The particular world split producing each boundary sliver remains unresolved. |
| kplatek | 8 | All belong to brush 4916. Retail vertices depart from its plane by up to 0.04442 units. Of 706.5862 square units, 2.3243 remain outside the matching projected geometry in the world and 1.4527 in isolation. |
| glass_reflective | 20 | Every fragment has an integral UV discrepancy. dmap removes the integer part of both brush texture translations while reading the map. The native material also has a UV-mapped image stage alongside its reflection stage. All footprints are present in isolation. Nine lose some projected coverage in the world, totaling 3806.67 square units. Samples from each enter adjacent brushes 5082 through 5087. |

The standalone reverse failure on brush 1090 concerns directly linked coolant
surface 13688. Its five-vertex outline lies on X = -720. Three vertices agree.
The retail (Y,Z) corner (-1248,-184) compiles as (-1248.0078125,-184.015625),
and (-1224,-208) becomes (-1224.005859375,-208). The compiled cap covers all
three retail triangles. In reverse its excess area totals 0.3515 across three
triangles. Disabling UV checks or optimization and T-junction repair leaves
the same excess outline. Intersecting the exported defining planes at the
first corner gives (-1247.99996,-184.00005). The measurable drift occurs
during compilation of the brush winding; no additional sibling is implicated.

### Fitted point lights and the outside flood

Retained point lights keep the BSP emitter in `origin`. The fitted box uses
Q4's world-space `light_origin` and half-extents in `light_radius`.
`light_center` is the local offset back to the emitter. This lets dmap flood
from the authored entity position even when asymmetric trimming puts the
center of the render volume outside the sealed world.

Kejim Post source light 578 reproduces the distinction. Its emitter is at
`3976 -56 -568`, while the fitted box is centered at
`3883.51782 -233.982208 -768.482178`. Using the latter for the entity origin
produced a leak on the map without reconstructed solid-leaf brushes. The same
map passed the flood with the authored origin and the original fitted bounds.

The two-bounce Post grid baked all 14 areas and loaded in game. Outdoor
brightness remains an open regression: the mean RGB values increased in all
14 ambient atlases compared with the previous two-bounce bake. This run also
removed 4,699 reconstructed solid-leaf brushes, so it does not isolate the cause.

## Standalone BSP mesh inspection

Use the console command below to export the world model into a Blender-readable
Wavefront OBJ with a companion MTL. Replace `0` with a BSP submodel index, or
use `all` to include every submodel in its stored coordinates.

```text
jkxQ3Convert --namespace jk2 model "<OS path to kejim_base.bsp>" 0 kejim_base --bsp-mesh
```

Open `reports/jk2/kejim_base.obj` from the writable game directory. The OBJ
uses Y up, preserves source surface IDs as groups, and contains normals and
diffuse UVs. Material slots retain the BSP shader names. The MTL supplies
neutral inspection colors. Retail shaders, texture images, animation and
spawn-time entity transforms are outside the export. The command writes only
the OBJ and MTL and requires an unused output stem.


On the retail Kejim Base BSP, `all` exported 366 models, 15,776 draw-surface
groups and 73,998 triangles. On Kejim Post, world model `0` exported 13,141
groups and 72,948 triangles. Each exported group's shader and model membership
were checked against its BSP record, along with OBJ indices and MTL references.

### Recovering static models baked into Raven BSP geometry

The native `scene ... brush-world` path searches the effective retail MD3 files for matching world triangle soups. A candidate needs a noncoplanar surface to establish the transform. Every surface must then match the material, ordered triangle corners and UVs at that same placement. Identical repeated index runs in a merged surface can represent separate instances. Conflicting matches remain in the residual report. Reordered triangles, planar-only meshes, reflections and shear are outside the current matcher.

The generated Q4 map stores a rigid rotation and origin on a visual `func_static`. Positive scale is applied to the local LWO. Recovered models keep the original directory, for example `models/map_objects/cairn/cargo_sm.lwo`. Scale variants append `_2x` for uniform scale or `_x2y4z5` for separate axes. Placements of the same model try unit scale first, then previously accepted scales. They share an LWO when all triangle corners still lie within 1/32 world unit of the BSP. BSP brushes retain collision ownership.

Use `tools/tests/data/baked_model_transforms.map` with Raven's `sof2map -bsp`. The tested executable preserved the translations and rotations and emitted unit scale for the tested scale keys. The `scaled` subcommand of `tools/tests/q3_baked_model_transforms.py` makes a separate controlled BSP with uniform and independent XYZ scales. Convert each with `jkxQ3Convert --namespace jk2 scene <bsp> 0 <stem> <retail-base> brush-world`. The test's `verify <bsp> <game-directory> <stem>` command reapplies the serialized map transform to the exported LWO and checks every triangle against the input BSP.
