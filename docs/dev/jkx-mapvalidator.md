# Checking JKX world surfaces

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

The spatial index limits triangle comparisons to nearby geometry. Coplanar
triangles within 0.1 units subtract coverage once, even with overlapping draws.
Water accepts either winding. Uncovered fragments are clipped against the PROC
area tree, falling back to BSP clusters when the tree is absent. A sample deep
inside a solid source brush is suppressed. Reports require one square unit
of missing area and a fragment radius of at least 0.125 units. These checks
can miss thin gaps and areas incorrectly classified entirely solid.

With native tests enabled, build and run `mapvalidator-test`. For a known
before/after check use Yavin1b surface/triangle pairs 852/9 (terrain),
596/3 (bridge) and 961/0 (lake). The old export reports all three, the lake
fix removes 961/0 and the subsequent dmap fixes clear the other two.
