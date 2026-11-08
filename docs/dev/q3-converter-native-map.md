# Native Raven collision and diagnostic scene export

This component extends [native model export](q3-converter-native-export.md) with
native Q4 compiler-input files. It is an incremental part of JKX-R06 in
[the roadmap](roadmap.md); material conversion, native portals and campaign entity
conversion remain separate open gates.

```
q3Convert collision <OS BSP path> <model index> <output stem>
q3Convert scene <OS BSP path> <model index> <output stem>
```

Both operations write `maps/q3convert/<stem>.map` and
`materials/q3convert/<stem>.mtr` under the active mod's writable profile. Scene
export also writes `models/q3convert/<stem>.lwo` and references it from a native
zero-origin `func_static`. Existing outputs or pending files cause rejection.
The output set is synchronized and closed before promotion. A reported failure
removes only files created by that operation, including any already promoted
members. This rollback is not a crash-atomic transaction across multiple files;
an interrupted process can leave pending/partial sets, which subsequent runs
reject rather than overwriting.
After promotion, the command registers the generated material folder through
the native declaration manager so a following compiler command can resolve the
new helpers without relying on declarations discovered before export.

## Geometry and collision semantics

Each brush is decoded through the existing bounded native geometry component.
All source sides, including duplicate and compiler bevel planes, reach the
native map compiler. Plane equations change from Raven's `normal dot point =
distance` to native `normal dot point + d = 0`; coordinates are not translated.
The native compiler decides whether a brush is geometrically valid. Brush-side
texture matrices are neutral because these are invisible collision/structural
proxies, not a reconstruction of source brush texture projection. Visible UVs
and vertex attributes belong to the separately exported render mesh.

Opaque solid proxies use an explicit opaque, shadowless helper. Non-opaque
solids keep default solid collision with translucent coverage and no shadows.
Filtered player/actor/shot/bot clips use explicit non-solid helper combinations.
None of those filtered/non-opaque helpers gets `forceOpaque`. No helper contains
a visible stage; the render mesh supplies actual visible/shadow geometry.

Stable source brush numbers are written as comments. Source portal volumes and
non-collision brushes are counted and annotated without generating blocking
proxies. They are not silently converted into opaque solids. Source portal
reconstruction, trigger/hazard/liquid behavior, source detail semantics and
surface/patch collision are not implemented by this brush-only stage. Do not use
the diagnostic scene operation as a qualified replacement for the prior native
visibility conversion. Source entities, starts, movers and gameplay are not yet
exported or activated.
The subsequent [entity-record stage](q3-converter-native-entities.md) adds native
player-start markers and complete source provenance. Campaign behavior remains
deferred; the brush-only compilation evidence below describes this earlier stage.

Processing retains one hull at a time, charges shared reference work and reserves
4 KiB for map-writing state in addition to the decoder's accounting. Output is
bounded to 512 MiB by default. Cancellation is checked while decoding and writing
sides; limits, failed writes and invalid names produce explicit failures.

## Evidence and limitations

Native fixtures cover positive/negative plane orientation, opaque/non-opaque and
filtered material assignments, source portal/non-collision accounting, model
origin, deterministic output, unchanged input, unsafe namespaces, short writes,
cancellation and memory/work/output limits. They compile the production writer
and native idList. Standalone tests mock filesystem and formatting services;
the engine build uses actual `idFile` and `idStr`.

Windows Clang 22.1.3 Release builds pass for client, dedicated server, GL renderer,
both canonical SDK DLLs and the independent JKX DLL. Fresh selected-command clangd
diagnostics and the expanded native test target pass. The full engine build also
caught the project's prohibition of raw `snprintf`; production now uses `idStr`.

A hidden engine session exported a synthetic Raven six-wall closed room plus a
quad render model with `fs_game jkx` and the quiet test CFG. The model loaded with
four vertices and two triangles. The test harness appended its known
`info_player_start` at `(0,0,48)` solely to exercise native compiler flood sealing;
this is not evidence of source entity conversion.
The same export process printed the new opaque helper through the native
material declaration path, confirming discovery of the newly generated file.

Native `dmap shadowOpt 1` accepted six world brushes and 24 unique planes. It
flooded four leaves, filled 40 outside leaves, retained four inside leaves and
produced one render area with no leak. Collision compilation reported one model,
six brushes and 12 polygons. No lights were added, so zero precomputed shadow
triangles is expected and does not qualify shadow rendering. AAS warned that no
navigation entities were present; native declaration-precache warnings were also
recorded. No gameplay, navigation or clean-warning qualification is claimed.

Dmap writes `.proc`/AAS products under its native `fs_cdpath` tool root, whereas
collision `.cm` and converter outputs are under `fs_savepath`; the first harness
check incorrectly expected all products in the latter location. Inspection of
the actual output and flood log established the compiler result. The fixed
baseline runtime and converter-export profile were reused, with no edits to the
preserved playable runtime, saves or retail files. Logs, fixture and outputs
remain ignored. Native Linux/macOS execution and retail-map compilation remain
unqualified.
