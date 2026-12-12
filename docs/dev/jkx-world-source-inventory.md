# Outcast and JKX world interactions

[Gameplay inventory](jkx-gameplay-inventory.md) · [SP evidence](jkx-sp-parity.md)

Source comparison against OpenJK 260c59c2. Read each row from the retail decision to the JKX owner. Runtime status is recorded separately.

| ID | Outcast SP | JKX | State and execution |
|---|---|---|---|
| E01 | [`G_SpawnGEntityFromSpawnVars`](../../references/OpenJK/codeJK2/game/g_spawn.cpp#L915) | [`idGameLocal::SpawnEntityDef`](../../src/game/Game_local.cpp#L7734) | Retail classname dispatch becomes a converted entityDef and Q4 spawnclass. q3_source_entity is a source index, never a live entity slot. |
| E02 | [`G_UseTargets`](../../references/OpenJK/codeJK2/game/g_utils.cpp#L590), [`Touch_Multi`](../../references/OpenJK/codeJK2/game/g_trigger.cpp#L164) | [`idEntity::ActivateNamedTargets`](../../src/game/jkx/sp/script/AffectEvents.inl#L136), [`idTrigger_Multi::Event_Touch`](../../src/game/Trigger.cpp#L731) | Preserve the activator and authored target names. Native touch filtering and named script use are separate entry points. |
| E03 | [`Use_BinaryMover`](../../references/OpenJK/codeJK2/game/g_mover.cpp#L949), [`SP_func_door`](../../references/OpenJK/codeJK2/game/g_mover.cpp#L1424) | [`idMover_Binary::Use_BinaryMover`](../../src/game/Mover.cpp#L4131), [`idDoor::Event_Activate`](../../src/game/Mover.cpp#L5414) | Mover state controls reversal and waiting. Native Q4 binding and collision own displacement. |
| E04 | [`shield_power_converter_use`](../../references/OpenJK/codeJK2/game/g_misc.cpp#L1845), [`ammo_power_converter_use`](../../references/OpenJK/codeJK2/game/g_misc.cpp#L2031) | [`jkxFloorStation::Event_Use`](../../src/game/jkx/entity/FloorStation.cpp#L49), [`jkxFloorStation::Event_Stop`](../../src/game/jkx/entity/FloorStation.cpp#L44) | count maps to station_remaining. setTime maps to station_next_ms. A four-unit packet may refill three pools. Debounce and the loop stop event are independent. |
| E05 | [`fx_explosion_trail_use`](../../references/OpenJK/codeJK2/game/g_fx.cpp#L382), [`fx_explosion_trail_think`](../../references/OpenJK/codeJK2/game/g_fx.cpp#L327) | [`jkxHallTrail::Event_Activate`](../../src/game/jkx/entity/HallTrail.cpp#L13), [`jkxHallTrailPulse::Event_Tick`](../../src/game/jkx/entity/HallTrailPulse.cpp#L78), [`jkxHallTrailPulse::DamageAt`](../../src/game/jkx/entity/HallTrailPulse.cpp#L47) | Activation creates a pulse. Its world position and direction advance separately from radius damage and effects. |
| E06 | [`fx_target_beam_fire`](../../references/OpenJK/codeJK2/game/g_fx.cpp#L563), [`fx_target_beam_use`](../../references/OpenJK/codeJK2/game/g_fx.cpp#L641) | [`jkxFixedBeam::Event_Toggle`](../../src/game/jkx/entity/FixedBeam.cpp#L39), [`jkxFixedBeam::Think`](../../src/game/jkx/entity/FixedBeam.cpp#L55), [`jkxMovingBeamTarget::BeginLeg`](../../src/game/jkx/entity/MovingBeamTarget.cpp#L94) | enabled controls emission. nextFire and visibleUntil are absolute milliseconds. Motion of the target does not itself retrigger the beam. |
| E07 | [`emplaced_gun_use`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L746), [`RunEmplacedWeapon`](../../references/OpenJK/codeJK2/game/g_active.cpp#L1779), [`ExitEmplacedWeapon`](../../references/OpenJK/codeJK2/game/g_active.cpp#L1681) | [`jkxEmplaced::AddDriver`](../../src/game/jkx/vehicle/Emplaced.cpp#L56), [`jkxEmplaced::SetInput`](../../src/game/jkx/vehicle/Emplaced.cpp#L78), [`rvVehicleStatic::RemoveDriver`](../../src/game/vehicle/VehicleStatic.cpp#L59) | Mount ownership follows the driver slot. Command angles, view position and vehicle orientation remain separate. |

## Limits and verification

The Kejim trail and beam paths cover converted variants. Arbitrary retail effect scripts and station BSET_USE callbacks require separate binding checks. Base remains blocked by its geometry leak. Test partial charge, full capacity, last packet and rapid reuse.

Both SP_misc_shield_floor_unit and SP_misc_ammo_floor_unit bind the power converter handlers. EnergyShieldStationSettings and EnergyAmmoStationSettings agree with the 100/75/50 defaults. A use at 500 ms previously allowed another packet at 600 or a completion sound at 1500. StationReady now requires 601 or 1501 respectively. Each use refreshes the 500 ms loop stop separately. The ammo packet costs up to four once across all pools. Shield transfer also respects the remaining deficit. JK2CombatPolicyTest covers the deadlines and packet calculations, without exercising sound playback.

## Additional responsibility checks

These are source comparisons. An entry naming a native service identifies where execution occurs. It does not qualify every caller or asset.

| ID | Outcast | JKX or SDK | Decision and limits |
|---|---|---|---|
| E08 | [`INV_SecurityKeyCheck`](../../references/OpenJK/codeJK2/game/g_inventory.cpp#L133), [`INV_SecurityKeyTake`](../../references/OpenJK/codeJK2/game/g_inventory.cpp#L105), [`INV_GoodieKeyGive`](../../references/OpenJK/codeJK2/game/g_inventory.cpp#L34) | [`idAI::Killed`](../../src/game/ai/AI.cpp#L2546), [`idPlayer::UpdateWeapon`](../../src/game/Player.cpp#L9129), [`idStaticEntity::Event_Activate`](../../src/game/Misc.cpp#L2717) | Partial. The actor carries def_security_key. A usable security_key panel resolves security_inventory_name in the player inventory. Missing inventory plays failure without consuming the panel. Success disables use, removes one entry and activates source_target. The retail key categories require distinct converted definitions. |
| E09 | [`SP_misc_model_gun_rack`](../../references/OpenJK/codeJK2/game/g_misc_model.cpp#L412), [`SP_misc_model_ammo_rack`](../../references/OpenJK/codeJK2/game/g_misc_model.cpp#L507) | [`PrepareRack`](../../src/tools/q3converter/Q3Convert.cpp#L2841), [`ExportJK2RackItems`](../../src/tools/q3converter/Q3Convert.cpp#L17454), [`jkxArsenalPickup::GiveToPlayer`](../../src/game/jkx/weapon/ArsenalPickup.cpp#L25) | Split. Conversion lays out pickups. A player touch grants the weapon or ammo through the live inventory. A successful export alone cannot establish ammo amounts. |
| E10 | [`func_usable_use`](../../references/OpenJK/codeJK2/game/g_usable.cpp#L96), [`func_wait_return_solid`](../../references/OpenJK/codeJK2/game/g_usable.cpp#L32) | [`PrepareCampaignRunners`](../../src/tools/q3converter/Q3Convert.cpp#L2994), [`idStaticEntity::Event_Activate`](../../src/game/Misc.cpp#L2717) | Partial. The adapter distinguishes frame controls, fields and use brushes. use_cooldown_ms is a duration. Do not equate it with the occupied-volume retry when a removable solid reappears. That retry needs separate qualification. |
| E11 | [`G_RunObject`](../../references/OpenJK/codeJK2/game/g_object.cpp#L93), [`G_BounceObject`](../../references/OpenJK/codeJK2/game/g_object.cpp#L37) | [`jkxSeveredLimb::Capture`](../../src/game/jkx/entity/SeveredLimb.cpp#L211) | Native equivalent for detached parts only. A spawned limb uses Q4 physics. This says nothing about scripted object trajectories or the full retail object roster. |

## Academy comparison

Outcast [`G_SpawnGEntityFromSpawnVars`](../../references/OpenJK/codeJK2/game/g_spawn.cpp#L915) and Academy [`G_SpawnGEntityFromSpawnVars`](../../references/OpenJK/code/game/g_spawn.cpp#L1086). Native dispatch. Translate authored keys into Q4 spawn arguments. Preserve the source game when resolving entity definitions. Source review only.

### Title snapshot at spawn

Deployed portable sentries, separately spawned saber hilts, Force crystals, severed pieces and tripmine beams copy their creator's effective title into their spawn dictionary. Native entity persistence owns the snapshot. The map still owns world effects such as generator fuel. Source checked and built. Save/reload of every detached object remains unverified.

### Yavin dependency audit · 2026-12-12

Academy fire_wall runners 286/333 and 570/618 share effect assets. The two interactive trees on the second map require separate breakable, moving and clip entities. The first map lacks a tree1_runner receiver. [Source evidence](jkx-sp-parity.md#academy-mission-dependencies). Runtime pending.

### Academy interactive trees and effects

Yavin1b pairs 328/329 and 325/326 retain distinct script runners and damage brushes. Native movers carry the falls. Usables, clips and the damage volume retain separate activation. `tools/build/yavin_effects.py` adapts fire wall, mist and splash to BSE. Billboard orientation and curve interpolation remain approximations. The scene passed compilation. Saber activation, traversal, visual fidelity and persistence require gameplay checks.

`STARTOFF | BLOCKCHECK` collision-only usable brushes opt into native AAS generation. `jkxToggleFloor` reserves the hidden volume with an AAS obstacle and releases it on show. Its restore rebuilds the transient obstacle from saved visibility. Check with `tools/tests/jkx_yavin_companion.py --trees runner` using the staged Academy cast.

Yavin1 entity 13 is a suspended no-glow player saber. ReadAcademyScenery keeps its authored origin and angles and WriteCollisionMap emits a noninteractive cinematic prop for the current fixed Jaden loadout. Interactive pickup variants remain separate.

Academy planar batches may contain different UVs at coincident vertices. TexturedBrushSide retains the whole-batch fit where valid, otherwise uses positive overlap of the facing triangles clipped to the original hull. Yavin1 brushes 5055 and 5070 now give distinct UVs at the shared edge of face 238. jkx_yavin_scenery.py checks both and the compiled material families.

Academy suspended hilt (2026-12-12). Yavin1 #13 is a weapon_saber with saberType player and flags 65. code/game/g_main.cpp selects g_saber single_1 by default. FinishSpawningItem in code/game/g_items.cpp resolves its GLM and adds one unit of height before the suspended branch. The converter applies that rule to the cinematic display and validates the staged mesh against single_1.sab. This covers the default hilt only.

Transport close-up (2026-12-12). At 22,912 ms native testMission reported entity 13 visible at (3860, -11, -48), seat 82 at (3896, 0, -64) and Jaden at (3871, -37, -71.75) with BOTH_CIN_10 on both channels. The hilt is still largely obscured by the forearm and chair. The placement check alone cannot establish screen visibility. No shot-specific offset was applied.

Transport platform (2026-12-12). Brush 5318 tops at -64 above the -72 deck. The seated actors' authored -48 source origins imply -72 feet. Native floor clearance restores their seat height without changing the brush, hilt or camera.

Academy SP_func_door (2026-12-12). The converter emits autonomous unflagged doors as editable idDoor brush models, including fast_door sounds. The game keeps them active under the camera. The two Yavin1 hatches each have nine source brushes, speed 400, lip 8, wait 2 and distinct door2_danger and door1_danger surfaces. Scripted and locked variants including Yavin1b #57 remain separate.

<!-- variants -->
## Four-way source candidates

Exact leaf names from cited retail definitions and subsystem entry points. The JKX column includes resident SDK definitions. A dash means no same-name hit. Read the ownership findings above for split functions. All candidates remain unresolved unless reviewed explicitly. See [mode findings](jkx-mp-parity.md).

| Function | JK2SP | JK2MP | JK3SP | JK3MP | JKX / SDK |
|---|---|---|---|---|---|
| `ExitEmplacedWeapon` | [g_active.cpp L1681](../../references/OpenJK/codeJK2/game/g_active.cpp#L1681) | - | [g_emplaced.cpp L893](../../references/OpenJK/code/game/g_emplaced.cpp#L893) | - | - |
| `G_BounceObject` | [g_object.cpp L37](../../references/OpenJK/codeJK2/game/g_object.cpp#L37) | [g_object.c L103](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_object.c#L103) | [g_object.cpp L36](../../references/OpenJK/code/game/g_object.cpp#L36) | [g_object.c L36](../../references/OpenJK/codemp/game/g_object.c#L36) | - |
| `G_RunObject` | [g_object.cpp L93](../../references/OpenJK/codeJK2/game/g_object.cpp#L93) | [g_object.c L161](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_object.c#L161) | [g_object.cpp L91](../../references/OpenJK/code/game/g_object.cpp#L91) | [g_object.c L94](../../references/OpenJK/codemp/game/g_object.c#L94) | - |
| `G_SpawnGEntityFromSpawnVars` | [g_spawn.cpp L915](../../references/OpenJK/codeJK2/game/g_spawn.cpp#L915) | [g_spawn.c L419](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_spawn.c#L419) | [g_spawn.cpp L1086](../../references/OpenJK/code/game/g_spawn.cpp#L1086) | [g_spawn.c L889](../../references/OpenJK/codemp/game/g_spawn.c#L889) | - |
| `G_UseTargets` | [g_utils.cpp L590](../../references/OpenJK/codeJK2/game/g_utils.cpp#L590) | [g_utils.c L299](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L299) | [g_utils.cpp L659](../../references/OpenJK/code/game/g_utils.cpp#L659) | [g_utils.c L618](../../references/OpenJK/codemp/game/g_utils.c#L618) | - |
| `INV_GoodieKeyGive` | [g_inventory.cpp L34](../../references/OpenJK/codeJK2/game/g_inventory.cpp#L34) | - | [g_inventory.cpp L31](../../references/OpenJK/code/game/g_inventory.cpp#L31) | - | - |
| `INV_SecurityKeyCheck` | [g_inventory.cpp L133](../../references/OpenJK/codeJK2/game/g_inventory.cpp#L133) | - | [g_inventory.cpp L129](../../references/OpenJK/code/game/g_inventory.cpp#L129) | - | - |
| `INV_SecurityKeyTake` | [g_inventory.cpp L105](../../references/OpenJK/codeJK2/game/g_inventory.cpp#L105) | - | [g_inventory.cpp L101](../../references/OpenJK/code/game/g_inventory.cpp#L101) | - | - |
| `RunEmplacedWeapon` | [g_active.cpp L1779](../../references/OpenJK/codeJK2/game/g_active.cpp#L1779) | - | [g_emplaced.cpp L1086](../../references/OpenJK/code/game/g_emplaced.cpp#L1086) | - | - |
| `SP_func_door` | [g_mover.cpp L1424](../../references/OpenJK/codeJK2/game/g_mover.cpp#L1424) | [g_mover.c L906](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mover.c#L906) | [g_mover.cpp L1446](../../references/OpenJK/code/game/g_mover.cpp#L1446) | [g_mover.c L1414](../../references/OpenJK/codemp/game/g_mover.c#L1414) | - |
| `SP_misc_model_ammo_rack` | [g_misc_model.cpp L507](../../references/OpenJK/codeJK2/game/g_misc_model.cpp#L507) | - | [g_misc_model.cpp L505](../../references/OpenJK/code/game/g_misc_model.cpp#L505) | - | - |
| `SP_misc_model_gun_rack` | [g_misc_model.cpp L412](../../references/OpenJK/codeJK2/game/g_misc_model.cpp#L412) | - | [g_misc_model.cpp L410](../../references/OpenJK/code/game/g_misc_model.cpp#L410) | - | - |
| `Touch_Multi` | [g_trigger.cpp L164](../../references/OpenJK/codeJK2/game/g_trigger.cpp#L164) | [g_trigger.c L130](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_trigger.c#L130) | [g_trigger.cpp L181](../../references/OpenJK/code/game/g_trigger.cpp#L181) | [g_trigger.c L371](../../references/OpenJK/codemp/game/g_trigger.c#L371) | - |
| `Use_BinaryMover` | [g_mover.cpp L949](../../references/OpenJK/codeJK2/game/g_mover.cpp#L949) | [g_mover.c L563](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mover.c#L563) | [g_mover.cpp L957](../../references/OpenJK/code/game/g_mover.cpp#L957) | [g_mover.c L893](../../references/OpenJK/codemp/game/g_mover.c#L893) | [Mover.cpp L4131](../../src/game/Mover.cpp#L4131) |
| `ammo_power_converter_use` | [g_misc.cpp L2031](../../references/OpenJK/codeJK2/game/g_misc.cpp#L2031) | [g_misc.c L945](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_misc.c#L945) | [g_misc.cpp L2377](../../references/OpenJK/code/game/g_misc.cpp#L2377) | [g_misc.c L1804](../../references/OpenJK/codemp/game/g_misc.c#L1804) | - |
| `emplaced_gun_use` | [g_weapon.cpp L746](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L746) | [g_weapon.c L2910](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2910) | [g_emplaced.cpp L517](../../references/OpenJK/code/game/g_emplaced.cpp#L517) | [g_weapon.c L4740](../../references/OpenJK/codemp/game/g_weapon.c#L4740) | - |
| `func_usable_use` | [g_usable.cpp L96](../../references/OpenJK/codeJK2/game/g_usable.cpp#L96) | [g_mover.c L2008](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mover.c#L2008) | [g_usable.cpp L94](../../references/OpenJK/code/game/g_usable.cpp#L94) | [g_mover.c L3070](../../references/OpenJK/codemp/game/g_mover.c#L3070) | - |
| `func_wait_return_solid` | [g_usable.cpp L32](../../references/OpenJK/codeJK2/game/g_usable.cpp#L32) | [g_mover.c L1969](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mover.c#L1969) | [g_usable.cpp L29](../../references/OpenJK/code/game/g_usable.cpp#L29) | [g_mover.c L3015](../../references/OpenJK/codemp/game/g_mover.c#L3015) | - |
| `fx_explosion_trail_think` | [g_fx.cpp L327](../../references/OpenJK/codeJK2/game/g_fx.cpp#L327) | - | [g_fx.cpp L775](../../references/OpenJK/code/game/g_fx.cpp#L775) | - | - |
| `fx_explosion_trail_use` | [g_fx.cpp L382](../../references/OpenJK/codeJK2/game/g_fx.cpp#L382) | - | [g_fx.cpp L830](../../references/OpenJK/code/game/g_fx.cpp#L830) | - | - |
| `fx_target_beam_fire` | [g_fx.cpp L563](../../references/OpenJK/codeJK2/game/g_fx.cpp#L563) | - | [g_fx.cpp L1011](../../references/OpenJK/code/game/g_fx.cpp#L1011) | - | - |
| `fx_target_beam_use` | [g_fx.cpp L641](../../references/OpenJK/codeJK2/game/g_fx.cpp#L641) | - | [g_fx.cpp L1091](../../references/OpenJK/code/game/g_fx.cpp#L1091) | - | - |
| `shield_power_converter_use` | [g_misc.cpp L1845](../../references/OpenJK/codeJK2/game/g_misc.cpp#L1845) | [g_misc.c L749](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_misc.c#L749) | [g_misc.cpp L2021](../../references/OpenJK/code/game/g_misc.cpp#L2021) | [g_misc.c L1281](../../references/OpenJK/codemp/game/g_misc.c#L1281) | - |
