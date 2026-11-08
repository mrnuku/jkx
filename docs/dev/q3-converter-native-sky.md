# Native Raven sky conversion

The JKX-R06 converter now exports stage-less `skyParms` outer cubes as ordinary
Q4 `cameraCubeMap` / `texgen skybox` materials. Source `notc` requests native
`forceHighQuality`. Compiled sky surfaces require a supported authored sky;
missing definitions never become ordinary diffuse receivers.

The source face order rt/lf/bk/ft/up/dn maps to native
forward/back/left/right/up/down. Native image loading owns the camera-cube
orientation transforms. Faces decode through the bounded shared JPEG/TGA API,
normalize to top-left RGBA, and resample smaller faces to the largest source edge
using the existing native resampler. Processing holds one face at a time.
A missing first face fails; later missing faces explicitly repeat the preceding
source face, matching Raven's fallback. Corrupt supplied images fail instead.
Cloud layers, inner cubes and cloud-only skies remain unsupported.

Each generated sky has six native TGA faces, the exact selected source shader,
a versioned JSON face/provenance report and a material published last. Existing
outputs are refused; failure removes only this operation's incomplete outputs.
The report includes encoded-image hashes, source dimensions, fallback decisions
and accounted peak working memory. These are tool-owned working allocations,
not total engine/GPU residency. The existing 512 MiB working-memory limit and
64-million parser/reference allowance remain. A separate scene-wide allowance
of 512 million image-work units bounds image decode, resampling and output;
image pixels do not consume the parser's reference allowance. Output is bounded
to 512 MiB. Exhaustion fails rather than silently reducing resolution.

Source sun/emission directives and cloud height remain unchanged references.
This stage generates no lights, performs no fitting, and does not enable geometric
light ray trimming. That trimming remains planned offline converter work under
the existing JKX rebuild scope.

## Evidence and limits

Original fixtures cover stage-less planning, unsupported cloud configurations,
canonical face names, shared cube-root validation, raw/RLE TGA origins, asymmetric
face colors, unequal source sizes, pixel/resampling checks, explicit fallback,
missing/corrupt/nonsquare inputs and incomplete-output cleanup. The native scene
harness checks six-face exports and successful nondefault Q4 cubemap uploads,
plus the existing material/collision/closed-room compiler checks.

The installed Kejim sky (`textures/skies/kejim`, desert2 outer cube) exports at
1024 square: five source faces are 1024 square and the down face is 64 square.
The native renderer uploads the generated cube at 1024 square, type 2, defaulted
0. This is an image-upload check, not rendered world/corner orientation or full
Kejim qualification. Retail material planning now supports 2,182 of 4,668 shader
definition records; 2,486 remain explicitly deferred. Duplicate definition records
are counted separately, not interpreted as unique effective materials.

Local reports and captures remain ignored under `.tmp/jkx-rebuild/`. Reproduce
original scene checks with `tools/tests/q3_scene_native.py` against a matching
Release runtime and the standard quiet test CFG. No playable runtime, retail
installation, lighting layout or save is replaced by this qualification.
