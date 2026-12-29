# JKX BSP leak surveys

The [map list](../../src/tools/q3converter/Q3MapList.inc) admits new sealed
worlds for developer experiments only. A successful flood test says nothing
about mission scripts, match rules, spawn safety, navigation or lighting quality.
Pit2 derives from Pit and has no separate retail BSP.

| Retail BSPs | Sealed | Leaked | Existing playable | Experimental | Development |
|---|---:|---:|---:|---:|---:|
| Outcast (45) | 45 | 0 | 2 | 43 | 0 |
| Academy SP (34) | 34 | 0 | 2 | 32 | 0 |
| Academy MP (23) | 23 | 0 | 0 | 23 | 0 |
| Total (102) | 102 | 0 | 4 | 98 | 0 |

Final receipts matched the effective retail archive name and BSP CRC for
every entry. The five existing editor maps (Pit, Kejim Post, Yavin 1, Yavin
1b and Hoth 2) used isolated export stems. No existing bake was replaced.
Every other entry has loose editor output under `.install/jkx/maps/<title>/`.

## Retail export refresh

The original survey below records successful builds made at different times.
The first same-name refresh reproduced 44/45 Outcast and 55/57 Academy exports.
Its 99 successes included 73 changed map sources and 15 unchanged sources with
changed compiled files. Preserve both the original and refresh baselines when
checking subsequent compiler changes.

| Strict export | Cause | Focused result |
|---|---|---|
| Bespin Streets | BespinA_Action marker2 requested 87,664 ms of a 72,489 ms cue. Use Raven's EOF seek limit. | Sealed, 15 areas |
| T1 Fatal | The shipped officer voice reference lacks a sample. Both SP engines finish silent voice tasks. | Sealed, 1 area |
| T3 Hevil | A loop sets pitch from the current value of fakePlayerPitch. Resolve the live GET and wait for facing. | Sealed, 5 areas |

These are native survey exports with positive flooding and collision output.
They do not qualify gameplay. The first refresh also found 77 distinct
map/warning pairs for absent dependencies on 34 maps. These include 17
trigger sound references, 17 emission images, 12 debris references, eight
speakers, eight objective sounds, 13 script references, a patrol voice and
a breakable sound. Keep absent retail paths distinct from the unsupported
instructions inside scripts that do exist. A similarly named file in a
different directory is not sufficient evidence for a replacement.

## Integrated loose export

The E5 comparison used three isolated Vulkan workers and the staged JKX
executable. All 102 archive names and BSP CRCs matched the effective retail
inventory. Each comparison required a fresh profile source read, positive
flood, shadow optimization 1, render output and collision generation. Neither
AAS nor lighting was rebuilt. The earlier same-name refresh could read the
installed map ahead of the profile. Use its hashes as a baseline only.

| Compared with the installed refresh | Outcast | Academy |
|---|---:|---:|
| Strict exports sealed | 45/45 | 57/57 |
| Changed map / proc / cm files | 1 / 21 / 14 | 23 / 38 / 34 |
| Added or removed brush and patch shapes | 0 | 0 |
| Matching origin probes | 28,347 | 18,436 |
| Newly open / newly solid | 13 / 0 | 44 / 2 |
| Median elapsed seconds per worker job | 23.3 | 21.4 |

Seven net additional entities came from Korriban 1, T1 Fatal and T3 Hevil.
Both newly solid origins are nonblocking baked model pivots with flood
seeding disabled, a Yavin1b rock and a T2 Rogue Ysalamiri. Check visibility
in play. Area counts decreased on Academy1, FFA2, Yavin1 and Yavin1b.
No other area count changed.

The compiler now partitions partially covered leaves on retained brush
boundaries. Tightening all face tolerances instead opened Yavin Trial.
The native converter also distinguishes one-unit model collision prisms
from structural solids using triangle surfaces, draw links and original
BSP splitting planes. Q3Map2 records model clip detail separately from
the solid contents. Preserve the collision planes even when the model uses
a world texture. Yavin1b kept all 11,640 brushes and recovered the campaign
shield origin. Of 11,346 previously open samples 32 units above broad,
near-horizontal triangles in the pre-refresh world, only 36 sky samples
changed to solid. All 6,574 equivalent Yavin1 samples stayed open.

The loose publication verified 5,673 changed files, including 125 new
outputs for the three previously failing maps. The 5,293 changed material
files referenced 3,242 distinct quoted title or shared image paths checked
on disk. None used the old numbered image copies. Retired 171 unreferenced
copies identified by the preceding refresh manifest and matching hashes.
Local comparison tables, receipts and logs are under
`.install/map-survey/efull/`. Replacement backups and the retired image
manifest are under `.tmp/ru/pre-efull/`.

The integrated logs contained no missing DEF or MTR warnings. The two
outstanding duplicate sound names came from Outcast sentry declarations
colliding with Q4. Re-exporting the nine title-qualified shaders and
binding the three individual chatter requests cleared both warnings on
a post-publication Pit compile. The original survey logs retain them.
Counted once per map and diagnostic, 84 unsupported ICARUS bindings on
16 maps, 25 missing script references on seven maps and nine missing
ICARUS samples on seven maps remain. A sealed compile does not prove that
these encounters run. Keep the earlier dependency inventory separate.

## Final seal checks

All 102 retail BSPs have passed dmap. The final seven checks used normal
flooding, shadow optimization 1 and collision generation without AAS or baking.
Only T1 Sour required a fresh native export.

| Map | Original failure or regression check | Flooded leaves |
|---|---|---:|
| Yavin Courtyard | A slope expanded the child bounds and repeated plane 508 at Z = 0, losing brush 1331. | 4,577 |
| Yavin Temple | Brush 1487 split on its own plane 4186 and lost both halves at plane 4558. | 4,033 |
| Yavin Trial | Brush 2830 (primitive 2827) split on its own plane 6712 and lost both halves at plane 3306. | 4,822 |
| T1 Sour | Brush 1292 (primitive 1277) split on its own plane 2904 and lost both halves at plane 1604. Re-export excluded the recovered wall tank pivot from flooding. | 5,528 |
| Kejim Base | 16 areas and 27 inter-area portals retained. | 5,614 |
| T2 Dpred | Both areas retained. The player start now resolves to area 0. | 10,888 |
| CTF2 | Area count changed from 15 to 17. All 24 team starts and both flags resolve to area 0. Collision winding warnings remain. | 19,274 |

Dmap now restricts axial bounds updates to truly axial planes. A split on a
brush's own boundary uses its plane identity and orientation before testing
rounded vertices. The thin-overlap tolerance remains unchanged. These checks
cover compiled geometry only. They do not qualify a map for release.

## Earlier precision recheck

Five unchanged staged maps sealed with fresh render and collision output
using `dmap savePath shadowOpt 1 noAAS`. No lighting was baked. Hoth 3 and Vjun 2 required new exports.

| Map | Original failure | Flooded leaves |
|---|---|---:|
| Kejim Base | The 0.1-unit split tolerance skipped the back of brush 1418. | 5,518 |
| T2 Dpred | Portal 8 was displaced 0.009216 units from its plane at brush 4989. | 10,647 |
| CTF2 | The volume cutoff rejected valid fragments of brushes 2697, 2698 and 6442. | 19,291 |
| CTF3 | The previous pointfile crossed sky brush 7155. Precision changes alone sealed it. | 35,006 |
| Hoth 3 | World brush 4663 was skipped because it had no collision mask. | 13,730 |
| FFA1 | The existing export sealed with the updated compiler. | 3,136 |
| Vjun 2 | The previous export leaked through a 20-point path. The new export restored 11 world seals. | 9,634 |

Hoth 3 still leaked after the precision changes alone. The converter now
retains invisible world brushes with only Raven's OPAQUE content bit.
The re-export added one brush, with `opaque` and no solid flag in the
collision map. Collision winding-limit warnings remain. Across the 102
retail BSPs, Hoth 3 and Vjun 2 contain one and eleven such world brushes
respectively. The Vjun 2 recheck increased the world brush count from
6,149 to 6,160. All eleven restored brushes have only the opaque bit in the
collision map. Primitive 5701 still triggers collision winding-limit warnings.

CTF2 still reports collision winding limits on primitives 5903 and 7485.
For future leaks, set `dmap_traceLeak 1` before compiling to write a
`.leaktrace` beside the pointfile with portal vertices and brush split decisions.

## Flood seed recheck

Raven's SoF2Map sealed both `tools/tests/data/flood_zero_inside.map` and
`flood_zero_outside.map`. Moving only the outside probe to (32, 0, 0)
produced a leak. The fixtures keep a separate player start inside the room.
This documents the Raven compiler tested here. Q3Map2 leaked the outside
zero probe in both JK2 and JA modes.

The converter marks zero-origin entities with `noFlood`. In T2 Rancor,
inventory entity 369 has no authored position and stays at (0, 0, 0).
Nonzero pickups keep the one-unit floor offset. Generated global lights
and model pivots recovered from baked triangles also skip flood seeding.
FFA3 exposed the wall tank pivot `baked_md3_13` after the platform at zero
stopped seeding the void.

The nine re-exports produced fresh render and collision files with normal
flooding enabled, without navigation or lighting builds.

| Map | Flooded leaves |
|---|---:|
| Artus Detention | 9,948 |
| Duel Carbon | 393 |
| FFA Deathstar | 4,124 |
| FFA NS Hideout | 1,871 |
| T2 Rancor | 12,249 |
| T3 Rift | 9,120 |
| T3 Stamp | 4,489 |
| Vjun 3 | 13,839 |
| FFA3 | 10,900 |

## Jedi Outcast results

All 45 distinct BSPs in assets0, assets1, assets2 and assets5 sealed. The first survey recorded 33 sealed and 12 leaking maps.
Four more sealed after the material coverage correction below.
Kejim Post and Pit remain playable. FFA Raven is experimental. Kejim Base
sealed after the dmap precision changes and keeps its campaign recipe.

| Scope | Export | Sealed |
|---|---|---|
| SP | Grouped | artus_mine, cairn_assembly, cairn_bay, cairn_dock1, cairn_reactor, doom_comm, doom_detention, doom_shields, kejim_base, kejim_post, ns_hideout, yavin_canyon, yavin_courtyard, yavin_final, yavin_swamp, yavin_temple, yavin_trial |
| SP | Retained | artus_detention, artus_topside, bespin_platform, bespin_streets, bespin_undercity, ns_starpad, ns_streets, pit, valley |
| MP | Grouped | duel_bay, duel_bespin, duel_carbon, duel_hangar, duel_pit, duel_temple, duel_training, ffa_bespin, ffa_deathstar, ffa_imperial, ffa_ns_hideout, ffa_ns_streets, ffa_raven, ffa_yavin |
| MP | Retained | ctf_bespin, ctf_imperial, ctf_ns_streets, ctf_yavin, duel_jedi |

Grouped export stopped during surface-light conversion on both Artus Detention
and Topside, all three Bespin SP maps and Duel Jedi. Retained-light retries
sealed all six after the flood seed correction. The other retained entries were
tested directly with that setting.

### Corrected Outcast panel coverage

The `mapsjog` pointfiles crossed brushes carrying `textures/doomgiver/deathcon2`.
Raven draws a masked panel over an opaque backing. The generated alpha test
made Q4 classify the whole material as perforated. [dmap](../../src/tools/compilers/dmap/map.cpp)
requires every side of a brush to be opaque before the brush can seal the flood.
In Doom Comm the path exits through `trim2d` on side 0, yet the panel on side 1
determines coverage. Checking only the entry and exit faces would miss it.

The native converter now retains the mask and restores opaque coverage after
the layered draw stages. The `jo5` grouped exports produced byte-identical
`.map` files to the four leaking exports and sealed with fresh `.proc` and
`.cm` outputs. The table identifies the panel side on the first crossed brush.

| Map | Original seed | Source brush | Primitive | Side | Map line | Material slot | Flooded leaves before → after |
|---|---|---:|---:|---:|---:|---:|---:|
| cairn_dock1 | q3_light_5 | 3965 | 3965 | 1 | 48583 | 114 | 9842 → 6974 |
| doom_comm | q3_light_128 | 4177 | 4175 | 1 | 49865 | 33 | 13711 → 7449 |
| doom_detention | q3_light_33 | 4066 | 4066 | 3 | 49407 | 73 | 11627 → 6145 |
| doom_shields | q3_light_24 | 574 | 574 | 0 | 6926 | 43 | 6142 → 3283 |

## Academy results

All 57 BSPs passed native conversion. The [script changes](jkx-mission-source-inventory.md#academy-map-survey)
keep mandatory bindings strict. Both Korriban maps and Taspir 2 sealed.
Vjun 3 surface 9538 contains two coplanar strips with different UV axes.
Rasterizing the indexed triangles into the projector mask preserves both
sets of coordinates. Vjun 3 then reached dmap and sealed after the flood seed correction.

The Siege Hoth shield generator exported 47 solid patches on entity 750
with five material bindings, 3,000 health and its authored repair fields.
The map sealed. The log still flags missing objective announcements including
`40MOM012`, `40MOM013` and `40MOM014`. Optional effect and audio warnings
remain in each run log. No live mission or match qualification was performed.

### Earlier Academy campaign checks

Use `--title jk3` with the Academy base directory. This selects only campaign
BSPs. The Hoth checks exercise static scale triplets, specular detail on
lightmapped and masked surfaces, translucent glass, projected snow blends
and sky surfaces authored without an outer cube.

Both SP maps exported with grouped lights. Hoth 2 sealed with 25,765 flooded
leaves and fresh render and collision files. Its deferred E-Web script and
missing callback references still need campaign review. Hoth 3 leaked on three
runs with identical pointfiles. The flood seed was `q3_combat_point_1` at
`7008 -2048 280`. Neither map was baked or tested for gameplay.

```text
python tools/tests/jkx_map_survey.py --title jk3 --q4 "<Quake 4>" --base "<Academy>/GameData/base" --profile .tmp/jkx/test-profiles/compiler-bespin --run snow1 hoth2 hoth3
```

## Reproduction

Use the staged JKX executable, an existing isolated profile and a fresh run ID.
Omit map names to test every retail BSP. Append individual stems to test a subset.

```text
python tools/tests/jkx_map_survey.py --q4 "<Quake 4>" --base "<Outcast>/GameData/base" --profile .tmp/jkx/test-profiles/compiler-bespin --run outcast1
```

The runner enumerates the effective BSPs in retail PK3 order and passes unchanged
members to native `jkxQ3Convert scene` with `brush-world`. Grouped export uses
`trim-lights 8 64 surface-lights group-points`. Pit and runs with `--retained`
use the retail light path. Use a new run ID for each retry. Both paths use
`dmap savePath shadowOpt 1 noAAS` with normal flood checks. Neither bakes lighting.

Each receipt under `.tmp/jkx/<run>/` identifies the archive, member CRC, lighting
path, output sizes and log. Require a positive flood count and fresh nonempty
`.map`, `.proc` and `.cm` outputs. Inspect leak pointfiles under the profile's
`jkx/maps/<title>/<run>_<map>.lin`. The named entity starts the path to the void
and may be far from the opening.

## Loose editor survey

Use `tools/tests/jkx_map_survey.py --stage` with an isolated profile, a fresh
run ID and the installed retail base. Select Academy multiplayer with
`--title jk3 --mp`. The hidden Vulkan client runs the regular brush-world
exporter, then dmap with flood filling and collision enabled. No AAS or
lighting bake runs. The spool publishes the map last so conversion errors
cannot be counted as successful floods.

The per-map timeout defaults to 3,600 seconds. Large connected areas such as
the first area of `t1_danger` can spend over 1,000 seconds in dmap optimization.
A timeout leaves a failed receipt. Retry with a fresh run ID and a larger
`--timeout` if needed. Keep normal optimization and flood filling enabled.

Use `python tools/build/jkx_catalog.py --check-leaks` to check every
development pointfile against the retained evidence. The command also
rejects stale pointfiles beside experimental maps. A survey over an existing
map uses a unique stem and leaves the installed version and its bake alone.

Open new maps and matching leak pointfiles under `.install/jkx/maps/<title>/`.
Existing editor maps stay intact and are surveyed under a separate stem.
Receipts and logs live in `.install/map-survey/<run>/`. A failed conversion
is neither a leak nor evidence of a sealed map.

### Compare an installed retail export

Run the survey with `--compare` instead of `--stage`. Use a fresh run ID per
title and mode selection. Omit the final stem to compare the entire selection.

```text
python tools/tests/jkx_map_survey.py --compare --run cmpjo --q4 "<Quake 4>" --base "<Outcast>/GameData/base" --profile .tmp/jkx/test-profiles/compiler-bespin pit
```

Use `--title jk3` for Academy and add `--mp` for its multiplayer BSPs. The
converter uses catalog lighting and the real map stem in an isolated profile.
Use `--jobs 2` to compare two maps concurrently. Each worker uses a separate
profile and cache. The command writes logs and receipts under
`.install/map-survey/<run>/` and returns a failing status if any map fails.
Keep installed files in place throughout startup. Concurrent clients enumerate
the same declarations. The survey overlay hides the destination from the
converter while preserving access to its own writes. In ordinary filesystem
searches the installed map outranks the profile. For comparisons the native
`surveyCompile` command therefore runs dmap inside a second, read-only
overlay. It opens the profile map explicitly and supplies generated inputs
from the export transaction while compiler outputs go to the profile.
Require the compiler input receipt, a fresh map and a successful converter
log. A standalone `dmap savePath` only selects the output location.

The receipt compares source, render and collision hashes, brush planes, patch
control points, primitive definitions, entity keys, areas and portals.
`python tools/tests/jkx_map_compare.py old.map new.map` repeats the comparison
with sibling compiled files. Origin probes compare matching class and position
pairs against the render BSP. A change to solid warrants inspection, especially
for pickups. Neither the probe nor an increase in area count measures playable
space, pathfinding or collision. Staging, navigation and baking are separate.

### Finding the opening

For unexpected solid space, set `dmap_tracePoints` to a quoted list of
semicolon-separated XYZ triples before compiling. Clear it with an empty
string afterwards. Compare the filtered leaf with the filled leaf before
pruning. A point outside all listed opaque brushes can expose an oversized
solid leaf. A point that turns opaque only after filling instead indicates
an unreachable pocket. Use the same coordinates on both compiler builds.

Run `python tools/tests/jkx_leak_trace.py <map-path> --summary`
on the unedited map and its adjacent pointfile. Segment zero starts outside.
The source brush number is stable across conversion. The primitive index and
line number locate it in this particular export. A brush crossing needs a
material and solidity check. Opposing faces are candidates for an opening.
The entity named by dmap is a flood seed and need not be near the opening.

Generate a combined inspection table with `python tools/tests/jkx_leak_report.py`.
It reads the staged map and pointfile pairs and writes the index and detailed
face crossings to `.install/map-survey/leaks/`. Recreate it after each survey.
The JSON preserves entry and exit sides, plus all sides of each intersected
brush under `brushSides`. The current index lists only staged pointfiles.
Older JSON reports can remain as evidence after a map seals.

### Staged pointfile findings

After a complete survey run `python tools/tests/jkx_leak_report.py --update-docs`
to refresh the table below. Use the same command without the flag for partial
surveys. The first crossing is listed in void-to-seed order. Segment, world
primitive and side indices start at zero. File lines start at one.

For paths without a crossing the
tool searches for opposing bounded faces within 16 units, then expands the
nearest-face search for editor orientation. A distant reference can be
unrelated to the opening.

<!-- jkx-leak-report:start -->

| Map | Finding | Segment and worldspawn references |
|---|---|---|
| All retail BSPs | No staged pointfiles | - |

<!-- jkx-leak-report:end -->
