# Native fluid material intent and temporal deformation

This JKX-R06 stage preserves authored `surfaceparm forcefield`, water intent,
`q3map_novertexshadows`, see-through sorting and one sinusoidal vertex-wave
definition. All original source descriptors remain unchanged.

Water emits native Q4 `water` and `nonsolid` material flags. This qualifies
surface/material conversion only: source fluid-brush volumes, swimming and damage
behavior are separate open conversion/gameplay work. Forcefield intent is typed
source metadata and a generated comment; it does not make the surface transparent
or nonsolid. Projectile reflection remains gameplay work and is not claimed here.

`q3map_novertexshadows` describes the original bake. It is counted as retained
lighting metadata and never disables live native shadows. Transparent coverage
still follows the converter's existing native shadow policy. `sort seeThrough`
maps to native medium sorting as a reported approximation, not exact Raven
numeric sort order.

A single `deformvertexes wave <spread> sin <base> <amplitude> <phase> <frequency>`
maps to native time-dependent `deform expand`. It moves vertices along their
native normals. Source spatial phase spread is retained but not reproduced;
this temporal proxy is explicitly counted as an approximation. Native table
interpolation, regenerated normals and deformation bounds remain subject to
rendered qualification. Other waveform/deformation kinds and stacked deformations
still fail, rather than silently losing behavior.

## Evidence and remaining gates

Windows Clang 22.1.3 Release client/dedicated builds and all three native converter
test targets pass. Fresh selected-file clangd checks contain no errors. Fixtures
cover retained/reset policies, opaque water receiver shadows, native declaration
output, invalid numbers, duplicate/unsupported deformations and mutable-plan
validation before writing.

The quiet hidden engine harness parses generated forcefield/water declarations
and checks that bake-only shadow intent does not disable an opaque receiver's
native shadows. Existing UV, material binding, failure ownership and sealed
`dmap shadowOpt 1` checks pass. These checks do not qualify rendered fluid motion,
collision volumes, water gameplay or forcefield reflection.

All eight installed retail archive audits and both effective shader-library checks
pass. Supported material plans increase to 2,075 of 4,668 per-archive records,
with 2,593 explicitly deferred. Whole-map probes advance past the Kejim forcefield
and coolant definitions, then fail on additional sky surface semantics in Post
and texture stretching in Base. Failed invocations remove their own generated
dependencies; the retail inputs and preserved playable runtime remain unchanged.

Complete retail scenes, lighting, visibility, campaign play and native Linux/macOS
execution remain open. Generated assets, raw logs and reports remain ignored in
the existing reusable scratch/profile locations.
