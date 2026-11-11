# Native texture motion and source tessellation metadata

This JKX-R06 stage extends the native converter's strict material profile with
up to four ordered `tcMod` operations per stage: scale, scroll, rotate, turb and waveform stretch.
It uses native Q4 texture matrices and existing expression tables. No second
renderer or original game runtime is introduced.

Q4 postmultiplies its texture matrices, while Raven applies modifiers to texture
coordinates sequentially. Generated operations therefore appear in reverse
source order. Rotation is centered at (0.5, 0.5), with a negative native cycles
rate for Raven's degrees-per-second direction. The LWO writer/loader V flips
cancel; this direction is checked on the resulting native coordinates.

Scroll uses unwrapped native time expressions. Raven wraps its translation
before subsequent modifiers; noninteger scales, clamped images and large times
can consequently differ. Turbulence is a temporal native scrolling proxy using
the source amplitude, phase and frequency on both axes. The source base is
unused, as in Raven's turbulence operation. World-position-dependent phases
are not reconstructed. These operations are counted as approximations rather
than exact original-engine behavior. Native table interpolation also differs
from Raven's sampled rotation table.

`q3map_tesssize` and `tesssize` are validated and retained as source tessellation
metadata. The exact source descriptor remains available. This does not alter
compiled BSP geometry or qualify patch tessellation fidelity. Unsupported
transform/stretch/entity-translation variants still fail explicitly.

Modifier count, arity, finite numeric values and magnitude limits are checked.
The writer rechecks mutable plan bounds before output. The existing cancellation,
memory, work and output limits continue to apply.

## Evidence and open gates

Windows Clang 22.1.3 Release client, dedicated and OpenGL renderer builds pass.
All three native converter test targets pass. Fixtures cover source ordering,
reverse native emission, rotation direction, excessive modifiers, invalid
numbers, unsupported modifiers and malformed tessellation metadata. Fresh
converter clangd diagnostics are clean.

The hidden quiet `tools/tests/q3_scene_native.py` harness checks actual native
matrix evaluation through [the renderer diagnostic](renderer-material-uv-diagnostic.md).
Five positive/negative-time cases agree with independently calculated values
within 0.00001. Its material binding, image identity, failure ownership and sealed
`dmap shadowOpt 1` checks also pass. These are CPU/parser/compiler checks, not
rendered image or gameplay qualification.

All eight installed retail archives and both effective shader libraries pass
the read-only audit. Supported per-archive material plans increase to 1,990 of
4,668 records; 2,678 remain explicitly deferred. This is planning coverage, not
fully generated material coverage. Whole Kejim scene probes progress past the
prior UV/tessellation blockers and stop on further unsupported `surfaceparm`
semantics. Failed invocations remove their own generated dependencies.

Retail inputs, the preserved playable runtime, interactive saves and historical
branches remain unchanged. Reports and generated outputs stay local and ignored.
Rendered texture motion, complete retail scenes, lighting, visibility, campaign
play and native Linux/macOS execution remain open.

## Reciprocal waveform stretch

`tcMod stretch sin base amplitude phase frequency` now uses native `centerScale`
with the reciprocal of the authored waveform. It preserves the UV centre and
source operation ordering. Unsupported wave kinds and missing/nonfinite values
fail explicitly. Q4's native sine table interpolates differently from Raven's
sampled table, so this remains an explicit native approximation.

At an exactly zero evaluated wave, the source reciprocates zero and produces
undefined coordinates. The generated native denominator adds one only for this
exact-zero case, giving identity scaling. Nonzero positive and negative values
retain their reciprocal, with no brightness or material-energy adjustment. This
is a defined singular-frame policy, not a general clamp or source equivalence.

Native unit fixtures pass, including malformed/unsupported inputs. The hidden
scene harness evaluates four additional native cases: zero, positive, negative
and ordered scroll/stretch. Results agree with independent coordinates within
0.00001; existing image, failure-ownership and sealed compiler checks pass.
Fresh material clangd diagnostics are clean. Rendered appearance remains open.

Sine, noise, square, triangle, sawtooth and inverse-sawtooth now share the
colour-wave generator for texture stretching. Stretch evaluates the raw wave,
without the colour path's 0..1 clamp, then takes its reciprocal. Periodic snap
samples, negative-phase lookup differences and the deterministic native noise
approximation follow [colour-wave evidence](q3-converter-native-color-waves.md).
Noise retains its separate `(time + phase) * frequency` convention.

The writer validates each modifier's waveform before output and emits only the
required material-scoped tables. A waveform is required for stretch and forbidden
on other modifiers. Exact-zero identity handling remains unchanged. Native units
check all shared kinds and rejection of a mutated missing waveform. Thirty
additional evaluated UV cases cover five kinds over positive/negative time,
including values above one that must not be colour-clamped. Existing source
ordering, sine singular-frame, colour, image and sealed compiler fixtures pass.
Fresh material clangd diagnostics are clean. Rendered appearance remains open.

The read-only archive/library audit passes, with 2,798 of 4,668 definition records
supported and 1,870 explicitly deferred. This supersedes earlier planning counts;
it does not establish complete generated or rendered retail scenes.
