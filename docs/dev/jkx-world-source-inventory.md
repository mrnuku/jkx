# Outcast and JKX world interactions

[Gameplay inventory](jkx-sourcemap.md#subsystems) · [SP evidence](jkx-sp-sourcemap.md)

## Push and teleport volumes

The retail trigger files in [Outcast SP](../../references/OpenJK/codeJK2/game/g_trigger.cpp#L608), [Outcast MP](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_trigger.c#L209), [Academy SP](../../references/OpenJK/code/game/g_trigger.cpp#L635) and [Academy MP](../../references/OpenJK/codemp/game/g_trigger.c#L922) distinguish push and teleport volumes from generic script touches. `AimAtTarget` computes launch velocity. MP includes `BG_TouchJumpPad` for player movement. Teleports select destinations and gate touches, including spectator-only volumes in MP and dead actor restrictions in SP.

The native converter's trigger dispatch in `Q3Convert.cpp` handles once, multiple and hurt volumes. No equivalent class import was found for `trigger_push` or `trigger_teleport`. The authored routes can therefore lose their launch or transfer. Runtime equivalence remains open for both. The discovery queue separately proposes `Touch_DoorTrigger` because accepting a door touch precedes the existing binary mover decisions.

Source comparison against OpenJK 260c59c2. Read each row from the retail decision to the JKX owner. Runtime status is recorded separately.

| ID | Outcast SP | JKX | State and execution |
|---|---|---|---|
| E01 | [`G_SpawnGEntityFromSpawnVars`](../../references/OpenJK/codeJK2/game/g_spawn.cpp#L915) | [`idGameLocal::SpawnEntityDef`](../../src/game/Game_local.cpp) | Retail classname dispatch becomes a converted entityDef and Q4 spawnclass. q3_source_entity is a source index, never a live entity slot. |
| E02 | [`G_UseTargets`](../../references/OpenJK/codeJK2/game/g_utils.cpp#L590), [`Touch_Multi`](../../references/OpenJK/codeJK2/game/g_trigger.cpp#L164) | [`idEntity::ActivateNamedTargets`](../../src/game/jkx/sp/script/AffectEvents.inl "idEntity::ActivateNamedTargets"), [`idTrigger_Multi::Event_Touch`](../../src/game/Trigger.cpp "idTrigger_Multi::Event_Touch") | Preserve the activator and authored target names. Native touch filtering and named script use are separate entry points. |
| E03 | [`Use_BinaryMover`](../../references/OpenJK/codeJK2/game/g_mover.cpp#L949), [`SP_func_door`](../../references/OpenJK/codeJK2/game/g_mover.cpp#L1424) | [`idMover_Binary::Use_BinaryMover`](../../src/game/Mover.cpp "idMover_Binary::Use_BinaryMover"), [`idDoor::Event_Activate`](../../src/game/Mover.cpp "idDoor::Event_Activate") | Mover state controls reversal and waiting. Native Q4 binding and collision own displacement. |
| E04 | [`shield_power_converter_use`](../../references/OpenJK/codeJK2/game/g_misc.cpp#L1845), [`ammo_power_converter_use`](../../references/OpenJK/codeJK2/game/g_misc.cpp#L2031) | [`jkxFloorStation::Event_Use`](../../src/game/jkx/entity/FloorStation.cpp "jkxFloorStation::Event_Use"), [`jkxFloorStation::Event_Stop`](../../src/game/jkx/entity/FloorStation.cpp "jkxFloorStation::Event_Stop") | count maps to station_remaining. setTime maps to station_next_ms. A four-unit packet may refill three pools. Debounce and the loop stop event are independent. |
| E05 | [`fx_explosion_trail_use`](../../references/OpenJK/codeJK2/game/g_fx.cpp#L382), [`fx_explosion_trail_think`](../../references/OpenJK/codeJK2/game/g_fx.cpp#L327) | [`jkxHallTrail::Event_Activate`](../../src/game/jkx/entity/HallTrail.cpp "jkxHallTrail::Event_Activate"), [`jkxHallTrailPulse::Event_Tick`](../../src/game/jkx/entity/HallTrailPulse.cpp "jkxHallTrailPulse::Event_Tick"), [`jkxHallTrailPulse::DamageAt`](../../src/game/jkx/entity/HallTrailPulse.cpp "jkxHallTrailPulse::DamageAt") | Activation creates a pulse. Its world position and direction advance separately from radius damage and effects. |
| E06 | [`fx_target_beam_fire`](../../references/OpenJK/codeJK2/game/g_fx.cpp#L563), [`fx_target_beam_use`](../../references/OpenJK/codeJK2/game/g_fx.cpp#L641) | [`jkxFixedBeam::Event_Toggle`](../../src/game/jkx/entity/FixedBeam.cpp "jkxFixedBeam::Event_Toggle"), [`jkxFixedBeam::Think`](../../src/game/jkx/entity/FixedBeam.cpp "jkxFixedBeam::Think"), [`jkxMovingBeamTarget::BeginLeg`](../../src/game/jkx/entity/MovingBeamTarget.cpp "jkxMovingBeamTarget::BeginLeg") | enabled controls emission. nextFire and visibleUntil are absolute milliseconds. Motion of the target does not itself retrigger the beam. |
| E07 | [`emplaced_gun_use`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L746), [`RunEmplacedWeapon`](../../references/OpenJK/codeJK2/game/g_active.cpp#L1779), [`ExitEmplacedWeapon`](../../references/OpenJK/codeJK2/game/g_active.cpp#L1681) | [`jkxEmplaced::AddDriver`](../../src/game/jkx/vehicle/Emplaced.cpp "jkxEmplaced::AddDriver"), [`jkxEmplaced::SetInput`](../../src/game/jkx/vehicle/Emplaced.cpp "jkxEmplaced::SetInput"), [`rvVehicleStatic::RemoveDriver`](../../src/game/vehicle/VehicleStatic.cpp "rvVehicleStatic::RemoveDriver") | Mount ownership follows the driver slot. Command angles, view position and vehicle orientation remain separate. |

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

Yavin1 entity 13 is a suspended no-glow player saber. ReadAcademyScenery keeps its authored origin and angles and WriteCollisionMap emits a noninteractive cinematic prop for the current fixed Jaden loadout. Interactive pickup variants remain separate.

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

[Named activation](../../src/game/jkx/sp/script/AffectEvents.inl "idEntity::ActivateNamedTargets") keeps the activator in a generation-checked handle and resolves each receiver again after signaling. [Binary mover use](../../src/game/Mover.cpp "idMover_Binary::Use_BinaryMover") governs reversal and the wait at the upper stop. These are separate from conversion of authored door flags. The Yavin toggle door provides a concrete use case without qualifying every door configuration.

### Academy multiplayer lifts

Both SP g_mover.cpp and MP g_mover.c implement binary travel and reversal. The Academy MP Use_BinaryMover schedules Use_BinaryMover_Go, including the additional opening offset and target2 callbacks at the upper stop. [Use_BinaryMover](../../src/game/Mover.cpp "idMover_Binary::Use_BinaryMover") independently handles reversal and upper wait through Q4 movement states. Its openWait delays the initial trip. Repeated activations during a delay, the 50 ms movement offset and callback equivalence remain unresolved.

CTF1 on 08601acf2 spawned four of eight doors, neither platform and 18 triggers that only retained campaign aliases. No enemy was acquired over 145 seconds. WPFLAG_WAITFORFUNC held all four bots at or near lifts. The Academy arena importer now binds trigger targets to actual mover names, resolves START_OPEN and CRUSHER and sends SP_func_plat height, linear travel, one-second wait and milliseconds of delay to native idPlat. Door delays use seconds. The initial port used local bounds for travel, excluding collision padding. The arena validator compares the native entity inventory against the emitted mover flags and links. On 223fe50fb, two clients on the one-bounce CTF1 export (7,215 valid probes) exercised trigger 110. Slot 1 rose from z 64.25, reached 352.69 and settled at 256.25 on door 205. The rider passed above the upper stop before landing. Other lifts and retail launch equivalence remain unverified.

Academy MP CMod_LoadSubmodels expands each brush by one unit per side. SV_SetBrushModel copies CM_ModelBounds to the entity before SP_func_door subtracts the lip. [Spawn](../../src/game/Mover.cpp "idDoor::Spawn") now retains Q4's matching expansion in MP. The campaign local-bounds rule remains independent. On 27cd66d3c, door 204 stopped at z 72 and the rider's feet at 72.25 missed trigger 111 ending at 72. With native travel the feet reach 70.25. A separate four-client CTF1 trial at 100 ms recorded door 205 carrying the rider from 64.25 through a peak of 358.61 to rest at 258.25. Capture, drop, return and the 3,008 ms fall deadline passed in that run. Rider overshoot remains unqualified against retail.

### Arena fall volumes

Both single-player hurt_touch implementations use the FALLING spawnflag. Both multiplayer games instead recognize damage −1 and mark fallingToDeath per client. In Academy, ClientThink_real waits until strictly more than FALL_FADE_TIME (3000 ms) has elapsed. CTF1 has five such triggers (198–202), all absent in the first conversion. The arena validator requires all five native volumes. [StartFallingToDeath](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::StartFallingToDeath") schedules one authoritative event per living player. [SpawnToPoint](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::SpawnToPoint") cancels it across lives. No campaign save data or client prediction fields change. Damage is currently self-attributed. The retail recent-pusher credit, ragdoll and falling voice, and spectator presentation remain open. Outcast MP has no corresponding conversion yet.

The refreshed CTF1 export verified ten named movers, 18 trigger connections, five fall volumes and 44 team starts. Dmap retained 9,734 reachable areas. [Cmd_Teleport_f](../../src/game/gamesys/SysCmds.cpp "Cmd_Teleport_f") resolves world-space brush triggers without an origin to their bounds center for server cheat placement. The CTF1 prediction fixture checks native lift travel at trigger 110 and one lethal deadline 3,001–3,016 ms after entering trigger 198. On 223fe50fb the two-client run at 100 ms recorded exactly one start at 57,536 ms and finish at 60,544 ms in slot 1 life 5. The lethal result arrived 3,008 ms after entry.

The CTF fixture derives its expected stops from the authored door 205 brushes spanning −136 to 64 and lip 8. The player must reach the lower stop at 64 then the upper at 256 above the footprint of trigger 110. Retail waypoint heights refer to a different player origin.

## Siege brush interaction

Both single-player g_breakable.cpp implementations and Academy MP g_mover.c share the funcBBrushUse split. Flag 64 fires targets without breaking, otherwise use enters the death sequence even on activation-only brushes. Outcast MP SP_func_breakable initializes a mover with default health 1. Academy MP instead defaults to 10 unless INVINCIBLE, and its G_Damage applies Siege team and damage type restrictions.

[SiegeBrush](../../src/game/jkx/jk3mp/SiegeBrush.cpp) keeps the Academy MP policy local to converted Siege brushes. Q4 owns collision, damage callbacks, event posting and snapshot transport. JKX selects the supported damage definitions, checks the attacking player against teamnodmg, debounces pain in milliseconds and converts authored death delays from seconds. It clears contents before target activation. The brush snapshot carries health and hidden state. Network peer restoration, non-player damage attribution, class heavy melee, chunk effects and health display are unqualified. See [Korriban](jkx-modes-source-inventory.md#siege-target-execution) for the live checks.

### Korriban collision evidence

In codemp game/g_mover.c, SP_func_breakable installs the brush and funcBBrushDie can defer funcBBrushDieGo. [SetBroken](../../src/game/jkx/jk3mp/SiegeBrush.cpp "jkxSiegeBrush::SetBroken") disables clipping and hides the model before firing targets. The [gate test](jkx-modes-source-inventory.md#korriban-gate-and-valley-door) recorded the authoritative transition with diagnostic damage. Clip removal follows from source review. No separate remote traversal measurement was made.

## Outcast multiplayer reconciliation

G_SpawnGEntityFromSpawnVars passes a classname to G_CallSpawn. The [native factory](../../src/game/Game_local.cpp "idGameLocal::SpawnEntityDef@1") uses the converted definition and spawnclass. As in G_UseTargets, [ActivateTargets](../../src/game/Entity.cpp "idEntity::ActivateTargets") passes the original activator to live targets. These are native operations for both titles.

The Academy scenery import and StartFallingToDeath guard are title specific. Their existence does not establish Outcast arena conversion of doors, breakables, scripted relays or lethal countdowns. The JK2MP hurt_touch branch for damage -1 still needs a corresponding route.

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

**JK3MP** Trigger touch starts one server event per living nonspectator. Event_FallingToDeath dispatches damage after 3001 ms and SpawnToPoint cancels stale events. This preserves the strict deadline without a shared volume cooldown. Raven additionally credits a valid recent pusher, ragdolls the falling player and shuts down the jetpack. JKX attributes the scheduled damage to self.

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
- **JK2MP** · uncertain · The Outcast MP mover uses targetname and health for activation. Check remote unlock equivalents before excluding the group rule.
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
- **JK2MP** · uncertain · Verify whether any moving MP model owns equivalent player-directed flyby fire.
- **JK3SP** · applies · The SP frame loop invokes TieFighterThink despite disabled breakable think assignment. `game/g_breakable.cpp:TieFighterThink`
- **JK3MP** · uncertain · Check map-driven fighter passes separately from pilot-controlled Academy vehicles.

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

- **JK2SP** · uncertain · G_SetOrigin sets position. Verify any NPC caller invalidating cached waypoints separately.
- **JK2MP** · excluded · The Outcast MP origin setter has no SP NPC route owner. Bot route resets remain separate.
- **JK3SP** · applies · G_SetOrigin clears NPC waypoint and route bookkeeping during relocation. `game/g_utils.cpp:G_SetOrigin`
- **JK3MP** · uncertain · Check NPC relocation callers outside the native origin setter for waypoint invalidation.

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

- **JK2SP** · uncertain · Check Outcast train scheduling for independently timed passing sounds before mapping rail traffic.
- **JK2MP** · uncertain · Check MP path-corner trains for the same exterior sound gate.
- **JK3SP** · applies · The SP frame calls Rail_Update and Active gates a passing sound per mover. `game/g_rail.cpp:Rail_Update`, `game/g_rail.cpp:Active`
- **JK3MP** · uncertain · Check multiplayer train actors for autonomous rail scheduling beyond ordinary path following.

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
- supporting `world.ammo-station` · JK2MP × 2, JK2SP × 8, JK3MP × 4, JK3SP × 8 · `EnergyAmmoStationSettings`, `ammo_shutdown`, `mega_ammo_use`. Handle ammo transfer cycles, shutdown and larger station variants.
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
