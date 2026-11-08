# Native material colour waves

JKX-R06 now converts `rgbGen wave` and `alphaGen wave` sine, noise, square, triangle, sawtooth, inverse-sawtooth and random forms to
ordinary Q4 stage expressions and generated native tables. RGB and alpha remain
independent. Later generator declarations replace earlier state, including wave,
constant and vertex policies. Unsupported waveforms fail explicitly.

The source base, amplitude, phase and frequency are retained. Sine uses the
native sine table at `phase + time * frequency`. Noise uses a deterministic
256-entry table generated with native `idRandom`, seed `0x31415926`, interpolated
at `(time + phase) * frequency / 256`. This preserves the source noise timing
convention, but approximates Raven's 4D noise with periodic native 1D noise.
Every material uses the same sequence, allowing authored phase relationships;
table names remain scoped to each generated material. There is no runtime random
state, additional renderer algorithm or second game runtime.

A two-value native clamped table limits generated RGB/alpha expressions to
0..1. Source byte quantization and renderer identity-light multiplication are
not reproduced: native colour remains continuous, with identity-light gain one.
Sine-table interpolation also differs. These conversions are explicitly counted
as approximations. They do not modify authored light entity energy or enable the
lighting fitter. Animated environment overlays cannot silently become constant
specular replacements; they remain explicitly unsupported.

Writer preflight rechecks waveform kinds, mutually exclusive constant state,
finite values and magnitude limits. Tables are streamed under the existing
work/output/cancellation budgets, using native collections, math and random
classes. Source shader bytes remain unchanged in provenance output.

## Qualification

Native units check sine/noise planning, independent channels, replacement state,
unsupported/malformed/out-of-range inputs, mutable-plan rejection and byte-for-byte
deterministic noise export. The native scene harness independently calculates
the random sequence, checks all 256 written values and evaluates seven colour
cases through Q4's actual stage evaluator, including negative time, fractional
noise interpolation and upper/lower clamping. Existing UV, image, ownership and
sealed `shadowOpt 1` compiler checks pass. These are expression/parser/compiler
checks, not rendered pixel or gameplay qualification.

All eight installed archive audits and both effective shader-library audits
pass. Material planning supports 2,635 of 4,668 per-archive definition records;
2,033 are explicitly deferred. This counts records, including duplicates, rather
than unique effective/generated materials. The Kejim Post probe advances past
broken-switch noise to an unsupported square waveform; Kejim Base still stops
at one-shot image animation. Failed invocations remove their owned dependencies.

Retail installations, preserved playable content, saves and historical branches
remain unchanged. Generated tables, textures and raw reports remain ignored.
Complete scene appearance, other waveforms, lighting export, visibility,
campaign play and native Linux/macOS execution remain open.

## Periodic source tables

Square, triangle, sawtooth and inverse-sawtooth now export material-scoped native
snap tables with all 1,024 source-period samples. Square stays at +1 for the first
half and -1 for the second. Triangle uses the authored four linear quarters;
saw ramps from 0 to 1023/1024, and inverse saw reverses those values. Snap lookup
preserves discontinuities rather than interpolating across a wrap or square edge.
They use the source periodic timing `phase + time * frequency`.

The generated values match Raven's table construction, but native lookup floors
and wraps negative indices while Raven truncates its scaled index toward zero.
At negative fractional phases this can select the adjacent sample; a step edge
can therefore differ by one 1/1024-cycle bin. Native byte/gain differences above
also remain. This is a native-table conversion, not an original-engine emulator.

Units and the hidden native harness pass. Every generated periodic table value
is checked independently, and 32 additional expression cases cover phase,
negative frequency/time, wrap and points either side of a step. The expanded
harness writes one generated command CFG instead of exceeding the engine's
64-startup-command limit; conversion/evaluation remains one session, followed by
the existing separate compiler check. The overflowed preliminary run is not
qualification evidence. Fresh material clangd diagnostics are clean.

The repeated read-only retail audit passes all archives and both libraries.
Planning now supports 2,770 of 4,668 records, with 1,898 explicitly deferred.
This supersedes the earlier coverage count, not the full-scene qualification gate.

## Raven random-step convention

`random` is distinct from interpolated `noise`. Raven compares its millisecond
noise lookup (range 0..2) with the fourth waveform parameter. It returns base plus
amplitude when the lookup is at or below that threshold, otherwise base. The
third parameter offsets the lookup in milliseconds; the fourth is not a playback
rate. The native converter preserves this threshold/phase convention for RGB,
alpha and raw reciprocal stretch.

A deterministic, material-scoped 256-value native snap table holds one plus the
native seeded random sequence. Generated lookup is `(time * 1000 + phase) / 256`,
with the source threshold comparison outside the lookup. Thresholds below zero
and above two naturally produce off/on states. The table repeats every 256 ms.
This approximates Raven's CRT-seeded, permuted noise data; it does not reproduce
that sequence. Native material time can also include entity offsets, whereas
Raven's random branch uses render-view time. Native floor/wrap differs from
Raven's truncation at negative fractional indices. These differences remain
explicit approximation limits; no original renderer/runtime is loaded.

Native fixtures pass for retained parameters, malformed input, independent RGB
and alpha, all 256 generated values, positive/negative fractional-time samples,
threshold extremes and raw stretch. Six additional colour cases and six raw UV
cases agree with independently calculated native results. Existing image,
material-ownership and sealed compiler checks pass. Fresh material clangd
checks are clean. Rendered flicker and gameplay appearance remain open.

The latest read-only archive/library audit passes and supports 2,813 of 4,668
records, with 1,855 explicitly deferred. This supersedes the previous planning
count; it is not a complete scene or campaign qualification claim.
