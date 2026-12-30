# Checking JKX maps

## Logical entities and ICARUS

Build the same native `mapvalidator` target used for surface checks. Run
the logic pass against the winning BSP from each retail installation and
either loose exports or generated banks. It does not read a PROC, bake,
compile, launch the game or modify the exports.

```text
python tools/build/meson_setup.py compile -C builddir mapvalidator
python tools/tests/jkx_map_logic.py builddir/mapvalidator.exe
python tools/jkx/mapvalidator.py --logic --jk2 "<Outcast GameData/base>" --jk3 "<Academy GameData/base>" --packs "<content/jkx>" --output .tmp/logic-packed
python tools/jkx/mapvalidator.py --logic --jk3 "<Academy GameData/base>" --stage .install/jkx --output .tmp/logic-loose jk3/yavin1b
```

The runner collects declaration files and program paths once per title.
If the generated pack directory lacks the project pack, it uses
`.install/jkx/jkx.pk4` when available. Check the input list in `report.md`
before comparing runs. The direct invocation is

```text
mapvalidator --logic jk3 yavin1b source.bsp export.map linked.script programs.txt report.tsv declarations.def
```

Use `-` for a map without a linked script. Supply the program inventory
as one path per line, e.g. `scripts/jk3/yavin1/roshspawn.script`, and the
concatenated entity definitions as the last input.

Compare `summary.json` by title, class, field and status. Drill down to
the per-map TSV using title, map, source entity ID, field and expected
name. For repeated script calls also compare the source location in
`binding`. ID -1 denotes a call without an identified source entity.
Rows overlap. In particular `scripted_npc` is a subset of `npc`,
`unmapped_program` checks inventory availability for missing scripted
entities and `unmapped_affect` checks their literal receiver references.

For both SP titles the validator also checks each generated combat or
cinematic actor spawner against its own source NPC. These checks emit
issue rows only. A matching `npc` row retains its original meaning even
when the spawner loses a field. Direct actors and helper entities sharing
a source ID do not supply a spawner's missing fields.

| Issue field | Retail expectation |
|---|---|
| `source_targetname` | `targetname` names the spawner for activation. |
| `spawn_actor_alias` | `NPC_targetname` names the child, independently of the spawner. |
| `spawn_on_start` | Unnamed spawners start automatically. Named ones wait for use. |
| `spawn_count` | Missing or zero retail `count` means one. Preserve finite repeats and unlimited `-1`. |
| `def_spawn_actor` | Each spawner needs a nonempty actor definition. |
| `spawner` | Review additional spawners with the same source ID. Separate sources may share an alias. |
| `cast_owner` | Check direct Outcast actors and triggered cast against their expected owner. Academy player doubles use the cinematic spawner only with flag 32. |
| `cast_profile` | Preserve the Outcast role across banks and prop variants. Bind an Academy player double to the scene's Jaden profile or the ordinary player double as appropriate. |
| `source_script_targetname` | Direct Outcast cast members retain the authored `NPC_targetname`. |

These checks use the source classname, NPC type and flags independently of
the converter. They cannot establish which pose played, whether a hand prop
appeared on the correct frame or which player appearance the runtime selected.

For single-player brush triggers, compare the original `trigger_once` or
`trigger_multiple` with the exported volume bearing the same source ID.
Check the full flag word and the three difficulty exclusions independently.
The audit checks actor and team restrictions, Use, facing direction,
inactive state, timing, repeatable exit actions, callback identity and
local effects. A sound set, noise or concealment volume can act without
a target. Missing local effects still produce findings.

`target_fanout` and `exit_fanout` count distinct authored receivers that
retain the requested name. A second helper for an already counted source
cannot replace an omitted receiver. Check unresolved edges against the
loaded profile inventory, skill and dynamic script assignments. Use
`tools/tests/jkx_trigger_rearm.py` for actual contact, timing and save
checks on Pit and Yavin1b.

Single-player worldspawn starts through a one-shot `world_spawn` runner.
For other scene entities, check `entity_spawn_function` independently
from their use callback. A `BS_*` value is a built-in order only for NPCs.
The navigation loader frees temporary waypoints before callback dispatch.
For doors, validate `target`, `target2`, `opentarget` and `closetarget`
against the corresponding opening, closing, opened and closed destinations.
A linked function alone cannot establish that a door reached its tag.

The behavior audit follows all 15 SP slots on direct actors and generated
spawners. It checks the linked entry or native `bs_*` value on the owning
entity. A separate `scriptName_SET_*` issue records a lost or changed
name that ICARUS GET can observe. The retail field `delayscript` maps to
`SET_DELAYEDSCRIPT`. Both campaigns omit MINDTRICK from GET. Direct
actors with the earlier `script_init` binding are identified in the reason
column. A reusable program in the inventory proves availability only.
The map must still link the callback. A generated function can legitimately
serve several actors using the same program.

The `parm1` through `parm16` rows compare the original strings with
`source_parmN` on that owner. Gaps, explicit empty strings and zero are
distinct. A shifted slot can produce both an unexpected and a missing
parameter. Matching fields on helper entities do not count.

For late changes, `rebind` includes behavior assignments through
`jkxSetScriptField` and actor callback `setKey` writes. Clears and native
behaviors are `builtin`. Receiver-dependent GET copies require runtime
review. Unrelated setters such as `SET_COUNT` no longer enter these totals.

- `matched` means the specific static check succeeded. An NPC identity
  match does not assert that every callback ran or that the right actor
  was present on a particular frame.
- `missing` flags a broken generated callback reference, a lost NPC
  parameter or a spawner mismatch. `unsupported` means a program exists without a recognized
  executable slot. `external` means the supplied inventory lacks that program.
- `builtin` and `excluded` distinguish native behavior or player aliases
  and known temporary entities. `unresolved` requires review. The traversal
  follows potential source edges from startup, touch, use and scripted
  roots. It cannot prove dynamic target selection, skill eligibility,
  conditional ordering or lifetime. Verify those in the game.

The command fails on invalid inputs or report errors. Findings are data
for review and comparison, not process failures.

### Full campaign comparison

Use the staged Release client with the maintained `staged_catalog()`
context from `tools/tests/jkx_setup_recipes.py`. In an isolated hidden
Vulkan worker with `jkx_worker 1`, run the following command once for
each title. Wait for one publication to finish before starting the other.

```text
jkxQ3Convert --title jk2 pack-install "<Outcast GameData/base>" --logic-copy
jkxQ3Convert --title jk3 pack-install "<Academy GameData/base>" --logic-copy
```

The optional flag writes the native scene store's maps, linked scripts,
programs and declarations to `<profile>/jkx/products/logic/<title>`
before writing the map and campaign PK4s. Supply a fresh capture directory
for each title. Never use a partial capture from a failed publication.
Both outputs share the same conversion. This checks packaging and binding
preservation without a second full asset conversion. Individual standalone
scene exports remain a separate check.

```text
python tools/jkx/mapvalidator.py --logic --jk2 "<Outcast GameData/base>" --jk3 "<Academy GameData/base>" --capture "<profile>/jkx/products/logic" --output .tmp/logic-loose
python tools/jkx/mapvalidator.py --logic --jk2 "<Outcast GameData/base>" --jk3 "<Academy GameData/base>" --packs "<profile>/jkx/products" --output .tmp/logic-packed
python tools/jkx/mapvalidator_compare.py --baseline .tmp/ib0-baseline --packs .tmp/logic-packed --loose .tmp/logic-loose --output .tmp/logic-comparison
python tools/tests/jkx_mapvalidator_compare.py
```

Check the exact source identities in `summary.json` before accepting a
loss. The comparison rejects missing maps, source BSP drift, lost linked
scripts and unequal loose and packed findings. `findings.tsv` gives the
review owner and check for each outstanding row. For an explained baseline
change, pass `--exceptions <file.json>` with a list of objects containing
the exact report `id`, `owner`, `reason` and `check`. Duplicate, unused
and incomplete entries fail. An exception cannot waive a disagreement
between loose and packed outputs.

For the IB0 to IB10 comparison use `--exceptions tools/jkx/ib10_reviews.json`.
This records both exports of nine missing retail runner programs and two
non-NPC `BS_WANDER` fields previously reported as unresolved. Each ID
includes the map CRC, export, source field and exact status change. Keep
these dependencies visible in the findings. A newer baseline needs its
own review.

Generated skip numbers can shift when a receiver is added. An actor group
can also take the number of an earlier actor that shares its program.
Compare renamed groups only when the complete sets of literal calls match
uniquely, including repeated calls, roles, nested RUN paths and offsets.
For actor callbacks the original source actors must retain their programs.
Compare individual result statuses after resolving these names.

A receiver retained without a retail program needs matching source aliases,
the original script name, an explicit PK3 miss and no generated program
in the inventory before it counts as external. A programless authored
receiver is excluded from executable callback coverage. Neither condition
proves runtime activation.

## World surfaces

Build the standalone native tool alongside the converter. The audit reads loose
maps and text version 4 PROCs from `.install/jkx/maps`. It never launches JKX,
compiles geometry or writes to the stage.

```text
python tools/build/meson_setup.py compile -C builddir mapvalidator
python tools/jkx/mapvalidator.py --jk2 "<Outcast GameData/base>" --jk3 "<Academy GameData/base>" --output .tmp/map-audit
```

Choose a new output directory for each run. Omit a title to audit only the other
one, or append catalog IDs such as `jk3/yavin1b`. For one older export supply
`--map-file`, `--proc-file` and the matching `--receipt` if available. The runner
extracts each winning BSP unchanged and removes the temporary copy. For a direct
comparison without a converter surface receipt, use the four required arguments.

```text
mapvalidator source.bsp export.map compiled.proc report.tsv [surface-receipt.tsv]
mapvalidator --materials room.map room.proc
```

## Reading the results

Start with `report.md`. Check the BSP identity and timestamps in `summary.json`.
Each TSV row identifies one source triangle, its material, a possible source
brush and local side, uncovered area in square game units and a sample point.
Radius measures clearance within one uncovered fragment. Splits can reduce it.
Look at the sample in the editor and confirm visibility from playable space.

The report ranks samples separately from attributing them to a tool. **Inspect**
lists samples with at least one unit of clearance and no nearby explanation.
**Nearby** has the same clearance but a matching material within half a unit
or a crossing surface along the probe. **Narrow** retains smaller samples, including genuine openings. The
ranked tables show up to ten examples per group. Use the TSV for every triangle.

The neighbor column distinguishes a matching exported brush plane, a parallel
face, a nearby edge and a crossing. For a one-sided exported brush, a
crossing means the segment from the sample to the area probe 0.125 units
outward intersects the interior of a differently textured slope. For example,
Duel2 surfaces 2756 and 2759 meet sloped panels about 0.059 units in front
of both samples. Moving the probe inward globally would lose the known Yavin1b
bridge and terrain gaps. Keep the samples and their full missing area. Distance is in game units, with âˆ’1 for no match. A
neighbor explains only a sample point and never changes measured coverage.

At a shoreline the validator also checks the reverse probe. Both the water
sample and its reverse probe must be inside a compiled solid before a
front-facing slope can explain the sample. Yavin Canyon surface 13705
meets the rendered rock about 0.048 units above the water sample. An
exposed underside stays eligible for inspection.

An `opposing-solid` sample faces a flush, opaque retail brush. Mapvalidator
looks just in front of the draw to choose the BSP leaf, then checks the
original point against every brush plane. All three source vertices must
lie on the opposing plane, and the sample must sit inside the other sides.
The report retains the missing area and assigns the sample to nearby or
narrow. For example, Duel Jedi coolant faces 527 and 531 meet the rock
of brush 43. Artus Topside faces 189 and 192 sit beneath sloping caulk
without a flush plane and still require inspection.

For a welded corner, the validator can project the sample onto a directly
linked side if two vertices support the plane, all three are within half a unit,
the normals agree and the projected point is inside the brush. The projected
flag records this attribution. Reported coordinates remain on the retail mesh.

* **dmap** means a matching textured brush fragment contains the sample in the
  editable export. Check clipping, material behavior and compiler input age.
* **converter** means a source brush was identified but the corresponding
  textured fragment could not be located in the export.
* **uncertain** means there was insufficient evidence for a unique attribution.
  Treat any brush number on these rows as a lead only.

These are investigation candidates. Intentional edits, occlusion, alternate
materials, external models and stale PROCs can all produce differences.
The validator compares world planar faces and brush-linked triangle meshes with
area models and generated render brushes using BSP shader slots. It skips patches,
unlinked model meshes, inline movers, sky, fog, nodraw and receipt exclusions.
Material-only mode checks presence in area models for simple hand-built rooms.

The spatial index limits triangle comparisons to nearby geometry. Only the
portion of an aligned triangle within 0.1 units of the source plane contributes
coverage. A distant vertex on a merged triangle cannot reject the entire face.
Overlapping draws subtract coverage only once.
Water accepts either winding. Uncovered fragments are clipped against the PROC
area tree, falling back to BSP clusters when the tree is absent. A sample deep
inside a solid source brush is suppressed. Reports require one square unit
of missing area and a fragment radius of at least 0.125 units. These checks
can miss thin gaps and areas incorrectly classified entirely solid.

Single-area maps normally omit the PROC tree. Raven clusters can include
space that dmap filled, so check large groups of findings against a diagnostic
compile before changing geometry. In an isolated profile, run for example
`dmap savePath validationNodes noAAS shadowOpt 1 jk2/pit`. This retains the
pruned solid boundaries after the model section. Keep these diagnostic files
out of the playable stage. Pass `--proc-root <profile>/jkx/maps` to audit a
batch against the staged exports. Every selected map must have its PROC under
that root. Compare the model sections independently when testing older builds.

To keep the ordinary playable PROC, set `dmap_writeValidationTree 1` before
running `dmap savePath noAAS shadowOpt 1 jk2/pit` in the isolated profile.
Single-area maps then write a separate `.nodes` file. Pass it with `--tree`
for a single replay or use `--tree-root <profile>/jkx/maps` to pick up available
trees in a batch. Keep each tree with the compile that produced it. The
validator rejects a different geometry CRC or a PROC with an embedded tree.
The CRC cannot distinguish compiler revisions of the same geometry.

On the initial survey Pit and Academy Duel2 retained identical model sections.
Using compiled leaves reduced their inspect counts from 116 to zero and from
7,750 to seven respectively. This only explains the samples inside solid space.

With native tests enabled, build and run `mapvalidator-test`. For a known
before/after check use Yavin1b surface/triangle pairs 852/9 (terrain),
596/3 (bridge) and 961/0 (lake). The old export reports all three, the lake
fix removes 961/0 and the subsequent dmap fixes clear the other two.

## Converter evidence

A `compiled-curve` receipt means the converter found a smooth planar draw
batch with no brush or patch owner. Dmap inlines its indexed model. Validate
the resulting triangles normally. On Academy FFA5 this restored all 96
high-priority samples. An inlined model does not add a collision hull.

The same model preserves flat, unowned `models/` batches (`compiled-model`)
and indexed translucent panes that the brush exporter could not represent
(`compiled-pane`). Pane vertices must agree with the source side's material,
normal and plane. Unlinked siblings must also fit the entire hull because
they lack an explicit owner. Keep testing these faces against actual PROC geometry.
On Korriban 2 the inspect count fell from 479 to 13, on Siege Korriban
from 824 to 196 and on T3 Stamp from 1,333 to 25.

A `compiled-shared` receipt identifies a planar draw linked to several
brush sides including a render-only brush. The converter keeps the original
brush collision and emits the indexed drawing once. This restored all 145
flagged grating triangles on T2 Dpred. T3 Stamp reached zero inspect
findings after the combined pane and shared draw changes.

A `replaced-by-sun` receipt identifies a shaft used to reconstruct window
sunlight. Only exclude these surfaces if the map also has the generated
parallel sun. Academy1 has 192 such triangle samples. Other maps using
the same material still require inspection.

## Tracing a sample through dmap

Set `dmap_tracePoints` to a quoted list of world points separated by semicolons
before compiling. Include a nearby covered control point. Compare the source
winding, open leaf fragments and accumulated hull before inspecting the area,
prelight, optimization and final triangle records. A triangle marked empty by
the optimizer can reflect coverage already lost in the hull. The trace is off
by default. Use point coordinates from the TSV since plane numbers can change.

Two Yavin1b examples illustrate the distinction.

* On brush 10854, surface 840 triangles 35 and 36 share a snapped vertex.
  The converter recovers the original terrain corner from the adjacent
  triangle. Check that the exported side uses the ground material and the PROC
  covers the original unsplit brush plane. Comparing with the displaced vertex
  alone still reports a nearby sample.
* On brush 10949, compare `-542.7687 2140.3061 -188.002` with
  `-542.7687 2140.3061 -180`. The lower open fragment spans both points.
  A repeated corner in the upper fragment used to make the accumulated hull
  cross itself and drop coverage at the lower sample. Dmap now removes exact
  consecutive XYZ duplicates, including a repeated closing point, before
  adding a visible fragment to the hull. Both probes should remain covered
  through the final triangle pass.

## Installed map qualification at d17ad60e98

The initial read-only audit reported 142,365 Inspect samples. That count
includes false positives. Changes to the converter, dmap and the coverage
tests all contributed to the reduction.

All 110 maps sealed in fresh dmap runs without baking. The installed audit
covered 45 Outcast and 57 Academy retail maps plus seven derived maps. The
remaining room, `jk3/yavin_relief`, has no source BSP and passed the material
check for leaves, wood, blocks and rock. No maps were skipped.

Run the audit above with `--tree-root <compile-output>/maps` to include
matching diagnostic nodes while reading the installed PROCs. The final pass
examined 2,132,053 source triangles and recorded zero Inspect, 1,030 Nearby
and 13,842 Narrow samples. Of the lower-priority samples, 720 lacked a unique
owner. These remain available for visual investigation. The check cannot
rule out every sub-unit gap or establish gameplay readiness.

The mesh pass removes repeated opaque draw triangles in imported worlds.
Compare each PROC against a control with the pass disabled. Keep the first
occurrence of each cyclic draw-index triple in order, preserving reversed
winding, seams, vertex attributes, materials, area records and shadows.
Across the 110 comparisons, 809 surfaces in 83 maps lost 8,366 duplicate
triangles out of 3,452,318 draw triangles, saving 118,974 bytes in text PROCs.

Staging replaced 90 PROCs and eight collision files. Hash checks verified
all 600 files in the map tree, including unchanged editable sources, lighting
and navigation. Pit, Duel1 and T1 Inter retained older PROC timestamps because
their installed bytes already matched the fresh builds.
