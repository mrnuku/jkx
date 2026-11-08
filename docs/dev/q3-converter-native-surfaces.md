# Native surface metadata and bake intent

The converter now maps authored Raven surface metadata into native Q4 feedback
types and flags, and retains selected bake-only intent without disabling native
relighting. This extends [scene material binding](q3-converter-native-scene-materials.md)
under JKX-R06 in the [roadmap](roadmap.md).
The subsequent [material effects stage](q3-converter-native-effects.md) advances
the glass/detail failures recorded below using explicit native conversions.

## Shared native surface profile

`Q3Surface.h` defines an original bounded mapping from Raven's serialized material
IDs and named surface bits to native Q4 keywords. Render materials and collision
helper declarations use the same representation. Source reference: the pinned
OpenJK `code/game/surfaceflags.h` and renderer material parser. No upstream game
implementation is linked into this tool.

The mapping groups solid/hollow wood as native wood; metal, armor and computer
surfaces as metal; gravel/concrete/marble/rock/tiles/plaster as stone; glass,
bulletproof/shattering glass and ice as glass; water as liquid; flesh as flesh;
and rubber/plastic as plastic. Grass, soil, sand, snow, foliage and fabrics retain
default feedback where Q4 has no matching category. These are deliberate coarse
SDK classifications, not exact JK particle/sound behavior. Original material
names and IDs remain available from the source records/BSP.

An explicit serialized material takes precedence over the legacy `metalsteps`
fallback. Native slick, no-fall-damage, no-impact, no-overlay/decal and no-step
flags map separately from material type. Opacity and collision eligibility still
come from their existing policies; surface feedback must not turn transparent
collision into an opaque visibility blocker.

Standalone shader conversion reads `material`/`q3map_material` names and supported
`surfaceparm` directives. For a scene, compiled BSP surface metadata controls the
emitted render/contact profile. A different current shader-file classification
does not replace the compiled contact data. Material aliases with different
compiled native profiles remain separate, including aliases that resolve to the
same shader definition or implicit image.

## Collision declarations

`mapSettings_t::surfaceSource` supplies the source BSP for typed collision-helper
generation. The map writer requires that same BSP instance, preventing a helper
set generated from unrelated metadata. Without this optional input, the existing
diagnostic API retains its default helper naming/policy.

The integrated command supplies it for map/scene exports. Each collision side
uses its own source shader flags. Nondefault profiles get stable `/surface_N`
suffixes below the existing opaque/translucent/filtered helper categories.
Declarations are generated only for profiles present in the source shader table,
plus the default profile. At most 256 profiles and 18 collision policies are
possible; the profile bitmap is fixed-size and enumeration remains within the
existing work/output budgets. Compiled plane equations, collision masks and
opaque versus transparent policy are unchanged.

## Bake-only metadata

`q3map_nolightmap`, `q3map_onlyvertexlighting` and the supported `nolightmap`
surface alias retain typed source fields and explicit approximation counts.
Their original shader text survives export. They do not turn the native diffuse
receiver fullbright, reuse baked vertex illumination, disable native lights or
remove shadows. The source `nodlight` request is likewise retained as an explicit
native-relighting approximation. Detail and nonopaque source intent are recorded;
actual stage coverage remains determined by the converted material stages.

Unknown material names, unknown surface directives and malformed bake flags
continue to fail explicitly. This stage does not generate surface lights, sun,
ambient illumination or native light grids.

## Evidence and remaining gates

Windows Clang 22.1.3 Release client/dedicated builds, all three converter test
targets and fresh selected-file clangd checks pass. Fixtures verify typed
material precedence, metadata reset, malformed/unknown inputs, collision-side
references, source identity checks and unchanged opacity/collision categories.
Native declarations preserve diffuse response while carrying the feedback flags.

The hidden engine fixture verifies metal through the native material parser,
then loads a model with a same-name source alias whose compiled wood profile
requires a distinct material. It observes three expected native surfaces and
the wood override. A second alias with matching metadata still shares its
material. Typed collision helpers compile through native `dmap shadowOpt 1`
without leaks. This is contact/material representation evidence, not audible
footstep, damage or movement qualification.

All eight retail archive checks and both effective-library checks pass. Supported
plans increase to 1,492 of 4,668 per-archive definition records; 3,176 still defer
unsupported operations. These are planning counts, not complete image resolution
or rendered retail coverage.

Real automatic conversions now parse `textures/kejim/metal` as native metal and
`textures/impdetention/doortrim01` as a native diffuse material retaining its
`q3map_nolightmap` descriptor. Both whole-map probes advance beyond their previous
metadata blockers, then fail honestly on unsupported operations: Kejim Post
reaches a glass `blendFunc`; Kejim Base reaches a `detail` stage. Failed probes
leave no new scene/dependencies, and retail archive metadata remains unchanged.
Raw logs/reports remain in the reusable ignored scratch area.

Rendered glass/environment/animated stages, full retail scenes, native lighting,
visibility and rebuilt campaign play remain open. Native Linux/macOS execution
is unqualified. No playable runtime content, saves, historical branches or main
were replaced by this stage.
