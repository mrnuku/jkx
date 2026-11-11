# Native glass, constant colors and environment proxies

The native material converter now supports additional framebuffer blend pairs,
constant color/alpha generators, enabled detail stages and a conservative native
specular replacement for selected 2D environment overlays. This extends
[surface metadata](q3-converter-native-surfaces.md) under JKX-R06 in the
[roadmap](roadmap.md). Full retail scene/rendered qualification remains open.

## Blend and color semantics

Explicit blend factors are decoded into typed source/destination factors. Native
Q4-supported pairs are emitted directly; factors accepted only in source position
are rejected in destination position. Existing add/filter/alpha aliases retain
their classification. Both multiplicative filter orderings fold into a native
diffuse receiver after an opaque source lightmap; standalone filter decals stay
blended. Unknown factors never become an opaque fallback.

This preserves Kejim security glass's `GL_ZERO, GL_ONE_MINUS_SRC_COLOR`
attenuation and its separate alpha border. Coverage still follows the actual
stages, independently of `surfaceparm trans` or nonopaque metadata. Transparent
glass retains the native no-shadow profile; this does not qualify glass-shadow
fidelity or every possible multilayer composition.

Constant RGB vectors and alpha values accept finite decimal/exponent tokens in
the 0–1 range. They retain Raven's 8-bit truncation before normalization: for
example, alpha 0.25 becomes 63/255. Repeated color generators use their last value
without leaving stale constant flags. Native per-channel expressions preserve
independent constant RGB and alpha. Existing unsupported independent vertex
channel combinations still fail rather than changing their meaning.

`shaderView_t::Number` supplies bounded, locale-independent decimal decoding.
It rejects malformed tokens, nonfinite/overflowing values and unsupported syntax
without changing its output argument. Tokens are limited to 128 bytes and decimal
exponents to magnitude 128. Native declaration formatting uses the existing idStr
formatter and normalizes decimal punctuation. No STL parser or formatter is used.

## Detail and environment handling

Source detail stages are enabled in this conversion profile and counted in the
report. There is no new runtime counterpart to Raven's detail-texture toggle.
Unsupported operations inside a detail stage still fail explicitly.

An additive or source-alpha-additive `tcGen environment` overlay after an existing
base becomes one native specular profile with a flat normal and white specular
map. Its gain is 0.06 times source constant RGB, additionally multiplied by the
quantized constant alpha for source-alpha-additive blending. An opaque native
receiver already has a specular stage: the replacement changes that profile
rather than adding a second light interaction. Transparent glass also gets the
native specular/bump pair while retaining its attenuation and border stages.

This is an explicit approximation from the retained lighting-experiments design,
not spherical 2D reflection reconstruction. The old environment image is not a
delivered dependency because that image is not sampled by the native proxy. Its
reference survives in the original shader descriptor. Environment-only shaders,
multiple environment overlays, nonadditive environment blends, vertex-modulated
environment overlays and combinations needing cutout/depth/glow semantics remain
unsupported. Waveforms, animated images and texture-coordinate modifiers are
also still separate work.

## Evidence

Windows Clang 22.1.3 Release client/dedicated builds and all three native converter
test targets pass. Fresh selected-file clangd checks are clean. The archive test
now links the actual BSP finite-value helper used by numeric/material validation.
Fixtures cover constant channels and reset ordering, byte precision, invalid
numbers/factors, transparent glass, opaque receivers and environment/detail
replacement. The existing geometry/ownership fixtures remain passing.

The hidden native engine harness parses original glass, reflective-floor and
constant-alpha fixtures through the production command. It checks transparent
attenuation, native specular generation, retained diffuse coverage, byte alpha,
one specular stage and absence of an unused environment-image copy. The original
material-bound model and sealed native dmap checks still pass. These checks
establish parsing and representation; no rendered comparison or FPS result is
claimed.

All eight retail archive checks and both library checks pass. Supported material
plans increase to 1,699 of 4,668 per-archive definition records, with 2,969 still
deferred. This is planning coverage, not fully resolved/rendered material count.
Real `textures/tests/glass_security_border` and `textures/kejim/newfloor_kej`
conversions pass native parsing. The glass remains translucent with its original
attenuation blend; the floor remains an opaque diffuse receiver with one native
specular profile. Source descriptors and retail archive metadata remain intact.

Bounded whole-map probes advance past both shaders and fail honestly on the next
unsupported operations: Kejim Post reaches `tcMod`, and Kejim Base reaches
`q3map_tesssize`. No failed scene/dependency set remains. Inputs, generated assets,
raw logs and reports stay in the reusable ignored scratch/profile locations.
The playable runtime, saves and main are preserved. Native Linux/macOS execution,
complete scene appearance, lighting, visibility and rebuilt campaign play remain
unqualified.
