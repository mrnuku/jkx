# Retained Raven light decoding and native export

This JKX-R06 component rebuilds retained authored light inspection in native
C++ with idTech containers and no STL. `q3Convert lights-info <OS BSP path>`
reads a source BSP without mounting it or changing runtime lighting. It reports
counts; no light is generated, fitted, omitted or installed by this operation.

`retainedLightSet_t` owns numeric records in source entity order. Records retain
stable source/target entity IDs, origins, source RGB, brightness, scale, style,
spawn flags, start-off intent and spotlight targeting. Raw ordered entity fields
remain available through the existing source view/provenance report.

The native initialization approximation separates energy from range:

- Point range is `clamp(sqrt(abs(light)) * 32, 64, 4096)`.
- Time-zero RGB is `light * scale / 300 * sourceColor * styleColor`.
- Target direction/distance and authored target-plane radius remain independent
  of scale. Default brightness/scale/target radius are 300, 1 and 64.

For ordinary additive lights, the range follows the preserved source-light
conversion policy. Signed brightness is retained for subtractive source lights;
their absolute brightness initializes range, while RGB remains signed. This does
not qualify native subtractive rendering. Subtractive records are protected from
automatic light selection/merging, as are targeted, styled and scripted sources.

Time-zero style channels use the first authored `ls_<style><channel>` character,
divided by 12 relative to `a`, with unspecified channels defaulting to 1. Style 0
is the static baseline. Patterns, styles and numeric values are validated.
Explicit zero-brightness/scale and disabled-style lights remain present.
The start-off flag is preserved separately: this decoder does not execute Raven
light-switch initialization, `switch_style`/`style_off` overrides or script calls.
Those runtime consequences remain open for native export/gameplay integration.

Target names are matched without ASCII case distinctions. Missing, ambiguous or
coincident targets fail the complete result with source/target diagnostics; they
never cause an invented aim or silently dropped light. Source scalar/vector
decoding reuses the existing entity reader. Negative scale/color, overflow,
fractional/invalid style/flag values and malformed records fail explicitly.

Processing has the existing 512 MiB default working budget, 64-million-reference
work budget, cancellation and a 65,536-light cap. Estimates include the borrowed
input, entity index, owned records and local scratch. They are not a whole-process
RSS guarantee. Failure/cancellation clears owned results and leaves input intact.

## Evidence

Windows Clang 22.1.3 Release client/dedicated builds and all three native converter
test targets pass. Fresh converter clangd diagnostics contain no errors. Native
fixtures cover point/spot scales 1, 0.1 and 0.01, zero contribution, signed sources,
style channels, range bounds, targeting, invalid input, cancellation and resource
limits. The hidden quiet engine fixture exercises the production `lights-info`
command with three retained lights, one target and one explicit zero. Existing
material/UV binding and native closed-room compilation checks remain passing.

All 102 installed BSP identities match the existing inventory; retail archive
metadata remains unchanged. Strict light decoding and retained-count identity
checks pass on 43/45 JK2 maps and 57/57 JK3 maps. Kejim results are:

| Map | Retained lights | Targeted lights |
| --- | ---: | ---: |
| `kejim_post` | 301 | 22 |
| `kejim_base` | 385 | 22 |

The two failed maps expose source targeting cases, retained as open gates:

- `cairn_bay`: source entity 1834 targets `t546`, which is absent from the retail
  BSP's retained entities.
- `ns_hideout`: source entity 1941 targets `jl42`, shared by entities 1940 and 1942
  at different positions. No target is arbitrarily selected.

The passing JK2 set includes 284 subtractive lights; the reader keeps their signed
data. JK3 retains only 52 `light` entities across its 57 installed BSPs, with 54
maps retaining none. These counts do not describe surface emitters, baked lighting
or the original editor light population.

Reproduce the retail check using `tools/tests/q3_bsp_retail.py --lights` with both
retail base directories, the native reader, an explicit inventory and an ignored
report destination. The existing reusable scratch processes one BSP at a time.
Raw reports, inputs and generated fixtures remain local and ignored. Native
illumination, ray trimming, grids, visibility, campaign play and native
Linux/macOS execution remain open.

## Native scene export

Asset-bound world scene conversion emits ordinary native point lights and
projectors under stable `q3_light_<source entity>` names. The exported projector
uses the authored target and target-plane radius for aim and aperture, and the
scale-independent range for its axial end. Native lights retain the source
style and target IDs and use the time-zero RGB. Explicit zero lights remain in
the scene, and start-off sources use the native `start_off` flag. Subtractive
sources remain identifiable in the native map and keep their signed input in
source provenance. Their native RGB is zero pending support for negative light.
Source switches and animated styles still require gameplay integration.

Asset-bound scene export also honors an explicit worldspawn `ambient` value.
The native volume encloses world model bounds with 64 units of padding per side,
uses a constant ambient material, and disables shadows and specular. The RGB is
`ambient / 255 * _color`, with white as the default color. Absent ambient
produces no light, including on both retail Kejim maps. Source lightmaps and
grid samples remain reference data. Native fixtures cover absent, colored and
invalid ambient. The Windows Release engine fixture binds the ambient material
and compiles the closed scene with `dmap shadowOpt 1`.

The native fixture checks export count, a zero light, the target vector and
source target ID, and the start-off key. Windows Clang Release client and
native fixture builds pass, with no clangd diagnostics on the changed
converter implementation files. In the isolated Windows Release runtime, both
retail scenes compiled with `dmap shadowOpt 1` and no leak. The generated maps
contain 301 retained lights in Post and 385 in Base, with 22 projectors each.
The compiler result establishes native scene compatibility. In-game lighting
quality and performance remain unmeasured for these exports.

The converter exports `q3map_sun` from used world sky shaders as a native
shadow-casting parallel light. It normalizes authored RGB, scales by
`intensity / 300`, and passes the direction toward the sun in
`light_center`. Identical native color and direction share one volume.
The volume covers the source world with the same padding as ambient. Invalid
definitions fail conversion, and unsupported `q3map_sunExt` is reported.
The Windows Release scene fixture verifies a zenith sun direction, native
material binding, and deduplication of identical authored directives.

For a world with visible sky, a player start and no emitted sun or sky
fill, the converter checks the Raven grid for a dominant source. Each
spatial cell gets one vote, including repeated uses of a palette record.
An exact direction and direct RGB must occur in at least 64 cells,
80% of nonblack style-zero directional samples and 10% of all cells.
The direction must point above the horizon. This is a conservative
inference for maps whose shipped shader lacks a sun directive. RGB uses
the sky-fill gain of 1/510. The first exported start anchors the parallel
light, with radii expanded to retain world coverage. A geometric center
can occupy a disconnected sky compartment and seed a spurious flood.

If that vote fails, the Yavin1 and Academy1 scene rules nominate
`textures/common/dark_dust` through `shaftMaterial` for brush-world recovery. The converter projects up
onto the sloping faces and requires at least three consistent slopes,
six vertical sides and 64 lit style-zero grid samples within five degrees
of the mean direction. Matching samples supply the mean direct color at
the same gain. Only a successful recovery replaces the dust surfaces.
Academy1 has 30 sloping faces among 71 dust surfaces. They yield a sun
at azimuth 270° and elevation 32.2°. Use `convert_yavin.py` with the
retail paths and `--map academy1 --bounces 2 refresh` to rebuild the scene.

Two-sided diffuse cutouts explicitly request shadow casting and disable
self-shadowing. Translucent and shadow-disabled materials retain their
existing policy. Stencil shadows follow triangle outlines. For texture
coverage use the renderer's alpha-tested shadow maps. Refreshing Yavin1b
also regenerates the first map's shared model declarations through the
native converter, checking ownership and retaining identical images.

### Sun shadow resolution

`r_shadowMapSunSize` sets the requested pixel width of each parallel-light
cascade. Zero inherits `r_shadowMapSize`. Ordinary projectors and point lights
keep their existing settings. The renderer can reduce tiles to fit the atlas.
Yavin1b uses separate local and global passes, each with a 2×2 cascade block.
The 4K Vulkan shortcuts request 2048 with `r_shadowMapAtlasSize 8192`.
For an experimental 4096 setting, use a 16384 atlas on capable hardware.
That depth atlas alone can consume 1 GiB. No map rebuild is required.

Yavin1b Vulkan check, 2026-12-18. Each sample used 256 frames at 1904×1001
with wind active and NPCs removed. The detailed shadow report confirmed
four cascades at the listed sizes and point faces at 512. The 2048 atlas
in the original profile reduced the inherited 1024 request to 512.

| Sun tile | Atlas | Forest median GPU time | Overlook median GPU time |
|---:|---:|---:|---:|
| 512 | 2048 | 1.61 ms | 1.30 ms |
| 1024 | 4096 | 1.69 ms | 1.38 ms |
| 2048 | 8192 | 2.02 ms | 1.66 ms |
| 4096 | 16384 | 3.30 ms | 2.80 ms |

### Academy water

The native Academy material exporter keeps the original blended layers and adds
a Water.glsl pass to Water_Yavin2, lakewater and wfall. The first and last
scroll stages drive the two normal samples. Only the basin requests a planar
reflection. When a liquid brush batches walls before its horizontal cap, the
renderer looks for an upward triangle at the upper bound. Ordinary mirrors
keep their existing plane selection. The multi-level river and waterfall
sample the current frame at two distortion scales instead of sharing a
reflection plane.

Use `needCurrentRender` at `sort medium` so refraction precedes close effects
such as saber blades. Bind the clamp to `currentRenderTextureScale`. A fixed
power-of-two correction on a native 2160-line image clamps sampling above
2160/4096 of the frame to one row, leaving vertical streaks on the river.

For an existing retail conversion, close the game and run
`python tools/build/convert_yavin.py --q4 <root> --academy <GameData/base> water --map yavin1b`.
Repeat with `--map yavin1` for the opening. The command checks published hashes,
runs native material conversion and verifies the image bytes before replacing
the three declarations. It leaves geometry, collision and lighting intact.

### Software vegetation wind

After publishing Yavin, `convert_yavin.py --q4 <root> --academy <GameData/base> vegetation`
refreshes the model registry, sprite cells, images and material declarations. Restart the renderer after publication.
The native campaign export matches planted MD3s to their actual LWO names,
including scaled and recovered instances. The metadata applies per model.
Bound and moving geometry is excluded. No light grid, collision or AAS changes
are required. Yavin1 has 127 trees, 9 grass placements and 3 broad-leaf plants.
Yavin1b has 165 intact trees, 52 grass placements, 4 intact ferns and
3 broad-leaf plants. Five more ferns and one tree in 18 pieces come
from compiled surfaces whose geometry differs from the original MD3s.

For these unique static pieces the exporter looks up the original BSP
shader by surface index. It groups overlapping canopy and vine bounds
around an upright trunk. All pieces share a root, height and sample time.
The stored root is relative to each piece's placement. Refresh vegetation
after editing those placements. Fallen logs, detached bark, rocks and
scripted trees stay static. Run the wind fixture with `inventory` to check
placements and root agreement and `pieces` to capture the five Yavin1b views.

The renderer computes weights once from the complete rest model using
the height and radius approach in X-Ray's xrMU geometry exporter.
Each instance samples a shared world-space wave in simulation time.
The renderer staggers 32 ms pose updates by entity number. Color, depth
and shadow passes share that snapshot. For high-frame-rate captures, set
`r_windFullRate 1` to sample each new view time without the 32 ms interval.
This increases CPU and upload work. Collision queries use the rest mesh.
Registered LWOs need their source topology. Other models retain MD5R lookup.
Use `r_wind` (default 1), `r_windStrength` (1), `r_windSpeed` (1) and
`r_windPeriod` (10 seconds). Zero strength selects static geometry.

#### Vertical surface sprites and local wind · 2026-12-17

The native Academy vegetation export reads world triangles and the winning
retail shader definitions. It emits 512-unit cells indexed by a sibling
`.foliage` manifest. The render world loads these independently of map
geometry. No entity is added to gameplay, physics, area navigation or saves.
Keep the client, game DLL and renderer modules together when staging because
the render world now accepts local impulses.

| Scene | Grass | Hanging vines | Cells |
|---|---:|---:|---:|
| Yavin1 | 1,133 | 158 + 113 | 47 |
| Yavin1b | 1,872 | 0 | 69 |

Placement follows Raven's vertical sprite normal test, projected triangle
area, jittered barycentric steps, correlated size variation and vertex
colors. The converter uses its own seeded random chart and fixed horizontal
orientations. The two vine layers have downward signed heights. The native
material uses an alpha-tested cutout for depth and shadows. Blended edges,
the exact Raven random sequence and camera-facing rotation remain different.
Range fading narrows the cutouts using squared distance and a per-card seed.

- `r_surfaceSprites 0` hides the generated layers.
- `r_surfaceSpriteDistance` defaults to 2. At 1, grass fades from 500 to
  665 units and the two vines from 600 to 1,400 and 500 to 1,200 units.
- `r_surfaceSpriteShadows 0` excludes these layers from shadow casting.
- `r_windInteraction 0` disables gameplay disturbances independently of
  ambient animation. `r_windInteractionStrength` scales them from 0 to 2.
- `r_windTrace 1` logs incoming sources. Use `windReport` to sample refreshed
  model and card counts, CPU time and vertex payload.
- `windReport cells` checks the world origin and optional color overrides on
  each procedural foliage entity. Both `displaced` and `tinted` should be zero.
  Cards already store world positions and vertex colors. The vector default
  constructors leave components unwritten, so the loader explicitly clears
  the origin, outline, rim light, bright skin and flat diffuse overrides.
  The wind preview includes the Yavin1b shuttle bank to check visible grass.

Both render paths sample one world-space field. Rest anchors, signed height,
width axis, fade seed, color and the bounded impulse records can be passed
to a future GPU implementation. CPU snapshots borrow immutable index data.
Each cell must retain at least one visible card before submitting geometry.
An empty surface cannot supply a valid shadow caster cache. The range check
uses the main camera for shadow and color views.

The world keeps up to 128 disturbances. Moving bodies and vehicles update
nearby samples keyed by entity. Blade sweeps use a distinct key per blade.
Explosions and successful Force casts launch radial or directional pulses.
The field checks portal connectivity and a coarse world trace to each
affected box. Thin internal walls within one batch can still admit bending.
Transient samples expire in simulation time and are discarded on map load.
The effects are cosmetic. Multiplayer does not submit sources.

##### Interactive foliage measurements

Run `tools/tests/jkx_wind.py <Q4-root>` with `baseline` before updating the
renderer, then `sprites` and `report --logs <baseline> <sprites>`. The
isolated 720p Vulkan run uses four directional cascades, MSAA 8, uncapped
rendering, muted audio and no NPCs. Each state has five alternating trials
of 256 samples after 320 warmup frames. The original build included model
wind. Off disables only the new sprites. Columns through No shadows show
median milliseconds. Remaining columns describe the default 2× setting,
including CPU and GPU shadow times sampled outside the benchmark intervals.

| View | Original | Off | 1× | 2× | 3× | 2× no sprite shadows | FPS | p95 ms | p99 ms | Shadow CPU ms | Shadow GPU ms | Wind CPU µs |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| peek | 2.258 | 2.465 | 2.455 | 2.516 | 2.571 | 2.458 | 392.304 | 2.785 | 3.063 | 0.488 | 0.14 | 63.625 |
| forest | 2.531 | 2.643 | 2.643 | 2.695 | 2.751 | 2.701 | 367.15 | 2.918 | 3.13 | 0.451 | 0.2 | 68.5 |
| grass | 3.301 | 3.378 | 3.47 | 3.51 | 3.555 | 3.486 | 279.321 | 4.032 | 4.575 | 0.592 | 0.3 | 74.5 |
| bank | — | 2.794 | 2.887 | 2.979 | 2.971 | 2.829 | 326.538 | 3.449 | 5.384 | 0.475 | 0.16 | 75.812 |

Runs `wind-baseline-1797489248` and `wind-sprites-1797490823`. The bank is
an extra dense view with no original-build sample. The largest original
comparison was +11.4% at the overlook. The same build with sprites off
was already 9.2% slower there. Background inventory work overlapped some
measurements. The largest within-build change was +6.6% at the bank.
Refreshed vertex payload averaged 377–468 KiB/frame at 2× before caching.
The eight-Reborn `stress` run measured 22.903 ms versus 22.947 ms with local
interaction enabled. Combat is live and variable in this comparison.

The `shade` test freezes simulation at four Yavin1b positions and checks
the sun pass. Before rejecting empty cells, some views produced no fresh
maps and angular shadows. The final two runs recorded 21/21 mapped views
per position with both sprites and shadows enabled. In the ground shot,
5,899 pixels darkened by more than 20 levels with shadows enabled while
changing by less than three levels between sprites hidden and sprites
without shadows (RGB, omitting the top 60 rows and rightmost 160 columns).
The `vines` test freezes Yavin1 before its opening can take the camera.

The `interact` run recorded 229 actor submissions including a player and
mixed-title NPCs, 118 vehicle submissions from a driven swoop, 189 blade
samples across single, dual and staff, one rocket blast and one cast each
of Push and Pull. These are submissions, not independent visual checks of
every response. `windSelfTest` verifies propagation delay, direction,
recovery, roots and rest-pose evaluation. An Outcast campaign vegetation
scene and multiplayer interactions were not qualified.

#### Yavin1b Vulkan qualification, 2026-12-17

Run `tools/tests/jkx_wind.py <Q4-root> inventory`, then `baseline` on
the original renderer and `paired` on the candidate. Pass the printed labels
to `report --logs <baseline> <paired>`. Use `motion` separately for captures.
NPC removal freezes the light sweep, so the benchmark resumes game time.
Each row pools five 256-frame captures at 1280×720 with 8× MSAA, projected
cascades, uncapped frame rate and VSync off. FPS is derived from mean CPU
frame duration. Shadow CPU render and GPU query medians are from separate
diagnostic frames. Durations are in milliseconds.

| View | Build / wind | FPS | Median | p95 | p99 | Shadow CPU | Shadow GPU |
|---|---|---:|---:|---:|---:|---:|---:|
| Overlook | Original | 397 | 2.501 | 2.633 | 2.737 | .718 | .07 |
| Overlook | Off | 398 | 2.483 | 2.666 | 2.886 | .730 | .07 |
| Overlook | On | 434 | 2.278 | 2.510 | 2.648 | .424 | .10 |
| Forest | Original | 357 | 2.774 | 2.957 | 3.135 | .722 | .07 |
| Forest | Off | 361 | 2.758 | 2.900 | 3.011 | .710 | .08 |
| Forest | On | 370 | 2.612 | 3.117 | 3.926 | .406 | .15 |
| Grass | Original | 302 | 3.266 | 3.507 | 3.863 | .741 | .09 |
| Grass | Off | 304 | 3.233 | 3.590 | 4.013 | .726 | .09 |
| Grass | On | 284 | 3.460 | 3.952 | 4.264 | .598 | .21 |

The largest median regression was 5.9% versus original and 7.0% versus off.
The forest p99 rose by 0.791 ms versus original. Vulkan reported shadow
cache composition with wind enabled and fewer caster draws at the overlook.
Results are specific to these views and this renderer.

| View | Mean pose updates/frame | Vertices/frame | Vertex payload KiB/frame | CPU µs/frame |
|---|---:|---:|---:|---:|
| Overlook | 16.8 | 4,849 | 303 | 46 |
| Forest | 17.7 | 5,119 | 320 | 49 |
| Grass | 27.6 | 8,429 | 527 | 86 |

`windReport` counts refreshed snapshots and their vertex bytes before
backend caching. Physical GPU transfer volume can differ. The control builds
have no wind deformation work. `windSelfTest` checks anchoring, zero motion,
opposite displacements and repeatability.

The `reload` run exercised Yavin1 → Yavin1b → Yavin1 with wind enabled
and no reported reference-bound violations. The `shadows` run held the
camera and simulation still and switched wind with shadows both on and
off. At the overlook, 33,563 pixels changed by more than 20 RGB levels
in at least one channel with shadows enabled while changing by less than
3 levels in every channel without shadows (excluding the top 55 rows and
rightmost 160 columns). This distinguishes moving shadow coverage from
leaf motion. The `paired` run recorded no pose updates at zero strength
or after pausing.

Append `surface-lights` to an asset-bound world scene command to emit one
projector per non-sky emitting world surface. The converter uses
`q3map_surfacelight`, chooses `q3map_lightimage` or the first usable stage
image, and averages source RGB separately from the visible material.
The projector uses an area-weighted position and normal, a footprint in the
surface tangent frame, and an apex behind the panel. Range is
`clamp(sqrt(intensity * area / pi), 64, 4096)`. Native RGB uses image RGB
times `intensity / 510`. Appending the option after `trim-spots` or
`trim-lights` applies the same offline cap fit to these projectors.
The Windows Release fixture verifies the image-derived RGB and separate
panel and apex origins, then compiles the sealed scene with `shadowOpt 1`.
Using the earlier stock attenuation path, retail Kejim Post and Base
exported 403 and 707 surface projectors respectively and both compiled
without leaks with `trim-spots 32 64 surface-lights`.

Generated surface projector materials now bind separate XY and depth
attenuation images. Their borders are black so clamped samples outside the
projector receive zero light. The Release fixture verifies both image
borders and confirms the renderer loads the 256 × 256 XY stage without a
fallback. The retail compile counts above precede this attenuation change.

With `jk2-runners`, the opt-in pass also exports the two verified emitting
panels on Kejim Post's exit ramp. Their projectors bind to the native mover,
preserve the panel-local shape, and use dynamic shadows. The static trim
passes are skipped for these projectors because the ramp changes position.
An isolated retail Release check moved the ramp from X=5288 to X=4808.
Both projectors maintained the same local offsets at rest, mid-travel, and
at the destination. The `shadowOpt 1` compile produced zero precomputed shadow
triangles for this scene, so it did not provide a static-shadow comparison.

Other moving emitters and sky emission remain unsupported. The emission
tag records provenance in the map. The renderer recognizes the
generated material namespace and applies the following live-view controls.

| CVar | Default | Live lights controlled |
| --- | ---: | --- |
| `r_jkxSurfaceLights` | 1 | Generated surface projectors |
| `r_jkxUntaggedLights` | 1 | Lights outside both groups |
| `r_jkxSubLights` | 0 | Lights explicitly assigned the historical `jkx_sublight_fit` material alias |

The grid baker bypasses these three switches only while capturing probe
views. Append `group-points` to the world scene command to assign static
additive point lights to the subgroup. The pass visits boxes from largest to
smallest, breaking equal-volume ties by source entity ID. Each parent takes
later unassigned lights with positive box intersection above numerical
tolerance. Children cannot become parents. If point trimming was requested,
grouping uses the trimmed bounds. Targeted, protected and zero-contribution
lights stay outside the subgroup. Each tagged light records the parent ID and
the fraction of the parent's volume it shares.

The subgroup alias references the same attenuation images and stage as
the retail Q4 default point-light material. The grouping rule is geometric
and does not account for occlusion or brightness. Projected lights still
need their own convex-overlap pass.

To test static fill from the grid, add `bake-only-points` after
`group-points` when both options are used. This opt-in role keeps
unprotected, contributing point lights in the map and submits them
only during probe capture. Spotlights, surface lights, styled or
switchable lights and zero-intensity records keep their ordinary
behavior. The bake-only alias uses the same point attenuation as
the subgroup alias and preserves parent overlap provenance. The
default export retains the ordinary all-live lighting roles.
On retail Kejim Post, `trim-points 32 64 group-points` tagged 238 of
the 301 retained lights and compiled without leaks under `shadowOpt 1`.
The exported entities matched the earlier trimmed scene apart from the
subgroup material and metadata on tagged lights. This does not qualify
the visual result with the subgroup disabled.
The Windows Release OpenGL build and native classification fixture pass,
and an isolated renderer launch confirmed all three registered defaults.
The isolated Windows Release OpenGL room reported two submitted lights
with the live groups enabled and zero with them disabled. A capture
confirmed the localized `lights: 2` HUD and the mode-2 origin marker
with its interaction and shadow counts. On the combined Kejim Post
preview, the fixed outside-map pose with portals disabled produced
705 rows in one Release OpenGL session. The zero-light row submitted
zero lights. Of 704 isolated light rows, 529 submitted a light and the
largest interaction-surface count was 64. These are per-frame counters
at one pose. Area-by-area performance, Vulkan runtime validation and
grid output comparisons remain open.
For native area side fitting, export a baseline scene and compile it with
dmap. Repeat conversion with the same output stem and geometry settings in
a separate writable profile, appending
`trim-area-sides <OS PROC path> <map geometry CRC>`. Use the decimal checksum
from the PROC header. The converter checks the staged native map against that
checksum before publishing the output. Authored world areaportals use the
thinnest opposing cap pair and the stock visportal and nodraw materials.
In the isolated Kejim Post Release compile with `shadowOpt 1`, 24 authored
portal brushes produced 15 render areas and 23 inter-area portals. The same
scene before portal export compiled to two disconnected areas and zero
inter-area portals. The second export accepted PROC checksum `2196903237`
and preserved all 301 retained lights and 403 surface projectors. Existing
depth fitting shortened 17 spotlights, including two tilted caps. The
side-only pass changed zero lights, so this run establishes the two-pass
export path without qualifying retail side trimming or lighting quality.

With the cap fallback enabled, the same Release conversion and PROC
trimmed 10 spotlights and 123 surface projectors. All 133 changed their
caps, and 73 also changed their apertures. A comparison of the 704
exported light entities found changes only in the native projection
fields.

The modified scene compiled with `shadowOpt 1` and kept 15 render areas.
Dmap emitted zero precomputed shadow triangles because the visible world
is exported as an external LWO, while the native area models have no
visible surfaces. The Windows Release OpenGL baker wrote a v2 pack with
v8 metadata using `size64 samples64 blends1 bounce1 limit32 grid 128 128 192`.
It captured one valid probe in one of 15 areas. The other 14 probe slots
were invalid, consistent with the native area models lacking usable bounds.
This confirms the pack write path and leaves lighting coverage,
precomputed shadows and visual qualification open for the external-model
scene.

Use the opt-in `inline-world` scene option before `trim-area-sides` to send
the visible world mesh through dmap. The compiler places its triangles in
native render areas and preserves RGBA for materials that use vertex color.
The generated static entity uses `noclipmodel`; collision continues to come
from the converter's world brushes. In an isolated Kejim Post Release
compile with `shadowOpt 1`, the inlined world populated all 15 native
area models and produced 584 precomputed shadow models with 545,110
shadow triangles. This run used the authored lights and source-depth
trim, with native-area side fitting left out of this compile. Using the
same coarse bake settings as above, the inlined scene captured 212 valid
probes across all 15 areas and wrote 45 chunks. A fresh Release OpenGL
map launch loaded all 45 chunks and preloaded all 15 areas. Collision parity, dense
bake coverage and matched visual comparisons remain open.

A second compile combined world inlining with native-area projector
fitting. The source LWO and non-light map data matched the untrimmed
inlined scene. Of 704 lights, 133 changed only in their native projection
fields. A fresh compiler process produced 540,502 shadow triangles,
compared with 545,110 before the area trims. The matching coarse grid
again captured 212 valid probes across 15 areas. A fresh Release OpenGL
launch loaded all 45 chunks under bake settings hash `0x53211c8d`.

The shared fitter keeps the emitter fixed and first tries the existing
depth caps. If even a narrow central beam crosses an area boundary, it
traces from a point inside the beam and limits the caps to the first
native exits. A 5×5 ray fan per side samples first exits against the native
PROC. The fitter uses a common hit plane when the samples agree and a
conservative axis-aligned support in projector space when they differ.
It then expands each side independently and checks the serialized frustum
against the native area. If it cannot find a contained volume, it keeps the
original. Side rays also check opaque brushes in the source BSP, including
detail brushes within a single native area. Each ray uses the nearest hit,
preferring the native exit on ties. Release fixtures verify both hit orders,
translucent exclusions and a portal-facing inset with the opposite edge and
depth caps fixed.

Append `trim-world-triangles` to a model-0 `scene` command that uses spotlight
depth trimming or `trim-area-sides` to include opaque world render triangles
in the nearest-hit search. The index uses the same tessellation and material
eligibility as scene conversion. A surface projector excludes its own source
surface. Triangle-backed depth fits use an axial cap when the samples do not
establish an authored plane. The native fixtures exercise two-sided hits, sky
exclusion, cancellation and nearest-hit ordering among triangles, source
brushes and native area boundaries.

The option remains opt-in. On `surface-refresh`, append
`trim-area-sides trim-world-triangles trim-static-models` to also consider
opaque external LWO props in the input native MAP. This requires the
matching classic PROC and refuses entity override files. It considers
primitive-free `func_static` placements with solid, opaque, shadow-casting
geometry. Hidden, bound, inline and authored target-linked props are
excluded. The fitter uses the native placement transform and combines
the model and world triangles before building the trace tree.
Repeated placements of an identical model path share the loaded model and
its memory charge. Each visible placement contributes its own transformed
triangles to the trace.

The native fixture verifies nearest-hit ordering in both directions and
keeps native props distinct from source-surface self-exclusion. A Release
refresh temporarily placed a rotated shield LWO and a hidden copy into
the existing Kejim Post test scene. It indexed the visible model's 113
triangles once and refreshed all 403 world projectors.

For retained point lights and spots, append `trim-static-models` after
the `light-refresh` trimming options, for example `trim-lights 32 64
trim-static-models`. This adds eligible native LWO placements to the source
BSP brush trace and requires the same verified MAP/PROC pair. A native fixture
checks that a nearer prop trims a point-light face while preserving the
emitter and the extent of escaped faces. A Release refresh with the same
temporary shield placements indexed 113 triangles, kept all 301 retained
lights and preserved all other MAP bytes. Full conversion still traces
source geometry. To include opaque source world triangles in retained-light
refresh, use `trim-lights 32 64 trim-world-triangles <retail base directory>`.
The explicit PK3 directory supplies the shader definitions for opacity
classification. A Release Kejim Post refresh indexed 70,252 opaque world
triangles, kept all 301 retained lights and preserved the other MAP bytes.
Append `trim-static-models` after the retail directory to include both
triangle sources in one trace, alongside the original BSP brush trace.
With the temporary shield fixture, Release indexed 70,365 triangles,
refreshed 301 lights and preserved all other MAP bytes.
Retail prop coverage, adaptive ray spacing, attenuation calibration and
matched visual results remain open.

A matched Release conversion of retail Kejim Post used the same source BSP,
native area reference and projector settings for both exports. Each retained
301 authored lights and 403 surface projectors. The candidate indexed 70,252
opaque world triangles in 11,387,328 bytes and changed the fitted volumes of
six authored spots and 32 surface projectors. The axial pass trimmed 22 spots
with triangle tracing and 17 without it. The side pass accepted 109 surface
volumes with triangle tracing and 123 without it. Non-projector light records
matched exactly.

Both exports compiled with `shadowOpt 1`, 15 areas, geometry CRC
`2196903770`, identical collision hashes and 540,502 compiled shadow
triangles. At the warehouse pose `(1930.7, -1098.7, -579.5)`, area 11,
each view reported 12 affecting lights and 34 visible lights. The matched
1920×1080 screenshots used 8× MSAA, SMAA medium and stencil shadows with
the grid disabled. The projector edges changed locally, but the foreground
remained overexposed in both. This comparison leaves final grid lighting,
other poses and timed performance open.

A separate coarse bake of the triangle candidate used `size64 samples64
blends1 bounce1 limit32 grid 128 128 192`. It processed 212 valid probes
across 15 areas and wrote 45 packed chunks. On a fresh Release map load,
all 45 chunks were assigned and all 15 areas preloaded. This verifies the
packed-grid path for the candidate. The coarse coverage and the all-live
direct-light layout leave final brightness and performance unqualified.

The ray-fitted point bounds and projector depth caps add one unit to their
previous receiver clearance, capped by the original bounds. Native area
fitting checks the strict volume first, then tests a one-unit receiver
margin on each trimmed face. The expanded volume can meet solid receivers
while the native BSP rejects expansion into a different render area.
In the Kejim ceiling-light corridor this moves all nine far caps from
Z -639.98 to Z -641 against the floor at Z -640. The native fixtures cover
the solid cap, portal rejection, source triangle hits and escaped point
and projector rays.

An isolated Kejim Post refresh retained 301 authored lights and 405
surface emitters. The native shadow compile and packed grid bake
completed across 14 areas and 2,336 valid probes. The same 1080p floor
crop gained 2.23 RGB levels out of 255 with surface lights enabled on
the candidate. Enabling the fresh grid then added 3.24 levels, compared
with 0.26 on the baseline. The fixed area 10 floor-adjacent probe
sample rose from roughly 0.018 to 0.206 mean RGB irradiance. The test
refresh also enabled triangle and placed-model occlusion for retained
lights, so the within-candidate surface toggle is the local direct-light
check. Map-wide brightness and performance remain unmeasured.

The cross-area follow-up treats portal splits as divisions within open
space. Native solid leaves and source occluders still constrain the
projector. The strict fit records the render areas it reaches. The
one-unit receiver margin can enter solid, with the strict fit's area
set preventing that margin from reaching through a thin wall into a
new area. Fixtures cover an unobstructed portal, a receiver wall beyond
the portal, and a thin solid separator.

On Kejim Post, the refresh produced identical point and projector
definitions after normalizing the output name. All 405 surface
projector bounds match the one-unit baseline, including the nine
corridor fixtures. The shadowOpt 1 PROC is byte-identical. The
cross-area behavior is demonstrated by the fixtures, and it yields
no lighting-layout change for this Kejim export.


### Reloading live map lights

Run `r_reloadMapLights` in single-player to apply the current map's light
bounds, shadow settings, and authored material to its live light entities.
Pass an entity name to refresh one light. The command keeps the current
intensity, on/off state, fades, and gameplay material overrides. It drops
the refreshed lights' compiled shadow volumes so the renderer can generate
shadows for the current bounds. The baked light grid and map geometry stay
as loaded.

In the pre-fix Kejim `qs` save, the command refreshed 706 lights with no
rejections. Matched 1080p corridor captures show the restored projector
footprints while preserving the saved encounter state.

### Retail Kejim static model ownership

Kejim Post contains nine compile-time `misc_model` placements of
`models/map_objects/cairn/cargo_sm.md3` (#686–690 and #1631–1634). Kejim
Base contains one compile-time `misc_model` placement of
`models/map_objects/kejim/crate_04.md3` (#253). Neither map contains a
`misc_model_static` entity.

The audit decoded each retail MD3 and matched its transformed vertices and
triangle vertex sets to the same material in BSP model 0. Material names
were compared without the image extension. All 594 Post triangles and all
126 Base triangles matched. The maximum vertex error was 0.000136 units.
Outcast's `SP_misc_model` frees these entities at runtime. Their geometry
is compiled into the world, and the class contributes no separate runtime
collision. Export their existing BSP surfaces and preserve the map's
existing brush collision.

For a future separately emitted static placement, first establish that its
rendered geometry is absent from world model 0. Bind the source entity,
material and transform to the native render entity before admitting it to
the projector trace. Give it collision only when the source class has
collision, and use its authored bounds or a separately verified hull.
Kejim's ammo racks, weapon racks, cargo and breakables have gameplay
behavior and stay outside this immutable occluder path.

## Kejim rotating camera timing

The [15-area pose manifest](jkx-kejim-inline-area-sweep-views.json) binds the
views to the rebuilt inline Kejim Post PROC. The windowed Release OpenGL
tests used 1920×1080, 8× MSAA, SMAA medium, stencil shadows, and uncapped
presentation. Each row summarizes 128 consecutive engine CPU frame samples
after 120 warm-up frames. Visible lights are a snapshot before rotation.
Grid preload was requested, but the logs do not establish that the pack loaded.

| Area | Mean CPU ms | P95 ms | P99 ms | Visible lights |
| ---: | ---: | ---: | ---: | ---: |
| 0 | 2.58 | 3.47 | 3.71 | 87 |
| 1 | 2.59 | 2.90 | 3.07 | 2 |
| 2 | 1.28 | 1.48 | 1.57 | 0 |
| 3 | 6.41 | 9.51 | 13.63 | 47 |
| 4 | 14.57 | 16.70 | 18.92 | 69 |
| 5 | 2.87 | 4.07 | 4.39 | 23 |
| 6 | 3.66 | 5.44 | 6.28 | 24 |
| 7 | 6.79 | 10.45 | 11.62 | 28 |
| 8 | 12.44 | 26.25 | 29.95 | 11 |
| 9 | 5.00 | 7.45 | 12.88 | 12 |
| 10 | 20.51 | 22.94 | 26.33 | 59 |
| 11 | 14.45 | 16.18 | 16.76 | 51 |
| 12 | 1.33 | 1.51 | 1.55 | 0 |
| 13 | 10.88 | 11.90 | 12.68 | 22 |
| 14 | 2.05 | 2.25 | 2.38 | 1 |

The first process aborted during area 10 warm-up with the Windows
`OPENQ4_ABORT` status. The same pose completed in the second process, which
covered areas 10–14. No matching crash dump identified the abort site.
The engine timings in that table span those two processes.

A separate Release startup probe confirmed packed grid loading for
`maps/q3convert/q3_kejim_inline_world` with settings hash `0x83a8f076`,
45/45 chunks and 15/15 resident areas. That probe did not measure frame times.
Use `--require-grid` when generating the sweep CFG and reading its log to
require the same map-specific preload evidence in the timing process.

A later windowed Release OpenGL run completed all 15 poses in one process
with the same AA and shadow settings. The timing log verified packed grid
loading and 15/15 resident areas. Each pose again has 128 consecutive
engine CPU samples after a 120-frame warm-up.

| Area | Mean CPU ms | P95 ms | P99 ms | Visible lights |
| ---: | ---: | ---: | ---: | ---: |
| 0 | 1.87 | 2.07 | 2.21 | 87 |
| 1 | 2.62 | 2.73 | 2.75 | 2 |
| 2 | 1.29 | 1.34 | 1.36 | 0 |
| 3 | 5.73 | 7.01 | 7.11 | 47 |
| 4 | 13.28 | 15.42 | 15.51 | 70 |
| 5 | 3.28 | 3.50 | 3.62 | 16 |
| 6 | 3.10 | 3.16 | 3.20 | 24 |
| 7 | 6.78 | 7.09 | 7.27 | 29 |
| 8 | 11.33 | 12.94 | 13.76 | 11 |
| 9 | 4.70 | 4.82 | 4.85 | 13 |
| 10 | 20.15 | 21.88 | 22.02 | 52 |
| 11 | 13.93 | 14.91 | 15.11 | 67 |
| 12 | 1.34 | 1.43 | 1.44 | 0 |
| 13 | 11.04 | 11.64 | 11.80 | 21 |
| 14 | 2.04 | 2.16 | 2.18 | 1 |

The mean CPU frame time exceeded the 8.33 ms budget in areas 4, 8, 10,
11 and 13. Area 10 was slowest at 49.6 CPU-derived FPS. PresentMon 2.5.1
issued a privilege warning and produced no CSV for the isolated process,
so displayed frame rate and GPU-active time remain unqualified. The local
timing log SHA-256 is
`6a21c2466cc2948b6f119bc500666b89f20980bfd544461a602bdffdb7b7d050`.

## Spotlight and color protection, 18 November 2026

`GroupAuthoredLights` now excludes authored spotlights from both parent and
child selection. Point lights can become sublights only when their authored
RGB, normalized by the largest channel, matches the parent's within 1e-5 per
channel. Brightness, scale and uniformly scaled RGB do not change that hue
comparison. Existing scripted, disabled and subtractive-source protections
remain intact. No light is physically moved by this grouping operation.

Native fixtures verify overlapping white lights with different brightness,
independent red/green lights, same-hue red grouping and protected spotlights.
Existing retained-light fixtures now expect two point sublights rather than
five point/projected sublights. The native RBSP suite passed.

Runtime verification also exposed stale literal name lengths in `LightGroups.h`
after the prior identifier refactor. Exact canonical `sublight_fit`,
`bake_point` and `live_direct` leaf recognition now uses each literal's actual
size. The native advanced-lighting suite passed with current canonical surface
names; no old-name aliases were added.

The native lighting-only refresh was applied to both staged Kejim maps. It
verified identical retained-light IDs and exact numerical light parameters,
plus unchanged non-retained map content and gameplay companions. Subgroup
counts changed from 264 to 231 out of 301 retained Post lights, and from 350
to 295 out of 385 Base lights. Twenty-one previously grouped spotlights were
restored in each map; all authored spotlights are now independent. Rebuilding
the same-color hierarchy can also select previously independent point lights
as children, so the net count change differs from the restored-light count.

Only the two MAP files and their campaign receipt changed. Existing PROC,
collision, navigation and packed grids were reused because light volumes,
shadow flags and all-live illumination inputs stayed unchanged. Both grids
loaded successfully. The fixed hilltop diagnostic, with portals disabled and
NPCs removed, confirms 449 visible lights with sublights off and 680 with them
on. The matched 1920x1080 captures were inspected. Screenshot FPS values are
not a new timed benchmark; the earlier minute-long all-live baseline remains
separate evidence.

Release builds, fresh clangd diagnostics and whitespace checks passed. Current
local reports and captures use the existing `.tmp/jkx/light-sweep` and
`test-profiles/light-sweep` locations. The runtime was closed after validation.

### Control-tower red parent identification

The control tower's front red illumination is suppressed by another red light,
not by a white parent. With the requested spotlight/color rule, source light
379 remains independent and red sources 699, 700 and 701 become its sublights.
The normalized authored RGB is (1, 0, 0) for all four, so color protection does
not separate them. Source 379's authored emitter is (-32, 160, 576); its trimmed
volume origin is (-32, 160, 428.5), radius (320, 320, 172.5), and light_center
(0, 0, 147.5). Its exported RGB intensity is (0.333333343, 0, 0).

Isolated runtime captures distinguish light 379 from front light 701: the
parent alone does not reproduce 701's front-panel and floor illumination.
Direct opaque-world segment checks between the four emitters found no BSP
obstruction; a claim that a solid cabin wall alone explains this is unsupported.
The emitters and their trimmed coverage differ, even though their colors match.

A temporary full-containment restriction restored the front lights but also
changed grouping across the entire map. It was rejected by the user and removed
from code, fixtures and staged maps. The active rule remains point-only,
matching normalized RGB, with the original overlap test. There is no tower
exception, forced red light, new brightness value or modified range. The
retained-color subgroup totals are again 231 for Post and 295 for Base.

Both authored entrance projectors 942/943 produce floor footprints when
isolated. The reported right-hand fixture has not yet been conclusively matched
to a source entity. Diagnostic shader/shadow overrides were session-local and
were never published. The same runtime and scratch/profile locations were
reused, and the runtime is closed.

### Surface-projector housing clearance

Surface projectors for configured fixture materials now reuse the halo's
geometry-derived recess and clearance. After ray fitting and widening, only the
start cap advances past the housing aperture. This uses the surface normal and
the fitted cap normal, including rotated fixtures and tilted caps. The virtual
emitter, side planes, far plane, RGB, halo settings and subgroup rules remain
unchanged. Materials without a fixture profile receive no added clearance.
Invalid clearance that would cross the far cap fails conversion explicitly.

Kejim Post surface-only refresh preserved all 405 projector identities and
advanced 245 start caps. Its existing fixture offsets are 4.875 units (107
fixtures) and 8.875 units (138 fixtures), including the 0.875-unit halo clearance.
The 8-unit halo spread is separate. All non-surface-light MAP content and all
other serialized projector parameters compare unchanged. The native compiler
rebuilt precomputed shadows with `shadowOpt 1`; collision and navigation files
were retained. Changed assets replaced the existing canonical staged files.

Matched background 1920x1080 corridor captures confirm removal of the bright
housing rims while retaining visible floor lighting, with 26 submitted lights
in both views. The existing grid was deliberately held fixed for this direct-light
comparison and loaded all 14 areas; no rebake or performance result is claimed.
Native fixtures cover signed axis rotations, tilted caps, aperture clearance,
repeat application, unconfigured materials and rejection without mutation.
Release compilation, native fixtures, fresh clangd diagnostics and whitespace
checks passed. Local before/current captures remain in the existing light-sweep
profile. The runtime was closed after validation.

### Photographed exterior floor lamps (captures 81 and 82)

The photographed freestanding fixtures correspond to source models 940/941,
`models/map_objects/cairn/floorlight.md3`, at (-604,-670,0) and (-605,-101,0).
Their seven source mesh surfaces share three converted material groups; the
housing, luminous faces and additive beam remain visible. The shaders have no
`q3map_surfacelight` directive. Their nearby retained lights 1023/1024 are ordinary
white point lights (light 200, no target), so spotlight grouping protection does
not apply.

1023 is a sublight of 1024 with parent-volume overlap 0.336766094. The authored
emitters are 568 units apart in Y. Parent 1024 has Y radius 452.54834, so its
volume does not reach the other emitter or its immediate floor patch. This is
another example where nonzero volume overlap does not establish replacement
of useful receiver illumination. It is not evidence of a dropped brush or mesh.

A matched background 1920x1080 run at the first fixture, without NPCs and with
the same grid, confirms that enabling sublights restores its local floor,
housing and pole lighting. The photographs are preserved; diagnostic off/on
captures use the existing light-sweep profile. The test toggled the whole
subgroup, so its frame-rate values are not an isolated-light performance result.
No fixture-specific override or additional grouping change was applied.

### Feasibility of model-derived floor-lamp projectors

The point-entity diagnosis does not imply an omnidirectional fixture. The retail
floorlight model has two luminous surfaces (`lights`, `lights01`) and two tapered
additive beam shells (`box01`, `box11`). Both are present in the source MD3 and
converted static model. Each shell contains four side quads. The existing static
MD3 decoder already retains the geometry and transforms needed for extraction.

An offline four-side-plane least-squares analysis finds near-identical mirrored
beams, approximately 42.5 degrees horizontally and 26.4 degrees vertically for a
conservative rectangular envelope of their vertices. At the fixtures' authored
270-degree rotation their inferred axes are approximately (0.8394, +/-0.5247,
-0.1415): forward, splayed to either side and tilted about 8.1 degrees downward.
The fitted side-plane intersection residual is about 1.26 units, so the shell
is not an exact native projector. Lens surface normals tilt down about 16.6
degrees instead; decorative shell shape and optical normal are not identical.
A conservative envelope and runtime inspection must choose the approximation.

This is feasible as a model-profile-driven replacement of the associated
retained point lights, not recovery of missing target metadata. A verified model
profile can identify the luminous faces and beam shells, derive local geometry
once, apply each instance's complete transform and emit two native projectors.
Resolve nearby retained-light association uniquely and report ambiguity; avoid
source entity IDs and map positions as conversion rules. Original source IDs,
RGB/style and source-to-two-head mapping belong in provenance. Do not leave the
original omni active alongside its replacements. Existing projector grouping
protection and shared depth/side ray trimming can be reused.

The shell's near/far axial depths are roughly 22.8/87.7 units from the fitted
apex; these define the visible effect, not an authored illumination range.
Useful range must derive from the retained light's existing radius and scene
occlusion, while intensity allocation across two heads needs calibration.
Neither shader declares q3map_surfacelight. No automatic new emitter, decorative
beam-depth range, full-intensity duplication or 120-degree surface-light widening
should be inferred. This section records feasibility only; no native projector
replacement has been implemented or qualified.

### Implemented model-shaped floor-lamp projectors

`jkxQ3Convert --namespace jk2 fixture-refresh <BSP> <input stem> <output stem>
<retail base>` now replaces supported fixture omnis without rewriting world,
collision, actors or campaign scripts. The Kejim refresh helper runs this native
phase after surface fitting and before final shadow compilation/grid baking.
Its explicit asset profile identifies `models/map_objects/cairn/floorlight.md3`
and the two `minelamp_on` beam shells. The model is decoded once per operation;
instance scale and the same complete rotation used by static-model export are
applied before fitting. No map positions or numbered entity exceptions select
lights. Association requires a unique nearby forward-facing, untargeted,
unscripted retained source; ambiguity or a reused source fails publication.

Each shell's four side planes determine a least-squares virtual apex. The near
ring supplies its roll and aperture, and all eight corners bound the rectangular
native projector. Non-projective shell residuals remain reported. Existing world
ray depth fitting and native-area side fitting constrain the final volumes.
Original luminous-face/beam artwork is unchanged.

Distance uses the Q3/Raven compiler envelope: `photons = light * 7500`, inverse
square by default, minimum attenuation distance 16, and a one-lightmap-unit
cutoff. Linear sources use `photons / 8000 - distance`. JK2's own light entity
documentation specifies inverse-square versus linear flags and brightness-only
`scale`. The installed Raven sof2map binary contains both the 7500 coefficient
and 1/8000 constant. The corresponding public compiler equations are in
[id Software's q3map light.c](https://github.com/id-Software/Quake-III-Arena/blob/master/q3map/light.c).
This is an explicit native conversion, not proof of the original retail bake's
command-line settings or exposure. For `light 200`, the initial distance is
1224.74487 units, independent of brightness scale and head count, before ray
trimming. It is not the previous 452.548-unit Q4-radius approximation or the
roughly 88-unit decorative beam length.

Native brightness is preserved as the retained time-zero RGB divided between
two heads. Generated falloff normalizes the source attenuation at the authored
point's displacement from the model-derived emitter; an angular correction
texture accounts for off-axis distance. These are bounded 8-bit native light
textures, not a renderer change. An initial direct lightmap-byte-to-Q4 brightness
mapping was visually too dim and was superseded. Splitting brightness does not
shrink the distance envelope. Exact JK2 baked exposure is not claimed.

Kejim Post has three instances of this profile (source models 940, 941, 1015),
associated with source lights 1023, 1024, 1016. Three retained point lights become
six protected, shadow-casting projectors. The 301 source identities remain in
provenance, with 304 native retained-light entities after the split. Retained
spotlights increase from 22 to 28; the 405 surface projectors are unchanged,
for 433 projectors in total. Seventeen former sublights whose omni parent was
replaced are released without changing their numerical light parameters: a
projector cannot continue representing its former omni children. Other grouping
relationships and the default disabled sublight setting remain unchanged.

The MAP splice preserves all non-light bytes; scripts and entity provenance
compare byte-for-byte, and collision/navigation are retained. Native `dmap
shadowOpt 1` rebuilt shadows. The refreshed grid uses the same 14 areas, 4729
probes and 2335 valid probes, with `size64 samples64 blends1 bounce1 limit585
grid (64 64 128)`. Background 1080p checks remove NPCs, use the quiet test
configuration, keep sublights off and load every grid area. Captures and compact
native reports remain in the existing light-sweep locations. No frame-rate
qualification is inferred from screenshot counters.

Native fixtures cover beam/apex recovery, transformed poses, inverse-square
and linear distance, brightness/head-count range independence, malformed indices,
work/memory limits and cancellation. Release build, fresh clangd diagnostics,
Python syntax and whitespace checks pass. Saves are preserved; a fresh map load
is required to instantiate additional heads absent from an older save. Changes
remain unstaged and uncommitted.

Final capture note: the two photographed fixtures are present and the replacement
projectors are submitted with sublights disabled. Their floor response remains
subtle at the preserved native intensity; matching original JK2 exposure remains
an open visual-quality gate. No global gain or ambient boost was introduced.

### Matched OpenJK2 comparison: projector visual gate failed

A subsequent user-requested comparison captured both photographed floor lamps
and a wider view in muted OpenJK2 and the current staged JKX. Eye positions and
yaw match, pitch is zero, both render 1920x1080 with a 90-degree 4:3 base FOV
adapted to 16:9. OpenJK2 sound initialization is disabled; logos and the opening
camera are skipped. The existing gallery reference and light-sweep profiles are
reused. The retained camera log confirms reference eyes (-150,-1050,160),
(-150,-450,180) and (-180,-1050,230). Reference NPCs remain outside or partly in
the wider scene; this is a visual comparison, not a performance benchmark.

The reference has clear pools on the floor in front of both fixtures. JKX lacks
those pools and is darker overall. The replacement cannot be accepted as merely
subtle illumination: eight floor samples along the first fixture's central row
from x=-604 through x=0 at y=-670,z=0 are outside both native projectors. The
model's splayed decorative beam shells do not describe the actual baked floor
illumination. This coverage error is independent of a global brightness gain;
raising intensity cannot illuminate receivers outside the volumes. Other scene
lighting differences also remain, so a whole-image brightness difference is not
attributed solely to the six replacements.

Matched side-by-side images and the numerical coverage diagnostic are retained
under the existing capture-review directory. This comparison changes no scene,
material, grid or engine code. The current model-only footprint approach fails
the visual gate; subsequent fitting must account for useful source-lit receiver
coverage rather than treating decorative shells as sufficient optical evidence.
Both runtimes are closed. No commit or Git staging was performed.


### JKX enhancement: tunable model-fixture lighting

The subsequent direction deliberately replaces JK2 exposure matching with a
consistent native fixture profile. `FindModelLightSettings` in `Q3Lights.cpp`
is the shared configuration table, parallel to the surface-light table. Its
floorlight profile identifies the model, beam and lens materials, head count,
point-association search distance, maximum range, half cone angle, per-head
RGB/intensity, shadow setting and pulse frequency/fraction/phase. Unknown models
receive no replacement. All three Kejim Post instances use the same profile;
source brightness, scale and point-to-model displacement are provenance rather
than inputs to their new intensity/falloff. Authored off-state is preserved.

Initial values: two white heads, intensity 1 per head, 1024-unit untrimmed reach,
30-degree half-angle (60-degree full cone), shadows enabled, 256-unit association
search. Geometry still supplies each head's orientation and aperture; the profile
sets cone spread and the maximum reach before shared ray/area clipping. Each
instance can therefore have a different clipped volume in its local surroundings.
Falloff is a smooth quadratic depth envelope times a quadratic circular projected
footprint. The earlier source inverse-square range/brightness experiment is
superseded; its unused attenuation helpers and fixtures were removed. Nearby
point association remains the guarded inference described above, followed by
replacement of the exact source entity ID. This does not replace arbitrary
neighbouring lights or alter the accepted surface-light layout.

Retail `assets0.pk3`, `shaders/models.shader` defines the lens glow as
`rgbGen wave sin 0.5 0.005 0 50` for `models/map_objects/cairn/lightfaces`.
It gives 50 cycles/second with a relative amplitude of 0.005/0.5 = 1 percent.
The decorative `minelamp_on` beam is also 50 Hz but has 10-percent relative
amplitude (`sin 0.5 0.05 0 50`). The native light uses the lens timing:
`parmN * (1 + 0.01 * sinTable[time * 50])`, evaluated by the existing renderer
material system, with matching phase zero. No per-frame game event is introduced.
The existing visible model glow is preserved, rather than being multiplied by
the pulse a second time. Native fixtures verify period, amplitude, rotation,
profile lookup, fixed reach/spread and rejection without projector mutation.

Release/native RBSP checks and fresh clangd diagnostics pass. A lighting-only
refresh converted three source identities to six heads, rebuilt native shadows
with `shadowOpt 1`, and published only changed files into `.install/jkx`. All
other MAP content compares unchanged modulo whitespace, and campaign scripts,
collision and navigation were preserved. Matched background 1920x1080 quiet
captures without NPCs confirm native direct illumination and occluder shadows;
separate direct-off/on captures isolate the new heads. Native diagnostics submit
all six light materials, without fixture-material or expression-parser errors.
A static screenshot cannot establish perceived 50 Hz flicker; the expression
and numerical fixtures establish its configured timing.

The existing 14-area grid loads but remains fixed from the previous fixture
bake; indirect lighting has not been requalified for this changed profile.
Captures and compact reports reuse the existing light-sweep locations. No FPS
claim is made. The runtime is closed, saves are preserved, scratch asset copies
were removed after publication, and enhancement changes remain unstaged and
uncommitted.


### Model lamp clearance and lens projection mask

User captures 85/87 showed abrupt lighting bands from the new fixture lights.
Matched background captures with `r_shadows 0` removed the bands. Hiding only
models 940/941/1015 also removed them with shadows enabled. The decorative beam
material already exports translucent/additive `noShadows`, so its brightness
wave is not the blocker. Opaque housing/lens geometry occluded the virtual apex.
These diagnostics changed only the isolated test session.

The native converter now advances each emitter beyond the foremost solid model
vertex along its head axis, plus the profile's `emitterClearance` (initially one
unit). Decorative beam shells are excluded. Projection starts are rebuilt in
the corrected emitter frame, before ordinary depth/side fitting. No caster or
renderer shadow algorithm was disabled. Kejim's two heads advance 36.6708 and
36.9618 units; the rotated third instance produces the same values within float
precision. Head directions, 1024-unit maximum reach, 60-degree cone settings,
base RGB, shadow flags and 50 Hz / 1% pulse remain the profile defaults.

`maskImage` selects the original `models/map_objects/cairn/lightfacesglow` image.
Its effective archive payload SHA-256 is
`b0232a77230b172a8f6eabfdb988ac1c0b51d9e17c294e0a72ec80187ad850b9`.
The source has bright lens panels and dark dividers. The matching lens mesh is
selected per head; triangle UV interpolation maps the luminance pattern to the
native XY projection. This preserves rotations and asymmetric lens geometry
instead of assuming that source texture axes match world axes. Bilinear samples,
peak normalization, configurable `maskContrast` (initially one) and the existing
soft radial falloff produce the generated 256x256 native mask. The final fitted
projector frame is used so trimming cannot arbitrarily slide the pattern. The
mask is derived locally from retail content; no new hand-made mask was needed
in `jkx.pk4`. Work/cancellation and image decoding use existing bounded paths.

Native fixtures cover housing clearance, lens selection, UV center/orientation,
outside-aperture rejection, exhausted work and cancellation. Release/RBSP checks
pass; fresh clangd diagnostics report no errors or warnings in the changed
lighting/converter units. The lighting-only refresh replaced only the six
fixture-light entities and their masks/report, and rebuilt native precomputed
shadows. Geometry, scripts, other light entities and gameplay companions compare
unchanged. Changed files replace the stable `.install/jkx` content, and published
scratch duplicates are removed. Native 1080p captures at 85/87 confirm removal
of the former broad housing-shadow bands with shadows enabled; the new patterned
light remains visible. Baseline/final captures are retained in the existing
light-sweep/capture-review directories. No FPS qualification is inferred.

The grid is intentionally still the prior 14-area bake, not a rebake of these
new masks/positions. On the next bake the lights and their mask participate in
probe capture. `RenderWorld_lightgrid.cpp` copies `tr.primaryRenderView` once and
changes origin/axis for the probe faces, keeping its time fixed. Thus the grid
records one pulse phase, not animated indirect illumination or a temporal mean.
The direct light continues its native material animation during ordinary play.
No runtime was left running and changes remain unstaged/uncommitted.


### Pulse strength adjustment

The model-fixture profile now enhances the 50 Hz modulation from authored
relative +/-1% to +/-5% (0.95-1.05 multiplier, mean one). Only the six native
light-material wave amplitudes change; lens art, geometry, bounds, masks,
base colors and shadows remain fixed. The shared table drives future refreshes
and the current staged material/report were updated in place. Native pulse
extrema/period fixtures pass. The grid was not rebaked; existing captures still
document the same projection geometry, not the stronger temporal modulation.


### Wall-mounted twin-head fixtures

Capture 86 identifies `models/map_objects/cairn/light.md3`, the wall-mounted
variant of the floorlight. The installed effective JK2 BSP entity inventory is:

| Map | Wall-mounted | Floor-mounted |
| --- | ---: | ---: |
| cairn_assembly | 2 | 24 |
| cairn_bay | 30 | 0 |
| cairn_dock1 | 17 | 32 |
| kejim_post | 5 | 3 |

Only Kejim Post is refreshed in this increment. The native per-model profile
also recognizes the wall model for future explicit fixture-refresh operations;
the campaign helper's presence check recognizes both variants. Other models,
Cairn scenes and JK3 are not regenerated by this work.

Post wall-model associations are 261 -> light 716; 1027 -> 1029; 1028 -> 209;
1065 -> 1064; and 1067 -> 1066. These are report evidence, not converter exceptions.
The same guarded nearest-forward point association selects them, and the
original point entities are replaced by two protected projectors apiece. No
original direct point remains alongside its replacements. The original source
identity labels remain. The wall model has different head geometry/directions
but shares the lens texture/UV-mask process and 50 Hz / +/-5% modulation. The
solid-geometry clearance advances its heads 19.1639 and 18.8379 units from their
virtual apex, including one unit of clearance. Range is 1024, full cone 60 degrees
and final intensity one per head, in a separate tunable profile row.

The authored wall beam shells deviate from a common apex by about 1.647 units
at a 14.07-unit aperture depth. Their explicit profile residual allowance is
15 percent, while the floor model retains its 10-percent limit. Reconstruction
still rejects degenerate geometry and larger errors; the native profile owns
this tolerance instead of globally weakening geometric validation.

Refreshing several selected lights exposed an ordering issue: a selected child
could be released as another selected light's old sublight before its own
replacement was found. The native splice now resolves replacement identity
first and only releases unselected children afterward. Real-map conversion
qualifies all eight identities and sixteen heads. Four additional old sublights
of the new wall parents are released without changing their numerical values.
The scene has 309 native retained-light entities for 301 original source lights,
38 retained projectors and 405 unchanged surface projectors (443 total).

All non-light MAP content, campaign scripts, collision and navigation are
preserved. Floor-fixture light parameters/masks remain unchanged. Native
`shadowOpt 1` shadows were regenerated for the added volumes. The grid remains
the previous bake. Release/native RBSP checks and fresh converter/lighting
clangd diagnostics pass. Background windowed 1080p checks remove NPCs and inspect
entrance, lower and rotated fixtures. All sixteen native head materials are
submitted, without new fixture-material or expression errors. These diagnostic
poses are test inputs and do not qualify normal mission traversal.

An initial doorway image suggested excessive wall-light brightness; isolation
showed its saturated floor patch remains with both new heads off. The temporary
quarter-intensity experiment was therefore reversed; no unrelated light was
changed to conceal that separate hotspot. Direct-off/on evidence, source
inventory and final captures reuse the existing light-sweep locations. Published
scratch duplicates were removed, saves preserved and runtime closed. Changes
remain unstaged/uncommitted.


### Current wall/floor fixture grid rebake

The user's brightness-only clarification preserves each model's aiming and
mount orientation. Both wall and standing profiles already match at per-head
RGB (1,1,1), intensity one, 50 Hz and +/-5% modulation. The staging preflight
asserts matching settings for all eight fixtures; no MAP, PROC, script,
collision or fixture-report bytes change during this rebake.

The current Post scene was rebaked in the existing converter-scratch profile
with `size64 samples64 blends1 bounce1 limit585 grid (64 64 128)`. All light
groups were available to capture, including the sixteen replacement heads and
all source surface lights; old live point entities remain replaced. NPCs and
transient actors were removed through the established bake filter/test helper.
The baker finished in 64.76 seconds: 14/14 areas, 4729 total probes, 2335 valid,
2394 invalid and 1280 relocated valid probes. Total count stays below 8192.
This replaces the old grid rather than layering another indirect solution.

The current MAP SHA-256 is
`03fbf58083c20c4121ce075e1bda07dc5a9ad3a07e3d579c0cd3ba7bbd8bdf64`.
Grid metadata SHA-256 is
`3257550cba293e1304813b084185f35b6d0d5c3c1fbbd5b38e8e0e007e8737ca`;
packed grid SHA-256 is
`2139745b1f22903fae152f23bb2dbf96da92eff1a4d1aa1c6f69fab35362ca44`.
Both are published into the stable `.install/jkx/maps/jk2` scene and campaign
identities are refreshed. Duplicate packed/metadata scratch outputs were removed
after identity checks. No runtime scene, save or capture was replaced by a new
test directory.

A fresh background 1920x1080 run loads all fourteen areas from the published
grid. Standing-lamp and wall-lamp captures were inspected, with no fatal/map-load
errors. The saturated doorway patch remains after the fresh bake and when the
new wall heads are switched off; stale old fixture-grid illumination does not
explain it. No unrelated direct light was altered. General lighting coverage
and performance gates are not closed by this rebake. The runtime is closed and
all authored changes remain unstaged/uncommitted.


### Doorway hotspot isolated to retained spotlights 942/943

A post-rebake bounds investigation identifies the authored pair 942/943 at the
wall fixture, separate from the replaced point 716. Retail records have
`light 600`, `radius 32`, origins (212,340,160)/(236,340,160), and explicit targets
`doorlight1` at (208,396,-8) and `doorlight2` at (240,396,-8). Their native RGB
is (2,2,2) per light. The new fixture operation replaced point 716 with masked
heads but excluded authored spotlights from proximity association, leaving
these two existing lights in addition to that new pair.

Fresh diagnostic handles are 221/222, verified against source-name receipts.
Isolated `r_singleLight` / `r_showLights 3` captures show both volumes falling
on the saturated doorway patch. Switching only 942/943 off removes that patch,
with the new model heads and current grid still enabled. This establishes a
live-light cause rather than stale grid residue. All overrides were isolated
and reverted by closing the test runtime; no scene/light settings were changed.

Frustum-derived world AABBs (not a geometric overlap-volume estimate):

| Source | Minimum XYZ | Maximum XYZ | Span XYZ |
| --- | --- | --- | --- |
| 942 | 171.231, 340, -9 | 240.537, 434.803, 160 | 69.306, 94.803, 169 |
| 943 | 207.463, 340, -9 | 276.769, 434.803, 160 | 69.306, 94.803, 169 |

The next correction must account for already-authored head spotlights when
associating a model profile, rather than treating replacement of a nearby point
as the complete fixture conversion. Do not remove unrelated lights by position
or add a numbered source exception. This investigation records the issue;
source association policy and the accepted lighting outputs remain unchanged.
Native captures and compact bounds data are local in the established light-sweep
and capture-review directories. No runtime is left running.


### Installed JK2 fixture/spotlight association audit

Before changing any replacement policy, the source audit checks all 113 instances
of the two supported MD3 models across the effective installed JK2 BSPs: 59
standing `floorlight.md3` and 54 mounted `light.md3`. Model frame-zero lens centers
are transformed using each entity's angles and scale. Targeted light origins
are assigned to the uniquely closest lens within 64 world units; target names
are resolved case-insensitively, and aim vectors, distance, source brightness,
scale, cone radius and flags are recorded. This is geometric/provenance evidence,
not an authored ownership link or permission to delete every nearby light.

| Map | Standing fixtures | Wall fixtures | Wall fixtures with complete resolved pairs | Other nearby unresolved references |
| --- | ---: | ---: | ---: | ---: |
| cairn_assembly | 24 | 2 | 2 | 0 |
| cairn_bay | 0 | 30 | 3 | 2 |
| cairn_dock1 | 32 | 17 | 1 | 0 |
| kejim_post | 3 | 5 | 1 | 0 |

No standing fixture has a nearby targeted spotlight. The nearest targeted-light
origin to any standing lens in each applicable map is 479.55 units in Assembly,
464.51 in Dock1 and 448.10 in Post, well beyond the 64-unit association radius.
The seven resolved mounted pairs comprise fourteen source spotlights. Their
origins are 6.11-42.02 units from their closest lens, with no nearest-head ties.
Authored aiming differs from the decorative/model head normals; this audit does
not force those vectors to match or alter the accepted model-derived directions.

Resolved pairs (fixture -> head light IDs): Assembly 815 -> 819/817 and
821 -> 825/823; Bay 628 -> 491/493, 629 -> 495/497 and 630 -> 499/501;
Dock1 659 -> 661/663; Post 261 -> 942/943. Assembly/Dock1 records use authored
light 2000, radius 64. Bay pairs use light 200, scale 3, radius 64. Post uses
light 600, radius 32. Those differing strengths are evidence only; no lighting
settings were changed by this audit.

Bay fixtures 622 and 626 each have one nearby target-bearing light, 1837 and
1835 respectively, about 55.02 units from the nearest lens. Targets `t549` and
`t547` are absent from the effective BSP entity list, including case-insensitive
lookup. Their aiming/cone cannot be qualified; they remain explicitly unresolved,
not classified as complete spotlight pairs. The other 45 mounted fixtures have
no nearby targeted-light origins.

For current Post content this isolates the duplicate-head issue to model 261.
Standing models 940/941/1015 and mounted models 1027/1028/1065/1067 have no such
source spotlight pairs; their nearby original point lights are separately
recorded. The reusable report retains every fixture/head, candidate, target
resolution, transformed pose, source entity-lump SHA-256 and model hash under
`.tmp/jkx/light-sweep/authored-fixture-spot-audit.json`. No converter/runtime
lighting, grid or game process was changed for this source-only audit.


### Explicit per-map fixture light removals (2026-11-18)

The user-selected map exception table now lives in `Q3Lights.cpp`, exposed by
`FindMapLightRemovals`. This supersedes the earlier investigation-only decision
not to add source exceptions. The first entry is `jk2/kejim_post`, pinned to BSP
SHA-256 `7758dd300182c96fc99bba3aa65ef2fba48daacf77d10a66af3c98429725fa48`.
It lists source lights 942 (`doorlight1`) and 943 (`doorlight2`), with fixture 261
as their required replacement. The fixture refresh validates the source hash,
light class, target and replacement presence before removing their native
entities. Unknown maps have no removals. Selection uses explicit source IDs,
not proximity or world coordinates; ordinary scenes without the replacement
fixture refresh are unchanged. Each removal and its reason appear in the
fixture report. No other installed-map exceptions were added.

The native refresh removed exactly two entities, leaving 307 retained-light
entities and all 16 masked fixture heads. Native shadow compilation and the
matching grid rebake completed: 14 areas, 4729 probes, 2335 valid / 2394 invalid,
using `size64 samples64 blends1 bounce1 limit585 grid (64 64 128)`.
The current hashes are recorded locally in
`.tmp/jkx/light-sweep/current-fixture-grid-report.json` and the staged campaign
manifest. No geometry, collision or script changes were needed.

Native RBSP tests pass, and fresh clangd diagnostics for Q3Lights.cpp and
Q3Convert.cpp contain no diagnostics. A background quiet windowed 1080p load
confirmed all 14 grids loaded. The matched doorway capture no longer has the
bright rectangle caused by the two authored spots; the doorway remains dark,
so this is duplicate-light removal evidence rather than a general illumination
quality claim. The standing and wall captures remain in the existing light-sweep
profile as `rebaked-grid-standing.png` and `rebaked-grid-wall.png`. The runtime
is closed. Authored changes remain uncommitted and unstaged.


### Rectangular brush-panel fixture profile (#90/#92, 2026-11-19)

The ceiling lamps are BSP brush faces using the image-only material
`textures/impdetention/deathconlight`, not MD3 models or authored surface emitters.
Four source faces already have nearby targeted lights: 4997 -> 445, 5022 -> 448,
5057 -> 454, and 5082 -> 451. Their 48-by-about-65.97-unit faces tilt about
14 degrees. Original source lights use `light 1000`, target radius 256 and
spawnflags 2, with their origins eight units beneath the panel center. The
small neighboring point fills 443/446/449/452 are retained unchanged.

`FindSurfaceFixtureSettings` supplies the adjustable enhancement profile: nominal
60-degree short-axis cone, rectangular aspect, white RGB gain 1, maximum depth
1024, one-unit near-cap clearance, shadows, no added pulse. The gain is an
explicit native enhancement setting, replacing the older retained-light native
brightness approximation for these four sources. The projector apex is behind
the panel; its start plane is one unit in front. Depth and side constraints use
the shared existing ray/area fitting. FixtureLensUv now permits independent
axis tangents, retaining the rectangle and arbitrary rotation through trimming.

The mask is generated from the original JPEG (SHA-256
`f80d6ac6c476fabb72062445b15b9294f0f2c64ea58ed3e960e32834b8d5d5e0`),
using the face's authored, repeated UVs, normalized luminance and a soft
rectangular edge envelope. No new hand-painted or runtime shader asset is
needed. Other uses of this texture remain decorative unless a uniquely nearby,
forward-facing, unprotected authored spotlight is resolved. Ambiguous ownership
fails explicitly; no numbered map positions or light IDs are hardcoded in the
new converter path.

The existing fixture refresh now reports 12 replaced source lights and 20 heads
(eight twin-head model fixtures plus four rectangular brush fixtures). No lights
were added: native retained-entity count remains 307. Source scripts, collision
and all non-light map content are preserved. Matching `shadowOpt 1` compilation
and a fresh grid bake completed in the same staging tree: 14 areas, 4729 probes,
2335 valid / 2394 invalid, preset `size64 samples64 blends1 bounce1 limit585
grid (64 64 128)`. The mask's rectangular edge envelope was corrected before
final qualification; an earlier circular-envelope bake was superseded in place.

Native fixtures cover rectangle orientation, independent aspect/UV sampling,
apex/start placement, nonplanar and invalid-index rejection, work/memory limits
and cancellation. Release build, native RBSP fixtures and fresh converter clangd
checks pass. A quiet background windowed 1080p check exactly reproduces #92's
camera. `r_singleLight` identifies source 454, and `r_showLights 3` shows its
volume opening at the tilted panel. The room view has readable floor and wall
detail rather than the reported white wash. All 14 grids preload. This is visual
qualification, not an FPS benchmark. Runtime is closed; interactive saves and
captures are preserved.

Local evidence uses the existing light-sweep profile: `rectangular-fixture-92.png`,
`rectangular-fixture-92-volume.png`, `rectangular-fixture-room.png`, and
`rectangular-fixture-check.log`. The reusable light-sweep directory holds the
source-ray and native-volume reports and current grid hashes. Published scratch
duplicates were removed after hash verification. All authored changes remain
uncommitted and unstaged.

### Flatwhite rectangular emission masks

The converter projects the fitted geometry of `textures/kejim/flatwhite`
onto the light texture, insets the white rectangle by three percent per side,
and blurs its edge with a two-texel Gaussian. The outer texel stays black.
Fixtures with the same rectangle in projection space reuse its cached
coverage. The converter multiplies that coverage into each light's existing
XY attenuation. Depth falloff, projector placement and fixture halo are
preserved.

### Shared emission-mask profiles (2026-11-19 experiment)

`FindEmissionMaskSettings` in `Q3Lights.cpp` holds material-keyed profiles with
separate source-image selection, black/white luminance levels and exponent.
`textures/impdetention/light_white` uses its visible image because its retail
shader has no separate glow image. Values <= 0.40 become exactly black, values
>= 0.50 become white, with smoothstep and configurable exponent between them.
Alpha gates emission. Before filtering, gray housing and dark dividers are zero.
The profile now applies a separable normalized Gaussian after thresholding:
`blurSigma = 1.25` source-mask texels, with a three-sigma kernel. Zero disables
filtering; allowed sigma is bounded to 0-4. Sampling wraps both axes to preserve
UV-repeat seams. Soft transitions extend into adjacent dark texels as a blur
should; the broad frame remains dark. This does not add a runtime blur pass.

```text
jkxQ3Convert "emission-mask" "<retail GameData/base>" "textures/impdetention/light_white" "textures/jk2/experiments/white_panel_emission.tga"
```

Quote the hyphenated operation in CFG files. The native command refuses existing
or invalid output paths, respects archive precedence, bounds decoding and work,
supports cancellation, and publishes a grayscale RGBA TGA atomically in one image
write. Ordinary surface conversion and surface refresh also apply the
material profile when they export attenuation ramps. They decode the shared
mask once per scene, fit a projector-to-diffuse UV transform at the emitting
plane, and reject inconsistent planar UVs with the source surface number. The
fit preserves repeat count, offsets and orientation, including mirrored UVs.
Projector geometry and color remain governed by the existing surface-light
profile.

Native fixtures cover profile selection, thresholds, soft edges, invalid ranges,
malformed RGBA, memory/work limits and cancellation. Kejim Post face 4803 was
checked in background windowed 1080p using the existing light-sweep profile,
source RGB, projector dimensions, depth ramp, and grid. Its source UVs repeat
16x2. The initial 0.55/0.90 profile was too circular. The more tolerant 0.40/0.50
profile retains the rectangular panel corners while suppressing its dark frame.
Pre-filter pixel checks verify that source pixels under the cutoff emit zero.
Native filter fixtures additionally cover wrap symmetry, normalized energy,
constant white images, scratch memory/work reservation and bounded sigma. The floor and far wall show separate bright lens
shapes in `panel-emission-corridor.png`. Reproduction and pixel report are local
under `.tmp/jkx/light-sweep/`.

Direct native repeating sampling spilled on receiver triangles crossing the
aperture and replaced the original XY falloff. The finite composition experiment
now fixes both issues: source-mask tiling is evaluated offline through the
authored UV transform, multiplied into the original native XY ramp, and published
with a black outer texel border. The material uses `zeroclamp` without a runtime
texture transform. The shared source mask remains reusable; the runtime
projection image is specific to the light aperture. No renderer changes.

The optional finite projection form is:

```text
jkxQ3Convert "emission-mask" "<retail base>" "<source material>" "textures/output.tga" "lights/existing_xy.tga" "uS uT uOffset vS vT vOffset"
```

The coefficient list is parsed with idLexer. Native fixtures cover finite black
borders, preservation of ramp intensity, two repeated rows, dimensions, bounded
coefficients, work, memory and cancellation. Kejim face 4803 was recaptured at
the same corridor camera; the diagonal wall split and extra repeat are absent.
Native/prototype output agrees to at most one byte. Captures and the detailed
report remain local (`panel-finite-native-corridor.png`, `finite-panel-result.json`).
The manual probes restored the ordinary staged material byte-for-byte. The
subsequent automatic surface refresh generated all 146 Kejim Post masks,
including two mover-bound fixtures. The 128-unit fixture at capture #94
repeats its diffuse image eight times along its long axis. The extra source
offset defaults to zero. Kejim Post uses the converter's ordinary projector
origins and retains the diffuse-UV masks. The 250-unit wall-wash experiment
is opt-in through per-surface data.

To tune an individual light, place a map-specific file at
`lights/<namespace>/surface_offsets/<source BSP basename>.txt` in the active
mod or conversion profile. For example, the following file at
`lights/jk2/surface_offsets/kejim_post.txt` sets source surface 7712 to 400
units when that retail BSP is converted or refreshed.

```text
sha256 "7758dd300182c96fc99bba3aa65ef2fba48daacf77d10a66af3c98429725fa48"
surface 7712 400
```

Each entry takes a BSP surface index and a distance in units from the emitting
plane to the projector source. Zero selects the ordinary surface projection.
Entries range from 0 to 10,000. Duplicate, unknown, and non-emitting surface IDs
or a mismatched BSP hash fail conversion. Recompile native shadows and rebake
the light grid after adjusting a surface offset.

Use the maintained campaign refresh to regenerate and publish the converted
lights and their matching shadows and grid into `.install`. Build and stage
the current engine, OpenGL renderer, JKX game module and JKX pack first. Run
the following from the repository
root with the two retail paths for the machine.

```text
python tools/build/convert_kejim_campaign.py --campaign kejim --title jk2 --refresh-staged-post-surfaces --retail-base "<Jedi Outcast>/GameData/base" --q4-basepath "<Quake 4>"
```

The refresh runs the staged executable and reads the staged content. It
writes temporary outputs and engine settings to the reusable converter
profile before publishing changed assets to `.install`. The campaign manifest
records the generated surface-light declarations and each XY and depth ramp
alongside the map and grid hashes.

The user-requested global Kejim Post application replaces all 146 matching
`impdetention/light_white` projection images in the active `.install/jkx` tree,
including two bound exit-ramp emitters. Every face is planar; native projection
UV reconstruction was checked against its source vertices (maximum error
6.1e-6 UV units). Native generation completed in one 15-second batch; only the
146 changed images were published in place, without retaining runtime duplicates.

Map/proc/collision/script, entity light parameters, materials and native grid
files retain their prior hashes. Normal-lighting recaptures are
`post-emission-global-first.png`, `post-emission-global-corridor.png`, and
`post-emission-global-square-bank.png` in the light-sweep profile. The ordinary
scene now keeps these masks; this supersedes the earlier temporary probe restore.
The grid has NOT been rebaked for masked direct illumination. Its coherence gate
remains open. Local source/output identities and every changed image hash are in
`post-emission-applied.json`; source UV mappings are in `post-emission-layout.json`.
Automatic mask adoption in future full-scene conversions remains a separate
integration gate: do not compound masks by reusing a masked image as the original
falloff input. No performance claim or runtime overlap/layout change.

### Composite-shader exclusions: ordinary native-lit bodies

`compositeShaderExclusions` in `Q3Material.cpp` is a source-material table, with
explicit body-image selection and coverage. `textures/kejim/compwall01` becomes
an opaque native diffuse/specular material; `models/map_objects/kejim/dish`
becomes a native diffuse/specular material with the authored GE128 cutout. Their
animated/unlit composite passes are deliberately omitted. This is a native-style
approximation, not preservation of the original animated display/electrical
composition. The table has no entity IDs or map coordinates. A missing expected
body image fails conversion; unrelated materials retain the existing pipeline.

Native conversion refreshed only three active Post declarations: the world and
computer-bay compwall variants, plus the dish. Existing identical body images
were reused without copying textures, models or maps. Material fixtures cover
opaque and cutout bodies, native diffuse/specular output, state reset, unaffected
materials and missing-body rejection. Release build and fresh clangd pass.

Matched quiet background 1080p captures show fullbright bodies becoming dark
under the existing low illumination, then responding to a temporary point light
with directional diffuse/specular response and shadows. These diagnostic lights
exist only in the test session and were not staged or saved. Evidence is local:
`native-body-{dish,computers}-{after,response}.png`,
`native-body-materials-applied.json`, `native-body-comparison.png`. All 146 masked
Post projection images and map/proc/collision/script/grid hashes remain unchanged.
The runtime is closed; authored changes remain uncommitted and unstaged.

Kejim Post's grid was subsequently force-rebaked against the 146 masked
projections and native computer/dish materials using the existing preset:
`size64 samples64 blends1 bounce1 limit585 grid (64 64 128)`. It completed in
68.24 seconds, with 4729 probes (2335 valid, 1280 relocated, 2394 invalid),
unchanged layout and spacing. New pack SHA-256:
`32ecbe7eff01f48a9da2a796a106248c263652546f93d22ff6e0a01ab969de95`.
The staged runtime preloads all 14/14 areas. Metadata, pack and only affected
manifest identities were published; no unrelated asset tree was copied or hashed.

The computer front still has low illumination after rebaking: the center sample
returns RGB (0.0424126, 0.0527667, 0.0429494), valid weight 1. The prior grid gave
(0.0456342, 0.0530771, 0.0482544). This closes stale-grid coherence for the current
inputs, not the lighting-quality issue. Source attenuation/intensity are unchanged.
Current captures are `post-rebaked-{computers,corridor,dish}.png`; the active
input hashes and qualification are in `current-fixture-grid-report.json`.

Kejim Post F8 #96 exposed a black quad around the retail
`textures/imp_mine/light` autosprite. The converted JPEG has implicit opaque
alpha, so the source GE128 test is redundant. Native alpha testing made the
sprite perforated and let its depth quad obscure the background. The converter
now drops the redundant test for the matching source stage and keeps its
screen blend and wave. A matched capture at #96 confirms the halo blends into
the background. The staged material and its manifest hash were updated.

F8 #93 confirms an opening to the sky near the exterior door. The center ray
intersects source BSP surfaces 13005 (trim05) and 2821 (rock_color), and both
intersections are present in the exported world LWO. The equivalent ray in
the compiled area geometry reaches the sky without hitting either face.
The dmap loss remains open.

The November 12 archived compile hits the trim at 364.37 units along
the #93 capture ray. The November 16 archive and the active compile first
hit the sky at 1948.26 units. The same map and current compiler recover
the trim when the diagnostic copy opts out of the Q3Raven bevel filter
introduced by feffaefa1. Restricting removal to planes whose signed
difference is nonpositive over the axial bounds still drops the trim.
That candidate was discarded. The bevel filter stays active while a fix
that preserves both doorways is unresolved.

The bevel filter was subsequently reverted. The staged Release compile restored
the exterior trim at #93 and kept 14 render areas and 24 portals. The rebaked
grid loaded all 14 areas. The matched capture is
`capture-93-bevel-reverted.png`. The two sloped-support walls addressed by the
original filter were outside this validation.
