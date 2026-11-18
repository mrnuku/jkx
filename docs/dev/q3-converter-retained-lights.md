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
