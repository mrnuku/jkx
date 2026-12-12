# Outcast and JKX game lifecycle and timers

[Gameplay inventory](jkx-gameplay-inventory.md) · [SP evidence](jkx-sp-parity.md)

Source comparison against OpenJK 260c59c2. Read each row from the retail decision to the JKX owner. Runtime status is recorded separately.

| ID | Outcast SP | JKX | State and execution |
|---|---|---|---|
| S01 | [`G_RunFrame`](../../references/OpenJK/codeJK2/game/g_main.cpp#L1255), [`G_RunThink`](../../references/OpenJK/codeJK2/game/g_main.cpp#L958) | [`idGameLocal::RunFrame`](../../src/game/Game_local.cpp#L5286), [`idPlayer::Think`](../../src/game/Player.cpp#L13938) | level.time and gameLocal.time are simulation milliseconds. Q4 processes active entities and events. Global frame order matters for simultaneous blade contacts. |
| S02 | [`G_Spawn`](../../references/OpenJK/codeJK2/game/g_utils.cpp#L730), [`G_FreeEntity`](../../references/OpenJK/codeJK2/game/g_utils.cpp#L819) | [`idGameLocal::SpawnEntityDef`](../../src/game/Game_local.cpp#L7735), [`idGameLocal::UnregisterEntity`](../../src/game/Game_local.cpp#L7569) | Entity indices can be reused. Retain the spawn identity across a deferred action and validate it before using the target. |
| S03 | [`TIMER_Set`](../../references/OpenJK/codeJK2/game/G_Timer.cpp#L340), [`TIMER_Done`](../../references/OpenJK/codeJK2/game/G_Timer.cpp#L376) | [`jkxFloorStation::Event_Use`](../../src/game/jkx/entity/FloorStation.cpp#L49), [`jkxFloorStation::Event_Stop`](../../src/game/jkx/entity/FloorStation.cpp#L44) | A named timer deadline can be represented by an absolute spawn argument or a posted event. Repeated use cancels the pending sound stop without extending the transfer deadline. |
| S04 | [`WriteLevel`](../../references/OpenJK/codeJK2/game/g_savegame.cpp#L991), [`ReadLevel`](../../references/OpenJK/codeJK2/game/g_savegame.cpp#L1027) | [`idGameLocal::SaveGame`](../../src/game/Game_local.cpp#L1393), [`idGameLocal::InitFromSaveGame`](../../src/game/Game_local.cpp#L3306) | Q4 serializes objects and restores references. Script progress, active cameras and pending orders are part of the game state. Retail save bytes are outside the format contract. |
| S05 | [`G_WriteSessionData`](../../references/OpenJK/codeJK2/game/g_session.cpp#L217) | [`idPlayer::SavePersistantInfo`](../../src/game/Player.cpp#L4377), [`idPlayer::RestorePersistantInfo`](../../src/game/Player.cpp#L4434) | Map travel uses a persistent dictionary. Per-level transient selections must be cleared independently of inventory. |

## Limits and verification

Native file, allocator and network services remain Q4 responsibilities. A successful map spawn does not verify restored pending events, campaign travel or a mid-lock reload. Test those paths separately.

## Additional responsibility checks

These are source comparisons. An entry naming a native service identifies where execution occurs. It does not qualify every caller or asset.

| ID | Outcast | JKX or SDK | Decision and limits |
|---|---|---|---|
| SX01 | [`CGenericParser2::Parse`](../../references/OpenJK/codeJK2/game/genericparser2.cpp#L289), [`G_Alloc`](../../references/OpenJK/codeJK2/game/g_mem.cpp#L39) | [`entityView_t::Parse`](../../src/tools/q3converter/Q3Entities.cpp#L112) | Native service boundary. Entity parsing operates on BSP key/value text. The retail generic parser accepts nested groups, so this is not a replacement for all its consumers. Game allocation follows idTech 4. |
| SX02 | [`ICARUS_Init`](../../references/OpenJK/codeJK2/game/g_ICARUS.cpp#L128), [`ReadLevel`](../../references/OpenJK/codeJK2/game/g_savegame.cpp#L1027) | [`idProgram::Restore`](../../src/game/script/Script_Program.cpp#L2539), [`idThread::Restore`](../../src/game/script/Script_Thread.cpp#L517) | Native program and thread restoration. A script checksum mismatch reports a restart with persistent player data. A resumed pending task requires compatible bytecode and a restored owner. |
| SX03 | [`G_SpawnItem`](../../references/OpenJK/codeJK2/game/g_items.cpp#L1028), [`Pickup_Battery`](../../references/OpenJK/codeJK2/game/g_items.cpp#L228) | [`idItem::Spawn`](../../src/game/Item.cpp#L684), [`idItem::GiveToPlayer`](../../src/game/Item.cpp#L898) | For cargo_battery and rack_energy variants, a missing usable trace hull selects a 15-unit pickup radius. A full JKX battery rejects pickup. Otherwise charge caps at 2500 and the HUD deadline advances 3000 ms. Source review only. |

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
## Four-way source candidates

Exact leaf names from cited retail definitions and subsystem entry points. The JKX column includes resident SDK definitions. A dash means no same-name hit. Read the ownership findings above for split functions. All candidates remain unresolved unless reviewed explicitly. See [mode findings](jkx-mp-parity.md).

| Function | JK2SP | JK2MP | JK3SP | JK3MP | JKX / SDK |
|---|---|---|---|---|---|
| `G_Alloc` | [g_mem.cpp L39](../../references/OpenJK/codeJK2/game/g_mem.cpp#L39) | [g_mem.c L16](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mem.c#L16) | [g_mem.cpp L38](../../references/OpenJK/code/game/g_mem.cpp#L38) | [g_mem.c L50](../../references/OpenJK/codemp/game/g_mem.c#L50) | - |
| `G_FreeEntity` | [g_utils.cpp L819](../../references/OpenJK/codeJK2/game/g_utils.cpp#L819) | [g_utils.c L550](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L550) | [g_utils.cpp L865](../../references/OpenJK/code/game/g_utils.cpp#L865) | [g_utils.c L936](../../references/OpenJK/codemp/game/g_utils.c#L936) | - |
| `G_RunFrame` | [g_main.cpp L1255](../../references/OpenJK/codeJK2/game/g_main.cpp#L1255) | [g_main.c L1958](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_main.c#L1958) | [g_main.cpp L1900](../../references/OpenJK/code/game/g_main.cpp#L1900) | [g_main.c L2919](../../references/OpenJK/codemp/game/g_main.c#L2919) | - |
| `G_RunThink` | [g_main.cpp L958](../../references/OpenJK/codeJK2/game/g_main.cpp#L958) | [g_main.c L1929](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_main.c#L1929) | [g_main.cpp L1062](../../references/OpenJK/code/game/g_main.cpp#L1062) | [g_main.c L2823](../../references/OpenJK/codemp/game/g_main.c#L2823) | - |
| `G_Spawn` | [g_utils.cpp L730](../../references/OpenJK/codeJK2/game/g_utils.cpp#L730) | [g_utils.c L431](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L431) | [g_utils.cpp L772](../../references/OpenJK/code/game/g_utils.cpp#L772) | [g_utils.c L808](../../references/OpenJK/codemp/game/g_utils.c#L808) | - |
| `G_SpawnItem` | [g_items.cpp L1028](../../references/OpenJK/codeJK2/game/g_items.cpp#L1028) | [g_items.c L2029](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_items.c#L2029) | [g_items.cpp L1354](../../references/OpenJK/code/game/g_items.cpp#L1354) | [g_items.c L3114](../../references/OpenJK/codemp/game/g_items.c#L3114) | - |
| `G_WriteSessionData` | [g_session.cpp L217](../../references/OpenJK/codeJK2/game/g_session.cpp#L217) | [g_session.c L194](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_session.c#L194) | [g_session.cpp L233](../../references/OpenJK/code/game/g_session.cpp#L233) | [g_session.c L276](../../references/OpenJK/codemp/game/g_session.c#L276) | - |
| `ICARUS_Init` | [g_ICARUS.cpp L128](../../references/OpenJK/codeJK2/game/g_ICARUS.cpp#L128) | - | - | [GameInterface.cpp L161](../../references/OpenJK/codemp/icarus/GameInterface.cpp#L161) | - |
| `Parse` | [genericparser2.cpp L204](../../references/OpenJK/codeJK2/game/genericparser2.cpp#L204), [genericparser2.cpp L289](../../references/OpenJK/codeJK2/game/genericparser2.cpp#L289) | - | [genericparser2.cpp L205](../../references/OpenJK/code/game/genericparser2.cpp#L205), [genericparser2.cpp L290](../../references/OpenJK/code/game/genericparser2.cpp#L290) | - | [Camera.cpp L1779](../../src/game/Camera.cpp#L1779), [Anim_Blend.cpp L3130](../../src/game/anim/Anim_Blend.cpp#L3130), [Script_Program.cpp L543](../../src/game/script/Script_Program.cpp#L543), [Script_Program.cpp L587](../../src/game/script/Script_Program.cpp#L587), [Script_Program.cpp L631](../../src/game/script/Script_Program.cpp#L631), [Script_Program.cpp L678](../../src/game/script/Script_Program.cpp#L678), [Script_Program.cpp L720](../../src/game/script/Script_Program.cpp#L720), [Script_Program.cpp L760](../../src/game/script/Script_Program.cpp#L760) |
| `Pickup_Battery` | [g_items.cpp L228](../../references/OpenJK/codeJK2/game/g_items.cpp#L228) | - | [g_items.cpp L234](../../references/OpenJK/code/game/g_items.cpp#L234) | - | - |
| `ReadLevel` | [g_savegame.cpp L1027](../../references/OpenJK/codeJK2/game/g_savegame.cpp#L1027) | - | [g_savegame.cpp L1290](../../references/OpenJK/code/game/g_savegame.cpp#L1290) | - | - |
| `TIMER_Done` | [G_Timer.cpp L376](../../references/OpenJK/codeJK2/game/G_Timer.cpp#L376) | - | [G_Timer.cpp L367](../../references/OpenJK/code/game/G_Timer.cpp#L367) | [g_timer.c L187](../../references/OpenJK/codemp/game/g_timer.c#L187) | - |
| `TIMER_Set` | [G_Timer.cpp L340](../../references/OpenJK/codeJK2/game/G_Timer.cpp#L340) | - | [G_Timer.cpp L331](../../references/OpenJK/code/game/G_Timer.cpp#L331) | [g_timer.c L151](../../references/OpenJK/codemp/game/g_timer.c#L151) | - |
| `WriteLevel` | [g_savegame.cpp L991](../../references/OpenJK/codeJK2/game/g_savegame.cpp#L991) | - | [g_savegame.cpp L1253](../../references/OpenJK/code/game/g_savegame.cpp#L1253) | - | - |
