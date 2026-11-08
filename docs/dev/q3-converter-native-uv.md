# Native texture motion and source tessellation metadata

This JKX-R06 stage extends the native converter's strict material profile with
up to four ordered `tcMod` operations per stage: scale, scroll, rotate, turb and sinusoidal stretch.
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

## Reciprocal sinusoidal stretch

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
