# Outcast and JKX non-Jedi NPC function and variable crosswalk

## XC11 scripted crouch

Both SP versions of `NPC_ApplyScriptFlags` request crouching during movement. `PM_Footsteps` selects crouch travel and holds a finite idle pose. JKX keeps Q4 hull checks, channel blending and animation execution. The scripted-leg guard from b88e983b5f also skipped reselecting a walking navigation actor when only its stance changed. The Kejim probe stayed upright for the entire crouch request in both campaigns. Outcast Luke additionally lacked a crouch alias even though his clip bank contained the original walks and held idle.

Reselect idle or moving legs during a campaign NAVGOAL only when navigation owns them. Keep explicit actions and disabled channels intact. Outcast Jedi retain available aliases and can use their lumbar rig's library otherwise. Academy retains its existing clip selection including the arena idle. In-place campaign crouch walks now consume steering on both titles. Direct control holds the finite pose but cycles an authored idle alias. Academy arena gait keeps the same lookup under the shared name. Outcast arena has no such NPC consumer. This does not change player Force launch, creature pain arbitration, snapshots or save records.

At 9001f0be2, `jkx_npc_stride.py --contacts` on Vulkan at 1280x720 showed all four probes selecting BOTH_CROUCH1WALK for ticks 48 through 131, then recovering their original gait and stopping. Minimum sampled boot clearance during crouch remained negative for Outcast Luke (-1.80 units), Academy Luke with saber off (-3.82) and on (-2.52), and Academy staff Reborn (-3.22). Outcast Luke's two centered 64 ms samples over the lane traveled 1.17 and 12.04 units. Pose selection alone does not establish foot planting.

The crouch follow-up derives a boot support envelope from the skinned IK reference pose, then projects the ankle-relative points along gravity. Rebuild the cache on restore. Both campaigns lift a supported crouching NPC's ankle only when the boot would penetrate. Player smoothing, arena rules and the pelvis target remain unchanged.

On the same lane and Vulkan settings, ticks 56 through 131 now supply 605 valid support and skin samples out of 608 possible. Three misses remain unscored. Minimum clearances in the same actor order were 0.058, 0.036, 0.034 and 0.043 units. The stance still lasted exactly 84 ticks. Outcast Luke's centered 64 ms travel medians over the full lane were 1.17 and 1.21 units. Full-lane low windows still include penetration down to -3.53 on Luke outside the tested crouch interval. Keep ordinary gait, transitions, reverse travel and remote playback separate from this result.

### XC11 replica contact diagnostics

The JK3MP replica path from 7b9bf8ea7 applies network animations, advances the animator and publishes the pose. A diagnostic now traces both boots after presentation only for live visible Academy NPC replicas with prediction logging and the fixture contact flag. It reads the published joints and model intersections. No changes to command servicing, movement, collision response, snapshot payload, ownership or the ragdoll return. Keep server animation phase, replica ankle height and published skin clearance distinct.

At 8214ddf4d, `jkx_npc_replication.py --scenario jedi-lock` released Luke and Alora only after both clients submitted both poses. The server accepted both orders. Both peers received contacts at 33296 and 36752 ms, presented at 33472 and 36912. No server lock started during the 60-second wait. The saber owner still needs a post-join lock with pressure, held frames and release on each client. Clashes cannot establish lock playback.

**Failed clearance check.** `jkx_replica_feet.py` read the same two logs. On both clients Alora's right boot measured -3.05619 units at tick 48832 during BOTH_CROUCH1WALKBACK. Her left measured -0.69936 at 48784. Luke's left measured -0.212366 at 43792. The JK3MP animation owner should compare the published ankle rays, floor normals, pose easing and actual boot contact during the transition. Repeat the two-peer check and require supported skin hits without negative gaps. This does not invalidate the earlier campaign results.

### XC11 arena gait after late entry

Run `tools/tests/jkx_npc_replication.py --scenario jedi --q4 <Q4>` with two muted Vulkan clients. The [first-use definition fix](jkx-network-source-inventory.md#xc11-first-use-entity-definitions) let both observers enter the Academy Pit overlay. The second joined at 19200 ms. The fixture checks the same spawn, clip, start, offset, rate and advancing phase with floor support on both sides. A malformed snapshot now stops the wait immediately.

The logs from the staged 928b7a3cc module show Luke (45096) running BOTH_RUN2 from 19408. At 19456 the server phase was 48 ms and both replicas reached 64 at 19472. Ankle heights above support were 8.631 and 14.628 on all three. Filtering the same traces to Alora (49193) shows BOTH_RUN_DUAL from 22224 with phases 16 and 32 at 22240 and 22256, and heights 4.069 and 14.503. Both samples have unit rate and zero offset. These observations cover clip choice and remote playback. Weight transitions, nonzero offsets and mesh clearance still need separate checks. Both peers saw the clash at 46576. All 36 lock transitions preceded the first client.

### XC11 gait transitions after restore

Run `python tools/tests/jkx_npc_stride.py <Q4> --contacts --restore` on Kejim Post. The fixture loads a named mission script. The former inline console fragments entered the program file list as `console` and failed reloading before IK initialization. The new fixture saves the live actor, removes it and requires a savegame map initialization before starting its navigation. No old saves or network versions are required.

The first crouch-only fix released support at the stance change. Apply the same boot projection to enabled, supported legs during campaign ground gaits. The last blended frame of Outcast Luke's stop needed a 0.241-unit lift followed by no lift on the next tick. Clearing the override immediately left the preceding visual pose 0.223 units below ground. Supply the authored ankle target on release so presentation can interpolate between both ticks. Keep the pelvis target, player smoothing, arena paths and airborne pose ownership unchanged. The probe now traces from the published mesh joints rather than evaluating a different animation time.

Vulkan at 1280x720 on the isolated Kejim lane, game DLL SHA-256 `47c78fd7f82c4d97bf617bf7b2e2bfa17297cec7c15882d02a6637f85d3b80ef`. All four reloads passed. Each actor crouched for 84 ticks and resumed the requested walk before returning to idle. All 2,376 boot rays over 297 ticks per actor hit supported geometry and skin, with minimum clearance 0.008 units. Median forward travel per foot over centered 64 ms windows ranged from -1.59 to 1.91 units. Clearance does not prove stationary foot planting or reverse movement.

All 18 standard gait cases passed the 100 ms entry and stop blend checks, clip periods and speeds. The lane covered both Luke and Tavion rigs, Academy dual and staff Reborn, and Luke with playback scaling off in each campaign. All 9,180 rays hit supported skin with nonnegative clearance. Outcast's `ClientAlterSpeed` in `codeJK2/game/g_active.cpp` starts braking at 128 units. The earlier speed check averaged that zone into cruising speed despite b53d15ff63 implementing approach slowdown. Both Outcast runners measured 200 units/s before the boundary and 130.8 inside the sampled approach. Academy runners measured 200 units/s. Walks measured 55 units/s.

## XC1 closure checks

Track gait phase and ankle contact independently from sound. A remote start timestamp cannot prove a planted foot. Keep the operator eligibility test independent from the ordinary infantry duel gate. See the [decision register](jkx-sourcemap-qualification.md#xc1-decision-register).

## XC0 dependency review

Academy arena infantry uses duel admission. Emplaced control rejects an NPC operator. The missing Mark and Galak Mech chassis remain independent media dependencies. See [XC0 review](jkx-sourcemap-qualification.md#xc0-review).

## Scripted escort release

See [SP callback ownership](jkx-mission-source-inventory.md#sp-callback-ownership)
for the leader, enemy and animation decisions. The Academy weapon matching
input is the custom character branch in Q3Academy.cpp that writes
`npc_type player`. The companion helper still owns the match decision.

## L7 flying pursuit

Both [Sentry](../../src/game/jkx/ai/Sentry.cpp "jkxSentry::Hunt") and
[Interrogator](../../src/game/jkx/ai/Interrogator.cpp) skip FlyingRoute
when the enemy is visible. Against an unseen enemy, Academy SP requests
MoveToEntity and returns. Both classes reject Outcast MP at spawn.
The [route helper](../../src/game/jkx/ai/FlyingDroid.inl "FlyingRoute")
therefore serves JK2SP and JK3MP (e30eaa4ca). Correct target 8 in
`npc.sentry-pursuit.sp.n12a` and `npc.sentry-pursuit.mp.x8deploy`.
The helper stays with the shared droid code. This irregular pair has
no dedicated directory. No pursuit behavior or gameplay score changed.

## L5 Howler ownership

Both campaigns enter [State_Howler](../../src/game/jkx/sp/ai/Howler.cpp "jkxHowler::State_Howler").
Keep registration, contact, gait, patrol and pain with that owner. The
title guard selects JK2SP's delayed bite or JK3SP's pursuit, leap and
sonic attacks. Scripted actors and multiplayer take the default path.
The [Academy methods](../../src/game/jkx/jk3sp/ai/Howler.inl) keep the
animated tongue probe and sonic timing separate from Outcast's single hit.

The policy header remains mixed. HowlerBite and HowlerRecovery serve JK2SP
and JK3MP. HowlerNoticesPlayer and HowlerInterrupt serve both campaigns
and JK3MP through the arena creature controller. JK2MP has no such caller.
See `c4116d703` and `4e773cc90`. The two campaign methods share native
movement and damage execution without acquiring the arena state machine.

## Q6 arsenal and equipment audio

Outcast droids, the shuttle guard and Academy arena droids keep
their existing shader keys and actor dispatch. Voice choices,
loop flags and the optional security camera cues retain their
original conditions. Shared samples such as Probe talk lines in the
Interrogator bank have a single physical owner. See [audio ownership](jkx-presentation-source-inventory.md#q6-arsenal-and-equipment-audio).

## Q6 Academy audio

Academy droid and Howler profiles keep their original shader keys.
Droid model and skin selection, including the arena profile dispatch
from `e30eaa4ca`, stay independent of the physical sound path.
The R5 loop continues to use the R2 source. The Howler's pain bank
still steps by 25, and its other banks retain ordered choices and
attenuation. See [retail sample checks](jkx-presentation-source-inventory.md#q6-academy-audio).

## Direct sentry destruction

Outcast MP g_items.c turret_die on lethal damage maps to jkxPortableSentry::Killed and RemoveMP. The two-client destroy fixture verified immediate removal without entering the two-second magazine or expiry shutdown. ClientStale delegates to native Q4 and records model and collision release under d_predictionLog.

## Personal sentry shutdown

JK2MP g_items.c decrements the 40-round counter before firing and schedules destruction after two seconds when depleted or past one minute. The live magazine test fired 39 times. The blocked sightline expiry test retained all 40 rounds. Both permitted a new deployment. Lethal incoming fire remains unqualified.

## Personal sentry ownership

ItemUse_Sentry and SP_PAS map to jkxPortableSentry::PlaceMP and Spawn. The MP branch uses native rigid body gravity, separate owner and team eligibility, a 40-count magazine and a 60-second lifetime. ThinkMP handles target selection and firing on the server. Disconnection removes the entity without an explosion. Shared aim joints and projectile creation remain in the actor. The original Place and Track paths still govern SP. Destruction, ammo exhaustion, full lifetime, team changes, trapped players, loss-of-sight timing, animation phase on late join and explosion presentation have not been qualified. Exact retail tracking and shutdown effects remain incomplete.

Source review on 2026-12-08 using JKX `b5f8c2ef6` as the pre-rename baseline and the local Outcast single-player OpenJK reference `260c59c2`. Start with the dispatch row to determine which behavior an actor can run. For example, Jan uses the shared follower code, an armed Imperial officer can use infantry tactics, and removing his weapon can transfer control to surrender, flight or weapon recovery. The model alone identifies none of those decisions.

## Function crosswalk

Each row pairs the owner of a retail decision with its nearest JKX implementation. A split row identifies multiple owners. A partial row covers only the named operations. The linked observations below qualify individual scenarios.

| ID | Responsibility | Outcast SP | JKX | Relationship |
|---|---|---|---|---|
| N01 | Actor dispatch | [`NPC_RunBehavior`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1622), [`NPC_ExecuteBState`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1775) | [`ThinkNPC`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ThinkNPC"), [`UsesDefaultBehavior`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::UsesDefaultBehavior"), [`State_Trooper`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::State_Trooper") | Split. Retail selects by script, weapon, class and team each tick. Generated spawnclasses select the JKX family. State_Trooper still yields to default behavior for a leader, scripted ownership or a different team. |
| N02 | Default orders | [`NPC_BehaviorSet_Default`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1220), [`NPC_BSDefault`](../../references/OpenJK/codeJK2/game/AI_Default.cpp#L729) | [`SetBehaviorOrder`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::SetBehaviorOrder"), [`State_DefaultCombat`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::State_DefaultCombat"), [`State_WaitOrder`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::State_WaitOrder") | Shared Jan and humanoid behavior. An authored order and the active SDK animation or movement state have separate lifetimes. |
| N03 | Follow and select an opponent | [`NPC_BSFollowLeader`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L543) | [`FollowingLeader`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::FollowingLeader"), [`ShouldCloseOnLeader`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ShouldCloseOnLeader"), [`BackAwayFromLeader`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::BackAwayFromLeader"), [`LeaderOpponent`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::LeaderOpponent"), [`UpdateFollowerAim`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::UpdateFollowerAim") | Split. Follow distance, visibility, backing away and aiming have distinct consumers. Jan can keep her leader while fighting. |
| N04 | Advance, fire or hold for a script | [`NPC_BSAdvanceFight`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L48), [`NPC_BSCinematic`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L232), [`NPC_ApplyScriptFlags`](../../references/OpenJK/codeJK2/game/NPC.cpp#L872) | [`AdvanceFightOrder`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::AdvanceFightOrder"), [`CinematicOwnsBehavior`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::CinematicOwnsBehavior"), [`UpdateAdvanceFight`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::UpdateAdvanceFight"), [`UpdateCinematicFire`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::UpdateCinematicFire"), [`UpdateNavGoalCombat`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::UpdateNavGoalCombat") | Separate native movement, facing and firing requests. Check script ownership before treating a stationary actor as an AI failure. |
| N05 | Jump, noclip and removal | [`NPC_BSJump`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L754), [`NPC_BSNoClip`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1175), [`NPC_BSRemove`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L942) | [`UpdateJumpOrder`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::UpdateJumpOrder"), [`CustomMove`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::CustomMove"), [`Event_CheckRemoval`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_CheckRemoval") | Script orders use native support and visibility. Removal has its own visibility gate. |
| N06 | Search and wander | [`NPC_BSSearchStart`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1155), [`NPC_BSSearch`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L962), [`NPC_BSWander`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1208) | [`SearchStart`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::SearchStart"), [`UpdateWaypointOrder`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::UpdateWaypointOrder"), [`RandomWaypointEdge`](../../src/game/jkx/ai/Waypoints.cpp "RandomWaypointEdge") | Shared waypoint orders. Waypoint choice and native route execution belong to different layers. |
| N07 | Navigation goal completion | [`NPC_ReachedGoal`](../../references/OpenJK/codeJK2/game/NPC_goal.cpp#L140), [`NAV_HitNavGoal`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L156), [`NPC_MoveToGoal`](../../references/OpenJK/codeJK2/game/NPC_move.cpp#L402) | [`ReachedGoal`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ReachedGoal"), [`NavGoalOverlapsAt`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::NavGoalOverlapsAt"), [`DirectNavGoalDestination`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::DirectNavGoalDestination") | Q4 hulls and AAS supply geometry and routing. A goal entity, completion radius and chosen native destination are distinct. |
| N08 | Flee, surrender, recover a weapon | [`NPC_StartFlee`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1571), [`NPC_CheckSurrender`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1357), [`NPC_SearchForWeapons`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2813), [`NPC_CheckGetNewWeapon`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2885) | [`UpdateFleeOrder`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::UpdateFleeOrder"), [`Surrender`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Surrender"), [`CanRecoverWeapon`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::CanRecoverWeapon"), [`UpdateWeaponGoal`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::UpdateWeaponGoal"), [`CheckSurrender`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::CheckSurrender") | Split between shared actor, infantry eligibility and movement. A surrendered officer can retain a live opponent. |
| N09 | Sight, alerts and hearing | [`G_CheckAlertEvents`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L498), [`G_GetLightLevel`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L413), [`AddSoundEvent`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L599), [`AddSightEvent`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L646) | [`AddAlertEvent`](../../src/game/jkx/ai/AlertEvents.cpp "AddAlertEvent"), [`CheckAlertEvents`](../../src/game/jkx/ai/AlertEvents.cpp "CheckAlertEvents"), [`DirectedLightLevel`](../../src/game/jkx/ai/SightGrid.cpp "DirectedLightLevel"), [`AlertOpponent`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::AlertOpponent") | Separate event storage, perception and opponent selection. A heard alert can start investigation without acquiring its owner as an enemy. |
| N10 | Enemy acquisition and partial detection | [`NPC_CheckEnemyStealth`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L501), [`NPC_CheckPlayerTeamStealth`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L727) | [`CheckEnemyStealth`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::CheckEnemyStealth"), [`CheckPlayerTeamStealth`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::CheckPlayerTeamStealth"), [`RateTrooperSight`](../../src/game/jkx/ai/StormtrooperTactics.h "RateTrooperSight") | Shared perception plus infantry rating. The rating can request investigation before acquisition. |
| N11 | Patrol, sleep and investigation | [`NPC_BSST_Sleep`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L472), [`NPC_BSST_Patrol`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1071), [`NPC_ST_InvestigateEvent`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L760), [`NPC_BSST_Investigate`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L972) | [`UsesDefaultSleep`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::UsesDefaultSleep"), [`CheckForEnemy`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::CheckForEnemy"), [`InvestigateEvent`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::InvestigateEvent"), [`Investigate`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::Investigate"), [`UpdatePatrolLook`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::UpdatePatrolLook") | Infantry owns state progression. Pose selection for the patrolling officer is an additional presentation responsibility. |
| N12 | Infantry attack and blocked shot | [`NPC_BSST_Attack`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L2399), [`ST_ResolveBlockedShot`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1351), [`ST_CheckFireState`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1402) | [`UpdateInfantryCombat`](../../src/game/jkx/ai/Squad.cpp "jkxNPC::UpdateInfantryCombat"), [`InfantryShotAvailable`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::InfantryShotAvailable"), [`RequestCoverFire`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::RequestCoverFire"), [`ResolveBlockedShot`](../../src/game/jkx/ai/StormtrooperTactics.h "ResolveBlockedShot") | Split. Clearance at the equipped muzzle, cover-fire eligibility and the squad maneuver each have their own decision. |
| N13 | Aim and fire | [`NPC_AimAdjust`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2923), [`WeaponThink`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L976), [`FireWeapon`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L470) | [`OnEnemyChange`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::OnEnemyChange"), [`UpdateFollowerAim`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::UpdateFollowerAim"), [`AttackRanged`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::AttackRanged") | Current aim changes during follow/combat. The projectile applies weapon-specific spread. See the [weapon crosswalk](jkx-weapon-source-inventory.md). |
| N14 | Pain and voice | [`NPC_CheckAttacker`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L69), [`NPC_GetPainChance`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L176), [`NPC_Pain`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L360), [`G_AddVoiceEvent`](../../references/OpenJK/codeJK2/game/NPC_sounds.cpp#L48) | [`ClassifyPainSource`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ClassifyPainSource"), [`ActivatePainBehavior`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ActivatePainBehavior"), [`PlayCombatVoice`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::PlayCombatVoice"), [`NPCPainChance`](../../src/game/jkx/ai/NPCPain.h "NPCPainChance"), [`Pain`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::Pain") | Pain chance, attacker selection, authored callback and sound playback are separate responsibilities. |
| N15 | Group membership and commander | [`AI_GetGroup`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L424), [`AI_RefreshGroup`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L709), [`AI_SetNewGroupCommander`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L531), [`ST_Commander`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1715) | [`Eligible`](../../src/game/jkx/ai/Squad.cpp "Eligible"), [`CombatSquad`](../../src/game/jkx/ai/Squad.cpp "CombatSquad"), [`Refresh`](../../src/game/jkx/ai/Squad.cpp "Refresh"), [`Commander`](../../src/game/jkx/ai/Squad.cpp "jkxNPC::Commander") | Group refresh resolves live spawn IDs. Commander owns the decision deadline and active-member cursor. Squad.cpp also implements jkxNPC member functions. |
| N16 | Combat points and transfer | [`NPC_FindCombatPoint`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2490), [`NPC_ReserveCombatPoint`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2748), [`ST_GetCPFlags`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1619), [`ST_TransferMoveGoal`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1584) | [`FindCombatPoint`](../../src/game/jkx/ai/Squad.cpp "jkxNPC::FindCombatPoint"), [`RouteToFreePoint`](../../src/game/jkx/ai/Squad.cpp "jkxNPC::RouteToFreePoint"), [`AssignManeuver`](../../src/game/jkx/ai/Squad.cpp "jkxNPC::AssignManeuver"), [`TransferMoveGoal`](../../src/game/jkx/ai/Squad.cpp "jkxNPC::TransferMoveGoal") | Point choice, route availability and transfer of the maneuver are different operations. SDK combat-point reservation participates in execution. |
| N17 | Droid dispatch and ground gait | [`NPC_BehaviorSet_Droid`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1494), [`NPC_BSDroid_Default`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L548), [`Droid_Patrol`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L120), [`Droid_Run`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L190) | [`UsesDroidBehavior`](../../src/game/jkx/ai/GroundDroid.cpp "jkxGroundDroid::UsesDroidBehavior"), [`ThinkNPC`](../../src/game/jkx/ai/GroundDroid.cpp "jkxGroundDroid::ThinkNPC"), [`ApplyScriptMoveSpeed`](../../src/game/jkx/ai/GroundDroid.cpp "jkxGroundDroid::ApplyScriptMoveSpeed") | Common ancestor for Gonk and mouse. Retail also uses this family for other neutral droids. This pairing establishes only the two converted actors. |
| N18 | Gonk activation and battery | [`NPC_Use`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L976), [`NPC_Droid_Pain`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L287) | [`Event_Use`](../../src/game/jkx/sp/ai/Gonk.cpp "jkxGonk::Event_Use"), [`TransferCharge`](../../src/game/jkx/sp/ai/Gonk.cpp "jkxGonk::TransferCharge"), [`OnDeath`](../../src/game/jkx/sp/ai/Gonk.cpp), [`Damage`](../../src/game/jkx/ai/GroundDroid.cpp "jkxGroundDroid::Damage") | Battery transfer has distinct donor and recipient balances. Ordinary behavior, use, damage and destruction have different owners. |
| N19 | Mouse contact, pain and spawn | [`SP_NPC_Droid_Mouse`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2696), [`NPC_Touch`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L522), [`NPC_Droid_Pain`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L287) | [`Event_Activate`](../../src/game/jkx/sp/ai/MouseSpawner.cpp "jkxMouseSpawner::Event_Activate"), [`Event_Touch`](../../src/game/jkx/ai/MouseDroid.cpp "jkxMouseDroid::Event_Touch"), [`Pain`](../../src/game/jkx/ai/MouseDroid.cpp "jkxMouseDroid::Pain"), [`OnDeath`](../../src/game/jkx/ai/MouseDroid.cpp "jkxMouseDroid::OnDeath") | Native spawner holds the live mouse reference. The spawned actor handles stepping, damage and its reaction. |
| N20 | Probe movement and attack | [`ImperialProbe_MaintainHeight`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L69), [`ImperialProbe_Strafe`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L202), [`ImperialProbe_Hunt`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L240), [`ImperialProbe_FireBlaster`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L288) | [`Hunt`](../../src/game/jkx/ai/ImperialProbe.cpp "jkxImperialProbe::Hunt"), [`Drift`](../../src/game/jkx/ai/ImperialProbe.cpp "jkxImperialProbe::Drift"), [`ProbeFire`](../../src/game/jkx/ai/ImperialProbe.cpp "jkx::ProbeFire"), [`ThinkNPC`](../../src/game/jkx/ai/ImperialProbe.cpp "jkxImperialProbe::ThinkNPC"), [`ProbeCombatHeight`](../../src/game/jkx/ai/ProbeFlight.h "ProbeCombatHeight"), [`ProbeCanStrafe`](../../src/game/jkx/ai/ProbeFlight.h "ProbeCanStrafe") | Split. Combat-height correction and lateral clearance are distinct from navigation to an unseen enemy. |
| N21 | Probe disruption and falling | [`NPC_Probe_Pain`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L446) | [`Damage`](../../src/game/jkx/ai/ImperialProbe.cpp "jkxImperialProbe::Damage"), [`Pain`](../../src/game/jkx/ai/ImperialProbe.cpp "jkxImperialProbe::Pain"), [`OnDeath`](../../src/game/jkx/ai/ImperialProbe.cpp), [`ProbeDrops`](../../src/game/jkx/ai/ProbeFlight.h "ProbeDrops") | The weapon mode, health and ground trace decide the drop. Taking damage and running the death effect are different operations. |
| N22 | Interrogator hunt and melee | [`Interrogator_Hunt`](../../references/OpenJK/codeJK2/game/AI_Interrogator.cpp#L307), [`Interrogator_Melee`](../../references/OpenJK/codeJK2/game/AI_Interrogator.cpp#L362), [`Interrogator_die`](../../references/OpenJK/codeJK2/game/AI_Interrogator.cpp#L57) | [`Hunt`](../../src/game/jkx/ai/Interrogator.cpp "jkxInterrogator::Hunt"), [`ThinkNPC`](../../src/game/jkx/ai/Interrogator.cpp "jkxInterrogator::ThinkNPC"), [`OnDeath`](../../src/game/jkx/ai/Interrogator.cpp) | Partial family comparison covering pursuit, melee eligibility and death. Retail parts movement is a separate presentation path. |
| N23 | Flying sentry burst | [`Sentry_Fire`](../../references/OpenJK/codeJK2/game/AI_Sentry.cpp#L130), [`Sentry_AttackDecision`](../../references/OpenJK/codeJK2/game/AI_Sentry.cpp#L472), [`NPC_Sentry_Pain`](../../references/OpenJK/codeJK2/game/AI_Sentry.cpp#L99) | [`SetPhase`](../../src/game/jkx/ai/Sentry.cpp "jkxSentry::SetPhase"), [`Fire`](../../src/game/jkx/ai/Sentry.cpp "jkxSentry::Fire"), [`ThinkNPC`](../../src/game/jkx/ai/Sentry.cpp "jkxSentry::ThinkNPC"), [`Damage`](../../src/game/jkx/ai/Sentry.cpp "jkxSentry::Damage") | State-driven windup, burst, recovery and disruption. The portable deployable has a different owner. |
| N24 | Galak Mech shield | [`NPC_GalakMech_Init`](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp#L82), [`NPC_GM_Pain`](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp#L258), [`NPC_BSGM_Attack`](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp#L595) | [`ShieldActive`](../../src/game/jkx/sp/ai/GalakMech.cpp "jkxGalakMech::ShieldActive"), [`ResizeHull`](../../src/game/jkx/sp/ai/GalakMech.cpp "jkxGalakMech::ResizeHull"), [`Think`](../../src/game/jkx/sp/ai/GalakMech.cpp "jkxGalakMech::Think"), [`Damage`](../../src/game/jkx/sp/ai/GalakMech.cpp "jkxGalakMech::Damage"), [`AdjustHealthByDamage`](../../src/game/jkx/sp/ai/GalakMech.cpp "jkxGalakMech::AdjustHealthByDamage") | Partial. Shield, generator damage, hull change and clearance for recharge exist. These functions do not establish attack selection, sustained laser, gloat or dying sequences. |
| N25 | Ceiling turret | [`turret_find_enemies`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L321), [`turret_aim`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L192), [`turret_fire`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L122), [`turret_die`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L59) | [`FindEnemies`](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::FindEnemies"), [`ApplyBarrelPitch`](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::ApplyBarrelPitch"), [`Fire`](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::Fire"), [`Killed`](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::Killed") | Adjacent map entity. Uses an animated entity and its own acquisition and tracking. Its presence says nothing about infantry dispatch. |
| N26 | Portable assault sentry | [`place_portable_assault_sentry`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1481), [`pas_find_enemies`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1073), [`pas_fire`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1027), [`pas_think`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1237) | [`Place`](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::Place"), [`FindEnemy`](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::FindEnemy"), [`Track`](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::Track"), [`Fire`](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::Fire"), [`Think`](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::Think") | Adjacent deployable entity. Owner, tracking and lifetime are independent of the flying sentry NPC. |

## Variable crosswalk

| ID | Outcast field | JKX field or key | Meaning and lifetime |
|---|---|---|---|
| V01 | [`followDist`](../../references/OpenJK/codeJK2/game/b_public.h#L256) | [`follow_distance`](../../src/game/jkx/ai/NPC.cpp) | Follow distance in world units. Approach and retreat have separate thresholds. |
| V02 | [`lastAlertID`](../../references/OpenJK/codeJK2/game/b_public.h#L217) | [`lastAlertID`](../../src/game/jkx/ai/Stormtrooper.cpp) | Last processed alert token. Receiving an alert and acquiring its owner are separate decisions. |
| V03 | [`investigateCount`](../../references/OpenJK/codeJK2/game/b_public.h#L247) | [`investigateCount`](../../src/game/jkx/ai/Stormtrooper.cpp) | Escalation counter. It also affects the later investigation deadline. |
| V04 | [`surrenderTime`](../../references/OpenJK/codeJK2/game/b_public.h#L336) | [`surrenderTime`](../../src/game/jkx/ai/NPC.cpp) | Absolute game-time deadline in milliseconds. |
| V05 | [`currentAim`](../../references/OpenJK/codeJK2/game/b_public.h#L285) | [`currentAim`](../../src/game/jkx/ai/NPC_Weapon.cpp) | Mutable aim rating, bounded by the authored aim stat. Each weapon applies its own shot error. |
| V06 | [`squadState`](../../references/OpenJK/codeJK2/game/b_public.h#L328) | [`squadState`](../../src/game/jkx/ai/Squad.cpp) | Role of an individual infantry member. The group aggregates these into counts. |
| V07 | [`combatPoint`](../../references/OpenJK/codeJK2/game/b_public.h#L303) | [`cp_point`](../../src/game/jkx/ai/Squad.cpp) | Assigned point identity. Point availability, reservation and reachability are checked separately. |
| V08 | [`goalRadius`](../../references/OpenJK/codeJK2/game/b_public.h#L316) | [`navgoal_radius`](../../src/game/jkx/ai/NPC.cpp) | Completion tolerance in world units. JKX reads this value from the navigation goal entity. |
| V09 | [`behaviorState`](../../references/OpenJK/codeJK2/game/b_public.h#L237) | [`SetBehaviorOrder`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::SetBehaviorOrder") | Retail state selector maps to an order and SDK execution states. The animation channel has its own state and lifetime. |
| V10 | [`lastClearShotTime`](../../references/OpenJK/codeJK2/game/ai.h#L147) | [`lastClearShotTime`](../../src/game/jkx/ai/Squad.h) | Time of a clear firing lane, shared across the group. |
| V11 | [`lastSeenEnemyTime`](../../references/OpenJK/codeJK2/game/ai.h#L148) | [`lastSeenEnemyTime`](../../src/game/jkx/ai/Squad.h) | Last enemy sighting. A recent sighting and a recent clear shot permit different actions. |
| V12 | [`enemyLastSeenPos`](../../references/OpenJK/codeJK2/game/ai.h#L155) | [`enemyLastSeenPos`](../../src/game/jkx/ai/Squad.h) | World-space group estimate updated from enemy.lastKnownPosition. |
| V13 | [`memberValidateTime`](../../references/OpenJK/codeJK2/game/ai.h#L152) | [`memberValidateTime`](../../src/game/jkx/ai/Squad.h) | Membership validation deadline, separate from the next command decision. |
| V14 | [`activeMemberNum`](../../references/OpenJK/codeJK2/game/ai.h#L153) | [`activeMemberNum`](../../src/game/jkx/ai/Squad.h) | Cursor into the current group, adjusted when members disappear. |
| V15 | [`numState`](../../references/OpenJK/codeJK2/game/ai.h#L156) | [`stateCounts`](../../src/game/jkx/ai/Squad.h) | Counts indexed by tactical role and rebuilt during refresh. |
| V16 | [`moraleAdjust`](../../references/OpenJK/codeJK2/game/ai.h#L150) | [`moraleAdjust`](../../src/game/jkx/ai/Squad.h) | Adjustment to the group morale score. |
| V17 | [`moraleDebounce`](../../references/OpenJK/codeJK2/game/ai.h#L151) | [`moraleDebounce`](../../src/game/jkx/ai/Squad.h) | Morale timing state serialized with the adjustment. |
| V18 | [`commander`](../../references/OpenJK/codeJK2/game/ai.h#L154) | [`commanderSpawnId`](../../src/game/jkx/ai/Squad.h) | Retail entity pointer becomes a generation-checked spawn ID. |
| V19 | [`enemy`](../../references/OpenJK/codeJK2/game/ai.h#L144) | [`enemySpawnId`](../../src/game/jkx/ai/Squad.h) | Group enemy reference. JKX stores a spawn ID. Each actor separately tracks its personal opponent. |
| V20 | [`member`](../../references/OpenJK/codeJK2/game/ai.h#L157) | [`members`](../../src/game/jkx/ai/Squad.h) | Retail has an array of 32 member records. The native list has 31 spawn-ID slots. Direct array or save-layout equivalence would be misleading. |
| V21 | [`processed`](../../references/OpenJK/codeJK2/game/ai.h#L142) | [`nextDecision`](../../src/game/jkx/ai/Squad.h) | Related scheduling guards. Retail stores a processed flag. JKX stores a command deadline and separately guards membership refresh by frame. |
| V22 | [`ID`](../../references/OpenJK/codeJK2/game/g_local.h#L139) | [`id`](../../src/game/jkx/ai/AlertEvents.h) | Unique alert token compared against the receiving actor’s lastAlertID. |
| V23 | [`addLight`](../../references/OpenJK/codeJK2/game/g_local.h#L138) | [`addLight`](../../src/game/jkx/ai/AlertEvents.h) | Additional visibility contribution carried by a sight event. |
| V24 | [`owner`](../../references/OpenJK/codeJK2/game/g_local.h#L136) | [`ownerSpawnId`](../../src/game/jkx/ai/AlertEvents.h) | Originating entity reference. An emitter can differ from the opponent selected. |
| V25 | [`burstCount`](../../references/OpenJK/codeJK2/game/b_public.h#L224) | [`burstCount`](../../src/game/jkx/ai/Sentry.h) | Burst progress selects the next muzzle. JKX also records lifetime totalShots. |
| V26 | [`ps.batteryCharge`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L997) | [`reserve / battery_charge`](../../src/game/jkx/sp/ai/Gonk.cpp) | Charge remaining in this Gonk. The receiving player has a separate balance under the same key. |
| V27 | [`ps.stats[STAT_ARMOR]`](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp#L86) | [`shield.armor`](../../src/game/jkx/sp/ai/GalakShield.h) | Shield pool, distinct from health and accumulated generator damage. |
| V28 | [`stats.hfov`](../../references/OpenJK/codeJK2/game/b_public.h#L125) | [`hfov`](../../src/game/jkx/ai/NPC.cpp) | Horizontal sight angle. This JKX local holds half the configured angle in degrees for the yaw test. |
| V29 | [`stats.vfov`](../../references/OpenJK/codeJK2/game/b_public.h#L130) | [`vfov`](../../src/game/jkx/ai/NPC.cpp) | Vertical counterpart used for pitch. Both angles feed the partial-detection rating. |
| V30 | [`stats.visrange`](../../references/OpenJK/codeJK2/game/b_public.h#L132) | [`visRange / vis_range`](../../src/game/jkx/ai/NPC.cpp) | Sight distance in world units. Outcast retains the 1,024-unit stealth floor. Academy uses the [spawn or scripted range](#w8-academy-initial-sight). A matching field purpose alone does not establish identical detection. |

## Coverage by retail behavior family

The roster audit counted 78 named definitions across 42 class values, including cinematic and test definitions. The current native bindings below supersede the earlier snapshot of infantry running on plain idAI. [Retail roster and dispatch evidence](jkx-sp-sourcemap.md#outcast-npc-roster-and-ranged-imperial-behavior-ownership)

- Jan uses [`jkxNPC`](../../content/jkx/def/jan.def#L28).
- Stormtrooper uses [`jkxStormtrooper`](../../src/tools/q3converter/Q3Convert.cpp).
- Imperial officer uses [`jkxStormtrooper`](../../src/tools/q3converter/Q3Convert.cpp).
- Gonk uses [`jkxGonk`](../../content/jkx/def/gonk.def#L2).
- Mouse uses [`jkxMouseDroid`](../../src/tools/q3converter/Q3Convert.cpp).
- Probe uses [`jkxImperialProbe`](../../content/jkx/def/probe_runtime.def#L25).
- Interrogator uses [`jkxInterrogator`](../../content/jkx/def/interrogator_runtime.def#L3).
- Sentry uses [`jkxSentry`](../../content/jkx/def/sentry.def#L3).
- Galak Mech uses [`jkxGalakMech`](../../content/jkx/def/galak_mech.def#L2).

**Specialized families without an identified equivalent decision owner.** Generic weapon fire, a shared movement operation or a matching model can cover part of an encounter without implementing its tactical choices.

- [`NPC_BSSniper_Default`](../../references/OpenJK/codeJK2/game/AI_Sniper.cpp#L868) — hiding, aim timing and resolving a blocked shot.
- [`NPC_BSGrenadier_Default`](../../references/OpenJK/codeJK2/game/AI_Grenadier.cpp#L675) — grenadier patrol, evaluating a shot and choosing movement.
- [`NPC_BSRemote_Default`](../../references/OpenJK/codeJK2/game/AI_Remote.cpp#L393) — remote hunt, strafe and ranged attack.
- [`NPC_BSSeeker_Default`](../../references/OpenJK/codeJK2/game/AI_Seeker.cpp#L444) — following the player, choosing an enemy and firing.
- [`NPC_BSMark1_Default`](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L749) — weapon choice, localized part destruction and dying fire.
- [`NPC_BSMark2_Default`](../../references/OpenJK/codeJK2/game/AI_Mark2.cpp#L362) — hunt, attack state and part damage.
- [`NPC_BSATST_Default`](../../references/OpenJK/codeJK2/game/AI_Atst.cpp#L318) — walker-specific ranged decisions and pain.
- [`NPC_BSMineMonster_Default`](../../references/OpenJK/codeJK2/game/AI_MineMonster.cpp#L281) — monster patrol, close attack and contact damage.
- [`NPC_BSHowler_Default`](../../references/OpenJK/codeJK2/game/AI_Howler.cpp#L222) — creature combat and attack damage.

R2-D2 and R5-D2 have retail parts and turning logic in AI_Droid. Gonk and mouse sharing jkxGroundDroid does not qualify those astromech operations. Neutral protocol droids and Ugnaughts take the retail default branch. The Galak Mech shield implementation postdates the original roster survey. [Dispatch](../../references/OpenJK/codeJK2/game/NPC.cpp#L1622) · [Mech shield evidence](jkx-sp-sourcemap.md#galak-mech-shield-and-saber-contact)

## Existing gameplay evidence

| Subject | What the existing run establishes |
|---|---|
| [Default orders](jkx-sp-sourcemap.md#default-npc-behavior-dispatch) | Kejim Post check matrix for follow, search, flee, jump, scripted holds and other default orders. |
| [Rifle scout](jkx-sp-sourcemap.md#rifle-scout-reacquisition-on-kejim-post) | Infantry losing and reacquiring an enemy. |
| [Gonk](jkx-sp-sourcemap.md#kejim-post-gonk-and-shared-ground-droid-behavior) | Authored patrol legs, callback delivery, reload and separate battery transfers. |
| [Mouse](jkx-sp-sourcemap.md#kejim-post-mouse-droid-qualification) | Movement, touch and actor-specific checks on Kejim Post. |
| [Probe](jkx-sp-sourcemap.md#imperial-probe-flight-on-kejim-post) | Radar encounter, flight clearance, DEMP response and patrol. |
| [Ceiling guns](jkx-sp-sourcemap.md#kejim-post-ceiling-guns) | Map turret qualification, separate from the infantry weapon checks. |
| [Galak Mech](jkx-sp-sourcemap.md#galak-mech-shield-and-saber-contact) | Controlled Pit shield interaction. Full campaign boss AI remains a separate question. |

The initial inventory was a source review. The naming pass below adds focused gameplay checks. The [weapon crosswalk](jkx-weapon-source-inventory.md) follows a shot beyond the NPC request. The [Force](jkx-force-source-inventory.md) and [saber](jkx-saber-source-inventory.md) reports cover the Jedi-specific decisions omitted here.

## Naming decisions

**Shared NPCs (N01–N10, N13–N14).** SearchStart and ReachedGoal own search initialization and arrival testing. The stealth check calls its clamped distance visRange (V30). The follow and alert helpers describe individual decisions within the retail routines. Script keys (V01–V08), the order setter (V09), alert-event storage (V22–V24), and local FOV half-angles (V28–V29) retain their distinct interfaces or units.

**Infantry and groups (N11–N12, N15–N16).** Investigate handles an ongoing investigation. InvestigateEvent consumes the incoming alert. Commander owns group arbitration. Group observation, validation and cursor fields use their retail terms (V10–V14). Aggregate counts, morale, spawn-ID references, member storage and command deadlines (V15–V21) describe their native representation. Registered infantry states and the separate muzzle-clearance check retain their SDK names.

**Droids and map entities (N17–N26).** Hunt owns Interrogator pursuit, Fire owns the flying sentry shot, burstCount tracks its burst (V25), and FindEnemies selects the ceiling turret target. Shared movement, event entry points, damage overrides and shield operations keep their native names. Battery and armor have separate actor-owned balances (V26–V27).

**Verification on Kejim Post.** On the staged Release build, Jan rounded the shuttle crates and finished 165.9 units from Kyle. Her door burst and the shuttle guard’s unaided acquisition and fire passed. The grey officer drew his pistol, pursued Jan and fired. Crossing the generator trigger spawned six actors, three received orders and three fired. The ceiling turret fixture observed all six authored guns firing and verified shutdown, reactivation and save/load. In a controlled encounter, the flying sentry entered its exposed phase at seven shots and started a second burst. The Interrogator closed about 136 horizontal units toward its assigned target. These checks cover named decisions, rather than entire actor families.

## Definition indexes

Entries identify file-scope function bodies in the listed implementation files and selected inline policy headers. The N rows identify behavioral relationships. Shared retail files can also contain Jedi dispatch and other entity types. SDK internals, macro registrations, shared weapon implementations and the Jedi decision file are outside the index.

### Outcast single-player

- **AI_Atst.cpp**. [`NPC_ATST_Precache`](../../references/OpenJK/codeJK2/game/AI_Atst.cpp#L45), [`ATST_PlayEffect`](../../references/OpenJK/codeJK2/game/AI_Atst.cpp#L61), [`G_ATSTCheckPain`](../../references/OpenJK/codeJK2/game/AI_Atst.cpp#L88), [`NPC_ATST_Pain`](../../references/OpenJK/codeJK2/game/AI_Atst.cpp#L137), [`ATST_Hunt`](../../references/OpenJK/codeJK2/game/AI_Atst.cpp#L148), [`ATST_Ranged`](../../references/OpenJK/codeJK2/game/AI_Atst.cpp#L167), [`ATST_Attack`](../../references/OpenJK/codeJK2/game/AI_Atst.cpp#L195), [`ATST_Patrol`](../../references/OpenJK/codeJK2/game/AI_Atst.cpp#L279), [`ATST_Idle`](../../references/OpenJK/codeJK2/game/AI_Atst.cpp#L305), [`NPC_BSATST_Default`](../../references/OpenJK/codeJK2/game/AI_Atst.cpp#L318).
- **AI_Default.cpp**. [`NPC_LostEnemyDecideChase`](../../references/OpenJK/codeJK2/game/AI_Default.cpp#L40), [`NPC_StandIdle`](../../references/OpenJK/codeJK2/game/AI_Default.cpp#L64), [`NPC_StandTrackAndShoot`](../../references/OpenJK/codeJK2/game/AI_Default.cpp#L109), [`NPC_BSIdle`](../../references/OpenJK/codeJK2/game/AI_Default.cpp#L177), [`NPC_BSRun`](../../references/OpenJK/codeJK2/game/AI_Default.cpp#L195), [`NPC_BSStandGuard`](../../references/OpenJK/codeJK2/game/AI_Default.cpp#L207), [`NPC_BSHuntAndKill`](../../references/OpenJK/codeJK2/game/AI_Default.cpp#L252), [`NPC_BSStandAndShoot`](../../references/OpenJK/codeJK2/game/AI_Default.cpp#L326), [`NPC_BSRunAndShoot`](../../references/OpenJK/codeJK2/game/AI_Default.cpp#L414), [`NPC_BSFace`](../../references/OpenJK/codeJK2/game/AI_Default.cpp#L510), [`NPC_BSPointShoot`](../../references/OpenJK/codeJK2/game/AI_Default.cpp#L525), [`NPC_BSMove`](../../references/OpenJK/codeJK2/game/AI_Default.cpp#L633), [`NPC_BSShoot`](../../references/OpenJK/codeJK2/game/AI_Default.cpp#L661), [`NPC_BSPatrol`](../../references/OpenJK/codeJK2/game/AI_Default.cpp#L681), [`NPC_BSDefault`](../../references/OpenJK/codeJK2/game/AI_Default.cpp#L729).
- **AI_Droid.cpp**. [`R2D2_PartsMove`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L47), [`Droid_Idle`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L71), [`R2D2_TurnAnims`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L83), [`Droid_Patrol`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L120), [`Droid_Run`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L190), [`Droid_Spin`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L222), [`NPC_Droid_Pain`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L287), [`Droid_Pain`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L405), [`NPC_Mouse_Precache`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L418), [`NPC_R5D2_Precache`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L437), [`NPC_R2D2_Precache`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L455), [`NPC_Gonk_Precache`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L471), [`NPC_Protocol_Precache`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L488), [`NPC_BSDroid_Default`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L548).
- **AI_GalakMech.cpp**. [`NPC_GalakMech_Precache`](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp#L65), [`NPC_GalakMech_Init`](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp#L82), [`GM_CreateExplosion`](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp#L122), [`GM_Dying`](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp#L154), [`NPC_GM_Pain`](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp#L258), [`GM_HoldPosition`](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp#L370), [`GM_Move`](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp#L384), [`NPC_BSGM_Patrol`](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp#L422), [`GM_CheckMoveState`](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp#L446), [`GM_CheckFireState`](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp#L474), [`NPC_GM_StartLaser`](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp#L562), [`GM_StartGloat`](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp#L577), [`NPC_BSGM_Attack`](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp#L595), [`NPC_BSGM_Default`](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp#L1209).
- **AI_Grenadier.cpp**. [`Grenadier_ClearTimers`](../../references/OpenJK/codeJK2/game/AI_Grenadier.cpp#L70), [`NPC_Grenadier_PlayConfusionSound`](../../references/OpenJK/codeJK2/game/AI_Grenadier.cpp#L86), [`NPC_Grenadier_Pain`](../../references/OpenJK/codeJK2/game/AI_Grenadier.cpp#L111), [`Grenadier_HoldPosition`](../../references/OpenJK/codeJK2/game/AI_Grenadier.cpp#L132), [`Grenadier_Move`](../../references/OpenJK/codeJK2/game/AI_Grenadier.cpp#L150), [`NPC_BSGrenadier_Patrol`](../../references/OpenJK/codeJK2/game/AI_Grenadier.cpp#L208), [`Grenadier_CheckMoveState`](../../references/OpenJK/codeJK2/game/AI_Grenadier.cpp#L325), [`Grenadier_CheckFireState`](../../references/OpenJK/codeJK2/game/AI_Grenadier.cpp#L417), [`Grenadier_EvaluateShot`](../../references/OpenJK/codeJK2/game/AI_Grenadier.cpp#L459), [`NPC_BSGrenadier_Attack`](../../references/OpenJK/codeJK2/game/AI_Grenadier.cpp#L479), [`NPC_BSGrenadier_Default`](../../references/OpenJK/codeJK2/game/AI_Grenadier.cpp#L675).
- **AI_Howler.cpp**. [`NPC_Howler_Precache`](../../references/OpenJK/codeJK2/game/AI_Howler.cpp#L41), [`Howler_Idle`](../../references/OpenJK/codeJK2/game/AI_Howler.cpp#L51), [`Howler_Patrol`](../../references/OpenJK/codeJK2/game/AI_Howler.cpp#L61), [`Howler_Move`](../../references/OpenJK/codeJK2/game/AI_Howler.cpp#L100), [`Howler_TryDamage`](../../references/OpenJK/codeJK2/game/AI_Howler.cpp#L111), [`Howler_Attack`](../../references/OpenJK/codeJK2/game/AI_Howler.cpp#L134), [`Howler_Combat`](../../references/OpenJK/codeJK2/game/AI_Howler.cpp#L156), [`NPC_Howler_Pain`](../../references/OpenJK/codeJK2/game/AI_Howler.cpp#L198), [`NPC_BSHowler_Default`](../../references/OpenJK/codeJK2/game/AI_Howler.cpp#L222).
- **AI_ImperialProbe.cpp**. [`NPC_Probe_Precache`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L43), [`ImperialProbe_MaintainHeight`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L69), [`ImperialProbe_Strafe`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L202), [`ImperialProbe_Hunt`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L240), [`ImperialProbe_FireBlaster`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L288), [`ImperialProbe_Ranged`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L347), [`ImperialProbe_AttackDecision`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L393), [`NPC_Probe_Pain`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L446), [`ImperialProbe_Idle`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L514), [`ImperialProbe_Patrol`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L526), [`ImperialProbe_Wait`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L571), [`NPC_BSImperialProbe_Default`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L597).
- **AI_Interrogator.cpp**. [`NPC_Interrogator_Precache`](../../references/OpenJK/codeJK2/game/AI_Interrogator.cpp#L43), [`Interrogator_die`](../../references/OpenJK/codeJK2/game/AI_Interrogator.cpp#L57), [`Interrogator_PartsMove`](../../references/OpenJK/codeJK2/game/AI_Interrogator.cpp#L87), [`Interrogator_MaintainHeight`](../../references/OpenJK/codeJK2/game/AI_Interrogator.cpp#L154), [`Interrogator_Strafe`](../../references/OpenJK/codeJK2/game/AI_Interrogator.cpp#L255), [`Interrogator_Hunt`](../../references/OpenJK/codeJK2/game/AI_Interrogator.cpp#L307), [`Interrogator_Melee`](../../references/OpenJK/codeJK2/game/AI_Interrogator.cpp#L362), [`Interrogator_Attack`](../../references/OpenJK/codeJK2/game/AI_Interrogator.cpp#L394), [`Interrogator_Idle`](../../references/OpenJK/codeJK2/game/AI_Interrogator.cpp#L444), [`NPC_BSInterrogator_Default`](../../references/OpenJK/codeJK2/game/AI_Interrogator.cpp#L463).
- **AI_Mark1.cpp**. [`NPC_Mark1_Precache`](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L70), [`NPC_Mark1_Part_Explode`](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L101), [`Mark1_Idle`](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L127), [`Mark1Dead_FireRocket`](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L141), [`Mark1Dead_FireBlaster`](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L186), [`Mark1_die`](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L224), [`Mark1_dying`](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L265), [`NPC_Mark1_Pain`](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L335), [`Mark1_Hunt`](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L419), [`Mark1_FireBlaster`](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L439), [`Mark1_BlasterAttack`](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L509), [`Mark1_FireRocket`](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L569), [`Mark1_RocketAttack`](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L618), [`Mark1_AttackDecision`](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L637), [`Mark1_Patrol`](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L713), [`NPC_BSMark1_Default`](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L749).
- **AI_Mark2.cpp**. [`NPC_Mark2_Precache`](../../references/OpenJK/codeJK2/game/AI_Mark2.cpp#L50), [`NPC_Mark2_Part_Explode`](../../references/OpenJK/codeJK2/game/AI_Mark2.cpp#L73), [`NPC_Mark2_Pain`](../../references/OpenJK/codeJK2/game/AI_Mark2.cpp#L102), [`Mark2_Hunt`](../../references/OpenJK/codeJK2/game/AI_Mark2.cpp#L139), [`Mark2_FireBlaster`](../../references/OpenJK/codeJK2/game/AI_Mark2.cpp#L158), [`Mark2_BlasterAttack`](../../references/OpenJK/codeJK2/game/AI_Mark2.cpp#L205), [`Mark2_AttackDecision`](../../references/OpenJK/codeJK2/game/AI_Mark2.cpp#L231), [`Mark2_Patrol`](../../references/OpenJK/codeJK2/game/AI_Mark2.cpp#L318), [`Mark2_Idle`](../../references/OpenJK/codeJK2/game/AI_Mark2.cpp#L352), [`NPC_BSMark2_Default`](../../references/OpenJK/codeJK2/game/AI_Mark2.cpp#L362).
- **AI_MineMonster.cpp**. [`NPC_MineMonster_Precache`](../../references/OpenJK/codeJK2/game/AI_MineMonster.cpp#L43), [`MineMonster_Idle`](../../references/OpenJK/codeJK2/game/AI_MineMonster.cpp#L58), [`MineMonster_Patrol`](../../references/OpenJK/codeJK2/game/AI_MineMonster.cpp#L73), [`MineMonster_Move`](../../references/OpenJK/codeJK2/game/AI_MineMonster.cpp#L112), [`MineMonster_TryDamage`](../../references/OpenJK/codeJK2/game/AI_MineMonster.cpp#L123), [`MineMonster_Attack`](../../references/OpenJK/codeJK2/game/AI_MineMonster.cpp#L151), [`MineMonster_Combat`](../../references/OpenJK/codeJK2/game/AI_MineMonster.cpp#L211), [`NPC_MineMonster_Pain`](../../references/OpenJK/codeJK2/game/AI_MineMonster.cpp#L253), [`NPC_BSMineMonster_Default`](../../references/OpenJK/codeJK2/game/AI_MineMonster.cpp#L281).
- **AI_Remote.cpp**. [`NPC_Remote_Precache`](../../references/OpenJK/codeJK2/game/AI_Remote.cpp#L41), [`NPC_Remote_Pain`](../../references/OpenJK/codeJK2/game/AI_Remote.cpp#L53), [`Remote_MaintainHeight`](../../references/OpenJK/codeJK2/game/AI_Remote.cpp#L68), [`Remote_Strafe`](../../references/OpenJK/codeJK2/game/AI_Remote.cpp#L163), [`Remote_Hunt`](../../references/OpenJK/codeJK2/game/AI_Remote.cpp#L202), [`Remote_Fire`](../../references/OpenJK/codeJK2/game/AI_Remote.cpp#L253), [`Remote_Ranged`](../../references/OpenJK/codeJK2/game/AI_Remote.cpp#L287), [`Remote_Attack`](../../references/OpenJK/codeJK2/game/AI_Remote.cpp#L313), [`Remote_Idle`](../../references/OpenJK/codeJK2/game/AI_Remote.cpp#L357), [`Remote_Patrol`](../../references/OpenJK/codeJK2/game/AI_Remote.cpp#L369), [`NPC_BSRemote_Default`](../../references/OpenJK/codeJK2/game/AI_Remote.cpp#L393).
- **AI_Seeker.cpp**. [`NPC_Seeker_Precache`](../../references/OpenJK/codeJK2/game/AI_Seeker.cpp#L49), [`NPC_Seeker_Pain`](../../references/OpenJK/codeJK2/game/AI_Seeker.cpp#L57), [`Seeker_MaintainHeight`](../../references/OpenJK/codeJK2/game/AI_Seeker.cpp#L72), [`Seeker_Strafe`](../../references/OpenJK/codeJK2/game/AI_Seeker.cpp#L159), [`Seeker_Hunt`](../../references/OpenJK/codeJK2/game/AI_Seeker.cpp#L225), [`Seeker_Fire`](../../references/OpenJK/codeJK2/game/AI_Seeker.cpp#L273), [`Seeker_Ranged`](../../references/OpenJK/codeJK2/game/AI_Seeker.cpp#L299), [`Seeker_Attack`](../../references/OpenJK/codeJK2/game/AI_Seeker.cpp#L326), [`Seeker_FindEnemy`](../../references/OpenJK/codeJK2/game/AI_Seeker.cpp#L350), [`Seeker_FollowPlayer`](../../references/OpenJK/codeJK2/game/AI_Seeker.cpp#L401), [`NPC_BSSeeker_Default`](../../references/OpenJK/codeJK2/game/AI_Seeker.cpp#L444).
- **AI_Sentry.cpp**. [`NPC_Sentry_Precache`](../../references/OpenJK/codeJK2/game/AI_Sentry.cpp#L59), [`sentry_use`](../../references/OpenJK/codeJK2/game/AI_Sentry.cpp#L84), [`NPC_Sentry_Pain`](../../references/OpenJK/codeJK2/game/AI_Sentry.cpp#L99), [`Sentry_Fire`](../../references/OpenJK/codeJK2/game/AI_Sentry.cpp#L130), [`Sentry_MaintainHeight`](../../references/OpenJK/codeJK2/game/AI_Sentry.cpp#L227), [`Sentry_Idle`](../../references/OpenJK/codeJK2/game/AI_Sentry.cpp#L328), [`Sentry_Strafe`](../../references/OpenJK/codeJK2/game/AI_Sentry.cpp#L355), [`Sentry_Hunt`](../../references/OpenJK/codeJK2/game/AI_Sentry.cpp#L389), [`Sentry_RangedAttack`](../../references/OpenJK/codeJK2/game/AI_Sentry.cpp#L435), [`Sentry_AttackDecision`](../../references/OpenJK/codeJK2/game/AI_Sentry.cpp#L472), [`NPC_Sentry_Patrol`](../../references/OpenJK/codeJK2/game/AI_Sentry.cpp#L532), [`NPC_BSSentry_Default`](../../references/OpenJK/codeJK2/game/AI_Sentry.cpp#L570).
- **AI_Sniper.cpp**. [`Sniper_ClearTimers`](../../references/OpenJK/codeJK2/game/AI_Sniper.cpp#L71), [`NPC_Sniper_PlayConfusionSound`](../../references/OpenJK/codeJK2/game/AI_Sniper.cpp#L87), [`NPC_Sniper_Pain`](../../references/OpenJK/codeJK2/game/AI_Sniper.cpp#L112), [`Sniper_HoldPosition`](../../references/OpenJK/codeJK2/game/AI_Sniper.cpp#L133), [`Sniper_Move`](../../references/OpenJK/codeJK2/game/AI_Sniper.cpp#L151), [`NPC_BSSniper_Patrol`](../../references/OpenJK/codeJK2/game/AI_Sniper.cpp#L209), [`Sniper_CheckMoveState`](../../references/OpenJK/codeJK2/game/AI_Sniper.cpp#L332), [`Sniper_ResolveBlockedShot`](../../references/OpenJK/codeJK2/game/AI_Sniper.cpp#L407), [`Sniper_CheckFireState`](../../references/OpenJK/codeJK2/game/AI_Sniper.cpp#L464), [`Sniper_EvaluateShot`](../../references/OpenJK/codeJK2/game/AI_Sniper.cpp#L510), [`Sniper_FaceEnemy`](../../references/OpenJK/codeJK2/game/AI_Sniper.cpp#L528), [`Sniper_UpdateEnemyPos`](../../references/OpenJK/codeJK2/game/AI_Sniper.cpp#L625), [`Sniper_StartHide`](../../references/OpenJK/codeJK2/game/AI_Sniper.cpp#L649), [`NPC_BSSniper_Attack`](../../references/OpenJK/codeJK2/game/AI_Sniper.cpp#L658), [`NPC_BSSniper_Default`](../../references/OpenJK/codeJK2/game/AI_Sniper.cpp#L868).
- **AI_Stormtrooper.cpp**. [`ST_AggressionAdjust`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L89), [`ST_ClearTimers`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L117), [`ST_Speech`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L153), [`ST_MarkToCover`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L256), [`ST_StartFlee`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L271), [`NPC_ST_Pain`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L289), [`ST_HoldPosition`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L311), [`NPC_ST_SayMovementSpeech`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L333), [`NPC_ST_StoreMovementSpeech`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L356), [`ST_Move`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L367), [`NPC_ST_SleepShuffle`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L424), [`NPC_BSST_Sleep`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L472), [`NPC_CheckEnemyStealth`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L501), [`NPC_CheckPlayerTeamStealth`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L727), [`NPC_ST_InvestigateEvent`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L760), [`ST_OffsetLook`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L921), [`ST_LookAround`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L940), [`NPC_BSST_Investigate`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L972), [`NPC_BSST_Patrol`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1071), [`ST_CheckMoveState`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1203), [`ST_ResolveBlockedShot`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1351), [`ST_CheckFireState`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1402), [`ST_TrackEnemy`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1525), [`ST_ApproachEnemy`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1539), [`ST_HuntEnemy`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1552), [`ST_TransferTimers`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1568), [`ST_TransferMoveGoal`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1584), [`ST_GetCPFlags`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1619), [`ST_Commander`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1715), [`NPC_BSST_Attack`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L2399), [`NPC_BSST_Default`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L2714).
- **AI_Utils.cpp**. [`AI_GetGroupSize`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L47), [`AI_GetGroupSize`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L90), [`AI_SetClosestBuddy`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L98), [`AI_SortGroupByPathCostToEnemy`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L120), [`AI_FindSelfInPreviousGroup`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L198), [`AI_InsertGroupMember`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L218), [`AI_TryJoinPreviousGroup`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L244), [`AI_GetNextEmptyGroup`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L264), [`AI_ValidateNoEnemyGroupMember`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L293), [`AI_ValidateGroupMember`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L324), [`AI_GetGroup`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L424), [`AI_SetNewGroupCommander`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L531), [`AI_DeleteGroupMember`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L546), [`AI_DeleteSelfFromGroup`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L576), [`AI_GroupMemberKilled`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L592), [`AI_GroupUpdateEnemyLastSeen`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L670), [`AI_GroupUpdateClearShotTime`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L680), [`AI_GroupUpdateSquadstates`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L689), [`AI_RefreshGroup`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L709), [`AI_UpdateGroups`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L930), [`AI_GroupContainsEntNum`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L946), [`AI_CheckEnemyCollision`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L992), [`AI_DistributeAttack`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L1027).
- **NPC.cpp**. [`CorpsePhysics`](../../references/OpenJK/codeJK2/game/NPC.cpp#L89), [`NPC_RemoveBody`](../../references/OpenJK/codeJK2/game/NPC.cpp#L151), [`BodyRemovalPadTime`](../../references/OpenJK/codeJK2/game/NPC.cpp#L261), [`NPC_RemoveBodyEffect`](../../references/OpenJK/codeJK2/game/NPC.cpp#L307), [`pitch_roll_for_slope`](../../references/OpenJK/codeJK2/game/NPC.cpp#L359), [`DeadThink`](../../references/OpenJK/codeJK2/game/NPC.cpp#L671), [`SetNPCGlobals`](../../references/OpenJK/codeJK2/game/NPC.cpp#L807), [`SaveNPCGlobals`](../../references/OpenJK/codeJK2/game/NPC.cpp#L820), [`RestoreNPCGlobals`](../../references/OpenJK/codeJK2/game/NPC.cpp#L828), [`ClearNPCGlobals`](../../references/OpenJK/codeJK2/game/NPC.cpp#L837), [`NPC_ShowDebugInfo`](../../references/OpenJK/codeJK2/game/NPC.cpp#L853), [`NPC_ApplyScriptFlags`](../../references/OpenJK/codeJK2/game/NPC.cpp#L872), [`NPC_HandleAIFlags`](../../references/OpenJK/codeJK2/game/NPC.cpp#L927), [`NPC_AvoidWallsAndCliffs`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1024), [`NPC_CheckAttackScript`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1090), [`NPC_CheckAttackHold`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1101), [`NPC_KeepCurrentFacing`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1170), [`NPC_BehaviorSet_Charmed`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1189), [`NPC_BehaviorSet_Default`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1220), [`NPC_BehaviorSet_Interrogator`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1269), [`NPC_BehaviorSet_ImperialProbe`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1295), [`NPC_BehaviorSet_Seeker`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1320), [`NPC_BehaviorSet_Remote`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1344), [`NPC_BehaviorSet_Sentry`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1368), [`NPC_BehaviorSet_Grenadier`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1390), [`NPC_BehaviorSet_Sniper`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1412), [`NPC_BehaviorSet_Stormtrooper`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1435), [`NPC_BehaviorSet_Jedi`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1467), [`NPC_BehaviorSet_Droid`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1494), [`NPC_BehaviorSet_Mark1`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1514), [`NPC_BehaviorSet_Mark2`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1534), [`NPC_BehaviorSet_ATST`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1555), [`NPC_BehaviorSet_MineMonster`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1576), [`NPC_BehaviorSet_Howler`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1598), [`NPC_RunBehavior`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1622), [`NPC_ExecuteBState`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1775), [`NPC_CheckInSolid`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1960), [`NPC_Think`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1993), [`NPC_InitAI`](../../references/OpenJK/codeJK2/game/NPC.cpp#L2130), [`NPC_InitAnimTable`](../../references/OpenJK/codeJK2/game/NPC.cpp#L2168), [`NPC_InitGame`](../../references/OpenJK/codeJK2/game/NPC.cpp#L2182), [`NPC_SetAnim`](../../references/OpenJK/codeJK2/game/NPC.cpp#L2198).
- **NPC_behavior.cpp**. [`NPC_BSAdvanceFight`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L48), [`Disappear`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L204), [`BeamOut`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L213), [`NPC_BSCinematic`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L232), [`NPC_BSWait`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L265), [`NPC_BSInvestigate`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L271), [`NPC_CheckInvestigate`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L428), [`NPC_BSSleep`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L519), [`NPC_BSFollowLeader`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L543), [`NPC_BSJump`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L754), [`NPC_BSRemove`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L942), [`NPC_BSSearch`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L962), [`NPC_BSSearchStart`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1155), [`NPC_BSNoClip`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1175), [`NPC_BSWander`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1208), [`NPC_Surrender`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1333), [`NPC_CheckSurrender`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1357), [`NPC_BSFlee`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1459), [`NPC_StartFlee`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1571), [`G_StartFlee`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1642), [`NPC_BSEmplaced`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1656).
- **NPC_combat.cpp**. [`G_ClearEnemy`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L47), [`G_AngerAlert`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L77), [`G_TeamEnemy`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L97), [`G_AttackDelay`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L147), [`G_SetEnemy`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L347), [`ChangeWeapon`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L564), [`NPC_ChangeWeapon`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L817), [`NPC_ApplyWeaponFireDelay`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L845), [`ShootThink`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L889), [`WeaponThink`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L976), [`HaveWeapon`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L1017), [`EntIsGlass`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L1022), [`ShotThroughGlass`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L1034), [`CanShoot`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L1058), [`NPC_CheckPossibleEnemy`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L1137), [`NPC_AttackDebounceForWeapon`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L1196), [`NPC_MaxDistSquaredForWeapon`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L1235), [`ValidEnemy`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L1294), [`NPC_EnemyTooFar`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L1324), [`NPC_PickEnemy`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L1367), [`NPC_PickAlly`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L1666), [`NPC_CheckEnemy`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L1757), [`NPC_ClearShot`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L1968), [`NPC_ShotEntity`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2010), [`NPC_EvaluateShot`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2066), [`NPC_CheckAttack`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2086), [`NPC_CheckDefend`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2108), [`NPC_CheckCanAttack`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2121), [`IdealDistance`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2332), [`SP_point_combat`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2369), [`CP_FindCombatPointWaypoints`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2401), [`NPC_CollectCombatPoints`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2424), [`NPC_FindCombatPoint`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2490), [`NPC_FindSquadPoint`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2708), [`NPC_ReserveCombatPoint`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2748), [`NPC_FreeCombatPoint`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2770), [`NPC_SetCombatPoint`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2796), [`NPC_SearchForWeapons`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2813), [`NPC_SetPickUpGoal`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2872), [`NPC_CheckGetNewWeapon`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2885), [`NPC_AimAdjust`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2923), [`G_AimSet`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2954).
- **NPC_goal.cpp**. [`SetGoal`](../../references/OpenJK/codeJK2/game/NPC_goal.cpp#L33), [`NPC_SetGoal`](../../references/OpenJK/codeJK2/game/NPC_goal.cpp#L54), [`NPC_ClearGoal`](../../references/OpenJK/codeJK2/game/NPC_goal.cpp#L88), [`G_BoundsOverlap`](../../references/OpenJK/codeJK2/game/NPC_goal.cpp#L117), [`NPC_ReachedGoal`](../../references/OpenJK/codeJK2/game/NPC_goal.cpp#L140), [`ReachedGoal`](../../references/OpenJK/codeJK2/game/NPC_goal.cpp#L159), [`UpdateGoal`](../../references/OpenJK/codeJK2/game/NPC_goal.cpp#L266).
- **NPC_misc.cpp**. [`Debug_Printf`](../../references/OpenJK/codeJK2/game/NPC_misc.cpp#L34), [`Debug_NPCPrintf`](../../references/OpenJK/codeJK2/game/NPC_misc.cpp#L65).
- **NPC_move.cpp**. [`NPC_ClearPathToGoal`](../../references/OpenJK/codeJK2/game/NPC_move.cpp#L49), [`NPC_CheckCombatMove`](../../references/OpenJK/codeJK2/game/NPC_move.cpp#L99), [`NPC_LadderMove`](../../references/OpenJK/codeJK2/game/NPC_move.cpp#L124), [`NPC_GetMoveInformation`](../../references/OpenJK/codeJK2/game/NPC_move.cpp#L147), [`NAV_GetLastMove`](../../references/OpenJK/codeJK2/game/NPC_move.cpp#L170), [`NPC_GetMoveDirection`](../../references/OpenJK/codeJK2/game/NPC_move.cpp#L181), [`NPC_GetMoveDirectionAltRoute`](../../references/OpenJK/codeJK2/game/NPC_move.cpp#L260), [`G_UcmdMoveForDir`](../../references/OpenJK/codeJK2/game/NPC_move.cpp#L345), [`NPC_MoveToGoal`](../../references/OpenJK/codeJK2/game/NPC_move.cpp#L402), [`NPC_SlideMoveToGoal`](../../references/OpenJK/codeJK2/game/NPC_move.cpp#L485), [`NPC_ApplyRoff`](../../references/OpenJK/codeJK2/game/NPC_move.cpp#L505).
- **NPC_reactions.cpp**. [`NPC_CheckAttacker`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L69), [`NPC_SetPainEvent`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L159), [`NPC_GetPainChance`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L176), [`NPC_ChoosePainAnimation`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L219), [`NPC_Pain`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L360), [`NPC_Touch`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L522), [`NPC_TempLookTarget`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L638), [`NPC_Respond`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L662), [`NPC_UseResponse`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L921), [`NPC_Use`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L976), [`NPC_CheckPlayerAim`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L1035), [`NPC_CheckAllClear`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L1053).
- **NPC_senses.cpp**. [`G_ClearLineOfSight`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L38), [`CanSee`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L73), [`InFront`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L108), [`InFOV`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L135), [`InFOV`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L155), [`InFOV`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L175), [`InVisrange`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L236), [`NPC_CheckVisibility`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L283), [`G_CheckSoundEvents`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L358), [`G_GetLightLevel`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L413), [`G_CheckSightEvents`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L429), [`G_CheckAlertEvents`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L498), [`NPC_CheckAlertEvents`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L552), [`G_CheckForDanger`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L557), [`NPC_CheckForDanger`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L588), [`AddSoundEvent`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L599), [`AddSightEvent`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L646), [`ClearPlayerAlertEvents`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L686), [`RemoveOldestAlert`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L720), [`G_ClearLOS`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L763), [`G_ClearLOS`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L791), [`G_ClearLOS`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L801), [`G_ClearLOS`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L821), [`G_ClearLOS`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L832), [`NPC_GetHFOVPercentage`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L848), [`NPC_GetVFOVPercentage`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L871), [`G_FindLocalInterestPoint`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L895), [`SP_target_interest`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L939).
- **NPC_sounds.cpp**. [`G_AddVoiceEvent`](../../references/OpenJK/codeJK2/game/NPC_sounds.cpp#L48), [`NPC_PlayConfusionSound`](../../references/OpenJK/codeJK2/game/NPC_sounds.cpp#L91).
- **NPC_spawn.cpp**. [`NPC_PainFunc`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L90), [`NPC_TouchFunc`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L179), [`NPC_SetMiscDefaultData`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L191), [`NPC_WeaponsForTeam`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L401), [`NPC_SetWeapons`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L624), [`NPC_SpawnEffect`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L686), [`NPC_SetFX_SpawnStates`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L712), [`NPC_Begin`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L771), [`New_NPC_t`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1073), [`NPC_DefaultScriptFlags`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1135), [`NPC_Spawn_Go`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1150), [`NPC_ShySpawn`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1448), [`NPC_Spawn`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1472), [`SP_NPC_spawner`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1562), [`SP_NPC_Kyle`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1722), [`SP_NPC_Lando`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1738), [`SP_NPC_Jan`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1752), [`SP_NPC_Luke`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1766), [`SP_NPC_MonMothma`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1782), [`SP_NPC_Tavion`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1796), [`SP_NPC_Reelo`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1812), [`SP_NPC_Galak`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1828), [`SP_NPC_Desann`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1850), [`SP_NPC_Bartender`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1866), [`SP_NPC_MorganKatarn`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1880), [`SP_NPC_Jedi`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1901), [`SP_NPC_Prisoner`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1940), [`SP_NPC_Rebel`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1964), [`SP_NPC_Stormtrooper`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1999), [`SP_NPC_StormtrooperOfficer`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2031), [`SP_NPC_Tie_Pilot`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2045), [`SP_NPC_Ugnaught`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2059), [`SP_NPC_Gran`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2087), [`SP_NPC_Rodian`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2124), [`SP_NPC_Weequay`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2148), [`SP_NPC_Trandoshan`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2179), [`SP_NPC_SwampTrooper`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2197), [`SP_NPC_Imperial`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2229), [`SP_NPC_ImpWorker`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2269), [`SP_NPC_BespinCop`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2297), [`SP_NPC_Reborn`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2331), [`SP_NPC_ShadowTrooper`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2368), [`SP_NPC_Monster_Murjj`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2398), [`SP_NPC_Monster_Swamp`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2412), [`SP_NPC_Monster_Howler`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2426), [`SP_NPC_MineMonster`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2440), [`SP_NPC_Monster_Claw`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2455), [`SP_NPC_Monster_Glider`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2469), [`SP_NPC_Monster_Flier2`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2483), [`SP_NPC_Monster_Lizard`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2497), [`SP_NPC_Monster_Fish`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2511), [`SP_NPC_Droid_Interrogator`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2529), [`SP_NPC_Droid_Probe`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2547), [`SP_NPC_Droid_Mark1`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2566), [`SP_NPC_Droid_Mark2`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2585), [`SP_NPC_Droid_ATST`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2601), [`SP_NPC_Droid_Remote`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2619), [`SP_NPC_Droid_Seeker`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2637), [`SP_NPC_Droid_Sentry`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2655), [`SP_NPC_Droid_Gonk`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2675), [`SP_NPC_Droid_Mouse`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2696), [`SP_NPC_Droid_R2D2`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2718), [`SP_NPC_Droid_R5D2`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2746), [`SP_NPC_Droid_Protocol`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2771), [`NPC_Spawn_f`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2792), [`NPC_Kill_f`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2920), [`NPC_PrintScore`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L3034), [`Svcmd_NPC_f`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L3045).
- **NPC_stats.cpp**. [`NPC_ReactionTime`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L104), [`G_ParseLiteral`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L113), [`TranslateTeamName`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L139), [`TranslateClassName`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L153), [`TranslateRankName`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L171), [`TranslateSaberColor`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L215), [`MoveTypeNameToEnum`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L282), [`SpewDebugStuffToFile`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L313), [`G_ParseAnimationFile`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L348), [`G_ParseAnimFileSet`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L467), [`G_LoadAnimFileSet`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L517), [`NPC_PrecacheAnimationCFG`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L556), [`NPC_PrecacheWeapons`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L672), [`NPC_Precache`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L706), [`NPC_BuildRandom`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L965), [`NPC_ParseParms`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L1061), [`NPC_LoadParms`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L2223).
- **NPC_utils.cpp**. [`CalcEntitySpot`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L49), [`NPC_UpdateAngles`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L209), [`NPC_AimWiggle`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L539), [`NPC_UpdateFiringAngles`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L560), [`NPC_UpdateShootAngles`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L760), [`SetTeamNumbers`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L838), [`G_ActivateBehavior`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L871), [`NPC_ValidEnemy`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L931), [`NPC_TargetVisible`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L990), [`NPC_FindNearestEnemy`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L1041), [`NPC_PickEnemyExt`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L1095), [`NPC_FindPlayer`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L1139), [`NPC_CheckPlayerDistance`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L1150), [`NPC_FindEnemy`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L1185), [`NPC_CheckEnemyExt`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L1235), [`NPC_FacePosition`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L1257), [`NPC_FaceEntity`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L1316), [`NPC_FaceEnemy`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L1332), [`NPC_CheckCanAttackExt`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L1349), [`NPC_ClearLookTarget`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L1372), [`NPC_SetLookTarget`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L1388), [`NPC_CheckLookTarget`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L1404), [`NPC_CheckCharmed`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L1438).
- **g_turret.cpp**. [`TurretPain`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L40), [`turret_die`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L59), [`turret_fire`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L122), [`turret_head_think`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L163), [`turret_aim`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L192), [`turret_turnoff`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L301), [`turret_find_enemies`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L321), [`turret_base_think`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L432), [`turret_base_use`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L527), [`SP_misc_turret`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L569), [`finish_spawning_turret`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L594), [`SP_misc_ns_turret`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L726), [`laser_arm_fire`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L742), [`laser_arm_use`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L791), [`laser_arm_start`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L874), [`SP_laser_arm`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L995), [`pas_use`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1008), [`pas_fire`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1027), [`pas_find_enemies`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1073), [`pas_adjust_enemy`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1178), [`pas_think`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1237), [`SP_PAS`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1397), [`place_portable_assault_sentry`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1481), [`ion_cannon_think`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1543), [`ion_cannon_die`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1592), [`ion_cannon_use`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1641), [`SP_misc_ion_cannon`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1677), [`spotlight_use`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1767), [`spotlight_think`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1783), [`spotlight_link`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1821), [`SP_misc_spotlight`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1863), [`panel_turret_shoot`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1916), [`misc_panel_turret_die`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1941), [`panel_turret_think`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1956), [`panel_turret_use`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L2059), [`SP_misc_panel_turret`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L2097).
- **g_nav.cpp**. [`NPC_Blocked`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L57), [`NPC_SetMoveGoal`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L101), [`NAV_HitNavGoal`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L156), [`NAV_ClearPathToPoint`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L211), [`NAV_FindClosestWaypointForEnt`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L341), [`NAV_FindClosestWaypointForPoint`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L347), [`NAV_FindClosestWaypointForPoint`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L373), [`NAV_ClearBlockedInfo`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L405), [`NAV_SetBlockedInfo`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L417), [`NAV_Steer`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L429), [`NAV_CheckAhead`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L482), [`NAV_TestBypass`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L540), [`NAV_Bypass`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L574), [`NAV_MoveBlocker`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L654), [`NAV_ResolveBlock`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L681), [`NAV_TrueCollision`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L700), [`NAV_StackedCanyon`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L743), [`NAV_ResolveEntityCollision`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L809), [`NAV_TestForBlocked`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L857), [`NAV_AvoidCollision`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L886), [`NAV_TestBestNode`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L951), [`NAV_GetNearestNode`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L1063), [`NAV_MicroError`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L1074), [`NAV_MoveToGoal`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L1093), [`waypoint_testDirection`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L1198), [`waypoint_getRadius`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L1228), [`SP_waypoint`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L1251), [`SP_waypoint_small`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L1297), [`SP_waypoint_navgoal`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L1354), [`SP_waypoint_navgoal_8`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L1391), [`SP_waypoint_navgoal_4`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L1427), [`SP_waypoint_navgoal_2`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L1463), [`SP_waypoint_navgoal_1`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L1499), [`Svcmd_Nav_f`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L1527), [`NAV_WaypointsTooFar`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L1626), [`NAV_StoreWaypoint`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L1669), [`NAV_GetStoredWaypoint`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L1706), [`NAV_CalculatePaths`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L1725), [`NAV_Shutdown`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L1831), [`NAV_ShowDebugInfo`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L1842), [`NAV_FindPlayerWaypoint`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L1894).
- **g_navnew.cpp**. [`NAV_CheckNodeFailedForEnt`](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L39), [`NPC_ClearBlocked`](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L56), [`NPC_SetBlocked`](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L65), [`NAVNEW_ClearPathBetweenPoints`](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L80), [`NAVNEW_PushBlocker`](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L106), [`NAVNEW_DanceWithBlocker`](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L200), [`NAVNEW_SidestepBlocker`](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L243), [`NAVNEW_Bypass`](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L368), [`NAVNEW_CheckDoubleBlock`](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L405), [`NAVNEW_ResolveEntityCollision`](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L420), [`NAVNEW_AvoidCollision`](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L462), [`NAVNEW_TestNodeConnectionBlocked`](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L540), [`NAVNEW_MoveToGoal`](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L594).
### JKX actors and helpers

- **AlertEvents.cpp**. [`RecordSightTurn`](../../src/game/jkx/ai/AlertEvents.cpp "RecordSightTurn"), [`SightTurn`](../../src/game/jkx/ai/AlertEvents.cpp "SightTurn"), [`ThrownSaberAlert`](../../src/game/jkx/ai/AlertEvents.cpp "ThrownSaberAlert"), [`RemoveExpired`](../../src/game/jkx/ai/AlertEvents.cpp "RemoveExpired"), [`PlayerFootstepAlert`](../../src/game/jkx/ai/AlertEvents.cpp "PlayerFootstepAlert"), [`AddAlertEvent`](../../src/game/jkx/ai/AlertEvents.cpp "AddAlertEvent"), [`CheckAlertEvents`](../../src/game/jkx/ai/AlertEvents.cpp "CheckAlertEvents"), [`ClearAlertEvents`](../../src/game/jkx/ai/AlertEvents.cpp "ClearAlertEvents"), [`SaveAlertEvents`](../../src/game/jkx/ai/AlertEvents.cpp "SaveAlertEvents"), [`RestoreAlertEvents`](../../src/game/jkx/ai/AlertEvents.cpp "RestoreAlertEvents").
- **CeilingTurret.cpp**. [`ResolveJoints`](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::ResolveJoints"), [`Spawn`](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::Spawn"), [`Save`](../../src/game/jkx/sp/ai/CeilingTurret.cpp), [`Restore`](../../src/game/jkx/sp/ai/CeilingTurret.cpp), [`ApplyBarrelPitch`](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::ApplyBarrelPitch"), [`PublishState`](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::PublishState"), [`SetTrackingSound`](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::SetTrackingSound"), [`EndTracking`](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::EndTracking"), [`Event_Toggle`](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::Event_Toggle"), [`Friendly`](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::Friendly"), [`CanSee`](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::CanSee"), [`FindEnemies`](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::FindEnemies"), [`GetMuzzle`](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::GetMuzzle"), [`Think`](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::Think"), [`Fire`](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::Fire"), [`Damage`](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::Damage"), [`ExplosionDamage`](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::ExplosionDamage"), [`Killed`](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::Killed").
- **GalakMech.cpp**. [`ShieldActive`](../../src/game/jkx/sp/ai/GalakMech.cpp "jkxGalakMech::ShieldActive"), [`Spawn`](../../src/game/jkx/sp/ai/GalakMech.cpp "jkxGalakMech::Spawn"), [`ResizeHull`](../../src/game/jkx/sp/ai/GalakMech.cpp "jkxGalakMech::ResizeHull"), [`Think`](../../src/game/jkx/sp/ai/GalakMech.cpp "jkxGalakMech::Think"), [`Damage`](../../src/game/jkx/sp/ai/GalakMech.cpp "jkxGalakMech::Damage"), [`AdjustHealthByDamage`](../../src/game/jkx/sp/ai/GalakMech.cpp "jkxGalakMech::AdjustHealthByDamage"), [`Save`](../../src/game/jkx/sp/ai/GalakMech.cpp "jkxGalakMech::Save"), [`Restore`](../../src/game/jkx/sp/ai/GalakMech.cpp "jkxGalakMech::Restore").
- **Gonk.cpp**. [`Spawn`](../../src/game/jkx/sp/ai/Gonk.cpp "jkxGonk::Spawn"), [`OnDeath`](../../src/game/jkx/sp/ai/Gonk.cpp), [`Event_Use`](../../src/game/jkx/sp/ai/Gonk.cpp "jkxGonk::Event_Use"), [`TransferCharge`](../../src/game/jkx/sp/ai/Gonk.cpp "jkxGonk::TransferCharge").
- **GroundDroid.cpp**. [`Damage`](../../src/game/jkx/ai/GroundDroid.cpp "jkxGroundDroid::Damage"), [`ActivatePainBehavior`](../../src/game/jkx/ai/GroundDroid.cpp "jkxGroundDroid::ActivatePainBehavior"), [`UsesDroidBehavior`](../../src/game/jkx/ai/GroundDroid.cpp "jkxGroundDroid::UsesDroidBehavior"), [`CheckActions`](../../src/game/jkx/ai/GroundDroid.cpp "jkxGroundDroid::CheckActions"), [`DirectionalTurnToward`](../../src/game/jkx/ai/GroundDroid.cpp "jkxGroundDroid::DirectionalTurnToward"), [`UpdateRunStatus`](../../src/game/jkx/ai/GroundDroid.cpp "jkxGroundDroid::UpdateRunStatus"), [`GroundSpeed`](../../src/game/jkx/ai/GroundDroid.cpp "jkxGroundDroid::GroundSpeed"), [`Think`](../../src/game/jkx/ai/GroundDroid.cpp "jkxGroundDroid::Think"), [`SetRemoteCommand`](../../src/game/jkx/ai/GroundDroid.cpp "jkxGroundDroid::SetRemoteCommand"), [`ClearRemoteCommand`](../../src/game/jkx/ai/GroundDroid.cpp "jkxGroundDroid::ClearRemoteCommand"), [`ThinkNPC`](../../src/game/jkx/ai/GroundDroid.cpp "jkxGroundDroid::ThinkNPC"), [`ApplyScriptMoveSpeed`](../../src/game/jkx/ai/GroundDroid.cpp "jkxGroundDroid::ApplyScriptMoveSpeed").
- **ImperialProbe.cpp**. [`Spawn`](../../src/game/jkx/ai/ImperialProbe.cpp "jkxImperialProbe::Spawn"), [`CheckActions`](../../src/game/jkx/ai/ImperialProbe.cpp), [`Damage`](../../src/game/jkx/ai/ImperialProbe.cpp "jkxImperialProbe::Damage"), [`Pain`](../../src/game/jkx/ai/ImperialProbe.cpp "jkxImperialProbe::Pain"), [`UpdateMotor`](../../src/game/jkx/ai/ImperialProbe.cpp "jkxImperialProbe::UpdateMotor"), [`Drift`](../../src/game/jkx/ai/ImperialProbe.cpp "jkxImperialProbe::Drift"), [`SetFlightClip`](../../src/game/jkx/ai/ImperialProbe.cpp "jkxImperialProbe::SetFlightClip"), [`ProbeFire`](../../src/game/jkx/ai/ImperialProbe.cpp "jkx::ProbeFire"), [`UsesProbeBehavior`](../../src/game/jkx/ai/ImperialProbe.cpp "jkxImperialProbe::UsesProbeBehavior"), [`Chatter`](../../src/game/jkx/ai/ImperialProbe.cpp), [`Hunt`](../../src/game/jkx/ai/ImperialProbe.cpp "jkxImperialProbe::Hunt"), [`AdjustFlySpeed`](../../src/game/jkx/ai/ImperialProbe.cpp "jkxImperialProbe::AdjustFlySpeed"), [`ThinkNPC`](../../src/game/jkx/ai/ImperialProbe.cpp "jkxImperialProbe::ThinkNPC"), [`OnDeath`](../../src/game/jkx/ai/ImperialProbe.cpp).
- **Interrogator.cpp**. [`Spawn`](../../src/game/jkx/ai/Interrogator.cpp "jkxInterrogator::Spawn"), [`CheckActions`](../../src/game/jkx/ai/Interrogator.cpp "jkxInterrogator::CheckActions"), [`OnEnemyChange`](../../src/game/jkx/ai/Interrogator.cpp), [`Hunt`](../../src/game/jkx/ai/Interrogator.cpp "jkxInterrogator::Hunt"), [`ThinkNPC`](../../src/game/jkx/ai/Interrogator.cpp "jkxInterrogator::ThinkNPC"), [`OnDeath`](../../src/game/jkx/ai/Interrogator.cpp).
- **MouseDroid.cpp**. [`State_StaticPose`](../../src/game/jkx/ai/MouseDroid.cpp "jkxMouseDroid::State_StaticPose"), [`Spawn`](../../src/game/jkx/ai/MouseDroid.cpp "jkxMouseDroid::Spawn"), [`Think`](../../src/game/jkx/ai/MouseDroid.cpp "jkxMouseDroid::Think"), [`Pain`](../../src/game/jkx/ai/MouseDroid.cpp "jkxMouseDroid::Pain"), [`Damage`](../../src/game/jkx/ai/MouseDroid.cpp "jkxMouseDroid::Damage"), [`ThinkNPC`](../../src/game/jkx/ai/MouseDroid.cpp "jkxMouseDroid::ThinkNPC"), [`Event_Touch`](../../src/game/jkx/ai/MouseDroid.cpp "jkxMouseDroid::Event_Touch"), [`OnDeath`](../../src/game/jkx/ai/MouseDroid.cpp "jkxMouseDroid::OnDeath").
- **MouseSpawner.cpp**. [`Spawn`](../../src/game/jkx/sp/ai/MouseSpawner.cpp "jkxMouseSpawner::Spawn"), [`Save`](../../src/game/jkx/sp/ai/MouseSpawner.cpp "jkxMouseSpawner::Save"), [`Restore`](../../src/game/jkx/sp/ai/MouseSpawner.cpp "jkxMouseSpawner::Restore"), [`Event_Activate`](../../src/game/jkx/sp/ai/MouseSpawner.cpp "jkxMouseSpawner::Event_Activate").
- **NPC.cpp**. [`PlayNumberedVoice`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::PlayNumberedVoice"), [`RespondToMindTrick`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::RespondToMindTrick"), [`Charm`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Charm"), [`RestoreCharm`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::RestoreCharm"), [`Killed`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Killed"), [`Spawn`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Spawn"), [`Event_PostSpawn`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_PostSpawn"), [`InitAllyBehavior`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::InitAllyBehavior"), [`SetNoClipOrder`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::SetNoClipOrder"), [`CustomMove`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::CustomMove"), [`CinematicOrder`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::CinematicOrder"), [`DirectionalTurnToward`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::DirectionalTurnToward"), [`ApplyScriptMoveSpeed`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ApplyScriptMoveSpeed"), [`AdvanceFightOrder`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::AdvanceFightOrder"), [`WaitingForOrder`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::WaitingForOrder"), [`Event_CheckRemoval`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_CheckRemoval"), [`UnderPlayerCrosshair`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::UnderPlayerCrosshair"), [`ForcedMarch`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ForcedMarch"), [`CanMove`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::CanMove"), [`UpdateRunStatus`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::UpdateRunStatus"), [`State_Legs_MarchHold`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::State_Legs_MarchHold"), [`State_Torso_ForcedMarch`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::State_Torso_ForcedMarch"), [`ScriptJumpVelocity`](../../src/game/jkx/ai/NPC.cpp "ScriptJumpVelocity"), [`State_HeldPose`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::State_HeldPose"), [`JumpClip`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::JumpClip"), [`ClearJumpOrder`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ClearJumpOrder"), [`UpdateJumpOrder`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::UpdateJumpOrder"), [`BeginControl`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::BeginControl"), [`EndControl`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::EndControl"), [`ControlCommand`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ControlCommand"), [`Think`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Think"), [`DoDormantTests`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::DoDormantTests"), [`ThinkNPC`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ThinkNPC"), [`CheckSurrender`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::CheckSurrender"), [`UpdateFleeOrder`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::UpdateFleeOrder"), [`Surrender`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Surrender"), [`State_Torso_Surrender`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::State_Torso_Surrender"), [`State_DefaultCombat`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::State_DefaultCombat"), [`State_WaitOrder`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::State_WaitOrder"), [`ReleaseGuardPose`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ReleaseGuardPose"), [`EndSearch`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::EndSearch"), [`UpdateWaypointOrder`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::UpdateWaypointOrder"), [`BindVoiceProfile`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::BindVoiceProfile"), [`PlayCombatVoice`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::PlayCombatVoice"), [`UpdateFace`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::UpdateFace"), [`IsHoldingPosition`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::IsHoldingPosition"), [`CinematicOwnsBehavior`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::CinematicOwnsBehavior"), [`LeaderOwnsMovement`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::LeaderOwnsMovement"), [`WatchHeadPoint`](../../src/game/jkx/ai/NPC.cpp "WatchHeadPoint"), [`GetWatchPoint`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::GetWatchPoint"), [`NearestVisibleEnemy`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::NearestVisibleEnemy"), [`RecordPlayerOpponent`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::RecordPlayerOpponent"), [`PlayerOpponent`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::PlayerOpponent"), [`LeaderOpponent`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::LeaderOpponent"), [`HostileEnemy`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::HostileEnemy"), [`FollowDistance`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::FollowDistance"), [`ProbeGroundMove`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ProbeGroundMove"), [`BackAwayFromLeader`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::BackAwayFromLeader"), [`SharesPVS`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::SharesPVS"), [`TraceFollowLine`](../../src/game/jkx/ai/NPC.cpp "TraceFollowLine"), [`SightBinding`](../../src/game/jkx/ai/NPC.cpp "SightBinding"), [`SampleSightPose`](../../src/game/jkx/ai/NPC.cpp "SampleSightPose"), [`ReadSightPose`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ReadSightPose"), [`ActorHeadSpot`](../../src/game/jkx/ai/NPC.cpp "jk2::ActorHeadSpot"), [`ActorSightPoints`](../../src/game/jkx/ai/NPC.cpp "ActorSightPoints"), [`ActorSightPose`](../../src/game/jkx/ai/NPC.cpp "jk2::ActorSightPose"), [`ActorInFOV`](../../src/game/jkx/ai/NPC.cpp "jk2::ActorInFOV"), [`CheckLeaderVisibility`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::CheckLeaderVisibility"), [`CanShootAt`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::CanShootAt"), [`LeaderVisibleForFollow`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::LeaderVisibleForFollow"), [`ShouldCloseOnLeader`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ShouldCloseOnLeader"), [`FollowingLeader`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::FollowingLeader"), [`UsesDefaultBehavior`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::UsesDefaultBehavior"), [`DefaultLeaderIdle`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::DefaultLeaderIdle"), [`FilterTactical`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::FilterTactical"), [`AlertOpponent`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::AlertOpponent"), [`DecisionDelay`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::DecisionDelay"), [`NoticeEnemy`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::NoticeEnemy"), [`CheckEnemyStealth`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::CheckEnemyStealth"), [`CheckPlayerTeamStealth`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::CheckPlayerTeamStealth"), [`CheckForEnemy`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::CheckForEnemy"), [`RangedChaseEnabled`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::RangedChaseEnabled"), [`Event_HoldAnim`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_HoldAnim"), [`Event_HoldUpperAnim`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_HoldUpperAnim"), [`HoldAnimation`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::HoldAnimation"), [`Event_PlayBodyAnim`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_PlayBodyAnim"), [`Event_PlayUpperAnim`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_PlayUpperAnim"), [`PlayAnimation`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::PlayAnimation"), [`FindActorTarget`](../../src/game/jkx/ai/NPC.cpp "FindActorTarget"), [`Event_LookTarget`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_LookTarget"), [`Event_CaptureGoal`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_CaptureGoal"), [`Event_WatchTarget`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_WatchTarget"), [`Event_ViewTarget`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_ViewTarget"), [`Event_SetNamedLeader`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_SetNamedLeader"), [`Event_SetUseScript`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_SetUseScript"), [`Event_SetNamedEnemy`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_SetNamedEnemy"), [`SetActorWidth`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::SetActorWidth"), [`ClearWaypointOrder`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ClearWaypointOrder"), [`SearchStart`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::SearchStart"), [`SetBehaviorOrder`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::SetBehaviorOrder"), [`ClassifyPainSource`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ClassifyPainSource"), [`ActivatePainBehavior`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ActivatePainBehavior"), [`ActivateBehaviorSlot`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ActivateBehaviorSlot"), [`UsesDefaultSleep`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::UsesDefaultSleep"), [`Event_SetActor`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_SetActor"), [`FindNavGoal`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::FindNavGoal"), [`ReachedGoal`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ReachedGoal"), [`NavGoalOverlapsAt`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::NavGoalOverlapsAt"), [`NavGoalOverlapDestination`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::NavGoalOverlapDestination"), [`VerticalLift`](../../src/game/jkx/ai/NPC.cpp "VerticalLift"), [`IsMovingLift`](../../src/game/jkx/ai/NPC.cpp "IsMovingLift"), [`DoorHasApproachTrigger`](../../src/game/jkx/ai/NPC.cpp "DoorHasApproachTrigger"), [`DirectNavGoalDestination`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::DirectNavGoalDestination"), [`IsNavPlatform`](../../src/game/jkx/ai/NPC.cpp "IsNavPlatform"), [`Event_StartNavGoal`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_StartNavGoal"), [`Event_NavGoalStatus`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_NavGoalStatus"), [`StartFallbackMove`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::StartFallbackMove"), [`CrouchPose`](../../src/game/jkx/ai/NPC.cpp "jk2::CrouchPose"), [`InKnockdown`](../../src/game/jkx/ai/NPC.cpp "jk2::InKnockdown"), [`EquipBlaster`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::EquipBlaster"), [`CanRecoverWeapon`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::CanRecoverWeapon"), [`TraceMovementHull`](../../src/game/jkx/ai/NPC.cpp "jk2::TraceMovementHull"), [`RecoverableWeapon`](../../src/game/jkx/ai/NPC.cpp "RecoverableWeapon"), [`UpdateWeaponGoal`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::UpdateWeaponGoal"), [`TouchDroppedWeapons`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::TouchDroppedWeapons"), [`Disarm`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Disarm"), [`ApplySaberShoveDelta`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ApplySaberShoveDelta").
- **NPC_Weapon.cpp**. [`OnEnemyChange`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::OnEnemyChange"), [`UpdateFollowerAim`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::UpdateFollowerAim"), [`GetFollowerAim`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::GetFollowerAim"), [`UsesAlternateFire`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::UsesAlternateFire"), [`SetAlternateFire`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::SetAlternateFire"), [`Attack`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::Attack"), [`AttackRanged`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::AttackRanged"), [`EnsureWeaponAttachment`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::EnsureWeaponAttachment"), [`UpdateWeaponPresentation`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::UpdateWeaponPresentation"), [`HasRifleShot`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::HasRifleShot"), [`GetAttachedMuzzle`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::GetAttachedMuzzle"), [`Event_Attack`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::Event_Attack"), [`CancelScriptedShots`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::CancelScriptedShots"), [`CancelWeaponCharge`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::CancelWeaponCharge"), [`Event_WeaponChargeFire`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::Event_WeaponChargeFire"), [`Event_ScriptedE11Shot`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::Event_ScriptedE11Shot"), [`Event_CombatE11Shot`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::Event_CombatE11Shot"), [`CanAimInfantryWeapon`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::CanAimInfantryWeapon"), [`InInfantryFiringCone`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::InInfantryFiringCone"), [`EnemyInSaberDuel`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::EnemyInSaberDuel"), [`InfantryMuzzle`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::InfantryMuzzle"), [`InfantryShotAvailable`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::InfantryShotAvailable"), [`RequestCoverFire`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::RequestCoverFire"), [`CheckAction_RangedAttack`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::CheckAction_RangedAttack"), [`ClearWeaponPresentation`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::ClearWeaponPresentation"), [`RangedWeaponDistance`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::RangedWeaponDistance"), [`UpdateAdvanceFight`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::UpdateAdvanceFight"), [`UpdateCinematicFire`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::UpdateCinematicFire"), [`UpdateNavGoalCombat`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::UpdateNavGoalCombat"), [`CheckActions`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::CheckActions"), [`PerformAction`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::PerformAction"), [`OnStopAction`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::OnStopAction").
- **PortableSentry.cpp**. [`Place`](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::Place"), [`Spawn`](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::Spawn"), [`KnockDown`](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::KnockDown"), [`ReadMuzzle`](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::ReadMuzzle"), [`Visible`](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::Visible"), [`FindEnemy`](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::FindEnemy"), [`Fire`](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::Fire"), [`Track`](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::Track"), [`Think`](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::Think"), [`Save`](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::Save"), [`Restore`](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::Restore").
- **Sentry.cpp**. [`ResolveMuzzles`](../../src/game/jkx/ai/Sentry.cpp "jkxSentry::ResolveMuzzles"), [`Spawn`](../../src/game/jkx/ai/Sentry.cpp "jkxSentry::Spawn"), [`Save`](../../src/game/jkx/ai/Sentry.cpp "jkxSentry::Save"), [`Restore`](../../src/game/jkx/ai/Sentry.cpp "jkxSentry::Restore"), [`PlayClip`](../../src/game/jkx/ai/Sentry.cpp "jkxSentry::PlayClip"), [`SetPhase`](../../src/game/jkx/ai/Sentry.cpp "jkxSentry::SetPhase"), [`Fire`](../../src/game/jkx/ai/Sentry.cpp "jkxSentry::Fire"), [`ThinkNPC`](../../src/game/jkx/ai/Sentry.cpp "jkxSentry::ThinkNPC"), [`Damage`](../../src/game/jkx/ai/Sentry.cpp "jkxSentry::Damage"), [`OnDeath`](../../src/game/jkx/ai/Sentry.cpp).
- **SightGrid.cpp**. [`LoadGrid`](../../src/game/jkx/ai/SightGrid.cpp "LoadGrid"), [`ClearSightGrid`](../../src/game/jkx/ai/SightGrid.cpp "ClearSightGrid"), [`DirectedLightLevel`](../../src/game/jkx/ai/SightGrid.cpp "DirectedLightLevel").
- **Squad.cpp**. [`Resolve`](../../src/game/jkx/ai/Squad.cpp "Resolve"), [`Eligible`](../../src/game/jkx/ai/Squad.cpp "Eligible"), [`Refresh`](../../src/game/jkx/ai/Squad.cpp "Refresh"), [`CurrentSquadSize`](../../src/game/jkx/ai/Squad.cpp "CurrentSquadSize"), [`CombatSquad`](../../src/game/jkx/ai/Squad.cpp "CombatSquad"), [`ClearSquads`](../../src/game/jkx/ai/Squad.cpp "ClearSquads"), [`SaveSquads`](../../src/game/jkx/ai/Squad.cpp "SaveSquads"), [`RestoreSquads`](../../src/game/jkx/ai/Squad.cpp "RestoreSquads"), [`Commander`](../../src/game/jkx/ai/Squad.cpp "jkxNPC::Commander"), [`CanAcceptSquadGoal`](../../src/game/jkx/ai/Squad.cpp "jkxNPC::CanAcceptSquadGoal"), [`StartLostEnemySearch`](../../src/game/jkx/ai/Squad.cpp "jkxNPC::StartLostEnemySearch"), [`TransferMoveGoal`](../../src/game/jkx/ai/Squad.cpp "jkxNPC::TransferMoveGoal"), [`EvaluateCombatPoint`](../../src/game/jkx/ai/Squad.cpp "jkxNPC::EvaluateCombatPoint"), [`RouteToFreePoint`](../../src/game/jkx/ai/Squad.cpp "jkxNPC::RouteToFreePoint"), [`MoveToRetreatPoint`](../../src/game/jkx/ai/Squad.cpp "jkxNPC::MoveToRetreatPoint"), [`FindCombatPoint`](../../src/game/jkx/ai/Squad.cpp "jkxNPC::FindCombatPoint"), [`AssignManeuver`](../../src/game/jkx/ai/Squad.cpp "jkxNPC::AssignManeuver"), [`CheckScoutArrival`](../../src/game/jkx/ai/Squad.cpp "jkxNPC::CheckScoutArrival"), [`UpdateInfantryCombat`](../../src/game/jkx/ai/Squad.cpp "jkxNPC::UpdateInfantryCombat").
- **Stormtrooper.cpp**. [`OfficerPatrolPose`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::OfficerPatrolPose"), [`State_PatrolTorso`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::State_PatrolTorso"), [`State_PatrolLegs`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::State_PatrolLegs"), [`UpdateWeaponPresentation`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::UpdateWeaponPresentation"), [`Pain`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::Pain"), [`CheckActions`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::CheckActions"), [`CheckAction_RangedAttack`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::CheckAction_RangedAttack"), [`InvestigationDestination`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::InvestigationDestination"), [`InvestigateEvent`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::InvestigateEvent"), [`UsesDefaultSleep`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::UsesDefaultSleep"), [`CheckForEnemy`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::CheckForEnemy"), [`GetWatchPoint`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::GetWatchPoint"), [`UpdateRunStatus`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::UpdateRunStatus"), [`CanLookAround`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::CanLookAround"), [`UpdatePatrolLook`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::UpdatePatrolLook"), [`Investigate`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::Investigate"), [`CheckSurrender`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::CheckSurrender"), [`State_Trooper`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::State_Trooper").
- **Waypoints.cpp**. [`ReadGraph`](../../src/game/jkx/ai/Waypoints.cpp "waypointGraph_t::ReadGraph"), [`Valid`](../../src/game/jkx/ai/Waypoints.cpp "Valid"), [`ClearPath`](../../src/game/jkx/ai/Waypoints.cpp "ClearPath"), [`ClearWaypoints`](../../src/game/jkx/ai/Waypoints.cpp "ClearWaypoints"), [`WaypointPosition`](../../src/game/jkx/ai/Waypoints.cpp "WaypointPosition"), [`FleeWaypointEdge`](../../src/game/jkx/ai/Waypoints.cpp "FleeWaypointEdge"), [`WaypointPathCost`](../../src/game/jkx/ai/Waypoints.cpp "WaypointPathCost"), [`RandomWaypointEdge`](../../src/game/jkx/ai/Waypoints.cpp "RandomWaypointEdge"), [`NearestWaypoint`](../../src/game/jkx/ai/Waypoints.cpp "NearestWaypoint").
- **StormtrooperTactics.h**. [`SleepShuffle`](../../src/game/jkx/ai/StormtrooperTactics.h "SleepShuffle"), [`RateTrooperSight`](../../src/game/jkx/ai/StormtrooperTactics.h "RateTrooperSight"), [`InTrooperFiringCone`](../../src/game/jkx/ai/StormtrooperTactics.h "InTrooperFiringCone"), [`ResolveBlockedShot`](../../src/game/jkx/ai/StormtrooperTactics.h "ResolveBlockedShot").
- **SquadTactics.h**. [`CanYieldWeapon`](../../src/game/jkx/ai/SquadTactics.h "CanYieldWeapon"), [`SurrenderToOpponent`](../../src/game/jkx/ai/SquadTactics.h "SurrenderToOpponent"), [`CoverFireRecent`](../../src/game/jkx/ai/SquadTactics.h "CoverFireRecent"), [`CoverFireImpact`](../../src/game/jkx/ai/SquadTactics.h "CoverFireImpact"), [`SquadEnemyContact`](../../src/game/jkx/ai/SquadTactics.h "SquadEnemyContact"), [`AllowsSquadWeapon`](../../src/game/jkx/ai/SquadTactics.h "AllowsSquadWeapon"), [`UnderFirePointFlags`](../../src/game/jkx/ai/SquadTactics.h "UnderFirePointFlags"), [`RetreatPointPass`](../../src/game/jkx/ai/SquadTactics.h "RetreatPointPass"), [`EnemyMorale`](../../src/game/jkx/ai/SquadTactics.h "EnemyMorale"), [`SquadPointFlags`](../../src/game/jkx/ai/SquadTactics.h "SquadPointFlags"), [`RelaxPointFlags`](../../src/game/jkx/ai/SquadTactics.h "RelaxPointFlags").
- **NPCPain.h**. [`NPCPainChance`](../../src/game/jkx/ai/NPCPain.h "NPCPainChance").
- **ProbeFlight.h**. [`ProbeDecay`](../../src/game/jkx/ai/ProbeFlight.h "ProbeDecay"), [`ProbeCombatHeight`](../../src/game/jkx/ai/ProbeFlight.h "ProbeCombatHeight"), [`ProbeRouteHeight`](../../src/game/jkx/ai/ProbeFlight.h "ProbeRouteHeight"), [`ProbeCanStrafe`](../../src/game/jkx/ai/ProbeFlight.h "ProbeCanStrafe"), [`ProbeAdvances`](../../src/game/jkx/ai/ProbeFlight.h "ProbeAdvances"), [`ProbeDrops`](../../src/game/jkx/ai/ProbeFlight.h "ProbeDrops"), [`ProbeMayShoot`](../../src/game/jkx/ai/ProbeFlight.h "ProbeMayShoot"), [`ProbeDelayMinimum`](../../src/game/jkx/ai/ProbeFlight.h "ProbeDelayMinimum"), [`ProbeDelayMaximum`](../../src/game/jkx/ai/ProbeFlight.h "ProbeDelayMaximum").

## Weapon spine ownership

[`idAI::UpdateAimSpine`](../../src/game/jkx/ai/NPC_Weapon.cpp "idAI::UpdateAimSpine") runs before the SDK animation controller and immediately before the NPC fire sample. Keep the idAI entry for actors using the SDK controller directly. The JK2 world check gates activation. A previous weapon_spine_applied flag still permits cleanup after the active conditions fail. Torso clip numbers are animator-local. World target direction becomes a body-relative angle before the Motion joint correction. An invalid joint releases prior overrides. The move to NPC_Weapon.cpp preserves both calls and the statement order. This is a source comparison, with live rifle alignment still unmeasured.

## Officer order evidence

The shuttle officer acquired Jan at 5600 ms. At 6592 the trace records the officer reserving point 1478, receiving ST_ORDER with a positive reservation and moving to position against Jan. Later testMissionAI samples confirm goal 1478. Commander selects a member from the group and calls AssignManeuver on it. The recipient need not emit a periodic ST_SQUAD at assignment. The old fixture rejected this trace. The revised check requires the reservation, order, same-tick movement and subsequent observed goal, or a full squad snapshot followed by the observed goal. Changing the actor, tick, enemy, reservation or observed goal invalidates the assignment. No AI changes.

## Additional responsibility checks

These are source comparisons. An entry naming a native service identifies where execution occurs. It does not qualify every caller or asset.

| ID | Outcast | JKX or SDK | Decision and limits |
|---|---|---|---|
| NX01 | [`NPC_FindCombatPoint`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2490), [`NPC_ReserveCombatPoint`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2748) | [`rvAASTacticalSensorLocal::Search`](../../src/game/ai/AAS_tactical.cpp "rvAASTacticalSensorLocal::Search"), [`idAI::EvaluateCombatPoint`](../../src/game/ai/AI_Move.cpp "idAI::EvaluateCombatPoint") | Partial. cover_nearest promotes a valid cover feature after native filtering. Use route distance when available. Reservation identity is an entity spawn ID, distinct from feature order or authored point number. |
| NX02 | [`NAVNEW_SidestepBlocker`](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L243), [`CNavigator::RouteBlocked`](../../references/OpenJK/codeJK2/game/g_navigator.cpp#L2130) | [`GetObstacles`](../../src/game/ai/AI_pathing.cpp "GetObstacles"), [`FindOptimalPath`](../../src/game/ai/AI_pathing.cpp "FindOptimalPath"), [`idAI::GetDebugInfo`](../../src/game/ai/AI_Debug.cpp "idAI::GetDebugInfo") | Native avoidance. AAS supplies the route and obstacle paths steer around blockers. The debug goal, seek position and slide contact are independent observations. A slide contact alone cannot establish route failure. |
| NX03 | [`NPC_CheckAttack`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2086), [`UpdateGoal`](../../references/OpenJK/codeJK2/game/NPC_goal.cpp#L266) | [`idAI::CheckActions`](../../src/game/ai/AI_Actions.cpp "idAI::CheckActions"), [`idAI::TryAction`](../../src/game/ai/AI_Actions.cpp "idAI::TryAction"), [`idAI::AllowNavGoalCombat`](../../src/game/ai/AI_States.cpp "idAI::AllowNavGoalCombat"), [`idAI::UpdateNavGoalCombat`](../../src/game/ai/AI_States.cpp "idAI::UpdateNavGoalCombat") | The scripted navigation decision governs whether to mix fire with movement. The hold-position rule can choose ranged fire. A nonnegative readyTime replaces the ordinary action timer check. A forced action has separate simple-think and enemy checks. |
| NX04 | [`AI_GroupUpdateSquadstates`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L689) | [`rvAIManager::SaveThinkOrder`](../../src/game/ai/AI_Manager.cpp "rvAIManager::SaveThinkOrder"), [`rvAIManager::RestoreThinkOrder`](../../src/game/ai/AI_Manager.cpp "rvAIManager::RestoreThinkOrder"), [`jkxNPC::Commander`](../../src/game/jkx/ai/Squad.cpp "jkxNPC::Commander") | Q4 preserves actor scheduling. Squad decision ownership remains in JKX. Restoring processing order cannot by itself restore an enemy, commander or reservation. |

The inherited [idAI event table](../../src/game/ai/AI_events.cpp) routes to [`idAI::Event_Attack`](../../src/game/ai/AI_events.cpp "idAI::Event_Attack"). Relative to 9453fe45b this file changes only an include and whitespace. The [NPC registration](../../src/game/jkx/ai/NPC.cpp) selects [`jkxNPC::Event_Attack`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::Event_Attack") for Outcast actors. This is a separate dispatch owner even when both script callers use the same event name.

## Academy comparison

Outcast [`NPC_RunBehavior`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1622) and Academy [`NPC_RunBehavior`](../../references/OpenJK/code/game/NPC.cpp#L1856). Specialized dispatch. Academy adds NPC classes that the Outcast roster cannot identify. Source review only.

### Academy navigation · 2026-12-12

The compiled Yavin1 AAS32 graph contains 16,519 reachable areas and 151,429 links. Area 10 has **565** outgoing links. A stock-width cache stopped map initialization there with `i >= MAX_REACH_PER_AREA`. [The routing cache](../../src/game/ai/AAS_routing.cpp) and [the transient reach number](../../src/aas/AASFile.h) now store 16-bit local ordinals and counts. The loader entered the map and spawned the player with the same graph. The AAS text representation and signed area IDs are unchanged. This does not resolve Yavin1b's separate global area limit. Path selection across all 565 exits remains unmeasured.

### Shared alerts and squad contact · 2026-12-12

[Outcast senses](../../references/OpenJK/codeJK2/game/NPC_senses.cpp) and [Academy senses](../../references/OpenJK/code/game/NPC_senses.cpp) scan sound and sight independently. Ordinary listeners share the JKX alert pool, LOS/FOV queries and tie handling. Academy's ground-only sound query is a separate unresolved capability. Native alert persistence and the 200 ms retention window are unchanged.

[Outcast commander](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp) and [Academy commander](../../references/OpenJK/code/game/AI_Stormtrooper.cpp) both dissolve after 180 seconds. The Academy executable condition uses seven seconds to start scouting despite the comment saying ten. Outcast uses ten and checks the five-second clear-shot timer. [JKX](../../src/game/jkx/ai/Squad.cpp) selects the scout delay using the member's title. Native policy checks passed at equality and one millisecond later for both titles. Staged Outcast generator crossing spawned six, four received orders, three fired. Academy squad gameplay is unverified.

### Yavin dependency audit · 2026-12-12

Rosh has two cinematic instances in yavin1, distinct from yavin1b source 616 with roshSpawn and rosh_died. Never identify the follower by model alone. Two Howler spawners reference a script absent from the archives. [Source evidence](jkx-sp-sourcemap.md#academy-mission-dependencies). Runtime pending.

### Academy player alias

`FindActorTarget` now selects the same authored player alias as AFFECT. The mixed runtime fixture assigned the Academy player to a resident NPC via setNamedLeader and then cleared it. This verifies target lookup. Rosh's spawn script still needs Academy pistol equipment, impact immunity and pull rank.

Academy `SP_NPC_Rosh_Penin` flags 2 selects `rosh_penin_noforce` (CLASS_REBEL). Yavin1b #616 uses `jkxCinematicSpawner` combat-on-start → `jkxNPC`, with separate spawn and death functions. `SET_WEAPON WP_BLASTER_PISTOL` selects the Academy world attachment and shared single pistol path, `SET_NO_IMPACT_DAMAGE` gates fatal falls. Ranged damage, other impact sources, and Force pull use are unverified. Flags 32 cinematic instances remain separate dependencies.

Native skeletal adapter — `CompatibleAnimationBank` compares names, parents, bind and inverse bind before importing a level-specific named clip. `companion-clips` also validates the final MD5 hierarchy against the actual mesh. Rosh uses Yavin1b BOTH_CIN_46, frames 10947–10992 at 20 Hz. Standard walk/run poses remain available alongside locomotion aliases.

Yavin1b scripted crossing uses native `TFL_WALKOFFLEDGE` for an impact-immune NAVGOAL owner. The baked route requires a 34-unit descent. This is a Q4 navigation policy, not an assertion that ICARUS impact immunity itself requests a walk. Autonomous movement masks stay unchanged.

**2026-12-12 · Alert voice selection.** Both retail `NPC_AddVoiceEvent` implementations suppress `EV_GIVEUP1` through `EV_SUSPICIOUS5` under `SCF_NO_ALERT_TALK`. JKX checks the semantic cue before dispatch in the direct and numbered NPC voice paths. The flag is independent of combat chatter and lives with actor spawn state. Source matched, audible behavior unverified.

**2026-12-12 · Facial channels.** Academy cinematic models and playable Rosh bind the existing face hierarchy exclusively to the head channel. Four talk poses and FACE_DEAD resolve through the humanoid library. Generated declarations confirmed for 6 principal roles, 12 student variants and playable Rosh.

NPC_Tavion_New selects tavion_scepter for flag 1. Academy NPC_spawn.cpp attaches WP_SCEPTER to the left hand. The cinematic double uses the Q4 actor attachment with lhang_tag_bone. This does not implement a playable scepter.

Yavin runtime (2026-12-12). Nonzero talk states and changing jaw transforms were logged on the pilot, seated Jaden and Rosh, Luke, hallway Alora and playable Rosh. intro2 offset 1520 uses the hallway actor for offscreen global voices. It waits for the animation signal before BOTH_CIN_19 at offset 2825. The log shows idle during the earlier cue and BOTH_CIN_19 on both channels at about 69.5 s. The separate datapad actor receives BOTH_CIN_5. Kejim Jan and Kyle still animate during dialogue.

Transport follow-up (2026-12-12). Academy NPC_Begin calls G_CheckInSolid unless SFB_STARTINSOLID (128) is set. The cinematic spawner now traces the upper hull from source_origin down to the requested Q4 foot position before creating the actor. Source entities 107 and 108 opt in. The pilot and student variants retain their explicit exemption.

G_TouchTriggersLerped runs even with stationary Academy actors. Passive cinematic Academy cast now submit native idDoor touches while holding position. This restores the nearby student's effect on the cabin without firing unrelated triggers.

## Four-way source candidates

Generate the [local source and ownership tables](jkx-sourcemap.md#reproduction) for this subsystem. Name matches require semantic review.

Academy humanoids terminate at ltalus and rtalus. The native walk solver samples those joints on rigs without toe joints after validating hip, knee and ankle ancestry. Cinematic roles keep authored leg motion.

### Academy humanoid skeleton qualification

Rosh and Academy Reborn request native terrain placement through the same validated walk_ik declaration used by playable Jaden. Cinematic NPCs retain scripted movement. The staged fixture compares joint names and parents for 33 roles, 25 meshes and 1,393 distinct MD5 animation files including 1,417 library aliases. This establishes skeletal compatibility only. Ragdoll definitions remain absent.

[Academy movement](jkx-player-source-inventory.md#academy-movement) is scoped to human player commands. NPC rank, script flags, and live-enemy exceptions in PM_TryRoll remain separate decisions. The title-switch regression exercised an Academy resident and an Outcast visitor in one Yavin1b session. This does not qualify Jan’s entire route.

[Academy arsenal baseline](jkx-weapon-source-inventory.md#academy-arsenal-baseline). Academy attack selection and execution are separate. A scripted attack can exercise the weapon without establishing species AI parity.

NPC_Weapon passes the firing actor to Profile, including the baton cooldown. Runtime NPC shot and equipment qualification remains open.

## N03 companion dispatch review - 2026-12-14

| Owner | Decision and inputs | Baseline |
|---|---|---|
| [JK2SP](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L543) | Follow radius in world units defaults to 96. Back away at half, close above 0.83 or on lost visibility, run at 1.33. Store the selected alert ID before checking hostility. | Jan uses JKX decisions and Q4 movement. |
| [JK3SP](../../references/OpenJK/code/game/NPC_behavior.cpp#L550) | Validate leader, reject full-body attacks, update opponent, attack or look, then steer. Enemy reconsideration uses absolute game milliseconds. The follower does not write lastAlertID. | Rosh inherits the Outcast distances and alert writes at baseline. |
| [Academy steering](../../references/OpenJK/code/game/g_navigator.cpp#L4524) | Grounded leader only. Evade inside 65, stop inside authored radius or 110, pursue directly when safe, otherwise route or stop. | Native Q4 hulls and AAS provide execution. |
| JK2MP / [JK3MP](../../references/OpenJK/codemp/game/NPC_behavior.c#L542) | Outcast bots have no SP leader dispatch. Academy MP uses the older proportional distances and records alert IDs. | Excluded / unresolved respectively. |

N01 dispatch and N02 orders retain script ownership. N09 ranks alert events independently of the consuming behavior. A weapon assignment can change after spawn, including Rosh's scripted Bryar. This comparison gives no runtime credit.

N03 structural extraction. FollowLeaderUpdateEnemy retains the 100 ms scan gate and original random draws. Q4 start, continuation and tactical selection share FollowBackupDistance. RunToLeader preserves the original gait check. AcademyBehavior resolves the actor variant, independent of the map.

N09 / N03 alert consumption. Academy default and follow inspect repeated alerts without recording the ID. Outcast follow still records before the shared live hostile actor check. Suspicious follower and discovered default thresholds remain distinct. The native fixture checks repeat and write decisions, not delivery through the sound system.

N03 companion navigation, 2026-12-18. [MoveToEntity](../../src/game/ai/AI_Move.cpp "idAI::MoveToEntity") and [GetMovePos](../../src/game/ai/AI_Move.cpp "idAI::GetMovePos") prefer ordinary Q4 walking routes. For an unscripted leader goal only, [FollowStepPath](../../src/game/ai/AI_Move.cpp "FollowStepPath") checks the fallback route for at most 128 links. Each ledge must descend by at most the actor's step height and span no more than that distance horizontally. Longer fallback routes and unsafe drops are rejected. [ApplyScriptMoveSpeed](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ApplyScriptMoveSpeed") also follows the steering vector when a reassigned leader starts a default follow move during temporary guard. This preserves the order while turning.

Staged Vulkan evidence. In the Yavin1b bridge quicksave the authored ramp starts 16 units below the deck. Rosh previously stayed at Z 424.25 as separation reached 404.5. After 1.8 seconds of backward player input he crossed to Z 384.25 and settled within 128 units. On Kejim Post, `kejim_npc_runtime.py --escort` reproduced Jan turning off the platform on reassignment before the steering correction. Afterward she approached, waited and resumed following. During six seconds with Kyle hovering over the ravine, all twelve samples placed Jan at Z -63.75 with 100 health. She moved 194 units when he returned. These checks cover those two approaches only.

Shared scripted navigation, 2026-12-18. See [mission navigation](jkx-mission-source-inventory.md#mission-navigation) for the delayed Academy landing. Jan's Kejim escort check passed the ravine, wait and follow changes. The separate lift check observed arrival at leave_lift and LANDING_REACHED 1, but failed its requirement for ground=q3_door_384 at the instant of assignment. Ground was none at (705.05 -735.23 -640.57), also recorded at that position in the December 12 alarm-generator trace. This does not qualify the platform-specific branch.

N03 movement. FollowBackupDistance, ShouldCloseOnLeader and RunToLeader use the follower's effective SP variant. Academy applies the 65-unit exclusion before the authored stop radius. Scripted and airborne holds suppress both directions. STEER::Persue slowing informs gait, while Q4 MoveToEntity and its native path and obstacle checks own the destination. Continuous steering acceleration and route choice remain unverified. JK2 retains the horizontal backup test, visibility fallback and run threshold. No new persistent fields.

N01 / N02 allied attack arbitration. [Outcast](../../references/OpenJK/codeJK2/game/NPC.cpp#L1849) and [Academy](../../references/OpenJK/code/game/NPC.cpp#L2225) clear attacks against protected opponents after dispatch. JKX previously applied surrender only to default infantry. ProtectedOpponent gates allies at selection and animation delivery. Free-team Tusken choices remain outside this check. Kejim --escort-protection measured 20 shots during protection and 16 after before the change, then 0 and 16 with the target retained.

N02 / N03 default perception and leader loss. Both retail NPC loops use FRAMETIME (100 ms) for ordinary actors. Q4's 250 ms idle poll exceeded the 200 ms alert lifetime. The shared unengaged ally scan now uses the retail deadline, respecting enemy suppression, script ownership and active orders. The Kejim guard inspected IDs 0, 16 and 29 twice without recording them. Jan retained ID 101 as follower. Academy drops a dead or missing leader, clears its follow order and enters guard once. Leader release has native decision coverage only.

N03 combat boundary. Both NPC_behavior.cpp implementations use CHECK_FOV and CHECK_SHOOT for armed ranged followers. UpdateFollowerAim samples the muzzle and CheckAction_RangedAttack retains the two yaw thresholds. Academy NPC_BSFollowLeader_CanAttack also excludes NPCAI_HEAL_ROSH. The Kothos twins and their heal state have no current JKX owner. Do not infer this exception from Rosh's name. Saber pursuit and follower combat remain open for qualification.

### Academy search, wander and flee - 2026-12-14

- N06 [Search](../../references/OpenJK/code/game/NPC_behavior.cpp#L1040) shares the home, branch, guard clip, deadline and lost-enemy callback. A new opponent restores default behavior in Academy. SearchNode and SearchNeighbor use Q4 area IDs for Academy, while Outcast retains its WPG2 node IDs. The two index spaces never cross in a mixed squad.
- N06 [Wander](../../references/OpenJK/code/game/NPC_behavior.cpp#L1256) selects a path for draws 0 through 8 and an idle pose for 9 or 10. The pathless branch is disabled in retail. Native AAS determines available neighbors. The saved actor dictionary holds the guard deadline and gait request.
- N08 [Flee](../../references/OpenJK/code/game/NPC_behavior.cpp#L1697) checks three-second sight memory, actor extents, evasion before a hold, retreat and re-evaluation after 2500 ms. Follow and flee share the ground-probed Evade step. Native MoveOutOfRange handles a blocked step, and AAS routes to cover. The farthest adjacent Q4 area is a geometric approximation. Safe weapon pickup, weighted neighbors, surrender exceptions and exact cover scoring remain partial.

The Academy orders fixture starts Rosh 60 units from a stationary enemy. MoveOutOfRange alone returned no goal. Cover reservation then replaced the immediate step. After separating the orders, repeated probes could still cancel a safe step. Finally, a run clip beginning at arbitrary yaw initially closed to roughly 41 units even though the actor later reached cover. ApplyScriptMoveSpeed now uses the same horizontal direction handling for both Evade callers, retaining Q4 movement distance, gravity and collision.

Kejim --academy-orders restored bs_search, home and goal 7500 and guard deadline 7822. Rosh branched to 6704 and selected home again, then wandered. Against a threat at x=290, the first three x samples were 230, 215.77 and 182.17. He subsequently routed toward cover and accepted bs_wait. This verifies initial separation and order release in one encounter. It does not qualify every escape route.

### Academy follower combat follow-up

N03 [Follower attacks](../../references/OpenJK/code/game/NPC_behavior.cpp#L660) keep the leader reference while the saber user yields movement to combat. Ranged followers retain their aim and use the alert deadline at attack selection and delivery. A confused follower skips direct acquisition. The heal_rosh flag suppresses follower fire. Kothos actor creation and temporary follow script producers still require their campaign content. Native fixtures cover selection only.

Kejim --academy-escort used an armed Jan rig with an explicit Academy title override. During surrender, forced march and a further 2500 ms with only heal_rosh set it fired zero shots. Clearing the healer flag released 16 shots against the retained opponent. No Kothos models were used.

N08 [`SurrenderFOV`](../../src/game/jkx/ai/NPC.cpp "SurrenderFOV"), [Academy surrender](../../references/OpenJK/code/game/NPC_behavior.cpp#L1414) shares the isolation and opponent checks with Outcast. Academy excludes listed classes, bosses, dark Rosh, healers and saber wielders at the final surrender request, including panic. Jawas and Ugnaughts bypass the optional cvar. Concussion users and ordinary melee threats are excluded. The normal hold is 3000 to 8000 ms plus 1000 ms, without refreshing every frame. Native policy checks cover roles and cvar bypass. Unique cower poses require supporting animation sets.

Kejim --academy-surrender kept an Academy guard armed when the cvar was disabled and while marked as a boss. Removing the boss restriction allowed one rifle drop, the surrender pose and correct death cleanup. The unmodified --surrender Outcast fixture also passed.

N08 [Weapon search](../../references/OpenJK/code/game/NPC_combat.cpp#L3124) retains visible, eligible NPC drops aged at least 3000 ms. Academy requires reachability. [Flee](../../references/OpenJK/code/game/NPC_behavior.cpp#L1730) checks rank, prisoner status and recent contact. Retry takes 1 to 5 seconds or ten times as long after acceptance. [SafePathExists](../../references/OpenJK/code/game/g_navigator.cpp#L3067) accepts the same node immediately. Other routes use Q4 reachability segments and squared distance 150 for weapons, without reusing a stale actor-independent path result.

Kejim --seek-weapon academy-flee initially selected a rifle but kept idle channels disabled. The ordinary order also turned across a ledge and fell. EnsureOrderLocomotion now starts idle channels only when dormant, and pickup movement uses the same native seek direction as escort movement. Both fixtures recovered and fired the nearer of two dropped rifles at starting distances of 149.8 and 148.6 units respectively. The flee case recovered it before release at drop age 4976 ms.

N08 [Farthest neighbor](../../references/OpenJK/code/game/g_navigator.cpp#L2733) uses strictly increasing threat distance. The maxSafeDot test is commented out in Academy. Retain the current area center only beyond 300 units and only if safer. Q4 areas have no negative edge handles. [Combat points](../../references/OpenJK/code/game/NPC_combat.cpp#L2750) sort around the actor. Initial retreat relaxes PVS, avoidance and cover in that order. Reconsideration requires cover inside 512, at least 128 from the enemy, a free hull and a safe route when already outside 128. Outcast retains its own ordering.

Kejim --academy-orders retained the assigned enemy through local evasion, rejected the first cover search, then selected q3_combat_point_1575 at 37.4 units. The Outcast --flee-order fixture retained edge 19 to 156, travelled 151.5 and 115.6 units and matched seven reverse-yaw samples.

N08 shared pickup steering. The Outcast --weapon-reload control ran off the ledge before saving while turning toward a rifle 351 units away. Both titles now use the native seek direction for this goal. Save at 6450 ms after spawn during transit. Both --weapon-reload and --academy-weapon-reload restored moving goal 11400600, collected dropped_rifle once and fired without a second goal request. The latter also checked Academy identity before and after reload. The Yavin1b saber fixture restored both fallen trees and Rosh at (1262.04, -3586.33, 273.82).

The Academy roster uses direct jkxJedi definitions. NPC_spawn map variants and authored encounters remain separate.

Academy NPC locomotion now uses eight speed-keyed root-motion clips for 40 combat profiles across 18 meshes and skins. The maintained actors and character-bindings steps prepare the shared gait dependencies before producing the base Reborn declaration. See [Jedi evidence](jkx-jedi-source-inventory.md#academy-combat-gait-bindings).

## Academy specialist dispatch

NPC_RunBehavior (Academy game/NPC.cpp) resolves cinematic and emplaced roles first. Howler and saber droid precede the saber and melee Reborn checks. Boba updates before flee or tactics, falling back to Seeker in flight and Jedi on foot. Rocket troopers patrol as infantry until airborne or engaged. Forced march precedes weapon routing. Tusken rifle alternate fire selects sniper. Noghri uses infantry. Assassin shield updates precede the armed SCF_NO_GROUPS formation gate. Pending navigation and hunt orders can suppress disarmed flight.

The dashboard separates these decisions from existing weapon contact, Jedi and droid entries. Outcast uses its own NPC dispatch. Academy MP has separate NPC_AI implementations for a subset of the roster. A corresponding symbol is a comparison candidate only. Outcast MP uses server bots. No campaign controller is credited from a model binding or gun test.

Class and profile survive a behavior switch. Equipment, enemy, flight and script flags are tick inputs. Combat timers use game milliseconds, actor positions use world units and temporary animation ownership ends with the requesting action. Creature captures and twin links require restorable actor references and interruption checks.

Academy linked Jedi use [Kothos healing](jkx-jedi-source-inventory.md#academy-linked-healing). Rosh and the two helpers retain individual AI state. Linked support preempts ordinary duel decisions when a partner resolves. Existing single-actor profiles remain available for independent combat.

The native Academy combat conversion now includes `academy_tusken`, `academy_tuskensniper` and `academy_noghri`. The two Tusken profiles share a skin and retain distinct weapons, alt-fire settings and retail team metadata. The SDK hostile team still lacks the complete TEAM_FREE relationship policy. The staged roster check resolves two meshes, the attack frame command and four staff clips per profile. No combat credit follows from converted assets alone.

Staged Yavin1b, medium, tools/tests/jkx_academy_infantry.py. The stationary target finished at 392, 404 and 410 from 500 against the staff, Noghri stick and sniper. The Noghri previously did zero damage because repeated ranged frame commands replaced the staff clip every 128 ms. Academy now lets StaffTrace finish its clip. The native policy checks strike and lunge boundaries, 3000 ms memory and the 48-unit Noghri threshold. Sniper relocation, voice bindings, taunts and moving target qualification remain open.

### Academy Howler combat

2026-12-18 patrol and leap follow-up. Academy AI_Howler.cpp Howler_Patrol checks a player inside 256 units without requiring a forward view, then requests Howler_Attack(0, true) on acquisition. The Yavin --mode patrol test placed a player behind an unassigned Howler and observed the opening howl, sound and sonic effect. Eight separate assigned-target runs included a jump, lunge, tongue and sonic hold. NPC_move.cpp NPC_TryJump probes 34 units ahead before a short-jump rejection. JKX requests a routed one-second retreat, debounces for five seconds and alternates slower and faster arcs up to ten attempts. Native clearance, backing speed and the wall branch still need dedicated qualification. This supersedes the earlier missing backup and retry finding.

Discovery separates attack selection, pursuit and the chase leap. [Outcast SP](../../references/OpenJK/codeJK2/game/AI_Howler.cpp#L156) and [Academy MP](../../references/OpenJK/codemp/game/NPC_AI_Howler.c#L156) pursue through NPC_MoveToGoal without Academy SP's random leap. JKX gates the Howler controller to Academy SP. Outcast MP has no corresponding controller. Chase speed selection still relies on the current clip and steering in place of the previous retail movement command.

**2026-12-18 · Pursuit.** [Howler_Move](../../references/OpenJK/code/game/AI_Howler.cpp#L197) passes 30 to NPC_Howler_Move for a visible opponent. [State_Howler](../../src/game/jkx/sp/ai/Howler.cpp "jkxHowler::State_Howler") now rolls that 1-in-31 leap during ordinary pursuit and retains 1-in-11 or 1-in-4 behind cover. Expiring walk and run orders switch gait or pause. [TryJump](../../src/game/jkx/jk3sp/ai/Howler.inl "jkxHowler::TryJump") follows [NPC_TryJump](../../references/OpenJK/code/game/NPC_move.cpp#L388) by searching around the target. Q4 tests walkable support and the arc with the actor hull. The 500 unit/s limit applies before gravity compensation. Wall backup and Raven's full retry order remain open.

On staged Vulkan Yavin1b, a controlled Howler at (152, -3336, 342) pursued the player at the first puzzle. One preset run confirmed the run clip and displacement. Of 13 subsequent fresh spawns without gait overrides, three ran and three jumped. An autonomous run covered 38.4 horizontal units in 128 ms (300 units/s). The first jump rose from Z 318.98 to a sampled 415.12 before a melee request at 67.9 units. Both other jumps led into tongue attacks. The sample is too small to estimate frequency. The separate authored encounter passed the first tree, both deaths and puzzle release (3 → 2 → 1 → 0).

**2026-12-17 · Death handoff.** The waterfall pair reached frame 27 of the death clip. The native AF inverse transform previously subtracted a model-space offset in world space, shifting joints by up to 31.55 units. With the correction limited to authored reference poses, actors 194 and 195 handed off all 62 joints once each with maximum position errors of 0.000288 and 0.000261 units. The first tree and both deaths advanced the counter from 3 to 0 and released the puzzle.

**2026-12-17 · Sonic attack, sound and death.** Academy's [Howler_Howl](../../references/OpenJK/code/game/AI_Howler.cpp#L262) maps to [Howl](../../src/game/jkx/jk3sp/ai/Howler.inl "jkxHowler::Howl"). During the gesture the actor starts a tongue-bound sonic effect and voice once. Jaw distance gates the reaction at 128 units (256 for spawn flag 1), with a skill-dependent damage roll inside half that radius. Other Howlers are immune. Compatible victims play the sonic start and hold clips. The native followup cast imports 36 samples and 14 animation sound events. The environment pass supplies the two sonic particle layers and character bindings supply the victim clips.

On staged Vulkan Yavin1b, actor 194 started the effect and a 6243 ms sound. Jaden played BOTH_SONICPAIN_START on both channels and entered BOTH_SONICPAIN_HOLD. The run was muted. Loudness, exact particle motion and all victim interruption cases remain unqualified. The eight-body articulated figure is a JKX addition after Academy's BOTH_DEATH1.

**2026-12-17 · Yavin1b model placement.** The native followup cast now raises the Howler model origin 24 units above the Q4 hull floor to match Academy's `DEFAULT_MINS_2`. Replaying the same waterfall quicksave before and after conversion kept actors 194 and 195 at Z 184.08 and 184.05 during `howl`. Both bodies cleared the rock in first and third person. The companion fixture checks the staged offset. This comparison covers placement during the howl, leaving pursuit and attack timing unchanged.

Academy's [Howler controller](../../references/OpenJK/code/game/AI_Howler.cpp#L591) checks an ongoing attack before considering another movement decision. Outcast's [controller](../../references/OpenJK/codeJK2/game/AI_Howler.cpp#L222) does not own the Academy tongue and sonic sequence. The MP bot and Academy MP NPC paths remain separate.

[`State_Howler`](../../src/game/jkx/sp/ai/Howler.cpp "jkxHowler::State_Howler") owns autonomous pursuit after the script releases the actor. Horizontal distance is in world units. The ordinary attack threshold is 128, reduced to 54 for a downed enemy. [`Attack`](../../src/game/jkx/jk3sp/ai/Howler.inl "jkxHowler::Attack") records the start, clip end and recovery deadline in game milliseconds. The Q4 animator supplies clip lengths and tongue joints. Native steering and hull queries remain responsible for traversal. Pending comparisons include patrol, sonic victim reactions and blocked approaches.

Run `tools/tests/jkx_yavin_companion.py --howlers --q4 <directory>` to exercise the first tree, Howlers and puzzle counter. The test applies lethal damage after observing autonomous combat to isolate the existing death targets. It does not fire the counter or activate the puzzle directly.

The 2026-12-16 Yavin1b run started actor 194 at the first puzzle. With the player stationary it attacked at 120.7 units, closed to 37.8 and used the tongue. Player health went from 100 to 83 to 60. The tree and two controlled deaths reduced relay 38 from 3 to 0 and released trigger 43. A separate run selected the howl. These runs establish engagement and gate continuity, leaving individual damage attribution, jump recovery, retreat and sonic stun unqualified.

The final Vulkan rerun on the rebaked map passed the same gate sequence. Actor 194 selected howl, lunge and tongue, closing from 120 to 68.9 units. Player health stayed at 100 in this exchange. The fixture checks movement, attack selection and progression independently of hit confirmation. The preceding OpenGL run encountered an access violation in igxe2hpgicd64.dll before the encounter. Only the Howler fixture selects Vulkan explicitly.

### Academy specialist rig dependencies

Read-only inspection of installed Academy .npc entries, GLM header animation paths and archive members. Availability here is independent of conversion and behavioral coverage.

| Source family | Dependency and disposition |
|---|---|
| Tusken, Noghri, Boba Fett | _humanoid GLA. Staff, rifle and stick actors staged. Boba remains open. |
| Hazard and rocket troopers | Separate hazardtrooper and rockettrooper libraries. The name rockettrooper resolves to a stormtrooper officer. The flying class is authored on rockettrooper2 and rockettrooper2officer. |
| R2, R5 | R5 uses R2's GLA and animation.cfg, including Imperial skins. |
| Rancor and mutant | The mutant GLM references the regular Rancor library. Respective width and height fields are 60/160 and 120/350. Player AAS qualification cannot establish clearance. |
| Howler, Wampa, Sand Creature | Individual model directories supply GLM, GLA and animation.cfg. |
| Assassin and saber droids | Each uses its own model.gla, despite identical basenames. |
| Gonk, Probe, Interrogator, Sentry | Dedicated GLA and animation.cfg. Sentry has no model_default.skin in Academy, so inspect embedded materials. |
| Mouse and Remote SP | Head and torso disabled. Lower MD3 exists in each named directory. |
| Galak Mech, Mark I, Mark II, Mine Monster | The requested model.glm files were absent in Academy and present in Outcast. A cross-title dependency needs an explicit resolution rule. |
| Remote and Seeker | Academy remote refers to a missing player GLM, seeker requests the remote legs. Outcast provides remote/lower.md3. Academy models/items/remote.md3 is a distinct asset. |

No cross-title substitution or humanoid fallback was applied to the unresolved actors.

The three infantry profiles each hit an actor in three medium runs. Total damage per five-second window was 108/108/108 for the staff, 96/96/73 for the stick and 90/90/90 for the rifle. These are execution observations, not balance targets. The native voice dependency pass resolved four profiles, including the shared Kothos voice and Dark Rosh's distinct rosh_boss set. The reloaded encounter completed in 50 pulses in the post-conversion run. See [specialist voices](jkx-presentation-source-inventory.md#academy-specialist-voices).

### Specialist regression checks

The staged Release game and matching converter passed the native combat policy and 1,229-file source inventory checks. On hard, the Yavin1b actor target started at 600 after spawn processing. After five seconds the staff, stick and rifle targets had 501, 549 and 450 health respectively. No missing voice-profile warnings for these actors or the linked twins and Dark Rosh on the final runs. Muted sessions do not qualify audible playback.

Outcast Pit bridge with a 30-second limit recorded Luke 80 units below Tavion at 704 ms and damaging her at 2,304 ms. Both survived to the limit. Kejim Post shuttle escort recorded Jan rounding the crates and finishing 165.5 units from Kyle. These checks cover re-engagement and escort movement only. No FFA or large-rig regression claim.

Academy ranged roster. Native ReadDuelist retains repeated weapon choices. Both Gran profiles carry a thermal detonator and melee. The staged roster check resolved them against one Gran SP mesh, plus saboteursniper against a separate Saboteur model. The sniper starts with alt_fire. No decision credit for model conversion.

Academy ranged decisions. [RangedAttackJK3](../../src/game/jkx/ai/Stormtrooper.cpp) uses the opponent hull in opposite directions for Sniper and Grenadier. The native policy checks 64, 128, 256 and 1024 unit thresholds, obstruction and active saber. A 420-unit Saboteur initially missed all three attempts with generic spread. The sampled head aim replaced that error for autonomous scoped shots. In staged Yavin1b on medium the Saboteur, close Gran2 and distant Gran dealt 50, 27 and 120 respectively. Run tools/tests/jkx_academy_infantry.py --group ranged with the Q4 path. Explosives run last to avoid delayed damage in subsequent trials. Special relocation, cloak, intentional misses and moving-target coverage remain open.

### Academy armored actor conversion

Native profile fixture verifies 12 infantry profiles over seven meshes including three Hazard roles, two rocket roles and Boba Fett. Hazard and rocket use independent GLA sets (36 and 62 animation rows respectively). The hazard eye tag cannot be represented by one rigid joint. Q4 uses eye height. Its nonrigid cut tags remain unsupported. The actor material planner retains straight alpha as an ambient approximation for Boba’s chest. Conversion and declaration checks establish asset availability only.

### Academy hazard troop

AI_HazardTrooper.cpp → State_Trooper and TrooperThinkJK3. Yavin1b medium, heavy fixture, 420 units. Removing the extra generic spread before WP_FireRepeater’s 1.4 degrees changed the stationary target from 500 remaining to 460. Concussion left 470. The wing received slot 1 (75 back and 50 lateral) and acquired slot 0 on leader removal. Arrival, kneeling and suppression remain unverified.

### Rocket troopers

NPC_BSRT_Default → RocketTrooperJK3. Yavin1b medium officer rose from 900.25 to 947.60, advanced and reduced the target to 404. The crewman stayed grounded, with four requests and four launches at 704 ms intervals, leaving 380. Previously the 128 ms animation requests repeated before weapon readiness. Grounded chase jumps, airborne homing selection and jet effects remain open. No MP changes.

### Boba Fett

AI_BobaFett.cpp → BobaUpdate and BobaTacticsSelect with authored weapon permissions, scoped and missile deadlines, recent visibility, routed CPF_FLEE and CPF_SNIPE goals and a native re-entry event. Native flame sound and damage definition, no replacement flame graphic. Yavin1b medium, 420 units chose E-11 and left 404/500. At 100 units the trace recorded 27 damage ticks in 2912 ms with BOTH_FORCELIGHTNING_HOLD. Follow-up shooting contributed to final 257/500. Position selection, re-entry and save continuation still need live evidence. Predictive respawn, ambush cues and precise jet combat remain partial.

### Jet pursuit and Boba re-entry

NPC_spawn and RT_CheckJump → CheckJetJump. The native hull trajectory cleared a 33-unit barrier on Yavin1b, rising from 900.25 to a sample at 1003.32 before settling at 900.25 beyond it. Boba also launched once and started timed flight. His low-health fixture separately disables acrobatics to isolate the escape. A lethal hit left 1 HP and hidden contents 0. Point-only floor placement initially rejected re-entry on the slope. Sweeping the full hull from the authored marker restored 400 HP and contents 256 at Z 337.68. Both pursuit and restore groups passed, including one re-entry and count 1 after loading the pending event. This covers one nearby marker, not multi-point scoring or scripted death bypass. Kejim shuttle regression passed with Jan 166.2 units from Kyle before the jet follow-up.

### Sniper opening and routed fallback

Academy Sniper_FaceEnemy → SniperFaceEnemyJK3. Yavin1b medium, SPF_NO_HIDE. The aim-1 Tusken at 320 units sampled four deliberate warning shots and then landed damage (500 to 290). Aim-5 Saboteur skipped the misses (500 to 450). ResolveBlockedShotJK3 tries routed combat points around the shooter then target after failed pursuit. Live point choice and saboteur cloak remain open.

### Academy attack readiness

Stormtrooper CheckActions reads the equipped attack's existing weapon deadline before requesting animation. In the medium Yavin1b fixture the Tusken sniper went from 83 requests for 11 shots to 10 requests for 10 shots, with four warnings and target health falling from 500 to 320. The staff, Noghri, Saboteur, Gran and rocket groups passed on the staged Release build. The officer took flight and the grounded rocket trooper retained one request per shot.

### Saboteur visibility

NPC_spawn and AI_Sniper select initial cloak on bit 16 and hide after firing. The native Q4 invisibility skin is applied to actor and bound equipment, retaining the previous skin. Yavin1b medium recorded spawn at 16272 ms, decloak at 16288, another cloak at 20128 and target health 500 to 450. This verifies the requests and damage. Transition shading, audio and the appearance of each attachment remain unqualified.

### Sniper and grenade pursuit

Sniper_ResolveBlockedShot and Grenadier_Move use a clear routed combat point on failed pursuit. In Yavin1b both actors stalled at x432.25 with slide=barrier, blocked=0. Native slide contact plus a 500 ms progress check now detects that failure. Both rejected two invalid points and reached area 19444. With a 56-unit barrier both reacquired and attacked. With the original 80-unit barrier the Gran recovered sight but the actual muzzle stayed blocked, correctly withholding fire. Choosing another position when only the muzzle is blocked remains unqualified.

### Trooper_Think and kneeling

Academy checks position and troop sight freshness (under 1500 ms) before firing. SufficientCoverNearby returns false in retail. Yavin1b recorded a stationary front ally lowering its collision height from 80 to 56, rear fire withheld while blocked and resumed after removal. Leader reassignment passed, repeater and concussion left the 500-health target at 460 and 470. The converted heavy rig has no dedicated stand-to-kneel clip. Flank orders and close shove are still partial.

### Rocket fire and strafing

RT_FireDecide selects one delayed alternate per 0..6 draw of zero. Yavin1b recorded locks at 26896 and 32976 ms, deadlines 28600 and 34414, and rocket_guided launches at 28736 and 34560. A third lock remained pending at fixture end. The airborne officer used both RT_Flying_Strafe branches, reached z949.62 and reduced target health to 400. This checks launches, not guaranteed target tracking. Jet rendering and detailed backoff remain open.

### Boba_Respawn and point collection

NPC_CollectCombatPoints sorts by ascending squared distance. CP_TRYFAR extends the radius to 2048. Boba now samples normalized target velocity while hidden and tries the predicted location before current position. The reference leaves AmbushPointNear false, so no artificial ambush roll was added. In the two-marker Yavin1b reload test he chose refuge over distant, disappeared at one health and returned once at 400. A stationary target verifies the fallback. The moving-target prediction is source-tested only. Ranged and close combat left 404 and 264 health respectively with 27 flame ticks over 2912 ms.

### Hazard model binding correction

The prior gap was the model declaration. The native armored GLA library already had the clips. Q3Academy now binds BOTH_STAND_TO_KNEEL, BOTH_KNEEL_TO_STAND and BOTH_KNEELATTACK where available. In the staged Yavin1b lane fixture both channels started descending at 15856 ms, then at 16592 the torso fired BOTH_KNEELATTACK while the legs held BOTH_STAND_TO_KNEEL. The repeater frame command emitted a shot. The stand-up transition still needs a separate live sample.

### Weighted jet and flame attachments

Native conversion retains three weighted GLM vertices per bolt. The staged Yavin1b rocket and bounty fixtures sampled both moving exhausts and the wrist flame with no BSE parser warnings after removing sprite rotation from line primitives. Boba registered 27 flame ticks over 2912 ms. The officer and crewman left 420 and 180 health from 500, with two guided launches. These traces verify attachment and effect submission only. Native linear envelopes approximate Raven's particle curves and visual equivalence remains unverified.

### Rocket approach and close retreat

Academy RT_Flying_Hunt distinguishes visible approach impulses from distant occluded AAS pursuit. Strafe gets first refusal. Delay counts decisions and the active retreat deadline is in milliseconds. Native tests cover 50 versus 51 health, countdown and active retreat. The staged Yavin1b backoff fixture observed eight retreat requests on medium and horizontal separation grew from 56 to 137 units after two seconds. The normal officer and crewman left 388 and 140 health respectively, with two guided launches. Kejim Post escort passed at 165.7 units. Frame cadence and native collision integration can affect displacement.

### Grenadier shot eligibility during relocation

Academy Grenadier_Attack requires enemyCS before stopping a thermal chase. Eye visibility alone previously left the Gran holding behind an 80-unit barrier. The staged Yavin1b wide and routes checks now require actual shot events after relocation. The Gran emitted four thermal shots in each case and the sniper emitted one and two disruptor shots respectively. The separate ranged check left 475, 470 and 260 health from 500 for the sniper, melee Gran and thermal Gran.

### Specialist audio and reaction bindings

Native conversion now stages Academy's two shadowtrooper samples and registers both Saboteur sound keys. The muted Yavin1b fixture observed cloak at 16272 ms and decloak at 16288 ms on the item channel. Volume and mixing remain unverified. The generated Hazard model resolves BOTH_MELEE1. Boba resolves all four directional rolls and flips, which alone does not verify the decisions.

### Hazard close response

Trooper_SmackAway uses BOTH_MELEE1 on both channels and checks reach after one quarter of the clip at non-saber NPC_Think cadence. In Yavin1b the first velocity-only version left the passive target at x 600. Native monster impulse at 16640 ms after a deadline of 16634 moved the same target to x 791.89 with health unchanged at 5000. The guard resumed ranged fire. Lane and heavy checks also passed. This verifies activation, contact and recovery, not exact displacement.

### CTroop flank orders and membership

The fifth through seventh members in formation now query nearby free combat points. Retry removes flank, approach and cover in that order while retaining clear sight and avoidance. Q4 routes, floor and hull traces test the candidate. A center-only floor trace placed the hull in a slope. Settling the full bounds from the marker fixed that rejection. Yavin1b observed squad4 reserve south then perch3 with pass 1 and return to slot 3 under squad1 after removal of squad0. It did not reach the first point in 5.5 seconds. Orders and reassignment verified, arrival behind moving allies still open. Heavy and kneeling checks passed.

### Boba knockdown counters

The shared Force filter previously excluded this living actor. Academy Boba now receives push and pull through his own handler. Boba_StopKnockdown separates flight immunity, the two-in-three evasion draw and the Force-only resistance alternative. The initial crouch request reset the selected roll to idle. The corrected Yavin1b run matched both animation channels to all six player push decisions, including forward and left flips, resistance and three backward rolls. First cast consumed 15 energy. Native checks cover all directions and fall eligibility. The separate escape reload restored 400 health once and the close attack recorded 27 flame hits. Exact roll displacement, pull, flight immunity under contact and mid-roll restoration remain unqualified.

### Rocket hover decisions

RT_Flying_MaintainHeight now precedes hunt at the ordinary 100 ms NPC decision interval. It uses a jump takeoff reference for levitating targets and a horizontal-distance ceiling between randomized changes. Native tests cover rise damping, threshold equality and arrest of downward motion. Yavin1b observed hover samples at 16432, 17888, 19344 and 20800 ms, each past the preceding deadline. One guided launch and three low-health retreat requests were recorded. Force-jumping opponents still need live qualification.

### Hazard Force resistance

Academy's WP_ForceThrowHazardTrooper selects alert only at rank one, a firing pause at rank two and a directional stumble at rank three. The native policy checks cover both caster sides and both powers. On staged Yavin1b six casts produced no pain at rank one, a 2304 ms pause at rank two, then BOTH_PAIN1, BOTH_PAIN4, BOTH_PAIN4 and BOTH_PAIN1 on both channels. The corresponding requested speeds were -40, 80, 80 and -40. The player used notarget, so hostile acquisition remains unverified. Native impulse displacement has not been compared against Raven's friction override.

### Hazard flank arrival

Academy Trooper_Think uses a ten-unit arrival radius and a four-second movement timeout. JKX now tracks progress toward the reserved order across transient Q4 blocks. The earlier order was lost after only 16 ms. In staged Yavin1b the rear member stalled on south, retried at perch3 and stopped at 31040 ms within 9.7 units of its settled goal. It fired before squad0 removal and rejoined squad1 in slot three. The flank fixture checks the final approach and shot in addition to reservation and reassignment.

### Boba sniper orders

Academy Boba_DoSniper revisits NPC_CollectCombatPoints at 15–25 seconds. Occupied points include the current perch. The earlier implementation reselected rim at expiry. Staged Yavin1b now reports entry at 49.1 units, a 16336 ms deadline, then ridge at 48.7 units. Both positions produced disruptor shots. Charged attacks fired at 29920 and 40416 ms after their 29817 and 40256 deadlines. The native policy checks exact range and sight boundaries. The three-second blocked jump uses Q4 trajectory checks and still requires live obstruction evidence. Neither Outcast campaign nor MP uses this Boba decision.

### Boba evasion interruption

Boba_StopKnockdown assigns a direction and a 1000–2000 ms movement timer. The Q4 wait branch could bypass ThinkNPC, leaving an interrupted roll crouched. The specialist now checks both channels before jkxNPC::Think dispatch. Six real push and pull inputs on staged Yavin1b included a forced march during two backward rolls and a forward flip. The saved roll retained 19904–21138 ms animation bounds and a 21247 ms movement deadline across reload. At 20144 ms march cleared the deadline, clip, rolling flag and crouch, with no second launch decision. This verifies scripted takeover rather than every possible pain and death sequence.

### Airborne specialist checks

The staged Yavin1b air fixture provides an upward velocity opportunity and leaves jet activation to the AI. Boba entered flight at 16880 ms. A rank-three pull spent 15 Force and reached Boba_StopKnockdown in flight. Both channels stayed out of knockdown. In the separate player jump RT_Flying_MaintainHeight held the takeoff reference at 900.2 for 20 decisions while the sampled player height rose to 1277.1 and returned to ground. These are Academy SP decisions using native Q4 movement. The previous grounded pull was insufficient evidence. Jan rounded the Kejim shuttle crates and finished 165.6 units from Kyle.

See [mobile vehicle ownership and outstanding dependencies](jkx-vehicle-source-inventory.md#state-and-consumers).

### Academy pilot handoff

The [pilot course](jkx-vehicle-source-inventory.md#pilot-acquisition-and-control) exercises the hazard trooper acquiring a player through ordinary perception before requesting a vehicle. Pilot approach retains native movement under a separate wait state. Mounted steering submits driver commands instead of issuing infantry goals.

### Autonomous walker

[Both SP walkers](jkx-vehicle-source-inventory.md#legacy-walker-combat) now exercise visible enemy acquisition, approach and range-dependent attack requests. The autonomous definition rejects rider boarding. Native movement executes the single controller request. Patrol and blocked navigation remain open.

Academy [unoccupied animal decisions](jkx-vehicle-source-inventory.md#unoccupied-animals) belong to the mount. Driver input and scripted movement preempt them.

Academy pilots relinquish control during the [moving seat handoff](jkx-vehicle-source-inventory.md#moving-seat-handoff). Their own throw animation controls the release deadline.

## Academy animal reactions and Mind Trick

Academy AI_Animal.cpp and g_navigator.cpp prioritize charm approach, confusion stop, then investigation flight before normal steering. JKX consumes these deadlines on unoccupied animals, shares the leader's trailing point, separates neighbours and slows near the goal. Retail disables automatic proximity fear. The course verified herd travel after reload and a player-induced stop. Alert and charm triggers remain unverified. Neither Outcast path supplies this mount behavior. Academy MP is separate.

### N07 marker lookup and overlap

[FindNavGoal](../../src/game/jkx/ai/NPC.cpp "jkxNPC::FindNavGoal") now accepts the task owner explicitly. [NavGoalOverlapsAt](../../src/game/jkx/ai/NPC.cpp "jkxNPC::NavGoalOverlapsAt") uses the supplied native physics bounds. NPCs still supply their own actor and physics for both actual and candidate positions. This makes the same SP marker semantics available to autonomous walkers without sharing humanoid steering.

## NPC locomotion cycles

2026-12-15. JK2SP and JK3SP PM_Footsteps select authored looping gaits. JKX NPC walk/run aliases can have synthetic forward root translation. The native converter now closes full cycles with the initial joint pose one root step beyond the last key, including translated bounds. Q4 owns root interpolation, AAS and travel. Indexed in-place animations retain the [library timing path](jkx-player-source-inventory.md#authored-gait-cycles). MP clients select player animations independently.

Staged 36 Outcast and 17 Academy clips including Jan, troopers, Jedi, Rosh and armored specialists. Compared each generated motion key against the previous output and checked final pose and total travel. Kejim Post Jan and a stormtrooper ran at 200 units/s and settled into BOTH_STAND3. Other refreshed rigs have asset checks only. Reconvert older standalone root-motion clips to pick up the extra endpoint.

### Replacing a movement goal

N07, 2026-12-15. Both SP Q3_SetNavGoal implementations call NPC_SetMoveGoal for a marker. A new destination replaces the former order. [Event_StartNavGoal](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_StartNavGoal") now stops the previous native move when the newly assigned marker already overlaps the actor. A status query on an unrelated marker still cannot stop the active order. Native leg states already change directly from running to idle on normal arrival.

[Mixed Kejim fixture](../../tools/tests/jkx_npc_gait.py) at 32 ms intervals. Jan ran at 200 units/s and reached the original destination. Before correction a trooper continued about 306 units after receiving an already satisfied goal. After correction the trooper (200 units/s) and Academy Rosh (300 units/s) stopped at sample 55 on reassignment and remained still for 90 samples. The fixture isolates script orders from autonomous following. No MP campaign dispatch applies.

### Academy trooper root travel

2026-12-15. The last walkSpeed and runSpeed in StormTrooper's Academy NPC definition are 55 and 200. The Yavin1b cast now uses those speeds with the same anatomical hierarchy as the actor-fill mesh. Previously both orders cycled in place for 265 frames. On the flat Kejim lane the mixed-title Academy trooper now covers 190 and 613 units and settles in BOTH_STAND3. The [replacement fixture](../../tools/tests/jkx_npc_gait.py) measured Jan and both troopers at 200 units/s and Rosh at 300. Both troopers and Rosh stop at sample 55. Despawn Jan after her trial to prevent unrelated mission failure.

### Academy stride playback

2026-12-15. JK3SP PM_SetAnimFinal scales forward humanoid playback against resultspeed. [UpdateGait](../../src/game/jkx/ai/NPC.cpp "jkxNPC::UpdateGait") uses native monster velocity, the converted linear root, and leg and synchronized torso playback. Cap the Ghoul2 rate at 1.5 before converting to the MD5 rate. A first pass capped the multiplier instead, producing a 976 ms run. On Kejim both Luke and Tavion now repeat in 864 ms at 200 units/s and 1184 ms at 55 units/s with sabers off, previously 656 and 1296 ms sampled. Instrumented OpenJK Academy measured 860–863 and 1183–1184 ms. [Joint fixture](../../tools/tests/jkx_npc_stride.py) resolves periods to 16 ms. This comparison covers straight travel. JK2SP uses the clip rate and MP player prediction is separate.

### Saber-dependent forward gait

2026-12-15. Both SP PM_Footsteps paths distinguish saber-off WALK1/RUN1 and saber-on WALK2/RUN2. [SaberGait](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberGait") also checks the active Academy dual and staff style. Q4 plays the model library on the legs and synchronizes a free torso. The translating alias supplies the root distance independently of the visible cycle. Missing clips retain the native alias. The [Kejim lane](../../tools/tests/jkx_npc_stride.py) passed 16 combinations. Both Academy single-saber actors changed from 1184 ms to 1088 ms walking, 864 ms running. Dual and staff Reborn used their respective authored clips at 1280 ms walking and 864/880 ms running. Dual and staff targets derive from retail rate rules and clip lengths. Direct OpenJK traces cover single sabers only.

### Forward gait blends

2026-12-15. Both SP titles default to 100 ms. [GaitBlendTime](../../src/game/jkx/ai/NPC.cpp "jkxNPC::GaitBlendTime") replaces Q4 frame conversion only between forward gait cycles and supported stance cycles, including a free torso synchronized to the legs. Retain native Q4 blend evaluation, collision and steering. The 16 Kejim cases above reached leg and torso weights 0.49 and 0.50 at 48 ms and 0.97 and 0.98 at 96 ms on both entry and exit. Both reached 1 at the next sample. Initial saber activation can delay gait entry by 11 samples. Neither channel returned to idle mid-stride.

Foot contact remains open. In a 64 ms window centered on the low stance of each ankle (within 1.5 units of its minimum, excluding starts and stops), the Academy single-saber run moved forward 7.62–7.65 units versus 6.62–7.09 in OpenJK and 5.65 before rate correction. Only four to seven complete windows were available per case. The Outcast tarsal traveled 4.60 versus 3.73–4.99. The 100 ms transition reduced peak per-tick relative movement but did not remove the initial boot dip. Minimum skin hits on Luke and Tavion were 2.87 and 2.84 units below the floor, previously 2.58 and 2.23 with the same clips at the shorter blend. Staff Reborn dipped 3.16 units. These are transient mesh observations, separate from actor travel and timing. No IK, collision or asset offset adjustment was made.

JK2MP bots take the player command path. Academy MP PM_Footsteps has its own desiredAnim branches including staff and dual. No MP changes or live MP qualification in this pass.

### Academy order and specialist review

[State_Trooper](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::State_Trooper") yields to scripted and leader behavior before specialist combat. Boba, rocket flight, troop orders, ranged orders and Tusken attacks short-circuit in that order. The ordinary surrender and recovery path follows a declined request. This covers one dispatch chain. Mechanical and creature families still require independent review.

The [ranged policy](../../src/game/jkx/jk3sp/ai/Infantry.h "RangedOrderJK3") checks approach, weapon, range and shot clearance. A blocked muzzle can prompt relocation without proving general splash safety. The sniper, squad membership, Boba re-entry and Kothos pulse findings above and in the [Jedi inventory](jkx-jedi-source-inventory.md#academy-linked-healing) apply to their narrow decisions. Retreat destination scoring and all rocket landing transitions remain partial.

Common orders reach [the NPC actor](../../src/game/jkx/ai/NPC.cpp "jkxNPC::SetBehaviorOrder"). Goal overlap, jump orders, follower aim and pain callbacks have separate owners. An inherited order path establishes source coverage only.

## Outcast multiplayer reconciliation

Outcast g_items.c pas_think runs acquisition, tracking and pas_fire. [ThinkMP](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::ThinkMP") uses a placed actor, a retained enemy and native visibility checks. Multiplayer excludes the deployer and friendly team targets and attributes shots to the owner. This credits target tracking only. Deployment timing, team edge cases and the orbiting personal seeker are separate.

## Outcast single-player reconciliation

Outcast NPC_RunBehavior prioritizes cinematic orders, emplacements, saber use and forced march. JKX gates ordinary behavior through CinematicOwnsBehavior and keeps cinematic fire separate. The trooper weapon-loss path does not prove complete dispatch for all classes. Academy specialist profiles cannot establish Outcast sniper, grenadier, remote, Mark I/II, astromech, seeker, Howler or Mine Monster behavior. Those outcomes remain open.

[EnemyInSaberDuel](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::EnemyInSaberDuel") checks the target and opponent before mobile fire. A matching mounted gate remains unresolved. Squad speech uses voice_next, a team deadline and active speech checks. Ground droids remember the attacker and handle shock. The R5 pain branch still needs comparison. Unseen probe pursuit uses a reachable AAS path and stops on a failed query.

N22 has an active retail caller in player_die even though the direct die-function assignment is commented out. Interrogator_die switches to walking and sets downward velocity. [OnDeath](../../src/game/jkx/ai/Interrogator.cpp "jkxInterrogator::OnDeath") instead clears collision, hides the actor and schedules removal after the sound. Death presentation exists but the falling phase differs. All findings here are source observations.

### SP alert pool

Jedi-Outcast@85f5846 code/game/NPC_senses.cpp lines 339–531, 580–659 and Jedi-Academy@d71d53e lines 422–676, 740–826. Both retain 32 events for 200 ms, prefer later entries at equal severity within a sense, and give hearing ties across senses. Distance gates eligibility without breaking ties. Sound only needs a trace when requested. JKX stores that bit separately from added light. Native Q4 eye traces and directed grid light at investigation replace the retail queries.

Outcast ignores the two sense switches and compares ignoreAlert with the loop index even though patrol passes lastAlertID. Academy compares IDs, honors the switches, and tries hearing when the stronger sight is self-generated or already remembered. Only accepted events update lastAlertID. The ordinary sleeper requests sight and the sleeping stormtrooper requests sound. OpenJK@260c59c2 preserves these choices. Its portable NaN assertions and qfalse spelling have no selection effect.

At e5d25f5e0 JKX resolves an ID for both games, always queries both senses and remembers only in selected callers. Academy ground-only vibration belongs to the absent Sand Creature listener (AI_SandCreature.cpp). NAV::RegisterDangerSense requires a danger-aware route consumer beyond ordinary Q4 AAS. No ground or danger behavior is credited here.

**2026-12-17 · Correction.** The effective listener variant now gates the sense filters and memory rule. The mission owns the shared ID counter. Academy pre-increments for sound but post-increments for sight, so consecutive sound and sight can share an ID. Outcast uses two post-increments. The combat policy fixture passed slot versus ID, masking, self, repeat and fallback cases. Kejim escort-alert on Vulkan recorded friendly alert 100 only for following Jan. The earlier OpenGL attempt stopped with an access violation in igxe2hpgicd64.dll+0x13CDD9 during map startup. Vulkan Yavin1b passed the companion Howler gate 3→2→1→0, a campaign regression rather than proof of every listener case. The staged DLL and linked module matched D25CF846881602A7CBC2180A6C5D9940A5AFC627F7A91783BAB3CC59F595B50B.

### SP cinematic orders

Jedi-Outcast@85f5846 code/game/NPC_behavior.cpp 211–242 and Jedi-Academy@d71d53e 209–248 request fire before movement and allow the watch target to override goal facing. Academy also checks NoAnimFireDelay, sets a weapon-dependent delay and fires directly without taking animation ownership. OpenJK@260c59c2 normalizes the alternate bit to a boolean. The original authority is the flag, independent of animated fire.

NPC.cpp NPC_ApplyScriptFlags (Outcast 920–972, Academy 1020–1093) applies command restrictions after the behavior. OpenJK preserves both bodies. JKX uses persistent run/walk flags, compatible crouch clips, native goal steering and a separate alternate-fire decision. These actors have no player command lean or moving charm override. Academy safe removal additionally needs PVS-dependent target3 execution and deferred actor teardown. Neither is equivalent to hiding the rendered model. At 70b210826 the converter and actor lack SET_FIRE_WEAPON_NO_ANIM.

At 10840f769 the isolated Yavin1b probe rejected SET_FIRE_WEAPON_NO_ANIM and fired zero shots. The Academy translator now admits the flag and the receiving Academy cinematic NPC fires independently of the animated action. Raven's NPC_combat.cpp ChangeWeapon supplies burst spacing, NPC_AttackDebounceForWeapon adds inclusive ±100 ms jitter and TIMER_Done compares strictly after expiry. The saved actor dictionary holds the deadline. The ranged table covers the standard blasters, Bryar, bowcaster, disruptor, Tusken rifle, repeater, DEMP2, flechette, rocket, concussion, thermal and Noghri. The separate dual-pistol and saboteur spacing requires the corresponding equipped NPC profiles. Saber, bot laser and mounted weapons are outside this ranged adapter.

With staged and linked SHA-256 A5B983F5CFE564892E70140EE30C1E70C8D4A9A634BCE89DA8B73A65A281168F, the native combat policy checks passed. Vulkan 720p, muted, isolated Yavin1b jkx_yavin_companion.py --direct-fire issued three primary Bryar shots at 10976, 11984 and 12960 ms with idle torso samples and none after clearing the flag. This fixture skips the opening so the companion order runs independently of camera ownership. Kejim --cinematic-order moved 172.2 units while watching Kyle and fired five times en route and twelve at the mark. The Academy fixture calls the runtime setter directly. It does not qualify every converted script or weapon.

## Scripted NPC dispatch across the four releases

The SP comparisons below follow Raven's NPC_ExecuteBState into NPC_RunBehavior and the selected behavior set. JK2MP player bots have no corresponding NPC order channel. JK3MP retains a separate server NPC dispatcher in codemp. In JKX, [Event_SetActor](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_SetActor") rejects multiplayer before SET_BEHAVIOR_STATE, and [FindNavGoal](../../src/game/jkx/ai/NPC.cpp "jkxNPC::FindNavGoal") rejects multiplayer goal lookup. No corresponding MP order producer was found. Missing here refers to the connected route, even when individual classes could execute part of a request.

This source pass retains prior runtime findings. Block history distinguishes the SP order handler from later per-actor changes. OpenJK codemp moves many global NPC accesses into NPCS and replaces trap calls. Those edits do not supply a JKX server dispatch path.

### Npc orders

**JK2SP, JK3SP** Raven picks a behavior set per tick and suppresses allied attacks on prisoners. JKX stores the authored order separately, lets State_WaitOrder yield to combat and checks ProtectedOpponent again on attack. Changing order releases owned movement or cinematic state. Surrender time and forced march prevent allied shots. An SDK action is not the lifetime of the requested order. Spawnclass and think overrides replace portions of retail dispatch.

**JK3MP** Academy MP NPC_ExecuteBState reaches the default behavior set independently of player bot AI. No JKX MP behavior-state command path or corresponding forced-march protection sequence.

N02. e96d536f1 adds Academy cinematic ownership to SetBehaviorOrder. 7358ae987 separates follower protection from attack execution.

### Npc leader

**JK2SP** Outcast follows a 96-unit default with half-distance backup and proportional gait thresholds. ThinkNPC resolves leader loss and opponent updates before native movement. Alert, spacing and weapon decisions are split between follower logic and SDK movement. Native visibility and path rejection can change pursuit.

**JK3SP** Academy checks jumping, leader validity and full-body attacks before enemy updates. The SP steering routine defaults to 110 and backs off inside 65 for a grounded leader. JKX blocks follower updates during incompatible actions and uses ground contacts, projected gait and AAS. OpenJK retains the 65-unit branch. Direct steering and navigation failure order are not identical.

**JK3MP** Academy MP uses the older 96-unit proportional routine and stores the last alert ID. No server NPC escort dispatcher connects these choices to an MP actor. The SP Academy steering policy would differ.

N03. 06242b0d2 selects spacing by actor. 8ac43df1b splits opponent handling and 2a8386f89 revises leader loss.

### Npc advance

**JK2SP, JK3SP** The wait state keeps capture intent while the ranged routine tests range, center, head, allied obstruction and near-miss tolerance before the aggression draw. JKX requests a native ranged action with its own cooldown. OpenJK revises trace signatures and random helpers. An accepted request is distinct from a shot at an animation event.

**JK3MP** BS_ADVANCE_FIGHT remains a codemp default order with independent capture and firing logic. The SP capture request is unavailable through MP scripted orders.

N04. See 95d93b942 for the boundary between advance fire and the separate cinematic fire owner.

### Npc jump-order

**JK2SP, JK3SP** Raven faces on signed yaw error, crouches, launches and waits for landing. JKX retains the goal spawn ID when replacing a scripted move and reports completion only for the matching landed goal. OpenJK guards the horizontal apex calculation for a vertical jump. Native gravity and ground contacts determine JKX flight. The landing clip must finish before the completed ID is published.

**JK3MP** The MP default set calls NPC_BSJump and tracks the movement task through landing. No MP mission task supplies or consumes the JKX jump IDs.

N05. 3b9fbc31d connects landing to task completion. The pitch comment concerns facing eligibility alone.

### Npc noclip-order

**JK2SP, JK3SP** Both titles turn toward the goal and floor the three direction projections scaled by 127. JKX saves the previous move type, then enters custom movement until release. Movement uses the native frame interval and scripted speed. Release restores the prior move type and clears velocity. This is separate from changing the player collision mode.

**JK3MP** The codemp order also produces forward, lateral and vertical command components. No MP goal assignment enters this custom movement path.

155212fb8 introduced native order ownership before the later naming changes in 3209416b6.

### Npc remove-order

**JK2SP, JK3SP** Raven tests the player origin even during camera shots. Spawn and order four schedule the check. A visible actor is checked again after 100 ms. Outside the PVS, activate target3 before hiding, disabling collision and posting removal. Both SP releases free on the next FRAMETIME despite a longer delay in the comment. JKX preserves the visibility test, tolerates target deletion and uses a delayed event so sleeping actors still leave.

**JK3MP** Raven MP tests client zero. OpenJK flags that limitation but retains the index. No equivalent MP removal order. A dedicated server cannot use the local SP player as the visibility authority.

N05. b19abd113 introduced the shared event. Academy implementation credit covers the wait condition only. No Academy live result was added.

### Npc search

**JK2SP** SearchStart stores the home and first-arrival flag. UpdateWaypointOrder visits a branch, waits and returns home. Acquiring an enemy ends ordinary search in hunt-and-kill. Native movement follows authored neighbors. Debounce and goal state live on the actor rather than in a temporary game entity.

**JK3SP** Academy can gate acquisition on look_for_enemies and return to default combat. JKX selects valid AAS reachabilities around the home area and preserves the pending home script. Reachability and a 100 ms decision interval can change which branch is visited and when the investigation finishes.

**JK3MP** MP starts the search at a home waypoint with a temporary goal and investigation timer. No MP order or corresponding search resumption route.

N06. 2a9a85838 adds temporary squad search. 46c7bffe7 moves Academy choices to AAS.

### Npc wander

**JK2SP** Outcast waits at the reached waypoint and chooses another authored neighbor without returning to a search home. JKX keeps hold deadlines and random edge choice separate from SDK movement. Availability of imported links constrains the walk.

**JK3SP** Academy evaluates path activity before choosing travel or idle. UpdateWaypointOrder hands off to UpdateWanderJK3 and SearchNeighbor filters accessible AAS neighbors. Travel and guard poses have separate deadlines. Reachability replaces the retail graph, so identical draws need not choose identical edges.

**JK3MP** Codemp uses the older waypoint and investigation pause loop. The SP wander dispatcher does not run as an MP authored order.

N06. b2173c666 owns authored edge selection and 46c7bffe7 adds Academy navigation. The block links cover the caller and neighbor selection. The included Navigation.inl body has no standalone resolver block.

### Npc goal-test

**JK2SP** Raven distinguishes explicit radius from hull overlap. The JKX status event checks the actual goal after a native destination has been selected. Positive radius uses squared distance. Otherwise a translated actor hull tests the marker. Merely reaching a nearby AAS area cannot complete the task.

**JK3SP** Academy NAV_HitNavGoal can ignore up to 24 vertical units for grounded actors. The live JKX radius path uses the STEER arrival rule at waist height or a target inside the actor bounds. The strict radius test is distinct from the inclusive helper used for candidate positions. Flying and grounded tolerance cannot be inferred from that helper alone.

**JK3MP** MP retains the radius flag and grounded height tolerance before NPC_ReachedGoal clears movement and completes the task. FindNavGoal rejects MP, so there is no corresponding MP goal status result.

N07. 4d4b1a630 shared marker handling and fd272e0e0 stops obsolete travel on immediate arrival. MCG explains in NAV_HitNavGoal that shrinking markers beside walls can make angled actor traces fail.

### Npc aim

**JK2SP, JK3SP** Raven initializes aimDebounce without applying a change. Later expiries clamp currentAim between minus thirty and the authored cap and schedule another skill-dependent delay. The follower path preserves this distinction and tracks separate aim errors. It does not by itself establish the debounce for every weapon or behavior set.

**JK3MP** NPC_AimAdjust uses the same first-call delay and bounded updates in codemp. Player bot accuracy parameters do not implement server NPC aim adjustment.

N13. 7358ae987 changes the follower path. No inference about weapon spread from this timer.

### Npc cinematic

**JK3MP** NPC_RunBehavior can select NPC_BSCinematic before combat. Watch target facing overrides movement angles and script flags modify the command. No matching multiplayer NPC camera and command path was found. Campaign camera ownership does not transfer to clients.

### Npc alert-pool

**JK3MP** Codemp checks client zero health and prefers sound over equal sight severity. G_GetLightLevel returns 255 instead of querying SP lighting. JKX campaign alert producers reject multiplayer. The MP player bot noise cache has no equivalent sight queue or severity tie break.

## Infantry and squad decisions

These entries cover ordinary infantry after specialist arbitration. Academy SP can yield the frame to a specialist before [UpdateInfantryCombat](../../src/game/jkx/ai/Squad.cpp "jkxNPC::UpdateInfantryCombat"). JK2MP uses player bots. Academy MP has server NPC routines in codemp, but JKX arena conversion publishes arena entities and items without the corresponding infantry population and group dispatcher. Campaign alert producers and [UpdateCombatPoint](../../src/game/ai/AI_Move.cpp "idAI::UpdateCombatPoint") also reject MP. A callable helper or an MP bot shooting at a player gives no evidence that MP infantry can use these decisions.

### Npc stealth

**JK2SP, JK3SP** Patrol scans eligible opponents. Very close targets and an active blade can bypass the ordinary cone. Otherwise rating uses distance, view angles, lighting, concealment, speed, turning and crouch. A cautious result can start a look deadline without selecting an enemy. The partial detection branch runs in both titles. The common scorer has fixed thresholds and lacks the lower swamp trooper realization threshold. Lighting samples come from Q4.

**JK3MP** Codemp also grades visibility before enemy selection, but its server light query returns full intensity. No MP stealth listener was found for this infantry path. The combat bot visibility scan is independent.

N10. a3b53316f introduced the rating under the Outcast name. 3bb0030ce connects alert and squad choices to the shared campaign. Credit is limited to the partial notice outcome.

### Npc investigate

**JK2SP, JK3SP** Sleeping infantry listen for sound. A discovery can acquire the player immediately. Patrol can instead route a suspicious event through InvestigateEvent and Investigate. A repeated event raises the count by two rather than one, capped at four. A reachable goal above minor severity can trigger walking. Danger uses 500–2500 ms, otherwise each count adds five seconds of walking or one of watching. Native destination tests and script wakeups prevent assuming identical reactions.

**JK3MP** Codemp checks a discovery against client zero before the sleep shuffle and separates patrol from investigation. No MP squad alert consumer reaches those transitions in JKX.

N11. 70b210826 changes Academy memory and sense filters. OpenJK retains the distinction between an alert owner and an investigation position.

### Npc fire-lane

**JK2SP, JK3SP** The attack state requests a ranged action separately from sight. A clear muzzle updates the group timestamp. A blocked one can make a squadmate duck, the shooter stand or the position expire. As in ST_CheckFireState, a moving soldier or one retreating, transitioning or scouting cannot supply stationary cover. JKX also checks recent clear-shot ownership and rejects allied obstruction. Q4 traces and action cooldowns decide execution.

**JK3MP** The codemp infantry attack calls ST_ResolveBlockedShot and ST_CheckFireState after commander decisions. The MP arena bot friendly-fire trace cannot order an infantry squadmate to duck.

N12. 35d755a59 introduces the duck request. db44a174f aligns the firing and squad names. The maximum of stick and roamTime is an absolute deadline.

### Npc group

**JK2SP, JK3SP** Raven acquires members by enemy and team and recomputes commander rank and squad counts. CombatSquad refreshes once per frame. Refresh drops invalid spawn identities and revalidates eligible members against the target or its PVS on a 500–2500 ms deadline. Strictly higher rank replaces the commander. Group membership does not set an unalerted member’s enemy. Raven also considers merging groups in AI_RefreshGroup. JKX joins available matching groups on acquisition without that full merge pass.

**JK3MP** Codemp validates confusion, group flags and membership and keeps squad counts independently of player teams. JKX has no active MP infantry group manager equivalent.

N15. db44a174f touches both acquisition and refresh. 0ff0d321d adds Academy exclusions including Boba Fett. Implementation credit covers live membership and command selection only.

### Npc scout

**JK2SP** Outcast ST_Commander starts scouting strictly after ten seconds without group sight. The separate five-second clear-shot gate affects maneuver assignment. JKX tests these deadlines independently. At exact equality the scout condition is false. A hit response can still take priority.

**JK3SP** Academy ST_Commander uses seven seconds despite the ten-second source comment. The shared helper compares last sight strictly and the Outcast clear-shot gate is skipped. The seven-second threshold alone does not force motion. The member must be eligible and a hit response can take priority.

**JK3MP** Codemp retains ten seconds and the five-second clear-shot check. OpenJK preserves those thresholds. Passing the Academy title alone to the shared SP helper would select the wrong MP delay. No server NPC commander calls it here.

N15. See 3bb0030ce for the title parameter and 914cc800c for stopping a scout. The match covers only the delay, independently of the 180-second loss branch.

### Npc reserve

**JK2SP, JK3SP** The commander assigns intent before selecting a point. Officer status, group morale, hit response and cover flags feed the point search. Q4 checks route and occupancy before storing cp_occupant as a spawn identity. Occupied points are excluded. Native route costs and the local 512-unit candidate bound can select a different point. Rejected movement cannot be treated as a successful reservation.

**JK3MP** Codemp combines ST_GetCPFlags with NPC_FindCombatPoint and a separate occupied-bit reservation. The native JKX combat-point updater explicitly declines multiplayer.

N16. 35d755a59 introduced the flag policy. 1e712b729 shares the search with default infantry. The SDK file contains JKX reservation policy even though path execution is native.

### Npc transfer

**JK2SP, JK3SP** ST_TransferMoveGoal preserves pending script moves. JKX checks donor eligibility before looking for a living same-squad blocker with the same opponent. A recipient must start the move before the reservation is reassigned. Transfer carries squad state and six absolute deadlines. The donor stops for one to three seconds. The non-point fallback requires a position move, whereas Raven also transfers an entity goal. OpenJK makes the Academy temporary-goal flag conversion explicit.

**JK3MP** The MP function checks an ICARUS movement task and transfers timers and squad state to another NPC. No MP squad goal owner runs the handoff. A player bot changing waypoints does not transfer a reservation.

N16. 1e712b729 shares the maneuver and 914cc800c touches recipient eligibility. The ordinary reservation path is mapped independently.

## Recovery, gait and combat restrictions

These mappings distinguish an actor's request from native steering, animation or damage execution. MP absences concern the server NPC route only. They make no claim about the player, player bots or the existence of the underlying SDK service.

### Npc flee

**JK2SP** NPC_StartFlee protects a pending scripted destination and offers the flee script before selecting cover. JKX retains the enemy and caches the previous goal before the wait state takes over. The Outcast branch chooses a waypoint edge away from danger and can reverse its old course. The 100 ms order tick and native routing do not reproduce all cover retries.

**JK3SP** Academy also checks the no-flee script flag. The order and enemy remain separate while UpdateFleeOrder delegates to UpdateFleeJK3 and the retreat search ranks escape positions. AAS reachability and strict improvement against current distance replace the retail graph. The linked blocks cover assignment and search, not every inlined steering decision.

**JK3MP** Codemp protects the pending navigation task and considers danger, weapon loss and solitary low health for cover. There is no MP actor order pipeline for the campaign flee state.

N08. 46c7bffe7 connects Academy navigation and 2203b52d4 changes the origin for evaluating an escape.

### Npc surrender

**JK2SP** An infantry surrender check tests the threat, weapon, health, visibility and nearby support before entering Surrender. The actor can retain the enemy while yielding. The ordinary torso hold has a one-second minimum. JKX requires ground support, a valid clip and successful creation of any required drop.

**JK3SP** Academy adds class and role exclusions before yielding. The ordinary arms-up branch extends the 3000–8000 ms torso interval by one second for surrenderTime. JKX preserves that deadline without rerolling an active Academy hold. Raven also uses a full-body cower sequence for a Rancor or pursuing rocket, absent from this torso path.

**JK3MP** The MP check uses a pending-task guard and SomeoneLookingAtMe for the threatened actor. No connected server NPC surrender decision or matching role check.

N08. The class exclusions and renewed hold in 7d1128120 apply on the receiving actor’s SP variant.

### Npc weapon-recovery

**JK2SP** Raven clears an obsolete pickup goal and waits for panic to expire. JKX rejects stale spawn identities and searches for eligible drops while unarmed with a live enemy. A failed route can still use a clear raised-bottom hull sweep as in Outcast. Native movement and touch determine actual acquisition.

**JK3SP** Academy checks pickup capability before searching, then installs a pickup goal. JKX excludes ineligible classes, requires a routed destination and can check a danger corridor while fleeing. A threatened search uses a one-to-five-second retry instead of the ordinary 100 ms interval. Movement success and item transfer have distinct owners. No conclusion about every retail item follows.

**JK3MP** Codemp checks the panic deadline and permits a clear direct path after a navigation miss. No MP NPC pickup goal consumes this result. Arena item scoring belongs to player bots.

596a4a465 links the Academy recovery check to route safety. The physical pickup remains a later operation.

### Npc pain

**JK2SP, JK3SP** Both releases check attacker eligibility separately from flinch odds. Surprise or damage above half maximum can force pain. Otherwise ordinary chance uses health after damage and a difficulty multiplier. ReactToHit can dispatch a live hit without a flinch. JKX separates damage kind from attacker identity. At or below one third health a successful flee script replaces the pain callback but leaves paintarget active. The Jedi roll is a concrete consumer, not evidence that every class shares all attacker exceptions.

**JK3MP** The codemp callback uses the player-state maximum health and rejects null or self attackers before script and target dispatch. Native player damage is not a replacement for the missing server NPC reaction chain.

N14. d32e61552 adds the callback order. aa6289e47 records the shared chance helper. The resolver marked NPCPain.h provisional, so the accepted roll block is the call and comparison in jkxJedi::ReactToPainSource (708481b57), reached from Pain. OpenJK retains the SP low-health callback precedence.

### Npc voice

2026-12-18. The Academy duelist plan now imports the saber cultist voice (53 samples). The Academy humanoid duelist definitions select the native figure generated from their GLA. Triggering spawner 196 on a Yavin1b save and killing the actor loaded voice_cultist1, its death shader and jk3_humanoid without missing joint warnings. Sound output was muted.

**JK2SP, JK3SP** Raven invokes speech directly to avoid dropped events and blocks the next line for five seconds by default. JKX filters cue type and camera state before checking the actor, team and voice channel. JKX addresses Raven’s overlapping teammate concern. Successful playback starts a default ten-to-fifteen-second actor delay and a team delay of at least four seconds or the clip length. These are separate from pain debounce.

**JK3MP** Codemp calls G_SpeechEvent directly with a per-NPC deadline and script talk filters. No corresponding multiplayer NPC cue dispatcher. Player bot text chat has a different lifetime.

33c290b8d separates alert suppression from combat suppression. The team deadline is a JKX policy, not inherited from the retail FIXME.

### Npc forward-gait

**JK2SP** SP movement selects a forward clip according to the held saber. JKX requires a recognized forward alias and treats a thrown blade as absent. Upper actions keep their own animation clock. Outcast uses the converted clip rate and a 100 ms blend on eligible gait and idle changes. Historical straight-line measurements do not establish planted contact during a turn.

**JK3SP** Academy selects dedicated dual and staff walks and runs. UpdateGait separates authored displacement from actual speed and changes a matching torso only when the clip and start time agree. At normal time Raven PM_SetAnimFinal caps adjusted playback at 0.75. OpenJK doubles that limit to 1.5. JKX follows OpenJK for these humanoid gaits before converting the 20 Hz reference rate. The change does not establish foot placement.

**JK3MP** MP pmove selects style-specific locomotion. The NPC SaberGait and GaitBlendTime entry points explicitly bypass multiplayer. No Academy MP NPC playback or ground contact result can be inferred from player prediction.

904ae8ff7 selects forward clips and ea859db70 sets blend boundaries. The older Kejim comparison used OpenJK Academy and should not be read as a measurement of the initial release.

### Npc avoidance

**JK2SP** Outcast sidesteps an obstruction and records failed edges to avoid route loops. Q4 builds a local obstacle path and may mark an AAS reach blocked. JKX admits eligible solid static models into candidate collection. A slide contact alone does not identify a failed route. Native steering has no one-to-one left or right debounce.

**JK3SP** Academy projects current steering and checks front and side collisions after selecting the actor to ignore. JKX supplies the active seek position to native obstacle avoidance. The local variable outcastMap checks for any campaign title. Academy therefore shares the expanded static obstacle set. Candidate choice and path execution differ from retail steering.

**JK3MP** Codemp keeps a preferred sidestep side for a short time to avoid oscillation. No server NPC steering route was found. The SP obstacle extension requires a campaign title.

NX02. 17e3abbbd records native path execution, while dc505dc90 traces the campaign selection boundary. Keep native path building and the JKX candidate extension together.

### Npc navigation-fire

**JK2SP, JK3SP** UpdateGoal rejects a missing or freed goal and clears completed travel. NPC_CheckAttack rolls against scaled aggression before checking shotTime. JKX separately gates combat during active scripted travel. The native policy requires a living, armed, active actor with navgoal_combat and excludes passive, wait and cinematic states. Cinematic orders and forced march select their own fire update. This permission gate does not replicate the complete attack roll.

**JK3MP** Codemp checks aggression and shotTime independently of movement completion. AllowNavGoalCombat explicitly rejects multiplayer.

NX03. The gate history includes 6521766f1 and the cinematic split in fe56e5d3e.

### Npc duel-fire

**JK2SP, JK3SP** Both mobile and emplaced retail shooters test the enemy and its opponent for equipped sabers. JKX resolves an AI opponent or the player’s inferred opponent before accepting infantry fire. The mobile path rejects the shot even with a clear muzzle. The emplaced reference points to the shared predicate for comparison only. No corresponding call was found on the mounted firing path.

**JK3MP** The codemp mounted check also rejects a shot into a saber fight. No active MP NPC gunner or mobile infantry dispatch connects the two-saber test.

The gate follows equipment identity (e4998693f). Raven explains that a deflection can threaten the other duelist. Keep the mounted case open.

### Npc droid-patrol

**JK2SP** UsesDroidBehavior filters living unscripted patrol, guard and default before goal handling. GroundThinkNPC and MouseThinkNPC divide patrol and backing. Forward 64/127 and a timed 100 ms reverse preserve the command distinction. Coverage stops at the two Outcast classes.

**JK3SP, JK3MP** NPC_BehaviorSet_Droid enters NPC_BSDroid_Default. Spin and pain precede the look flag selecting patrol or run. No Academy ground droid spawn path supplies the timed 2–4 s patrol chatter or run decision. OpenJK Academy SP changes the chatter channel from VOICE_ATTEN to AUTO.

JKX history links the default gate to 0329f950c, speed requests to 4ab8c533c and one-shot reverse steering to aa6289e47.

### Npc gonk

**JK2SP** NPC_Use becomes a local use event with a distinct donor balance and response. Spawn budgets 2000, 1875 or 1250 by difficulty. Transfer is bounded by the reserve and remaining capacity to 2500. The cue can play with no transfer.

**JK3SP** NPC_Use grants batteries and leaves unused capacity on the donor. JKX Spawn removes the actor outside Outcast SP, so Academy cannot replenish through this interaction.

5ddae2ff3 separates the cue from the transfer. Academy MP game/NPC_reactions.c NPC_Use leaves Add_Batteries commented in d71d53e and OpenJK despite the widened client check.

### Npc mouse

**JK2SP** Event_Activate creates one live script alias. Standing contact moves from ClientThink_real to the droid touch event. Grounded player contact with upward normal at least 0.7 requests zero-damage pain. NPC_Touch alone cannot explain this reaction.

**JK3SP, JK3MP** SP_NPC_Droid_Mouse requests the mouse archetype. NPC_Touch is the general touch path. No Academy mouse spawner and reaction path. The JKX activation gate is specific to Outcast SP.

See 85f5846 game/g_active.cpp:2281 and d71d53e game/g_active.cpp:5155 for the SP ground entity MOD_CRUSH pain dispatch. JKX 8d649d1c3 supplies the event and a92bf58ce gates activation.

### Npc droid-pain

**JK2SP** Damage remembers the attacker before mouse-specific pain and steering. DEMP doubles damage and shocks for four seconds. Projectile feedback lasts 450 ms. The R5 head-loss branch is absent.

**JK3SP, JK3MP** NPC_Droid_Pain dispatches by class, health and electrical damage. Academy has no equivalent class-specific response. Outcast mouse steering cannot stand in for R2 spin or R5 head loss.

JKX 3a745d83e retained the attacker. 245cb45cc restored projectile feedback.

### Npc specialist-astromech

**JK2SP, JK3SP, JK3MP** Default droid dispatch consumes local spin state before patrol and run. No R2 or R5 combat owner handles spin and the R5 low-health or electrical head reaction.

### Npc specialist-mark1

**JK2SP, JK3SP** Enemy presence selects attack before the patrol or idle fallback. Arm damage above 40 can remove the left blaster or right rocket option. JKX lacks the mechanical controller.

**JK3MP** In d71d53e the class call is commented and the AI file absent. OpenJK 260c59c2 restores dispatch and the indexed default. Arm damage above 40 can remove the left blaster or right rocket option. Missing relative to OpenJK only.

### Npc specialist-mark2

**JK2SP, JK3SP** Enemy presence selects attack before the patrol or idle fallback. Dropping, lowered and rising states govern shielding and slower upright fire. JKX lacks the mechanical controller.

**JK3MP** In d71d53e the class call is commented and the AI file absent. OpenJK 260c59c2 restores dispatch and the indexed default. Dropping, lowered and rising states govern shielding and slower upright fire. Missing relative to OpenJK only.

### Npc specialist-remote

**JK2SP, JK3SP, JK3MP** The Remote default selects Remote_Attack against an enemy and flight steering controls approach. No independent Remote owner maintains altitude, lateral evasion and firing. Probe execution belongs to another class.

### Npc specialist-assassin

**JK3SP** BubbleShield_Update runs before ordinary troop arbitration. Missing recharge up to 250, threshold above 100, two-second downtime and sight-dependent 4–5 second uptime. No death shutdown path.

### Npc specialist-saber-droid

**JK3SP** The class branch enters NPC_BSSD_Default and turns the saber on from shutdown before attack. No BOTH_TURNON, timed mechanical strike or medium ready recovery at weaponTime zero. Jedi decisions are independent.

### Npc probe-height

**JK2SP** ThinkNPC calls ProbeCombatHeight during pursuit. The Outcast correction leaves the inclusive eight-unit band alone, clamps error at sixteen and averages it with vertical speed.

**JK3SP, JK3MP** The Imperial probe behavior set requests combat altitude correction. JKX Spawn rejects this variant. The Outcast correction leaves the inclusive eight-unit band alone, clamps error at sixteen and averages it with vertical speed. No Academy probe executes that rule.

799a5af2e traces the caller. ProbeFlight.h supplies the arithmetic. Academy MP OpenJK rewrites NPC access through NPCS and the trap interface.

### Npc probe-strafe

**JK2SP** Visible target and expired deadline spend the pursuit turn on a random side. The clearance fraction must exceed 0.9. A blocked side still consumes the attempt.

**JK3SP, JK3MP** The Imperial probe behavior set requests lateral clearance. JKX Spawn rejects this variant. The clearance fraction must exceed 0.9. A blocked side still consumes the attempt. No Academy probe executes that rule.

7866cb679 uses TracePoint. Earlier evidence for rejection does not establish a full hull sweep.

### Npc probe-fire

**JK2SP** ThinkNPC delegates launch to FireBlaster and the native projectile. Outcast resolves the gun joint, offsets chest aim independently by 0–10 on X and Y and selects a hard bolt on skill two. Invalid attachment cancels fire.

**JK3SP, JK3MP** The Imperial probe behavior set requests chest-directed blaster fire. JKX Spawn rejects this variant. Outcast resolves the gun joint, offsets chest aim independently by 0–10 on X and Y and selects a hard bolt on skill two. Invalid attachment cancels fire. No Academy probe executes that rule.

### Npc probe-drop

**JK2SP** Pain passes damage flags and a downward trace to ProbeDrops. Primary DEMP forces a fall. Alternate or health below 30 requires full floor clearance.

**JK3SP, JK3MP** The Imperial probe behavior set requests electrical fall. JKX Spawn rejects this variant. Primary DEMP forces a fall. Alternate or health below 30 requires full floor clearance. No Academy probe executes that rule.

### Npc probe-hunt

**JK2SP** Hunt asks PathToGoal for the next step only after losing sight. Beyond 128 horizontal units a missing route aborts acceleration. A valid step records path yaw.

**JK3SP, JK3MP** The Imperial probe behavior set requests unseen pursuit. JKX Spawn rejects this variant. Beyond 128 horizontal units a missing route aborts acceleration. A valid step records path yaw. No Academy probe executes that rule.

OpenJK Academy SP discards the unused normalization result. The source comment claiming visible-only navigation contradicts the actual branch.

### Npc interrogator

**JK2SP** OnEnemyChange precedes pursuit. ThinkNPC gates the close strike on range, height, shot trace and deadline. The next attempt waits 500–3000 ms. Independent moving parts remain missing.

**JK3SP** Interrogator_Hunt and Interrogator_Melee separate approach from contact. The JKX Outcast-only spawn guard prevents both attack and moving-part feedback.

**JK3MP** d71d53e leaves the Interrogator call commented. OpenJK restores the class route. Missing relative to OpenJK. JKX refuses the MP spawn.

7e4bfa8b4 connects pursuit and the close trace. OpenJK Academy drops an unused distance assignment.

### Npc interrogator-death

**JK2SP** OnDeath calls native AI death, hides and schedules removal. Removal waits at least one second and allows the sound to finish. The walking fall is absent.

**JK3SP** Interrogator_die owns the terminal movement and feedback. No Academy Interrogator death route.

**JK3MP** d71d53e leaves the Interrogator call commented. OpenJK restores the class route. Missing relative to OpenJK. JKX refuses the MP spawn.

### Npc flying-sentry

**JK2SP** Sight starts a 250 ms opening. Fire succeeds seven times or loss of sight ends the burst. Damage checks actual health loss before DEMP interruption. Exposure lasts 500–2000 ms and shield recovery 2000–3500 ms. This review covers the phase loop only.

**JK3SP, JK3MP** Sentry_AttackDecision evaluates sight and advance before ranged attack. NPC_Sentry_Pain handles disruption. JKX rejects Academy flying sentries at spawn. Deployable fire does not fill the gap.

7e4bfa8b4 separates fire from shield state.

### Npc galak

**JK2SP** Spawn initializes armor. AdjustHealthByDamage consumes the shield-breaking strike and Think requires clearance before recharge. The depletion hit cannot spill into health. Generator damage can prevent a new shield. The full campaign outcome is separate from the verified shield. Raven 85f5846 and OpenJK codeJK2 NPC_BSGM_Attack switch to beam or lob based on generator damage, range and noLob timing. jkxGalakMech::Think (1ec7b49d0) only restores the shield on clearance and calls jkxNPC::Think. The dedicated attack loop and doom_shields encounter chain are absent.

**JK3MP** The d71d53e dispatcher asserts on GALAKMECH. OpenJK calls NPC_BSGM_Default. Missing relative to OpenJK. An Outcast shield implementation does not supply an Academy MP encounter.

1ec7b49d0 introduced the thrown-saber shield boundary. The attack comparison maps only the recharge decision.

### Npc portable-target

**JK2SP, JK3SP** Cmd_UseSentry_f checks inventory and Place before consuming a charge. Think schedules Track at 100 ms after deployment. FindEnemy selects the closest visible damageable actor in PVS within radius, excluding the deployer. Actor filtering limits equivalence to retail entity scans.

**JK2MP, JK3MP** UseSentry requests PlaceMP on the server. ThinkMP validates owner, instance and team before retaining or reacquiring. The server turns and fires through the deployer. PVS and visibility gate acquisition. This does not establish every Academy team or non-actor target filter.

b9e055805 retained title on placement. 8222b613e split MP control and 87ca3c616 updated teardown feedback.

### Npc specialist-seeker-ai

**JK2SP** NPC_BSSeeker_Default switches between attack and owner follow. No Outcast SP seeker controller. The MP holdable cannot supply the SP NPC.

**JK3SP** Use deploys the personal seeker. Think drops invisible enemies, scans every 500 ms and pursues or orbits the player. Within 80 units near the owner it circles at radius 56. A blocked approach requests an AAS step. This covers the personal device only.

**JK3MP** NPC_BSSeeker_Default also serves airborne Fett and follows the owner on fallback. No Academy MP NPC support cycle. The player holdable is a different decision.

95aef4d58 traces the Academy specialist implementation. The original MP player-zero exception requires separate review against OpenJK before porting.

### Npc specialist-dispatch

**JK2SP** ThinkNPC retains scripted and forced orders ahead of autonomous infantry. Outcast uses class owners rather than a universal live weapon and class switch.

**JK3SP** State_Trooper acquires an enemy before testing Fett, rocket, formation, ranged and Tusken in order. Forced march and scripted fire bypass this chain. The first accepted request consumes the turn. No general mechanical actor switch.

**JK3MP** NPC_RunBehavior also dispatches Academy MP NPCs. Bot command generation does not implement this NPC selector.

253b17a21 traces scripted takeover. The three inline specialists below use the exact State_Trooper call condition as their tracked boundary. Their included bodies have no independent non-provisional resolver target. A change inside an include still needs manual review.

### Npc specialist-tusken

**JK3SP** NPC_RunBehavior routes alternate rifle to sniper and normal rifle or staff to Tusken. JKX lets an ordinary ranged decision fall through to TuskenAttackJK3. Distance and unseen time feed the close weapon request. The original post-dispatch charm and taunt branches remain outside this match.

2d7344133 connects the close request with Noghri routing.

### Npc specialist-noghri

**JK3SP** The stick bypasses formation and specialist ranged dispatch. UsesAlternateFire tests the live attack after ordinary infantry selection. Inside 48 units the stick requests close contact. This does not account for the original G_CheckCharmed after dispatch.

95d93b942 distinguishes cinematic firing from this autonomous branch.

### Npc specialist-sniper

**JK2SP** The named Outcast default dispatches its own combat and fallback routines. Ordinary infantry shooting does not run the Academy-only specialist decision.

**JK3SP** State_Trooper calls RangedAttackJK3 after formation declines. Blocked fire can request a routed combat point. Inside 128 the target approach can break scope. Beyond 256 the unscoped disruptor can request it. Target sampling and readiness gate the shot. Exact position scoring remains unverified.

**JK3MP** The Academy MP NPC default is independent of human and bot firing. No MP specialist dispatch to the SP-only decision.

ec66b71a4 traces blocked pursuit. 5346e3a25 distinguishes a visible target from a clear firing lane. The SP default entry bodies are unchanged in the pinned OpenJK comparison.

### Npc specialist-grenadier

**JK2SP** The named Outcast default dispatches its own combat and fallback routines. Ordinary infantry shooting does not run the Academy-only specialist decision.

**JK3SP** State_Trooper calls RangedAttackJK3 after formation declines. Blocked fire can request a routed combat point. Clear approach below 128 permits melee unless the target has an active saber. A clear shot below 1024 horizontal units permits holding. Otherwise pursue. Exact position scoring remains unverified.

**JK3MP** The Academy MP NPC default is independent of human and bot firing. No MP specialist dispatch to the SP-only decision.

ec66b71a4 traces blocked pursuit. 5346e3a25 distinguishes a visible target from a clear firing lane. The SP default entry bodies are unchanged in the pinned OpenJK comparison.

### Npc specialist-troop

**JK3SP** NPC_IsTrooper tests SCF_NO_GROUPS positively. TrooperThinkJK3 recomputes eligibility before assigning slots. Unarmed, saber, Tusken and stick carriers bypass formation. Hazard spacing and rear flank orders use the live roster.

369209724 establishes the flag rule and d06efde7f adds reserved flank points. OpenJK retains the positive gate.

### Npc specialist-rocket

**JK3SP** RocketTrooperJK3 declines disarmed and riding-goal actors. Grounded officers start flight. Without jet time CheckJetJump can yield back to infantry. Airborne hidden targets beyond 256 horizontal units can request pursuit. This covers the transition and leaves full patrol equivalence open.

4f637774a separates air pursuit from ground routing. d54677cdc handles blocked flight.

### Npc specialist-bounty

**JK3SP** Boba_Update precedes surrender, flight and ground selection in Raven. BobaUpdate runs before rocket and formation decisions in JKX. Below one tenth health a routed escape can arm bobaFlee. Active flame requires the torso state. The original airborne Seeker fallback is not a separate JKX NPC controller.

a9399f8d4 links flame to posed attachments. e67bfe263 covers knockdown handling. OpenJK supplies explicit trace arguments while retaining the source update order.

### Npc specialist-howler

**JK2SP, JK3MP** NPC_BSHowler_Default selects combat, patrol or idle. No matching JKX controller in this variant. The richer Academy SP sonic and escape branches are gated.

**JK3SP** State_Howler yields to scripts and cinematics. Pain and attack deadlines precede enemy acquisition. Expired flee tests visibility before returning to combat. Sight makes the Howler berserk. Otherwise it rests for 3–10 seconds. Visible grounded attacks use 54 units for downed targets and 128 otherwise. Timer-only retreat can differ when Raven aborts a failed escape early.

16129531f introduced autonomous attacks. 19d36bdfa restored the sonic response. These commits do not establish attack timing in the simpler Outcast or Academy MP default.

### Npc specialist-mine-monster

**JK2SP, JK3SP, JK3MP** The class switch routes to MineMonster_Combat with an enemy and patrol or idle otherwise. No JKX ambush, strike or recovery state. Squad and Drain class exclusions do not drive an actor.

### Npc specialist-wampa

**JK3SP** NPC_BSWampa_Default checks grab and drop state before resuming pursuit. No JKX carry attachment or interrupted release. A Force immunity check cannot restore victim collision.

Academy MP game/NPC_AI_Wampa.c NPC_BSWampa_Default enters independent melee combat in d71d53e and OpenJK. Neither supplies the SP Wampa_TryGrab and Wampa_CheckDropVictim sequence. The exclusion covers that sequence alone.

### Npc specialist-rancor

**JK3SP** NPC_BSRancor_Default checks animation damage, breath and victim release before normal combat. No JKX grab, eating transition or victim restoration. Reactions to the class name are separate.

**JK3MP** Rancor_Crush and drop checks precede ordinary Rancor combat. No MP controller to retain a held victim or release it when interrupted.

### Npc specialist-mutant

**JK3SP** SPF_RANCOR_MUTANT permits reacquiring the player after losing other targets. The SP owner also processes fire breath. No JKX mutant attack and fallback path. The ordinary Rancor mapping cannot establish variant immunity.

Academy MP game/NPC_AI_Rancor.c NPC_BSRancor_Default lacks the mutant selection in d71d53e and OpenJK. Its base creature remains independently in scope.

### Npc specialist-sand-creature

**JK3SP** NPC_BSSandCreature_Default checks breach timing, contents and pain before chasing, hunting or sleeping. No JKX vibration tracking, emergence or captive release. Naming the class in threat selection does not provide these operations.

### Npc specialist-kothos

**JK3SP** ThinkNPC enters UpdateTwinsJK3 before ordinary blade work. Rosh waits at one health with a living partner. A ready twin requires a clear trace within 256 units. Pulses restore 1 + twice skill through 4 + three times skill, capped at maximum. The hundredth pulse resets the count and waits 5–10 seconds. Protection of the healer skips easy. OpenJK retains the original roll despite the imprecise range comment.

522ec2546 introduced both the Jedi early return and Kothos.inl. The descriptor covers the call in ThinkNPC. Review the included UpdateTwinsJK3 body separately on edits.

### Npc specialist-kothos-power

Both d71d53e and OpenJK 260c59c2 comment out the chargeMeUp branch calling Kothos_PowerRosh in Jedi_InSpecialMove. An unused definition provides no passive supply obligation. No other variant dispatches twin support.

### Npc specialist-kothos-retreat

**JK3SP** KothosOrder prioritizes healing then tests danger within 128 + 64 per skill level. A distant or occluded partner prompts regrouping. JKX moves 128 units away on the horizontal plane. Raven evades, avoids collisions with the leader and returns failure after over one second blocked. The JKX retreat lacks this explicit failure return.

522ec2546 introduced both the Jedi early return and Kothos.inl. The descriptor covers the call in ThinkNPC. Review the included UpdateTwinsJK3 body separately on edits.

#### Source discrepancies and proposed checks

These checks remain unrun in the compilation-only pass. Rows without a target use the responsibility ID until a counterpart exists.

| Block or responsibility | Variant | Condition and expected observation |
|---|---|---|
| `npc.specialist-kothos-retreat.sp.1` | JK3SP | Block the route away from a nearby attacker with healing unavailable. Compare the return at 1000 and 1001 ms. The current unconditional success can keep support in control after Raven would relinquish retreat. Check leader avoidance separately. |
| `npc.specialist-howler.sp.1` | JK3SP | Reject escape with the flee timer still running. Raven can end flight early. JKX raises aggression but waits, potentially delaying the attack. Repeat with and without sight and compare the first berserk or standing decision. |
| `npc.specialist-bounty.sp.1` | JK3SP | During jet flight lose sight, then reacquire. Compare the selected owner and first turn with Raven’s aerial fallback before reusing personal seeker steering. |
| `npc.specialist-noghri.sp.1` | JK3SP | Expire charm during a stick attack inside 48 units. Check allegiance after infantry dispatch independently of melee contact. |
| `npc.interrogator-death.sp.1` | JK2SP | Destroy a hovering actor with space below it. Compare the last visible pose and fall with immediate hiding while sound completes. |
| `npc.droid-pain.sp.1`, `npc.specialist-astromech` | Both SP | Requires an actual R5. Compare ordinary hits around 30 health with electrical damage and check head visibility before patrol resumes. Mouse steering cannot exercise the branch. |
| `npc.specialist-wampa`, `npc.specialist-rancor` | JK3SP | Requires creature controllers and attachment joints. Interrupt a live grab, then check victim collision, parent and freedom of movement before the next attack. |

### Native NPC context discovery

Source review across both SP games and Academy MP, plus the two MP walker hitbox implementations. No runtime credit or assumption of an active Academy MP NPC roster.

- Raven saves and restores the current NPC, AI state, client and command when nesting decisions such as Academy grip or drain. Q4 already dispatches [Think](../../src/game/ai/AI.cpp "idAI::Think") on an entity. [JKX Think](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Think") and [ThinkNPC](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ThinkNPC") apply actor-local policy. [RestoreCharm](../../src/game/jkx/ai/NPC.cpp "jkxNPC::RestoreCharm") handles temporary allegiance on expiry or death. Native [SetEnemy](../../src/game/ai/AI.cpp "idAI::SetEnemy") has additional JKX target locking. Review Raven replacement, confusion and turret exceptions separately.
- At openQ4 `9453fe45b`, [PointReachableAreaNum](../../src/game/ai/AI_Move.cpp "idAI::PointReachableAreaNum") supplies a reachable area on demand in place of caching the nearest player waypoint. This covers position lookup only. [StopMove](../../src/game/ai/AI_Move.cpp "idAI::StopMove") clears command, goal and area on cancellation. Resolverator traces include enemy and waypoint order cleanup. [PathToGoal](../../src/game/ai/AI_Move.cpp "idAI::PathToGoal") computes a route for movement and hunt callers. Academy `NAV::HasPath` checks retained path state, so its equivalence remains unresolved. [CheckObstacleAvoidance](../../src/game/ai/AI_Move.cpp "idAI::CheckObstacleAvoidance") serves animation, flying and sliding movement. Route danger decay and clearing blocked edges require independent review.
- [ReleaseCombatPoint](../../src/game/ai/AI_Move.cpp "idAI::ReleaseCombatPoint") is a JKX addition in SDK code. It checks occupant identity, stops a matching move and clears retry state. Compare Raven's last failed point before claiming identical retries. Group refresh in `jkx/ai/Squad.cpp` prunes dead actors and adjusts rank contributions. Outcast SP and Academy MP contain officer loss reactions. Academy SP's particular `AI_GroupMemberKilled` hook is empty. Excluding that hook leaves ordinary morale changes in scope.
- [PilotMasterUpdate](../../src/game/jkx/jk3sp/vehicle/Pilot.inl "jkxNPC::PilotMasterUpdate") runs for eligible living Academy pilots during actor think. Trigger admission by pilot count is separate. [FlyStopJK3](../../src/game/jkx/jk3sp/ai/RocketTrooper.inl "jkxStormtrooper::FlyStopJK3") handles SP trooper flight shutdown. MP Boba gravity, deadlines and sound still require review. Both MP `ATST_ManageDamageBoxes` bodies need distinct head and leg collision ownership checked independently of SP walkers.
- Additional candidates separate animation locks, skeleton selection, surface tilt, gaze, Mark I death, Boba dust and fighter landing from general actor execution. `InFront` requires caller-specific review of AI and Force thresholds. Developer displays, animation dumps and inert removal hooks supply no gameplay decisions.

## Consolidated discovery scope

### Scope npc-alert-renewal

**Republish persistent threats after alert clearing** · `npc.alert-renewal`

Reinsertion determines which threats remain discoverable on the next scan. The pool separately ranks the surviving alerts.

- **JK2SP** · applies · Danger from a settled thermal, pushed objects and active saber sight must survive clearing the alert pool. `game/g_main.cpp:G_CheckSpecialPersistentEvents`
- **JK2MP** · excluded · The MP frame path lacks this SP persistent-event refresh pass.
- **JK3SP** · applies · Danger from a settled thermal, pushed objects and active saber sight must survive clearing the alert pool. `game/g_main.cpp:G_CheckSpecialPersistentEvents`
- **JK3MP** · excluded · The MP frame path lacks this SP persistent-event refresh pass.

Discovery evidence in [frame and lifetime discovery](jkx-modes-source-inventory.md#frame-and-lifetime-discovery).

### Scope npc-animation-library

**Bind an NPC animation library to its skeleton** · `npc.animation-library`

Library resolution precedes both clip selection and channel requests.

- **JK2SP** · applies · Resolve actor animation configuration from model skeleton and Academy character substitution. `game/NPC_stats.cpp:G_LoadAnimFileSet`
- **JK2MP** · excluded · Outcast MP lacks the campaign NPC behavior path.
- **JK3SP** · applies · Resolve actor animation configuration from model skeleton and Academy character substitution. `game/NPC_stats.cpp:G_LoadAnimFileSet`
- **JK3MP** · applies · G_ParseAnimFileSet supplies the actor configuration filename to BG_ParseAnimationFile. `game/NPC_stats.c:G_ParseAnimFileSet`

Discovery evidence in [native npc context discovery](jkx-npc-source-inventory.md#native-npc-context-discovery).

### Scope npc-death-alert

**Recruit nearby allies against a killer** · `npc.death-alert`

The death event selects recipients and an attacker before ordinary enemy updates.

- **JK2SP** · applies · Select nearby allies to acquire the attacker after a death, separate from general alerts. `game/g_combat.cpp:G_DeathAlert`, `game/g_combat.cpp:G_AlertTeam`
- **JK2MP** · excluded · Outcast MP lacks the campaign NPC behavior path.
- **JK3SP** · applies · Select nearby allies to acquire the attacker after a death, separate from general alerts. `game/g_combat.cpp:G_DeathAlert`, `game/g_combat.cpp:G_AlertTeam`
- **JK3MP** · applies · Select nearby allies to acquire the attacker after a death, separate from general alerts. `game/g_combat.c:G_DeathAlert`, `game/g_combat.c:G_AlertTeam`

Discovery evidence in [lethal hit discovery](jkx-combat-source-inventory.md#lethal-hit-discovery).

### Scope npc-desired-speed

**Approach the requested NPC gait speed** · `npc.desired-speed`

Acceleration towards a chosen speed precedes movement integration and locomotion playback.

- **JK2SP** · applies · Derive desired walk or run speed from NPC stats and class, then approach it with authored acceleration. Keep gait clip selection separate. `game/g_active.cpp:NPC_Accelerate`, `game/g_active.cpp:NPC_GetRunSpeed`, `game/g_active.cpp:NPC_GetWalkSpeed`
- **JK2MP** · excluded · Outcast MP lacks the campaign NPC behavior path.
- **JK3SP** · applies · Derive desired walk or run speed from NPC stats and class, then approach it with authored acceleration. Keep gait clip selection separate. Academy branches on NPC and vehicle movement before scaling desired speed. Player-specific restrictions need a separate comparison. `game/g_active.cpp:NPC_Accelerate`, `game/g_active.cpp:NPC_GetRunSpeed`, `game/g_active.cpp:NPC_GetWalkSpeed`, `game/g_active.cpp:ClientAlterSpeed`
- **JK3MP** · applies · Derive desired walk or run speed from NPC stats and class, then approach it with authored acceleration. Keep gait clip selection separate. `game/g_active.c:NPC_Accelerate`, `game/g_active.c:NPC_GetRunSpeed`, `game/g_active.c:NPC_GetWalkSpeed`

Discovery evidence in [native active motion discovery](jkx-player-source-inventory.md#native-active-motion-discovery).

### Scope npc-enemy-assignment

**Apply enemy replacement and its side effects** · `npc.enemy-assignment`

Target assignment can change more state than the pointer consumed by pursuit.

- **JK2SP** · applies · Review enemy assignment, target eligibility and replacement side effects before equating native SetEnemy with Raven. `game/NPC_combat.cpp:G_SetEnemy`
- **JK2MP** · excluded · Outcast MP G_SetEnemy in g_items.c belongs to deployable turret targeting and does not run the NPC replacement path.
- **JK3SP** · applies · Review enemy assignment, target eligibility and replacement side effects before equating native SetEnemy with Raven. `game/NPC_combat.cpp:G_SetEnemy`
- **JK3MP** · applies · Review enemy assignment, target eligibility and replacement side effects before equating native SetEnemy with Raven. `game/NPC_combat.c:G_SetEnemy`

Discovery evidence in [native npc context discovery](jkx-npc-source-inventory.md#native-npc-context-discovery).

### Scope npc-interest-gaze

**Select a visible interest point for idle gaze** · `npc.interest-gaze`

Autonomous local interest has a distinct selection rule from authored watch targets.

- **JK2SP** · applies · Review nearest visible local interest selection and the resulting gaze independently of scripted look orders. `game/NPC_senses.cpp:G_FindLocalInterestPoint`
- **JK2MP** · excluded · Outcast MP lacks the campaign NPC behavior path.
- **JK3SP** · applies · Review nearest visible local interest selection and the resulting gaze independently of scripted look orders. `game/NPC_senses.cpp:G_FindLocalInterestPoint`
- **JK3MP** · applies · Review nearest visible local interest selection and the resulting gaze independently of scripted look orders. `game/NPC_senses.c:G_FindLocalInterestPoint`

Discovery evidence in [native npc context discovery](jkx-npc-source-inventory.md#native-npc-context-discovery).

### Scope npc-mark1-death

**Select Mark I terminal animation and sound** · `npc.mark1-death`

Terminal presentation fires on death independently of surviving weapon components.

- **JK2SP** · applies · Check Mark I death animation and randomized sound selection independently of component failure. `game/AI_Mark1.cpp:Mark1_die`
- **JK2MP** · excluded · Outcast MP lacks the campaign NPC behavior path.
- **JK3SP** · applies · Check Mark I death animation and randomized sound selection independently of component failure. `game/AI_Mark1.cpp:Mark1_die`
- **JK3MP** · excluded · Mark1_die survives in NPC_AI_Mark1.c with its registration commented out. No active caller was found.

Discovery evidence in [native npc context discovery](jkx-npc-source-inventory.md#native-npc-context-discovery).

### Scope npc-match-player-weapon

**Mirror player equipment on eligible followers** · `npc.match-player-weapon`

The companion flag and camera guard control when to copy the weapon.

- **JK2SP** · applies · A flagged companion mirrors the player weapon outside camera ownership. Verify which authored profiles set the flag. `game/g_active.cpp:G_NPCMunroMatchPlayerWeapon`
- **JK2MP** · excluded · The MP actor path lacks the SP companion mirroring flag decision.
- **JK3SP** · applies · A flagged companion mirrors the player weapon outside camera ownership. Verify which authored profiles set the flag. `game/g_active.cpp:G_NPCMunroMatchPlayerWeapon`
- **JK3MP** · excluded · The MP actor path lacks the SP companion mirroring flag decision.

Discovery evidence in [native active equipment discovery](jkx-player-source-inventory.md#native-active-equipment-discovery).

### Scope npc-mp-flight-stop

**Clear Boba Fett flight state on interruption or death** · `npc.mp-flight-stop`

Death cleanup must release flight even when there will be no next tactical update.

- **JK2SP** · excluded · The Outcast roster has no Boba Fett jetpack path.
- **JK2MP** · excluded · The Outcast roster has no Boba Fett jetpack path.
- **JK3SP** · applies · Death dispatches JET_FlyStop to Boba_FlyStop to release flight. `game/AI_BobaFett.cpp:Boba_FlyStop`
- **JK3MP** · applies · Audit MP Boba gravity restoration, flight timers and looping sound on stopping flight. `game/NPC_AI_Jedi.c:Boba_FlyStop`

Discovery evidence in [native npc context discovery](jkx-npc-source-inventory.md#native-npc-context-discovery).

### Scope npc-officer-loss

**Apply squad morale consequences on officer loss** · `npc.officer-loss`

Death notification and the resulting group response have independent eligibility.

- **JK2SP** · applies · Check rank-dependent group morale and retreat decisions after a member dies. `game/AI_Utils.cpp:AI_GroupMemberKilled`
- **JK2MP** · excluded · Outcast MP lacks the campaign NPC behavior path.
- **JK3SP** · excluded · AI_GroupMemberKilled has a commented-out body even though the call survives.
- **JK3MP** · applies · Check rank-dependent group morale and retreat decisions after a member dies. `game/NPC_AI_Utils.c:AI_GroupMemberKilled`

Discovery evidence in [native npc context discovery](jkx-npc-source-inventory.md#native-npc-context-discovery).

### Scope npc-route-clearance

**Revalidate route edges when a blocker clears** · `npc.route-clearance`

Changes to the navigation graph outlive a steering decision.

- **JK2SP** · applies · G_RunFrame polls failed edges. CheckFailedEdge retries a hull test after the deadline and allows the graph to recover without a scripted removal notification. `game/g_navigator.cpp:CNavigator::CheckFailedEdge`
  - JKX `bfbc90e79` · partial · AnimMove passes a goal reach to CheckObstacleAvoidance. The inherited manager (9453fe45b) reopens blocked reaches after blocker loss, movement or five seconds. CheckFailedEdge instead retries a PVS and hull trace with an unlocked-door exception. `npc.route-clearance.sp.decision`
- **JK2MP** · excluded · Outcast bot waypoints have no campaign NPC edge invalidation state.
- **JK3SP** · applies · Verify when formerly blocked edges become usable after their blocking entity clears. `game/g_navigator.cpp:NAV::WayEdgesNowClear`
- **JK3MP** · applies · G_RunFrame calls Nav_CheckAllFailedEdges. The server navigator checks PVS and traces the edge with the actor hull before clearing a failure. `game/g_main.c:G_RunFrame`
  - JKX `bfbc90e79` · blocked · The inherited rvAIManager can reopen reaches on a server, but the campaign spawner rejects MP and no Academy NPC route producer was traced for the g_allowNPC and d_altRoutes path. Bot waypoints are separate.

Discovery evidence in [native npc context discovery](jkx-npc-source-inventory.md#native-npc-context-discovery).
- **JK3MP** · missing. G_InitGame loads navigation by checksum and links combat points. G_RunFrame checks failed edges under g_allowNPC. BotRoute (419d842d5) reads .wnt trails, with no server NPC graph loader, cost recovery or combat-point bootstrap.

### Scope npc-route-danger

**Decay actor-local route danger** · `npc.route-danger`

An actor can reconsider a route as its danger memory fades even if collision is unchanged.

- **JK2SP** · excluded · The navigator retries failed edges and nodes. Alert events do not accumulate a per-actor danger cost on route segments.
- **JK2MP** · excluded · Bot waypoint costs do not consume the SP actor danger memory.
- **JK3SP** · applies · Review actor-local route danger decay and its effect on subsequent path selection. `game/g_navigator.cpp:NAV::DecayDangerSenses`
- **JK3MP** · excluded · The server tracks failed edges. dangerTime feeds enemy awareness after hostile actions and does not decay a route cost for individual actors.

Discovery evidence in [native npc context discovery](jkx-npc-source-inventory.md#native-npc-context-discovery).

## JKX reverse discovery of companion and seeker targeting

[FindEnemy](../../src/game/jkx/sp/ai/Seeker.cpp "jkxSeeker::FindEnemy") compares squared 3D distances with a strict less-than test. Academy Seeker_FindEnemy uses horizontal distance and replaces on ties. Test two visible enemies with different elevations and a second pair at equal horizontal range. This affects target choice independently of navigation. The campaign NPC path is distinct from the multiplayer device. The [reverse register](../../tools/jkx/sourcemap-db/) also separates the scout arrival decision from the delay before scouting.

## JKX reverse scope

### Reverse npc-boba-flame

**Sustain flame attacks and apply damage** · `npc.boba-flame`

Tactical selection and escape belong to npc.specialist-bounty. Here the torso hold, trace cadence and target damage persist after selection. JKX throttles sweeps to 100 ms.

- **JK2SP** · excluded · Outcast SP has no Boba Fett combat class or corresponding AI_Jedi fallback.
- **JK2MP** · excluded · Outcast MP has no Boba Fett NPC combat dispatcher.
- **JK3SP** · applies · Boba_Tactics and Boba_Flee sustain close attacks and release the flame loop. `game/AI_BobaFett.cpp:Boba_DoFlameThrower`, `game/AI_BobaFett.cpp:Boba_FireFlameThrower`, `game/AI_BobaFett.cpp:Boba_StopFlameThrower`
- **JK3MP** · applies · Boba_FireDecide uses close range and FOV or a running flame timer. The server draws 20 to 30 damage. `game/NPC_AI_Jedi.c:Boba_FireDecide`, `game/NPC_AI_Jedi.c:Boba_DoFlameThrower`, `game/NPC_AI_Jedi.c:Boba_FireFlameThrower`

JKX caller evidence in `reverseDiscovery` under `npc.boba-flame` covers `jk3sp`.

### Reverse npc-boba-knockdown

**Resist knockdown or select a directional evasion** · `npc.boba-knockdown`

A successful resistance can preserve push momentum. JKX chooses roll or flip only after the external impulse and restores the crouch hull if pose acquisition fails.

- **JK2SP** · excluded · Outcast SP has no Boba Fett combat class or corresponding AI_Jedi fallback.
- **JK2MP** · excluded · Outcast MP has no Boba Fett NPC combat dispatcher.
- **JK3SP** · applies · The saber Force-knockdown path checks flight and directional evasion before allowing a fall. `game/wp_saber.cpp:WP_ForceKnockdown`, `game/AI_BobaFett.cpp:Boba_StopKnockdown`
- **JK3MP** · excluded · NPC_AI_Jedi defines Boba_StopKnockdown but no codemp caller invokes it. Boba_FireDecide does not establish a knockdown path.

JKX caller evidence in `reverseDiscovery` under `npc.boba-knockdown` covers `jk3sp`.

### Reverse npc-boba-survival

**Keep Boba alive and extend early escape windows** · `npc.boba-survival`

Preserve the lethal damage floor and encounter-count bonus separately from ordinary pursuit and escape selection in npc.specialist-bounty.

- **JK2SP** · excluded · Outcast SP has no Boba Fett combat class or corresponding AI_Jedi fallback.
- **JK2MP** · excluded · Outcast MP has no Boba Fett NPC combat dispatcher.
- **JK3SP** · applies · Spawn sets FL_UNDYING. Boba_Update adds one second of surrender time per encounter short of six. `game/NPC_spawn.cpp:NPC_SetMiscDefaultData`, `game/g_combat.cpp:G_Damage`, `game/AI_BobaFett.cpp:Boba_Update`
- **JK3MP** · excluded · NPC_SetMiscDefaultData grants levitation and script flags but lacks the SP undying flag and serial retreat bonus.

JKX caller evidence in `reverseDiscovery` under `npc.boba-survival` covers `jk3sp`.

### Reverse npc-footstep-alert

**Emit AI sound and sight alerts on footfalls** · `npc.footstep-alert`

player.stride owns audible steps and npc.alert-pool ranks existing events. Emission chooses alert sense and severity from locomotion and immersion. Check Academy-only low-level notices independently.

- **JK2SP** · applies · Running, ladder and water steps emit campaign alerts with depth-specific sound and sight significance. `game/bg_pmove.cpp:PM_Footsteps`
- **JK2MP** · excluded · Outcast predictable footsteps and bot hearing do not implement the SP sight and sound alert pair.
- **JK3SP** · applies · The Academy SP footstep path also emits short-range minor alerts and passes additional sound policy flags. `game/bg_pmove.cpp:PM_Footsteps`
- **JK3MP** · excluded · Server footstep events do not directly emit the campaign AddSoundEvent and AddSightEvent pair.

JKX caller evidence in `reverseDiscovery` under `npc.footstep-alert` covers `jk2sp`, `jk3sp`.

### Reverse npc-hazard-throw

**Resist Force throws and choose stumble direction** · `npc.hazard-throw`

The living Hazard trooper intercepts ForceThrow before ordinary knockback. The direction uses front alignment and push versus pull at rank three. Boba has separate resistance.

- **JK2SP** · excluded · Outcast ForceThrow has no Hazard receiver.
- **JK2MP** · excluded · Outcast MP applies player Force interactions without Hazard NPCs.
- **JK3SP** · applies · Living Hazard targets leave the generic throw loop after the dedicated response. `game/wp_saber.cpp:ForceThrow`, `game/wp_saber.cpp:WP_ForceThrowHazardTrooper`
- **JK3MP** · excluded · The codemp Force path has no WP_ForceThrowHazardTrooper receiver.

JKX caller evidence in `reverseDiscovery` under `npc.hazard-throw` covers `jk3sp`.

### Reverse npc-howler-contact

**Resolve Howler attack contacts** · `npc.howler-contact`

Keep attack selection under npc.specialist-howler. Contact decides which victim is struck by a timed bite or tongue trace. JKX requires both tongue joints and rejects same-species hits.

- **JK2SP** · applies · The older Howler attacks the current enemy with a timed five-damage trace. `game/AI_Howler.cpp:Howler_Attack`, `game/AI_Howler.cpp:Howler_TryDamage`
- **JK2MP** · excluded · Outcast MP has no Howler AI or timed creature contact.
- **JK3SP** · applies · The attack and downed-target paths test separate forward and extended tongue segments. `game/AI_Howler.cpp:Howler_Attack`, `game/AI_Howler.cpp:Howler_TryDamage`, `game/AI_Howler.cpp:Howler_Combat`
- **JK3MP** · applies · The server NPC attacks its enemy with the older five-damage path without the Academy SP tongue branch. `game/NPC_AI_Howler.c:Howler_Attack`, `game/NPC_AI_Howler.c:Howler_TryDamage`

JKX caller evidence in `reverseDiscovery` under `npc.howler-contact` covers `jk3sp`.

### Reverse npc-howler-pain

**Interrupt Howler attacks and choose a pain response** · `npc.howler-pain`

Unlike npc.howler-pursuit or ordinary npc.pain, this callback decides whether to cancel an attack, grant immunity or change the creature temperament.

- **JK2SP** · applies · Hits of at least ten remove attacking and set 2900 ms of pain. `game/NPC_spawn.cpp:NPC_PainFunc`, `game/AI_Howler.cpp:NPC_Howler_Pain`
- **JK2MP** · excluded · Outcast MP lacks a Howler pain callback.
- **JK3SP** · applies · Berserk, low health and escape decisions alter the reaction and interrupt the active howl. `game/NPC_spawn.cpp:NPC_PainFunc`, `game/AI_Howler.cpp:NPC_Howler_Pain`
- **JK3MP** · applies · The server registers the ten-damage, 2900 ms reaction rather than the SP temperament branches. `game/NPC_spawn.c:NPC_PainFunc`, `game/NPC_AI_Howler.c:NPC_Howler_Pain`

JKX caller evidence in `reverseDiscovery` under `npc.howler-pain` covers `jk3sp`.

### Reverse npc-howler-sonic

**Apply radial howl damage and sonic holds** · `npc.howler-sonic`

The radius, inner damage zone, victim hold and interruption cleanup are observable after npc.specialist-howler chooses an attack.

- **JK2SP** · excluded · Howler_Attack only invokes contact damage.
- **JK2MP** · excluded · Outcast MP has no Howler attacks.
- **JK3SP** · applies · The SP attack excludes other Howlers, damages the inner zone and interrupts its sound on pain. `game/AI_Howler.cpp:Howler_Howl`, `game/AI_Howler.cpp:Howler_Attack`, `game/AI_Howler.cpp:NPC_Howler_Pain`
- **JK3MP** · excluded · NPC_AI_Howler only runs the contact attack and has no radial howl.

JKX caller evidence in `reverseDiscovery` under `npc.howler-sonic` covers `jk3sp`.

### Reverse npc-howler-voice

**Schedule idle and combat Howler calls** · `npc.howler-voice`

Chatter and the damaging sonic attack have separate deadlines. JKX reserves the voice channel while the howl owns it.

- **JK2SP** · excluded · NPC_BSHowler_Default has no dedicated speaking timer.
- **JK2MP** · excluded · Outcast MP lacks a Howler voice dispatcher.
- **JK3SP** · applies · Movement and combat context choose sounds and speaking intervals. `game/AI_Howler.cpp:NPC_BSHowler_Default`, `game/AI_Howler.cpp:Howler_ClearTimers`
- **JK3MP** · excluded · The codemp Howler dispatcher lacks the SP speaking timer.

JKX caller evidence in `reverseDiscovery` under `npc.howler-voice` covers `jk3sp`.

### Reverse npc-jet-cycle

**Start powered flight and gate repeat activation** · `npc.jet-cycle`

Own recharge admission and flight duration here. Keep forced shutdown under npc.mp-flight-stop and ordinary tactical mode choice under npc.specialist-rocket and npc.specialist-bounty.

- **JK2SP** · excluded · Outcast SP has no Boba Fett combat class or corresponding AI_Jedi fallback.
- **JK2MP** · excluded · Outcast MP has no Boba Fett NPC combat dispatcher.
- **JK3SP** · applies · Rocket troopers receive indefinite pack time while Boba receives a 3 to 10 second window. Both reset recharge on stop. `game/AI_RocketTrooper.cpp:RT_FlyStart`, `game/AI_BobaFett.cpp:Boba_FlyStart`, `game/AI_RocketTrooper.cpp:RT_FlyStop`, `game/AI_BobaFett.cpp:Boba_FlyStop`
- **JK3MP** · applies · Boba alone starts timed flight subject to jetRecharge. Death clears gravity overrides. `game/NPC_AI_Jedi.c:Boba_FireDecide`, `game/NPC_AI_Jedi.c:Boba_FlyStart`, `game/NPC_AI_Jedi.c:Boba_FlyStop`

JKX caller evidence in `reverseDiscovery` under `npc.jet-cycle` covers `jk3sp`.

### Reverse npc-jet-jump

**Check a jet-assisted chase jump** · `npc.jet-jump`

The jump probe decides whether to attempt a crossing before flight begins. Ordinary Jedi chase and Howler launch policies do not cover the jet-specific reach.

- **JK2SP** · excluded · Outcast SP has no Boba Fett combat class or corresponding AI_Jedi fallback.
- **JK2MP** · excluded · Outcast MP has no Boba Fett NPC combat dispatcher.
- **JK3SP** · applies · The two goal overloads default to 1200 horizontal units for rocket troopers and 750 otherwise before the shared launch test. `game/NPC_move.cpp:NPC_TryJump@1`, `game/NPC_move.cpp:NPC_TryJump@2`, `game/NPC_move.cpp:NPC_TryJump@3`, `game/AI_BobaFett.cpp:Boba_DoSniper`, `game/AI_BobaFett.cpp:Boba_Flee`
- **JK3MP** · applies · Boba has separate chase-jump branches in the Jedi server controller. The SP rocket-trooper distance split does not follow from these. `game/NPC_AI_Jedi.c:Jedi_TryJump`

JKX caller evidence in `reverseDiscovery` under `npc.jet-jump` covers `jk3sp`.

### Reverse npc-mouse-death

**Place the mouse droid death effect and sound** · `npc.mouse-death` → `presentation.npc-death-effects`

DeathFX already belongs to presentation.npc-death-effects. JKX also clears control, collision and aliases before notifying an authored respawn target. That lifecycle work does not establish a retail respawn rule.

- **JK2SP** · applies · The mouse death effect is twenty units below the actor, with a matching death sound. `game/g_combat.cpp:DeathFX`, `game/g_combat.cpp:player_die`
- **JK2MP** · excluded · Outcast MP has no mechanical NPC death dispatcher.
- **JK3SP** · applies · Mouse destruction uses the same class-specific downward offset and death cue. `game/g_combat.cpp:DeathFX`, `game/g_combat.cpp:player_die`
- **JK3MP** · applies · The server emits the mouse effect and sound from the entity death path. `game/g_combat.c:DeathFX`, `game/g_combat.c:player_die`

JKX caller evidence in `reverseDiscovery` under `npc.mouse-death` covers `jk2sp`.

### Reverse npc-mouse-motor

**Drive the mouse motor loop from movement input** · `npc.mouse-motor`

Motor playback follows travel intent even when blocked, distinct from patrol and tread contact. JKX handles reverse camera input and excludes turning alone.

- **JK2SP** · applies · Movement commands toggle the mouse travel loop. `game/g_active.cpp:G_CheckMovingLoopingSounds`, `game/g_active.cpp:ClientThink_real`
- **JK2MP** · excluded · Outcast MP lacks the mouse movement sound switch.
- **JK3SP** · applies · The mouse movement loop is selected independently from droid patrol. `game/g_active.cpp:G_CheckMovingLoopingSounds`, `game/g_active.cpp:ClientThink_real`
- **JK3MP** · applies · Server commands drive the CLASS_MOUSE loop even without script possession. `game/g_active.c:G_CheckMovingLoopingSounds`, `game/g_active.c:ClientThink_real`

JKX caller evidence in `reverseDiscovery` under `npc.mouse-motor` covers `jk2sp`.

### Reverse npc-mouse-remote

**Steer a remotely controlled actor and release its view** · `npc.mouse-remote` → `mission.remote-view`

The mouse motor delta and return to patrol implement the steer and restore outcomes of mission.remote-view. Academy campaign applicability does not establish a converted Academy mouse.

- **JK2SP** · applies · View ownership redirects actor control and releases the private view. `game/g_active.cpp:G_SetViewEntity`, `game/g_active.cpp:ClientThink`, `game/g_active.cpp:G_ClearViewEntity`
- **JK2MP** · excluded · Outcast MP has no campaign remote actor control.
- **JK3SP** · applies · The campaign also routes remote input through the controlled view entity. `game/g_active.cpp:G_SetViewEntity`, `game/g_active.cpp:ClientThink`, `game/g_active.cpp:G_ClearViewEntity`
- **JK3MP** · excluded · Q3_SetViewEntity explicitly warns that MP view control is unsupported.

JKX caller evidence in `reverseDiscovery` under `npc.mouse-remote` covers `jk2sp`.

### Reverse npc-opponent-memory

**Remember the local player opponent after damage** · `npc.opponent-memory`

The player damage relationship feeds follower and surrender selection independently of NPC G_SetEnemy replacement. JKX stores a spawn identity rather than a raw entity pointer.

- **JK2SP** · applies · Incoming and outgoing hostile damage update player enemy identity with saber and relationship exceptions. `game/g_combat.cpp:G_Damage`
- **JK2MP** · excluded · MP death attribution lacks the local campaign opponent and its follower consumers.
- **JK3SP** · applies · The campaign keeps an existing saber opponent over an unrelated shooter under the protected conditions. `game/g_combat.cpp:G_Damage`
- **JK3MP** · excluded · Server last-attacker tracking is not campaign player-opponent memory.

JKX caller evidence in `reverseDiscovery` under `npc.opponent-memory` covers `jk2sp`, `jk3sp`.

### Reverse npc-portable-deploy

**Initialize a deployed portable sentry** · `npc.portable-deploy`

This concerns initial ammunition, damageability and collision once a sentry exists. Keep placement, rejection and inventory consumption in weapon.sentry and target selection in npc.portable-target. JKX pas_mp supplies 40 explicitly despite the 150 zero-count fallback.

- **JK2SP** · applies · The player-created PAS defaults to 150 rounds. `game/g_turret.cpp:SP_PAS`, `game/g_turret.cpp:place_portable_assault_sentry`
- **JK2MP** · applies · The MP item creates a PAS with 40 rounds by default. `game/g_items.c:SP_PAS`, `game/g_items.c:ItemUse_Sentry`
- **JK3SP** · applies · The campaign turret initializer also supplies 150 on a zero count. `game/g_turret.cpp:SP_PAS`, `game/g_turret.cpp:place_portable_assault_sentry`
- **JK3MP** · applies · The server gives TURRET_AMMO_COUNT of 40 to an unconfigured PAS. `game/g_items.c:SP_PAS`, `game/g_items.c:ItemUse_Sentry`

JKX caller evidence in `reverseDiscovery` under `npc.portable-deploy` covers `jk2mp`, `jk2sp`, `jk3mp`, `jk3sp`.

### Reverse npc-probe-chatter

**Throttle probe patrol and combat chatter** · `npc.probe-chatter`

The patrolNoise speech deadline is independent of movement loops and attack timing. JKX imposes noChatter and a local voice deadline.

- **JK2SP** · applies · Both SP patrol and combat use patrolNoise for probe speech. `game/AI_ImperialProbe.cpp:ImperialProbe_Patrol`, `game/AI_ImperialProbe.cpp:ImperialProbe_AttackDecision`
- **JK2MP** · excluded · Outcast MP does not dispatch Imperial Probe NPCs.
- **JK3SP** · applies · Probe calls remain timed in quiet patrol and combat. `game/AI_ImperialProbe.cpp:ImperialProbe_Patrol`, `game/AI_ImperialProbe.cpp:ImperialProbe_AttackDecision`
- **JK3MP** · applies · The NPC server also emits probe talk on patrolNoise expiry. `game/NPC_AI_ImperialProbe.c:ImperialProbe_Patrol`, `game/NPC_AI_ImperialProbe.c:ImperialProbe_AttackDecision`

JKX caller evidence in `reverseDiscovery` under `npc.probe-chatter` covers `jk2sp`.

### Reverse npc-probe-route-height

**Correct flight height toward scripted route goals** · `npc.probe-route-height`

npc.probe-height covers combat correction. This branch uses current or previous navigation goals and the scripted walking override outside combat. JKX limits correction to marked goals.

- **JK2SP** · applies · Patrol moves to the goal, with explicit script movement flags and noncombat height correction. `game/AI_ImperialProbe.cpp:ImperialProbe_MaintainHeight`, `game/AI_ImperialProbe.cpp:ImperialProbe_Patrol`, `game/NPC.cpp:NPC_ApplyScriptFlags`
- **JK2MP** · excluded · Outcast MP does not dispatch Imperial Probe NPCs.
- **JK3SP** · applies · The probe also considers its last goal outside opponent tracking. `game/AI_ImperialProbe.cpp:ImperialProbe_MaintainHeight`, `game/AI_ImperialProbe.cpp:ImperialProbe_Patrol`, `game/NPC.cpp:NPC_ApplyScriptFlags`
- **JK3MP** · applies · The server probe path reads NPCS current and previous goals independently from combat height. `game/NPC_AI_ImperialProbe.c:ImperialProbe_MaintainHeight`, `game/NPC_AI_ImperialProbe.c:ImperialProbe_Patrol`, `game/NPC.c:NPC_ApplyScriptFlags`

JKX caller evidence in `reverseDiscovery` under `npc.probe-route-height` covers `jk2sp`.

### Reverse npc-probe-spawn

**Initialize probe flight and difficulty-scaled health** · `npc.probe-spawn`

Default flight and skill-scaled health precede all ImperialProbe combat decisions. JKX currently gates the class to JK2SP.

- **JK2SP** · applies · Probe initialization applies custom zero gravity and non-Jedi health scaling. `game/NPC_spawn.cpp:NPC_SetMiscDefaultData`, `game/NPC_spawn.cpp:NPC_Begin`
- **JK2MP** · excluded · Outcast MP does not dispatch Imperial Probe NPCs.
- **JK3SP** · applies · The flying class and normal quarter-health increment apply outside the named boss exception. `game/NPC_spawn.cpp:NPC_SetMiscDefaultData`, `game/NPC_spawn.cpp:NPC_Begin`
- **JK3MP** · applies · Server NPC setup uses flight flags and g_npcspskill for ordinary difficulty scaling. `game/NPC_spawn.c:NPC_SetMiscDefaultData`, `game/NPC_spawn.c:NPC_Begin`

JKX caller evidence in `reverseDiscovery` under `npc.probe-spawn` covers `jk2sp`.

### Reverse npc-saber-flight-alert

**Emit danger sight events during saber flight** · `npc.saber-flight-alert`

This emission precedes npc.alert-pool ranking and differs from npc.alert-renewal. JKX uses the lit blade and a one-in-eleven draw at three blade lengths.

- **JK2SP** · applies · A danger sight event uses the flying saber origin and three times saberLength. `game/wp_saber.cpp:WP_RunSaber`
- **JK2MP** · excluded · The MP saber flight path has no campaign danger alert pool.
- **JK3SP** · applies · The corresponding danger range uses SaberLength() for the configured saber. `game/wp_saber.cpp:WP_RunSaber`
- **JK3MP** · excluded · The MP thrown saber routine does not emit this campaign sight alert.

JKX caller evidence in `reverseDiscovery` under `npc.saber-flight-alert` covers `jk2sp`, `jk3sp`.

### Reverse npc-saboteur-cloak

**Cloak and reveal a saboteur** · `npc.saboteur-cloak`

Independent from sniper aiming and Shadow Trooper Force cloaking, the saboteur hides between attacks and reveals on pain. JKX restores saved skins on the actor and equipment.

- **JK2SP** · excluded · Outcast stormtroopers lack the Academy Saboteur_Cloak path.
- **JK2MP** · excluded · Player cloak devices do not establish NPC saboteur behavior.
- **JK3SP** · applies · Sniper attack and pain dispatch dedicated visibility transitions. `game/AI_Stormtrooper.cpp:Saboteur_Cloak`, `game/AI_Stormtrooper.cpp:Saboteur_Decloak`, `game/AI_Sniper.cpp:NPC_BSSniper_Attack`, `game/AI_Sniper.cpp:NPC_Sniper_Pain`
- **JK3MP** · excluded · The MP sniper and trooper sources have no Saboteur_Cloak or matching NPC dispatch.

JKX caller evidence in `reverseDiscovery` under `npc.saboteur-cloak` covers `jk3sp`.

### Reverse npc-scout-arrival

**Release scouts when their movement goal is satisfied** · `npc.scout-arrival`

npc.scout owns dispatch delay. Arrival consumes visibility, assigned points, shot opportunity or proximity and sets post-arrival timers. Compare the Academy goal-reached path separately.

- **JK2SP** · applies · SQUAD_SCOUT releases on enemy approach or position arrival under separate movement tests. `game/AI_Stormtrooper.cpp:ST_CheckMoveState`, `game/AI_Stormtrooper.cpp:NPC_BSST_Attack`
- **JK2MP** · excluded · Outcast MP bots have no stormtrooper squad movement owner.
- **JK3SP** · applies · The shared goal-reached switch handles SQUAD_SCOUT, applies attackDelay and starts roamTime. `game/AI_Stormtrooper.cpp:ST_CheckMoveState`, `game/AI_Stormtrooper.cpp:NPC_BSST_Attack`
- **JK3MP** · applies · The server retains the dedicated scout branch and checks the ICARUS movement task. `game/NPC_AI_Stormtrooper.c:ST_CheckMoveState`, `game/NPC_AI_Stormtrooper.c:NPC_BSST_Attack`

JKX caller evidence in `reverseDiscovery` under `npc.scout-arrival` covers `jk2sp`, `jk3sp`.

### Reverse npc-seeker-acquisition

**Choose a visible enemy for a Seeker NPC** · `npc.seeker-acquisition`

Distinguish targeting from npc.specialist-seeker-ai pursuit and weapon.seeker device logic. Horizontal distance and equal-distance replacement can disagree with the JKX strict three-dimensional comparison.

- **JK2SP** · applies · Player-follow AI scans for visible enemies by horizontal distance. `game/AI_Seeker.cpp:Seeker_FindEnemy`, `game/AI_Seeker.cpp:Seeker_FollowPlayer`
- **JK2MP** · excluded · Outcast MP runs a holdable seeker device, without Seeker NPC AI.
- **JK3SP** · applies · The SP scan compares horizontal distances and replaces the winner on ties. `game/AI_Seeker.cpp:Seeker_FindEnemy`, `game/AI_Seeker.cpp:Seeker_FollowPlayer`
- **JK3MP** · applies · The server NPC follows an owner and also ranks candidates horizontally. `game/NPC_AI_Seeker.c:Seeker_FindEnemy`, `game/NPC_AI_Seeker.c:Seeker_FollowOwner`

JKX caller evidence in `reverseDiscovery` under `npc.seeker-acquisition` covers `jk3sp`.

### Reverse npc-seeker-fire

**Spend Seeker ammunition and schedule the next shot** · `npc.seeker-fire`

The firing timer, projectile origin and round consumption are independent of follow movement. JKX spends the round after successful native projectile creation.

- **JK2SP** · applies · The attack delay gates creation of the forward-offset seeker bolt and count depletion. `game/AI_Seeker.cpp:Seeker_Ranged`, `game/AI_Seeker.cpp:Seeker_Fire`
- **JK2MP** · excluded · Outcast MP runs a holdable seeker device, without Seeker NPC AI.
- **JK3SP** · applies · The personal Seeker spends ammunition under a timed firing gate. `game/AI_Seeker.cpp:Seeker_Ranged`, `game/AI_Seeker.cpp:Seeker_Fire`
- **JK3MP** · applies · Server NPC firing excludes Boba from the ordinary round budget and uses a 250 to 2500 ms cooldown. `game/NPC_AI_Seeker.c:Seeker_Ranged`, `game/NPC_AI_Seeker.c:Seeker_Fire`

JKX caller evidence in `reverseDiscovery` under `npc.seeker-fire` covers `jk3sp`.

### Reverse npc-specialist-reaction

**Hold and release a specialist reaction animation** · `npc.specialist-reaction` → `player.channel-holds`

StartReaction and UpdateReaction implement common channel ownership for several Academy-only reactions. Keep that adapter with player.channel-holds. Hazard resistance, troop melee and Boba evasion decide the requested action independently.

- **JK2SP** · excluded · The specific Hazard, troop and Boba reaction requests are absent from Outcast NPCs.
- **JK2MP** · excluded · Outcast MP has no corresponding specialist NPC requests.
- **JK3SP** · applies · Specialists request full-body overrides through NPC_SetAnim. JKX checks script control and releases its owned states on interruption. `game/AI_HazardTrooper.cpp:Trooper_SmackAway`, `game/wp_saber.cpp:WP_ForceThrowHazardTrooper`, `game/AI_BobaFett.cpp:Boba_StopKnockdown`, `game/NPC.cpp:NPC_SetAnim`
- **JK3MP** · excluded · Server Boba_StopKnockdown has no active caller and the Academy campaign troop controller is absent.

JKX caller evidence in `reverseDiscovery` under `npc.specialist-reaction` covers `jk3sp`.

### Reverse npc-troop-flank

**Select and retain troop flanking destinations** · `npc.troop-flank`

Formation eligibility belongs to npc.specialist-troop. Flank orders independently partition a large troop and assign destinations. JKX ranks points by cover and approach and retains valid spawn identities.

- **JK2SP** · excluded · Outcast ST_Commander flank preferences do not implement TS_ATTACK_FLANK troop partitioning.
- **JK2MP** · excluded · Outcast MP team bots lack the Academy troop formation controller.
- **JK3SP** · applies · The Academy troop leader assigns different positions after selecting the flank formation. `game/AI_HazardTrooper.cpp:LeaderIssueAndUpdateOrders`, `game/AI_HazardTrooper.cpp:Trooper_Think`
- **JK3MP** · excluded · Server stormtrooper combat points do not use the SP troop leader and TS_ATTACK_FLANK formation.

JKX caller evidence in `reverseDiscovery` under `npc.troop-flank` covers `jk3sp`.

## Retail-first discovery

### Retail first callers

These definitions already had candidate assignments. The findings below confirm only the source consumer or explain why it remains uncertain. They preserve the original comparison axes, implementation state and gameplay evidence.

- mapped `npc.alert-pool` · JK2SP × 1, JK3SP × 1 · `G_CheckSightEvents`. G_CheckAlertEvents calls G_CheckSightEvents to filter candidates by visual range and LOS and retain the strongest sight result before comparing hearing. Academy ground-only behavior requires separate verification.
- mapped `npc.alert-pool` · JK2SP × 1, JK3SP × 1 · `G_CheckSoundEvents`. G_CheckAlertEvents independently obtains a hearing candidate by sound radius, hearing range and conditional LOS. The caller handles the final sound versus sight comparison.
- mapped `npc.alert-pool` · JK2SP × 1, JK3SP × 1 · `G_GetLightLevel`. The sight-result branch in G_CheckAlertEvents adds the renderer lighting sample at the event to its authored extra light. N09 links this to alert perception, separately from enemy acquisition.
- mapped `npc.cinematic` · JK3SP × 1 · `NPC_BSCinematic`. NPC_RunBehavior and NPC_BehaviorSet_Default reach NPC_BSCinematic. Scripted fire, movement goal and watch target are serviced under this behavior rather than ordinary tactical selection.
- mapped `npc.cinematic` · JK3SP × 1 · `NPC_AttackDebounceForWeapon`. CQuake3GameInterface::Set switches SCF_FIRE_WEAPON_NO_ANIM. NPC_BSCinematic gates direct FireWeapon by NoAnimFireDelay and resets it via NPC_AttackDebounceForWeapon. Only this consumer is in cinematic scope. ShootThink also uses the timing helper.
- unresolved · JK3MP × 1 · `G_ParseAnimFileSet`. Existing animation-library evidence describes BG_ParseAnimationFile forwarding only. In codemp/game/NPC_stats.c both precache calls are under #if 0 and the legsModel call is block-commented. Find an active binding path before counting the wrapper. The registered relationship is unresolved.
- unresolved · JK3SP × 1 · `G_RememberAlertEvent`. G_RememberAlertEvent rejects duplicate and self events after ranking, writes lastAlertID and registers danger through NAV::RegisterDangerSense. The current alert-pool outcome only ranks the two senses. Resolve downstream memory and routing ownership separately.

### Retail first actors

Follow the behavior entry, movement request and actor-specific override. Separate unreachable functions, including Kothos_PowerRosh, from active linked combat.

- supporting `systems.save` · JK2SP × 4, JK3SP × 4 · `sg_export@1`, `sg_export@2`, `sg_import@1`, `sg_import@2`. The AI header serializes its state through paired game-save callbacks.
- new `npc.animal-herd` · JK3SP × 2 · `NPC_AnimalUpdateLeader`, `NPC_BSAnimal_Default`. Select a herd leader and dispatch unmounted animal behavior independently of rider input.
- supporting `npc.specialist-assassin` · JK3SP × 3 · `BubbleShield_IsOn`, `BubbleShield_TurnOff`, `BubbleShield_TurnOn`. Read and transition the assassin bubble state around combat decisions.
- new `npc.assassin-repel` · JK3SP × 2 · `BubbleShield_PushEnt`, `BubbleShield_PushRadiusEnts`. Repel nearby entities within the active bubble radius separately from deciding to raise it.
- supporting `vehicle.autonomous` · JK3MP × 3 · `ATST_Attack`, `ATST_Ranged`, `NPC_ATST_Precache`. AT-ST dispatch coordinates patrol, pursuit, ranged fire and required assets.
- new `npc.walker-pursuit` · JK3MP × 3 · `ATST_Hunt`, `ATST_Idle`, `ATST_Patrol`. Advance on an enemy or handle idle and patrol movement before selecting the walker attack.
- new `npc.walker-component-pain` · JK3MP × 3 · `ATST_PlayEffect`, `G_ATSTCheckPain`, `NPC_ATST_Pain`. Evaluate walker component damage and select the affected pain effect.
- supporting `npc.specialist-bounty` · JK3SP × 6 · `Boba_CanSeeEnemy`, `Boba_Respawn`, `Boba_TacticsSelect`. Register bounty assets and select tactics using visibility, flight and return state.
- new `npc.boba-weapon` · JK3SP × 3 · `Boba_ChangeWeapon`, `Boba_Fire`, `Boba_FireDecide`. Select and fire the hunter's ordinary weapon outside the dedicated flame tick.
- excluded · JK3SP × 3 · `Boba_DoAmbushWait`, `Boba_Printf@1`, `Boba_Printf@2`. Ambush wait has an empty body and Boba_Printf is diagnostic only.
- new `npc.boba-pain` · JK3SP × 1 · `Boba_Pain`. Apply Boba-specific pain response before returning to tactical selection.
- supporting `npc.boba-flame` · JK3SP × 1 · `Boba_StartFlameThrower`. Start the sustained flame attack before repeated damage ticks.
- new `npc.civilian-default` · JK3SP × 1 · `NPC_BSCivilian_Default`. Resolve the civilian default response independently of armed troop tactics.
- new `npc.face-order` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_BSFace`. Turn toward a requested point before releasing behavior ownership.
- new `npc.hunt-and-kill` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `NPC_BSHuntAndKill`, `NPC_LostEnemyDecideChase`. Manage pursuit and the transition to waypoint search on losing an enemy.
- new `npc.stand-guard` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `NPC_BSIdle`, `NPC_BSStandGuard`. Separate idle and guard scans from active pursuit.
- new `npc.patrol-order` · JK2SP × 3, JK3MP × 3, JK3SP × 3 · `NPC_BSMove`, `NPC_BSPatrol`, `NPC_BSRun`. Select movement for move, patrol and run behavior states.
- new `npc.point-shoot` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `NPC_BSPointShoot`, `NPC_BSShoot`. Hold scripted aim and fire requests until the goal or behavior task completes.
- new `npc.track-shoot` · JK2SP × 3, JK3MP × 3, JK3SP × 3 · `NPC_BSRunAndShoot`, `NPC_BSStandAndShoot`, `NPC_StandTrackAndShoot`. Track a target while deciding whether to stand or advance under fire.
- excluded · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_StandIdle`. StandIdle is empty in all three NPC implementations.
- excluded · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `Droid_Idle`. Droid_Idle has no executable behavior.
- supporting `npc.droid-pain` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `Droid_Pain`, `Droid_Spin`. Route damage and uncontrolled spin behavior through droid reactions.
- supporting `npc.gonk` · JK2SP × 1, JK3SP × 1 · `NPC_Gonk_Precache`. Register Gonk-specific presentation dependencies before interaction.
- supporting `npc.droid-patrol` · JK3MP × 1 · `NPC_Gonk_Precache`. NPC_Droid_Gonk initialization precaches droid sounds. This does not establish a battery transfer path.
- supporting `npc.mouse` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_Mouse_Precache`. Register mouse droid sound resources during spawn.
- supporting `npc.droid-patrol` · JK2SP × 5, JK3MP × 5, JK3SP × 5 · `NPC_Protocol_Precache`, `NPC_R5D2_Precache`, `R2D2_TurnAnims`. Support neutral droid presentation and turning during patrol with model-specific assets.
- new `npc.galak-movement` · JK2SP × 6, JK3MP × 6 · `GM_CheckFireState`, `GM_Move`, `NPC_BSGM_Patrol`. Arbitrate Galak patrol, holding and moving while preparing fire, separately from shield conditions.
- new `npc.galak-dying` · JK2SP × 2, JK3MP × 2 · `GM_CreateExplosion`, `GM_Dying`. Schedule the staged explosions after lethal damage.
- new `npc.galak-gloat` · JK2SP × 1, JK3MP × 1 · `GM_StartGloat`. Switch Galak face surfaces for the victory response.
- new `npc.galak-laser` · JK2SP × 1, JK3MP × 1 · `NPC_GM_StartLaser`. Start laser preparation and delay the beam for the raising animation.
- supporting `npc.galak` · JK2SP × 1, JK3MP × 1 · `NPC_GalakMech_Precache`. Register mechanical boss assets at spawn.
- supporting `vehicle.pilot` · JK3SP × 6 · `Pilot_AnyVehiclesRegistered`, `Pilot_Steer_Vehicle`, `Vehicle_Find`. Check the vehicle pool, approach the selected vehicle, steer and clear pilot state on release.
- excluded · JK3SP × 1 · `Vehicle_Register`. Vehicle_Register has no executable registration body in the indexed tree.
- excluded · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `Grenadier_CheckFireState`. Grenadier_CheckFireState only returns after read-only tests and supplies no fire decision in these variants.
- new `npc.grenadier-pursuit` · JK2SP × 3, JK3MP × 3, JK3SP × 3 · `Grenadier_CheckMoveState`, `Grenadier_HoldPosition`, `Grenadier_Move`. Apply chase permissions, retreat or hold position as squad state changes.
- supporting `npc.specialist-grenadier` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `Grenadier_ClearTimers`, `NPC_BSGrenadier_Attack`. Evaluate firing safety and use patrol, attack and position orders to act on the decision.
- supporting `npc.fire-lane` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `Grenadier_EvaluateShot`. Evaluate whether a hit on the enemy or a glass brush is a usable shot.
- new `npc.grenadier-patrol` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_BSGrenadier_Patrol`. Scan patrol for an opponent before grenadier combat begins.
- new `npc.grenadier-reaction` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `NPC_Grenadier_Pain`, `NPC_Grenadier_PlayConfusionSound`. Select grenadier pain and confusion feedback outside the fire decision.
- supporting `npc.specialist-troop` · JK3SP × 14 · `AddActor`, `MergeInto`, `Trooper_UpdateTroop`. Maintain formation identities, membership and leader selection through troop update and dispatch.
- excluded · JK3SP × 1 · `Troop_Initialize`. The indexed Troop_Initialize body is empty. This callback contributes no decision in this variant.
- new `npc.troop-spacing` · JK3SP × 3 · `FormSpacingFwd`, `TooCloseToTroopMember`, `TroopInFormation`. Test inter-member separation and formation readiness before issuing coordinated orders.
- new `npc.troop-engage` · JK3SP × 1 · `Update`. Update scans for a target and chooses a formation state from recent visibility and group size. The flank destination is chosen separately.
- supporting `npc.voice` · JK3SP × 1 · `HT_Speech`. Emit troop movement and combat voice events.
- new `npc.troop-target` · JK3SP × 8 · `RegisterTarget`, `TargetVisablePosition`, `TrackingTarget`. Track troop target visibility, noise and last-known search state independently of individual sight.
- new `npc.troop-surround` · JK3SP × 1 · `SufficientCoverNearby`. The cover predicate always returns false. Update therefore chooses TS_ATTACK_SURROUND when this formation test runs, preserving the retail quirk.
- new `npc.troop-kneel` · JK3SP × 4 · `Trooper_CanHitTarget`, `Trooper_KneelDown`, `Trooper_Kneeling`, `Trooper_StandUp`. Coordinate standing and kneeling firing positions with a target hit test.
- new `npc.troop-smack` · JK3SP × 2 · `Trooper_SmackAway`, `Trooper_UpdateSmackAway`. Time close-range melee contact from the active troop attack animation.
- excluded · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `Howler_Idle`. Howler_Idle has no executable work.
- new `npc.howler-patrol` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `Howler_Patrol`. Run precombat goal movement and check for enemy acquisition outside pursuit.
- excluded · JK2SP × 1, JK3MP × 1 · `NPC_Howler_Precache`. The indexed NPC_Howler_Precache body is empty. This callback contributes no decision in this variant.
- supporting `npc.specialist-howler` · JK3SP × 1 · `NPC_Howler_Precache`. Precache Howler presentation in the Academy campaign. Older definitions may have no asset entries.
- new `npc.probe-idle` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `ImperialProbe_Idle`. Run probe idle behavior with no active pursuit.
- supporting `npc.probe-drop` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `ImperialProbe_Wait`. Handle the probe drop state during wait and test the ground before completing deployment.
- supporting `npc.specialist-dispatch` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_BSImperialProbe_Default`. Dispatch the default probe action according to current state.
- supporting `npc.probe-spawn` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_Probe_Precache`. Load probe dependencies before dispatch.
- new `npc.probe-ranged` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `ImperialProbe_Ranged`. Decide when to fire or pursue under the ranged delay and chase flag.
- supporting `npc.interrogator` · JK2SP × 7, JK3MP × 7, JK3SP × 7 · `Interrogator_Attack`, `Interrogator_PartsMove`, `NPC_Interrogator_Precache`. Orchestrate approach, height and strafing with independently moving parts and spawn dependencies.
- new `npc.boba-weapon` · JK3MP × 1 · `Boba_ChangeWeapon`. Select the Academy server hunter's weapon through the Jedi controller.
- supporting `npc.jet-cycle` · JK3MP × 1 · `Boba_Flying`. Read active flight when updating the server hunter.
- supporting `npc.boba-flame` · JK3MP × 1 · `Boba_Precache`. Register Boba effects including the server flame attack.
- supporting `npc.boba-flame` · JK3MP × 1 · `Boba_StartFlameThrower`. Start the server attack timer before Boba_DoFlameThrower applies damage.
- excluded · JK3MP × 1 · `Boba_StopKnockdown`. No codemp caller invokes Boba_StopKnockdown. The campaign call cannot activate this server definition.
- excluded · JK3MP × 1 · `Jedi_FindEnemyInCone`. The server tree defines Jedi_FindEnemyInCone but contains no call from the active Jedi decisions.
- excluded · JK3MP × 1 · `Jedi_PlayDeflectSound`. The server tree defines Jedi_PlayDeflectSound but contains no call from the active Jedi decisions.
- new `jedi.rage-transition` · JK3MP × 2 · `Jedi_Rage`, `Jedi_RageStop`. Change Jedi combat disposition at rage entry and release.
- supporting `force.counter` · JK3MP × 1 · `WP_ResistForcePush`. Handle resisted pushes before ordinary displacement.
- new `npc.mark1-corpse-fire` · JK2SP × 3, JK3SP × 3 · `Mark1Dead_FireBlaster`, `Mark1Dead_FireRocket`, `Mark1_dying`. Drive post-lethal firing during the dying sequence before the terminal destruction event.
- new `npc.mark1-corpse-fire` · JK3MP × 3 · `Mark1Dead_FireBlaster`, `Mark1Dead_FireRocket`, `Mark1_dying`. CorpsePhysics invokes Mark1_dying with remaining torso time. Its random weapon shots are reachable independently of disabled Mark1_die registration.
- excluded · JK3MP × 1 · `Mark1_die`. Mark1_die registration is disabled in codemp. The active CorpsePhysics path instead calls Mark1_dying.
- supporting `npc.specialist-mark1` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `Mark1_AttackDecision`, `NPC_Mark1_Precache`. Select blaster or rocket attacks and pursue beyond firing range.
- new `npc.mark1-fire` · JK2SP × 4, JK3MP × 4, JK3SP × 4 · `Mark1_BlasterAttack`, `Mark1_FireBlaster`, `Mark1_FireRocket`, `Mark1_RocketAttack`. Execute selected blaster or rocket attacks independently of disabling weapon components.
- new `npc.mark1-patrol` · JK2SP × 3, JK3MP × 3, JK3SP × 3 · `Mark1_Hunt`, `Mark1_Idle`, `Mark1_Patrol`. Run Mark I idle or patrol movement and hunt when an enemy is acquired.
- new `npc.mark1-components` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `NPC_Mark1_Pain`, `NPC_Mark1_Part_Explode`. Destroy Mark I parts from location-specific damage before subsequent weapon selection.
- supporting `npc.specialist-mark2` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `Mark2_AttackDecision`, `NPC_Mark2_Precache`. Handle Mark II locomotion and blaster attack scheduling around the armored state.
- new `npc.mark2-fire` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `Mark2_BlasterAttack`, `Mark2_FireBlaster`. Fire the blaster after selecting a Mark II attack.
- new `npc.mark2-patrol` · JK2SP × 3, JK3MP × 3, JK3SP × 3 · `Mark2_Hunt`, `Mark2_Idle`, `Mark2_Patrol`. Select movement during Mark II patrol, idle or pursuit before deciding whether to expose the weapon.
- new `npc.mark2-components` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `NPC_Mark2_Pain`, `NPC_Mark2_Part_Explode`. Evaluate Mark II hit response and detached component effects.
- supporting `npc.specialist-mine-monster` · JK2SP × 3, JK3MP × 3, JK3SP × 3 · `MineMonster_Attack`, `MineMonster_Combat`, `NPC_MineMonster_Precache`. Follow the mine monster movement and attack sequence through contact testing.
- new `npc.mine-monster-patrol` · JK2SP × 3, JK3MP × 3, JK3SP × 3 · `MineMonster_Idle`, `MineMonster_Move`, `MineMonster_Patrol`. Idle, patrol or follow the movement goal before striking.
- new `npc.mine-monster-contact` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `MineMonster_TryDamage`. Resolve eligible victims in the strike window.
- new `npc.mine-monster-pain` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_MineMonster_Pain`. Interrupt the mine monster's current activity on qualifying damage.
- supporting `npc.specialist-mutant` · JK3SP × 2 · `NPC_MutantRancor_Precache`, `Rancor_FireBreathAttack`. Register and execute the mutant-only breath weapon.
- new `npc.rancor-pain` · JK3MP × 1, JK3SP × 1 · `NPC_Rancor_Pain`. Evaluate damage reaction separately from a Rancor's offensive actions.
- supporting `npc.specialist-rancor` · JK3MP × 2, JK3SP × 1 · `NPC_Rancor_Precache`, `Rancor_SetBolts`. Resolve model bolts, movement clearance, threat display and attack selection in Rancor combat.
- new `npc.rancor-attack` · JK3MP × 2, JK3SP × 2 · `Rancor_Attack`, `Rancor_Combat`. Select a combat action and decide whether to approach or strike before the grab and release path.
- new `npc.rancor-roar` · JK3MP × 1, JK3SP × 1 · `Rancor_CheckRoar`. Gate the roar response independently of contact and capture.
- new `npc.rancor-pursuit` · JK3MP × 3, JK3SP × 4 · `Rancor_CheckAhead`, `Rancor_Idle`, `Rancor_Move`, `Rancor_Patrol`. Select idle, patrol and pursuit movement independently of held-victim handling.
- new `npc.rancor-breakable` · JK3SP × 1 · `Rancor_AttackBBrush`. Select an obstructing breakable brush for a Rancor strike.
- new `npc.rancor-contact` · JK3MP × 4, JK3SP × 4 · `Rancor_Bite`, `Rancor_Crush`, `Rancor_Swing`. Dispatch bite, crush, smash or swing damage during the corresponding animation window.
- new `npc.rancor-release` · JK3MP × 1, JK3SP × 1 · `Rancor_CheckDropVictim`. Test when a held victim must be dropped, independently of acquiring it.
- new `npc.remote-pain` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_Remote_Pain`. React to damage while flying as a remote.
- supporting `npc.specialist-remote` · JK2SP × 6, JK3MP × 6, JK3SP × 6 · `NPC_Remote_Precache`, `Remote_MaintainHeight`, `Remote_Strafe`. Maintain altitude, strafe and engage with the remote's own attack scheduler.
- new `npc.remote-patrol` · JK2SP × 3, JK3MP × 3, JK3SP × 3 · `Remote_Hunt`, `Remote_Idle`, `Remote_Patrol`. Choose aerial patrol, idle or pursuit when not firing.
- new `npc.rocket-fire` · JK3SP × 3 · `RT_FireDecide`, `RT_Flying_Attack`, `RT_Flying_Ranged`. Decide whether to fire during airborne rocket trooper combat.
- supporting `npc.specialist-rocket` · JK3SP × 5 · `RT_Flying`, `RT_JetPackEffect`, `RT_RunStormtrooperAI`. Switch between flying and stormtrooper dispatch and initialize pack effects.
- new `npc.rocket-flight-control` · JK3SP × 4 · `RT_Flying_ApplyFriction`, `RT_Flying_Hunt`, `RT_Flying_MaintainHeight`, `RT_Flying_Strafe`. Apply airborne friction, choose combat height and strafe or hunt.
- supporting `npc.specialist-saber-droid` · JK3SP × 2 · `NPC_BSSaberDroid_Attack`, `NPC_SaberDroid_PickAttack`. Move through patrol and attack states and choose a droid saber swing.
- new `npc.saber-droid-patrol` · JK3SP × 2 · `NPC_BSSaberDroid_Patrol`, `SaberDroid_Move`. Run mechanical patrol or advance on the action goal apart from swing timing.
- new `npc.saber-droid-power` · JK3SP × 1 · `SaberDroid_PowerLevelForSaberAnim`. Derive blade power from the active saber droid animation.
- excluded · JK3SP × 1 · `NPC_SandCreature_Die`. SandCreature_Die has no executable body.
- new `npc.sand-pain` · JK3SP × 1 · `NPC_SandCreature_Pain`. Respond to injury during sand creature activity.
- supporting `npc.specialist-sand-creature` · JK3SP × 10 · `SandCreature_Attack`, `SandCreature_Hunt`, `SandCreature_Sleep`. Manage dormancy, movement clearance, attack and movement effects while tracking prey.
- new `npc.sand-vibration` · JK3SP × 5 · `SandCreature_CheckAlerts`, `SandCreature_EntScore`, `SandCreature_SeekEnt`. Select a vibration source from moving entities and alerts before pursuit.
- new `npc.sand-emergence` · JK3SP × 1 · `SandCreature_PushEnts`. Push surrounding entities during emergence.
- new `npc.seeker-pain` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_Seeker_Pain`. React to incoming damage while controlling the Seeker NPC.
- supporting `npc.specialist-seeker-ai` · JK2SP × 5, JK3MP × 5, JK3SP × 5 · `NPC_Seeker_Precache`, `Seeker_Hunt`, `Seeker_Strafe`. Route the Seeker between aerial pursuit, strafing and ranged support.
- supporting `npc.flying-sentry` · JK2SP × 3, JK3MP × 3, JK3SP × 3 · `NPC_BSSentry_Default`, `NPC_Sentry_Precache`, `Sentry_RangedAttack`. Control flying sentry patrol and pursuit, maintain altitude and schedule attack bursts.
- new `npc.sentry-pursuit` · JK2SP × 5, JK3MP × 5, JK3SP × 5 · `NPC_Sentry_Patrol`, `Sentry_Idle`, `Sentry_Strafe`. Maintain sentry flight, patrol and strafe or pursue an opponent independently of burst timing.
- new `npc.flying-sentry-use` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `sentry_use`. Process scripted use independently of flying sentry combat.
- supporting `npc.specialist-sniper` · JK2SP × 9, JK3MP × 9, JK3SP × 8 · `NPC_BSSniper_Attack`, `Sniper_FaceEnemy`, `Sniper_UpdateEnemyPos`. Schedule sniper aim, concealment, firing and relocation from current opponent and shot obstructions.
- new `npc.sniper-patrol` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_BSSniper_Patrol`. Search from patrol before selecting combat movement.
- new `npc.sniper-obstruction` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `Sniper_CheckFireState`, `Sniper_ResolveBlockedShot`. Resolve a blocked shot and decide whether to fire toward recently seen enemy positions.
- new `npc.sniper-reaction` · JK2SP × 2, JK3MP × 2, JK3SP × 1 · `NPC_Sniper_Pain`, `NPC_Sniper_PlayConfusionSound`. Respond to pain or confusion outside the normal sniper shot.
- supporting `npc.specialist-dispatch` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `NPC_BSST_Default`, `ST_ClearTimers`. Initialize timers and route stormtrooper default behavior.
- new `npc.spotlight` · JK3SP × 1 · `NPC_CheckEnemiesInSpotlight`. Check for enemies inside the active searchlight.
- new `npc.trooper-pain` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_ST_Pain`. Apply stormtrooper-specific reactions to damage distinct from dispatching the pain callback.
- supporting `npc.voice` · JK2SP × 3, JK3MP × 3, JK3SP × 3 · `NPC_ST_SayMovementSpeech`, `NPC_ST_StoreMovementSpeech`, `ST_Speech`. Queue and emit movement speech under the squad voice rules.
- new `npc.sleep-shuffle` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_ST_SleepShuffle`. Respond to an expired sleep shuffle timer before resuming enemy checks.
- supporting `npc.saboteur-cloak` · JK3SP × 1 · `NPC_Saboteur_Precache`. Register Saboteur presentation resources.
- new `npc.trooper-aggression` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `ST_AggressionAdjust`. Adjust the stormtrooper aggression score within class limits.
- new `npc.trooper-pursuit` · JK2SP × 5, JK3MP × 5, JK3SP × 5 · `ST_ApproachEnemy`, `ST_HuntEnemy`, `ST_TrackEnemy`. Choose pursuit, hold or track the enemy with local attack and scouting deadlines independently of scripted advance orders.
- new `npc.investigation-scan` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `ST_LookAround`, `ST_OffsetLook`. Sweep facing relative to the investigation goal as the pause interval elapses after accepting a suspicious alert.
- new `npc.trooper-cover` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `ST_MarkToCover`. Mark an infantry actor under fire, delay its next attack and reduce aggression in response.
- new `npc.trooper-withdrawal` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `ST_StartFlee`. Start the stormtrooper retreat sequence independently of executing the generic flee order.
- supporting `npc.transfer` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `ST_TransferTimers`. Preserve movement timers when transferring a squad goal.
- supporting `npc.specialist-tusken` · JK3SP × 3 · `NPC_BSTusken_Attack`, `NPC_Tusken_Precache`, `Tusken_ClearTimers`. Handle Tusken patrol, positioning and staff hit testing.
- new `npc.tusken-patrol` · JK3SP × 3 · `NPC_BSTusken_Patrol`, `Tusken_HoldPosition`, `Tusken_Move`. Run Tusken patrol and movement goals independently of selecting staff versus rifle.
- supporting `weapon.tusken-staff` · JK3SP × 1 · `Tusken_StaffTrace`. Sample the equipped staff around the attack instant and trace its contact.
- new `npc.tusken-reaction` · JK3SP × 3 · `NPC_Tusken_Pain`, `NPC_Tusken_PlayConfusionSound`, `NPC_Tusken_Taunt`. Select Tusken taunts, confusion and pain feedback independently of staff contact.
- new `npc.blocker-enemy` · JK2SP × 1, JK3MP × 1 · `AI_CheckEnemyCollision`. Consider the movement blocker for hostility without replacing a locked enemy.
- supporting `npc.group` · JK2SP × 9, JK3MP × 9, JK3SP × 9 · `AI_DeleteGroupMember`, `AI_GetGroupSize@2`, `AI_ValidateNoEnemyGroupMember`. Refresh group membership, group sight and clear-shot timestamps.
- new `npc.group-contact` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `AI_GroupUpdateClearShotTime`, `AI_GroupUpdateEnemyLastSeen`. Record squad clear-shot and last-seen timestamps independently of membership refresh.
- new `npc.distribute-attack` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `AI_DistributeAttack`. Reconsider a crowded enemy from the number of nearby attackers.
- new `npc.squad-order` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `AI_SetClosestBuddy`, `AI_SortGroupByPathCostToEnemy`. Rank squad allies by route cost and select the nearest buddy.
- new `npc.server-wampa-combat` · JK3MP × 9 · `NPC_BSWampa_Default`, `Wampa_Combat`, `Wampa_SetBolts`. NPC_RunBehavior forwards the server Wampa to patrol or direct melee. The omitted SP capture chain remains outside this scope.
- supporting `npc.specialist-wampa` · JK3SP × 1 · `NPC_Wampa_Precache`. Evaluate Wampa locomotion and roar before selecting the next attack.
- new `npc.wampa-attack` · JK3SP × 2 · `Wampa_Attack`, `Wampa_Combat`. Select a combat action and decide whether to approach or strike before the grab and release path.
- new `npc.wampa-roar` · JK3SP × 1 · `Wampa_CheckRoar`. Gate the roar response independently of contact and capture.
- new `npc.wampa-pursuit` · JK3SP × 3 · `Wampa_Idle`, `Wampa_Move`, `Wampa_Patrol`. Select idle, patrol and pursuit movement independently of held-victim handling.
- new `npc.wampa-pain` · JK3MP × 1, JK3SP × 1 · `NPC_Wampa_Pain`. Process pain on the Wampa outside attack contact.
- new `npc.wampa-grab` · JK3SP × 2 · `Wampa_CheckDropVictim`, `Wampa_TryGrab`. Test acquisition and release of a Wampa victim.
- new `npc.wampa-contact` · JK3MP × 1, JK3SP × 1 · `Wampa_Slash`. Apply Wampa slash contact during melee.
- supporting `systems.save` · JK2SP × 4, JK3SP × 4 · `sg_export@1`, `sg_export@2`, `sg_import@1`, `sg_import@2`. Serialize NPC header state across campaign save and restore.
- new `npc.flight-classification` · JK3MP × 1 · `FlyingCreature`. Treat a client with nonpositive gravity as a flying actor in navigation.
- excluded · JK2SP × 1, JK3MP × 8, JK3SP × 1 · `G_Cube`, `G_DrawNode`, `TAG_ShowTags`. Developer waypoint overlays and navigation console inspection do not direct autonomous movement.
- supporting `npc.avoidance` · JK2SP × 14, JK3MP × 14 · `NAV_AvoidCollision`, `NAV_SetBlockedInfo`, `NPC_Blocked`. Classify blocked moves, preserve blocker state and select local bypass or displacement.
- new `npc.nav-graph` · JK2SP × 4, JK3MP × 5 · `NAV_CalculatePaths`, `NAV_GetStoredWaypoint`, `NAV_StoreWaypoint`. Manage stored waypoint data and calculate graph connectivity.
- new `npc.direct-route` · JK2SP × 3, JK3MP × 3 · `NAV_CheckAhead`, `NAV_ClearPathToPoint`, `NAV_WaypointsTooFar`. Test the current path or requested direction against collision and movement constraints before committing travel. This is separate from cached edge revalidation.
- new `npc.nearest-node` · JK2SP × 5, JK3MP × 5 · `NAV_FindClosestWaypointForEnt`, `NAV_FindClosestWaypointForPoint@1`, `NAV_TestBestNode`. Select accessible waypoint candidates from an actor or a point.
- new `npc.follow-route` · JK2SP × 1, JK3MP × 1 · `NAV_MoveToGoal`. Execute navigation toward the current goal after the goal owner assigns it.
- supporting `mission.navigation` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_SetMoveGoal`. Drive movement toward a resolved goal.
- new `world.nav-markers` · JK2SP × 9, JK3MP × 9, JK3SP × 5 · `SP_waypoint`, `SP_waypoint_navgoal_4`, `waypoint_testDirection`. Configure waypoint radius, direction and goal size from spawn class.
- supporting `npc.route-clearance` · JK2SP × 3, JK3SP × 9 · `AddFlag`, `GetFlags`, `on_same_floor`. Evaluate actor dimensions and blocking door, breakable, wall and floor conditions on graph edges.
- new `npc.route-size` · JK3SP × 1 · `NAV::ClassifyEntSize`. Classify actor and edge size when checking graph traversal, apart from transient obstructions.
- new `npc.nav-graph` · JK2SP × 32, JK3SP × 9 · `CEdge::CEdge@1`, `CNode::Create@1`, `setup_edge`. Construct graph connectivity and expose waypoint and edge metadata to route selection.
- new `npc.failed-route` · JK2SP × 10 · `CNavigator::AddFailedEdge`, `CNavigator::CheckFailedNodes`, `CNavigator::NodeFailed`. Cache failed nodes and edges and recheck traversal before permitting reuse.
- new `npc.route-cost` · JK2SP × 23, JK3SP × 16 · `CNavigator::CalculatePath`, `CPriorityQueue::Pop`, `operator <`. Rank route choices and update next steps through the search frontier.
- new `npc.nearest-node` · JK2SP × 3, JK3SP × 4 · `CNavigator::CollectNearestNodes`, `NAV::GetNearestNode@1`, `NAV::GetNodePosition@2`. Resolve nearby reachable waypoints and projected positions.
- new `npc.nav-storage` · JK2SP × 8, JK3SP × 6 · `CNavigator::GetChar`, `CNode::Save`, `NAV::LoadFromFile`. Read and persist graph topology and computed path data.
- excluded · JK2SP × 4, JK3SP × 4 · `CNavigator::ShowEdges`, `NAV::ShowStats`, `stupid_print`. Navigation visualization, statistics and debug printing have no tactical owner.
- new `npc.direct-route` · JK2SP × 2, JK3SP × 3 · `CNavigator::TestNodeLOS`, `MoveTrace@1`, `STEER::SafeToGoTo`. Check a direct node path, sight trace or steering destination before steering.
- new `npc.node-proximity` · JK3SP × 10 · `InCircle`, `NAV::InSameRegion@3`, `NAV::OnSamePoint`. Evaluate region, neighboring points and arrival radii around navigation nodes.
- new `npc.steering` · JK3SP × 17 · `ClearActor`, `STEER::HasBeenBlockedFor`, `SetActor`. Open and close steering requests and combine speed, braking and path-following intent.
- supporting `npc.route-danger` · JK3SP × 6 · `ClearDangerSpot`, `NAV::RegisterDangerSense`, `SetDangerSpot`. Register perceived danger and compare safe paths to navigation goals.
- new `npc.nav-regions` · JK3SP × 2 · `GetAirRegion`, `GetIslandRegion`. Resolve flight and ground island regions for navigation.
- supporting `npc.wander` · JK3SP × 5 · `NAV::ChooseClosestNeighbor`, `NAV::ChooseFarthestNeighbor@2`, `NAV::ChooseRandomNeighbor@2`. Choose a neighboring point by proximity or random selection.
- new `npc.nav-teleport` · JK3SP × 2 · `NAV::TeleportTo@1`, `NAV::TeleportTo@2`. Move the actor by a navigation teleport request.
- excluded · JK3SP × 1 · `STEER::Alignment`. STEER alignment is an unimplemented zero return.
- new `npc.steering` · JK3SP × 5 · `STEER::Blocked@1`, `STEER::FollowLeader`, `STEER::Separation`. Apply steering leader choice, spacing or blocked feedback instead of a scripted actor follow order.
- new `npc.steering` · JK3SP × 4 · `STEER::Evade`, `STEER::Flee`, `STEER::Persue@1`, `STEER::Persue@2`. Generate pursuit or escape steering relative to a target, independently of collision avoidance.
- supporting `npc.wander` · JK3SP × 1 · `STEER::Wander`. Produce the wandering steering request.
- excluded · JK2SP × 18 · `STL_ITERATE@1`, `STL_ITERATE@18`, `STL_ITERATE@9`. The index captured a loop macro inside CNode edge, CNavigator serialization, debug drawing and path selection routines. It is not a separate callable definition.
- new `npc.route-cost` · JK2SP × 1 · `operator()`. Order queued nodes by m_cost when searching navigation paths.
- new `npc.route-size` · JK3SP × 1 · `Size`. Classify actor and edge size when checking graph traversal, apart from transient obstructions.
- new `npc.nav-graph` · JK3SP × 2 · `operator[]@1`, `operator[]@2`. Expose coordinate components of nodes and edge midpoints for spatial lookup.
- supporting `npc.avoidance` · JK2SP × 8, JK3MP × 8 · `NAVNEW_AvoidCollision`, `NAVNEW_PushBlocker`, `NPC_SetBlocked`. Coordinate blocked pairs and choose avoidance, push or bypass.
- new `npc.direct-route` · JK2SP × 1, JK3MP × 1, JK3SP × 4 · `NAVNEW_ClearPathBetweenPoints`, `NAV_DirSafe`, `NPC_ClearPathToGoal`. Test the current path or requested direction against collision and movement constraints before committing travel. This is separate from cached edge revalidation.
- supporting `npc.route-clearance` · JK2SP × 2, JK3MP × 2 · `NAVNEW_TestNodeConnectionBlocked`, `NAV_CheckNodeFailedForEnt`. Check a failed connection or node for a remaining obstruction.
- new `npc.follow-route` · JK2SP × 1, JK3MP × 1 · `NAVNEW_MoveToGoal`. Execute navigation toward the current goal after the goal owner assigns it.
- new `world.laser-arm` · JK2SP × 4, JK3SP × 4 · `SP_laser_arm`, `laser_arm_fire`, `laser_arm_start`, `laser_arm_use`. Initialize and fire the activated laser arm.
- new `world.ion-cannon` · JK2SP × 4, JK3SP × 4 · `SP_misc_ion_cannon`, `ion_cannon_die`, `ion_cannon_think`, `ion_cannon_use`. Toggle ion cannon firing and process destruction.
- new `world.map-turret` · JK2SP × 7, JK3MP × 9, JK3SP × 10 · `SP_misc_ns_turret`, `turret_base_spawn_top`, `turret_turnoff`. Link base and head, track targets and change turret power or pain state.
- new `world.panel-turret` · JK2SP × 5, JK3SP × 5 · `SP_misc_panel_turret`, `panel_turret_shoot`, `panel_turret_use`. Activate the panel turret and schedule shots until destruction.
- new `world.spotlight` · JK2SP × 4, JK3SP × 4 · `SP_misc_spotlight`, `spotlight_link`, `spotlight_think`, `spotlight_use`. Link and toggle a targeting spotlight and update its direction.
- supporting `npc.portable-target` · JK2SP × 1, JK3SP × 1 · `pas_adjust_enemy`. Update the portable turret's existing opponent.
- new `world.portable-use` · JK2SP × 1, JK3SP × 1 · `pas_use`. Respond to direct use of a deployed portable sentry.
- new `world.skeletal-turret` · JK3MP × 13 · `G2Tur_SetBoneAngles`, `turretG2_base_think`, `turretG2_turnoff`. Resolve skeletal turret aim, target acquisition, fire and bone movement.
- new `world.turret-respawn` · JK3MP × 2 · `turretG2_die`, `turretG2_respawn`. Destroy the skeletal turret and schedule its return.
- new `npc.corpse-removal` · JK2SP × 5, JK3MP × 5, JK3SP × 6 · `BodyRemovalPadTime`, `G_OkayToRemoveCorpse`, `NPC_RemoveBodyEffect`. Apply dead physics, visibility and delay checks before removing a corpse.
- supporting `npc.specialist-dispatch` · JK2SP × 15, JK3MP × 16, JK3SP × 21 · `G_CurrentBState`, `NPC_BehaviorSet_Rancor`, `NPC_Think`. Initialize NPC state and route the active behavior to its class-specific entry point. Empty initialization hooks do not establish behavior.
- excluded · JK2SP × 1, JK3SP × 1 · `NPC_InitAI`. NPC_InitAI only registers tuning and debug cvars. Their gameplay consumers make the actual decisions.
- supporting `npc.animation-library` · JK2SP × 1, JK3SP × 1 · `NPC_InitAnimTable`. Reset animation entries before loading known animation sets.
- new `npc.profile-parse` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_InitGame`. Load NPC parameters and prepare AI and animation tables at game initialization.
- excluded · JK3MP × 1 · `NPC_InitAI`. The indexed NPC_InitAI body is empty. This callback contributes no decision in this variant.
- new `npc.droid-speech` · JK3MP × 1 · `G_DroidSounds`. Select mechanical chatter by actor class.
- excluded · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_AvoidWallsAndCliffs`. AvoidWallsAndCliffs has no executable body in these trees.
- supporting `force.trick` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_BehaviorSet_Charmed`. Dispatch temporarily charmed actors with their changed allegiance.
- new `npc.attack-hold` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_CheckAttackHold`. Carry attack input across NPC updates until the hold timer expires.
- new `mission.attack-callback` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_CheckAttackScript`. Trigger the attack script slot only on attack input.
- new `npc.solid-recovery` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_CheckInSolid`. Recover an actor found inside solid geometry.
- new `npc.facing` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_KeepCurrentFacing`. Preserve the current heading when no replacement facing is requested.
- new `npc.beam-out` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `BeamOut`, `Disappear`. Schedule disappearance after beam-out and hide the actor on completion.
- supporting `npc.flee` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `G_StartFlee`, `NPC_BSFlee`. Enter and execute flight, with Jawa-specific audio.
- new `npc.flee-voice` · JK3SP × 1 · `NPC_JawaFleeSound`. Emit the Jawa response to flight independently of steering the flee order.
- supporting `npc.leader` · JK3SP × 6 · `NPC_BSFollowLeader_AttackEnemy`, `NPC_BSFollowLeader_LookAtLeader`, `NPC_BSFollowLeader_UpdateLeader`. Retain the leader while selecting an enemy, aiming or respecting an attack that owns both channels.
- excluded · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_BSInvestigate`. The empty investigate behavior entry is distinct from active investigation event handlers.
- new `npc.sleep-wake` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_BSSleep`. Determine whether a sleeping actor wakes on a stimulus.
- supporting `npc.orders` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_BSWait`. Hold an explicit wait behavior instead of selecting normal movement.
- supporting `npc.surrender` · JK3SP × 1 · `NPC_CanSurrender`. Apply actor exceptions before permitting surrender.
- supporting `npc.investigate` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_CheckInvestigate`. Evaluate a perceived event as an investigation candidate.
- supporting `npc.reserve` · JK2SP × 5, JK3MP × 5, JK3SP × 6 · `CP_FindCombatPointWaypoints`, `NPC_FindSquadPoint`, `SP_point_combat`. Associate combat points with waypoints, filter candidates, retry and reserve a selected point.
- supporting `npc.fire-lane` · JK2SP × 6, JK3MP × 6, JK3SP × 6 · `CanShoot`, `NPC_EvaluateShot`, `ShotThroughGlass`. Identify shot obstruction including penetrable glass before accepting fire.
- new `npc.switch-weapon` · JK2SP × 3, JK3MP × 2, JK3SP × 3 · `ChangeWeapon`, `HaveWeapon`, `NPC_ChangeWeapon`. Check weapon possession and reconfigure firing data on a weapon change.
- excluded · JK3MP × 1 · `NPC_ChangeWeapon`. The indexed NPC_ChangeWeapon body is empty. This callback contributes no decision in this variant.
- supporting `npc.aim` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `G_AimSet`. Update NPC aim skill for the active firing decision.
- new `npc.anger-alert` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `G_AngerAlert`. Announce newly hostile contact to nearby allies.
- new `npc.attack-delay` · JK2SP × 3, JK3MP × 3, JK3SP × 3 · `G_AttackDelay`, `G_CheckSaberAllyAttackDelay`, `NPC_ApplyWeaponFireDelay`, `NPC_AttackDebounceForWeapon`. Derive next legal firing time from weapon and allied saber combat conditions.
- supporting `npc.enemy-assignment` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `G_ClearEnemy`. Validate team hostility, select or clear the current enemy.
- new `npc.team-contact` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `G_TeamEnemy`. Inspect whether a teammate already has a hostile target independently of assigning one.
- new `npc.enemy-search` · JK2SP × 4, JK3MP × 4, JK3SP × 3 · `NPC_CheckEnemy`, `NPC_CheckPossibleEnemy`, `NPC_PickEnemy`, `ValidEnemy`. Evaluate hostility and select a candidate before committing enemy replacement.
- new `npc.server-saber-toggle` · JK3MP × 1 · `G_ForceSaberOn`. Resolve explicit saber activation or automatic enemy acquisition through server saber state checks.
- new `npc.weapon-range` · JK2SP × 3, JK3MP × 3, JK3SP × 3 · `IdealDistance`, `NPC_EnemyTooFar`, `NPC_MaxDistSquaredForWeapon`. Evaluate weapon-specific ideal spacing and maximum enemy distance.
- new `npc.attack-admission` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `NPC_CheckCanAttack`, `ShootThink`. Resolve NPC attack eligibility and apply shooting intent.
- new `npc.defend-ally` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `NPC_CheckDefend`, `NPC_PickAlly`. Select an ally and evaluate defensive intervention.
- supporting `npc.weapon-recovery` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_SetPickUpGoal`. Set the movement goal to the chosen pickup.
- excluded · JK2SP × 1 · `STL_ITERATE`. The index captured a loop macro inside NPC_FindCombatPoint candidate filtering. It is not a separate callable definition.
- supporting `npc.goal-test` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `G_BoundsOverlap`, `ReachedGoal`. Test actor bounds against arrival tolerance.
- new `npc.goal-stack` · JK2SP × 3, JK3MP × 3, JK3SP × 3 · `NPC_ClearGoal`, `NPC_SetGoal`, `SetGoal`. Set and clear the current NPC goal including prior goal restoration.
- excluded · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `Debug_NPCPrintf`, `Debug_Printf`. Diagnostic NPC text does not select behavior.
- new `npc.move-intent` · JK2SP × 7, JK3MP × 7, JK3SP × 5 · `G_UcmdMoveForDir`, `NPC_GetMoveDirection`, `NPC_SlideMoveToGoal`. Derive command direction and facing from route choices including sliding toward a goal.
- supporting `mission.roff` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_ApplyRoff`. Apply an active motion track before ordinary locomotion.
- new `npc.navigation-jump` · JK3SP × 5 · `NPC_CanTryJump`, `NPC_JumpBackingUp`, `NPC_Jumping`. Test autonomous jump readiness, back up as needed and manage airborne pose and audio.
- new `npc.direct-route` · JK2SP × 1, JK3MP × 1 · `NPC_ClearPathToGoal`. Test the current path or requested direction against collision and movement constraints before committing travel. This is separate from cached edge revalidation.
- new `npc.ladder` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_LadderMove`. Select vertical commands while traversing ladders.
- new `npc.turret-enemy` · JK3SP × 1 · `G_CheckControlledTurretEnemy`. Resolve a controlled turret to the actor responsible for it when evaluating hostility.
- excluded · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `NPC_CheckAllClear`, `NPC_CheckPlayerAim`. CheckAllClear and CheckPlayerAim are empty in the indexed variants.
- new `npc.use-response` · JK2SP × 2, JK3MP × 3, JK3SP × 2 · `NPC_Respond`, `NPC_Use`, `NPC_UseResponse`. Decide whether a use request triggers a response and select its speech.
- new `npc.pain-voice` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_SetPainEvent`. Suppress the pain event under voice task or impact-death conditions and otherwise report relative health.
- new `npc.reactive-gaze` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_TempLookTarget`. Override gaze for a limited response interval rather than choosing an idle point of interest.
- new `npc.visibility` · JK2SP × 14, JK3MP × 14, JK3SP × 16 · `CanSee`, `G_ClearLineOfSight`, `NPC_GetVFOVPercentage`. Determine line of sight, facing coverage and distance eligibility separately from alert priority.
- new `npc.danger-response` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `G_CheckForDanger`, `NPC_CheckForDanger`. Decide when a perceived event requires evasive action.
- supporting `npc.alert-pool` · JK2SP × 2, JK3MP × 4, JK3SP × 2 · `G_CheckSightEvents`, `G_CheckSoundEvents`, `NPC_CheckAlertEvents`, `RemoveOldestAlert`. Scan alert senses and remove the oldest entry when capacity is reached.
- supporting `npc.interest-gaze` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `SP_target_interest`. Register a look-interest target.
- new `npc.confusion-speech` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_PlayConfusionSound`. Dispatch confusion sounds by NPC class.
- excluded · JK2SP × 4, JK3MP × 4, JK3SP × 4 · `Cmd_NPC_f`, `NPC_PrintScore`, `Svcmd_NPC_f`. NPC command, scoring dump and manual spawn or kill diagnostics lie outside ordinary actor spawn decisions.
- new `npc.spawn-flags` · JK2SP × 1, JK3MP × 1, JK3SP × 2 · `G_ClassSetDontFlee`, `NPC_DefaultScriptFlags`. Initialize authored AI script flags and class-specific flee exemptions.
- new `npc.spawn-effects` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_SetFX_SpawnStates`. Apply arrival effects to the new NPC at spawn.
- supporting `mission.spawn` · JK2SP × 3, JK3MP × 5, JK3SP × 2 · `NPC_PrecacheType`, `NPC_SpawnType`, `SP_NPC_spawner`. Initialize a campaign or server spawner, allocate NPC data and bind class-specific spawn behavior.
- new `npc.touch-response` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_TouchFunc`. Route actor touches after spawning independently of definition lookup.
- new `npc.spawn-safety` · JK2SP × 1, JK3MP × 2, JK3SP × 2 · `NPC_SafeSpawn`, `NPC_ShySpawn`, `NPC_SpotWouldTelefrag`. Test occupancy and avoid visible shy spawns before creating the actor.
- new `npc.start-weapons` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `NPC_SetWeapons`, `NPC_WeaponsForTeam`. Grant initial weapons based on team and class.
- excluded · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_SpawnEffect`. SpawnEffect has no executable body in the indexed versions.
- supporting `vehicle.profile` · JK3MP × 1 · `NPC_VehiclePrecache`. Precache and activate a configured vehicle spawner.
- new `vehicle.spawn-activation` · JK3MP × 1, JK3SP × 1 · `NPC_VehicleSpawnUse`. Respond to a use event for an authored vehicle spawner.
- supporting `jedi.spawn` · JK2SP × 1, JK3MP × 3, JK3SP × 6 · `SP_NPC_Alora`, `SP_NPC_Ragnos`, `SP_NPC_Tavion_New`. Select named Jedi profiles before forwarding to the standard spawner.
- supporting `mission.spawn` · JK2SP × 17, JK3MP × 20, JK3SP × 25 · `SP_NPC_Bartender`, `SP_NPC_MonMothma`, `SP_NPC_Weequay`. Resolve named civilian, ally and mercenary NPC class aliases into spawner data.
- supporting `npc.specialist-bounty` · JK3SP × 1 · `SP_NPC_BobaFett`. Prepare the Boba Fett spawn definition and assets.
- new `npc.cultist-profile` · JK3MP × 5, JK3SP × 5 · `SP_NPC_Cultist`, `SP_NPC_Cultist_Saber`, `SP_NPC_Reborn_New`. Select Cultist and Reborn loadout variants using the authored spawn flags or type override.
- supporting `jedi.destroyer` · JK3MP × 1, JK3SP × 1 · `SP_NPC_Cultist_Destroyer`. Resolve the melee Cultist Destroyer profile before spawn.
- supporting `vehicle.autonomous` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `SP_NPC_Droid_ATST`. Bind the autonomous walker type and assets.
- new `npc.droid-profile` · JK2SP × 11, JK3MP × 11, JK3SP × 13 · `SP_NPC_Droid_Assassin`, `SP_NPC_Droid_Protocol`, `SP_NPC_Droid_Sentry`. Route mechanical NPC class aliases to the selected droid definition and asset registration.
- supporting `npc.galak` · JK2SP × 1, JK3MP × 1 · `SP_NPC_Galak`. Resolve the Galak profile in Outcast. The Academy placeholder does not establish a spawn path.
- excluded · JK3SP × 1 · `SP_NPC_Galak`. The indexed SP_NPC_Galak body is empty. This callback contributes no decision in this variant.
- new `npc.trooper-profile` · JK2SP × 3, JK3MP × 4, JK3SP × 7 · `SP_NPC_HazardTrooper`, `SP_NPC_Snowtrooper`, `SP_NPC_SwampTrooper`. Choose specialized infantry role and loadout from the trooper spawner.
- new `npc.creature-profile` · JK2SP × 9, JK3MP × 11, JK3SP × 13 · `SP_NPC_MineMonster`, `SP_NPC_Monster_Lizard`, `SP_NPC_Monster_Wampa`. Bind creature spawners to default or variant model and behavior profiles.
- new `npc.trooper-profile` · JK3MP × 1 · `SP_NPC_Tusken`. SP_NPC_Tusken selects the server sniper or ordinary Tusken by flags without the campaign staff AI.
- supporting `npc.specialist-tusken` · JK3SP × 1 · `SP_NPC_Tusken`. Resolve the Tusken spawner's equipment variant.
- excluded · JK3MP × 1 · `WP_SetSaberModel`. The Academy server hook returns 1 without binding the saber. The source FIXME specifically leaves client notification unimplemented.
- new `npc.animation-events` · JK3SP × 3 · `CG_CheckAnimFrameForEventType`, `G_ParseAnimationEvtFile`, `ParseAnimationEvtBlock`. Parse animation event blocks and test active frame ranges.
- supporting `npc.animation-library` · JK2SP × 3, JK3MP × 2, JK3SP × 4 · `CG_NPC_Precache`, `NPC_Precache`, `NPC_PrecacheByClassName`. Resolve model-specific animation dependencies during precache.
- new `npc.profile-parse` · JK2SP × 8, JK3MP × 3, JK3SP × 6 · `G_ParseLiteral`, `TranslateClassName`, `TranslateTeamName`. Translate NPC data tokens to class, rank, team, saber color and movement parameters.
- new `npc.random-appearance` · JK2SP × 1, JK3MP × 1 · `NPC_BuildRandom`. Select a randomized appearance from eligible model and color choices. Academy uses an empty hook.
- excluded · JK3SP × 1 · `NPC_BuildRandom`. The indexed NPC_BuildRandom body is empty. This callback contributes no decision in this variant.
- new `npc.loadout-precache` · JK2SP × 1, JK3MP × 1, JK3SP × 2 · `NPC_Jawa_Precache`, `NPC_PrecacheWeapons`. Register class-specific Jawa and weapon dependencies for spawned NPCs.
- new `npc.reaction-time` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_ReactionTime`. Derive the NPC reaction interval from actor configuration.
- new `npc.bolt-range` · JK2SP × 1, JK3MP × 5, JK3SP × 6 · `CalcEntitySpot`, `NPC_EnemyRangeFromBolt`, `NPC_GetEntsNearBolt`. Resolve entity spots or skeletal attachment transforms and test nearby entities or range.
- new `npc.enemy-search` · JK2SP × 6, JK3MP × 6, JK3SP × 7 · `G_ValidEnemy`, `NPC_FindNearestEnemy`, `NPC_ValidEnemy`. Validate a candidate and choose between players and nearby enemies before replacing an active opponent.
- supporting `npc.jet-cycle` · JK3SP × 2 · `JET_FlyStart`, `JET_Flying`. Request jet flight and query whether it is active.
- supporting `npc.aim` · JK2SP × 3, JK3MP × 3, JK3SP × 3 · `NPC_AimWiggle`, `NPC_UpdateFiringAngles`, `NPC_UpdateShootAngles`. Adjust firing direction and deliberate aim spread.
- new `npc.attack-admission` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `NPC_CheckCanAttackExt`. Check extended attack eligibility before firing.
- supporting `force.trick` · JK2SP × 1, JK3MP × 1 · `NPC_CheckCharmed`. Check charm expiration and restore ordinary behavior.
- new `npc.reactive-gaze` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `NPC_CheckLookTarget`, `NPC_ClearLookTarget`. Validate or clear an existing look target separately from idle interest point scoring.
- new `npc.watched` · JK3MP × 1 · `NPC_SomeoneLookingAtMe`. Check whether another actor is looking at this NPC.
- new `npc.reconsider-player` · JK2SP × 1, JK3SP × 1 · `NPC_CheckPlayerDistance`. Reconsider a closer player than the current enemy. The MP stub always declines.
- excluded · JK3MP × 1 · `NPC_CheckPlayerDistance`. The server distance helper always returns false and cannot reconsider the player.
- new `npc.visibility` · JK2SP × 1, JK3MP × 6, JK3SP × 1 · `NPC_ClearLOS`, `NPC_ClearLOS4`, `NPC_TargetVisible`. Resolve line-of-sight variants used by NPC target scans.
- new `npc.facing` · JK2SP × 4, JK3MP × 4, JK3SP × 4 · `NPC_FaceEnemy`, `NPC_FaceEntity`, `NPC_FacePosition`, `NPC_UpdateAngles`. Update heading toward an enemy, entity or position.
- new `npc.model-overrides` · JK3MP × 2 · `NPC_SetBoneAngles`, `NPC_SetSurfaceOnOff`. Set skeletal angles or switch individual model surfaces on the NPC.
- new `npc.team-strength` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `SetTeamNumbers`. Count live members and estimate team strength before group decisions.

### Server Wampa and walker scope

Move eight NPC_AI_Wampa.c definitions from npc.server-wampa-combat to the corresponding Wampa attack, contact, pursuit and roar decisions. NPC_BSWampa_Default retains the server enemy selection gate. In NPC_AI_Atst.c, ATST_PlayEffect is under #if 0 and G_ATSTCheckPain comments out component loss. The active branch chooses one of two damage sounds.

## Retail-first scope review

### Scope npc-anger-alert

**Spread hostility to nearby allies** · `npc.anger-alert`

AddAlertEvent stores stimuli separately from transmitting enemy ownership.

- **JK2SP** · applies · NPC_combat.cpp G_AngerAlert. Announce newly hostile contact to nearby allies. `game/NPC_combat.cpp:G_AngerAlert`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_combat.cpp G_AngerAlert. Announce newly hostile contact to nearby allies. `game/NPC_combat.cpp:G_AngerAlert`
- **JK3MP** · applies · NPC_combat.c G_AngerAlert. Announce newly hostile contact to nearby allies. `game/NPC_combat.c:G_AngerAlert`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-animal-herd

**Choose a herd leader for free animals** · `npc.animal-herd`

RunToLeader concerns commanded followers rather than herd membership.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Academy animal herd route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Animal.cpp NPC_AnimalUpdateLeader. Select a herd leader and dispatch unmounted animal behavior independently of rider input. `game/AI_Animal.cpp:NPC_AnimalUpdateLeader`, `game/AI_Animal.cpp:NPC_BSAnimal_Default`
- **JK3MP** · excluded · G_SetAnimalVehicleFunctions installs animal vehicle movement and orientation callbacks. NPC_RunBehavior does not dispatch SP free-animal pack selection.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-animal-player-readiness

**Wait for player readiness before herd interaction** · `npc.animal-player-readiness`

Animal leader updates consume player readiness apart from spawn completion.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Academy animal herd route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Animal checks TEAM_ACTIVE and a 100 ms entry delay through G_PlayerSpawned. `game/g_client.cpp:G_PlayerSpawned`
- **JK3MP** · excluded · The MP animal vehicle updates consume rider state. There is no herd threat selection seeded by a local player after the SP entry delay.

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope npc-animation-events

**Bind and dispatch NPC animation events** · `npc.animation-events`

PlayAnimation selects a clip before frame-event processing.

- **JK2SP** · applies · G_ParseAnimFileSet calls CG_ParseAnimationSndFile. CG_PlayerAnimation dispatches frame crossings for actor sounds. This is the sound-only predecessor to Academy events. `cgame/cg_players.cpp:CG_ParseAnimationSndFile`, `cgame/cg_players.cpp:CG_PlayerAnimSounds`, `cgame/cg_players.cpp:CGG2_AnimSounds`
- **JK2MP** · excluded · CG_RegisterClientModelname reads animation.cfg for player and bot models. The MP animation and footstep paths do not bind NPC per-frame event tables.
- **JK3SP** · applies · NPC_stats loads ordinary, cinematic and model-specific events. ParseAnimationEvtBlock checks event type and frame through CG_CheckAnimFrameForEventType. `game/NPC_stats.cpp:CG_CheckAnimFrameForEventType`, `game/NPC_stats.cpp:G_ParseAnimationEvtFile`, `game/NPC_stats.cpp:ParseAnimationEvtBlock`
- **JK3MP** · applies · BG_ParseAnimationEvtFile loads typed animation events. CG_PlayerAnimEvents and CG_PlayerAnimEventDo dispatch client-side actor frame events. `game/bg_panimate.c:BG_ParseAnimationEvtFile`, `game/bg_panimate.c:ParseAnimationEvtBlock`, `cgame/cg_players.c:CG_PlayerAnimEvents`, `cgame/cg_players.c:CG_PlayerAnimEventDo`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-assassin-repel

**Repel actors inside an Assassin shield** · `npc.assassin-repel`

Shield state before dispatch does not prove a radial impulse in ThinkNPC.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Assassin droid shield route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_AssassinDroid.cpp BubbleShield_PushEnt. Repel nearby entities within the active bubble radius separately from deciding to raise it. `game/AI_AssassinDroid.cpp:BubbleShield_PushEnt`, `game/AI_AssassinDroid.cpp:BubbleShield_PushRadiusEnts`
- **JK3MP** · excluded · Server NPC_RunBehavior has no Assassin shield controller. OpenJK enables a separate Galak Mech branch disabled in d71d53e. Neither provides Assassin radius repulsion.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-attack-admission

**Admit an NPC shot** · `npc.attack-admission`

Attack consumes firing intent independently of visibility and timing checks.

- **JK2SP** · applies · NPC_combat.cpp NPC_CheckCanAttack. Resolve NPC attack eligibility and apply shooting intent. `game/NPC_combat.cpp:NPC_CheckCanAttack`, `game/NPC_combat.cpp:ShootThink`, `game/NPC_utils.cpp:NPC_CheckCanAttackExt`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_combat.cpp NPC_CheckCanAttack. Resolve NPC attack eligibility and apply shooting intent. `game/NPC_combat.cpp:NPC_CheckCanAttack`, `game/NPC_combat.cpp:ShootThink`, `game/NPC_utils.cpp:NPC_CheckCanAttackExt`
- **JK3MP** · applies · NPC_combat.c NPC_CheckCanAttack. Resolve NPC attack eligibility and apply shooting intent. `game/NPC_combat.c:NPC_CheckCanAttack`, `game/NPC_combat.c:ShootThink`, `game/NPC_utils.c:NPC_CheckCanAttackExt`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-attack-delay

**Set the next legal attack time** · `npc.attack-delay`

AttackRanged scheduling differs from line-of-fire checks.

- **JK2SP** · applies · NPC_combat.cpp G_AttackDelay. Derive next legal firing time from weapon and allied saber combat conditions. `game/NPC_combat.cpp:G_AttackDelay`, `game/NPC_combat.cpp:NPC_ApplyWeaponFireDelay`, `game/NPC_combat.cpp:NPC_AttackDebounceForWeapon`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_combat.cpp G_AttackDelay. Derive next legal firing time from weapon and allied saber combat conditions. `game/NPC_combat.cpp:G_AttackDelay`, `game/NPC_combat.cpp:G_CheckSaberAllyAttackDelay`, `game/NPC_combat.cpp:NPC_ApplyWeaponFireDelay`
- **JK3MP** · applies · NPC_combat.c G_AttackDelay. Derive next legal firing time from weapon and allied saber combat conditions. `game/NPC_combat.c:G_AttackDelay`, `game/NPC_combat.c:NPC_ApplyWeaponFireDelay`, `game/NPC_combat.c:NPC_AttackDebounceForWeapon`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-attack-hold

**Keep attack input held** · `npc.attack-hold`

CancelScriptedShots concerns interruption rather than continuous input.

- **JK2SP** · applies · NPC.cpp NPC_CheckAttackHold. Carry attack input across NPC updates until the hold timer expires. `game/NPC.cpp:NPC_CheckAttackHold`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC.cpp NPC_CheckAttackHold. Carry attack input across NPC updates until the hold timer expires. `game/NPC.cpp:NPC_CheckAttackHold`
- **JK3MP** · applies · NPC.c NPC_CheckAttackHold. Carry attack input across NPC updates until the hold timer expires. `game/NPC.c:NPC_CheckAttackHold`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-attack-roll

**Allow an NPC roll during attack** · `npc.attack-roll`

State_DefaultCombat and movement admission have different responsibilities.

- **JK2SP** · excluded · Outcast PM_WeaponLightsaber has no forward-roll stab transition. The roll movement check is not an autonomous decision to attack from a roll.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · bg_pmove.cpp PM_NPCCheckAttackRoll. Decide whether an NPC may initiate a roll during its attack. `game/bg_pmove.cpp:PM_NPCCheckAttackRoll`
- **JK3MP** · excluded · PM_WeaponLightsaber can convert a final 250 ms forward roll to a stab only on BUTTON_ATTACK. No NPC rank, FOV and chance override supplies the missing input.

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope npc-beam-out

**Hide an actor after beam-out** · `npc.beam-out`

Event_CheckRemoval handles lifetime rather than timed disappearance effects.

- **JK2SP** · applies · NPC_behavior.cpp BeamOut. Schedule disappearance after beam-out and hide the actor on completion. `game/NPC_behavior.cpp:BeamOut`, `game/NPC_behavior.cpp:Disappear`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_behavior.cpp BeamOut. Schedule disappearance after beam-out and hide the actor on completion. `game/NPC_behavior.cpp:BeamOut`, `game/NPC_behavior.cpp:Disappear`
- **JK3MP** · applies · NPC_behavior.c BeamOut. Schedule disappearance after beam-out and hide the actor on completion. `game/NPC_behavior.c:BeamOut`, `game/NPC_behavior.c:Disappear`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-blocker-enemy

**Consider a movement blocker as an enemy** · `npc.blocker-enemy`

CheckForEnemy differs from movement-triggered acquisition.

- **JK2SP** · applies · to AI_CheckEnemyCollision source review only. No live caller confirmed in jk2sp game dispatch. `game/AI_Utils.cpp:AI_CheckEnemyCollision`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · excluded · NPC_MoveToGoal switches between STEER and NAV to avoid blockers. The separate AI_CheckEnemyCollision blocker-to-enemy helper from Outcast is not called by either path.
- **JK3MP** · applies · to AI_CheckEnemyCollision source review only. No live caller confirmed in jk3mp game dispatch. `game/NPC_AI_Utils.c:AI_CheckEnemyCollision`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-boba-pain

**Handle Boba damage while fighting** · `npc.boba-pain`

AdjustHealthByDamage limits lethal damage apart from pain reactions.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Boba Fett route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_BobaFett.cpp Boba_Pain. Apply Boba-specific pain response before returning to tactical selection. `game/AI_BobaFett.cpp:Boba_Pain`
- **JK3MP** · excluded · Server Boba flight, flame and weapon choices reside in NPC_AI_Jedi. NPC_Pain has no saber-hit tactic reset or flame torso restoration specific to Boba.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-boba-weapon

**Select Boba weapons and firing modes** · `npc.boba-weapon`

BobaTacticsSelect and BobaUpdate precede weapon execution.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Boba Fett route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_BobaFett.cpp Boba_ChangeWeapon. Select and fire the hunter's ordinary weapon outside the dedicated flame tick. `game/AI_BobaFett.cpp:Boba_ChangeWeapon`, `game/AI_BobaFett.cpp:Boba_Fire`, `game/AI_BobaFett.cpp:Boba_FireDecide`
- **JK3MP** · applies · Boba_ChangeWeapon in the server Jedi controller. Full SP fire tactics unconfirmed. `game/NPC_AI_Jedi.c:Boba_ChangeWeapon`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-bolt-range

**Measure range from skeletal attachment points** · `npc.bolt-range`

GetAttachedMuzzle and ActorHeadSpot supply positions independently of firing permission.

- **JK2SP** · applies · NPC_utils.cpp CalcEntitySpot. Resolve entity spots or skeletal attachment transforms and test nearby entities or range. `game/NPC_utils.cpp:CalcEntitySpot`
- **JK2MP** · excluded · WP_SaberPositionUpdate reads a weapon bolt and constructs fixed blade endpoints. BotGetWeaponRange rates weapon categories. Neither identifies targets by range around an NPC attachment.
- **JK3SP** · applies · NPC_utils.cpp CalcEntitySpot. Resolve entity spots or skeletal attachment transforms and test nearby entities or range. `game/NPC_utils.cpp:CalcEntitySpot`, `game/NPC_utils.cpp:G_GetBoltPosition`, `game/NPC_utils.cpp:G_GetEntsNearBolt`, `game/NPC_utils.cpp:NPC_EnemyRangeFromBolt`, `game/NPC_utils.cpp:NPC_EntRangeFromBolt`, `game/NPC_utils.cpp:NPC_GetEntsNearBolt`
- **JK3MP** · applies · NPC_utils.c CalcEntitySpot. Resolve entity spots or skeletal attachment transforms and test nearby entities or range. `game/NPC_utils.c:CalcEntitySpot`, `game/NPC_utils.c:G_GetBoltPosition`, `game/NPC_utils.c:NPC_EnemyRangeFromBolt`, `game/NPC_utils.c:NPC_EntRangeFromBolt`, `game/NPC_utils.c:NPC_GetEntsNearBolt`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-civilian-default

**Select civilian idle or emergency behavior** · `npc.civilian-default`

UsesDefaultBehavior dispatch is distinct from civilian policy.

- **JK2SP** · excluded · NPC_RunBehavior routes neutral protocol and Ugnaught actors through default behavior and other neutral droids through droid behavior. No dedicated civilian emergency selection.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Civilian.cpp NPC_BSCivilian_Default. Resolve the civilian default response independently of armed troop tactics. `game/AI_Civilian.cpp:NPC_BSCivilian_Default`
- **JK3MP** · excluded · NPC_RunBehavior sends neutral protocol, Ugnaught and Jawa actors to the default set. There is no civilian-specific evacuation or idle controller.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-confusion-speech

**Choose a confusion response sound** · `npc.confusion-speech`

RespondToMindTrick handles the effect separately from class-specific speech.

- **JK2SP** · applies · NPC_sounds.cpp NPC_PlayConfusionSound. Dispatch confusion sounds by NPC class. `game/NPC_sounds.cpp:NPC_PlayConfusionSound`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_sounds.cpp NPC_PlayConfusionSound. Dispatch confusion sounds by NPC class. `game/NPC_sounds.cpp:NPC_PlayConfusionSound`
- **JK3MP** · applies · NPC_sounds.c NPC_PlayConfusionSound. Dispatch confusion sounds by NPC class. `game/NPC_sounds.c:NPC_PlayConfusionSound`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-corpse-removal

**Retire an NPC corpse** · `npc.corpse-removal`

Event_CheckRemoval follows Killed independently of attack death attribution.

- **JK2SP** · applies · NPC.cpp DeadThink. Apply dead physics, visibility and delay checks before removing a corpse. `game/NPC.cpp:BodyRemovalPadTime`, `game/NPC.cpp:CorpsePhysics`, `game/NPC.cpp:DeadThink`, `game/NPC.cpp:NPC_RemoveBody`, `game/NPC.cpp:NPC_RemoveBodyEffect`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC.cpp DeadThink. Apply dead physics, visibility and delay checks before removing a corpse. `game/NPC.cpp:BodyRemovalPadTime`, `game/NPC.cpp:CorpsePhysics`, `game/NPC.cpp:DeadThink`, `game/NPC.cpp:G_OkayToRemoveCorpse`, `game/NPC.cpp:NPC_RemoveBody`, `game/NPC.cpp:NPC_RemoveBodyEffect`
- **JK3MP** · applies · NPC.c DeadThink. Apply dead physics, visibility and delay checks before removing a corpse. `game/NPC.c:BodyRemovalPadTime`, `game/NPC.c:CorpsePhysics`, `game/NPC.c:DeadThink`, `game/NPC.c:NPC_RemoveBody`, `game/NPC.c:NPC_RemoveBodyEffect`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-creature-profile

**Choose creature spawner profiles** · `npc.creature-profile`

Spawn requires an authored profile before family-specific combat.

- **JK2SP** · applies · NPC_spawn.cpp SP_NPC_MineMonster. Bind creature spawners to default or variant model and behavior profiles. `game/NPC_spawn.cpp:SP_NPC_MineMonster`, `game/NPC_spawn.cpp:SP_NPC_Monster_Claw`, `game/NPC_spawn.cpp:SP_NPC_Monster_Fish`, `game/NPC_spawn.cpp:SP_NPC_Monster_Flier2`, `game/NPC_spawn.cpp:SP_NPC_Monster_Glider`, `game/NPC_spawn.cpp:SP_NPC_Monster_Howler`, `game/NPC_spawn.cpp:SP_NPC_Monster_Lizard`, `game/NPC_spawn.cpp:SP_NPC_Monster_Murjj`, `game/NPC_spawn.cpp:SP_NPC_Monster_Swamp`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_spawn.cpp SP_NPC_MineMonster. Bind creature spawners to default or variant model and behavior profiles. `game/NPC_spawn.cpp:SP_NPC_MineMonster`, `game/NPC_spawn.cpp:SP_NPC_Monster_Claw`, `game/NPC_spawn.cpp:SP_NPC_Monster_Fish`, `game/NPC_spawn.cpp:SP_NPC_Monster_Flier2`, `game/NPC_spawn.cpp:SP_NPC_Monster_Glider`, `game/NPC_spawn.cpp:SP_NPC_Monster_Howler`, `game/NPC_spawn.cpp:SP_NPC_Monster_Lizard`, `game/NPC_spawn.cpp:SP_NPC_Monster_Murjj`, `game/NPC_spawn.cpp:SP_NPC_Monster_Mutant_Rancor`, `game/NPC_spawn.cpp:SP_NPC_Monster_Rancor`, `game/NPC_spawn.cpp:SP_NPC_Monster_Sand_Creature`, `game/NPC_spawn.cpp:SP_NPC_Monster_Swamp`, `game/NPC_spawn.cpp:SP_NPC_Monster_Wampa`
- **JK3MP** · applies · NPC_spawn.c SP_NPC_MineMonster. Bind creature spawners to default or variant model and behavior profiles. `game/NPC_spawn.c:SP_NPC_MineMonster`, `game/NPC_spawn.c:SP_NPC_Monster_Claw`, `game/NPC_spawn.c:SP_NPC_Monster_Fish`, `game/NPC_spawn.c:SP_NPC_Monster_Flier2`, `game/NPC_spawn.c:SP_NPC_Monster_Glider`, `game/NPC_spawn.c:SP_NPC_Monster_Howler`, `game/NPC_spawn.c:SP_NPC_Monster_Lizard`, `game/NPC_spawn.c:SP_NPC_Monster_Murjj`, `game/NPC_spawn.c:SP_NPC_Monster_Rancor`, `game/NPC_spawn.c:SP_NPC_Monster_Swamp`, `game/NPC_spawn.c:SP_NPC_Monster_Wampa`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-cultist-profile

**Choose cultist and Reborn variants** · `npc.cultist-profile`

Jedi::Spawn consumes equipment separately from mapping selectable archetypes.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Academy cultist loadout route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_spawn.cpp SP_NPC_Cultist. Select Cultist and Reborn loadout variants using the authored spawn flags or type override. `game/NPC_spawn.cpp:SP_NPC_Cultist`, `game/NPC_spawn.cpp:SP_NPC_Cultist_Commando`, `game/NPC_spawn.cpp:SP_NPC_Cultist_Saber`, `game/NPC_spawn.cpp:SP_NPC_Cultist_Saber_Powers`, `game/NPC_spawn.cpp:SP_NPC_Reborn_New`
- **JK3MP** · applies · NPC_spawn.c SP_NPC_Cultist. Select Cultist and Reborn loadout variants using the authored spawn flags or type override. `game/NPC_spawn.c:SP_NPC_Cultist`, `game/NPC_spawn.c:SP_NPC_Cultist_Commando`, `game/NPC_spawn.c:SP_NPC_Cultist_Saber`, `game/NPC_spawn.c:SP_NPC_Cultist_Saber_Powers`, `game/NPC_spawn.c:SP_NPC_Reborn_New`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-danger-response

**React to a dangerous stimulus** · `npc.danger-response`

CheckAlertEvents ranks stimuli before deciding whether to evade.

- **JK2SP** · applies · NPC_senses.cpp G_CheckForDanger. Decide when a perceived event requires evasive action. `game/NPC_senses.cpp:G_CheckForDanger`, `game/NPC_senses.cpp:NPC_CheckForDanger`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_senses.cpp G_CheckForDanger. Decide when a perceived event requires evasive action. `game/NPC_senses.cpp:G_CheckForDanger`, `game/NPC_senses.cpp:NPC_CheckForDanger`
- **JK3MP** · applies · NPC_senses.c G_CheckForDanger. Decide when a perceived event requires evasive action. `game/NPC_senses.c:G_CheckForDanger`, `game/NPC_senses.c:NPC_CheckForDanger`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-defend-ally

**Choose an ally to defend** · `npc.defend-ally`

LeaderOpponent retains a commanded leader rather than selecting a beneficiary.

- **JK2SP** · applies · NPC_combat.cpp NPC_CheckDefend. Select an ally and evaluate defensive intervention. `game/NPC_combat.cpp:NPC_CheckDefend`, `game/NPC_combat.cpp:NPC_PickAlly`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_combat.cpp NPC_CheckDefend. Select an ally and evaluate defensive intervention. `game/NPC_combat.cpp:NPC_CheckDefend`, `game/NPC_combat.cpp:NPC_PickAlly`
- **JK3MP** · applies · NPC_combat.c NPC_CheckDefend. Select an ally and evaluate defensive intervention. `game/NPC_combat.c:NPC_CheckDefend`, `game/NPC_combat.c:NPC_PickAlly`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-direct-route

**Check direct travel and directional clearance** · `npc.direct-route`

TraceMovementHull is distinct from revalidating a cached blocked edge.

- **JK2SP** · applies · NPC_move.cpp NPC_ClearPathToGoal. Test the current path or requested direction against collision and movement constraints before committing travel. `game/NPC_move.cpp:NPC_ClearPathToGoal`, `game/g_nav.cpp:NAV_CheckAhead`, `game/g_nav.cpp:NAV_ClearPathToPoint`, `game/g_nav.cpp:NAV_WaypointsTooFar`, `game/g_navigator.cpp:CNavigator::TestNodeLOS`, `game/g_navigator.cpp:CNavigator::TestNodePath`, `game/g_navnew.cpp:NAVNEW_ClearPathBetweenPoints`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · g_navigator.cpp MoveTrace. Check a direct node path, sight trace or steering destination before steering. `game/g_navigator.cpp:MoveTrace@1`, `game/g_navigator.cpp:MoveTrace@2`, `game/g_navigator.cpp:STEER::SafeToGoTo`, `game/g_navnew.cpp:NAV_CheckAhead`, `game/g_navnew.cpp:NAV_DirSafe`, `game/g_navnew.cpp:NAV_MoveDirSafe`, `game/g_navnew.cpp:NPC_ClearPathToGoal`
- **JK3MP** · applies · NPC_move.c NPC_ClearPathToGoal. Test the current path or requested direction against collision and movement constraints before committing travel. `game/NPC_move.c:NPC_ClearPathToGoal`, `game/g_nav.c:NAV_CheckAhead`, `game/g_nav.c:NAV_ClearPathToPoint`, `game/g_nav.c:NAV_WaypointsTooFar`, `game/g_navnew.c:NAVNEW_ClearPathBetweenPoints`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-distribute-attack

**Spread attackers among enemies** · `npc.distribute-attack`

NearestVisibleEnemy does not by itself account for crowding.

- **JK2SP** · applies · to AI_DistributeAttack source review only. No live caller confirmed in jk2sp game dispatch. `game/AI_Utils.cpp:AI_DistributeAttack`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · to AI_DistributeAttack source review only. No live caller confirmed in jk3sp game dispatch. `game/AI_Utils.cpp:AI_DistributeAttack`
- **JK3MP** · applies · to AI_DistributeAttack source review only. No live caller confirmed in jk3mp game dispatch. `game/NPC_AI_Utils.c:AI_DistributeAttack`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-droid-profile

**Resolve mechanical spawn aliases** · `npc.droid-profile`

GroundDroid::Spawn is separate from selecting the actual droid class.

- **JK2SP** · applies · NPC_spawn.cpp SP_NPC_Droid_Gonk. Route mechanical NPC class aliases to the selected droid definition and asset registration. `game/NPC_spawn.cpp:SP_NPC_Droid_Gonk`, `game/NPC_spawn.cpp:SP_NPC_Droid_Interrogator`, `game/NPC_spawn.cpp:SP_NPC_Droid_Mark1`, `game/NPC_spawn.cpp:SP_NPC_Droid_Mark2`, `game/NPC_spawn.cpp:SP_NPC_Droid_Probe`, `game/NPC_spawn.cpp:SP_NPC_Droid_Protocol`, `game/NPC_spawn.cpp:SP_NPC_Droid_R2D2`, `game/NPC_spawn.cpp:SP_NPC_Droid_R5D2`, `game/NPC_spawn.cpp:SP_NPC_Droid_Remote`, `game/NPC_spawn.cpp:SP_NPC_Droid_Seeker`, `game/NPC_spawn.cpp:SP_NPC_Droid_Sentry`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_spawn.cpp SP_NPC_Droid_Assassin. Route mechanical NPC class aliases to the selected droid definition and asset registration. `game/NPC_spawn.cpp:SP_NPC_Droid_Assassin`, `game/NPC_spawn.cpp:SP_NPC_Droid_Gonk`, `game/NPC_spawn.cpp:SP_NPC_Droid_Interrogator`, `game/NPC_spawn.cpp:SP_NPC_Droid_Mark1`, `game/NPC_spawn.cpp:SP_NPC_Droid_Mark2`, `game/NPC_spawn.cpp:SP_NPC_Droid_Probe`, `game/NPC_spawn.cpp:SP_NPC_Droid_Protocol`, `game/NPC_spawn.cpp:SP_NPC_Droid_R2D2`, `game/NPC_spawn.cpp:SP_NPC_Droid_R5D2`, `game/NPC_spawn.cpp:SP_NPC_Droid_Remote`, `game/NPC_spawn.cpp:SP_NPC_Droid_Saber`, `game/NPC_spawn.cpp:SP_NPC_Droid_Seeker`, `game/NPC_spawn.cpp:SP_NPC_Droid_Sentry`
- **JK3MP** · applies · NPC_spawn.c SP_NPC_Droid_Gonk. Route mechanical NPC class aliases to the selected droid definition and asset registration. `game/NPC_spawn.c:SP_NPC_Droid_Gonk`, `game/NPC_spawn.c:SP_NPC_Droid_Interrogator`, `game/NPC_spawn.c:SP_NPC_Droid_Mark1`, `game/NPC_spawn.c:SP_NPC_Droid_Mark2`, `game/NPC_spawn.c:SP_NPC_Droid_Probe`, `game/NPC_spawn.c:SP_NPC_Droid_Protocol`, `game/NPC_spawn.c:SP_NPC_Droid_R2D2`, `game/NPC_spawn.c:SP_NPC_Droid_R5D2`, `game/NPC_spawn.c:SP_NPC_Droid_Remote`, `game/NPC_spawn.c:SP_NPC_Droid_Seeker`, `game/NPC_spawn.c:SP_NPC_Droid_Sentry`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-droid-speech

**Choose mechanical chatter by droid class** · `npc.droid-speech`

ImperialProbe::Chatter covers one actor rather than all server droids.

- **JK2SP** · applies · NPC_BSDroid_Default reaches Droid_Patrol, which selects Mouse, R2, R5 and Gonk chatter with class-specific sounds and patrolNoise timing. `game/AI_Droid.cpp:Droid_Patrol`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_BSDroid_Default reaches Droid_Patrol, which selects Mouse, R2, R5 and Gonk chatter with class-specific sounds and patrolNoise timing. `game/AI_Droid.cpp:Droid_Patrol`
- **JK3MP** · applies · NPC.c G_DroidSounds. Select mechanical chatter by actor class. `game/NPC.c:G_DroidSounds`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-enemy-search

**Find and validate an enemy candidate** · `npc.enemy-search`

NearestVisibleEnemy precedes OnEnemyChange and replacement side effects.

- **JK2SP** · applies · NPC_combat.cpp NPC_CheckEnemy. Evaluate hostility and select a candidate before committing enemy replacement. `game/NPC_combat.cpp:NPC_CheckEnemy`, `game/NPC_combat.cpp:NPC_CheckPossibleEnemy`, `game/NPC_combat.cpp:NPC_PickEnemy`, `game/NPC_combat.cpp:ValidEnemy`, `game/NPC_utils.cpp:NPC_CheckEnemyExt`, `game/NPC_utils.cpp:NPC_FindEnemy`, `game/NPC_utils.cpp:NPC_FindNearestEnemy`, `game/NPC_utils.cpp:NPC_FindPlayer`, `game/NPC_utils.cpp:NPC_PickEnemyExt`, `game/NPC_utils.cpp:NPC_ValidEnemy`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_combat.cpp NPC_CheckEnemy. Evaluate hostility and select a candidate before committing enemy replacement. `game/NPC_combat.cpp:NPC_CheckEnemy`, `game/NPC_combat.cpp:NPC_CheckPossibleEnemy`, `game/NPC_combat.cpp:NPC_PickEnemy`, `game/NPC_utils.cpp:G_ValidEnemy`, `game/NPC_utils.cpp:NPC_CheckEnemyExt`, `game/NPC_utils.cpp:NPC_FindEnemy`, `game/NPC_utils.cpp:NPC_FindNearestEnemy`, `game/NPC_utils.cpp:NPC_FindPlayer`, `game/NPC_utils.cpp:NPC_PickEnemyExt`, `game/NPC_utils.cpp:NPC_ValidEnemy`
- **JK3MP** · applies · NPC_combat.c NPC_CheckEnemy. Evaluate hostility and select a candidate before committing enemy replacement. `game/NPC_combat.c:NPC_CheckEnemy`, `game/NPC_combat.c:NPC_CheckPossibleEnemy`, `game/NPC_combat.c:NPC_PickEnemy`, `game/NPC_combat.c:ValidEnemy`, `game/NPC_utils.c:NPC_CheckEnemyExt`, `game/NPC_utils.c:NPC_FindEnemy`, `game/NPC_utils.c:NPC_FindNearestEnemy`, `game/NPC_utils.c:NPC_FindPlayer`, `game/NPC_utils.c:NPC_PickEnemyExt`, `game/NPC_utils.c:NPC_ValidEnemy`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-face-order

**Execute an explicit face order** · `npc.face-order`

Event_ViewTarget changes gaze independently of completing an AI behavior order.

- **JK2SP** · applies · to NPC_BSFace source review only. No live caller confirmed in jk2sp game dispatch. `game/AI_Default.cpp:NPC_BSFace`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · to NPC_BSFace source review only. No live caller confirmed in jk3sp game dispatch. `game/AI_Default.cpp:NPC_BSFace`
- **JK3MP** · applies · to NPC_BSFace source review only. No live caller confirmed in jk3mp game dispatch. `game/NPC_AI_Default.c:NPC_BSFace`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-facing

**Turn toward a world point or actor** · `npc.facing`

DirectionalTurnToward serves movement and observation outside Jedi combat.

- **JK2SP** · applies · NPC.cpp NPC_KeepCurrentFacing. Preserve the current heading when no replacement facing is requested. `game/NPC.cpp:NPC_KeepCurrentFacing`, `game/NPC_utils.cpp:NPC_FaceEnemy`, `game/NPC_utils.cpp:NPC_FaceEntity`, `game/NPC_utils.cpp:NPC_FacePosition`, `game/NPC_utils.cpp:NPC_UpdateAngles`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC.cpp NPC_KeepCurrentFacing. Preserve the current heading when no replacement facing is requested. `game/NPC.cpp:NPC_KeepCurrentFacing`, `game/NPC_utils.cpp:NPC_FaceEnemy`, `game/NPC_utils.cpp:NPC_FaceEntity`, `game/NPC_utils.cpp:NPC_FacePosition`, `game/NPC_utils.cpp:NPC_UpdateAngles`
- **JK3MP** · applies · NPC.c NPC_KeepCurrentFacing. Preserve the current heading when no replacement facing is requested. `game/NPC.c:NPC_KeepCurrentFacing`, `game/NPC_utils.c:NPC_FaceEnemy`, `game/NPC_utils.c:NPC_FaceEntity`, `game/NPC_utils.c:NPC_FacePosition`, `game/NPC_utils.c:NPC_UpdateAngles`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-failed-route

**Remember and retry failed navigation edges** · `npc.failed-route` → `npc.route-clearance`

WaypointPathCost is separate from route-clearance invalidation.

- **JK2SP** · applies · g_navigator.cpp CheckFailedEdge. Cache failed nodes and edges and recheck traversal before permitting reuse. `game/g_navigator.cpp:CNavigator::AddFailedEdge`, `game/g_navigator.cpp:CNavigator::AddFailedNode`, `game/g_navigator.cpp:CNavigator::CheckAllFailedEdges`, `game/g_navigator.cpp:CNavigator::CheckBlockedEdges`, `game/g_navigator.cpp:CNavigator::CheckFailedEdge`, `game/g_navigator.cpp:CNavigator::CheckFailedNodes`, `game/g_navigator.cpp:CNavigator::ClearAllFailedEdges`, `game/g_navigator.cpp:CNavigator::ClearFailedEdge`, `game/g_navigator.cpp:CNavigator::EdgeFailed`, `game/g_navigator.cpp:CNavigator::NodeFailed`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · uncertain · trace Academy steering against AddFailedEdge.
- **JK3MP** · uncertain · check server navigation traps against AddFailedEdge.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-flee-voice

**Play a Jawa flee line** · `npc.flee-voice`

UpdateFleeOrder controls escape movement independently of voice.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Jawa flee route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_behavior.cpp NPC_JawaFleeSound. Emit the Jawa response to flight independently of steering the flee order. `game/NPC_behavior.cpp:NPC_JawaFleeSound`
- **JK3MP** · excluded · NPC_RunBehavior can dispatch a Jawa, but NPC_StartFlee starts the ordinary flee timer or script and leaves speech as a FIXME. No distinct Jawa flee line.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-flight-classification

**Treat gravity-free actors as flying** · `npc.flight-classification`

Ground and aerial travel selection precedes TraceMovementHull.

- **JK2SP** · applies · FlyingCreature requires both nonpositive gravity and SVF_CUSTOM_GRAVITY. Navigation consumes the predicate rather than treating every zero-gravity client as airborne. `game/bg_pmove.cpp:FlyingCreature`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · FlyingCreature requires both nonpositive gravity and SVF_CUSTOM_GRAVITY. Navigation consumes the predicate rather than treating every zero-gravity client as airborne. `game/bg_pmove.cpp:FlyingCreature`
- **JK3MP** · applies · g_nav.c FlyingCreature. Treat a client with nonpositive gravity as a flying actor in navigation. `game/g_nav.c:FlyingCreature`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-flying-sentry-use

**Activate a flying sentry by use** · `npc.flying-sentry-use`

Sentry::ThinkNPC runs burst combat separately from use activation.

- **JK2SP** · applies · AI_Sentry.cpp sentry_use. Process scripted use independently of flying sentry combat. `game/AI_Sentry.cpp:sentry_use`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Sentry.cpp sentry_use. Process scripted use independently of flying sentry combat. `game/AI_Sentry.cpp:sentry_use`
- **JK3MP** · applies · NPC_AI_Sentry.c sentry_use. Process scripted use independently of flying sentry combat. `game/NPC_AI_Sentry.c:sentry_use`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-follow-route

**Follow the active route to a goal** · `npc.follow-route`

StartFallbackMove executes navigation separately from setting the destination.

- **JK2SP** · applies · g_nav.cpp NAV_MoveToGoal. Execute navigation toward the current goal after the goal owner assigns it. `game/g_nav.cpp:NAV_MoveToGoal`, `game/g_navnew.cpp:NAVNEW_MoveToGoal`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_MoveToGoal enters STEER, tries a direct goal and falls back to the entity overload of NAV::GoTo before producing movement input. `game/NPC_move.cpp:NPC_MoveToGoal`, `game/g_navigator.cpp:NAV::GoTo@2`
- **JK3MP** · applies · g_nav.c NAV_MoveToGoal. Execute navigation toward the current goal after the goal owner assigns it. `game/g_nav.c:NAV_MoveToGoal`, `game/g_navnew.c:NAVNEW_MoveToGoal`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-galak-dying

**Sequence fatal Galak explosions** · `npc.galak-dying`

GalakMech::Damage handles incoming hits before terminal effects.

- **JK2SP** · applies · AI_GalakMech.cpp GM_CreateExplosion. Schedule the staged explosions after lethal damage. `game/AI_GalakMech.cpp:GM_CreateExplosion`, `game/AI_GalakMech.cpp:GM_Dying`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · excluded · AI_GalakMech.cpp implements Pilot_MasterUpdate in Academy SP. Retaining CLASS_GALAKMECH and corpse exceptions does not supply a timed fatal explosion sequence.
- **JK3MP** · applies · NPC_AI_GalakMech.c GM_CreateExplosion. Schedule the staged explosions after lethal damage. `game/NPC_AI_GalakMech.c:GM_CreateExplosion`, `game/NPC_AI_GalakMech.c:GM_Dying`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-galak-gloat

**Switch Galak face and pose after victory** · `npc.galak-gloat`

GalakMech::Think is distinct from a staged post-victory response.

- **JK2SP** · applies · AI_GalakMech.cpp GM_StartGloat. Switch Galak face surfaces for the victory response. `game/AI_GalakMech.cpp:GM_StartGloat`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · excluded · AI_GalakMech.cpp implements Pilot_MasterUpdate in Academy SP. Retaining CLASS_GALAKMECH and corpse exceptions does not supply a post-victory face and gloat change.
- **JK3MP** · applies · NPC_AI_GalakMech.c GM_StartGloat. Switch Galak face surfaces for the victory response. `game/NPC_AI_GalakMech.c:GM_StartGloat`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-galak-laser

**Begin Galak laser fire** · `npc.galak-laser`

GalakMech shield policy does not prove laser startup.

- **JK2SP** · applies · AI_GalakMech.cpp NPC_GM_StartLaser. Start laser preparation and delay the beam for the raising animation. `game/AI_GalakMech.cpp:NPC_GM_StartLaser`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · excluded · AI_GalakMech.cpp implements Pilot_MasterUpdate in Academy SP. Retaining CLASS_GALAKMECH and corpse exceptions does not supply a laser wind-up attack.
- **JK3MP** · applies · NPC_AI_GalakMech.c NPC_GM_StartLaser. Start laser preparation and delay the beam for the raising animation. `game/NPC_AI_GalakMech.c:NPC_GM_StartLaser`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-galak-movement

**Choose Galak patrol and advance** · `npc.galak-movement`

GalakMech::Think and weapon timing have separate movement responsibilities.

- **JK2SP** · applies · AI_GalakMech.cpp GM_CheckFireState. Arbitrate Galak patrol, holding and moving while preparing fire, separately from shield conditions. `game/AI_GalakMech.cpp:GM_CheckFireState`, `game/AI_GalakMech.cpp:GM_CheckMoveState`, `game/AI_GalakMech.cpp:GM_HoldPosition`, `game/AI_GalakMech.cpp:GM_Move`, `game/AI_GalakMech.cpp:NPC_BSGM_Default`, `game/AI_GalakMech.cpp:NPC_BSGM_Patrol`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · excluded · AI_GalakMech.cpp implements Pilot_MasterUpdate in Academy SP. Retaining CLASS_GALAKMECH and corpse exceptions does not supply an autonomous walker patrol and advance policy.
- **JK3MP** · applies · NPC_AI_GalakMech.c GM_CheckFireState. Arbitrate Galak patrol, holding and moving while preparing fire, separately from shield conditions. `game/NPC_AI_GalakMech.c:GM_CheckFireState`, `game/NPC_AI_GalakMech.c:GM_CheckMoveState`, `game/NPC_AI_GalakMech.c:GM_HoldPosition`, `game/NPC_AI_GalakMech.c:GM_Move`, `game/NPC_AI_GalakMech.c:NPC_BSGM_Default`, `game/NPC_AI_GalakMech.c:NPC_BSGM_Patrol`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-goal-stack

**Set or clear temporary NPC goals** · `npc.goal-stack`

Event_StartNavGoal addresses a scripted destination rather than restoring an earlier goal.

- **JK2SP** · applies · NPC_goal.cpp NPC_ClearGoal. Set and clear the current NPC goal including prior goal restoration. `game/NPC_goal.cpp:NPC_ClearGoal`, `game/NPC_goal.cpp:NPC_SetGoal`, `game/NPC_goal.cpp:SetGoal`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_goal.cpp NPC_ClearGoal. Set and clear the current NPC goal including prior goal restoration. `game/NPC_goal.cpp:NPC_ClearGoal`, `game/NPC_goal.cpp:NPC_SetGoal`, `game/NPC_goal.cpp:SetGoal`
- **JK3MP** · applies · NPC_goal.c NPC_ClearGoal. Set and clear the current NPC goal including prior goal restoration. `game/NPC_goal.c:NPC_ClearGoal`, `game/NPC_goal.c:NPC_SetGoal`, `game/NPC_goal.c:SetGoal`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-grenadier-patrol

**Scan during grenadier patrol** · `npc.grenadier-patrol`

RangedAttackJK3 handles attacks after acquisition.

- **JK2SP** · applies · AI_Grenadier.cpp NPC_BSGrenadier_Patrol. Scan patrol for an opponent before grenadier combat begins. `game/AI_Grenadier.cpp:NPC_BSGrenadier_Patrol`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Grenadier.cpp NPC_BSGrenadier_Patrol. Scan patrol for an opponent before grenadier combat begins. `game/AI_Grenadier.cpp:NPC_BSGrenadier_Patrol`
- **JK3MP** · applies · NPC_AI_Grenadier.c NPC_BSGrenadier_Patrol. Scan patrol for an opponent before grenadier combat begins. `game/NPC_AI_Grenadier.c:NPC_BSGrenadier_Patrol`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-grenadier-pursuit

**Pursue, retreat or hold as a grenadier** · `npc.grenadier-pursuit`

RangedAttackJK3 shot safety does not determine ordinary squad movement.

- **JK2SP** · applies · AI_Grenadier.cpp Grenadier_CheckMoveState. Apply chase permissions, retreat or hold position as squad state changes. `game/AI_Grenadier.cpp:Grenadier_CheckMoveState`, `game/AI_Grenadier.cpp:Grenadier_HoldPosition`, `game/AI_Grenadier.cpp:Grenadier_Move`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Grenadier.cpp Grenadier_CheckMoveState. Apply chase permissions, retreat or hold position as squad state changes. `game/AI_Grenadier.cpp:Grenadier_CheckMoveState`, `game/AI_Grenadier.cpp:Grenadier_HoldPosition`, `game/AI_Grenadier.cpp:Grenadier_Move`
- **JK3MP** · applies · NPC_AI_Grenadier.c Grenadier_CheckMoveState. Apply chase permissions, retreat or hold position as squad state changes. `game/NPC_AI_Grenadier.c:Grenadier_CheckMoveState`, `game/NPC_AI_Grenadier.c:Grenadier_HoldPosition`, `game/NPC_AI_Grenadier.c:Grenadier_Move`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-grenadier-reaction

**React to grenadier pain or confusion** · `npc.grenadier-reaction`

Stormtrooper::Pain is distinct from specialist reactions.

- **JK2SP** · applies · to NPC_Grenadier_Pain source review only. No live caller confirmed in jk2sp game dispatch. `game/AI_Grenadier.cpp:NPC_Grenadier_Pain`, `game/AI_Grenadier.cpp:NPC_Grenadier_PlayConfusionSound`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · to NPC_Grenadier_Pain source review only. No live caller confirmed in jk3sp game dispatch. `game/AI_Grenadier.cpp:NPC_Grenadier_Pain`, `game/AI_Grenadier.cpp:NPC_Grenadier_PlayConfusionSound`
- **JK3MP** · applies · to NPC_Grenadier_Pain source review only. No live caller confirmed in jk3mp game dispatch. `game/NPC_AI_Grenadier.c:NPC_Grenadier_Pain`, `game/NPC_AI_Grenadier.c:NPC_Grenadier_PlayConfusionSound`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-group-contact

**Refresh squad contact timestamps** · `npc.group-contact`

CombatSquad resolves members apart from recording sight and clear-shot times.

- **JK2SP** · applies · AI_Utils.cpp AI_GroupUpdateClearShotTime. Record squad clear-shot and last-seen timestamps independently of membership refresh. `game/AI_Utils.cpp:AI_GroupUpdateClearShotTime`, `game/AI_Utils.cpp:AI_GroupUpdateEnemyLastSeen`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Utils.cpp AI_GroupUpdateClearShotTime. Record squad clear-shot and last-seen timestamps independently of membership refresh. `game/AI_Utils.cpp:AI_GroupUpdateClearShotTime`, `game/AI_Utils.cpp:AI_GroupUpdateEnemyLastSeen`
- **JK3MP** · applies · NPC_AI_Utils.c AI_GroupUpdateClearShotTime. Record squad clear-shot and last-seen timestamps independently of membership refresh. `game/NPC_AI_Utils.c:AI_GroupUpdateClearShotTime`, `game/NPC_AI_Utils.c:AI_GroupUpdateEnemyLastSeen`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-howler-patrol

**Check for enemies during Howler patrol** · `npc.howler-patrol`

State_Howler chase speed is independent of precombat patrol.

- **JK2SP** · applies · AI_Howler.cpp Howler_Patrol. Run precombat goal movement and check for enemy acquisition outside pursuit. `game/AI_Howler.cpp:Howler_Patrol`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Howler.cpp Howler_Patrol. Run precombat goal movement and check for enemy acquisition outside pursuit. `game/AI_Howler.cpp:Howler_Patrol`
- **JK3MP** · applies · NPC_AI_Howler.c Howler_Patrol. Run precombat goal movement and check for enemy acquisition outside pursuit. `game/NPC_AI_Howler.c:Howler_Patrol`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-hunt-and-kill

**Continue a hunt after target loss** · `npc.hunt-and-kill`

StartLostEnemySearch and EndSearch separate pursuit from waypoint search.

- **JK2SP** · applies · AI_Default.cpp NPC_BSHuntAndKill. Manage pursuit and the transition to waypoint search on losing an enemy. `game/AI_Default.cpp:NPC_BSHuntAndKill`, `game/AI_Default.cpp:NPC_LostEnemyDecideChase`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Default.cpp NPC_BSHuntAndKill. Manage pursuit and the transition to waypoint search on losing an enemy. `game/AI_Default.cpp:NPC_BSHuntAndKill`, `game/AI_Default.cpp:NPC_LostEnemyDecideChase`
- **JK3MP** · applies · NPC_AI_Default.c NPC_BSHuntAndKill. Manage pursuit and the transition to waypoint search on losing an enemy. `game/NPC_AI_Default.c:NPC_BSHuntAndKill`, `game/NPC_AI_Default.c:NPC_LostEnemyDecideChase`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-investigation-scan

**Scan around the investigation point** · `npc.investigation-scan`

Investigate selects a response before the timed sequence of gaze offsets.

- **JK2SP** · applies · AI_Stormtrooper.cpp ST_LookAround. Sweep facing relative to the investigation goal as the pause interval elapses after accepting a suspicious alert. `game/AI_Stormtrooper.cpp:ST_LookAround`, `game/AI_Stormtrooper.cpp:ST_OffsetLook`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Stormtrooper.cpp ST_LookAround. Sweep facing relative to the investigation goal as the pause interval elapses after accepting a suspicious alert. `game/AI_Stormtrooper.cpp:ST_LookAround`, `game/AI_Stormtrooper.cpp:ST_OffsetLook`
- **JK3MP** · applies · NPC_AI_Stormtrooper.c ST_LookAround. Sweep facing relative to the investigation goal as the pause interval elapses after accepting a suspicious alert. `game/NPC_AI_Stormtrooper.c:ST_LookAround`, `game/NPC_AI_Stormtrooper.c:ST_OffsetLook`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-ladder

**Traverse ladders under AI commands** · `npc.ladder`

StartFallbackMove is independent of ladder-specific command changes.

- **JK2SP** · applies · NPC_move.cpp NPC_LadderMove. Select vertical commands while traversing ladders. `game/NPC_move.cpp:NPC_LadderMove`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_move.cpp NPC_LadderMove. Select vertical commands while traversing ladders. `game/NPC_move.cpp:NPC_LadderMove`
- **JK3MP** · applies · NPC_move.c NPC_LadderMove. Select vertical commands while traversing ladders. `game/NPC_move.c:NPC_LadderMove`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-loadout-precache

**Prepare NPC weapon dependencies** · `npc.loadout-precache`

EnsureWeaponAttachment occurs after loadout precaching.

- **JK2SP** · applies · NPC_stats.cpp NPC_PrecacheWeapons. Register class-specific Jawa and weapon dependencies for spawned NPCs. `game/NPC_stats.cpp:NPC_PrecacheWeapons`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_stats.cpp NPC_Jawa_Precache. Register class-specific Jawa and weapon dependencies for spawned NPCs. `game/NPC_stats.cpp:NPC_Jawa_Precache`, `game/NPC_stats.cpp:NPC_PrecacheWeapons`
- **JK3MP** · applies · NPC_stats.c NPC_PrecacheWeapons. Register class-specific Jawa and weapon dependencies for spawned NPCs. `game/NPC_stats.c:NPC_PrecacheWeapons`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-mark1-components

**Resolve Mark I weapon component loss** · `npc.mark1-components` → `npc.specialist-mark1`

The component loss belongs to specialist-mark1 rather than generic NPC pain.

- **JK2SP** · applies · AI_Mark1.cpp NPC_Mark1_Pain. Destroy Mark I parts from location-specific damage before subsequent weapon selection. `game/AI_Mark1.cpp:NPC_Mark1_Pain`, `game/AI_Mark1.cpp:NPC_Mark1_Part_Explode`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Mark1.cpp NPC_Mark1_Pain. Destroy Mark I parts from location-specific damage before subsequent weapon selection. `game/AI_Mark1.cpp:NPC_Mark1_Pain`, `game/AI_Mark1.cpp:NPC_Mark1_Part_Explode`
- **JK3MP** · applies · NPC_AI_Mark1.c NPC_Mark1_Pain. Destroy Mark I parts from location-specific damage before subsequent weapon selection. `game/NPC_AI_Mark1.c:NPC_Mark1_Pain`, `game/NPC_AI_Mark1.c:NPC_Mark1_Part_Explode`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-mark1-corpse-fire

**Fire Mark I weapons during death** · `npc.mark1-corpse-fire`

Terminal animation and sound do not establish dying weapon shots.

- **JK2SP** · applies · AI_Mark1.cpp Mark1_dying. Drive post-lethal firing during the dying sequence before the terminal destruction event. `game/AI_Mark1.cpp:Mark1Dead_FireBlaster`, `game/AI_Mark1.cpp:Mark1Dead_FireRocket`, `game/AI_Mark1.cpp:Mark1_dying`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Mark1.cpp Mark1_dying. Drive post-lethal firing during the dying sequence before the terminal destruction event. `game/AI_Mark1.cpp:Mark1Dead_FireBlaster`, `game/AI_Mark1.cpp:Mark1Dead_FireRocket`, `game/AI_Mark1.cpp:Mark1_dying`
- **JK3MP** · applies · NPC_AI_Mark1.c Mark1_dying. CorpsePhysics invokes Mark1_dying with remaining torso time. `game/NPC_AI_Mark1.c:Mark1Dead_FireBlaster`, `game/NPC_AI_Mark1.c:Mark1Dead_FireRocket`, `game/NPC_AI_Mark1.c:Mark1_dying`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-mark1-fire

**Execute Mark I blaster or rocket fire** · `npc.mark1-fire`

NPC::Attack is a separate boundary from weapon component loss.

- **JK2SP** · applies · AI_Mark1.cpp Mark1_BlasterAttack. Execute selected blaster or rocket attacks independently of disabling weapon components. `game/AI_Mark1.cpp:Mark1_BlasterAttack`, `game/AI_Mark1.cpp:Mark1_FireBlaster`, `game/AI_Mark1.cpp:Mark1_FireRocket`, `game/AI_Mark1.cpp:Mark1_RocketAttack`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Mark1.cpp Mark1_BlasterAttack. Execute selected blaster or rocket attacks independently of disabling weapon components. `game/AI_Mark1.cpp:Mark1_BlasterAttack`, `game/AI_Mark1.cpp:Mark1_FireBlaster`, `game/AI_Mark1.cpp:Mark1_FireRocket`, `game/AI_Mark1.cpp:Mark1_RocketAttack`
- **JK3MP** · applies · NPC_AI_Mark1.c Mark1_BlasterAttack. Execute selected blaster or rocket attacks independently of disabling weapon components. `game/NPC_AI_Mark1.c:Mark1_BlasterAttack`, `game/NPC_AI_Mark1.c:Mark1_FireBlaster`, `game/NPC_AI_Mark1.c:Mark1_FireRocket`, `game/NPC_AI_Mark1.c:Mark1_RocketAttack`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-mark1-patrol

**Move or patrol as Mark I** · `npc.mark1-patrol`

NPC::ThinkNPC dispatch does not establish Mark I pursuit policy.

- **JK2SP** · applies · AI_Mark1.cpp Mark1_Hunt. Run Mark I idle or patrol movement and hunt when an enemy is acquired. `game/AI_Mark1.cpp:Mark1_Hunt`, `game/AI_Mark1.cpp:Mark1_Idle`, `game/AI_Mark1.cpp:Mark1_Patrol`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Mark1.cpp Mark1_Hunt. Run Mark I idle or patrol movement and hunt when an enemy is acquired. `game/AI_Mark1.cpp:Mark1_Hunt`, `game/AI_Mark1.cpp:Mark1_Idle`, `game/AI_Mark1.cpp:Mark1_Patrol`
- **JK3MP** · applies · NPC_AI_Mark1.c Mark1_Hunt. Run Mark I idle or patrol movement and hunt when an enemy is acquired. `game/NPC_AI_Mark1.c:Mark1_Hunt`, `game/NPC_AI_Mark1.c:Mark1_Idle`, `game/NPC_AI_Mark1.c:Mark1_Patrol`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-mark2-components

**Destroy Mark II components** · `npc.mark2-components`

Protected versus exposed attacks differ from local component destruction.

- **JK2SP** · applies · AI_Mark2.cpp NPC_Mark2_Pain. Evaluate Mark II hit response and detached component effects. `game/AI_Mark2.cpp:NPC_Mark2_Pain`, `game/AI_Mark2.cpp:NPC_Mark2_Part_Explode`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Mark2.cpp NPC_Mark2_Pain. Evaluate Mark II hit response and detached component effects. `game/AI_Mark2.cpp:NPC_Mark2_Pain`, `game/AI_Mark2.cpp:NPC_Mark2_Part_Explode`
- **JK3MP** · applies · NPC_AI_Mark2.c NPC_Mark2_Pain. Evaluate Mark II hit response and detached component effects. `game/NPC_AI_Mark2.c:NPC_Mark2_Pain`, `game/NPC_AI_Mark2.c:NPC_Mark2_Part_Explode`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-mark2-fire

**Execute Mark II blaster bursts** · `npc.mark2-fire`

Attack timing is separate from shield exposure in specialist-mark2.

- **JK2SP** · applies · AI_Mark2.cpp Mark2_BlasterAttack. Fire the blaster after selecting a Mark II attack. `game/AI_Mark2.cpp:Mark2_BlasterAttack`, `game/AI_Mark2.cpp:Mark2_FireBlaster`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Mark2.cpp Mark2_BlasterAttack. Fire the blaster after selecting a Mark II attack. `game/AI_Mark2.cpp:Mark2_BlasterAttack`, `game/AI_Mark2.cpp:Mark2_FireBlaster`
- **JK3MP** · applies · NPC_AI_Mark2.c Mark2_BlasterAttack. Fire the blaster after selecting a Mark II attack. `game/NPC_AI_Mark2.c:Mark2_BlasterAttack`, `game/NPC_AI_Mark2.c:Mark2_FireBlaster`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-mark2-patrol

**Move or patrol as Mark II** · `npc.mark2-patrol`

NPC::ThinkNPC dispatch is distinct from Mark II pursuit.

- **JK2SP** · applies · AI_Mark2.cpp Mark2_Hunt. Select movement during Mark II patrol, idle or pursuit before deciding whether to expose the weapon. `game/AI_Mark2.cpp:Mark2_Hunt`, `game/AI_Mark2.cpp:Mark2_Idle`, `game/AI_Mark2.cpp:Mark2_Patrol`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Mark2.cpp Mark2_Hunt. Select movement during Mark II patrol, idle or pursuit before deciding whether to expose the weapon. `game/AI_Mark2.cpp:Mark2_Hunt`, `game/AI_Mark2.cpp:Mark2_Idle`, `game/AI_Mark2.cpp:Mark2_Patrol`
- **JK3MP** · applies · NPC_AI_Mark2.c Mark2_Hunt. Select movement during Mark II patrol, idle or pursuit before deciding whether to expose the weapon. `game/NPC_AI_Mark2.c:Mark2_Hunt`, `game/NPC_AI_Mark2.c:Mark2_Idle`, `game/NPC_AI_Mark2.c:Mark2_Patrol`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-mine-monster-contact

**Apply Mine Monster strike damage** · `npc.mine-monster-contact`

NPC::Attack and ambush recovery are separate from animation-window contact.

- **JK2SP** · applies · AI_MineMonster.cpp MineMonster_TryDamage. Resolve eligible victims in the strike window. `game/AI_MineMonster.cpp:MineMonster_TryDamage`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_MineMonster.cpp MineMonster_TryDamage. Resolve eligible victims in the strike window. `game/AI_MineMonster.cpp:MineMonster_TryDamage`
- **JK3MP** · applies · NPC_AI_MineMonster.c MineMonster_TryDamage. Resolve eligible victims in the strike window. `game/NPC_AI_MineMonster.c:MineMonster_TryDamage`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-mine-monster-pain

**React to Mine Monster damage** · `npc.mine-monster-pain`

ActivatePainBehavior alone does not establish ambush interruption.

- **JK2SP** · applies · AI_MineMonster.cpp NPC_MineMonster_Pain. Interrupt the mine monster's current activity on qualifying damage. `game/AI_MineMonster.cpp:NPC_MineMonster_Pain`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_MineMonster.cpp NPC_MineMonster_Pain. Interrupt the mine monster's current activity on qualifying damage. `game/AI_MineMonster.cpp:NPC_MineMonster_Pain`
- **JK3MP** · applies · NPC_AI_MineMonster.c NPC_MineMonster_Pain. Interrupt the mine monster's current activity on qualifying damage. `game/NPC_AI_MineMonster.c:NPC_MineMonster_Pain`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-mine-monster-patrol

**Patrol before a Mine Monster ambush** · `npc.mine-monster-patrol`

ThinkNPC movement precedes attack and recovery.

- **JK2SP** · applies · AI_MineMonster.cpp MineMonster_Idle. Idle, patrol or follow the movement goal before striking. `game/AI_MineMonster.cpp:MineMonster_Idle`, `game/AI_MineMonster.cpp:MineMonster_Move`, `game/AI_MineMonster.cpp:MineMonster_Patrol`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_MineMonster.cpp MineMonster_Idle. Idle, patrol or follow the movement goal before striking. `game/AI_MineMonster.cpp:MineMonster_Idle`, `game/AI_MineMonster.cpp:MineMonster_Move`, `game/AI_MineMonster.cpp:MineMonster_Patrol`
- **JK3MP** · applies · NPC_AI_MineMonster.c MineMonster_Idle. Idle, patrol or follow the movement goal before striking. `game/NPC_AI_MineMonster.c:MineMonster_Idle`, `game/NPC_AI_MineMonster.c:MineMonster_Move`, `game/NPC_AI_MineMonster.c:MineMonster_Patrol`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-model-overrides

**Change NPC bone angles or model surfaces** · `npc.model-overrides`

UpdateWeaponPresentation is independent of arbitrary server skeletal overrides.

- **JK2SP** · applies · R2D2_PartsMove writes skeletal angles through Ghoul2. NPC_Droid_Pain changes individual surfaces directly, without the MP snapshot override helpers. `game/AI_Droid.cpp:NPC_Droid_Pain`
- **JK2MP** · excluded · G_G2PlayerAngles controls player and bot skeletal poses. No server NPC surface and joint override state is assigned to those clients.
- **JK3SP** · applies · R2D2_PartsMove writes skeletal angles through Ghoul2. NPC_Droid_Pain changes individual surfaces directly, without the MP snapshot override helpers. `game/AI_Droid.cpp:NPC_Droid_Pain`
- **JK3MP** · applies · NPC_utils.c NPC_SetBoneAngles. Set skeletal angles or switch individual model surfaces on the NPC. `game/NPC_utils.c:NPC_SetBoneAngles`, `game/NPC_utils.c:NPC_SetSurfaceOnOff`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-move-intent

**Convert goal steering to movement intent** · `npc.move-intent`

DirectionalTurnToward and Q4 movement execution follow direction selection.

- **JK2SP** · applies · NPC_move.cpp NPC_GetMoveDirection. Derive command direction and facing from route choices including sliding toward a goal. `game/NPC_move.cpp:G_UcmdMoveForDir`, `game/NPC_move.cpp:NAV_GetLastMove`, `game/NPC_move.cpp:NPC_CheckCombatMove`, `game/NPC_move.cpp:NPC_GetMoveDirection`, `game/NPC_move.cpp:NPC_GetMoveDirectionAltRoute`, `game/NPC_move.cpp:NPC_GetMoveInformation`, `game/NPC_move.cpp:NPC_SlideMoveToGoal`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_move.cpp G_UcmdMoveForDir. Derive command direction and facing from route choices including sliding toward a goal. `game/NPC_move.cpp:G_UcmdMoveForDir`, `game/NPC_move.cpp:NAV_GetLastMove`, `game/NPC_move.cpp:NPC_CheckCombatMove`, `game/NPC_move.cpp:NPC_GetMoveInformation`, `game/NPC_move.cpp:NPC_SlideMoveToGoal`
- **JK3MP** · applies · NPC_move.c NPC_GetMoveDirection. Derive command direction and facing from route choices including sliding toward a goal. `game/NPC_move.c:G_UcmdMoveForDir`, `game/NPC_move.c:NAV_GetLastMove`, `game/NPC_move.c:NPC_CheckCombatMove`, `game/NPC_move.c:NPC_GetMoveDirection`, `game/NPC_move.c:NPC_GetMoveDirectionAltRoute`, `game/NPC_move.c:NPC_GetMoveInformation`, `game/NPC_move.c:NPC_SlideMoveToGoal`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-nav-graph

**Build waypoint connectivity** · `npc.nav-graph`

ReadGraph supplies graph data separately from destination and route-cost choices.

- **JK2SP** · applies · g_nav.cpp NAV_CalculatePaths. Manage stored waypoint data and calculate graph connectivity. `game/g_nav.cpp:NAV_CalculatePaths`, `game/g_nav.cpp:NAV_GetStoredWaypoint`, `game/g_nav.cpp:NAV_Shutdown`, `game/g_nav.cpp:NAV_StoreWaypoint`, `game/g_navigator.cpp:CEdge::CEdge@1`, `game/g_navigator.cpp:CEdge::CEdge@2`, `game/g_navigator.cpp:CEdge::~CEdge`, `game/g_navigator.cpp:CNavigator::AddNodeEdges`, `game/g_navigator.cpp:CNavigator::AddRawPoint`, `game/g_navigator.cpp:CNavigator::CNavigator`, `game/g_navigator.cpp:CNavigator::Connected`, `game/g_navigator.cpp:CNavigator::FlagAllNodes`, `game/g_navigator.cpp:CNavigator::Free`, `game/g_navigator.cpp:CNavigator::GetNodeEdge`, `game/g_navigator.cpp:CNavigator::GetNodeNumEdges`, `game/g_navigator.cpp:CNavigator::GetNodePosition`, `game/g_navigator.cpp:CNavigator::GetNodeRadius`, `game/g_navigator.cpp:CNavigator::HardConnect`, `game/g_navigator.cpp:CNavigator::Init`, `game/g_navigator.cpp:CNavigator::NodesAreNeighbors`, `game/g_navigator.cpp:CNavigator::SetEdgeCost`, `game/g_navigator.cpp:CNavigator::~CNavigator`, `game/g_navigator.cpp:CNode::AddEdge`, `game/g_navigator.cpp:CNode::CNode`, `game/g_navigator.cpp:CNode::Create@1`, `game/g_navigator.cpp:CNode::Create@2`, `game/g_navigator.cpp:CNode::GetEdge`, `game/g_navigator.cpp:CNode::GetEdgeCost`, `game/g_navigator.cpp:CNode::GetEdgeFlags`, `game/g_navigator.cpp:CNode::GetEdgeNumToNode`, `game/g_navigator.cpp:CNode::SetEdgeFlags`, `game/g_navigator.cpp:CNode::~CNode`, `game/g_navigator.h:GetID`, `game/g_navigator.h:GetNumNodes`, `game/g_navigator.h:GetPosition`, `game/g_navigator.h:GetRadius`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · g_navigator.cpp ClearAllNavStructures. Construct graph connectivity and expose waypoint and edge metadata to route selection. `game/g_navigator.cpp:ClearAllNavStructures`, `game/g_navigator.cpp:GetGraph`, `game/g_navigator.cpp:GetNode`, `game/g_navigator.cpp:NAV::LoadFromEntitiesAndSaveToFile`, `game/g_navigator.cpp:NAV::SpawnedPoint`, `game/g_navigator.cpp:Point`, `game/g_navigator.cpp:PointA`, `game/g_navigator.cpp:PointB`, `game/g_navigator.cpp:operator[]@1`, `game/g_navigator.cpp:operator[]@2`, `game/g_navigator.cpp:setup_edge`
- **JK3MP** · applies · g_nav.c NAV_CalculatePaths. Manage stored waypoint data and calculate graph connectivity. `game/g_nav.c:NAV_CalculatePaths`, `game/g_nav.c:NAV_ClearStoredWaypoints`, `game/g_nav.c:NAV_GetStoredWaypoint`, `game/g_nav.c:NAV_Shutdown`, `game/g_nav.c:NAV_StoreWaypoint`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-nav-regions

**Resolve air and island regions** · `npc.nav-regions`

ReadGraph adjacency does not establish Academy region classification.

- **JK2SP** · excluded · CNavigator represents connections with node ranks and edges rather than distinct air and island region identifiers.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · g_navigator.cpp GetAirRegion. Resolve flight and ground island regions for navigation. `game/g_navigator.cpp:GetAirRegion`, `game/g_navigator.cpp:GetIslandRegion`
- **JK3MP** · excluded · The server queries Nav_Connected and failed edges through navigation traps. That API supplies no Academy SP air or island region classification.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-nav-storage

**Read and persist navigation data** · `npc.nav-storage`

ReadGraph and native AAS replace storage independently of graph construction.

- **JK2SP** · applies · g_navigator.cpp Load. Read and persist graph topology and computed path data. `game/g_navigator.cpp:CNavigator::GetChar`, `game/g_navigator.cpp:CNavigator::GetFloat`, `game/g_navigator.cpp:CNavigator::GetInt`, `game/g_navigator.cpp:CNavigator::GetLong`, `game/g_navigator.cpp:CNavigator::Load`, `game/g_navigator.cpp:CNavigator::Save`, `game/g_navigator.cpp:CNode::Load`, `game/g_navigator.cpp:CNode::Save`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · g_navigator.cpp HFILEopen_read. Read and persist graph topology and computed path data. `game/g_navigator.cpp:HFILEclose`, `game/g_navigator.cpp:HFILEopen_read`, `game/g_navigator.cpp:HFILEopen_write`, `game/g_navigator.cpp:HFILEread`, `game/g_navigator.cpp:HFILEwrite`, `game/g_navigator.cpp:NAV::LoadFromFile`
- **JK3MP** · applies · G_InitGame asks the server navigator to load by map and checksum. NAV_CheckCalcPaths saves newly computed routes through the trap interface. `game/g_main.c:G_InitGame`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-nav-teleport

**Teleport to an authored navigation point** · `npc.nav-teleport`

Event_SetScriptOrigin sets a transform rather than resolving a named navigation node.

- **JK2SP** · excluded · Svcmd_Nav_f changes route debugging and the current navigation goal. It does not teleport an actor by node name or number as Academy SP does.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · g_navigator.cpp TeleportTo. Move the actor by a navigation teleport request. `game/g_navigator.cpp:NAV::TeleportTo@1`, `game/g_navigator.cpp:NAV::TeleportTo@2`
- **JK3MP** · excluded · Svcmd_Nav_f changes route debugging and the current navigation goal. It does not teleport an actor by node name or number as Academy SP does.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-navigation-bootstrap

**Link combat points during graph initialization** · `npc.navigation-bootstrap`

ReadGraph feeds graph connectivity while combat point association has a distinct consumer.

- **JK2SP** · applies · InitGame links combat points after loading the graph. CNavigator::CalculatePaths invokes CP_FindCombatPointWaypoints again for a rebuilt graph. `game/g_main.cpp:InitGame`, `game/g_navigator.cpp:CNavigator::CalculatePaths`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · g_main.cpp G_ConnectNavs. Map navigation setup binds authored combat points and paths before NPC route selection. `game/g_main.cpp:G_ConnectNavs`
- **JK3MP** · applies · G_InitGame links combat points to a loaded graph. The exported callback invokes CP_FindCombatPointWaypoints on recalculation. `game/g_main.c:G_InitGame`

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope npc-navigation-jump

**Choose and recover a navigation jump** · `npc.navigation-jump`

ScriptJumpVelocity for an authored jump differs from autonomous obstacle traversal.

- **JK2SP** · applies · Jedi_Combat and leader pursuit request an autonomous jump through Jedi_TryJump. Jedi_Jumping maintains the chase timer and detects landing. This is narrower than the general Academy SP navigation helper. `game/AI_Jedi.cpp:Jedi_TryJump`, `game/AI_Jedi.cpp:Jedi_Jumping`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_move.cpp NPC_CanTryJump. Test autonomous jump readiness, back up as needed and manage airborne pose and audio. `game/NPC_move.cpp:NPC_CanTryJump`, `game/NPC_move.cpp:NPC_JumpAnimation`, `game/NPC_move.cpp:NPC_JumpBackingUp`, `game/NPC_move.cpp:NPC_JumpSound`, `game/NPC_move.cpp:NPC_Jumping`
- **JK3MP** · applies · Jedi_Combat and leader pursuit request an autonomous jump through Jedi_TryJump. Jedi_Jumping maintains the chase timer and detects landing. This is narrower than the general Academy SP navigation helper. `game/NPC_AI_Jedi.c:Jedi_TryJump`, `game/NPC_AI_Jedi.c:Jedi_Jumping`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-nearest-node

**Choose a nearby reachable waypoint** · `npc.nearest-node`

NearestWaypoint precedes choosing an edge or computing an entire route.

- **JK2SP** · applies · g_nav.cpp NAV_GetNearestNode. Select accessible waypoint candidates from an actor or a point. `game/g_nav.cpp:NAV_FindClosestWaypointForEnt`, `game/g_nav.cpp:NAV_FindClosestWaypointForPoint@1`, `game/g_nav.cpp:NAV_FindClosestWaypointForPoint@2`, `game/g_nav.cpp:NAV_GetNearestNode`, `game/g_nav.cpp:NAV_TestBestNode`, `game/g_navigator.cpp:CNavigator::CollectNearestNodes`, `game/g_navigator.cpp:CNavigator::GetNearestNode`, `game/g_navigator.cpp:CNavigator::GetProjectedNode`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · g_navigator.cpp GetNearestNode. Resolve nearby reachable waypoints and projected positions. `game/g_navigator.cpp:NAV::GetNearestNode@1`, `game/g_navigator.cpp:NAV::GetNearestNode@2`, `game/g_navigator.cpp:NAV::GetNodePosition@1`, `game/g_navigator.cpp:NAV::GetNodePosition@2`
- **JK3MP** · applies · g_nav.c NAV_GetNearestNode. Select accessible waypoint candidates from an actor or a point. `game/g_nav.c:NAV_FindClosestWaypointForEnt`, `game/g_nav.c:NAV_FindClosestWaypointForPoint`, `game/g_nav.c:NAV_FindClosestWaypointForPoint2`, `game/g_nav.c:NAV_GetNearestNode`, `game/g_nav.c:NAV_TestBestNode`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-node-proximity

**Check whether navigation nodes are adjacent or reached** · `npc.node-proximity`

NavGoalOverlapsAt concerns a goal hull rather than region relationships.

- **JK2SP** · applies · NAVNEW_MoveToGoal checks adjacent nodes and compares the actor hull with the next node radius through NAV_HitNavGoal. No Academy SP island metadata is required. `game/g_navnew.cpp:NAVNEW_MoveToGoal`, `game/g_nav.cpp:NAV_HitNavGoal`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · g_navigator.cpp InCircle. Evaluate region, neighboring points and arrival radii around navigation nodes. `game/g_navigator.cpp:InCircle`, `game/g_navigator.cpp:LRTest`, `game/g_navigator.cpp:NAV::InSafeRadius`, `game/g_navigator.cpp:NAV::InSameRegion@1`, `game/g_navigator.cpp:NAV::InSameRegion@2`, `game/g_navigator.cpp:NAV::InSameRegion@3`, `game/g_navigator.cpp:NAV::OnNeighboringPoints@1`, `game/g_navigator.cpp:NAV::OnNeighboringPoints@2`, `game/g_navigator.cpp:NAV::OnNeighboringPoints@3`, `game/g_navigator.cpp:NAV::OnSamePoint`
- **JK3MP** · applies · NAVNEW_MoveToGoal checks adjacent nodes and compares the actor hull with the next node radius through NAV_HitNavGoal. No Academy SP island metadata is required. `game/g_navnew.c:NAVNEW_MoveToGoal`, `game/g_nav.c:NAV_HitNavGoal`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-pain-voice

**Suppress pain audio while another voice owns the actor** · `npc.pain-voice`

ActivatePainBehavior is independent of emitting a pain event.

- **JK2SP** · applies · NPC_reactions.cpp NPC_SetPainEvent. Suppress the pain event under voice task or impact-death conditions and otherwise report relative health. `game/NPC_reactions.cpp:NPC_SetPainEvent`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_reactions.cpp NPC_SetPainEvent. Suppress the pain event under voice task or impact-death conditions and otherwise report relative health. `game/NPC_reactions.cpp:NPC_SetPainEvent`
- **JK3MP** · applies · NPC_reactions.c NPC_SetPainEvent. Suppress the pain event under voice task or impact-death conditions and otherwise report relative health. `game/NPC_reactions.c:NPC_SetPainEvent`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-patrol-order

**Follow explicit patrol and run orders** · `npc.patrol-order`

SetBehaviorOrder dispatches patrol before any class-specific alert scan.

- **JK2SP** · applies · AI_Default.cpp NPC_BSMove. Select movement for move, patrol and run behavior states. `game/AI_Default.cpp:NPC_BSMove`, `game/AI_Default.cpp:NPC_BSPatrol`, `game/AI_Default.cpp:NPC_BSRun`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Default.cpp NPC_BSMove. Select movement for move, patrol and run behavior states. `game/AI_Default.cpp:NPC_BSMove`, `game/AI_Default.cpp:NPC_BSPatrol`, `game/AI_Default.cpp:NPC_BSRun`
- **JK3MP** · applies · NPC_AI_Default.c NPC_BSMove. Select movement for move, patrol and run behavior states. `game/NPC_AI_Default.c:NPC_BSMove`, `game/NPC_AI_Default.c:NPC_BSPatrol`, `game/NPC_AI_Default.c:NPC_BSRun`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-point-shoot

**Execute a point-and-shoot order** · `npc.point-shoot`

Event_Attack submits weapon intent independently of scripted aiming completion.

- **JK2SP** · applies · to NPC_BSPointShoot source review only. No live caller confirmed in jk2sp game dispatch. `game/AI_Default.cpp:NPC_BSPointShoot`, `game/AI_Default.cpp:NPC_BSShoot`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · to NPC_BSPointShoot source review only. No live caller confirmed in jk3sp game dispatch. `game/AI_Default.cpp:NPC_BSPointShoot`, `game/AI_Default.cpp:NPC_BSShoot`
- **JK3MP** · applies · to NPC_BSPointShoot source review only. No live caller confirmed in jk3mp game dispatch. `game/NPC_AI_Default.c:NPC_BSPointShoot`, `game/NPC_AI_Default.c:NPC_BSShoot`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-probe-idle

**Idle the Imperial Probe** · `npc.probe-idle`

ImperialProbe::ThinkNPC outside combat is separate from Hunt and chatter timing.

- **JK2SP** · applies · AI_ImperialProbe.cpp ImperialProbe_Idle. Run probe idle behavior with no active pursuit. `game/AI_ImperialProbe.cpp:ImperialProbe_Idle`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_ImperialProbe.cpp ImperialProbe_Idle. Run probe idle behavior with no active pursuit. `game/AI_ImperialProbe.cpp:ImperialProbe_Idle`
- **JK3MP** · applies · NPC_AI_ImperialProbe.c ImperialProbe_Idle. Run probe idle behavior with no active pursuit. `game/NPC_AI_ImperialProbe.c:ImperialProbe_Idle`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-probe-ranged

**Choose between Probe fire and pursuit** · `npc.probe-ranged`

Hunt and FireBlaster consume separate decisions about when to attack.

- **JK2SP** · applies · AI_ImperialProbe.cpp ImperialProbe_Ranged. Decide when to fire or pursue under the ranged delay and chase flag. `game/AI_ImperialProbe.cpp:ImperialProbe_Ranged`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_ImperialProbe.cpp ImperialProbe_Ranged. Decide when to fire or pursue under the ranged delay and chase flag. `game/AI_ImperialProbe.cpp:ImperialProbe_Ranged`
- **JK3MP** · applies · NPC_AI_ImperialProbe.c ImperialProbe_Ranged. Decide when to fire or pursue under the ranged delay and chase flag. `game/NPC_AI_ImperialProbe.c:ImperialProbe_Ranged`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-profile-parse

**Parse NPC class, movement and rank defaults** · `npc.profile-parse`

Spawn consumes resolved profile data, independent of runtime variant dispatch.

- **JK2SP** · applies · NPC_stats.cpp NPC_ParseParms. Translate NPC data tokens to class, rank, team, saber color and movement parameters. `game/NPC.cpp:NPC_InitGame`, `game/NPC_stats.cpp:G_ParseLiteral`, `game/NPC_stats.cpp:MoveTypeNameToEnum`, `game/NPC_stats.cpp:NPC_LoadParms`, `game/NPC_stats.cpp:NPC_ParseParms`, `game/NPC_stats.cpp:TranslateClassName`, `game/NPC_stats.cpp:TranslateRankName`, `game/NPC_stats.cpp:TranslateSaberColor`, `game/NPC_stats.cpp:TranslateTeamName`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_stats.cpp NPC_ParseParms. Translate NPC data tokens to class, rank, team, saber color and movement parameters. `game/NPC.cpp:NPC_InitGame`, `game/NPC_stats.cpp:G_ParseLiteral`, `game/NPC_stats.cpp:MoveTypeNameToEnum`, `game/NPC_stats.cpp:NPC_LoadParms`, `game/NPC_stats.cpp:NPC_ParseParms`, `game/NPC_stats.cpp:TranslateRankName`, `game/NPC_stats.cpp:TranslateSaberColor`
- **JK3MP** · applies · NPC_stats.c NPC_ParseParms. Translate NPC data tokens to class, rank, team, saber color and movement parameters. `game/NPC.c:NPC_InitGame`, `game/NPC_stats.c:NPC_LoadParms`, `game/NPC_stats.c:NPC_ParseParms`, `game/NPC_stats.c:TranslateRankName`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-rancor-attack

**Choose a Rancor combat action** · `npc.rancor-attack`

ThinkNPC dispatch does not establish the choice between ordinary attacks and grabs.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Rancor route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Rancor.cpp Rancor_Attack. Select a combat action and decide whether to approach or strike before the grab and release path. `game/AI_Rancor.cpp:Rancor_Attack`, `game/AI_Rancor.cpp:Rancor_Combat`
- **JK3MP** · applies · NPC_AI_Rancor.c Rancor_Attack. Select a combat action and decide whether to approach or strike before the grab and release path. `game/NPC_AI_Rancor.c:Rancor_Attack`, `game/NPC_AI_Rancor.c:Rancor_Combat`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-rancor-breakable

**Select a breakable as a Rancor target** · `npc.rancor-breakable`

HasRifleShot obstruction checks differ from deliberate obstacle destruction.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Rancor route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Rancor.cpp Rancor_AttackBBrush. Select an obstructing breakable brush for a Rancor strike. `game/AI_Rancor.cpp:Rancor_AttackBBrush`
- **JK3MP** · excluded · NPC_BSRancor_Default and Rancor_Attack select a living opponent or held victim. Attack traces do not designate breakable brushes as replacement enemies.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-rancor-contact

**Apply Rancor contact during attack animations** · `npc.rancor-contact`

NPC::Attack is independent of bite, crush, smash and swing windows.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Rancor route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Rancor.cpp Rancor_Bite. Dispatch bite, crush, smash or swing damage during the corresponding animation window. `game/AI_Rancor.cpp:Rancor_Bite`, `game/AI_Rancor.cpp:Rancor_CheckAnimDamage`, `game/AI_Rancor.cpp:Rancor_Smash`, `game/AI_Rancor.cpp:Rancor_Swing`
- **JK3MP** · applies · NPC_AI_Rancor.c Rancor_Bite. Dispatch bite, crush, smash or swing damage during the corresponding animation window. `game/NPC_AI_Rancor.c:Rancor_Bite`, `game/NPC_AI_Rancor.c:Rancor_Crush`, `game/NPC_AI_Rancor.c:Rancor_Smash`, `game/NPC_AI_Rancor.c:Rancor_Swing`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-rancor-pain

**Interrupt Rancor behavior on pain** · `npc.rancor-pain`

ActivatePainBehavior is distinct from creature-specific interruption.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Rancor route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Rancor.cpp NPC_Rancor_Pain. Evaluate damage reaction separately from a Rancor's offensive actions. `game/AI_Rancor.cpp:NPC_Rancor_Pain`
- **JK3MP** · applies · NPC_AI_Rancor.c NPC_Rancor_Pain. Evaluate damage reaction separately from a Rancor's offensive actions. `game/NPC_AI_Rancor.c:NPC_Rancor_Pain`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-rancor-pursuit

**Move and patrol as a Rancor** · `npc.rancor-pursuit`

TraceMovementHull alone does not establish creature chase selection.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Rancor route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Rancor.cpp Rancor_CheckAhead. Select idle, patrol and pursuit movement independently of held-victim handling. `game/AI_Rancor.cpp:Rancor_CheckAhead`, `game/AI_Rancor.cpp:Rancor_Idle`, `game/AI_Rancor.cpp:Rancor_Move`, `game/AI_Rancor.cpp:Rancor_Patrol`
- **JK3MP** · applies · NPC_AI_Rancor.c Rancor_Idle. Select idle, patrol and pursuit movement independently of held-victim handling. `game/NPC_AI_Rancor.c:Rancor_Idle`, `game/NPC_AI_Rancor.c:Rancor_Move`, `game/NPC_AI_Rancor.c:Rancor_Patrol`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-rancor-release

**Drop an invalid Rancor victim** · `npc.rancor-release` → `npc.specialist-rancor`

This is the release branch of specialist-rancor rather than a new attack.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Rancor route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Rancor.cpp Rancor_CheckDropVictim. Test when a held victim must be dropped, independently of acquiring it. `game/AI_Rancor.cpp:Rancor_CheckDropVictim`
- **JK3MP** · applies · NPC_AI_Rancor.c Rancor_CheckDropVictim. Test when a held victim must be dropped, independently of acquiring it. `game/NPC_AI_Rancor.c:Rancor_CheckDropVictim`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-rancor-roar

**Gate the Rancor roar** · `npc.rancor-roar`

PlayCombatVoice does not establish a full-body roar gate.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Rancor route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Rancor.cpp Rancor_CheckRoar. Gate the roar response independently of contact and capture. `game/AI_Rancor.cpp:Rancor_CheckRoar`
- **JK3MP** · applies · NPC_AI_Rancor.c Rancor_CheckRoar. Gate the roar response independently of contact and capture. `game/NPC_AI_Rancor.c:Rancor_CheckRoar`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-random-appearance

**Select randomized NPC appearance** · `npc.random-appearance`

Spawn consumes resolved models rather than choosing randomized component combinations.

- **JK2SP** · applies · NPC_stats.cpp NPC_BuildRandom. Select a randomized appearance from eligible model and color choices. `game/NPC_stats.cpp:NPC_BuildRandom`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · excluded · NPC_BuildRandom is an empty SP hook.
- **JK3MP** · applies · to NPC_BuildRandom source review only. NPC_stats.c comments out the parse-time call. `game/NPC_stats.c:NPC_BuildRandom`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-reaction-time

**Calculate an NPC reaction delay** · `npc.reaction-time`

DecisionDelay sets reaction timing independently of weapon cooldown.

- **JK2SP** · applies · to NPC_ReactionTime source review only. No live caller confirmed in jk2sp game dispatch. `game/NPC_stats.cpp:NPC_ReactionTime`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · to NPC_ReactionTime source review only. No live caller confirmed in jk3sp game dispatch. `game/NPC_stats.cpp:NPC_ReactionTime`
- **JK3MP** · applies · to NPC_ReactionTime source review only. No live caller confirmed in jk3mp game dispatch. `game/NPC_stats.c:NPC_ReactionTime`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-reactive-gaze

**Maintain a temporary look target** · `npc.reactive-gaze`

Event_LookTarget and WatchHeadPoint are distinct from scoring idle interest points.

- **JK2SP** · applies · NPC_reactions.cpp NPC_TempLookTarget. Override gaze for a limited response interval rather than choosing an idle point of interest. `game/NPC_reactions.cpp:NPC_TempLookTarget`, `game/NPC_utils.cpp:NPC_CheckLookTarget`, `game/NPC_utils.cpp:NPC_ClearLookTarget`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_reactions.cpp NPC_TempLookTarget. Override gaze for a limited response interval rather than choosing an idle point of interest. `game/NPC_reactions.cpp:NPC_TempLookTarget`, `game/NPC_utils.cpp:NPC_CheckLookTarget`, `game/NPC_utils.cpp:NPC_ClearLookTarget`
- **JK3MP** · applies · NPC_reactions.c NPC_TempLookTarget. Override gaze for a limited response interval rather than choosing an idle point of interest. `game/NPC_reactions.c:NPC_TempLookTarget`, `game/NPC_utils.c:NPC_CheckLookTarget`, `game/NPC_utils.c:NPC_ClearLookTarget`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-reconsider-player

**Reconsider a closer player** · `npc.reconsider-player`

NearestVisibleEnemy does not by itself establish replacement of an existing opponent.

- **JK2SP** · applies · NPC_utils.cpp NPC_CheckPlayerDistance. Reconsider a closer player than the current enemy. `game/NPC_utils.cpp:NPC_CheckPlayerDistance`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_utils.cpp NPC_CheckPlayerDistance. Reconsider a closer player than the current enemy. `game/NPC_utils.cpp:NPC_CheckPlayerDistance`
- **JK3MP** · excluded · NPC_CheckPlayerDistance unconditionally declines on the server.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-remote-pain

**React to Remote damage** · `npc.remote-pain`

ActivatePainBehavior does not establish an aerial pain response.

- **JK2SP** · applies · AI_Remote.cpp NPC_Remote_Pain. React to damage while flying as a remote. `game/AI_Remote.cpp:NPC_Remote_Pain`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Remote.cpp NPC_Remote_Pain. React to damage while flying as a remote. `game/AI_Remote.cpp:NPC_Remote_Pain`
- **JK3MP** · applies · NPC_AI_Remote.c NPC_Remote_Pain. React to damage while flying as a remote. `game/NPC_AI_Remote.c:NPC_Remote_Pain`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-remote-patrol

**Patrol and hunt as a Remote** · `npc.remote-patrol`

ThinkNPC patrol precedes firing and combat height control.

- **JK2SP** · applies · AI_Remote.cpp Remote_Hunt. Choose aerial patrol, idle or pursuit when not firing. `game/AI_Remote.cpp:Remote_Hunt`, `game/AI_Remote.cpp:Remote_Idle`, `game/AI_Remote.cpp:Remote_Patrol`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Remote.cpp Remote_Hunt. Choose aerial patrol, idle or pursuit when not firing. `game/AI_Remote.cpp:Remote_Hunt`, `game/AI_Remote.cpp:Remote_Idle`, `game/AI_Remote.cpp:Remote_Patrol`
- **JK3MP** · applies · NPC_AI_Remote.c Remote_Hunt. Choose aerial patrol, idle or pursuit when not firing. `game/NPC_AI_Remote.c:Remote_Hunt`, `game/NPC_AI_Remote.c:Remote_Idle`, `game/NPC_AI_Remote.c:Remote_Patrol`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-rocket-fire

**Select airborne rocket trooper fire** · `npc.rocket-fire`

RocketTrooperJK3 controls attack intent separately from entering flight.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the rocket trooper route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_RocketTrooper.cpp RT_FireDecide. Decide whether to fire during airborne rocket trooper combat. `game/AI_RocketTrooper.cpp:RT_FireDecide`, `game/AI_RocketTrooper.cpp:RT_Flying_Attack`, `game/AI_RocketTrooper.cpp:RT_Flying_Ranged`
- **JK3MP** · excluded · NPC_RunBehavior uses server class dispatch without this campaign specialist route.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-rocket-flight-control

**Steer a flying rocket trooper** · `npc.rocket-flight-control`

AdjustFlySpeed and RocketTrooperJK3 operate between takeoff and landing.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the rocket trooper route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_RocketTrooper.cpp RT_Flying_ApplyFriction. Apply airborne friction, choose combat height and strafe or hunt. `game/AI_RocketTrooper.cpp:RT_Flying_ApplyFriction`, `game/AI_RocketTrooper.cpp:RT_Flying_Hunt`, `game/AI_RocketTrooper.cpp:RT_Flying_MaintainHeight`, `game/AI_RocketTrooper.cpp:RT_Flying_Strafe`
- **JK3MP** · excluded · NPC_RunBehavior uses server class dispatch without this campaign specialist route.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-route-cost

**Compute route costs and alternate paths** · `npc.route-cost`

WaypointPathCost compares routes independently of selecting nearest nodes.

- **JK2SP** · applies · g_navigator.cpp CalculatePath. Rank route choices and update next steps through the search frontier. `game/g_navigator.cpp:CNavigator::CalculatePath`, `game/g_navigator.cpp:CNavigator::CalculatePaths`, `game/g_navigator.cpp:CNavigator::CheckedNode`, `game/g_navigator.cpp:CNavigator::ClearCheckedNodes`, `game/g_navigator.cpp:CNavigator::GetBestNode`, `game/g_navigator.cpp:CNavigator::GetBestNodeAltRoute@1`, `game/g_navigator.cpp:CNavigator::GetBestNodeAltRoute@2`, `game/g_navigator.cpp:CNavigator::GetBestPathBetweenEnts`, `game/g_navigator.cpp:CNavigator::GetEdgeCost@1`, `game/g_navigator.cpp:CNavigator::GetEdgeCost@2`, `game/g_navigator.cpp:CNavigator::GetPathCost`, `game/g_navigator.cpp:CNavigator::SetCheckedNode`, `game/g_navigator.cpp:CNavigator::TestBestFirst`, `game/g_navigator.cpp:CNode::AddRank`, `game/g_navigator.cpp:CNode::GetRank`, `game/g_navigator.cpp:CNode::InitRanks`, `game/g_navigator.cpp:CPriorityQueue::Empty`, `game/g_navigator.cpp:CPriorityQueue::Find`, `game/g_navigator.cpp:CPriorityQueue::Pop`, `game/g_navigator.cpp:CPriorityQueue::Push`, `game/g_navigator.cpp:CPriorityQueue::Update`, `game/g_navigator.cpp:CPriorityQueue::~CPriorityQueue`, `game/g_navigator.cpp:operator()`, `game/g_navigator.h:CPriorityQueue`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · g_navigator.cpp EstimateCostToGoal. Rank route choices and update next steps through the search frontier. `game/g_navigator.cpp:NAV::EstimateCostToGoal@1`, `game/g_navigator.cpp:NAV::EstimateCostToGoal@2`, `game/g_navigator.cpp:NAV::FindPath@1`, `game/g_navigator.cpp:NAV::FindPath@2`, `game/g_navigator.cpp:NAV::FindPath@3`, `game/g_navigator.cpp:NAV::GoTo@1`, `game/g_navigator.cpp:NAV::GoTo@2`, `game/g_navigator.cpp:NAV::GoTo@3`, `game/g_navigator.cpp:NAV::NextPosition@1`, `game/g_navigator.cpp:NAV::NextPosition@2`, `game/g_navigator.cpp:NAV::NextPosition@3`, `game/g_navigator.cpp:NAV::PathNodesRemaining`, `game/g_navigator.cpp:NAV::UpdatePath`, `game/g_navigator.cpp:cost@1`, `game/g_navigator.cpp:cost@2`, `game/g_navigator.cpp:operator <`
- **JK3MP** · applies · NAVNEW_MoveToGoal requests alternate next nodes through the server navigator. ST_Commander requests path cost from server navigation for pursuit. `game/NPC_AI_Stormtrooper.c:ST_Commander`, `game/g_navnew.c:NAVNEW_MoveToGoal`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-route-size

**Match navigation edge clearance to actor size** · `npc.route-size`

TraceMovementHull is an execution check distinct from graph sizing.

- **JK2SP** · excluded · NAVNEW_TestNodeConnectionBlocked traces a live hull and NAV_HitNavGoal uses a node radius. Neither assigns durable actor and edge clearance classes as NAV::ClassifyEntSize does.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · g_navigator.cpp ClassifyEntSize. Classify actor and edge size when checking graph traversal, apart from transient obstructions. `game/g_navigator.cpp:NAV::ClassifyEntSize`, `game/g_navigator.cpp:Size`
- **JK3MP** · excluded · NAVNEW_TestNodeConnectionBlocked traces a live hull and NAV_HitNavGoal uses a node radius. Neither assigns durable actor and edge clearance classes as NAV::ClassifyEntSize does.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-saber-droid-patrol

**Position a saber droid before attacking** · `npc.saber-droid-patrol`

ThinkNPC movement precedes mechanical attack selection.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the saber droid route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_SaberDroid.cpp NPC_BSSaberDroid_Patrol. Run mechanical patrol or advance on the action goal apart from swing timing. `game/AI_SaberDroid.cpp:NPC_BSSaberDroid_Patrol`, `game/AI_SaberDroid.cpp:SaberDroid_Move`
- **JK3MP** · excluded · NPC_RunBehavior uses server class dispatch without this campaign specialist route.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-saber-droid-power

**Derive saber droid blade power from animation** · `npc.saber-droid-power`

Attack playback alone does not establish per-animation damage strength.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the saber droid route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_SaberDroid.cpp SaberDroid_PowerLevelForSaberAnim. Derive blade power from the active saber droid animation. `game/AI_SaberDroid.cpp:SaberDroid_PowerLevelForSaberAnim`
- **JK3MP** · excluded · NPC_RunBehavior uses server class dispatch without this campaign specialist route.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-sand-emergence

**Displace nearby actors during emergence** · `npc.sand-emergence`

ThinkNPC dispatch does not establish the radial push around an emerging creature.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Sand Creature route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_SandCreature.cpp SandCreature_PushEnts. Push surrounding entities during emergence. `game/AI_SandCreature.cpp:SandCreature_PushEnts`
- **JK3MP** · excluded · NPC_RunBehavior uses server class dispatch without this campaign specialist route.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-sand-pain

**Apply Sand Creature pain reactions** · `npc.sand-pain`

ActivatePainBehavior is independent of underground recovery.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Sand Creature route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_SandCreature.cpp NPC_SandCreature_Pain. Respond to injury during sand creature activity. `game/AI_SandCreature.cpp:NPC_SandCreature_Pain`
- **JK3MP** · excluded · NPC_RunBehavior uses server class dispatch without this campaign specialist route.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-sand-vibration

**Score movement and alerts for underground pursuit** · `npc.sand-vibration` → `npc.specialist-sand-creature`

This supplies source selection within specialist-sand-creature before emerging.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Sand Creature route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_SandCreature.cpp SandCreature_EntScore. Select a vibration source from moving entities and alerts before pursuit. `game/AI_SandCreature.cpp:SandCreature_CheckAlerts`, `game/AI_SandCreature.cpp:SandCreature_CheckMovingEnts`, `game/AI_SandCreature.cpp:SandCreature_EntScore`, `game/AI_SandCreature.cpp:SandCreature_SeekAlert`, `game/AI_SandCreature.cpp:SandCreature_SeekEnt`
- **JK3MP** · excluded · NPC_RunBehavior uses server class dispatch without this campaign specialist route.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-seeker-pain

**Interrupt Seeker behavior on pain** · `npc.seeker-pain`

Seeker::Think flight and firing differ from the gravity-dependent pain path.

- **JK2SP** · applies · AI_Seeker.cpp NPC_Seeker_Pain. React to incoming damage while controlling the Seeker NPC. `game/AI_Seeker.cpp:NPC_Seeker_Pain`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Seeker.cpp NPC_Seeker_Pain. React to incoming damage while controlling the Seeker NPC. `game/AI_Seeker.cpp:NPC_Seeker_Pain`
- **JK3MP** · applies · NPC_AI_Seeker.c NPC_Seeker_Pain. React to incoming damage while controlling the Seeker NPC. `game/NPC_AI_Seeker.c:NPC_Seeker_Pain`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-sentry-pursuit

**Steer or patrol as a flying sentry** · `npc.sentry-pursuit`

Sentry::ThinkNPC bursts have separate movement and height controls.

- **JK2SP** · applies · AI_Sentry.cpp NPC_Sentry_Patrol. Maintain sentry flight, patrol and strafe or pursue an opponent independently of burst timing. `game/AI_Sentry.cpp:NPC_Sentry_Patrol`, `game/AI_Sentry.cpp:Sentry_Hunt`, `game/AI_Sentry.cpp:Sentry_Idle`, `game/AI_Sentry.cpp:Sentry_MaintainHeight`, `game/AI_Sentry.cpp:Sentry_Strafe`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Sentry.cpp NPC_Sentry_Patrol. Maintain sentry flight, patrol and strafe or pursue an opponent independently of burst timing. `game/AI_Sentry.cpp:NPC_Sentry_Patrol`, `game/AI_Sentry.cpp:Sentry_Hunt`, `game/AI_Sentry.cpp:Sentry_Idle`, `game/AI_Sentry.cpp:Sentry_MaintainHeight`, `game/AI_Sentry.cpp:Sentry_Strafe`
- **JK3MP** · applies · NPC_AI_Sentry.c NPC_Sentry_Patrol. Maintain sentry flight, patrol and strafe or pursue an opponent independently of burst timing. `game/NPC_AI_Sentry.c:NPC_Sentry_Patrol`, `game/NPC_AI_Sentry.c:Sentry_Hunt`, `game/NPC_AI_Sentry.c:Sentry_Idle`, `game/NPC_AI_Sentry.c:Sentry_MaintainHeight`, `game/NPC_AI_Sentry.c:Sentry_Strafe`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-server-saber-toggle

**Switch a server NPC saber on** · `npc.server-saber-toggle`

Campaign ignition explicitly excludes server NPC activation.

- **JK2SP** · applies · G_SetEnemy sets saberActive directly when acquiring an opponent with a saber equipped. Isolate that side effect from npc.enemy-assignment. Explicit SET remains in mission.ignition. `game/NPC_combat.cpp:G_SetEnemy`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · G_SetEnemy calls SaberActivate on a saber-equipped NPC during acquisition. This is the automatic branch only. mission.ignition owns explicit SET and npc.enemy-assignment owns target selection. `game/NPC_combat.cpp:G_SetEnemy`
- **JK3MP** · applies · NPC_combat.c G_ForceSaberOn. Resolve explicit saber activation or automatic enemy acquisition through server saber state checks. `game/NPC_combat.c:G_ForceSaberOn`, `game/g_ICARUScb.c:Q3_SetSaberActive`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus), [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-server-wampa-combat

**Retain or replace a Wampa opponent** · `npc.server-wampa-combat`

Within NPC_BSWampa_Default, rage and attack timers preempt enemy switching. Compare jkxNPC::CheckForEnemy separately from choosing attacks, locomotion or capturing victims.

- **JK2SP** · excluded · Outcast does not dispatch the Academy Wampa class.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_BehaviorSet_Wampa invokes NPC_BSWampa_Default. wampaInfight, invalid opponent handling and lookForNewEnemy govern target replacement before the attack state. `game/AI_Wampa.cpp:NPC_BSWampa_Default`
- **JK3MP** · applies · NPC_RunBehavior calls NPC_BSWampa_Default for CLASS_WAMPA. Infighting and invalid targets gate replacement or resuming search. `game/NPC_AI_Wampa.c:NPC_BSWampa_Default`

Discovery evidence in [server wampa and walker scope](jkx-npc-source-inventory.md#server-wampa-and-walker-scope).

### Scope npc-sleep-shuffle

**Shuffle a sleeping stormtrooper** · `npc.sleep-shuffle`

UsesDefaultSleep controls the sleep branch independently of an idle shuffle.

- **JK2SP** · applies · AI_Stormtrooper.cpp NPC_ST_SleepShuffle. Respond to an expired sleep shuffle timer before resuming enemy checks. `game/AI_Stormtrooper.cpp:NPC_ST_SleepShuffle`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Stormtrooper.cpp NPC_ST_SleepShuffle. Respond to an expired sleep shuffle timer before resuming enemy checks. `game/AI_Stormtrooper.cpp:NPC_ST_SleepShuffle`
- **JK3MP** · applies · NPC_AI_Stormtrooper.c NPC_ST_SleepShuffle. Respond to an expired sleep shuffle timer before resuming enemy checks. `game/NPC_AI_Stormtrooper.c:NPC_ST_SleepShuffle`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-sleep-wake

**Wake an NPC in response to stimuli** · `npc.sleep-wake`

UsesDefaultSleep is distinct from ranking an alert.

- **JK2SP** · applies · NPC_behavior.cpp NPC_BSSleep. Determine whether a sleeping actor wakes on a stimulus. `game/NPC_behavior.cpp:NPC_BSSleep`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_behavior.cpp NPC_BSSleep. Determine whether a sleeping actor wakes on a stimulus. `game/NPC_behavior.cpp:NPC_BSSleep`
- **JK3MP** · applies · NPC_behavior.c NPC_BSSleep. Determine whether a sleeping actor wakes on a stimulus. `game/NPC_behavior.c:NPC_BSSleep`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-sniper-obstruction

**Respond to an obstructed sniper shot** · `npc.sniper-obstruction`

ResolveBlockedShotJK3 handles blockage rather than initial firing delay.

- **JK2SP** · applies · AI_Sniper.cpp Sniper_CheckFireState. Resolve a blocked shot and decide whether to fire toward recently seen enemy positions. `game/AI_Sniper.cpp:Sniper_CheckFireState`, `game/AI_Sniper.cpp:Sniper_ResolveBlockedShot`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Sniper.cpp Sniper_CheckFireState. Resolve a blocked shot and decide whether to fire toward recently seen enemy positions. `game/AI_Sniper.cpp:Sniper_CheckFireState`, `game/AI_Sniper.cpp:Sniper_ResolveBlockedShot`
- **JK3MP** · applies · NPC_AI_Sniper.c Sniper_CheckFireState. Resolve a blocked shot and decide whether to fire toward recently seen enemy positions. `game/NPC_AI_Sniper.c:Sniper_CheckFireState`, `game/NPC_AI_Sniper.c:Sniper_ResolveBlockedShot`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-sniper-patrol

**Scan during sniper patrol** · `npc.sniper-patrol`

SniperFaceEnemyJK3 aims after acquisition.

- **JK2SP** · applies · AI_Sniper.cpp NPC_BSSniper_Patrol. Search from patrol before selecting combat movement. `game/AI_Sniper.cpp:NPC_BSSniper_Patrol`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Sniper.cpp NPC_BSSniper_Patrol. Search from patrol before selecting combat movement. `game/AI_Sniper.cpp:NPC_BSSniper_Patrol`
- **JK3MP** · applies · NPC_AI_Sniper.c NPC_BSSniper_Patrol. Search from patrol before selecting combat movement. `game/NPC_AI_Sniper.c:NPC_BSSniper_Patrol`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-sniper-reaction

**React to sniper pain or confusion** · `npc.sniper-reaction`

Stormtrooper::Pain and specialist voice reactions require separate checks.

- **JK2SP** · applies · to NPC_Sniper_Pain source review only. No live caller confirmed in jk2sp game dispatch. `game/AI_Sniper.cpp:NPC_Sniper_Pain`, `game/AI_Sniper.cpp:NPC_Sniper_PlayConfusionSound`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · to NPC_Sniper_PlayConfusionSound source review only. No live caller confirmed in jk3sp game dispatch. `game/AI_Sniper.cpp:NPC_Sniper_PlayConfusionSound`
- **JK3MP** · applies · to NPC_Sniper_Pain source review only. No live caller confirmed in jk3mp game dispatch. `game/NPC_AI_Sniper.c:NPC_Sniper_Pain`, `game/NPC_AI_Sniper.c:NPC_Sniper_PlayConfusionSound`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-solid-recovery

**Recover an NPC embedded in solid geometry** · `npc.solid-recovery`

TraceMovementHull during travel differs from recovering an already embedded actor.

- **JK2SP** · applies · to NPC_CheckInSolid source review only. No live caller confirmed in jk2sp game dispatch. `game/NPC.cpp:NPC_CheckInSolid`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · to NPC_CheckInSolid source review only. No live caller confirmed in jk3sp game dispatch. `game/NPC.cpp:NPC_CheckInSolid`
- **JK3MP** · applies · to NPC_CheckInSolid source review only. No live caller confirmed in jk3mp game dispatch. `game/NPC.c:NPC_CheckInSolid`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-spawn-effects

**Initialize NPC gravity on arrival** · `npc.spawn-effects`

Despite the helper name, NPC_SetFX_SpawnStates sets gravity rather than scheduling an effect. Spawn is separate from scripted overrides.

- **JK2SP** · applies · NPC_SetFX_SpawnStates copies world gravity on spawn. `game/NPC_spawn.cpp:NPC_SetFX_SpawnStates`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_SetFX_SpawnStates copies world gravity on spawn. `game/NPC_spawn.cpp:NPC_SetFX_SpawnStates`
- **JK3MP** · applies · NPC_SetFX_SpawnStates copies world gravity unless NPCAI_CUSTOM_GRAVITY is set. `game/NPC_spawn.c:NPC_SetFX_SpawnStates`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-spawn-flags

**Set class-specific default behavior flags** · `npc.spawn-flags`

Spawn initializes movement and flee policy before explicit script changes.

- **JK2SP** · applies · NPC_spawn.cpp NPC_DefaultScriptFlags. Initialize authored AI script flags and class-specific flee exemptions. `game/NPC_spawn.cpp:NPC_DefaultScriptFlags`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_spawn.cpp G_ClassSetDontFlee. Initialize authored AI script flags and class-specific flee exemptions. `game/NPC_spawn.cpp:G_ClassSetDontFlee`, `game/NPC_spawn.cpp:NPC_DefaultScriptFlags`
- **JK3MP** · applies · NPC_spawn.c NPC_DefaultScriptFlags. Initialize authored AI script flags and class-specific flee exemptions. `game/NPC_spawn.c:NPC_DefaultScriptFlags`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-spawn-safety

**Defer unsafe or visible spawns** · `npc.spawn-safety`

CinematicSpawner::Event_Activate issues a spawn request before safety checks.

- **JK2SP** · applies · NPC_spawn.cpp NPC_ShySpawn. Test occupancy and avoid visible shy spawns before creating the actor. `game/NPC_spawn.cpp:NPC_ShySpawn`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_spawn.cpp NPC_SafeSpawn. Test occupancy and avoid visible shy spawns before creating the actor. `game/NPC_spawn.cpp:NPC_SafeSpawn`, `game/NPC_spawn.cpp:NPC_ShySpawn`
- **JK3MP** · applies · NPC_spawn.c NPC_ShySpawn. Test occupancy and avoid visible shy spawns before creating the actor. `game/NPC_spawn.c:NPC_ShySpawn`, `game/NPC_spawn.c:NPC_SpotWouldTelefrag`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-spotlight

**Detect opponents in a spotlight** · `npc.spotlight`

CheckEnemyStealth and ActorInFOV do not establish beam-specific detection.

- **JK2SP** · excluded · NPC_BSST_Patrol uses NPC_CheckEnemyStealth and ordinary sight scoring. There is no distinct spotlight sweep to acquire opponents outside those checks.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Stormtrooper.cpp NPC_CheckEnemiesInSpotlight. Check for enemies inside the active searchlight. `game/AI_Stormtrooper.cpp:NPC_CheckEnemiesInSpotlight`
- **JK3MP** · excluded · NPC_BSST_Patrol uses NPC_CheckEnemyStealth and ordinary sight scoring. There is no distinct spotlight sweep to acquire opponents outside those checks.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-squad-order

**Order squad members and choose buddies** · `npc.squad-order`

CombatSquad membership differs from path-cost ordering.

- **JK2SP** · applies · AI_Utils.cpp AI_SetClosestBuddy. Rank squad allies by route cost and select the nearest buddy. `game/AI_Utils.cpp:AI_SetClosestBuddy`, `game/AI_Utils.cpp:AI_SortGroupByPathCostToEnemy`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Utils.cpp AI_SetClosestBuddy. Rank squad allies by route cost and select the nearest buddy. `game/AI_Utils.cpp:AI_SetClosestBuddy`, `game/AI_Utils.cpp:AI_SortGroupByPathCostToEnemy`
- **JK3MP** · applies · NPC_AI_Utils.c AI_SetClosestBuddy. Rank squad allies by route cost and select the nearest buddy. `game/NPC_AI_Utils.c:AI_SetClosestBuddy`, `game/NPC_AI_Utils.c:AI_SortGroupByPathCostToEnemy`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-stand-guard

**Hold guard or idle with no active pursuit** · `npc.stand-guard`

PlayGuardPose alone does not establish goal or scan behavior.

- **JK2SP** · applies · AI_Default.cpp NPC_BSIdle. Separate idle and guard scans from active pursuit. `game/AI_Default.cpp:NPC_BSIdle`, `game/AI_Default.cpp:NPC_BSStandGuard`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Default.cpp NPC_BSIdle. Separate idle and guard scans from active pursuit. `game/AI_Default.cpp:NPC_BSIdle`, `game/AI_Default.cpp:NPC_BSStandGuard`
- **JK3MP** · applies · NPC_AI_Default.c NPC_BSIdle. Separate idle and guard scans from active pursuit. `game/NPC_AI_Default.c:NPC_BSIdle`, `game/NPC_AI_Default.c:NPC_BSStandGuard`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-start-weapons

**Set initial weapons by team and class** · `npc.start-weapons`

EquipBlaster changes an existing loadout after initial allocation.

- **JK2SP** · applies · NPC_spawn.cpp NPC_SetWeapons. Grant initial weapons based on team and class. `game/NPC_spawn.cpp:NPC_SetWeapons`, `game/NPC_spawn.cpp:NPC_WeaponsForTeam`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_spawn.cpp NPC_SetWeapons. Grant initial weapons based on team and class. `game/NPC_spawn.cpp:NPC_SetWeapons`, `game/NPC_spawn.cpp:NPC_WeaponsForTeam`
- **JK3MP** · applies · NPC_spawn.c NPC_SetWeapons. Grant initial weapons based on team and class. `game/NPC_spawn.c:NPC_SetWeapons`, `game/NPC_spawn.c:NPC_WeaponsForTeam`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-steering

**Combine local steering and formation movement** · `npc.steering`

StartFallbackMove and Q4 steering differ from deciding cohesion and leader separation.

- **JK2SP** · applies · NPC_GetMoveDirection and its alternate-route version invoke local collision avoidance during path following. These steering changes are narrower than Academy SP cohesion and formation composition. `game/NPC_move.cpp:NPC_GetMoveDirection`, `game/NPC_move.cpp:NPC_GetMoveDirectionAltRoute`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · g_navigator.cpp Cohesion. Open and close steering requests and combine speed, braking and path-following intent. `game/g_navigator.cpp:ClearActor`, `game/g_navigator.cpp:GetActor`, `game/g_navigator.cpp:STEER::Activate`, `game/g_navigator.cpp:STEER::Active`, `game/g_navigator.cpp:STEER::Blocked@1`, `game/g_navigator.cpp:STEER::Blocked@2`, `game/g_navigator.cpp:STEER::Cohesion`, `game/g_navigator.cpp:STEER::DeActivate`, `game/g_navigator.cpp:STEER::Evade`, `game/g_navigator.cpp:STEER::Flee`, `game/g_navigator.cpp:STEER::FollowLeader`, `game/g_navigator.cpp:STEER::GoTo@1`, `game/g_navigator.cpp:STEER::GoTo@2`, `game/g_navigator.cpp:STEER::HasBeenBlockedFor`, `game/g_navigator.cpp:STEER::MatchSpeed`, `game/g_navigator.cpp:STEER::Path`, `game/g_navigator.cpp:STEER::Persue@1`, `game/g_navigator.cpp:STEER::Persue@2`, `game/g_navigator.cpp:STEER::Reached@1`, `game/g_navigator.cpp:STEER::Reached@2`, `game/g_navigator.cpp:STEER::Reached@3`, `game/g_navigator.cpp:STEER::Seek`, `game/g_navigator.cpp:STEER::SelectLeader`, `game/g_navigator.cpp:STEER::Separation`, `game/g_navigator.cpp:STEER::Stop`, `game/g_navigator.cpp:SetActor`
- **JK3MP** · applies · NPC_GetMoveDirection and its alternate-route version invoke local collision avoidance during path following. These steering changes are narrower than Academy SP cohesion and formation composition. `game/NPC_move.c:NPC_GetMoveDirection`, `game/NPC_move.c:NPC_GetMoveDirectionAltRoute`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-switch-weapon

**Switch an NPC to an owned weapon** · `npc.switch-weapon`

EnsureWeaponAttachment updates presentation after weapon selection.

- **JK2SP** · applies · NPC_combat.cpp ChangeWeapon. Check weapon possession and reconfigure firing data on a weapon change. `game/NPC_combat.cpp:ChangeWeapon`, `game/NPC_combat.cpp:HaveWeapon`, `game/NPC_combat.cpp:NPC_ChangeWeapon`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_combat.cpp ChangeWeapon. Check weapon possession and reconfigure firing data on a weapon change. `game/NPC_combat.cpp:ChangeWeapon`, `game/NPC_combat.cpp:HaveWeapon`, `game/NPC_combat.cpp:NPC_ChangeWeapon`
- **JK3MP** · applies · NPC_combat.c ChangeWeapon. Check weapon possession and reconfigure firing data on a weapon change. `game/NPC_combat.c:ChangeWeapon`, `game/NPC_combat.c:HaveWeapon`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-team-contact

**Check whether a teammate has hostile contact** · `npc.team-contact`

CombatSquad membership precedes checking another actor's target.

- **JK2SP** · applies · NPC_combat.cpp G_TeamEnemy. Inspect whether a teammate already has a hostile target independently of assigning one. `game/NPC_combat.cpp:G_TeamEnemy`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_combat.cpp G_TeamEnemy. Inspect whether a teammate already has a hostile target independently of assigning one. `game/NPC_combat.cpp:G_TeamEnemy`
- **JK3MP** · applies · NPC_combat.c G_TeamEnemy. Inspect whether a teammate already has a hostile target independently of assigning one. `game/NPC_combat.c:G_TeamEnemy`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-team-strength

**Count team strength** · `npc.team-strength`

CurrentSquadSize counts a squad rather than the entire faction.

- **JK2SP** · applies · to SetTeamNumbers source review only. No live caller confirmed in jk2sp game dispatch. `game/NPC_utils.cpp:SetTeamNumbers`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · to SetTeamNumbers source review only. No live caller confirmed in jk3sp game dispatch. `game/NPC_utils.cpp:SetTeamNumbers`
- **JK3MP** · applies · to SetTeamNumbers source review only. No live caller confirmed in jk3mp game dispatch. `game/NPC_utils.c:SetTeamNumbers`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-touch-response

**Bind the NPC touch handler** · `npc.touch-response`

Spawn establishes callback routing independently of contact effects.

- **JK2SP** · applies · NPC_TouchFunc returns touchF_NPC_Touch for event dispatch. `game/NPC_spawn.cpp:NPC_TouchFunc`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_TouchFunc returns touchF_NPC_Touch for event dispatch. `game/NPC_spawn.cpp:NPC_TouchFunc`
- **JK3MP** · applies · NPC_TouchFunc returns the NPC_Touch pointer. `game/NPC_spawn.c:NPC_TouchFunc`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-track-shoot

**Track a target while advancing or firing in place** · `npc.track-shoot`

AttackRanged is the firing boundary apart from the decision to keep moving.

- **JK2SP** · applies · AI_Default.cpp NPC_BSRunAndShoot. Track a target while deciding whether to stand or advance under fire. `game/AI_Default.cpp:NPC_BSRunAndShoot`, `game/AI_Default.cpp:NPC_BSStandAndShoot`, `game/AI_Default.cpp:NPC_StandTrackAndShoot`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Default.cpp NPC_BSRunAndShoot. Track a target while deciding whether to stand or advance under fire. `game/AI_Default.cpp:NPC_BSRunAndShoot`, `game/AI_Default.cpp:NPC_BSStandAndShoot`, `game/AI_Default.cpp:NPC_StandTrackAndShoot`
- **JK3MP** · applies · NPC_AI_Default.c NPC_BSRunAndShoot. Track a target while deciding whether to stand or advance under fire. `game/NPC_AI_Default.c:NPC_BSRunAndShoot`, `game/NPC_AI_Default.c:NPC_BSStandAndShoot`, `game/NPC_AI_Default.c:NPC_StandTrackAndShoot`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-troop-engage

**Choose a hazard troop attack formation** · `npc.troop-engage`

TrooperThinkJK3 chooses orders after acquiring a target and before computing a flank.

- **JK2SP** · excluded · Outcast squads use commander orders instead of the Academy troop formation.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_HazardTrooper.cpp Update. Update scans for a target and chooses a formation state from recent visibility and group size. `game/AI_HazardTrooper.cpp:Update`
- **JK3MP** · excluded · server stormtroopers use combat points rather than the Hazard troop controller.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-troop-kneel

**Kneel to clear a formation firing lane** · `npc.troop-kneel`

TroopPosture and HasRifleShot differ from deciding which soldier changes stance.

- **JK2SP** · excluded · Outcast squads use commander orders instead of the Academy troop formation.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_HazardTrooper.cpp Trooper_CanHitTarget. Coordinate standing and kneeling firing positions with a target hit test. `game/AI_HazardTrooper.cpp:Trooper_CanHitTarget`, `game/AI_HazardTrooper.cpp:Trooper_KneelDown`, `game/AI_HazardTrooper.cpp:Trooper_Kneeling`, `game/AI_HazardTrooper.cpp:Trooper_StandUp`
- **JK3MP** · excluded · server stormtroopers use combat points rather than the Hazard troop controller.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-troop-smack

**Strike a nearby attacker away** · `npc.troop-smack`

UpdateReaction concerns reactions to incoming force rather than offensive melee.

- **JK2SP** · excluded · Outcast squads use commander orders instead of the Academy troop formation.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_HazardTrooper.cpp Trooper_SmackAway. Time close-range melee contact from the active troop attack animation. `game/AI_HazardTrooper.cpp:Trooper_SmackAway`, `game/AI_HazardTrooper.cpp:Trooper_UpdateSmackAway`
- **JK3MP** · excluded · server stormtroopers use combat points rather than the Hazard troop controller.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-troop-spacing

**Check troop spacing before advance** · `npc.troop-spacing`

TroopFlank selects a destination rather than testing formation readiness.

- **JK2SP** · excluded · Outcast squads use commander orders instead of the Academy troop formation.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_HazardTrooper.cpp TooCloseToTroopMember. Test inter-member separation and formation readiness before issuing coordinated orders. `game/AI_HazardTrooper.cpp:FormSpacingFwd`, `game/AI_HazardTrooper.cpp:TooCloseToTroopMember`, `game/AI_HazardTrooper.cpp:TroopInFormation`
- **JK3MP** · excluded · server stormtroopers use combat points rather than the Hazard troop controller.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-troop-surround

**Choose surround when cover is unavailable** · `npc.troop-surround` → `npc.troop-engage`

The constant cover predicate is consumed by the same formation decision as troop-engage.

- **JK2SP** · excluded · Outcast squads use commander orders instead of the Academy troop formation.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · SufficientCoverNearby always fails, so Update chooses TS_ATTACK_SURROUND on this branch. `game/AI_HazardTrooper.cpp:SufficientCoverNearby`
- **JK3MP** · excluded · server stormtroopers use combat points rather than the Hazard troop controller.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-troop-target

**Select and remember a troop target** · `npc.troop-target`

TrooperThinkJK3 group targeting precedes choosing the formation.

- **JK2SP** · excluded · Outcast squads use commander orders instead of the Academy troop formation.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_HazardTrooper.cpp RegisterTarget. Track troop target visibility, noise and last-known search state independently of individual sight. `game/AI_HazardTrooper.cpp:RegisterTarget`, `game/AI_HazardTrooper.cpp:ScanForTarget`, `game/AI_HazardTrooper.cpp:TargetLastKnownPositionVisited`, `game/AI_HazardTrooper.cpp:TargetNoiseLevel`, `game/AI_HazardTrooper.cpp:TargetVisablePosition`, `game/AI_HazardTrooper.cpp:TargetVisibility`, `game/AI_HazardTrooper.cpp:TimeSinceSeenTarget`, `game/AI_HazardTrooper.cpp:TrackingTarget`
- **JK3MP** · excluded · server stormtroopers use combat points rather than the Hazard troop controller.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-trooper-aggression

**Adjust stormtrooper aggression** · `npc.trooper-aggression`

UpdateInfantryCombat pressure differs from Jedi-specific clamps.

- **JK2SP** · applies · AI_Stormtrooper.cpp ST_AggressionAdjust. Adjust the stormtrooper aggression score within class limits. `game/AI_Stormtrooper.cpp:ST_AggressionAdjust`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Stormtrooper.cpp ST_AggressionAdjust. Adjust the stormtrooper aggression score within class limits. `game/AI_Stormtrooper.cpp:ST_AggressionAdjust`
- **JK3MP** · applies · NPC_AI_Stormtrooper.c ST_AggressionAdjust. Adjust the stormtrooper aggression score within class limits. `game/NPC_AI_Stormtrooper.c:ST_AggressionAdjust`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-trooper-cover

**Mark an infantry actor under fire** · `npc.trooper-cover`

UpdateInfantryCombat cover requests differ from starting an escape order.

- **JK2SP** · applies · AI_Stormtrooper.cpp ST_MarkToCover. Mark an infantry actor under fire, delay its next attack and reduce aggression in response. `game/AI_Stormtrooper.cpp:ST_MarkToCover`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Stormtrooper.cpp ST_MarkToCover. Mark an infantry actor under fire, delay its next attack and reduce aggression in response. `game/AI_Stormtrooper.cpp:ST_MarkToCover`
- **JK3MP** · applies · NPC_AI_Stormtrooper.c ST_MarkToCover. Mark an infantry actor under fire, delay its next attack and reduce aggression in response. `game/NPC_AI_Stormtrooper.c:ST_MarkToCover`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-trooper-pain

**Interrupt infantry posture on pain** · `npc.trooper-pain`

Stormtrooper::Pain changes tactical state before generic pain callbacks.

- **JK2SP** · applies · AI_Stormtrooper.cpp NPC_ST_Pain. Apply stormtrooper-specific reactions to damage distinct from dispatching the pain callback. `game/AI_Stormtrooper.cpp:NPC_ST_Pain`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Stormtrooper.cpp NPC_ST_Pain. Apply stormtrooper-specific reactions to damage distinct from dispatching the pain callback. `game/AI_Stormtrooper.cpp:NPC_ST_Pain`
- **JK3MP** · applies · NPC_AI_Stormtrooper.c NPC_ST_Pain. Apply stormtrooper-specific reactions to damage distinct from dispatching the pain callback. `game/NPC_AI_Stormtrooper.c:NPC_ST_Pain`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-trooper-profile

**Resolve specialist infantry spawn aliases** · `npc.trooper-profile`

Stormtrooper::ThinkNPC consumes a previously selected profile.

- **JK2SP** · applies · NPC_spawn.cpp SP_NPC_Stormtrooper. Choose specialized infantry role and loadout from the trooper spawner. `game/NPC_spawn.cpp:SP_NPC_Stormtrooper`, `game/NPC_spawn.cpp:SP_NPC_StormtrooperOfficer`, `game/NPC_spawn.cpp:SP_NPC_SwampTrooper`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_spawn.cpp SP_NPC_HazardTrooper. Choose specialized infantry role and loadout from the trooper spawner. `game/NPC_spawn.cpp:SP_NPC_HazardTrooper`, `game/NPC_spawn.cpp:SP_NPC_RocketTrooper`, `game/NPC_spawn.cpp:SP_NPC_Saboteur`, `game/NPC_spawn.cpp:SP_NPC_Snowtrooper`, `game/NPC_spawn.cpp:SP_NPC_Stormtrooper`, `game/NPC_spawn.cpp:SP_NPC_StormtrooperOfficer`, `game/NPC_spawn.cpp:SP_NPC_SwampTrooper`
- **JK3MP** · applies · NPC_spawn.c SP_NPC_Snowtrooper. Choose specialized infantry role and loadout from the trooper spawner. `game/NPC_spawn.c:SP_NPC_Snowtrooper`, `game/NPC_spawn.c:SP_NPC_Stormtrooper`, `game/NPC_spawn.c:SP_NPC_StormtrooperOfficer`, `game/NPC_spawn.c:SP_NPC_SwampTrooper`, `game/NPC_spawn.c:SP_NPC_Tusken`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-trooper-pursuit

**Approach, track or hold against an enemy** · `npc.trooper-pursuit`

UpdateInfantryCombat and StartLostEnemySearch separate autonomous movement from scripted advance.

- **JK2SP** · applies · AI_Stormtrooper.cpp ST_ApproachEnemy. Choose pursuit, hold or track the enemy with local attack and scouting deadlines independently of scripted advance orders. `game/AI_Stormtrooper.cpp:ST_ApproachEnemy`, `game/AI_Stormtrooper.cpp:ST_HoldPosition`, `game/AI_Stormtrooper.cpp:ST_HuntEnemy`, `game/AI_Stormtrooper.cpp:ST_Move`, `game/AI_Stormtrooper.cpp:ST_TrackEnemy`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Stormtrooper.cpp ST_ApproachEnemy. Choose pursuit, hold or track the enemy with local attack and scouting deadlines independently of scripted advance orders. `game/AI_Stormtrooper.cpp:ST_ApproachEnemy`, `game/AI_Stormtrooper.cpp:ST_HoldPosition`, `game/AI_Stormtrooper.cpp:ST_HuntEnemy`, `game/AI_Stormtrooper.cpp:ST_Move`, `game/AI_Stormtrooper.cpp:ST_TrackEnemy`
- **JK3MP** · applies · NPC_AI_Stormtrooper.c ST_ApproachEnemy. Choose pursuit, hold or track the enemy with local attack and scouting deadlines independently of scripted advance orders. `game/NPC_AI_Stormtrooper.c:ST_ApproachEnemy`, `game/NPC_AI_Stormtrooper.c:ST_HoldPosition`, `game/NPC_AI_Stormtrooper.c:ST_HuntEnemy`, `game/NPC_AI_Stormtrooper.c:ST_Move`, `game/NPC_AI_Stormtrooper.c:ST_TrackEnemy`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-trooper-withdrawal

**Start an infantry withdrawal** · `npc.trooper-withdrawal`

MoveToRetreatPoint initiates retreat rather than continuing the general flee behavior.

- **JK2SP** · applies · AI_Stormtrooper.cpp ST_StartFlee. Start the stormtrooper retreat sequence independently of executing the generic flee order. `game/AI_Stormtrooper.cpp:ST_StartFlee`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Stormtrooper.cpp ST_StartFlee. Start the stormtrooper retreat sequence independently of executing the generic flee order. `game/AI_Stormtrooper.cpp:ST_StartFlee`
- **JK3MP** · applies · NPC_AI_Stormtrooper.c ST_StartFlee. Start the stormtrooper retreat sequence independently of executing the generic flee order. `game/NPC_AI_Stormtrooper.c:ST_StartFlee`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-turret-enemy

**Identify the controller of a hostile turret** · `npc.turret-enemy`

HostileEnemy evaluates actor identity apart from resolving mounted ownership.

- **JK2SP** · applies · Jedi_Attack explicitly switches from a depleted portable PAS turret to its valid activator. This is a narrower owner handoff than Academy SP generic emplaced-gun validation. `game/AI_Jedi.cpp:Jedi_Attack`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_reactions.cpp G_CheckControlledTurretEnemy. Resolve a controlled turret to the actor responsible for it when evaluating hostility. `game/NPC_reactions.cpp:G_CheckControlledTurretEnemy`
- **JK3MP** · applies · Jedi_Attack explicitly switches from a depleted portable PAS turret to its valid activator. This is a narrower owner handoff than Academy SP generic emplaced-gun validation. `game/NPC_AI_Jedi.c:Jedi_Attack`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-tusken-patrol

**Patrol and close distance as a Tusken** · `npc.tusken-patrol`

TuskenAttackJK3 handles weapon choices after movement.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Tusken route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Tusken.cpp NPC_BSTusken_Patrol. Run Tusken patrol and movement goals independently of selecting staff versus rifle. `game/AI_Tusken.cpp:NPC_BSTusken_Patrol`, `game/AI_Tusken.cpp:Tusken_HoldPosition`, `game/AI_Tusken.cpp:Tusken_Move`
- **JK3MP** · excluded · NPC_RunBehavior uses server class dispatch without this campaign specialist route.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-tusken-reaction

**Respond to Tusken pain, confusion or taunt opportunities** · `npc.tusken-reaction`

TuskenAttackJK3 does not establish all vocal reactions.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Tusken route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Tusken.cpp NPC_Tusken_Pain. Select Tusken taunts, confusion and pain feedback independently of staff contact. `game/AI_Tusken.cpp:NPC_Tusken_Pain`, `game/AI_Tusken.cpp:NPC_Tusken_PlayConfusionSound`, `game/AI_Tusken.cpp:NPC_Tusken_Taunt`
- **JK3MP** · excluded · NPC_RunBehavior uses server class dispatch without this campaign specialist route.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-use-response

**Respond to direct player use** · `npc.use-response`

Event_SetUseScript registers a callback separately from choosing stock NPC responses.

- **JK2SP** · applies · NPC_reactions.cpp NPC_Respond. Decide whether a use request triggers a response and select its speech. `game/NPC_reactions.cpp:NPC_Respond`, `game/NPC_reactions.cpp:NPC_UseResponse`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_reactions.cpp NPC_Respond. Decide whether a use request triggers a response and select its speech. `game/NPC_reactions.cpp:NPC_Respond`, `game/NPC_reactions.cpp:NPC_UseResponse`
- **JK3MP** · applies · NPC_reactions.c NPC_Respond. Decide whether a use request triggers a response and select its speech. `game/NPC_reactions.c:NPC_Respond`, `game/NPC_reactions.c:NPC_Use`, `game/NPC_reactions.c:NPC_UseResponse`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-visibility

**Measure view cone, sight range and obstruction** · `npc.visibility`

ActorInFOV and SharesPVS supply visibility before enemy selection.

- **JK2SP** · applies · NPC_senses.cpp CanSee. Determine line of sight, facing coverage and distance eligibility separately from alert priority. `game/NPC_senses.cpp:CanSee`, `game/NPC_senses.cpp:G_ClearLOS@1`, `game/NPC_senses.cpp:G_ClearLOS@2`, `game/NPC_senses.cpp:G_ClearLOS@3`, `game/NPC_senses.cpp:G_ClearLOS@4`, `game/NPC_senses.cpp:G_ClearLOS@5`, `game/NPC_senses.cpp:G_ClearLineOfSight`, `game/NPC_senses.cpp:InFOV@1`, `game/NPC_senses.cpp:InFOV@2`, `game/NPC_senses.cpp:InFOV@3`, `game/NPC_senses.cpp:InVisrange`, `game/NPC_senses.cpp:NPC_CheckVisibility`, `game/NPC_senses.cpp:NPC_GetHFOVPercentage`, `game/NPC_senses.cpp:NPC_GetVFOVPercentage`, `game/NPC_utils.cpp:NPC_TargetVisible`
- **JK2MP** · applies · ScanForEnemies compares distance, a 90-degree view test or hearing, and OrgVisible line of sight. This is the bot sensing predicate, distinct from final target selection in bots.perception. `game/ai_main.c:ScanForEnemies`
- **JK3SP** · applies · NPC_senses.cpp CanSee. Determine line of sight, facing coverage and distance eligibility separately from alert priority. `game/NPC_senses.cpp:CanSee`, `game/NPC_senses.cpp:DotToSpot`, `game/NPC_senses.cpp:G_ClearLOS@1`, `game/NPC_senses.cpp:G_ClearLOS@2`, `game/NPC_senses.cpp:G_ClearLOS@3`, `game/NPC_senses.cpp:G_ClearLOS@4`, `game/NPC_senses.cpp:G_ClearLOS@5`, `game/NPC_senses.cpp:G_ClearLineOfSight`, `game/NPC_senses.cpp:InFOV@1`, `game/NPC_senses.cpp:InFOV@2`, `game/NPC_senses.cpp:InFOV@3`, `game/NPC_senses.cpp:InFOVFromPlayerView`, `game/NPC_senses.cpp:InVisrange`, `game/NPC_senses.cpp:NPC_CheckVisibility`, `game/NPC_senses.cpp:NPC_GetHFOVPercentage`, `game/NPC_senses.cpp:NPC_GetVFOVPercentage`, `game/NPC_utils.cpp:NPC_TargetVisible`
- **JK3MP** · applies · NPC_senses.c CanSee. Determine line of sight, facing coverage and distance eligibility separately from alert priority. `game/NPC_senses.c:CanSee`, `game/NPC_senses.c:G_ClearLOS`, `game/NPC_senses.c:G_ClearLOS2`, `game/NPC_senses.c:G_ClearLOS3`, `game/NPC_senses.c:G_ClearLOS4`, `game/NPC_senses.c:G_ClearLOS5`, `game/NPC_senses.c:G_ClearLineOfSight`, `game/NPC_senses.c:InFOV`, `game/NPC_senses.c:InFOV2`, `game/NPC_senses.c:InFOV3`, `game/NPC_senses.c:InVisrange`, `game/NPC_senses.c:NPC_CheckVisibility`, `game/NPC_senses.c:NPC_GetHFOVPercentage`, `game/NPC_senses.c:NPC_GetVFOVPercentage`, `game/NPC_utils.c:NPC_ClearLOS`, `game/NPC_utils.c:NPC_ClearLOS2`, `game/NPC_utils.c:NPC_ClearLOS3`, `game/NPC_utils.c:NPC_ClearLOS4`, `game/NPC_utils.c:NPC_ClearLOS5`, `game/NPC_utils.c:NPC_TargetVisible`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-walker-component-pain

**Choose a walker pain sound before the NPC pain callback** · `npc.walker-component-pain`

G_ATSTCheckPain selects one of two damage sounds. SP weapon component loss remains under vehicle.walker-components. The server comments out that branch and disables ATST_PlayEffect.

- **JK2SP** · excluded · NPC_ATST_Pain invokes G_ATSTCheckPain, which randomly selects one of two damage sounds before the common NPC_Pain response. Arm damage remains separate. The SP callbacks already belong to vehicle.walker-components under vehicle.autonomous. No separate outcome here.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · excluded · NPC_ATST_Pain invokes G_ATSTCheckPain, which randomly selects one of two damage sounds before the common NPC_Pain response. Arm damage remains separate. The SP callbacks already belong to vehicle.walker-components under vehicle.autonomous. No separate outcome here.
- **JK3MP** · applies · NPC_spawn binds NPC_ATST_Pain, which calls G_ATSTCheckPain for sound then NPC_Pain. No live arm-loss effect. `game/NPC_AI_Atst.c:G_ATSTCheckPain`, `game/NPC_AI_Atst.c:NPC_ATST_Pain`

Discovery evidence in [server wampa and walker scope](jkx-npc-source-inventory.md#server-wampa-and-walker-scope).

### Scope npc-walker-pursuit

**Choose AT-ST idle, patrol or pursuit** · `npc.walker-pursuit`

Walker attack selection differs from choosing when to close distance.

- **JK2SP** · applies · NPC_BSATST_Default chooses patrol or idle by SCF_LOOK_FOR_ENEMIES and sets a chase goal by SCF_CHASE_ENEMIES. ATST_Attack invokes ATST_Hunt. `game/AI_Atst.cpp:NPC_BSATST_Default`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_BSATST_Default chooses patrol or idle by SCF_LOOK_FOR_ENEMIES and sets a chase goal by SCF_CHASE_ENEMIES. ATST_Attack invokes ATST_Hunt. `game/AI_Atst.cpp:NPC_BSATST_Default`
- **JK3MP** · applies · NPC_AI_Atst.c ATST_Hunt. Advance on an enemy or handle idle and patrol movement before selecting the walker attack. `game/NPC_AI_Atst.c:ATST_Hunt`, `game/NPC_AI_Atst.c:ATST_Idle`, `game/NPC_AI_Atst.c:ATST_Patrol`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-wampa-attack

**Choose Wampa swipes and charges** · `npc.wampa-attack`

Wampa_Combat chooses advance or attack before the contact traces. Generic jkxNPC::Attack admission does not settle the charge probability.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Wampa route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · Wampa_Combat rolls 1 in 7 for eligible facing charges near 350 units. Wampa_Attack also allows a close grab. `game/AI_Wampa.cpp:Wampa_Attack`, `game/AI_Wampa.cpp:Wampa_Combat`
- **JK3MP** · applies · Wampa_Combat rolls 1 in 10 for the same charge opportunity. Wampa_Attack chooses direct attacks without the hold sequence. `game/NPC_AI_Wampa.c:Wampa_Attack`, `game/NPC_AI_Wampa.c:Wampa_Combat`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors), [server wampa and walker scope](jkx-npc-source-inventory.md#server-wampa-and-walker-scope).

### Scope npc-wampa-contact

**Resolve Wampa hand strikes** · `npc.wampa-contact`

Wampa_Slash samples the hand and filters victims at the scheduled damage instant. Compare native joint queries separately from attack choice and SP capture.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Wampa route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · Wampa_Attack supplies actor hand bolts to Wampa_Slash for an 88-unit radius around the sampled joint. `game/AI_Wampa.cpp:Wampa_Slash`
- **JK3MP** · applies · NPC_spawn calls Wampa_SetBolts and precaches swipehit for Wampa_Slash. Client renderInfo supplies the hand bolts for the 88-unit test. `game/NPC_AI_Wampa.c:NPC_Wampa_Precache`, `game/NPC_AI_Wampa.c:Wampa_SetBolts`, `game/NPC_AI_Wampa.c:Wampa_Slash`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors), [server wampa and walker scope](jkx-npc-source-inventory.md#server-wampa-and-walker-scope).

### Scope npc-wampa-grab

**Acquire or release a held Wampa victim** · `npc.wampa-grab` → `npc.specialist-wampa`

This is the capture and release branch of specialist-wampa.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Wampa route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Wampa.cpp Wampa_CheckDropVictim. Test acquisition and release of a Wampa victim. `game/AI_Wampa.cpp:Wampa_CheckDropVictim`, `game/AI_Wampa.cpp:Wampa_TryGrab`
- **JK3MP** · excluded · NPC_BSWampa_Default omits the SP victim capture path.

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-wampa-pain

**Interrupt Wampa combat on pain** · `npc.wampa-pain`

NPC_Wampa_Pain selects a response and suspends motion under takingPain, independently of the jkxNPC generic pain callback.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Wampa route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · the SP pain duration adds a difficulty-scaled delay to legsAnimTimer and handles a held actor. `game/AI_Wampa.cpp:NPC_Wampa_Pain`
- **JK3MP** · applies · NPC_spawn binds NPC_Wampa_Pain. The server adds up to 500 ms to legsTimer without the campaign difficulty scale. `game/NPC_AI_Wampa.c:NPC_Wampa_Pain`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-wampa-pursuit

**Choose Wampa patrol and chase gait** · `npc.wampa-pursuit`

Wampa_Idle and Wampa_Patrol process goals before Wampa_Move switches gait by distance. Native Q4 travel and jkxNPC speed controls do not settle these thresholds.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Wampa route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · Wampa_Move checks obstacles and steering, changes from 200 to 300 above 350 visible units and uses MIN_DISTANCE. `game/AI_Wampa.cpp:Wampa_Idle`, `game/AI_Wampa.cpp:Wampa_Move`, `game/AI_Wampa.cpp:Wampa_Patrol`
- **JK3MP** · applies · Wampa_Move changes from 180 to 300 above 384 visible units, sets the alternate animation flag and uses MAX_DISTANCE. `game/NPC_AI_Wampa.c:Wampa_Idle`, `game/NPC_AI_Wampa.c:Wampa_Move`, `game/NPC_AI_Wampa.c:Wampa_Patrol`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors), [server wampa and walker scope](jkx-npc-source-inventory.md#server-wampa-and-walker-scope).

### Scope npc-wampa-roar

**Gate the Wampa roar and combat pause** · `npc.wampa-roar`

Wampa_CheckRoar sets the next eligibility time and blocks ordinary combat for the gesture. A voice event alone cannot establish this pause.

- **JK2SP** · excluded · Outcast dispatch uses its earlier class roster without the Wampa route.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · Wampa_Patrol and Wampa_Combat invoke Wampa_CheckRoar. A 5-20 s cooldown accompanies rageTime from legsAnimTimer. `game/AI_Wampa.cpp:Wampa_CheckRoar`
- **JK3MP** · applies · the same gesture cooldown in Wampa_CheckRoar. NPC_BSWampa_Default faces the enemy while rageTime from legsTimer remains active. `game/NPC_AI_Wampa.c:Wampa_CheckRoar`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors), [server wampa and walker scope](jkx-npc-source-inventory.md#server-wampa-and-walker-scope).

### Scope npc-watched

**Detect a player watching an NPC** · `npc.watched`

ActorInFOV checks the reverse direction from detecting observers.

- **JK2SP** · applies · The SP ambush and surrender checks compare g_crosshairEntNum with the actor. These serve the watched condition using the sole player instead of iterating multiplayer clients. `game/AI_Jedi.cpp:Jedi_CheckAmbushPlayer`, `game/NPC_behavior.cpp:NPC_CheckSurrender`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · The SP ambush and surrender checks compare g_crosshairEntNum with the actor. These serve the watched condition using the sole player instead of iterating multiplayer clients. `game/AI_Jedi.cpp:Jedi_CheckAmbushPlayer`, `game/NPC_behavior.cpp:NPC_CheckSurrender`
- **JK3MP** · applies · NPC_utils.c NPC_SomeoneLookingAtMe. Check whether another actor is looking at this NPC. `game/NPC_utils.c:NPC_SomeoneLookingAtMe`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope npc-weapon-range

**Compare enemy range to weapon limits** · `npc.weapon-range`

AttackRanged checks shot execution separately from desired engagement distance.

- **JK2SP** · applies · NPC_combat.cpp IdealDistance. Evaluate weapon-specific ideal spacing and maximum enemy distance. `game/NPC_combat.cpp:IdealDistance`, `game/NPC_combat.cpp:NPC_EnemyTooFar`, `game/NPC_combat.cpp:NPC_MaxDistSquaredForWeapon`
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · NPC_combat.cpp IdealDistance. Evaluate weapon-specific ideal spacing and maximum enemy distance. `game/NPC_combat.cpp:IdealDistance`, `game/NPC_combat.cpp:NPC_EnemyTooFar`, `game/NPC_combat.cpp:NPC_MaxDistSquaredForWeapon`
- **JK3MP** · applies · NPC_combat.c IdealDistance. Evaluate weapon-specific ideal spacing and maximum enemy distance. `game/NPC_combat.c:IdealDistance`, `game/NPC_combat.c:NPC_EnemyTooFar`, `game/NPC_combat.c:NPC_MaxDistSquaredForWeapon`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

## Retail-first implementation review

Source comparison against `3f31f11e2`. Each block names the primary implementation under review. The linked scope lists the retail functions and variant exclusions. A primary owner does not establish a one-to-one binding for every helper. Runtime tests and unconfirmed axes remain separate.

### Implementation npc-anger-alert

[Spread hostility to nearby allies](#scope-npc-anger-alert)

- **JK2SP, JK3SP** · missing. SetEnemy runs anger_function and OnEnemyChange, but CombatSquad explicitly leaves joining allies unalerted. The interrogation-gated G_AngerAlert sight and sound broadcast on acquisition is absent.
- **JK3MP** · missing. G_SetEnemy queries G_TeamEnemy and G_AngerAlert. Group opt-out and the interrogation timer gate a 512/256 team alert, independent of player team membership. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-animal-herd

[Choose a herd leader for free animals](#scope-npc-animal-herd)

- **JK3SP** · partial · `src/game/jkx/jk3sp/vehicle/Animal.inl:jkxMount::AnimalUpdateLeader`. Unmounted AnimalDefault calls AnimalUpdateLeader, joining inside 800 units and retaining through 1000, then follows a shared trailing point (22410ad55). The retail global pack cap and full split logic differ. Bound through `npc.animal-herd.sp.candidate`.
  - Direct structure, adapted call tree. Raven d71d53e and OpenJK maintain pack leaders, following a reassigned leader up the chain. RunPrePhysics calls AnimalDefault when unoccupied (22410ad55). AnimalUpdateLeader scans living free animals within 800 and retains a prior leader through 1000, skipping scripted, ridden or already following candidates instead of maintaining the retail pack list.
  - `NPC_AnimalUpdateLeader → AnimalUpdateLeader / NPC_BSAnimal_Default → AnimalDefault`

### Implementation npc-animal-player-readiness

[Wait for player readiness before herd interaction](#scope-npc-animal-player-readiness)

- **JK3SP** · missing. NPC_BSAnimal_Default only seeds player threat after TEAM_ACTIVE and 100 ms. AnimalDefault uses reactive deadlines and locations without that spawn-age test for a player threat.

### Implementation npc-animation-events

[Bind and dispatch NPC animation events](#scope-npc-animation-events)

- **JK3SP** · partial · `npc.animation-events.sp.owner1` · `src/tools/q3converter/Q3Academy.cpp:HowlerAnimations`. Howler conversion binds selected sound events by frame. Generic NPC event tables, conflicts and non-sound events remain outside this import.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `npc.animation-events.sp.owner2` · `src/tools/q3converter/Q3Convert.cpp:ReadJK2AnimationSounds`. See [Outcast model sounds](#outcast-model-sounds) for the frame cue inventory and missing dependencies.
- **JK3MP** · missing. CG_TriggerAnimSounds feeds CG_PlayerAnimEvents separately for legs and torso before interpolation. No replicated NPC drives that client event stream. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-assassin-repel

[Repel actors inside an Assassin shield](#scope-npc-assassin-repel)

- **JK3SP** · missing. No assassin actor dispatch invokes a radius query and bubble shield repulsion. Force throw is independent.

### Implementation npc-attack-admission

[Admit an NPC shot](#scope-npc-attack-admission)

- **JK2SP, JK3SP** · partial · `npc.attack-admission.sp.owner1` · `src/game/jkx/ai/NPC_Weapon.cpp:jkxNPC::CheckAction_RangedAttack`. CheckActions invokes the ranged attack gate for armed followers. FOV and target conditions restrict shooting, without the full retail generic attack and hit-chance chain.
- **JK3MP** · missing. Raven NPC_AI_Default evaluates target distance and calls NPC_CheckCanAttack. NPC_combat assigns attackDebounceTime and weapon delays separately from MP player weapon cooldowns. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-attack-delay

[Set the next legal attack time](#scope-npc-attack-delay)

- **JK2SP, JK3SP** · partial · `npc.attack-delay.sp.owner1` · `src/game/jkx/ai/NPC_Weapon.cpp:jkxNPC::OnEnemyChange`. Enemy changes set a skill-dependent fire delay for supported ally weapons. This leaves other loadouts and independent shot debounce cases.
- **JK3MP** · missing. Raven NPC_AI_Default evaluates target distance and calls NPC_CheckCanAttack. NPC_combat assigns attackDebounceTime and weapon delays separately from MP player weapon cooldowns. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-attack-hold

[Keep attack input held](#scope-npc-attack-hold)

- **JK2SP, JK3SP** · missing. NPC_ExecuteBState extends attack input until timeout and clears it on range or target loss. CheckActions schedules weapon bursts or forced fire without this generic command hold.
- **JK3MP** · missing. The post-behavior command pass in NPC.c calls NPC_CheckAttackHold and NPC_KeepCurrentFacing. Player command replay has no NPC hold timer or desired-facing state. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-attack-roll

[Allow an NPC roll during attack](#scope-npc-attack-roll)

- **JK3SP** · missing. PM_WeaponLightsaber tests rank, skill, FOV, 32 vertical and 128 horizontal units for automatic roll-stab. JKX defines LS_ROLL_STAB but no NPC selection requests it from a forward roll.

### Implementation npc-beam-out

[Hide an actor after beam-out](#scope-npc-beam-out)

- **JK2SP, JK3SP** · missing. Event_CheckRemoval manages delayed script removal. It does not sequence BeamOut disappearance effects and cleanup.
- **JK3MP** · inactive. Raven d71d53e and OpenJK 260c59c2: BeamOut has no caller or registered event. Only BeamOut schedules Disappear. NPC_BSRemove independently schedules G_FreeEntity.

### Implementation npc-blocker-enemy

[Consider a movement blocker as an enemy](#scope-npc-blocker-enemy)

- **JK2SP** · open. AI_CheckEnemyCollision has no active caller or registration in the JK2SP game tree at 85f5846 or OpenJK. Resolve orphan scope before comparing live JKX behavior.
- **JK3MP** · open. AI_CheckEnemyCollision has no active caller or registration in the JK3MP game tree at d71d53e or OpenJK. Resolve orphan scope before comparing live JKX behavior.

### Implementation npc-boba-pain

[Handle Boba damage while fighting](#scope-npc-boba-pain)

- **JK3SP** · missing. NPC_Pain resets Boba_TacticsSelect on saber hits outside a flame attack or restores the flame pose during it. Stormtrooper pain changes stance but neither resets that deadline nor restores the torso hold.

### Implementation npc-boba-weapon

[Select Boba weapons and firing modes](#scope-npc-boba-weapon)

- **JK3SP** · partial · `src/game/jkx/jk3sp/ai/BobaFett.inl:jkxStormtrooper::BobaTacticsSelect`. BobaUpdate selects blaster, rocket, perch disruptor or flame tactics and queues attacks (c59f4003d). Full weapon-change and firing cadence remains unconfirmed. Bound through `npc.boba-weapon.sp.candidate`.
  - Mixed structure, adapted call tree. Raven d71d53e and OpenJK route visible shots through Boba_FireDecide and WeaponThink. State_Trooper calls BobaUpdate, which checks the 400-unit rocket floor and alternates blaster cadence. CheckAction_RangedAttack defers selected shots against a spawn ID and CheckActions sets the deadline after acceptance (2b66984a0). BobaTacticsSelect writes weapon_attack without Boba_ChangeWeapon's change sound. The codemp Jedi switch is separate.
  - `Boba_ChangeWeapon → BobaTacticsSelect / Boba_Fire → CheckAction_RangedAttack, CheckActions, BobaUpdate / Boba_FireDecide → BobaUpdate`
- **JK3MP** · missing. Boba_ChangeWeapon — The JK3SP specialist dispatch in AcademyBehavior is unavailable to server NPCs. No JK3MP replacement to select Boba weapons and firing modes.

### Implementation npc-bolt-range

[Measure range from skeletal attachment points](#scope-npc-bolt-range)

- **JK2SP, JK3SP** · partial · `npc.bolt-range.sp.owner1` · `src/game/jkx/ai/NPC_Weapon.cpp:jkxNPC::GetAttachedMuzzle`. Weapon attacks transform an attached muzzle for firing. This covers a bolt origin, not generic nearby-entity searches or all spot and range classes.
- **JK3MP** · missing. NPC_AI_Default evaluates CalcEntitySpot at SPOT_WEAPON. The isolated NPC_EnemyRangeFromBolt definition alone would not demonstrate use of the other live skeletal queries. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-civilian-default

[Select civilian idle or emergency behavior](#scope-npc-civilian-default)

- **JK3SP** · missing. No dedicated civilian default dispatch in AcademyBehavior. Fleeing as an unarmed combatant does not implement civilian idle and social choices.

### Implementation npc-confusion-speech

[Choose a confusion response sound](#scope-npc-confusion-speech)

- **JK2SP, JK3SP** · partial · `npc.confusion-speech.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::RespondToMindTrick`. Mind Trick checks speech ownership, can look toward the caster and queues character speech with a cooldown. Full class voice coverage remains unconfirmed.
- **JK3MP** · missing. w_force calls NPC_PlayConfusionSound on a traced NPC. Bot chat does not classify an affected NPC for confusion speech. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-corpse-removal

[Retire an NPC corpse](#scope-npc-corpse-removal)

- **JK2SP, JK3SP** · partial · `npc.corpse-removal.sp.owner1` · `src/game/ai/AI_States.cpp:idAI::State_Dead`. NPC death delegates to the SDK dead state which schedules sinking and removal by delay (9453fe45b). Retail corpse visibility, actor exceptions and padding differ.
- **JK3MP** · missing. NPC.c routes dead actors through DeadThink, body-removal delay and corpse cleanup. Player respawn is independent of NPC corpse visibility. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-creature-profile

[Choose creature spawner profiles](#scope-npc-creature-profile)

- **JK2SP** · missing. PrepareCampaignRunners recognizes Outcast droids and infantry, not the listed creature spawners. The separately converted Academy Howler cannot select these Outcast profiles.
- **JK3SP** · partial · `npc.creature-profile.sp.owner1` · `src/tools/q3converter/Q3Convert.cpp:ReadAcademyScenery`. ReadAcademyScenery recognizes NPC_Monster_Howler in Yavin import. Other creature aliases and variant flags are not generally resolved.
- **JK3MP** · missing. The Raven g_spawn table registers specialist NPC aliases with NPC_spawn initializers. Siege team starts and class definitions select players rather than instantiating those NPC profiles. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-cultist-profile

[Choose cultist and Reborn variants](#scope-npc-cultist-profile)

- **JK3SP** · partial · `npc.cultist-profile.sp.owner1` · `src/tools/q3converter/Q3Duelists.inl:DuelistDefinition`. Duelist import emits profile-specific cultist equipment and combat metadata. This does not resolve every runtime spawnflag or commando alias.
- **JK3MP** · missing. SP_NPC_Cultist — The JK3SP specialist dispatch in AcademyBehavior is unavailable to server NPCs. No JK3MP replacement to choose cultist and Reborn variants.

### Implementation npc-danger-response

[React to a dangerous stimulus](#scope-npc-danger-response)

- **JK2SP, JK3SP** · partial · `npc.danger-response.sp.owner1` · `src/game/jkx/ai/Stormtrooper.cpp:jkxStormtrooper::InvestigateEvent`. Stormtrooper investigations shorten their deadline on danger events. A separate generic owner filter and hazard-driven flee decision remains unverified.
- **JK3MP** · missing. NPC_AI_Grenadier calls NPC_CheckForDanger on alert results before fleeing. Bot hazard steering does not consume that NPC event. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-defend-ally

[Choose an ally to defend](#scope-npc-defend-ally)

- **JK2SP, JK3SP** · open. NPC_PickAlly belongs to a disabled greeting path, while NPC_CheckDefend rolls for self-protection in NPC_CheckCanAttack. Split the sources before claiming an active ally-defense decision.
- **JK3MP** · open. The NPC_PickAlly greeting in codemp/game/NPC.c is commented out. NPC_CheckDefend tests a self-duck. Separate these scopes before assessing any ally defense on the server.

### Implementation npc-direct-route

[Check direct travel and directional clearance](#scope-npc-direct-route)

- **JK2SP, JK3SP** · partial · `npc.direct-route.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::DirectNavGoalDestination`. Navigation checks direct goal clearance before fallback. Native hull tests supply obstruction, with retail goal exceptions and waypoint checks still incomplete.
- **JK3MP** · missing. NPC_move requests NAV_MoveToGoal, handles ladder and obstruction commands, and uses goal hull checks including FlyingCreature. Converted bot trails (419d842d5) drive a different player movement path. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-distribute-attack

[Spread attackers among enemies](#scope-npc-distribute-attack)

- **JK2SP** · open. AI_DistributeAttack has no active caller or registration in the JK2SP game tree at 85f5846 or OpenJK. Resolve orphan scope before comparing live JKX behavior.
- **JK3SP** · open. AI_DistributeAttack has no active caller or registration in the JK3SP game tree at d71d53e or OpenJK. Resolve orphan scope before comparing live JKX behavior.
- **JK3MP** · open. AI_DistributeAttack has no active caller or registration in the JK3MP game tree at d71d53e or OpenJK. Resolve orphan scope before comparing live JKX behavior.

### Implementation npc-droid-profile

[Resolve mechanical spawn aliases](#scope-npc-droid-profile)

- **JK2SP** · partial · `src/tools/q3converter/Q3Convert.cpp:PrepareCampaignRunners`. Campaign conversion selects probe, interrogator, sentry and Gonk spawners under authored restrictions. Mark and Remote families are not covered. Bound through `npc.droid-profile.sp.candidate`.
  - Mixed structure, different call tree. Kejim import validates specific actor identities and media before appending the Gonk, Interrogator, Probe and Sentry runners (e1441733f, 8a9354174, bf00c8484). The other seven registered aliases have no corresponding general spawner in these branches.
  - `SP_NPC_Droid_Gonk → PrepareCampaignRunners [if ( gonk )] / SP_NPC_Droid_Interrogator → PrepareCampaignRunners [if ( interrogator )] / SP_NPC_Droid_Mark1 → no equivalent identified / SP_NPC_Droid_Mark2 → no equivalent identified / SP_NPC_Droid_Probe → PrepareCampaignRunners [if ( probeDroid )] / SP_NPC_Droid_Protocol → no equivalent identified / SP_NPC_Droid_R2D2 → no equivalent identified / SP_NPC_Droid_R5D2 → no equivalent identified / SP_NPC_Droid_Remote → no equivalent identified / SP_NPC_Droid_Seeker → no equivalent identified / SP_NPC_Droid_Sentry → PrepareCampaignRunners [if ( sentry )]`
- **JK3SP** · partial · `npc.droid-profile.sp.owner1` · `src/game/jkx/sp/ai/Seeker.cpp:jkxSeeker::Use`. Cmd_UseSeeker_f dispatches jkxSeeker::Use, which spawns academy_seeker when clearance allows (e09a8af62). This replaces the SP_NPC_Droid_Seeker item route only, not general droid alias mapping.
- **JK3MP** · missing. SP_NPC_Droid_Gonk — Arena import has no corresponding mechanical NPC controller to resolve mechanical spawn aliases. Deployable sentry and seeker items use separate entities.

### Implementation npc-droid-speech

[Choose mechanical chatter by droid class](#scope-npc-droid-speech)

- **JK3MP** · missing. G_DroidSounds — Arena import has no corresponding mechanical NPC controller to choose mechanical chatter by droid class. Deployable sentry and seeker items use separate entities.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `npc.droid-speech.sp.owner1` · `src/game/jkx/ai/GroundDroid.cpp:jkxGroundDroid::ThinkNPC`. Ground droid patrol can emit snd_chatter on its timed movement branch for Mouse and Gonk. R2 and R5 class-specific cue selection is absent.
- **JK3SP** · missing. NPC_BSDroid_Default reaches Droid_Patrol and its patrolNoise sound choice. Q3Convert emits the Kejim mouse and Gonk. The JK2-only spawner (a92bf58ce) and ground damage helper provide no Academy patrol chatter.

### Implementation npc-enemy-search

[Find and validate an enemy candidate](#scope-npc-enemy-search)

- **JK2SP, JK3SP** · partial · `npc.enemy-search.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::CheckForEnemy`. Independent marine allies scan visible enemies with scripted and ignored-target exclusions. Other actors fall back to inherited selection. Retail per-class ordering remains incomplete.
- **JK3MP** · missing. NPC_AI_Default checks and assigns enemies via NPC_CheckEnemy and G_SetEnemy. Bot target scans lack the NPC behavior and group side effects. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-face-order

[Execute an explicit face order](#scope-npc-face-order)

- **JK2SP** · open. NPC_BSFace has no active caller or registration in the JK2SP game tree at 85f5846 or OpenJK. Resolve orphan scope before comparing live JKX behavior.
- **JK3SP** · open. NPC_BSFace has no active caller or registration in the JK3SP game tree at d71d53e or OpenJK. Resolve orphan scope before comparing live JKX behavior.
- **JK3MP** · open. NPC_BSFace has no active caller or registration in the JK3MP game tree at d71d53e or OpenJK. Resolve orphan scope before comparing live JKX behavior.

### Implementation npc-facing

[Turn toward a world point or actor](#scope-npc-facing)

- **JK2SP, JK3SP** · partial · `npc.facing.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::DirectionalTurnToward`. Movement adjusts facing for lateral combat movement and retreat while retaining a distinct path yaw. Other face-position directives and pitch handling remain separate.
- **JK3MP** · missing. The post-behavior command pass in NPC.c calls NPC_CheckAttackHold and NPC_KeepCurrentFacing. Player command replay has no NPC hold timer or desired-facing state. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-flee-voice

[Play a Jawa flee line](#scope-npc-flee-voice)

- **JK3SP** · missing. No Jawa-specific flight speech scheduler accompanies UpdateFleeOrder.

### Implementation npc-flight-classification

[Treat gravity-free actors as flying](#scope-npc-flight-classification)

- **JK3MP** · missing. NPC_move requests NAV_MoveToGoal, handles ladder and obstruction commands, and uses goal hull checks including FlyingCreature. Converted bot trails (419d842d5) drive a different player movement path. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

Additional variants reviewed against `2909bd671`

- **JK2SP, JK3SP** · partial · `npc.flight-classification.sp.owner1` · `src/game/ai/AI.cpp:idAI::WakeUp`. WakeUp selects MOVETYPE_FLY from the flying spawn flag. This supplies flight identity to native movement but does not reevaluate nonpositive custom gravity as FlyingCreature does.

### Implementation npc-flying-sentry-use

[Activate a flying sentry by use](#scope-npc-flying-sentry-use)

- **JK2SP, JK3SP** · missing. The flying sentry phase machine responds to threats. No sentry_use handler combines the use script, shield removal and power-up animation.
- **JK3MP** · missing. sentry_use — Arena import has no corresponding mechanical NPC controller to activate a flying sentry by use. Deployable sentry and seeker items use separate entities.

### Implementation npc-follow-route

[Follow the active route to a goal](#scope-npc-follow-route)

**Short walk links, 2026-12-19.** Q4 chooses the route. When it ends a steering request at the start of a walk link no longer than one step, [GetMovePos](../../src/game/ai/AI_Move.cpp "idAI::GetMovePos") now directs an unscripted companion following its leader to the link exit. A sloping seam can put the entry point in a third area. Script orders, longer links and ledge traversal retain their existing rules.

Vulkan regression on the staged Release module `ed72421c6ecc`. On Yavin1b, keep Jaden stationary at (1010.78, -2588.69, 184.18) with Rosh following from the rocks near (1202, -2752, 202). Before the change the route alternated between areas 8139 and 8158 every 64 ms for 12 seconds instead of entering 8148. Replaying the same save reached 127.3 units of separation by the first one-second sample and held inside the 128-unit radius. On Kejim Post, `kejim_npc_runtime.py --escort` passed approach, wait, reassignment and ravine safety. Jan resumed following for 194.3 units.

- **JK2SP** · partial · `npc.follow-route.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::StartFallbackMove`. Blocked direct movement can fall back to a native route goal. Retail macro navigation, blocker recovery and movement flags remain incompletely matched.
- **JK3MP** · missing. NPC_move requests NAV_MoveToGoal, handles ladder and obstruction commands, and uses goal hull checks including FlyingCreature. Converted bot trails (419d842d5) drive a different player movement path. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

Additional variants reviewed against `2909bd671`

- **JK3SP** · partial · `npc.follow-route.sp.owner2` · `src/game/jkx/ai/NPC.cpp:jkxNPC::StartFallbackMove`. Blocked direct movement can fall back to a native goal. Macro route flags and blocker recovery do not have a full NPC_MoveToGoal correspondence.

### Implementation npc-galak-dying

[Sequence fatal Galak explosions](#scope-npc-galak-dying)

- **JK2SP** · missing. Galak Mech updates shields and hull health but lacks the distinct staged dying explosions in its autonomous loop.
- **JK3MP** · missing. GM_CreateExplosion — No server Galak Mech dispatch to sequence fatal Galak explosions. The SP shield controller cannot supply the MP attack or lifecycle event.

### Implementation npc-galak-gloat

[Switch Galak face and pose after victory](#scope-npc-galak-gloat)

- **JK2SP** · missing. Galak Mech updates shields and hull health but lacks the distinct post-kill gloat in its autonomous loop.
- **JK3MP** · missing. GM_StartGloat — No server Galak Mech dispatch to switch Galak face and pose after victory. The SP shield controller cannot supply the MP attack or lifecycle event.

### Implementation npc-galak-laser

[Begin Galak laser fire](#scope-npc-galak-laser)

- **JK2SP** · missing. Galak Mech updates shields and hull health but lacks the distinct timed laser startup in its autonomous loop.
- **JK3MP** · missing. NPC_GM_StartLaser — No server Galak Mech dispatch to begin Galak laser fire. The SP shield controller cannot supply the MP attack or lifecycle event.

### Implementation npc-galak-movement

[Choose Galak patrol and advance](#scope-npc-galak-movement)

- **JK2SP** · missing. Galak Mech updates shields and hull health but lacks the distinct combat movement and hold arbitration in its autonomous loop.
- **JK3MP** · missing. GM_CheckFireState — No server Galak Mech dispatch to choose Galak patrol and advance. The SP shield controller cannot supply the MP attack or lifecycle event.

### Implementation npc-goal-stack

[Set or clear temporary NPC goals](#scope-npc-goal-stack)

- **JK2SP, JK3SP** · partial · `npc.goal-stack.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::UpdateWeaponGoal`. State_DefaultCombat and State_Trooper can install and clear a temporary pickup goal through UpdateWeaponGoal. They avoid replacing owned routes rather than stack and restore lastGoalEntity generically.
- **JK3MP** · missing. NPC_ClearGoal is called by NPC_goal.c to restore a visible, in-use lastGoalEntity or clear it. A bot waypoint is not that actor goal stack. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-grenadier-patrol

[Scan during grenadier patrol](#scope-npc-grenadier-patrol)

- **JK2SP** · missing. Raven 85f5846 and OpenJK NPC_RunBehavior route hostile thermal and melee users through NPC_BehaviorSet_Grenadier. jkxStormtrooper::State_Trooper gates specialist ranged logic on JK3SP (8ac43df1b), bypassing Outcast grenadier decisions.
- **JK3SP** · partial · `npc.grenadier-patrol.sp.owner1` · `src/game/jkx/ai/Stormtrooper.cpp:jkxStormtrooper::CheckForEnemy`. Converted academy_gran uses jkxStormtrooper. State_Trooper calls CheckForEnemy before specialized attacks, sharing stealth scan and alert handling. Separate grenadier patrol reset and timing rules are incomplete.
- **JK3MP** · missing. NPC_BSGrenadier_Patrol — The JK3SP specialist dispatch in AcademyBehavior is unavailable to server NPCs. No JK3MP replacement to scan during grenadier patrol.

### Implementation npc-grenadier-pursuit

[Pursue, retreat or hold as a grenadier](#scope-npc-grenadier-pursuit)

- **JK2SP** · missing. Raven 85f5846 and OpenJK NPC_RunBehavior route hostile thermal and melee users through NPC_BehaviorSet_Grenadier. jkxStormtrooper::State_Trooper gates specialist ranged logic on JK3SP (8ac43df1b), bypassing Outcast grenadier decisions.
- **JK3SP** · partial · `npc.grenadier-pursuit.sp.owner1` · `src/game/jkx/ai/Stormtrooper.cpp:jkxStormtrooper::RangedAttackJK3`. Academy ranged arbitration checks thermal firing safety and blocked shots. Independent grenadier hunt and move-state deadlines remain unconfirmed.
- **JK3MP** · missing. Grenadier_CheckMoveState — The JK3SP specialist dispatch in AcademyBehavior is unavailable to server NPCs. No JK3MP replacement to pursue, retreat or hold as a grenadier.

### Implementation npc-grenadier-reaction

[React to grenadier pain or confusion](#scope-npc-grenadier-reaction)

- **JK2SP** · open. NPC_Grenadier_Pain and its confusion callback have no active caller or registration in the JK2SP game tree at 85f5846 or OpenJK. Resolve orphan scope before comparing live JKX behavior.
- **JK3SP** · open. NPC_Grenadier_Pain and its confusion callback have no active caller or registration in the JK3SP game tree at d71d53e or OpenJK. Resolve orphan scope before comparing live JKX behavior.
- **JK3MP** · open. NPC_Grenadier_Pain and its confusion callback have no active caller or registration in the JK3MP game tree at d71d53e or OpenJK. Resolve orphan scope before comparing live JKX behavior.

### Implementation npc-group-contact

[Refresh squad contact timestamps](#scope-npc-group-contact)

- **JK2SP, JK3SP** · partial · `npc.group-contact.sp.owner1` · `src/game/jkx/ai/Squad.cpp:jkxNPC::Commander`. Commander records squad contact time and position. The weapon path updates lastClearShotTime independently. Outcast suppressive decisions consume this deadline, Academy reuse is narrower.
- **JK3MP** · missing. NPC_AI_Utils sorts a group by route cost and assigns closest buddies. NPC_AI_Stormtrooper tracks clear shots and sightings for scout movement. Player bot team routes do not update NPC groups. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-howler-patrol

[Check for enemies during Howler patrol](#scope-npc-howler-patrol)

- **JK2SP** · missing. Outcast campaign dispatch has no dedicated Howler idle patrol equivalent. The Yavin Howler is Academy content.
- **JK3SP** · partial · `npc.howler-patrol.sp.owner1` · `src/game/jkx/sp/ai/Howler.cpp:jkxHowler::State_Howler`. State_Howler handles idle movement and enemy checks outside an attack. All retail investigation and patrol branch conditions remain unverified.
- **JK3MP** · missing. NPC_RunBehavior routes CLASS_HOWLER through NPC_BehaviorSet_Howler and NPC_PainFunc registers the Howler reaction. The timed five-damage attack and ten-damage pain gate are absent from this variant. JKX only emits academy_howler for campaign play (c08ed9b3c). JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-hunt-and-kill

[Continue a hunt after target loss](#scope-npc-hunt-and-kill)

- **JK2SP, JK3SP** · partial · `npc.hunt-and-kill.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::UpdateWaypointOrder`. Waypoint orders continue a temporary search and select a title-specific return behavior. The full hunt after losing a visible target is not established.
- **JK3MP** · missing. NPC_LostEnemyDecideChase actively starts a last-waypoint search when a hunt loses its goal enemy. The apparent NPC_BSHuntAndKill call in the rush example is commented out. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-investigation-scan

[Scan around the investigation point](#scope-npc-investigation-scan)

- **JK2SP, JK3SP** · partial · `npc.investigation-scan.sp.owner1` · `src/game/jkx/ai/Stormtrooper.cpp:jkxStormtrooper::Investigate`. Investigate divides the look phase into quarters for alternating center and side yaw offsets. Full transition and interruption timing is unverified.
- **JK3MP** · missing. NPC_BSSleep is dispatched from NPC.c. The trooper controller separately calls NPC_ST_SleepShuffle and ST_LookAround to manage sleeping and investigating actors. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-ladder

[Traverse ladders under AI commands](#scope-npc-ladder)

- **JK2SP, JK3SP** · missing. NPC route movement has no ladder contact branch to replace horizontal input with ascent or airborne descent. AI ladder queries concern the target, and Physics_Player is separate.
- **JK3MP** · missing. NPC_move requests NAV_MoveToGoal, handles ladder and obstruction commands, and uses goal hull checks including FlyingCreature. Converted bot trails (419d842d5) drive a different player movement path. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-loadout-precache

[Prepare NPC weapon dependencies](#scope-npc-loadout-precache)

- **JK2SP** · partial · `npc.loadout-precache.sp.owner1` · `src/game/Game_local.cpp:idGameLocal::CacheDictionaryMedia`. SpawnMapEntities precaches def_ references, including converted Jan and trooper def_attack_e11 entries (9453fe45b). This omits the broader team and spawnflag weapon mask.
- **JK3SP** · missing. NPC_PrecacheByClassName selects weapons by NPC team and flags. Academy profiles supply weapon_attack strings, which the SDK def_ lookup does not expand into a weapon set or Jawa-specific preload.
- **JK3MP** · missing. NPC_PrecacheWeapons registers items from NPC_WeaponsForTeam, then NPC_spawn calls ChangeWeapon for the selected weapon. Player class inventory is a separate consumer. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-mark1-corpse-fire

[Fire Mark I weapons during death](#scope-npc-mark1-corpse-fire)

- **JK2SP, JK3SP** · missing. No Mark I actor dispatch owns postmortem blaster and rocket fire. Existing droid or Howler behavior is distinct.
- **JK3MP** · missing. Mark1Dead_FireBlaster — Arena import has no corresponding mechanical NPC controller to fire Mark I weapons during death. Deployable sentry and seeker items use separate entities.

### Implementation npc-mark1-fire

[Execute Mark I blaster or rocket fire](#scope-npc-mark1-fire)

- **JK2SP, JK3SP** · missing. No Mark I actor dispatch owns live blaster and rocket arbitration. Existing droid or Howler behavior is distinct.
- **JK3MP** · missing. Mark1_BlasterAttack — Arena import has no corresponding mechanical NPC controller to execute Mark I blaster or rocket fire. Deployable sentry and seeker items use separate entities.

### Implementation npc-mark1-patrol

[Move or patrol as Mark I](#scope-npc-mark1-patrol)

- **JK2SP, JK3SP** · missing. No Mark I actor dispatch owns hunting and patrol. Existing droid or Howler behavior is distinct.
- **JK3MP** · missing. Mark1_Hunt — Arena import has no corresponding mechanical NPC controller to move or patrol as Mark I. Deployable sentry and seeker items use separate entities.

### Implementation npc-mark2-components

[Destroy Mark II components](#scope-npc-mark2-components)

- **JK2SP, JK3SP** · missing. No Mark II actor dispatch owns location-based component destruction. Existing droid or Howler behavior is distinct.
- **JK3MP** · missing. NPC_Mark2_Pain — Arena import has no corresponding mechanical NPC controller to destroy Mark II components. Deployable sentry and seeker items use separate entities.

### Implementation npc-mark2-fire

[Execute Mark II blaster bursts](#scope-npc-mark2-fire)

- **JK2SP, JK3SP** · missing. No Mark II actor dispatch owns timed blaster attack. Existing droid or Howler behavior is distinct.
- **JK3MP** · missing. Mark2_BlasterAttack — Arena import has no corresponding mechanical NPC controller to execute Mark II blaster bursts. Deployable sentry and seeker items use separate entities.

### Implementation npc-mark2-patrol

[Move or patrol as Mark II](#scope-npc-mark2-patrol)

- **JK2SP, JK3SP** · missing. No Mark II actor dispatch owns hunting and patrol. Existing droid or Howler behavior is distinct.
- **JK3MP** · missing. Mark2_Hunt — Arena import has no corresponding mechanical NPC controller to move or patrol as Mark II. Deployable sentry and seeker items use separate entities.

### Implementation npc-mine-monster-contact

[Apply Mine Monster strike damage](#scope-npc-mine-monster-contact)

- **JK2SP, JK3SP** · missing. No Mine Monster actor dispatch owns contact damage check. Existing droid or Howler behavior is distinct.
- **JK3MP** · missing. MineMonster_TryDamage — No Mine Monster spawn and behavior set to apply Mine Monster strike damage on the server.

### Implementation npc-mine-monster-pain

[React to Mine Monster damage](#scope-npc-mine-monster-pain)

- **JK2SP, JK3SP** · missing. No Mine Monster actor dispatch owns pain response. Existing droid or Howler behavior is distinct.
- **JK3MP** · missing. NPC_MineMonster_Pain — No Mine Monster spawn and behavior set to react to Mine Monster damage on the server.

### Implementation npc-mine-monster-patrol

[Patrol before a Mine Monster ambush](#scope-npc-mine-monster-patrol)

- **JK2SP, JK3SP** · missing. No Mine Monster actor dispatch owns patrol and movement. Existing droid or Howler behavior is distinct.
- **JK3MP** · missing. MineMonster_Idle — No Mine Monster spawn and behavior set to patrol before a Mine Monster ambush on the server.

### Implementation npc-model-overrides

[Change NPC bone angles or model surfaces](#scope-npc-model-overrides)

- **JK3MP** · missing. Vehicle damage and mechanical NPC pain call NPC_SetSurfaceOnOff and NPC_SetBoneAngles. Arena import supplies neither the associated vehicle path nor the mechanical actor damage controller.

Additional variants reviewed against `2909bd671`

- **JK3SP** · missing. NPC_PainFunc binds CLASS_R2D2 and CLASS_R5D2 to NPC_Droid_Pain. GroundDroid::Damage handles electrical reactions (9c8197c12), with no astromech head surfaces or R2D2_PartsMove rig bound.
- **JK2SP** · missing. NPC_PainFunc binds CLASS_R2D2 and CLASS_R5D2 to NPC_Droid_Pain. GroundDroid::Damage handles electrical reactions (9c8197c12), with no astromech head surfaces or R2D2_PartsMove rig bound.

### Implementation npc-move-intent

[Convert goal steering to movement intent](#scope-npc-move-intent)

- **JK2SP, JK3SP** · partial · `npc.move-intent.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::DirectionalTurnToward`. Native movement supplies a travel heading and JKX selects lateral or retreat facing. This covers directional intent without reproducing the last user-command move structure.
- **JK3MP** · missing. NPC_move requests NAV_MoveToGoal, handles ladder and obstruction commands, and uses goal hull checks including FlyingCreature. Converted bot trails (419d842d5) drive a different player movement path. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-nav-graph

[Build waypoint connectivity](#scope-npc-nav-graph)

- **JK2SP** · partial · `npc.nav-graph.sp.owner1` · `src/game/jkx/ai/Waypoints.cpp:waypointGraph_t::ReadGraph`. Outcast search opens converted waypoint data and populates edges and ranks. Live retail waypoint storage and regeneration are not reproduced.
- **JK3SP** · partial · `npc.nav-graph.sp.owner2` · `src/game/ai/AI_Move.cpp:idAI::SetAAS`. Academy search uses the AAS selected at actor setup. Native graph lifetime covers path queries, not the retail designer waypoint registration.
- **JK3MP** · missing. SP_waypoint and NAV_CheckCalcPaths build a server NPC waypoint graph. Arena conversion imports .wnt bot routes, not the NPC waypoint and path calculation callbacks.

### Implementation npc-nav-regions

[Resolve air and island regions](#scope-npc-nav-regions)

- **JK3SP** · open. GetAirRegion and GetIslandRegion have no active caller or registration in the JK3SP game tree at d71d53e or OpenJK. Resolve orphan scope before comparing live JKX behavior.

### Implementation npc-nav-storage

[Read and persist navigation data](#scope-npc-nav-storage)

- **JK2SP** · partial · `npc.nav-storage.sp.owner1` · `src/game/jkx/ai/Waypoints.cpp:waypointGraph_t::ReadGraph`. The Outcast search path reads WPG2 waypoint data. Binary CNavigator writeback and retail cache validation differ.
- **JK3SP** · partial · `npc.nav-storage.sp.owner2` · `src/game/ai/AI_Move.cpp:idAI::SetAAS`. Campaign AI selects native navigation data on spawn. AAS supplies baked graph access, without retail CNavigator serialization.

Additional variants reviewed against `2909bd671`

- **JK3MP** · missing. G_InitGame loads navigation by checksum and links combat points. G_RunFrame checks failed edges under g_allowNPC. BotRoute (419d842d5) reads .wnt trails, with no server NPC graph loader, cost recovery or combat-point bootstrap.

### Implementation npc-nav-teleport

[Teleport to an authored navigation point](#scope-npc-nav-teleport)

- **JK3SP** · missing. Svcmd_Nav_f exposes teleport by node name or number as a cheat. SysCmds registers teleport to a game entity, without navigation-node lookup. This is a developer command gap.

### Implementation npc-navigation-bootstrap

[Link combat points during graph initialization](#scope-npc-navigation-bootstrap)

- **JK3SP** · partial · `npc.navigation-bootstrap.sp.owner1` · `src/game/jkx/ai/Squad.cpp:jkxNPC::RouteToFreePoint`. EvaluateCombatPoint calls RouteToFreePoint to resolve a free point to a reachable area and test routing on demand. G_ConnectNavs also persists links at graph load.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `npc.navigation-bootstrap.sp.owner2` · `src/game/jkx/ai/Squad.cpp:jkxNPC::RouteToFreePoint`. EvaluateCombatPoint resolves a free point and tests its AAS route on demand. Retail InitGame also connects and persists navigation links.
- **JK3MP** · missing. G_InitGame loads navigation by checksum and links combat points. G_RunFrame checks failed edges under g_allowNPC. BotRoute (419d842d5) reads .wnt trails, with no server NPC graph loader, cost recovery or combat-point bootstrap.

### Implementation npc-navigation-jump

[Choose and recover a navigation jump](#scope-npc-navigation-jump)

- **JK3SP** · partial · `src/game/jkx/jk3sp/ai/RocketTrooper.inl:jkxStormtrooper::CheckJetJump`. Rocket movement checks jump permission, ground, chase and cooldown before attempting a jet jump. Generic NPC backup, animation and jump recovery remain wider. Bound through `npc.navigation-jump.sp.candidate`.
  - Mixed structure, different call tree. CheckJetJump serves RocketTrooperJK3 and BobaUpdate (d54677cdc, 2b66984a0). It checks ground, flags, roll, knockdown and deadlines before PredictTrajectory, then plays takeoff only for rockets. Raven and OpenJK also select class poses, back away and retry, start jet flight for both classes and face the goal while airborne. Neither the Outcast nor codemp Jedi chase timer supplies this general SP loop.
  - `NPC_CanTryJump → CheckJetJump / NPC_JumpAnimation → no equivalent identified / NPC_JumpBackingUp → no equivalent identified / NPC_JumpSound → CheckJetJump / NPC_Jumping → no equivalent identified`

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `npc.navigation-jump.sp.owner1` · `src/game/jkx/ai/Jedi.cpp:jkxJedi::TryJumpChase`. Combat and leader pursuit call TryJumpChase for a goal or blocked destination, then Jumping maintains the airborne chase. Full retail landing and retry gates remain unverified.
- **JK3MP** · missing. Jedi_TryJump is called for combat and navigation goals. Commanded player jumps never run the server Jedi_Jumping continuation. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-nearest-node

[Choose a nearby reachable waypoint](#scope-npc-nearest-node)

- **JK2SP** · partial · `npc.nearest-node.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::SearchNode`. Search orders use nearest waypoint with previous-node context for Outcast. This covers actor searches, not all point and target filters.
- **JK3SP** · partial · `npc.nearest-node.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::SearchNode`. Academy search chooses the reachable area under the actor and rejects an invalid result. Retail node distance and prior-node filters differ.
- **JK3MP** · missing. ST_Commander requests route costs and the trooper planner queries NAV_FindClosestWaypointForEnt for the enemy. Imported bot nodes lack the server NPC route consumer. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-node-proximity

[Check whether navigation nodes are adjacent or reached](#scope-npc-node-proximity)

- **JK3SP** · partial · `npc.node-proximity.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::SearchNeighbor`. Wander and escape examine adjacent AAS reaches filtered by travel flags. This does not reproduce retail same-region and safe-radius predicates.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `npc.node-proximity.sp.owner2` · `src/game/jkx/ai/NPC.cpp:jkxNPC::SearchNeighbor`. Wander and escape test adjacent AAS reaches filtered by travel flags. This covers proximity in local routing without the complete NAVNEW same-region and safe-radius test.
- **JK3MP** · missing. NPC_move requests NAV_MoveToGoal, handles ladder and obstruction commands, and uses goal hull checks including FlyingCreature. Converted bot trails (419d842d5) drive a different player movement path. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-pain-voice

[Suppress pain audio while another voice owns the actor](#scope-npc-pain-voice)

- **JK2SP, JK3SP** · partial · `npc.pain-voice.sp.owner1` · `src/game/Actor.cpp:idActor::PlayPainSound`. idAI::ReactToHit reaches the inherited pain sound selection via idActor::Pain (9453fe45b, extracted in 0e2a30eb1). It keys voice on hit size, not remaining health with pending-voice and impact-death suppression.
- **JK3MP** · missing. NPC_reactions.c invokes NPC_SetPainEvent. OpenJK also calls it from Galak Mech pain. Player damage audio does not consult the actor's active voice task. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-patrol-order

[Follow explicit patrol and run orders](#scope-npc-patrol-order)

- **JK2SP, JK3SP** · missing. Retail NPC_BSST_Attack can fall back to NPC_BSPatrol for allies. State_Trooper hands allies to State_DefaultCombat. Explicit BS_MOVE and BS_RUN orders have no equivalent common behavior dispatch.
- **JK3MP** · missing. The standalone NPC_BSMove and NPC_BSRun bodies are uncalled. NPC_AI_Stormtrooper does invoke NPC_BSPatrol for a player-side trooper without an enemy, including the vigilance deadline. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-point-shoot

[Execute a point-and-shoot order](#scope-npc-point-shoot)

- **JK2SP** · open. NPC_BSPointShoot and NPC_BSShoot have no active caller or registration in the JK2SP game tree at 85f5846 or OpenJK. Resolve orphan scope before comparing live JKX behavior.
- **JK3SP** · open. NPC_BSPointShoot and NPC_BSShoot have no active caller or registration in the JK3SP game tree at d71d53e or OpenJK. Resolve orphan scope before comparing live JKX behavior.
- **JK3MP** · open. NPC_BSPointShoot and NPC_BSShoot have no active caller or registration in the JK3MP game tree at d71d53e or OpenJK. Resolve orphan scope before comparing live JKX behavior.

### Implementation npc-probe-idle

[Idle the Imperial Probe](#scope-npc-probe-idle)

- **JK2SP** · partial · `npc.probe-idle.sp.owner1` · `src/game/jkx/ai/ImperialProbe.cpp:jkxImperialProbe::ThinkNPC`. ThinkNPC handles unengaged scans, chatter and movement under UsesProbeBehavior. Exact idle transitions remain unverified. See af0b273db.
- **JK3SP** · missing. NPC_BSImperialProbe_Default directs airborne probe decisions after NPC spawn setup. jkxImperialProbe::Spawn removes MP and non-JK2 actors before skill or movement setup (a92bf58ce), excluding the Academy probe path.
- **JK3MP** · missing. ImperialProbe_Idle — Arena import has no corresponding mechanical NPC controller to idle the Imperial Probe. Deployable sentry and seeker items use separate entities.

### Implementation npc-probe-ranged

[Choose between Probe fire and pursuit](#scope-npc-probe-ranged)

- **JK2SP** · partial · `npc.probe-ranged.sp.owner1` · `src/game/jkx/ai/ImperialProbe.cpp:jkxImperialProbe::ThinkNPC`. ThinkNPC hunts or queues a blaster attack under visibility and delay gates. Full range and dodge behavior is unconfirmed. See af0b273db.
- **JK3SP** · missing. NPC_BSImperialProbe_Default directs airborne probe decisions after NPC spawn setup. jkxImperialProbe::Spawn removes MP and non-JK2 actors before skill or movement setup (a92bf58ce), excluding the Academy probe path.
- **JK3MP** · missing. ImperialProbe_Ranged — Arena import has no corresponding mechanical NPC controller to choose between Probe fire and pursuit. Deployable sentry and seeker items use separate entities.

### Implementation npc-profile-parse

[Parse NPC class, movement and rank defaults](#scope-npc-profile-parse)

- **JK2SP** · partial · `npc.profile-parse.sp.owner1` · `src/tools/q3converter/Q3Convert.cpp:ReadTrooperRank`. Trooper and officer conversion reads authored rank from selected NPC profiles. It does not import the full movement and stats vocabulary.
- **JK3SP** · partial · `npc.profile-parse.sp.owner2` · `src/tools/q3converter/Q3Duelists.inl:ReadActorProfile`. Academy duelist and vehicle conversion reads keyed profiles from NPC files. Coverage of generic class fields and runtime overrides remains incomplete.
- **JK3MP** · missing. Raven NPC_spawn parses NPC_type, applies NPC_DefaultScriptFlags, schedules NPC_ShySpawn and checks telefrag risk. Spawn completion sets gravity and binds NPC_TouchFunc. Class inventory does not execute NPC setup. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-rancor-attack

[Choose a Rancor combat action](#scope-npc-rancor-attack)

- **JK3SP** · missing. No autonomous Rancor NPC path invokes attack arbitration. Creature threat filtering and Howler attacks do not own this decision.
- **JK3MP** · missing. Rancor_Attack — ReadAcademyScenery does not bind Korriban’s Rancor spawner. No Rancor controller to choose a Rancor combat action in Siege.

### Implementation npc-rancor-breakable

[Select a breakable as a Rancor target](#scope-npc-rancor-breakable)

- **JK3SP** · missing. No autonomous Rancor NPC path invokes breakable targeting. Creature threat filtering and Howler attacks do not own this decision.

### Implementation npc-rancor-contact

[Apply Rancor contact during attack animations](#scope-npc-rancor-contact)

- **JK3SP** · missing. No autonomous Rancor NPC path invokes bite, swipe and smash animation contacts. Creature threat filtering and Howler attacks do not own this decision.
- **JK3MP** · missing. Rancor_Bite — ReadAcademyScenery does not bind Korriban’s Rancor spawner. No Rancor controller to apply Rancor contact during attack animations in Siege.

### Implementation npc-rancor-pain

[Interrupt Rancor behavior on pain](#scope-npc-rancor-pain)

- **JK3SP** · missing. No autonomous Rancor NPC path invokes hit response. Creature threat filtering and Howler attacks do not own this decision.
- **JK3MP** · missing. NPC_Rancor_Pain — ReadAcademyScenery does not bind Korriban’s Rancor spawner. No Rancor controller to interrupt Rancor behavior on pain in Siege.

### Implementation npc-rancor-pursuit

[Move and patrol as a Rancor](#scope-npc-rancor-pursuit)

- **JK3SP** · missing. No autonomous Rancor NPC path invokes movement and patrol. Creature threat filtering and Howler attacks do not own this decision.
- **JK3MP** · missing. Rancor_Idle — ReadAcademyScenery does not bind Korriban’s Rancor spawner. No Rancor controller to move and patrol as a Rancor in Siege.

### Implementation npc-rancor-roar

[Gate the Rancor roar](#scope-npc-rancor-roar)

- **JK3SP** · missing. No autonomous Rancor NPC path invokes roar cooldown. Creature threat filtering and Howler attacks do not own this decision.
- **JK3MP** · missing. Rancor_CheckRoar — ReadAcademyScenery does not bind Korriban’s Rancor spawner. No Rancor controller to gate the Rancor roar in Siege.

### Implementation npc-random-appearance

[Select randomized NPC appearance](#scope-npc-random-appearance)

- **JK2SP** · missing. NPC_ParseParms explicitly recognizes random and assembles head, torso and legs. Kejim import uses fixed profiles. The cinematic spawn_variants lookup selects Academy cast instead.
- **JK3MP** · open. NPC_ParseParms comments out NPC_BuildRandom in d71d53e codemp/game/NPC_stats.c and OpenJK. No other live caller found. Settle the disabled source scope before scoring.

### Implementation npc-reaction-time

[Calculate an NPC reaction delay](#scope-npc-reaction-time)

- **JK2SP** · open. NPC_ReactionTime has no active caller or registration in the JK2SP game tree at 85f5846 or OpenJK. Resolve orphan scope before comparing live JKX behavior.
- **JK3SP** · open. NPC_ReactionTime has no active caller or registration in the JK3SP game tree at d71d53e or OpenJK. Resolve orphan scope before comparing live JKX behavior.
- **JK3MP** · open. NPC_ReactionTime has no active caller or registration in the JK3MP game tree at d71d53e or OpenJK. Resolve orphan scope before comparing live JKX behavior.

### Implementation npc-reactive-gaze

[Maintain a temporary look target](#scope-npc-reactive-gaze)

- **JK2SP, JK3SP** · partial · `npc.reactive-gaze.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::RespondToMindTrick`. Confusion can request a temporary look at the caster. Unrelated gaze priorities and release conditions are not fully traced.
- **JK3MP** · missing. NPC_TempLookTarget participates in server gaze maintenance. Bot aiming does not own an expiring NPC look target. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-reconsider-player

[Reconsider a closer player](#scope-npc-reconsider-player)

- **JK2SP, JK3SP** · missing. NPC_FindEnemy can replace a live NPC target with a closer player in view. Stormtrooper CheckForEnemy returns immediately for a live enemy and SDK checks also retain targets unless forced. No equivalent distance override.

### Implementation npc-remote-pain

[React to Remote damage](#scope-npc-remote-pain)

- **JK2SP, JK3SP** · missing. The flying Imperial Probe is separate. No Remote-specific pain and recovery handler is dispatched.
- **JK3MP** · missing. NPC_Remote_Pain — Arena import has no corresponding mechanical NPC controller to react to Remote damage. Deployable sentry and seeker items use separate entities.

### Implementation npc-remote-patrol

[Patrol and hunt as a Remote](#scope-npc-remote-patrol)

- **JK2SP, JK3SP** · missing. No Remote patrol, hover and hunt controller. Flying sentry and Imperial Probe decisions are separate.
- **JK3MP** · missing. Remote_Hunt — Arena import has no corresponding mechanical NPC controller to patrol and hunt as a Remote. Deployable sentry and seeker items use separate entities.

### Implementation npc-rocket-fire

[Select airborne rocket trooper fire](#scope-npc-rocket-fire)

- **JK3SP** · partial · `npc.rocket-fire.sp.owner1` · `src/game/jkx/ai/Stormtrooper.cpp:jkxStormtrooper::CheckAction_RangedAttack`. Ranged attack admission evaluates homing and rocket fire delay before scheduling the weapon. Other aerial attack paths and accuracy gates remain unverified.

### Implementation npc-rocket-flight-control

[Steer a flying rocket trooper](#scope-npc-rocket-flight-control)

- **JK3SP** · partial · `src/game/jkx/jk3sp/ai/RocketTrooper.inl:jkxStormtrooper::AdjustFlySpeed`. AdjustFlySpeed steers rocket flight and uses height correction. Complete friction, strafe and obstacle sequencing remains unverified. Bound through `npc.rocket-flight-control.sp.candidate`.
  - Mixed structure, adapted call tree. RocketTrooperJK3 routes unseen pursuit to MoveToEnemy. AdjustFlySpeed uses Q4 goal-speed damping instead of fixed horizontal decay, then samples height, strafe and backoff every 100 ms (61b4a1e7f, 35bea9992). The regular and opponent-relative strafe delays start at 1000 and 2500 ms like OpenJK 260c59c2. Raven d71d53e starts them at 1500 and 3500 ms.
  - `RT_Flying_ApplyFriction → AdjustFlySpeed / RT_Flying_Hunt → RocketTrooperJK3, AdjustFlySpeed, RocketBackoffDelay / RT_Flying_MaintainHeight → AdjustFlySpeed, RocketMaintainHeight / RT_Flying_Strafe → AdjustFlySpeed`

### Implementation npc-route-cost

[Compute route costs and alternate paths](#scope-npc-route-cost)

- **JK2SP** · partial · `npc.route-cost.sp.owner1` · `src/game/jkx/ai/Waypoints.cpp:WaypointPathCost`. NearestWaypoint ranks candidates by authored graph cost. Not all path caching and blocked-edge decisions are established.
- **JK3SP** · partial · `npc.route-cost.sp.owner2` · `src/game/ai/AI_Move.cpp:idAI::PathToGoal`. Movement asks the native area router for a path. Costs and reachabilities are AAS-specific, without complete equivalence to Academy edge penalties.

Additional variants reviewed against `2909bd671`

- **JK3MP** · missing. ST_Commander requests route costs and the trooper planner queries NAV_FindClosestWaypointForEnt for the enemy. Imported bot nodes lack the server NPC route consumer. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-route-size

[Match navigation edge clearance to actor size](#scope-npc-route-size)

- **JK3SP** · partial · `npc.route-size.sp.owner1` · `src/game/ai/AI_Move.cpp:idAI::SetAAS`. AI setup selects a navigation mesh by hull compatibility. This covers movement clearance at actor granularity, not every retail per-edge size class.

### Implementation npc-saber-droid-patrol

[Position a saber droid before attacking](#scope-npc-saber-droid-patrol)

- **JK3SP** · missing. No mechanical saber droid patrol dispatch. Organic Jedi idle and saber decisions do not own droid movement.

### Implementation npc-saber-droid-power

[Derive saber droid blade power from animation](#scope-npc-saber-droid-power)

- **JK3SP** · missing. No saber droid attack animation to power-level selector. Ordinary saber style damage is separate.

### Implementation npc-sand-emergence

[Displace nearby actors during emergence](#scope-npc-sand-emergence)

- **JK3SP** · missing. No buried sand creature actor enters emergence or displaces nearby bodies at that event.

### Implementation npc-sand-pain

[Apply Sand Creature pain reactions](#scope-npc-sand-pain)

- **JK3SP** · missing. No sand creature controller receives pain to interrupt or alter the underground attack cycle.

### Implementation npc-seeker-pain

[Interrupt Seeker behavior on pain](#scope-npc-seeker-pain)

- **JK2SP** · missing. NPC_PainFunc registers painF_NPC_Seeker_Pain for CLASS_SEEKER in Outcast. jkxSeeker::Use requires JK3SP (95aef4d58) and no Outcast entity wires the fatal gravity check or evasive response.
- **JK3SP** · missing. jkxSeeker::Spawn sets takedamage on an idEntity. It has no NPC pain override to test custom gravity, apply fatal falling damage or evade after a hit.
- **JK3MP** · missing. NPC_Seeker_Pain — Arena import has no corresponding mechanical NPC controller to interrupt Seeker behavior on pain. Deployable sentry and seeker items use separate entities.

### Implementation npc-sentry-pursuit

[Steer or patrol as a flying sentry](#scope-npc-sentry-pursuit)

- **JK2SP** · partial · `npc.sentry-pursuit.sp.owner1` · `src/game/ai/AI_Move.cpp:idAI::FlyMove`. The sentry definition enables flying. ThinkNPC runs native AI whose FlyMove steers and adjusts altitude (9453fe45b). Retail patrol and sentry-specific pursuit decisions remain incomplete.
- **JK3SP** · missing. Academy dispatches NPC_BSSentry_Default to the flying sentry. jkxSentry::Spawn removes non-JK2 actors (a92bf58ce). The deployable inventory sentry cannot supply airborne pursuit.
- **JK3MP** · missing. NPC_Sentry_Patrol — Arena import has no corresponding mechanical NPC controller to steer or patrol as a flying sentry. Deployable sentry and seeker items use separate entities.

### Implementation npc-server-saber-toggle

[Switch a server NPC saber on](#scope-npc-server-saber-toggle)

- **JK3MP** · missing. G_ForceSaberOn — Event_SetActor rejects multiplayer. No server actor-script path can switch a server NPC saber on.

Additional variants reviewed against `2909bd671`

- **JK2SP, JK3SP** · partial · `npc.server-saber-toggle.sp.owner1` · `src/game/jkx/ai/Jedi.cpp:jkxJedi::ThinkNPC`. ThinkNPC requests IgniteBlade on a live enemy subject to script, Grip, taunt and water gates. This later tactical check differs from immediate G_SetEnemy activation.

### Implementation npc-server-wampa-combat

[Retain or replace a Wampa opponent](#scope-npc-server-wampa-combat)

- **JK3MP** · missing. NPC_BSWampa_Default — No Wampa spawner or server Wampa class to retain or replace a Wampa opponent. Howler combat does not implement these attacks or state changes.

Additional variants reviewed against `2909bd671`

- **JK3SP** · missing. No Wampa actor dispatch or NPC_BSWampa_Default infighting and retarget loop was found. Existing Howler behavior does not implement Wampa decisions.

### Implementation npc-sleep-shuffle

[Shuffle a sleeping stormtrooper](#scope-npc-sleep-shuffle)

- **JK2SP, JK3SP** · partial · `npc.sleep-shuffle.sp.owner1` · `src/game/jkx/ai/Stormtrooper.cpp:jkxStormtrooper::CheckForEnemy`. The trooper sleep path cycles stir, sight check and wait actions before rescanning. Complete animation and timing equivalence is unverified.
- **JK3MP** · missing. NPC_BSSleep is dispatched from NPC.c. The trooper controller separately calls NPC_ST_SleepShuffle and ST_LookAround to manage sleeping and investigating actors. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-sleep-wake

[Wake an NPC in response to stimuli](#scope-npc-sleep-wake)

- **JK2SP, JK3SP** · partial · `npc.sleep-wake.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::State_WaitOrder`. Wait-order handling polls minor sight alerts during bs_sleep and can invoke the awake script. Full wake exclusions remain unconfirmed.
- **JK3MP** · missing. NPC_BSSleep is dispatched from NPC.c. The trooper controller separately calls NPC_ST_SleepShuffle and ST_LookAround to manage sleeping and investigating actors. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-sniper-obstruction

[Respond to an obstructed sniper shot](#scope-npc-sniper-obstruction)

- **JK2SP** · missing. Raven 85f5846 and OpenJK route WP_DISRUPTOR with SCF_ALT_FIRE to NPC_BehaviorSet_Sniper. JKX restricts ResolveBlockedShotJK3 and specialist dispatch to Academy (8ac43df1b), leaving Outcast sniper patrol and relocation absent.
- **JK3SP** · partial · `npc.sniper-obstruction.sp.owner1` · `src/game/jkx/ai/Stormtrooper.cpp:jkxStormtrooper::ResolveBlockedShotJK3`. RangedAttackJK3 consults obstruction handling and selects a new combat point for blocked shots. Full sniper delay and hold precedence remains unverified.
- **JK3MP** · missing. Sniper_CheckFireState — The JK3SP specialist dispatch in AcademyBehavior is unavailable to server NPCs. No JK3MP replacement to respond to an obstructed sniper shot.

### Implementation npc-sniper-patrol

[Scan during sniper patrol](#scope-npc-sniper-patrol)

- **JK2SP** · missing. Raven 85f5846 and OpenJK route WP_DISRUPTOR with SCF_ALT_FIRE to NPC_BehaviorSet_Sniper. JKX restricts ResolveBlockedShotJK3 and specialist dispatch to Academy (8ac43df1b), leaving Outcast sniper patrol and relocation absent.
- **JK3SP** · partial · `npc.sniper-patrol.sp.owner1` · `src/game/jkx/ai/Stormtrooper.cpp:jkxStormtrooper::CheckForEnemy`. Converted academy_saboteursniper uses jkxStormtrooper. State_Trooper calls CheckForEnemy before specialized attacks, sharing stealth scan and alert handling. Separate sniper patrol reset and timing rules are incomplete.
- **JK3MP** · missing. NPC_BSSniper_Patrol — The JK3SP specialist dispatch in AcademyBehavior is unavailable to server NPCs. No JK3MP replacement to scan during sniper patrol.

### Implementation npc-sniper-reaction

[React to sniper pain or confusion](#scope-npc-sniper-reaction)

- **JK2SP** · open. NPC_Sniper_Pain and its confusion callback have no active caller or registration in the JK2SP game tree at 85f5846 or OpenJK. Resolve orphan scope before comparing live JKX behavior.
- **JK3SP** · open. NPC_Sniper_Pain and its confusion callback have no active caller or registration in the JK3SP game tree at d71d53e or OpenJK. Resolve orphan scope before comparing live JKX behavior.
- **JK3MP** · open. NPC_Sniper_Pain and its confusion callback have no active caller or registration in the JK3MP game tree at d71d53e or OpenJK. Resolve orphan scope before comparing live JKX behavior.

### Implementation npc-solid-recovery

[Recover an NPC embedded in solid geometry](#scope-npc-solid-recovery)

- **JK2SP** · open. NPC_CheckInSolid has no active caller or registration in the JK2SP game tree at 85f5846 or OpenJK. Resolve orphan scope before comparing live JKX behavior.
- **JK3SP** · open. NPC_CheckInSolid has no active caller or registration in the JK3SP game tree at d71d53e or OpenJK. Resolve orphan scope before comparing live JKX behavior.
- **JK3MP** · open. NPC_CheckInSolid has no active caller or registration in the JK3MP game tree at d71d53e or OpenJK. Resolve orphan scope before comparing live JKX behavior.

### Implementation npc-spawn-effects

[Initialize NPC gravity on arrival](#scope-npc-spawn-effects)

- **JK2SP, JK3SP** · partial · `npc.spawn-effects.sp.owner1` · `src/game/ai/AI.cpp:idAI::Spawn`. SDK spawn initializes the NPC physics gravity vector from gravityDir and g_gravity. Special gravity restoration and actor exceptions remain unverified.
- **JK3MP** · missing. Raven NPC_spawn parses NPC_type, applies NPC_DefaultScriptFlags, schedules NPC_ShySpawn and checks telefrag risk. Spawn completion sets gravity and binds NPC_TouchFunc. Class inventory does not execute NPC setup. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-spawn-flags

[Set class-specific default behavior flags](#scope-npc-spawn-flags)

- **JK2SP, JK3SP** · partial · `npc.spawn-flags.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::RangedChaseEnabled`. Default infantry chase is enabled unless no_enemy_chase is set, and sight scans default on. The class-specific G_ClassSetDontFlee exception table is not supplied by these common flag defaults.
- **JK3MP** · missing. Raven NPC_spawn parses NPC_type, applies NPC_DefaultScriptFlags, schedules NPC_ShySpawn and checks telefrag risk. Spawn completion sets gravity and binds NPC_TouchFunc. Class inventory does not execute NPC setup. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-spawn-safety

[Defer unsafe or visible spawns](#scope-npc-spawn-safety)

- **JK2SP, JK3SP** · missing. CinematicSpawner checks skill and activation then calls SpawnEntityDef without distance, visibility or occupied-hull retries. No SHY gate or timed NPC_SafeSpawn equivalent.
- **JK3MP** · missing. Raven NPC_spawn parses NPC_type, applies NPC_DefaultScriptFlags, schedules NPC_ShySpawn and checks telefrag risk. Spawn completion sets gravity and binds NPC_TouchFunc. Class inventory does not execute NPC setup. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-spotlight

[Detect opponents in a spotlight](#scope-npc-spotlight)

- **JK3SP** · missing. No Academy cone spotlight sweep or corresponding NPC_CheckEnemiesInSpotlight acquisition in the stormtrooper scan.

### Implementation npc-squad-order

[Order squad members and choose buddies](#scope-npc-squad-order)

- **JK2SP, JK3SP** · missing. CombatSquad appends eligible members and picks a commander by rank. Combat-point routing computes individual costs, without sorting the roster by cost or assigning closestBuddy.
- **JK3MP** · missing. NPC_AI_Utils sorts a group by route cost and assigns closest buddies. NPC_AI_Stormtrooper tracks clear shots and sightings for scout movement. Player bot team routes do not update NPC groups. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-stand-guard

[Hold guard or idle with no active pursuit](#scope-npc-stand-guard)

- **JK2SP, JK3SP** · partial · `npc.stand-guard.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::StandGuardWithoutLeader`. A follower without a leader can switch to guard, scan for visible enemies and hold position. Other default and idle state branches remain wider.
- **JK3MP** · missing. Guard and idle are invoked by NPC behavior sets. NPC_BSSearch enters NPC_BSRunAndShoot on acquisition and tracks via NPC_StandTrackAndShoot. The standalone NPC_BSStandAndShoot helper lacks an active call. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-start-weapons

[Set initial weapons by team and class](#scope-npc-start-weapons)

- **JK2SP** · partial · `src/tools/q3converter/Q3Convert.cpp:PrepareCampaignRunners`. Kejim conversion selects armed actor definitions for a subset of authored aliases. Retail team and spawnflag loadout assignment remains incomplete. Bound through `npc.start-weapons.sp.candidate`.
  - Split structure, different call tree. Monitor and death-donor branches select actor definitions (989ae71e7, 654019771). The exporters bind E-11 equipment for guards and security officers and the pistol for default Imperials. They do not compute a general team and flag weapon mask or register every selected item at runtime.
  - `NPC_SetWeapons → ExportJK2ShuttleGuards, ExportJK2BaseSecurity, ExportJK2DefaultImperial / NPC_WeaponsForTeam → PrepareCampaignRunners [if ( monitorGuard )], PrepareCampaignRunners [if ( deathDonor != NULL )]`
- **JK3SP** · partial · `npc.start-weapons.sp.owner1` · `src/tools/q3converter/Q3Duelists.inl:DuelistDefinition`. Duelist import sets combat equipment from selected profiles. Default loadouts for all teams and runtime spawn overrides are outside that path.
- **JK3MP** · missing. NPC_PrecacheWeapons registers items from NPC_WeaponsForTeam, then NPC_spawn calls ChangeWeapon for the selected weapon. Player class inventory is a separate consumer. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-steering

[Combine local steering and formation movement](#scope-npc-steering)

- **JK3SP** · partial · `src/game/jkx/jk3sp/vehicle/Animal.inl:jkxMount::AnimalDefault`. AnimalDefault combines leader seek, local separation, threat reactions and fallback AAS steering (22410ad55). This covers pack movement, not the full STEER actor context or all specialist forces. Bound through `npc.steering.sp.candidate`.
  - Mixed structure, different call tree. Raven d71d53e and OpenJK wrap animal commands in STEER activation and deactivation. AnimalDefault (22410ad55, d7b1f6448) directly combines a cached leader point, speed-scaled seek, separation, flight from threats and stopping. Distant following uses WalkPathToGoal and local clearance checks. No generic steering context, cohesion or blocked-duration equivalence is established. SelectLeader is distinct from pack membership.
  - `ClearActor → no equivalent identified / GetActor → no equivalent identified / Activate → no equivalent identified / Active → no equivalent identified / Blocked@1 → no equivalent identified / Blocked@2 → no equivalent identified / Cohesion → no equivalent identified / DeActivate → no equivalent identified / Evade → no equivalent identified / Flee → AnimalDefault / FollowLeader → AnimalFollowPoint, AnimalDefault / GoTo@1 → no equivalent identified / GoTo@2 → no equivalent identified / HasBeenBlockedFor → no equivalent identified / MatchSpeed → no equivalent identified / Path → AnimalDefault / Persue@1 → no equivalent identified / Persue@2 → no equivalent identified / Reached@1 → no equivalent identified / Reached@2 → no equivalent identified / Reached@3 → no equivalent identified / Seek → AnimalDefault / SelectLeader → no equivalent identified / Separation → AnimalSeparation / Stop → AnimalDefault / SetActor → no equivalent identified`

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `npc.steering.sp.owner1` · `src/game/ai/AI_Move.cpp:idAI::CheckObstacleAvoidance`. Native AI movement calls CheckObstacleAvoidance on its seek position and redirects around blockers. Retail NPC_GetMoveDirection alternate-route steering and retry choices remain unverified.
- **JK3MP** · missing. NPC_move requests NAV_MoveToGoal, handles ladder and obstruction commands, and uses goal hull checks including FlyingCreature. Converted bot trails (419d842d5) drive a different player movement path. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-switch-weapon

[Switch an NPC to an owned weapon](#scope-npc-switch-weapon)

- **JK2SP, JK3SP** · partial · `npc.switch-weapon.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::EquipBlaster`. Weapon recovery can re-equip a blaster through the existing presentation path. Complete reset of burst, hold and ammo state for every weapon switch remains unverified.
- **JK3MP** · missing. NPC_PrecacheWeapons registers items from NPC_WeaponsForTeam, then NPC_spawn calls ChangeWeapon for the selected weapon. Player class inventory is a separate consumer. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-team-contact

[Check whether a teammate has hostile contact](#scope-npc-team-contact)

- **JK2SP, JK3SP** · missing. SetEnemy runs first-contact callbacks per actor. CombatSquad groups by matching target and does not check if any living teammate already has a hostile target as G_TeamEnemy does.
- **JK3MP** · missing. G_SetEnemy queries G_TeamEnemy and G_AngerAlert. Group opt-out and the interrogation timer gate a 512/256 team alert, independent of player team membership. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-team-strength

[Count team strength](#scope-npc-team-strength)

- **JK2SP** · open. SetTeamNumbers has no active caller or registration in the JK2SP game tree at 85f5846 or OpenJK. Resolve orphan scope before comparing live JKX behavior.
- **JK3SP** · open. SetTeamNumbers has no active caller or registration in the JK3SP game tree at d71d53e or OpenJK. Resolve orphan scope before comparing live JKX behavior.
- **JK3MP** · open. SetTeamNumbers has no active caller or registration in the JK3MP game tree at d71d53e or OpenJK. Resolve orphan scope before comparing live JKX behavior.

### Implementation npc-touch-response

[Bind the NPC touch handler](#scope-npc-touch-response)

- **JK2SP, JK3SP** · implemented · `npc.touch-response.sp.owner1` · `src/game/ai/AI_events.cpp:idAI::Event_Touch`. NPC_Begin binds NPC_TouchFunc. The inherited EV_Touch registration forwards contacts to OnTouch (9453fe45b), with actor-specific overrides including MouseDroid. This covers binding only.
- **JK3MP** · missing. Raven NPC_spawn parses NPC_type, applies NPC_DefaultScriptFlags, schedules NPC_ShySpawn and checks telefrag risk. Spawn completion sets gravity and binds NPC_TouchFunc. Class inventory does not execute NPC setup. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-track-shoot

[Track a target while advancing or firing in place](#scope-npc-track-shoot)

- **JK2SP, JK3SP** · partial · `npc.track-shoot.sp.owner1` · `src/game/jkx/ai/Squad.cpp:jkxNPC::UpdateInfantryCombat`. Trooper combat uses movement and held-position decisions while tracking an opponent and selecting fire. Full scripted stand-and-shoot and run orders remain unconfirmed.
- **JK3MP** · missing. Guard and idle are invoked by NPC behavior sets. NPC_BSSearch enters NPC_BSRunAndShoot on acquisition and tracks via NPC_StandTrackAndShoot. The standalone NPC_BSStandAndShoot helper lacks an active call. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-troop-engage

[Choose a hazard troop attack formation](#scope-npc-troop-engage)

- **JK3SP** · partial · `src/game/jkx/jk3sp/ai/Troop.inl:jkxStormtrooper::TrooperThinkJK3`. State_Trooper dispatches TrooperThinkJK3. Groups by common opponent and uses recent leader visibility to decide engagement and flanking. Cover sufficiency differs. Bound through `npc.troop-engage.sp.candidate`.
  - Mixed structure, adapted call tree. State_Trooper dispatches TrooperThinkJK3 for eligible no-groups infantry (369209724). It checks the leader's last sighting against 2000 ms and sends slots four and up to TroopFlank (366215d0a). Raven and OpenJK Update also choose surround when out of formation because SufficientCoverNearby always fails, then regroup, search or advance after target loss. JKX lacks these persistent transitions.
  - `Update → TrooperThinkJK3, TroopFlank / SufficientCoverNearby → no equivalent identified`

### Implementation npc-troop-kneel

[Kneel to clear a formation firing lane](#scope-npc-troop-kneel)

- **JK3SP** · partial · `src/game/jkx/jk3sp/ai/Troop.inl:jkxStormtrooper::TrooperThinkJK3`. State_Trooper dispatches TrooperThinkJK3. Checks the muzzle line and requests a buddy kneel to clear fire. Retail pose duration and all recovery gates remain unverified. Bound through `npc.troop-kneel.sp.candidate`.
  - Mixed structure, adapted call tree. TrooperThinkJK3 asks HasRifleShot for a blocker and requests an eligible stationary ally to crouch. TroopPosture holds the last kneeling frame and movement clears the order (369209724). Raven and OpenJK trace to the troop's stored visible spot and identify kneeling through the leg transition or flag. JKX uses the individual enemy and troopKneel, so stale sight and interrupted posture can differ.
  - `Trooper_CanHitTarget → HasRifleShot, TrooperThinkJK3 / Trooper_KneelDown → TroopCanKneel, TrooperThinkJK3, TroopPosture / Trooper_Kneeling → TrooperThinkJK3, TroopPosture / Trooper_StandUp → TrooperThinkJK3, TroopPosture`

### Implementation npc-troop-smack

[Strike a nearby attacker away](#scope-npc-troop-smack)

- **JK3SP** · partial · `src/game/jkx/jk3sp/ai/Troop.inl:jkxStormtrooper::UpdateReaction`. TrooperThinkJK3 schedules a smack against a spawn ID. Reaction checks a living matching target before applying the hit. Complete interrupt paths remain unconfirmed. Bound through `npc.troop-smack.sp.candidate`.
  - Split structure, adapted call tree. TrooperThinkJK3 selects BOTH_MELEE1 inside 40 units after a failed shot and arms contact at one quarter of the animation. ThinkNPC runs UpdateReaction every eligible tick and samples a 200-strength shove inside 100 units at 100 ms intervals (fb5e7df58). Raven and OpenJK check the leg clip and current troop target. JKX requires both channels and the original enemy spawn ID, so a replacement target cannot inherit the shove.
  - `Trooper_SmackAway → TrooperSmackAway, TrooperThinkJK3, StartReaction / Trooper_UpdateSmackAway → UpdateReaction`

### Implementation npc-troop-spacing

[Check troop spacing before advance](#scope-npc-troop-spacing)

- **JK3SP** · partial · `src/game/jkx/jk3sp/ai/Troop.inl:jkxStormtrooper::TrooperThinkJK3`. State_Trooper dispatches TrooperThinkJK3. Orders members into rows and sides with flank placement for later slots (366215d0a). Full separation and formation tests are unconfirmed. Bound through `npc.troop-spacing.sp.candidate`.
  - Mixed structure, adapted call tree. TrooperThinkJK3 uses 75-unit rows and the leader distance bound (count / 2 + 2) times 75 for flank readiness (369209724, 366215d0a). Raven and OpenJK also consult TooCloseToTroopMember and flee a preceding ally within half spacing before treating arrival as valid. MoveTo and the ten-unit position test lack that veto.
  - `FormSpacingFwd → TrooperThinkJK3, TroopRow / TooCloseToTroopMember → no equivalent identified / TroopInFormation → TrooperThinkJK3`

### Implementation npc-troop-target

[Select and remember a troop target](#scope-npc-troop-target)

- **JK3SP** · partial · `src/game/jkx/jk3sp/ai/Troop.inl:jkxStormtrooper::TrooperThinkJK3`. State_Trooper dispatches TrooperThinkJK3. Uses the group head and shared enemy to track recent visibility. Independent target registration and visited-position scans are incomplete. Bound through `npc.troop-target.sp.candidate`.
  - Mixed structure, different call tree. TrooperThinkJK3 groups actors already sharing GetEnemy and reads head lastKnownPosition and lastVisibleTime for orders and fire (369209724). Raven and OpenJK instead scan from member zero, register visual or audible targets, retain a visible head spot and mark the last known position visited. No group-level speed and lit-saber noise test, visitation latch or independent acquisition runs here.
  - `RegisterTarget → no equivalent identified / ScanForTarget → no equivalent identified / TargetLastKnownPositionVisited → no equivalent identified / TargetNoiseLevel → no equivalent identified / TargetVisablePosition → TrooperThinkJK3 / TargetVisibility → no equivalent identified / TimeSinceSeenTarget → TrooperThinkJK3, TroopCanFire / TrackingTarget → TrooperThinkJK3`

### Implementation npc-trooper-aggression

[Adjust stormtrooper aggression](#scope-npc-trooper-aggression)

- **JK2SP, JK3SP** · missing. Trooper morale and under-fire state do not implement ST_AggressionAdjust with distinct friendly and hostile clamps.
- **JK3MP** · missing. NPC_PainFunc registers NPC_ST_Pain. NPC_AI_Utils updates aggression and marks members for cover. NPC_BSST_Attack manages pursuit and retreat separately from bot strafing. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-trooper-cover

[Mark an infantry actor under fire](#scope-npc-trooper-cover)

- **JK2SP, JK3SP** · partial · `npc.trooper-cover.sp.owner1` · `src/game/jkx/ai/Squad.cpp:jkxNPC::AssignManeuver`. Under-fire state from trooper pain influences combat-point flags and reassignment. Exact cover marking and propagation are incomplete.
- **JK3MP** · missing. NPC_PainFunc registers NPC_ST_Pain. NPC_AI_Utils updates aggression and marks members for cover. NPC_BSST_Attack manages pursuit and retreat separately from bot strafing. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-trooper-pain

[Interrupt infantry posture on pain](#scope-npc-trooper-pain)

- **JK2SP, JK3SP** · implemented · `npc.trooper-pain.sp.owner1` · `src/game/jkx/ai/Stormtrooper.cpp:jkxStormtrooper::Pain`. Trooper pain marks under fire, clears duck and hide, holds stand for two seconds, invokes base pain and requests pushed speech for living zero-damage hits.
- **JK3MP** · missing. NPC_PainFunc registers NPC_ST_Pain. NPC_AI_Utils updates aggression and marks members for cover. NPC_BSST_Attack manages pursuit and retreat separately from bot strafing. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-trooper-profile

[Resolve specialist infantry spawn aliases](#scope-npc-trooper-profile)

- **JK2SP** · partial · `src/tools/q3converter/Q3Convert.cpp:PrepareCampaignRunners`. Kejim conversion recognizes authored Stormtrooper and Imperial entities and maps selected flags. Swamp and other specialist aliases remain outside this path. Bound through `npc.trooper-profile.sp.candidate`.
  - Mixed structure, different call tree. The guard conversion (989ae71e7) checks the source identity and expected flags before selecting an actor definition. The monitor officer is NPC_Imperial. It cannot stand in for SP_NPC_StormtrooperOfficer, the randomized standard pair or the swamp variants.
  - `SP_NPC_Stormtrooper → PrepareCampaignRunners [if ( monitorGuard )], PrepareCampaignRunners [if ( deathDonor != NULL )] / SP_NPC_StormtrooperOfficer → no equivalent identified / SP_NPC_SwampTrooper → no equivalent identified`
- **JK3SP** · partial · `npc.trooper-profile.sp.owner1` · `src/tools/q3converter/Q3Convert.cpp:ReadAcademyScenery`. Academy scenery import accepts NPC_Stormtrooper in the Yavin path. This is narrower than complete officer, swamp and specialist alias dispatch.
- **JK3MP** · missing. The Raven g_spawn table registers specialist NPC aliases with NPC_spawn initializers. Siege team starts and class definitions select players rather than instantiating those NPC profiles. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-trooper-pursuit

[Approach, track or hold against an enemy](#scope-npc-trooper-pursuit)

- **JK2SP, JK3SP** · partial · `npc.trooper-pursuit.sp.owner1` · `src/game/jkx/ai/Squad.cpp:jkxNPC::UpdateInfantryCombat`. Infantry combat can hold position or pursue an unseen enemy as a scout. Full tracking and movement-state ordering is not established.
- **JK3MP** · missing. NPC_PainFunc registers NPC_ST_Pain. NPC_AI_Utils updates aggression and marks members for cover. NPC_BSST_Attack manages pursuit and retreat separately from bot strafing. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-trooper-withdrawal

[Start an infantry withdrawal](#scope-npc-trooper-withdrawal)

- **JK2SP, JK3SP** · partial · `npc.trooper-withdrawal.sp.owner1` · `src/game/jkx/ai/Squad.cpp:jkxNPC::MoveToRetreatPoint`. Retreat searches cover in passes using visibility and point constraints. Retail flee triggers and duration selection remain incompletely matched.
- **JK3MP** · missing. NPC_PainFunc registers NPC_ST_Pain. NPC_AI_Utils updates aggression and marks members for cover. NPC_BSST_Attack manages pursuit and retreat separately from bot strafing. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-turret-enemy

[Identify the controller of a hostile turret](#scope-npc-turret-enemy)

- **JK3SP** · missing. G_CheckControlledTurretEnemy redirects a turret target to its valid operator. SDK AI instead promotes a mounted opponent to the vehicle during enemy maintenance. Emplaced control has no inverse handoff.

Additional variants reviewed against `2909bd671`

- **JK2SP** · implemented · `npc.turret-enemy.sp.owner1` · `src/game/jkx/ai/Jedi.cpp:jkxJedi::ThinkNPC`. Outside script control ThinkNPC clears a depleted portable sentry and selects its living, hostile, targetable owner when permitted, preserving the PAS activator handoff.
- **JK3MP** · missing. Jedi_Attack explicitly switches from a depleted PAS to a valid turret activator. Mounted player control is independent of this enemy handoff. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-tusken-patrol

[Patrol and close distance as a Tusken](#scope-npc-tusken-patrol)

- **JK3SP** · partial · `npc.tusken-patrol.sp.owner1` · `src/game/jkx/ai/Stormtrooper.cpp:jkxStormtrooper::TuskenAttackJK3`. Tusken melee and ranged choices can request pursuit or hold while armed. Pre-contact patrol decisions remain unverified.

### Implementation npc-tusken-reaction

[Respond to Tusken pain, confusion or taunt opportunities](#scope-npc-tusken-reaction)

- **JK3SP** · missing. Shared trooper pain and confusion do not add Tusken-specific taunting or pain speech rules.

### Implementation npc-use-response

CL1 traced `jkxNPC::Respond` to `ResponseCue` in `common/ai/UseResponse.h` (dabaff27bb). Both campaigns and Academy MP use the speaker-specific random sequence. Academy campaign Jawa chatter excludes the arena. Arena droids play chatter directly while other replies use the server voice event. Preserve the override and debounce gates when moving this helper. The historical spawn finding below predates this path.

[Respond to direct player use](#scope-npc-use-response)

- **JK2SP, JK3SP** · partial · `npc.use-response.sp.owner1` · `src/game/ai/AI.cpp:idAI::Activate`. Actor activation dispatches actor_use_function and returns before ordinary activation. Default character responses outside scripted uses remain incomplete.
- **JK3MP** · missing. NPC_spawn assigns NPC_Use. NPC_UseResponse may dispatch NPC_Respond, independently of target activation by a player. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

### Implementation npc-visibility

[Measure view cone, sight range and obstruction](#scope-npc-visibility)

2026-12-18 Yavin1b. The scene step and standalone sight-grid export use the native BSP reader. The staged STG1 grid has 163 × 213 × 23 cells and 2,808 palette entries. This restores directed illumination as input to perception. It does not verify each visibility threshold.

- **JK2SP, JK3SP** · partial · `npc.visibility.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::NearestVisibleEnemy`. Enemy scanning combines area visibility and sight checks. Full multi-spot, visibility-rating and FOV helper coverage remains unverified.
- **JK3MP** · missing. NPC senses use FOV and LOS. NPC_AI_Jedi also queries NPC_SomeoneLookingAtMe when concealed. MP player PVS replication does not make these AI decisions. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

Additional variants reviewed against `2909bd671`

- **JK2MP** · partial · `npc.visibility.mp.owner1` · `src/game/jkx/mp/ai/BotCombat.cpp:jkxBotCombat::ScanForEnemies`. The bot tick calls ScanForEnemies for a distance and view or hearing check, with Mind Trick filtering. Native visible aim points differ from the single OrgVisible segment.

### Implementation npc-walker-component-pain

[Choose a walker pain sound before the NPC pain callback](#scope-npc-walker-component-pain)

- **JK3MP** · missing. G_ATSTCheckPain — Q3Map excludes MP from the walker import. No autonomous server AT-ST controller can choose a walker pain sound before the NPC pain callback.

### Implementation npc-walker-pursuit

[Choose AT-ST idle, patrol or pursuit](#scope-npc-walker-pursuit)

- **JK3MP** · missing. ATST_Hunt — Q3Map excludes MP from the walker import. No autonomous server AT-ST controller can choose AT-ST idle, patrol or pursuit.

Additional variants reviewed against `2909bd671`

- **JK2SP, JK3SP** · partial · `src/game/jkx/sp/vehicle/Walker.inl:jkxMount::ATSTAttack`. ATSTAttack follows chaseEnemies beyond 128 units and routes toward the target via walker AAS (fe9822df5). No-target patrol uses a scripted goal rather than the full SCF_LOOK_FOR_ENEMIES branch. Bound through `npc.walker-pursuit.sp.candidate`.
  - Split structure, adapted call tree. Raven 85f5846 and OpenJK compute advance outside 128 units but ATST_Hunt ignores that parameter and calls NPC_MoveToGoal. RunPrePhysics lets ATSTAttack scan on look_for_enemies, delegate empty targets to ATSTPatrol and route chaseEnemies via walker AAS (fe9822df5). JKX gates forward pursuit on the 128-unit test and shares scripted patrol goals with idle.
  - JK3SP. Raven d71d53e and OpenJK compute advance outside 128 units but ATST_Hunt ignores that parameter and calls NPC_MoveToGoal. RunPrePhysics lets ATSTAttack scan on look_for_enemies, delegate empty targets to ATSTPatrol and route chaseEnemies via walker AAS (fe9822df5). JKX gates forward pursuit on the 128-unit test and shares scripted patrol goals with idle.
  - `NPC_BSATST_Default → ATSTAttack, ATSTPatrol`

### Implementation npc-wampa-attack

[Choose Wampa swipes and charges](#scope-npc-wampa-attack)

- **JK3SP** · missing. No autonomous Wampa NPC path invokes attack arbitration. Creature threat filtering and Howler attacks do not own this decision.
- **JK3MP** · missing. Wampa_Attack — No Wampa spawner or server Wampa class to choose Wampa swipes and charges. Howler combat does not implement these attacks or state changes.

### Implementation npc-wampa-contact

[Resolve Wampa hand strikes](#scope-npc-wampa-contact)

- **JK3SP** · missing. No autonomous Wampa NPC path invokes claw attachment and slash contacts. Creature threat filtering and Howler attacks do not own this decision.
- **JK3MP** · missing. NPC_Wampa_Precache — No Wampa spawner or server Wampa class to resolve Wampa hand strikes. Howler combat does not implement these attacks or state changes.

### Implementation npc-wampa-pain

[Interrupt Wampa combat on pain](#scope-npc-wampa-pain)

- **JK3SP** · missing. No autonomous Wampa NPC path invokes pain and interruption. Creature threat filtering and Howler attacks do not own this decision.
- **JK3MP** · missing. NPC_Wampa_Pain — No Wampa spawner or server Wampa class to interrupt Wampa combat on pain. Howler combat does not implement these attacks or state changes.

### Implementation npc-wampa-pursuit

[Choose Wampa patrol and chase gait](#scope-npc-wampa-pursuit)

- **JK3SP** · missing. No autonomous Wampa NPC path invokes movement and patrol. Creature threat filtering and Howler attacks do not own this decision.
- **JK3MP** · missing. Wampa_Idle — No Wampa spawner or server Wampa class to choose Wampa patrol and chase gait. Howler combat does not implement these attacks or state changes.

### Implementation npc-wampa-roar

[Gate the Wampa roar and combat pause](#scope-npc-wampa-roar)

- **JK3SP** · missing. No autonomous Wampa NPC path invokes roar cooldown. Creature threat filtering and Howler attacks do not own this decision.
- **JK3MP** · missing. Wampa_CheckRoar — No Wampa spawner or server Wampa class to gate the Wampa roar and combat pause. Howler combat does not implement these attacks or state changes.

### Implementation npc-watched

[Detect a player watching an NPC](#scope-npc-watched)

- **JK3MP** · missing. NPC senses use FOV and LOS. NPC_AI_Jedi also queries NPC_SomeoneLookingAtMe when concealed. MP player PVS replication does not make these AI decisions. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

Additional variants reviewed against `2909bd671`

- **JK2SP, JK3SP** · implemented · `npc.watched.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::UnderPlayerCrosshair`. CheckAmbushPlayer and surrender use UnderPlayerCrosshair to test first-hit actor identity from the player shot ray. The 4096-unit trace replaces the cached g_crosshairEntNum predicate.

### Implementation npc-weapon-range

[Compare enemy range to weapon limits](#scope-npc-weapon-range)

- **JK2SP, JK3SP** · partial · `npc.weapon-range.sp.owner1` · `src/game/jkx/ai/NPC_Weapon.cpp:jkxNPC::RangedWeaponDistance`. Targeting reads shootDistance first, allows 4096 units for alternate disruptor and defaults to 1024. The complete ideal-distance table is absent.
- **JK3MP** · missing. Raven NPC_AI_Default evaluates target distance and calls NPC_CheckCanAttack. NPC_combat assigns attackDebounceTime and weapon delays separately from MP player weapon cooldowns. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch.

## Open outcome review at d4b7b7584

These findings trace the remaining open outcomes to active callers or missing dependencies. Each block identifies the primary owner for comparison. Source findings do not establish runtime verification.

### Review npc-forward-gait

- **JK2SP** · Reproduce foot placement through contact · partial · `src/game/jkx/ai/Jedi.cpp:jkxJedi::SaberGait` · `npc.forward-gait.sp.1`. State_Legs_Move selects SaberGait and GetAnimMoveDelta adjusts playback. Kejim showed 100 ms entry and exit, with transient contact penetration still visible. [Prior evidence](#forward-gait-blends)
- **JK3SP** · Reproduce foot placement through contact · partial · `src/game/jkx/ai/NPC.cpp:jkxNPC::UpdateGait` · `npc.forward-gait.sp.2`. GetAnimMoveDelta calls UpdateGait to match actual travel and style. Existing Kejim dual and staff checks still report contact drift despite rate adjustment. [Prior evidence](#forward-gait-blends)

### Review npc-alert-renewal

- **JK2SP, JK3SP** · Republish persistent threats after alert clearing · missing. RemoveExpired evicts notices after 200 ms. Impact and saber contact emitters do not renew settled thermal, pushed-object and lit saber alerts as G_CheckSpecialPersistentEvents does. [Prior evidence](#scope-npc-alert-renewal)

### Review npc-animation-library

The [script dependency check](jkx-mission-source-inventory.md#icarus-animation-dependencies) covers supplemental SP requests on armed Jan and gameplay Rosh. Existing model libraries and native channel execution retain their own ownership.

- **JK2SP, JK3SP** · Bind an NPC animation library to its skeleton · partial · `src/game/anim/Anim_Blend.cpp:idDeclModelDef::LoadAnimationLibrary` · `npc.animation-library.sp.review1`. Model definition parsing loads a per-mesh .q3anims binding for both titles (665d81382). Missing bindings are accepted and the native index does not establish all retail NPC configuration fallbacks. [Prior evidence](#scope-npc-animation-library)
- **JK3MP** · missing. G_ParseAnimFileSet is unused in d71d53e and OpenJK. Its precache calls are under #if 0 and the legsmodel call is commented. NPC_ParseParms instead calls SetupGameGhoul2Model, which derives localAnimIndex from the GLA via BG_ParseAnimationFile. JKX rejects MP NPC creation (6521766f1). [Prior evidence](#scope-npc-animation-library)

### Review npc-death-alert

- **JK2SP, JK3SP** · Recruit nearby allies against a killer · partial · `src/game/ai/AI.cpp:idAI::HeardSound` · `npc.death-alert.sp.review1`. Killed publishes the attacker through AlertAI. CheckForEnemy can acquire that actor via HeardSound on the next frame, without a victim-centered ally scan or retail death radii. [Prior evidence](#scope-npc-death-alert)
- **JK3MP** · missing. Raven g_combat calls AI_GroupMemberKilled and G_DeathAlert from death handling. Player killer attribution does not update NPC squad morale or alert nearby allies. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch. [Prior evidence](#scope-npc-death-alert)

### Review npc-desired-speed

- **JK2SP** · Approach the requested NPC gait speed · partial · `src/game/ai/AI_Move.cpp:idAI::ApplyScriptMoveSpeed` · `npc.desired-speed.sp.review1`. AnimMove applies authored walk or run rate to scripted navgoal displacement (d0613e616). It normalizes horizontal motion directly without the general NPC_Accelerate ramp. [Prior evidence](#scope-npc-desired-speed)
- **JK3SP** · Approach the requested NPC gait speed · partial · `src/game/jkx/ai/NPC.cpp:jkxNPC::RunToLeader` · `npc.desired-speed.sp.review2`. The leader-follow state uses RunToLeader to project motion and derive a distance-scaled desired speed. The result chooses a gait, without a full ClientAlterSpeed acceleration ramp. [Prior evidence](#scope-npc-desired-speed)
- **JK3MP** · missing. ClientThink_real reads NPC_GetWalkSpeed and NPC_GetRunSpeed and approaches desiredSpeed through NPC_Accelerate. MP bot commands use player movement. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch. [Prior evidence](#scope-npc-desired-speed)

### Review npc-enemy-assignment

- **JK2SP, JK3SP** · Apply enemy replacement and its side effects · partial · `src/game/ai/AI.cpp:idAI::SetEnemy` · `npc.enemy-assignment.sp.review1`. SetEnemy replaces enemy membership and resets dead and lock state. Authored targets can reject automatic replacement (2fef824c4). Immediate saber activation and all G_SetEnemy hooks are not established. [Prior evidence](#scope-npc-enemy-assignment)
- **JK3MP** · missing. NPC_AI_Default checks and assigns enemies via NPC_CheckEnemy and G_SetEnemy. Bot target scans lack the NPC behavior and group side effects. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch. [Prior evidence](#scope-npc-enemy-assignment)

### Review npc-interest-gaze

- **JK2SP, JK3SP** · Select a visible interest point for idle gaze · missing. Event_LookTarget and patrol glances supply directed gaze. Neither scans visible local interest entities to choose the nearest idle gaze destination. [Prior evidence](#scope-npc-interest-gaze)
- **JK3MP** · inactive. Raven d71d53e and OpenJK 260c59c2: G_FindLocalInterestPoint is only defined in codemp/game/NPC_senses.c. The campaign g_active.cpp look-target caller has no MP counterpart. [Prior evidence](#scope-npc-interest-gaze)

### Review npc-mark1-death

- **JK3SP** · missing. Both SP g_combat paths call Mark1_die for CLASS_MARK1. The random death sound and held death clip are live. jkxNPC class exclusions mention Mark I without binding an actor to its death callback (9c8197c12). [Prior evidence](#scope-npc-mark1-death)
- **JK2SP** · missing. Both SP g_combat paths call Mark1_die for CLASS_MARK1. The random death sound and held death clip are live. jkxNPC class exclusions mention Mark I without binding an actor to its death callback (9c8197c12). [Prior evidence](#scope-npc-mark1-death)

### Review npc-match-player-weapon

- **JK2SP** · Mirror player equipment on eligible followers · missing. NPC_spawn sets MATCHPLAYERWEAPON on the Kyle profile. JKX follower enemy inheritance and dropped weapon recovery do not mirror the player weapon outside cinematics. [Prior evidence](#scope-npc-match-player-weapon)
- **JK3SP** · Mirror player equipment on eligible followers · missing. Academy NPC_spawn sets the flag for NPC_type player. Cinematic appearance substitution does not mirror active equipment for this autonomous NPC. [Prior evidence](#scope-npc-match-player-weapon)

### Review npc-mp-flight-stop

- **JK3SP** · Clear Boba Fett flight state on interruption or death · partial · `src/game/jkx/jk3sp/ai/RocketTrooper.inl:jkxStormtrooper::FlyStopJK3`. ThinkNPC calls FlyStopJK3 on expiry, death or interrupted autonomous ownership. It clears jet timers, stops the motor, sets recharge and returns flight physics to animated motion. Death paths bypassing ThinkNPC remain unverified. Bound through `npc.mp-flight-stop.sp.inline`. [Prior evidence](#scope-npc-mp-flight-stop)
  - JK3SP · direct · adapted. ThinkNPC releases expired or interrupted flight. FlyStopJK3 clears the loop and returns to animated physics with 1000–5000 ms recharge and 500–2000 ms chase delay. Death outside this tick remains unverified.
  - `Boba_FlyStop → FlyStopJK3`
- **JK3MP** · missing. Grounded Boba uses Jedi_TryJump and Boba_FireDecide, which can initiate timed flight and flames. Airborne Boba switches to Seeker behavior and g_combat invokes Boba_FlyStop on death. Player jets have no such owner. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch. [Prior evidence](#scope-npc-mp-flight-stop)

### Review npc-officer-loss

- **JK2SP** · Apply squad morale consequences on officer loss · partial · `src/game/jkx/ai/Squad.cpp:Refresh` · `npc.officer-loss.sp.review1`. CombatSquad refresh subtracts a dead member rank from moraleAdjust and removes the member. This delayed adjustment does not establish every officer-loss retreat response. [Prior evidence](#scope-npc-officer-loss)
- **JK3MP** · missing. Raven g_combat calls AI_GroupMemberKilled and G_DeathAlert from death handling. Player killer attribution does not update NPC squad morale or alert nearby allies. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch. [Prior evidence](#scope-npc-officer-loss)

### Review npc-route-clearance

- **JK3SP** · Revalidate route edges when a blocker clears · partial · `src/game/ai/AI_Manager.cpp:rvAIManager::RunFrame` · `npc.route-clearance.sp.review1`. AnimMove submits blocked reaches through CheckObstacleAvoidance. Q4 RunFrame reopens them on movement, blocker removal or timeout rather than immediately clearing every entity edge on break or free. [Prior evidence](#scope-npc-route-clearance)

### Review npc-route-danger

- **JK3SP** · Decay actor-local route danger · missing. The AI manager invalidates shared blocked reaches. The alert pool expires events, but neither decays an actor-local danger value for each route handle as NAV::DecayDangerSenses does. [Prior evidence](#scope-npc-route-danger)

### Review npc-boba-flame

- **JK3SP** · Sustain flame attacks and apply damage · partial · `src/game/jkx/jk3sp/ai/BobaFett.inl:jkxStormtrooper::BobaUpdate`. BobaUpdate services a timed flame window, triggering jet effects and BobaFireFlameThrower trace damage. State_BobaFlame stops weapon sound. Exact retail damage cadence remains unverified. Bound through `npc.boba-flame.sp.inline`. [Prior evidence](#reverse-npc-boba-flame)
  - JK3SP · direct · adapted. BobaUpdate owns the attack window, BobaFireFlameThrower traces damage and State_BobaFlame ends the sound. OpenJK adds player checks to the flame helpers. This NPC path leaves exact cadence unqualified.
  - `Boba_DoFlameThrower → BobaUpdate / Boba_FireFlameThrower → BobaFireFlameThrower / Boba_StopFlameThrower → State_BobaFlame`
- **JK3MP** · missing. Grounded Boba uses Jedi_TryJump and Boba_FireDecide, which can initiate timed flight and flames. Airborne Boba switches to Seeker behavior and g_combat invokes Boba_FlyStop on death. Player jets have no such owner. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch. [Prior evidence](#reverse-npc-boba-flame)

### Review npc-boba-knockdown

- **JK3SP** · Resist knockdown or select a directional evasion · partial · `src/game/jkx/jk3sp/ai/BobaFett.inl:jkxStormtrooper::BobaStopKnockdown`. NPC weapon knockdown checks BobaStopKnockdown before falling. It tests flight and chooses an evasion direction from the impact vector. Coverage of every Force knockdown entry remains unconfirmed. Bound through `npc.boba-knockdown.sp.inline`. [Prior evidence](#reverse-npc-boba-knockdown)
  - JK3SP · direct · different. StaffKnockdown consults BobaStopKnockdown before taking the fall. This covers the weapon caller without establishing interception at every Force entry.
  - `WP_ForceKnockdown → StaffKnockdown / Boba_StopKnockdown → BobaStopKnockdown`

### Review npc-boba-survival

- **JK3SP** · Keep Boba alive and extend early escape windows · implemented · `src/game/jkx/jk3sp/ai/BobaFett.inl:jkxStormtrooper::BobaUpdate`. Q3Duelists sets boba_undying and AdjustHealthByDamage caps lethal hits at one remaining health. BobaUpdate extends low-health flight by one second per encounter below six. Bound through `npc.boba-survival.sp.inline`. [Prior evidence](#reverse-npc-boba-survival)
  - JK3SP · direct · adapted. InfantryDefinition marks the profile. AdjustHealthByDamage caps lethal damage at one remaining health. BobaUpdate extends escape below six encounters after finding a flee point.
  - `NPC_SetMiscDefaultData → InfantryDefinition / G_Damage → AdjustHealthByDamage / Boba_Update → BobaUpdate`

### Review npc-footstep-alert

- **JK2SP** · Emit AI sound and sight alerts on footfalls · partial · `src/game/jkx/ai/AlertEvents.cpp:PlayerFootstepAlert` · `npc.footstep-alert.sp.review1`. Player bob-cycle crossings emit player footstep alerts for ladders, running and two water depths (d83aba16c). The native step hook does not cover every PM_Footsteps transition. [Prior evidence](#reverse-npc-footstep-alert)
- **JK3SP** · Emit AI sound and sight alerts on footfalls · partial · `src/game/jkx/ai/AlertEvents.cpp:PlayerFootstepAlert` · `npc.footstep-alert.sp.review1`. The player step hook uses shared ladder, run and depth-specific alert pairs. The additional Academy minor-radius cases and sound policy flags remain incomplete. [Prior evidence](#reverse-npc-footstep-alert)

### Review npc-hazard-throw

- **JK3SP** · Resist Force throws and choose stumble direction · implemented · `src/game/jkx/jk3sp/ai/Troop.inl:jkxStormtrooper::ReceiveForceThrow`. ReceiveForceThrow diverts Hazard targets from the ordinary throw. Low ranks stop before the stumble and higher ranks select direction from caster side, push or pull and rank, then impose hazardStunUntil. Bound through `npc.hazard-throw.sp.inline`. [Prior evidence](#reverse-npc-hazard-throw)
  - JK3SP · merged · adapted. ReceiveForceThrow bypasses ordinary displacement. Rank one returns after alert, stronger ranks apply pain and directional stumble eligibility before writing the stun deadline.
  - `ForceThrow → ReceiveForceThrow / WP_ForceThrowHazardTrooper → ReceiveForceThrow`

### Review npc-howler-contact

- **JK2SP** · missing. NPC_RunBehavior routes CLASS_HOWLER through NPC_BehaviorSet_Howler and NPC_PainFunc registers the Howler reaction. The timed five-damage attack and ten-damage pain gate are absent from this variant. JKX only emits academy_howler for campaign play (c08ed9b3c). [Prior evidence](#reverse-npc-howler-contact)
- **JK3SP** · Resolve Howler attack contacts · implemented · `src/game/jkx/sp/ai/Howler.cpp:jkxHowler::TryDamage` · `npc.howler-contact.sp.review1`. Attack and State_Howler select a forward segment or Tongue01 to Tongue08 extended by 16, tracing the first damageable non-Howler hit in the corresponding window. [Prior evidence](#reverse-npc-howler-contact)
- **JK3MP** · missing. NPC_RunBehavior routes CLASS_HOWLER through NPC_BehaviorSet_Howler and NPC_PainFunc registers the Howler reaction. The timed five-damage attack and ten-damage pain gate are absent from this variant. JKX only emits academy_howler for campaign play (c08ed9b3c). JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch. [Prior evidence](#reverse-npc-howler-contact)

### Review npc-howler-pain

- **JK2SP** · missing. NPC_RunBehavior routes CLASS_HOWLER through NPC_BehaviorSet_Howler and NPC_PainFunc registers the Howler reaction. The timed five-damage attack and ten-damage pain gate are absent from this variant. JKX only emits academy_howler for campaign play (c08ed9b3c). [Prior evidence](#reverse-npc-howler-pain)
- **JK3SP** · Interrupt Howler attacks and choose a pain response · implemented · `src/game/jkx/sp/ai/Howler.cpp:jkxHowler::Pain` · `npc.howler-pain.sp.review1`. Pain ignores berserk, clears attacking, stops the howl and plays the pain clip. Low health selects berserk or flight, otherwise a health draw selects retreat or renewed pursuit. [Prior evidence](#reverse-npc-howler-pain)
- **JK3MP** · missing. NPC_RunBehavior routes CLASS_HOWLER through NPC_BehaviorSet_Howler and NPC_PainFunc registers the Howler reaction. The timed five-damage attack and ten-damage pain gate are absent from this variant. JKX only emits academy_howler for campaign play (c08ed9b3c). JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch. [Prior evidence](#reverse-npc-howler-pain)

### Review npc-howler-sonic

- **JK3SP** · Apply radial howl damage and sonic holds · partial · `src/game/jkx/jk3sp/ai/Howler.inl:jkxHowler::Howl` · `npc.howler-sonic.sp.review1`. Attack invokes Howl in the sonic window. It excludes Howlers, damages the inner half-radius by difficulty and holds eligible victims. Pain stops the loop. Full victim exception coverage is unconfirmed. [Prior evidence](#reverse-npc-howler-sonic)

### Review npc-howler-voice

- **JK3SP** · Schedule idle and combat Howler calls · implemented · `src/game/jkx/jk3sp/ai/Howler.inl:jkxHowler::SpeakHowler` · `npc.howler-voice.sp.review1`. State_Howler calls SpeakHowler outside an active howl. Idle hiss or talk resets 4–12 seconds and combat state selects calls with 1–4 or 3–8 second delays. [Prior evidence](#reverse-npc-howler-voice)

### Review npc-jet-cycle

- **JK3SP** · Start powered flight and gate repeat activation · partial · `src/game/jkx/jk3sp/ai/RocketTrooper.inl:jkxStormtrooper::FlyStartJK3`. Rocket and Fett decisions share FlyStartJK3, checking jetRecharge and existing flight before starting a timed or indefinite jet loop. FlyStopJK3 arms recharge and chase delays. Exact title-specific timing is unconfirmed. Bound through `npc.jet-cycle.sp.inline`. [Prior evidence](#reverse-npc-jet-cycle)
  - JK3SP · merged · adapted. RT and Boba starts converge on a recharge and overhead check with indefinite or timed flight. Both stop paths release sound and restore movement. OpenJK guards NPC state on RT start. Exact effect and deadline coverage remains partial.
  - `RT_FlyStart → FlyStartJK3 / Boba_FlyStart → FlyStartJK3 / RT_FlyStop → FlyStopJK3 / Boba_FlyStop → FlyStopJK3`
- **JK3MP** · missing. Grounded Boba uses Jedi_TryJump and Boba_FireDecide, which can initiate timed flight and flames. Airborne Boba switches to Seeker behavior and g_combat invokes Boba_FlyStop on death. Player jets have no such owner. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch. [Prior evidence](#reverse-npc-jet-cycle)

### Review npc-jet-jump

- **JK3SP** · Check a jet-assisted chase jump · partial · `src/game/jkx/jk3sp/ai/RocketTrooper.inl:jkxStormtrooper::CheckJetJump`. Rocket pursuit and blocked Fett perch travel call CheckJetJump, requiring ground, route permission, available jet state and chase deadlines. This does not cover every NPC_TryJump flee overload. Bound through `npc.jet-jump.sp.inline`. [Prior evidence](#reverse-npc-jet-jump)
  - JK3SP · merged · different. BobaUpdate submits a blocked perch after three seconds or pursues an enemy outside flight from danger. CheckJetJump requires ground, route permission and expired deadlines. The retail flee overloads are only partly represented.
  - `NPC_TryJump@1 → CheckJetJump / NPC_TryJump@2 → CheckJetJump / NPC_TryJump@3 → CheckJetJump / Boba_DoSniper → BobaUpdate / Boba_Flee → BobaUpdate`
- **JK3MP** · missing. Grounded Boba uses Jedi_TryJump and Boba_FireDecide, which can initiate timed flight and flames. Airborne Boba switches to Seeker behavior and g_combat invokes Boba_FlyStop on death. Player jets have no such owner. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch. [Prior evidence](#reverse-npc-jet-jump)

### Review npc-mouse-motor

- **JK2SP** · Drive the mouse motor loop from movement input · implemented · `src/game/jkx/ai/MouseDroid.cpp:jkxMouseDroid::Think` · `npc.mouse-motor.sp.review1`. Think follows remoteForward or backing and commanded movement outside spinning. A motorPlaying transition starts or stops snd_motor even when a wall blocks motion. [Prior evidence](#reverse-npc-mouse-motor)
- **JK3SP** · missing. ClientThink_real calls G_CheckMovingLoopingSounds for CLASS_MOUSE. JKX converts NPC_Droid_Mouse for Kejim. jkxMouseSpawner::Event_Activate rejects MP and non-JK2 titles (a92bf58ce), leaving the motor in jkxMouseDroid::Think unreachable for this variant. [Prior evidence](#reverse-npc-mouse-motor)
- **JK3MP** · missing. ClientThink_real calls G_CheckMovingLoopingSounds for CLASS_MOUSE. JKX converts NPC_Droid_Mouse for Kejim. jkxMouseSpawner::Event_Activate rejects MP and non-JK2 titles (a92bf58ce), leaving the motor in jkxMouseDroid::Think unreachable for this variant. [Prior evidence](#reverse-npc-mouse-motor)

### Review npc-opponent-memory

- **JK2SP** · Remember the local player opponent after damage · partial · `src/game/jkx/ai/NPC.cpp:jkxNPC::RecordPlayerOpponent` · `npc.opponent-memory.sp.review1`. Player and AI damage call RecordPlayerOpponent. It excludes unrelated friendly damage, protects a prior Jedi opponent and records hostile turrets for follower acquisition (33502b7c7). [Prior evidence](#reverse-npc-opponent-memory)
- **JK3SP** · Remember the local player opponent after damage · partial · `src/game/jkx/ai/NPC.cpp:jkxNPC::RecordPlayerOpponent` · `npc.opponent-memory.sp.review1`. Both damage directions feed the shared PlayerOpponent memory. Its previous-Jedi saber exception tests damage definitions for styles 1–3, leaving Academy style-specific coverage unresolved. [Prior evidence](#reverse-npc-opponent-memory)

### Review npc-portable-deploy

- **JK2SP, JK3SP** · Initialize a deployed portable sentry · partial · `src/game/jkx/ai/PortableSentry.cpp:jkxPortableSentry::Place` · `npc.portable-deploy.sp.review1`. Cmd_UseSentry requires a valid ground trace before Place creates PAS with the player title and owner. Spawn sets health, ammunition and the SP hull. Full title-specific placement and configuration defaults remain unverified. [Prior evidence](#reverse-npc-portable-deploy)
- **JK2MP, JK3MP** · Initialize a deployed portable sentry · partial · `src/game/jkx/ai/PortableSentry.cpp:jkxPortableSentry::PlaceMP` · `npc.portable-deploy.mp.review2`. UseSentry validates placement and calls server-only PlaceMP, setting owner, title, team, instance and startup sound. Spawn supplies MP physics and expiry. Full SP_PAS balance equivalence is unverified. [Prior evidence](#reverse-npc-portable-deploy)

### Review npc-probe-chatter

- **JK2SP** · Throttle probe patrol and combat chatter · implemented · `src/game/jkx/ai/ImperialProbe.cpp:jkxImperialProbe::Chatter` · `npc.probe-chatter.sp.review1`. ThinkNPC calls Chatter on patrol and in combat. It respects noChatter, the active anger cue and the patrol timer, selecting a 2–4 or 4–10 second delay respectively. [Prior evidence](#reverse-npc-probe-chatter)
- **JK3SP** · missing. NPC_BSImperialProbe_Default directs airborne probe decisions after NPC spawn setup. jkxImperialProbe::Spawn removes MP and non-JK2 actors before skill or movement setup (a92bf58ce), excluding the Academy probe path. [Prior evidence](#reverse-npc-probe-chatter)
- **JK3MP** · missing. NPC_BSImperialProbe_Default directs airborne probe decisions after NPC spawn setup. jkxImperialProbe::Spawn removes MP and non-JK2 actors before skill or movement setup (a92bf58ce), excluding the Academy probe path. [Prior evidence](#reverse-npc-probe-chatter)

### Review npc-probe-route-height

- **JK2SP** · Correct flight height toward scripted route goals · partial · `src/game/jkx/ai/ImperialProbe.cpp:jkxImperialProbe::AdjustFlySpeed` · `npc.probe-route-height.sp.review1`. AdjustFlySpeed chooses scripted walk or run rate, then applies ProbeRouteHeight from vertical seek error on active navgoal routes. Unscripted patrol behavior outside this goal path is unconfirmed. [Prior evidence](#reverse-npc-probe-route-height)
- **JK3SP** · missing. NPC_BSImperialProbe_Default directs airborne probe decisions after NPC spawn setup. jkxImperialProbe::Spawn removes MP and non-JK2 actors before skill or movement setup (a92bf58ce), excluding the Academy probe path. [Prior evidence](#reverse-npc-probe-route-height)
- **JK3MP** · missing. NPC_BSImperialProbe_Default directs airborne probe decisions after NPC spawn setup. jkxImperialProbe::Spawn removes MP and non-JK2 actors before skill or movement setup (a92bf58ce), excluding the Academy probe path. [Prior evidence](#reverse-npc-probe-route-height)

### Review npc-probe-spawn

- **JK2SP** · Initialize probe flight and difficulty-scaled health · implemented · `src/game/jkx/ai/ImperialProbe.cpp:jkxImperialProbe::Spawn` · `npc.probe-spawn.sp.review1`. Spawn starts MOVETYPE_FLY with the idle clip and raises base health by one quarter per clamped skill level, adapting the zero-gravity probe to native flight. [Prior evidence](#reverse-npc-probe-spawn)
- **JK3SP** · missing. NPC_BSImperialProbe_Default directs airborne probe decisions after NPC spawn setup. jkxImperialProbe::Spawn removes MP and non-JK2 actors before skill or movement setup (a92bf58ce), excluding the Academy probe path. [Prior evidence](#reverse-npc-probe-spawn)
- **JK3MP** · missing. NPC_BSImperialProbe_Default directs airborne probe decisions after NPC spawn setup. jkxImperialProbe::Spawn removes MP and non-JK2 actors before skill or movement setup (a92bf58ce), excluding the Academy probe path. [Prior evidence](#reverse-npc-probe-spawn)

### Review npc-saber-flight-alert

- **JK2SP** · Emit danger sight events during saber flight · implemented · `src/game/jkx/ai/AlertEvents.cpp:ThrownSaberAlert` · `npc.saber-flight-alert.sp.review1`. WeaponSaber and Jedi flight call ThrownSaberAlert. A nonzero blade has a one-in-eleven chance of a danger sight event at three times blade length with light 100. [Prior evidence](#reverse-npc-saber-flight-alert)
- **JK3SP** · Emit danger sight events during saber flight · partial · `src/game/jkx/ai/AlertEvents.cpp:ThrownSaberAlert` · `npc.saber-flight-alert.sp.review1`. Both flight callers publish danger at three times supplied length with a one-in-eleven draw. The NPC maximum and player current lengths have not been equated to configured SaberLength across hilts. [Prior evidence](#reverse-npc-saber-flight-alert)

### Review npc-saboteur-cloak

- **JK3SP** · Cloak and reveal a saboteur · partial · `src/game/jkx/ai/Stormtrooper.cpp:jkxStormtrooper::SaboteurCloak` · `npc.saboteur-cloak.sp.review1`. ThinkNPC uses spawn flag 16 then stationary crouched alternate fire for cloak. Pain requests decloak. SaboteurCloak gates transitions on timers and restores skins on attached gear. All sniper windows remain unconfirmed. [Prior evidence](#reverse-npc-saboteur-cloak)

### Review npc-scout-arrival

- **JK2SP** · Release scouts when their movement goal is satisfied · implemented · `src/game/jkx/ai/Squad.cpp:jkxNPC::CheckScoutArrival` · `npc.scout-arrival.sp.review1`. UpdateInfantryCombat checks scout arrival (914cc800c). A clear directed shot or a visible target within 100 on a position order stops the move, changing the scout to stand and shoot. [Prior evidence](#reverse-npc-scout-arrival)
- **JK3SP** · Release scouts when their movement goal is satisfied · partial · `src/game/jkx/ai/Squad.cpp:jkxNPC::CheckScoutArrival` · `npc.scout-arrival.sp.review1`. Stormtrooper fallback combat checks both clear-shot and nearby-sighting scout stops. Academy specialist owners may consume the tick before this branch, so full move-state coverage remains unconfirmed. [Prior evidence](#reverse-npc-scout-arrival)
- **JK3MP** · missing. NPC_AI_Utils sorts a group by route cost and assigns closest buddies. NPC_AI_Stormtrooper tracks clear shots and sightings for scout movement. Player bot team routes do not update NPC groups. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch. [Prior evidence](#reverse-npc-scout-arrival)

### Review npc-seeker-acquisition

- **JK2SP** · missing. CLASS_SEEKER dispatches to NPC_BSSeeker_Default. jkxSeeker::Use requires JK3SP (95aef4d58), while seeker_mp deploys a player-owned drone without the NPC acquisition and round budget path. [Prior evidence](#reverse-npc-seeker-acquisition)
- **JK3SP** · Choose a visible enemy for a Seeker NPC · partial · `src/game/jkx/sp/ai/Seeker.cpp:jkxSeeker::FindEnemy` · `npc.seeker-acquisition.sp.review1`. Think retries acquisition every 500 ms without a target. FindEnemy ranks visible actors by squared 3D distance inside 1024, unlike the horizontal ordering in Seeker_FindEnemy. [Prior evidence](#reverse-npc-seeker-acquisition)
- **JK3MP** · missing. CLASS_SEEKER dispatches to NPC_BSSeeker_Default. jkxSeeker::Use requires JK3SP (95aef4d58), while seeker_mp deploys a player-owned drone without the NPC acquisition and round budget path. [Prior evidence](#reverse-npc-seeker-acquisition)

### Review npc-seeker-fire

- **JK2SP** · missing. CLASS_SEEKER dispatches to NPC_BSSeeker_Default. jkxSeeker::Use requires JK3SP (95aef4d58), while seeker_mp deploys a player-owned drone without the NPC acquisition and round budget path. [Prior evidence](#reverse-npc-seeker-fire)
- **JK3SP** · Spend Seeker ammunition and schedule the next shot · implemented · `src/game/jkx/sp/ai/Seeker.cpp:jkxSeeker::Fire` · `npc.seeker-fire.sp.review1`. Think checks attackDelay and available count. After successful projectile launch Fire spends one round and schedules 250–2500 ms. Empty reserve removes the deployed actor. [Prior evidence](#reverse-npc-seeker-fire)
- **JK3MP** · missing. CLASS_SEEKER dispatches to NPC_BSSeeker_Default. jkxSeeker::Use requires JK3SP (95aef4d58), while seeker_mp deploys a player-owned drone without the NPC acquisition and round budget path. [Prior evidence](#reverse-npc-seeker-fire)

### Review npc-troop-flank

- **JK3SP** · Select and retain troop flanking destinations · partial · `src/game/jkx/jk3sp/ai/Troop.inl:jkxStormtrooper::TroopFlank`. TrooperThinkJK3 reserves flank combat points per member (d06efde7f), retaining progress and releasing stalled destinations. Retail leader assignment across all formation orders remains unverified. Bound through `npc.troop-flank.sp.inline`. [Prior evidence](#reverse-npc-troop-flank)
  - JK3SP · direct · different. TrooperThinkJK3 delegates eligible flank orders to TroopFlank, which tracks reservations and stalled arrival. Raven leader orders extend beyond this branch. OpenJK also changes blaster command handling.
  - `LeaderIssueAndUpdateOrders → TroopFlank / Trooper_Think → TrooperThinkJK3`

### Review npc-blocker-enemy

- **JK3MP** · inactive. Raven d71d53e and OpenJK 260c59c2: AI_CheckEnemyCollision occurs only as a declaration and definition. No movement or touch dispatch invokes this enemy replacement test. [Prior evidence](#implementation-npc-blocker-enemy)
- **JK2SP** · inactive. Raven 85f5846 and OpenJK 260c59c2: AI_CheckEnemyCollision occurs only as a declaration and definition. No movement or touch dispatch invokes this enemy replacement test. [Prior evidence](#implementation-npc-blocker-enemy)

### Review npc-defend-ally

- **JK3MP** · inactive. Raven d71d53e and OpenJK 260c59c2: No active NPC_PickAlly call selects a defender. NPC_CheckDefend checks the actor's own chance to duck under attack. That live decision belongs to attack admission, not ally choice. [Prior evidence](#implementation-npc-defend-ally)
- **JK3SP** · inactive. Raven d71d53e and OpenJK 260c59c2: No active NPC_PickAlly call selects a defender. NPC_CheckDefend checks the actor's own chance to duck under attack. That live decision belongs to attack admission, not ally choice. [Prior evidence](#implementation-npc-defend-ally)
- **JK2SP** · inactive. Raven 85f5846 and OpenJK 260c59c2: No active NPC_PickAlly call selects a defender. NPC_CheckDefend checks the actor's own chance to duck under attack. That live decision belongs to attack admission, not ally choice. [Prior evidence](#implementation-npc-defend-ally)

### Review npc-distribute-attack

- **JK3MP** · inactive. Raven d71d53e and OpenJK 260c59c2: AI_DistributeAttack has a declaration and definition only. Squad updates never invoke the attacker-count redistribution helper. [Prior evidence](#implementation-npc-distribute-attack)
- **JK3SP** · inactive. Raven d71d53e and OpenJK 260c59c2: AI_DistributeAttack has a declaration and definition only. Squad updates never invoke the attacker-count redistribution helper. [Prior evidence](#implementation-npc-distribute-attack)
- **JK2SP** · inactive. Raven 85f5846 and OpenJK 260c59c2: AI_DistributeAttack has a declaration and definition only. Squad updates never invoke the attacker-count redistribution helper. [Prior evidence](#implementation-npc-distribute-attack)

### Review npc-face-order

- **JK3MP** · inactive. Raven d71d53e and OpenJK 260c59c2: NPC_BSFace is defined but never dispatched in NPC_RunBehavior. The independent face-leader routine is a different behavior. [Prior evidence](#implementation-npc-face-order)
- **JK3SP** · inactive. Raven d71d53e and OpenJK 260c59c2: NPC_BSFace is defined but never dispatched in NPC_RunBehavior. The independent face-leader routine is a different behavior. [Prior evidence](#implementation-npc-face-order)
- **JK2SP** · inactive. Raven 85f5846 and OpenJK 260c59c2: NPC_BSFace is defined but never dispatched in NPC_RunBehavior. The independent face-leader routine is a different behavior. [Prior evidence](#implementation-npc-face-order)

### Review npc-grenadier-reaction

- **JK3MP** · inactive. Raven d71d53e and OpenJK 260c59c2: Neither NPC_Grenadier_Pain nor NPC_Grenadier_PlayConfusionSound is referenced outside its definition. NPC_PainFunc does not register grenadier pain. [Prior evidence](#implementation-npc-grenadier-reaction)
- **JK3SP** · inactive. Raven d71d53e and OpenJK 260c59c2: Neither NPC_Grenadier_Pain nor NPC_Grenadier_PlayConfusionSound is referenced outside its definition. NPC_PainFunc does not register grenadier pain. [Prior evidence](#implementation-npc-grenadier-reaction)
- **JK2SP** · inactive. Raven 85f5846 and OpenJK 260c59c2: Neither NPC_Grenadier_Pain nor NPC_Grenadier_PlayConfusionSound is referenced outside its definition. NPC_PainFunc does not register grenadier pain. [Prior evidence](#implementation-npc-grenadier-reaction)

### Review npc-nav-regions

- **JK3SP** · inactive. Raven d71d53e and OpenJK 260c59c2: GetAirRegion and GetIslandRegion only have declarations and definitions in g_navigator.cpp. The navigator never consumes either getter. [Prior evidence](#implementation-npc-nav-regions)

### Review npc-point-shoot

- **JK3MP** · inactive. Raven d71d53e and OpenJK 260c59c2: NPC_BSPointShoot is declared and defined, NPC_BSShoot only defined. NPC_RunBehavior dispatches neither. Aiming inside run-and-shoot is separate. [Prior evidence](#implementation-npc-point-shoot)
- **JK3SP** · inactive. Raven d71d53e and OpenJK 260c59c2: NPC_BSPointShoot is declared and defined, NPC_BSShoot only defined. NPC_RunBehavior dispatches neither. Aiming inside run-and-shoot is separate. [Prior evidence](#implementation-npc-point-shoot)
- **JK2SP** · inactive. Raven 85f5846 and OpenJK 260c59c2: NPC_BSPointShoot is declared and defined, NPC_BSShoot only defined. NPC_RunBehavior dispatches neither. Aiming inside run-and-shoot is separate. [Prior evidence](#implementation-npc-point-shoot)

### Review npc-random-appearance

- **JK3MP** · inactive. Raven d71d53e and OpenJK 260c59c2: NPC_ParseParms comments out the only NPC_BuildRandom invocation. No other active parse or spawn callback invokes it. [Prior evidence](#implementation-npc-random-appearance)

### Review npc-reaction-time

- **JK3MP** · inactive. Raven d71d53e and OpenJK 260c59c2: NPC_ReactionTime appears in NPC_stats and b_local.h only. No live attack or perception caller consumes the computed reaction interval. [Prior evidence](#implementation-npc-reaction-time)
- **JK3SP** · inactive. Raven d71d53e and OpenJK 260c59c2: NPC_ReactionTime appears in NPC_stats and b_local.h only. No live attack or perception caller consumes the computed reaction interval. [Prior evidence](#implementation-npc-reaction-time)
- **JK2SP** · inactive. Raven 85f5846 and OpenJK 260c59c2: NPC_ReactionTime appears in NPC_stats and b_local.h only. No live attack or perception caller consumes the computed reaction interval. [Prior evidence](#implementation-npc-reaction-time)

### Review npc-sniper-reaction

- **JK2SP** · inactive. Raven 85f5846 and OpenJK 260c59c2: NPC_Sniper_Pain and NPC_Sniper_PlayConfusionSound have definitions only. The spawn pain table does not register the sniper-specific function. [Prior evidence](#implementation-npc-sniper-reaction)
- **JK3SP** · inactive. Raven d71d53e and OpenJK 260c59c2: NPC_Sniper_Pain and NPC_Sniper_PlayConfusionSound have definitions only. The spawn pain table does not register the sniper-specific function. [Prior evidence](#implementation-npc-sniper-reaction)
- **JK3MP** · inactive. Raven d71d53e and OpenJK 260c59c2: NPC_Sniper_Pain and NPC_Sniper_PlayConfusionSound have definitions only. The spawn pain table does not register the sniper-specific function. [Prior evidence](#implementation-npc-sniper-reaction)

### Review npc-solid-recovery

- **JK3MP** · inactive. Raven d71d53e and OpenJK 260c59c2: NPC_CheckInSolid only has a definition. NPC think never calls that saved-clear-origin restoration path. [Prior evidence](#implementation-npc-solid-recovery)
- **JK3SP** · inactive. Raven d71d53e and OpenJK 260c59c2: NPC_CheckInSolid only has a definition. NPC think never calls that saved-clear-origin restoration path. [Prior evidence](#implementation-npc-solid-recovery)
- **JK2SP** · inactive. Raven 85f5846 and OpenJK 260c59c2: NPC_CheckInSolid only has a definition. NPC think never calls that saved-clear-origin restoration path. [Prior evidence](#implementation-npc-solid-recovery)

### Review npc-team-strength

- **JK3MP** · inactive. Raven d71d53e and OpenJK 260c59c2: SetTeamNumbers has no caller beyond its prototype and definition. No team census is scheduled by the frame or AI dispatch. [Prior evidence](#implementation-npc-team-strength)
- **JK3SP** · inactive. Raven d71d53e and OpenJK 260c59c2: SetTeamNumbers has no caller beyond its prototype and definition. No team census is scheduled by the frame or AI dispatch. [Prior evidence](#implementation-npc-team-strength)
- **JK2SP** · inactive. Raven 85f5846 and OpenJK 260c59c2: SetTeamNumbers has no caller beyond its prototype and definition. No team census is scheduled by the frame or AI dispatch. [Prior evidence](#implementation-npc-team-strength)

### Howler timer ownership

P0, npc.specialist-howler.sp.1 and npc.howler-pain.sp.review1. Academy AI_Howler.cpp checks existence before starting an attack and retires it after damage. [Actor deadlines](jkx-systems-source-inventory.md#actor-deadlines) records the exact boundary and pending checks. The change leaves the random attack draw and jump thresholds intact.

### Arrival gravity

Both SP NPC_SetFX_SpawnStates implementations assign the configured gravity to the arriving actor. Outcast's adjacent species effect examples are commented out. idAI::Spawn constructs the physics gravity vector using gravityDir and g_gravity before binding the physics object. This matches the initial downward acceleration for ordinary campaign actors. Subsequent flight or scripted overrides and the absent Academy MP NPC spawn path are separate.

### Skeleton library coverage

JK2SP 85f5846 and JK3SP d71d53e G_LoadAnimFileSet select a skeleton configuration. Academy also substitutes the active character and binds a level bank. OpenJK retains both paths. JKX resolves these at conversion through ExportSkeletal and ExportNpcAnimationLibrary. The native declaration loads the resulting per-model library. Failed GLM/GLA import blocks publication before the retail broken-model guesses could apply.

All 113 Outcast and 207 Academy staged .q3anims links resolved, including walkers, ground and flying droids, Howler and Tauntaun. These are binding counts. Model fallback, per-actor sound overrides and live clip playback remain separate checks. No Academy MP NPC spawn path consumes these campaign bindings.

### Deferred campaign actor spawns

Both SP NPC_spawn.cpp paths delay triggered SHY spawners for one second inside 128 units or in the 80 by 64 view with a clear trace. Academy adds a four-candidate 64-unit SAFE test before selecting the actor. A declined ordinary use has no polling loop. The native event holds the chosen variant across occupied-body retries, defaulting to 500 ms. A negative wait invokes target3 instead. Delay uses integral Outcast seconds or rounded-up Academy milliseconds.

Native map export now retains source flags, delay, wait and the failure alias. Prior cinematic exports lack NOTSOLID metadata and retain their activation order until re-export. None of the 230 staged campaign spawners exercises SHY or SAFE. Branch claims use source and boundary fixtures. The multiplayer NPC creation dependency remains separate.

Live on Pit with DLL B2149E9C0865, the occupied actor retried after Kyle left, SHY waited for distance and a turned view, and an Academy SAFE spawner declined the first use until explicitly retriggered. Yavin1b completed the Howler group and Kejim Jan retained 1044 ms on her enemy check before reacquisition. All four native suites passed.

### Outcast model sounds

Raven 85f5846 CG_ParseAnimationSndFile and CG_PlayerAnimSounds load fixed per-model sounds. They are separate from the weapon-channel swing in bg_pmove.cpp. The earlier e55252e87 conversion only carried step timings. Nine gameplay banks contain 518 non-footstep commands. Retail lacks two stormtrooper hand-loss bodyfall alternatives for one event and the shadowtrooper death set for four events. No substitute actor is used.

The native converter now resolves numbered samples, channel, frame direction and probability. Re-export merges commands with existing blocks so footsteps and sync settings survive. The MP roster can inherit the same clips without taking SP sounds. Kyle's local first-person body skips these keyframe sounds while the independent movement and weapon owners remain active.

The first refresh duplicated a stormtrooper gait on mixed CRLF and LF input. Replacing whole generated lines also keeps Jan's sync_cycle on walk and run only. Two consecutive refreshes matched all 489 staged declaration hashes. Both passed 14 binding checks, including independent multiplayer step thresholds. The conversion produced 27 shaders and 49 samples.

Kejim's live follow-target run let Jan clear a living target with 1618 ms remaining on her check and resume fire on reacquisition. The muted run checks behavior with the regenerated media loaded. It does not establish sample audibility.

### Outcast cinematic walk contacts

Kejim Base requests BOTH_WALK1 on cinematic_officer4 and cinematic2_kyle. The small cinematic clip sets bypass gameplay model binding. [BindJK2CinematicWalks](../../src/tools/q3converter/Q3Convert.cpp "BindJK2CinematicWalks") projects Outcast offsets 6 and 20 onto the held clip and the rate-adjusted walk alias in both export and refresh. Galak's separate pose set stays unchanged. Check the eight native commands with jkx_jk2_footsteps.py. This covers declaration generation, with live Kejim Base playback still dependent on map sealing.

### Outcast random crew dependency

Raven 85f5846 and OpenJK NPC_ParseParms can invoke NPC_BuildRandom through the spawn console command or a missing type. This constructs a segmented Starfleet crew member with a Kyle voice. The effective Outcast archives lack the crew parts, including garren, chakotay, paris, doctor, kim, crewfemale and crewthin. The original munroscav and imperial/raider fallback directories are also absent. OpenJK a09d4827 already changed the fallback to a mouse lower model with empty torso and head.

The archive audit found no random requests among 45 BSPs and 1,356 IBI files. All four generic spawners have explicit types. Reproducing original assembly needs the missing model set. Selecting an Academy student from spawn_variants would change both the actor and the random decisions. Keep the outcome missing.

### Script flag defaults at spawn

Both SP releases start with SCF_CHASE_ENEMIES and SCF_LOOK_FOR_ENEMIES (85f5846 and d71d53e8, NPC_spawn.cpp, NPC_DefaultScriptFlags). JKX reads default-on policy in RangedChaseEnabled and CheckForEnemy. Outcast does not have the additional Academy table. Academy's NPC_SetMiscDefaultData applies G_ClassSetDontFlee to 37 classes and four roles, except the friendly seeker. Rax and the Destroyer receive the flag before team dispatch. OpenJK retains that ordering.

[Spawn](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Spawn") applies [ClassSetDontFleeJK3](../../src/game/jkx/jk3sp/ai/Spawn.h "ClassSetDontFleeJK3") only to Academy SP. Explicit no_flee wins. Event_SetActor and idEntity save/restore preserve later overrides. The Academy-specific guard in State_Trooper precedes a new disarmed fleescript request, leaving running and forced orders alone. Alert and saber responses have separate consumers. JK3MP lacks the NPC spawn path, JK2MP lacks this NPC lifecycle. The Q3 Raven text fixture checks class, team, role and override combinations.

jkx_spawn_flags.py on 883E0C3E9550 spawned three identical Academy Reborn bodies in Yavin1b. The Academy actor received no_flee=1, the Outcast guest had no default, and the explicit zero remained zero. SET_DONT_FLEE cleared the resident and enabled the guest. The resulting 0,1,0 survived a real save/load. Script lookup uses sys.getEntity for entities created after map initialization.

### Astromech appearance prerequisites

Raven 85f5846 and d71d53e and both OpenJK campaign clients attach f_eye only to R2 models. AI_Droid.cpp R2D2_PartsMove turns the eye every 100–1000 ms. After pain admission, the R5 head can detach only below 30 health or on DEMP, with spawn flag 2 clear, the head visible and the droid outside the spinning state. Shock and smoke follow the surface change.

No current campaign supplies the corresponding converted astromechs. Outcast R5 uses a distinct GLA and lacks skin files in the archives. Academy R5 uses R2's GLA and the default skin. r5d2_imp disables the imp surface. Native conversion needs those bindings, the eye and detachable head plus the title-specific r5d2head or chunks/r5d2head damage effects. Neither hiding a humanoid joint nor applying an always-on skin would reproduce those decisions.

### Staff swing frame ownership

Academy d71d53e CG_FireWeapon suppresses rifle fire for melee poses. The humanoid animevents file authors upper-channel staff swings on frames 7, 7 and 5 of BOTH_TUSKENATTACK1 through 3. BOTH_TUSKENLUNGE1 has only foot contacts on frames 6 and 10. The shared animation import resolves the four numbered MP3 samples. The campaign weapon no longer draws a random sound at attack admission. Academy multiplayer humanoids can bind these poses but have no corresponding Tusken weapon dispatch.

### Specialist rig frame sounds

In Outcast CG_PlayerAnimSounds uses the first matching absolute GLA frame in the selected channel. Academy's event parser replaces an earlier sound at the same frame. The native converter resolves each channel before projecting the source frame onto each clip and reverse alias. This preserves walking cues even when only the running name is authored. The legacy AT-ST, Academy walker and Tauntauns use their own animation sets. Galak retains its five corrected aliases, offsets and channel masks. Its optional model declaration now accompanies the converted mesh. Existing installations with that actor must rerun stage_galak_mech.py after refreshing jkx.pk4. Missing source samples fail conversion for these rigs.

In the separate Yavin1b humanoid regression on module 511761BFC530 the lunge emitted one left step at 21536 ms and one right step at 21744 ms. Two stick attacks issued one upper command each on frames 5 and 7. The earlier duplicate-dispatch assertion is unchanged.

The optional Galak refresh first failed in the Pit publisher. It expected a humanoid trace mesh and detachable limb caps even for this mechanical rig. The native exporter only generates those files with anatomicalHumanoid. Publication now validates the mech's own library, mesh, materials and aliases. The existing humanoid trace checks remain mandatory. The refresh published 53 Galak commands and verified the 22 source samples. Staging verified 36 legacy walker files and 143 Academy vehicle files. Static checks found 16 frame commands on each walker and 19 on each Tauntaun.

### Campaign use responses

The Outcast 85f5846 and Academy d71d53e NPC_reactions.cpp and OpenJK 260c59c2 agree on player and team eligibility, script precedence, voice occupancy and debounce. The mind trick path from 30b7c55d0 now joins [UseResponse](../../src/game/jkx/ai/NPC.cpp "jkxNPC::UseResponse") with direct use and the Gonk after charge transfer. [Respond](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Respond") respects script gaze, chooses the class-specific combat or idle cue and retains the original conditional draw order. Academy adds Kyle and Jawa replies and can use anger for a missing plain chase bank. Jedi jchase is a separate event.

Jan has the required cues. Luke lacks extra sound and cover lines in both releases. Rosh lacks the ordinary Rebel sound and detected lines. No substitute audio is generated. R2, R5, Jawa, Lando, Bespin and prisoner banks or profiles still need conversion and in-game qualification. Keep complete NPC voice coverage, general confusion and gaze release partial. UseResponseTest.inl checks decision order. W9 uses jkx_npc_use.py for Jan and Academy Kyle.

### W6 mounted fire

Both SP NPC_behavior.cpp implementations check forced fire before the saber duel exclusion (Outcast 1656, Academy 2002). A clear shot can still injure the other duelist after a deflection. Mounted operators now call EnemyInSaberDuel from BSEmplaced, matching the mobile infantry gate added in e4998693f. The native seat owns attack execution. This review covers the exclusion only. Verify a visible enemy, dual saber users and an explicit fire order at W9.

### N07 campaign goal arrival after W8

For authored full-width points, [NavGoalOverlapsAt](../../src/game/jkx/ai/NPC.cpp "jkxNPC::NavGoalOverlapsAt") uses the requested actor center for explicit radii. Academy also accepts the point inside the translated actor hull, including its default 12-unit arrival test. Narrow Outcast tags use box overlap. The original Outcast radius test includes vertical distance. [ReachedGoal](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ReachedGoal") retains live radius handling for moving Academy actors without a tag width. See the [placement and routing evidence](jkx-world-source-inventory.md#w8-navigation-points-and-goal-arrival). W9 must recheck Jan and Rosh at steps and narrow landings.

### W8 designer navigation inputs

[Academy designer nodes](jkx-world-source-inventory.md#w8-academy-designer-nodes) supply campaign combat flags to the existing troop and bounty hunter consumers. NPC search still needs to choose linked destinations and reject unauthorized jump edges before requesting AAS movement. Check a goal-to-waypoint link, a combat-to-combat link and an obstructed jump with recovery. MP bot trails are independent of NPC graph ownership.

### W8 Outcast graph recovery

[Raw waypoint recovery](jkx-world-source-inventory.md#w8-outcast-raw-waypoints) feeds search, fleeing and squad path costs when no imported graph resolves. Pre-rank blocked edges remain connected. AAS supplies live movement checks. The CNavigator failed-edge scheduling and cost invalidation paths are still separate work.

### W8 Academy designer traversal

Raven d71d53e code/game/NPC_behavior.cpp 1101–1176, 1336 and 1826 consume navigation choices. In g_navigator.cpp 2462–2733 and 5012–5038 a rejected jump must not become a walk. Earlier JKX area selection (46c7bffe7) lacked the named links retained by 43cadbff0. Academy search, wandering and escape now use [branch movement](../../src/game/jkx/ai/NPC.cpp "jkxNPC::MoveToBranchJK3"). Native AAS supplies ordinary travel and the area fallback. Tagged node IDs stay outside squad area queries.

NPC_spawn.cpp 265–387 and NPC_move.cpp 255–439 distinguish capability from immediate eligibility. The [jump request](../../src/game/jkx/jk3sp/ai/WaypointJump.inl "jkxNPC::TryJumpEdgeJK3") checks ground, acrobatic restrictions, retry deadlines and landing support. Rocket troopers allow 1200 horizontal units and 1000 down versus 750 and 450. Wall backup precedes short-distance rejection and retries the same destination. Q4 tests trajectories. OpenJK retains those gates. Region grouping, nearest-edge projection, dynamic failed links and actor-specific jump presentation remain partial. See [marker checks](jkx-world-source-inventory.md#w8-academy-designer-traversal) for fixtures and pending W9 checks.

### W8 Academy arena graph import

See [the paired archive inventory](jkx-world-source-inventory.md#w8-academy-arena-graph-import). The native converter now makes the checksum decision for npc.nav-storage before loading a server map. Outcast SP keeps its existing WPG2 import. Academy SP uses its designer graph. Outcast MP bot trails are independent. Server population, combat-point association and failed-edge handling remain separate gates.

### W8 waypoint graph ownership

[Graph extraction](jkx-world-source-inventory.md#w8-waypoint-graph-ownership) moves WPG2 decoding to a graph instance and separates discovery of accepted Outcast markers from linking. Existing Outcast path cost, random neighbor and clearance queries read the same ordered arrays, with no change to the save layout. Academy SP keeps its separate designer graph.

### W8 arena server waypoints

Raven d71d53e codemp/game/g_main.c G_InitGame, G_RunFrame and g_nav.c NAV_StoreWaypoint, NAV_CalculatePaths and NAV_Shutdown separate graph loading from delayed connection. OpenJK retains the strict delay and increases the stored-name limit from 64 to 512. JKX follows the maintained limit. Outcast SP and Academy MP now execute the same WPG2 reader, ordered first-match links and insertion-time ranks, with separate graph storage, eligibility and scheduling. Academy SP uses its designer graph. JK2MP bot trails stay separate. See [server checks](jkx-world-source-inventory.md#w8-arena-server-waypoints).

NPC_combat.c CP_FindCombatPointWaypoints runs for an imported graph. [FindCombatPointWaypoints](../../src/game/jkx/ai/Waypoints.cpp "FindCombatPointWaypoints") associates same-instance combat points with a node or -1. NAV_FindClosestWaypointForPoint2 uses a temporary non-client hull. JKX probes from the existing marker using the nearest sixteen within 512 units, radius and height gates, native PVS and collision. The BOTCLIP retry checks the origin, leaving partial-hull start overlap to verify. NPC graph storage, linking and nearest-node coverage are partial. Actor routing, dynamic failed-edge accounting and writing rebuilt graph caches remain open. No bot route, wire format or save layout changed.

### W8 Academy initial sight

After the shared names in 3209416b6, V30 still used an Outcast floor for Academy. Raven d71d53e8 NPC_stats.cpp and AI_Stormtrooper.cpp, retained in OpenJK, allow a shorter Academy sight range. The native profile import preserves zero and ignores invalid negative overrides. Academy actors initialize both the SDK combat field and the alert and troop keys. Only Academy worlds supply the [initial cap](jkx-world-source-inventory.md#w8-academy-distance-cull). Script changes bypass it, and native actor saves retain the result.

The initial-range fixture passed for missing, zero, below-cap, truncated and uncapped values. At W9 regenerate duelist profiles and check the roster fixture for both rocket roles (2,048), the Tusken sniper (3,000) and Boba Fett (4,096). Exercise a script override through save and restore and an Outcast actor on the same map. No gameplay verification yet.

### W8 scripted enemy team

SET_ENEMY_TEAM overrides the opponent team used by HostileEnemy and CheckPlayerTeamStealth. TEAM_FREE selects no team. The receiver keeps its own affiliation. Without an override the existing native team list still supplies candidates. This does not establish parity for inherited idAI enemy scans or player targeting. Check scripted overrides and unmodified squad acquisition during SP qualification. See the [world runner evidence](jkx-world-source-inventory.md#w8-world-runner-parameter-waits).

### W8 NPC pickup execution

[Named grants](jkx-world-source-inventory.md#w8-campaign-npc-grants) share [EquipPickupWeapon](../../src/game/jkx/ai/NPC.cpp "jkxNPC::EquipPickupWeapon") with incidental dropped-weapon recovery. Only eligible drops depend on recovery goals in Academy. Ordinary authored grants can equip an unarmed recipient outside combat. Verify an accepted grant, a rejected class and a goal mismatch in W9 before crediting runtime behavior.

### W8 Graph admission

[Marker clearance](jkx-world-source-inventory.md#w8-marker-clearance-and-graph-admission) now applies Academy SP medium clearance before [BuildWaypointsJK3](../../src/game/jkx/jk3sp/ai/WaypointGraph.inl "BuildWaypointsJK3") links markers. Check a blocked combat point and a blocked script goal separately from tag lookup. The arena fallback retains its standing and crouched probes.

### W8 Academy airborne routes and recovery

Raven d71d53e and OpenJK NPC_spawn.cpp supply flight capability independently of the active move type. g_navigator.cpp marks a link as flying when either endpoint floats. Jump permission is an additional test. [SearchNeighbor](../../src/game/jkx/ai/NPC.cpp "jkxNPC::SearchNeighbor") now checks both endpoints. [MoveToBranchJK3](../../src/game/jkx/ai/NPC.cpp "jkxNPC::MoveToBranchJK3") checks the hull before launching a grounded jetpack actor and uses native direct flight to preserve altitude. Between branches NPC_HandleAIFlags retains flight above the 60-unit ground probe's 90 percent threshold. Search and flee can retry jumps during [blocked recovery](jkx-world-source-inventory.md#w8-blocked-actor-clearance).

The native policy fixture checks link direction, simultaneous flight and jump requirements and ground distance. Live jetpack takeoff, interrupted travel, landing and saved ownership remain pending. AAS remains responsible for ordinary travel. Graph region grouping, changing blockers and nearest-edge projection need separate work.

### W8 Campaign NPC ammunition

[Pickup and firing decisions](jkx-world-source-inventory.md#w8-campaign-npc-ammunition) link NPC weapon ownership to the equipped reserve. Shared shots pay once per salvo. Automatic top-up follows the actor’s campaign rules. Native assertions passed. Scripted and controlled firing, grants and restoration remain pending live checks.

### A4 direct-fire integration

The Academy Saboteur can now lose cloak to a DEMP2 hit or pulse for 3–10 seconds. Other decloak calls keep the two-second default. Check re-entry before and after the saved deadline. See [A4 weapon evidence](jkx-weapon-source-inventory.md#a4-direct-fire-and-penetration). Live verification remains scheduled for A9.

### F7 possession

The controlled NPC consumes the jump command through native monster movement. Restore prior team membership on charm expiry. Reset guard awareness after the confusion response. Check [control release and exceptions](jkx-force-source-inventory.md#f7-telepathy-and-team-powers) after save and reload.

### W8 NPC pickup integration

[Campaign equipment transfer](jkx-world-source-inventory.md#w8-npc-saber-grants) preserves the currently held rifle when granting a saber, and attaches the first hilt when the recipient is unarmed. Returning to a blaster releases pickup attachments. The two-title Vulkan check covered grant and reload, not a scripted swap back to the blaster.

### NPC campaign intake

At `7b5efd717` each listed `npc.` suffix assigns its unfinished outcomes to a [roadmap checkpoint](roadmap/jkx.md#common-npc-behavior). Counts are per variant. N0 owns actor creation and initial control. N17 revisits live specialist switching after the behavior owners exist. N18 checks replication across the earlier rows and N19 qualifies the combined campaign. Neither adds a second score for earlier work.

| Stage | JK2SP | JK2MP | JK3SP | JK3MP | Responsibility suffixes |
|---|---:|---:|---:|---:|---|
| N0 | 5 | 0 | 4 | 8 | `animation-library`, `flight-classification`, `loadout-precache`, `profile-parse`, `random-appearance`, `spawn-effects`, `spawn-flags`, `spawn-safety`, `start-weapons` |
| N1 | 10 | 1 | 11 | 9 | `alert-pool`, `alert-renewal`, `anger-alert`, `death-alert`, `enemy-assignment`, `interest-gaze`, `opponent-memory`, `reactive-gaze`, `reconsider-player`, `saber-flight-alert`, `stealth`, `team-contact`, `visibility`, `watched` |
| N2 | 10 | 0 | 13 | 12 | `avoidance`, `direct-route`, `goal-stack`, `goal-test`, `nav-graph`, `nav-storage`, `nav-teleport`, `navigation-bootstrap`, `nearest-node`, `node-proximity`, `route-clearance`, `route-cost`, `route-danger`, `route-size`, `steering` |
| N3 | 6 | 0 | 6 | 8 | `desired-speed`, `facing`, `forward-gait`, `ladder`, `move-intent`, `navigation-jump` |
| N4 | 8 | 0 | 8 | 13 | `advance`, `danger-response`, `enemy-search`, `hunt-and-kill`, `investigate`, `investigation-scan`, `patrol-order`, `search`, `sleep-shuffle`, `sleep-wake`, `stand-guard`, `wander` |
| N5 | 8 | 0 | 9 | 11 | `aim`, `attack-admission`, `attack-delay`, `attack-hold`, `attack-roll`, `bolt-range`, `duel-fire`, `fire-lane`, `navigation-fire`, `switch-weapon`, `track-shoot`, `weapon-range` |
| N6 | 2 | 0 | 3 | 7 | `group-contact`, `group`, `reserve`, `scout-arrival`, `scout`, `squad-order`, `transfer` |
| N7 | 2 | 0 | 2 | 4 | `follow-route`, `leader`, `match-player-weapon` |
| N8 | 2 | 0 | 4 | 8 | `confusion-speech`, `flee-voice`, `flee`, `pain-voice`, `pain`, `surrender`, `weapon-recovery` |
| N9 | 4 | 0 | 4 | 11 | `animation-events`, `beam-out`, `cinematic`, `corpse-removal`, `jump-order`, `noclip-order`, `orders`, `remove-order`, `touch-response`, `use-response`, `voice` |
| N10 | 12 | 0 | 12 | 13 | `grenadier-patrol`, `grenadier-pursuit`, `officer-loss`, `saboteur-cloak`, `sniper-obstruction`, `sniper-patrol`, `specialist-grenadier`, `specialist-sniper`, `spotlight`, `trooper-aggression`, `trooper-cover`, `trooper-pain`, `trooper-profile`, `trooper-pursuit`, `trooper-withdrawal` |
| N11 | 0 | 0 | 11 | 0 | `rocket-fire`, `rocket-flight-control`, `specialist-rocket`, `troop-engage`, `troop-flank`, `troop-kneel`, `troop-smack`, `troop-spacing`, `troop-target`, `tusken-patrol`, `tusken-reaction` |
| N12 | 21 | 1 | 35 | 35 | `droid-pain`, `droid-patrol`, `droid-profile`, `droid-speech`, `flying-sentry-use`, `flying-sentry`, `gonk`, `interrogator-death`, `interrogator`, `mouse-motor`, `mouse`, `portable-deploy`, `portable-target`, `probe-chatter`, `probe-drop`, `probe-fire`, `probe-height`, `probe-hunt`, `probe-idle`, `probe-ranged`, `probe-route-height`, `probe-spawn`, `probe-strafe`, `remote-pain`, `remote-patrol`, `seeker-acquisition`, `seeker-fire`, `seeker-pain`, `sentry-pursuit`, `specialist-astromech`, `specialist-remote`, `specialist-seeker-ai` |
| N13 | 10 | 0 | 15 | 9 | `assassin-repel`, `mark1-corpse-fire`, `mark1-death`, `mark1-fire`, `mark1-patrol`, `mark2-components`, `mark2-fire`, `mark2-patrol`, `model-overrides`, `saber-droid-patrol`, `saber-droid-power`, `specialist-assassin`, `specialist-mark1`, `specialist-mark2`, `specialist-saber-droid` |
| N14 | 11 | 0 | 12 | 11 | `animal-herd`, `animal-player-readiness`, `creature-profile`, `howler-contact`, `howler-leap`, `howler-pain`, `howler-patrol`, `howler-pursuit`, `howler-sonic`, `mine-monster-contact`, `mine-monster-pain`, `mine-monster-patrol`, `specialist-howler`, `specialist-mine-monster` |
| N15 | 0 | 0 | 17 | 11 | `rancor-attack`, `rancor-breakable`, `rancor-contact`, `rancor-pain`, `rancor-pursuit`, `rancor-roar`, `sand-emergence`, `sand-pain`, `specialist-mutant`, `specialist-rancor`, `specialist-sand-creature`, `specialist-wampa`, `wampa-attack`, `wampa-contact`, `wampa-pain`, `wampa-pursuit`, `wampa-roar` |
| N16 | 0 | 0 | 6 | 4 | `boba-flame`, `boba-knockdown`, `boba-pain`, `boba-weapon`, `jet-cycle`, `jet-jump` |
| N17 | 7 | 0 | 6 | 11 | `civilian-default`, `cultist-profile`, `galak-dying`, `galak-gloat`, `galak-laser`, `galak-movement`, `galak`, `specialist-dispatch`, `specialist-kothos-retreat`, `turret-enemy`, `walker-component-pain`, `walker-pursuit` |
| N18 | 1 | 0 | 3 | 3 | `mp-flight-stop`, `server-saber-toggle`, `server-wampa-combat` |
| N19 | 0 | 0 | 0 | 0 | Integrated qualification |

### N0 actor initialization

**Source comparison.** Traced Raven 85f5846 and d71d53e against OpenJK 260c59c2. The Outcast arena has neither NPC_Think nor an ET_NPC actor. Its bots retain player commands. The Academy arena has four non-vehicle retail placements across Desert, Korriban and Hoth, using Rancor, Wampa and R5-D2. The role and skeleton determine the generated model. The actor title and loaded mode select the command owner.

| Decision | Source and implementation | Check |
|---|---|---|
| Profile and team | NPC_stats and NPC_ParseParms feed [NPCProfileFields](../../src/tools/q3converter/Q3NPCProfile.h "NPCProfileFields"). The native adapter retains source identity, team, opponent team, rank, speed, ratings, sight and half vertical FOV. A weapon list and the last valid selection have different meanings. [ExportArenaNPC](../../src/tools/q3converter/Q3ArenaNPC.inl "ExportArenaNPC") binds the model's own animation set, including the shared R2 rig for R5. | N0ProfileTest covers rank, bounds and repeated grants. Refresh converted profiles and check generated model aliases and mixed-title overrides before live qualification. |
| Starting equipment | NPC_spawn in Outcast runs NPC_SetWeapons for the team. Academy runs it only for WP_NONE. [InitNPCLoadout](../../src/game/jkx/ai/NPCLoadout.inl "InitNPCLoadout") extends the droid fallback introduced in 81616d48d. Team grants use 100 rounds, explicit Academy SP grants use the ammo maximum. MP starts the team iteration at saber, skipping the earlier baton. [PrecacheNPCWeapons](../../src/game/jkx/ai/NPCLoadout.inl "PrecacheNPCWeapons") feeds native weapon declarations, including reserves, before the first command. Mounted weapons remain vehicle equipment. | N0SharedTest covers flag precedence, Gran, officers, droids, Academy sidearm identity and the baton exception. Check physical weapon attachments, first fire and reserve changes on spawn. NPC_Jawa_Precache also registers chatter separately from weapon media. That voice bank remains an actor audio dependency. |
| Flight | Both campaigns require custom nonpositive gravity in FlyingCreature and positive world gravity for PM_GroundTraceMissed. [Flight](../../src/game/jkx/ai/Flight.h "FlyingCreature") accounts for native FlyMove retaining an orientation vector. Academy MP removes a vertical error up to 24 only for grounded radius checks. The pinned Outcast NAV_HitNavGoal uses full distance. OpenJK later added the height tolerance there. | Compile-time checks cover zero world gravity, native flyers and step bounds. Recheck aerial routes and fatal falls at N2–N3. |
| MP admission | [Event_Create](../../src/game/jkx/jk3mp/ai/NPCSpawner.cpp "jkxNPCSpawner::Event_Create") checks client zero for shy activation. [Event_BeginJK3MP](../../src/game/jkx/jk3mp/ai/NPC.inl "jkxNPC::Event_BeginJK3MP") retries solid occupancy before granting equipment, initializes health and gravity and delays the first AI tick. Chase and enemy search start enabled. The native AI snapshot supplies client pose and physics. The server alone runs ThinkJK3MP. No player slot, campaign post-spawn or second command stream is created. | N0MPTest covers admission, occupancy, map health, scaling and team inputs. N1–N9 own subsequent combat orders, specialist stages own class behavior and N18 owns the two-client late-join check. Hoth's mp/wander script and vehicle spawners need their respective script and vehicle owners. |

**Asset dependency.** Outcast NPC_BuildRandom assembles legacy Starfleet crew parts, including garren, crewfemale and crewthin. All four installed Outcast PK3s lack those model directories. Native model conversion owns the missing rig and skin inputs. Verify the referenced head, torso and lower parts and their color pairings before enabling the random profile. Academy MP compiles the corresponding block out. No ordinary Outcast character is substituted.

**Qualification boundary.** LLVM 23.1.7 Release linked the game, client, dedicated server and native test drivers. Fixture execution is queued for the N0–N2 batch. The converted actor definitions, live orders and client replication have no new gameplay credit here.

### N1 perception and alerts

The Outcast release 85f5846 and Academy release d71d53e place first contact in NPC_combat G_SetEnemy. The SDK keeps the target link. JKX checks admission, delegates the anger callback before chatter and recruits nearby allies only on first acquisition. SP suppresses calls during push. Academy arena does not. Replacement retains reaction clocks. N5 must check the firing consumers of attackDelay and roamTime. The SP damage observer keeps a one-second glance separate from changing enemy.

Both campaigns use actor body spots, bounded glass traversal, closer-player reconsideration and scripted look retention. Player interest points are map data from native conversion. Existing maps need reconversion to pick up new keys. Native light and joint samples and a fresh vehicle aim trace replace client caches. There is no separate retail lean offset. Alert renewal follows OpenJK's corrected Outcast debounce rather than repeating the release's missing deadline write. Thrown sabers use active blade length. Death and anger listeners resolve safe references before recruitment. No active knockout damage producer was identified.

Academy MP isolates server events by instance and preserves the slot rule for competing senses. Acquisition and retention apply distinct team checks. Creature replacement, forced march and diversion use server state. Outcast MP uses the bot scan instead. Both bot paths separate the quantized cone and solid origin ray from the retained opponent eye check. Creature specialists still own corpse interest and roar/grab phases. Academy MP stealth and temporary gaze remain blocked on humanoid profile import, specialist dispatch and replicated look ownership. Check partial suspicion before acquisition and repeat a greeting across enemy acquisition on a connected observer.

N2 batch checks cover cone boundaries, alert ranking, contact suppression, gaze expiry and reconsideration. Vulkan checks at N9 must exercise ally recruitment, obstruction, replacement and temporary gaze on the staged campaigns and server-controlled acquisition in both arenas. No fresh gameplay credit.

### N2 goals routing and steering

Raven 85f5846 and d71d53e assign chase targets directly. NPC_ClearGoal clears the temporary target, checks a previous reference and refreshes the deadline. The unused NPC_SetGoal stack push has no active caller in these pins or OpenJK. Keep authored script goals separate. Outcast MP has no ET_NPC thinker. Its bot route system remains independent.

Outcast SP and Academy MP use checksum-qualified WPG2 data or reconstruct ranks in source order. Link combat points after spawn and consume the Outcast nearest-point cost after testing physical reachability. Arena graph rebuilds wait beyond 400 ms and remain instance-local. Academy SP disables SAVE_LOAD in g_navigator. Build the graph from persistent map markers, reject invalid hull classes and charge remembered dangerous edges to the observing actor alone. After 50 ms ticks the penalty decays over ten seconds. AAS supplies normal walk links. Recheck authored edges with current hull traces in place of a serialized failed-edge cache. Moving geometry is evaluated at traversal. The spatial search uses native lists and keeps node handles distinct from edge projections.

Academy SP uses the SafeToGoTo check and duration timers, steering around obstructions and retaining the chosen side. Animal groups use native steering and AAS. Both nav goto forms retain marker height and facing. Outcast SP and Academy arena share blocker dancing and sidesteps, including the unusual greater-than-negative-fifty branch. The arena uses per-server commands and translates gait into local animation displacement. Original Outcast applies the step test to saber users. Later OpenJK exempts them, as Academy MP does.

On a failed bypass, the real blocker reaches PushBlocker before the timed movement projection. OpenJK codemp excludes all client slots. The original release only protected slot zero. JKX preserves the maintained client exclusion, and player commands and network formats stay unchanged. See [the command boundary](jkx-player-source-inventory.md#n2-arena-blockers).

N9 Vulkan checks must compare an open and reblocked doorway, adjacent and hazardous paths, campaign companion recovery, and authoritative creature movement with observers. Check both arena client slots for unwanted displacement and capture a failed sidestep against another NPC. No new gameplay verification is assigned here.

The N0–N2 Release batch linked game module SHA-256 `98a3b4842a80645b0fae8103a45f1a82327fc6f5ac34d56ca74b2c6a781263ba`. Five native executables exited successfully. Combat policy includes the N0–N2 actor, contact, timer, clearance, region, danger and sidestep assertions. The converter BSP and Raven text fixtures, tactical AAS and monster navigation core suites passed. These checks cover isolated decisions and native navigation facilities. They do not prove map-specific movement, combat behavior or client replication.

### N3 movement and traversal

Source review and implementation. The NPC paths cover Outcast SP and Academy SP and MP. Outcast MP submits player commands through StandardBotAI and has no NPC movement owner. This extends the N2 route handoff in 5802e65e4. Campaign stair handling from 4d59dcc09 stays with the player and native walk IK.

- In 85f5846 and d71d53e, NPC_CheckCombatMove separates a watched target from travel. The Q4 seek point feeds [UpdateMoveIntent](../../src/game/jkx/ai/Locomotion.inl "jkxNPC::UpdateMoveIntent") after SP backpedal substitution or before MP axis conversion. Outcast SP and Academy MP approach a walk in 50 ms increments. Academy SP uses STEER seek and arrival in the new navigation build. The retained ClientAlterSpeed definition alone would give the wrong owner. The arena preserves mechanical exceptions to the run multiplier. Existing actor dictionaries carry the acceleration clock through save and restore.
- [UpdateAngles](../../src/game/jkx/ai/Facing.inl "jkxNPC::UpdateAngles") consumes the goal after Q4 lock and turn checks. Raven and OpenJK use short-angle commands, a 50 ms step and a 60 degree per second base. Academy SP has weapon and rocket overrides. Q4 watch and animation controllers keep ownership of locks and head motion. No independent aimTime producer or generic facing-complete event was inferred.
- NPC_LadderMove only commands vertical travel toward a higher goal or when descending off ground. In Academy MP, PM_SetWaterLevel retains the contents only for a point also in MASK_WATER. The native converter preserves world ladder planes separately from solid geometry and weather. Q4 traces resolve the resulting delta. The installed 45 Outcast and 61 Academy BSP shader tables contained no ladder flag. Check direction, grounded descent rejection and the MP mask in the N3 fixture. Live traversal needs an authored ladder volume.
- Outcast keeps Jedi_TryJump chase and hilt paths. Academy AI_Jedi has disabled chase calls at d71d53e lines 5800 and 5841. Use the live blocked-route and saber recovery callers instead. [TryJumpEdgeJK3](../../src/game/jkx/jk3sp/ai/WaypointJump.inl "jkxNPC::TryJumpEdgeJK3") checks nearby landing points, backup, arc obstruction and retry. A jump-pad impulse postpones landing recovery. The Howler shares trajectory scheduling while retaining its own attack and target limits.
- Academy MP changes Wampa gait by distance and visibility. Rancor keeps its walk. The server and remote cycle paths use the existing BodyBlendMP policy without snapshot additions. Preserve the earlier [SP contact observations](#forward-gait-blends) and maintained OpenJK rate cap. No foot-contact credit follows from these clip or velocity changes.

Pending dependencies and checks. The Academy MP roster and server Jedi owner must supply humanoid saber actors and held-victim gait requests before testing style transitions and a jump toward a blocked enemy or dropped saber. The animation and IK owner needs a calibrated reference pose for each eligible MP rig. Compare server and client low-stance drift against retail. For both campaigns repeat the 64 ms contact windows and boot penetration measurements on Kejim with the new velocity policy at N9. No unsupported creature rig inherits humanoid IK.

N3–N5 fixture batch pending for speed, control, facing, ladder direction, jump eligibility, retry and gait. Vulkan gameplay remains pending at N9.

### N4 investigation patrol and pursuit

Compared Raven 85f5846 and d71d53e with OpenJK 260c59c2. Traced alert ownership (b7bb83716), linked orders (5802e65e4), locomotion (c4b80e88a) and trigger touch (460f1dd2b) through the warm resolver and state registrations. Outcast MP has no corresponding autonomous NPC dispatch.

- Both campaigns use the classic scan for range, PVS and directional hiding. Extended search bounds the spatial scan to 256 candidates, considers alerts and respects valid locks. Confusion retention differs by title. The active chase decision runs on losing a concealed opponent inside weapon range outside PVS. JKX remembers the reachable node per pursuer and target spawn identity, then uses the existing temporary search and native AAS. The detached HuntAndKill, Move and Run routines have no active dispatch. Allied infantry patrol checks for a replacement before the vigilance deadline scan. Leader loss admits a hit-assigned enemy before the guard draw.
- SP trigger conversion preserves radius-only volumes and facing, including vertical directions. MultiTrigger tests the unleaned eye and firing state on touch. Per-think clearing prevents stale concealment. No matching trigger was found in the 106 BSPs inspected, so the converter check uses synthetic geometry.
- Generic sleep polls minor sight through State_WaitOrder at 100 ms or 50 ms for eligible hard saber actors. Troopers hear discovered sounds, check LOOK before the awake slot and retry sight during the shuffle without another LOOK gate. Investigation looks toward the disturbance, ahead and then to either side. Released Outcast polls during investigation even where maintained code gates the check. Academy suppresses direct acquisition and danger during confused investigation, but can investigate another alert. Compare AI_Stormtrooper at 404/740/898/917 and 418/856/1027/1046 respectively. Academy armed danger rolls one short flee in eleven, otherwise a two-second duck. Outcast uses the longer retreat and feeds danger into music. Q4 owns posture and movement execution.
- Academy MP Wampa server orders prefer cinematic (32), search (2), then wander (1). Search checks classic replacement and wander uses extended sight. Neighbors and home stay instance-local. Campaign reload is inactive here. A server restart spawns a fresh actor. The nine remaining arena outcomes have individual owners and checks in the register. They require MP script orders, infantry and follower dispatch or specialist lost-target handling. The arena hiding trigger writer is commented out, but Galak lob velocity also uses hiddenDist in maintained NPC_AI_GalakMech.c. Trace that writer before closing the hunter case.

Incremental Release compilation passed. Run N4 shared, campaign and server policy fixtures and the directional trigger conversion check with N5. Check native movement, alert recovery and script interruption on Vulkan at N9. No live result claimed here.

### N5 positioning weapon choice and firing

Compared the original Outcast 85f5846 and Academy d71d53e game and server sources with OpenJK 260c59c2. Traced the scripted movement entry (379d78966), NPC firing extraction (ba2611d76 and 679858f09), pickup ownership (79a5f386d), initial loadouts (d396e47fd) and persistent search (e11f87c2b) through the warm resolver. JK2MP bots use player commands and have no corresponding NPC dispatcher.

- Both campaigns keep the scripted goal and its completion in native movement. [UpdateNavGoalCombat](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::UpdateNavGoalCombat") checks the current entity, arrival, LOOK and existing opponent. The classic attack roll belongs to its actual behavior callers. The default attack dispatch uses the infantry fire lane. A forced march or cinematic keeps its separate script firing owner.
- Persistent search calls [RunAndShootSP](../../src/game/jkx/ai/Squad.cpp "jkxNPC::RunAndShootSP") on a lost node. On acquisition only Outcast immediately shoots, while Academy returns to default after its alert poll. Temporary searches resume the prior behavior. Neither campaign dispatches the standalone StandAndShoot or CheckCanAttackExt. No new pursuit was inferred from the unwritten miss counter.
- [CanAttackEnemy](../../src/game/jkx/ai/Attack.inl "jkxNPC::CanAttackEnemy") samples an aim offset, tests visibility and facing, retraces one pane, checks friendly and explosive obstructions, and scales aggression before the shot deadline. Q4 accepts or rejects the animation action. NPC enemy attack debounce supplies the threat cue. Shot timing and ammo consumption follow actual weapon release. [RecordShotSP](../../src/game/jkx/ai/Attack.inl "jkxNPC::RecordShotSP") separates the next input from the observer deadline. Outcast uses fixed burst recovery. Academy draws shot jitter before debounce jitter and preserves the bot laser exception. Saber allies use the earlier FirstContactDelay distance rule. The secondary commando pistol attachment is still missing. N10 must supply it and check the four to twelve shot branch.
- [ChangeWeaponSP](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ChangeWeaponSP") cancels charges and both pending E-11 event queues, clears burst count and shot time, and leaves reserve lookup to the shared ammo pool. Script grants replace inventory. A pickup only equips an unarmed NPC in the releases. OpenJK Academy later changed that choice. HaveWeapon's preference loop is disabled. Compare a switch away and back before a follow-up with a normal uninterrupted four-shot sequence.
- NPC_CheckAttackHold executes, but no normal command can arm the timer. The only positive assignment in NPC_combat.cpp (Outcast 686, Academy 878) and codemp NPC_combat.c (723) is inside a disabled saber case. ChangeWeapon writes zero. The active last-command copy clears attack buttons. The three held-input outcomes are inactive. Independent weapon charge and burst schedules remain active.
- [RangedWeaponDistance](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::RangedWeaponDistance") serves both campaigns and Academy server search. Positive profile shootDistance wins and now survives native conversion. Saber pursuit and immediate reach differ. Alternate disruptor range extends to 4096 and only Academy campaign applies this to the Tusken rifle. IdealDistance belongs to the detached hunt routine. Existing converted profiles need regeneration to receive the new field.
- [AttackRollJK3](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::AttackRollJK3") checks the final 250 ms of a forward roll. Direct attack takes precedence over NPC rank, difficulty and target checks. Native hull and support traces gate voluntary running or landing rolls. The shared saber controller checks the maintained noRollStab hilt veto. New controls check the reserve without deducting a player cost from the NPC.
- CalcEntitySpot uses the current animated eye centered over the NPC hull, with the walker height offset only on a valid sample. The chest lane and current weapon muzzle remain separate. [GetBoltPosition](../../src/game/jkx/combat/BoltRange.h "GetBoltPosition") resolves converted weighted tags before the joint fallback. It replaces the former Howler-only Bolt helper (16129531f436) and shares the hit-marker transform with kick and grab contacts. Kyle's normal hand limit is inclusive at 72 and the pain test strict at 88. The range policy moved from JediTactics.h (105c97c93596). The Howler has no left-hand bolt. The damage query uses actor origin and the shake samples Tongue01. N15 must still check Wampa and Rancor hand, smash and bite contacts against the 128-entity broad phase in both Academy modes.
- JK3MP R5, Wampa and Rancor profiles cannot exercise portable ranged combat. Check the eight recorded server dependencies with armed infantry, specialists, emplacements and script orders once their dispatch exists. A shared SP helper alone does not close an MP firing outcome. Player snapshots and SP save layouts are unchanged.

Incremental Release compilation and affected translation unit diagnostics passed. At N9 check both campaigns during moving fire and weapon recovery, Academy roll interruption and howl distance, and the arena range and moving contact consumers under Vulkan. Source review does not certify playback.

### N3 to N5 fixture batch

Release source through `2fbc18feb`, including `c4b80e88a` and `e11f87c2b`. The client, dedicated server, game DLL and affected native targets compiled with LLVM 23.1.7. Fresh resolver diagnostics reported no errors across twelve affected translation units. All five native programs returned zero. The combat policy target also compiles the N3, N4 and N5 static assertions. Q3 BSP and Raven text cover conversion, and AAS tactical game and monster navigation core cover underlying routing. None of these runs started a map.

| Block | Scope | Passing fixture evidence | Pending N9 Vulkan check |
|---|---|---|---|
| `npc.desired-speed.sp.n3`, `npc.desired-speed.mp.n3` | Both SP, JK3MP | N3SharedTest checks the 79/80 arrival boundary and signed command scaling | Compare progress through a turn and final stop |
| `npc.navigation-jump.sp.n3` | Both SP | N3SPTest checks pursuit bounds and vertical limits | Inspect takeoff and landing contact |
| `npc.facing.mp.n3` | JK3MP | N3MPTest checks per-command turning limits | Trace a server actor moving between nodes |
| `npc.enemy-search.sp.n4` | Both SP | N4SharedTest checks strict distance and dot thresholds. Q3 BSP exercises authored hiding trigger output | Check replacement when a hidden opponent leaves PVS |
| `npc.danger-response.sp.n4` | Both SP | N4SPTest checks threat ownership and reaction branches | Compare retreat and timed duck recovery |
| `npc.search.mp.n4` | JK3MP | N4MPTest checks 1023/1024 squared distance and 23/24 vertical boundaries | Check search arrival, wait and reacquisition |
| `npc.navigation-fire.sp.n5` | Both SP | NPCFireTest checks removal, arrival and LOOK with or without a target | Interrupt a firing move and inspect its pending shot |
| `npc.track-shoot.sp.n5` | Both SP | JK2CombatPolicyTest checks temporary versus persistent search and invalid arrival | Observe first action after acquisition |
| `npc.weapon-range.sp.n5`, `npc.weapon-range.mp.n5` | Both SP, JK3MP | N5SharedTest checks authored override, scoped ranges and blade reach. N0ProfileTest checks native export | Verify acquisition at the authored limit |
| `npc.attack-admission.sp.n5`, `npc.attack-delay.sp.n5` | Both SP | N5SharedTest checks aggression, shot deadlines, jitter and laser exception | Inspect same-frame action acceptance and burst completion |
| `npc.switch-weapon.sp.n5` | Both SP | Build only for queue cancellation | Switch away and back mid-burst and inspect attachment, ammo and late shots |
| `npc.attack-roll.sp.n5` | JK3SP | N5SPTest checks rank, difficulty and target boundaries | Observe forward roll, stab and interruption |
| `npc.bolt-range.sp.n5`, `npc.bolt-range.mp.n5` | Academy | N5MPTest checks marker counts and contact selection, plus SP grab thresholds and howl radii | Compare moving hand and foot contacts. Creature checks depend on N15 |

JK2MP remains a player-command regression case for shared contacts. Full inventory and sourcemap validation remain scheduled at N9.

### N6 squads formations and reservations

Five of twelve outstanding intake outcomes now have campaign implementations. Seven require Academy MP enemy infantry. Outcast MP uses player-slot bots and has no corresponding NPC group dispatcher.

- **Order and contact** (`npc.squad-order.sp.n6`, `npc.group-contact.sp.n6`). Raven 85f5846 and d71d53e and the OpenJK SP trees use the enemy node at both ends of AI_SortGroupByPathCostToEnemy. Equal costs retain collection order. Late recruits append. AI_SetClosestBuddy includes the observer, so the first integer squared distance of zero wins. The speech consumer is commented out. [CombatSquad](../../src/game/jkx/ai/Squad.cpp "CombatSquad") derives the order and the diagnostic computes the buddy on demand. [UpdateSquadContact](../../src/game/jkx/ai/Squad.cpp "jkxNPC::UpdateSquadContact") runs after the commander. PVS alone updates personal contact. Sight refreshes the group position even outside the firing cone. Weapon safety and a clear muzzle lane update the shot clock separately from attack cooldown.
- **Travel and arrival** (`npc.scout`, `npc.scout-arrival.sp.n6`). The earlier implementation in 914cc800c applied Outcast proximity to Academy troopers. Outcast pursues the last report after ten seconds. Academy checks connectivity and passes the current enemy position after seven. No region graph imposes no veto. [AssignManeuver](../../src/game/jkx/ai/Squad.cpp "jkxNPC::AssignManeuver") samples the stop permission once per eligible order. Flanks and clear covered positions must finish. [CheckScoutArrival](../../src/game/jkx/ai/Squad.cpp "jkxNPC::CheckScoutArrival") uses native goal arrival, LOS permission, retreat and transition timers. Academy troopers wait 8–15 seconds before roaming again. Snipers and grenadiers retain the 100-unit sighting rule for scouts and shorter pauses. Native AAS and hull checks remain authoritative for physical arrival.
- **Reservations** (`npc.reserve`, `npc.transfer`, `npc.troop-flank`, `npc.specialist-bounty`). The two saved spawn IDs must agree after restore. A completed movement order gives up movement control. Occupancy persists while holding the point, including an Academy early sight stop. Script takeover, hidden or dead actors, changed targets and invalid claims release the reservation. Failed routes exclude the failed point. Outcast hands off only after the recipient gets a route and preserves the original scout timer read/write mismatch. Academy retains the transfer definition without an active SP caller. Boba Fett and troop flanks use the same claim rules. No save or wire layout changes.
- **Arena dependency**. In d71d53e and OpenJK codemp, NPC_RunBehavior sends the Wampa, Rancor and R5 profiles available since d396e47fd outside enemy infantry. NPC_AI_Stormtrooper supplies the group, commander, transfer, arrival and contact consumers. AI_UpdateGroups has no group to update until a producer runs. The Academy arena converter and server NPC dispatcher own the missing armed infantry profiles and behavior. Check two eligible same-team troopers with a common enemy, disable groups globally and per actor, compare order and contact clocks, lose sight, block a scout, contend for a reachable point, then transfer and finish the route. No arena credit for campaign code.

**Qualification**. Incremental Release builds and fresh clangd diagnostics passed. N6SharedTest, N6SPTest and N6ScoutTest compile the shot, buddy, weapon, ownership, transfer and arrival boundary assertions. Run the fixture batch at N8. At N9 compare both SP titles under Vulkan with two troopers, a blocked muzzle, a disappearing opponent and interrupted reservations across save/load. Inspect ST_SQUAD and ST_SCOUT_STOP alongside actual routes, timers, point IDs and combat resumption. MP regression checks remain separate. No live evidence claimed here.

### N7 following and scripted routing

Four campaign outcomes implemented at source. Academy MP gains the active NAVNEW branch. The flyer branch and three leader outcomes still depend on missing actor dispatch. Outcast MP has no corresponding NPC navigator, follow behavior or cinematic weapon matching in CODE-mp. Player-slot bot commands have separate owners.

**Travel** (`npc.follow-route.sp.n7`). The 75e01ec50 short-link and step-descent fixes and 5802e65e4 authored routes remain in the native path. In 85f5846 and OpenJK codeJK2, NPC_GetMoveDirectionAltRoute faces the goal when macro navigation fails. The older NPC_GetMoveDirection used by ImperialProbe_Hunt tries one macro route if another body defeats the straight approach. [FlightRouteJK2](../../src/game/jkx/sp/ai/Route.inl "jkxNPC::FlightRouteJK2") feeds direction back to the existing velocity owner. In d71d53e and OpenJK code, NPC_MoveToGoal tries STEER then NAV::GoTo(entity), finally stopping steering. [LastRouteGoalJK3](../../src/game/jkx/sp/ai/Route.inl "jkxNPC::LastRouteGoalJK3") checks the target and marker lifetimes before using a remembered endpoint. Reaching it cannot complete the live goal. JKX keeps Q4 AAS, floor support, native collision and route caches. A failed campaign route holds its order instead of picking a wander direction.

**Orders**. Both Q3_SetNavGoal paths look up a tag before a named entity. Outcast waits on either. Academy only installs the task for a tag. Both cancel prior orders on explicit null. JKX wakes the previous waiter without emulating the unconsumed Outcast task on null. The translated join API distinguishes names, so simultaneous replacements with the same name still require distinct task handles in the ICARUS translator. Check with two waiters and two identical orders. Academy retries a missed scripted jump while the marker task is pending. Outcast protects launch from knockback and finishes on landing. A temporary obstruction retries through the 9b1bb3be2 watchdog, including a direct or authored route without AAS. Test platform arrival, interruption, noclip completion and a pending save/load separately.

**Equipment** (`npc.match-player-weapon.sp.n7`). NPC_Begin enables matching on Outcast kyle or Academy player. ClientThink updates outside the camera until Q3_SetWeapon takes over. [MatchPlayerWeaponSP](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::MatchPlayerWeaponSP") preserves each title's weapon limit, pistol fallback, single-weapon inventory and initial saber state. The converter emits npc_type for the three Kyle and three Jaden doubles. Regenerate the actor definitions before checking those assets. Stock doubles have a single hilt. Independent offhand blade travel on custom doubles requires the NPC saber presentation owner and a two-hilt switch check.

**Academy MP** (`npc.follow-route.mp.n7`). The server's R5, Wampa and Rancor callers enter NPC_GetMoveDirectionAltRoute in d71d53e and OpenJK codemp. [FollowRouteJK3MP](../../src/game/jkx/ai/Waypoints.cpp "FollowRouteJK3MP") scores endpoint pairs, shares target holds within an instance, and keeps cost probes separate. NAVNEW retries the actor's own node and remembers body failures. Patched alternate routes confirm body blockage and recheck failed edges after 1–2 seconds. Q4 owns collision and physical movement. The older NAV_MoveToGoal path needs N12 server probe, remote, seeker or sentry dispatch. Check an unseen opponent around a corner and a body on the direct approach. The three `npc.leader` outcomes require a supported server follower with leader assignment. NPC_spawn leaves automatic following commented out. The original SET_LEADER warns, later OpenJK supports assignment. Beast dispatch precedes ordinary following even after charm. Check an armed follower's distance, alerts, enemy adoption and leader death.

**Qualification**. Release client, dedicated server, game DLL and affected native test targets compiled after correcting the saber header include order. Fresh resolver diagnostics found no errors in eleven changed translation units. N7RouteTest, N7SharedTest, N7SPTest and N7MPTest cover recycled IDs, goal and jump precedence, equipment limits, endpoint costs and failed route deadlines. Run grouped fixtures at N8. At N9 use Vulkan to check Jan and Rosh across obstructions, combat, missed landings and return to follow. Compare the doubles before and after script weapon takeover. Inspect two arena chasers sharing an obstructed target and a recycled slot. No live result claimed here.

### N8 pain and recovery

Raven Outcast 85f5846 and Academy d71d53e place NPC_GetPainChance, NPC_CheckAttacker and NPC_SetPainEvent beside NPC_Pain in NPC_reactions. The corresponding OpenJK SP and arena paths retain the separation of flinch, retaliation and callback. JK2MP has no actor dispatch here. Its bots are clients. JKX previously passed the hit to Q4's replacement heuristic and inherited hit-size audio, including after the campaign callback work in d32e61552.

* Both campaigns keep a living enemy except in a saber duel. The last difficulty roll remembers the victim on the **player**. Academy resolves a controlled gun to the operator. [Pain dispatch](../../src/game/ai/AI.cpp "idAI::ReactToHit") separates response from the sound and pose decision. Check self, friendly and locked hits, an occupied and empty turret, a dying target and the low-health flee override. The current damage definition is scoped to the virtual pain call and restored on nested damage.
* [Pain voice](../../src/game/Actor.cpp "idActor::PlayPainSound") uses post-hit health, the script voice task, impact death and a half-second audio deadline. SP plays pain100 below a quarter health, Academy MP plays pain25. The native actor emitter carries the result. A completed or interrupted scripted line releases the channel. Both R5 variants use the same arena-owned four-sample bank. No change to snapshot fields.
* The shared confusion decision chooses alert variants 2–3 before investigation variant 1. [Campaign telepathy](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Confuse") resets suspicion independently of playback. [Academy MP](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::ForceTelepathy") checks the direct NPC before player scanning. Only the server knows the NPC side. Test hostile Wampa confusion and charm versus a non-organic diversion and verify client correction. The installed Wampa bank has no numbered confusion lines. Check speech on an organic arena actor with a complete bank once the arena importer supplies one.
* The Academy Jawa flee decision takes its random draw before the two-second gate and voice task. The installed Academy base archives contain chatter but no sound/chars/jawa/misc/ooh-tee-nee.wav or MP3 equivalent. Actor conversion needs the original sample and a bound Jawa profile to qualify audible playback. No substitute is selected.
* Arena Rancor and Wampa have their own retaliation, roar and flinch paths. R5 reacts to DEMP, rolls its spin or head-loss response, then invokes ordinary pain and paintarget. N12 needs separate head material and component FX. The current head and torso share body_r5d2.tga. Verify visible detachment, smoke and sparks after the component import. Test beast pain during capture against the specialist victim owner.
* The arena spawner currently supplies beasts and R5. The class returns in codemp/game/NPC.c precede enemy infantry behavior. Arena NPC conversion and dispatch must supply an armed infantry actor before NPC_StartFlee, NPC_CheckSurrender or NPC_CheckGetNewWeapon can run. Check a contested drop, a goal disappearing in transit, heavy weapon and airborne rejection, death and cleanup. Do not apply infantry policy to a beast or player-slot bot.

The current generic flinch check covers the Galak shield and health threshold. The specialist owner must expose the private antenna-hit state before the low-health component exception can be checked independently. Jedi retain their own pain override.

**Qualification**. N8SharedTest, N8SPTest and N8MPTest cover decision boundaries. N9 retains staged Vulkan checks of the actor callbacks, voice interruption, recovery, death and arena replication.

### N6-N8 grouped qualification

Release source 887449ae4 linked the game DLL, client and dedicated server. Fresh clangd 23.1.7 diagnostics found no errors in ten affected translation units including Q3Convert and the policy fixture driver. Staged formatting and whitespace checks passed. The affected sourcemap targets were rechecked against their callers.

The five native suites exited successfully. The JK2 combat policy driver includes compile-time N6 squad and reservation checks, N7 follow and routing checks and N8 pain, speech and retaliation checks. Q3 BSP, Raven text, tactical AAS and monster navigation core passed as supporting regressions. These results do not exercise emitted actor banks, audio playback, client correction, movement over a live obstacle or save restoration. N9 owns staged Vulkan validation and the full register check.

### N9 orders and replication

Campaign orders remain in the actor and native save state. Direct use shares the speech gate and checks scripted ownership before the idle response. Jedi patrol and activation now enter the same ceiling drop, with enemy acquisition confined to patrol. Outcast cinematic definitions preserve Kyle's identity. Academy preserves the player identity and pistol attachment. Neither pinned campaign nor OpenJK calls BeamOut, the sole producer of Disappear. This inactive effect is separate from death.

State_Dead hands native body simulation to the NPC retirement checks. Class and title determine the pad, early droid hiding and final delay. Recheck script, item, holder and vehicle ownership before retirement and defer visible campaign bodies where required. The retail effect switch produces no particle. Check Academy MP failed death animation collision timing and monster-held victims against the specialist capture owner before closing that branch.

Academy MP selects authored behavior slots on the server. Cinematic orders return before autonomous selection. Removal retains the slot-zero visibility test. Use accepts other human slots following OpenJK, unlike the release slot-zero gate. Direct contacts and movement contacts feed the server goal and hostility checks. Speech has its own debounce. R5 uses its four chatter samples. Native conversion translates the supported animation sound events to Q4 frame commands. The specialist animation owner still needs the Rancor attack clips and their effect events. ArenaUseScript needs navigation goal and state operations for raised jumps and collision-free travel. Behavior names alone cannot reproduce those setters. Check surrender and forced march when armed arena infantry can produce both states.

For player.network-pose the server supplies R5 gaze by spawn ID on change and refreshes an active target after 500 ms. Replicas resolve the head locally. Native snapshots continue to transport movement and animation. Check humanoid spine and neck on a converted MP humanoid. JK2MP has no corresponding autonomous NPC spawn path. Its bots retain player command execution.

Batch checks cover command priority, speech and touch eligibility, body timing, Kejim order reload, Jan, Rosh and late-joining arena clients. Source review alone gives no runtime credit.

### N9 clip paths

The dedicated server parsed an unquoted negative loop count as a separate token. Both R5 and Wampa lost the entire animation binding after the first invalid path. Quote locomotion and reaction paths in the native exporter. Check the actual server and late-join animation channels on both actors after regenerating the arena definitions.

### N9 cinematic travel

Both SP versions of NPC_BSCinematic move toward the active goal before the watch target overrides facing. The actor can therefore walk backwards while firing. In the Kejim fixture the leg clip continued after its blended horizontal root delta reached zero. UpdateMoveIntent now continues the steering command for scripted backward walking and running with a watch target. Keep the march, full-body, death and nonmovement guards. Neither MP movement path uses this SP exception.

The full scan also revisited callers of ReadAnimationSounds, KyleCanDoGrab and TryJumpEdgeJK3. Existing campaign calls retain their default arguments. The resolver reported library and template dependency differences in unchanged damage, spawn, save, inventory and saber bodies. These are binding reviews only. No additional behavior credit.

### N9 grouped qualification

Release client and server with Vulkan clients, muted 1280×720 on the secondary display, isolated profiles and the existing staged maps. The linked and staged game DLL SHA-256 matched at each pass. The arena and initial campaign batch used `806FC16B6B8CAC18D054EACFE8F6E1BE89B8B25B4FB49A787A5E7FBEB050725C` after the converter fix. The final SP correction used `6F36F32CD5E5B98D5156B6DC6A733DA1776CBC0BD47EC7264C3D0754D60E7101`. No MP simulation changed in the latter pass.

| Scope | Check | Result and limits |
|---|---|---|
| All variants | Combat policy including N9UseTest, N9CorpseTest and N9MPTest, BSP, Raven text, tactical AAS, monster navigation and saber sweep | Six native fixtures passed. Body timing, speech gates, order selection and gaze refresh have decision coverage. No live held-corpse test. |
| JK2SP | Kejim Post search reload, escort, generator, scripted removal | Jan resumed movement through waypoint 209. All six actors spawned, five received orders and three fired including the officer on the repeated run. Removal waited in PVS, survived cancellation and fired target3. The generator fixture now starts above the floor and follows the current movement speed through the dogleg. |
| JK2SP | Kejim Post cinematic order and escort after the travel fix | Backpedaled 175.6 units facing Kyle, with five shots moving and twelve at the mark. Jan resumed following for 194.5 units after waiting and stayed on the platform during noclip. |
| Both SP | Pit direct use with Jan and Academy Kyle | One voice reply each, unchanged speech deadline across repeated presses and exactly one script callback after cooldown. Trim echo line endings before comparing markers. Muted runs establish event delivery only. |
| JK3SP | Yavin1b companion reload and saber tree sequence | Rosh retained follow state and Bryar. In the final crossing run he reached (1277.56, -3626.71, 278.55) and retained position on reload. Both trees retained their authored rotations. |
| JK2MP | FFA Raven with two local clients | 39 and 19 HUD samples matched across playing, scoreboard, scaling and Stock checks. This is a player regression check. |
| JK3MP | `jkx_npc_replication.py` with a dedicated server and two clients | A temporary fixture uses Pit contact geometry with R5 and Wampa. Server Wampa travel spanned 115.31 X units and client one observed 96.94 after joining. Both replicas matched actor identities, animation channels, start clocks and positions within the fixture tolerances. The late Wampa sample matched frame 5. No client AI trace. |

The N9 clip export regenerated the four arena profiles from retail. Of the 190 initially staged files, 186 were new and four campaign definitions were refreshed. Regeneration after quoting changed only the arena declaration. The authority test checks animation clocks independently of the selected gait. A short pursuit can show idle while translating, and one trial followed a target off the platform. N15 and N18 should trace Wampa gait selection and ledge safety with appropriate arena navigation. Neither the gaze joint transform nor a full scripted arena mission was qualified here.

The full resolver scan and final incremental recheck covered 6,730 targets. The latter queried 396 affected or previously changed targets and retained the same scan for unchanged source. The dashboard uses the final resolution set with zero invalidated reviews. The four-reference inventory reported 2,061 files and no issues.

### N10 infantry and officers

The N10 intake has 37 open outcomes across 15 responsibilities. JK2MP has no corresponding campaign infantry dispatch. N10 reuses the N5 weapon-release path and N6 combat points. It does not route bots through campaign AI.

- **Officer loss.** Outcast 85f5846 and OpenJK call AI_GroupMemberKilled before removal. [SquadMemberKilled](../../src/game/jkx/ai/Squad.cpp "SquadMemberKilled") handles membership once on first death. An ensign loss or higher affects morale. Surviving higher officers prevent panic. Otherwise the commander's death can trigger the separate flee or cover choice and two independent aim losses for grunts. [StartFleeSP](../../src/game/jkx/ai/Stormtrooper.cpp "jkxNPC::StartFleeSP") preserves the 3–5 second interval and script ownership. Academy SP d71d53e and OpenJK both comment out the callback body. No other live caller invokes ST_StartFlee, ST_MarkToCover or ST_AggressionAdjust there. Pain cover requests still operate. This supersedes the shared refresh-time penalty in the N6 path.
- **Patrol and firing.** Both campaign NPC_RunBehavior implementations send scoped disruptors and thermal or melee users to their respective specialist patrols. [CheckForEnemy](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::CheckForEnemy") separates a disturbance watch from a pursuit order. [RangedAttackJK3](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::RangedAttackJK3") now serves both titles despite its historical suffix. It preserves the separate melee stop and strike distances, visibility samples and the stationary sniper's last confirmed target point. Q4 owns collision, animation admission and actual release. Verify blocked firing lanes, point competition, grenadier retreat interruption, hold transitions and failed pursuit before claiming complete movement or combat. N6 tracking arrival now uses 16 units in Outcast and 100 in Academy.
- **Academy patrol.** [CheckEnemiesInSpotlightJK3](../../src/game/jkx/jk3sp/ai/Spotlight.inl "jkxNPC::CheckEnemiesInSpotlightJK3") traces the beam before considering the clipped box, first visible direct target and closest peripheral suspect. The comparison uses the squared-distance allowance from NPC_CheckEnemiesInSpotlight. Q4 enumerates actual entities in the current instance. The old PInUse test indexed by list position is not a Q4 entity identity. Check beam obstruction, suspect direction, speech and interrogation at the timer boundary.
- **Cloak.** Academy SET_SHIELDS changes permission. SET_CLOAK requests the timed transition. A stationary sniper can remain hidden past the minimum hold. Inspect the weapon skin after a late attachment, movement, electrical damage and restoration. The cloak fixture now issues an explicit release after the hold and checks ordering. The timer alone cannot prove decloaking.
- **Server authority.** Academy MP NPC_Begin selects the trooper pain callback after initial equipment, with the saber override taking precedence. The shared posture change precedes general pain, then the server requests pushed speech for zero damage. JK3MP is still partial until a real infantry profile can exercise that path. The Q3ArenaNPC converter currently has three non-humanoid rig families. Arena NPC spawning owns the missing portable humanoid loadout and movement. Server AI needs MP group formation, signed team membership, combat-point reservations and flee orders before the live codemp officer-loss, pursuit, patrol and fire paths can run. Check server selection and client pose after a later disarm, officer death and late join. Keep these cases missing until those consumers exist.

Qualification remains pending at N19. Run the N10 native policy cases and the Raven text fixture at the batch boundary. Use Vulkan for the Kejim officer, Yavin specialist and Academy arena probes. Verify that Outcast arena bot command selection stays independent. The Release link alone supplies no gameplay evidence.
The N5 second-pistol case belongs to Academy Reborn of at least RANK_LT_COMM, per NPC_spawn.cpp, rather than a saboteur with a commando name. N17 owns checking the left-hand weapon and NPC_combat.cpp's 4–12 shot branch on a matching profile. N15 owns the S9 creature exclusions. See 827f1101d, 0f0a705f7, 46912a3b2 and dabaff27b for the earlier firing, squad, pain and server-order boundaries.

The N10 gameplay stage links the Release game DLL, combat policy and Raven text fixtures with LLVM 23.1.7. Fresh resolver checks on NPC, NPC_Weapon, Stormtrooper, Squad, Q3Icarus and the policy translation unit reported no errors. Of 37 intake outcomes, ten now have source implementations, three are inactive, twelve remain partial and twelve await arena actor support.

### N10 infantry profiles

The Academy scene reader accepts ten infantry spawner classes. [AcademyInfantryProfile](../../src/tools/q3converter/Q3NPCProfile.h "AcademyInfantryProfile") applies the Raven flag order and preserves authored types for the spawners that consult them. The old launcher flag selects a ground trooper. Dedicated rocket troopers retain their shoulder light bit. Generic StormTrooper selection uses two native spawn variants and the existing retry event. No map identity or spawn position enters the decision.

[Duelists](../../src/tools/q3converter/Q3Duelists.inl "Duelists") adds sixteen profiles to the existing export jobs, preserving the original Yavin trooper definition and shared model bindings. Academy contains no swamp1 or swamp2 voice samples. The exporter reports those banks and omits the missing voice jobs. Check the conversion plan, then regenerate the duelist assets before staging an updated scene. Unknown explicit types are reported and skipped. No campaign map or lighting was regenerated for this source review.

The N0 profile fixture checks competing flags, authored overrides and unknown types. Check a delayed retry for stable identity, the two distinct launcher classes, commando equipment and the skin variants in the N19 batch. Outcast still needs the campaign runner to admit generic officer and swamp spawners outside the original Kejim selections. N18 owns the separate MP alias and armed rig path.


#### N10 qualification queue

Release client, JKX DLL and test builds passed. The combat policy, Raven text and native BSP executables each exited zero. The first two include policy and profile cases for this batch. The BSP check covers the existing reader. No live evidence is inferred from them.

| Blocks | Variants | Checked decision | Remaining check and owner |
|---|---|---|---|
| `npc.officer-loss.sp.n10`, `npc.trooper-cover.sp.n10`, `npc.trooper-aggression.sp.n10`, `npc.trooper-withdrawal.sp.n10` | JK2SP | Rank threshold, distance and aggression bounds | Squad owner to trace an ensign loss with and without a superior and verify both aim draws and first escape goal in Kejim. |
| `npc.trooper-pursuit.sp.n10` | JK2SP, JK3SP | Tracking radius and positive morale branch | Squad movement to check enemy collision, hold and failed point searches in each title. |
| `npc.sniper-patrol.sp.n10`, `npc.grenadier-patrol.sp.n10` | JK2SP, JK3SP | Different reaction windows | Check confirmed targets and suspect watch expiry in specialist patrol. |
| `npc.specialist-sniper.sp.n10`, `npc.sniper-obstruction.sp.n10` | JK2SP, JK3SP | Aim-scaled suppression deadline and crouch | Infantry combat to verify last-point fire, intervening ally, wall and competing reservations. |
| `npc.specialist-grenadier.sp.n10`, `npc.grenadier-pursuit.sp.n10` | JK2SP, JK3SP | Melee stopping distance and facing | Infantry combat to trace explosive safety and retreat before another throw. |
| `npc.spotlight.sp.n10` | JK3SP | Squared allowance, cone and suspect ordering | N11 rocket patrol to verify direct and obstructed beams before flight. |
| `npc.saboteur-cloak.sp.n10` | JK3SP | Permission and timing transitions | Specialist fixture to test movement, attachment, explicit release and an interrupted cloak. |
| `npc.trooper-profile.sp.n10b` | JK3SP | Alias priority and explicit type validation | Native export to verify assets, retry identity and the two voices on the regular pair. |
| `npc.trooper-pain.mp.n10` | JK3MP | Saber exclusion and callback selection | N18 to supply the armed rig and check pushed speech and replicated posture on two clients. |

### N10 infantry recovery

The 37 intake outcomes count only decisions open on entry to N10. This stage follows the two earlier N10 entries and retains their evidence. Source checks use Outcast 85f5846, Academy d71d53e8 and the corresponding OpenJK paths. JK2MP has no comparable campaign infantry dispatch.

- **Both campaigns**. `AI_Stormtrooper.cpp` movement and hold decisions feed [squad control](../../src/game/jkx/ai/Squad.cpp "jkxNPC::UpdateInfantryCombat"). Release an unreachable point and retire the retreat timer. Only Outcast holds on contact with a live enemy despite a successful move. Its stick timer can postpone the new order. Academy separates the steering radius from the close arrival and sight checks. Q4 reports movement failure and swept contact in place of Raven navigation flags. Movement speech and scripted move completion belong to the separate command owners.
- **Both campaigns**. `AI_Grenadier` and `AI_Sniper` feed [specialist goals](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::SpecialistGoalSP") and [firing](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::RangedAttackJK3"). Retain the strict 512-unit point collection cutoff, horizontal second pass, injury-scaled retreat, overhead thermal origin and chest check. The sniper's weak obstruction exception includes clients under 40 health. Team damage remains a separate decision. The follower and specialist use the same timed aim adjustment. Academy retreat can request cloak, and projectile and splash DEMP contacts both reach the timed release. Check the existing late attachment and pain paths with the same actor.
- **Profile selection**. The two SP spawn files and codemp agree on launcher, alternate officer, commander, officer, then the regular pair. A common selector preserves that order. Outcast's native guard export adds eight definitions from npcs.cfg and shares meshes only across matching model, skin and scale. The plain spawner path leaves dedicated scripted scene handling intact. Older declaration-only refreshes need the new meshes before they can expose these aliases. Academy MP adds eleven humanoid profiles to the native arena cast. The server chooses a regular once before activation and retries. The clip library key includes non-unit scale to prevent a scaled officer from sharing an ordinary trooper's unscaled bank.

**Qualification**. Release client, game DLL, combat policy, Raven text and native BSP fixture builds passed. All three fixture programs exited zero. Cases include chase, hold and arrival boundaries, specialist firing, profile priorities and native arena entity output. These are decision and export fixtures. No campaign was regenerated or played in this stage.

| Remaining owner | Acceptance check |
|---|---|
| N18 Academy MP actor integration | On a server and two clients, equip the new profiles and verify initial and late-join rig, voice, posture and weapon events. The arena owner still lacks the armed infantry attack and shared squad command path. Check officer loss, cover, withdrawal, aggression, pursuit, pain, both specialist patrol and combat paths and blocked shots before crediting those outcomes. |
| N19 campaign qualification | Export fresh guard and arena bundles from retail inputs. Check both voices, swamp gait and scaled rigs. Exercise the N10 queue above with blocked movement, teammate handoff, failed pursuit, competing reservations, friendly obstruction, thermal clearance and DEMP while cloaked under Vulkan. |

### N11 arena profiles

Academy MP registers Tusken and Noghri aliases in g_spawn.c. Neither those registrations nor the old stormtrooper launcher flag imply the campaign behavior sets. Outcast MP has no corresponding NPC controller. The eleven N11 tactical outcomes apply only to Academy SP.

- At d71d53e, codemp/game/bg_saga.c WPTable omits the campaign stick, rifle and staff. NPC_stats.c ignores an unsupported token before updating weapon grants. OpenJK retains those exclusions and accepts WP_NONE explicitly. The native [arena reader](../../src/tools/q3converter/Q3Academy.cpp "ReadArenaNPCProfile") now selects the MP table during parsing. An unsupported final token cannot displace an earlier valid weapon. Campaign parsing still accepts the specialist weapons.
- NPC_spawn.c applies default script flags after reading the profile. Do not copy a campaign alt-fire flag into the arena. With no valid grant the enemy Tusken sniper reaches the blaster fallback, while the free-team Tusken and Noghri have no starting weapon. The new Noghri map alias selects the matching humanoid profile. N18 owns the server equipment and remote pose check after spawning.
- Release converter build passed. Check the arena aliases and repeated weapon fixtures with the campaign N11 batch. This change adds no MP credit for SP tactics.

### N11 specialist infantry
The eleven intake outcomes belong to JK3SP. The arena profile correction above is independent of these decisions. Outcast keeps its existing infantry paths. Compare Raven d71d53e with OpenJK 260c59c2 and the earlier JKX formation and routing changes in e2faa573d and 0f0a705f7.

- Formation. Academy AI_HazardTrooper.cpp lines 344–516, 560–901, 925–976, 1051–1082 and 1211–1506 feed [leader acquisition and orders](../../src/game/jkx/jk3sp/ai/Troop.inl). Scan before ordinary individual contact. Rank can transfer command to a later officer. Joining checks a 1000-unit approach and merging uses 500 units with capacity checks. Keep sound separate from visual clearance. Follow flank reservations, lane and kneeling checks, separation and timed close contact. The temporary blaster decision leaves authored alternate fire intact. Native actor references and combat points replace the retail global pool.
- Rocket troopers. NPC_spawn.cpp lines 269–283 and NPC.cpp line 1978 select [officer flight and combat](../../src/game/jkx/jk3sp/ai/RocketTrooper.inl). AI_RocketTrooper.cpp lines 49–345 and 428–797 govern recent suppression, unsafe shots, delayed homing, the nonzero concussion draw, friction, altitude and strafing. Keep the original 1500/3500 ms coast bases and random extension. OpenJK uses 1000/2500. AI_Jedi.cpp lines 5624–5735 select jet assistance with Q4 hull checks.
- Tusken and Noghri. [Campaign infantry](../../src/game/jkx/ai/Stormtrooper.cpp) selects sniper patrol only for alternate rifle. Confusion and stealth precede alert investigation. A failed pursuit releases its point. AI_Tusken.cpp permits a full-body taunt after recent sight outside lunge range. A failed one-in-four draw still consumes the 2–6 second check. Neither reference registers dedicated Tusken pain or confusion callbacks. Follow generic pain and confusion. AI_Stormtrooper.cpp line 2670 switches Noghri attacks strictly inside 48 units. Carry the delayed 1500–2000 ms release into [weapon execution](../../src/game/jkx/ai/NPC_Weapon.cpp) and invalidate on script, enemy or equipment changes. This revisits an existing Noghri mapping outside the eleven.

Three outcomes remain partial. For troop-target the NPC hostile-target owner needs eligible ceiling turrets and a leaning player's exposed point. Test a stationary turret and a player peeking from cover. For rocket-flight-control the movement owner needs the exact knockback deadline to bracket the 0.9 damping case. Compare velocity immediately before and after expiry. For specialist-rocket the combat point owner needs an unrouted retry when no routed retreat point exists. Check a clear hull arc to an isolated point and a blocked arc to the same point.

Release compilation and the native combat policy, Q3 Raven text and BSP fixtures passed. Fresh clangd diagnostics reported no errors in the three checked translation units. At N19 refresh native profiles for numeric ranks, then run tools/tests/jkx_academy_infantry.py under Vulkan. Check heavy with the officer arriving second and removed first, lane, shove, flank, staff, rocket, backoff, jump and hover. Verify missing hand-signal clips and sound aliases separately. No live result claimed here.

### N12 ground droids

Both SP releases (85f5846 and d71d53e) route AI_Droid patrol, spin, turn and R2 eye movement through the class and current behavior. [GroundDroid](../../src/game/jkx/ai/GroundDroid.cpp) retains those decisions around native movement. Academy checks ignored pain before the class reaction. The [R5 pain decision](../../src/game/jkx/ai/DroidPain.h) is shared with the server-side Academy arena actor. The R2 exception remains explicit. Patrol chatter uses OpenJK's automatic channel, including the Academy change from the original voice channel. JK2MP has no equivalent class AI here.

Academy MP R5 and R5_imp now use the server's patrol, turn, spin and run requests. The R5 patrol sound is distinct from G_DroidSounds. In codemp NPC.c the ordinary call is disabled and the active one serves vehicle passengers. N18 owns the missing non-R5 arena profiles and aerial actor dispatch. Check each through an authored spawner and a second observer before claiming arena coverage. Confirm the R2 eye joint, head loss skin, mouse activation, Gonk use and class-specific sound banks in the N19 campaign fixture. Tested source bindings and release compilation are separate from that live check.

#### Flight, deployment and qualification

- Both SP releases dispatch AI_ImperialProbe and AI_Remote. [Probe execution](../../src/game/jkx/ai/ImperialProbe.cpp) and [Remote](../../src/game/jkx/sp/ai/Remote.inl) share the side trace and bolt launch. An unseen Outcast pursuit takes a direction from navigation before adding thrust. Academy delegates to MoveToEntity with radius 12. The probe retains OpenJK's difficulty-dependent firing delay. The original code calculates those bounds but draws 500–3000 ms on every difficulty.
- [Flying sentry](../../src/game/jkx/ai/Sentry.cpp) activation enters the active phase independently of target acquisition. Check idle height, interrupted bursts, reacquisition and shield transitions at N19. [Interrogator](../../src/game/jkx/ai/Interrogator.cpp) now drives three articulated tools, strafe clearance and vertical melee eligibility. Both SP g_combat.cpp files call Interrogator_die directly. Check corpse lifetime and effect timing separately. The original Academy MP NPC dispatcher asserts on this class. OpenJK added its MP AI later, with no verified MP death callback.
- [Inventory seeker](../../src/game/jkx/sp/ai/Seeker.cpp) uses horizontal distance with later candidates winning ties, strafes on damage and pursues lost sight through Q4 navigation. The native search stays centered on the drone so encounters away from world zero remain usable. Both retail SP sources pass an unshifted box to EntitiesInBox. Check pursuit and mid-flight restoration with tools/tests/jkx_academy_equipment.py. Independent NPC seeker dispatch, falling damage and generic NPC pain remain separate actor dependencies.
- [Portable sentry](../../src/game/jkx/ai/PortableSentry.cpp) retains actor ownership and profile-specific counts of 150 in campaign and 40 in arena for zero ammo. The arena owner filters non-vehicle Academy NPCs by session team. The SP owner requests flee and dispatches the acquisition target. Verify free versus neutral protection, non-actor threat handling and retention after loss of sight in a controlled four-variant comparison.
- Release compilation and native combat policy, Raven text and BSP fixtures passed. The fixtures cover thresholds, patrol, turn, hostilities, reaction choices and flight decisions. No claim of live model, sound, collision or save qualification. N19 owns the grouped Vulkan encounters, including a clear and blocked strafe, target disappearance, inaccessible navigation and save during a burst.

### N12 native droid profiles

The [native Academy importer](../../src/tools/q3converter/Q3Droids.inl) extends the existing duelists plan and emission path. Eight skeletal entries share seven meshes. R5 uses the R2 animation rig and its Imperial profile keeps the default skin as authored. Probe and Sentry offsets come from the actual GLM flash tags. The [static droid importer](../../src/tools/q3converter/Q3SmallDroids.inl) uses lower.md3 for Mouse and remote_sp. The separate remote profile belongs to the Seeker. Static geometry, JPEG materials and audio use the existing campaign writer. No generated retail assets are tracked.

All 50 referenced sound members exist in the installed Academy archives. LLVM Release compilation, fresh diagnostics and native BSP and Raven text fixtures passed. Pending N19 checks include clean and incremental publication through jkxQ3Convert, resolving each declaration in an Academy-only installation, validating the muzzle transforms, static actor movement and joint playback, and comparing death effects. Map-specific spawner dispatch, the NPC Seeker and remaining heavy droids are outside this profile coverage. Keep the aggregate droid-profile outcome partial until those owners supply their bindings and pass the same checks.

### N13 mechanical combat

The N13 intake spans 15 responsibilities and 34 outcomes. The first 25 have campaign owners. JK2MP has no corresponding specialist AI. For JK3MP, the pinned Raven d71d53e dispatch in NPC.c and NPC_spawn.c leaves the Mark combat, pain and dying callbacks disabled. OpenJK 260c59c2 enables the two combat paths and Mark I dying update. Retain the eight arena gaps against that baseline. N18 owns the missing arena rig, authority, hit metadata and corpse timers. Check both chassis against a player including arm loss, one canister, dying fire and the second lethal hit.

Both SP games share [Mark decisions](../../src/game/jkx/ai/Mark.cpp) and [stance and damage thresholds](../../src/game/jkx/ai/MarkPolicy.h). The Mark I weapon choice switches past 320 units unless an arm is gone. The Mark II stance gates hunt, fire and projectile reflection. Native projectile ownership, collision, death and navigation stay with Q4. Component hits use the posed surface or saber arm region. The weapon owner still needs to deliver hitscan surface identity. Verify distinct surfaces, threshold crossings, death pose, late shots, inventory drops and interruption on save and restore. Outcast lacks the Mark II canister meshes and the Mark I sleep clip. Academy lacks both original rigs. Keep these limitations visible during conversion and qualification.

Academy campaign [assassin shields](../../src/game/jkx/jk3sp/ai/Assassin.inl) recharge and repel before trooper decisions. Check one shock per contact tick, same-class exclusion, DEMP depletion, authored surface alpha and remaining damage classes. The [saber droid](../../src/game/jkx/jk3sp/ai/SaberDroid.inl) owns patrol, alert response, activation and the four attack choices. Contact remains with the shared controller using the droid's timed power windows. Check the moving strong cut, stationary interruptions, alert expiry and blade stow against the converted rig. See the N13 mechanical and Mark fixtures in the native combat policy driver.

The existing R2/R5 campaign pain path selects a headless skin where available. N19 must verify the head and neck on both rigs. In Academy MP the connected R5 replica receives an irreversible head loss event and suppresses only the named mesh. The arena replication owner must restore this state for late joins and events preceding replica creation. Verify with a connected client and a reconnect after DEMP. Native entity events have no saved-event replay in this engine. Existing snapshot fields are unchanged. Source review and compilation do not establish live parity.

### N13 mechanical profiles

The [Outcast importer](../../src/tools/q3converter/Q3Mark.inl) reads the Mark records from ext_data/npcs.cfg and uses the original GLM and GLA for each chassis. Its jk2-mark-media task participates in the existing Kejim actor export. Check the two actor definitions, 17 flash and tube sockets, named material masks, sound cues and component effects on a clean conversion. The ten-stage droidexplosion1 graph still needs radial tails and randomized sheets in the effect converter. Do not silently replace it or assume Academy ships the Outcast meshes.

The [Academy importer](../../src/tools/q3converter/Q3Droids.inl) plans and emits the assassin and two saber droid profiles. Each rig supplies its own model.gla. The right-hand transform comes from the actual attachment triangle. The training variant retains its authored attributes. Verify firing, wrist orientation and turn-on and turn-off clips on the dedicated rigs at N19. Map spawners and missing NPC seeker assets still prevent complete profile coverage.

N13 batch evidence on 2026-12-22 covers the LLVM 23.1.7 Release client, dedicated executable, game DLL and the native combat policy, Q3 BSP and Raven text fixtures. All three fixtures returned zero. Fresh resolver diagnostics found no errors in Mark, NPC, Jedi, Stormtrooper, Actor, SaberMoveController, Q3Convert or Q3Academy. The new policy cases check armor and range boundaries, four strike windows, Mark weapon loss and deployment. BSP and text fixtures check the shared readers. Neither fixture imports the new bundles. N19 must exercise clean conversion and the live scenarios above through Vulkan before claiming runtime coverage.

### N14 animal packs

The original Academy SP AI_Animal.cpp and OpenJK 260c59c2 both call G_PlayerSpawned. Its result only initializes a threat position whose sole movement consumer is disabled in both trees. The earlier herd readiness finding therefore has no observable movement result. Keep that outcome inactive. The separate g_main.cpp dynamic music caller still uses the readiness test and belongs to presentation. No player proximity flee trigger was added.

[AnimalUpdateLeader](../../src/game/jkx/jk3sp/vehicle/Animal.inl "jkxMount::AnimalUpdateLeader") tracks up to ten leaders with native spawn IDs, reconsiders nearer leaders before retaining an existing pack and follows a merged leader one link at a time. Join below 800, leave above 1000. An adjacent walk area qualifies for direct steering before seeking through AAS. This extends 6063cfeba and afc083969. Q4 owns route queries, hull traces and movement. JKX owns membership and steering intent. The original packed array's swap order on death and off-path wander still differ. The vehicle owner must verify equal-distance ties, pack splits, mounted leader release and wandering around obstacles at N19. No corresponding herd decision in either arena or Outcast SP.

### N14 small creatures

Raven JK2SP 85f5846 and JK3SP d71d53e share the Mine Monster elevation draw, four bite timers, 54-unit trace and pain threshold. Outcast consumes a stationary patrol draw. The interruption clears the attack but leaves its differently named impact timer in both campaign sources and OpenJK. [Mine Monster](../../src/game/jkx/sp/ai/MineMonster.cpp) retains those timers in actor spawn state. The [Outcast importer](../../src/tools/q3converter/Q3MineMonster.inl) reads the original NPC, local GLM/GLA, twelve clips and twenty sound cues through jk2-mine-media.

[Campaign Howlers](../../src/game/jkx/sp/ai/Howler.cpp) share player acquisition and contact execution. [Outcast](../../src/game/jkx/jk2sp/ai/Howler.inl) uses a five-point delayed strike. Academy can open with a howl, change gait, leap or withdraw. Only Academy ships the Howler rig and only Outcast ships the Mine Monster rig in the inspected archives. A source decision can therefore be exercised with a title override on the other game's imported rig, but a missing native profile must not be inferred from that test.

JK2MP has no specialist path. Academy codemp NPC_RunBehavior limits [specialist combat](../../src/game/jkx/jk3mp/ai/Creature.inl) to enemy dispatch. Preserve the stock free-team Howler, the slot-zero patrol shortcut and independent pain callback. N18 owns replica gait, interruption facing and team override checks. N19 owns clean imports, missing map spawners, animation event alignment, sonic radius, jump landing, target loss, interrupted bites and one death per actor. Check opening and closing foot sounds on the loop boundary. The Force owner must check rank-three charm separately.

The Release build and the combat-policy, RBSP and Raven text fixtures passed. The added cases cover herd join and leave thresholds, timed attacks, pain gates, patrol range, team eligibility and named versus generic Howler spawners. These fixtures do not load the exported bundles. Of the 34 initial open outcomes, 14 now have source implementations, 19 remain partial and one has an inactive consumer. Four previously implemented Academy outcomes remain separate from this gain. N19 must compare the actor orientation after a turn and pain interruption against the last actual path direction, including the no-path case.

### N15 beast profiles

Use the native command `jkxQ3Convert --title jk3 campaign-beasts <base>` in an isolated conversion profile. The [actor exporter](../../src/tools/q3converter/Q3ArenaNPC.inl) handles Wampa, Rancor, mutant Rancor and both Sand Creature profiles. Their profile scales are 150%, 100%, 200%, 100% and 100%. The mutant GLM references the ordinary Rancor GLA and includes its sound events before overriding individual poses. Sand has a mouth tag and walk cycle but no running clip. Both arena and campaign owners resolve the original rigid tag offsets on scaled rigs and share animation and vocal cue conversion. JK2 has no corresponding specialist spawner path.

N19 must verify clean bundle import, sound event timing, scaled attachment alignment and hull clearance before accepting the media. Campaign map placement and the mutant breath effect graph remain open. No campaign maps were modified.

### N15 creature combat

Raven d71d53e and OpenJK separate the campaign [Wampa and Rancor](../../src/game/jkx/jk3sp/ai/Beast.cpp) from [server tactics](../../src/game/jkx/jk3mp/ai/Beast.inl). Both retain the Rancor one-shot roar, Wampa timed gesture and low-health flinch gate. Campaign Wampas can grab. Arena Wampas use slash, leap and backhand. The arena Rancor never assigns the humanoid crotch bolt. Its invalid-bolt bite uses the actor origin. Q4 handles hull tests, pose transforms and player binding. Neither Outcast source has these controllers.

The [Sand Creature](../../src/game/jkx/jk3sp/ai/SandCreature.cpp) follows the campaign vibration score, world-ground check and two-second pause before reacquisition. The attack cutoff is 128 in squared units. Pain discards the goal even while debounced. OpenJK retains those decisions and adds explicit trace parameters. The shared campaign throw applies the emergence impulse outside the held actor path.

N18 owns replicated attacks, knockdowns and held poses. N19 owns large-hull routes, blocked breakable approaches, gait and pose timing, interruption and death during grabs, save restoration and visible attack contact. Check the mutant breath effect and Sand Creature debris against source effect graphs before claiming presentation. The sand chase still needs the thermal projectile path and the authored turf-radius restriction. Severing and detached victim effects depend on the combat surface owner. No staged live result is claimed here.

Release compilation and the combat policy, BSP and Raven text fixtures passed for N15. The fixtures cover attack bands and deadlines, joint clearance, vibration scoring and server attack timing. The built JKX pack contains all four beast damage definitions. Live grabs and retail media import still require N19 qualification.

### N16 bounty hunter media

The Academy retail profile lists melee, disruptor, rocket launcher and blaster in order. The [arena exporter](../../src/tools/q3converter/Q3ArenaNPC.inl) admits the explicit boba_fett spawner, retains that list, binds both hand tags and exposes the jump and lightning hold poses. The campaign exporter binds the missing Force jump alias on Fett and rocket troopers. The stored humanoid library has the 17-frame clip at frame 5692 and 20 fps. Both variants use the authored weapon change sample.

Raven and OpenJK MP request sound/boba/jeton.wav, sound/boba/jethover.wav and sound/effects/combustfire.mp3. Those paths were absent in the installed archives. Keep the distinct campaign cues separate. N19 must verify converted tag placement, pose selection and weapon sound with a clean import. Media alone earns no tactical credit.

### N16 traversal extraction

The original Jedi pursuit code (41352d5982dd) chose from 300, 200, 400, 500, 600, 700 and 800 units per second using 500 ms chords. [PreferredChaseArc](../../src/game/jkx/ai/NPC.cpp "jkxNPC::PreferredChaseArc") keeps that order and the final candidate on failure. [ClearPathToSpot](../../src/game/jkx/ai/ClearPath.h) keeps the 18-unit step, stride sampling and destination exception. Q4 owns hull traces. The Jedi caller still validates the chosen trajectory independently. No change to Outcast launch eligibility or MP player prediction.

### N16 campaign flight and combat

Raven d71d53e and OpenJK call Boba_Pain after generic pain. A saber hit ends the tactical wait. During a flame burst the separate flame deadline survives the misspelled falmeTime lookup. [BobaTacticsSelect](../../src/game/jkx/jk3sp/ai/BobaFett.inl "jkxStormtrooper::BobaTacticsSelect") temporarily selects WP_NONE below 128 units. The attack traces every 100 ms during its three seconds. The generic trooper shot lottery no longer gates Fett. Losing the opponent or scripted control clears the active flame. Rocket selection at 400 and release strictly beyond 400 are separate decisions.

[CheckJetJump](../../src/game/jkx/jk3sp/ai/RocketTrooper.inl "jkxStormtrooper::CheckJetJump") passes the blocked steering endpoint to the waypoint jump solver after one second fleeing or three seconds sniping. A successful jump requests flight. Jet recharge can still reject it. The finite Boba timer does not force a landing in the combat branch of AI_Seeker. The native hull checks floor contact while flying because fly physics has no ground flag. Officers receive another impulse where ordinary troopers land.

Release compilation passed with N16BobaTest and N16JetTest. At N19 use the Academy infantry bounty, counter, pursuit and restore scenarios to check held weapon visibility, interrupted rolls, officer landing, blocked refuge selection and re-entry. Native steering and reservation endpoints and the actual resist pose remain partial. Campaign retreat dust and footsteps still need presentation coverage. Neither JK2 title registers the Academy bounty hunter.

### N16 arena flight and combat

Raven d71d53e NPC_AI_Jedi.c and NPC_AI_Seeker.c separate the grounded Jedi chase from airborne Seeker steering. The only pain call to Boba_FlyStop is disabled in both the release and OpenJK. [Arena Boba](../../src/game/jkx/jk3mp/ai/BobaFett.inl) records the flight timer without turning that field into an invented landing rule. Jump selection uses the same chord solver as SP Jedi. The sniper test precedes the saber opponent test. The weapon change guard and wounded blaster alternate settings are independent. Launch uses existing native projectile and hitscan owners.

The server plays ignition on the right hand but traces a four-unit half-width hull from the left over 128 units. Its damage draw of 20 to 30 and four-second hold differ from campaign flame. N18 must verify remote effect broadcast, visible equipment, attribution and the distinct jet media. N19 must exercise interrupted flight, sight loss, rocket guidance and collision on actual rigs. J2 owns chase facing and prediction. N18 must compare the server sniper and suppression paths with NPC_AI_Jedi and NPC_AI_Sniper against a moving target behind cover. No playable MP campaign or JK2 Boba path is implied.

The proposed 320-unit minimum upward speed is commented out in Jedi_TryJump at d71d53e and in OpenJK. Both play the jump pose even for a shallow arc. The N16 fixtures check the unclamped result, sniper threshold, alternate selection, sight window and flame activation. Release compilation, combat policy, BSP and Raven text fixtures passed. The JKX package contains damage_boba_flame_mp. No new live result or clean arena import is claimed.

### N17 attachment basis

The native converter already maps Ghoul2 negative Y to the first axis for rigid skeletal tags. Both Boba flame emission and the authoritative attack must use that converted forward direction. Applying negative Y again turned the flame sideways. Verify the ignition and traced victim at N18 with a target directly in front and another to the side.

### N17 specialist dispatch and bosses

The intake contains 24 open outcomes. Six now have source implementations, nine remain partial and nine Academy MP outcomes still require a producer or receiver. The existing JK2SP shield and turret decisions keep their prior evidence. JK2MP has no applicable N17 actor dispatch.

- Outcast SP uses the dedicated Galak combat state for patrol, range selection, lob clearance, laser phases and timed melee. Death records attachment events and the victory path tests script ownership before gloating. Native traces and poses execute these requests. N19 must exercise interrupted sweeps and the shield probe, verify muzzle transforms and confirm one death sequence after reload. The converter owns the remaining hidden cockpit and cap materials, beam and destruction effects, voice sets and separate endpoint sound.
- Both campaigns select the first eligible walker contact in entity order and consume the scan turn before pursuit. Neither uses the obsolete advance threshold. Check stealth and lost sight behind an obstruction in N19. Campaign troopers gate their state and ranged actions together. Academy takes Tusken and Noghri weapons before team dispatch after forced march. Check disarm and faction changes for every supported class.
- Academy SP takes controlled enemies through acquisition, explicit orders and damage attribution. Civilian escape can restart after reaching a nearby goal. The Kothos controller keeps its retreat and power deadlines during linked combat. N19 must check the partner dying mid-channel, the civilian flee and cower clips, 75% rig scaling and Ugnaught tool visibility. The archive lacks Ugnaught speech. Verify the Reborn second pistol and burst count at lieutenant commander rank before advancing the separate N5 weapon outcome.
- The Academy converter selects an explicit profile before flag defaults. Both original NPC_spawn implementations repeat the strong test in the saber branches. Flag four alone therefore reaches fast, including the unnumbered fast throw in the powers variant. OpenJK MP corrects the repeated test. Campaign masters take precedence over weak variants. Random cultists draw twice at spawner initialization and retain the result for blocked attempts. Check model and loadout publication separately from these selection rules.
- In Academy MP the server tests weapon, monster and Fett priority before forced march and team. N18 owns unsupported actors, replicated equipment, pain and late joins. J8 owns the Jedi behavior behind the saber request. The original d71d53e codemp NPC.c disables Galak default and death calls and the AT-ST switch. NPC_spawn.c disables Galak initialization and NPC_AI_Atst.c comments out the pursuit functions. OpenJK restores these paths. The current Academy data lacks a matching mech model and the class token differs. Keep the OpenJK obligations visible until the actor importer can produce the rig and the server can replicate those attacks. The MP vehicle owner must verify VH_WALKER pain ordering independently of autonomous pursuit. The portable sentry from SP_PAS lacks the WP_TURRET identity required by Jedi_Attack. J8 must test ownership transfer with a matching producer before enabling that branch.

LLVM 23.1.7 Release and the combat policy, Q3 BSP and Raven text fixtures passed. The assertions cover dispatch precedence, walker orders, Galak deadlines, civilian and twin decisions and spawn flags. No live match, fresh asset publication or campaign run is claimed here.

### N18 arena profiles

The Academy arena converter now handles seven ground droid profiles (R2, R5 and protocol in two variants each, plus Gonk). It binds the rig per model, groups shared chatter and pain samples by scene and leaves Gonk without invented pain audio. Protocol uses its own skin and ordinary default behavior. Infantry and Fett receive the two additional weapon poses used by codemp bg_misc.c. Check the generated models, idle, run, attack, pain and head surfaces on first and late join at N19. The mouse requires the lower MD3 importer. Remaining aerial and heavy spawners need their own pose, weapon and damage bindings before the arena importer can register them.

### N18 actor integration

Seven intake outcomes across JK2SP, JK3SP and JK3MP, with no JK2MP NPC equivalent. Three have source implementations and four remain partial. Runtime qualification stays separate.

- Automatic ignition in both campaigns runs from idAI::SetEnemy through OnEnemyChange and SaberEnemyChanged on a live first assignment with a usable equipped saber. The SP script controller still owns explicit ignition. Academy MP distinguishes G_ForceSaberOn from g_ICARUScb.c Q3_SetSaberActive. The latter toggles when the request agrees with the current state at d71d53e. A thrown hilt cannot be forced on. J8 must check knockdown on scripted toggles, visible blade and dual-hilt audio on the remote actor.
- Boba_FlyStop restores ground movement, resets Seeker ammunition and draws independent 1000–5000 ms and 500–2000 ms deadlines. The arena uses first death. The pain stop is disabled and elapsed flight time alone does not force a landing. SP keeps its landing and interruption policy. Check the two campaign effects and the arena jet sound dependency at N19.
- Both Wampa controllers handle a roar or active strike before retargeting. The infight timer is independent of normal replacement. Invalid opponents trigger a fresh search on the next decision and a randomized corpse-age check. N19 must verify player timestamps, native early enemy removal, the SP sniff reset and the search or wander restart on the server.
- Neutral R2 and R5 share the MP dome loss and spin gates, including the ALWAYSDIE exception. Gonk joins their patrol controller with its own sound count. Protocol retains default behavior. N19 needs the missing electrical and head effects, mobile droid turns and late-entry checks. Mouse, flying and heavy mechanical actors remain limited by their arena rig, component and actor controllers, as tracked under N12 and N13.
- Academy MP infantry use the server perception, timers, movement and launch paths. The original NPC_AI_Stormtrooper.c checks proximity before vision. An obstructed soldier can share recent sight and lane information, track the last position and cover a moving ally. Commander orders, group lifetime, combat-point reservations, alternate explosives and the emplaced branch still need the group and emplacement owners. Check officer death, advancing through cover, ally obstruction and a saber duel in the firing lane.
- The [replica lifecycle](jkx-network-source-inventory.md#n18-academy-actor-snapshots) and [launcher](jkx-weapon-source-inventory.md#n18-arena-npc-shots) have separate checks. No new JK2MP payload or AI controller was introduced.

LLVM 23.1.7 Release, fresh resolver diagnostics, staged format and whitespace checks and the combat policy, Q3 BSP and Raven text fixtures passed. N19 must run the staged Vulkan replication harness with an initial observer and late joiner. Record actual damage, pose clocks, PVS re-entry and removal separately. No live evidence is inferred from these checks.

### N19 specialist conversion

The N15 importer (96ffba5cd) required three rigid Wampa tags. The retail hands have one influence per vertex but the eye triangle blends two joints. ExportArenaNPC now requires the two combat attachments for both SP and MP. Sight keeps its independent optional binding. Neither collision nor victim ownership changes. The Rancor still requires both hands, eyes and mouth. The sand rig still requires its mouth.

Native arena-actors produced all 23 Academy MP actor and spawner pairs from the installed archives. Of the 3,517 staged files, 111 had previous four-role equivalents. The changed outputs were the cast declaration, two sound declarations and the Wampa animation binding. Check the latter against its 1.5 scale. Loading a profile alone cannot establish grab or damage behavior.

Run tools/build/stage_academy_specialists.py with arena-actors or campaign-beasts, --academy pointing to GameData/base and --q4 pointing to the Quake 4 installation. Use --adopt-legacy once only for a pre-receipt four-role arena. Native conversion owns the profiles, models, frame events and sound banks. The Python helper checks dependencies and protects existing shared outputs. It leaves maps and lighting alone.

The first campaign run then reached the mutant Rancor's BOTH_CIN_4 global death cue. See [the sound boundary](jkx-presentation-source-inventory.md#n19-creature-sound-events). Keep missing animation slots and inactive cues visible in the conversion log. Neither the campaign nor arena import enables these roles in Outcast.

The corrected campaign-beasts job published 267 files for Wampa, Rancor, mutant Rancor and both sand profiles. The mutant shader bank 51 contains the global directive. Release compilation, fresh LLVM 23.1.7 diagnostics (no errors), combat policy, saber sweep, Q3 BSP, Raven text, archive and material fixtures passed. Scene placement, capture and sound playback need separate checks.

### N19 specialist publication

G_SetG2PlayerModelInfo in Academy g_client.cpp registers *flash1, *flash2 and *flash03. The N12 importer b70a160bb requested *flash3, aborting the cast before writing its declarations. Keep the unpadded consumer key sentry_muzzle_joint_3. The native export now resolves Bone_muzzel3 and reports the exact tag and source on failure.

The 42 pending sound jobs also exceeded Q4's 64 startup commands after filesystem and profile arguments. The converter reported 29 sound exports and never received quit. Group complete clip and sound operations in batches of twelve and reject truncation. The native refresh published 686 files for 46 skins. The roster fixture verified 45 Jedi, 30 infantry, four civilians and 13 droids. This is profile evidence only. The new Tusken declaration supplies wp_tusken_staff instead of falling back to an unarmed team_free actor.

### N19 specialist qualification

Staged Vulkan tests on the N19 conversion build (7e071bed5 parent, matching linked JKX SHA-256 838A7AD7DA29BE69B5B3692BC1C8C568F349D7A011600504B3CD601E232FD12F) used isolated profiles. JK2SP Pit Galak hull probes measured 4.71 units at both tarsal joints. The shield deflected an intact throw, exposed armor took damage, original and restored recharge both preserved 999 health, and antenna destruction prevented recharge. JK3SP Yavin1b linked healing across reload yielded 50 pulses and 240 final health. These checks do not qualify campaign phase scripting.

JK3MP's first two-client droid trial matched the server for both R2, R5 and protocol variants plus Gonk, including late entry at time 40656 after first-client observations at 22496. No client ran the server NPC loop. No dome-loss or player damage credit follows from these poses. JK2MP has no Academy NPC spawner counterpart. Keep its player and bot rules unchanged.

The next Vulkan run used 6c1c8e937 with staged game module SHA-256 `969399C8A8A74866850A2ED314B67E2B1E06170CA506D6007DD474EECEDEB5A5` matching the linked module. Medium Yavin1b staff tests reduced 500 health to 402 for the Tusken and 483 for the Noghri. The Tusken sniper fired six shots for six requests, leaving 410. Both Hazard cases dealt damage (480 and 470 remaining). Boba left 305 and 376, with 27 flame hits over 2912 ms. The restored Kothos sequence again reached 50 pulses and 240 health. The rocket officer dealt damage but never entered the airborne pose. The initial five-second ranged fixture expired during the sniper and Gran perception delays.

On Pit MP, two remote clients matched seven droid profiles and three infantry attacks including a late join. Eight authoritative E-11 launches used speed 2300 and damage 10. The creature case exposed an implicit Wampa anger shader during server declaration transfer. Q4 scans sound declarations nonrecursively. ActorSoundBank now emits top-level declarations, retaining the original scene-qualified sample paths. Re-export also quarantines scratch-only .image and .shader records before native conversion. The repeat refresh published 221 campaign and 697 arena files, reusing existing shared animation libraries. The two-client Wampa rerun observed 413.81 units of server travel and 396.22 on client one. Both clients resolved the same spawn and gesture. Travel does not establish grab or corpse retention.

On the sound publication build (DLL `D4DFA9976166E5DAAA582FEB28C65E899B9901E63B566751CAA2E54DD11EE788`), the weapon fixture confirmed four specialist fire paths, 27 gas ticks, staff damage, player knockdown and three 225-damage penetrations. The fixture ends Rosh's forced rifle order before measuring melee and places the victims within the torso band of one ray.

The officer started sustained flight before idAI::WakeUp selected ground movement. Delay that start until aifl.awake. On the final linked and staged Release DLL `46C448BCD97651E4A8E11FDA0742C97F3AAE51C6FBBD5ED0A80975359B4D659A`, medium Yavin1b recorded 48 airborne officer samples (peak Z 938), five hover decisions and 106 damage. The ground trooper acquired two locks and fired one alternate rocket, dealing 120 damage. Giving the Saboteur sniper and Gran variants 16 seconds for perception and fire yielded 25, 36 and 60 damage respectively. No AI timer was shortened. Native combat, saber sweep, BSP, Raven text, archive, material and staging job fixtures passed.

The separate cloak trial dealt 25 damage and returned through decloak. In 42 samples per Yavin1b opponent, the Wampa grabbed the passive rival, reduced health from 500 to 472 and released it. With a ranged weapon selected to avoid idle blade contacts, the player was bound to the Wampa for 22 samples, then released at X 753.83 from X 600. This checks live attachment and release, not victim death, corpse retention or save restoration. N15/N18 retain the corpse and mid-grab restoration checks. N16 owns jet retreat and Boba shutdown effects. J8 owns thrown hilt and saber contact tests. JK2MP has no live Academy specialist actor path in this batch.

The N19 source review refreshed 16 changed bindings. Across the register, 75 other targets returned modified fingerprints, including animation event dependencies, AI wake-up and movement, player and SDK consumers. Their owning subsystem reviews must trace the changed bodies and callers and rerun the block check before accepting them. The dashboard flags dependent reviews and retains prior evidence. This qualification does not advance the global verification baseline.

## N9 Arena throw recovery

Academy MP G_Throw, BG_KnockDownable and G_Knockdown supply impulse scaling, mounted exclusions and the 1100 ms knockdown. Beast contact and [saber splash](jkx-saber-source-inventory.md#s9-creature-capture-and-splash) share the actor handoff. ThinkJK3MP services recovery before autonomous attacks. Jedi retain command axes and ordinary NPCs project the native seek goal for get-up selection. This projection does not establish exact pers.cmd equivalence. Native movement owns collision. No campaign save or MP wire fields changed.

Release 5C2314EF4646 passed the policy and sweep fixtures. NPC replication still needs a two-peer comparison of launch, collision, command recovery and fall and get-up clips, particularly on non-humanoid rigs.

## N9 Arena recovery clips

The shared humanoid bank already contained BOTH_KNOCKDOWN1, BOTH_GETUP1, BOTH_FORCE_GETUP_B1 and the four back roll get-ups. ExportArenaMedia omitted their bindings. The native arena cast now requires all seven on humanoid models. Refresh arena-actors before testing. The campaign beast job, non-humanoid rigs and both Outcast paths do not select this branch.

With d_predictionLog, pair JKX_NPC_BEAST_HIT with JKX_NPC_KNOCKDOWN by victim and tick. Compare the authority's 1100 ms deadline, the additional 4000 ms no-input wait and the first rise against JKX_NPC_POSE on each client. JKX_NPC_RECOVERED marks the end of hand ownership on a living actor. It does not imply a roll has finished.

Release 1C02B9275ACA matched the staged DLL. The native cast published 2,493 files. All 40 humanoid model definitions resolved seven distinct named bindings apiece and all nine specialist job tests passed. In a muted two-client Vulkan Pit run with --scenario knockdown, the server Wampa hit entity 41 at 11008 ms. Both replicas matched spawn 49193, BOTH_KNOCKDOWN1 at 11008 and BOTH_GETUP1 at 16112. The second peer joined during the fall at 14000. Server hand ownership ended at 17120. This was a stationary fall. Launch velocity, rolling, Force recovery, live profile splash and non-humanoid recovery remain separate checks.

## S1 Academy NPC wrist mounts

[Wrist equipment and return](jkx-saber-source-inventory.md#s1-wrist-equipment-and-return) covers campaign pickup, hilt binding and arena pose sampling. The Vulkan two-client Jedi probe observed Luke and dual Alora on both clients and late join with Release 5FC8D4135170. Those profiles exercise ordinary mounts only.

### N1 arena infantry recognition

N18 added the armed arena profiles that N1 lacked. Raven d71d53e8 and OpenJK 260c59c2 codemp/game/NPC_AI_Stormtrooper.c scan eligible clients in entity order. The earlier proposed partial-suspicion test cannot occur on a successful patrol sight check. With LOOK_FOR_ENEMIES set, the fixed turning contribution alone is 5 × .25 × .9 even for a crouching client, above the .6 recognition threshold. Keep campaign light scoring separate. JK2MP has no server NPC patrol.

[Infantry patrol](../../src/game/jkx/jk3mp/ai/Infantry.inl "jkxNPC::InfantryPatrolJK3MP") grants the 100-unit wake distance only for a fully lit, equipped saber in hand. A partially holstered staff or pair uses 40. Crouching bypasses immediate wake. After the native visibility checks, an AT-ST or a target strictly within 7.5% of the effective range skips the last-seen write. Ordinary recognition and proximity stamp it. Both still request a 500–2500 ms delay. N18InfantryTest checks paired masks, throw state, range floor and both sides of the timestamp boundary. The walker branch still needs an arena AT-ST producer for live exercise.

### N0 random crew asset recheck

Raven 85f5846 NPC_spawn.cpp defaults a missing NPC type to random. NPC_stats.cpp also distinguishes empty input and the explicit random token. The seven legacy crew directories and the munroscav, imperial and raider fallback parts are absent across assets0, 1, 2 and 5. OpenJK's mouse lower body fallback does not restore that appearance. None of the four NPC_spawner entries found in the 45 BSPs requested random crew. Retain the JK2SP spawn and native segmented model import dependency. Check a missing type, an empty type and explicit random separately, including head/torso color consistency and the Mackey reroll, if those assets become available.

### N1 humanoid look ownership

Raven NPC_TempLookTarget, NPC_CheckLookTarget and NPC_ClearLookTarget give temporary gaze to an available actor for one to three seconds after the response draw. Both campaigns and Academy MP use [CheckLookTarget](../../src/game/jkx/ai/NPC.cpp "jkxNPC::CheckLookTarget") with strict deadline comparison, actor removal and enemy precedence. OpenJK codemp retains the monster hold veto. The commented NPC.c greeting is not a second live caller. Outcast MP has no ET_NPC. N9's dabaff27b already carried temporary deadlines on the server and R5 target events. The live consumer now validates the target after enemy selection and before the existing four-byte event.

[ActorLookJK3MP](../../src/game/jkx/jk3mp/ai/NPC.inl "jkxNPC::ActorLookJK3MP") preserves R5's single-axis head and shares player yaw limits and the chest, neck and head split on compatible humanoid rigs. CG_G2PlayerAngles levels the gaze before subtracting view angles. Native NPC snapshots supply yaw only. Keep the smoothing history separate from the tighter pose clamp. The server applies the weapon and knockdown gates before publication and refreshes target IDs for late peers. Replicas reject stale targets. Q4 owns the joint handles, transforms and transport. No player or AI snapshot fields changed.

**Batch qualification.** LLVM 23.1.7 Release and the combat-policy fixture passed. The staged game matched linked SHA-256 `002A0FA100E00DE1053B1CD36719C244C47B9B733E4F314A449712F0CE9D5EE5`. On the isolated Academy Pit overlay, muted 720p Vulkan, the first two-client run exposed a fixture assumption that each NPC owned a unique model. ExportArenaNPC caches identical model, skin, class, scale, voice and saber dependencies. The commander legitimately uses the officer model. Checking the actual entityDef and referenced model passed the original logs and a fresh run. The latter confirmed all three authoritative targets and the chest/neck/head split on both observers, including late join. Client one saw all three switch targets. The server logged 5 E-11, 16 repeater and 5 flechette shots. Both clients matched attack animation clocks. This tests live combat gaze, not repeated use, monster capture or every stealth threshold. Keep those live cases separate from the deadline and visibility fixtures.

### N3 arena gait and chase jumps

Academy MP only. Compare Raven d71d53e8 `bg_pmove.c` PM_Footsteps and `NPC_AI_Jedi.c` Jedi_TryJump, Jedi_Jumping, combat and FollowLeader with OpenJK 14cea156. Follow-up to 66904d502. Outcast MP bots use player movement. Neither campaign changes its gait or jump selection.

- [ForwardGaitJK3MP](../../src/game/jkx/ai/Facing.inl "jkxNPC::ForwardGaitJK3MP") selects humanoid cycles from command direction, crouch, weapon, holstering and Speed. Keep OpenJK's optional non-saber walk fix. Missing clips retain the native choice. The shared player gait helpers only gained constant evaluation. Q4 owns cycle playback. Check direct Jedi commands without a navigation goal through State_Legs_Move and GetAnimMoveDelta. Terrain contact still needs rig calibration and remote measurements.
- [JediJumpingJK3MP](../../src/game/jkx/jk3mp/ai/Jedi.inl "jkxNPC::JediJumpingJK3MP") faces the chase or follow goal in flight and clears the chase on landing. Check actor support and live roll time before launch. Keep the blocked destination across replanning. Only the leader retry resets the delay for a vertical difference over 64. SaberKnockDown clears the live saber entity and reactivation returns it in flight. Do not invent a stationary follower goal. Verify impulse retention, blocked pursuit and guide stride under native movement. The command override in UpdateGaitJK3MP currently requires enemy focus.

Release compilation and the native combat policy fixture passed, including N3GaitTest and N3JediTest for clip selection and jump eligibility. Fresh clangd diagnostics found no errors in NPC.cpp or the fixture. The staged game DLL matched the linked module (SHA-256 prefix 0D087A2A5E7B). Live movement and foot contact remain unverified.

See [G0 campaign channel and mode settings](jkx-systems-source-inventory.md#g0-campaign-channel-and-mode-settings) for split requests, combat gates and unchanged arena paths.

### V8 vehicle damage

An Academy SP pilot can leave a moving speeder on death. Preserve the resulting throw velocity across native AI death clip setup. Other NPCs keep the prior forced exit, officer-loss and timer paths. [V8](jkx-vehicle-source-inventory.md#v8-vehicle-damage) tracks the boundaries and pending live checks.

## X1 effect scheduling

AI_Howler.cpp in Academy requests 4750 ms of howler/sonic. The original 300 ms repeat runs from Tongue01. The existing attack gesture can finish first. Accepted pain, script takeover and death cancel future pulses. The shared Academy bolt clock restores the remaining window on first think. Check reload between pulses and after pain. See c4116d703 and 5be944552.

AI_ImperialProbe::Pain in both campaigns checks a separate registered head. Both retail profiles use playerModel probe with a single GLM. Keep the death explosion from 78989f501 distinct from the dormant head timeout.

## X1 delayed thermal ownership

Both campaign PM_Weapon paths hold BOTH_ATTACK10 and discard the delayed shot if the torso changed. JKX 665d81382 added rifle idle and ready playback. A stormtrooper dispatched through State_PatrolTorso to [the native torso state](../../src/game/ai/AI_States.cpp "idAI::State_Torso_Idle") could replace the active throw on the next tick. Leave the torso alone while the live SP actor still has the queued thermal and that exact clip. Pain, script and weapon changes can still take ownership. Never replay a cancelled throw. See [the weapon binding](jkx-weapon-source-inventory.md#x1-weapon-dispatch) and [the Pit check](jkx-sourcemap-qualification.md#x1-aim-and-release-checks). MP command paths are unchanged.

## X2 saber control

- Academy SP d71d53e8 AI_SaberDroid.cpp and OpenJK separate LOOK_FOR_ENEMIES from IGNORE_ALERTS. Replace the unrestricted second scan in efa54d3ca. Patrol checks player-team stealth, accepts suspicious alerts outside confusion and walks the native goal. Pain and enemy validity precede pursuit. Respect assigned goals before approaching to 30 units. Use origin deltas, the squared 4096 limit and the 90°/45° field tests. Preserve the running strong cut and stop for the other cuts. Clear stale swing identity on recovery. Q4 owns routes, collision and animation.
- Academy MP d71d53e8 NPC_combat.c and w_saber.c distinguish first-enemy ignition from tactical activation. The former refuses flight and bypasses the tactical Grip and taunt branches. The latter cancels a Jedi taunt with more than 200 ms remaining or tests Grip. Preserve the inverted script request and 400 ms weapon lock from 597ea628f and 15e88b743. Both hilts use their profile cues. Replica toggles clear partial state through the existing events. See [hilt retrieval](jkx-jedi-source-inventory.md#x2-deflection-and-recovery) and [checks](jkx-sourcemap-qualification.md#x2-equipment-checks).

## X4 actor poses

- **Dome loss.** AI_Droid.cpp and Academy NPC_AI_Droid.c hide descendants with the head. The R2 head owns head_eye while R5 has only the head surface. Native converted meshes flatten this hierarchy and share chassis materials. Mask the named surfaces and retain optional skins. R2 in both campaigns and vehicle-attached Academy arena droids retain their heads. Outcast MP lacks this NPC path.
- **Gaze.** Following ff0ab7e51 and 456ece435, both campaigns turn the cranium toward the goal. The R2 patrol eye samples its own timer and pauses during spin. Academy arena NPC_SetBoneAngles and CG_G2ServerBoneAngles use a separate lens transform. The appended EVENT_DROID_POSE carries yaw and three compressed lens angles in eight bytes. Reject stale, malformed and detached-head poses. ServerApplySnapshot replays head loss or the current pose on acknowledged entry. Humanoids replay the selected spawn ID or a cleared target. Existing snapshot and save layouts remain unchanged. Check paired R2 and R5 patrol, DEMP, late join, return to visibility and campaign head loss across restore.

## X4 mounted poses and holds

- **Outcast crew.** NPC_BuildRandom expects segmented crew parts. The original 85f5846 and OpenJK code distinguish the absent NPC type from an empty type. The four installed archives assets0, 1, 2 and 5 lack the Garren, Chakotay, Paris, Doctor, Kim, crewfemale, crewthin and munroscav sets and the imperial raider fallback. The imperial GLM cannot supply the separate heads and bodies. No random invocation surfaced in the 1,356 IBI files. Blocked on authentic input for the native character importer. Check sex, head reroll and torso color against the supplied segmented rig before enabling random spawns.

## X4 event dispatch and animation cues

See [event ownership and source comparison](jkx-presentation-source-inventory.md#x4-event-dispatch-and-animation-cues) and [qualification](jkx-sourcemap-qualification.md#x4-event-dispatch-and-animation-cues).

Raven selects the Academy MP bank by animation library in `CG_G2EvIndexForModel`. Bind the shared humanoid bank to arena aliases and canonical clips without campaign overlays. Protocol uses its own seven cues. Check client prediction through network animation updates and `ServiceAnims`, including arena blade attachment. In SP, bind the assassin and saber droid banks to their own rigs, and the cultist overlay to its humanoid. The terminal-frame exception checks the imported sound channel, shader or voice identity and animation layout. Compare 9e2c98659, 0257a5018, 9e52731c8 and e316f88d8.

The converter still needs the remaining Rancor and sand creature effects in arena banks and scene-specific SP overrides. Verify frame, owner, joint and effect before expanding the asset inventory. Keep Outcast's missing stormtrooper and shadowtrooper samples diagnostic.

## X4 damage and corpse cleanup

Academy arena NPC_reactions.c and NPC.c at d71d53e8, OpenJK and 4446b0530 distinguish enemies from allies already fighting. FriendlyPainJK3MP treats client zero and charm separately. Stray fire can trigger pain or flight without paintarget or retargeting. Normal hits evaluate the maximum-health threshold before paintarget. ReadAcademyScenery, WriteArenaNPCs and Event_Create carry the authored pain and flight orders. ProtectPainPoseJK3MP respects protected voices, choking, cartwheels, crouching and busy weapons. Retain the disabled random pose choice and guard an unset animation index.

State_Dead preserves the arena death clock even without an animation. RemoveBody schedules hidden retirement on the next 100 ms tick and CorpseInUse checks the specific captured victim. Check release, script and key holds, missing death poses, R5 delay and hidden retirement. Verify the ally warning and choke cues against each converted profile. Campaign actors retain separate ordering and Outcast MP has no equivalent NPC callback. See the [effect placement review](jkx-presentation-source-inventory.md#x4-damage-and-corpse-cleanup).

## X5 dialogue and voice routing

Compared the SP NPC sounds and Imperial Probe decisions at 85f5846 and d71d53e8, codemp NPC.c and OpenJK with 78989f501, 456ece435 and 4446b0530. The arena ground droid and seated passenger now share class samples and expiry. G_DroidSounds checks the passenger at 50 ms intervals and spends a 1-in-21 draw only after expiry. Its other controlled branch is disabled in Raven. Test mounted R2/R5/Gonk chatter across pause and compare a patrolling droid.

Both SP probes use AUTO for anger and chatter. Retain the anger exclusion and distinct patrol and combat delays. Academy MP still lacks the arena probe profile, spawn and flight controller. Q3ArenaNPC and ThinkJK3MP need that actor before a remote patrol-to-combat check. Do not substitute a deployable. Academy Jawa flight retains the one-in-four gate, but none of the four supplied archives contains ooh-tee-nee. The native voice importer needs a verified sample before audible escape can be checked.

MindTrickJK3MP chooses the ordinary confusion response from alert and investigation state, including client zero. AddVoiceEventJK3MP protects a pending script voice and preserves debounce for missing samples. Check an organic soldier after media refresh and silence on an unsupported rig. See the [Jedi rules](jkx-jedi-source-inventory.md#x5-dialogue-and-voice-routing).

## X8 scripted actor placement

X8.1 compares NPC_RunBehavior and NPC_spawn with the dispatch introduced in 4046aceac and 466ab006b. JK2MP has no corresponding campaign specialist path. These findings describe source behavior. See [qualification](jkx-sourcemap-qualification.md#x8-scripted-actor-placement) for executable checks.

* npc.specialist-dispatch JK2SP + JK3SP. 85f5846 code/game/NPC.cpp NPC_RunBehavior:1668–1799 and d71d53e8 code/game/NPC.cpp:1904–2179, OpenJK codeJK2/game/NPC.cpp:1622 and code/game/NPC.cpp:1856. Both dispatch forced march before the enemy infantry/team switch. Stormtrooper.cpp TrooperDispatch previously let enemy state and attack checks through irrespective of march. Now gates all three consumers together. jkxNPC::ForcedMarch in ai/NPC.cpp retains the earlier saber and cinematic gates. Academy SP alone dispatches howler, saber droid, melee Reborn including destroyer, Fett, CLASS_ROCKETTROOPER, Rancor, sand creature and Wampa before forced march (jk3sp/ai/Specialist.h PreMarchClassJK3, FlightSpecialistJK3). Flight specialists also precede team checks. Tusken rifle/staff and Noghri weapon decisions remain after march. The authored rocket-flag Stormtrooper is CLASS_STORMTROOPER; it is not the jetpack class. Source implemented for these resident dispatch decisions. Native actor class and specific behavior sets remain separate, no arbitrary class replacement e.g. giving a Stormtrooper a Jedi brain by script. Check armed, disarmed, changed allegiance, forced march and release, including a navgoal and the different Academy rocket classes.

* npc.specialist-dispatch JK3MP. d71d53e8 codemp/game/NPC.c:1397–1576 vs OpenJK codemp/game/NPC.c:1322. Preserve release weapon-based Jedi dispatch (OpenJK also selects non-saber Reborn/Jedi). Wampa, Rancor and Fett own behavior before march. Existing Disabled ATST matches the actual assert-only NPC_BehaviorSet_ATST in the release. Interrogator, Mark I/II and Galak similarly disabled. PreMarchClassJK3MP now shared by SpecialistJK3MP and jkxNPC::ForcedMarch, preventing the ordinary march wait guard in other consumers from overriding those classes. jkxNPC::ThinkJK3MP evaluates the observer gate before the wait branch, previously buried in PerceptionJK3MP which the wait skipped (NPC_AI_Default.c:934–943, NPC_SomeoneLookingAtMe). Source implemented for resident cast. Remote, Seeker, probe and sentry independent arena profiles/AI remain a separate N12/N13 dependency; no substitution. Test armed viewer turning on and off the goal-holder in PVS, changing orders and preserving scripted goal; contrast MP howler after march and SP howler before it. No JK2MP NPC equivalent.

* npc.trooper-profile JK3MP. d71d53e8 codemp/game/g_spawn.c:574–577, NPC_spawn.c:2967–3033, NPC_stats.c:2279 and bg_saga.c:84, OpenJK NPC_spawn.c:3097. Q3ArenaNPC.h arenaRoles, ArenaNPCRole now accept StormPilot generic spawn and NPC_Tie_Pilot unconditional override. Retail ext_data/npcs/stormpilot.npc has class Stormtrooper, team enemy, 30 HP, WP_BLASTER_PISTOL, worker2 voice. Model and default skin present in Academy. Existing ArenaStormTrooper and jkxNPCSpawner::Spawn choose a regular once before retries. Event_BeginJK3MP calls InitNPCLoadout server-side. The rocket variant already equipped WP_ROCKET_LAUNCHER but InfantryWeaponJK3MP excluded it, leaving no attack producer. InfantryBehaviorJK3MP and Infantry.h now admit rockets through ShootJK3MP with NPC_combat.c:694–703 burst intervals, NPC_AI_Stormtrooper.c:2542,2624,2691–2722 close-range ally veto, suppression radii, recovery delay/cancel and hard stationary one-in-four alternate command. UpdateGaitJK3MP retains goals during launcher recovery. ShiftNPCTimersJK3MP shifts shotTime through pause. No packet changes. Source implemented for profile choice/loadout and attack selection. Keep player-facing verification pending, especially alternate rocket tracking under existing projectile machinery and NPC gun visibility. SpawnJK3MP client precaches, ReplayEquipmentJK3MP handles powers and sabers, no independent fixed gun-hand submission found there. A separate ranged presentation owner must confirm visible weapon attachment/switch upon PVS entry before claiming that visual.

## X8 navigation and orders

X8.2 follows f5a434097, 34f5b3ae6, 66904d502, 597ea628f and dbcfa156c. Compare d71d53e8 codemp/game with OpenJK and both campaigns. JK2MP bots retain the player movement path. The changes preserve native physics, server authority and existing packet fields. See [qualification](jkx-sourcemap-qualification.md#x8-navigation-and-orders).

* npc.forward-gait.clip JK3MP source implementation. d71d53e8 codemp/game/bg_pmove.c PM_Footsteps:5027, g_active.c:2315-2345, OpenJK codemp. Existing jkxNPC::ForwardGaitJK3MP/HumanoidGaitJK3MP select direction, crouch, weapon and speed. Previously SDK State_Legs_Idle, State_Legs_Move and State_Legs_MoveThink stopped a command without move.fl.moving, and UpdateRunStatus forced walk. They now use MovingLegs -> jkxNPC::MovingLegsJK3MP and jkxNPC::DirectGaitJK3MP for Academy arena direct commands, including pure sidesteps, stops and changed owners. idAI::AnimMove sends the same command through GetAnimMoveDelta without a route, keeping inertial movement independent of blending. Other titles, ordinary routes and SDK movement retain their existing paths. Test changed enemy, no active nav goal, stop with old route, and first remote pose after PVS re-entry.

* npc.forward-gait.plant keep JK2SP + JK3SP partial and JK3MP open. 85f5846 code/game/bg_pmove.cpp PM_Footsteps:4835 and d71d53e8 code/game/bg_pmove.cpp:7943 differ from arena. jkxJedi::SaberGait, jkxNPC::GaitBlendTime, UpdateGait, UpdateGaitIntent already separate clip, visible rate and command travel. No new SP rate or contact offset justified without measurements. Animation/IK owner to repeat the 64 ms low-ankle windows per Forward gait blends against OpenJK (including boot depth, transitions, remote MP). JK2MP bots take player path, no NPC. Preserve existing blend assessments.

* npc.navigation-jump.rule JK3MP source implementation. d71d53e8 codemp/game/NPC_AI_Jedi.c Jedi_TryJump:4667, NPC_BSJedi_FollowLeader:5706 and OpenJK. jkxNPC::JediFollowJK3MP now retains guide focus on a blocked destination retry. DirectGaitJK3MP allows the guide only if still the active goal. UpdateGaitJK3MP -> JediGaitJK3MP consumes direct movement on guide and enemy, bypassing SDK route clamping. Native idPhysics_Monster::Evaluate uses current.velocity rather than route delta on upward launches (upspeed > 1) and airborne frames, then resumes floor stepping. Check normal and Force jump against an elevated, grounded guide, retry a blocked endpoint and replace the guide in flight.

* npc.jump-order.launch JK3MP uses the paired order path. NPC.c:985, NPC_behavior.c NPC_BSJump:733-917, g_ICARUScb.c Q3_SetBState:2505, OpenJK codemp NPC_behavior.c:749. SetOrderJK3MP/ApplyOrderJK3MP -> SetBehaviorOrder(8) captures a live move or held goal by spawn ID before route cleanup, stops old ground commands. State_WaitOrder -> UpdateJumpOrder uses ScriptJumpVelocity with 100-unit apex correction and no knockback for Outcast + JK3MP (!AcademyBehavior). ClearJumpOrder and ClearGoal on landing. Nonhuman missing clips no longer wait on idle. ExportArenaMedia appends BOTH_CROUCH1, BOTH_INAIR1, BOTH_LAND1 after established event indices. All 41 installed Academy arena humanoid clip libraries with BOTH_KYLE_MISS have the three real MD5 clips, pre-refresh jk3_arena_npcs.def lacks the named bindings. Refresh via python tools/build/stage_academy_specialists.py arena-actors --q4 "$q4" --academy "$academyBase". Check an active leader movement followed by SET_BEHAVIOR_STATE BS_JUMP and remote leg/torso playback, not SET_NAVGOAL (warning-only in codemp/game/g_ICARUScb.c:4817).

* npc.noclip-order.travel JK3MP uses the paired order path. Q3_SetBState:2451-2484 enables collision bypass unlike plain G_ActivateBehavior. NPC_behavior.c NPC_BSNoClip:1160, bg_pmove.c PM_NoclipMove:3385, PM_CmdScale:1177, OpenJK agree. SetBehaviorOrder(5) -> SetNoClipOrder -> idAI MOVETYPE_CUSTOM -> jkxNPC::CustomMove uses the arena run profile, walking limits, horizontal-only scaling denominator and acceleration 10. Campaign acceleration 12 preserved (both original SP bg_pmove.cpp files). Goal consumption pops ClearGoal, exiting restores prior move type and raises origin 0.125. Test an existing leader goal behind a brush, then SET_BEHAVIOR_STATE BS_DEFAULT and obstruction. A vertical-only command has zero scale as authored.

npc.leader distance/alert/combat — implemented for existing infantry and saber actors, partial for roles without weapon/profile bindings. NPC_behavior.c NPC_BSFollowLeader (OpenJK:542) called by NPC_BehaviorSet_Default/Charmed and NPC_BSJedi_FollowLeader. NPC_AI_Default.c NPC_BSDefault also falls back to leader if no enemy and no goal, or goal is leader and not pending. Actual leader producer: w_force.c WP_ForceMindTrick sets client->leader. jkxNPC::MindTrickJK3MP -> Charm -> SetLeader. Pin SET_LEADER, SET_FOLLOWDIST and SET_FORCED_MARCH warn. OpenJK restores setters. No invented commands. jk3mp/ai/NPC.inl ThinkJK3MP -> JediFollow.inl FollowLeaderJK3MP (also from JediFollowJK3MP after jump attempts) keeps leader through acquisition. alert owner, lastAlertID, attack delay, guide enemy and replacement deadlines. Uses JediFollowStepJK3MP 96/half/0.83/1.33, ground steering MoveToEntity and reversed command for retreat. FollowerFireJK3MP -> ShootInfantryJK3MP or JediWeaponCommandJK3MP. NPC_senses.c NPC_GetHFOVPercentage uses yaw for both strict gates, including vfov. NPC_utils.c NPC_AimWiggle and NPC_UpdateFiringAngles share a 250..2000ms deadline, 7-degree decay. Extracted ai/FollowerAim.inl jkx::FollowerAimPoint + TurnFollowerAim also used by NPC_Weapon.cpp UpdateFollowerAim (both SP), existing SP timing and aim adjustment unchanged. Check blue caster rank-3 charm on red armed infantry, move near/far/above, a suspicious alert then second opponent, ensure attack without losing formation. release leader on death/instance change. Player targets lack an NPC-style GetEnemy, guide adoption uses AI guides. no appointed leader script in pin. Native roles can supply named Jedi guides.

npc.patrol-order — NPC_AI_Stormtrooper.c NPC_BSST_Attack fails NPC_CheckEnemyExt(false) on allied contact loss -> NPC_AI_Default.c NPC_BSPatrol (OpenJK:672). jk3mp/ai/Infantry.inl InfantryBehaviorJK3MP now supports player-side infantry and calls JediFollow.inl AlliedPatrolJK3MP on failed recheck. Strict vigilance deadline, hunt on acquisition, otherwise clear investigation and walk remaining goal. BSRun and BSMove are dead helpers (only comments/declarations in d71d53e), not BSTable entries. The active fallback has a server owner. Check retained goal and strict equality with old enemy no longer valid. Moved jkx::PatrolDue, PatrolDeadline, GuardScan sp/ai/Patrol.h -> ai/Patrol.h. original header still includes shared policy for both campaigns.

npc.stand-guard — NPC_behavior.c NPC_BSFollowLeader missing-leader case -> NPC_AI_Default.c NPC_BSStandGuard (OpenJK:201). GuardLeaderJK3MP tests draw <0.5 only without an opponent, PickEnemyJK3MP with proper instance and visibility. pain contact bypasses draw. Test spawnscript bs_follow_leader on leaderless infantry, or remove guide. Keep partial for NPC_BSIdle on missing Remote/ImperialProbe/Sentry class execution. ordinary droid default is not an alias for a flyer idle. Check patrol walk toward remaining goal on those profiles when bound.

npc.orders — NPC.c NPC_ExecuteBState/NPC_RunBehavior, NPC_utils.c G_ActivateBehavior, g_ICARUScb.c Q3_SetBState/TempBState/DefaultBState. Behavior.inl OrderIndexJK3MP, SetOrderJK3MP, ActivateOrderJK3MP, ApplyOrderJK3MP, RunBehaviorJK3MP, Behavior.h EffectiveOrderJK3MP select temporary, active and fallback. scripted NOCLIP uses actual SetBehaviorOrder while raw BSET does not acquire custom physics. Script hook Event_SetScriptField by coordinator. NPC_ExecuteBState removes primary/alt attacks on FL_DONT_SHOOT or non-enemy shooters vs surrendered/forced NPCs. ProtectedTargetJK3MP + ProtectedOrderJK3MP checked at InfantryBehaviorJK3MP, BobaFireDecideJK3MP, FollowerFireJK3MP, ThinkJK3MP and JediWeaponCommandJK3MP before native commits. Check exact deadline + held saber. Protected outcome partial on actual producer: NPC_behavior.c NPC_CheckSurrender has all affirmative calls commented out. active NPC_Surrender is BSFlee's unarmed, failed/retreat route, requires arena flee owner. Forced march setter inactive in pin. No surrender based on SP rules.

npc.follow-route — retain partial. NPC_move.c #if 1 uses NPC_GetMoveDirectionAltRoute, active JK3MP goals feed MoveDirectionJK3MP, FollowRouteJK3MP and failed-edge caches. No additional switch in this batch. Direct legacy NPC_GetMoveDirection -> NAV_MoveToGoal callers NPC_AI_ImperialProbe.c:250, Remote:206, Seeker:274, Sentry:400 require those flying NPC roles in Q3ArenaNPC.h and runtime dispatch. Holdable seeker is distinct. Check direct flyer chase through obstruction when those actors exist.

## X8 investigate and form squads

### Infantry alerts

History 415b563a3 patrol sight, dbcfa156c specialist dispatch and 52555624e orders. Compared d71d53e codemp/game with OpenJK and both campaigns (85f5846 and d71d53e code/game/AI_Stormtrooper.cpp). JK2MP has no equivalent ICARUS NPC path. JK3MP server owns behavior via ThinkJK3MP -> RunBehaviorJK3MP / InfantryBehaviorJK3MP. Existing native transforms, gaze and voice events present results. No snapshot or save edits.

* npc.investigate request — supported for current armed infantry. NPC_AI_Stormtrooper.c NPC_BSST_Patrol, NPC_ST_InvestigateEvent, NPC_BSST_Investigate -> jk3mp/ai/Infantry.inl InfantryBehaviorJK3MP and Investigation.inl InvestigateJK3MP. Stealth precedes alerts, discovery validates living opposing client before firing delay, sound sets roam time, repeated investigation adds two up to four. G_GetLightLevel returns 255. Only failed expansion requests InvestigationPointJK3MP, not a 512-unit floor miss. Approach at 16 with a 32 box overlap, walking refreshes the 5s/count timer. Patrol danger only shortens the timer. InvestigationSpeechJK3MP -> AddVoiceEventJK3MP with commander, team, individual throttles. Staged jk3_arena_npcs.def includes look, sight, sound, giveup, detected and cover. Check two successive suspicious sounds, interrupted investigation, raised source, bad floor versus blocked hull, danger while investigating. Commander holds squad speech deadline, so changing commander before expiry may differ from a stable squad timer.
* npc.investigation-scan rule — supported. ST_LookAround and ST_OffsetLook in both SP titles and JK3MP share ai/Investigation.inl jkx::InvestigationLook. Retained jkxStormtrooper::InvestigationLook wrapper, added jkxNPC::InvestigationLookJK3MP -> GetWatchPoint. First actual point incl height then head height 64 forward, +45, -45. Check each quarter and pause, expiry strictly after deadline.
* npc.sleep-shuffle rule — supported. NPC_ST_SleepShuffle / NPC_BSST_Sleep -> SleepJK3MP, shared jk2::SleepShuffle (constexpr), InfantryPatrolJK3MP. Discovery targets live slot zero in pin, unlike OpenJK's later nearest-player scan. Other events first try awakescript then STIR 4000/2000 or the direct stealth retry. Check tie deadlines, slot zero dead, and closer second client.
* npc.sleep-wake rule — supported. NPC.c NPC_BehaviorSet_Default -> NPC_behavior.c NPC_BSSleep -> SleepJK3MP -> ActivateBehaviorSlot("awakescript"), backed by Q3ArenaNPCMap.inl and NPCSpawner.cpp. Crucial correction to old test premise: nominal generic sight and trooper sound are BOTH scanned on the JK3MP server because G_CheckAlertEvents (NPC_senses.c:499–548 pin and OpenJK) ignores both switches. Existing BestAlertEvent preserves this, sound wins ties. Test generic R5 with sight alone and sound alone, neither with dead slot zero. Exclude Wampa's unconditional class routine.
* npc.danger-response rule — partial. Current stormtrooper classes call StartFleeJK3MP. G_CheckForDanger -> CheckForDanger, DangerJK3MP from active investigation, ungrouped combat and SquadOrdersJK3MP. A hostile alert without no_flee requests 3000–6000 ms of flight and a cover call even when no fallback point exists. Active JK3MP staged enemy classes use blaster family, melee, repeaters, rockets and flechette. No dedicated alt-disruptor sniper, thermal or baton grenadier profiles. Boba uses Jedi/seeker dispatch. If those profiles are introduced, NPC_AI_Sniper.c and NPC_AI_Grenadier.c require their own patrol/attack calls, including no extra ST cover cue. Check hostile, own, allied, nonclient and no_flee alerts, commander below ensign versus officer, cover/no available point.

### Squad lifetime

* npc.group.refresh JK3MP implemented at source. d71d53e8 codemp/game/NPC_AI_Utils.c AI_GetGroup:443, AI_ValidateGroupMember:342, AI_RefreshGroup:740, AI_UpdateGroups:964, NPC.c:2009, g_main.c:3771, OpenJK codemp/game/NPC_AI_Utils.c. jkx::CombatSquadJK3MP called on patrol or attack, CurrentSquadJK3MP, SquadAcceptsJK3MP, RefreshSquadsJK3MP, RefreshGroupJK3MP, SetSquadStateJK3MP, ShiftSquadsJK3MP, ClearSquadsJK3MP. Existing jk2::squad_t holds each instance's 32 groups of up to 31 spawn IDs. Server-only ownership, no SP save or snapshot changes. Reuse jk2::EnemyMorale with codemp's starting sidearm identity. Strict rank promotion, 2 s initial validation then 500..2500 ms, no-groups, d_noGroupAI, confusion, class and weapon exclusions, idle 384+PVS, shared target or unaware member in PVS, 7 s personal expiry. Earlier groups absorb compatible later groups below the strict 31-member merge cap. JKX guards world instance, hostility/team consistency and recycled slots at native boundaries. Start/clear and competitive pause via Game_local.cpp. MP differs from 85f5846 and d71d53e8 code/game/AI_Utils.cpp on melee vs baton, special-class exclusions, session ownership and actor registry. Outcast MP has no corresponding NPC execution.
* npc.group-contact.rule JK3MP implemented. NPC_AI_Stormtrooper.c:2442-56,2529-2587 -> jkxNPC::InfantryBehaviorJK3MP, jkx::CommandSquadJK3MP before current member contact, jkx::SquadContactJK3MP after muzzle check. Personal timestamp advances on PVS only. Direct LOS updates shared sight + position independently of cone. Safe shot advances separate shared shot clock. Orders run once per server frame, first eligible attacker, highest officer remains nominal commander. Script/goal interruption stays with StartFleeJK3MP and SquadOrdersJK3MP.
* npc.squad-order.rule JK3MP implemented. NPC_AI_Utils.c:112-211 AI_SetClosestBuddy and AI_SortGroupByPathCostToEnemy. Pin and OpenJK look up the enemy waypoint on both ends so equal costs retain entity order at CombatSquadJK3MP formation. Stable removals and new joins append. Existing jk2::squad_t::ClosestBuddy shares strict integer squared-distance tie (includes self), consumed by JKX_SQUAD. No retail speech consumer requires caching the ID. Check two overlapping actors 0.99 squared apart and equal ranks.
* npc.officer-loss.rule JK3MP implemented. g_combat.c:2283-89, NPC_AI_Utils.c:620-697, NPC_AI_Stormtrooper.c:60,227-257, NPC_behavior.c NPC_StartFlee and OpenJK equivalents. Outcast SP active (AI_Utils.cpp:604), Academy SP fully commented (:582), Academy MP active. jkxNPC::Killed first-death server guard releases point then jkx::SquadMemberKilledJK3MP -> OfficerLossJK3MP, deletion, commander re-election, separate existing DeathAlert. jk2::TrooperAggression, OfficerPanic reused. Ensign loses aim and aggression but does not steady the group. Higher surviving officer blocks panic. Nearby (<256) or rank roll drives 3000..5000 ms flee or mark cover, separate aggression and two cumulative aim rolls for grunts. Re-resolve spawn IDs after scripted flee. Restoring/changing instance, delayed removal and recycled IDs rely on live spawn validation, not serializing membership. Death trigger must not fire on scripted hide/removal.
* Live qualification pending. X83SharedTest.inl at global scope in JK2CombatPolicyTest.cpp. In Academy arena with d_predictionLog 1 recruit infantry under a commander, follow JKX_SQUAD (contact 0 none/1 PVS/2 visible/3 safe), JKX_SQUAD_ORDER and JKX_SQUAD_LOSS. Change scripts and targets, pause, cross an instance boundary, remove/reuse a slot, kill commander with and without a lieutenant, then compare crew flee/cover and post-pause morale recovery. Existing infantry dispatch must be exercised in gameplay. No new asset dependencies.

### Maneuver orders

Compared d71d53e8 codemp/game/NPC_AI_Stormtrooper.c, NPC_combat.c, NPC.c, g_main.c and g_timer.c to OpenJK codemp/game, 85f5846 code/game/AI_Stormtrooper.cpp (Outcast SP) and Academy SP. JK2MP has no corresponding server infantry dispatch. History 4046aceac and 9c1bc7cb2 supply campaign orders. 52555624e still used a local infantry scan. New paths require Academy server group dispatch through Infantry.inl -> jkx::CommandSquadJK3MP -> jkxNPC::SquadOrdersJK3MP (once per frame), then contact and jkxNPC::CheckScoutArrivalJK3MP. No replicated state changes.

- npc.scout / delay. Supported decision. ST_Commander:1753,1837-1867,2050-2090 and ST_TrackEnemy, ST_ApproachEnemy, ST_HuntEnemy:1535-1576. Same strict >10000 ms last direct sight as JK2SP:1790, not Academy SP:1923 (>7000). Shared jkx::SquadEnemyContact with Outcast timing. >5000 since clear shot requires roam done and inclusive 0..member-count draw. Track uses the stored observation, hold 500..1500, attack 1000..2000, not the current enemy. Approach tries a clear close point before direct pursuit. Lost for >180000 goes to waypoint search where reachable. d_asynchronousGroupAI default 0 cheat active as in NPC.c and g_main.c. Keep outstanding track order instead of perpetually rescheduling stick. Verify using two eligible troopers in same PVS, remove LOS and compare first track=1 order to last group sight. Separately obstruct only the clear shot.
- npc.scout-arrival / rule. Supported. ST_CheckMoveState:1212-1350. Direct pursuit waits through stick then needs LOS and clear shot. Temporary goal stops within 16 or scout LOS and enemy distance squared <=10000 (same JK2SP:1281, distinct Academy SP LOS flag). jkx::ArrivedJK3MP shares ScoutReachedSP proximity choice. CheckScoutArrivalJK3MP uses native ReachedPos, short attack delay and roam only for temporary goals, verifies displaced CP after arrival. Verify 100 vs 101 and blocked shot in each pursuit.
- npc.reserve / reserve. Supported for active native combat points. ST_GetCPFlags, ST_Commander:2204-2327, NPC_CollectCombatPoints/NPC_FindCombatPoint:2574/2693 and NPC_ReserveCombatPoint/NPC_SetCombatPoint:2925-2984. jkxNPC::FindCombatPoint, RouteToFreePoint, jkx::ReserveCombatPoint and idAI::ReleaseCombatPoint share route/ownership with SP. JK3MP collects around enemy rather than Academy SP actor. Native AAS or jkx::SquadRouteJK3MP (clear hull or FollowRouteJK3MP) then StartMove, 8-unit CP goal, instance and reciprocal spawn IDs. Test one reachable authored marker contested by two living members, script interruption/death and reuse, same location separate instance. Check map publication and encounter availability separately. No promise of identical native path/ranking or movement-speech coverage.
- npc.transfer / transfer. Supported. ST_Move:369 and ST_Commander:2030 call ST_TransferMoveGoal:1596, also JK2SP:379/1991 but inactive in Academy SP. CheckScoutArrivalJK3MP tests native obstacle and slide blocker. TransferMoveGoalJK3MP requires same valid squad, enemy and instance, preserves pending scripts, validates receiver route then changes the reciprocal claim and marks donor failure. Temporary/direct goals transfer too. Six absolute deadlines follow ST_TransferTimers:1581, including reading scout and writing scoutTime. Check old and new point IDs with same-squad obstruction then repeat with script lock, enemy or instance mismatch.

A lone trooper can claim cover independently of chase orders. Arrival ends flight before its deadline and uses the server maximum health for the duck interval. Forced marches release the old point. Disarmed actors without cover try a waypoint away from danger before surrender. Shared point ownership and native route cost remain separate from server tactical selection.

## X8 choose cover and engage

### Capture orders, goal fire and lost enemies

The two campaign NPC_behavior implementations and d71d53e8 codemp/game/NPC_behavior.c agree on NPC_BSAdvanceFight. OpenJK retains the lack of a BSRun call. JK2MP has no corresponding scripted NPC. Compare JKX 717dda4ae and 52555624e with the new arena path.

* npc.advance. The converter admits SET_CAPTURE through the named target formatter. Event_CaptureGoal resolves the first matching live marker in the instance. RunBehaviorJK3MP updates the stationary capture task on a server decision tick. State_WaitOrder keeps the SP poll. UpdateAdvanceFight refreshes the 16-unit destination and 100000 ms deadline, completes the idle behavior command, then checks the target, range, center and head traces, ally obstruction and suppressive miss. Both titles retain NPCCheckAttack's aggression roll before shotTime. OrderFireJK3MP uses native server rifle execution. Check the script join with no marker, a moving marker, and an ally in the second lane.
* npc.navigation-fire. Both campaign titles and JK3MP check the current goal before firing. UpdateNavGoalCombat allows a retained enemy with LOOK disabled but never a new search, and rejects completion and overlap. NavigationFireJK3MP preserves the scripted move and dispatches through the existing server weapon. The original MP SET_NAVGOAL warning remains intentional. Exercise a supplied native move and clear the goal before release.
* npc.hunt-and-kill. NPC_BSHuntAndKill has no active standalone caller. In both Academy server trees NPC.c reads NPCAI_LOST but the game never sets it. A blocked move alone cannot cause a new pursuit transition. TrackPursuit shares the range-first hidden target decision with both campaigns. A recent waypoint belongs to a specific opponent generation. Only a hunter pursuing that opponent searches there on loss outside PVS. The server uses its own waypoint graph. The radius assignment in g_trigger.c is commented out. NPC_AI_GalakMech.c writes hiddenDist from its lob velocity. The Academy MP specialist owner still needs that producer. Check a hunter inside range, across a PVS boundary and alongside a different scripted destination.

### Academy campaign troop targeting

Raven d71d53e8 code/game/AI_HazardTrooper.cpp CTroop::ScanForTarget and RegisterTarget, NPC_utils.cpp G_ValidEnemy and CalcEntitySpot, NPC_reactions.cpp G_CheckControlledTurretEnemy agree with OpenJK. Leader scans current origin or leaned eye point. Visual target aim uses head minus 10, knowledge records origin. g_turret.cpp finish_spawning_turret and SP_PAS permit ordinary non-turbo turret and portable enemies except protected teams. g_emplaced.cpp:374/619/1061 marks occupied guns only. Trooper_Think retains the target gun while G_SetEnemy selects its controller. Shared glass behavior compared 85f5846 NPC_senses.cpp:739 and d71d53e8:911. JK2SP + JK3MP ST_Commander and JK2MP bots do not enter this formation path. History adcc61f95, 0f0a705f7. Warm references find State_Trooper calling the campaign owner.

JKX jk3sp/ai/Troop.inl jkxStormtrooper::ScanTroopTargetJK3, TrooperThinkJK3, TroopTargetJK3, TroopScanPointJK3 and TroopAimPointJK3 consume actor lean or eligible nonactor without unsafe cast. Troop.h covers eligibility and aim. ai/NPC.cpp exposes ActorSideSP and ControlledEnemySP and extracts jkxNPC::SightLineSP from TargetVisibleSP retaining both SP sight checks while the troop uses a single candidate point. ai/CeilingTurret.h exposes Turbo. SetEnemy rechecked after callbacks. idAI::SetEnemy guards actor list insertion and ranged attack permits nonactors via CanAimInfantryWeapon. No new save keys.

X84SPTest.inl covers eligibility, lean signs and hearing. Check the flank, heavy, lane and shove fixtures. Extend in-map with DebugActions JK3_TROOP_TARGET for partial-cover left/right lean, three vs four glass panes, team-protected, hostile, turbo and portable turrets, mounted gun dismount and save/restore. Pmove computes resultspeed from completed displacement. TroopMoveSpeedJK3 uses the player or monster physics delta from RunPhysics and the simulation interval, including zero displacement after a blocked move. The native saved origin already participates in physics rollback. Static turrets supply zero. Check blocked movement and kneeling at the formation boundary.

### Arena contact and withdrawal

Git 8a0fd2c28 (X8.3), 52555624e and dbcfa156c supersede the roster/dispatch blockers noted against 6521766f1. Warm jkx resolver 23.1.7 references on NPC.h:InfantryBehaviorJK3MP found only the declaration; manually confirmed .inl dispatch through NPC.cpp -> NPC.inl:ThinkJK3MP (server Default, normal order) -> Infantry.inl:InfantryBehaviorJK3MP and Squad.inl. JK2MP 85f5846 CODE-mp/game has no corresponding NPC execution. Both SP AI_Stormtrooper.cpp releases have these routines, but Academy SP AI_Utils.cpp comments out officer-loss and substitutes distinct steering. These changes apply only to Academy server NPCs. No save/wire or asset changes.

* npc.trooper-aggression.rule: d71d53e8 codemp/game/NPC_AI_Stormtrooper.c ST_AggressionAdjust:60, NPC_AI_Utils.c AI_GroupMemberKilled:620 and OpenJK codemp equivalents. Group.inl:OfficerLossJK3MP -> DropAggressionJK3MP uses shared ai/SquadTactics.h:jk2::TrooperAggression via server side. Player team clamps 1..7 and others 3..10. First -1 including ensigns, then -3 on cover only. No invented decrement on ordinary pain. Check rank-dependent first loss and cover under both teams.
* npc.trooper-cover.rule: ST_MarkToCover:227 called on failed officer panic roll. Group.inl:OfficerLossJK3MP sets underFire, attackDelay 500..2500 ms and penalty, rechecks speaker membership and group size before InvestigationSpeechJK3MP(snd_cover1..5). Squad.inl:jkxNPC::SquadOrdersJK3MP consumes underFire via UnderFirePointFlags and routes available cover. Close threats outside PVS no longer force reposition. Check 255 vs 256, hidden threat, wounded member with/without ensign.
* npc.trooper-pain.rule: NPC_spawn.c NPC_PainFunc -> NPC_ST_Pain:260. NPC.inl:Event_BeginJK3MP selects non-saber storm/swamp via Reaction.h:TrooperPainJK3MP. PainJK3MP releases troop crouch and applies ai/Stormtrooper.h:jkx::TrooperPainPosture before ordinary response (underFire, clear duck/hide, 2 s stand). PushVoiceJK3MP on nonfatal zero damage includes ignored attacker. ThinkJK3MP releases timer/interrupt ownership. Verify zero-damage pushes plus standing hull clearance after duck.
* npc.trooper-pursuit.rule: ST_TrackEnemy:1536, ST_ApproachEnemy and ST_HuntEnemy -> Squad.inl:SquadOrdersJK3MP, CheckScoutArrivalJK3MP; ST_Move:338, ST_HoldPosition:282 -> CheckScoutArrivalJK3MP, TransferMoveGoalJK3MP and new jkxNPC::HoldPositionJK3MP. Keep existing timers and autonomous transfer. New enemy contact and failed-route handling clears retreat, sets verifyCP 1..3s, fails point and holds. Lost goals drop runner state. First scout issues deferred snd_chase1..3 after route start. Infantry.inl:BlockedShotJK3MP reuses jk2::ResolveBlockedShot, including absolute max(roamTime,stick), preservation of attackDelay (pin and OpenJK write unused attakDelay). InfantryBehaviorJK3MP applies stationary hull duck, runner suppression and path-facing. Check route blockage with teammate vs enemy, loss of a point during pursuit, scripted interruption, cover fire behind a moving scout.
* npc.trooper-withdrawal.rule: ST_StartFlee:241 and NPC_behavior.c:G_StartFlee -> Group.inl:OfficerLossJK3MP -> Retreat.inl:StartFleeJK3MP(enemy,member origin,3000,5000,great=true). Script interception, routed retreat, no armed blind fallback. Shared membership speech check after script. InfantryBehaviorJK3MP and CheckScoutArrivalJK3MP keep armed retreat path-facing and prevent firing backward; on cover clear flee and duck 100ms per missing health. Disarmed navigation and surrender separately owned by Recovery.inl/Retreat.inl. Check officer kill with and without reachable cover, flee script and member removal, respawn/slot reuse and pause.

### Disarm, surrender and weapon recovery

History 8a0fd2c28 (alert and danger response), 52555624e (movement), 415b563a3 (patrol), 88b4b9264 (arena item handling). Compared pinned d71d53e codemp/game with OpenJK codemp/game. These are server NPC decisions only. No JK2MP NPC branch, campaign handlers unchanged. No wire or save change.

- npc.flee — NPC.c NPC_RunBehavior (pin 1506, OpenJK 1431), NPC_behavior.c NPC_StartFlee and NPC_BSFlee → jkxNPC::ThinkJK3MP, RecoverWeaponJK3MP, StartFleeJK3MP, UpdateRetreatJK3MP. Unarmed enemy infantry starts 5–10s great danger flight before normal weapon dispatch. Script and existing flight take precedence. Cover sets bs_hunt_and_kill, handles RETREAT arrival via CheckScoutArrivalJK3MP. Without cover use the stored danger and waypoint flight, finish expiry command. Check that repeated commands never extend the initial deadline and scripted takeover releases route.
- npc.surrender — NPC_CheckSurrender has its positive branches commented out in both trees. No armed low-health disarm or ordinary surrender. NPC_BSFlee unarmed failed getaway/reverse → UpdateRetreatJK3MP, jkx::SurrenderJK3MP, SurrenderCueJK3MP. Busy/knocked down rejected. One-second surrender, personal speech reset and PUSHED cue only past five seconds since previous expiry. Check blocked retreat and delayed cue.
- npc.weapon-recovery find — NPC_combat.c NPC_CheckGetNewWeapon (pin 3061), NPC_SearchForWeapons and NPC_SetPickUpGoal, OpenJK 2947/3007/3020, g_items.c CheckItemCanBePickedUpByNPC → RecoverWeaponJK3MP, EligibleDropJK3MP, RecoverDropJK3MP. Search without panic or current goal, live enemy and eligible unarmed owner. Strictly nearest reachable dropped weapon in instance PVS, tie by slot. Raven LaunchItem leaves activator and s.time zero, so the three seconds are measured from level start, not trTime. Owner cooldown remains a separate touch restriction.
- npc.weapon-recovery travel — RecoverWeaponJK3MP snapshots goal at item feet with radius 11 and TRANSITION, validates spawn ID, releases previous combat point, cancels stale recovery. TouchWeaponsJK3MP → idItem::Event_Touch → PickupWeaponJK3MP reuses authoritative arena toss eligibility and quantity/cap rules. Touch_Item and Pickup_Weapon award ownership and ammo only. QAGAME bg_pmove.c PM_Weapon 6437 does not auto-select for humanoid WP_NONE + command WP_NONE. Check two NPCs racing, moving or expired drop, forced script, enemy death, pickup without automatic draw.
- Producer boundary — w_force.c ForceThrow, g_team.c OnSameTeam, g_combat.c TossClientWeapon → MP ForceThrow, ThrowArcMP, ThrowVisibleMP, jkxNPC::PullWeaponJK3MP, jkx::LaunchNPCWeaponJK3MP and LaunchItem. Shared caster geometry, native victim origin and instance, selective Academy infantry pull with droppable weapon, 256 inclusive 30/70/100 disarm, scaled velocity and knockdown. Native timed moveable drop, actor reserve and lowest remaining weapon. Siege rejects NPC targets. This doesn't claim general Jedi, Boba, mounted or non-droppable NPC Force responses or new NPC weapon presentation replication.

## X8 aim equip and fire

### Campaign blaster pistol

The original Academy NPC_spawn.cpp NPC_Begin and OpenJK code/game grant the offhand pistol to a blaster-pistol Reborn of at least lieutenant commander rank, subject to player weapon matching. A Saboteur with a similar name does not qualify. JK2SP and JK2MP have no such grant. JK3MP retains its own command policy.

The converted cultistcommando has rank 5, a shared cultist_grip mesh, both hang tags and the original BOTH_GUNSIT1 torso clip (7320, three frames at 60 Hz). NPC.cpp Spawn calls MountPistolsJK3 after the initial loadout. EnsureWeaponAttachment binds the right-hand weapon and Attach binds the second instance on the left. GetAttachedMuzzle uses the active hand and keeps presentation on the previous hand after launch. WP_FireBlasterPistol alternates on release. PM_Weapon selects BOTH_GUNSIT1. Keep the existing Q4 weapon event and shared projectile.

NPC_combat.cpp ChangeWeapon and ShootThink, following 827f1101d and 1e208c95f, use the actual second model for 4–12 follow-up inputs and 600/400/250 ms spacing. OpenJK retains burstMean only for save compatibility. RecordShotSP keeps the separate observer jitter and respects scripted spacing. Check the first flash, failed shots, last shot, re-equip and save during a burst. See [script orders](jkx-mission-source-inventory.md#x8-aim-equip-and-fire).

### Academy server

Followed 72ce1f756 (orders and squad cover), 8a0fd2c28 (perception and groups), 52555624e (allied following), 11b949d44 (projectile and Boba changes) against d71d53e codemp/game and OpenJK/codemp/game. JK2MP has no NPC command path. Campaign CanAttackEnemy and RunAndShootSP remain separate. JK3MP shares NPCCheckAttack, FollowerAimPoint, TurnFollowerAim and ResolveBlockedShot with other callers. MP motion, weapons and notifications use existing native server paths. No wire or persistence additions.

- npc.aim adjust — supported. G_SetEnemy/G_AimSet initialize, NPC_AimAdjust → InfantryAimJK3MP, AdjustAimJK3MP (Infantry.inl/.h). First call without a timer arms only, strict timer expiry, +2 clear, +1 obstructed, −1 PVS loss, bounds −30..stats.aim. Group casualties also affect currentAim. Ordinary infantry spread is separate. OpenJK renamed g_spskill to g_npcspskill. Check clear, ally and PVS-only contact across deadline.
- npc.attack-admission — supported for active ranged profiles. NPC_CheckCanAttack, NPC_CheckAttack and ShootThink → RunAndShootJK3MP, TrackVisibleJK3MP, TrackTraceJK3MP, ShotThroughGlassJK3MP (OrderFire.inl), TrackScaleJK3MP, NPCCheckAttack, ShootInfantryJK3MP. Probe eyes to origin/head/legs without VISRANGE, one weak pane, current facing shot rather than aimed destination, friend rejection, weak obstruction, two miss rolls, aggression, shot and weapon gates. NPC_CheckCanAttackExt has no callers. Native command models an infantry ATTACK pulse for defensive crouch. Check allied blocker and miss retry at exact timing, including pause.
- npc.attack-delay — FirstContactDelay (ai/EnemyContact.inl) correct MP centered target vs feet and animated eyes. NPC_AttackDebounceForWeapon → InfantryShotDelayJK3MP writes spacing for every shot independently of shotTime between burst rounds. ShiftNPCTimersJK3MP shifts deadlines. NPC_ApplyWeaponFireDelay special branches are thermal (700) and baton (300), absent from the current armed infantry roster. No generic additional delay. Check approach from behind vs front, same-team ally cap, first and last burst times.
- npc.duel-fire — NPC_BSST_Attack → InfantryBehaviorJK3MP, DuelFireJK3MP, suppress target with a saber facing an assigned saber opponent, independent of blade ignition. NPC_BSEmplaced has equivalent test but jkxArenaEmplaced::OperatorJK3MP accepts players only. Retain emplaced NPC dependency if assessed beyond ordinary actors. Check leaving a duel and continued ST input, then NPC gunner acquisition when available.
- npc.fire-lane request — supported. NPC_ShotEntity/CalcEntitySpot → ShotEntityJK3MP, InfantryChestJK3MP, InfantryLaneJK3MP, GlassBrushJK3MP, InfantryBehaviorJK3MP and BobaFireDecideJK3MP. E-11 ±2 sweep vs point to centered chest, walker exception, clear requires actual hit. ST_ResolveBlockedShot → BlockedShotJK3MP handles squad crouch/stand and original attakDelay typo. ST_CheckFireState reuses impact or forward head trace only if missing. Check obstructed crossfire near muzzle, caution threshold and runner change.
- npc.switch-weapon — NPC_Begin → Event_BeginJK3MP, InitNPCLoadout, InfantryBurstJK3MP, InfantryShotDelayJK3MP. Preserve initial cadence after point-blank alt clear and clear pending commands on spawn. NPC_ChangeWeapon wrapper empty for sniper/grenadier in both trees. HaveWeapon's chooser is disabled. Q3_SetAltFire and Q3_SetWeapon warning-only in d71d53e, actual ChangeWeapon calls only in OpenJK script ports; no script expansion. Existing local Boba weapon switching remains an intentional enhancement. Check repeater alt-clear retains original spacing. Gran thermal, stun baton and emplaced NPC operators require supported producers before wider timing claims.
- npc.track-shoot — supported for armed search. NPC_behavior.c NPC_BSSearch 952/1006 → RunBehaviorJK3MP (Behavior.inl), UpdateWaypointOrder, SearchFiresJK3MP, RunAndShootJK3MP. On acquisition only persistent search sends immediate StandTrackAndShoot(false), invalid waypoint rechecks even temporary, stand-alone NPC_BSStandAndShoot uncalled. Native Think avoids a second specialist decision that command. Check acquisition from temporary vs persistent and absent graph.

Keep npc.duel-fire partial until the multiplayer emplacement owner accepts an NPC gunner. Keep npc.attack-delay partial until the grenade and baton command producers exercise their respective 700 and 300 ms first-shot delays. Check both again inside the observer deadline, when a burst must incur no extra delay.

### Academy skeletal contacts

The Academy sphere queries have source coverage in both modes. Live contact checks are pending. Git b60db7846 N15, 597ea628f N18, 60f881dea and 4211ec74b already introduced real actor, grab and attack owners that the N5 notes deferred. Outcast SP CalcEntitySpot remains on jk2::ActorHeadSpot, Outcast MP has no corresponding NPC owner. No change to either Outcast dispatch, campaigns' save state or multiplayer protocol.

* d71d53e8 code/game/NPC_utils.cpp G_GetBoltPosition, NPC_EntRangeFromBolt, NPC_EnemyRangeFromBolt, G_GetEntsNearBolt:1582, NPC_GetEntsNearBolt:1607 and codemp/game/NPC_utils.c equivalents. The two MP range-only helpers have no call from live game code in the pin or OpenJK 260c59c2 (only Rancor extern, wrapper -> range). Both MP and SP NPC_GetEntsNearBolt are live. JKX combat/BoltRange.h:jkx::GetEntsNearBolt -> gameLocal.EntitiesTouchingBounds -> idClip::EntitiesTouchingBounds. Q4 chooses candidate order and limits to instance, deduplicates collision models, JKX limits to 128 and samples the actual hand first. Both strike loops now share jkx::BeastCandidatesJK3, preserving IDs through breakable and victim damage callbacks. The campaign gathers its box before brush damage as in SP AI_Rancor.cpp:370,547. Non-actor breakables in a smash use the box alone. Animated rigid tags resolve via ai/Capture.inl:jkx::MonsterJointJK3. Existing weighted marker paths use combat/BoltRange.h:jkx::GetBoltPosition. Current origin via jkx::OutcastActorOrigin, not bounds center. CalcEntitySpot retains current animated NPC sight and hull centering in jk2::ActorHeadSpot -> jkxNPC::ReadSightPose -> SampleSightPose, walker offset only after valid sample. The weapon muzzle and chest paths remain separate.

* JK3SP AI_Wampa.cpp Wampa_Slash, Wampa_TryGrab, AI_Rancor.cpp Rancor_Swing, Rancor_Smash and Rancor_Bite -> jkxBeast::CheckContacts -> jkxBeast::Strike. JK3MP NPC_AI_Wampa.c and NPC_AI_Rancor.c -> jkxNPC::BeastAttackJK3MP -> jkxNPC::BeastContactJK3MP. Both use jkx::BeastContactRangeJK3 and combat/BoltPolicy.h:jkx::BeastRadiusJK3, BeastRangeJK3, RancorVictimJK3. Inclusive hand 88, bite 100, left-hand smash 128, strict inner half-radius damage. Campaign mutant hand 200 and smash 256. SP swing checks PVS and excludes hidden and Rancor/Wampa-held clients; explicit non-solid exclusion was commented out in both pin and OpenJK. SP smash/bite exclude hidden and Rancor-held actors only, correcting prior blanket capture exclusion. Arena uses EF2_HELD_BY_MONSTER irrespective of hidden, with no additional swing PVS test. Wampa slashes have no Rancor filters. SP Rancor uses gutBolt = *head_mouth in g_client.cpp. MP keeps the explicit actor-origin fallback for unset crotchBolt (w_saber.c UpdateClientRenderinfo, Rancor_SetBolts, rd-vanilla G2API_GetBoltMatrix invalid branch). Wampa SP right-hand grab <=64, miss slap <128. Earlier SP consumers verified separately in JediSpecial.inl KyleCanDoGrab at 72/88, Howler.cpp separate Tongue01 shake and body box, SpecialContact.inl GrabContactSP.

* No conversion edits needed. Installed def/jk3_campaign_beasts.def and jk3_arena_npcs.def bind Rhand/Lhand and rhand_tag_bone/L_hand_bone/jaw_bone with authored offsets. Campaign mutant has 2x rig and own tag offsets.

## X8 patrol and reposition specialists

Raven Academy d71d53e8 and OpenJK retain the active specialist branches in
`codemp/game/NPC.c`, `NPC_AI_Sniper.c` and `NPC_AI_Grenadier.c`. OpenJK
renames skill and random APIs and drops unused squad temporaries. JK2MP
has no corresponding NPC dispatch. The campaign callers retain their
own combat-point collection and weapon owners. The shared Marksman
predicates cover reaction scale, ally and glass tests, cone, stopping
distance, suppression, crouch, relocation and retreat duration. The
server uses native hull traces, route checks and point reservations.

- **Patrol and pursuit** extend the X8.3 alert and X8.4 cover paths
  (8a0fd2c28 and 72ce1f756). Stealth precedes alert examination.
  Danger precedes duplicate rejection. Snipers use 6 minus aim for
  reaction timing, grenadiers use 5. On arrival restore the appropriate
  retreat or transition timers. Keep other moves when chase is off.
  Check competing reservations, loss of a route and pause during a glance.
- **Snipers** switch from ordinary infantry above 256 units, and back
  below 128 only with a clear approach. A stance change preserves the
  initial burst table because NPC_ChangeWeapon is inert. Rodian aim is
  skill-dependent. Boba uses the same sniper path when his existing
  grounded distance and opponent checks admit it. Test glass, an ally
  below 40 health, blocked fire after three seconds unseen, the 512-unit
  collection boundary, deliberate misses, history lag and hide flag 2.
- **Grenadiers** use the current thermal or stun baton, even on a
  different initial profile. Test 64-unit melee range, approach with a
  raised saber and a forced command before patrol. The native imports
  include Gran, Gran2, shooter, boxer and both Rodians. Gran profiles
  grant melee last. Equip the test actor explicitly to exercise thermal
  and baton paths. ShootThink schedules shotTime and attackDebounceTime
  together. NPC_ApplyWeaponFireDelay sets 700 or 300 ms before PM_Weapon
  consumes the button. A tap stripped from last_ucmd does not guarantee
  a projectile. Verify held orders separately before claiming release
  timing or resource parity. Keep the X8.5 weapon dependency open.
- **Academy campaign assassin** extends efa54d3ca. Compare
  `code/game/AI_AssassinDroid.cpp`, NPC_SetMiscDefaultData, WeaponThink,
  CheckArmor and G_Damage. Start at 250 armor, recharge one at a time,
  require more than 100, suppress E11 while raised and preserve class
  immunities at zero. DEMP, saber, disruptor and flechette take distinct
  paths. Shock the touching enemy once before checking other eligible
  actors strictly inside 75 units. The independent G_Throw impulse
  uses the grounded vertical rule. Export the hidden force_shield_off
  surface separately and reuse the animated joints. Check damage, death,
  interruption and reload during a shield cycle. Revisit damage aliases
  when missing producers arrive.

These are source comparisons. Live checks belong to X8 qualification.

## X8 patrol and disable ground droids

Source review against Outcast 85f5846 and Academy d71d53e8, OpenJK 260c59c2 and JKX history 40d29e49e, 4446b0530, efa54d3ca, f2e050824, 62ce3bd07 and 01e4f2672. JK2MP has no corresponding NPC dispatcher. Native Q4 retains navigation, collision, animator playback, removal events and client event transport.

- **Patrol and pain.** Compare AI_Droid.cpp in both campaigns with codemp NPC_AI_Droid.c, NPC_spawn, NPC_reactions and G_CheckMovingLoopingSounds. The arena uses goal-directed walk or run, weaving, reverse and spin before generic movement. Patrol chatter requires a goal. A mouse can reverse without a health draw. DEMP arms shock and spin. R2 retains its dome in campaign play. Arena R2 and R5 share the passenger and roaming checks and replay lost heads. Academy SP honors ignored pain. Check a full-health hit, DEMP, repeat contact and a stop across PVS re-entry.
- **Profile and motor.** Resolve mouse legsmodel as a static MD3, including chatter and a motion loop. Campaign standing contact retains zero-damage pain. The arena routes ordinary touch through the server. Check generated aliases, imperial flags, names, trigger ownership and motor silence on death. Campaign script callbacks, protocol coverage and incomplete mechanical media remain separate converter checks.
- **Mark I and II.** Both campaign AI_Mark files share stealth acquisition, pursuit, range tests, damage thresholds and socket fire. Mark I selects an independent death sound and falling clip, then checks intact arms at 100 ms intervals during that fall. Preserve key and Academy script or capture restrictions. Mark II patrol keeps the silent randomized timer. Compare direct hits with blast centers, arm and tube loss above 40, canister loss above 1, shield transitions and corpse re-entry after save/load. Arena DEMP amplification follows armor. Confirm surface replay for late observers.
- **Source differences.** Raven codemp NPC.c disables both Mark behaviors. OpenJK enables them. Arena tactics follow that maintained path on equipped actors. The retail Academy archives have profiles but lack both Mark chassis. The original Outcast Mark II lacks the named canisters and Mark I lacks the sleep clip. The model importer needs compatible authored rigs before end-to-end testing of those branches. Do not silently substitute another title's assets. Check part effects, death media, sockets and actual surfaces independently from state decisions.

Source decisions and pending live qualification are tracked separately.

## X8 acquire and pursue airborne targets

Compared Raven 85f5846 and d71d53e8 AI_ImperialProbe.cpp and AI_Remote.cpp against OpenJK campaign sources and codemp NPC_AI_ImperialProbe.c, NPC_AI_Remote.c, NPC_spawn.c and NPC.c. History includes 78989f501, 40d29e49e, f2e050824, eb2b3f402, 597ea628f and 52555624e. Outcast MP has no corresponding autonomous NPC path.

- **Ranged decisions.** Both campaigns and Academy arena share ProbeRanged, ProbeFire and ProbeStrafe. A visible, ready attacker may fire and pursue on the same update. A blocked strafe consumes the decision. Practice droids spin around an assigned enemy and shoot from the origin. Probes query the rig muzzle and aim at the torso with independent horizontal variation. Preserve campaign SET_DONTFIRE control over direct fire. Verify obstruction, timer boundaries, projectile ownership and damage on all difficulties.
- **Movement and pain.** Academy server behavior selects practice droids before forced march and enemy probes by order. Keep the existing Q4 fly collision and trigger update after applying actor thrust and height control. Other orders retain native steering. Follow current and retained route goals. Remote pain can strafe during cooldown. Probe pain distinguishes primary and pulse ion damage, ground clearance, shock and impact. Check scripted takeover, goal loss, body power replay and drop behavior at the floor boundary.
- **Profile identity.** Academy's NPC_Droid_Probe overwrites NPC_type. Enemy practice remote_sp uses lower.md3 and CLASS_REMOTE. The codemp NPC_Droid_Remote alias asks for remote, a CLASS_SEEKER profile owned by the seeker batch. Keep that alias separate from Academy SP and Outcast SP. Validate generated collision bounds, loop, hiss, skeletal muzzle and declaration references independently. Outcast jk2-remote-media reads the remote entry from npcs.cfg and publishes the lower model, hiss and actor definition in the native actors pass. Check authored campaign placement and collision separately.
- **Interrupted packs.** Compare AI_BobaFett.cpp, AI_RocketTrooper.cpp, NPC_utils.cpp JET_FlyStop, NPC_AI_Jedi.c and the death path. Both Academy modes release custom gravity and reset Seeker count and timers. Keep campaign landing sounds, jet effects, waypoint recovery and arena replication with their respective owners. Verify interruption during flight and after the SDK switches to dead movement.

## X8 deploy sentries and seekers

Compared Raven 85f5846 and d71d53e8 AI_Sentry.cpp, AI_Interrogator.cpp, AI_Seeker.cpp, codemp NPC.c, NPC_AI_Seeker.c, NPC_AI_Sentry.c, g_combat.c and g_items.c with OpenJK 260c59c2. The preceding airborne dispatch (f9cc70f13) supplies flight execution. Traced portable equipment through 78989f501 and 456ece435. JK2MP has portable items but lacks the autonomous NPC dispatch.

- Sentry patrol, flight height and pursuit use the current or previous goal. Keep the strafe decision on a blocked attempt. Both campaigns and Academy MP share the sentry controller. In MP the enemy branch follows forced march and precedes ordinary infantry. Named use activates the shield cycle. A burst fires seven bolts from rotating attachments with a strict difficulty debounce. Ion damage interrupts the exposed phase. Test activation during cooldown, collision during pursuit, shielded reflection, pause and restore.
- Academy MP follows OpenJK for the interrogator. The release dispatcher asserted and returned. The native NPC now runs the hunt and injection checks, with line of sight, a 64-unit horizontal threshold and a separate height window. Tool angles use the existing droid pose event on entry and update. MP uses direct melee damage. Campaign death applies falling velocity after native death setup and retains OpenJK's corrected negative random interval. MP sends the death effect after target activation. Check both corpse paths and observer tool rotation. The original droidexplosion1 and chatter media remain presentation dependencies.
- NPC seekers run before forced march. The remote profile is a seeker, while remote_sp remains an enemy practice droid. Both Academy roles use the same lower mesh the campaign already uses for the missing remote GLM. Campaign NPCs have separate definitions from inventory drones. Shared policy covers horizontal range, owner orbit, target retention, pain, altitude, strafe and the 30-shot budget. JK3SP can issue a movement goal on lost sight. JK2SP and JK3MP use direction and thrust. Keep native collision and the explicit owner lifetime. Check obstruction, owner removal, gravity loss, final shot, campaign save/load and server pause.
- Portable sentries preserve campaign team on placement. Multiplayer uses session team during selection, including NPC enemy affiliation in Siege. Check team change, temporary occlusion and loss exactly at the deadline. The default personal drone remains distinct from the optional Siege NPC. See the [equipment path](jkx-weapon-source-inventory.md#x8-deploy-sentries-and-seekers).

These are source decisions. Live checks remain grouped with X8.

## X8 wake and pursue creatures

Source review covers Raven 85f5846 and d71d53e8, OpenJK 260c59c2 and JKX c4116d703, fb8d548ba, b60db7846 and 1d47567e7. Compare NPC_spawn, NPC_RunBehavior, AI_Howler, AI_MineMonster and their codemp NPC_AI equivalents. JK2MP lacks these autonomous actors. OpenJK retains the relevant short bite and mine decisions despite context and random API changes. These are source findings. See the [batch checks](jkx-sourcemap-qualification.md#x8-wake-and-pursue-creatures) separately.

- JK2SP and JK3MP choose a short Howler bite within 54 units after route and visibility checks, strike at 200 ms and recover in 1700–1900 ms. Both campaigns and Academy arena share the player detection and damage threshold. Preserve path heading before turning for pain, including custom full-body travel. Camera and script ownership remain outside this decision.
- JK3SP AI_Howler.cpp has a separate leap, sonic and berserk sequence. A failed jump draw consumes the choice. Keep the eight trajectory attempts and native obstruction tests. Preserve gait deadlines through berserk attacks. Reconsider dead prey on the boredom clock while the corpse exists. Sonic damage uses the inner half-radius and stun the full radius. Test moving, interrupted, restored and airborne attacks.
- Mine Monster interrupts on 10 damage for 1350 ms without removing the two separately named bite timers. Patrol tests a strict 256-unit sphere. JK2SP and JK3MP keep the stopped patrol draw, JK3SP uses nonzero STEER velocity. Shared native steering records the travel direction. The single-channel rig runs full-body gait cycles after held actions. Arena specialists keep their own pose and order dispatch.
- Academy AI_SandCreature.cpp selects moving ground contacts and thrown thermals, respects locked enemies and tests the next step against the authored turf. Recheck pursuit at 3, 5 and 10 seconds. Native conversion reads turfrange, counts repeated uses, resolves normal and fast aliases, and exports three effect definitions. Movement pulses use BSE ranges. Check decal placement, interrupted emergence, swallowing and restoration on t1_danger when staged.
- NPC_spawn wrappers overwrite NPC_type. Preserve campaign mutant selection independently of the MP Rancor alias. Outcast provides the Mine Monster and Glider rigs. Academy supplies separate statistics and needs those optional converted rigs only when requested. The archive audit found 82 Outcast Mine Monster placements and 131 Academy Sand Creature spawners on t1_danger, 130 with turfrange. The retail Claw, Fish, Flier2, Lizard, Murjj and Swamp wrappers lack corresponding shipped profiles in the inspected archives. Outcast also lacks the Howler mesh. The native converter owner must verify an authored profile, GLM, GLA and spawn fixture before closing the aggregate creature profile outcome. No substitute rigs receive credit.

## X8 capture and release victims

Raven d71d53e8 AI_Wampa and AI_Rancor in code/game and NPC_AI_Wampa and NPC_AI_Rancor in codemp/game own these decisions. Neither Outcast variant has the corresponding monsters. History 60f881dea, 1dfd70673, 88490c9e and 52555624e separates capture, contact timing, shake and movement.

The Academy modes share the strict roar deadline, delayed corpse loss and Wampa pace decisions. Only acceleration to all fours requires sight. Campaign uses 350/200/100 and arena uses 384/256/128. Q4 owns collision and path execution. Preserve last path yaw on pain. Retain the extended same-species fight and distinguish protected poses from a live interruptible hold. Arena observers keep dead prey for the retail age comparison unless hidden or untargetable. Check player death separately because Raven only assigns the death timestamp in the NPC branch.

Campaign brush attacks use the actual breaker, hull fraction and tracked spawn identity. Flush contact versus start-solid and clearing the previous obstruction timer remain open. Check blocked approaches, alternate prey and reciprocal Jawa and Ugnaught behavior. Mutant breath samples the mouth and its negative Z damage axis independently of particle cadence. Arena crush uses 200 damage with normal armor. Retain the release drop on interrupted attacks even where OpenJK 260c59c2 removed the default callbacks. Check the [victim lifetime](jkx-player-source-inventory.md#x8-capture-and-release-victims) and [contact media](jkx-presentation-source-inventory.md#x8-capture-and-release-victims) before live credit.

## X8 grouped actor checks

On Release game module `bcacd0014`, the mixed Pit use fixture observed one voice response per title and a scripted use after cooldown. The authored Kejim Post shuttle guard rejoined three-member group play after SET_NO_GROUPS cleared. The test removes Jan before engagement to keep the actor alive. The probe fired 1,456 ms after detection and the mouse health samples were 200, 199 and 169 across ordinary and DEMP hits.

On Yavin1b, both Mine Monster titles showed no pain state on nine damage and entered pain on ten. Their prey fell from 500 to 480 and 470 respectively. A standard Rancor displaced its rival with ATTACK2 without recorded damage. Five mutant trials observed repeated breath deadlines and dealt 22, 36, 26, 37 and 13 damage. These checks cover measured combat events, leaving visible effect fidelity and captive restoration separate.

The specialist fire fixture exercises the actual skill cap. At effective skill two, a legal staff hit can roll below the knockdown threshold. The check allows eight attempts, rejects missed knockdowns on qualifying hits and checks recovery on both actors. A 21-point contact produced a matched NPC fall and rise 1,552 ms apart. Player fall and get-up cleared, three penetration targets lost 225 each, the fourth stayed intact and gas pulsed 27 times through 3,024 ms.

## X8 actor dependency review

The X8 scan found 70 endpoint changes in 60 mappings where dependency names and kinds match in order and the enclosing fingerprints, structures and guards remain intact. This review follows the actual callees. It retains the existing variant decisions and historical evidence, with no additional gameplay or runtime credit.

| Dependency | Review and downstream check |
|---|---|
| ActorSideSP and ControlledEnemySP | The shared declarations in NPC.h replace file-local identities. CheckEnemySP, pain, use, hostility, civilian selection and named enemy lookup still use the campaign owner. ActorSideSP selects charmed team before profile fallback. ControlledEnemySP keeps validation distinct from pain attribution. Check possessed targets and charm expiry in both campaigns. |
| GetAttachedMuzzle | 1dfd70673 added lastShot, default false. The attachment path rejects MP. Only the Academy offhand pistol changes which joint supplies the next or last shot. The caller's broader advance policy does not confer that behavior on arenas. Check alternating hands and primary-only profiles. |
| Hide and Pain | 43dff63c1 and 8a728469f free shield and bubble render handles before native hiding. Removal, Boba concealment and Destroyer cleanup retain their own triggers. e30eaa4ca sends only living authoritative seekers through SeekerPain in campaigns and Academy MP. Ordinary trooper pain still reaches idAI. Check shield teardown and electrical pain independently. |
| ReleaseVictimJK3 | bcacd0014 keeps dropping enabled by default for death cleanup. The captured actor loses the binding, clipping override and stored pose before release. This edge in Killed does not extend creature behavior to Outcast. Check holder death with and without a victim. |
| ArenaHiltDefinition and SaberActiveJK3MP | a0d02150e put the hilt declaration ahead of the Academy NPC callers and added the optional forceOn input. Ordinary ignition still defaults to false for that override. Check the living, server, Academy MP and equipped-saber gates before interpreting pursuit, evasion, erosion, missile and attack requests. Equipment lookup remains by actual slot. |
| RecordParryJK3MP | 11b949d44 distinguishes predicted guard selection from confirmed counters. CheckBodyParry still records a counter by default for Academy arena NPCs. A later missile guard must not replace the winning counter. |

No new JK2MP NPC path follows from these changes. The separate jedi.attack.mp.j5 mapping also references ThrownContactMP and requires its own contact review before acceptance. The grouped checks above do not establish the outstanding branch-specific checks.

## X9 Resolve boss phases

Outcast 85f5846 and OpenJK codeJK2 AI_GalakMech and GM_Dying distinguish the shield, charge, traced sweep, movement, gloat and terminal phases. Check the shot entity and adjust aim before deciding to advance. Retain the movement goal through temporary obstruction, stop on arrival and respect alert locks. Track flashc and endpoint audio throughout one laser effect. Clear both on interruption. Death rolls 9 and 10 use head_eyes. Preserve the four-second finale and check the antenna and cap surfaces on the actual mesh. Shield hits still use the shared shell and AddHitSP. The converter keeps mechanical joint space independent of humanoid bindings.

Academy MP d71d53e8 has an asserted Galak spawn stub and disabled GM hooks. OpenJK restores the AI calls. The Academy archives contain ext_data/npcs/galak_mech.npc but no galak_mech GLM, GLA or effects/galak graphs. The human Galak model cannot provide the rig. The native arena importer owns the missing profile and dependencies. Before enabling the arena dispatcher, resolve an authored rig and tag table, then verify authoritative shield hits, pursuit, tracked beam interruption, gloat, death effects and late observer recovery. Six arena outcomes remain dependency-blocked. No implicit requirement for Outcast media was added.

## X10 boarding and control

Compare 622c6421e and 297de6460 with both campaign AI_Atst and NPC_move sources. ATST_Hunt preserves an assigned marker before selecting the enemy as a movement goal. NPC_CheckCombatMove keeps aim on the enemy while following the route. Recheck scan tick, obstruction and marker completion on both titles. The 128-unit advance cutoff is inactive. Academy MP d71d53e8 stubs out the walker spawner and pursuit. OpenJK restores CLASS_ATST. The arena converter and AI dispatcher still need an autonomous receiver and a separate patrol and sight-loss check. A driven VH_WALKER cannot establish that outcome.

Academy AI_Animal NPC_AnimalUpdateLeader counts self-led packs, preserves slot ties and replaces a removed entry with the last one. NPC_BSAnimal_Default retains active paths and recognizes nearby connected points. Q4 AAS and hull checks provide path execution. Test equal-distance joins, merges, loss of a mounted leader and stationary wander. PilotThrown keeps the transferring rider independent of the displaced pilot's current enemy.

## X10 mounted weapon control

Academy MP `npc.turret-enemy` is inactive. In Raven d71d53e8 and OpenJK, `Jedi_Attack` requires both WP_TURRET and the exact PAS class before testing depleted ammunition and switching to a valid activator or clearing the enemy. The arena deployable producer in g_items.c assigns sentryGun. No PAS producer exists in either game tree's MP code. JKX keeps campaign owner transfer separate. Recheck with a depleted turret and a valid enemy owner if an arena PAS spawner is introduced. This exclusion earns no implementation or runtime claim.

## X10 impacts and damage

In d71d53e8 codemp/game/NPC_AI_Atst.c, NPC_ATST_Pain calls G_ATSTCheckPain before generic pain. The configured Academy MP walker now selects one of the two authored damage sounds in jkxMount::Pain on a surviving hit. The damage caller identifies idle saber contacts for this synchronous callback and restores its previous flag afterwards. There is no campaign arm removal in that branch. Check one-point idle touches, both surviving damage sounds and lethal silence separately. Other NPCs and autonomous campaign walker pain retain their existing owners.

## X10 flight and recovery

Trace AI_BobaFett.cpp flee and sniper steering through the remembered obstructed step or last sighting on route failure. BobaStopKnockdown leaves movement intact on no-penalty resistance and protects occupied lower channels. RT_Flying_MaintainHeight separates push and hunt deadlines, damps Q3_SetVelocity impulses and applies axis friction. CheckJetJump retries without requiring an AAS path to the landing point, while retaining reservations until release. Generic weapon knockback still needs a matching movement timer. Compare steering at expiry and two officers competing for a point.

In codemp NPC_AI_Jedi.c, grounded Boba checks actual target facing, retries the blocked destination and suppresses mid-jump fire. Flight sets custom zero gravity before Seeker behavior. The disabled pain stop stays disabled. Flame ignition checks both timers while damage continues independently from the opposite hand. Check contact attribution and remote effect emission. The exact sound/boba/jeton.wav, sound/boba/jethover.wav and sound/effects/combustfire.mp3 lookups are unavailable. The item precache in bg_misc.c uses different paths. Audio conversion owns verification of a retail alias before changing those lookups.

### DB10 inline reconciliation

The same `TrooperThinkJK3` dependency occurs in both mappings for
engage, flank, kneel, smack, spacing and targeting. All twelve bindings
retain Academy SP reach. Rechecking the two `StartReaction` endpoints
in `npc.troop-smack.sp.candidate` and `npc.boba-knockdown.sp.n16sp`
confirmed the same scope. The original descriptors and sharing evidence
remain in each affected review history.

The live inline comparison found one changed dependency in each caller. Commit `206c6d803` added `bool stop = true` to [the declaration](../../src/game/jkx/ai/Stormtrooper.h). [StartReaction](../../src/game/jkx/jk3sp/ai/Troop.inl "jkxStormtrooper::StartReaction") now gates the previous unconditional `StopMove( MOVE_STATUS_DONE )` on that argument. Both calls below omit it. Their bodies, guards and statement structure matched the prior descriptors. The explicit `false` belongs to [Boba's resistance](../../src/game/jkx/jk3sp/ai/BobaFett.inl), where movement continues.

- `npc.hazard-throw.sp.inline` target 1, JK3SP. The [player throw](../../src/game/jkx/sp/force/Throw.inl) and [ordinary scripted throw](../../src/game/jkx/jk3sp/force/ScriptThrow.inl "jkxNPC::ScriptThrowJK3") test the receiver. Fake push and [ApplyThrowVelocity](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ApplyThrowVelocity") also dispatch Hazard reactions directly. [ReceiveForceThrow](../../src/game/jkx/jk3sp/ai/Troop.inl "jkxStormtrooper::ReceiveForceThrow") delegates Boba first. Hazard ranks up to one return before the stumble. A successful directional pain clip still stops movement before the impulse and extends the stun by the animation duration. Retain the [reviewed Hazard decision](#review-npc-hazard-throw).
- `npc.troop-flank.sp.inline` target 2, JK3SP. [State_Trooper](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::State_Trooper") gates the formation scan on Academy SP, outside forced march and forced fire. [ScanTroopTargetJK3](../../src/game/jkx/jk3sp/ai/Troop.inl "jkxStormtrooper::ScanTroopTargetJK3") reaches [TrooperThinkJK3](../../src/game/jkx/jk3sp/ai/Troop.inl "jkxStormtrooper::TrooperThinkJK3") on both a repeated scan in the same frame and a completed scan. Flank reservation or release precedes the close shove. The successful `BOTH_MELEE1` reaction still stops movement before recording the deadline and target. Target 1 retains the point policy. Keep [formation coverage](#review-npc-troop-flank) partial.

Neither edge introduces an Outcast or arena consumer. Refresh the two dependency bindings with the prior review retained. This source review adds no gameplay verification. Check high-rank impact, low-rank resistance, shove timing and Boba's moving resistance separately.

## XL2 NPC behavior activation

[Behavior names](jkx-mission-source-inventory.md#xl2-behavior-names) tracks the shared order lookup, native SP wake path, spawner transfer and Academy MP delayed callback. Check actual order transitions and one-shot deadline handling at campaign qualification.

## XL9 Droid dispatch

Compare Outcast 85f5846, Academy d71d53e8 and OpenJK 260c59c2. This extends N12, N13 and 4e46339fc, preserving the original four scopes. Outcast MP has no corresponding campaign spawners.

- Outcast SP ReadCampaignDroid accepts the named probe, remote, seeker and Mark I/II or their NPC_spawner forms, checking real dependencies and retaining target and skill gates. Academy SP resolves the neutral protocol pair, default and imperial skins, training and assassin aliases, seeker and distinct remote_sp. Keep Academy MP's remote alias independent. Q3Droids still needs the Outcast R2, R5 and protocol export path. Check those spawners against standalone title output. Academy lacks remote's mesh in the explicit legacy profile.
- Both SP G_ActivateBehavior implementations consult the behavior table ahead of script lookup for use, anger, pain and death. StartActorCallback now does that for each affected NPC slot. The ground droid movement owner supplies motion toward waypoint goals on static rigs, leaving steering and collision to Q4. Academy's ordinary combat spawner already transfers source parameters and target gates. Keep the specialized Outcast mouse lifecycle. The Academy six-spawn audit includes Vjun3's BS_WANDER pain order, Hoth2 and T1_fatal route callbacks, Taspir1 scripts and T1_surprise and T3_byss wandering. Check activation, patrol, pain and removal on fresh conversion. No Hoth re-export was made for this batch.
- Both campaigns' NPC_Mark2_Pain hide the exceeded canister, play pain, then apply failure damage only when the pod explosion incremented the count. MarkTerminalHit preserves the independent two-arm test on Mark I. Named rigid surface bolts use the first three authored vertices as in G2_ProcessSurfaceBolt2. Normal tag lookup still requires a tag. Do not synthesize a critical spot at the nearest joint. The Outcast Mark II GLM has no torso_canister1 through 3. Check a compatible rigid pod with direct and radial damage, successful and missing bolts. Nonrigid bolts require posed-vertex binding.
- Academy MP NPC.c and NPC_spawn.c disabled Mark tactics, dying and pain in the original release. OpenJK enables them. Preserve that existing extension, filtering behavior orders before specialist dispatch, respecting anger timing and completed transition animations, and renewing the lowered shield during firing. Pain hides a failed part even when no bolt resolves. Retain the unrelated branches in ThinkJK3MP, prediction, drops and shared combat. Academy's two Mark NPC definitions ship without corresponding GLMs and GLAs. Keep their outcomes partial. The character converter owner needs compatible rigs before patrol, fire, component, stance and dying socket checks can run.

Release build, native RBSP and policy fixtures passed. Coverage includes 14 alias cases, the converted gated mouse callback and route fields, rigid surface versus tag acceptance, orders and terminal damage checks. The staged and linked module hashes match (078318E2E4496EE4A6217670B9FD53821823409DCF61385923C54B36F42B29FD). Live checks await grouped Vulkan qualification.

## XL10 actor feedback

- XL10 Academy MP dispatches probe orders through AirborneBehaviorJK3MP. Q3ArenaNPC supplies the three chatter samples and anger. Compare NPC_AI_ImperialProbe.c ImperialProbe_Patrol and ImperialProbe_AttackDecision. Do not spend a random draw or move patrolNoise during anger. Check 2-4 second patrol and 4-10 second combat intervals across acquisition. The older campaign-only observation predates this arena path.
- XL13 uses the shared Outcast-compatible actor origin minus 20 for the SP mouse explosion. Check floor and wreck placement separately.
- XL14 Academy MP Boba starts the jet cue on the item channel and preserves loop phase on repeated flight requests. Death releases the body loop. Keep the timer across suspension and reset walking at flame start. The hover sample is present under chars/boba. Combustion audio still needs a source. Check repeated takeoff and a kill on the ground.
- XL17 both sniper and grenadier danger callers can consume a hostile alert without spending the trooper squad speech debounce. Infantry callers retain the cover cue. Check danger behind cover. XL19 mounted NPC fire still requires an NPC operator path at the emplacement.

See [fixtures and DLL](jkx-presentation-source-inventory.md#xl10-campaign-character).

### XL40 gait

XL17 keeps movement under native physics. Both campaign actors apply
PM_GetTimeScaleMod to stride. Academy PM_SetAnimFinal scales in-place loops
using the completed move, posture, hazard and Rancor exceptions and the
equipped style. Use the corrected OpenJK playback cap. Keep forward travel
independent and leave MP prediction unchanged. GaitXL covers speed and
cap decisions. Check 64 ms ankle windows and remote poses separately.

### XL60 Actor cues

Both campaign CG_Player paths gate model cues on EF_NODRAW. Hidden
actors continue to process gameplay frame commands and AI step callbacks.
CG_EntityEffects differs. Only Academy SP stops hidden motor loops.
Probe and Mark II use the shared gate, including immediate stop on Hide.
Replay cannot consume an unissued sound edge. The native ownership and
visibility fixtures passed. Check dormant droids in both campaigns,
arena PVS transitions and additional Academy animation event keys.
See [grouped checks](jkx-presentation-source-inventory.md#xl60-classic-setup).

## XL70 actor orders

Academy MP follows the direct NPC_GetMoveDirection branch in Imperial Probe, Remote, Sentry and Seeker pursuit. Interrogator follows the OpenJK restoration. NPC_MoveToGoal still handles owner following. FlightRouteJK3MP projects onto the path edge before reverting to the start, then checks crossing and canyon clearance. Plain NAV_CheckAhead keeps its 48-unit rule. Only a flying final goal gets the height exemption. Check obstructed pursuit and player waypoint reuse live.

Rechecked 72ce1f756 and 8a728469f. UpdateRetreatJK3MP already produces surrender after failed unarmed retreat. FireGrenadierJK3MP already requests the thermal and baton delays before firing. X84MPTest and X86OrderTest exercise those gates. These are source reclassifications.

Academy SP AI_Rancor, AI_Wampa and AI_SandCreature use ordinary G_Knockdown with saber-lock breaking. The delayed hand samples belong only to Wampa attacks 1 and 2 or Rancor melee 2 and attack 3. Swallow cues belong to the victim before death. Sand misses preserve yaw and invert pitch. Compare 2ef1a77c1 and 4e773cc90. Limb display and interrupted capture still need live checks. No Outcast creature branch changed.

Outcast player_die selects BOTH_DEATH1 before GM_Dying samples Galak's moving attachments. NPC_Think uses a 100 ms corpse cadence, with the hard four-second terminal deadline. The final explosion points upward at the original origin. Check cap surfaces and alternate images separately. Academy has the death clip but lacks that GM_Dying call.

Academy MP G_CheckMovingLoopingSounds uses input and airborne drift. The server Probe samples after movement even on alternate orders. Q3ArenaNPC emits R2, R5 and Mouse loops and a separate probe_hover. Mark II still needs an arena model and looping media. ReadArenaSounds supports the Rancor sound bank but BindArenaHumanoidEvents is humanoid-only. Conversion owns the outstanding nine Rancor and five sand creature effect entries.

## XL170 Mechanical patrols and breath

- Both SP AI_Mark1 patrols sample the silent patrolNoise timer before enemy rejection. State_Mark keeps the dead-target tick and idle walking. AttackFirst stops close pursuit during cooldown. MarkAttackNoise and MarkEndBurst also serve Academy MP. Only the full-body BOTH_ATTACK1 burst is released at a pause. MarkPose requires the actual non-looping transition to end before changing Mark II stance. The arena Mark II pain branch follows detachment before the failure hit. JK2MP lacks this NPC path. Asset conversion still needs Academy Mark rigs and Outcast lacks the three canister surfaces. Check pain attachment and burst termination on each available rig.
- Academy SP AI_Rancor uses ATTACK4, 6 or 7 according to scaled height. The mutant ignores pain during breath. Attack starts the converted mrancor/breath graph at the animated mouth. Think now follows its 280 ms repeatDelay independently of 100 ms damage and the attack deadline. The first restored tick resumes the visual clock only. Death, scripted takeover and attack expiry clear the loop. This completes the actor trigger missing from bcacd0014. Verify a mid-breath save, interruption, held victims and actual joint alignment in the specialist arena. The H8 and Mark transition fixtures passed.

## XL180 Rancor and Galak

Academy SP AI_Rancor keeps a generation-safe obstruction through movement, expires or clears its timers before action returns and tests current brush bounds or pivot. A flush contact differs from an embedded start. Preserve infighting and reciprocal Jawa or Ugnaught targeting except when the victim already fears another Rancor. The arena source disables this reciprocal branch. Outcast has no corresponding Rancor.

Outcast SP AI_GalakMech excludes WP_TURRET separately from the PAS alternate check. The flashc cut emitter follows the 1024-unit damage sweep with the six-unit hull while visual sparks use the 2048-unit line. The retail GLM has all ten death tags and six removable arm surfaces. The missing antenna base cap is a pain request outside GM_Dying. Q3Mark and Q3BossEffects already bind the warmup, cut, sparks and death graphs. Academy MP still requires its own mech path. Native obstacle and cut fixtures passed. Check moving receivers, target swaps, cut sound and delayed limb explosions in live play.

## XL190 Flight

Academy SP AI_RocketTrooper.cpp RT_Flying_MaintainHeight uses timed knockback. ApplyKnockback (6d6627bc1) already supplies damageMoveUntil. Combine it with scriptVelocityUntil for 0.9 damping before hunt steering and prevent a new route velocity from replacing the push. Use the live enemy origin and continuous draws. Retain the release coast windows of 1500 and 3500 ms separately from later OpenJK strafe changes. Other variants do not share this flight decision. Deadline fixtures passed. Verify flight after a weapon hit live.

## XL220 Mechanical attacks and capture

After e49d10a2f, Mark2_AttackDecision can fire or advance on the initial clear rise. An obstructed rise and the following transition ticks still return early. Both SP titles and the OpenJK Academy arena path recheck failed lethal damage after loss of both arms or successful canister breaks. Original Academy MP disabled the Mark dispatcher. Outcast MP has no corresponding specialist.

Q3Mark and Q3ArenaNPC need the original models/players/mark1 and mark2 rigs before testing Academy arena patrol, fire, transition and dying sockets. Neither model.glm is in the Academy archives. Outcast does have Mark II but its model contains none of the three torso_canister surface names. Verify independent detachment, hitscan location and the lethal retry with a compatible chassis. The voice importer still needs sound/chars/jawa/misc/ooh-tee-nee.wav or the compressed sibling. Neither title supplies it. Exercise the one-in-four flee cue with that recording.

Following 8422f7787, NPC_BSWampa_Default gives voluntary and pain drops priority over waiting on a dead victim. Use remaining sniff time. Rancor_Combat refreshes sight, consumes pain and checks drop animations. Rancor_Attack retires an expired attack before allowing another on the following tick. Release policy fixtures passed. Check interrupted capture and limb visibility in gameplay.

## XL230 Rancor pain

Academy AI_Rancor checks NPC ignorePain before interrupting an attack. Read the script writer's ignore_pain key in jkxBeast::Pain. Keep the existing breath timer and exclude Wampas. The grouped native fixture checks both guards, clearing and the Wampa case. Recheck scripted pain and release with a held victim. For portable sentry side capture and deployment replay see [server information](jkx-presentation-source-inventory.md#xl230-server-information).

### XL250 mechanical orders and lethal damage

NPC_BehaviorSet_Mark1 admits guard while Mark II handles hunt and stand-and-shoot. Other orders return to default behavior. Compare codeJK2 and code AI_Mark1.cpp and OpenJK codemp NPC_AI_Mark1.c. The latter enables dispatch omitted by the original arena path. JK2MP has no corresponding actor. Both campaigns and Academy MP share attack deadlines, repeated pose restart and the fixed 50 ms random draw. NPC_RemoveBody reserves the next 100 ms before key, script and vehicle checks. Mark II pod loss updates the same signed count as SET_COUNT, independent of merely hiding a surface.

Q3Mark and Q3ArenaNPC own the missing Academy Mark I and II rigs. Outcast Mark II also lacks torso_canister1 through torso_canister3. Reopen when matching models are available and verify each socket, patrol, burst, shielded death retry and corpse fire. No substitute rigs or implementation credit for those asset-dependent outcomes. N13MarkTest, MarkArenaXL and both X49 fixtures passed.

### XL260 Classic previews and actor dispatch

NPC_BSStandGuard in both campaigns and Academy MP gives an eligible player-team target in slot zero priority over nearer opponents, still using range and visibility checks. Other scans retain nearest-target order. In Academy MP the five Seeker orders follow NPC_BehaviorSet_Seeker. Explicit follow reaches Default and losing the guide enters guard. Remote keeps its independent controller. NPC_BSIdle maintains the goal at walking pace, including the sleeping sentry and the interrogator. Native navigation and facing remain with Q4. Check guide deletion, contact, reacquisition and a previously running actor with an idle goal. X50 and X82 cover order classification and hostile scans.

The original Academy server falls through to Default for BS_HUNT_AND_KILL. The standalone NPC_BSHuntAndKill rush call is commented out. NPC_LostEnemyDecideChase is represented by TrackPursuit. Only a matching goal and a valid previous node permit search after loss. The range replacement check runs before hidden-target loss. Galak Mech dispatch is disabled at the release dispatcher. OpenJK enables a separate lob producer and that profile still needs its chassis. Test target change, loss outside PVS and node abandonment.

No Jawa departure recording exists in the four Academy archives. Reopen with the voice importer when supplied and test the one-in-four attempt with the two-second debounce. ArenaEmplaced still accepts only players. Test lit and unlit duels and scripted attack through an NPC gunner when that owner supports NPCs. Existing limb messages are keyed to player life. Rancor and Wampa NPC victim effects still need an actor lifetime check.

Academy arena droid profiles now include the Seeker, Remote, Probe, Sentry and Interrogator. Q3ArenaNPC still lacks the original Mark chassis and mark2_move_lp sample in the retail archives. Reopen with model, muzzle and ground-motion checks on both clients, including PVS return.

### XL270 Classic navigation and creature effects

JK2SP NPC_RunBehavior sends noncombat Seeker commands through Default. JK3SP keeps the Seeker controller. SeekerOrderSP preserves cinematic ownership and does not change arena commands.

The Academy Rancor cinematic has nine unbolted lower-channel quake cues on BOTH_CIN_1. The campaign mutant shares the bank. Campaign sand creatures have five spray and dive cues. RigFrameCommands exports the original offsets. CallFrameCommands uses the current lower owner and skips replay, hidden actors and dedicated servers. The unbolted direction is world up in SP and world Y in MP. Check the actual exported clips, shake, sound and particle counts in Vulkan. Arena sand actors lack a converted spawner and are outside the current Rancor binding. Other event banks remain partial.

### XL280 Classic saves and runner effects

AI_Rancor and AI_Wampa evaluate the active animation before applying contact damage. Playing now also checks the actual full-body animation so that scripted replacement invalidates a stale attack window. Reject ineligible targets before retiring a swallowed victim. The first devour cut and a live retry use the victim jump voice from EV_JUMP. Check interruption, restored mouth captures and limb display in gameplay. Academy lacks the Mark I and II model.glm files present in Outcast. Keep the remaining independent Seeker and Outcast ground profile work open. Galak and scepter lines use the [shared import](jkx-world-source-inventory.md#xl280-classic-saves-and-runner-effects).

### XL290 Classic campaign and actor bindings

Outcast R2 and R5 NPC names resolve through OutcastDroid and BuildOutcastAstromechs. Imperial bit 1 is independent of death flag 2. R5 uses its own GLA and embedded materials. Both campaigns use the Mark II explosion cue on astromech death. Academy Gonk binds its three death clips and battery transfer. Check converted skins, head loss and charge in play. Outcast protocol surfaces remain open.

### XL300 Classic confirmation and campaign callbacks

Outcast named and generic droid spawners now include protocol and Imperial protocol. Preserve the specialized Post Gonk patrol and triggered mouse and airborne handlers. Outcast enables head_off and suppresses head. Academy uses the authored headb skin. Both SP titles bind seven lower-body frame cues across the protocol locomotion aliases and play the Mark II explosion cue and shifted effect only on first death. Native profile tests cover alias and flag selection. Check regenerated GLMs, audio and first death in play. Academy Mark rigs remain unavailable.

### XL310 Classic load navigation and actor state

JK3SP Rancor_Attack and Wampa_Attack retire the expired attack timer before choosing another attack on the following tick. Pain leaves a zero timer on Wampa and retains the sniff decision on attacker replacement. The Wampa zero draw selects PAIN2. Hold-start completion returns and the default behavior redirects threatened Jawa and Ugnaught actors unless they already face a Rancor. Academy MP omits that handoff and Outcast has no corresponding beast. CreatureXL covers the timer and pain decisions. Check live interrupted captures, severing and restoration separately.

### XL311 Campaign prompts and movement decisions

The Academy arena Boba flame path still lacks sound/effects/combustfire.mp3. A case-insensitive inventory found it only in Outcast. Verify the original ignition sound against the right hand and repeated damage from the left when the Academy media dependency is resolved. No change to SP flame balance.

### XL320 Classic motion and shared decisions

AI_Droid and NPC_AI_Droid call R2D2_PartsMove even for R5 on both campaign patrols and on arena runs. The lens transform remains R2 only. Preserve the three angle draws, accumulated pitch and timer even without the joint. Campaign spin completion consumes the current command. Test backing, patrol and Gonk exclusion independently. Spawner retries keep their selected profile. Check Academy battery use, head loss and audio on regenerated rigs.

### XL330 Classic menus and combat

Academy MP infantry, orders, follower, grenadier and sniper fire charge burst timing on admission, including failed launches. A callback can change the weapon. Academy Wampa and Rancor release use absolute victim bounds and reject initial overlaps. Wampa corpses receive the release pose before the living camera branch. Check interrupted carries separately. Outcast Mark I, Mark II and Interrogator deaths request droidexplosion1. Verify model deaths and component loss separately.

Interrogator spawn and Sentry death share campaign hover state with the visible think path. Academy Hide silences the loop immediately. Outcast retains its audible hidden motor. Academy SP PmoveSingle suppresses a grounded forward stride after more than one second at speed five or below. Steering remains active. Check wall recovery independently of the 64 ms ankle measurement on Kejim.

### XL340 Creation and flight

Droid profiles share RavenLoopSound in both campaigns and Academy arenas. The ordinary radius runs from 256 to 1506. Verify fresh exports and re-entry. Creature cuts still need a replicated nonplayer limb owner in Academy MP. Check late join and an obstructed release. Steering does not establish boot contact. Measure the low ankle window over 64 ms through direction changes and remote playback.

### XL360 Classic load and probe effects

JK3SP Wampa_Slash draws damage once per swing before resolving the bolt. Rancor_Attack completes damage and knockdowns before measuring camera shake from the hand. See Raven d71d53e8 AI_Wampa.cpp and AI_Rancor.cpp and OpenJK. Source closure covers SP contacts only. Check interruption, a held corpse, and two victims in one arc in the live group. Arena victim replication stays separate.

Academy SP and MP select explosions/probeexplosion1 with the death origin raised 50 units. Both native exports retain the two leg meshes, sprite choices, tails, light, shake and single explosion cue. Leave the separate Outcast death sound on its own binding. Verify actor placement, hidden loops and destruction in both modes. The native droid fixtures passed with both retail sources.

The forward plant review found no new speed difference. Compare JK3SP bg_panimate.cpp 4757–4839 with GaitSpeedOfAnimJK3SP, GaitRateJK3SP and UpdateGait. Outcast and Academy MP skip that scaling. Animation and IK owners still need 64 ms stance windows, ankle travel and transition penetration for Luke and Tavion, then direct commands and remote playback in JK3MP. Existing cycle measurements cannot establish foot contact.

### XL370 Campaign saves and arena contacts

Academy MP NPC_AI_Rancor and NPC_AI_Wampa dispatch G_Dismember on lethal contact. BeastLimbJK3MP routes player and NPC victims through the existing visual cut owner. Keep server damage separate. Present only after the dead snapshot. Replay the body once on acknowledged visibility without launching a second limb. Check both rig masks and censored clients after visibility loss and late join. Native combat fixtures passed. Droids retain their independent head event.

Droid follow-up. Q3ArenaNPC.inl explicitly gates the Seeker branch on !campaign. Q3Mark.inl publishes the Outcast pair. Check independent Academy campaign NPC spawn, projectile and tag resolution without equipping the inventory seeker. Keep this separate from arena corpse replay.

### XL380 Host controls and body queue

The acknowledged snapshot path sends a corpse attachment only for jkxCorpse. NPC limb delivery retains its own entity, life and replay checks. Verify simultaneous late entry for a body and a severed NPC.

The Academy files ext_data/npcs/mark1.npc and mark2.npc request playerModel mark1 and mark2, but the four assets archives have neither player rig. NPC_AI_Jedi.c requests sound/effects/combustfire.mp3, available in Outcast alone. Keep Academy-only installation independent. By contrast, seeker.npc names remote and the existing arena converter has models/players/remote_sp/lower.md3. Check a separately spawned campaign Seeker through the NPC owner with 30 shots per NPC_spawn.cpp, independently of the inventory deployable.

### XL390 Video warning and flight replay

Academy campaign Seeker now consumes seeker.npc with wp_bot_laser, remote_sp lower model and explicit hiss. Portable inventory and Outcast stay independent. Mark I and II require absent Academy player rigs. Check both map aliases after conversion.

### XL401 Arena settings and scripted props

NPC_AI_Jedi.c starts combustfire.mp3 once on CHAN_WEAPON at ignition before the repeated flame damage. ExportArenaNPC resolves the active Academy sample and reports its absence. BobaFlameJK3MP plays it at the four-second gate. The four installed Academy archives omit the recording. Verify one cue with the asset supplied and no substitute from Outcast.

The four Academy archives omit the Mark I and II GLMs. Check the mechanical profile bindings with Academy-compatible models before claiming coverage. Outcast model availability alone cannot qualify this path.

### XL402 Campaign sound and arena options

Boba_FireDecide gates a four-second ignition with right-hand effect, repeated left-hand 128-unit swept damage and 20 to 30 points. Direct Academy NPC flame hits carrying noTeam bypass the Horde AI team rejection in idActor::Damage. Other monster and projectile paths keep their guards. The converted fthrw pulse schedules 30 births at 10 ms intervals with material selection and bounce, and only MP decays spin. Check replicated contact and ignition with fresh assets. Academy omits combustfire.mp3, so sound verification still requires that sample.

#### XL402 Gait and droid evidence

- Replay the retained Kejim trace with `python tools/tests/jkx_npc_stride.py --replay PATH`. The December 15 trace covers 16 campaign cases before the two unscaled runs were added. It passed the existing speed, period and blend checks. For Luke at 200 units/s, median world Y spans during complete lowest-quartile windows were 11.19 and 6.77 units in Outcast and 22.52 and 16.98 in Academy. Minimum sampled clearance was -0.19 and -0.16 respectively. These historical measurements describe ankle motion, not confirmed foot contact. Recheck the staged build with both unscaled controls and capture JK3MP remote movement separately.
- The effective protocol model files use `animsounds.cfg` in Outcast and `animevents.cfg` in Academy. Both specify WALK1 samples 1, 7 and 5, RUN1 sample 1 and metal bounces on DEATH1/2/3 samples 12, 12 and 15. Preserve the third WALK1 cue even though it follows RUN1. Check actual playback and interruption when DeathFX removes the actor.
- Both campaigns supply all three Gonk recordings and the Mark II explosion used by protocol and astromech deaths. Academy lacks Mark I's explosion recording as well as the two Mark rigs. Its R5 head and landing graphs live under `effects/chunks/` while Outcast uses `effects/`. Keep missing Mark dependencies separate from the protocol cue and ground-droid effect checks.

### XL403 Campaign options and advanced host

Academy SP rocket trooper flag 2 enables the patrol scan before ordinary enemy selection and the converted light_cone effect. Reuse native actor light ownership for the hit light at distance minus five with radius clamped to 128–1024. Check scripted interruption, obstruction, death and reload after exporting campaign effects. This does not resolve the independent world spotlight model or other effect graphs.

Academy arena NPC fire shares ShootThink burst timing for infantry and Boba. Consume timing before script callbacks and validate the target, owner and weapon before launching. Preserve JKX weapon switching because NPC_ChangeWeapon is commented out in the original and OpenJK. Saber and bowcaster follow ChangeWeapon. Check live ET_NPC weapon cue, E-11 speed and damage before promoting the profile.

### XL404 Voice banks and mounted combat

Bowcaster flight retains the enhanced beam and restores the authored shot cylinder and glow in both titles and modes. BindWalkerShotSP selects the AT-ST side shot before pilot handoff in both campaigns. ExportBoltCone and PresentBoltCone preserve independent line stages, scroll and model axes. Native BSE clamps the implicit Outcast millisecond to two, Academy specifies ten. Check moving heads, muzzle handoff and lifetime live.

Academy arena Q3_SetAnimUpper and Q3_SetAnimLower use separate replacement tasks. Earlier reports of absent joins predate 123f41826 and e49d10a2f. BodyClip and WriteTaskAnimation now carry string GET parameters 1 through 16 through direct, paired and named actions. A rejected clip creates no wait. Repeated joins pass native RBSP fixtures. Model-local lookup still needs comparison with Raven animTable for absent clips and live replay.

### XL405 More Video and arena admission

CG_Player returns before hidden animation cues. Academy CG_PlayerAnimEventDo supplies lower-channel contacts. ServiceAnims admits Academy NPC legs and CallFrameCommands permits their two named heavy contacts on replicas. PlayerFootsteps suppresses hidden NPC presentation in both campaigns and Academy MP. Only the authority runs the AI callback. Check heavy and light steps across a network and during channel replacement.

Raven codemp FxScheduler rounds even fixed fractional counts and scales wide ranges with fx_countScale. Academy graphs opt in through ravenAcademyCount and BSE checks mode at playback. Both campaigns and Outcast MP keep their original count rounding. Preserve sound distribution alongside attenuation. Refresh converted declarations before checking delayed portal sounds, vehicle shots, fragments and moving attachments.

### XL406 Driver info and script assignments

The Academy NPC importer has mark1 and mark2 definitions without the corresponding models/players GLMs in assets0 through assets3. Check mechanical bindings and hit surfaces with those rigs. Keep the independent Seeker review open.

NPC_stats.c saberColor and saber2Color feed the two hands independently in Academy arenas. CG_AddSaberBlade uses blue for an unspecified hand in an overridden pair and the saber blade defaults when both slots are zero. ExportArenaNPC preserves the authored overrides for PresentHiltsJK3MP. Check Trainer purple, Master green, Jedi yellow and Jedi2 orange after refreshing arena-cast on server and replica. Random student selection still needs the modular student rigs and authority draw.

### XL407 Classic video and effect visibility

OpenJK code/game/NPC_stats.cpp NPC_ParseParms retains horizontal FOV but halves vertical FOV. DroidProfiles and SmallDroids now forward the Academy NPC ratings, team names, weapon, sight, hearing and speeds for ten mechanical profiles plus Mouse and Remote. Both Seeker aliases select the independent CampaignSeeker path with 30 shots, distinct from equipment. Refresh the generated duelists and check actual spawn and fire. The mechanical importer requires Academy-compatible Mark I and II rigs for component and hit checks. The four JA archives supply the profiles but omit both model.glm files.

### XL409 Classic Setup and gameplay

Raven DeathFX in codeJK2, code and codemp dispatches CLASS_SEEKER at currentOrigin with the upwards small explosion. The two env/small_explode sources match. Map profiles and the deployable bind fx_seeker_death. NPC death and deployed self damage converge on the same presentation helper. The SP camera check survives the native freeze but passive and BS_CINEMATIC actors keep their order. Academy MP uses the existing PVS effect event. Check exhaustion, interruption, restoration and one visible burst per death. Other droid effects and missing event samples remain separate.

### XL410 Classic menus and arena effects

Academy MP WP_FlechetteMainFire and AltFire give primary pellets 5 to 8 bounces. Trace the alternate origin once and sample both grenade launches independently at 700 to 1400 speed, 8 to 12 degrees lift and two degrees yaw either way. Check shoot distance, blast safety and replicas live. The shipped SP_NPC_Jedi trainer and ordinary Jedi pair precede OpenJK random modular students.

### XL411 Server information and frame events

CG_PlayerAnimSounds and CG_PlayerAnimEvents allow exact keys or crossed keys within three frames of an endpoint. After a loop only the outgoing tail and exact arrival qualify. Converted reversed ranges run in playback order. CallFrameCommands filters only imported presentation events on campaign actors and Academy arena actors. Preserve authoritative footstep callbacks. Check channel replacement, network playback and contact depth separately. Missing Outcast samples and the Academy t1_sour cast remain separate. Arena CGAME ignores FIRE and MOVE.

For direct movement orders, ForwardGaitJK3MP takes idealRunning and the Jedi command direction for the requested clip, then checks the available legs animation. The skipped-frame audio window changes no gait velocities. Check the same clip during remote re-entry with ankle travel over the planted interval before changing speed or awarding foot placement credit.

### XL412 Classic passwords and world effects

Academy DeathFX selects explosions/droidexplosion1 for the Interrogator in SP and MP. Export the graph with its own sound and material dependencies. Scripted Academy SP humanoid kills now retain normal articulated figure eligibility, with removal and unsupported rigs excluded. Check single burst, sound and airborne death. Academy Mark I and II still need their missing model sources.

Outcast SP NPC_Jedi dispatch selects Jedi2 on zero and Jedi otherwise, with the trainer flag taking priority. Separate retail skins, head surfaces, saber colors and Force settings feed the existing actor. Check trainer Pull, both random choices and actor colors. Voice banks remain open.

### XL413 Classic favorites and actor feedback

Both campaign PM_Footsteps paths retain an active blade during ordinary throws. Academy selects reverse single, dual and staff walks and RUNBACK2. Preserve the signed library rate for explicit clips and exclude reverse-authored playback from foot-slide scaling in PM_SetAnimFinal order. Check scripted backing and a moving throw. Boot-depth and low-stance contact measurements remain open.

Academy reverse staff walks keep converted frame order. The library stores the original rate sign only for gait eligibility. idAnim::CallFrameCommands still samples the converted frame numbers through AnimationCueFrame. Check note order with watched backing and a wrapped step. No new cue type or coverage credit.

### XL414 Find Player and scripted movers

Academy MP NPC_BSST_Default and NPC_BSGrenadier_Default consume forced fire before autonomous shots. Keep shot deadlines on protected targets, use facing for a forced shot and invoke ATTACK for alternate fire as well. Recheck enemy, weapon and life after callbacks. The original d71d53e8 script setters only warn. Do not silently adopt OpenJK setter extensions. Check guided rockets, target loss and remote effects.

### XL415 Server browser and vehicle effects

Both SP g_combat DeathFX paths and Academy MP emit Gonk audio before the burst. Use hull-relative origin for the campaign Gonk and preserve Sentry sound order. The mouse and astromechs play after the effect. Outcast MP has no corresponding actor. Check destruction during movement and simultaneous kills. Missing Mark rigs remain separate.

The gait fixture measures planted travel over a centered 64 ms window within 1.5 units of minimum boot height and reports start and stop clearance separately. Historical gaitlane samples include a 3.70-unit staff stop dip. Recheck the staged player-relative traces for campaign and arena NPCs before accepting foot planting.

Outcast animation dependency check. Expanding the numeric ranges in the installed animsounds.cfg files finds 21 distinct shadowtrooper sample stems and 13 each for stormtrooper and swamptrooper. The first lacks sound/chars/shadowtrooper/misc/death1 through death3. Both trooper tables lack sound/chars/stormtrooper/bodyfall1 and bodyfall2 across WAV, MP3 and Ogg. The separate bodyfall_trooper recordings do not establish an alias. The animation importer needs an authored sample or a verified Raven remap before those frames can be qualified. In Academy MP, cg_players explicitly breaks on AEV_FIRE and AEV_MOVE. Leave attack and motion on the server.

### XL417 Classic play and solo

Academy MP only. OpenJK codemp/game/NPC_spawn.c SP_NPC_Jedi extends the explicit profile path with RANDOM before MASTER and TRAINER. Following 44e1d65a4 and b990cdfbf, the converter resolves the twelve modular profiles and jkxNPCSpawner draws once before retries. Check repeated activation and remote appearance. NPC_stats.c species tint and per-hand random saber color replication remain separate presentation work for the arena actor owner. Compare jedi_zf2 on a joining peer.

### XL418 Move demonstrations and effects

Academy SP NPC_stats.cpp customRGBA now passes the species name through combat and scene definitions. The NPC rolls one of 48 authored RGB entries across six palettes at spawn. Existing SP_NPC_Jedi explicit choices, twelve random profiles and player-family rerolls stay with the spawner. Check regenerated students and Academy1 scene actors across save/load. MP random tint and independent hilt colors need synchronized appearance state.

### XL419 Classic demos and actor dispatch

Academy MP only. OpenJK enables CLASS_ATST pursuit that Raven left disabled. Native arena conversion selects the autonomous AT-ST rig for unflagged aliases. Bit 1 remains vehicle-owned. ThinkJK3MP dispatches idle, patrol, turn or hunt outside scripted orders, retains pursuit through sight loss and cancels chasing on command. NPC_WeaponsForTeam grants no gun. Re-export arena actors and check remote pursuit and cancellation.

Outcast NPCs.cfg selects jedi1 for Jedi and JediTrainer, jedi2 for Jedi2. ExportJK2Duelist and ExportJK2NpcVoices bind those voice profiles and 43 samples through the existing SP voice bank. Check converted random and trainer voices. Separate animation-event gaps remain. Missing Outcast shadowtrooper death and stormtrooper bodyfall samples require source assets. Academy t1_sour needs its cast and clip playback to check BOTH_CIN_13 primary shots at 189, 220 and 240.

### XL420 Multiplayer modes and event dispatch

Academy MP only. NPC_AI_Stormtrooper and Boba_FireDecide preload weaponTime. PM_Weapon returns before charging or locking, then NPC_ExecuteBState clears the unheld ALT request. Preserve the infantry 1000–2500 ms and Fett 500–1500 ms attempt without a phantom launch or cue. Retain recovery, lane cancellation and post-ATTACK life checks. Require the two-client infantry WEAPON_CUE and E11_LAUNCH check at 2300 ± 2 with damage 10, plus a hard guided attempt before profile credit.

### XL422 Controls and contact effects

Academy MP PM_Weapon selects BOTH_ATTACK4 for a scoped disruptor shot before the usual weapon animation. Boba_FireDecide shares the torso request with ordinary infantry and grenadiers only on actual firing. A cancelled guided attempt still has no discharge. Refresh the humanoid library before checking scoped shots, a cancelled hard guided attempt and two-client infantry WEAPON_CUE and E11_LAUNCH at 2300 plus or minus 2 with damage 10. Keep profile credit pending that existing gate.

### XL423 Classic navigation and actor fields

Q3_Set shares immediate field classification across GET, RANDOM and computed names. Preserve explicit true and false branches for targeting, pain and enemy flags, truth tests for knockback, saber and damage guards, and separate SP inventory and cleanup. FULLNAME applies to Outcast SP and Academy MP. Academy SP retains damage, PVS and radius setters. Check delayed operands and unsupported arena orders. JK2MP has no equivalent VM. Camera, objective and Force order operands and external callback discovery remain partial.

### XL424 Arena controls and NPC playback

Both campaigns select the controlled humanoid's weapon and backward gait before applying the existing travel conversion. ControlCommand bypasses normal AI animation travel. PM_SetAnimFinal in Academy cuts the blend on reverse clips including BOTH_WALKBACK_STAFF. Match rate when a looping torso rejoins the same leg phase without changing attack channels. Still measure 64 ms contact and the previous 3.70 unit transient boot dip with jkx_npc_stride.py.

Academy MP PM_Weapon scales discharge intervals for Rage and recovery. Preserve guided attempts, grenade windup and burst spacing. A baton swing sounds even on a miss. CG_FireWeapon corresponds to server sound and PVS muzzle events on NPC fire, without replica discharge. Check two clients for one remote cue per shot and E11_LAUNCH at 2300 plus or minus 2 with damage 10, scoped pose, baton miss and no shot on a cancelled guided attempt. Profile credit waits for jkx_npc_replication.py.

### XL425 Controls and actor effects

Academy SP and MP select DEADFLOP positioning from the sampled pose with respective face-up thresholds above 0.1 and zero. Native AF retains the current fall sample. Check newly exported modelDefs and late-join poses. Live-player broadsword simulation remains separate. SP preserves model overlay SOUNDCHAN alongside SOUND at the same sample per NPC_stats.cpp. Check trooper armor clanks and companion clips on fresh assets. The alternate BOTH_CIN_13 FIRE library still needs its cast.

Academy MP arena staging published 11,924 files after preserving multipart skins and budgeting for the full standalone cast. Four specialist checks passed including all twelve multipart student models. Native conversion accounted for 594,834,607 output bytes. The two-client Vulkan infantry fixture passed on Pit MP contact with staged DLL SHA-256 304F68FB8A46326D49469AAFF14CABC5930516FBA7B3995F278B4D393590B443. The server recorded seven stormtrooper E-11 shots at 2299 to 2300 units per second and damage 10, 25 commander repeater shots and seven officer flechette shots. Both observers including the late joiner received BOTH_ATTACK3 on channel 1 for all three. This qualifies the arena infantry profile. Test scoped and cancelled guided attacks and individual remote sound counts separately.

### XL427 Player Setup and shared effects

Outcast CG_PlayerAnimSounds reserves the first matching cue per body pass before the probability draw. cg_reliableAnimSounds defaults to 1 and exact-only mode skips recovered cues. Academy CG_PlayerAnimEvents and both arena paths retain their existing handling. Check a skipped frame with two eligible cues. Missing shadowtrooper death and stormtrooper bodyfall samples still need voice asset review.

### XL428 Classic Setup and arena callbacks

Academy MP g_spawn and ICARUS_PrecacheEnt register all 15 NPC callback slots. Preserve authored names independently of compiled targets. Match g_ICARUScb.c for LOSTENEMY reads and MINDTRICK writes. JK2MP lacks that VM. SP already links the campaign slots. Arbitrary new callbacks supplied after map compilation require the native converter and idProgram owners to resolve transitive dependencies while preserving save function order. Check by supplying a late IBI, assigning USE and DELAYED and saving before invocation.

FxScheduler world-origin Sound stages retain independent burst, delay and cull decisions on export. Sound ranges follow snd_dma, 256 to 1506 for SP and Academy arena and 80 to 1330 in Outcast arena. Check Galak, Scepter, target beam, weather fizz, panel flash, emplaced destruction and turbo. Outcast MP detpack honors its 1200 cull and autoLOD. Academy MP ignores that field. Explicit client CHAN_WEAPON and trap channel ownership remain open.

### XL430 Multiplayer titles and NPC cues

Grounded NPC travel applies the duck cap after command scaling. Both Academy modes resolve the equipped crouch walks. Campaign holds BOTH_CROUCH1, arena uses BOTH_CROUCH1IDLE. Q4 owns collision and leg playback. Outcast retains its existing bindings and Outcast MP has no corresponding NPC path. Check 64 ms contact, boot clearance, reverse travel and remote playback.

Academy arena NPCs resolve animation sound events by model folder. Stormtroopers inherit the skeleton bank by include. Cultists, Reborn and Tuskens use standalone banks with the existing locomotion slots preserved. The NPC path has no player corpse queue. Missing Outcast shadowtrooper death samples and Academy hand-loss impacts still need source assets and a clip playback check.

The staged Vulkan converter published 5,005 arena actor files. SpecialistJobs passed model events for eight profiles, recovery clips and named duelists. These are native asset checks. In-match playback remains pending.

### XL433 Retry dialogs and contact effects

Shared SP computed NPC orders reach AI_SetActor for firing, forced march, greetings, chatter and subtitles. Academy adds fire without animation, safe removal and Boba jet effects. NPC_BSRemove checks player visibility through later orders. Jet audio and paired loops stay separate from flight and fuel. Academy pose and skin overrides remain open.

Release DLL matched the staged module. Passed 175 retained scene checks, 163 interaction checks, native RBSP and ICARUS fixtures, combat policy, saber sweep, Raven text and BSE math. Staged both banks and checked nine contact graphs, 22 declarations and 240 weighted triangles on 15 rigs. Pending Vulkan checks include password retries and cancellation, cuts during late joins, custom hilt contacts, safe removal across orders and scripted jets.

### XL434 Connection and campaign effects

Both campaigns scale direct NPC input by the largest command axis. Grounded backwards running slows only in Outcast. Grounded humanoids retry standing under clearance and hand back the crouch hull on release. Academy keeps crouched idle and suppresses stalled strides after one second while physics continues. Airborne momentum and pilot ownership stay separate. Ankle drift and remote pose measurements remain open. Compared Outcast bg_pmove.cpp at 85f5846 and Academy bg_pmove.cpp at d71d53e. Check ankle contacts with jkx_npc_stride.py.

Release build and staged DLL digests agree. Passed 178 retained scene checks and 163 interaction checks, native RBSP, gait, seat aiming, combat policy, saber sweep, Raven text and BSE math. Pending live checks cover connection failover and cancellation, control release at low ceilings, Base tube timing and linked missiles under packet delay.

### XL435 Downloads and actor presentation

Both campaign ICARUS paths now accept computed Q3_Face holds in seconds including fractional GETs. Academy SP SET_NO_ANGLES clears five procedural joints and blocks fresh head, spine and leg offsets while preserving expression channels, IK and AF. No change to MP dispatch. SET_SKIN and runtime skin dependency discovery remain open. Compare d71d53e Q3_Interface.cpp SET_NO_ANGLES with cg_players.cpp CG_G2PlayerAngles. The seven original face orders exclude later OpenJK extensions.

Release and staged DLL match (AC7D8BF4). Passed 182 retained scene checks, 163 interaction checks, packaged UI validation, all 15 language tables, Raven text, RBSP, combat policy, BSE math and saber sweep. Pending grouped Vulkan checks for Classic package transfers, scripted gaze release during dialogue and reload, turret expiry after PVS re-entry and all three Post runner activations.

### XL436 Classic video and character surfaces

Academy SP SET_SKIN resolves scripted names against generated surface remaps on the current rig. The duelist plan requests separate shader slots for affected models and emits default and possessed Tavion bindings from retail skins. Missing remaps keep the current actor, equipment and animation. Check kor2 transitions and reload after asset refresh.

Release build, 198 UI model checks, 163 interaction checks and focused native fixtures passed. The native Academy plan selected two Tavion exports. Isolated output stems each yielded 21 distinct shader slots. Installed meshes were preserved. Pending grouped Vulkan review of menu alignment, flares, scripted skin changes, corpse fade and Siege particle playback.

### XL437 Saber setup and actor effects

Both campaigns dispatch sixteen computed NPC orders through the same receiving actor as literals. Resolve lean and LOCKYAW AUTO at execution and preserve integer versus scalar parsing on GET, parameter and random values. Academy MP consumes unsupported orders as server warnings. Verify moving recipients, task replay and corner pursuit. Player yaw lock and the face-move chase consumer remain separate.

Release build and staged DLL match (FF014470FF66). Passed 201 retained model checks, 163 input checks, saber sweep, combat policy, native RBSP, Raven text and BSE math fixtures. Live Vulkan qualification remains pending.

### XL438 Paint clock and world effects

Grounded Academy SP forward, reverse and crouched walks retain steering through a held BOTH_CROUCH1 and retry after clearance. The native NPC frame dispatcher avoids repeating frame zero across ticks at a stalled clock. Recheck the next cycle, boot contact and sound availability separately. Correction to XL437 follows idAI::DirectionalTurnToward in AI_Move.cpp, which already consumes face_move_direction.

Release build and staged DLL match (AB43E5D5D461). Passed 215 retained model checks, 163 input checks, saber sweep, combat policy, native RBSP, Raven text and BSE math fixtures. Live Vulkan qualification remains pending.

### XL439 Server dialogs and combat timing

Academy MP CG_PlayerAnimation applies Force Speed to leg cycles and Rage to leg and torso cycles. ThinkJK3MP now retimes saber NPCs' live in-place loops, excluding locked and mounted actors. AI snapshots transmit an effective start through the existing start and rate fields to preserve phase, with integer millisecond quantization. No change to root travel or SP. Check late PVS entry, speed transitions, 64 ms contact and boot clearance. Phase alone does not establish a planted foot.

Academy MP WP_SaberPositionUpdate uses sv_fps for held blade lead. Use the sum of absolute velocity components with a normalized direction and a 70-unit cap. Share the projected samples across authoritative and replay paths while keeping visual hilts and thrown sabers independent. Trace against solids before advancing the proxy. The synchronized setting does not set Q4 tick duration. Check a wall, a moving duel and reconciliation at different rates.

Release build, DLL 5399707EBFB9. The 215 retained model checks, 163 input checks, arena frame audit, saber sweep, combat policy, native BSP, Raven text and BSE math fixtures passed. The wider retained session gate stops at its existing connect.rui allowlist. Live matches and visual comparison remain pending.

### XL440 Classic list controls and actor feedback

Academy SP Rancor_Attack can back out of a close grab without a navigation goal. Select BOTH_WALKBACK1 for that request and retain walking on approach. SetCampaignGaitRate now reaches autonomous full-body in-place Rancor and Mine Monster loops. Keep scripted clips, Wampas, Howlers and root movement distinct. Check foot events 2 and 18 forward and 2 backward, audible cues and planted feet over 64 ms.

Release DLL D48A79471B46 matched the staged module. Passed 169 scrollbar checks, 215 retained model checks, combat policy, saber sweep, BSE math, BSP and Raven text fixtures. Live visual, sound and impaired-network checks remain pending.

### XL442 Arena settings and actor feedback

Academy SP grounded humanoids sample minor radius 16 LOS alerts every 50 ms for crouch (1 in 20), backward walk and friendly forward walk (1 in 10). Accepted running rolls submit radius 128 once. Landing and forced evasions are separate. No stride sound change. Check NPC hearing, sand creature contact and boot placement. Outcast and arena actors lack this branch. Compare d71d53e PM_Footsteps, NPC_Think and AddSoundEvent against 85f5846 and both arena movement owners.

Release DLL B5BF76CF4321 matched the staged module. Passed 177 scrollbar and 215 retained model checks, the focused Classic layout assertions, combat policy, saber sweep, BSE math, BSP, Raven text and native Academy environment curve and waterfall fixtures. The broader UI gate stops on the existing connect.rui allowlist omission before the setup checks. Live playback and impaired replay remain pending.

## XC10 cinematic fire

Academy SP `npc.animation-events.sp.owner1` follows Raven d71d53e8 and OpenJK 260c59c2 from `CG_PlayerAnimEventDo` through the primary or alternate weapon event to `CG_FireWeapon` and the player muzzle effect. A zero chance field means guaranteed delivery. The sole retail bank using this operation is `_humanoid_t1_sour`. Its lower `BOTH_CIN_13` offsets 189, 220 and 240 become frames 190, 221 and 241. The native importer checks that the model binds the scene clip. Unsupported conditional or upper rows fail explicitly.

Synchronized torso playback cannot double the lower command. The Academy campaign NPC resolves the equipped muzzle at delivery and uses the primary effect if no alternate is defined. This preserves charge, ammunition and combat ownership. Outcast and arena banks never opt in. Native fixtures cover frame mapping, hold and channel suppression and effect selection.

The scene remains blocked. Academy cast conversion must bind the armed `npc_fakeChewbaccaIntro` actor and intro script before live verification of three flashes without shots. The separate missing hand-loss sounds have no replacement.

## XC5 gait and events

Raven 85f58467 and d71d53e8 select the SP gait in PM_SetAnimFinal. Academy scales supported forward loops. JKX keeps campaign rate and blend decisions with UpdateGait and native floor placement. Neither a changed scale nor a stalled frame starts a new contact. JK2MP has no corresponding arena NPC gait. In Academy MP, CG_SetLerpFrameAnimation keeps the cycle across rate changes without a flip. The old effective start rounded phase divided by rate. ApplyNetworkAnimations now retains the original start, signed phase offset and rate for looping NPC legs and torso. Restart on a new start or after stale teardown. Q4 owns interpolation, blending and joint evaluation. Compare JKX_NPC_CONTACT ankle height, support and phase on both peers at XC11. The source change alone cannot establish boot clearance.

CG_PlayerAnimSounds and CG_PlayerAnimEventDo require a registered sound. The four shadowtrooper death sample references actually belong to BOTH_RIGHTHANDCHOPPEDOFF at offsets 25, 64, 88 and 100. The stormtrooper bodyfall pair is absent at 110. Preserve silence after both extensions fail and diagnose the exact bank. No substitution from the armored fall sounds. The JK3SP alternate t1_sour event bank still lacks the Chewie intro cast, armed effect receiver and script binding. DiscoverCastBank and the SP cinematic receiver must deliver three primary cosmetic events at samples 189, 220 and 240 with no extra damaging shots or repeat during a hold.

## XC7 conditional worlds and operators

In d71d53e8 NPC_behavior.c, NPC_BSEmplaced suppresses ordinary fire into a saber duel without testing ignition. Forced fire and pain have separate precedence. Academy MP activation now binds an eligible NPC to the authoritative gun. ThinkJK3MP dispatches the occupied weapon before ordinary class behavior. The NPC requests a shot through the existing barrel, cooldown and projectile owner. Release clears the operator and enforces the remount delay. This adds no Outcast or SP operator rule and does not enable excluded droid classes or Galak behavior.

See [batch checks](jkx-sourcemap-qualification.md#xc7-conditional-worlds-and-operators).

### CL6 sight through glass

Both SP G_ClearLOS implementations (NPC_senses.cpp in Outcast 85f5846 and Academy d71d53e8) allow three retraces. [ClearSightSegmentSP](../../src/game/jkx/sp/ai/Sight.h "ClearSightSegmentSP") starts at the caller's eye, ignores the observer and then ignores just the last glass pane from its contact point. A clear ray or the intended target succeeds. An opaque obstruction or a fourth pane stops the trace. Keep the score, walker and NPC sample order and FOV policies separate. See d9ab94b09a, 67e96e97bd and 72ce1f7569. The arena perception path has its own sample and replacement rules.

### CL6 droid flight and fire

Interrogator and Sentry retain their native overrides. [AdjustDroidFlight](../../src/game/jkx/ai/FlyingDroid.inl "jkxNPC::AdjustDroidFlight") delegates to idAI for MP, death, scripted movement, incompatible orders, forced march and slides. A moving goal keeps native horizontal steering and replaces vertical speed. Without that goal the existing hover command survives. Probe steering differs. Compare e30eaa4cad and both campaigns' AI_Interrogator and AI_Sentry.

[LaunchDroidBolt](../../src/game/jkx/ai/FlyingDroid.inl "LaunchDroidBolt") now performs definition lookup, spawn validation, removal of an invalid entity and native creation and launch for Probe, Remote and Sentry. Preserve aim, skill selection, attack deadlines and post-launch sound and muzzle effects at each caller. Compare Outcast 85f5846 and Academy d71d53e8 Probe and Sentry fire, including Academy arena behavior, and JKX 43039e060a and 78989f5011. JK2MP has no equivalent autonomous NPC branch.

### CL6 response ownership

The selector from dabaff27bb now lives in `common/ai/UseResponse.h`. Both campaigns and Academy MP reach it, including the friendly mind trick in the Academy arena. JK2MP lacks that NPC path. Keep class, enemy, alert and arena inputs at the caller. The arena Jedi taunt fixture checks the key, variant and single random draw. The server owns direct chatter and debounced voice events in `jk3mp/ai/NPC.inl`. Preserve the existing all-client response handling when comparing the original slot-zero assumption in codemp NPC_reactions.c and the OpenJK correction. Campaign sound lookup stays separate.

### CL7 Academy arena sight

Compare G_ClearLOS3 and G_ClearLOS4 at d71d53e8 codemp/game/NPC_senses.c lines 777 and 797 and OpenJK lines 799 and 819. [ClearLOS3JK3MP](../../src/game/jkx/jk3mp/ai/Perception.inl "ClearLOS3JK3MP") preserves the caller's first point, then samples the head only for an obstructed actor, with up to three panes on each ray. Ten callers in airborne, beast, Boba, creature, infantry, Jedi, Mark and sniper paths retain their original facing, range and movement gates. Wampa single rays and replacement acquisition with a one-pane limit and leg probe remain distinct. See 6aca8ba1b8, f9cc70f133, 4e46339fcf and 8a728469f0. Neither campaign nor Outcast MP enters this Academy arena dispatch.

### CL8 cross-mode specialist decisions

The Academy Rancor and Wampa draw yaw before pitch in AI_Rancor, AI_Wampa and their NPC_AI counterparts. BeastThrowDirectionJK3 shares only that vector. Toss, Strike and BeastContactJK3MP retain victim checks, knockdown draws and damage. MarkSecondTransition shares the Mark II pose decision across both campaigns and Academy MP. Preserve the existing drop timer before playback, shield ordering and arena fire reassertion. Raven d71d53e8 disabled arena Mark II dispatch in NPC.c. The arena reachability follows OpenJK. See 2ef1a77c1d, 60f881deae, af3b353d50 and 4e46339fcf.

Galak and Academy arena suppression share the strict ten-second cutoff. Squad cover fire shares only impact distances. Explosives double both clearances and an impact needs proximity to the last sighting only after five seconds. AI_GalakMech, AI_Stormtrooper, NPC_AI_Jedi and NPC_AI_Stormtrooper keep different tracing and group checks (466ab006b6, be83d10d18). Academy MP Fett currently uses personal sight age. The NPC specialist owner should compare a recent squad sighting with personal sight older than five seconds against NPC_AI_Jedi.c before changing that choice.

### CL9 route updates

The active frame dispatcher initializes either campaign graph. Preserve the unconditional decay call and its 50 ms throttle from afc083969d. Only Academy populates the alert edges. The Academy graph retains the decay operation and the shared dispatcher retains the original bootstrap order.

### CL9 shared NPC execution

Both SP inventories and Academy arena NPCs call the same Seeker visibility, acquisition, strafe, height, projectile, route and orbit operations. Keep the campaign entity registration, counts, custom gravity and save fields in sp/ai. The arena excludes clients and other titles before SeekerThink. Squad and sniper callers also reserve combat points on the Academy server. Check instance ownership there and preserve the matching spawn IDs in both campaigns. Only Outcast SP transfers a blocked goal. See e30eaa4cad, 8a0fd2c28f and 0f0a705f7f.

### CL9 campaign actors

The campaign guards on Galak, the ceiling turret, Gonk and the mouse spawner place their implementations under sp/ai. The mouse itself and Mark damage still have arena consumers. Keep the Galak shield cleanup and the campaign actor together (71103c5c1c and 52555624e2).

### CL9 capture and bolt ownership

Both Academy modes share victim eligibility, release and contact policy. Campaign Wampa poses and arena Rancor replication have distinct consumers. The Galak Mech path still samples the same joints, so joint lookup, generic box queries and destructor cleanup remain shared. The NPC translation unit includes each capture fragment directly in the original order, then defines the destructor. This preserves declaration visibility and gives resolverator the actual class context for all four victim methods.

### CL11 interaction checks

The [staged runs](jkx-sourcemap-qualification.md#cl11-cleanup-qualification) exercised both actor titles in Pit and a Wampa in Yavin1b. The use cooldown blocked duplicate responses and allowed the subsequent scripted callback. Capture and release worked on both a player and an NPC. This leaves the Mark II interruption and pane-count sight boundaries to their own checks.

### Playtest infantry

Both SP titles exclude idle emplacements from ordinary threat selection
(`c7fd5182f5`). SkipEnemyMountSP also rejects empty mounts and keeps an
exposed pilot as the target. Enclosed proxies, autonomous vehicles and
explicit scripted orders retain their separate paths (`5143f4ce0b`).
The Hoth mount and dismount trace retained the player across 90 samples.

Academy infantry now select weapon-specific torso readiness independently
of standing legs (`2f0dbf75cb`). In the Hoth 2 Quicksave0 comparison
(snoretailB and snowAfter3), idle resets fell from 27 to zero per actor
for 1183, 1184 and 1263. Both SP titles check shotTime before TryAction
so a specialist aim predicate cannot start recoil during cooldown.
Authored fire and alternate bursts remain distinct (`a1f7daa3f8`).

In Quicksave1, syncBefore recorded 17 starts for six releases. The longer
syncMore sample recorded eight starts and eight releases per actor for
1263 and 1267, with the bolt 64 ms after the start. The mixed weapon and
Kejim checks included pistol, repeater, flechette and Outcast E-11 fire.
An alternate E-11 attack can open a four-shot burst. These are staged SP
observations, not a one-projectile rule for every attack.
