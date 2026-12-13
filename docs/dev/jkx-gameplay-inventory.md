# JKX gameplay source inventory

Compare OpenJK 260c59c2 (both SP games and JK3MP) and Raven JK2MP 85f5846 with JKX. SDK delta rows include inherited methods in changed files. Inspect the diff against 9453fe45b before attributing a method to JKX.

[Player](jkx-player-source-inventory.md) · [Combat](jkx-combat-source-inventory.md) · [World](jkx-world-source-inventory.md) · [Presentation](jkx-presentation-source-inventory.md) · [Systems](jkx-systems-source-inventory.md) · [Npc](jkx-npc-source-inventory.md) · [Jedi](jkx-jedi-source-inventory.md) · [Saber](jkx-saber-source-inventory.md) · [Weapon](jkx-weapon-source-inventory.md) · [Force](jkx-force-source-inventory.md) · [Mission](jkx-mission-source-inventory.md) · [Network](jkx-network-source-inventory.md) · [Modes](jkx-modes-source-inventory.md) · [Bots](jkx-bots-source-inventory.md)

The [parity dashboard](jkx-parity.md) separates source review, implementation and gameplay evidence.

## Decision ownership

Count each registered outcome once, including partial work. Q4 owns inherited decisions, JKX owns mod decisions even when calling native services, and Q4+JKX means both supply rules. Retain and extract subdivide the mixed column. SDK share counts Q4 and mixed among attributed outcomes only. Missing and unresolved stay visible. Exclusions are omitted. These unweighted counts measure neither code volume nor parity.

| Variant | Q4 | Q4+JKX | JKX | Missing | Unresolved | Retain | Extract | SDK share |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 11 | 11 | 235 | 0 | 93 | 11 | 0 | 8.6% |
| JK2MP | 25 | 6 | 124 | 14 | 117 | 3 | 3 | 20.0% |
| JK3SP | 0 | 8 | 14 | 2 | 334 | 8 | 0 | 36.4% |
| JK3MP | 0 | 0 | 0 | 10 | 403 | 0 | 0 | — |

Each subsystem links to its decision matrix. Cells give Q4 / Q4+JKX / JKX counts. A dash means no attributed outcomes.

| Subsystem | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---|---|---|---|
| [Bots](jkx-bots-source-inventory.md#decision-ownership) | — | 3 / 4 / 20 | — | — |
| [Combat](jkx-combat-source-inventory.md#decision-ownership) | 1 / 1 / 3 | — | — | — |
| [Force](jkx-force-source-inventory.md#decision-ownership) | 0 / 0 / 18 | 0 / 0 / 20 | — | — |
| [Jedi](jkx-jedi-source-inventory.md#decision-ownership) | 0 / 0 / 40 | — | — | — |
| [Mission](jkx-mission-source-inventory.md#decision-ownership) | 1 / 5 / 29 | — | 0 / 3 / 8 | — |
| [Modes](jkx-modes-source-inventory.md#decision-ownership) | — | 0 / 0 / 1 | — | — |
| [Network](jkx-network-source-inventory.md#decision-ownership) | — | 4 / 2 / 4 | — | — |
| [Npc](jkx-npc-source-inventory.md#decision-ownership) | 0 / 1 / 41 | — | 0 / 0 / 2 | — |
| [Player](jkx-player-source-inventory.md#decision-ownership) | 3 / 2 / 6 | 18 / 0 / 6 | — | — |
| [Presentation](jkx-presentation-source-inventory.md#decision-ownership) | 0 / 0 / 12 | 0 / 0 / 13 | 0 / 0 / 2 | — |
| [Saber](jkx-saber-source-inventory.md#decision-ownership) | 0 / 0 / 41 | 0 / 0 / 39 | 0 / 0 / 1 | — |
| [Systems](jkx-systems-source-inventory.md#decision-ownership) | 3 / 2 / 1 | — | 0 / 1 / 0 | — |
| [Weapon](jkx-weapon-source-inventory.md#decision-ownership) | 0 / 0 / 28 | 0 / 0 / 21 | — | — |
| [World](jkx-world-source-inventory.md#decision-ownership) | 3 / 0 / 16 | — | 0 / 4 / 1 | — |

### Academy ownership planning

One plan per applicable responsibility. Confirmed requires a matching observed path. Expected records a proposed owner supported by retail evidence. Undecided leaves the choice open. Plans contribute zero coverage or verification credit.

| Variant | Confirmed Q4 | Confirmed mixed | Confirmed JKX | Expected Q4 | Expected mixed | Expected JKX | Undecided |
|---|---:|---:|---:|---:|---:|---:|---:|
| JK3SP | 0 | 4 | 10 | 0 | 0 | 1 | 258 |
| JK3MP | 0 | 0 | 0 | 0 | 1 | 2 | 318 |

## Source files

The companion `.tmp/gameplay-inventory.ownership.json` links decisions to source anchors and forecasts.

[Yavin dependency inventory](jkx-sp-parity.md#academy-mission-dependencies) covers both Academy scenes and ICARUS programs.

Run `python tools/jkx/gameplay_inventory.py --write` from the repository root. The local JSON records start line, kind, name and end line for definitions, fields, prototypes, variables, parameters, enums, constants and calls. The C++ syntax parser sees inactive branches and macros. Counts describe source coverage, not verified behavior. The owner is a starting point for mixed files.

Cited counts function starts with an exact line reference in the subsystem crosswalks. SDK touched counts functions intersecting at least one current upstream-diff line. This includes modifications inside inherited functions and excludes pure deletions. Uncited headers are split by the presence of parsed function bodies. Fields exclude method prototypes. Missing specialized AI uses the non-Jedi dispatch audit. A Q4 replacement names the host service, without claiming that every retail decision in the file is represented.

| Source | File | Primary review | Disposition | Functions | Cited | SDK touched | Fields |
|---|---|---|---|---:|---:|---:|---:|
| jk2sp | [references/OpenJK/codeJK2/game/ai.h](../../references/OpenJK/codeJK2/game/ai.h) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 4 | 4 | — | 21 |
| jk2sp | [references/OpenJK/codeJK2/game/AI_Atst.cpp](../../references/OpenJK/codeJK2/game/AI_Atst.cpp) | [npc](jkx-npc-source-inventory.md) | Missing specialized AI | 10 | 10 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/AI_Default.cpp](../../references/OpenJK/codeJK2/game/AI_Default.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 15 | 15 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/AI_Droid.cpp](../../references/OpenJK/codeJK2/game/AI_Droid.cpp) | [npc](jkx-npc-source-inventory.md) | Partial actor coverage | 14 | 14 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/AI_GalakMech.cpp](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp) | [npc](jkx-npc-source-inventory.md) | Partial actor coverage | 14 | 14 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/AI_Grenadier.cpp](../../references/OpenJK/codeJK2/game/AI_Grenadier.cpp) | [npc](jkx-npc-source-inventory.md) | Missing specialized AI | 11 | 11 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/AI_Howler.cpp](../../references/OpenJK/codeJK2/game/AI_Howler.cpp) | [npc](jkx-npc-source-inventory.md) | Missing specialized AI | 9 | 9 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 12 | 12 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/AI_Interrogator.cpp](../../references/OpenJK/codeJK2/game/AI_Interrogator.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 10 | 10 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/AI_Jedi.cpp](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp) | [jedi](jkx-jedi-source-inventory.md) | Crosswalk reference | 56 | 56 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/AI_Mark1.cpp](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp) | [npc](jkx-npc-source-inventory.md) | Missing specialized AI | 16 | 16 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/AI_Mark2.cpp](../../references/OpenJK/codeJK2/game/AI_Mark2.cpp) | [npc](jkx-npc-source-inventory.md) | Missing specialized AI | 10 | 10 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/AI_MineMonster.cpp](../../references/OpenJK/codeJK2/game/AI_MineMonster.cpp) | [npc](jkx-npc-source-inventory.md) | Missing specialized AI | 9 | 9 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/AI_Remote.cpp](../../references/OpenJK/codeJK2/game/AI_Remote.cpp) | [npc](jkx-npc-source-inventory.md) | Missing specialized AI | 11 | 11 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/AI_Seeker.cpp](../../references/OpenJK/codeJK2/game/AI_Seeker.cpp) | [npc](jkx-npc-source-inventory.md) | Missing specialized AI | 11 | 11 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/AI_Sentry.cpp](../../references/OpenJK/codeJK2/game/AI_Sentry.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 12 | 12 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/AI_Sniper.cpp](../../references/OpenJK/codeJK2/game/AI_Sniper.cpp) | [npc](jkx-npc-source-inventory.md) | Missing specialized AI | 15 | 15 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 31 | 31 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/AI_Utils.cpp](../../references/OpenJK/codeJK2/game/AI_Utils.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 23 | 23 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/anims.h](../../references/OpenJK/codeJK2/game/anims.h) | [player](jkx-player-source-inventory.md) | Crosswalk reference | 2 | 2 | — | 5 |
| jk2sp | [references/OpenJK/codeJK2/game/b_local.h](../../references/OpenJK/codeJK2/game/b_local.h) | [systems](jkx-systems-source-inventory.md) | Unreviewed inline definitions | 5 | 0 | — | 6 |
| jk2sp | [references/OpenJK/codeJK2/game/b_public.h](../../references/OpenJK/codeJK2/game/b_public.h) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 4 | 4 | — | 117 |
| jk2sp | [references/OpenJK/codeJK2/game/bg_local.h](../../references/OpenJK/codeJK2/game/bg_local.h) | [player](jkx-player-source-inventory.md) | Declarations and data | 0 | 0 | — | 12 |
| jk2sp | [references/OpenJK/codeJK2/game/bg_misc.cpp](../../references/OpenJK/codeJK2/game/bg_misc.cpp) | [player](jkx-player-source-inventory.md) | Crosswalk reference | 11 | 3 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/bg_pangles.cpp](../../references/OpenJK/codeJK2/game/bg_pangles.cpp) | [player](jkx-player-source-inventory.md) | Crosswalk reference | 9 | 6 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/bg_panimate.cpp](../../references/OpenJK/codeJK2/game/bg_panimate.cpp) | [player](jkx-player-source-inventory.md) | Crosswalk reference | 56 | 46 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/bg_pmove.cpp](../../references/OpenJK/codeJK2/game/bg_pmove.cpp) | [player](jkx-player-source-inventory.md) | Crosswalk reference | 96 | 63 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/bg_public.h](../../references/OpenJK/codeJK2/game/bg_public.h) | [player](jkx-player-source-inventory.md) | Crosswalk reference | 4 | 4 | — | 36 |
| jk2sp | [references/OpenJK/codeJK2/game/bg_slidemove.cpp](../../references/OpenJK/codeJK2/game/bg_slidemove.cpp) | [player](jkx-player-source-inventory.md) | Q4 player physics | 2 | 2 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/boltons.h](../../references/OpenJK/codeJK2/game/boltons.h) | [systems](jkx-systems-source-inventory.md) | Declarations and data | 0 | 0 | — | 6 |
| jk2sp | [references/OpenJK/codeJK2/game/bset.h](../../references/OpenJK/codeJK2/game/bset.h) | [systems](jkx-systems-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/bstate.h](../../references/OpenJK/codeJK2/game/bstate.h) | [systems](jkx-systems-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/channels.h](../../references/OpenJK/codeJK2/game/channels.h) | [systems](jkx-systems-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/dmstates.h](../../references/OpenJK/codeJK2/game/dmstates.h) | [systems](jkx-systems-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/events.h](../../references/OpenJK/codeJK2/game/events.h) | [systems](jkx-systems-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/fields.h](../../references/OpenJK/codeJK2/game/fields.h) | [systems](jkx-systems-source-inventory.md) | Declarations and data | 0 | 0 | — | 4 |
| jk2sp | [references/OpenJK/codeJK2/game/g_active.cpp](../../references/OpenJK/codeJK2/game/g_active.cpp) | [player](jkx-player-source-inventory.md) | Crosswalk reference | 36 | 19 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_breakable.cpp](../../references/OpenJK/codeJK2/game/g_breakable.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 19 | 2 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_camera.cpp](../../references/OpenJK/codeJK2/game/g_camera.cpp) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 5 | 3 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_client.cpp](../../references/OpenJK/codeJK2/game/g_client.cpp) | [player](jkx-player-source-inventory.md) | Crosswalk reference | 27 | 16 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_cmds.cpp](../../references/OpenJK/codeJK2/game/g_cmds.cpp) | [network](jkx-network-source-inventory.md) | Crosswalk reference | 29 | 12 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_combat.cpp](../../references/OpenJK/codeJK2/game/g_combat.cpp) | [combat](jkx-combat-source-inventory.md) | Crosswalk reference | 42 | 25 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_functions.cpp](../../references/OpenJK/codeJK2/game/g_functions.cpp) | [systems](jkx-systems-source-inventory.md) | Crosswalk reference | 8 | 2 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_functions.h](../../references/OpenJK/codeJK2/game/g_functions.h) | [systems](jkx-systems-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_fx.cpp](../../references/OpenJK/codeJK2/game/g_fx.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 18 | 8 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_headers.h](../../references/OpenJK/codeJK2/game/g_headers.h) | [systems](jkx-systems-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_ICARUS.cpp](../../references/OpenJK/codeJK2/game/g_ICARUS.cpp) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 13 | 2 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_icarus.h](../../references/OpenJK/codeJK2/game/g_icarus.h) | [mission](jkx-mission-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_inventory.cpp](../../references/OpenJK/codeJK2/game/g_inventory.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 6 | 3 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_itemLoad.cpp](../../references/OpenJK/codeJK2/game/g_itemLoad.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 14 | 2 | — | 2 |
| jk2sp | [references/OpenJK/codeJK2/game/g_items.cpp](../../references/OpenJK/codeJK2/game/g_items.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 28 | 20 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_items.h](../../references/OpenJK/codeJK2/game/g_items.h) | [weapon](jkx-weapon-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_local.h](../../references/OpenJK/codeJK2/game/g_local.h) | [systems](jkx-systems-source-inventory.md) | Crosswalk reference | 4 | 4 | — | 54 |
| jk2sp | [references/OpenJK/codeJK2/game/g_main.cpp](../../references/OpenJK/codeJK2/game/g_main.cpp) | [systems](jkx-systems-source-inventory.md) | Crosswalk reference | 30 | 8 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_mem.cpp](../../references/OpenJK/codeJK2/game/g_mem.cpp) | [systems](jkx-systems-source-inventory.md) | Q4 allocator | 3 | 3 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_misc.cpp](../../references/OpenJK/codeJK2/game/g_misc.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 78 | 19 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_misc_model.cpp](../../references/OpenJK/codeJK2/game/g_misc_model.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 12 | 2 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_missile.cpp](../../references/OpenJK/codeJK2/game/g_missile.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 14 | 8 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_mover.cpp](../../references/OpenJK/codeJK2/game/g_mover.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 51 | 32 | — | 4 |
| jk2sp | [references/OpenJK/codeJK2/game/g_nav.cpp](../../references/OpenJK/codeJK2/game/g_nav.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 41 | 41 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_nav.h](../../references/OpenJK/codeJK2/game/g_nav.h) | [npc](jkx-npc-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_navigator.cpp](../../references/OpenJK/codeJK2/game/g_navigator.cpp) | [npc](jkx-npc-source-inventory.md) | Q4 AAS routing | 97 | 7 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_navigator.h](../../references/OpenJK/codeJK2/game/g_navigator.h) | [npc](jkx-npc-source-inventory.md) | Q4 AAS routing | 9 | 0 | — | 24 |
| jk2sp | [references/OpenJK/codeJK2/game/g_navnew.cpp](../../references/OpenJK/codeJK2/game/g_navnew.cpp) | [npc](jkx-npc-source-inventory.md) | Q4 AAS routing | 13 | 13 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_object.cpp](../../references/OpenJK/codeJK2/game/g_object.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 5 | 4 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_objectives.cpp](../../references/OpenJK/codeJK2/game/g_objectives.cpp) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 5 | 3 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_public.h](../../references/OpenJK/codeJK2/game/g_public.h) | [systems](jkx-systems-source-inventory.md) | Declarations and data | 0 | 0 | — | 161 |
| jk2sp | [references/OpenJK/codeJK2/game/g_ref.cpp](../../references/OpenJK/codeJK2/game/g_ref.cpp) | [systems](jkx-systems-source-inventory.md) | Crosswalk reference | 14 | 2 | — | 2 |
| jk2sp | [references/OpenJK/codeJK2/game/g_roff.cpp](../../references/OpenJK/codeJK2/game/g_roff.cpp) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 7 | 3 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_roff.h](../../references/OpenJK/codeJK2/game/g_roff.h) | [mission](jkx-mission-source-inventory.md) | Declarations and data | 0 | 0 | — | 22 |
| jk2sp | [references/OpenJK/codeJK2/game/g_savegame.cpp](../../references/OpenJK/codeJK2/game/g_savegame.cpp) | [systems](jkx-systems-source-inventory.md) | Q4 serialization | 22 | 2 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_session.cpp](../../references/OpenJK/codeJK2/game/g_session.cpp) | [modes](jkx-modes-source-inventory.md) | Crosswalk reference | 5 | 5 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_shared.h](../../references/OpenJK/codeJK2/game/g_shared.h) | [systems](jkx-systems-source-inventory.md) | Crosswalk reference | 22 | 22 | — | 371 |
| jk2sp | [references/OpenJK/codeJK2/game/g_spawn.cpp](../../references/OpenJK/codeJK2/game/g_spawn.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 18 | 12 | — | 6 |
| jk2sp | [references/OpenJK/codeJK2/game/g_svcmds.cpp](../../references/OpenJK/codeJK2/game/g_svcmds.cpp) | [network](jkx-network-source-inventory.md) | Crosswalk reference | 18 | 7 | — | 6 |
| jk2sp | [references/OpenJK/codeJK2/game/g_target.cpp](../../references/OpenJK/codeJK2/game/g_target.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 48 | 29 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/G_Timer.cpp](../../references/OpenJK/codeJK2/game/G_Timer.cpp) | [systems](jkx-systems-source-inventory.md) | Crosswalk reference | 16 | 2 | — | 3 |
| jk2sp | [references/OpenJK/codeJK2/game/g_trigger.cpp](../../references/OpenJK/codeJK2/game/g_trigger.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 35 | 22 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_turret.cpp](../../references/OpenJK/codeJK2/game/g_turret.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 36 | 36 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_usable.cpp](../../references/OpenJK/codeJK2/game/g_usable.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 7 | 6 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_utils.cpp](../../references/OpenJK/codeJK2/game/g_utils.cpp) | [systems](jkx-systems-source-inventory.md) | Crosswalk reference | 54 | 34 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_weapon.cpp](../../references/OpenJK/codeJK2/game/g_weapon.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 17 | 11 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/g_weaponLoad.cpp](../../references/OpenJK/codeJK2/game/g_weaponLoad.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 46 | 1 | — | 6 |
| jk2sp | [references/OpenJK/codeJK2/game/genericparser2.cpp](../../references/OpenJK/codeJK2/game/genericparser2.cpp) | [systems](jkx-systems-source-inventory.md) | Crosswalk reference | 10 | 2 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/genericparser2.h](../../references/OpenJK/codeJK2/game/genericparser2.h) | [systems](jkx-systems-source-inventory.md) | Unreviewed inline definitions | 9 | 0 | — | 8 |
| jk2sp | [references/OpenJK/codeJK2/game/ghoul2_shared.h](../../references/OpenJK/codeJK2/game/ghoul2_shared.h) | [systems](jkx-systems-source-inventory.md) | Unreviewed inline definitions | 17 | 0 | — | 65 |
| jk2sp | [references/OpenJK/codeJK2/game/NPC.cpp](../../references/OpenJK/codeJK2/game/NPC.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 42 | 42 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/NPC_behavior.cpp](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 21 | 21 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/NPC_combat.cpp](../../references/OpenJK/codeJK2/game/NPC_combat.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 43 | 42 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/NPC_goal.cpp](../../references/OpenJK/codeJK2/game/NPC_goal.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 7 | 7 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/npc_headers.h](../../references/OpenJK/codeJK2/game/npc_headers.h) | [npc](jkx-npc-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/NPC_misc.cpp](../../references/OpenJK/codeJK2/game/NPC_misc.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 2 | 2 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/NPC_move.cpp](../../references/OpenJK/codeJK2/game/NPC_move.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 11 | 11 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/NPC_reactions.cpp](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 12 | 12 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/NPC_senses.cpp](../../references/OpenJK/codeJK2/game/NPC_senses.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 28 | 28 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/NPC_sounds.cpp](../../references/OpenJK/codeJK2/game/NPC_sounds.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 2 | 2 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/NPC_spawn.cpp](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 68 | 68 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/NPC_stats.cpp](../../references/OpenJK/codeJK2/game/NPC_stats.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 17 | 17 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/NPC_utils.cpp](../../references/OpenJK/codeJK2/game/NPC_utils.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 23 | 23 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/objectives.h](../../references/OpenJK/codeJK2/game/objectives.h) | [mission](jkx-mission-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/Q3_Interface.cpp](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 192 | 19 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/Q3_Interface.h](../../references/OpenJK/codeJK2/game/Q3_Interface.h) | [mission](jkx-mission-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/Q3_Registers.cpp](../../references/OpenJK/codeJK2/game/Q3_Registers.cpp) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 18 | 3 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/Q3_Registers.h](../../references/OpenJK/codeJK2/game/Q3_Registers.h) | [mission](jkx-mission-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/say.h](../../references/OpenJK/codeJK2/game/say.h) | [systems](jkx-systems-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/statindex.h](../../references/OpenJK/codeJK2/game/statindex.h) | [systems](jkx-systems-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/surfaceflags.h](../../references/OpenJK/codeJK2/game/surfaceflags.h) | [systems](jkx-systems-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/teams.h](../../references/OpenJK/codeJK2/game/teams.h) | [systems](jkx-systems-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/w_local.h](../../references/OpenJK/codeJK2/game/w_local.h) | [systems](jkx-systems-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/weapons.h](../../references/OpenJK/codeJK2/game/weapons.h) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 0 | 0 | — | 42 |
| jk2sp | [references/OpenJK/codeJK2/game/wp_atst.cpp](../../references/OpenJK/codeJK2/game/wp_atst.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 3 | 3 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/wp_blaster_rifle.cpp](../../references/OpenJK/codeJK2/game/wp_blaster_rifle.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 2 | 2 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/wp_bot_laser.cpp](../../references/OpenJK/codeJK2/game/wp_bot_laser.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 1 | 1 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/wp_bowcaster.cpp](../../references/OpenJK/codeJK2/game/wp_bowcaster.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 3 | 3 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/wp_bryar_pistol.cpp](../../references/OpenJK/codeJK2/game/wp_bryar_pistol.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 1 | 1 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/wp_demp2.cpp](../../references/OpenJK/codeJK2/game/wp_demp2.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 5 | 5 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/wp_det_pack.cpp](../../references/OpenJK/codeJK2/game/wp_det_pack.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 3 | 3 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/wp_disruptor.cpp](../../references/OpenJK/codeJK2/game/wp_disruptor.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 4 | 4 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/wp_emplaced_gun.cpp](../../references/OpenJK/codeJK2/game/wp_emplaced_gun.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 1 | 1 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/wp_flechette.cpp](../../references/OpenJK/codeJK2/game/wp_flechette.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 7 | 7 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/wp_melee.cpp](../../references/OpenJK/codeJK2/game/wp_melee.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 1 | 1 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/wp_repeater.cpp](../../references/OpenJK/codeJK2/game/wp_repeater.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 3 | 3 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/wp_rocket_launcher.cpp](../../references/OpenJK/codeJK2/game/wp_rocket_launcher.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 2 | 2 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/wp_saber.cpp](../../references/OpenJK/codeJK2/game/wp_saber.cpp) | [saber](jkx-saber-source-inventory.md) | Crosswalk reference | 65 | 65 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/wp_saber.h](../../references/OpenJK/codeJK2/game/wp_saber.h) | [saber](jkx-saber-source-inventory.md) | Crosswalk reference | 0 | 0 | — | 10 |
| jk2sp | [references/OpenJK/codeJK2/game/wp_stun_baton.cpp](../../references/OpenJK/codeJK2/game/wp_stun_baton.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 1 | 1 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/wp_thermal.cpp](../../references/OpenJK/codeJK2/game/wp_thermal.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 6 | 6 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/game/wp_trip_mine.cpp](../../references/OpenJK/codeJK2/game/wp_trip_mine.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 6 | 6 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/animtable.h](../../references/OpenJK/codeJK2/cgame/animtable.h) | [presentation](jkx-presentation-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_camera.cpp](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 37 | 15 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_camera.h](../../references/OpenJK/codeJK2/cgame/cg_camera.h) | [mission](jkx-mission-source-inventory.md) | Declarations and data | 0 | 0 | — | 53 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_consolecmds.cpp](../../references/OpenJK/codeJK2/cgame/cg_consolecmds.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 10 | 6 | — | 2 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_credits.cpp](../../references/OpenJK/codeJK2/cgame/cg_credits.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 15 | 1 | — | 12 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_draw.cpp](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 38 | 22 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_drawtools.cpp](../../references/OpenJK/codeJK2/cgame/cg_drawtools.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 15 | 12 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_effects.cpp](../../references/OpenJK/codeJK2/cgame/cg_effects.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 11 | 9 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_ents.cpp](../../references/OpenJK/codeJK2/cgame/cg_ents.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 32 | 22 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_event.cpp](../../references/OpenJK/codeJK2/cgame/cg_event.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 8 | 5 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_info.cpp](../../references/OpenJK/codeJK2/cgame/cg_info.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 4 | 2 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_lights.cpp](../../references/OpenJK/codeJK2/cgame/cg_lights.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 3 | 3 | — | 3 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_local.h](../../references/OpenJK/codeJK2/cgame/cg_local.h) | [presentation](jkx-presentation-source-inventory.md) | Declarations and data | 0 | 0 | — | 219 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_localents.cpp](../../references/OpenJK/codeJK2/cgame/cg_localents.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 16 | 11 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_main.cpp](../../references/OpenJK/codeJK2/cgame/cg_main.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 63 | 30 | — | 8 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_marks.cpp](../../references/OpenJK/codeJK2/cgame/cg_marks.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 5 | 5 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_media.h](../../references/OpenJK/codeJK2/cgame/cg_media.h) | [presentation](jkx-presentation-source-inventory.md) | Declarations and data | 0 | 0 | — | 192 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_players.cpp](../../references/OpenJK/codeJK2/cgame/cg_players.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 53 | 23 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_playerstate.cpp](../../references/OpenJK/codeJK2/cgame/cg_playerstate.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 5 | 5 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_predict.cpp](../../references/OpenJK/codeJK2/cgame/cg_predict.cpp) | [network](jkx-network-source-inventory.md) | Q4 player prediction | 11 | 8 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_public.h](../../references/OpenJK/codeJK2/cgame/cg_public.h) | [presentation](jkx-presentation-source-inventory.md) | Declarations and data | 0 | 0 | — | 11 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_scoreboard.cpp](../../references/OpenJK/codeJK2/cgame/cg_scoreboard.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 4 | 2 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_servercmds.cpp](../../references/OpenJK/codeJK2/cgame/cg_servercmds.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 11 | 5 | — | 2 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_snapshot.cpp](../../references/OpenJK/codeJK2/cgame/cg_snapshot.cpp) | [network](jkx-network-source-inventory.md) | Q4 snapshots | 9 | 7 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_syscalls.cpp](../../references/OpenJK/codeJK2/cgame/cg_syscalls.cpp) | [presentation](jkx-presentation-source-inventory.md) | Q4 module interface | 111 | 11 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_text.cpp](../../references/OpenJK/codeJK2/cgame/cg_text.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 9 | 4 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_view.cpp](../../references/OpenJK/codeJK2/cgame/cg_view.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 32 | 21 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/cg_weapons.cpp](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 28 | 18 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/FX_ATSTMain.cpp](../../references/OpenJK/codeJK2/cgame/FX_ATSTMain.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 5 | 1 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/FX_Blaster.cpp](../../references/OpenJK/codeJK2/cgame/FX_Blaster.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 4 | 4 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/FX_Bowcaster.cpp](../../references/OpenJK/codeJK2/cgame/FX_Bowcaster.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 3 | 3 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/FX_BryarPistol.cpp](../../references/OpenJK/codeJK2/cgame/FX_BryarPistol.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 6 | 6 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/FX_DEMP2.cpp](../../references/OpenJK/codeJK2/cgame/FX_DEMP2.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 5 | 4 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/FX_Disruptor.cpp](../../references/OpenJK/codeJK2/cgame/FX_Disruptor.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 3 | 3 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/FX_Emplaced.cpp](../../references/OpenJK/codeJK2/cgame/FX_Emplaced.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 3 | 2 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/FX_Flechette.cpp](../../references/OpenJK/codeJK2/cgame/FX_Flechette.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 4 | 4 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/FX_HeavyRepeater.cpp](../../references/OpenJK/codeJK2/cgame/FX_HeavyRepeater.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 6 | 6 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/FX_RocketLauncher.cpp](../../references/OpenJK/codeJK2/cgame/FX_RocketLauncher.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 4 | 4 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/FxPrimitives.cpp](../../references/OpenJK/codeJK2/cgame/FxPrimitives.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 48 | 12 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/FxPrimitives.h](../../references/OpenJK/codeJK2/cgame/FxPrimitives.h) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 95 | 1 | — | 75 |
| jk2sp | [references/OpenJK/codeJK2/cgame/FxScheduler.cpp](../../references/OpenJK/codeJK2/cgame/FxScheduler.cpp) | [presentation](jkx-presentation-source-inventory.md) | Q4 effect scheduling | 22 | 1 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/FxScheduler.h](../../references/OpenJK/codeJK2/cgame/FxScheduler.h) | [presentation](jkx-presentation-source-inventory.md) | Q4 effect scheduling | 30 | 0 | — | 90 |
| jk2sp | [references/OpenJK/codeJK2/cgame/FxSystem.cpp](../../references/OpenJK/codeJK2/cgame/FxSystem.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 15 | 1 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/FxSystem.h](../../references/OpenJK/codeJK2/cgame/FxSystem.h) | [presentation](jkx-presentation-source-inventory.md) | Declarations and data | 0 | 0 | — | 5 |
| jk2sp | [references/OpenJK/codeJK2/cgame/FxTemplate.cpp](../../references/OpenJK/codeJK2/cgame/FxTemplate.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 64 | 1 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/FxUtil.cpp](../../references/OpenJK/codeJK2/cgame/FxUtil.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 27 | 1 | — | 2 |
| jk2sp | [references/OpenJK/codeJK2/cgame/FxUtil.h](../../references/OpenJK/codeJK2/cgame/FxUtil.h) | [presentation](jkx-presentation-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/cgame/strip_objectives.h](../../references/OpenJK/codeJK2/cgame/strip_objectives.h) | [mission](jkx-mission-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/icarus/BlockStream.cpp](../../references/OpenJK/codeJK2/icarus/BlockStream.cpp) | [mission](jkx-mission-source-inventory.md) | Partial via conversion and SDK scripts | 38 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/icarus/blockstream.h](../../references/OpenJK/codeJK2/icarus/blockstream.h) | [mission](jkx-mission-source-inventory.md) | Partial via conversion and SDK scripts | 13 | 0 | — | 11 |
| jk2sp | [references/OpenJK/codeJK2/icarus/icarus.h](../../references/OpenJK/codeJK2/icarus/icarus.h) | [mission](jkx-mission-source-inventory.md) | Partial via conversion and SDK scripts | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/icarus/Instance.cpp](../../references/OpenJK/codeJK2/icarus/Instance.cpp) | [mission](jkx-mission-source-inventory.md) | Partial via conversion and SDK scripts | 31 | 2 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/icarus/instance.h](../../references/OpenJK/codeJK2/icarus/instance.h) | [mission](jkx-mission-source-inventory.md) | Partial via conversion and SDK scripts | 1 | 0 | — | 11 |
| jk2sp | [references/OpenJK/codeJK2/icarus/Interface.cpp](../../references/OpenJK/codeJK2/icarus/Interface.cpp) | [mission](jkx-mission-source-inventory.md) | Partial via conversion and SDK scripts | 1 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/icarus/interface.h](../../references/OpenJK/codeJK2/icarus/interface.h) | [mission](jkx-mission-source-inventory.md) | Partial via conversion and SDK scripts | 0 | 0 | — | 41 |
| jk2sp | [references/OpenJK/codeJK2/icarus/Interpreter.cpp](../../references/OpenJK/codeJK2/icarus/Interpreter.cpp) | [mission](jkx-mission-source-inventory.md) | Partial via conversion and SDK scripts | 54 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/icarus/interpreter.h](../../references/OpenJK/codeJK2/icarus/interpreter.h) | [mission](jkx-mission-source-inventory.md) | Partial via conversion and SDK scripts | 3 | 0 | — | 15 |
| jk2sp | [references/OpenJK/codeJK2/icarus/module.h](../../references/OpenJK/codeJK2/icarus/module.h) | [mission](jkx-mission-source-inventory.md) | Partial via conversion and SDK scripts | 0 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/icarus/Sequence.cpp](../../references/OpenJK/codeJK2/icarus/Sequence.cpp) | [mission](jkx-mission-source-inventory.md) | Partial via conversion and SDK scripts | 20 | 2 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/icarus/sequence.h](../../references/OpenJK/codeJK2/icarus/sequence.h) | [mission](jkx-mission-source-inventory.md) | Partial via conversion and SDK scripts | 11 | 0 | — | 11 |
| jk2sp | [references/OpenJK/codeJK2/icarus/Sequencer.cpp](../../references/OpenJK/codeJK2/icarus/Sequencer.cpp) | [mission](jkx-mission-source-inventory.md) | Partial via conversion and SDK scripts | 44 | 5 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/icarus/sequencer.h](../../references/OpenJK/codeJK2/icarus/sequencer.h) | [mission](jkx-mission-source-inventory.md) | Partial via conversion and SDK scripts | 6 | 0 | — | 16 |
| jk2sp | [references/OpenJK/codeJK2/icarus/TaskManager.cpp](../../references/OpenJK/codeJK2/icarus/TaskManager.cpp) | [mission](jkx-mission-source-inventory.md) | Partial via conversion and SDK scripts | 56 | 9 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/icarus/taskmanager.h](../../references/OpenJK/codeJK2/icarus/taskmanager.h) | [mission](jkx-mission-source-inventory.md) | Partial via conversion and SDK scripts | 11 | 0 | — | 17 |
| jk2sp | [references/OpenJK/codeJK2/icarus/Tokenizer.cpp](../../references/OpenJK/codeJK2/icarus/Tokenizer.cpp) | [mission](jkx-mission-source-inventory.md) | Partial via conversion and SDK scripts | 233 | 0 | — | 0 |
| jk2sp | [references/OpenJK/codeJK2/icarus/tokenizer.h](../../references/OpenJK/codeJK2/icarus/tokenizer.h) | [mission](jkx-mission-source-inventory.md) | Partial via conversion and SDK scripts | 1 | 0 | — | 49 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c) | [bots](jkx-bots-source-inventory.md) | MP reference only | 107 | 107 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 156 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c) | [bots](jkx-bots-source-inventory.md) | MP reference only | 12 | 12 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c) | [bots](jkx-bots-source-inventory.md) | MP reference only | 34 | 34 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/anims.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/anims.h) | [player](jkx-player-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/be_aas.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/be_aas.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 58 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/be_ai_char.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/be_ai_char.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/be_ai_chat.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/be_ai_chat.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 12 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/be_ai_gen.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/be_ai_gen.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/be_ai_goal.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/be_ai_goal.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 8 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/be_ai_move.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/be_ai_move.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 21 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/be_ai_weap.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/be_ai_weap.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 38 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/be_ea.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/be_ea.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/bg_lib.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_lib.c) | [player](jkx-player-source-inventory.md) | MP reference only | 35 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/bg_lib.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_lib.h) | [player](jkx-player-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/bg_local.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_local.h) | [player](jkx-player-source-inventory.md) | MP reference only | 0 | 0 | — | 12 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/bg_misc.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_misc.c) | [player](jkx-player-source-inventory.md) | MP reference only | 29 | 3 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c) | [player](jkx-player-source-inventory.md) | MP reference only | 34 | 15 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c) | [player](jkx-player-source-inventory.md) | MP reference only | 48 | 37 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/bg_public.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_public.h) | [player](jkx-player-source-inventory.md) | MP reference only | 0 | 0 | — | 49 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c) | [saber](jkx-saber-source-inventory.md) | MP reference only | 22 | 17 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saga.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saga.h) | [player](jkx-player-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/bg_slidemove.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_slidemove.c) | [player](jkx-player-source-inventory.md) | MP reference only | 2 | 2 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/bg_weapons.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_weapons.c) | [weapon](jkx-weapon-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/bg_weapons.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_weapons.h) | [weapon](jkx-weapon-source-inventory.md) | MP reference only | 0 | 0 | — | 15 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/botlib.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/botlib.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 199 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/chars.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/chars.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_active.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_active.c) | [player](jkx-player-source-inventory.md) | MP reference only | 23 | 12 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_arenas.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_arenas.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 1 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c) | [bots](jkx-bots-source-inventory.md) | MP reference only | 27 | 27 | — | 2 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c) | [player](jkx-player-source-inventory.md) | MP reference only | 32 | 13 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_cmds.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_cmds.c) | [network](jkx-network-source-inventory.md) | MP reference only | 45 | 11 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c) | [combat](jkx-combat-source-inventory.md) | MP reference only | 28 | 14 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_items.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_items.c) | [weapon](jkx-weapon-source-inventory.md) | MP reference only | 45 | 25 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_local.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_local.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 237 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_log.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_log.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 33 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_main.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_main.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 39 | 6 | — | 7 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_mem.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mem.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 3 | 3 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_misc.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_misc.c) | [world](jkx-world-source-inventory.md) | MP reference only | 42 | 22 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_missile.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_missile.c) | [weapon](jkx-weapon-source-inventory.md) | MP reference only | 9 | 7 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_mover.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mover.c) | [world](jkx-world-source-inventory.md) | MP reference only | 51 | 39 | — | 4 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_object.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_object.c) | [world](jkx-world-source-inventory.md) | MP reference only | 5 | 5 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_public.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_public.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 17 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_saga.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_saga.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 11 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_session.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_session.c) | [modes](jkx-modes-source-inventory.md) | MP reference only | 5 | 5 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_spawn.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_spawn.c) | [world](jkx-world-source-inventory.md) | MP reference only | 13 | 12 | — | 6 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_svcmds.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_svcmds.c) | [network](jkx-network-source-inventory.md) | MP reference only | 11 | 2 | — | 2 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_syscalls.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_syscalls.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 211 | 3 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_target.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_target.c) | [world](jkx-world-source-inventory.md) | MP reference only | 28 | 25 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_team.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_team.c) | [modes](jkx-modes-source-inventory.md) | MP reference only | 36 | 1 | — | 7 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_team.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_team.h) | [modes](jkx-modes-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_trigger.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_trigger.c) | [world](jkx-world-source-inventory.md) | MP reference only | 21 | 21 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 42 | 25 | — | 3 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c) | [weapon](jkx-weapon-source-inventory.md) | MP reference only | 66 | 44 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/inv.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/inv.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/match.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/match.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/q_math.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/q_math.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 60 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/q_shared.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/q_shared.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 53 | 0 | — | 2 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/q_shared.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/q_shared.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 34 | 0 | — | 390 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/surfaceflags.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/surfaceflags.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/syn.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/syn.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c) | [force](jkx-force-source-inventory.md) | MP reference only | 49 | 22 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c) | [saber](jkx-saber-source-inventory.md) | MP reference only | 26 | 6 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.h) | [saber](jkx-saber-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/animtable.h](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/animtable.h) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_consolecmds.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_consolecmds.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 36 | 4 | — | 2 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 63 | 26 | — | 5 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_drawtools.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_drawtools.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 24 | 12 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_effects.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_effects.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 22 | 7 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_ents.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_ents.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 28 | 19 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_event.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_event.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 15 | 6 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_info.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_info.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 5 | 3 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_light.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_light.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 3 | 3 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_lights.h](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_lights.h) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 0 | 0 | — | 3 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_local.h](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_local.h) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 0 | 0 | — | 770 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_localents.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_localents.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 21 | 11 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_main.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_main.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 56 | 24 | — | 4 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_marks.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_marks.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 28 | 5 | — | 25 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_media.h](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_media.h) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 30 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_playeranimate.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_playeranimate.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_players.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_players.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 53 | 19 | — | 12 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_playerstate.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_playerstate.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 8 | 5 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c) | [network](jkx-network-source-inventory.md) | MP reference only | 9 | 8 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_public.h](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_public.h) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 0 | 0 | — | 47 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_saga.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_saga.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 5 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_scoreboard.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_scoreboard.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 4 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_servercmds.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_servercmds.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 25 | 4 | — | 17 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_snapshot.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_snapshot.c) | [network](jkx-network-source-inventory.md) | MP reference only | 7 | 7 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_syscalls.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_syscalls.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 156 | 10 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_turret.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_turret.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 2 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_view.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_view.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 33 | 21 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weaponinit.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weaponinit.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 1 | 1 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 27 | 17 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_blaster.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_blaster.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 4 | 4 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_bowcaster.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_bowcaster.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 4 | 3 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_bryarpistol.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_bryarpistol.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 9 | 7 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_demp2.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_demp2.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 5 | 4 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_disruptor.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_disruptor.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 6 | 3 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_flechette.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_flechette.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 4 | 4 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_force.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_force.c) | [force](jkx-force-source-inventory.md) | MP reference only | 1 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_heavyrepeater.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_heavyrepeater.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 6 | 6 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_local.h](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_local.h) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_rocketlauncher.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_rocketlauncher.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 4 | 4 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/cgame/tr_types.h](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/tr_types.h) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 0 | 0 | — | 108 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/ui/keycodes.h](../../.tmp/references/Jedi-Outcast/CODE-mp/ui/keycodes.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_atoms.c](../../.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_atoms.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 23 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_force.c](../../.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_force.c) | [force](jkx-force-source-inventory.md) | MP reference only | 13 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_force.h](../../.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_force.h) | [force](jkx-force-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_gameinfo.c](../../.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_gameinfo.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 9 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_local.h](../../.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_local.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 287 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_main.c](../../.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_main.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 161 | 4 | — | 6 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_public.h](../../.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_public.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 6 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_shared.c](../../.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_shared.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 283 | 1 | — | 24 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_shared.h](../../.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_shared.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 232 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_syscalls.c](../../.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_syscalls.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 97 | 8 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_util.c](../../.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_util.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/aasfile.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/aasfile.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 50 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_bsp.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_bsp.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_bspq3.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_bspq3.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 21 | 0 | — | 14 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_cluster.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_cluster.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 28 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_cluster.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_cluster.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_debug.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_debug.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 19 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_debug.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_debug.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_def.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_def.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 150 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_entity.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_entity.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 15 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_entity.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_entity.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_file.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_file.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 8 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_file.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_file.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_funcs.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_funcs.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_main.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_main.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 17 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_main.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_main.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_move.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_move.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 19 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_move.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_move.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_optimize.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_optimize.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 8 | 0 | — | 15 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_optimize.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_optimize.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_reach.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_reach.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 53 | 0 | — | 8 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_reach.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_reach.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_route.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_route.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 51 | 0 | — | 8 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_route.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_route.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_routealt.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_routealt.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 4 | 0 | — | 3 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_routealt.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_routealt.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_sample.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_sample.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 28 | 0 | — | 5 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_sample.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_sample.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_char.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_char.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 19 | 0 | — | 8 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_chat.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_chat.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 60 | 0 | — | 55 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_gen.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_gen.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 2 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_goal.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_goal.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 43 | 0 | — | 43 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_move.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_move.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 68 | 0 | — | 24 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_weap.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_weap.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 14 | 0 | — | 6 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_weight.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_weight.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 24 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_weight.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_weight.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 13 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ea.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ea.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 34 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_interface.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_interface.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 16 | 1 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_interface.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_interface.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 8 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_crc.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_crc.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 5 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_crc.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_crc.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_libvar.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_libvar.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 13 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_libvar.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_libvar.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 6 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_log.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_log.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 7 | 0 | — | 3 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_log.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_log.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_memory.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_memory.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 21 | 0 | — | 8 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_memory.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_memory.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_precomp.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_precomp.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 82 | 0 | — | 14 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_precomp.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_precomp.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 28 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_script.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_script.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 38 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_script.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_script.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 29 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_struct.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_struct.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 9 | 0 | — | 0 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_struct.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_struct.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 9 |
| jk2mp | [.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_utils.h](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_utils.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/ai.h](../../references/OpenJK/code/game/ai.h) | [npc](jkx-npc-source-inventory.md) | Academy reference | 4 | 4 | — | 21 |
| jk3sp | [references/OpenJK/code/game/AI_Animal.cpp](../../references/OpenJK/code/game/AI_Animal.cpp) | [npc](jkx-npc-source-inventory.md) | Unresolved | 2 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_AssassinDroid.cpp](../../references/OpenJK/code/game/AI_AssassinDroid.cpp) | [npc](jkx-npc-source-inventory.md) | Unresolved | 6 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_Atst.cpp](../../references/OpenJK/code/game/AI_Atst.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 10 | 10 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_BobaFett.cpp](../../references/OpenJK/code/game/AI_BobaFett.cpp) | [npc](jkx-npc-source-inventory.md) | Unresolved | 24 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_Civilian.cpp](../../references/OpenJK/code/game/AI_Civilian.cpp) | [npc](jkx-npc-source-inventory.md) | Unresolved | 1 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_Default.cpp](../../references/OpenJK/code/game/AI_Default.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 15 | 15 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_Droid.cpp](../../references/OpenJK/code/game/AI_Droid.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 14 | 14 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_GalakMech.cpp](../../references/OpenJK/code/game/AI_GalakMech.cpp) | [npc](jkx-npc-source-inventory.md) | Unresolved | 11 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_Grenadier.cpp](../../references/OpenJK/code/game/AI_Grenadier.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 11 | 11 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_HazardTrooper.cpp](../../references/OpenJK/code/game/AI_HazardTrooper.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 39 | 1 | — | 23 |
| jk3sp | [references/OpenJK/code/game/AI_Howler.cpp](../../references/OpenJK/code/game/AI_Howler.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 12 | 9 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_ImperialProbe.cpp](../../references/OpenJK/code/game/AI_ImperialProbe.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 12 | 12 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_Interrogator.cpp](../../references/OpenJK/code/game/AI_Interrogator.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 10 | 10 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_Jedi.cpp](../../references/OpenJK/code/game/AI_Jedi.cpp) | [jedi](jkx-jedi-source-inventory.md) | Academy reference | 84 | 52 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_Mark1.cpp](../../references/OpenJK/code/game/AI_Mark1.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 16 | 16 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_Mark2.cpp](../../references/OpenJK/code/game/AI_Mark2.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 10 | 10 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_MineMonster.cpp](../../references/OpenJK/code/game/AI_MineMonster.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 9 | 9 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_Rancor.cpp](../../references/OpenJK/code/game/AI_Rancor.cpp) | [npc](jkx-npc-source-inventory.md) | Unresolved | 19 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_Remote.cpp](../../references/OpenJK/code/game/AI_Remote.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 11 | 11 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_RocketTrooper.cpp](../../references/OpenJK/code/game/AI_RocketTrooper.cpp) | [npc](jkx-npc-source-inventory.md) | Unresolved | 15 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_SaberDroid.cpp](../../references/OpenJK/code/game/AI_SaberDroid.cpp) | [npc](jkx-npc-source-inventory.md) | Unresolved | 6 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_SandCreature.cpp](../../references/OpenJK/code/game/AI_SandCreature.cpp) | [npc](jkx-npc-source-inventory.md) | Unresolved | 19 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_Seeker.cpp](../../references/OpenJK/code/game/AI_Seeker.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 11 | 11 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_Sentry.cpp](../../references/OpenJK/code/game/AI_Sentry.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 12 | 12 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_Sniper.cpp](../../references/OpenJK/code/game/AI_Sniper.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 15 | 15 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_Stormtrooper.cpp](../../references/OpenJK/code/game/AI_Stormtrooper.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 36 | 31 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_Tusken.cpp](../../references/OpenJK/code/game/AI_Tusken.cpp) | [npc](jkx-npc-source-inventory.md) | Unresolved | 12 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_Utils.cpp](../../references/OpenJK/code/game/AI_Utils.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 22 | 22 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AI_Wampa.cpp](../../references/OpenJK/code/game/AI_Wampa.cpp) | [npc](jkx-npc-source-inventory.md) | Unresolved | 13 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/AnimalNPC.cpp](../../references/OpenJK/code/game/AnimalNPC.cpp) | [player](jkx-player-source-inventory.md) | Academy reference | 8 | 1 | — | 0 |
| jk3sp | [references/OpenJK/code/game/anims.h](../../references/OpenJK/code/game/anims.h) | [player](jkx-player-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/b_local.h](../../references/OpenJK/code/game/b_local.h) | [systems](jkx-systems-source-inventory.md) | Unresolved | 5 | 0 | — | 6 |
| jk3sp | [references/OpenJK/code/game/b_public.h](../../references/OpenJK/code/game/b_public.h) | [npc](jkx-npc-source-inventory.md) | Academy reference | 4 | 4 | — | 130 |
| jk3sp | [references/OpenJK/code/game/bg_local.h](../../references/OpenJK/code/game/bg_local.h) | [player](jkx-player-source-inventory.md) | Unresolved | 0 | 0 | — | 12 |
| jk3sp | [references/OpenJK/code/game/bg_misc.cpp](../../references/OpenJK/code/game/bg_misc.cpp) | [player](jkx-player-source-inventory.md) | Academy reference | 12 | 3 | — | 0 |
| jk3sp | [references/OpenJK/code/game/bg_pangles.cpp](../../references/OpenJK/code/game/bg_pangles.cpp) | [player](jkx-player-source-inventory.md) | Academy reference | 26 | 6 | — | 0 |
| jk3sp | [references/OpenJK/code/game/bg_panimate.cpp](../../references/OpenJK/code/game/bg_panimate.cpp) | [player](jkx-player-source-inventory.md) | Academy reference | 90 | 44 | — | 0 |
| jk3sp | [references/OpenJK/code/game/bg_pmove.cpp](../../references/OpenJK/code/game/bg_pmove.cpp) | [player](jkx-player-source-inventory.md) | Academy reference | 150 | 63 | — | 0 |
| jk3sp | [references/OpenJK/code/game/bg_public.h](../../references/OpenJK/code/game/bg_public.h) | [player](jkx-player-source-inventory.md) | Academy reference | 4 | 4 | — | 38 |
| jk3sp | [references/OpenJK/code/game/bg_slidemove.cpp](../../references/OpenJK/code/game/bg_slidemove.cpp) | [player](jkx-player-source-inventory.md) | Academy reference | 2 | 2 | — | 0 |
| jk3sp | [references/OpenJK/code/game/bg_vehicleLoad.cpp](../../references/OpenJK/code/game/bg_vehicleLoad.cpp) | [player](jkx-player-source-inventory.md) | Unresolved | 18 | 0 | — | 3 |
| jk3sp | [references/OpenJK/code/game/bset.h](../../references/OpenJK/code/game/bset.h) | [systems](jkx-systems-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/bstate.h](../../references/OpenJK/code/game/bstate.h) | [systems](jkx-systems-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/channels.h](../../references/OpenJK/code/game/channels.h) | [systems](jkx-systems-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/common_headers.h](../../references/OpenJK/code/game/common_headers.h) | [systems](jkx-systems-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/dmstates.h](../../references/OpenJK/code/game/dmstates.h) | [systems](jkx-systems-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/events.h](../../references/OpenJK/code/game/events.h) | [systems](jkx-systems-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/fields.h](../../references/OpenJK/code/game/fields.h) | [systems](jkx-systems-source-inventory.md) | Unresolved | 0 | 0 | — | 3 |
| jk3sp | [references/OpenJK/code/game/FighterNPC.cpp](../../references/OpenJK/code/game/FighterNPC.cpp) | [systems](jkx-systems-source-inventory.md) | Academy reference | 22 | 1 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_active.cpp](../../references/OpenJK/code/game/g_active.cpp) | [player](jkx-player-source-inventory.md) | Academy reference | 44 | 17 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_breakable.cpp](../../references/OpenJK/code/game/g_breakable.cpp) | [world](jkx-world-source-inventory.md) | Academy reference | 23 | 2 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_camera.cpp](../../references/OpenJK/code/game/g_camera.cpp) | [mission](jkx-mission-source-inventory.md) | Academy reference | 5 | 3 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_client.cpp](../../references/OpenJK/code/game/g_client.cpp) | [player](jkx-player-source-inventory.md) | Academy reference | 33 | 15 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_cmds.cpp](../../references/OpenJK/code/game/g_cmds.cpp) | [network](jkx-network-source-inventory.md) | Academy reference | 33 | 12 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_combat.cpp](../../references/OpenJK/code/game/g_combat.cpp) | [combat](jkx-combat-source-inventory.md) | Academy reference | 46 | 25 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_emplaced.cpp](../../references/OpenJK/code/game/g_emplaced.cpp) | [world](jkx-world-source-inventory.md) | Academy reference | 14 | 6 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_functions.cpp](../../references/OpenJK/code/game/g_functions.cpp) | [systems](jkx-systems-source-inventory.md) | Academy reference | 8 | 2 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_functions.h](../../references/OpenJK/code/game/g_functions.h) | [systems](jkx-systems-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_fx.cpp](../../references/OpenJK/code/game/g_fx.cpp) | [world](jkx-world-source-inventory.md) | Academy reference | 22 | 8 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_inventory.cpp](../../references/OpenJK/code/game/g_inventory.cpp) | [weapon](jkx-weapon-source-inventory.md) | Academy reference | 6 | 3 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_itemLoad.cpp](../../references/OpenJK/code/game/g_itemLoad.cpp) | [weapon](jkx-weapon-source-inventory.md) | Academy reference | 14 | 2 | — | 3 |
| jk3sp | [references/OpenJK/code/game/g_items.cpp](../../references/OpenJK/code/game/g_items.cpp) | [weapon](jkx-weapon-source-inventory.md) | Academy reference | 32 | 20 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_items.h](../../references/OpenJK/code/game/g_items.h) | [weapon](jkx-weapon-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_local.h](../../references/OpenJK/code/game/g_local.h) | [systems](jkx-systems-source-inventory.md) | Academy reference | 6 | 6 | — | 65 |
| jk3sp | [references/OpenJK/code/game/g_main.cpp](../../references/OpenJK/code/game/g_main.cpp) | [systems](jkx-systems-source-inventory.md) | Academy reference | 37 | 8 | — | 2 |
| jk3sp | [references/OpenJK/code/game/g_mem.cpp](../../references/OpenJK/code/game/g_mem.cpp) | [systems](jkx-systems-source-inventory.md) | Academy reference | 3 | 3 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_misc.cpp](../../references/OpenJK/code/game/g_misc.cpp) | [world](jkx-world-source-inventory.md) | Academy reference | 90 | 19 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_misc_model.cpp](../../references/OpenJK/code/game/g_misc_model.cpp) | [world](jkx-world-source-inventory.md) | Academy reference | 12 | 2 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_missile.cpp](../../references/OpenJK/code/game/g_missile.cpp) | [weapon](jkx-weapon-source-inventory.md) | Academy reference | 17 | 8 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_mover.cpp](../../references/OpenJK/code/game/g_mover.cpp) | [world](jkx-world-source-inventory.md) | Academy reference | 51 | 32 | — | 4 |
| jk3sp | [references/OpenJK/code/game/g_nav.cpp](../../references/OpenJK/code/game/g_nav.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 7 | 7 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_nav.h](../../references/OpenJK/code/game/g_nav.h) | [npc](jkx-npc-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_navigator.cpp](../../references/OpenJK/code/game/g_navigator.cpp) | [npc](jkx-npc-source-inventory.md) | Unresolved | 107 | 0 | — | 57 |
| jk3sp | [references/OpenJK/code/game/g_navigator.h](../../references/OpenJK/code/game/g_navigator.h) | [npc](jkx-npc-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_navnew.cpp](../../references/OpenJK/code/game/g_navnew.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 5 | 3 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_object.cpp](../../references/OpenJK/code/game/g_object.cpp) | [world](jkx-world-source-inventory.md) | Academy reference | 5 | 4 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_objectives.cpp](../../references/OpenJK/code/game/g_objectives.cpp) | [mission](jkx-mission-source-inventory.md) | Academy reference | 5 | 3 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_public.h](../../references/OpenJK/code/game/g_public.h) | [systems](jkx-systems-source-inventory.md) | Unresolved | 0 | 0 | — | 161 |
| jk3sp | [references/OpenJK/code/game/g_rail.cpp](../../references/OpenJK/code/game/g_rail.cpp) | [systems](jkx-systems-source-inventory.md) | Academy reference | 20 | 1 | — | 43 |
| jk3sp | [references/OpenJK/code/game/g_ref.cpp](../../references/OpenJK/code/game/g_ref.cpp) | [systems](jkx-systems-source-inventory.md) | Academy reference | 14 | 2 | — | 2 |
| jk3sp | [references/OpenJK/code/game/g_roff.cpp](../../references/OpenJK/code/game/g_roff.cpp) | [mission](jkx-mission-source-inventory.md) | Academy reference | 9 | 3 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_roff.h](../../references/OpenJK/code/game/g_roff.h) | [mission](jkx-mission-source-inventory.md) | Unresolved | 0 | 0 | — | 22 |
| jk3sp | [references/OpenJK/code/game/g_savegame.cpp](../../references/OpenJK/code/game/g_savegame.cpp) | [systems](jkx-systems-source-inventory.md) | Academy reference | 26 | 3 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_session.cpp](../../references/OpenJK/code/game/g_session.cpp) | [modes](jkx-modes-source-inventory.md) | Academy reference | 5 | 5 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_shared.h](../../references/OpenJK/code/game/g_shared.h) | [systems](jkx-systems-source-inventory.md) | Academy reference | 20 | 20 | — | 384 |
| jk3sp | [references/OpenJK/code/game/g_spawn.cpp](../../references/OpenJK/code/game/g_spawn.cpp) | [world](jkx-world-source-inventory.md) | Academy reference | 23 | 12 | — | 6 |
| jk3sp | [references/OpenJK/code/game/g_svcmds.cpp](../../references/OpenJK/code/game/g_svcmds.cpp) | [network](jkx-network-source-inventory.md) | Academy reference | 26 | 7 | — | 6 |
| jk3sp | [references/OpenJK/code/game/g_target.cpp](../../references/OpenJK/code/game/g_target.cpp) | [world](jkx-world-source-inventory.md) | Academy reference | 49 | 29 | — | 0 |
| jk3sp | [references/OpenJK/code/game/G_Timer.cpp](../../references/OpenJK/code/game/G_Timer.cpp) | [systems](jkx-systems-source-inventory.md) | Academy reference | 15 | 2 | — | 3 |
| jk3sp | [references/OpenJK/code/game/g_trigger.cpp](../../references/OpenJK/code/game/g_trigger.cpp) | [world](jkx-world-source-inventory.md) | Academy reference | 39 | 22 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_turret.cpp](../../references/OpenJK/code/game/g_turret.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 39 | 36 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_usable.cpp](../../references/OpenJK/code/game/g_usable.cpp) | [world](jkx-world-source-inventory.md) | Academy reference | 7 | 6 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_utils.cpp](../../references/OpenJK/code/game/g_utils.cpp) | [systems](jkx-systems-source-inventory.md) | Academy reference | 63 | 34 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_vehicleLoad.cpp](../../references/OpenJK/code/game/g_vehicleLoad.cpp) | [world](jkx-world-source-inventory.md) | Unresolved | 5 | 0 | — | 3 |
| jk3sp | [references/OpenJK/code/game/g_vehicles.cpp](../../references/OpenJK/code/game/g_vehicles.cpp) | [world](jkx-world-source-inventory.md) | Academy reference | 37 | 1 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_vehicles.h](../../references/OpenJK/code/game/g_vehicles.h) | [world](jkx-world-source-inventory.md) | Academy reference | 8 | 8 | — | 231 |
| jk3sp | [references/OpenJK/code/game/g_weapon.cpp](../../references/OpenJK/code/game/g_weapon.cpp) | [weapon](jkx-weapon-source-inventory.md) | Academy reference | 25 | 8 | — | 0 |
| jk3sp | [references/OpenJK/code/game/g_weaponLoad.cpp](../../references/OpenJK/code/game/g_weaponLoad.cpp) | [weapon](jkx-weapon-source-inventory.md) | Academy reference | 46 | 1 | — | 6 |
| jk3sp | [references/OpenJK/code/game/genericparser2.cpp](../../references/OpenJK/code/game/genericparser2.cpp) | [systems](jkx-systems-source-inventory.md) | Academy reference | 10 | 2 | — | 0 |
| jk3sp | [references/OpenJK/code/game/genericparser2.h](../../references/OpenJK/code/game/genericparser2.h) | [systems](jkx-systems-source-inventory.md) | Unresolved | 9 | 0 | — | 8 |
| jk3sp | [references/OpenJK/code/game/ghoul2_shared.h](../../references/OpenJK/code/game/ghoul2_shared.h) | [systems](jkx-systems-source-inventory.md) | Academy reference | 31 | 12 | — | 119 |
| jk3sp | [references/OpenJK/code/game/hitlocs.h](../../references/OpenJK/code/game/hitlocs.h) | [systems](jkx-systems-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/NPC.cpp](../../references/OpenJK/code/game/NPC.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 50 | 42 | — | 0 |
| jk3sp | [references/OpenJK/code/game/NPC_behavior.cpp](../../references/OpenJK/code/game/NPC_behavior.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 29 | 21 | — | 0 |
| jk3sp | [references/OpenJK/code/game/NPC_combat.cpp](../../references/OpenJK/code/game/NPC_combat.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 43 | 41 | — | 0 |
| jk3sp | [references/OpenJK/code/game/NPC_goal.cpp](../../references/OpenJK/code/game/NPC_goal.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 7 | 7 | — | 0 |
| jk3sp | [references/OpenJK/code/game/npc_headers.h](../../references/OpenJK/code/game/npc_headers.h) | [npc](jkx-npc-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/NPC_misc.cpp](../../references/OpenJK/code/game/NPC_misc.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 2 | 2 | — | 0 |
| jk3sp | [references/OpenJK/code/game/NPC_move.cpp](../../references/OpenJK/code/game/NPC_move.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 17 | 8 | — | 0 |
| jk3sp | [references/OpenJK/code/game/NPC_reactions.cpp](../../references/OpenJK/code/game/NPC_reactions.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 13 | 12 | — | 0 |
| jk3sp | [references/OpenJK/code/game/NPC_senses.cpp](../../references/OpenJK/code/game/NPC_senses.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 31 | 28 | — | 0 |
| jk3sp | [references/OpenJK/code/game/NPC_sounds.cpp](../../references/OpenJK/code/game/NPC_sounds.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 2 | 2 | — | 0 |
| jk3sp | [references/OpenJK/code/game/NPC_spawn.cpp](../../references/OpenJK/code/game/NPC_spawn.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 103 | 67 | — | 0 |
| jk3sp | [references/OpenJK/code/game/NPC_stats.cpp](../../references/OpenJK/code/game/NPC_stats.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 20 | 14 | — | 0 |
| jk3sp | [references/OpenJK/code/game/NPC_utils.cpp](../../references/OpenJK/code/game/NPC_utils.cpp) | [npc](jkx-npc-source-inventory.md) | Academy reference | 32 | 22 | — | 0 |
| jk3sp | [references/OpenJK/code/game/objectives.h](../../references/OpenJK/code/game/objectives.h) | [mission](jkx-mission-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/Q3_Interface.cpp](../../references/OpenJK/code/game/Q3_Interface.cpp) | [mission](jkx-mission-source-inventory.md) | Academy reference | 256 | 16 | — | 0 |
| jk3sp | [references/OpenJK/code/game/Q3_Interface.h](../../references/OpenJK/code/game/Q3_Interface.h) | [mission](jkx-mission-source-inventory.md) | Unresolved | 2 | 0 | — | 11 |
| jk3sp | [references/OpenJK/code/game/say.h](../../references/OpenJK/code/game/say.h) | [systems](jkx-systems-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/SpeederNPC.cpp](../../references/OpenJK/code/game/SpeederNPC.cpp) | [systems](jkx-systems-source-inventory.md) | Academy reference | 9 | 1 | — | 0 |
| jk3sp | [references/OpenJK/code/game/statindex.h](../../references/OpenJK/code/game/statindex.h) | [systems](jkx-systems-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/surfaceflags.h](../../references/OpenJK/code/game/surfaceflags.h) | [systems](jkx-systems-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/teams.h](../../references/OpenJK/code/game/teams.h) | [systems](jkx-systems-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/w_local.h](../../references/OpenJK/code/game/w_local.h) | [systems](jkx-systems-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/WalkerNPC.cpp](../../references/OpenJK/code/game/WalkerNPC.cpp) | [systems](jkx-systems-source-inventory.md) | Unresolved | 5 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/weapons.h](../../references/OpenJK/code/game/weapons.h) | [weapon](jkx-weapon-source-inventory.md) | Unresolved | 0 | 0 | — | 42 |
| jk3sp | [references/OpenJK/code/game/wp_atst.cpp](../../references/OpenJK/code/game/wp_atst.cpp) | [weapon](jkx-weapon-source-inventory.md) | Academy reference | 3 | 3 | — | 0 |
| jk3sp | [references/OpenJK/code/game/wp_blaster_pistol.cpp](../../references/OpenJK/code/game/wp_blaster_pistol.cpp) | [weapon](jkx-weapon-source-inventory.md) | Academy reference | 1 | 1 | — | 0 |
| jk3sp | [references/OpenJK/code/game/wp_blaster_rifle.cpp](../../references/OpenJK/code/game/wp_blaster_rifle.cpp) | [weapon](jkx-weapon-source-inventory.md) | Academy reference | 2 | 2 | — | 0 |
| jk3sp | [references/OpenJK/code/game/wp_bot_laser.cpp](../../references/OpenJK/code/game/wp_bot_laser.cpp) | [weapon](jkx-weapon-source-inventory.md) | Academy reference | 1 | 1 | — | 0 |
| jk3sp | [references/OpenJK/code/game/wp_bowcaster.cpp](../../references/OpenJK/code/game/wp_bowcaster.cpp) | [weapon](jkx-weapon-source-inventory.md) | Academy reference | 3 | 3 | — | 0 |
| jk3sp | [references/OpenJK/code/game/wp_concussion.cpp](../../references/OpenJK/code/game/wp_concussion.cpp) | [weapon](jkx-weapon-source-inventory.md) | Unresolved | 3 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/wp_demp2.cpp](../../references/OpenJK/code/game/wp_demp2.cpp) | [weapon](jkx-weapon-source-inventory.md) | Academy reference | 5 | 5 | — | 0 |
| jk3sp | [references/OpenJK/code/game/wp_det_pack.cpp](../../references/OpenJK/code/game/wp_det_pack.cpp) | [weapon](jkx-weapon-source-inventory.md) | Academy reference | 3 | 3 | — | 0 |
| jk3sp | [references/OpenJK/code/game/wp_disruptor.cpp](../../references/OpenJK/code/game/wp_disruptor.cpp) | [weapon](jkx-weapon-source-inventory.md) | Academy reference | 3 | 3 | — | 0 |
| jk3sp | [references/OpenJK/code/game/wp_emplaced_gun.cpp](../../references/OpenJK/code/game/wp_emplaced_gun.cpp) | [weapon](jkx-weapon-source-inventory.md) | Academy reference | 2 | 1 | — | 0 |
| jk3sp | [references/OpenJK/code/game/wp_flechette.cpp](../../references/OpenJK/code/game/wp_flechette.cpp) | [weapon](jkx-weapon-source-inventory.md) | Academy reference | 7 | 7 | — | 0 |
| jk3sp | [references/OpenJK/code/game/wp_melee.cpp](../../references/OpenJK/code/game/wp_melee.cpp) | [weapon](jkx-weapon-source-inventory.md) | Academy reference | 1 | 1 | — | 0 |
| jk3sp | [references/OpenJK/code/game/wp_noghri_stick.cpp](../../references/OpenJK/code/game/wp_noghri_stick.cpp) | [weapon](jkx-weapon-source-inventory.md) | Unresolved | 1 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/game/wp_repeater.cpp](../../references/OpenJK/code/game/wp_repeater.cpp) | [weapon](jkx-weapon-source-inventory.md) | Academy reference | 3 | 3 | — | 0 |
| jk3sp | [references/OpenJK/code/game/wp_rocket_launcher.cpp](../../references/OpenJK/code/game/wp_rocket_launcher.cpp) | [weapon](jkx-weapon-source-inventory.md) | Academy reference | 2 | 2 | — | 0 |
| jk3sp | [references/OpenJK/code/game/wp_saber.cpp](../../references/OpenJK/code/game/wp_saber.cpp) | [saber](jkx-saber-source-inventory.md) | Academy reference | 118 | 64 | — | 0 |
| jk3sp | [references/OpenJK/code/game/wp_saber.h](../../references/OpenJK/code/game/wp_saber.h) | [saber](jkx-saber-source-inventory.md) | Unresolved | 0 | 0 | — | 10 |
| jk3sp | [references/OpenJK/code/game/wp_saberLoad.cpp](../../references/OpenJK/code/game/wp_saberLoad.cpp) | [saber](jkx-saber-source-inventory.md) | Unresolved | 170 | 0 | — | 3 |
| jk3sp | [references/OpenJK/code/game/wp_stun_baton.cpp](../../references/OpenJK/code/game/wp_stun_baton.cpp) | [weapon](jkx-weapon-source-inventory.md) | Academy reference | 1 | 1 | — | 0 |
| jk3sp | [references/OpenJK/code/game/wp_thermal.cpp](../../references/OpenJK/code/game/wp_thermal.cpp) | [weapon](jkx-weapon-source-inventory.md) | Academy reference | 6 | 6 | — | 0 |
| jk3sp | [references/OpenJK/code/game/wp_trip_mine.cpp](../../references/OpenJK/code/game/wp_trip_mine.cpp) | [weapon](jkx-weapon-source-inventory.md) | Academy reference | 6 | 6 | — | 0 |
| jk3sp | [references/OpenJK/code/game/wp_tusken.cpp](../../references/OpenJK/code/game/wp_tusken.cpp) | [weapon](jkx-weapon-source-inventory.md) | Unresolved | 1 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/animtable.h](../../references/OpenJK/code/cgame/animtable.h) | [presentation](jkx-presentation-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/cg_camera.cpp](../../references/OpenJK/code/cgame/cg_camera.cpp) | [mission](jkx-mission-source-inventory.md) | Academy reference | 43 | 15 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/cg_camera.h](../../references/OpenJK/code/cgame/cg_camera.h) | [mission](jkx-mission-source-inventory.md) | Unresolved | 0 | 0 | — | 55 |
| jk3sp | [references/OpenJK/code/cgame/cg_consolecmds.cpp](../../references/OpenJK/code/cgame/cg_consolecmds.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 10 | 6 | — | 2 |
| jk3sp | [references/OpenJK/code/cgame/cg_credits.cpp](../../references/OpenJK/code/cgame/cg_credits.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 15 | 1 | — | 12 |
| jk3sp | [references/OpenJK/code/cgame/cg_draw.cpp](../../references/OpenJK/code/cgame/cg_draw.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 57 | 23 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/cg_drawtools.cpp](../../references/OpenJK/code/cgame/cg_drawtools.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 18 | 12 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/cg_effects.cpp](../../references/OpenJK/code/cgame/cg_effects.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 17 | 9 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/cg_ents.cpp](../../references/OpenJK/code/cgame/cg_ents.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 31 | 22 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/cg_event.cpp](../../references/OpenJK/code/cgame/cg_event.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 8 | 5 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/cg_headers.cpp](../../references/OpenJK/code/cgame/cg_headers.cpp) | [presentation](jkx-presentation-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/cg_headers.h](../../references/OpenJK/code/cgame/cg_headers.h) | [presentation](jkx-presentation-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/cg_info.cpp](../../references/OpenJK/code/cgame/cg_info.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 11 | 2 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/cg_lights.cpp](../../references/OpenJK/code/cgame/cg_lights.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 3 | 3 | — | 3 |
| jk3sp | [references/OpenJK/code/cgame/cg_local.h](../../references/OpenJK/code/cgame/cg_local.h) | [presentation](jkx-presentation-source-inventory.md) | Unresolved | 0 | 0 | — | 210 |
| jk3sp | [references/OpenJK/code/cgame/cg_localents.cpp](../../references/OpenJK/code/cgame/cg_localents.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 16 | 11 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/cg_main.cpp](../../references/OpenJK/code/cgame/cg_main.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 67 | 30 | — | 15 |
| jk3sp | [references/OpenJK/code/cgame/cg_marks.cpp](../../references/OpenJK/code/cgame/cg_marks.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 5 | 5 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/cg_media.h](../../references/OpenJK/code/cgame/cg_media.h) | [presentation](jkx-presentation-source-inventory.md) | Unresolved | 0 | 0 | — | 185 |
| jk3sp | [references/OpenJK/code/cgame/cg_players.cpp](../../references/OpenJK/code/cgame/cg_players.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 61 | 22 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/cg_playerstate.cpp](../../references/OpenJK/code/cgame/cg_playerstate.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 5 | 5 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/cg_predict.cpp](../../references/OpenJK/code/cgame/cg_predict.cpp) | [network](jkx-network-source-inventory.md) | Academy reference | 12 | 9 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/cg_public.h](../../references/OpenJK/code/cgame/cg_public.h) | [presentation](jkx-presentation-source-inventory.md) | Unresolved | 0 | 0 | — | 11 |
| jk3sp | [references/OpenJK/code/cgame/cg_scoreboard.cpp](../../references/OpenJK/code/cgame/cg_scoreboard.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 3 | 1 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/cg_servercmds.cpp](../../references/OpenJK/code/cgame/cg_servercmds.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 11 | 5 | — | 2 |
| jk3sp | [references/OpenJK/code/cgame/cg_snapshot.cpp](../../references/OpenJK/code/cgame/cg_snapshot.cpp) | [network](jkx-network-source-inventory.md) | Academy reference | 9 | 7 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/cg_syscalls.cpp](../../references/OpenJK/code/cgame/cg_syscalls.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 119 | 11 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/cg_text.cpp](../../references/OpenJK/code/cgame/cg_text.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 9 | 4 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/cg_view.cpp](../../references/OpenJK/code/cgame/cg_view.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 32 | 21 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/cg_weapons.cpp](../../references/OpenJK/code/cgame/cg_weapons.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 28 | 17 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/common_headers.h](../../references/OpenJK/code/cgame/common_headers.h) | [presentation](jkx-presentation-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/FX_ATSTMain.cpp](../../references/OpenJK/code/cgame/FX_ATSTMain.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 5 | 1 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/FX_Blaster.cpp](../../references/OpenJK/code/cgame/FX_Blaster.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 4 | 4 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/FX_Bowcaster.cpp](../../references/OpenJK/code/cgame/FX_Bowcaster.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 3 | 3 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/FX_BryarPistol.cpp](../../references/OpenJK/code/cgame/FX_BryarPistol.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 6 | 6 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/FX_Concussion.cpp](../../references/OpenJK/code/cgame/FX_Concussion.cpp) | [presentation](jkx-presentation-source-inventory.md) | Unresolved | 5 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/FX_DEMP2.cpp](../../references/OpenJK/code/cgame/FX_DEMP2.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 5 | 4 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/FX_Disruptor.cpp](../../references/OpenJK/code/cgame/FX_Disruptor.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 4 | 3 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/FX_Emplaced.cpp](../../references/OpenJK/code/cgame/FX_Emplaced.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 4 | 2 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/FX_Flechette.cpp](../../references/OpenJK/code/cgame/FX_Flechette.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 4 | 4 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/FX_HeavyRepeater.cpp](../../references/OpenJK/code/cgame/FX_HeavyRepeater.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 6 | 6 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/FX_NoghriShot.cpp](../../references/OpenJK/code/cgame/FX_NoghriShot.cpp) | [presentation](jkx-presentation-source-inventory.md) | Unresolved | 3 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/FX_RocketLauncher.cpp](../../references/OpenJK/code/cgame/FX_RocketLauncher.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 4 | 4 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/FX_TuskenShot.cpp](../../references/OpenJK/code/cgame/FX_TuskenShot.cpp) | [presentation](jkx-presentation-source-inventory.md) | Unresolved | 3 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/FxPrimitives.cpp](../../references/OpenJK/code/cgame/FxPrimitives.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 48 | 12 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/FxPrimitives.h](../../references/OpenJK/code/cgame/FxPrimitives.h) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 96 | 1 | — | 78 |
| jk3sp | [references/OpenJK/code/cgame/FxScheduler.cpp](../../references/OpenJK/code/cgame/FxScheduler.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 31 | 1 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/FxScheduler.h](../../references/OpenJK/code/cgame/FxScheduler.h) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 32 | 2 | — | 101 |
| jk3sp | [references/OpenJK/code/cgame/FxSystem.cpp](../../references/OpenJK/code/cgame/FxSystem.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 18 | 1 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/FxSystem.h](../../references/OpenJK/code/cgame/FxSystem.h) | [presentation](jkx-presentation-source-inventory.md) | Unresolved | 0 | 0 | — | 3 |
| jk3sp | [references/OpenJK/code/cgame/FxTemplate.cpp](../../references/OpenJK/code/cgame/FxTemplate.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 65 | 1 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/FxUtil.cpp](../../references/OpenJK/code/cgame/FxUtil.cpp) | [presentation](jkx-presentation-source-inventory.md) | Academy reference | 24 | 1 | — | 3 |
| jk3sp | [references/OpenJK/code/cgame/FxUtil.h](../../references/OpenJK/code/cgame/FxUtil.h) | [presentation](jkx-presentation-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/cgame/strip_objectives.h](../../references/OpenJK/code/cgame/strip_objectives.h) | [mission](jkx-mission-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/icarus/BlockStream.cpp](../../references/OpenJK/code/icarus/BlockStream.cpp) | [mission](jkx-mission-source-inventory.md) | Unresolved | 29 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/icarus/blockstream.h](../../references/OpenJK/code/icarus/blockstream.h) | [mission](jkx-mission-source-inventory.md) | Unresolved | 23 | 0 | — | 14 |
| jk3sp | [references/OpenJK/code/icarus/IcarusImplementation.cpp](../../references/OpenJK/code/icarus/IcarusImplementation.cpp) | [mission](jkx-mission-source-inventory.md) | Academy reference | 44 | 5 | — | 0 |
| jk3sp | [references/OpenJK/code/icarus/IcarusImplementation.h](../../references/OpenJK/code/icarus/IcarusImplementation.h) | [mission](jkx-mission-source-inventory.md) | Unresolved | 3 | 0 | — | 19 |
| jk3sp | [references/OpenJK/code/icarus/IcarusInterface.h](../../references/OpenJK/code/icarus/IcarusInterface.h) | [mission](jkx-mission-source-inventory.md) | Unresolved | 0 | 0 | — | 1 |
| jk3sp | [references/OpenJK/code/icarus/Sequence.cpp](../../references/OpenJK/code/icarus/Sequence.cpp) | [mission](jkx-mission-source-inventory.md) | Academy reference | 23 | 2 | — | 0 |
| jk3sp | [references/OpenJK/code/icarus/sequence.h](../../references/OpenJK/code/icarus/sequence.h) | [mission](jkx-mission-source-inventory.md) | Unresolved | 12 | 0 | — | 8 |
| jk3sp | [references/OpenJK/code/icarus/Sequencer.cpp](../../references/OpenJK/code/icarus/Sequencer.cpp) | [mission](jkx-mission-source-inventory.md) | Academy reference | 45 | 5 | — | 0 |
| jk3sp | [references/OpenJK/code/icarus/sequencer.h](../../references/OpenJK/code/icarus/sequencer.h) | [mission](jkx-mission-source-inventory.md) | Unresolved | 7 | 0 | — | 14 |
| jk3sp | [references/OpenJK/code/icarus/StdAfx.h](../../references/OpenJK/code/icarus/StdAfx.h) | [mission](jkx-mission-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/icarus/TaskManager.cpp](../../references/OpenJK/code/icarus/TaskManager.cpp) | [mission](jkx-mission-source-inventory.md) | Academy reference | 56 | 9 | — | 0 |
| jk3sp | [references/OpenJK/code/icarus/taskmanager.h](../../references/OpenJK/code/icarus/taskmanager.h) | [mission](jkx-mission-source-inventory.md) | Unresolved | 19 | 0 | — | 18 |
| jk3sp | [references/OpenJK/code/ui/gameinfo.cpp](../../references/OpenJK/code/ui/gameinfo.cpp) | [systems](jkx-systems-source-inventory.md) | Unresolved | 1 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/ui/gameinfo.h](../../references/OpenJK/code/ui/gameinfo.h) | [systems](jkx-systems-source-inventory.md) | Unresolved | 0 | 0 | — | 9 |
| jk3sp | [references/OpenJK/code/ui/menudef.h](../../references/OpenJK/code/ui/menudef.h) | [systems](jkx-systems-source-inventory.md) | Unresolved | 0 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/ui/ui_atoms.cpp](../../references/OpenJK/code/ui/ui_atoms.cpp) | [systems](jkx-systems-source-inventory.md) | Academy reference | 15 | 1 | — | 0 |
| jk3sp | [references/OpenJK/code/ui/ui_connect.cpp](../../references/OpenJK/code/ui/ui_connect.cpp) | [systems](jkx-systems-source-inventory.md) | Unresolved | 5 | 0 | — | 0 |
| jk3sp | [references/OpenJK/code/ui/ui_local.h](../../references/OpenJK/code/ui/ui_local.h) | [systems](jkx-systems-source-inventory.md) | Unresolved | 0 | 0 | — | 78 |
| jk3sp | [references/OpenJK/code/ui/ui_main.cpp](../../references/OpenJK/code/ui/ui_main.cpp) | [systems](jkx-systems-source-inventory.md) | Academy reference | 116 | 14 | — | 24 |
| jk3sp | [references/OpenJK/code/ui/ui_public.h](../../references/OpenJK/code/ui/ui_public.h) | [systems](jkx-systems-source-inventory.md) | Unresolved | 0 | 0 | — | 70 |
| jk3sp | [references/OpenJK/code/ui/ui_saber.cpp](../../references/OpenJK/code/ui/ui_saber.cpp) | [saber](jkx-saber-source-inventory.md) | Academy reference | 19 | 19 | — | 0 |
| jk3sp | [references/OpenJK/code/ui/ui_shared.cpp](../../references/OpenJK/code/ui/ui_shared.cpp) | [systems](jkx-systems-source-inventory.md) | Academy reference | 318 | 3 | — | 15 |
| jk3sp | [references/OpenJK/code/ui/ui_shared.h](../../references/OpenJK/code/ui/ui_shared.h) | [systems](jkx-systems-source-inventory.md) | Unresolved | 0 | 0 | — | 259 |
| jk3sp | [references/OpenJK/code/ui/ui_syscalls.cpp](../../references/OpenJK/code/ui/ui_syscalls.cpp) | [systems](jkx-systems-source-inventory.md) | Academy reference | 19 | 3 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/ai.h](../../references/OpenJK/codemp/game/ai.h) | [npc](jkx-npc-source-inventory.md) | MP reference only | 0 | 0 | — | 21 |
| jk3mp | [references/OpenJK/codemp/game/ai_main.c](../../references/OpenJK/codemp/game/ai_main.c) | [bots](jkx-bots-source-inventory.md) | MP reference only | 109 | 101 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/ai_main.h](../../references/OpenJK/codemp/game/ai_main.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 149 |
| jk3mp | [references/OpenJK/codemp/game/ai_util.c](../../references/OpenJK/codemp/game/ai_util.c) | [bots](jkx-bots-source-inventory.md) | MP reference only | 12 | 12 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/ai_wpnav.c](../../references/OpenJK/codemp/game/ai_wpnav.c) | [bots](jkx-bots-source-inventory.md) | MP reference only | 49 | 34 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/AnimalNPC.c](../../references/OpenJK/codemp/game/AnimalNPC.c) | [player](jkx-player-source-inventory.md) | MP reference only | 9 | 1 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/anims.h](../../references/OpenJK/codemp/game/anims.h) | [player](jkx-player-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/b_local.h](../../references/OpenJK/codemp/game/b_local.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 11 |
| jk3mp | [references/OpenJK/codemp/game/b_public.h](../../references/OpenJK/codemp/game/b_public.h) | [npc](jkx-npc-source-inventory.md) | MP reference only | 0 | 0 | — | 116 |
| jk3mp | [references/OpenJK/codemp/game/bg_g2_utils.c](../../references/OpenJK/codemp/game/bg_g2_utils.c) | [player](jkx-player-source-inventory.md) | MP reference only | 2 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/bg_local.h](../../references/OpenJK/codemp/game/bg_local.h) | [player](jkx-player-source-inventory.md) | MP reference only | 0 | 0 | — | 12 |
| jk3mp | [references/OpenJK/codemp/game/bg_misc.c](../../references/OpenJK/codemp/game/bg_misc.c) | [player](jkx-player-source-inventory.md) | MP reference only | 37 | 3 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/bg_panimate.c](../../references/OpenJK/codemp/game/bg_panimate.c) | [player](jkx-player-source-inventory.md) | MP reference only | 88 | 20 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/bg_pmove.c](../../references/OpenJK/codemp/game/bg_pmove.c) | [player](jkx-player-source-inventory.md) | MP reference only | 106 | 39 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/bg_public.h](../../references/OpenJK/codemp/game/bg_public.h) | [player](jkx-player-source-inventory.md) | MP reference only | 0 | 0 | — | 172 |
| jk3mp | [references/OpenJK/codemp/game/bg_saber.c](../../references/OpenJK/codemp/game/bg_saber.c) | [saber](jkx-saber-source-inventory.md) | MP reference only | 44 | 19 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/bg_saberLoad.c](../../references/OpenJK/codemp/game/bg_saberLoad.c) | [saber](jkx-saber-source-inventory.md) | MP reference only | 187 | 2 | — | 3 |
| jk3mp | [references/OpenJK/codemp/game/bg_saga.c](../../references/OpenJK/codemp/game/bg_saga.c) | [player](jkx-player-source-inventory.md) | MP reference only | 20 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/bg_saga.h](../../references/OpenJK/codemp/game/bg_saga.h) | [player](jkx-player-source-inventory.md) | MP reference only | 0 | 0 | — | 29 |
| jk3mp | [references/OpenJK/codemp/game/bg_slidemove.c](../../references/OpenJK/codemp/game/bg_slidemove.c) | [player](jkx-player-source-inventory.md) | MP reference only | 5 | 2 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/bg_vehicleLoad.c](../../references/OpenJK/codemp/game/bg_vehicleLoad.c) | [player](jkx-player-source-inventory.md) | MP reference only | 17 | 0 | — | 3 |
| jk3mp | [references/OpenJK/codemp/game/bg_vehicles.h](../../references/OpenJK/codemp/game/bg_vehicles.h) | [player](jkx-player-source-inventory.md) | MP reference only | 0 | 0 | — | 252 |
| jk3mp | [references/OpenJK/codemp/game/bg_weapons.c](../../references/OpenJK/codemp/game/bg_weapons.c) | [weapon](jkx-weapon-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/bg_weapons.h](../../references/OpenJK/codemp/game/bg_weapons.h) | [weapon](jkx-weapon-source-inventory.md) | MP reference only | 0 | 0 | — | 15 |
| jk3mp | [references/OpenJK/codemp/game/chars.h](../../references/OpenJK/codemp/game/chars.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/FighterNPC.c](../../references/OpenJK/codemp/game/FighterNPC.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 28 | 1 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_active.c](../../references/OpenJK/codemp/game/g_active.c) | [player](jkx-player-source-inventory.md) | MP reference only | 35 | 12 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_bot.c](../../references/OpenJK/codemp/game/g_bot.c) | [bots](jkx-bots-source-inventory.md) | MP reference only | 27 | 27 | — | 2 |
| jk3mp | [references/OpenJK/codemp/game/g_client.c](../../references/OpenJK/codemp/game/g_client.c) | [player](jkx-player-source-inventory.md) | MP reference only | 52 | 13 | — | 4 |
| jk3mp | [references/OpenJK/codemp/game/g_cmds.c](../../references/OpenJK/codemp/game/g_cmds.c) | [network](jkx-network-source-inventory.md) | MP reference only | 76 | 11 | — | 10 |
| jk3mp | [references/OpenJK/codemp/game/g_combat.c](../../references/OpenJK/codemp/game/g_combat.c) | [combat](jkx-combat-source-inventory.md) | MP reference only | 43 | 17 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_cvar.c](../../references/OpenJK/codemp/game/g_cvar.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 6 | 0 | — | 6 |
| jk3mp | [references/OpenJK/codemp/game/g_exphysics.c](../../references/OpenJK/codemp/game/g_exphysics.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 1 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_ICARUScb.c](../../references/OpenJK/codemp/game/g_ICARUScb.c) | [mission](jkx-mission-source-inventory.md) | MP reference only | 161 | 17 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_ICARUScb.h](../../references/OpenJK/codemp/game/g_ICARUScb.h) | [mission](jkx-mission-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_items.c](../../references/OpenJK/codemp/game/g_items.c) | [weapon](jkx-weapon-source-inventory.md) | MP reference only | 68 | 24 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_local.h](../../references/OpenJK/codemp/game/g_local.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 519 |
| jk3mp | [references/OpenJK/codemp/game/g_log.c](../../references/OpenJK/codemp/game/g_log.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 32 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_main.c](../../references/OpenJK/codemp/game/g_main.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 68 | 5 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_mem.c](../../references/OpenJK/codemp/game/g_mem.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 3 | 3 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_misc.c](../../references/OpenJK/codemp/game/g_misc.c) | [world](jkx-world-source-inventory.md) | MP reference only | 92 | 24 | — | 5 |
| jk3mp | [references/OpenJK/codemp/game/g_missile.c](../../references/OpenJK/codemp/game/g_missile.c) | [weapon](jkx-weapon-source-inventory.md) | MP reference only | 10 | 7 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_mover.c](../../references/OpenJK/codemp/game/g_mover.c) | [world](jkx-world-source-inventory.md) | MP reference only | 72 | 39 | — | 4 |
| jk3mp | [references/OpenJK/codemp/game/g_nav.c](../../references/OpenJK/codemp/game/g_nav.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 50 | 40 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_nav.h](../../references/OpenJK/codemp/game/g_nav.h) | [npc](jkx-npc-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_navnew.c](../../references/OpenJK/codemp/game/g_navnew.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 13 | 13 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_object.c](../../references/OpenJK/codemp/game/g_object.c) | [world](jkx-world-source-inventory.md) | MP reference only | 4 | 4 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_public.h](../../references/OpenJK/codemp/game/g_public.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 448 |
| jk3mp | [references/OpenJK/codemp/game/g_saga.c](../../references/OpenJK/codemp/game/g_saga.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 38 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_session.c](../../references/OpenJK/codemp/game/g_session.c) | [modes](jkx-modes-source-inventory.md) | MP reference only | 5 | 5 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_spawn.c](../../references/OpenJK/codemp/game/g_spawn.c) | [world](jkx-world-source-inventory.md) | MP reference only | 23 | 12 | — | 5 |
| jk3mp | [references/OpenJK/codemp/game/g_svcmds.c](../../references/OpenJK/codemp/game/g_svcmds.c) | [network](jkx-network-source-inventory.md) | MP reference only | 14 | 2 | — | 5 |
| jk3mp | [references/OpenJK/codemp/game/g_syscalls.c](../../references/OpenJK/codemp/game/g_syscalls.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 322 | 4 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_target.c](../../references/OpenJK/codemp/game/g_target.c) | [world](jkx-world-source-inventory.md) | MP reference only | 43 | 29 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_team.c](../../references/OpenJK/codemp/game/g_team.c) | [modes](jkx-modes-source-inventory.md) | MP reference only | 35 | 1 | — | 7 |
| jk3mp | [references/OpenJK/codemp/game/g_team.h](../../references/OpenJK/codemp/game/g_team.h) | [modes](jkx-modes-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_timer.c](../../references/OpenJK/codemp/game/g_timer.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 12 | 2 | — | 3 |
| jk3mp | [references/OpenJK/codemp/game/g_trigger.c](../../references/OpenJK/codemp/game/g_trigger.c) | [world](jkx-world-source-inventory.md) | MP reference only | 40 | 22 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_turret.c](../../references/OpenJK/codemp/game/g_turret.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 14 | 9 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_turret_G2.c](../../references/OpenJK/codemp/game/g_turret_G2.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 15 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_utils.c](../../references/OpenJK/codemp/game/g_utils.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 65 | 26 | — | 3 |
| jk3mp | [references/OpenJK/codemp/game/g_vehicles.c](../../references/OpenJK/codemp/game/g_vehicles.c) | [world](jkx-world-source-inventory.md) | MP reference only | 36 | 1 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_vehicleTurret.c](../../references/OpenJK/codemp/game/g_vehicleTurret.c) | [world](jkx-world-source-inventory.md) | MP reference only | 6 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_weapon.c](../../references/OpenJK/codemp/game/g_weapon.c) | [weapon](jkx-weapon-source-inventory.md) | MP reference only | 86 | 46 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/g_xcvar.h](../../references/OpenJK/codemp/game/g_xcvar.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/inv.h](../../references/OpenJK/codemp/game/inv.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/match.h](../../references/OpenJK/codemp/game/match.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC.c](../../references/OpenJK/codemp/game/NPC.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 43 | 41 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_AI_Atst.c](../../references/OpenJK/codemp/game/NPC_AI_Atst.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 10 | 10 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_AI_Default.c](../../references/OpenJK/codemp/game/NPC_AI_Default.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 15 | 15 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_AI_Droid.c](../../references/OpenJK/codemp/game/NPC_AI_Droid.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 14 | 14 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_AI_GalakMech.c](../../references/OpenJK/codemp/game/NPC_AI_GalakMech.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 14 | 14 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_AI_Grenadier.c](../../references/OpenJK/codemp/game/NPC_AI_Grenadier.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 11 | 11 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_AI_Howler.c](../../references/OpenJK/codemp/game/NPC_AI_Howler.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 9 | 9 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_AI_ImperialProbe.c](../../references/OpenJK/codemp/game/NPC_AI_ImperialProbe.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 12 | 12 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_AI_Interrogator.c](../../references/OpenJK/codemp/game/NPC_AI_Interrogator.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 10 | 10 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_AI_Jedi.c](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 69 | 55 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_AI_Mark1.c](../../references/OpenJK/codemp/game/NPC_AI_Mark1.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 16 | 16 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_AI_Mark2.c](../../references/OpenJK/codemp/game/NPC_AI_Mark2.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 10 | 10 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_AI_MineMonster.c](../../references/OpenJK/codemp/game/NPC_AI_MineMonster.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 9 | 9 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_AI_Rancor.c](../../references/OpenJK/codemp/game/NPC_AI_Rancor.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 16 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_AI_Remote.c](../../references/OpenJK/codemp/game/NPC_AI_Remote.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 11 | 11 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_AI_Seeker.c](../../references/OpenJK/codemp/game/NPC_AI_Seeker.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 11 | 10 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_AI_Sentry.c](../../references/OpenJK/codemp/game/NPC_AI_Sentry.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 12 | 12 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_AI_Sniper.c](../../references/OpenJK/codemp/game/NPC_AI_Sniper.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 15 | 15 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_AI_Stormtrooper.c](../../references/OpenJK/codemp/game/NPC_AI_Stormtrooper.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 31 | 31 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_AI_Utils.c](../../references/OpenJK/codemp/game/NPC_AI_Utils.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 23 | 22 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_AI_Wampa.c](../../references/OpenJK/codemp/game/NPC_AI_Wampa.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 11 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_behavior.c](../../references/OpenJK/codemp/game/NPC_behavior.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 21 | 21 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_combat.c](../../references/OpenJK/codemp/game/NPC_combat.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 43 | 42 | — | 2 |
| jk3mp | [references/OpenJK/codemp/game/NPC_goal.c](../../references/OpenJK/codemp/game/NPC_goal.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 7 | 7 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/npc_headers.h](../../references/OpenJK/codemp/game/npc_headers.h) | [npc](jkx-npc-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_misc.c](../../references/OpenJK/codemp/game/NPC_misc.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 2 | 2 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_move.c](../../references/OpenJK/codemp/game/NPC_move.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 11 | 11 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_reactions.c](../../references/OpenJK/codemp/game/NPC_reactions.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 12 | 12 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_senses.c](../../references/OpenJK/codemp/game/NPC_senses.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 28 | 22 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_sounds.c](../../references/OpenJK/codemp/game/NPC_sounds.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 2 | 2 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_spawn.c](../../references/OpenJK/codemp/game/NPC_spawn.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 91 | 68 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_stats.c](../../references/OpenJK/codemp/game/NPC_stats.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 10 | 10 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/NPC_utils.c](../../references/OpenJK/codemp/game/NPC_utils.c) | [npc](jkx-npc-source-inventory.md) | MP reference only | 35 | 23 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/say.h](../../references/OpenJK/codemp/game/say.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/SpeederNPC.c](../../references/OpenJK/codemp/game/SpeederNPC.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 8 | 1 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/surfaceflags.h](../../references/OpenJK/codemp/game/surfaceflags.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/teams.h](../../references/OpenJK/codemp/game/teams.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/tri_coll_test.c](../../references/OpenJK/codemp/game/tri_coll_test.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 2 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/w_force.c](../../references/OpenJK/codemp/game/w_force.c) | [force](jkx-force-source-inventory.md) | MP reference only | 53 | 21 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/w_saber.c](../../references/OpenJK/codemp/game/w_saber.c) | [saber](jkx-saber-source-inventory.md) | MP reference only | 78 | 12 | — | 3 |
| jk3mp | [references/OpenJK/codemp/game/w_saber.h](../../references/OpenJK/codemp/game/w_saber.h) | [saber](jkx-saber-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/game/WalkerNPC.c](../../references/OpenJK/codemp/game/WalkerNPC.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 8 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/animtable.h](../../references/OpenJK/codemp/cgame/animtable.h) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_consolecmds.c](../../references/OpenJK/codemp/cgame/cg_consolecmds.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 17 | 4 | — | 2 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_cvar.c](../../references/OpenJK/codemp/cgame/cg_cvar.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 5 | 2 | — | 5 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_draw.c](../../references/OpenJK/codemp/cgame/cg_draw.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 105 | 26 | — | 8 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_drawtools.c](../../references/OpenJK/codemp/cgame/cg_drawtools.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 24 | 12 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_effects.c](../../references/OpenJK/codemp/cgame/cg_effects.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 17 | 8 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_ents.c](../../references/OpenJK/codemp/cgame/cg_ents.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 39 | 19 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_event.c](../../references/OpenJK/codemp/cgame/cg_event.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 20 | 6 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_info.c](../../references/OpenJK/codemp/cgame/cg_info.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 5 | 3 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_light.c](../../references/OpenJK/codemp/cgame/cg_light.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 3 | 3 | — | 3 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_local.h](../../references/OpenJK/codemp/cgame/cg_local.h) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 0 | 0 | — | 876 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_localents.c](../../references/OpenJK/codemp/cgame/cg_localents.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 21 | 11 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_main.c](../../references/OpenJK/codemp/cgame/cg_main.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 72 | 20 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_marks.c](../../references/OpenJK/codemp/cgame/cg_marks.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 5 | 5 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_newDraw.c](../../references/OpenJK/codemp/cgame/cg_newDraw.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 23 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_players.c](../../references/OpenJK/codemp/cgame/cg_players.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 91 | 18 | — | 12 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_playerstate.c](../../references/OpenJK/codemp/cgame/cg_playerstate.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 8 | 5 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_predict.c](../../references/OpenJK/codemp/cgame/cg_predict.c) | [network](jkx-network-source-inventory.md) | MP reference only | 15 | 8 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_public.h](../../references/OpenJK/codemp/cgame/cg_public.h) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 0 | 0 | — | 313 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_saga.c](../../references/OpenJK/codemp/cgame/cg_saga.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 13 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_scoreboard.c](../../references/OpenJK/codemp/cgame/cg_scoreboard.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 6 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_servercmds.c](../../references/OpenJK/codemp/cgame/cg_servercmds.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 35 | 4 | — | 2 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_snapshot.c](../../references/OpenJK/codemp/cgame/cg_snapshot.c) | [network](jkx-network-source-inventory.md) | MP reference only | 7 | 7 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_spawn.c](../../references/OpenJK/codemp/cgame/cg_spawn.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 17 | 2 | — | 2 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_syscalls.c](../../references/OpenJK/codemp/cgame/cg_syscalls.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 229 | 12 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_turret.c](../../references/OpenJK/codemp/cgame/cg_turret.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 2 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_view.c](../../references/OpenJK/codemp/cgame/cg_view.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 43 | 21 | — | 2 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_weaponinit.c](../../references/OpenJK/codemp/cgame/cg_weaponinit.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 1 | 1 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_weapons.c](../../references/OpenJK/codemp/cgame/cg_weapons.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 28 | 17 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/cg_xcvar.h](../../references/OpenJK/codemp/cgame/cg_xcvar.h) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/fx_blaster.c](../../references/OpenJK/codemp/cgame/fx_blaster.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 4 | 4 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/fx_bowcaster.c](../../references/OpenJK/codemp/cgame/fx_bowcaster.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 4 | 3 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/fx_bryarpistol.c](../../references/OpenJK/codemp/cgame/fx_bryarpistol.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 13 | 7 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/fx_demp2.c](../../references/OpenJK/codemp/cgame/fx_demp2.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 5 | 4 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/fx_disruptor.c](../../references/OpenJK/codemp/cgame/fx_disruptor.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 6 | 3 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/fx_flechette.c](../../references/OpenJK/codemp/cgame/fx_flechette.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 4 | 4 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/fx_force.c](../../references/OpenJK/codemp/cgame/fx_force.c) | [force](jkx-force-source-inventory.md) | MP reference only | 1 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/fx_heavyrepeater.c](../../references/OpenJK/codemp/cgame/fx_heavyrepeater.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 7 | 6 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/fx_local.h](../../references/OpenJK/codemp/cgame/fx_local.h) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/cgame/fx_rocketlauncher.c](../../references/OpenJK/codemp/cgame/fx_rocketlauncher.c) | [presentation](jkx-presentation-source-inventory.md) | MP reference only | 4 | 4 | — | 0 |
| jk3mp | [references/OpenJK/codemp/icarus/BlockStream.cpp](../../references/OpenJK/codemp/icarus/BlockStream.cpp) | [mission](jkx-mission-source-inventory.md) | MP reference only | 38 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/icarus/blockstream.h](../../references/OpenJK/codemp/icarus/blockstream.h) | [mission](jkx-mission-source-inventory.md) | MP reference only | 15 | 0 | — | 11 |
| jk3mp | [references/OpenJK/codemp/icarus/GameInterface.cpp](../../references/OpenJK/codemp/icarus/GameInterface.cpp) | [mission](jkx-mission-source-inventory.md) | MP reference only | 15 | 2 | — | 0 |
| jk3mp | [references/OpenJK/codemp/icarus/GameInterface.h](../../references/OpenJK/codemp/icarus/GameInterface.h) | [mission](jkx-mission-source-inventory.md) | MP reference only | 0 | 0 | — | 2 |
| jk3mp | [references/OpenJK/codemp/icarus/icarus.h](../../references/OpenJK/codemp/icarus/icarus.h) | [mission](jkx-mission-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/icarus/Instance.cpp](../../references/OpenJK/codemp/icarus/Instance.cpp) | [mission](jkx-mission-source-inventory.md) | MP reference only | 31 | 2 | — | 0 |
| jk3mp | [references/OpenJK/codemp/icarus/instance.h](../../references/OpenJK/codemp/icarus/instance.h) | [mission](jkx-mission-source-inventory.md) | MP reference only | 1 | 0 | — | 11 |
| jk3mp | [references/OpenJK/codemp/icarus/Interface.cpp](../../references/OpenJK/codemp/icarus/Interface.cpp) | [mission](jkx-mission-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/icarus/interface.h](../../references/OpenJK/codemp/icarus/interface.h) | [mission](jkx-mission-source-inventory.md) | MP reference only | 0 | 0 | — | 40 |
| jk3mp | [references/OpenJK/codemp/icarus/Interpreter.cpp](../../references/OpenJK/codemp/icarus/Interpreter.cpp) | [mission](jkx-mission-source-inventory.md) | MP reference only | 54 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/icarus/interpreter.h](../../references/OpenJK/codemp/icarus/interpreter.h) | [mission](jkx-mission-source-inventory.md) | MP reference only | 3 | 0 | — | 15 |
| jk3mp | [references/OpenJK/codemp/icarus/Memory.cpp](../../references/OpenJK/codemp/icarus/Memory.cpp) | [mission](jkx-mission-source-inventory.md) | MP reference only | 2 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/icarus/Q3_Interface.cpp](../../references/OpenJK/codemp/icarus/Q3_Interface.cpp) | [mission](jkx-mission-source-inventory.md) | MP reference only | 44 | 16 | — | 0 |
| jk3mp | [references/OpenJK/codemp/icarus/Q3_Interface.h](../../references/OpenJK/codemp/icarus/Q3_Interface.h) | [mission](jkx-mission-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/icarus/Q3_Registers.cpp](../../references/OpenJK/codemp/icarus/Q3_Registers.cpp) | [mission](jkx-mission-source-inventory.md) | MP reference only | 16 | 3 | — | 0 |
| jk3mp | [references/OpenJK/codemp/icarus/Q3_Registers.h](../../references/OpenJK/codemp/icarus/Q3_Registers.h) | [mission](jkx-mission-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/icarus/Sequence.cpp](../../references/OpenJK/codemp/icarus/Sequence.cpp) | [mission](jkx-mission-source-inventory.md) | MP reference only | 20 | 2 | — | 0 |
| jk3mp | [references/OpenJK/codemp/icarus/sequence.h](../../references/OpenJK/codemp/icarus/sequence.h) | [mission](jkx-mission-source-inventory.md) | MP reference only | 13 | 0 | — | 9 |
| jk3mp | [references/OpenJK/codemp/icarus/Sequencer.cpp](../../references/OpenJK/codemp/icarus/Sequencer.cpp) | [mission](jkx-mission-source-inventory.md) | MP reference only | 45 | 5 | — | 0 |
| jk3mp | [references/OpenJK/codemp/icarus/sequencer.h](../../references/OpenJK/codemp/icarus/sequencer.h) | [mission](jkx-mission-source-inventory.md) | MP reference only | 8 | 0 | — | 15 |
| jk3mp | [references/OpenJK/codemp/icarus/TaskManager.cpp](../../references/OpenJK/codemp/icarus/TaskManager.cpp) | [mission](jkx-mission-source-inventory.md) | MP reference only | 56 | 9 | — | 0 |
| jk3mp | [references/OpenJK/codemp/icarus/taskmanager.h](../../references/OpenJK/codemp/icarus/taskmanager.h) | [mission](jkx-mission-source-inventory.md) | MP reference only | 11 | 0 | — | 17 |
| jk3mp | [references/OpenJK/codemp/icarus/Tokenizer.cpp](../../references/OpenJK/codemp/icarus/Tokenizer.cpp) | [mission](jkx-mission-source-inventory.md) | MP reference only | 233 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/icarus/tokenizer.h](../../references/OpenJK/codemp/icarus/tokenizer.h) | [mission](jkx-mission-source-inventory.md) | MP reference only | 1 | 0 | — | 49 |
| jk3mp | [references/OpenJK/codemp/ui/keycodes.h](../../references/OpenJK/codemp/ui/keycodes.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/ui/menudef.h](../../references/OpenJK/codemp/ui/menudef.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/ui/ui_atoms.c](../../references/OpenJK/codemp/ui/ui_atoms.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 12 | 0 | — | 2 |
| jk3mp | [references/OpenJK/codemp/ui/ui_cvar.c](../../references/OpenJK/codemp/ui/ui_cvar.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 5 | 0 | — | 5 |
| jk3mp | [references/OpenJK/codemp/ui/ui_force.c](../../references/OpenJK/codemp/ui/ui_force.c) | [force](jkx-force-source-inventory.md) | MP reference only | 14 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/ui/ui_force.h](../../references/OpenJK/codemp/ui/ui_force.h) | [force](jkx-force-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/ui/ui_gameinfo.c](../../references/OpenJK/codemp/ui/ui_gameinfo.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 9 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/ui/ui_local.h](../../references/OpenJK/codemp/ui/ui_local.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 203 |
| jk3mp | [references/OpenJK/codemp/ui/ui_main.c](../../references/OpenJK/codemp/ui/ui_main.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 210 | 9 | — | 11 |
| jk3mp | [references/OpenJK/codemp/ui/ui_public.h](../../references/OpenJK/codemp/ui/ui_public.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 149 |
| jk3mp | [references/OpenJK/codemp/ui/ui_saber.c](../../references/OpenJK/codemp/ui/ui_saber.c) | [saber](jkx-saber-source-inventory.md) | MP reference only | 17 | 15 | — | 0 |
| jk3mp | [references/OpenJK/codemp/ui/ui_shared.c](../../references/OpenJK/codemp/ui/ui_shared.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 319 | 3 | — | 17 |
| jk3mp | [references/OpenJK/codemp/ui/ui_shared.h](../../references/OpenJK/codemp/ui/ui_shared.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 280 |
| jk3mp | [references/OpenJK/codemp/ui/ui_syscalls.c](../../references/OpenJK/codemp/ui/ui_syscalls.c) | [systems](jkx-systems-source-inventory.md) | MP reference only | 142 | 9 | — | 0 |
| jk3mp | [references/OpenJK/codemp/ui/ui_xcvar.h](../../references/OpenJK/codemp/ui/ui_xcvar.h) | [systems](jkx-systems-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/aasfile.h](../../references/OpenJK/codemp/botlib/aasfile.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 50 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas.h](../../references/OpenJK/codemp/botlib/be_aas.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 58 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_bsp.h](../../references/OpenJK/codemp/botlib/be_aas_bsp.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_bspq3.cpp](../../references/OpenJK/codemp/botlib/be_aas_bspq3.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 21 | 0 | — | 14 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_cluster.cpp](../../references/OpenJK/codemp/botlib/be_aas_cluster.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 28 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_cluster.h](../../references/OpenJK/codemp/botlib/be_aas_cluster.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_debug.cpp](../../references/OpenJK/codemp/botlib/be_aas_debug.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 19 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_debug.h](../../references/OpenJK/codemp/botlib/be_aas_debug.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_def.h](../../references/OpenJK/codemp/botlib/be_aas_def.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 146 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_entity.cpp](../../references/OpenJK/codemp/botlib/be_aas_entity.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 15 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_entity.h](../../references/OpenJK/codemp/botlib/be_aas_entity.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_file.cpp](../../references/OpenJK/codemp/botlib/be_aas_file.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 8 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_file.h](../../references/OpenJK/codemp/botlib/be_aas_file.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_funcs.h](../../references/OpenJK/codemp/botlib/be_aas_funcs.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_main.cpp](../../references/OpenJK/codemp/botlib/be_aas_main.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 12 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_main.h](../../references/OpenJK/codemp/botlib/be_aas_main.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_move.cpp](../../references/OpenJK/codemp/botlib/be_aas_move.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 18 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_move.h](../../references/OpenJK/codemp/botlib/be_aas_move.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_optimize.cpp](../../references/OpenJK/codemp/botlib/be_aas_optimize.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 8 | 0 | — | 15 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_optimize.h](../../references/OpenJK/codemp/botlib/be_aas_optimize.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_reach.cpp](../../references/OpenJK/codemp/botlib/be_aas_reach.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 53 | 0 | — | 8 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_reach.h](../../references/OpenJK/codemp/botlib/be_aas_reach.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_route.cpp](../../references/OpenJK/codemp/botlib/be_aas_route.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 51 | 0 | — | 8 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_route.h](../../references/OpenJK/codemp/botlib/be_aas_route.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_routealt.cpp](../../references/OpenJK/codemp/botlib/be_aas_routealt.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 4 | 0 | — | 3 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_routealt.h](../../references/OpenJK/codemp/botlib/be_aas_routealt.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_sample.cpp](../../references/OpenJK/codemp/botlib/be_aas_sample.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 28 | 0 | — | 5 |
| jk3mp | [references/OpenJK/codemp/botlib/be_aas_sample.h](../../references/OpenJK/codemp/botlib/be_aas_sample.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_ai_char.cpp](../../references/OpenJK/codemp/botlib/be_ai_char.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 19 | 0 | — | 8 |
| jk3mp | [references/OpenJK/codemp/botlib/be_ai_char.h](../../references/OpenJK/codemp/botlib/be_ai_char.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_ai_chat.cpp](../../references/OpenJK/codemp/botlib/be_ai_chat.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 60 | 0 | — | 55 |
| jk3mp | [references/OpenJK/codemp/botlib/be_ai_chat.h](../../references/OpenJK/codemp/botlib/be_ai_chat.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 12 |
| jk3mp | [references/OpenJK/codemp/botlib/be_ai_gen.cpp](../../references/OpenJK/codemp/botlib/be_ai_gen.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 2 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_ai_gen.h](../../references/OpenJK/codemp/botlib/be_ai_gen.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_ai_goal.cpp](../../references/OpenJK/codemp/botlib/be_ai_goal.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 43 | 0 | — | 43 |
| jk3mp | [references/OpenJK/codemp/botlib/be_ai_goal.h](../../references/OpenJK/codemp/botlib/be_ai_goal.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 8 |
| jk3mp | [references/OpenJK/codemp/botlib/be_ai_move.cpp](../../references/OpenJK/codemp/botlib/be_ai_move.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 67 | 0 | — | 24 |
| jk3mp | [references/OpenJK/codemp/botlib/be_ai_move.h](../../references/OpenJK/codemp/botlib/be_ai_move.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 21 |
| jk3mp | [references/OpenJK/codemp/botlib/be_ai_weap.cpp](../../references/OpenJK/codemp/botlib/be_ai_weap.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 14 | 0 | — | 6 |
| jk3mp | [references/OpenJK/codemp/botlib/be_ai_weap.h](../../references/OpenJK/codemp/botlib/be_ai_weap.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 38 |
| jk3mp | [references/OpenJK/codemp/botlib/be_ai_weight.cpp](../../references/OpenJK/codemp/botlib/be_ai_weight.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 24 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_ai_weight.h](../../references/OpenJK/codemp/botlib/be_ai_weight.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 13 |
| jk3mp | [references/OpenJK/codemp/botlib/be_ea.cpp](../../references/OpenJK/codemp/botlib/be_ea.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 34 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_ea.h](../../references/OpenJK/codemp/botlib/be_ea.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_interface.cpp](../../references/OpenJK/codemp/botlib/be_interface.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 16 | 1 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/be_interface.h](../../references/OpenJK/codemp/botlib/be_interface.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 8 |
| jk3mp | [references/OpenJK/codemp/botlib/botlib.h](../../references/OpenJK/codemp/botlib/botlib.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 199 |
| jk3mp | [references/OpenJK/codemp/botlib/l_crc.cpp](../../references/OpenJK/codemp/botlib/l_crc.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 5 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/l_crc.h](../../references/OpenJK/codemp/botlib/l_crc.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/l_libvar.cpp](../../references/OpenJK/codemp/botlib/l_libvar.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 13 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/l_libvar.h](../../references/OpenJK/codemp/botlib/l_libvar.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 6 |
| jk3mp | [references/OpenJK/codemp/botlib/l_log.cpp](../../references/OpenJK/codemp/botlib/l_log.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 7 | 0 | — | 3 |
| jk3mp | [references/OpenJK/codemp/botlib/l_log.h](../../references/OpenJK/codemp/botlib/l_log.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/l_memory.cpp](../../references/OpenJK/codemp/botlib/l_memory.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 21 | 0 | — | 8 |
| jk3mp | [references/OpenJK/codemp/botlib/l_memory.h](../../references/OpenJK/codemp/botlib/l_memory.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/l_precomp.cpp](../../references/OpenJK/codemp/botlib/l_precomp.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 82 | 0 | — | 14 |
| jk3mp | [references/OpenJK/codemp/botlib/l_precomp.h](../../references/OpenJK/codemp/botlib/l_precomp.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 28 |
| jk3mp | [references/OpenJK/codemp/botlib/l_script.cpp](../../references/OpenJK/codemp/botlib/l_script.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 38 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/l_script.h](../../references/OpenJK/codemp/botlib/l_script.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 29 |
| jk3mp | [references/OpenJK/codemp/botlib/l_struct.cpp](../../references/OpenJK/codemp/botlib/l_struct.cpp) | [bots](jkx-bots-source-inventory.md) | MP reference only | 9 | 0 | — | 0 |
| jk3mp | [references/OpenJK/codemp/botlib/l_struct.h](../../references/OpenJK/codemp/botlib/l_struct.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 9 |
| jk3mp | [references/OpenJK/codemp/botlib/l_utils.h](../../references/OpenJK/codemp/botlib/l_utils.h) | [bots](jkx-bots-source-inventory.md) | MP reference only | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/GameTitle.h](../../src/game/jkx/GameTitle.h) | [systems](jkx-systems-source-inventory.md) | Unreviewed inline definitions | 2 | 0 | — | 0 |
| JKX | [src/game/jkx/GameVariant.h](../../src/game/jkx/GameVariant.h) | [systems](jkx-systems-source-inventory.md) | Unreviewed inline definitions | 3 | 0 | — | 0 |
| JKX | [src/game/jkx/OutcastRandom.h](../../src/game/jkx/OutcastRandom.h) | [systems](jkx-systems-source-inventory.md) | Unreviewed inline definitions | 2 | 0 | — | 0 |
| JKX | [src/game/jkx/ai/ActorShock.h](../../src/game/jkx/ai/ActorShock.h) | [npc](jkx-npc-source-inventory.md) | Unreviewed inline definitions | 2 | 0 | — | 0 |
| JKX | [src/game/jkx/ai/AlertEvents.cpp](../../src/game/jkx/ai/AlertEvents.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 14 | 11 | — | 4 |
| JKX | [src/game/jkx/ai/AlertEvents.h](../../src/game/jkx/ai/AlertEvents.h) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 0 | 0 | — | 9 |
| JKX | [src/game/jkx/ai/AlertSenses.h](../../src/game/jkx/ai/AlertSenses.h) | [npc](jkx-npc-source-inventory.md) | Unreviewed inline definitions | 1 | 0 | — | 0 |
| JKX | [src/game/jkx/ai/CeilingTurret.cpp](../../src/game/jkx/ai/CeilingTurret.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 18 | 17 | — | 0 |
| JKX | [src/game/jkx/ai/CeilingTurret.h](../../src/game/jkx/ai/CeilingTurret.h) | [npc](jkx-npc-source-inventory.md) | Unreviewed inline definitions | 1 | 0 | — | 22 |
| JKX | [src/game/jkx/ai/GalakMech.cpp](../../src/game/jkx/ai/GalakMech.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 8 | 8 | — | 0 |
| JKX | [src/game/jkx/ai/GalakMech.h](../../src/game/jkx/ai/GalakMech.h) | [npc](jkx-npc-source-inventory.md) | Declarations and data | 0 | 0 | — | 4 |
| JKX | [src/game/jkx/ai/GalakShield.h](../../src/game/jkx/ai/GalakShield.h) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 4 | 1 | — | 5 |
| JKX | [src/game/jkx/ai/Gonk.cpp](../../src/game/jkx/ai/Gonk.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 4 | 3 | — | 0 |
| JKX | [src/game/jkx/ai/Gonk.h](../../src/game/jkx/ai/Gonk.h) | [npc](jkx-npc-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/ai/GroundDroid.cpp](../../src/game/jkx/ai/GroundDroid.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 12 | 12 | — | 0 |
| JKX | [src/game/jkx/ai/GroundDroid.h](../../src/game/jkx/ai/GroundDroid.h) | [npc](jkx-npc-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/ai/ImperialProbe.cpp](../../src/game/jkx/ai/ImperialProbe.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 14 | 11 | — | 0 |
| JKX | [src/game/jkx/ai/ImperialProbe.h](../../src/game/jkx/ai/ImperialProbe.h) | [npc](jkx-npc-source-inventory.md) | Declarations and data | 0 | 0 | — | 2 |
| JKX | [src/game/jkx/ai/Interrogator.cpp](../../src/game/jkx/ai/Interrogator.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 6 | 4 | — | 0 |
| JKX | [src/game/jkx/ai/Interrogator.h](../../src/game/jkx/ai/Interrogator.h) | [npc](jkx-npc-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/ai/Jedi.cpp](../../src/game/jkx/ai/Jedi.cpp) | [jedi](jkx-jedi-source-inventory.md) | Crosswalk reference | 177 | 175 | — | 0 |
| JKX | [src/game/jkx/ai/Jedi.h](../../src/game/jkx/ai/Jedi.h) | [jedi](jkx-jedi-source-inventory.md) | Crosswalk reference | 0 | 0 | — | 34 |
| JKX | [src/game/jkx/ai/JediTactics.h](../../src/game/jkx/ai/JediTactics.h) | [jedi](jkx-jedi-source-inventory.md) | Crosswalk reference | 72 | 72 | — | 3 |
| JKX | [src/game/jkx/ai/MouseDroid.cpp](../../src/game/jkx/ai/MouseDroid.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 8 | 8 | — | 0 |
| JKX | [src/game/jkx/ai/MouseDroid.h](../../src/game/jkx/ai/MouseDroid.h) | [npc](jkx-npc-source-inventory.md) | Declarations and data | 0 | 0 | — | 1 |
| JKX | [src/game/jkx/ai/MouseSpawner.cpp](../../src/game/jkx/ai/MouseSpawner.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 4 | 4 | — | 0 |
| JKX | [src/game/jkx/ai/MouseSpawner.h](../../src/game/jkx/ai/MouseSpawner.h) | [npc](jkx-npc-source-inventory.md) | Declarations and data | 0 | 0 | — | 1 |
| JKX | [src/game/jkx/ai/NPC.cpp](../../src/game/jkx/ai/NPC.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 129 | 127 | — | 2 |
| JKX | [src/game/jkx/ai/NPC.h](../../src/game/jkx/ai/NPC.h) | [npc](jkx-npc-source-inventory.md) | Declarations and data | 0 | 0 | — | 9 |
| JKX | [src/game/jkx/ai/NPCPain.h](../../src/game/jkx/ai/NPCPain.h) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 1 | 1 | — | 0 |
| JKX | [src/game/jkx/ai/NPC_Weapon.cpp](../../src/game/jkx/ai/NPC_Weapon.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 33 | 33 | — | 0 |
| JKX | [src/game/jkx/ai/PortableSentry.cpp](../../src/game/jkx/ai/PortableSentry.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 21 | 11 | — | 0 |
| JKX | [src/game/jkx/ai/PortableSentry.h](../../src/game/jkx/ai/PortableSentry.h) | [npc](jkx-npc-source-inventory.md) | Unreviewed inline definitions | 2 | 0 | — | 20 |
| JKX | [src/game/jkx/ai/ProbeFlight.h](../../src/game/jkx/ai/ProbeFlight.h) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 9 | 9 | — | 0 |
| JKX | [src/game/jkx/ai/Sentry.cpp](../../src/game/jkx/ai/Sentry.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 10 | 9 | — | 0 |
| JKX | [src/game/jkx/ai/Sentry.h](../../src/game/jkx/ai/Sentry.h) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 1 | 0 | — | 7 |
| JKX | [src/game/jkx/ai/SightGrid.cpp](../../src/game/jkx/ai/SightGrid.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 3 | 3 | — | 0 |
| JKX | [src/game/jkx/ai/SightGrid.h](../../src/game/jkx/ai/SightGrid.h) | [npc](jkx-npc-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/ai/Squad.cpp](../../src/game/jkx/ai/Squad.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 19 | 19 | — | 0 |
| JKX | [src/game/jkx/ai/Squad.h](../../src/game/jkx/ai/Squad.h) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 0 | 0 | — | 14 |
| JKX | [src/game/jkx/ai/SquadTactics.h](../../src/game/jkx/ai/SquadTactics.h) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 11 | 11 | — | 0 |
| JKX | [src/game/jkx/ai/Stormtrooper.cpp](../../src/game/jkx/ai/Stormtrooper.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 19 | 19 | — | 0 |
| JKX | [src/game/jkx/ai/Stormtrooper.h](../../src/game/jkx/ai/Stormtrooper.h) | [npc](jkx-npc-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/ai/StormtrooperTactics.h](../../src/game/jkx/ai/StormtrooperTactics.h) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 4 | 4 | — | 0 |
| JKX | [src/game/jkx/ai/Waypoints.cpp](../../src/game/jkx/ai/Waypoints.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 9 | 9 | — | 4 |
| JKX | [src/game/jkx/ai/Waypoints.h](../../src/game/jkx/ai/Waypoints.h) | [npc](jkx-npc-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/entity/FixedBeam.cpp](../../src/game/jkx/entity/FixedBeam.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 5 | 3 | — | 0 |
| JKX | [src/game/jkx/entity/FixedBeam.h](../../src/game/jkx/entity/FixedBeam.h) | [world](jkx-world-source-inventory.md) | Declarations and data | 0 | 0 | — | 4 |
| JKX | [src/game/jkx/entity/FloorStation.cpp](../../src/game/jkx/entity/FloorStation.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 3 | 2 | — | 0 |
| JKX | [src/game/jkx/entity/FloorStation.h](../../src/game/jkx/entity/FloorStation.h) | [world](jkx-world-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/entity/HallTrail.cpp](../../src/game/jkx/entity/HallTrail.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 1 | 1 | — | 0 |
| JKX | [src/game/jkx/entity/HallTrail.h](../../src/game/jkx/entity/HallTrail.h) | [world](jkx-world-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/entity/HallTrailPulse.cpp](../../src/game/jkx/entity/HallTrailPulse.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 6 | 3 | — | 0 |
| JKX | [src/game/jkx/entity/HallTrailPulse.h](../../src/game/jkx/entity/HallTrailPulse.h) | [world](jkx-world-source-inventory.md) | Declarations and data | 0 | 0 | — | 6 |
| JKX | [src/game/jkx/entity/Maglock.cpp](../../src/game/jkx/entity/Maglock.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 7 | 2 | — | 0 |
| JKX | [src/game/jkx/entity/Maglock.h](../../src/game/jkx/entity/Maglock.h) | [world](jkx-world-source-inventory.md) | Declarations and data | 0 | 0 | — | 1 |
| JKX | [src/game/jkx/entity/MovingBeamTarget.cpp](../../src/game/jkx/entity/MovingBeamTarget.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 12 | 2 | — | 0 |
| JKX | [src/game/jkx/entity/MovingBeamTarget.h](../../src/game/jkx/entity/MovingBeamTarget.h) | [world](jkx-world-source-inventory.md) | Declarations and data | 0 | 0 | — | 6 |
| JKX | [src/game/jkx/entity/SeveredLimb.cpp](../../src/game/jkx/entity/SeveredLimb.cpp) | [combat](jkx-combat-source-inventory.md) | Crosswalk reference | 13 | 13 | — | 8 |
| JKX | [src/game/jkx/entity/SeveredLimb.h](../../src/game/jkx/entity/SeveredLimb.h) | [combat](jkx-combat-source-inventory.md) | Declarations and data | 0 | 0 | — | 12 |
| JKX | [src/game/jkx/entity/StationPolicy.h](../../src/game/jkx/entity/StationPolicy.h) | [world](jkx-world-source-inventory.md) | Unreviewed inline definitions | 3 | 0 | — | 0 |
| JKX | [src/game/jkx/entity/ToggleFloor.cpp](../../src/game/jkx/entity/ToggleFloor.cpp) | [systems](jkx-systems-source-inventory.md) | Crosswalk reference | 7 | 1 | — | 0 |
| JKX | [src/game/jkx/entity/ToggleFloor.h](../../src/game/jkx/entity/ToggleFloor.h) | [systems](jkx-systems-source-inventory.md) | Declarations and data | 0 | 0 | — | 1 |
| JKX | [src/game/jkx/gamesys/Crosshair.inl](../../src/game/jkx/gamesys/Crosshair.inl) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 4 | 2 | — | 0 |
| JKX | [src/game/jkx/gamesys/ForceBindings.h](../../src/game/jkx/gamesys/ForceBindings.h) | [force](jkx-force-source-inventory.md) | Crosswalk reference | 1 | 1 | — | 4 |
| JKX | [src/game/jkx/gamesys/ForceJump.inl](../../src/game/jkx/gamesys/ForceJump.inl) | [player](jkx-player-source-inventory.md) | Crosswalk reference | 8 | 8 | — | 0 |
| JKX | [src/game/jkx/gamesys/ForceThrowLoose.inl](../../src/game/jkx/gamesys/ForceThrowLoose.inl) | [force](jkx-force-source-inventory.md) | Crosswalk reference | 3 | 3 | — | 0 |
| JKX | [src/game/jkx/gamesys/Jump.h](../../src/game/jkx/gamesys/Jump.h) | [player](jkx-player-source-inventory.md) | Crosswalk reference | 1 | 1 | — | 0 |
| JKX | [src/game/jkx/gamesys/LightAmpGoggles.inl](../../src/game/jkx/gamesys/LightAmpGoggles.inl) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 4 | 2 | — | 0 |
| JKX | [src/game/jkx/gamesys/PlayerAnimation.inl](../../src/game/jkx/gamesys/PlayerAnimation.inl) | [player](jkx-player-source-inventory.md) | Crosswalk reference | 7 | 2 | — | 0 |
| JKX | [src/game/jkx/gamesys/PlayerForce.inl](../../src/game/jkx/gamesys/PlayerForce.inl) | [force](jkx-force-source-inventory.md) | Crosswalk reference | 16 | 16 | — | 0 |
| JKX | [src/game/jkx/gamesys/Roll.inl](../../src/game/jkx/gamesys/Roll.inl) | [player](jkx-player-source-inventory.md) | Crosswalk reference | 1 | 1 | — | 0 |
| JKX | [src/game/jkx/gamesys/ShieldContact.h](../../src/game/jkx/gamesys/ShieldContact.h) | [systems](jkx-systems-source-inventory.md) | Unreviewed inline definitions | 1 | 0 | — | 0 |
| JKX | [src/game/jkx/gamesys/ShieldImpact.inl](../../src/game/jkx/gamesys/ShieldImpact.inl) | [combat](jkx-combat-source-inventory.md) | Crosswalk reference | 3 | 2 | — | 0 |
| JKX | [src/game/jkx/hud/ClassicHud.cpp](../../src/game/jkx/hud/ClassicHud.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 7 | 3 | — | 0 |
| JKX | [src/game/jkx/hud/ClassicHud.h](../../src/game/jkx/hud/ClassicHud.h) | [presentation](jkx-presentation-source-inventory.md) | Declarations and data | 0 | 0 | — | 3 |
| JKX | [src/game/jkx/hud/ClassicHudJK2.cpp](../../src/game/jkx/hud/ClassicHudJK2.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 6 | 2 | — | 4 |
| JKX | [src/game/jkx/hud/ClassicHudJK3.cpp](../../src/game/jkx/hud/ClassicHudJK3.cpp) | [presentation](jkx-presentation-source-inventory.md) | Indexed only | 10 | 0 | — | 4 |
| JKX | [src/game/jkx/jk2mp/ArenaPickup.cpp](../../src/game/jkx/jk2mp/ArenaPickup.cpp) | [systems](jkx-systems-source-inventory.md) | Indexed only | 4 | 0 | — | 0 |
| JKX | [src/game/jkx/jk2mp/ArenaPickup.h](../../src/game/jkx/jk2mp/ArenaPickup.h) | [systems](jkx-systems-source-inventory.md) | Declarations and data | 0 | 0 | — | 3 |
| JKX | [src/game/jkx/jk2mp/BotRoute.cpp](../../src/game/jkx/jk2mp/BotRoute.cpp) | [bots](jkx-bots-source-inventory.md) | Crosswalk reference | 22 | 8 | — | 32 |
| JKX | [src/game/jkx/jk2mp/BotRoute.h](../../src/game/jkx/jk2mp/BotRoute.h) | [bots](jkx-bots-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/jk2mp/Charge.h](../../src/game/jkx/jk2mp/Charge.h) | [weapon](jkx-weapon-source-inventory.md) | Unreviewed inline definitions | 9 | 0 | — | 14 |
| JKX | [src/game/jkx/jk2mp/ForcePowers.h](../../src/game/jkx/jk2mp/ForcePowers.h) | [force](jkx-force-source-inventory.md) | Crosswalk reference | 24 | 2 | — | 0 |
| JKX | [src/game/jkx/jk2mp/Holdable.h](../../src/game/jkx/jk2mp/Holdable.h) | [systems](jkx-systems-source-inventory.md) | Unreviewed inline definitions | 3 | 0 | — | 0 |
| JKX | [src/game/jkx/jk2mp/Movement.h](../../src/game/jkx/jk2mp/Movement.h) | [player](jkx-player-source-inventory.md) | Crosswalk reference | 10 | 2 | — | 2 |
| JKX | [src/game/jkx/jk2mp/PortableShield.cpp](../../src/game/jkx/jk2mp/PortableShield.cpp) | [systems](jkx-systems-source-inventory.md) | Indexed only | 11 | 0 | — | 0 |
| JKX | [src/game/jkx/jk2mp/PortableShield.h](../../src/game/jkx/jk2mp/PortableShield.h) | [systems](jkx-systems-source-inventory.md) | Unreviewed inline definitions | 1 | 0 | — | 6 |
| JKX | [src/game/jkx/jk2mp/SaberAttack.h](../../src/game/jkx/jk2mp/SaberAttack.h) | [saber](jkx-saber-source-inventory.md) | Unreviewed inline definitions | 6 | 0 | — | 0 |
| JKX | [src/game/jkx/jk2mp/SaberContact.h](../../src/game/jkx/jk2mp/SaberContact.h) | [saber](jkx-saber-source-inventory.md) | Unreviewed inline definitions | 31 | 0 | — | 4 |
| JKX | [src/game/jkx/jk2mp/SaberStyle.h](../../src/game/jkx/jk2mp/SaberStyle.h) | [saber](jkx-saber-source-inventory.md) | Crosswalk reference | 3 | 1 | — | 2 |
| JKX | [src/game/jkx/jk2mp/SaberThrow.h](../../src/game/jkx/jk2mp/SaberThrow.h) | [saber](jkx-saber-source-inventory.md) | Unreviewed inline definitions | 6 | 0 | — | 5 |
| JKX | [src/game/jkx/jk2mp/Scope.h](../../src/game/jkx/jk2mp/Scope.h) | [systems](jkx-systems-source-inventory.md) | Crosswalk reference | 1 | 1 | — | 5 |
| JKX | [src/game/jkx/jk2mp/SeekerDrone.cpp](../../src/game/jkx/jk2mp/SeekerDrone.cpp) | [systems](jkx-systems-source-inventory.md) | Indexed only | 8 | 0 | — | 0 |
| JKX | [src/game/jkx/jk2mp/SeekerDrone.h](../../src/game/jkx/jk2mp/SeekerDrone.h) | [systems](jkx-systems-source-inventory.md) | Declarations and data | 0 | 0 | — | 4 |
| JKX | [src/game/jkx/jk2mp/ai/Bot.cpp](../../src/game/jkx/jk2mp/ai/Bot.cpp) | [bots](jkx-bots-source-inventory.md) | Crosswalk reference | 6 | 4 | — | 0 |
| JKX | [src/game/jkx/jk2mp/ai/Bot.h](../../src/game/jkx/jk2mp/ai/Bot.h) | [bots](jkx-bots-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/jk2mp/ai/BotCombat.cpp](../../src/game/jkx/jk2mp/ai/BotCombat.cpp) | [bots](jkx-bots-source-inventory.md) | Crosswalk reference | 2 | 2 | — | 0 |
| JKX | [src/game/jkx/jk2mp/ai/BotCombat.h](../../src/game/jkx/jk2mp/ai/BotCombat.h) | [bots](jkx-bots-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/jk2mp/ai/BotPersonality.cpp](../../src/game/jkx/jk2mp/ai/BotPersonality.cpp) | [bots](jkx-bots-source-inventory.md) | Crosswalk reference | 9 | 3 | — | 0 |
| JKX | [src/game/jkx/jk2mp/ai/BotPersonality.h](../../src/game/jkx/jk2mp/ai/BotPersonality.h) | [bots](jkx-bots-source-inventory.md) | Unreviewed inline definitions | 1 | 0 | — | 4 |
| JKX | [src/game/jkx/jk2mp/ai/BotTactics.h](../../src/game/jkx/jk2mp/ai/BotTactics.h) | [bots](jkx-bots-source-inventory.md) | Crosswalk reference | 20 | 4 | — | 0 |
| JKX | [src/game/jkx/jk2mp/hud/ClassicHud.cpp](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp) | [presentation](jkx-presentation-source-inventory.md) | Indexed only | 6 | 0 | — | 0 |
| JKX | [src/game/jkx/jk2mp/hud/ClassicHud.h](../../src/game/jkx/jk2mp/hud/ClassicHud.h) | [presentation](jkx-presentation-source-inventory.md) | Declarations and data | 0 | 0 | — | 7 |
| JKX | [src/game/jkx/jk2sp/camera/MouseCamera.cpp](../../src/game/jkx/jk2sp/camera/MouseCamera.cpp) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 8 | 8 | — | 0 |
| JKX | [src/game/jkx/jk2sp/camera/MouseCamera.h](../../src/game/jkx/jk2sp/camera/MouseCamera.h) | [mission](jkx-mission-source-inventory.md) | Unreviewed inline definitions | 1 | 0 | — | 4 |
| JKX | [src/game/jkx/jk2sp/camera/SecurityViewCamera.cpp](../../src/game/jkx/jk2sp/camera/SecurityViewCamera.cpp) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 11 | 11 | — | 0 |
| JKX | [src/game/jkx/jk2sp/camera/SecurityViewCamera.h](../../src/game/jkx/jk2sp/camera/SecurityViewCamera.h) | [mission](jkx-mission-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/jk2sp/script/CinematicMusic.cpp](../../src/game/jkx/jk2sp/script/CinematicMusic.cpp) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 1 | 1 | — | 0 |
| JKX | [src/game/jkx/jk2sp/script/CinematicMusic.h](../../src/game/jkx/jk2sp/script/CinematicMusic.h) | [mission](jkx-mission-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/jk2sp/script/Score.cpp](../../src/game/jkx/jk2sp/script/Score.cpp) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 16 | 16 | — | 0 |
| JKX | [src/game/jkx/jk2sp/script/Score.h](../../src/game/jkx/jk2sp/script/Score.h) | [mission](jkx-mission-source-inventory.md) | Declarations and data | 0 | 0 | — | 14 |
| JKX | [src/game/jkx/jk3sp/script/ForceRanks.h](../../src/game/jkx/jk3sp/script/ForceRanks.h) | [mission](jkx-mission-source-inventory.md) | Unreviewed inline definitions | 1 | 0 | — | 0 |
| JKX | [src/game/jkx/mp/Player.cpp](../../src/game/jkx/mp/Player.cpp) | [network](jkx-network-source-inventory.md) | Crosswalk reference | 74 | 10 | — | 0 |
| JKX | [src/game/jkx/mp/Player.h](../../src/game/jkx/mp/Player.h) | [network](jkx-network-source-inventory.md) | Unreviewed inline definitions | 18 | 0 | — | 108 |
| JKX | [src/game/jkx/mp/ai/Bot.cpp](../../src/game/jkx/mp/ai/Bot.cpp) | [bots](jkx-bots-source-inventory.md) | Indexed only | 3 | 0 | — | 0 |
| JKX | [src/game/jkx/mp/ai/Bot.h](../../src/game/jkx/mp/ai/Bot.h) | [bots](jkx-bots-source-inventory.md) | Declarations and data | 0 | 0 | — | 20 |
| JKX | [src/game/jkx/mp/hud/HudState.cpp](../../src/game/jkx/mp/hud/HudState.cpp) | [systems](jkx-systems-source-inventory.md) | Indexed only | 1 | 0 | — | 0 |
| JKX | [src/game/jkx/mp/hud/HudState.h](../../src/game/jkx/mp/hud/HudState.h) | [systems](jkx-systems-source-inventory.md) | Declarations and data | 0 | 0 | — | 11 |
| JKX | [src/game/jkx/sp/camera/PlayerViewControl.inl](../../src/game/jkx/sp/camera/PlayerViewControl.inl) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 7 | 5 | — | 0 |
| JKX | [src/game/jkx/sp/hud/Datapad.cpp](../../src/game/jkx/sp/hud/Datapad.cpp) | [systems](jkx-systems-source-inventory.md) | Crosswalk reference | 4 | 3 | — | 11 |
| JKX | [src/game/jkx/sp/hud/Datapad.h](../../src/game/jkx/sp/hud/Datapad.h) | [systems](jkx-systems-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/sp/hud/DatapadJK2.cpp](../../src/game/jkx/sp/hud/DatapadJK2.cpp) | [systems](jkx-systems-source-inventory.md) | Indexed only | 1 | 0 | — | 0 |
| JKX | [src/game/jkx/sp/hud/DatapadJK3.cpp](../../src/game/jkx/sp/hud/DatapadJK3.cpp) | [systems](jkx-systems-source-inventory.md) | Indexed only | 4 | 0 | — | 0 |
| JKX | [src/game/jkx/sp/script/AffectEvents.inl](../../src/game/jkx/sp/script/AffectEvents.inl) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 9 | 5 | — | 0 |
| JKX | [src/game/jkx/sp/script/CinematicSpawner.cpp](../../src/game/jkx/sp/script/CinematicSpawner.cpp) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 4 | 4 | — | 0 |
| JKX | [src/game/jkx/sp/script/CinematicSpawner.h](../../src/game/jkx/sp/script/CinematicSpawner.h) | [mission](jkx-mission-source-inventory.md) | Declarations and data | 0 | 0 | — | 1 |
| JKX | [src/game/jkx/sp/script/Objectives.inl](../../src/game/jkx/sp/script/Objectives.inl) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 2 | 2 | — | 0 |
| JKX | [src/game/jkx/sp/script/PlayerEvents.inl](../../src/game/jkx/sp/script/PlayerEvents.inl) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 1 | 1 | — | 0 |
| JKX | [src/game/jkx/sp/script/PropertyEvents.inl](../../src/game/jkx/sp/script/PropertyEvents.inl) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 8 | 2 | — | 0 |
| JKX | [src/game/jkx/sp/script/Relay.cpp](../../src/game/jkx/sp/script/Relay.cpp) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 5 | 5 | — | 0 |
| JKX | [src/game/jkx/sp/script/Relay.h](../../src/game/jkx/sp/script/Relay.h) | [mission](jkx-mission-source-inventory.md) | Declarations and data | 0 | 0 | — | 2 |
| JKX | [src/game/jkx/sp/script/ScriptRunner.cpp](../../src/game/jkx/sp/script/ScriptRunner.cpp) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 6 | 6 | — | 0 |
| JKX | [src/game/jkx/sp/script/ScriptRunner.h](../../src/game/jkx/sp/script/ScriptRunner.h) | [mission](jkx-mission-source-inventory.md) | Declarations and data | 0 | 0 | — | 4 |
| JKX | [src/game/jkx/sp/script/TargetEvents.inl](../../src/game/jkx/sp/script/TargetEvents.inl) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 3 | 1 | — | 0 |
| JKX | [src/game/jkx/sp/script/VariableEvents.inl](../../src/game/jkx/sp/script/VariableEvents.inl) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 5 | 3 | — | 0 |
| JKX | [src/game/jkx/vehicle/Emplaced.cpp](../../src/game/jkx/vehicle/Emplaced.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 9 | 2 | — | 0 |
| JKX | [src/game/jkx/vehicle/Emplaced.h](../../src/game/jkx/vehicle/Emplaced.h) | [world](jkx-world-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/vehicle/WeaponEmplaced.cpp](../../src/game/jkx/vehicle/WeaponEmplaced.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 4 | 2 | — | 0 |
| JKX | [src/game/jkx/vehicle/WeaponEmplaced.h](../../src/game/jkx/vehicle/WeaponEmplaced.h) | [weapon](jkx-weapon-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/weapon/ArsenalPickup.cpp](../../src/game/jkx/weapon/ArsenalPickup.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 3 | 3 | — | 0 |
| JKX | [src/game/jkx/weapon/ArsenalPickup.h](../../src/game/jkx/weapon/ArsenalPickup.h) | [weapon](jkx-weapon-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/weapon/ArsenalPickupPolicy.h](../../src/game/jkx/weapon/ArsenalPickupPolicy.h) | [weapon](jkx-weapon-source-inventory.md) | Unreviewed inline definitions | 3 | 0 | — | 4 |
| JKX | [src/game/jkx/weapon/Blaster.h](../../src/game/jkx/weapon/Blaster.h) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 6 | 2 | — | 0 |
| JKX | [src/game/jkx/weapon/BoltProjectile.cpp](../../src/game/jkx/weapon/BoltProjectile.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 14 | 13 | — | 0 |
| JKX | [src/game/jkx/weapon/BoltProjectile.h](../../src/game/jkx/weapon/BoltProjectile.h) | [weapon](jkx-weapon-source-inventory.md) | Declarations and data | 0 | 0 | — | 9 |
| JKX | [src/game/jkx/weapon/DeployedCharge.cpp](../../src/game/jkx/weapon/DeployedCharge.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 18 | 14 | — | 0 |
| JKX | [src/game/jkx/weapon/DeployedCharge.h](../../src/game/jkx/weapon/DeployedCharge.h) | [weapon](jkx-weapon-source-inventory.md) | Declarations and data | 0 | 0 | — | 4 |
| JKX | [src/game/jkx/weapon/ForceGrip.h](../../src/game/jkx/weapon/ForceGrip.h) | [force](jkx-force-source-inventory.md) | Crosswalk reference | 7 | 7 | — | 0 |
| JKX | [src/game/jkx/weapon/ForceLightning.h](../../src/game/jkx/weapon/ForceLightning.h) | [force](jkx-force-source-inventory.md) | Crosswalk reference | 4 | 4 | — | 0 |
| JKX | [src/game/jkx/weapon/ForcePresentation.h](../../src/game/jkx/weapon/ForcePresentation.h) | [force](jkx-force-source-inventory.md) | Crosswalk reference | 9 | 8 | — | 0 |
| JKX | [src/game/jkx/weapon/ForceSpeed.h](../../src/game/jkx/weapon/ForceSpeed.h) | [force](jkx-force-source-inventory.md) | Crosswalk reference | 3 | 3 | — | 0 |
| JKX | [src/game/jkx/weapon/HitLocation.h](../../src/game/jkx/weapon/HitLocation.h) | [systems](jkx-systems-source-inventory.md) | Crosswalk reference | 3 | 1 | — | 5 |
| JKX | [src/game/jkx/weapon/JK2CombatPolicy.h](../../src/game/jkx/weapon/JK2CombatPolicy.h) | [combat](jkx-combat-source-inventory.md) | Crosswalk reference | 15 | 4 | — | 2 |
| JKX | [src/game/jkx/weapon/LooseSaber.cpp](../../src/game/jkx/weapon/LooseSaber.cpp) | [saber](jkx-saber-source-inventory.md) | Crosswalk reference | 10 | 10 | — | 0 |
| JKX | [src/game/jkx/weapon/LooseSaber.h](../../src/game/jkx/weapon/LooseSaber.h) | [saber](jkx-saber-source-inventory.md) | Declarations and data | 0 | 0 | — | 1 |
| JKX | [src/game/jkx/weapon/PlayerSaber.inl](../../src/game/jkx/weapon/PlayerSaber.inl) | [saber](jkx-saber-source-inventory.md) | Crosswalk reference | 4 | 4 | — | 0 |
| JKX | [src/game/jkx/weapon/SaberBlade.h](../../src/game/jkx/weapon/SaberBlade.h) | [saber](jkx-saber-source-inventory.md) | Crosswalk reference | 29 | 29 | — | 0 |
| JKX | [src/game/jkx/weapon/SaberBodyTrace.h](../../src/game/jkx/weapon/SaberBodyTrace.h) | [saber](jkx-saber-source-inventory.md) | Crosswalk reference | 8 | 8 | — | 17 |
| JKX | [src/game/jkx/weapon/SaberClash.h](../../src/game/jkx/weapon/SaberClash.h) | [saber](jkx-saber-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/weapon/SaberLock.h](../../src/game/jkx/weapon/SaberLock.h) | [saber](jkx-saber-source-inventory.md) | Crosswalk reference | 10 | 10 | — | 2 |
| JKX | [src/game/jkx/weapon/SaberModelTrace.h](../../src/game/jkx/weapon/SaberModelTrace.h) | [saber](jkx-saber-source-inventory.md) | Crosswalk reference | 1 | 1 | — | 0 |
| JKX | [src/game/jkx/weapon/SaberMoveController.cpp](../../src/game/jkx/weapon/SaberMoveController.cpp) | [saber](jkx-saber-source-inventory.md) | Crosswalk reference | 98 | 83 | — | 72 |
| JKX | [src/game/jkx/weapon/SaberMoveController.h](../../src/game/jkx/weapon/SaberMoveController.h) | [saber](jkx-saber-source-inventory.md) | Crosswalk reference | 11 | 9 | — | 36 |
| JKX | [src/game/jkx/weapon/SaberMoveData.cpp](../../src/game/jkx/weapon/SaberMoveData.cpp) | [saber](jkx-saber-source-inventory.md) | Crosswalk reference | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/weapon/SaberMoveData.h](../../src/game/jkx/weapon/SaberMoveData.h) | [saber](jkx-saber-source-inventory.md) | Crosswalk reference | 21 | 20 | — | 10 |
| JKX | [src/game/jkx/weapon/SaberOffense.h](../../src/game/jkx/weapon/SaberOffense.h) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 20 | 20 | — | 2 |
| JKX | [src/game/jkx/weapon/SaberPresentation.cpp](../../src/game/jkx/weapon/SaberPresentation.cpp) | [saber](jkx-saber-source-inventory.md) | Crosswalk reference | 15 | 14 | — | 2 |
| JKX | [src/game/jkx/weapon/SaberPresentation.h](../../src/game/jkx/weapon/SaberPresentation.h) | [saber](jkx-saber-source-inventory.md) | Crosswalk reference | 4 | 4 | — | 18 |
| JKX | [src/game/jkx/weapon/SaberSweep.h](../../src/game/jkx/weapon/SaberSweep.h) | [saber](jkx-saber-source-inventory.md) | Crosswalk reference | 15 | 15 | — | 0 |
| JKX | [src/game/jkx/weapon/ThermalProjectile.cpp](../../src/game/jkx/weapon/ThermalProjectile.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 5 | 5 | — | 0 |
| JKX | [src/game/jkx/weapon/ThermalProjectile.h](../../src/game/jkx/weapon/ThermalProjectile.h) | [weapon](jkx-weapon-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/weapon/TripMine.cpp](../../src/game/jkx/weapon/TripMine.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 10 | 9 | — | 0 |
| JKX | [src/game/jkx/weapon/TripMine.h](../../src/game/jkx/weapon/TripMine.h) | [weapon](jkx-weapon-source-inventory.md) | Declarations and data | 0 | 0 | — | 5 |
| JKX | [src/game/jkx/weapon/Weapon.cpp](../../src/game/jkx/weapon/Weapon.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 12 | 9 | — | 0 |
| JKX | [src/game/jkx/weapon/Weapon.h](../../src/game/jkx/weapon/Weapon.h) | [weapon](jkx-weapon-source-inventory.md) | Unreviewed inline definitions | 6 | 0 | — | 6 |
| JKX | [src/game/jkx/weapon/WeaponBaton.cpp](../../src/game/jkx/weapon/WeaponBaton.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 7 | 7 | — | 0 |
| JKX | [src/game/jkx/weapon/WeaponBaton.h](../../src/game/jkx/weapon/WeaponBaton.h) | [weapon](jkx-weapon-source-inventory.md) | Declarations and data | 0 | 0 | — | 1 |
| JKX | [src/game/jkx/weapon/WeaponBowcaster.cpp](../../src/game/jkx/weapon/WeaponBowcaster.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 6 | 6 | — | 0 |
| JKX | [src/game/jkx/weapon/WeaponBowcaster.h](../../src/game/jkx/weapon/WeaponBowcaster.h) | [weapon](jkx-weapon-source-inventory.md) | Unreviewed inline definitions | 1 | 0 | — | 1 |
| JKX | [src/game/jkx/weapon/WeaponBryar.cpp](../../src/game/jkx/weapon/WeaponBryar.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 9 | 9 | — | 0 |
| JKX | [src/game/jkx/weapon/WeaponBryar.h](../../src/game/jkx/weapon/WeaponBryar.h) | [weapon](jkx-weapon-source-inventory.md) | Unreviewed inline definitions | 2 | 0 | — | 4 |
| JKX | [src/game/jkx/weapon/WeaponDEMP2.cpp](../../src/game/jkx/weapon/WeaponDEMP2.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 6 | 6 | — | 0 |
| JKX | [src/game/jkx/weapon/WeaponDEMP2.h](../../src/game/jkx/weapon/WeaponDEMP2.h) | [weapon](jkx-weapon-source-inventory.md) | Unreviewed inline definitions | 1 | 0 | — | 1 |
| JKX | [src/game/jkx/weapon/WeaponDetPack.cpp](../../src/game/jkx/weapon/WeaponDetPack.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 4 | 3 | — | 0 |
| JKX | [src/game/jkx/weapon/WeaponDetPack.h](../../src/game/jkx/weapon/WeaponDetPack.h) | [weapon](jkx-weapon-source-inventory.md) | Declarations and data | 0 | 0 | — | 1 |
| JKX | [src/game/jkx/weapon/WeaponDisruptor.cpp](../../src/game/jkx/weapon/WeaponDisruptor.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 6 | 6 | — | 0 |
| JKX | [src/game/jkx/weapon/WeaponDisruptor.h](../../src/game/jkx/weapon/WeaponDisruptor.h) | [weapon](jkx-weapon-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/weapon/WeaponE11.cpp](../../src/game/jkx/weapon/WeaponE11.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 3 | 3 | — | 0 |
| JKX | [src/game/jkx/weapon/WeaponE11.h](../../src/game/jkx/weapon/WeaponE11.h) | [weapon](jkx-weapon-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/weapon/WeaponFire.cpp](../../src/game/jkx/weapon/WeaponFire.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 26 | 23 | — | 6 |
| JKX | [src/game/jkx/weapon/WeaponFire.h](../../src/game/jkx/weapon/WeaponFire.h) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 0 | 0 | — | 7 |
| JKX | [src/game/jkx/weapon/WeaponFlechette.cpp](../../src/game/jkx/weapon/WeaponFlechette.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 2 | 2 | — | 0 |
| JKX | [src/game/jkx/weapon/WeaponFlechette.h](../../src/game/jkx/weapon/WeaponFlechette.h) | [weapon](jkx-weapon-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/weapon/WeaponPresentation.cpp](../../src/game/jkx/weapon/WeaponPresentation.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 10 | 9 | — | 0 |
| JKX | [src/game/jkx/weapon/WeaponPresentation.h](../../src/game/jkx/weapon/WeaponPresentation.h) | [presentation](jkx-presentation-source-inventory.md) | Unreviewed inline definitions | 3 | 0 | — | 7 |
| JKX | [src/game/jkx/weapon/WeaponRepeater.cpp](../../src/game/jkx/weapon/WeaponRepeater.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 2 | 2 | — | 0 |
| JKX | [src/game/jkx/weapon/WeaponRepeater.h](../../src/game/jkx/weapon/WeaponRepeater.h) | [weapon](jkx-weapon-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| JKX | [src/game/jkx/weapon/WeaponRocket.cpp](../../src/game/jkx/weapon/WeaponRocket.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 11 | 8 | — | 0 |
| JKX | [src/game/jkx/weapon/WeaponRocket.h](../../src/game/jkx/weapon/WeaponRocket.h) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 1 | 0 | — | 6 |
| JKX | [src/game/jkx/weapon/WeaponSaber.cpp](../../src/game/jkx/weapon/WeaponSaber.cpp) | [saber](jkx-saber-source-inventory.md) | Crosswalk reference | 89 | 76 | — | 2 |
| JKX | [src/game/jkx/weapon/WeaponSaber.h](../../src/game/jkx/weapon/WeaponSaber.h) | [saber](jkx-saber-source-inventory.md) | Crosswalk reference | 1 | 0 | — | 34 |
| JKX | [src/game/jkx/weapon/WeaponThermal.cpp](../../src/game/jkx/weapon/WeaponThermal.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 7 | 7 | — | 0 |
| JKX | [src/game/jkx/weapon/WeaponThermal.h](../../src/game/jkx/weapon/WeaponThermal.h) | [weapon](jkx-weapon-source-inventory.md) | Declarations and data | 0 | 0 | — | 2 |
| JKX | [src/game/jkx/weapon/WeaponTripMine.cpp](../../src/game/jkx/weapon/WeaponTripMine.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 2 | 2 | — | 0 |
| JKX | [src/game/jkx/weapon/WeaponTripMine.h](../../src/game/jkx/weapon/WeaponTripMine.h) | [weapon](jkx-weapon-source-inventory.md) | Declarations and data | 0 | 0 | — | 0 |
| Converter | [src/tools/q3converter/Q3Academy.cpp](../../src/tools/q3converter/Q3Academy.cpp) | [mission](jkx-mission-source-inventory.md) | Conversion input or binding | 23 | 8 | — | 6 |
| Converter | [src/tools/q3converter/Q3Academy.h](../../src/tools/q3converter/Q3Academy.h) | [mission](jkx-mission-source-inventory.md) | Conversion input or binding | 0 | 0 | — | 0 |
| Converter | [src/tools/q3converter/Q3Archive.cpp](../../src/tools/q3converter/Q3Archive.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 16 | 0 | — | 0 |
| Converter | [src/tools/q3converter/Q3Archive.h](../../src/tools/q3converter/Q3Archive.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 2 | 0 | — | 19 |
| Converter | [src/tools/q3converter/Q3Arena.cpp](../../src/tools/q3converter/Q3Arena.cpp) | [bots](jkx-bots-source-inventory.md) | Conversion input or binding | 4 | 0 | — | 0 |
| Converter | [src/tools/q3converter/Q3Arena.h](../../src/tools/q3converter/Q3Arena.h) | [bots](jkx-bots-source-inventory.md) | Conversion input or binding | 0 | 0 | — | 7 |
| Converter | [src/tools/q3converter/Q3ArsenalPickups.h](../../src/tools/q3converter/Q3ArsenalPickups.h) | [weapon](jkx-weapon-source-inventory.md) | Conversion input or binding | 2 | 0 | — | 4 |
| Converter | [src/tools/q3converter/Q3Assets.cpp](../../src/tools/q3converter/Q3Assets.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 11 | 0 | — | 0 |
| Converter | [src/tools/q3converter/Q3Assets.h](../../src/tools/q3converter/Q3Assets.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 2 | 0 | — | 7 |
| Converter | [src/tools/q3converter/Q3BespinGroups.cpp](../../src/tools/q3converter/Q3BespinGroups.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 10 | 0 | — | 3 |
| Converter | [src/tools/q3converter/Q3BespinGroups.h](../../src/tools/q3converter/Q3BespinGroups.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 0 | 0 | — | 0 |
| Converter | [src/tools/q3converter/Q3BespinRanking.cpp](../../src/tools/q3converter/Q3BespinRanking.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 9 | 0 | — | 7 |
| Converter | [src/tools/q3converter/Q3BespinRanking.h](../../src/tools/q3converter/Q3BespinRanking.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 0 | 0 | — | 2 |
| Converter | [src/tools/q3converter/Q3BespinReceivers.cpp](../../src/tools/q3converter/Q3BespinReceivers.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 6 | 0 | — | 0 |
| Converter | [src/tools/q3converter/Q3BespinReceivers.h](../../src/tools/q3converter/Q3BespinReceivers.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 0 | 0 | — | 3 |
| Converter | [src/tools/q3converter/Q3BespinShaping.cpp](../../src/tools/q3converter/Q3BespinShaping.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 6 | 0 | — | 2 |
| Converter | [src/tools/q3converter/Q3BespinShaping.h](../../src/tools/q3converter/Q3BespinShaping.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 0 | 0 | — | 4 |
| Converter | [src/tools/q3converter/Q3Bsp.cpp](../../src/tools/q3converter/Q3Bsp.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 38 | 0 | — | 2 |
| Converter | [src/tools/q3converter/Q3Bsp.h](../../src/tools/q3converter/Q3Bsp.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 0 | 0 | — | 64 |
| Converter | [src/tools/q3converter/Q3Convert.cpp](../../src/tools/q3converter/Q3Convert.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 346 | 24 | — | 265 |
| Converter | [src/tools/q3converter/Q3Convert.h](../../src/tools/q3converter/Q3Convert.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 0 | 0 | — | 0 |
| Converter | [src/tools/q3converter/Q3DoorSoundSets.cpp](../../src/tools/q3converter/Q3DoorSoundSets.cpp) | [world](jkx-world-source-inventory.md) | Conversion input or binding | 4 | 0 | — | 0 |
| Converter | [src/tools/q3converter/Q3DoorSoundSets.h](../../src/tools/q3converter/Q3DoorSoundSets.h) | [world](jkx-world-source-inventory.md) | Conversion input or binding | 0 | 0 | — | 5 |
| Converter | [src/tools/q3converter/Q3Entities.cpp](../../src/tools/q3converter/Q3Entities.cpp) | [world](jkx-world-source-inventory.md) | Conversion input or binding | 20 | 1 | — | 3 |
| Converter | [src/tools/q3converter/Q3Entities.h](../../src/tools/q3converter/Q3Entities.h) | [world](jkx-world-source-inventory.md) | Conversion input or binding | 0 | 0 | — | 29 |
| Converter | [src/tools/q3converter/Q3Geometry.cpp](../../src/tools/q3converter/Q3Geometry.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 16 | 0 | — | 3 |
| Converter | [src/tools/q3converter/Q3Geometry.h](../../src/tools/q3converter/Q3Geometry.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 0 | 0 | — | 46 |
| Converter | [src/tools/q3converter/Q3Icarus.cpp](../../src/tools/q3converter/Q3Icarus.cpp) | [mission](jkx-mission-source-inventory.md) | Conversion input or binding | 98 | 16 | — | 26 |
| Converter | [src/tools/q3converter/Q3Icarus.h](../../src/tools/q3converter/Q3Icarus.h) | [mission](jkx-mission-source-inventory.md) | Conversion input or binding | 1 | 0 | — | 20 |
| Converter | [src/tools/q3converter/Q3LightLayout.cpp](../../src/tools/q3converter/Q3LightLayout.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 22 | 0 | — | 7 |
| Converter | [src/tools/q3converter/Q3LightLayout.h](../../src/tools/q3converter/Q3LightLayout.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 0 | 0 | — | 17 |
| Converter | [src/tools/q3converter/Q3LightRefresh.cpp](../../src/tools/q3converter/Q3LightRefresh.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 12 | 0 | — | 3 |
| Converter | [src/tools/q3converter/Q3Lights.cpp](../../src/tools/q3converter/Q3Lights.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 53 | 0 | — | 9 |
| Converter | [src/tools/q3converter/Q3Lights.h](../../src/tools/q3converter/Q3Lights.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 0 | 0 | — | 145 |
| Converter | [src/tools/q3converter/Q3Lwo.cpp](../../src/tools/q3converter/Q3Lwo.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 24 | 0 | — | 11 |
| Converter | [src/tools/q3converter/Q3Lwo.h](../../src/tools/q3converter/Q3Lwo.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 0 | 0 | — | 22 |
| Converter | [src/tools/q3converter/Q3Map.cpp](../../src/tools/q3converter/Q3Map.cpp) | [world](jkx-world-source-inventory.md) | Conversion input or binding | 50 | 1 | — | 5 |
| Converter | [src/tools/q3converter/Q3Map.h](../../src/tools/q3converter/Q3Map.h) | [world](jkx-world-source-inventory.md) | Conversion input or binding | 0 | 0 | — | 328 |
| Converter | [src/tools/q3converter/Q3Material.cpp](../../src/tools/q3converter/Q3Material.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 31 | 0 | — | 5 |
| Converter | [src/tools/q3converter/Q3Material.h](../../src/tools/q3converter/Q3Material.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 0 | 0 | — | 119 |
| Converter | [src/tools/q3converter/Q3Md3.cpp](../../src/tools/q3converter/Q3Md3.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 11 | 0 | — | 2 |
| Converter | [src/tools/q3converter/Q3Md3.h](../../src/tools/q3converter/Q3Md3.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 0 | 0 | — | 2 |
| Converter | [src/tools/q3converter/Q3Proc.cpp](../../src/tools/q3converter/Q3Proc.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 4 | 0 | — | 0 |
| Converter | [src/tools/q3converter/Q3Proc.h](../../src/tools/q3converter/Q3Proc.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 3 | 0 | — | 23 |
| Converter | [src/tools/q3converter/Q3ProcLoad.cpp](../../src/tools/q3converter/Q3ProcLoad.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 10 | 0 | — | 3 |
| Converter | [src/tools/q3converter/Q3ProcVolume.cpp](../../src/tools/q3converter/Q3ProcVolume.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 22 | 0 | — | 13 |
| Converter | [src/tools/q3converter/Q3RavenText.cpp](../../src/tools/q3converter/Q3RavenText.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 9 | 0 | — | 0 |
| Converter | [src/tools/q3converter/Q3Roff.h](../../src/tools/q3converter/Q3Roff.h) | [mission](jkx-mission-source-inventory.md) | Conversion input or binding | 1 | 1 | — | 11 |
| Converter | [src/tools/q3converter/Q3Shader.cpp](../../src/tools/q3converter/Q3Shader.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 27 | 0 | — | 0 |
| Converter | [src/tools/q3converter/Q3Shader.h](../../src/tools/q3converter/Q3Shader.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 0 | 0 | — | 48 |
| Converter | [src/tools/q3converter/Q3ShaderLibrary.cpp](../../src/tools/q3converter/Q3ShaderLibrary.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 15 | 0 | — | 0 |
| Converter | [src/tools/q3converter/Q3ShaderLibrary.h](../../src/tools/q3converter/Q3ShaderLibrary.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 2 | 0 | — | 21 |
| Converter | [src/tools/q3converter/Q3Skeletal.cpp](../../src/tools/q3converter/Q3Skeletal.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 60 | 0 | — | 12 |
| Converter | [src/tools/q3converter/Q3Skeletal.h](../../src/tools/q3converter/Q3Skeletal.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 0 | 0 | — | 49 |
| Converter | [src/tools/q3converter/Q3SourceGrid.cpp](../../src/tools/q3converter/Q3SourceGrid.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 4 | 0 | — | 2 |
| Converter | [src/tools/q3converter/Q3SourceGrid.h](../../src/tools/q3converter/Q3SourceGrid.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 1 | 0 | — | 18 |
| Converter | [src/tools/q3converter/Q3SourceGridWrite.cpp](../../src/tools/q3converter/Q3SourceGridWrite.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 6 | 0 | — | 0 |
| Converter | [src/tools/q3converter/Q3SourceGridWrite.h](../../src/tools/q3converter/Q3SourceGridWrite.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 0 | 0 | — | 6 |
| Converter | [src/tools/q3converter/Q3Surface.h](../../src/tools/q3converter/Q3Surface.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 7 | 0 | — | 2 |
| Converter | [src/tools/q3converter/Q3TriangleTrace.cpp](../../src/tools/q3converter/Q3TriangleTrace.cpp) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 9 | 0 | — | 0 |
| Converter | [src/tools/q3converter/Q3TriangleTrace.h](../../src/tools/q3converter/Q3TriangleTrace.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 1 | 0 | — | 16 |
| Converter | [src/tools/q3converter/Q3Waypoints.h](../../src/tools/q3converter/Q3Waypoints.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 1 | 0 | — | 0 |
| Converter | [src/tools/q3converter/RavenFlags.h](../../src/tools/q3converter/RavenFlags.h) | [systems](jkx-systems-source-inventory.md) | Conversion input or binding | 0 | 0 | — | 0 |
| SDK delta | [src/game/AF.cpp](../../src/game/AF.cpp) | [systems](jkx-systems-source-inventory.md) | Crosswalk reference | 31 | 3 | 5 | 0 |
| SDK delta | [src/game/AF.h](../../src/game/AF.h) | [systems](jkx-systems-source-inventory.md) | Unreviewed inline definitions | 7 | 0 | 2 | 23 |
| SDK delta | [src/game/Actor.cpp](../../src/game/Actor.cpp) | [systems](jkx-systems-source-inventory.md) | Crosswalk reference | 168 | 8 | 18 | 3 |
| SDK delta | [src/game/Actor.h](../../src/game/Actor.h) | [systems](jkx-systems-source-inventory.md) | Unreviewed inline definitions | 13 | 0 | 2 | 77 |
| SDK delta | [src/game/Camera.cpp](../../src/game/Camera.cpp) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 80 | 12 | 16 | 0 |
| SDK delta | [src/game/Camera.h](../../src/game/Camera.h) | [mission](jkx-mission-source-inventory.md) | Unreviewed inline definitions | 11 | 0 | 0 | 18 |
| SDK delta | [src/game/ClassicLights.cpp](../../src/game/ClassicLights.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 21 | 1 | 1 | 18 |
| SDK delta | [src/game/Effect.cpp](../../src/game/Effect.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 25 | 2 | 4 | 0 |
| SDK delta | [src/game/Effect.h](../../src/game/Effect.h) | [presentation](jkx-presentation-source-inventory.md) | Unreviewed inline definitions | 1 | 0 | 0 | 6 |
| SDK delta | [src/game/Entity.cpp](../../src/game/Entity.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 327 | 6 | 11 | 0 |
| SDK delta | [src/game/Entity.h](../../src/game/Entity.h) | [world](jkx-world-source-inventory.md) | Unreviewed inline definitions | 29 | 0 | 0 | 80 |
| SDK delta | [src/game/Game.h](../../src/game/Game.h) | [systems](jkx-systems-source-inventory.md) | Unreviewed inline definitions | 6 | 0 | 0 | 44 |
| SDK delta | [src/game/Game_local.cpp](../../src/game/Game_local.cpp) | [systems](jkx-systems-source-inventory.md) | Crosswalk reference | 322 | 12 | 20 | 69 |
| SDK delta | [src/game/Game_local.h](../../src/game/Game_local.h) | [systems](jkx-systems-source-inventory.md) | Crosswalk reference | 90 | 1 | 2 | 321 |
| SDK delta | [src/game/Game_network.cpp](../../src/game/Game_network.cpp) | [systems](jkx-systems-source-inventory.md) | Crosswalk reference | 139 | 1 | 2 | 0 |
| SDK delta | [src/game/IK.cpp](../../src/game/IK.cpp) | [player](jkx-player-source-inventory.md) | Crosswalk reference | 28 | 5 | 3 | 0 |
| SDK delta | [src/game/Item.cpp](../../src/game/Item.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 100 | 8 | 4 | 4 |
| SDK delta | [src/game/Item.h](../../src/game/Item.h) | [world](jkx-world-source-inventory.md) | Unreviewed inline definitions | 5 | 0 | 1 | 42 |
| SDK delta | [src/game/Light.cpp](../../src/game/Light.cpp) | [systems](jkx-systems-source-inventory.md) | Crosswalk reference | 64 | 2 | 1 | 0 |
| SDK delta | [src/game/Light.h](../../src/game/Light.h) | [systems](jkx-systems-source-inventory.md) | Unreviewed inline definitions | 4 | 0 | 0 | 20 |
| SDK delta | [src/game/LightGridBakeFilter.h](../../src/game/LightGridBakeFilter.h) | [systems](jkx-systems-source-inventory.md) | Unreviewed inline definitions | 2 | 0 | 2 | 0 |
| SDK delta | [src/game/Misc.cpp](../../src/game/Misc.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 215 | 25 | 10 | 0 |
| SDK delta | [src/game/Misc.h](../../src/game/Misc.h) | [world](jkx-world-source-inventory.md) | Unreviewed inline definitions | 6 | 0 | 0 | 83 |
| SDK delta | [src/game/Mover.cpp](../../src/game/Mover.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 261 | 18 | 22 | 0 |
| SDK delta | [src/game/Mover.h](../../src/game/Mover.h) | [world](jkx-world-source-inventory.md) | Unreviewed inline definitions | 11 | 0 | 0 | 110 |
| SDK delta | [src/game/MultiplayerGame.cpp](../../src/game/MultiplayerGame.cpp) | [modes](jkx-modes-source-inventory.md) | Crosswalk reference | 662 | 2 | 2 | 30 |
| SDK delta | [src/game/Player.cpp](../../src/game/Player.cpp) | [player](jkx-player-source-inventory.md) | Crosswalk reference | 485 | 38 | 92 | 19 |
| SDK delta | [src/game/Player.h](../../src/game/Player.h) | [player](jkx-player-source-inventory.md) | Unreviewed inline definitions | 60 | 0 | 1 | 460 |
| SDK delta | [src/game/PlayerView.cpp](../../src/game/PlayerView.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 37 | 2 | 8 | 0 |
| SDK delta | [src/game/PlayerView.h](../../src/game/PlayerView.h) | [presentation](jkx-presentation-source-inventory.md) | Unreviewed inline definitions | 3 | 0 | 0 | 78 |
| SDK delta | [src/game/Projectile.cpp](../../src/game/Projectile.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 75 | 7 | 8 | 0 |
| SDK delta | [src/game/Projectile.h](../../src/game/Projectile.h) | [weapon](jkx-weapon-source-inventory.md) | Unreviewed inline definitions | 8 | 0 | 1 | 83 |
| SDK delta | [src/game/Sound.cpp](../../src/game/Sound.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 17 | 2 | 2 | 0 |
| SDK delta | [src/game/Sound.h](../../src/game/Sound.h) | [presentation](jkx-presentation-source-inventory.md) | Declarations and data | 0 | 0 | 0 | 8 |
| SDK delta | [src/game/Target.cpp](../../src/game/Target.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 74 | 7 | 5 | 0 |
| SDK delta | [src/game/Target.h](../../src/game/Target.h) | [world](jkx-world-source-inventory.md) | Declarations and data | 0 | 0 | 0 | 24 |
| SDK delta | [src/game/Trigger.cpp](../../src/game/Trigger.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 71 | 9 | 8 | 0 |
| SDK delta | [src/game/Trigger.h](../../src/game/Trigger.h) | [world](jkx-world-source-inventory.md) | Declarations and data | 0 | 0 | 0 | 40 |
| SDK delta | [src/game/Weapon.cpp](../../src/game/Weapon.cpp) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 166 | 3 | 24 | 0 |
| SDK delta | [src/game/Weapon.h](../../src/game/Weapon.h) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 21 | 1 | 3 | 146 |
| SDK delta | [src/game/WorldSpawn.cpp](../../src/game/WorldSpawn.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 6 | 2 | 3 | 0 |
| SDK delta | [src/game/WorldSpawn.h](../../src/game/WorldSpawn.h) | [world](jkx-world-source-inventory.md) | Declarations and data | 0 | 0 | 0 | 0 |
| SDK delta | [src/game/ai/AAS_local.h](../../src/game/ai/AAS_local.h) | [npc](jkx-npc-source-inventory.md) | Unreviewed inline definitions | 3 | 0 | 0 | 44 |
| SDK delta | [src/game/ai/AAS_routing.cpp](../../src/game/ai/AAS_routing.cpp) | [npc](jkx-npc-source-inventory.md) | Indexed only | 37 | 0 | 3 | 0 |
| SDK delta | [src/game/ai/AAS_tactical.cpp](../../src/game/ai/AAS_tactical.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 59 | 5 | 5 | 42 |
| SDK delta | [src/game/ai/AI.cpp](../../src/game/ai/AI.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 143 | 10 | 35 | 0 |
| SDK delta | [src/game/ai/AI.h](../../src/game/ai/AI.h) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 66 | 2 | 18 | 301 |
| SDK delta | [src/game/ai/AI_Actions.cpp](../../src/game/ai/AI_Actions.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 26 | 4 | 3 | 2 |
| SDK delta | [src/game/ai/AI_Debug.cpp](../../src/game/ai/AI_Debug.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 3 | 1 | 1 | 0 |
| SDK delta | [src/game/ai/AI_Manager.cpp](../../src/game/ai/AI_Manager.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 29 | 3 | 7 | 0 |
| SDK delta | [src/game/ai/AI_Manager.h](../../src/game/ai/AI_Manager.h) | [npc](jkx-npc-source-inventory.md) | Unreviewed inline definitions | 5 | 0 | 0 | 21 |
| SDK delta | [src/game/ai/AI_Move.cpp](../../src/game/ai/AI_Move.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 117 | 6 | 17 | 51 |
| SDK delta | [src/game/ai/AI_States.cpp](../../src/game/ai/AI_States.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 59 | 2 | 17 | 0 |
| SDK delta | [src/game/ai/AI_events.cpp](../../src/game/ai/AI_events.cpp) | [npc](jkx-npc-source-inventory.md) | Inherited dispatch, include only | 87 | 1 | 0 | 0 |
| SDK delta | [src/game/ai/AI_pathing.cpp](../../src/game/ai/AI_pathing.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 28 | 2 | 2 | 22 |
| SDK delta | [src/game/anim/Anim.cpp](../../src/game/anim/Anim.cpp) | [player](jkx-player-source-inventory.md) | Crosswalk reference | 61 | 2 | 1 | 24 |
| SDK delta | [src/game/anim/Anim.h](../../src/game/anim/Anim.h) | [player](jkx-player-source-inventory.md) | Unreviewed inline definitions | 17 | 0 | 5 | 137 |
| SDK delta | [src/game/anim/Anim_Blend.cpp](../../src/game/anim/Anim_Blend.cpp) | [player](jkx-player-source-inventory.md) | Crosswalk reference | 205 | 8 | 14 | 9 |
| SDK delta | [src/game/bots/Bot.cpp](../../src/game/bots/Bot.cpp) | [bots](jkx-bots-source-inventory.md) | Crosswalk reference | 202 | 3 | 9 | 30 |
| SDK delta | [src/game/client/ClientEffect.cpp](../../src/game/client/ClientEffect.cpp) | [presentation](jkx-presentation-source-inventory.md) | Crosswalk reference | 25 | 4 | 1 | 0 |
| SDK delta | [src/game/client/ClientEffect.h](../../src/game/client/ClientEffect.h) | [presentation](jkx-presentation-source-inventory.md) | Unreviewed inline definitions | 9 | 0 | 2 | 10 |
| SDK delta | [src/game/client/ClientMoveable.h](../../src/game/client/ClientMoveable.h) | [systems](jkx-systems-source-inventory.md) | Unreviewed inline definitions | 2 | 0 | 1 | 17 |
| SDK delta | [src/game/gamesys/CinematicDepthOfField.inl](../../src/game/gamesys/CinematicDepthOfField.inl) | [mission](jkx-mission-source-inventory.md) | Indexed only | 16 | 0 | 2 | 16 |
| SDK delta | [src/game/gamesys/CinematicDepthOfFieldCore.h](../../src/game/gamesys/CinematicDepthOfFieldCore.h) | [mission](jkx-mission-source-inventory.md) | Unreviewed inline definitions | 13 | 0 | 2 | 85 |
| SDK delta | [src/game/gamesys/Event.h](../../src/game/gamesys/Event.h) | [systems](jkx-systems-source-inventory.md) | Unreviewed inline definitions | 9 | 0 | 0 | 19 |
| SDK delta | [src/game/gamesys/HudPrimitives.h](../../src/game/gamesys/HudPrimitives.h) | [systems](jkx-systems-source-inventory.md) | Unreviewed inline definitions | 6 | 0 | 1 | 1 |
| SDK delta | [src/game/gamesys/SysCmds.cpp](../../src/game/gamesys/SysCmds.cpp) | [systems](jkx-systems-source-inventory.md) | Crosswalk reference | 186 | 11 | 19 | 7 |
| SDK delta | [src/game/gamesys/SysCvar.cpp](../../src/game/gamesys/SysCvar.cpp) | [systems](jkx-systems-source-inventory.md) | Indexed only | 13 | 0 | 0 | 1 |
| SDK delta | [src/game/gamesys/WeaponWheel.inl](../../src/game/gamesys/WeaponWheel.inl) | [weapon](jkx-weapon-source-inventory.md) | Crosswalk reference | 31 | 1 | 3 | 0 |
| SDK delta | [src/game/physics/Clip.cpp](../../src/game/physics/Clip.cpp) | [systems](jkx-systems-source-inventory.md) | Crosswalk reference | 80 | 2 | 1 | 31 |
| SDK delta | [src/game/physics/Physics_AF.h](../../src/game/physics/Physics_AF.h) | [systems](jkx-systems-source-inventory.md) | Unreviewed inline definitions | 48 | 0 | 2 | 221 |
| SDK delta | [src/game/physics/Physics_Monster.cpp](../../src/game/physics/Physics_Monster.cpp) | [npc](jkx-npc-source-inventory.md) | Crosswalk reference | 41 | 2 | 1 | 0 |
| SDK delta | [src/game/physics/Physics_Player.cpp](../../src/game/physics/Physics_Player.cpp) | [player](jkx-player-source-inventory.md) | Crosswalk reference | 79 | 3 | 4 | 0 |
| SDK delta | [src/game/physics/Physics_Player.h](../../src/game/physics/Physics_Player.h) | [player](jkx-player-source-inventory.md) | Unreviewed inline definitions | 8 | 0 | 1 | 36 |
| SDK delta | [src/game/script/Script_Program.cpp](../../src/game/script/Script_Program.cpp) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 124 | 9 | 1 | 6 |
| SDK delta | [src/game/script/Script_Thread.cpp](../../src/game/script/Script_Thread.cpp) | [mission](jkx-mission-source-inventory.md) | Crosswalk reference | 182 | 17 | 30 | 0 |
| SDK delta | [src/game/script/Script_Thread.h](../../src/game/script/Script_Thread.h) | [mission](jkx-mission-source-inventory.md) | Unreviewed inline definitions | 16 | 0 | 3 | 20 |
| SDK delta | [src/game/vehicle/Vehicle.h](../../src/game/vehicle/Vehicle.h) | [world](jkx-world-source-inventory.md) | Unreviewed inline definitions | 37 | 0 | 0 | 97 |
| SDK delta | [src/game/vehicle/VehicleController.cpp](../../src/game/vehicle/VehicleController.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 23 | 2 | 1 | 0 |
| SDK delta | [src/game/vehicle/VehicleStatic.cpp](../../src/game/vehicle/VehicleStatic.cpp) | [world](jkx-world-source-inventory.md) | Crosswalk reference | 10 | 2 | 1 | 0 |
| SDK delta | [src/game/vehicle/VehicleStatic.h](../../src/game/vehicle/VehicleStatic.h) | [world](jkx-world-source-inventory.md) | Declarations and data | 0 | 0 | 0 | 0 |

## Dedicated functions without a direct citation

These links identify the exact coverage boundary even in files with a crosswalk. A function may be covered indirectly through a caller or a broader finding. The links here are excluded from the citation totals.

- `GameTitle.h` [`ParseGameTitle`](../../src/game/jkx/GameTitle.h#L5), [`GameTitleName`](../../src/game/jkx/GameTitle.h#L15)
- `GameVariant.h` [`GameVariant`](../../src/game/jkx/GameVariant.h#L18), [`CampaignTitle`](../../src/game/jkx/GameVariant.h#L29), [`EffectiveTitle`](../../src/game/jkx/GameVariant.h#L33)
- `OutcastRandom.h` [`RandomInteger`](../../src/game/jkx/OutcastRandom.h#L7), [`RandomFloat`](../../src/game/jkx/OutcastRandom.h#L16)
- `ai/ActorShock.h` [`PresentActorShock`](../../src/game/jkx/ai/ActorShock.h#L6), [`PresentActorShock`](../../src/game/jkx/ai/ActorShock.h#L30)
- `ai/AlertEvents.cpp` [`HasOwner`](../../src/game/jkx/ai/AlertEvents.cpp#L93), [`DistanceSquared`](../../src/game/jkx/ai/AlertEvents.cpp#L99), [`ClearLOS`](../../src/game/jkx/ai/AlertEvents.cpp#L110)
- `ai/AlertSenses.h` [`BestAlertEvent`](../../src/game/jkx/ai/AlertSenses.h#L21)
- `ai/CeilingTurret.cpp` [`jkxCeilingTurret::Restore`](../../src/game/jkx/ai/CeilingTurret.cpp#L90)
- `ai/CeilingTurret.h` [`ProtectedTeam`](../../src/game/jkx/ai/CeilingTurret.h#L12)
- `ai/GalakShield.h` [`NeedsClearance`](../../src/game/jkx/ai/GalakShield.h#L24), [`BreakGenerator`](../../src/game/jkx/ai/GalakShield.h#L38), [`Raise`](../../src/game/jkx/ai/GalakShield.h#L46)
- `ai/Gonk.cpp` [`jkxGonk::OnDeath`](../../src/game/jkx/ai/Gonk.cpp#L30)
- `ai/ImperialProbe.cpp` [`jkxImperialProbe::CheckActions`](../../src/game/jkx/ai/ImperialProbe.cpp#L29), [`jkxImperialProbe::Chatter`](../../src/game/jkx/ai/ImperialProbe.cpp#L169), [`jkxImperialProbe::OnDeath`](../../src/game/jkx/ai/ImperialProbe.cpp#L338)
- `ai/Interrogator.cpp` [`jkxInterrogator::OnEnemyChange`](../../src/game/jkx/ai/Interrogator.cpp#L37), [`jkxInterrogator::OnDeath`](../../src/game/jkx/ai/Interrogator.cpp#L113)
- `ai/Jedi.cpp` [`jkxJedi::FaceChaseGoal`](../../src/game/jkx/ai/Jedi.cpp#L4675), [`jkxJedi::ReadBlade`](../../src/game/jkx/ai/Jedi.cpp#L5104)
- `ai/NPC.cpp` [`AlertVoice`](../../src/game/jkx/ai/NPC.cpp#L27), [`jkxNPC::Present`](../../src/game/jkx/ai/NPC.cpp#L588)
- `ai/PortableSentry.cpp` [`jkxPortableSentry::~jkxPortableSentry`](../../src/game/jkx/ai/PortableSentry.cpp#L9), [`jkxPortableSentry::CheckPlacement`](../../src/game/jkx/ai/PortableSentry.cpp#L18), [`jkxPortableSentry::PlaceMP`](../../src/game/jkx/ai/PortableSentry.cpp#L33), [`jkxPortableSentry::ApplyAim`](../../src/game/jkx/ai/PortableSentry.cpp#L199), [`jkxPortableSentry::RemoveMP`](../../src/game/jkx/ai/PortableSentry.cpp#L262), [`jkxPortableSentry::ClientStale`](../../src/game/jkx/ai/PortableSentry.cpp#L282), [`jkxPortableSentry::Killed`](../../src/game/jkx/ai/PortableSentry.cpp#L291), [`jkxPortableSentry::ThinkMP`](../../src/game/jkx/ai/PortableSentry.cpp#L304), [`jkxPortableSentry::WriteToSnapshot`](../../src/game/jkx/ai/PortableSentry.cpp#L371), [`jkxPortableSentry::ReadFromSnapshot`](../../src/game/jkx/ai/PortableSentry.cpp#L379)
- `ai/PortableSentry.h` [`Ammo`](../../src/game/jkx/ai/PortableSentry.h#L21), [`Owner`](../../src/game/jkx/ai/PortableSentry.h#L25)
- `ai/Sentry.cpp` [`jkxSentry::OnDeath`](../../src/game/jkx/ai/Sentry.cpp#L165)
- `ai/Sentry.h` [`CheckActions`](../../src/game/jkx/ai/Sentry.h#L17)
- `entity/FixedBeam.cpp` [`jkxFixedBeam::Spawn`](../../src/game/jkx/entity/FixedBeam.cpp#L11), [`jkxFixedBeam::Restore`](../../src/game/jkx/entity/FixedBeam.cpp#L32)
- `entity/FloorStation.cpp` [`jkxFloorStation::Spawn`](../../src/game/jkx/entity/FloorStation.cpp#L14)
- `entity/HallTrailPulse.cpp` [`jkxHallTrailPulse::Start`](../../src/game/jkx/entity/HallTrailPulse.cpp#L14), [`jkxHallTrailPulse::BelongsTo`](../../src/game/jkx/entity/HallTrailPulse.cpp#L24), [`jkxHallTrailPulse::Restore`](../../src/game/jkx/entity/HallTrailPulse.cpp#L37)
- `entity/Maglock.cpp` [`jkxMaglock::Spawn`](../../src/game/jkx/entity/Maglock.cpp#L10), [`jkxMaglock::Restore`](../../src/game/jkx/entity/Maglock.cpp#L20), [`DoorReceiver`](../../src/game/jkx/entity/Maglock.cpp#L24), [`jkxMaglock::Event_Link`](../../src/game/jkx/entity/Maglock.cpp#L40), [`jkxMaglock::Killed`](../../src/game/jkx/entity/Maglock.cpp#L79)
- `entity/MovingBeamTarget.cpp` [`jkxMovingBeamTarget::Spawn`](../../src/game/jkx/entity/MovingBeamTarget.cpp#L10), [`jkxMovingBeamTarget::Restore`](../../src/game/jkx/entity/MovingBeamTarget.cpp#L32), [`jkxMovingBeamTarget::FollowingCorner`](../../src/game/jkx/entity/MovingBeamTarget.cpp#L40), [`jkxMovingBeamTarget::CornerOrigin`](../../src/game/jkx/entity/MovingBeamTarget.cpp#L48), [`jkxMovingBeamTarget::CornerDuration`](../../src/game/jkx/entity/MovingBeamTarget.cpp#L52), [`jkxMovingBeamTarget::ValidatePath`](../../src/game/jkx/entity/MovingBeamTarget.cpp#L61), [`jkxMovingBeamTarget::BeamOrigin`](../../src/game/jkx/entity/MovingBeamTarget.cpp#L84), [`jkxMovingBeamTarget::Event_Start`](../../src/game/jkx/entity/MovingBeamTarget.cpp#L126), [`jkxMovingBeamTarget::Event_Activate`](../../src/game/jkx/entity/MovingBeamTarget.cpp#L130), [`jkxMovingBeamTarget::Think`](../../src/game/jkx/entity/MovingBeamTarget.cpp#L135)
- `entity/StationPolicy.h` [`StationReady`](../../src/game/jkx/entity/StationPolicy.h#L5), [`StationDeadline`](../../src/game/jkx/entity/StationPolicy.h#L9), [`StationPacket`](../../src/game/jkx/entity/StationPolicy.h#L14)
- `entity/ToggleFloor.cpp` [`jkxToggleFloor::~jkxToggleFloor`](../../src/game/jkx/entity/ToggleFloor.cpp#L7), [`jkxToggleFloor::SetBlocked`](../../src/game/jkx/entity/ToggleFloor.cpp#L11), [`jkxToggleFloor::Spawn`](../../src/game/jkx/entity/ToggleFloor.cpp#L20), [`jkxToggleFloor::Restore`](../../src/game/jkx/entity/ToggleFloor.cpp#L28), [`jkxToggleFloor::Hide`](../../src/game/jkx/entity/ToggleFloor.cpp#L33), [`jkxToggleFloor::Show`](../../src/game/jkx/entity/ToggleFloor.cpp#L38)
- `gamesys/Crosshair.inl` [`ReticleDef`](../../src/game/jkx/gamesys/Crosshair.inl#L8), [`ReticleMaterial`](../../src/game/jkx/gamesys/Crosshair.inl#L33)
- `gamesys/LightAmpGoggles.inl` [`idPlayerView::FreeGogglesLight`](../../src/game/jkx/gamesys/LightAmpGoggles.inl#L24), [`idPlayerView::DrawGoggles`](../../src/game/jkx/gamesys/LightAmpGoggles.inl#L74)
- `gamesys/PlayerAnimation.inl` [`JK2MoveDirection`](../../src/game/jkx/gamesys/PlayerAnimation.inl#L19), [`JK2MoveDirectionIndex`](../../src/game/jkx/gamesys/PlayerAnimation.inl#L26), [`idPlayer::StartUsePose`](../../src/game/jkx/gamesys/PlayerAnimation.inl#L72), [`idPlayer::UpdateUsePose`](../../src/game/jkx/gamesys/PlayerAnimation.inl#L84), [`idPlayer::UpdateForcePose`](../../src/game/jkx/gamesys/PlayerAnimation.inl#L115)
- `gamesys/ShieldContact.h` [`ShieldContactPoint`](../../src/game/jkx/gamesys/ShieldContact.h#L4)
- `gamesys/ShieldImpact.inl` [`idPlayerView::FreeShieldShell`](../../src/game/jkx/gamesys/ShieldImpact.inl#L30)
- `hud/ClassicHud.cpp` [`jkxClassicHud::MissionInfoFlashTime`](../../src/game/jkx/hud/ClassicHud.cpp#L10), [`jkxClassicHud::ClassicHudActive`](../../src/game/jkx/hud/ClassicHud.cpp#L45), [`jkxClassicHud::MultiplayerActive`](../../src/game/jkx/hud/ClassicHud.cpp#L51), [`jkxClassicHud::DrawClassicHealthMeter`](../../src/game/jkx/hud/ClassicHud.cpp#L81)
- `hud/ClassicHudJK2.cpp` [`ClassicSelection`](../../src/game/jkx/hud/ClassicHudJK2.cpp#L51), [`DrawClassicSelector`](../../src/game/jkx/hud/ClassicHudJK2.cpp#L135), [`jkxClassicHud::DrawClassicEmplaced`](../../src/game/jkx/hud/ClassicHudJK2.cpp#L178), [`jkxClassicHud::DrawHUDJK2`](../../src/game/jkx/hud/ClassicHudJK2.cpp#L187)
- `hud/ClassicHudJK3.cpp` [`DrawElement`](../../src/game/jkx/hud/ClassicHudJK3.cpp#L9), [`DrawAmount`](../../src/game/jkx/hud/ClassicHudJK3.cpp#L14), [`DrawTics`](../../src/game/jkx/hud/ClassicHudJK3.cpp#L27), [`DrawAmmo`](../../src/game/jkx/hud/ClassicHudJK3.cpp#L45), [`jkxClassicHud::WeaponAmmo`](../../src/game/jkx/hud/ClassicHudJK3.cpp#L83), [`jkxClassicHud::WeaponIconJK3`](../../src/game/jkx/hud/ClassicHudJK3.cpp#L94), [`HasItem`](../../src/game/jkx/hud/ClassicHudJK3.cpp#L121), [`jkxClassicHud::InventoryCommand`](../../src/game/jkx/hud/ClassicHudJK3.cpp#L125), [`DrawSelection`](../../src/game/jkx/hud/ClassicHudJK3.cpp#L152), [`jkxClassicHud::DrawHUDJK3`](../../src/game/jkx/hud/ClassicHudJK3.cpp#L235)
- `jk2mp/ArenaPickup.cpp` [`jkxArenaPickup::Spawn`](../../src/game/jkx/jk2mp/ArenaPickup.cpp#L8), [`jkxArenaPickup::GiveToPlayer`](../../src/game/jkx/jk2mp/ArenaPickup.cpp#L29), [`jkxArenaPickup::GetPhysicsToVisualTransform`](../../src/game/jkx/jk2mp/ArenaPickup.cpp#L36), [`jkxArenaPickup::ClientPredictionThink`](../../src/game/jkx/jk2mp/ArenaPickup.cpp#L66)
- `jk2mp/BotRoute.cpp` [`TraceWaypoint`](../../src/game/jkx/jk2mp/BotRoute.cpp#L68), [`NearestVisible`](../../src/game/jkx/jk2mp/BotRoute.cpp#L97), [`AssociateItems`](../../src/game/jkx/jk2mp/BotRoute.cpp#L117), [`SetWaypoint`](../../src/game/jkx/jk2mp/BotRoute.cpp#L246), [`DropWaypoint`](../../src/game/jkx/jk2mp/BotRoute.cpp#L272), [`jkxBotRoute::Clear`](../../src/game/jkx/jk2mp/BotRoute.cpp#L299), [`jkxBotRoute::Reset`](../../src/game/jkx/jk2mp/BotRoute.cpp#L306), [`jkxBotRoute::ApplyTraversal`](../../src/game/jkx/jk2mp/BotRoute.cpp#L310), [`jkxBotRoute::IsCamping`](../../src/game/jkx/jk2mp/BotRoute.cpp#L323), [`jkxBotRoute::UpdateCamp`](../../src/game/jkx/jk2mp/BotRoute.cpp#L327), [`jkxBotRoute::EscapeHazard`](../../src/game/jkx/jk2mp/BotRoute.cpp#L430), [`jkxBotRoute::UpdateDestination`](../../src/game/jkx/jk2mp/BotRoute.cpp#L492), [`jkxBotRoute::RetreatGoal`](../../src/game/jkx/jk2mp/BotRoute.cpp#L671), [`jkxBotRoute::PickRoamGoal`](../../src/game/jkx/jk2mp/BotRoute.cpp#L691)
- `jk2mp/Charge.h` [`FireRule`](../../src/game/jkx/jk2mp/Charge.h#L13), [`AutoSwitchCandidate`](../../src/game/jkx/jk2mp/Charge.h#L38), [`Retain`](../../src/game/jkx/jk2mp/Charge.h#L49), [`Release`](../../src/game/jkx/jk2mp/Charge.h#L59), [`Hold`](../../src/game/jkx/jk2mp/Charge.h#L73), [`ChargeRule`](../../src/game/jkx/jk2mp/Charge.h#L91), [`ShotCost`](../../src/game/jkx/jk2mp/Charge.h#L108), [`MinimumAmmo`](../../src/game/jkx/jk2mp/Charge.h#L119), [`WeaponSelectable`](../../src/game/jkx/jk2mp/Charge.h#L128)
- `jk2mp/ForcePowers.h` [`CanPullWeapon`](../../src/game/jkx/jk2mp/ForcePowers.h#L5), [`TossQuantity`](../../src/game/jkx/jk2mp/ForcePowers.h#L13), [`CanGrabToss`](../../src/game/jkx/jk2mp/ForcePowers.h#L22), [`RemoveOnToss`](../../src/game/jkx/jk2mp/ForcePowers.h#L26), [`SpeedActive`](../../src/game/jkx/jk2mp/ForcePowers.h#L42), [`ElectrifyTime`](../../src/game/jkx/jk2mp/ForcePowers.h#L67), [`LightningProjectileTarget`](../../src/game/jkx/jk2mp/ForcePowers.h#L72), [`LightningTarget`](../../src/game/jkx/jk2mp/ForcePowers.h#L76), [`RunLightning`](../../src/game/jkx/jk2mp/ForcePowers.h#L81), [`KnockedDown`](../../src/game/jkx/jk2mp/ForcePowers.h#L116), [`UpdateKnockdown`](../../src/game/jkx/jk2mp/ForcePowers.h#L122), [`GripDuration`](../../src/game/jkx/jk2mp/ForcePowers.h#L146), [`GripTransportSpeed`](../../src/game/jkx/jk2mp/ForcePowers.h#L150), [`KeepGrip`](../../src/game/jkx/jk2mp/ForcePowers.h#L154), [`GripSqueeze`](../../src/game/jkx/jk2mp/ForcePowers.h#L158), [`ThrowDefense`](../../src/game/jkx/jk2mp/ForcePowers.h#L164), [`ThrowSpeed`](../../src/game/jkx/jk2mp/ForcePowers.h#L168), [`ThrowKnockdown`](../../src/game/jkx/jk2mp/ForcePowers.h#L175), [`ThrowDuration`](../../src/game/jkx/jk2mp/ForcePowers.h#L179), [`MindTrickBit`](../../src/game/jkx/jk2mp/ForcePowers.h#L186), [`MindTrickDuration`](../../src/game/jkx/jk2mp/ForcePowers.h#L190), [`MindTrickTarget`](../../src/game/jkx/jk2mp/ForcePowers.h#L194)
- `jk2mp/Holdable.h` [`CanUseSentry`](../../src/game/jkx/jk2mp/Holdable.h#L10), [`CanUseBinoculars`](../../src/game/jkx/jk2mp/Holdable.h#L15), [`MedPackHeal`](../../src/game/jkx/jk2mp/Holdable.h#L20)
- `jk2mp/Movement.h` [`ConsumeImpulseEdge`](../../src/game/jkx/jk2mp/Movement.h#L19), [`GroundJump`](../../src/game/jkx/jk2mp/Movement.h#L52), [`KickFlipDamage`](../../src/game/jkx/jk2mp/Movement.h#L72), [`KickFlipKnockdown`](../../src/game/jkx/jk2mp/Movement.h#L76), [`CanDismount`](../../src/game/jkx/jk2mp/Movement.h#L80), [`JumpForDirection`](../../src/game/jkx/jk2mp/Movement.h#L84), [`JumpClip`](../../src/game/jkx/jk2mp/Movement.h#L102), [`DrainJump`](../../src/game/jkx/jk2mp/Movement.h#L124)
- `jk2mp/PortableShield.cpp` [`jkxPortableShield::~jkxPortableShield`](../../src/game/jkx/jk2mp/PortableShield.cpp#L8), [`jkxPortableShield::Spawn`](../../src/game/jkx/jk2mp/PortableShield.cpp#L16), [`jkxPortableShield::Place`](../../src/game/jkx/jk2mp/PortableShield.cpp#L23), [`jkxPortableShield::CreateShield`](../../src/game/jkx/jk2mp/PortableShield.cpp#L52), [`jkxPortableShield::BuildField`](../../src/game/jkx/jk2mp/PortableShield.cpp#L77), [`jkxPortableShield::ClientPredictionThink`](../../src/game/jkx/jk2mp/PortableShield.cpp#L110), [`jkxPortableShield::SetSolid`](../../src/game/jkx/jk2mp/PortableShield.cpp#L114), [`jkxPortableShield::Think`](../../src/game/jkx/jk2mp/PortableShield.cpp#L125), [`jkxPortableShield::Killed`](../../src/game/jkx/jk2mp/PortableShield.cpp#L173), [`jkxPortableShield::WriteToSnapshot`](../../src/game/jkx/jk2mp/PortableShield.cpp#L178), [`jkxPortableShield::ReadFromSnapshot`](../../src/game/jkx/jk2mp/PortableShield.cpp#L189)
- `jk2mp/PortableShield.h` [`IsOwner`](../../src/game/jkx/jk2mp/PortableShield.h#L9)
- `jk2mp/SaberAttack.h` [`SaberCommandIndex`](../../src/game/jkx/jk2mp/SaberAttack.h#L7), [`SaberJumpAttack`](../../src/game/jkx/jk2mp/SaberAttack.h#L15), [`SaberFlipSpeed`](../../src/game/jkx/jk2mp/SaberAttack.h#L24), [`SpecialSaberInput`](../../src/game/jkx/jk2mp/SaberAttack.h#L31), [`RearSaberAttack`](../../src/game/jkx/jk2mp/SaberAttack.h#L41), [`NeutralSaberAttack`](../../src/game/jkx/jk2mp/SaberAttack.h#L51)
- `jk2mp/SaberContact.h` [`SaberStrikeTick`](../../src/game/jkx/jk2mp/SaberContact.h#L7), [`SaberLegCommand`](../../src/game/jkx/jk2mp/SaberContact.h#L13), [`SaberSweepContinuous`](../../src/game/jkx/jk2mp/SaberContact.h#L19), [`SaberIdleTraceDue`](../../src/game/jkx/jk2mp/SaberContact.h#L24), [`UnblockableCut`](../../src/game/jkx/jk2mp/SaberContact.h#L32), [`SaberTraceDamage`](../../src/game/jkx/jk2mp/SaberContact.h#L38), [`SaberBodyDamage`](../../src/game/jkx/jk2mp/SaberContact.h#L45), [`SaberWoundUntil`](../../src/game/jkx/jk2mp/SaberContact.h#L55), [`SaberBlockUntil`](../../src/game/jkx/jk2mp/SaberContact.h#L59), [`SaberReplayIntercept`](../../src/game/jkx/jk2mp/SaberContact.h#L72), [`SaberRecoil`](../../src/game/jkx/jk2mp/SaberContact.h#L77), [`SaberClashWound`](../../src/game/jkx/jk2mp/SaberContact.h#L83), [`SaberAttackDenied`](../../src/game/jkx/jk2mp/SaberContact.h#L89), [`SaberRecoveryCorrection`](../../src/game/jkx/jk2mp/SaberContact.h#L95), [`SaberStrikeCorrection`](../../src/game/jkx/jk2mp/SaberContact.h#L101), [`NeedsGuardSweep`](../../src/game/jkx/jk2mp/SaberContact.h#L108), [`SaberReplayOwnsCut`](../../src/game/jkx/jk2mp/SaberContact.h#L114), [`Replay`](../../src/game/jkx/jk2mp/SaberContact.h#L130), [`SaberLockTrace`](../../src/game/jkx/jk2mp/SaberContact.h#L143), [`SaberLockChance`](../../src/game/jkx/jk2mp/SaberContact.h#L149), [`SaberDefenseCheck`](../../src/game/jkx/jk2mp/SaberContact.h#L161), [`SaberBounceReturn`](../../src/game/jkx/jk2mp/SaberContact.h#L173), [`DuelLockLead`](../../src/game/jkx/jk2mp/SaberContact.h#L185), [`DuelLockOpponent`](../../src/game/jkx/jk2mp/SaberContact.h#L195), [`DuelLoss`](../../src/game/jkx/jk2mp/SaberContact.h#L217), [`SaberLockPressure`](../../src/game/jkx/jk2mp/SaberContact.h#L222), [`LockTapTime`](../../src/game/jkx/jk2mp/SaberContact.h#L237), [`PredictLockBreak`](../../src/game/jkx/jk2mp/SaberContact.h#L243), [`SaberLockDistance`](../../src/game/jkx/jk2mp/SaberContact.h#L267), [`SaberLockMode`](../../src/game/jkx/jk2mp/SaberContact.h#L272), [`CanDropHeldSaber`](../../src/game/jkx/jk2mp/SaberContact.h#L278)
- `jk2mp/SaberStyle.h` [`DrawLevel`](../../src/game/jkx/jk2mp/SaberStyle.h#L11), [`Cycle`](../../src/game/jkx/jk2mp/SaberStyle.h#L22)
- `jk2mp/SaberThrow.h` [`SaberBlockFacing`](../../src/game/jkx/jk2mp/SaberThrow.h#L6), [`Launch`](../../src/game/jkx/jk2mp/SaberThrow.h#L21), [`ShouldReturn`](../../src/game/jkx/jk2mp/SaberThrow.h#L34), [`Return`](../../src/game/jkx/jk2mp/SaberThrow.h#L38), [`SteeringSpeed`](../../src/game/jkx/jk2mp/SaberThrow.h#L43), [`Catch`](../../src/game/jkx/jk2mp/SaberThrow.h#L61)
- `jk2mp/SeekerDrone.cpp` [`jkxSeekerDrone::Spawn`](../../src/game/jkx/jk2mp/SeekerDrone.cpp#L9), [`jkxSeekerDrone::Deploy`](../../src/game/jkx/jk2mp/SeekerDrone.cpp#L14), [`jkxSeekerDrone::WriteToSnapshot`](../../src/game/jkx/jk2mp/SeekerDrone.cpp#L29), [`jkxSeekerDrone::ReadFromSnapshot`](../../src/game/jkx/jk2mp/SeekerDrone.cpp#L34), [`jkxSeekerDrone::ClientPredictionThink`](../../src/game/jkx/jk2mp/SeekerDrone.cpp#L40), [`jkxSeekerDrone::UpdateOrbit`](../../src/game/jkx/jk2mp/SeekerDrone.cpp#L45), [`jkxSeekerDrone::FindGenericEnemyIndex`](../../src/game/jkx/jk2mp/SeekerDrone.cpp#L62), [`jkxSeekerDrone::Think`](../../src/game/jkx/jk2mp/SeekerDrone.cpp#L94)
- `jk2mp/ai/Bot.cpp` [`UseInventoryItem`](../../src/game/jkx/jk2mp/ai/Bot.cpp#L14), [`UseForce`](../../src/game/jkx/jk2mp/ai/Bot.cpp#L28)
- `jk2mp/ai/BotPersonality.cpp` [`jkxBotPersonality::Find`](../../src/game/jkx/jk2mp/ai/BotPersonality.cpp#L6), [`jkxBotPersonality::Select`](../../src/game/jkx/jk2mp/ai/BotPersonality.cpp#L13), [`jkxBotPersonality::ApplyForceRanks`](../../src/game/jkx/jk2mp/ai/BotPersonality.cpp#L42), [`jkxBotPersonality::Reset`](../../src/game/jkx/jk2mp/ai/BotPersonality.cpp#L90), [`ClientName`](../../src/game/jkx/jk2mp/ai/BotPersonality.cpp#L101), [`jkxBotPersonality::UpdateChat`](../../src/game/jkx/jk2mp/ai/BotPersonality.cpp#L175)
- `jk2mp/ai/BotPersonality.h` [`AimDivisor`](../../src/game/jkx/jk2mp/ai/BotPersonality.h#L16)
- `jk2mp/ai/BotTactics.h` [`RetreatToItem`](../../src/game/jkx/jk2mp/ai/BotTactics.h#L7), [`CanCampWithWeapon`](../../src/game/jkx/jk2mp/ai/BotTactics.h#L25), [`CampPose`](../../src/game/jkx/jk2mp/ai/BotTactics.h#L29), [`CampDeadline`](../../src/game/jkx/jk2mp/ai/BotTactics.h#L40), [`ContinueCamping`](../../src/game/jkx/jk2mp/ai/BotTactics.h#L44), [`BotMayHeal`](../../src/game/jkx/jk2mp/ai/BotTactics.h#L48), [`WaypointStatus`](../../src/game/jkx/jk2mp/ai/BotTactics.h#L70), [`WaypointSeenTime`](../../src/game/jkx/jk2mp/ai/BotTactics.h#L80), [`WaitForFunc`](../../src/game/jkx/jk2mp/ai/BotTactics.h#L84), [`JumpRequirement`](../../src/game/jkx/jk2mp/ai/BotTactics.h#L94), [`NextWaypoint`](../../src/game/jkx/jk2mp/ai/BotTactics.h#L108), [`BotTouchesDestination`](../../src/game/jkx/jk2mp/ai/BotTactics.h#L113), [`BotMayGrabDestination`](../../src/game/jkx/jk2mp/ai/BotTactics.h#L117), [`DangerInRange`](../../src/game/jkx/jk2mp/ai/BotTactics.h#L121), [`MayScanDanger`](../../src/game/jkx/jk2mp/ai/BotTactics.h#L125), [`BotDestinationDeadline`](../../src/game/jkx/jk2mp/ai/BotTactics.h#L129)
- `jk2mp/hud/ClassicHud.cpp` [`jkxClassicMatchHud::Text`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L11), [`HasHoldable`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L51), [`jkxClassicMatchHud::InventoryCommand`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L64), [`jkxClassicMatchHud::DrawPlayer`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L87), [`jkxClassicMatchHud::DrawMatch`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L152), [`jkxClassicMatchHud::DrawScoreboard`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L270)
- `jk2sp/camera/MouseCamera.h` [`GetViewEntity`](../../src/game/jkx/jk2sp/camera/MouseCamera.h#L16)
- `jk3sp/script/ForceRanks.h` [`ClearForceRankJK3`](../../src/game/jkx/jk3sp/script/ForceRanks.h#L5)
- `mp/Player.cpp` [`jkx::predictionState_t::Write`](../../src/game/jkx/mp/Player.cpp#L47), [`jkx::predictionState_t::Read`](../../src/game/jkx/mp/Player.cpp#L125), [`jkxMultiplayerPlayer::~jkxMultiplayerPlayer`](../../src/game/jkx/mp/Player.cpp#L200), [`jkxMultiplayerPlayer::ClearLightning`](../../src/game/jkx/mp/Player.cpp#L204), [`jkxMultiplayerPlayer::PresentShock`](../../src/game/jkx/mp/Player.cpp#L213), [`jkxMultiplayerPlayer::Present`](../../src/game/jkx/mp/Player.cpp#L238), [`jkxMultiplayerPlayer::Spawn`](../../src/game/jkx/mp/Player.cpp#L267), [`jkxMultiplayerPlayer::SpawnToPoint`](../../src/game/jkx/mp/Player.cpp#L283), [`NetworkChargeStart`](../../src/game/jkx/mp/Player.cpp#L357), [`jkxMultiplayerPlayer::SaberClash`](../../src/game/jkx/mp/Player.cpp#L366), [`jkxMultiplayerPlayer::ClientReceiveEvent`](../../src/game/jkx/mp/Player.cpp#L390), [`jkxMultiplayerPlayer::ScopeZoom`](../../src/game/jkx/mp/Player.cpp#L616), [`jkxMultiplayerPlayer::HoldCharge`](../../src/game/jkx/mp/Player.cpp#L660), [`jkxMultiplayerPlayer::StartJumpMove`](../../src/game/jkx/mp/Player.cpp#L689), [`jkxMultiplayerPlayer::DoSlowFall`](../../src/game/jkx/mp/Player.cpp#L696), [`jkxMultiplayerPlayer::JumpPose`](../../src/game/jkx/mp/Player.cpp#L704), [`WallTrace`](../../src/game/jkx/mp/Player.cpp#L720), [`jkxMultiplayerPlayer::KnockDown`](../../src/game/jkx/mp/Player.cpp#L728), [`jkxMultiplayerPlayer::ForceKickFlip`](../../src/game/jkx/mp/Player.cpp#L735), [`jkxMultiplayerPlayer::CheckGroundJump`](../../src/game/jkx/mp/Player.cpp#L768), [`jkxMultiplayerPlayer::AdjustAngleForWallRun`](../../src/game/jkx/mp/Player.cpp#L805), [`jkxMultiplayerPlayer::RunSaberThrow`](../../src/game/jkx/mp/Player.cpp#L847), [`jkxMultiplayerPlayer::SaberBlockMove`](../../src/game/jkx/mp/Player.cpp#L945), [`jkxMultiplayerPlayer::BlockThrownSaber`](../../src/game/jkx/mp/Player.cpp#L987), [`jkxMultiplayerPlayer::CheckThrownSaberDamage`](../../src/game/jkx/mp/Player.cpp#L992), [`jkxMultiplayerPlayer::RejectFirstInput`](../../src/game/jkx/mp/Player.cpp#L1044), [`jkxMultiplayerPlayer::CanSaberJump`](../../src/game/jkx/mp/Player.cpp#L1220), [`jkxMultiplayerPlayer::LaunchSaberAttack`](../../src/game/jkx/mp/Player.cpp#L1225), [`jkxMultiplayerPlayer::ClientPredictionThink`](../../src/game/jkx/mp/Player.cpp#L1244), [`jkxMultiplayerPlayer::ReplaySaberWounds`](../../src/game/jkx/mp/Player.cpp#L1265), [`jkxMultiplayerPlayer::ReplayBladeContact`](../../src/game/jkx/mp/Player.cpp#L1280), [`jkxMultiplayerPlayer::EndMove`](../../src/game/jkx/mp/Player.cpp#L1359), [`jkxMultiplayerPlayer::CommandEyePosition`](../../src/game/jkx/mp/Player.cpp#L1451), [`jkxMultiplayerPlayer::AimedPlayer`](../../src/game/jkx/mp/Player.cpp#L1457), [`jkxMultiplayerPlayer::AcknowledgeSaberSelection`](../../src/game/jkx/mp/Player.cpp#L1478), [`jkxMultiplayerPlayer::ForceSpeedScale`](../../src/game/jkx/mp/Player.cpp#L1514), [`jkxMultiplayerPlayer::SaberBusy`](../../src/game/jkx/mp/Player.cpp#L1537), [`jkxMultiplayerPlayer::PickupSentry`](../../src/game/jkx/mp/Player.cpp#L1549), [`jkxMultiplayerPlayer::SentryExplosion`](../../src/game/jkx/mp/Player.cpp#L1563), [`jkxMultiplayerPlayer::SentryRemoved`](../../src/game/jkx/mp/Player.cpp#L1588), [`jkxMultiplayerPlayer::UseSentry`](../../src/game/jkx/mp/Player.cpp#L1613), [`jkxMultiplayerPlayer::PickupBinoculars`](../../src/game/jkx/mp/Player.cpp#L1637), [`jkxMultiplayerPlayer::UseBinoculars`](../../src/game/jkx/mp/Player.cpp#L1645), [`jkxMultiplayerPlayer::PresentBinoculars`](../../src/game/jkx/mp/Player.cpp#L1659), [`jkxMultiplayerPlayer::PickupMedPack`](../../src/game/jkx/mp/Player.cpp#L1683), [`jkxMultiplayerPlayer::UseMedPack`](../../src/game/jkx/mp/Player.cpp#L1694), [`jkxMultiplayerPlayer::ApplyImpulseCommand`](../../src/game/jkx/mp/Player.cpp#L1710), [`jkxMultiplayerPlayer::ApplyForceImpulse`](../../src/game/jkx/mp/Player.cpp#L1779), [`jkxMultiplayerPlayer::GestureTime`](../../src/game/jkx/mp/Player.cpp#L1825), [`jkxMultiplayerPlayer::ForceHandPose`](../../src/game/jkx/mp/Player.cpp#L1833), [`jkxMultiplayerPlayer::CanThrow`](../../src/game/jkx/mp/Player.cpp#L1864), [`jkxMultiplayerPlayer::StartThrowGesture`](../../src/game/jkx/mp/Player.cpp#L1870), [`jkxMultiplayerPlayer::WeaponReserve`](../../src/game/jkx/mp/Player.cpp#L1921), [`jkxMultiplayerPlayer::SetWeaponReserve`](../../src/game/jkx/mp/Player.cpp#L1928), [`jkxMultiplayerPlayer::TossClientWeapon`](../../src/game/jkx/mp/Player.cpp#L1937), [`jkxMultiplayerPlayer::ArenaItemSlot`](../../src/game/jkx/mp/Player.cpp#L1976), [`jkxMultiplayerPlayer::PickupArenaItem`](../../src/game/jkx/mp/Player.cpp#L1989), [`jkxMultiplayerPlayer::PickupDroppedWeapon`](../../src/game/jkx/mp/Player.cpp#L2053), [`jkxMultiplayerPlayer::ApplyThrow`](../../src/game/jkx/mp/Player.cpp#L2073), [`jkxMultiplayerPlayer::ForceRank`](../../src/game/jkx/mp/Player.cpp#L2114), [`jkxMultiplayerPlayer::UpdateMindTrickEnts`](../../src/game/jkx/mp/Player.cpp#L2176), [`jkxMultiplayerPlayer::StopGrip`](../../src/game/jkx/mp/Player.cpp#L2221), [`jkxMultiplayerPlayer::DoGripAction`](../../src/game/jkx/mp/Player.cpp#L2287), [`jkxMultiplayerPlayer::UpdateMindTrickVisibility`](../../src/game/jkx/mp/Player.cpp#L2463)
- `mp/Player.h` [`BeginReturn`](../../src/game/jkx/mp/Player.h#L21), [`ConsumeImpulse`](../../src/game/jkx/mp/Player.h#L95), [`PredictBladeState`](../../src/game/jkx/mp/Player.h#L102), [`CanLockSaber`](../../src/game/jkx/mp/Player.h#L106), [`SaberTraceDamage`](../../src/game/jkx/mp/Player.h#L113), [`RecordSaberWound`](../../src/game/jkx/mp/Player.h#L133), [`AcceptSaberClash`](../../src/game/jkx/mp/Player.h#L145), [`RecordSaberGuard`](../../src/game/jkx/mp/Player.h#L153), [`SaberStyle`](../../src/game/jkx/mp/Player.h#L158), [`SaberDrawStyle`](../../src/game/jkx/mp/Player.h#L162), [`ScopeLocked`](../../src/game/jkx/mp/Player.h#L170), [`HasPortableShield`](../../src/game/jkx/mp/Player.h#L180), [`SeekerActive`](../../src/game/jkx/mp/Player.h#L184), [`HasSeeker`](../../src/game/jkx/mp/Player.h#L188), [`HasForceBoon`](../../src/game/jkx/mp/Player.h#L199), [`AcceptAmmoSnapshot`](../../src/game/jkx/mp/Player.h#L206), [`HasDetPackPlanted`](../../src/game/jkx/mp/Player.h#L210), [`PredictDetPack`](../../src/game/jkx/mp/Player.h#L214)
- `mp/ai/Bot.cpp` [`jkxBot::Reset`](../../src/game/jkx/mp/ai/Bot.cpp#L10), [`jkxBot::BeginFrame`](../../src/game/jkx/mp/ai/Bot.cpp#L14), [`jkxBot::RequestImpulse`](../../src/game/jkx/mp/ai/Bot.cpp#L19)
- `mp/hud/HudState.cpp` [`jkxHudState::jkxHudState`](../../src/game/jkx/mp/hud/HudState.cpp#L5)
- `sp/camera/PlayerViewControl.inl` [`idPlayer::ClearSecurityCamera`](../../src/game/jkx/sp/camera/PlayerViewControl.inl#L23), [`idPlayer::ApplyRemoteMouseInput`](../../src/game/jkx/sp/camera/PlayerViewControl.inl#L86)
- `sp/hud/Datapad.cpp` [`DatapadText`](../../src/game/jkx/sp/hud/Datapad.cpp#L36)
- `sp/hud/DatapadJK2.cpp` [`jkxDatapad::ClickJK2`](../../src/game/jkx/sp/hud/DatapadJK2.cpp#L4)
- `sp/hud/DatapadJK3.cpp` [`jkxDatapad::ClickJK3`](../../src/game/jkx/sp/hud/DatapadJK3.cpp#L6), [`jkxDatapad::ForceIconJK3`](../../src/game/jkx/sp/hud/DatapadJK3.cpp#L27), [`DrawPadPic`](../../src/game/jkx/sp/hud/DatapadJK3.cpp#L37), [`jkxDatapad::DrawJK3`](../../src/game/jkx/sp/hud/DatapadJK3.cpp#L41)
- `sp/script/AffectEvents.inl` [`idEntity::Event_ScriptSignal`](../../src/game/jkx/sp/script/AffectEvents.inl#L16), [`idEntity::Event_InsertLoopClear`](../../src/game/jkx/sp/script/AffectEvents.inl#L40), [`idEntity::Event_GetLocation`](../../src/game/jkx/sp/script/AffectEvents.inl#L57), [`idEntity::Event_FlushActor`](../../src/game/jkx/sp/script/AffectEvents.inl#L127)
- `sp/script/PropertyEvents.inl` [`idEntity::Event_SetActorUnsupported`](../../src/game/jkx/sp/script/PropertyEvents.inl#L1), [`idEntity::Event_SetBrushFrame`](../../src/game/jkx/sp/script/PropertyEvents.inl#L30), [`idEntity::Event_CrystalProperty`](../../src/game/jkx/sp/script/PropertyEvents.inl#L49), [`idEntity::Event_MakeNonSolid`](../../src/game/jkx/sp/script/PropertyEvents.inl#L70), [`idEntity::Event_SetBrushVisible`](../../src/game/jkx/sp/script/PropertyEvents.inl#L80), [`idEntity::Event_NavGoalUnsupported`](../../src/game/jkx/sp/script/PropertyEvents.inl#L103)
- `sp/script/TargetEvents.inl` [`idEntity::Event_RemoveNamedTarget`](../../src/game/jkx/sp/script/TargetEvents.inl#L9), [`idEntity::Event_Kill`](../../src/game/jkx/sp/script/TargetEvents.inl#L55)
- `sp/script/VariableEvents.inl` [`FloatVarKey`](../../src/game/jkx/sp/script/VariableEvents.inl#L1), [`idEntity::Event_TestFloatVar`](../../src/game/jkx/sp/script/VariableEvents.inl#L97)
- `vehicle/Emplaced.cpp` [`jkxEmplaced::Spawn`](../../src/game/jkx/vehicle/Emplaced.cpp#L12), [`jkxEmplaced::SetPowered`](../../src/game/jkx/vehicle/Emplaced.cpp#L51), [`jkxEmplaced::GetEyePosition`](../../src/game/jkx/vehicle/Emplaced.cpp#L97), [`jkxEmplaced::GetNominalShotRay`](../../src/game/jkx/vehicle/Emplaced.cpp#L116), [`jkxEmplaced::Damage`](../../src/game/jkx/vehicle/Emplaced.cpp#L122), [`jkxEmplaced::Killed`](../../src/game/jkx/vehicle/Emplaced.cpp#L135), [`jkxEmplaced::Event_Mount`](../../src/game/jkx/vehicle/Emplaced.cpp#L147)
- `vehicle/WeaponEmplaced.cpp` [`jkxWeaponEmplaced::Spawn`](../../src/game/jkx/vehicle/WeaponEmplaced.cpp#L9), [`jkxWeaponEmplaced::RunPostPhysics`](../../src/game/jkx/vehicle/WeaponEmplaced.cpp#L21)
- `weapon/ArsenalPickupPolicy.h` [`ArsenalPickupPolicy`](../../src/game/jkx/weapon/ArsenalPickupPolicy.h#L18), [`PlanArsenalPickup`](../../src/game/jkx/weapon/ArsenalPickupPolicy.h#L32), [`ArsenalPickupExcluded`](../../src/game/jkx/weapon/ArsenalPickupPolicy.h#L48)
- `weapon/Blaster.h` [`IsBlasterBolt`](../../src/game/jkx/weapon/Blaster.h#L33), [`IsBryarBolt`](../../src/game/jkx/weapon/Blaster.h#L41), [`UsesBlasterImpact`](../../src/game/jkx/weapon/Blaster.h#L49), [`BlasterDirection`](../../src/game/jkx/weapon/Blaster.h#L53)
- `weapon/BoltProjectile.cpp` [`jkxBoltProjectile::~jkxBoltProjectile`](../../src/game/jkx/weapon/BoltProjectile.cpp#L17)
- `weapon/DeployedCharge.cpp` [`jkxDeployedCharge::~jkxDeployedCharge`](../../src/game/jkx/weapon/DeployedCharge.cpp#L15), [`jkxDeployedCharge::TraceMount`](../../src/game/jkx/weapon/DeployedCharge.cpp#L28), [`jkxDeployedCharge::WriteToSnapshot`](../../src/game/jkx/weapon/DeployedCharge.cpp#L35), [`jkxDeployedCharge::ReadFromSnapshot`](../../src/game/jkx/weapon/DeployedCharge.cpp#L51)
- `weapon/ForcePresentation.h` [`PresentPlayerArc`](../../src/game/jkx/weapon/ForcePresentation.h#L194)
- `weapon/HitLocation.h` [`HitWeight`](../../src/game/jkx/weapon/HitLocation.h#L36), [`NearHitMarker`](../../src/game/jkx/weapon/HitLocation.h#L66)
- `weapon/JK2CombatPolicy.h` [`AimReflectedBolt`](../../src/game/jkx/weapon/JK2CombatPolicy.h#L12), [`GripFirstDelay`](../../src/game/jkx/weapon/JK2CombatPolicy.h#L19), [`GripDamage`](../../src/game/jkx/weapon/JK2CombatPolicy.h#L23), [`GripCarrySpeed`](../../src/game/jkx/weapon/JK2CombatPolicy.h#L27), [`GripTickDelay`](../../src/game/jkx/weapon/JK2CombatPolicy.h#L33), [`WeaponFromRetail`](../../src/game/jkx/weapon/JK2CombatPolicy.h#L62), [`CanReflectMissile`](../../src/game/jkx/weapon/JK2CombatPolicy.h#L81), [`RangedAttackDebounce`](../../src/game/jkx/weapon/JK2CombatPolicy.h#L96), [`JediCanDodge`](../../src/game/jkx/weapon/JK2CombatPolicy.h#L175), [`JediThrowDirection`](../../src/game/jkx/weapon/JK2CombatPolicy.h#L198), [`JediDirection`](../../src/game/jkx/weapon/JK2CombatPolicy.h#L208)
- `weapon/SaberMoveController.cpp` [`SaberAllies`](../../src/game/jkx/weapon/SaberMoveController.cpp#L691), [`BladeGuardBounds`](../../src/game/jkx/weapon/SaberMoveController.cpp#L699), [`GuardHit`](../../src/game/jkx/weapon/SaberMoveController.cpp#L709), [`FirstBodyContact`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1214), [`PrepareDuelDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1228), [`jkxSaberMoveController::IgnoreRearBolt`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1611), [`AttackBounce`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1654), [`PredictAttackBounce`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1677), [`jkxSaberMoveController::ReplayGuard`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1712), [`CheckBodyParry`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1874), [`jkxSaberMoveController::PushSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2591), [`jkxSaberMoveController::PredictLockPose`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2731), [`jkxSaberMoveController::WriteLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2787), [`jkxSaberMoveController::ReadLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2803), [`jkxSaberMoveController::ReleaseDuel`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2918)
- `weapon/SaberMoveController.h` [`ChainCount`](../../src/game/jkx/weapon/SaberMoveController.h#L39), [`RestoreMove`](../../src/game/jkx/weapon/SaberMoveController.h#L43)
- `weapon/SaberMoveData.h` [`PlayerCanRoll`](../../src/game/jkx/weapon/SaberMoveData.h#L368)
- `weapon/SaberPresentation.cpp` [`TraceSaberView`](../../src/game/jkx/weapon/SaberPresentation.cpp#L483)
- `weapon/TripMine.cpp` [`jkxTripMine::jkxTripMine`](../../src/game/jkx/weapon/TripMine.cpp#L10)
- `weapon/Weapon.cpp` [`jkxWeapon::PlayShot`](../../src/game/jkx/weapon/Weapon.cpp#L30), [`jkxWeapon::ReceiveShot`](../../src/game/jkx/weapon/Weapon.cpp#L36), [`jkxWeapon::PresentRemoteShot`](../../src/game/jkx/weapon/Weapon.cpp#L44)
- `weapon/Weapon.h` [`ShotCooldown`](../../src/game/jkx/weapon/Weapon.h#L8), [`AlternateShot`](../../src/game/jkx/weapon/Weapon.h#L12), [`ReplicatesShot`](../../src/game/jkx/weapon/Weapon.h#L18), [`NetworkChargeStart`](../../src/game/jkx/weapon/Weapon.h#L27), [`ReconcileCharge`](../../src/game/jkx/weapon/Weapon.h#L31), [`CancelTrigger`](../../src/game/jkx/weapon/Weapon.h#L52)
- `weapon/WeaponBowcaster.h` [`ChargeStart`](../../src/game/jkx/weapon/WeaponBowcaster.h#L9)
- `weapon/WeaponBryar.h` [`ChargeStart`](../../src/game/jkx/weapon/WeaponBryar.h#L7), [`ReconcileCharge`](../../src/game/jkx/weapon/WeaponBryar.h#L11)
- `weapon/WeaponDEMP2.h` [`ChargeStart`](../../src/game/jkx/weapon/WeaponDEMP2.h#L9)
- `weapon/WeaponDetPack.cpp` [`jkxWeaponDetPack::PresentRemoteShot`](../../src/game/jkx/weapon/WeaponDetPack.cpp#L21)
- `weapon/WeaponFire.cpp` [`jkxWeaponFire::HoldCharge`](../../src/game/jkx/weapon/WeaponFire.cpp#L99), [`UsesJediReserves`](../../src/game/jkx/weapon/WeaponFire.cpp#L610), [`rvWeapon::UsesMetalBoltAmmo`](../../src/game/jkx/weapon/WeaponFire.cpp#L615)
- `weapon/WeaponPresentation.cpp` [`jkxWeaponPresentation::~jkxWeaponPresentation`](../../src/game/jkx/weapon/WeaponPresentation.cpp#L7)
- `weapon/WeaponPresentation.h` [`jkxWeaponPresentation`](../../src/game/jkx/weapon/WeaponPresentation.h#L6), [`HasCharge`](../../src/game/jkx/weapon/WeaponPresentation.h#L12), [`jkxWeaponPresentation`](../../src/game/jkx/weapon/WeaponPresentation.h#L25)
- `weapon/WeaponRocket.cpp` [`jkxWeaponRocket::UpdateRocketLockMP`](../../src/game/jkx/weapon/WeaponRocket.cpp#L81), [`jkxWeaponRocket::CancelTrigger`](../../src/game/jkx/weapon/WeaponRocket.cpp#L121), [`jkxWeaponRocket::ProcessTrigger`](../../src/game/jkx/weapon/WeaponRocket.cpp#L128)
- `weapon/WeaponRocket.h` [`LockTime`](../../src/game/jkx/weapon/WeaponRocket.h#L11)
- `weapon/WeaponSaber.cpp` [`jkxWeaponSaber::ExtinguishForMeditation`](../../src/game/jkx/weapon/WeaponSaber.cpp#L586), [`jkxWeaponSaber::QueueNetworkGuard`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1185), [`jkxWeaponSaber::ClearNetworkGuard`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1192), [`jkxWeaponSaber::PresentNetworkGuard`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1201), [`jkxWeaponSaber::PresentNetworkFlight`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1230), [`jkxWeaponSaber::PresentThrownBlade`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1301), [`jkxWeaponSaber::RemoteStrikeReleasesLegs`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1361), [`jkxWeaponSaber::AdvanceRemoteWindup`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1373), [`jkxWeaponSaber::WriteHeldMove`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1411), [`jkxWeaponSaber::ReadHeldMove`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1424), [`jkxWeaponSaber::ReplayReleasedCut`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1968), [`jkxWeaponSaber::ReadReplayBlade`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2012), [`TraceSaberOpponent`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2199)
- `weapon/WeaponSaber.h` [`MoveStyle`](../../src/game/jkx/weapon/WeaponSaber.h#L24)
