# Native Raven model export

The integrated `q3Convert` engine command now writes real LWO2 models using the
native filesystem and model loader. This is a model-export stage of JKX-R06 in
[the roadmap](roadmap.md), not a complete scene or campaign converter.

```
q3Convert model <OS BSP path> <model index> <output stem>
```

The explicit source BSP is read-only. The destination is
`models/q3convert/<stem>.lwo` under the active mod's `fs_savepath`. The stem must
be one portable filename segment. Existing destinations and pending outputs are
rejected. A new pending file is synchronized, closed and promoted only after a
successful export; a failed stream is removed. The operation depends on no
campaign state, although normal engine startup still initializes its game DLL.

## Serialization and limits

The production writer uses actual `idFile` and `idList`, with explicit types and
no STL. A single model layer contains deterministic material tags, triangle
indices, native-axis positions, texture UVs, first-slot vertex RGBA and an
authored-normal vertex map. Source triangle winding is preserved. The original
BSP view retains all source lightmap/style slots unchanged. This does not add a
surface-lightmap renderer or reinterpret baked vertex colors as final lighting.

The writer preflights sizes and material names, then decodes one surface at a
time. Its default working-memory and output limits are each 512 MiB, with a
shared 64-million-reference budget and a 16 KiB write buffer. Format limits are
two million vertices/triangles and 65,535 materials. Cancellation, malformed
geometry, unsafe material names, exhausted budgets and short writes fail
explicitly. The caller owns disposal of partial output. Material aliases are
normalized and sorted deterministically; source material conversion remains open.

The existing LWO loader derives polygon/smoothed normals rather than consuming
the authored `NORM` vertex map. The map is retained in the file, but visual normal
fidelity is not qualified by this stage. Material-driven vertex-color response
also needs the later material conversion and rendered comparisons.

## Evidence

Windows Clang 22.1.3 Release builds passed for the client, dedicated server, GL
renderer, both canonical SDK modules and the separate JKX module. Production
writer fixtures passed for endian/chunk sizes, winding, axis/UV/color/normal
encoding, deterministic bytes and material ordering, large variable-width
indices, short writes, cancellation and memory/output limits. Fresh selected
clangd commands for both export translation units reported zero errors.

A hidden engine tool session with `fs_game jkx` and the historical quiet test CFG
exported a synthetic quad and loaded it with `touchModel`/`printModel`. The native
loader reported four vertices, two triangles, `_default`, and bounds
`(-16,-16,0)` to `(16,16,0)`; the LWO file was 412 bytes. The process exited zero.
The test used the fixed baseline runtime and converter-export profile, leaving
the preserved interactive runtime, saves and retail files untouched. No map was
played and no vanilla Q4 gameplay test was run.

The first attempt revealed incomplete mod metadata and base-game fallback. That
attempt is excluded; the manifest fix and stronger packaging checks belong to
`feature/jkx-mod`. The subsequent log explicitly executed `jkx_test.cfg`, retained
JKX in the search path and wrote the model/log under the JKX profile. Raw logs,
fixture and generated models remain ignored in the reusable scratch/profile.

Native scene `.map` output, collision serialization, archive/material dependency
conversion, dmap/leak checks and converted-map gameplay remain open. A successful
native model load closes none of those separate gates.
