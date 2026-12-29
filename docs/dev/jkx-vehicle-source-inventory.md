# Vehicles and mounted control

## XC2 shared prerequisites

Campaign grants now distinguish WP_ATST_MAIN and WP_ATST_SIDE through driver position zero. The normal bank transition still owns the switch. No on-foot mounted weapon slots are synthesized. This does not enable arena NPC operators. See [script orders](jkx-mission-source-inventory.md#xc2-shared-prerequisites).

## XC1 closure checks

The Academy SP EjectAll review separates the current and previous pilot from an attached droid. The pinned function does not establish a general passenger sweep. Confirm the unarmed Academy arena walker scope independently of weapon grants. See the [decision register](jkx-sourcemap-qualification.md#xc1-decision-register).

## XC0 dependency review

Reopened Outcast X-wing control, Academy SP passenger ejection and Academy MP unarmed walker orders. These paths now have consumers. Verify each separately from their mounted attacks. See [XC0 review](jkx-sourcemap-qualification.md#xc0-review).

## L2 Academy ownership

The [fighter control predicates](../../src/game/jkx/jk3/vehicle/Fighter.h)
serve both Academy modes. Warm references at `8cc44ce43` connect
`FighterThrottleJK3` and `FighterGroundJK3` to both pilot command paths.
`33f21852c`, `446aba2cb` and `206c6d803` trace the flight and landing rules.
The mount still checks the Academy title and fighter type. Turn and flight
dispatch pass the mode to the yaw and friction decisions.

Campaign input retains integer truncation and its fixed tick scaling. Arena
movement retains fractional throttle and server-only descent. Impact and
hyperspace decisions stay with MP. The direct header move preserves all
16 helper bodies. Recheck control and prediction together at L7.

## Retail boundaries

Source review against OpenJK 260c59c2 and Outcast MP 85f5846. The table separates decision owners from engine services. Live results below cover individual decisions only.

| ID | Outcast SP | Academy SP | MP comparison | JKX boundary |
|---|---|---|---|---|
| VH01 | [G_DriveATST](../../references/OpenJK/codeJK2/game/g_client.cpp#L1396) | [G_DriveATST](../../references/OpenJK/code/game/g_vehicles.cpp#L401) | Neither SP model swap defines MP ownership | Shared driver transfer, specialized inventory and appearance restoration |
| VH02 | [NPC_BSATST_Default](../../references/OpenJK/codeJK2/game/AI_Atst.cpp#L318) | [NPC_BSATST_Default](../../references/OpenJK/code/game/AI_Atst.cpp#L317) | Autonomous decisions separate from prediction | NPC target and component decisions remain open |
| VH03 | No profile loader | [BG_VehicleGetIndex](../../references/OpenJK/code/game/bg_vehicleLoad.cpp#L1635), [SP_NPC_Vehicle](../../references/OpenJK/code/game/NPC_spawn.cpp#L2101) | [Academy MP loader](../../references/OpenJK/codemp/game/bg_vehicleLoad.c#L1415) | Import by block identifier. Runtime mode and title must remain independent of model paths |
| VH04 | No pilot dispatch | [Pilot_MasterUpdate](../../references/OpenJK/code/game/AI_GalakMech.cpp#L265) | No SP pilot policy inferred from usercmd replay | SCF_PILOT can consume the NPC tick before ordinary combat |
| VH05 | Fixed emplacement | Legacy walker and configurable seats differ | Outcast MP emplacements lack Academy piloting | Native [Drive](../../src/game/vehicle/VehicleController.cpp#L50) owns driver registration. JKX must select eligibility and safe exits |

## State and consumers

* Legacy use toggles AT-ST class, hull, shield, view overrides and mounted inventory. Outcast clears both ammo pools and selects Bryar on exit. Restoring a fixed Kyle mesh in Academy would discard customization. A separate Q4 seat can keep the rider identity intact.
* An autonomous walker takes NPC enemy and attack timers as input. Component loss must change available attacks even without a driver. A spawned configurable walker instead reads its own profile and rider commands.
* Academy [speeder](../../references/OpenJK/code/game/SpeederNPC.cpp), [walker](../../references/OpenJK/code/game/WalkerNPC.cpp) and [animal](../../references/OpenJK/code/game/AnimalNPC.cpp) callbacks process forward input, speed in game units per second and orientation separately. Turbo and boarding deadlines use game milliseconds. Native physics owns contact and displacement.
* Pilot loss of enemy requests a jump off when greetEnt exists. Before confusionTime expires a controlled vehicle can enter out-of-control with a 10,000 ms death delay. An established owner returns early. This decision belongs to pilot AI independently of the boss implementation in the same file.
* [Network handoff](jkx-network-source-inventory.md) remains deferred. Academy MP requires a distinct predicted vehicle, pilot command replay and ownership reconciliation on ejection. Stationary emplacement coverage gives no mobile credit.

The SP parser misses conditional movement bodies for [walker](../../references/OpenJK/code/game/WalkerNPC.cpp#L148) and [animal](../../references/OpenJK/code/game/AnimalNPC.cpp#L190). Dashboard mappings use their registration functions until direct indexing works.

## Seat ownership

[CanBoardDriverSeat](../../src/game/jkx/vehicle/Boarding.h) preserves the stationary gun's live driver, enabled vehicle and seat-zero checks. [AddDriver](../../src/game/jkx/sp/vehicle/Emplaced.cpp "jkxEmplaced::AddDriver") retains the local-player restriction and seat attachment. Native Q4 rejects flipped vehicles and arbitrates occupancy. The mixed-title fixture resolves the vehicle override independently of the driver. This extraction confers no mobile boarding credit.

## Native profile batch

[Vehicles](../../src/tools/q3converter/Q3Vehicles.inl "Vehicles") reads effective archive entries, retains authored properties under the veh_ prefix and resolves both equipment slots. [Archive fixture](../../tools/tests/jkx_vehicle_profiles.py) ran the staged client with the installed Academy base. Eight in-scope records, thirteen equipment records and nine deferred records were emitted. The eighteen vehicle files include one comment-only template, seven actual fighters and two deferred creature mounts. Both Swoop records survive. Archive order selects swoop.veh for Swoop and the shadowed record has a distinct export key swoop_red. This does not establish a second selectable retail identifier.

The fixture checks the seven random skins, negative minimum speed, turbo duration and equipment references. These data declarations alone do not spawn actors or qualify movement.

## Swoop material regression

The default skin failed at the first lbody surface in models.shader. [Material planning](../../src/tools/q3converter/Q3Material.cpp "PlanMaterial") required a textured highlight immediately after diffuse. An intervening additive glow is now legal, and the writer locates the actual highlight. The native materials suite checks both stage orders. Staged skeletal conversion then produced the default Swoop mesh with 4/4 clips. Separate default AT-ST and Tauntaun runs resolved 23/23 and 28/28. This measures clip export only.

## Skeletal conversion

[VehicleModels](../../src/tools/q3converter/Q3Vehicles.inl "VehicleModels") derives mesh jobs and animation bindings from each profile. [Staging](../../tools/build/convert_vehicles.py) converted seven Swoop skins, standard and wild Tauntauns and the Academy AT-ST. Re-reading the receipt verified 126 installed files including shared images. Each skin has its own mesh binding and shares the rig's converted clip library. Rider bolts, detachable surfaces, sound and effects still require runtime binding. The Academy AT-ST mesh supplies no evidence about the Outcast asset.

## Driver course

[Course builder](../../tools/build/vehicle_arena.py) uses the existing isolated profile. Its two worldspawns load player_pit and player_jaden respectively. Both native builds generated matching geometry, collision and aas32 CRCs within each title and 7,425 valid probes out of 7,425 at one bounce with surface lights at 3. No campaign map was touched. Vehicle hull route clearance and mounted input remain separate checks.

## Campaign seat handoff

The [mobile seat](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::AddDriver") accepts one eligible driver. The Q4 controller retains occupancy, binding and clear exit responsibility. The [course fixture](../../tools/tests/jkx_vehicle_course.py) used ordinary Use and Jump on the Academy walker. At 2192 ms the seat accepted player1 and the camera moved behind the walker. At 4480 ms Q4 released it without force. This test isolated handoff, before throttle integration. Moving transfers, direction gates, pilot ownership and destruction remain open.

## Legacy walker travel

[Outcast](../../references/OpenJK/codeJK2/game/g_active.cpp#L2604) and [Academy](../../references/OpenJK/code/game/g_active.cpp#L4616) suppress movement while BOTH_RUN1START has more than 100 ms left. [RunPrePhysics](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::RunPrePhysics") applies the gate to Q4 monster displacement. Use the vehicle converter with --outcast for the separate 23-clip rig. Each family uses the rider's own character underneath the hidden seat.

In the driver course both configurations moved 332 units under 2400 ms of forward run input. The Outcast driver occupied the seat from 2176 to 5424 ms, Academy from 2192 to 5456 ms. Both restored on-foot view after Jump. No autonomous, equipment, hull-on-slopes or damage claim follows. Legacy third-person range is 240. Pitch-dependent height, view fade and exit weapon selection remain open.

## Configurable travel

[Profile commands](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::ProcessMoveCommandsJK3") scale acceleration and deceleration by the [SP time modifier](../../references/OpenJK/code/game/bg_pmove.cpp), 60 times seconds per tick. Player yaw follows the SP rider. Academy MP angle interpolation remains separate. [Native checks](../../tools/tests/native/JK2CombatPolicyTest.cpp) cover acceleration, reverse, coast, caps and the strict turbo recharge boundary.

The staged course fixture passed Use, 2400 ms of run-forward and Jump on the Academy walker, Swoop and Tauntaun. Camera X advanced 714.2, 1777.3 and 995.7 units respectively. A separate walker run reloaded a moving save, continued driving and exited normally. This checks seat survival only. The first Swoop trace exposed oscillating height (0.3 to 39.2 units on a flat lane). Landing, mount animation, combat and non-player steering remain unqualified.

## Independent Academy spawns

The native vehicle-actors task joins the eight retained profiles to CLASS_VEHICLE NPC records by identifier. NPC width sets the radius and height sets the total vertical extent. The Swoop uses 24 by 32, the walker 80 by 272 and both Tauntauns inherit 16 by 64. The Swoop exposes seven skin choices selected at spawn. Use convert_vehicles.py with --academy to publish the actor batch separately from the meshes.

The course now supplies only an entity definition, placement and diagnostic keys. Use, travel and normal release passed on Swoop, Tauntaun and the configurable walker (including reload). The fixture did not select a mesh or inject a hull. The walker resumed with reduced speed during the input gap. Matching command replay across that gap is unverified.

## Flat hover correction

Academy's PM_Friction scales vertical momentum too, and PM_AirMove clears wish velocity above support. Friction alone still produced 13.2 to 30.0 units at cruise. Applying Q4's vertical hoverpad damping to the support trace before lift settled at 27.2 units. Seven samples at 900 units/sec spanned 25.4 to 27.2. The course now rejects more than two units of variation at cruise. This qualifies the flat lane only.

## Destruction and driver restoration

[Academy damage](../../references/OpenJK/code/game/g_combat.cpp#L6390) rolls a 4000 to 5500 ms armor-depletion deadline. [EjectAll](../../references/OpenJK/code/game/g_vehicles.cpp#L1315) honors killRiderOnDeath. [Killed](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::Killed") posts the deadline through Q4's saved event queue. Survivors complete the native exit before normal Q4 vehicle teardown. Legacy walkers retain Q4 destruction pending separate review.

With --destroy --restore, the Swoop fired once at 9456 ms (deadline 9454), releasing the rider with the saber equipped. The configurable AT-ST fired once at 9408 (deadline 9395), correctly retaining the driver for lethal teardown per its explicit flag. The original unconditional survival expectation was wrong. Tauntaun death at 5152 ms immediately released a surviving rider. These tests cover direct lethal damage, without blast damage, component loss or fire effects.

## Classic instrument checks

The [mounted HUD](../../src/game/jkx/sp/hud/Vehicle.inl "jkxClassicHud::DrawVehicleHud") uses the vehicle title for its instruments. The player panel follows the existing campaign dispatch. The native vehicle-hud batch produces the seven original Academy images and a material file. The --hud course captures confirm the Outcast blue health frame, Academy health and speed ticks, and separate player panels on the exposed rides. Speed readings come from the commanded speed. The Academy legacy overlay, independent shield and ammo channels, targeting and Stock presentation remain open.

All five family runs passed the seat sequence on this build. The independent 250 ms sample clock sometimes includes an extra sample during initial lift (25.1 units). The flat hover test measures the last four cruise samples against the 27-unit support plane, with a two-unit maximum spread. The captures revealed an elevated exposed rider and excessive walker camera elevation. Those require separate attachment and view checks.

## Animated seats and camera correction

[AttachRiders](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::AttachRiders") poses the authored *driver origin from [GLM tag weights](../../src/tools/q3converter/Q3Vehicles.inl "VehicleTags"). The former unjointed seat applied the eye offset as well as a driver offset. The corrected seat uses the origin joint and a posed point on body or lower_spine. The chase camera follows the rider for exposed seats and applies walker height relative to the vehicle. On existing installs run convert_vehicles.py --academy and convert_yavin.py character-refresh with the same --academy and --q4 roots. The latter refreshes six character declarations only.

All six Jaden declarations now resolve 57 VS/VT aliases each. The 720p --hud checks show a seated Twi'lek on Swoop and Tauntaun, and visible walkers with both the Outcast and Academy configurable camera offsets. Camera Z for the Outcast test changed from 496.2 to 300.2. Seat release returned each player to a walking view. The camera pitch and animated entry/transfer, attacks, and unsupported rider skeletons still need separate checks.

### Pilot acquisition and control

[PilotMasterUpdate](../../src/game/jkx/jk3sp/vehicle/Pilot.inl) lets Academy pilots with a live enemy select a reachable, available speeder within 1000 units. Native AAS handles the approach. At less than 80 units the NPC requests the same seat as a human. Pilot steering uses opponent velocity, flanking deadlines and turbo eligibility. No pilot policy applies to Outcast or MP.

The course fixture recorded selection at 1344 ms, entry at 4704 ms and pursuit from X -1700 to X 109.8 for an Academy hazard trooper on three medium runs and one each on easy and hard. The player relocated after acquisition. These repeatable runs cover a straight approach and pursuit only. Contention, obstacle avoidance, attacks, interrupted orders and mounted NPC restore still need separate checks.

### Academy mounted shots

The unlinked ground profiles follow SP g_weapon.cpp FireVehicleWeapon and g_vehicles.cpp recharge. The native converter emits animated muzzle influences and direct and splash definitions. [UpdateWeapons](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::UpdateWeapons") replenishes one unit at a time and advances the next muzzle only after launch. The SP player speeder multiplier is 20. A pilot uses the unscaled definition.

The isolated 16 ms course recorded four 256 ms-spaced AT-ST shots alternating tags 1 and 2, followed by one alternate from 4. Primary ammo read 49, 49, 48, 48 with recharge and alternate read 19. Save/load during subsequent travel restored the seat. The human Swoop fired eight times at 112 ms intervals with 1996 remaining. The first pilot launch originally started below the lane at Z -10.7. A native trace from inside the hull now rejects the blocked muzzle until Z 0.6 at 5040 ms. Tests assert launch order and timing, not impact damage or visual parity. Projectile presentation still uses the shared emplacement base. Camera convergence, mounted saber actions and profile effects remain open.

### Legacy walker combat

The two SP G_DriveATST paths start on the main gun. Both g_client implementations attach the front pair to *flash1 and *flash2 and the side guns to *flash3 and *flash4. The native converter now resolves each title's four tags independently. The [legacy attack owner](../../src/game/jkx/sp/vehicle/Walker.inl "jkxMount::ATSTAttack") uses the shared 640-unit horizontal threshold, 128-unit advance threshold and 500 to 3000 ms visible attack delay from AI_Atst.cpp. A gun loses eligibility after more than 40 points attributed to its joint. Native tests cover the inclusive boundary, one or both side guns gone and the alternate draw.

JK2 and JK3 course runs both fired from 1, 2, 3 and 4 in order using attack, alternate and weapon cycle. Handling the impulse in the player initially failed because the occupied seat bypasses EvaluateControls. The mount now samples the position sequence before the native seat advances it. The Academy exit still selected Bryar after cycling, pending an independent rider handoff check.

At medium the Outcast autonomous test launched from 4 at 1328 and 3552 ms and 1 at 6384 ms after advancing. Academy also selected 3 at 1312, 4 at 3328 and 1 at 5136 ms. These traces verify launch and range switching. The AI uses a visible hostile scan and direct movement. Authored patrol, navigation around obstacles, component hit delivery through the native hull, visible surface damage, pain, effects and impact balance remain open. No campaign spawners were exercised.

### Rider weapon handoff and remaining profiles

[ExitWeapon](../../src/game/jkx/sp/vehicle/Walker.inl "jkxMount::ExitWeapon") selects from the vehicle title. A successful mobile exit consumes the seat impulse sequence. With both weapons owned, cycling banks and leaving now produced Bryar in Outcast and E-11 in Academy at 8336 ms. Without the E-11 the Academy fixture retained the saber. The retail WP_NONE fallback remains open. On the staged SP course the remaining Swoop profiles (cin, mp, mp2 and red) and WildTauntaun passed the seat, forward travel and dismount gates. WildTauntaun also passed mid-travel restore. The mp suffix names an asset and gives no multiplayer credit.

### Paired pilots and recovery

The two-pilot fixture uses a map script to give opposing hazard troopers their enemy orders. It leaves seat selection, approach, boarding and firing to the actors. Without orders this fixture did not establish mutual hostility. A transient console script could not be recompiled by the native save loader. The fixture therefore keeps the authored order function available through reload.

[PilotSteerVehicle](../../src/game/jkx/jk3sp/vehicle/Pilot.inl) distinguishes movement distance from firing distance and implements the close flank direction blend and requested speed. Applying that request directly to each bike generated positive feedback between two AI drivers (6889 units/s recorded). The native handoff now limits realized speed to the vehicle profile and updates facing at the mounted NPC turn rate. The speed bound is a deliberate execution difference from a literal SP BUTTON_VEH_SPEED override.

Two normal medium runs recorded 42 and 35 launches per opposing rider, both boarding once at 2976 and 2992 ms. A save/load run also retained both riders and resumed fire without a second boarding or an early shot against the saved cooldown. The fixture checks sampled speed against 900 and 1900 units/s. The solo pilot covered X -1700 to 114.5. Opponent designation, flank and firing requests are separate from hit verification. These results do not qualify mutual damage, ram decisions, blocked pursuit or extended loss of visibility.

### Native spawn dispatch

[WriteCampaignVehicles](../../src/tools/q3converter/Q3Map.cpp "WriteCampaignVehicles") translates immediate SP misc_atst_drivable and NPC_Droid_ATST through distinct drivable and autonomous owners. Academy NPC_Vehicle defaults to Swoop and resolves supported internal identifiers case-insensitively. Conversion translates the retail hull bottom at -24 to the native foot plane. It retains source entity index, yaw, flags and positive health. Delayed NPC targets, spawn scripts and unsupported profiles are counted as deferred. Other flags, skin overrides and campaign callbacks still require mission-level verification.

The synthetic RBSP fixture emitted three Academy actors and deferred two, emitted two Outcast walkers, and emitted zero in arena mode. A Tauntaun authored at 1 2 32 became 1 2 8. This is native fixture evidence only. No campaign map was rebuilt.

### Directional boarding

The seat reserves occupancy immediately. Academy player input waits for the clip-dependent release deadline in the saved vehicle state. Native fixtures cover left, right and rear approach choices. On the staged course the Swoop chose BOTH_VS_MOUNTJUMP_L at 2240 ms and released at 2700 ms. WildTauntaun chose BOTH_VT_MOUNT_B at 2192 ms and released at 3102 ms. The course rejects motion commands or shots before release. Ordinary Tauntaun travel with reload and the configured walker destruction reload also ran. Moving transfers and interrupted boarding remain unqualified.

### Pilot contact expiry

[PilotUpdateEnemy](../../src/game/jkx/jk3sp/vehicle/Pilot.inl "jkxNPC::PilotUpdateEnemy") follows [Pilot_Update_Enemy](../../references/OpenJK/code/game/AI_GalakMech.cpp#L369) after steering or approaching. The first update installs the 20 s deadline. Checks every 1000 to 2000 ms renew it within 1000 units or on a clear shot trace to the distant opponent or their mount. Q4 accepts a clear segment to the endpoint even if a seated target has suppressed collision. Expiry queues pilot removal. Only an occupied, matching ride is released and removed. An unowned approach target is excluded by the current controller test, reviewed in source only.

The staged --loss --restore run recorded approach at 1344 ms and boarding at 3664 ms. After moving the target behind the low gate and reloading mid-timeout, loss and forced release both occurred once at 24112 ms. The pilot continued requesting 900 units/s at Y -328.2 against the gate until timeout. This verifies expiry and exposes the remaining blocked steering case. The printed speed is the command, not measured displacement.

## Integrated course results

The current disposition below supersedes earlier open questions only where a later test exercised the same condition. The dashboard tracks eight partial responsibilities across ten applicable SP cases. Nine decisions belong to JKX and one combines the campaign gate with Q4 driver admission and exit clearance. Both SP titles share the legacy seat and autonomous walker paths. Academy specializes profile movement, animal and speeder decisions and pilot tactics. Q4 provides native driver binding, collision, AAS, animation and saved events. No vehicle MP implementation or campaign qualification is claimed.

| Area | Staged evidence | Still open |
|---|---|---|
| Import | Five Swoops, two Tauntauns, configurable walker, separate Outcast walker assets. Six Jaden libraries resolve 61 rider aliases each. | Scripted spawns, variant skin selection, equipment effects and nonstandard pilot rigs. |
| Control | Use, forward and Jump on both legacy walkers and eight Academy profiles. Swoop ramp traversal, moving jump exits, directional entry, interrupted animal boarding and unoccupied pack travel passed. Moving Swoop transfers passed both directions with a compatible pilot. | Banks, obstructed exits, pilot saber choices, animal alert flight and long routes. |
| Combat | Both legacy banks, configurable walker and Swoop launches. Three medium autonomous walker runs per title. Paired pilot reload, gate detour, contact expiry, stationary target damage, walker component masks and lateral player rams passed. | Projectile joint attribution, damage effects, pilot ramming and hit rates, multiple obstacles, extended tactics and loss of control. |
| Presentation | Seated rider and camera checks on four profiles, Classic gauges, primary ammunition row, projected reticle, style handoff, shift and flyby requests. | Empty ammunition, targeting colors, exhaust, damage effects, Stock visuals and full camera transitions. |
| Regression | Native policy, material and synthetic map checks. Shared controller stayed in the unified module. | Live stationary gun, mixed-title occupants and multiplayer regression. No campaign or stock maps tested. |

After adding contact expiry, the medium solo pilot boarded at 4704 ms and reached X 114.5. In the paired reload run the two drivers boarded at 2976 and 2992 ms and the trace contained 56 and 50 launches. These are requests accepted by the launch path. They do not measure hits. The course remains deliberately strict about single seat assignment and cooldown continuity across reload.

### Mounted obstacle avoidance

The earlier gate stall is resolved on the course. [PilotAvoidObstacles](../../src/game/jkx/jk3sp/vehicle/Pilot.inl) is a JKX decision using Q4 hull sweeps. Raven calls STEER::AvoidCollisions on the walking approach. Its mounted steering does not establish this detour algorithm. The pilot probes lateral clearance in vehicle widths, suppresses attack and turbo while turning around a blocker, and stops when neither side clears. This does not plan multi-obstacle routes.

The former loss fixture now fails its old expiry assertion because pursuit succeeds. The --detour --restore regression requires passage outside the gate and return to the target lane. After reload the bike reached X -1596.5 Y 1124.7 against the target at -1600 1150. The independent --loss --restore case puts the observer beyond the sealed perimeter and recorded zero speed followed by one release at 24112 ms. --pair --restore also passed with 56 and 50 launches.

### Primary ammunition feedback

[DrawVehicleHud](../../src/game/jkx/sp/hud/Vehicle.inl "jkxClassicHud::DrawVehicleHud") uses the first bank capacity until the first shot writes rounds1, then reads the same saved count as UpdateWeapons. [CG_DrawVehicleHud](../../references/OpenJK/code/cgame/cg_draw.cpp#L1120) leaves the upper and lower dual rows disabled. The active five-tick primary row uses partial opacity. Staged Classic --hud --fire checks passed on Swoop and walker. The walker trace recorded 48 primary and 19 secondary rounds after firing. The lower right row was visible on the mounted capture. Depletion to zero and targeting indicators remain unqualified.

### Unoccupied animals

[AnimalDefault](../../src/game/jkx/jk3sp/vehicle/Animal.inl "jkxMount::AnimalDefault") and [AnimalUpdateLeader](../../src/game/jkx/jk3sp/vehicle/Animal.inl "jkxMount::AnimalUpdateLeader") follow Academy [AI_Animal](../../references/OpenJK/code/game/AI_Animal.cpp#L158) for the unoccupied decision. Join below 800, leave beyond 1000 and follow to 100 units. Of eleven leader outcomes eight choose a walk neighbour, one wanders and two wait. Movement orders last 3 to 10 seconds and waits 2 to 6. JKX starts with a standing interval before the first choice. Native aas32 neighbours, local hull checks and floor support replace Raven's waypoint and steering services. Direct follower steering, initial idle and fixed wander distance differ from retail. Long-route recovery, separation, charm and threat handling remain incomplete.

The --herd --restore trace showed 68 samples per animal and traversed areas 10, 41 and 28. The follower moved from -2000 -768 to 1044.3 -377.5 and the leader from -1650 -768 to 1120.9 -390.7. The mounted restore trace released at 5456 ms and resumed autonomous sampling at 5504 ms. Both standard and wild variants passed boarding and exit.

### Posed impact and ramp traversal

Academy [FireVehicleWeapon](../../references/OpenJK/code/game/g_weapon.cpp#L1018) retains the muzzle direction because both [camera and lead hooks](../../references/OpenJK/code/game/g_weapon.cpp#L836) are empty. [Client bolt evaluation](../../references/OpenJK/code/cgame/cg_players.cpp#L7644) uses negative Y. [VehicleTags](../../src/tools/q3converter/Q3Vehicles.inl) now retains all three weighted vertices for muzzle tags. [LaunchShot](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::LaunchShot") poses the tag through the native animator. Rerun convert_vehicles.py --academy with the same archive and Q4 roots to regenerate the required declarations.

With the rider looking down 32 degrees the old Swoop spent a round but the stationary target stayed at 1500 health. The staged --impact fixture now records 1500 to 1300 on one shot and 1999 rounds. The configurable walker records 1500 to 1425 and 49 rounds. Paired reload, configured walker alternate fire and Outcast legacy firing passed. This does not establish AI hit rates.

The --ramp input originally stopped at X 1046 before the downslope ended. Extending the same forward input to 5400 ms passed the elevated platform at X -514 Z 149.4 and returned to X 1719 Z 17.8. Bank handling and landing reactions remain separate.

### Lateral contact

[StartStrafeRam](../../src/game/jkx/jk3sp/vehicle/Speeder.inl "jkxMount::StartStrafeRam") applies the [SP speed gate](../../references/OpenJK/code/game/SpeederNPC.cpp#L121) to measured velocity. A tap under 300 ms above 400 units/s requests eight steering-locked updates. [Collide](../../src/game/jkx/jk3sp/vehicle/Speeder.inl "jkxMount::CollideJK3SP") uses Q4 contact and the [same-profile lateral test](../../references/OpenJK/code/game/g_active.cpp#L799). JKX remembers the struck vehicle to suppress repeated push on continuing contact. A pilot in close flank range evaluates the 1 in 3 draw below 150 units at 1 to 3 second intervals. That AI draw is source-only.

Native checks cover 299 and 300 ms and speed 400 versus 401. On the course a 96 ms tap at 900 units/s triggered one contact 48 ms after launch in each direction. The left victim moved from Y -672 to -636. The right victim moved from -864 to -900 across reload after contact, without a repeated launch or hit. Paired pilot reload still passed. Impact effects, audio, airborne cases and the zero-hover cinematic model remain open.

### Moving jump exits and rider poses

[RunPrePhysics](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::RunPrePhysics") applies [SP jump exit](../../references/OpenJK/code/game/g_vehicles.cpp#L2350) before the generic delayed Q4 exit. With no valid transfer, a lateral request at speed keeps the rider seated. A straight jump must pass native exit clearance before receiving half the measured velocity plus 225 vertical units/s. The two --jump-off tests held the seat on sideways input and released on the next jump. The Swoop produced 450 0 225.1, the Tauntaun 160 0 225. Both views rose after release and settled at Z 60.2 on foot. The left ram trace recorded BOTH_VS_LEANL clip 26 then idle 18. The elevated course exercised air 12 and idle 18. The support flag switched repeatedly on the descending ramp. Crash clips, takeover and jump-specific channel continuity remain open.

### Legacy walker component state

[DamageWalkerArmsSP](../../src/game/jkx/sp/vehicle/Walker.inl "jkxMount::DamageWalkerArmsSP") attributes joint damage to the actual weighted mesh. Both converted rigs bind head_concussion_charger to r_gun and head_light_blaster_cann to l_gun. Above 40 per side the native saved surface mask hides that mesh only. The retail [driver gate](../../references/OpenJK/code/game/g_weapon.cpp#L1239) checks the charger for primary and light blaster for alternate. [NPC selection](../../references/OpenJK/code/game/AI_Atst.cpp#L235) checks blaster for primary and charger for alternate. Both SP titles have this distinction.

The --components jk2 and jk3 runs with --restore fired muzzle 3 at 40 damage, suppressed mesh bit 0x80 at 41, reloaded, rejected 3 and fired 4. After the other side took 41 damage the mask became 0x90 and only muzzle 1 fired. These tests use joint-directed native damage. They verify the render mask and firing gates, not projectile joint attribution or debris effects. The normal medium Academy autonomous encounter still switched from side to main.

### Interrupted boarding

The [course fixture](../../tools/tests/jkx_vehicle_course.py) applies lethal mount damage after Use but before the recorded boarding deadline. It requires a single reservation, destruction with an empty seat, no vehicle movement command, an on-foot view beyond the old deadline and resumed forward travel.

| Profile | Board / deadline (ms) | Destroyed (ms) | Forward travel after release |
|---|---|---|---|
| Tauntaun, --family animal --interrupt-boarding --restore | 2176 / 3086 | 2368 | 245.2 units |
| Wild Tauntaun, --family wild --interrupt-boarding | 2160 / 3070 | 2336 | 243.8 units |

Both runs used the Academy course. This covers immediate animal destruction. Armored mounts use delayed destruction, so those results do not establish an immediate interruption for a Swoop.

### Rider hand transfers

Academy SpeederNPC.cpp and AnimalNPC.cpp choose a hand change on opposing lateral input before a same-hand strike. The native character importer now retains both directions for each family. The six staged character declarations each gained four transfer aliases through convert_yavin.py character-refresh. Map geometry and lighting are unchanged.

### Exposed rider saber

On the course, board with a single saber equipped, select the saber again after boarding, then attack. Left or right input selects the side. Holding through a crossover starts the next cut. Select the saber again to return to the vehicle gun. This uses the existing weapon impulse. Combat while starting with another weapon, automatic enemy-side selection and pilot saber choices remain open.

[AttachRiders](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::AttachRiders") arbitrates with the vehicle gun and turbo. [RiderAttack](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::RiderAttack") follows [SpeederNPC](../../references/OpenJK/code/game/SpeederNPC.cpp#L918), [AnimalNPC](../../references/OpenJK/code/game/AnimalNPC.cpp#L924) and [PM_CheckInVehicleSaberAttackAnim](../../references/OpenJK/code/game/bg_pmove.cpp#L14630). A hand transfer is outside the cut window. The player's saved hand determines the live hilt binding, because weapon recreation defaults to the right joint.

Both --family speeder and --family animal with --saber --restore ran right cut, left transfer, left cut, right transfer, right cut, idle and dismount. Left deadlines stayed at 6490 and 6964 ms respectively. The first animal reload restored the wrong joint. Correcting it exposed self-damage at 6656 and destruction at 6848 ms. The sweep now skips its owner's occupied vehicle. The repeat released normally at 9552 ms. The speeder --saber --impact fixture recorded two 100 damage passes on a 150 health trooper before corpse contacts. This checks contact, not retail damage totals. The regular --fire regression still passed.

### Classic mounted reticle

[GetNominalShotRay](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::GetNominalShotRay") separates the projected aim ray from camera offset and projectile direction. [Academy](../../references/OpenJK/code/cgame/cg_draw.cpp#L3040) traces from the vehicle for a hidden driver and the eye for an exposed unarmed or saber rider. [Outcast](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1812) uses the weapon muzzle. The legacy walker uses its selected primary muzzle in JKX. The two ignored entities are the mount and driver.

The staged --reticle test switched Classic to Stock, then Classic with the crosshair disabled, then Classic enabled. Only the two enabled intervals produced projections. Both legacy walkers projected at 319.8 by 249.4, the configurable walker at 320 by 250.9, the exposed Swoop at 320 by 208.8 and the Tauntaun at 320 by 237.7 in virtual screen units after settling. No self hits occurred. This measures draw calls and ownership, not the appearance of the Stock cursor.

### Speeder world impacts

Academy [DoImpact](../../references/OpenJK/code/game/g_active.cpp#L904) scales the hit by mass, normal alignment, toughness and turbo. [Collide](../../src/game/jkx/jk3sp/vehicle/Speeder.inl "jkxMount::CollideJK3SP") uses measured velocity before Q4 slide clipping. This is a same-tick sample. The 200 ms debounce, 2000 ms direct-hit gate and rider pose deadline survive in saved entity fields. Initially only occupied Swoops contacting world geometry selected this path. Other collisions retain native handling.

Before the change, sustained throttle into the east wall left all 2000 health. The staged --crash run produced one hit at 9712 ms at 900 units/s, 30 damage, 1970 health. BOTH_VS_LAND began at 9728, ended at 10228 and idle resumed at 10240. No repeated wall damage occurred. The ramp and paired pilot reload passed. The landing pose covers an unarmed, grounded, non-turbo rider. At that revision armed reactions, out-of-control damage and rare terminal impact choices remain unqualified.

The right ram reload initially logged 5040 twice because the save preceded the contact and the game advanced before load. The fixture now saves 208 ms after input and requires the contact before the save. Left and right each logged one 5040 hit across reload with final victim Y -636 and -900 respectively.

### Occupied mount sounds

The [native importer](../../src/tools/q3converter/Q3Vehicles.inl) resolves the cues in [Academy boarding](../../references/OpenJK/code/game/g_vehicles.cpp#L767) and [animal turbo](../../references/OpenJK/code/game/AnimalNPC.cpp#L244). Eight profiles bind soundOn, five bind soundLoop and two bind soundTurbo, sharing five mono PCM samples. The retail Swoop and red Swoop reference sound/vehicles/swoop/sb_revup.mp3. Neither that sample nor its WAV counterpart is installed. The converter diagnoses both references, emits no substitute, and still fails malformed present assets. The SP exit path clears the loop. A declared soundOff field alone does not establish a playback call.

The --sound course logs showed the configurable walker hatch at 2324 ms, Tauntaun boarding at 1201 ms and turbo at 1724 ms. Swoop --restore logged the 2995 ms looping sample and 2507 ms boarding cue once each, then one loop stop at dismount. These are native duration and request checks with muted output. Audibility, balance, continuous playback across restore, shift and flyby timing remain unverified.

### Armed Swoop recovery

[AttachRiders](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::AttachRiders") selects the terrain pose. [RiderAttack](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::RiderAttack") resolves the hand and protects committed cuts and hand changes per Academy SpeederNPC.cpp AnimateRiders. The native animator owns the landing deadline.

The staged --armed-crash right and left runs held LAND_SR and LAND_SL respectively with 40-unit blades, recovering to the matching idle by 9504 and 11600 ms. In --armed-crash cut the 10192 ms impact left ATR_S active through the last sample before its 10378 deadline. No delayed landing interrupted recovery. All three and the unarmed control lost 30 health at 900 units/s. The mounted hand-change reload passed. Armed air and bank variants still need live checks.

### Shift and flyby playback

Academy [movement](../../references/OpenJK/code/game/g_vehicles.cpp#L2125) and [lateral rams](../../references/OpenJK/code/game/SpeederNPC.cpp#L137) share a 1–4 second shift deadline on the mount. The pilot's [close pass](../../references/OpenJK/code/game/AI_GalakMech.cpp#L550) plays on the vehicle with a separate 2 second pilot gate. The [player projection](../../references/OpenJK/code/game/AI_GalakMech.cpp#L127) uses a native shot trace and a stationary emitter at the obstruction. These are Academy SP decisions. The MP shift call is a TODO in the reference.

Native conversion produced three flyby and fourteen shift bindings. Both Swoop profiles supply soundShift instead of the parser's soundShift1. A slot one draw therefore stays silent. The muted --crash run logged shift 4 at 3552 ms and a 1358 ms cue at X 3071.8 at 8752, ahead of the 9712 wall contact. The cut test logged two cues 1072 ms apart. In --pair --restore the east pilot emitted a 1750 ms flyby at 3024 and both pilots fired after loading. The speeder loop reload and animal turbo checks passed. Ram-triggered audio and listening quality remain unverified.

### Pilot animation capabilities

The [native actor converter](../../src/tools/q3converter/Q3Academy.cpp) binds mounted poses for infantry when present in their own animation library. Five generated models expose BOTH_VS_MOUNTTHROWEE (Saboteur, Gran, Tusken, Noghri and Boba Fett). The armored hazard and rocket rigs have zero BOTH_VS clips. They still use the native seat without a rider pose.

In --pilot-clips the Saboteur with an explicit pilot flag acquired the Swoop at 1344 ms, played MOUNTJUMP_L from 3120 to the 3580 deadline, entered IDLE at 3584 and fired at 3904. This verifies a capable rig independently of default pilot eligibility.

### Moving seat handoff

Academy SP [G_CanJumpToEnemyVeh](../../references/OpenJK/code/game/g_vehicles.cpp#L150) and [AnimateRiders](../../references/OpenJK/code/game/SpeederNPC.cpp#L711) implement the jump and old pilot deadlines. Neither Outcast path supplies this action. The MP branch excludes the SP handoff. [JumpToEnemyVeh](../../src/game/jkx/jk3sp/vehicle/Transfer.inl "jkxMount::JumpToEnemyVeh") selects the closest active adversary targeting this player, since Q4 players lack the SP enemy pointer. It requires compatible animations. The seat changes through Q4 events after physics. The old pilot is bound temporarily without a second controller. The SP safe jump cache has no independent priming caller in the reviewed source. JKX checks every attempt. Cinematic slow motion and forced death poses remain open.

The staged --transfer left course had two pilots at 900 units/s, 58.9 units apart. The player took the other seat at 5376, the pilot left at 6784 and mounted idle resumed at 7440. Right --restore saved after the handoff at 5392. One throw resolved at 6800, one abandoned mount expired at 15392 and the player exited normally. The wrong direction failed the check and caused a lateral ram on release. Native boundary assertions cover both directions and strict distance, height, speed and dot tests. This initial ownership test also found lost momentum during the throw.

### Swoop transfer momentum

[PM_AirMove](../../references/OpenJK/code/game/bg_pmove.cpp#L2929) requests saved velocity for boarding or loss of control. [MoveSpeeder](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::MoveSpeeder") uses that horizontal request with the same hover trace, support damping and native slide response as ordinary driving. [DoImpact](../../references/OpenJK/code/game/g_active.cpp#L924) reduces toughness to one percent for an uncontrolled bike. A qualifying lethal world impact [ends the delay](../../references/OpenJK/code/game/g_combat.cpp#L6393). JKX cancels the 10 second event before posting immediate destruction at the physics boundary.

Previously the captured bike stopped at X -1133.1 during the throw. After correction the positions bracketing the animation were 2015.5 units apart for left and 2013.7 for right with mid-throw restore. The two abandoned bikes struck the wall at 10400 and 10352 ms respectively. Both were destroyed on impact with no second event through the original deadline. The restored pilot was released at 6768 against a 6760 deadline. The death trace also reported missing joints in the inherited jk2_humanoid articulated figure for the Saboteur. Matching the exact death pose and ragdoll is still open.

In --transfer away at matching 900 units/s, the 58.9-unit approach kept both drivers seated and the lateral ram began on release. The ramp, mid-cut crash, forward jump exit and two-pilot reload passed again after sharing the hover path. The paired run retained 56 and 50 launches.

### Pilot reactions to rams and confusion

Academy SP [Pilot_Steer_Vehicle](../../references/OpenJK/code/game/AI_GalakMech.cpp#L582) gives a slide or lateral ram priority over flanking. The pilot drives straight for at least 500 ms. Native hull avoidance can still intervene. [ProcessMoveCommands](../../references/OpenJK/code/game/SpeederNPC.cpp#L424) requires reverse input, ground support, expired turbo and more than 25 degrees of bank. JKX applies the 0.8 horizontal decay through the existing hover path. Both MP and SP sources have slide decisions. The SP pilot and its no-motion timeout are exclusive to Academy SP here.

In --transfer brake a left tap initiated a ram at 5472. The enemy maintained yaw -0.2 through 5984 against a 5972 deadline. Reverse input produced a slide at -32 degrees at 5536 and released at 5792. The native policy assertions check exact time, bank and turbo boundaries.

[Master update](../../references/OpenJK/code/game/AI_GalakMech.cpp#L265) distinguishes lost enemies during confusion from ordinary departures. The --transfer confused fixture injected the existing confusion deadline and cleared the pilot's enemy. The released Swoop accelerated to 1125 units/s at 5376 and struck the wall at 9312. This tests the response, not the player cast. The right transfer still passed through reload.

## Academy animal reactions and Mind Trick

The staged Academy course ran a player rank-one Mind Trick at 1808 ms. With a mid-effect reload, the animal held X = -1800 and speed zero from 2000 through 11760, then resumed at 137.5 units/s by 12752. Both herd and mounted animal reloads passed. Reproduce with `jkx_vehicle_course.py --reactions --restore`, `--herd --restore` and `--family animal --restore`. Long routes, terrain transitions and alert-driven flight remain unqualified.

## Displaced pilot death and figure handoff

Academy SP SpeederNPC.cpp AnimateRiders requests BOTH_DEATHBACKWARD1 after displacing the pilot. Neither Outcast variant has the Swoop transfer, and Academy MP SpeederNPC.c does not request this death clip. [PilotThrown](../../src/game/jkx/jk3sp/vehicle/Pilot.inl "jkxNPC::PilotThrown") now supplies the available clip to native lethal damage. Q4 owns death playback and articulated physics. The native converter assigns the Academy humanoid figure to infantry using that skeleton. The calves include the ankle joints because that skeleton lacks the separate Outcast toe segments. Armored rigs remain separate.

The earlier Saboteur figure warning is resolved. The staged course checked all 54 joints exactly once on Saboteur, Gran, Noghri, Tusken and Boba Fett. With --transfer left the Saboteur was released at 6784 ms against 6776. With --transfer right --restore the release was at 6800 against 6792. Each reached backward death frame 40 once without unknown or unassigned joints. These checks cover clip selection and handoff, leaving hinge calibration and visual motion ungraded.

## Swoop accelerator exhaust

Academy SP g_client.cpp registers numbered exhausts. SpeederNPC.cpp starts and stops the burner on nonzero longitudinal input. Both Outcast variants lack the Swoop. Academy MP has separate predicted turbo effects. [UpdateExhaust](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::UpdateExhaust") uses the seated command, animated tag triangles and a private random stream. The converter reads the burner cylinder, texture and 50 ms cadence for all five variants. Q4 renders one transient mesh for both ports. This approximates the retail random interpolation and runs independently of turbo ignition.

The dedicated course ran --family speeder --restore and --family red. At 2704 ms both ports were active and the standard model's first sampled plume extended from local X -48.8 to -57.5. After load, input resumed and both stopped at 5072. Red started at 2672 and stopped at 5056. Dynamic spawn still logs non-preloaded declarations. Traces verify geometry submission and direction, not visual equivalence.

## Vehicle destruction effects

Academy SP g_vehicles.cpp stops exhaust and dispatches the configured explosion at terminal death. The SP profiles select swoop_explosion or ship_explosion2. Outcast lacks both vehicle paths. Academy MP does not consume these SP declarations. The [native converter](../../src/tools/q3converter/Q3VehicleEffects.inl "VehicleBurst") binds fx_death and snd_death. Q4 rvVehicle::Killed owns their playback at the hull center on removal. This is native execution with a different origin from retail. The two definitions convert 10 and 15 particle spawners respectively plus a flash, shake and the authored sound. Native timing approximates shader animation and nonlinear envelopes. The smoke wave has zero endpoints and needs a wave envelope. Ring cylinders, model debris and ground marks remain open.

With --destroy --restore, Q4 logged one Swoop effect at 9.632 s after ejection and one ship effect at 9.408 s for the occupied walker. The Tauntaun negative control produced neither. The check counts BSE starts. It does not verify audible output or individual particle appearance.

## Swoop banking and ground transitions

Academy SP PM_SetVehicleAngles applies slope pitch in steps of at most ten degrees, pitches up to -15 in flight and banks against transverse velocity. ProcessOrientCommands preserves takeoff yaw velocity, capped at 15 degrees per tick. The SP interpolation loop is disabled. Neither Outcast title has this vehicle and Academy MP computes a separate frame-scaled banking rate. [SetVehicleAngles](../../src/game/jkx/jk3sp/vehicle/Speeder.inl "jkxMount::SetVehicleAngles") uses the native hover trace and keeps incline pitch out of horizontal drive. Strafe rams retain roll ownership. The last heading change uses the existing saved entity dictionary.

The staged --bank input reached -28.6 and +45 degrees and played LEANL, LEANR and IDLE. The --ramp input measured -9.5 on the incline and -15 in flight before returning to lane height. The --transfer brake check held the opponent's heading for 512 ms. Left ram and paired pilot reloads passed. Turning takeoffs, water and oblique slopes still need live checks.

## Mounted pilot side fire

Academy SP Pilot_Steer_Vehicle selects the mounted gun above 0.95 forward alignment. Inside 2000 units, absolute alignment below 0.60 draws the blaster and below 0.20 permits a shot. The Outcast variants do not have this pilot dispatcher, and the Academy MP rider path is separate. [PilotSteerVehicle](../../src/game/jkx/jk3sp/vehicle/Pilot.inl "jkxNPC::PilotSteerVehicle") uses the existing NPC attack and attachment with a separate refire deadline. [AttackRanged](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::AttackRanged") uses Academy FireWeapon's lateral axis, one-in-six aim correction and spread. Q4 provides the pose, projectile and saved actor state. The opponent's horizontal heading determines the side for flanking, ramming and rider fire, independently of bank. Opposing headings still need live comparison.

The first check exposed inherited alternate fire on a Saboteur. After separating the pilot request, --sidearm left and --sidearm right --restore fired primary E-11 once at 3584 ms with 350 ms refire. Lateral velocities were +1137.1 and -1137.9. The corresponding left and right clips started at 3600. The reload resumed forward vehicle fire without repeating the sidearm shot. Paired pilots launched 56 and 50 vehicle shots across reload. This verifies direction and resource path, not accuracy or damage. Armored rigs still lack rider clips.

## Swoop turbo ignition

Academy SP SpeederNPC.cpp starts turboStartFX at each exhaust on accepting boost. The [converter](../../src/tools/q3converter/Q3VehicleEffects.inl "VehicleBurst") reads all three particle groups, the delayed ring and the sound from the retail burst. The caustic1 shader samples caustic2. JKX uses Q4 world-space bursts at the posed ports and one sound per vehicle. Continuous attachment during particle decay and the separate ships/jet used by MP profiles remain open. Neither Outcast variant has the Academy boost rule.

In the staged course, --family speeder --turbo --restore started two bursts 15.1 units apart and one sound at 8528 ms. The same 10528 ms deadline survived reload and a second boost request. The red profile reached 1900 with the same two-second duration. The walker destruction reload still dispatched its single death effect. Audio balance was not evaluated in the muted session.

## Autonomous walker patrol

Both SP versions of AI_Atst.cpp check for an enemy first. ATST_Patrol checks stealth and walks to UpdateGoal. The idle branch runs NPC_BSIdle, which also follows an assigned goal. Academy MP has NPC_AI_Atst.c with its own dispatcher. Outcast MP has no equivalent. The new [ATSTPatrol](../../src/game/jkx/sp/vehicle/Walker.inl "jkxMount::ATSTPatrol") applies only to autonomous SP walkers. The vehicle accepts the same jkxStartNavGoal and jkxNavGoalStatus events that the ICARUS translator emits. It uses N07 marker identity and hull completion, native movement and the SDK scripted no-progress timeout. A retained enemy takes precedence. Combat pauses progress accounting. A missing marker fails the task.

Before this change the staged Academy walker printed JKX_NAVGOAL_REQUIRES_AI and returned -1 for both calls. The --patrol course gave both titles a marker 600 units ahead with radius 32. Outcast reported success at 3856 ms and Academy at 3872 ms after mid-route restore. Both finished 28 units short of center and fired at 4656 ms after notarget was cleared. The separate medium autonomous runs switched from side to main fire in both games. This supersedes the earlier missing direct patrol finding. Obstacle routing with the walker hull, full stealth evaluation, combat preemption of an active patrol and campaign spawners still need qualification.

With --idle, both walkers followed the marker in view of a hostile player while look_for_enemies was disabled. The second marker directly overhead failed with status -1 after the one-second test watchdog. Both acquired the player only after the script re-enabled scanning. The Outcast idle case included save/load. Repeating the Academy patrol after restore completed at 3856 ms, one frame earlier than the first trial.

## Vehicle navigation hulls

Both SP ATST_Hunt and ATST_Patrol delegate to NPC_MoveToGoal. Academy SP Pilot_Steer_Vehicle drives from the rider's tactical request. Academy MP has separate vehicle prediction and NPC_AI_Atst, while Outcast MP lacks either vehicle family. JKX keeps route execution native. The AT-ST needs 80 by 80 by 272 clearance. Swoops occupy 48 by 48 by 32 above a 30-unit hover gap. Neither can use the player hull as proof of clearance.

The [course builder](../../tools/build/vehicle_arena.py) accepts --navigation-only for unchanged courses. Standalone runAAS floods from the existing start because fixture vehicles spawn dynamically. Both titles produced 74 walker areas and Academy produced 77 Swoop areas, with geometry CRCs matching their respective native .proc files. The converter emitted use_aas for all five Swoops. This qualifies the navigation data only.

## Walker gate routing

[RouteToGoal](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::RouteToGoal") uses native reachable areas, point projection and WalkPathToGoal for the configured vehicle hull. Both SP walkers use the resulting heading for patrol and pursuit, retaining independent sight and attack checks. Patrol measures progress toward intermediate points because a detour can initially increase distance to the marker. Without navigation data the former direct drive remains available. No multiplayer steering or serialized structures changed.

Before routing, --gate jk3 stopped at Y -344.2 and failed at 6272 ms. With routing, --gate jk2 and --gate jk3 --restore crossed west of the low roof and arrived at (-1617.5, 736, 0.2) at 9616 ms. Both began in area 9 and ended in 60. The Outcast idle reload retained the unreachable-height timeout. On the unobstructed Academy medium hunt the gun selection and timestamps matched the earlier run (1328, 3808, 6656, 7424 ms). Static patrol clearance was exercised. The blocked hunt check below covers combat. Moving obstructions remain open.

## Mounted pilot route selection

Academy SP Pilot_Goto_Vehicle uses NAV and STEER on foot. Pilot_Steer_Vehicle supplies mounted tactical intent. The [mounted avoidance decision](../../src/game/jkx/jk3sp/vehicle/Pilot.inl "PilotAvoidObstacles") is a JKX adaptation to native Q4 collision. Neither Outcast variant has these pilots. Academy MP's predicted rider path is separate. This supersedes the earlier single-obstacle restriction.

The original --gates pilot requested speed 900 while pinned at X -1816.2 through the final sample. Q4's CM_MAX_TRACE_DIST limits swept hulls to 4096 units. Beyond that limit the result has a zero normal and cannot supply a tangent. The pilot now tests within the native limit, queries the complete route using the Swoop hull and checks the next leg against the live collision world. Local steering remains available for obstacles absent from AAS. Reaching the target with the leading edge of the hull no longer counts a wall behind it as an intervening obstacle.

An intermediate run of --detour --restore stopped at Y 989.3 after the player moved against the perimeter. The corrected run reached Y 1223.5 and fired at 7408 and 7520 ms after crossing. The longer --gates --restore cleared both gate walls and crossed the target lane. Route selection is recomputed from native position and target after loading. These fixtures verify pursuit, not braking distance or exact steering equivalence.

Both long pursuits cleared the two gates. The standard run ended at X 2834.2 and the reload run at X 2856.8, beyond the player placement at X 2600. Paired pilot reload preserved counts of 56 and 50 mounted shots. Right-side fire occurred once at 3584 ms. The out-of-bounds target test released the pilot at the loss deadline of 25264 ms.

## Walker pursuit across cover

In --hunt-gate the walker acquired a visible opponent before the player relocated across the low gate. No patrol marker was assigned. Both autonomous walkers crossed outside the gate's footprint and continued attacking on the far side. Outcast's last route sample was (-1651.6, 674.7) and Academy's was (-1651.5, 674.6) after a mid-hunt reload. Both first fired at 1328 ms and recorded six shots each. This checks retained pursuit and combat resumption, not target damage, continuous target tracking through occlusion or dynamic traffic.

## Crossing traffic

Academy SP Pilot_Goto_Vehicle calls STEER::AvoidCollisions while approaching on foot. Pilot_Steer_Vehicle drives from the tactical target and allows intentional rams. The [crossing check](../../src/game/jkx/jk3sp/vehicle/Pilot.inl "PilotCrossingTraffic") is a JKX adaptation for moving mounts absent from the compiled AAS. Q4 supplies nearby entities, current velocities and bounds intersection. The controller checks relative travel over the profile's braking interval and yields without changing the pursuit target. It excludes the opponent and committed strafe rams and leaves airborne motion alone. No Outcast or Academy MP driver policy is changed.

The baseline --traffic trial held 900 at X -1224.2 for two successive samples while the walker crossed at X -1160. In --traffic --restore, yielding started at X -1888.1. Requested speed fell from 806.4 to 38.4 before returning to 900. The walker reached its patrol marker, the pilot resumed pursuit and neither reported vehicle contact. Reload during braking did not issue another yield. This covers perpendicular traffic. Multi-vehicle queues and opposing autonomous traffic remain unverified.

## Pilot reversal braking

Academy SP Pilot_Steer_Vehicle requests throttle at long range regardless of heading. The native JKX rider previously held full cruise through a 180-degree reversal. [PilotBrakeForTurn](../../src/game/jkx/jk3sp/vehicle/Movement.h "PilotBrakeForTurn") is a JKX steering specialization, not a retail equivalence claim. It suppresses fresh boost and throttle while the planar pursuit heading is behind the bike. The vehicle uses its ordinary reverse-input braking increment, clamped to zero to prevent backing up or starting a banked slide. Hold-direction, flank speed matching, obstacle steering, active rams and airborne motion retain their own decisions. The deliberately aligned close charge against an opponent on foot remains eligible. The player and both multiplayer variants do not consume the pilot request.

In --pilot-brake the original four speed samples after the target reversed were all 900. With the change, at 7248 ms the pilot requested braking at alignment -1.00. The next samples at 7264, 7504, 7760 and 8000 ms were 880.8, 592.8, 823.2 and 900.0. The same speeds and positions were observed with --restore mid-turn. Both pilots in --pair --restore retained 56 and 50 mounted shots. This checks turning and recovery, not a fixed stopping distance near the opponent.

The combined build also passed the restored crossing and two-gate pursuit. The slide-brake fixture kept the pilot heading from 5488 to 6000 ms and ended the opposing slide at 5808 ms.

### Opposing traffic

Academy SP Pilot_Steer_Vehicle handles pursuit while Pilot_Goto_Vehicle uses avoidance on foot. [PilotPassOpposing](../../src/game/jkx/jk3sp/vehicle/Pilot.inl "PilotPassOpposing") is an additional JKX mounted decision using native hull sweeps. It reserves a rightward offset relative to the original heading until the other mount passes. An obstructed lane retains yielding. Combat targets remain excluded. Neither Outcast variant has this pilot path and Academy MP prediction is separate.

On the dedicated course, two allied riders pursuing opposite goals previously issued 256 yields and stopped about 661 units apart. With --opposing each passed once and reached opposite sides beyond X ±1960. With --reverse-order --restore both requests preceded the reload, then at 5008 ms the riders were at X +54 and -53 with lateral separation 94.7 and speed 900 each. No traffic contact was logged. Narrow two-way passages without passing space remain unresolved.

### Queued pilot braking

[Traffic scan](../../src/game/jkx/jk3sp/vehicle/Pilot.inl "PilotCrossingTraffic") considers the closest occupied, aligned speeder ahead even at rest. [Follow speed](../../src/game/jkx/jk3sp/vehicle/Movement.h "PilotFollowSpeed") limits closing speed by remaining hull clearance and leader velocity. At cruise the headway includes half a braking interval for a sudden stop. The mount retains its normal braking increment and clears the request on dismount. This is JKX policy for Academy SP using Q4 collision and velocity, additional to the retail pursuit rules described under Opposing traffic. It adds no Outcast or MP behavior.

In the original three-swoop course run the front stopped while the middle and rear still commanded 57.6 and 132.0 units/s. Matching leader speed without braking headway led to contact at 5376 ms. With headway, --queue and --queue --reverse-order --restore both selected middle behind front and rear behind middle. At 11504 ms X positions were -108.6, -254.0 and -354.2 with speeds 0, 0 and 0.1. All three subsequently passed X 2400 without logged vehicle contact. Mixed vehicle lengths, blocked passing lanes and opposing convoys remain unqualified.

### Vehicle outcome reconciliation

The earlier eight-partial count predates the course results above. This review credits the same autonomous walker choice in both SP titles. [ATSTAttack](../../src/game/jkx/sp/vehicle/Walker.inl "jkxMount::ATSTAttack") selects a surviving bank. Projectile attribution to individual joints and complete rider restoration remain separate gaps.

Academy boarding covers immediate family selection and seat transfer. [ProcessMoveCommandsJK3](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::ProcessMoveCommandsJK3") handles configurable walker commands and speeder acceleration, steering and turbo deadlines. Animal gait and unoccupied recovery have course evidence. [PilotMasterUpdate](../../src/game/jkx/jk3sp/vehicle/Pilot.inl "jkxNPC::PilotMasterUpdate") selects a seat, steers in pursuit and exits on enemy loss. Confusion adds the abandoned bike response. The later traffic tests extend pursuit evidence only.

Six of eight Academy decisions and one of two Outcast decisions meet their registered outcomes. Complete profile dependencies and legacy rider inventory restoration remain partial. No campaign map or multiplayer qualification follows from the dedicated arena.

## Four-way control review

Source evidence only. The block IDs below use the responsibility followed by .sp.1 for mapped SP decisions. Missing MP routes have no synthetic target. Raven's Academy release d71d53e uses game/g_vehicles.c and game/bg_vehicleLoad.c in SP. The register follows OpenJK 260c59c2's C++ names for those release bodies. JK2MP 85f5846 has fixed gun control, which supplies neither a mobile driver handoff nor the Academy profile loader. No new runtime results are claimed.

### Vehicle legacy

**JK2SP** G_DriveATST switches class on use. JKX acquires the native seat before resetting side guns and releases it before clearing rider state. Raven restores Kyle and selects the Bryar. OpenJK changes the model copy signature. Native seat release leaves weapon restoration to the rider. Check exit with a saber selected.

**JK3SP** G_DriveATST switches model on use. The JKX seat keeps the configured player behind the walker and clears mount actions after successful removal. Raven and OpenJK restore player, remove both walker weapons and select blaster or none. JKX keeps the guns on the walker. Check both inventories and the restored Jaden skin on exit.

VH01 maps the toggle. The similarly named JKX DriveATST only consumes motion input after control transfers. Neither multiplayer release uses the legacy SP player swap.

### Vehicle autonomous

**JK2SP, JK3SP** Both SP dispatchers attack an existing enemy, optionally assigning a chase goal, then choose patrol or idle without one. RunPrePhysics delegates the autonomous tick before occupied control. JKX scans eligible targets at 250 ms intervals and calls ATSTPatrol on target loss even when scanning is off. A pending marker can still move the walker. Compare a queued marker with look_for_enemies off and on.

**JK3MP** Raven NPC.c at 1303 asserts and comments out the AT-ST behavior switch. OpenJK NPC.c activates the default, patrol and hunt route to NPC_BSATST_Default. JKX has no Academy MP autonomous walker dispatch. This is a missing OpenJK path, not an active original attack. Check a networked AT-ST separately from predicting its driver.

VH02 follows the mapped dispatch into [ATSTAttack](../../src/game/jkx/sp/vehicle/Walker.inl "jkxMount::ATSTAttack"). AAS routing and the opaque sight trace replace the NPC movement and visibility services. The OpenJK change is in the caller, even though Raven already supplied the attack function.

### Vehicle profile

**JK3SP** BG_VehicleGetIndex delegates to VEH_VehicleIndexForName. JKX resolves equipment first, then walks the vehicle blocks at conversion time. Only supported walker, speeder and Tauntaun records become definitions. Compare block names differing from filenames and verify an unsupported fighter stays outside the mount set.

**JK3MP** Academy MP uses a shared vehicle index to resolve configuration for game and prediction. The SP converter does not establish a shared MP index. A converted SP definition cannot drive MP movement replay. Compare client and server profile selection when mounted prediction exists.

VH03 distinguishes profile data from a network identity. Neither Outcast variant looks up Academy vehicle blocks.

### Vehicle boarding

**JK3SP** SP_NPC_Vehicle defaults to swoop. WriteCampaignVehicles selects a campaign definition before Spawn establishes the mount. AddDriver rejects unavailable seats before playing a side-dependent boarding clip. Targeted NPC spawners and spawn scripts are counted as deferred in conversion. Check a triggered spawn against an immediate default swoop before testing occupancy.

**JK3MP** Raven codemp/game/g_spawn.c at 552 and OpenJK register SP_NPC_Vehicle. The MP spawner defaults to swoop and handles wait and delay. WriteCampaignVehicles returns immediately for MP. No mobile MP seat is created by that path. Check delayed spawn, two simultaneous driver requests and replicated occupancy once the MP spawner is implemented.

The SP_ prefix on SP_NPC_Vehicle means spawn. Excluding the MP registration on the basis of that prefix would hide a missing route.

## Academy motion and pilot review

In d71d53e the SP callbacks are in SpeederNPC.c, AnimalNPC.c and WalkerNPC.c. Follow the function table assignments into ProcessMoveCommands. The separate AnimalNPC.cpp class in that release is not the active table. OpenJK 260c59c2 uses the .cpp files for SP and retains .c under codemp. The movement constants below survive that change. Each SP motion block maps to the shared command consumer, while MP requires its own prediction and authority path.

### Vehicle speeder

**JK3SP** SpeederNPC.c at 278 computes an airborne increment. JKX samples hover support, checks turbo and banked slide before ordinary throttle and applies the yaw-directed request through Q4 physics. Both use 40 percent of normal acceleration in flight. JKX uses zoom for turbo and pilot speed limits can supersede throttle. Compare identical held input on a ramp, in flight and on landing with and without a slide.

**JK3MP** Raven and OpenJK codemp use the reduced flying increment and alternate attack turbo in ProcessMoveCommands. No JKX MP vehicle command replay consumes them. Check server and client speed across loss of hover contact and turbo expiry after seat prediction exists. On-foot command replay cannot cover this.

### Vehicle animal

**JK3SP** G_SetAnimalVehicleFunctions in AnimalNPC.c at 976 installs movement and animation callbacks. JKX dispatches from the occupied seat using VH_ANIMAL, then selects the gait after the speed update. Raven applies the walking cap after turbo expires. JKX caps non-running speed at 27.5 percent outside turbo and requests turbo with zoom. Compare the exact expiry tick, reverse gait and rider release.

**JK3MP** AnimalNPC.c selects turbo from alternate attack and clamps walking after the turbo deadline. JKX has no mounted animal replay. Verify predicted gait and the first clamped speed at turbo expiry after replicated rider control exists.

### Vehicle walker

**JK3SP** G_SetWalkerVehicleFunctions in WalkerNPC.c at 484 installs the walker command callback. RunPrePhysics dispatches occupied configurable walkers after the legacy path. JKX applies grounded motion through native physics. Raven caps walking after acceleration. JKX reduces the maximum passed to VehicleSpeedJK3 to 27.5 percent when run is released. Compare release at maximum forward speed and reversal before assuming equivalent limits.

**JK3MP** WalkerNPC.c also limits walking speed in the MP movement callback. Neither the legacy seat nor SP control feeds MP vehicle prediction. Compare walk and run command replay and rider transfer when configurable MP walkers exist.

### Vehicle pilot

**JK3SP** Pilot_MasterUpdate in AI_GalakMech.cpp handles lost enemies before vehicle search. The Academy Think guard yields the tick only when PilotMasterUpdate accepts control. No suitable ride releases the previous approach and permits ordinary behavior. Raven requests upward input 128 on opponent loss. OpenJK changes that to 127. JKX uses native exit and a separate confused-vehicle response. Check a blocked exit and a stolen ride while an unrelated move order is active.

VH04 maps the early return in [Think](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Think") leading to [PilotMasterUpdate](../../src/game/jkx/jk3sp/vehicle/Pilot.inl "jkxNPC::PilotMasterUpdate"). A campaign pilot decision cannot establish bot behavior in either MP title.

## Consolidated discovery scope

### Scope vehicle-death-delay

**Schedule vehicle destruction from override and profile delays** · `vehicle.death-delay`

A destruction deadline precedes removal and can change when a rider must escape. Configuration lookup in vehicle.profile and seat release in vehicle.boarding do not decide that deadline.

- **JK2SP** · excluded · Outcast SP uses the legacy G_DriveATST path without Academy vehicle profiles.
- **JK2MP** · excluded · Outcast MP handles the walker through usingATST without Academy vehicle profiles.
- **JK3SP** · applies · StartDeathDelay receives immediate, default and explicit delays from vehicle state changes. `game/g_vehicles.cpp:StartDeathDelay`
- **JK3MP** · applies · StartDeathDelay sets the MP vehicle deadline with override and profile fallback. `game/g_vehicles.c:StartDeathDelay`

Discovery evidence in [native active equipment discovery](jkx-player-source-inventory.md#native-active-equipment-discovery).

### Scope vehicle-fighter-landing

**Classify a stopped fighter as landed** · `vehicle.fighter-landing`

The surface and speed predicate affects orientation and damage while an actor remains aboard. This deferred aircraft scope extends beyond vehicle.boarding.

- **JK2SP** · excluded · Outcast SP uses the legacy G_DriveATST path without Academy vehicle profiles.
- **JK2MP** · excluded · Outcast MP handles the walker through usingATST without Academy vehicle profiles.
- **JK3SP** · applies · FighterIsLanded combines support and speed for fighter control. `game/FighterNPC.cpp:FighterIsLanded`
- **JK3MP** · applies · FighterIsLanded also gates collision and missile handling of a grounded fighter. `game/FighterNPC.c:FighterIsLanded`

Discovery evidence in [native npc context discovery](jkx-npc-source-inventory.md#native-npc-context-discovery).

### Scope vehicle-fighter-turn

**Limit fighter pitch and yaw by speed and control mode** · `vehicle.fighter-turn`

The fighter steering limits use profile and alternate-control decisions independent of vehicle.speeder and vehicle.walker.

- **JK2SP** · excluded · Outcast SP uses the legacy G_DriveATST path without Academy vehicle profiles.
- **JK2MP** · excluded · Outcast MP handles the walker through usingATST without Academy vehicle profiles.
- **JK3SP** · applies · BG_VehicleTurnRateForSpeed computes overrides while BG_UnrestrainedPitchRoll declines free rotation. `game/bg_pmove.cpp:BG_UnrestrainedPitchRoll`, `game/bg_pmove.cpp:BG_VehicleTurnRateForSpeed`
- **JK3MP** · applies · Fighter orientation consumes turn-rate overrides and the alternate-control predicate. `game/bg_pmove.c:BG_UnrestrainedPitchRoll`, `game/bg_pmove.c:BG_VehicleTurnRateForSpeed`

Discovery evidence in [native movement discovery](jkx-player-source-inventory.md#native-movement-discovery).

### Scope vehicle-mp-impact

**Resolve vehicle impact severity and exemptions** · `vehicle.mp-impact`

Ordinary contact damage does not decide vehicle mass scaling, collision partner exemptions or flight behavior. Review the vehicle branch separately from player.collision-impact.

- **JK2SP** · excluded · Outcast SP uses the legacy G_DriveATST path without Academy vehicle profiles.
- **JK2MP** · excluded · Outcast MP handles the walker through usingATST without Academy vehicle profiles.
- **JK3SP** · applies · DoImpact in g_active.cpp checks both vehicle identities and profile mass before vehicle damage. `game/g_active.cpp:DoImpact`
- **JK3MP** · applies · Slide movement routes vehicles to PM_VehicleImpact and checks fighter landing state. `game/bg_slidemove.c:PM_VehicleImpact`

Discovery evidence in [native movement discovery](jkx-player-source-inventory.md#native-movement-discovery).

### Scope vehicle-mp-walker-boxes

**Maintain dedicated walker head and leg hitboxes** · `vehicle.mp-walker-boxes`

The legacy usingATST hitbox lifecycle changes shot collision independently of player movement and vehicle.autonomous component attack choices. The two MP definitions differ in reachability.

- **JK2SP** · excluded · G_DriveATST swaps the SP rig without the MP usingATST shot proxies.
- **JK2MP** · applies · ClientThink_real enables CONTENTS_NOSHOT and calls ATST_ManageDamageBoxes for living walker users. `game/g_misc.c:ATST_ManageDamageBoxes`
- **JK3SP** · excluded · Academy SP uses actor and vehicle models independently of the MP shot proxies.
- **JK3MP** · excluded · The call in g_active.c is commented out in favor of server Ghoul2. The retained definition does not establish a live MP hitbox path. `game/g_misc.c:ATST_ManageDamageBoxes`

Discovery evidence in [native npc context discovery](jkx-npc-source-inventory.md#native-npc-context-discovery), [scope vehicle mp walker boxes](jkx-vehicle-source-inventory.md#scope-vehicle-mp-walker-boxes).

### Scope vehicle-oriented-hull

**Choose static or orientation-dependent vehicle collision bounds** · `vehicle.oriented-hull`

Hull dimensions and orientation affect trace feasibility before movement. network.vehicle-replay covers ownership and reconciliation, independently of this collision decision.

- **JK2SP** · excluded · Outcast SP uses the legacy G_DriveATST path without Academy vehicle profiles.
- **JK2MP** · excluded · Outcast MP handles the walker through usingATST without Academy vehicle profiles.
- **JK3SP** · applies · Fighter Update passes the parent mins and maxs to BG_FighterUpdate for the landing probe. This is the static bounds path. G_VehicleTrace forwards those extents without the MP orientation adjustment. `game/FighterNPC.cpp:BG_FighterUpdate`
  - JKX `bfbc90e79` · blocked · BG_FighterUpdate passes static parent extents to G_VehicleTrace for landing. Q3Vehicles.inl explicitly defers fighters, so walker and speeder hulls cannot establish this probe or the separate MP rotation rule.
- **JK3MP** · applies · BG_VehicleAdjustBBoxForOrientation selects dynamic bounds for fighters and fliers and static bounds for other dimensioned profiles. `game/bg_pmove.c:BG_VehicleAdjustBBoxForOrientation`

Discovery evidence in [native movement discovery](jkx-player-source-inventory.md#native-movement-discovery).
- **JK3SP** · missing. VehicleRecords (71b552bb3) rejects fighter blocks before profile generation. WriteCampaignVehicles also checks NPC_type against its ground roster (dec19491f). No imported fighter reaches BG_FighterUpdate behavior.

## JKX reverse discovery of vehicle deadlines

[Killed](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::Killed") schedules destruction after 4,000–5,500 ms for the delayed path. Legacy walkers and animals resolve immediately. [AbandonSpeeder](../../src/game/jkx/jk3sp/vehicle/Transfer.inl "jkxMount::AbandonSpeeder") uses 10,000 ms on rider transfer. Both support vehicle.death-delay. Neither verifies arbitrary profile overrides. The traffic and passing decisions under vehicle.pilot-traffic extend retail steering and stay outside matched gameplay totals.

## JKX reverse scope

### Reverse vehicle-pilot-traffic

**Steer mounted pursuers through occupied lanes** · `vehicle.pilot-traffic` → `vehicle.pilot`

The JKX braking and passing rules refine pilot pursuit. Queue spacing and retained right-hand lanes are native traffic adaptations and add no separate Raven target.

- **JK2SP** · excluded · Outcast walkers lack the mounted pursuit pilot.
- **JK2MP** · excluded · No configurable vehicle pilot.
- **JK3SP** · applies · The pilot selects a steering command for a pursuit destination. JKX adds contact prediction to that command. `game/AI_GalakMech.cpp:Pilot_Steer_Vehicle`
- **JK3MP** · excluded · Vehicle command prediction does not run the campaign pursuit pilot.

JKX caller evidence in `reverseDiscovery` under `vehicle.pilot-traffic` covers `jk3sp`.

### Reverse vehicle-strafe-ram

**Turn a brief lateral input into a speeder ram** · `vehicle.strafe-ram`

The lateral tap commits a timed ram separately from ordinary steering. Only the two-argument campaign implementation is live. The alternate compile branch returns false.

- **JK2SP** · excluded · No rideable speeder.
- **JK2MP** · excluded · No speeder command path.
- **JK3SP** · applies · Test approach speed and start the requested directional ram. `game/SpeederNPC.cpp:VEH_StartStrafeRam@1`
- **JK3MP** · excluded · SpeederNPC.c retains a VEH_StartStrafeRam stub returning qfalse with no game caller.

JKX caller evidence in `reverseDiscovery` under `vehicle.strafe-ram` covers `jk3sp`.

### Reverse vehicle-weapon-recharge

**Replenish mounted ammunition on the weapon recharge deadline** · `vehicle.weapon-recharge`

Each weapon bank owns a lastAmmoInc clock. Firing and reaching maximum capacity affect the next eligible increment independently of steering.

- **JK2SP** · excluded · Fixed AT-ST weapons have no configurable vehicle recharge bank.
- **JK2MP** · excluded · Emplacements use separate ammunition policy.
- **JK3SP** · applies · Advance ammunition when the configured recharge interval elapses. `game/g_vehicles.cpp:Update`
- **JK3MP** · applies · Compare server command time with the weapon bank deadline and enforce the profile cap. `game/g_vehicles.c:Update`

JKX caller evidence in `reverseDiscovery` under `vehicle.weapon-recharge` covers `jk3sp`.

## Retail-first discovery

### Retail first motion

Trace command restrictions and mounted control separately from native movement execution. Actor, rider and vehicle ownership require independent comparison.

- supporting `vehicle.autonomous` · JK2SP × 5, JK3SP × 5 · `ATST_Attack`, `ATST_Idle`, `ATST_Ranged`. Choose patrol or pursuit, acquire a firing opportunity and request walker weapons through AT-ST behavior.
- new `vehicle.walker-components` · JK2SP × 4, JK3SP × 4 · `ATST_PlayEffect`, `G_ATSTCheckPain`, `NPC_ATST_Pain`, `NPC_ATST_Precache`. Use pain location and component state for walker weapon damage and precached destruction effects.
- supporting `systems.save` · JK3SP × 8 · `sg_export@1`, `sg_import@1`, `sg_import@4`. Paired campaign save import and export methods serialize animation, player or vehicle data. Member encoding is not a new game decision.
- new `vehicle.family-dispatch` · JK3MP × 2, JK3SP × 1 · `G_CreateAnimalNPC`, `G_SetAnimalVehicleFunctions`. Instantiate the animal family and assign the animal callback table for the configured vehicle.
- supporting `vehicle.death-delay` · JK3MP × 1, JK3SP × 1 · `DeathUpdate`. Handle loss of the animal and the rider during its death update.
- supporting `vehicle.animal` · JK3MP × 4, JK3SP × 4 · `AnimalProcessOri`, `AnimateVehicle`, `ProcessOrientCommands`, `Update`. Update animal orientation and body gait from movement state.
- excluded · JK3MP × 1 · `VEH_StartStrafeRam`. The Academy MP entry explicitly returns false. It does not activate the campaign strafe ram.
- new `vehicle.family-dispatch` · JK3MP × 2, JK3SP × 2 · `G_CreateSpeederNPC`, `G_SetSpeederVehicleFunctions`. Construct the configured speeder and install its family callbacks.
- unresolved · JK3SP × 1 · `VEH_StartStrafeRam@2`. The timed overload requires a verified caller. The ordinary Update call targets the shorter overload.
- supporting `vehicle.speeder` · JK3MP × 2, JK3SP × 2 · `ProcessOrientCommands`, `Update`. Advance speeder steering and motion updates.
- new `vehicle.family-dispatch` · JK3MP × 3, JK3SP × 2 · `G_CreateWalkerNPC`, `G_SetWalkerVehicleFunctions`, `RegisterAssets`. Resolve walker data, assets and family handlers before use.
- supporting `vehicle.boarding` · JK3MP × 1, JK3SP × 1 · `Board`. Specialize boarding for a configured walker before handing control to the driver.
- supporting `vehicle.walker` · JK3MP × 2 · `ProcessOrientCommands`, `WalkerYawAdjust`. Adjust walker yaw in the orientation command path.
- new `vehicle.rider-pose` · JK3MP × 1, JK3SP × 1 · `AttachRidersGeneric`. Supply generic rider attachment when the vehicle family delegates seat alignment.
- supporting `vehicle.profile` · JK3MP × 15, JK3SP × 16 · `BG_ClearVehicleParseParms`, `BG_VehicleLoadParms`, `vfieldcmp`. Import vehicle and mounted weapon parameters, defaults and lookup indices and install generic handlers before family-specific callbacks.
- excluded · JK3MP × 1 · `G_CanJumpToEnemyVeh`. Academy MP returns zero for jumping to another vehicle. No transfer can follow this stub.
- unresolved · JK3MP × 1, JK3SP × 1 · `G_AttachToVehicle`. Direct G_AttachToVehicle helper lacks a verified live caller. Do not equate it with the active AttachRiders callback.
- supporting `vehicle.death-delay` · JK3MP × 1, JK3SP × 1 · `DeathUpdate`. Update the destruction deadline before releasing riders.
- new `vehicle.shield-state` · JK3MP × 1, JK3SP × 1 · `G_VehUpdateShields`. Translate current vehicle shield strength into presentation state at initialization and after damage.
- new `vehicle.surface-damage` · JK3MP × 6, JK3SP × 6 · `G_FlyVehicleDestroySurface`, `G_SetVehDamageFlags`, `G_VehicleSetDamageLocFlags`. Resolve the impacted region, update damage flags and detach qualifying ship surfaces on destructive hits.
- new `vehicle.damage-volume` · JK3MP × 1, JK3SP × 1 · `G_VehicleDamageBoxSizing`. Update the effective vehicle damage box from forward, rear and side clearance probes.
- supporting `vehicle.oriented-hull` · JK3MP × 1, JK3SP × 1 · `G_VehicleTrace`. Query hull clearance during death or rider ejection.
- new `vehicle.family-dispatch` · JK3MP × 4, JK3SP × 4 · `G_SetSharedVehicleFunctions`, `RegisterAssets`, `_SetParent`. Establish parent ownership, initial data and shared callback bindings on the spawned vehicle.
- new `vehicle.rider-pose` · JK3MP × 2, JK3SP × 2 · `Animate`, `Vehicle_SetAnim`. Pmove dispatches independent vehicle and rider animation updates through the selected family table.
- new `vehicle.transfer` · JK3SP × 1 · `G_CanJumpToEnemyVeh`. Check a nearby enemy vehicle and rider orientation before allowing a moving boarding transfer.
- supporting `vehicle.speeder` · JK3SP × 1 · `G_IsRidingTurboVehicle`. Query whether an attached rider is inside the active turbo interval.
- supporting `vehicle.boarding` · JK3MP × 4, JK3SP × 4 · `AddPassenger`, `Board`, `SetPilot`, `ValidateBoard`. Validate boarding and install the pilot or passenger in a seat.
- new `vehicle.ejection` · JK3MP × 4, JK3SP × 4 · `Eject`, `G_EjectDroidUnit`, `VEH_TryEject`. Release occupants, including passengers or an attached droid, through ejection paths.
- new `vehicle.rider-pose` · JK3MP × 5, JK3SP × 3 · `AttachRiders`, `Ghost`, `UpdateRider`. Maintain occupied view, ghost state and rider attachments after boarding.
- new `vehicle.rider-pose` · JK3MP × 1, JK3SP × 1 · `AnimateRiders`. Coordinate mount and rider animation phases separately from directional control.
- new `vehicle.rider-pose` · JK3MP × 2, JK3SP × 2 · `AnimateRiders`, `AnimateVehicle`. Choose speeder rider and chassis animations from actual motion.
- new `vehicle.rider-pose` · JK3MP × 1, JK3SP × 1 · `AnimateVehicle`. Select configurable walker body animations during traversal.

## Retail-first scope review

### Scope vehicle-damage-volume

**Probe the vehicle damage volume** · `vehicle.damage-volume`

Mount collision supports native motion. Clearance-driven hit box sizing differs from trace orientation.

- **JK2SP** · excluded · Outcast uses legacy walker and vehicleModel controls outside the Academy NPC_Vehicle family callbacks.
- **JK2MP** · excluded · Outcast MP uses fixed emplacements without the Academy vehicle seat and profile system.
- **JK3SP** · applies · G_VehicleDamageBoxSizing - Update the effective vehicle damage box from forward, rear and side clearance probes. `game/g_vehicles.cpp:G_VehicleDamageBoxSizing`
- **JK3MP** · applies · Update calls G_VehicleDamageBoxSizing after surfaces have been removed. `game/g_vehicles.c:G_VehicleDamageBoxSizing`

Discovery evidence in [retail first motion](jkx-vehicle-source-inventory.md#retail-first-motion).

### Scope vehicle-ejection

**Eject passengers and release vehicle attachments** · `vehicle.ejection`

RemoveDriver handles seat release. Passenger and droid ejection need distinct evidence beyond mounting.

- **JK2SP** · excluded · Outcast uses legacy walker and vehicleModel controls outside the Academy NPC_Vehicle family callbacks.
- **JK2MP** · excluded · Outcast MP uses fixed emplacements without the Academy vehicle seat and profile system.
- **JK3SP** · applies · EjectAll - Release occupants, including passengers or an attached droid, through ejection paths. `game/g_vehicles.cpp:EjectAll`, `game/g_vehicles.cpp:G_EjectDroidUnit`, `game/g_vehicles.cpp:G_KnockOffVehicle`, `game/g_vehicles.cpp:VEH_TryEject`
- **JK3MP** · applies · Eject - Release occupants, including passengers or an attached droid, through ejection paths. `game/g_vehicles.c:Eject`, `game/g_vehicles.c:EjectAll`, `game/g_vehicles.c:G_EjectDroidUnit`, `game/g_vehicles.c:VEH_TryEject`

Discovery evidence in [retail first motion](jkx-vehicle-source-inventory.md#retail-first-motion).

### Scope vehicle-family-dispatch

**Assign family-specific vehicle behavior** · `vehicle.family-dispatch` → `vehicle.boarding`

Boarding includes spawning the correct family. Mount::Spawn and ProcessMoveCommandsJK3 select which controls run.

- **JK2SP** · excluded · Outcast uses legacy walker and vehicleModel controls outside the Academy NPC_Vehicle family callbacks.
- **JK2MP** · excluded · Outcast MP uses fixed emplacements without the Academy vehicle seat and profile system.
- **JK3SP** · applies · family factories install callbacks. Base RegisterAssets is empty. Walker RegisterAssets delegates to the empty base outside the MP branch. `game/AnimalNPC.cpp:G_CreateAnimalNPC`, `game/SpeederNPC.cpp:G_CreateSpeederNPC`, `game/SpeederNPC.cpp:G_SetSpeederVehicleFunctions`, `game/WalkerNPC.cpp:G_CreateWalkerNPC`, `game/WalkerNPC.cpp:RegisterAssets`, `game/g_vehicles.cpp:G_SetSharedVehicleFunctions`, `game/g_vehicles.cpp:Initialize`, `game/g_vehicles.cpp:RegisterAssets`, `game/g_vehicles.cpp:SetParent`
- **JK3MP** · applies · family factories install callbacks. Base RegisterAssets is empty. Walker RegisterAssets registers WP_TURRET before delegating. `game/AnimalNPC.c:G_CreateAnimalNPC`, `game/AnimalNPC.c:G_SetAnimalVehicleFunctions`, `game/SpeederNPC.c:G_CreateSpeederNPC`, `game/SpeederNPC.c:G_SetSpeederVehicleFunctions`, `game/WalkerNPC.c:G_CreateWalkerNPC`, `game/WalkerNPC.c:G_SetWalkerVehicleFunctions`, `game/WalkerNPC.c:RegisterAssets`, `game/g_vehicles.c:G_SetSharedVehicleFunctions`, `game/g_vehicles.c:Initialize`, `game/g_vehicles.c:RegisterAssets`, `game/g_vehicles.c:_SetParent`

Discovery evidence in [retail first motion](jkx-vehicle-source-inventory.md#retail-first-motion).

### Scope vehicle-fighter-animation

**Animate fighter flight and landing** · `vehicle.fighter-animation`

Mount animation for grounded vehicles cannot establish fighter animation transitions.

- **JK2SP** · excluded · Outcast uses legacy walker and vehicleModel controls outside the Academy NPC_Vehicle family callbacks.
- **JK2MP** · excluded · Outcast MP uses fixed emplacements without the Academy vehicle seat and profile system.
- **JK3SP** · applies · AnimateVehicle - Select vehicle animation from flight and landing state independently of rider animation. `game/FighterNPC.cpp:AnimateVehicle`
- **JK3MP** · applies · AnimateVehicle - Select vehicle animation from flight and landing state independently of rider animation. `game/FighterNPC.c:AnimateVehicle`

Discovery evidence in [retail first encounters](jkx-systems-source-inventory.md#retail-first-encounters).

### Scope vehicle-fighter-boarding

**Complete fighter boarding after seat admission** · `vehicle.fighter-boarding`

AddDriver transfers ownership before any fighter-specific boarding phase.

- **JK2SP** · excluded · Outcast uses legacy walker and vehicleModel controls outside the Academy NPC_Vehicle family callbacks.
- **JK2MP** · excluded · Outcast MP uses fixed emplacements without the Academy vehicle seat and profile system.
- **JK3SP** · applies · Board - Apply fighter boarding state only after the base seat operation succeeds. `game/FighterNPC.cpp:Board`
- **JK3MP** · applies · Board - Apply fighter boarding state only after the base seat operation succeeds. `game/FighterNPC.c:Board`

Discovery evidence in [retail first encounters](jkx-systems-source-inventory.md#retail-first-encounters).

### Scope vehicle-fighter-control

**Drive fighter launch and space flight** · `vehicle.fighter-control`

HoverSupport handles ground proximity. Fighter thrust and suspended state extend beyond pitch and yaw limits.

- **JK2SP** · excluded · Outcast uses legacy walker and vehicleModel controls outside the Academy NPC_Vehicle family callbacks.
- **JK2MP** · excluded · Outcast MP uses fixed emplacements without the Academy vehicle seat and profile system.
- **JK3SP** · applies · BG_FighterUpdate - Interpret thrust and update airborne state across launch, suspension and space flight. `game/FighterNPC.cpp:BG_FighterUpdate`, `game/FighterNPC.cpp:FighterIsInSpace`, `game/FighterNPC.cpp:FighterIsLaunching`, `game/FighterNPC.cpp:FighterSuspended`, `game/FighterNPC.cpp:ProcessMoveCommands`, `game/FighterNPC.cpp:Update`
- **JK3MP** · applies · BG_FighterUpdate - Interpret thrust and update airborne state across launch, suspension and space flight. `game/FighterNPC.c:BG_FighterUpdate`, `game/FighterNPC.c:FighterIsInSpace`, `game/FighterNPC.c:FighterIsLaunching`, `game/FighterNPC.c:FighterSuspended`, `game/FighterNPC.c:ProcessMoveCommands`, `game/FighterNPC.c:Update`

Discovery evidence in [retail first encounters](jkx-systems-source-inventory.md#retail-first-encounters).

### Scope vehicle-fighter-failure

**Alter fighter control after damage** · `vehicle.fighter-failure`

Walker component loss does not establish nose and wing failure effects on flight.

- **JK2SP** · excluded · Outcast uses legacy walker and vehicleModel controls outside the Academy NPC_Vehicle family callbacks.
- **JK2MP** · excluded · Outcast MP uses fixed emplacements without the Academy vehicle seat and profile system.
- **JK3SP** · applies · FighterDamageRoutine - Change fighter control after component damage and evaluate wing and nose malfunction conditions. `game/FighterNPC.cpp:FighterDamageRoutine`, `game/FighterNPC.cpp:FighterNoseMalfunctionCheck`, `game/FighterNPC.cpp:FighterWingMalfunctionCheck`
- **JK3MP** · applies · FighterDamageRoutine - Change fighter control after component damage and evaluate wing and nose malfunction conditions. `game/FighterNPC.c:FighterDamageRoutine`, `game/FighterNPC.c:FighterNoseMalfunctionCheck`, `game/FighterNPC.c:FighterWingMalfunctionCheck`

Discovery evidence in [retail first encounters](jkx-systems-source-inventory.md#retail-first-encounters).

### Scope vehicle-flight-control

**Process vehicle flight and hover commands** · `vehicle.flight-control`

RunPrePhysics reaches HoverSupport on configured mounts. Outcast uses a vehicleModel branch, separate from Academy fighter control.

- **JK2SP** · applies · Pmove routes FLY_VEHICLE to PM_FlyVehicleMove from vehicleModel. Academy hover support is a separate extension. `game/bg_pmove.cpp:PM_FlyVehicleMove`
- **JK2MP** · excluded · Outcast MP uses fixed emplacements without the Academy vehicle seat and profile system.
- **JK3SP** · applies · PM_FlyVehicleMove - Sample hover support, orient the vehicle and enforce controlled turns during vehicle pmove. `game/bg_pmove.cpp:PM_FlyVehicleMove`, `game/bg_pmove.cpp:PM_HoverTrace`, `game/bg_pmove.cpp:PM_SetVehicleAngles`, `game/bg_pmove.cpp:PM_VehForcedTurning`
- **JK3MP** · applies · PM_FlyVehicleMove - Sample hover support, orient the vehicle and enforce controlled turns during vehicle pmove. `game/bg_pmove.c:PM_FlyVehicleMove`, `game/bg_pmove.c:PM_HoverTrace`, `game/bg_pmove.c:PM_SetVehicleAngles`, `game/bg_pmove.c:PM_VehForcedTurning`, `game/bg_pmove.c:PM_pitch_roll_for_slope`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope vehicle-hyperspace

**Align the craft for hyperspace** · `vehicle.hyperspace`

Ordinary orientation constraints do not establish destination facing at a scripted transfer.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · excluded · Outcast MP uses fixed emplacements without the Academy vehicle seat and profile system.
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · PM_VehFaceHyperspacePoint@1 - Constrain ship facing to the hyperspace target before the transfer. `game/bg_pmove.c:PM_VehFaceHyperspacePoint@1`, `game/bg_pmove.c:PM_VehFaceHyperspacePoint@2`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope vehicle-mounted-aim

**Aim from a mounted viewpoint** · `vehicle.mounted-aim`

GetNominalShotRay supplies the JKX aim ray. Only MP implements camera correction and vehicle leading in the anchored weapon helpers.

- **JK2SP** · excluded · Outcast uses legacy walker and vehicleModel controls outside the Academy NPC_Vehicle family callbacks.
- **JK2MP** · excluded · Outcast MP uses fixed emplacements without the Academy vehicle seat and profile system.
- **JK3SP** · applies · WP_VehCheckTraceFromCamPos always returns false and WP_VehLeadCrosshairVeh is empty. SP does not correct shots through these helpers. `game/g_weapon.cpp:WP_VehCheckTraceFromCamPos`, `game/g_weapon.cpp:WP_VehLeadCrosshairVeh`
- **JK3MP** · applies · WP_VehCheckTraceFromCamPos checks the pilot and camera path and WP_VehLeadCrosshairVeh adjusts for moving targets. `game/bg_pmove.c:BG_VehTraceFromCamPos`, `game/bg_pmove.c:PM_VehicleViewAngles`, `game/g_weapon.c:G_EstimateCamPos`, `game/g_weapon.c:WP_GetVehicleCamPos`, `game/g_weapon.c:WP_VehCheckTraceFromCamPos`, `game/g_weapon.c:WP_VehLeadCrosshairVeh`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion), [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope vehicle-mounted-fire

**Fire a configured mounted weapon** · `vehicle.mounted-fire`

FireVehicleWeapon and LaunchShot act after recharge eligibility and establish projectile ownership.

- **JK2SP** · excluded · Outcast uses legacy walker and vehicleModel controls outside the Academy NPC_Vehicle family callbacks.
- **JK2MP** · excluded · Outcast MP uses fixed emplacements without the Academy vehicle seat and profile system.
- **JK3SP** · applies · FireVehicleWeapon - Compute the configured muzzle, dispatch the mounted shot and set missile ownership or impact behavior. `game/g_weapon.cpp:FireVehicleWeapon`, `game/g_weapon.cpp:WP_FireVehicleWeapon`
- **JK3MP** · applies · FireVehicleWeapon - Compute the configured muzzle, dispatch the mounted shot and set missile ownership or impact behavior. `game/g_weapon.c:FireVehicleWeapon`, `game/g_weapon.c:G_VehMuzzleFireFX`, `game/g_weapon.c:WP_CalcVehMuzzle`, `game/g_weapon.c:WP_FireVehicleWeapon`, `game/g_weapon.c:WP_TouchVehMissile`, `game/g_weapon.c:WP_VehWeapSetSolidToOwner`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope vehicle-rider-pose

**Pose and attach mounted riders** · `vehicle.rider-pose`

AttachRiders updates attachment after seat transfer. Pose transitions also follow vehicle movement.

- **JK2SP** · excluded · Outcast uses legacy walker and vehicleModel controls outside the Academy NPC_Vehicle family callbacks.
- **JK2MP** · excluded · Outcast MP uses fixed emplacements without the Academy vehicle seat and profile system.
- **JK3SP** · applies · AttachRiders and AnimateRiders handle ride poses. Walker AnimateVehicle has gameplay animation logic but Speeder AnimateVehicle is empty. `game/AnimalNPC.cpp:AnimateRiders`, `game/SpeederNPC.cpp:AnimateRiders`, `game/SpeederNPC.cpp:AnimateVehicle`, `game/WalkerNPC.cpp:AnimateVehicle`, `game/bg_vehicleLoad.cpp:AttachRidersGeneric`, `game/g_vehicles.cpp:Animate`, `game/g_vehicles.cpp:AttachRiders`, `game/g_vehicles.cpp:Ghost`, `game/g_vehicles.cpp:UnGhost`, `game/g_vehicles.cpp:Vehicle_SetAnim`
- **JK3MP** · applies · AttachRiders and AnimateRiders handle ride poses. Walker AnimateVehicle has gameplay animation logic but Speeder AnimateVehicle is empty. `game/AnimalNPC.c:AnimateRiders`, `game/SpeederNPC.c:AnimateRiders`, `game/SpeederNPC.c:AnimateVehicle`, `game/WalkerNPC.c:AnimateVehicle`, `game/bg_vehicleLoad.c:AttachRidersGeneric`, `game/g_vehicles.c:Animate`, `game/g_vehicles.c:AttachRiders`, `game/g_vehicles.c:FighterStorePilotViewAngles`, `game/g_vehicles.c:Ghost`, `game/g_vehicles.c:UnGhost`, `game/g_vehicles.c:UpdateRider`, `game/g_vehicles.c:Vehicle_SetAnim`

Discovery evidence in [retail first motion](jkx-vehicle-source-inventory.md#retail-first-motion).

### Scope vehicle-rider-weapon

**Constrain rider weapons while mounted** · `vehicle.rider-weapon`

RiderSaber handles mounted saber use. Other allowable equipment and fallback are separate from vehicle guns.

- **JK2SP** · excluded · Outcast uses legacy walker and vehicleModel controls outside the Academy NPC_Vehicle family callbacks.
- **JK2MP** · excluded · Outcast MP uses fixed emplacements without the Academy vehicle seat and profile system.
- **JK3SP** · applies · PM_CheckInVehicleSaberAttackAnim - Choose an allowed rider weapon or fallback and manage its mounted animation. `game/bg_pmove.cpp:PM_CheckInVehicleSaberAttackAnim`, `game/bg_pmove.cpp:PM_VehicleWeapon`, `game/bg_pmove.cpp:PM_WeaponOkOnVehicle`
- **JK3MP** · applies · PM_GetOkWeaponForVehicle - Choose an allowed rider weapon or fallback and manage its mounted animation. `game/bg_pmove.c:PM_GetOkWeaponForVehicle`, `game/bg_pmove.c:PM_VehicleWeaponAnimate`, `game/bg_pmove.c:PM_WeaponOkOnVehicle`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope vehicle-shield-state

**Publish vehicle shield state** · `vehicle.shield-state`

Native damage changes health. Profile shield feedback must also track shield loss.

- **JK2SP** · excluded · Outcast uses legacy walker and vehicleModel controls outside the Academy NPC_Vehicle family callbacks.
- **JK2MP** · excluded · Outcast MP uses fixed emplacements without the Academy vehicle seat and profile system.
- **JK3SP** · applies · G_VehUpdateShields - Translate current vehicle shield strength into presentation state at initialization and after damage. `game/g_vehicles.cpp:G_VehUpdateShields`
- **JK3MP** · applies · G_VehUpdateShields - Translate current vehicle shield strength into presentation state at initialization and after damage. `game/g_vehicles.c:G_VehUpdateShields`

Discovery evidence in [retail first motion](jkx-vehicle-source-inventory.md#retail-first-motion).

### Scope vehicle-spawn-activation

**Activate a dormant vehicle spawner** · `vehicle.spawn-activation`

Mount::Spawn initializes a live vehicle after any script-driven spawn gate.

- **JK2SP** · excluded · Outcast uses legacy walker and vehicleModel controls outside the Academy NPC_Vehicle family callbacks.
- **JK2MP** · excluded · Outcast MP uses fixed emplacements without the Academy vehicle seat and profile system.
- **JK3SP** · applies · NPC_VehicleSpawnUse delegates directly to G_VehicleSpawn for a triggered vehicle spawn. `game/NPC_spawn.cpp:NPC_VehicleSpawnUse`
- **JK3MP** · applies · NPC_VehicleSpawnUse - Respond to a use event for an authored vehicle spawner. `game/NPC_spawn.c:NPC_VehicleSpawnUse`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope vehicle-surface-damage

**Locate and destroy vehicle surfaces** · `vehicle.surface-damage`

Native collision can supply hit position. Surface detachment precedes component-specific flight failure.

- **JK2SP** · excluded · Outcast uses legacy walker and vehicleModel controls outside the Academy NPC_Vehicle family callbacks.
- **JK2MP** · excluded · Outcast MP uses fixed emplacements without the Academy vehicle seat and profile system.
- **JK3SP** · applies · G_FlyVehicleDestroySurface - Resolve the impacted region, update damage flags and detach qualifying ship surfaces on destructive hits. `game/g_vehicles.cpp:G_FlyVehicleDestroySurface`, `game/g_vehicles.cpp:G_FlyVehicleImpactDir`, `game/g_vehicles.cpp:G_FlyVehicleSurfaceDestruction`, `game/g_vehicles.cpp:G_SetVehDamageFlags`, `game/g_vehicles.cpp:G_ShipSurfaceForSurfName`, `game/g_vehicles.cpp:G_VehicleSetDamageLocFlags`
- **JK3MP** · applies · G_FlyVehicleDestroySurface - Resolve the impacted region, update damage flags and detach qualifying ship surfaces on destructive hits. `game/g_vehicles.c:G_FlyVehicleDestroySurface`, `game/g_vehicles.c:G_FlyVehicleImpactDir`, `game/g_vehicles.c:G_FlyVehicleSurfaceDestruction`, `game/g_vehicles.c:G_SetVehDamageFlags`, `game/g_vehicles.c:G_ShipSurfaceForSurfName`, `game/g_vehicles.c:G_VehicleSetDamageLocFlags`

Discovery evidence in [retail first motion](jkx-vehicle-source-inventory.md#retail-first-motion).

### Scope vehicle-transfer

**Transfer a rider to a moving enemy vehicle** · `vehicle.transfer`

Transfer.inl handles a second vehicle and its pilot, beyond ordinary vacant-seat admission.

- **JK2SP** · excluded · Outcast uses legacy walker and vehicleModel controls outside the Academy NPC_Vehicle family callbacks.
- **JK2MP** · excluded · fixed emplacement control cannot transfer pilots between moving vehicles.
- **JK3SP** · applies · G_CanJumpToEnemyVeh - Check a nearby enemy vehicle and rider orientation before allowing a moving boarding transfer. `game/g_vehicles.cpp:G_CanJumpToEnemyVeh`
- **JK3MP** · excluded · G_CanJumpToEnemyVeh explicitly returns zero.

Discovery evidence in [retail first motion](jkx-vehicle-source-inventory.md#retail-first-motion).

### Scope vehicle-turret-aim

**Select and track an automatic vehicle turret target** · `vehicle.turret-aim`

FireVehicleWeapon accepts a shot after automatic turret acquisition and tracking.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · excluded · Outcast MP uses fixed emplacements without the Academy vehicle seat and profile system.
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · VEH_TurretAim - Select, track and fire at vehicle turret targets. `game/g_vehicleTurret.c:VEH_TurretAim`, `game/g_vehicleTurret.c:VEH_TurretAnglesToEnemy`, `game/g_vehicleTurret.c:VEH_TurretCheckFire`, `game/g_vehicleTurret.c:VEH_TurretFindEnemies`, `game/g_vehicleTurret.c:VEH_TurretThink`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope vehicle-turret-passenger

**Give a passenger control of a turret** · `vehicle.turret-passenger`

AddDriver concerns a pilot. Passenger aim overrides independent automatic fire.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · excluded · Outcast MP uses fixed emplacements without the Academy vehicle seat and profile system.
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · VEH_TurretObeyPassengerControl - Transfer turret control to a passenger. `game/g_vehicleTurret.c:VEH_TurretObeyPassengerControl`

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope vehicle-walker-components

**Resolve walker component pain and loss** · `vehicle.walker-components` → `vehicle.autonomous`

Walker.inl couples component damage and FireATST availability. The existing autonomous outcome already includes component loss.

- **JK2SP** · applies · ATST_PlayEffect - Use pain location and component state for walker weapon damage and precached destruction effects. `game/AI_Atst.cpp:ATST_PlayEffect`, `game/AI_Atst.cpp:G_ATSTCheckPain`, `game/AI_Atst.cpp:NPC_ATST_Pain`, `game/AI_Atst.cpp:NPC_ATST_Precache`
- **JK2MP** · excluded · Outcast MP has no AT-ST NPC pain dispatch. Walker hitboxes have a separate contract.
- **JK3SP** · applies · ATST_PlayEffect - Use pain location and component state for walker weapon damage and precached destruction effects. `game/AI_Atst.cpp:ATST_PlayEffect`, `game/AI_Atst.cpp:G_ATSTCheckPain`, `game/AI_Atst.cpp:NPC_ATST_Pain`, `game/AI_Atst.cpp:NPC_ATST_Precache`
- **JK3MP** · excluded · The Academy server plays damage sounds. Its G_ATSTCheckPain component loss branch is commented out and ATST_PlayEffect is disabled.

Discovery evidence in [retail first motion](jkx-vehicle-source-inventory.md#retail-first-motion).

### Scope vehicle-walker-fire

**Fire the walker main or side weapon** · `vehicle.walker-fire`

FireATST executes a selected weapon. AI attack choice and player switching are separate.

- **JK2SP** · applies · WP_ATSTMainFire - FireWeapon dispatches the main AT-ST weapon and the side weapon primary or alternate shot. `game/wp_atst.cpp:WP_ATSTMainFire`, `game/wp_atst.cpp:WP_ATSTSideAltFire`, `game/wp_atst.cpp:WP_ATSTSideFire`
- **JK2MP** · excluded · Outcast MP uses emplaced guns outside the SP walker fire command.
- **JK3SP** · applies · WP_ATSTMainFire - FireWeapon dispatches the main AT-ST weapon and the side weapon primary or alternate shot. `game/wp_atst.cpp:WP_ATSTMainFire`, `game/wp_atst.cpp:WP_ATSTSideAltFire`, `game/wp_atst.cpp:WP_ATSTSideFire`
- **JK3MP** · excluded · FireWeapon delegates configured shots to FireVehicleWeapon under vehicle.mounted-fire. Retained AT-ST constants have no separate main or side walker gun dispatch.

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope vehicle-walker-pose

**Orient a multiplayer walker skeleton** · `vehicle.walker-pose`

DriveATST updates movement, independent of the MP client and server pose.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · excluded · Outcast MP uses fixed emplacements without the Academy vehicle seat and profile system.
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · BG_G2ATSTAngles - Resolve walker rig orientation for client and server pose construction. `game/bg_pmove.c:BG_G2ATSTAngles`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope vehicle-walker-weapon-switch

**Switch the player walker weapon** · `vehicle.walker-weapon-switch`

FireATST executes shots. Selecting the side weapon is a separate player request.

- **JK2SP** · applies · CG_ToggleATSTWeapon - Alternate the player-controlled walker between main and side weapon. `cgame/cg_weapons.cpp:CG_ToggleATSTWeapon`
- **JK2MP** · excluded · multiplayer uses a separate command and inventory path from SP.
- **JK3SP** · applies · CG_ToggleATSTWeapon - Alternate the player-controlled walker between main and side weapon. `cgame/cg_weapons.cpp:CG_ToggleATSTWeapon`
- **JK3MP** · excluded · multiplayer uses a separate command and inventory path from SP.

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

## Retail-first implementation review

Source comparison against `3f31f11e2`. Each block names the primary implementation under review. The linked scope lists the retail functions and variant exclusions. A primary owner does not establish a one-to-one binding for every helper. Runtime tests and unconfirmed axes remain separate.

### Implementation vehicle-damage-volume

[Probe the vehicle damage volume](#scope-vehicle-damage-volume)

- **JK3SP** · missing. VehicleRecords (71b552bb3) rejects fighter blocks before profile generation. WriteCampaignVehicles also checks NPC_type against its ground roster (dec19491f). No imported fighter reaches G_VehicleDamageBoxSizing behavior.
- **JK3MP** · missing. WriteCampaignVehicles skips multiplayerArena (ccf566867) and jkxMount::Spawn removes MP instances before seat setup. The on-foot prediction path has no vehicle state for damage volume.

### Implementation vehicle-ejection

[Eject passengers and release vehicle attachments](#scope-vehicle-ejection)

- **JK3SP** · partial · `vehicle.ejection.sp.owner1` · `src/game/jkx/vehicle/Mount.cpp:jkxMount::RemoveDriver`. RemoveDriver gates cleanup on successful seat release and stops rider attacks and pilot orders. No droid or full passenger sweep.
- **JK3MP** · missing. WriteCampaignVehicles skips multiplayerArena (ccf566867) and jkxMount::Spawn removes MP instances before seat setup. The on-foot prediction path has no vehicle state for ejection.

### Implementation vehicle-fighter-animation

[Animate fighter flight and landing](#scope-vehicle-fighter-animation)

- **JK3SP** · missing. VehicleRecords (71b552bb3) rejects fighter blocks before profile generation. WriteCampaignVehicles also checks NPC_type against its ground roster (dec19491f). No imported fighter reaches AnimateVehicle behavior.
- **JK3MP** · missing. WriteCampaignVehicles skips multiplayerArena (ccf566867) and jkxMount::Spawn removes MP instances before seat setup. The on-foot prediction path has no vehicle state for fighter animation.

### Implementation vehicle-fighter-boarding

[Complete fighter boarding after seat admission](#scope-vehicle-fighter-boarding)

- **JK3SP** · missing. VehicleRecords (71b552bb3) rejects fighter blocks before profile generation. WriteCampaignVehicles also checks NPC_type against its ground roster (dec19491f). No imported fighter reaches Board behavior.
- **JK3MP** · missing. WriteCampaignVehicles skips multiplayerArena (ccf566867) and jkxMount::Spawn removes MP instances before seat setup. The on-foot prediction path has no vehicle state for fighter boarding.

### Implementation vehicle-fighter-control

[Drive fighter launch and space flight](#scope-vehicle-fighter-control)

- **JK3SP** · missing. VehicleRecords (71b552bb3) rejects fighter blocks before profile generation. WriteCampaignVehicles also checks NPC_type against its ground roster (dec19491f). No imported fighter reaches BG_FighterUpdate behavior.
- **JK3MP** · missing. WriteCampaignVehicles skips multiplayerArena (ccf566867) and jkxMount::Spawn removes MP instances before seat setup. The on-foot prediction path has no vehicle state for fighter control.

### Implementation vehicle-fighter-failure

[Alter fighter control after damage](#scope-vehicle-fighter-failure)

- **JK3SP** · missing. VehicleRecords (71b552bb3) rejects fighter blocks before profile generation. WriteCampaignVehicles also checks NPC_type against its ground roster (dec19491f). No imported fighter reaches FighterDamageRoutine behavior.
- **JK3MP** · missing. WriteCampaignVehicles skips multiplayerArena (ccf566867) and jkxMount::Spawn removes MP instances before seat setup. The on-foot prediction path has no vehicle state for fighter failure.

### Implementation vehicle-flight-control

[Process vehicle flight and hover commands](#scope-vehicle-flight-control)

- **JK2SP** · missing. The fly_xwing cheat calls G_PilotXWing, which sets vehicleModel for the FLY_VEHICLE branch of Pmove. The JKX Outcast mount admits legacy walkers only and no command supplies the aircraft state.
- **JK3SP** · partial · `vehicle.flight-control.sp.owner1` · `src/game/jkx/vehicle/Mount.cpp:jkxMount::HoverSupport`. ProcessMoveCommandsJK3 probes speeder support and slope before MoveSpeeder. This covers hover steering, not general spacecraft flight.
- **JK3MP** · missing. WriteCampaignVehicles skips multiplayerArena (ccf566867) and jkxMount::Spawn removes MP instances before seat setup. The on-foot prediction path has no vehicle state for flight control.

### Implementation vehicle-hyperspace

[Align the craft for hyperspace](#scope-vehicle-hyperspace)

- **JK3MP** · missing. WriteCampaignVehicles skips multiplayerArena (ccf566867) and jkxMount::Spawn removes MP instances before seat setup. The on-foot prediction path has no vehicle state for hyperspace.

### Implementation vehicle-mounted-aim

[Aim from a mounted viewpoint](#scope-vehicle-mounted-aim)

- **JK3SP** · partial · `vehicle.mounted-aim.sp.owner1` · `src/game/jkx/vehicle/Mount.cpp:jkxMount::FireVehicleWeapon`. FireVehicleWeapon retains SP mount direction, consistent with the false camera hook and empty lead stub. View alignment has separate seat and reticle paths.
- **JK3MP** · missing. WriteCampaignVehicles skips multiplayerArena (ccf566867) and jkxMount::Spawn removes MP instances before seat setup. The on-foot prediction path has no vehicle state for mounted aim.

### Implementation vehicle-mounted-fire

[Fire a configured mounted weapon](#scope-vehicle-mounted-fire)

- **JK3SP** · partial · `vehicle.mounted-fire.sp.owner1` · `src/game/jkx/vehicle/Mount.cpp:jkxMount::FireVehicleWeapon`. Seat fire resolves slot ammunition and muzzle direction for LaunchShot. No fighter missile touch and delayed solid-owner audit.
- **JK3MP** · missing. WriteCampaignVehicles skips multiplayerArena (ccf566867) and jkxMount::Spawn removes MP instances before seat setup. The on-foot prediction path has no vehicle state for mounted fire.

### Implementation vehicle-rider-pose

[Pose and attach mounted riders](#scope-vehicle-rider-pose)

- **JK3SP** · partial · `vehicle.rider-pose.sp.owner1` · `src/game/jkx/vehicle/Mount.cpp:jkxMount::AttachRiders`. RunPrePhysics updates the visible driver from its tag and selects animal or speeder turbo, airborne, lean and landing poses after boarding. No fighter ghost path.
- **JK3MP** · missing. WriteCampaignVehicles skips multiplayerArena (ccf566867) and jkxMount::Spawn removes MP instances before seat setup. The on-foot prediction path has no vehicle state for rider pose.

### Implementation vehicle-rider-weapon

[Constrain rider weapons while mounted](#scope-vehicle-rider-weapon)

- **JK3SP** · partial · `vehicle.rider-weapon.sp.owner1` · `src/game/jkx/vehicle/Mount.cpp:jkxMount::AttachRiders`. AttachRiders gates rider saber requests on toggle, turbo and health, supplying seat direction to RiderAttack. Full weapon whitelist and fallback selection remain unverified.
- **JK3MP** · missing. WriteCampaignVehicles skips multiplayerArena (ccf566867) and jkxMount::Spawn removes MP instances before seat setup. The on-foot prediction path has no vehicle state for rider weapon.

### Implementation vehicle-shield-state

[Publish vehicle shield state](#scope-vehicle-shield-state)

- **JK3SP** · missing. G_VehUpdateShields publishes shield tenths separately from hull damage. Neither the ground actor writer nor the mounted update consumes a shield bank. Ordinary player armor does not implement that field.
- **JK3MP** · missing. WriteCampaignVehicles skips multiplayerArena (ccf566867) and jkxMount::Spawn removes MP instances before seat setup. The on-foot prediction path has no vehicle state for shield state.

### Implementation vehicle-spawn-activation

[Activate a dormant vehicle spawner](#scope-vehicle-spawn-activation)

- **JK3SP** · missing. WriteCampaignVehicles counts targetnamed NPC_Vehicle and spawnscript entities as deferred and skips writing them. Event_Mount only activates existing seats.
- **JK3MP** · missing. ReadMultiplayerArena and the vehicle writer never create a triggerable vehicle spawner. No NPC_VehicleSpawnUse activation can proceed to seat allocation.

### Implementation vehicle-surface-damage

[Locate and destroy vehicle surfaces](#scope-vehicle-surface-damage)

- **JK3SP** · missing. VehicleRecords (71b552bb3) rejects fighter blocks before profile generation. WriteCampaignVehicles also checks NPC_type against its ground roster (dec19491f). No imported fighter reaches G_FlyVehicleDestroySurface behavior.
- **JK3MP** · missing. WriteCampaignVehicles skips multiplayerArena (ccf566867) and jkxMount::Spawn removes MP instances before seat setup. The on-foot prediction path has no vehicle state for surface damage.

### Implementation vehicle-transfer

[Transfer a rider to a moving enemy vehicle](#scope-vehicle-transfer)

- **JK3SP** · partial · `src/game/jkx/jk3sp/vehicle/Transfer.inl:jkxMount::JumpToEnemyVeh`. RunPrePhysics routes lateral jump input into JumpToEnemyVeh before ordinary movement. Transfer contention and every rejection boundary remain unverified. Bound through `vehicle.transfer.sp.candidate`.
  - Direct structure, adapted call tree. Raven d71d53e g_vehicles.c and OpenJK g_vehicles.cpp use the rider enemy and cache the safe side for 3–4 seconds. RunPrePhysics tries JumpToEnemyVeh before exit (8cf49b7ee). It tests the same height, range, speed and dot limits but selects the nearest hostile NPC pilot targeting the rider, uses vehicle axes and posts a seat transfer without the grace window. The MP function returns zero.
  - `G_CanJumpToEnemyVeh → JumpToEnemyVeh`

### Implementation vehicle-turret-aim

[Select and track an automatic vehicle turret target](#scope-vehicle-turret-aim)

- **JK3MP** · missing. WriteCampaignVehicles skips multiplayerArena (ccf566867) and jkxMount::Spawn removes MP instances before seat setup. The on-foot prediction path has no vehicle state for turret aim.

### Implementation vehicle-turret-passenger

[Give a passenger control of a turret](#scope-vehicle-turret-passenger)

- **JK3MP** · missing. WriteCampaignVehicles skips multiplayerArena (ccf566867) and jkxMount::Spawn removes MP instances before seat setup. The on-foot prediction path has no vehicle state for turret passenger.

### Implementation vehicle-walker-fire

[Fire the walker main or side weapon](#scope-vehicle-walker-fire)

- **JK2SP, JK3SP** · partial · `src/game/jkx/sp/vehicle/Walker.inl:jkxMount::FireATST`. RunPrePhysics and ATSTAttack route surviving bolt indexes through FireATST to main, side and rocket definitions, including AI skill variants. Projectile balance parity unconfirmed. Bound through `vehicle.walker-fire.sp.candidate`.
  - Mixed structure, adapted call tree. Raven 85f5846 g_weapon.cpp dispatches three AT-ST shots now split into OpenJK wp_atst.cpp. RunPrePhysics and ATSTAttack call FireATST (74b349e51). Index selects main, side or rocket, NPC side damage varies by skill and LaunchShot uses the surviving muzzle. Main speed is 6400 for drivers and 4000 for AI. Heavy damage and lightsaber clip-mask equivalence through native projectile definitions remains unconfirmed.
  - JK3SP. Raven d71d53e g_weapon.cpp dispatches three AT-ST shots now split into OpenJK wp_atst.cpp. RunPrePhysics and ATSTAttack call FireATST (74b349e51). Index selects main, side or rocket, NPC side damage varies by skill and LaunchShot uses the surviving muzzle. Main speed is 6400 for drivers and 4000 for AI. Heavy damage and lightsaber clip-mask equivalence through native projectile definitions remains unconfirmed.
  - `WP_ATSTMainFire → FireATST, LaunchShot / WP_ATSTSideAltFire → FireATST, LaunchShot / WP_ATSTSideFire → FireATST, LaunchShot`

### Implementation vehicle-walker-pose

[Orient a multiplayer walker skeleton](#scope-vehicle-walker-pose)

- **JK3MP** · missing. WriteCampaignVehicles skips multiplayerArena (ccf566867) and jkxMount::Spawn removes MP instances before seat setup. The on-foot prediction path has no vehicle state for walker pose.

### Implementation vehicle-walker-weapon-switch

[Switch the player walker weapon](#scope-vehicle-walker-weapon-switch)

- **JK2SP, JK3SP** · partial · `vehicle.walker-weapon-switch.sp.owner1` · `src/game/jkx/vehicle/Mount.cpp:jkxMount::RunPrePhysics`. Legacy seat handling toggles sideGuns on next or previous impulse edges with no positive upmove, selecting the next FireATST index. Client-side weapon display timing remains separate.

## Open outcome review at d4b7b7584

These findings trace the remaining open outcomes to active callers or missing dependencies. Each block identifies the primary owner for comparison. Source findings do not establish runtime verification.

### Review vehicle-death-delay

- **JK3SP** · Schedule vehicle destruction from override and profile delays · partial · `src/game/jkx/vehicle/Mount.cpp:jkxMount::Killed` · `vehicle.death-delay.sp.review1`. Killed (12e3b5bf3) schedules one saved death event after a 4000–5500 ms armor roll or immediately for animals and legacy walkers. Arbitrary StartDeathDelay override and profile fallback are absent. [Prior evidence](#scope-vehicle-death-delay)
- **JK3MP** · missing. WriteCampaignVehicles skips multiplayerArena (ccf566867) and jkxMount::Spawn removes MP instances before seat setup. The on-foot prediction path has no vehicle state for death delay. [Prior evidence](#scope-vehicle-death-delay)

### Review vehicle-fighter-landing

- **JK3SP** · missing. VehicleRecords (71b552bb3) rejects fighter blocks before profile generation. WriteCampaignVehicles also checks NPC_type against its ground roster (dec19491f). No imported fighter reaches FighterIsLanded behavior. [Prior evidence](#scope-vehicle-fighter-landing)
- **JK3MP** · missing. WriteCampaignVehicles skips multiplayerArena (ccf566867) and jkxMount::Spawn removes MP instances before seat setup. The on-foot prediction path has no vehicle state for fighter landing. [Prior evidence](#scope-vehicle-fighter-landing)

### Review vehicle-fighter-turn

- **JK3SP** · missing. VehicleRecords (71b552bb3) rejects fighter blocks before profile generation. WriteCampaignVehicles also checks NPC_type against its ground roster (dec19491f). No imported fighter reaches BG_UnrestrainedPitchRoll behavior. [Prior evidence](#scope-vehicle-fighter-turn)
- **JK3MP** · missing. WriteCampaignVehicles skips multiplayerArena (ccf566867) and jkxMount::Spawn removes MP instances before seat setup. The on-foot prediction path has no vehicle state for fighter turn. [Prior evidence](#scope-vehicle-fighter-turn)

### Review vehicle-mp-impact

- **JK3SP** · Resolve vehicle impact severity and exemptions · partial · `src/game/jkx/jk3sp/vehicle/Speeder.inl:jkxMount::Collide`. Collide evaluates closing speed, incidence, toughness, turbo and debounce for speeders. It does not cover every DoImpact paired vehicle mass and exemption branch. Bound through `vehicle.mp-impact.sp.inline`. [Prior evidence](#scope-vehicle-mp-impact)
  - JK3SP · direct · different. The occupied speeder collision callback gates damage by closing speed, incidence and debounce. The broader paired mass and exemption cases in DoImpact remain partial.
  - `DoImpact → Collide`
- **JK3MP** · missing. WriteCampaignVehicles skips multiplayerArena (ccf566867) and jkxMount::Spawn removes MP instances before seat setup. The on-foot prediction path has no vehicle state for mp impact. [Prior evidence](#scope-vehicle-mp-impact)

### Review vehicle-mp-walker-boxes

- **JK2MP** · missing. A living client with usingATST enters ATST_ManageDamageBoxes in g_active.c at 85f5846. The walker seat is SP-only, and JKX MP does not install independent head and leg targets. [Prior evidence](#scope-vehicle-mp-walker-boxes)

### Review vehicle-oriented-hull

- **JK3MP** · missing. WriteCampaignVehicles skips multiplayerArena (ccf566867) and jkxMount::Spawn removes MP instances before seat setup. The on-foot prediction path has no vehicle state for oriented hull. [Prior evidence](#scope-vehicle-oriented-hull)

### Review vehicle-strafe-ram

- **JK3SP** · Turn a brief lateral input into a speeder ram · implemented · `src/game/jkx/jk3sp/vehicle/Speeder.inl:jkxMount::StrafeRam`. Speeder movement records the signed strafe start and on release within 300 ms above speed 400 requests StartStrafeRam on that side. Active rams and flying suppress the tap. Bound through `vehicle.strafe-ram.sp.inline`. [Prior evidence](#reverse-vehicle-strafe-ram)
  - JK3SP · split · adapted. The tap deadline and signed side select StartStrafeRam, which rechecks occupancy, speed, profile and active ram before writing eight signed frames. Raven SpeederNPC.c and OpenJK SpeederNPC.cpp agree on the start decision.
  - `VEH_StartStrafeRam@1 → StrafeRam, StartStrafeRam`

### Review vehicle-weapon-recharge

- **JK3SP** · Replenish mounted ammunition on the weapon recharge deadline · partial · `src/game/jkx/vehicle/Mount.cpp:jkxMount::UpdateWeapons` · `vehicle.weapon-recharge.sp.review1`. RunPrePhysics calls UpdateWeapons for the seat. Both unlinked banks add one round at the recharge interval and stamp lastAmmoInc below capacity. Turret banks and unoccupied updates are not established. [Prior evidence](#reverse-vehicle-weapon-recharge)
- **JK3MP** · missing. WriteCampaignVehicles skips multiplayerArena (ccf566867) and jkxMount::Spawn removes MP instances before seat setup. The on-foot prediction path has no vehicle state for weapon recharge. [Prior evidence](#reverse-vehicle-weapon-recharge)

### N2 animal steering

Academy SP follows the moving leader's previous point with a raised hull probe. The neighborhood limit applies before filtering the actor list. The distant route remains eligible while the leader stands still. Shared campaign steering owns approach and obstruction response, and native AAS supplies walkable terrain. Retest group spacing, leader changes and release after dismount in the vehicle arena with the N9 gameplay batch. No mount, combat or save credit changes.

## R5 control boundary

Fixed emplacements share mounted user validation. They have no independent movement state. V0/V1 must provide the mobile pilot and passenger snapshot inputs before the V10 transfer and ejection checks in [R5 rider command routing](jkx-network-source-inventory.md#r5-rider-command-routing). SP save ownership stays local to the controller.

### G1 campaign names on immediate mounts

[Spawn-field ordering](jkx-systems-source-inventory.md#g1-spawn-fields-and-property-lists) now preserves the final actor name and script alias on immediate NPC mounts. Deferred spawners still require distinct activation and removal checks. No change to rider identity or seat ownership.

### V0 vehicle profiles and activation

The immediate writer from `4e8ce7a02` skipped every named vehicle. [WriteCampaignVehicles](../../src/tools/q3converter/Q3Map.cpp "WriteCampaignVehicles") now keeps the trigger on a dormant entity. [Event_Activate](../../src/game/jkx/jk3/vehicle/Spawner.cpp "jkxVehicleSpawner::Event_Activate") creates the selected mount with its own NPC alias, yaw, foot-plane origin, flags and optional armor. Neither the trigger nor its activator occupies a seat. The profile supplies the NPC hull and one native driver position. The mounted actor keeps its own title.

- JK3SP — Raven `d71d53e` and OpenJK `260c59c2` agree on direct NPC_VehicleSpawnUse → G_VehicleSpawn → NPC_Spawn_Do. Count zero means one use, -1 repeats, and finite uses are spent before allocation. The native event guards synchronous re-entry. The BSP review found two `hoth2` and fourteen `t2_trip` spawners with available Swoop or Tauntaun definitions. Hoth3 entity 464 still requires the mission callback owner to bind `hoth3/taun_death`. Check one death callback after reload. Spawn scripts and unsupported profiles remain deferred.
- JK3MP — NPC_spawn.c schedules or replaces a delayed spawn on use. The arena writer has no server-owned mobile seat. The campaign mount rejects MP. V1 and V10 must establish authoritative occupancy and replicated creation before enabling MP activation. Check repeated delayed use, instance assignment and seat loss with two clients. The fighter hull uses a separate vertical offset, pending V6.
- JK2SP and JK2MP — no configurable NPC_Vehicle callback. Legacy walkers and fixed emplacements retain their existing dispatch.

The Release build and `openq4-q3-bsp` passed. The fixture covers actor and trigger names, counts, overrides and exclusions. At V10 check repeat activation, mid-count save and reload, a spent one-shot, and an empty native seat before boarding. Source review gives no live gameplay credit.

### V1 seat ownership and transfer

V1 extends the V0 activation finding to Academy arena ground profiles. The native mount has one driver. Q4 owns the joint, position, collision and exit clearance. JKX decides whether a rider can claim or release that position. The vehicle retains its own title during handoff.

- JK2SP keeps the legacy walker handoff and bypasses the configured reboarding timer. V3 owns the legacy inventory checks. JK2MP (85f5846) retains stationary guns. Its cheat mount path supplies no configurable driver. The stationary use path reviewed at 04e0eb89e remains separate.
- JK3SP follows G_CanJumpToEnemyVeh. The transfer path from 8cf49b7ee now uses the rider's selected enemy. It measures travel over the physics tick, with velocity available before the first sample. Even in the saved alignment window the rider must strafe and the height difference must be strictly below 50 units. The original side controls the throw. The queued swap rechecks both seats and actor identities. An ordinary release reserves a configured seat for one second. A transfer can restore the original pair on failure.
- JK3MP (Jedi-Academy d71d53e8 and OpenJK 260c59c2) uses NPC_VehicleSpawnUse and TryUse. A subsequent use replaces a pending spawn. The server checks the instance, team, rider state and seat before accepting a pilot. UpdateRider consumes jump and crouch before Q4 can schedule an extra exit. Walkers use the hatch. See [replica checks](jkx-network-source-inventory.md#v1-mobile-seat-replication).
- Both Academy paths select the boarding side against the vehicle right vector. Animal and speeder boarding release control after 70% and 40% of the clip respectively. The same rules feed the authoritative pose and replica playback. The campaign-only look target and transfer never execute on a client.

Release compilation and the Q3 BSP and JK2 combat policy fixtures passed. Checks cover deferred arena spawning, life and instance mismatch, the reboard deadline, opposite strafe, neutral input and the height boundary. No live result is claimed. At V10 use the vehicle course to check moving swaps in both directions, rollback, forced release, blocked clearance, save restoration and mixed-title riders. Test two arena clients with delayed binds, respawn, reconnect and a spectator. Recheck stationary guns. V5/V7 own movement replay and weapon arbitration. V6 owns fighter hulls and additional seats. V8 must check repair and destruction callbacks. Directional exit rolls and occupied walker takeover remain unqualified.

### V2 vehicle hulls and impacts

This supersedes the earlier missing arena seat and SP paired mass findings. The checks compare Jedi-Academy d71d53e8 and OpenJK 260c59c2. The proposed opposing-velocity dot product is commented out in DoImpact. Neither active implementation combines the two masses that way.

| Path | Decision and boundary |
|---|---|
| JK2SP and JK2MP | The legacy walker retains native animated collision. Outcast MP has no Academy profile contact path. Neither acquires Academy mount damage. |
| JK3SP | [CollideJK3SP](../../src/game/jkx/jk3sp/vehicle/Speeder.inl "jkxMount::CollideJK3SP") extends 5607f1365. Either participant can report a side ram before the 100 ms airborne gate. A continuing contact keeps its victim marker. Crash debounce applies to self impact. Force passed to another entity also considers fragility, water, team, victim toughness and the last pilot. Empty machines preserve the reversed retail time subtraction. |
| JK3MP | BG_VehicleAdjustBBoxForOrientation uses a static square on ground vehicles. [ApplyGroundHullJK3MP](../../src/game/jkx/jk3mp/vehicle/Hull.inl "ApplyGroundHullJK3MP") preserves the foot plane and sets half-width and height from the profile. Swoop radius changes from 24 to 16, AT-ST from 80 to 40. [CollideJK3MP](../../src/game/jkx/jk3mp/vehicle/Impact.inl "jkxMount::CollideJK3MP") checks pilot missiles, rotor impacts, landing velocity and the 200 ms deadline. The server uses pilot credit, reserving the 40x target multiplier for players and nonvehicle NPCs. Explicit NPC team precedes owner, user and no-damage team for knockdown. |

Q4 selects the actual slide or step contact. Its support probe at CheckGround also calls Collide, including while stationary. The [dispatcher](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::Collide") distinguishes that transient callback from impact and records support for campaign timing. Incoming momentum is sampled before native clipping. No transient probe flag is serialized. The actor brush rules from c62695b97 retain Outcast bit 4, Academy bit 8 and the arena low-health exception.

**Dependencies.** In SP the call and definition of G_VehicleDamageBoxSizing both require _JK2MP. Record that outcome inactive. SP BG_FighterUpdate still requires the V6 aircraft owner. Check its supplied bounds against MP orientation traces at bank and pitch limits. In MP the damage box requires surfDestruction and all four C through F wing bits. Only tie-bomber, tie-bomber2, tie-fighter, x-wing and z-95 enable destruction in the inspected profiles. At V8 compare three versus four wings removed and reject expansion into a wall. Terrain immunity requires an ET_TERRAIN owner with spawnflag 1. Check that target against an ordinary solid. The impact FX importer still needs ships/scrape_sparks and the SP camera owner needs the nearby fatal crash shot. Delayed push credit uses the pilot because the arena pusher record accepts players.

**Qualification.** Release compilation and openq4-jk2-combat-policy, openq4-jkx-saber-sweep and openq4-q3-bsp passed. Gate, size, team import and impulse fixtures give no gameplay credit. At V10 check resting support, continuing wall contact, reciprocal ram, riderless immunity, save restoration and two-client attribution on the vehicle course. Compare the same inputs against both legacy paths.

### V3 legacy walker control and AI

The legacy shell and the NPC are separate spawns. Neither SP title turns an autonomous opponent into a vacant seat. This extends the shared weapon and pursuit work in 18a1f82ff, 223d3a505 and 466ab006b.

- In Raven JK2 85f5846 and JK3 d71d53e8, g_misc.cpp misc_atst_use checks that the player is standing on the walker. OpenJK retains that condition and the legs check on release. [AddDriver](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::AddDriver") enforces support even on scripted entry. [FindClearExitPoint](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::FindClearExitPoint") checks the roof with the native player hull. The run windup already owns the legs. A refused exit leaves the seat and inventory intact.
- G_DriveATST lives in g_client.cpp in Outcast and g_vehicles.cpp in Academy. [Entry](../../src/game/Player.cpp "idPlayer::EnterVehicle") keeps the character and personal armor on the rider. The shell retains its own damage and armor. The two guns share a reserve charged before the muzzle check. [Exit](../../src/game/Player.cpp "idPlayer::ExitVehicle") clears the reserve and respects possession and weapon locks. Outcast requests the Bryar and first person. Academy requests the E-11 or no weapon, with automatic first person conditional on ownership and cg_gunAutoFirst. Native conversion imports both hatch cues. The staged Academy mesh includes head_hatchcover. The current Outcast mesh omits head_hatchcover_off, so check that separate surface during V4 pose work.
- Both AI_Atst.cpp implementations dispatch retained enemies before scanning patrol and idle. [ATSTAttack](../../src/game/jkx/sp/vehicle/Walker.inl "jkxMount::ATSTAttack") uses the sight grid, player posture, field of view, glass-aware traces and a bounded actor search after enemy loss. Academy applies culling and its extra hostility rules. The 100 ms decision interval does not throttle native movement. Both SP versions ignore the 128-unit advance flag during chase. Horizontal distance squared is truncated at the 640-unit bank boundary. A visible attempt starts the 500–3000 ms delay even with both side banks gone. NPC profiles use 80-unit radius, 180 eye height, speed 150 and 200 base health plus 50 per difficulty step unless overridden. The NPC target adapter still needs a controlled nonactor turret case.
- JK2MP has no mobile AT-ST AI or legacy player swap. JK3MP also has no legacy swap. Raven d71d53e8 registers NPC_Droid_ATST but disables its spawn and CLASS_ATST behavior. OpenJK 260c59c2 enables NPC_spawn.c and NPC.c dispatch. NPC_AI_Atst.c still leaves the gun switches commented and NPC_spawn.c supplies no walker weapon. The JK3MP arena NPC owner must resolve a replicated armed actor before qualifying acquisition, pursuit, LOS and a server shot. The configurable pilot path in V4 cannot prove that outcome.

Release build and focused combat policy, saber sweep and Q3 BSP fixtures passed. V10 must refresh walker assets and regenerate aas_walker for both vehicle courses. Repeat roof-only entry, blocked and moving exits, dismount with and without a gun, loaded component masks, patrol and cover pursuit on Vulkan. Earlier course results used the narrower hull and cannot qualify this change.

### V4 walker control and weapon selection

[VehicleSpeedJK3](../../src/game/jkx/jk3/vehicle/Movement.h "VehicleSpeedJK3") moves unchanged from the campaign header. Git b4524b9d2 introduced the signed acceleration, idle deceleration and reverse increments. The resolver traced ProcessMoveCommandsJK3 as the existing consumer. WalkerNPC.cpp and WalkerNPC.c apply the same increments with different speed storage and steering. The extraction retains the previous function digest and scores.

**Both campaigns.** Raven's g_weapon.cpp (Outcast 2925–3024, Academy 3758–3855) and OpenJK's wp_atst.cpp retain the same front, side and rocket decisions. CG_ToggleATSTWeapon changes the request immediately. PM_BeginWeaponChange and PM_FinishWeaponChange spend 200 ms dropping and 250 ms raising. [UpdateDriverATST](../../src/game/jkx/sp/vehicle/Walker.inl "jkxMount::UpdateDriverATST") samples the latest request at the end of the drop. Raising consumes its completion command. Outcast carries timing overshoot and Academy clamps it. The player spends ammunition and starts refire before a destroyed side gun rejects the shot. Autonomous attack delays stay independent. The four flashes feed native projectile execution.

The Outcast hatch underside is a hidden surface, head_hatchcover_off, with four triangles. The converter keeps it for the legacy walker so the empty hatch can open. Academy already supplies head_hatchcover. Component damage remains independent of hatch visibility.

**Academy configured walker.** WalkerNPC.cpp and WalkerNPC.c delay control for 1500 ms even with a hidden pilot. Use requests a swept exit starting behind the vehicle. Jump remains a legacy exit. SP follows pilot aim with a horizontal movement request and truncates walking speed to 96 at a maximum of 350. MP keeps 96.25. [ProcessWalkerJK3MP](../../src/game/jkx/jk3mp/vehicle/Walker.inl "jkxMount::ProcessWalkerJK3MP") scales yaw authority by speed, including reverse. Only the accepted local pilot replays input after [snapshot restoration](../../src/game/jkx/jk3mp/vehicle/Seat.cpp "jkxMount::ReadFromSnapshot"). Server and client apply BG_G2ATSTAngles chest pitch through [WalkerPoseJK3](../../src/game/jkx/jk3mp/vehicle/Walker.inl "WalkerPoseJK3"). Remote gait infers walking at the speed cap. V8 needs a replicated shock deadline to verify slowdown and recovery under correction.

**Outcast MP dependency.** In 85f5846, g_cmds.c G_PlayerBecomeATST toggles usingATST via the cheat command #mm. ClientThink_real excludes the player's movement hull from shots. ATST_ManageDamageBoxes positions a head 158 units up and two legs 32 units either side of the yaw axis. g_combat.c redirects damage. The JKX player and replication owners must first support the transformed player, its lifetime and a shot-excluded hull. PlayerRigMP currently requires humanoid bindings. Verify head and leg hits, misses between the legs, late join and death cleanup before enabling this command.

**Qualification.** Release compilation and the combat policy, saber sweep and Q3 BSP fixtures passed. At V10 refresh both walker rigs and check hatch visibility, timed gun changes, destroyed-bank costs, boarding, jump versus use, chest aim and remote gait in the staged Vulkan courses. Source review and deterministic checks leave these live results pending.

### V5 ground mounts

**Scope.** Neither Outcast release has Academy's configurable speeders or rideable animals. Both legacy walker drivers and the MP emplacement path bypass these commands. The Academy branches extend the seat and hull work in 7093e00fc and 8713fb606. Native Q4 hull queries, gravity, collision and animation execute the requests. JKX owns the command decisions.

**Campaign speeders.** Raven d71d53e8 g_vehicles.c calls orientation before movement. SpeederNPC.c 405–524 scales the speed cap by positive forward input, despite the Xbox comment. OpenJK 260c59c2 omits this scaling. [ProcessSpeederCommands](../../src/game/jkx/jk3sp/vehicle/Speeder.inl "jkxMount::ProcessSpeederCommands") follows the release, retaining b5cba4684's bounded AI speed request to prevent two pursuing pilots from amplifying one another's speed. Airborne and sliding commands suspend ram turns. A completed movement step over five units per second refreshes the slide clock. Swoop_cin has no hover height and stays on ground physics.

**Terrain.** SP bg_pmove.cpp PM_HoverTrace probes three hover heights, supports the first 30 percent and measures water depth. MP bg_pmove.c 695–840 probes one height, splits lift at half travel and uses discrete immersion levels. A lateral normal component above 0.5 pushes an MP bike downward. [HoverSupport](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::HoverSupport") and [MoveSpeeder](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::MoveSpeeder") share execution. SP preserves momentum above support and damps slides. MP uses traction to steer in air and samples support again after physics. The Q4 hover damper remains in place.

**Animals.** The Raven SP project selects AnimalNPC.c. OpenJK builds AnimalNPC.cpp with the same gait thresholds. The MP animal shares the [stride decision](../../src/game/jkx/jk3/vehicle/AnimalGait.h "AnimalStrideJK3") and clip blends. A reversing animal walks backward while the rider holds idle. SP suspends control on a descending 64-unit miss, buck or crash. The active source supplies no spontaneous buck trigger. After release [AnimalDefault](../../src/game/jkx/jk3sp/vehicle/Animal.inl "jkxMount::AnimalDefault") resumes the 622c6421e and 6523526a2 herd and AAS decisions. MP stops an empty animal and lets a speeder coast.

**Arena.** [ProcessGroundJK3MP](../../src/game/jkx/jk3mp/vehicle/Ground.inl "jkxMount::ProcessGroundJK3MP") turns from the previous speed, checks weapon eligibility for boost and uses the existing command and [local replay path](jkx-network-source-inventory.md#v5-pilot-correction). V7 owns actual mounted weapon selection. MP SpeederNPC.c 131, 260 and 323 also read electrifyTime. V8 must provide the replicated damage deadline and check boost eligibility, speed loss, steering disturbance and recovery across correction. MP speeder coverage remains partial.

**Qualification.** Release client, dedicated server and game module compiled. Combat policy including V5 hover, speeder, animal and arena assertions, saber sweep and Q3 BSP passed. At V10 check both SP ram directions, ramp and water transitions, constrained pilot braking, mounted and released Tauntauns, mid-slide restore and two-client replay. Retain the prior course evidence as historical until those Vulkan runs.

### V6 fighter flight

**Import.** VehicleRecords at 71b552bb3 and the campaign gate at dec19491f previously excluded fighters. The native converter now resolves the Lambda shuttle, TIE bomber and bomber2, TIE fighter, X-wing and Z-95 into six single-pilot actors using five new rigs. The X-wing canopy uses an inverse constant-alpha environment blend over its lit base. The profile test counts 15 vehicle records, 13 weapon declarations and two deferred experimental animals. YT-1300 retains its profile only. The asset owner needs a real rig before verifying its seat, sockets and clips. The cockpit glass and flight effects still need visual checks.

**Academy SP and MP.** Raven d71d53e8 and OpenJK 260c59c2 FighterNPC agree on the successful Board delay of 1500 ms and FighterIsLanded requiring a valid surface and exactly zero speed. [Admission](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::AddDriver") follows native driver acceptance. The player supplies lift instead of queuing an exit. Use becomes available after boarding. The hidden seat currently exits directly. Check slow lateral dismount pose separately. V7 owns the Lambda passenger and turret seats.

[Flight](../../src/game/jkx/jk3/vehicle/Flight.inl "jkxMount::FlyFighter") samples the configured landing height before consuming throttle. A normal Z below 0.8 or a miss rejects landing. Gear selection changes at 40 percent of the trace. The shared lift, strafe and throttle decisions use the vehicle profile and simulation step. Native Q4 sweeps the resulting velocity. [Turning](../../src/game/jkx/jk3/vehicle/Flight.inl "jkxMount::TurnFighter") uses direct campaign aim or arena speed-limited angle deltas and banks against yaw. Arena alternate control releases the normal clamps. The view owner still needs the speed-dependent input scale and full alternate pitch range. Check both settings at low and maximum speed.

[Campaign](../../src/game/jkx/jk3sp/vehicle/Fighter.inl "jkxMount::ProcessFighterJK3SP") truncates speed and returns empty craft to world gravity per g_active. The campaign space callback is disabled in the reference. [Arena](../../src/game/jkx/jk3mp/vehicle/Fighter.inl "jkxMount::ProcessFighterJK3MP") preserves float speed, checks space triggers and uses a pre-turn oriented box. See [pilot replay](jkx-network-source-inventory.md#v6-fighter-replay). The damage owner must supply wing and engine loss at V8. V9 needs forced-turn and hyperspace producers before testing these overrides.

**Outcast.** Neither variant has the Academy fighter callbacks. JK2MP has no equivalent flight branch. JK2SP 85f5846 G_PilotXWing enters PM_FlyVehicleMove through vehicleModel. Its ship MD3 is present, but the flyby export is scene-specific. The native converter, player and weapon owners must expose a standalone X-wing, a reversible player swap and selectable ATST_SIDE. Check 200 armor, zero gravity, camera distance 240 and height 100, primary gun, alternate rocket and restoration before closing that outcome.

**Evidence.** Release game, client and dedicated builds and fresh diagnostics passed. Combat policy covers launch, landing, strafe, gravity, hull extents and timing fields. Saber sweep, BSP and material fixtures passed. Native staging reported 15 meshes and 112 files. The fighter audit checked all six actors and weighted tags. At V10 use the isolated Vulkan arena to check takeoff, bank and turn limits, landing, unoccupied momentum, exit, SP save and restore, and two-client correction. No live flight result claimed.

### V7 mounted weapons

The original Academy release d71d53e8 gives campaign and arena pilots different firing loops in code/game/g_weapon.cpp and codemp/game/g_weapon.c. OpenJK c0d19447 later imported arena decisions into campaign firing with inert SP camera helpers. c9ab00e8 narrowed the player-zero damage multiplier to speeders. JKX follows the release for configured SP weapons. Earlier JKX work in eb2d69a1d, aee3f33c4 and e9128c531 establishes the mount, weapon and seat boundaries. JK2SP legacy walkers reuse muzzle clearance and native launch. JK2MP emplacement controls stay separate.

- Both Academy paths recharge a single round per eligible interval, even with no pilot. A long pause at capacity cannot produce a burst of catch-up rounds. Physical bank state survives handoff. Rider selection and lock state clear on release.
- SP checks physical sockets independently, including their empty attempts, and fires permanent links together. It traces 8192 units and considers a closely aligned enemy outside a slide. Player zero receives the release damage, splash and radius scale on configured mounts.
- MP rotates sockets or requires readiness and ammunition for a linked volley. The item edge switches optional links. The server checks wings, shock and rider state, corrects the muzzle ray, checks distant camera hits and applies axial lead. Missile tracking uses a 16384-unit trace and 500 ms grace. Native guidance still needs trajectory comparison. Mine owner contact becomes eligible after three seconds.
- The [weapon](jkx-weapon-source-inventory.md#v7-mounted-weapons), [saber](jkx-saber-source-inventory.md#v7-mounted-weapons) and [network](jkx-network-source-inventory.md#v7-mounted-weapons) findings separate visible rider input from pilot weapons.

Two MP turret outcomes remain blocked. Only the YT-1300 assigns turrets in the inspected definitions. Its rig is missing. The Lambda shuttle has view and muzzle tags but commented assignments. The converter owner must validate the assigned rig, arcs, tag transforms and target reacquisition. The MP seat owner must bind independently replicated passengers before testing competing input, release and late join. A pilot reference cannot identify eight passengers.

Release compilation and the combat-policy, saber-sweep, BSP and material fixtures passed. Native profile checks covered 15 profiles and 13 weapon definitions. The two experimental mounts remain deferred. V10 must compare occupied and empty recharge, bank handoff, launch attribution, lock release, camera alignment, moving mine contact and remote animations in Vulkan. Check SP guided fire and MP muzzle effects separately. No live result claimed.

### V8 vehicle damage

This review supersedes the earlier missing and partial findings for vehicle.shield-state, vehicle.surface-damage and vehicle.death-delay. The SP and MP files share names, but the SP compilation guards matter. Raven d71d53e8 code/game/g_vehicles.c encloses the component helpers and G_VehUpdateShields in _JK2MP. OpenJK 260c59c2 code/game/g_vehicles.cpp lines 2661–3152 retains the guard, including the guarded calls at initialization and recharge. Both SP publication and SP fighter component outcomes are inactive. Campaign armor, shield expenditure and regeneration are active. Outcast walkers retain the V3/V4 arm thresholds, native saved mesh mask and immediate death. JK2MP emplacements have no configured mount banks.

**Shields.** The Q4 vehicle damage path (history 191be917b) computes the hit once. Its new default hook passes damage through unchanged. Academy configured mounts use [ApplyHullDamage](../../src/game/jkx/vehicle/Damage.inl "jkxMount::ApplyHullDamage") to spend shields even without a pilot. SP checks against half the original hull value, with rounded 40% protection below the boundary and one-point leakage. Arena hits use the MP armor flags and bypass disabled shields. Both Update loops leave lastShieldInc unchanged. Positive partial banks gain one point per update once the initial interval has elapsed. A depleted bank stays down. Arena peers reconstruct shield tenths from exact replicated units.

**Components.** The native converter preserves mesh order and damage sockets. Arena weapon contacts trace the posed mesh before assigning a named region. A missed trace does no regional damage. Release codemp/game/g_combat.c excludes the zero-valued nose on this path. Slide impacts probe ahead and then to either side before using the plane. Losing one component can expose a second on the same impact. Zero health and the negative sentinel differ between the two paths. [Damage flags](../../src/game/jkx/jk3mp/vehicle/Damage.h "ShipDamageFlagsJK3MP") preserve the release heavy-first comparisons in codemp/game/g_vehicles.c lines 2760–2819. OpenJK changed the order and thresholds. Q4 owns collision, model tracing, surface suppression and the radial damage query. The server owns component totals, crash credit and the ten-second shock deadline.

**Destruction.** The V7 mount (bfec06e90) rolled campaign delays for arena hulls too. [StartDeathDelay](../../src/game/jkx/vehicle/Damage.inl "jkxMount::StartDeathDelay") uses a nonzero override before the profile default. SP armor loss rolls 4000–5500 ms once. Pilot loss above half speed, saber separation and abandonment select ten seconds. Terminal SP impacts skip the armor roll. Arena fighters above 500 impact damage request immediate destruction. Other arena hulls consult explosionDelay. Animals skip the hull burst. The saved event carries its own deadline and references. Native entity dictionaries preserve damage and abandonment state. Eject before applying the optional rider suicide hit, then resolve one floor-traced burst with campaign player or arena world credit.

**Checks.** Release build and the combat-policy, saber-sweep, BSP and material fixtures passed. V8 covers shield and death boundaries, pilot launch, ship regions, packed status, model selector limits and crash thresholds. The native conversion audit passed on 15 profiles, 13 weapon definitions and six fighter rigs. Eight fresh diagnostic passes were clean. Staged game_x64.dll matched builddir/content/jkx at SHA-256 F01569F928270DA8BB7FA67079F2D70A5895155FA747C02FF122B8DF7C8C36D1.

V9 owns bounce, spin and steering failure. V10 must still verify dedicated-server posed hits, wing removal across replay and late join, shield recharge with an empty seat, simultaneous rider loss and destruction, and a mid-delay SP save/load with one terminal event. Check both legacy walker arms and JK2MP emplacement damage in the same Vulkan batch. No gameplay verification was assigned here.

### V9 exceptional flight

V9 follows the V6 controller (33f21852c) and V8 damage owners (62ce3bd07). Academy release d71d53e8 and the OpenJK SP and MP vehicle updates call FighterNPC AnimateVehicle even without a pilot. Neither Outcast variant dispatches a fighter. This review covers five Academy outcomes.

- **fighter-animation**. [FlyFighter](../../src/game/jkx/jk3/vehicle/Flight.inl "jkxMount::FlyFighter") passes landing and ground fraction to the shared pose decision. Gear and wing flags advance separately. [SetFlightPose](../../src/game/jkx/jk3/vehicle/FighterPose.inl "jkxMount::SetFlightPose") blends available clips over 300 ms, keeps the flags when a rig lacks a clip and plays the arena landing cue on gear opening. Hyperspace suppresses arena wing opening.
- **fighter-failure**. Campaign hull depletion also delivers the breaking hit to actor health. The pending destruction event keeps flight running. Both paths preserve the release remainder order and asymmetric pitch test during fatal descent. Arena shock, removed surfaces, nose and wing faults have separate control paths. Campaign lacks the arena component producer, so its two dormant malfunction checks have no target. Native collision feeds local angular response and server damage.
- **hyperspace**. Release codemp/game/bg_pmove.c has one PM_VehFaceHyperspacePoint. Use the corresponding OpenJK branch @1 and leave its alternate @2 unbound. Arena trigger contact resolves authored entry and exit markers on authority. Alignment at 90 degrees per second pauses travel until all three axes match. The pilot levels pitch and follows yaw. Contact at three seconds transfers the relative position once, then the speed falls for the last second using Raven's 0.75 divisor. The native bind carries the pilot. Boundary contacts instead order a turn toward the marker for twice traveltime.

Release compilation and the combat policy, saber sweep, BSP and material suites passed. Six converted fighter profiles passed the binding checks. V10 owns live wing and gear playback, delayed death after reload, remote collision correction and a server transfer with an occupied fighter. These fixture results give no live gameplay credit.

### V10 vehicle declarations

V10 exposed a conversion defect during the first live run of the V6 fighter roster (33f21852c) with V8 damage and V9 sound declarations. The native declaration lexer read the dash in the X-wing key as punctuation. Academy SP rejected the spawn, the dedicated Academy server rejected the map, and TIE and Z-95 definitions collided under truncated names. The original profile fixture accepted the same malformed text.

[VehicleRecords](../../src/tools/q3converter/Q3Vehicles.inl "VehicleRecords"), VehicleActor and VehicleSounds now quote dash-containing identifiers and sample paths. The original vehicle identifiers still select the same profiles. The two Outcast modes have no Academy fighter registration. Regenerate Academy vehicle data and actors with convert_vehicles.py. The strengthened check rejected the old TIE bomber declaration and accepted all six rebuilt fighter rigs. Both the campaign and the arena server subsequently spawned the X-wing, with a bound pilot in each. See the mounted qualification evidence for the scope of each run.

### V10 mounted qualification

Reproduce with the staged JKX client and dedicated server, the existing charge-light and prediction profiles, and JKX_TEST_RENDER_API=vulkan. Run vehicle_arena.py --navigation-only before the course cases when the walker bounds change. Both course walker hulls now span ±80 with 83 areas each. The Academy swoop graph has 77. No campaign map or lighting was rebuilt.

- **Both campaigns.** On the V9 game module (8E3C9705F03C), [the course](../../tools/tests/jkx_vehicle_course.py) passed --family legacy --fire and --family academy --fire. Ground entry failed, roof entry succeeded and both pilots fired ports 1 through 4 before returning to their respective Bryar and E-11. The --gate jk2 and --gate jk3 autonomous walkers reached Y 736.3 at 14144 and 14288 ms.
- **Academy ground.** The configured walker fired four alternating port pairs then its rocket. The swoop fired eight shots 112 ms apart after holstering the rider weapon. With --restore, the occupied speeder released the pilot once before destruction and the Tauntaun resumed travel. The turbo case reached 1900 with a single start and the same deadline after reload.
- **Pilot AI.** The medium pilot acquired a ride and fired. The first loss test left the target in saber range, cutting the vehicle before save. Moving behind the perimeter immediately after boarding isolated contact expiry. On --loss --restore the scout released at 23888 ms, on the same tick as expiry. The paired course assigns enemies before the first autonomous scan so the scouts cannot pick empty vehicles. Both boarded at 2768 ms and fired after restore on the seat fix build (4A93A4D5E9F5). Earlier [pilot expiry evidence](#pilot-contact-expiry) remains historical.
- **Academy flight.** The [SP fighter fixture](../../tools/tests/jkx_fighter_sp.py) seats a pilot by script and separately damages an empty craft. On E28E5334B875, 700 shields and 1500 hull fell to 0 and 400. The breaking hit left 950 actor health across reload. Destruction ran once at 9312 ms for a 9310 ms deadline. The occupied craft climbed from 0.25 to 328.70 with masks 2, 0, 1. This checks animation requests, not visual playback.
- **Reload and handoff.** Both legacy walkers resumed travel and released the driver on E28E5334B875. The Outcast fixture holds fresh input through the stationary run start after loading. The moving left transfer preserved 2187.4 units of travel through reload. The displaced scout finished at 6880 ms against a 6872 ms deadline. The abandoned swoop took one terminal impact at 10480 ms. The spawn drop before boarding is outside that interval.
- **Arena.** Both R5 fixed guns passed on the V9 DLL with 100 ms latency, 11 alternating shots and eight bind/release pairs each. Only Academy has mobile pilot replay. See [the two-client results](jkx-network-source-inventory.md#v10-mobile-replay).

**Limits.** The vehicle owner still needs a supported passenger or turret rig for a passenger takeover. The world owner needs paired flight portals and a course with water for live transfer and submersion. Check each contact before and after the travel deadline, then repeat against the observer. The H13 vehicle FX owner must translate the swoop shotFX into the native bolt profile and check visible trails. Mounted swoop shots issued an empty bolt profile warning. The firing and ammunition assertions do not qualify projectile graphics. These observations are recorded separately from baseline gameplay verification.

### Ground vehicle ion damage

V4, V5 and V8 follow-up. Academy MP release d71d53e8 and OpenJK 260c59c2 agree on the following order.

- G_Damage (release codemp/game/g_combat.c 4389–4402) starts shock before shield absorption. [DempShockJK3MP](../../src/game/jkx/vehicle/Damage.inl "jkxMount::DempShockJK3MP") draws only after expiry. Both player attack modes use the same damage type. Speeders and walkers get 3000–4000 ms and animals get 300–800 ms. Repeated pulse contacts cannot renew an active timer. A direct missile alone adds 200–500 ms to an eligible speeder after damage, capped at four seconds remaining (g_missile.c 700–724). The landing test uses the flight trace, not hover support. No inspected retail loadout equips ion_blaster. The player weapon cannot deliver a fighter ion hit.
- [Ground commands](../../src/game/jkx/jk3mp/vehicle/Ground.inl "jkxMount::ProcessGroundJK3MP") apply the moving yaw oscillation after steering, bypass only the hand weapon test on a requested turbo and damp signed speed after limiting it (SpeederNPC.c 342, 481, 547). [Walker commands](../../src/game/jkx/jk3mp/vehicle/Walker.inl "jkxMount::ProcessWalkerJK3MP") halve the forward cap before the walking limit without changing reverse or turn authority (WalkerNPC.c 224). Ground commands recover at equality. Walker firing and shield bypass already check the same deadline.
- V8 commit 62ce3bd07 supplies the absolute deadline in the existing seat snapshot. Only the server draws durations. The predicting pilot uses the restored value. Q4 advances its clock on frozen frames in RunFrame and ClientPrediction. [ThinkMatchPaused](../../src/game/jkx/jk3mp/vehicle/Seat.cpp "jkxMount::ThinkMatchPaused") preserves boarding, shock and turbo recharge timing around the inherited physics and animation pause. No packet or save fields changed.
- Neither Outcast variant has the Academy mount decision. Academy SP's comparable speeder branches require _JK2MP. Its DEMP2_StunTime is a separate NPC reaction. Existing campaign control, legacy walkers and stationary arena guns remain separate.

#### Ground shock qualification

Release DLL SHA-256 `9250924EF86AB2725B9BECA5AF99DA605B3B9DA3816857152632909FF9101B5C` matched the linked and staged modules. The combat policy, saber sweep, Raven text, BSP and material suites passed. V5 and V8 static assertions cover deadline boundaries, draw limits, impact cap and exclusions, turbo gates, positive and negative yaw, signed slowdown and walker caps.

`python tools/tests/jkx_ground_shock_mp.py --q4 <Q4-root> --x 3840` ran two dedicated sessions with a muted 720p Vulkan client, 100 ms simulated latency and isolated prediction profiles. The player walked to the pickup after joining, fired once and charged a second shot after expiry. Each pulse made six contacts with one deadline.

| Unoccupied target | Replica health | Initial shock | Impact extension | Next pulse |
|---|---|---:|---:|---:|
| Swoop | 80 → 45 → 0 | 3594 ms | 287 ms | 3807 ms |
| Configured AT-ST | 1500 → 1465 → 1417 | 3204 ms | None | 3862 ms |

These runs establish authoritative hit timing and client hull damage. V10 still needs a moving pilot and shooter to compare steering, fire suppression, pause recovery and restored command deadlines under packet loss. Neither test asserts a live occupied correction.

### Occupied ground replay

V10 follows d4d789f88 and the unoccupied 4c43048ce checks. The Academy arena server calls ProcessMoveCommandsJK3 after boarding. The predicting pilot enters [PredictMountJK3MP](../../src/game/jkx/jk3mp/vehicle/Seat.cpp "jkxMount::PredictMountJK3MP") only after matching the driver, bind, instance, spawn and life. A remote observer consumes the seat snapshot without driving it. Both routes use the V4 walker and V5 ground commands. The trace_vehicle diagnostic records command time, deadline, accepted speed, yaw and input before physics. Retain the last replay of each command when comparing to the server. A hovering craft can coast even when the requested speed is close to zero. No SP or Outcast path acquired this controller.

Run `tools/tests/jkx_ground_shock_mp.py --occupied` with the staged client and dedicated server. Two muted Vulkan clients used independent prediction profiles at 100 ms forced latency. The pilot requested 100% packet loss for 320 ms around the other client's primary shot. Both clients observed 35 hull damage on each vehicle. Only the pilot ran local ground commands. Release game_x64.dll SHA-256 matched the linked module at `2FEAE75B84E0BD61E5D38A1F8A94C749EC1B94B11D9D2669C40FD7D0C5EF262B`.

| Vehicle | Shock interval (ms) | Exact shocked ticks | Exact recovered ticks | Authority |
|---|---|---:|---:|---|
| Walker | 44960–48908 | 207/208 | 85/86 | Speed capped at 175, recovered to 350. Held fire produced its first laser at 48912. |
| Swoop | 44992–48992 | 211/212 | 23/24 | Impact extended 48691 to the four-second cap. Speed request settled at 0.3122 with yaw disruption and exceeded 438 after expiry. |

These are last-replay comparisons of forward commands by simulation time, including buttons, deadline, speed and yaw. Walker trigger onset, both input releases and the first swoop steering step each differed for one tick. The check rejects consecutive divergent ticks. The swoop recording used a shorter forward hold than the final fixture. These runs do not establish equal physical transforms, exact network loss timing, occupied charged shots or pause recovery.

### Vacated seat clock

V2 and V10 follow Academy MP g_vehicles.c Eject. After leaving, the mount rejects a new pilot for 1000 ms. Commit 7093e00fc kept this deadline separate from the boarding animation. In d4d789f88 the Q4 competitive pause shifted the boarding animation and DEMP timers but still consumed the empty seat delay. [ThinkMatchPaused](../../src/game/jkx/jk3mp/vehicle/Seat.cpp "jkxMount::ThinkMatchPaused") now shifts positive reboardAfter values on the server by the frozen frame delta. The client cannot grant Use, so this deadline stays out of the seat snapshot. Academy SP transfers bypass the wait, both legacy walkers remain exempt and Outcast MP uses its stationary gun path. CheckPausedReboardJK3MP checks the optional sentinel, rejection before expiry and admission at equality with 2500 ms frozen. Live re-entry during a timeout remains a separate check.

### Occupied shock through timeout

V10 used `tools/tests/jkx_ground_shock_mp.py --pause`, two Vulkan clients, 100 ms forced latency and a pilot drop window on recovery. The temporary DM declaration and player countdown place the match in GAMEON before choosing driver and shooter. Linked and staged Release game_x64.dll SHA-256 was `65C287BF6027F0F1D87E9C050A2F9C055B860D68A126BC74C848EF8D603F9D23`. Server samples retained hull health, pose and velocity across pause and resume countdown. No pilot commands ran between frozen reports.

| JK3MP pilot | Original expiry | Adjusted expiry | Frozen ms | Matched forward ticks during shock | After expiry |
|---|---:|---:|---:|---:|---:|
| AT-ST | 52677 | 59493 | 6816 | 138/140 | 155/156 |
| Swoop | 53124 | 59924 | 6800 | 131/131 | 131/134 |

The walker fired at 59504 after recovering. The swoop took 35 from the bolt and 7 more from four logged world impacts after acceleration. Both clients agreed. The walker recording used immediate pause. The swoop recording waited for trigger release. Final assertions were replayed against those recordings and both previous unpaused runs. Six isolated differences remain across 561 forward ticks.

A separate immediate pause on the swoop exposed [repeated fire](jkx-network-source-inventory.md#timeout-trigger-release). The [primary release retest](jkx-network-source-inventory.md#timeout-release-qualification) passed on both titles. V10 still needs a live vacated-seat trial, weapon recharge and impact cooldown checks, passenger transfers and portal traversal.

### Vacated seat admission

V2/V10 follow 7093e00fc and 852cac831. Academy MP g_vehicles.c Eject reserves a vacated seat for 1000 ms. The server calls TryUse, validates the actor and 64-unit trace, then enters the native vehicle controller. [AddDriver](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::AddDriver") reports a blocked request and its absolute deadline only for an arena mount with trace_vehicle enabled. The denial comes after CanBoardJK3MP, so a miss, weapon change or held-input gate cannot count as a successful cooldown check. Admission still belongs to the server. Legacy, campaign transfer and fighter dispatch decisions are unchanged. JK2MP has no Academy mounts.

### Vacated seat qualification

V10, bf50b2cc3. Run `tools/tests/jkx_ground_shock_mp.py --reboard` on the existing Pit contact overlay. Both cases used a dedicated server and two muted Vulkan clients at 720p with 100 ms forced latency. Release game_x64.dll SHA-256 matched the staged module at `4ED217E50BA9C647E54E1409382F66282D236CDB08AD6481ED7623A89C085B10`. The match entered GAMEON before choosing drivers. After a normal exit the server paused and resumed with a five-second countdown. Held Use spanned the return to play. Times are server milliseconds.

| Academy MP seat | Exit | Frozen | Rejected requests | Deadline | Accepted |
|---|---:|---:|---:|---:|---:|
| AT-ST, same driver | 53872 | 6816 | 8 | 61688 | 61696 |
| Swoop, other driver | 49504 | 6816 | 9 | 57320 | 57424 |

The first eligible Use succeeded within one 112 ms retry period. Both server and accepted client resumed ground commands. The other client had no subsequent local ground commands. The final countdown and observer assertions were replayed on the recorded logs. This checks an empty seat, distinct from promotion of an already seated passenger.

### Passenger and portal dependencies

V7/V10 follow-up to 33f21852c and 446aba2cb. Academy MP g_vehicles.c in d71d53e8 admits passengers and promotes the first on pilot exit. The staged LambdaShuttle profile has four passenger places and hides riders. It can exercise the shared driver attachment without a separate turret rig. Current AddDriver, seat snapshots, controller replica binding and command prediction assume one pilot. The vehicle and replication owners need ordered passenger identities, lifetime checks, removal and promotion without granting passengers pilot input. Check three clients through admission, ejection, promotion, disconnect and late join. The YT-1300 turret rig is a separate dependency. The SP branch excludes multiplayer passenger admission. Campaign swoop takeover follows its own path.

Academy MP g_trigger.c handles trigger_hyperspace. Neither campaign supplies this flight trigger. The world fixture owner needs paired markers, initial occupied contact, clearance for the three-second alignment interval at 10000 units per second and an observer at the exit. Check the rotated offset, retained pilot and recovery at four seconds. The current short Pit course and on-foot teleport test do not establish this.

### Lambda passengers

V7 follows the controller introduced in 7093e00fc and fighter dispatch in 33f21852c. In Academy MP (OpenJK d71d53e8, codemp/game/g_vehicles.c, Board and Eject), additional riders take the first free passenger slot. Pilot departure clears controls and promotes the first remaining passenger. The multiplayer branch is absent from both SP control paths and JK2MP emplacements. The original single pilot and SP takeover gates remain in place.

Q4 owns driver binds, clearance and position input. Only a hidden JK3MP fighter with a positive passenger limit adds bound positions at spawn. The Lambda has four. [AddDriver](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::AddDriver") still checks player, team, re-entry and mount state before [passenger admission](../../src/game/jkx/jk3mp/vehicle/Seat.cpp "jkxMount::BoardPassengerMP"). FighterNPC.c Board (lines 140–146) starts a 1,500 ms vehicle hold even for an additional rider. Without that hold the same Use press could immediately eject a passenger after 100 ms. Occupied seats retain their own actor references and life checks. [Promotion](../../src/game/jkx/jk3mp/vehicle/Seat.cpp "jkxMount::PromotePassengerMP") reassigns the native controller without replaying boarding or rebinding. Passenger Use releases only its own seat. With two riders, all five initial exit sweeps hit the other player at fraction zero. [Exit clearance](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::FindClearExitPoint") excludes the other occupied bodies only during that query and restores the clips it disabled. External obstacles and destination hull checks still apply. Destruction iterates backwards with promotion disabled. Both campaigns retain a single position and the original save path.

The server orders seats. Clients resolve interchangeable hidden passenger positions from actor binds. Only the authoritative pilot identity can drive. See [replica ownership](jkx-network-source-inventory.md#lambda-replica-ownership). This covers transport, leaving vehicle.turret-passenger open. The YT-1300 needs its assigned turret rig, replicated gunner ordinal and a check of independent aim, fire and departure. V10 checks the Lambda with latency, including pilot exit and replacement lift.

### Lambda handoff qualification

V10, 4996f1224. Release game_x64.dll SHA-256 D61E3791CDCD6035D04DCB2F1DC469C00CF4934B3E0DB00D983DB648A719D227 matched the staged module. Five native fixtures passed (combat policy, saber sweep, Raven text, BSP and materials). Fresh clangd diagnostics reported no errors in the edited files.

Run `python tools/tests/jkx_passenger_mp.py --q4 "<retail Q4 root>" --x 3840 --latency 100` against the staged Academy contact fixture. The initial match-phase gate timed out in warmup. This test synchronizes two active players directly after joining and checks the vehicle independently of competitive round transitions. The isolated Vulkan run used a dedicated server and 100 ms simulated latency. Player 1 boarded at 50,400 ms and player 2 at 52,832 ms. Passenger lift input after boarding left the hull at Z 292.25. Ordinary Use released player 1 and promoted player 2 at 55,232 ms. The same lift input now took the server to Z 328.6. Both clients observed entity 41 at 3,000 health and returned to Z 292.25 with the promoted rider hidden and the former pilot visible.

Remaining V10 checks for the vehicle and network owners include filling all four seats, a hole in the queue, pilot disconnect, late join and destruction with several riders. No SP or JK2MP live claim follows from this Academy test.

#### H26 mount binding review

The [fingerprint review](jkx-sourcemap-qualification.md#h26-fingerprint-review) resolves eight vehicle selections in their including translation units. Two animal formation helpers serve Academy SP, four walker opponent and visibility helpers serve both campaigns, and rider impact and oriented ground hull serve Academy MP. The prior int reference came from parsing the fragment without its owning type. The bodies and control order match the original JKX commits. No change to rider prediction or collision.

## X10 boarding and control

Cross-check 7093e00fc, f17e4ae6b, 8713fb606 and 33f21852c against Academy d71d53e8 and OpenJK. Neither Outcast variant has the Academy configurable seat contract. The SP AT-ST and locked gun keep their own activation and view paths.

* BG_VehicleGetIndex uses the vehicle block identity. VehicleRecords resolves the first swoop block, keeps the shadowed red declaration separate, and checks both gun and turret references. VehicleActor exports models, tags, sound and effects for available rigs. YT-1300 has data only. Do not select its missing rig, red by filename or an invented saber idle clip. The two experimental mounts stay outside the supported roster.
* SP_NPC_Vehicle and NPC_VehicleSpawnUse select direct campaign use or replaceable delayed arena creation. NPC_Spawn_Do checks Academy SAFE before spending a use. A native floor trace uses the converted foot hull. Successful exhaustion fires the authored target and substitutes closetarget for NPC_target on the last vehicle. LinkVehicleCallbacks emits translated campaign callbacks on the vehicle with its parameters, never on a dormant trigger. Check Hoth3 t464 → taun1 → taun_death → wampa1 separately from unresolved callbacks.
* G_VehicleUpdate uses spawnflag one differently. Campaign checks the player sightline after noVisTime. Arena remembers the first driver, refreshes the deadline while occupied or inside the radius and destroys on disconnect or strict expiry. Preserve the epoch during match pause. The MP spawner now passes the ceiling-rounded drop interval to fighter boarding.
* BG_VehicleAdjustBBoxForOrientation encloses upper and lower nose, tail and wing points. Ground uses a square width footprint. Native trace obstruction retains the last flight bounds, while remote snapshot readers accept the replicated orientation. Recheck a bank into a low ceiling against a remote observer.
* ValidateBoard, EjectAll and UpdateRider use native positions and driver lifetimes. Check the boarding lock before changing position. Sweep exits from the requested side using rider clearance, preserve forced Q4 removal on failure and use the accepted direction for roll or jump. Arena passenger and droid release precede destruction. Campaign still lacks the passenger and droid lifecycle. Check Use dismount clips separately from launch requests.
* SpeederNPC and AnimalNPC select motion and attack clips through AttachRiders, including arena reverse, gun direction, hand and jump intent. The shipped humanoid library has BOTH_VT_IDLE_SL and SR only. Respect missing-clip behavior. Check flight passengers and late join during a pose. G_CanJumpToEnemyVeh rejects unavailable and contested transfers. PilotThrown validates the original boarder by spawn identity instead of requiring an unchanged combat target. Retest a rival AI switching enemies during the throw.
* Rechecked adjacent driver cleanup, command, focus, weapon and script consumers. The shared SAFE query retains the four-candidate cap. Native networking, saber contact and campaign player progression remain with their existing owners. No MP vehicle behavior was inferred for JK2.

## X10 mounted weapon control

Academy SP keeps its 8192-unit shot and aligned enemy substitution. The campaign camera helpers are stubs. Arena aim uses the vehicle eye, camera obstruction and intersection before lead. Both use the converted Raven origin. The shared projectile start trace accepts explicit bounds. Campaign guns test at muzzle height with a five-unit box. Arena guns trace the projectile hull from the vehicle. An obstruction moves the shot start instead of cancelling a linked bank. Existing on-foot traces pass their original dimensions. Arena lock release distinguishes cloaked targets, missed traces and non-client hits. Campaign has no continuous pre-launch lock producer for positive lock times. Verify obstructed linked banks, mine ownership, guidance, long camera convergence and lock loss on the vehicle course.

In campaign play, SetScriptWeaponSP can request a thermal under PM_WeaponOkOnVehicle while manual choices remain saber and blaster. Think observes the attack deadline, AttachRiders handles primary charge and release from the hand, and alternate input stays with the mount. Check a mid-hold reload, turbo interruption and the last grenade. Arena pilots pause switching and suppress fire during interrupted hand actions. Remote slot cooldown alone cannot identify left or right attacks, so remote rider pose remains open with the multiplayer animation owner. Verify both sides against a connected observer.

The portable hinge, turret class filters, reciprocal mounted input and Classic health decisions have separate presentation and world entries. The campaign and arena player Think bindings retain their existing title guards. The thermal deadline only applies inside the Academy campaign rider branch. The mounted effect uses the existing bound effect event and keeps the message layout. No save layout changes.

## X10 impacts and damage

Academy campaign DoImpact now emits the hull's impactFX for the appropriate ram and crash branches. The existing focus camera handles nearby lethal impacts. Arena PM_VehicleImpact uses fighter versus vehicle eligibility, collision severity, debounce, terrain, and driver credit. V2, V8 and V9 supplied the contact, damage and ownership paths. Native Q4 supplies collision and the authoritative server sends one burst. The terrain exemption is limited to the authored class and flag. Raven RMG terrain still needs a native collision importer before that branch can be qualified. OpenJK frees the terrain spawner. Do not equate ordinary BSP floors with that class.

The MP passenger promotion and crew cleanup decisions share the existing vehicle controller. Immediate destruction credits the direct attacker, its pilot or the previous crash attacker as appropriate. Rear section droid loss uses world credit without an enemy. Campaign vehicle death remains separate. Recheck a direct collision, ram, fatal hit, surviving walker pain, lost rear surface and detonation with riders on the staged vehicle course.

## X10 flight and recovery

Following 33f21852c, 62ce3bd07 and 446aba2cb, the controller uses the actor's vehicle type, the live pilot and session mode. No new save fields or snapshot bits. Outcast has no configurable fighter. The JK2SP cheat uses a different player-owned mesh. JK2MP remains on foot.

* Fighter steering. Academy SP accepts profile mouse coefficients with OpenJK's sensitivity switch. Raven d71d53e8 codemp uses the previous pilot axes and speed-scaled mouse input. OpenJK 260c59c2 gates that control scheme out and limits yaw and pitch travel by speed. Keep the bounded arc with authored axis coefficients, avoiding a second speed multiplier. Alternate control bypasses the normal pitch limit for a human pilot. Rear heavy damage takes precedence over light, including the unexpected higher speed cap. Compare engine flags under turbo and touch-down yaw at the landing threshold.
* Control and recovery. Use the existing SP lift and landing branches. Both SP ship boundary and space touch assignments are commented out in g_trigger.cpp. No active authored campaign turnaround or hyperspace input was found. In MP, the hull checks flight volumes before applying input. Pilot command replay uses existing damage, steering, drop and transfer state.
* Friction. Campaign repeats the authored coefficient with minimum control speed. Arena uses speed times six. Retain downward velocity through damping and let Q4 fly movement own collision. The fighter still needs water level and timed knockback inputs for the corresponding friction branches. Movement owns the missing support, to be checked by comparing wet and dry drift and the end of the impulse window.

## XL70 liquid friction

Academy PM_SetWaterLevel and PM_Friction sample feet, integer midpoint and eyes in order. FlyFighter uses the original center and native Contents excluding the vehicle. SP uses the half height minus four convention from ViewHeightFix. MP uses 36 and excludes player support from friction only when dry. See 206c6d803. Ordinary damage knockback is gated in both retail paths. Check the first SP view height and liquid boundaries live. Outcast flight cheats and walkers stay separate.

## XL180 Rider strikes

Academy MP PM_VehicleWeaponAnimate chooses the side on the pilot. Record an accepted animation once and send its pilot generation, start, end and pose in a new 17-byte event. Remote saber and pistol playback use the original start, including first visibility, and reject obsolete occupants. Native snapshot and campaign save layouts stay intact. Other variants do not consume this event. Check a late join, timeout and remount during a slash live after the focused pose checks.

### XL240 rider focus

Academy CG_CalcIdealThirdPersonViewTarget and G_EstimateCamPos share pilot origin plus eye height in ordinary mounted views. Seat focus and the weapon trace now agree there. SP retains pitch, turn and time scaling. MP keeps the focus tight and clips the eye independently of authoritative aim. Rewind, release and new seat generations clear interpolation. Verify near-wall and late-join behavior. Passenger turret qualification requires the missing YT-1300 rig from the vehicle importer. Check both passenger assignments when available. Outcast keeps its existing camera decisions.

### XL280 Classic saves and runner effects

The campaign driver release is implemented for the current ground vehicles. EjectAll still depends on passenger seats on lambdashuttle and yt-1300 and the x-wing droid attachment. The Academy fighter importer and seating owner must supply those references. Check destruction, restored passengers and individual release. Keep rider pose separate until flight and ghost transitions are covered.

### XL311 Campaign prompts and movement decisions

Both Academy ProcessOrientCommands paths retain the pre-turn bank while strafing or recovering. TurnFighter caps ordinary roll before deriving yaw. Native assertions cover unbounded and limited bank, strafe and recovery. No change to Outcast. Check forced steering and timed knockback during live movement. The passenger turret check still needs the applicable shuttle or freighter seats.

### XL320 Classic motion and shared decisions

Academy MP g_trigger calls TeleportPlayer with angles. Apply 160 ms of knockback friction suppression from actual contact while retaining water drag. Existing snapshots imply only the interval ending at launch + 3160 ms. Later contact needs server correction. Pause shifts drop, impact and transfer deadlines. ForceHeading uses the existing real-pilot pitch gate. Check late contact, the separate NPC spawn delay and terrain impact on an RMG receiver. No new fields on the wire.

### XL340 Creation and flight

Since 33f21852c the campaign fighter reaches FlyFighter. Like BG_FighterUpdate it tests the supplied bounds down to landingHeight. Only arena flight rotates the hull. Compare two bank angles over a ledge. Initial knockback suppresses both campaign dry drag terms while water still contributes. In MP ProcessOrientCommands retains forced heading without a rider until expiry. G_VehicleDamageBoxSizing overwrites back from nose twice after all wings break. The level box degenerates and banking can invert it. Vehicle collision needs a valid bounds decision and clear versus obstructed checks.

### XL350 Classic controls and trails

Academy SpeederNPC AnimateRiders checks use plus strafe before turbo, air and bank. Saber hand posture and the camera's turbo exception are independent. Blaster poses use the unsuffixed look clips with 400 ms blending, turbo 50 and air 800. Verify interruption by firing.

Academy MP PM_VehicleImpact uses the velocity entering the slide. MoveSpeeder captures it after hover, friction and input. CollideJK3MP uses signed average fighter speed for rebound direction and excludes world from terrain exemption. Check a reverse collision and replay across delayed contact. The RMG terrain producer and replicated speeder debounce remain open. No snapshot slots changed.

### XL380 Host controls and body queue

VehicleActor emits a dedicated hull death effect through the existing vehicle contact consumer. OpenJK corrects the zero SP direction in Raven DeathUpdate to negative Y. Arena pitch minus ninety points up. Preserve destruction sound and once-only ownership. Refresh vehicle actors and check the single 700 ms swoop ring and paired 1500/2000 ms ship rings in both variants. Other aircraft graphs remain open.

### XL401 Arena settings and scripted props

Raven FX_AddLight and OpenJK do not scale light color by particle alpha. VehicleFireFlash and VehicleFlash keep authored tints and light timing on mounted flashes and hull bursts. Check relative muzzle tracking against CLight::Update, including the 300 to 350 side muzzle and four white impacts. Four unavailable EFX and client autoLOD remain open. PM_VehicleWeaponAnimate skips passengers, walkers and fighters. FighterNPC AnimateRiders is empty. The neutral saber PM_irand_timesync draw truncates to the right as in RiderSeatJK3MP and RiderAttack. Verify passenger station ownership separately.

### XL404 Voice banks and mounted combat

Academy AnimalNPC and SpeederNPC AnimateRiders select armed idle, look and turbo blends before seat playback. RiderAttack follows the saber side and turbo decision. PM_VehicleWeaponAnimate skips passengers, fighters and walkers. Check live passenger station control and release with a saved rider.

Both Academy FighterNPC paths hold unoccupied steering through positive inclusive drop deadlines. AddDriver avoids manufacturing a zero-time drop. Academy MP bg_slidemove impact checks use pilot ownership on the server and hull ownership during prediction. Check terrain input and speeder timer replication separately.

Bowcaster flight retains the enhanced beam and restores the authored shot cylinder and glow in both titles and modes. BindWalkerShotSP selects the AT-ST side shot before pilot handoff in both campaigns. ExportBoltCone and PresentBoltCone preserve independent line stages, scroll and model axes. Native BSE clamps the implicit Outcast millisecond to two, Academy specifies ten. Check moving heads, muzzle handoff and lifetime live.

### XL406 Driver info and script assignments

Raven JO 85f5846 and JA d71d53e cg_weapons.cpp AT-ST side primary hits on actors and walls use atst/side_main_impact. BindWalkerShotSP selects that graph in both campaigns. ExportWalkerImpact retains seven stages including the 200-unit light, shake, sound at 1500 and mark at 1750. InitTime now rejects an out-of-range group before scheduling delay and lifetime. Keep Academy arena range exemptions. Other timed and attached effects still require review. Check near and far wall and actor hits with the refreshed bolt-effects output.

CG_VehicleWeaponImpact selects by firing weapon at a contact normal in both Academy clients. VehicleFireMedia reads impactFX independently of muzzleFX and VehicleShot retains the cue at both scales (456ece435). idProjectile uses the definition at tr.c.point with the contact normal and suppresses the generic flash. Q4 carries that identity instead of the Raven event tag. The missing ion impact belongs to an unequipped weapon. Check actor, wall and metal contacts with a mounted source in both modes. This finding covers impact selection only.

### XL409 Classic Setup and gameplay

Academy MP PM_VehicleViewAngles applies lookPitch to ground pilots, including swoops and Tauntauns. Use the actual seat and life for both simulation and prediction, adjust command deltas on clamp and leave passengers free. SP retains walker bounds. Check immediate reversal at the authored limits. Terrain handling, impact debounce replication and passenger viewpoint checks remain separate.

Academy MP pauses shift pending gunReady clocks and both weapon and turret bank recharge origins. The inclusive recharge edge is distinct from strict muzzle readiness. Command weapon time already stops. Check mid-volley pause, first recharge and passenger fire live. This does not resolve missing muzzle media or change snapshots.

### XL410 Classic menus and arena effects

Academy RB_SurfaceCylinder uses size2 and T=1 at the exhaust bolt and size and T=0 at the signed far end. Choose detail per midpoint and view and preserve random sampling before culling. Check both rider views and distant visibility. MP attached lifetime remains separate.

The flight and mounted impact reviews share a dependency. Raven 14cea156 SP_terrain forces RMG and reads terrainDef. OpenJK 9bfae495 removed that generator and its spawn path now frees the entity. JKX ImpactDamageJK3MP preserves the flag-1 exemption for a terrain receiver, while ordinary world brushes still damage the hull. The world owner needs a real terrain collision receiver to exercise that exception. Check fighter and speeder contacts with both flag values. PM_VehicleImpact uses a strict local 200 ms deadline. JKX Seat.cpp sends the deadline only for fighters. Test speeder replay immediately before, at and after expiry with a server correction before changing wire data.

### XL411 Server information and frame events

Raven bg_slidemove PM_VehicleImpact and OpenJK keep m_iHitDebounce in local Vehicle_t. Permit piloted speeder brush slowdown on the owning client and keep damage and impact feedback authoritative. Retain the overlapping 200 ms contact across a snapshot, discard future or previous-pilot contacts and shift retained deadlines on pause. No packet change. Check two clients before contact, at expiry and on pilot change. ET_TERRAIN still requires world collision from RMG.

CG_PredictPlayerState and CG_CalcViewValues take hull angles for hidden passengers without pilot control. Keep the existing free-flight rule. Check Lambda rider ejection and promotion. YT-1300 turret tags, missing weapon effect assets and shield turbulence remain independent.

### XL412 Classic passwords and world effects

Academy MP CG_VehicleEffects revs on stopped to positive speed. Listen hosts sample authoritative speed, remote riders sample snapshot edges. Clear stale state on loss of visibility. Check first visibility, reverse and repeated predicted commands independently of mounted muzzle effects.

### XL413 Classic favorites and actor feedback

Academy MP Board plays the ignition cue on each accepted rider. Retain the ambient loop across promotion, reconstruct from pilot identity after PVS entry and release on disconnect. CG_VehicleEffects tests the listener, relative velocity, distance and two-second deadline for flybys. Check pause, spectator, boarding, late join and instance transfer. Terrain and missing turret assets remain separate.

### XL415 Server browser and vehicle effects

Academy ships/burner uses a 50 ms life independent of repeatDelay. SP FxScheduler defers a relative birth, uses a strict repeat deadline and keeps queued pulses on release. MP cg_players emits unbolted world-space snapshots on the existing throttle, damage and boost gates. Retain the two radii, random endpoint samples, culling and pause shifts. The 23 Academy files with 45 Cylinder stages include one registration-only disruptor/rings. The shipped variable-end-width primitive has source coverage. General scheduler behavior stays separate. Check a rotating rider, throttle release, damage, client pause and late visibility.

Academy MP PM_SetWaterLevel probes one unit above the feet, halfway to viewheight and at viewheight. Reuse the result during the second PM_HoverTrace. Apply PM_Friction water drag, sub-unit sinking, PM_WaterMove input scaling, swim cap and gravity suppression independently from campaign buoyancy. Check shallow departures, immersion, prediction correction and knockback. Deep-water ledge jumps still require movement timer replay.

### XL416 Classic host and simulation

Academy MP PM_CheckWaterJump checks the lower obstruction and rejects any upper contents in the pinned release. OpenJK narrows the latter mask. ProcessGroundJK3MP and FinishHoverJK3MP handle launch, timed gravity, support and release. A separate hull event synchronizes the expiry on change and initial active visibility without extending snapshots. Check correction, pause, initial visibility, landing and stale reset with two clients. This does not resolve RMG or other vehicle families.

### XL417 Classic play and solo

Academy MP g_vehicles.c section damage requests falling1 once on first fighter section destruction. Check repeated hits and pilot attribution remotely. RMG terrain still lacks a producer in the arena converter. Compare g_misc.c SP_terrain with the OpenJK removal before qualifying terrain impacts.

### XL418 Move demonstrations and effects

The Academy arena shield and attached droid keep the replicated hit deadline and blend factors. Replace the first-stage reflection cube with p_shield on view-relative environment coordinates rotated 200 degrees per second before the position-dependent 0.3 amplitude, 0.6 cycle wave. The same texgen applies to both MP sightbubble chrome passes. Check regenerated materials at grazing angles on Vulkan and GL. Detached limbs and DEADFLOP remain independent.

### XL420 Multiplayer modes and event dispatch

Both SP g_combat DeathFX branches emit the CLASS_ATST pair at plus and minus 20 along local right, 180 above the actor. Empty misc_atst_die uses a single blast 15 below. Mount accounts for the converted foot origin and reuses the destruction guard. Check regenerated destruction graphs for empty, occupied and autonomous walkers including reload. Academy configurable vehicles and multiplayer retain their own paths.

Outcast G_PilotXWing uses the shipped models/map_objects/ships/x_wing.md3. Its player-owned WP_ATST_SIDE handoff, zero-gravity state and exit restoration remain actionable under player flight. Academy's YT-1300.veh names a missing models/players/YT-1300/model.glm. The vehicle converter must resolve that rig before checking turret tags. Raven d71d53e8 SP_terrain configures RMG inputs while OpenJK codemp/game/g_misc.c frees the entity. Validate the original generated terrain contact separately from supported static map collision.

### XL421 Classic bindings and script operands

Academy SP keeps 300 ms boarding and immediate pilot throws. Academy MP follows G_UpdateClientAnims and CG_SetLerpFrameAnimation for body blending while preserving boarding start ticks. OnSameTeam compares the firing hull with the actual target, including Siege NPCs. Reject cross-instance guidance and keep friendly-fire shove eligibility separate. Check differing pilot and hull teams, late joins, dismounts and passenger poses. RMG collision, YT-1300 attachments and the missing bomb launch and muzzle media remain separate.

### XL425 Controls and actor effects

Academy CG_Missile draws the AT-ST rocket model alongside flight FX. Both projectile scales reference the existing arsenal model. Check orientation and trail together. The asset owner still needs ships/bomb_launch and ships/bomb effects, absent in the surveyed archives. The missing YT-1300 rig prevents a passenger and turret check. Test hidden seats and delayed promotion on a complete rig. Terrain impact exemption still needs a generated terrain contact.

### XL426 Arena options and Academy views

Academy MP CG_Missile emits shotFX at the visible projectile alongside the model. VehicleShotFlightJK3MP checks the local instance and PVS and deduplicates replay by frame. Eight available effects serve eleven weapon definitions. Preserve the 50 ms default and width alias during native conversion. No MP wire or save layout changes. The pinned Academy SP release has no equivalent iShotFX call. Later OpenJK SP scales trails over 75 ms. Check fresh vehicle exports, mine, walker missile and volley playback during replay. Missing bomb and ion media remain asset dependencies.

### XL427 Player Setup and shared effects

Academy PM_Friction shares dry drag, knockback exclusion and additive water drag across modes. Campaign hover samples retain 1, 14 and 28 units on a 32-unit chassis, the 100 ms spawn window and airborne coefficient 0.1. Compare NPC_Begin and NPC_ParseParms. Check deep water and ledge recovery against PM_WaterMove before closing SP. CG_OffsetThirdPersonView carries the final lateral offset once into the next damped frame. Check repeated same-tick aim and the next frame under joystick strafe.

Academy MP CG_VehicleEffects locks the seven available exhaust graphs to the fighter. Native conversion respects even distribution, count and the 50 ms default life. Check turning TIE and X-wing turbo, entering visibility and throttle release after regenerating fighter assets. Passenger turret qualification still needs the missing YT-1300 rig.

### XL428 Classic Setup and arena callbacks

Academy campaign PM_WaterMove and PM_CheckWaterJump now sample a forward ledge, apply depth-dependent launch and swim acceleration, and recover on descent or support. Both variants share the half-speed limit, landing test and native step. Campaign expiry uses the saved spawn arguments. MP retains its own probes and correction. Check a deep-water turn, shallow rejection, recoil expiry, a mid-jump restore and a corrected MP command.

Academy AttachRiders, RiderAttack and the per-mode blend and weapon decisions cover visible pilots. SP excludes the guarded passenger boarding code. MP PM_VehicleWeaponAnimate skips passengers, walkers and fighters. Do not invent BOTH_VT_IDLE_S on a rig without it. Check hidden seats, lean and timed promotion.

The JK3MP vehicle converter needs the absent models/players/YT-1300/model.glm for the two authored passenger turret tags. Validate passenger seat changes and CG_CheckPassengerTurretView on a complete rig separately from the available chase and emplaced views.

### XL429 Academy Profile and flight

Vehicle review only. The mounted media owner needs the missing YT-1300 rig and ships/bomb_launch, ships/bomb and ships/yt_turbomuzzleflash effects to check simultaneous muzzle slots and rejected barrels. The Academy arena terrain exemption needs generated terrain collision to distinguish fighter and speeder impacts from static geometry.

### XL431 Academy Mods and arena feedback

Academy MP PM_SlideMove supplies its first slide endpoint to PM_VehicleImpact. Both wing probes and direct damage now use the same raised collision contact. Check pilot transfer before a delayed fall and generated terrain versus brush impacts. RMG terrain production and delayed hull attribution remain open.

Release build and staged game DLL SHA-256 C60029B3533E1A746B21B59F585F45E6FDD0E37EF28A69CE55A34AE8F77E69C5. Native combat policy, RBSP, Raven text, BSE, 163 interaction checks and 169 scene checks passed. Source evidence only for gameplay until grouped Vulkan qualification.

### XL432 Classic notices and impact feedback

Academy MP player_die and slide impacts retain the hull on delayed falls across seat changes, credit the immediate ram pilot and resolve recent pushers on eligible world or self deaths. Crew explosion attribution includes the deadline and pauses with the match. ET_TERRAIN remains unsupported.

Release compiled and the staged DLL matched the linked module. Native UI, combat policy and effect fixtures passed. Checked both Classic controls exports, 228 bindings, eight language tables and Academy melee declarations and graphs in the staged runtime. The broader sound check still needs the separate deployable bank. Pending grouped Vulkan checks cover acknowledgement, droid deaths, melee contact, falling poses and driver changes during delayed deaths.

### XL434 Connection and campaign effects

Academy MP keeps a homing target through rejected volleys and unrelated shots. Linked launchers share it through the last launch before consuming it. Gauge selection follows the lock bank without extending the wire payload. Other vehicle effects still require independent checks.

Release build and staged DLL digests agree. Passed 178 retained scene checks and 163 interaction checks, native RBSP, gait, seat aiming, combat policy, saber sweep, Raven text and BSE math. Pending live checks cover connection failover and cancellation, control release at low ceilings, Base tube timing and linked missiles under packet delay.

### XL435 Downloads and actor presentation

Academy mounted effects are blocked on absent source media. All four Academy archives supply the YT-1300 vehicle definition and its radar image but lack its GLM and the referenced ships/bomb_launch, ships/bomb and ships/yt_turbomuzzleflash effects. Owner is vehicle media conversion. Check simultaneous muzzle slots and rejected launches in both modes with genuine media.

Academy MP PM_VehicleImpact needs the ET_TERRAIN spawnflag 1 producer from RMG. Ordinary static brushes cannot distinguish that case. Owner is native terrain collision import. Check identical hull impacts against flagged terrain and static brushes for speeder and fighter before closure.

Release and staged DLL match (AC7D8BF4). Passed 182 retained scene checks, 163 interaction checks, packaged UI validation, all 15 language tables, Raven text, RBSP, combat policy, BSE math and saber sweep. Pending grouped Vulkan checks for Classic package transfers, scripted gaze release during dialogue and reload, turret expiry after PVS re-entry and all three Post runner activations.

### XL441 Feeder scrolling and Outcast flight

Outcast SP fly_xwing selects FLY_VEHICLE through the player, separate from NPC FLY_NORMAL. PilotXWingJK2SP owns entry, side-gun reserve, a generation-checked visual ship and exit. MovePlayer selects FlyMove before normal locomotion with command throttle, steering, friction and gravity below cruise. Native SlideMove retains hull collision. Camera, bank and main versus rocket requests follow the same pilot. The command cannot select Academy or MP. Check toggle, obstruction, water, weapon charge, camera, death and mid-flight reload. No fighter HUD or general vehicle parity claim.

Release DLL B2E95702DBB1 matches the staged module. Passed 177 scrollbar and 215 retained model checks, Classic arena frame checks, combat policy, saber sweep, BSE math, BSP and Raven text fixtures. Live Vulkan, network and reload checks remain pending.

## XC7 conditional worlds and operators

Academy SP g_vehicles.c EjectAll and DeathUpdate clear boarding and release the current pilot before the displaced pilot and radius damage. Preserve the throw binding through saves and use the displaced actor's own hull at release. The QAGAME forced kill is absent from the SP translation unit. Normal throw timing remains under Animate until death actually runs.

The SP attachment finding assumed a live droid. In d71d53e8 and OpenJK the SP slot is cleared and serialized but no SP producer sets it. Only codemp/game/NPC_spawn.c creates the attached droid. SpawnDroidJK3MP retains that responsibility. The release Academy MP NPC.c also disables autonomous AT-ST dispatch. OpenJK enables pursuit without a gun grant. Keep idle, patrol, hunt and facing without inventing shots. Both Outcast paths retain their existing walker decisions.

Outcast SP fly_xwing uses the staged x_wing.lwo and jk2_data_wp_atst_side without first running a flyby. This is a standalone cheat command, independent of the Academy fighter seat.

See [batch checks](jkx-sourcemap-qualification.md#xc7-conditional-worlds-and-operators).

### XC11 restored swoop transfer

The Academy SP course exercised the displaced pilot path from 6aca8ba1b with `jkx_vehicle_course.py --transfer left --restore`. The staged Vulkan game DLL matched the linked module (`47c78fd7f82c4d97bf617bf7b2e2bfa17297cec7c15882d02a6637f85d3b80ef`). The fixture follows each actor's model declaration because the saboteur sniper shares a rig with the saboteur. All five pilot profiles resolved both throw and death clips and the same 54 joints as the articulated figure.

Boarding began at 5,504 ms with a 6,904 ms deadline. After loading the mid-transfer save, the displaced pilot took one terminal hit at 6,912 ms and held frame 40 of BOTH_DEATHBACKWARD1 without starting a ragdoll. The rider traveled 2,191.8 units before impact at 10,512 ms. This checks left transfer and recovery on the same build. It does not qualify right transfer or remote replication.

### CL5 mounted damage

[Damage](../../src/game/jkx/vehicle/Damage.inl "jkxMount::Damage") rejects clients. The MP DEMP shock precedes shield checks. Save the previous saber flag, call native animated vehicle damage once and restore the flag before recording the attacker. Shield-only loss still qualifies. Only live damaged legacy walkers update joint totals and hide each surface when damage crosses 40. Check separate arm hits at 40 and 41, save restoration and MP attribution at CL11. See d4d789f88b, 84d42cc386 and 62ce3bd078.

### CL9 vehicle placement

Academy owns configured flight, hover, gait, weapon banks and spawners. Mount retains legacy walker damage, boarding and camera entry points. Academy arena vehicles alone select the replicated Hull path. Recheck the separate SP and arena entry gates before changing command ownership. See 5eac0facdd, 446aba2cb0 and 33f21852c2.

### CL9 vehicle policy boundaries

Both Academy modes consume seat offset, strafe range, gait and stride. Only arena callers reach the walker pose, crew input and damping decisions. Campaign yaw and muzzle policy stay in SP and the Academy campaign owns the boarding blend. Seat height, driver admission and legacy reboarding remain at the shared boundary.

### CL11 mounted input after restore

In the Academy component test, the right gun survived 40 damage and broke at 41. The saved seat carried sequence bit 1. After restore the next shots were 2 and 2 instead of 4 and 1. The left gun also broke at 41. The component masks were correct.

[RunPrePhysics](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::RunPrePhysics") compares the seat sequence with the driver's command before the SDK advances its history (6e141c6296, e36c462af9). The SDK persists both seat commands and the prior flags. The input generator and idPlayer::Restore reset the player's sequence. The mismatch dispatched impulse zero as a fresh weapon selection.

[Restore](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::Restore") clears only UCF_IMPULSE_SEQUENCE in those three fields for player-occupied campaign seats. Both SP titles share the correction. AI seats and multiplayer retain their existing handling. Save fields and network payloads are unchanged. Recheck both legacy rigs with jkx_vehicle_course.py --components, with and without --restore. Require muzzle order 3, 4, 1 and one new broken surface per arm.

### CL11 restore results

Both title runs passed with and without a save. The [staged checks](jkx-sourcemap-qualification.md#cl11-mounted-correction-and-repeat-checks) preserved the two arm thresholds and the expected 3, 4, 1 muzzle order. Academy --transfer left --restore also passed on both stages with a single displacement at 6912 ms and one impact at 10528 ms. Other passenger layouts remain outside this check.

### Playtest riders

The mount resolves its root and updates the driver offset from the seat
during boarding, turns and restore (`eee6137404`). The seat check covered
two animal, five speeder and three walker profiles. Hoth 2 Quicksave3 was
the live rider case. Arena ground and muzzle paths share vehicle-origin
handling but require independent multiplayer qualification.

Academy SP keeps saber zero on the animated primary hand. A side switch
takes the animation channels before the damaging swing (`2a2488cce1`).
Selecting the saber clears a stale lowering request and restores ready
state without an on-foot draw (`a4f3c188f8`). The snowAfter1 run checked
ordinary travel, switching back from the E-11 and a 40-unit blade on
reselection after turbo. Sustained alternate turbo still holsters the
weapon after 500 ms. Reselection is intentional.
