# Native material planning and image resolution

The native converter now generates a strict subset of Raven materials as native
Q4 declarations. This is a bounded developer operation under JKX-R06 in the
[roadmap](roadmap.md), extending the [shader records](q3-converter-native-shaders.md)
and [scoped archive reader](q3-converter-native-archives.md).

```
q3Convert material <retail base directory> <shader archive member> <shader name> <output stem>
```

The command opens up to 32 PK3 files in deterministic ascending filename order;
later archives override earlier members. Case-colliding archive filenames are
rejected. The caller explicitly selects the shader source member, then a unique
definition within it. Whole-library shader precedence remains unimplemented.
Source archives are read-only and never mounted into the running SDK search path.
The subsequent [native library stage](q3-converter-native-library.md) also accepts
`-` in place of the member path for automatic definition lookup with explicit
duplicate precedence.
The [scene binding stage](q3-converter-native-scene-materials.md) connects supported
definitions to native model surfaces; complete retail-scene coverage remains open.

Image lookup prefers an explicitly named supported extension, then tries TGA,
JPG, PNG and DDS alternatives. Exact-extension lookup takes precedence over
extension substitution across archives. Implicit image names still use archive
overrides. Repeated references share one output image; `$whiteimage` uses native
`_white`. Encoded image bytes are copied without re-encoding. Missing dependencies
fail explicitly rather than producing a placeholder material.

## Native profile and source preservation

An opaque `$lightmap` stage followed by a filtered texture becomes a native lit
diffuse receiver. A standalone filtered decal remains a blended overlay; removing
lightmaps must not turn that decal into an opaque receiver. Lit receivers use a
flat normal and conservative native specular response (0.1). Supported cutouts,
alpha/additive overlays, glow imagery, clamping and vertex modulation retain
their native stage equivalents. Source `rgbGen lightingDiffuse` becomes native
relighting and is counted as an explicit approximation. Independent RGB/alpha
vertex operations are rejected where native RGBA modulation would change their
meaning. Two-sided materials follow native Q4 shadow policy; foliage fidelity
is not yet qualified.

Outputs use an owned namespace:

- `materials/q3convert/<stem>.mtr`
- `textures/q3convert/<stem>/image_<index>.<extension>`
- `source/q3convert/<stem>.shader`

The last artifact retains the exact selected source definition, including its
authored lighting descriptors. The generated native material does not embed
`q3map_*` directives or generate lights. Source lightmaps remain references;
they are not installed as native scene illumination.

Unimplemented operations fail with a source token and line. These include
animated/video maps, waveform/color-expression variants, environment mapping,
texture transforms and additional global shader policies. No unknown operation
is silently accepted as a successful no-op. The profile deliberately favors
native Q4 lighting over reproducing the old baked appearance.

## Bounds and output ownership

Defaults retain the shared 512 MiB memory and 64-million-work budgets, with at
most 64 material stages, 64 MiB per decoded archive member and 1 MiB of generated
declaration text. Cancellation is checked during bounded processing. Memory
accounting includes archive indices, borrowed source bytes and command scratch;
it is not a whole-process RSS guarantee.

The command refuses existing final or pending outputs, writes private pending
files, and promotes the material last. Reported failures remove only outputs
owned by this invocation. This is not a crash-atomic multi-file transaction.
After promotion, the command forces native material parsing and checks the
defaulted flag, expected coverage and exact declaration source filename. It
cannot qualify an unrelated cached declaration with the same material name.

## Evidence and remaining gates

Windows Clang 22.1.3 Release client/dedicated builds and all three native converter
test targets pass. The archive driver includes nine Python fixture cases; the
material fixtures cover opaque lightmap removal, cutouts, glass, decals, glow,
vertex-channel restrictions, last-value semantics, malformed input, deterministic
output, short writes, cancellation and resource limits. Archive precedence,
extension preference, built-in white and preservation of input files are covered.
Fresh selected-file clangd diagnostics report no errors.

All 100 installed shader files remain readable with independent archive/hash
checks. Of their 4,668 definition records, 841 produce supported material plans
and 3,827 explicitly defer unsupported operations. These are planning counts,
not counts of fully generated or rendered retail materials.

A hidden quiet engine tool session parses generated opaque and perforated
fixtures as native materials. A separate session generates and parses the real
JK2 `textures/impdetention/lpanel6tuw` material from `shaders/imperial.shader`.
Its two exported image identities match independent retail ZIP reads; native
parsing confirms opaque coverage and four stages. Retail archive metadata is
unchanged. Raw inputs, reports and generated artifacts remain ignored.

No converted map or material was rendered for this stage. Full image-decoder
validation, rendered comparisons, automatic map-wide material binding, remaining
shader operations and native lighting export remain open. Native Linux/macOS
execution and non-ASCII filesystem paths are also unqualified. Existing playable
runtime content, saves and captures remain unchanged.

The converter registers each promoted material file through the existing layered
declaration loader. A Release diagnostic generated two materials in one process.
Each was read once on creation, and `reloadFile` reread only the requested file.
A separate Kejim Base retail conversion emitted the same 170 material records
and 21 fixed beams as the prior run. The retail runs used different log verbosity,
so their elapsed times do not establish a controlled speedup.


## First-person weapon shadow receivers, 18 November 2026

Interactive captures 83/84 showed Kyle casting a floor shadow in third person
but none in first person. Commit `46813b1cf` suppressed the entire owner body and
world weapon in a JK2 first-person view, ignoring `g_showPlayerShadow`. Restore
the SDK control for those casters. Keep shadow-receiver suppression on the
separate first-person weapon materials instead: `materialSettings_t::noSelfShadow`
emits native `noSelfShadow` only when the tagged view-weapon exporter explicitly
requests it. Static/world/NPC binding callers retain the default false setting.
This is not `noShadows`, a player-body visibility override or a renderer change.

Twenty staged dedicated view materials were refreshed in `.install/jkx`, without
changing shared world/NPC materials, texture pixels, meshes, map lighting or grids.
Matching client and game DLL were staged and campaign hashes refreshed. The DLL
was taken from the actual Meson target (`builddir/content/jkx/game-sp_x64.dll`),
not the stale direct-run copy under `builddir/jkx` encountered during the first
verification. No saves were changed and no game was left running.

Native material fixtures verify explicit receiver suppression and its absence
from ordinary materials; native RBSP fixtures and Release builds pass. Fresh
game diagnostics contain existing warnings, with no errors. Background windowed
1920x1080 checks reuse the light-sweep profile, skip cinematics and remove NPCs.
The removal helper freezes time, so the capture driver explicitly resumes it
before switching view modes. The script view-angle event takes roll/yaw/pitch;
recorded `viewpos` pitch/yaw/roll and camera-eye height are converted accordingly.
Final checked captures show Kyle's complete floor shadow in first person and
unchanged body/weapon presentation and shadow in third person. The first-person
held E-11 remains lit, without actor-shadow interference. Evidence is local at
`first-person-shadow-restored.png` and `third-person-shadow-preserved.png` in the
existing light-sweep screenshots directory. Changes remain uncommitted.
