# JKX BSP leak surveys

The [map list](../../src/tools/q3converter/Q3MapList.inc) admits new sealed
worlds for developer experiments only. A successful flood test says nothing
about mission scripts, match rules, spawn safety, navigation or lighting quality.
Pit2 derives from Pit and has no separate retail BSP.

## Jedi Outcast results

Of 45 distinct BSPs in assets0, assets1, assets2 and assets5, 33 sealed and
12 leaked. The 30 new experimental entries use the lighting path that passed.
Kejim Post and Pit remain playable, FFA Raven remains a development arena, and
Kejim Base retains its separate experimental campaign entry despite the leak.

| Scope | Export | Sealed |
|---|---|---|
| SP | Grouped | artus_mine, cairn_assembly, cairn_bay, cairn_reactor, kejim_post, ns_hideout, yavin_canyon, yavin_final, yavin_swamp |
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
| cairn_dock1 | q3_light_5 |
| doom_comm | q3_light_128 |
| doom_detention | q3_light_33 |
| doom_shields | q3_light_24 |
| kejim_base | q3_light_19 |
| yavin_courtyard | q3_light_134 |
| yavin_temple | q3_light_15 |
| yavin_trial | q3_light_685 |
| duel_carbon | q3_plat_10 |
| ffa_deathstar | q3_plat_38 |
| ffa_ns_hideout | q3_mover_40 |

## Academy campaign checks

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

Open new maps and matching leak pointfiles under `.install/jkx/maps/<title>/`.
Existing editor maps stay intact and are surveyed under a separate stem.
Receipts and logs live in `.install/map-survey/<run>/`. A failed conversion
is neither a leak nor evidence of a sealed map.

### Finding the opening

Run `python tools/tests/jkx_leak_trace.py .install/jkx/maps/jk2/cairn_dock1.map --summary`
on the unedited map and its adjacent pointfile. Segment zero starts outside.
The source brush number is stable across conversion. The primitive index and
line number locate it in this particular export. A brush crossing needs a
material and solidity check. Opposing faces are candidates for an opening.
The entity named by dmap is a flood seed and need not be near the opening.

Generate a combined inspection table with `python tools/tests/jkx_leak_report.py`.
It reads the staged map and pointfile pairs and writes the index and detailed
face crossings to `.install/map-survey/leaks/`. Recreate it after each survey.
The JSON preserves entry and exit sides, including crossings where the first
face belongs to an unrelated interior partition.
