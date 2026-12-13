# Outcast and JKX game lifecycle and timers

## Meshless MP declarations

The first native Pit MP connection reached LoadAnimationLibrary with a null mesh on both peers (JKX Release RVA 0x3C4E0B). MP accepts meshless declarations. Restrict library binding to actual meshes. The next join passed that point and exposed the separate missing neck joint on the player.

## Multiplayer prediction ownership

MP state belongs to the network player lifetime. Reset at spawn and discard stale presentation on disconnect. Keep SP save layout independent. Academy mount state and extra saber slots need explicit snapshot coverage before sharing the JK2MP payload.

[Gameplay inventory](jkx-gameplay-inventory.md) · [SP evidence](jkx-sp-parity.md)

Source comparison against OpenJK 260c59c2. Read each row from the retail decision to the JKX owner. Runtime status is recorded separately.

| ID | Outcast SP | JKX | State and execution |
|---|---|---|---|
| S01 | [`G_RunFrame`](../../references/OpenJK/codeJK2/game/g_main.cpp#L1255), [`G_RunThink`](../../references/OpenJK/codeJK2/game/g_main.cpp#L958) | [`idGameLocal::RunFrame`](../../src/game/Game_local.cpp#L5296), [`idPlayer::Think`](../../src/game/Player.cpp#L13973) | level.time and gameLocal.time are simulation milliseconds. Q4 processes active entities and events. Global frame order matters for simultaneous blade contacts. |
| S02 | [`G_Spawn`](../../references/OpenJK/codeJK2/game/g_utils.cpp#L730), [`G_FreeEntity`](../../references/OpenJK/codeJK2/game/g_utils.cpp#L819) | [`idGameLocal::SpawnEntityDef`](../../src/game/Game_local.cpp#L7739), [`idGameLocal::UnregisterEntity`](../../src/game/Game_local.cpp#L7579) | Entity indices can be reused. Retain the spawn identity across a deferred action and validate it before using the target. |
| S03 | [`TIMER_Set`](../../references/OpenJK/codeJK2/game/G_Timer.cpp#L340), [`TIMER_Done`](../../references/OpenJK/codeJK2/game/G_Timer.cpp#L376) | [`jkxFloorStation::Event_Use`](../../src/game/jkx/entity/FloorStation.cpp#L49), [`jkxFloorStation::Event_Stop`](../../src/game/jkx/entity/FloorStation.cpp#L44) | A named timer deadline can be represented by an absolute spawn argument or a posted event. Repeated use cancels the pending sound stop without extending the transfer deadline. |
| S04 | [`WriteLevel`](../../references/OpenJK/codeJK2/game/g_savegame.cpp#L991), [`ReadLevel`](../../references/OpenJK/codeJK2/game/g_savegame.cpp#L1027) | [`idGameLocal::SaveGame`](../../src/game/Game_local.cpp#L1395), [`idGameLocal::InitFromSaveGame`](../../src/game/Game_local.cpp#L3307) | Q4 serializes objects and restores references. Script progress, active cameras and pending orders are part of the game state. Retail save bytes are outside the format contract. |
| S05 | [`G_WriteSessionData`](../../references/OpenJK/codeJK2/game/g_session.cpp#L217) | [`idPlayer::SavePersistantInfo`](../../src/game/Player.cpp#L4380), [`idPlayer::RestorePersistantInfo`](../../src/game/Player.cpp#L4437) | Map travel uses a persistent dictionary. Per-level transient selections must be cleared independently of inventory. |

## Limits and verification

Native file, allocator and network services remain Q4 responsibilities. A successful map spawn does not verify restored pending events, campaign travel or a mid-lock reload. Test those paths separately.

## Additional responsibility checks

These are source comparisons. An entry naming a native service identifies where execution occurs. It does not qualify every caller or asset.

| ID | Outcast | JKX or SDK | Decision and limits |
|---|---|---|---|
| SX01 | [`CGenericParser2::Parse`](../../references/OpenJK/codeJK2/game/genericparser2.cpp#L289), [`G_Alloc`](../../references/OpenJK/codeJK2/game/g_mem.cpp#L39) | [`entityView_t::Parse`](../../src/tools/q3converter/Q3Entities.cpp#L112) | Native service boundary. Entity parsing operates on BSP key/value text. The retail generic parser accepts nested groups, so this is not a replacement for all its consumers. Game allocation follows idTech 4. |
| SX02 | [`ICARUS_Init`](../../references/OpenJK/codeJK2/game/g_ICARUS.cpp#L128), [`ReadLevel`](../../references/OpenJK/codeJK2/game/g_savegame.cpp#L1027) | [`idProgram::Restore`](../../src/game/script/Script_Program.cpp#L2539), [`idThread::Restore`](../../src/game/script/Script_Thread.cpp#L517) | Native program and thread restoration. A script checksum mismatch reports a restart with persistent player data. A resumed pending task requires compatible bytecode and a restored owner. |
| SX03 | [`G_SpawnItem`](../../references/OpenJK/codeJK2/game/g_items.cpp#L1028), [`Pickup_Battery`](../../references/OpenJK/codeJK2/game/g_items.cpp#L228) | [`idItem::Spawn`](../../src/game/Item.cpp#L685), [`idItem::GiveToPlayer`](../../src/game/Item.cpp#L899) | For cargo_battery and rack_energy variants, a missing usable trace hull selects a 15-unit pickup radius. A full JKX battery rejects pickup. Otherwise charge caps at 2500 and the HUD deadline advances 3000 ms. Source review only. |

## Academy comparison

Outcast [`G_RunFrame`](../../references/OpenJK/codeJK2/game/g_main.cpp#L1255) and Academy [`G_RunFrame`](../../references/OpenJK/code/game/g_main.cpp#L1900). Native execution. The active mission supplies script context. Q4 schedules entities and threads. Source review only.

Mission identity is read before script initialization. Actor spawn arguments override it. Equipped weapons consult the owner and projectiles capture the launch title. Layout 0x4a4b5815 records title before alert, squad and object state. Earlier saves are incompatible and remain on disk. A title mismatch invalidates carried player data on map change. Release and five JKX fixtures passed.

### Mission lifetime · 2026-12-12

[Single-process fixture](../../tools/tests/jkx_title_runtime.py) with --switch checked Kejim Post → Yavin1 → Yavin1 reload → Pit → Pit2. The restored player and both duelists retained effective titles. The two Pit maps selected the Outcast player model again. This verifies map selection, restored actor identities and the player binding. It does not check every inventory slot, global script variable, Force rank or UI timer. The previous JKX save layout is incompatible.

### Yavin dependency audit · 2026-12-12

The native map transition must resolve end_level to jk3/yavin1b and preserve Academy progression. The next retail exit points to academy1. Check mission-local signals and script globals at both fresh load and restore. [Source evidence](jkx-sp-parity.md#academy-mission-dependencies). Runtime pending.

Academy navigation uses the [native AAS capacity correction](jkx-sp-parity.md#academy-navigation--2026-12-12). The serialized text syntax is unchanged. Wider in-memory records require matching game and engine binaries.

**2026-12-12 · Startup campaign requests.** `idSessionLocal::ExecuteMapChange` now stops settling at a pending JKX movie command and dispatches it after map and sound initialization. A live `jk3/yavin1` run requested `jk3_jk0101_sw` at game time 16 ms. The grid publisher rejects sessions which leave the requested scene.

**2026-12-12 · Grid publication.** A title-switch check found that Yavin1b’s published grid pair was absent despite a receipt. A forced bake removes files for the currently loaded world, including after an automatic transition. The isolated campaign helper now requires an empty destination, omits `force` and rejects a different map in the session log. `convert_yavin.py restore-grid` requires a matching published map, script, proc, collision and AAS and two missing owned grid files.

<!-- variants -->
## Decision ownership

See [ownership rules and totals](jkx-parity.md#decision-ownership). Follow each responsibility to its source and evidence. A dash indicates exclusion.

| Responsibility | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---|---|---|---|
| [systems.client-frame](jkx-parity.md#systemsclient-frame) | Q4 | — | Unresolved | — |
| [systems.entity-parser](jkx-parity.md#systemsentity-parser) | Unresolved | Unresolved | Unresolved | Unresolved |
| [systems.frame](jkx-parity.md#systemsframe) | Q4 | Unresolved | Unresolved | Unresolved |
| [systems.lifetime](jkx-parity.md#systemslifetime) | Q4 | Unresolved | Unresolved | Unresolved |
| [systems.save](jkx-parity.md#systemssave) | restore Q4+JKX, tasks Unresolved | — | restore Q4+JKX, tasks Unresolved | — |
| [systems.station-stop](jkx-parity.md#systemsstation-stop) | JKX | — | Unresolved | Unresolved |
| [systems.travel](jkx-parity.md#systemstravel) | inventory Q4+JKX, transient Unresolved | Unresolved | Unresolved | Unresolved |

### Mixed decisions

- `systems.save` JK2SP · intentional — Q4 reconstructs the object graph. JKX validates the mission title and restores campaign state.
- `systems.save` JK3SP · intentional — Q4 reconstructs the object graph. JKX validates the mission title and restores campaign state.
- `systems.travel` JK2SP · intentional — Q4 retains the player inventory. JKX chooses which campaign values accompany it.

### Academy ownership planning

Unlisted applicable plans remain undecided. Forecasts add no coverage.

- `systems.save` JK3SP · Confirmed Q4+JKX — Q4 reconstructs the object graph. JKX validates the mission title and restores campaign state.

## Four-way source candidates

Exact leaf names from citations, entry points and four-way matches. Body compares retail tokens across populated columns only. The JKX column includes resident SDK definitions. A dash means no same-name hit. Read the ownership findings above for split functions. All candidates remain unresolved unless reviewed explicitly. See [mode findings](jkx-mp-parity.md).

| Function | JK2SP | JK2MP | JK3SP | JK3MP | JKX / SDK | Body |
|---|---|---|---|---|---|---|
| `GEntity_UseFunc` | [g_functions.cpp L238](../../references/OpenJK/codeJK2/game/g_functions.cpp#L238) | [w_force.c L2482](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2482) | [g_functions.cpp L243](../../references/OpenJK/code/game/g_functions.cpp#L243) | [w_force.c L2756](../../references/OpenJK/codemp/game/w_force.c#L2756) | - | ambiguous |
| `G_AddEvent` | [g_utils.cpp L944](../../references/OpenJK/codeJK2/game/g_utils.cpp#L944) | [g_utils.c L765](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L765) | [g_utils.cpp L1097](../../references/OpenJK/code/game/g_utils.cpp#L1097) | [g_utils.c L1225](../../references/OpenJK/codemp/game/g_utils.c#L1225) | - | different tokens |
| `G_Alloc` | [g_mem.cpp L39](../../references/OpenJK/codeJK2/game/g_mem.cpp#L39) | [g_mem.c L16](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mem.c#L16) | [g_mem.cpp L38](../../references/OpenJK/code/game/g_mem.cpp#L38) | [g_mem.c L50](../../references/OpenJK/codemp/game/g_mem.c#L50) | - | different tokens |
| `G_BoxInBounds` | [g_utils.cpp L1380](../../references/OpenJK/codeJK2/game/g_utils.cpp#L1380) | [g_utils.c L1014](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L1014) | [g_utils.cpp L1896](../../references/OpenJK/code/game/g_utils.cpp#L1896) | [g_utils.c L1872](../../references/OpenJK/codemp/game/g_utils.c#L1872) | - | same tokens |
| `G_ClearTrace` | [g_utils.cpp L1418](../../references/OpenJK/codeJK2/game/g_utils.cpp#L1418) | [g_utils.c L1052](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L1052) | [g_utils.cpp L1934](../../references/OpenJK/code/game/g_utils.cpp#L1934) | [g_utils.c L1910](../../references/OpenJK/codemp/game/g_utils.c#L1910) | - | different tokens |
| `G_EffectIndex` | [g_utils.cpp L107](../../references/OpenJK/codeJK2/game/g_utils.cpp#L107) | [g_utils.c L114](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L114) | [g_utils.cpp L107](../../references/OpenJK/code/game/g_utils.cpp#L107) | [g_utils.c L169](../../references/OpenJK/codemp/game/g_utils.c#L169) | - | different tokens |
| `G_Error` | [g_main.cpp L825](../../references/OpenJK/codeJK2/game/g_main.cpp#L825) | [g_main.c L282](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_main.c#L282) | [g_main.cpp L929](../../references/OpenJK/code/game/g_main.cpp#L929) | [g_syscalls.c L1013](../../references/OpenJK/codemp/game/g_syscalls.c#L1013) | - | different tokens |
| `G_Find` | [g_utils.cpp L408](../../references/OpenJK/codeJK2/game/g_utils.cpp#L408) | [g_utils.c L154](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L154) | [g_utils.cpp L460](../../references/OpenJK/code/game/g_utils.cpp#L460) | [g_utils.c L243](../../references/OpenJK/codemp/game/g_utils.c#L243) | - | different tokens |
| `G_FindConfigstringIndex` | [g_utils.cpp L55](../../references/OpenJK/codeJK2/game/g_utils.cpp#L55) | [g_utils.c L64](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L64) | [g_utils.cpp L53](../../references/OpenJK/code/game/g_utils.cpp#L53) | [g_utils.c L87](../../references/OpenJK/codemp/game/g_utils.c#L87) | - | different tokens |
| `G_FindTeams` | [g_main.cpp L492](../../references/OpenJK/codeJK2/game/g_main.cpp#L492) | [g_main.c L304](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_main.c#L304) | [g_main.cpp L551](../../references/OpenJK/code/game/g_main.cpp#L551) | [g_main.c L83](../../references/OpenJK/codemp/game/g_main.c#L83) | - | different tokens |
| `G_FreeEntity` | [g_utils.cpp L819](../../references/OpenJK/codeJK2/game/g_utils.cpp#L819) | [g_utils.c L550](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L550) | [g_utils.cpp L865](../../references/OpenJK/code/game/g_utils.cpp#L865) | [g_utils.c L936](../../references/OpenJK/codemp/game/g_utils.c#L936) | - | different tokens |
| `G_InitGentity` | [g_utils.cpp L697](../../references/OpenJK/codeJK2/game/g_utils.cpp#L697) | [g_utils.c L408](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L408) | [g_utils.cpp L739](../../references/OpenJK/code/game/g_utils.cpp#L739) | [g_utils.c L703](../../references/OpenJK/codemp/game/g_utils.c#L703) | - | different tokens |
| `G_InitMemory` | [g_mem.cpp L50](../../references/OpenJK/codeJK2/game/g_mem.cpp#L50) | [g_mem.c L35](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mem.c#L35) | [g_mem.cpp L49](../../references/OpenJK/code/game/g_mem.cpp#L49) | [g_mem.c L74](../../references/OpenJK/codemp/game/g_mem.c#L74) | - | different tokens |
| `G_KillBox` | [g_utils.cpp L891](../../references/OpenJK/codeJK2/game/g_utils.cpp#L891) | [g_utils.c L716](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L716) | [g_utils.cpp L1044](../../references/OpenJK/code/game/g_utils.cpp#L1044) | [g_utils.c L1166](../../references/OpenJK/codemp/game/g_utils.c#L1166) | - | different tokens |
| `G_ModelIndex` | [g_utils.cpp L96](../../references/OpenJK/codeJK2/game/g_utils.cpp#L96) | [g_utils.c L106](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L106) | [g_utils.cpp L95](../../references/OpenJK/code/game/g_utils.cpp#L95) | [g_utils.c L129](../../references/OpenJK/codemp/game/g_utils.c#L129) | - | different tokens |
| `G_PickTarget` | [g_utils.cpp L518](../../references/OpenJK/codeJK2/game/g_utils.cpp#L518) | [g_utils.c L256](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L256) | [g_utils.cpp L570](../../references/OpenJK/code/game/g_utils.cpp#L570) | [g_utils.c L530](../../references/OpenJK/codemp/game/g_utils.c#L530) | - | different tokens |
| `G_PlayEffect` | [g_utils.cpp L124](../../references/OpenJK/codeJK2/game/g_utils.cpp#L124), [g_utils.cpp L144](../../references/OpenJK/codeJK2/game/g_utils.cpp#L144), [g_utils.cpp L162](../../references/OpenJK/codeJK2/game/g_utils.cpp#L162), [g_utils.cpp L174](../../references/OpenJK/codeJK2/game/g_utils.cpp#L174), [g_utils.cpp L191](../../references/OpenJK/codeJK2/game/g_utils.cpp#L191), [g_utils.cpp L204](../../references/OpenJK/codeJK2/game/g_utils.cpp#L204), [g_utils.cpp L212](../../references/OpenJK/codeJK2/game/g_utils.cpp#L212), [g_utils.cpp L218](../../references/OpenJK/codeJK2/game/g_utils.cpp#L218), [g_utils.cpp L224](../../references/OpenJK/codeJK2/game/g_utils.cpp#L224) | [g_utils.c L794](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L794) | [g_utils.cpp L129](../../references/OpenJK/code/game/g_utils.cpp#L129), [g_utils.cpp L149](../../references/OpenJK/code/game/g_utils.cpp#L149), [g_utils.cpp L167](../../references/OpenJK/code/game/g_utils.cpp#L167), [g_utils.cpp L179](../../references/OpenJK/code/game/g_utils.cpp#L179), [g_utils.cpp L196](../../references/OpenJK/code/game/g_utils.cpp#L196), [g_utils.cpp L211](../../references/OpenJK/code/game/g_utils.cpp#L211), [g_utils.cpp L218](../../references/OpenJK/code/game/g_utils.cpp#L218), [g_utils.cpp L226](../../references/OpenJK/code/game/g_utils.cpp#L226), [g_utils.cpp L232](../../references/OpenJK/code/game/g_utils.cpp#L232) | [g_utils.c L1254](../../references/OpenJK/codemp/game/g_utils.c#L1254) | - | ambiguous |
| `G_PointInBounds` | [g_utils.cpp L1363](../../references/OpenJK/codeJK2/game/g_utils.cpp#L1363) | [g_utils.c L995](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L995) | [g_utils.cpp L1879](../../references/OpenJK/code/game/g_utils.cpp#L1879) | [g_utils.c L1853](../../references/OpenJK/codemp/game/g_utils.c#L1853) | - | different tokens |
| `G_RadiusList` | [g_utils.cpp L447](../../references/OpenJK/codeJK2/game/g_utils.cpp#L447) | [g_utils.c L184](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L184) | [g_utils.cpp L499](../../references/OpenJK/code/game/g_utils.cpp#L499) | [g_utils.c L273](../../references/OpenJK/codemp/game/g_utils.c#L273) | - | different tokens |
| `G_RunFrame` | [g_main.cpp L1255](../../references/OpenJK/codeJK2/game/g_main.cpp#L1255) | [g_main.c L1958](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_main.c#L1958) | [g_main.cpp L1900](../../references/OpenJK/code/game/g_main.cpp#L1900) | [g_main.c L2919](../../references/OpenJK/codemp/game/g_main.c#L2919) | - | different tokens |
| `G_RunThink` | [g_main.cpp L958](../../references/OpenJK/codeJK2/game/g_main.cpp#L958) | [g_main.c L1929](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_main.c#L1929) | [g_main.cpp L1062](../../references/OpenJK/code/game/g_main.cpp#L1062) | [g_main.c L2823](../../references/OpenJK/codemp/game/g_main.c#L2823) | - | different tokens |
| `G_SetAngles` | [g_utils.cpp L1411](../../references/OpenJK/codeJK2/game/g_utils.cpp#L1411) | [g_utils.c L1045](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L1045) | [g_utils.cpp L1927](../../references/OpenJK/code/game/g_utils.cpp#L1927) | [g_utils.c L1903](../../references/OpenJK/codemp/game/g_utils.c#L1903) | - | different tokens |
| `G_SetMovedir` | [g_utils.cpp L658](../../references/OpenJK/codeJK2/game/g_utils.cpp#L658) | [g_utils.c L392](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L392) | [g_utils.cpp L700](../../references/OpenJK/code/game/g_utils.cpp#L700) | [g_utils.c L687](../../references/OpenJK/codemp/game/g_utils.c#L687) | - | same tokens |
| `G_SetOrigin` | [g_utils.cpp L1055](../../references/OpenJK/codeJK2/game/g_utils.cpp#L1055) | [g_utils.c L1074](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L1074) | [g_utils.cpp L1212](../../references/OpenJK/code/game/g_utils.cpp#L1212) | [g_utils.c L1931](../../references/OpenJK/codemp/game/g_utils.c#L1931) | - | different tokens |
| `G_Sound` | [g_utils.cpp L1009](../../references/OpenJK/codeJK2/game/g_utils.cpp#L1009) | [g_utils.c L865](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L865) | [g_utils.cpp L1162](../../references/OpenJK/code/game/g_utils.cpp#L1162) | [g_utils.c L1349](../../references/OpenJK/codemp/game/g_utils.c#L1349) | - | different tokens |
| `G_SoundIndex` | [g_utils.cpp L100](../../references/OpenJK/codeJK2/game/g_utils.cpp#L100) | [g_utils.c L110](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L110) | [g_utils.cpp L99](../../references/OpenJK/code/game/g_utils.cpp#L99) | [g_utils.c L159](../../references/OpenJK/codemp/game/g_utils.c#L159) | - | different tokens |
| `G_Spawn` | [g_utils.cpp L730](../../references/OpenJK/codeJK2/game/g_utils.cpp#L730) | [g_utils.c L431](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L431) | [g_utils.cpp L772](../../references/OpenJK/code/game/g_utils.cpp#L772) | [g_utils.c L808](../../references/OpenJK/codemp/game/g_utils.c#L808) | - | different tokens |
| `G_SpawnItem` | [g_items.cpp L1028](../../references/OpenJK/codeJK2/game/g_items.cpp#L1028) | [g_items.c L2029](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_items.c#L2029) | [g_items.cpp L1354](../../references/OpenJK/code/game/g_items.cpp#L1354) | [g_items.c L3114](../../references/OpenJK/codemp/game/g_items.c#L3114) | - | different tokens |
| `G_TempEntity` | [g_utils.cpp L852](../../references/OpenJK/codeJK2/game/g_utils.cpp#L852) | [g_utils.c L625](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L625) | [g_utils.cpp L1005](../../references/OpenJK/code/game/g_utils.cpp#L1005) | [g_utils.c L1058](../../references/OpenJK/codemp/game/g_utils.c#L1058) | - | different tokens |
| `G_UseTargets` | [g_utils.cpp L590](../../references/OpenJK/codeJK2/game/g_utils.cpp#L590) | [g_utils.c L299](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L299) | [g_utils.cpp L659](../../references/OpenJK/code/game/g_utils.cpp#L659) | [g_utils.c L618](../../references/OpenJK/codemp/game/g_utils.c#L618) | - | different tokens |
| `G_WriteSessionData` | [g_session.cpp L217](../../references/OpenJK/codeJK2/game/g_session.cpp#L217) | [g_session.c L194](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_session.c#L194) | [g_session.cpp L233](../../references/OpenJK/code/game/g_session.cpp#L233) | [g_session.c L276](../../references/OpenJK/codemp/game/g_session.c#L276) | - | different tokens |
| `ICARUS_Init` | [g_ICARUS.cpp L128](../../references/OpenJK/codeJK2/game/g_ICARUS.cpp#L128) | - | - | [GameInterface.cpp L161](../../references/OpenJK/codemp/icarus/GameInterface.cpp#L161) | - | different tokens |
| `Parse` | [genericparser2.cpp L204](../../references/OpenJK/codeJK2/game/genericparser2.cpp#L204), [genericparser2.cpp L289](../../references/OpenJK/codeJK2/game/genericparser2.cpp#L289) | - | [genericparser2.cpp L205](../../references/OpenJK/code/game/genericparser2.cpp#L205), [genericparser2.cpp L290](../../references/OpenJK/code/game/genericparser2.cpp#L290) | - | [Camera.cpp L1779](../../src/game/Camera.cpp#L1779), [Anim_Blend.cpp L3130](../../src/game/anim/Anim_Blend.cpp#L3130), [Script_Program.cpp L543](../../src/game/script/Script_Program.cpp#L543), [Script_Program.cpp L587](../../src/game/script/Script_Program.cpp#L587), [Script_Program.cpp L631](../../src/game/script/Script_Program.cpp#L631), [Script_Program.cpp L678](../../src/game/script/Script_Program.cpp#L678), [Script_Program.cpp L720](../../src/game/script/Script_Program.cpp#L720), [Script_Program.cpp L760](../../src/game/script/Script_Program.cpp#L760) | ambiguous |
| `Pickup_Battery` | [g_items.cpp L228](../../references/OpenJK/codeJK2/game/g_items.cpp#L228) | - | [g_items.cpp L234](../../references/OpenJK/code/game/g_items.cpp#L234) | - | - | same tokens |
| `ReadLevel` | [g_savegame.cpp L1027](../../references/OpenJK/codeJK2/game/g_savegame.cpp#L1027) | - | [g_savegame.cpp L1290](../../references/OpenJK/code/game/g_savegame.cpp#L1290) | - | - | different tokens |
| `Svcmd_GameMem_f` | [g_mem.cpp L55](../../references/OpenJK/codeJK2/game/g_mem.cpp#L55) | [g_mem.c L39](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mem.c#L39) | [g_mem.cpp L54](../../references/OpenJK/code/game/g_mem.cpp#L54) | [g_mem.c L78](../../references/OpenJK/codemp/game/g_mem.c#L78) | - | different tokens |
| `TIMER_Done` | [G_Timer.cpp L376](../../references/OpenJK/codeJK2/game/G_Timer.cpp#L376) | - | [G_Timer.cpp L367](../../references/OpenJK/code/game/G_Timer.cpp#L367) | [g_timer.c L187](../../references/OpenJK/codemp/game/g_timer.c#L187) | - | different tokens |
| `TIMER_Set` | [G_Timer.cpp L340](../../references/OpenJK/codeJK2/game/G_Timer.cpp#L340) | - | [G_Timer.cpp L331](../../references/OpenJK/code/game/G_Timer.cpp#L331) | [g_timer.c L151](../../references/OpenJK/codemp/game/g_timer.c#L151) | - | different tokens |
| `TryUse` | [g_utils.cpp L1270](../../references/OpenJK/codeJK2/game/g_utils.cpp#L1270) | [g_utils.c L954](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L954) | [g_utils.cpp L1758](../../references/OpenJK/code/game/g_utils.cpp#L1758) | [g_utils.c L1594](../../references/OpenJK/codemp/game/g_utils.c#L1594) | - | different tokens |
| `ValidUseTarget` | [g_utils.cpp L1234](../../references/OpenJK/codeJK2/game/g_utils.cpp#L1234) | [g_utils.c L929](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L929) | [g_utils.cpp L1425](../../references/OpenJK/code/game/g_utils.cpp#L1425) | [g_utils.c L1429](../../references/OpenJK/codemp/game/g_utils.c#L1429) | - | different tokens |
| `WriteLevel` | [g_savegame.cpp L991](../../references/OpenJK/codeJK2/game/g_savegame.cpp#L991) | - | [g_savegame.cpp L1253](../../references/OpenJK/code/game/g_savegame.cpp#L1253) | - | - | different tokens |
| `vectoyaw` | [g_utils.cpp L675](../../references/OpenJK/codeJK2/game/g_utils.cpp#L675) | [bg_misc.c L1235](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_misc.c#L1235) | [g_utils.cpp L717](../../references/OpenJK/code/game/g_utils.cpp#L717) | [bg_misc.c L1688](../../references/OpenJK/codemp/game/bg_misc.c#L1688) | - | same tokens |
| `vtos` | [g_utils.cpp L633](../../references/OpenJK/codeJK2/game/g_utils.cpp#L633) | [g_utils.c L367](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L367) | [g_utils.cpp L675](../../references/OpenJK/code/game/g_utils.cpp#L675) | [g_utils.c L662](../../references/OpenJK/codemp/game/g_utils.c#L662), [cg_spawn.c L157](../../references/OpenJK/codemp/cgame/cg_spawn.c#L157) | - | ambiguous |
