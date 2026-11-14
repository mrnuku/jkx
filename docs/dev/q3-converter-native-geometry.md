# Native Raven geometry and collision decoding

`Q3Geometry` builds bounded, native `idList` mesh/hull data from the validated
RBSP view. It operates on one source surface or brush at a time and keeps stable
global source IDs, shader identities, styles and model ownership ranges available.
No STL containers or inferred types are used. This is the geometry stage of the
integrated converter; scene serialization and dmap/runtime compilation remain separate
acceptance gates under JKX-R06 in [the roadmap](roadmap.md).

## Geometry conventions

Planar/triangle surfaces keep the exact source index order and vertex positions.
Quadratic patches use deterministic tensor-product Bernstein interpolation,
defaulting to four subdivisions per control tile (configurable from 1 to 16).
Tessellation preserves Raven's clockwise id-coordinate winding. Positions,
texture UVs, all four lightmap UV/color channels and authored normals are carried
through interpolation. Normals are not replaced with arbitrary face normals.
Colors remain floating point until the eventual native output format requires
quantization. Original bytes remain in the immutable BSP view.

Invalid unused lightmap coordinates are sanitized only in derived mesh data and
counted; active coordinates were already validated. Nonfinite interpolation is
an explicit failure. Nodraw surfaces retain their reference geometry/attributes
but are classified as non-rendering. Flares remain source effect metadata rather
than invented triangles. Neither classification removes the original payload.

## Collision conventions

Source brush planes retain `normal dot position = distance`, original side IDs,
side shaders and compiler fields. Duplicate and bevel planes are not silently
discarded. `noshader` sides are identified as compiler bevels, so the later native
structural export can distinguish them without losing collision references.
The native compiler remains responsible for geometric validity.
For imported Q3Raven world brushes with finite axial bounds, dmap discards a later
sloped plane when it faces the same way and stays within 0.01 units of an
earlier plane over the entire brush. The source map and collision model keep
the original planes. This restores the wall faces below both sloped supports
in Kejim Post. The Release compile kept all 14 areas and 24 portal windings.

The decoded policy separates physical blocking from opacity. A solid brush still
blocks players, actors and projectiles when TRANSLUCENT is also set; it does not
become an opaque structural occluder. Player, actor, shot and bot clips retain
their distinct meanings. Source DETAIL and areaportal identities are recorded.
Native material/content-bit mapping will consume this policy instead of copying
Raven's numeric flags into Q4 or forcing every helper material opaque.

## Rigid Raven GLM meshes

Raven models such as the JK2 saber hilt reference a built-in skeleton with
one identity root and one frame. Pass `*default` as the GLA argument to
export the visible hilt through the native MD5 writer.

```text
q3Convert skeletal-mesh <base> models/weapons2/saber/saber_w.glm "*default" jkx_saber_hilt
```

The Release client loaded the retail export with 583 vertices, 534 triangles
and two joints, including the converter's native origin joint. The mesh
retains its source material names. Hilt attachment and the blade
socket require separate conversion. The native fixture inspector also
accepts `--glm "*default" <extracted-saber_w.glm>`.

## Embedded skeletal materials and rigid tags

Use `skeletal-skin` with `-` as the skin argument to bind the GLM's
embedded material names. `skeletal-tags` reports the native joint-local
transforms of rigid attachment triangles without generating assets.

```text
q3Convert skeletal-tags <base> models/weapons2/saber/saber_w.glm "*default"
q3Convert skeletal-skin <base> models/weapons2/saber/saber_w.glm "*default" - jkx_saber_hilt
q3Convert skeletal-tags <base> models/map_objects/imp_mine/turret_chair.glm models/map_objects/imp_mine/turret_chair.gla
q3Convert skeletal-skin <base> models/map_objects/imp_mine/turret_chair.glm models/map_objects/imp_mine/turret_chair.gla - jkx_turret_chair
```

The Release asset probe recovered the saber's `*flash` and `*parent` tags
and the chair's `*seat`, `*flash01` and `*flash02` tags. Both meshes
loaded as native models with generated material bindings. Runtime socket,
weapon and seat behavior still need to be wired and tested.

## Limits and evidence

Memory is calculated before allocation, including retained BSP bytes, current
output, patch controls and conservative allocator overhead. Output is cleared on
failure. Work counts are exposed so the calling scene operation can maintain one
shared reference budget across every surface and hull. The retail driver does
that with the default 512 MiB memory and 64-million-reference limits. Cancellation
is checked before allocation and throughout long loops.

Native fixtures cover source winding and attributes, Bezier center/UV/color
interpolation, invalid subdivision counts, nodraw retention, memory/work failure,
cancellation, source plane conventions, retained duplicate/bevel sides, and
transparent-solid/player/shot clip policy. The fixtures compile the production
reader/geometry TUs and the actual native idList implementation.

The `q3_bsp_retail.py --geometry` sweep decoded every surface and brush in all
45 JK2 and 57 JK3 installed maps, with all source hashes matching the recorded
inventory. Totals were 4,042,341 triangles and 427,531 brush hulls. The largest
reported operation memory estimate was 20,477,440 bytes including its BSP buffer;
this is allocation accounting, not a process-RSS measurement. Kejim Post yielded
82,822 triangles and 6,770 hulls, including 24 areaportal brush identities. Kejim
Base yielded 73,998 triangles and 6,546 hulls, including 27 areaportal identities.
All retail archives retained their size/mtime metadata.

The geometry TU also builds into the Windows Clang 22.1.3 Release client and
dedicated server. Fresh selected-command clangd diagnostics report zero errors,
and the expanded native fixtures pass. Documentation source links pass;
generated HTML checks remain skipped without Python-Markdown.

Raw data and reports remain ignored in the existing scratch directory. No runtime
scenes, lighting, quicksaves or retail files were modified. Native `.map`/model
serialization, material resolution, dmap/leak checks and gameplay qualification
remain open; decoding counts do not establish those gates.

## Offline world brush tracing

The converter can trace a finite segment through the validated Raven BSP.
It walks the split tree and clips against the opaque world brushes referenced
by intersected leaves. The result identifies the nearest brush and entry
side, a solid start, or an unobstructed segment. Sky entries, player clips
and non-opaque brushes do not shorten the segment. A bounded traversal stack
and shared work budget constrain the query, and cancelled or exhausted queries
discard partial results. Native fixtures cover split traversal, nearest-hit
ordering, sky and clip filtering, tangents, solid starts and cancellation.

The world-brush query supports offline light-volume trimming. The optional
world-triangle pass also traces opaque source surfaces and tessellated
patches. With a matching native PROC, refresh can include eligible static
LWO placements.
World scene export can opt into point-light trimming by appending
`trim-points <spacing> <reference depth>` after the retail base directory.
Both distances are in source units. The converter samples six faces and
refines mixed or uneven hits. It keeps the original extent on escaped faces
and around emitters inside or touching a solid. Other fitted extents include
an eight-unit margin. The native `light_center` keeps the authored emitter
in place when the fitted box center shifts. RGB stays fixed, while native
attenuation follows the new radii.

Targeted, protected and zero-contribution lights skip this pass. The log
records how many point lights changed and how many rays were cast. A failed
trace aborts export. Retained refresh reports the source light and work
consumed on failure.

In the isolated Windows Release runtime, `trim-points 32 64` on retail
Kejim Post cast 118,757 rays and trimmed 238 of the 301 retained light
entities. All source light IDs and RGB values matched the untrimmed export.
The largest emitter-position difference after map serialization was 0.000005
units. Native `dmap shadowOpt 1` completed without leaks. Visual and
performance comparisons remain open.
World export also accepts `trim-spots <spacing> <reference depth>` for
spotlight depth, or `trim-lights` with the same arguments for both passes.
Projector rays follow the authored aperture from a small distance past the
apex. Any escape or invalid start preserves the original cap. The capped
volume encloses all sampled hits plus a margin. When all rays meet the
same BSP plane, the converter can use its normal to fit an oblique cap,
provided the entire aperture stays within the original depth. Aim, aperture,
origin and RGB are preserved. World surface projectors share the cap fit.
The optional native-area pass also trims side planes using the matching PROC.
For surface lights with a measured depth, the area pass can recover a cap
shortened by a center hit. It traces 25 rays through the fitted aperture,
uses the farthest depth where the rays see uneven receivers, and checks that
the extended volume reaches no additional render areas. Near treads can
still shadow lower surfaces through the native stencil pass.

In the isolated Windows Release runtime, retail Kejim Post with
`trim-spots 32 64` cast 1,878 rays and trimmed 17 of 22 spotlights,
including two oblique caps. A comparison of all 301 retained light entities
found changes only in the cap keys of those 17 spotlights.
`dmap shadowOpt 1` completed without leaks. Rendered cap appearance and
frame time remain unmeasured.

### Kejim refresh at the historical ray settings

First export a surface-lit scene with `surface-lights` and compile it with
`dmap savePath shadowOpt 1`. Use distinct output stems under the isolated
profile. The retained refresh preserves source light identities and the
surface refresh requires the matching projector IDs already in the map.

```text
q3Convert light-refresh <retail BSP> <compiled seed> <retained candidate> trim-lights 8 64 trim-world-triangles <retail base> trim-static-models
q3Convert surface-refresh <retail BSP> <compiled seed> <surface candidate> <retail base> trim-depth 8 64 trim-area-sides trim-world-triangles trim-static-models refresh-movers
```

Quote paths containing spaces. `refresh-movers` uses the verified Kejim Post
exit-ramp binding. When combining passes, provide a matching PROC for the
input to any pass that traces native geometry. Compile the final candidate
again to regenerate its shadow data. A native light grid baked for an older
light layout is unsuitable for the refreshed scene.

Static emitters using `textures/kejim/flatwhite` also get a native additive
flare. This is the material on the Kejim Post ceiling test row. Each flare
fits the source emitting face's footprint from its triangle edges, including
panels with world-aligned texture coordinates on rotated geometry.
Planar surface-light projectors also use this geometry fit before depth and
area-side trimming, independent of the material's flare profile. Curved and
densely tessellated emitters use projected bounds in their surface plane.
The surface-light profiles in `Q3Lights.cpp` default to 30 degrees of added
projector spread across the short axis. The fit preserves the emitter aperture
and cap planes. The default profile generates no flare. The explicit Kejim
panel profile also sets flare spread, intensity, clearance, fallback recess,
and whether to measure the housing from source geometry.
The enabled rule finds nearby solid-looking, parallel housing faces with
edges aligned to the fixture's perimeter and scores candidate depths by
edge overlap. The converter adds the clearance to the measured recess
along the emitting normal. Missing and ambiguous matches use the fallback
recess. The Kejim profile uses 0.875 units of clearance, a 4-unit fallback,
and an 8-unit spread at 25% intensity.
The flare casts no shadows, has no collision and is excluded from
light-grid baking. Surface refresh regenerates these quads from the source
face, before projector bounds are trimmed. In the isolated Kejim Post
trial, dmap compiled all 245 generated flares as four vertices and six
indices each. Matched 1920×1080 captures showed the halo spreading beyond
the fixtures with the same visible-light count. The trial had grid
sampling disabled to isolate the effect.

## Jan's Kejim Post actor

With the JKX mod active, run these converter commands against the retail JK2
base directory before exporting the world scene with `jk2-runners`. Replace
`<base>` with the quoted retail base directory.

```text
q3Convert skeletal-skin <base> models/players/jan/model.glm models/players/_humanoid/_humanoid.gla models/players/jan/model_default.skin jkx_jan
q3Convert skeletal-clip <base> models/players/jan/model.glm models/players/_humanoid/_humanoid.gla jkx_jan_idle BOTH_STAND1
q3Convert skeletal-clip <base> models/players/jan/model.glm models/players/_humanoid/_humanoid.gla jkx_jan_walk BOTH_WALK1 55
q3Convert skeletal-clip <base> models/players/jan/model.glm models/players/_humanoid/_humanoid.gla jkx_jan_run BOTH_RUN1 200
```

The packaged `jan.def` binds those outputs to an SDK actor. The world
converter admits her gameplay spawn when all four assets are available.
The separate cinematic duplicate uses unsupported no-solid and
start-in-solid flags and is reported as deferred.
