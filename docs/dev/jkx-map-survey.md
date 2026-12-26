# JKX BSP leak surveys

The [map list](../../src/tools/q3converter/Q3MapList.inc) admits new sealed
worlds for developer experiments only. A successful flood test says nothing
about mission scripts, match rules, spawn safety, navigation or lighting quality.
Pit2 derives from Pit and has no separate retail BSP.

| Retail BSPs | Sealed | Leaked | Existing playable | Experimental | Development |
|---|---:|---:|---:|---:|---:|
| Outcast (45) | 37 | 8 | 2 | 35 | 8 |
| Academy SP (34) | 26 | 8 | 2 | 24 | 8 |
| Academy MP (23) | 19 | 4 | 0 | 19 | 4 |
| Total (102) | 82 | 20 | 4 | 78 | 20 |

Final receipts matched the effective retail archive name and BSP CRC for
every entry. The five existing editor maps (Pit, Kejim Post, Yavin 1, Yavin
1b and Hoth 2) used isolated export stems. No existing bake was replaced.
Every other entry has loose editor output under `.install/jkx/maps/<title>/`.

## Jedi Outcast results

Of 45 distinct BSPs in assets0, assets1, assets2 and assets5, **37 sealed and
eight leaked**. The first survey recorded 33 sealed and 12 leaking maps.
Four more sealed after the material coverage correction below.
Kejim Post and Pit remain playable. FFA Raven is experimental. Kejim Base
retains its separate campaign recipe with development status because it leaks.

| Scope | Export | Sealed |
|---|---|---|
| SP | Grouped | artus_mine, cairn_assembly, cairn_bay, cairn_dock1, cairn_reactor, doom_comm, doom_detention, doom_shields, kejim_post, ns_hideout, yavin_canyon, yavin_final, yavin_swamp |
| SP | Retained | artus_topside, bespin_platform, bespin_streets, bespin_undercity, ns_starpad, ns_streets, pit, valley |
| MP | Grouped | duel_bay, duel_bespin, duel_hangar, duel_pit, duel_temple, duel_training, ffa_bespin, ffa_imperial, ffa_ns_streets, ffa_raven, ffa_yavin |
| MP | Retained | ctf_bespin, ctf_imperial, ctf_ns_streets, ctf_yavin, duel_jedi |

Grouped export stopped during surface-light conversion on both Artus Detention
and Topside, all three Bespin SP maps and Duel Jedi. Retained-light retries
sealed five of these. Artus Detention leaked. The other retained entries were
tested directly with that setting.

| Leak | Flood seed |
|---|---|
| artus_detention | q3_sun_0 |
| kejim_base | q3_light_19 |
| yavin_courtyard | q3_light_134 |
| yavin_temple | q3_light_15 |
| yavin_trial | q3_light_685 |
| duel_carbon | q3_plat_10 |
| ffa_deathstar | q3_plat_38 |
| ffa_ns_hideout | q3_mover_40 |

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
sets of coordinates. Vjun 3 then reached dmap and leaked.

The Siege Hoth shield generator exported 47 solid patches on entity 750
with five material bindings, 3,000 health and its authored repair fields.
The map sealed. The log still flags missing objective announcements including
`40MOM012`, `40MOM013` and `40MOM014`. Optional effect and audio warnings
remain in each run log. No live mission or match qualification was performed.

| Leaking map | Flood seed | Leaking map | Flood seed |
|---|---|---|---|
| hoth3 | q3_combat_point_1 | t1_sour | baked_md3_2 |
| t2_dpred | q3_runner_6 | t2_rancor | q3_mover_196 |
| t3_rift | q3_sun_0 | t3_stamp | q3_mover_4 |
| vjun2 | q3_ref_tag_player_safe | vjun3 | q3_placed_model_381 |
| ctf2 | q3_placed_model_10 | ctf3 | q3_placed_model_1 |
| ffa1 | q3_origin_1 | ffa3 | q3_plat_134 |

Nine pointfiles cross a brush interior. Vjun 2 passes between opposing
faces. For the other ten the table reports a nearby face for orientation
only. Check entity placement as well as geometry. Vjun 3's retail ammo
rack 381 has no origin key and seeds the flood at zero. Its nearest face
is over 392 units away. No evidence identifies that face as the cause.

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

### Finding the opening

Run `python tools/tests/jkx_leak_trace.py .install/jkx/maps/jk2/yavin_trial.map --summary`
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

The three Outcast Yavin paths first leave brushes through `textures/yavin/temple_vines2`.
On all three brushes, sides 2 and 5 use the same opaque diffuse material
and the other four sides use the generated opaque collision material.
Kejim Base exits through `textures/kejim/newfloor_kej` on side 2. CTF2's first
crossing has opaque collision material on all six sides. CTF3 exits through
`textures/mp/s_fatalsky`. Inspect all sides and dmap's clipping and rejection
diagnostics before attributing these crossings to a material.

For paths without a crossing the
tool searches for opposing bounded faces within 16 units, then expands the
nearest-face search for editor orientation. A distant reference can be
unrelated to the opening.

<!-- jkx-leak-report:start -->

| Map | Finding | Segment and worldspawn references |
|---|---|---|
| `jk2/artus_detention` | Unresolved. Nearest face 104.00000 units away. No interior crossing. | nearby 0 source brush 6355, primitive 6354, side 3, line 76536, `textures/jk2/artus_detention/collision/opaque` |
| `jk2/duel_carbon` | Unresolved. Nearest face 33.03973 units away. No interior crossing. | nearby 0 source brush 29, primitive 29, side 1, line 379, `textures/jk2/duel_carbon/collision/opaque/surface_8` |
| `jk2/ffa_deathstar` | Unresolved. Nearest face 658.29146 units away. No interior crossing. | nearby 0 source brush 2243, primitive 2235, side 0, line 27232, `textures/jk2/ffa_deathstar/collision/opaque` |
| `jk2/ffa_ns_hideout` | Unresolved. Nearest face 51.84427 units away. No interior crossing. | nearby 0 source brush 1155, primitive 1155, side 0, line 14034, `textures/jk2/ffa_ns_hideout/collision/opaque` |
| `jk2/kejim_base` | 4 interior crossings. Check material coverage and compiler brush rejection. | entry 3 source brush 1418, primitive 1408, side 3, line 17162, `textures/jk2/kejim_base/collision/opaque`<br>exit 3 source brush 1418, primitive 1408, side 2, line 17161, `textures/jk2/kejim_base_m11/material` |
| `jk2/yavin_courtyard` | 4 interior crossings. Check material coverage and compiler brush rejection. | entry 6 source brush 1331, primitive 1331, side 4, line 15408, `textures/jk2/yavin_courtyard/collision/opaque`<br>exit 6 source brush 1331, primitive 1331, side 5, line 15409, `textures/jk2/yavin_courtyard_m54/material` |
| `jk2/yavin_temple` | 3 interior crossings. Check material coverage and compiler brush rejection. | entry 6 source brush 1690, primitive 1690, side 4, line 19868, `textures/jk2/yavin_temple/collision/opaque`<br>exit 6 source brush 1690, primitive 1690, side 5, line 19869, `textures/jk2/yavin_temple_m61/material` |
| `jk2/yavin_trial` | 1 interior crossing. Check material coverage and compiler brush rejection. | entry 3 source brush 2769, primitive 2766, side 4, line 33325, `textures/jk2/yavin_trial/collision/opaque`<br>exit 3 source brush 2769, primitive 2766, side 5, line 33326, `textures/jk2/yavin_trial_m54/material` |
| `jk3/ctf2` | 5 interior crossings. Check material coverage and compiler brush rejection. | entry 3 source brush 2697, primitive 2697, side 1, line 29737, `textures/jk3/ctf2/collision/opaque`<br>exit 5 source brush 2697, primitive 2697, side 3, line 29739, `textures/jk3/ctf2/collision/opaque` |
| `jk3/ctf3` | 4 interior crossings. Check material coverage and compiler brush rejection. | entry 1 source brush 7155, primitive 7155, side 5, line 79543, `textures/jk3/ctf3/collision/opaque/surface_12`<br>exit 1 source brush 7155, primitive 7155, side 0, line 79538, `textures/jk3/ctf3_m15/material` |
| `jk3/ffa1` | 3 interior crossings. Check material coverage and compiler brush rejection. | entry 2 source brush 1251, primitive 1251, side 5, line 15164, `textures/jk3/ffa1/collision/opaque`<br>exit 2 source brush 1251, primitive 1251, side 3, line 15162, `textures/jk3/ffa1/collision/opaque/surface_8` |
| `jk3/ffa3` | Unresolved. Nearest face 20.57973 units away. No interior crossing. | nearby 0 source brush 2146, primitive 2146, side 1, line 24667, `textures/jk3/ffa3/collision/opaque/surface_8` |
| `jk3/hoth3` | 4 interior crossings. Check material coverage and compiler brush rejection. | entry 5 source brush 6647, primitive 6631, side 4, line 79704, `textures/jk3/hoth3/collision/solid_translucent`<br>exit 5 source brush 6647, primitive 6631, side 5, line 79705, `textures/jk3/hoth3/collision/solid_translucent` |
| `jk3/t1_sour` | Unresolved. Nearest face 0.00000 units away. No interior crossing. | nearby 2 source brush 2260, primitive 2245, side 1, line 27212, `textures/jk3/t1_sour/collision/opaque` |
| `jk3/t2_dpred` | 2 interior crossings. Check material coverage and compiler brush rejection. | entry 8 source brush 4989, primitive 4989, side 4, line 60432, `textures/jk3/t2_dpred/collision/opaque/surface_8`<br>exit 8 source brush 4989, primitive 4989, side 3, line 60431, `textures/jk3/t2_dpred_m91/material` |
| `jk3/t2_rancor` | Unresolved. Nearest face 8.00000 units away. No interior crossing. | nearby 0 source brush 6044, primitive 6044, side 4, line 71815, `textures/jk3/t2_rancor/collision/opaque/surface_8` |
| `jk3/t3_rift` | Unresolved. Nearest face 208.00000 units away. No interior crossing. | nearby 1 source brush 64, primitive 64, side 0, line 830, `textures/jk3/t3_rift/collision/opaque/surface_8` |
| `jk3/t3_stamp` | Unresolved. Nearest face 16.00000 units away. No interior crossing. | nearby 0 source brush 2176, primitive 2176, side 0, line 26621, `textures/jk3/t3_stamp_m0/material` |
| `jk3/vjun2` | Unresolved. Opposing faces 16.00000 units apart. Clearance unverified. | candidate 3 source brush 5509, primitive 5498, side 0, line 66805, `textures/jk3/vjun2/collision/opaque/surface_8`<br>candidate 3 source brush 2874, primitive 2870, side 0, line 35127, `textures/jk3/vjun2_m11/material` |
| `jk3/vjun3` | Unresolved. Nearest face 392.02228 units away. No interior crossing. | nearby 0 source brush 3870, primitive 3870, side 1, line 43834, `textures/jk3/vjun3/collision/opaque/surface_64` |

<!-- jkx-leak-report:end -->
