# Native scene material binding

The converter now connects [native material export](q3-converter-native-materials.md)
and the [effective shader library](q3-converter-native-library.md) to its native
collision/map/model output. This implements a material-bound scene path under
JKX-R06 in the [roadmap](roadmap.md). It does not yet qualify a complete retail
map, its lighting or campaign behavior.
The subsequent [implicit image stage](q3-converter-native-implicit.md) extends
automatic lookup to image-only surfaces; the initial evidence below retains its
stated scope and remaining authored-shader gates.

```
q3Convert scene <OS BSP path> <model index> <output stem> <retail base directory>
```

The existing five-argument diagnostic `scene` operation remains available. Adding
the explicit retail base directory enables material resolution. Source archives
remain outside the runtime SDK search path and inputs remain read-only.

## Conversion and ownership

The operation inventories drawable surfaces of the selected model, using named
Raven nodraw semantics and excluding flares. It resolves each used source shader
through the effective library, generates its supported native declaration,
copies image dependencies and retains the original shader descriptor. Stable
source shader indices appear in generated names (`<stem>_m<index>`) and the log.
Different source indices resolving to the same library definition share a native
material. Unused source shaders need no material export.

LWO export accepts an optional table indexed by original BSP shader ID. A used
entry must name a valid native material; it never silently falls back to a source
name. Table size, portable paths and missing used entries are validated before
serialization. Unused entries may be NULL. Native tags remain deterministically
sorted, with polygon ownership remapped consistently. Existing prefix-only LWO
export retains its behavior when no table is supplied.

Generated declarations and images use the material command's existing namespace;
the map retains source collision, player starts and entity provenance. This
increment deduplicates material aliases and image references within each material.
Image dependencies shared by different materials can still be copied separately;
scene-wide image deduplication remains open.

Any required unsupported shader operation, absent explicit shader definition,
missing image or failed native declaration check aborts the scene. Implicit
image-only source materials are not implemented yet. Failed exports remove only
new dependencies owned by the invocation and discard incomplete scene files.
Existing caller-owned outputs are preserved. This is reported-failure cleanup,
not a crash-atomic filesystem transaction. Declaration caches retained by the
engine after failure are not evidence of a delivered scene.

## Bounds

Source inventory, shader-library work, material planning/writing and native map/
model export share the operation's work budget. Default working memory remains
512 MiB; source BSP bytes, archive/library state, binding tables, generated-name
storage, dependency paths and temporary list growth are accounted. Archive and
library state is released before geometry export. These estimates cover converter
working state, not global renderer/declaration caches or whole-process RSS.

Generated images, source descriptors and native map/model/declaration files
share a 512 MiB output budget. Per-image and per-declaration limits remain in
force. A later native dmap invocation has its own compiler limits and outputs.
Scene output stems are limited to 200 bytes so indexed material names remain
portable and fit the native model tag limit. Failure reports remain explicit;
resource exhaustion never substitutes a partial scene or placeholder material.

## Validation evidence

Windows Clang 22.1.3 Release client/dedicated builds pass. Fresh clangd diagnostics
for the converter command and LWO writer are clean. All three registered native
converter test targets pass. LWO fixtures cover aliases, source-face ownership,
missing/unsafe bindings, inconsistent table sizes and unused nodraw bindings.
Positions, polygon winding, texture UVs, RGBA and stored normal chunks are
byte-identical before and after binding. This does not change the existing native
loader's normal-generation behavior or establish rendered normal fidelity.

The reproducible `tools/tests/q3_scene_native.py` harness uses original miniature
RBSP/PK3 fixtures, the fixed baseline runtime and converter-export profile. It
loads the standard quiet CFG, hides the window and reuses the shared image cache.
It requires already-staged matching binaries; it never stages over the playable
runtime. Example Windows invocation:

```
python tools/tests/q3_scene_native.py --runtime .tmp/runtime/baseline --q4-base "D:/games/steam/steamapps/common/Quake 4" --test-cfg .tmp/jkx/test-profiles/converter-export/jkx/jkx_test.cfg
```

The successful engine check loads two generated materials on six triangles:
eight vertices/four triangles on the opaque material and four vertices/two
triangles on the perforated material. A case-normalized source alias shares the
opaque material, and a nodraw surface requires no definition. Exported images
match the original fixture bytes; source hashes and deferred entity provenance
remain unchanged. Missing definitions, unsupported animation and pre-existing
map outputs exercise cleanup and ownership checks.

The generated closed room compiles with native `dmap shadowOpt 1`: six structural
brushes, four inside leaves, one native area and no leak. Logs, hashes and the
compact report remain in the reusable ignored scratch directory. No gameplay,
rendered appearance, retail scene, visibility conversion, authored-light export
or native grid bake is qualified by this fixture. Linux/macOS execution remains
open. The playable runtime, interactive saves and historical branches are intact.
