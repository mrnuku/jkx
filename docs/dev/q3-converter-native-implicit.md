# Native implicit image materials

Many JK map surfaces reference an image directly without an authored shader
definition. The native converter now handles this path in both automatic
single-material lookup and [scene material binding](q3-converter-native-scene-materials.md),
under JKX-R06 in the [roadmap](roadmap.md).
The subsequent [surface metadata stage](q3-converter-native-surfaces.md) adds
compiled feedback profiles and advances the Kejim probes past the metadata
failures recorded below.

```
q3Convert material <retail base directory> - <material/image name> <output stem>
q3Convert scene <OS BSP path> <model index> <output stem> <retail base directory>
```

Explicit definitions always take precedence. If a definition exists but contains
unsupported operations, conversion still fails; a readable same-name image must
not hide that failure. An explicit shader-member selector retains its existing
strict behavior. Only absence of a definition in automatic lookup enables the
implicit path, and the referenced source image must resolve and pass archive
reading/integrity checks. No placeholder image is invented.

## Native representation

`PlanImplicitMaterial` creates one opaque native diffuse receiver using the
existing flat-normal/specular material profile. It casts shadows and receives
native lighting. Source baked lightmaps and vertex illumination are not added.
This native relighting choice is counted as an approximation; matching the
original baked appearance is not implied.

The plan explicitly identifies its implicit provenance, with no authored shader
index or source stage. Its source artifact uses `.image`, containing the
normalized original image/material name. It never fabricates a `.shader` artifact
or pretends an image-only material carried authored emission metadata. Reserved
lightmap/white-image names and unsafe paths are rejected as implicit sources.

Scene binding shares case/slash-normalized implicit aliases. Required entries
still use the existing stable source-shader-index naming and bounded output
ownership. Implicit sky surfaces are rejected instead of becoming opaque diffuse
receivers; explicit sky conversion remains open. Missing images, failed native
parsing and unsupported explicit operations retain the scene cleanup policy.
Name/alias storage and alias-search work are included in the scene budgets.

## Evidence and limits

Windows Clang 22.1.3 Release client and dedicated builds pass. Fresh selected-file
clangd checks are clean, and all three registered converter test targets pass.
Native fixtures cover implicit plans/declarations, normalization, rejected
reserved/unsafe names, false authored provenance, limits and cancellation.

The expanded original scene harness checks automatic standalone conversion and a
scene mixing explicit and implicit materials. A differently cased/backslashed
source alias shares the implicit material. The native model loader reports the
expected four vertices/two triangles on the explicit receiver and eight vertices/
four triangles on the implicit receiver. Copied images match the fixture bytes;
`.image` records survive and no fake authored shader is generated. Missing images
and unsupported explicit animation still fail with cleanup, even when that
unsupported definition has a readable same-name image. The original closed-room
native dmap check remains sealed.

Real JK2 automatic conversions also pass native declaration parsing for:

| Source | Resolved image | SHA-256 |
| --- | --- | --- |
| `textures/imp_mine/panelling2` | `textures/imp_mine/panelling2.jpg` | `2c5d3ea3a4511ac2ea26b153cbfb318d97a0ed6d06d0d51c78fe37e820a6c398` |
| `textures/impdetention/metalpanel1c` | `textures/impdetention/metalpanel1c.jpg` | `b97db556ddd631a0d4c78e7784df848dbefeb1287d6bc17c1687692d62c59cd1` |

Both copied identities match independent retail ZIP reads. Input archive size/
modification metadata remains unchanged. The probes use the fixed hidden baseline
runtime, quiet test profile and shared cache; playable content and saves are
untouched. Raw inputs, generated assets and reports remain local and ignored.

Actual bounded scene attempts now pass their initial image-only surfaces but
still fail honestly on authored operations: Kejim Post stops at `surfaceparm`
(`metalsteps`) in `textures/kejim/metal`; Kejim Base stops at
`q3map_nolightmap` in its first authored trim material. No partial scene or newly
generated dependencies survive those reported failures. The source BSP hashes
are `7758dd300182c96fc99bba3aa65ef2fba48daacf77d10a66af3c98429725fa48`
and `fc08f6e381a374b6df84a6613392b93b5c944dafb75accce9b0d09fd5a023ee6`,
respectively. Full retail material coverage and rendered appearance remain open,
as do authored lighting, grids, visibility and rebuilt campaign qualification.
Native Linux/macOS execution remains unqualified.

## Academy survey behavior

For a BSP texture with no explicit shader and no matching image, the Academy
renderer resolves the implicit lookup to its default shader. The converter
reproduces the 16 × 16 bordered image from `R_CreateDefaultImage` and reports
the missing source. This case is limited to extensionless non-sky BSP texture
names under `textures/`. An image that exists but cannot be decoded still fails.

Surface emission is a separate compiler input. For missing Academy light
images the converter checks the authored editor image, then the shader image
and finally q3map2's white default, warning on substitution. The resulting
light is independent of the visible default image.

Sky cloud layers use Raven's shell projection and texture modifiers. Sight
surfaces use the active Academy viewer's power state. Neither condition changes
the static flood used by the [map survey](jkx-map-survey.md).
