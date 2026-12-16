# Outcast and JKX game lifecycle and timers

## Meshless MP declarations

The first native Pit MP connection reached LoadAnimationLibrary with a null mesh on both peers (JKX Release RVA 0x3C4E0B). MP accepts meshless declarations. Restrict library binding to actual meshes. The next join passed that point and exposed the separate missing neck joint on the player.

## Multiplayer prediction ownership

MP state belongs to the network player lifetime. Reset at spawn and discard stale presentation on disconnect. Keep SP save layout independent. Academy mount state and extra saber slots need explicit snapshot coverage before sharing the JK2MP payload.

[Gameplay inventory](jkx-sourcemap.md#subsystems) · [SP evidence](jkx-sp-sourcemap.md)

Source comparison against OpenJK 260c59c2. Read each row from the retail decision to the JKX owner. Runtime status is recorded separately.

| ID | Outcast SP | JKX | State and execution |
|---|---|---|---|
| S01 | [`G_RunFrame`](../../references/OpenJK/codeJK2/game/g_main.cpp#L1255), [`G_RunThink`](../../references/OpenJK/codeJK2/game/g_main.cpp#L958) | [`idGameLocal::RunFrame`](../../src/game/Game_local.cpp "idGameLocal::RunFrame"), [`idPlayer::Think`](../../src/game/Player.cpp "idPlayer::Think") | level.time and gameLocal.time are simulation milliseconds. Q4 processes active entities and events. Global frame order matters for simultaneous blade contacts. |
| S02 | [`G_Spawn`](../../references/OpenJK/codeJK2/game/g_utils.cpp#L730), [`G_FreeEntity`](../../references/OpenJK/codeJK2/game/g_utils.cpp#L819) | [`idGameLocal::SpawnEntityDef`](../../src/game/Game_local.cpp), [`idGameLocal::UnregisterEntity`](../../src/game/Game_local.cpp "idGameLocal::UnregisterEntity") | Entity indices can be reused. Retain the spawn identity across a deferred action and validate it before using the target. |
| S03 | [`TIMER_Set`](../../references/OpenJK/codeJK2/game/G_Timer.cpp#L340), [`TIMER_Done`](../../references/OpenJK/codeJK2/game/G_Timer.cpp#L376) | [`jkxFloorStation::Event_Use`](../../src/game/jkx/entity/FloorStation.cpp "jkxFloorStation::Event_Use"), [`jkxFloorStation::Event_Stop`](../../src/game/jkx/entity/FloorStation.cpp "jkxFloorStation::Event_Stop") | A named timer deadline can be represented by an absolute spawn argument or a posted event. Repeated use cancels the pending sound stop without extending the transfer deadline. |
| S04 | [`WriteLevel`](../../references/OpenJK/codeJK2/game/g_savegame.cpp#L991), [`ReadLevel`](../../references/OpenJK/codeJK2/game/g_savegame.cpp#L1027) | [`idGameLocal::SaveGame`](../../src/game/Game_local.cpp "idGameLocal::SaveGame"), [`idGameLocal::InitFromSaveGame`](../../src/game/Game_local.cpp "idGameLocal::InitFromSaveGame") | Q4 serializes objects and restores references. Script progress, active cameras and pending orders are part of the game state. Retail save bytes are outside the format contract. |
| S05 | [`G_WriteSessionData`](../../references/OpenJK/codeJK2/game/g_session.cpp#L217) | [`idPlayer::SavePersistantInfo`](../../src/game/Player.cpp "idPlayer::SavePersistantInfo"), [`idPlayer::RestorePersistantInfo`](../../src/game/Player.cpp "idPlayer::RestorePersistantInfo") | Map travel uses a persistent dictionary. Per-level transient selections must be cleared independently of inventory. |

## Limits and verification

Native file, allocator and network services remain Q4 responsibilities. A successful map spawn does not verify restored pending events, campaign travel or a mid-lock reload. Test those paths separately.

## Additional responsibility checks

These are source comparisons. An entry naming a native service identifies where execution occurs. It does not qualify every caller or asset.

| ID | Outcast | JKX or SDK | Decision and limits |
|---|---|---|---|
| SX01 | [`CGenericParser2::Parse`](../../references/OpenJK/codeJK2/game/genericparser2.cpp#L289), [`G_Alloc`](../../references/OpenJK/codeJK2/game/g_mem.cpp#L39) | [`entityView_t::Parse`](../../src/tools/q3converter/Q3Entities.cpp "entityView_t::Parse") | Native service boundary. Entity parsing operates on BSP key/value text. The retail generic parser accepts nested groups, so this is not a replacement for all its consumers. Game allocation follows idTech 4. |
| SX02 | [`ICARUS_Init`](../../references/OpenJK/codeJK2/game/g_ICARUS.cpp#L128), [`ReadLevel`](../../references/OpenJK/codeJK2/game/g_savegame.cpp#L1027) | [`idProgram::Restore`](../../src/game/script/Script_Program.cpp "idProgram::Restore"), [`idThread::Restore`](../../src/game/script/Script_Thread.cpp "idThread::Restore") | Native program and thread restoration. A script checksum mismatch reports a restart with persistent player data. A resumed pending task requires compatible bytecode and a restored owner. |
| SX03 | [`G_SpawnItem`](../../references/OpenJK/codeJK2/game/g_items.cpp#L1028), [`Pickup_Battery`](../../references/OpenJK/codeJK2/game/g_items.cpp#L228) | [`idItem::Spawn`](../../src/game/Item.cpp "idItem::Spawn"), [`idItem::GiveToPlayer`](../../src/game/Item.cpp "idItem::GiveToPlayer") | For cargo_battery and rack_energy variants, a missing usable trace hull selects a 15-unit pickup radius. A full JKX battery rejects pickup. Otherwise charge caps at 2500 and the HUD deadline advances 3000 ms. Source review only. |

## Academy comparison

Outcast [`G_RunFrame`](../../references/OpenJK/codeJK2/game/g_main.cpp#L1255) and Academy [`G_RunFrame`](../../references/OpenJK/code/game/g_main.cpp#L1900). Native execution. The active mission supplies script context. Q4 schedules entities and threads. Source review only.

Mission identity is read before script initialization. Actor spawn arguments override it. Equipped weapons consult the owner and projectiles capture the launch title. Layout 0x4a4b5815 records title before alert, squad and object state. Earlier saves are incompatible and remain on disk. A title mismatch invalidates carried player data on map change. Release and five JKX fixtures passed.

### Mission lifetime · 2026-12-12

[Single-process fixture](../../tools/tests/jkx_title_runtime.py) with --switch checked Kejim Post → Yavin1 → Yavin1 reload → Pit → Pit2. The restored player and both duelists retained effective titles. The two Pit maps selected the Outcast player model again. This verifies map selection, restored actor identities and the player binding. It does not check every inventory slot, global script variable, Force rank or UI timer. The previous JKX save layout is incompatible.

### Yavin dependency audit · 2026-12-12

The native map transition must resolve end_level to jk3/yavin1b and preserve Academy progression. The next retail exit points to academy1. Check mission-local signals and script globals at both fresh load and restore. [Source evidence](jkx-sp-sourcemap.md#academy-mission-dependencies). Runtime pending.

Academy navigation uses the [native AAS capacity correction](jkx-sp-sourcemap.md#academy-navigation--2026-12-12). The serialized text syntax is unchanged. Wider in-memory records require matching game and engine binaries.

**2026-12-12 · Startup campaign requests.** `idSessionLocal::ExecuteMapChange` now stops settling at a pending JKX movie command and dispatches it after map and sound initialization. A live `jk3/yavin1` run requested `jk3_jk0101_sw` at game time 16 ms. The grid publisher rejects sessions which leave the requested scene.

**2026-12-12 · Grid publication.** A title-switch check found that Yavin1b’s published grid pair was absent despite a receipt. A forced bake removes files for the currently loaded world, including after an automatic transition. The isolated campaign helper now requires an empty destination, omits `force` and rejects a different map in the session log. `convert_yavin.py restore-grid` requires a matching published map, script, proc, collision and AAS and two missing owned grid files.

## Four-way source candidates

Generate the [local source and ownership tables](jkx-sourcemap.md#reproduction) for this subsystem. Name matches require semantic review.

Academy SP character configuration is a validated selection of model, three parts, byte tint, voice and sex. UsesAcademyCharacter requires an opted-in JK3SP actor. Neither MP snapshot layout nor the actor title derives from the model. Selection is staged before the spawn hook is enabled.

JK3SP stores char_model, char_head, char_torso, char_legs and char_color in existing spawn and campaign dictionaries. Save restoration keeps the actor identity. The Yavin intro_skip fixture changes the family default before the transition and checks both newly spawned roles. No added save fields or MP wire payload.

Movement samples the effective actor variant and native walkable support in idPlayer::Move. Only JK2SP and JK3SP enter the campaign branch. MP continues through its own simulation. The transient sample is reconstructed each tick and adds no save or wire fields.

Academy acrobatic state persists via idEntity::Save and Restore (spawnArgs) with Q4 physics and animator records. ResetMovementJK3 clears transient poses and contact on Init, death, cinematic takeover, teleport and live model replacement. No new save fields or MP payload. Mid-flight continuity requires a live reload check.

[Academy arsenal baseline](jkx-weapon-source-inventory.md#academy-arsenal-baseline). Map transitions must retain campaign equipment and ammo only within the same campaign. MP snapshot indices remain independent.

See [mobile vehicle ownership and outstanding dependencies](jkx-vehicle-source-inventory.md#state-and-consumers).

### Academy runtime ownership

[RunFrame](../../src/game/Game_local.cpp "idGameLocal::RunFrame") dispatches simulation and events for both campaigns. [SavePersistantInfo](../../src/game/Player.cpp "idPlayer::SavePersistantInfo") copies inventory and selected slots. The Academy character dictionary additionally requires an Academy player in an Academy campaign. The earlier title-switch fixture covers its recorded route. It does not certify every transient HUD selection on travel.

## Outcast multiplayer reconciliation

Raven G_RunFrame visits entities and dispatches due G_RunThink callbacks. [RunFrame](../../src/game/Game_local.cpp "idGameLocal::RunFrame") advances the active list and services events. This credits dispatch across both MP titles without assuming identical callback order.

Raven G_Spawn and G_FreeEntity recycle slots. [RegisterEntity](../../src/game/Game_local.cpp "idGameLocal::RegisterEntity") assigns a spawn generation. The [idEntityPtr lookup](../../src/game/Game_local.h) checks it before resolving a reference. Raw client numbers do not have this guarantee. G_WriteSessionData concerns match membership, so it provides no evidence for the campaign inventory travel row.

## Outcast single-player reconciliation

S05 separates travel inventory from selection display. [Init](../../src/game/Player.cpp "idPlayer::Init") clears classicSelector and weaponSwitchTime, independent of the persistent campaign dictionary. A restored world signal belongs to a saved level, not that dictionary. Callback completion across every task type still requires separate evidence. Source review only.
