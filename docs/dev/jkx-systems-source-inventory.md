# Outcast and JKX game lifecycle and timers

## XC11 campaign settings

The JKX game module built from the b78f44398 gameplay sources ran on Vulkan with the isolated campaign-world-mode-fixture profile. Run `python tools/tests/jkx_campaign_settings.py --q4 <Q4> --restore` against the staged Kejim Post, Yavin1b and Pit maps.

Both campaigns saved and reloaded before the first settings change. Gravity stayed read-only at 800, speed was 250 and skill was 2. Outcast retained 1.25 and 1.5 saber multipliers with manual blocking and aiming. Academy initially saw the defaults. It retained 0.75 and 0.875 with automatic blocking and aiming after the return through Kejim. The realistic-combat flags stayed independent. Archive checks covered skill, the inactive Outcast preferences, omitted speed and gravity and the absence of archived Academy saber values. After cvar restart and process restart, Pit recovered the exported Outcast preferences. This checks registration and persistence on this build. Raw registration defaults, controller hardware and arena replication require separate evidence.

## XC3 settings and client state

Pinned 85f5846 and d71d53e8 G_InitCvars register the five saber controls as archived in Outcast and cheats in Academy. OpenJK changed some flags and the realistic combat name. BeginCampaignCvars now protects the inactive archive during cvar_restart. An Outcast edit, including a return to a default value, no longer replaces an Academy session value. First entry from Outcast uses Academy defaults. Both campaigns archive skill and only Academy protects it from cvar_restart. Both retail newgame.menu files select 1 on entry. The shared Q4 g_skill declaration still resets to 1 instead of the raw g_spskill registration default 0. Keep native explicit menu, console and save choices intact. The direct reset difference is separate from the archive and protection policy.

Arena registration was compared with the tracked rows in both G_RegisterCvars tables. A direct-name check found 29 of 34 Outcast and 56 of 69 Academy tracked declarations. Each game maps five native rules for frag, time and capture limits, friendly fire and gravity. Academy also uses idModeCVar for g_debugMelee and g_stepSlideFix. Omit the debug-only g_disableServerG2 to obtain 68 release rows. Five lack consumers. The four Academy trace cvars use saberTraceCheat (server info plus server cheat). The changed rules use transient g_inactivity in both games and transient g_dismember in Outcast. Outcast g_ff_objectives retains NORESET without Academy's cheat requirement. The stored inactive preferences cannot override an explicit startup value. Map-latched changes still use the published dictionary.

Academy G_UpdateCvars has five notices without equivalent JKX consumers. Keep the existing public allowlist. Check one final notice per changed value after registration, no startup notice and no Outcast notice when these dependencies land.

| Setting | Required consumer and check |
|---|---|
| d_perPlayerGhoul2 | Server model collision. Compare the shared Kyle rig and per-player rigs on the same trace. |
| d_projectileGhoul2Collision | Missile sweeps against posed surfaces. LocateBlasterImpact classifies an existing hit and cannot reject it before impact. |
| g_g2TraceLod | Select collision geometry for shots, saber, kicks and grabs. Compare a limb hit across detail levels. |
| g_slowmoDuelEnd | g_combat and G_RunFrame need a synchronized match clock for the duel finish ramp and respawn guard. Game_local keeps MP ticks fixed. |
| RMG | SP_terrain must register generated terrain and feed waypoint reach checks. The release uses a larger radius. OpenJK's SP_terrain just frees the entity. |

XC11 retains the isolated campaign settings fixture, explicit defaults, save restore, pending map edits, arena reconnect and cvar_restart.

## XC1 closure checks

The pinned Academy registration table contains 70 textual matches for the change flag pattern. Exclude the debug server G2 switch and the short Power Duel initializer. Comparing the remaining 68 with ServerSettings.inl leaves five names to review individually. Check d_perPlayerGhoul2, d_projectileGhoul2Collision, g_g2TraceLod, g_slowmoDuelEnd and RMG against their consumers before adding notices. Preserve the Outcast notice order. See the [decision register](jkx-sourcemap-qualification.md#xc1-decision-register).

## L7 upstream boundaries

The 0.16 merge (8bef00b4c) checks the free entity index before reading
the slot and rejects invalid map votes before storing the map token.
Both arenas still pass accepted frames to the same consumers. The base
snapshot reader flags a wrong live weapon class and the network layer
rejects overflow and slot mismatches. Keep those checks under native
Q4 ownership. A base-reader error does not establish that derived
player decoding stops immediately. The MP snapshot owner should test
that case separately with a wrong-class reference and a truncated tail.
These are source findings. The arena fixtures exercised valid packets.

## Local frame and collision discovery

In both SP trees at OpenJK `260c59c2`, `CG_DrawActiveFrame` calls `CG_BuildSolidList` and `CG_PredictPlayerState`. The latter always takes the `CG_InterpolatePlayerState(qtrue)` return before command replay. Q4's [RunFrame](../../src/game/Game_local.cpp "idGameLocal::RunFrame") supplies local simulation directly. Interpolation also samples local angles and guards teleport boundaries. Those details remain under `systems.client-frame` for separate comparison. MP prediction still owns replay. Both SP `Pmove` bodies also adjust attack input and respawn flags. Academy clears the bumped flag and handles vehicle commands. Keep that broader dispatch unresolved.

The SP camera calls `CG_Trace` and `CG_ClipMoveToEntities` against world and moving solids. [OffsetThirdPersonView](../../src/game/Player.cpp "idPlayer::OffsetThirdPersonView") reaches Q4's clip world via `TraceBounds`. [GetTraceClipModels](../../src/game/physics/Clip.cpp "idClip::GetTraceClipModels") collects linked candidates for [TranslationTrm](../../src/game/physics/Clip.cpp "idClip::TranslationTrm"). These inherited operations replace building a snapshot list and clipping against each entity. Retail samples interpolated movers. Q4 uses current clip transforms. Trigger masks and camera policy remain caller decisions.

Outcast combines point contents from the map and brush models. Academy defines `USE_SV_PNT_CONTENTS` as 1, so only the first definition delegates to `gi.pointcontents`. [Contents](../../src/game/physics/Clip.cpp "idClip::Contents") provides the query via `idGameLocal::Contents`. The SDK already owned all three operations at `9453fe45b`. Subsequent filtering and fast paths do not establish matching view or water effects.

Both SP `AddScore` functions update a client's persistent score. Death handling and `target_score` call them, and NPC diagnostics read the score. Track `combat.campaign-score` as a proposal pending consumer review. MP scoring cannot settle that question. This is a source review only.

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
| S03 | [`shield_power_converter_use`](../../references/OpenJK/codeJK2/game/g_misc.cpp#L1845), [`ammo_power_converter_use`](../../references/OpenJK/codeJK2/game/g_misc.cpp#L2031), [`poll_converter`](../../references/OpenJK/codeJK2/game/g_misc.cpp#L2019) | [`jkxFloorStation::Event_Use`](../../src/game/jkx/entity/FloorStation.cpp "jkxFloorStation::Event_Use"), [`jkxFloorStation::Event_Stop`](../../src/game/jkx/entity/FloorStation.cpp "jkxFloorStation::Event_Stop") | The transfer gate uses setTime. The loop stop uses nextthink. Repeated use cancels the pending sound stop without extending the transfer deadline. |
| S04 | [`WriteLevel`](../../references/OpenJK/codeJK2/game/g_savegame.cpp#L991), [`ReadLevel`](../../references/OpenJK/codeJK2/game/g_savegame.cpp#L1027) | [`idGameLocal::SaveGame`](../../src/game/Game_local.cpp "idGameLocal::SaveGame"), [`idGameLocal::InitFromSaveGame`](../../src/game/Game_local.cpp "idGameLocal::InitFromSaveGame") | Q4 serializes objects and restores references. Script progress, active cameras and pending orders are part of the game state. Retail save bytes are outside the format contract. |
| S05 | [`Player_RestoreFromPrevLevel`](../../references/OpenJK/codeJK2/game/g_client.cpp#L689), [`G_WriteSessionData`](../../references/OpenJK/codeJK2/game/g_session.cpp#L217) | [`idPlayer::SavePersistantInfo`](../../src/game/Player.cpp "idPlayer::SavePersistantInfo"), [`idPlayer::RestorePersistantInfo`](../../src/game/Player.cpp "idPlayer::RestorePersistantInfo") | Map travel uses a persistent dictionary. Per-level transient selections must be cleared independently of inventory. |

## Limits and verification

Native file, allocator and network services remain Q4 responsibilities. A successful map spawn does not verify restored pending events, campaign travel or a mid-lock reload. Test those paths separately.

## Additional responsibility checks

These are source comparisons. An entry naming a native service identifies where execution occurs. It does not qualify every caller or asset.

| ID | Outcast | JKX or SDK | Decision and limits |
|---|---|---|---|
| SX01 | [`G_ParseSpawnVars`](../../references/OpenJK/codeJK2/game/g_spawn.cpp#L991), [`CGenericParser2::Parse`](../../references/OpenJK/codeJK2/game/genericparser2.cpp#L289), [`G_Alloc`](../../references/OpenJK/codeJK2/game/g_mem.cpp#L39) | [`entityView_t::Parse`](../../src/tools/q3converter/Q3Entities.cpp "entityView_t::Parse") | Native service boundary. Entity parsing operates on BSP key/value text. The retail generic parser accepts nested groups, so this is not a replacement for all its consumers. Game allocation follows idTech 4. |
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

## Systems frame

Four-way source consolidation, 2026-12-17. All systems entries below compare Jedi-Outcast@85f5846 (code and CODE-mp), Jedi-Academy@d71d53e (code and codemp), OpenJK@260c59c2 (codeJK2, code and codemp) and openQ4@9453fe45b. JK2MP uses Raven directly. The schema 4 mappings use indexed working definitions for navigation. The original line references here refer to the pins. These are source findings, with no new gameplay runs.

S01 covers the entity tick and queued callbacks. In game/g_main, Raven G_RunFrame and G_RunThink start at 1223/936, 1958/1929, 2002/1055 and 3659/3566 in JK2SP, JK2MP, JK3SP and JK3MP respectively. The frame advances level.time in simulation milliseconds. Expired temporary entities can disappear before normal dispatch. A positive nextthink due at or before level.time is cleared before calling the handler, allowing the handler to reschedule itself. A future deadline skips the handler.

Both SP games still service non-NPC scripts on surviving entities. The original flier_child crash note explains the lifetime check following dispatch. Academy uses an ICARUS ID and suppresses this update while connected. OpenJK removes that connection test. JK2MP returns early without this script pass and errors on a due null callback. JK3MP can maintain a surviving entity's tasks even without a due callback. OpenJK additionally saves and restores NPC globals around that maintenance.

Q4 already owns the active list, cinematic filtering, competitive freeze and event service. [RunFrame](../../src/game/Game_local.cpp "idGameLocal::RunFrame") resolves JKX saber contacts before the event pump. Keep the queue and its pause rebasing. A same-frame removal or repost can change relative order versus retail. Test that boundary with two interacting callbacks before claiming exact ordering. A tick alone establishes no script completion guarantee.

## Systems lifetime

S02 covers a reference crossing slot reuse. Raven game/g_utils G_Spawn and G_FreeEntity start at 710/799, 431/550, 810/915 and 813/995 in the same order. First-pass reuse excludes slots freed less than 1000 ms ago after the initial allocation burst. SP tests freetime against 2000, MP against level.startTime + 2000. Exhaustion relaxes the delay. Academy MP reserves vehicle slots. The Academy SP release can free disposable entities and retry before failing. OpenJK removes that retry and changes speeder cleanup. Neither change establishes an equivalent Q4 allocation order.

[RegisterEntity](../../src/game/Game_local.cpp "idGameLocal::RegisterEntity") assigns a generation. [UnregisterEntity](../../src/game/Game_local.cpp "idGameLocal::UnregisterEntity") invalidates it and can move the free cursor backward immediately. [GetEntity](../../src/game/Game_local.h "idEntityPtr<type>::GetEntity") checks the generation before returning the occupant. Keep this native guarantee. A bare slot saved by a deferred consumer can still designate a replacement. A focused check should retire A, place B in the same slot and compare the old handle with the raw slot. No new reuse delay is warranted.

## Systems client-frame

CX08 applies to both multiplayer clients too. The earlier campaign-only exclusion missed cgame/cg_view CG_DrawActiveFrame, cg_snapshot CG_TransitionSnapshot and cg_predict CG_Trace. Original trace/transition lines are 134/100, 130/113, 162/105 and 371/158. The frame takes serverTime, processes snapshots and draws the scene. The general cgi_Milliseconds syscall does not set cg.time. Transition processes server commands before entity changes. CG_Trace tests the world and clips against solid entities using the supplied skip number and mask. OpenJK removes SP profiling code and switches Academy MP to the trap interface. Its desktop client uses cg.time where the Academy release uses cg->time.

[OffsetThirdPersonView](../../src/game/Player.cpp "idPlayer::OffsetThirdPersonView") traces a camera box in the subject's clip world. [GetPresentationTimeMsec](../../src/game/Game_local.cpp "idGameLocal::GetPresentationTimeMsec") selects simulation time for paused SP and demo playback, otherwise the native interpolated clock. SP reads the simulated world directly. MP [ClientReadSnapshot](../../src/game/Game_network.cpp "idGameLocal::ClientReadSnapshot") relinks stale physics and reads entity state before [ClientPrediction](../../src/game/Game_network.cpp "idGameLocal::ClientPrediction") visits eligible entities. Keep the native pipeline. A camera moving behind a door during a snapshot correction and a paused SP view are separate checks. No prediction balance or packet-format credit follows.

The inventory now follows C++ reference declarators. [GetPersistentPlayerInfo](../../src/game/Game_local.cpp "idGameLocal::GetPersistentPlayerInfo") returns a dictionary reference. The previous index skipped this definition. Counting the recovered symbols confers no behavioral credit.

## Systems station-stop

S03 corrects the earlier timer analogy. The SP floor units reach shield_power_converter_use and ammo_power_converter_use, then poll_converter (game/g_misc.cpp, Outcast 1820/2006/1994 and Academy 2163/2519/2507). Neither calls TIMER_Set or TIMER_Done. The strict setTime < level.time gate controls transfer every 100 ms. Empty or full responses add 1000 ms to avoid overlapping sounds. Independently, every held use with a live loop replaces nextthink with level.time + 500. When the loop ends, the callback and deadline are cleared. OpenJK retains this split.

[Event_Use](../../src/game/jkx/entity/FloorStation.cpp "jkxFloorStation::Event_Use") and [Event_Stop](../../src/game/jkx/entity/FloorStation.cpp "jkxFloorStation::Event_Stop") implement the two deadlines for Outcast. [Spawn](../../src/game/jkx/entity/FloorStation.cpp "jkxFloorStation::Spawn") rejects Academy and MP. The Academy source pair documents the common rule and its unreachable target. Academy SP therefore lacks the loop on authored stations. Check use at 500, 600 and 601 ms with charge left. The middle use must postpone the stop without granting a packet. Repeat through depletion and check that no late callback silences a new activation.

Outcast MP game/g_misc.c 749/945 sets fly_sound_debounce_time 50 ms ahead on transfer. Its check_recharge at 707 polls the deadline and replenishes stock. Academy MP 1005/1528 uses 500 ms. At 951 it also checks the activator and BUTTON_USE, withholds recharge during use and publishes the remaining stock. OpenJK reads level.gametype in the shield branch. These are reachable source duties despite the missing Outcast MP named timer service. Neither has a JKX MP recharge owner. Test early release and uninterrupted use with two users before sharing any MP policy. Keep transfer amounts in world.shield-station.

## Systems save

S04 covers game/g_savegame.cpp WriteLevel/ReadLevel and WriteGEntities/ReadGEntities at 931/961 and 627/718 in Outcast, 1050/1081 and 708/798 in Academy. Ordinary saves include the client and level locals before objectives, effects and entities. Entity timers precede the full ICARUS payload and its marker. Autosaves take a narrower path. Outcast ICARUS_Init at game/g_ICARUS.cpp 106 constructs the session interpreter. It cannot restore a waiting task by itself. Academy uses IIcarusInterface. Raven's Academy transition reader explicitly questions the objective chunk order and asserts. OpenJK changes the read order and chunk helpers. Do not copy that old branch into Q4.

[SaveGame](../../src/game/Game_local.cpp "idGameLocal::SaveGame") records the JKX layout and title, collects objects including threads and serializes the event queue. [InitFromSaveGame](../../src/game/Game_local.cpp "idGameLocal::InitFromSaveGame") checks the layout before decoding campaign state, creates the graph, restores events and objects, then checks skip ownership. [Runner state](../../src/game/jkx/common/script/ScriptRunner.cpp "jkxScriptRunner::Restore") includes count, nextUseTime, pending and script selection. The posted event owns the delayed invocation and activator. Reposting on restore risks double execution. A save during a delayed use, a nested wait and cancellation before reload still need distinct completion counts. Neither MP snapshot path resumes an SP save.

## Systems travel

### Academy starting shields

The cross-variant `systems.spawn-shield` review separates the initial amount from inventory travel. [Outcast MP](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c#L1536) and [Academy MP](../../references/OpenJK/codemp/game/g_client.c#L3716) grant a quarter of maximum health as armor on ordinary starts. [SpawnToPoint](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::SpawnToPoint") grants that fraction for active arena players and clears Academy Duel armor. Check Power Duel and Siege class overrides separately. No MP runtime credit follows from the SP tests.

2026-12-18. Academy [ClientSpawn](../../references/OpenJK/code/game/g_client.cpp#L2354) fills shields to maximum health after importing inventory unless the selected start has KEEP_PREV (bit 1). Outcast [forces KEEP_PREV](../../references/OpenJK/codeJK2/game/g_client.cpp#L79). The native converter carries the bit on Academy campaign starts. [SelectSpawnPoint](../../src/game/Player.cpp "idPlayer::SelectSpawnPoint") passes the selected policy to [RestorePersistantInfo](../../src/game/Player.cpp "idPlayer::RestorePersistantInfo"). CampaignTitle excludes multiplayer. Spawn target activation and Force initialization are unchanged.

Neither retail Yavin start has KEEP_PREV. Staged Vulkan checks measured 100 shield on direct entry to both maps, up from zero on Yavin1b. After damage, a save at 76 restored 76 after a further hit reduced shields to 60. Pit still started Kyle at zero. A carried inventory crossing a KEEP_PREV start remains untested in live play.

S05 separates session data from inventory. G_ShutdownGame reaches game/g_session.cpp G_WriteSessionData (195/211). G_WriteClientSessionData (26 in each) writes team and mission statistics. Outcast loops over objectives. Academy stores LIGHTSIDE_OBJ alone. The real SP inventory producer is server/sv_ccmds.cpp SV_Player_EndOfLevelSave at 84/89, outside the indexed game tree. [OpenJK's shared server writer](../../references/OpenJK/code/server/sv_ccmds.cpp#L90) branches on JK2_MODE. It exports player state, playerammo, playerinv and playerfplvl. ClientSpawn reaches game/g_client.cpp Player_RestoreFromPrevLevel at 649/678. OpenJK converts the Outcast saber flag through an integer and uses typed arrays for Academy's per-blade active flags and colors. Its Academy check for the name none differs from release.

[GetPersistentPlayerInfo](../../src/game/Game_local.cpp "idGameLocal::GetPersistentPlayerInfo") clears the outgoing slot before validating the player, calls [SavePersistantInfo](../../src/game/Player.cpp "idPlayer::SavePersistantInfo") and tags the mission. [LoadMap](../../src/game/Game_local.cpp "idGameLocal::LoadMap") clears carryover with a different tagged title. Init resets the transient weapon deadline and selector before [RestorePersistantInfo](../../src/game/Player.cpp "idPlayer::RestorePersistantInfo") restores equipment. Preserve the shared dictionary and Academy character gate. The outgoing obj_ loop copies more keys than Academy's session writer. Test a completed ordinary objective and LIGHTSIDE_OBJ across a destination with and without matching defaults. Check per-blade state separately. The existing switch evidence above covers identity only.

In MP, G_WriteSessionData (194/312) persists connected match participants. Outcast includes selectedFP and saberLevel. Academy also handles class and saber names. OpenJK updates serialization and uses level.gametype. RestorePersistantInfo clears the campaign dictionary in MP. Review match continuity under modes.session. These two exclusions concern campaign travel only.

## Systems entity-parser

SX01 separates flat map fields from grouped consumers. G_ParseSpawnVars in game/g_spawn starts at 968/517/1184/1010 in the four releases. The SP functions tokenize the entity string, while MP uses engine tokens. The Academy MP sub-BSP branch adjusts entities after parsing. OpenJK adds SP parse-session tracking and uses the Academy MP trap interface. [entityView_t::Parse](../../src/tools/q3converter/Q3Entities.cpp "entityView_t::Parse") bounds flat pairs in both the sizing and storage passes. It cannot establish sub-BSP adjustment or nested metadata coverage.

CGenericParser2::Parse (845/843) feeds group parsing from pooled source text. OpenJK changes file ownership. Both original client/snd_music.cpp readers (422/467) request named groups. [ReadScoreGroup](../../src/tools/q3converter/Q3Score.h "ReadScoreGroup") enters named sections and skips unrelated braced sections. Both MP ai_util.c GetValueGroup paths feed personality and chat parsing. [BotPersonality](../../src/tools/q3converter/Q3Convert.cpp "BotPersonality") limits the accepted section grammar. Academy MP bg_saga.c BG_SiegeGetValueGroup at 193 additionally handles nested Siege metadata. [ReadSiege](../../src/tools/q3converter/Q3Arena.cpp "ReadSiege") resolves teams and objectives. Exercise unknown sibling groups, truncated braces and repeated names independently for each reader.

G_Alloc at game/g_mem 20/16/20/17 is allocation context only. SP uses tagged engine memory, MP uses a level pool with 32-byte rounding. OpenJK Academy MP rejects nonpositive requests. No parser equivalence follows from an allocator. Other generic-parser consumers such as FxScheduler require their own comparisons.

## Systems consolidation checks

The comments at GetPersistentPlayerInfo, RegisterEntity, jkxScriptRunner::Restore and jkxFloorStation::Event_Use paraphrase the Raven sources mapped under [travel](#systems-travel), [lifetime](#systems-lifetime), [save](#systems-save) and [station shutdown](#systems-station-stop). The generation check and restored event queue describe the native Q4 adaptation. No gameplay statements changed.

Fresh clangd results flagged five mappings for call-tree and behavior review. The previous revision already calls Max when clamping firstFreeIndex and the presentation clock input, and uses Num and indexed access when registering script threads for saving. The new dependency lists expose those existing template calls. The statement hashes and execution order did not change. The register keeps the previous descriptors and individual review decisions.

Before the comment edits, the staged module matched the linked JKX DLL (SHA-256 `4878F34D33F48C9D172431D8CCE38A92057E2A637A2FE26AE62CEFA6946347D3`). Isolated muted Vulkan sessions exercised the four frame paths.

- The title switch fixture visited Kejim Post, Yavin1b, an Academy save and reload, Pit and Pit2 in one process. Pit and Pit2 reported 0 and 100 armor respectively. Explicit map switches leave end-of-level objective filtering and suspended ICARUS work unqualified.
- Outcast Pit MP prediction agreed with the server on Speed energy (25), remaining E-11 ammo (294) and both saber strike windows.
- Academy FFA2 used a 17-point spawn pool and rendered 16 pickup types. Client and server agreed on jump frame 1091 and apex 206.61. An earlier invocation duplicated display options and exceeded the startup command limit. The successful run used the harness settings once.

After rebuilding with the recovered comments, the staged and linked modules both hashed to `CD24CA720354F8E1670A202166C9BADB47D45F656626CDEF648988EBF62E63D4`. All three fixtures passed again. The SP switch repeated the armor difference. Pit MP agreed on both strike windows, energy and ammunition after 1,479 client replays. The FFA2 client and server both reported frame 778 and apex 86.96. Compare peers within each run because the spawn selection varied.

The combat policy fixture checked the strict packet deadline and terminal delay. Native BSP and Raven text fixtures also passed. These are recorded frame smoke checks. They do not prove exact callback ordering, slot reuse under pressure or physical station behavior.

## Client and server service boundaries

The SP cgame imports and MP cgame and game traps under review forward engine requests. Follow each caller before crediting its policy. At Q4 baseline `9453fe45b` the game already owns entity arrays, user dictionaries, per-world clip queries, view submission, sound emitters and command replay. These source-level findings do not verify presentation or network behavior.

- Resolverator traced [TranslationTrm](../../src/game/physics/Clip.cpp "idClip::TranslationTrm") through TraceBounds and Translation. Q4 tests the world and linked models together. [Contents](../../src/game/physics/Clip.cpp "idClip::Contents") combines transformed contents. Model linking replaces the collision portion of server linking. [EntitiesTouchingBounds](../../src/game/Game_local.cpp "idGameLocal::EntitiesTouchingBounds") supplies candidates to damage and movement callers. PVS tests and hull sweeps do not choose a bot destination.
- Mover activation reaches [SetPortalState](../../src/game/Game_local.cpp "idGameLocal::SetPortalState"). [SetUserInfo](../../src/game/Game_local.cpp "idGameLocal::SetUserInfo") receives connection and reliable updates. Academy character, Force and saber consumers validate their own fields. Review configstrings and server commands by payload. [ClientPrediction](../../src/game/Game_network.cpp "idGameLocal::ClientPrediction") receives the buffered commands directly. SP sensitivity and axis overrides and MP selected Force and inventory values require independent input checks.
- [RenderPlayerView](../../src/game/PlayerView.cpp "idPlayerView::RenderPlayerView") places the listener. [StartSound](../../src/game/Entity.cpp "idEntity::StartSound") submits entity sounds. Retain separate questions for clearing loops, changing ambient sets and stopping music. Persistent emitters have a different lifetime from frame lists.
- Classic drawing uses localized strings and material handles. Loading, caption metrics, menu lookup and effect imports support their respective callers. Outcast MP passes view axes to effect time adjustment while Academy MP passes time alone. Scene submission cannot establish the range fog override or individual line effects.

## Serialization and support discovery

Resolverator traced [SaveGame](../../src/game/Game_local.cpp "idGameLocal::SaveGame") and [InitFromSaveGame](../../src/game/Game_local.cpp "idGameLocal::InitFromSaveGame") through native save and map-change paths. Q4 already owns the object list and level state at `9453fe45b`. Both campaigns enumerate and rebind saved fields, store objectives and persist named timer deadlines. Q4 writes registered objects and per-owner fields. Check deadlines after reload before equating replay behavior. In both Ghoul2 headers clear frees a handle while kill drops the reference. Generic size and validity calls require type resolution.

The SP function switches dispatch think and pain by saved callback identity. Resolverator found RunFrame reaching entity Think and damage reaching actor Pain. Q4 virtual dispatch and registered events support those paths. Review actual reactions per class. Academy's rail tracks have their own update deadlines. An active mover's sound also depends on the player being outside.

SP allocations use the engine allocator. MP uses aligned arena storage and Academy MP guards nonpositive requests. These serve lifetime management. Dictionary lookup, parser access and string helpers have no independent match outcome. Cvar update callbacks and change announcements need separate tracing. Exclude generic VM and vector primitives from gameplay scope, keeping random draw order, color stripping and wire direction packing pending.

## Consolidated discovery scope

### Scope systems-campaign-start

**Choose a campaign entry and reject occupied candidates** · `systems.campaign-start`

Selecting the starting location precedes any attempt to damage overlapping occupants.

- **JK2SP** · applies · Named entry and nearest-start retry precede placement. The default SP selector takes the first start. Candidate rejection by occupancy precedes spawn. KillBox handles overlap after selection. `game/g_client.cpp:SelectSpawnPoint`, `game/g_client.cpp:SpotWouldTelefrag`
- **JK2MP** · excluded · Match spawn selection uses multiplayer spawn sets rather than campaign entry names.
- **JK3SP** · applies · Named entry and nearest-start retry precede placement. The default SP selector takes the first start. Candidate rejection by occupancy precedes spawn. KillBox handles overlap after selection. `game/g_client.cpp:SelectSpawnPoint`, `game/g_client.cpp:SpotWouldTelefrag`
- **JK3MP** · excluded · Match spawn selection uses multiplayer spawn sets rather than campaign entry names.

Discovery evidence in [spawn and session discovery](jkx-modes-source-inventory.md#spawn-and-session-discovery).

### Scope systems-client-end-frame

**Order client effects and feedback before publishing health** · `systems.client-end-frame`

The final player state depends on when effects, feedback and spectator returns happen.

- **JK2SP** · applies · World effects, damage feedback and the final health view have observable ordering. MP adds a spectator branch before player updates. `game/g_active.cpp:ClientEndFrame`
- **JK2MP** · applies · World effects, damage feedback and the final health view have observable ordering. MP adds a spectator branch before player updates. `game/g_active.c:ClientEndFrame`
- **JK3SP** · applies · World effects, damage feedback and the final health view have observable ordering. MP adds a spectator branch before player updates. `game/g_active.cpp:ClientEndFrame`
- **JK3MP** · applies · World effects, damage feedback and the final health view have observable ordering. MP adds a spectator branch before player updates. `game/g_active.c:ClientEndFrame`

Discovery evidence in [native active client discovery](jkx-player-source-inventory.md#native-active-client-discovery).

### Scope systems-server-cvar-change

**Dispatch server setting changes and announce tracked values** · `systems.server-cvar-change`

Registration does not process modification counters or dispatch their side effects.

- **JK2SP** · excluded · Campaign cvars do not publish multiplayer server changes.
- **JK2MP** · applies · Modification counts trigger announcements. The team shader hook is called but its body is compiled out in the pinned release. `game/g_main.c:G_UpdateCvars`
- **JK3SP** · excluded · Campaign cvars do not publish multiplayer server changes.
- **JK3MP** · applies · G_UpdateCvars invokes the modification callback before optional broadcast from the server frame. `game/g_cvar.c:G_UpdateCvars`

Discovery evidence in [match lifecycle discovery](jkx-modes-source-inventory.md#match-lifecycle-discovery).

### Scope systems-trajectory-sampling

**Evaluate trajectory position and velocity at a requested time** · `systems.trajectory-sampling`

Timed sampling supplies callers outside live collision integration.

- **JK2SP** · applies · Evaluate position and derivative at a requested time, including gravity and bounded motion. Check each Q4 consumer before assuming one physics path replaces all trajectory types. `game/bg_misc.cpp:EvaluateTrajectory`, `game/bg_misc.cpp:EvaluateTrajectoryDelta`
- **JK2MP** · applies · Evaluate position and derivative at a requested time, including gravity and bounded motion. Check each Q4 consumer before assuming one physics path replaces all trajectory types. `game/bg_misc.c:BG_EvaluateTrajectory`, `game/bg_misc.c:BG_EvaluateTrajectoryDelta`
- **JK3SP** · applies · Evaluate position and derivative at a requested time, including gravity and bounded motion. Check each Q4 consumer before assuming one physics path replaces all trajectory types. `game/bg_misc.cpp:EvaluateTrajectory`, `game/bg_misc.cpp:EvaluateTrajectoryDelta`
- **JK3MP** · applies · Evaluate position and derivative at a requested time, including gravity and bounded motion. Check each Q4 consumer before assuming one physics path replaces all trajectory types. `game/bg_misc.c:BG_EvaluateTrajectory`, `game/bg_misc.c:BG_EvaluateTrajectoryDelta`

Discovery evidence in [native active motion discovery](jkx-player-source-inventory.md#native-active-motion-discovery).

### Scope systems-weapon-damage-stats

**Credit damage and kills to mission weapon statistics** · `systems.weapon-damage-stats`

The favorite weapon counter receives rounded-up damage in tens plus 30 for a kill. The inflictor can differ from the equipped weapon.

- **JK2SP** · applies · Credit damage plus a kill bonus to the weapon inferred from inflictor or means of death. `game/g_combat.cpp:G_TrackWeaponUsage`
- **JK2MP** · excluded · MP does not populate the campaign favorite weapon counter.
- **JK3SP** · applies · Credit damage plus a kill bonus to the weapon inferred from inflictor or means of death. `game/g_combat.cpp:G_TrackWeaponUsage`
- **JK3MP** · excluded · MP does not populate the campaign favorite weapon counter.

Discovery evidence in [weapon statistics discovery](jkx-combat-source-inventory.md#weapon-statistics-discovery).

### Scope systems-weapon-use-time

**Accrue equipped seconds in mission weapon statistics** · `systems.weapon-use-time`

The same weapon counter also advances without hits. This decision consumes the timer remainder independently of damage credit.

- **JK2SP** · applies · Accumulate elapsed milliseconds and count equipped weapon seconds in mission statistics. Academy additionally handles overcharged health. `game/g_active.cpp:ClientTimerActions`
- **JK2MP** · excluded · MP overhealth decay has no mission weapon usage counter.
- **JK3SP** · applies · Accumulate elapsed milliseconds and count equipped weapon seconds in mission statistics. Academy additionally handles overcharged health. `game/g_active.cpp:ClientTimerActions`
- **JK3MP** · excluded · MP overhealth decay has no mission weapon usage counter.

Discovery evidence in [native active client discovery](jkx-player-source-inventory.md#native-active-client-discovery).

## JKX reverse scope

### Reverse systems-actor-title

**Inherit or override the actor title** · `systems.actor-title` → `extension`

Each retail build has no JKX cross-title actor override or unset-map guard.

- **JK2SP** · excluded · Outcast SP has no JKX cross-title actor override or unset-map guard.
- **JK2MP** · excluded · Outcast MP has no JKX cross-title actor override or unset-map guard.
- **JK3SP** · excluded · Academy SP has no JKX cross-title actor override or unset-map guard.
- **JK3MP** · excluded · Academy MP has no JKX cross-title actor override or unset-map guard.

JKX caller evidence in `reverseDiscovery` under `systems.actor-title` covers `jk2mp`, `jk2sp`, `jk3mp`, `jk3sp`.

### Reverse systems-campaign-boundary

**Keep match state out of campaign consumers** · `systems.campaign-boundary` → `extension`

Each retail build uses separate title and mode code instead of a runtime campaign-title gate.

- **JK2SP** · excluded · Outcast SP uses separate title and mode code instead of a runtime campaign-title gate.
- **JK2MP** · excluded · Outcast MP uses separate title and mode code instead of a runtime campaign-title gate.
- **JK3SP** · excluded · Academy SP uses separate title and mode code instead of a runtime campaign-title gate.
- **JK3MP** · excluded · Academy MP uses separate title and mode code instead of a runtime campaign-title gate.

JKX caller evidence in `reverseDiscovery` under `systems.campaign-boundary` covers `jk2mp`, `jk2sp`, `jk3mp`, `jk3sp`.

### Reverse systems-map-title

**Read a title from world metadata** · `systems.map-title` → `extension`

Each retail build uses a fixed title instead of JKX worldspawn title parsing and serialization.

- **JK2SP** · excluded · Outcast SP uses a fixed title instead of JKX worldspawn title parsing and serialization.
- **JK2MP** · excluded · Outcast MP uses a fixed title instead of JKX worldspawn title parsing and serialization.
- **JK3SP** · excluded · Academy SP uses a fixed title instead of JKX worldspawn title parsing and serialization.
- **JK3MP** · excluded · Academy MP uses a fixed title instead of JKX worldspawn title parsing and serialization.

JKX caller evidence in `reverseDiscovery` under `systems.map-title` covers `jk2mp`, `jk2sp`, `jk3mp`, `jk3sp`.

### Reverse systems-variant-dispatch

**Resolve the active title and session mode** · `systems.variant-dispatch` → `extension`

Each retail build does not dispatch all four variants through one game module.

- **JK2SP** · excluded · Outcast SP does not dispatch all four variants through one game module.
- **JK2MP** · excluded · Outcast MP does not dispatch all four variants through one game module.
- **JK3SP** · excluded · Academy SP does not dispatch all four variants through one game module.
- **JK3MP** · excluded · Academy MP does not dispatch all four variants through one game module.

JKX caller evidence in `reverseDiscovery` under `systems.variant-dispatch` covers `jk2mp`, `jk2sp`, `jk3mp`, `jk3sp`.

### Reverse systems-force-use-stats

**Count campaign uses by Force power** · `systems.force-use-stats`

Recording activation counts precedes the menu statistics and is distinct from weapon time or damage. JKX RecordPower only records Academy local play.

- **JK2SP** · applies · Outcast increments missionStats.forceUsed by activated power. `game/wp_saber.cpp:WP_ForcePowerStart`
- **JK2MP** · excluded · Outcast match stats have no campaign Force usage ledger.
- **JK3SP** · applies · Academy increments per-power totals consumed by tier reports. `game/wp_saber.cpp:WP_ForcePowerStart`, `game/g_target.cpp:set_mission_stats_cvars`
- **JK3MP** · excluded · Academy MP UI Force allocation points are not mission-use counters.

JKX caller evidence in `reverseDiscovery` under `systems.force-use-stats` covers `jk3sp`.

## Retail-first discovery

### Retail first bridges

Compare game and UI imports at the policy boundary. JK2MP passes the requested shader name directly. JK3MP resolves a cvar inside the wrapper. The other bridge entries below cover the transport layer only. Server, UI and bot callers retain their own scope.

- new `presentation.shader-cvar` · JK3MP × 1 · `trap_R_RegisterShaderNoMip`. A leading star in Academy MP resolves a shader name from a nonempty cvar before falling back to the original name. Preserve that selection separately from the registration ABI.
- excluded · JK3MP × 6 · `UISyscall_AddCommand`, `UISyscall_G2API_CollisionDetect`, `UISyscall_RemoveCommand`. Adapt the UI import signatures for file access, commands, scene batches and skeletal collision. The menu calling the import selects what to display.
- excluded · JK2MP × 95, JK3MP × 130, JK3SP × 19 · `trap_AnyLanguage_ReadCharFromString`, `trap_Key_GetCatcher`, `trap_VerifyCDKey`. Forward UI renderer, input, sound and service requests through the engine interface. Menu choices and event timing remain with their callers.
- excluded · JK2MP × 2, JK3MP × 5 · `PASSFLOAT`, `UI_Error`, `dllEntry`. UI module entry, import table translation, float marshalling and diagnostic printing belong to the legacy engine interface.
- excluded · JK3MP × 2 · `SVSyscall_EntityContact`, `SVSyscall_Trace`. Translate a caller-selected capsule flag to the corresponding capsule or box engine service. Shape selection remains with the trace requester.
- excluded · JK2MP × 128, JK3MP × 130 · `trap_AAS_AlternativeRouteGoals`, `trap_BotLibTest`, `trap_EA_View`. Marshal botlib, route query and elementary action arguments across the game module boundary. Navigation goals and actual bot choices are separate callers.
- excluded · JK2MP × 67, JK3MP × 169 · `trap_AreasConnected`, `trap_ICARUS_IsInitialized`, `trap_UnifyWhiteSpaces`. Game import wrappers forward server operations across the Raven module boundary. Preserve caller-side gameplay and server validation separately.
- excluded · JK2MP × 2, JK3MP × 7 · `G_Error`, `SVSyscall_FS_Read`, `dllEntry`. Adapt engine function tables, logging, float packing and file access for the game ABI. These adapters do not choose game state.

### Retail first widgets

Follow `Item_Parse`, `Menu_HandleKey`, `Item_RunScript` and `Item_Paint` through the menu callbacks. A widget proposal identifies an observable interaction to compare before deciding whether native Q4 UI covers it. It does not require the Raven parser or a replacement server browser. OpenJK stores the shared campaign UI under `code/ui`, including conditional Outcast branches. JK3SP here identifies the indexed location only. JKX campaign `HandleInput` and `Draw` were checked separately from SP script execution and MP command handling.

- excluded · JK2MP × 1, JK3MP × 1, JK3SP × 1 · `Item_StopCapture`. Empty capture callback in the indexed UI implementations. Active dragging lives in the scroll and slider handlers.
- excluded · JK3MP × 1, JK3SP × 1 · `Item_ApplyHacks`. OpenJK menu compatibility overrides such as disabling unavailable EAX controls are platform policy outside retail gameplay.
- excluded · JK2MP × 13, JK3MP × 13, JK3SP × 12 · `Item_SetupKeywordHash`, `String_Init`, `hashForString`. Legacy menu storage, token interning and keyword lookup implement the menu parser infrastructure. Field semantics stay with the handlers.
- excluded · JK2MP × 12, JK3MP × 13, JK3SP × 15 · `Color_Parse`, `PC_ParseRect`, `Rect_Parse`. Token readers and parser diagnostics supply typed data to menu handlers. They carry no independent selection or input decision.
- excluded · JK3MP × 3 · `UI_CleanupGhoul2`, `UI_ClearG2Pointer`, `UI_InsertG2Pointer`. Track preview Ghoul2 allocation lifetime within the legacy display context. The selection and animation of a model are evaluated separately.
- excluded · JK2MP × 6, JK3MP × 6, JK3SP × 2 · `Display_CacheAll`, `Item_CacheContents`, `Window_CacheContents`. Cache or release renderer resources and install the legacy display interface. Activation and painting own the visible behavior.
- supporting `mission.selection` · JK3SP × 1 · `UI_TalkingHead`. The campaign item model painter advances the briefing speaker. JKX resolves a separate portrait world during selection.
- new `presentation.menu-preview` · JK2MP × 7, JK3MP × 19, JK3SP × 18 · `ItemParse_asset_model`, `ItemParse_model_g2anim_go`, `UI_ScaleModelAxis`. Resolve model, preview bounds, skin and animation before drawing a menu actor or saber. Gameplay equipment ownership remains separate.
- new `presentation.menu-conditions` · JK2MP × 9, JK3MP × 9, JK3SP × 10 · `IsVisible`, `ItemParse_hideCvar`, `MenuParse_visible`. Interpret cvar tests and visibility flags when deciding whether a control can be shown or selected.
- new `presentation.menu-list` · JK2MP × 19, JK3MP × 20, JK3SP × 21 · `GetCurrentFeederIndex`, `Item_ListBox_MaxScroll`, `Scroll_ListBox_ThumbFunc`. Connect feeder selection, list scrolling and thumb capture to the active row and double-click action.
- new `presentation.menu-text-scroll` · JK2MP × 12, JK3MP × 12, JK3SP × 11 · `ItemParse_lineHeight`, `Item_TextScroll_OverLB`, `Scroll_TextScroll_ThumbFunc`. Build visible text lines and bound scroll input by the rendered line count.
- new `presentation.menu-edit` · JK2MP × 4, JK3MP × 6, JK3SP × 4 · `ItemParse_maxChars`, `Item_TextField_Paint`, `Leaving_EditField`. Constrain editable field input, visible length and commit when leaving edit mode.
- new `presentation.menu-bind` · JK2MP × 9, JK3MP × 9, JK3SP × 10 · `BindingFromName`, `Controls_SetDefaults`, `Item_Bind_Ungrey`. Resolve existing keys, capture replacement input and apply or reset control bindings.
- new `presentation.menu-slider` · JK2MP × 6, JK3MP × 6, JK3SP × 6 · `ItemParse_cvarFloat`, `Item_Slider_Paint`, `Scroll_Slider_ThumbFunc`. Translate slider dragging and key steps into bounded cvar changes with a matching thumb position.
- new `presentation.menu-option` · JK2MP × 10, JK3MP × 11, JK3SP × 11 · `ItemParse_cvar`, `Item_Multi_FindCvarByValue`, `Item_YesNo_Paint`. Cycle enumerated and boolean cvar options, including inverse yes or no controls.
- new `presentation.menu-cinematic` · JK2MP × 5, JK3MP × 5, JK3SP × 5 · `Display_CloseCinematics`, `MenuParse_cinematic`, `Window_CloseCinematic`. Associate preview cinematics with menu lifetime and release them at close.
- new `presentation.menu-script-delay` · JK2MP × 2, JK3MP × 2, JK3SP × 3 · `Script_Defer`, `Script_Delay`, `Script_RunDeferred`. Delay script continuation or resume a deferred action instead of completing it immediately.
- new `presentation.menu-sound` · JK2MP × 4, JK3MP × 4, JK3SP × 5 · `ItemParse_focusSound`, `Script_PlayVoice`, `Script_playLooped`. Start and stop authored menu speech, focus sounds and looping audio from menu events.
- new `presentation.menu-model-choice` · JK2MP × 2, JK3MP × 1 · `Script_SetPlayerHead`, `Script_SetPlayerModel`. Write the menu script's requested head or model to character settings. Player spawn validation remains independent.
- new `presentation.menu-script-state` · JK2MP × 3, JK3MP × 3, JK3SP × 2 · `Script_Exec`, `Script_SetCvar`, `Script_SetCvarToCvar`. Execute authored commands and propagate menu values to the console variable owner.
- new `presentation.menu-transitions` · JK2MP × 14, JK3MP × 18, JK3SP × 17 · `Fade`, `Menu_Transition3ItemByName`, `Script_Transition3`. Apply timed appearance, fade, orbit and rectangle transitions during menu painting.
- new `presentation.menu-lifecycle` · JK2MP × 24, JK3MP × 24, JK3SP × 28 · `Display_VisibleMenuCount`, `Menus_Activate`, `Script_ShowMenu`. Resolve named menu activation, fullscreen and popup state, outside clicks and close callbacks.
- new `presentation.menu-focus` · JK2MP × 25, JK3MP × 24, JK3SP × 21 · `Display_CaptureItem`, `Item_SetMouseOver`, `UI_Cursor_Show`. Resolve focus and mouse capture by hit rectangle and keyboard navigation before firing entry or exit events.
- new `presentation.menu-actions` · JK2MP × 6, JK3MP × 8, JK3SP × 15 · `Display_HandleKey`, `Item_HandleKey`, `Script_Activate`. Route accept, selection and activation input through the focused item and its script.
- new `presentation.menu-override` · JK2MP × 6, JK3MP × 6, JK3SP × 6 · `ItemParse_ownerdraw`, `Item_OwnerDraw_Paint`, `MenuParse_ownerdrawFlag`. Dispatch owner-defined drawing and input to the selected game-specific handler.
- new `presentation.menu-text` · JK2MP × 25, JK3MP × 25, JK3SP × 28 · `HasStringLanguageChanged`, `ItemParse_wrapped`, `UI_MenuFontToReal`. Resolve font, wrapping, localized text dimensions and alignment before drawing labels and descriptions.
- new `presentation.menu-groups` · JK2MP × 13, JK3MP × 22, JK3SP × 20 · `ItemParse_group`, `Script_SetBackground`, `UI_SetItemVisible`. Resolve named item and group changes to enabled state, colors, text, backgrounds and placement.
- new `presentation.menu-layout` · JK2MP × 16, JK3MP × 18, JK3SP × 16 · `ItemParse_rect`, `Item_ValidateTypeData`, `ToWindowCoords`. Build item rectangles relative to their containing menu and normalize typed fields before placement.
- new `presentation.menu-paint` · JK2MP × 30, JK3MP × 30, JK3SP × 29 · `GradientBar_Paint`, `Item_Paint`, `Window_Paint`. Interpret background, border, decoration, color and style attributes when compositing visible windows and items.

### Retail first frontend

The campaign build contains `JK2_MODE` branches in the shared UI source. Trace the load selection and confirmation callbacks separately from archive decoding. Academy mission choices feed the existing `mission.selection` owner. OpenJK server filters and setup validators are source leads pending baseline review. Existing Q4 connection menus remain in place.

- excluded · JK2MP × 2, JK3MP × 3, JK3SP × 1 · `UI_GetTeamColor`, `UI_GetValue`, `UI_UpdateSaberColor`. These callback bodies are empty or constant stubs in the indexed builds. Check actual cvar updates and rendering independently.
- excluded · JK2MP × 8, JK3MP × 6, JK3SP × 5 · `Com_Error`, `UI_Report`, `vmMain`. Legacy module dispatch, version reporting, diagnostics and string access are infrastructure. Console handlers and menu state remain separate.
- excluded · JK2MP × 6, JK3MP × 8, JK3SP × 8 · `AssetCache`, `UI_Cache_f`, `_UI_Shutdown`. Allocate, cache and release menu resources. Track species choice and menu activation at their consumers.
- excluded · JK2MP × 13, JK3MP × 10, JK3SP × 8 · `GetCRDelineatedString`, `UI_DrawTopBottom`, `_UI_DrawTopBottom`. Primitive drawing, bounds, clamping and text extraction underlie the page-specific handlers.
- new `presentation.menu-text` · JK2MP × 10, JK3MP × 9, JK3SP × 4 · `MenuFontToHandle`, `Text_Paint_Limit`, `UI_GetStripEdString`. Resolve localized strings, font metrics and cursor or clipping behavior for labels and numeric displays.
- new `presentation.menu-paint` · JK2MP × 1, JK3MP × 2 · `UI_DrawCenteredPic`, `UI_RegisterShaderNoMip`. Resolve and place menu images through display callbacks.
- new `presentation.menu-preview` · JK3MP × 1, JK3SP × 3 · `UI_G2SetAnim`, `UI_ParseAnimFileSet`, `UI_ParseAnimationFile`. Apply animation definitions to the UI model rather than the live player.
- new `presentation.menu-focus` · JK2MP × 3, JK3MP × 3, JK3SP × 3 · `UI_DrawKeyBindStatus`, `UI_MouseEvent`, `_UI_MouseEvent`. Route keys and cursor input to the active UI and display binding capture status.
- new `presentation.menu-lifecycle` · JK2MP × 10, JK3MP × 11, JK3SP × 16 · `GI_Init`, `UI_MainMenu`, `_UI_SetActiveMenu`. Choose active menus and restore menu context on entry, refresh or return to play.
- new `presentation.menu-actions` · JK2MP × 4, JK3MP × 4, JK3SP × 4 · `UI_ConsoleCommand`, `UI_DeferMenuScript`, `UI_OwnerDrawHandleKey`, `UI_RunMenuScript`. Dispatch console and script actions and owner-drawn key input. Branch-level loadout and campaign consumers need separate comparisons.
- new `presentation.menu-override` · JK2MP × 3, JK3MP × 3, JK3SP × 3 · `UI_OwnerDraw`, `UI_OwnerDrawVisible`, `UI_OwnerDrawWidth`. Select visible owner-drawn fields and compute their dimensions before painting.
- new `presentation.menu-list` · JK2MP × 5, JK3MP × 5, JK3SP × 4 · `UI_FeederCount`, `UI_FeederItemText`, `UI_GetIndexFromSelection`. Map list item indices to count, text, image and selection callbacks.
- new `presentation.menu-cinematic` · JK2MP × 9, JK3MP × 9, JK3SP × 1 · `UI_DrawCinematic`, `UI_DrawPreviewCinematic`, `UI_StopCinematic`. Register and advance selected movie and preview playback and stop the previous handle.
- new `presentation.ui-settings` · JK2MP × 6, JK3MP × 6, JK3SP × 8 · `UI_CheckVid1Data`, `UI_ResetDefaults`, `UI_UpdateVideoSetup`. Synchronize staged UI variables with engine settings and defaults. Native Q4 settings remain a comparison target.
- new `presentation.screenshot-format` · JK3MP × 3, JK3SP × 3 · `UI_GetScreenshotFormatForString`, `UI_GetScreenshotFormatString`, `UI_UpdateScreenshot`. Translate the selected screenshot format between option label and capture setting.
- new `presentation.connection-progress` · JK2MP × 4, JK3MP × 4, JK3SP × 5 · `UI_DisplayDownloadInfo`, `UI_KeyConnect`, `UI_UpdateConnectionString`. Report loading, transfer size and remaining time and accept connection screen input.
- new `presentation.server-refresh` · JK2MP × 5, JK3MP × 5 · `UI_DoServerRefresh`, `UI_StartServerRefresh`, `UI_UpdatePendingPings`. Schedule refresh and pending ping processing until completion or cancellation.
- new `presentation.server-filter` · JK2MP × 10, JK3MP × 14 · `GetNetSourceString`, `UI_NetFilter_HandleKey`, `UI_SourceForLAN`. Build the displayed server subset from the selected source, filter, validity checks and sort order.
- new `presentation.server-status` · JK2MP × 5, JK3MP × 5 · `UI_BuildFindPlayerList`, `UI_DrawServerMOTD`, `UI_SortServerStatusInfo`. Fetch and present server status, player search results and server messages.
- new `presentation.server-join` · JK3MP × 2 · `UI_CheckPassword`, `UI_JoinServer`. Collect server details and authorize the menu connection request.
- new `presentation.save-list` · JK3MP × 1, JK3SP × 5 · `CreateNextSaveName`, `UI_AdjustSaveGameListBox`, `UI_SortSaveGames`. Maintain save naming and the selected entry while rebuilding and sorting the save list.
- new `presentation.demo-list` · JK2MP × 2, JK3MP × 3 · `InitLoadDemoContext`, `UI_LoadDemos`, `UI_LoadDemosInDirectory`, `UI_StartDemoLoop`. Enumerate recordings and select the demo playback context.
- new `presentation.mod-selection` · JK2MP × 1, JK3MP × 2, JK3SP × 1 · `UI_FilterDir`, `UI_LoadMods`. Expose installed mod choices in the game menu.
- new `presentation.arena-list` · JK2MP × 15, JK3MP × 14 · `MapList_Parse`, `UI_EnglishMapName`, `UI_SetNextMap`. Load arena metadata and filter, select or preview maps by supported game type.
- new `presentation.bot-list` · JK2MP × 11, JK3MP × 13 · `UI_AIFromName`, `UI_GetBotInfoByNumber`, `UpdateBotButtons`. Resolve bot names and roster entries for the selected slot and difficulty before adding participants.
- new `presentation.match-setup` · JK2MP × 14, JK3MP × 17 · `GameType_Parse`, `UI_DrawTierGameType`, `UI_StartSkirmish`. Update mode-dependent options and limits while assembling a local match.
- new `presentation.postgame-record` · JK2MP × 6, JK3MP × 1 · `UI_CalcPostGameStats`, `UI_LoadBestScores`, `UI_ShowPostGame`. Calculate and display saved arena performance and tier progress at match end.
- new `presentation.team-selection` · JK2MP × 23, JK3MP × 23 · `UI_BuildPlayerList`, `UI_DrawSelectedPlayer`, `UI_TeamName_HandleKey`. Resolve teams, opponents, logos and selected player slots for setup and team commands.
- new `presentation.quick-chat` · JK3MP × 7 · `UI_Chat_Attack_HandleKey`, `UI_Chat_Reply_HandleKey`, `UI_Chat_Tactical_HandleKey`. Dispatch the highlighted tactical chat category and command to the selected recipient.
- new `presentation.crosshair-choice` · JK2MP × 2, JK3MP × 2, JK3SP × 2 · `UI_Crosshair_HandleKey`, `UI_DrawCrosshair`. Cycle and preview the user-selected reticle.
- new `presentation.auto-switch` · JK2MP × 2, JK3MP × 2 · `UI_AutoSwitch_HandleKey`, `UI_DrawAutoSwitch`. Cycle the weapon auto-switch preference and present its current value.
- new `presentation.character-choice` · JK2MP × 9, JK3MP × 13, JK3SP × 10 · `IsImageFile`, `UI_ParseColorData`, `bIsImageFile`. Build eligible model and skin choices and synchronize appearance, effect color and voice-related settings.
- new `presentation.hilt-choice` · JK3MP × 6, JK3SP × 7 · `UI_GetSaberCvars`, `UI_UpdateFightingStyle`, `UI_UpdateSaberType`. Refresh allowed hilts and fighting styles when the configured saber type or equipment changes.
- new `presentation.siege-class` · JK3MP × 11 · `UI_FindCurrentSiegeTeamClass`, `UI_SiegeClassNum`, `UI_UpdateSiegeStatusIcons`. Resolve class and team choices and refresh displayed equipment or objective indicators on selection.
- new `presentation.force-presets` · JK2MP × 4, JK3MP × 8 · `UI_AllForceDisabled`, `UI_LoadForceConfig_List`, `UpdateForceStatus`. Load selectable Force configurations and align mastery, side and restrictions with server settings.
- supporting `mission.selection` · JK3SP × 35 · `UI_AddThrowWeaponSelection`, `UI_HighLightWeaponSelection`, `UI_WeaponsSelectionsComplete`. Campaign selection stages Force investment, weapon slots, mandatory choices and confirmation separately from actual inventory use.
- supporting `presentation.datapad` · JK3SP × 1 · `UI_DataPadMenu`. Open the campaign datapad through the UI command bridge.

### Retail first services

`GameAllowedToSaveHere` reads the camera and kill timer in both campaign builds. `TIMER_Done` and `TIMER_Done2` have different absence rules in the SP sources and Academy server. Outcast MP `BeginIntermission` calls `UpdateTournamentInfo` under `g_singlePlayer`. The optional weapon log and award counters do not prove that the server awards a player. These distinctions keep serialization, timer behavior and match feedback separate.

- unresolved · JK2MP × 5 · `Q_crandom`, `Q_random`, `irand`. Trace each caller's seed ownership and draw count before comparing shared prediction to server-only selection. Availability of idRandom alone cannot establish sequence compatibility.
- excluded · JK2MP × 32 · `BigFloat@1`, `LittleLong@2`, `__lwbrx`. Legacy endian conversion, byte swapping and compiler intrinsics operate on platform storage. Persisted fields and packet semantics belong to the archive and snapshot owners.
- excluded · JK2MP × 2, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `G_InitMemory`, `Svcmd_GameMem_f`. Arena allocator setup and developer memory reporting are engine plumbing outside gameplay scope.
- excluded · JK2SP × 27, JK3SP × 27 · `CGPGroup::CGPGroup`, `GetProperties`, `skipWhitespaceAndComments`. OpenJK generic parser container, token and traversal internals are implementation details. Interpret gameplay defaults at the individual grouped-data consumers.
- excluded · JK2SP × 6, JK3SP × 6 · `CEntity_ThinkFunc`, `GEntity_ReachedFunc`, `GEntity_UseFunc`. Dispatch generated callback indices for entity events in the legacy game ABI. The concrete event handler owns the observable decision.
- excluded · JK2SP × 3, JK3SP × 3 · `STL_ITERATE`, `TAG_ShowTags`, `VALID`. The tag index captures iteration and validity macros plus diagnostic tag output. They do not select a destination.
- supporting `mission.mover-tags` · JK2SP × 9, JK3SP × 9 · `SP_reference_tag`, `TAG_GetFlags`, `ref_link`. Populate owner-qualified tag records and supply angles, origin, flags and radius to script destination resolution.
- supporting `npc.aim` · JK2SP × 5, JK3SP × 5 · `NPC_ClearLOS@1`, `NPC_ClearLOS@3`, `NPC_ClearLOS@5`. The overloads supply point or entity visibility to NPC targeting. They do not decide weapon spread or fire timing.
- new `systems.timer-expiry` · JK2SP × 7, JK3MP × 7, JK3SP × 7 · `TIMER_Done`, `TIMER_Get`, `TIMER_Start`. Distinguish a missing timer from an expired timer. Done admits absence and Done2 rejects it. Compare the strict deadline before permitting restart.
- new `systems.timer-cleanup` · JK2SP × 6, JK3MP × 4, JK3SP × 5 · `TIMER_Clear`, `TIMER_Clear@3`, `TIMER_RemoveHelper`. Remove per-entity timer entries on explicit removal or slot reset so a later occupant cannot inherit a deadline.
- supporting `systems.save` · JK2SP × 1, JK3SP × 1 · `TIMER_GetCount`. Count the active timer records for the campaign archive before writing per-entity deadlines.
- new `systems.save-eligibility` · JK2SP × 1, JK3SP × 1 · `GameAllowedToSaveHere`. Reject a campaign save while a camera owns the scene or the deferred player kill timer is active.
- excluded · JK3SP × 2 · `copy_retail_gclient_to_current`, `saberInfoRetail_t::sg_export`. OpenJK old-format compatibility adapts retail archive structures. JKX keeps a versioned save boundary without legacy migration.
- supporting `systems.save` · JK2SP × 39, JK3SP × 53 · `EnumerateField`, `sg_export@2`, `sg_import@9`. Pack and restore field references, strings, actor state or skeletal data through the campaign archive. Save eligibility is separate.
- excluded · JK2SP × 17, JK3SP × 19 · `Alloc`, `Free`, `~CGhoul2Info_v`. Ghoul2 storage constructors, indexing and buffer lifetime are backend details. Bone choice, enabled surfaces and attachment placement remain gameplay-facing.
- new `presentation.postgame-record` · JK2MP × 1 · `UpdateTournamentInfo`. Assemble the Outcast postgame result and score details at intermission. Compare with the UI postgame consumer before assigning ownership.
- excluded · JK2MP × 6, JK3MP × 6 · `G_LogWeaponFire`, `G_LogWeaponOutput`, `G_LogWeaponPowerup`. Conditional weapon usage accounting writes the server statistics log. Shot acceptance, ammunition and pickup effects are owned by the active commands.
- unresolved · JK2MP × 22, JK3MP × 21 · `CalculateAwards`, `CalculateTeamInterceptor`, `GetWorstEnemyForClient`. Trace external consumers of the award counters before adding match rewards. Outcast retains CalculateAwards without a verified live caller and the Academy aggregate is behind a disabled preprocessor branch.
- excluded · JK2MP × 25 · `COM_BeginParseSession`, `GetIDForString`, `SkipWhitespace`. Legacy lexical readers, path splitting, ID lookup and info-string encoding support module data interchange. Consumers own accepted values and defaults.
- excluded · JK2MP × 13 · `Com_sprintf`, `Q_strcat`, `Q_strupr`. Case folding, string formatting and character predicates implement shared C runtime services.
- excluded · JK2MP × 58, JK3MP × 2 · `AddPointToBounds`, `PlaneFromPoints`, `tri_tri_intersect`. Vector arithmetic, angle normalization, packing and low-level plane or triangle predicates supply numeric primitives. Collision acceptance and movement thresholds remain at the query callers.

### Retail first encounters

Trace Saga from `InitSagaMode` through target activation and Siege from team class registration through `SiegeBeginRound`. A `SiegeRespawn` team correction is distinct from a reinforcement clock. `G_SetFighterVehicleFunctions` installs movement and game callbacks. The campaign rail grid has a separate occupancy decision. JKX Siege and mount integration history includes `4810a7b07` and `f47158697`. Fighter proposals retain future scope.

- new `modes.objective-notice` · JK2MP × 1, JK3MP × 1 · `BroadcastObjectiveCompletion`. Select the receiving clients and transmit the completed team objective. Compare Saga and Siege payloads independently of winning points.
- new `modes.saga-round` · JK2MP × 7 · `InitSagaMode`, `SagaRoundComplete`, `sagaTriggerUse`. Load the map .saga file only for GT_SAGA and advance the corresponding team objective chain to the winning condition.
- new `modes.saga-notice` · JK2MP × 2 · `SagaBroadcast_OBJECTIVECOMPLETE`, `SagaBroadcast_ROUNDOVER`. Notify the team and client of objective and round completion through the Saga message path.
- new `modes.objective-award` · JK2MP × 1, JK3MP × 1 · `AddSagaWinningTeamPoints`, `AddSiegeWinningTeamPoints`. Credit eligible members of the winning side independently of round activation.
- supporting `modes.siege-round` · JK3MP × 9 · `G_SiegeGetCompletionStatus`, `SiegeBeginRound`, `siegeEndUse`. Track team objective completion and route final target use into the active Siege round.
- supporting `modes.siege-class` · JK3MP × 2 · `G_SiegeRegisterWeaponsAndHoldables`, `G_ValidateSiegeClassForTeam`. Check team class eligibility and register required equipment for eligible classes.
- new `modes.siege-undo` · JK3MP × 2 · `SP_info_siege_decomplete`, `decompTriggerUse`. Reverse an already completed objective when the authored decomplete trigger fires.
- new `modes.siege-switch` · JK3MP × 3 · `SiegeClearSwitchData`, `SiegeDoTeamAssign`, `SiegeTeamSwitch`. Carry side-switch state into the next round and clear it after assignment.
- new `modes.siege-round-spawn` · JK3MP × 1 · `SiegeRespawn`. At round start, switch to siegeDesiredTeam when it differs from sessionTeam and call ClientSpawn otherwise.
- new `presentation.siege-radar` · JK3MP × 2 · `SP_info_siege_radaricon`, `SiegeIconUse`. Expose or withdraw an authored objective radar marker on activation.
- supporting `modes.siege-round` · JK3MP × 2 · `SiegeBroadcast_OBJECTIVECOMPLETE`, `SiegeBroadcast_ROUNDOVER`. Forward Siege objective and round results from authoritative state to the announcement path.
- new `modes.siege-carry` · JK3MP × 5 · `SP_misc_siege_item`, `SiegeItemThink`, `SiegeItemUse`. Bind a mission item to an eligible carrier and manage its use and release separately from objective counters.
- new `modes.siege-item-return` · JK3MP × 2 · `SiegeItemRespawnEffect`, `SiegeItemRespawnOnOriginalSpot`. Reset the objective item at its authored point and emit respawn feedback.
- new `modes.siege-item-damage` · JK3MP × 2 · `SiegeItemDie`, `SiegeItemPain`. Respond to damage or destruction of the carried or loose objective object independently of a brush target.
- excluded · JK3MP × 1, JK3SP × 1 · `AnimateRiders`. The indexed fighter rider animation callbacks have no active body. Separate seat and vehicle animations still require review.
- supporting `vehicle.fighter-turn` · JK3MP × 8, JK3SP × 3 · `FighterPitchAdjust`, `FighterYawAdjust`, `ProcessOrientCommands`. Resolve orientation commands and damp angular movement under fighter turn limits. Alternative preprocessor implementations remain separate anchors.
- supporting `vehicle.fighter-landing` · JK3MP × 2, JK3SP × 2 · `FighterIsLanding`, `FighterOverValidLandingSurface`. Determine whether the surface and approach permit a landing before testing the stopped condition.
- new `vehicle.fighter-boarding` · JK3MP × 1, JK3SP × 1 · `Board`. Apply fighter boarding state only after the base seat operation succeeds.
- new `vehicle.fighter-control` · JK3MP × 6, JK3SP × 6 · `BG_FighterUpdate`, `FighterSuspended`, `Update`. Interpret thrust and update airborne state across launch, suspension and space flight. Prediction and server update each need separate comparison.
- new `vehicle.fighter-failure` · JK3MP × 3, JK3SP × 3 · `FighterDamageRoutine`, `FighterNoseMalfunctionCheck`, `FighterWingMalfunctionCheck`. Change fighter control after component damage and evaluate wing and nose malfunction conditions.
- new `vehicle.fighter-animation` · JK3MP × 1, JK3SP × 1 · `AnimateVehicle`. Select vehicle animation from flight and landing state independently of rider animation.
- supporting `vehicle.profile` · JK3MP × 2, JK3SP × 2 · `G_CreateFighterNPC`, `G_SetFighterVehicleFunctions`. Resolve the fighter implementation and install movement, seat and game-side callbacks.
- new `world.rail-occupancy` · JK3SP × 6 · `CRailTrack::InsertMoverInCells`, `CRailTrack::Update`, `SnapVectorToGrid`. Quantize positions into rail cells, test candidate occupancy and insert movers while advancing track traffic.
- new `world.rail-lock` · JK3SP × 2 · `Rail_LockCenterOfTrack`, `Rail_UnLockCenterOfTrack`. Reserve or release the central corridor independently of vehicle spawn timing.
- supporting `world.rail-schedule` · JK3SP × 10 · `Initialize@1`, `SP_rail_mover`, `Setup@3`. Build the track, lane and mover configuration used by Rail_Update and reset it with the level.

### Retail first callers

These definitions already had candidate assignments. The findings below confirm only the source consumer or explain why it remains uncertain. They preserve the original comparison axes, implementation state and gameplay evidence.

- mapped `systems.server-cvar-change` · JK3MP × 1 · `G_UpdateCvars`. G_RunFrame calls G_UpdateCvars. Compare modificationCount after trap update, invoke the callback first, then optionally broadcast trackChange. The registered retail relationship is unresolved.

### Retail first lifecycle

Trace initialization, shutdown and utility dispatch through the game exports. Keep OpenJK compatibility controls separate from original release decisions. Winner removal still needs a reachable call path.

- new `modes.team-leader` · JK2MP × 3, JK3MP × 3 · `CheckTeamLeader`, `PrintTeam`, `SetLeader`. Team changes reassign leadership and tell teammates who leads. Membership and scoring alone do not decide succession.
- supporting `modes.duel-rotation` · JK2MP × 1, JK3MP × 1 · `RemoveTournamentLoser`. Tournament intermission moves the loser to spectator before the next challenger takes a slot.
- unresolved · JK2MP × 1, JK3MP × 1 · `RemoveTournamentWinner`. Both MP games define winner removal. No live call located alongside loser rotation. Confirm alternate entry before mapping.
- excluded · JK2MP × 1 · `G_RemapTeamShaders`. Disabled team shader remap body provides no active gameplay policy.
- new `systems.entity-occupancy` · JK2MP × 1, JK2SP × 2, JK3MP × 1, JK3SP × 1 · `ClearAllInUse`, `G_EntitiesFree`, `PInUse2`. Slot clearing, availability and capacity checks condition allocation before an entity starts thinking.
- excluded · JK2MP × 1, JK2SP × 3, JK3MP × 2, JK3SP × 2 · `BG_GetTime`, `game_export_t* QDECL GetGameAPI( game_import_t *import )`, `~CGEntCleaner`. Time, model storage, process cleanup and game export glue. Follow dispatched game functions for decisions.
- excluded · JK3SP × 3 · `Collision`, `RagDollBegin`, `RagDollSettled`. Empty ragdoll callbacks leave positioning and impact responses to the active handlers.
- excluded · JK2MP × 1, JK2SP × 1, JK3MP × 2, JK3SP × 2 · `DebugLine`, `DebugTraceForNPC`, `G_SecurityLogPrintf`, `PrintEntClassname`. Diagnostic lines, entity descriptions and security logs expose state without deciding the result.
- new `combat.body-drag` · JK3SP × 1 · `G_BodyDragUpdate`. Ragdoll update checks the grab distance and breaks the victim link outside reach.
- new `combat.ragdoll-response` · JK3SP × 4 · `EffectorCollision`, `G_RagAnimForPositioning`, `G_RagDoll`, `G_RagWantsHumanoidsOnly`. Rig eligibility, pose preparation and effector correction determine the transition from animated body to simulation.
- new `npc.navigation-bootstrap` · JK3SP × 1 · `G_ConnectNavs`. Map navigation setup binds authored combat points and paths before NPC route selection.
- new `world.mover-teams` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `G_FindTeams`. Level setup chains same-team movers and assigns their master before coordinated movement.
- new `world.random-map-spawn` · JK3MP × 1, JK3SP × 1 · `G_GameSpawnRMGEntity`, `G_SpawnRMGEntity`. Random mission generation sends additional entity strings through spawn dispatch after ordinary map setup.
- new `systems.level-startup` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `G_InitGame`, `InitGame`. Game initialization orders level state setup and world population before the frame loop.
- new `systems.level-shutdown` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `G_ShutdownGame`, `ShutdownGame`. Shutdown releases level state and runs mode-specific cleanup independently of next-map selection.
- new `systems.cvar-registration` · JK2MP × 1, JK2SP × 2, JK3MP × 1, JK3SP × 2 · `G_Cvar_Create`, `G_InitCvars`, `G_RegisterCvars`. Game startup installs defaults and flags before later changes are observed.
- new `systems.legacy-fix-switches` · JK3MP × 4 · `CVU_FixRunWalkAnims`, `CVU_FixSaberMoveData`, `CVU_FixWeaponAttackAnim`, `UpdateLegacyFixesConfigstring`. OpenJK compatibility callbacks change shared animation or saber data and advertise fix settings. Compare separately with release defaults.
- new `modes.match-identity` · JK3MP × 2 · `G_CacheGametype`, `G_CacheMapname`. Resolve level and gametype strings for match consumers before mode-specific checks.
- new `bots.mass-removal` · JK3MP × 1 · `G_KickAllBots`. Server issues kick commands for bot slots as a group rather than choosing an individual replacement.
- new `modes.intermission-camera` · JK2MP × 1, JK3MP × 1 · `FindIntermissionPoint`. Choose intermission origin, fallback spawn and target-facing view before applying the player pose.
- supporting `mission.guilt-deadline` · JK2SP × 1, JK3SP × 1 · `G_PlayerGuiltDeath`. Campaign guilt deadline resolves delayed player death independently of the original friendly damage.
- excluded · JK3MP × 21 · `G_ICARUS_GetFloat`, `G_ICARUS_Lerp2Start`, `_G_ROFF_NotetrackCallback`. Academy MP shared-buffer exports forward engine requests. Evaluate gameplay in the dispatched script, navigation and notetrack handlers.
- new `mission.roff-event` · JK2MP × 1, JK3MP × 1 · `G_ROFF_NotetrackCallback`. Dispatch authored cues at a motion track frame independently of loading the path.
- excluded · JK3MP × 1 · `G_PlayerHasCustomSkeleton`. Stub query supplies no per-model skeleton selection.
- new `modes.dispenser-transfer` · JK3MP × 2 · `G_CanUseDispOn`, `G_UseDispenserOn`. Check recipient eligibility and grant health or ammunition on dispenser use.
- new `modes.siege-repair` · JK3MP × 1 · `TryHeal`. Siege use checks which damaged targets the acting class can repair before restoring health.
- new `network.scaled-health` · JK3MP × 1 · `G_ScaleNetHealth`. Scale high health totals for replicated display independently of authoritative damage.
- new `presentation.speech-event` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `G_SpeechEvent`. Compare cinematic skip suppression with MP event forwarding before treating speech as ordinary sound.
- new `world.hull-clearance` · JK2SP × 2, JK3MP × 2, JK3SP × 3 · `G_CheckInSolid`, `G_CheckInSolidTeleport`, `G_ExpandPointToBBox`. Overlap and teleport checks adjust placement or reject an obstructed hull.
- supporting `world.use-trace` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 5 · `CanUseInfrontOf`, `G_IsTriggerUsable`, `ValidUseTarget`. Use dispatch checks facing, trigger flags and valid activation scripts before firing a target.
- supporting `network.command-events` · JK2MP × 1, JK3MP × 1 · `G_AddPredictableEvent`. Queue a predictable event on player state before client event consumption.
- supporting `presentation.effect-player` · JK2MP × 1, JK2SP × 9, JK3MP × 1, JK3SP × 11 · `G_PlayEffect`, `G_PlayEffect@6`, `G_StopEffect@2`. Effect requests select origins, directions or attached instances and stop matching playback.
- new `presentation.world-sound` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `G_SoundAtLoc`, `G_SoundAtSpot`. World-space sounds use the supplied origin independently of moving actor emitters.
- supporting `presentation.sound-tracking` · JK2MP × 2, JK3MP × 1 · `G_SoundTempEntity`, `GetTrackerEnt`. Sound dispatch selects positional events or tracking entities for playback and lifetime control.
- new `presentation.camera-shake` · JK2MP × 1, JK3MP × 1 · `G_ScreenShake`. Emit shake intensity and duration for affected views independently of damage.
- new `network.team-command` · JK2MP × 1, JK3MP × 1 · `G_TeamCommand`. Team filter selects the recipients of a server command before transport.
- new `world.activation-state` · JK2SP × 5, JK3SP × 5 · `G_SetActiveState`, `SP_target_deactivate`, `target_deactivate_use`. Activation and deactivation targets toggle named entities for later use.
- new `world.random-target` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `G_PickTarget`. Choose among matching target names and handle missing destinations before entity-specific activation.
- new `presentation.bolt-surface-removal` · JK2SP × 2, JK3SP × 2 · `G_SetBoltSurfaceRemoval`, `removeBoltSurface`. Attachment removal updates model surface visibility separately from the damage decision.
- new `systems.npc-client-storage` · JK3MP × 3 · `G_AllocateVehicleObject`, `G_CleanAllFakeClients`, `G_CreateFakeClient`. Manage backing client and vehicle objects for non-player entities across allocation and teardown.
- excluded · JK2MP × 3, JK2SP × 3, JK3MP × 6, JK3SP × 4 · `G_BSPIndex`, `G_IconIndex`, `G_SoundSetIndex`. Resource name indexing and configstring lookup provide handles to gameplay callers.
- excluded · JK2MP × 3, JK2SP × 4, JK3MP × 4, JK3SP × 3 · `G_ClearTrace`, `ShortestLineSegBewteen2LineSegs`, `tv`. Reusable trace, spatial query and vector helpers supply inputs. Consumers set the action and thresholds.
- excluded · JK2SP × 1, JK3SP × 1 · `Svcmd_Use_f`. Developer console activation entry bypasses ordinary player interaction selection.

## Retail-first scope review

### Scope systems-client-commands

**Dispatch client console requests and resolve player arguments** · `systems.client-commands`

Compare recipient lookup and argument parsing separately from movement command replay. The Academy server adds integer and command-table tests.

- **JK2SP** · applies · ClientCommand identifies a client request and resolves argument text and recipients for the command handlers. This is independent of movement input. `game/g_cmds.cpp:ClientCommand`, `game/g_cmds.cpp:ClientNumberFromString`, `game/g_cmds.cpp:ConcatArgs`, `game/g_cmds.cpp:SanitizeString`
- **JK2MP** · applies · ClientCommand identifies a client request and resolves argument text and recipients for the command handlers. This is independent of movement input. `game/g_cmds.c:ClientCommand`, `game/g_cmds.c:ClientNumberFromString`, `game/g_cmds.c:ConcatArgs`, `game/g_cmds.c:SanitizeString`
- **JK3SP** · applies · ClientCommand identifies a client request and resolves argument text and recipients for the command handlers. This is independent of movement input. `game/g_cmds.cpp:ClientCommand`, `game/g_cmds.cpp:ClientNumberFromString`, `game/g_cmds.cpp:ConcatArgs`, `game/g_cmds.cpp:SanitizeString`
- **JK3MP** · applies · ClientCommand identifies a client request and resolves argument text and recipients for the command handlers. This is independent of movement input. `game/g_cmds.c:ClientCommand`, `game/g_cmds.c:ClientNumberFromString`, `game/g_cmds.c:ConcatArgs`, `game/g_cmds.c:StringIsInteger`, `game/g_cmds.c:cmdcmp`

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay).

### Scope systems-cvar-registration

**Register gameplay defaults and cvar flags** · `systems.cvar-registration`

Q4 constructs native cvars before level population. Compare registration values separately from the change callbacks in systems.server-cvar-change.

- **JK2SP** · applies · Game startup installs defaults and flags before later changes are observed. `game/g_main.cpp:G_Cvar_Create`, `game/g_main.cpp:G_InitCvars`
- **JK2MP** · applies · Game startup installs defaults and flags before later changes are observed. `game/g_main.c:G_RegisterCvars`
- **JK3SP** · applies · Game startup installs defaults and flags before later changes are observed. `game/g_main.cpp:G_Cvar_Create`, `game/g_main.cpp:G_InitCvars`
- **JK3MP** · applies · Game startup installs defaults and flags before later changes are observed. `game/g_cvar.c:G_RegisterCvars`

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope systems-entity-occupancy

**Reset entity occupancy and test available slots** · `systems.entity-occupancy`

SP clears occupancy at startup. MP tests for free slots. The JK3SP PInUse2 body is commented out. Neither operation validates deferred references.

- **JK2SP** · applies · Slot clearing, availability and capacity checks condition allocation before an entity starts thinking. `game/g_main.cpp:ClearAllInUse`, `game/g_main.cpp:PInUse2`
- **JK2MP** · applies · Slot clearing, availability and capacity checks condition allocation before an entity starts thinking. `game/g_utils.c:G_EntitiesFree`
- **JK3SP** · applies · Slot clearing, availability and capacity checks condition allocation before an entity starts thinking. `game/g_main.cpp:ClearAllInUse`
- **JK3MP** · applies · Slot clearing, availability and capacity checks condition allocation before an entity starts thinking. `game/g_utils.c:G_EntitiesFree`

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope systems-legacy-fix-switches

**Publish OpenJK legacy animation and saber fixes** · `systems.legacy-fix-switches`

These compatibility switches belong to OpenJK. Keep them separate from release behavior even when the data they patch are shared.

- **JK2SP** · excluded · The comparison is specific to the OpenJK Academy multiplayer legacy-fix configstring.
- **JK2MP** · excluded · The comparison is specific to the OpenJK Academy multiplayer legacy-fix configstring.
- **JK3SP** · excluded · The comparison is specific to the OpenJK Academy multiplayer legacy-fix configstring.
- **JK3MP** · applies · OpenJK compatibility callbacks change shared animation or saber data and advertise fix settings. Compare separately with release defaults. `game/g_cvar.c:CVU_FixRunWalkAnims`, `game/g_cvar.c:CVU_FixSaberMoveData`, `game/g_cvar.c:CVU_FixWeaponAttackAnim`, `game/g_cvar.c:UpdateLegacyFixesConfigstring`

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope systems-level-shutdown

**Release level-owned state on shutdown** · `systems.level-shutdown`

Trace idGameLocal::MapShutdown through session teardown. History 5c5de5caa changed disconnect cleanup. Verify what survives before linking to campaign travel.

- **JK2SP** · applies · Shutdown releases level state and runs mode-specific cleanup independently of next-map selection. `game/g_main.cpp:ShutdownGame`
- **JK2MP** · applies · Shutdown releases level state and runs mode-specific cleanup independently of next-map selection. `game/g_main.c:G_ShutdownGame`
- **JK3SP** · applies · Shutdown releases level state and runs mode-specific cleanup independently of next-map selection. `game/g_main.cpp:ShutdownGame`
- **JK3MP** · applies · Shutdown releases level state and runs mode-specific cleanup independently of next-map selection. `game/g_main.c:G_ShutdownGame`

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope systems-level-startup

**Order level initialization before world population** · `systems.level-startup`

Trace idGameLocal::InitFromNewMap and rvInstance::Populate into SpawnMapEntities. Startup orders state before the first frame and also runs on a fresh match.

- **JK2SP** · applies · Game initialization orders level state setup and world population before the frame loop. `game/g_main.cpp:InitGame`
- **JK2MP** · applies · Game initialization orders level state setup and world population before the frame loop. `game/g_main.c:G_InitGame`
- **JK3SP** · applies · Game initialization orders level state setup and world population before the frame loop. `game/g_main.cpp:InitGame`
- **JK3MP** · applies · Game initialization orders level state setup and world population before the frame loop. `game/g_main.c:G_InitGame`

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope systems-npc-client-storage

**Manage server-side client storage for Academy NPCs and vehicles** · `systems.npc-client-storage`

Check ownership of fake client slots through cleanup separately from player connection state and rider input.

- **JK2SP** · applies · NPC_Spawn_Go allocates a gclient_t through G_Alloc for the new entity. This is level-owned backing storage, independent of connected slots. `game/NPC_spawn.cpp:NPC_Spawn_Go`
- **JK2MP** · excluded · ClientConnect and bot allocation consume real player slots. The Outcast server has no Academy NPC or vehicle fake-client store.
- **JK3SP** · applies · NPC_Spawn_Do allocates the client under TAG_G_ALLOC. The walker factory allocates Vehicle_t separately from the network-only fake-client pool. `game/NPC_spawn.cpp:NPC_Spawn_Do`
- **JK3MP** · applies · Manage backing client and vehicle objects for non-player entities across allocation and teardown. `game/g_utils.c:G_AllocateVehicleObject`, `game/g_utils.c:G_CleanAllFakeClients`, `game/g_utils.c:G_CreateFakeClient`

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope systems-save-eligibility

**Gate campaign saves on camera and delayed death state** · `systems.save-eligibility`

Both GameAllowedToSaveHere exports require !in_camera and !killPlayerTimer. This precedes saving objects or restoring script tasks.

- **JK2SP** · applies · Reject a campaign save while a camera owns the scene or the deferred player kill timer is active. `game/g_savegame.cpp:GameAllowedToSaveHere`
- **JK2MP** · excluded · Multiplayer match continuity uses session and snapshot state without the campaign save gate.
- **JK3SP** · applies · Reject a campaign save while a camera owns the scene or the deferred player kill timer is active. `game/g_savegame.cpp:GameAllowedToSaveHere`
- **JK3MP** · excluded · Multiplayer match continuity uses session and snapshot state without the campaign save gate.

Discovery evidence in [retail first services](jkx-systems-source-inventory.md#retail-first-services).

### Scope systems-server-commands

**Route server console commands and resolve command subjects** · `systems.server-commands`

The issuer is the server console. Check permissions there independently of client request parsing.

- **JK2SP** · applies · ConsoleCommand handles server-side command dispatch and server client lookup separately from player movement and user commands. `game/g_svcmds.cpp:ClientForString`, `game/g_svcmds.cpp:ConsoleCommand`, `game/g_svcmds.cpp:svcmdcmp`
- **JK2MP** · applies · ConsoleCommand handles server-side command dispatch and server client lookup separately from player movement and user commands. `game/g_svcmds.c:ClientForString`, `game/g_svcmds.c:ConsoleCommand`
- **JK3SP** · applies · ConsoleCommand handles server-side command dispatch and server client lookup separately from player movement and user commands. `game/g_svcmds.cpp:ConsoleCommand`, `game/g_svcmds.cpp:svcmdcmp`
- **JK3MP** · applies · ConsoleCommand handles server-side command dispatch and server client lookup separately from player movement and user commands. `game/g_svcmds.c:ClientForString`, `game/g_svcmds.c:ConsoleCommand`, `game/g_svcmds.c:svcmdcmp`

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay).

### Scope systems-timer-cleanup

**Clear named timers when the owning entity resets** · `systems.timer-cleanup`

Trace explicit removal, pooled entries and level reset. Reusing an entity slot must not revive an old deadline.

- **JK2SP** · applies · Remove per-entity timer entries on explicit removal or slot reset so a later occupant cannot inherit a deadline. `game/G_Timer.cpp:TIMER_Clear@1`, `game/G_Timer.cpp:TIMER_Clear@2`, `game/G_Timer.cpp:TIMER_Clear@3`, `game/G_Timer.cpp:TIMER_GetNew`, `game/G_Timer.cpp:TIMER_Remove`, `game/G_Timer.cpp:TIMER_RemoveHelper`
- **JK2MP** · excluded · G_InitGame resets level data and ClientSpawn resets client state. There is no per-entity named timer pool to unlink or clear.
- **JK3SP** · applies · Remove per-entity timer entries on explicit removal or slot reset so a later occupant cannot inherit a deadline. `game/G_Timer.cpp:TIMER_Clear@1`, `game/G_Timer.cpp:TIMER_Clear@2`, `game/G_Timer.cpp:TIMER_GetNew`, `game/G_Timer.cpp:TIMER_Remove`, `game/G_Timer.cpp:TIMER_RemoveHelper`
- **JK3MP** · applies · Remove per-entity timer entries on explicit removal or slot reset so a later occupant cannot inherit a deadline. `game/g_timer.c:TIMER_Clear`, `game/g_timer.c:TIMER_GetNew`, `game/g_timer.c:TIMER_Remove`, `game/g_timer.c:TIMER_RemoveHelper`

Discovery evidence in [retail first services](jkx-systems-source-inventory.md#retail-first-services).

### Scope systems-timer-expiry

**Test named deadlines and admit timer restarts** · `systems.timer-expiry`

A missing key can permit a restart while failing an existence-sensitive completion query. Compare these callers separately from timer storage cleanup.

- **JK2SP** · applies · Distinguish a missing timer from an expired timer. Done admits absence and Done2 rejects it. Compare the strict deadline before permitting restart. `game/G_Timer.cpp:TIMER_Done`, `game/G_Timer.cpp:TIMER_Done2`, `game/G_Timer.cpp:TIMER_Exists`, `game/G_Timer.cpp:TIMER_Get`, `game/G_Timer.cpp:TIMER_GetExisting`, `game/G_Timer.cpp:TIMER_Set`, `game/G_Timer.cpp:TIMER_Start`
- **JK2MP** · excluded · Outcast MP compares dedicated fields against level.time and pmove command time. It has no TIMER_Start or remove-on-expiry key lookup.
- **JK3SP** · applies · Distinguish a missing timer from an expired timer. Done admits absence and Done2 rejects it. Compare the strict deadline before permitting restart. `game/G_Timer.cpp:TIMER_Done`, `game/G_Timer.cpp:TIMER_Done2`, `game/G_Timer.cpp:TIMER_Exists`, `game/G_Timer.cpp:TIMER_Get`, `game/G_Timer.cpp:TIMER_GetExisting`, `game/G_Timer.cpp:TIMER_Set`, `game/G_Timer.cpp:TIMER_Start`
- **JK3MP** · applies · Distinguish a missing timer from an expired timer. Done admits absence and Done2 rejects it. Compare the strict deadline before permitting restart. `game/g_timer.c:TIMER_Done`, `game/g_timer.c:TIMER_Done2`, `game/g_timer.c:TIMER_Exists`, `game/g_timer.c:TIMER_Get`, `game/g_timer.c:TIMER_GetExisting`, `game/g_timer.c:TIMER_Set`, `game/g_timer.c:TIMER_Start`

Discovery evidence in [retail first services](jkx-systems-source-inventory.md#retail-first-services).

### Retail assignment corrections

Academy MP UI_StartServerRefresh uses GetMonthAbbrevString to format the server browser timestamp. Move this anchor from presentation.save-list to presentation.server-refresh and keep the five campaign save handlers together.

### Menu compilation and tier scope

Both multiplayer UI_DrawTier callbacks read ui_currentTier to display the arena tier. Move these definitions from presentation.postgame-record to presentation.arena-list. In code/ui/ui_connect.cpp the JK2_MODE guard excludes UI_DrawThumbNail from Academy SP. Keep the active connection callbacks separate.

## Retail-first implementation review

Source comparison against `3f31f11e2`. Each block names the primary implementation under review. The linked scope lists the retail functions and variant exclusions. A primary owner does not establish a one-to-one binding for every helper. Runtime tests and unconfirmed axes remain separate.

### Implementation systems-client-commands

[Dispatch client console requests and resolve player arguments](#scope-systems-client-commands)

- **JK2SP, JK3SP** · partial · `systems.client-commands.sp.owner1` · `src/game/gamesys/SysCmds.cpp:Cmd_ForceBinding_f`. InitConsoleCommands routes Force arguments through Cmd_ForceBinding_f to the local player. This covers a subset of ClientCommand. It does not settle recipient lookup or the complete command table.
- **JK2MP, JK3MP** · partial · `systems.client-commands.mp.owner2` · `src/game/Game_network.cpp:idGameLocal::ServerProcessReliableMessage`. Q4 decodes client requests by reliable message type on the server. Check name sanitization and argument routing against each Raven text command before treating the sets as equal.

### Implementation systems-cvar-registration

[Register gameplay defaults and cvar flags](#scope-systems-cvar-registration)

- **JK2SP, JK3SP** · partial · `systems.cvar-registration.sp.owner1` · `src/game/Game_local.cpp:idGameLocal::Init`. Q4 initializes the cvar system and applies module-mode defaults via idModeCVar before map population. Raven flag and default coverage still needs a per-cvar comparison.
- **JK2MP, JK3MP** · partial · `systems.cvar-registration.mp.owner2` · `src/game/Game_local.cpp:idGameLocal::Init`. Q4 initializes the cvar system and applies module-mode defaults via idModeCVar before map population. Raven flag and default coverage still needs a per-cvar comparison.

### Implementation systems-entity-occupancy

[Reset entity occupancy and test available slots](#scope-systems-entity-occupancy)

- **JK2SP, JK3SP** · implemented · `systems.entity-occupancy.sp.owner1` · `src/game/Game_local.cpp:idGameLocal::MapClear`. Level teardown unregisters occupants and resets firstFreeIndex. RegisterEntity subsequently tests live slots. Q4 uses the entity table directly instead of maintaining the campaign in-use bitset.
- **JK2MP, JK3MP** · partial · `systems.entity-occupancy.mp.owner2` · `src/game/Game_local.cpp:idGameLocal::RegisterEntity`. Q4 scans from firstFreeIndex on allocation and errors on exhaustion. Raven G_EntitiesFree supplies a preflight availability result to callers. The allocation guard does not supply that query.

### Implementation systems-legacy-fix-switches

[Publish OpenJK legacy animation and saber fixes](#scope-systems-legacy-fix-switches)

- **JK3MP** · originally recorded as missing. [G0](#g0-configuration) traces the existing gait and saber switches and adds the third OpenJK option.

### Implementation systems-level-shutdown

[Release level-owned state on shutdown](#scope-systems-level-shutdown)

- **JK2SP, JK3SP** · implemented · `systems.level-shutdown.sp.owner1` · `src/game/Game_local.cpp:idGameLocal::MapShutdown`. JKX clears the title, alert pool and squads before the empty-map return and frees campaign portraits on the active path. Q4 clears level objects and shuts down the camera rig. See dc505dc90 and 5c5de5caa.
- **JK2MP, JK3MP** · implemented · `systems.level-shutdown.mp.owner2` · `src/game/Game_local.cpp:idGameLocal::MapShutdown`. JKX clears the title, alert pool and squads before the empty-map return and frees campaign portraits on the active path. Q4 clears level objects and shuts down the camera rig. See dc505dc90 and 5c5de5caa.

### Implementation systems-level-startup

[Order level initialization before world population](#scope-systems-level-startup)

- **JK2SP, JK3SP** · implemented · `systems.level-startup.sp.owner1` · `src/game/Game_local.cpp:idGameLocal::InitFromNewMap`. Q4 selects the game type, loads the map, initializes scripts and populates entities in that order. JKX resolves world title inside LoadMap before script initialization (dc505dc90). Check the fresh-map path separately from save restore.
- **JK2MP, JK3MP** · implemented · `systems.level-startup.mp.owner2` · `src/game/Game_local.cpp:idGameLocal::InitFromNewMap`. Q4 selects the game type, loads the map, initializes scripts and populates entities in that order. JKX resolves world title inside LoadMap before script initialization (dc505dc90). Check the fresh-map path separately from save restore.

### Implementation systems-npc-client-storage

[Manage server-side client storage for Academy NPCs and vehicles](#scope-systems-npc-client-storage)

- **JK3MP** · missing. The Academy server allocates backing client and vehicle records for non-player entities. JKX cinematic spawning rejects MP and rvBotManager allocates actual player slots. Neither supplies the NPC allocation and teardown path.

Additional variants reviewed against `2909bd671`

- **JK2SP** · implemented · `systems.npc-client-storage.sp.owner1` · `src/game/Game_local.cpp:idGameLocal::SpawnEntityDef@1`. MouseSpawner uses SpawnEntityDef to allocate a separate actor, invoking CreateInstance and CallSpawn (c54fdfc3e). RegisterEntity assigns a non-client slot for ordinary spawns. Actor state has entity lifetime and does not borrow a connected client.
- **JK3SP** · implemented · `systems.npc-client-storage.sp.owner1` · `src/game/Game_local.cpp:idGameLocal::SpawnEntityDef@1`. CinematicSpawner::Event_Activate creates an idAI through SpawnEntityDef. The inherited CreateInstance and CallSpawn path owns each actor separately and jkxMount uses rvVehicleAnimated storage. Neither requires a network fake-client pool.

### Implementation systems-save-eligibility

[Gate campaign saves on camera and delayed death state](#scope-systems-save-eligibility)

- **JK2SP, JK3SP** · partial · `systems.save-eligibility.sp.owner1` · `src/game/Player.cpp:idPlayer::StartGuiltDeathTimer`. JKX posts the delayed death and sends objectiveFailed. Q4 idSessionLocal::SaveGame rejects failed missions and manual saves in a cinematic. Check the interval before session command delivery and the ST_AUTO exception against the direct retail timer gate.

### Implementation systems-server-commands

[Route server console commands and resolve command subjects](#scope-systems-server-commands)

- **JK2SP, JK3SP** · partial · `systems.server-commands.sp.owner1` · `src/game/gamesys/SysCmds.cpp:idGameLocal::InitConsoleCommands`. Q4 registers named server handlers including gameKick. JKX adds Force and saber commands to the same dispatcher. The handler set and client name lookup need separate comparison with ConsoleCommand.
- **JK2MP, JK3MP** · partial · `systems.server-commands.mp.owner2` · `src/game/gamesys/SysCmds.cpp:idGameLocal::InitConsoleCommands`. Q4 registers named server handlers including gameKick. JKX adds Force and saber commands to the same dispatcher. The handler set and client name lookup need separate comparison with ConsoleCommand.

### Implementation systems-timer-cleanup

[Clear named timers when the owning entity resets](#scope-systems-timer-cleanup)

- **JK2SP, JK3SP** · partial · `systems.timer-cleanup.sp.owner1` · `src/game/Game_local.cpp:idGameLocal::UnregisterEntity`. Entity removal retires the Q4 slot and its generation. JKX stores AI deadlines on the actor, so another occupant has its own dictionary. This does not cover explicit removal on a live actor.
- **JK3MP** · missing. Academy server entity teardown clears named timers before slot reuse. The JKX NPC script adapter rejects MP (6521766f1). Native entity event cleanup does not own the Academy named timer pool.

### Implementation systems-timer-expiry

[Test named deadlines and admit timer restarts](#scope-systems-timer-expiry)

- **JK2SP, JK3SP** · partial · `systems.timer-expiry.sp.owner1` · `src/game/jkx/ai/JediTactics.h:JediTimerActive`. JediWalkButton and the combat loop read actor deadlines. A zero value is inactive and equality still holds. This covers ordinary TIMER_Done but does not establish TIMER_Done2 removal or its missing-key rule.
- **JK3MP** · missing. Academy TIMER_Done accepts absence and TIMER_Done2 rejects it before checking expiry. The JKX NPC script adapter rejects MP (6521766f1). Q4 event deadlines provide neither named lookup nor the two absence policies.

## Open outcome review at d4b7b7584

These findings trace the remaining open outcomes to active callers or missing dependencies. Each block identifies the primary owner for comparison. Source findings do not establish runtime verification.

### Review systems-save

- **JK2SP, JK3SP** · Preserve all pending script tasks · partial · `src/game/Game_local.cpp:idGameLocal::SaveGame` · `systems.save.sp.1`. SaveGame preserves the object graph. idThread saves waitingForThread and waitingFor, and ScriptRunner persists runner data. This supports resuming waits but leaves nested task cancellation and joins unqualified. [Prior evidence](#systems-save)

### Review systems-spawn-shield

- **JK2MP** · Apply start or mode exceptions to the ordinary grant · partial · `src/game/jkx/mp/Player.cpp:jkxMultiplayerPlayer::SpawnToPoint` · `systems.spawn-shield.mp.1`. SpawnToPoint restricts the quarter grant to arenaLoadout. Outcast ClientSpawn writes STAT_ARMOR from max health without that DM restriction. The explicit prediction arsenal remains separate. [Prior evidence](#academy-starting-shields)

### Review systems-campaign-start

- **JK2SP, JK3SP** · Choose a campaign entry and reject occupied candidates · partial · `src/game/Game_local.cpp:idGameLocal::SelectSpawnPoint` · `systems.campaign-start.sp.review1`. The SP selector takes the first start. The MP telefrag test does not provide named campaign entry and occupied-start retry. [Prior evidence](#scope-systems-campaign-start)

### Review systems-client-end-frame

- **JK2SP, JK3SP** · Order client effects and feedback before publishing health · partial · `src/game/Player.cpp:idPlayer::Think` · `systems.client-end-frame.sp.review1`. Think updates air and HUD on the player tick and Damage handles immediate feedback separately. No final post-world pass enforces the retail health and feedback order. [Prior evidence](#scope-systems-client-end-frame)
- **JK2MP, JK3MP** · Order client effects and feedback before publishing health · partial · `src/game/Player.cpp:idPlayer::Think` · `systems.client-end-frame.mp.review2`. Think branches for spectators and updates air on the server. Snapshot publication and damage feedback are separate from that tick so final health ordering differs. [Prior evidence](#scope-systems-client-end-frame)

### Review systems-server-cvar-change

- **JK2MP, JK3MP** · Dispatch server setting changes and announce tracked values · partial · `src/game/Game_local.cpp:idGameLocal::SetServerInfo` · `systems.server-cvar-change.mp.review1`. SetServerInfo distributes changed settings. [G0](#g0-configuration) adds independent change announcements. [Prior evidence](#scope-systems-server-cvar-change)

### Review systems-trajectory-sampling

- **JK2SP, JK3SP** · Evaluate trajectory position and velocity at a requested time · partial · `src/game/Mover.cpp:idMover::BeginMove` · `systems.trajectory-sampling.sp.review1`. BeginMove programs native parametric movement. Evaluate samples bounded interpolation and extrapolation at endTimeMSec. This covers mover position, leaving arbitrary-time derivatives and gravity consumers outside this mapping. [Prior evidence](#scope-systems-trajectory-sampling)
- **JK2MP, JK3MP** · Evaluate trajectory position and velocity at a requested time · partial · `src/game/Mover.cpp:idMover::BeginMove` · `systems.trajectory-sampling.mp.review2`. BeginMove programs native parametric movement. Evaluate samples bounded interpolation and extrapolation at endTimeMSec. This covers mover position, leaving arbitrary-time derivatives and gravity consumers outside this mapping. [Prior evidence](#scope-systems-trajectory-sampling)

### Review systems-weapon-damage-stats

- **JK2SP, JK3SP** · Credit damage and kills to mission weapon statistics · missing. Damage and kill processing do not accumulate a campaign weapon score from inflictor or damage type plus a kill bonus. Multiplayer awards cannot supply it. [Prior evidence](#scope-systems-weapon-damage-stats)

### Review systems-weapon-use-time

- **JK2SP, JK3SP** · Accrue equipped seconds in mission weapon statistics · missing. Think runs player timers without accumulating equipped seconds by weapon into mission statistics. Current weapon selection alone cannot recover this duration. [Prior evidence](#scope-systems-weapon-use-time)

### Review systems-force-use-stats

- **JK2SP** · Count campaign uses by Force power · partial · `src/game/jkx/weapon/WeaponSaber.cpp:SpendSaberThrowForce` · `systems.force-use-stats.sp.review1`. SpendSaberThrowForce increments forceUsed_saber_throw at launch. RecordPower rejects an Outcast campaign so ordinary powers lack the corresponding counter. [Prior evidence](#reverse-systems-force-use-stats)
- **JK3SP** · Count campaign uses by Force power · partial · `src/game/jkx/jk3sp/script/Campaign.cpp:jkxCampaign::RecordPower` · `systems.force-use-stats.sp.review2`. RecordPower (2f656ea6c) counts local Academy casts from PlayerForce, Throw, Powers and ForceJump for the victory report. Saber throw counts separately and the per-site calls do not establish all activation paths. [Prior evidence](#reverse-systems-force-use-stats)

### Actor deadlines

P0, systems.timer-expiry and systems.timer-cleanup. G_Timer in both SP releases and Academy MP distinguishes a missing timer (Done succeeds, Done2 fails) from a deadline strictly before now. Done2 can delete an expired timer. Outcast MP has no corresponding named pool. The Q4 simulation tick, event pump and slot generation remain the owners of frame dispatch and entity identity in all four variants.

The first live consumer of [TimerDone2](../../src/game/jkx/gamesys/Timer.h "TimerDone2") is Academy SP Howler. It previously allowed a replacement attack at equality. Retire the timer after the damage check and cancel the old attack on pain. Other actors and MP NPC dispatch remain separate. Release compiled. Combat policy checks cover absence, equality, expiry and removal. Yavin1b patrol and companion encounters are queued for live qualification.

### Campaign objective travel

P0, systems.travel.sp.1 and .2. Raven G_WriteClientSessionData and G_ReadSessionData in g_session.cpp transfer all objective slots in Outcast and only LIGHTSIDE_OBJ in Academy. [SavePersistantInfo](../../src/game/Player.cpp "idPlayer::SavePersistantInfo") previously exported every obj_ key. Retain the Academy alignment mirror and initialization marker so ICARUS can read a hidden alignment without restoring a mission page. Current-map saves still use Q4 object serialization.

P0 Release compilation and openq4-jk2-combat-policy passed for travel, deadlines and respawn. The live campaign-selection fixture checks that a successful Rancor objective disappears while alignment survives. Group this with cross-title reload, Howler and MP respawn checks.

Startup resolves the map title before population and shutdown clears campaign actors and effects. The separate campaign-start selector still lacks named destination transport through conversion and level changes. The SP start's spawn_target activates an outgoing link. It cannot identify an incoming destination. Nested ICARUS joins and end-frame feedback ordering remain open outside these actor prerequisites.

### P0 integrated results

Release a0f9c1509, staged DLL SHA-256 `2429BFA5B6B05D6BB26AF4CBAE95C09A570309A4A1D6491B35CF6107BA881C87`. LLVM 23.1.7. Muted Vulkan 720p secondary display and isolated profiles. The native combat policy and Raven text fixtures passed. [Identity and animation results](jkx-player-source-inventory.md#p1-and-p2-integrated-results) use the same build.

| Scope | Fixture | Observed result |
|---|---|---|
| JK3SP objective travel | jkx_campaign_selection | Successful T2_RANCOR_OBJ2 cleared on travel. LIGHTSIDE_OBJ 2, alignment 1 and initialization survived. |
| JK3SP actor deadlines | jkx_yavin_exit --mode patrol and jkx_yavin_companion --howlers | Scout acquired and attacked. Encounter count reached zero from three. Exact equality and timer removal were native fixture checks. |
| JK2SP and JK3SP lifetime | jkx_title_runtime --switch | Restored mixed actors and crossed titles. Pit and Pit2 started with armor 0 and 100 respectively. |
| JK2MP stance | jkx_mp_prediction --respawn | After Speed and death both peers retained committed style 3 on life 3 with an empty queue, full health and energy. |
| JK3MP spawn | jkx_mp_prediction --academy-spawn ffa2 --clients 2 --academy-skins | Both clients agreed with authority on jump frame and apex. Death retention belongs to the separate Outcast case. |

### Nested task ownership

Both SP sequencers replace a receiver's pending work on AFFECT FLUSH (85f5846 Sequencer.cpp around 2104, d71d53e around 2217). In JKX, children created through either interpreter thread constructor inherited cinematic scope and ICARUS membership but lost the receiver. Carry its spawn ID so FlushActorCallbacks finds those children even after reload. Native thread serialization already includes actorOwner, waitingForThread and interruption references. No new save fields.

Release compiled. Queue `jkx_task_restore.py` on Pit and Yavin1b. Verify an independent nested join, a flushed sibling and one delayed runner on each side of a real restore. INSERT, task-specific waits and failure interruptions need separate evidence.

### Manual save gates

Both Raven releases (85f5846 and d71d53e) check GameAllowedToSaveHere for manual saves in server/sv_savegame.cpp. SG_WriteSavegame bypasses this check for autosaves. The live EV_Player_GuiltDeath event now supplies the countdown state before session delivery. The session removes this query flag from travel and save data. Only ST_AUTO bypasses the camera and countdown gates. Real objective failure still occurs at the delayed death. Source and Release compilation reviewed. The Pit ally-guilt fixture checks the manual rejection and autosave continuation.

### Receiver lifetime

G_FreeEntity in Raven 85f5846 and d71d53e frees the actor's sequencer. Before reusing a slot JKX now cancels the receiver's suspended callbacks, including nested work, and wakes other receivers waiting on the removed mover. A self-INSERT yields at AFFECT until the child's return, following CSequencer::Affect. Existing cinematic cancellation and FLUSH share the single-removal guard. MP unregister behavior is unchanged. Release compiled. The two-title task fixture records insert order and cancellation across reload.

### Carried deployables

Both SV_Player_EndOfLevelSave variants preserve inventory counts. JKX already restores persistent keys via RestorePersistantInfo, but Q4's inventory export omitted the separately stored sentry count and Academy seeker count. SavePersistantInfo now exports those counters without transferring active actors. Release compiled. The campaign-selection fixture checks both counters, hilt names, blade masks and colors independently of later console defaults.

### Saved campaign selection

Both versions of CG_WriteTheEvilCGHackStuff preserve Force and inventory selection. JKX stores those selections in the player's save dictionary and excludes transient HUD timers and multiplayer userinfo. With staged E6362F5A5E64 the two-title selector test restored pull after changing the default to speed. A later manual edit selected speed. Academy also restored item 4 and cycled to 3. The campaign-selection fixture retained both saber names, colors, the disabled offhand blade, two sentries and three seekers across travel.

### Saved task continuation

On Pit and Yavin1b, staged F0F00F178F80 restored the correct player stamp after an intervening change. Each restored receiver completed its surviving nested join, inserted callbacks in return order, the delayed event, voice wait and active 59-unit ROFF once. No cancelled child resumed. Removing a receiver released its independent observer. Dynamic receivers require sys.getEntity lookup after spawn. This checks scheduling, not audible playback.

Luke intercepted most shots in the first save-gate run. The dedicated guilt fixture now delivers confirmed player hits through normal damage dispatch. The separate ally-turn fixture retains real E-11 fire. The first confirmed-hit run rejected all four forbidden saves and restored the automatic one. The exit probe itself was still pending at save and repeated on load. The fixture now yields before saving. A clean rerun remains due.

### Named actor deadlines

Raven 85f5846 and d71d53e G_Timer.cpp and OpenJK retain a live timer on its final millisecond. Both campaigns now apply that rule to trooper posture, blocked fire, chatter, droid attack and infantry aim. NPC_AimAdjust starts a missing timer without improving aim. Academy applies the same test to Boba's attack and jetpack decisions, rocket flight, troop spacing and Howler gait. Pain clears the old Howler stance when choosing pursuit or retreat. These changes leave native fire delays, flight time and physics clocks independent.

The Release build passed. An earlier Yavin1b run reached three, two, one and zero living Howlers. That observation covers encounter progress only. Exact equality and missing names are deterministic policy checks.

The follow-up connects TIMER_Start to Jedi duck admission in both titles. Repetition consumes no new deadline. At first death, after OnDeath, each family clears only its audited combat timer keys. Actor teardown releases dictionary storage. A Howler's walking deadline and another actor's walking control therefore remain distinct. The pinned player_die paths clear timers after death behavior. Academy MP calls TIMER_Clear2 there too, but its non-player AI has no active JKX multiplayer spawn route. Player bots never receive that actor timer table.

The campaign batch passed all four native suites (combat policy, saber sweep, Raven text and BSP). With E8E8500C4949 Jan released a living target marked notarget and fired after reacquisition. The Reborn route initially saw no target, then missed the initial landing sample when the actor started on the floor. The fixture now allows the opening to finish and settles Kyle before spawning the opponent above floor snap range inside the original barriers. With the original assertions intact, both were grounded at 6832 ms, the hunter jumped toward a distinct waypoint at 7472 ms and landed at Z 1648.25 at 9184 ms. No map or combat logic changed for this test.

### Campaign start pool

Both Raven SP g_client implementations alias ordinary starts and deathmatch starts. JKX preserves original start order, checks living actors before placement and excludes reserved target names. The nearest candidate is independent of the 128 eligible slots. Reroll once if drawn. The first map start is the only all-blocked fallback and must be unnamed. A single possible result does not advance Q4's shared random stream.

The converter distinguishes incoming source_targetname from outgoing spawn_target. The exit inventories contain 25 Outcast and 33 Academy transitions without explicit start targets. Existing campaign maps here each have one start. Multi-start behavior needs the selection fixture. This comparison excludes named transport and placement height.

### Named campaign arrival

Ordinary SP exits transfer the exit's target to a named start after validating the compiled destination. Incoming mission title and map path must both match. A missing requested start errors instead of falling back. Both titles keep the original first matching start and bypass the random pool for this case. Arbitrary non-start destinations, hub and menu routes are outside this result. The converter fixture checks named, unnamed and menu data. No named route occurs among the 58 audited exits, so live named arrival remains unverified. ReadAcademyScenery and the native map writer keep their existing NPC, waypoint and MP gates.

Travel preserves the campaign inventory separately from the transient weapon deadline and Classic selector cleared by player initialization. Academy travel and same-process title switching exercised the ordinary route. Pit arrived with zero armor and Pit2 with 100. Both retained weapon bits 5. Selector restoration exercised both SP titles.

The follow-up guilt test recorded four direct E-11 hits. Luke turned at 4272 ms. Manual, quick and checkpoint saves were rejected, the automatic save restored the deadline, and manual saving was still denied. Death occurred at 14288 ms with BOTH_FORCEHEAL_START and a respawn deadline of 16288 ms.

### Multiplayer spawn vitals

Outcast g_client.c ClientSpawn assigns 125 percent health and a quarter of the health cap as armor independently of the selected weapon. The FFA-only weapon grant had wrongly restricted vitals for TDM, CTF and Duel. Apply them after native spawn for live participants. Preserve spectators and predictionArsenal. The first overhealth drain is due after one second.

Academy uses 125 for caps of 101–124 and the cap itself at 125 or more. Duel and Power Duel keep their role-based health and zero armor. Siege class overrides, including explicit zero armor, depend on class selection. The fixture checks the boundaries and the match harness inspects per-life grants.

### Campaign dependency review

The native start selector now delegates campaign requests to SelectCampaignStart. Its SP reference chain changed again with named arrival. Multiplayer retains its existing start branches. RunGameTic copies persistent inventory through Session_CopyPersistentPlayerInfo and drops the transient guilt query flag. The live guard still belongs to CanChangeCampaignMap.

The imported Academy duelist profile passes its infantry and armor information into Actor for rig-specific gait commands. ExportBotBody inherits kyle_mp_model in Outcast so bot steps stay on the MP timing policy. Neither change alters the roster selector. The console registration includes the testMission hit probe. The optics and sentry handlers retain their existing policy.

The 10214394E655 build and staged modules matched. The two-client Imperial Labs team check saw four grants across both players. Academy FFA2 saw both players receive the same ordinary grant. All six observations reported 125 health, cap 100, armor 25 and 1000 ms to the first decay. Baselines peaked at 3084 and 3171 bits respectively within 4096.

The campaign spawner now reads timing before admission and the map writer emits its independent actor fields. UpdateModelSetup passes the new immediate-binding default into SetupGameModelMP. The score overlay and loaddeferred can request a delayed replacement. Jedi pain scales only its own channels. Game-local registration, map loading, save, damage, presentation clock and spawn selection kept the same bodies across these changes. The resolver's changed dependency lists for these bodies concern template instantiations such as Max and idList.

### Named campaign arrival qualification

The earlier named arrival gap now has a live Outcast check. On module 172021737700, tools/tests/jkx_named_arrival.py used an isolated append-only point entity and a real Pit2 exit into Pit. The uppercase target matched the lowercase named start. Both the start and Kyle appeared at x=344, 32 units from the default. The fixture removed its temporary entity and arrival autosave. Neither installed arena changed. No Academy map with an authored named exit was exercised.

### Unused multiplayer slot query

This supersedes the earlier missing preflight assessment for systems.entity-occupancy. G_EntitiesFree scans already allocated slots from MAX_CLIENTS to level.num_entities for an unused slot. In 85f5846 and d71d53e it has a declaration and a definition, with no C/C++ caller or address reference. The Outcast VM assembly lists the public imports and procedure but never loads its address or calls it. OpenJK codemp 260c59c2 still has no caller.

The active path from idEntity::Spawn to RegisterEntity reserves a native slot, assigns its generation and fails on exhaustion. This cannot stand in for the unused query, which neither grows the table nor allocates a slot. Retain the former native mapping as comparison evidence only. Both MP outcomes remain in the denominator with zero credit.

### Academy Siege class grant dependency

The no-class spawn path remains the normal team grant. In d71d53e8 codemp/game/g_client.c, validate the class against the team, restore that class on respawn, apply its maxhealth, then the nonzero starthealth override and startarmor including zero. The original bg_saga.c defaults omitted starthealth to 100. OpenJK 260c59c2 defaults it to class maxhealth. Both default startarmor to maxarmor. JKX ReadSiege (c43c30b22) imports team themes and objectives. It lacks .team and .scl class declarations, a validated selection and a retained class per server client. SpawnToPoint cannot infer these from team membership. Track that prerequisite with modes.siege-round.

### Academy MP actor lifecycle prerequisites

An NPC and a player slot have different lifetimes. In d71d53e and OpenJK, NPC_spawn.c calls G_CreateFakeClient. g_utils.c retains one BG_Alloc record by entity number. G_FreeFakeClient is a no-op. The vehicle store has its own 512 slots. In g_combat.c player_die calls TIMER_Clear2. G_FreeEntity does not clear the named timer table. TIMER_Done accepts absence and TIMER_Done2 rejects it. Both use a strict expiry test. JKX gamesys/Timer.h has those decisions for campaign actors. MP has no corresponding named NPC timer consumer.

Q4 already has AI replicas. At 16748f23b, idAI::Spawn can choose SpawnNetworkReplica, with AI_Network.cpp supplying the four animation channels and ClientPredictionThink. The spawn packet in Game_network.cpp recreates the entity from its definition, instance and spawn ID. It omits arbitrary per-instance overrides. The AI channel index is limited to 2047, with no Academy class, current skin or two-hilt equipment identity in that packet. A derived spawn still executes after the base returns. A server NPC path needs to guard the derived logic on replicas, resolve the remote rig from the actual transmitted definition and own the slot across resets.

The current multiplayer maps, item seekers and sentries have no such server NPC spawn path. Bots use real player slots. At 6521766f1 the cinematic spawner and runner reject MP. Siege relay events have no actor sequencer, interrupt queue or animation-task owner. Gravity at arrival, class-specific flags, telefrag deferral, timer teardown, NPC animation commands and ICARUS task recall therefore remain missing. Running the campaign script adapter on the client would duplicate authority.

### W8 secret travel

The [secret target](jkx-world-source-inventory.md#w8-campaign-secrets) stores its total in the world. The native inventory owns the found count. Academy transfers both through the player travel dictionary only when the destination disables clearstats. Savegame restoration uses the existing inventory and entity records. No MP fields changed.

## S9 Preview teardown

[MapShutdown](../../src/game/Game_local.cpp "idGameLocal::MapShutdown") releases the [Academy saber preview](jkx-saber-source-inventory.md#s9-independent-academy-saber-preview) beside the campaign portrait. The world and animators are private render resources, absent from saves and snapshots. Clearing an unallocated scene is safe in either title and mode. Release 36DADB936489 exercised the SP preview and Outcast shutdown. Arena teardown remains source-reviewed.

## G0 configuration

This review supersedes the initial registration and callback findings. The implementation and checks below apply independently of the earlier map qualification.

| Scope | Retail decision and JKX owner | Boundary check |
|---|---|---|
| All four | Q4 registers static variables and applies mode defaults. [Restart_f](../../src/framework/CVarSystem.cpp "idCVarSystemLocal::Restart_f") now honors the existing NORESET flag like Raven NORESTART. Explicit reset of a single setting remains available. | Change a protected movement setting and an ordinary setting, restart cvars and verify only the latter resets. |
| JK2SP and JK3SP | Academy G_InitCvars protects character parts, colors, voice, gender and hilt selections. The player alone updates the archived voice profile. A cinematic double receives per-actor values. Outcast keeps its own actor path. Academy PM_SetAnimFinal gates visible stride adjustment with g_noFootSlide. [UpdateGait](../../src/game/jkx/ai/NPC.cpp "jkxNPC::UpdateGait") keeps the movement delta independent of that choice. | Restore a configured Jaden, spawn a double and restart settings. Compare both Luke rigs with scaling enabled and disabled using tools/tests/jkx_npc_stride.py. |
| Both arenas | Jedi-Outcast 85f5846 and Jedi-Academy d71d53e register mastery 6, unlike OpenJK 260c59c2 at 7. The client still requests 7. Server initialization and menu fallback use 6 with 75 points. Explicit zero retains the earlier rank repair. Archive Force restrictions, weapon masks, private duel and saber lock settings. Protect duel limit and objective policy on restart. | Compare fresh and archived hosts, explicit ranks 0 and 7, menu budget and bot respawn. Check unrestricted item respawn, camping and Academy damage settings with cheats disabled. |
| Both arenas | [UpdateServerSettings](../../src/game/jkx/mp/ServerSettings.inl "UpdateServerSettings") seeds only static public gameplay keys at map load. The authority observes final values each frame, then uses Q4 reliable print. Native limit, warmup and team damage names map to retail names. JK2 team shader remapping is inside #if 0. No material mutation belongs here. | A join and an unchanged frame stay silent. Change speed twice before one tick, verify one final notice per recipient. Check JK3 Power Duel health, JK2 saber interpolation and an untracked server key. |
| JK3MP | OpenJK 1e8a7998 and earlier fixes use a configstring. JKX uses Q4 NETWORKSYNC for initial state, deltas and disconnect restoration. Gait (05516086d) and saber clips (322128cf5) already had switches. [WeaponAttackClipJK3MP](../../src/game/jkx/jk3mp/LegacyFixes.h "WeaponAttackClipJK3MP") restores the third switch for concussion and old Bryar. Preserve the shifted legacy choices when disabled. | Toggle all three during play, compare owner and observer, reconnect and verify local settings after disconnect. Other titles and modes retain their existing clips. |

**Open dependencies.** Registration remains partial. The SP player and saber owners must reconcile inherited skill, script gravity and different Outcast archive versus Academy cheat flags against save restore and title changes. The MP configuration owner must distinguish requested and effective values for latched Force and weapon masks before advertising them. Check mid-match edits against a subsequent map start. R0–R2 own the userinfo and cheat-authority check for replicated settings, especially d_saberSPStyleDamage. Do not copy campaign profile fields into MP userinfo. Announcements cover active mapped keys. Recheck missing settings with their consumers, including separate team weapon respawn and match timing under D1–D2. No credit for absent controls.

**Evidence.** Release client, dedicated server, JKX module and native combat policy fixture built. The fixture passed the default mastery and attack clip cases. The above live checks are queued for grouped qualification. No fresh gameplay credit.

## G1 and G2 foundations

Source review against the pinned Raven trees and OpenJK supersedes the earlier missing-owner findings below by responsibility. Native fixture results cover decisions only. Live checks remain queued for the Foundations batch.

### G1 entity lifetime

- **systems.entity-parser**. All four G_ParseSpawnVars paths supply ordered BSP fields. The native converter preserves duplicates through entityView_t. Both campaigns use GenericParser2 group lookup for music. Scope level and track reads to the first matching sibling, distinguish first alias and donor from ordered local pairs and reject incomplete enclosing groups. Both arena ai_util.c readers select the first bot group. Preserve the existing JKX spellings for singular attachments and split Beloved Killed. Academy bg_saga.c adds class, team and map groups. Unknown siblings cannot publish settings. The SP parser remains partial for general list-valued consumers. The converter owner must check nested lists against GenericParser2 before crediting those. Keep first G_SpawnString separate from last G_ParseField assignment when the vehicle owner checks the nine conflicting NPC_targetname pairs on t2_trip.
- **systems.npc-client-storage**. Academy MP G_CreateFakeClient reuses a record per entity slot. Since 8ae18a12e, Event_Create spawns an independent entity. SpawnJK3MP initializes server command state and per-actor saber control. Clients take the replica path. Native unregister and actor destruction replace pooled storage cleanup. G_AllocateVehicleObject remains unbound because Mount rejects multiplayer. R5 and the vehicle controller owner must spawn a mounted actor alongside an NPC and verify clean slot reuse. No player slot or second allocator is needed for ordinary NPCs.
- **systems.spawn-shield**. JK2SP forced carry and JK3SP conditional refill remain in RestorePersistantInfo. Raven and OpenJK ClientSpawn apply the ordinary quarter shield before kill-box resolution and the initial command in both arenas. Only JK3MP suppresses Duel armor and honors Siege starts including explicit zero. The grants from abbcca5ee and 6fd1210dd ran after Think. ApplySpawnVitalsMP now runs before KillBox and protects these starts from warmup armor. Check first-tick damage and pickup, bot and human respawn, role and class changes, spectator transitions and the full-arsenal fixture.

### G2 time and motion

- **systems.timer-cleanup and systems.timer-expiry**. The two campaign implementations and Academy MP agree on strict expiry. Done permits absence, Done2 consumes only a present expired timer and Start cannot extend an active one. JK2MP lacks that table. Academy Jedi duck and beast damage already use those operations. In codemp player_die invokes targets before TIMER_Clear2. The MP early return skipped cleanup in JKX. Guard deletion by a target, clear named actor deadlines on first death and preserve present zero versus absence when rebasing on pause. Check an interrupted beast attack, paused Jedi duck and subsequent entity reuse.
- **systems.station-stop**. The station paths added in 1ad7cb07d already perform the transfers. Both SP poll_converter paths replace a 500 ms stop event independently of the transfer clock. Outcast MP checks a 50 ms deadline on recharge. Academy MP checks 500 ms and continued use, releasing the user and deadline before same-tick recharge. Pause also shifts the user cooldown. Check repeated use, two users, depletion, release during pause and saved SP stop events. R1 and the HUD owner retain the separate remote stock display check for draining and nodrain stations.
- **systems.trajectory-sampling**. Both bg_misc families evaluate gravity at the requested contact time. SP thermals and pushed objects use the native gravity vector, signed time and prior launch offset. MP detached hilts and limbs use fixed 800 acceleration. GravityDelta shares that derivative while native traces and mover interpolation retain their existing owners. No new movement integrator. The mover owner still needs a caller for arbitrary-time sine and bounded derivatives. Check linear-stop equality, the retail half-cosine velocity and the nonlinear stop branch absent in JK2MP before claiming complete sampling.

**Batch evidence.** Release client, dedicated server and unified game module linked. Native combat policy and Raven text fixtures passed, including strict expiry, pause, shield exceptions, station sound and signed contact time. Retail score fixtures read 26 Outcast and 24 Academy profiles. Siege validation read 57 classes, 10 teams and three maps. No gameplay verification awarded.

## G3 and G4 foundations

This review supersedes the earlier missing-owner notes for the six G3–G4 responsibilities. Source pins are Raven Outcast 85f5846, Academy d71d53e8 and OpenJK 260c59c2. The unit of credit is dispatch, frame order or accumulation, independent of the roster of actions a particular command can request.

### G3 command ownership

- **systems.client-commands**. Both SP ClientCommand paths address the local player. The SP ClientNumberFromString and SanitizeString helpers have no live selection path. Give retains the full value tail through idCmdArgs::Args. OpenJK split the category from the value in 0f05f9fa and cfeb246f. Keep JKX's explicit amount validation from ffd90df7a. In both MP releases a leading digit commits to a slot, even in a name like 3PO. Client lookup strips ESC pairs and control bytes and uses the first exact case-insensitive match. Academy OpenJK's later StringIsInteger, color stripping and name fallback differ. Follow keeps Q4 camera verbs and sends the selected spawn ID through native reliable events. The server verifies sender and target generation. Chat assembles the argument tail before the server handles the request.
- **systems.server-commands**. The common Q4 command registry performs case-insensitive dispatch and native permissions. Both SP titles retain local cheat checks and campaign saber handlers. Outcast SP ClientForString has no active caller. For both arenas, forceteam resolves literal names or numeric slots only on the server and delegates team changes to ServerSetPlayerTeam from c32edf774. Managed matches remain protected. Team policy and spectator owners must independently check auto balance, follow1 and follow2, loss accounting and in-play restrictions. These extra actions are outside command subject resolution.
- **systems.client-end-frame**. Both SP g_active paths and both MP paths apply world damage before feedback and health publication. Move the authoritative pass after entity thinking and posted events, before native snapshots. Retain the 6d6627bc1 MP pain owner, skip frozen gameplay, and skip hazards and feedback for spectators and intermission. Both SP titles combine shield and blood points up to 255 using the last hit direction. Q4 owns view effects, rumble, sound and the authoritative health field. Only the view impulse is deferred. Scripted effects remain immediate. No additional snapshot or save field. Campaign initialization and restore discard transient hits. Check concurrent projectile and world hits, a lethal final hit, spectator changes and replay without a repeated impulse.

### G4 accounting

- **systems.force-use-stats**. WP_ForcePowerStart credits the local player's activation, independently of periodic drain. The previous Academy-only RecordPower from 2f656ea6c and separate saber write now share jkx::RecordPower. Check heal, speed, push, pull, grip, mind trick, lightning, throw and Academy sustained powers. Academy PM_CheckJump also increments on long leap launch and first sustained ascent past normal jump height. An ordinary wall maneuver may drain energy without earning a use. Verify restoration during a hold, with no second start.
- **systems.weapon-damage-stats**. The two G_Damage paths cap health loss at remaining health, include armor and round up by tens. G_TrackWeaponUsage credits the means of death even after a switch. A redirected projectile with a different original shooter and a saber-wielding current owner credits the saber. The first lethal actor hit adds 30 separately. No bonus for destroyed props. Academy adds concussion and uses distinct weapon numbers. Its pistol damage still maps to MOD_BRYAR. The native actor and entity damage paths cover mapped damage declarations. Individual destructible owners must check overrides bypassing those paths against a delayed hit before claiming those special cases.
- **systems.weapon-use-time**. Both ClientTimerActions paths consume full seconds and retain the fraction. Sample the weapon at the boundary, including mounted overrides. A second unarmed still consumes the interval. Q4 spawn arguments keep the remainder during saves. Academy alone can retain mission counters across a clearstats zero transition. The remainder is per level. MP stats keep their own owner and no mission credit. Check weapon switch at 999 ms, a multi-second frame and map transition in both directions.

**Evidence.** Release client, dedicated server and unified module built. The combat policy fixture passed frame damage saturation, spectator and intermission gates, command slots and name handling, Force activation scope, weapon scoring, partial seconds and mission carry decisions. Runtime checks remain queued for grouped Vulkan validation with the networking milestones. No fresh gameplay scores.

## R4 match data

[R4 match data](jkx-network-source-inventory.md#r4-match-data) adds a server-only Academy Siege update after actor simulation and before the multiplayer match tick. The other three variants retain their previous end-frame ordering. Check with an eligible listen host and a remote receiver.

## Foundations campaign restore checks

Run tools/tests/jkx_foundations_sp.py --map-change with --q4 pointing at the local installation. The existing campaign-world-mode-fixture profile used the same staged Vulkan Release DLL as [R5 qualification](jkx-network-source-inventory.md#r5-qualification), muted at 1280×720 on the secondary display. The harness writes uniquely named test saves and scripts, checks for preexisting files and removes only its own artifacts. Pit uses a separate counter reader because its script namespace lacks the campaign actor setters.

Both titles stopped station delivery at 12 remaining charges, increased armor from 6 to 8, recorded elapsed weapon use and damage, and restored the active Grip target, owner and pending deadline. The first pulse consumed three Force points and six health exactly once on each path. Release cleared both handles. These runs compare a single pulse. The subsequent randomized interval can differ after load, so longer holds need not produce equal damage totals.

| Isolated log | Saved deadline / pulse (ms) | Target health | Fresh destination | Health / armor | Grip uses / target |
|---|---|---|---|---|---|
| r5_jk2_1550b1cc | 12984 / 12992 | 160 → 154 | Kejim Post → Yavin1b | 72 / 72 | 0 / 0 |
| r5_jk3_ec9ed27e | 26152 / 26160 | 190 → 184 | Yavin1b → Pit | 38 / 0 | 0 / 0 |

The fixture sets handicap before each devmap. These are fresh title transitions, not authored campaign exits. It exercises no mobile multiplayer seat.

## G0 arena settings at restart

This supersedes the pending latch and damage-protection findings in [G0 configuration](#g0-configuration). Both release tables (Jedi-Outcast 85f5846 game/g_main.c and Jedi-Academy d71d53e8 codemp/game/g_main.c) latch g_maxForceRank, g_forcePowerDisable, g_forceBasedTeams, g_weaponDisable and g_duelWeaponDisable. Both w_force.c implementations interpret zero as Jedi Master locally. OpenJK codemp defaults to 7 and writes the repair back. JKX keeps the release default of 6 and resolves invalid ranks for the loadout and menu without overwriting a pending operator request.

Q4 stores the requested value and active map dictionary. The JKX declarations opt into CVAR_MAPLATCH. [Session_RescanSI_f](../../src/framework/Session.cpp "Session_RescanSI_f") preserves active values and [Session_PublishSI_f](../../src/framework/Session.cpp "Session_PublishSI_f") skips individual latched keys on a running server. Map preparation and an in-place global [MapRestart](../../src/game/Game_local.cpp "idGameLocal::MapRestart") commit them before spawning clients. Instance and round resets retain the active settings. [UpdateServerSettings](../../src/game/jkx/mp/ServerSettings.inl "UpdateServerSettings") observes the active dictionary for tracked restrictions. This retains the named publication contract from 55ab256ff and the silent baseline from 5063f0dc7. Q4 carries alignment in the authoritative dictionary rather than trusting a userinfo copy.

Academy's release protects d_saberSPStyleDamage and g_allowNPC. OpenJK g_xcvar.h archives the damage switch and drops serverinfo from g_allowNPC. [UpdateCheat](../../src/framework/CVarSystem.cpp "idInternalCVar::UpdateCheat") now preserves multiplayer protection on explicitly marked published settings. Ordinary server settings keep their native handling, including variables created before static registration. The damage mode and NPC gates are Academy decisions even though the unified module registers them in both arenas.

With cheats disabled, tools/tests/jkx_mp_prediction.py --arena-settings on jk2/ffa_raven and jk3/ffa2 rejected both changes. The five values above were 0/0/0/0/1 initially and after both publication paths. They became 3/8/1/16/32 after serverMapRestart. This tests the dedicated server dictionary, not a connected client menu. The staged Release and linked JKX modules matched at A66BD8FBF44E468253D6DF5038808A3C5CBD93323758CB6172E9F9ED56A0488A.

The follow-up review of the retail notice tables found 34 tracked settings in Outcast and 68 in Academy. Active JKX notice paths now cover 24 and 34 respectively, up from 21 and 30. Both titles report g_inactivity, g_knockback and the effective arena gravity under Raven's g_gravity name. Academy adds g_locationBasedDamage. Password publication keeps the original admission order. Silent notice initialization follows world gravity so loading the arena does not masquerade as an operator change.

Q4 automatically protects unflagged cvars in multiplayer. This previously rejected even the server's own gravity initialization with cheats disabled. Arena physics uses the existing synced-cvar transport during the map and restores the original values and flags on shutdown. Both releases use a map gravity default of 800 and a knockback default of 1000. Academy's wall damage scale is public. Realistic saber damage and lock randomness are cheat-protected in MP. The SP module has its own archived realistic-combat setting.

Remaining notice coverage depends on the D1–D2 match owners for warmup duration, automatic rotation, team names and respawn controls, the world owner for dust and breath, and Academy movement, saber and Siege owners for their missing switches. Compare each setting at startup, on two edits within a tick and after restart with an observer present. A setting with a similar name is insufficient, particularly g_doWarmup versus g_warmup. Keep registration and announcements partial until their consumers are reconciled.

## G0 campaign flags

The release SP G_InitCvars tables use read-only saved gravity. Both maps and scripts still use authoritative native writes. The campaign controller protects the console value at spawn and restore, then returns the original flags on world teardown. Five saber switches cover auto-aim, automatic blocking, attack movement speed, animation speed and realistic combat. Outcast archives them. Academy keeps session-only overrides, following Raven's g_saberRealisticCombat rather than OpenJK's renamed archived g_saberMoreRealistic.

Q4 rewrites its complete archive. [BeginCampaignCvars](../../src/game/jkx/sp/CampaignCvars.inl "BeginCampaignCvars") stores the original values under jk2_ keys while Academy is active. [EndCampaignCvars](../../src/game/jkx/sp/CampaignCvars.inl "EndCampaignCvars") restores the prior preferences and retains temporary Academy choices for the next visit. [RestoreSaberPreferencesSP](../../src/game/jkx/sp/CampaignCvars.inl "RestoreSaberPreferencesSP") fills absent values only, before module registration. Explicit configuration and command-line settings take priority.

G0 keeps native g_skill and its save field. The campaign difficulty owner still needs the release 0–2 skill plus handicap distinction for Master, including a comparison of AI consumers and spawn filtering at the highest level. The saber owner must check Academy wp_saber.cpp 1267–1316 damage caps before exposing the switch. The movement owner must reconcile g_speed and step-slide behavior. The 19/30 Outcast and 38/64 Academy same-name registrations found during source inspection are discovery leads only.

## G0 dependency review

The full scan overlapped the arena edits. Reindexing changed files and resolving nested branches separately recovered the shifted targets. Review distinguished 20 modified settings and lifecycle bindings from 57 dependency-only observations across 19 functions. The latter retain their implementation scope and prior evidence.

- The native Min and Max clamps, spawn candidate list, command completion templates, Remote position delta, Academy wind pose, saber gesture and dropped-item pitch are still present at their original decision sites. A template missing from a resolver dependency list does not remove its source call.
- Git history traces the shared Academy hilt table to 3ed1701aa, indexed blade sockets to ba55baba2 and the arena-only bounce parameter to 15582a533. The converter's BotField retained its signature after its linkage changed. None of those changes grants new scope or runtime credit.

## G0 four-variant qualification

Release game_x64.dll in builddir/content/jkx and .install/jkx matched at DA5A501BA41134B50D158982C3220FDE1F7CC4FEB9E17BBD88DDE45E3EEBFA1C. Tests used isolated profiles, muted 1280×720 Vulkan clients on the secondary display and the staged JKX runtime.

- Campaign settings run settings_e6318514b20c moved Pit → Yavin1b → Pit → Yavin1b. A console gravity request of 123 left both maps at 800. Outcast retained movement and animation scales 1.25 and 1.5, automatic blocking and aiming off and realistic combat on. Academy retained 0.75 and 0.875 with the three switches reversed. A fresh process read the archive written on Academy and restored the Outcast settings on Pit.
- The arena settings check on FFA Raven and FFA2 rejected all four protected overrides with cheats off. Both publication routes retained all five active restrictions until global restart. A late client on each map read gravity 640 and knockback 960 from its host. This establishes client physics values independently of the server dictionary check. Notice text and menu display remain separate checks.
- Two-client checks passed rejection, retry, follow, free camera, reconnect and score rows. Server and owner retry frames agreed on FFA Raven and FFA2 at 2066 and 1980 respectively with no impairment, then 1735 and 1776 with 100 ms latency, 10 ms jitter and 1% packet loss.
- The first Kejim sample r5_jk2_b5cb3fc3 emitted a player E-11 cue but the target stayed at 200. The hit-credit assertion failed before the Academy run. The trace does not establish why the shot missed. An unchanged repeat r5_jk2_5b4e4437 and r5_jk3_b0a09bd5 observed 200 → 190 on the shot and 190 → 184 at the same first Grip deadline across save and restore. Fresh map health and armor were 72/72 on Yavin1b and 38/0 on Pit. The first-shot check remains intermittent.

## G1 spawn fields and property lists

This supersedes the campaign parser gap in [G1 entity lifetime](#g1-entity-lifetime). G_ParseSpawnVars retains pair order in all four variants. The JKX converter keeps the first match for G_SpawnString. [LastField](../../src/tools/q3converter/Q3Entities.cpp "entityView_t::LastField") follows G_ParseField writes to a destination member, including Academy aliases. Arena GetValueGroup and Siege readers retain their separate grammars.

Both campaign NPC spawners copy the evaluated NPC_targetname to the actor's target and script names. [WriteCampaignVehicles](../../src/tools/q3converter/Q3Map.cpp "WriteCampaignVehicles") previously omitted both. Retail t2_trip contains nine conflicting pairs with swoops first and playerswoop last. Five immediate actors now receive the final value. Four target-controlled spawners remain deferred to the vehicle lifecycle owner. Activate t525, then check removal by playerswoop in midgame and its skip path before crediting those spawns.

Raven GenericParser2 consumes ordered lines inside brackets. Group nesting does not turn a list into a subgroup. The OpenJK property storage differs from the original CGPValue chain but preserves order. [ReadRavenList](../../src/tools/q3converter/Q3RavenText.cpp "ReadRavenList") retains duplicates, whitespace within unquoted values and separate quoted tokens. FX media consume the sequence. [ScoreTopValue](../../src/tools/q3converter/Q3Score.h "ScoreTopValue") uses only the first value, consuming the complete list before resuming the surrounding group. The metadata pass checks skipped siblings for truncation too. This covers parsing for the registered consumers, independently of support for individual FX stage types or actor spawning.

## G2 arena gravity and motion consumers

Both arena releases use fixed downward acceleration of 800 units/s² for launched items. See Jedi-Outcast 85f5846 CODE-mp/game/g_items.c (1617, 2065, 2132) and Jedi-Academy d71d53e8 codemp/game/g_items.c (2686, 3150, 3217). In g_weapon.c the alternate repeater keeps its upward 40-unit adjustment and both flechette grenades retain their randomized launch velocities. G_BounceMissile changes primary shrapnel to gravity motion only after reflection. OpenJK retains those choices. Both SP bg_misc.cpp paths retain the campaign gravity input.

The two item spawn paths extend the launch handling from 3478b281a. Q4 owns translation, the first collision trace and persistence of the physics gravity vector and normal. JKX selects acceleration and evaluates incoming velocity using the signed derivative at the truncated frame fraction before reflecting it. Native integration does not guarantee identical positions to Raven's analytic half-step. No save or wire fields changed.

SetBinaryTravel selects linear motion in Outcast MP and supports authored linear or quarter-wave deceleration elsewhere. Bob uses native periodic extrapolation. Neither mover exposes a consumer asking for arbitrary-time Raven velocity samples. The active contact paths need gravity derivatives. Academy SP also has vehicle audio consumers. Keep trajectory sampling partial. The mover owner should check the half-cosine velocity factor for sine travel, linear-stop velocity exactly at and after the endpoint, and nonlinear start and end samples when a consumer needs them. Outcast MP lacks that nonlinear branch.

Remote presentation remains open. ClientPredictionThink and DeadReckonOrigin can extrapolate linearly without net_syncPhysics, including alternate repeater and flechette grenade definitions. The projectile networking owner should compare first visible flight and post-reflection corrections with packet loss against the server. Check the existing redirection event from 8dbcb22de before extending replication.

### G1 and G2 follow-up qualification

The Release build through 71e28842e produced matching linked and staged game_x64.dll files (SHA-256 6C9B0ACFBFD9093197E21739202FCAA0DFFEA11CAF9740AF4C5FEF83564F88FE). Fresh resolver diagnostics reported no errors in the changed launch and contact translation units or the two gameplay fixture drivers.

Native RBSP and Raven text fixtures passed, including repeated vehicle fields and ordered lists. Retail score parsing yielded 26 Outcast profiles with 11 aliases and 5 bosses, and 24 Academy profiles with 9 aliases and 4 bosses. Combat policy and saber sweep fixtures passed. CheckItemMotion retained (12, 0, -320) for both campaigns and unset mode, selected (0, 0, -800) in both arenas and sampled (10, 4, -40) after 125 ms from (10, 4, 60).

These are deterministic checks. Campaign vehicle activation after reconversion, live low-gravity drops, client flight and reflection remain for grouped validation. The incremental block review covered 19 modified bindings and left no stale entries among 7,775 tracked targets. Full campaign validation remains pending.

## G0 campaign base speed

Both pinned campaigns and OpenJK register g_speed as a cheat with default 250 and read it before the integer ClientAlterSpeed penalties in game/g_active.cpp. JKX previously sampled the command before forced moves (b73d8403d) but initialized the accumulator to 250 regardless of the console. BeginCampaignCvars now protects the existing setting, EndCampaignCvars restores its flags, and idPlayer::Think supplies the live value through jkxWeaponSaber::MovementSpeed for on-foot movement with or without a saber. Both MP g_active.c paths start at the server speed. Their JKX replay continues reading the active server dictionary. No network or saved state changes.

Check stationary and running input at zero and 317, backward medium attacks and Academy staff recovery. Retain the native nonnegative integer range. The default argument in the policy fixture preserves the original 250 cases. The new base argument changes the semantic signature of the same campaign decision.

## G0 campaign difficulty and Academy switches

Both retail newgame menus select skill/handicap pairs 0/100, 1/100, 2/100 and 2/50. Master changes player endurance, while campaign AI and spawn filters still see Knight skill. The native g_skill selector has five slots. JKX keeps 0–2 unchanged and applies Master to either higher selector in a Jedi campaign. jkxSkill::Selected preserves that choice for saves and travel. Native and arena code outside a campaign keeps the unprojected value. The cap path from 7b1cee48f retains explicit handicap selections and its original out-of-range handling. An existing save without the explicit marker keeps its saved cap. Check new maps, travel, respawn, a changed console value on restore and campaign exit. No separate g_spskill interface is required by the scanned campaign scripts.

Academy d71d53e8 and OpenJK protect g_saberDamageCapping in SP. WP_SaberDamageTrace applies difficulty limits after ordinary damage adjustments. A boss or shadowtrooper takes less damage on harder settings. Subboss status affects attacks on players only. Winning superbreaks and finishing stabs bypass these limits. The Wampa captive can escape the ordinary clamps. The SP owner selects these rules from the attacker. Neither arena nor Outcast SP gets the Academy cap. Check a player and a Reborn against both boss and non-boss damage at each projected skill and with the switch disabled.

Both Academy PM_StepSlideMove paths allow a steep lip when the normalized rise of the whole step is at most 1 minus the walkable normal. Shared player physics compares the native attempted step and projects accepted motion. The existing native slide and step fallback remain in control. This adaptation does not reproduce Raven’s independent full slide or its giant NPC handling. Academy SP archives g_stepSlideFix. Academy MP reads the server value for prediction and announces its changes, bringing the identified Academy notices to 35 of 68. Neither Outcast movement path evaluates this rule. Check a shallow crest, blocked steep rise and switch-off behavior with a joining observer. No wire fields changed.

## G2 remote arena flight

This supersedes the linear-flight finding in [arena gravity](#g2-arena-gravity-and-motion-consumers) for moving alternate repeater shots and flechette grenades. Raven's JK2MP and JK3MP BG_EvaluateTrajectory and BG_EvaluateTrajectoryDelta sample a ballistic segment from its start. JKX keeps the Q4 particle order instead. The segment begins after the first native step, so random speed, lift and any launch prestep are already included. N equal steps translate with zero through N−1 gravity impulses. ClientPredictionThink seeds the previous tick before native movement runs once. The position and velocity helpers apply only to unsynchronized arena trajectories. Native synchronized throws, linear bolts and both campaign paths retain their existing handling.

On a moving rebound the server stamps a new leg after the particle has applied gravity. The existing direction, origin and time fields plus the reliable speed event from 8dbcb22de carry that correction. This adds reliable traffic for moving launches and rebounds, without changing snapshot lengths or event formats. A locally resting grenade stays settled on repeat snapshots of that leg. Flechette shrapnel requires a locally observed gravity transition. No field identifies an unseen first pellet bounce, a stop that only the server saw, or an impact position for a terminal-only snapshot. An observer can also use provisional speed while the event is in transit.

The projectile networking owner should compare launch, flight, rest and reflection on FFA Raven and FFA2 with an observer joining mid-flight and with packet loss. Include time shifts, Force redirection, changing tick lengths and liquid entry. The closed form covers fixed steps in air. The broader mover derivative and native integration limits in the preceding finding remain open.

### G0 and G2 configuration and replay qualification

The Release build through b611a6067 produced identical linked and staged JKX modules (SHA-256 2E374142B8C48F972CF0E67FA59794B32AA16E599230300336B052B1289D8F54). Fresh resolver diagnostics found no errors in the changed gameplay translation units and fixture drivers. The incremental dashboard refresh retained 7,787 targets with no stale bindings.

The combat policy, saber sweep and Raven text executables passed. Coverage includes difficulty projection, Master defaults, the 317 speed modifier cases, Academy steep-lip and saber damage thresholds, and 60 repeated translate-before-gravity steps at each of 16 and 17 ms against the remote reconstruction. The latter is a numerical fixture, not a connected client observation.

At the campaign gate run both campaign selectors through travel and restore, repeat Academy steep stepping with the switch disabled and inspect live saber caps. Use the extended arena-settings late-join check on both arenas and the observer matrix above. The release-wide settings and arbitrary-time movement outcomes stay partial.

## G0 campaign dialogue filter

Raven 85f5846 and d71d53e8 and the corresponding OpenJK Q3_PlaySound paths check the actor's subtitle flag and g_subtitles when a voice starts. Outcast defaults to 2, Academy to 0. JKX keeps the existing Q4 ui_subtitles user opt-in and defaults the campaign filter to 1 so opting in still enables dialogue. The retail filters remain selectable. Mode 2 accepts camera cues, mode 0 suppresses ordinary cues, and the script override enters the mode 1 distance test. Skipping a camera suppresses its new captions.

The native converter preserves SET_USE_SUBTITLES and its raw GET bit (0x01000000) on the actor. Reconvert scripts for that change. The installed script inventory showed seven operands in five Outcast programs and none in Academy. Event_StartSoundShader retains the converted voice path from 46912a3b2 and the existing VO duration and lip cues. The native sound channel carries SSF_NO_CAPTION. Broadcast voices and script runners bypass range, otherwise use strict 350 for attenuated voices and 1200 for ordinary voices. The converter uses explicit attenuated shaders and implicit ordinary samples. No change to arena announcements. Missing transcripts and non-voice cue eligibility remain with presentation. Check both channels just inside and at the cutoffs, a scripted override after restore and a skipped camera.

The translated GET of SET_SKILL now returns the projected campaign level in idThread::Event_GetCvar. Master still stores its original selection. Check the same script on Knight and Master with the different health caps.

## G0 arena respawn and combat settings

Both arena releases route dead input through ClientThink_real. After the death hold, attack or a held use-item command requests respawn. The server applies g_forcerespawn (60 seconds by default, zero disables the timer) strictly after the deadline. Academy Power Duel selects one second. Q4 still owns eligibility and spawning. The dead player's use-item edges travel through existing seven-bit impulse events 85 and 86 because local command flags do not survive transmission. Death, spawn and life changes clear the request. Neither snapshots nor saves gain fields. Check held input, reconnect and automatic respawn on both servers. Siege reinforcement and slow-motion duel end remain mode-owner checks against temporary spectator and round deadlines.

Jedi-Outcast 85f5846 and Jedi-Academy d71d53e8 Cmd_Kill_f deny suicide during a contested duel, subject to Academy's g_allowDuelSuicide. Count eligible players in the same instance. ClientEvents honors dmflags bit 8 for falling damage while keeping feedback. Both releases announce g_quadfactor and g_weaponTeamRespawn but the former feeds an unused factor and the latter has no active timing reader. Keep the fixed team interval. OpenJK removed those settings.

Academy w_saber (4123, 4219–4230, 4403–4407, 4852) scales damage above one before the hilt cap and subsequent adjustments. Separate idle and clash wound deadlines from the 100 ms body hit window. Body parry does not start an attack wound. Pending replay and authority consume the same settings. Check server updates, prediction correction and pause with nondefault scale and delays.

Tracked release names now cover 28/34 Outcast and 43/68 Academy excluding debug-only G2. Tick sampling misses changes reversed within a tick. Remaining shared notices belong to map cycle, teams and warmup (D1/D2) and dust/breath (world presentation). Academy also needs R3 collision and pose controls, D5/D8/D9 Duel and Siege settings, aircraft control under V10 and separate review of server rate, logging, random terrain and Jedi vs mercenary controls. Check notices on change and restart before closing registration. This is source evidence only.

## G2 campaign rebound clock

In both SP releases LimbThink delegates the bounce to G_BounceMissile. Jedi-Outcast 85f5846 game/g_missile.cpp:385 and Jedi-Academy d71d53e8 game/g_missile.cpp:440 restart the trajectory ten milliseconds before hitTime. OpenJK retains that separation. The shared thermal and limb calculation truncates the contact time before subtracting it from the frame. The next unbound limb hull advances once with the saved remainder. A fresh throw cancels that remainder. Hand and speeder bounce retain half velocity, shrapnel a quarter. Native spawn arguments persist the lead. Arena limb flight returns before this path.

Both campaigns launch with world gravity even if the source actor flies. Moving drops sample current gravity including Q4 area overrides. Native bodies integrate changes from this frame forward. They do not reconstruct a segment retrospectively from trBase. Check a gravity change during flight, area entry and exit, consecutive rebounds and save between contacts. The SP charge already samples fractional time. Supported arena mines lack the bounce flags on the g_object path.

The four source trees yielded no additional periodic mover derivative caller. Campaign missile emitters pass zero velocity. Arena missile loop sound can consume trajectory velocity in cg_ents, including Academy vehicle audio. Native sound has no corresponding velocity argument. Retain the trajectory limitation until the audio owner checks moving loops and R3 checks remote rest and hidden impacts.

### G0 and G2 subtitle, arena and rebound qualification

Release through 812c9bc98 includes 063fd3342 and 70769b861. Linked and staged game_x64.dll SHA-256 matched at B6EC5462D09565A9799D963E8DA48B049ADFDF40A897C4F1D92FAB5513E21853. Fresh resolver diagnostics covered affected translation units. Incremental block review retained 7,799 bindings with no stale results. Full validation remains at campaign close.

Combat policy, saber sweep, Raven text, native RBSP and both retail score inputs passed. Compile-time checks include exact 350/1200 caption cutoffs, attack and item input after the death hold, disabled and enabled respawn deadlines, the Power Duel override and fractional rebound carry. The score fixtures resolved 26 Outcast and 24 Academy profiles. This batch did not exercise live audio, save restoration or connected play.

For the grouped Vulkan run, check campaign voice overrides with the subtitle preference on and off, moving drops across gravity boundaries and save between limb contacts. On both servers trace dead input across reconnect, fall flags and duel suicide. Compare Academy wound timing on authority and replay after a setting change. Keep configuration and trajectory outcomes partial.

## G0 arena world settings

SP_worldspawn in the two multiplayer releases (85f5846 CODE-mp/game/g_spawn.c:789 and d71d53e8 codemp/game/g_spawn.c:1328) reads enableDust and enableBreath with zero defaults. The converter keeps explicit numeric values only on arena worldspawn. Both arena load paths apply the defaults before seeding tracked settings. LocalMapRestart repeats them only for a global restart. An individual instance must leave the other matches alone. Campaign gravity, autosaves, pickups, shader remaps and break effects still use their earlier paths.

These registrations do not justify adding a visual effect. Outcast cg_players.c comments out CG_DustTrail and neither release consumes the breath toggle for live puffs. Check an authored on/off pair through native conversion and follow a full restart with an unmarked map. Change tracking is a separate G_UpdateCvars decision.

## G0 effective setting notices

This supersedes the missed within-frame change in [arena settings](#g0-arena-respawn-and-combat-settings). Both pinned G_RegisterCvars tables seed modificationCount and G_UpdateCvars compares it once per frame. OpenJK retains that distinction. JKX tracks accepted public Set and Reset operations after type normalization, independently of native modified flags consumed by config saving and replication. Returning to the original value between frames now announces its final value once. A rejected or normalized no-op makes no change. Private values stay outside the observer. Map-latched settings compare the value published to the running server, so a pending edit stays quiet.

The unsigned counter uses the x64 alignment gap at offset 44. LLVM record layouts before and after give size 88, alignment 8 and unchanged previous offsets. Rebuild all modules together. There is no new network field. The [world switches](#g0-arena-world-settings) bring release notice coverage to 30/34 and 45/68. Map rotation, team names and warmup remain under the D1/D2 lifecycle review. Academy-specific outstanding settings remain as recorded above. Check repeated changes, restart and reconnect on both servers.

## G0 campaign channel and mode settings

Both campaigns register g_synchSplitAnims at one. Jedi-Outcast 85f5846 bg_panimate.cpp:2287,2536 and OpenJK codeJK2:2344,2593 require a matching frame range and speed. Jedi-Academy d71d53e8:4100,4258 and OpenJK code:4717,4874 use animation identity for a split request. Neither synchronizes an explicit restart. JKX borrows only the opposite phase after the campaign playback rate is applied. New full-body playback retains native channel copying. Returning from a torso action, NPC cycles, controlled movement and taunt releases share the campaign helper. Academy excludes the Rancor torso. Script restarts bypass alignment. The arena path retains its existing MP rate and channel copying. Matching independently converted Outcast aliases with equal frames remains an animation-library check.

Academy wp_saber.cpp gates crossed swings with an inclusive draw from zero through g_saberLockRandomNess and guards through three times that value. Restore the offensive follow-up odds only in Academy SP. Preserve the Outcast OpenJK guard odds and existing arena pressure limits. The MP lock-entry loop still takes LockChanceJK3MP or the Outcast branch first. The same loop holds both paths, so the two lock-entry bindings track the changed campaign clause separately from the unchanged arena decision. Academy bg_pmove.cpp:2185 lets debug melee ignore rebound height while preserving rank, energy, time and speed gates. Further debug hold, lean and roll exceptions require movement-owner interruption checks.

Mode declarations now separate campaign policy from server publication for debug melee, saber Force restrictions and lock randomness. Before a released declaration is registered again, retire only superseded policy flags on a server-info change. Keep untouched broadsword defaults at one in SP and zero in MP. Native registration, player preferences and server replication retain their owners. No MP ragdoll playback claim. Check a running campaign stride interrupted by a torso attack, restart and Speed on each actor title, mixed duels with randomness 0/2 and SP to MP to SP flag and preference retention.

### G0 configuration batch through 2d3629043

Release client, dedicated server, both renderer modules, game and native fixtures built with LLVM 23.1.7. The linked and staged game DLLs matched SHA-256 216B6DACA965778F77E4D88E1D82E223A832AAFA2CE1A10ADE421FDFE443F901. Fresh resolver diagnostics returned no errors in the affected build units. Incremental reconciliation retained 7,807 bindings with no stale results. The lock-entry bindings use the held-blade loop in ResolveContacts, not the enclosing function.

The native input lifecycle driver passed 117 checks and rejected all 13 mutations. Combat policy and saber sweep passed including compile-time notice wraparound, phase selection, guard bounds and rebound eligibility. Native BSP and Raven text fixtures passed, including authored arena switches and both score inputs. No live map or cross-mode run in this batch. The grouped Vulkan qualification still needs the checks above. D1 must distinguish the active Outcast worldspawn warmup gate from the commented Academy gate before mapping the countdown. D2 must verify installed map rotation and safe team-name publication.

## G2 campaign segment sampling

The two SP EvaluateTrajectory functions sample an entire ballistic segment using current world gravity. In 85f5846 game/g_items.cpp:1028,1061 and d71d53e8 game/g_items.cpp:1131,1164 the bounce samples velocity at hitTime. JKX now biases the native item sweep to that endpoint, subtracts the temporary bias after a clear sweep and samples contact velocity independently. The launch epoch survives in spawn arguments. A rebound, a Force relaunch or zero-gravity damping resets it. A transition to zero gravity schedules resting drops once so they can drift. Bindings, native gravity volumes and liquid response interrupt free flight. Map pickups retain their identity and half bounce. Corpse keys retain the dropped-item coefficient after release.

Both WP_FireThermalDetonator paths (g_weapon.cpp:2695/3495, split into wp_thermal.cpp in OpenJK) set TR_GRAVITY for primary and alternate shots. The campaign trace now samples from the original base, delta and clock even after gravity changes. Capture the segment after caller-supplied lift. G_BounceMissile restarts it ten milliseconds before contact. ForceThrow tests and scales the launch delta on the original clock for an outgoing shot. G_ReflectMissile instead starts a new segment with a ten millisecond lead. Push triggers supply a new launch. Native traces, projectile collision, liquid crossings, rolling, fuse and warning owners remain in place. The arena path continues to use native projectile physics. Verify changing gravity at the apex, a save after a bounce, both throw directions and a moving pickup entering water.

This narrows the earlier derivative finding. No pinned caller of EvaluateTrajectoryDelta or BG_EvaluateTrajectoryDelta requests a bounded or periodic mover derivative. Native binary travel and periodic extrapolation provide the requested positions. The release sine half-cosine and nonlinear stop derivative are not applicable to these callers. Also, idEntity::UpdateSound already passes velocity to the emitter. Neither pinned PC sound backend applies Doppler from the missile loop argument (Outcast CODE-mp/client/snd_dma.cpp:1032 and Academy codemp/client/snd_dma.cpp:1924). OpenJK enables that effect separately. Q4 uses the sound shader Doppler flag. This supersedes the earlier missing-emitter-argument finding.

## G2 impact time and remote rest

Raven 85f5846 and d71d53e8, SP g_missile.cpp:430/531 and MP g_missile.c:518/651, G_MissileImpact evaluate direct damage at level.time. G_BounceMissile samples the fractional hit time instead. The direct damage branch of idProjectile::Collide accounts for gravity still pending in SlideMove and the launch prestep. Campaign airborne thermals use their launch segment. Rolling, liquid or grounded native motion and deployed charges keep their own integration. Both campaign FX_FlechetteProjectileThink callbacks use an upward fallback for a stationary projectile. Bolt trails, light selection, accuracy and hit ownership are unchanged.

In both arenas a qualifying low-speed flechette grenade rests on contact while its fuse continues. idProjectile::Think skips the next leg for a resting particle. WriteToSnapshot represents the resting unsynchronized grenade with the existing STUCK value, rest epoch, position and visual direction. The server stays LAUNCHED. ReadFromSnapshot repairs a hidden local impact or late arrival without launch effects, binding or another fuse. A subsequent moving correction resumes flight. Synchronized charges retain native physics snapshots. The protocol carries no roll component and cannot retract an already presented one-shot effect.

R3 owns remote flight reconstruction. Check a client entering visibility during rest, a forced moving correction and a terminal-only snapshot. An unseen pellet bounce and linear deflection need a gravity discriminator before remote equivalence can be claimed. Compare server and client position and heading through both transitions. Keep SP arbitrary-time gravity changes on thrown models and detached limbs open under G2 until compared against their native physics owners.

### G2 trajectory fixture results

Release 9f316acee includes 1d47567e7. The linked and staged game_x64.dll both hashed to SHA-256 8A77BC6386AA9EAD1EA1642B04735A1B6D8070AA91AD78E70C2B1BE27CDDE308. Fresh resolver diagnostics returned no errors in the affected translation units. Combat policy, saber sweep, native BSP and Raven text fixtures passed, including both retail score inputs. Compile-time checks covered campaign free flight and thermal timing, full-frame versus contact gravity, stationary heading, stopped-grenade snapshot eligibility and hold/resume selection. These checks do not exercise serialization over a connection or live restore. Group the SP mid-flight saves and MP observer corrections above with Vulkan qualification at campaign close.

## G4 ceiling turret credit

The SP G_Damage paths at 85f5846 code/game/g_combat.cpp:5168 and d71d53e8 code/game/g_combat.cpp:6469 cap damage credit by live health before its subtraction. OpenJK retains both calls. The kill award belongs to player_die. Neither arena runs these campaign counters. In JKX, f04c8c80c covered idEntity::Damage and idActor::Damage. The ceiling turret in 86f51784e bypasses both to apply its own DEMP multiplier. It now submits the adjusted amount through TrackWeaponUsageSP before ApplyDamage. The common filter still excludes nonplayers, self hits, unsupported damage methods and multiplayer. Breakable models and brushes, maglocks, thrown models, flybys and stationary emplacements already call idEntity::Damage.

Check a delayed DEMP hit after a weapon change against 11 remaining health. Expect two weapon points, no kill bonus, no repeat award on the wreck. Group both SP variants with the campaign accounting checks. The score fixture tests live and dead amounts independently of the runtime call.

## G2 campaign objects and observer dependency

The two SP G_RunObject implementations sample the requested endpoint from the launch base and current gravity (85f5846 code/game/g_object.cpp:80–105 and d71d53e8 code/game/g_object.cpp:79–104). G_BounceObject:24–59 restarts at contact except for the reversed-gravity ceiling stop, which drops the remainder. OpenJK retains that distinction. JKX now preserves the launch base and epoch with the object's damage delta, directs one native rigid-body sweep to the sampled endpoint and restores the corresponding velocity. Force, pad, impulse and zero-gravity friction start fresh segments. Native binding, spline motion, local gravity and liquid response interrupt free flight.

Both LimbThink paths (g_combat.cpp:1569/1610, OpenJK codeJK2:1548 and code:1651) resample from the active segment after a gravity change. Following 812c9bc98 the rebound lead belongs to the new segment. Subtract it before computing age. Store the epoch alongside the existing saved body and reset on throw. Arena limb flight bypasses this calculation. Together with the pickup, thermal, impact and native mover findings above, this covers both campaign trajectory outcomes at source level. Check the first sweep after mid-air restore and after a rebound under changed gravity in both titles.

Both arenas remain partial. Raven G_BounceMissile changes shrapnel to gravity. G_ReflectMissile and G_DeflectMissile retain the incoming type. Neither the existing launch fields nor EVENT_MISSILE_SPEED carry that distinction. Even rvPhysics_Particle snapshots omit gravity. R3 owns the dependency in idProjectile::WriteToSnapshot and ReadFromSnapshot. Verify a late observer first seeing a linear deflection, a ricochet and then a redirected ricochet. Compare vertical velocity and position against the server on each leg. An explicit type needs a coordinated networking decision under the existing wire compatibility rule.

### G2 through G4 batch evidence

Release 25f186b88 includes 4f2501c01. The linked and staged game_x64.dll both hashed to SHA-256 C1A14C5EBC444AD6FCF358BB9FE0857C31778EB4883EDF356FE6DAF262C5A777. Fresh resolver diagnostics reported no errors in the affected units. The combat policy and saber sweep fixtures passed, including compile-time object rebound, limb gravity, command subject, feedback eligibility, damage saturation, turret credit and weapon timing checks. Native BSP and Raven text fixtures passed with both campaign score inputs.

The G3 resolver trace still reaches idPlayer::ClientEndFrame once per client after posted events, under the unfrozen campaign or authoritative server gate from 234d5eb58. No G3 score change. G2 now has 12 implemented outcomes and two partial arena outcomes. Group live restore, observer flight, feedback and delayed turret credit checks in the Vulkan qualification run. This batch adds no live verification.

## G0 arena source order

Both retail G_LoadArenas paths assign the arena number before mode filtering. Outcast 85f5846 CODE-mp/game/g_bot.c reads the default scripts/arenas.txt first. Academy d71d53e8 codemp/game/g_bot.c:292–318 and OpenJK enumerate .arena files alone. JKX previously appended the master list in both titles. The converter now records title and arenaOrder independently of custom output namespaces. It uses the effective archive list's stable file order and retains positions of unconverted entries. Check the installed sequence against that order. Custom g_arenasFile overrides and differences in loose-file enumeration still need separate review.

[ReadMultiplayerArena](../../src/tools/q3converter/Q3Convert.cpp "ReadMultiplayerArena") and [PublishMultiplayerArena](../../src/tools/q3converter/Q3Convert.cpp "PublishMultiplayerArena") retain the existing BSP identity check and Siege dependencies. Only an exact prior generated declaration can upgrade in place. SP stays outside this path. The native Raven text fixture checks numbering across files.

## G0 arena warmup, team labels and rotation

Both retail G_RegisterCvars tables register g_redteam and g_blueteam as archived server and user information with Empire and Rebellion defaults. The original shader remaps were disabled. OpenJK removed these controls. JKX keeps native team IDs and limits public changes to a single reliable message line. g_doWarmup and g_warmup replace the prior si_warmup notice alias. g_autoMapCycle survives a cvar restart. Together these bring release name coverage to 34/34 Outcast and 49/68 Academy. This counts names only. Check label changes and color, very long input, within-frame resets and the four control edits before a map restart. Academy's remaining 19 notices need the corresponding collision, mode, logging, terrain and vehicle owners described in [arena settings](#g0-arena-respawn-and-combat-settings).

Outcast 85f5846 g_spawn.c:803 enables casual warmup at map load. CheckTournament waits for two players, requiring both teams only in CTF. A duration edit starts a new countdown and a lost roster cancels it. Expire strictly after the displayed last second. Academy d71d53e8 disables that branch and clears warmup in CalculateRanks. OpenJK later reinstates it. [ArmInitialDelay](../../src/game/mp/GameState.cpp "rvGameState::ArmInitialDelay") extends 8a0e04338 and 2badccf48 for Outcast only. Explicit si_warmup and managed matches retain native readiness. Test a six-second warmup with joins, duration edits, a departing player and a global restart. Repeat with Academy, Duel and native readiness as controls.

[G0 arena source order](#g0-arena-source-order) feeds [rotation](jkx-modes-source-inventory.md#g0-rotation-consumers). Both campaigns remain outside server notices. The SP owner review traced difficulty to 6e2366025, secrets to 64559f1c2 and Academy tiers to ad49bc3cb. Missing literal cvar names include commented foot-slide reads. Academy mission owners must check prisoner objective counts across save/load against Q3_Interface.cpp:9512 and cg_info.cpp:65. Vehicle owners must compare rider and NPC strafe gates for g_speederControlScheme at V10.

### G0 arena batch checks

LLVM 23.1.7 Release at d98f49238 passed the native combat policy, saber sweep, Raven text, RBSP, both campaign music profiles and server reply budget checks. The budget fixture now recognizes multiline declarations, includes both labels and passed with 127 server settings and eight failing negative controls. Converter numbering, countdown eligibility, roster loss, duration edits, sparse arena ordering and wraparound were covered by fixtures. Fresh diagnostics reported no errors. Build and staged SHA-256 prefixes matched for game_x64.dll (6AA322E9A0C2EB19), jkx.exe (387AD197B99B4169) and jkx-ded.exe (2E3D34DD8D082D03).

FFA Raven and FFA2 still have pre-G0 map definitions. Regenerate the declarations through the converter before grouped Vulkan checks. Verify that a single installed eligible arena stays in the same game and that a forced game type change never selects the other title. Actual wraparound needs a second eligible arena of the same title. No live credit from the fixtures.

## G0 two-client arena checks

The server change outcome in [the earlier review](#review-systems-server-cvar-change) now has all 34 Outcast tracked keys. Comparing CODE-mp/game/g_main.c at 85f5846 with the effective public names in ServerSettings.inl gives no missing or extra keys, case-insensitively. Both titles split G_UpdateCvars across server publication, the title-specific watch list, effective value selection and the revision sampler. The original announcements use table order. JKX keeps native publication and localized reliable chat with a bounded line and uses its own list order. This implements the Outcast notice decision, without claiming matching presentation or a live test of every value. Academy still lacks the 19 settings identified in [G0](#g0-arena-warmup-team-labels-and-rotation).

Run tools/tests/jkx_mp_prediction.py with the retail Q4 basepath, --x 3840, --foundations jk2/ffa_raven or jk3/ffa2 and --g0. The staged code at 55badfc8e was linked before its commit (8531804c.dirty). SHA-256 prefixes for the linked and staged game, client and server match at 6D62F78DBE70C2F2, E697204174B4CDB5 and F864FF4AB75F3104. Two muted Vulkan clients at 1280×720 joined opposite teams in each match. Each peer saw both labels and just the final four after a duration edit to eight and back within one frame. A full restart creates a new authoritative session, so its first transition starts from inactive. On Outcast the post-edit interval ran from 21872 to 24896 ms, then reached play at 24912. Academy entered warmup at 30224 and play at 30256 despite the same settings. These are server times. See [rotation results](jkx-modes-source-inventory.md#g0-two-client-rotation).

### G0 campaign checks and G4 accounting regression

The same [Vulkan binaries](#g0-two-client-arena-checks) passed jkx_campaign_settings.py with settings_74061bc7fb0f and its restart. Pit and Yavin1b alternated twice in one process. Both rejected gravity edits, restored their own saber preferences and kept Academy values out of the archived Outcast profile.

The first Academy accounting run sampled health before the E-11 bolt landed. Kejim also exposed intermittent head misses and a prior saber target taking Grip priority. The isolated jkx_foundations_sp.py fixture now starts without a prior lookEnemy, aims from the weapon at center mass through firing and samples the actual hit for up to 600 simulation milliseconds. It requires the hit before Grip. It does not test prior-target preference. The replay still uses the saved first deadline and allows a new random second interval.

With --map-change, r5_jk2_bf340371 and r5_jk3_899211ec both recorded health 200 → 185 from the shot, then 185 → 179 from one Grip pulse before and after reload. The first pulse occurred at 12976 ms on Kejim Post and 26160 ms on Yavin1b in both branches. Both stations stopped at 12 remaining. The fresh Yavin1b and Pit players had 72/72 and 38/0 health/armor respectively and no stale channel or accounting state.

## G0 Academy Duel and public settings

Both G_UpdateCvars tables (85f5846 and d71d53e8, game/g_main.c) agree on the order of the 33 common notices. UpdateServerSettings walks that sequence with the title-only entries in place. The two-client fixture changes settings out of order and checks reception order. SP bypasses arena registration.

Academy adds three settings. AddTournamentPlayer skips challengers at 999 ms or above when high ping is disabled. CheckVote adjusts the frag limit across the Duel family boundary. Unlike later OpenJK it leaves the time limit alone. ClientUserinfoChanged logs the accepted public projection on opt-in, following OpenJK's repeated-publication marker. Native server logging replaces the retail game log. Neither the raw client dictionary nor private session data is printed. The projection omits unavailable statistics.

Check the ping boundary, re-entry after recovery, accepted votes in both directions, explicit packed limits and the escaped public projection. Compile and source review only until grouped qualification.

## G0 Academy saber trace settings

The Academy release table now has 56 of 68 tracked keys connected. Exclude debug-only g_disableServerG2 and the short d_powerDuelPrint initializer whose true value initializes modificationCount. OpenJK tracks the latter. Outcast retains 34 of 34. This measures change notices only. [Saber trace consumers](jkx-saber-source-inventory.md#g0-academy-trace-consumers) use server information for both replay and authority. The four settings leave SP and JK2MP decisions alone.

Remaining Academy notice dependencies and checks against d71d53e8 codemp/game:

- D1 team loadout owns g_jediVmerc. Verify reciprocal team and Force restrictions at g_client.c:3333 and g_cmds.c:732.
- D8 Siege owns d_siegeSeekerNPC and g_siegeRespawn. Verify a remote actor instead of a drone at g_items.c:1098, then temporary spectator, suppressed inventory and wave release together at g_active.c:3465, g_client.c:1096 and g_main.c:3677.
- D5 round end owns g_slowmoDuelEnd. Check synchronized match time through the final blow at g_combat.c:2357.
- Vehicle movement owns bg_fighterAltControl. Check fighter pitch and yaw. Terrain generation owns RMG. Check a generated arena with objective locations.
- The saber trace owner must separate legacy interpolation from damage policy for d_saberInterpolate and g_saberTraceSaberFirst. Check both interpolation modes against body-first and blade-first hits in private Duel and FFA (w_saber.c:8463–8616). sv_fps drives proxy extrapolation at w_saber.c:8067. Compare proxy contacts to JKX indexed sweeps before changing that path.
- R3 posed collision needs projectile surface rejection for d_projectileGhoul2Collision, distinct collision and visual skeletons for d_perPlayerGhoul2 and converted collision levels for g_g2TraceLod. Compare a missile hull graze, a custom skeleton alongside a standard one (g_client.c:1457) and two levels on the same actor.

### G0 ordered notice qualification

At ee8a8fe35 the linked and staged SHA-256 prefixes matched for the module (62EC6ED1438E7D21), client (171F1402F4D0A270) and dedicated server (2D5401C419987577). Both Vulkan two-client runs of jkx_mp_prediction.py --foundations with --g0 passed on jk2/ffa_raven and jk3/ffa2 at zero impairment. Both clients received automatic rotation, warmup and red and blue team changes once in release order despite different command order. Restart, warmup policy and rotation passed. These were team sessions. They do not establish live Duel admission, vote correction, opt-in log output or changed saber contact.

Release combat policy including public projection, Duel and trace settings, saber sweep, Raven text, both campaign score inputs, BSP and connection budget passed. No campaign gameplay was changed or rerun in this batch.

## G1 Academy NPC slot reuse

This supersedes the older missing finding in [implementation](#implementation-systems-npc-client-storage). In d71d53e8 codemp/game/g_utils.c G_CreateFakeClient returns storage by entity number. NPC_Spawn_Do resets it. G_CleanAllFakeClients walks the slots but G_FreeFakeClient has no executable free operation. OpenJK retains that distinction. JKX creates a fresh server actor (8ae18a12e) and owns the saber controller on that actor (8441dbd94). Native unregister invalidates the slot. The additional JKX safeguard is [FreeActorCallbacks](../../src/game/script/Script_Thread.cpp "idThread::FreeActorCallbacks") from 5a945b55c, which ends pending orders by generation before reuse. This is a teardown dependency, not an allocator. Both campaigns use the same callback owner. Outcast MP bypasses it.

With 009eea71a binaries (game SHA-256 prefix 62EC6ED1438E7D21), run tools/tests/jkx_npc_replication.py --scenario reuse --x 3840 with the retail Q4 basepath. An Academy arena spawn callback waited for two Vulkan clients, created Luke with 20,000 health and a four-second order, removed him after three seconds and spawned a Gonk one frame later. The server and both 720p clients saw slot 45 change from spawn 73773 to 77869 with distinct models and no subsequent Luke samples. The droid initialized once at 100 health. The order started once and never resumed through the two-second observation window after replacement.

The mobile case remains partial. Academy allocates 32 vehicle records and OpenJK allows 512. V10 owns the MP conversion gate in Q3Map and the mounted actor currently excluded by jkxMount::Spawn. Repeat alongside a vehicle, disconnect the driver and check both references through slot reuse and restart. Stationary guns do not exercise that contract.

## G3 pain clocks on match pause

Both arena releases (85f5846 and d71d53e8 game/g_active.c) and OpenJK P_DamageFeedback test the wound deadline strictly, suppress the ordinary reaction for 200 ms on quiet hazards and set a 700 ms deadline after a reaction. Academy can retain a small pending hit. The Q4 match pause keeps advancing engine time while ClientEndFrame skips gameplay. The previous pause path shifted Force and hazard state but allowed these reactions to expire.

[ShiftPainMP](../../src/game/jkx/mp/Pain.h "ShiftPainMP") keeps the optional quiet deadline and the two independent 500 ms reaction clocks aligned with play. The time origins can begin at zero. Shift once per paused server tick or new client frame. The zero-delta view update and replay must leave both clocks alone. Damage totals, direction, health, the SP end frame and wire fields stay unchanged. G3PauseTest exercises the first 500 ms threshold, 700 ms boundary, 200 ms quiet period and retained Academy damage. Check actual event suppression across a match pause separately.

## G3 and G4 command and credit checks

At 4d84cccbb the Release client and game module matched their staged copies (SHA-256 prefixes 48A1290A8A722B8E and 687F38B60728D461). The policy test including G3PauseTest, saber sweep, Raven text and both score files, BSP and connection budget passed. All live runs used isolated profiles, muted 720p Vulkan and the secondary screen.

- Run jkx_mp_prediction.py --pause-feedback jk2 or jk3. A listen host and a remote peer played on each of FFA Raven and FFA2. A 25-point shield hit produced one reaction. A pause and native five-second resume countdown intervened. The next 25 damage reduced health without a second event inside the cooldown. A later hit produced the second event. Server and remote player life, health and direction matched on both events. Health went 109 → 84 → 59 on Outcast and 105 → 80 → 55 on Academy. The harness explicitly disables team damage for FFA because the earlier team profile blocked countdown with competitive rule 26. The host needs developer mode for the damage command.
- Run jkx_foundations_sp.py --turret. Kejim Post r5_jk2_ff43f7be and Yavin1b r5_jk3_3d4b0429 used a test projectile speed of 80 to allow a real weapon switch. Compared with [the proposed 11-health case](#g4-ceiling-turret-credit), a 41-health turret also distinguishes the DEMP multiplier from an ordinary 15-damage hit. Both runs saw the E-11 selected 1680 ms before destruction. DEMP credit advanced 2 → 7 and stayed at 7 after firing again at the wreck. No actor kill bonus. The earlier acquired point during the switch belongs to weapon time.
- The --map-change fixture supplies malformed multiword amounts after valid health and shield commands. Both titles rejected both invalid tails and retained 94 health and 6 armor after the controlled hit. The test removes the elapsed whole weapon seconds before requiring exactly the rounded damage credit. MP does not use these campaign counters.

Kejim Post → Yavin1b (r5_jk2_bb0fd97c) and Yavin1b → Pit (r5_jk3_153d5674) both printed `R5_RESET 0 0`. Destination health and armor were 72/72 and 38/0 respectively. In both campaigns the shot reduced target health from 200 to 185. Grip reduced it to 179 on the same simulation tick before and after reload (12992 ms in Outcast, 26160 ms in Academy). The first Academy run quit before the reset callback executed and supplied no transition evidence. The repeat allowed 500 ms for that callback instead of eight render frames.

## X4 mounted poses and holds

- **Academy arena.** G_AllocateVehicleObject, G_CreateFakeClient and G_CleanAllFakeClients allocate and release per-entity backing state. V7 and V10 supersede the earlier missing mount finding. The native vehicle spawner allocates a separate jkxMount. Its positions, passenger life checks, snapshot reader and stale cleanup keep seat ownership independent of the client array. The destructor releases remaining replicas. Native entity lifetime replaces Raven's static vehicle pool and fake-client array, including their separate allocation limits. Check pilot loss, observer re-entry and slot reuse.

## X6 menu capture and conditions

The shared command table registers uimenu for named campaign pages. OpenNamed verifies campaign, player and page context. Both multiplayer modes decline activation. Session input capture preserves binding release through editor changes. See [menu ownership](jkx-presentation-source-inventory.md#x6-menu-capture-and-conditions).

## X6 published server settings

Both arena variants poll server changes in release order. Outcast retains its 34 release notices. Academy now places Jedi versus Merc after objective friendly fire and Siege respawn after forced respawn, and tracks alternate fighter control. This covers 59 of 68 release names. Registration and actual consumers for g_saberTraceSaberFirst, d_siegeSeekerNPC, d_perPlayerGhoul2, d_saberInterpolate, d_projectileGhoul2Collision, g_slowmoDuelEnd, sv_fps, g_g2TraceLod and RMG remain outside the current JKX table. The debug-only server Ghoul2 switch is excluded.

Retain the D6 notices for si_jkRules and g_maxHolocronCarry (93cd67ad2). Outcast and OpenJK do not track the carry value for announcements. The original Academy release disables that mode. JKX supports the restored mode, and both pickup and regeneration now read the published cap. Pending changes no longer affect pickup decisions before publication. No campaign or wire change.

## X12 trajectories and triggers

BG_EvaluateTrajectoryDelta, G_MissileImpact and G_BounceMissile agree on stationary shrapnel. This extends the earlier grenade correction from b611a6067 and 9f316acee. The snapshot layout stays unchanged.

- `systems.trajectory-sampling` Both server paths clear residual velocity on stationary flechettes. The existing STUCK pose carries the endpoint without restarting the fuse. R3 projectile snapshots still omit the gravity discriminator for first visibility after an unseen moving bounce. Compare linear deflection, a missed ricochet and their first remote sample before closure.

Source review only. See the [qualification record](jkx-sourcemap-qualification.md#x12-trajectories-and-triggers) for checks.

### Q9 title sound declarations

The native engine registers `sound/` with recursion disabled. The JKX module
registers `sound/jk2` and `sound/jk3` the same way during
[`Init`](../../src/game/Game_local.cpp "idGameLocal::Init"). This makes
the title-owned chunks, Mark parts and boss declarations available before
spawn-argument precaching. Both folders are available in either session mode.
The mod check uses `fs_game` and does not select a mission, alter cvar
defaults or change client/server dispatch. No retail rule changed.

On the packed release maps both games previously fell back to default
samples for the 17 debris shaders per title. Vulkan SP runs on Kejim Post
and both Yavin maps resolved the sounds after registration. Pit and Pit2
also loaded successfully. MP reachability was checked in source only.

### XL250 arena setting notices

Academy G_UpdateCvars includes d_siegeSeekerNPC in the server notice sequence. The existing seeker deployment consumes the setting. The other eight unsupported cvar consumers stay open. Check a change while dedicated clients are connected and compare the next deployment. Outcast registration remains independent.

### XL290 Classic campaign and actor bindings

Academy arena server notices now include d_saberInterpolate and g_saberTraceSaberFirst in retail order. Check announcements, duel-only selection and cvar reset across a map change. No SP cvar policy changed.

### XL300 Classic confirmation and campaign callbacks

Outcast droid spawn dispatch broadens recognized profile names. Shared first-death timer cleanup still follows OnDeath and precedes the campaign protocol cue. Recheck repeated death notifications and ordinary officer loss separately.

### XL330 Classic menus and combat

InitConsoleCommands adds the local campaign levelshot path. The live-player and cheat guards precede capture. Check multiplayer rejection and explicit camera paths separately.

### XL340 Creation and flight

Mount spawn initializes the Academy campaign fighter deadline. Arena station ownership and native session lifetimes remain independent. Check the first occupied frame after ejection.

### XL350 Classic controls and trails

ReadRunnerStage accepts density and variance as separate ranges for model emitters. Non-model stages retain their own grammar. Check missing range endpoints and scalar defaults before publishing a runner.

### XL360 Classic load and probe effects

InitConsoleCommands registers playmusic alongside campaign commands. The callback rejects multiplayer, missing player or world and unset campaign title before reading the score. No save or packet fields change. Check both campaign titles and a multiplayer console request.

### XL370 Campaign saves and arena contacts

Keep the existing event ordinals. The appended Academy NPC event carries 25 bytes on the live path and one byte for body replay. Use matching builds. Reject stale or duplicate cuts and keep timer expiry independent. Check reconnect and corpse visibility with delayed snapshots.

### XL390 Video warning and flight replay

Raven G_BounceMissile switches reflected shrapnel to gravity. The world speed event now distinguishes equal-speed linear redirects from moving gravity legs, including late arrivals and join replay. Launch and RestoreForceMissileMP resample by spawn and command time without a second fuse. Test unseen bounce and first visibility with matching peers. Terminal impact-only snapshots remain a separate limitation. RunnerImpactRule and RunPhysics separate ordinary endpoint checks from expensive tracing. Academy MP ordinary usePhysics integrates without contact. Academy ship_explosion2 and dest_destroyed emit independently randomized hull fragments and damp spin per mode. Check delayed births and refresh converted effects. Inverted bounds and unrelated emitter graphs remain unresolved.

### XL400 Campaign setup and shields

JKX bolt effects wait one millisecond before validating the joint. Queue zero-delay portal and bolt particles before sampling, resolve delayed emitter position and use the current bolt at birth for marked templates. Check live portal order, post-start removal and remaining graphs.

### XL401 Arena settings and scripted props

The t1_rail and taspir2 misc/genrings runner uses two cylinder stages, one to two and two rings with 500 and 1800 cull distances and 250 ms lives. Keep start radii for unflagged endpoints. Native conversion shares a scrolling ring mesh. BSE samples linear alpha endpoints once per particle. Check env/vbolt, rockettrooper/light_cone and LOD separately.

### XL402 Campaign sound and arena options

Both SP setup.menu sound groups now keep the original label alignment, 128-unit rails, volume and speech hints, EAX logo and toggle in the retained Setup frame. Native gain above unity survives opening, while direct edits use the retail range. The sound quality row opens actual device options because openQ4 has no s_khz choice. Return republishes mixer values. The native loader now exercises both frames, slider detail and video warning bindings. Check loaded art and pointer response in grouped play. Classic Create Server follows ui_force.c rank wrap 1 to 7, JO ui_main.c saber exemptions (32767), JA full mask 262143 and Duel Limited 32741. Keep arbitrary server masks intact until edited. Both frames expose team balance and map cycling with the original hints. Verify the wider Academy Advanced page separately from the retained host controls.

### XL405 More Video and arena admission

Raven codemp FxScheduler rounds even fixed fractional counts and scales wide ranges with fx_countScale. Academy graphs opt in through ravenAcademyCount and BSE checks mode at playback. Both campaigns and Outcast MP keep their original count rounding. Preserve sound distribution alongside attenuation. Refresh converted declarations before checking delayed portal sounds, vehicle shots, fragments and moving attachments.

### XL409 Classic Setup and gameplay

NPC death bookkeeping retains the first-death guard. Raven DeathFX in codeJK2, code and codemp dispatches CLASS_SEEKER at currentOrigin with the upwards small explosion. The two env/small_explode sources match. Map profiles and the deployable bind fx_seeker_death. NPC death and deployed self damage converge on the same presentation helper. The SP camera check survives the native freeze but passive and BS_CINEMATIC actors keep their order. Academy MP uses the existing PVS effect event. Check exhaustion, interruption, restoration and one visible burst per death. Other droid effects and missing event samples remain separate.

### XL411 Server information and frame events

Raven bg_slidemove PM_VehicleImpact and OpenJK keep m_iHitDebounce in local Vehicle_t. Permit piloted speeder brush slowdown on the owning client and keep damage and impact feedback authoritative. Retain the overlapping 200 ms contact across a snapshot, discard future or previous-pilot contacts and shift retained deadlines on pause. No packet change. Check two clients before contact, at expiry and on pilot change. ET_TERRAIN still requires world collision from RMG.

Runner graphs add 122 campaign placements. Outcast env/huge_explosion uses two simultaneous voices, rocket-first sheets and the authored burnmark image. Academy hugeexplosion1 uses extended attenuation and independent mark choices. Resolve powerbolt variants and absolute spout motion through native conversion. Check overlapping bursts and mark variation in motion. Traced electricity needs child endpoint propagation in converter and BSE.

### XL412 Classic passwords and world effects

Academy MP CG_VehicleEffects revs on stopped to positive speed. Listen hosts sample authoritative speed, remote riders sample snapshot edges. Clear stale state on loss of visibility. Check first visibility, reverse and repeated predicted commands independently of mounted muzzle effects.

Outcast and Academy SP FxScheduler sample independent second origins and trace authored rays at birth. ExportRunnerArcs and native line particles retain the chosen endpoint. Check lightning and electricity against a moving blocker. Outcast env/beam still needs model-less child emission in BSE. Academy MP Siege Korriban red_cyc reads ten authored stages including eight width ranges and both cylinders. Check shaft widths and ring spacing.

### XL413 Classic favorites and actor feedback

Academy MP Board plays the ignition cue on each accepted rider. Retain the ambient loop across promotion, reconstruct from pilot identity after PVS entry and release on disconnect. CG_VehicleEffects tests the listener, relative velocity, distance and two-second deadline for flybys. Check pause, spectator, boarding, late join and instance transfer. Terrain and missing turret assets remain separate.

Both campaign PM_Footsteps paths retain an active blade during ordinary throws. Academy selects reverse single, dual and staff walks and RUNBACK2. Preserve the signed library rate for explicit clips and exclude reverse-authored playback from foot-slide scaling in PM_SetAnimFinal order. Check scripted backing and a moving throw. Boot-depth and low-stance contact measurements remain open.

Outcast env/beam uses a point emitter with no visible model. The two traced lines and moving origin emit env/beam_lights until collision. Evaluate the child effect gate before the two independent bolt draws. Compare CEmitter::Draw and FxScheduler with BSE trail emission at 3000 units per second. Check the first solid, light lifetime and invisible mover in newly converted Kejim Post and Cairn Reactor. Other graph families remain independent.

### XL415 Server browser and vehicle effects

Both SP g_combat DeathFX paths and Academy MP emit Gonk audio before the burst. Use hull-relative origin for the campaign Gonk and preserve Sentry sound order. The mouse and astromechs play after the effect. Outcast MP has no corresponding actor. Check destruction during movement and simultaneous kills. Missing Mark rigs remain separate.

### XL416 Classic host and simulation

Academy MP PM_CheckWaterJump checks the lower obstruction and rejects any upper contents in the pinned release. OpenJK narrows the latter mask. ProcessGroundJK3MP and FinishHoverJK3MP handle launch, timed gravity, support and release. A separate hull event synchronizes the expiry on change and initial active visibility without extending snapshots. Check correction, pause, initial visibility, landing and stale reset with two clients. This does not resolve RMG or other vehicle families.

### XL417 Classic play and solo

Academy quickgame.menu selects the arena before quickgame2.menu rules and QuickBots. StartMenuServer hands a validated local Academy session to SpawnServer_f. Local commands and bots remain active without binding a host socket or sending master heartbeats. Check Solo, exit and subsequent public hosting including engine reload. Outcast keeps its own host route.

### XL418 Move demonstrations and effects

Outcast SP env/tie_death and Academy SP env/rockfall_noshake dispatch through the native runner graph. Model particles submit the TIE body and wing on one trail and collision clock, or choose individual rock geometry and material. Use the Raven trace end for impact children. Check Artus Topside, Doom Detention, Yavin Canyon and T3 Rift after re-export for sparks, impact, bounce and sound. No matching MP map consumers identified. General emitter coverage remains partial.

### XL421 Classic bindings and script operands

Outcast Artus meteor runners trace a point with an attached rock model. Launch trails, delayed shake, burn, two alpha clouds and independently attenuated impact voices follow the collision. Share alpha frame slots with the Academy probe. Restore Artus medium explosions, Yavin Final wall smoke and both campaigns’ lava spurts. Both archived lava samples contain silent PCM. Reconvert and check hit-only children and launch sounds live. Slime and thruster spray still need sprite impact children.

### XL422 Controls and contact effects

RunnerImpact and ExportRunnerSplash bind contact children through native BSE rather than emitting on a timer. The two SP CParticle::UpdateOrigin paths retain trace normals and no-impact exclusion. Eight graphs cover 27 Outcast and six Academy placements, including thrusters, slime, water, airborne tails and a no-impact variant. Steam belongs only to the first shower. Reconvert and check wake, bounce, splash sound, timer expiry and SURF_NOIMPACT. No matching arena placements found.

### XL423 Classic navigation and actor fields

Academy MP CheckExitRules diagnoses time, both team limits, duel wins and ordinary kills once at the queued end. Capture and active Power Duel elimination are silent. Raven d_powerDuelPrint initializes modificationCount. OpenJK tracks changes publicly. Preserve the release behavior. Check tied and final frames. Registration and server change handling remain partial.

Of 68 tracked names, 62 have declarations and table entries. Collision owners still need individual Ghoul2 proxies and posed projectile and trace LOD checks. Match timing needs slow motion end recovery. Saber contact needs sv_fps extrapolation and cap checks. Terrain needs RMG route visibility checks.

### XL424 Arena controls and NPC playback

Both campaigns select the controlled humanoid's weapon and backward gait before applying the existing travel conversion. ControlCommand bypasses normal AI animation travel. PM_SetAnimFinal in Academy cuts the blend on reverse clips including BOTH_WALKBACK_STAFF. Match rate when a looping torso rejoins the same leg phase without changing attack channels. Still measure 64 ms contact and the previous 3.70 unit transient boot dip with jkx_npc_stride.py.

### XL425 Controls and actor effects

Runner graphs now dispatch linked sparks, blood sparks, shaft arcs and traced Academy bolt endpoints. Preserve child count and delay in native conversion and BSE. Dispatch inventory covers 1,184 of 1,184 Academy and 558 of 559 Outcast placements including specialized Kejim handlers. The asset owner must locate explode1 for yavin_courtyard. Check visible endpoint clipping and nested playback in both campaigns. Dispatch counts alone cannot verify rendering.

### XL426 Arena options and Academy views

Academy MP CG_Missile emits shotFX at the visible projectile alongside the model. VehicleShotFlightJK3MP checks the local instance and PVS and deduplicates replay by frame. Eight available effects serve eleven weapon definitions. Preserve the 50 ms default and width alias during native conversion. No MP wire or save layout changes. The pinned Academy SP release has no equivalent iShotFX call. Later OpenJK SP scales trails over 75 ms. Check fresh vehicle exports, mine, walker missile and volley playback during replay. Missing bomb and ion media remain asset dependencies.

### XL427 Player Setup and shared effects

Academy PM_Friction shares dry drag, knockback exclusion and additive water drag across modes. Campaign hover samples retain 1, 14 and 28 units on a 32-unit chassis, the 100 ms spawn window and airborne coefficient 0.1. Compare NPC_Begin and NPC_ParseParms. Check deep water and ledge recovery against PM_WaterMove before closing SP. CG_OffsetThirdPersonView carries the final lateral offset once into the next damped frame. Check repeated same-tick aim and the next frame under joystick strafe.

### XL432 Classic notices and impact feedback

Academy MP player_die and slide impacts retain the hull on delayed falls across seat changes, credit the immediate ram pilot and resolve recent pushers on eligible world or self deaths. Crew explosion attribution includes the deadline and pauses with the match. ET_TERRAIN remains unsupported.

Release compiled and the staged DLL matched the linked module. Native UI, combat policy and effect fixtures passed. Checked both Classic controls exports, 228 bindings, eight language tables and Academy melee declarations and graphs in the staged runtime. The broader sound check still needs the separate deployable bank. Pending grouped Vulkan checks cover acknowledgement, droid deaths, melee contact, falling poses and driver changes during delayed deaths.

### XL439 Server dialogs and combat timing

Academy MP WP_SaberPositionUpdate uses sv_fps for held blade lead. Use the sum of absolute velocity components with a normalized direction and a 70-unit cap. Share the projected samples across authoritative and replay paths while keeping visual hilts and thrown sabers independent. Trace against solids before advancing the proxy. The synchronized setting does not set Q4 tick duration. Check a wall, a moving duel and reconciliation at different rates. Five Academy settings still lack their gameplay consumers among the reviewed server notices. Check Ghoul2 tracing and LOD, duel slowdown and RMG independently.

Release build, DLL 5399707EBFB9. The 215 retained model checks, 163 input checks, arena frame audit, saber sweep, combat policy, native BSP, Raven text and BSE math fixtures passed. The wider retained session gate stops at its existing connect.rui allowlist. Live matches and visual comparison remain pending.

### XL440 Classic list controls and actor feedback

Academy SP Rancor_Attack can back out of a close grab without a navigation goal. Select BOTH_WALKBACK1 for that request and retain walking on approach. SetCampaignGaitRate now reaches autonomous full-body in-place Rancor and Mine Monster loops. Keep scripted clips, Wampas, Howlers and root movement distinct. Check foot events 2 and 18 forward and 2 backward, audible cues and planted feet over 64 ms.

Release DLL D48A79471B46 matched the staged module. Passed 169 scrollbar checks, 215 retained model checks, combat policy, saber sweep, BSE math, BSP and Raven text fixtures. Live visual, sound and impaired-network checks remain pending.

### XL441 Feeder scrolling and Outcast flight

The new console command uses the existing SP cheat gate. Player initialization clears the old ship. See [Outcast flight](jkx-player-source-inventory.md#xl441-feeder-scrolling-and-outcast-flight).

Release DLL B2E95702DBB1 matches the staged module. Passed 177 scrollbar and 215 retained model checks, Classic arena frame checks, combat policy, saber sweep, BSE math, BSP and Raven text fixtures. Live Vulkan, network and reload checks remain pending.

### XC11 late arena settings

Both FFA Raven and FFA2 passed `jkx_mp_prediction.py --clients 1 --arena-settings` on dedicated servers with a delayed Vulkan peer. The linked and staged game module matched (`47c78fd7f82c4d97bf617bf7b2e2bfa17297cec7c15882d02a6637f85d3b80ef`). Five restricted settings stayed latched through the partial publish and rescan and took effect at restart. The step switch in the server dictionary read 1, 1, 0, 0 at startup, publish, rescan and restart. Both peers received gravity 640 and knockback 960.

The original 6e2366025 fixture incorrectly expected the peer's local step cvar to reflect server info. Academy SlideMove reads the dictionary in MP, like the server-info path from g_main.c through cg_servercmds.c to cg_predict.c at d71d53e8. JK2MP 85f5846 has no step switch and the Outcast movement branch ignores it. These checks cover publication and synchronized cvars. A client slope trace would be needed to qualify step motion.

### CL9 trajectory sampling

Both campaign item bounds and arena trajectories sample TrajectoryGravity. Keep the gravity calculation with the shared movement contracts. Preserve native collision and the flechette reflection order (209adb8d13 and a8acd6c306).
