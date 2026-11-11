# Native material UV diagnostic

`rendererMaterialUv <material> <stage> <time> <S> <T>` evaluates the native
material stage's texture matrix without drawing a frame. Stage indices refer
to the parsed material's sorted stages, not declaration order. Q4 sorts bump,
diffuse and specular interaction stages into that order.

The command runs inside the renderer module, uses the material's existing
expression evaluator, and reports a text `UV_RESULT` containing stage, time and
transformed coordinates and evaluated RGBA stage multipliers. It changes no rendering algorithm, module interface,
material or runtime setting. Entity and global shader parameters are zero;
sound-dependent expressions are also evaluated as zero. This deliberately
controlled diagnostic does not reproduce a live entity or view's parameters.

Arguments must be finite numbers. Invalid materials, defaulted declarations,
fractional/out-of-range stage indices and invalid register bounds are rejected.
Memory is bounded by the native maximum expression-register count. This checks
parsed CPU matrix evaluation, not image sampling, GPU execution or rendered
appearance.

## Qualification

Windows Clang 22.1.3 Release client, dedicated and OpenGL renderer builds pass.
Fresh clangd diagnostics report no errors; existing warnings outside the new
command remain. Hidden quiet native fixtures exercise combined scroll/scale/
rotation, positive and negative time, and table-driven scrolling. Results agree
with independently calculated UVs within 0.00001. The converter fixture driver
is maintained on `feature/q3-converter`; no retail assets are included here.

Linux/macOS execution and other renderer backends remain unqualified. Existing
playable runtime files, saves and lighting content are unchanged.

The diagnostic also rejects nonfinite evaluated colour registers. Reported RGBA
values precede image sampling, vertex colour modulation, native light response,
framebuffer blending and display transforms. They verify native expression
values, not rendered pixel colours. The additional fields preserve the existing
stage/time/UV result prefix for current fixture parsers.

The RGBA extension passes a hidden native expression fixture at zero, positive
and negative times, including lower/upper clamping and independent alpha.
These are four controlled CPU expression checks, not rendered qualification.

The result also includes `condition`, the actual native stage condition register.
A zero condition disables the stage; evaluation still reports UV and RGBA for
inspection. Nonfinite condition values are rejected. Existing result fields and
argument syntax are preserved. The converter's native fixture checks 150
condition values across additive and diffuse animation stages, negative time,
frame boundaries, wrap, frozen playback and one-shot hold. This checks native
CPU stage selection, not rendered frame appearance.
