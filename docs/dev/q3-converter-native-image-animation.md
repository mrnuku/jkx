# Native Raven image animation

JKX-R06 now converts `animMap`, `clampAnimMap` and `oneShotAnimMap` into native
conditional Q4 image stages. Source frame order, frame rate, sampler clamping
and each source stage's blend, colour, alpha test and UV policies are retained.
The original shader descriptor remains unchanged. There is no new render format,
original game module, dynamic image loader or gameplay clock implementation.

One-shot frame conditions start at frame zero for negative time, advance on
whole frame intervals and hold the final frame. Looping forms use a material- and
stage-scoped native snap table at `time * rate / frameCount`; negative time also
holds the first frame. Zero rate freezes the first frame. Native shader time is
used, so any original entity/script clock control remains separate gameplay work.
Native floating-point lookup can differ at frame boundaries; the conversion is
reported as an approximation rather than exact original-renderer behavior.

Each authored stage allows at most 32 frame references, with at most 128 image
passes per material before ordinary bump/specular stages. The writer takes a
length-checked flattened list of resolved images. Invalid counts, missing frames,
unsafe paths, conflicting image directives and animated source lightmaps fail
explicitly. Multi-frame environment overlays cannot be silently reduced to the
existing constant specular proxy. Source frame dependencies are resolved before
publishing outputs and deduplicated by archive identity, including repeat frames.
The existing archive CRC, memory, work, output and cancellation limits apply.
Failure removes only outputs owned by that invocation.

## Evidence

Units check first/middle/final conditions, loop tables, frame retention,
zero-rate clamp, malformed/unsupported source, short dependency arrays and the
32-frame/128-pass bounds. The hidden native harness checks 150 condition values
for one-shot, loop, clamped loop, frozen and diffuse one-shot cases. Times include
negative/zero, both sides of transitions, wrap and late hold. Parsed stage order
is native order (ambient first, then bump/diffuse/specular). The preliminary
fixture's incorrect stage-order assumption was fixed before qualification.

The native renderer uploads three selected animation stage images without default
substitution. Repeated frames reference the same exported image, distinct frame
bytes remain unchanged, and a missing frame leaves no output set. Existing
material/UV/colour/cubemap, ownership and sealed `dmap shadowOpt 1` checks pass.
The diagnostic evaluates CPU conditions; rendered animation, live script control
and animated alpha/shadow appearance still require gameplay/rendered checks.

All eight installed archives and both effective shader libraries pass the
read-only audit. Planning supports 3,036 of 4,668 definition records; 1,632 are
explicitly deferred. The Kejim Base scene probe advances past `oneShotAnimMap`
to an unsupported surface parameter. Post still stops at `autoSprite` deformation.
Failed scenes remove their generated dependencies. These checks do not qualify
a full scene, campaign, lighting layout or another platform.

Retail installations, the preserved runtime, saves and historical branches are
unchanged. Generated images, tables, maps and raw reports remain local and ignored.
