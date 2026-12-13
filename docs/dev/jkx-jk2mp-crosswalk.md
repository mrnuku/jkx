# Jedi Outcast multiplayer function crosswalk

**199 of 540 definitions in the focused files have a JKX gameplay counterpart (36.9%).** 10 match the bounded decision described below. 189 have some implementation with open branches or verification. Another 46 delegate work to Q4. Counts are by retail definition, so several rows can share one JKX owner.

Across the entire index, 3123 of 3385 remain open. A whole-game completion percentage would depend on unresolved code, including UI, bots, system calls and gameplay outside the reviewed files. No weighting by lines or matching symbol names.

| Scope | Indexed | Decision | Partial | Native | Missing | Open | Inactive |
|---|---:|---:|---:|---:|---:|---:|---:|
| Four prediction files | 127 | 8 | 56 | 31 | 12 | 20 | 0 |
| Game-side bot files | 180 | 2 | 54 | 12 | 2 | 109 | 1 |
| Gameplay and presentation files | 540 | 10 | 189 | 46 | 14 | 278 | 3 |
| game | 1370 | 10 | 164 | 40 | 14 | 1139 | 3 |
| cgame | 704 | 0 | 25 | 6 | 0 | 673 | 0 |
| ui | 586 | 0 | 0 | 0 | 0 | 586 | 0 |
| botlib | 725 | 0 | 0 | 0 | 0 | 725 | 0 |
| All JK2MP | 3385 | 10 | 189 | 46 | 14 | 3123 | 3 |

The expanded scope includes the prediction files and four game-side bot files. The four are bg_pmove, bg_saber, w_force and cg_predict. It also includes bg_slidemove, w_saber, g_weapon, cg_draw, cg_newDraw, cg_scoreboard, cg_event and cg_weapons. The directory rows partition the entire index.

## Reading the evidence

- **Decision** credits the stated input → outcome for supported players. It makes no claim about every caller, effect or game mode.
- **Partial** identifies a specific implementation or dispatch path. A shared weapon profile alone leaves damage, timing and MP balance open.
- **Native** identifies a Q4 replacement for the responsibility. Physics constants and wire encoding can differ.
- **Missing** identifies an absent JK2MP capability. **Open** includes unreviewed code and uncertain reachability. **Inactive** marks disabled code or an empty callback.

Source baseline is Jedi-Outcast `85f5846`. The [four-way inventory](jkx-gameplay-inventory.md) has 3388 raw function records across 105 files with definitions. The parser also captured these conditional statements as functions, excluded here: [`botlib/be_ai_move.cpp`](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_move.cpp#L3299), [`game/g_cmds.c`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_cmds.c#L2388), [`game/w_force.c`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L4640). Conditional definitions remain indexed. Retail links require the local reference checkout.

## Gameplay implications

- Local command replay, held and thrown blades, Force actions and ranged fire have working paths. Team powers, Seeing, Rage, Protect, Absorb and Drain leave missing attacks and counters even when individual actions work.
- Review neutral quadrant selection, bottom starts, strong chain limits and broken parries at MP callers. Helper differences alone cannot establish that a live duel diverges.
- The [MP test record](jkx-mp-parity.md) documents prior runtime results. The [loopback harness](../../tools/tests/jkx_mp_prediction.py) covers rear and aerial attacks, locks, guards, charges and power use under impairment. A successful shot leaves hit balance open. Bryar observer playback and speculative recoil timing remain separate evidence gaps.

## What prior live checks establish

| Action | Evidence from earlier sessions | Remaining boundary |
|---|---|---|
| Movement | [Ranked jumps](jkx-mp-parity.md#ranked-saber-flight-and-held-jump) and [flip impact](jkx-mp-parity.md#wall-flip-impact-qualification) | Separate charge and release callers |
| Saber | [Rear selection](jkx-mp-parity.md#rear-attack-selection), [aerial attacks](jkx-mp-parity.md#jk2mp-aerial-attacks) and [replayed recoil](jkx-mp-parity.md#released-cut-eligibility-during-replay) | Strong chain decisions and speculative timing |
| Force | [Heal and Speed](jkx-mp-parity.md#ranked-heal-and-speed-recovery), [Grip escape](jkx-mp-parity.md#grip-and-push-escape), [Lightning fan-out](jkx-mp-parity.md#rank-three-lightning-against-two-live-targets) | Team targets and defensive powers |
| Weapons | [Charged releases](jkx-mp-parity.md#two-client-charged-releases) and [deployment](jkx-mp-parity.md#deployment-reconciliation) | Compare Bowcaster damage per bolt and baton contacts at the edge of reach |

## Focus by source

| Scope | Indexed | Decision | Partial | Native | Missing | Open | Inactive |
|---|---:|---:|---:|---:|---:|---:|---:|
| [`game/bg_pmove.c`](#bg_pmove) | 48 | 1 | 13 | 24 | 0 | 10 | 0 |
| [`game/bg_slidemove.c`](#bg_slidemove) | 2 | 0 | 0 | 2 | 0 | 0 | 0 |
| [`cgame/cg_predict.c`](#cg_predict) | 9 | 0 | 1 | 6 | 0 | 2 | 0 |
| [`game/bg_saber.c`](#bg_saber) | 22 | 6 | 15 | 1 | 0 | 0 | 0 |
| [`game/w_force.c`](#w_force) | 48 | 1 | 27 | 0 | 12 | 8 | 0 |
| [`game/w_saber.c`](#w_saber) | 26 | 0 | 13 | 1 | 0 | 10 | 2 |
| [`game/g_weapon.c`](#g_weapon) | 66 | 0 | 42 | 0 | 0 | 24 | 0 |
| [`cgame/cg_draw.c`](#cg_draw) | 63 | 0 | 24 | 0 | 0 | 39 | 0 |
| [`cgame/cg_newDraw.c`](#cg_newDraw) | 30 | 0 | 0 | 0 | 0 | 30 | 0 |
| [`cgame/cg_scoreboard.c`](#cg_scoreboard) | 4 | 0 | 0 | 0 | 0 | 4 | 0 |
| [`cgame/cg_event.c`](#cg_event) | 15 | 0 | 0 | 0 | 0 | 15 | 0 |
| [`cgame/cg_weapons.c`](#cg_weapons) | 27 | 0 | 0 | 0 | 0 | 27 | 0 |
| [`game/ai_main.c`](#ai_main) | 107 | 2 | 38 | 8 | 2 | 56 | 1 |
| [`game/ai_util.c`](#ai_util) | 12 | 0 | 4 | 0 | 0 | 8 | 0 |
| [`game/ai_wpnav.c`](#ai_wpnav) | 34 | 0 | 4 | 0 | 0 | 30 | 0 |
| [`game/g_bot.c`](#g_bot) | 27 | 0 | 8 | 4 | 0 | 15 | 0 |

## bg_pmove

| Retail definition | Status | JKX entry or comparison point | Evidence and limits |
|---|---|---|---|
| [`PM_GetSaberStance`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L147) | Partial | [`SaberDrawStyle`](../../src/game/jkx/mp/Player.h#L162) | Style replicated. Exact stance selection across holster and flight needs comparison. |
| [`PM_DoSlowFall`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L162) | Decision | [`jkxMultiplayerPlayer::DoSlowFall`](../../src/game/jkx/mp/Player.cpp#L697) | Both wall-run sides require strictly more than 500 ms of animation remaining. |
| [`PM_AddEvent`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L178) | Native | [`jkxMultiplayerPlayer::ClientReceiveEvent`](../../src/game/jkx/mp/Player.cpp#L391) | Q4 entity events and command replay replace predictable event rings. |
| [`PM_AddEventWithParm`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L182) | Native | [`jkxMultiplayerPlayer::ClientReceiveEvent`](../../src/game/jkx/mp/Player.cpp#L391) | Native event payloads carry action data. Event coverage varies by action. |
| [`PM_AddTouchEnt`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L192) | Native | [`idPhysics_Player::SlideMove`](../../src/game/physics/Physics_Player.cpp#L232) | Native collision contacts replace the pmove touch list. |
| [`PM_ClipVelocity`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L222) | Native | [`idPhysics_Player::SlideMove`](../../src/game/physics/Physics_Player.cpp#L232) | Slide solver clips velocity against native contact planes. |
| [`PM_Friction`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L249) | Native | [`idPhysics_Player::Friction`](../../src/game/physics/Physics_Player.cpp#L553) | Native surface and water friction. |
| [`PM_Accelerate`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L320) | Native | [`idPhysics_Player::Accelerate`](../../src/game/physics/Physics_Player.cpp#L114) | Q4 integrates acceleration. |
| [`PM_CmdScale`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L370) | Native | [`idPhysics_Player::CmdScale`](../../src/game/physics/Physics_Player.cpp#L66) | Command normalization belongs to Q4. |
| [`PM_SetMovementDir`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L404) | Open | — | Compare backward diagonal leg orientation before crediting movementDir. |
| [`PM_ForceJumpingUp`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L437) | Partial | [`ForceJumpVelocity`](../../src/game/jkx/jk2mp/Movement.h#L131) | Positive ascent, height and held input covered. Multiplayer power restrictions incomplete. |
| [`PM_JumpForDir`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L479) | Open | [`jkxMultiplayerPlayer::JumpPose`](../../src/game/jkx/mp/Player.cpp#L705) | Normal jump direction and backward flag need a separate check from Force flips. |
| [`PM_SetPMViewAngle`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L513) | Native | [`idPlayer::SetViewAngles`](../../src/game/Player.cpp#L11035) | Native command delta and view update. |
| [`PM_AdjustAngleForWallRun`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L528) | Partial | [`jkxMultiplayerPlayer::AdjustAngleForWallRun`](../../src/game/jkx/mp/Player.cpp#L806) | Side probes and facing implemented. Both wall runs exercised, angle edge cases open. |
| [`PM_CheckJump`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L630) | Partial | [`jkxMultiplayerPlayer::CheckGroundJump`](../../src/game/jkx/mp/Player.cpp#L769) | Ground launch, wall moves and ranked ascent split across movement hooks. Check mode restrictions and exceptions. |
| [`PM_CheckWaterJump`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1295) | Native | [`idPhysics_Player::CheckWaterJump`](../../src/game/physics/Physics_Player.cpp#L1525) | Native clearance and water exit test. |
| [`PM_WaterJumpMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1347) | Native | [`idPhysics_Player::WaterJumpMove`](../../src/game/physics/Physics_Player.cpp#L628) | Native water exit integration. |
| [`PM_WaterMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1366) | Native | [`idPhysics_Player::WaterMove`](../../src/game/physics/Physics_Player.cpp#L649) | Q4 swimming. |
| [`PM_FlyMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1439) | Native | [`idPhysics_Player::FlyMove`](../../src/game/physics/Physics_Player.cpp#L719) | Q4 flight movement. |
| [`PM_AirMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1480) | Native | [`idPhysics_Player::AirMove`](../../src/game/physics/Physics_Player.cpp#L750) | Q4 airborne integration. Force changes feed velocity separately. |
| [`PM_WalkMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1555) | Native | [`idPhysics_Player::WalkMove`](../../src/game/physics/Physics_Player.cpp#L796) | Q4 ground movement and stepping. |
| [`PM_DeadMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1715) | Native | [`idPhysics_Player::DeadMove`](../../src/game/physics/Physics_Player.cpp#L902) | Native dead movement. |
| [`PM_NoclipMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1740) | Native | [`idPhysics_Player::NoclipMove`](../../src/game/physics/Physics_Player.cpp#L926) | Q4 noclip. |
| [`PM_FootstepForSurface`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1810) | Open | — | Surface sound selection needs an MP material comparison. |
| [`PM_TryRoll`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1820) | Open | — | Check grounded roll eligibility and locked input separately from flipping. |
| [`PM_CrashLand`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1896) | Partial | [`idPlayer::CrashLand`](../../src/game/Player.cpp#L10657) | Native landing handles impact. JK2 roll and event thresholds remain unverified. |
| [`PM_CorrectAllSolid`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2124) | Native | [`idPhysics_Player::CorrectAllSolid`](../../src/game/physics/Physics_Player.cpp#L1098) | Native overlap recovery. |
| [`PM_GroundTraceMissed`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2168) | Native | [`idPhysics_Player::CheckGround`](../../src/game/physics/Physics_Player.cpp#L1126) | Native support loss detection. Jump poses tracked separately. |
| [`PM_GroundTrace`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2236) | Native | [`idPhysics_Player::CheckGround`](../../src/game/physics/Physics_Player.cpp#L1126) | Native ground contact and walkability. |
| [`PM_SetWaterLevel`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2343) | Native | [`idPhysics_Player::SetWaterLevel`](../../src/game/physics/Physics_Player.cpp#L1580) | Native water sampling. |
| [`PM_CheckDuck`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2387) | Native | [`idPhysics_Player::CheckDuck`](../../src/game/physics/Physics_Player.cpp#L1250) | Native crouch and headroom. |
| [`PM_Use`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2490) | Open | — | Check debounced use versus Q4 interaction. |
| [`PM_RunningAnim`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2510) | Open | — | Check locomotion classification on remote actors. |
| [`PM_Footsteps`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2530) | Open | — | MP cadence, roll and water audio need direct comparison. |
| [`PM_WaterEvents`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2693) | Open | — | Check enter, leave, submerge and resurface events. |
| [`PM_BeginWeaponChange`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2729) | Partial | [`idPlayer::ScheduleWeaponSwitch`](../../src/game/Player.cpp#L8102) | Selection enters Q4 weapon lowering. JK2 timers and restrictions need matching. |
| [`PM_FinishWeaponChange`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2761) | Partial | [`idPlayer::UpdateWeapon`](../../src/game/Player.cpp#L9134) | Q4 raise and ready plus JKX selection acknowledgement. Exact switch windows open. |
| [`PM_DoChargedWeapons`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2789) | Partial | [`jkxMultiplayerPlayer::HoldCharge`](../../src/game/jkx/mp/Player.cpp#L661) | Charge steps and release costs implemented. All cancellation paths unproven. |
| [`PM_ItemUsable`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L3034) | Partial | [`jkxMultiplayerPlayer::UseSentry`](../../src/game/jkx/mp/Player.cpp#L1614) | Sentry clearance, medpack and binocular gates exist. Seeker and shield ownership now checked on the server. Client feedback pending. |
| [`PM_Weapon`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L3149) | Partial | [`idPlayer::Weapon_Combat`](../../src/game/Player.cpp#L8807) | Shared player input drives weapon execution. Remaining holdables and mode gates incomplete. |
| [`PM_Animate`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L3690) | Open | — | Compare gestures, torso timers and action suppression. |
| [`PM_DropTimers`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L3754) | Native | [`idPhysics_Player::DropTimers`](../../src/game/physics/Physics_Player.cpp#L1623) | Physics timers handled natively. Weapon and pose deadlines have separate owners. |
| [`PM_UpdateViewAngles`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L3789) | Native | [`idPlayer::UpdateViewAngles`](../../src/game/Player.cpp#L11155) | Native input and view constraints. |
| [`PM_AdjustAttackStates`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L3820) | Partial | [`jkxMultiplayerPlayer::ScopeZoom`](../../src/game/jkx/mp/Player.cpp#L617) | Scope and charge state adapted. Check all alternate input transformations. |
| [`BG_CmdForRoll`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L4001) | Open | — | Check forced directional command windows. |
| [`BG_AdjustClientSpeed`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L4025) | Partial | [`jkxMultiplayerPlayer::ForceSpeedScale`](../../src/game/jkx/mp/Player.cpp#L1515) | Speed multiplier implemented. Carry, roll and class modifiers require review. |
| [`PmoveSingle`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L4208) | Partial | [`jkxMultiplayerPlayer::BeginMove`](../../src/game/jkx/mp/Player.cpp#L1060) | BeginMove and EndMove wrap native movement. Retail event sequence only partly mapped. |
| [`Pmove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L4493) | Native | [`idPhysics_Player::MovePlayer`](../../src/game/physics/Physics_Player.cpp#L1654) | Q4 command simulation replaces retail substep loop. |

## bg_slidemove

| Retail definition | Status | JKX entry or comparison point | Evidence and limits |
|---|---|---|---|
| [`PM_SlideMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_slidemove.c#L25) | Native | [`idPhysics_Player::SlideMove`](../../src/game/physics/Physics_Player.cpp#L232) | Native multi-plane contact integration. |
| [`PM_StepSlideMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_slidemove.c#L213) | Native | [`idPhysics_Player::SlideMove`](../../src/game/physics/Physics_Player.cpp#L232) | Q4 step and slide share a solver. |

## cg_predict

| Retail definition | Status | JKX entry or comparison point | Evidence and limits |
|---|---|---|---|
| [`CG_BuildSolidList`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L26) | Native | [`idPlayer::LocalClientPredictionThink`](../../src/game/Player.cpp#L20205) | Q4 uses linked clip models in the predicted world. |
| [`CG_ClipMoveToEntities`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L65) | Native | [`idPhysics_Player::SlideMove`](../../src/game/physics/Physics_Player.cpp#L232) | Clip world queries include linked entities. |
| [`CG_Trace`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L130) | Native | [`idPhysics_Player::SlideMove`](../../src/game/physics/Physics_Player.cpp#L232) | Native swept collision query. |
| [`CG_PointContents`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L147) | Native | [`idPhysics_Player::SetWaterLevel`](../../src/game/physics/Physics_Player.cpp#L1580) | Q4 contents queries replace snapshot iteration. |
| [`CG_InterpolatePlayerState`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L189) | Native | [`idPlayer::NonLocalClientPredictionThink`](../../src/game/Player.cpp#L20459) | Native remote smoothing and prediction. |
| [`CG_TouchItem`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L246) | Open | [`jkxMultiplayerPlayer::PickupMedPack`](../../src/game/jkx/mp/Player.cpp#L1684) | A pickup handler alone does not establish speculative item touch. |
| [`CG_TouchTriggerPrediction`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L367) | Open | — | Verify predicted teleport and push triggers against server acceptance. |
| [`CG_EntityStateToPlayerState`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L425) | Native | [`jkxMultiplayerPlayer::ReadFromSnapshot`](../../src/game/jkx/mp/Player.cpp#L460) | Q4 player payload plus JKX state replace entityState reconstruction. |
| [`CG_PredictPlayerState`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L568) | Partial | [`jkxMultiplayerPlayer::ClientPredictionThink`](../../src/game/jkx/mp/Player.cpp#L1245) | Restores and replays local commands. Trigger prediction and speculative recoil remain open. |

## bg_saber

| Retail definition | Status | JKX entry or comparison point | Evidence and limits |
|---|---|---|---|
| [`PM_irand_timesync`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L5) | Partial | [`SaberCommandIndex`](../../src/game/jkx/jk2mp/SaberAttack.h#L7) | Command-seeded low bits used for neutral and bounce choices. Draw order across chains open. |
| [`BG_ForcePowerDrain`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L22) | Partial | [`DrainJump`](../../src/game/jkx/jk2mp/Movement.h#L124) | Per-action costs distributed among MP policies. Full power table absent. |
| [`PM_AttackMoveForQuad`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L321) | Partial | [`jkxSaberMoveController::AttackMoveForQuad`](../../src/game/jkx/weapon/SaberMoveController.cpp#L272) | Seven starts resolved from data. Retail aliases bottom to bottom-right, table search lacks that fallback. |
| [`PM_SaberAnimTransitionAnim`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L351) | Partial | [`jkxSaberMoveController::Successor`](../../src/game/jkx/weapon/SaberMoveController.cpp#L403) | Start, chain, transition and return split between controller and weapon. Check bottom fallback. |
| [`PM_SaberMoveQuadrantForMovement`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L478) | Partial | [`SaberStrikeDirection`](../../src/game/jkx/weapon/SaberSweep.h#L146) | Directional signs match. Neutral returns right in retail. JKX preserves a left end in one case. Check callers supplying fallback. |
| [`PM_SaberInBounce`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L529) | Partial | [`jkxSaberMoveController::Successor`](../../src/game/jkx/weapon/SaberMoveController.cpp#L403) | Recoil phase broader than retail. Release has a specific downward deflection exception. |
| [`PM_SaberInTransition`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L542) | Decision | [`jkxSaberMoveController::Phase`](../../src/game/jkx/weapon/SaberMoveController.cpp#L369) | Same inclusive LS_T1_BR__R through LS_T1_BL__L range. |
| [`PM_SaberKataDone`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L551) | Partial | [`jkxSaberMoveController::CanChain`](../../src/game/jkx/weapon/SaberMoveController.cpp#L291) | Strong chain test uses angle and count. MP uses command draws for strong 0–1 and medium 2–5. Verify reach per successor branch. |
| [`PM_SetAnimFrame`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L561) | Native | [`jkxSaberMoveController::ShowFrame`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2448) | Controller poses lock frames on native animation channels. |
| [`PM_SaberLockBreak`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L566) | Partial | [`jkxSaberMoveController::BreakSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2659) | Circular and direct exits exercised. Exhaustive victory and interruption matrix open. |
| [`PM_SaberLocked`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L699) | Partial | [`jkxSaberMoveController::UpdateSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2939) | Paired pressure, input and timeout implemented. Exact frame progression needs comparison. |
| [`PM_SaberInBrokenParry`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L820) | Partial | [`SaberInBrokenParry`](../../src/game/jkx/weapon/SaberMoveData.h#L203) | Shared predicate includes V1 moves in addition to the MP H1 range. Check MP consumers. |
| [`PM_BrokenParryForParry`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L830) | Partial | [`BrokenParryForParry`](../../src/game/jkx/weapon/SaberMoveData.h#L282) | Shared upper guard has a random top or bottom outcome. Retail returns top. Verify MP path before changing. |
| [`PM_CanBackstab`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L860) | Decision | [`TraceSaberOpponent`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2199) | Rear client sweep 128 units with 15 × 15 × 8 half-extents, ignoring self. |
| [`PM_SaberFlipOverAttackMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L887) | Partial | [`jkxWeaponSaber::SelectSpecial`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2212) | Target height, forward launch and flip choice implemented. Event and recovery order open. |
| [`PM_SomeoneInFront`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L947) | Decision | [`TraceSaberOpponent`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2199) | Same yaw-only client hull test at 200 units forward. |
| [`PM_SaberLungeAttackMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L973) | Decision | [`jkxWeaponSaber::SelectSpecial`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2212) | Fast lunge launches horizontally at 150. MP leaves the vertical impulse commented out. |
| [`PM_SaberJumpAttackMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L988) | Decision | [`jkxWeaponSaber::SelectSpecial`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2212) | Strong leap selects overhead jump cut with 300 forward and 280 vertical. LaunchSaberAttack resets jump origin. |
| [`PM_GroundDistance`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L1006) | Decision | [`jkxWeaponSaber::SelectSpecial`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2212) | The caller needs distance below 32 only. A 32-unit native sweep implements that threshold. |
| [`PM_SaberAttackForMovement`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L1022) | Partial | [`jkxWeaponSaber::SelectSpecial`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2212) | Rear, lunge and aerial branches covered. Complete input precedence open. |
| [`PM_WeaponLightsaber`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L1143) | Partial | [`jkxWeaponSaber::AdvanceSaberAttack`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2397) | Held and released attacks, recoil and chaining implemented. Controller chain gating needs review. |
| [`PM_SetSaberMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L1706) | Partial | [`jkxSaberMoveController::SetSaberMove`](../../src/game/jkx/weapon/SaberMoveController.cpp#L105) | Controller owns move time, channel choice and blend. MP interruption order unproven. |

## w_force

| Retail definition | Status | JKX entry or comparison point | Evidence and limits |
|---|---|---|---|
| [`G_PreDefSound`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L24) | Open | — | Compare indexed multiplayer feedback with local sound dispatch. |
| [`InFront`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L33) | Open | — | Direction gates vary by power. Compare vectors and thresholds per caller. |
| [`WP_InitForcePowers`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L139) | Partial | [`jkxMultiplayerPlayer::ForceRank`](../../src/game/jkx/mp/Player.cpp#L2115) | Rank lookup exists. Multiplayer loadout legalization, side and class selection incomplete. |
| [`WP_SpawnInitForcePowers`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L427) | Partial | [`jkxMultiplayerPlayer::SpawnToPoint`](../../src/game/jkx/mp/Player.cpp#L284) | Spawn resets prediction state. Mode-specific grants incomplete. |
| [`ForcePowerUsableOn`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L536) | Partial | [`jkxMultiplayerPlayer::ForceShootLightning`](../../src/game/jkx/mp/Player.cpp#L2433) | Target filtering per action. Team and immunity interactions incomplete. |
| [`WP_ForcePowerAvailable`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L567) | Partial | [`jkxMultiplayerPlayer::ApplyForceImpulse`](../../src/game/jkx/mp/Player.cpp#L1780) | Individual energy checks. No full mode-dependent policy. |
| [`WP_ForcePowerInUse`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L591) | Partial | [`SpeedActive`](../../src/game/jkx/jk2mp/ForcePowers.h#L42) | Individual deadlines and active fields replace part of the retail mask. |
| [`WP_ForcePowerUsable`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L601) | Partial | [`jkxMultiplayerPlayer::ApplyForceImpulse`](../../src/game/jkx/mp/Player.cpp#L1780) | Busy and resource gates exist. Ysalamiri and full gametype restrictions outstanding. |
| [`WP_AbsorbConversion`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L654) | Missing | — | Absorb cannot turn hostile power into energy. |
| [`WP_ForcePowerRegenerate`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L706) | Partial | [`jkxMultiplayerPlayer::BeginMove`](../../src/game/jkx/mp/Player.cpp#L1060) | Energy recovers with action gates. Check mode and artifact modifiers. |
| [`WP_ForcePowerStart`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L727) | Partial | [`jkxMultiplayerPlayer::ApplyForceImpulse`](../../src/game/jkx/mp/Player.cpp#L1780) | Distributed starts and cooldowns for supported actions only. |
| [`ForceHeal`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L936) | Decision | [`ForceHeal`](../../src/game/jkx/jk2mp/ForcePowers.h#L32) | Living, injured player spends 25 for 10, 25 or 50 capped healing. Server owns health. Global usability counted separately. |
| [`WP_AddToClientBitflags`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1002) | Open | — | Compare broadcast recipient packing for team effects. |
| [`ForceTeamHeal`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1027) | Missing | — | No team healing action. |
| [`ForceTeamForceReplenish`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1127) | Missing | — | No team energy transfer. |
| [`ForceGrip`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1221) | Partial | [`jkxMultiplayerPlayer::ForceGrip`](../../src/game/jkx/mp/Player.cpp#L2241) | Authoritative acquisition and sustained victim state. Absorb and team interactions missing. |
| [`ForceSpeed`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1283) | Partial | [`ForceSpeed`](../../src/game/jkx/jk2mp/ForcePowers.h#L48) | Rank timers and strict 1500 ms cancellation gate implemented. Check loop feedback and smash state. |
| [`ForceSeeing`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1312) | Missing | — | No MP Seeing activation or counter to Mind Trick. |
| [`ForceProtect`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1339) | Missing | — | No Protect activation or incoming damage reduction. |
| [`ForceAbsorb`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1375) | Missing | — | No Absorb activation. |
| [`ForceRage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1411) | Missing | — | No Rage boost or recovery phase. |
| [`ForceLightning`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1458) | Partial | [`RunLightning`](../../src/game/jkx/jk2mp/ForcePowers.h#L81) | Held input, drain and release implemented. Missing counters affect eligibility. |
| [`ForceLightningDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1497) | Partial | [`jkxMultiplayerPlayer::ForceLightningDamage`](../../src/game/jkx/mp/Player.cpp#L2401) | Authoritative hit and replicated shock. Absorb and occasional hit sound unresolved. |
| [`ForceShootLightning`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1556) | Partial | [`jkxMultiplayerPlayer::ForceShootLightning`](../../src/game/jkx/mp/Player.cpp#L2433) | Directed trace and fan-out implemented. Team rules open. |
| [`ForceDrain`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1679) | Missing | — | No Drain activation. |
| [`ForceDrainDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1715) | Missing | — | No victim resource transfer. |
| [`ForceShootDrain`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1830) | Missing | — | No line or radius Drain targeting. |
| [`ForceJumpCharge`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1973) | Open | [`ForceJumpVelocity`](../../src/game/jkx/jk2mp/Movement.h#L131) | Held ascent is separate. Check conditional METROID_JUMP and selected-power callers. |
| [`WP_GetVelocityForForceJump`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2033) | Open | [`ForceJumpVelocity`](../../src/game/jkx/jk2mp/Movement.h#L131) | Do not equate charged ground launch with held ascent. |
| [`ForceJump`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2118) | Open | [`jkxMultiplayerPlayer::CheckGroundJump`](../../src/game/jkx/mp/Player.cpp#L769) | Establish reachability of explicit Levitation release separately. |
| [`WP_AddAsMindtricked`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2198) | Partial | [`MindTrickBit`](../../src/game/jkx/jk2mp/ForcePowers.h#L186) | One 32-bit mask versus four retail 16-bit spans. Check reachable client cap. |
| [`ForceTelepathy`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2223) | Partial | [`jkxMultiplayerPlayer::ForceTelepathy`](../../src/game/jkx/mp/Player.cpp#L2121) | Aimed, volume and PVS selection by rank. Seeing and team cases missing. |
| [`GEntity_UseFunc`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2482) | Open | — | Check Force activation of world entities. |
| [`CanCounterThrow`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2487) | Partial | [`ThrowDefense`](../../src/game/jkx/jk2mp/ForcePowers.h#L164) | Moving defense and rank handled. Full state restrictions open. |
| [`ForceThrow`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2531) | Partial | [`jkxMultiplayerPlayer::ForceThrow`](../../src/game/jkx/mp/Player.cpp#L1877) | Client impulse, grip escape and weapon toss exercised. World objects and counters incomplete. |
| [`WP_ForcePowerStop`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L3152) | Partial | [`jkxMultiplayerPlayer::StopGrip`](../../src/game/jkx/mp/Player.cpp#L2222) | Grip cleanup and separate timed expiries. Full power matrix unavailable. |
| [`DoGripAction`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L3279) | Partial | [`jkxMultiplayerPlayer::DoGripAction`](../../src/game/jkx/mp/Player.cpp#L2288) | Transport, squeeze and release implemented. Other power interactions incomplete. |
| [`G_IsMindTricked`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L3485) | Partial | [`jkxMultiplayerPlayer::UpdateMindTrickVisibility`](../../src/game/jkx/mp/Player.cpp#L2484) | Viewer bit test in supported slot range. |
| [`RemoveTrickedEnt`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L3529) | Partial | [`jkxMultiplayerPlayer::UpdateMindTrickEnts`](../../src/game/jkx/mp/Player.cpp#L2177) | Clears bit for supported slots. See mask width above. |
| [`WP_UpdateMindtrickEnts`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L3557) | Partial | [`jkxMultiplayerPlayer::UpdateMindTrickEnts`](../../src/game/jkx/mp/Player.cpp#L2177) | Visibility and release tracked. Seeing cancellation absent. |
| [`WP_ForcePowerRun`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L3605) | Partial | [`jkxMultiplayerPlayer::RunHeldPowers`](../../src/game/jkx/mp/Player.cpp#L2351) | Sustained Grip and Lightning. Drain and passive powers incomplete. |
| [`WP_DoSpecificPower`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L3799) | Partial | [`jkxMultiplayerPlayer::ApplyForceImpulse`](../../src/game/jkx/mp/Player.cpp#L1780) | Existing actions dispatch by impulse. Full selected-power menu unavailable. |
| [`FindGenericEnemyIndex`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L3963) | Partial | [`jkxSeekerDrone::FindGenericEnemyIndex`](../../src/game/jkx/jk2mp/SeekerDrone.cpp#L62) | Forward visibility and target retention. Needs remote checks. |
| [`SeekerDroneUpdate`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L4002) | Partial | [`jkxSeekerDrone::Think`](../../src/game/jkx/jk2mp/SeekerDrone.cpp#L94) | Server-owned orbital seeker with native projectiles. Timing and visual qualification pending. |
| [`HolocronUpdate`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L4162) | Missing | — | No Holocron mode grants. |
| [`JediMasterUpdate`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L4255) | Missing | — | No Jedi Master mode power rules. |
| [`WP_ForcePowersUpdate`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L4310) | Partial | [`jkxMultiplayerPlayer::BeginMove`](../../src/game/jkx/mp/Player.cpp#L1060) | Per-command simulation plus held powers and end-of-move recovery. Mode updates incomplete. |
| [`Jedi_DodgeEvasion`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L4818) | Open | — | Establish which MP hits invoke dodge before assessing parity. |

## w_saber

| Retail definition | Status | JKX entry or comparison point | Evidence and limits |
|---|---|---|---|
| [`RandFloat`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L15) | Open | — | Check draw range and call sites before assigning a native replacement. |
| [`SaberUpdateSelf`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L19) | Open | — | Compare entity ownership and lifecycle with held collision proxies. |
| [`SaberGotHit`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L69) | Inactive | — | Empty after the owner check. Retail routes projectile responses elsewhere. |
| [`WP_SaberInitBladeData`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L81) | Native | [`jkxSaberMoveController::UpdateGuardClip`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1624) | Q4 clip representation replaces the hidden server lightsaber entity for guarding. |
| [`G_SwingAngles`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L117) | Inactive | — | Inside #if 0. No gameplay credit. |
| [`G_G2ClientSpineAngles`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L175) | Open | — | Compare MP pitch distribution across joints. |
| [`G_G2PlayerAngles`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L270) | Open | — | Check authoritative blade orientation separately from visual body pose. |
| [`SaberAttacking`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L488) | Partial | [`SaberTraceDamage`](../../src/game/jkx/jk2mp/SaberContact.h#L38) | Swing and idle damage windows exist. Exact attack classification open. |
| [`WP_SabersCheckLock2`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L523) | Partial | [`jkxSaberMoveController::BeginSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2481) | Paired poses and native alignment. Complete orientation matrix open. |
| [`WP_SabersCheckLock`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L660) | Partial | [`SaberLockMode`](../../src/game/jkx/jk2mp/SaberContact.h#L272) | Direct and body lock decisions exist. Check all eligibility and alignment exits. |
| [`CheckSaberDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1011) | Partial | [`jkxSaberMoveController::ResolveContacts`](../../src/game/jkx/weapon/SaberMoveController.cpp#L3278) | Held and idle damage, wound cooldowns, clashes and recoil. Speculative client reactions can precede correction. |
| [`CheckThrownSaberDamaged`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1402) | Partial | [`jkxMultiplayerPlayer::CheckThrownSaberDamage`](../../src/game/jkx/mp/Player.cpp#L993) | Server contact and guard tested. Review non-player targets. |
| [`saberCheckRadiusDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1560) | Partial | [`jkxMultiplayerPlayer::CheckThrownSaberDamage`](../../src/game/jkx/mp/Player.cpp#L993) | Outbound and returning hits on moving clients. Multi-target order open. |
| [`saberMoveBack`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1598) | Partial | [`jkxMultiplayerPlayer::RunSaberThrow`](../../src/game/jkx/mp/Player.cpp#L848) | Return steers toward owner. Obstruction edge cases open. |
| [`SaberBounceSound`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1652) | Open | — | Compare bounce sound selection separately from clash effect. |
| [`DeadSaberThink`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1658) | Open | — | Check dropped saber expiration independently of active flight. |
| [`MakeDeadSaber`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1670) | Open | — | Compare dropped hilt creation on death and deflection. |
| [`saberBackToOwner`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1744) | Partial | [`jkxMultiplayerPlayer::RunSaberThrow`](../../src/game/jkx/mp/Player.cpp#L848) | Return, catch and reset implemented. Owner disappearance cases open. |
| [`thrownSaberTouch`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1864) | Partial | [`jkxMultiplayerPlayer::CheckThrownSaberDamage`](../../src/game/jkx/mp/Player.cpp#L993) | Authoritative contact and guard. World impact matrix open. |
| [`saberFirstThrown`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1903) | Partial | [`jkxMultiplayerPlayer::RunSaberThrow`](../../src/game/jkx/mp/Player.cpp#L848) | Rank steering and return implemented. Interrupted launches open. |
| [`WP_SaberPositionUpdate`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L2042) | Partial | [`jkxWeaponSaber::TraceBlade`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1890) | Shared model socket sampling alongside MP throw state. Attack ownership split. |
| [`WP_MissileBlockForBlock`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L2462) | Open | — | Map melee and projectile guard identities separately. |
| [`WP_SaberBlockNonRandom`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L2485) | Partial | [`jkxMultiplayerPlayer::SaberBlockMove`](../../src/game/jkx/mp/Player.cpp#L946) | Guard direction selected from contact. Projectile-specific variant open. |
| [`WP_SaberBlock`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L2597) | Open | — | Check randomized guard selection separately from directional block. |
| [`WP_SaberCanBlock`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L2690) | Partial | [`jkxMultiplayerPlayer::BlockThrownSaber`](../../src/game/jkx/mp/Player.cpp#L988) | Rank, facing and cooldowns implemented for throws. Missile and mode exceptions open. |
| [`HasSetSaberOnly`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L2845) | Open | — | Check server weapon mask and saber-only policy. |

## g_weapon

| Retail definition | Status | JKX entry or comparison point | Evidence and limits |
|---|---|---|---|
| [`touch_NULL`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L105) | Open | — | Check whether a no-op touch callback is reachable. |
| [`W_TraceSetStart`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L113) | Open | — | Inspect caller path separately from WP_TraceSetStart. |
| [`WP_FireBryarPistol`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L167) | Partial | [`jkxWeaponBryar::FireBryarPistol`](../../src/game/jkx/weapon/WeaponBryar.cpp#L48) | Charge and release observed. Observer pose and hit balance open. |
| [`WP_FireTurretMissile`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L237) | Open | — | Check autonomous turret path separately from handheld fire. |
| [`WP_FireGenericBlasterMissile`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L265) | Open | — | Compare non-player launch parameters. |
| [`WP_FireBlasterMissile`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L294) | Partial | [`jkxWeaponE11::FireProfile`](../../src/game/jkx/weapon/WeaponE11.cpp#L8) | Bolt profile implemented. Spread and damage matrix open. |
| [`WP_FireEmplacedMissile`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L331) | Open | — | Verify mounted fire dispatch. |
| [`WP_FireBlaster`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L375) | Partial | [`jkxWeaponE11::ProcessTrigger`](../../src/game/jkx/weapon/WeaponE11.cpp#L13) | Primary and alternate trigger paths. Check MP spread and rate. |
| [`WP_DisruptorMainFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L407) | Partial | [`jkxWeaponDisruptor::FireProfile`](../../src/game/jkx/weapon/WeaponDisruptor.cpp#L21) | Hitscan profile exists. Damage and target filtering open. |
| [`WP_DisruptorAltFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L522) | Partial | [`jkxWeaponDisruptor::DisruptorAltFire`](../../src/game/jkx/weapon/WeaponDisruptor.cpp#L58) | Scoped shot implemented. Check penetration and disintegration. |
| [`WP_FireDisruptor`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L736) | Partial | [`jkxWeaponDisruptor::ProcessTrigger`](../../src/game/jkx/weapon/WeaponDisruptor.cpp#L25) | Scope and trigger dispatch. All cancellation paths open. |
| [`WP_BowcasterAltFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L763) | Partial | [`jkxWeaponFire::Profile`](../../src/game/jkx/weapon/WeaponFire.cpp#L110) | Alternate profile. Check bounce and hit rules. |
| [`WP_BowcasterMainFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L787) | Partial | [`jkxWeaponFire::BowcasterDirection`](../../src/game/jkx/weapon/WeaponFire.cpp#L193) | Same 200 ms steps, odd 1/3/5 bolts, centered 5° yaw spacing, ±1° pitch and 1300 ±30% speed. Verify 50/40/30 damage and low ammo. |
| [`WP_FireBowcaster`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L869) | Partial | [`jkxWeaponBowcaster::ProcessTrigger`](../../src/game/jkx/weapon/WeaponBowcaster.cpp#L31) | Shared charged fire. Remote pose observed. Full dispatch open. |
| [`WP_RepeaterMainFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L893) | Partial | [`jkxWeaponRepeater::FireProfile`](../../src/game/jkx/weapon/WeaponRepeater.cpp#L11) | Primary projectile selection. Compare spread. |
| [`WP_RepeaterAltFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L913) | Partial | [`jkxWeaponRepeater::OnLaunchProjectile`](../../src/game/jkx/weapon/WeaponRepeater.cpp#L15) | Secondary launch handling. Compare splash. |
| [`WP_FireRepeater`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L941) | Partial | [`jkxWeaponRepeater::FireProfile`](../../src/game/jkx/weapon/WeaponRepeater.cpp#L11) | Alternate selection via shared weapon pipeline. Balance open. |
| [`WP_DEMP2_MainFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L974) | Partial | [`jkxWeaponDEMP2::FireProfile`](../../src/game/jkx/weapon/WeaponDEMP2.cpp#L20) | Primary bolt implemented. Status effect differences open. |
| [`DEMP2_AltRadiusDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L997) | Partial | [`jkxBoltProjectile::AltRadiusDamage`](../../src/game/jkx/weapon/BoltProjectile.cpp#L67) | Expanding effect. Check MP target exclusions. |
| [`DEMP2_AltDetonate`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1122) | Partial | [`jkxBoltProjectile::Explode`](../../src/game/jkx/weapon/BoltProjectile.cpp#L37) | Native explosion lifecycle. Check duration and repeated victim suppression. |
| [`WP_DEMP2_AltFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1148) | Partial | [`jkxWeaponDEMP2::ProcessTrigger`](../../src/game/jkx/weapon/WeaponDEMP2.cpp#L24) | Charge release observed. Radial damage parity open. |
| [`WP_FireDEMP2`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1222) | Partial | [`jkxWeaponDEMP2::FireProfile`](../../src/game/jkx/weapon/WeaponDEMP2.cpp#L20) | Primary and alternate profiles. Counter interactions open. |
| [`WP_FlechetteMainFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1246) | Partial | [`jkxWeaponFlechette::FireProfile`](../../src/game/jkx/weapon/WeaponFlechette.cpp#L11) | Pellet profile available. Verify pellet and bounce counts. |
| [`prox_mine_think`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1290) | Open | — | Check reachability and fuse behavior. |
| [`WP_TraceSetStart`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1330) | Partial | [`jkxBoltProjectile::TraceSetStart`](../../src/game/jkx/weapon/BoltProjectile.cpp#L156) | Native muzzle clearance. Check starts inside geometry. |
| [`WP_ExplosiveDie`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1364) | Open | — | Compare explosive death dispatch and attacker attribution. |
| [`WP_flechette_alt_blow`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1370) | Open | — | Check paired explosion and ownership. |
| [`WP_CreateFlechetteBouncyThing`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1387) | Partial | [`jkxWeaponFlechette::OnLaunchProjectile`](../../src/game/jkx/weapon/WeaponFlechette.cpp#L15) | Projectile launch hook. Fuse and bounce parity open. |
| [`WP_FlechetteAltFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1429) | Partial | [`jkxWeaponFlechette::FireProfile`](../../src/game/jkx/weapon/WeaponFlechette.cpp#L11) | Alternate projectile profile. Verify pair behavior. |
| [`WP_FireFlechette`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1453) | Partial | [`jkxWeaponFlechette::FireProfile`](../../src/game/jkx/weapon/WeaponFlechette.cpp#L11) | Shared dispatch. Verify all hit paths. |
| [`rocketThink`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1478) | Partial | [`jkxWeaponFire::GuideRocket`](../../src/game/jkx/weapon/WeaponFire.cpp#L417) | Guidance implemented. Check lock loss and expiry. |
| [`WP_FireRocket`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1573) | Partial | [`jkxWeaponRocket::FireProfile`](../../src/game/jkx/weapon/WeaponRocket.cpp#L12) | Guided and unguided paths. Remote release exercised. Target restrictions open. |
| [`thermalDetonatorExplode`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1679) | Partial | [`jkxThermalProjectile::Explode`](../../src/game/jkx/weapon/ThermalProjectile.cpp#L90) | Native explosion and terminal replication. Check radius damage. |
| [`thermalThinkStandard`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1716) | Partial | [`jkxThermalProjectile::ThermalThink`](../../src/game/jkx/weapon/ThermalProjectile.cpp#L48) | Timed lifecycle implemented. Collision edge cases open. |
| [`WP_FireThermalDetonator`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1730) | Partial | [`jkxWeaponThermal::FireThermalDetonator`](../../src/game/jkx/weapon/WeaponThermal.cpp#L43) | Cook and launch implemented. Exact strength open. |
| [`WP_DropThermal`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1819) | Open | [`jkxWeaponThermal::ProcessTrigger`](../../src/game/jkx/weapon/WeaponThermal.cpp#L27) | Retail wrapper rebuilds forward from view angles and fires primary. No caller found in game sources. |
| [`laserTrapExplode`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1842) | Partial | [`jkxDeployedCharge::Think`](../../src/game/jkx/weapon/DeployedCharge.cpp#L258) | Timed detonation. Attribution open. |
| [`laserTrapDelayedExplode`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1882) | Partial | [`jkxDeployedCharge::Think`](../../src/game/jkx/weapon/DeployedCharge.cpp#L258) | Native deadline. Delay range open. |
| [`touchLaserTrap`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1897) | Partial | [`jkxDeployedCharge::Collide`](../../src/game/jkx/weapon/DeployedCharge.cpp#L142) | Native collision. Check invalid mount cases. |
| [`laserTrapThink`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1923) | Partial | [`jkxDeployedCharge::TraceLaserTrap`](../../src/game/jkx/weapon/DeployedCharge.cpp#L245) | Beam trace active. Team gates open. |
| [`laserTrapStick`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1958) | Partial | [`jkxDeployedCharge::TraceMount`](../../src/game/jkx/weapon/DeployedCharge.cpp#L28) | Surface placement and axis replicated. Moving brush cases open. |
| [`TrapThink`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2010) | Partial | [`jkxDeployedCharge::CheckProximity`](../../src/game/jkx/weapon/DeployedCharge.cpp#L228) | Proximity scan. Verify owner and team eligibility. |
| [`CreateLaserTrap`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2017) | Partial | [`jkxDeployedCharge::Launch`](../../src/game/jkx/weapon/DeployedCharge.cpp#L79) | Native deployment. Compare per-owner limits. |
| [`WP_PlaceLaserTrap`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2073) | Partial | [`jkxWeaponTripMine::OnLaunchProjectile`](../../src/game/jkx/weapon/WeaponTripMine.cpp#L17) | Placement and ammo observed. Review cancellation. |
| [`VectorNPos`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2176) | Open | — | Check consumers of offset generation. |
| [`charge_stick`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2185) | Partial | [`jkxDeployedCharge::Collide`](../../src/game/jkx/weapon/DeployedCharge.cpp#L142) | Mounted position and axis replicated. Moving surfaces open. |
| [`DetPackBlow`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2267) | Partial | [`jkxDeployedCharge::DetonateDetPacks`](../../src/game/jkx/weapon/DeployedCharge.cpp#L122) | Remote detonation and empty switch observed. Exact explosion order open. |
| [`DetPackPain`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2292) | Open | — | Check damage-triggered detonation. |
| [`DetPackDie`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2299) | Open | — | Check destruction and credit. |
| [`drop_charge`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2306) | Partial | [`jkxDeployedCharge::Launch`](../../src/game/jkx/weapon/DeployedCharge.cpp#L79) | Planting and authoritative ownership implemented. Full limits open. |
| [`BlowDetpacks`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2378) | Partial | [`jkxDeployedCharge::DetonateDetPacks`](../../src/game/jkx/weapon/DeployedCharge.cpp#L122) | Owner detonation implemented. Test independent owners. |
| [`CheatsOn`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2398) | Open | — | Check cheat gate reachability. |
| [`WP_DropDetPack`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2407) | Partial | [`jkxWeaponDetPack::ProcessTrigger`](../../src/game/jkx/weapon/WeaponDetPack.cpp#L37) | Plant and alternate detonation with empty reserve. Cancellation open. |
| [`WP_FireStunBaton`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2497) | Partial | [`jkxWeaponFire::FireStunBaton`](../../src/game/jkx/weapon/WeaponFire.cpp#L383) | Retail sweeps 8 units from an offset muzzle with 6-unit half-extents. JKX sweeps 25 from a joint or eye with 5-unit half-extents. Check edge hits and duel immunity. |
| [`SnapVectorTowards`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2579) | Open | — | Compare network impact encoding before crediting Q4. |
| [`LogAccuracyHit`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2600) | Open | — | Check accuracy statistics and team exclusions. |
| [`CalcMuzzlePoint`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2636) | Open | — | Compare offsets for each weapon class. |
| [`CalcMuzzlePointOrigin`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2695) | Open | — | Check command-origin and reconciliation timing. |
| [`FireWeapon`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2710) | Partial | [`jkxWeapon::FireShot`](../../src/game/jkx/weapon/Weapon.cpp#L48) | Shared shot execution with authoritative projectile creation. Mounted branches open. |
| [`WP_FireEmplaced`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2835) | Open | — | Compare mounted weapon dispatch. |
| [`emplaced_gun_use`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2910) | Open | — | Check use gate. |
| [`emplaced_gun_realuse`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L3060) | Open | — | Check rider ownership. |
| [`emplaced_gun_pain`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L3066) | Open | — | Check damage feedback. |
| [`emplaced_gun_update`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L3087) | Open | — | Check rider and aim updates. |
| [`emplaced_gun_die`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L3194) | Open | — | Check destroyed gun and release. |
| [`SP_emplaced_gun`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L3208) | Open | — | Check spawn and map entity support. |

## cg_draw

| Retail definition | Status | JKX entry or comparison point | Evidence and limits |
|---|---|---|---|
| [`MenuFontToHandle`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L55) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_Text_Width`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L67) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_Text_Height`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L74) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_Text_Paint`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L82) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawZoomMask`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L164) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_Draw3DModel`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L403) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawHead`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L446) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawFlagModel`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L468) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`DrawAmmo`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L527) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawHUDLeftFrame1`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L541) | Partial | [`jkxClassicHud::DrawHUDJK2`](../../src/game/jkx/hud/ClassicHudJK2.cpp#L187) | Outcast dials shared with SP. MP-specific animation timing unverified. |
| [`CG_DrawHUDLeftFrame2`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L553) | Partial | [`jkxClassicHud::DrawHUDJK2`](../../src/game/jkx/hud/ClassicHudJK2.cpp#L187) | Outcast dials shared with SP. MP-specific animation timing unverified. |
| [`DrawHealthArmor`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L565) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawHealth`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L721) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawArmor`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L763) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawHUDRightFrame1`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L855) | Partial | [`jkxClassicHud::DrawHUDJK2`](../../src/game/jkx/hud/ClassicHudJK2.cpp#L187) | Outcast dials shared with SP. MP-specific animation timing unverified. |
| [`CG_DrawHUDRightFrame2`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L867) | Partial | [`jkxClassicHud::DrawHUDJK2`](../../src/game/jkx/hud/ClassicHudJK2.cpp#L187) | Outcast dials shared with SP. MP-specific animation timing unverified. |
| [`CG_DrawAmmo`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L878) | Partial | [`jkxClassicHud::DrawHUDJK2`](../../src/game/jkx/hud/ClassicHudJK2.cpp#L187) | Outcast dials shared with SP. MP-specific animation timing unverified. |
| [`CG_DrawForcePower`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L1010) | Partial | [`jkxClassicHud::DrawHUDJK2`](../../src/game/jkx/hud/ClassicHudJK2.cpp#L187) | Outcast dials shared with SP. MP-specific animation timing unverified. |
| [`CG_DrawHUD`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L1055) | Partial | [`jkxClassicHud::DrawHUDJK2`](../../src/game/jkx/hud/ClassicHudJK2.cpp#L187) | Outcast dials shared with SP. MP-specific animation timing unverified. |
| [`ForcePower_Valid`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L1191) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawForceSelect`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L1214) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawInvenSelect`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L1370) | Partial | [`jkxClassicMatchHud::DrawPlayer`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L87) | Available player and held item state only. Retail timing unverified. |
| [`CG_DrawStats`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L1563) | Partial | [`jkxClassicHud::DrawHUDJK2`](../../src/game/jkx/hud/ClassicHudJK2.cpp#L187) | Outcast dials shared with SP. MP-specific animation timing unverified. |
| [`CG_DrawTeamBackground`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L1602) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawMiniScoreboard`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L1639) | Partial | [`jkxClassicMatchHud::DrawMatch`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L152) | Native match publications. Partial layout and lifecycle coverage. |
| [`CG_DrawEnemyInfo`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L1682) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawSnapshot`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L1813) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawFPS`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L1832) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawTimer`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L1875) | Partial | [`jkxClassicMatchHud::DrawMatch`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L152) | Native match publications. Partial layout and lifecycle coverage. |
| [`CG_DrawTeamOverlay`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L1904) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawPowerupIcons`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2072) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawUpperRight`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2135) | Partial | [`jkxClassicMatchHud::DrawMatch`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L152) | Native match publications. Partial layout and lifecycle coverage. |
| [`CG_DrawReward`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2166) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_AddLagometerFrameInfo`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2263) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_AddLagometerSnapshotInfo`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2281) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawDisconnect`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2302) | Partial | [`jkxClassicMatchHud::DrawMatch`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L152) | Native match publications. Partial layout and lifecycle coverage. |
| [`CG_DrawLagometer`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2354) | Partial | [`jkxClassicMatchHud::DrawMatch`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L152) | Native match publications. Partial layout and lifecycle coverage. |
| [`CG_CenterPrint`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2474) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawCenterString`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2499) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawCrosshair`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2567) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_WorldCoordToScreenCoordFloat`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2707) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_WorldCoordToScreenCoord`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2748) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_SaberClashFlare`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2764) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawHolocronIcons`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2816) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_IsDurationPower`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2854) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawActivePowers`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2871) | Partial | [`jkxClassicMatchHud::DrawPlayer`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L87) | Available player and held item state only. Retail timing unverified. |
| [`CG_DrawRocketLocking`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2917) | Partial | [`jkxClassicMatchHud::DrawPlayer`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L87) | Available player and held item state only. Retail timing unverified. |
| [`CG_ScanForCrosshairEntity`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3042) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawCrosshairNames`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3174) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawSpectator`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3266) | Partial | [`jkxClassicMatchHud::DrawMatch`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L152) | Native match publications. Partial layout and lifecycle coverage. |
| [`CG_DrawVote`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3312) | Partial | [`jkxClassicMatchHud::DrawMatch`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L152) | Native match publications. Partial layout and lifecycle coverage. |
| [`CG_DrawTeamVote`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3347) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawScoreboard`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3415) | Partial | [`jkxClassicMatchHud::DrawScoreboard`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L270) | Native ranking and spectator rows. No retail tournament awards. |
| [`CG_DrawIntermission`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3488) | Partial | [`jkxClassicMatchHud::DrawScoreboard`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L270) | Native ranking and spectator rows. No retail tournament awards. |
| [`CG_DrawFollow`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3503) | Partial | [`jkxClassicMatchHud::DrawMatch`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L152) | Native match publications. Partial layout and lifecycle coverage. |
| [`CG_DrawTemporaryStats`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3522) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawAmmoWarning`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3554) | Partial | [`jkxClassicMatchHud::DrawPlayer`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L87) | Available player and held item state only. Retail timing unverified. |
| [`CG_DrawWarmup`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3589) | Partial | [`jkxClassicMatchHud::DrawMatch`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L152) | Native match publications. Partial layout and lifecycle coverage. |
| [`CG_DrawTimedMenus`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3704) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawFlagStatus`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3715) | Partial | [`jkxClassicMatchHud::DrawMatch`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L152) | Native match publications. Partial layout and lifecycle coverage. |
| [`CG_Draw2D`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3802) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawTourneyScoreboard`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L4388) | Open | — | Compare visibility, state source and timing in Classic MP. |
| [`CG_DrawActive`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L4398) | Open | — | Compare visibility, state source and timing in Classic MP. |

## cg_newDraw

| Retail definition | Status | JKX entry or comparison point | Evidence and limits |
|---|---|---|---|
| [`CG_InitTeamChat`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L17) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_SetPrintString`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L23) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_CheckOrderPending`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L32) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_SetSelectedPlayerName`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L96) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_GetSelectedPlayer`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L108) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_SelectNextPlayer`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L115) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_SelectPrevPlayer`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L125) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_StatusHandle`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L136) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_GetValue`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L168) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_OtherTeamHasFlag`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L215) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_YourTeamHasFlag`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L229) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_OwnerDrawVisible`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L245) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_GetKillerText`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L326) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_GetGameStatusText`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L335) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_GameTypeString`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L357) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_Text_Paint_Limit`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L380) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_DrawNewTeamInfo`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L434) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_DrawTeamSpectators`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L553) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_DrawMedal`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L612) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_OwnerDraw`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L678) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_MouseEvent`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L863) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_HideTeamMenu`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L905) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_ShowTeamMenu`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L916) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_EventHandling`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L932) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_KeyEvent`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L945) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_ClientNumFromName`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L976) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_ShowResponseHead`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L986) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_RunMenuScript`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L992) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_DeferMenuScript`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L995) | Open | — | Check active owner-draw callers and team menu dependencies. |
| [`CG_GetTeamColor`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_newDraw.c#L1000) | Open | — | Check active owner-draw callers and team menu dependencies. |

## cg_scoreboard

| Retail definition | Status | JKX entry or comparison point | Evidence and limits |
|---|---|---|---|
| [`CG_DrawClientScore`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_scoreboard.c#L61) | Open | — | Compare Tab and intermission rendering with the native match roster. |
| [`CG_TeamScoreboard`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_scoreboard.c#L185) | Open | — | Compare Tab and intermission rendering with the native match roster. |
| [`CG_GetTeamCount`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_scoreboard.c#L216) | Open | — | Compare Tab and intermission rendering with the native match roster. |
| [`CG_DrawOldScoreboard`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_scoreboard.c#L245) | Open | — | Compare Tab and intermission rendering with the native match roster. |

## cg_event

| Retail definition | Status | JKX entry or comparison point | Evidence and limits |
|---|---|---|---|
| [`CG_PlaceString`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_event.c#L25) | Open | — | Check event delivery separately from local presentation. |
| [`CG_Obituary`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_event.c#L83) | Open | — | Check event delivery separately from local presentation. |
| [`CG_ToggleBinoculars`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_event.c#L398) | Open | — | Check event delivery separately from local presentation. |
| [`CG_UseItem`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_event.c#L442) | Open | — | Check event delivery separately from local presentation. |
| [`CG_ItemPickup`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_event.c#L509) | Open | — | Check event delivery separately from local presentation. |
| [`CG_PainEvent`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_event.c#L595) | Open | — | Check event delivery separately from local presentation. |
| [`CG_ReattachLimb`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_event.c#L620) | Open | — | Check event delivery separately from local presentation. |
| [`CG_BodyQueueCopy`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_event.c#L665) | Open | — | Check event delivery separately from local presentation. |
| [`CG_TeamName`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_event.c#L762) | Open | — | Check event delivery separately from local presentation. |
| [`CG_PrintCTFMessage`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_event.c#L773) | Open | — | Check event delivery separately from local presentation. |
| [`CG_GetCTFMessageEvent`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_event.c#L861) | Open | — | Check event delivery separately from local presentation. |
| [`DoFall`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_event.c#L881) | Open | — | Check event delivery separately from local presentation. |
| [`CG_InClientBitflags`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_event.c#L931) | Open | — | Check event delivery separately from local presentation. |
| [`CG_EntityEvent`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_event.c#L973) | Open | — | Check event delivery separately from local presentation. |
| [`CG_CheckEvents`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_event.c#L2347) | Open | — | Check event delivery separately from local presentation. |

## cg_weapons

| Retail definition | Status | JKX entry or comparison point | Evidence and limits |
|---|---|---|---|
| [`CG_SetGhoul2InfoRef`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L15) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_RegisterItemVisuals`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L34) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_MapTorsoToWeaponFrame`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L133) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_CalculateWeaponPosition`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L210) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_LightningBolt`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L269) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_AddWeaponWithPowerups`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L374) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_AddPlayerWeapon`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L398) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_AddViewWeapon`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L738) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_DrawIconBackground`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L855) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_WeaponCheck`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L989) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_WeaponSelectable`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L1005) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_DrawWeaponSelect`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L1038) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_NextWeapon_f`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L1275) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_PrevWeapon_f`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L1320) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_Weapon_f`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L1365) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_OutOfAmmoChange`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L1506) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_FireATST`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L1545) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_GetClientWeaponMuzzleBoltPoint`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L1581) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_FireWeapon`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L1610) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_MissileHitWall`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L1741) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_MissileHitPlayer`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L1833) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_Tracer`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L1952) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_CalcMuzzlePoint`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L2031) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_InitG2Weapons`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L2145) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_ShutDownG2Weapons`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L2176) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_CopyG2WeaponInstance`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L2186) | Open | — | Check weapon presentation separately from gameplay dispatch. |
| [`CG_CheckPlayerG2Weapons`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L2206) | Open | — | Check weapon presentation separately from gameplay dispatch. |

## ai_main

| Retail definition | Status | JKX entry or comparison point | Evidence and limits |
|---|---|---|---|
| [`BotStraightTPOrderCheck`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L121) | Open | — | No verified FFA equivalent assigned. |
| [`BotSelectWeapon`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L150) | Open | — | No verified FFA equivalent assigned. |
| [`BotReportStatus`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L159) | Open | — | No verified FFA equivalent assigned. |
| [`BotOrder`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L175) | Open | — | No verified FFA equivalent assigned. |
| [`BotMindTricked`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L269) | Partial | [`jkxBotCombat::ScanForEnemies`](../../src/game/jkx/jk2mp/ai/BotCombat.cpp#L10) | Target mask reduces hearing range and suppresses visual acquisition. Verify trick expiry. |
| [`BotAI_Print`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L322) | Inactive | — | Empty callback in the shipping branch. |
| [`IsTeamplay`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L326) | Open | — | No verified FFA equivalent assigned. |
| [`BotAI_GetClientState`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L341) | Open | — | No verified FFA equivalent assigned. |
| [`BotAI_GetEntityState`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L361) | Open | — | No verified FFA equivalent assigned. |
| [`BotAI_GetSnapshotEntity`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L378) | Open | — | No verified FFA equivalent assigned. |
| [`BotEntityInfo`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L397) | Open | — | No verified FFA equivalent assigned. |
| [`NumBots`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L406) | Native | [`rvBotManager::NumBots`](../../src/game/bots/Bot.cpp#L11294) | Native server counts allocated bot slots. |
| [`AngleDifference`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L415) | Open | — | No verified FFA equivalent assigned. |
| [`BotChangeViewAngle`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L433) | Open | — | No verified FFA equivalent assigned. |
| [`BotChangeViewAngles`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L460) | Partial | [`jkxOutcastBot::StandardBotAI`](../../src/game/jkx/jk2mp/ai/Bot.cpp#L135) | Combat turn rate and limit use personality values. Idle facing uses Q4. |
| [`BotInputToUserCommand`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L512) | Partial | [`rvBot::ApplyMove`](../../src/game/bots/Bot.cpp#L5517) | Native movement and JKX impulse edges share one player command. Button coverage remains partial. |
| [`BotUpdateInput`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L608) | Partial | [`rvBot::Think`](../../src/game/bots/Bot.cpp#L10224) | One tactical command per active slot. Native traversal owns movement. |
| [`BotAIRegularUpdate`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L637) | Open | — | No verified FFA equivalent assigned. |
| [`RemoveColorEscapeSequences`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L649) | Open | — | No verified FFA equivalent assigned. |
| [`BotAI`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L671) | Partial | [`jkxOutcastBot::StandardBotAI`](../../src/game/jkx/jk2mp/ai/Bot.cpp#L135) | Supported FFA decisions execute per command. Team and special-mode routing deferred. |
| [`BotScheduleBotThink`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L753) | Open | — | No verified FFA equivalent assigned. |
| [`PlayersInGame`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L768) | Open | — | No verified FFA equivalent assigned. |
| [`BotAISetupClient`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L794) | Partial | [`rvBotManager::AddBot`](../../src/game/bots/Bot.cpp#L11561) | Native client allocation resolves a converted personality by name. |
| [`BotAIShutdownClient`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L865) | Native | [`rvBotManager::OnClientDisconnect`](../../src/game/bots/Bot.cpp#L12020) | Q4 releases client ownership. |
| [`BotResetState`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L898) | Partial | [`jkxBot::Reset`](../../src/game/jkx/mp/ai/Bot.cpp#L10) | Clears command and timer state on spawn. Personality persists separately. |
| [`BotAILoadMap`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L940) | Partial | [`jkxBotRoute::LoadPathData`](../../src/game/jkx/jk2mp/BotRoute.cpp#L576) | Reads converted trail entities on the native map. |
| [`OrgVisible`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L954) | Open | — | No verified FFA equivalent assigned. |
| [`WPOrgVisible`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L968) | Partial | [`WPOrgVisible`](../../src/game/jkx/jk2mp/BotRoute.cpp#L259) | Point and acquisition hull traces continue past owned fields and reject non-owner fields. Team exemptions are outside FFA. |
| [`OrgVisibleBox`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L999) | Native | [`NearestVisible`](../../src/game/jkx/jk2mp/BotRoute.cpp#L97) | Native swept bounds and PVS checks select a recovery point. |
| [`CheckForFunc`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1013) | Partial | [`CheckForFunc`](../../src/game/jkx/jk2mp/BotRoute.cpp#L252) | Native mover and binary mover classes stand in for the retail func prefix below the waypoint. |
| [`GetNearestVisibleWP`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1045) | Partial | [`NearestVisible`](../../src/game/jkx/jk2mp/BotRoute.cpp#L97) | Uses PVS and swept bounds within the appropriate radius. Check moving blockers. |
| [`PassWayCheck`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1089) | Partial | [`PassWayCheck`](../../src/game/jkx/jk2mp/ai/BotTactics.h#L101) | Tests the next point's direction and rank above a 64-unit rise. Automatic exclusions are resolved on load. |
| [`TotalTrailDistance`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1115) | Decision | [`TotalTrailDistance`](../../src/game/jkx/jk2mp/BotRoute.cpp#L171) | Sums successive lengths and rejects travel against one-way flags. |
| [`CheckForShorterRoutes`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1179) | Partial | [`CheckForShorterRoutes`](../../src/game/jkx/jk2mp/BotRoute.cpp#L185) | Tests directed links and improvement relative to the remaining trail. Native path acceptance required. |
| [`WPConstantRoutine`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1263) | Partial | [`jkxBotRoute::UpdateDestination`](../../src/game/jkx/jk2mp/BotRoute.cpp#L492) | Visibility, travel deadlines, duck flags and mover waits feed native commands. Force jump preparation remains partial. |
| [`BotCTFGuardDuty`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1341) | Missing | — | Deferred flag defense. |
| [`WPTouchRoutine`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1357) | Partial | [`jkxBotRoute::UpdateDestination`](../../src/game/jkx/jk2mp/BotRoute.cpp#L492) | Touch advances ordered or shortcut legs and requests ordinary jumps. UpdateCamp owns stance, aim and duration. EscapeHazard interrupts route selection before native steering. |
| [`MoveTowardIdealAngles`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1448) | Open | — | No verified FFA equivalent assigned. |
| [`BotTrace_Strafe`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1459) | Open | — | No verified FFA equivalent assigned. |
| [`BotTrace_Jump`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1539) | Open | — | No verified FFA equivalent assigned. |
| [`BotTrace_Duck`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1602) | Open | — | No verified FFA equivalent assigned. |
| [`PassStandardEnemyChecks`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1652) | Partial | [`jkxBotCombat::ScanForEnemies`](../../src/game/jkx/jk2mp/ai/BotCombat.cpp#L10) | Filters self, inactive, protected, disconnected and separate instances. FFA only. |
| [`BotDamageNotification`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1770) | Open | — | No verified FFA equivalent assigned. |
| [`BotCanHear`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1842) | Partial | [`jkxBotCombat::ScanForEnemies`](../../src/game/jkx/jk2mp/ai/BotCombat.cpp#L10) | Uses Q4 noise ages and range with Mind Trick reduction. Event thresholds differ. |
| [`UpdateEventTracker`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1909) | Native | [`rvBotManager::RecordNoise`](../../src/game/bots/Bot.cpp#L12716) | Uses native multiplayer noise records. |
| [`InFieldOfVision`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1929) | Partial | [`jkxBotCombat::ScanForEnemies`](../../src/game/jkx/jk2mp/ai/BotCombat.cpp#L10) | Initial yaw and pitch checks, with hearing and retention exceptions. |
| [`PassLovedOneCheck`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1971) | Partial | [`jkxBotPersonality::PassLovedOneCheck`](../../src/game/jkx/jk2mp/ai/BotPersonality.cpp#L105) | Attachment exclusions are implemented for FFA. |
| [`ScanForEnemies`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2028) | Partial | [`jkxBotCombat::ScanForEnemies`](../../src/game/jkx/jk2mp/ai/BotCombat.cpp#L10) | Retention and target switching use visibility, distance and current spawn identity. |
| [`WaitingForNow`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2116) | Open | — | No verified FFA equivalent assigned. |
| [`BotGetWeaponRange`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2156) | Partial | [`GetIdealDestination`](../../src/game/jkx/jk2mp/ai/Bot.cpp#L71) | Maps inventory slots to melee, medium and long separation distances. |
| [`BotIsAChickenWuss`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2191) | Partial | [`BotIsAChickenWuss`](../../src/game/jkx/jk2mp/ai/BotTactics.h#L178) | FFA health, specialist, Bryar and saber proximity gates. The caller checks level flag 4. Jedi Master remains separate. |
| [`GetNearestBadThing`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2258) | Partial | [`GetNearestBadThing`](../../src/game/jkx/jk2mp/BotRoute.cpp#L389) | Native PVS and sight gate FFA splash hazards and hostile sentries. Owner retaliation and projectile pushing are separate combat decisions. |
| [`BotDefendFlag`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2369) | Open | — | No verified FFA equivalent assigned. |
| [`BotGetEnemyFlag`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2402) | Open | — | No verified FFA equivalent assigned. |
| [`BotGetFlagBack`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2435) | Open | — | No verified FFA equivalent assigned. |
| [`BotGuardFlagCarrier`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2499) | Open | — | No verified FFA equivalent assigned. |
| [`BotGetFlagHome`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2563) | Open | — | No verified FFA equivalent assigned. |
| [`GetNewFlagPoint`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2596) | Open | — | No verified FFA equivalent assigned. |
| [`CTFTakesPriority`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2660) | Open | — | No verified FFA equivalent assigned. |
| [`EntityVisibleBox`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2892) | Open | — | No verified FFA equivalent assigned. |
| [`Saga_TargetClosestObjective`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2910) | Open | — | No verified FFA equivalent assigned. |
| [`Saga_DefendFromAttackers`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3009) | Open | — | No verified FFA equivalent assigned. |
| [`Saga_CountDefenders`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3056) | Open | — | No verified FFA equivalent assigned. |
| [`Saga_CountTeammates`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3083) | Open | — | No verified FFA equivalent assigned. |
| [`SagaTakesPriority`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3107) | Open | — | No verified FFA equivalent assigned. |
| [`JMTakesPriority`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3273) | Open | — | No verified FFA equivalent assigned. |
| [`BotHasAssociated`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3347) | Partial | [`BotHasAssociated`](../../src/game/jkx/jk2mp/BotRoute.cpp#L140) | Filters hidden items, ownership and ammo. Item thresholds need comparison. |
| [`GetBestIdleGoal`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3403) | Partial | [`GetBestIdleGoal`](../../src/game/jkx/jk2mp/BotRoute.cpp#L207) | Scores eligible items against trail cost. Camper type 2 skips random roaming. Native fallback selection differs. |
| [`GetIdealDestination`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3467) | Partial | [`GetIdealDestination`](../../src/game/jkx/jk2mp/ai/Bot.cpp#L71) | Preserve item retreat during the direction hold across brief occlusion and crossing 400 units. Hazard escape remains open. |
| [`CommanderBotCTFAI`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3743) | Open | — | No verified FFA equivalent assigned. |
| [`CommanderBotSagaAI`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3908) | Open | — | No verified FFA equivalent assigned. |
| [`BotDoTeamplayAI`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3973) | Open | — | No verified FFA equivalent assigned. |
| [`CommanderBotTeamplayAI`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3987) | Open | — | No verified FFA equivalent assigned. |
| [`CommanderBotAI`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4080) | Open | — | No verified FFA equivalent assigned. |
| [`MeleeCombatHandling`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4096) | Partial | [`jkxOutcastBot::StandardBotAI`](../../src/game/jkx/jk2mp/ai/Bot.cpp#L135) | Baton has a short-range input path. Full melee footwork open. |
| [`SaberCombatHandling`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4180) | Partial | [`jkxOutcastBot::StandardBotAI`](../../src/game/jkx/jk2mp/ai/Bot.cpp#L135) | Player controller owns contact and playback. Bot distance and throw requests are partial. |
| [`BotWeaponCanLead`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4375) | Decision | [`BotWeaponCanLead`](../../src/game/jkx/jk2mp/ai/BotTactics.h#L133) | Per-slot factors selected for supported weapons. Zero disables lead. |
| [`BotAimLeading`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4411) | Partial | [`BotAimLeading`](../../src/game/jkx/jk2mp/ai/Bot.cpp#L101) | Uses capped velocity sum and normalized Q4 velocity. Aim point follows native visibility samples. |
| [`BotAimOffsetGoalAngles`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4490) | Partial | [`jkxOutcastBot::StandardBotAI`](../../src/game/jkx/jk2mp/ai/Bot.cpp#L135) | Profile spread and revenge scale apply. Timing remains approximate. |
| [`ShouldSecondaryFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4606) | Partial | [`ShouldSecondaryFire`](../../src/game/jkx/jk2mp/ai/BotTactics.h#L156) | Range and charge thresholds exercised. Last valid lock handling differs. |
| [`CombatBotAI`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4686) | Partial | [`CombatBotAI`](../../src/game/jkx/jk2mp/ai/Bot.cpp#L111) | Submits primary and secondary commands. Explosive threat handling incomplete. |
| [`BotFallbackNavigation`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4826) | Native | [`rvBot::RecoverToNavMesh`](../../src/game/bots/Bot.cpp#L2921) | Q4 handles recovery onto the navigation mesh. |
| [`BotTryAnotherWeapon`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4869) | Open | — | No verified FFA equivalent assigned. |
| [`BotWeaponSelectable`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4902) | Partial | [`jkxBotCombat::BotSelectIdealWeapon`](../../src/game/jkx/jk2mp/ai/BotCombat.cpp#L81) | Ownership and ammunition filter choices. |
| [`BotSelectIdealWeapon`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4913) | Partial | [`jkxBotCombat::BotSelectIdealWeapon`](../../src/game/jkx/jk2mp/ai/BotCombat.cpp#L81) | Preferences and ranges use converted JKB data. Full situational overrides pending. |
| [`BotSelectChoiceWeapon`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5001) | Open | — | No verified FFA equivalent assigned. |
| [`BotSelectMelee`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5038) | Open | — | No verified FFA equivalent assigned. |
| [`GetLoveLevel`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5052) | Open | — | No verified FFA equivalent assigned. |
| [`BotLovedOneDied`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5099) | Partial | [`jkxBotPersonality::BotDeathNotify`](../../src/game/jkx/jk2mp/ai/BotPersonality.cpp#L138) | Relationships influence reactions to kills. Group specifics incomplete. |
| [`BotDeathNotify`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5176) | Partial | [`jkxBotPersonality::BotDeathNotify`](../../src/game/jkx/jk2mp/ai/BotPersonality.cpp#L138) | Death attribution and reaction groups use server slots. |
| [`StrafeTracing`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5202) | Open | — | No verified FFA equivalent assigned. |
| [`PrimFiring`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5250) | Open | — | No verified FFA equivalent assigned. |
| [`KeepPrimFromFiring`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5267) | Open | — | No verified FFA equivalent assigned. |
| [`AltFiring`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5284) | Open | — | No verified FFA equivalent assigned. |
| [`KeepAltFromFiring`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5301) | Open | — | No verified FFA equivalent assigned. |
| [`CheckForFriendInLOF`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5318) | Open | — | No verified FFA equivalent assigned. |
| [`BotScanForLeader`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5365) | Open | — | No verified FFA equivalent assigned. |
| [`BotReplyGreetings`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5397) | Open | — | No verified FFA equivalent assigned. |
| [`CTFFlagMovement`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5425) | Open | — | No verified FFA equivalent assigned. |
| [`BotCheckDetPacks`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5503) | Missing | — | No intentional detpack trap decision. |
| [`BotUseInventoryItem`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5556) | Partial | [`UseInventoryItem`](../../src/game/jkx/jk2mp/ai/Bot.cpp#L14) | Shared player impulses for medpac, seeker, shield and sentry. Full use arbitration open. |
| [`BotSurfaceNear`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5600) | Open | — | No verified FFA equivalent assigned. |
| [`BotWeaponBlockable`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5621) | Open | — | No verified FFA equivalent assigned. |
| [`StandardBotAI`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5647) | Partial | [`jkxOutcastBot::StandardBotAI`](../../src/game/jkx/jk2mp/ai/Bot.cpp#L135) | FFA combat and navigation have one tactical owner. Other modes deferred. |
| [`BotAIStartFrame`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L6935) | Native | [`rvBotManager::Think`](../../src/game/bots/Bot.cpp#L12960) | Native server invokes active bots per frame. |
| [`BotAISetup`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L7005) | Native | [`rvBotManager::Init`](../../src/game/bots/Bot.cpp#L10532) | Native manager lifetime. |
| [`BotAIShutdown`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L7047) | Native | [`rvBotManager::Shutdown`](../../src/game/bots/Bot.cpp#L10579) | Native manager shutdown. |

## ai_util

| Retail definition | Status | JKX entry or comparison point | Evidence and limits |
|---|---|---|---|
| [`B_TempAlloc`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L14) | Open | — | No verified FFA equivalent assigned. |
| [`B_TempFree`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L19) | Open | — | No verified FFA equivalent assigned. |
| [`B_Alloc`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L25) | Open | — | No verified FFA equivalent assigned. |
| [`B_Free`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L82) | Open | — | No verified FFA equivalent assigned. |
| [`B_InitAlloc`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L133) | Open | — | No verified FFA equivalent assigned. |
| [`B_CleanupAlloc`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L142) | Open | — | No verified FFA equivalent assigned. |
| [`GetValueGroup`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L160) | Open | — | No verified FFA equivalent assigned. |
| [`GetPairedValue`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L236) | Open | — | No verified FFA equivalent assigned. |
| [`BotDoChat`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L328) | Partial | [`jkxBotPersonality::BotDoChat`](../../src/game/jkx/jk2mp/ai/BotPersonality.cpp#L113) | Personality probability and substitutions schedule native chat. |
| [`ParseEmotionalAttachments`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L517) | Partial | [`BotPersonality`](../../src/tools/q3converter/Q3Convert.cpp#L24596) | Converts relationship pairs. Runtime checks active slots. |
| [`ReadChatGroups`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L574) | Partial | [`BotPersonality`](../../src/tools/q3converter/Q3Convert.cpp#L24596) | Preserves selectable chat groups in declarations. |
| [`BotUtilizePersonality`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L614) | Partial | [`BotPersonality`](../../src/tools/q3converter/Q3Convert.cpp#L24596) | Converts JKB settings. Some tactics do not consume all preferences. |

## ai_wpnav

| Retail definition | Status | JKX entry or comparison point | Evidence and limits |
|---|---|---|---|
| [`GetFlagStr`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L19) | Open | — | No verified FFA equivalent assigned. |
| [`G_TestLine`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L206) | Open | — | No verified FFA equivalent assigned. |
| [`BotWaypointRender`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L218) | Open | — | No verified FFA equivalent assigned. |
| [`TransferWPData`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L343) | Open | — | No verified FFA equivalent assigned. |
| [`CreateNewWP`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L365) | Open | — | No verified FFA equivalent assigned. |
| [`CreateNewWP_FromObject`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L394) | Open | — | No verified FFA equivalent assigned. |
| [`RemoveWP`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L447) | Open | — | No verified FFA equivalent assigned. |
| [`RemoveWP_InTrail`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L475) | Open | — | No verified FFA equivalent assigned. |
| [`CreateNewWP_InTrail`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L543) | Open | — | No verified FFA equivalent assigned. |
| [`TeleportToWP`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L618) | Open | — | No verified FFA equivalent assigned. |
| [`WPFlagsModify`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L662) | Open | — | No verified FFA equivalent assigned. |
| [`NotWithinRange`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L673) | Open | — | No verified FFA equivalent assigned. |
| [`NodeHere`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L688) | Open | — | No verified FFA equivalent assigned. |
| [`CanGetToVector`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L712) | Open | — | No verified FFA equivalent assigned. |
| [`CanGetToVectorTravel`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L726) | Open | — | No verified FFA equivalent assigned. |
| [`ConnectTrail`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L782) | Open | — | No verified FFA equivalent assigned. |
| [`OpposingEnds`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1059) | Open | — | No verified FFA equivalent assigned. |
| [`DoorBlockingSection`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1075) | Open | — | No verified FFA equivalent assigned. |
| [`RepairPaths`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1122) | Open | — | No verified FFA equivalent assigned. |
| [`OrgVisibleCurve`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1164) | Open | — | No verified FFA equivalent assigned. |
| [`CanForceJumpTo`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1187) | Open | — | Only used by the retail editor to generate new neighbors at save time. JKX loads authored shortcuts. |
| [`CalculatePaths`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1261) | Open | — | No verified FFA equivalent assigned. |
| [`GetObjectThatTargets`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1347) | Open | — | No verified FFA equivalent assigned. |
| [`CalculateSagaGoals`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1366) | Open | — | No verified FFA equivalent assigned. |
| [`GetNearestVisibleWPToItem`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1448) | Partial | [`NearestVisible`](../../src/game/jkx/jk2mp/BotRoute.cpp#L97) | Uses item origin, height tolerance and native clearance. |
| [`CalculateWeightGoals`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1489) | Partial | [`AssociateItems`](../../src/game/jkx/jk2mp/BotRoute.cpp#L117) | Associates eligible arena items with converted authored goals. |
| [`CalculateJumpRoutes`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1584) | Partial | [`JumpRequirement`](../../src/game/jkx/jk2mp/ai/BotTactics.h#L94) | Flagged rises over 128 from either ordered neighbor get the FJSR exclusion unless explicitly overridden. |
| [`LoadPathData`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1638) | Partial | [`jkxBotRoute::LoadPathData`](../../src/game/jkx/jk2mp/BotRoute.cpp#L576) | Reads converted identities and links. Source file parsing is offline. |
| [`FlagObjects`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1883) | Open | — | No verified FFA equivalent assigned. |
| [`SavePathData`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L2002) | Open | — | No verified FFA equivalent assigned. |
| [`LoadPath_ThisLevel`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L2132) | Open | — | No verified FFA equivalent assigned. |
| [`GetClosestSpawn`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L2182) | Open | — | No verified FFA equivalent assigned. |
| [`GetNextSpawnInIndex`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L2216) | Open | — | No verified FFA equivalent assigned. |
| [`AcceptBotCommand`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L2258) | Open | — | No verified FFA equivalent assigned. |

## g_bot

| Retail definition | Status | JKX entry or comparison point | Evidence and limits |
|---|---|---|---|
| [`trap_Cvar_VariableValue`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L35) | Open | — | No verified FFA equivalent assigned. |
| [`G_ParseInfos`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L49) | Open | — | No verified FFA equivalent assigned. |
| [`G_LoadArenasFromFile`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L105) | Partial | [`ReadJK2Arena`](../../src/tools/q3converter/Q3Convert.cpp#L11498) | Arena metadata enters the native converter. |
| [`G_GetMapTypeBits`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L128) | Open | — | No verified FFA equivalent assigned. |
| [`G_DoesMapSupportGametype`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L162) | Partial | [`PublishJK2Arena`](../../src/tools/q3converter/Q3Convert.cpp#L11657) | Converted arena declarations expose supported modes only. |
| [`G_RefreshNextMap`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L207) | Open | — | No verified FFA equivalent assigned. |
| [`G_LoadArenas`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L286) | Open | — | No verified FFA equivalent assigned. |
| [`G_GetArenaInfoByMap`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L329) | Open | — | No verified FFA equivalent assigned. |
| [`PlayerIntroSound`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L347) | Open | — | No verified FFA equivalent assigned. |
| [`G_AddRandomBot`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L372) | Partial | [`jkxBotPersonality::Select`](../../src/game/jkx/jk2mp/ai/BotPersonality.cpp#L13) | Automatic population uses the converted roster. |
| [`G_RemoveRandomBot`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L442) | Native | [`rvBotManager::PickBotToRemove`](../../src/game/bots/Bot.cpp#L12530) | Native population manager chooses removal. |
| [`G_CountHumanPlayers`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L471) | Open | — | No verified FFA equivalent assigned. |
| [`G_CountBotPlayers`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L497) | Native | [`rvBotManager::NumBots`](../../src/game/bots/Bot.cpp#L11294) | Native slot accounting. |
| [`G_CheckMinimumPlayers`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L532) | Native | [`rvBotManager::CheckMinPlayers`](../../src/game/bots/Bot.cpp#L12468) | Native minimum population policy. |
| [`G_CheckBotSpawn`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L620) | Open | — | No verified FFA equivalent assigned. |
| [`AddBotToSpawnQueue`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L649) | Open | — | No verified FFA equivalent assigned. |
| [`G_RemoveQueuedBotBegin`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L673) | Open | — | No verified FFA equivalent assigned. |
| [`G_BotConnect`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L690) | Native | [`rvBotManager::AddBot`](../../src/game/bots/Bot.cpp#L11561) | Native server connects the allocated slot. |
| [`G_AddBot`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L714) | Partial | [`rvBotManager::AddBot`](../../src/game/bots/Bot.cpp#L11561) | Named or automatic profiles. Spawn queue exceptions outstanding. |
| [`Svcmd_AddBot_f`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L907) | Partial | [`rvBotManager::AddBot`](../../src/game/bots/Bot.cpp#L11561) | Explicit name and skill reach the native manager. |
| [`Svcmd_BotList_f`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L966) | Open | — | No verified FFA equivalent assigned. |
| [`G_SpawnBots`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L1001) | Open | — | No verified FFA equivalent assigned. |
| [`G_LoadBotsFromFile`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L1059) | Partial | [`ExportBotRoster`](../../src/tools/q3converter/Q3Convert.cpp#L24791) | Reads the retail list until the stop marker. |
| [`G_LoadBots`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L1087) | Partial | [`ExportBotRoster`](../../src/tools/q3converter/Q3Convert.cpp#L24791) | Generates 28 selectable identities from effective archives. |
| [`G_GetBotInfoByNumber`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L1130) | Open | — | No verified FFA equivalent assigned. |
| [`G_GetBotInfoByName`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L1144) | Partial | [`jkxBotPersonality::Find`](../../src/game/jkx/jk2mp/ai/BotPersonality.cpp#L6) | Resolves converted profiles by name. |
| [`G_InitBots`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L1167) | Open | — | No verified FFA equivalent assigned. |

## Remaining files

Every definition in these files is open in this pass. The CSV includes individual rows.

| File | Open |
|---|---:|
| [botlib/be_aas_bspq3.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_bspq3.cpp) | 21 |
| [botlib/be_aas_cluster.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_cluster.cpp) | 28 |
| [botlib/be_aas_debug.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_debug.cpp) | 19 |
| [botlib/be_aas_entity.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_entity.cpp) | 15 |
| [botlib/be_aas_file.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_file.cpp) | 8 |
| [botlib/be_aas_main.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_main.cpp) | 17 |
| [botlib/be_aas_move.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_move.cpp) | 19 |
| [botlib/be_aas_optimize.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_optimize.cpp) | 8 |
| [botlib/be_aas_reach.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_reach.cpp) | 53 |
| [botlib/be_aas_route.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_route.cpp) | 51 |
| [botlib/be_aas_routealt.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_routealt.cpp) | 4 |
| [botlib/be_aas_sample.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_aas_sample.cpp) | 28 |
| [botlib/be_ai_char.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_char.cpp) | 19 |
| [botlib/be_ai_chat.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_chat.cpp) | 60 |
| [botlib/be_ai_gen.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_gen.cpp) | 2 |
| [botlib/be_ai_goal.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_goal.cpp) | 43 |
| [botlib/be_ai_move.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_move.cpp) | 67 |
| [botlib/be_ai_weap.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_weap.cpp) | 14 |
| [botlib/be_ai_weight.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ai_weight.cpp) | 24 |
| [botlib/be_ea.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_ea.cpp) | 34 |
| [botlib/be_interface.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_interface.cpp) | 16 |
| [botlib/l_crc.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_crc.cpp) | 5 |
| [botlib/l_libvar.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_libvar.cpp) | 13 |
| [botlib/l_log.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_log.cpp) | 7 |
| [botlib/l_memory.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_memory.cpp) | 21 |
| [botlib/l_precomp.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_precomp.cpp) | 82 |
| [botlib/l_script.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_script.cpp) | 38 |
| [botlib/l_struct.cpp](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/l_struct.cpp) | 9 |
| [cgame/cg_consolecmds.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_consolecmds.c) | 36 |
| [cgame/cg_drawtools.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_drawtools.c) | 24 |
| [cgame/cg_effects.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_effects.c) | 22 |
| [cgame/cg_ents.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_ents.c) | 28 |
| [cgame/cg_info.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_info.c) | 5 |
| [cgame/cg_light.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_light.c) | 3 |
| [cgame/cg_localents.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_localents.c) | 21 |
| [cgame/cg_main.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_main.c) | 56 |
| [cgame/cg_marks.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_marks.c) | 28 |
| [cgame/cg_players.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_players.c) | 53 |
| [cgame/cg_playerstate.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_playerstate.c) | 8 |
| [cgame/cg_saga.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_saga.c) | 5 |
| [cgame/cg_servercmds.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_servercmds.c) | 25 |
| [cgame/cg_snapshot.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_snapshot.c) | 7 |
| [cgame/cg_syscalls.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_syscalls.c) | 156 |
| [cgame/cg_turret.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_turret.c) | 2 |
| [cgame/cg_view.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_view.c) | 33 |
| [cgame/cg_weaponinit.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weaponinit.c) | 1 |
| [cgame/fx_blaster.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_blaster.c) | 4 |
| [cgame/fx_bowcaster.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_bowcaster.c) | 4 |
| [cgame/fx_bryarpistol.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_bryarpistol.c) | 9 |
| [cgame/fx_demp2.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_demp2.c) | 5 |
| [cgame/fx_disruptor.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_disruptor.c) | 6 |
| [cgame/fx_flechette.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_flechette.c) | 4 |
| [cgame/fx_force.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_force.c) | 1 |
| [cgame/fx_heavyrepeater.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_heavyrepeater.c) | 6 |
| [cgame/fx_rocketlauncher.c](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_rocketlauncher.c) | 4 |
| [game/bg_lib.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_lib.c) | 35 |
| [game/bg_misc.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_misc.c) | 29 |
| [game/bg_panimate.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c) | 34 |
| [game/g_active.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_active.c) | 23 |
| [game/g_arenas.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_arenas.c) | 1 |
| [game/g_client.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c) | 32 |
| [game/g_cmds.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_cmds.c) | 44 |
| [game/g_combat.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c) | 28 |
| [game/g_items.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_items.c) | 45 |
| [game/g_log.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_log.c) | 33 |
| [game/g_main.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_main.c) | 39 |
| [game/g_mem.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mem.c) | 3 |
| [game/g_misc.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_misc.c) | 42 |
| [game/g_missile.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_missile.c) | 9 |
| [game/g_mover.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mover.c) | 51 |
| [game/g_object.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_object.c) | 5 |
| [game/g_saga.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_saga.c) | 11 |
| [game/g_session.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_session.c) | 5 |
| [game/g_spawn.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_spawn.c) | 13 |
| [game/g_svcmds.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_svcmds.c) | 11 |
| [game/g_syscalls.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_syscalls.c) | 211 |
| [game/g_target.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_target.c) | 28 |
| [game/g_team.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_team.c) | 36 |
| [game/g_trigger.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_trigger.c) | 21 |
| [game/g_utils.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c) | 42 |
| [game/q_math.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/q_math.c) | 60 |
| [game/q_shared.c](../../.tmp/references/Jedi-Outcast/CODE-mp/game/q_shared.c) | 53 |
| [game/q_shared.h](../../.tmp/references/Jedi-Outcast/CODE-mp/game/q_shared.h) | 34 |
| [ui/ui_atoms.c](../../.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_atoms.c) | 23 |
| [ui/ui_force.c](../../.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_force.c) | 13 |
| [ui/ui_gameinfo.c](../../.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_gameinfo.c) | 9 |
| [ui/ui_main.c](../../.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_main.c) | 161 |
| [ui/ui_shared.c](../../.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_shared.c) | 283 |
| [ui/ui_syscalls.c](../../.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_syscalls.c) | 97 |

## Refresh

Run `python tools/jkx/gameplay_inventory.py` first. Edit the [review rules](../../tools/jkx/jk2mp_crosswalk.txt), then run `python tools/jkx/jk2mp_crosswalk.py --write`. Run without the flag to check the report. Both modes export `.tmp/jk2mp-crosswalk.csv`. Recheck decisions when bodies or callers change. The generator validates coverage and links only.
