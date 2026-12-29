# Outcast and JKX world interactions

## XC3 settings and client state

A running campaign fx_runner or Academy arena loop can change snd_mid without a transition in the enabled bit. UpdateLoopSound compares the playing identity at each request, stops the old channel and records a new binding only on success. A stale actor clears its binding. Outcast arena effects retain pulse-only sound. Check A to B to silence, re-entry and restore with another emitter unchanged.

## XC2 shared prerequisites

Both Raven releases register the authored fxFile in SP_fx_runner. After the established special cases, the converter now resolves unlisted particle, light and sound stages from the effective archive and reuses duplicate references. Required unsupported effects still fail. The two-title native storm fixture compares mapped and unlisted particle output, materials, textures and instance references. It also checks the burst count and paired bounce values used since XL430. Complex child graphs, portal scheduling and delayed playback still require XC4.

## XC1 closure checks

The Academy child hull and navigation decisions depend on skill in SP and active mode in MP. A supported runner still needs a separate graph check with an unlisted valid path. See the [decision register](jkx-sourcemap-qualification.md#xc1-decision-register).

## XC0 dependency review

Academy MP door passability now has callers in both failed-edge tracking and steering. Recheck master activation and secondary trigger constraints. See [XC0 review](jkx-sourcemap-qualification.md#xc0-review).

## Campaign breakable collision

Kejim Base source entity 252 is a one-health `func_breakable` on inline
model 88. Its collision comes from patches. The native writer previously
accepted this representation only for Academy Siege. Campaign breakables
now use the same local patch writer, which rejects a damageable receiver
without a solid patch. The loose Base export preserved the authored
surface on `q3_breakable_252` and compiled its collision model in the
diagnostic profile. This does not resolve the map leak or verify damage.

## L7 converter bindings

Q1 moved helper declarations without moving their callers out of the
native converter (58f87fa95, ba2bb07a0). The campaign runner pass still
owns the Outcast station aliases and actor selection. Model readiness
now uses the item catalog (50fb3ed55). The walkway and beam checks follow
292ea1117 and 6392d634b. Keep those asset dependencies separate from
runtime entity dispatch.

The usable brush export adds shader frame metadata (db55ec200).
Academy SP accepts the first component of a triplet supplied as scalar
modelscale (c76c6a070). Per-axis scale and MP validation stay separate.
These differences predate L0. No map data was changed for placement.

## L5 brush dispatch

Keep the [fragment owner](../../src/game/jkx/common/entity/BrushChunk.cpp)
and material table together. Campaign models dispatch before losing their
intact hull. Both SP titles and JK3MP use the brush count and material
path. CampaignChunks retains campaign rounding. JK3MP uses ChunkCount.
JK2MP bypasses EmitChunks and derives the piece count from the diagonal
on the client. Both arenas use the same event transport and instance checks.
The Academy rotor and breakable pain decisions retain their own damage
guards. See `7d5fca981`, `11b949d44`, `43dff63c1` and `c52f4026d`.

## L4 campaign pickup eligibility

Touch, look and target-give query CanGiveItemSP in sp/Inventory.inl before
granting an item (`650061799`, `1cb9b7a6c`, `c708daae5`). Keep living actor,
walker, grip, knockdown and delay tests together. Preserve Academy class,
drain, use and dropped-goal restrictions and the distinct Outcast NPC team
mask. Target activation still owns delivery and NPC recovery retains its
weapon eligibility query.

[Gameplay inventory](jkx-sourcemap.md#subsystems) · [SP evidence](jkx-sp-sourcemap.md)

## Push and teleport volumes

The retail trigger files in [Outcast SP](../../references/OpenJK/codeJK2/game/g_trigger.cpp#L608), [Outcast MP](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_trigger.c#L209), [Academy SP](../../references/OpenJK/code/game/g_trigger.cpp#L635) and [Academy MP](../../references/OpenJK/codemp/game/g_trigger.c#L922) distinguish push and teleport volumes from generic script touches. `AimAtTarget` computes launch velocity. MP includes `BG_TouchJumpPad` for player movement. Teleports select destinations and gate touches, including spectator-only volumes in MP and dead actor restrictions in SP.

The native converter's trigger dispatch in `Q3Convert.cpp` handles once, multiple and hurt volumes. No equivalent class import was found for `trigger_push` or `trigger_teleport`. The authored routes can therefore lose their launch or transfer. Runtime equivalence remains open for both. The discovery queue separately proposes `Touch_DoorTrigger` because accepting a door touch precedes the existing binary mover decisions.

Source comparison against OpenJK 260c59c2. Read each row from the retail decision to the JKX owner. Runtime status is recorded separately.

| ID | Outcast SP | JKX | State and execution |
|---|---|---|---|
| E01 | [`G_SpawnGEntityFromSpawnVars`](../../references/OpenJK/codeJK2/game/g_spawn.cpp#L915) | [`idGameLocal::SpawnEntityDef`](../../src/game/Game_local.cpp) | Retail classname dispatch becomes a converted entityDef and Q4 spawnclass. q3_source_entity is a source index, never a live entity slot. |
| E02 | [`G_UseTargets`](../../references/OpenJK/codeJK2/game/g_utils.cpp#L590), [`Touch_Multi`](../../references/OpenJK/codeJK2/game/g_trigger.cpp#L164) | [`idEntity::ActivateNamedTargets`](../../src/game/jkx/common/script/AffectEvents.inl "idEntity::ActivateNamedTargets"), [`idTrigger_Multi::Event_Touch`](../../src/game/Trigger.cpp "idTrigger_Multi::Event_Touch") | Preserve the activator and authored target names. Native touch filtering and named script use are separate entry points. |
| E03 | [`Use_BinaryMover`](../../references/OpenJK/codeJK2/game/g_mover.cpp#L949), [`SP_func_door`](../../references/OpenJK/codeJK2/game/g_mover.cpp#L1424) | [`idMover_Binary::Use_BinaryMover`](../../src/game/Mover.cpp "idMover_Binary::Use_BinaryMover"), [`idDoor::Event_Activate`](../../src/game/Mover.cpp "idDoor::Event_Activate") | Mover state controls reversal and waiting. Native Q4 binding and collision own displacement. |
| E04 | [`shield_power_converter_use`](../../references/OpenJK/codeJK2/game/g_misc.cpp#L1845), [`ammo_power_converter_use`](../../references/OpenJK/codeJK2/game/g_misc.cpp#L2031) | [`jkxFloorStation::Event_Use`](../../src/game/jkx/entity/FloorStation.cpp "jkxFloorStation::Event_Use"), [`jkxFloorStation::Event_Stop`](../../src/game/jkx/entity/FloorStation.cpp "jkxFloorStation::Event_Stop") | count maps to station_remaining. setTime maps to station_next_ms. A four-unit packet may refill three pools. Debounce and the loop stop event are independent. |
| E05 | [`fx_explosion_trail_use`](../../references/OpenJK/codeJK2/game/g_fx.cpp#L382), [`fx_explosion_trail_think`](../../references/OpenJK/codeJK2/game/g_fx.cpp#L327) | [`jkxHallTrail::Event_Activate`](../../src/game/jkx/sp/entity/HallTrail.cpp "jkxHallTrail::Event_Activate"), [`jkxHallTrailPulse::Event_Tick`](../../src/game/jkx/sp/entity/HallTrailPulse.cpp "jkxHallTrailPulse::Event_Tick"), [`jkxHallTrailPulse::DamageAt`](../../src/game/jkx/sp/entity/HallTrailPulse.cpp "jkxHallTrailPulse::DamageAt") | Activation creates a pulse. Its world position and direction advance separately from radius damage and effects. |
| E06 | [`fx_target_beam_fire`](../../references/OpenJK/codeJK2/game/g_fx.cpp#L563), [`fx_target_beam_use`](../../references/OpenJK/codeJK2/game/g_fx.cpp#L641) | [`jkxFixedBeam::Event_Toggle`](../../src/game/jkx/sp/entity/FixedBeam.cpp "jkxFixedBeam::Event_Toggle"), [`jkxFixedBeam::Think`](../../src/game/jkx/sp/entity/FixedBeam.cpp "jkxFixedBeam::Think"), [`jkxMovingBeamTarget::BeginLeg`](../../src/game/jkx/sp/entity/MovingBeamTarget.cpp "jkxMovingBeamTarget::BeginLeg") | enabled controls emission. nextFire and visibleUntil are absolute milliseconds. Motion of the target does not itself retrigger the beam. |
| E07 | [`emplaced_gun_use`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L746), [`RunEmplacedWeapon`](../../references/OpenJK/codeJK2/game/g_active.cpp#L1779), [`ExitEmplacedWeapon`](../../references/OpenJK/codeJK2/game/g_active.cpp#L1681) | [`jkxEmplaced::AddDriver`](../../src/game/jkx/sp/vehicle/Emplaced.cpp "jkxEmplaced::AddDriver"), [`jkxEmplaced::SetInput`](../../src/game/jkx/sp/vehicle/Emplaced.cpp "jkxEmplaced::SetInput"), [`rvVehicleStatic::RemoveDriver`](../../src/game/vehicle/VehicleStatic.cpp "rvVehicleStatic::RemoveDriver") | Mount ownership follows the driver slot. Command angles, view position and vehicle orientation remain separate. |

## Limits and verification

The Kejim trail and beam paths cover converted variants. Arbitrary retail effect scripts and station BSET_USE callbacks require separate binding checks. Base remains blocked by its geometry leak. Test partial charge, full capacity, last packet and rapid reuse.

Both SP_misc_shield_floor_unit and SP_misc_ammo_floor_unit bind the power converter handlers. EnergyShieldStationSettings and EnergyAmmoStationSettings agree with the 100/75/50 defaults. A use at 500 ms previously allowed another packet at 600 or a completion sound at 1500. StationReady now requires 601 or 1501 respectively. Each use refreshes the 500 ms loop stop separately. The ammo packet costs up to four once across all pools. Shield transfer also respects the remaining deficit. JK2CombatPolicyTest covers the deadlines and packet calculations, without exercising sound playback.

## Additional responsibility checks

These are source comparisons. An entry naming a native service identifies where execution occurs. It does not qualify every caller or asset.

| ID | Outcast | JKX or SDK | Decision and limits |
|---|---|---|---|
| E08 | [`INV_SecurityKeyCheck`](../../references/OpenJK/codeJK2/game/g_inventory.cpp#L133), [`INV_SecurityKeyTake`](../../references/OpenJK/codeJK2/game/g_inventory.cpp#L105), [`INV_GoodieKeyGive`](../../references/OpenJK/codeJK2/game/g_inventory.cpp#L34) | [`idAI::Killed`](../../src/game/ai/AI.cpp "idAI::Killed"), [`idPlayer::UpdateWeapon`](../../src/game/Player.cpp "idPlayer::UpdateWeapon"), [`idStaticEntity::Event_Activate`](../../src/game/Misc.cpp "idStaticEntity::Event_Activate") | Partial. The actor carries def_security_key. A usable security_key panel resolves security_inventory_name in the player inventory. Missing inventory plays failure without consuming the panel. Success disables use, removes one entry and activates source_target. The retail key categories require distinct converted definitions. |
| E09 | [`SP_misc_model_gun_rack`](../../references/OpenJK/codeJK2/game/g_misc_model.cpp#L412), [`SP_misc_model_ammo_rack`](../../references/OpenJK/codeJK2/game/g_misc_model.cpp#L507) | [`PrepareRack`](../../src/tools/q3converter/Q3Convert.cpp "PrepareRack"), [`ExportJK2RackItems`](../../src/tools/q3converter/Q3Convert.cpp "ExportJK2RackItems"), [`jkxArsenalPickup::GiveToPlayer`](../../src/game/jkx/weapon/ArsenalPickup.cpp "jkxArsenalPickup::GiveToPlayer") | Split. Conversion lays out pickups. A player touch grants the weapon or ammo through the live inventory. A successful export alone cannot establish ammo amounts. |
| E10 | [`func_usable_use`](../../references/OpenJK/codeJK2/game/g_usable.cpp#L96), [`func_wait_return_solid`](../../references/OpenJK/codeJK2/game/g_usable.cpp#L32) | [`PrepareCampaignRunners`](../../src/tools/q3converter/Q3Convert.cpp "PrepareCampaignRunners"), [`idStaticEntity::Event_Activate`](../../src/game/Misc.cpp "idStaticEntity::Event_Activate") | Partial. The adapter distinguishes frame controls, fields and use brushes. use_cooldown_ms is a duration. Do not equate it with the occupied-volume retry when a removable solid reappears. The immediate Show path lacks that retry. See [the four-way review](#world-usable). |
| E11 | [LimbThink](../../references/OpenJK/codeJK2/game/g_combat.cpp#L1520), [G_BounceMissile](../../references/OpenJK/codeJK2/game/g_missile.cpp#L353) | [Detach](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::Detach@2") | [Four-way detached part review](#world-loose-object). Native rigid-body motion, with variant-specific lifecycle gaps. |

## Academy comparison

Outcast [`G_SpawnGEntityFromSpawnVars`](../../references/OpenJK/codeJK2/game/g_spawn.cpp#L915) and Academy [`G_SpawnGEntityFromSpawnVars`](../../references/OpenJK/code/game/g_spawn.cpp#L1086). Native dispatch. Translate authored keys into Q4 spawn arguments. Preserve the source game when resolving entity definitions. Source review only.

### Title snapshot at spawn

Deployed portable sentries, separately spawned saber hilts, Force crystals, severed pieces and tripmine beams copy their creator's effective title into their spawn dictionary. Native entity persistence owns the snapshot. The map still owns world effects such as generator fuel. Source checked and built. Save/reload of every detached object remains unverified.

### Yavin dependency audit · 2026-12-12

Academy fire_wall runners 286/333 and 570/618 share effect assets. The two interactive trees on the second map require separate breakable, moving and clip entities. The first map lacks a tree1_runner receiver. [Source evidence](jkx-sp-sourcemap.md#academy-mission-dependencies). Runtime pending.

### Academy interactive trees and effects

Yavin1b pairs 328/329 and 325/326 retain distinct script runners and damage brushes. Native movers carry the falls. Usables, clips and the damage volume retain separate activation. `jkxQ3Convert --title jk3 campaign-assets <base> environment` adapts fire wall, mist and splash to BSE. Billboard orientation and curve interpolation remain approximations. The scene passed compilation. Saber activation, traversal, visual fidelity and persistence require gameplay checks.

`STARTOFF | BLOCKCHECK` collision-only usable brushes opt into native AAS generation. `jkxToggleFloor` reserves the hidden volume with an AAS obstacle and releases it on show. Its restore rebuilds the transient obstacle from saved visibility. Check with `tools/tests/jkx_yavin_companion.py --trees runner` using the staged Academy cast.

Yavin1 entity 13 is a suspended no-glow player saber. ReadAcademyScenery keeps its authored origin and angles and WriteMap emits a noninteractive cinematic prop for the current fixed Jaden loadout. Interactive pickup variants remain separate.

Academy planar batches may contain different UVs at coincident vertices. TexturedBrushSide retains the whole-batch fit where valid, otherwise uses positive overlap of the facing triangles clipped to the original hull. Yavin1 brushes 5055 and 5070 now give distinct UVs at the shared edge of face 238. jkx_yavin_scenery.py checks both and the compiled material families.

Academy suspended hilt (2026-12-12). Yavin1 #13 is a weapon_saber with saberType player and flags 65. code/game/g_main.cpp selects g_saber single_1 by default. FinishSpawningItem in code/game/g_items.cpp resolves its GLM and adds one unit of height before the suspended branch. The converter applies that rule to the cinematic display and validates the staged mesh against single_1.sab. This covers the default hilt only.

Transport close-up (2026-12-12). At 22,912 ms native testMission reported entity 13 visible at (3860, -11, -48), seat 82 at (3896, 0, -64) and Jaden at (3871, -37, -71.75) with BOTH_CIN_10 on both channels. The hilt is still largely obscured by the forearm and chair. The placement check alone cannot establish screen visibility. No shot-specific offset was applied.

Transport platform (2026-12-12). Brush 5318 tops at -64 above the -72 deck. The seated actors' authored -48 source origins imply -72 feet. Native floor clearance restores their seat height without changing the brush, hilt or camera.

Academy SP_func_door (2026-12-12). The converter emits autonomous unflagged doors as editable idDoor brush models, including fast_door sounds. The game keeps them active under the camera. The two Yavin1 hatches each have nine source brushes, speed 400, lip 8, wait 2 and distinct door2_danger and door1_danger surfaces. Scripted and locked variants including Yavin1b #57 remain separate.

### Native refresh ownership · 2026-12-13

Kejim's `fixture-refresh` and `surface-refresh` accept a trailing `--light-stem <published-name>` with `--namespace`. The output stem selects temporary files. The light stem selects material names and image references. The installer and development scripts only transfer the resulting files. The selected Force puff image is exported through `jk2-force-puff`.

On the staged Kejim Post map, 988 surface lights produced 1,976 byte-identical ramp images and an identical material. Twelve fixture sources produced 20 projectors with 40 byte-identical ramps. The fixture declaration matched after normalizing CRLF. Neither output map referenced its temporary light path. The Force image also matched byte-for-byte. These were converter comparisons. No installed map or baked grid was replaced.

## Four-way source candidates

Generate the [local source and ownership tables](jkx-sourcemap.md#reproduction) for this subsystem. Name matches require semantic review.

### Yavin second tree passage

The [2026-12-15 checkpoint run](jkx-mission-source-inventory.md#yavin-checkpoints-2026-12-15) verified the companion route after saber damage removed the blocking brush. Moving the visible tree alone leaves the damage brush in place. The collision fixture verifies both stop brushes after arrival.

### Academy campaign paths

[Named activation](../../src/game/jkx/common/script/AffectEvents.inl "idEntity::ActivateNamedTargets") keeps the activator in a generation-checked handle and resolves each receiver again after signaling. [Binary mover use](../../src/game/Mover.cpp "idMover_Binary::Use_BinaryMover") governs reversal and the wait at the upper stop. These are separate from conversion of authored door flags. The Yavin toggle door provides a concrete use case without qualifying every door configuration.

### Academy multiplayer lifts

Both SP g_mover.cpp and MP g_mover.c implement binary travel and reversal. The Academy MP Use_BinaryMover schedules Use_BinaryMover_Go, including the additional opening offset and target2 callbacks at the upper stop. [Use_BinaryMover](../../src/game/Mover.cpp "idMover_Binary::Use_BinaryMover") independently handles reversal and upper wait through Q4 movement states. Its openWait delays the initial trip. Repeated activations during a delay, the 50 ms movement offset and callback equivalence remain unresolved.

CTF1 on 08601acf2 spawned four of eight doors, neither platform and 18 triggers that only retained campaign aliases. No enemy was acquired over 145 seconds. WPFLAG_WAITFORFUNC held all four bots at or near lifts. The Academy arena importer now binds trigger targets to actual mover names, resolves START_OPEN and CRUSHER and sends SP_func_plat height, linear travel, one-second wait and milliseconds of delay to native idPlat. Door delays use seconds. The initial port used local bounds for travel, excluding collision padding. The arena validator compares the native entity inventory against the emitted mover flags and links. On 223fe50fb, two clients on the one-bounce CTF1 export (7,215 valid probes) exercised trigger 110. Slot 1 rose from z 64.25, reached 352.69 and settled at 256.25 on door 205. The rider passed above the upper stop before landing. Other lifts and retail launch equivalence remain unverified.

Academy MP CMod_LoadSubmodels expands each brush by one unit per side. SV_SetBrushModel copies CM_ModelBounds to the entity before SP_func_door subtracts the lip. [Spawn](../../src/game/Mover.cpp "idDoor::Spawn") now retains Q4's matching expansion in MP. The campaign local-bounds rule remains independent. On 27cd66d3c, door 204 stopped at z 72 and the rider's feet at 72.25 missed trigger 111 ending at 72. With native travel the feet reach 70.25. A separate four-client CTF1 trial at 100 ms recorded door 205 carrying the rider from 64.25 through a peak of 358.61 to rest at 258.25. Capture, drop, return and the 3,008 ms fall deadline passed in that run. Rider overshoot remains unqualified against retail.

### Arena fall volumes

Both single-player hurt_touch implementations use the FALLING spawnflag. Both multiplayer games instead recognize damage −1 and mark fallingToDeath per client. In Academy, ClientThink_real waits until strictly more than FALL_FADE_TIME (3000 ms) has elapsed. CTF1 has five such triggers (198–202), all absent in the first conversion. The arena validator requires all five native volumes. [StartFallingToDeath](../../src/game/jkx/mp/Hazard.inl "jkxMultiplayerPlayer::StartFallingToDeath") schedules one authoritative event per living player. [SpawnToPoint](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::SpawnToPoint") cancels it across lives. No campaign save data or client prediction fields change. Before [W7](#w7-contact-hazards), damage was self-attributed. The retail recent-pusher credit, ragdoll and falling voice, and spectator presentation remain open. Outcast MP has no corresponding conversion yet.

The refreshed CTF1 export verified ten named movers, 18 trigger connections, five fall volumes and 44 team starts. Dmap retained 9,734 reachable areas. [Cmd_Teleport_f](../../src/game/gamesys/SysCmds.cpp "Cmd_Teleport_f") resolves world-space brush triggers without an origin to their bounds center for server cheat placement. The CTF1 prediction fixture checks native lift travel at trigger 110 and one lethal deadline 3,001–3,016 ms after entering trigger 198. On 223fe50fb the two-client run at 100 ms recorded exactly one start at 57,536 ms and finish at 60,544 ms in slot 1 life 5. The lethal result arrived 3,008 ms after entry.

The CTF fixture derives its expected stops from the authored door 205 brushes spanning −136 to 64 and lip 8. The player must reach the lower stop at 64 then the upper at 256 above the footprint of trigger 110. Retail waypoint heights refer to a different player origin.

## Siege brush interaction

Both single-player g_breakable.cpp implementations and Academy MP g_mover.c share the funcBBrushUse split. Flag 64 fires targets without breaking, otherwise use enters the death sequence even on activation-only brushes. Outcast MP SP_func_breakable initializes a mover with default health 1. Academy MP instead defaults to 10 unless INVINCIBLE, and its G_Damage applies Siege team and damage type restrictions.

[SiegeBrush](../../src/game/jkx/mp/SiegeBrush.cpp) keeps the Academy MP policy local to converted Siege brushes. Q4 owns collision, damage callbacks, event posting and snapshot transport. JKX selects the supported damage definitions, checks the attacking player against teamnodmg, debounces pain in milliseconds and converts authored death delays from seconds. It clears contents before target activation. The brush snapshot carries health and hidden state. Network peer restoration, non-player damage attribution, class heavy melee, chunk effects and health display are unqualified. See [Korriban](jkx-modes-source-inventory.md#siege-target-execution) for the live checks.

### Korriban collision evidence

In codemp game/g_mover.c, SP_func_breakable installs the brush and funcBBrushDie can defer funcBBrushDieGo. [SetBroken](../../src/game/jkx/mp/SiegeBrush.cpp "jkxSiegeBrush::SetBroken") disables clipping and hides the model before firing targets. The [gate test](jkx-modes-source-inventory.md#korriban-gate-and-valley-door) recorded the authoritative transition with diagnostic damage. Clip removal follows from source review. No separate remote traversal measurement was made.

## Outcast multiplayer reconciliation

G_SpawnGEntityFromSpawnVars passes a classname to G_CallSpawn. The [native factory](../../src/game/Game_local.cpp "idGameLocal::SpawnEntityDef@1") uses the converted definition and spawnclass. As in G_UseTargets, [ActivateTargets](../../src/game/Entity.cpp "idEntity::ActivateTargets") passes the original activator to live targets. These are native operations for both titles.

The Academy scenery import and StartFallingToDeath guard are title specific. Their existence does not establish Outcast arena conversion of doors, breakables, scripted relays or lethal countdowns. The JK2MP hurt_touch branch for damage -1 gained its own route in [W7](#w7-contact-hazards).

## Outcast single-player reconciliation

For supported Outcast brush imports Q3Map emits the breakable class, health and brush collision. [BecomeBroken](../../src/game/Misc.cpp "idDamagable::BecomeBroken") latches destruction, disables clipping and then fires targets. The usable brush show path does not establish the spawnflag 16 occupied-volume retry from func_wait_return_solid. That outcome stays open.

Post fuel runners reach rvEffect::Spawn and the pulse event. Orientation and sound across the full fx_runner family remain partial. Ceiling turret Think exits before tracking or firing after death. E04 charges once even when blaster, power cells and bolts all receive ammunition. Post officers drop post_goodie_key into native inventory for the supply door. INV_GoodieKeyGive increments a count, so multiple-key behavior remains partial. These are source findings without a fresh map run.

### Academy scenery ownership · 2026-12-16

The [Academy importer](../../src/tools/q3converter/Q3Convert.cpp) retains unflagged, healthless, untargeted MD3 placements from `misc_model_breakable` when their keys describe only a static pose. See [misc_model_breakable_init](../../references/OpenJK/code/game/g_breakable.cpp#L747). On Yavin1b this restores 22 grass and two fern placements. Shader-generated grass and hanging vines now use the [native sprite export](../../src/tools/q3converter/Q3Vegetation.inl) and the [shared wind renderer](../../src/renderer/Model_wind.inl). See the [rendering evidence](q3-converter-retained-lights.md#vertical-surface-sprites-and-local-wind--2026-12-17).

The retail comparison is [Academy vertical sprites](../../references/OpenJK/code/rd-vanilla/tr_surfacesprites.cpp#L563). Local actor, vehicle, saber, blast and Force impulses are JKX presentation enhancements shared by the two SP campaigns. They grant no additional retail gameplay coverage. The MP variants retain their existing movement, weapon and networking decisions.

For Academy world triangle soups, a complete model fit owns the visible triangles. [Brush export](../../src/tools/q3converter/Q3Map.cpp) keeps the associated hulls as collision. Yavin1b's seven desert rock surfaces previously also textured 596 brush sides. The rebuilt map has zero such sides and retains 11,672 source brush records. Fully unmatched `models/` draws are exported from their actual BSP vertices with per-surface diagnostics. The 31 Yavin1b recoveries include surface 41, the river trunk. A partially covered draw is reported and never overlaid with another complete mesh.

The native environment importer emits authored particle counts per runner pulse and translates fixed-lifetime wave alpha to a Q4 table. Check the installed geometry and mist curve with `python tools/tests/jkx_yavin_scenery.py --followup`. The table check does not measure rendered opacity or establish timing parity for all EFX flags.

### World shield-station

**JK2SP** EV_Activate checks the living local user and StationReady uses a strict deadline. The stop event is renewed even between transfers. Both SP releases pay at most four units of the deficit to 100. JKX additionally respects maxarmor. It reproduces the 100 ms pulse, 1000 ms terminal cooldown and 500 ms loop timeout. Raven also sets infinite battlesuit while armor remains.

**JK3SP** Academy assigns shield_power_converter_use to the floor unit. JKX removes the station before use outside JK2SP. Academy has the same player-only packet and sound policy. The missing route prevents both transfer and feedback.

**JK2MP** Raven validates a client and bounds the transfer by maximum health. The JKX spawn guard rejects multiplayer, so there is no server refill or recharge cycle. Outcast MP pays up to two units and uses a 50 ms sound deadline. The SP cap cannot stand in for it.

**JK3MP** Raven checks Siege class eligibility before the packet. The JKX spawn guard rejects multiplayer, so there is no server refill or recharge cycle. A class with zero armor is refused. Other Siege users receive their class limit, with maximum health outside that route. Unlimited supply can skip the debit. OpenJK reads level.gametype.

**world.shield-station.sp.1** — The extracted entity in 1544a5855 retains the Outcast gate through 6521766f1. Compare 99 armor with a full reserve at the exact deadline and one millisecond later. Check a Siege class with no armor separately.

### World ammo-station

**JK2SP** Use polls the clock and remaining charge before updating native blaster ammo and the two campaign pools. For finite stations the three SP pools share one four-unit packet and clamp separately. A full pool costs no extra. JKX rejects negative initial counts.

**JK3SP** Raven calls ammo_power_converter_use for a player. JKX admits Outcast stations only. The same SP refill is absent in Academy even when a pool has space.

**JK2MP** Raven adds one packet to blaster, power cell and metal bolts before comparing excess. The JKX spawn guard rejects multiplayer, so there is no server refill or recharge cycle. The MP packet limit is two. A shared SP refill would alter reserve consumption.

**JK3MP** Raven traverses AMMO_BLASTER through AMMO_MAX exclusive. The JKX spawn guard rejects multiplayer, so there is no server refill or recharge cycle. Each pool gets ten percent of its maximum, at least one, clamped to capacity. The finite debit uses the last loop amount. OpenJK removes an unused overcharge assignment.

**world.ammo-station.sp.1** — Compare a reserve of three with only one missing bolt. The entire packet is spent. Repeat with all pools full and verify that the stop timeout remains independent of the refill clock.

### World security-key

**JK2SP** Panel activation finds inv_name across the native item list. A failed search leaves the panel usable. Success disables it and removes the item before target activation. This covers a named Kejim key. Raven scans five potentially sparse message slots. The JKX inventory has no equivalent five-slot admission rule.

**JK3SP** The Academy mover also checks and takes a named key. The panel branch introduced for Kejim Base in 80f3f1475 remains gated to GAME_JK2. No Academy panel consumes the requested type or drives the keyed target through this route.

**world.security-key.sp.1–2** — OpenJK makes the bound explicit and checks the first character of each message instead of the address of an inline array. Remove the middle key and try the last, including a different case. An empty slot must never end the search.

### World goodie-key

**JK2SP, JK3SP** Raven pickup and NPC transfer increment an integer. Q4 appends one inventory dictionary per grant. A closed JKX supply door looks up a name and consumes one item. The activation gate now accepts either campaign. Only the Kejim definition was traced through conversion. Stacking across two doors and Academy key production remain unresolved.

**world.goodie-key.sp.1** — dc505dc90 resolves the campaign gate independently of the Q4 grant. Compare two grants followed by two distinct doors. A failed use starts a five-second retry deadline.

### World battery

**JK2SP, JK3SP** Raven delays ordinary spawn until movers exist or waits for targeted use. Pickup_Battery passes the count override or item quantity to Add_Batteries. Native trigger creation and GiveToPlayer split these duties. Both campaigns reject a full battery and discard overflow above 2500 on pickup. The HUD deadline advances three seconds. The 15-unit fallback hull is restricted to named cargo and rack classes. Generic delayed item placement and Academy map coverage remain incomplete.

**world.battery.sp.1–2** — 40fc5c74e introduced the supply transfer. dc505dc90 preserved both campaigns behind CampaignTitle. OpenJK's Academy default count of one for saber pickups does not change batteries. Compare a 1000-unit pickup at 2499 and at 2500, including whether the item survives.

### World racks

**JK2SP** The converter prepares supported Kejim flags and emits independent items instead of scheduling spawn_rack_goods. Three blaster slots and reduced ammo racks with optional health are supported. Energy gives 25 or 35 on hard and the medpac gives 20. Mixed gun types, random offsets and the full set of ammunition flags are absent.

**JK3SP** Academy registers rack contents and delays ammo placement by 100 ms. ReadAcademyScenery has no matching rack dispatch. The available Kejim writer does not populate Academy shelves. Both releases fill empty gun slots from the first selected weapon. OpenJK changes the placement random helper.

**world.racks.sp.1** — 976eb771c added both preparation and emission. Compare a default gun rack with a mixed repeater and rocket rack, then compare energy quantities across difficulty levels. Raven grants ten more blaster rounds on hard while other ammo can scale down.

### World effects

**JK2SP** Converted Kejim emitters schedule EV_Activate and repeat through Event_FuelPulse. The native scheduler represents selected pulses. It rejects arbitrary timing pairs. The next pulse is queued before damage so removal can cancel it.

**JK3SP** ReadAcademyEffect admits fire_wall, waterfall_mist and waterfall_splash. rvEffect schedules the initial activation after 600 ms. Default SP linking waits 400 ms for targets and another 200 ms to fire. Authored targets, delay, random, splash overrides, soundset and vector angles are outside this importer.

**JK2MP** Outcast MP schedules fx_runner_link after 300 ms. The campaign pulse path rejects multiplayer. No arena runner bridge supplies the 400 ms default repeat interval or synchronized activation.

**JK3MP** Academy MP links after 400 ms and transmits delay and randomness as entity state. The campaign runner is gated off. The default 200 ms repeat and remote playback are missing. OpenJK changes the trap interface while retaining the timing.

**world.effects.sp.1–2** — 5717e727b added Academy admission and delayed activation to the existing Q4 effect owner. Compare an enabled runner with one disabled by a damage target before the next pulse. Validate target resolution separately from material availability.

### World trail

**JK2SP** Activation resolves the authored aim and starts an independent event clock. Each 50 ms sample traces from the previous point before applying radius damage and leaving an effect. The Kejim profile uses 350 units/s, 128 damage and radius, sixteen simultaneous pulses and bounded catch-up. A hit stops this pulse. Raven also supports gravity and optional splash and impact effects except on sky.

**JK3SP** Academy schedules a traveling effect rather than an ordinary impact missile. HallTrail rejects this title. No Academy sample damage or terminal handling follows activation. The SP trajectory and sky exceptions are shared.

**world.trail.sp.1–2** — 1544a5855 extracted the pulse owner. Compare a clear segment, then a collision before the next sample. Damage must not leak through the wall. Compare a gravity-enabled source separately.

### World beam

**JK2SP** Use toggles the clock and retains the activator for damage. Think resolves a fixed or moving endpoint, traces and schedules the next shot independently of visibility. Ordinary enable waits 50 ms. Visual-only and electrical variants use other masks. The generic one-shot path in Raven fires before assigning the new activator. That ordering and selectable no-knockback are not represented by this toggle.

**JK3SP** The Academy use and fire pair retains the same one-shot ordering. Event_Toggle requires Outcast. No Academy trigger route was found. A manually enabled thinker alone does not establish support. OpenJK removes an unused ignore variable while retaining the trace pass entity.

**world.beam.sp.1–2** — The extracted fixed beam in 1544a5855 also serves other emitters. Compare the first hit after toggling with a one-shot triggered by a second actor. Check attribution and impulse independently.

### World emplacement

**JK2SP** Event_Mount enters the native driver controller. AddDriver binds the seat and requests BOTH_GUNSIT1. SetInput applies chair yaw separately from swivel pitch. Successful ExitVehicle clears the pose. Raven checks use or backward movement after a strict half-second guard and reserves an exit position. Q4 seat release and placement do not prove either timing or placeholder behavior.

**JK3SP** Academy moves use, run and exit to g_emplaced.cpp. The stationary JKX definition rejects Academy at spawn. Riders cannot use the gun in Raven. Facing may be required. The E-Web exit without a placeholder pushes the player away. OpenJK adjusts hint placement and removes optional haptics.

**JK2MP** Outcast MP checks emplacedTime, weaponTime, standing position and two facing tests before assigning a gun. JKX rejects MP at spawn. There is no corresponding occupied-gun handoff within 64 units or Jedi Master prohibition.

**JK3MP** Academy MP checks forceHandExtend, standing position, range and alignment. JKX lacks the arena gun route. OpenJK enables the release’s commented Jedi Master prohibition. Testing an idle player at 64 units would still require an MP owner.

**world.emplacement.sp.1–3** — 7c0f2a830 shared the seat eligibility guard. It did not extend stationary gun dispatch to mobile Academy mounts. Compare a second use at 500 and 501 ms, then obstruct the original boarding position before exit.

### World ceiling-turret

**JK2SP** FindEnemies retains the earlier clear candidate at equal distance. Think fires from the current muzzle before updating yaw and pitch. Losing sight starts a grace interval. The hanging turret has its own acquisition and shot deadlines. The retained target can still be fired on before the loss deadline. Check equal-distance actors and temporary cover.

**JK3SP** Academy retains ordinary acquisition but explicitly declines autonomous search for SPF_TURRETG2_TURBO. JKX requires an Outcast turret. There is no Academy barrel or alternate heavy bolt path. A common nearest-enemy policy alone would enable unintended turbo tracking.

**JK3MP** Academy MP searches from the linked top and filters team and spectators. No JKX MP map turret is admitted. Raven permits a visible AT-ST to displace a closer non-walker. OpenJK also skips temporary spectators. A portable sentry is a separate actor.

**world.ceiling-turret.sp.1–3** — 5b239f0d8 changed acquisition and barrel fire. 7e4bfa8b4 aligned names. Compare wind-up and firing through a target switch, then check a disabled turbo gun and a temporarily spectating target separately.

### World turret-death

**JK2SP** Killed stops tracking, applies splash and installs a wreck before activating its group if a damaged model exists. The scoped turret stops firing. Raven additionally calls ObjectDie without a replacement model. Compare a lethal hit during tracking with and without a wreck.

**JK3SP** Academy turret_die also clears the crosshair weapon marker and branches on turbo effects. No Academy map turret reaches this JKX owner. Damage model switching, turbo splash and target dispatch remain absent.

**JK2MP** The g_items.c callback belongs to the portable sentry. Killed and expiry converge on server RemoveMP and owner SentryRemoved. JKX clears the matching deployment before splash. Raven uses boltpoint3, activates targets first and clears the deployment after splash. Loss of the owner during ThinkMP removes silently.

**JK3MP** The portable sentry follows the same JKX route. The separate g_turret.c auto_turret_die has no mapping. Raven uses genericValue3 for the deployer. Its map turret instead disables the base and updates both wrecks. JKX handles portable retirement only and does not forward the authored death target.

**world.turret-death.sp.1 / world.turret-death.mp.1** — The map gun change 5b239f0d8 and deployable changes 8222b613e and 87ca3c616 have independent lineages. Test death and expiry against the same deployed identity, including owner removal immediately before lethal damage. In Raven an invalid owner prevents the 30 damage, 256 radius burst. JKX's explicit exploding removal still requests damage if the owner vanished before its next think. Test Academy base and top destruction separately.

### World activate

**JK2SP** G_UseTargets passes ent->target to G_UseTargets2. ActivateNamedTargets scans source_targetname and delivers SIG_TRIGGER before EV_Activate. Both stop when a callback deletes the owner. JKX also rechecks the receiver and initiator. Outcast does not exclude matching self from dispatch.

**JK3SP** G_UseTargets2 handles the literal self before scanning ordinary names. JKX resolves by source_targetname and rechecks the receiver after SIG_TRIGGER. Ordinary callbacks preserve the live initiator. No reserved self resolution appears in this helper. OpenJK changes the comparison API without removing the shortcut.

**JK2MP** Outcast MP handles shader remaps before enumerating targets directly. Native ActivateTargets walks resolved pointers and sends the activator through Q4 events. Q4 also triggers GUIs. Its loop lacks the Raven source lifetime check and explicit self exclusion. The shader configstring is outside the native activator contract.

**JK3MP** Academy MP uses GlobalUse and skips self. Native events coexist with the name-based SiegeTarget and SiegeBrush callbacks. The Siege path retains the live initiator across calls and exits on owner removal. It does not generally reject self or reproduce the shader remap. A firing guard on SiegeTarget only prevents reentry on that target.

**world.activate.sp.1 / world.activate.mp.1–2** — c54fdfc3e supplies the native target list. 63af3d598 moved the separate named dispatcher under campaign scripting. Siege calls it despite the directory name. Compare two matching receivers where the first deletes the source, then a scripted self alias and an MP self-reference. Check the original activator after the signal.

### World spawn

**JK2SP, JK3SP** Both campaigns parse fields, filter notsingle and difficulty, establish origin and call G_CallSpawn before initializing eligible ICARUS recipients. NPC_ spawners skip the immediate spawn behavior. For converted inputs Q4 resolves the definition and spawnclass or script route independently of the BSP ordinal. The loader owns class creation only. Script setup remains a separate responsibility.

**JK2MP** Outcast MP filters notsingle, notteam or notfree and notta before classname dispatch. Prepared Q4 dictionaries may omit the defaults merge. A native class is chosen by definition or explicit spawnclass. Filtering arena eligibility belongs to import and match initialization.

**JK3MP** Academy adds gametype selection and valid-entity script setup after successful spawn. OpenJK adjusts area portals on exclusions and removes the notta filter. The shared native class decision holds for converted Academy MP definitions too. It does not establish support for arbitrary ICARUS spawn behaviors.

**world.spawn.sp.1 / world.spawn.mp.1** — The Q4 loader predates JKX. a54056865 optimized the prepared-dictionary path. Compare equal class names with different source ordinals, then unknown definitions with and without merged defaults.

### World arena-fall

**JK2MP** Damage -1 records fallingToDeath. ClientThink_real calls player_die, respawns and clears the timestamp after the strict three-second interval. JKX rejects Outcast MP in the event path. A native hurt volume alone cannot produce this delay. Compare two players entering in one frame and repeated touches by one client.

**JK3MP** Trigger touch starts one server event per living nonspectator. Event_FallingToDeath dispatches damage after 3001 ms and SpawnToPoint cancels stale events. This preserves the strict deadline without a shared volume cooldown. Raven additionally credits a valid recent pusher, ragdolls the falling player and shuts down the jetpack. The original JKX implementation credited self. See [W7](#w7-contact-hazards) for pusher attribution.

**world.arena-fall.mp.1–2** — d9b61956d installed the server timer and trigger branch together. Compare a push into a pit with an unassisted fall. Check attribution, simultaneous falls, repeated touches and a respawn before expiry. OpenJK's ClientRespawn rename on dead touch does not change the living-player deadline.

### World tree-passage

**JK3SP** FormatBrushSet emits a direct nonsolid request or a script-owned waitFrame loop around TrySolid. A blocked request waits while its owner exists. Visible nonsolid entities retain corpse contents and invisible ones clear contents. NPC clip masks respect the authored nonsolid flag. The retry uses native overlapping bodies rather than a detached Raven solidifier. Cancellation therefore also ends retries.

**world.tree-passage.sp.1** — 0805bbc5c added translated tree requests. 21ce2ef0c corrected the body mask for moving NPCs. Compare occupied then cleared crossings and cancellation with a deleted owner. This maps the Yavin passage only. Other campaigns also use solidity changes.

### World binary-mover

**JK2SP, JK3SP** Both campaigns gate inactive, locked and keyed use before scheduling Use_BinaryMover_Go. Native doors preserve master routing, reverse in transit and rearm the upper return. Raven starts travel 50 ms late to account for input before the clock advances. Toggle uses one frame instead of wait at the upper stop and fires target2. Q4 uses openWait on initial open, zero return delay on toggle and holds wait -1.

**JK2MP** Outcast MP handles motion inline. A client caller extends the upper wait. Native Use_BinaryMover reschedules without that caller test. Q4 supports the movement states, but the JK2 arena path lacks the Academy sliding-door importer. Compare a nonclient trigger at the upper stop.

**JK3MP** Academy MP gates activation before a delayed Go and shares the toggle and target2 decision with SP. Selected door variants reach native idDoor. The paired starts and crusher options are restricted at conversion. Padded travel matches the intended arena route. Q4 does not reapply the retail delay to each reversal.

**world.binary-mover.sp.1–3 / world.binary-mover.mp.1–3** — The reversal routine dates to c54fdfc3e. 85d03a93a and 1e8a6db10 changed Academy admission and travel bounds, not the upper wait rule. Interrupt movement in both directions, then compare ordinary, toggle and permanent-open stops after a second use. The OpenJK Go changes retain the timing branches.

### World breakable-brush

**JK2SP** Kejim definitions enter idDamagable. Killed hands off to BecomeBroken once. The brush loses collision before named targets and optional splash. Raven disables damage before scheduling a delayed break. JKX breaks immediately in this path. Stuck missiles, chunk generation and general delays are outside the converted subset.

**JK3SP** ReadAcademyScenery admits the supported saber-only tree profile. Damage uses the common campaign break path. Health and zero-contents transitions exist for these trees. Raven can delay destruction and crush attached explosives before unlinking. An imported tree is insufficient evidence for other flag sets.

**JK2MP** Outcast MP binds BreakableBrushDie and BreakableBrushUse. Neither the campaign damage gate nor SiegeBrush admits this case. Raven targets the attacker, emits debris, applies optional splash with a default radius of 128 and frees the brush. No equivalent JK2 arena conversion was found.

**JK3MP** Korriban import assigns health and restrictions. Die disables damage before an optional delayed Event_DieGo. SetBroken clears collision and hides before the attacker activates targets. The native delay and hidden flag cover the gate opening. The retail stuck-missile crush, chunk count and portal effects exceed this route. OpenJK changes the chunk RNG API.

**world.breakable-brush.sp.1–4 / world.breakable-brush.mp.1–3** — 6f826a9f5 and 78d7d5683 expanded the campaign path. d18648548 introduced the distinct Siege owner. Apply two lethal hits within a delay, attach a sticky projectile and inspect collision from the target callback. The reentrant second hit must not restart the delay.

### World usable

**JK2SP** A player-use brush sets use_ready_at before firing. Without cooldown a hidden brush calls Show directly. Raven ALWAYS_ON temporarily disables the use callback. Flag 16 separately retries solidification each frame. Immediate Show can restore collision around an occupant.

**JK3SP** The common SP receiver accepts use_cooldown_ms but Academy scenery records scripted movers and visibility flags without generating the Kejim player-use cooldown here. The translated SET_SOLID loop is separate from func_wait_return_solid. It cannot establish an occupied retry or authored cooldown for an ordinary usable.

**JK2MP** Outcast MP disables use for ALWAYS_ON or toggles and retries through think. The shader animation block is commented out. No JKX MP player-use path implements the cooldown or flag 16 retries.

**JK3MP** Academy MP calls BSET_USE and handles shader frames before ALWAYS_ON or solid toggling. The campaign event rejects MP. No equivalent MP retry was found. Academy also dispatches target2 after successful restoration.

**world.usable.sp.1–2** — 7957bbef1 added confirmation-panel timing. 8b363ae0e added actor clip toggling. Neither change schedules clearance checks. Move a hidden flag-16 brush, block its new position, activate and clear it. SP must retain the current origin and wait for clearance before target2. Both MP implementations instead restore the authored origin.

### World loose-object

**JK2SP** LimbThink evaluates pose and traces past the owner each frame, then calls G_BounceMissile on contact. JKX captures before damage and detaches after a qualifying cut. Q4 owns orientation and settling. JKX schedules removal 5–15 seconds after rest. Raven also alerts nearby actors and waits for angular settling.

**JK3SP** Academy uses the same SP missile bounce and adds a held-by-Rancor exit. JKX installs a native rigid body at detachment. The SP removal window normally agrees. The longer vehicle-owner minimum and immediate Rancor cleanup have no corresponding limb decision here.

**JK2MP** Outcast LimbThink runs G_RunMissile then G_RunObject under gravity. Eligible impacts can enter G_BounceObject. JKX uses the same native body after a qualifying server cut. Raven caps stationary residual lifetime at five seconds and observes the original expiry. Native rest starts a fresh delay. Network appearance remains unqualified.

**JK3MP** Academy LimbThink calls G_RunExPhys at 50 ms intervals independent of server rate. JKX hands contact and rest to native physics. Raven varies mass and bounce for head and waist and checks an absolute expiry. A fixed half bounce and rest-based removal cannot establish that policy. OpenJK retains the cadence while changing trace interfaces.

**E11, world.loose-object.sp.1–2 / world.loose-object.mp.1–2** — The old G_RunObject and G_BounceObject candidates belong in the Outcast MP limb path only. Both SP callers use G_BounceMissile. Academy MP uses extended physics. The old Capture anchor snapshots pose rather than installing motion. 2818fa897 introduced the body, 68d39361e tuned launch and 8e93dbbfd moved the class. Compare a hand and waist on a slope, record first rest and removal times and repeat with a held owner. Do not extrapolate to general thrown objects.

## World utility discovery

Across Outcast MP at `85f5846` and the OpenJK trees at `260c59c2`, `G_CallSpawn` checks items before the ordinary spawn table. Academy SP schedules shutdown on an unknown class. Academy MP additionally checks healing sound dependencies. Native conversion translates the class and keys before Q4 dispatch. String lookup separates presence from defaults. Outcast SP uses case-sensitive comparison. Integer and float helpers preserve the presence result, and the SP effect runner accepts scalar yaw. Check empty strings and escaped characters independently, particularly Academy MP preserving characters after a non-newline backslash. For supported campaign classes Q3Map emits skill exclusions and [InhibitEntitySpawn](../../src/game/Game_local.cpp "idGameLocal::InhibitEntitySpawn") checks them. Raven's asset-build bypass and per-class coverage remain separate.

Resolverator traced [RegisterEntity](../../src/game/Game_local.cpp "idGameLocal::RegisterEntity") to Spawn, [SetOrigin](../../src/game/Entity.cpp "idEntity::SetOrigin") and [SetAngles](../../src/game/Entity.cpp "idEntity::SetAngles") to movement and script users, and [GetMovedir](../../src/game/Mover.cpp "idMover_Binary::GetMovedir") to mover spawn. These operations already existed at `9453fe45b`. Native credit covers slot identity, physical transforms and the yaw or vertical sentinel path. Check trajectory resets and pitch separately. Academy SP also invalidates NPC routing on relocation. Test moving a routed actor and inspecting its next goal. Field-based `G_Find` permits broader matching than Q4 definition lookup alone.

The SP client spawn paths invoke `G_KillBox` before linking. [SpawnToPoint](../../src/game/Player.cpp "idPlayer::SpawnToPoint") gates that call to multiplayer. Track occupied campaign placement separately from start selection. The inherited [KillBox](../../src/game/Game_local.cpp "idGameLocal::KillBox") checks actual clip overlap and damage eligibility. Academy MP explicitly skips its owner. Compare an occupied start and an owner overlap before crediting matching filters. MP skeletal cleanup batches released IDs while Academy limits each message to 64. Native slot generation alone cannot establish cleanup of attachments.

Both SP trigger paths check delayed execution and inactive state. Academy also handles flag 32. Outcast MP tests use and team flags. Academy MP adds Siege round, team, class and carried-item checks. Compare multi-class conditions with a single name because the class helper splits its first argument and the call supplies the active class first. [Event_Touch](../../src/game/Trigger.cpp "idTrigger_Multi::Event_Touch") supplies native trigger gates and JKX campaign routing. Point containment includes the bounds faces. Both MP muzzle paths check the entire shot box. The two SP box helpers and Outcast MP point helper have no active callers in the indexed game trees. View-directed use, shader remaps and fighter flybys remain proposals. The SP fighter banks with motion and fires blaster bolts. Breakable setup and chunk precaching belong to the separate damage-brush path.

SP sends player-zero events via player state while other entities use changing event bits. MP selects client external events or entity events. Transient carriers are freed after dispatch. SP strips effect and sound extensions before indexing. [StartSoundShader](../../src/game/Entity.cpp "idEntity::StartSoundShader") and [StopSound](../../src/game/Entity.cpp "idEntity::StopSound") already supplied positioned channel playback and replicated events at the SDK baseline. Resolverator confirmed calls from combat and client event paths. Tracked-channel replacement and mute cleanup remain distinct from channel playback. SP custom fallbacks, Academy's high-timescale gate and global dialogue across visibility boundaries require dedicated checks. Academy MP use actions also select an actor animation set and hold flags via BG_SetAnim. This review establishes source ownership only.

## Consolidated discovery scope

### Scope world-actor-animation-request

**Route animation requests to the actor channel arbiter** · `world.actor-animation-request` → `player.channel-holds`

The active G_SetAnim wrapper passes localAnimIndex clips, requested channels and flags directly to BG_SetAnim. No independent world-entity policy precedes the request.

- **JK2SP** · applies · NPC_SetAnim supplies channel requests through SP actor animation handling.
- **JK2MP** · applies · PM_ForceLegsAnim and PM_StartTorsoAnim cover movement-generated channel requests.
- **JK3SP** · applies · NPC_SetAnim checks live channel locks before requesting changes.
- **JK3MP** · applies · G_SetAnim routes the active actor library and request to BG_SetAnim. `game/g_utils.c:G_SetAnim`

Discovery evidence in [world utility discovery](jkx-world-source-inventory.md#world-utility-discovery).

### Scope world-door-unlock

**Clear locks and update linked door activation state** · `world.door-unlock`

Use_BinaryMover controls travel and reversal. Unlocking the linked set and changing future target activation precede the motion decision.

- **JK2SP** · applies · UnLockDoors clears linked locks and non-toggle target names. `game/g_mover.cpp:UnLockDoors`
- **JK2MP** · excluded · Named and shootable doors use target activation or health. Use_BinaryMover changes movement state without clearing a linked lock flag.
- **JK3SP** · applies · UnLockDoors updates linked door state on successful unlocking. `game/g_mover.cpp:UnLockDoors`
- **JK3MP** · applies · The MP door activation path calls UnLockDoors before ordinary travel. `game/g_mover.c:UnLockDoors`

Discovery evidence in [native mover and object discovery](jkx-player-source-inventory.md#native-mover-and-object-discovery).

### Scope world-dropped-item-motion

**Advance dropped pickups through bounce and no-drop removal** · `world.dropped-item-motion`

After launch the moving item can settle or disappear. Native DropItem initialization does not prove subsequent pickup-specific bounce or no-drop behavior.

- **JK2SP** · applies · G_RunItem switches to gravity and tests CONTENTS_NODROP before bounce. `game/g_items.cpp:G_RunItem`
- **JK2MP** · applies · G_RunItem handles moving pickups in the server item loop. `game/g_items.c:G_RunItem`
- **JK3SP** · applies · G_RunItem applies gravity and tests no-drop contents before G_BounceItem. `game/g_items.cpp:G_RunItem`
- **JK3MP** · applies · The server frame runs G_RunItem for moving pickups. `game/g_items.c:G_RunItem`

Discovery evidence in [native active motion discovery](jkx-player-source-inventory.md#native-active-motion-discovery).

### Scope world-fighter-flyby

**Bank a scripted fighter and evaluate flyby fire** · `world.fighter-flyby`

TieFighterThink belongs to authored scenery movement and player-targeted fire, independent of controllable fighter landing and steering.

- **JK2SP** · applies · The breakable spawn assigns thinkF_TieFighterThink and the frame loop processes flybys. `game/g_breakable.cpp:TieFighterThink`
- **JK2MP** · excluded · Path-corner trains and moving models lack the scripted TieFighterThink bank and opportunistic fire decision. Pilot commands are a separate operation.
- **JK3SP** · applies · The SP frame loop invokes TieFighterThink despite disabled breakable think assignment. `game/g_breakable.cpp:TieFighterThink`
- **JK3MP** · excluded · Path-corner trains and moving models lack the scripted TieFighterThink bank and opportunistic fire decision. Pilot commands are a separate operation.

Discovery evidence in [world utility discovery](jkx-world-source-inventory.md#world-utility-discovery).

### Scope world-goodie-unlock

**Consume a goodie key to unlock a mover** · `world.goodie-unlock`

world.goodie-key covers the grant. Checking and consuming a key to release a lock differs from granting one or activating a typed security panel.

- **JK2SP** · applies · Mover activation checks INV_GoodieKeyCheck before spending a key. `game/g_inventory.cpp:INV_GoodieKeyCheck`
- **JK2MP** · excluded · Outcast MP target and health activation lacks the campaign goodie key inventory.
- **JK3SP** · applies · The mover checks the goodie count and navigation also consults it for passage. `game/g_inventory.cpp:INV_GoodieKeyCheck`
- **JK3MP** · excluded · Academy MP UnLockDoors does not consume campaign goodie keys.

Discovery evidence in [equipment utility discovery](jkx-weapon-source-inventory.md#equipment-utility-discovery).

### Scope world-item-launch

**Launch dropped items relative to actor facing** · `world.item-launch`

Drop_Item chooses the initial impulse, separate from subsequent collision and removal in world.dropped-item-motion. Q4 DropItem accepts an explicit velocity or chooses a throw.

- **JK2SP** · applies · Drop_Item uses actor yaw and a vertical contribution before launching a pickup. `game/g_items.cpp:Drop_Item`
- **JK2MP** · applies · Drop_Item supplies an offset heading for server drops. `game/g_items.c:Drop_Item`
- **JK3SP** · applies · Drop_Item computes the initial trajectory before item gravity takes over. `game/g_items.cpp:Drop_Item`
- **JK3MP** · applies · Drop_Item selects initial velocity independently of MP item frame updates. `game/g_items.c:Drop_Item`

Discovery evidence in [native active motion discovery](jkx-player-source-inventory.md#native-active-motion-discovery).

### Scope world-npc-relocation

**Invalidate NPC route state on origin reassignment** · `world.npc-relocation`

Setting an origin does not necessarily invalidate the old path. Q4 StopMove clears movement state when requested. Check that the teleport invokes cancellation before assigning equivalent behavior.

- **JK2SP** · excluded · G_SetOrigin writes the new position. G_RunFrame ages cached waypoints by noWaypointTime and navigation goal changes invalidate their own markers independently of origin reassignment.
- **JK2MP** · excluded · The Outcast MP origin setter has no SP NPC route owner. Bot route resets remain separate.
- **JK3SP** · applies · G_SetOrigin clears NPC waypoint and route bookkeeping during relocation. `game/g_utils.cpp:G_SetOrigin`
- **JK3MP** · excluded · G_SetOrigin writes the new position. G_RunFrame ages cached waypoints by noWaypointTime and navigation goal changes invalidate their own markers independently of origin reassignment.

Discovery evidence in [world utility discovery](jkx-world-source-inventory.md#world-utility-discovery).

### Scope world-object-slope

**Align settled bodies and objects to the support plane** · `world.object-slope`

Pitch, roll and origin correction change the resting pose separately from movement integration or a standing player slope animation.

- **JK2SP** · applies · G_RunObject and the actor frame loop call pitch_roll_for_slope on support. `game/NPC.cpp:pitch_roll_for_slope`
- **JK2MP** · applies · G_RunObject passes the contact plane for settled entities. `game/g_object.c:pitch_roll_for_slope`
- **JK3SP** · applies · pitch_roll_for_slope uses a supplied normal or traces support for the body. `game/NPC.cpp:pitch_roll_for_slope`
- **JK3MP** · applies · NPC body handling and G_RunObject both use pitch_roll_for_slope. `game/NPC.c:pitch_roll_for_slope`

Discovery evidence in [native npc context discovery](jkx-npc-source-inventory.md#native-npc-context-discovery), [native mover and object discovery](jkx-player-source-inventory.md#native-mover-and-object-discovery).

### Scope world-object-trajectory

**Advance loose world objects and resolve blocked motion** · `world.object-trajectory`

world.loose-object explicitly tracks detached limbs. Other breakables, deployables and dropped weapons use general object movement with owner filtering and impact handling.

- **JK2SP** · applies · Breakables assign thinkF_G_RunObject and the SP think table dispatches it. `game/g_object.cpp:G_RunObject`
- **JK2MP** · applies · G_RunObject also moves deployed equipment and dropped saber entities outside LimbThink. `game/g_object.c:G_RunObject`
- **JK3SP** · applies · Breakable objects install the G_RunObject think callback. `game/g_object.cpp:G_RunObject`
- **JK3MP** · applies · Weapon and item callers invoke G_RunObject separately from G_RunExPhys limb motion. `game/g_object.c:G_RunObject`

Discovery evidence in [native mover and object discovery](jkx-player-source-inventory.md#native-mover-and-object-discovery).

### Scope world-rail-schedule

**Schedule rail traffic and gate passing sounds** · `world.rail-schedule`

Track-specific deadlines and exterior audibility are separate from binary mover wait and reversal.

- **JK2SP** · excluded · Reached_Train advances through authored path corners and waits. It does not schedule independent rail passes or gate exterior passing sounds.
- **JK2MP** · excluded · Reached_Train advances through authored path corners and waits. It does not schedule independent rail passes or gate exterior passing sounds.
- **JK3SP** · applies · The SP frame calls Rail_Update and Active gates a passing sound per mover. `game/g_rail.cpp:Rail_Update`, `game/g_rail.cpp:Active`
- **JK3MP** · excluded · Reached_Train advances through authored path corners and waits. It does not schedule independent rail passes or gate exterior passing sounds.

Discovery evidence in [serialization and support discovery](jkx-systems-source-inventory.md#serialization-and-support-discovery).

### Scope world-shader-remap

**Replicate shader remaps with activation time offsets** · `world.shader-remap`

G_UseTargets can change an existing mapping and publish state for clients. world.activate covers forwarding the activator and mission.model-frames covers changing a frame on one entity.

- **JK2SP** · excluded · The SP activation path does not publish an MP remap configuration string.
- **JK2MP** · applies · G_UseTargets calls AddRemap and publishes BuildShaderStateConfig. `game/g_utils.c:AddRemap`, `game/g_utils.c:BuildShaderStateConfig`
- **JK3SP** · excluded · Campaign model frame controls do not publish multiplayer remap state.
- **JK3MP** · applies · MP target activation updates the remap table and publishes shader state. `game/g_utils.c:AddRemap`, `game/g_utils.c:BuildShaderStateConfig`

Discovery evidence in [world utility discovery](jkx-world-source-inventory.md#world-utility-discovery).

### Scope world-spawn-telefrag

**Resolve player spawn overlap with telefrag damage** · `world.spawn-telefrag`

Spawn clearance has a distinct victim damage outcome. world.spawn resolves classes and modes.respawn resets resources. Native SpawnToPoint restricts KillBox to multiplayer.

- **JK2SP** · applies · ClientSpawn invokes G_KillBox before linking the SP client. `game/g_utils.cpp:G_KillBox`
- **JK2MP** · applies · G_KillBox uses MP spawn overlap damage already represented by the native placement path. `game/g_client.c:ClientSpawn`
- **JK3SP** · applies · ClientSpawn checks G_KillBox after view setup and before entity linking. `game/g_utils.cpp:G_KillBox`
- **JK3MP** · applies · G_KillBox handles occupied MP spawns through the dedicated overlap check. `game/g_client.c:ClientSpawn`

Discovery evidence in [world utility discovery](jkx-world-source-inventory.md#world-utility-discovery).

### Scope world-swept-triggers

**Sample trigger contacts along the completed movement segment** · `world.swept-triggers`

Q4 TouchTriggers runs from movement and prediction. Checking intermediate origins to catch a thin volume is distinct from mission.trigger admission and solid-contact deduplication.

- **JK2SP** · applies · G_TouchTriggersLerped samples the old to new SP origin segment. `game/g_active.cpp:G_TouchTriggersLerped`
- **JK2MP** · excluded · G_TouchTriggers scans current bounds rather than the SP interpolation loop.
- **JK3SP** · applies · Client processing calls G_TouchTriggersLerped after movement. `game/g_active.cpp:G_TouchTriggersLerped`
- **JK3MP** · excluded · G_TouchTriggers checks MP contacts around the current position without SP segment sampling.

Discovery evidence in [native active motion discovery](jkx-player-source-inventory.md#native-active-motion-discovery).

### Scope world-use-trace

**Select a reachable use target from the view** · `world.use-trace`

TryUse resolves input eligibility and the aimed-at actor before activation. world.activate forwards targets and world.usable governs the selected object cooldown.

- **JK2SP** · applies · TryUse filters the SP user and tests the view direction. `game/g_utils.cpp:TryUse`
- **JK2MP** · applies · Client processing invokes TryUse for an eligible multiplayer use request. `game/g_utils.c:TryUse`
- **JK3SP** · applies · TryUse checks the SP actor and resolves a use candidate before target dispatch. `game/g_utils.cpp:TryUse`
- **JK3MP** · applies · TryUse handles MP target eligibility and can request a held button animation. `game/g_utils.c:TryUse`

Discovery evidence in [world utility discovery](jkx-world-source-inventory.md#world-utility-discovery).

## JKX reverse scope

### Reverse world-beam-train

**Advance a moving target through authored train corners and departure actions** · `world.beam-train`

The beam consumes a moving target position. Corner ordering and leg duration belong to the train independently of beam emission timing. The traced JKX consumer is the Outcast target implementation.

- **JK2SP** · applies · Resolve path corners and begin the next trajectory after departure actions. `game/g_mover.cpp:Reached_Train`, `game/g_mover.cpp:Think_SetupTrainTargets`
- **JK2MP** · applies · Compare the arena train route independently of the campaign beam. `game/g_mover.c:Reached_Train`, `game/g_mover.c:Think_SetupTrainTargets`
- **JK3SP** · applies · Use campaign train setup and corner timing even without the Kejim target. `game/g_mover.cpp:Reached_Train`, `game/g_mover.cpp:Think_SetupTrainTargets`
- **JK3MP** · applies · Follow the server train chain and wait handling. `game/g_mover.c:Reached_Train`, `game/g_mover.c:Think_SetupTrainTargets`

JKX caller evidence in `reverseDiscovery` under `world.beam-train` covers `jk2sp`.

### Reverse world-maglock

**Bind a destructible magnetic lock and release its receiver on last lock loss** · `world.maglock`

Door unlocking is the downstream operation. Linking a shootable lock and counting surviving locks are independent of direct scripted unlocks.

- **JK2SP** · applies · Resolve the receiver and retain the lock while other devices survive. `game/g_misc.cpp:maglock_link`, `game/g_misc.cpp:maglock_die`
- **JK2MP** · excluded · No misc_maglock entity dispatch in the Outcast arena game.
- **JK3SP** · applies · Resolve the campaign receiver and handle loss of a linked device. `game/g_misc.cpp:maglock_link`, `game/g_misc.cpp:maglock_die`
- **JK3MP** · applies · Delayed server linkage and destruction use multiplayer entity callbacks. `game/g_misc.c:SP_misc_maglock`, `game/g_misc.c:maglock_link`, `game/g_misc.c:maglock_die`

JKX caller evidence in `reverseDiscovery` under `world.maglock` covers `jk2sp`, `jk3sp`.

### Reverse world-turret-disruption

**Interrupt turret fire after electrical damage** · `world.turret-disruption`

An electrical hit can suppress subsequent shots while the turret survives. The equipment test differs between the campaign and multiplayer handlers.

- **JK2SP** · applies · Apply electrical vulnerability and delay firing on DEMP pain. `game/g_turret.cpp:TurretPain`, `game/g_combat.cpp:G_Damage`
- **JK2MP** · excluded · Portable sentry destruction has no corresponding map turret pain callback.
- **JK3SP** · applies · Electrical damage affects vulnerability and the campaign fire deadline. `game/g_turret.cpp:TurretPain`, `game/g_combat.cpp:G_Damage`
- **JK3MP** · applies · Check the attacker's equipped weapon in the linked turret handler. `game/g_turret.c:TurretPain`

JKX caller evidence in `reverseDiscovery` under `world.turret-disruption` covers `jk2sp`.

### Reverse world-turret-splash

**Attribute turret destruction splash and select its excluded victim** · `world.turret-splash`

Stopping tracking does not settle blast attribution. A qualifying explosion can affect nearby actors while excluding the responsible attacker.

- **JK2SP** · applies · Check configured splash and exempt the attacker. `game/g_turret.cpp:turret_die`
- **JK2MP** · applies · Portable turret death credits the owner and ignores the device for the fixed blast. `game/g_items.c:turret_die`
- **JK3SP** · applies · Use authored radius and damage with the attacker excluded. `game/g_turret.cpp:turret_die`
- **JK3MP** · applies · Resolve the map turret blast with the attacker ignored. `game/g_turret.c:auto_turret_die`

JKX caller evidence in `reverseDiscovery` under `world.turret-splash` covers `jk2sp`.

### Reverse world-weapon-toss

**Transfer a disarmed weapon to a drop with a temporary reclaim restriction** · `world.weapon-toss`

Ammunition quantity and permission to reclaim a specific drop can change separately. The former belongs to the disarm quantity review. This row concerns ownership and the temporary pickup lock.

- **JK2SP** · excluded · Campaign equipment loss does not use this arena reclaim field.
- **JK2MP** · applies · Transfer the weapon and protect the thrower slot for 1500 ms. `game/g_combat.c:TossClientWeapon`, `game/g_items.c:G_RunItem`
- **JK3SP** · excluded · Campaign weapon recovery uses actor goals rather than this server drop lock.
- **JK3MP** · applies · Record the previous carrier and expire the arena reclaim restriction. `game/g_combat.c:TossClientWeapon`, `game/g_items.c:G_RunItem`

JKX caller evidence in `reverseDiscovery` under `world.weapon-toss` covers `jk2mp`, `jk3mp`.

## Retail-first discovery

### Retail first entities

Distinguish spawn registration from runtime behavior. JK2MP frees light entities, while named lights can remain switchable in the other games. Door trigger construction and touch eligibility are independent.

- supporting `world.breakable-brush` · JK2SP × 2, JK3SP × 2 · `G_EntIsBreakable`, `funcBBrushUse`. Identify breakable entities and route use into brush destruction.
- new `world.glass-fracture` · JK2SP × 3, JK3SP × 3 · `SP_func_glass`, `funcGlassDie`, `funcGlassUse`. Activate glass shattering from damage or direct use.
- new `world.breakable-model` · JK2SP × 6, JK3SP × 6 · `SP_misc_model_breakable`, `misc_model_breakable_init`, `misc_model_use`. Initialize breakable models and react to use, pain and death independently of BSP brushes.
- new `world.tie-bomb` · JK3SP × 3 · `TieBomberThink`, `TieFighterUse`, `TouchTieBomb`. Run bomber flyover attacks and resolve contact of dropped bombs.
- excluded · JK2SP × 1, JK3SP × 1 · `funcBBrushTouch`. The indexed funcBBrushTouch body is empty. This callback contributes no decision in this variant.
- new `world.model-throw` · JK3SP × 1 · `misc_model_throw_at_target4`. Aim a scripted model throw at the fourth target.
- new `world.eweb-use` · JK3SP × 4 · `EWebPositionUser`, `SP_emplaced_eweb`, `eweb_can_be_used`, `eweb_use`. Check E-Web use eligibility and position the operator.
- supporting `world.emplacement` · JK3SP × 1 · `SP_emplaced_gun`. Configure the map-mounted gun on spawn.
- new `world.emplacement-damage` · JK3SP × 5 · `emplaced_blow`, `emplaced_gun_pain`, `eweb_pain`. Process operator-facing gun damage and delayed explosion.
- new `world.weather` · JK2SP × 3, JK3SP × 7 · `SP_CreatePuffSystem`, `SP_CreateWind`, `fx_rain_think`. Create authored rain, snow, puffs, wind and cloud layers and update precipitation.
- supporting `world.trail` · JK2SP × 2, JK3SP × 2 · `SP_fx_explosion_trail`, `fx_explosion_trail_link`. Link an explosion trail to its target.
- supporting `world.beam` · JK2SP × 5, JK3SP × 5 · `SP_fx_target_beam`, `fx_target_beam_link`, `fx_target_beam_think`. Establish beam endpoints, activation delay and repeated trace.
- supporting `world.effects` · JK2SP × 3, JK3SP × 3 · `fx_runner_link`, `fx_runner_think`, `fx_runner_use`. Schedule linked effect runners and respond to activation.
- new `world.damage-box` · JK2MP × 4, JK3MP × 4 · `CreateNewDamageBox`, `DmgBoxAbsorb_Die`, `DmgBoxAbsorb_Pain`, `DmgBoxUpdateSelf`. Link secondary damage boxes to their parent and forward pain and death.
- new `world.crystal-crate` · JK2SP × 4, JK3SP × 4 · `CrystalCratePain`, `SP_misc_crystal_crate`, `spawn_ammo_crystal_trigger`, `touch_ammo_crystal_tigger`. Set crystal crate durability and activate its ammunition trigger.
- excluded · JK2MP × 1, JK3MP × 1 · `DmgBoxHit`. DmgBoxHit immediately returns in both MP trees.
- supporting `world.ammo-station` · JK2MP × 2, JK2SP × 8, JK3MP × 3, JK3SP × 8 · `EnergyAmmoStationSettings`, `ammo_shutdown`, `mega_ammo_use`. Handle ammo transfer cycles, shutdown and larger station variants.
- new `world.health-station` · JK2MP × 3, JK2SP × 3, JK3MP × 3, JK3SP × 3 · `EnergyHealthStationSettings`, `health_shutdown`, `health_use`. Start and stop health transfer while a player uses a station.
- supporting `world.shield-station` · JK2MP × 3, JK2SP × 3, JK3MP × 3, JK3SP × 3 · `EnergyShieldStationSettings`, `SP_misc_model_shield_power_converter`, `SP_misc_shield_floor_unit`. Configure shield recharge capacity on converter and floor units.
- supporting `mission.mover-tags` · JK3MP × 11 · `FirstFreeRefTag`, `TAG_GetAngles`, `ref_link`. Store named reference tags and resolve associated transforms and metadata.
- new `world.weapon-shooter` · JK3MP × 6 · `G_ClientForShooter`, `misc_weapon_shooter_aim`, `misc_weapon_shooter_use`. Use a temporary shooter client and aim scripted weapon fire.
- excluded · JK2MP × 1, JK3MP × 1 · `G_PlayerBecomeATST`. G_PlayerBecomeATST is called by the cheat-only #mm branch in JK2MP. No gameplay call survives in JK3MP.
- supporting `vehicle.legacy` · JK2SP × 4, JK3SP × 4 · `SP_misc_atst_drivable`, `misc_atst_die`, `misc_atst_setanim`, `misc_atst_use`. Hand off control and update legacy walker pose, use and death.
- supporting `presentation.sky-portal` · JK3MP × 3, JK3SP × 2 · `G_PortalifyEntities`, `SP_misc_skyportal`, `SP_misc_skyportal_orient`. Configure sky portal orientation and tag visible entities.
- new `world.gas-tank` · JK2SP × 3, JK3SP × 3 · `GasBurst`, `SP_misc_gas_tank`, `gas_random_jet`. Spawn a destructible gas source and emit timed random jets.
- new `world.holocron` · JK2MP × 5, JK3MP × 5 · `HolocronPopOut`, `HolocronThink`, `SP_misc_holocron`. Handle Holocron touch, release and respawn independently of ordinary pickups.
- new `world.map-shooter` · JK2MP × 4, JK2SP × 3, JK3MP × 4, JK3SP × 3 · `InitShooter`, `SP_shooter_blaster`, `Use_Shooter`. Initialize map shooters and launch selected projectiles on use.
- new `world.weather` · JK3MP × 5, JK3SP × 1 · `SP_CreateRain`, `SP_CreateSpaceDust`, `SP_misc_weather_zone`. Spawn precipitation, space dust, wind and authored weather volumes.
- new `world.origin-marker` · JK2MP × 2, JK2SP × 1, JK3MP × 2, JK3SP × 1 · `SP_info_camp`, `SP_info_notnull`. info_notnull and camp markers retain an origin for later map references.
- excluded · JK2MP × 1, JK3MP × 1 · `SP_info_null`. Both MP spawn callbacks discard info_null immediately. No retained marker.
- new `world.marker-expiry` · JK2SP × 1, JK3SP × 1 · `SP_info_null`. info_null retains an SP origin until deferred removal. Academy can explicitly request immediate removal.
- excluded · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `SP_misc_cubemap`. The cubemap placeholder is freed immediately and never supplies a gameplay entity.
- excluded · JK2MP × 1 · `SP_light`. The registered JK2MP light spawn callback frees every light. No switch state survives.
- new `world.light-switch` · JK2SP × 3, JK3MP × 3, JK3SP × 3 · `SP_light`, `misc_dlight_use`, `misc_lightstyle_set`. Named lights accept activation to change a registered style. Unnamed lights are removed at spawn, independently of client style evaluation.
- new `world.dynamic-light` · JK2SP × 1, JK3SP × 1 · `SP_misc_dlight`. misc_dlight initializes emission timing and optional owner linkage before applying its starting state.
- new `world.light-owner` · JK2SP × 1, JK3SP × 1 · `misc_dlight_think`. Resolve an ownername for misc_dlight on the scheduled link think. Ordinary named light activation has no such owner requirement.
- excluded · JK2SP × 1, JK3SP × 1 · `misc_dlight_use_old`. Both SP callback tables register misc_dlight_use. The older use_old function is unreferenced.
- excluded · JK2MP × 2, JK2SP × 1, JK3MP × 2, JK3SP × 1 · `SP_misc_G2model`, `SP_misc_model`. Normal SP and MP spawn paths free these placeholders. Disabled sample Ghoul2 code does not supply live behavior.
- new `world.submap` · JK3MP × 2, JK3SP × 2 · `SP_misc_bsp`, `SP_terrain`. Spawn nested terrain or BSP content using map-relative entity data.
- new `world.breakable-model` · JK2SP × 2, JK3MP × 3, JK3SP × 2 · `SP_misc_exploding_crate`, `misc_model_breakable_gravity_init`, `misc_use`. Set up model gravity and route activation toward model breakage.
- new `world.faller` · JK3MP × 5 · `SP_misc_faller`, `faller_touch`, `misc_faller_think`. Schedule and spawn falling entities and process impact.
- supporting `world.maglock` · JK2SP × 1, JK3SP × 1 · `SP_misc_maglock`. Initialize the destructible door lock.
- new `world.beacon` · JK3SP × 4 · `SP_misc_model_beacon`, `beacon_deploy`, `beacon_think`, `beacon_use`. Deploy and update an activated beacon.
- new `world.planted-bomb` · JK3SP × 2 · `SP_misc_model_bomb_planted`, `bomb_planted_use`. Activate the authored planted explosive.
- supporting `mission.security-view` · JK2SP × 2, JK3SP × 2 · `SP_misc_model_jabba_cam`, `jabba_cam_use`. Dispatch Jabba camera use from its placed entity.
- new `world.cargo-death` · JK2SP × 1, JK3SP × 1 · `SP_object_cargo_barrel1`. Spawn selects barrel model and prepares breakage state for the cargo death callback.
- new `world.static-model` · JK3MP × 1, JK3SP × 1 · `SP_misc_model_static`. Apply authored model scale, orientation and offset when admitting a static model.
- new `world.welder` · JK2SP × 3, JK3SP × 3 · `SP_misc_model_welder`, `welder_think`, `welder_use`. Toggle and update an authored welder effect.
- new `world.portal-camera` · JK2MP × 3, JK2SP × 7, JK3MP × 3, JK3SP × 7 · `SP_misc_portal_camera`, `cycleCamera`, `setCamera`. Resolve portal endpoints and select or cycle the viewed camera.
- new `world.replicator` · JK2SP × 4, JK3SP × 4 · `SP_misc_replicator_item`, `misc_replicator_item_finish_spawn`, `misc_replicator_item_remove`, `misc_replicator_item_spawn`. Instantiate and remove replicated pickups on demand.
- excluded · JK2MP × 1, JK3MP × 1 · `SP_misc_teleporter_dest`. The indexed SP_misc_teleporter_dest body is empty. This callback contributes no decision in this variant.
- supporting `world.teleporter` · JK2SP × 3, JK3SP × 3 · `SP_misc_teleporter`, `SP_misc_teleporter_dest`, `teleporter_touch`. Bind touch volumes to destination markers. MP uses an empty destination spawn callback.
- new `world.trip-mine` · JK2SP × 2, JK3SP × 2 · `SP_misc_trip_mine`, `misc_trip_mine_activate`. Activate a placed map mine independently of player placement.
- excluded · JK2SP × 2, JK3SP × 2 · `SP_shooter_grenade`, `SP_shooter_rocket`. The grenade and rocket shooter campaign spawn callbacks are empty.
- new `world.escape-trigger` · JK3MP × 2 · `SP_target_escapetrig`, `Use_Target_Escapetrig`. Activate the authored escape trigger target.
- new `world.server-shake` · JK3MP × 2 · `SP_target_screenshake`, `Use_Target_Screenshake`. Relay map screenshake to nearby or global clients from the target entity.
- new `world.teleport-mover` · JK2SP × 1, JK3SP × 1 · `TeleportMover`. Preserve trajectory speed and redirect moving entities during teleportation.
- new `world.model-toggle` · JK2SP × 1, JK3SP × 1 · `misc_model_useup`. Use consumes the model switch, swaps to the secondary model, conditionally fires targets and disables further use.
- new `world.station-damage` · JK2SP × 1, JK3SP × 1 · `station_pain`. Process pain on an interactable recharge station.
- new `world.model-toggle` · JK2SP × 1, JK3SP × 1 · `switch_models`. Swap displayed models during scripted activation.
- new `world.crystal-reserve` · JK2SP × 1, JK3SP × 1 · `CrystalAmmoSettings`. Seed crystal ammo by difficulty when no explicit count is supplied. This precedes packet distribution.
- supporting `world.racks` · JK2SP × 2, JK3SP × 2 · `GunRackAddItem`, `spawn_rack_goods`. Attach and spawn the selected goods on weapon racks.
- new `world.health-station` · JK2SP × 1, JK3SP × 1 · `HealthStationSettings`. Select health station settings before first use.
- new `world.cargo-death` · JK2SP × 2, JK3SP × 2 · `SP_misc_model_cargo_small`, `misc_model_cargo_die`. Initialize small cargo and handle destruction.
- new `world.skeletal-model` · JK2SP × 4, JK3SP × 4 · `SP_misc_model_ghoul`, `SetMiscModelDefaults`, `SetMiscModelModels`, `set_MiscAnim`. Initialize Ghoul2 map models and their animation data separately from class lookup.
- new `world.door-obstruction` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `Blocked_Door`. Deal with a blocking entity before deciding crush damage or reversal. SP keys can be protected.
- supporting `world.binary-mover` · JK2MP × 2, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `Reached_BinaryMover`, `ReturnToPos1`. Resolve door teams, triggers, blockage and travel completion.
- new `world.mover-start` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `Think_BeginMoving`. Switch a delayed mover to active travel and choose its trajectory mode.
- new `world.mover-team-sync` · JK2MP × 1, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `InitMoverTrData`, `Think_MatchTeam`. Initialize mover trajectory and synchronize linked members with the master state.
- new `world.door-trigger` · JK2MP × 1, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `G_FindDoorTrigger`, `Think_SpawnNewDoorTrigger`. Construct the touch region from the linked brush extents and resolve its owner through the team master.
- new `world.door-passability` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `G_EntIsDoor`, `G_EntIsUnlockedDoor`. Identify a door and inspect its unlock conditions for path and traversal queries. Checking does not unlock it.
- excluded · JK2MP × 1 · `BreakableBrushPain`. The indexed BreakableBrushPain body is empty. This callback contributes no decision in this variant.
- supporting `world.breakable-brush` · JK2MP × 2, JK3MP × 2 · `BreakableBrushUse`, `BrushThink`, `G_EntIsBreakable`, `InitBBrush`. Route breakable brush activation and delayed destruction. Empty pain or touch callbacks add no decisions.
- excluded · JK3MP × 1 · `funcBBrushTouch`. The indexed funcBBrushTouch body is empty. This callback contributes no decision in this variant.
- supporting `presentation.break-effects` · JK3MP × 3 · `CacheChunkEffects`, `G_Chunks`, `G_MiscModelExplosion`. Prepare chunk effects and spawn destruction feedback.
- new `world.mover-push` · JK2MP × 7, JK2SP × 4, JK3MP × 7, JK3SP × 4 · `G_CreateRotationMatrix`, `G_RotatePoint`, `G_TryPushingEntity`. Transform carried entities and roll back failed team movement on obstruction.
- supporting `world.usable` · JK2MP × 2, JK3MP × 2 · `SP_func_usable`, `func_usable_think`. Process removable usable brushes, damage and update callbacks.
- new `world.usable-damage` · JK2MP × 2, JK3MP × 2 · `func_usable_die`, `func_usable_pain`. Damage to func_usable can invoke pain or death handling separately from manual use or solidity retry.
- new `world.usable-obstacle` · JK3MP × 1 · `G_EntIsRemovableUsable`. Classify whether a usable obstruction may disappear before admitting a route.
- new `world.glass-fracture` · JK2MP × 3, JK3MP × 3 · `GlassDie`, `GlassUse`, `SP_func_glass`. Initialize breakable glass and trigger the active fracture path. Legacy death callback reachability requires separate verification.
- excluded · JK2MP × 1, JK3MP × 1 · `GlassDie_Old`. The unused legacy callback has no registration. GlassDie handles the active brush path.
- excluded · JK2MP × 1, JK3MP × 1 · `GlassPain`. The indexed GlassPain body is empty. This callback contributes no decision in this variant.
- new `world.door-lock` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `LockDoors`. LockDoors sets the lock flag across the linked chain rather than clearing it.
- new `world.bobbing` · JK2MP × 1, JK2SP × 2, JK3MP × 1, JK3SP × 2 · `SP_func_bobbing`, `func_bobbing_use`. Start or toggle periodic bobbing motion.
- new `world.button` · JK2MP × 2, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `SP_func_button`, `Touch_Button`. Activate the button mover on an eligible touch.
- new `world.pendulum` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `SP_func_pendulum`. Initialize pendulum trajectory and swing period.
- new `world.platform` · JK2MP × 4, JK2SP × 4, JK3MP × 4, JK3SP × 4 · `SP_func_plat`, `SpawnPlatTrigger`, `Touch_Plat`, `Touch_PlatCenterTrigger`. Use edge and center triggers to raise or hold a platform.
- new `world.rotating` · JK2MP × 1, JK2SP × 3, JK3MP × 2, JK3SP × 3 · `SP_func_rotating`, `func_rotating_touch`, `func_rotating_use`. Toggle rotating brushes and resolve touch interaction.
- new `world.static-use` · JK2MP × 1, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `SP_func_static`, `func_static_use`. Toggle a static brush from its use callback.
- new `world.train-route` · JK2MP × 2, JK2SP × 4, JK3MP × 2, JK3SP × 4 · `SP_func_train`, `SP_path_corner`, `TrainUse`, `func_train_die`. Build path_corner trains and respond to activation or destruction. Ordinary trains do not require rail traffic scheduling.
- new `world.toggle-wall` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `SP_func_wall`, `use_wall`. Change solid wall visibility and occupancy on use.
- new `world.security-panel` · JK2SP × 2, JK3SP × 2 · `SP_misc_security_panel`, `security_panel_use`. Gate access through a security panel interaction.
- new `world.spectator-door` · JK2MP × 1, JK3MP × 1 · `Touch_DoorTriggerSpectator`. Permit spectator handling at door triggers separately from player opening.
- supporting `world.loose-object` · JK2MP × 1, JK2SP × 2, JK3MP × 1, JK3SP × 2 · `G_CreateObject`, `G_StartObjectMoving`. Create and launch a movable map object.
- supporting `systems.entity-parser` · JK2MP × 3, JK2SP × 5, JK3MP × 8, JK3SP × 7 · `AddSpawnField`, `G_SpawnField`, `spawncmp`. Register, parse and sort typed spawn fields from entity tokens.
- supporting `presentation.ambient-sets` · JK2SP × 2, JK3MP × 1, JK3SP × 2 · `G_ASPreCacheFree`, `G_ParsePrecaches`, `G_PrecacheSoundsets`. Precache authored sound sets and release the temporary lookup.
- new `world.team-locations` · JK3MP × 1 · `G_LinkLocations`. Link multiplayer location markers to server location metadata for player position reporting.
- new `world.submap` · JK3MP × 2, JK3SP × 3 · `G_SpawnSubBSPGEntityFromSpawnVars`, `G_SubBSPSpawnEntitiesFromString`, `HandleEntityAdjustment`, `SP_bsp_worldspawn`. Apply local offsets and entity adjustments during nested BSP spawning.
- new `world.gametype-item` · JK3MP × 1 · `SP_gametype_item`. Gate a named game-type item by team during map initialization.
- excluded · JK2MP × 1, JK3MP × 1 · `SP_item_botroam`. The botroam spawn callback is empty.
- new `world.level-defaults` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `SP_worldspawn`. worldspawn establishes map-wide values at level startup before individual class resolution.
- new `world.activation-state` · JK3MP × 5 · `G_SetActiveState`, `SP_target_deactivate`, `target_deactivate_use`. target_activate and target_deactivate switch the active state of matching targets rather than invoking their use actions.
- new `mission.autosave` · JK2SP × 2, JK3SP × 2 · `SP_target_autosave`, `target_autosave_use`. Request a campaign checkpoint from a used target.
- new `world.target-parameters` · JK2SP × 2, JK3SP × 2 · `SP_target_change_parm`, `target_change_parm_use`. target_change_parm copies nonempty parameters to the activating entity before continuing the chain.
- new `world.counter` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `SP_target_counter`. Trigger a target chain only when the configured count is exhausted.
- new `world.delay` · JK2MP × 3, JK2SP × 3, JK3MP × 3, JK3SP × 3 · `SP_target_delay`, `Think_Target_Delay`, `Use_Target_Delay`. Defer firing targets until the requested wait expires.
- new `world.friction-target` · JK2SP × 2, JK3SP × 2 · `SP_target_friction_change`, `target_friction_change_use`. Change friction from a map interaction.
- new `world.target-give` · JK2MP × 2, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `SP_target_give`, `Use_Target_Give`. Apply linked pickups to the activating player.
- new `world.gravity-target` · JK2SP × 2, JK3SP × 2 · `SP_target_gravity_change`, `target_gravity_change_use`. Change gravity from a map interaction.
- new `world.target-kill` · JK2MP × 2, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `SP_target_kill`, `target_kill_use`. Kill the activating entity through target activation.
- new `world.laser` · JK2MP × 6, JK2SP × 6, JK3MP × 6, JK3SP × 6 · `SP_target_laser`, `target_laser_start`, `target_laser_use`. Toggle a continuous laser and evaluate target or obstruction each think.
- supporting `mission.change-level` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `SP_target_level_change`. Submit a target-driven campaign transition.
- new `world.team-locations` · JK2MP × 2, JK3MP × 1 · `SP_target_location`, `target_location_linkup`. Link multiplayer location markers to server location metadata for player position reporting.
- supporting `mission.location` · JK2SP × 2, JK3SP × 2 · `SP_target_location`, `target_location_linkup`. Link target location metadata into the map.
- new `world.target-music` · JK2SP × 2, JK3SP × 2 · `SP_target_play_music`, `target_play_music_use`. Use a map target to select authored playback directly, independently of scripted dynamic-music states.
- new `world.target-music` · JK3MP × 2 · `SP_target_play_music`, `target_play_music_use`. Set the server music configstring on activation and run the use behavior.
- new `world.origin-marker` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `SP_target_position`. Retain target_position as an authored destination origin.
- new `world.target-print` · JK2MP × 2, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `SP_target_print`, `Use_Target_Print`. Deliver activation text to the selected audience.
- new `world.random-target` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `SP_target_random`, `target_random_use`. Randomly select among linked target recipients.
- supporting `mission.relay` · JK2MP × 1, JK2SP × 2, JK3MP × 1, JK3SP × 2 · `SP_target_relay`, `target_relay_use_go`. Forward a relay activation and preserve its activator.
- new `world.strip-powerups` · JK2MP × 2, JK3MP × 2 · `SP_target_remove_powerups`, `Use_target_remove_powerups`. Remove active powerups on target use.
- new `world.target-score` · JK2MP × 2, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `SP_target_score`, `Use_Target_Score`. Award configured points to the activator.
- supporting `mission.runner` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `SP_target_scriptrunner`. Initialize a target-driven script runner.
- new `world.secret` · JK2SP × 2, JK3SP × 2 · `SP_target_secret`, `target_secret_use`. Account for a newly discovered map secret.
- new `world.speaker` · JK2MP × 2, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `SP_target_speaker`, `Use_Target_Speaker`. Start or toggle configured positional audio.
- new `world.target-teleport` · JK2MP × 2, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `SP_target_teleporter`, `target_teleporter_use`. target_teleporter is used by a target chain rather than entered as a touch volume.
- new `world.lightning-strike` · JK3MP × 4 · `Do_Strike`, `SP_trigger_lightningstrike`, `Think_Strike`, `Use_Strike`. Schedule and toggle damaging environmental lightning.
- supporting `mission.trigger` · JK2MP × 2, JK2SP × 4, JK3MP × 3, JK3SP × 4 · `G_TriggerActive`, `InitTrigger`, `SP_trigger_multiple`, `SP_trigger_once`. Gate one-shot and repeated trigger activation, cooldown and clear events.
- new `world.trigger-rearm` · JK2MP × 2, JK2SP × 3, JK3MP × 3, JK3SP × 3 · `Use_Multi`, `multi_wait`, `trigger_cleared_fire`. Handle manual trigger activation, one-shot or repeated cooldown and clear callbacks after the initial trigger gate.
- new `world.trigger-timer` · JK2MP × 3, JK2SP × 3, JK3MP × 3, JK3SP × 3 · `SP_func_timer`, `func_timer_think`, `func_timer_use`. Toggle repeating timer targets with configurable delay.
- new `world.target-push` · JK2MP × 2, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `SP_target_push`, `Use_target_push`. Use_target_push applies an impulse to an activator via target use rather than pad contact.
- supporting `world.jump-pad` · JK2SP × 1, JK3SP × 1 · `trigger_push_checkclear`. Apply map launch impulses and test clearance.
- new `world.trigger-always` · JK2MP × 2, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `SP_trigger_always`, `trigger_always_think`. Fire automatic targets after initialization.
- new `world.asteroid-field` · JK3MP × 4 · `SP_trigger_asteroid_field`, `asteroid_count_num_asteroids`, `asteroid_field_think`, `asteroid_pick_random_asteroid`. Maintain the authored number and selection of spawned asteroids.
- new `world.bidirectional-trigger` · JK2SP × 1, JK3SP × 1 · `SP_trigger_bidirectional`. Route a crossing based on direction of travel.
- new `world.distance-trigger` · JK2SP × 2, JK3SP × 2 · `SP_trigger_entdist`, `trigger_entdist_use`. Compare target entity separation before forwarding activation.
- new `world.hurt-trigger` · JK2MP × 2, JK2SP × 4, JK3MP × 2, JK3SP × 4 · `SP_trigger_hurt`, `hurt_touch`, `hurt_use`, `trigger_hurt_reset`. Apply periodic touch damage and manage enable and reset timing.
- new `world.hyperspace` · JK3MP × 2 · `SP_trigger_hyperspace`, `hyperspace_touch`. Trigger ship transit on entering hyperspace.
- supporting `mission.location` · JK2SP × 1, JK3SP × 1 · `SP_trigger_location`. Register a trigger volume for location lookup.
- new `world.ship-boundary` · JK3MP × 3, JK3SP × 2 · `SP_trigger_shipboundary`, `shipboundary_think`, `shipboundary_touch`. Redirect ships at the authored flight boundary.
- new `world.vacuum` · JK3MP × 2, JK3SP × 2 · `SP_trigger_space`, `space_touch`. Apply exposure handling when the actor enters space.
- new `world.visibility-trigger` · JK2SP × 2, JK3SP × 2 · `SP_trigger_visible`, `trigger_visible_check_player_visibility`. Activate when the player can see the authored region.
- supporting `world.teleporter` · JK2SP × 1, JK3SP × 1 · `trigger_teleporter_find_closest_portal`. Determine the nearest valid portal for a teleporter.
- new `world.usable-obstacle` · JK2SP × 1, JK3SP × 1 · `G_EntIsRemovableUsable`. Classify whether a usable obstruction may disappear before admitting a route.
- supporting `world.usable` · JK2SP × 2, JK3SP × 2 · `SP_func_usable`, `func_usable_think`. Initialize usable brush health and manage removable state.
- new `world.usable-damage` · JK2SP × 2, JK3SP × 2 · `func_usable_die`, `func_usable_pain`. Damage to func_usable can invoke pain or death handling separately from manual use or solidity retry.
- supporting `vehicle.profile` · JK3SP × 5 · `G_ParseVehicleParms`, `G_VehicleLoadParms`, `G_VehicleStoreParms`. Read vehicle parameters, apply defaults and clamp stored settings.
- new `vehicle.turret-aim` · JK3MP × 5 · `VEH_TurretAim`, `VEH_TurretCheckFire`, `VEH_TurretThink`. Select, track and fire at vehicle turret targets.
- new `vehicle.turret-passenger` · JK3MP × 1 · `VEH_TurretObeyPassengerControl`. Transfer turret control to a passenger.
- supporting `world.effects` · JK2MP × 3, JK3MP × 3 · `fx_runner_link`, `fx_runner_think`, `fx_runner_use`. Link and fire map FX runners under multiplayer callbacks.

### Retail assignment corrections

The two campaign SP_trigger_bidirectional callbacks free the entity. The proposed directional crossing exists only in comments. Academy MP also frees misc_model_static, terrain and misc_weather_zone on the game side. The two Academy SP eweb_pain and eweb_die definitions move from world.emplacement-damage to weapon.eweb-damage. The three remaining handlers serve the fixed gun.

## Retail-first scope review

### Scope world-activation-state

**Enable or inhibit named entities** · `world.activation-state`

Test later activation after SET_INACTIVE. idEntity::ActivateTargets alone establishes forwarding.

- **JK2SP** · applies · SET_INACTIVE changes the activation gate rather than forwarding a use request. Activation and deactivation targets toggle named entities for later use. `game/Q3_Interface.cpp:Q3_SetInactive`, `game/g_utils.cpp:G_SetActiveState`, `game/g_utils.cpp:SP_target_activate`, `game/g_utils.cpp:SP_target_deactivate`, `game/g_utils.cpp:target_activate_use`, `game/g_utils.cpp:target_deactivate_use`
- **JK2MP** · excluded · G_UseTargets invokes the receiver. The JK2MP relay and delay targets dispatch uses without a named activation-state setter or ICARUS inactive flag.
- **JK3SP** · applies · The game interface delegates entity activation and deactivation to the inactive flag setter. SET_INACTIVE changes the activation gate rather than forwarding a use request. Activation and deactivation targets toggle named entities for later use. `game/Q3_Interface.cpp:CQuake3GameInterface::Activate`, `game/Q3_Interface.cpp:CQuake3GameInterface::Deactivate`, `game/Q3_Interface.cpp:Q3_SetInactive`, `game/g_utils.cpp:G_SetActiveState`, `game/g_utils.cpp:SP_target_activate`, `game/g_utils.cpp:SP_target_deactivate`, `game/g_utils.cpp:target_activate_use`, `game/g_utils.cpp:target_deactivate_use`
- **JK3MP** · applies · SET_INACTIVE changes the activation gate rather than forwarding a use request. target_activate and target_deactivate switch the active state of matching targets rather than invoking their use actions. `game/g_ICARUScb.c:Q3_SetInactive`, `game/g_target.c:G_SetActiveState`, `game/g_target.c:SP_target_activate`, `game/g_target.c:SP_target_deactivate`, `game/g_target.c:target_activate_use`, `game/g_target.c:target_deactivate_use`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus), [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle), [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-asteroid-field

**Maintain the asteroid field population** · `world.asteroid-field`

Count live spawned children before replenishing a field. Campaign ship boundaries steer existing actors.

- **JK2SP** · excluded · A func_timer can repeatedly fire targets, but neither Outcast spawn table gives it asteroid templates, a population count or a field replenishment callback.
- **JK2MP** · excluded · A func_timer can repeatedly fire targets, but neither Outcast spawn table gives it asteroid templates, a population count or a field replenishment callback.
- **JK3SP** · excluded · FighterNPC handles piloted movement and the RMG callbacks instantiate map entities. Neither supplies asteroid population accounting or a trigger-driven replacement loop.
- **JK3MP** · applies · Maintain the authored number and selection of spawned asteroids. `game/g_trigger.c:SP_trigger_asteroid_field`, `game/g_trigger.c:asteroid_count_num_asteroids`, `game/g_trigger.c:asteroid_field_think`, `game/g_trigger.c:asteroid_pick_random_asteroid`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-beacon

**Deploy and update a model beacon** · `world.beacon`

The use edge starts a continuing think cycle. Compare its stop condition separately from the rendered model.

- **JK2SP** · excluded · The campaign misc_model_ghoul path initializes an animated model. It has no deployable beacon state or beacon_think update.
- **JK2MP** · excluded · A portal camera tracks a target and fx_runner plays authored effects. Neither MP path deploys or updates the campaign beacon model.
- **JK3SP** · applies · Deploy and update an activated beacon. `game/g_misc.cpp:SP_misc_model_beacon`, `game/g_misc.cpp:beacon_deploy`, `game/g_misc.cpp:beacon_think`, `game/g_misc.cpp:beacon_use`
- **JK3MP** · excluded · A portal camera tracks a target and fx_runner plays authored effects. Neither MP path deploys or updates the campaign beacon model.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-bidirectional-trigger

**Discard unimplemented bidirectional triggers** · `world.bidirectional-trigger` → `world.spawn`

Both campaign spawners immediately free the entity. Join world.spawn and preserve this negative case without adding a directional mechanic.

- **JK2SP** · applies · The spawn callback calls G_FreeEntity immediately. The crossing test is disabled. `game/g_trigger.cpp:SP_trigger_bidirectional`
- **JK2MP** · excluded · The campaign discard rule requires the registered trigger_bidirectional callback.
- **JK3SP** · applies · The spawn callback calls G_FreeEntity immediately. The crossing test is disabled. `game/g_trigger.cpp:SP_trigger_bidirectional`
- **JK3MP** · excluded · The campaign discard rule requires the registered trigger_bidirectional callback.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-bobbing

**Start and suspend bobbing motion** · `world.bobbing`

Compare periodic phase at reactivation with native mover timing. A binary reversal cannot establish this behavior.

- **JK2SP** · applies · Start or toggle periodic bobbing motion. `game/g_mover.cpp:SP_func_bobbing`, `game/g_mover.cpp:func_bobbing_use`
- **JK2MP** · applies · Start or toggle periodic bobbing motion. `game/g_mover.c:SP_func_bobbing`
- **JK3SP** · applies · Start or toggle periodic bobbing motion. `game/g_mover.cpp:SP_func_bobbing`, `game/g_mover.cpp:func_bobbing_use`
- **JK3MP** · applies · Start or toggle periodic bobbing motion. `game/g_mover.c:SP_func_bobbing`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-breakable-model

**Resolve breakable model use and destruction** · `world.breakable-model`

Model pain and use dispatch can replace the displayed object. Brush breakage alone gives no model state evidence.

- **JK2SP** · applies · Initialize breakable models and react to use, pain and death independently of BSP brushes. Set up model gravity and route activation toward model breakage. `game/g_breakable.cpp:SP_misc_model_breakable`, `game/g_breakable.cpp:misc_model_breakable_die`, `game/g_breakable.cpp:misc_model_breakable_gravity_init`, `game/g_breakable.cpp:misc_model_breakable_init`, `game/g_breakable.cpp:misc_model_breakable_pain`, `game/g_breakable.cpp:misc_model_use`, `game/g_misc.cpp:SP_misc_exploding_crate`, `game/g_misc.cpp:misc_use`
- **JK2MP** · excluded · SP_misc_model frees its entity. Damageable func_breakable uses a BSP brush, with no external model use, gravity or damaged-model dispatch.
- **JK3SP** · applies · Initialize breakable models and react to use, pain and death independently of BSP brushes. Set up model gravity and route activation toward model breakage. `game/g_breakable.cpp:SP_misc_model_breakable`, `game/g_breakable.cpp:misc_model_breakable_die`, `game/g_breakable.cpp:misc_model_breakable_gravity_init`, `game/g_breakable.cpp:misc_model_breakable_init`, `game/g_breakable.cpp:misc_model_breakable_pain`, `game/g_breakable.cpp:misc_model_use`, `game/g_misc.cpp:SP_misc_exploding_crate`, `game/g_misc.cpp:misc_use`
- **JK3MP** · applies · Set up model gravity and route activation toward model breakage. `game/g_misc.c:SP_misc_model_breakable`, `game/g_misc.c:misc_model_breakable_gravity_init`, `game/g_misc.c:misc_model_breakable_init`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-button

**Admit button contact before mover travel** · `world.button`

Touch_Button filters the actor before travel. Separate this from idMover_Binary::Use_BinaryMover accepting a use request.

- **JK2SP** · applies · Activate the button mover on an eligible touch. `game/g_mover.cpp:SP_func_button`, `game/g_mover.cpp:Touch_Button`
- **JK2MP** · applies · Activate the button mover on an eligible touch. `game/g_mover.c:SP_func_button`, `game/g_mover.c:Touch_Button`
- **JK3SP** · applies · Activate the button mover on an eligible touch. `game/g_mover.cpp:SP_func_button`, `game/g_mover.cpp:Touch_Button`
- **JK3MP** · applies · Activate the button mover on an eligible touch. `game/g_mover.c:SP_func_button`, `game/g_mover.c:Touch_Button`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-cargo-death

**Handle barrel and small cargo destruction** · `world.cargo-death`

Follow the selected cargo payload into its death callback before comparing a generic breakable.

- **JK2SP** · applies · Spawn selects barrel model and prepares breakage state for the cargo death callback. Initialize small cargo and handle destruction. `game/g_misc.cpp:SP_object_cargo_barrel1`, `game/g_misc_model.cpp:SP_misc_model_cargo_small`, `game/g_misc_model.cpp:misc_model_cargo_die`
- **JK2MP** · excluded · The MP brush breakable can explode, but has no misc_model_cargo_die pickup drops or barrel handling. JK3MP misc_model_breakable_init also leaves its model death hook unimplemented.
- **JK3SP** · applies · Spawn selects barrel model and prepares breakage state for the cargo death callback. Initialize small cargo and handle destruction. `game/g_misc.cpp:SP_object_cargo_barrel1`, `game/g_misc_model.cpp:SP_misc_model_cargo_small`, `game/g_misc_model.cpp:misc_model_cargo_die`
- **JK3MP** · excluded · The MP brush breakable can explode, but has no misc_model_cargo_die pickup drops or barrel handling. JK3MP misc_model_breakable_init also leaves its model death hook unimplemented.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-counter

**Consume counter activations before firing targets** · `world.counter`

Observe which input exhausts the count and whether a further activation can fire again.

- **JK2SP** · applies · Trigger a target chain only when the configured count is exhausted. `game/g_target.cpp:SP_target_counter`
- **JK2MP** · excluded · Use_Target_Delay schedules a later use and target_relay forwards immediately. Neither decrements an activation count before firing the final output.
- **JK3SP** · applies · Trigger a target chain only when the configured count is exhausted. `game/g_target.cpp:SP_target_counter`
- **JK3MP** · applies · Trigger a target chain only when the configured count is exhausted. `game/g_target.c:SP_target_counter`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-crystal-crate

**Expose crystal crate ammunition on damage** · `world.crystal-crate`

Crate durability gates the pickup trigger independently of how much ammunition it contains.

- **JK2SP** · applies · Set crystal crate durability and activate its ammunition trigger. `game/g_misc.cpp:CrystalCratePain`, `game/g_misc.cpp:SP_misc_crystal_crate`, `game/g_misc.cpp:spawn_ammo_crystal_trigger`, `game/g_misc.cpp:touch_ammo_crystal_tigger`
- **JK2MP** · excluded · MP converter stations dispense energy on use and ordinary ammunition uses Touch_Item. Neither spawns a crystal pickup trigger in response to crate damage.
- **JK3SP** · applies · Set crystal crate durability and activate its ammunition trigger. `game/g_misc.cpp:CrystalCratePain`, `game/g_misc.cpp:SP_misc_crystal_crate`, `game/g_misc.cpp:spawn_ammo_crystal_trigger`, `game/g_misc.cpp:touch_ammo_crystal_tigger`
- **JK3MP** · excluded · MP converter stations dispense energy on use and ordinary ammunition uses Touch_Item. Neither spawns a crystal pickup trigger in response to crate damage.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-crystal-reserve

**Select the default crystal ammunition reserve** · `world.crystal-reserve`

Check the difficulty default against an explicit count before running a pickup.

- **JK2SP** · applies · Seed crystal ammo by difficulty when no explicit count is supplied. This precedes packet distribution. `game/g_misc_model.cpp:CrystalAmmoSettings`
- **JK2MP** · excluded · EnergyAmmoStationSettings initializes a converter. Neither MP item path initializes the SP crystal crate reserve from count or the default 75.
- **JK3SP** · applies · Seed crystal ammo by difficulty when no explicit count is supplied. This precedes packet distribution. `game/g_misc_model.cpp:CrystalAmmoSettings`
- **JK3MP** · excluded · EnergyAmmoStationSettings initializes a converter. Neither MP item path initializes the SP crystal crate reserve from count or the default 75.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-damage-box

**Forward damage from auxiliary hit volumes** · `world.damage-box`

Check parent identity for pain and lethal hits independent of hit volume placement.

- **JK2SP** · excluded · NPC_ATST_Pain uses locationDamage on the walker itself. It has no driver-managed linked head and leg damage entities.
- **JK2MP** · applies · Link secondary damage boxes to their parent and forward pain and death. `game/g_misc.c:CreateNewDamageBox`, `game/g_misc.c:DmgBoxAbsorb_Die`, `game/g_misc.c:DmgBoxAbsorb_Pain`, `game/g_misc.c:DmgBoxUpdateSelf`
- **JK3SP** · excluded · G_VehicleDamageBoxSizing updates parent mins and maxs after losing ship surfaces. The walker also processes hit locations on the actor rather than linked damage entities.
- **JK3MP** · applies · Link secondary damage boxes to their parent and forward pain and death. `game/g_misc.c:CreateNewDamageBox`, `game/g_misc.c:DmgBoxAbsorb_Die`, `game/g_misc.c:DmgBoxAbsorb_Pain`, `game/g_misc.c:DmgBoxUpdateSelf`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-delay

**Schedule delayed activation** · `world.delay`

Preserve activator identity through the wait. Compare with native delayed events including retrigger behavior.

- **JK2SP** · applies · Defer firing targets until the requested wait expires. `game/g_target.cpp:SP_target_delay`, `game/g_target.cpp:Think_Target_Delay`, `game/g_target.cpp:Use_Target_Delay`
- **JK2MP** · applies · Defer firing targets until the requested wait expires. `game/g_target.c:SP_target_delay`, `game/g_target.c:Think_Target_Delay`, `game/g_target.c:Use_Target_Delay`
- **JK3SP** · applies · Defer firing targets until the requested wait expires. `game/g_target.cpp:SP_target_delay`, `game/g_target.cpp:Think_Target_Delay`, `game/g_target.cpp:Use_Target_Delay`
- **JK3MP** · applies · Defer firing targets until the requested wait expires. `game/g_target.c:SP_target_delay`, `game/g_target.c:Think_Target_Delay`, `game/g_target.c:Use_Target_Delay`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-distance-trigger

**Gate use on separation between named entities** · `world.distance-trigger`

The distance test uses two authored entities independently of player touch.

- **JK2SP** · applies · Compare target entity separation before forwarding activation. `game/g_trigger.cpp:SP_trigger_entdist`, `game/g_trigger.cpp:trigger_entdist_use`
- **JK2MP** · excluded · Touch_Multi tests entrants against a trigger volume. Neither MP trigger registry supplies the use-time separation check between two named entities.
- **JK3SP** · applies · Compare target entity separation before forwarding activation. `game/g_trigger.cpp:SP_trigger_entdist`, `game/g_trigger.cpp:trigger_entdist_use`
- **JK3MP** · excluded · Touch_Multi tests entrants against a trigger volume. Neither MP trigger registry supplies the use-time separation check between two named entities.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-door-lock

**Lock a linked set of doors** · `world.door-lock`

LockDoors applies the chain lock. The opposite action remains under world.door-unlock.

- **JK2SP** · applies · LockDoors sets the lock flag across the linked chain rather than clearing it. `game/g_mover.cpp:LockDoors`
- **JK2MP** · excluded · SP_func_door selects touch or explicit activation from targetname and health. Its binary mover team shares travel, without a MOVER_LOCKED chain update.
- **JK3SP** · applies · LockDoors sets the lock flag across the linked chain rather than clearing it. `game/g_mover.cpp:LockDoors`
- **JK3MP** · applies · LockDoors sets the lock flag across the linked chain rather than clearing it. `game/g_mover.c:LockDoors`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-door-obstruction

**Handle an obstructed door** · `world.door-obstruction`

Compare crush, blocker disposal and reversal before treating the native blocked callback as equivalent.

- **JK2SP** · applies · Deal with a blocking entity before deciding crush damage or reversal. SP keys can be protected. `game/g_mover.cpp:Blocked_Door`
- **JK2MP** · applies · Deal with a blocking entity before deciding crush damage or reversal. SP keys can be protected. `game/g_mover.c:Blocked_Door`
- **JK3SP** · applies · Deal with a blocking entity before deciding crush damage or reversal. SP keys can be protected. `game/g_mover.cpp:Blocked_Door`
- **JK3MP** · applies · Deal with a blocking entity before deciding crush damage or reversal. SP keys can be protected. `game/g_mover.c:Blocked_Door`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-door-passability

**Classify traversable doors** · `world.door-passability`

Route eligibility can be queried without opening the door. Compare preconditions independently of collision.

- **JK2SP** · applies · Identify a door and inspect its unlock conditions for path and traversal queries. Checking does not unlock it. `game/g_mover.cpp:G_EntIsDoor`, `game/g_mover.cpp:G_EntIsUnlockedDoor`
- **JK2MP** · excluded · DoorBlockingSection detects the same func_ blocker in traces from both waypoint ends. It does not distinguish an unlocked door, inspect its master or test trigger availability.
- **JK3SP** · applies · Identify a door and inspect its unlock conditions for path and traversal queries. Checking does not unlock it. `game/g_mover.cpp:G_EntIsDoor`, `game/g_mover.cpp:G_EntIsUnlockedDoor`
- **JK3MP** · applies · Identify a door and inspect its unlock conditions for path and traversal queries. Checking does not unlock it. `game/g_mover.c:G_EntIsDoor`, `game/g_mover.c:G_EntIsUnlockedDoor`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-door-touch

**Filter touches before opening a door** · `world.door-touch`

Trace idDoor::Event_Touch into the campaign master from a4146a08c. Region creation and reversal have separate owners.

- **JK2SP** · applies · Door activation eligibility precedes binary mover travel and reversal. `game/g_mover.cpp:Touch_DoorTrigger`
- **JK2MP** · applies · Door activation eligibility precedes binary mover travel and reversal. `game/g_mover.c:Touch_DoorTrigger`
- **JK3SP** · applies · Door activation eligibility precedes binary mover travel and reversal. `game/g_mover.cpp:Touch_DoorTrigger`
- **JK3MP** · applies · Door activation eligibility precedes binary mover travel and reversal. `game/g_mover.c:Touch_DoorTrigger`

Discovery evidence in [push and teleport volumes](jkx-world-source-inventory.md#push-and-teleport-volumes).

### Scope world-door-trigger

**Build a door touch region for the linked master** · `world.door-trigger`

Compare the union of brush bounds and master binding before evaluating a player touch.

- **JK2SP** · applies · Construct the touch region from the linked brush extents and resolve its owner through the team master. `game/g_mover.cpp:G_FindDoorTrigger`, `game/g_mover.cpp:Think_SpawnNewDoorTrigger`
- **JK2MP** · applies · Construct the touch region from the linked brush extents and resolve its owner through the team master. `game/g_mover.c:Think_SpawnNewDoorTrigger`
- **JK3SP** · applies · Construct the touch region from the linked brush extents and resolve its owner through the team master. `game/g_mover.cpp:G_FindDoorTrigger`, `game/g_mover.cpp:Think_SpawnNewDoorTrigger`
- **JK3MP** · applies · Construct the touch region from the linked brush extents and resolve its owner through the team master. `game/g_mover.c:G_FindDoorTrigger`, `game/g_mover.c:Think_SpawnNewDoorTrigger`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-dynamic-light

**Initialize the dynamic light clock** · `world.dynamic-light`

Emission setup can precede delayed owner linkage. Converted static lighting provides no timing evidence.

- **JK2SP** · applies · misc_dlight initializes emission timing and optional owner linkage before applying its starting state. `game/g_misc.cpp:SP_misc_dlight`
- **JK2MP** · excluded · SP_light immediately frees the entity. There is no timed misc_dlight initialization or automatic start on spawn.
- **JK3SP** · applies · misc_dlight initializes emission timing and optional owner linkage before applying its starting state. `game/g_misc.cpp:SP_misc_dlight`
- **JK3MP** · excluded · SP_light implements named configstring style switching. The campaign misc_dlight clock based on speed, wait and radius is separate.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-escape-trigger

**Activate an authored escape target** · `world.escape-trigger`

Check the trigger's match-side consequence separately from ordinary target propagation.

- **JK2SP** · excluded · Campaign target_level_change advances the map. Neither SP target table implements the codemp GT_SINGLE_PLAYER escape deadline and goal survivor resolution.
- **JK2MP** · excluded · Saga uses required team objective counts and g_saga progression. It has no codemp target_escapetrig start, deadline or surviving-client goal callback.
- **JK3SP** · excluded · Campaign target_level_change advances the map. Neither SP target table implements the codemp GT_SINGLE_PLAYER escape deadline and goal survivor resolution.
- **JK3MP** · applies · Activate the authored escape trigger target. `game/g_misc.c:SP_target_escapetrig`, `game/g_misc.c:Use_Target_Escapetrig`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-eweb-use

**Admit and position an E-Web operator** · `world.eweb-use`

Mount eligibility and user placement precede firing. Compare the MP item path independently of SP map placement.

- **JK2SP** · excluded · SP_emplaced_gun serves an authored stationary gun. There is no E-Web mount or E-Web-specific bolt placement for its operator.
- **JK2MP** · excluded · SP_emplaced_gun serves an authored stationary gun. There is no E-Web mount or E-Web-specific bolt placement for its operator.
- **JK3SP** · applies · Check E-Web use eligibility and position the operator. `game/g_emplaced.cpp:EWebPositionUser`, `game/g_emplaced.cpp:SP_emplaced_eweb`, `game/g_emplaced.cpp:eweb_can_be_used`, `game/g_emplaced.cpp:eweb_use`
- **JK3MP** · applies · g_active dispatches HI_EWEB. Its deployed EWebThink calls EWebUpdateBoneAngles and EWebPositionUser to trace the operator hull toward the mounting bolt. Only operator placement is shared, distinct from weapon.mp-eweb deployment and weapon.eweb-fire discharge. `game/g_items.c:EWebPositionUser`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-faller

**Schedule falling entities and resolve impacts** · `world.faller`

A spawner chooses when to create the next faller. Collision alone cannot account for this scheduling.

- **JK2SP** · excluded · SP gravity-enabled breakables move individual existing models. They do not spawn repeated falling victims and assign faller_touch impact callbacks.
- **JK2MP** · excluded · The physics-object and trigger_hurt paths move objects or apply contact damage. Neither creates timed batches of falling entities.
- **JK3SP** · excluded · SP gravity-enabled breakables move individual existing models. They do not spawn repeated falling victims and assign faller_touch impact callbacks.
- **JK3MP** · applies · Schedule and spawn falling entities and process impact. `game/g_misc.c:SP_misc_faller`, `game/g_misc.c:faller_think`, `game/g_misc.c:faller_touch`, `game/g_misc.c:misc_faller_create`, `game/g_misc.c:misc_faller_think`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-friction-target

**Change friction on activation** · `world.friction-target`

An authored trigger modifies a movement input. Evaluate native integration separately from target selection.

- **JK2SP** · applies · Change friction from a map interaction. `game/g_target.cpp:SP_target_friction_change`, `game/g_target.cpp:target_friction_change_use`
- **JK2MP** · excluded · PM_Friction uses movement coefficients. The map target registry provides pushes but no friction-change use callback.
- **JK3SP** · applies · Change friction from a map interaction. `game/g_target.cpp:SP_target_friction_change`, `game/g_target.cpp:target_friction_change_use`
- **JK3MP** · excluded · Q3_SetFriction reports that the operation is unsupported in MP. Neither a script request nor an activator target changes the coefficient.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-gametype-item

**Admit team-specific game items** · `world.gametype-item`

Test the team and authored identifier before enabling an objective item. Later transport and capture are separate.

- **JK2SP** · excluded · The campaigns spawn authored items directly. They have no team-flag match state for a gametype_item to choose a red or blue flag from a team filter.
- **JK2MP** · excluded · G_SpawnGEntityFromSpawnVars filters by mode and G_CallSpawn resolves named CTF items directly. No team-filtered gametype_item dynamically chooses a flag.
- **JK3SP** · excluded · The campaigns spawn authored items directly. They have no team-flag match state for a gametype_item to choose a red or blue flag from a team filter.
- **JK3MP** · applies · Gate a named game-type item by team during map initialization. `game/g_spawn.c:SP_gametype_item`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-gas-tank

**Emit timed jets from damaged gas tanks** · `world.gas-tank`

Inspect repeated jet timing and direction after damage independently of one-shot cargo death.

- **JK2SP** · applies · Spawn a destructible gas source and emit timed random jets. `game/g_misc.cpp:GasBurst`, `game/g_misc.cpp:SP_misc_gas_tank`, `game/g_misc.cpp:gas_random_jet`
- **JK2MP** · excluded · MP breakable brushes can apply splash damage or fire targets. This does not schedule random jets from a damaged gas tank.
- **JK3SP** · applies · Spawn a destructible gas source and emit timed random jets. `game/g_misc.cpp:GasBurst`, `game/g_misc.cpp:SP_misc_gas_tank`, `game/g_misc.cpp:gas_random_jet`
- **JK3MP** · excluded · MP breakable brushes can apply splash damage or fire targets. This does not schedule random jets from a damaged gas tank.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-glass-fracture

**Fracture glass on use or lethal damage** · `world.glass-fracture`

Check the live glass callbacks and resulting collision. A visual shard effect need not open the path.

- **JK2SP** · applies · Activate glass shattering from damage or direct use. `game/g_breakable.cpp:SP_func_glass`, `game/g_breakable.cpp:funcGlassDie`, `game/g_breakable.cpp:funcGlassUse`
- **JK2MP** · applies · Initialize breakable glass and trigger the active fracture path. Legacy death callback reachability requires separate verification. `game/g_mover.c:GlassDie`, `game/g_mover.c:GlassUse`, `game/g_mover.c:SP_func_glass`
- **JK3SP** · applies · Activate glass shattering from damage or direct use. `game/g_breakable.cpp:SP_func_glass`, `game/g_breakable.cpp:funcGlassDie`, `game/g_breakable.cpp:funcGlassUse`
- **JK3MP** · applies · Initialize breakable glass and trigger the active fracture path. Legacy death callback reachability requires separate verification. `game/g_mover.c:GlassDie`, `game/g_mover.c:GlassUse`, `game/g_mover.c:SP_func_glass`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-goodie-key-use

**Account for the goodie key removal helper** · `world.goodie-key-use` → `world.goodie-unlock`

Join world.goodie-unlock. The mover tests the key and changes inventory directly. A definition for Take does not prove a second consumption.

- **JK2SP** · applies · Remove the consumed goodie key from player inventory separately from the grant. `game/g_inventory.cpp:INV_GoodieKeyTake`
- **JK2MP** · excluded · This decision covers campaign goodie-key inventory on authored movers.
- **JK3SP** · applies · Remove the consumed goodie key from player inventory separately from the grant. `game/g_inventory.cpp:INV_GoodieKeyTake`
- **JK3MP** · excluded · This decision covers campaign goodie-key inventory on authored movers.

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope world-gravity-target

**Change gravity on activation** · `world.gravity-target`

Compare target-defined gravity and subsequent player movement independently from engine gravity initialization.

- **JK2SP** · applies · Change gravity from a map interaction. `game/g_target.cpp:SP_target_gravity_change`, `game/g_target.cpp:target_gravity_change_use`
- **JK2MP** · excluded · SP_worldspawn sets g_gravity during map startup. No use target later changes the activator or global gravity.
- **JK3SP** · applies · Change gravity from a map interaction. `game/g_target.cpp:SP_target_gravity_change`, `game/g_target.cpp:target_gravity_change_use`
- **JK3MP** · excluded · SET_GRAVITY reaches Q3_SetGravity on the script recipient. It does not apply the target_gravity_change activator or global-use branch.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-health-station

**Supply health through a recharge station** · `world.health-station`

Check transfer limits separately from shield and ammunition stations. Compare settings and use callbacks independently.

- **JK2SP** · applies · Start and stop health transfer while a player uses a station. Select health station settings before first use. `game/g_misc.cpp:health_shutdown`, `game/g_misc.cpp:health_think`, `game/g_misc.cpp:health_use`, `game/g_misc_model.cpp:HealthStationSettings`
- **JK2MP** · applies · Start and stop health transfer while a player uses a station. `game/g_misc.c:EnergyHealthStationSettings`, `game/g_misc.c:SP_misc_model_health_power_converter`, `game/g_misc.c:health_power_converter_use`
- **JK3SP** · applies · Start and stop health transfer while a player uses a station. Select health station settings before first use. `game/g_misc.cpp:health_shutdown`, `game/g_misc.cpp:health_think`, `game/g_misc.cpp:health_use`, `game/g_misc_model.cpp:HealthStationSettings`
- **JK3MP** · applies · Start and stop health transfer while a player uses a station. `game/g_misc.c:EnergyHealthStationSettings`, `game/g_misc.c:SP_misc_model_health_power_converter`, `game/g_misc.c:health_power_converter_use`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-holocron

**Release and respawn world Holocrons** · `world.holocron`

The physical item can return to play independently of modes.holocron granting its holder a power.

- **JK2SP** · excluded · This is the multiplayer Holocron match item lifecycle.
- **JK2MP** · applies · Handle Holocron touch, release and respawn independently of ordinary pickups. `game/g_misc.c:HolocronPopOut`, `game/g_misc.c:HolocronRespawn`, `game/g_misc.c:HolocronThink`, `game/g_misc.c:HolocronTouch`, `game/g_misc.c:SP_misc_holocron`
- **JK3SP** · excluded · This is the multiplayer Holocron match item lifecycle.
- **JK3MP** · applies · Handle Holocron touch, release and respawn independently of ordinary pickups. `game/g_misc.c:HolocronPopOut`, `game/g_misc.c:HolocronRespawn`, `game/g_misc.c:HolocronThink`, `game/g_misc.c:HolocronTouch`, `game/g_misc.c:SP_misc_holocron`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-hull-clearance

**Find clearance for a requested hull** · `world.hull-clearance`

Check adjustment and failed placement without treating a successful trace as a telefrag decision.

- **JK2SP** · applies · Overlap and teleport checks adjust placement or reject an obstructed hull. `game/g_utils.cpp:G_CheckInSolid`, `game/g_utils.cpp:G_ExpandPointToBBox`
- **JK2MP** · excluded · TeleportPlayer copies the destination and raises it by one before G_KillBox. SpotWouldTelefrag screens spawn occupancy, without hull expansion or corrective in-solid placement.
- **JK3SP** · applies · Overlap and teleport checks adjust placement or reject an obstructed hull. `game/g_utils.cpp:G_CheckInSolid`, `game/g_utils.cpp:G_CheckInSolidTeleport`, `game/g_utils.cpp:G_ExpandPointToBBox`
- **JK3MP** · applies · Overlap and teleport checks adjust placement or reject an obstructed hull. `game/g_utils.c:G_CheckInSolid`, `game/g_utils.c:G_ExpandPointToBBox`

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope world-hurt-trigger

**Gate repeated damage from a hurt volume** · `world.hurt-trigger`

Touch cooldown, toggling and rearming determine whether damage is requested at all.

- **JK2SP** · applies · Apply periodic touch damage and manage enable and reset timing. `game/g_trigger.cpp:SP_trigger_hurt`, `game/g_trigger.cpp:hurt_touch`, `game/g_trigger.cpp:hurt_use`, `game/g_trigger.cpp:trigger_hurt_reset`
- **JK2MP** · applies · Apply periodic touch damage and manage enable and reset timing. `game/g_trigger.c:SP_trigger_hurt`, `game/g_trigger.c:hurt_use`
- **JK3SP** · applies · Apply periodic touch damage and manage enable and reset timing. `game/g_trigger.cpp:SP_trigger_hurt`, `game/g_trigger.cpp:hurt_touch`, `game/g_trigger.cpp:hurt_use`, `game/g_trigger.cpp:trigger_hurt_reset`
- **JK3MP** · applies · Apply periodic touch damage and manage enable and reset timing. `game/g_trigger.c:SP_trigger_hurt`, `game/g_trigger.c:hurt_use`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-hyperspace

**Start ship hyperspace transit** · `world.hyperspace`

Map-side entry and destination selection precede vehicle movement and rendering.

- **JK2SP** · excluded · The prediction hyperspace flag marks trigger_teleport contact for rendering. There is no ship transit owner, second destination or vehicle warp timer.
- **JK2MP** · excluded · The prediction hyperspace flag marks trigger_teleport contact for rendering. There is no ship transit owner, second destination or vehicle warp timer.
- **JK3SP** · excluded · FighterNPC reads hyperSpaceTime but the campaign trigger table supplies no hyperspace_touch initializer. The ship boundary and space triggers have other purposes.
- **JK3MP** · applies · Trigger ship transit on entering hyperspace. `game/g_trigger.c:SP_trigger_hyperspace`, `game/g_trigger.c:hyperspace_touch`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-ion-cannon

**Control an ion cannon through use and death** · `world.ion-cannon`

Check whether a lethal hit cancels the next scheduled shot before comparing projectile behavior.

- **JK2SP** · applies · Toggle ion cannon firing and process destruction. `game/g_turret.cpp:SP_misc_ion_cannon`, `game/g_turret.cpp:ion_cannon_die`, `game/g_turret.cpp:ion_cannon_think`, `game/g_turret.cpp:ion_cannon_use`
- **JK2MP** · excluded · MP emplaced guns fire through operator commands. No ion-cannon target use, scheduled shot or cannon-specific death sequence is installed.
- **JK3SP** · applies · Toggle ion cannon firing and process destruction. `game/g_turret.cpp:SP_misc_ion_cannon`, `game/g_turret.cpp:ion_cannon_die`, `game/g_turret.cpp:ion_cannon_think`, `game/g_turret.cpp:ion_cannon_use`
- **JK3MP** · excluded · MP emplaced guns fire through operator commands. No ion-cannon target use, scheduled shot or cannon-specific death sequence is installed.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope world-laser

**Toggle and trace an active target laser** · `world.laser`

Compare obstruction handling during a sustained beam with jkxFixedBeam::Think. Emission timing stays under world.beam.

- **JK2SP** · applies · Toggle a continuous laser and evaluate target or obstruction each think. `game/g_target.cpp:SP_target_laser`, `game/g_target.cpp:target_laser_off`, `game/g_target.cpp:target_laser_on`, `game/g_target.cpp:target_laser_start`, `game/g_target.cpp:target_laser_think`, `game/g_target.cpp:target_laser_use`
- **JK2MP** · applies · Toggle a continuous laser and evaluate target or obstruction each think. `game/g_target.c:SP_target_laser`, `game/g_target.c:target_laser_off`, `game/g_target.c:target_laser_on`, `game/g_target.c:target_laser_start`, `game/g_target.c:target_laser_think`, `game/g_target.c:target_laser_use`
- **JK3SP** · applies · Toggle a continuous laser and evaluate target or obstruction each think. `game/g_target.cpp:SP_target_laser`, `game/g_target.cpp:target_laser_off`, `game/g_target.cpp:target_laser_on`, `game/g_target.cpp:target_laser_start`, `game/g_target.cpp:target_laser_think`, `game/g_target.cpp:target_laser_use`
- **JK3MP** · applies · Toggle a continuous laser and evaluate target or obstruction each think. `game/g_target.c:SP_target_laser`, `game/g_target.c:target_laser_off`, `game/g_target.c:target_laser_on`, `game/g_target.c:target_laser_start`, `game/g_target.c:target_laser_think`, `game/g_target.c:target_laser_use`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-laser-arm

**Start a laser arm and schedule its shots** · `world.laser-arm`

Follow arm activation to its firing loop separately from generic beam tracing.

- **JK2SP** · applies · Initialize and fire the activated laser arm. `game/g_turret.cpp:SP_laser_arm`, `game/g_turret.cpp:laser_arm_fire`, `game/g_turret.cpp:laser_arm_start`, `game/g_turret.cpp:laser_arm_use`
- **JK2MP** · excluded · target_laser_start schedules a beam. Neither MP target_laser owns a moving arm or the staged head-fire sequence.
- **JK3SP** · applies · Initialize and fire the activated laser arm. `game/g_turret.cpp:SP_laser_arm`, `game/g_turret.cpp:laser_arm_fire`, `game/g_turret.cpp:laser_arm_start`, `game/g_turret.cpp:laser_arm_use`
- **JK3MP** · excluded · target_laser_start schedules a beam. Neither MP target_laser owns a moving arm or the staged head-fire sequence.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope world-level-defaults

**Apply worldspawn defaults before class dispatch** · `world.level-defaults`

Follow level population in Game_local.cpp. Individual class selection cannot establish title, gravity or other map defaults.

- **JK2SP** · applies · worldspawn establishes map-wide values at level startup before individual class resolution. `game/g_spawn.cpp:SP_worldspawn`
- **JK2MP** · applies · worldspawn establishes map-wide values at level startup before individual class resolution. `game/g_spawn.c:SP_worldspawn`
- **JK3SP** · applies · worldspawn establishes map-wide values at level startup before individual class resolution. `game/g_spawn.cpp:SP_worldspawn`
- **JK3MP** · applies · worldspawn establishes map-wide values at level startup before individual class resolution. `game/g_spawn.c:SP_worldspawn`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-light-owner

**Bind a dynamic light to its named owner** · `world.light-owner`

Check the deferred lookup after other entities exist. World light switching needs no attachment.

- **JK2SP** · applies · Resolve an ownername for misc_dlight on the scheduled link think. Ordinary named light activation has no such owner requirement. `game/g_misc.cpp:misc_dlight_think`
- **JK2MP** · excluded · SP_light frees the entity before it could resolve an owner. There is no ownername lookup or follow think.
- **JK3SP** · applies · Resolve an ownername for misc_dlight on the scheduled link think. Ordinary named light activation has no such owner requirement. `game/g_misc.cpp:misc_dlight_think`
- **JK3MP** · excluded · The named light binds a style to a use callback. There is no deferred owner lookup and relink to the moving origin.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-light-switch

**Switch named light styles** · `world.light-switch`

Verify the style index before comparing native light activation. Keep unused static light disposal separate.

- **JK2SP** · applies · Named lights accept activation to change a registered style. Unnamed lights are removed at spawn, independently of client style evaluation. `game/g_misc.cpp:SP_light`, `game/g_misc.cpp:misc_dlight_use`, `game/g_misc.cpp:misc_lightstyle_set`
- **JK2MP** · excluded · JK2MP SP_light frees the entity at spawn, leaving no named style switch.
- **JK3SP** · applies · Named lights accept activation to change a registered style. Unnamed lights are removed at spawn, independently of client style evaluation. `game/g_misc.cpp:SP_light`, `game/g_misc.cpp:misc_dlight_use`, `game/g_misc.cpp:misc_lightstyle_set`
- **JK3MP** · applies · Named lights accept activation to change a registered style. Unnamed lights are removed at spawn, independently of client style evaluation. `game/g_misc.c:SP_light`, `game/g_misc.c:misc_dlight_use`, `game/g_misc.c:misc_lightstyle_set`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-lightning-strike

**Schedule environmental lightning strikes** · `world.lightning-strike`

Damage comes from a timed map hazard independently of Force Lightning input.

- **JK2SP** · excluded · The campaigns can play visual storm effects through FX. Neither populates a trigger with a timed, toggleable Do_Strike damage callback.
- **JK2MP** · excluded · ForceShootLightning is a player attack, and trigger_hurt handles contact damage. Neither schedules a random storm strike inside an authored volume.
- **JK3SP** · excluded · The campaigns can play visual storm effects through FX. Neither populates a trigger with a timed, toggleable Do_Strike damage callback.
- **JK3MP** · applies · Schedule and toggle damaging environmental lightning. `game/g_trigger.c:Do_Strike`, `game/g_trigger.c:SP_trigger_lightningstrike`, `game/g_trigger.c:Think_Strike`, `game/g_trigger.c:Use_Strike`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-map-shooter

**Launch projectiles from activated map shooters** · `world.map-shooter`

Follow delayed aim resolution and weapon choice before matching projectile launch.

- **JK2SP** · applies · Initialize map shooters and launch selected projectiles on use. `game/g_misc.cpp:InitShooter`, `game/g_misc.cpp:SP_shooter_plasma`, `game/g_misc.cpp:Use_Shooter`
- **JK2MP** · applies · Initialize map shooters and launch selected projectiles on use. `game/g_misc.c:InitShooter`, `game/g_misc.c:InitShooter_Finish`, `game/g_misc.c:SP_shooter_blaster`, `game/g_misc.c:Use_Shooter`
- **JK3SP** · applies · Initialize map shooters and launch selected projectiles on use. `game/g_misc.cpp:InitShooter`, `game/g_misc.cpp:SP_shooter_plasma`, `game/g_misc.cpp:Use_Shooter`
- **JK3MP** · applies · Initialize map shooters and launch selected projectiles on use. `game/g_misc.c:InitShooter`, `game/g_misc.c:InitShooter_Finish`, `game/g_misc.c:SP_shooter_blaster`, `game/g_misc.c:Use_Shooter`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-map-turret

**Acquire and fire from a map turret** · `world.map-turret`

Trace the installed head and base separately from a deployed sentry. Compare a34de17f2 before joining destruction.

- **JK2SP** · applies · Link base and head, track targets and change turret power or pain state. `game/g_turret.cpp:SP_misc_ns_turret`, `game/g_turret.cpp:SP_misc_turret`, `game/g_turret.cpp:finish_spawning_turret`, `game/g_turret.cpp:turret_base_think`, `game/g_turret.cpp:turret_base_use`, `game/g_turret.cpp:turret_head_think`, `game/g_turret.cpp:turret_turnoff`
- **JK2MP** · excluded · SP_PAS assigns pas_think to the item-deployed sentry. SP_emplaced_gun is operator-controlled. Neither is the map turret base and autonomous head.
- **JK3SP** · applies · Link base and head, track targets and change turret power or pain state. `game/g_turret.cpp:SP_misc_ns_turret`, `game/g_turret.cpp:SP_misc_turret`, `game/g_turret.cpp:TurboLaser_SetBoneAnim`, `game/g_turret.cpp:finish_spawning_turret`, `game/g_turret.cpp:turret_SetBoneAngles`, `game/g_turret.cpp:turret_base_think`, `game/g_turret.cpp:turret_base_use`, `game/g_turret.cpp:turret_head_think`, `game/g_turret.cpp:turret_set_models`, `game/g_turret.cpp:turret_turnoff`
- **JK3MP** · applies · Link base and head, track targets and change turret power or pain state. `game/g_turret.c:SP_misc_turret`, `game/g_turret.c:TurretBasePain`, `game/g_turret.c:bottom_die`, `game/g_turret.c:turret_base_spawn_top`, `game/g_turret.c:turret_base_think`, `game/g_turret.c:turret_base_use`, `game/g_turret.c:turret_head_think`, `game/g_turret.c:turret_sleep`, `game/g_turret.c:turret_turnoff`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope world-marker-expiry

**Expire temporary origin markers** · `world.marker-expiry`

The converter can resolve info_null before runtime. Compare deferred origin lookup against direct disposal.

- **JK2SP** · applies · info_null retains an SP origin until deferred removal. Academy can explicitly request immediate removal. `game/g_misc.cpp:SP_info_null`
- **JK2MP** · excluded · The MP spawners discard info_null without preserving the campaign lookup interval.
- **JK3SP** · applies · info_null retains an SP origin until deferred removal. Academy can explicitly request immediate removal. `game/g_misc.cpp:SP_info_null`
- **JK3MP** · excluded · The MP spawners discard info_null without preserving the campaign lookup interval.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-model-throw

**Throw a model toward target four** · `world.model-throw`

Verify the fourth target slot and throw timing separately from random target selection.

- **JK2SP** · excluded · misc_model_use supports breakage and use while camera target4 identifies an output. It does not bind throwtarget and launch the model.
- **JK2MP** · excluded · The MP target_push path changes player velocity. JK2MP frees misc_model at spawn and JK3MP leaves breakable model use unbound, so neither throws a model toward target4.
- **JK3SP** · applies · Aim a scripted model throw at the fourth target. `game/g_breakable.cpp:misc_model_throw_at_target4`
- **JK3MP** · excluded · The MP target_push path changes player velocity. JK2MP frees misc_model at spawn and JK3MP leaves breakable model use unbound, so neither throws a model toward target4.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-model-toggle

**Consume a model switch and fire its outputs** · `world.model-toggle`

Replacement and target propagation share a use edge. Test repeated use after the alternate model is selected.

- **JK2SP** · applies · Use consumes the model switch, swaps to the secondary model, conditionally fires targets and disables further use. Swap displayed models during scripted activation. `game/g_misc.cpp:misc_model_useup`, `game/g_misc.cpp:switch_models`
- **JK2MP** · excluded · SP_misc_model discards the entity. Brush breakable debris is separate from changing a used model and forwarding its outputs.
- **JK3SP** · applies · Use consumes the model switch, swaps to the secondary model, conditionally fires targets and disables further use. Swap displayed models during scripted activation. `game/g_misc.cpp:misc_model_useup`, `game/g_misc.cpp:switch_models`
- **JK3MP** · excluded · misc_model_breakable_init stores the primary model and contents but explicitly leaves use unimplemented. No alternate-use model switch is bound.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-mover-push

**Carry pushed entities or roll back the mover team** · `world.mover-push`

Observe both carried objects and the master on obstruction before attributing the result to native physics.

- **JK2SP** · applies · Transform carried entities and roll back failed team movement on obstruction. `game/g_mover.cpp:G_MoverPush`, `game/g_mover.cpp:G_MoverTeam`, `game/g_mover.cpp:G_TestEntityPosition`, `game/g_mover.cpp:G_TryPushingEntity`
- **JK2MP** · applies · Transform carried entities and roll back failed team movement on obstruction. `game/g_mover.c:G_CreateRotationMatrix`, `game/g_mover.c:G_MoverPush`, `game/g_mover.c:G_MoverTeam`, `game/g_mover.c:G_RotatePoint`, `game/g_mover.c:G_TestEntityPosition`, `game/g_mover.c:G_TransposeMatrix`, `game/g_mover.c:G_TryPushingEntity`
- **JK3SP** · applies · Transform carried entities and roll back failed team movement on obstruction. `game/g_mover.cpp:G_MoverPush`, `game/g_mover.cpp:G_MoverTeam`, `game/g_mover.cpp:G_TestEntityPosition`, `game/g_mover.cpp:G_TryPushingEntity`
- **JK3MP** · applies · Transform carried entities and roll back failed team movement on obstruction. `game/g_mover.c:G_CreateRotationMatrix`, `game/g_mover.c:G_MoverPush`, `game/g_mover.c:G_MoverTeam`, `game/g_mover.c:G_RotatePoint`, `game/g_mover.c:G_TestEntityPosition`, `game/g_mover.c:G_TransposeMatrix`, `game/g_mover.c:G_TryPushingEntity`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-mover-start

**Begin a delayed mover trajectory** · `world.mover-start`

Check the transition from pending motion to active trajectory independently of the triggering input.

- **JK2SP** · applies · Switch a delayed mover to active travel and choose its trajectory mode. `game/g_mover.cpp:Think_BeginMoving`
- **JK2MP** · applies · Switch a delayed mover to active travel and choose its trajectory mode. `game/g_mover.c:Think_BeginMoving`
- **JK3SP** · applies · Switch a delayed mover to active travel and choose its trajectory mode. `game/g_mover.cpp:Think_BeginMoving`
- **JK3MP** · applies · Switch a delayed mover to active travel and choose its trajectory mode. `game/g_mover.c:Think_BeginMoving`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-mover-team-sync

**Synchronize linked mover trajectories** · `world.mover-team-sync`

Compare phase copying with idMover_Binary::SetMoverState. Team discovery alone supplies no movement phase.

- **JK2SP** · applies · Initialize mover trajectory and synchronize linked members with the master state. `game/g_mover.cpp:InitMoverTrData`, `game/g_mover.cpp:Think_MatchTeam`
- **JK2MP** · applies · Initialize mover trajectory and synchronize linked members with the master state. `game/g_mover.c:Think_MatchTeam`
- **JK3SP** · applies · Initialize mover trajectory and synchronize linked members with the master state. `game/g_mover.cpp:InitMoverTrData`, `game/g_mover.cpp:Think_MatchTeam`
- **JK3MP** · applies · Initialize mover trajectory and synchronize linked members with the master state. `game/g_mover.c:InitMoverTrData`, `game/g_mover.c:Think_MatchTeam`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-mover-teams

**Assign mover masters and team chains** · `world.mover-teams`

Follow map setup before motion. A target name alone does not determine the master or slave order.

- **JK2SP** · applies · Level setup chains same-team movers and assigns their master before coordinated movement. `game/g_main.cpp:G_FindTeams`
- **JK2MP** · applies · Level setup chains same-team movers and assigns their master before coordinated movement. `game/g_main.c:G_FindTeams`
- **JK3SP** · applies · Level setup chains same-team movers and assigns their master before coordinated movement. `game/g_main.cpp:G_FindTeams`
- **JK3MP** · applies · Level setup chains same-team movers and assigns their master before coordinated movement. `game/g_main.c:G_FindTeams`

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope world-nav-markers

**Size and orient navigation goal markers** · `world.nav-markers`

Check authored radius and goal bounds before AAS routing. Route selection consumes those data separately.

- **JK2SP** · applies · Configure waypoint radius, direction and goal size from spawn class. `game/g_nav.cpp:SP_waypoint`, `game/g_nav.cpp:SP_waypoint_navgoal`, `game/g_nav.cpp:SP_waypoint_navgoal_1`, `game/g_nav.cpp:SP_waypoint_navgoal_2`, `game/g_nav.cpp:SP_waypoint_navgoal_4`, `game/g_nav.cpp:SP_waypoint_navgoal_8`, `game/g_nav.cpp:SP_waypoint_small`, `game/g_nav.cpp:waypoint_getRadius`, `game/g_nav.cpp:waypoint_testDirection`
- **JK2MP** · excluded · ai_wpnav loads bot waypoint arrays and SP_item_botroam marks item goals. Neither creates server waypoint_navgoal hulls or probes radii for NPC paths.
- **JK3SP** · applies · Configure waypoint radius, direction and goal size from spawn class. `game/g_nav.cpp:SP_waypoint`, `game/g_nav.cpp:SP_waypoint_navgoal`, `game/g_nav.cpp:SP_waypoint_small`, `game/g_nav.cpp:waypoint_getRadius`, `game/g_nav.cpp:waypoint_testDirection`
- **JK3MP** · applies · Configure waypoint radius, direction and goal size from spawn class. `game/g_nav.c:SP_waypoint`, `game/g_nav.c:SP_waypoint_navgoal`, `game/g_nav.c:SP_waypoint_navgoal_1`, `game/g_nav.c:SP_waypoint_navgoal_2`, `game/g_nav.c:SP_waypoint_navgoal_4`, `game/g_nav.c:SP_waypoint_navgoal_8`, `game/g_nav.c:SP_waypoint_small`, `game/g_nav.c:waypoint_getRadius`, `game/g_nav.c:waypoint_testDirection`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope world-origin-marker

**Retain origins for later target lookup** · `world.origin-marker`

Reference markers must survive lookup. Contrast with the disposal deadline for info_null.

- **JK2SP** · applies · info_notnull and camp markers retain an origin for later map references. Retain target_position as an authored destination origin. `game/g_misc.cpp:SP_info_notnull`, `game/g_target.cpp:SP_target_position`
- **JK2MP** · applies · info_notnull and camp markers retain an origin for later map references. Retain target_position as an authored destination origin. `game/g_misc.c:SP_info_camp`, `game/g_misc.c:SP_info_notnull`, `game/g_target.c:SP_target_position`
- **JK3SP** · applies · info_notnull and camp markers retain an origin for later map references. Retain target_position as an authored destination origin. `game/g_misc.cpp:SP_info_notnull`, `game/g_target.cpp:SP_target_position`
- **JK3MP** · applies · info_notnull and camp markers retain an origin for later map references. Retain target_position as an authored destination origin. `game/g_misc.c:SP_info_camp`, `game/g_misc.c:SP_info_notnull`, `game/g_target.c:SP_target_position`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-panel-turret

**Run an activated panel turret** · `world.panel-turret`

A panel schedules its attack differently from the map turret's head and base pairing.

- **JK2SP** · applies · Activate the panel turret and schedule shots until destruction. `game/g_turret.cpp:SP_misc_panel_turret`, `game/g_turret.cpp:misc_panel_turret_die`, `game/g_turret.cpp:panel_turret_shoot`, `game/g_turret.cpp:panel_turret_think`, `game/g_turret.cpp:panel_turret_use`
- **JK2MP** · excluded · Deployed sentry auto-aim and the emplaced gun use path have no panel activation, panel shooting schedule or panel-specific death callback.
- **JK3SP** · applies · Activate the panel turret and schedule shots until destruction. `game/g_turret.cpp:SP_misc_panel_turret`, `game/g_turret.cpp:misc_panel_turret_die`, `game/g_turret.cpp:panel_turret_shoot`, `game/g_turret.cpp:panel_turret_think`, `game/g_turret.cpp:panel_turret_use`
- **JK3MP** · excluded · Deployed sentry auto-aim and the emplaced gun use path have no panel activation, panel shooting schedule or panel-specific death callback.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope world-pendulum

**Select pendulum period and initial phase** · `world.pendulum`

Use brush dimensions and world gravity as inputs when comparing native angular motion.

- **JK2SP** · applies · Initialize pendulum trajectory and swing period. `game/g_mover.cpp:SP_func_pendulum`
- **JK2MP** · applies · Initialize pendulum trajectory and swing period. `game/g_mover.c:SP_func_pendulum`
- **JK3SP** · applies · Initialize pendulum trajectory and swing period. `game/g_mover.cpp:SP_func_pendulum`
- **JK3MP** · applies · Initialize pendulum trajectory and swing period. `game/g_mover.c:SP_func_pendulum`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-planted-bomb

**Arm a planted model bomb on use** · `world.planted-bomb`

Map activation supplies the explosion request independently of thrown weapons or timed fallers.

- **JK2SP** · excluded · The campaign can activate a map trip mine, but its surface trace and trip sensor do not implement a planted model bomb armed through use.
- **JK2MP** · excluded · The MP detpack belongs to the player weapon path. Neither map spawn table binds bomb_planted_use to an authored model.
- **JK3SP** · applies · Activate the authored planted explosive. `game/g_misc.cpp:SP_misc_model_bomb_planted`, `game/g_misc.cpp:bomb_planted_use`
- **JK3MP** · excluded · The MP detpack belongs to the player weapon path. Neither map spawn table binds bomb_planted_use to an authored model.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-platform

**Raise and hold platforms on contact** · `world.platform`

Differentiate bottom trigger entry and top occupancy from binary mover wait and reversal.

- **JK2SP** · applies · Use edge and center triggers to raise or hold a platform. `game/g_mover.cpp:SP_func_plat`, `game/g_mover.cpp:SpawnPlatTrigger`, `game/g_mover.cpp:Touch_Plat`, `game/g_mover.cpp:Touch_PlatCenterTrigger`
- **JK2MP** · applies · Use edge and center triggers to raise or hold a platform. `game/g_mover.c:SP_func_plat`, `game/g_mover.c:SpawnPlatTrigger`, `game/g_mover.c:Touch_Plat`, `game/g_mover.c:Touch_PlatCenterTrigger`
- **JK3SP** · applies · Use edge and center triggers to raise or hold a platform. `game/g_mover.cpp:SP_func_plat`, `game/g_mover.cpp:SpawnPlatTrigger`, `game/g_mover.cpp:Touch_Plat`, `game/g_mover.cpp:Touch_PlatCenterTrigger`
- **JK3MP** · applies · Use edge and center triggers to raise or hold a platform. `game/g_mover.c:SP_func_plat`, `game/g_mover.c:SpawnPlatTrigger`, `game/g_mover.c:Touch_Plat`, `game/g_mover.c:Touch_PlatCenterTrigger`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-player-use-gate

**Change direct player usability by script** · `world.player-use-gate`

A player-use gate can change while scripted activation remains available.

- **JK2SP** · applies · SET_PLAYER_USABLE changes whether direct player interaction is allowed. `game/Q3_Interface.cpp:Q3_SetPlayerUsable`
- **JK2MP** · excluded · SP_func_usable grants SVF_PLAYER_USABLE. The flag 8 cooldown suppresses the use callback itself until func_usable_think. There is no independent script switch for player access.
- **JK3SP** · applies · SET_PLAYER_USABLE changes whether direct player interaction is allowed. `game/Q3_Interface.cpp:Q3_SetPlayerUsable`
- **JK3MP** · applies · SET_PLAYER_USABLE changes whether direct player interaction is allowed. `game/g_ICARUScb.c:Q3_SetPlayerUsable`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope world-portable-use

**Handle player use of a deployed sentry** · `world.portable-use`

Check owner interaction after deployment independently of sentry targeting.

- **JK2SP** · applies · Respond to direct use of a deployed portable sentry. `game/g_turret.cpp:pas_use`
- **JK2MP** · excluded · SP_PAS installs pas_think and turret_die. ItemUse_Sentry deploys it, without a pas_use callback to stop and resume the sentry on direct use.
- **JK3SP** · applies · Respond to direct use of a deployed portable sentry. `game/g_turret.cpp:pas_use`
- **JK3MP** · excluded · SP_PAS installs pas_think and turret_die. ItemUse_Sentry deploys it, without a pas_use callback to stop and resume the sentry on direct use.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope world-portal-camera

**Link a portal surface to its remote camera** · `world.portal-camera`

Trace camera cycling and fallback orientation before matching a rendered portal.

- **JK2SP** · applies · Resolve portal endpoints and select or cycle the viewed camera. `game/g_misc.cpp:SP_misc_portal_camera`, `game/g_misc.cpp:SP_misc_portal_surface`, `game/g_misc.cpp:camera_aim`, `game/g_misc.cpp:cycleCamera`, `game/g_misc.cpp:locateCamera`, `game/g_misc.cpp:misc_portal_use`, `game/g_misc.cpp:setCamera`
- **JK2MP** · applies · Resolve portal endpoints and select or cycle the viewed camera. `game/g_misc.c:SP_misc_portal_camera`, `game/g_misc.c:SP_misc_portal_surface`, `game/g_misc.c:locateCamera`
- **JK3SP** · applies · Resolve portal endpoints and select or cycle the viewed camera. `game/g_misc.cpp:SP_misc_portal_camera`, `game/g_misc.cpp:SP_misc_portal_surface`, `game/g_misc.cpp:camera_aim`, `game/g_misc.cpp:cycleCamera`, `game/g_misc.cpp:locateCamera`, `game/g_misc.cpp:misc_portal_use`, `game/g_misc.cpp:setCamera`
- **JK3MP** · applies · Resolve portal endpoints and select or cycle the viewed camera. `game/g_misc.c:SP_misc_portal_camera`, `game/g_misc.c:SP_misc_portal_surface`, `game/g_misc.c:locateCamera`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-rail-lock

**Reserve and release the center rail lane** · `world.rail-lock`

Compare reservation lifetime separately from testing track cells or scheduling the next vehicle.

- **JK2SP** · excluded · Path corners drive func_train along its route. Outcast does not maintain a shared center-lane lock between trains.
- **JK2MP** · excluded · Path corners drive func_train along its route. Outcast does not maintain a shared center-lane lock between trains.
- **JK3SP** · applies · Reserve or release the central corridor independently of vehicle spawn timing. `game/g_rail.cpp:Rail_LockCenterOfTrack`, `game/g_rail.cpp:Rail_UnLockCenterOfTrack`
- **JK3MP** · excluded · The server updates independent train paths and piloted vehicles. Neither owns the Academy campaign rail lane reservation state.

Discovery evidence in [retail first encounters](jkx-systems-source-inventory.md#retail-first-encounters).

### Scope world-rail-occupancy

**Select unoccupied cells for rail traffic** · `world.rail-occupancy`

Track-cell insertion affects later choices even if the passing sound is suppressed.

- **JK2SP** · excluded · Think_SetupTrainTargets follows authored path corners. No grid of occupied rail cells gates insertion of another vehicle.
- **JK2MP** · excluded · Think_SetupTrainTargets follows authored path corners. No grid of occupied rail cells gates insertion of another vehicle.
- **JK3SP** · applies · Quantize positions into rail cells, test candidate occupancy and insert movers while advancing track traffic. `game/g_rail.cpp:CRailTrack::InsertMoverInCells`, `game/g_rail.cpp:CRailTrack::RandomizeTestCols`, `game/g_rail.cpp:CRailTrack::TestMoverInCells`, `game/g_rail.cpp:CRailTrack::Update`, `game/g_rail.cpp:SnapFloatToGrid`, `game/g_rail.cpp:SnapVectorToGrid`
- **JK3MP** · excluded · Vehicle Update dispatches vehicle motion. It does not insert traffic into shared track cells, and the MP train path follows fixed corners.

Discovery evidence in [retail first encounters](jkx-systems-source-inventory.md#retail-first-encounters).

### Scope world-random-map-spawn

**Spawn additional entities during random map generation** · `world.random-map-spawn`

Compare this late population path with the ordinary rvInstance startup call. Generated entities have independent source data.

- **JK2SP** · excluded · G_SpawnEntitiesFromString populates the authored level. Later G_Spawn calls allocate entities directly, without a game export accepting procedurally generated entity strings.
- **JK2MP** · excluded · G_SpawnEntitiesFromString populates the authored level. Later G_Spawn calls allocate entities directly, without a game export accepting procedurally generated entity strings.
- **JK3SP** · applies · Random mission generation sends additional entity strings through spawn dispatch after ordinary map setup. `game/g_main.cpp:G_GameSpawnRMGEntity`
- **JK3MP** · applies · Random mission generation sends additional entity strings through spawn dispatch after ordinary map setup. `game/g_main.c:G_SpawnRMGEntity`

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope world-random-target

**Choose a random named target** · `world.random-target`

A single selected target can differ from activating all matches. Check missing names and duplicate candidates.

- **JK2SP** · applies · Randomly select among linked target recipients. Choose among matching target names and handle missing destinations before entity-specific activation. `game/g_target.cpp:SP_target_random`, `game/g_target.cpp:target_random_use`, `game/g_utils.cpp:G_PickTarget`
- **JK2MP** · applies · Choose among matching target names and handle missing destinations before entity-specific activation. `game/g_utils.c:G_PickTarget`
- **JK3SP** · applies · Randomly select among linked target recipients. Choose among matching target names and handle missing destinations before entity-specific activation. `game/g_target.cpp:SP_target_random`, `game/g_target.cpp:target_random_use`, `game/g_utils.cpp:G_PickTarget`
- **JK3MP** · applies · Randomly select among linked target recipients. Choose among matching target names and handle missing destinations before entity-specific activation. `game/g_target.c:SP_target_random`, `game/g_target.c:target_random_use`, `game/g_utils.c:G_PickTarget`

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle), [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-replicator

**Create and remove replicator pickups on demand** · `world.replicator`

Follow item replacement after use separately from an ordinary map item's respawn.

- **JK2SP** · applies · Instantiate and remove replicated pickups on demand. `game/g_misc.cpp:SP_misc_replicator_item`, `game/g_misc.cpp:misc_replicator_item_finish_spawn`, `game/g_misc.cpp:misc_replicator_item_remove`, `game/g_misc.cpp:misc_replicator_item_spawn`
- **JK2MP** · excluded · Use_Target_Give invokes Touch_Item on an existing item. MP pickup respawn and target_give do not select, create and remove replicator stock on demand.
- **JK3SP** · applies · Instantiate and remove replicated pickups on demand. `game/g_misc.cpp:SP_misc_replicator_item`, `game/g_misc.cpp:misc_replicator_item_finish_spawn`, `game/g_misc.cpp:misc_replicator_item_remove`, `game/g_misc.cpp:misc_replicator_item_spawn`
- **JK3MP** · excluded · Use_Target_Give invokes Touch_Item on an existing item. MP pickup respawn and target_give do not select, create and remove replicator stock on demand.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-rotating

**Toggle rotation and react to brush contact** · `world.rotating`

Compare rotation stop and contact damage independently of pendulum reversals.

- **JK2SP** · applies · Toggle rotating brushes and resolve touch interaction. `game/g_mover.cpp:SP_func_rotating`, `game/g_mover.cpp:func_rotating_touch`, `game/g_mover.cpp:func_rotating_use`
- **JK2MP** · applies · Toggle rotating brushes and resolve touch interaction. `game/g_mover.c:SP_func_rotating`
- **JK3SP** · applies · Toggle rotating brushes and resolve touch interaction. `game/g_mover.cpp:SP_func_rotating`, `game/g_mover.cpp:func_rotating_touch`, `game/g_mover.cpp:func_rotating_use`
- **JK3MP** · applies · Toggle rotating brushes and resolve touch interaction. `game/g_mover.c:SP_func_rotating`, `game/g_mover.c:func_rotating_use`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-script-occupancy

**Reject occupied scripted placement or solid restoration** · `world.script-occupancy`

Academy MP g_ICARUScb.c calls SpotWouldTelefrag2 for MoveOwner and solidity changes. This corrects the former modes.start-occupancy association in the player inventory.

- **JK2SP** · applies · MoveOwner and Q3_SetSolid check a requested occupied position before making the entity solid. `game/g_client.cpp:SpotWouldTelefrag2`
- **JK2MP** · excluded · SpotWouldTelefrag tests spawn points and func_wait_return_solid handles a physical usable brush. Neither is an ICARUS teleport or forced-solid placement retry.
- **JK3SP** · applies · MoveOwner and Q3_SetSolid check a requested occupied position before making the entity solid. `game/g_client.cpp:SpotWouldTelefrag2`
- **JK3MP** · applies · ICARUS checks scripted relocation and deferred solidity for overlap. `game/g_client.c:SpotWouldTelefrag2`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope world-secret

**Record a newly found secret** · `world.secret`

Q3Convert.cpp recognizes target_secret. Verify one-shot activation and accounting separately from spawning the target.

- **JK2SP** · applies · Account for a newly discovered map secret. `game/g_target.cpp:SP_target_secret`, `game/g_target.cpp:target_secret_use`
- **JK2MP** · excluded · MP target_score awards match points. It does not update the campaign secretsFound count or send the secret-area notice.
- **JK3SP** · applies · Account for a newly discovered map secret. `game/g_target.cpp:SP_target_secret`, `game/g_target.cpp:target_secret_use`
- **JK3MP** · excluded · MP target_score awards match points. It does not update the campaign secretsFound count or send the secret-area notice.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-security-key-grant

**Store named keys on acquisition** · `world.security-key-grant`

A grant populates inventory without authorizing panel use. Check key identity and capacity before the later lookup.

- **JK2SP** · applies · Store a named security key for later use. The grant neither checks the target panel nor consumes a key. `game/g_inventory.cpp:INV_SecurityKeyGive`
- **JK2MP** · excluded · Campaign security key inventory is separate from objective carriers in multiplayer.
- **JK3SP** · applies · Store a named security key for later use. The grant neither checks the target panel nor consumes a key. `game/g_inventory.cpp:INV_SecurityKeyGive`
- **JK3MP** · excluded · Campaign security key inventory is separate from objective carriers in multiplayer.

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope world-security-panel

**Gate security panel activation and consume the named key** · `world.security-panel` → `world.security-key`

Both security_panel_use callbacks call INV_SecurityKeyTake after eligibility. Join world.security-key. Compare converted key bindings in 80f3f1475 and 3b4a04e52.

- **JK2SP** · applies · Gate access through a security panel interaction. `game/g_mover.cpp:SP_misc_security_panel`, `game/g_mover.cpp:security_panel_use`
- **JK2MP** · excluded · This is the campaign named-key panel contract.
- **JK3SP** · applies · Gate access through a security panel interaction. `game/g_mover.cpp:SP_misc_security_panel`, `game/g_mover.cpp:security_panel_use`
- **JK3MP** · excluded · This is the campaign named-key panel contract.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-server-shake

**Select recipients of a map camera shake** · `world.server-shake`

The target chooses an audience before presentation applies view displacement.

- **JK2SP** · excluded · ICARUS camera shake goes to CGCam_Shake in the local client. There is no target selecting local-area versus broadcast server event recipients.
- **JK2MP** · excluded · G_ScreenShake can broadcast an event from g_cmds, but no target exposes the globalshake choice to map authors. Event presentation is separate.
- **JK3SP** · excluded · ICARUS camera shake goes to CGCam_Shake in the local client. There is no target selecting local-area versus broadcast server event recipients.
- **JK3MP** · applies · Relay map screenshake to nearby or global clients from the target entity. `game/g_misc.c:SP_target_screenshake`, `game/g_misc.c:Use_Target_Screenshake`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-ship-boundary

**Redirect ships at a flight boundary** · `world.ship-boundary`

Observe enforced return and recovery separately from ordinary pilot steering.

- **JK2SP** · excluded · The Outcast trigger_push path launches an entrant. There is no piloted ship boundary that redirects a fighter toward a target for traveltime.
- **JK2MP** · excluded · The Outcast trigger_push path launches an entrant. There is no piloted ship boundary that redirects a fighter toward a target for traveltime.
- **JK3SP** · applies · Redirect ships at the authored flight boundary. `game/g_trigger.cpp:SP_trigger_shipboundary`, `game/g_trigger.cpp:shipboundary_touch`
- **JK3MP** · applies · Redirect ships at the authored flight boundary. `game/g_trigger.c:SP_trigger_shipboundary`, `game/g_trigger.c:shipboundary_think`, `game/g_trigger.c:shipboundary_touch`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-skeletal-model

**Initialize an animated skeletal world model** · `world.skeletal-model`

Model animation defaults at spawn precede any scripted change and differ from static model transforms.

- **JK2SP** · applies · Initialize Ghoul2 map models and their animation data separately from class lookup. `game/g_misc_model.cpp:SP_misc_model_ghoul`, `game/g_misc_model.cpp:SetMiscModelDefaults`, `game/g_misc_model.cpp:SetMiscModelModels`, `game/g_misc_model.cpp:set_MiscAnim`
- **JK2MP** · excluded · SP_misc_G2model has its hardcoded animation test behind #if 0. The active branch frees the entity. Actor Ghoul2 setup does not initialize a standalone animated prop.
- **JK3SP** · applies · Initialize Ghoul2 map models and their animation data separately from class lookup. `game/g_misc_model.cpp:SP_misc_model_ghoul`, `game/g_misc_model.cpp:SetMiscModelDefaults`, `game/g_misc_model.cpp:SetMiscModelModels`, `game/g_misc_model.cpp:set_MiscAnim`
- **JK3MP** · excluded · SP_misc_G2model has its hardcoded animation test behind #if 0. The active branch frees the entity. Actor Ghoul2 setup does not initialize a standalone animated prop.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-skeletal-turret

**Drive a skeletal turret through bone aiming** · `world.skeletal-turret`

Compare articulated orientation and target eligibility before equating this with the two-part map turret.

- **JK2SP** · applies · misc_turret installs turret_base_think. turret_aim drives Bone_body with G2API_SetBoneAngles and turret_head_think uses the muzzle. This is the skeletal transform portion of the SP turret, separate from target tracking in world.ceiling-turret. `game/g_turret.cpp:turret_aim`, `game/g_turret.cpp:turret_head_think`
- **JK2MP** · excluded · The deployed PAS uses pas_think and pas_fire. A player aims the emplaced gun. Neither path drives an autonomous skeletal map turret through bone angles.
- **JK3SP** · applies · SP_misc_turret schedules turret_base_think. The turbo path aims pitch with turret_SetBoneAngles and turret_fire selects TurboLaser_SetBoneAnim. The ordinary path rotates Bone_body. Scope is bone control, distinct from tracking in world.ceiling-turret. `game/g_turret.cpp:turret_aim`, `game/g_turret.cpp:turret_SetBoneAngles`, `game/g_turret.cpp:TurboLaser_SetBoneAnim`
- **JK3MP** · applies · Resolve skeletal turret aim, target acquisition, fire and bone movement. `game/g_turret_G2.c:G2Tur_SetBoneAngles`, `game/g_turret_G2.c:SP_misc_turretG2`, `game/g_turret_G2.c:TurboLaser_SetBoneAnim`, `game/g_turret_G2.c:TurretG2Pain`, `game/g_turret_G2.c:finish_spawning_turretG2`, `game/g_turret_G2.c:turretG2_aim`, `game/g_turret_G2.c:turretG2_base_think`, `game/g_turret_G2.c:turretG2_base_use`, `game/g_turret_G2.c:turretG2_find_enemies`, `game/g_turret_G2.c:turretG2_fire`, `game/g_turret_G2.c:turretG2_head_think`, `game/g_turret_G2.c:turretG2_set_models`, `game/g_turret_G2.c:turretG2_turnoff`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope world-speaker

**Start or toggle an authored speaker** · `world.speaker`

Map activation chooses when playback begins. Positional audio updates alone cannot establish that decision.

- **JK2SP** · applies · Start or toggle configured positional audio. `game/g_target.cpp:SP_target_speaker`, `game/g_target.cpp:Use_Target_Speaker`
- **JK2MP** · applies · Start or toggle configured positional audio. `game/g_target.c:SP_target_speaker`, `game/g_target.c:Use_Target_Speaker`
- **JK3SP** · applies · Start or toggle configured positional audio. `game/g_target.cpp:SP_target_speaker`, `game/g_target.cpp:Use_Target_Speaker`
- **JK3MP** · applies · Start or toggle configured positional audio. `game/g_target.c:SP_target_speaker`, `game/g_target.c:Use_Target_Speaker`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-spectator-door

**Handle spectator contact with door triggers** · `world.spectator-door`

Spectator passage has separate eligibility from opening a door for an active player.

- **JK2SP** · excluded · A match spectator is required. Campaign camera control has no such participant role.
- **JK2MP** · applies · Permit spectator handling at door triggers separately from player opening. `game/g_mover.c:Touch_DoorTriggerSpectator`
- **JK3SP** · excluded · A match spectator is required. Campaign camera control has no such participant role.
- **JK3MP** · applies · Permit spectator handling at door triggers separately from player opening. `game/g_mover.c:Touch_DoorTriggerSpectator`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-spotlight

**Track and toggle an aimed spotlight** · `world.spotlight`

Verify target linkage and directional updates separately from named lightstyle switches.

- **JK2SP** · applies · Link and toggle a targeting spotlight and update its direction. `game/g_turret.cpp:SP_misc_spotlight`, `game/g_turret.cpp:spotlight_link`, `game/g_turret.cpp:spotlight_think`, `game/g_turret.cpp:spotlight_use`
- **JK2MP** · excluded · target_laser_think aims a damaging beam at an enemy or along its direction. Neither MP light registry binds a tracking spotlight with spot-specific toggle behavior.
- **JK3SP** · applies · Link and toggle a targeting spotlight and update its direction. `game/g_turret.cpp:SP_misc_spotlight`, `game/g_turret.cpp:spotlight_link`, `game/g_turret.cpp:spotlight_think`, `game/g_turret.cpp:spotlight_use`
- **JK3MP** · excluded · target_laser_think aims a damaging beam at an enemy or along its direction. Neither MP light registry binds a tracking spotlight with spot-specific toggle behavior.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope world-static-model

**Resolve the static model at spawn** · `world.static-model`

Academy MP discards this server entity. The campaign sets its transform. Compare converted geometry independently of server lifetime.

- **JK2SP** · excluded · SP_misc_model discards the compiled scenery entity. The separate misc_model_ghoul initializes skeletal animation, without the static placement handler for scaled client scenery.
- **JK2MP** · excluded · SP_misc_model frees its entity in the active branch. There is no client misc_model_static loader to reconstruct origin, scale and vertical offset.
- **JK3SP** · applies · Apply authored model scale, orientation and offset when admitting a static model. `game/g_misc.cpp:SP_misc_model_static`
- **JK3MP** · applies · SP_misc_model_static frees the entity immediately on the server. `game/g_misc.c:SP_misc_model_static`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-static-use

**Toggle a static brush on activation** · `world.static-use`

Compare visible and solid state before equating the transition with a moving door.

- **JK2SP** · applies · Toggle a static brush from its use callback. `game/g_mover.cpp:SP_func_static`, `game/g_mover.cpp:func_static_use`
- **JK2MP** · applies · Toggle a static brush from its use callback. `game/g_mover.c:SP_func_static`
- **JK3SP** · applies · Toggle a static brush from its use callback. `game/g_mover.cpp:SP_func_static`, `game/g_mover.cpp:func_static_use`
- **JK3MP** · applies · Toggle a static brush from its use callback. `game/g_mover.c:SP_func_static`, `game/g_mover.c:func_static_use`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-station-damage

**React to damage at a recharge station** · `world.station-damage`

Pain can change station operation independently of the transfer request or depletion.

- **JK2SP** · applies · Process pain on an interactable recharge station. `game/g_misc.cpp:station_pain`
- **JK2MP** · excluded · Converter stations bind use and recharge or capacity updates. They do not assign station_pain to replace the damaged model and relink it.
- **JK3SP** · applies · Process pain on an interactable recharge station. `game/g_misc.cpp:station_pain`
- **JK3MP** · excluded · Converter stations bind use and recharge or capacity updates. They do not assign station_pain to replace the damaged model and relink it.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-strip-powerups

**Remove powerups when a target fires** · `world.strip-powerups`

Explicit stripping precedes any natural expiration. Check the carrier's state after target activation.

- **JK2SP** · excluded · ClientEndPowerUps expires timed effects. Campaign target_give and item handling never invoke the MP target that returns carried flags and clears active powerups on use.
- **JK2MP** · applies · Remove active powerups on target use. `game/g_target.c:SP_target_remove_powerups`, `game/g_target.c:Use_target_remove_powerups`
- **JK3SP** · excluded · ClientEndPowerUps expires timed effects. Campaign target_give and item handling never invoke the MP target that returns carried flags and clears active powerups on use.
- **JK3MP** · applies · Remove active powerups on target use. `game/g_target.c:SP_target_remove_powerups`, `game/g_target.c:Use_target_remove_powerups`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-submap

**Transform and populate nested BSP entities** · `world.submap`

Both SP_terrain handlers free the placeholder. Follow misc_bsp and submap spawn adjustments for real population.

- **JK2SP** · excluded · The Outcast worldspawn populates the primary BSP. Linking inline brush models or portal cameras does not parse a nested BSP entity string with transformed origins and targets.
- **JK2MP** · excluded · The Outcast worldspawn populates the primary BSP. Linking inline brush models or portal cameras does not parse a nested BSP entity string with transformed origins and targets.
- **JK3SP** · applies · Adjust nested BSP entities. SP_terrain itself discards the placeholder. `game/g_misc.cpp:SP_misc_bsp`, `game/g_misc.cpp:SP_terrain`, `game/g_spawn.cpp:G_SpawnSubBSPGEntityFromSpawnVars`, `game/g_spawn.cpp:G_SubBSPSpawnEntitiesFromString`, `game/g_spawn.cpp:SP_bsp_worldspawn`
- **JK3MP** · applies · Adjust nested BSP entities. SP_terrain itself discards the placeholder. `game/g_misc.c:SP_misc_bsp`, `game/g_misc.c:SP_terrain`, `game/g_spawn.c:HandleEntityAdjustment`, `game/g_spawn.c:SP_bsp_worldspawn`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-target-give

**Grant linked items to an activator** · `world.target-give`

Target use selects both recipient and linked pickups before normal eligibility checks.

- **JK2SP** · applies · Apply linked pickups to the activating player. `game/g_target.cpp:SP_target_give`, `game/g_target.cpp:Use_Target_Give`
- **JK2MP** · applies · Apply linked pickups to the activating player. `game/g_target.c:SP_target_give`, `game/g_target.c:Use_Target_Give`
- **JK3SP** · applies · Apply linked pickups to the activating player. `game/g_target.cpp:SP_target_give`, `game/g_target.cpp:Use_Target_Give`
- **JK3MP** · applies · Apply linked pickups to the activating player. `game/g_target.c:SP_target_give`, `game/g_target.c:Use_Target_Give`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-target-kill

**Kill the activating entity** · `world.target-kill`

Verify target identity and cause before comparing the downstream damage call.

- **JK2SP** · applies · Kill the activating entity through target activation. `game/g_target.cpp:SP_target_kill`, `game/g_target.cpp:target_kill_use`
- **JK2MP** · applies · Kill the activating entity through target activation. `game/g_target.c:SP_target_kill`, `game/g_target.c:target_kill_use`
- **JK3SP** · applies · Kill the activating entity through target activation. `game/g_target.cpp:SP_target_kill`, `game/g_target.cpp:target_kill_use`
- **JK3MP** · applies · Kill the activating entity through target activation. `game/g_target.c:SP_target_kill`, `game/g_target.c:target_kill_use`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-target-music

**Request authored music through a target** · `world.target-music`

Map use selects music independently of campaign combat intensity or cinematic speech.

- **JK2SP** · applies · Use a map target to select authored playback directly, independently of scripted dynamic-music states. `game/g_target.cpp:SP_target_play_music`, `game/g_target.cpp:target_play_music_use`
- **JK2MP** · excluded · SP_worldspawn initializes CS_MUSIC. A target_speaker plays a sound event, without a target that requests a new map score.
- **JK3SP** · applies · Use a map target to select authored playback directly, independently of scripted dynamic-music states. `game/g_target.cpp:SP_target_play_music`, `game/g_target.cpp:target_play_music_use`
- **JK3MP** · applies · Set the server music configstring on activation and run the use behavior. `game/g_target.c:SP_target_play_music`, `game/g_target.c:target_play_music_use`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-target-parameters

**Copy authored parameters to an activator** · `world.target-parameters`

Parameter transfer is a trigger decision. The script slot type remains under mission.parameters.

- **JK2SP** · applies · target_change_parm copies nonempty parameters to the activating entity before continuing the chain. `game/g_target.cpp:SP_target_change_parm`, `game/g_target.cpp:target_change_parm_use`
- **JK2MP** · excluded · MP target_relay forwards a use event with an activator. Outcast MP has no ICARUS parameter slots to populate.
- **JK3SP** · applies · target_change_parm copies nonempty parameters to the activating entity before continuing the chain. `game/g_target.cpp:SP_target_change_parm`, `game/g_target.cpp:target_change_parm_use`
- **JK3MP** · excluded · Q3_SetParm handles an individual SET_PARM command on its script recipient. No target walks its own nonempty parameter slots and copies them onto the activator.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-target-print

**Select recipients of a target print** · `world.target-print`

Compare actor and team filtering before any localized message drawing.

- **JK2SP** · applies · Deliver activation text to the selected audience. `game/g_target.cpp:SP_target_print`, `game/g_target.cpp:Use_Target_Print`
- **JK2MP** · applies · Deliver activation text to the selected audience. `game/g_target.c:SP_target_print`, `game/g_target.c:Use_Target_Print`
- **JK3SP** · applies · Deliver activation text to the selected audience. `game/g_target.cpp:SP_target_print`, `game/g_target.cpp:Use_Target_Print`
- **JK3MP** · applies · Deliver activation text to the selected audience. `game/g_target.c:SP_target_print`, `game/g_target.c:Use_Target_Print`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-target-push

**Impulse an activator on target use** · `world.target-push`

This path begins with a target event. world.jump-pad begins with volume contact.

- **JK2SP** · applies · Use_target_push applies an impulse to an activator via target use rather than pad contact. `game/g_trigger.cpp:SP_target_push`, `game/g_trigger.cpp:Use_target_push`
- **JK2MP** · applies · Use_target_push applies an impulse to an activator via target use rather than pad contact. `game/g_trigger.c:SP_target_push`, `game/g_trigger.c:Use_target_push`
- **JK3SP** · applies · Use_target_push applies an impulse to an activator via target use rather than pad contact. `game/g_trigger.cpp:SP_target_push`, `game/g_trigger.cpp:Use_target_push`
- **JK3MP** · applies · Use_target_push applies an impulse to an activator via target use rather than pad contact. `game/g_trigger.c:SP_target_push`, `game/g_trigger.c:Use_target_push`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-target-score

**Award points from a score target** · `world.target-score`

Follow AddScore after activation. Its presence does not prove a visible campaign scoreboard.

- **JK2SP** · applies · Award configured points to the activator. `game/g_target.cpp:SP_target_score`, `game/g_target.cpp:Use_Target_Score`
- **JK2MP** · applies · Award configured points to the activator. `game/g_target.c:SP_target_score`, `game/g_target.c:Use_Target_Score`
- **JK3SP** · applies · Award configured points to the activator. `game/g_target.cpp:SP_target_score`, `game/g_target.cpp:Use_Target_Score`
- **JK3MP** · applies · Award configured points to the activator. `game/g_target.c:SP_target_score`, `game/g_target.c:Use_Target_Score`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-target-teleport

**Teleport an activator via target chains** · `world.target-teleport`

The destination is selected on use. A teleporter touch filter alone cannot cover this route.

- **JK2SP** · applies · target_teleporter is used by a target chain rather than entered as a touch volume. `game/g_target.cpp:SP_target_teleporter`, `game/g_target.cpp:target_teleporter_use`
- **JK2MP** · applies · target_teleporter is used by a target chain rather than entered as a touch volume. `game/g_target.c:SP_target_teleporter`, `game/g_target.c:target_teleporter_use`
- **JK3SP** · applies · target_teleporter is used by a target chain rather than entered as a touch volume. `game/g_target.cpp:SP_target_teleporter`, `game/g_target.cpp:target_teleporter_use`
- **JK3MP** · applies · target_teleporter is used by a target chain rather than entered as a touch volume. `game/g_target.c:SP_target_teleporter`, `game/g_target.c:target_teleporter_use`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-team-locations

**Publish location markers for team reporting** · `world.team-locations`

Compare server metadata and team consumers separately from the campaign location getter.

- **JK2SP** · excluded · Campaign location queries serve ICARUS rather than teammate reporting.
- **JK2MP** · applies · Link multiplayer location markers to server location metadata for player position reporting. `game/g_target.c:SP_target_location`, `game/g_target.c:target_location_linkup`
- **JK3SP** · excluded · Campaign location queries serve ICARUS rather than teammate reporting.
- **JK3MP** · applies · Link multiplayer location markers to server location metadata for player position reporting. `game/g_spawn.c:G_LinkLocations`, `game/g_target.c:SP_target_location`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-teleport-mover

**Redirect a moving object through a teleport** · `world.teleport-mover`

Preserve the mover trajectory across relocation independently of player teleport eligibility.

- **JK2SP** · applies · Preserve trajectory speed and redirect moving entities during teleportation. `game/g_misc.cpp:TeleportMover`
- **JK2MP** · excluded · trigger_teleporter_touch rejects entrants without a client before calling TeleportPlayer. The non-player path that rotates a moving trajectory through the destination is absent.
- **JK3SP** · applies · Preserve trajectory speed and redirect moving entities during teleportation. `game/g_misc.cpp:TeleportMover`
- **JK3MP** · excluded · trigger_teleporter_touch rejects entrants without a client before calling TeleportPlayer. The non-player path that rotates a moving trajectory through the destination is absent.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-tie-bomb

**Drop bombs and resolve bomber hits** · `world.tie-bomb`

Follow the attack and impact callbacks independently of world.fighter-flyby timing.

- **JK2SP** · excluded · The Outcast NPC_Tie_Pilot spawn is a character. Neither that spawn nor a breakable model runs the player-distance and release-debounce checks of TieBomberThink.
- **JK2MP** · excluded · Outcast MP shooters launch projectiles on use. They do not run a TIE flyover that tracks players and drops bombs.
- **JK3SP** · applies · Run bomber flyover attacks and resolve contact of dropped bombs. `game/g_breakable.cpp:TieBomberThink`, `game/g_breakable.cpp:TieFighterUse`, `game/g_breakable.cpp:TouchTieBomb`
- **JK3MP** · excluded · Piloted vehicle weapons use vehicle fire commands. The generic breakable model lacks the ambient TIE bomber think and TouchTieBomb sequence.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-toggle-wall

**Toggle a wall and restore occupancy** · `world.toggle-wall`

Compare reappearance and blocked space with native solidity handling before treating a hidden wall as removed.

- **JK2SP** · applies · Change solid wall visibility and occupancy on use. `game/g_mover.cpp:SP_func_wall`, `game/g_mover.cpp:use_wall`
- **JK2MP** · excluded · SP_func_static initializes a stationary mover. func_usable has a separate return-to-solid callback, without the func_wall area portal and activation policy.
- **JK3SP** · applies · Change solid wall visibility and occupancy on use. `game/g_mover.cpp:SP_func_wall`, `game/g_mover.cpp:use_wall`
- **JK3MP** · applies · Change solid wall visibility and occupancy on use. `game/g_mover.c:SP_func_wall`, `game/g_mover.c:use_wall`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-train-route

**Advance a train through path corners** · `world.train-route`

Resolve the next corner and wait before evaluating a new mover leg. Rail traffic scheduling has no authority over this route.

- **JK2SP** · applies · Build path_corner trains and respond to activation or destruction. Ordinary trains do not require rail traffic scheduling. `game/g_mover.cpp:SP_func_train`, `game/g_mover.cpp:SP_path_corner`, `game/g_mover.cpp:TrainUse`, `game/g_mover.cpp:func_train_die`
- **JK2MP** · applies · Build path_corner trains and respond to activation or destruction. Ordinary trains do not require rail traffic scheduling. `game/g_mover.c:SP_func_train`, `game/g_mover.c:SP_path_corner`
- **JK3SP** · applies · Build path_corner trains and respond to activation or destruction. Ordinary trains do not require rail traffic scheduling. `game/g_mover.cpp:SP_func_train`, `game/g_mover.cpp:SP_path_corner`, `game/g_mover.cpp:TrainUse`, `game/g_mover.cpp:func_train_die`
- **JK3MP** · applies · Build path_corner trains and respond to activation or destruction. Ordinary trains do not require rail traffic scheduling. `game/g_mover.c:SP_func_train`, `game/g_mover.c:SP_path_corner`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-trigger-always

**Fire automatic targets after initialization** · `world.trigger-always`

Order initial activation after target linkage. This differs from a player entering a trigger.

- **JK2SP** · applies · Fire automatic targets after initialization. `game/g_trigger.cpp:SP_trigger_always`, `game/g_trigger.cpp:trigger_always_think`
- **JK2MP** · applies · Fire automatic targets after initialization. `game/g_trigger.c:SP_trigger_always`, `game/g_trigger.c:trigger_always_think`
- **JK3SP** · applies · Fire automatic targets after initialization. `game/g_trigger.cpp:SP_trigger_always`, `game/g_trigger.cpp:trigger_always_think`
- **JK3MP** · applies · Fire automatic targets after initialization. `game/g_trigger.c:SP_trigger_always`, `game/g_trigger.c:trigger_always_think`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-trigger-rearm

**Rearm, clear or retire an activated trigger** · `world.trigger-rearm`

mission.trigger checks the incoming touch. Follow clearing and subsequent manual use after the first activation.

- **JK2SP** · applies · Handle manual trigger activation, one-shot or repeated cooldown and clear callbacks after the initial trigger gate. `game/g_trigger.cpp:Use_Multi`, `game/g_trigger.cpp:multi_wait`, `game/g_trigger.cpp:trigger_cleared_fire`
- **JK2MP** · applies · Handle manual trigger activation, one-shot or repeated cooldown and clear callbacks after the initial trigger gate. `game/g_trigger.c:Use_Multi`, `game/g_trigger.c:multi_wait`
- **JK3SP** · applies · Handle manual trigger activation, one-shot or repeated cooldown and clear callbacks after the initial trigger gate. `game/g_trigger.cpp:Use_Multi`, `game/g_trigger.cpp:multi_wait`, `game/g_trigger.cpp:trigger_cleared_fire`
- **JK3MP** · applies · Handle manual trigger activation, one-shot or repeated cooldown and clear callbacks after the initial trigger gate. `game/g_trigger.c:Use_Multi`, `game/g_trigger.c:multi_wait`, `game/g_trigger.c:trigger_cleared_fire`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-trigger-timer

**Start or stop a repeating timer target** · `world.trigger-timer`

The target chooses repeated firing intervals. Named game timer expiry alone has no activation chain.

- **JK2SP** · applies · Toggle repeating timer targets with configurable delay. `game/g_trigger.cpp:SP_func_timer`, `game/g_trigger.cpp:func_timer_think`, `game/g_trigger.cpp:func_timer_use`
- **JK2MP** · applies · Toggle repeating timer targets with configurable delay. `game/g_trigger.c:SP_func_timer`, `game/g_trigger.c:func_timer_think`, `game/g_trigger.c:func_timer_use`
- **JK3SP** · applies · Toggle repeating timer targets with configurable delay. `game/g_trigger.cpp:SP_func_timer`, `game/g_trigger.cpp:func_timer_think`, `game/g_trigger.cpp:func_timer_use`
- **JK3MP** · applies · Toggle repeating timer targets with configurable delay. `game/g_trigger.c:SP_func_timer`, `game/g_trigger.c:func_timer_think`, `game/g_trigger.c:func_timer_use`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-trip-mine

**Activate a mine placed by the map** · `world.trip-mine`

Check initial arming independently of weapon placement and the later detonation response.

- **JK2SP** · applies · Activate a placed map mine independently of player placement. `game/g_misc.cpp:SP_misc_trip_mine`, `game/g_misc.cpp:misc_trip_mine_activate`
- **JK2MP** · excluded · WP_PlaceLaserTrap and CreateLaserTrap handle player deployment. They do not spawn an authored misc_trip_mine with a surface trace and later map activation.
- **JK3SP** · applies · Activate a placed map mine independently of player placement. `game/g_misc.cpp:SP_misc_trip_mine`, `game/g_misc.cpp:misc_trip_mine_activate`
- **JK3MP** · excluded · WP_PlaceLaserTrap and CreateLaserTrap handle player deployment. They do not spawn an authored misc_trip_mine with a surface trace and later map activation.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-turret-respawn

**Rebuild the destroyed skeletal turret** · `world.turret-respawn`

Follow the respawn deadline, restored health and target state after death separately from turret aim.

- **JK2SP** · excluded · The SP turret_die clears think, use and damage hooks on destruction. Neither campaign schedules a new skeletal head or a turretG2_respawn callback.
- **JK2MP** · excluded · turret_die shuts down a deployed PAS. The emplaced gun has a separate lifecycle, with no autonomous skeletal turret head to rebuild.
- **JK3SP** · excluded · The SP turret_die clears think, use and damage hooks on destruction. Neither campaign schedules a new skeletal head or a turretG2_respawn callback.
- **JK3MP** · applies · Destroy the skeletal turret and schedule its return. `game/g_turret_G2.c:turretG2_die`, `game/g_turret_G2.c:turretG2_respawn`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope world-usable-damage

**Route damage to usable brush callbacks** · `world.usable-damage`

Pain and lethal damage can invoke behavior without passing the normal use cooldown.

- **JK2SP** · applies · Damage to func_usable can invoke pain or death handling separately from manual use or solidity retry. `game/g_usable.cpp:func_usable_die`, `game/g_usable.cpp:func_usable_pain`
- **JK2MP** · applies · Damage to func_usable can invoke pain or death handling separately from manual use or solidity retry. `game/g_mover.c:func_usable_die`, `game/g_mover.c:func_usable_pain`
- **JK3SP** · applies · Damage to func_usable can invoke pain or death handling separately from manual use or solidity retry. `game/g_usable.cpp:func_usable_die`, `game/g_usable.cpp:func_usable_pain`
- **JK3MP** · applies · Damage to func_usable can invoke pain or death handling separately from manual use or solidity retry. `game/g_mover.c:func_usable_die`, `game/g_mover.c:func_usable_pain`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-usable-obstacle

**Classify a removable usable obstruction** · `world.usable-obstacle`

Path acceptance anticipates a later opening. Compare the AAS obstacle decision from afb5eb1bf separately from restoring solidity.

- **JK2SP** · applies · Classify whether a usable obstruction may disappear before admitting a route. `game/g_usable.cpp:G_EntIsRemovableUsable`
- **JK2MP** · excluded · RepairPaths consults DoorBlockingSection for matching func_ traces, without testing named func_usable state, shader animation or ALWAYS_ON eligibility.
- **JK3SP** · applies · Classify whether a usable obstruction may disappear before admitting a route. `game/g_usable.cpp:G_EntIsRemovableUsable`
- **JK3MP** · applies · Classify whether a usable obstruction may disappear before admitting a route. `game/g_mover.c:G_EntIsRemovableUsable`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-usable-visibility

**Set usable brush visibility from a script** · `world.usable-visibility`

Q3Icarus.cpp recognizes set_func_usable_visible. Compare visibility and solid contents separately.

- **JK2SP** · applies · SetFuncUsableVisible controls display independently of the retry timer for restoring solid contents. `game/Q3_Interface.cpp:Q3_SetFuncUsableVisible`
- **JK2MP** · excluded · SP_func_usable and func_usable_use change solidity and visibility together. No script setter independently changes the render flags.
- **JK3SP** · applies · SetFuncUsableVisible controls display independently of the retry timer for restoring solid contents. `game/Q3_Interface.cpp:Q3_SetFuncUsableVisible`
- **JK3MP** · applies · SetFuncUsableVisible controls display independently of the retry timer for restoring solid contents. `game/g_ICARUScb.c:Q3_SetFuncUsableVisible`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope world-vacuum

**Apply vacuum exposure on entering space** · `world.vacuum`

The trigger requests exposure before any subsequent damage tick. Vehicle ownership alone does not establish immunity.

- **JK2SP** · excluded · The Outcast airOutTime test covers drowning. There is no trigger_space owner or timed vacuum exposure from entering a space volume.
- **JK2MP** · excluded · The Outcast airOutTime test covers drowning. There is no trigger_space owner or timed vacuum exposure from entering a space volume.
- **JK3SP** · applies · Apply exposure handling when the actor enters space. `game/g_trigger.cpp:SP_trigger_space`, `game/g_trigger.cpp:space_touch`
- **JK3MP** · applies · Apply exposure handling when the actor enters space. `game/g_trigger.c:SP_trigger_space`, `game/g_trigger.c:space_touch`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-visibility-trigger

**Activate an entity from player visibility** · `world.visibility-trigger`

Follow the visibility query before activation. A renderer visibility result is insufficient evidence of the gameplay trigger.

- **JK2SP** · applies · Activate when the player can see the authored region. `game/g_trigger.cpp:SP_trigger_visible`, `game/g_trigger.cpp:trigger_visible_check_player_visibility`
- **JK2MP** · excluded · Touch_Multi activates from physical contact. Neither MP registry provides a player-view angle, distance and visibility check that fires targets without entry.
- **JK3SP** · applies · Activate when the player can see the authored region. `game/g_trigger.cpp:SP_trigger_visible`, `game/g_trigger.cpp:trigger_visible_check_player_visibility`
- **JK3MP** · excluded · Touch_Multi activates from physical contact. Neither MP registry provides a player-view angle, distance and visibility check that fires targets without entry.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-weapon-shooter

**Manage a temporary weapon shooter and its aim** · `world.weapon-shooter`

The shooter borrows a client context for weapon execution independently of ordinary map projectile launch.

- **JK2SP** · excluded · The older Use_Shooter invokes BSET_USE. It does not allocate a temporary client to aim and fire arbitrary equipped weapons.
- **JK2MP** · excluded · SP_shooter_blaster uses InitShooter and fires WP_FireBlasterMissile directly. This map shooter has no temporary weapon client or client teardown.
- **JK3SP** · applies · An authored shooter acquires its target and fires on activation or its scheduled repeat. `game/g_weapon.cpp:SP_misc_weapon_shooter`, `game/g_weapon.cpp:misc_weapon_shooter_aim`, `game/g_weapon.cpp:misc_weapon_shooter_fire`, `game/g_weapon.cpp:misc_weapon_shooter_use`
- **JK3MP** · applies · Use a temporary shooter client and aim scripted weapon fire. `game/g_misc.c:G_ClientForShooter`, `game/g_misc.c:G_FreeClientForShooter`, `game/g_misc.c:SP_misc_weapon_shooter`, `game/g_misc.c:misc_weapon_shooter_aim`, `game/g_misc.c:misc_weapon_shooter_fire`, `game/g_misc.c:misc_weapon_shooter_use`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment), [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-weather

**Configure environmental weather at spawn** · `world.weather`

Compare weather creation with renderer execution. Academy MP frees the weather-zone placeholder even though it exposes other weather commands.

- **JK2SP** · applies · Create authored rain, snow, puffs, wind and cloud layers and update precipitation. `game/g_fx.cpp:SP_CreateRain`, `game/g_fx.cpp:SP_CreateSnow`, `game/g_fx.cpp:SP_fx_cloudlayer`
- **JK2MP** · excluded · The CG_NewParticleArea loop in cg_main.c is commented out and the server has no CS_PARTICLES writer. CG_ParticleSnow rendering alone cannot configure spawn-time weather.
- **JK3SP** · applies · Create authored rain, snow, puffs, wind and cloud layers and update precipitation. Spawn precipitation, space dust, wind and authored weather volumes. `game/g_fx.cpp:SP_CreatePuffSystem`, `game/g_fx.cpp:SP_CreateRain`, `game/g_fx.cpp:SP_CreateSnow`, `game/g_fx.cpp:SP_CreateWind`, `game/g_fx.cpp:SP_CreateWindZone`, `game/g_fx.cpp:SP_fx_cloudlayer`, `game/g_fx.cpp:fx_rain_think`, `game/g_misc.cpp:SP_misc_weather_zone`
- **JK3MP** · applies · Trace the weather commands separately from the discarded weather-zone entity. `game/g_misc.c:SP_CreateRain`, `game/g_misc.c:SP_CreateSnow`, `game/g_misc.c:SP_CreateSpaceDust`, `game/g_misc.c:SP_CreateWind`, `game/g_misc.c:SP_misc_weather_zone`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope world-welder

**Run an activated welder effect** · `world.welder`

Trace the use gate and repeating think independently of particle playback.

- **JK2SP** · applies · Toggle and update an authored welder effect. `game/g_misc.cpp:SP_misc_model_welder`, `game/g_misc.cpp:welder_think`, `game/g_misc.cpp:welder_use`
- **JK2MP** · excluded · MP fx_runner can play an authored effect. It does not own the activatable welder model, animation, spark sequence and associated sound.
- **JK3SP** · applies · Toggle and update an authored welder effect. `game/g_misc.cpp:SP_misc_model_welder`, `game/g_misc.cpp:welder_think`, `game/g_misc.cpp:welder_use`
- **JK3MP** · excluded · MP fx_runner can play an authored effect. It does not own the activatable welder model, animation, spark sequence and associated sound.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

## Retail-first scope review

### Scope world-emplacement-damage

**Resolve mounted gun damage and delayed destruction** · `world.emplacement-damage` → `weapon.emplaced-damage`

Join the gun callbacks in weapon.emplaced-damage. The E-Web pair now belongs to weapon.eweb-damage.

- **JK2SP** · uncertain · See weapon.emplaced-damage for the corresponding fixed gun callbacks.
- **JK2MP** · uncertain · See weapon.emplaced-damage for the corresponding fixed gun callbacks.
- **JK3SP** · applies · Process operator-facing gun damage and delayed explosion. `game/g_emplaced.cpp:emplaced_blow`, `game/g_emplaced.cpp:emplaced_gun_die`, `game/g_emplaced.cpp:emplaced_gun_pain`
- **JK3MP** · uncertain · See weapon.emplaced-damage for the corresponding fixed gun callbacks.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

## Retail-first implementation review

Source comparison against `3f31f11e2`. Each block names the primary implementation under review. The linked scope lists the retail functions and variant exclusions. A primary owner does not establish a one-to-one binding for every helper. Runtime tests and unconfirmed axes remain separate.

### Implementation world-activation-state

[Enable or inhibit named entities](#scope-world-activation-state)

- **JK2SP, JK3SP** · partial · `world.activation-state.sp.owner1` · `src/game/jkx/sp/script/Relay.cpp:jkxRelay::Event_UseGo`. The set_active branch updates named runners, relays, emplacements and selected triggers, then returns. Other receiver types are filtered out before the write.
- **JK3MP** · missing. The relay returns in MP. SiegeTarget forwards named targets but does not apply the SET_INACTIVE change to receivers.

### Implementation world-asteroid-field

[Maintain the asteroid field population](#scope-world-asteroid-field)

- **JK3MP** · missing. codemp g_spawn registers trigger_asteroid_field. ReadAcademyScenery permits trigger_once, trigger_multiple and trigger_hurt, without a field controller or a per-field population count. The MP server cannot select replacements against an authored cap.

### Implementation world-beacon

[Deploy and update a model beacon](#scope-world-beacon)

- **JK3SP** · missing. ReadAcademyScenery skips misc_model_beacon at class admission. It creates no use callback to deploy or update the beacon.

### Implementation world-bobbing

[Start and suspend bobbing motion](#scope-world-bobbing)

- **JK2SP, JK2MP, JK3SP, JK3MP** · missing. No func_bobbing admission in the map entity passes. Native idBobber can oscillate but the imported brush never receives its periodic movement or toggle.

### Implementation world-breakable-model

[Resolve breakable model use and destruction](#scope-world-breakable-model)

- **JK2SP, JK3SP** · partial · `world.breakable-model.sp.owner1` · `src/game/Misc.cpp:idDamagable::BecomeBroken`. The campaign breakable branch latches broken before playing effects and firing source targets. Only selected models have bindings. Check pain callbacks and alternate models separately.
- **JK3MP** · missing. ReadAcademyScenery accepts selected campaign props. The Siege brush death path does not install a general misc_model_breakable use and damage handler.

### Implementation world-button

[Admit button contact before mover travel](#scope-world-button)

- **JK2SP, JK2MP, JK3SP, JK3MP** · missing. The brush importer admits selected platforms, doors and triggers but skips func_button. Activator filtering for a button cannot run on the resulting static geometry.

### Implementation world-cargo-death

[Handle barrel and small cargo destruction](#scope-world-cargo-death)

- **JK2SP** · partial · `world.cargo-death.sp.owner1` · `src/game/Misc.cpp:idDamagable::BecomeBroken`. WriteMap emits cargo and named drop targets for health, shield, bacta and batteries. BecomeBroken triggers the release once. Other barrel variants need a separate model and drop check.
- **JK3SP** · missing. ReadAcademyScenery does not create cargo drops for misc_model_cargo_small. The Outcast cargo bundle is reached through PrepareCampaignRunners.

### Implementation world-counter

[Consume counter activations before firing targets](#scope-world-counter)

- **JK2SP, JK3SP** · partial · `world.counter.sp.owner1` · `src/game/jkx/sp/script/Relay.cpp:jkxRelay::Event_Activate`. Decrement before Event_UseGo, choose counter_target2 while positive and latch nextUse at the final use. The importer rejects bounceCount and does not establish reusable counter behavior.
- **JK3MP** · partial · `world.counter.mp.owner2` · `src/game/jkx/mp/SiegeTarget.inl:jkxSiegeTarget::UseTargets`. Server activation rejects exhausted or reentrant counters and decrements before choosing target2 or the final target. This covers Siege counters only.

### Implementation world-crystal-crate

[Expose crystal crate ammunition on damage](#scope-world-crystal-crate)

- **JK2SP, JK3SP** · missing. The campaign importers do not create misc_crystal_crate damage and pickup triggers. A breakable scenery model alone never activates an ammunition volume.

### Implementation world-crystal-reserve

[Select the default crystal ammunition reserve](#scope-world-crystal-reserve)

- **JK2SP, JK3SP** · missing. CrystalAmmoSettings supplies a difficulty fallback at crate spawn. The cargo drop list selects fixed item classes and lacks a difficulty-dependent crystal reserve.

### Implementation world-damage-box

[Forward damage from auxiliary hit volumes](#scope-world-damage-box)

- **JK2MP** · missing. The Outcast #mm cheat in g_cmds calls G_PlayerBecomeATST. g_active then calls ATST_ManageDamageBoxes on a live driver. WriteCampaignVehicles from dec19491f excludes MP, and there is no corresponding MP driver command or three linked damage proxies.
- **JK3MP** · inactive. In archive d71d53e8 codemp/game/g_active.c:2734 and OpenJK the only ATST_ManageDamageBoxes call is inside a block comment because server-side Ghoul2 handles hits. CreateNewDamageBox is called only inside that unused manager. The active Outcast MP branch does not carry over.

### Implementation world-delay

[Schedule delayed activation](#scope-world-delay)

- **JK2SP** · partial · `world.delay.sp.owner1` · `src/game/jkx/sp/script/Relay.cpp:jkxRelay::Event_Activate`. PrepareCampaignRunners recognizes target_delay. Retrigger cancels the previous delayed event and reposts with its activator. Randomized delay and repeat ordering need comparison.
- **JK2MP, JK3MP** · missing. Neither arena path installs a target_delay receiver. The SP relay rejects multiplayer before reading delay.
- **JK3SP** · missing. ReadAcademyScenery skips target_delay. The campaign relay can delay an existing request but does not receive this entity from Academy maps.

### Implementation world-distance-trigger

[Gate use on separation between named entities](#scope-world-distance-trigger)

- **JK2SP, JK3SP** · missing. The script relay follows named outputs directly. No trigger_entdist receiver compares the two target positions to conditionally fire them.

### Implementation world-door-lock

[Lock a linked set of doors](#scope-world-door-lock)

- **JK2SP** · partial · `world.door-lock.sp.owner1` · `src/game/Mover.cpp:idDoor::Lock`. PrepareCampaignRunners imports locked leaves. idDoor::Spawn posts the lock event and jkxMaglock::Event_Link can lock a master directly. Lock propagates to the team with an indicator on converted doors (5bf9bdea7). ICARUS SET_INACTIVE locked is still unbound.
- **JK3SP, JK3MP** · missing. ReadAcademyScenery admits a restricted set of door flags, deferring grouped leaves and the locked bit. No ICARUS SET_INACTIVE locked request reaches idDoor::Lock for the authored chain.

### Implementation world-door-obstruction

[Handle an obstructed door](#scope-world-door-obstruction)

- **JK2SP, JK3SP** · partial · `world.door-obstruction.sp.owner1` · `src/game/Mover.cpp:idDoor::Event_TeamBlocked`. Q4 handles disposable blockers before reversal and exempts crushers. Key-preservation exceptions and crush policy need comparison on each converted door path.
- **JK2MP** · missing. idEntity::RunPhysics can send EV_TeamBlocked and EV_PartBlocked to idDoor. The Outcast arena conversion lacks the func_door receiver with authored crush and reversal options, so its obstruction cannot dispatch either event.
- **JK3MP** · partial · `world.door-obstruction.mp.owner2` · `src/game/Mover.cpp:idDoor::Event_TeamBlocked`. Q4 handles disposable blockers before reversal and exempts crushers. Key-preservation exceptions and crush policy need comparison on each converted door path.

### Implementation world-door-passability

[Classify traversable doors](#scope-world-door-passability)

- **JK2SP, JK3SP** · implemented · `world.door-passability.sp.owner1` · `src/game/jkx/sp/Door.h:EntIsUnlockedDoor`. Roll clearance resolves the mover master, filters active named triggers and rejects locked, no-touch, use-only or Force-only doors. Academy permits a primary trigger_once. See a4146a08c and [secondary receiver lookup](#w8-secondary-door-receivers).
- **JK3MP** · blocked by MP NPC navigation. See [W8 arena door contacts](#w8-arena-door-contacts).

### Implementation world-door-touch

[Filter touches before opening a door](#scope-world-door-touch)

- **JK2SP, JK3SP** · partial · `world.door-touch.sp.owner1` · `src/game/Mover.cpp:idDoor::Event_Touch`. Enabled door triggers reject locked, no-touch and opening states before use. Verify activator and team filters separately from locked-sound contact.
- **JK2MP, JK3MP** · Both MP variants filter the trigger clip and opening state. Academy checks vehicles, drivers and team access in `world.door-touch.mp.w3`. [Evidence](#w8-arena-door-contacts).

### Implementation world-door-trigger

[Build a door touch region for the linked master](#scope-world-door-trigger)

- **All four variants** · `world.door-trigger.sp.w3` and `world.door-trigger.mp.w3` use the linked master hull and 120-unit expansion. [Secondary receivers and eligibility](#w8-secondary-door-receivers) cover both campaign approaches and Academy MP maglocks.

### Implementation world-dynamic-light

[Initialize the dynamic light clock](#scope-world-dynamic-light)

- **JK2SP, JK3SP** · missing. Converted light volumes have no misc_dlight runtime initializer. Baking a light does not start the authored emission clock.

### Implementation world-escape-trigger

[Activate an authored escape target](#scope-world-escape-trigger)

- **JK3MP** · blocked by the MP single-player game type. [Arena omission and requirements](#w8-arena-door-contacts).

### Implementation world-eweb-use

[Admit and position an E-Web operator](#scope-world-eweb-use)

- **JK3SP** · missing. JKX supplies fixed jkxEmplaced seats and an E-Web icon. Academy scenery has no emplaced_eweb spawner, and the MP inventory does not create an EWeb_Create owner pair. Neither path positions a deployable E-Web operator behind the cannon.

Additional variants reviewed against `2909bd671`

- **JK3MP** · missing. JKX supplies fixed jkxEmplaced seats and an E-Web icon. Academy scenery has no emplaced_eweb spawner, and the MP inventory does not create an EWeb_Create owner pair. Neither path positions a deployable E-Web operator behind the cannon.

### Implementation world-faller

[Schedule falling entities and resolve impacts](#scope-world-faller)

- **JK3MP** · missing. The Academy arena entity filter skips misc_faller. No timed child spawn or impact callback is emitted.

### Implementation world-friction-target

[Change friction on activation](#scope-world-friction-target)

- **JK2SP, JK3SP** · missing. Neither campaign binds target_friction_change to an activation event. Player movement friction cannot receive the authored change.

### Implementation world-gametype-item

[Admit team-specific game items](#scope-world-gametype-item)

- **JK3MP** · missing. ReadMultiplayerArena has no gametype_item spawn path to apply the level team filter and override individual item teams. Siege items follow separate rules.

### Implementation world-gas-tank

[Emit timed jets from damaged gas tanks](#scope-world-gas-tank)

- **JK2SP** · partial · `world.gas-tank.sp.owner1` · `src/game/Misc.cpp:idDamagable::BecomeBroken`. A gas tank becomes a damageable model with splash damage and one terminal effect. The broken latch prevents treating that event as a repeating random jet.
- **JK3SP** · missing. The Academy scenery pass skips misc_gas_tank. Outcast gas-tank conversion is isolated in PrepareCampaignRunners.

### Implementation world-glass-fracture

[Fracture glass on use or lethal damage](#scope-world-glass-fracture)

- **JK2SP** · partial · `world.glass-fracture.sp.owner1` · `src/game/Misc.cpp:idDamagable::BecomeBroken`. Supported glass brushes emit breakable_glass and a shatter effect. The campaign handler retires the collision and fires the target. Custom pane and use conditions remain limited.
- **JK2MP, JK3SP, JK3MP** · missing. The dedicated func_glass import is in the Outcast campaign path. Neither an Academy func_breakable nor an arena shader installs that pane-specific use and fracture request.

### Implementation world-gravity-target

[Change gravity on activation](#scope-world-gravity-target)

- **JK2SP, JK3SP** · missing. Level gravity is resolved at load. Neither campaign binds target_gravity_change to change it later on activation.

### Implementation world-health-station

[Supply health through a recharge station](#scope-world-health-station)

- **JK2SP, JK2MP, JK3SP, JK3MP** · missing. FloorStation::Event_Use selects shields or ammunition only. The arena pickup path grants instantaneous health without the station transfer loop.

### Implementation world-holocron

[Release and respawn world Holocrons](#scope-world-holocron)

- **JK3MP** · missing. Both retail g_spawn tables register misc_holocron. The ExportArenaItems table contains Force Boon and ordinary equipment, without misc_holocron. A cached holocron sound has no player possession, release or respawn callback.
- **JK2MP** · missing. Both retail g_spawn tables register misc_holocron. The ExportArenaItems table contains Force Boon and ordinary equipment, without misc_holocron. A cached holocron sound has no player possession, release or respawn callback.

### Implementation world-hull-clearance

[Find clearance for a requested hull](#scope-world-hull-clearance)

- **JK2SP** · partial · `world.hull-clearance.sp.owner1` · `src/game/jkx/ai/Stormtrooper.cpp:jkxStormtrooper::InvestigationDestination`. InvestigateEvent calls InvestigationDestination to expand the alert point on each axis and sweep the hull down to the floor (3a28bd81a). This covers the stormtrooper consumer, not the general waypoint in-solid checks.
- **JK3SP** · partial · `world.hull-clearance.sp.owner2` · `src/game/jkx/sp/script/CinematicSpawner.cpp:jkxCinematicSpawner::Event_Activate`. ReadAcademyScenery enables check_spawn_floor on eligible cinematic spawns. Event_Activate sweeps the upper hull to the authored feet before SpawnEntityDef (70b6cb437). The separate last-waypoint teleport safety query and general navgoal checks remain unmatched.
- **JK3MP** · missing. ReadAcademyScenery retains the navgoal solid exception as metadata but no MP consumer tests these waypoint hulls or applies G_CheckInSolid adjustment. SP cinematic spawn traces cannot run in MP.

### Implementation world-hurt-trigger

[Gate repeated damage from a hurt volume](#scope-world-hurt-trigger)

- **JK2SP, JK3SP** · partial · `world.hurt-trigger.sp.owner1` · `src/game/Trigger.cpp:idTrigger_Hurt::Event_Touch`. Q4 checks the next damage time. JKX adds inactive, damageable and dead-victim checks for coolant and falling hazards. Other trigger flags remain unverified.
- **JK2MP** · missing. The map writer selects trigger_hurt only for a prepared runner with triggerHurtDamage. Outcast arenas supply no such runner. Native trigger hurt activation therefore has no source brush, enable state or repeated damage interval.
- **JK3MP** · partial · `world.hurt-trigger.mp.owner2` · `src/game/Trigger.cpp:idTrigger_Hurt::Event_Touch`. Q4 supplies touch and damage debounce. JKX returns after StartFallingToDeath before advancing nextTime so another player can also fall. Check reset and toggling for other damage volumes.

### Implementation world-hyperspace

[Start ship hyperspace transit](#scope-world-hyperspace)

- **JK3MP** · missing. Academy MP g_spawn binds trigger_hyperspace, but the JKX Academy brush selector admits no such trigger. WriteCampaignVehicles also excludes MP, leaving no ship occupant or server transit state.

### Implementation world-ion-cannon

[Control an ion cannon through use and death](#scope-world-ion-cannon)

- **JK2SP, JK3SP** · missing. The map importers omit misc_ion_cannon. A turret attack cannot replace the authored cannon toggle and death callbacks.

### Implementation world-laser

[Toggle and trace an active target laser](#scope-world-laser)

- **JK2SP, JK2MP, JK3SP, JK3MP** · missing. Neither the campaign runner filter nor ReadAcademyScenery binds target_laser. The fixed beam path imports different entities and cannot toggle a target_laser trace.

### Implementation world-laser-arm

[Start a laser arm and schedule its shots](#scope-world-laser-arm)

- **JK2SP, JK3SP** · missing. No misc_laser_arm admission or arm-specific firing sequence in the campaign runner conversion. Fixed beams do not animate the arm.

### Implementation world-level-defaults

[Apply worldspawn defaults before class dispatch](#scope-world-level-defaults)

- **JK2SP, JK3SP** · partial · `world.level-defaults.sp.owner1` · `src/game/Game_local.cpp:idGameLocal::LoadMap`. Q4 parses the map before script startup. JKX resolves title from entity zero and separates campaign state there. Compare additional worldspawn defaults independently of title.
- **JK2MP, JK3MP** · partial · `world.level-defaults.mp.owner2` · `src/game/Game_local.cpp:idGameLocal::LoadMap`. Q4 parses the map before script startup. JKX resolves title from entity zero and separates campaign state there. Compare additional worldspawn defaults independently of title.

### Implementation world-light-owner

[Bind a dynamic light to its named owner](#scope-world-light-owner)

- **JK2SP, JK3SP** · missing. The missing misc_dlight binding also removes its deferred ownername lookup. Static light placement cannot follow a moving owner.

### Implementation world-light-switch

[Switch named light styles](#scope-world-light-switch)

- **JK2SP, JK3SP, JK3MP** · missing. Converted light volumes have no switch_style or style_off binding. Activating an idLight cannot switch the shared named style indices or run the retail style sequence for all affected lights.

### Implementation world-lightning-strike

[Schedule environmental lightning strikes](#scope-world-lightning-strike)

- **JK3MP** · missing. ReadAcademyScenery omits trigger_lightningstrike. No repeated map strike is scheduled through the Force attack path.

### Implementation world-map-shooter

[Launch projectiles from activated map shooters](#scope-world-map-shooter)

- **JK2SP, JK2MP, JK3SP, JK3MP** · missing. Entity admission lacks the retail shooter classes. A player or NPC projectile launcher cannot fire on target activation without a map shooter owner.

### Implementation world-map-turret

[Acquire and fire from a map turret](#scope-world-map-turret)

- **JK2SP** · partial · `world.map-turret.sp.owner1` · `src/game/jkx/sp/ai/CeilingTurret.cpp:jkxCeilingTurret::Think`. Kejim turret conversion connects tracking, barrel pitch and firing to the ceiling turret. Other base and head variants remain unestablished. See a34de17f2.
- **JK3SP, JK3MP** · missing. ReadAcademyScenery skips ordinary misc_turret and misc_ns_turret. The ceiling turret binding is scoped to the Outcast encounters.

### Implementation world-marker-expiry

[Expire temporary origin markers](#scope-world-marker-expiry)

- **JK2SP** · missing. PrepareCampaignRunners consumes info_null as an aim vector for selected beams and effects before the map loads. No temporary entity survives to be freed at START_TIME_REMOVE_ENTS.
- **JK3SP** · missing. ReadAcademyScenery omits info_null. It cannot provide the temporary origin until delayed removal or apply the explicit immediate-free flag on spawn.

### Implementation world-model-throw

[Throw a model toward target four](#scope-world-model-throw)

- **JK3SP** · missing. The Academy model pass has no target4 throw request. Ordinary target propagation cannot launch the source model toward a fourth destination.

### Implementation world-model-toggle

[Consume a model switch and fire its outputs](#scope-world-model-toggle)

- **JK2SP, JK3SP** · partial · `world.model-toggle.sp.owner1` · `src/game/Misc.cpp:idStaticEntity::Event_Activate`. The alternate-model branch validates the new model and swaps it, then returns. The operation can toggle back without consuming a use or forwarding the model activation targets.

### Implementation world-mover-push

[Carry pushed entities or roll back the mover team](#scope-world-mover-push)

- **JK2SP, JK3SP** · implemented · `world.mover-push.sp.owner1` · `src/game/Entity.cpp:idEntity::RunPhysics`. Parametric movement performs ClipPush. The team physics loop restores pushed positions on obstruction before notifying the blocker, preserving rollback through native Q4 execution.
- **JK2MP** · missing. RunPhysics dispatches blockage and restores a native team after failed physics. The Outcast arena parser exports trails and pickups without binding func_door, func_plat or func_train as movers. Those source brushes cannot carry or roll back an actor through that solver.
- **JK3MP** · implemented · `world.mover-push.mp.owner2` · `src/game/Entity.cpp:idEntity::RunPhysics`. Parametric movement performs ClipPush. The team physics loop restores pushed positions on obstruction before notifying the blocker, preserving rollback through native Q4 execution.

### Implementation world-mover-start

[Begin a delayed mover trajectory](#scope-world-mover-start)

- **JK2SP** · partial · `world.mover-start.sp.owner1` · `src/game/jkx/sp/entity/MovingBeamTarget.cpp:jkxMovingBeamTarget::BeginLeg`. Event_Start and Event_Activate begin a beam train leg. BeamOrigin applies linear or eased travel from legStart. This is immediate, without the path_corner wait callback or flag 2048 visibility restoration.
- **JK2MP** · missing. Think_BeginMoving is scheduled when Reached_Train reaches a path_corner with wait. Neither ordinary MP arenas nor Academy scenery assemble train corners. The MP delay key on doors and platforms in Q3Map.cpp does not restart a staged train trajectory.
- **JK3SP** · missing. Think_BeginMoving is scheduled when Reached_Train reaches a path_corner with wait. Neither ordinary MP arenas nor Academy scenery assemble train corners. The MP delay key on doors and platforms in Q3Map.cpp does not restart a staged train trajectory.
- **JK3MP** · missing. Think_BeginMoving is scheduled when Reached_Train reaches a path_corner with wait. Neither ordinary MP arenas nor Academy scenery assemble train corners. The MP delay key on doors and platforms in Q3Map.cpp does not restart a staged train trajectory.

### Implementation world-mover-team-sync

[Synchronize linked mover trajectories](#scope-world-mover-team-sync)

- **JK2SP, JK3SP** · partial · `world.mover-team-sync.sp.owner1` · `src/game/Mover.cpp:idMover_Binary::MatchActivateTeam`. Q4 walks the activation chain and applies the same mover state and time to its members. Check initial trajectory setup on nonbinary movers.
- **JK2MP** · missing. Mover team matching needs spawned binary members and a master before applying the initial state. The Outcast MP arena path emits no linked binary mover definitions, leaving no team for native state propagation.
- **JK3MP** · partial · `world.mover-team-sync.mp.owner2` · `src/game/Mover.cpp:idMover_Binary::MatchActivateTeam`. Q4 walks the activation chain and applies the same mover state and time to its members. Check initial trajectory setup on nonbinary movers.

### Implementation world-mover-teams

[Assign mover masters and team chains](#scope-world-mover-teams)

- **JK2SP, JK3SP** · partial · `world.mover-teams.sp.owner1` · `src/game/Mover.cpp:idMover_Binary::JoinActivateTeam`. Native binary movers join a master activation chain. Confirm authored team membership survives conversion outside the binary mover path.
- **JK2MP** · missing. G_FindTeams consumes the mover team key before initial synchronization. The Outcast world export skips campaign runners and does not translate brush team keys into native mover grouping. Arena team metadata describes match support instead.
- **JK3MP** · partial · `world.mover-teams.mp.owner2` · `src/game/Mover.cpp:idMover_Binary::JoinActivateTeam`. Native binary movers join a master activation chain. Confirm authored team membership survives conversion outside the binary mover path.

### Implementation world-nav-markers

[Size and orient navigation goal markers](#scope-world-nav-markers)

- **JK2SP, JK3SP** · partial · `world.nav-markers.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::NavGoalOverlapsAt`. NavGoalSize converts widths 16/8/4/2/1 into info_map_marker with radius. ReachedGoal passes the hull to NavGoalOverlapsAt (4d4b1a630). Goal-facing parity remains unverified.
- **JK3MP** · partial · `world.nav-markers.mp.owner1` · `src/tools/q3converter/Q3Convert.cpp:ReadAcademyScenery`. ReadAcademyScenery imports waypoint_navgoal sizes and explicit radius into info_map_marker (5c80b21fe). MP path calculation lacks the waypoint_small and ordinary waypoint hulls and radial probes. The separate .wnt bot graph does not supply these checks.

### Implementation world-origin-marker

[Retain origins for later target lookup](#scope-world-origin-marker)

- **JK2SP** · partial · `src/tools/q3converter/Q3Convert.cpp:PrepareCampaignRunners`. PrepareCampaignRunners preserves named Jan and Kyle info_notnull focus points as q3_look_point markers. Selected target_position aim references become coordinates only. General marker retention is incomplete. Bound through `world.origin-marker.sp.candidate`.
  - Merged structure, different call tree. Both retail spawners retain the origin with G_SetOrigin. The Jan and Kyle focus path (d0b163e77) emits look points. Tube bursts read target_position during conversion, normalize an aim axis and reject coincident targets. The original marker need not survive for later lookups.
  - `SP_info_notnull → PrepareCampaignRunners [if ( lookPoint )] / SP_target_position → PrepareCampaignRunners [if ( coolantSteam || tubeBurst )]`
- **JK2MP, JK3MP** · missing. Arena conversion retains spawns and .wnt nodes but has no general info_camp, info_notnull or target_position branch preserving authored names and origins as addressable entities.
- **JK3SP** · missing. ReadAcademyScenery admits ref_tag and navgoal entities but drops info_notnull and target_position. A named origin from either class is unavailable to other entities.

### Implementation world-panel-turret

[Run an activated panel turret](#scope-world-panel-turret)

- **JK2SP, JK3SP** · missing. No misc_panel_turret spawn path. The ceiling turret's tracking loop cannot consume a panel-specific activation or death sequence.

### Implementation world-pendulum

[Select pendulum period and initial phase](#scope-world-pendulum)

- **JK2SP, JK2MP, JK3SP, JK3MP** · missing. The imported entity list never emits func_pendulum. Native pendulum initialization cannot select an authored period for those brushes.

### Implementation world-planted-bomb

[Arm a planted model bomb on use](#scope-world-planted-bomb)

- **JK3SP** · missing. The Academy actor and scenery import omits misc_model_bomb_planted. Deployable commands cannot arm the map model.

### Implementation world-platform

[Raise and hold platforms on contact](#scope-world-platform)

- **JK2SP, JK2MP, JK3SP** · missing. The converter's func_plat admission requires the Academy multiplayer branch. A scripted campaign elevator cannot supply those automatic platform triggers.
- **JK3MP** · partial · `world.platform.mp.owner1` · `src/game/Mover.cpp:idPlat::Event_Touch`. Academy arena conversion emits func_plat with lift movement. Native contact starts travel. Check hold and edge-trigger behavior separately. See 85d03a93a.

### Implementation world-player-use-gate

[Change direct player usability by script](#scope-world-player-use-gate)

- **JK2SP, JK3SP** · partial · `world.player-use-gate.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::Event_SetActor`. The actor setter stores actor_player_usable. The player interaction path checks it before allowing a targeted use. Confirm other usable entity categories separately.
- **JK3MP** · missing. The actor setter is in the campaign script path. SiegeTarget does not provide a player-usable script flag change for a server NPC.

### Implementation world-portable-use

[Handle player use of a deployed sentry](#scope-world-portable-use)

- **JK2SP, JK3SP** · missing. jkxPortableSentry registers no activation callback. Its Think loop runs after deployment without the pas_use switch that suspends and resumes sentry thinking.

### Implementation world-portal-camera

[Link a portal surface to its remote camera](#scope-world-portal-camera)

- **JK2SP, JK2MP, JK3SP, JK3MP** · missing. BindWorldMirror explicitly rejects a matching misc_portal_surface with a nonempty target. The conversion retains reflections without selecting a remote camera or cycling its aim.

### Implementation world-rail-lock

[Reserve and release the center rail lane](#scope-world-rail-lock)

- **JK3SP** · missing. There is no Academy rail lane reservation state at vehicle admission. Pilot avoidance does not reserve a scripted center track.

### Implementation world-rail-occupancy

[Select unoccupied cells for rail traffic](#scope-world-rail-occupancy)

- **JK3SP** · missing. The scenery pass does not build the authored rail traffic grid. AAS movement cannot decide which rail cells accept a new vehicle.

### Implementation world-random-map-spawn

[Spawn additional entities during random map generation](#scope-world-random-map-spawn)

- **JK3MP** · missing. Raven exports a dedicated RMG callback that parses another entity string and immediately spawns it. JKX loads a fixed converted entity set. There is no random mission generator feeding additional spawn strings to the Q4 game module.
- **JK3SP** · missing. Raven exports a dedicated RMG callback that parses another entity string and immediately spawns it. JKX loads a fixed converted entity set. There is no random mission generator feeding additional spawn strings to the Q4 game module.

### Implementation world-random-target

[Choose a random named target](#scope-world-random-target)

- **JK2SP, JK2MP, JK3SP, JK3MP** · missing. The converter never maps target_random into a native target group. Event_RandomTarget alone cannot choose an authored target on activation.

### Implementation world-replicator

[Create and remove replicator pickups on demand](#scope-world-replicator)

- **JK2SP, JK3SP** · missing. No misc_replicator_item receiver is emitted. Ordinary pickups do not cycle a summoned item on activation.

### Implementation world-rotating

[Toggle rotation and react to brush contact](#scope-world-rotating)

- **JK2SP, JK2MP, JK3SP, JK3MP** · missing. No func_rotating brush admission in the runner or scenery pass. Native idRotater cannot receive this authored touch and toggle contract.

### Implementation world-script-occupancy

[Reject occupied scripted placement or solid restoration](#scope-world-script-occupancy)

- **JK2SP, JK3SP** · partial · `world.script-occupancy.sp.owner1` · `src/game/jkx/common/script/PropertyEvents.inl:TrySolid`. The script event tests CONTENTS_BODY overlaps, returns zero on obstruction and updates mask and contents only on success. Check relocation separately from delayed solid restoration.
- **JK3MP** · missing. TrySolid rejects worlds without a campaign title. The server Siege path does not route ICARUS MoveOwner and solidity requests through the campaign handler.

### Implementation world-secret

[Record a newly found secret](#scope-world-secret)

- **JK2SP** · partial · `world.secret.sp.owner1` · `src/game/Target.cpp:rvTarget_SecretArea::Event_Activate`. Q4 notifies the local player through DiscoverSecretArea. JKX adds the authored sound and Classic notice. Verify repeated activation and total accounting.
- **JK3SP** · missing. The Academy scenery pass skips target_secret. The notice in the native target cannot run without a converted trigger.

### Implementation world-security-key-grant

[Store named keys on acquisition](#scope-world-security-key-grant)

- **JK2SP** · partial · `world.security-key-grant.sp.owner1` · `src/game/Player.cpp:idPlayer::GiveInventoryItem`. Converted Kejim key pickups enter Q4 inventory dictionaries with a name consumed by the security panel. Compare duplicate grants and slot capacity with Raven.
- **JK3SP** · missing. The converted security key and panel pairing requires the Outcast campaign. Generic inventory does not generate Academy key bindings.

### Implementation world-server-shake

[Select recipients of a map camera shake](#scope-world-server-shake)

- **JK3MP** · missing. The Siege receiver sends objective targets but lacks a target_screenshake entry to distribute area or global shake.

### Implementation world-ship-boundary

[Redirect ships at a flight boundary](#scope-world-ship-boundary)

- **JK3MP** · missing. codemp registers trigger_shipboundary for active flight enforcement. Academy arena conversion has no boundary target or traveltime binding and WriteCampaignVehicles rejects MP before a fighter can receive a turn deadline.
- **JK3SP** · inactive. Academy archive code/game/g_trigger.cpp:1400 and OpenJK leave touchF_shipboundary_touch commented out. The registered spawner validates target and traveltime and links the volume, but no other caller invokes its ship redirect decision.

### Implementation world-skeletal-model

[Initialize an animated skeletal world model](#scope-world-skeletal-model)

- **JK2SP, JK3SP** · missing. The placed scenery and actor import paths do not admit misc_model_ghoul and its world-model defaults or animation requests.

### Implementation world-skeletal-turret

[Drive a skeletal turret through bone aiming](#scope-world-skeletal-turret)

- **JK3MP** · missing. No misc_turretG2 admission in ReadAcademyScenery. The aircraft and campaign turret paths cannot provide its bone-aiming state.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `world.skeletal-turret.sp.owner1` · `src/game/jkx/sp/ai/CeilingTurret.cpp:jkxCeilingTurret::ApplyBarrelPitch`. Spawn resolves Bone_body and a muzzle joint. Think applies interpolated pitch through SetJointAxis, rotates the base for yaw and obtains the muzzle transform for Fire. The exact pose update and bolt timing versus turret_aim remain unverified.
- **JK3SP** · missing. SP_misc_turret requires a spawned animated cannon with pitch and firing bone updates. ReadAcademyScenery omits that class. CeilingTurret::Spawn rejects GAME_JK3, so its existing aiming path cannot own Academy turbo-laser joints.

### Implementation world-speaker

[Start or toggle an authored speaker](#scope-world-speaker)

- **JK2SP** · partial · `world.speaker.sp.owner1` · `src/game/Sound.cpp:idSound::Event_Trigger`. Q4 handles normal speaker playback. JKX adds the campaign activator emitter and cinematic loop policy. Verify target_speaker coverage outside the bound campaign sound sets.
- **JK2MP** · missing. The converter reads named target_speaker runners and map-specific soundsets for campaign export. Outcast arenas bypass that pass and emit no speaker entity for a target activation to start or toggle.
- **JK3SP, JK3MP** · missing. ReadAcademyScenery admits fx_runner but drops target_speaker. Neither a native speaker binding nor a script callback preserves its named activation, looping and activator playback.

### Implementation world-spectator-door

[Handle spectator contact with door triggers](#scope-world-spectator-door)

- **JK2MP, JK3MP** · Both MP variants dispatch automatic trigger overlaps through `world.spectator-door.mp.w3`. Academy also checks the destination hull and area. [Evidence](#w8-arena-door-contacts).

### Implementation world-spotlight

[Track and toggle an aimed spotlight](#scope-world-spotlight)

- **JK2SP, JK3SP** · missing. The campaign importers omit misc_spotlight. A fixed projected light receives no runtime target tracking or toggle.

### Implementation world-static-model

[Resolve the static model at spawn](#scope-world-static-model)

- **JK3SP** · partial · `world.static-model.sp.owner1` · `src/tools/q3converter/Q3Convert.cpp:ReadPlacedModel`. ReadAcademyScenery routes misc_model_static through ReadPlacedModel and static MD3 export. Translation, orientation and scale survive, but the model zoffset key does not.
- **JK3MP** · partial · `world.static-model.mp.owner1` · `src/tools/q3converter/Q3Convert.cpp:ReadPlacedModel`. The server frees misc_model_static, while cg_spawn.c places it client-side. ReadPlacedModel imports placement but omits zoffset and favors nonzero uniform scale over the client vector-first rule.

### Implementation world-static-use

[Toggle a static brush on activation](#scope-world-static-use)

- **JK2SP** · partial · `world.static-use.sp.owner1` · `src/game/Misc.cpp:idStaticEntity::Event_Activate`. PrepareCampaignRunners accepts the scripted endframe subset. The shader_frames branch of Event_Activate advances frames and can fire named targets (e04f804c6). It rejects the generic SWITCH_SHADER flag and use-script combination.
- **JK2MP** · missing. Outcast SP_func_static in CODE-mp/game/g_mover.c calls InitMover, installing Use_BinaryMover and Reached_BinaryMover. Generated static render geometry lacks that linked use/reach pair and no MP source-class import installs it.
- **JK3SP, JK3MP** · missing. ReadAcademyScenery handles script-addressable func_static as a mover. That binding does not implement the shader switch and target dispatch on ordinary func_static use.

### Implementation world-station-damage

[React to damage at a recharge station](#scope-world-station-damage)

- **JK2SP, JK3SP** · missing. The converted floor station handles resource transfer and stopping. It has no station_pain response for damaging the unit.

### Implementation world-strip-powerups

[Remove powerups when a target fires](#scope-world-strip-powerups)

- **JK2MP, JK3MP** · missing. The arena importers do not expose target_remove_powerups. Powerup timers expiring on their own cannot implement an explicit strip.

### Implementation world-submap

[Transform and populate nested BSP entities](#scope-world-submap)

- **JK3MP** · missing. SP_misc_bsp spawns a nested entity set with transformed coordinates and aliases. The converter reads the selected scene BSP without recursively instantiating nested worldspawn and child spawn variables. Static placed models do not transfer child entity identities.
- **JK3SP** · missing. SP_misc_bsp spawns a nested entity set with transformed coordinates and aliases. The converter reads the selected scene BSP without recursively instantiating nested worldspawn and child spawn variables. Static placed models do not transfer child entity identities.

### Implementation world-target-give

[Grant linked items to an activator](#scope-world-target-give)

- **Initial finding across all four variants** · Imported targets omitted target_give. Native idTarget_Give could not grant a linked retail pickup without a source binding.
- **JK2MP, JK3MP** · [UseTargetGive](../../src/game/jkx/entity/TargetActions.inl "UseTargetGive") now routes eligible items to the server pickup owner and unlinks the target even on refusal. Item-specific power rules remain with their consumers.
- **JK2SP, JK3SP** · partial. See [single-use grants](#w8-single-use-campaign-grants), [instant medpacs](#w8-instant-health-pickups) and [remaining saber handoff checks](#w8-galak-armor-grants).

### Implementation world-target-kill

[Kill the activating entity](#scope-world-target-kill)

- **JK2SP, JK2MP, JK3SP, JK3MP** · missing. No target_kill admission for the map chain. ICARUS named kill selects a different victim and cannot substitute for killing the activator.

### Implementation world-target-music

[Request authored music through a target](#scope-world-target-music)

- **JK2SP** · partial · `world.target-music.sp.owner1` · `src/game/jkx/jk2sp/script/CinematicMusic.cpp:jkxCinematicMusic::Event_Activate`. Kejim music02 and restart_music02 become cinematicMusic targets. Event_Activate checks s_shader and replaces the score cue or plays directly (e8c93c103). Other authored targets lack this binding.
- **JK3SP, JK3MP** · missing. jkxCinematicMusic::Event_Activate returns for multiplayer or a non-Outcast world. ReadAcademyScenery does not import target_play_music. Yavin startup music uses a separate score path.

### Implementation world-target-parameters

[Copy authored parameters to an activator](#scope-world-target-parameters)

- **JK2SP, JK3SP** · missing. No target_change_parm receiver is emitted to copy authored fields before forwarding. Script parameter assignment operates on a different request.

**M1 update.** W1 superseded the missing receiver finding. [ChangeParms](../../src/game/jkx/entity/WorldTarget.cpp "jkxWorldTarget::ChangeParms") still selects nonempty slots and disables an empty target on spawn. [SetParm](../../src/game/jkx/script/Parameter.h "SetParm") now supplies the same bounded write to targets and [script receivers](jkx-mission-source-inventory.md#m1-typed-expressions). A spawn increment starts from zero. A use increment starts from the activator's current value. Academy server SET_PARM support introduces no multiplayer target_change_parm entity.

### Implementation world-target-print

[Select recipients of a target print](#scope-world-target-print)

- **JK2SP, JK2MP, JK3SP, JK3MP** · missing. The map target allowlists omit target_print. Subtitle and center-message routines have no recipient selection for this target.

### Implementation world-target-push

[Impulse an activator on target use](#scope-world-target-push)

- **JK2SP, JK2MP, JK3SP, JK3MP** · missing. No target_push use receiver is generated. A pad touch applies its own eligibility rules and cannot replace a use event.

### Implementation world-target-score

[Award points from a score target](#scope-world-target-score)

- **JK2SP, JK2MP, JK3SP, JK3MP** · missing. The map importers skip target_score. Match kill scoring receives no level target award and campaign AddScore reachability is separate.

### Implementation world-target-teleport

[Teleport an activator via target chains](#scope-world-target-teleport)

- **JK2SP, JK2MP, JK3SP, JK3MP** · missing. A retail target_teleporter is not converted into a use receiver. Native teleport and touch volumes cannot deliver that activation.

### Implementation world-team-locations

[Publish location markers for team reporting](#scope-world-team-locations)

- **JK2MP, JK3MP** · missing. ReadMultiplayerArena imports teams and routes without emitting target_location markers for the server to link and publish.

### Implementation world-teleport-mover

[Redirect a moving object through a teleport](#scope-world-teleport-mover)

- **JK3SP** · missing. trigger_teleporter_touch redirects a non-client through TeleportMover, preserving delta length and applying absolute or relative angles. idPlayerStart::Event_TeleportEntity receives no Raven mover trigger link or snap setting in the campaign map writer.
- **JK2SP** · missing. trigger_teleporter_touch redirects a non-client through TeleportMover, preserving delta length and applying absolute or relative angles. idPlayerStart::Event_TeleportEntity receives no Raven mover trigger link or snap setting in the campaign map writer.

### Implementation world-tie-bomb

[Drop bombs and resolve bomber hits](#scope-world-tie-bomb)

- **JK3SP** · missing. Academy g_breakable assigns thinkF_TieBomberThink and invokes TieFighterUse for attacks. The JKX scenery path does not install bomber think/use callbacks or create a falling TouchTieBomb projectile. Ordinary breakable splash has no flyover timing.

### Implementation world-toggle-wall

[Toggle a wall and restore occupancy](#scope-world-toggle-wall)

- **JK2SP** · partial · `world.toggle-wall.sp.owner1` · `src/game/Misc.cpp:idStaticEntity::Event_Activate`. PrepareCampaignRunners recognizes the core, generator and exit fields. Q3Map emits solid func_static with an explicit hide key so native activation toggles visibility. Generic func_wall and its area portal policy remain unbound.
- **JK3SP, JK3MP** · missing. ReadAcademyScenery accepts func_door and scripted func_static but lacks the func_wall admission branch used for Kejim force fields.

### Implementation world-train-route

[Advance a train through path corners](#scope-world-train-route)

- **JK2SP** · partial · `world.train-route.sp.owner1` · `src/game/jkx/sp/entity/MovingBeamTarget.cpp:jkxMovingBeamTarget::BeginLeg`. ReadKejimBeamTrain and ReadSecurityAimPath bind selected corners. BeginLeg advances, dispatches departure targets and computes duration, including configured loops. General brush trains and their damage-triggered stops remain unsupported.
- **JK2MP** · missing. The Outcast g_spawn table registers func_train and path_corner. The normal MP export lacks both train and corner bindings. The Kejim beam special case in campaign preparation cannot construct an arena route.
- **JK3SP, JK3MP** · missing. ReadAcademyScenery does not build func_train/path_corner chains. The Outcast beam target rejects this variant, and scripted func_mover playback supplies no automatic corner traversal.

### Implementation world-trigger-always

[Fire automatic targets after initialization](#scope-world-trigger-always)

- **JK2SP, JK2MP, JK3SP, JK3MP** · missing. No trigger_always receiver is installed. Starting a campaign script automatically does not activate arbitrary authored target lists.

### Implementation world-trigger-rearm

[Rearm, clear or retire an activated trigger](#scope-world-trigger-rearm)

- **JK2SP, JK3SP** · partial · `world.trigger-rearm.sp.owner1` · `src/game/Trigger.cpp:idTrigger_Multi::Event_Touch`. The native trigger filters repeated contact and schedules activation. Check manual use, clear-on-exit and cooldown ordering in the retail trigger subclasses.
- **JK2MP** · missing. idTrigger_Multi supports EV_Activate and EV_TriggerAction. The Outcast arena export supplies no trigger_multiple runner carrying target links, one-shot or wait values, leaving no manual activation or rearm event for that brush.
- **JK3MP** · partial · `world.trigger-rearm.mp.owner2` · `src/game/Trigger.cpp:idTrigger_Multi::Event_Touch`. The native trigger filters repeated contact and schedules activation. Check manual use, clear-on-exit and cooldown ordering in the retail trigger subclasses.

### Implementation world-trigger-timer

[Start or stop a repeating timer target](#scope-world-trigger-timer)

- **JK2SP, JK2MP, JK3SP, JK3MP** · missing. The converter does not emit a func_timer from the retail brushes. Native timer triggers cannot toggle this target chain without registration.

### Implementation world-trip-mine

[Activate a mine placed by the map](#scope-world-trip-mine)

- **JK2SP** · implemented · `world.trip-mine.sp.owner1` · `src/game/jkx/sp/weapon/TripMine.cpp:jkxTripMine::Event_Toggle`. PrepareCampaignRunners reads the start flag and target name. Event_Mount establishes the armed state and Event_Toggle changes it on activation for supported placed mines.
- **JK3SP** · missing. The Academy scenery allowlist omits misc_trip_mine. Weapon deployment does not restore an authored mine at map load.

### Implementation world-turret-respawn

[Rebuild the destroyed skeletal turret](#scope-world-turret-respawn)

- **JK3MP** · missing. The missing skeletal turret receiver also removes its death-to-respawn deadline and equipment reset.

### Implementation world-usable-damage

[Route damage to usable brush callbacks](#scope-world-usable-damage)

- **JK2SP, JK3SP, JK3MP** · missing. Q3Map emits damage health and paintarget in the breakable branch. Converted func_usable activation and visibility bindings do not install the pain or lethal use callbacks.
- **JK2MP** · missing. The Outcast arena import skips the campaign func_usable runner. jkxSiegeBrush can activate pain and death targets in Academy Siege only. No ordinary Outcast MP usable brush receives damage callbacks.

### Implementation world-usable-obstacle

[Classify a removable usable obstruction](#scope-world-usable-obstacle)

- **JK2SP, JK3SP** · partial · `world.usable-obstacle.sp.owner1` · `src/game/jkx/entity/ToggleFloor.cpp:jkxToggleFloor::SetBlocked`. Converted toggle floors install and remove a native route obstacle on hide and show. This handles dynamic obstruction but does not classify all removable usables before route selection.
- **JK3MP** · missing. codemp g_nav tests named func_usable blockers lacking EF_SHADER_ANIM and spawnflag 8. JKX MP IsRouteLift evaluates binary travel and WAITFORFUNC markers. SiegeBrush activation never asks navigation to classify a usable as removable.

### Implementation world-usable-visibility

[Set usable brush visibility from a script](#scope-world-usable-visibility)

- **JK2SP, JK3SP** · partial · `world.usable-visibility.sp.owner1` · `src/game/jkx/common/script/PropertyEvents.inl:idEntity::Event_SetBrushVisible`. Q3Icarus emits jkxSetBrushVisible. The property event changes display on shader-frame brushes and restores clipping for aim controls. Other usable brushes are rejected.
- **JK3MP** · missing. Event_SetBrushVisible explicitly rejects multiplayer. Siege activation does not supply the ICARUS display setter.

### Implementation world-vacuum

[Apply vacuum exposure on entering space](#scope-world-vacuum)

- **JK3MP** · missing. codemp g_spawn registers trigger_space. The Academy MP brush selector has no space volume and the MP player frame has no corresponding exposure timer. Timed death in a falling hurt volume is a different hazard.
- **JK3SP** · inactive. In archive code/game/g_trigger.cpp:1343 and OpenJK SP_trigger_space links a trigger but leaves touchF_space_touch commented out. No second registration or caller supplies the exposure test. The active MP space trigger is a separate path.

### Implementation world-visibility-trigger

[Activate an entity from player visibility](#scope-world-visibility-trigger)

- **JK2SP, JK3SP** · missing. The map entity filters do not admit trigger_visible. Renderer visibility alone never fires its gameplay targets.

### Implementation world-weapon-shooter

[Manage a temporary weapon shooter and its aim](#scope-world-weapon-shooter)

- **JK3SP, JK3MP** · missing. The Academy importer omits misc_weapon_shooter and cannot create its temporary firing client or run aim updates.

### Implementation world-weather

[Configure environmental weather at spawn](#scope-world-weather)

- **JK2SP** · missing. PrepareCampaignRunners handles selected effect runners without the rain, snow or cloud-layer spawners. No authored weather activation reaches the renderer.
- **JK3SP** · missing. ReadAcademyScenery omits precipitation, wind and weather zones, puff and cloud spawners. Foliage wind cannot execute these world effects or the rain fog-flash timer.
- **JK3MP** · missing. The MP rain, snow, wind and spacedust effect commands have no imported binding in ReadAcademyScenery. The retail server weather-zone stub only frees the entity.

### Implementation world-welder

[Run an activated welder effect](#scope-world-welder)

- **JK2SP, JK3SP** · missing. No misc_model_welder entity is admitted. Particle support alone cannot schedule the use-controlled welding cycle.

## Open outcome review at d4b7b7584

These findings trace the remaining open outcomes to active callers or missing dependencies. Each block identifies the primary owner for comparison. Source findings do not establish runtime verification.

### Review world-jump-pad

- **JK3MP** · missing. rvJumpPad::Event_FindTargets can derive a launch vector and Think evaluates the native force field. Neither campaign runner preparation, Academy brush selection nor ExportArenaItems emits a jump pad or force field with the trigger_push target. No Raven touch can reach the native launch. [Prior evidence](#push-and-teleport-volumes)
- **JK2MP** · missing. rvJumpPad::Event_FindTargets can derive a launch vector and Think evaluates the native force field. Neither campaign runner preparation, Academy brush selection nor ExportArenaItems emits a jump pad or force field with the trigger_push target. No Raven touch can reach the native launch. [Prior evidence](#push-and-teleport-volumes)
- **JK3SP** · missing. rvJumpPad::Event_FindTargets can derive a launch vector and Think evaluates the native force field. Neither campaign runner preparation, Academy brush selection nor ExportArenaItems emits a jump pad or force field with the trigger_push target. No Raven touch can reach the native launch. [Prior evidence](#push-and-teleport-volumes)
- **JK2SP** · missing. rvJumpPad::Event_FindTargets can derive a launch vector and Think evaluates the native force field. Neither campaign runner preparation, Academy brush selection nor ExportArenaItems emits a jump pad or force field with the trigger_push target. No Raven touch can reach the native launch. [Prior evidence](#push-and-teleport-volumes)

### Review world-teleporter

- **JK3MP** · missing. idPlayerStart::Event_Teleport is registered for EV_Activate. The native map writer emits player starts but supplies no trigger_teleport source or activation link delivering its toucher to that event. A spawn point alone never applies Raven teleporter touch eligibility. [Prior evidence](#push-and-teleport-volumes)
- **JK2MP** · missing. idPlayerStart::Event_Teleport is registered for EV_Activate. The native map writer emits player starts but supplies no trigger_teleport source or activation link delivering its toucher to that event. A spawn point alone never applies Raven teleporter touch eligibility. [Prior evidence](#push-and-teleport-volumes)
- **JK3SP** · missing. idPlayerStart::Event_Teleport is registered for EV_Activate. The native map writer emits player starts but supplies no trigger_teleport source or activation link delivering its toucher to that event. A spawn point alone never applies Raven teleporter touch eligibility. [Prior evidence](#push-and-teleport-volumes)
- **JK2SP** · missing. idPlayerStart::Event_Teleport is registered for EV_Activate. The native map writer emits player starts but supplies no trigger_teleport source or activation link delivering its toucher to that event. A spawn point alone never applies Raven teleporter touch eligibility. [Prior evidence](#push-and-teleport-volumes)

### Review world-door-unlock

- **JK2SP, JK3SP** · Clear locks and update linked door activation state · partial · `src/game/Mover.cpp:idDoor::Event_Activate` · `world.door-unlock.sp.review1`. Event_Activate clears the lock via Lock(0) and updates buddies but does not clear non-toggle target names in the retail chain. [Prior evidence](#scope-world-door-unlock)
- **JK3MP** · Clear locks and update linked door activation state · partial · `src/game/Mover.cpp:idDoor::Event_Activate` · `world.door-unlock.mp.review2`. Event_Activate clears the lock via Lock(0) and updates buddies but does not clear non-toggle target names in the retail chain. [Prior evidence](#scope-world-door-unlock)

### Review world-dropped-item-motion

- **JK2SP, JK3SP** · Advance dropped pickups through bounce and no-drop removal · partial · `src/game/Item.cpp:idItem::Think` · `world.dropped-item-motion.sp.review1`. NPC death spawns dropped items. Think runs native physics and updates the trigger on TH_PHYSICS without a retail NODROP-before-bounce test. [Prior evidence](#scope-world-dropped-item-motion)
- **JK2MP** · Advance dropped pickups through bounce and no-drop removal · partial · `src/game/Item.cpp:idMoveableItem::Think` · `world.dropped-item-motion.mp.review2`. The def_toss items use idMoveableItem and native physics after launch. No NODROP removal precedes collision response. [Prior evidence](#scope-world-dropped-item-motion)
- **JK3MP** · missing. Killed can call DropWeapon, but it returns before spawn without def_dropItem. Neither converted nor tracked JKX weapon definitions supply that key. The 0bc06fe40 pull-disarm path also returns before DropItem because player_academy_mp inherits player_jaden without def_toss slots. Static arena pickups do not start a dropped trajectory. [Prior evidence](#scope-world-dropped-item-motion)

### Review world-fighter-flyby

- **JK3SP** · missing. Academy comments out the old g_breakable think assignment but g_main still runs TieFighterThink for ET_MOVER with the test/mikeg/tie_fighter.md3 model. Neither Academy scenery import nor the JKX mover frame dispatches that model-specific attack. [Prior evidence](#scope-world-fighter-flyby)
- **JK2SP** · missing. Outcast 85f5846 assigns thinkF_TieFighterThink in g_breakable and invokes TieFighterThink from the mover frame. The JKX campaign breakable import has no corresponding model test or recurring flyby action. Drawing the MD3 does not schedule fire. [Prior evidence](#scope-world-fighter-flyby)

### Review world-goodie-unlock

- **JK2SP** · Consume a goodie key to unlock a mover · implemented · `src/game/Mover.cpp:idDoor::Event_Activate` · `world.goodie-unlock.sp.review1`. The Kejim supply conversion supplies supply_inventory_name. Event_Activate requires a player and closed mover, fails without the key and removes the matching inventory item once before opening. [Prior evidence](#scope-world-goodie-unlock)
- **JK3SP** · missing. Misc.cpp gates the security_key inventory branch on GAME_JK2. The datapad goodie_key entry reads display state only. The shared door and navigation checks have no Academy goodie count test or decrement. [Prior evidence](#scope-world-goodie-unlock)

### Review world-item-launch

- **JK2SP, JK3SP** · Launch dropped items relative to actor facing · partial · `src/game/ai/AI.cpp:idAI::Killed` · `world.item-launch.sp.review1`. Killed spawns def_drops at the bounds center and sets angular velocity. It omits the directed yaw and upward launch of Drop_Item. [Prior evidence](#scope-world-item-launch)
- **JK2MP** · Launch dropped items relative to actor facing · partial · `src/game/Player.cpp:idPlayer::DropItem` · `world.item-launch.mp.review2`. TossClientWeapon passes the pull velocity to DropItem. The native fallback uses random direction rather than the retail yaw offset. [Prior evidence](#scope-world-item-launch)
- **JK3MP** · missing. The default DropItem velocity is random and DropWeapon would only pass view-relative velocity for a living player with def_dropItem. No JKX weapon declares it. ApplyThrow requires def_toss slots available on player_outcast_mp only and aims toward the pulling player rather than the Raven item angle. [Prior evidence](#scope-world-item-launch)

### Review world-npc-relocation

- **JK3SP** · Invalidate NPC route state on origin reassignment · missing. Teleport resets velocity and blade continuity but neither it nor SetOrigin clears the NPC destination and cached route on arbitrary relocation. [Prior evidence](#scope-world-npc-relocation)

### Review world-object-slope

- **JK2SP, JK2MP, JK3SP, JK3MP** · Align settled bodies and objects to the support plane · missing. No support-normal pitch and roll adjustment was found for the object update. Rigid-body settling and actor foot IK have different inputs and consumers. [Prior evidence](#scope-world-object-slope)

### Review world-object-trajectory

- **JK2SP, JK3SP** · Advance loose world objects and resolve blocked motion · partial · `src/game/Entity.cpp:idEntity::RunPhysics` · `world.object-trajectory.sp.review1`. RunPhysics advances active objects and handles blocking with the native physics owner. It does not establish Raven object-specific impact and trajectory restart rules. [Prior evidence](#scope-world-object-trajectory)
- **JK2MP, JK3MP** · Advance loose world objects and resolve blocked motion · partial · `src/game/Entity.cpp:idEntity::RunPhysics` · `world.object-trajectory.mp.review2`. RunPhysics advances active objects and handles blocking with the native physics owner. It does not establish Raven object-specific impact and trajectory restart rules. [Prior evidence](#scope-world-object-trajectory)

### Review world-rail-schedule

- **JK3SP** · missing. g_main schedules Rail_Update separately from normal mover physics. ReadAcademyScenery admits doors and scripted static movers, with no imported rail membership, passing-sound state or frame scheduler to call Active. [Prior evidence](#scope-world-rail-schedule)

### Review world-shader-remap

- **JK2MP, JK3MP** · Replicate shader remaps with activation time offsets · missing. Target activation lacks a remap table and a replicated shader state update. Local material parameters cannot distribute this substitution. [Prior evidence](#scope-world-shader-remap)

### Review world-spawn-telefrag

- **JK2SP, JK3SP** · Resolve player spawn overlap with telefrag damage · missing. SpawnToPoint gates KillBox on multiplayer to spare the tram. Teleport has a separate call but initial SP placement omits the overlap kill. [Prior evidence](#scope-world-spawn-telefrag)
- **JK2MP, JK3MP** · Resolve player spawn overlap with telefrag damage · implemented · `src/game/Game_local.cpp:idGameLocal::KillBox` · `world.spawn-telefrag.mp.review1`. SpawnToPoint restores the solid mask for a playing MP client and invokes KillBox. Native contact checks exclude self and nondamageable objects before damage_telefrag. [Prior evidence](#scope-world-spawn-telefrag)

### Review world-swept-triggers

- **JK2SP, JK3SP** · Sample trigger contacts along the completed movement segment · missing. TouchTriggers tests current absolute bounds. No sampling loop traverses the old-to-new origin segment, so thin triggers can be crossed between frames. [Prior evidence](#scope-world-swept-triggers)

### Review world-use-trace

- **JK2SP, JK3SP** · Select a reachable use target from the view · partial · `src/game/Player.cpp:idPlayer::UpdateWeapon` · `world.use-trace.sp.review1`. UpdateWeapon tests BUTTON_USE outside cinematics, traces 64 units from the eye and delegates to AimUseControl. It covers converted controls without all retail target branches. [Prior evidence](#scope-world-use-trace)
- **JK2MP, JK3MP** · Select a reachable use target from the view · missing. UsesJediMovementBounds excludes MP from the 64-unit UpdateWeapon trace. Native GUI focus does not provide the retail MP TryUse target and pose selection. [Prior evidence](#scope-world-use-trace)

### Review world-beam-train

- **JK2SP** · Advance a moving target through authored train corners and departure actions · partial · `src/game/jkx/sp/entity/MovingBeamTarget.cpp:jkxMovingBeamTarget::BeginLeg` · `world.beam-train.sp.review1`. BeginLeg fires the departure target and checks for removal before scheduling the next corner. The converter limits paths to Kejim beam trains. [Prior evidence](#reverse-world-beam-train)
- **JK3MP** · missing. Reached_Train depends on Think_SetupTrainTargets chaining path_corner entities. The Kejim beam-specific func_train conversion is inside jk2-runners. Academy scenery and the ordinary MP arena path supply no train chain. Generic doors and lifts cannot consume successive corner targets. [Prior evidence](#reverse-world-beam-train)
- **JK3SP** · missing. Reached_Train depends on Think_SetupTrainTargets chaining path_corner entities. The Kejim beam-specific func_train conversion is inside jk2-runners. Academy scenery and the ordinary MP arena path supply no train chain. Generic doors and lifts cannot consume successive corner targets. [Prior evidence](#reverse-world-beam-train)
- **JK2MP** · missing. Reached_Train depends on Think_SetupTrainTargets chaining path_corner entities. The Kejim beam-specific func_train conversion is inside jk2-runners. Academy scenery and the ordinary MP arena path supply no train chain. Generic doors and lifts cannot consume successive corner targets. [Prior evidence](#reverse-world-beam-train)

### Review world-maglock

- **JK2SP** · Bind a destructible magnetic lock and release its receiver on last lock loss · implemented · `src/game/jkx/entity/Maglock.cpp:jkxMaglock::Event_Link` · `world.maglock.sp.review1`. Event_Link (109b9bf38) traces to a door, resolves its master or trigger and increments lockCount. Killed disables further damage and releases the receiver only at zero. [Prior evidence](#reverse-world-maglock)
- **JK3MP** · missing. 109b9bf38 provides jkxMaglock::Event_Link and Killed for emitted misc_maglock entities. The source-class import is confined to jk2-runners. Academy ReadAcademyScenery omits misc_maglock, so the saber resolver has no authored Academy receiver to unlock. [Prior evidence](#reverse-world-maglock)
- **JK3SP** · missing. 109b9bf38 provides jkxMaglock::Event_Link and Killed for emitted misc_maglock entities. The source-class import is confined to jk2-runners. Academy ReadAcademyScenery omits misc_maglock, so the saber resolver has no authored Academy receiver to unlock. [Prior evidence](#reverse-world-maglock)

### Review world-turret-disruption

- **JK2SP** · Interrupt turret fire after electrical damage · implemented · `src/game/jkx/sp/ai/CeilingTurret.cpp:jkxCeilingTurret::Damage` · `world.turret-disruption.sp.review1`. CeilingTurret damage (5b239f0d8) applies sixfold DEMP damage and delays nextFireCheck by 800 ms plus a random interval below 500 ms on surviving pain. [Prior evidence](#reverse-world-turret-disruption)
- **JK3MP** · missing. jkxCeilingTurret::Spawn rejects multiplayer and actors outside GAME_JK2 before its Damage path can receive electrical hits. No Academy misc_turret mapping supplies TurretPain. A deployed portable sentry has separate ownership and damage rules. [Prior evidence](#reverse-world-turret-disruption)
- **JK3SP** · missing. jkxCeilingTurret::Spawn rejects multiplayer and actors outside GAME_JK2 before its Damage path can receive electrical hits. No Academy misc_turret mapping supplies TurretPain. A deployed portable sentry has separate ownership and damage rules. [Prior evidence](#reverse-world-turret-disruption)

### Review world-turret-splash

- **JK2SP** · Attribute turret destruction splash and select its excluded victim · implemented · `src/game/jkx/sp/ai/CeilingTurret.cpp:jkxCeilingTurret::ExplosionDamage` · `world.turret-splash.sp.review1`. Killed invokes ExplosionDamage (5b239f0d8) with configured splashDamage and splashRadius. It rejects zero values and excludes the attacker before damage and visibility checks. [Prior evidence](#reverse-world-turret-splash)
- **JK2MP** · Attribute turret destruction splash and select its excluded victim · implemented · `src/game/jkx/ai/PortableSentry.cpp:jkxPortableSentry::RemoveMP` · `world.turret-splash.mp.review2`. Portable sentry Killed calls RemoveMP(true) once on the server. It credits the owner, excludes the device and resolves pas_explode_mp for 30 damage over 256 units (2157a3b5f). [Prior evidence](#reverse-world-turret-splash)
- **JK3MP** · missing. CeilingTurret::ExplosionDamage reads authored splashDamage and splashRadius, but its spawn gate excludes Academy and MP. PortableSentry instead uses its owner and def_damage in RadiusDamage. No imported Academy misc_turret can deliver the turret death policy. [Prior evidence](#reverse-world-turret-splash)
- **JK3SP** · missing. CeilingTurret::ExplosionDamage reads authored splashDamage and splashRadius, but its spawn gate excludes Academy and MP. PortableSentry instead uses its owner and def_damage in RadiusDamage. No imported Academy misc_turret can deliver the turret death policy. [Prior evidence](#reverse-world-turret-splash)

### Review world-weapon-toss

- **JK2MP** · Transfer a disarmed weapon to a drop with a temporary reclaim restriction · implemented · `src/game/jkx/mp/Player.cpp:jkxMultiplayerPlayer::TossClientWeapon` · `world.weapon-toss.mp.review1`. TossClientWeapon (0bc06fe40) records the spawn ID, count and a 1500 ms deadline, deducts reserve only after spawn and checks CanGrabToss on reclaim. [Prior evidence](#reverse-world-weapon-toss)
- **JK3MP** · Transfer a disarmed weapon to a drop with a temporary reclaim restriction · missing. TossClientWeapon requires def_toss by slot before spawning the item. player_academy_mp inherits player_jaden without the declarations supplied on player_outcast_mp. [Prior evidence](#reverse-world-weapon-toss)

### World gravity and ownership

W0 follows all four SP_worldspawn gravity reads. The campaign and arena loaders reset missing gravity to 800 on each level. The native converter previously read this key only for campaigns, so a custom arena silently took the previous MP setting. The mixed BSP fixture uses 625 for all four exports. In JKX, [LoadMap](../../src/game/Game_local.cpp "idGameLocal::LoadMap") selects the mode cvar and [MapShutdown](../../src/game/Game_local.cpp "idGameLocal::MapShutdown") restores the captured cvar even across a mode change. Q4 retains physics propagation. This extends the campaign rule from `0fb3990a1`. Recheck level presentation, light styles, ambient sound sets, Academy campaign metadata and multiplayer initialization in W8 before closing `world.level-defaults`. Live map switching is pending W9.

### World campaign intake at 02cb93445

The [roadmap](roadmap/jkx.md#world-entities) sets the order. Each suffix below identifies one `world.*` responsibility and all its applicable variants. Counts show unfinished individual outcomes at intake. Keep implemented siblings as regression controls. W9 qualifies these same groups without assigning them a second time.

| Batch | Partial | Missing | Responsibility suffixes |
|---|---:|---:|---|
| W0 | 4 | 4 | `activation-state`, `hull-clearance`, `spawn`, `spawn-telefrag` |
| W1 | 18 | 59 | `activate`, `counter`, `delay`, `distance-trigger`, `escape-trigger`, `player-use-gate`, `portable-use`, `random-target`, `script-occupancy`, `static-use`, `swept-triggers`, `target-give`, `target-kill`, `target-parameters`, `target-print`, `target-score`, `trigger-always`, `trigger-rearm`, `trigger-timer`, `usable`, `usable-obstacle`, `usable-visibility`, `use-trace`, `visibility-trigger` |
| W2 | 14 | 9 | `dropped-item-motion`, `faller`, `item-launch`, `loose-object`, `model-throw`, `object-slope`, `object-trajectory`, `weapon-toss` |
| W3 | 28 | 43 | `beam-train`, `binary-mover`, `bobbing`, `button`, `door-lock`, `door-obstruction`, `door-passability`, `door-touch`, `door-trigger`, `door-unlock`, `maglock`, `mover-push`, `mover-start`, `mover-team-sync`, `mover-teams`, `pendulum`, `platform`, `rail-lock`, `rail-occupancy`, `rail-schedule`, `rotating`, `spectator-door`, `train-route` |
| W4 | 5 | 17 | `breakable-brush`, `breakable-model`, `cargo-death`, `damage-box`, `gas-tank`, `glass-fracture`, `planted-bomb`, `station-damage`, `trip-mine`, `usable-damage` |
| W5 | 6 | 28 | `ammo-station`, `battery`, `crystal-crate`, `crystal-reserve`, `goodie-key`, `goodie-unlock`, `health-station`, `racks`, `replicator`, `security-key`, `security-key-grant`, `shield-station`, `strip-powerups` |
| W6 | 4 | 30 | `ceiling-turret`, `emplacement`, `eweb-use`, `map-shooter`, `map-turret`, `panel-turret`, `skeletal-turret`, `turret-death`, `turret-disruption`, `turret-respawn`, `turret-splash`, `weapon-shooter` |
| W7 | 3 | 34 | `arena-fall`, `friction-target`, `gravity-target`, `hurt-trigger`, `jump-pad`, `lightning-strike`, `target-push`, `target-teleport`, `teleport-mover`, `teleporter`, `vacuum` |
| W8 | 18 | 67 | `asteroid-field`, `beacon`, `beam`, `dynamic-light`, `effects`, `fighter-flyby`, `gametype-item`, `holocron`, `hyperspace`, `ion-cannon`, `laser`, `laser-arm`, `level-defaults`, `light-owner`, `light-switch`, `marker-expiry`, `model-toggle`, `nav-markers`, `npc-relocation`, `origin-marker`, `portal-camera`, `random-map-spawn`, `secret`, `server-shake`, `shader-remap`, `ship-boundary`, `skeletal-model`, `speaker`, `spotlight`, `static-model`, `submap`, `target-music`, `team-locations`, `tie-bomb`, `toggle-wall`, `trail`, `tree-passage`, `weather`, `welder` |

### Spawn overlap and clearance

This supersedes the earlier missing SP spawn overlap finding. Outcast `85f5846` and Academy `d71d53e` ClientSpawn and G_KillBox agree with the OpenJK campaigns. Earlier start selection (`cd64ac17a`, `54b0e1f05`) and admission (`ac98a982c`) could still leave a named or last start occupied. [SpawnToPoint](../../src/game/Player.cpp "idPlayer::SpawnToPoint") now invokes [KillBox](../../src/game/Game_local.cpp "idGameLocal::KillBox") for campaign player placement. Only overlapping client bodies qualify, without the living-client filter used for choosing a start. The 100000 damage passes through scripted invincibility and undying checks. MP retains native telefrag damage. Delayed teleport uses its separate path.

Both SP NPC_Begin paths test occupancy before G_CheckInSolid. The JKX spawner now sweeps the upper hull towards the feet, honors NOTSOLID and STARTINSOLID, and rechecks once after raising the actor. Investigation expands an alert position before probing 512 units for ground. Compare g_utils.cpp at 1056 and 1423 in Outcast and 1370, 1389 and 2088 in Academy. Academy MP g_utils.c at 2028 and 2150 provides the related probes. Static navgoal markers keep the diagnostic mask and add 0.125 to tag height. No ordinary Outcast MP caller applies. W8 must revisit raw waypoint import. Academy SP still lacks the last-waypoint and traversal flags for the blocked 15-second dual-PVS recovery. Academy MP needs actual server NPC placement and investigator callers.

The native HullClearance fixture covers admission and adjustment. W9 should run jkx_spawn_telefrag.py and jkx_spawn_admission.py against Pit and Yavin1b, checking the protected occupant, nearby control, and floor placement before physics.

### Activation state dispatch

W0 supersedes the earlier relay-only assessment. Compare Outcast `85f5846` game/g_utils.cpp:1163 and Q3_Interface.cpp:4591 with Academy `d71d53e8` game/g_utils.cpp:1500 and Q3_Interface.cpp:4687. OpenJK retains the decision. SET_INACTIVE edits the script owner, including a direct SET outside AFFECT. The two campaign target classes start BSET_USE before changing all matching receivers. Inactive entities remain eligible for reactivation. Named use skips the inactive receiver before signalling and rechecks after the signal. The separate Academy interface wrappers have no observed direct caller here. Locked doors remain W3.

Academy codemp/game/g_target.c:885 and g_ICARUScb.c:3599 use the same gate. The server can process a converted state target outside Siege. An MP ICARUS owner is still required for direct scripts and use callbacks. Outcast MP has no corresponding inactive flag. Compare Kejim lift_trig, Yavin1b act_cuttree_hint and act_rosh_puz_trig with Desert spawntoggle3. The BSP fixture covers target export and direct ICARUS translation. Run jkx_activation.py in W9 for mixed-title receiver suppression and reactivation.

### W0 qualification

W0 reached 10 implemented outcomes of 14 applicable, up from six. SP overlap and activation account for the four gains. Both campaigns still need raw waypoint coverage, with additional Academy SP recovery dependencies. Academy MP has marker and activation handling but lacks the server NPC and ICARUS producers described above. Keep those four outcomes partial. Level defaults remain under W8.

The LLVM 23.1.7 Release client, dedicated server and unified game module compiled. Native RBSP fixtures passed, including authored gravity in all four exports and activation translation. The combat policy target passed with the hull-clearance assertions. The match-series transaction contract passed, including 16 teardown combinations and repeated shutdown. Live observations and the complete register check remain pending W9.

### Authored target chains

W1 first batch. Follow the spawn tables into `g_target`, `g_trigger` and `G_UseTargets2` in Raven 85f5846 and d71d53e8. Compare OpenJK 260c59c2. The earlier relay conversion in 44b9077c2 could represent fixed campaign delays and non-resetting counters. The new native writer retains separate clock keys, flags, names, secondary targets and linked use callbacks. Original campaign checkpoints, activation setters and Siege objective receivers keep their owners. Previously staged maps require conversion to acquire new receivers.

| Decision | Source comparison and current execution |
|---|---|
| Group use | Academy SP resolves literal self before scanning. MP skips the sender. A signal can remove either participant, so Q4 handles are rechecked and matching stays inside the same instance. Shader remaps remain separate. |
| Delay and clock | The old delay key wins even at zero. MP flag 1 rejects a second pending use. SP replaces it. Always fires once at 300 ms. The timer starts at 100 ms or toggles on use. Only the timer clamp differs by title, with Outcast subtracting 100 from seconds and Academy subtracting one. Native random draws preserve the interval, without claiming matching OpenJK random sequences. |
| Selection and counting | Random relay samples the first 32 matches. The dedicated random target excludes itself, has no cap and skips the sole-choice draw. Outcast MP registers only the relay. The other three paths decrement before target2, apply inactive only at completion and restore counts for finite or perpetual bounce. Existing Siege counters retain their dedicated subset. |
| Actions | The receiver goes through ordinary item pickup, damage, score and message delivery. Campaign falling and electrical kills reuse death presentation. MP grants team points only in team deathmatch. The notice path uses the native reliable message and bounds the payload. Academy MP checks the raw millisecond deadline. |
| Open dependencies | SP NPC grants need an NPC item recipient for eligible source items. Test acceptance and refusal with an armed NPC. Academy MP kill and print callbacks require an MP ICARUS use owner. Check callback ordering before damage or display. Print localization still needs Academy @ key import. |

Release compilation and the native BSP, gameplay policy, target clock, archive and material fixtures passed. The converter fixture checks title exclusions, explicit zero, jitter, message timing and give-only links. The updated converter and notice call sites retain movement, profile, checkpoint and combat ownership. Queue `tools/tests/jkx_world_targets.py` and server audience, team score and removal checks for W9. Source credit here does not establish live playback.

### Trigger sweeps and rearm

W1 second batch. The earlier trigger gates in 9c71c9beb and 44b9077c2 could miss a narrow receiver between physics updates. In both SP releases, `g_active.cpp` calls `G_TouchTriggersLerped` from client movement. OpenJK retains the half-width increment and Academy's guard for travel exceeding 1,024 units. Player, flying, sliding, animated and scripted NPC paths now provide their previous origin. Q4 tests translated hulls and preserves its non-damaging player bounds fallback. JKX deduplicates by receiver because spatial query order can change at each sample. Removal and teleport terminate the old trajectory. MP keeps its endpoint check.

Compare `Use_Multi`, `multi_trigger_run` and `trigger_cleared_fire` in 85f5846 and d71d53e8 with the Outcast MP `multi_trigger` and `multi_wait` path. A delayed use retains its initiator. Eligible touches extend the clear deadline. Secondary output precedes the cooldown. The MULTIPLE flag admits same-frame contacts while the player stamp prevents repeats. Both SP titles and Academy MP retain retired negative waits for scripting. Outcast MP checks team and use flags, defaults wait to half a second and frees nonpositive waits after one frame. Native pending events and existing entity state carry deadlines through saves. Academy MP shares the existing hand and weapon gate with TryUse.

The native converter now sends Outcast arena triggers to the same named receivers. Both arena readers and Academy SP call `ReadBrushMover` for supported doors and platforms. Upper-stop reversal and wait checks remain W3. ROFF, teamnodmg, Siege class holds and fire-button admission still need dedicated handling. No change to MP prediction or save layout.

Release compilation, fresh resolver diagnostics, BSP conversion, trigger clock assertions, combat policy, saber sweep, archive and material fixtures passed. Queue `tools/tests/jkx_trigger_rearm.py` for a one-tick crossing, repeated use, delayed clear and save continuation on Pit and Yavin1b. Verify an arena door with client and nonclient activators during W9. These live checks remain pending.

### Portable sentry use

W1 supersedes the missing `world.portable-use` entry for both campaigns. Raven 85f5846 and d71d53e8 and OpenJK 260c59c2 agree on `g_turret.cpp`'s `pas_use` and the initial branch of `pas_think`. The placement and destruction paths in 9bc48afac left the SP clock always running. Activation now toggles bit 1, stops the clock or schedules the next think 50 ms later. A packed sentry still needs its deployment animation and 1,200 ms delay. An open one resumes tracking directly. The existing saved deadlines distinguish those cases, including START_OFF. MP keeps its independent placement, expiration and snapshot paths.

Release compilation, the packed and deployed clock fixtures and fresh clangd diagnostics passed. At W9, activate a packed and an open sentry in each campaign and reload while disabled. Check ammo, deployment replay and the first tracking time separately.

### Campaign use and placement

W1 compares Outcast 85f5846 and Academy d71d53e SP TryUse, Q3_Interface.cpp and g_client.cpp with OpenJK 260c59c2. Both titles test a 64-unit eye trace and the current player-use gate. [CampaignUse](../../src/game/Player.cpp "idPlayer::CampaignUse") now shares that selection with lean. The use command owns activation even when Q4 retains a previous focus. Native seat boarding and coincident switches keep their existing adapters.

[Script placement](../../src/game/jkx/common/script/PropertyEvents.inl "idEntity::Event_TryTeleport") checks requested contents, including non-client solids. The generated script owns the 100 ms retry so cancellation ends the pending move. Visibility changes preserve collision except for the Outcast keypad adapter from 7636a7e78. NPC voice selection without a script and tag operands still need their respective NPC and script owners. The use trace stays partial.

TestIcarusTeleport covers both campaign translators. At W9 run jkx_campaign_lean.py on both titles for blocked placement, invisible solidity, permission changes and five accepted pulses. Gameplay verification pending.

### Multiplayer use and holds

W1 follows TryUse and ValidUseTarget in 85f5846 CODE-mp and d71d53e codemp g_utils.c, plus Academy Touch_Multi and bg_panimate.c. After 6af9b27f5, [TryUse](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::TryUse") keeps the server command clock and checks the active receiver. Outcast traces before movement and never requests the Academy pose. Academy checks the round, allegiance and free hands after movement. Both direct presses and touch triggers share the nominal button clip followed by 500 ms refreshes, including a held console pose.

An appended Academy event carries the life and signed remaining time in six bytes. Existing IDs and snapshot layouts stay unchanged. Server sends are coalesced at 100 ms. JK2CombatPolicyTest checks timer extension, expiry and rejection of stale lives. At W9 run jkx_mp_prediction.py with --use-repeat, with and without --use-brush, on both titles. Inspect remote poses and fire suppression after release. Academy vehicle, jetpack, supply and Siege class healing use still depend on their respective MP owners. No live result claimed.

### Usable brush receivers

W1 compares g_usable.cpp and g_mover.cpp in the two Raven campaigns (85f5846 and d71d53e), the MP g_mover.c paths and OpenJK 260c59c2. The native converter preserves flags, callbacks, primary and secondary targets and timing. [UseBrush](../../src/game/jkx/entity/Usable.cpp "UseBrush") arbitrates use for fixed brushes and scripted movers. Existing keypad, toggle floor and authored ROFF break paths retain their dedicated receivers.

* ALWAYS_ON disables use before firing its target. A nonzero wait schedules rearming. A blocked bit-16 brush checks native body contents every 100 ms before returning solid. Campaign target2 keeps the activator, Academy MP passes null and Outcast MP omits this branch.
* Outcast MP uses binary mover timing on coincident static endpoints and omits the usable shader branch. Academy SP tests the crusher remap when switching static shaders. Damage and health stay with the entity. Scripted movers initialize only at spawn so restore keeps the saved state. Only the new fixed receiver extends its own snapshot.
* IsRemovableUsable classifies named removable solids. Outcast SP and Academy MP use this distinction in navigation. Academy SP defines the helper but its graph builder marks blocking walls independently. Native AAS obstacle lifetime follows fixed receivers. Moving hulls rely on native collision. This check covers classification only. Graph construction and secondary model animations remain separate dependencies.

Release native BSP fixtures cover brush outputs, flags, callbacks and scripted mover ownership. UsableTest.inl covers variant decisions. The announcer test scopes the no-wait assertion to its generated entry because the shared teleport helper waits for clearance. At W9 run jkx_usable.py, q3_scene_native.py and the MP brush fixture against converted content. Check occupied return, save and reload, shader frames and remote visibility. Live results pending.

### Campaign distance and visibility

W1 compares 85f5846 and d71d53e game/g_trigger.cpp, their g_spawn.cpp dispatch and OpenJK 260c59c2. Both titles register trigger_entdist even though the installed campaign maps yielded no instances. The converter keeps ownername, ordered NPC_target names, integer distance and both outputs. [Activation](../../src/game/jkx/sp/CampaignTrigger.cpp "jkxCampaignTrigger::Event_Activate") starts the use callback, resolves the reference origin and disables the receiver before a strict range check. The player gets first chance. Name search continues after the preceding match, including non-NPC receivers.

[Visibility](../../src/game/jkx/sp/CampaignTrigger.cpp "jkxCampaignTrigger::Event_CheckVisibility") checks every two 100 ms frames. Only Academy requires active Sight for bit 2. Radius and the linear FOV threshold are strict. NOTRACE bypasses the opaque hull check but still requires PVS. The event queue retains the next deadline and successful activation removes the trigger. Conversion preserves the FOV alias and sparse parameter strings. Parameter application is reviewed independently.

The older escape finding treated this as a Siege target. Academy d71d53e codemp/game/g_misc.c frees target_escapetrig outside GT_SINGLE_PLAYER. Even a solo FFA server must omit it. JK3MP game modes own the missing GT_SINGLE_PLAYER timer and end-of-round path. When available, verify the default 60000 ms window, 100 survivor points, 500 additional activator points and one exit. This remains unimplemented.

Native Q3BspTest checks all four conversion paths. CampaignTriggerTest checks distance and visibility boundaries. W9 must check PVS, obstacles, sight changes, reactivation and single delivery in the staged runtime.

### Parameter copies and targeted pickups

W1 revisits b01bfa7a2 against 85f5846 and d71d53e g_target, g_items and the two campaign Q3_Interface implementations, also checked in OpenJK 260c59c2. The earlier discovery text suggested parameter targets continued the chain. Both [campaign callbacks](../../src/game/jkx/entity/WorldTarget.cpp "jkxWorldTarget::ChangeParms") stop after applying nonempty slots to the activator. G_ParseField and target_change_parm_use each call Q3_SetParm. A positive signed counter is already formatted at spawn. A negative stored number still applies a decrement at use. Sparse slots retain strings and the retail field limit.

For a player, [linked item delivery](../../src/game/jkx/entity/TargetActions.inl "UseTargetGive") checks movement delay, held and down states, player exclusion and Academy use input. MP Touch_Item rejects hidden and placeholder items. Normal activation separately releases a named arena pickup through idItem::Event_Trigger and native respawn. A refused direct grant still unlinks the item. Existing Q4 pickup policy keeps final inventory acceptance. The NPC inventory owner still needs non-player pickup eligibility and equivalent grant handling. Test NPC pickup, refusal and unlink independently of the player. Academy SP pickup import also depends on the arsenal batch for unsupported item definitions.

Native JK2CombatPolicyTest covers the gates. W9 runs jkx_world_targets.py on both SP variants and checks hidden, exposed and refused MP pickup delivery. No new runtime verification assigned.

### Academy multiplayer target notices

The d71d53e codemp Use_Target_Print single-@ path reaches CG_CenterPrintSE_f. All 52 retail map notices use 46 distinct Siege references across Desert, Hoth and Korriban. The native [lookup](../../src/tools/q3converter/Q3TargetPrint.h "AcademyTargetString") assigns stable IDs 91150000 through 91150045 and the arena importer writes English, French, German and Spanish tables. Native CenterPrint retains per-client translation. A doubled @ stays literal. Q3BspTest checks reference boundaries, case, title and mode dispatch. W9 must check Korriban with two different client languages.

The Academy MP mission owner still needs a server script entry point. The campaign-only script boundary from dc505dc90 in WorldSpawn.cpp and the arena import gate both exclude MP ICARUS. Enabling SP mission initialization on a server would also initialize campaign state. Recheck these paths when replicated, instance-scoped MP tasks exist.

| Pending operation | Required regression |
|---|---|
| BSET_USE on print and kill | Observe callback before delivery or damage exactly once on the initiating instance. |
| SET_PLAYER_USABLE | Flip the receiver permission and retest a held server use command. |
| SET_FUNC_USABLE_VISIBLE | Verify remote visibility changes without changing contents. |
| SpotWouldTelefrag2 | Move or solidify after a blocker leaves, then cancel during the retry. |

No supported MP map has a target_kill or target_escapetrig placement in the inspected archives. Keep the existing telefrag path and the separate mode dependency. No callback or live credit follows from these counts.

### Campaign use response routing

W1 closes the campaign TryUse receiver branch left open by 931dac4b5. In both 85f5846 and d71d53e g_utils.cpp, a direct use of an eligible ally or neutral NPC can elicit a reply independently of a button activation. [CampaignUse](../../src/game/Player.cpp "idPlayer::CampaignUse") distinguishes that reply from a player-usable script or dedicated Gonk transfer. Bare native AI activation can acquire an enemy and is inappropriate for the fallback. See [NPC responses](jkx-npc-source-inventory.md#campaign-use-responses) for actor eligibility and available media.

At W9 exercise jkx_npc_use.py with jkx_campaign_lean.py on Pit. Check the first response, a debounced repeat, an explicit use script and the absence of a button pose for the non-usable ally. This maps the caller separately from the remaining NPC audio dependencies.

W1 dependencies still requiring later owners include NPC grant eligibility in W2 and A1, Academy MP supply and class receivers in W5 and A7, vehicle boarding in the MP vehicle owner, and the [Academy MP script and mode gates](#academy-multiplayer-target-notices). For each pickup check a rejected request, one accepted grant, then a second use. For vehicles check an occupied seat, successful boarding and exit. No SP state may be introduced into MP to satisfy these checks.

### W1 activation batch checkpoint

The register now records 73 of 82 W1 outcomes implemented, five partial and four missing. JK2SP and JK3SP each have 23 of 24, JK2MP 14 of 14 and JK3MP 13 of 20. Both campaign gaps concern NPC or exceptional item grants. The seven Academy MP gaps are escape mode, three scripted setters or placement paths, two BSET_USE callbacks and specialized use receivers. See the dependency checks above.

LLVM 23.1.7 Release compilation included the module, client, dedicated server and native fixtures. Native BSP, 12 archive tests, materials, combat policy and saber sweep fixtures passed, including the trigger and response assertions. Fresh diagnostics for the changed translation units reported no errors. The affected block checks and compact dashboard were refreshed. Full register validation and staged Vulkan runs remain scheduled for W9. These counts describe implementation only.

### W2 shared toss policy

Both multiplayer TossClientWeapon paths use the same weapon quantity, reserve and owner-lock decisions from 0bc06fe40. Moved the three helpers into [MP death drops](../../src/game/jkx/mp/DeathDrops.h). Slots 1 and 3–7 still grant 100, slot 9 grants four, 8 and 10–11 grant three and other slots grant zero. Reclaim remains strict after the deadline. The disarm draw stays in Force. This extraction changes no scores. Check the MP transfer fixture at W2 close and live pickup on W9.

### W2 dropped item contact

Raven 85f5846 and d71d53e G_RunItem both test the impact origin against no-drop contents before settling. [WriteMap](../../src/tools/q3converter/Q3Map.cpp "WriteMap") retains the world brush planes as passive idTrigger volumes, separately from any blocking policy. Existing maps require reconversion for these volumes. [RunItem](../../src/game/jkx/entity/ItemMotion.inl "idItem::RunItem") receives the first native collision after evaluation. It checks the precise volume, returns flags or retires other items, checks lost support and applies the SP embedded and zero-gravity branches or MP resting snap. No new save or packet fields. JK3MP def_toss bindings exist since 82770c61f. OpenJK's later saber item rotation is outside the pinned contact rule.

The bounds and contact decision fixture is ItemMotionTest.inl. Q3BspTest repeats the same source hull with the no-drop bit and checks unchanged collision classes. W9 must check live support removal, flag return and embedded drops with converted volumes. Native Q4 step integration remains responsible for trace timing.

### W2 launch and reclaim

Raven 85f5846 and d71d53e Drop_Item launch from player-state origin. [Campaign launch](../../src/game/jkx/sp/DeathDrops.inl "LaunchItem") selects the actor base and ordered velocity and pose draws, retains named pickup output and cancels weapon expiry. Surrender now reaches this path. The releases differ on baton, thermal and deployable orientation. The optional OpenJK saber pickup stays separate. [Arena launch](../../src/game/jkx/mp/DeathDrops.inl "LaunchItem") sets origin and rotation before spawning and expires after 30 seconds. On disarm, reserve transfer follows successful spawn. The owner's 1500 ms restriction includes equality. Academy excludes Siege and selects the lowest remaining weapon before the empty-weapon response. Q4 owns the actual switch and never needs to replicate a transient empty weapon. The original Arena no-drop check precedes the SDK handoff even in Academy, where OpenJK differs.

Native CampaignDropTest, ArenaDropTest and JK2CombatPolicyTest cover counts, pose, timer and inventory decisions. W9 will exercise jkx_campaign_drops, jkx_mp_prediction --disarm and --death-packs with both title settings. A1 owns additional equipment definitions, including Mark droid ammo, and A7 owns outstanding timed pickups. Check those by dropping and reclaiming one of each. These dependencies still limit combat.death-drops.

### W2 movable props and falling actors

Both SP gravity initializers (85f5846 and d71d53e g_breakable.cpp) use the model bounds for mass, with Academy retaining a supplied mass. [Spawn](../../src/game/jkx/sp/entity/ThrownModel.cpp "jkxThrownModel::Spawn") traces the floor immediately. The native rigid body supplies motion and contact, followed by DoImpact, support angle and rest or rebound. [PitchRollForSlope](../../src/game/jkx/entity/ObjectMotion.h "PitchRollForSlope") distributes the inclination relative to facing, retaining yaw. The object decision excludes actor hull resizing and vehicle orientation. [ThrowAtTarget4](../../src/game/jkx/sp/entity/ThrownModel.cpp "jkxThrownModel::ThrowAtTarget4") uses the first named destination, accumulated velocity, mass floor, vertical minimum and the non-gravity spin exception. The original Academy use handler returns on a missing target. Native conversion reads throwtarget for gravity props and target4 otherwise. Additional scripted use bindings, alternate models and the separate bomber bomb emitter remain dependencies for the relevant campaign imports.

Academy MP g_misc.c distinguishes interval plus jitter from named activation. [Event_Create](../../src/game/jkx/jk3mp/FallerSpawner.cpp "jkxFallerSpawner::Event_Create") spawns the replicated body. [RunExPhys](../../src/game/jkx/jk3mp/Faller.cpp "jkxFaller::RunExPhys") keeps authoritative contacts separate from client AF and smoothing. The new entity has its own snapshot without changing player payloads. None of the 23 inspected Academy MP maps places this emitter. Q3BspTest checks its map keys. ArenaDropTest and JK2CombatPolicyTest cover timing, impulses, release thresholds and selection. W9 checks jkx_model_throw and the dedicated --fallers fixture, including the first AF frame and expiry. No campaign map was rebuilt.

#### W2 follow-up in F3

Both releases use gravity-model eligibility in wp_saber.cpp. JKX currently applies a generic idMoveable impulse. In F3 compare distance, mass, vertical lift and puller attribution against Outcast 85f5846 lines 6280–6378 and Academy d71d53e lines 9030–9174, including Academy's horizontal enemy checks. Verify the same prop at two masses with Push and Pull and a scripted throw. W4 owns alternate models and restoring hidden collision, W8 owns the additional translated use callbacks.

### W2 limb and sentry motion

Compared 85f5846 and d71d53e LimbThink and the corresponding OpenJK paths with 82770c61f. [SP RunLimb](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::RunLimb") separates the axis-aligned sweep from the spinning cut pose, halves hand rebounds and quarters shrapnel. A vertical rebound below 40 on a normal above 0.7 begins the one-second flattening period. The head keeps its orientation. Academy's vehicle and Rancor cut producers require their own removal cases. Verify one cut per supported producer and restoration before and after rest with saber_contact_runtime and saber_lock_restore.

[Outcast MP](../../src/game/jkx/jk2mp/LimbFlight.h "limbFlight_t::RunObjectJK2") tries a missile bounce before residual support. [Academy MP](../../src/game/jkx/mp/ClientLimb.cpp "jkxClientLimb::RunExPhysJK3") uses 50 ms steps, per-part mass, gravity ramp and post-drag impulse, shared with falling actors. Native client physics still supplies the hull sweep. Other callers retain frame delta. MP cut pieces remain client effects. Server-side trigger or damage interactions require an authoritative limb owner and a two-client test of the same impact. Check W9 with both arena variants.

Both MP pas_fire paths recheck support after a shot. [CheckSupportMP](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::CheckSupportMP") retains the shared pitch and roll projection and lets native physics resume after support loss. The existing snapshot carries the base transform. Verify --sentry with two clients on a slope and a moving platform. The broader object trajectory outcome remains partial pending A-series thermal, trap and pack touch ordering and F3 loose-object impulse and zero-gravity checks.

### W2 object motion checkpoint

Of 24 applicable W2 outcomes, 17 are implemented and seven partial. JK2SP has 4 of 5, JK2MP 4 of 6, JK3SP 4 of 6 and JK3MP 5 of 7. The previous register had one implemented, 14 partial and nine missing. All four combat.death-drops reviews remain separately scored and partial.

The four partial trajectory outcomes require additional producers. W4 covers gravity prop damage and W8 the Academy bomber emitter, followed by F3 impulse checks on the same objects. For MP check weapon-owned thermal bounces, traps and charges against the shot and support order in the A campaign. The remaining three outcomes concern detached pieces. Test Academy vehicle and Rancor cleanup when those actors emit the corresponding parts. Both MP variants require a separate authoritative contact owner to reproduce server-side effects. Check the same impact on two clients and reject duplicate trigger or damage events. Keep visual debris client-local.

LLVM 23.1.7 Release built the game module, client, dedicated server and native test targets. Native RBSP, combat policy, saber sweep, 12 archive tests and material fixtures passed. Python launch fixtures passed syntax checks. Fresh resolver diagnostics found no errors in the changed movement owners. The compact dashboard reflects source decisions only. W9 retains full register validation, live Vulkan sessions, persistence and replication checks.

### W3 platform trigger extraction

The Academy arena path from 85d03a93a still uses idPlat::Event_Touch. The native trigger allocation and linking now live in [CreatePlatTrigger](../../src/game/Mover.cpp "idMover_Binary::CreatePlatTrigger"). The original owner keeps the trigger pointer, lifetime and touch decision. The four Raven SpawnPlatTrigger paths need distinct contact rules in the next batch. No world.platform outcome or dashboard score changes in this extraction.

### W3 native mover inputs

Raven 85f5846 and d71d53e g_mover, compared with OpenJK 260c59c2, interpret targeted doors and grouped brush entities at spawn. Following 85d03a93a and 99e5463b4, [ReadBrushMover](../../src/tools/q3converter/Q3Convert.cpp "ReadBrushMover") retains door teams, initial position, use conditions and hooks. [ReadWorldMovers](../../src/tools/q3converter/Q3Convert.cpp "ReadWorldMovers") fills unclaimed brush identities without replacing existing campaign bindings. [WriteMoverKeys](../../src/tools/q3converter/Q3Map.cpp "WriteMoverKeys") keeps authored angles separate from the native brush pivot. Outcast MP platform delay is in milliseconds. SP and Academy MP doors use seconds. SP scripted beam tracks retain per-corner waits and flags. The shared writer preserves the existing rack output.

The conversion stage earns no new gameplay credit. Native Q3BspTest covers targeted door flags, direction, platform delay and path aliases at the batch boundary. Check the generated definitions and native callback consumers in W9 before claiming live equivalence.

### W3 train routes and delayed departure

Compare 85f5846 and d71d53e g_mover with 260c59c2. The earlier moving-beam owner from 6521766f1 handled compiled Outcast corners. [Event_SetupTrainTargets](../../src/game/jkx/entity/Train.cpp "jkxTrain::Event_SetupTrainTargets") now links authored path corners independently from activation aliases. Outcast MP starts named trains and requires a loop. The other paths allow terminal corners. [Event_ReachedTrain](../../src/game/jkx/entity/Train.cpp "jkxTrain::Event_ReachedTrain") fires siblings before departure, selects speed from the departing corner and hands waits to saved events. SP rotation and hiding remain separate. Academy MP restarts linearly after waiting even when the previous leg eased.

The SP fighter death branch still needs the TIE model and fighter_explosion2 effect in native conversion. Verify target3 and presentation together. MP still needs a binary use reversal test during travel and damage-through-rider integration. Train soundset materialization remains with conversion. TrainTest.inl covers startup, loop requirements, duration and restart mode. Run jkx_trains.py at W9 for authored activation, beam waits and final position.

### W3 Academy MP brush filter extraction

The Siege receiver from dee84145d and d18648548 still checks match and team before applying the damage filter. The pinned codemp FL_BBRUSH exclusions and pain debounce now live in BrushDamage.h. The next consumer is the damageable rotating brush. This extraction retains the previous damage names, attacker test and absolute wait deadline. Recheck heavy-only damage and single-fire pain targets in the W3 fixtures.

### W3 binary travel and door teams

The 85f5846 and d71d53e g_mover paths distinguish SP and Academy MP use, arrival and return from the older Outcast MP client reuse and delay rules. [UseSourceMover](../../src/game/jkx/entity/BinaryTravel.inl "idMover_Binary::UseSourceMover") keeps callbacks and delays ahead of the travel decision. The native parametric team still moves and rolls back the leaves. The MP spectator exit follows the original opposite edge plus ten units, with the Academy hull and area veto. The later OpenJK Academy inset and retained view differ.

Both SP Q3_Interface implementations use SET_INACTIVE for locked and unlocked as well as booleans. [Lock](../../src/game/Mover.cpp "idDoor::Lock") applies to the team. A trigger locked by multiple magnetic locks waits for the final release. Academy NPC passage through trigger_once applies only to its primary link. Academy MP NPC navigation and vehicle-only access await those consumers. A maglock blast still needs the converted effect. Check named doors, spectator obstruction, scripted ownership and two locks separately. JK2CombatPolicyTest and Q3BspTest cover timing and translation. Run jkx_doors.py and the two arena probes in W9.

### W3 platforms and periodic movers

Both SP releases at 85f5846 and d71d53e dispatch ClientImpacts once per touched entity. [Collide](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Collide") now delivers those contacts to converted movers. [Event_Touch](../../src/game/jkx/entity/BinaryMover.cpp "jkxBinaryMover::Event_Touch") distinguishes a lower center trigger, an upper living rider and a shootable button. Only Outcast MP substitutes the authored delay and last-move deadline.

The two campaigns toggle named rotors and initially stopped bobs. Neither MP spawn assigns the rotor use routine, including the Academy definition retained in OpenJK. Academy MP spinangles and contact flag 16 differ from SP flag 2. Q4 provides parametric timing, collision and push rollback. The sine quarter duration is quantized to native milliseconds. The damageable Academy rotor uses the extracted Siege weapon filter. Academy MP radar, secondary model presentation and chunk effects still need presentation owners. Train and periodic soundsets use the native campaign audio resolver.

Run CheckWorldMovers, jkx_world_movers.py and the --world-movers prediction fixture for each arena at W9. Watch upper hold, button fire, rotor damage, blocked sine motion and restoration. Validate the existing SP crackle sample in both installations.

### W3 Force door activation

The SP wp_saber and MP w_force throw paths share a direct door trace and endpoint comparison. Outcast MP uses the waist and adds the current center to both endpoints. Academy MP and both campaigns use the eye and compensate for the current offset of a zero-origin brush. The server owns activation and does not replay the use on a predicting client. JK2CombatPolicyTest checks equal distances, both directions, rank limits and moving-door rejection. W9 needs paired stationary and moving door casts.

### W3 Academy rail scheduling

Only d71d53e code/game/g_rail.cpp and the corresponding OpenJK SP path own this rail grid. [Setup](../../src/game/jkx/jk3sp/entity/RailTrack.cpp "jkxRailTrack::Setup") keeps the authored axis, unsnapped travel length and snapped grid bounds. [Update](../../src/game/jkx/jk3sp/entity/RailTrack.cpp "jkxRailTrack::Update") tests the leading row and reserves the full footprint. Each track persists its grid, recycled movers, lane start deadlines and center lock. Q3_Interface accepts center lock and unlock only for Academy source scripts. The native converter now preserves volume bounds, lane references, editable mover brushes and passing sound bindings.

Weather remains a presentation dependency. RB_RenderWorldEffects initializes the outside cache only with a particle cloud. The map import lacks the INSIDE and OUTSIDE volume query. Test marked interiors, unmarked outdoors after initialization and a single passing cue when that owner lands. RailTest.inl covers occupancy and deadlines. Q3BspTest checks title-gated ICARUS translation, waits and original speed/fire order. The W9 jkx_rail.py probe uses an explicit outside condition and cannot qualify retail weather.

### W3 multiplayer train contacts

Both pinned MP versions of SP_func_train keep the binary use callback installed by InitMover. Only the reached callback changes. The same order survives in the maintained references. [Event_UseTrain](../../src/game/jkx/entity/Train.cpp "jkxTrain::Event_UseTrain") reverses the active interpolation, including the nonlinear Academy case. Reached_Train still advances the same route cursor. Academy consumes lock bit 16 before scheduling the raw millisecond delay. The seconds conversion in the door spawn path does not apply to trains.

G_MoverPush checks a failed push before allowing bit 32 to crush a client. Academy then handles dead clients and bodies at 999 damage. [CrushBlocker](../../src/game/jkx/entity/Train.cpp "jkxTrain::CrushBlocker") runs after native clip reactivation. Ordinary MP train blockage skips generic SDK damage and prop cleanup. SP retains those callbacks. Only the server keeps leg timing and direction. No snapshot or save fields changed.

W9 live checks must reverse an occupied leg twice, verify the next target after reversal, test Academy lock then delay, and compare blocked riders and corpses with and without bit 32. Include team movement and use script callbacks in the MP fixture.

### W3 batch evidence and dependencies

The 23 W3 responsibilities have 81 applicable outcomes. At 7d30dcb01 there were 10 implemented, 28 partial and 43 missing. After the train change there are 72 implemented, eight partial and one missing. These are source assessments. The LLVM Release build passed for the game, client, dedicated server and native test targets. Native BSP, combat policy including mover and rail assertions, saber sweep, material and 12 archive checks passed. The Python launch probes passed syntax checks. Vulkan gameplay remains scheduled for W9.

| Remaining outcome | Required owner and check |
|---|---|
| Both SP train routes | W8 fighter model and effect import. Destroy the detention fighter and verify its destruction effect and third target once. |
| Both Academy maglocks | W8 effect bindings. Verify the authored break effect once on release. |
| Academy SP rail schedule | Weather volume classification and cloud initialization as described above. |
| Academy MP door trigger and touch | MP vehicle support. Check vehicle-only opening against a pedestrian with identical team access. |
| Academy MP door passability | Missing NPC navigation consumer for G_EntIsUnlockedDoor. Compare routes across a locked and unlocked doorway when that consumer exists. |
| Academy MP rotating brush | W4 debris, W8 effect bindings and radar presentation. Verify scaled secondary model, radar removal and chunks on destruction. |

### W4 multiplayer brush ownership

Moved the existing Academy brush class to the shared MP directory before adding Outcast decisions. The event names, class, damage checks, destruction scheduling and snapshot payload are unchanged. Siege and Academy damage rules still resolve through the same headers. Path ownership alone grants no shared implementation credit.

### W4 shared explosive damage

The rotor break path from W3 now delegates the same bounds query, radial damage calculation, impulse marking and restoration to BrushSplash. The initial caller remains the Academy MP rotor. The extraction preserves the timing relative to target use and removal.

### W4 usable damage and dormant callbacks

The shared receiver introduced in 99e5463b4 already routes SP pain and death through DamageUsable. Store the SP activator before the blocked-solid retry so Academy paintarget retains the initiator. In both multiplayer releases InitMover installs a resting ordinary mover. G_Damage intercepts an eligible hit before subtracting health (JK2MP g_combat.c at 2238 and Academy g_combat.c at 4586). [Damage](../../src/game/jkx/entity/Usable.cpp "jkxUsable::Damage") operates it through the ordinary cooldown instead. Test two shots separated by wait against a one-health usable and verify no consumption. Check the SP activator while obstructed.

Neither pinned campaign assigns the station_pain callback. The generated enums and switch entries dispatch only an assigned callback. Verify by checking the initialization of both floor unit types before enabling any model swap. Academy MP already records the commented-out ATST_ManageDamageBoxes call. Outcast MP still uses it after the cheat-only #mm command in g_cmds.c gives the client an AT-ST. MP walker ownership is a prerequisite. Once present, damage a side box, check the forwarded hit on the driver and remove the box after exiting.

### W4 glass and multiplayer breakage

Both SP_func_glass paths in the pinned releases and OpenJK default health to one only without bit 1. Explicit health overrides that default in SP. Both MP games instead make bit 1 absolute. [Fracture](../../src/game/jkx/entity/Glass.cpp "jkxGlass::Fracture") latches before chains. SP detonates bound projectiles, opens the portal and clears collision before notifying a non-null attacker. Academy explicitly requires the portal query before unlinking. Outcast originally opens it later. The Q4 adaptation uses intact bounds for both. MP fires targets first and replicates the cleared pane. The existing native glass effect supplies presentation. Exact CG_DoGlass shard subdivision and maxshards are presentation dependencies.

[Die](../../src/game/jkx/mp/SiegeBrush.cpp "jkxSiegeBrush::Die") preserves the JK2MP use-only millisecond wait, direct lethal break and target-before-clear ordering. Academy schedules both use and lethal damage in seconds and clears before firing. Preserve the same existing hidden bit and health fields. The pinned Academy check for sticky missiles also requires a matching ground entity. Laser traps store the brush as an enemy, and detpacks lack the required flag. A native bind alone would trigger extra detonations. The pending converter pass must replace Siege-only export and bind glass to the new owner. Test invincible health combinations, two chained uses, a stuck SP explosive, a client behind the pane and blocked versus clear splash.

### W4 campaign hazards

The two campaign g_misc.cpp implementations distinguish the visible ambient jet at 50 units from the one-shot pain burst at 46 with damage centered another 32 units above it. [Pain](../../src/game/jkx/sp/entity/GasTank.cpp "jkxGasTank::Pain") latches before applying radius damage. Save-backed spawn keys and native events retain the latch, random scheduling and pending mine activation. A named mine is toggled by use. Academy bit 4 can conceal it before firing. [Event_Activate](../../src/game/jkx/jk3sp/entity/PlantedBomb.cpp "jkxPlantedBomb::Event_Activate") first reveals a named device and only disarming fires its target and starts the capped animation. Map import is pending. GasTankTest covers deadline bounds, counts, concealment and starting states. The W9 jkx_hazards.py probe checks repeated damage, mine rearming and exact target counts.

### W4 model, brush and cargo execution

The SP g_breakable.cpp trees distinguish brush death from model death. [Event_DieGo](../../src/game/jkx/sp/entity/BreakableBrush.cpp "jkxBreakableBrush::Event_DieGo") opens Academy portals before unlink and Outcast portals after target and splash. Glass now uses the same order and the same crush check for damageable attached projectiles. Bit 2048 suppresses just the brush explosion visual. Model explosions obey different rules. [ModelDie](../../src/game/jkx/sp/entity/BreakableModel.cpp "ModelDie") handles solid wrecks, alerts, raised splash origins and target-before-splash. Gravity props from 968468e4f enter the same model use path after the Academy throw override. The Academy NPC target filter applies to both brush and model hits.

The g_misc_model.cpp cargo death path launches flagged items after removing the old collision hull. Each receives separate lateral jitter and ordinary 30-second expiry. Barrel death in g_misc.cpp and g_combat.cpp has a separate randomized deadline, blast and self-activation. Compile-time checks cover delay, damage gates, flags and drop coordinates. Conversion and material-specific debris remain separate.

Academy MP misc_model_breakable is an OpenJK d86457e3 addition absent from d71d53e. [Spawn](../../src/game/jkx/jk3mp/ArenaModel.cpp "jkxArenaModel::Spawn") uses the maintained gravity drop, upright hull and distinct visual rotation. The original addition does not install damage or use callbacks. Siege brush protection follows the attacker and protected team only in Siege when objective friendly fire is off. Heavy filters accept the actual mover crush and target telefrag definitions. The W9 MP mover probe now also asserts the brush, glass and endcap chain on both clients and the server.

### W4 native hazard and pane bindings

The native import passes retain func_glass health, trigger aliases and callbacks. Multiplayer carries maxshards for the later shard presentation owner. ReadArenaBreakables takes over the previous Siege-only brush import, including team eligibility and splash. Recheck a protected brush in Siege with objective friendly fire toggled, an ordinary FFA brush and an Outcast target chain using jkx_mp_prediction.py with --world-movers.

ReadCampaignTank and ReadMapMine feed the campaign hazard owners. ExportMapMine now builds from the active archive and uses separate Academy declarations. One previously converted Outcast laser trap is no longer a prerequisite. Missing mine media is diagnosed per placement. The tank jet definitions are translated to native particles. The planted device uses capped MD3 frames on disarm. The separate renderer shader clock does not implement EF_DISABLE_SHADER_ANIM. Verify these cues and one target activation in the W9 mixed SP probe. The converted map writer fixtures check the Academy trap identity, orientation and concealment, plus brush class, use and shard properties.

### W4 campaign model and cargo conversion

[ReadBreakableModels](../../src/tools/q3converter/Q3Breakables.inl "ReadBreakableModels") keeps the campaign brush and prop receivers separate from Academy MP arena hulls. Existing scripted props, dedicated switches and thrown items retain their execution owners. The optional fixed source for barrels and exploding crates enters the same placement validation as authored models. Campaign damage and use models follow the _d1 and _u1 suffix rules. SP_misc_model_breakable tests bit 32 for use media and misc_model_use tests bit 64 before allowing use without destruction. [WriteBreakableModel](../../src/tools/q3converter/Q3Map.cpp "WriteBreakableModel") supplies cargo drop definitions to the death event and emits no hidden pickups. Random barrel variants require the three source meshes. Missing models and unresolved callbacks produce import diagnostics.

Across the ten W4 responsibilities, 24 of 27 applicable outcomes have implementation evidence, up from seven implemented at 753834a30. The current totals exclude three inactive outcomes. JK2SP has 7/8, JK2MP 4/5, JK3SP 8/9 and JK3MP 5/5. Both SP model outcomes remain partial until W8 binds the remaining use, pain and death scripts to the correct caller. Exercise a nonlethal hit, use, then destruction with and without a surviving damage model. Check each callback and target independently, including a save between hits. The Outcast MP damage box requires the cheat-only walker owner described above.

The LLVM Release client, dedicated server, game and test targets built. Native BSP fixtures cover cargo flags and skill masks, Academy damage and use variants, rotation and the separate arena entity. Native archive, material, combat policy and saber sweep checks passed. W9 still needs Vulkan gameplay checks for the W4 paths including cargo launch, brush collision after destruction and the two-client checks. Converted campaign content has not been refreshed for this batch.

### W5 multiplayer powerup removal

Both 85f5846 CODE-mp/game/g_target.c and d71d53e codemp/game/g_target.c install Use_target_remove_powerups. OpenJK retains that order. [WorldTargetClass](../../src/tools/q3converter/Q3Map.cpp "WorldTargetClass") selects the target only for MP. [RemovePowerups](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::RemovePowerups") resolves red, blue and neutral in order before clearing bonuses on the server. Native CTF owns flag reset and ClearPowerUps owns replicated timers. JKX clears the separate Boon deadline and saved energy. Holdables, skill ranks and sustained Force actions have separate lifetimes.

The four-way entity fixture checks spawn eligibility. W9 must check the timed Boon pickup and glass relay through jkx_mp_prediction.py --world-movers on each title, then return a carried flag on a CTF map and confirm one reset with an empty inventory slot.

### W5 crystal crates and replicators

Both pinned g_misc.cpp implementations (85f5846 and d71d53e) and OpenJK separate [nonlethal pain](../../src/game/jkx/sp/entity/BreakableModel.cpp "jkxBreakableModel::Pain") from explosive death. The vent at Z +36 deals 16 damage within 32 units from Z +68. The fixed burst definition prevents reentrant damage from overwriting the authored death blast (defaults 40 within 80). Flag 1 is shot-only. The effect hook still needs the original env/crystal_crate presentation binding. Validate two successive hits against a raised victim, then kill the crate and check one death blast and target.

Both releases comment out the only CrystalAmmoSettings call in G_SpawnItem, including all five legacy crystal IDs. No spawn path schedules spawn_ammo_crystal_trigger, so the 48-unit touch box and its power-cell refill are inactive. OpenJK retains those exclusions.

[Replicator activation](../../src/game/jkx/sp/entity/Replicator.cpp "jkxReplicator::Event_Activate") picks from one to six contiguous model choices, ignores reuse for 4000 ms, then hides on use and adds five health capped at the activator's maximum. The reference EV_REPLICATOR case has no active client effect. Q4 owns the pending event and saved visibility. Check W9 with two activators and a save before completion. Native fixtures cover six model choices, crystal death defaults and the over-cap clamp.

### W5 station packets and recharge

[ReadStations](../../src/tools/q3converter/Q3Stations.inl "ReadStations") retains Outcast's existing station definitions and imports model and floor units by the active spawn table. [UseCampaign](../../src/game/jkx/entity/FloorStation.cpp "jkxFloorStation::UseCampaign") shares four-unit packets and the strict setTime comparison. Running sets 100 ms and completion sets 1000 ms. Even a repeat inside that interval postpones loop shutdown by 500 ms. There is no registered SP health converter. The MDL_OTHER initializer cannot install the MDL_ARMOR_HEALTH use callback in 85f5846 g_breakable.cpp at 625 or d71d53e at 755. HealthStationSettings is uncalled and health_think only rearms an already active station. OpenJK retains that boundary.

[UseArena](../../src/game/jkx/entity/FloorStation.cpp "jkxFloorStation::UseArena") runs from authoritative use. Outcast model ammo adds two to each pool. The existing network fields cap blaster ammo at 510 to preserve the infinite sentinel and the other nine-bit reserves at 511. Academy model ammo uses ten percent and the last iteration's debit. Its floor station uses five percent with a sticky transfer result and polls without assigning the usual 100 ms delay. Health gives two and spends charge in Outcast, five without spending it in Academy. [CheckRecharge](../../src/game/jkx/entity/FloorStation.cpp "jkxFloorStation::CheckRecharge") tracks the user and separate recharge deadline.

StationTest.inl covers capacity, strict deadlines, packets and charge consumption. The native map fixture preserves an explicit zero and recharge keys. W9 must hold, release, refill, save and retry, and check shared use and prediction correction on both clients. Academy MP class armor and double ammunition need the Siege loadout and capacity producers. Verify the last dose at both caps with the active class. Client charge display remains a presentation dependency.

### W5 multiplayer station focus

[UpdateFocus](../../src/game/Player.cpp "idPlayer::UpdateFocus") skips the native attack-to-use prompt for MP floor_station receivers. That path reaches Weapon_Usable from 80 units and would bypass the 64-unit TryUse trace, held-use rate and allied restriction. Check attack alone, hold use inside range and retry from 72 units in each arena variant. SP keeps its existing focus and CampaignUse behavior.

### W5 key identity and battery reserves

Both Raven releases use five 24-byte named slots and a separate supply key count. OpenJK's bounded copy retains that limit. [FindSecurityKey](../../src/game/jkx/sp/Inventory.inl "FindSecurityKey") scans past empty entries and [GiveInventoryItem](../../src/game/Player.cpp "idPlayer::GiveInventoryItem") checks capacity before copying. The ordinary save keeps the entries while the next campaign spawn clears them as in ClientBegin. [Panel use](../../src/game/Misc.cpp "idStaticEntity::Event_Activate") signals success or failure before consuming a matching entry. A failed use keeps the key. [UnlockSupplyMover](../../src/game/Mover.cpp "UnlockSupplyMover") spends one interchangeable key before the mover runs. Academy SET_SECURITY_KEY grants a named entry to the receiving actor. Existing Kejim key declarations retain their localized aliases.

[ReadCampaignKeys](../../src/tools/q3converter/Q3CampaignInventory.inl "ReadCampaignKeys") carries retail messages through loose items and converted carriers. A full ring consumes a loose key but leaves the corpse claim available. The touch proxy follows the carrier hull. Exact arm-surface visibility needs skeletal equipment support. The Academy archive lacks goodie_pass.mp3. Check failure and success separately when audio is available. The Gonk and loose battery paths share [AddBatteries](../../src/game/jkx/sp/Inventory.inl "idPlayer::AddBatteries"). Loose batteries start at 1000 after FinishSpawningItem. The Gonk retains unused charge and the player limit is 2500.

CampaignInventoryTest.inl covers transfer limits and key capacity. IcarusKeyTest.inl exercises Academy key translation. W9 must run jkx_campaign_inventory.py in the isolated Pit profile, collect named keys out of order and verify retries at capacity. Repeat with an Academy carrier and check full and partial Gonk charges after save and reload.

### W5 campaign racks

Raven and OpenJK share the gun rack and ammo rack decisions across both campaigns. [PrepareRack](../../src/tools/q3converter/Q3Convert.cpp "PrepareRack") uses the fixed retail models. [RackGoods](../../src/tools/q3converter/Q3Rack.h "RackGoods") repeats the first selected item until three slots are occupied unless the ammo rack forbids filling. The retail loop can retain a fourth ammo type. The optional upper weapon prefers the weakest compatible gun. [WriteRackGoods](../../src/tools/q3converter/Q3Map.cpp "WriteRackGoods") emits editable slots. Each scene owns the required pickup declarations and rigid meshes.

[SpawnRackGoods](../../src/game/jkx/sp/entity/Rack.cpp "jkxRack::SpawnRackGoods") populates gun stands immediately and ammo shelves after 100 ms through the native event queue. Opposite upper shelf placement and per-item jitter are resolved at spawn. [GunRackAddItem](../../src/game/jkx/sp/entity/Rack.cpp "jkxRack::GunRackAddItem") applies the original count before touching inventory. Blaster cells receive ten more on hard. Other ammunition scales to three quarters on medium and half on hard. The native gun mesh keeps the upright pickup correction. Both MP variants lack these SP shelf spawners.

The Release build, Q3RackTest.inl, both TestRackMap exports, native BSP, combat and saber fixtures, twelve archive tests and native material checks passed. W9 must check retail media publication, shelf clip and use traces, saved pending events, item pickup and rejection at capacity on both titles. Recheck suspended item pull eligibility with Force. Already converted maps require a new entity export for these racks.

W5 covers 13 responsibilities. The implementation review moved from 8 to 36 implemented outcomes of 42 registered. Four inactive outcomes have no retail caller. The two remaining partial outcomes belong to Academy MP class armor and doubled ammunition. Recheck their caps against the authoritative Siege loadout and ammo representation at A7. Live qualification remains pending.

### W6 portable sentry retirement

Both MP releases in g_items.c turret_die use the attacker for G_UseTargets before checking the deployer (boltpoint3 in Outcast, genericValue3 in Academy). OpenJK retains the Academy ordering. [RemoveMP](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::RemoveMP") guards reentry and rechecks the entity generation after the callback. Scripted destruction and lethal damage can activate the target even when the owner has gone. A valid deployer receives the existing explosion event and supplies credit for the 30 damage, 256 unit splash before [SentryRemoved](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::SentryRemoved") clears the matching deployment. Ordinary owner cleanup stays silent. The SP g_turret.cpp path retains its separate wreck decision.

WorldTargetTest.inl checks trigger and blast eligibility. W9 must check both arena profiles with the sentry destruction, exhaustion and cleanup scenarios in jkx_mp_prediction.py. Include a death target that invalidates the owner and verify one callback and no blast. No wire fields changed.

### W6 shared shooter inputs

[PickTarget](../../src/game/jkx/entity/TargetPolicy.inl "PickTarget") now receives its calling entity. Relay selection still uses the first 32 matching entities in that instance. The separate random-use branch still excludes itself, counts all other matches and avoids drawing for one recipient. [Profile](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::Profile") accepts the existing entity base because a map point has no actor skeleton. Actor and player callers pass the same object and retain their original title, charge and Rage inputs. No weapon timing, damage, ownership scope or random selection changed in this extraction. Recheck relay target selection with WorldTargetTest.inl and the staged world-target fixture at W9.

### W6 map and weapon shooters

The two SP g_misc.cpp releases run BSET_USE for shooter_plasma. The rocket and grenade spawners are empty. [Spawn](../../src/game/jkx/entity/MapShooter.cpp "jkxMapShooter::Spawn") retains the immediate plasma link draw. MP g_misc.c calls InitShooter_Finish after 500 ms. [FireBlaster](../../src/game/jkx/entity/MapShooter.cpp "jkxMapShooter::FireBlaster") samples that entity again for each shot, otherwise uses authored angles including the vertical sentinels. Both MP clients exit the non-player EV_FIRE_WEAPON branch without Ghoul2. The ordinary networked E-11 projectile supplies the visible bolt.

[WriteShooters](../../src/tools/q3converter/Q3Shooters.inl "WriteShooters") preserves point targets and provider identity. The installed Academy campaign contains 11 misc_weapon_shooter entities across six maps. Four use thermals, four use rockets and the remainder use blaster, pistol and disruptor. Neither installed MP roster includes these point shooters. Mixed marker and moving target ordering follows native emission order.

Academy g_weapon.cpp and codemp g_misc.c keep a single think callback. [Event_Aim](../../src/game/jkx/entity/WeaponShooter.cpp "jkxWeaponShooter::Event_Aim") samples the first target every 100 ms. Academy MP overwrites the relative vector with the absolute position. [Event_Use](../../src/game/jkx/entity/WeaponShooter.cpp "jkxWeaponShooter::Event_Use") preserves the MP stop latch. The call to free the dummy client is commented out in the release and OpenJK. JKX stores aim and the latch on the entity and lets native events persist the repeat deadline. SP permits restart and adds a random positive delay. [FireWeapon](../../src/game/jkx/entity/WeaponShooter.cpp "jkxWeaponShooter::FireWeapon") submits the selected projectile or hitscan without granting a client inventory.

Q3ShootersTest.inl covers four-way entity filtering and marker retention. MapShooterTest.inl and WeaponShooterTest.inl cover angles, spread basis, waits and muzzle offsets. W9 must check moving targets and one-shot callbacks, then save during repeat and verify a single resumed shot. Health-positive SP thermal lobs and MP projectile scaling require a follow-up. Custom specialist weapons outside the ordinary arsenal require the corresponding non-player firing owners in A4–A6. Check actual impact and velocity for each supported profile.

### W6 shooter ballistics

Raven MP distinguishes non-player actors from map points. [ArenaShooter](../../src/game/jkx/entity/WeaponShooter.cpp "jkxWeaponShooter::ArenaShooter") protects both MP blaster points and the Academy weapon point from campaign difficulty scaling. [Bolt launch](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::Launch") keeps the MP blaster at 2300 units per second and 20 damage. Academy SP reduces damage for non-player entities but the shooter starts with a zero client number and retains full speed.

For a positive-health Academy SP thermal shooter, [AimThermalAtEnemy](../../src/game/jkx/weapon/WeaponFire.cpp "AimThermalAtEnemy") accepts either a live enemy or the last sampled position. The release assumes an NPC aim field even on a point and reads the enemy number when the pointer may be null. JKX skips those absent fields. The shooter saves its weak reference and sampled position. NPCs retain the same random draws. WeaponShooterTest.inl checks both classification and target eligibility. At W9 compare WEAPON_SHOOTER, E11_LAUNCH and THERMAL_LOB with and without a moving target. Specialist weapons such as walker and bot lasers remain dependent on A6 and A8 non-player firing owners.

### W6 panel turrets

The Outcast release in g_turret.cpp (85f5846) places a panel gun in doom_detention and ns_starpad. Academy (d71d53e) has five in t3_byss. Both MP spawn registries omit this class. [WritePanelTurrets](../../src/tools/q3converter/Q3PanelMap.inl "WritePanelTurrets") retains target links, health eligibility and authored shot timing. [ExportPanelTurrets](../../src/tools/q3converter/Q3PanelTurret.inl "ExportPanelTurrets") writes the rigid gun, reticle, overlay, sounds and title-specific muzzle media. Native bolt and shake profiles use midpoints for retail ranges. Both archives lack the referenced camera on/off cues. Force-feedback output is absent.

[BeginPanelTurret](../../src/game/jkx/sp/camera/PlayerViewControl.inl "idPlayer::BeginPanelTurret") transfers private view without hiding the player body. [UpdateCommand](../../src/game/jkx/sp/camera/PanelTurret.cpp "jkxPanelTurret::UpdateCommand") takes input before player weapons and feeds clamp corrections back into the next sample. The camera starts sampling at 150 ms, then at 50 ms intervals. Use exit and firing have separate strict deadlines, so a final shot can coincide with exit. Destruction sends target3 then target2. The existing camera reference and spawn arguments retain control and deadlines through saves.

Outcast has a 50 degree view and 7 unit shot half-width. Its manual BUTTON_BLOCKING exit still needs a corresponding user command. Check a block-only exit once that input owner exists. Academy uses 90 degrees, a 9 unit shot and a 500 ms jump-exit restriction. The latter follows Academy and stays out of the pinned Outcast behavior even though later OpenJK code differs. [DrawPanelTurret](../../src/game/jkx/hud/ClassicHudJK3.cpp "jkxClassicHud::DrawPanelTurret") selects the Outcast health frame or Academy swoop meter.

Q3PanelTest.inl and PanelTest.inl exercise both titles, MP exclusion, target routing data, view stops and deadlines. At W9 verify real media publication, primary and alternate input, saving while aimed, release on death and simultaneous exit and attack. Verify a normal weapon cannot fire or zoom on those frames.

### W6 campaign turret control

Outcast 85f5846 and Academy d71d53e in game/g_turret.cpp agree on the ordinary SP barrel, sight checks, wind-up and strict shot deadlines. OpenJK retains both. Kejim used the same gun through the inline binding added in 19b3a505c. [Spawn](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::Spawn") now also accepts converted model bindings, restores the idle-phase draw before the interval draw and applies the inverted mount translation only to newly authored bindings. The original save fields still hold the enemy reference and deadlines.

[Damage](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::Damage") retains sixfold DEMP damage and the extra sparks. Academy also retaliates when idle. [Think](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::Think") excludes turbo lasers from scanning. The T2 Wedge beacon script assigns their enemy through the existing setNamedEnemy event. The mount alternates barrels, including blocked attempts. [Explode](../../src/game/jkx/weapon/TurretBolt.cpp "jkxTurretBolt::Explode") uses the stored blast values only after a real impact. Normal guns still use the shared E-11 bolt with the mount's own direct damage. The prior no-wreck ObjectDie path from 9bc48afac remains in place.

TurretTest.inl checks phase limits, pitch, retaliation, loss and strict firing deadlines. Native export and W9 qualification remain separate. Verify acquisition, muzzle alignment, interruption, a mid-track reload, loss of a scripted target and no repeat activation after death.

### W6 arena turrets

Academy d71d53e codemp/game/g_turret.c lines 11–232 and 398–709 and g_turret_G2.c lines 214–481 and 673–825 retain separate owners in OpenJK 260c59c2. Outcast MP has no corresponding map spawn. Hoth fires using the preceding aim and relays damage from its independently posed head to the base. Its retaliation deadline on the head has no firing consumer. The dormant base use toggles a flag without scheduling a think. G2 disruption delays fire and ping. Only a G2 wreck can restart. Turbo retires through ObjectDie.

The server owns selection, shots and splash. The new arena gun replicates pose, firing, tracking and restart state. Existing players keep their payload. Heavy-only brushes accept turret blasts. Hoth uses a fixed 100-unit blast radius. The ordinary G2 uses its splash damage value as radius. See TurretMPTest.inl for compile-time interval, target, disruption, blast and restart checks.

W9 needs a connected client for muzzle alignment, death and respawn. MP vehicles own Hoth walker priority and aim offsets. MP NPC spawning, temporary spectators and radar require their respective session and presentation producers. Native placement follows below.

### W6 native turret export

Compare Outcast 85f5846 game/g_turret.cpp lines 549 and 706, Academy d71d53e code/game/g_turret.cpp lines 850 and 1100, codemp/game/g_turret.c lines 665–709 and g_turret_G2.c with OpenJK 260c59c2. The former Kejim runner path (19b3a505c) coupled the ceiling cannon to SP script export. The map writer and exporter now select a rig from the same entity and mode. Academy uses bit 4 for the campaign turbo and bit 8 for arena G2. Hoth places its separately damageable head 128 units above the base. Outcast MP has no corresponding map gun.

Archive inventory found 17 Kejim Base, six Post and nine Nar Shaddaa hideout instances. The mine and NS rigs bind Bone_body with *flash03 and *flash02 respectively. Academy retains the NS function but lacks the NS GLM and GLA. No shipped Academy placement was found for it. Verify any supplied extension against its own attachment and skeleton before enabling it. Academy has four T2 Wedge turbo lasers plus three ordinary guns there, three on T3 Byss and three on Vjun3. The Wedge cannon uses pitch and two muzzles. Campaign shots follow FX_EmplacedProjectileThink. Arena shots read their own media. Hoth has four multipart and two G2 guns, Desert has six G2 guns. Exact MP impact particles remain a presentation dependency.

Release BSP fixtures exercise authored fields, team keys, aliases, skill gates, model and projectile selection and exclusion in JK2MP. Combat policy, saber sweep, materials and 12 archive checks passed. These checks cover native decisions and emitted map references. W9 still needs actual rig export, direction and custom scale checks, scripted Wedge acquisition, wreck transitions and connected-client verification on controlled placements. Use a separate turbo placement for the MP case. No campaign geometry was rebuilt.

### W6 turbo audio

Academy SP turret_turnoff still emits shutdown on maps with only turbo guns. The native exporter now includes the cue in that case. The arena muzzle effect supplies its own firing audio. ArenaTurret::Fire and TurnOff request separate cues only on ordinary G2 guns. Native BSP tests passed with explicit campaign and arena cue assertions. Live playback remains in W9.

### W6 campaign operators

Outcast 85f5846 game/g_weapon.cpp emplaced_gun_use and game/g_active.cpp RunEmplacedWeapon and ExitEmplacedWeapon correspond to Academy d71d53e code/game/g_emplaced.cpp lines 500–651 and 879–1125. OpenJK retains the use and backward exit checks, strict delay + 500 ms and Academy jump exit. The alternate standing E-Web checks facing even without flag 2. Flag 4 reverses vulnerability. Academy bg_pangles.cpp narrows pitch from −35/+30 to −15/+10. The seat owns fire while mounted. Academy E-Web clearance checks move out in four-unit increments with a vertical hull sweep. Q4 retains driver identity, chair exit clearance, event scheduling and hand weapon ownership. The original placeholder is represented by a native exit test and does not reserve floor space. A failed E-Web probe retains the occupant and adds 500 ms before the usual debounce.

The player now consumes exit before VehiclePosition can queue a delayed jump. Both G_Damage implementations redirect only through a vulnerable chair. Academy excludes E-Web users. The SDK keeps player damage, knockback and the unoccupied gun separate. See also [mounted fire](jkx-npc-source-inventory.md#w6-mounted-fire). The earlier 7c0f2a830 seat guard still owns vacancy and health eligibility. MP uses independent rules.

Compile-time checks cover use thresholds, facing, ammunition, exit radius, pitch-independent exit input and vulnerability. Native Academy placement follows in the converter stage. W9 must check control transfer, muzzle and stance alignment, no delayed exit or weapon change, obstruction recovery, damage while operating and save restoration. Recheck Kejim with the existing chair and compare a placed Academy E-Web to its scripted operator. Weapon cadence and damage scoring remain separate A8 decisions.

### W6 mounted bursts

NPC_combat.cpp ShootThink and WeaponThink (Outcast 85f5846 lines 766, 875 and 986, Academy d71d53e lines 959, 1086 and 1197) supply rounds below ten and one respectively. Skill changes both the remaining burst count and the delay. Academy draws an inclusive ±150 ms variation at burst end. Reelo fires singles. Keep the vehicle weapon's fire delay as the hard floor and the remaining burst in its saved dictionary. Use EmplacedBurstTest.inl for the thresholds and W9 for intervals across reloads.

### W6 arena operators

Outcast 85f5846 CODE-mp/game/g_weapon.c around 3210 and Academy d71d53e codemp/game/g_weapon.c around 4995 retain separate use gates through OpenJK. Both require approach, facing, distance and stance checks. Outcast checks weapon time and limits yaw to 70 degrees around the approach. Academy checks hand state, uses the authored constraint (default 60 degrees) and releases unsupported operators. The gun owns aim and authoritative fire while the player retains equipment. Use again or back away to release. Check JKX_EMPLACED enter, shot and exit in W9, including spectator changes and reuse after destruction.

Academy codemp/game/bg_misc.c around 966 and g_items.c lines 1417–1997 define a separate Siege holdable. Follow use through creation, owner positioning, bone updates, fire, pain and packing. The server validates the owner by spawn and life. Gun snapshots leave the player payload alone. The class inventory producer for rebelassault and snowtrooper is outstanding in A7/Siege. W9 needs a controlled grant to check JKX_EWEB shots, obstruction, strafing and retained health. No map pickups were found. Outcast MP has no shipped chair placements or matching multiplayer rig and still lacks Jedi Master mode. Source evidence and Release compilation only.

### W6 native operator export

The native converter now emits gun identity, use callbacks, limits, seat and muzzle bindings and scene-specific projectile definitions. Academy SP has a standing E-Web and a chair. Academy MP gets its portable E-Web through a separate world binding. SP NPC shots select their short bolt before launch. The archived SP use scripts on Hoth2, Hoth3 and Vjun1 follow campaign translation. Pain and death script keys on custom guns remain metadata. The effects cover primary visuals and audio. Secondary debris physics and decals remain open.

The installed Academy maps include two chairs on CTF2, ten on Siege Desert and two on Siege Hoth. Outcast MP needs an external chair rig. W9 must check clean archive export and in-game joint placement, camera clearance, mount, shot and exit on both titles. Keep Siege class acquisition separate from deployment tests.

The W6 operator batch passed Release compilation, native BSP conversion across all four variants, combat policy, saber sweep, material and 12 archive checks. The World register records 33 implemented and nine partial outcomes across these twelve responsibilities. This is source coverage. W9 still owns live confirmation.

### W7 campaign movement targets

In 85f5846 and d71d53e g_target.cpp, retained by OpenJK 260c59c2, both SP use handlers invoke BSET_USE first. Global gravity uses the world cvar. An individual actor keeps the floored value even when it equals the previous world value. Flag 1 on friction deliberately does nothing after the callback. Neither MP registry selects these targets.

[UseMovementTargetSP](../../src/game/jkx/entity/TargetActions.inl "UseMovementTargetSP") extends the target chain in 1339c0e87. Saved actor arguments persist the local values. Player ground drag uses the Outcast careful modifier when holding use. Academy removed that multiplier. Monster physics interprets grounded navigation delta as desired motion only under a friction override. Test a zero override, grip recovery and an independent global change across a reload at W9. Import still pending at this stage.

### W7 teleport destinations

Raven 85f5846 and d71d53e distinguish target_teleporter_use from trigger_teleporter_touch. A point picks after its activator and campaign script checks. A campaign brush picks first and checks destination contents before moving a team actor. Both SP versions of G_TouchTriggersLerped allow a dead player only through the DEAD_OK path. G_RunMissile and G_RunObject comment out the calls to G_MoverTouchTeleportTriggers. The remaining G_MoverTouchPushTriggers pass filters on ET_PUSH_TRIGGER. OpenJK retains these restrictions. The two TeleportMover outcomes are therefore inactive.

[TeleportPlayer](../../src/game/jkx/entity/Teleporter.cpp "jkxTeleporter::TeleportPlayer") translates the destination to feet plus one unit. The native player path resets movement and interpolation, invalidates lag history, skips floor snapping and applies immediate occupancy damage. MP launches along the exit facing for 400 units per second with 160 ms knockback. Academy MP preserves angles and velocity above the pitch sentinel. Spectators skip damage and sounds. Native import remains pending. W9 needs controlled clearance, blocked exit, spectator, dead player and command replay checks. MP spawn beams and physical emitter support are outstanding.

### W7 launch commands

Outcast 85f5846 code/game/g_trigger.cpp around 589 and Academy d71d53e code/game/g_trigger.cpp around 615 select brush origin, relative vector, linear direction or a ballistic apex. [AimAtTarget](../../src/game/jkx/entity/Push.cpp "jkxPush::AimAtTarget") saves the result. Both games sample moving objects forward from their new position in G_MoverTouchPushTriggers. The campaign path resets Force flight, applies player and NPC gates, and checks obstructions every 500 ms for CHECKCLEAR. Invalid arcs warn and retire.

The two MP clients predict BG_TouchJumpPad from the same replicated vector. Outcast CODE-mp/game/g_trigger.c around 209 and Academy codemp/game/g_trigger.c around 904 differ for server linear touches. OpenJK codemp/game/bg_misc.c around 2567 clears levitation on contact, a change absent from d71d53e. Keep the release decision. A new brush snapshot carries its own enable bit and launch vector. Point use issues an authoritative launch with a 1500 ms sound debounce. Academy MP still needs a jetpack movement producer. Check trajectory, landing, marker selection across reload and late joins with forced correction during W9.

### W7 contact hazards

Outcast 85f5846 and Academy d71d53e g_trigger.cpp multiply integral delay and fractional wait by 1000. The elapsed damage ramp belongs to the volume. A 200 ms contact gap resets it. MULTIPLE admits other actors in the same frame and a named brush can toggle by script. Academy spares Boba and rocket troopers on falling contact. [HurtTouchSP](../../src/game/jkx/entity/Hurt.inl "idTrigger_Hurt::HurtTouchSP") separates this from the arena rules. The unit damage definition is shared with landings. Earlier generated lethal volumes retain their explicit scale.

Both MP g_trigger.c paths clear the cooldown on a lethal pit. The server keeps attacker credit during the fade. ClientThink_real checks strictly after 3000 ms. Outcast bypasses armor and immediately asks to respawn. Academy applies shieldable damage and uses normal respawn timing. The per-life event drives the camera and fade without changing player snapshots. Check knockback, Force credit, pause, two simultaneous entrants and respawn in W9. Test late join during the fade separately.

Academy MP space exposure follows the actor origin and releases gravity on exit. The SP touch registration remains commented out. Think_Strike uses milliseconds, retries bad starts and accepts toggling. Custom lightning effects, hidden vehicle riders, MP NPC reactions and MP script-driven use remain dependent on their respective owners.

### W7 native volume export

The level-only score pass skips volume entities. In full scene exports the hurt, teleport and push cues still use the same flags and title/mode conditions. The register now tracks those cue branches independently of level music.

[WriteVolumes](../../src/tools/q3converter/Q3VolumeMap.inl "WriteVolumes") reads the original BSP submodels for damage, launch, teleport, vacuum and lightning. Kejim no longer requires donor-specific trigger definitions. Named markers shared with shooters have one owner. Point friction follows the source order of the health and friction aliases. The converter keeps raw destination coordinates, ICARUS callbacks and flags. Equipment and sound export share a single BSP entity read. W9 must check live clip boundaries, use callbacks and CTF1 triggers 198–202 after native conversion.

[ExportVolumeSounds](../../src/tools/q3converter/Q3VolumeSounds.inl "ExportVolumeSounds") resolves actual scene sounds including authored electrical noise, campaign fall voices and arena teleport cues. Neither title supplies the default sound/world/electro sample. The converter warns when absent. MP spawn beams need traced endpoints and a physical emitter. Custom lightningfx identifiers survive import but require native effect conversion. Neither archive supplies an authored strike for comparison. W9 needs controlled tests for these unplaced classes.

The W7 Release build, native BSP fixtures for all four variants including Kejim, combat policy, saber sweep, material and 12 archive checks passed. Across 11 responsibilities the register records 26 implemented outcomes, 10 partial and 3 inactive. These counts describe source coverage. Live qualification remains scheduled for W9.

### W8 origin marker lifetime

Both campaigns preserve named info_null and func_group points for three 100 ms frames so startup links can resolve. Academy discards light-only points immediately. Both MP spawners discard every temporary point. [WriteVolumeMarkers](../../src/tools/q3converter/Q3VolumeMap.inl "WriteVolumeMarkers") drops those before export. [ExpireOriginMarker](../../src/game/jkx/entity/OriginMarker.inl "ExpireOriginMarker") schedules native removal and clears aliases first on immediate expiry in hand-edited maps.

The shooter and launch paths introduced through 96d8f7bf0 previously required a recognized caller. Persistent info_notnull, target_position and MP info_camp now retain named and script-only positions independently of those callers. Camera look points keep their existing owner. Q4 static entities carry the unadjusted position. Check a delayed lookup before and after the link window in W9. Q3VolumeTest covers title flags and aliases, OriginMarkerTest checks the deadlines.

### W8 team locations

Both original MP releases give location points 200 ms to link, including named points. A reverse walk with inclusive distance comparisons gives the earliest BSP entry priority at equal distance. OpenJK Academy later moved to G_LinkLocations, excluded named points and changed tie order. JKX follows the releases. [LinkLocations](../../src/game/mp/Locations.cpp "rvMapLocations::LinkLocations") reads the native map once, while [TeamGetLocation](../../src/game/mp/Locations.cpp "rvMapLocations::TeamGetLocation") requires PVS visibility. Native Q4 landmark fallback remains available outside JKX.

Q4 supplies visibility, packed TeamInfo positions, display gates and chat routing. JKX uses the original origin offset, color range, 64-byte location field and 16/64 visible glyph limits in the Classic team rows. Position quantization may change the nearest point at a boundary. Personal tells lack a native transport equivalent. No wire fields changed. Check conversion order with Q3VolumeTest, selection and message limits with MpClientOptionsTest and compare listLocations, team chat and teammate displays from opposite sides of a portal during W9.

The native Siege StringEd export adds all 35 unique location labels for 38 authored markers across Desert, Hoth and Korriban. English, French, German and Spanish tables all contain the keys. The existing 46 announcement slots are unchanged. Outcast has no target_location in its shipped BSPs, so the authored Outcast path requires a controlled fixture.

### W8 navigation points and goal arrival

Follow [WriteNavigationPoints](../../src/tools/q3converter/Q3Map.cpp "WriteNavigationPoints") through [SpawnNavigationMarker](../../src/game/jkx/movement/HullClearance.inl "SpawnNavigationMarker") and [SpawnWaypoint](../../src/game/jkx/ai/Waypoints.cpp "SpawnWaypoint"). JK2MP lacks this NPC path. A loaded Outcast graph suppresses raw points. Academy SP accepts only the full-width scripted goal, while Outcast SP and Academy MP retain the narrower goal classes. Original edges including targetJump remain editable independently of multiplayer bot .wnt routes.

The 16 radial probes progressively reduce the trace length. Academy SP keeps fractional distances and adds its hull half-width. Outcast and Academy MP truncate each step. [NavGoalOverlapsAt](../../src/game/jkx/ai/NPC.cpp "jkxNPC::NavGoalOverlapsAt") uses the actor center for manually sized Outcast goals per 85f5846. Later OpenJK ignores small vertical differences for grounded actors. Academy SP uses the strict distance comparison or point containment with a default of 12. Actor-follow goals retain their live radii. Compare boundary checks in NavigationMarkerTest and source edges in Q3VolumeTest.

The runtime stores raw point metadata. JKX navigation still needs a consumer for explicit graph edges when the Outcast graph is absent and for Academy authored links beyond native AAS. Academy MP lacks autonomous NPC route and scripted goal consumption. Mission tag lookups use q3_ref_tag names, while existing Yavin checks consume q3_navgoal identities. Check authored angle lookup separately before closing these outcomes. W9 should trace reachable and obstructed arrival against both campaigns.

W8 marker batch evidence. The Release build and fresh clangd diagnostics passed. The native BSP, combat-policy, saber-sweep, material, 12 archive checks and MP client-options harness passed. Eight outcomes across marker expiry, origin markers and team locations are implemented at source level. Three navigation outcomes remain partial. No campaign or arena was refreshed in this batch. W9 owns live linking, team display and companion arrival checks.

### W8 scripted placement and route invalidation

Raven 85f5846 and d71d53e8 and the corresponding OpenJK paths test requested contents at the proposed origin. [SpotWouldTelefrag2](../../src/game/jkx/common/script/PropertyEvents.inl "jkx::SpotWouldTelefrag2") excludes the moving entity. The original shared checks in 931dac4b5 now admit authoritative Academy MP receivers. Both SP and Academy MP SolidifyOwner retry at 100 ms. [FormatBrushSet](../../src/tools/q3converter/Q3Icarus.cpp "FormatBrushSet") preserves the script thread as retry owner with that interval. Academy MP only updates the body clip mask on immediate success. JK2MP has no corresponding call. Ordinary MP touch teleports retain their separate occupancy rules.

In Academy SP G_SetOrigin resets waypoints and clears an existing route. [ClearPathAfterRelocation](../../src/game/jkx/jk3sp/ai/Navigation.inl "jkxNPC::ClearPathAfterRelocation") invalidates Q4 area and path caches, steering, obstacle and stall history without cancelling the assigned task. Script origin, accepted teleport, noclip release and Boba reentry call it. Failed placement leaves the route intact. Retail TeleportPlayer uses a different path. Outcast keeps its existing cache policy.

PlacementTest checks contents and authority. NavigationRelocationTest checks stale route fields across all variants. The BSP script fixture checks retry timing. No literal SET_SOLID or SET_TELEPORT_DEST occurred in 18 Academy scripts/mp IBI files. Check those server events with a controlled script in W9 and compare occupied and accepted moves, including a save while waiting in SP. No shipped MP map behavior is inferred.

### W8 conditional walls

The 85f5846 and d71d53e8 spawn tables register func_wall in both campaigns and Academy MP. JK2MP has no entry. OpenJK retains their decisions. [ReadWall](../../src/tools/q3converter/Q3Convert.cpp "ReadWall") routes the original brush through world_usable, retaining the Kejim shield collision checks and flags. Of 127 func_wall entries in the effective Steam archive entity tables, 16 are Outcast and 111 Academy. None uses model2, light or usescript. None occurs in the Academy MP maps, so use a controlled MP fixture. Secondary model animation is outside the demonstrated coverage.

[UseWall](../../src/game/jkx/entity/Usable.cpp "UseWall") follows the use callback and restores collision immediately even over an occupant. The Outcast campaign and Academy MP test solid contents. Academy SP tracks the separate count, preserves clip-only contents, releases its portal before removing collision and updates the AAS obstacle. START_OFF walls never control portals. No ordinary target chain or func_usable obstruction timer is involved. Q4 handles visibility, native snapshots and spawn argument persistence. The earlier idStaticEntity fallback remains relevant to previously converted maps. Reconvert before checking. Check WallTest and the native BSP wall fixture, then in W9 recheck Kejim shields, save while hidden, and verify late client visibility.

Academy MP remains partial pending the multiplayer script loader and ReadAcademyScenery brush callback linkage. A controlled wall must invoke a use script once on the server and replicate the resulting visibility to a late client. No shipped MP wall supplies that check. Existing converted maps require a fresh native entity export before live validation.

The placement and wall batch passed Release compilation, fresh resolver diagnostics, staged whitespace checks, native BSP including script output, the combat-policy and saber-sweep fixtures, 12 archive checks, material tests and the MP client-options harness. These are source and fixture results. No live map or save was changed.

### W8 arena shake

Academy MP alone registers target_screenshake. Raven d71d53e codemp/game/g_misc.c and g_utils.c send intensity and milliseconds globally or by PVS. OpenJK retains the fixed 90 degree decay in CG_SE_UpdateShake and changes the random helper. JKX keeps native per-view samples, the user shake scale and native unreliable delivery. The listen server applies the same visibility rule locally. Following a player changes the destination view.

No target_screenshake was found in the installed BSPs. Q3VolumeTest checks variant isolation and authored keys. ShakeTest covers routing and FOV. Live broadcast and local PVS delivery require an authored target and two views. The Rancor attack is a separate caller.

### W8 direct speakers

Raven 85f5846 and d71d53e8 g_target and cg_ents register target_speaker in all four games. OpenJK retains integer tenths and changes the random helper. Academy MP CTF4 uses twelve shuttle flybys with 8 seconds of wait and 10 of variance. A past deadline schedules another client frame. SP also gates explicit use and can transfer a loop to the activator. Outcast MP uses the voice channel for local use.

The installed BSP inventory has 506 direct noise speakers and 1,073 sound sets, including two sets that also carry noise. ExportSpeakerNoise resolves wave and MP3 samples, normalizes path separators and publishes numbered samples atomically to the map. WriteSpeaker skips existing Kejim cinematic receivers. jkxSpeaker owns direct loops, activation and client repeat timing. The ambient set mixer still needs full set coverage. MP actor-relative star aliases and Academy MP use-script imports remain partial. No numbered or star sample occurred in this inventory.

SpeakerTest checks branch order and repeat deadlines. Q3VolumeTest checks direct and numbered bindings beside an ambient set. Live PVS re-entry and restored loops remain for W9.

### W8 music targets

Raven 85f5846 and d71d53e8 g_target and OpenJK activate BSET_USE before writing CS_MUSIC. Repeated configstrings produce no second music change. JK2MP lacks this receiver. The installed BSPs have twenty Outcast and four Academy music targets. The latter switch between kor_lite and kor_dark. No arena example was found.

WriteTargetMusic preserves the selection and shader. TargetScoreMember follows authored levelmusic aliases such as doom_shields to artus_detention in ext_data/dms.dat. Existing cinematic runners retain their own exported audio. jkxCinematicMusic now handles both SP variants and Academy MP. A complete staged score profile owns dynamic transitions. Where only the explore sample is available, action and boss transitions still require profile conversion. Explicit two-track playlists and Academy MP use-script imports remain open. Reliable activation uses the map entity and late joins require the original receiver to remain alive.

Q3VolumeTest checks profile binding and JK2MP exclusion. MusicTargetTest checks variant selection and repeated requests. W9 needs a live cue restart and an Academy MP join after activation.

### W8 audio and shake fixture results

The incremental LLVM 23.1.7 Release build linked jkx-game_x64.dll with SHA-256 24136BB83DBF5802873822FCA68E07C5FF41A41996050BAE50D7FA1BC8DAA3F4. The builddir direct-run copy matched. This batch did not replace the interactive installation.

Native RBSP conversion, JK2CombatPolicyTest, saber sweep, 12 archive checks, materials and MP client options passed. The map fixture supplies cue bindings and checks emitted keys across all four variants. It does not decode retail audio. All fourteen distinct direct music paths resolve in the Outcast archives. The changed ExportMapEquipment and ExportVolumeSounds signatures pass existing runner ownership to avoid exporting duplicate cinematic audio. The turret and hazard paths retain their existing decisions. StartMapScore delegates to StartProfile and keeps the existing campaign gate. W9 retains live audio and network qualification.

### W8 campaign secrets

Both 85f5846 and d71d53e8 g_target.cpp write the authored nonzero level total at spawn. Use credits client zero each time, plays secret_area at the activator or receiver and center-prints the localized notice. The referring trigger owns one-shot behavior. OpenJK Academy later grows the total when exceeded. JKX follows the pinned fixed total. The installed BSPs contain 21 targets in each title. Academy t1_sour, t1_surprise, t2_rogue and t3_byss omit count, so their summary stays hidden at zero.

ReadCampaignSecret serves both SP imports. jkxSecret takes over the JKX branch of rvTarget_SecretArea and retains the native player inventory increment and serialization. World spawn arguments persist the authored total. Academy carries both values into a clearstats 0 destination such as academy3 or academy5. Its summary reads the live tally and uses SECRETAREAS_OF from all four retail string tables. The localized secret line is centered on the quarter-screen mark.

SecretTest and Q3VolumeTest cover total replacement, zero, exclusions, clearstats, MP isolation and sound keys. W9 should activate a Kejim secret, restore the save and compare the two Academy travel policies.

### W8 arena flag aliases

Only d71d53e8 codemp/game/g_spawn.c registers SP_gametype_item. Classname matching is exact in G_CallSpawn. The archived release disables misc_bsp, so the level filter is empty for ordinary maps. The entity teamfilter is read but ignored. Lowercase red_flag takes precedence over blue_flag anywhere in the target name. A level filter, when supplied, overrides the color for any lowercase flag substring. OpenJK enables misc_bsp in its initial lineage and later b319c52fd changes the classname comparison to case-insensitive.

ExportArenaItems uses the selected flag model and native flag class without retaining the alias as an activation gate. The fixture checks CTF exclusions, uppercase names, missing targets, substring priority and the level override separately. None of the 57 Academy and 45 Outcast BSPs has gametype_item. The five Academy CTF maps use direct flag pairs. Live alias coverage requires an authored entity. Sub-BSP loading and CTY remain distinct dependencies.

### W8 speaker asset paths

The earlier direct-speaker export rejected literal backslashes in RunnerText before the archive normalizer could run. CopyAssetPath now preserves raw entity bytes and normalizes separators on the bounded asset copy. Academy CTF4 uses this spelling for twelve shuttle flybys. Generic text validation stays unchanged.

In both MP releases SP_target_speaker forces the activator flag for a star name. CG_CustomSound in 85f5846 compares the whole .wav name while d71d53e8 strips its extension. SpeakerVoice maps the fifteen distinct basic player samples to the actual voice keys consumed by jkxSpeaker::Noise. ExportBotVoice publishes individual death and choke samples alongside ordinary randomized groups. Existing converted voice libraries need regeneration for these numbered keys. The installed map inventory has no star requests. Automatic custom loops, mode-specific sound banks and non-player voice lookup still need separate checks.

TestEntities and Q3VolumeTest check the raw path, size and invalid-character guards, CTF4 spelling, actor flag preservation and both naming rules.

### W8 secret, flag and voice fixtures

The LLVM 23.1.7 Release build linked jkx-game_x64.dll with SHA-256 58A67FCE326E5757D3DF698A8CC0C3CCAE00C249BA1DE6E8B1AE053ABC8444E7. The direct-run game_x64.dll in builddir/content/jkx matched. The interactive runtime was unchanged. RBSP, combat policy, saber sweep, 12 archive tests, materials and MP client options passed. The BSP fixture exercises the exact case-sensitive speaker comparison with both short and full names. These fixtures establish conversion and decision behavior. Live travel, audio playback and network delivery remain W9 checks.

### W8 directed lasers

All four Raven g_target paths and their OpenJK counterparts delay linking by one frame, then either follow a target or use the authored angles. The use behavior runs first in SP. The shared [laser](../../src/game/jkx/entity/Laser.cpp "jkxLaser::Event_Pulse") traces 2048 units every 100 ms and credits the activator without knockback. The original entity-number test skips slot zero even on a body hit. Native events persist the next deadline. Only the server traces in MP, with beam endpoint and visibility sent to clients.

The BSP scan found cam_laser in artus_mine, hurt_gun in ns_starpad and an unconfigured laser in t1_surprise. The [writer](../../src/tools/q3converter/Q3Map.cpp "WriteLaser") keeps the camera point when no runtime camera exists. Turrets remain live targets. No scanned MP map supplies this entity. Check the four converter variants and LaserTest at the batch gate, then exercise toggle, target loss and snapshot visibility in a controlled fixture at W9.

### W8 campaign emitters

The two SP release versions of g_fx.cpp and their OpenJK descendants agree on the clocks. No corresponding MP emitter is active. The [beam](../../src/game/jkx/sp/entity/FixedBeam.cpp "jkxFixedBeam::ThinkTargetBeam") links after 100 ms. Resuming waits 50 ms. A one-shot credits the previous activator. Negative wait suppresses subsequent use while the recurring clock continues. OPEN draws past a blocker but still damages the first hit. The explicit damage key overrides the generic dmg field, including the zero default on four Vjun2 beams. The second random deadline still consumes its draw.

The [trail](../../src/game/jkx/sp/entity/HallTrail.cpp "jkxHallTrail::Event_Link") resolves direction once after 500 ms. Each activation launches an independent [pulse](../../src/game/jkx/sp/entity/HallTrailPulse.cpp "jkxHallTrailPulse::Event_Tick") with separate travel and impact damage. The native sweep catches thin intervening walls. The event queue and saved sample index resume the pulse. Sky suppresses impact damage without suppressing the end effect.

The BSP scan found 34 Kejim Base and 12 Vjun2 beams, two Kejim Post and four Yavin Final trails. Preserve prepared Kejim aliases and effects without duplicate emission. Generic declarations preserve source asset names. The converter still needs the non-Kejim beam impact, trail models, fireburst sound set and fire trail effects before visual and audio qualification. The registered outcomes cover the emission clock and independent travel only. At W9 check moving train targets, interrupted use and a mid-flight reload.

W8 laser and campaign emitter batch. LLVM 23.1.7 Release compilation passed for the game, client and dedicated server. The native BSP suite exercised the four variant settings, including the SP camera point, damage versus dmg, unnamed trail rejection and MP exclusion. Combat policy assertions, saber sweep, archive (12 tests), material and MP option fixtures passed. This is fixture evidence only. Moving endpoints, actual damage, save continuation and remote visibility still need the Vulkan gameplay batch.

### W8 world light styles

Both Raven releases (85f5846 and d71d53e8) and the corresponding OpenJK paths initialize three channels per slot in g_spawn. The [world writer](../../src/tools/q3converter/Q3Map.cpp "WriteWorldLightStyles") keeps ls_1r through ls_31b. Zero is reserved and 32 through 63 are switch slots. The [sampler](../../src/game/jkx/entity/LightStylePolicy.h "LightStyleValue") follows CG_RunLightStyles on a global 50 ms clock, including byte truncation. Preserve the full source intensity independently of the baked first sample, even when that sample is black.

In both campaigns and Academy MP, SP_light discards unnamed switch receivers. Named lights apply their initial state using bit 4. Each use toggles one receiver and [copies](../../src/game/jkx/entity/LightSwitch.cpp "jkxLightSwitch::SetStyle") the selected current pattern with Raven's 31-character limit. The last writer controls the whole style in that instance. Only the campaigns convert use scripts. Academy MP still needs its own ICARUS use callback path. Outcast MP frees even named lights and retains local world animation.

SP_misc_dlight installs the same live use function in both campaigns. The old client fade thinker is unreachable. Bit 1 suppresses the initial use independently of [owner lookup](../../src/game/jkx/entity/LightSwitch.cpp "jkxLightSwitch::Event_Follow"). The first tick finds the owner once and later ticks follow at 100 ms intervals. Academy alone parses bounceCount. Saving retains state, references and the queued tick.

Native idLight supplies level and rendering. A [style snapshot](../../src/game/jkx/entity/LightSwitch.cpp "jkxLightSwitch::WriteToSnapshot") sends one assignment bit and three normalized channels for the active Academy MP writer. Global styles cross room boundaries, with the original instance filter retained. This avoids packing HDR lamp colors into the native normalized color fields. No pre-existing entity payload changes.

The 102-BSP audit found 129 named Outcast and 52 named Academy lights, all SP. Another 42 anonymous styled lights include four in ffa_ns_streets. No shipped misc_dlight was found. LLVM 23.1.7 Release and the W8 native batch passed. The BSP fixture checks all four variant gates, reserved slots, independent base intensity and one driver per style. Policy checks cover built-in patterns and timing. W9 still needs Vulkan switch groups, save continuation, delayed following and remote style changes outside the controller's visibility set. No maps were regenerated.

### W8 machinery import scale

Both campaign versions of SP_misc_ion_cannon use the same local rig. Outcast keeps the original size and Academy doubles it. Carry a positive finite scale through GLM positions, bind and inverse bind translations, GLA poses and attachment sampling together. Existing callers retain unit scale. Release client and native BSP fixture built, including double-scale and invalid zero-scale checks. The BSP fixture passed. This preparatory change assigns no gameplay credit.

### W8 campaign machinery

Raven JK2SP 85f5846 and JK3SP d71d53e8 register these three classes in g_spawn. The corresponding OpenJK SP g_turret and g_misc paths retain their scheduling and target semantics. Neither MP table dispatches them. JKX owns the rules, Q4 supplies event queues, transforms, contacts and effect playback.

- SP_laser_arm defers setup before tracing. Preserve the disconnected head, disabled drawing calls, yaw and pitch split, inclusive damage cutoff and activator. No placed instance in the scanned campaign BSPs. Exercise count changes directly in the fixture. A custom mission driving count through ICARUS needs a separate setter check.
- SP_misc_model_welder starts after one second unless disabled. Reactivation waits 100 ms and pulses repeat every 200 ms. Check the moving flash, damage and inactive clock in Cairn Assembly. Academy retains the code but ships neither this map instance nor the welder rig, sound and effect. The content owner must supply those dependencies before qualifying an Academy instance.
- SP_misc_ion_cannon animates recoil and invokes target2 without launching a projectile. Check Artus Topside's two cannons and Hoth2's single cannon. Keep the 2× Academy model and wreck separate from collision. G_MissileImpact checks shield reflection before sticking, including explosive hits and the DEMP2 veto. The death target receives the killer before splash. The Artus spawn IBI sets heavy-only and invincible. Both placed cannons start shielded. Preserving source_spawnscript does not execute that IBI. Mission integration must check scripted invulnerability changes before claiming Artus progression.
- Native BSE approximates Raven particle distributions, timing and attenuation. The two shield layers use native UV rotation and entity color without Raven's environment turbulence and bulge. Source and fixture findings are distinct from live presentation. At W9 check target order, muzzle placement, interrupted pulses, save continuation and unrelated missile contacts.

Release client, dedicated server, game module and native test targets compiled. Fresh clangd checks found no errors. Native BSP conversion checked flags, bindings, targets and both MP exclusions. Policy fixtures checked weld scheduling, arm pitch and shot windows, cannon pauses, shield exceptions and damage. Archive, material, saber sweep and MP options fixtures passed. Native GLM inspection opened both four-bone, eight-frame cannon rigs and the single-bone Outcast welder. Full scene conversion and playback remain unverified.

### W8 searchlights and beacons

- Raven JK2SP 85f5846 and JK3SP d71d53e8 g_turret register the same misc_spotlight decisions. OpenJK makes the solid trace's Ghoul2 exclusion explicit. The SP class retains the delayed target link, independent activation gate, 2048-unit ray and strict 140-unit player-to-impact test. Two Artus Mine searchlights follow named trains and trigger run_release_probes. Keep train aliases live, resolving an otherwise absent camera marker to a point only. Q4 draws the tag_flash cone, flare layers and impact light and restores the entity reference and sampling state without saving renderer handles. Academy has the two textures but lacks the model and effects/env/light_cone.efx. The content owner must provide those files for an Academy test. The rocket trooper effect belongs to a different source.
- Only JK3SP g_spawn registers misc_model_beacon. The six named t2_wedge entities start hidden. The original and OpenJK g_main advance G_Animate before beacon_think. Deployment reaches frame 30 at 1500 ms and starts the signal. Repeat 31–60. Preserve the pending deployment when hidden and silence audio while hidden. Q4 persists the event deadline, model frame parameters and spawn arguments. The converter keeps the original animated MD3 and rebinds materials once per map.
- Neither MP spawn table registers these actors. Native BSP fixtures cover all four routing cases, an unresolved live alias, a camera marker and the Force Sight flag. Native MD3 inspection found three surfaces and one tag_flash pose on the spotlight and five surfaces across 61 frames on the beacon. At W9 verify toggles, moving-target detection and mid-deployment save continuation with converted bindings. Activation of the complete Artus probe sequence and Wedge mission scripts requires their own campaign inputs.

The Release game module, client, dedicated server and native test targets compiled. Fresh LLVM 23.1.7 diagnostics returned no errors. The BSP, combat policy, saber sweep, archive, material and MP option fixtures passed. The beacon fixture advances 90 ticks. Spotlight checks include the exact 140-unit exclusion and a clear trace. For a local retail check pass the unmodified model to `openq4-q3-bsp-test --md3 <file> [tag_flash]`. Only the spotlight requires that tag. These checks do not qualify a running scene.

### W8 flight motion

The SP translator binds four Outcast fighter tracks and eight Academy fighter and bomber tracks by source title, script receiver and literal. Flight clips use slots 2–13. The native mover accepts longer converted flight tracks without relaxing the hall and crystal checks. No multiplayer receiver is enabled.

Release and native RBSP fixtures passed, including receiver selection. All twelve extracted retail tracks decoded at 50 ms per sample, with 50–330 samples. This checks clip data and isolated translation. Full mission execution, actor conversion and visible combat require separate evidence.

### W8 scripted flybys

Raven 85f5846 and d71d53e8, game/g_breakable.cpp, and the corresponding OpenJK SP branches distinguish the map-object fighter from the legacy game/g_main.cpp test mover. Neither archive set contains models/test/mikeg/tie_fighter.md3. The mover compatibility case needs an authored mover and model for a separate flight check. Neither MP path imports these campaign owners.

- Outcast schedules TieFighterThink. At zero health it returns before banking, firing or pass sounds. Neither shipped scripted fighter supplies positive health. Preserve that default. An eligible fighter uses the approach and facing gates and a single 8000-unit/s bolt.
- Academy disables that automatic attack. The six destructive Byss fighters receive two 3000-unit/s shots per activation through TieFighterUse. Vjun's two bombers use the heavy damage gate and proximity timer. Native sweeps and the event queue carry the bomb to a single self-attributed 900 damage, 500 radius blast. The original hidden effect carrier is replaced with a bound effect. Generic object impact reactions and sound remain separate.
- The converter excludes static displays and train attachments from ship dispatch. Ten scripted ships bind twelve flight tracks in entity definitions. Save data retains the attack deadlines, bank history, bomb trajectory and terminal flag. No multiplayer wire changes.

Release, fresh diagnostics, four-variant RBSP emission, combat policy, saber sweep, archive, material and MP option checks passed. Standalone native translation accepted all 28 instructions of startbombers. Mission follow-up must recheck north7 at byte 430 (CHAN_AUTO sound), fly_overs1 at 2960 (west flight task on x_wing2, which needs its own receiver binding) and tie_wave_1 at 2589 (player AFFECT) with their surrounding script bindings. These probes do not establish end-to-end mission playback. W9 must check ship motion, enable/use, collision, death targets and mid-flight restore on the staged build.

### W8 portal conversion

Raven's 64-unit plane test keeps the untargeted world mirrors on duel_hangar and yavin_final. The archive scan found an orphan camera in kejim_base and no targeted pair in the shipped BSPs. The separate cairn_dock1 door material has no portal entity and uses a blended image instead of the black fade stage. That unbound overlay still needs native material handling and a door fixture.

For all four variants a targeted planar portal retains its collision hull, routes only the selected shader's triangles to a dedicated model, and uses a screen-projected remoteRenderMap beneath the overlays. Multiple ambiguous bindings are rejected. The existing distance fade approximation remains. Four-way native map fixtures cover entity and model keys and mirror exclusion. Material fixtures verify unbound rejection, overlay order and both native rendering paths. These are converter checks only. Runtime selection and remote visibility require their own checks.

### W8 portal cameras

Raven JK2 and JK3 game/g_misc and the OpenJK branches agree on the 100 ms link delay and one-time aim. SP walks targetname order, wraps, gives a positive camera wait priority over the surface wait, and only automatically cycles unnamed surfaces with multiple owners. Manual use belongs to named SP surfaces. MP chooses once on the server and honors NOSWING. Camera angles are consumed by G_SetMovedir. JKX keeps the full native direction instead of compressing it through the Raven byte table.

Q4 draws the viewer-relative projection. The visible portal list adds remote areas to the original player and snapshot visibility without recursively unfolding another portal. SP retains links and scheduled events through save, while MP sends the resolved destination on the portal entity alone. No existing player payload changed. Native remote rendering starts visibility at the transformed eye and lacks Raven's remote near clip and coincident-camera mirror fallback.

The SP camera_aim source in this group belongs to misc_camera. Outcast uses its security view and player input path. Academy still lacks that security owner. Do not count portal target selection for it.

Release and fresh diagnostics passed. Policy checks cover link delay, cycling, wait priority, speed retention, roll truncation and MP swing. RBSP, archive, material, saber sweep, combat policy and MP option fixtures passed. Pending W9 checks require a controlled targeted plane, SP save during cycling and a second client beyond a closed visibility boundary. No stock targeted pair was found. All four outcomes remain partial.

### W8 arena effect conversion

The retail archive audit found 47 runners on four Outcast MP maps and 309 on six Academy MP maps. Neither FFA Raven nor CTF1 uses one. Academy FFA2 has 28 damaging torches. All 225 Academy fire runners use the yavintorch_lp sound set. Its only actual cue is a looping middle sample. The native sound importer keeps empty start and stop channels empty.

WriteArenaEffect keeps the Outcast fxTarget aim separate from the Academy target aim, exports target and target2 independently and preserves delays in milliseconds. Marker origins back up authored references. Academy arena entities bypass the campaign effect whitelist. Four-way RBSP map checks passed for MP-only emission, aim, cue binding, timing, damage and sky marker export. Runtime execution and individual visual declarations require separate coverage.

### W8 arena runner scheduling

Both Raven MP g_misc.c implementations aim once, rearm per pulse, start immediately when enabled and deliberately call the trigger twice on a one-shot. Outcast uses fxTarget for aim and target for use. It installs use before the 300 ms link, waits 100 ms and emits an unreliable effect per pulse. Academy installs use at the 400 ms link, waits 200 ms, aims at target, fires target2 and applies server-owned radius damage with flag 4. Academy portal classification tests the authored sky origin at 1050 ms. Only an activated sky runner receives a visibility exemption.

Academy CG_FX receives continuous or one-shot state. The original strict comparison repeats state 10 until wrap. Independent client timing and the local sound loop survive normal snapshot updates. The new entity has 7 bits of inactive or 199 bits of active state before native delta coding. Existing player snapshots are unchanged. The native Outcast message includes the traced endpoint. OpenJK retains the title split. JKX keeps cosmetic random draws independent of server decisions.

Release, resolver diagnostics, static policy checks for all variants, native map, materials, archive, saber, combat and MP option fixtures passed. Visual media and live verification are separate. W9 must check first pulse, stop, target count, torch damage, loop teardown, sky-only rendering and observer resynchronization in the staged runtime.

### W8 arena runner media

The native converter selects 14 distinct paths across both MP titles, sharing the fire path while reading each game's own graph. Nine title-specific fire, steam and dust graphs use bounded stage parsing. The remaining templates bind Outcast laser, Academy crystal beam, dome, red shield, explosion and ion cannon. Unknown graphs warn with the map and entity and retain gameplay targets. The campaign ion cannon keeps its existing effect name.

Raven FX_ORG2_FROM_TRACE uses a solid trace. JKX submits its endpoint to BSE. Material choices use a dedicated presentation stream per pulse. BSE uses linear particle envelopes, omits rotation delta and samples width per pulse. Raven can vary width each frame and choose shaders per particle. Ring models retain 32 sides at distance. Gravity uses the default MP magnitude of 800. These adaptations keep presentation partial. W9 must check converted declarations, torch and steam timing, directional beam endpoints and sky visibility in Vulkan. No live result inferred from the archive audit.

The retail entity scan matched all 47 Outcast and 309 Academy runner references. Release compilation, fresh clangd diagnostics and native BSP, archive, material, combat, saber and MP options fixtures passed. The BSP fixture exercises propagation of six and eighteen material choices from supplied cues. It does not execute the EFX importer. Full archive conversion and visual playback remain pending.

### W8 skeletal world displays

The active SP_misc_model_ghoul branch at Outcast 85f5846 and Academy d71d53e registers the authored model, initializes Ghoul2 and sets a radius of 50. Neither calls SetMiscModelDefaults or SetMiscModelModels. Those helpers serve stations, cargo and other separately spawned devices. The call scheduling set_MiscAnim, its alternating Kyle poses and the test hull are in the disabled branch. Both MP spawners free the test object. Earlier claims that this display needs a running animation task are superseded.

OpenJK aa56c69c and 6762c5fa fix authored placement in Outcast and Academy. OpenJK 3f6bc1df adds vector-first scaling and retains the bottom of the supplied bounds. JKX follows those changes. The SP exporter reads each GLM's skeleton, bakes the selected scale into the native bind pose and writes an independent model declaration per entity. The non-solid cinematic_hand_prop introduced in 1447df947 supplies the native animator, model bounds and save path. It receives no hand binding or alternating animation task.

The archive scan found a comlink on Artus Mine and a comlink and crystal on Kejim Base. Both assets use the built-in identity skeleton. No Academy map supplies this classname. Check representative displays and restore in W9, with a synthetic Academy placement. The four-variant map fixture checks scale precedence, bottom offset, rotations, names, skill filtering and MP omission. GLM fixtures cover malformed headers, unmodified source vertices and scaled MD5 offsets.

Release client, dedicated server, game and native test builds passed. Fresh LLVM 23.1.7 diagnostics found no errors in the converter, map writer, skeletal writer or native BSP test. BSP, archive, material, saber, combat and MP option checks passed. The two stock GLM texture names resolve to the comlink and crystal JPEGs. Full scene conversion, rendered placement and save restoration remain unverified.

### W8 model switch caller review

This supersedes the earlier partial comparison for world.model-toggle. In Outcast 85f5846 and Academy d71d53e, g_functions.h enumerates useF_misc_model_useup and useF_switch_models. The USECASE macro in g_functions.cpp dispatches each value, but no SP initializer or subsequent assignment selects either value. The OpenJK trees retain the same registrations and lack of producers. Neither MP title uses this pair. No implementation credit is due for the two unreachable SP outcomes.

The Kejim Base cutter has USE_MODEL and USE_NOT_BREAK set. In both campaigns g_breakable.cpp selects useF_misc_model_use. Bit 64 suppresses destruction and bit 32 toggles between sound1to2 and sound2to1. This is the live world.breakable-model decision. In JKX the cutter export supplies model_alternate to [Event_Activate](../../src/game/Misc.cpp "idStaticEntity::Event_Activate"), which switches the model and returns. Its general branch remains callable in both campaigns. It cannot consume the Raven one-shot action. Do not clear the cutter's callback or add a target pulse. Recheck if a use-function assignment is introduced or if the cutter producer changes.

### W8 arena shader rendering

Both MP variants need a draw-time substitution for Raven's shader-state updates. The render world now resolves one destination after skin selection and uses its activation time in seconds for material evaluation. Reset clears the world's table, including reused map loads. Collision, traces and source declarations retain their original materials. Renderer contracts and Release compilation passed. The new rendererMaterialRemapSelfTest exercises one-hop resolution, time offsets and world isolation in the W9 Vulkan batch. Activation and late join remain separate checks.

### W8 arena shader conversion

The MP scene pass collects targetShaderName and targetShaderNewName after material export. It associates each source entity with its scene declarations, including multiple aliases, and exports destinations referenced only by an activator. Standalone triggers retain their source ID. Neither campaign imports this table. The importer diagnoses missing scene bindings, including model-only sources that still need model exporter aliases. None of the 19 Outcast or 23 Academy MP BSPs supplied an authored pair. The native volume fixture covers MP relay emission, deduplication, malformed names and SP exclusion. Replication is checked separately.

### W8 arena shader activation

Raven JK2MP G_UseTargets and JK3MP G_UseTargets2 publish the substitution before checking the target name. OpenJK retains that ordering. JKX follows it for resolved and named targets, including remap-only relay pulses. Optional intermediate counter targets still require a name. The campaigns have no corresponding table.

Each arena preserves insertion order for up to 128 case-insensitive sources and permits updates at capacity. Reliable world events identify the arena, source binding and original activation millisecond. Initial connections and arena changes receive the current slots. Clients replay subsequent slots to keep the last destination clock authoritative and round seconds as BuildShaderStateConfig does. Player snapshots are unchanged.

The native policy fixture checks bounds and replacement. W9 must run both MP world-mover fixtures with a startup change before join and eight subsequent relay changes, plus rendererMaterialRemapSelfTest under Vulkan. Check original timestamps, stable slots and rendered materials. Both outcomes remain partial until the model exporter supplies source aliases for a shader used only by a standalone model. Check with an arena containing a model-only surface and a remap-only relay.

### W8 arena shader reset

Both MP variants rely on a level-local shader state. Raven reconstructs it from the active config string. Q4 can repopulate the same arena without deleting worldspawn. A reliable remap waiting for its snapshot time still matched that surviving entity and arena after SET_INSTANCE. ClientSetInstance calls InstanceClear before PopulateFromMessage, so the client now discards only prior remaps for this world at that boundary. The joining baseline follows SET_INSTANCE. No wire or campaign changes.

InstanceEventBoundary checks removals at the head, middle and tail and preserves unrelated events in order. W9 should restart the same tournament arena with an outstanding change, then verify the next baseline wins. Model-only aliases remain a separate conversion dependency.

### W8 arena model shaders

The MP G_UseTargets and G_UseTargets2 paths described in [arena shader activation](#w8-arena-shader-activation) also affect shaders used only by models. R_RemapShader considers every material variant for a single source, even with different lightmaps. Use OpenJK's last filename suffix handling for both imports. This preserves dotted directories where the older Outcast first-dot rule would truncate them.

The scene exporter now retains pending pairs through MD3 and GLM binding. RecordModelRemaps captures final declarations, including reused names, skin substitutions and shared asset paths. FinishArenaRemaps diagnoses an unresolved source after all supported scene models are bound. Independent character and equipment packages outside the map export are beyond this scene inventory. Campaign output is unchanged.

TestMapVolumes checks a remap-only relay, two model aliases with no BSP match, a mixed brush/model pair, case and extension handling, invalid tokens, duplicate suppression and both SP exclusions. The fixture supplies model binding names directly. Real archive extraction and Vulkan display are separate from that check. W9 retains the MP replay and reset checks in [arena shader reset](#w8-arena-shader-reset).

### W8 weather entity import

Outcast 85f5846 code/game/g_fx.cpp registers campaign precipitation and cloud layers. CODE-mp has no equivalent weather dispatch. Academy d71d53e code/game/g_fx.cpp adds wind, wind zones, puffs and lightning parameters. Its misc_weather_zone exports a padded inline-model box. The MP copy frees that entity and registers space dust. The MP wind producer appeared in OpenJK 51d18b3c. The importer accepts it for maintained Academy compatibility.

WriteWeather records source order and explicit field presence alongside defaults. Numbered puff commands retain duplicates. WriteWeatherMarkers keeps the original convex planes in worldspawn, independent of solid and liquid export. Each plane retains the original distance sign. Native volume fixtures check all four dispatches, explicit zero counts, bounds, ordered puff fields, sky marker polarity and material references. Conversion alone supplies no visible weather. Runtime command interpretation and presentation are reviewed separately.

### W8 weather material bindings

The scene exporter uses the original Outcast rain JPEG's red channel as alpha and preserves its RGB, as in 85f5846 code/renderer/tr_worldeffects.cpp. Snow uses the native white texture for the original untextured points. The Academy scene path binds the installed rain, snowflake, snowpuff and smoke images with additive vertex color, including fog requested by wind. Paths follow the output asset namespace. The JK2MP exporter skips these declarations. The scene must be converted with this version before runtime appearance can be checked. No campaign bakes or staged assets changed here.

### W8 weather runtime and passing sounds

The shared view hook submits world-owned transient geometry. Each distinct weather command creates one system. The native renderer owns visibility, depth testing and material blending. Client time advances particles only once per simulation tick, with independent random state. Reload reconstructs the presentation and cell cache from worldspawn. There are no new snapshot or save fields.

- Outcast 85f5846 code/game/g_fx.cpp uses 500 rain drops and 1000 snowflakes when counts are absent. OpenJK a09d4827 adds scaling and 102bfa5b requests wind. Preserve the cylindrical rain field, projected snow points and explicit OUTSIDE test. The campaign cloud-layer entity still needs its ET_CLOUD presentation.
- Academy d71d53e code/game/g_fx.cpp combines intensity, fog and wind flags. OpenJK restores light rain and wind for old unflagged maps. The renderer has no corresponding particle command for lightsnow, heavysnow, swirlingwind or puff0/puff1. Keep the independent mist decisions. Lightning deadlines, fog flashes, thunder, outside shake, puff saber feedback and cloud-layer presentation remain open.
- Academy MP d71d53e codemp/game/g_misc.c sends the authored dust count, fixed snow with fog and constant wind, and default rain. OpenJK 1b8f769f adds intensity flags and 51d18b3c adds wind. The game discards misc_weather_zone. JK2MP has no weather producer. Check visual timing and particle bounds in Vulkan. Per-cloud counts beyond 16383 produce a warning and are capped at the native quad index limit.
- Before a particle cloud exists, COutside requires an OUTSIDE brush and rejects solid or water contents. Once initialized, Academy samples 32-unit cell centers with the authored marker polarity. JKX caches visited cells per world. Rail_Update checks the actual player origin before applying the existing approach and sound latch. This supersedes W3's explicit outside assumption.

WeatherPolicies and RailTest cover dispatch, count and speed settings, intensity precedence, marker polarity and snapping. W9 must check both campaign weather fields, Academy MP fog, dust and wind, and a passing cue in jkx_rail.py. The rail fixture supplies weather keys in the isolated writable profile and leaves staged geometry untouched.

### W8 cloud geometry and outdoor shake

Raven 85f5846 and d71d53e SP CG_Clouds and RB_SurfaceClouds agree on twelve segments, four disk or six tube rings, inverted tube curvature and world XY texture coordinates. Both campaigns build the authored ET_CLOUD mesh once, with the alternate haze option and vertex fade. Native rendering owns submission. CloudTest checks the seam, profile and ring brightness. Material availability is a separate import check.

Academy g_main.cpp and OpenJK retain the outdoor shake check before entity simulation. RunFrame samples the player body against the weather cells and refreshes the 100 ms pulse once, subject to the native shake preference. Outcast and MP skip it. ShakeTest covers the policy. Live checks await W9.

### W8 weather media and global fog

The SP fx_cloudlayer import resolves both gfx2.shader haze variants from the source title. Outcast provides bhaze. Academy lacks that image and the cached haze effect, so conversion diagnoses the missing input and leaves the layer unbound. Verify with a supplying archive and a stock Academy import.

Academy SP rain with lightning or heavy fog imports four positional and two close thunder cues and the huge_lightning and small_explode templates. Native BSE supplies line jitter and particle envelopes. Exact EFX spark bounce remains a presentation difference. The last global BSP fog supplies the flash target per R_LoadFogs, excluding local brush fog. Q3VolumeTest checks campaign and MP binding boundaries. Live media playback awaits W9.

### W8 Academy storm scheduling

Academy SP d71d53e and OpenJK g_fx.cpp SP_CreateRain and fx_rain_think agree on the initial 4–8 second delay, outdoor gate, independent strike and flicker draws, short-circuit sound roll and count-down cadence. Preserve the overwritten strike delay draw and the final 1–12 second pause. Native world events retain each source, due time and remaining flashes through the save queue. The original fog color lives in saved spawn arguments. A downward native trace supplies the bolt and impact endpoints. No storm event runs in MP or Outcast.

StormTest checks inclusive ranges and the flash sequence. W9 should save mid-flash, verify a single resumed sequence, and check exterior strikes, indoor suppression and global fog restoration. No live verification claimed. The earlier puff note is superseded. WF_PUFFING alone has no saber consumer in the pinned game. Trace precipitation fizz, acid exposure and gust reactions separately through saber, damage and movement.

Batch check across W8 cloud, import and storm changes: Release game, client and dedicated builds passed. Native BSP and material fixtures, 12 archive checks, combat policy including cloud, shake and pulse assertions, saber sweep, MP options and renderer contracts passed. The isolated rail fixture now requests two cloud layers. Its Vulkan run remains pending.

### W8 weather sampling and saber exposure

Outcast 85f5846 SP_CreateRain sets WF_RAINING independent of particle count. OpenJK codeJK2 later guards this flag with r_weatherScale. JKX keeps the original gameplay flag and checks explicit exterior contents. Academy d71d53e and OpenJK use the weather grid and R_GetChanceOfSaberFizz, averaging gravity divided by 20000 across water systems, excluding fog. Local wind zones have strict boundaries. Gust speed sums magnitudes independently of vector cancellation. The query requires more than 1000 units per second. Consumer coverage for acid damage and gust reactions is separate.

WP_SaberDamageTrace in both campaigns runs on the damage deadline after acquiring a previous blade pose. The map supplies the precipitation rule, the wielder supplies effective equipment restrictions. See the [saber review](jkx-saber-source-inventory.md#w8-saber-precipitation). No MP blade consumer. ShakeTest checks mixed weather samples, gust threshold and zone edges. Live effects require converted declarations.

### W8 fizz assets and cloud scrolling

The native converter validates the stock saber/fizz and world/acid_fizz media lists against the supplying title. Each effect uses one shader with three rainfizz choices and shared steam. Only the saber has flash and flare stages, and only Outcast adds a light. Campaign slime can request the Academy acid effect without rainfall. JK3MP precaches it on acid rain, with no SP blade or damage path. Q3VolumeTest checks title and mode filtering.

Raven gfx2.shader and OpenJK tr_shade apply haze scale before scrolling. Native idMaterial::MultiplyTextureMatrix postmultiplies, so export the scroll first to avoid scaling down its speed. Check authored rates on an Outcast cloud layer in W9. Stock Academy still lacks bhaze.

### W8 acid exposure and protection

Raven d71d53e and OpenJK P_WorldEffects check health, pain, exterior acid and AcidPainDebounce after liquid damage. ClientEndFrame and ClientThink correspond to UpdateAir and the end of NPC Think respectively. Academy NPCs knowing Protect start it directly if inactive. Other eligible actors request one point of slime damage. No other variant gains this rule.

G_Damage handles MOD_SLIME separately from the outdoor eligibility check. The native trace tests occlusion and the posed model. The saved cooldown advances even on a miss or hazard immunity. Use the global water average for indoor slime too. See [combat](jkx-combat-source-inventory.md#w8-acid-damage) and [Force](jkx-force-source-inventory.md#w8-forced-protect). StormTest checks response and duration. Verify sheltered, exposed, shielded, hazard and mid-debounce reload cases in W9.

Batch evidence for sampling, fizz and acid: Release game, client and dedicated builds passed, along with fresh resolver diagnostics, native BSP and material fixtures, 12 archive checks, combat policy including weather and acid assertions, saber sweep, MP client options and renderer contracts. Live weather playback and mid-exposure restoration remain pending.

### W8 Academy world story override

Only Academy SP d71d53e code/game/g_spawn.cpp SP_worldspawn and its OpenJK counterpart read tier_storyinfo during map setup. Omission retains the arriving value. An explicit zero resets it independently of clearstats. The native converter writes the field only on the campaign world. RestorePersistantInfo applies it after the persistent dictionary copy, before selection and the next campaign store. This is separate from target_level_change increment handling. The mixed BSP fixture checks an authored zero in all four variants. Check a transition with a carried tier and both an absent and explicit key during W9.

### W8 Academy wind reaction

Raven d71d53e code/game/bg_panimate.cpp TorsoAgainstWindTest and OpenJK gate the torso pose on a gameplay gust, exterior exposure and facing into the wind. The [player review](jkx-player-source-inventory.md#w8-wind-pose) supersedes the earlier missing consumer. Neither Outcast nor the arena variants use this test. The Academy renderer computes gusts from authored weather zones independently of vegetation.

PM_WalkMove is called only with pml.walking set. Negative gravity and successful jumps clear it and immediately leave the walk path. The later acceleration multiplier requires !pml.walking. Retain the native acceleration path for ordinary walking. The Academy cloud layer still requires the source archive to supply gfx/world/bhaze. Validate a supplying archive separately from stock weather.

### W8 Academy breath defaults

Academy SP d71d53e SP_worldspawn and OpenJK initialize cg_drawBreath from the world, defaulting to zero. Restore resets that map default. The native converter preserves breath, imports misc/breath and imports misc/waterbreath for maps with water. The weather binding test exercises mode 3 in all four exports. JK3MP enableBreath has no corresponding CG_BreathPuffs consumer. No Outcast equivalent. See [timed actor breath](jkx-presentation-source-inventory.md#w8-timed-actor-breath). Other world defaults, including ambient sets, remain under review.

Batch evidence for tier overrides, gust poses and breath: the Release client, dedicated server and game module compiled with fresh resolver diagnostics. Native BSP and material fixtures, 12 archive checks, combat policies, saber sweep, MP client options and renderer contracts passed. The actor bindings and map declarations require fresh native conversion before the W9 staged Vulkan checks. No campaign maps were regenerated in this batch.

### W8 Academy asteroid fields

OpenJK 260c59c2 codemp/game/g_trigger.c lines 1812–1996 supplies the field controller. It is present at OpenJK 14cea156 and absent from the pinned Academy d71d53e release spawn table and triggers. Neither SP nor Outcast MP registers this operation. Existing rotating brushes retain their source identity. The native converter writes one physical clone definition per selected template, sharing its model and collision. The field uses the submodel bounds expanded by one unit on each side as in CMod_LoadSubmodels.

The server counts live children by instance and owner spawn ID. OpenJK writes health for a missing count and exhausts its search for a solitary template. Both leave the field empty. Invalid selections consume no native entity slot. A successful draw copies current template health, chooses opposite faces, rounds travel up to whole seconds and spins continuously during the finite quarter-sine move. Native periodic mover snapshots carry both trajectories. Blocked movement uses Q4 rollback and crush handling. No new network fields.

Ship boundaries and hyperspace remain missing. Both require Academy MP vehicle clients. The campaign mount rejects MP at spawn. The vehicle subsystem must first provide fighter and pilot ownership, damage state, movement flags and replay. Then check boundary rejection, unpiloted destruction and the two-travel-time turn deadline, followed by marker-relative transfer of ship and pilot at 75% of the four-second hyperspace window. An on-foot teleport cannot verify either path.

The LLVM 23.1.7 Release build, four-variant synthetic BSP conversion, deterministic population and travel fixtures, archive and material tests, saber sweep, MP options and renderer contracts passed. Fresh resolver diagnostics found no errors in the six affected translation units. Live clone replication, contact and removal require a custom MP field with two rotating templates. The installed map inventory found no such field.

### W8 Academy static model transforms

The release d71d53e code/game/g_spawn.cpp F_ANGLEHACK replaces pitch, yaw and roll when a scalar angle follows the vector. Seven taspir1 entries supply a 180-degree roll followed by angle -2. Their final orientation must be (0, -2, 0). In codemp/game/g_misc.c the server frees the entity. The original codemp/cgame/cg_main.c CG_CreateModelFromSpawnEnt separately applies a nonzero yaw, preserving the other axes. Both releases apply nonzero uniform scale last. OpenJK MP b319c52f moved to vector-first scale and angles in cg_spawn.c, so that later change does not describe the original behavior. The earlier W4 static-model note used the maintained MP branch for this comparison.

[ReadPlacedModel](../../src/tools/q3converter/Q3Convert.cpp "ReadPlacedModel") delegates to [ReadPlacedTransform](../../src/tools/q3converter/Q3Map.cpp "ReadPlacedTransform"). Academy static props default to the zero origin when omitted. Ordinary props keep their existing origin requirement and angle precedence. The shared MD3 exporter bakes scale into the LWO and the map supplies rotation. The archive scan identified 6,210 SP and 484 MP static props, including 1,911 and 237 vertical visibility hints respectively.

The cgame probe adds one unit and zoffset for visibility. SP uses the result for lighting too. Native Q4 uses transformed render bounds in idEntity::UpdatePVSAreas, with native lighting and shadows. Preserve source_zoffset as editor metadata and leave the render and collision origins untouched. W9 should check rotated scenery and visibility at portal boundaries. The synthetic transform fixture passed for ordering, zero and nonzero yaw, both scale keys and an unchanged origin across all four variants. LLVM 23.1.7 Release compilation, fresh converter diagnostics, RBSP, archive, material, combat policy, saber sweep, MP options and renderer contract checks passed. No maps were regenerated or visually qualified in this batch.

Related dependencies reviewed during this batch

- Academy MP conditional walls still require server-side ICARUS loading. ReadAcademyScenery defers multiplayer brush scripts and WorldSpawn skips campaign scripts. After the mission subsystem supports MP callbacks, exercise a scripted use followed by a late join and verify callback order, visibility and collision.
- Academy SP Byss tie_wave_1.ibi at instruction 2589 needs nested TASK and AFFECT, GET(SET_COUNT), player FLUSH and SET_DAMAGEENTITY. Check the last fighter and player queue when the death counter reaches zero. The Vjun1 bomber also needs the generic G_RunObject impact cues before TouchTieBomb. Its impact damage is below the unboosted retail gate.

### W8 SP object contact cues

Raven 85f5846 and d71d53e code/game/g_object.cpp G_RunObject and their OpenJK counterparts play impact cues after an advancing sweep, before DoImpact and the object's own touch handler. A clear trace, stationary collision or embedded nondamageable surface does not fire them. The corresponding MP calls are commented out in both releases. Native Q4 supplies sweep results and emitter lifetimes. No new save fields or replicated events.

[Think](../../src/game/jkx/sp/entity/ThrownModel.cpp "jkxThrownModel::Think") consumes the first collision and the incoming velocity. [Event_RunObject](../../src/game/jkx/jk3sp/entity/TieBomb.cpp "jkxTieBomb::Event_RunObject") follows the same presentation decision before the Academy bomb settles and explodes. Outcast requests objectHurt on damageable targets before objectHit. The original archive omits objectHurt, so only custom sets with that sample bind it. Academy selects the heavy sample strictly above mass 100. Damageable targets get the kick effect along the reversed trajectory, scenery gets the silent version along the contact normal. The hit sound accompanies either effect. A breakable that already owns its death suppresses the extra break sound.

The native scene exporter resolves object sounds for gravity props and scripted throws, plus Academy bombers. It imports the four authored steam stages of both kick effects into BSE and uses the five kick samples in the audible variant. No projectile or explosion tuning. In Vjun1 the unboosted bomb's impact mass of one and base speed at most 300 keep generic damage below the threshold even with fragile doubling. Trigger-accelerated custom bombs remain unqualified. Byss still requires the separate nested ICARUS operations recorded under W8 Academy static model transforms.

LLVM 23.1.7 Release compilation and fresh resolver checks passed. The native sweep fixture covers moved and stationary contacts, obstruction, damageability, the heavy cutoff and both MP exclusions. RBSP worldspawn binding checks, combat policies, archive and material fixtures, MP options and renderer contracts passed. Retail scene export and in-game BSE and sound playback await W9. Check Vjun1 for one contact followed by one explosion and verify a thrown campaign object against actors and scenery.

### W8 boosted bomber impacts

Academy d71d53e code/game/g_trigger.cpp trigger_push_touch overwrites trajectory velocity, base and time before G_RunObject resolves the contact. OpenJK retains that order. A successful native push now restarts the bomb trajectory at the current position and tick, even if the new velocity is identical. The existing touch event and all four player paths use the same acceptance checks. Ordinary campaign actors and both MP modes have no bomber-specific response.

[Event_RunObject](../../src/game/jkx/jk3sp/entity/TieBomb.cpp "jkxTieBomb::Event_RunObject") uses the post-push velocity for contact cues and the shared [DoObjectImpact](../../src/game/jkx/sp/entity/ThrownModel.cpp "jkx::DoObjectImpact") before the terminal touch. The generic calculation adds the quarter-second gravity bias once. The bomb has no self-damage health. After a direct hit, revalidate the entity before splash. The original owner, deadline and saved trajectory fields still drive continuation.

At gravity 800 the Vjun1 release speed of at most 300 cannot reach the generic damage threshold. LLVM Release compiled and fresh diagnostics found no errors. The deterministic sweep cases passed for the mass-one boundary for boosted impacts, fragile doubling and zero-fraction contact. W9 should compare an ordinary drop with a pad launch into a damageable target, including an equal-velocity pad, and verify one terminal event. The separate Byss fighter script remains open.

### W8 Academy fighter tasks

The Byss wave calls breakme without waiting for remote actors. The task increments fNumDeadTies and dispatches to TieDeathCounter. Only a zero count dispatches the player flush. The five nested turret receivers belong to a separate DamageShip task. Declaring that task does not inflict damage. See [mission event ownership](jkx-mission-source-inventory.md#w8-fighter-receivers).

The native converter now accepts the shipped tie_wave_1.ibi through all 178 translated instructions with the test sound resolver. The synthetic wave fixture checks nested ownership, dispatch, both shake ranges, an uncalled damage task and rejection of a zero-minimum root wait. Outcast retains its existing task restrictions. No MP campaign commands were enabled. Release compilation, fresh clangd diagnostics, RBSP, archive, material, combat policy, saber sweep, MP options and renderer contract checks passed.

Keep the Byss integration partial. Check the production sound imports and six flight tracks in the converted mission. At counter exhaustion verify the player loses only the intended queued callbacks, and that no dormant turret damage is delivered. A translation probe cannot establish live callback order.

### W8 security camera ownership

The SP camera implementation moved intact from jk2sp/camera to sp/camera. The Outcast gate is still in effect at this structural checkpoint. The two campaign versions of camera_aim in g_misc.cpp both track a moving aim target and gate the movement loop on changing angles. Multiplayer uses the separate portal implementation. The move preserves saved class names, event registration and prior review history.

### W8 security receivers

The installed Academy SP maps have 19 misc_camera receivers. Ten point at func_train, seven at info_notnull and two at info_null. They occur in t1_fatal, t1_sour, t2_dpred, t2_rancor, t3_hevil and taspir1. The native exporter retains live aliases, folds static points into aim_origin and binds the head, raised base and motion loop per scene. Academy includes both impcam MD3s and cameramove_lp2.wav. The two optional camera_on and camera_off clips were absent. No substitute was added.

Both SP games use [Aim](../../src/game/jkx/sp/camera/SecurityViewCamera.cpp "jkxSecurityViewCamera::Aim") every 100 ms. Wrap the scaled angular velocity before applying the timed stop and compare consecutive directions against 0.01 squared for movement audio. The player's actual command is sampled before masking. The same owner now handles timed cycling, input exit and target dispatch. See [mission evidence](jkx-mission-source-inventory.md#mission-security-view). MP has no SP security receiver. The machinery exporter leaves the existing spotlight, beacon, welder and cannon paths separate.

Release and fresh diagnostics passed. Four-variant native conversion checks cover fixed aims, default and custom waits, links and both models. Native decision checks cover use on the deadline and one tick later, movement precedence, jump and Outcast block exit. Archive, material, saber sweep, combat policy, MP options and renderer contracts passed. W9 should check a moving train and private view restoration during a cycle. The destruction spark binding and screen overlays remain presentation dependencies.

### W8 portal aim and mirrors

The four pinned g_misc sources at 85f5846 and d71d53e8 encode aim through DirToByte. CG_Portal decodes before constructing its perpendicular and roll axes. OpenJK retains the same 162 directions. [LocateCamera](../../src/game/jkx/entity/PortalCamera.cpp "LocateCamera") resolves the closest direction with first-index tie breaking, including zero input. The six-decimal icosphere table matches all four releases. The selected vector travels through the existing SP save and MP snapshot fields.

R_GetPortalOrientations compares all three marker coordinates before projection. [Present](../../src/game/jkx/entity/PortalSurface.cpp "jkxPortalSurface::Present") selects the native mirror at coincidence and returns to a remote camera on a later distinct link. A mirror contributes no remote PVS. The converter emits two material declarations for targeted planes using the same images and authored overlay stages. Untargeted planes retain one mirror. No shipped targeted pair was found in the W8 inventory, so no campaign geometry was rebuilt.

LLVM Release, fresh diagnostics and native fixtures passed. Coverage includes 162 direction round trips, oblique and tied directions, exact coordinate comparisons, four-variant material keys, overlay order, shared byte accounting and one-byte-short rejection. RBSP, archive, material, saber sweep, combat policy, MP options and renderer contracts passed.

Keep all four portal results partial. R_RemoteRender currently clears parent clip planes and uses the transformed eye for initial visibility. Renderer integration needs the destination plane and camera origin separately. In W9 test a foreground occluder behind the destination plane, a transformed eye outside the room, a cycle through coincidence and a late join. Check that the ordinary security feed path remains independent.

### W8 portal exit projection

Raven seeds visibility at the destination marker and clips against its forward plane. See `renderer/tr_main.cpp` in 85f5846 (code 733, 998–999 and CODE-mp 700, 971–972) and d71d53e (code 755, 1016–1017 and codemp 742, 1009–1010). OpenJK rd-vanilla retains both decisions.

Across all four variants [`GetRenderView`](../../src/game/jkx/entity/PortalSurface.cpp "jkxPortalSurface::GetRenderView") provides the selected camera, decoded aim and transform. Q4 projects the current parent eye per view, keeps the visibility seed fixed at the exit and uses the native oblique near plane to exclude geometry behind it. Skipping the clip preserves the seed. Ordinary cameras keep their fixed eye and mirrors keep reflection. SP cycling and MP server selection retain separate owners. Pair game API 71 with renderer API 45 and the matching engine. Save and snapshot fields are unchanged.

Release build and staged hash checks passed. Pit on muted 1280×720 Vulkan loaded game DLL `5E42ECFFF87A52ECD60FF1C5EFB0B9E1A29A99D6A1B2BFAAD8C669C401A437D0`. The renderer self-test checked displaced eyes, asymmetric projection, signed exit clipping, fixed visibility, diagnostic bypass and subview exclusions. W9 still needs an authored linked surface and MP late join to verify visible output and camera selection. Renderer demo playback records the fixed view only. Check remote portal metadata round trips in RenderWorld_demo before claiming replay equivalence.

### W8 script lookup of navigation tags

Both SP games add static navigation goals to the generic reference table. See 85f5846 code/game/g_nav.cpp 1294–1449, Q3_Interface.cpp 1886–1901 and g_ref.cpp 120, 278. Academy d71d53e code/game/g_nav.cpp 264–275, Q3_Interface.cpp 8112–8127 and g_ref.cpp 122, 282 agree. OpenJK retains explicit angle lookup. Arrival alone does not force a turn.

[FindTag](../../src/game/script/Script_Thread.cpp "idThread::FindTag") resolves static markers by their authored names, preferring the first source entity on duplicate generic tags. Dynamic NPC goals remain separate. Both SP translators use the returned entity for tagged angles, origins and rotations. Mover travel and camera MOVE/PAN consume the same raised position and stored axis. Camera cut ownership stays with camera entities. Regenerate translated scripts to pick up the new event. Unrelated task joining, wait scheduling and voice dispatch in WriteIcarusBody are unchanged.

W9 check TITLE_TAG_LOOKUP_OK on Pit and Yavin1b in jkx_title_runtime.py with --switch, including actor alias rejection. Raw navigation links and MP NPC execution remain separate. Outcast MP has no corresponding campaign operation.

### W8 Academy designer nodes

Academy SP registers goals and combat points as graph nodes in d71d53e code/game/g_nav.cpp, NPC_combat.cpp and g_navigator.cpp. OpenJK retains SP_point_combat and NAV::SpawnedPoint. Outcast keeps its existing narrower flag validation. Both campaign imports now share [ReadCombatPoint](../../src/tools/q3converter/Q3Convert.cpp "ReadCombatPoint"). Academy allows 512 points per level. [WriteAcademyNodeTargets](../../src/tools/q3converter/Q3Map.cpp "WriteAcademyNodeTargets") keeps the graph name and target, target2 through target4 and targetJump separate from activation names. Neither MP import synthesizes Academy campaign nodes.

Archive inspection counted 2,998 Academy combat points and 271 formerly dropped destination slots, 75 on goals and 196 on combat points. These are source counts. The four-variant native RBSP suite passed including Q3VolumeTest edge retention, Use isolation and tagged ICARUS placement. In W9 verify three combat points on a fresh Yavin1b export plus xtra_jaden_nav0 → xtra_jaden_nav1, roshlandnav2 → w71 and roshjumpnav2 → dnav2. No campaign map was replaced. Native AAS remains responsible for collision-aware travel. Explicit link arbitration, jump permission and failed-edge recovery still need NPC navigation consumers.

### W8 waypoint clip filter

[WaypointGetRadius](../../src/game/jkx/ai/Waypoints.cpp "WaypointGetRadius") now traces solid, monster clip and bot clip on all 16 directions. Q3Map writes BOTCLIP as AAS_SOLID. A nearby actor cannot shrink the stored clearance. Standing and crouched placement retain their distinct mask. Compare waypoint_testDirection in 85f5846 and d71d53e and OpenJK codeJK2/game/g_nav.cpp 1216, code/game/g_nav.cpp 135 and codemp/game/g_nav.c 1261. JK2MP has no such caller. A loaded Outcast graph suppresses raw point creation.

Academy MP d71d53e codemp/game/g_nav.c 1366–1503 registers stub navgoal bodies, and g_ICARUScb.c 947 and 4817 leave tag lookup and SET_NAVGOAL unsupported. The OpenJK import 14cea1563 already contains working code for those branches. Do not attribute this to a later OpenJK fix. The maintained MP path needs server NPC and ICARUS owners before marker arrival and script-driven facing can be qualified. The 44 shipped Academy MP waypoints are ordinary points on Siege maps.

Release compilation checked the mask invariant. Native RBSP and combat policy fixtures passed, covering separate clip conversion, hull size and variant rounding. W9 still needs an in-world radial probe with a bot-only wall, the same empty space as control and a moving actor. Check stored waypoint_radius, including fractional Academy SP distances and the Academy MP 15-unit half-width. No bot trail or player movement policy changed.

Resolver review also corrected five shifted descriptors on world.nav-markers.sp.w8 and one on world.tie-bomb.sp.w8. Prior descriptors and sharing evidence remain in history. The latter maps [MoverTouchPushTriggers](../../src/game/jkx/entity/Push.cpp "jkxPush::MoverTouchPushTriggers") to its actual Academy bomb caller in TieBomb.cpp (b96e1e99a). No bomb behavior changed. The refreshed register has zero symbol file or function-name mismatches.

### W8 Outcast raw waypoints

In Raven 85f5846 code/game/g_main.cpp 1191–1193, g_nav.cpp 1603–1741 and g_navigator.cpp 773, 843 and 1077, a loaded graph suppresses raw points. Otherwise NAV_CalculatePaths resolves the first waypoint matching each of four target names. HardConnect links both directions. OpenJK retains the enqueue-time visited rule. The JKX [raw graph builder](../../src/game/jkx/ai/Waypoints.cpp "CalculatePaths") runs at the first active request after entity population. It uses the retained, validated spawn points and converts origin height to actor feet. The loaded graph path is unchanged. Clearing map state or restoring an SP game invalidates the derived graph.

WaypointRanksTest checks the initial cost order, an already queued destination reached by a cheaper route, a cycle and a disconnected point. The Release build compiled the fixture. Check loaded Kejim and a fixture without a .waypoints file at W9. The marker sizing and orientation outcome is independent of failed-edge handling in npc.nav-graph. JK2MP bot navigation uses separate data. Academy has its own designer links.

### W8 Academy designer traversal

Raven d71d53e code/game/g_navigator.cpp 1655–1863 and 2283–2366 and OpenJK agree on the separate node types and connection order. Academy keeps all matching named destinations. The fifth target upgrades a connection to a jump in both directions. The drop flag applies to waypoints and flag 4 disables automatic links. The [graph builder](../../src/game/jkx/jk3sp/ai/WaypointGraph.inl "BuildWaypointsJK3") preserves entity order. Goal and combat links check visibility, height and range. Ordinary movement still uses Q4 AAS. See [NPC traversal](jkx-npc-source-inventory.md#w8-academy-designer-traversal) for route limitations. Outcast keeps its own first-match graph. Multiplayer marker loading requires separate review.

Release compilation and the combat policy and native RBSP fixtures passed. WaypointPolicyTest covers the 60-unit height, 500-unit range and 250-unit non-waypoint limits, first-candidate counting, nearest-node penalties and entity handle bounds. W9 still needs map traversal with duplicate destinations, a jump-only edge, an ordinary trooper and a jump-capable actor, including restore during a backup and landing.

### W8 Academy arena graph import

Raven d71d53e codemp/game/g_main.c 1034 and server/NPCNav/navigator.cpp 602–625 and OpenJK reject graph data for a different map checksum. [ReadArenaWaypoints](../../src/tools/q3converter/Q3Convert.cpp "ReadArenaWaypoints") looks up maps/mp using the source BSP basename after validating it against the effective retail archive. A matching JNV5 header must also pass the existing node, edge and rank reader. A missing or stale graph emits a WRAW marker for rebuilding. The published sidecar participates in scene ownership and rollback. Bot .wnt trails remain independent.

Two independent archive checks agreed on 17 accepted graphs among 23 paired BSPs. Duel1–10 have zero nodes, all five FFA maps and CTF3 have 44 each, and Desert has 26. CTF1/2/4/5 have newer BSPs with zero raw nodes. Hoth and Korriban each have 18 raw points after rejecting stale graphs. Siege Destroyer has no paired BSP. The native header fixture checks byte order, truncation, count zero, signature and checksum mismatches. W9 must check publication and server use separately. No campaign map was rebuilt.

### W8 waypoint graph ownership

The Outcast SP and Academy MP navigator implementations both resolve the first matching stored name, connect both directions and mark destinations when queued. See Raven 85f5846 code/game/g_navigator.cpp and d71d53e codemp/server/NPCNav/navigator.cpp CNavigator::CalculatePath and both NAV_CalculatePaths callers. OpenJK retains that ordering. The shared [graph builder](../../src/game/jkx/ai/Waypoints.cpp "CalculatePaths") consumes owned copies of name, targets, origin and radius. It calculates distances at the original height and stores feet for Q4 queries. The [Outcast caller](../../src/game/jkx/ai/Waypoints.cpp "CalculatePathsJK2") still discovers accepted saved markers lazily. This extraction adds no MP consumer or gameplay credit. Release compilation includes the unchanged queue-order fixture.

### W8 arena server waypoints

Academy MP now calls [InitArenaWaypoints](../../src/game/jkx/ai/Waypoints.cpp "InitArenaWaypoints") before spawning each instance, including local restarts. A loaded graph suppresses raw markers even with zero nodes. A WRAW sidecar or absent file selects raw collection. The server copies up to four target names before marker removal. Clients remove the marker after spawn without collecting. The [server update](../../src/game/jkx/ai/Waypoints.cpp "CheckArenaPaths") respects g_allowNPC and the strict four-frame deadline. Map shutdown clears all instances. See [NPC graph evidence](jkx-npc-source-inventory.md#w8-arena-server-waypoints).

Release builds of the game, client and dedicated server succeeded. Fresh resolver diagnostics found no errors in the four edited translation units. Native combat-policy and RBSP fixtures passed, including disabled, exact 400 ms and 401 ms scheduling inputs. W9 still needs server spawn, local instance restart, a matching empty graph, a stale graph with links and a real combat-point hull check. The Academy MP navgoal script consumer remains separate from NPC graph initialization. No live match or campaign rebake in this batch.

### W8 compound target music

Follow-up to b4e3953e2 for `world.target-music`. Raven 85f5846 code/cgame/cg_main.cpp:1501 parses two names, but code/client/snd_dma.cpp:4240 passes the first name twice. Outcast SP repeats that intro. Academy d71d53e8 code/client/snd_dma.cpp:4467 and codemp/client/snd_dma.cpp:4520 default the extension to MP3 and use the second track when available. OpenJK adopts the Academy path for Outcast too. Outcast MP has no corresponding target.

The converter now resolves the two tokens independently and emits a native leadin and looping shader for distinct Academy tracks. Dynamic scores retain the original comparison key and select the profile by first token. Both Academy staging paths include scene trigger samples and declarations. All 20 Outcast and four Academy targets found in the archives were single-token. Parser fixtures cover compound names. W9 should exercise a matching-rate, matching-channel pair across save and restore, then check a missing loop and Outcast repetition. OpenAL drops incompatible loop formats (AL_SoundHardware.cpp:2555). Profile availability and MP script control remain partial. No live playback credit.

### W8 local sound sets

Follow-up to 7b2e88652 and c94c517f4 for `world.speaker`. Raven 85f5846 and d71d53e8 SP_target_speaker select soundSet ahead of direct noise in both campaigns and Academy MP. Outcast MP has no local-set branch. S_AddLocalSet and AS_PlayLocalSet use a fresh delay draw each client evaluation and fade from half radius to silence at full radius before spatial mixing. A due frame consumes the volume draw even outside that radius. The campaigns retain the returned timestamp. Academy MP supplies current time every call, so a positive delay cannot produce a subwave. OpenJK e007fd55 changes the clock and b064a5b6 / 521e1b04 bound subwave selection.

JKX previously averaged volume and scheduled a fixed repeat. The native converter now preserves individual slots, including silent missing entries, and exports one target per point. The listener drives native ambient and item channels with a separate random stream. New set speakers save the timestamp and generator seed. Direct speaker saves and the MP loop bit keep their previous layouts. The SP rule now covers both direct and local-set dispatch by source comparison. Both MP releases prioritize loop flags over star-name activator use. An automatic star loop has no registered sample. Mode-specific banks, non-player aliases and Academy MP use-script imports remain partial.

Release RBSP and combat policy fixtures passed, including volume truncation, reversed bounds, eight slots, zero radius, repeat deadlines and Academy MP timing. A staging fixture distinguished trigger and ambient samples and declarations across map and namespace boundaries. W9 still needs regenerated scenes, listener movement, PVS re-entry, save continuity and MP playback checks. No live verification claimed.

### W8 campaign runner dispatch

This supersedes the campaign whitelist in 5717e727b. The Kejim receivers in a34de17f2 still own their specific fuel and scripted bursts, so WriteEffectRunner skips source entities that already have a script runner. The same jkxEffectRunner that handles arena events now receives other campaign points. Old maps still contain rvEffect fuel markers until reconverted.

Raven 85f5846 and d71d53e8 code/game/g_fx.cpp resolve the first target once at 400 ms and emit 200 ms later. Both campaigns accept scalar angle zero and default to up even with vector angles present. A missing target leaves that orientation intact, while a coincident resolved point aims down. EV_PLAY_EFFECT combines the projected side vector with a forward cross side axis. Schedule the next pulse before radius damage and target2. Both releases deliberately dispatch target2 again on one-shot use. The original jitter draw can reach the upper endpoint. OpenJK substitutes Q_flrand. Outcast MP still uses fxTarget and earlier use. Academy MP retains client clocks and its existing snapshot fields. The MP side-vector convention needs a separate local-axis conversion check because its basis is reflected.

The campaign sound sets start their middle loop at link time. Start and end cues play on separate use edges. SP CSetGroup::AddSet (snd_ambient.cpp in both pins) replaces the lookup for a repeated name. The second reactor_beam definition supplies the Cairn samples. The runner import opts into that rule independently of the door parser. The archive review found 101 Outcast and 242 Academy campaign sound-set references. Native scene exports now include supported fire, steam, dust, explosion and mist graphs. Yavin reuses the existing fire wall and waterfall declarations. Missing graphs retain gameplay dispatch with a converter warning. Nested beam_lights and exact EFX envelopes remain open under presentation.

Release builds, four-way RBSP map output, scheduling policy, duplicate sound lookup and staged media selection fixtures passed. W9 must check fresh Kejim and Yavin conversions for missing graphs, verify aiming and audio on link, toggle, double dispatch and mid-loop restore and recheck Academy FFA2 torch visibility. This is source and deterministic evidence only.

### W8 Academy distance cull

Raven d71d53e8 reads the same world key through different numeric paths. The original SP_worldspawn truncates distancecull to an integer, scales by 0.7 and truncates again. NPC_ParseParms applies a nonzero cap to the initial default of 1,024 units and to each valid authored override. SET_VISRANGE subsequently replaces it. The MP server reads a float with a 6,000-unit default. SV_AddEntitiesVisibleFromPoint excludes an ordinary entity when its center distance minus the entire bounds diagonal reaches the threshold, except at the disabled value of -1. OpenJK keeps these rules and removes the separate random-map branch. Neither Outcast worldspawn sets this Academy policy.

WriteDistanceCull preserves the raw token at the Academy world only. Actor dispatch and snapshot dispatch stay independent. The [NPC sight decision](jkx-npc-source-inventory.md#w8-academy-initial-sight) and [snapshot filter](jkx-network-source-inventory.md#w8-academy-snapshot-distance) have separate checks. Native RBSP, Raven text and combat policy fixtures passed, including a fractional map value in all four conversions. The world default review remains partial for authored music and global ambience. The archive audit found music in 42 arena and 10 campaign worlds and applicable global sound sets in 50 campaigns and nine Academy arenas. The five Outcast arena sound sets lack a retail world consumer.

### W8 world music

Both Raven releases (85f5846 and d71d53e8) pass the worldspawn music value through CS_MUSIC to CG_StartMusic. The four client paths accept a starting track with an optional loop. Original Outcast SP reused the first track in S_StartBackgroundTrack. JKX follows the later OpenJK correction for a supplied second file. All 52 authored starting tracks in the archive audit resolve as single files, including extensionless MP3 references. The split was one Outcast campaign, nine Academy campaigns, 19 Outcast arenas and 23 Academy arenas.

The native converter appends the world track after existing entity cues to preserve generated sample names. WriteLevelMusic keeps the authored identifier for repeated-use checks and binds snd_level_music separately to avoid automatic playback. StartMapScore preserves the dynamic map fallback on both Yavin maps and Kejim Post. A supplied dynamic profile takes precedence over its explore loop. The SP score controller or the native world emitter owns playback through restore.

Both arena titles select a global game sound channel independent of duel instance visibility. Academy target_play_music replaces that selection through the existing reliable event and late-join state. A listen host resumes the selected shader when another arena restarts and Q4 stops the entire game sound world. Dedicated servers retain the selection without local playback.

Release client, dedicated, module and both native fixture builds passed. RBSP output checks covered all four variants, with compile-time checks for world and target bindings, dynamic profiles and duplicate MP startup. W9 still needs fresh conversions and playback checks for literal music, dynamic transitions, restore, late join and tournament restart. The world defaults outcome remains partial pending separate review of global ambient sets and other level keys.

### W8 global ambient sets

In Raven 85f5846 and d71d53e8 the two campaigns select CS_AMBIENT_SET at worldspawn. Academy MP uses CS_GLOBAL_AMBIENT_SET. Outcast MP has no corresponding consumer. In both campaigns and Academy MP, multi_trigger_run switches after the use script and before the next target. OpenJK retains that ordering. AS_ParseFile registers general, local and brush banks in one table. Later definitions replace earlier entries with the same name. AS_PlayAmbientSet draws the wait each update, then volume and wave when due. Current and previous sets have separate clocks. The incoming volume truncates before subtraction from 255 for the outgoing channel.

The retail BSP audit found 24 Outcast SP, 26 Academy SP and nine Academy MP initial sets. Outcast SP has 646 multiple and one single-use switches. Academy SP has 634 multiple and 19 single-use switches. Of these, 644 and 650 respectively carry no other target or script action. The MP arenas have no authored switches. Outcast padinterior has no matching retail definition. ExportAmbientSounds warns on missing sets. Global playback ignores local distance attenuation and keeps silent wave slots in the random selection.

The native converter now admits ambient-only triggers and binds each requested bank once on worldspawn. The world keeps selection, fade origin, channel slot and both clocks in existing saved spawn arguments. RenderPlayerView updates the listener once per simulation timestamp with a presentation-only random stream. The world emitter uses distinct loop and one-shot channels alongside the score. JK3MP forwards the current selection on the existing reliable entity event path for both broadcast and join. JK2MP neither emits these bindings nor processes the event.

Native RBSP fixtures check variant ownership of the default and loop keys and a switch binding. Policy fixtures check the crossfade envelope and subwave draw order. W9 must check both campaign conversions, a mid-fade load, rapid return switches, simultaneous music and ambient playback, and an Academy arena fixture with a late join and target removal. Review real assets for the undefined Outcast set before attributing silence to playback. No live result is claimed here.

### W8 world startup and loading titles

Both campaign pins (85f5846 and d71d53e8) and OpenJK read spawnscript on SP_worldspawn and hand it to a new one-shot entity in G_SpawnEntitiesFromString. LinkWorldSpawnScript processes entity zero after ordinary campaign runners. LinkCampaignRunner opens the correct title dialect and follows nested programs. The generated owner has no spatial origin and cannot seed the flood. jkxScriptRunner queues a native 100 ms event, ignores manual use and retains ownership even if a run-on-activator flag is present. Existing event saves retain its deadline and count.

The original Outcast archive supplied four world programs. The native --translate jk2 inspection accepted doom_comm/tram_start (8 instructions), doom_detention/use_baydoor1 (1) and doom_shields/prep_pipe (3). artus_detention/get_warden3 stops at byte 8 on SET_ENEMY_TEAM. The compiler reports this failure rather than dropping the program. Q3_Interface requires a client for that setter, a separate target lookup for SET_ENEMY, and an NPC for SET_LOCKED_ENEMY. The non-actor runner and parameterized wait need a dedicated translator and receiver check. No authored Academy SP world script was found. The two Academy MP world programs in Desert and Hoth only target the 16 swoops and one walker. Check their delayed activation with vehicle replication once the MP NPC_Vehicle owner exists. They cannot use an SP campaign thread.

CG_DrawInformation reads the BSP message independently of the arena menu longname. Of 102 stock worlds, 13 Outcast and 23 Academy arenas have messages and neither campaign supplies one. Seven differ from the browser labels, including ffa_raven and ffa2. ReadMultiplayerArena and PublishMultiplayerArena preserve the optional loading_name alongside name. LoadLoadingGui prefers it for the localized loading_levelname state and falls back to the existing name or map path. Q4 retains server information, level clock and si_motd. The separate remote server message is independent of the map title.

Map defaults still have dependencies. Custom campaign @message lookup needs the title-specific language package. Both arena titles import authored gravity, but UpdateGravity clamps zero in MP. Check the owner and replay against the 8-unit push-off trace before enabling zero-gravity arena play. No stock arena requests it. Campaign restore already reapplies the saved gravity in idWorldspawn::Restore. Retail MP warmup belongs to the match lifecycle. The Academy release disables a branch OpenJK restores outside Duel, Power Duel and Siege. No gameplay consumer was established for region or the arena dust and breath keys.

Release builds and fresh diagnostics passed. RBSP and Raven text fixtures check both qualified and unqualified runner names, nonspatial placement, browser and loading title separation and absent title fallback. The combat policy fixture passed. At W9 run jkx_task_restore.py for both titles, checking the one-shot deadline, owner and replay, and inspect loading names after fresh arena conversion. These checks do not claim live execution.

### W8 world runner parameter waits

The Artus gap above is now resolved at translation. Native --translate jk2 accepted all four retail world programs, including all four instructions of artus_detention/get_warden3. The RBSP fixture also rejects an unknown team at byte 8. This measures conversion only.

Raven 85f5846 and d71d53e8 and both OpenJK SP paths agree on Q3_SetEnemyTeam, Q3_GetFloat, CTaskManager::GetFloat, Wait and the caller that requeues an incomplete wait. A synthetic owner has no client or NPC. Team and lock setters complete without changing it. The Artus world runner has no parameter table, so its GET fails and WAIT stays pending. It never assigns the warden during ordinary startup. An allocated table with an empty slot instead reads zero and waits past the strict deadline. JKX keeps the multi-frame event and its original timestamp, allowing a later parameter write to release it. For a released runner Q3_SetEnemy selects the first targetname in entity order without a health check. JKX stores the spawn ID without starting combat.

Both MP variants retain separate match ownership. The SP owner changes leave other actor setters and the existing valid numeric wait path intact. Release compilation, fresh diagnostics, RBSP and combat policy fixtures passed. At W9 run jkx_task_restore.py on both SP titles. The added test saves while the slot is missing, then sets a different slot after restore and checks for one continuation, a target reference and no team mutation. No live Artus qualification is claimed.

### W8 Academy speaker voice banks

In d71d53e8 CG_CustomSound and CG_LoadClientInfo match 15 numbered Duel calls for Duel and Power Duel, and all 29 bg_customSiegeSoundNames from GT_TEAM onward. The release strips at the first dot. OpenJK strips the last extension. Outcast 85f5846 compares the full basic name including .wav. Both SP paths retain their existing literal samples.

The converter keeps the existing Duel shaders and publishes a separate team bank per character. It tries the configured character directory, the alternate sound path and the gender-specific fallback. The installed base archives provide all 29 team samples for each generic voice. Noise checks the actual match mode and derives the current player directory from snd_death so swapping models cannot leave optional keys from the previous voice active. Existing MP content needs a roster refresh for the new team declarations.

Release builds, fresh diagnostics and native RBSP and combat policy fixtures passed for token matching, boundaries and mode eligibility. At W9 verify 43 bot and 14 extra player voices through stage_jk2_bots.py, then activate test speakers before and after a character swap in team, Duel and FFA sessions. No shipped arena uses a star speaker. Non-player receivers require separate review.

### W8 speaker visibility and repeats

Both retail MP versions set SVF_BROADCAST for flag 4. In Outcast 85f5846, Use_Target_Speaker prioritizes loop, activator, global and local sound. EV_GENERAL_SOUND uses the emitter number to look up a custom sound. CG_CustomSound substitutes client zero for a non-client while the original entity remains the emitter. CG_Speaker and loop playback only use precached samples, so automatic star aliases remain silent. The five shipped Outcast arena speakers are switched loops. Scripted checks still need a custom speaker and a closed portal.

Academy d71d53e8 and OpenJK return early for soundSet and use EF_PERMANENT. CG_BuildSolidList admits a permanent entity through 5500 units inclusive. JKX keeps static sets on the client through the existing instance-local map visibility bit without sending mutable loop data. PresentLocalSet checks the player origin for the outer cutoff and the active view for the local fade. Ordinary looping speakers still use snapshot state. The 64 Academy sets no longer depend on their room being visible. Listen hosts draw repeat deadlines locally so CTF4 flybys cannot advance gameplay RNG. Campaign timing remains unchanged.

Release module compilation, fresh diagnostics and native policy fixtures passed for global flags, distance endpoints and voice-slot bounds. At W9 verify two-client portal crossings, restore a switched loop on re-entry, compare CTF4 repeat deadlines and check tournament isolation. JK3MP custom NPC voices and use-script dispatch still require MP character sound registration and a multiplayer script receiver. No live verification claimed.

### W8 boss score priority

Raven 85f5846 and d71d53e8 snd_music.cpp and OpenJK Music_StateCanBeInterrupted let a boss loop interrupt ordinary dynamic music. Only death or silence can interrupt that boss within the same profile. A missing optional cue leaves an active track running. The SP controller keeps the existing ICARUS DM_BOSS request, honors explicit cinematic overrides and accepts the appended boss ordinal on restore. Previous saved values and the wire layout are unchanged.

The module and native policy fixture compiled and passed with fresh diagnostics. Assertions cover the existing last save ordinal, boss entry, missing samples, interruption and death priority. W9 must check an audible loop, transition into silence or death and mid-loop restore with a converted profile. Neither arena variant uses the campaign controller.

### W8 campaign score profiles

Both original snd_music.cpp readers and OpenJK follow levelmusic uses before selecting tracks. A useboss reference selects the other folder's boss alone. The shared native reader rejects the tenth redirection, broken references and placeholder tracks. Scene conversion emits the explore and action loops, entry and exit markers, death cue and available boss track. Aliases retain their requested identity while reusing audio within a scene. Kejim and Yavin retain their separate score bundles.

The retail metadata fixture read 26 Outcast and 24 Academy profiles, including 11 and 9 aliases and 5 and 4 boss selections respectively. It checked the marker references and rejected Outcast's placeholder yavin_temple. Release compilation and native RBSP fixtures passed. This checks metadata separately from audio export. W9 still needs scene publication, playback, target replacement, priority and mid-loop restore checks. MP retains its existing playback path and has no SP boss controller.

### W8 arena score track validation

Raven Academy MP d71d53e8 and OpenJK codemp Music_DynamicDataAvailable require Explore and Action. S_StartBackgroundTrack_Actual asks MP3_IsValid for stereo playback. The converter checks both MP3 headers against the 44.1 kHz stereo requirement before emitting the initial Explore loop. No MP caller supplies an implicit map label or requests combat transitions. Outcast MP retains its file-only path. The earlier archive survey found literal tracks on all 42 shipped arenas and no music targets.

The native format fixture covers the accepted frame, a missing frame, another layer, mono and 48 kHz. W9 needs a custom Academy profile with one absent track and another with both present. The MP mission owner still needs to run BSET_USE before writing CS_MUSIC, including repeated values. Check the callback count independently of changes heard by late joiners.

### W8 campaign NPC grants

Raven 85f5846 and d71d53e8 Use_Target_Give run Touch_Item on linked items before unlinking them, including failed attempts. Both SP clients apply movement locks, class exclusions and the grip and knockdown rules. Outcast uses bits 2 and 4 for player-team and opposing NPCs respectively. Academy rejects nonzero clients with bit 2 despite its NOPLAYER name. Bit 4 permits ordinary NPCs, with a separate team check. Eligible Academy drops must match the current goal. The converter keeps the team string independent of native Q4 team linkage.

The shared actor checks feed player pickup or [PickupTargetItem](../../src/game/jkx/ai/NPC.cpp "jkxNPC::PickupTargetItem"). NPCs accept health up to their maximum and equip supported weapons when unarmed. Accepted grants use the item's feedback target. The dropped-weapon and named paths share attachment execution. Multiplayer retains player pickup and its existing hidden-item rule.

Release builds, native command policy assertions and the synthetic RBSP team and spawnflag fixture passed. The archive scan found no target_give in 102 BSPs. W9 needs a synthetic NPC activation, an ineligible recipient and an ordered repeat activation. A1 and A7 must provide NPC inventory and consumption for reserves, ammo, shields and holdables. Verify no replacement of the active gun when a second is granted. Saber pickup still needs equipment validation with the saber owner. These branches keep both SP outcomes partial.

### W8 arena use authority

Academy MP calls BSET_USE before the receiver action in Raven d71d53e8 codemp/game/g_target.c, g_trigger.c (func_timer) and g_mover.c (static, usable and wall). Compare g_ICARUScb.c 4462 and 3626 with OpenJK 260c59c2 5589 and 4334. Both retain separate interaction permission and visual state, as do the SP adapters in JK2 Q3_Interface.cpp 5958/4618 and JK3 6053/4714. JK2MP shares the interaction trace only.

JKX extends the callback path from 931dac4b5 and b01bfa7a2 to marked Academy arenas on the server. An interrupted receiver resumes after its nested task, following the sequencer return path. A one-shot relay keeps its receiver across waits. The visibility setter bypasses the physical toggle. A revealed, physically disabled brush needs an instance-scoped reliable clip override, including initial state on join. Existing snapshot fields stay intact.

The Release build and combat-policy fixture cover authority and brush eligibility. W9 must check callback reentry, removal during a wait, direct use of hidden solids, late join, reveal and re-enable ordering on two clients and unchanged JK2MP behavior. Native callback publication follows separately.

### W8 arena script conversion

The native Academy arena importer binds use scripts on ordinary delay, print, speaker, music, teleport, relay, kill, counter, random and timer receivers plus static, wall and usable brushes. The generic linker generates receiver names and the map script. Only linked receivers opt worldspawn into server script compilation. This preserves the callback order ahead of localized print delivery, telefrag damage and track selection. Music still has no MP action-level caller.

ArenaUseScript checks the complete Academy program before translation. The supported operations are literal boolean SET_PLAYER_USABLE and SET_FUNC_USABLE_VISIBLE, numeric or random WAIT and named USE. The converter rejects other instructions with the script, opcode and byte offset. The native BSP fixtures exercise marker inclusion and exclusion, ordered setters, wait and activation, plus rejection of REMOVE.

The 23-map archive review found two usescript references, both on Hoth target_scriptrunner entities. Neither supplies a live fixture for these receivers. Standalone runner delay, count and activator ownership, REMOVE and SET_TARGET, world spawn scripts, doors, dedicated Siege receivers and NPC scripts need separate owners and checks. W9 needs a controlled receiver chain on a server with two clients.

### W8 arena activation and switches

Raven d71d53e8 codemp/game/g_target.c 899/906 and OpenJK 260c59c2 930/937 start BSET_USE on the state setter before G_SetActiveState visits the named group. The callback acts on its owner. Group changes stay instance-local and never fire receivers. JKX extends 44b9077c2 through the existing Academy MP state setter in every arena mode. A nested use cannot reenter the setter while it starts the callback. A wait suspends script work while the group change proceeds. The native converter preserves set_active in both directions. It accepts boolean SET_INACTIVE through the shared SP event. The locked and unlocked strings in g_ICARUScb.c require a door owner and remain excluded from this receiver subset. JK2MP has no equivalent setter.

Raven g_misc.c 134/142 and OpenJK 154/162 put the use behavior before the named light style change. The converter now links that callback to the replicated light switch. Anonymous lights and campaign misc_dlight retain their paths. The 351e061a7 callback also reaches UseGo before UseWall (g_mover.c 3203/3244) and speaker playback (g_target.c 244). JK2SP shares the solid wall toggle, JK3SP additionally tracks brush contents and count. NPC-only speaker aliases still need an MP actor voice bank and a non-player sample fixture.

The Release client, dedicated server and module built. Native BSP and combat-policy fixtures passed. The BSP cases check callback placement on a single group setter, named light selection across four variants, boolean case folding, malformed values and rejection of non-door locks. W9 still needs an arena chain with two clients to observe reentry, a delayed callback, group state, wall collision, audio and late-join light style.

### W8 arena teleport media

The installed 45 Outcast and 57 Academy BSPs contain no trigger_teleport or target_teleporter entities. CTF1 198–202 are hurt triggers. Both MP games also request the arrival effect from g_client.c, so the exporter binds media on arena worldspawn regardless of transfer brush count. Campaigns retain their separate behavior.

Both archive sets have byte-identical mp/spawn, env/beam_lights and env/beam_bolts graphs, whiteLine2 image and telein/teleout samples. [ExportTeleportEffects](../../src/tools/q3converter/Q3Teleport.inl "ExportTeleportEffects") verifies the three original graph hashes before publishing native effects. Unknown graphs produce diagnostics. The two 200 ms lines share an envelope and take independent traced endpoints. The emitter has a 40 ms light and two optional bolt declarations. Native BSE fixes jitter per declaration, so the two intensity ranges use their respective midpoints. Bolt silhouettes can differ from Raven.

The native BSP fixture checks all eight bindings appear once on each arena world and never in either campaign. This verifies publication of supplied cues. W9 must check converted declarations, positional playback on spawn and a controlled transfer with both clients. Existing converted maps need refreshed media and world keys.

### W8 arena teleport events

Raven 85f5846 CODE-mp/game/g_misc.c 71–74 and d71d53e codemp/game/g_misc.c 188–191 queue separate departure and arrival events before relocation. The destination event uses the raw point before the one-unit lift. G_TempEntity snaps event positions. Spectators skip both. The two campaign TeleportPlayer implementations have no such event. OpenJK codemp/cgame/cg_event.c 2699/2726 preserves the Academy event order. Both MP clients play positional sound even when the 4096-unit downward hull trace misses. On a hit each line traces upward independently, including the shell that starts 20 units below the core.

JKX replaces the actor-following sound path from c73d162fb with [SendPulse](../../src/game/jkx/entity/Teleporter.cpp "jkxTeleporter::SendPulse"). A 24-byte unreliable world event uses the player's arena and each endpoint's PVS. The listen server handles its own local view. The receiver rejects stale instances. Native snapshot and save layouts stay intact. The same presentation covers active player spawn and disconnect, plus Academy team departure. See g_client.c 776/1512/1943 and 1134/2562/3867 respectively and Academy g_cmds.c 932. The one-frame duplicate guard applies only to spawning.

[Think](../../src/game/jkx/mp/TeleportEmitter.cpp "jkxTeleportEmitter::Think") uses Q4 client simulation time and collision. The rising emitter terminates on impact, removal, arena change or expiry. Raven client/FxPrimitives.cpp 454/1371 (Outcast) and 237/1390 (Academy) differ in the extra velocity term for physical motion. Both retain it in 12 ms trail samples. A local generator keeps nested child draws out of gameplay RNG. BSE uses fixed jitter for each electricity declaration.

Release compilation and policy fixtures cover authority, spectator rejection, negative coordinates, both motion decisions, trail thresholds and child probability boundaries. W9 must check JKX_TELEPORT traces with refreshed FFA Raven and FFA2 media, respawn, reconnect, spectator and team changes plus a controlled brush and point transfer on a listen and dedicated server. Check stationary audio, a missed floor, a low ceiling, remote visibility, instance changes and absence of duplicate feedback. No live result yet.

### W8 maglock import

Raven JK2SP 85f5846 and JK3SP d71d53e register misc_maglock and dispatch WP_Explode from maglock_die. Academy MP registers the same model and effect but disables the explosion call. Outcast MP has no spawn entry. OpenJK retains that split. This supersedes the W3 expectation of a blast in both Academy modes. The previous Outcast implementation score also missed the absent effect and second activation.

The 45 installed Outcast BSPs include eight locks on six maps. Bespin Streets and NS Hideout have two each. Bespin Undercity, NS Starpad, NS Streets and Yavin Trial have one each. The 57 installed Academy BSPs contain none. Only Outcast ships door_lock.md3 and the maglock explosion graph. A custom Academy placement needs those dependencies in its own input archive.

[BindMaglock](../../src/tools/q3converter/Q3Convert.cpp "BindMaglock") preserves SP splash parameters. The Boom sample belongs to the verified graph. [ExportMaglockMedia](../../src/tools/q3converter/Q3Maglock.inl "ExportMaglockMedia") shares one native declaration across locks and binds each source index. BSE splits material choices across stages, approximates spin, groups smoke delays and uses a fixed bounce coefficient. The MP writer suppresses all blast fields. The Release build and native BSP fixture passed for both campaign variants, Academy MP, a silent lock and a missing model. No live visual comparison yet.

### W8 maglock release and contact

Outcast 85f5846 CODE/game/g_misc.cpp:1687 and Academy d71d53e code/game/g_misc.cpp:2030 call G_UseTargets with the attacker. WP_Explode in g_weapon.cpp:309 and :390 then uses the linked receiver for attribution and a second activation. Only Outcast excludes that attacker from splash. OpenJK 260c59c2 retains the double activation. [Killed](../../src/game/jkx/entity/Maglock.cpp "jkxMaglock::Killed") guards against callbacks removing the lock. [Explode](../../src/game/jkx/entity/Maglock.cpp "jkxMaglock::Explode") uses native effects and radius damage, then schedules removal after 50 ms.

Academy codemp/game/g_misc.c:2398 and OpenJK:2776 omit WP_Explode. Each lethal saber hit releases the receiver and fires the target once. The server keeps the lock damageable. Clients receive the linked and intact bits and the native transform. Outcast MP has no maglock spawn path. See [Academy blade contacts](jkx-saber-source-inventory.md#w8-academy-arena-maglock-contact).

Release compilation and existing combat policy, saber sweep and BSP fixtures passed. W9 still needs the two-lock Pit check in tools/tests/saber_contact_runtime.py with remaining counts 10, 8, 6, 8, 6 across save and reload. Check the Academy SP splash attacker with supplied assets and compare server and client hit acceptance on a depleted Academy MP lock. Neither stock Academy campaign nor arena content supplies a lock for these tests.

### W8 breakable callback state

Q3_SetBehaviorSet in Outcast 85f5846 and Academy d71d53e replaces the next behavior on the receiving entity. The original and OpenJK g_breakable.cpp pain handlers call the pain target before the behavior. Model death runs the death behavior only when the damaged model survives. Outcast MP has no corresponding prop. OpenJK d86457e3 introduced the Academy MP hull without campaign callbacks.

[SetModelUseScript](../../src/game/jkx/sp/entity/BreakableModel.cpp "SetModelUseScript") handles clears for both campaign titles on ordinary models, thrown models and brushes. The two existing Outcast selectors require a resolved program. [BreakablePainBehavior](../../src/game/jkx/common/entity/BreakableCallbacks.cpp "BreakablePainBehavior") honors an explicitly cleared pain binding. Entity spawn arguments already persist across saves. The separate converter step must still supply authored callbacks.

Release compilation passed. At W9 run tools/tests/saber_contact_runtime.py with --prop-callbacks. The isolated Pit probe uses both actor titles and checks pain, use, then wreck death without repeated use or pain after reload.

### W8 authored breakable programs

Outcast 85f5846 and Academy d71d53e g_breakable.cpp bind the model as the behavior owner. OpenJK retains the use, pain and conditional death sequence. The W4 importer in b244f6f99 warned on these scripts. [LinkBreakableCallbacks](../../src/tools/q3converter/Q3Breakables.inl "LinkBreakableCallbacks") now links each supported program and [WriteBreakableCallbacks](../../src/tools/q3converter/Q3Map.cpp "WriteBreakableCallbacks") writes the owner keys and parameter slots. Unit-scale Academy switches retain MD3 frames. Script refresh follows the scene order through station and prop bindings. Neither arena variant acquires SP callbacks.

A read-only scan of 45 Outcast and 57 Academy BSPs found no Outcast model scripts and 35 Academy model uses. Neither game assigned pain or death scripts to these models. The [linked program probe](jkx-mission-source-inventory.md#w8-receiver-owned-switches) translated the roots for 34 placements with fixture sounds. Native BSP checks exercise the three callback keys, frame count, first and last parameter slots and MP exclusion. These checks do not establish playback or mission completion. Verify a live one-shot, reversible switch and surviving wreck in W9.

The remaining t3_stamp crane chain needs the presentation owner for SET_DISABLE_SHADER_ANIM in end_crane_3 at 3170. Academy Q3_Interface.cpp toggles EF_DISABLE_SHADER_ANIM and cg_ents.cpp sets shaderTime each frame. Check stopped conveyor animation, restart and restore before accepting the chain. Outcast yavin_final has 14 separate brush uses. Nine fallingbrick and se_col_bot family placements require SET_Z_OFFSET. Five throwme placements require scripted invincibility, MOVE and ROTATE. The current idMover events have no equivalent on jkxBreakableBrush. [BrushCallbackSupported](../../src/tools/q3converter/Q3Breakables.inl "BrushCallbackSupported") diagnoses unsupported brush instructions before publishing a handler. Recheck tag motion, interruption and save restoration on that owner.

### W8 model playback controls

Raven 85f5846 and d71d53e `Q3_Interface.cpp` separate manual shader frames, shader suppression and model looping. OpenJK 260c59c2 retains the same distinction. Outcast consumes suppression in `CG_Mover`, Academy also in `CG_General`. Raven supplies the current clock as the shader start time while disabled, making elapsed time zero. Q4 evaluates converted stage time directly. The native writer gates that time with a saved entity parameter on BSP and static model materials. Clearing the switch rejoins the global clock. Actors and beams retain their own parameter meanings. Existing generated materials need regeneration before visual qualification.

Academy planted bomb disarm freezes shader time independently of its animated model. Both campaigns keep the final MD3 frame for one simulation interval before a loop restarts. Changing the loop flag alone leaves a stopped animation stopped. These controls belong to campaign scripts. Neither MP import path accepts them.

The Release build and native material, RBSP and model frame checks passed. The conveyor fixture checks both UV expressions. Campaign fixtures check toggle order and arena rejection. The asset scan found one Outcast loop command in `artus_mine/drill`, 43 Outcast and 10 Academy manual shader settings and 13 Academy suppression settings. These are command occurrences, not live coverage.

The linked Academy model probe still covers 34 of 35 authored prop uses. The T3 Stamp crane chain now reaches unjoined DO at byte 3233 in `end_crane_3.ibi`. The translator needs scoped execution of unjoined movement and belt tasks. The Academy scene importer also needs the location receiver and mutant Rancor spawn before the success and miss paths can be exercised. Keep the final signal wait pending on a miss. Live replay and save restoration remain queued for W9.

### W8 immediate model tasks

Academy `CSequencer::CheckDo` issues a task without a caller wait. The native translator can execute a task consisting only of non-yielding prop writes, literal uses and tagged placement directly on the receiver. In `t3_stamp/end_crane_3` this keeps belt sound and shader changes together before the caller activates the push trigger. The existing joined MOVE path still owns timed motion. Solidification retries cannot take the immediate path. Outcast and arena dispatch are unchanged.

All eight linked script probes passed, covering 35 of 35 retail Academy prop uses at translation time. The crane root links 465 instructions. A synthetic task checks receiver order, Outcast isolation and rejection of blocking solidity. Actual hit and miss branches require location brushes and the authored mutant Rancor. The missing creature needs its own rig, cinematic clips, flags and autonomous behavior after BS_DEFAULT. A humanoid stand-in would not validate its contact bounds.

### W8 campaign location volumes

Raven 85f5846 and d71d53e `g_trigger.cpp` register non-solid location brushes and return the first marker touching the actor bounds. OpenJK retains that scan. The shared campaign reader imports named inline brush models, preserving marker aliases. The map writer keeps existing simple boxes and writes each member of a union separately. `LocationContact` follows `CM_TestBoxInBrush` for the extra sides, retaining equality on a face and rejecting a whole brush when the nearest actor corner lies outside it. There is no MP marker registration.

Archive inspection counted 25 markers across nine maps, including eleven complex locations. T3 Stamp's `here` location is a box. Its other markers include a four-brush union. Outcast Yavin Final also uses extra planes. The Release build and native RBSP fixtures passed for translated boxes and multi-brush output. This is source and export evidence. Live contact with the crane victim depends on the mutant Rancor rig, bounds and actor implementation.

### W8 location comparisons

Raven 85f5846 and d71d53e `Q3_Interface.cpp` return failure for an absent location. Their sequencers stop before the comparison on GET failure. OpenJK 260c59c2 retains this behavior and compares strings with `Q_stricmp`. The Q4 interpreter uses case-sensitive string equality. JKX now supplies a native match event with three possible results. Equality tests for 1, inequality for 0, and a failed lookup returns −1 so both tests fail. Existing generated scripts retain their prior getter until converted again.

The effective retail archive scan found 15 Outcast and 13 Academy SET_LOCATION occurrences, all literal equality comparisons. The native fixtures cover missing and empty results, mixed case, mismatch, literal equality, inequality in both titles and rejection of ordering. The eight Academy model probes still link. This covers the registered read decision. Dynamic expressions and the separate location wait operation remain outside this result. No MP event consumer was added.

### W8 arena door contacts

Raven 85f5846 and d71d53e `G_TouchTriggers` admit door and teleporter volumes for spectators. The JKX spectator pass added in c73d162fb only included the teleporter after checking native triggers. The door handling in 2616baa68 could run on solid collision. Both MP variants now check the linked master volume and compare its clip ID before crossing. Opening and open doors are excluded. The pinned versions place a spectator ten units beyond the opposite edge and center the other axes. Academy additionally checks the full exit hull and world area. Later OpenJK offsets and view behavior differ.

Academy `Touch_DoorTrigger` checks vehicles and mounted players before team permission. The native vehicle class and driver controller supply those inputs. The parent door's `vehopen` key permits the contact check to proceed. It does not grant a team bypass. None of the other variants uses that restriction. The archive scan found two such Hoth doors and 43 team-restricted doors across Hoth and Desert. MP vehicle spawning remains an external prerequisite for live mounted contact.

Academy MP door passability requires the missing MP NPC navigator. Its named door query accepts active primary or secondary `trigger_multiple` even with PLAYERONLY and excludes `trigger_once`. The player bot trace policy tests proximity instead. Check NPC blocked edges on inactive, remote and shootable doors when that navigator is present. The MP escape target separately requires the match owner's GT_SINGLE_PLAYER path. Both Raven and OpenJK free it in all supported arena modes. Verify a timeout and no survivors before testing 100 survivor points and an additional 500 activator points in that mode. Neither missing producer earns credit.

Release compilation passed. The focused checks cover solid versus trigger IDs, opening state, team permission, vehicle contact, emitted keys and arena escape omission. W9 must check spectator traversal, repeat contacts and blocked exits on an automatic door. Staged CTF1 only has named movers.

### W8 secondary door receivers

The Outcast and Academy campaign approach tests trace the move master, then scan primary targets before secondary targets. Academy alone accepts a primary `trigger_once` for this path. Both campaigns and Academy MP maglocks can bind an inactive trigger. The receiver search in a4146a08c and 050c60eb0 expected `source_target2`. The brush converter stores the exit callback as `exit_target` in 82db757bb. Door lookup and NPC approach now read that key for brush triggers when the explicit secondary field is absent. Existing explicit values, including an empty field, retain priority. Maglocks still fall back to the embedded master trigger. The native Q4 trigger and activation chain continue to own linkage and bounds.

Both Raven releases and OpenJK expand the shortest axis of the combined door bounds by 120 units on either side in all four variants. Native conversion now writes this value independently of an input Q4 `triggersize` key. No shipped door in the inspected archives sets that key. The only surveyed secondary match is Artus Detention's `tube_doors`. Its primary target has the same name, so it cannot isolate the secondary path. Use a distinct exit-only receiver in W9.

The Release build, native RBSP and combat policy fixtures passed. Checks cover explicit key precedence, non-brush exclusion, contact class and target order, exported exit callbacks and fixed trigger padding. No live map claim is made.

### W8 Siege ammo stations

Academy d71d53e and OpenJK codemp/game/g_misc.c distinguish the generic floor refill from ammo_power_converter_use. The floor stops rockets at ten. The wall grants its ordinary 10% packet even at ten. GiveStationAmmoJK3MP now retains that distinction in StationAmmoJK3MP. CheckAmmoFloorJK3MP pairs the two cases. Live Siege qualification remains pending.

CFL_EXTRA_AMMO still needs class admission at spawn and lossless reserve replay. Check the Korriban demolitionists above 511 rounds before crediting double reserves. The existing blaster field reserves 511 for infinite ammo.

### W8 single use campaign grants

Raven Touch_Item in 85f5846 code/game/g_items.cpp and d71d53e code/game/g_items.cpp fires pickup targets and frees a successful item. JKX 01f09c758 could clear pickedUp and grant it again. UseTargetGive now retires the name and schedules native removal only on success. A rejected hidden grant can be retried. MP still rejects hidden and placeholder items. NPC reserves, shields, holdables and saber equip need inventory support.

The policy assertions distinguish hidden from consumed items. The pending Pit fixture in jkx_world_targets.py primes thermal ammo at eight, consumes two grants, clears ammo and retries only the third. Check both title overrides before and after the removal event.

### W8 Siege class dependencies

Academy MP d71d53e and OpenJK codemp/game/bg_saga.c load teams and classes separately. ReadSiegeProfiles now resolves the authored UseTeam name to a team and its numbered classes to ClassInfo names. Both sides must resolve before publication. This extends the theme-only import at d581d182e. See [Siege profile evidence](jkx-modes-source-inventory.md#w8-siege-profiles).

The map declaration now carries the class inputs for stations and E-Web eligibility. Server admission, class grants at spawn and respawn, and double-ammo replay still need gameplay consumers. Check rejection of another team's class, ordinary spectator exclusion, Hoth and Desert E-Web possession and Korriban reserve reconciliation. No inventory or deployment credit is inferred from conversion.

### W8 Siege weapon identity

Academy d71d53e and OpenJK BG_SiegeParseClassFile require a weapons field. Native conversion now preserves the retail weapon bit order, recognizes the Bryar alias and grants melee without a saber. Unknown names such as the stock WP_CONCUSSION_RIFLE do not alias WP_CONCUSSION. The original 57 classes are in sorted archive order with bountyhunter.scl first. Class index zero is meaningful to the shield converter even when the team slot is nonzero. The converter uses the effective source list, so custom archive ordering still requires comparison.

The native Raven text fixture checks class indices separately from team order, saber-only masks, unknown tokens, pistol aliases and missing weapon fields. Runtime weapon replacement and double reserve transport remain pending.

### W8 Siege class admission

Raven d71d53e codemp/game/g_client.c ClientSpawn applies a legal class on the server for active Siege players. The new siegeclass userinfo is resolved against the current team at spawn. Class limits and supported holdable bits come from the converted map. HI_EWEB grants access to the existing server impulse and operator checks. ClearSiegeClass clears grants and detaches the gun on spectate and before the next life. Other modes keep their previous loadout, Force, saber, reattachment, protection and falling reset decisions. Stock HUD armor fractions are zero for an armorless class.

Native assertions exercise slot fallback, spectator exclusion and six holdable flags. W9 requires a refreshed Siege map declaration, an opposing-team request, a valid E-Web class, spectator entry and respawn. Check JKX_SIEGE_CLASS against JKX_ARENA_VITALS and deployment. Immediate switches and client cap replication remain open. See [class admission](jkx-modes-source-inventory.md#w8-class-admission).

### W8 Siege shield capacity

For direct use, Raven JK2MP 85f5846 and JK3MP d71d53e g_misc.c cap ordinary shields and health at STAT_MAX_HEALTH. Academy shield_power_converter_use instead uses the Siege class armor cap when the class is assigned. Both the release and OpenJK check a nonzero class for the immediate empty sound but accept class zero for the cap itself. StationLimitMP follows that ordering before setTime, loop and debit writes. The two-unit shield packet, available charge and no-drain rule are unchanged. Double ammunition is independent.

StationTest.inl covers zero, positive and absent class indices, zero armor and differing health and armor maxima. The native use path receives a single player, matching direct GlobalUse. Indirect triggers with distinct other and activator identities still need separate caller evidence. W9 should compare armor before and after the last two units and the empty sound on both kinds of armorless class.

### W8 Siege reserve snapshots

Raven d71d53e ClientSpawn can award 600 rounds. In JKX the native player state reserves the all-ones nine-bit value for infinity. A class grant must survive before the station can refill it. Academy Siege pairs blaster and rockets within native player state, power cells and thermals within entity state, and metal bolts and mines within entity state. Detpacks stay independent. The pairs are decoded together only on accepted snapshots. The command threshold from bce1fd34e, life reset and reattachment remain unchanged. See [network evidence](jkx-network-source-inventory.md#w8-siege-reserve-pairs).

### W8 Siege starting weapons

Raven d71d53e codemp/game/g_client.c and OpenJK ClientSpawn replace the normal kit before movement. A saber takes priority, otherwise the highest owned retail weapon wins. The server translates those ordinals into JKX slots, fills shared reserves once per pool and grants one or ten rockets. Only an owned nonrocket ranged weapon enables doubled capacity. The flag uses the high bit of the nine-bit detpack field (legal counts 0–20) on accepted Siege snapshots. The same reserve limit applies to predicted and authoritative spending.

The native class fixture resolved a selectable weapon for all 36 active slots. Desert doubled seven, Hoth six and Korriban two. Korriban has three flagged slots, including one without an eligible gun. The Desert Merc Assault Specialist has an unsupported concussion bit. Check its firing, recoil and replicated slot during the Weapons campaign. W9 should inspect actual starting weapons, depletion across 511 and death with a different class pending.

### W8 Siege double ammo stations

The generic callback is now a direct reference under world.ammo-station.mp.generic. Raven d71d53e codemp/game/g_misc.c and OpenJK keep the floor packet at 5% of the normal maximum, even with EF_DOUBLE_AMMO. An eligible class can reach 600 rounds, while Siege rockets stop at ten. The wall model still adds 10% up to ordinary capacity and preserves any surplus. Both retain their respective charge and loop decisions. Class spawn clears the emplaced pool because the generic callback visits it even without an equipped gun.

CheckDoubleStationJK3MP covers crossing 511, saturation, rockets, explosives, wall surplus and the emplaced debit. W9 still needs accepted snapshot and live recharge checks on regenerated Siege class data. Earlier class producer and double-cap caveats for this packet are superseded.

### W8 Fall camera lifetime

Outcast 85f5846 and Academy d71d53e in g_trigger.cpp and both maintained SP branches set the fall flag and optionally freeze third-person camera damping on lethal FALLING contact. [HurtTouchSP](../../src/game/jkx/entity/Hurt.inl "idTrigger_Hurt::HurtTouchSP") stores the last view origin and latches the death once. [SpawnToPoint](../../src/game/Player.cpp "idPlayer::SpawnToPoint") now releases both on a new campaign life. A saved death retains its view. The native HurtLifeReset fixture also checks slow motion owned by an unrelated jump.

Stock SP brush audit counted 85 Outcast and 95 Academy default requests for sound/world/electro. Neither archive supplies the sample. Both provide green_beam_hit.mp3 for the 19 and 2 explicit overrides. Keep the missing-media diagnostic and honor SILENT. W9 should check a locked fall followed by respawn and a second death, plus audio from a named override in each campaign.

### W8 Siege operator position

Academy d71d53e codemp/game/g_items.c EWebPositionUser and OpenJK agree. Following the Siege admission work, the server can reach [PositionUser](../../src/game/jkx/jk3mp/vehicle/EWeb.cpp "jkxEWeb::PositionUser") with an equipped operator. The native joint basis uses positive Y for Raven's negative bolt X. Offset 32 units, compensate for feet origin, reject a blocked sweep and settle down seven units. Displacement over one unit requests a strafe. [EWebLegs](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::EWebLegs") supplies the pose and stationary recovery. The existing EWebTest checks the threshold, direction and turn cap. Live checks still need an operator, a blocked arc and a dismount. This review covers positioning only. Recursive explosion limits belong to weapon damage.

### W8 Independent music requests

Outcast 85f5846 and Academy d71d53e in code/game/g_target.cpp and OpenJK activate the use behavior and replace CS_MUSIC independently of CS_DYNAMIC_MUSIC_STATE. Both original snd_dma.cpp implementations keep non-dynamic audio advancing during DM_SILENCE. [StartProfile](../../src/game/jkx/sp/script/Score.cpp "jkxScore::StartProfile") no longer resets the script request. [EnsureController](../../src/game/jkx/sp/script/Score.cpp "jkxScore::EnsureController") gives authored literal tracks the same named controller used by the ICARUS setter, even without a dynamic profile. [UpdateOverride](../../src/game/jkx/sp/script/Score.cpp "jkxScore::UpdateOverride") fades the active channel on mute and resume. Dynamic exits, legacy explicit restart and arena playback retain their own paths.

The Release policy fixture passed six fade checks including replacement during silence and repeated mute requests. W9 still needs literal-to-profile transitions, a save during a muted loop and restored playback in both campaigns. No live audio result is claimed.

### W8 Marker clearance and graph admission

Raven 85f5846 and d71d53e and the corresponding OpenJK branches use an upper hull with one optional raise. Both campaigns now have raw [waypoint admission](../../src/game/jkx/ai/Waypoints.cpp "SpawnWaypoint"), spawner and investigation consumers. Academy SP NAV::SpawnedPoint separately tests the medium box from rest through five units of lift, even on small and SOLID_OK nodes. [NavigationNodeClearJK3](../../src/game/jkx/movement/HullClearance.inl "NavigationNodeClearJK3") includes converted BOTCLIP and ignores player zero. A blocked graph node leaves its script tag or combat point available. Script tags rise one eighth of a unit independently of their graph origin. Combat points rise before registration.

Academy MP g_nav.c retains disabled navgoal registrations in the release and active ones in OpenJK. JKX preserves heading, dimensions and radius independently of scripted arrival. The three Siege maps contain 44 raw waypoints and no navgoal tags. W9 should check generated fallback counts and loaded graph precedence. MP NPC_spawn and NPC_AI_Stormtrooper still need server NPC ownership to check spawn clearance and expand an investigation point without BODY. Arena ICARUS needs SET_NAVGOAL and an NPC consumer to check explicit tag facing. Outcast MP has no corresponding raw actor graph.

### W8 Blocked actor clearance

Raven d71d53e code/game/g_navigator.cpp and OpenJK STEER::DeActivate consider recovery after two seconds. After eight seconds a missing node or a current node farther than 150 units permits the previous authored waypoint. After fifteen seconds [UpdateBlockedNavigationJK3](../../src/game/jkx/jk3sp/ai/Navigation.inl "jkxNPC::UpdateBlockedNavigationJK3") checks the player's PVS against both points and [CheckInSolidTeleportJK3](../../src/game/jkx/jk3sp/ai/Navigation.inl "CheckInSolidTeleportJK3") rejects an embedded upper hull. G_CheckInSolidTeleport accepts ordinary downward floor contact. The native position test preserves that decision. Relocation resets the route and stored waypoint history while keeping the assigned goal.

Release policy and RBSP fixtures passed. Native assertions cover the strict deadlines, 150-unit boundary, missing prior node, visibility and overlap. W9 still needs an obstructed route with a live observer, then both points hidden and a save across the deadline. Temporary jump retries apply to search and flee. A script-owned jump needs a resumable movement command so StopMove cannot complete its task early. Keep that separate from the clearance check.

### W8 Campaign loading messages

Both SP releases publish worldspawn `message` through CS_MESSAGE. CG_DrawInformation (Outcast cg_info.cpp 414, Academy 632, OpenJK 451 and 862) resolves leading @ references and quotes nonempty text. Full native conversion now publishes the corresponding mapDef in def/. Include that generated declaration when staging custom maps. JK2 reads STRIP, JK3 reads StringEd. Session selects the locale at load time with English fallback. Unresolved references warn. Existing declarations from another owner are protected.

None of the 66 inspected campaign maps supplies a custom message. Release client and dedicated builds passed. Native BSP and Q3RavenTextTest passed, covering reference validation, quotes, literal percent and whitespace round trips. Custom-map display and task restore still need live qualification at W9.

### W8 Arena gravity

Both MP worldspawn implementations reapply gravity on full map initialization. LoadMap and full LocalMapRestart use the authored value or 800. Restarting one tournament instance leaves other instances alone. UpdateGravity keeps zero for both arena titles. No inspected retail MP map overrides gravity.

At zero acceleration, idPhysics_Actor keeps a downward ground probe for MP players. Walk and air execution use the same predicted push-off decision described in [MP zero gravity](jkx-player-source-inventory.md#mp-zero-gravity). The changed guard leaves campaign target gravity and untitled Q4 behavior intact. LocalMapRestart still performs its music and client reset. No changes to network layouts or vehicle support.

Release module and native combat-policy, BSP and Raven text fixtures passed. W9 needs a custom arena with explicit zero, full restart after a gravity override, a client replay and a return to a default map. Check that the normal hull remains upright and a ground push never doubles on the air step.

### W8 Campaign limb scheduling

Both pins (85f5846 and d71d53e) and OpenJK call LimbThink after FRAMETIME (100 ms). A sight event at radius 384 precedes the sweep. The native body continues every frame, but sight and the strict post-leveling deadline now use that saved clock. G_BounceMissile delays the first settled hand check to 500 ms. A protocol droid torso pitches to minus or plus 90 degrees according to the incoming pitch. Heads retain free pitch and roll. The fixture checks both pitch boundaries and both contact delays. W9 should check the alert pool and restore between pulses.

Academy still needs the Rancor capture owner to set and clear victim ownership before the early free, and the speeder damage owner to produce an independently posed lfront surface before applying the 10–15 second vehicle lifetime. A mounted humanoid is not a vehicle fragment. Check capture before sight emission and a detached front alongside an ordinary arm when those producers exist.

### W8 Object motion and support

The pinned G_RunObject implementations and OpenJK share stationary lift of 100 at zero gravity, free spin when gravity is nonpositive and 0.975 damping at zero. The [campaign model](../../src/game/jkx/sp/entity/ThrownModel.cpp "jkxThrownModel::Think") and [arena sentry](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::CheckSupportMP") now share those decisions. The Academy bomb uses the same spin draw order and damping. Native bodies integrate motion between decisions.

- Both SP games test the launch delta before pushing. Resolve the accepted velocity before impact, reject a blocked nondamageable sweep, stop on a supported floor and sample center velocity at contact for wall rebound. Gravity changes wake resting gravity models. Saved spawn arguments retain the launch delta and free-flight deadline. Older saves without a delta use current velocity until the next launch.
- Both MP games run the item before pas_fire. BG_EvaluateTrajectory uses 800 for flight even when local gravity changes the support response. Keep that distinction in the extra support sweep. Native snapshots still carry the body. The initial SP_PAS call at launch has no travel time.
- Thermal, mine and detpack touch order requires the A campaign's weapon owners. Check those against thermalThinkStandard, TrapThink and drop_charge. Downed and dead sabers need the saber drop owner. Jedi Master and Holocron need mode-specific producers. The Academy pin lacks OpenJK's HolocronThink. These paths get no sentry credit.

Release compilation passed. The focused policies cover stationary lift, free drift, damping, floor and inverted ceiling boundaries, elapsed travel and unsupported sentries. W9 should restore a moving prop across a push and use a sentry on a moving platform, below a low ceiling and in zero gravity. Check contacts and orientation on the remote client.

### W8 Arena fragment motion

In 85f5846 and d71d53e, both LimbTouch callbacks are empty. The MP effect remains client-owned. An unlinked box in the native client clip world can check solid geometry without the collision impulses of a live rigid body. Both methods now receive that clip world from Think. Prior target fingerprints are retained.

- Outcast LimbThink runs G_RunMissile before G_RunObject. The first pass spends 0.65 rebounds. Once the trajectory stops, the second tests residual support with fixed 800 flight gravity and a half rebound. World support after exhausted bounces takes precedence. The next 100 ms decision caps the remaining lifetime at five seconds. Outcast push triggers require a client. Extreme custom gravity can raise DoImpact above the damage threshold, which needs a server producer. A damageable forcefield needs its original surface flag to override the bounce exclusion.
- Academy LimbThink and OpenJK call G_RunExPhys after 100 ms, then at 50 ms intervals. Subtract the accumulated gravity before the zero-speed exit. Apply drag after projecting motion, stop slow grounded parts and remove embedded moving pieces. No bolt list is supplied. The client effect cannot reconstruct a fragment predating a late join. That check belongs to network event history.

The Release module, combat policy and saber sweep fixtures passed for this batch. The fixtures cover SP alert intervals and leveling, object gravity and support, negative snap coordinates, MP deadlines, travel and part-specific impulses. W9 must compare two clients after a wall impact, a grounded cut and an embedded spawn. Check that the fragment neither moves another actor nor operates a trigger. No live result is claimed here.

### W8 Panel block command

Outcast 85f5846 code/client/cl_input.cpp sends +block as button 3. Both original and OpenJK codeJK2 g_turret.cpp consume that held bit independently of automatic saber defense. Academy d71d53e and OpenJK code/game omit that exit. JKX 28ea6619b already routes _block to UCF_SABER_BLOCK. [UpdateCommand](../../src/game/jkx/sp/camera/PanelTurret.cpp "jkxPanelTurret::UpdateCommand") now passes it to PanelExit before the independent shot decision. Command and save layouts are unchanged.

Release compilation passed. PanelTest checks both sides of the strict 200 ms deadline, block alone in both campaigns and the shot deadline. W9 should hold block on each active panel and repeat with attack. Expect only Outcast to exit from block alone.

### W8 Arena turret origins

Academy MP, Raven d71d53e `g_turret.c` and `g_turret_G2.c`, JKX bf3de8517. PVS and range tests now use the player origin 24 units above Q4 feet. Hoth acquisition and firing aim halfway from that origin to the hull top (+44 standing, +32 crouched), correcting a 12-unit undershoot. G2 and Hoth retention use eye traces. OpenJK d9ca8756 also checks temporary spectator deadlines. That clock and MP walker and NPC targets remain dependencies. TurretMPTest covers heights. W9 must check both stances at visibility and range boundaries with awake guns.

### W8 Academy field support

JK3MP only. Raven d71d53e and OpenJK `g_utils.c` (G_CanUseDispOn, G_UseDispenserOn, TryUse, TryHeal), `g_active.c` (G_SetClientSound) and `g_weapon.c` (emplaced_gun_use). Either dispenser bit enables direct teammate supply. Apply up to four health and the current weapon shot cost independently, with the ammunition deadline on the supplier. Healing audio wins over supply for the overlapping 500 ms interval. Repair adds up to ten after the strict class-specific deadline, extends the torso hold during cooldown and leaves weapon time alone. Normal activation still takes priority. A close, standing player at an invalid gun angle can repair it.

The native converter binds class, timing and audio for 18 breakables, two emplacements and four turrets in Desert and Hoth. Nine Siege items, one R5 and two vehicles require their own damage receivers. W9 should check a wounded ally at 299 blaster cells, blocked enemy supply, the 250 ms repair boundary, turret head mirroring and sound expiry with two clients. Empty-use jetpack and ammo toss remain open. The latter requires a timed, physical ammo_all pickup with a one-second lock and a 20-second lifetime. Check its five-second supply cooldown in inventory work. No live Siege result claimed.

Batch checks for panel exit, turret aim and field support passed in the LLVM 23.1.7 Release build. The combat policy and native RBSP fixtures passed, including the four-variant repair conversion and both supply sound keys. The first RBSP run caught an address comparison in the fixture build. Comparing the keys with idStr::Icmp restored both bindings. Live checks remain queued for W9.

### W8 Arena speaker voice ownership

Raven d71d53e and OpenJK `Use_Target_Speaker` → `EV_GENERAL_SOUND` → `CG_CustomSound` look up custom voice aliases on the event entity. An entity above the player slots needs an NPC voice bank. JKX af2c035e9 retained Outcast's fallback to player zero, while 604bffb0f restricted Academy team and duel calls. Basic Academy aliases could still read arbitrary entity sound keys. Reject those without a player bank. A null speaker owner means a world speaker here, distinct from a negative client number in the retail helper.

The 23 Academy MP maps have 186 speakers and no star aliases. SpeakerTest checks both slot edges, null and non-player requests. W9 can use a synthetic non-player carrying snd_jump, then a player and an ordinary sound. MP NPC voice banks remain dependent on replicated actor data.

### W8 Fighter train bindings

Raven 85f5846 and d71d53e `SP_func_train` select the fighter by spawnflag 2048 independently of model2. Both replace the brush bounds with a shot-only box extending 112 units on each axis. `func_train_die` dispatches target3 before fighter_explosion2 (Academy adds the explosions directory). JKX 2f325e8f1 had the route but no fighter media. ExportFlybyMedia from 721dd13a0 now supplies the model and explosion to the existing mover. The graph contains the crash sound. Train-only maps skip separate fighter firing, death and engine audio. MP routes remain under 753834a30.

Four doom_detention trains use flags 2049 with a single brush and no visible BSP surfaces. An external clip or editable inline brush keeps the route and model separate. No Academy SP train in the inspected archives uses the bit. Outcast retains OpenJK corner yaw and banking (4 and 8), beyond the original 1 and 2. Six ore cart GLMs and one glider still need general secondary model animation. This is separate from route execution.

TestFighterTrain exercises four variants, target3, health, clip and ordinary model2 exclusion. TrainTest checks the campaign gate. W9 should run jkx_trains.py with a staged --fighter-binding to check the third target once, plus inspect the explosion, restored model and collision. The two campaign fixtures also check the delayed terminal position and turn.

W8 batch evidence. LLVM 23.1.7 Release client, dedicated server, module and both native test targets compiled. Combat policy and RBSP fixtures passed, including speaker voice slots, train flags and converted fighter keys. The live train harness compiled as Python. No live map or asset playback was tested in this batch.

### W8 Lightning trigger effects

Academy MP only. Raven d71d53e `g_trigger.c` and OpenJK schedule a downward strike, retry a solid start next frame and apply direct or radius damage before the effect. JKX 48be9f380 implemented that authority path but the native map import supplied no effect. The shared Academy graph from baa3e14b1 now resolves env/huge_lightning and its env/small_explode impact per trigger, independently of campaign weather and thunder. Missing keys fail conversion. Unknown custom graphs retain the raw key and a warning. Arbitrary EFX translation remains with the media converter.

Raven and OpenJK MP FxScheduler use a 16,384-unit visual trace. Campaign weather uses 131,072 units and its original clip mask. The visual endpoint can extend through a player hit by the damage trace. Keep the bolt count draw independent from scheduling. Q4 sends the endpoint using GAME_UNRELIABLE_MESSAGE_EFFECT to clients seeing either end. Neither Outcast variant nor Academy SP registers this trigger.

No shipped Academy MP arena among the 23 inspected contains a lightning trigger. HazardTest and TestLightningVolumes check trace lengths, count boundaries, variant isolation and per-source keys. W9 requires a synthetic brush, start-off use, solid retry and two clients to check the impact below a hit player and absence of duplicate damage. Campaign storm playback remains a separate regression.

LLVM 23.1.7 Release client, dedicated server, module, combat policy and RBSP builds passed. Both native fixtures passed. The map fixture supplies the two converted cue names directly. It verifies source isolation and map keys, leaving archive-to-effect playback for W9.

### W8 Multiplayer explosive contacts

Raven JK2MP 85f5846 and JK3MP d71d53e `game/g_weapon.c` and OpenJK retain the non-world check in `touchLaserTrap`. The activator is exempt. Other entity hits queue an explosion one server frame later (100 ms) without attaching or enabling a beam. This prevents a moving door leaving a floating mine. World contacts retain ordinary arming. Campaign mounts remain separate.

In `charge_stick`, Academy accepts stationary breakables or upward-facing mover contacts first. Both versions use weapon impacts for immediate detonation and rebound from actors and other rejected surfaces. JKX identifies projectiles by native type and treats unbound Siege brushes as stationary. Custom weapon-bearing nonprojectiles and bound but stationary brushes still need classification. The native fixture checks contact order and component arithmetic. At W9 check delayed impact visibility, moving doors, pack rebound and explosion ownership on the server and a remote client.

Release game compilation and the native JK2 combat policy fixture passed for this batch. The separate BSP fixture identified a rotor media failure under investigation.

### W8 Academy multiplayer brush debris

Academy d71d53e `codemp/game/g_mover.c` initializes damageable `SP_func_rotating` through `SP_func_breakable`. Its breakable use callback survives. A second use can replace the pending attacker and deadline. JKX removes a broken rotor after 50 ms. Outcast MP and both campaign rotation paths keep their own activation rules.

The converter binds the scaled secondary MD3 to the original brush and supplies the same visual keys to OpenJK asteroid clones. Their collision stays on the brush. The client attaches the model through Q4 interpolation. The server sends material, bounds, count, scale and explosion flags in a transient 36-byte payload through the world entity. The receiver checks the local instance and declaration. Fragments use native render models and point traces, with no gameplay collision or late-join replay.

Raven sizes debris before applying quantity and transmits an eight-bit count. Suppression skips the initial burst while preserving chunks and splash. The converter imports eight groups of four chunk models and seven explosion graphs. BSE uses per-event material alternatives, linear envelopes and representative bounce and shake values. Other custom playfx paths produce diagnostics. Arbitrary script callbacks still require matching MP receivers.

Release client, dedicated, module, combat policy and native BSP builds passed. The first BSP run exposed pointer comparison for three cue keys in the fixture. Explicit text matching passed the rerun, including the synthetic rotor and cloned asteroid. Both native suites passed. No stock Academy MP rotor was identified. At W9 export a stock breakable map and the synthetic rotor, check client debris, sounds, delayed use and late joins. Archive conversion and live playback remain unverified.

The remaining rotor warning belongs to Academy MP vehicle presentation. Raven and OpenJK `CG_DrawRadar` require a mounted player, rotor size and a predicted collision course. Recheck a flagged rotor on approach and departure once the MP vehicle controller supplies `m_iVehicleNum`.

### W8 Flight receivers and production audio

In Outcast the zero-health TIE props retain the early return in Raven's `TieFighterThink`. Yavin Canyon also sends an AFFECT to a passive X-wing. Only the matching script name, model and unflagged zero-health prop receive the escort binding. The converter gives it a native scripted mover, its own mesh and the east and west tracks in slots 4 and 5. It never schedules a TIE attack. In Academy, ordinary destructive fighters fire on activation. The separate per-frame call in `g_main` looks for an unshipped test model. Verify automatic fire before mover execution if that asset becomes available.

The staged Vulkan converter ran `icarus-translate` with the original archives and an isolated profile. All five programs exported on the second pass. The native reader counts source instructions, while the production translator reports emitted operations. The two counts differ for task and control blocks.

| Program | Source instructions | Audio exports |
|---|---:|---:|
| artus_topside/north7 | 20 | 1 |
| yavin_canyon/fly_overs1 | 137 | 4 |
| t3_byss/tie_wave_1 | 178 | 7 |
| t3_byss/destroytiesobj | 5 | 2 |
| vjun1/startbombers | 28 | 0 |

The first run rejected tiepass2.wav at the X-wing callback. Its final zero pad sits outside the stated RIFF extent. Accept one trailing zero only for odd PCM8 data ending exactly at that boundary. The 5,500 Hz export matched all 11,905 source samples after unsigned-to-signed expansion. All fourteen WAVs opened. Release compilation, RBSP fixtures, fresh diagnostics and twelve native flight track reads passed at 50 ms per sample.

The generated Academy wave uses slots 6–11 and dispatches the player flush only from the exhausted counter. The separate damage task remains dormant until called. The native event dispatcher resolves the player alias and preserves the executing thread. W9 still needs scene publication, actual queue ordering, damage isolation, sounds, flight and mid-track restore. The north7 green spray is a separate effect dependency.

### W8 Arena hazard voices

Raven JK2MP 85f5846 and JK3MP d71d53e `hurt_touch` attach the falling cry to the victim. Outcast additionally plays the ordinary trigger noise except on silent and fall triggers. Academy retains the noise index but disables that call. In Academy `G_RunFrame`, only survivors of a suffocation pulse request a choke and hand pose. OpenJK retains these conditions.

The server sends the existing Q4 instance sound events. Remote prediction consumes the fade and volume state without starting another voice. The fatal fade stops the same voice channel. Character and bot declarations select the voice shaders. Release compilation, native hazard policy and RBSP fixtures passed with fresh diagnostics. The staged module matched the linked DLL. W9 must check owner and observer playback, the strict 500 ms first suffocation boundary, repeating 100–200 ms pulses and no new voice on lethal damage.

An enclosed vehicle clears exposure in `space_touch`. The Academy MP vehicle owner must supply a pilot and hideRider before comparing an enclosed cockpit with an exposed rider. The same owner must supply a fighter for hyperspace, boundary steering and close-range rotor warnings. The MP NPC owner still needs the spawn and investigation callers of the hull-clearance probes. Test with a blocked investigation goal and separate BODY and BOTCLIP obstacles. Keep these absent consumers distinct from on-foot qualification.

### W8 Arena and generated world prerequisites

Six outcomes stay missing. These are source and dependency checks across the four variants, with no new gameplay credit.

- **Holocron (MP only).** Outcast 85f5846 game/g_misc.c removes the entity outside GT_HOLOCRON. Academy d71d53e codemp/game/g_spawn.c registers it, but g_misc.c asserts at entry and references a missing HolocronThink. OpenJK 260c59c2 implements touch and return and schedules the think at 50 ms. Resolver references to ExportArenaItems lead to the arena conversion and item export paths. Neither supplies mode-specific possession. The MP rules owner must support pickup, power grant, carrier death, drop and return before enabling these spawns. Force Boon remains separate.
- **Generated spawns (Academy only).** Raven code/RMG/RM_Instance_BSP.cpp feeds G_GameSpawnRMGEntity. The MP equivalent codemp/rmg/rm_instance_bsp.cpp uses GAME_SPAWN_RMG_ENTITY through vmMain. OpenJK G_SpawnRMGEntity parses and spawns with the sub-BSP flags clear. The map loader needs a generator feeding new entity strings. Exercise two consecutive instances without replacing earlier entities, including late join in MP.
- **Nested scenes (Academy only).** SP registers misc_bsp. Raven MP comments out its registration while retaining SP_terrain. OpenJK MP registers misc_bsp and frees terrain. Native conversion needs instance transforms, child aliases and team overrides. Check two rotated copies with identical child names and independent activations, teams and worldspawn ownership. Lack of a shipped test instance does not establish equivalence.

### W8 Outcast flyby sprays

Outcast artus_topside/north7 and yavin_canyon/fly_overs1 reference green and red shot sprays. Q3RunnerGraph reads the authored tail, collision kill and delayed fade. Native BSE publishes a generated line with conservative travel bounds. Q3RunnerParticles and the silent red spray share the optional sound bank writer. Raven CTail extends behind the particle while the native generated line extends ahead. Inspect endpoints, impact and fade in motion before claiming visual equivalence.

Outcast 85f5846 code/cgame/FxScheduler.h GetRoundedVal rounds a sample in [0, 0.8]. Five of eight equiprobable green pulse choices are silent and each of the other three selects one fighter sample. The release CHAN_LESS_ATTEN range is 2048–3298 world units in code/client/snd_dma.cpp. OpenJK later shortens it to 1280–2530. Q3VolumeTest checks all eight choices. Neither Academy nor either arena path enables these two graphs.

The isolated Vulkan scene conversion with jk2-runners and brush-world reached all three Yavin Canyon tie_fire samples. Its later geometry step hit GEOMETRY_WORK_LIMIT and rolled back the generated scene. Artus Topside stopped earlier at unsupported station fields on entity 35. Neither map is qualified. Recheck both scene outputs after the geometry and station converter owners resolve those dependencies.

### W8 Arena effect orientation and fragments

The MP scheduler constructs its basis from forward via MakeNormalVectors. Outcast 85f5846 CODE-mp/cgame/cg_event.c EV_PLAY_EFFECT_ID and Academy d71d53e codemp/cgame/cg_ents.c CG_FX reach this path. OpenJK codemp/client/FxScheduler.cpp retains it. Campaign EV_PLAY_EFFECT instead reconstructs up with the opposite cross order. PlayRunnerEffect negates the MP right vector for Q4 left, preserving the up axis and native quaternion representation. EffectRunnerTest covers the three axial seeds in both modes. Native beam tracing and snapshot timing stay unchanged.

The client fragment holds the launching arena and expires on instance change. Outcast G_MissileImpact permits a rebound on a damageable force field while bounces remain. Academy CG_General smooths the model origin by half timescale and snaps above 18000 squared units. RunExPhysJK3 sweeps from the unsmoothed point every 50 ms. ItemMotionTest covers the strict threshold, timescale and force-field exceptions. Verify arena change, remote presentation and bounce in W9. Authoritative extreme-gravity impacts and reconstruction on late join still require server state. No new payload or damage authority was added.

### W8 Outcast station aliases and shot tails

Artus Topside stores shield_unit1 and shield_unit2 as script_targetname on ordinary floor chargers. PrepareCampaignRunners already validated both names. Count these fields in the strict station schema and emit source_targetname and source_script_targetname independently like the shared WriteStation path. An explicit zero spawnflags has the same value as absence for shield and bacta pickups. Q3BspTest checks charge and both aliases. This does not enable unhandled pickup flags.

Raven 85f5846 code/cgame/FxPrimitives.cpp CTail::CalcNewEndpoint and OpenJK extend the line toward the previous sample. Both straight shot sprays now request trailingLine. The BSE line renderer negates the length along normalized velocity and leaves the physics sample at the head. Existing generatedLine, electricity, Academy and MP runner declarations retain their old direction. BSEParticleMathTest checks axial and oblique endpoints. Visual impact and fade checks remain pending.

The Release native BSP and particle math fixtures and BSE retail checks passed. Isolated Vulkan exports with grouped surface lights produced 6,745 brushes and four floor stations on Artus Topside and 10,377 brushes on Yavin Canyon. The generated Canyon red shot uses a 130-unit trailing line. These were conversion checks only. No campaign map or grid was replaced.

### W8 Academy ammo supply

Raven Jedi-Academy d71d53e codemp/game/g_utils.c TryUse and g_items.c ItemUse_UseDisp, Touch_Item and Pickup_Ammo supply the JK3MP branch. Use tries repairs first. A class with the ammo dispenser can toss after failed repair if the hand, weapon, five-second deadline and 64-unit standing hull trace permit it. The pack launches from eye height at forward times 128 with vertical speed 16. The server steps the item at 50 ms, excludes the supplier for one second, allows enemies to collect it and expires it after 20 seconds. Only the new entity writes a three-float position. Player snapshots and other variants retain their formats.

An ordinary pack supplies 50 rounds per basic pool and two rockets. Siege supplies 100 and five, plus two rounds per owned explosive weapon, respecting class capacities. DispenserTest covers launch, touch and reserve boundaries. The five-second yellow local timer belongs to MP HUD feedback. Walker resupply needs a mounted MP target. Neither receives credit here.

The native converter exports the battery mesh, pickup cue and a scene-qualified definition. The arena publisher checks all three and follows the mesh dependencies. The E-Web grate uses the existing masked diffuse path when a two-sided lit alpha stage precedes a specular detail stage. Material and BSP fixtures passed. Isolated Vulkan FFA2 conversion retained 311 source entities and 17 starts. The publisher resolved the generated definition, battery model, shader and wave. Duel1 still stops at the missing textures/mp/li_bespin.tga sky input. No live pack collection, reconnect or HUD verification is claimed.

The Release package includes the arena_ammo_all base declaration in def/ammo_all.def. The staged 101-file jkx.pk4 contains the byte-identical definition and the staged DLL matches the linked module (SHA-256 2FC1D88BAE2D41938BA2FCD17615D4098FEE308A9DEE00D5B12DE22E59D29716). Existing maps without the scene binding require native re-export to supply the model and sound.

### W8 Academy speeder front

Jedi-Academy d71d53e code/game/g_combat.cpp G_Damage lines 6217–6363 and OpenJK 260c59c2 lines 6231–6377 distinguish held saber hits from thrown hits. Academy SP checks a controllable speeder with commanded speed above 30 and accepted damage. Only a thrown hit draws the inclusive 0–30 roll. JKX passes the sweep throw state through ApplySaberDamage. The hit vehicle selects the rule. Outcast and MP retain ordinary damage.

The hull loses steering, spins and receives a ten-second destruction deadline subject to earlier impact. The lfront group leaves with the original velocity and independent pitch and yaw. The shared SP cut piece launch uses native collision, joint pose, surface suppression and the existing saved body and timers. An unmounted player receives the forced side roll directly. Voluntary rolls still check ordinary movement eligibility. The converted swoop library contains the reference pose BOTH_A1_BL_TR. No save layout or network field was added.

ItemMotionTest covers speed, control loss, held and thrown boundaries, boost angle and removal deadlines. Pending checks include impact before timeout, reload in flight and visual surface separation. NPC forced rolls, the matrix camera request and the Rancor-held limb exception still need their respective animation, camera and victim owners.

The Release game module and native saber sweep and combat policy fixtures passed with this change. Fresh resolver diagnostics reported no errors in Mount, SeveredLimb, SaberMoveController, Player or the two fixture translation units. These checks do not qualify a live crash or mid-flight reload.

### W8 Campaign NPC security keys

Both Raven campaigns and OpenJK g_items.cpp Pickup_Holdable consume a loose security key after pickup eligibility even when INV_SecurityKeyGive cannot find a free slot. Keep the existing target_give team, goal and class gates. NPC pickup and the script SET_SECURITY_KEY event share SecurityKeyGive. The first empty security_key_message slot receives the 24-byte bounded identity, including duplicates. The panel needs only one matching entry. Player inventory and the separate corpse-key transfer keep their existing storage.

CampaignInventoryTest checks holes, duplicates, last slot and exhaustion. Check pickup targets and single removal at a security panel across save and restore with a synthetic target_give chain. No stock chain was found. Generic NPC shield absorption, reserves, other holdables and saber equip still need inventory consumers, so both outcomes remain partial.

### W8 Academy local supply timer

Jedi-Academy d71d53e codemp/game/g_items.c ItemUse_UseDisp emits EV_LOCALTIMER after spawning an ammo pack. The five-second yellow bar uses CG_DrawGenericTimerBar from codemp/cgame/cg_draw.c at 577,334 in the 640 by 480 layout. OpenJK moved that bar to 510,410. The Classic HUD uses the release position.

A listen host reads the toss deadline. The server sends only a remote human supplier the existing reliable entity event envelope with a new appended event ID and a life number. A late event uses the original server timestamp. The local HUD rejects a different life, dead players, spectators, other players and expired intervals. Spawn clears the timer. Existing player snapshots, event numbers and save fields are unchanged. DispenserTest checks the visible height and expiry boundaries. W9 should confirm owner-only presentation over a delayed connection. Mounted resupply remains dependent on MP vehicle occupancy.

### W8 Academy speeder roll

The Academy d71d53e G_Damage held-saber branch calls G_StartRoll for an unmounted attacker. Check the attacker's effective JK3SP variant before choosing left or right. Neither a thrown cut nor an Outcast attacker receives this request. The Jedi path uses the existing recovery phase, synchronized leg state, crouch deadline and movement delta. G_CheckRollSafety applies to get-up rolls. The forced lateral roll bypasses voluntary roll checks, following the g_active.cpp call to PM_CmdForRoll and bg_pmove.cpp G_StartRoll. The weapon releases 200 ms before the leg timer ends. Player and Jedi share the hold calculation and EV_ROLL cue pair. The lateral clips have no corresponding frame sound in the staged humanoid definitions.

Check that an accepted cut starts exactly one jump voice and body roll cue, that the Jedi moves to the selected side and regains its standing hull, and that a mid-roll restore repeats neither sound. The matrix camera request and the Rancor-held limb path remain separate gaps.

W8 batch evidence for NPC keys, local supply timing and speeder rolls. Release compilation and fresh resolver diagnostics passed. The combat policy and saber sweep fixtures passed, including slot selection, countdown bounds and roll deadlines. The staged game module matches the linked Release DLL (SHA-256 E628D0ADB77406BDEA63FF1842518D5BB3C04154DA8FBEA2D6D6B58D662F3098). Live checks await W9.

### W8 Effect trace distance

Raven 85f5846 and d71d53e code/cgame/FxScheduler.h select WORLD_SIZE for FX_ORG2_FROM_TRACE. Both campaign headers define the span as 65536 minus −65536. The arena client schedulers use 16384 (Outcast's CHC branch is excluded). OpenJK retains the SP and MP distinction. PlayRunnerEffect previously used 16384 for both. The shared point trace now selects by session mode. Q4's CM_MAX_TRACE_DIST restriction applies to swept models, not point traces. No radius, pulse, target or damage decisions change. EffectRunnerTest checks both constants. Verify a distant solid beyond 16384 in SP and the shorter MP endpoint during qualification.

### W8 Native electricity envelope

The stock env/electricity flags alias useModel to taper, usePhysics to branching and useBBox to growth. CElectricity::Initialize in the Raven effect clients sets the corresponding render flags. RB_SurfaceElectricity and DoBoltSeg control the actual ribbon. Both maintained OpenJK campaigns use elapsed age. Academy d71d53e instead substituted a random 0–5 ms remaining lifetime. JKX follows the maintained growth rule, with taper proportional to one minus squared distance fraction. Both SP renderers reset a three-fork budget, but both MP renderers leave the static budget at zero.

The native BSE electricity template now accepts independent grow, taper, branch and intensity controls. Existing templates retain their previous defaults. The branching path uses 16-unit steps with a 2000-unit tessellation limit and child offsets up to 80 units per axis. Native tessellation, random stream and child draw ordering remain BSE-owned. Individual ribbons need not match frame by frame. BSEParticleMathTest checks growth, taper, the endpoint fallback, fork budget and strict random and distance gates. Conversion and gameplay verification are separate.

### W8 Electrical runner conversion

Native conversion now reads the env/electricity pair from either title. The stock graph uses a 150–225 ms bolt, a size range of 4–7 shrinking to 1, intensity 1–3.3 and a 10 ms source flash. The converter reads each range and verifies the two additive shader identities against the archive. Keep the two primitives in one declaration and link the runner's fx_trace endpoint. Neither renderer flags nor pulse timing confer gameplay damage. Appending to the existing runner catalog preserves the earlier scene suffixes.

Both releases use the same overloaded electricity flag bits. Campaign conversion emits branch, grow and taper. Arena conversion omits branch because its renderer never initializes the shared fork budget. The import follows OpenJK for growth as documented above. Existing fixed generator beams remain a separate owner. No stock arena in either archive uses env/electricity directly.

The Artus Topside meteor and crashing fighter are separate model emitters. They need swept point or ±32 collision starting on the first frame, no-impact surface checks, 8 ms trail sampling with distance thresholds, multiple model surfaces and nested impact graphs. BSE currently delays collision and samples an interval segment. Verify the fighter's two surfaces and the meteor's launch, trail, splash and sound sequence before crediting those effects.

Release validation passed the BSE particle math, retail BSE source checks, BSP and combat policy fixtures. The isolated Vulkan client exported all eight Artus Topside electrical runners with traces and parsed runner 35 through touch effect and printEffects. This checks declaration acceptance only. T2 Rancor scene preparation failed before runner export during campaign linking. The log reports unsupported opcode 19 at byte 8 of pushprisoner.ibi for entity 1447. Resolve scene linkage and check the Academy runner before recording live coverage.

### W8 Projectile launch conditions

The 1dbcc21f1 contact change left initial velocity to the converted projectile. Both releases use 300 units/s in WP_DropDetPack and drop_charge. Select it before idProjectile::Launch reads speed, preserving SP mine declarations and campaign push. Both arena WP_PlaceLaserTrap paths select 256 for the trip beam and 512 for proximity. Arena deployments and thermals use fixed downward gravity of 800 units/s² without inheriting mover velocity.

Both arena WP_FireThermalDetonator paths scale speed from a 900 ms charge with a 15% minimum, then add 120 units/s vertically for health ≥ 0 and truncate once. The maintained Academy point shooter starts with zero charge timestamp. Its previous extra zero-health lift is now owned by FinishProjectile alongside player throws. SP keeps native aim assistance. Native physics snapshots carry the resulting velocity. G_RunObject support and missing mode-specific producers remain independent.

Release compilation, fresh diagnostics and the combat policy and saber sweep fixtures passed, including ItemMotionTest launch boundaries. For W9 check player and point throws at zero and full charge, moving platforms and low gravity, including both mine modes and detpack flight on a second client. No live trajectory credit yet.

### W8 Campaign NPC inventory

Both campaign releases and OpenJK route Use_Target_Give through Touch_Item. BG_CanItemBeGrabbed limits each ordinary inventory slot to five. Pickup_Holdable adds one per touch regardless of count. Goodie keys follow the capped range and do not occupy a named security key slot. An attached corpse key stays with its carrier. Only successful grants reach sound, targets and removal. The actor owns the counters through the existing serialized spawn arguments. Player panels and equipment commands still use the player inventory.

Pickup_Armor uses quantity rather than count, rejects full armor and caps at maximum health. Both campaigns run CheckArmor after impulse and before location damage and team health suppression. Ordinary NPCs share SplitShieldDamage with the player, including the one-point quirk. Galak Mech, Academy assassin droids and vehicles have separate armor rules and cannot receive this ordinary grant. Academy hazard immunity currently precedes armor spending on corrosive hits. The special damage order, shield feedback and Academy shield media still need separate checks.

Release compilation and JK2CombatPolicyTest and SaberSweepTest passed. They cover stack rejection, uncapped keys, armor quantity boundaries and the shared shield damage sequence. No stock campaign target_give chain was found. W9 needs a synthetic grant on each title, a full-stack retry with another recipient, save and restore, and a 95/100 shield capped by 25, damaged and replenished. Verify a bypass hit leaves armor intact. No gameplay verification claimed.

NPC weapon and reserve ownership remains with the A campaign. The current unarmed recovery path equips one gun. Check the original Pickup_Weapon restriction on switching an armed NPC, the later OpenJK Academy saber exception, simultaneous reserve and explosive grants and a generic hilt handoff before closing world.target-give.

### W8 Holocron reachability

The installed Outcast multiplayer maps contain 199 misc_holocron placements across seven FFA and four CTF maps. The release removes them outside GT_HOLOCRON. Academy has no stock placement. Its pinned g_main.c resets the mode, g_misc.c asserts on spawn and w_force.c disables the update. OpenJK restores the pickup and possession paths. Neither JKX arena mode selection nor the player snapshot supplies carrier state. Keep both outcomes missing until the multiplayer rules owner supplies the mode, possession and Force grant and revoke. Check the sixteen Bespin placements, oldest eviction on overflow, five-second pickup exclusion, death, disconnect, fall and strict return after thirty seconds at 50 ms intervals. Ordinary FFA must leave the pickups absent.

### W8 Academy submap instances

Raven d71d53e code/game/g_misc.cpp SP_misc_bsp and code/game/g_spawn.cpp G_SpawnSubBSPGEntityFromSpawnVars add position and yaw offsets to campaign entities. Only geometry rotates about the instance origin. Campaign aliases stay unchanged. The arena release comments out registration. OpenJK 260c59c2 enables it and retains HandleEntityAdjustment, including whole-unit output, rotation before translation, direction adjustment and seven prefixed references. In both modes the original worldspawn owns the level. Team filtering for gametype_item comes from the enclosing arena instance, independently of the pickup's teamfilter.

ExpandSubmaps reads the child from the effective PK3 archive in the native Academy lit scene path. The parent still binds navigation against its original bytes. MergeSubmapGeometry inserts the child world into contiguous brush and surface ranges, preserves parent model numbers, rebases child models and separates shared planes and vertices from local inline geometry. Parent bounds, source grid and visibility remain authoritative. Native map compilation owns new spatial partitions. Child records append after the parent to keep existing converter identities stable. This differs from recursive retail spawn order and requires a separate ordering check for chains crossing instance boundaries.

Release Q3BspTest exercises two instances in each mode, overlapping plane usage, alias selection, model slots, rotating points, campaign notsingle, invalid model numbers and rejection of nested instances. An isolated staged Vulkan scene export used a synthetic archive alongside the retail media. Two 90-degree instances at x = 90 and −90 with z = 16 each added one solid brush to the original brush. Child point (9, 0, 1) became (99, 0, 17) and (−81, 0, 17) in SP with name test, and (90, 9, 17) and (−90, 9, 17) in MP with names 1-test and 2-test. Both editable maps and entity reports were inspected. No playable campaign or arena qualification is inferred.

There are no authored misc_bsp instances in the installed base Academy maps. Both outcomes remain partial. Recursive children are diagnosed and rejected. The separate SP_terrain implementations in both pinned trees require the terrain and random-map generator. Maintained OpenJK frees terrain instead. Check generated instances, skill gates, repeated targets and movement of child inline brushes in a compiled fixture before closing these paths.

### W8 Submap light traces

The dc94ba4aa offline ray path follows only compiled BSP leaves. Academy expansion inserts new world brushes after the original world range and preserves that leaf tree. Both SP and MP now remember the inserted range on the transient BSP view, test it once with TraceBrush, and retain the original traversal for pre-existing hulls. This covers projector fitting and point-light trimming. Outcast keeps the original traversal with an empty inserted range. Neither compiled bytes nor runtime collision contracts change.

Release Q3BspTest passed for both modes with rays crossing only the first or second rotated child. Each hit the expected world brush at fraction 0.25. A third ray through inline-only geometry missed. No live lighting qualification claimed.

### W8 Nested campaign submaps

Raven Academy d71d53e code/game/g_misc.cpp:568–622 and g_spawn.cpp:1102–1130,1560–1594 keep a local campaign parser while a child spawns. The converter walks the appended ranges depth first, preserving original map indices. Origins add directly. A nonzero scalar angle wins on re-entry, while vector yaw accumulates. An all-skills exclusion leaves the previous inline offset intact. A completed nested spawn clears it. Absolute references beyond the main map slots after this reset remain unsupported because child world slots are flattened. Conditional collision across skills still needs runtime ownership.

The archive and entry identify ancestors. Repeated siblings reuse the same distinct-file slot (OpenJK code/qcommon/cm_load.cpp:1100–1123). Merged spans are rebound before releasing their old buffer. Parsing and re-parsing consume the same work budget. OpenJK MP retains one server parser (codemp/server/sv_gameapi.cpp:598–629), so nested MP input is rejected explicitly.

Release native RBSP fixtures passed, including cursor resume, cycle rejection, scalar/vector yaw, skipped children and the subsequent *3 versus *1 model reference. Staged Vulkan converter 05B0BF584917 used synthetic RBSPs in the isolated charge-light profile. Two placements of the same nested pair exported five solid brushes, with target positions (107, 0, 33) and (-73, 0, 33), both at yaw 30. The excluded missing child was never read. Separate cyclic SP and nested MP inputs failed with diagnostics. This is conversion evidence only.

### W8 Random map generator reachability

This supersedes the missing-producer interpretation in 6688fc265 for world.random-map-spawn. Both Academy callbacks remain indexed. Neither is reached by the original PC game or OpenJK. Keep both outcomes inactive, with no JKX owner or gameplay credit. Outcast has no corresponding callbacks. Reopen this decision if a server generator is enabled, then test sequential entity parsing, cursor restoration and MP late joins.

- SP Raven d71d53e code/game/g_main.cpp:854–860,900 exports G_GameSpawnRMGEntity. The server branch in code/RMG/RM_Instance_BSP.cpp:260–275 would submit the temporary entity string. The mission start in code/server/sv_game.cpp:448–457 has its sole game invocation commented out in code/game/g_misc.cpp:766–771. Client terrain decoration does not submit server entities. OpenJK 260c59c2 code/game/g_main.cpp:867–873,913 retains the export but code/game/g_misc.cpp:668–671 frees the terrain entity.
- MP Raven codemp/game/g_main.c:547–552 dispatches the VM callback. The producer in codemp/rmg/rm_instance_bsp.cpp:240–265 requires the disabled server mission path in codemp/server/sv_game.cpp:1623–1644. The client block in codemp/client/cl_cgame.cpp:1676–1704 is also disabled. OpenJK codemp/server/sv_gameapi.cpp:156 retains GVM_SpawnRMGEntity with no callers. This finding does not apply to authored misc_bsp conversion.

### W8 Arena submap eligibility

Raven d71d53e codemp/game/g_spawn.c:519–521 disables misc_bsp registration. For the restored OpenJK 260c59c2 path, codemp/game/g_spawn.c:893–946 checks notteam or notfree and then a case-sensitive gametype substring before dispatch. The converter applies that decision to each published arena mode before looking up model data, importing hulls or numbering aliases. Both Duel rules use the same Q4 map declaration. A powerduel string matches both names under the original substring test.

Staged Release 38E49DBC7F38 and game module 5ADC11B51DA1 matched the linked build. Native RBSP fixtures passed, including CTF case sensitivity and both Duel rules. Synthetic Vulkan FFA conversion excluded a missing notfree child and emitted three solid brushes with aliases 1-test and 2-test at (90, 9, 17) and (-90, 9, 17). With Team enabled on the same input the converter diagnosed mode-specific collision at entity 2 instead of exporting incorrect permanent hulls.

The scene converter merges world hulls statically. Conditional placements need a mode-aware collision and child activation owner before one output can serve incompatible rules. Check the same placement in both modes with a blocked hull trace, alias lookup and client join. No live match credit.

### W8 Campaign Force crystals

Raven 85f5846 code/game/g_items.cpp:111–181 and d71d53e code/game/g_items.cpp:114–184 share the Add_Ammo2 and Pickup_Ammo Force path, retained in OpenJK. A positive authored count overrides item quantity. Below 100 a crystal can reach 125. From 100 onward each adds 25 up to 200. BG_CanItemBeGrabbed rejects a subsequent full-pool touch. A pickup reaching 200 still succeeds because Pickup_Ammo ignores the capped return from Add_Ammo2.

The original Shadowtrooper implementation in ebad55ba2 handled player charge. Player and NPC now share the positive grant calculation. An explicit actor forcePower wins. Jedi and Academy jetpack troops start from 100 when unset, ordinary NPCs from zero. Gated campaign target grants complete through the existing item owner, without player notifications on the NPC path. Arena callers, ordinary health, armor and MP pickup messages are unchanged. NPC conventional ammunition, extra weapon slots, saber handoff and specialized shields remain separate.

The Release combat policy fixture passed quantity override, threshold, saturation and overflow boundaries. For W9 use a flagged item with an NPC activator. Check that repeated target chains consume only accepted crystals, the local player keeps its own charge, and save/load retains the recipient pool.

### W8 Campaign smoke

The native converter now resolves the single vertex-colored stage in shaders/effects.shader before importing these campaign sprites. Outcast smoke uses gfx/misc/steam with additive blending. Academy volumetric/droid_smoke uses gfx/misc/black_smoke with source alpha and maps to gfx/effects/black_smoke. Additional directives, transforms, duplicate shader definitions and incompatible blends cannot be flattened through this path. Both arena catalogs retain their previous selections. The native emitter approximates the distribution of individual launch delays over the authored 120 ms interval.

The retail entity inventory contains one placement in Artus Detention, three in Artus Mine, five in Doom Shields, eight in T1 Fatal and two in T2 Rogue. Release native RBSP fixtures passed both aliases, wrong blend rejection, unsupported scrolling and absent shader checks. Full Artus Mine conversion stopped at the unrelated security camera 255 link check. T1 Fatal stopped during Academy scene preparation. Neither is counted as a live check.

Staged Vulkan client 5BFFDCF88E7D with linked game module BD110A698643 exported minimal RBSPs using both retail archives in the isolated charge-light profile. Native printEffects resolved both declarations. Outcast emitted additive 0.8–1.2 s sprites, Academy alpha 0.8–2.5 s sprites. The other full scenes stopped on kejim_light sky emission (Artus Detention), antenna GE192 (Doom Shields) and rocky_ruins/screen5 (T2 Rogue). This verifies effect conversion and declaration loading only. Inspect visible emission and repeat timing after those map dependencies resolve.

### W8 Arena mine flight

Raven JK2MP 85f5846 and JK3MP d71d53e, game/g_weapon.c CreateLaserTrap and TrapThink (2010–2070 and 2433–2492), g_main.c G_RunThink and g_object.c G_RunObject (179–252 and 90–163). These ET_GENERAL mines have no physicsObject flag. TrapThink first runs at 50 ms. G_RunObject replaces the requested repeat with FRAMETIME even on a stationary tick. OpenJK codemp retains the call order.

The authority sweeps from the raw muzzle toward the snapped trajectory base plus unsnapped throw velocity and fixed gravity. It tests Academy push triggers before empty-flight drag. A delayed tick schedules from actual service time. Match pause shifts the clock. The SDK hook leaves ordinary physics and projectile presentation in place. No save or network fields added.

The combat policy fixture checks first, repeat, late and inactive deadlines. Pending W9 checks include paused flight, trigger edges, first client snapshot and late joins. Mounted contact and damage require separate review.

### W8 Arena mine contact

Raven JK2MP 85f5846 and JK3MP d71d53e, game/g_object.c G_RunObject (258–325 and 169–240), g_active.c DoImpact (187 and 217), g_weapon.c touchLaserTrap, laserTrapThink and laserTrapStick (1897–2007 and 2258–2429). Apply impact before touch. Use post-trigger trDelta with the quarter-gravity adjustment, unit mass, direction to the victim and water at its upper bounds. Academy starts easyBreakBrush true. Both releases reserve the higher damage gate for slot zero. OpenJK codemp/game/g_active.c instead protects all client slots. JKX follows the releases. Native pushability and rest state gate impulses to non-client bodies. Damage uses the existing unarmored arena crush declaration.

Flying mines cannot take damage. Stick retains the sweep endpoint, activation and shot eligibility. Both arenas poll a point ray from the mount every 100 ms after one second and delay a trip by 50 ms. Outcast alternate is timed and cannot be shot. Academy alternate arms its proximity check after two seconds. Campaign mines retain their offset and thick beam.

Release compilation and openq4-jk2-combat-policy-test passed for material, slot, water, angle, trigger and alternate timing boundaries. W9 still needs actual damage delivery, mount collision, late-join beam, pause and alternate trap regressions. Shot-triggered blast scaling and other object producers remain separate checks.

### W8 Campaign NPC ammunition

Raven JK2SP 85f5846 and JK3SP d71d53e, game/bg_misc.cpp BG_CanItemBeGrabbed, g_items.cpp Pickup_Ammo, Add_Ammo2 and Pickup_Weapon, NPC_spawn.cpp NPC_SetWeapons, Q3_Interface.cpp Q3_SetWeapon, NPC_combat.cpp WeaponThink and bg_pmove.cpp PM_Weapon. OpenJK retains the distinction between an owned weapon, an active weapon and a shared reserve. Both items.dat tables give a pistol or blaster ten rounds and the remaining supported long guns fifty.

UseTargetGive calls PickupTargetItem after the existing actor filters. A full pool rejects duplicates but permits a new weapon. Loose explosive ammo also gives ownership. A loose ammo count overrides quantity, while weapon count applies only on drops. An armed recipient keeps the gun, attachment and timers. An unarmed recipient must successfully equip before spending the item. Existing actor spawn arguments carry the ownership mask and pool counts through saves. Team equipment starts with 100 and supported scripted blaster replacement sets 999. Full authored multi-weapon initialization, saber handoff and special armor remain separate.

AttackRanged charges the active campaign pool once before the accepted salvo. Outcast replenishes below ten. Academy tests the primary then alternate cost. Native firing requests are the refill boundary. Cinematic direct fire bypasses PM_Weapon. Mounted and player-controlled requests receive no autonomous refill. The MP command and inventory path is unchanged.

Release and openq4-jk2-combat-policy-test passed with duplicate, cap, drop, explosive, charging, refill-order and command ownership assertions. W9 must check armed and unarmed grants, duplicate retry after spending, scripted shots, save continuity and attachment retention in both campaigns.

### W8 Unavailable speaker voices

Academy MP d71d53e codemp/game/g_target.c SP_target_speaker and Use_Target_Speaker force flag 8 for a custom alias and activate BSET_USE before the client resolves EV_GENERAL_SOUND. OpenJK retains that ordering. An unknown voice could previously remove the entire receiver at conversion. ExportSpeakerNoise now retains the diagnostic and a silent cue. WriteSpeaker emits the original target name and converted callback. Event_Activate runs it before Noise attempts playback. Ordinary samples and Outcast aliases retain their existing handling.

Q3VolumeTest TestSilentSpeaker checks a synthetic unrecognized alias after a valid voice, flags 4 to 12, receiver identity, callback and absence of substitute audio. The Release client and dedicated builds and native RBSP fixture passed. The fixture checks serialization. Live use remains pending. The remaining Academy MP dependency belongs to replicated NPC client info and the roster converter. Provide the NPC basic, combat, extra and Jedi banks, then activate the same alias with two distinct NPC models and verify remote listeners resolve the activator and receive one use callback.

### W8 Arena detpack contacts

Raven JK2MP 85f5846 and JK3MP d71d53e. Compare g_weapon.c drop_charge (2306 and 2744), charge_stick, DetPackBlow, DetPackPain and DetPackDie, g_main.c (2035 and 3878) and g_items.c G_RunItem (2111 and 3196). Despite its scheduled G_RunObject, a detpack is ET_GENERAL with physicsObject. Unlike a trip mine it moves on every item tick. Both use a two-unit half extent for the detpack, a 300-unit launch speed and fixed trajectory gravity. The frame sweep links first. A due object update may touch before the original sweep checks no-drop contents and G_BounceItem. The latter uses zero physicsBounce before charge_stick. JKX keeps native clip queries, brush binding, rest placement, pause shifts and terminal snapshots. MP packs keep one health from launch. No campaign or wire fields changed.

A remote request consumes the owner's planted bit even if no pack survived. A shot disables further damage before replacing the pending deadline with a 50–100 ms delay. An ordinary mount expires after 30 seconds. Both releases overwrite a short pending deadline on landing. JKX keeps Sil's later OpenJK correction so a primed airborne pack still goes off. Direct Academy damage applies to stationary breakables. The shared 100-point declaration uses a scale of two for MP splash at the charge origin. The native eight-unit blast offset remains for other projectiles.

Check with the combat policy fixture and the live packs, death-packs and charge-guard scenarios. W9 must also compare a blocked throw into no-drop contents, a due update on the same frame, an attached brush, pause, remote landing and a late observer. Other G_RunObject producers still depend on saber drops, server limbs, Jedi Master and Holocron.

### W8 Siege detpack cleanup

The server handles team withdrawal before Q4's no-damage Kill skips Killed. In both multiplayer titles, an active player leaving for spectator or changing ordinary teams primes the owned packs. Academy Siege switches between playing sides instead consume the planted flag and retire active owned detpacks without damage. Spectate re-entry observes the cleared flag. SP keeps its independent activation and ownership path.

Raven Academy d71d53e g_combat.c:2395 and Outcast 85f5846 player_die call BlowDetpacks. OpenJK b319c52f adds MOD_TEAM_CHANGE and RemoveDetpacks. See [weapon evidence](jkx-weapon-source-inventory.md#w8-siege-detpack-cleanup). The W9 live check needs two owners, a side switch and spectator withdrawal, including a primed charge and a trip mine.

### W8 Weapon shooter target lifetime

Academy SP d71d53e code/game/g_weapon.cpp misc_weapon_shooter_aim samples the first G_Find result every 100 ms. On loss it clears enemy, keeps pos1 for thermal targeting and stops scheduling. The pinned codemp/game/g_misc.c SP_misc_weapon_shooter has its spawn body disabled. Academy MP follows the later OpenJK restoration. Outcast blaster points use a different class.

[WriteShooterAim](../../src/tools/q3converter/Q3Shooters.inl "WriteShooterAim") leaves campaign info_null timing and difficulty exclusions to the marker itself. [Event_Aim](../../src/game/jkx/entity/WeaponShooter.cpp "jkxWeaponShooter::Event_Aim") prefers the lowest authored BSP slot among live matches and discards the old static hint on acquisition. Missing live matches can seed a direction from a converter hint once. Only live targets keep the timer running. Untagged ties retain native slot order.

The four-variant Q3BspTest marker fixture and JK2CombatPolicyTest ordering cases passed. W9 should observe a temporary target at 100 and 200 ms, then the next live match or no callback after removal. Specialist map weapons remain partial pending A6/A8.

### W8 Campaign battery recipients

Outcast 85f5846 code/game/g_items.cpp:207 and Academy d71d53e code/game/g_items.cpp:210 select count or item quantity. FinishSpawningItem sets the authored battery to its definition quantity in both releases. OpenJK retains both operations. The MP target paths have no campaign battery grant.

[PickupTargetItem](../../src/game/jkx/ai/NPC.cpp "jkxNPC::PickupTargetItem") and [GiveToPlayer](../../src/game/Item.cpp "idItem::GiveToPlayer") resolve the loose amount through BatteryPickupQuantity. An eligible NPC starts empty and stores the accepted charge on its own actor. BatteryTransfer rejects a full pool and caps partial fills at 2500. Overflow is lost, while the separate Gonk path keeps its reserve. Only a successful NPC grant runs the pickup targets. Generic saber handoff and special mechanical shields remain separate dependencies.

CampaignInventoryTest covers empty, nearly full, full and count override cases. W9 needs a synthetic flagged battery, an eligible recipient, a repeat at capacity and a Gonk exclusion in each campaign.

### W8 Arena object impact owner

[ObjectContactMP](../../src/game/jkx/mp/ObjectContact.h "ObjectContactMP") moves the shared G_RunObject damage and knockback calculation out of the mine implementation. The two MP callers preserve trace eligibility and supply the moving entity, post-trigger velocity and local gravity. The change retains their material, slot-zero, water, ownership and hit-response rules. Both campaigns use their separate DoObjectImpact path. Compare blocked and unobstructed sweeps in the W9 batch.

### W8 Settled arena thermals

Both MP thermalThinkStandard callbacks run G_RunObject after G_RunMissile (Outcast 85f5846 g_weapon.c:1716, Academy d71d53e g_weapon.c:1934). OpenJK retains the stationary restart. For ordinary flight the evaluated positions already agree. Only a settled primary needs the extra sweep. The SP proximity think and the alternate impact grenade keep their existing paths.

[Think](../../src/game/jkx/weapon/ThermalProjectile.cpp "jkxThermalProjectile::Think") stays active when the server particle sleeps. [CheckSupportMP](../../src/game/jkx/weapon/ThermalProjectile.cpp "jkxThermalProjectile::CheckSupportMP") sweeps the actual clip hull from rest with previous-frame time and 800 trajectory gravity. Level gravity selects the 100-unit zero-gravity lift, trigger response, drag and slope behavior. An unobstructed downward step hands the new velocity back to particle physics. Blocked movement uses ObjectContactMP and the half rebound for this secondary contact. Particle angular setters are inert, so the server tracks free spin in the visual quaternion. Unbound particle snapshots have no rotation field. Remote spin phase is unverified and the wire layout is unchanged.

JK2CombatPolicyTest covers variant, stationary, alternate and clock gates and the two travel directions. W9 should remove a platform under a resting primary, compare zero-gravity lift and blocked rebound through warning, and verify that a client observes one explosion.

### W8 Outcast fragment flight

Outcast MP 85f5846 g_combat.c LimbThink feeds G_RunMissile into G_RunObject. A clean step or ordinary rebound has no second displacement. A stationary stop restarts gravity from the previous frame. [RunObjectJK2](../../src/game/jkx/jk2mp/LimbFlight.h "limbFlight_t::RunObjectJK2") retains the existing sweep body verbatim. Launch retains the original lifetime draw before the spin draws. Rest calculates the same earlier expiry for the client to schedule. Academy MP still uses ex-physics. The SP titles retain their own actor fragment paths.

The extraction changes no damage or network behavior. Release compilation and source comparison cover the split. W9 should compare an ordinary bounce, a stopped part and a transfer between arenas.

### W8 Authoritative Outcast limb contacts

Raven 85f5846 g_combat.c:1777,1897, g_missile.c:565, g_object.c:167–268 and g_active.c:194–277 govern this path. After a stationary missile stop, G_SetOrigin has cleared its launch velocity. Only a blocked second trace can hit, including a zero fraction on a damageable brush. A part with unassigned mass uses one. At gravity 800 the quarter-gravity adjustment cannot reach the damage gate. At full alignment, dry glass reaches it at 2000 and ordinary solids at 4000. The water, dot and client-zero gates still apply.

[LaunchJK2MP](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::LaunchJK2MP") creates one non-networked server entity for an accepted Outcast MP sever. Its own arena and pause-adjusted deadlines survive respawn of the actor. [LimbThinkJK2MP](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::LimbThinkJK2MP") applies ObjectContactMP from the second impact point only. The client can calculate contact but has no damage callback. Academy MP uses separate ex-physics. Neither campaign enters this branch.

SaberSweepTest and JK2CombatPolicyTest passed, including residual contact fractions, material boundaries and water. W9 needs a damageable solid under a stopped part with client display off and on, plus pause and transfer checks. Late join still needs in-flight state beyond the original sever event.

### W8 Galak armor grants

Both SP Touch_Item paths admit Galak under their normal NPC gates. Pickup_Armor caps STAT_ARMOR at maximum health. The converted Outcast mech has 1,000 health and its generator restores only 500. UseTargetGive now credits the actual shield, including while exposed. Only NPC_BSGM_Default's timed recharge checks room to expand the hull. A pickup neither repairs a broken generator nor resets an existing deadline. Academy's equivalent grant applies to the actual mech class. This does not establish a separate Academy mech profile. Arena grants have a separate caller.

CheckGalakSaberDamage covers clipping, full rejection, depletion during pending recharge and a broken generator. W9 still needs an eligible target grant followed by save and restore while exposed. The focused policy executable passed. Live restoration remains pending.

Remaining target_give dependency for the inventory owner. NPCAmmoPickup and EquipPickupWeapon currently handle gun and ammunition grants. Outcast Pickup_Weapon initializes blade data on first ownership and equips an unarmed NPC. Academy BG_CanItemBeGrabbed accepts another saber and Touch_Item still rejects it during the pickup delay. Check an armed recipient, an unarmed one and a repeated named hilt grant against the actual saber controller and attachment, including rejection before any targets fire. Keep the suspended cinematic display separate.

### W8 Outcast fragment baseline

Raven's G2_MODEL_PART has a separate trajectory and removal deadline. JKX previously sent the original impulse again when a peer joined during the victim's death. The server now resolves the current proxy by spawn ID and arena. The JK2MP initial reliable event carries five bytes of body state plus 118 bytes only for a surviving part. Rotation and linear motion have separate clocks. A rebound updates translation without restarting spin. The body survives expiry, including expiry between event receipt and the matching death snapshot. A resumed part never replays the hand impact. Live sever events remain 29 bytes and Academy retains its existing path.

Release compilation, fresh diagnostics, SaberSweepTest and JK2CombatPolicyTest passed. Fixtures check event size boundaries, duplicate rejection, expiry and delayed display. W9 still needs actual reliable round trips in flight, at rest and after expiry. This player-bound baseline cannot supply a detached model after respawn or disconnect. The independent piece needs the original mesh, frozen pose and appearance from the outgoing life. Check targeted replay on arena transfer separately.

### W8 Outcast fragment visibility

Correction to the previous baseline. Raven 85f5846 g_combat.c:1897–1968 sends G2_MODEL_PART with an owner slot. cg_ents.c:510–549,628–670 requires a dead owner and a model to duplicate for a new part. cg_players.c:4206 restores the living owner. A viewer who already has a copy can keep it until expiry. A fresh viewer after respawn, disconnect or removal cannot recreate that part from a corpse or the next life. OpenJK codemp cg_ents.c:1022–1069 retains the death gate. Both SP titles have independent actor pieces.

Outcast [initial state](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::WriteInitialLimbMP") now requires the surviving same-arena proxy. Only the complete 123-byte baseline is admitted. A delivery that expires while awaiting death can still show the observed cut. This supersedes the five-byte fresh-join fallback. Q4 instance clear discards the old client deliveries before another admission for that life. Join and repopulation replay only to the affected viewer, with local projection for a listen server. No Academy or live sever payload changes.

The registered Outcast motion rule covers LimbThink, G_RunObject and G_BounceObject. Server authority, the stationary restart, second trace, impact and remaining lifetime are implemented. Q4 provides native sweeps and arena delivery. This is source coverage. SaberSweepTest and JK2CombatPolicyTest passed. W9 must still observe flight, rest, expiry, respawn, disconnect, duplicate suppression and spectator transfer with a live server.

### W8 Discarded arena hilts

Outcast 85f5846 w_saber.c:1658–1741 and Academy d71d53e w_saber.c:5806–5905 create a temporary missile after a throw loses its owner. [InterruptSaberThrow](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::InterruptSaberThrow") hands the current state to [MakeDeadSaber](../../src/game/jkx/mp/DeadSaber.cpp "jkxDeadSaber::MakeDeadSaber") once. The server sweeps every frame, then checks the 100 ms object timer and strict four-second expiry. The launch samples the inherited delta 50 ms ahead before gravity. The missile has 12 rebounds at 0.65. The residual pass uses 0.5 and calls ObjectContactMP only for Outcast. Touch resets pitch without an extra sound. Both titles use the same three retail bounce samples.

This is separate from SP LooseSaber, the recoverable Academy hilt and the Jedi Master mode object. The latter two remain dependencies for the trajectory comparison. OpenJK's later 20-unit spawn retry is absent in the pinned Academy source. Missile block and deflection on actor contact remain open. Check a wall bounce followed by a floor stop, loss of support, pause, owner slot reuse and remote removal in W9. Release build, SaberSweepTest, JK2CombatPolicyTest and all twelve archive tests passed. Native conversion exported the three samples from Outcast.

### W8 Discarded hilt defense

JK2MP 85f5846 and JK3MP d71d53e route MakeDeadSaber through G_MissileImpact. The body trace uses WP_SaberCanBlock with zero thrown strength. Unlike an active thrown blade this missile gets no wider facing cone. Academy defaults to a 0.3 forward dot at rank three and Outcast uses 0.05. [RunMissile](../../src/game/jkx/mp/DeadSaberMotion.h "deadSaberMotion_t::RunMissile") checks sky and ordinary or force-field bounces before player defense, even when the last bounce was spent.

[BlockDeadSaber](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::BlockDeadSaber") uses the held guard, the existing clash event and the existing eight-bit guard move. Rising or retreating lowers defense once. Effective one absorbs, two redirects around view forward and zero or three reflect about the incoming direction with narrower spread. No damage, new owner, renewed lifetime or bounce decrement. Academy heavy-only shields and private-duel exclusion require their respective target and mode flags. Recoverable blades and mode objects remain separate.

Compile-time ItemMotion checks cover spent bounces, force fields and rank penalties. W9 needs a live block on each title, verifying the reflected velocity, reaction, cooldown, unchanged spin and remote hilt expiration.

### W8 Instant health pickups

Raven JK2SP 85f5846 and JK3SP d71d53e in game/g_items.cpp distinguish instant medpacs from carried bacta. FinishSpawningItem overrides ammunition and battery counts, leaving health alone. Pickup_Health applies signed nonzero count or the definition quantity, capped at maximum. Academy BG_CanItemBeGrabbed additionally rejects active Rage. OpenJK 260c59c2 retains both gates. Both game/g_items.c arena implementations also test the base item quantity for overheal. The supported arena medpac is 25 even if a map sets count to 5 or 100. Arena Rage still requires the active power state, independent of rank.

[ReadCampaignKeys](../../src/tools/q3converter/Q3CampaignInventory.inl "ReadCampaignKeys") resolves the loose model and sound. [WriteCampaignPickup](../../src/tools/q3converter/Q3CampaignKey.inl "WriteCampaignPickup") lowers the authored aliases, signed override, team and skill restrictions, suspension and visibility. An incoming target name alone leaves the pickup visible. [Spawn](../../src/game/Item.cpp "idItem::Spawn") uses the title-specific imported box for the trigger and native floor collision. Direct use and ordinary touch now apply the same campaign gates as Use_Target_Give. Visible medpacs no longer give health to a relay activator. Invisible ones reveal on first activation. BSET_USE script dispatch on item activation still needs a script binding.

[GiveItem](../../src/game/Player.cpp "idPlayer::GiveItem@1") and the NPC recipient share the gaze eligibility check and the [signed quantity](../../src/game/jkx/entity/HealthPickup.h "HealthPickupAmount") used by [arena pickups](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::PickupArenaItem"). Generic healing, armor and portable bacta are independent. Native inventory and BSP fixtures passed for overrides, caps, flags, team isolation, aliases and bounds. W9 should retry a rejected Academy grant after Rage, check 50 + 7, full-health refusal, direct use and one outgoing activation in both campaigns. Existing maps require reconversion for new loose placements. No campaign map was rebaked.

### W8 Academy arena hurt callbacks

Academy d71d53e codemp/game/g_trigger.c hurt_use and OpenJK set the credit owner before G_ActivateBehavior(BSET_USE), then toggle linkage. Outcast 85f5846 has the same activator and linkage operations without BSET_USE. [ReadAcademyScenery](../../src/tools/q3converter/Q3Convert.cpp "ReadAcademyScenery") admits usescript on arena hurt brushes only when flag 2 installs the handler. [WriteVolumes](../../src/tools/q3converter/Q3VolumeMap.inl "WriteVolumes") binds the qualified callback and numeric parameters directly to the volume. There is no independent runner entity.

[Event_Toggle](../../src/game/Trigger.cpp "idTrigger_Hurt::Event_Toggle") shares the receiver script path with both campaigns. The server schedules it on the volume before changing collision. Touching the brush applies damage alone. The SP targetname requirement is unchanged. Academy arena NPC disposal and rider handling still require server NPC and vehicle owners. Exercise a toggle from a player, then an ordinary entity, checking fall credit, one script invocation per activation, no client duplicate, and no callback from touch.

Release compilation, the native volume fixture, and the combat policy fixture passed. The volume fixture supplies callbacks for both flag states and both arena titles. Only Academy's toggleable brush receives a callback. Live execution remains pending.

### W8 Lightning spark collision

Academy SP rain and the MP huge lightning trigger share ExportLightningGraph. The earlier shader-only template check lost both usePhysics flags from effects/env/small_explode.efx. ReadRunnerGraph now validates the ordered stages while reading the two particle counts and impact parameters. RunnerImpact passes the authored restitution to native BSE. Collision and drawing stay client-side, independent of the authoritative strike trace.

The Release RBSP suite passed. tools/tests/jkx_storm_media.py converted an isolated storm fixture with the installed Academy archives using staged Vulkan client 49E43EA49C77. The generated BSE graph has 16–20 and 6 sparks with bounce 0.2 each. Burst and steam have no impact block. This checks generated data. Visual collision, exact rotation decay and arbitrary custom graphs remain unverified.

### W8 Campaign saber pickups

Both pins use Pickup_Weapon to grant WP_SABER before ammo. The native converter now emits an independent campaign_saber for unassigned weapon_saber entities, with the original pickup sound and model, translated bounds, one-unit floor clearance, flags and target aliases. The existing Academy suspended player display stays with scenery. Direct touch and target_give reach idItem::Pickup. Both campaigns grant the weapon even at the Force cap. A placed item contributes the weapon quantity (50), while a dropped item supplies its count.

Academy d71d53e g_items.cpp 232–270 and 309–330 gives the configured pair for player. Otherwise a solo pickup, two-handed replacement or owned two-handed primary selects the right hand and removes the left. The other branch selects the second slot. See [hilt ownership](jkx-saber-source-inventory.md#w8-campaign-hilt-ownership). Outcast 85f5846 initializes the first weapon independently. JKX uses the existing weapon lifecycle.

Release RBSP and combat policy suites passed. Two isolated native Vulkan conversions with retail assets and a synthetic named pickup produced title-qualified hilt models and pickup cues. Both maps retained t118, the 32 by 32 by 24 hull and a raised origin. Only Academy carried single_2 and the green override. Client 8BD5C17D2416 and module 1AE4E9059D0F matched the linked build. Live collection, saving across replacement and the configured world model for custom player pickups still need verification. Generic NPC recipients still require an equipped saber owner and a live attachment path. Check unarmed and armed recipients independently in the weapons campaign.

### W8 World dependency ledger

At the W8 review, 394 of 446 registered outcomes are implemented. The 15 inactive outcomes stay separate. The following 37 active outcomes retain their existing scores (30 partial, 4 missing, 3 blocked). A row identifies the producer or check still required. A missing fixture alone does not establish a blocked implementation. Keys below omit the `world.` prefix.

| Variants | Outcomes | Remaining owner and acceptance check |
|---|---|---|
| All four | effects.presentation | Native runner importer and BSE. Compare dustfall and fire at two frame rates against Raven’s per-frame rotation decay. Verify the evolving angle, not just the initial orientation. Stock MP path registration alone does not cover every envelope. |
| Both SP | target-give.rule | A1 inventory and NPC equipment. Grant to an unarmed NPC and an armed NPC, inspect actual hilt attachment, weapon switch and reserve after save/load. Retain the release restriction on switching an armed NPC. |
| Both MP | object-trajectory.rule | Private duel session owner. Compare an outside player with each participant on loose hilt impact. Academy also needs a shielded NPC or vehicle to check the immunity branch. |
| JK2MP | emplacement.mount | Outcast MP asset and Jedi Master rules owners. Verify a valid mounted rig and compare ordinary entry against a Jedi Master carrying the world saber. |
| JK2MP | damage-box.rule | Walker owner. Attach the damage boxes to a driven walker, forward a limb hit once, then tear down all boxes on exit. |
| Both MP | holocron.rule | MP mode and replicated player possession. Test touch, acquired power, carrier death, drop and return in the actual Holocron mode. Keep dormant Academy source distinct from OpenJK registration. |
| JK3SP | fighter-flyby.rule | Asset and mover owners. The separate test fighter lacks models/test/mikeg/tie_fighter.md3 and an authored mover. Check think before movement independently of Byss tracks. |
| JK3SP | breakable-model.rule | Creature and crane owners. Qualify T3 Stamp against the mutant Rancor hull at the authored here marker. Verify crush, release and interruption with the actual victim. |
| JK3SP | loose-object.rule | Cinematic camera and creature victim owners. Check Matrix camera timing and severed limb release during a Rancor hold. Distinguish hand contact from thrown saber hits. |
| JK3SP | map-turret.rule, spotlight.rule, weather.rule, welder.rule | Asset conversion. Academy lacks the Nar Shaddaa cannon rig, spotlight and cone effect, bhaze cloud image and welder media. Exercise barrel and flash joints, cone detection, cloud scroll and local weld damage when the corresponding dependencies exist. |
| Both JK3 | submap.rule | World collision and native submap import. Mixed child filters need runtime hull activation. Enter the same child under included and excluded skill or game modes and check both visible geometry and collision. |
| JK3SP, JK3MP | weapon-shooter.rule | A6 and A8 non-player weapon execution. Fire each specialist profile from a map point without a player or NPC inventory. Verify projectile, damage and target expiry. |
| JK3MP | ceiling-turret.track, map-turret.rule, skeletal-turret.rule | MP NPC and vehicle target owners. Compare eligible actors and walkers against ordinary clients. Test the later OpenJK temporary spectator exclusion separately once a session clock exists. |
| JK3MP | door-passability.rule, hull-clearance.rule, speaker.rule | MP NPC owner. Exercise inactive door masters and secondary targets, a blocked investigation goal against BODY and BOTCLIP, and an NPC activator with a replicated voice bank. |
| JK3MP | hurt-trigger.rule | MP NPC and ship owners. Check NPC disposal and occupied ship destruction after the ordinary player use callback. |
| JK3MP | jump-pad.launch | MP jetpack movement. Replay the same pad with ordinary, floating and jetpack movement. Compare launch acceptance and velocity. |
| JK3MP | escape-trigger.rule | MP single-player rules. Check survivor and activator awards (+100 and +500), timeout and no survivors without introducing campaign state into arena matches. |
| JK3MP | hyperspace.rule, ship-boundary.rule | MP pilot and fighter movement. Check paired marker-relative transfer at 3 of 4 seconds, unpiloted destruction and steering for twice the authored travel time. |
| JK3MP | rotating.rule, use-trace.rule, vacuum.rule | MP vehicle controller and radar. Check a closing course versus near miss, boarding and walker resupply, and open versus hidden riders in the same vacuum volume. |

### W9 Runtime pack admission

The first staged Pit rail run reported unknown classes for both movers, the lane and both tracks. The 101-member archive omitted 28 authored definitions and materials/laser.mtr. The Meson pack now declares all 29 inputs. tools/tests/mod_module.py reproduced the missing members before the change and passed on the 130-member archive. The Release RBSP and policy fixtures passed. The staged PK4 SHA-256 begins AA84FEC26909, the client E5233614DFF5 and the module CE35413F952C. All matched their build outputs.

The installed Pit map takes precedence over a same-name writable profile overlay. The rail fixture uses a unique profile-only map name and copies the original compiled geometry and navigation unchanged for the duration of the test. The pinned g_rail.cpp stores the cell rate as float and truncates travel time before adding one update, yielding 2124 ms here. Neither gameplay timing nor authored maps changed.

### W9 Academy MP use readiness

Raven d71d53e codemp/game/g_utils.c TryUse checks weaponTime with exceptions for BOTH_BUTTON_HOLD and BOTH_CONSOLE1. OpenJK retains those exceptions. In the dedicated Pit fixture a stationary saber user had no active action but rvWeapon::IsReady returned false. The Academy gate now checks saber activity, weapon change and reload independently of first-person presentation. The JK2MP gate and both snapshot formats stay unchanged.

In codemp/game/g_target.c target_relay_use, wait=-1 means one use. A running script retains its owner. Otherwise Raven frees the relay after FRAMETIME. JKX services deferred events after command movement, allowing a second activation at 112 ms before the 100 ms removal ran. FireRelay retires the callback immediately in both cases and keeps the original removal schedule. The dedicated regression in tools/tests/jkx_world_arena.py checks the resulting hidden item releases against the timestamps of three held-button attempts.

### W9 live qualification

These are recorded runs on the staged development build, separate from verification against the frozen baseline. Automated clients used isolated profiles, muted Vulkan and the existing Pit geometry.

* SP at 232386c9a, DLL CE35413F952C. The two campaign entity variants passed jkx_world_targets (delay, automatic trigger, timer, counter, random selection, scoring and grants), jkx_activation, jkx_doors, jkx_usable, jkx_world_movers, jkx_spawn_admission and jkx_campaign_triggers. The last fixture used saber_return_portal. The saved counter restored at nine with one event pending, decremented to eight as in uninterrupted play and stayed there through a further 2.5 seconds. The Academy rail fixture admitted the side lane under the central lock and launched the central bridge once upon release.
* jkx_world_restore saved two moving platforms and two airborne E-11 drops together. For both title overrides, continuous and restored play at 2.240 s agreed on lift height 145.619736, drop position x 746.112183 and z 79.667191 and velocity x 48 and z -195.199997. At 3.152 s the lift reached 160 and the drop had stopped at z -16.75. Both lifts returned to 112. These mixed-entity tests do not establish campaign transition coverage.
* MP at caea91edc, linked and staged DLL 9FD4C2B57220B0F81733A3FCD50320186DE8725254847A33223FEC5F8DB6764F. The jkx_world_arena dedicated server accepted Outcast uses at 9248, 9360 and 9472 ms. Armor rose from 25 to 26 to 27. Academy uses at 9952, 10064 and 10176 ms yielded a single grant at 10064 and armor 26. The first activation exposed the pickup. Only Outcast released it again. Each late client applied source 902 with the final original clock (9.47 or 10.18 seconds). Restart restored source 901 and 25 armor on both clients. No client issued an authoritative pickup or remap. These runs exercise ordinary FFA forwarding. Team filters, random selection and Siege require separate checks.

The follow-up jkx_trains run at caea91edc confirmed delayed train and beam departures, terminal positions, two departure activations and a -18 degree bank for both campaigns. The fixture specifies yaw zero because Cmd_Spawn_f otherwise faces the viewer. This result excludes the optional fighter binding.

### W9 intake comparison

Matching the exact responsibility, variant and outcome IDs at 02cb93445 against caea91edc gives 52 → 394 implemented out of 446. All 52 previously implemented outcomes remain implemented. No World outcome IDs were added or removed. Of the 342 gains, 251 were missing and 91 partial at intake. Twelve further outcomes became inactive. Those do not earn implementation credit. The [W8 ledger](#w8-world-dependency-ledger) tracks the 37 active gaps.

| Variant | Intake | W9 | Gain | Partial | Missing | Blocked | Inactive |
|---|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 29 | 117 | 88 | 2 | 0 | 0 | 5 |
| JK2MP | 5 | 67 | 62 | 3 | 1 | 1 | 0 |
| JK3SP | 11 | 122 | 111 | 11 | 0 | 0 | 8 |
| JK3MP | 7 | 88 | 81 | 14 | 3 | 2 | 2 |

### W7 jetpack follow-up

The W8 ledger recorded jump-pad.launch as waiting for MP jetpack movement. A7 now supplies that producer. Academy MP runs JetpackMoveJK3MP inside native PM_NORMAL, so testing only the native movement type admitted active packs at every receiver.

Raven d71d53e8 and OpenJK BG_TouchJumpPad accept both jetpack and floating movement. The client predicts this path even on a LINEAR brush. The server trigger_push_touch linear path rejects both kinds of flight, while Use_target_push accepts a floating Grip victim and rejects active jetpacks. Preserve dead and frozen handling, ordinary pad launches and both SP paths. The shared PushClient checks player state and the Academy predicate owns the receiver exceptions.

F9PushTest.inl covers ordinary, floating and jetpack admission and the client versus server split. The live follow-up is to compare launch velocity on the same three receivers with an active pack and a lifted player. This supersedes the earlier missing movement producer, without claiming a live pad test.

### W8 specialist shooters

Academy SP d71d53e8 g_weapon.cpp misc_weapon_shooter_fire supplies a client without an NPC. FireWeapon dispatches AT-ST main and side shots, emplaced and TIE rounds, rapid concussion and its repeater alternate, Jawa, Tusken, Scepter, melee and baton. Shared walker shot selection and presentation retain the operator skill and title. The map point supplies its own aim. Converter media collection now handles standalone mounted shots independently of occupied chairs.

Academy MP d71d53e8 g_misc.c disables SP_misc_weapon_shooter. OpenJK enables it. G_ClientForShooter clears the temporary player state, while the entity retains the map origin. WP_FireMelee and WP_FireStunBaton use that zeroed player origin and view height. Ranged attacks use the emitter. WP_FireEmplaced returns without an emplacedIndex. This is fork behavior, with no shipped arena point shooter to qualify. The MP mapping covers supported on-foot profiles. A hypothetical custom Siege class-zero heavy melee flag needs a separately authored case.

The SP Noghri primary reads NPC currentAim unconditionally in the release and OpenJK. A point has no NPC. The source supplies no legal aim value, so the existing failed-shot diagnostic identifies the profile. Staff and Noghri alternate contacts require the actor animation event, which a point cannot produce. Recheck if the source actor contract changes. This supersedes the shared A6/A8 dependency in the W8 ledger.

The Vulkan Yavin1b probe in tools/tests/jkx_point_weapons.py activated 13 isolated emitters on medium difficulty. Native entities included main, side and rocket walker shots, emplaced rounds, a repeater grenade and Jawa and Tusken bolts. The Scepter dispatch trace and expected Noghri warning were present. This checks launches, not impact damage. No authored maps changed.

### Q6 mounted panel alpha

The original chair skins in Outcast and Academy decode to the same
1024 × 512 RGBA pixels. The two titles store them as TGA and PNG
respectively. Both use the same redline scroll input. The mounted
glow path checks the source header for an explicit eight-bit alpha
channel before sampling. Decoding a JPEG, palette or RGB image into
an RGBA buffer cannot satisfy this check. Existing inverse-alpha
sampling, phase order and script-controlled material clocks remain
unchanged.

### Q6 generated projector masks

The installed lighting fit runs after scene export. Each declaration
keeps its own light name, placement, depth ramp and shader parameters.
For repeated XY masks, the first matching output in declaration order
owns the image. A digest finds candidates and the converter compares
the image bytes before removing a duplicate. Surface lights and fixtures
use independent sets. The loose exporter still writes one pair per
projector for subsequent editing.

### Q6 ceiling turrets and static placements

The SP title export reads `models/map_objects/imp_mine/turret_canon.glm`
and `turret_cannon.gla` before selecting a BSP. The map writer points
the normal ceiling gun at that binding. Outcast uses its existing
`base_ceiling_turret` mesh with separate 24 Hz default and 20 Hz mounted
idle clips. The wreck needs a switchable glow material on the retail
`turret_damage.md3` geometry. Startup, ping, movement, shutdown and the
fire sample from the blaster muzzle effect resolve through the title
sound bank. The NS gun keeps its own pose and muzzle. The turbo gun
keeps its own attack and movement. Loose conversion and MP retain scene
ownership. No combat timing, damage or targeting decisions changed.

For static scenery, the native placed-model exporter checks the winning
retail member, animation inventory, remaps, scale and baked rotation.
An eligible placement references the title LWO directly. A breakable
requesting automatic animation still receives its one-frame count when
the source is static. A distinct transform or animated mesh retains its
own conversion. The independent export comparison reverses known path
changes in memory for verification only. It checks mesh tags, normals,
material declarations, source records and the full map digest.

### Q6 mounted gun assets

The SP campaign exporter resolves the chair from
`models/map_objects/imp_mine/turret_chair.glm` in each title. Academy
also resolves `models/map_objects/hoth/eweb_model.glm` with its own GLA,
damaged skin and cannon pivot. The installed entity keys and point
shooter projectile refer to these title products. The BSP still selects
the entity, ammo, position, restrictions and callbacks. Loose exports
keep their independent names. The MP chair and portable E-Web retain
their separate clips, damaged surface, muzzle tags and bolt settings.

The tracked Outcast model and mounted gun share their mesh, animated
skin and three firing frames at 12 Hz. The static idle remains at 1 Hz
and the mounted idle at 20 Hz. `jk2-turret-chair` supplies the default
rig for standalone use and only the distinct idle when the title already
owns the rig. The catalog checks all three default model files.

The MP turret mapping also covers `idGameLocal::ExplosionDamage`.
The refreshed dependency list omitted the template reference to
`Max`. The source and clangd definition still resolve the one-unit
query lower bound to `src/idlib/math/Math.h`. No damage logic changed.

### Q6 title effect banks

Before any SP scene is selected, the installed title exports the
destruction bank against its already bound 32 debris slots. The child
uses the parent PK3 tables, model extents and published image and sound
records. A scene may reuse the bank only with the same archive views,
title and namespace and no mods. It still checks breakable eligibility,
optional damaged model siblings and the source entity for each
`def_chunks` cue. Arena and loose conversion retain separate owners.

Academy SP exports both breath graphs from the original miscellaneous
effects. The scene checks brush contents before selecting the underwater
graph. The two worldspawn keys remain independent of rain, snow,
lightning and slime. Neither Outcast nor multiplayer requests this SP
bank. See [effect graph contracts](jkx-presentation-source-inventory.md#q6-title-effect-graphs).

The same mappings include two earlier converter edits. In
`WriteMap` (`db55ec200`), the runner frame flag controls
`shader_frames`. In `ArenaAnnouncements` (`6927e9b7f`), the title selects
the protocol or Mothma cues through `InterfaceCue`. Neither changes
which actors can trigger a breakable or which title owns the debris.

### Q6 scenery material planning

Outcast's Bespin scow engine draws an opaque lit base, an unmasked
replacement pulse and an additive highlight. The replacement covers the
first pass completely. The native planner keeps the two waveforms in
order without relighting the pulse. The material fixture checks pass
count, blend, frequency, phase and the absence of generated specular.
This does not qualify masked or translucent overlays.

### Q6 scenery reflections and highlights

The Rift and Korriban crystal shells use a single additive environment
stage. Their nonopaque, unlightmapped shaders do not request the extra
glow pass used by the colored shells. Preserve the reflected image
(including Rift's distinct `env_crystal_2`), additive blend and absence
of depth writes through the existing native cube writer. A depth-writing
shell is outside this rule.

Hoth's `turret_top` skin omits the lighting directives on its opaque
base. Its second stage explicitly supplies a lightingSpecular detail
image. Use the existing native textured highlight for a plain self-named
model base and that blend. Keep lightmapped world materials separate.
The material fixture checks the positive and negative forms and the
emitted stages. Native light interactions retain the existing difference
from Raven's vertex highlight calculation.

### Q6 scenery model ownership

The native planner visits winning `models/map_objects/*.md3` members
without consulting BSP placements. It reads the original mesh, resolves
shader definitions and implicit images, and attaches frame, reflection
and mounted glow inputs after shared image keys are final. One-frame
props use LWO. Animated models retain the retail MD3 frame and tag data.
The existing reader and writer validate the geometry. A setup product
keeps the existing retail hierarchy, including Academy's title prefix.

A scene may reuse a binding only with compatible source root, title,
transform, remaps, format and playback scale. Static poses, animation
variants and scene-derived geometry retain their own execution paths.
The planner records unsupported material operations against the model,
shader and source line. Those models remain load jobs pending native
material support. A required binding still has to pass strict export.
No installation recipe rewrites a model path.

### Q6 debris model ownership

The W8 arena binding in `c83d77ff3` records each original surface and
its converted material before applying remaps. Both MP titles keep the
scene's remap scope and the per-surface `RecordModelRemaps` calls.
`ExportStaticMd3` declines the installed shortcut whenever that scope
contains remaps. Tagged view weapons still open their own shader library.

The setup worker indexes shaders once for identity-pose MD3s from a
single title and archive order. Reopening the same library for each mesh
exhausted Academy's reference budget at `models/chunks/rock/rock1_2.md3`.
The shared index stays charged to the mesh memory limit and closes before
the GLM pickup pass. No work or memory limit changed. The title owns the
mesh and material. The scene owns the breakable's choices, sounds and
effects. The metal-bank swap still occurs at gameplay selection.

### W8 sprite rotation

Raven 85f5846 and d71d53e8, CParticle update in the SP FxPrimitives headers and arena FxPrimitives implementations, advance the visible sprite by frame milliseconds times 0.01 times rotationDelta. Academy MP alone decays the rate by a factor of 1 − 0.0007 times the frame milliseconds **after** the step. The corresponding OpenJK Academy MP update retains this order. The near distances are 16 for campaign, 12 for Outcast MP and 4 for Academy MP.

The native converter preserves the initial rotation and writes the signed rate range separately for imported sprites. No extra tokens are emitted at zero rate. Native BSE samples once per particle and accumulates the offset separately from the authored rotation envelope. A second view cannot advance the same timestamp twice. Behind-camera and near tests govern the update only. Native drawing, attachment, collision and lifetime stay with BSE. The optional culled-loop service skip can delay the clock. Existing exports need regeneration to receive the new fields.

The Release BSE math fixture covers negative spin, unequal steps, paused and repeated timestamps, near and behind checks, and post-step damping. The RBSP test checks mode-specific output across all four variants. A Vulkan jkx_storm_media run with installed Academy content emitted −3 to 3 for chunks/dustFall and −4 to 4 for env/small_fire, both at 16 units without damping. This verifies import and timing independently. No per-pixel comparison or claim about unrelated graph envelopes follows from this test.

### W8 NPC saber grants

Both SP releases (Outcast 85f5846 g_items.cpp 264–281 and Academy d71d53e8 g_items.cpp 232–266, 309–331) grant WP_SABER and ammo but switch only from WP_NONE. Academy also processes typed repeat grants. OpenJK Academy later forces an immediate switch. JKX follows the release decision for both campaigns. A named grant and a permitted touch share PickupTargetItem. The arena ownership path is unchanged.

Ordinary recipients keep their weapons bitset and Force pool. Equipping while empty reuses the attachment builder and disables ranged fire until removal. A Jedi also clears obsolete sweep samples and updates the controller. Academy shares the player pickup color routine, including the first parse's random draw. A second eligible hilt uses the left joint. Remaining limitations are rigs lacking a compatible joint and infantry without Jedi tactics. Neither a grant nor a model creates a new combat controller.

On matching staged Vulkan DLL D1A2258CCBAC, tools/tests/jkx_npc_grant.py gave an E-11 carrier the saber bit (mask 10) and 50 Force ammo while leaving e11 active. The unarmed Kejim Post Reborn received one right hilt and reached 125 energy. The Yavin1b Jedi equipped single_1 and then single_3, purple and orange, offhand index 8 and 150 energy. Reload preserved these fields and the remaining target counts of 18 and 17. Repeated relay activations never granted the same item again. Both campaign disarm regressions passed on that DLL. The first fixture used transient console snippets and failed to reload the console compilation unit. All scripted readers now stay in the fixture file until shutdown.

### W9 world caller review

Source review at `19ab639eb` covers the converter, native particle lifetime and arena event dispatch. These call edges have different owners.

- In `841db4777`, `ShooterFlags` moved to Q3ShooterMedia.inl. Light switches, lasers, navigation markers, Ghoul models, speakers and target music still accept a missing flag field as zero and reject fractional, negative or out-of-range values. These receivers share validation with point shooters. Their activation rules remain independent.
- In both arenas, `idWorldspawn::ClientReceiveEvent` consumes reflected missile speed before shader remaps (`737328e29`). The 96-bit event checks the world, projectile slot, speed and ordering. The 72-bit shader branch retains its own instance, index and time checks. Teleporter callers acquire no projectile policy.
- At BSE_SegmentRuntime.cpp, `rvSegment::UpdateGenericParticles` still checks the end time before timeout and removes stopped nonpersistent particles. The source retains `GetFlags() & PTFLAG_PERSIST` even where clangd omits references inside the conditional. Sprite spin (`e04beaeb5`) changes the particle angle without transferring lifetime ownership to JKX.

The call tree and behavior review includes the corresponding reverse callers within each variant. Keep the existing sharing decisions. Dependency indexing alone supplies no new gameplay evidence.

The smoke-puff presentation target also reaches rvSpriteParticle::Render. The W8 spin branch requires a nonzero rate or accumulated angle. The ordinary puff supplies neither, preserving its rotation envelope and quad path.

### W9 silent point weapons

Academy d71d53e8, code/game/Q3_Interface.cpp WPTable and g_weapon.cpp FireWeapon and misc_weapon_shooter_fire, accepts WP_TURRET, WP_SABER, WP_NONE and NULL. OpenJK retains the distinction between recognizing a name and producing a projectile. The SP callback still schedules the next think under flag 2. JKX previously reported these as invalid, ending the repeat. A recognized silent request now reaches the normal repeat and cancellation path. Unknown names still warn. An omitted weapon retains the blaster default. Neither MP path nor Outcast SP gains a shooter profile.

Check ShooterFollowupTest and jkx_point_weapons.py for recognized names, mode isolation, repeat spacing and cancellation. The 11 surveyed Academy campaign placements use conventional weapons. The custom Noghri primary still requires NPC aim data that the zeroed shooter client lacks. Keep the explicit diagnostic and the partial outcome.

### W9 sprite curves

Raven 85f5846 and d71d53e8, CParticle::UpdateAlpha and UpdateSize in the SP and arena FxPrimitives sources, apply one parameter mode to the start weight. OpenJK retains the interpolation order. Nonlinear holds the start until the sampled breakpoint. Clamp reaches the end at the breakpoint. Linear averages with either of those modes but multiplies the cosine wave. No flags hold the starting sample even when an end is present. Random scales size weight before interpolation and alpha after clamping. In env/small_fire the first flame should retain 75% of starting alpha and complete 75% of its size change at half life. The former straight lines produced 50% for each.

The native converter now emits independent size and alpha parameters for sprite graphs and storm impacts. Native linear envelopes remain valid without directives. BSE samples each parameter at spawn and keys optional random modulation to the particle and presentation time. Repeat views at one timestamp see the same modulation. The visible quad, blend, sound and physics owners are unchanged. Existing converted effects require regeneration. These checks cover supported particles and leave the larger graph inventory partial.

Three Artus Mine placements use black_smoke. The Outcast campaign catalog now routes this single alpha layer through the existing shader resolver. The additive smoke entry and Academy droid smoke retain their previous indices. No new mapping is assumed for black_smoke2.

The isolated native conversion probe in tools/tests/jkx_storm_media.py exercises Academy fire, falling dust and all four storm layers. With --outcast-base it also checks Outcast black smoke and Bespin dust. Both archive sets passed with the staged Vulkan client. A separate Pit2 probe spawned the resulting Academy fire, dust and weather impact declarations, each at a 200 ms interval. With caps requested at 30 and then 60 FPS, bseLog showed seven plays each at the first checkpoint and sixteen cumulative at the second. This proves native parsing and recurring playback. It does not measure rendered angles, actual frame cadence or per-pixel equivalence. The shipping maps were not regenerated.

On the same Release build (game DLL SHA-256 FEBB6DC7033235B629AD68F66CE18B397C6E865DB9B6C4DD5292CB44F85FA42F), the Yavin1b point probe passed the existing 13 profiles. The extra WP_TURRET requested a 100 ms delay. Six activations at 22112 through 22672 ms were each 112 ms apart, with no emission and no further activation during the 600 ms cancellation window. BSE particle math, native RBSP, saber sweep, combat policy and Raven text fixtures passed.

Remaining effect work belongs to the graph importer and particle emitter. Check per-particle material choice against the present per-pulse choice and verify layer distribution and culling. In particular, Outcast env/impact_dust needs a cylindrical distribution with radial axes. Academy volumetric/steam_jet needs a mixed sprite and tail graph, and env/spout needs absolute velocity. A registered runner name alone does not establish presentation coverage.

### Private duel object contacts

Both arenas now consult [pair authority](jkx-modes-source-inventory.md#private-duel-authority) before discarded saber guard reactions and unrelated missile impacts. Academy shield flags and live third-party contacts remain separate checks.

## R4 match data

[R4 team notices](jkx-network-source-inventory.md#team-notices) revisits world.target-print. Keep both local campaign paths. In multiplayer an observer never acquires the followed team. Check a temporary death view and a team switch separately. The converter already maps every authored Academy target key.

## R5 mounted correction

Raven JK2MP bg_pmove.c 4280 releases a fixed gun on backward input. Academy bg_pmove.c 10078 also tests a drop beyond 32 units, as does EWebThink in g_items.c 1789–1811. OpenJK retains those distinctions. Both arena gun paths and Academy E-Web now release local command ownership during replay and validate the reciprocal link after snapshot installation. See [R5 rider command routing](jkx-network-source-inventory.md#r5-rider-command-routing). Check stale removal, reused slots, rejected exits and the exact drop boundary separately from damage.

### R2 teleport brush activation

The [R2 client prediction review](jkx-network-source-inventory.md#r2-predicted-trigger-visibility) distinguishes presence in the received snapshot from permission to transfer. In Academy MP a target can enable an inactive trigger without replacing its brush. Outcast MP ignores bit 128. Both campaigns retain the inactive receiver check, destination selection order and saved spawn arguments.

### G1 media list parsing

Both arena and campaign effect imports consume [ordered media values](jkx-systems-source-inventory.md#g1-spawn-fields-and-property-lists). Stage capacities and playback decisions are unchanged. Score lookups use only the first value.

See [G2 campaign rebound clock](jkx-systems-source-inventory.md#g2-campaign-rebound-clock) for moving drops, gravity changes and the saved limb contact interval.

See [G0 arena world settings](jkx-systems-source-inventory.md#g0-arena-world-settings) for worldspawn defaults and unchanged campaign and instance paths.

See [G2 campaign segment sampling](jkx-systems-source-inventory.md#g2-campaign-segment-sampling) for item flight, thermal Force redirection and native trajectory consumers.

The native particle retains the stationary contact pose through the remainder of the arena grenade fuse. See [G2 impact time and remote rest](jkx-systems-source-inventory.md#g2-impact-time-and-remote-rest).

The turret retains its damage multiplier, disruption and destruction sequence. See [campaign weapon credit](jkx-systems-source-inventory.md#g4-ceiling-turret-credit).

See [campaign object sampling](jkx-systems-source-inventory.md#g2-campaign-objects-and-observer-dependency) for thrown-model gravity, ceiling stops and launch clocks.

Map initialization rechecks retained arena identities in slot order before entity creation. See [R0 admission](jkx-network-source-inventory.md#r0-reconnect-and-retained-names).

Arena gravity and fall decisions consume only movement history for the current instance. See [R2 arena command ownership](jkx-network-source-inventory.md#r2-arena-command-ownership).

### R5 stationary input

Mounted input requires a live reciprocal attachment in both arena titles. Academy's deployed gun also checks for another seat taking control during its independent tick. See [R5 stationary command ownership](jkx-network-source-inventory.md#r5-stationary-command-ownership).

### G0 arena metadata

[Source order](jkx-systems-source-inventory.md#g0-arena-source-order) follows the source title at conversion. The worldspawn still decides active gameplay identity.

### G0 team display

Team locations retain the existing player and instance filters. The [Outcast warmup](jkx-systems-source-inventory.md#g0-arena-warmup-team-labels-and-rotation) changes only the match status section of the shared HUD.

### R5 occupancy and held attack

[Mounted input review](jkx-network-source-inventory.md#r5-mounted-input-qualification) traces world.emplacement and world.eweb-use. A fade skips the player command but leaves the separate deployable thinker running. Only its fire input changes.

### R5 Outcast weapon-time gate

85f5846 g_weapon.c emplaced_gun_realuse checks positive weaponTime. On the dedicated server JKX traced a valid gun three times at distance 47.76 with approach 0.94 and no cooldown, but rvWeapon::IsReady also required a visible first-person model. Retain the attack deadline and active move checks in SaberBusy, pending switch, lowering and reload. Academy still tests the hand instead. Both variants route through Event_Use after their own TryUse ordering. [Fixed-gun handoff results](jkx-network-source-inventory.md#fixed-gun-handoff-results).

### V9 exceptional flight

Only Academy arena conversion emits world_flight for trigger_hyperspace and trigger_shipboundary. Preserve entry and exit aliases and boundary traveltime. BSP fixtures check all four variants. See [vehicle evidence](jkx-vehicle-source-inventory.md#v9-exceptional-flight).

### D6 special FFA rules

The native converter now emits dedicated relic pickups separately from the ordinary item list. Filter at map spawn and use Q4 item physics for carried-item releases. Check blocked drops, authored floor clearance, and Academy's missing-start fallback on an FFA map. See [mode decisions and pending live checks](jkx-modes-source-inventory.md#d6-special-ffa-rules).

### H2 client weather zones and cleared styles

The server-only weather finding above omitted the independent Academy arena client parse. [H2 scene and visibility](jkx-presentation-source-inventory.md#h2-scene-and-visibility) follows the renderer bounds through both clients. Multiplayer retains raw local bounds. Campaign collision padding is unchanged. The retained light importer now accepts explicitly empty world RGB presets consistently with the runtime style sampler.

## X0 item feedback

- `world.use-trace` — Academy TryUse keeps the successful dispenser timer local to the thrower. Server contact tries players before nearby damaged Academy walkers, checks origin reach and instance, then caps repair at maximum health. Check a full mount and a damaged mount with the same pack.

## X1 effect scheduling

InitBBrush uses packed light in both campaign g_breakable.cpp paths and Academy MP g_mover.c. Outcast MP keeps InitMover only. WriteMoverLight binds at the breakable origin. SP removes the bound light when Event_DieGo retires its owner. Academy MP keeps the marker and hides the light after 50 ms, with a client shutdown on receipt of the broken flag. Check a late join and the intact brush. The unrotated render midpoint for sound is independent of that light. Existing maps retain clip-center fallback until reconversion.

## X1 runner geometry

For `presentation.effect-electricity/rule`, `presentation.effect-light/rule` and `presentation.effect-tail/rule` in both titles and modes, the native runner converter exports step spacing, independent light endpoints and signed moving tails. See [particle geometry](jkx-presentation-source-inventory.md#x1-particle-geometry). Regenerate affected effect declarations for existing conversions. No map lighting, navigation or collision rebuild is required. Check a moving attachment across a bounce and a light whose sprite leaves the view.

## X1 point weapon repeats

**world.weapon-shooter**. Trace JKX 006fbf595 and 381540506 through WriteShooters, Spawn, Event_Aim, Event_Use and [Event_Fire](../../src/game/jkx/entity/WeaponShooter.cpp "jkxWeaponShooter::Event_Fire"). The Academy d71d53e8 campaign and OpenJK code/game/g_weapon.cpp both call FireWeapon before scheduling another think independently of its result. An unsupported profile previously left JKX in its aim loop. Now a repeating attempt cancels aim, consumes its normal delay and owns the toggle even without a missile. Stop and restart diagnose the next failed activation once. A removed shooter still exits before posting. The native saved event keeps its chosen deadline.

Keep the 100 ms campaign target sample, first target in BSP order, relative direction, retained last position and 500 ms default. OpenJK codemp/game/g_misc.c uses a fixed interval and stopping retains the callback identity. Neither Outcast release has this temporary client. The SP Noghri weapon reads NPC currentAim without a valid NPC on this source type in both d71d53e8 and OpenJK. Keep the explicit failure and never synthesize an aim stat or a staff contact. Compare the three rejected uses in [the Yavin probe](../../tools/tests/jkx_point_weapons.py) and the [qualification record](jkx-sourcemap-qualification.md#x1-projectile-checks).

## X3 Holocron lifecycle

The old [world finding](#implementation-world-holocron) predates D6 (93cd67ad2).
Outcast 85f5846 game/g_misc.c and OpenJK 260c59c2 codemp/game/g_misc.c agree
on the active lifecycle. Academy d71d53e8 asserts at SP_misc_holocron and
omits the active thinker. JK3MP follows maintained OpenJK here. Both SP
campaigns have separate permanent inventory grants.

The converter retains arena_relic. InhibitEntitySpawn filters the ruleset and
saber-only powers. [Spawn](../../src/game/jkx/mp/ArenaRelic.cpp "jkxArenaRelic::Spawn")
traces the eight-unit hull to its home. Pickup delegates the rank mask to
[the D6 owner](jkx-modes-source-inventory.md#d6-special-ffa-rules).
Git and resolver callers confirm MultiplayerGame releases carriers on death,
spectating and disconnect. JKX decides whether to eject or reset. Native
Q4 moves the loose item and presents its replicated pose.

[Think](../../src/game/jkx/mp/ArenaRelic.cpp "jkxArenaRelic::Think") now
returns a living carrier's items home during the fatal fall fade. A normal
kill still ejects them with signed horizontal and upward kicks. A replacement
updates just one five-second denial per player, keyed by entity lifetime and
shifted during match pause. The prior per-item denial could lock out several
items or forget a previous carrier. Only loose items return after 30 seconds.
Native frame cadence replaces the 50 ms thinker. D6RelicTest checks death,
fade, replacement and deadline boundaries. Live carrier transitions still
need a staged Holocron arena.

### X7 arena debris declarations

Academy MP breakable brushes and rotating machinery use the same chunk bank. The native effect parser stops after the first declaration in each unique file. The previous grouped export registered glass but left rock and other effects unavailable. ExportRotorEffects and RotorGraph now emit one file per graph and bind numbered choices to the keys consumed by MiscModelExplosion. Existing effect timing, material resolution, damage and actor dispatch stay with their prior owners. The five Siege return bindings remain independent. Korriban generated 18 chunk graphs and five return graphs. No SP or Outcast dispatch changed.

The CTF1 export also exposes six unbound projected surface lights for later environmental presentation review. Q3Map.cpp emits three bindings each to q3_mover_19 and q3_mover_135 while the active platform entities use q3_plat_19 and q3_plat_135. Check the bound mover name against the generated entity set and the projected light transform during travel. The lift and objective checks do not qualify this lighting path.

## X10 mounted weapon control

Academy MP g_turret.c and g_turret_G2.c share the radius, team and visibility gates. ArenaTurret now treats NPCs and vehicles as clients using authored session teams. Hoth may replace a nearer infantry target with a walker, then accept a still nearer infantry target. G2 prioritizes clients over damageable brushes and waits 3000 or 500 ms respectively before rescanning. The NPC's equipped DEMP can disrupt it. OpenJK's temporary spectator rejection uses the native Siege wave wait at acquisition and retention. Check all three target classes, crouched eye heights, sight loss and queued respawns in a connected arena.

Outcast MP TryUse can succeed after the duel update. As in PM_Weapon, the reciprocal command drops the gun before a same-tick shot by a duelist or Jedi Master. The native importer still needs the unavailable Outcast chair GLM and MP animation dependency to verify the authored mount. Academy campaign turret range and PVS use Raven's actor origin, independently of the acquisition eye trace. The campaign importer still lacks Academy's Nar Shaddaa cannon rig. Compare against an archive supplying the missing models before claiming presentation coverage.

## X10 flight and recovery

V9 (446aba2cb) already emitted marker references and exact flight brush volumes. Release d71d53e8 and OpenJK g_trigger.c distinguish general direct touches from the piloted fighter scan. The server validates links, tests the oriented hull, refreshes the boundary for two seconds and scans at 100 ms after the first 500 ms. Match pause shifts both deadlines. Empty or damaged craft are destroyed. Force heading toward the named marker for twice travel time. Hyperspace freezes the clock during alignment, transfers once at 3000 of 4000 ms in the marker frame and carries the bound pilot with the hull. Check rotated markers, occupied exits and pause across transfer. Nonfighters take native motion corrections.

The separate JK3SP TieFighterThink is not the paired-shot use callback. g_main.cpp checks an ET_MOVER model string despite g_breakable.cpp commenting out its think assignment. The asset and mover owners need models/test/mikeg/tie_fighter.md3 and an authored mover to check pre-movement bank and fire. Do not substitute the playable ship.

## X11 scene and visibility

The X11.1 scene pass follows W8's producer and content boundaries.

- **Academy storm commands**. Jedi-Academy d71d53e8 and OpenJK code/game/g_fx.cpp create the cloud, wind, rain, snow and legacy puff commands at spawn. g_misc.cpp adds the weather-zone bounds. Outcast 85f5846 has rain and snow in code/game/g_fx.cpp. No further game-side CS_WORLD_FX writer appeared in either release or OpenJK. Academy's renderer has no matching puff cloud consumer. The missing cloud layer texture is independent of working rain, wind and scripted storm timing.
- **Media gate**. A case-insensitive search of Academy assets0 through assets3 found neither gfx/world/bhaze, models/map_objects/imp_mine/spotlight.md3 nor effects/env/light_cone.efx. The rocket trooper cone has a different identity. Q3WeatherMedia and Q3SignalMedia own resolution. Supply verified source dependencies and compare both shader flag paths, the rotating beam and target2 trace against a reference before closing. Keep the existing behavior and diagnostics.
- **Submap gate**. ExpandSubmaps rejects a parent needing different permanent hulls across skills or arena modes. Runtime collision and world geometry owners must support switching a child as a unit before the converter can publish mixed-filter submaps. Verify one included and one excluded skill and both FFA and Team against identical geometry and collision probes. The original Arena registration is inactive. The OpenJK path remains explicitly separate. Keep W8's nested offset and spawn-order limits.
- **Four-way mover execution**. The former Academy-specific AttachBrushModel helper moved from jk3mp/BrushDamage.h to entity/BrushModel.h. PeriodicMover and SiegeBrush retain their own damage policies. The shared spawn path binds one secondary model, including on hidden clip-only movers, and presentation checks visibility. The native converter now exports model2 independently from asteroid or breakable effects. See [scene evidence](jkx-presentation-source-inventory.md#x11-scene-and-visibility).

## X11 breakage and ambience

Raven 85f5846 and d71d53e8 and OpenJK separate runner scheduling from rendering. See also [breakage and ambience](jkx-presentation-source-inventory.md#x11-breakage-and-ambience).

- FxScheduler chooses a shader when creating each particle. The previous runner export picked a whole material combination per activation. BSE now keeps a birth index and adjacent material surfaces under the same emitter, lifetime, culling and draw order traversal. Absolute gravity projects world down into the effect basis. Native gravity scale remains available for existing content. Heterogeneous emitter models and unconverted graphs remain with the graph importer. Test regeneration with grate, smoke, fire and sparks, including a rotated emitter. Regenerate declarations and runner keys together.
- Academy LimbThink on a Rancor-held owner schedules removal one frame later without a sight alert or settled lifetime draw. Check a captive severance before and after reload. Ordinary limbs, held speeder strikes, thrown cuts and arena physics remain distinct.
- T3 Stamp's two breakable switches route the crane to the authored beast and location. The existing CampaignBeast export includes the mutant hull and turn and cinematic clips. Retain the 35 translated callbacks. Check the crane hit and miss branches and restoration when that map is staged.
- Academy arena SP_target_speaker resolves actor banks through BindSpeakerVoice and the existing server-side sample event. No extra client-info field is required. Check an NPC activating *confuse1, a non-client activator and Duel instance isolation.
- Both SP_misc_model_welder implementations need the moving flash joint and authored media. Academy retains the 1000 ms initial, 100 ms restart and 200 ms repeat schedule. No matching welder files were found in Academy assets0 through assets3. The machinery importer needs the actual rig, sound and EFX before a moving-joint and damage check can pass.

## X12 trajectories and triggers

Review of G_RunObject, G_CheckInSolid, G_ExpandPointToBBox, hurt_touch, SP_func_rotating, CG_DrawRadar and space_touch. This extends the arena vehicle and shield paths from 206c6d803 and 43dff63c1.

- `world.object-trajectory` Discarded hilts use the existing private duel rejection before active guard handling. Academy additionally checks live Mark and Sentry shields before that guard and scatters about shield facing. Compare each stance and the same contact in an Outcast duel.
- `world.hull-clearance` Event_BeginJK3MP checks solidity before scripts. Campaign and Academy arena investigations share waist-height expansion without BODY, with BOTCLIP and a 512-unit floor trace. Check blocked expansion against the combat fallback and an unsupported drop.
- `world.hurt-trigger` Academy arena NPCs and hulls process brush contacts even without normal movement touches. Retain Siege ownership, immediate NPC and vehicle falling damage, human fade and activator credit. Check stationary, thrown, occupied and opposite-team contacts.
- `world.rotating` Academy arena flag 2 rotors warn mounted observers by collision radius. Sample native trajectories against straight vehicle projection at 500 ms intervals through 4500 ms. Compare positional alarm cadence, near edge, projected miss and on-foot suppression.
- `world.vacuum` Academy enclosed seats clear active suffocation on contact before origin containment. UpdateSpace repeats the cabin check. Compare an exposed pilot and a bound passenger, including boarding during suffocation and leaving the volume.

Source review only. See the [qualification record](jkx-sourcemap-qualification.md#x12-trajectories-and-triggers) for checks.

### Q6 rigid weapon pickups

`world.racks.sp.w5` retains the retail `GunRackAddItem` placement,
rotation, quantities and suspended collision setup reviewed in
`50fb3ed55`. Both campaigns can bind the three rack weapons before
scene export. The player E-11 and Kejim rack now request
`models/jk2/weapons2/blaster_r/blaster_w.lwo`. The item exporter
selects the winning blaster, heavy repeater and Merr-Sonn world GLMs
from each title's PK3s. The installed model is reused only for the
same retail base and title without mods or active remaps. Loose
campaign output checks an existing rigid mesh against a fresh
serialization and keeps that earlier file out of rollback.

`world.skeletal-model.sp.w8` retains the scaled MD5 mesh and native
model declaration from `e0be81cba` for placed `misc_model_ghoul`
entities. Only the inventory caller requests an unscaled rigid LWO
and requires the embedded default skeleton. Equipped weapons still
use their animated world models. Q1 moved the output namespace into
command context in `ba2bb07a0`. The Academy scenery condition in
`PrepareRack` is unchanged. Neither review changes multiplayer dispatch.

The previous player and rack E-11 LWOs match the new pickup in
PNTS, all three VMAP chunks, POLS and PTAG. TAGS and SURF now name
the one pickup material. This checks asset identity only. Live shelf
pickup and equipped animation remain part of grouped qualification.

### Q6 scene image consumers

[Scene effect image review](jkx-presentation-source-inventory.md#q6-scene-effect-images)
covers emplacement and E-Web effects, flyby explosions, runners and
clouds. The converter keeps generated rain masks and vegetation material
identities. The three Yavin sprite stages now use the extensionless
paths of their verified retail TGAs. Neither map placement nor weather
timing changes.

### Q6 fixed beam input

Both lit scene preparation paths call `PrepareCampaignRunners`. The
Kejim chamber branch verifies the actual image named in the material
before emitting the beam and halo. Missing inputs still defer the
effect. Authored aim, trace range and 200 ms delay remain unchanged.
The [campaign effect review](jkx-presentation-source-inventory.md#q6-campaign-effect-bundles)
covers the corresponding image publishers. The packed Kejim Post map
matched the previous SHA-256 and retained both named entities.

Resolver follow-up remains pending for the legacy whole-function
`PrepareCampaignRunners` targets in `world.shield-station.sp.1`,
`world.ammo-station.sp.1`, `world.toggle-wall.sp.w8`,
`npc.creature-profile.sp.n14b` and `npc.trooper-profile.sp.n10d`.
The mixed branch lookup relocated the smaller targets but did not
return the enclosing function. A dedicated whole-function request
timed out after 720 seconds. Rebind the individual station, wall,
creature and infantry decisions with the warm resolver before
accepting their fingerprints. Preserve the existing evidence.
The indirect check also reported the prior `LinkCampaignRunner`
extraction in `world.level-defaults.sp.worldscript`. This image change
does not qualify that extraction or the other unrelated findings.

### Q6 scripted effect ownership

For `world.effects.sp.1`, `world.effects.sp.2`, `world.effects.mp.w8`
and `world.effects.mp.w8media`, follow the scene's prepared runner list
from `Q3LitScene.inl` through `ExportMapEquipment` and the map writer.
Both receive the same source entity IDs. `ScriptOwnsRunner` now applies
the existing map writer decision to graph collection before looking up
the effect. A scripted SP receiver exports its own effects. An ordinary
runner still requests the generic media, even if another instance of
the same graph has a scripted receiver. Arena runners bypass the check.

In `world.map-turret.sp.w6` and `world.map-turret.mp.w6` the equipment
pass supplies that list without altering turret model selection, weapon
requests or damage. The new parameter changes the resolver identity
of `ExportRunnerMedia`. Its graph table, activation, replication,
target resolution and SP/MP eligibility flags are unchanged.
The generic spark, tripmine explosion and huge explosion visual bindings
on Post remain separate effect translation gaps. Removing unused graphs
does not supply those missing effects.

The final Q6 install removed five unused generic effect graphs, five
materials and one sound declaration for Post. The remaining 2,215
Outcast map members retained their paths, sizes and ZIP CRCs, including
the map and script. The Kejim Post handler advances from 15 to 16.
Six direct block mappings and six sharing decisions were reviewed
without changing gameplay coverage.

### L6 world helpers

Laser pulse contact and damage (bf8275e1a), thrown object lift, drift and
friction (c891fab05), portal aiming (7b36c6069) and light style sampling
(2c42f6cba) move to common/entity. PortalCamera and the MP shield hit
consume the same aim conversion. Keep the arena trajectory policy distinct
from the shared calculation used by thrown models, sentries and projectiles.
Actor wake timing, portal wait and speed trail spacing have narrower guards
and remain with the dispatchers.

### L6 retained mixed owners

Glass retains MP contact and snapshot methods next to shared fracture
execution (3a624d926, 163f1a4f8, f2aed4ce8). ItemMotion retains the
campaign-only zero-gravity wake and mode-specific bounds and rebound
rules (1d47567e7, 812c9bc98, 71e28842e). Review those narrower methods
before moving either class as a unit.

## Academy map survey

The campaign path binds named ROFF tracks to the affected entity after
collecting receivers. `idEntity::UpdateRoff` now serves movers and the two
breakable prop types. Only a configured Academy SP prop may accept the new
script event. Outcast retains its existing mover entry point. Raven's
activation targets can still run their use behavior when no destination
matches. Academy MP relay receivers without downstream targets remain
addressable. Static models with scalar scale use the scalar override and the
first pose of a multi-frame MD3. Fog binding follows the BSP volume's brush,
including a different fog material on one boundary.

See [script ownership](jkx-mission-source-inventory.md#academy-map-survey)
and [flood evidence](jkx-map-survey.md). Physical sealing, campaign progression
and visual fidelity are independent checks.

Academy MP collision includes solid patches on brushless inline models
(`codemp/qcommon/cm_load.cpp`). The converter keeps the solid patch on its
breakable and requires matching visible material and texture coordinates on
the same model for a hidden collision face. Siege Hoth's shield generator
requires this path. A brushless model without a qualifying solid patch
cannot satisfy a required solid breakable.

## XL220 Retail media gates

Checked effective paths in both installed retail archive sets. Academy has neither gfx/world/bhaze.jpg nor .tga for its two cloud declarations. Q3WeatherMedia needs that input to compare disk and tube. Its rockettrooper/light_cone is distinct from env/light_cone. Q3SignalMedia needs the latter and imp_mine/spotlight.md3 for the flash and target2 trace. Q3Machinery requires cairn/welder.glm and matching audio and effects to check the flash bolt and damage. Turret conversion requires nar_shaddar/turret/turret.glm for the cannon barrel trace. Outcast MP g_weapon.c selects mp/turret_chair.glm, absent in Outcast, instead of its commented imp_mine path. Check admission, control and dismount with the proper chair. Keep title-local dependencies and do not silently substitute unrelated rigs.

### XL240 runner pulses

The retail emitter picks a model per piece, including delayed births. The converted graph now carries its alternatives to BSE. Spray sounds sample their count before choosing a sample on each pulse. A silent pulse does not start a voice. Check probe, rock and spray loops and their attenuation in both titles. Unsupported runner graphs remain open.

### XL260 Classic previews and actor dispatch

The native converter now imports cinematics/tiny_tractor_beam and ships/tractor_beam with the authored nightbeam gradient. Three SP runners on t1_sour and t3_byss use the smaller graph. The SP lengths contract from 486 or 9732 to one over two seconds. Only the Academy server variant requests a 16384-unit solid trace on the client. Locked effects use the attachment axis and free particles retain their birth basis. Non-impact model emitters also need simulation updates. CylinderTraceXL checks caching and mode separation. Check moving attachments, portal boundaries and repeated views live.

### XL270 Classic navigation and creature effects

The Academy sand effect bank now exports the authored animation spray and dive dependencies alongside the existing attack effects, with separate decal, alpha and additive material paths. Check the lower animation frames against the steam, rock and sound graphs. This does not establish general portal, scheduler or emitter parity.

### XL280 Classic saves and runner effects

The source survey found 23 Outcast and 29 Academy directed spark and blue spark runners, plus eight Outcast and three Academy explosion2 placements. ExportRunnerExplosion consumes the graph path. RunnerLine shares the beam stage parser previously named BossLine. Resolve materials at birth, preserve the six sound choices and register the sound bank at the declaration scanner's top level. For full volume the regular radius is 256 except Outcast MP at 80. Less attenuation uses 2048 in Outcast SP and 1280 in Academy SP and has no separate MP branch. Only imported Raven pulses in the sky view receive global unoccluded sound. Normal MP effects keep positional attenuation. Check portal playback, per-piece choices, pressure and remaining graph types separately.

### XL300 Classic confirmation and campaign callbacks

Follow the mission review for delayed registration of linked actor callbacks. Outcast surfOn overrides the hidden bit before the regular skin decision. The walker hatch rule remains separate.

Both retail FxScheduler paths center cylinder spawns along local forward and leave the radial cross products unnormalized. FxTemplate defaults radius and height to one in Outcast and ten in Academy. Across the original 45 and 57 BSPs, impact_dust has 29 and eight runner references respectively. The native catalog also includes large_fast_steam2 and volumetric/byss_air. Check rendered dust, steam, debris and the existing sphere graphs before claiming live coverage.

### XL311 Campaign prompts and movement decisions

Event_SecurityKey sends the Academy center print before a give, including NPC recipients and full inventories. Removal still uses the actor message without printing. The new native SP_INGAME binding and translations passed the staged text check. Verify inventory and prompt ordering in gameplay.

The Academy-only archive check found no cairn/welder.glm, imp_mine/spotlight.md3, env/light_cone.efx, gfx/world/bhaze or test/mikeg/tie_fighter.md3. The first four are present in Outcast. Keep title independence. Q3Machinery needs the welder flash joint, Q3SignalMedia needs a cone and repeated target2 checks, Q3WeatherMedia needs both cloud shapes, and the fighter mover needs the named test model and an authored pre-movement think. These asset dependencies do not grant implementation credit.

### XL320 Classic motion and shared decisions

Event_Link, Event_Activate and Event_Fire retain the existing four-way runner dispatch. Fixed Raven burst ranges skip RNG draws at the BSE consumer. Check delayed debris and impact graphs separately. ArenaAnnouncements adds the Academy transition cue without changing rotating entity selection. Cinematic spawner retries preserve the chosen variant without bypassing hull checks.

### XL330 Classic menus and combat

Map effect runners recognize the authored droidexplosion1 graphs. The converter retains sprite shader time, radial tails, light, sound and shake. Both games passed the native test-droid-explosion fixture with their own retail archives. The fixture checks FX, material and sound outputs in a disposable scene overlay. Verify delayed instances separately.

### XL340 Creation and flight

S_AddLoopSounds and EF_LESS_ATTEN give Academy paired ships and bombers a 1280 to 2530 falloff. Hide stops the loop and Show resumes only on a visible transition. Check breakage while hidden. The separate test/mikeg fighter model remains unavailable. RunnerAudio range does not establish portal and entity channel parity under pressure.

### XL350 Classic controls and trails

RunnerGraph reads authored density and variance ranges, defaulting to 10 and 1. RunnerDeath writes both to the model emitter, whose BSE template retains both ranges through copying and comparison. Verify old single-density declarations and re-exported moving emitters separately. Other graph types remain subject to the existing converter restrictions.

### XL360 Classic load and probe effects

Both SP brush frame clocks now preserve manual shader selection through an outstanding ENDFRAME wait. Map score fallback still strips the campaign prefix and extension. Academy probe effects sample an eight-frame alpha sequence at 3 Hz per birth and preserve vertex tint. Legacy additive sequences retain their RGB envelope. Check a simultaneous pair of deaths and an interrupted looping brush.

### XL370 Campaign saves and arena contacts

RunnerSoundVoices and RunnerVoiceDelay apply authored count and even distribution. A pair spread over 300 ms plays at zero and 150 ms. Preserve ordinary attenuation for separate bomber echoes and separate vehicle shaders. Reconvert and listen for both voices in each campaign. No new map placement or flight control decisions.

### XL380 Host controls and body queue

Campaign score bindings compare parsed intro and loop fields without invoking world targets. Recheck a quoted track pair after reload. Academy MP team colors apply to detached player parts only. Verify a custom tint on an NPC beside the player.

Dependency review for ambient effects and flybys. The installed Academy archives lack both models/map_objects/cairn/welder.glm and models/test/mikeg/tie_fighter.md3 referenced by g_misc.cpp and g_main.cpp. Outcast provides the welder only. The new ring profiles cannot resolve either geometry dependency. Recheck each lookup in the native converter if media changes, then check the welder joint and per-frame fighter pass separately.

### XL390 Video warning and flight replay

RunnerImpactRule and RunPhysics separate ordinary endpoint checks from expensive tracing. Academy MP ordinary usePhysics integrates without contact. Academy ship_explosion2 and dest_destroyed emit independently randomized hull fragments and damp spin per mode. Check delayed births and refresh converted effects. Inverted bounds and unrelated emitter graphs remain unresolved. Raven G_BounceMissile switches reflected shrapnel to gravity. The world speed event now distinguishes equal-speed linear redirects from moving gravity legs, including late arrivals and join replay. Launch and RestoreForceMissileMP resample by spawn and command time without a second fuse. Test unseen bounce and first visibility with matching peers. Terminal impact-only snapshots remain a separate limitation.

### XL400 Campaign setup and shields

Academy SP reads misc/breath and waterbreath from Raven effects. Preserve eight staggered puffs, independent bubbles and absolute axes. Verify a fresh export on land and underwater. JKX bolt effects wait one millisecond before validating the joint. Queue zero-delay portal and bolt particles before sampling, resolve delayed emitter position and use the current bolt at birth for marked templates. Check live portal order, post-start removal and remaining graphs.

### XL401 Arena settings and scripted props

Raven SET_STARTFRAME and SET_ENDFRAME can address a prop without a use callback. ScriptedBreakableFrames keeps the declared MD3 samples for external targets. Check artus_mine/drill frames 0 to 8 and vjun2/reflector1 frames 0 to 6 on all four script_targetname props. Separate gap in ExportMoverModels and MoverModelAttachment for six JO func_train ore_cart.glm attachments. Bind the 22-frame GLA before checking cart_dump2 and G_Animate sample advancement. The yavin_swamp flag 32 train bypasses that path. The t1_rail and taspir2 misc/genrings runner uses two cylinder stages, one to two and two rings with 500 and 1800 cull distances and 250 ms lives. Keep start radii for unflagged endpoints. Native conversion shares a scrolling ring mesh. BSE samples linear alpha endpoints once per particle. Check env/vbolt, rockettrooper/light_cone and LOD separately.

### XL402 Campaign sound and arena options

Both G_Animate paths assign the requested root endpoint and wait for sampled frame plus one. ExportTrainClip and BindTrainRoot retain the moving brush as the only hull and attach an animated child. AdvanceRootFrameSP observes completion at 20 Hz. JO artus_mine t313 calls t314 and t42 on the train, cart_dump2 uses [0,11) then [11,22). Flag 32 consumes one speed draw and drives the glider loop [0,39) independently. Verify mid-task saves, subsequent use and the separate JA Vjun reflector MD3 in grouped play. No MP train change.

Raven RB_SurfaceCylinder budgets depend on distance and view angle. DrawRavenCylinder uses 40 to 8 sides in SP and 32 to 8 in MP. Vjun2 env/vbolt adds its paired lines and eight contracting shells. No impact chain without org2fromTrace or relative follow. Check the scrolling layers in play. Independent projectile heads and the rocket light cone remain open.

### XL403 Campaign options and advanced host

Named campaign AFFECT PLAY_ROFF attaches literal tracks to props and movers in either title, rolls back failed callback dependencies and checks the active campaign before dispatch. Check pipes1 through pipes3 in artus_mine. Both MP readers distinguish operand spelling, accept a single v2 sample and split control bytes per CROFFSystem. Only Academy tries the scripts fallback. Nonmover replication and remote late joins remain open. Silent voice cues retain timed cleanup in both campaigns. Academy FLUSH still requires a live receiver. Academy SP rocket trooper flag 2 enables the patrol scan before ordinary enemy selection and the converted light_cone effect. Reuse native actor light ownership for the hit light at distance minus five with radius clamped to 128–1024. Check scripted interruption, obstruction, death and reload after exporting campaign effects. This does not resolve the independent world spotlight model or other effect graphs.

### XL404 Voice banks and mounted combat

Bowcaster flight retains the enhanced beam and restores the authored shot cylinder and glow in both titles and modes. BindWalkerShotSP selects the AT-ST side shot before pilot handoff in both campaigns. ExportBoltCone and PresentBoltCone preserve independent line stages, scroll and model axes. Native BSE clamps the implicit Outcast millisecond to two, Academy specifies ten. Check moving heads, muzzle handoff and lifetime live.

Academy arena Q3_SetAnimUpper and Q3_SetAnimLower use separate replacement tasks. Earlier reports of absent joins predate 123f41826 and e49d10a2f. BodyClip and WriteTaskAnimation now carry string GET parameters 1 through 16 through direct, paired and named actions. A rejected clip creates no wait. Repeated joins pass native RBSP fixtures. Model-local lookup still needs comparison with Raven animTable for absent clips and live replay.

### XL405 More Video and arena admission

Raven codemp FxScheduler rounds even fixed fractional counts and scales wide ranges with fx_countScale. Academy graphs opt in through ravenAcademyCount and BSE checks mode at playback. Both campaigns and Outcast MP keep their original count rounding. Preserve sound distribution alongside attenuation. Refresh converted declarations before checking delayed portal sounds, vehicle shots, fragments and moving attachments.

### XL406 Driver info and script assignments

Q3Emplaced needs models/map_objects/mp/turret_chair.glm absent in the four Outcast archives. Check arena mount, fire and release with a compatible chair.

Q3Turret needs models/map_objects/nar_shaddar/turret/turret.glm absent in Academy. Check the cannon origin trace and acquisition with the original rig.

The Academy g_main fighter mover references models/test/mikeg/tie_fighter.md3 absent in all four archives. Flyby conversion needs this model for the separate mover and shot check. The shipped map_objects ship is a different asset.

Raven JO 85f5846 and JA d71d53e cg_weapons.cpp AT-ST side primary hits on actors and walls use atst/side_main_impact. BindWalkerShotSP selects that graph in both campaigns. ExportWalkerImpact retains seven stages including the 200-unit light, shake, sound at 1500 and mark at 1750. InitTime now rejects an out-of-range group before scheduling delay and lifetime. Keep Academy arena range exemptions. Other timed and attached effects still require review. Check near and far wall and actor hits with the refreshed bolt-effects output.

### XL407 Classic video and effect visibility

Q3SignalMedia requires the imp_mine spotlight MD3 and env/light_cone.efx absent in the four Academy archives. Check the 2048-unit sweep, socket and target2 threshold against the original media.

Q3Machinery requires models/map_objects/cairn/welder.glm and matching audio and effects. The four Academy archives omit the rig. Check the moving flash joint and damage timing when available.

Outcast MP FxUtil.cpp update precedes FxPrimitives.cpp culling. Its evaluated sprites continue spinning behind the viewer. Outcast MP and both campaigns leave CCylinder visible. Academy codemp/client/fxprimitives.cpp compares the squared distance directly to fx_nearCull (default 16, four units), with separate trace and oriented paths. Academy arena fxtemplate.cpp ignores cullrange, including the mounted mark and thermal rings. Keep campaign range rejection. Retain the enhanced beam. Check camera crossing, fx_nearCull 0/16/64, moving contacts and distant marks on the refreshed effects. Generic attached radius curves remain open.

### XL408 Host controls and arena effects

Academy SP_CreateWind submits constant wind before gusts. Keep the first twelve zones in SP and ten in MP. Neither misc_bsp nor fx_cloudlayer occurs in the 57 surveyed Academy BSPs. Check custom cloud geometry with the missing gfx/world/bhaze image before claiming cloud-layer support.

Apply authored skill and mode filters before registering submap children and recursing. SP uses the final integer spawnflags value. MP also admits Holocron and Jedi Master declarations. These filters do not enable new match rules. Conditional child collision remains open for custom BSPs.

### XL409 Classic Setup and gameplay

Outcast Valley uses two env/pool and one env/pool2 runners. The converter produces five signed cylinder shells and a flare burst per graph. Model size and length accept independent waves and evaluate with the original age while the near radius stays fixed. Existing non-cylinder templates retain their own curve rules. Check Valley wave motion and repeated bursts after native conversion. Academy T2 Wedge and general attached graphs remain independent.

Raven DeathFX in codeJK2, code and codemp dispatches CLASS_SEEKER at currentOrigin with the upwards small explosion. The two env/small_explode sources match. Map profiles and the deployable bind fx_seeker_death. NPC death and deployed self damage converge on the same presentation helper. The SP camera check survives the native freeze but passive and BS_CINEMATIC actors keep their order. Academy MP uses the existing PVS effect event. Check exhaustion, interruption, restoration and one visible burst per death. Other droid effects and missing event samples remain separate.

### XL410 Classic menus and arena effects

Runner conversion covers the fourteen Wedge explosion stages, shockwave length, coupled radius envelopes and terminal sheets. Seven additional graphs cover 114 BSP runner references across both campaigns, including matching explosion1 and bluesparks, smoke alias, silent sparks and steam jets. Academy MP dustFall uses fallingrocks attenuation at 256 to 1506 for 74 placements. Check timing, repeated births, additive art and distance rolloff after conversion. Arbitrary attached graphs remain open.

Reached_Train and CG_Mover keep secondary geometry on the parent visibility and shader clock. Propagate script hide and path arrival to bound train_model only. Preserve brush frame timing when the attached GLM advances. All seven stock GLM trains are Outcast, six mine carts and the swamp glider. XL402 already supplied their animation export. Check cart frames [0,11) and [11,22), glider [0,39), waits and mid-run restore.

Academy MP g_misc and Q3_Play permit a named misc_model_breakable to receive AFFECT and PLAY_ROFF. Use authored visual angles in script reads, writes, first frame and loop. Server Think advances playback. Native static pose encoding carries visual orientation without rotating the collision box. SET frame cases in codemp g_ICARUScb explicitly reject SP frame operations. No retail MP PLAY_ROFF caller located. Test custom receiver, replacement and late join. Brush receivers, remote cues and ET_NPC rig setup remain separate.

Both MP CG_Special paths call FX_DrawPortableShield each visible frame. Retain each native oriented line for 50 ms with its own pain shader. Viewer and instance gating, expiry, pause and restart govern scope. The native pool isolates lines from unrelated effect eviction. Verify overlapping samples, damage, expiry, late join and free or follow spectators live.

### XL411 Server information and frame events

Runner graphs add 122 campaign placements. Outcast env/huge_explosion uses two simultaneous voices, rocket-first sheets and the authored burnmark image. Academy hugeexplosion1 uses extended attenuation and independent mark choices. Resolve powerbolt variants and absolute spout motion through native conversion. Check overlapping bursts and mark variation in motion. Traced electricity needs child endpoint propagation in converter and BSE.

Academy MP SP_worldspawn preserves fogstart in Q3Map.cpp. cg_view passes the negative override to R_SetRangedFog. rd-vanilla tr_shade applies its absolute value as the linear start only on the global or special fog pass and ends at distanceCull. Local volume opacity is a different control. Renderer qualification needs a global fog scene with a nonzero start and a separate local volume. Verify zoom and restoration before assigning coverage.

### XL412 Classic passwords and world effects

Outcast and Academy SP FxScheduler sample independent second origins and trace authored rays at birth. ExportRunnerArcs and native line particles retain the chosen endpoint. Check lightning and electricity against a moving blocker. Outcast env/beam still needs model-less child emission in BSE. Academy MP Siege Korriban red_cyc reads ten authored stages including eight width ranges and both cylinders. Check shaft widths and ring spacing.

Academy MP Q3_Play and G_RunRoff feed named brush tracks. Siege brushes admit EV_StartNamedRoff, retain authoritative completion, stop on break and replay active seeds or final pose on visibility acknowledgement. No extra snapshot bits. Check replacement, cancellation, reset and late join using a named brush fixture. No shipped arena caller confirmed.

Outcast SP NPC_Jedi dispatch selects Jedi2 on zero and Jedi otherwise, with the trainer flag taking priority. Separate retail skins, head surfaces, saber colors and Force settings feed the existing actor. Check trainer Pull, both random choices and actor colors. Voice banks remain open.

### XL413 Classic favorites and actor feedback

Outcast env/beam uses a point emitter with no visible model. The two traced lines and moving origin emit env/beam_lights until collision. Evaluate the child effect gate before the two independent bolt draws. Compare CEmitter::Draw and FxScheduler with BSE trail emission at 3000 units per second. Check the first solid, light lifetime and invisible mover in newly converted Kejim Post and Cairn Reactor. Other graph families remain independent.

### XL414 Find Player and scripted movers

Outcast CG_General projects env/light_cone from tag_flash. Use six authored stages, two scrolling passes and independent lens and far radii. Refresh Artus Mine media for the new binding. Outcast mp/laser and Academy mp/crystalbeamred use authored curves, including the 400 ms wave. Review found 26 cylinder stages in 13 Outcast files and 45 in 23 Academy files. Registration alone does not play disruptor/rings. Check a rotating spotlight, the Death Star laser and Korriban beams. Academy ship exhaust still needs attached lifetime review.

Academy MP Q3_Play and CROFFSystem::SetLerp advance named clips. In G_MoverTeam order, native parametric movers queue the absolute pose before RunPhysics pushes occupants. Trains, binary doors, buttons, platforms and periodic movers can take script ownership and yield to replacement or ordinary motion. Apply the last delta once. Preserve direct SP poses and the wire layout. Check occupied and obstructed movers, replacement, pause, loops and late PVS entry. NPC trajectories are separate from mover transforms.

### XL415 Server browser and vehicle effects

The [XL414 effects review](#xl414-find-player-and-scripted-movers) left ships/burner attachment open. Q3Vehicles records the delay, radii, lengths and material for that EFX. The [vehicle owner](jkx-vehicle-source-inventory.md#xl415-server-browser-and-vehicle-effects) now separates a relative campaign pulse from an arena pulse fixed at its birth position. Check a rotating vehicle across a throttle release and arena pause. No change to world fx_runner target activation or additional world completion credit.

### XL416 Classic host and simulation

JK2SP and JK3SP fighter_explosion2 now use the twelve authored stages with independent particle births and less-attenuated crash range (2048 and 1280 respectively). Academy tiebomber_explosion2 exports seven stages with oriented rings and two separately scheduled sound samples. Keep the explicit death cue separate. Compare the breakable and mover calls against OpenJK and inspect native runner emission after re-export. BomberEffects and TieBomb::Launch still need overlapping trail pulses checked until impact or timeout. No MP flyby consumer established.

### XL417 Classic play and solo

Academy SP Vjun bomber effects use the authored repeatDelay and paired locked bolt stages. The Raven scheduler checks the due pulse before expiration. TieBomb queues the next event independently of trajectory time and cancels on contact. Compare the 25 particle starts over 500 ms, final pulse and impact across save/load. Independent moving model emitters with collision children remain for env/tie_death in both campaigns and env/rockfall_noshake in Academy. Runner media and BSE must check moving impact, child position and sound probability.

Academy MP only. OpenJK codemp/game/NPC_spawn.c SP_NPC_Jedi extends the explicit profile path with RANDOM before MASTER and TRAINER. Following 44e1d65a4 and b990cdfbf, the converter resolves the twelve modular profiles and jkxNPCSpawner draws once before retries. Check repeated activation and remote appearance. NPC_stats.c species tint and per-hand random saber color replication remain separate presentation work for the arena actor owner. Compare jedi_zf2 on a joining peer.

### XL418 Move demonstrations and effects

Outcast SP env/tie_death and Academy SP env/rockfall_noshake dispatch through the native runner graph. Model particles submit the TIE body and wing on one trail and collision clock, or choose individual rock geometry and material. Use the Raven trace end for impact children. Check Artus Topside, Doom Detention, Yavin Canyon and T3 Rift after re-export for sparks, impact, bounce and sound. No matching MP map consumers identified. General emitter coverage remains partial.

Academy SP NPC_stats.cpp customRGBA now passes the species name through combat and scene definitions. The NPC rolls one of 48 authored RGB entries across six palettes at spawn. Existing SP_NPC_Jedi explicit choices, twelve random profiles and player-family rerolls stay with the spawner. Check regenerated students and Academy1 scene actors across save/load. MP random tint and independent hilt colors need synchronized appearance state.

### XL419 Classic demos and actor dispatch

Both campaigns and Academy MP resolve computed SET field and value once. CommandTaskChannels and WriteComputedAssignment reserve only the reached worker. ENDFRAME owns both animation channels, ANIMFRAME leaves WAIT pending, blocked SOLID retries placement and advance-fight joins by serial. NONE and NULL clear loops. Shader toggles are SP only. Computed navigation, teleport, channel holds and nonempty sound assets need typed worker and dependency bindings. Outcast MP has no corresponding script VM.

Academy MP only. OpenJK enables CLASS_ATST pursuit that Raven left disabled. Native arena conversion selects the autonomous AT-ST rig for unflagged aliases. Bit 1 remains vehicle-owned. ThinkJK3MP dispatches idle, patrol, turn or hunt outside scripted orders, retains pursuit through sight loss and cancels chasing on command. NPC_WeaponsForTeam grants no gun. Re-export arena actors and check remote pursuit and cancellation.

### XL420 Multiplayer modes and event dispatch

Outcast smaller_chunks and small_chunks emit two-model debris with a two-stage smoke trail every 8 ± 1 units. Doom light pulses use the white flare wave. Academy rock_falling uses absolute velocity, a swept cube without a trail and rockimpact with optional sound. quake_small culls beyond 1024 before shake. These graphs cover 26 campaign placements. Check bounce, sound and culling after native export. No matching MP placement found. Meteor and lava graphs remain separate.

Both campaigns and Academy MP share typed computed SET selection. Navigation, facing, upper, lower and body clips and holds dispatch through the existing receiver and join the assigned task. TELEPORT_DEST uses a script-local vector. SP LOCATION resolves a nonempty label once before polling. Academy arena location remains a warning. Outcast MP has no corresponding VM. Check delayed WAIT and interrupted orders. RANDOM and tag operands, string-vector coercion and dynamically named media still need dependency handling.

### XL421 Classic bindings and script operands

Outcast Artus meteor runners trace a point with an attached rock model. Launch trails, delayed shake, burn, two alpha clouds and independently attenuated impact voices follow the collision. Share alpha frame slots with the Academy probe. Restore Artus medium explosions, Yavin Final wall smoke and both campaigns’ lava spurts. Both archived lava samples contain silent PCM. Reconvert and check hit-only children and launch sounds live. Slime and thruster spray still need sprite impact children.

### XL422 Controls and contact effects

RunnerImpact and ExportRunnerSplash bind contact children through native BSE rather than emitting on a timer. The two SP CParticle::UpdateOrigin paths retain trace normals and no-impact exclusion. Eight graphs cover 27 Outcast and six Academy placements, including thrusters, slime, water, airborne tails and a no-impact variant. Steam belongs only to the first shower. Reconvert and check wake, bounce, splash sound, timer expiry and SURF_NOIMPACT. No matching arena placements found.

Q3_SetLoopSound accepts script operands from both campaigns and Academy MP. Trace authored parm and register copies across callbacks before binding a loop through the native campaign audio path. Select the resolved receiver at execution. NULL and NONE stop playback. An unknown sample keeps the previous loop. JK2MP lacks this VM. Check a delayed assignment, a late parm writer, an unknown name and a clear after script conversion. The media linker cannot discover names supplied solely by external callbacks.

### XL423 Classic navigation and actor fields

Q3_Set shares immediate field classification across GET, RANDOM and computed names. Preserve explicit true and false branches for targeting, pain and enemy flags, truth tests for knockback, saber and damage guards, and separate SP inventory and cleanup. FULLNAME applies to Outcast SP and Academy MP. Academy SP retains damage, PVS and radius setters. Check delayed operands and unsupported arena orders. JK2MP has no equivalent VM. Camera, objective and Force order operands and external callback discovery remain partial.

Native runner export covers 12 additional graphs at four Outcast and 37 Academy placements. Preserve Cairn beam variants, swamp sparks, ship, fighter and bomber sheets, flame jets, lava, sand dives, Rift steam and takeoff. Standalone suffixes omit explicit fighter break sounds and falling bombs. Check tail lifetimes and duplicate bomber audio after conversion. Waterspray child handling remains partial.

### XL424 Arena controls and NPC playback

Both SP FxScheduler implementations evaluate absolute velocity independently of absolute acceleration, including radial bursts. Preserve BSE defaults outside Raven emitters. Fourteen additional graph names cover five Outcast and eleven Academy placements. Waterspray starts its steam child on fourth-stage contact. Check Korriban wall dust and PNG chains, t1_surprise single contact and yavin_final light after conversion. Bolt endpoints and nested spark_explosion remain partial.

### XL425 Controls and actor effects

Runner graphs now dispatch linked sparks, blood sparks, shaft arcs and traced Academy bolt endpoints. Preserve child count and delay in native conversion and BSE. Dispatch inventory covers 1,184 of 1,184 Academy and 558 of 559 Outcast placements including specialized Kejim handlers. The asset owner must locate explode1 for yavin_courtyard. Check visible endpoint clipping and nested playback in both campaigns. Dispatch counts alone cannot verify rendering.

Academy MP arena staging published 11,924 files after preserving multipart skins and budgeting for the full standalone cast. Four specialist checks passed including all twelve multipart student models. Native conversion accounted for 594,834,607 output bytes. The two-client Vulkan infantry fixture passed on Pit MP contact with staged DLL SHA-256 304F68FB8A46326D49469AAFF14CABC5930516FBA7B3995F278B4D393590B443. The server recorded seven stormtrooper E-11 shots at 2299 to 2300 units per second and damage 10, 25 commander repeater shots and seven officer flechette shots. Both observers including the late joiner received BOTH_ATTACK3 on channel 1 for all three. This qualifies the arena infantry profile. Test scoped and cancelled guided attacks and individual remote sound counts separately.

### XL426 Arena options and Academy views

Academy SP_worldspawn passes fogstart and radarrange before client spawns. Radar already consumes the override. RangedFogIndex selects only the last global volume for a linear ramp. SingleView keeps the arena override during zoom and uses distanceCull as the endpoint. Campaign zoom takes precedence over linFogStart and a restored fixed start ends at opaque depth. Compare codemp/cgame/cg_view.c 2619 and rd-vanilla/tr_shade.cpp 1574 with code/cgame/cg_view.cpp 2118 and code/rd-vanilla/tr_shade.cpp 1814. Native fog texture coordinates, portal rejection and volumetric exclusion follow the active ramp. Q3VolumeTest covers signed start, texel endpoints and zoom clamping. This resolves the MP source decision. Regenerate affected maps and compare global and local fog on Vulkan before visual signoff.

### XL427 Player Setup and shared effects

Academy SP_misc_bsp and MP HandleEntityAdjustment parse repeated keys differently. Child transforms now retain final parsed origin and angle order and the original scalar override. The geometry owner MergeSubmapGeometry still folds child world brushes into permanent collision. Conditional branches need coordinated dmap, AAS and InhibitEntitySpawn support. Check nested skill and team filters with two children, target aliases and crossing routes. No surveyed retail child uses this path.

CFxScheduler::CreateEffect samples a world one-shot at birth (Outcast SP 1533, Academy SP 1880 and Academy MP 1656). Raven pulses use a native deferred-release emitter. Loops stay bound and recorded sounds stay owned by demo playback. rvBSE::Service checks due Raven stages between owner snapshots. Check emitter removal, portal playback and a delayed child before expiry. Absolute attenuation and explicit per-entity channel replacement remain separate.

### XL428 Classic Setup and arena callbacks

Academy MP g_spawn and ICARUS_PrecacheEnt register all 15 NPC callback slots. Preserve authored names independently of compiled targets. Match g_ICARUScb.c for LOSTENEMY reads and MINDTRICK writes. JK2MP lacks that VM. SP already links the campaign slots. Arbitrary new callbacks supplied after map compilation require the native converter and idProgram owners to resolve transitive dependencies while preserving save function order. Check by supplying a late IBI, assigning USE and DELAYED and saving before invocation.

FxScheduler world-origin Sound stages retain independent burst, delay and cull decisions on export. Sound ranges follow snd_dma, 256 to 1506 for SP and Academy arena and 80 to 1330 in Outcast arena. Check Galak, Scepter, target beam, weather fizz, panel flash, emplaced destruction and turbo. Outcast MP detpack honors its 1200 cull and autoLOD. Academy MP ignores that field. Explicit client CHAN_WEAPON and trap channel ownership remain open.

### XL429 Academy Profile and flight

For SP muzzle sound, Raven cg_players sends NPC shots to the accepted world muzzle and owner shots to the weapon channel. MP deployable sparks sample line counts and alternatives once per emission and schedule smoke independently. Check overlapping fire and delayed smoke after expiry. Arbitrary custom effects and explicit arena channels remain partial.

### XL430 Multiplayer titles and NPC cues

The native converter now reads Kejim huge_explosion, explosion1 and ion_cannon_explosion through the runner stage interpreter, retaining 9, 6 and 9 stages. The shared ion path carries arena mode into attenuation. Check the first 60 random, 35 evenly spaced and 5 short-delay births, animated sheets, burn marks, shake, light and overlapping audio. Explicit MP trap channel routing and custom effects remain separate.

Academy arena NPCs resolve animation sound events by model folder. Stormtroopers inherit the skeleton bank by include. Cultists, Reborn and Tuskens use standalone banks with the existing locomotion slots preserved. The NPC path has no player corpse queue. Missing Outcast shadowtrooper death samples and Academy hand-loss impacts still need source assets and a clip playback check.

### XL432 Classic notices and impact feedback

Academy SP g_active, g_weapon and g_object consume shared kick, silent kick and punch graphs with canonical melee samples. Cylinder rings use radii 3, 10 and 15 and the last eight births span 0 to 175 ms. Both Academy modes retain nested blade smoke and the clash burst clock. Compare FxTemplate and FxScheduler. Other custom graphs and RMG attenuation remain open.

Academy MP player_die and slide impacts retain the hull on delayed falls across seat changes, credit the immediate ram pilot and resolve recent pushers on eligible world or self deaths. Crew explosion attribution includes the deadline and pauses with the match. ET_TERRAIN remains unsupported.

Release compiled and the staged DLL matched the linked module. Native UI, combat policy and effect fixtures passed. Checked both Classic controls exports, 228 bindings, eight language tables and Academy melee declarations and graphs in the staged runtime. The broader sound check still needs the separate deployable bank. Pending grouped Vulkan checks cover acknowledgement, droid deaths, melee contact, falling poses and driver changes during delayed deaths.

### XL433 Retry dialogs and contact effects

Both MP CG_EntityEvent paths use authored block and impact graphs. Preserve hilt overrides, clash flare and hit counts. Outcast spark and blood use the flesh child, Academy selects cut or three person tiers. Smoke runners schedule one or two calls up to 100 ms. Other effect templates and trap channels remain open.

CG_General samples each cap before recentering a detached piece. Both MP clients use posed triangles and negative Y. Only moving Outcast pieces repeat after a strict 400 ms delay. Academy G_SetOrigin clears trDelta. Late Outcast observers skip initial puffs. Secondary general models remain separate.

Shared SP computed NPC orders reach AI_SetActor for firing, forced march, greetings, chatter and subtitles. Academy adds fire without animation, safe removal and Boba jet effects. NPC_BSRemove checks player visibility through later orders. Jet audio and paired loops stay separate from flight and fuel. Academy pose and skin overrides remain open.

Release DLL matched the staged module. Passed 175 retained scene checks, 163 interaction checks, native RBSP and ICARUS fixtures, combat policy, saber sweep, Raven text and BSE math. Staged both banks and checked nine contact graphs, 22 declarations and 240 weighted triangles on 15 rigs. Pending Vulkan checks include password retries and cancellation, cuts during late joins, custom hilt contacts, safe removal across orders and scripted jets.

### XL434 Connection and campaign effects

Outcast Base now sends twelve STARTOFF tubes and two aimed ONESHOT blueSparks through the shared campaign fx_runner path. The native importer reads the authored 8/9/9 stages, including wave widths, independent rotation, randomized alpha and origin2. The burst shares explosion emission. Check 400 ms linking, immediate activation and 200 ms repeat overlap in play. The Post tripmine alias and the missing courtyard explode1 graph remain separate. Compared SP_fx_runner, fx_runner_link, fx_runner_use and fx_runner_think in both SP g_fx.cpp files.

Academy SP cloud disk and tube rendering depends on gfx/world/bhaze. All four source archives lack that image and none of the 57 surveyed BSPs spawn fx_cloudlayer. Owner is the native weather importer. Supply the actual image and check both shape flags in ExportCloudLayer before closing this rule.

Release build and staged DLL digests agree. Passed 178 retained scene checks and 163 interaction checks, native RBSP, gait, seat aiming, combat policy, saber sweep, Raven text and BSE math. Pending live checks cover connection failover and cancellation, control release at low ceilings, Base tube timing and linked missiles under packet delay.

### XL435 Downloads and actor presentation

Outcast Post now imports all nine stages of tripmine/explosion instead of playing a thermal explosion. Read the actual sound, stagger eight smoke particles, ramp the light, choose clouds, throw tails and physics sparks, project the burn and run two independent six-Hz additive sheets. Scope is campaign runners. Keep the weapon graph and other emitters independent. The three ONESHOT sites are generator_explosion2, generator_explosion3 and walkway_explosion1. Of 67 distinct Outcast runner paths the only absent graph is yavin_courtyard explode1. All 79 Academy paths have registered names. Registration alone does not establish playback.

CG_General submits the exploding emplacement a second time with additive solid white and red entity modulation in both arenas. jkxArenaEmplaced owns and clears the second handle on expiry, stale transition and removal. Outcast limits the barrel pose to 90 degrees with a negative tie at 180. Shot direction remains independent. CG_Mover owns arbitrary secondary brush models. Recheck corpse-specific overlays separately.

Release and staged DLL match (AC7D8BF4). Passed 182 retained scene checks, 163 interaction checks, packaged UI validation, all 15 language tables, Raven text, RBSP, combat policy, BSE math and saber sweep. Pending grouped Vulkan checks for Classic package transfers, scripted gaze release during dialogue and reload, turret expiry after PVS re-entry and all three Post runner activations.

### XL436 Classic video and character surfaces

Academy SP SET_SKIN resolves scripted names against generated surface remaps on the current rig. The duelist plan requests separate shader slots for affected models and emits default and possessed Tavion bindings from retail skins. Missing remaps keep the current actor, equipment and animation. Check kor2 transitions and reload after asset refresh.

Academy MP g_saga sends one Siege destruction cue. Its client effect graph chooses steam or steam2 independently at each of five console births over 150 ms. Preserve single-choice Korriban respawns. Probe head, impact and R5 timeout graphs use runner attenuation in all variants, including the shorter Outcast MP range. Other scheduler and ambient graphs remain under review.

Release build, 198 UI model checks, 163 interaction checks and focused native fixtures passed. The native Academy plan selected two Tavion exports. Isolated output stems each yielded 21 distinct shader slots. Installed meshes were preserved. Pending grouped Vulkan review of menu alignment, flares, scripted skin changes, corpse fade and Siege particle playback.

### XL437 Saber setup and actor effects

Both campaigns dispatch sixteen computed NPC orders through the same receiving actor as literals. Resolve lean and LOCKYAW AUTO at execution and preserve integer versus scalar parsing on GET, parameter and random values. Academy MP consumes unsupported orders as server warnings. Verify moving recipients, task replay and corner pursuit. Player yaw lock and the face-move chase consumer remain separate.

Six Kejim Post large steam and five Base coolant and pressurized steam emitters now follow the common fx_runner map and graph paths. Preserve the target marker, spawn flags, authored delay, randomized cadence and individual particle births. Both campaign sources link before the first 200 ms delay. Check aimed endpoints and STARTOFF on fresh exports. Fuel jets and smoke still use specialized paths.

Academy MP can start a separate visual rig for a dead player and a copied listen-server body. Contact, velocity and pose selection share the body helpers. Visual AF never replaces the authoritative hull, transfers collision impulses or registers contacts. Stale, hidden, respawned and removed actors drop the visual pose. Verify both solvers and remote life changes. The ownerRagging handoff still needs outgoing-life correlation across snapshots.

Release build and staged DLL match (FF014470FF66). Passed 201 retained model checks, 163 input checks, saber sweep, combat policy, native RBSP, Raven text and BSE math fixtures. Live Vulkan qualification remains pending.

### XL438 Paint clock and world effects

Academy MP G_ParseField consumes the last repeated target or targetname, but only the first alias receives the submap prefix, including novalue. Preserve raw enemy and team values. Conditional child collision remains open for MergeSubmapGeometry, dmap, AAS and InhibitEntitySpawn. Check two skill-filtered hulls with a route across their boundary.

Outcast SP Kejim Post fuel jets and smoke now use ExportRunnerMedia, ExportRunnerParticles and WriteEffectRunner. Shared jkxEffectRunner follows g_fx splash cadence, loop and jitter. Q3_RemoveEnt cancels pending ticks before delayed removal. Keep queued legacy rvEffect events readable. Check 600 ms jet births, smoke world velocity, sound sets and removal between ticks. Explosion and beam receivers remain separate. Kejim Post runners 1552, 1554, 1696, 1698, 1829 and 1831 use flags 5. Smoke 948 and 1556 use flags 1. Compare both SP g_fx.cpp implementations.

Release build and staged DLL match (AB43E5D5D461). Passed 215 retained model checks, 163 input checks, saber sweep, combat policy, native RBSP, Raven text and BSE math fixtures. Live Vulkan qualification remains pending.

### XL439 Server dialogs and combat timing

Outcast Post chamber beam, seven generator lightning and ten explosion placements plus eight Base mousebolts now use ExportRunnerMedia and WriteEffectRunner. RunnerBlast shares material and sound banks by map. Keep actual target beams and legacy save receivers distinct. Compare g_fx fx_runner_use and fx_runner_link in both campaigns. Check independent sound rolls, green endpoint offsets, triggered and repeated activations and spawner delays. Unavailable explode1.efx remains a media dependency.

Academy MP CG_PlayerAnimation applies Force Speed to leg cycles and Rage to leg and torso cycles. ThinkJK3MP now retimes saber NPCs' live in-place loops, excluding locked and mounted actors. AI snapshots transmit an effective start through the existing start and rate fields to preserve phase, with integer millisecond quantization. No change to root travel or SP. Check late PVS entry, speed transitions, 64 ms contact and boot clearance. Phase alone does not establish a planted foot.

The linked RUN and actor callbacks share guarded event declarations after a successful append. Independent skip programs retain their guards. The staged Vulkan worker exported Kejim Post and Base with 179 and 182 script runners respectively, zero deferred runners, and scripts of 574,526 and 364,806 bytes under the unchanged 2 MiB limit. Post contains one beam, four electricity, three huge lightning and ten explosion placements from those groups. The isolated export reported unavailable patrol voice 30st3047, Base usable brush 252 and omitted laser traps 1653, 1654, 207, 211, 245, 642, 643, 1030, 1039, 1040. Recheck those dependencies with complete media before qualifying gameplay. The Find Player source check passed separately.

Release build, DLL 5399707EBFB9. The 215 retained model checks, 163 input checks, arena frame audit, saber sweep, combat policy, native BSP, Raven text and BSE math fixtures passed. The wider retained session gate stops at its existing connect.rui allowlist. Live matches and visual comparison remain pending.

### XL440 Classic list controls and actor feedback

Changes in the shared MP player entry points only record or consume presentation history. The world decisions retain their existing owners, save fields and wire layout. See [the command and body checks](jkx-presentation-source-inventory.md#xl440-classic-list-controls-and-actor-feedback).

Release DLL D48A79471B46 matched the staged module. Passed 169 scrollbar checks, 215 retained model checks, combat policy, saber sweep, BSE math, BSP and Raven text fixtures. Live visual, sound and impaired-network checks remain pending.

### XL441 Feeder scrolling and Outcast flight

In both games the campaign fx_runner consumes the last parsed fxFile, while arena G_SpawnString takes the first. The media graph, emitted map key and required ICARUS dependency must agree before the first pulse. CopyAssetValue preserves the existing slash normalization and rejection policy. Check duplicate case variants, first delay, sound and effect identity through a repeat. General scheduler and custom EFX coverage remain partial.

Academy submap insertion selects final identity, model, flags and target fields. SP fx_runner uses upward default and the first scalar angle even at zero, with the last fxFile. MP takes the first fxFile and transformed facing. Both retain first delay. Test duplicate keys and child orientation. MergeSubmapGeometry still folds static child hulls into world collision. Conditional hull participation requires dmap, AAS and InhibitEntitySpawn to share instance filters. Check skill and team filtered routes, aliases and late join. No misc_bsp in the 57 surveyed Academy BSPs. Compare d71d53e G_SpawnSubBSPGEntityFromSpawnVars and HandleEntityAdjustment, plus both SP_fx_runner paths.

Outcast escort and player ship use the same unit-scale converted models/map_objects/ships/x_wing.lwo. The PK3 model path already belongs to native setup. Fighter and bomber effect bindings remain scene-specific. Check escort placement and missing-model rejection. Native MD3 export yielded 1,459 vertices, 1,240 triangles and three materials.

Release DLL B2E95702DBB1 matches the staged module. Passed 177 scrollbar and 215 retained model checks, Classic arena frame checks, combat policy, saber sweep, BSE math, BSP and Raven text fixtures. Live Vulkan, network and reload checks remain pending.

### XL442 Arena settings and actor feedback

Academy SP environment export restores one fire burst of 14–18 births, each with its own shader and delay up to 200 ms. Smoke distributes 4–5 births over 200 ms. Mist uses world offset and one birth within 100 ms. Preserve world gravity, spin and paired colors. Compare PlayEffect and CreateEffect. Check repeat cadence against gameplay time and rotated emitters. No arena graph changes. See Academy FxScheduler.cpp, FX_CHEAP_ORG_CALC and mMediaHandles. The converter fixture used fresh isolated Vulkan output. Existing loose map assets were preserved.

Release DLL B5BF76CF4321 matched the staged module. Passed 177 scrollbar and 215 retained model checks, the focused Classic layout assertions, combat policy, saber sweep, BSE math, BSP, Raven text and native Academy environment curve and waterfall fixtures. The broader UI gate stops on the existing connect.rui allowlist omission before the setup checks. Live playback and impaired replay remain pending.

## XC7 conditional worlds and operators

Academy SP G_SpawnSubBSPGEntityFromSpawnVars (d71d53e8) uses the last spawnflags value. The arena instance registration is an OpenJK extension to the disabled release path. G_SpawnGEntityFromSpawnVars checks notteam, notfree and case-sensitive gametype before numbering included instances. Neither Outcast variant uses this expansion.

ExpandSubmaps now selects a complete world before allocating each child number, inline range and alias. The first supported choice uses the public stem. Other choices on conditional scenes get private suffixes listed by a four-byte .submaps mask. Native dmap repeats its arguments for each physical world. InstalledScene includes sibling inputs and compiled requirements. Session selects from skill or the server match settings before render, collision, scripts and navigation load. No extra public arena declaration. MP nested submaps remain unsupported. The survey found no misc_bsp in the 57 shipped Academy maps.

All four SP_fx_runner paths register by name (85f58467 and d71d53e8). FxScheduler selects a child handle at the caller's origin and axis. The converter follows playFx edges before publication, reuses child definitions and preserves delay, count and culling through native BSE effect segments. Budget limits are 32 nodes and 64 calls. Up to two choices and two births per call are supported. Cycles, missing graphs, unsupported offsets, custom axis flags and nested continuous emission cannot produce a partial child graph. Optional unsupported media can still leave the target and damage behavior active.

Academy MP checks an unnamed door master's embedded trigger before allowing passage. A missing trigger leaves master policy intact. A disabled or locked trigger denies the route.

See [batch checks](jkx-sourcemap-qualification.md#xc7-conditional-worlds-and-operators).

## XC11 effect runner playback

Use `tools/tests/jkx_storm_media.py --play` with Q4 and both retail base paths. Native campaign and arena imports passed for both titles. The playback pass reused the campaign exports in Kejim Post and Yavin1b. Star, sound, trail and nested call each registered 7, 16, 16 and 26 root plays. The middle two readings span two seconds after the stop command. Sampling before issuing the stop previously counted one legitimate intervening pulse. Resuming the same runners added ten plays each.

The counters establish root delivery and suspension. They cannot establish listener changes, exact child births, spark trajectories, orientation or sky portal rendering. The arena check covers conversion only.

### CL4 thrown object contacts

All four g_active DoImpact paths use the incoming direction for a brush with no origin. See JK2 SP/MP lines 636/245 and JK3 SP/MP lines 1076/299. [ObjectContactInWater](../../src/game/jkx/common/entity/ObjectContact.h "ObjectContactInWater") preserves this fallback, native actor origin conversion, target normalization and the contents query at the top of the bounds. SP still gates the query by magnitude and world contact and handles fragile brushes, pull attribution and self damage. MP uses the normalized speed for mine, limb, loose saber and thermal contact and retains its own damage and knockback. Resolver references and history 2e2a063d2b and 6b086825b7 support the split. Check brush and actor impacts above and below water at CL11.

### CL5 shared breakable callbacks

[BreakablePainBehavior](../../src/game/jkx/common/entity/BreakableCallbacks.cpp "BreakablePainBehavior") honors an explicitly cleared pain binding. [BreakableBehavior](../../src/game/jkx/common/entity/BreakableCallbacks.cpp "BreakableBehavior") resolves the function on the receiving model. Campaign brushes and models, mounts, emplacements and Academy Siege retain their original target and activator choices, debounce and removal checks. The Siege caller gates execution to Academy authority. Siege pain sends the actor target before the callback. Siege use runs the callback before activating a use-only target. Check cleared callbacks, nonactor hits and save continuation at CL11. See 30cc663d06, 5047c164c1 and 121445e0df.

### CL9 door trigger ownership

DoorTrigger looks up primary then secondary receivers in the same instance. Maglock links can find a disabled receiver in either campaign and Academy MP. Only the campaign passability test requires an active trigger. See 9cc4f92c25 and b3fe14737d.

### CL9 Academy bomber

FlybyMode selects the bomber only for Academy campaign actors. TieBomberThink, FlybyBomb, the bomb class and timing constants now live with that decision. Keep shared velocity snapping, the separate fighter and paired firing rules, and the Force throw class check. Preserve all three registered events, save fields and trail order (d71d53e8 g_breakable.cpp, 9ee9f1dce3 and 8dbcb22de9).

### CL9 campaign map actors

Campaign spawn guards own spotlights, ion cannons, laser arms, welders, fixed beams and their linked targets and trails. Preserve the Outcast-only branch inside FixedBeam. The campaign trip mine is distinct from the weapon that places player charges in both modes. Keep native entity definitions, events and save methods with each class.

## Campaign breakable and static mover callbacks

Both SP titles retain BSET_USE when a brush moves. At 0a095071d9,
2fbbf91f46 and 2ef2cfb7dc, the breakable handler owns use and death,
while idMover owns parametric travel, waits and collision. Static
receivers with owner motion use the mover callback slot. AFFECT motion
belongs to the target. No Siege or Outcast MP ownership change.
See the [mission callback and restore traces](jkx-mission-source-inventory.md#scripted-breakable-movers).
