# Integrated Raven BSP reader evidence

The converter rebuild's first native component lives in `src/tools/q3converter/`.
It reads Raven RBSP v1 used by JK2/JK3. Other Q3-family formats are not yet
supported. Serialized layout provenance remains OpenJK `qfiles.h` at
`260c59c2907187af555a676fe0cc798893bf7757`; implementation is original and the
previous complete converter remains the behavior reference.

## Ownership and bounds

`bspView_t` validates an immutable caller-owned byte buffer without copying its
payloads. All 18 lumps, including lightmaps, unused lighting slots, vertex colors,
styles, original normals, grids, light-array indices, source leaves and PVS,
remain available unchanged. Typed vertex/surface reads preserve source values.
The owner must retain the bytes for the lifetime of the view. Failed opens expose
no partially accepted payload or stale successful state.

Only tree validation allocates scratch space, through the actual native `idList`
class. There are no STL containers/helpers or inferred types in the converter.
The default 512 MiB budget accounts for the retained file, validator and scratch
allocation allowance. Depth is bounded to 256, configurable up to 4,096. A
64-million-reference work budget bounds repeated surface/index/lighting scans.
Cancellation is checked throughout long loops. Invalid or exhausted inputs fail
with an explicit error, lump and record, not a partial scene or single-area
fallback.

Directory ranges/overlap, record strides, model/brush/leaf/surface references,
active floats, patch dimensions, grid indices, PVS dimensions and rooted node
connectivity are validated before payload access. Tree traversal is iterative
and accepts valid backward-numbered children. Source solid leaves may have area
`-1`. Raven flare records can carry an unused zero fog index when there are no
fogs; it remains unchanged and is not treated as a receiving-surface reference.
Unused lightmap UV slots may contain nonfinite values; active slots must be valid.

## Tests and installed-source sweep

`openq4-q3-bsp-test` compiles the production reader and actual native `idList`
against a small C runtime support header. It exercises valid records, original
lighting preservation, reopening/failure state, backward trees, malformed
directories and references, PVS/patch/grid failures, unused flare fields, active
versus inactive NaNs, cancellation, depth, memory and work limits.

```text
python tools/build/meson_setup.py compile -C builddir openq4-q3-bsp-test
python tools/build/meson_setup.py test -C builddir openq4-q3-bsp --no-rebuild --print-errorlogs
```

The native fixture executable also accepts a BSP filename for input qualification;
it is a test driver, not a standalone production converter. The Python retail
audit takes explicit JK2/JK3 base directories, native reader, original identity
inventory and report arguments. It resolves later `assets*.pk3` precedence,
streams one reusable scratch BSP, checks SHA-256 identity, runs the native reader
and records failures. It never extracts archive paths into the filesystem and
rejects output destinations inside the supplied retail installations.

The installed sweep passed all **45 JK2 and 57 JK3 effective BSPs**; all 102 hashes
matched the prior explicit inventory and archive size/mtime metadata was
unchanged. Largest observed node depth was 90 (JK2) and 56 (JK3); scratch use was
at most 21,752 and 18,126 bytes respectively, in addition to the input buffer.
Kejim Post retains 19 lightmap pages and 32,993 grid records; Kejim Base retains
14 pages and 5,363 records. Reports, raw BSPs and logs remain ignored under the
reused `.tmp/jkx-rebuild/` area.

The production TU also compiled successfully into the Windows Clang 22.1.3
Release client and dedicated server. Native fixtures and fresh selected-command
clangd diagnostics pass (zero errors). Engine integration caught GDI's PLANES
macro collision; serialized-lump enum names now use a LUMP_ prefix and the
standalone fixture deliberately defines that Windows macro. Documentation source
links pass; generated HTML link checks remain skipped without Python-Markdown.

This stage qualifies source loading/structural validation only. It does not yet
export native geometry, materials, visibility, lighting or campaign behavior.
There is no placeholder `q3Convert` command: register the native tool when its
first real conversion operation is available. The complete lighting-experiments
reference remains in scope for the subsequent conversion components. Existing
staged scenes, saves and retail assets are unchanged. The sole active rebuild
plan remains [the roadmap](roadmap.md), under JKX-R06.
