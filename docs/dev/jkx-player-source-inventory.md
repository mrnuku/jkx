# Outcast and JKX player movement and pose

## XC2 shared prerequisites

Academy MP restores the server’s script hull before command replay. Noclip, death and spectators retain their own masks. Match pause extends the hacking deadline without changing the base duration. The native policy fixture checks authority, the separate reveal and collision values, and interruption timing. See [network checks](jkx-network-source-inventory.md#xc2-shared-prerequisites).

## L4 arena jump identity

Both arenas serialize the same five-bit move. Keep the ordinal assertions,
height table and pose predicates together in [JumpMove.h](../../src/game/jkx/mp/JumpMove.h).
Academy added wall and rebound choices in `c3337431b` and lateral launches
in `a58ba9cff`. The classifier reads an identity. The Academy wall probe
still decides eligibility and Outcast retains its kick contact guard.

## Shared SP acceleration and motion

### Terrain, gait and Academy footfalls

Both SP versions of `PM_GroundTraceMissed` probe 64 units before replacing locomotion with a fall. JKX keeps Q4's walkable support for landing and fall bookkeeping. A stationary drop beyond step height uses the airborne pose even within that probe. This is a JKX distinction for unsupported idle actors. The Pit fixture's 36.25-unit reset previously showed `BOTH_STAND1` at −140.8 units/s. The corrected reset showed `BOTH_INAIR1` during descent and `BOTH_LAND1` at touchdown. MP prediction is separate.

On 2026-12-17, walking forward from the Yavin1b stream save produced seven landing sounds before the correction and none after. The walk and run crossed from stone to shallow water. The muted Vulkan mixer trace recorded all four cues. The native converter binds humanoid `AEV_FOOTSTEP` offsets from Academy's animevents.cfg as one-based Q4 frame commands. [PlayerFootsteps](../../src/game/jkx/gamesys/Footstep.inl "PlayerFootsteps") handles gait and depth including open water patches. [BobCycle](../../src/game/Player.cpp "idPlayer::BobCycle") retains stride and AI alerts. The six character families passed the declaration audit. Deep wading, material-specific dry sounds beyond the stone default and non-gait events remain unqualified.

On Kejim Post the generator force-field stairs combine player clip ramps with separate solid treads. [ClearPose](../../src/game/IK.cpp "idIK_Walk::ClearPose") removes overrides between samples while retaining support history. The SP player blends the vertical terrain adjustment independently of the animated stride and ankle contacts. On the two uphill sections, an 8-unit change in the requested pelvis correction produced first-frame changes of 1.44 and 1.30 units. Both sections retained `BOTH_WALK1`. Reproduce with `tools/tests/jkx_player_gait.py <Q4-root> --render-api vulkan --stairs`.

P02 covers ordinary on-foot command integration. Both releases and the pinned OpenJK paths scale the normalized ground wish vector, then select air acceleration on slick ground or during knockback. The retail low-control test also includes timed no-friction. The SDK test has no such third input. Following the hilt shove through SaberMoveController shows that a player already receives SetKnockBack(200, true), which suppresses friction and selects low control. NPCs use saberShoveUntil. A missing flag name therefore does not prove a missing player shove. Other producers need separate review. Academy vehicle and wind paths are outside this comparison.

Air movement normalizes horizontal input without applying the computed command scale. [AirWishSpeed](../../src/game/jkx/sp/MovementSpeed.h "AirWishSpeed") translates the run button to Raven command magnitudes and increases reverse input by 1.35. Both retail trees conditionally check jumping in air. The SDK delegates jump control elsewhere. AirMove now checks [GroundSlideOkay](../../src/game/jkx/sp/MovementSpeed.h "GroundSlideOkay") before projecting velocity along a steep plane. Both releases exempt rising lateral wall runs and their stop clips on upward-facing planes. Academy adds the vertical run start, three leap clips and four directional rebounds. Wall holds remain eligible for clipping. The native sweep fixture checks vertical speed and normal boundaries plus both title decisions. Collision resolution remains in Q4 SlideMove. Live input alone does not establish a matching plane normal at contact.

The first 2026-12-16 run used an older DLL and is withdrawn. After staging from builddir/content/jkx and matching the linked module hash (477ba3d1c prefix), the Release module passed all 27 Pit cases in force_jump_runtime.py. Yavin1b recorded a right rebound (154.7 units of rise), left wall-run dismount (112.2) and Speed leap (128.9), each reaching its landing clip. These are locomotion regressions. The normal and velocity thresholds are verified by the native fixture.

## Classic Outcast multiplayer HUD

December 13 qualification. Two-client Pit MP FFA and impaired Duel rendered Classic and Stock, two scoreboard rows and scaled dials. The SP gauge fixture produced eight fresh Pit and Yavin1b captures. See [loopback evidence and open cases](jkx-mp-sourcemap.md#loopback-evidence-december-13-2026).

The Classic scoreboard reads the native ranked and unranked lists, local highlight, ping and minutes. Team grouping uses session teams and carrier labels use native flag state. The tournament bracket and retail awards remain unqualified.

Native Q4 HUD publications feed Classic clocks, score gaps, respawn, chat, vote and frag rows. Source integration is partial. No extra snapshot fields. The Release module linked before live qualification.

Player presentation is partial. JK2MP uses the shared Outcast dials, predicted Force and style, sighted player labels, holdable icons and lock feedback. Release linked with LLVM 23.1.7. Live visibility and input still require qualification.

JK2MP dispatch now bypasses the campaign gate only for Classic presentation. The viewed multiplayer actor supplies replicated Force and style. Campaign message lights, datapad and boss state stay out of multiplayer. LLVM 23 Release module linked. Live overlay qualification pending.

Source audit. The campaign gate excludes JK2MP. Outcast health, armor, ammo ticks, stance images, seven power icons, selector strips, zoom and crosshair assets already exist. Match text, status icons and scoreboard ownership require separate MP paths. Preserve native announcements, font localization and input. Check presentation independently of weapon and Force simulation.

[JK2MP function crosswalk](../../tools/jkx/jk2mp_crosswalk.txt)

## Wall flip impact

ForceKickFlip follows JK2MP g_active.c ClientThink_real. A surviving target who is not already down receives a knockdown roll before the server selects one of four impact sounds. Both roll outcomes passed impaired loopback.

## JK2MP remote strike channels

A remote windup can advance before the movement command arrives. When replay reaches the start of that speculative strike with movement, release the matching leg pose to normal locomotion. Preserve full-body attacks and other channel owners. The mutual test checks actual torso samples, binding count, correction times and cleanup on late confirmation.

## JK2MP personal sentry

G_ItemUsable and GENCMD_USE_SENTRY check possession and prevent simultaneous deployments. CheckPlacement uses a native player-solid trace for the retail 8-unit half-width and 24-unit height. It checks the starting volume and the full 80-unit path for a 64-unit placement. A failed request retains the item. BG_CanItemBeGrabbed tests possession separately, so a replacement item can be carried while the first is deployed. The two-client test uses a one-second map pickup respawn for this case. The default is 60 seconds.

## JK2MP electrobinocular dispatch

g_client.c clears the holdable inventory at spawn despite the equipment comment in bg_misc.c. item_binoculars uses the retail binoculars.md3 already exported under the SP model name light_amp_goggles. GENCMD_USE_ELECTROBINOCULARS maps to impulse 61. ItemUse_Binoculars rejects a busy weapon, a saber and existing scope zoom. PM_BeginWeaponChange drops zoom. The item survives use. The JKX MP player owns these decisions. Its presentation uses Q4 interpolation for the 40 degree target and 100 ms zoom out. The SP battery and adjustable zoom remain separate. Native assertions cover eligibility. The impaired fixture covers both inventory states, switching and scope exclusion.

## JK2MP medpac

GENCMD_USE_BACTA in g_active.c and G_ItemUsable in bg_pmove.c separate possession from eligibility. The MP player starts empty. PickupMedPack grants one on the server. UseMedPack rejects dead, spectator, mounted, full and empty cases. The native tests cover unavailable, dead, full, missing health and the 100 HP cap from g_items.c. Live --bacta verified full, injured and depleted states. The Outcast SP command retains its own heal amount.

## JK2MP full-body get-up

bg_pmove.c:3257 selects BOTH_GETUP1, BOTH_FORCE_GETUP_B1 or BOTH_FORCE_GETUP_B3. BeginMove owns the transition, native physics integrates the rise and the JKX full-body pose binds both channels. The staged --getup checks compare real leg and torso names on all three peers, require a blocked early attack and a subsequent legal strike.

## JK2MP wall flip off a player

PM_CheckJump in CODE-mp/game/bg_pmove.c:1074 records a client hit on traced flips, excluding wall runs. ClientThink_real in g_active.c:1545 consumes the kick. CheckGroundJump retains the native trace result through launch. ForceKickFlip applies damage without armor, sets opposing horizontal velocity and vertical speed 200, and requests 1100 ms knockdown on rolls 1–3 of 10. Only authority changes the victim. Private-duel eligibility, delayed kill attribution and the punch sound remain separate dependencies.

## JK2MP ranked jump input

GroundJump, held ascent, the levitation drain and saber throw now use the same server-selected test rank as other Force decisions. Ordinary loadouts still read their actor keys. The --mobility fixture measures height relative to the frame before the jump press after spawn settling. All three ranks landed with matching owner and server apex and expenditure. The retail 96/192/384 limits end powered ascent. Q4 integrates the remaining upward velocity.

## JK2MP smoothed eye position

PredictionErrorDecay stores the smoothed visual origin including the converted model offset. GetEyePosition now removes that oriented offset before adding the physics-relative eye height in JK2MP. The dedicated rocket test initially traced from Z 260.25 on authority and 284.25 locally, missing the opponent. Both traced from 260.25 after correction. The SP and native marine paths retain their existing calculation.

## Independent jump and trigger release

BeginMove masks each rejected input until that input is released. The native policy fixture checks that releasing and pressing fire cannot clear a simultaneous jump veto. The test server injects these vetoes only with cheats, prediction tracing and d_rejectFirstInput enabled.

## JK2MP wall maneuvers

PM_CheckJump and PM_AdjustAngleForWallRun use a 15-unit half-width wall probe. The wider player bounds initially stopped a right run after 96 ms. With retail probe dimensions and native Q4 slow fall, left and right runs each reached Z 384.16 and 75 energy. Front and side flips reached Z 290.89 and 80. The grounded backflip reached Z 273.61 and 85. These are client and server results on the derived Pit fixtures, not a trajectory comparison against Raven. Wall kicks against players and knockdowns still require server-side handling.

## JK2MP levitation pose prediction

PM_CheckJump selects a flip once at normal-height crossing. BeginMove records the direction, command time and channel ownership, and remote players consume the snapshot through the existing body animator. Rank-two E-11 fixture --flips --clients 2 with 50 ms latency, 10 ms jitter and 2% loss showed left, right, forward and backward diagonal starts at 20336, 21792, 23104 and 24416 ms on all three endpoints. All 158 owner, 158 authority and 80 observer samples matched the requested leg and torso clips. Minimum energy 89 and apex Z 299.70 matched. The separate contact fixture ended at 74 health on server and victim. Weapon-busy and velocity-only selections still need live checks.

[`ForceJumpVelocity`](../../src/game/jkx/mp/Jump.h "ForceJumpVelocity") selects MP ascent speed from held input, upward speed, height above takeoff, Force rank and available power. Q4 integrates the resulting vertical speed.

[JK2MP ascent](../../src/game/jkx/mp/Movement.h) is integrated through the network player. See [runtime checks](jkx-mp-sourcemap.md).

## JK2MP ascent replay

One local client and the dedicated server activated levitation on frame 517, reached Z 400.71 from 192.25 and spent 10 energy. The client ran 475 replay ticks. Native rank 0-3 cost and release checks and the five-test JKX suite passed. Directional acrobatics and missing MP animation bindings remain open.

## Multiplayer prediction ownership

JK2MP PM_CheckJump uses takeoff height, command time and held input. The height limits are 32/96/192/384 units. Q4 supplies ground contacts and integration. Academy PM_CheckJump has additional wall and vehicle restrictions. Verify them before sharing acrobatic decisions.

[Gameplay inventory](jkx-sourcemap.md#subsystems) · [SP evidence](jkx-sp-sourcemap.md)

Source comparison against OpenJK 260c59c2. Read each row from the retail decision to the JKX owner. Runtime status is recorded separately.

| ID | Outcast SP | JKX | State and execution |
|---|---|---|---|
| P01 | [`ClientThink_real`](../../references/OpenJK/codeJK2/game/g_active.cpp#L1983) | [`idPlayer::Think`](../../src/game/Player.cpp "idPlayer::Think"), [`idPlayer::Move`](../../src/game/Player.cpp "idPlayer::Move") | The player consumes usercmd each frame. JKX applies restrictions to moveInput while preserving usercmd for weapon and gesture decisions. Q4 owns physics integration. |
| P02 | [`PM_WalkMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1854), [`PM_AirMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1735) | [`idPhysics_Player::WalkMove`](../../src/game/physics/Physics_Player.cpp "idPhysics_Player::WalkMove"), [`idPhysics_Player::AirMove`](../../src/game/physics/Physics_Player.cpp "idPhysics_Player::AirMove") | Native equivalent. Forward and right are command axes. Physics velocity is in world units per second. Ground contacts determine movement mode. |
| P03 | [`PM_CheckJump`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L600) | [`ExtendForceJump`](../../src/game/jkx/sp/ForceJump.inl "ExtendForceJump"), [`UpdateAcrobatics`](../../src/game/jkx/sp/ForceJump.inl "UpdateAcrobatics") | Held ascent uses rank, energy and velocity. Camera and weapon eligibility gate acrobatics. Jump pose expiry is an absolute game time in ms. |
| P04 | [`PM_TryRoll`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2370) | [`TryRoll`](../../src/game/jkx/sp/Roll.inl "TryRoll") | Running crouch and landing share a 192-unit hull sweep and a 256-unit drop check. roll_direction indexes local clips. roll_until is a deadline. See the eligibility difference below. |
| P05 | [`PM_CrashLand`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2514), [`PM_GetLandingAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2293) | [`idPlayer::CrashLand`](../../src/game/Player.cpp "idPlayer::CrashLand"), [`LandFromJump`](../../src/game/jkx/sp/ForceJump.inl "LandFromJump") | Q4 resolves support and fall damage. The landing clip follows the air direction and the interrupted pose. |
| P06 | [`PM_Footsteps`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4862) | [`idPlayer::BobCycle`](../../src/game/Player.cpp "idPlayer::BobCycle"), [`idPlayer::BodyLegClip`](../../src/game/jkx/gamesys/PlayerAnimation.inl "idPlayer::BodyLegClip"), [`PlayerFootstepAlert`](../../src/game/jkx/ai/AlertEvents.cpp "PlayerFootstepAlert") | Stride, leg clip and the AI hearing event have separate consumers. An animation change alone does not demonstrate audible cadence. |

## Limits and verification

Baseline Move gated rolls on ordinary zoom but did not check all three optics flags or the saber startup move. Retail also bypasses the clearance trace for a live player enemy. The original audit missed the existing spawn-ID handle maintained by UpdatePlayerLookEnemy. See the shared correction below. Test both start paths, diagonal input and ledges.

P04 correction. Both entry paths now reject a new roll during a cut, startup, special torso animation, spinning legs or an active optic. The seven starts, all cuts, ready, recovery and independent vetoes are covered by SaberSweepTest. This tests the decision, not live clip timing.

## Additional responsibility checks

These are source comparisons. An entry naming a native service identifies where execution occurs. It does not qualify every caller or asset.

| ID | Outcast | JKX or SDK | Decision and limits |
|---|---|---|---|
| PX01 | [`PM_SaberInAttack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L606) | [`idDeclModelDef::LoadAnimationLibrary`](../../src/game/anim/Anim_Blend.cpp "idDeclModelDef::LoadAnimationLibrary"), [`idDeclModelDef::Parse`](../../src/game/anim/Anim_Blend.cpp "idDeclModelDef::Parse"), [`idDeclModelDef::RebuildAnimHashes`](../../src/game/anim/Anim_Blend.cpp "idDeclModelDef::RebuildAnimHashes") | Native dependency for animation-driven decisions. The default_imperial_model inherits base_security_officer_model, then replaces its mesh. Removing parent library clips invalidates both name-to-index chains. Rebuild once after the removals, before parsing overrides or querying clips. The officer fixture exercises this load. Neither clip numbers in the source files nor saved actor fields change. |

## Additional responsibility checks

These are source comparisons. An entry naming a native service identifies where execution occurs. It does not qualify every caller or asset.

| ID | Outcast | JKX or SDK | Decision and limits |
|---|---|---|---|
| PX02 | [`G_ParseAnimationFile`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L348), [`PM_SetAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2716) | [`idMD5Anim::ConvertTimeToFrame`](../../src/game/anim/Anim.cpp "idMD5Anim::ConvertTimeToFrame"), [`idAnim::LoadLibraryAnim`](../../src/game/anim/Anim_Blend.cpp "idAnim::LoadLibraryAnim") | Native animation equivalent. The lazy loader supplies sourceLoopFrames. Infinite cycles with a nonnegative loop count repeat the tail, with zero meaning the whole clip. Source frame counts and playback time in milliseconds are different quantities. |
| PX03 | [`BG_G2SetBoneAngles`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L45) | [`idIK_Walk::Evaluate`](../../src/game/IK.cpp "idIK_Walk::Evaluate"), [`idIK_Walk::ClearJointMods`](../../src/game/IK.cpp "idIK_Walk::ClearJointMods") | JKX enhancement. Native walk IK owns grounded leg adjustments. Clearing joint modifications must follow animation ownership changes. This is separate from view angles and collision bounds. |
| PX04 | [`G_RunMover`](../../references/OpenJK/codeJK2/game/g_mover.cpp#L557) | [`idPhysics_Monster::SetPushed`](../../src/game/physics/Physics_Monster.cpp "idPhysics_Monster::SetPushed") | A dormant monster skips physics evaluation. The translated hull must not integrate the same push again on wake. This Q4 safeguard is independent of route selection. |

## Academy comparison

Outcast [`PM_JumpForDir`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L543) and Academy [`PM_JumpForDir`](../../references/OpenJK/code/game/bg_pmove.cpp#L1007). Common for directional jump selection. Forward/back precedes strafe. Charged acrobatics require a separate comparison. Source review only.

UsesJediMovementBounds selects the common single-player hull and view conventions. Title checks use resolved mission identity for world services, actor and weapon identity for held and launched saber paths. Existing score, presentation library, security and specialized droid content remains Outcast-only. This does not qualify Academy acrobatics.

### Shared directional jump selection · 2026-12-12

Both SP versions of `PM_JumpForDir` test forward, back, right and left in that order. Both use 420/590/840 charged strength and 96/192/384 nominal height in their respective wp_saber tables. [DirectionalJumpClip](../../src/game/jkx/gamesys/Jump.h) is shared by the player and Jedi takeoff selector. AI rank still owns flip eligibility. This is a source comparison. The title diagnostic now emits mission, effective actor and model independently. Outcast-only droid and turret spawns check their resolved identity, including a mouse created by its spawner.

### Yavin dependency audit · 2026-12-12

Academy [startgame](../../references/OpenJK/code/ui/ui_main.cpp#L1066) loads yavin1. Both maps have the same player start, with separate setup runners. A spawn test alone cannot establish campaign progression. [Source evidence](jkx-sp-sourcemap.md#academy-mission-dependencies). Runtime pending.

### Classic presentation ownership

jkxClassicHud selects Classic using CampaignTitle and cg_hudStyle. Movement bounds and individual actor overrides no longer select the interface. jkxDatapad owns campaign page selection and mission rows. Stock rendering stays in idPlayer. SP dispatch is source-reviewed. MP overlays remain deferred.

### Academy graphical HUD

DrawHUDJK3 draws signed Academy menu rectangles and four tics per gauge. The two scanline items in retail hud.menu are commented out. Force ranks and equipped saber abilities supply the Force display. Staged Yavin1b showed the mirrored frames, single-saber style, inventory selection and a controlled rank-2 Mind Trick selection. Selection audio is registered and the tests are muted. invnext, invprev and invuse use existing supported items. Stock and MP bypass this draw path.

### Academy Classic datapad

Academy SP uses the map title to select Mission, Weapons and Force. Tab opens and resumes. Horizontal input skips Outcast Inventory and the unused Moves slot. The retained UI draws localized objectives and descriptions over animated Q4 materials. Yavin1b captures verified the rescue objective, available weapons and Force powers. Outcast keeps its own four pages.

## Four-way source candidates

Generate the [local source and ownership tables](jkx-sourcemap.md#reproduction) for this subsystem. Name matches require semantic review.

## Academy character selection

Source review at b9bb4a19a. The four variants share skeleton execution requirements. Their character selection authorities differ.

| Reference | Selection and lifetime | JKX boundary |
|---|---|---|
| JK2SP g_client.cpp G_SetG2PlayerModelInfo | The actor owns the model, surface switches, bolts and animation file index. | Kyle's authored presentation remains independent. |
| JK2MP g_client.c ClientUserinfoChanged and SetupGameGhoul2Model | Client userinfo supplies model or team_model. Server sets up the collision skeleton on connect. | Keep userinfo independent of character creation. |
| JK3SP g_client.cpp G_InitPlayerFromCvars → G_ChangePlayerModel → G_SetG2PlayerModel → G_SetG2PlayerModelInfo | Compose three skin names or use model_default. Apply surface masks before resolving joints. clientInfo.customBasicSoundDir identifies speech. renderInfo.customRGBA uses byte channels. | Initially fixed to jedi_hm. Campaign choice belongs to the player. A cinematic double needs the same selection and separate animation timers. |
| JK3MP g_client.c ClientUserinfoChanged and body copy | Player state customRGBA survives replication to the corpse. | Deferred. Do not copy campaign preferences into predicted state. |

The animator owns local joint handles, clip time and channel blending. Handles are model-relative and must be rebound on replacement. Inventory and Force ranks belong to player progression. NPC stats and task ownership stay with each actor. A cosmetic change must leave these intact.

The generated Kyle and Jaden definitions now inherit player_humanoid independently. It owns whole-body defaults, joint names, offset and the shared pistol/rifle base. Kyle retains its measured hand binding and presentation. Academy supplies its own saber slot and hand tag. Source comparison only.

Native character conversion produces separate gameplay and cinematic model declarations from each family mesh. Voice and sex come from sounds.cfg, retail tint choices from playerchoice.txt. The characters stage publishes the modular assets. character-bindings refreshes the generated Jaden and cast declarations against existing receipts without touching the map.

JK3SP opted-in characters resolve g_char_* before render-entity creation. The player retains the native powerup skin path. playerModel validates matching joint names and parents before replacing a live family. playerTint changes byte channels. Neither command grants equipment.

See [Academy character qualification](jkx-sp-sourcemap.md#academy-character-qualification) for the selection, tint and persistence fixtures. The existing saberStyle default of 2 agrees with the Academy medium fallback when no style is known. Authored style grants and full new-game equipment rules remain outside that observation.

## Campaign movement speed

P02. Before correction, [AdjustSpeed](../../src/game/Player.cpp "idPlayer::AdjustSpeed") selected Q4 defaults for Outcast. In staged Pit, full run covered 69.12 units in 432 ms (160 units/s), walk and crouch reached 80 and reverse run reached 160. Both retail SP g_active.cpp paths start at 250. MP uses independent command and prediction paths.

The first extraction moves the existing Academy calculation to [ClientAlterSpeed](../../src/game/jkx/sp/MovementSpeed.h) without changing its callers or decision order. Five native regression cases cover ordinary running, backwards heavy attack, spinning, medium attack input and airborne reversal.

### Campaign gait and acceleration

Both SP games use 127/64 run/walk keyboard commands (cl_input.cpp), a 250 base and a half-speed duck cap. PM_AirMove discards PM_CmdScale and uses raw command length with 1.35 reversal. JKX converts Q4 run intent at the speed boundary, keeps the weapon's committed style, and supplies acceleration 12/4 on ground/air to native WalkMove and AirMove. Q4 owns integration, friction, standing clearance and step collision. JKX supplies the SP support and steep-face exceptions described under [player support](#player-support). JK2MP and JK3MP bg_pmove.c use their own 10/1 defaults. Neither SP setting enters prediction.

Pit runtime, isolated profile, ordinary 127 commands sampled every 140 ms after settling on world support. Before the course edge, saber and Bryar runs reached 250, walk 126, crouch 125 and reverse run 187 units/s. Attack held forward yielded 250/212/175 by style. The course turns near x=944, so later X-only readings do not measure free running. Native fixture covers raw air control, reversal, attack order, walking and grounded backpedalling. Air reversal has no live measurement yet.

## Academy movement

The four bg_pmove implementations contain PM_CheckJump, PM_CrashLand, PM_CheckDuck, PM_Footsteps and PM_TryRoll. Outcast SP and Academy SP agree on the 32/96/192/384 unit ascent caps. Both MP implementations predict user commands separately. Academy MP has rebound animations but lacks the SP long leap branch. SP long leap checks the Speed activation age in milliseconds. PM_AdjustAngleForWallRunUp tests view-relative forward clearance. PM_AdjustAngleForWallJump consumes the remaining animation timer and wall direction. The active single-saber lateral returns in bg_panimate select a left cartwheel and right aerial. In bg_pmove the separate ground-only player cartwheel assignment is commented out. NPC and debug-only branches are separate.

JKX initially gated the two campaign paths together through the native hull setting. The existing per-player jump_pose and roll_direction identify animation and view-relative direction, jump_pose_end and last_ground use absolute game milliseconds and jump_start_height uses world units along gravity-up. Q4 owns support and collision. The server and predicted MP player retain their own commands.

Academy wall running uses the Raven waist probe translated to the Q4 foot origin, the [0, 0.4] wall normal range and a 32-unit forward obstruction check. A grounded forward approach above 200 units/s requests a rank-two backflip or rank-three run-up. The vertical control phase handles deliberate dismount, blocked headroom and the lip exit. Outcast retains its airborne forward-tap test.

PM_GrabWallForJump records one of four view-relative directions. The normal player branch stays attached while more than 100 ms remain and releases at 200 horizontal and 336 vertical units/s, draining ten points on release. The separate HOLD and RELEASE clips belong to the debug melee branch. Q4 supplies knockback and contact tests.

Both SP versions use the current running legs, unlocked doors and glass exceptions, and halve impact severity on a successful landing roll. Water scaling remains specialized. Q4 owns duck clearance. The staff SoulCal cancellation depends on staff execution.

At the original Academy milestone, ClientAlterSpeed in Academy g_active.cpp selects 250 units/s before modifiers. This matters because the 160 Q4 default cannot reach the vertical wall approach requirement using ordinary run input. JK3SP applies single-saber backward attacks, spin slowdown, held attack, grounded backward running and a half-speed duck cap. Q4 retains walk input, integration, swimming, ladder control and the standing clearance test. Rage recovery, held victims, dual sabers, staff and custom moveSpeedScale remain dependencies.

P03 and P04 ownership. The 500 ms airborne forward tap now explicitly requires JK2SP. Academy retains its takeoff and rebound decisions. Both campaigns can resolve the selected actor through sp/LookEnemy.h with spawn ID validation. Selection and debounce remain with UpdatePlayerLookEnemy (M066). RollPathClear is a common trace result policy.

P04 shared correction. Both retail PM_TryRoll implementations bypass the path check for the human player with a selected living enemy. CanRollTo resolves the same saved lookEnemy ID as saber targeting. Missing, stale or dead targets take the normal path. Collision remains native. RunningForRoll distinguishes title-specific clips. The landing request requires crouched support after more than 500 ms airborne. Only its return value grants impact reduction, never a lingering roll timer.

P04 door detail. G_EntIsUnlockedDoor follows the master leaf and accepts an automatic door or a target with an eligible active trigger. Maglocks use the same receiver search without the activity filter. The Academy trigger_once exception depends on retaining the source class. Legacy converted trigger_multiple declarations may lack that distinction.

P04 native trace mapping. TraceRollPath tests the nearest solid or player clip and includes bounds-only doors and breakable glass in CONTENTS_BODY through native model sweeps. Other bodies cannot mask architecture. The campaign roll fixture exercises both clip representations.

P04 runtime evidence. [Pit and Yavin1b](jkx-sp-sourcemap.md#shared-campaign-roll-verification) passed all 18 admission and recovery scenarios. The live combat exception applies only to path preflight. The normal physics hull still owns traversal.

[Academy arsenal baseline](jkx-weapon-source-inventory.md#academy-arsenal-baseline). Native inventory slot, selected weapon and retail command number have distinct meanings. Check acquisition and restoration separately.

See [mobile vehicle ownership and outstanding dependencies](jkx-vehicle-source-inventory.md#state-and-consumers).

Academy follow-up. Yavin1b on a controlled level support measured 250 running, 126 walking and 212 attacking forward with both paired single hilts and dual_1 (staff). Both styles still selected BOTH_RUN2 for legs at this stage. See the [saber speed audit](jkx-saber-source-inventory.md#campaign-saber-speed).

## Player gait verification

Run [jkx_player_gait.py](../../tools/tests/jkx_player_gait.py) with the Quake 4 install directory as its argument. Both campaigns passed eight cases each on the staged Release DLL with three consecutive grounded intervals per case. The final Pit track faces away from the earlier obstruction. Speeds matched the campaign gait table above. Yavin1b included single, dual and staff movement on a flat fixture, with the correct leg clips during attacks. See [channel evidence](jkx-presentation-source-inventory.md#campaign-locomotion).

## Authored gait cycles

PX02, 2026-12-15. Both SP animation tables supply loopFrames. Both MP clients also test for -1 before enabling looping. These checks cover full cycles (0), leaving positive suffixes and multiplayer playback unqualified. [SetLibraryAnim](../../src/game/anim/Anim_Blend.cpp "idAnim::SetLibraryAnim") now supplies the original loop metadata to an explicit single clip matching the library name and file. Kyle retains his footstep commands. Lazy Academy bindings already had the metadata. Q4 owns interpolation and IK.

Run [jkx_gait_cycles.py](../../tools/tests/jkx_gait_cycles.py) with the Quake 4 install directory. On level Kejim Post ground, the closest repeating poses at 16 ms ticks for RUN2, WALK1, RUNBACK1 and RUN1 were 656, 1296, 496 and 656 ms. The corresponding JK2 periods are 650, 1300, 500 and 650 ms. Before correction the explicit clips wrapped after 625, 1250, 450 and 625 ms. On the Yavin1b fixture Jaden repeated RUN2, WALK2, RUN_DUAL, RUN_STAFF and RUNBACK2 at 656, 1200, 656, 704 and 496 ms. All nine agree with the source within half a sample.

## Campaign stopping decisions

P06, 2026-12-15. Both [Outcast](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5038) and [Academy](../../references/OpenJK/code/game/bg_pmove.cpp#L8165) branch on zero forward and right commands in PM_Footsteps. [PlayerGaitActive](../../src/game/jkx/gamesys/PlayerAnimation.inl "PlayerGaitActive") shares that SP decision between grounded legs and ranged ready torso. Air, landing, rolls, attacks and Force poses retain priority. Physics, camera bob, footstep alerts and the existing 100 ms transition are unchanged. Both MP references additionally check horizontal speed below 5 before resetting stride. JKX keeps its previous MP speed test. Exact MP release parity remains open.

The staged [cycle fixture](../../tools/tests/jkx_gait_cycles.py) checks 25 samples after expiry at 16 ms. Before the change both campaigns played another 18 walking samples after forward runs and 16 after backward runs. Walking continued for 12 samples after release. All nine cases now select the ready stance directly and retain it across the window. See [channel coverage](jkx-presentation-source-inventory.md#campaign-release-and-actor-scope).

### Multiplayer stopping follow-up

The [FFA Raven follow-up](jkx-bots-source-inventory.md#bot-gait-and-stopping) supersedes the earlier MP release limitation for ordinary Outcast bot runs. PlayerGaitActive now accepts movement input from rest and retains an existing MP gait at speeds of at least 5 units/s without input. Both human and bot command paths share the decision. SP still uses input release. Camera bob, sound cadence and non-humanoid MP branches have separate evidence requirements.

### Campaign movement ownership

Comparison with openQ4 `9453fe45b` places command scaling, physics timers, friction, contact clipping, support tests and swimming in [native player physics](../../src/game/physics/Physics_Player.cpp "idPhysics_Player::MovePlayer"). Both SP titles supply movement rates. JKX also admits a step attempt for a nonascending player without the ordinary proximity test. Q4 still tests and chooses the path. A solid start remains open. CorrectAllSolid constructs a contact rather than searching for a nearby free position.

[Animation controllers](../../src/game/Actor.cpp "idActor::UpdateAnimationControllers") gate native foot placement on the effective full-body or leg pose. The gait policy and native leg solver share responsibility. These findings do not establish numerical trajectory parity.

### Academy runtime ownership

Rank-dependent held ascent and stance recovery have separate evidence above. [CrashLand](../../src/game/Player.cpp "idPlayer::CrashLand") applies jump rank and landing roll severity. Animation recovery also depends on walkable support. The five observed whole-clip loops leave positive suffixes and full footstep cadence unqualified.

### Network character selection

Both campaigns initialize their authored or modular actors independently of network userinfo. Outcast MP ClientUserinfoChanged selects model or team_model. In Academy MP it reads model, clamps three char_color channels and rejects excessively dark colors under g_charRestrictRGB. SetupGameGhoul2Model resolves the body with Kyle as DEFAULT_MODEL. The current JKX human spawn used the same Jaden body on every Academy client. Bot models already came from their individual entity definitions.

[UpdateModelSetup](../../src/game/Player.cpp "idPlayer::UpdateModelSetup") receives initialization and userinfo updates. [SetupGameModelMP](../../src/game/jkx/mp/Character.inl "jkxMultiplayerPlayer::SetupGameModelMP") restricts requests to the converted Academy roster, accepts a bare name, /default, /red or /blue and resolves the matching voice cues. No client string supplies a declaration path. Missing selections resolve to Kyle. The rig must match the current joint count, names and parents before switching. Equipment and personality stay with the original player. The native userinfo channel carries the choice without a snapshot change. Additional skins, RGB enforcement, custom combinations and non-roster models remain open.

Academy MP BG_ValidateSkinForTeam selects red and blue for ordinary roster models. Outcast MP has its own ForceClientSkin path. Neither SP title assigns competitive colors. [ExportBotBody](../../src/tools/q3converter/Q3Convert.cpp "ExportBotBody") imports the two model skins per Academy roster rig without adding bot identities, saber choices or voices. The staging check pairs both declarations to each default mesh and compares their animation banks with Jaden. Staged 123 body meshes for 43 profiles, 4,855 dependencies and 408 voice samples. Both Boba Fett team variants emitted 16 default cap bindings each.

Boba Fett alone omits 16 default cap assignments from each team skin. The converter previously stopped at r_hand_cap_r_arm_off. Academy rd-vanilla/tr_ghoul2.cpp initializes a skinned surface to tr.defaultShader before searching the skin. [ExportLimbMeshes](../../src/tools/q3converter/Q3SkeletalExport.inl "ExportLimbMeshes") now requests the native Q4 default material for unlisted Academy cut surfaces with geometry. The native GLM fixture distinguishes a missing shader with no skin, a bound skin with an unlisted surface and an explicit *off entry.

The staged check compared joint names and parents against the default rig for all 82 team meshes. [SetupGameModelMP](../../src/game/jkx/mp/Character.inl "jkxMultiplayerPlayer::SetupGameModelMP") selects the server team for Team FFA and CTF and retains the bot entity identity rather than applying a human model request to a bot. It keeps the same voice bank across skin changes. On FFA2 Team FFA at 100 ms Alora requested blue and Tavion requested red. The server and both clients resolved red Alora and blue Tavion with matching voice cues and 54 joints. Both peers matched their jump frames (1003 and 2302) and sampled all 16 pickup types. A zero-delay FFA repeat retained blue Alora and red Tavion on all three peers and matched jump frames 844 and 1998.

The native Academy Actor conversion now binds BOTH_MELEE1, BOTH_MELEE2, BOTH_ATTACK2 through BOTH_ATTACK4 and BOTH_THERMAL_THROW by retail name. These clips were present in the GLA library but absent from the model declaration. The player-bindings and character-refresh steps in convert_yavin.py refreshed Jaden and six modular families without touching maps. All 42 bindings resolve. All 41 multiplayer bodies inherit jaden_model. An FFA2 --academy-models --academy-combat run passed with three pistol renders and the saber chain. These checks cover clip availability and combat dispatch, leaving actual punch playback to its own test.

FFA2 at 100 ms with --academy-models and four clients checked all four final body and death-cue bindings on the server and each peer. Alora/default, uppercase TAVION_NEW, an unknown model and Luke resolved to Alora, Tavion, Kyle and Luke respectively. Each model reported 54 joints. All four players matched authoritative jump frames and apex heights, displayed 16 pickup types and stayed below 4,096 baseline bits. These traces check voice binding, not audio playback. Other roster identities and live appearance changes remain unverified.

## Academy multiplayer movement audit

Academy client prediction calls Pmove in codemp/cgame/cg_predict.c. On foot, PmoveSingle in game/bg_pmove.c samples water and ground, checks duck clearance, drops timers and chooses water jump, swimming, walking or air movement. The campaign acceleration changes do not establish multiplayer tuning.

Both MP titles reach [MovePlayer](../../src/game/physics/Physics_Player.cpp "idPhysics_Player::MovePlayer"). Noclip exits early. The normal path samples support and immersion around movement. SlideMove owns clipping, contacts and step tests. Native credit covers these operations and landing impact only. Spectator movement does not establish PM_FlyMove, and impact does not establish recovery of the legs channel.

[BeginMove](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::BeginMove") feeds rank, height relative to takeoff, upward speed, held input and the drain deadline to ForceJumpVelocity. Both titles test either wall run with strictly more than 500 ms remaining. Academy PM_AdjustAngleForWallRun also requires a wall normal Z in [0, 0.4] and rejects a head-on obstruction. JKX turns on a side hit alone. This can retain wall travel into a corner. Speed scaling alone does not establish Siege class or roll modifiers.

Source review only. The [command path](jkx-network-source-inventory.md#academy-command-lifetime) does not establish numerical agreement for each gait.

## Outcast multiplayer reconciliation

[EndMove](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::EndMove") clears the predicted maneuver, jumping and levitation on walkable support after the launch branch. JumpPose then releases its animation request. This is separate from campaign LandFromJump.

Both [TryRoll call sites](../../src/game/Player.cpp "idPlayer::Move") require campaign movement. Outcast MP calls PM_TryRoll from PM_Footsteps and PM_CrashLand. It checks saber and power eligibility and traces a hull 64 units against CONTENTS_SOLID. The campaign live-enemy bypass and drop test cannot be carried into this comparison. The shared enemy outcome stays unresolved pending a scope decision.

[BobCycle](../../src/game/Player.cpp "idPlayer::BobCycle") advances modulo 256 but resets on input release. The [leg decision](../../src/game/jkx/gamesys/PlayerAnimation.inl "PlayerGaitActive") separately keeps the MP gait while coasting at five units per second or more. The [FFA Raven observation](jkx-bots-source-inventory.md#bot-gait-and-stopping) supports full clip wrapping only. Positive loop suffixes and sound cadence still need checks.

## Outcast single-player reconciliation

Source review. CheckDuck runs before native movement and checks headroom before restoring height. UpdateViewAngles consumes command angles and applies native pitch limits. Outcast PM_CorrectAllSolid clears walking and ground contact. [CorrectAllSolid](../../src/game/physics/Physics_Player.cpp "idPhysics_Player::CorrectAllSolid") can synthesize an upward ground trace. Neither guarantees escape from solid geometry. FlyMove has no identified active player caller.

PX04 has a JKX-owned dormant guard in native physics. Unlike upstream 9453fe45b, SetPushed clears accumulated push velocity when evaluation will be skipped. Wall facing uses the traced normal with opposite 90-degree offsets. Saber look selection holds the previous enemy during a backstab, and knockdown recovery checks standing clearance before pose selection. No new movement run.

## Four-way player movement consolidation

Source review against Jedi-Outcast 85f5846 and Jedi-Academy d71d53e. Compare OpenJK 260c59c2 for both campaigns and Academy MP. Outcast MP has no corresponding OpenJK tree. The register keeps the exact source functions and resolver descriptors. An implemented outcome can still have a narrower scope than the corresponding retail function. No new gameplay credit follows from these source reviews.

Raven's pmove uses command axes, velocity in world units per second and frame duration in seconds. [MovePlayer](../../src/game/physics/Physics_Player.cpp "idPhysics_Player::MovePlayer") retains Q4 gravity, contact lists and hulls. Its movementTime counts down in milliseconds. Review traces at fixed input and frametime before changing rules. The comments beside the native decisions paraphrase the pinned Raven rationale.


### Player command-scale

**JK2SP, JK3SP** PM_CmdScale includes upmove. WalkMove drops that axis on ground while WaterMove explicitly requests it. A ground diagonal with jump held can differ from SP even when the planar input matches.

**JK2MP, JK3MP** MP fixes umove at zero. Q4 CmdScale includes the vertical command in air and when swimming. Compare air strafing with and without jump held. Horizontal speed can change solely from the extra axis.

### Player acceleration

**JK2SP, JK3SP** PM_Accelerate and Accelerate subtract projected velocity from wishspeed before capping the frame impulse. At ordinary settings this preserves lateral momentum. Compare a perpendicular turn with the acceleration override disabled.

**JK2MP** Outcast MP selects the projected-speed branch. The native player uses it for both walking and air control. The impulse is limited by addspeed, leaving perpendicular velocity intact.

**JK3MP** Academy MP takes a separate vector-difference branch for normal unmounted Siege clients. Native Accelerate always takes the projected-speed branch. Siege can retain strafe momentum that retail removes. Compare identical lateral turns in FFA and Siege. OpenJK retains that split.

### Player friction

**JK2SP, JK3SP, JK2MP, JK3MP** PM_Friction and native Friction test walking, slick support, knockback and immersion before scaling velocity. Raven permits sinking at very low speed. Q4 clears the whole velocity below one unit per second. Check slow drift at the surface and during knockback.

### Player walk-move

**JK2MP, JK3MP** The multiplayer command path enters WalkMove on walkable support after deep water and timed moves. Jump can divert into AirMove. Ground friction, wish velocity and clipping are present. Native crouch limits and slick transitions need separate checks. The SP acceleration override is not the MP policy.

The existing [campaign motion review](#shared-sp-acceleration-and-motion) retains the SP bindings and evidence.

### Player air-move

**JK2MP, JK3MP** MP falls through to AirMove without support. It selects Pm_AirAccelerate and enables stepping in SlideMove. Campaign AirWishSpeed and GroundSlideOkay do not run on this branch. Check a wall glancing jump against the respective MP air cap.

The [campaign motion review](#shared-sp-acceleration-and-motion) covers the extra SP ground-plane guard.

### Player slide

Academy SP's default g_stepSlideFix preserves the incoming vertical component on steep planes for grounded human players. ClipSlideVelocity retains this exception around native plane projection. Outcast SP, NPCs and multiplayer retain their existing slide paths. See [the support replay](#player-support).

**JK2SP, JK3SP** Raven collects touch entities and clips velocity against successive planes inside PM_SlideMove. Q4 folds the planes into SlideMove and dispatches native contacts. The crease and blocking-plane decisions are analogous. Raven touch ordering and side-impact callbacks are not proven by a successful slide.

**JK2MP, JK3MP** Raven predicts plane clipping and collects touches. Q4 SlideMove applies the MP walkable-plane rules and suppresses campaign object pushing. Test the first and second plane at a corner separately from server touch delivery.

### Player step

**JK2SP, JK3SP** PM_StepSlideMove retries the blocked move at a raised origin. Q4 performs its raised trace and descent inside SlideMove. Compare support and retained speed at a riser and a ledge. Special NPC step heights do not follow from player stepping.

**JK2MP, JK3MP** Both MP movement callers share native SlideMove. AirMove permits a step attempt and walking requests a descent. Compare an ascending jump against a narrow stair. Native collision acceptance and retail step events are separate decisions.

### Player move-timers

**JK2SP, JK3SP, JK2MP, JK3MP** PM_DropTimers decrements pm_time and pose timers. MovePlayer calls DropTimers before ordinary movement and before returning from spectator or noclip. The movement counter clears all timed flags at equality. Animation timers belong to separate channels. Check a knockback deadline during an active pose.

### Player duck

**JK2SP, JK3SP** PM_CheckDuck uses a crouched hull and can tuck the feet in air. Native CheckDuck tests the full standing hull at the lowered origin before untucking. Raven warns about the feet nearing ground while headroom appears free. Compare a low ceiling just before landing.

**JK2MP, JK3MP** MP checks the hull before movement. Q4 changes the top on crouch and sweeps before standing. UsesJediMovementBounds excludes MP from the campaign tuck. Check an airborne crouch under a lip and recovery after clearing it. A native crouch does not establish a roll.

### Player support

Both Raven releases and OpenJK use a 0.25-unit downward hull trace, a minimum upward normal of 0.7 and a separation speed above 10 with upward speed above 100 (positive during knockback). JKX now uses that trace and kickoff rule for SP players while keeping Q4 contact events. Ordinary jump launch replaces the incoming vertical speed. Grounded Academy players also keep their incoming vertical speed when clipping against a steep face. That restriction is absent from Outcast and does not apply to NPCs. Q4 monster physics already traces down by 0.25 and defaults to 0.7. Its AI launch and forced movement remain separate.

Yavin1b forward replay from (1274.79, -3422.99, 206.46) met retail RBSP plane 1174 at normal Z 0.685994. Before the correction Jaden climbed to 216.55, slid back and eventually drifted to a walkable face. With the correction forward alone remained at the foot. A jump request after 30 fixed ticks carried her across to (1477.24, -3665.72, 287.22). The player independently confirmed the retail obstruction. Under controlled navigation orders Rosh reached the neighboring walkable route's upper goal and Jan climbed partway up the Kejim ramp during the sample. Kyle cleared the same incline. These probes do not qualify all NPC jump decisions.

**JK2SP, JK3SP** PM_GroundTrace delegates loss of support to PM_GroundTraceMissed. Q4 CheckGround sets groundPlane and walking before and after the move. Steep planes can clip velocity without authorizing walking. Verify pose changes on short drops independently of contact.

**JK2MP, JK3MP** The shared predicted physics samples support around movement. A missed trace feeds AirMove instead of a separate PM_GroundTraceMissed handler. Check upward departures and steep slopes across replay. Landing events are covered separately.

### Player unstick

**JK2SP, JK3SP** SP PM_CorrectAllSolid clears support and leaves jitter as a FIXME. CheckGround can substitute an upward world contact when the original fraction is one. An embedded player can appear supported where Raven reports air. Inspect groundPlane and walking on the first frame.

**JK2MP, JK3MP** MP PM_CorrectAllSolid searches a 3 by 3 by 3 neighborhood and retries the downward trace at the original position. Native CorrectAllSolid does neither. A nearby clear sample can yield different support. Check a shallow overlap and a fully enclosed hull.

### Player water-exit

**JK2SP, JK3SP** SP checks forward or upward intent before testing a waist-deep ledge. WaterMove can call CheckWaterJump without either input. A drifting swimmer may climb unintentionally. Compare zero input with forward input at the same lip.

**JK2MP, JK3MP** MP also permits automatic ledge probes. Q4 scales them to a feet-based hull and cancels the timed state on descent. WaterJumpMove intentionally integrates gravity once. Compare apex and the first frame of returned control.

### Player swim

**JK2SP, JK3SP, JK2MP, JK3MP** Native movement samples water around simulation and enters WaterMove above foot depth. It checks a ledge before swimming. Vertical control remains available while walking on the pool floor. Check idle sinking and surfacing separately.

### Player flight

The Outcast release at `85f5846` selects `PM_FlyMove` for `FLY_NORMAL` and again for airborne movement with nonpositive gravity (code/game/bg_pmove.cpp lines 8845 and 8885). OpenJK retains both calls at 8860 and 8900. Raven explains why ordinary jumping and friction cannot represent the first case. Compare jump admission and horizontal deceleration in each condition separately from spectator movement.

JKX block history (`git log -L`) traces [FlyMove](../../src/game/physics/Physics_Player.cpp "idPhysics_Player::FlyMove") to `c54fdfc3e`. LLVM 23.1.7 finds only the declaration and definition. The separate AI method cannot establish player ownership. Retire this owner suggestion and retain the missing SP classification.

**JK2SP, JK3SP** SP can select PM_FlyMove. The native player has a FlyMove definition but no active caller for this route. Noclip bypasses collision and cannot establish controlled powered flight. Check the actual movement type before adding a caller.

**JK2MP, JK3MP** MP spectator input reaches Raven PM_FlyMove and Q4 SpectatorMove. Native FlyMove has only a declaration and definition. Free spectator steering exists. It does not imply powered flight for a living player.

Use the active [spectator path](../../src/game/physics/Physics_Player.cpp "idPhysics_Player::SpectatorMove") for observer comparisons.

### Player dead

**JK2SP, JK3SP, JK2MP, JK3MP** PM_DeadMove and native DeadMove require walking and subtract 20 from speed, normalizing only a positive remainder. The drag decision matches. Q4 selects a separate dead branch so the subsequent ground integration cannot be assumed identical.

### Player noclip

**JK2SP, JK3SP, JK2MP, JK3MP** The noclip branch bypasses ordinary collision, applies drag and accelerates directly along view-relative input. Check the native stop threshold and vertical speed before equating free camera motion with the retail curve.

## Command and maneuver boundaries

The SP decision uses actor state and a gravity-relative launch height. MP stores jumpHeld, jumpStart and jumpMoveTime for command replay. [Move](../../src/game/Player.cpp "idPlayer::Move") passes a movement copy of usercmd into [BeginMove](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::BeginMove") before physics. EndMove consumes the resulting jump and support flags. Named tests below describe future checks, without changing historical runtime results.


### Player commands

**JK2SP, JK3SP** ClientThink_real modifies the outgoing movement command. Think and Move retain the original input and adjust movement for campaign actions. Compare simultaneous attack and movement during Grip and a scripted takeover. Command ordering through every interruption remains open.

**JK2MP, JK3MP** ClientThink_real also has a prediction peer. The native client replays commands and BeginMove filters the movement copy for combat and knockdown. Check a held attack across a rejected move. Player command replay is distinct from authoritative weapon effects.

### Player view-input

**JK2SP, JK3SP** PM_UpdateViewAngles and UpdateViewAngles use command deltas and clamp vertical aim. Special movement can take over facing. Compare pitch and yaw through a forced turn. Q4 owns view limits and camera input and does not reproduce every retail constraint.

**JK2MP, JK3MP** PM_SetPMViewAngle writes the delta consumed by the next command. SetViewAngles and UpdateDeltaViewAngles preserve that separation from normal UpdateViewAngles. Check the first replayed yaw after leaving a wall run. Native angle storage differs from Raven command shorts.

### Player speed-modifiers

**JK2MP** BG_AdjustClientSpeed rebuilds from basespeed so replay cannot compound slowdowns. AdjustSpeed applies ForceSpeedScale to the current walk and crouch speeds. Predicted Grip and Speed have owners. Roll decay is missing. Compare two replays of a held backward roll.

**JK3MP** Academy MP also resets basespeed before class and power changes. AdjustSpeed uses the shared rank and velocity ramp. The retail 1.7 Speed multiplier is not equivalent to this ramp. Compare an ungripped rank-one client before testing Siege class restrictions.

### Player force-jump

**JK2SP** Campaign movement tests ascent against launch height. The normal-height crossing selects the pose using current direction. Check a late diagonal change and release before the cap. A charge check is distinct from retaining the height cap after release.

**JK3SP** Academy adds CheckJumpJK3 to the shared ascent and landing path. Authored saber flags can suppress flips. Check long leap versus a held jump and compare interruption during ascent. The direction must still be sampled after takeoff.

**JK2MP** BeginMove handles a held ascent. EndMove records jumpStart and calls CheckGroundJump after physics reports takeoff. Replay release at the cap and clear levitating on support. The campaign pose selector is not a prediction owner.

**JK3MP** Academy uses the same predicted jump path. OpenJK codemp adds explicit saber checks for no flips, wall runs and wall flips to PM_CheckJump. Compare a restricted second hilt during replay. BeginMove calls JumpForDirection and ForceJumpVelocity from the Outcast MP header. Resolverator returned provisional header locations, so the mapped target stops at the caller. Shared jump state alone does not demonstrate those later restrictions.

### Player academy-traversal

**JK3SP** CheckJumpJK3 resumes wall_direction before considering another takeoff. A long leap consumes its Speed window. Vertical and rebound updates have independent traces. Raven permits a crest exit only over a supporting floor. Compare a clear edge against an unsupported lip and interrupt the catch before another release.

### Player wall-facing

**JK2SP, JK3SP** UpdateAcrobatics separates the close dismount trace from continued lateral contact. It turns relative to the hit normal while the run has more than 500 ms left. Compare both sides on a broken wall. A successful turn cannot prove the authored stop animation or interruption.

**JK2MP, JK3MP** AdjustAngleForWallRun handles a pressed dismount before the final 500 ms guard. Losing the long trace selects a side-specific stop. OpenJK codemp changes stop animation calls. Check the last supported frame, yaw and stop clip independently of gravity.

### Player wall-slowfall

**JK3SP** Academy SP sets PMF_SLOW_MO_FALL for selected acrobatics. UpdateAcrobatics sets slowMoFall and Move temporarily halves gravity. The lateral facing cutoff does not expire this flag. The MP gate is not the SP rule. Check gravity until support or interruption.

**JK2MP, JK3MP** Both MP titles sample PM_DoSlowFall before movement. Move reads DoSlowFall before BeginMove changes the predicted pose. Only left and right wall runs with more than 500 ms remaining qualify. At 500 ms the gate closes.

### Player roll

**JK2SP** Campaign running and landing paths call TryRoll. CanRollTo skips the path check for a selected live enemy. The admission exception does not disable collision. Check doors, glass and an unsupported destination separately.

**JK3SP** Academy also checks equipment restrictions. Its 192-unit preflight uses a crouched hull, then checks the drop unless the combat exception applies. Compare a living target with the same target after death. OpenJK changes trace calls and bound types. The exception still concerns admission.

**JK2MP** The multiplayer caller cannot enter either campaign TryRoll site. Raven checks 64 units against solid contents. The crouch command lacks that roll admission. No SP live-target exemption exists in this branch.

**JK3MP** The campaign gate also excludes Academy MP. Raven clears saberMove on a successful 64-unit trace. OpenJK adds SFL_NO_ROLLS checks on both sabers. A clear route cannot produce that predicted roll. Compare a blocked route and a restricted offhand before sharing any SP rules.

## Player animation, recovery and identity

Review the source of the decision separately from the owner of the last visible pose. A movement flag clearing, a clip starting and a joint override releasing are independent events. The original comments recovered here are paraphrases, including Raven's distinction between the local player and an NPC standing in for that player.


### Player touchdown

**JK2SP** Raven PM_CrashLand selects impact response and PM_GetLandingAnim selects a pose. LandFromJump records a clip deadline and clears jump ownership. The wall-run tail can outlive support. Check an early raised landing while a weapon owns the torso.

**JK3SP** Academy handles rolls and special landing clips. LandFromJump recognizes the long-leap prefix before ordinary directional recovery. Compare a short step, a leap and a rolling impact. Keep surface damage flags separate from the pose deadline.

**JK2MP, JK3MP** EndMove clears jumping and levitating on walkable support. CrashLand handles impact and BodyLegClip chooses grounded locomotion. Clearing jump state does not guarantee the full-body versus legs-only PM_CrashLand choice. Compare touchdown during fire and an idle landing.

### Player stride

**JK2SP** SP PM_Footsteps returns to stance when lateral input ends. PlayerGaitActive gives that priority over residual velocity. FootStep delegates to idActor. The bob counter and AI hearing do not prove an audible footfall. Compare dry, shallow and deep surfaces on release.

**JK3SP** Academy SP uses the campaign stop rule and checks support, health and vehicle ownership before a step cue. FootStep rejects a second cue at the same game time. This avoids duplicate commands from synchronized channels. Deep-water cadence and other rigs still need separate observations.

**JK2MP, JK3MP** MP PM_Footsteps retains the gait while coasting at five units per second or faster. BodyLegClip keeps the preceding walk or run even when BobCycle resets. Check command release just above and below five. The continued leg pose is not evidence that the remote sound phase matches.

### Player animation-loop

**JK2SP, JK3SP** G_ParseAnimationFile reads loopFrames. PM_SetAnim controls admission and restart. SetLibraryAnim records loop metadata and ConvertTimeToFrame wraps the sample pair. A zero suffix loops the entire clip. A positive suffix returns to numFrames minus the clamped suffix after one lead-in. Compare the last-to-first blend for eager and lazy loads.

**JK2MP, JK3MP** PM_SetAnim selects channels. Client playback, not that setter, determines which frames repeat. JKX preserves sourceLoopFrames when attaching a library clip. Whole-cycle observations do not cover a positive suffix. Compare a nonzero lead-in on both predicted and remote actors.

### Player ground-ik

**JK2SP, JK3SP** BG_G2SetBoneAngles writes a valid bone. Native UpdateAnimationControllers checks the effective full-body or leg gait, contact and cinematic, bind, vehicle and ragdoll ownership. The registered release decision has a native owner. Verify the last planted foot clears on takeover. This is not a one-to-one Ghoul2 controller.

**JK2MP, JK3MP** CG_G2SetBoneAngles deliberately applies angles immediately so attachments stay current. OpenJK codemp routes this through trap. Q4 clears walk IK when its pose guard fails. A joint setter alone does not establish a retail foot-placement release rule. MP rig participation stays open until a matching caller and an enabled rig are identified.

### Player mover-push

**JK2SP, JK3SP** Raven G_RunMover advances a pusher and its occupants. The native monster hull has already moved by the time SetPushed notices dormancy. The JKX guard clears pushVelocity because a sleeping actor skips Evaluate. Test one platform displacement across sleep and wake. This mapping concerns carried actors, not player input.

### Player look

**JK2SP, JK3SP** G_ChooseLookEnemy rates candidates. Campaign AdjustSaberAttackStates calls UpdatePlayerLookEnemy before parry recovery. A paired action delays reselection and a backstab retains the current target. Check two visible candidates after the one-second delay. Visibility, aim and speech weighting are not fully reconciled.

**JK2MP** Outcast MP CG_G2PlayerAngles derives presentation from view and movement. It is not the SP enemy selector. No equivalent autonomous target choice established. Trace remote yaw separately before assigning this responsibility.

**JK3MP** Academy MP CG_G2PlayerAngles consumes a replicated lookTarget and sets lookTime for another second. No counterpart was established for that target input. The SP selection code cannot supply network gaze.

### Player get-up

**JK2SP** UpdateParryFall tests standing clearance before KnockdownRecovery selects a crouched, normal or Force-assisted rise. Compare backward and forward falls under a low ceiling. Recovery of a parry fall alone cannot establish every PM_InKnockDown state.

**JK3SP** Academy PM_GettingUpFromKnockDown includes special thrown and released poses. The shared recovery helper operates on the recorded parry fall. Test a released victim independently of saber knockdown. General pose eligibility remains open.

**JK2MP** After the deadline, WP_ForcePowersUpdate and UpdateKnockdown prioritize nonzero upmove with levitation above rank one over quickerGetup. Force recovery requests 300 vertical speed for an 800 ms pose. Quick recovery requests 200 and 600 ms. Compare equality at the deadline.

**JK3MP** Academy checks death and G_SpecialRollGetup before the automatic fallback more than four seconds after expiry. BeginMove invokes the Outcast UpdateKnockdown helper for both variants. Academy can rise too early and miss a roll recovery. Its fallback Force pose lasts 500 ms without the Outcast 300-unit impulse. Compare no input, side roll and held upmove across expiry.

### Player academy-appearance

**JK3SP** G_InitPlayerFromCvars separates the actual player from an NPC representing Jaden. JKX reads saved parts or the current player before resolving the model, voice and skin. A model change is rejected for incompatible joint counts or during a cinematic. OpenJK adds model_default handling. Inspect invalid skin requests separately from a saved character restore.

### Player network-appearance

**JK2MP** UpdateModelSetup routes JKX players to SetupGameModelMP and returns. Its variant gate rejects Outcast MP. Human model and team_model requests have no retail handler. Converted bot identities do not address this gap.

**JK3MP** ClientUserinfoChanged and SetupGameGhoul2Model feed the MP presentation path. UpdateModelSetup delegates to SetupGameModelMP. PlayerBodyMP accepts roster models and a limited suffix set. Team skin selection takes precedence and an unknown suffix falls back to Kyle. Check a custom skin independently from a valid team model.

Resolverator located the [Academy body lookup](../../src/game/jkx/mp/Character.inl "PlayerBodyMP") and [SDK caller](../../src/game/Player.cpp "idPlayer::UpdateModelSetup"). The inline [model installer](../../src/game/jkx/mp/Character.inl "jkxMultiplayerPlayer::SetupGameModelMP") remains a source link because standalone block lookup did not return a stable method descriptor.

## Player review scope

The four-way review covers the 33 registered Player responsibilities, with 76 mapped blocks across 59 distinct JKX and SDK targets. The pinned references contribute 41 Outcast SP, 39 Outcast MP, 48 Academy SP and 40 Academy MP functions, counting a function once per variant. Compilation is the only new test evidence. Prior runtime observations retain their original scope.

Read a missing mapping as a missing counterpart for the specific registered route. For example, Outcast MP CG_G2PlayerAngles orients the body from view and movement. It does not establish an automatic enemy selector. Academy MP consumes an explicit target. Neither case justifies enabling the campaign selector in multiplayer. Likewise, the missing SP flight route concerns player control, not the specialist NPC jetpack or vehicle implementations.

For a correction pass, isolate [Academy MP recovery](#player-get-up), [MP rolls](#player-roll) and [Siege acceleration](#player-acceleration) from the two shared native decisions about [water exit intent](#player-water-exit) and [solid overlap](#player-unstick). Preserve the current Q4 hull origin and contact resolution when comparing these branches. The campaign-only traversal entry does not qualify Academy MP wall rebounds.

## Native mover and object discovery

Source review across both OpenJK SP trees and Academy MP at `260c59c2`, Outcast MP at `85f5846` and the openQ4 SDK at `9453fe45b`. This pass tracks responsibility boundaries. No new runtime results.

- Both MP `G_RunMover` paths skip team slaves and run think after team movement. [RunPhysics](../../src/game/Entity.cpp "idEntity::RunPhysics") advances the physics team from its master and can restore a blocked chain. Q4 events supply the scheduling boundary. Check blocked callbacks separately from movement.
- All four `MatchTeam` implementations pass a shared state and timestamp through the slave chain. Resolverator traces both travel directions and return events to [MatchActivateTeam](../../src/game/Mover.cpp "idMover_Binary::MatchActivateTeam") and [SetMoverState](../../src/game/Mover.cpp "idMover_Binary::SetMoverState"). These inherited methods synchronize endpoints and travel, including reversals. Q4 may interpolate acceleration. Outcast MP lacks the duration clamp present in the other three reference setters. A zero-duration fixture would distinguish these cases.
- `InitMover` also handles secondary models and lights. Only its travel setup supports the binary mover review. [UpdateMoverSound](../../src/game/Mover.cpp "idMover_Binary::UpdateMoverSound") combines native master-controlled sound with a JKX movement loop. Compare asymmetric paired doors against SP's team center and Academy MP's sound events. Check target removal, frame changes and team propagation in `UnLockDoors` separately from [Lock](../../src/game/Mover.cpp "idDoor::Lock").
- [Detach](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::Detach@2") hands gravity and momentum to Q4 rigid physics. Resolverator located both legacy and enhanced callers of `idPhysics_RigidBody::Rest`, which also zeros angular momentum. Raven's `G_StopObjectMoving` freezes translation. Contact response supports this handoff. `G_RunObject` and the Outcast MP slope helper also govern ongoing trajectories, owner filtering and slope orientation. Verify these separately on a bank and a moving platform.
- [Collide](../../src/game/Projectile.cpp "idProjectile::Collide@2") and the thermal projectile override separate collision response from weapon decisions. Test a rolling explosive against a corner, an embedded charge on a moving door and a reflected bolt against a wall. `G_RunStuckMissile` explicitly damages an attached missile when its support translates or rotates. Compare deflector ownership, nonterminal effects and thermal danger alerts independently. Contact success alone cannot establish those outcomes.

## Native movement discovery

Across the same four references, command dispatch, physical execution and animation eligibility have separate owners.

- SP `Pmove` adjusts attack input, clears the respawn latch and dispatches movement. Academy also resets the bumped flag and handles vehicle commands. [Move](../../src/game/Player.cpp "idPlayer::Move") submits player input to native physics. Keep the whole sequence and local player-state event delivery pending. Compare the eight directional offsets and release remapping independently of speed.
- Resolverator traced [CheckDuck](../../src/game/physics/Physics_Player.cpp "idPhysics_Player::CheckDuck") to `MovePlayer` and [SetWaterLevel](../../src/game/physics/Physics_Player.cpp "idPhysics_Player::SetWaterLevel") to movement and physics evaluation. Physical headroom and current immersion differ from Academy MP's temporary dual jump bounds and SP's prospective landing samples. Test a low ceiling during `BOTH_JUMPATTACK6` and a predicted landing in water. Impact side effects on touched entities and fatal fall anticipation remain separate. Academy can attempt rocket-assisted recovery.
- [CrashLand](../../src/game/Player.cpp "idPlayer::CrashLand") runs from `Move`. The two active SP `PM_CrashLandDelta` bodies use vertical speed divided by ten, quarter severity at waist depth, half at feet and zero submerged. JKX can use tracked departure height and rank allowance. Its Academy branch scales waist severity by 0.4. Compare equal-speed tracked and untracked falls at each depth. Check NPC damage exceptions and dry landing effects independently.
- [Evaluate](../../src/game/IK.cpp "idIK_Walk::Evaluate") obtains foot joints and traces support from animation controller updates. Q4 already performed each foot sweep. JKX also admits shallow stair contact. Discrete slope transitions, back transitions and recalc deadlines remain separate from continuous IK. [GetAnim](../../src/game/anim/Anim_Blend.cpp "idAnimator::GetAnim@2") looks up named clips on the current model before SP rolls and jumps. This replaces animation availability lookup only. `PM_PickAnim` can retry a random selection up to 1,000 times.
- The pose classifiers support their respective hold, recovery and attack checks. Compare timer expiry, same-clip requests and forced replacements independently. SP can release pending script tasks on timer expiry. Outcast MP masks toggle bits and Academy MP delegates timer updates to BG helpers. The SoulCal roll window is strictly between 250 and 700 ms remaining in both Academy trees. Check boundary timestamps and preserve the distinction between ordinary rolls and rolling get-ups.
- [SaberOffense.h](../../src/game/jkx/weapon/SaberOffense.h) tests spinning and special jump clips. [SaberMoveData.h](../../src/game/jkx/weapon/SaberMoveData.h) treats transition returns differently by title. The assigned SP attack and transition definitions still need their own mapping review. Remaining vehicle proposals include the fighter turn overrides used by both Academy fighter controllers and MP hull and impact policy. Academy SP's unrestrained pitch helper returns false. Academy MP's rocket trooper predicate always returns false. Neither establishes support for those actors.

## Native active client discovery

Source-only review of `g_active`, `bg_misc`, `g_items` and `g_vehicles` across the four pinned trees. Resolverator traced the following owners against the inherited SDK at `9453fe45b`. Neither caller overlap nor a successful native action establishes full behavioral parity.

- [RunFrame](../../src/game/Game_local.cpp "idGameLocal::RunFrame") dispatches [Think](../../src/game/Player.cpp "idPlayer::Think"). MP `ClientThink` handles asynchronous human commands while `G_RunClient` dispatches bots and synchronous clients. Academy can force an update for an overdue client. [BeginMove](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::BeginMove") brackets predicted decisions inside movement. Compare one delayed command with a held input. `ClientEndFrame` still needs an order check for world hazards, damage feedback and final health, including MP spectators and Academy NPCs.
- [WriteToSnapshot](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::WriteToSnapshot") appends variant fields to Q4 state. The retail extrapolation path concerns remote smoothing. Event ring production, action consumption and forwarding to observers require separate sequence checks, including wraparound and the originator exclusion. Both MP games expand recipient sets for Force Sight and Jedi Master. Test an otherwise occluded observer inside and outside the viewing cone. SP instead transfers presentation state locally.
- Q4 [UpdateSpectating](../../src/game/Player.cpp "idPlayer::UpdateSpectating") handles cycling, follow validation and free flight. `MovePlayer` calls the native spectator solver. Check invalid follow slots, jump release and tournament restrictions separately. Both MP `ClientIntermissionThink` implementations latch readiness on attack or holdable edges. Score-limit handling covers a different operation.
- [CheckInactivity](../../src/game/Player.cpp "idPlayer::CheckInactivity") runs on the authoritative MP player. Q4 tests command changes, warns and can spectate or drop the client. Retail resets the timer on held movement or attacks and drops eligible inactive clients. Test a stationary player turning and a constant forward command. `G_CheckClientTimeouts` uses stale command timestamps independently. The Outcast SP helper guards its drop branch with `pers.localClient`. The SP host value needs confirmation before excluding the branch.
- [UpdatePowerUps](../../src/game/Player.cpp "idPlayer::UpdatePowerUps") expires timed slots and retains permanent slots. Both SP `ClientEndPowerUps` loops clear expired timestamps. Check the exact deadline independently from per-second `ClientTimerActions`. SP counts weapon use and Academy can decay overcharged health. Both MP games shed excess health and armor. A long frame should consume all elapsed whole seconds.
- [SkipCinematic](../../src/game/Game_local.cpp "idGameLocal::SkipCinematic") and [remote view input](../../src/game/jkx/sp/camera/PlayerViewControl.inl "idPlayer::ApplyRemoteMouseInput") cover separate takeovers. Check the use edge and authored skip callback, then remote control expiry, jump release and the restored command. [UpdatePlayerLookEnemy](../../src/game/jkx/weapon/WeaponSaber.cpp "UpdatePlayerLookEnemy") handles actor gaze. Nearby pickup ranking and idle variation remain distinct proposals.

## Native active motion discovery

- Both MP player and spectator paths call `G_TouchTriggers`. In SP the active movement path calls `G_TouchTriggersLerped`. The two current-position SP definitions have no C or C++ callers in the pinned trees. [TouchTriggers](../../src/game/Entity.cpp "idEntity::TouchTriggers") already used current bounds, clip contents and touch dispatch in the upstream SDK. Only SP permits a bounds fallback on non-hurt triggers. Compare a fast crossing of a thin volume, a duplicated solid contact and an object crossing a push trigger. The mover probe also serves SP missiles. Damage from mass and velocity belongs to `DoImpact`.
- [DropItem](../../src/game/Player.cpp "idPlayer::DropItem") accepts a velocity or chooses a random throw. [TossClientWeapon](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::TossClientWeapon") supplies the owner's reservation, ammo and removal event. Retail `Drop_Item` launches relative to yaw. `G_RunItem` handles gravity, bounce and no-drop contents. Q4's moveable item calls physics, but `jkxArsenalPickup` derives directly from `idItem`. Check the spawned class for each drop before attributing motion. Test a bank and a no-drop volume.
- The four trajectory helpers evaluate positions or derivatives at a requested time. A live rigid body alone cannot answer every historical query. Trace movers, missile contact time and effect direction separately. MP `vectoyaw` also needs a caller-specific zero-vector and wrap check. [GetJointWorldTransform](../../src/game/Entity.cpp "idAnimatedEntity::GetJointWorldTransform") supplies a world basis and origin to attachments and hit-location checks. Each caller still chooses the signed axis.
- SP and Academy MP derive NPC walk and run speeds from class and stats, then approach desired speed with authored acceleration. Scripted speed overrides and follower gait thresholds in [NPC.cpp](../../src/game/jkx/ai/NPC.cpp) do not settle every rate. Compare acceleration from rest, a forced walk, movement sound release and the expiry of a view-relative push.

## Native active equipment discovery

- [ApplyImpulseCommand](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::ApplyImpulseCommand") checks server authority and consumption for shield and seeker deployment. Compare a failed placement and Academy's optional Siege remote branch. [UseMedPack](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::UseMedPack") uses the standard Academy amount of 25. `ItemUse_MedPack_Big` asks for 50. Check item identity before awarding the second amount. Jetpack shutdown, E-Web retrieval, team tint and Duel-only gestures need their own checks. [SetupGameModelMP](../../src/game/jkx/mp/Character.inl "jkxMultiplayerPlayer::SetupGameModelMP") selects team skins independently of the original request.
- [AddDriver](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::AddDriver") connects the Q4 seat to Academy boarding. SP occupancy checks a pilot while MP includes passengers. [Killed](../../src/game/jkx/vehicle/Mount.cpp "jkxMount::Killed") schedules a single SP destruction event after 4,000 to 5,500 ms except immediate legacy walker and animal paths. Compare explicit profile and override delays. Academy SP's `G_DrivableATSTDie` is an empty callback even though combat calls it. This excludes only its body. MP rider prediction remains open. Check captor reference loss and camera ownership separately from seat release.

## Consolidated discovery scope

### Scope player-channel-holds

**Arbitrate actor channel holds and release** · `player.channel-holds`

SetAnimState schedules Q4 animation states. Raven decides whether each channel can replace an active hold and when completion unblocks a caller. This spans ordinary movement and NPC requests beyond saber.playback or mission.animation.

- **JK2SP** · applies · NPC_SetAnim and the two PM timer setters release scripted torso and leg tasks. `game/bg_panimate.cpp:PM_SetLegsAnimTimer`, `game/bg_panimate.cpp:PM_SetTorsoAnimTimer`, `game/NPC.cpp:NPC_SetAnim`
- **JK2MP** · applies · PM_ForceLegsAnim and PM_ContinueLegsAnim distinguish forced and held requests. `game/bg_panimate.c:PM_SetLegsAnimTimer`, `game/bg_panimate.c:PM_SetTorsoAnimTimer`, `game/bg_panimate.c:PM_ContinueLegsAnim`, `game/bg_panimate.c:PM_ForceLegsAnim`, `game/bg_panimate.c:PM_StartTorsoAnim`
- **JK3SP** · applies · NPC_SetAnim protects locked channels on live actors before PM timers can change. `game/bg_panimate.cpp:PM_SetLegsAnimTimer`, `game/bg_panimate.cpp:PM_SetTorsoAnimTimer`, `game/NPC.cpp:NPC_SetAnim`
- **JK3MP** · applies · NPC_SetAnim and BG_SetAnim use local clips and separate restart and hold rules. `game/bg_panimate.c:PM_SetLegsAnimTimer`, `game/bg_panimate.c:PM_SetTorsoAnimTimer`, `game/bg_panimate.c:PM_ContinueLegsAnim`, `game/bg_panimate.c:PM_ForceLegsAnim`, `game/bg_panimate.c:PM_StartTorsoAnim`, `game/bg_panimate.c:BG_SetAnim`, `game/NPC.c:NPC_SetAnim`

Discovery evidence in [native npc context discovery](jkx-npc-source-inventory.md#native-npc-context-discovery), [native movement discovery](jkx-player-source-inventory.md#native-movement-discovery).

### Scope player-collision-impact

**Apply contact damage and momentum before continuing movement** · `player.collision-impact`

SlideMove clips velocity in Q4. The impact branch can hurt a contacted entity or alter continuation before clipping, distinct from player.slide and fall damage.

- **JK2SP** · applies · PM_ClientImpact dispatches DoImpact on slide contacts. `game/bg_pmove.cpp:PM_ClientImpact`, `game/g_active.cpp:DoImpact`
- **JK2MP** · applies · G_RunObject calls DoImpact for object collisions. Ordinary player sliding lacks the SP callback. `game/g_active.c:DoImpact`
- **JK3SP** · applies · DoImpact obtains actor velocity and mass and handles vehicles separately. `game/bg_pmove.cpp:PM_ClientImpact`, `game/g_active.cpp:G_GetMassAndVelocityForEnt`, `game/g_active.cpp:DoImpact`
- **JK3MP** · applies · PM_ClientImpact and DoImpact process contacts alongside the dedicated vehicle branch. `game/bg_slidemove.c:PM_ClientImpact`, `game/g_active.c:DoImpact`

Discovery evidence in [native active motion discovery](jkx-player-source-inventory.md#native-active-motion-discovery), [native movement discovery](jkx-player-source-inventory.md#native-movement-discovery).

### Scope player-command-sequence

**Order single-player movement and attack processing** · `player.command-sequence`

player.commands addresses filtered input. Pmove determines when attack adjustments, respawn release, movement and weapon processing see that input. MP command substeps already have network.integrate.

- **JK2SP** · applies · Pmove handles SP respawn release and attack adjustment before normal movement. `game/bg_pmove.cpp:Pmove`
- **JK2MP** · excluded · Pmove command subdivision belongs to network.integrate and PmoveSingle handles the individual MP command.
- **JK3SP** · applies · Pmove additionally consumes vehicle input and resets bumped state. `game/bg_pmove.cpp:Pmove`
- **JK3MP** · excluded · Pmove uses the MP replay and subdivision path under network.integrate.

Discovery evidence in [native movement discovery](jkx-player-source-inventory.md#native-movement-discovery).

### Scope player-direction-octant

**Select the movement octant and neutral return pose** · `player.direction-octant`

Directional animation input can outlive movement. player.stride covers step timing and player.view-input covers actual view angles.

- **JK2SP** · applies · PM_SetMovementDir maps forward and lateral input to movementDir. `game/bg_pmove.cpp:PM_SetMovementDir`
- **JK2MP** · applies · PM_SetMovementDir runs in predicted movement and remaps released sideways input. `game/bg_pmove.c:PM_SetMovementDir`
- **JK3SP** · applies · PM_SetMovementDir updates the facing offset during Academy movement. `game/bg_pmove.cpp:PM_SetMovementDir`
- **JK3MP** · applies · PM_SetMovementDir feeds the shared movement state used by prediction. `game/bg_pmove.c:PM_SetMovementDir`

Discovery evidence in [native movement discovery](jkx-player-source-inventory.md#native-movement-discovery).

### Scope player-fatal-fall

**Anticipate fatal falls before landing** · `player.fatal-fall`

mission.scripted-movement covers the script veto. Predicting a lethal drop, attempting escape and starting the death pose are independent of touchdown and MP trigger damage.

- **JK2SP** · applies · Ground loss can call PM_FallToDeath before impact. `game/bg_pmove.cpp:PM_FallToDeath`
- **JK2MP** · excluded · The fallingToDeath countdown uses an arena trigger under world.arena-fall.
- **JK3SP** · applies · PM_RocketeersAvoidDangerousFalls can intervene before PM_FallToDeath. `game/bg_pmove.cpp:PM_FallToDeath`, `game/bg_pmove.cpp:PM_RocketeersAvoidDangerousFalls`
- **JK3MP** · excluded · The trigger sets fallingToDeath and ClientThink checks the delay under world.arena-fall.

Discovery evidence in [native movement discovery](jkx-player-source-inventory.md#native-movement-discovery).

### Scope player-humanoid-binding

**Select compatible humanoid skeletal bindings** · `player.humanoid-binding`

Model capability determines valid joints and animation consumers independently of choosing Jaden parts or validating userinfo.

- **JK2SP** · applies · G_SetG2PlayerModelInfo checks G_StandardHumanoid when setting up Kyle and alternate models. `game/g_client.cpp:G_SetG2PlayerModel`, `game/g_client.cpp:G_StandardHumanoid`, `game/g_client.cpp:G_SetSkin`, `game/g_client.cpp:G_SetG2PlayerModelInfo`
- **JK2MP** · applies · CG_RegisterClientModelname checks the model animation path against _humanoid/animation.cfg before accepting the client rig. `cgame/cg_players.c:CG_RegisterClientModelname`
  - JKX `bfbc90e79` · partial · ExportBotRoster binds roster GLMs through _humanoid.gla, requires a .q3anims file and emits torso and leg channels inheriting kyle_saber_style_model (87021d5d5). Human player_outcast_mp inherits Kyle. UpdateModelSetup skips arbitrary Outcast client model registration and retail required-clip fallback. `player.humanoid-binding.mp.decision`
- **JK3SP** · applies · G_StandardHumanoid gates bindings in G_SetG2PlayerModelInfo and slope pose selection. `game/g_client.cpp:G_StandardHumanoid`
- **JK3MP** · applies · CG_RegisterClientModelname validates humanoid player media. CG_G2AnimEntModelLoad resolves a separate animation index for NPC models. `cgame/cg_players.c:CG_RegisterClientModelname`, `cgame/cg_players.c:CG_G2AnimEntModelLoad`
  - JKX `bfbc90e79` · partial · UpdateModelSetup resolves roster bodies and team skins. SetupGameModelMP rejects missing voice, mesh or mismatched joint counts, names and parents before SetModel (571fe5c9d). This covers player and bot substitutions, separate from CG_G2AnimEntModelLoad selecting independent NPC animation libraries. Resolverator locates Character.inl at line 35 but returns no stable block for the validation body. Keep its three review axes pending. Also supports `player.network-appearance`. `player.humanoid-binding.mp.dispatch`

Discovery evidence in [client rig discovery](jkx-combat-source-inventory.md#client-rig-discovery).

### Scope player-idle-variation

**Select an idle variation after inactivity** · `player.idle-variation`

Starting a different idle after a quiet interval is independent of looping the active animation in player.animation-loop.

- **JK2SP** · applies · G_CheckClientIdle filters player input and camera state in client processing. `game/g_active.cpp:G_CheckClientIdle`
- **JK2MP** · excluded · The movement pose and client lerp frames do not schedule an alternate standing clip from elapsed inactivity.
- **JK3SP** · applies · G_CheckClientIdle filters zoom and animation state after movement. `game/g_active.cpp:G_CheckClientIdle`
- **JK3MP** · applies · G_CheckClientIdle checks spectator eligibility and requests a held idle through G_SetAnim. `game/g_active.c:G_CheckClientIdle`

Discovery evidence in [native active client discovery](jkx-player-source-inventory.md#native-active-client-discovery).

### Scope player-item-gaze

**Select a nearby item as a gaze target** · `player.item-gaze`

player.look chooses an enemy. G_FindLookItem rates visible pickups as a separate fallback during look selection.

- **JK2SP** · applies · Client processing falls back to G_FindLookItem when choosing a look target. `game/g_active.cpp:G_FindLookItem`
- **JK2MP** · excluded · CG_G2PlayerAngles orients the model from player angles. There is no pickup scan feeding a gaze target.
- **JK3SP** · applies · G_FindLookItem supplies newLookTarget during Academy client processing. `game/g_active.cpp:G_FindLookItem`
- **JK3MP** · excluded · Q3_LookTarget and NPC_TempLookTarget assign explicit targets. Replicating those targets does not select a nearby pickup for the player.

Discovery evidence in [native active client discovery](jkx-player-source-inventory.md#native-active-client-discovery).

### Scope player-jetpack-pose

**Choose a directional jetpack flight pose** · `player.jetpack-pose`

The airborne legs request depends on velocity in view space and existing Force jump animation, separately from player.flight movement integration.

- **JK2SP** · excluded · Outcast SP Force jumps do not expose the Academy jetpack movement state.
- **JK2MP** · excluded · Outcast MP lacks the Academy jetpack holdable and PM_JETPACK mode.
- **JK3SP** · applies · PM_JetPackAnim compares lateral and forward speed while protecting a current Force jump. `game/bg_pmove.cpp:PM_JetPackAnim`
- **JK3MP** · applies · PmoveSingle handles PM_JETPACK directly. Right and left commands take precedence over forward and back when continuing the airborne legs pose. `game/bg_pmove.c:PmoveSingle`
  - JKX `bfbc90e79` · blocked · Retail g_active selects PM_JETPACK and PmoveSingle continues lateral-first flight poses. PlayerAnimation instead calls JumpPose for timed predicted jumpMove clips (abc7b9e54). The MP command and prediction state lack an active jetpack mode to drive sustained directional poses. Campaign rocket troopers are separate.

Discovery evidence in [native movement discovery](jkx-player-source-inventory.md#native-movement-discovery).
- **JK3MP** · missing. codemp PmoveSingle handles PM_JETPACK with right and left commands before forward or backward. MP BeginMove has no PM_JETPACK owner. PlayerAnimation.inl includes the directional in-air names in its jump table but never selects them from an active MP jetpack.

### Scope player-jump-attack-hull

**Restore collision bounds after a dual jump attack** · `player.jump-attack-hull`

The dual forward jump raises the bottom of the hull and defers restoration when obstructed. This is separate from crouching and the lateral saber jump in player.academy-traversal.

- **JK2SP** · excluded · The Outcast SP move set lacks the dual forward jump.
- **JK2MP** · excluded · The Outcast MP saber set lacks BOTH_JUMPATTACK6.
- **JK3SP** · applies · G_CheckClampUcmd changes mins for BOTH_JUMPATTACK6 and G_FixMins retries recovery. `game/g_active.cpp:G_FixMins`
- **JK3MP** · applies · PM_CheckDualForwardJumpDuck and PM_CheckFixMins handle the predicted attack hull. `game/bg_pmove.c:PM_CheckDualForwardJumpDuck`, `game/bg_pmove.c:PM_CheckFixMins`

Discovery evidence in [native movement discovery](jkx-player-source-inventory.md#native-movement-discovery).

### Scope player-lean-eligibility

**Admit lean and interrupt a dodge when permitted** · `player.lean-eligibility`

player.view-input constrains view angles. Lean has separate stationary input, obstacle, recovery and attack eligibility rules.

- **JK2SP** · applies · PM_UpdateViewAngles handles lateral lean offsets and debounce inline. `game/bg_pangles.cpp:PM_UpdateViewAngles`
- **JK2MP** · excluded · The movement command path has no player lean offset or use-plus-strafe admission gate. Lateral input does not interrupt a dodge to enter the campaign lean state.
- **JK3SP** · applies · G_OkayToLean receives different interruption permissions from view and saber callers. `game/bg_pangles.cpp:G_OkayToLean`
- **JK3MP** · excluded · The movement command path has no player lean offset or use-plus-strafe admission gate. Lateral input does not interrupt a dodge to enter the campaign lean state.

Discovery evidence in [equipment utility discovery](jkx-weapon-source-inventory.md#equipment-utility-discovery).

### Scope player-local-events

**Deliver local campaign player events** · `player.local-events`

network.command-events covers the MP predictable stream. SP delivers movement events to local gameplay via the previous sequence index.

- **JK2SP** · applies · PM_AddEvent queues and ClientEvents consumes the SP sequence. `game/bg_pmove.cpp:PM_AddEvent`, `game/g_active.cpp:ClientEvents`
- **JK2MP** · excluded · The predictable MP ring and payload are already scoped to network.command-events.
- **JK3SP** · applies · ClientEvents processes newly queued PM_AddEvent entries in the SP frame. `game/bg_pmove.cpp:PM_AddEvent`, `game/g_active.cpp:ClientEvents`
- **JK3MP** · excluded · The MP predictable event stream belongs to network.command-events.

Discovery evidence in [native active client discovery](jkx-player-source-inventory.md#native-active-client-discovery), [native movement discovery](jkx-player-source-inventory.md#native-movement-discovery).

### Scope player-mp-runwalk-fix

**Synchronize the optional run and walk clip correction** · `player.mp-runwalk-fix`

The OpenJK legacy fix flag changes clip choice, independently of footstep timing. Verify release provenance separately before using it as a vanilla requirement.

- **JK2SP** · excluded · Campaign clip selection has no server legacy-fix negotiation.
- **JK2MP** · excluded · Outcast MP movement does not consume the Academy CS_LEGACY_FIXES switch.
- **JK3SP** · excluded · Academy SP does not negotiate the multiplayer correction.
- **JK3MP** · applies · BG_AreRunWalkAnimsFixed reads g_fixRunWalkAnims on the server and CS_LEGACY_FIXES on clients for non-saber locomotion. `game/bg_pmove.c:BG_AreRunWalkAnimsFixed`

Discovery evidence in [native movement discovery](jkx-player-source-inventory.md#native-movement-discovery).

### Scope player-mp-taunt

**Admit a player gesture and choose its animation** · `player.mp-taunt`

Player requests can fail on movement or busy state. Jedi chatter cooldown in jedi.taunt is unrelated to these command animations.

- **JK2SP** · excluded · The taunt command calls G_Taunt and PM_TorsoAnimation consumes the 100 ms request. This gesture is already assigned to player.campaign-taunt.
- **JK2MP** · applies · PM_Animate checks BUTTON_GESTURE, timers and hand extension before EV_TAUNT. `game/bg_pmove.c:PM_Animate`
- **JK3SP** · applies · G_SetTauntAnim handles commands including bow, meditate and flourish. `game/g_cmds.cpp:G_SetTauntAnim`
- **JK3MP** · applies · G_SetTauntAnim checks movement and mode before accepting the selected request. `game/g_active.c:G_SetTauntAnim`

Discovery evidence in [native active client discovery](jkx-player-source-inventory.md#native-active-client-discovery).

### Scope player-network-animation

**Apply multiplayer player state to authoritative skeletal channels** · `player.network-animation`

Actual server bone playback drives saber bolt transforms after action selection. This is separate from accepting the model in player.network-appearance or selecting an animation.

- **JK2SP** · excluded · Campaign actors do not reconstruct an MP server pose from network player state.
- **JK2MP** · applies · WP_SaberPositionUpdate applies legs, lumbar, motion and saber lock frames inline. `game/w_saber.c:WP_SaberPositionUpdate`
- **JK3SP** · excluded · Campaign rig playback does not use a network player state projection.
- **JK3MP** · applies · G_UpdateClientAnims is called during server saber updates and death processing. `game/g_client.c:G_UpdateClientAnims`

Discovery evidence in [client rig discovery](jkx-combat-source-inventory.md#client-rig-discovery).

### Scope player-paired-holds

**Protect paired attacker and victim animations** · `player.paired-holds`

Paired grabs restrict movement and replacement beyond saber.lock-pose, which sets a particular duel lock frame.

- **JK2SP** · excluded · Outcast SP saber locks lack the Academy paired grab animation set.
- **JK2MP** · excluded · Outcast MP saber locks do not use Academy grapple attacker and victim states.
- **JK3SP** · applies · PM_LockedAnim protects active channels during NPC requests, movement and saber checks. `game/bg_panimate.cpp:PM_LockedAnim`
- **JK3MP** · applies · BG_InGrappleMove gates command processing and partner eligibility in w_saber. `game/bg_panimate.c:BG_InGrappleMove`

Discovery evidence in [native movement discovery](jkx-player-source-inventory.md#native-movement-discovery).

### Scope player-push-command

**Project a temporary push into movement input** · `player.push-command`

Raven combines the push with local command components until the deadline. Neither platform displacement in player.mover-push nor physical force application settles input projection.

- **JK2SP** · applies · BG_AddPushVecToUcmd transforms a pending push before movement. `game/g_active.cpp:BG_AddPushVecToUcmd`
- **JK2MP** · excluded · Damage and Force impulses modify velocity. Client movement has no separate push vector that it projects into forward and lateral command bytes.
- **JK3SP** · applies · BG_AddPushVecToUcmd projects onto the current movement axes and expires the request. `game/g_active.cpp:BG_AddPushVecToUcmd`
- **JK3MP** · applies · G_AddPushVecToUcmd manipulates authoritative commands for the active push. `game/g_active.c:G_AddPushVecToUcmd`

Discovery evidence in [native active motion discovery](jkx-player-source-inventory.md#native-active-motion-discovery).

### Scope player-slope-poses

**Select and unwind stepped standing poses on slopes** · `player.slope-poses`

Foot height differences choose discrete clips and recalc deadlines. player.ground-ik covers releasing continuous joint overrides.

- **JK2SP** · applies · PM_AdjustStandAnimForSlope compares foot traces during standing. `game/bg_pmove.cpp:PM_AdjustStandAnimForSlope`
- **JK2MP** · excluded · Neither standing animation selection nor client leg orientation steps through the campaign slope pose series and back to level.
- **JK3SP** · applies · PM_AdjustStandAnimForSlope checks compatible actors and rate-limits changes. `game/bg_pmove.cpp:PM_AdjustStandAnimForSlope`
- **JK3MP** · applies · PM_LegsSlopeBackTransition unwinds the standing adjustment selected by PM_AdjustStandAnimForSlope. `game/bg_pmove.c:PM_AdjustStandAnimForSlope`, `game/bg_pmove.c:PM_LegsSlopeBackTransition`

Discovery evidence in [native movement discovery](jkx-player-source-inventory.md#native-movement-discovery).

### Scope player-soulcal-roll

**Allow a roll during the staff spin cancel window** · `player.soulcal-roll` → `player.roll`

PM_CanRollFromSoulCal is one pose admission branch in the existing player.roll rule. The staff exception does not replace clearance tests.

- **JK2SP** · excluded · No staff spin in Outcast SP. Ordinary rolls remain applicable.
- **JK2MP** · excluded · No staff spin in Outcast MP. Ordinary roll admission stays in player.roll.
- **JK3SP** · applies · Running roll admission allows the spin only above 250 and below 700 ms remaining. `game/bg_panimate.cpp:PM_CanRollFromSoulCal`
- **JK3MP** · applies · PM_TryRoll and command processing check the same bounded cancellation window. `game/bg_panimate.c:PM_CanRollFromSoulCal`

Discovery evidence in [native movement discovery](jkx-player-source-inventory.md#native-movement-discovery).

### Scope player-touch-dedup

**Deliver each solid touch callback once per movement result** · `player.touch-dedup`

ClientImpacts filters repeated entity numbers before invoking callbacks. This occurs after movement contacts and independently of trigger volume sweeps.

- **JK2SP** · applies · ClientImpacts filters the campaign touch list before dispatch. `game/g_active.cpp:ClientImpacts`
- **JK2MP** · applies · ClientImpacts checks repeated entries in the MP movement result. `game/g_active.c:ClientImpacts`
- **JK3SP** · applies · ClientImpacts deduplicates solid contacts independently of G_TouchTriggersLerped. `game/g_active.cpp:ClientImpacts`
- **JK3MP** · applies · ClientImpacts handles movement contacts separately from G_TouchTriggers. `game/g_active.c:ClientImpacts`

Discovery evidence in [native active client discovery](jkx-player-source-inventory.md#native-active-client-discovery).

## JKX reverse scope

### Reverse player-kick-flip-contact

**Resolve kick-flip impact damage and eligible knockdown after movement** · `player.kick-flip-contact`

The move producer writes a victim index. The server consumes and clears that index independently of the jump pose and checks the surviving victim before knockdown.

- **JK2SP** · excluded · Campaign acrobatics do not use the network forceKickFlip consumer.
- **JK2MP** · applies · Consume the one-based victim and resolve the impact on the server. `game/g_active.c:ClientThink_real`
- **JK3SP** · excluded · Academy campaign kick traces have their own combat owner.
- **JK3MP** · applies · Resolve the queued contact against a valid opponent and clear the pending victim. `game/g_active.c:ClientThink_real`

JKX caller evidence in `reverseDiscovery` under `player.kick-flip-contact` covers `jk2mp`, `jk3mp`.

### Reverse player-saber-gait

**Select Academy dual and staff locomotion clips from active blade configuration** · `player.saber-gait`

Walking and running can select different leg clips without changing stride cadence. The indexed JKX gait selector is campaign evidence only.

- **JK2SP** · excluded · Single-hilt gait has no dual or staff branch.
- **JK2MP** · excluded · Outcast prediction lacks Academy styles.
- **JK3SP** · applies · Select dual or staff movement according to the active saber state. `game/bg_pmove.cpp:PM_Footsteps`
- **JK3MP** · applies · Prediction uses style and holster state to choose ordinary or extended gait. `game/bg_pmove.c:PM_Footsteps`

JKX caller evidence in `reverseDiscovery` under `player.saber-gait` covers `jk3sp`.

### Reverse player-saber-speed

**Apply saber attack and direction restrictions to movement speed** · `player.saber-speed`

A change to the speed cap can occur without a gait change. The existing multiplayer modifier outcome covers class, roll and active powers separately.

- **JK2SP** · applies · Scale backward strikes and saber attack movement before simulation. `game/g_active.cpp:ClientThink_real`
- **JK2MP** · applies · Apply attack slowdown to the command using shared prediction state. `game/bg_pmove.c:BG_AdjustClientSpeed`
- **JK3SP** · applies · Include extended styles and special transition restrictions. `game/g_active.cpp:ClientAlterSpeed`
- **JK3MP** · applies · Apply attack limits and per-hilt movement scaling. `game/bg_pmove.c:BG_AdjustClientSpeed`

JKX caller evidence in `reverseDiscovery` under `player.saber-speed` covers `jk2sp`, `jk3sp`.

## Retail-first discovery

### Retail first callers

These definitions already had candidate assignments. The findings below confirm only the source consumer or explain why it remains uncertain. They preserve the original comparison axes, implementation state and gameplay evidence.

- mapped `player.mp-taunt` · JK2MP × 1 · `PM_Animate`. PmoveSingle calls PM_Animate. Gesture requires free torso, legs, weapon and hand state before HANDEXTEND_TAUNT, a one-second deadline and EV_TAUNT. This verifies the source scope only. The registered retail relationship is unresolved.
- mapped `saber.phase` · JK2SP × 1, JK3SP × 1 · `PM_SaberInBounce`. PM_WeaponLightsaber consumes the bounce predicate for B1 and D1 ranges ending at BL. Do not equate that overlap to all deflections.
- mapped `saber.phase` · JK2SP × 1, JK3SP × 1 · `PM_SaberInIdle`. PM_SetSaberMove and G_ReflectMissile use the idle set NONE, READY, DRAW and PUTAWAY to distinguish non-cut phases.
- mapped `saber.phase` · JK2SP × 1, JK3SP × 1 · `PM_SaberInKnockaway`. PM_SetSaberMove and Jedi_AttackDecide consume the K1 knockaway range independently of ordinary parry.
- mapped `saber.phase` · JK2SP × 1, JK3SP × 1 · `PM_SaberInParry`. PM_SetSaberMove and Jedi_AttackDecide recognize the five directional PARRY values separately from missile reflection.
- mapped `saber.phase` · JK2SP × 1, JK3SP × 1 · `PM_SaberInReflect`. PM_SetSaberMove distinguishes REFLECT_UP through REFLECT_LL. Academy also consults this range in interruption checks.
- mapped `saber.phase` · JK2SP × 1 · `PM_SaberInReturn`. Outcast PM_SaberInTransitionAny and G_CheckForStrongAttackMomentum call PM_SaberInReturn. Both bounds are LS_R_TL2BR, unlike the wider Academy test. This is a scope match only.
- mapped `saber.phase` · JK2SP × 1, JK3SP × 1 · `PM_SaberInSpecial`. PM_SetSaberMove and PM_NPCSaberAttackFromQuad consume the special-move switch. Academy adds moves including roll stab. The phase classification does not establish special availability.
- mapped `saber.phase` · JK2SP × 1, JK3SP × 1 · `PM_SaberInStart`. PM_SaberInTransitionAny and PM_TryRoll check the start range LS_S_TL2BR through LS_S_T2B before applying their own movement rules.
- mapped `player.humanoid-binding` · JK2SP × 1 · `G_SetG2PlayerModelInfo`. G_SetG2PlayerModel and G_DriveATST enter this binding routine. It invalidates bolt handles and consults G_StandardHumanoid before installing head and cervical bolts. The registered retail relationship is unresolved.
- mapped `saber.broken-response` · JK3SP × 1 · `PM_BrokenParryForParry`. PM_SaberLocked and PM_SaberBlocking translate the defending parry to an H1 reaction. The upper parry randomizes between top and bottom, while READY selects bottom.
- mapped `saber.chain-link` · JK3SP × 1 · `PM_SaberAnimTransitionMove`. PM_WeaponLightsaber and PM_SaberLocked request PM_SaberAnimTransitionMove to insert a move between the current pose and intended cut when needed.
- mapped `saber.bounce` · JK3SP × 1 · `PM_SaberBounceForAttack`. PM_SaberBlocking and WP_GetSaberDeflectionAngle use startQuad to choose B1 recoil, including the bottom-to-bottom-right fallback.
- mapped `saber.phase` · JK3SP × 1 · `PM_SaberInDeflect`. Academy PM_SaberCanInterruptMove checks the deflection range through LS_D1_B_ independently of the shorter bounce overlap.
- mapped `saber.phase` · JK3SP × 1 · `PM_SaberInReturn`. Academy PM_SaberInTransitionAny and PM_WeaponLightsaber accept return moves through LS_R_T2B. Outcast uses a single matching value.
- mapped `saber.transition` · JK3SP × 1 · `PM_SaberInTransition`. The inclusive LS_T1_BR__R through LS_T1_BL__L predicate feeds PM_SaberInTransitionAny, PM_SaberCanInterruptMove and PM_WeaponLightsaber. It is also a supporting predicate for saber.phase, not an extra action.
- mapped `player.jump-attack-hull` · JK3SP × 1 · `G_FixMins`. G_CheckClampUcmd retries G_FixMins after jump attack hull changes. A traced clearance test restores default mins or leads to a crouched fallback. The registered retail relationship is unresolved.
- unresolved · JK2SP × 1, JK3SP × 1 · `PM_BrokenParryForAttack`. M021 groups both break helpers. WP_SaberDamageTrace maps the attacking startQuad to LS_V1 variants here. The registered broken-response outcome only covers a defending quadrant mapped to LS_H1. Separate attacker recoil or identify its owning outcome.
- unresolved · JK2SP × 1 · `PM_SaberInDeflect`. The Outcast PM_SaberInDeflect predicate includes LS_D1_B_ but AI_Jedi.cpp only declares it and comments out the test. No active caller identified. Academy PM_SaberCanInterruptMove cannot establish Outcast reachability.
- unresolved · JK3SP × 1 · `PM_SaberStartTransAnim`. M011 references PM_SaberStartTransAnim, but PM_SetAnimFinal uses this helper to multiply playback speed by override, equipped hilt and style factors. The registered chain-link outcome chooses an intermediate move. Identify the playback-rate owner separately.

### Retail first motion

Trace command restrictions and mounted control separately from native movement execution. Actor, rider and vehicle ownership require independent comparison.

- excluded · JK2MP × 27 · `AddFloat`, `sin`, `vsprintf`. bg_lib supplies VM fallback libc, numeric and formatting primitives. Porting the QVM runtime is outside the native game module.
- excluded · JK2MP × 6, JK3MP × 6 · `BG_Alloc`, `BG_StringAlloc`, `BG_TempFree`. BG arena and scratch allocator methods back bot and configuration parsing. Heap layout is outside gameplay scope.
- supporting `player.network-appearance` · JK3MP × 2 · `BG_FileExists`, `BG_ModelCache`. Probe and precache candidate Ghoul2 models before player registration or Siege equipment setup.
- supporting `world.emplacement` · JK3MP × 1, JK3SP × 1 · `BG_EmplacedView`. Constrain mounted yaw to the authored arc and report excess turn to the caller.
- new `weapon.item-definitions` · JK2MP × 5, JK2SP × 3, JK3MP × 6, JK3SP × 3 · `BG_FindItem`, `BG_FindItemForWeapon`, `FindItemForWeapon`. Resolve table rows by name, pickup type or weapon tag for grants and inventory checks.
- supporting `force.eligibility` · JK2MP × 1, JK3MP × 1 · `BG_CanUseFPNow`. BG_CanUseFPNow filters state and match restrictions before Force activation.
- new `force.mp-validation` · JK2MP × 1 · `BG_LegalizedForcePowers`. Enforce rank budget, team alignment and disabled powers on an incoming MP build string independently of the menu.
- supporting `force.eligibility` · JK2MP × 1, JK3MP × 1 · `BG_HasYsalamiri`. The Ysalamiri predicate suppresses powers and feeds client feedback.
- supporting `force.selector-cycle` · JK2MP × 1, JK3MP × 1 · `BG_ProperForceIndex`. BG_CycleForce and CG_DrawForceSelect translate sorted and internal power positions.
- supporting `presentation.mp-holdables` · JK3MP × 1 · `BG_IsItemSelectable`. BG_CycleInven and the selector use this filter before accepting a holdable.
- supporting `player.network-appearance` · JK3MP × 1 · `BG_IsValidCharacterModel`. BG_ValidateSkinForTeam and CG_RegisterClientModelname check eligible player models.
- supporting `network.command-replay` · JK2MP × 1, JK3MP × 1 · `BG_PlayerTouchesItem`. G_TouchTriggers and CG_TouchItem share the pickup overlap test.
- new `modes.map-rotation` · JK3MP × 1 · `BG_GetGametypeForString`. Convert an arena mode string for game-type caching and vote validation.
- supporting `combat.pain` · JK2MP × 1 · `BG_AddPainTwitch`. BG_G2PlayerAngles adds a timed angular reaction to received pain feedback.
- new `player.network-pose` · JK2MP × 2, JK3MP × 4 · `BG_G2ClientNeckAngles`, `BG_G2ClientSpineAngles`, `BG_G2PlayerAngles`, `BG_SwingAngles`. Render and server pose updates derive spine, neck and model axes from player or NPC state before attaching equipment.
- supporting `player.network-animation` · JK3MP × 1 · `BG_FixWeaponAttackAnim`. Select the weapon-dependent attack clip for remote skeletal playback.
- supporting `combat.death-pose` · JK2MP × 1, JK2SP × 1, JK3MP × 2, JK3SP × 1 · `BG_InDeathAnim`, `BG_InSpecialDeathAnim`, `PM_InSpecialDeathAnim`. Distinguish ordinary or exceptional death clips from live locomotion.
- supporting `saber.lock-pose` · JK3MP × 2, JK3SP × 2 · `BG_InSaberLock`, `BG_InSaberLockOld`, `PM_InSaberLock`, `PM_InSaberLockOld`. Identify the active lock frame family including legacy lock animations.
- supporting `saber.lock-release` · JK3MP × 3, JK3SP × 4 · `BG_SaberLockBreakAnim`, `PM_SaberLockBreakAnim`, `PM_SuperBreakWinAnim`. Classify win, loss and break animations before leaving paired combat.
- supporting `saber.broken-response` · JK3MP × 2 · `BG_BrokenParryForAttack`, `BG_BrokenParryForParry`. Select the broken response to an attack or parry using its movement quadrant.
- supporting `saber.knockaway` · JK3MP × 1 · `BG_KnockawayForParry`. Translate the original parry direction to the corresponding knockaway.
- supporting `player.get-up` · JK2SP × 1, JK3MP × 3, JK3SP × 6 · `BG_InKnockDown`, `PM_GetupAnimNoMove`, `PM_KnockDownAnim`. Separate grounded knockdown, ordinary recovery and optional rolling or Force-assisted get-up eligibility.
- new `player.mp-flip-pose` · JK2MP × 2, JK3MP × 4 · `BG_DirectFlippingAnim`, `BG_FlipPart`, `BG_FlippingAnim`, `BG_InBackFlip`. Identify airborne flip clips and the phase of a flip during command arbitration.
- supporting `player.academy-traversal` · JK3SP × 4 · `PM_CheckGrabWall`, `PM_InBackFlip`, `PM_InButterfly`, `PM_InReboundRelease`. PM_CheckJump and movement processing classify wall holds, releases, vertical runs and flips before applying traversal adjustments.
- supporting `player.mp-taunt` · JK3MP × 1, JK3SP × 1 · `BG_FullBodyTauntAnim`. Recognize full-body gestures when arbitration checks animation ownership.
- supporting `saber.kata` · JK3MP × 2, JK3SP × 5 · `BG_InKataAnim`, `PM_CheckStaffKata`, `PM_SaberMoveOkayForKata`. Filter existing kata state and supported stance before entering staff or dual special attacks.
- supporting `saber.phase` · JK2MP × 2, JK3MP × 6, JK3SP × 2 · `BG_InExtraDefenseSaberMove`, `BG_SaberInSpecialAttack`, `PM_SaberInAttackPure`. Classify active attack, defense, return and transition phases for saber command arbitration.
- new `saber.stab-down` · JK3MP × 1, JK3SP × 3 · `BG_StabDownAnim`, `PM_CheckStabDown`, `PM_GoingToAttackDown`, `PM_StabDownAnim`. Test a downed target and recognize the resulting downward finisher independently of ordinary directional cuts.
- new `saber.kick-selection` · JK3MP × 1, JK3SP × 10 · `BG_KickMove`, `PM_CheckAltKickAttack`, `PM_TryAirKick`. Check eligible opponents and choose grounded, airborne or multi-target kicks before contact timing.
- new `saber.ready-pose` · JK2MP × 1, JK3MP × 2, JK3SP × 1 · `BG_InSaberStandAnim`, `BG_SaberStanceAnim`, `PM_ReadyPoseForSaberAnimLevel`. Resolve the saber-ready animation from current stance or style.
- supporting `player.roll` · JK2SP × 1, JK3MP × 4, JK3SP × 3 · `BG_InRoll2`, `G_StartRoll`, `PM_RollingAnim`. Identify or start the roll pose for a roll request.
- supporting `player.slope-poses` · JK2SP × 3, JK3MP × 2, JK3SP × 3 · `BG_InSlopeAnim`, `PM_AnglesForSlope`, `PM_InSlopeAnim`, `PM_ResetAnkleAngles`. Classify slope poses and adjust or reset leg alignment to a support plane.
- new `player.walk-classification` · JK3MP × 1 · `PM_WalkingAnim`. Identify walking poses for multiplayer movement and animation decisions.
- supporting `saber.deflect` · JK3MP × 1 · `PM_SaberDeflectionForQuad`. Choose the deflected move from the incoming quadrant.
- excluded · JK2MP × 1, JK3MP × 1, JK3SP × 1 · `BG_ExternThisSoICanRecompileInDebug`, `PM_DebugLegsAnim`. Debug-only animation diagnostics or recompilation stub, independent of movement execution.
- new `player.animation-timescale` · JK2SP × 1, JK3SP × 1 · `PM_GetTimeScaleMod`. Derive animation playback time scaling before applying a campaign animation.
- supporting `saber.special-pose` · JK2MP × 2, JK3MP × 2, JK3SP × 3 · `PM_ForceJumpingAnim`, `PM_JumpingAnim`, `PM_SpinningAnim`. Test animated jump, spin or Force ownership separately from the active saber move.
- supporting `player.duck` · JK3MP × 1 · `BG_CrouchAnim`. Classify a crouched animation for posture checks.
- new `player.animation-events` · JK3MP × 3 · `BG_ParseAnimationEvtFile`, `CheckAnimFrameForEventType`, `ParseAnimationEvtBlock`. Parse model event timing and retain the intended event of each type per frame.
- new `player.animation-library` · JK2MP × 2, JK2SP × 4, JK3MP × 9, JK3SP × 5 · `BG_AnimLength`, `BG_ParseAnimationFile`, `PM_ValidateAnimRange`. Resolve animation library availability, frame spans and timing for the current model.
- supporting `player.channel-holds` · JK2MP × 1, JK2SP × 1, JK3MP × 5, JK3SP × 1 · `BG_SetAnimFinal`, `BG_StartLegsAnim`, `PM_StartLegsAnim`. Assign or complete independent legs and torso timers before accepting replacement animation.
- new `player.limb-ik` · JK3MP × 1, JK3SP × 1 · `BG_IK_MoveArm`, `BG_IK_MoveLimb`. Drive the constrained limb toward its target using the active rig.
- new `vehicle.walker-pose` · JK3MP × 1 · `BG_G2ATSTAngles`. Resolve walker rig orientation for client and server pose construction.
- new `player.network-pose` · JK3MP × 1 · `BG_UpdateLookAngles`. Blend the head look direction consumed by BG_G2PlayerAngles.
- supporting `saber.attack-motion` · JK3MP × 2, JK3SP × 2 · `PM_AdjustAnglesForDualJumpAttack`, `PM_AdjustAnglesForSpinProtect`, `PM_CmdForSaberMoves`. Translate active saber specials into constrained movement or facing for the current animation phase.
- supporting `player.mp-taunt` · JK3MP × 1 · `PM_Animate`. Handle gesture input during movement with mounted and hand-state restrictions.
- supporting `network.command-replay` · JK3MP × 1 · `PM_BGEntForNum`. Map shared pmove entity references to server or predicted entity storage.
- supporting `player.network-animation` · JK3MP × 1 · `PM_CanSetWeaponAnims`. PM_Weapon checks animation ownership before overwriting weapon channels.
- new `vehicle.flight-control` · JK2SP × 1, JK3MP × 5, JK3SP × 4 · `PM_FlyVehicleMove`, `PM_SetVehicleAngles`, `PM_pitch_roll_for_slope`. Sample hover support, orient the vehicle and enforce controlled turns during vehicle pmove.
- new `vehicle.rider-weapon` · JK3MP × 3, JK3SP × 3 · `PM_CheckInVehicleSaberAttackAnim`, `PM_VehicleWeapon`, `PM_WeaponOkOnVehicle`. Choose an allowed rider weapon or fallback and manage its mounted animation.
- new `vehicle.mounted-aim` · JK3MP × 1 · `BG_VehTraceFromCamPos`. Trace from the chase camera and compensate for mounted muzzle or target motion before firing.
- supporting `weapon.rocket` · JK3MP × 1 · `PM_RocketLock`. Update acquisition and lock timing during the charged shot.
- supporting `player.force-jump` · JK2SP × 1, JK3MP × 1, JK3SP × 5 · `G_GroundDistance`, `PM_PredictJumpSafe`, `PM_SetJumped`. Check elevation and launch restrictions and preserve the takeoff reference for later movement.
- new `player.flight-dispatch` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `PM_SetSpecialMoveValues`. Set the movement solver mode from actor flight state. Academy also distinguishes vehicle hover and fighter flight and exempts actual MP players.
- new `player.use-repeat` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `PM_Use`. Debounce held use requests before emitting another use event.
- new `vehicle.hyperspace` · JK3MP × 2 · `PM_VehFaceHyperspacePoint@1`, `PM_VehFaceHyperspacePoint@2`. Constrain ship facing to the hyperspace target before the transfer.
- new `vehicle.mounted-aim` · JK3MP × 1 · `PM_VehicleViewAngles`. Apply pilot view constraints when translating a rider command to vehicle control.
- supporting `player.swim` · JK2SP × 1, JK3SP × 1 · `PM_SetWaterHeight`. Sample water height relative to the actor to determine immersion.
- supporting `player.collision-impact` · JK3MP × 1 · `Client_CheckImpactBBrush`. PM_ClientImpact checks a destructible brush before allowing impact movement to continue.
- supporting `player.idle-variation` · JK3MP × 2 · `G_ActionButtonPressed`, `G_StandingAnim`. G_CheckClientIdle examines movement buttons and eligible idle stances before playing idle variations.
- new `weapon.immediate-fire` · JK3MP × 1 · `G_CheapWeaponFire`. PM_Weapon forwards a fire event to immediate server weapon execution where the ordinary event path is bypassed.
- new `player.hazard-loop` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `G_SetClientSound`. Assign or clear the damaging-liquid sound loop separately from periodic health loss.
- supporting `network.special-broadcast` · JK2MP × 2 · `G_UpdateForceSightBroadcasts`, `G_UpdateJediMasterBroadcasts`. G_UpdateClientBroadcasts adds special spectator visibility for the Jedi Master or Force Sight.
- excluded · JK3MP × 1 · `G_VehicleAttachDroidUnit`. The direct g_active droid attachment call is commented out. The function alone cannot establish this rider path.
- supporting `presentation.hit-feedback` · JK2MP × 2, JK2SP × 1, JK3MP × 2, JK3SP × 1 · `P_DamageFeedback`, `P_SetTwitchInfo`. ClientEndFrame packages received damage direction, intensity or twitch for player feedback.
- new `combat.environment` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `P_WorldEffects`. Client frame processing applies recurring drowning or damaging-liquid exposure independently of impact damage.
- new `player.movement-trace` · JK3MP × 1 · `SV_PMTrace`. Provide the authoritative trace hook used by player movement.
- new `modes.spectator-follow` · JK2MP × 1, JK3MP × 1 · `SpectatorClientEndFrame`. ClientEndFrame copies the followed player state or leaves follow mode if the subject is no longer valid.
- new `combat.corpse-queue` · JK2MP × 3, JK3MP × 4 · `BodySink`, `CopyToBodyQue`, `InitBodyQue`, `MaintainBodyQueue`. Initialize and recycle MP corpse slots during respawn or team transition, with timed sinking and removal.
- new `network.userinfo` · JK2MP × 1, JK3MP × 3 · `ClientCleanName`, `G_ValidateUserinfo`, `Svcmd_ToggleUserinfoValidation_f`. Sanitize player names and in Academy apply configurable validation before publishing user information.
- new `network.client-admission` · JK2MP × 1, JK3MP × 2 · `ClientConnect`, `CompareIPs`. Validate a new client or bot before allocating play state, including Academy address comparison.
- excluded · JK2MP × 1, JK3MP × 1 · `G_DebugWrite`. Debug file logging is independent of client connection policy.
- new `modes.master-saber` · JK2MP × 3, JK3MP × 3 · `JMSaberThink`, `JMSaberTouch`, `SP_info_jedimaster_start`. Install the neutral saber pickup and maintain its touch and respawn behavior.
- supporting `modes.duel-start` · JK3MP × 3 · `SP_info_player_duel`, `SP_info_player_duel1`, `SP_info_player_duel2`. Register duel and role-specific player start markers for arena selection.
- new `modes.team-spawn` · JK2MP × 2, JK3MP × 2 · `SP_info_player_imperial`, `SP_info_player_rebel`, `SP_info_player_start_blue`, `SP_info_player_start_red`. Register faction and team starts for subsequent spawn selection.
- supporting `modes.intermission-pose` · JK2MP × 1, JK3MP × 3 · `SP_info_player_intermission`, `SP_info_player_intermission_blue`, `SP_info_player_intermission_red`. Supply shared or team-specific intermission camera markers.
- excluded · JK2MP × 1, JK3MP × 1 · `SelectNearestDeathmatchSpawnPoint`. SelectSpawnPoint returns SelectRandomFurthestSpawnPoint before the commented proximity reroll code.
- [Scripted occupancy](jkx-world-source-inventory.md#scope-world-script-occupancy) · JK3MP × 1 · `SpotWouldTelefrag2` (formerly filed under `modes.start-occupancy`). Check overlap before MoveOwner or scripted solidity changes make the destination solid.
- new `modes.team-leader` · JK2MP × 1, JK3MP × 1 · `TeamLeader`. SetTeam searches current team leadership before transferring leader status.
- new `modes.master-saber` · JK3MP × 1 · `SelectRandomDeathmatchSpawnPoint`. Academy G_InitGame selects a random spawn for a missing Jedi Master saber. Ordinary player starts use the furthest selector.
- excluded · JK2MP × 1 · `SelectRandomDeathmatchSpawnPoint`. Outcast SelectSpawnPoint returns the furthest selector. The older random reroll is commented out.
- new `weapon.pickup-touch` · JK2SP × 2, JK3SP × 2 · `BG_CanItemBeGrabbed`, `BG_PlayerTouchesItem`. Gate client-side pickup through distance and item eligibility before reporting the predicted event.
- supporting `systems.save` · JK2SP × 6, JK3SP × 4 · `sg_export`, `sg_import`, `sg_import@2`. Paired campaign save import and export methods serialize animation, player or vehicle data. Member encoding is not a new game decision.
- supporting `player.local-events` · JK2SP × 1, JK3SP × 1 · `AddEventToPlayerstate`. Append an event to the cyclic player-state queue for client consumption.
- unresolved · JK2SP × 1, JK3SP × 1 · `CurrentPlayerstateEvent`. The accessor reads the last ring entry, but no indexed live caller establishes which event consumes it.
- supporting `player.academy-traversal` · JK3SP × 3 · `G_ForceWallJumpStrength`, `PM_AdjustAnglesForLongJump`, `PM_AdjustAnglesForWallRunUpFlipAlt`. Supply rebound strength and constrain facing through wall exits and long leaps.
- supporting `player.get-up` · JK2SP × 1, JK3SP × 2 · `G_MinGetUpTime`, `PM_AdjustAnglesForKnockdown`. Keep the player facing within recovery constraints until the applicable get-up window.
- new `saber.kick-selection` · JK3SP × 1 · `PM_AdjustAnglesForBFKick`. G_CheckClampUcmd fixes orientation during the selected back-front kick.
- new `saber.grapple` · JK3SP × 3 · `G_GrabClient`, `PM_AdjustAnglesForGrapple`, `PM_TryGrab`. Check and align a valid victim for the close-range grapple command.
- new `player.monster-capture` · JK3SP × 1 · `PM_AdjustAnglesForHeldByMonster`. G_HeldByMonster constrains victim orientation while another actor owns movement.
- new `saber.stab-down` · JK3SP × 1 · `PM_AdjustAnglesForStabDown`. Apply the dedicated facing adjustment during the grounded finisher.
- new `saber.pull-attack` · JK3SP × 3 · `G_PullAttack`, `PM_AdjustAnglesToPuller`, `PM_CheckPullAttack`. Gate the special Force pull attack and coordinate the puller and target commands during its approach.
- supporting `player.view-input` · JK3SP × 1 · `PM_LockAngles`. G_CheckClampUcmd preserves authored facing when control of view angles is restricted.
- unresolved · JK2SP × 1, JK3SP × 1 · `PM_ScaleUcmd`. Vehicle pitch-rate scaling exists in PM_ScaleUcmd, but an active command consumer is unconfirmed.
- new `player.turn-pose` · JK2SP × 3, JK3SP × 3 · `PM_GetTurnAnim`, `PM_StandingAnim`, `PM_TurnAnimForLegsAnim`. CG_PlayerAnimation and torso processing classify standing clips and choose matching directional turn animations.
- new `player.wind-pose` · JK3SP × 1 · `TorsoAgainstWindTest`. PM_TorsoAnimation can substitute an environmental wind reaction when the player is free to pose.
- new `saber.backflip-attack` · JK3SP × 2 · `PM_CheckBackflipAttackMove`, `PM_SaberBackflipAttackMove`. Select a backward acrobatic attack in movement processing rather than an ordinary backward cut.
- supporting `saber.flip` · JK3SP × 1 · `PM_CheckFlipOverAttackMove`. PM_SaberAttackForMovement and aim-dependent targeting check the flip-over attack.
- supporting `saber.strong-leap` · JK3SP × 1 · `PM_CheckJumpForwardAttackMove`. Check the forward jumping attack request before directional attack selection.
- supporting `saber.lunge` · JK3SP × 1 · `PM_CheckLungeAttackMove`. Gate a lunge from the current input and movement state.
- new `saber.parry-counter` · JK3SP × 1 · `PM_CheckPlayerAttackFromParry`. PM_SaberAttackForMovement checks the current parry for a counterattack opportunity.
- new `saber.dual-mirror` · JK3SP × 1 · `PM_CanDoDualDoubleAttacks`. Check hilt permission and nearby opposing targets before substituting a dual directional attack.
- new `saber.guard-eligibility` · JK3SP × 2 · `PM_CheckClearSaberBlock`, `PM_SaberBlocking`. Clear obsolete block state and determine whether the current saber action permits defense.
- new `saber.inverted-attack` · JK3SP × 1 · `PM_CheckUpsideDownAttack`. PM_WeaponLightsaber can replace a ready attack with a hanging inverted special after checking style and geometry.
- supporting `player.touchdown` · JK2SP × 1, JK3SP × 1 · `PM_CrashLandDamage`. PM_CrashLand converts the landing severity to damage and suppresses duplicate pain feedback.
- new `weapon.sp-charge` · JK2SP × 1, JK3SP × 1 · `PM_DoChargingAmmoUsage`. PM_Weapon deducts campaign ammunition as the charged shot crosses weapon-specific thresholds.
- new `weapon.droid-melee` · JK2SP × 1, JK3SP × 1 · `PM_DroidMelee`. Distinguish droid melee classes when applying weapon delay and melee modifiers.
- supporting `force.button` · JK2SP × 1 · `PM_ForcePower`. Latch the Force use button and issue an event on its initial press.
- excluded · JK2SP × 1 · `PM_Inventory`. Empty inventory placeholder in player movement. Item use dispatches through campaign commands.
- supporting `npc.specialist-saber-droid` · JK3SP × 1 · `PM_SaberDroidWeapon`. Process saber droid weapon delays and reactions separately from ordinary Jedi attacks.
- supporting `saber.throw` · JK3SP × 1 · `PM_SaberThrowable`. PM_WeaponLightsaber checks hilt throw eligibility before interpreting alternate attack.
- new `player.pose-bounds` · JK2SP × 1, JK3SP × 1 · `PM_SetBounds`. Pmove sets the applicable player hull before posture handling.
- new `player.walk-classification` · JK2SP × 1, JK3SP × 1 · `PM_WalkingAnim`. PM_TorsoAnimation recognizes walking cycles when selecting the upper body pose.
- new `weapon.wampa-timing` · JK3SP × 1 · `PM_WeaponWampa`. PM_Weapon dispatches Wampa-specific weapon timing.
- new `presentation.attack-camera` · JK3SP × 2 · `G_CamCircleForLegsAnim`, `G_CamPullBackForLegsAnim`. G_CheckClampUcmd adjusts camera orbit or pullback according to active leg animation.
- supporting `player.roll` · JK3SP × 1 · `G_CheckRollSafety`. Verify path safety before allowing a rolling get-up or continuing a forced roll.
- new `saber.kick-contact` · JK3SP × 1 · `G_KickTrace`. Trace the current kick against a victim before choosing damage or a thrown death reaction.
- supporting `npc.match-player-weapon` · JK2SP × 1, JK3SP × 1 · `G_MatchPlayerWeapon`. NPC_Begin or Academy class setup matches the player weapon with a fallback for unsupported choices.
- supporting `combat.death-pose` · JK3SP × 1 · `G_ThrownDeathAnimForDeathAnim`. G_KickTrace translates an ordinary death animation to a thrown variant.
- new `player.campaign-userinfo` · JK2SP × 3, JK3SP × 3 · `ClientCleanName`, `ClientConnect`, `ClientUserinfoChanged`. Campaign connection initializes name and userinfo. Academy model changes reuse userinfo processing without a new connection.
- excluded · JK2SP × 3, JK3SP × 1 · `ForceClientSkin`, `G_ActivatePersonalShield`, `G_NextTestAxes`, `G_PilotXWing`. Test-axis selection and legacy skin, shield and cheat pilot helpers do not establish standard campaign character initialization.
- new `player.campaign-model-swap` · JK3SP × 2 · `G_AddWeaponModels`, `G_RemovePlayerModel`. G_ChangePlayerModel detaches the old representation and refreshes the selected weapon models.
- supporting `player.humanoid-binding` · JK3SP × 2 · `G_BoneOrientationsForClass`, `G_ClassHasBadBones`. Neck and spine calculations consult class-specific skeletal conventions and unsupported bones.
- new `npc.animal-player-readiness` · JK3SP × 1 · `G_PlayerSpawned`. AI_Animal checks active team state and the initial enter-time delay before assuming the player is available.
- new `saber.campaign-hilt-selection` · JK3SP × 1 · `G_SetSabersFromCVars`. G_InitPlayerFromCvars and Pickup_Saber resolve the selected Academy hilt names into equipment.
- supporting `systems.travel` · JK2SP × 1, JK3SP × 1 · `Player_CacheFromPrevLevel`. ClearRegisteredItems precaches character equipment retained from the previous mission.
- supporting `systems.campaign-start` · JK2SP × 2, JK3SP × 2 · `SelectNearestDeathmatchSpawnPoint`, `SelectRandomDeathmatchSpawnPoint`. SelectSpawnPoint checks proximity and occupancy before choosing an available campaign start.
- new `world.script-occupancy` · JK2SP × 1, JK3SP × 1 · `SpotWouldTelefrag2`. MoveOwner and Q3_SetSolid check a requested occupied position before making the entity solid.
- new `player.monster-capture` · JK3MP × 1 · `BG_AttachToRancor`. G_HeldByMonster and CG_Player attach the victim to the animated Rancor.
- supporting `combat.detach` · JK3MP × 1 · `BG_GetRootSurfNameWithVariant`. G_Dismember locates an active surface variant for limb removal.
- new `presentation.siege-portrait` · JK3MP × 2 · `BG_GetUIPortrait`, `BG_GetUIPortraitFile`. Resolve class portrait resources for the Siege interface.
- supporting `modes.siege-class` · JK3MP × 5 · `BG_GetClassOnBaseClass`, `BG_SiegeCountBaseClass`, `BG_SiegeFindClassIndexByName`. Look up a class by name, base class or index and test team legality.
- new `player.mp-wall-traversal` · JK3MP × 7 · `BG_ForceWallJumpStrength`, `PM_AdjustAngleForWallJump`, `PM_GrabWallForJump`. Pmove tests wall contact and updates direction during runs, holds and rebounds. This is separate from adding height to a held jump.
- new `player.roll-command` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `BG_CmdForRoll`, `PM_CmdForRoll`. Translate an active roll animation into movement commands for its direction, after roll admission.
- new `npc.attack-roll` · JK3SP × 1 · `PM_NPCCheckAttackRoll`. Decide whether an NPC may initiate a roll during its attack.
- new `saber.start-transition` · JK2MP × 1, JK3MP × 1 · `BG_SaberStartTransAnim`. Adjust playback speed for saber starts and transitions before playback and frame-sensitive checks.
- new `modes.siege-definitions` · JK3MP × 12 · `BG_PrecacheSabersForSiegeTeam`, `BG_SiegeParseClassFile`, `BG_SiegeTranslateGenericTable`. Parse class files, team themes, Force selections and equipment tables before validating a client class.
- new `player.water-events` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `PM_WaterEvents`. Emit entry, exit, submersion or resurfacing events on a water level change.

## Retail-first scope review

### Scope player-animation-events

**Bind animation events to frames** · `player.animation-events`

PlayerAnimation dispatches poses. Frame event parsing determines when ancillary events become eligible.

- **JK2SP** · excluded · CG_ParseAnimationSndFile binds sounds only, already covered by presentation.animation-cues. There is no separate player animation event parser.
- **JK2MP** · excluded · BG_ParseAnimationFile loads clip timing. CG_FootStep and predictable events do not parse a frame-event binding library.
- **JK3SP** · applies · G_ParseAnimationEvtFile delegates upper and lower animation blocks to ParseAnimationEvtBlock for frame-relative event binding. `game/NPC_stats.cpp:G_ParseAnimationEvtFile`, `game/NPC_stats.cpp:ParseAnimationEvtBlock`
- **JK3MP** · applies · BG_ParseAnimationEvtFile - Parse model event timing and retain the intended event of each type per frame. `game/bg_panimate.c:BG_ParseAnimationEvtFile`, `game/bg_panimate.c:CheckAnimFrameForEventType`, `game/bg_panimate.c:ParseAnimationEvtBlock`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope player-animation-library

**Resolve model clips and durations** · `player.animation-library`

Native animator lookups require matching converted ranges, independently of rig selection or looping.

- **JK2SP** · applies · PM_AnimLength - Resolve animation library availability, frame spans and timing for the current model. `game/bg_panimate.cpp:PM_AnimLength`, `game/bg_panimate.cpp:PM_LegsAnimForFrame`, `game/bg_panimate.cpp:PM_TorsoAnimForFrame`, `game/bg_panimate.cpp:PM_ValidateAnimRange`
- **JK2MP** · applies · BG_ParseAnimationFile - Resolve animation library availability, frame spans and timing for the current model. `game/bg_panimate.c:BG_ParseAnimationFile`, `game/bg_panimate.c:PM_AnimLength`
- **JK3SP** · applies · PM_AnimLength - Resolve animation library availability, frame spans and timing for the current model. `game/bg_panimate.cpp:PM_AnimLength`, `game/bg_panimate.cpp:PM_IsHumanoid`, `game/bg_panimate.cpp:PM_LegsAnimForFrame`, `game/bg_panimate.cpp:PM_TorsoAnimForFrame`, `game/bg_panimate.cpp:PM_ValidateAnimRange`
- **JK3MP** · applies · BG_ParseAnimationFile loads the model animation library. BG_AnimsetFree and BG_ClearAnimsets have commented-out bodies. `game/bg_panimate.c:BG_AnimLength`, `game/bg_panimate.c:BG_AnimsetAlloc`, `game/bg_panimate.c:BG_AnimsetFree`, `game/bg_panimate.c:BG_ClearAnimsets`, `game/bg_panimate.c:BG_HasAnimation`, `game/bg_panimate.c:BG_InitAnimsets`, `game/bg_panimate.c:BG_ParseAnimationFile`, `game/bg_panimate.c:BG_PickAnim`, `game/bg_panimate.c:PM_AnimLength`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope player-animation-timescale

**Scale campaign animation time** · `player.animation-timescale`

Native playback rate changes precede clip looping. A correct loop alone cannot qualify altered time scales.

- **JK2SP** · applies · PM_GetTimeScaleMod - Derive animation playback time scaling before applying a campaign animation. `game/bg_panimate.cpp:PM_GetTimeScaleMod`
- **JK2MP** · excluded · Network animation follows command time and replicated power state. Force Speed and Rage playback modifiers do not compensate for campaign slow motion.
- **JK3SP** · applies · PM_GetTimeScaleMod - Derive animation playback time scaling before applying a campaign animation. `game/bg_panimate.cpp:PM_GetTimeScaleMod`
- **JK3MP** · excluded · Network animation follows command time and replicated power state. Force Speed and Rage playback modifiers do not compensate for campaign slow motion.

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope player-campaign-model-swap

**Refresh equipment after changing character** · `player.campaign-model-swap`

Campaign model removal must rebind the equipped weapons. Appearance selection alone does not ensure this.

- **JK2SP** · excluded · The only player swap in G_DriveATST restores Kyle on exit under vehicle.legacy. G_SetG2PlayerModel does not provide a general campaign character change.
- **JK2MP** · excluded · multiplayer uses a separate command and inventory path from SP.
- **JK3SP** · applies · G_AddWeaponModels - G_ChangePlayerModel detaches the old representation and refreshes the selected weapon models. `game/g_client.cpp:G_AddWeaponModels`, `game/g_client.cpp:G_RemovePlayerModel`
- **JK3MP** · excluded · multiplayer uses a separate command and inventory path from SP.

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope player-campaign-taunt

**Admit campaign taunts and victory gestures** · `player.campaign-taunt`

Campaign pose requests use actor channels outside the MP gesture timer.

- **JK2SP** · applies · G_Taunt - ClientCommand initiates a campaign taunt or victory cue independently of multiplayer gesture events. `game/g_cmds.cpp:G_Taunt`, `game/g_cmds.cpp:G_Victory`
- **JK2MP** · excluded · PM_Animate consumes BUTTON_GESTURE. It does not evaluate campaign taunt and post-victory requests.
- **JK3SP** · applies · G_Taunt - ClientCommand initiates a campaign taunt or victory cue independently of multiplayer gesture events. `game/g_cmds.cpp:G_Taunt`, `game/g_cmds.cpp:G_TauntSound`, `game/g_cmds.cpp:G_Victory`
- **JK3MP** · excluded · G_SetTauntAnim selects multiplayer gestures under match and equipment rules. Campaign victory AI is a separate caller.

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay).

### Scope player-campaign-userinfo

**Initialize campaign player information** · `player.campaign-userinfo`

Player identity and sanitization precede model binding, independently of campaign spawn point selection.

- **JK2SP** · applies · ClientCleanName - Campaign connection initializes name and userinfo. `game/g_client.cpp:ClientCleanName`, `game/g_client.cpp:ClientConnect`, `game/g_client.cpp:ClientUserinfoChanged`
- **JK2MP** · excluded · multiplayer uses a separate command and inventory path from SP.
- **JK3SP** · applies · ClientCleanName - Campaign connection initializes name and userinfo. `game/g_client.cpp:ClientCleanName`, `game/g_client.cpp:ClientConnect`, `game/g_client.cpp:ClientUserinfoChanged`
- **JK3MP** · excluded · multiplayer uses a separate command and inventory path from SP.

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope player-cartwheel-input

**Recognize cartwheel requests** · `player.cartwheel-input`

SpecialAttackJK3 and movement admission need consistent input interpretation before applying a lateral launch.

- **JK2SP** · excluded · PM_CheckJump can choose a forward aerial. Lateral cartwheels belong to Jedi evasion, without a dedicated player cartwheel request.
- **JK2MP** · excluded · BG_FlippingAnim recognizes clips, but PM_CheckJump has no lateral cartwheel attack request.
- **JK3SP** · applies · G_TryingCartwheel - PM_CheckJump and attack selection share the cartwheel input predicate. `game/wp_saber.cpp:G_TryingCartwheel`
- **JK3MP** · applies · PM_SaberAttackForMovement tests lateral input and equipment restrictions before selecting the left or right aerial attack. `game/bg_saber.c:PM_SaberAttackForMovement`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope player-drag-target

**Select and release a draggable body** · `player.drag-target`

The selection command establishes the link monitored later by combat.body-drag.

- **JK2SP** · excluded · Use and Force acquisition do not establish a persistent dragged-body link. There is no grab/release body command pair.
- **JK2MP** · excluded · Use and Force acquisition do not establish a persistent dragged-body link. There is no grab/release body command pair.
- **JK3SP** · applies · G_GrabEntity - Establish or clear the selected held actor. `game/g_svcmds.cpp:G_GrabEntity`, `game/g_svcmds.cpp:G_ReleaseEntity`, `game/g_svcmds.cpp:Svcmd_Grab_f`
- **JK3MP** · excluded · TryUse retains cleanup but its bodyGrabIndex assignment for ET_BODY is under #if 0. ClientSpawn initializes the index to ENTITYNUM_NONE.

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay).

### Scope player-flight-dispatch

**Choose ground, flight or hover movement** · `player.flight-dispatch`

HoverSupport executes a selected mount path. The earlier solver choice depends on actor identity.

- **JK2SP** · applies · PM_SetSpecialMoveValues selects FLY_NORMAL for flying NPCs or FLY_VEHICLE for vehicleModel. `game/bg_pmove.cpp:PM_SetSpecialMoveValues`
- **JK2MP** · applies · PmoveSingle dispatches PM_FLOAT to PM_FlyMove before ordinary ground or air integration. There is no configurable vehicle hover path. `game/bg_pmove.c:PmoveSingle`, `game/bg_pmove.c:PM_FlyMove`
- **JK3SP** · applies · PM_SetSpecialMoveValues - Set the movement solver mode from actor flight state. `game/bg_pmove.cpp:PM_SetSpecialMoveValues`
- **JK3MP** · applies · PM_SetSpecialMoveValues - Set the movement solver mode from actor flight state. `game/bg_pmove.c:PM_SetSpecialMoveValues`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope player-hazard-loop

**Select looping hazard audio** · `player.hazard-loop`

Campaign G_SetClientSound bodies are empty. Compare MP loop selection separately from JKX player damage deadlines or ambient sounds.

- **JK2SP** · applies · G_SetClientSound has an empty body, so this hook supplies no hazard loop. `game/g_active.cpp:G_SetClientSound`
- **JK2MP** · applies · G_SetClientSound selects snd_fry in slime or lava and otherwise clears the loop. `game/g_active.c:G_SetClientSound`
- **JK3SP** · applies · G_SetClientSound has an empty body, so this hook supplies no hazard loop. `game/g_active.cpp:G_SetClientSound`
- **JK3MP** · applies · G_SetClientSound prioritizes hacking, healing and supply loops before slime or lava and clears inactive loops. `game/g_active.c:G_SetClientSound`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope player-limb-ik

**Drive a limb to a constrained target** · `player.limb-ik`

Native animator joints permit arm targeting. player.ground-ik applies to feet under different ownership.

- **JK2SP** · excluded · Ghoul2 pose overrides and bolt lookups do not run the Academy limb-target IK solve or its release path.
- **JK2MP** · excluded · Ghoul2 pose overrides and bolt lookups do not run the Academy limb-target IK solve or its release path.
- **JK3SP** · applies · BG_IK_MoveLimb - Drive the constrained limb toward its target using the active rig. `game/bg_pangles.cpp:BG_IK_MoveLimb`
- **JK3MP** · applies · BG_IK_MoveArm - Drive the constrained limb toward its target using the active rig. `game/bg_pmove.c:BG_IK_MoveArm`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope player-monster-capture

**Constrain a captured player to the monster** · `player.monster-capture`

The creature initiates capture. Position and facing while held are player constraints.

- **JK2SP** · excluded · Outcast campaign lacks the Rancor capture state used for this restraint.
- **JK2MP** · excluded · Outcast bot and player movement lacks the creature capture path.
- **JK3SP** · applies · PM_AdjustAnglesForHeldByMonster - G_HeldByMonster constrains victim orientation while another actor owns movement. `game/bg_pangles.cpp:PM_AdjustAnglesForHeldByMonster`
- **JK3MP** · applies · BG_AttachToRancor - G_HeldByMonster and CG_Player attach the victim to the animated Rancor. `game/bg_g2_utils.c:BG_AttachToRancor`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope player-movement-trace

**Filter server movement traces** · `player.movement-trace`

Q4 player physics uses its own trace mask. Compare server filtering separately from network replay.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · applies · ClientThink_real assigns trap_Trace and varies the solid mask for dead players and bots. SpectatorThink removes body collisions separately. `game/g_active.c:ClientThink_real`
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · SV_PMTrace - Provide the authoritative trace hook used by player movement. `game/g_active.c:SV_PMTrace`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope player-mp-flip-pose

**Classify airborne flip phases** · `player.mp-flip-pose`

JumpPose owns presentation requests. Flip progress also gates input before landing.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · applies · BG_DirectFlippingAnim - Identify airborne flip clips and the phase of a flip during command arbitration. `game/bg_panimate.c:BG_DirectFlippingAnim`, `game/bg_panimate.c:BG_FlippingAnim`
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · BG_DirectFlippingAnim - Identify airborne flip clips and the phase of a flip during command arbitration. `game/bg_panimate.c:BG_DirectFlippingAnim`, `game/bg_panimate.c:BG_FlipPart`, `game/bg_panimate.c:BG_FlippingAnim`, `game/bg_panimate.c:BG_InBackFlip`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope player-mp-wall-traversal

**Direct Academy wall traversal in multiplayer** · `player.mp-wall-traversal`

AdjustAngleForWallRun serves MP. Holds and rebounds need distinct checks from lateral wall facing.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · excluded · Side runs and dismounts belong to player.force-jump and player.wall-facing. Outcast lacks the Academy rebound, release and vertical traversal path.
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · BG_InReboundJump - Pmove tests wall contact and updates direction during runs, holds and rebounds. `game/bg_panimate.c:BG_InReboundJump`, `game/bg_panimate.c:BG_InReboundRelease`, `game/bg_pmove.c:BG_ForceWallJumpStrength`, `game/bg_pmove.c:PM_AdjustAngleForWallJump`, `game/bg_pmove.c:PM_AdjustAngleForWallRunUp`, `game/bg_pmove.c:PM_AdjustAnglesForWallRunUpFlipAlt`, `game/bg_pmove.c:PM_GrabWallForJump`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope player-network-pose

**Build the multiplayer torso and head pose** · `player.network-pose`

This updates render axes and aim from commands, distinct from remote movement smoothing or playing an animation.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · applies · BG_G2PlayerAngles - Render and server pose updates derive spine, neck and model axes from player or NPC state before attaching equipment. `game/bg_misc.c:BG_G2PlayerAngles`, `game/bg_misc.c:BG_SwingAngles`, `game/w_saber.c:G_G2ClientSpineAngles`, `game/w_saber.c:G_G2PlayerAngles`
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · BG_G2ClientNeckAngles - Render and server pose updates derive spine, neck and model axes from player or NPC state before attaching equipment. `game/bg_pmove.c:BG_G2ClientNeckAngles`, `game/bg_pmove.c:BG_G2ClientSpineAngles`, `game/bg_pmove.c:BG_G2PlayerAngles`, `game/bg_pmove.c:BG_SwingAngles`, `game/bg_pmove.c:BG_UpdateLookAngles`, `game/w_saber.c:G_G2NPCAngles`, `game/w_saber.c:G_G2PlayerAngles`, `game/w_saber.c:UpdateClientRenderinfo`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion), [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope player-pose-bounds

**Set the campaign posture hull** · `player.pose-bounds`

Q4 sets collision dimensions before testing whether standing clearance allows a posture change.

- **JK2SP** · applies · PM_SetBounds - Pmove sets the applicable player hull before posture handling. `game/bg_pmove.cpp:PM_SetBounds`
- **JK2MP** · applies · PM_CheckDuck selects fixed dead, duck and standing bounds and checks the expanded hull before standing. `game/bg_pmove.c:PM_CheckDuck`
- **JK3SP** · applies · PM_SetBounds - Pmove sets the applicable player hull before posture handling. `game/bg_pmove.cpp:PM_SetBounds`
- **JK3MP** · applies · PM_CheckDuck uses standheight and crouchheight plus the dead and roll cases to set the player hull. `game/bg_pmove.c:PM_CheckDuck`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope player-roll-command

**Drive directional movement during a roll** · `player.roll-command`

Roll admission precedes per-frame command replacement and therefore cannot establish travel direction.

- **JK2SP** · applies · PM_CmdForRoll - Translate an active roll animation into movement commands for its direction, after roll admission. `game/bg_pmove.cpp:PM_CmdForRoll`
- **JK2MP** · applies · BG_CmdForRoll - Translate an active roll animation into movement commands for its direction, after roll admission. `game/bg_pmove.c:BG_CmdForRoll`
- **JK3SP** · applies · PM_CmdForRoll - Translate an active roll animation into movement commands for its direction, after roll admission. `game/bg_pmove.cpp:PM_CmdForRoll`
- **JK3MP** · applies · BG_CmdForRoll - Translate an active roll animation into movement commands for its direction, after roll admission. `game/bg_pmove.c:BG_CmdForRoll`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope player-turn-pose

**Select matching turn poses** · `player.turn-pose`

UpdateAnimState chooses locomotion. Standing turn substitution depends on the active pose.

- **JK2SP** · applies · PM_GetTurnAnim - CG_PlayerAnimation and torso processing classify standing clips and choose matching directional turn animations. `game/bg_panimate.cpp:PM_GetTurnAnim`, `game/bg_panimate.cpp:PM_StandingAnim`, `game/bg_panimate.cpp:PM_TurnAnimForLegsAnim`
- **JK2MP** · excluded · CG_PlayerAnimation guards the LEGS_TURN1 shuffle with if (0). The live path plays the replicated legsAnim.
- **JK3SP** · applies · PM_GetTurnAnim - CG_PlayerAnimation and torso processing classify standing clips and choose matching directional turn animations. `game/bg_panimate.cpp:PM_GetTurnAnim`, `game/bg_panimate.cpp:PM_StandingAnim`, `game/bg_panimate.cpp:PM_TurnAnimForLegsAnim`
- **JK3MP** · excluded · Player yaw uses Ghoul2 angle adjustment. R2D2_TurnAnims is an NPC-specific selector and cannot supply a player turn pose.

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope player-use-repeat

**Debounce held use commands** · `player.use-repeat`

Use request cadence is decided before entity activation and target forwarding.

- **JK2SP** · applies · PM_Use - Debounce held use requests before emitting another use event. `game/bg_pmove.cpp:PM_Use`
- **JK2MP** · applies · PM_Use - Debounce held use requests before emitting another use event. `game/bg_pmove.c:PM_Use`
- **JK3SP** · applies · PM_Use - Debounce held use requests before emitting another use event. `game/bg_pmove.cpp:PM_Use`
- **JK3MP** · applies · PM_Use - Debounce held use requests before emitting another use event. `game/bg_pmove.c:PM_Use`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope player-walk-classification

**Identify walk clips for pose decisions** · `player.walk-classification`

FootStep and UpdateAnimState are consumers to compare. Walk classification is separate from replaying a clip suffix.

- **JK2SP** · applies · PM_WalkingAnim - PM_TorsoAnimation recognizes walking cycles when selecting the upper body pose. `game/bg_pmove.cpp:PM_WalkingAnim`
- **JK2MP** · applies · PM_WeaponLightsaber tests the masked BOTH_WALK1 clip when matching torso and leg playback. CG_InWalkingAnim is a separate presentation predicate. `game/bg_saber.c:PM_WeaponLightsaber`
- **JK3SP** · applies · PM_WalkingAnim - PM_TorsoAnimation recognizes walking cycles when selecting the upper body pose. `game/bg_pmove.cpp:PM_WalkingAnim`
- **JK3MP** · applies · PM_WalkingAnim - Identify walking poses for multiplayer movement and animation decisions. `game/bg_pmove.c:PM_WalkingAnim`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope player-wall-interruption

**Break wall attachment on impact** · `player.wall-interruption`

MP jump handling must release contact on an external hit, independently from ordinary rebounding.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · excluded · Side runs end through contact and dismount handling. No held wall attachment exists for a damage-driven G_LetGoOfWall release.
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · G_LetGoOfWall - Damage or a Force throw can interrupt the current wall attachment. `game/w_force.c:G_LetGoOfWall`

Discovery evidence in [retail first equipment](jkx-force-source-inventory.md#retail-first-equipment).

### Scope player-water-events

**Emit immersion transition events** · `player.water-events`

FootStep can play water sounds. Entering, leaving and submerging depend on changing water levels.

- **JK2SP** · applies · PM_WaterEvents - Emit entry, exit, submersion or resurfacing events on a water level change. `game/bg_pmove.cpp:PM_WaterEvents`
- **JK2MP** · applies · PM_WaterEvents - Emit entry, exit, submersion or resurfacing events on a water level change. `game/bg_pmove.c:PM_WaterEvents`
- **JK3SP** · applies · PM_WaterEvents - Emit entry, exit, submersion or resurfacing events on a water level change. `game/bg_pmove.cpp:PM_WaterEvents`
- **JK3MP** · applies · PM_WaterEvents - Emit entry, exit, submersion or resurfacing events on a water level change. `game/bg_pmove.c:PM_WaterEvents`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope player-wind-pose

**Brace the torso against environmental wind** · `player.wind-pose`

Player torso arbitration differs from the renderer's foliage displacement.

- **JK2SP** · excluded · Locomotion and torso weapon selection have no wind-exposure branch that requests a bracing pose. A world wind effect does not select torso animation.
- **JK2MP** · excluded · Locomotion and torso weapon selection have no wind-exposure branch that requests a bracing pose. A world wind effect does not select torso animation.
- **JK3SP** · applies · TorsoAgainstWindTest - PM_TorsoAnimation can substitute an environmental wind reaction when the player is free to pose. `game/bg_panimate.cpp:TorsoAgainstWindTest`
- **JK3MP** · excluded · Locomotion and torso weapon selection have no wind-exposure branch that requests a bracing pose. A world wind effect does not select torso animation.

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

## Retail-first implementation review

Source comparison against `3f31f11e2`. Each block names the primary implementation under review. The linked scope lists the retail functions and variant exclusions. A primary owner does not establish a one-to-one binding for every helper. Runtime tests and unconfirmed axes remain separate.

### Implementation player-animation-events

[Bind animation events to frames](#scope-player-animation-events)

- **JK3MP** · partial · `player.animation-events.mp.owner1` · `src/tools/q3converter/Q3Academy.cpp:PlayerSteps`. player_academy_mp inherits player_jaden. PlayerSteps (4d59dcc09) converts humanoid walk and run AEV_FOOTSTEP events to one-based frame commands. Other model event types are not parsed here.

Additional variants reviewed against `2909bd671`

- **JK3SP** · partial · `player.animation-events.sp.owner1` · `src/tools/q3converter/Q3Academy.cpp:PlayerSteps`. PlayerSteps reads humanoid animevents.cfg AEV_FOOTSTEP for walk and run clips and emits one-based frame commands. Other authored event kinds are outside that path.

### Implementation player-animation-library

[Resolve model clips and durations](#scope-player-animation-library)

- **JK2SP, JK3SP** · partial · `player.animation-library.sp.owner1` · `src/game/anim/Anim_Blend.cpp:idDeclModelDef::LoadAnimationLibrary`. Model declaration parsing invokes LoadAnimationLibrary for jk2, jk3 and shared model namespaces, validates the sidecar link and registers clips. Random clip choice and retail range validation remain separate.
- **JK2MP, JK3MP** · partial · `player.animation-library.mp.owner2` · `src/game/anim/Anim_Blend.cpp:idDeclModelDef::LoadAnimationLibrary`. Model declaration parsing invokes LoadAnimationLibrary for jk2, jk3 and shared model namespaces, validates the sidecar link and registers clips. Random clip choice and retail range validation remain separate.

### Implementation player-animation-timescale

[Scale campaign animation time](#scope-player-animation-timescale)

- **JK2SP, JK3SP** · partial · `player.animation-timescale.sp.owner1` · `src/game/jkx/weapon/SaberMoveController.cpp:jkxSaberMoveController::BindPose`. BindPose multiplies saber torso rate and matching legs by ForceMovementRate, using inverse local speed scale for affected actors. General PM_GetTimeScaleMod exclusions and other channels remain unverified.

### Implementation player-campaign-model-swap

[Refresh equipment after changing character](#scope-player-campaign-model-swap)

- **JK3SP** · partial · `player.campaign-model-swap.sp.owner1` · `src/game/jkx/jk3sp/Character.cpp:ChangePlayerModel`. Model and tint requests call ChangePlayerModel. It checks the full rig, resets movement, replaces the model and cycles idle. Independent equipment refresh during an active switch needs verification.

### Implementation player-campaign-taunt

[Admit campaign taunts and victory gestures](#scope-player-campaign-taunt)

- **JK2SP, JK3SP** · missing. SetEmote queues the native player emote. No campaign player input path dispatches G_TauntSound or the victory speech selection. Autonomous Jedi taunts have a different owner.

### Implementation player-campaign-userinfo

[Initialize campaign player information](#scope-player-campaign-userinfo)

- **JK2SP, JK3SP** · partial · `player.campaign-userinfo.sp.owner1` · `src/game/Game_local.cpp:idGameLocal::SetUserInfo`. Session map setup and CVAR_USERINFO changes call SetUserInfo. It stores the local dictionary and suffixes numeric names, while MPModCleanName is MP-only. Full ClientCleanName parity unverified.

### Implementation player-cartwheel-input

[Recognize cartwheel requests](#scope-player-cartwheel-input)

- **JK3SP** · partial · `player.cartwheel-input.sp.owner1` · `src/game/jkx/jk3sp/Movement.h:TryingCartwheelJK3`. SelectSpecial checks TryingCartwheelJK3 with jump rank, right movement, attack and jump timing. Other input consumers and aerial restrictions remain unverified.

Additional variants reviewed against `2909bd671`

- **JK3MP** · missing. TryingCartwheelJK3 is gated to Academy SP. The MP attack path lacks the lateral equipment-gated cartwheel request in PM_SaberAttackForMovement.

### Implementation player-drag-target

[Select and release a draggable body](#scope-player-drag-target)

- **JK3SP** · missing. Campaign Force manipulation handles impulses but the player command set has no grab-and-release target pair for Svcmd_Grab_f.

### Implementation player-flight-dispatch

[Choose ground, flight or hover movement](#scope-player-flight-dispatch)

- **JK2SP** · partial · `player.flight-dispatch.sp.owner2` · `src/game/jkx/ai/ImperialProbe.cpp:jkxImperialProbe::Spawn`. Imperial Probe Spawn selects MOVETYPE_FLY for JK2SP. This covers a flying actor through native movement. G_PilotXWing cheat dispatch and all PM_SetSpecialMoveValues cases are not reproduced here.
- **JK3SP** · partial · `player.flight-dispatch.sp.owner1` · `src/game/jkx/vehicle/Mount.cpp:jkxMount::ProcessMoveCommandsJK3`. RunPrePhysics dispatches ProcessMoveCommandsJK3. A speeder uses HoverSupport while grounded mounts resume normal movement. This does not cover fighters or all NPC flight modes.
- **JK3MP** · missing. PM_SetSpecialMoveValues returns FLY_NONE immediately for real clients. Its live branches inspect non-player EF2_FLYING, fighter type and hover height. MP BeginMove affects players and WriteCampaignVehicles rejects arenas, so no non-player MP solver receives those inputs.

Additional variants reviewed against `2909bd671`

- **JK2MP** · partial · `player.flight-dispatch.mp.owner1` · `src/game/jkx/mp/Player.cpp:jkxMultiplayerPlayer::BeginMove`. BeginMove clears stale Grip lift and suppresses input with spectator movement while lifted. This is a reduced substitute for the PM_FLOAT flight branch.

### Implementation player-hazard-loop

[Select looping hazard audio](#scope-player-hazard-loop)

- **JK3SP** · inactive. Both pinned SP g_active.cpp files comment out all G_SetClientSound loop writes and their only end-frame call, at Outcast 85f5846:3059 and Academy d71d53e8:5801. OpenJK keeps these inactive. MP sound logic and liquid transition cues are separate.
- **JK2SP** · inactive. Both pinned SP g_active.cpp files comment out all G_SetClientSound loop writes and their only end-frame call, at Outcast 85f5846:3059 and Academy d71d53e8:5801. OpenJK keeps these inactive. MP sound logic and liquid transition cues are separate.
- **JK2MP** · missing. G_SetClientSound assigns a continuous fry loop while immersed in lava or slime. UpdateLiquid fires transition sounds and supplies no corresponding held hazard loop.
- **JK3MP** · missing. No MP loop arbitration for hacking, med healing, supplies and submerged hazards. UpdateLiquid transition cues cannot sustain or prioritize these sounds.

### Implementation player-limb-ik

[Drive a limb to a constrained target](#scope-player-limb-ik)

- **JK3MP** · missing. The paired IK decision requires a held-client relationship and an updated partner bolt position. JKX static weapon attachments and walking IK have neither an arm constraint owner nor a partner release path. No heldByClient state enters the actor update.
- **JK3SP** · missing. The paired IK decision requires a held-client relationship and an updated partner bolt position. JKX static weapon attachments and walking IK have neither an arm constraint owner nor a partner release path. No heldByClient state enters the actor update.

### Implementation player-monster-capture

[Constrain a captured player to the monster](#scope-player-monster-capture)

The findings below predate [N15 capture](#n15-monster-capture).

- **JK3MP** · missing. Rancor and Wampa strings in JKX identify immunity or threat exceptions. The NPC and arena converters do not create a combat captor that drives player view angles or binds a victim to a Rancor bolt. No held-monster update runs.
- **JK3SP** · missing. Rancor and Wampa strings in JKX identify immunity or threat exceptions. The NPC and arena converters do not create a combat captor that drives player view angles or binds a victim to a Rancor bolt. No held-monster update runs.

### Implementation player-movement-trace

[Filter server movement traces](#scope-player-movement-trace)

- **JK3MP** · partial · `player.movement-trace.mp.owner1` · `src/game/physics/Physics_Player.cpp:idPhysics_Player::SlideMove`. BeginMove hands movement to Q4 player physics. SlideMove traces the player hull and clips contacts. Compare special pass entities and server mask exceptions separately.

Additional variants reviewed against `2909bd671`

- **JK2MP** · partial · `player.movement-trace.mp.owner2` · `src/game/Player.cpp:idPlayer::Move`. Move keeps the inherited 9453fe45b dead, spectator and live clip masks through player physics. No separate JK2MP bot-clip extension is selected.

### Implementation player-mp-flip-pose

[Classify airborne flip phases](#scope-player-mp-flip-pose)

- **JK2MP, JK3MP** · partial · `player.mp-flip-pose.mp.owner1` · `src/game/jkx/mp/Player.cpp:jkxMultiplayerPlayer::JumpPose`. StartJumpMove records predicted move and time. JumpPose resolves the directional clip and duration before rendering. Mid-flip phase gates remain unverified.

### Implementation player-mp-wall-traversal

[Direct Academy wall traversal in multiplayer](#scope-player-mp-wall-traversal)

- **JK3MP** · partial · `player.mp-wall-traversal.mp.owner1` · `src/game/jkx/mp/Player.cpp:jkxMultiplayerPlayer::AdjustAngleForWallRun`. BeginMove calls AdjustAngleForWallRun for lateral contact, dismounts and stops. No vertical rebound hold and directional release state is represented in that path.

### Implementation player-network-pose

[Build the multiplayer torso and head pose](#scope-player-network-pose)

- **JK2MP, JK3MP** · partial · `player.network-pose.mp.owner1` · `src/game/Player.cpp:idPlayer::AdjustBodyAngles`. ClientPredictionThink calls AdjustBodyAngles. MP bypasses the SP player_body branch, blending legsYaw into the hip joint with optional movement lean. Full neck, spine and NPC pose parity unverified.

### Implementation player-pose-bounds

[Set the campaign posture hull](#scope-player-pose-bounds)

- **JK2SP, JK3SP** · partial · `player.pose-bounds.sp.owner1` · `src/game/Player.cpp:idPlayer::SetClipModel`. SetClipModel uses 16-unit half width and MovementHullHeight outside spectator mode. Compare special actor bounds before treating this as all PM_SetBounds cases.

Additional variants reviewed against `2909bd671`

- **JK2MP, JK3MP** · partial · `player.pose-bounds.mp.owner1` · `src/game/physics/Physics_Player.cpp:idPhysics_Player::CheckDuck`. CheckDuck controls crouching and standing clearance. UsesJediMovementBounds excludes MP, so the player hull uses SDK heights rather than the retail fixed dimensions.

### Implementation player-roll-command

[Drive directional movement during a roll](#scope-player-roll-command)

- **JK2SP, JK3SP** · partial · `player.roll-command.sp.owner1` · `src/game/Player.cpp:idPlayer::Move`. Move replays roll_direction until roll_until, writes cardinal commands of magnitude 127, holds crouch and selects speed 400. Compare exact direction changes and recovery edges.
- **JK2MP, JK3MP** · missing. BeginMove uses jump, saber and knockdown requests. The roll_direction override in idPlayer::Move is campaign-only, leaving MP without BG_CmdForRoll.

### Implementation player-turn-pose

[Select matching turn poses](#scope-player-turn-pose)

- **JK2SP, JK3SP** · missing. The SP player_body branch of AdjustBodyAngles rotates the root toward movement and returns before native turn flags. UpdateAnimState does not select retail standing turn clips on stationary yaw changes.

### Implementation player-use-repeat

[Debounce held use commands](#scope-player-use-repeat)

- **JK2SP, JK3SP** · partial · `player.use-repeat.sp.owner1` · `src/game/Player.cpp:idPlayer::UpdateWeapon`. UpdateWeapon sends BUTTON_USE rising edges to controls and usable actors and sustained activation to floor stations. This differs from a shared PM_Use repeat deadline.
- **JK2MP, JK3MP** · missing. UpdateWeapon gates the BUTTON_USE actor and control path behind SP. MP holdable impulses and the bot inventory deadline do not emit the timed PM_Use interaction.

### Implementation player-walk-classification

[Identify walk clips for pose decisions](#scope-player-walk-classification)

- **JK2SP, JK3SP** · partial · `player.walk-classification.sp.owner1` · `src/game/jkx/gamesys/PlayerAnimation.inl:idPlayer::UpdateAnimState`. UpdateAnimState recognizes Academy SP BOTH_WALK prefixes and a narrower BOTH_WALK1 fallback for other players, feeding the running saber torso choice. Other weapon and walk variants remain.
- **JK3MP** · partial · `player.walk-classification.mp.owner2` · `src/game/jkx/gamesys/PlayerAnimation.inl:idPlayer::UpdateAnimState`. UpdateAnimState recognizes Academy SP BOTH_WALK prefixes and a narrower BOTH_WALK1 fallback for other players, feeding the running saber torso choice. Other weapon and walk variants remain.

Additional variants reviewed against `2909bd671`

- **JK2MP** · implemented · `player.walk-classification.mp.owner1` · `src/game/jkx/gamesys/PlayerAnimation.inl:idPlayer::UpdateAnimState`. For a network saber player the ready torso follows BOTH_WALK1 instead of selecting the style stance. Academy SP alone broadens this test to walk prefixes.

### Implementation player-wall-interruption

[Break wall attachment on impact](#scope-player-wall-interruption)

- **JK3MP** · missing. codemp G_Damage and ForceThrow both call G_LetGoOfWall. JKX ApplyThrow can end grip and set knockdown deadlines, without cancelling a persistent wall-attachment state. A side-support test for running cannot release a stationary rebound hold.

### Implementation player-water-events

[Emit immersion transition events](#scope-player-water-events)

- **JK2SP, JK3SP** · partial · `player.water-events.sp.owner1` · `src/game/Player.cpp:idPlayer::UpdateLiquid`. UpdateLiquid compares previous and current immersion and plays entry, leave, under and clear sounds. Check speed and material gates against PM_WaterEvents.
- **JK2MP, JK3MP** · partial · `player.water-events.mp.owner2` · `src/game/Player.cpp:idPlayer::UpdateLiquid`. UpdateLiquid compares previous and current immersion and plays entry, leave, under and clear sounds. Check speed and material gates against PM_WaterEvents.

### Implementation player-wind-pose

[Brace the torso against environmental wind](#scope-player-wind-pose)

- **JK3SP** · missing. UpdateAnimState prioritizes weapons and traversal without an environmental wind test for the torso. Rendered vegetation wind has no authority over player poses.

## Open outcome review at d4b7b7584

These findings trace the remaining open outcomes to active callers or missing dependencies. Each block identifies the primary owner for comparison. Source findings do not establish runtime verification.

### Review player-roll

- **JK3MP** · inactive. Only the enemy exception is inactive. Both MP PM_TryRoll callers reach the same 64-unit CONTENTS_SOLID trace. It admits a clear fraction and never inspects the struck actor or its health. Keep the missing MP admission and clearance outcomes. [Prior evidence](#player-roll)
- **JK2MP** · inactive. Only the enemy exception is inactive. Both MP PM_TryRoll callers reach the same 64-unit CONTENTS_SOLID trace. It admits a clear fraction and never inspects the struck actor or its health. Keep the missing MP admission and clearance outcomes. [Prior evidence](#player-roll)

### Review player-stride

- **JK2SP** · Match footstep cadence in every movement state · partial. Kyle conversion emits BOTH_WALK1 steps on frames 7 and 21 and BOTH_RUN1 on 9 and 21. UpdateAnimState cycles the gait. idAnim::CallFrameCommands sends EV_Footstep via idActor::Event_Footstep to idPlayer::FootStep and idActor::FootStep (4d59dcc09). Grounded material or water sounds run, but 85f5846 and OpenJK PM_Footsteps gate events at bob crossings and distinguish shallow splashes from knee-deep wading. No exact timing claim. [Prior evidence](#player-stride)
- **JK2MP** · Match footstep cadence in every movement state · partial. player_outcast_mp inherits Kyle's gait bindings through player_kyle_saber. idPlayer::UpdateAnimState cycles the gait, FC_FOOTSTEP reaches idActor::Event_Footstep and idPlayer::FootStep delegates to idActor::FootStep for MP. Ground and liquid cues exist. Outcast 85f5846 PM_Footsteps uses bob crossings and dry run eligibility instead of fixed clip events. PlayerGaitActive can coast after BobCycle resets. Remote cadence unverified. [Prior evidence](#player-stride)
- **JK3MP** · Match footstep cadence in every movement state · partial. player_academy_mp inherits player_jaden with BOTH_WALK1 frame commands at 7 and 21. UpdateAnimState cycles the clip. FC_FOOTSTEP reaches idPlayer::FootStep and then idActor::FootStep, bypassing the Academy SP cue selector from 4d59dcc09. Archive d71d53e8 and OpenJK CG_PlayerFootsteps use foot bolts while PM_Footsteps times splash and swim separately by bob crossing. Native grounded wading cannot cover that split or establish remote cadence. [Prior evidence](#player-stride)

### Review player-wall-slowfall

- **JK3SP** · Require more than 500 ms left on either wall run · inactive. The registered >500 ms gravity cutoff is MP-only. Archive d71d53e8 Pmove halves gravity while PMF_SLOW_MO_FALL is set and clears it on support (14922), as in OpenJK. UpdateAcrobatics uses 500 ms for steering. idPlayer::Move halves gravity around RunPhysics from slowMoFall and clears on support or interruption (2e4d86aaa). [Prior evidence](#player-wall-slowfall)

### Review player-ground-ik

- **JK2MP** · Release joint adjustments when a special pose takes over · inactive. Outcast 85f5846 CODE-mp CG_G2SetBoneAngles callers adjust pelvis, lumbar, thoracic and cervical joints, without a terrain leg solver or gait-exit release. player_outcast_mp inherits Kyle's two-leg terrain configuration and idActor::UpdateAnimationControllers clears walkIK on unsupported poses (2af942cd4). This native enhancement has no matching retail MP release decision. [Prior evidence](#player-ground-ik)
- **JK3MP** · Release joint adjustments when a special pose takes over · inactive. Archive d71d53e8 and OpenJK CG_G2SetBoneAngles callers clear torso and neck angles. BG_IK_MoveArm handles a held hand, and foot bolts locate sounds. Neither runs terrain leg IK with a special-pose release. player_academy_mp inherits player_jaden with terrain_foot_placement and ik_numLegs both zero. The SP character binding and native walkIK gate do not establish an MP retail rule. [Prior evidence](#player-ground-ik)

### Review player-flight

- **JK2SP, JK3SP** · Integrate unrestricted flight · missing. MovePlayer dispatches SpectatorMove and noclip separately. FlyMove has no movement caller, leaving the collision-aware PM_FlyMove path absent. [Prior evidence](#player-flight)

### Review player-look

- **JK2MP** · inactive. Outcast 85f5846 CG_Player calls CG_G2PlayerAngles with lerpAngles and the movement direction in angles2. It adjusts yaw and pitch without selecting an actor. No autonomous look target producer or consumer appears in CODE-mp game or cgame. Remote view-angle interpolation is separate. [Prior evidence](#player-look)
- **JK3MP** · Choose an actor for automatic facing · missing. Academy CG_G2PlayerAngles extends lookTime on a replicated lookTarget. MP snapshot restoration and AdjustBodyAngles have no matching gaze target input. [Prior evidence](#player-look)

### Review player-channel-holds

- **JK2SP, JK3SP** · Arbitrate actor channel holds and release · partial · `src/game/jkx/gamesys/PlayerAnimation.inl:idPlayer::UpdateAnimState` · `player.channel-holds.sp.review1`. Think and local/remote prediction feed UpdateAnimState. It protects busy torso playback and synchronizes eligible legs, without a general BG_SetAnim override and timer contract. [Prior evidence](#scope-player-channel-holds)
- **JK2MP, JK3MP** · Arbitrate actor channel holds and release · partial · `src/game/jkx/gamesys/PlayerAnimation.inl:idPlayer::UpdateAnimState` · `player.channel-holds.mp.review2`. Think and local/remote prediction feed UpdateAnimState. It protects busy torso playback and synchronizes eligible legs, without a general BG_SetAnim override and timer contract. [Prior evidence](#scope-player-channel-holds)

### Review player-collision-impact

- **JK2SP, JK3SP** · Apply contact damage and momentum before continuing movement · partial · `src/game/physics/Physics_Player.cpp:idPhysics_Player::CheckGround` · `player.collision-impact.sp.review1`. MovePlayer uses SlideMove impulses and CheckGround contact impulses. Collide raises touch events but lacks the airborne mass and velocity damage decision of DoImpact. [Prior evidence](#scope-player-collision-impact)
- **JK2MP, JK3MP** · Apply contact damage and momentum before continuing movement · partial · `src/game/physics/Physics_Player.cpp:idPhysics_Player::CheckGround` · `player.collision-impact.mp.review2`. MovePlayer uses SlideMove impulses and CheckGround contact impulses. Collide raises touch events but lacks the airborne mass and velocity damage decision of DoImpact. [Prior evidence](#scope-player-collision-impact)

### Review player-command-sequence

- **JK2SP, JK3SP** · Order single-player movement and attack processing · partial · `src/game/Player.cpp:idPlayer::Think` · `player.command-sequence.sp.review1`. Think updates movement before animation and weapon work. The native frame split does not establish exact Pmove jump, attack and event ordering. [Prior evidence](#scope-player-command-sequence)

### Review player-direction-octant

- **JK2SP, JK3SP** · Select the movement octant and neutral return pose · partial · `src/game/Player.cpp:idPlayer::AdjustBodyAngles` · `player.direction-octant.sp.review1`. AdjustBodyAngles steers root yaw from velocity, clamps to 60 degrees and eases back to neutral. PM_SetMovementDir instead retains command octants including the side-to-diagonal return. [Prior evidence](#scope-player-direction-octant)
- **JK2MP, JK3MP** · Select the movement octant and neutral return pose · partial · `src/game/Player.cpp:idPlayer::AdjustBodyAngles` · `player.direction-octant.mp.review2`. AdjustBodyAngles has native leg yaw and interpolation. The campaign root correction is gated, and neither carries the MP movementDir octant and neutral correction through the snapshot. [Prior evidence](#scope-player-direction-octant)

### Review player-fatal-fall

- **JK2SP, JK3SP** · Anticipate fatal falls before landing · missing. Move calls CrashLand after displacement. Airborne pose selection and shallow-step probing do not initiate PM_FallToDeath before landing. [Prior evidence](#scope-player-fatal-fall)

### Review player-humanoid-binding

- **JK2SP** · Select compatible humanoid skeletal bindings · partial · `src/tools/q3converter/Q3Convert.cpp:EnsureKyleGameplayRig` · `player.humanoid-binding.sp.review1`. EnsureKyleGameplayRig supplies the humanoid GLA and checks the generated animation library for Kyle. This prebinds the standard rig rather than testing arbitrary replacement models at spawn. [Prior evidence](#scope-player-humanoid-binding)
- **JK3SP** · Select compatible humanoid skeletal bindings · partial · `src/game/jkx/jk3sp/Character.cpp:ChangePlayerModel` · `player.humanoid-binding.sp.review2`. ChangePlayerModel checks joint counts, names and parent indices before replacing a Jaden rig and restarting idle. The full G_StandardHumanoid fallback for other models is unestablished. [Prior evidence](#scope-player-humanoid-binding)

### Review player-idle-variation

- **JK2SP, JK3SP, JK3MP** · Select an idle variation after inactivity · missing. UpdateAnimState returns to an equipment stance on inactivity. No G_CheckClientIdle delayed random variation with command interruption was found in the player loop. [Prior evidence](#scope-player-idle-variation)

### Review player-item-gaze

- **JK2SP, JK3SP** · Select a nearby item as a gaze target · missing. UpdatePlayerLookEnemy picks combat targets. Neither it nor AdjustBodyAngles falls back to G_FindLookItem for nearby pickups. [Prior evidence](#scope-player-item-gaze)

### Review player-jetpack-pose

- **JK3SP** · Choose a directional jetpack flight pose · missing. RocketTrooper flight controls NPC physics. Player leg selection has no PM_JetPackAnim comparison of horizontal velocity axes or protected jump exception. [Prior evidence](#scope-player-jetpack-pose)

### Review player-jump-attack-hull

- **JK3SP, JK3MP** · Restore collision bounds after a dual jump attack · missing. CheckDuck and TryRoll adjust crouch or roll clearance. They do not raise and later restore the lower hull for the dual jump animation as G_FixMins requires. [Prior evidence](#scope-player-jump-attack-hull)

### Review player-lean-eligibility

- **JK2SP, JK3SP** · Admit lean and interrupt a dodge when permitted · missing. The velocity-driven body tilt in AdjustBodyAngles has no use-plus-strafe lean request or interrupted dodge admission in the campaign input path. [Prior evidence](#scope-player-lean-eligibility)

### Review player-local-events

- **JK2SP, JK3SP** · Deliver local campaign player events · partial · `src/game/Player.cpp:idPlayer::Think` · `player.local-events.sp.review1`. Think dispatches local Move and UpdateWeapon each frame. Landing feedback and firing use direct state transitions instead of draining the ClientEvents sequence including queued repeats. [Prior evidence](#scope-player-local-events)

### Review player-mp-runwalk-fix

- **JK3MP** · Synchronize the optional run and walk clip correction · missing. BodyLegClip uses available converted clips. No server-advertised BG_AreRunWalkAnimsFixed option selects matching local and remote playback. [Prior evidence](#scope-player-mp-runwalk-fix)

### Review player-mp-taunt

- **JK2MP, JK3SP, JK3MP** · Admit a player gesture and choose its animation · missing. SetEmote can carry a native PE_TAUNT request but the JKX player animator lacks Raven gesture admission and clip choice. NPC Jedi gestures are separate. [Prior evidence](#scope-player-mp-taunt)

### Review player-network-animation

- **JK2MP, JK3MP** · Apply multiplayer player state to authoritative skeletal channels · partial · `src/game/jkx/gamesys/PlayerAnimation.inl:idPlayer::UpdateAnimState` · `player.network-animation.mp.review1`. UpdateAnimState drives authoritative and predicted channels from gait, weapon intent and network saber style. Snapshot pose restoration does not establish the same G_UpdateClientAnims frame or bolt timing. [Prior evidence](#scope-player-network-animation)

### Review player-paired-holds

- **JK3SP** · Protect paired attacker and victim animations · partial · `src/game/jkx/weapon/SaberMoveController.cpp:jkxSaberMoveController::BeginKyleGrab` · `player.paired-holds.sp.review1`. BeginKyleGrab reserves paired saber controller poses until release. It covers the named encounter but not the full PM_LockedAnim set of protected attacker and victim clips. [Prior evidence](#scope-player-paired-holds)
- **JK3MP** · Protect paired attacker and victim animations · missing. The network saber lock pose is separate. No MP grapple pair state protects the BG_InGrappleMove attacker and victim channels. [Prior evidence](#scope-player-paired-holds)

### Review player-push-command

- **JK2SP, JK3SP, JK3MP** · Project a temporary push into movement input · missing. MovePlayer subtracts and restores mover pushVelocity, while damage applies velocity directly. Neither projects the timed pushVec into forward and right command components. [Prior evidence](#scope-player-push-command)

### Review player-slope-poses

- **JK2SP, JK3SP, JK3MP** · Select and unwind stepped standing poses on slopes · missing. The standing branch of BodyLegClip selects equipment stance. walkIK placement does not request or step down the Raven slope animation series. [Prior evidence](#scope-player-slope-poses)

### Review player-touch-dedup

- **JK2SP, JK2MP, JK3SP, JK3MP** · Deliver each solid touch callback once per movement result · missing. SlideMove and CheckGround both call Collide directly. It signals touch per callback without the per-movement entity deduplication in ClientImpacts. [Prior evidence](#scope-player-touch-dedup)

### Review player-kick-flip-contact

- **JK2MP, JK3MP** · Resolve kick-flip impact damage and eligible knockdown after movement · partial · `src/game/jkx/mp/Player.cpp:jkxMultiplayerPlayer::ForceKickFlip` · `player.kick-flip-contact.mp.review1`. Server CheckGroundJump passes the contacted player directly to ForceKickFlip, applying velocity-derived damage, team gates and a knockdown draw there. Retail consumes forceKickFlip after movement in ClientThink_real, so the velocity sampling order differs. [Prior evidence](#reverse-player-kick-flip-contact)

### Review player-saber-gait

- **JK3SP** · Select Academy dual and staff locomotion clips from active blade configuration · partial · `src/game/jkx/jk3sp/Movement.h:SaberGaitJK3` · `player.saber-gait.sp.review1`. BodyLegClip uses SaberGaitJK3 for active sab_style 6 and 7 including the shared RUNBACK2 reversal, falling back if unavailable (866affc89). Offhand-only state and split-blade transitions still need comparison. [Prior evidence](#reverse-player-saber-gait)
- **JK3MP** · Select Academy dual and staff locomotion clips from active blade configuration · missing. BodyLegClip calls SaberGaitJK3 only in JK3SP. Network SaberStyle supplies dual and staff stance in UpdateAnimState but run and walk retain the generic path. [Prior evidence](#reverse-player-saber-gait)

### Review player-saber-speed

- **JK2SP, JK3SP** · Apply saber attack and direction restrictions to movement speed · partial · `src/game/jkx/weapon/WeaponSaber.cpp:jkxWeaponSaber::MovementSpeed` · `player.saber-speed.sp.review1`. AdjustSpeed calls MovementSpeed with blade style, legs, attack, backward, run, grounding and Rage recovery before SetSpeed. Some move-specific modifiers and exact command-phase order still require comparison. [Prior evidence](#reverse-player-saber-speed)
- **JK2MP, JK3MP** · Apply saber attack and direction restrictions to movement speed · missing. AdjustSpeed gates MovementSpeed on CampaignTitle. ForceSpeedScale and special launch impulses do not apply the MP directional saber attack speed limits. [Prior evidence](#reverse-player-saber-speed)

## Campaign movement spending

[Campaign reserve](jkx-force-source-inventory.md#campaign-reserve) records the shared debit used by player.force-jump, player.academy-traversal, player.wall-facing and player.wall-slowfall. The ordinary launch uses its sampled balance and floor of zero. The SP wall cost still subtracts ten directly, while Academy acrobatics retain their own clamp. No jump request, impulse, collision or animation condition moved.

### Shared indexed joints

P1. [ChangePlayerModel](../../src/game/jkx/jk3sp/Character.cpp "ChangePlayerModel") and [SetupGameModelMP](../../src/game/jkx/mp/Character.inl "jkxMultiplayerPlayer::SetupGameModelMP") validate joint count before [IncompatibleJoint](../../src/game/jkx/gamesys/Character.h "IncompatibleJoint") checks every indexed name and parent. A mismatched joint rejects the swap before changing model or voice. The campaign owns cinematic guards and the multiplayer caller owns roster and team choices. Rename and extraction compiled. Queue six Jaden families, reload and MP roster changes for integrated qualification.

The pinned SP ClientUserinfoChanged copies a bounded netname. OpenJK 74f6957f added ClientCleanName later. No active campaign decision was found using that cleaned value. Retain the native dictionary and numeric name policy for command lookup. The separate campaign name comparison stays partial.

### On-foot player bounds

P1, player.pose-bounds and player.duck. Both SP g_client.cpp defaults use half-width 16. Both MP PM_CheckDuck implementations use 15. Raven's mins Z is -24, giving standing and crouched heights of 64 and 40 relative to the feet, with eyes four units below the top. MP death gives 16 and 8. The former MP defaults were a configurable Q4 cylinder, heights 77/49/20 and live view offsets 68/32. The [movement policy](../../src/game/jkx/movement/Movement.h "PlayerHalfWidth") now keeps the JKX MP player box consistent across creation and crouch changes. Spectators keep native shape selection. Air tuck stays campaign-only. Q4 owns clearance and actual collision.

Release compiled. Combat policy checks cover title/mode and dimensions. Recheck MP spawn, respawn and weapon traces during loopback. Roll-specific posture and mounted or special actor bounds remain separate.

### Roster model selection

Outcast MP at 85f5846 selects `team_model` for team play in ClientUserinfoChanged. Both MP titles now resolve human userinfo through their converted roster and check indexed joints before replacing the body and voice. This supersedes the earlier Academy-only human model path. Outcast keeps authored keys such as Morgan/default_mp. Academy applies team skins. Outcast team colors and arbitrary non-roster skins remain open. The batched checks cover `--outcast-models` and `--academy-skins` separately.

### Explicit clip timing

All four Raven clients distinguish frozen clips from loops at -1 (SP bg_panimate.cpp, MP cg_players.c). JKX 665d81382 and f1746a6c0 brought library playback and explicit declarations together but skipped the frozen case for an exact match. Keep the explicit commands, apply the library timing and leave replacement files and synchronized blends alone. On a suffix wrap walk the same frames as ConvertTimeToFrame. The staged libraries have no positive suffix example, so only synthetic command boundaries can qualify that case.

| Blocks | Build | Fixture | Runtime |
|---|---|---|---|
| player.animation-loop.sp.1, sp.2 and mp.1, player.stride SP and MP audio | Release passed | q3-raven-text passed | See integrated SP gait results below. MP observer suffix events unverified |

### Sustained channel recovery

In both SP wp_saber.cpp implementations, WP_ForcePowerRun reasserts sustained rank 2–3 holds. WP_ForcePowerStop checks the torso before a release. After 5ddd9d74a the cached clip name could survive replacement. Compare the live channel, yield to scripts, pain and choke, and keep a fresh request on stop. MP uses network hand poses independently. Release compiled. The combat policy fixture covers rank, ownership and interruption. Live displacement and resumption remain pending.

### Paired clip availability

Academy SP's WP_SabersCheckLock2 paired grabs need both participants. Since 105c97c93 a library name can resolve before its clip loads. Require both clips before alignment and check the pair on resume. A missing clip breaks both sides without a win. The checks are scoped to Kyle's paired branch. Release compiled. Queue the Kyle boss fixture for the valid case. A missing-clip restore needs a dedicated incomplete rig fixture.

### Speed and gait phase

Both SP PM_GetTimeScaleMod implementations compensate active Speed. In JKX the player speed limit already scales and the SP gait stayed at the ordinary rate. Retain the current stride using idAnimBlend::SetPlaybackRate and compose the authored and animator rates each time. This covers walks, runs and crouch walks. Leave jumps, Academy long leaps, attacks, cinematic control, script locks and network players to their owners. Queue the policy fixture and SP gait runs. Ordinary gait checks alone cannot prove Speed phase continuity.

### P1 and P2 integrated results

[Integrated build and lifecycle cases](jkx-systems-source-inventory.md#p0-integrated-results). Fresh resolverator diagnostics reported no errors in the affected translation units. After rebuilding the header, the full scan resolved ScaleCampaignGait, inCinematic and PlaybackRateScale in ten UpdateAnimState bindings. These dependencies implement SP rate adjustment. MP retains its network animation path.

| Scope | Fixture | Observed result |
|---|---|---|
| JK3SP indexed joints and persistence | jkx_characters | Six families loaded. Invalid configuration rejected. Saved Zabrak parts and tint 100 180 230 survived changed defaults. Asset audit covered 113 roles, 55 meshes and 1,446 compatible animations. |
| JK2MP roster and prediction | jkx_mp_prediction --outcast-models | Server and both clients agreed on Tavion/default and Morgan/default_mp, death voices and 73 joints. E-11 ammo and saber move windows agreed. Largest measured baseline 3,084 of 4,096 bits. |
| JK3MP roster and prediction | jkx_mp_prediction --academy-spawn ffa2 --clients 2 --academy-skins | Both skins and voices matched across the server and two clients. Largest measured baseline 3,171 of 4,096 bits. |
| Four variants, clip timing | q3-raven-text | Exact, replaced and synchronized clips and synthetic suffix wraps passed. |
| SP channel recovery | openq4-jk2-combat-policy | Hold rank, ownership, interference and gait gates passed. Live Force displacement and release remain unverified. |
| JK3SP paired clips | jkx_academy_jedi --role kyle_boss | Five encounters started. No grab requests occurred. Neither successful pairing nor missing-clip restore is qualified by this run. |
| JK2SP Kejim Post | jkx_gait_cycles | Five cases passed. Walk 1,296 ms, rank-two Speed walk 648 ms. Both forward runs 656 ms, backwards 496 ms. |
| JK3SP Yavin1b | jkx_gait_cycles | Six cases passed. Walk 1,200 ms, rank-two Speed walk 600 ms. Single and dual runs 656 ms, staff 704 ms, backwards 496 ms. |

The initial Kejim run timed out during the third case at 180 seconds. The isolated gait fixture now allows 420 seconds with shadows off. The first Speed assertion sampled a still-held command because it assumed a 16 ms simulation step. Both campaigns actually advanced by 8 ms per fixed tick at rank two. The rerun checks these timestamps, gait continuity and the stop on input expiry. It injects the active power state and does not qualify mid-stride activation or energy costs.

### Outcast team models

Outcast MP g_client.c ClientUserinfoChanged selects team_model. cg_players.c assigns team skins after selecting the family. The 28 icon-bearing families supply 27 default skins, Morgan/default_mp and 56 team variants. The native roster export now resolves the two additional skins for each family. SetupGameModelMP keeps each player's voice and validates the requested model on each peer. Team selection overrides the requested color. Alternate files without menu icons are outside this selectable roster audit.

Release compiled. Queue native JK2 roster conversion, `--outcast-teams` with opposing userinfo colors on Imperial Labs, ordinary `--outcast-models` and Academy FFA2 team validation.

### Skeletal loop span

This corrects the suffix interpretation in the earlier explicit-clip entry. The four skeletal paths supply Ghoul2 with the entire range and select looping for every nonnegative loop value. The older non-skeletal lerp logic can use a suffix. Applying it to the skeletal sampler shortened a positive loop and skipped early frame commands. Keep the stable outcome ID and describe the actual skeletal span in the register.

SP PM_SetAnimFinal (Outcast bg_panimate.cpp 2268 and 2516, Academy 4719) and the MP cg_players.c callers (Outcast 1306, Academy 2870) use 50 / frameLerp. NPC_stats.cpp and bg_panimate.c round the signed interval away from zero. The converter already reverses negative clips. Check decoded counts and rates for explicit and lazy clips, freeze the final pose at -1 and restart the entire looping interval at frame zero. A 30 fps source uses 34 ms, 60 uses 17 ms. The nominal PM_AnimLength query counts one more interval than the last-pose span.

Release and q3-raven-text passed on the production sampler, including a positive loop with a lead-in, a complete second cycle, one-shot clamping, signed rates and malformed ranges. No positive loop was found in the staged player libraries. Live gait and network playback remain separate checks.

### Independent channel recovery

PM_SetAnim applies RESTART to an accepted attack. The JKX player now remembers a shot only after the requested channel accepts its clip. A rejected legs request cannot replace independent torso playback. MP replay leaves presentation alone and waits for an actual shot timestamp. Reviewed UpdateAnimState across the four variants, including earlier changes a2e185c90 and 39664b0c2. The native policy fixture covers future, repeated and wrong-weapon shots. Full scripted hold and runtime checks remain separate.

### Academy multiplayer skins

The Academy multiplayer icon and skin lookup extends the bot roster with 15 static skin entries and six configurable Jedi families. The native converter exports separate human voices and reuses the converted modular models. ClientUserinfoChanged rejects RGB sums below 100 and BG_ValidateSkinForTeam assigns the team tint while retaining the selected body parts. JKX applies those decisions at model setup. JK2 team model selection stays separate. Release compiled. Staging and live peer checks remain pending.

### Multiplayer rig validation

CG_RegisterClientModelname checks the humanoid library before accepting player media. JKX verifies joint order, seven required anchors and six named bindings using GetSpecificAnim to avoid consuming a random selection. The left-hand attachment differs between the two exports. Both titles keep the current animator intact until a body passes validation. Academy retries the family default skin, including the six identical siege skins. A rejected body retries team-appropriate Kyle once. Release compiled. Peer checks remain pending.

### Scripted channel deadlines

Raven Q3_SetAnimHoldTime and NPC_SetAnim track torso and leg timing independently. The converter emits lower clip requests and timed upper, lower or combined holds. JKX preserves an indefinite deadline, releases each timed channel separately and checks Academy locked poses before ScriptedBegin clears the old action. Native policy, Q3 BSP and Raven text fixtures passed. Simultaneous movement and animation ownership needs further qualification. Mixed SP control is exercised by TITLE_CHANNELS_OK and TITLE_LOCK_OK.

### Live multiplayer swap

A userinfo model change previously discarded active animation blends in FreeData. The shared MP player now restores matching names and synchronized MD5 sources with their existing clocks, weights and frame command guards. Explicit resets, dead players and spectators cannot transfer a pose. Native joint compatibility remains mandatory. The staged roster check verified 84 Outcast meshes and 367 samples, 138 Academy meshes and 436 samples, including 15 extra skins and access to 900 modular combinations. This is asset validation. The two-peer appearance-swap fixture separately checks hand binding and playback continuity.

### Forced posture

The PM_CheckDuck get-up order distinguishes torso height from eye recovery. Standing get-ups test clearance with low eyes. Falls and rolls use a reduced anchored box without a voluntary airborne tuck. Both MP variants read their existing predicted knockdown state without inventing vertical commands. Academy's locked release and rolling get-up windows stay separate. Base box measurements from c4642a62d remain applicable. Release compiled. MP roll selection and transient dual-jump clearance remain separate checks.

#### Same-frame lock release

The first mixed-title run reached TITLE_LOCK_OK but missed TITLE_CHANNELS_OK. A queued idle state left the released locked clip visible to the next SET in the same frame. Academy now clears only the released locked blend before checking replacement. Ordinary poses and still-owned channels remain intact. Rerun pending.

### Campaign rig compatibility

Outcast G_StandardHumanoid uses a model list and Academy checks its animation library with exceptions. JKX validates the actual foot chains before using converted walk IK. Jaden checks hand anchors, body and facial channels, clips and the matching cinematic mesh before replacement. Q4's continuous foot placement is distinct from Raven's stationary slope pose. Character checks passed on F0F00F178F80 for six families, 113 roles, 55 meshes and 1,446 compatible animations. The mixed-title rerun reached TITLE_LOCK_OK and TITLE_CHANNELS_OK, restored both actors and entered Pit and Pit2 with 0 and 100 armor.

### Nominal animation duration

PM_AnimLength and BG_AnimLength count every frame interval in both retail releases. OpenJK also checks invalid indices. Use the current model's validated clip and the nominal duration for the side wall-run dismount window, Academy vertical run and MP HOLD timers. A 37-frame wall run at 20 Hz has a nominal length of 1,850 ms and reaches the last pose at 1,800 ms. Native frame events remain bound to the active clip. SP rejects a missing pose before consuming resources. Academy MP random selection among available death clips remains separate. Release compiled.

### Multiplayer appearance qualification

With E6362F5A5E64 the server and two clients retained six layers, unchanged BOTH_RUN2 clocks and a valid weapon bind on Kyle to Morgan (73 joints) and Kyle to Tavion_new (54). F0F00F178F80 passed red Tavion and blue Morgan on all peers. Academy's four-client FFA2 run passed both custom tints including the dark-color rejection, a non-roster model and an alternate skin. Profile setup uses a pre-connect cfg for those choices after the first launch exceeded Q4's 64-command cap.

CG_G2AnimEntModelLoad has an additional NPC recipient with its own model index and saber slots. No equivalent MP NPC lifecycle is present in JKX. The player model path does not exercise that branch.

### Dual jump clearance

Academy SP G_FixMins and MP PM_CheckDualForwardJumpDuck / PM_CheckFixMins share a 24-unit lower hull offset during two attack windows. Native sweeps check the floor and overhead room before expansion. With both blocked the actor retries above 200 ms remaining, then crouches and releases the attack. The hull itself retains the offset without additional network state. SP reads the legs channel and MP reads the replay clock. Automatic MP selection still needs a reachable input case. Release compilation passed. The focused clearance and live cases await the campaign batch.

### Multiplayer death poses

JK2MP player_die uses BOTH_DEATH1 on the fallback path. JK3MP G_PickDeathAnim asks BG_PickAnim for an available clip. The server draws from the 25 death clips and honors the 1,000th draw failure. One Academy-only reliable entity event carries life and ordinal. Clients join that event with dead health in either order and use the server timestamp. The unchanged snapshot carries the life. Finishers and active articulated figures keep their existing owner.

The staged module B64B0379C188 passed Outcast respawn with pose 1 exactly once on life 2. On Academy CTF1 both clients saw pose 22 at 61744 ms and 19 at 62528 ms on life 4, then pose 3 for the next red death on life 5. This covers the clip fallback and connected peers. Damage-specific selection and joining during an existing death are separate cases.

### Force Speed animation clocks

PM_GetTimeScaleMod in Outcast 85f5846 compensates the unlocked player and Tavion or Desann. OpenJK's initial Outcast import a09d4827f already broadens the second test. Academy d71d53e admits locked players but excludes the three current long-leap phases. JKX gates the shared rate calculation on the effective actor title, active Speed and local gameplay scale. Loop rate changes preserve stride. One-shots sample the rate at admission and scale their hold. Q4 wheel slowdown and multiplayer use their own clocks.

The Release policy fixture passed for player locks, actor exceptions and Academy leaps. The retail MatrixMode camera has no direct JKX owner. Non-saber NPC channels require a separate check.

Ordinary Academy MP dual forward jump attacks now defer takeoff and use the same motion windows as SP. JK3MP alone admits the dual move index in the existing held-move payload. Contact and Force consumption stay on their existing owners. Custom hilt overrides and MP Rage recovery still depend on the corresponding gameplay systems.

On FFA2 with E8E8500C4949, the server and client accepted move 122 at 22864 ms, launched at 23264 and 23888 with vertical velocity 250, and agreed on 100 to 75 Force through the move. On Yavin1b with 530FB022517B, the lower extent went from 0 to 24 and back at 26464 and 26672, then again at 27168 and 27728 ms. The saber sweep fixture passed. The MP check measured the launch sequence and resource debit. Obstructed hull restoration has deterministic coverage.

### Authored foot commands

Outcast campaign profiles now bind animsounds.cfg cues to their own clips and aliases. Outcast MP uses its independent gait thresholds and Kyle model parent. Academy humanoids use the animation library's signed frame counts and sided contacts instead of the former walk/run subset. The first conversion change covers 180 of 185 authored steps plus walk/run aliases. Five contacts on closing samples need a native one-shot check. The Howler sound table supplies 24 cues. Generic SOUNDCHAN and effect events remain separate from this result.

The follow-up admits sided commands on the final sample of a single imported animation only after the bound library confirms a one-shot. Native loop frames and unbound clips remain ineligible. Release 4214B2FE3309 passed the native one-shot timing checks at 640, 656 and 704 ms, including no wrap after the final contact. The declaration audit now reads past nested animation command braces.

### Multiplayer torso release

Both multiplayer titles drive the torso from the accepted shot cue, including the separate detpack release. Academy melee continues to use its authoritative punch deadline. Replayed commands cannot create another body request. Respawn, spectator and veto paths clear the pending shot. No packet fields changed.

The initial rocket check failed before the client connected. The server rejected Outcast BOTH_RUNBACK1 frame 10 of 10. This requires a separate animation library correction before shot qualification.

### Identity and posture qualification

Both SP versions of PM_SetBounds copy the live actor hull and fall back to default dimensions without a client. Q4 keeps the clip on the player. SetClipModel establishes the translated defaults, CheckDuck applies forced posture, and standing requires clearance. See [forced posture](#forced-posture) and the two Yavin1b clearance windows above. MP roll generation remains a separate dependency.

The four-client FFA2 appearance, team and rejected-request runs passed. They exercised both team assignments, alternate and modular rigs, voice and skin fallback. Live replacement retained six blends and a hand bind. The replicated non-player character remains outside this player result.

The updated declaration audit passed for 113 Academy roles and 55 meshes, including all 185 authored humanoid foot contacts plus four walk/run alias commands on the tested bodies. Outcast passed 14 campaign model checks and both MP roster parent checks. Outcast MP BOTH_RUNBACK1 uses a real tenth sample at 450 ms and wraps at 500 ms. The same verified library binding that admits the closing one-shot contact now admits this full-length loop and its unsided step. Unbound native loop frames remain reserved.

### Multiplayer landing holds

Both games preserve a still-playing protected jump when movement clears the airborne request on touchdown. After the 64-unit clearance probe, a wall run can be shortened once to 130 ms. Only Academy protects wall stops. Life changes, knockdown and rejection drop the presentation state without extending the snapshot. A second accepted jump can restart the same clip after expiry. Release fixtures cover both sides of the deadline and dismount and stop exceptions.

After the library correction the two-client rocket test passed with one release at 1648 ms and both damage checks at 14 HP on 961C13DE0C19.

### Scripted channel release

See [independent animation owners](jkx-mission-source-inventory.md#independent-animation-owners) for player and NPC hold, release, save and combat results. This check covers active SP actors. Unavailable multiplayer actions remain distinct.

### Spectator height

The JK2MP loopback released the follow camera from standing and crouched players at 60 and 36 units before the native collision trace. Each command checks its own release. An additional lifecycle release made the old last-two-samples assertion unreliable. The initial reconnect had 121 health because the old fanout arena lacked predictionArsenal. Regenerating that fixture restored the 100 health assertion on both peers. Speed cleared before rejoining play. The largest observed baseline used 3,084 of 4,096 bits.

On the same staged module (E0277BEA924D prefix), server and client agreed on the Outcast right wall run at 9920 ms and dismount flip at 10384 ms with 75 Force, and the Academy front wall flip at 9776 ms with 80 Force. These qualify the exercised transitions only.

### Academy channel sounds

Academy CG_PlayerAnimEvents checks the current upper and lower parts independently. The native converter binds 78 fixed humanoid cues and 17 Yavin opening cues from the matching animation library. Frame offsets become one-based Q4 commands, respecting reversed spans. The two new commands use automatic channels and always-play sample groups. Synchronized copies can supply their own part's sound. Fading copies, obscured parts and replay are excluded. Existing commands retain their enable flag.

The 312 general SOUNDCHAN entries include 175 saber swing and spin events, 45 actor voice events and 92 fixed events. Saber execution and Tusken staff attacks already have sound owners. Aligning those exact event timings, actor-specific voices, unavailable clips and the 22 victory or showoff effects remain separate work. The original 24 Howler events are independent. This is source and conversion coverage, with audible playback still unverified.

The first character assertion expected only three upper-body events in BOTH_KYLE_PA_2. The archive also specifies a lower-body punch at offset 32. The fixture now checks all four fixed cues including frame 33. The character inventory passed for six families, 113 roles, 55 meshes and 1,448 compatible animations. The independent Outcast footstep inventory also passed.

### Timed grab restoration

Academy wp_saber.cpp WP_SabersCheckLock2 aligns Kyle's PA1 and PA3 pairs without contest pressure. RestoreLockPose previously sampled a fixed frame. UpdateSaberLock saw the expected animation name and never restarted it. Keep native saved playback for these pairs and preserve fixed-frame restoration for contested locks. Validate the release clip before aligning the victim. A missing restored release clears control without applying a new impulse.

PM_WeaponLightsaber protects a timed torso pose. WP_SabersCheckLock rejects the pose even at the last frame. Only Academy SP adds these checks. A level-three Push cannot turn a grab into an ordinary lock escape. The native policy fixture checks these distinctions. Exact PA1 recovery and PA3 impact attribution are separate from animation clock restoration.

### Family swap channel ownership

A Yavin1b character trace showed an idle on ANIMCHANNEL_ALL after replacing the Twi'lek rig. Torso and legs still reported BOTH_STAND2, but the fully weighted base channel prevented them from contributing. The idle also survived save and load. G_ChangePlayerModel keeps the same actor. After validating the joint hierarchy, reuse the native model pose capture and restoration path to match names and synchronized tracks without installing an idle. Keep Academy traversal reset separate. The regression checks same-tick clocks and a running family change.

### Multiplayer power holds

Both PM_Weapon implementations prioritize Grip. Outcast keeps its grip animation for Lightning. Academy uses a loop and reserves its two-handed variant for unarmed rank three. Its airborne choke controls both channels until ground support returns. The test trace now reads actual clip, cycle count, frame, weapon and ground state. Landing and rolling decisions still require movement command producers.

### Academy paired release recovery

In both SP PM_GettingUpFromKnockDown implementations NPCs can spring up at rank one. Outcast requires a player rank above one and Academy allows rank one. Kyle's PA1 and airborne PA3 releases now transfer to player or Jedi recovery without a subsequent release-pose overwrite. PA1 extends the player hold. The PA3 jump window combines the retail input clamp and get-up lead. The general recovery check still requires standing clearance.

Twelve deterministic Academy cases and Outcast controls passed in the native sweep suite. Character binding refresh and 114-role inventory passed. A live grab was not forced. Creature release, super-break producers and rolling input remain distinct dependencies.

### NPC animation clock

SP PM_SetAnimFinal samples Speed at admission. A torso-only command leaves the legs on their own clock. Native player, script and NPC playback share the source-rate calculation. Jedi one-shots use the active actor's modifier when they own the pose. Saber move playback stays with BindPose. Explicit hold durations, locomotion loops and MP replay retain their independent owners. Neither campaign has a MatrixMode camera clock.

### Live campaign movement and channel checks

All six Jaden profiles passed replacement and restore. Changing from Twi'lek to human during the same walk preserved the leg clock. The normal and rank-two Speed periods were 1200 and 600 ms on Academy, 1296 and 648 ms on Outcast. The mixed-title run with DLL 172021737700 passed both NPC rate assertions, an independent player split, save/load, callback cancellation and the transitions through Kejim Post, Yavin1b, Pit and Pit2. Pit restored zero armor and Pit2 granted 100.

Outcast and Academy rank-two Grip checks observed 86–92 airborne samples per peer. Only the Academy victim used BOTH_CHOKE3 on airborne legs. Under Outcast Lightning all three peers observed five distinct frames of the grip pose.

### Academy actor frame voices

G_ParseAnimationEvtFile registers 45 actor-relative SOUNDCHAN events in the humanoid library. CG_PlayerAnimEventDo asks the animated actor for its custom sound. The native converter now binds 41 upper and four lower commands, preserves the fixed choke1 and numbered variants, and emits separate Kyle and boss Kyle voice jobs. The native animator checks channel ownership and permits the final victim pain sample at 86 of 86 for a validated Raven clip. Zero probability means always, while a value of 30 admits draws 0 through 29. A missing actor sample stays silent.

Kyle's miss and the PA_1 and PA_3 pairs account for 27 events. PA_2 accounts for 14 more but has no autonomous attack producer. Four are conditional hand-loss events. Saber swings and catches already have separate playback owners. The victory and showoff effect clips still lack a request path. These counts measure bindings, not audible playback.

On the staged Release DLL 871DE19330BA, the inventory covered 114 roles, 55 meshes and 1,448 compatible animations. Both Jaden and Kyle voice pairs resolved. On Yavin1b, Kyle's miss produced land1 at 64 ms and PA_3 produced jump1 at 176 and 4,144 ms. Female Jaden's PA_3 choke requests arrived at 1,232, 1,904 and 2,704 ms. Her PA_1 terminal pain75 played at 2,976 ms. The initial fixture incorrectly required one occurrence per shader. It now matches every occurrence against the authored frames and checks the selected profile, clip and one-step timing. Muted traces establish requests, not audio quality.

### Multiplayer foot command ownership

Outcast CG_RunLerpFrame and Academy CG_PlayerAnimEvents sample the active legs. The frame ownership introduced in d6f875b31 filtered animation sounds but ordinary foot commands still followed the outgoing blend. A synchronized lower copy could also have ordinary commands disabled. Both MP player types and their bots now take contacts from the current legs or full body only. The lower permission covers the heavy foot events. Replay, fading and torso-only layers cannot emit those contacts. SP and native Q4 keep ordinary commands.

The surface selection in 3667f63bd already dispatches Academy MP through FootstepForSurfaceJK3. Restoring additional material distinctions and cg_footsteps marks belongs with the terrain work. The native owner fixture checks eligibility independently of audible output.

On the FFA2 model-swap run with 474FF51E42E3 the server emitted stone steps at 31856 and 32160. The local client skipped prediction frames 1991–2007 during the model load. Its leg track kept start 31648 but went from sample 8 to 20 in 288 ms. The first step fell outside the native service interval. The per-client leg sample now admits only crossed contacts from the same clock within one cycle. CG_PlayerAnimEvents accepts keys within three samples of either edge. Outcast CG_RunLerpFrame uses a separate threshold and wrap case. A step-only frame command mask prevents repeated sounds, scripts and weapon commands from other event types. Respawn, visibility loss and rejected state invalidate the sample.

On 87F24F2B9E91 the original short forward pulse could finish before the model returned. A stance correctly discarded the previous gait. Holding forward for a full second after requesting the model kept the same running clock. Server and owner recorded four contacts at the same times in each game, 21616/22000/22272/22640 in Outcast and 31248/31552/31904/32192 in Academy. The observer received four Academy contacts with interpolation delay. This replay did not reproduce the precise 288 ms stall. The 8 → 20 crossing and edge limits are deterministic fixture evidence.

### Academy protected knockdown

Academy G_Knockdown protects PM_LockedAnim legs before breaking a lock. WP_ForceKnockdown does so before Boba's evasion. [StaffKnockdown](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::StaffKnockdown") selects this by victim identity. The shared saber controller retains ownership of PA_1 and PA_3 and hands release to the existing fall logic. The grab restore fixture checks each participant's pose and clock, damage beats and release separately. Subsequent PA_3 landing damage is a combat dependency.

### Locked torso and Force activation

Academy's WP_ForcePowerUsable checks the timed torso, separate from G_Knockdown's leg decision. F1 moved ForcePoseLockedJK3 into the Academy branch of [ForceStartBlockedSP](../../src/game/jkx/sp/force/Eligibility.h "ForceStartBlockedSP"). The check shares the script replacement timer and gates new casts without keeping an existing toggle alive. The Academy Force fixture requests Sight, Protect and Heal under an upper-only lock and checks health, energy and timers before release. Outcast and MP skip the Academy campaign pose check.

### Academy grapple command ownership

PM_AdjustAnglesForGrapple preserves facing while G_CheckClampUcmd and ClientThink handle movement and victim input. [ClampGrappleInputJK3](../../src/game/jkx/weapon/WeaponSaber.cpp "ClampGrappleInputJK3") consumes the weapon edge before EvaluateControls and leaves quick recovery input available in PA_3_FLY. Timed locked channels protect Jedi pain, evasion and Force decisions. Cinematic owners and the two MP variants remain independent.

Before the input extension, 777631AA6ABA passed PA_1 and PA_3 across save and restore on Yavin1b. Each resumed with unchanged channel clocks, three distinct damage windows and the intended knockdown or flying release. The original fixture looked for loadingSaveGame=1, absent from this build. The engine's Game Map Init SaveGame marker followed each named save. Sight, Protect and Heal left health and energy intact under the upper-only hold in jkx_academy_force.py.

### Long leap playback order

Academy PM_CheckJump requests START before stopping Speed. PM_SetAnimFinal samples the old legs. [SetJumpPose](../../src/game/jkx/sp/ForceJump.inl "SetJumpPose") now records the rate with the deadline. The later body pass consumes it on START, and movement reset, landing and teleport discard it. Before this correction 90b4cc737 used 2600 ms even at rank three. The speed fixture checks both the gameplay and animation deadlines.

In both games CG_MatrixEffect owns the Matrix exception. G_StartMatrixEffect requires normal time and Academy excludes an active camera. JKX lacks the broadcast thinker, camera/clock transfer and exit on time, ground or target loss. Combat, fall and vehicle producers are independent from the Speed rule. The current slowMoFall flag and cinematic camera do not represent that state.

Release D9F883FB04F7 on Yavin1b recorded 19900–20550 ms on both START channels with the movement deadline at 20550. The attack trial switched from START into ATTACK before recovering through the air and landing clips. Both finished grounded, with minimum energy 30.

### Equipment during model replacement

Raven's G_ChangePlayerModel rebuilds the weapon attachment on character replacement. JKX keeps the bound entity across compatible joint tables. The ordinary weapon switch later updates the mesh. The opt-in jkx_characters.py --equipment fixture observes the outgoing active saber, a requested Bryar switch, the animated reverse switch, and the recovered saber. It checks all seven third-person samples against the hand joint, entity number, selected mesh, model identity, current and requested slots, readiness and animation time.

On the .install Release module 14E29DC041A0, jkx_characters.py --equipment observed world entity 572 bound to Jaden's weapon hand on all seven Yavin1b samples. Twi'lek to human at 17152 ms retained the outgoing single_1 saber and requested pistol. Human to Zabrak at 19088 ms retained the lowering Bryar and pending saber. The same entity returned ready with single_1 at 20960 ms. The two swaps did not advance either sample clock.

### Matrix camera time dependency

Both campaign CG_MatrixEffect implementations own a timed orbit. G_StartMatrixEffect requires normal time at admission. The overlapping case is Speed starting during a shot, including on an independently accelerated NPC. JKX has no active orbit clock. The weapon wheel, trails and ordinary cinematic flag do not establish that condition. Keep player.animation-timescale partial until presentation.slow-death and presentation.matrix-trail supply the camera lifecycle for GetTimeScaleMod. Recheck active and expired cases separately from the verified long leap.

### Standing occupancy

Both pinned MP PM_CheckDuck implementations test the complete requested box at the current origin. A sweep of the crouch box can overlook overlap at the feet. OpenJK codemp b319c52f later introduced a tiled PM_CanStand test. JKX follows the original stationary test through native Contents, including the selected lower bound after a dual jump. Only the existing airborne SP untuck lowers the origin. Stock and grounded SP retain their sweeps. Static policy assertions separate both MP variants, both SP variants and unset sessions. This does not manufacture MP roll, mount or paired throw state.

### Multiplayer landing ownership

Both MP PM_GroundTraceMissed paths distinguish a clear 64-unit drop from a step. PM_CrashLand uses the retained takeoff direction and TIMER_LAND for ordinary legs. Academy checks for an active directional Force jump first and can request both channels even before that gate. [JumpPose](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::JumpPose") uses native hull support and the playing clip, preserves protected wall movement, and consumes each touchdown once. A missing clip, interruption or expired deadline releases the local presentation record. The MP snapshot is unchanged. The command owner for rolling and the special kick landing rules remain distinct.

On Release DA5041BD2094 the two ordinary MP trials agreed frame-for-frame between server and client. Outcast heights were 53.53 and 115.57 with touchdowns at 10256 and 12144 ms. Academy heights were 62.88 and 124.04 with touchdowns at 10624 and 12432 ms. Only the higher arc requested BOTH_LAND1. Both kept TORSO_WEAPONIDLE2 and released the legs at the first tick after 130 ms. The original 32 ms wall-clock pulse reached 71.71 units in Academy, and a 1 ms pulse missed an input sample. The 16 ms fixture requires two measured heights straddling 64 and rejects a run outside those bounds. Outcast backflip agreed across 47 samples.

### Landing regression follow-up

The compiled Academy Pit wall fixture passed the left wall run and flip with the same 75 samples on the server and client. A separate Yavin1b no_roll check missed its crouch sample after 256 ms, beyond the 175 ms input timeout. Holding until the explicit release with more timeout margin recovered BOTH_CROUCH1WALK and retained the no-roll assertion. The allowed landing trial reached BOTH_ROLL_F and returned to support. Jan's Kejim follow-target regression cleared and reacquired the enemy and fired.

### Multiplayer special jump restarts

Outcast 85f5846 PM_SetAnim forces RESTART for special jumps. Academy d71d53e BG_SetAnim removes that exception, as does OpenJK Academy. A later Outcast special request can restart an unfinished same-name clip. Replaying the same start cannot. Both PM_AdjustAngleForWallRun paths request both channels when contact fails. A deliberate dismount retains the independent weapon or hand request. Active shots still arbitrate above the movement request in UpdateAnimState.

JK2CombatPolicyTest covers stale, equal, early and finished admissions, both wall stops and intentional dismounts. No prediction fields changed. Speed admission timing remains a separate comparison.

### Scripted leap clock

The pinned Q3_Interface implementations (85f5846 and d71d53e) request upper before lower. PM_SetAnimFinal samples the previous legs in both titles and in OpenJK. Academy's long-leap exception belongs to that outgoing pose. The script binding now samples before PlayAnim, as in the NPC paths. Outcast keeps its existing rate.

On staged 925945C47436, jkx_title_runtime --switch logged TITLE_PLAYER_LEAP_CLOCK. On one simulation tick the rank-two entry into BOTH_FORCELONGLEAP_START took half its unscaled duration on both channels. The replacement lower stand used its normal length and left the upper deadline intact. Both mixed-title NPC clocks passed independently.

### Floating player hull

JK2MP 85f5846 bg_pmove.c 4222/4409/4425 and Academy d71d53e 9891/10123/10369/10693 retain PM_CheckDuck after PM_FLOAT suppresses upmove. OpenJK keeps this order. BeginMove uses Q4 spectator locomotion with CONTENTS_BODY during Grip. MovePlayer now checks posture before that branch. Actual spectators have no body. A blocked standing box stays down, while unobstructed victims can stand despite a held crouch input. The existing standing trace, posture restrictions and camera smoothing remain authoritative.

The native decision fixture separates both multiplayer variants from SP, absent bodies and ordinary movement. The rank-two network fixture checks the hull and view target before, during and after a lift.

### Jump restart qualification and Speed dependency

Staged 925945C47436 matched server and client over 47 Outcast backflip samples and 75 Academy wall-run and dismount samples. The native assertions cover early restart and involuntary contact loss separately.

Outcast bg_panimate.c PM_SetAnimFinal divides the leg hold alone by 1.7 under Speed. A nominal 1850 ms run holds 1088 ms. PM_AdjustAngleForWallRun uses the remaining hold for the 500 ms cutoff and compares it with the original duration for dismount. Academy limits this adjustment to gait. A Speed cast expiring one tick after takeoff can be recast before the next snapshot. speedCancelTime gates cancellation only, so both deadlines can describe the new cast. Neither an expired timestamp nor current Speed can identify the old admission. The Outcast exception requires a replicated admission flag or authoritative leg deadline. Keep the existing jump codes and snapshot meanings intact.

Staged A7B6915ABB1F passed rank-two Grip with held crouch. The server and victim went 40/36 → 64/60 → 40/36 (top/view units) in both titles. Outcast lifted on frames 1326–1576 and Academy on 3036–3286 on the server. Both ended at 72 HP. Academy initially exceeded the cold-start timeout before the second player's 18-second overhealth wait finished. Increasing only the fixture startup allowance preserved the 4016 ms cast assertion. Low ceiling rejection has no live sample in this run.

### Player gesture admission

Outcast 85f5846 PM_Animate accepts a moving ENGAGETAUNT on the torso for 1000 ms. Academy d71d53e G_SetTauntAnim uses the same style-to-pose choices in g_cmds.cpp and g_active.c but distinct input owners. Academy MP checks movement first and reserves the extended gestures for Duel. SP uses the actor channel holds and can interrupt meditation via MEDITATE_END. NPC gestures remain independent. OpenJK's optional hilt overrides are separate.

SetEmote carries the basic multiplayer request. ServerReceiveEvent validates extended requests, then RequestTaunt admits the pose. Five previously unused hand values preserve all previous codes and snapshot widths. The native fixture checks moving commands, modes, style groups, blade intent and those values. Continuous gesture input, MP meditation exit, voice palettes and possession remain under review. No gameplay verification credited at compile time.

### Gesture recovery and repeat

Raven 85f5846 PM_Animate checks BUTTON_GESTURE while held. Outcast MP now maps `_gesture` to a local command flag, submits the existing emote request only on leading frames and respects the native flood deadline. Spawn and life changes clear retries. There is no new wire field or automatic key binding. Academy PmoveSingle clears the hand on interruption, but keeps BOTH_MEDITATE_END until the final interval. Use the existing hand deadline with a released hand. Other cancellations clear both. The native fixture checks 549 and 550 ms, missing clips and other poses.

On 04A77A30999D, Yavin1b passed `--gestures` with taunt, bow, meditation, flourish, gloat, interruption, recovery and single, dual and staff variants. Outcast MP accepted three one-second torso holds while preserving crouch and recovered on the authority, owner and observer. Academy MP rejected crouch and duplicate requests. In the first run the owner first logged the staff gesture 608 ms after authority and failed the duration assertion. An unchanged repeat passed both 5050 ms gestures on all three peers with 128 ms owner onset lag. The first delay remains unexplained. These runs precede keyboard repeat and the meditation exit change.

### Outcast campaign gestures

At Raven 85f5846 and in OpenJK, g_cmds.cpp G_Taunt sets a 100 ms request. PM_TorsoAnimation chooses BOTH_GESTURE1 with override and hold, without restart. The JK2SP player consumes the request during Think. Both native channel holds must still own the gesture for the saber trail to run. The ordinary hold includes the last frame. A second request cannot rewind playback. Victory is independent of gesture playback and addresses Kyle's specific voice line before extinguishing the blade.

The native `jk2-victory` conversion command resolves the WAV reference through the shipped MP3 and publishes its own shader. Existing installs can run `refresh_walk_ik.py --victory` with the usual retail and Q4 roots. The original animation sound bank stays intact. The Academy command list instead calls G_SetTauntAnim and omits the old victory command.

### Idle variation ownership

Compare Raven 85f5846 and d71d53e G_CheckClientIdle in the two campaign g_active.cpp files and Academy MP g_active.c. Outcast MP has no corresponding selector. The shared clip selector waits strictly more than five seconds. An interruption retains any later cooldown. The native converter binds named variants from the active model library. Outcast's missing STAND3 and STAND4 variations fail the same animation availability gate. Academy's STAND5 is outside its standing predicate.

SP uses the existing serialized actor clock, current channels and third-person view. Academy MP uses server input, health plus armor, view movement and held actions. A life-tagged instance event carries only life and selection, with Q4's existing event timestamp driving playback on both channels. A late join can miss an already dispatched one-shot. Snapshot and save formats are unchanged.

### Academy Duel voices

Compare d71d53e and OpenJK codemp G_SetTauntAnim, CG_LoadClientInfo and EV_TAUNT. In Duel and Power Duel the native import resolves each of five three-slot voice groups independently, using that body and then the gender-specific directory. The server selects a numbered slot on an accepted request and broadcasts one sound. A missing slot follows the retry order for that command before the unnumbered taunt. Bow and meditation are silent. Model changes select the current voice path. Outcast and ordinary Academy FFA retain their existing plain cue.

The SP client loads basic and combat sounds for Jaden. Both retail Jaden banks contain unnumbered taunt.mp3. The request for numbered speech can retry number one, without a plain cue fallback. Do not copy the Duel choice into campaign playback.

### Channel producers outside the posture pass

Academy MP bg_pmove.c checks for an actual BOTH_A7_KICK_F_AIR, B_AIR, R_AIR or L_AIR leg animation at landing. It replaces both channels only if the torso matches. The landing clip has its own duration, independent of TIMER_LAND. The Jaden library has all four 750 ms air clips and the 700, 500, 550 and 550 ms landings.

The resolver found LS_KICK_F_AIR only at its declaration. Move data from 25cef6c66 does not activate the move. HeldMoveAllowedMP admits the early saber range and dual jump. WeaponMelee.inl in 39664b0c2 alternates punches. ForceKickFlip from d4b749db9 belongs to CheckGroundJump and cannot produce these clips. An actual request needs staff alternate selection, clearance and flip tests in bg_saber.c and contact timing in w_saber.c with at least 100 ms elapsed and 250 ms remaining. Keep those under saber.kick-selection and saber.kick-contact. MP rolling likewise depends on the movement command owner. The active posture selector cannot infer either from downward velocity.

### Outcast gesture and idle qualification

Staged 5FFD651BA177 on Pit2 accepted BOTH_GESTURE1 at 3472 ms. Repeating the request retained both deadlines at 9972 ms, and Kyle returned to BOTH_STAND2 by 10016 ms. Victory left the saber stance. The native importer verified one victory sample without changing the existing step bank. Two refreshes retained 490 identical declaration hashes.

On Pit the initial pistol assertion sampled at +4496 simulation milliseconds after 5850 real milliseconds, before the +5008 ms start. The fixture samples later and retains its original start and duration assertions. The repeat started both saber and Bryar variations at +5008 ms. Crouch broke the first pose without shortening the cooldown. The pistol variation ran from 28272 to 35722 and had returned to separate ready tracks by 38208. Academy MP voice staging verified 368 numbered cues across 38 voices, 657 distinct samples, 138 meshes and all 43 bot declarations. This establishes asset coverage separately from live Duel playback.

### Academy idle timing

Yavin1b on 5FFD651BA177 selected the long saber variation at 26176 ms. Crouch interrupted it and the player returned to standing without an early restart. The pistol variation started at 42960 ms, 5008 ms after the last first-person sample. Both tracks ended at 50410 ms and normal equipment posture resumed. The same strict threshold and channel rules passed the Outcast fixture.

Academy MP `--idle-variation` on 5FFD651BA177 passed with a server and two clients. The server selected BOTH_STAND1IDLE1 at 56944 ms, 5008 ms after the final crouched command. Both peers rendered the original start at 57024 ms. Crouch at 58096 ms interrupted the pose with the observer's final sample at 58144 ms. The largest player baseline used 3171 of 4096 bits.

### Idle on late join

Q4's instance event path does not retain prior idle notifications. At initial reliable delivery after the player spawn messages, send only a same-instance active Academy idle with both channels still on the selected clip. Keep the queue timestamp current and carry the original pose start in the optional initial message. The ordinary live event stays five bytes. Initial delivery uses nine bytes, with no change to the player snapshot. The fixture checks a join 4500 ms into a 7500 ms variation, rejection after interruption, a future timestamp and an older life.

### Campaign voice selection

At d71d53e the live command path calls G_SetTauntAnim and G_TauntSound. The old G_Taunt and G_Victory helper definitions have no active Academy console entry. Bow and meditation omit speech. The other poses select the family before the numbered request, even in the air. Duel and SP share the initial family only. The SP client retries number one, while Duel can switch groups. The actor's current profile supplies the shader and the numbered sample. The unnumbered Jaden taunt is ineligible. All 17 installed Academy saber definition files lack a gesture override.

### Controlled saber gestures

Both releases use G_GetSelfForPlayerCmd in game/g_svcmds.cpp. Only a client carrying a saber can receive a redirected gesture. Outcast keeps victory on Kyle. Academy routes all five gestures and chooses the voice on the recipient. JKX uses the level-four possession target and its own gameplay title, style and animator. Full-body poses consume camera deltas during the lock. Release clears only channels that still own that pose. The controlled actor's animation deadline stays independent of script tasks.

Source and Release compilation checked. The possession fixture in force_cast_runtime.py exercises both recipients separately from the local gesture checks.

### Humanoid frames and controlled gestures

Release module 0DBE237AAFDB matched the linked build and both staged copies. All four native fixtures passed. Comparing assets1.pk3 with the refreshed player definitions using jkx_characters.py --retail-events matched each clip, offset plus one, event type and multiplicity for 312 sound events, 185 steps and 22 effects on all six Jaden rigs. The first broader inventory ran before the duelist refresh and found stale staff declarations. After publication it passed across 114 roles and 55 meshes. Cinematic banks add 17 commands independently.

Yavin1b replayed the voice and blade frame probes and five gesture commands, including dual and staff. Female Jaden's sampled numbered requests resolved no sample. On Pit, controlled Tavion kept her first start at 3264 ms and the Academy cultist at 6880 ms. Both held BOTH_GESTURE1 through a second request, then released to idle. Kyle stayed in BOTH_STAND2. The cultist issued one numbered taunt request, variant 2. Pit2 repeated Kyle's gesture without extending it and sheathed on victory. Muted traces establish sample selection only.

The Academy MP rule covers admission and pose selection. Retain the [earlier delayed onset and successful repeat](#gesture-recovery-and-repeat) as separate networking evidence. Duel audio and specialist rig coverage are independent of player frame bindings.

### Speed on multiplayer jump admission

In 85f5846 PM_SetAnimFinal divides the admitted leg hold by 1.7 under Speed. The torso can keep its own full interval. PM_CheckJump compares the remaining leg timer with the original duration when testing a wall dismount. Academy MP applies its gait filter and keeps the original jump hold.

Outcast's active Force deadline in the latest snapshot cannot establish that earlier decision. The server sends a nine-byte reliable event for accelerated starts with lifetime, start and move under the existing spawn envelope. A same-arena join receives only a still-active start. An earlier event can remain relevant during dismount. Prediction maintains its own guess and drops it before replay. No snapshot field or existing event number changes. Impaired arrival, mid-jump join and SP camera effects remain separate checks.

### Solid touch admission

In 85f5846 and d71d53e each PM_AddTouchEnt excludes the world, checks the 32-slot cap and ignores an entity already in the list. ClientImpacts checks duplicates again. OpenJK retains that rule. Trigger volumes run separately. Before this change both CheckGround calls and SlideMove could signal the same object during one evaluation.

All four variants admit the first non-world solid contact by entity number per move. The native callback keeps its trace and velocity. Trigger queries, support checks, collision impulses and unrelated mode rules retain their own execution. Native room-scale walking starts a separate movement result. A fresh prediction replay rebuilds this scratch list without adding snapshot or save data. The fixture checks the world exclusion, stable order, a repeated first entity after unrelated touches, saturation and reuse on the next movement. This does not qualify separate NPC touch responses or the timing of impact damage.

### Embedded hull support

In both Raven releases and OpenJK, SP PM_CorrectAllSolid leaves the jitter search unfinished and clears support. Both MP implementations scan offsets from -1 through 1 with Z changing fastest. A clear neighbor authorizes a fresh trace directly under the original hull. It never relocates the player.

Both support passes test native hull contents. Campaigns clear support immediately. Multiplayer first retries support at the original position if any of the 27 samples is open. Ground collision and impulse callbacks still require actual support. Native Q4 has no allsolid flag. An overlap of matching contents at both ends of the 0.25-unit sweep supplies the test. This cannot distinguish two extremely close solids of identical contents. Untitled Q4 retains its fallback. The policy fixture checks mode selection and the order of all 27 offsets. A live enclosed hull and a shallow edge still need qualification.

### Campaign command locks

Script locks and hostile holds suppress living campaign controls before zoom or attack. A held player turns toward the saved caster. Camera ownership, respawn, menu input and external velocity remain independent. Only Academy accepts contact Drain. Raven ClientThink_real (85f5846 and d71d53e), WP_ForcePowerRun and PM_AdjustAnglesToGripper agree with the OpenJK branches. The prior grip mask in Move (2e4d86aaa) ran after weapon consumption. Both titles now use actor origins and a one-second look reference, resolved by spawn ID. Movement-only restrictions continue to leave weapon input intact. CheckCampaignControl covers lock expiry, simultaneous holds, inactive modes and death at compile time. Live interruptions remain in the batch.

### Multiplayer scoped commands

Outcast clears translation and positive up while charging. Academy permits movement, cancels the scoped charge, applies the first command against the 1000 ms recovery and halves speed strictly after scope lock. Replay keys admission by player life and command frame. PmoveSingle, BG_AdjustClientSpeed, PM_AdjustAttackStates and PM_Weapon establish this order. JK2MP bg_pmove.c 4293–4318 and JK3MP 10102–10175 differ at motion during charge. The old 7d34fdc76 move-to-unzoom rule conflated them. No wire fields changed. Check the second release at 5250 ms with the two prediction scope fixtures. Class and roll speed remain separate work.

### Campaign disruptor movement

Both SP titles unzoom before input locks on jump or standing translation without use. Crouch and use can retain a scope. Only a fresh alternate edge while stationary or crouched starts zoom. Leaving scope releases a charged shot. Raven ClientThink_real, PM_AdjustAttackStates and PM_DoChargedWeapons agree in both SP releases and OpenJK. This replaces the maintained jump case's expectation of a suppressed right flip. The updated case samples scope state before jumping and after both input changes. MP still owns cancellation through ScopeZoom.

### Multiplayer bot barriers

Both MP players retain Q4 trace ownership and pass-entity exclusions. The server bot slot and replicated roster identity select BOTCLIP for Outcast and MONSTERCLIP for Academy. Players passing through bodies skip both additions. Raven 85f5846 g_active.c 1291–1299 and d71d53e 2822–2830 agree on the dead and spectator bypass. OpenJK's SV_PMTrace wraps the noncapsule trace. Academy corpses lose monsterclip to avoid obstructing bots. Conversion already preserves filtered bits 8 and 2, checked by Q3BspTest. FFA Raven and FFA2 lack isolated barriers of each type, so live bot travel cannot prove the differential.

### Command octants and body yaw

WalkMove and AirMove select the octant from filtered axes, easing pure lateral input one octant toward forward on release. Campaigns retain the separate backwards-run latch. Multiplayer folds diagonal leg yaw and applies the Outcast-only torso offset. All four PM_SetMovementDir implementations share that release rule. CG_PlayerLegsYawFromMovement reads PMF_BACKWARDS_RUN independently. CG_G2PlayerAngles and BG_G2PlayerAngles reverse the velocity fold only for octants 3 and 5. Q4 forwards user commands. Local replay restores the retained octant from up to 256 frames of same-life history. With no sample, a newly observed coasting actor uses forward until its first directional input. This limits remote pose reconstruction. The wire format is unchanged. The compile-time fixtures cover all signs, side release, swing thresholds and replay wrap.

### P3 command batch at 96f46f34d

The linked, packaged and installed game modules matched SHA-256 32145D728840F6AF364C9FEC73E9EBB6CE18468C8B75EFB331A29464954A340F. All four native fixtures passed. In the isolated Vulkan profile, Pit force_jump_runtime passed after allowing the deferred script probe a tick before injecting jump (scope 1, 0, 0 and BOTH_FLIP_R). Yavin1b passed late, run, duck, side, rebound and landing_roll. No direct stuck-hull or duplicate callback observation is claimed. The first MP loopbacks exposed a stale unscoped second pose in Outcast and no disruptor in the Academy arsenal fixture. The changed mutable ScopeZoom parameter also changes the caller fingerprint in NonLocalClientPredictionThink. The remote branch still bypasses movement filtering.

### Disruptor release pose

Use the accepted shot mode from FireShot or ReceiveShot to select the disruptor attack clip. The current scope now controls only the ready pose. Saber, traversal and interruption priorities remain unchanged. In the first Outcast loopback both shots consumed six units as alternate attacks. The second release closed the scope before presentation, so the torso switched to BOTH_ATTACK3 instead of BOTH_ATTACK4. This corrects the native animation consumer without replaying the fire event.

### Academy prediction arsenal

Prediction maps may override weapon bits and ammunition from their own title's player definition before restoring the inventory. Normal match rules, stance, bot configuration and the snapshot layout are unchanged. The old arena gate skipped the ordinary loadout but Jaden still inherited weapon_bits 5. The Academy reconnect arena now supplies the intended explicit test arsenal when predictionArsenal is set. This permits testing the actual charge and cancellation path in both titles.

### Scope prediction qualification

At c9ed57b8a, the linked, packaged and installed game DLLs matched SHA-256 D959BF35B8685AF1C5F1E9DEA44C75CE5E6128CC9E8307F20F7B8941E1BAD01F. The muted Vulkan 720p loopbacks used the isolated prediction profiles. Outcast client and server both recorded two scoped releases on command frames 820 and 950. Each consumed six units and used BOTH_ATTACK4. Academy recorded one such shot at frame 700. At frame 830 the next command retained forward 127, cancelled charging, applied scoped speed and recorded a 1000 ms recovery with no extra shot. Baselines used 3084 and 3171 bits of 4096 respectively. No impaired-link or two-player claim is made for this scope test.

### Multiplayer movement speed

Both MP simulations reset to base speed for every command and apply Force and saber limits before the native movement step. Outcast truncates individual reductions to integers. Academy retains fractional values and limits strong transitions. BG_AdjustClientSpeed in 85f5846 and d71d53e starts from 250. Academy scales grounded backward running by 0.75, active Grip by 0.4, Speed by 1.7 and settled scope by 0.5. Both apply victim slowdown and distinguish backward attacks from spins. The previous ForceSpeedScale (38a6aae20) lacked the directional saber decisions. The new AdjustClientSpeed feeds both Q4 speed limits.

Pinned Academy bg_pmove.c ends the function at the roll cap. OpenJK import 14cea156 already contains the two additional hilt multipliers retained by 260c59c2. This pass follows d71d53e. No live Siege class grant or body-drag state supplies g_active.c's base speed changes. Rage, dodge and throw recovery depend on those action producers. Original command replay during a newer saber move needs a separate admission sample.

### Multiplayer traction

The native Q4 hull solver and velocity integration remain in place. Both MP command paths exclude jump from ground and airborne horizontal scaling, use 10 ground acceleration and 1 air control, and combine wading and ground drag. Academy removes ground drag on a dry player support. Both Raven PM_CmdScale implementations exclude the jump axis, so holding jump must not reduce forward speed. A normal MP landing no longer starts the Q4 crouch slide. The native friction override, swimming controls and spectators retain their own paths. Compile fixtures exercise the dry and wet player support rule independently of the Q4 hull sweep.

### Multiplayer rolls

PM_TryRoll and BG_CmdForRoll in 85f5846 and d71d53e drive the MP admission, solid trace and direction windows. Preserve the Outcast client-zero veto and integer reductions. Academy applies direction even below the speed gate. Follow the pinned running pose test before OpenJK's additional speed threshold. The SoulCal window needs an active move producer to exercise it.

BeginMove records gait by life and frame. EndMove checks landing impact before the step event. A successful roll owns both channels and the crouched hull with standing eyes. Four remaining values in the existing five-bit move field carry direction. UpdateRoll recomputes commands from the original start on replay. Native decision cases and two-client --roll probes cover these paths separately.

### Saber speed replay

ReadHeldMove supplies the validated interval before the newer presentation pose can suppress an older confirmed move (c523ff8e2). ReplaySaberSpeedMP uses server timing first and discards acknowledged, rejected or expired predictions. This adapts BG_AdjustClientSpeed to Q4 replay without extending the snapshot or restarting an animation. Both MP titles preserve the pinned reductions. The additional OpenJK hilt scaling is outside d71d53e. CheckSaberSpeedReplayMP covers the interval boundaries and corrections.

### Flip contact authority

Only Outcast MP queues player contacts during the wall flip. Its server consumes and clears the victim after physics, using the final velocity for damage and push. Academy retains ClientThink_real but all three forceKickFlip writes in PM_CheckJump are commented out in d71d53e and OpenJK. No victim can enter the impact branch. The previous direct invocation used launch velocity (d4b749db9, 6ba1c12a9). CheckJump now lets the JK2MP launch feed AirMove. EndMove consumes an idEntityPtr on the server only. No victim reference crosses the network. The --kick probe compares launch and post-move velocities and distinguishes the two retail rules.

### Wall run facing

All four PM_AdjustAngleForWallRun paths select 100, 175 or 250 from forward input. Academy rejects steep contact or head-on obstruction on the new tangent, preserving incoming forward for this command. Outcast uses its updated yaw. Campaign and MP retain distinct lateral pull and Z handling. The 32-unit forward probe stops at a dot product of −0.999 or less. Academy admits Z normals from 0 to 0.4 inclusive. The earlier campaign helper (7e949b00d) served only SP. Both MP titles previously accepted any side impact (6ba1c12a9). Native assertions check the inclusive thresholds and clear traces.

### Academy multiplayer wall traversal

Academy uses the forward-air floor probe for vertical running, a separate side-priority grab trace for rebounds and a timed release. Remaining pose time drives climb, dismount, ceiling abort and crest. The native movement step suppresses gravity while attached. See d71d53e bg_pmove.c PM_AdjustAngleForWallJump, PM_AdjustAngleForWallRunUp and PM_CheckJump, also retained in OpenJK. Rank two flips from the front. Rank three can climb or grab. The new move indices 23–29 use the existing five-bit field, rejected for Outcast. The server and local owner share command processing.

G_Damage and ForceThrow gate both G_LetGoOfWall calls behind g_debugMelee, which defaults to zero. The normal rebound releases on time or loss of wall contact. Debug melee is inactive in stock play. Native assertions cover thresholds. The front and lateral contact fixtures inspect ordinary release, movement and the replayed pose.

### Second movement batch

6b7c9a14c on the staged Release module 5C17565DC7E7F6C64E9C99DE346028B0A7672324CD9DBC30114D0FDF7D75048B. Both linked hashes matched the installed game DLL. Combat policy, saber sweep, Raven text and BSP fixtures passed. A launcher variable initially shadowed the Python function, corrected before live results.

Both Pit MP test arenas ran --roll --clients 2. Server, owner and observer agreed on a 1,020 ms BOTH_ROLL_F start (24,688 ms Outcast, 16,528 ms Academy). Server and owner sampled 64 frames on both channels, observers 59 and 58. These exercise open clearance, running admission and continuation on input release. Hull and eye ownership were checked in source. Blocked starts and landing rolls need separate runtime cases.

Outcast --kick consumed one contact at 18,816 ms. Launch 418.059 became 404.677 units/s and produced 20 damage and knockdown. Academy made an ordinary jump against the second player without kicking. Outcast front produced BOTH_WALL_FLIP_BACK1. Academy front ran vertically and exited. Both lateral Academy rebounds released after 512 ms with 336 vertical speed and 90 Force remaining from 100. Left wall run and flip matched on client and server. No crest or debug melee qualification is implied.

The right Outcast wall run and flip matched on both ends. Both scope reruns, Outcast's Speed-assisted wall run and Academy's FFA2 dual jump passed as well. Peak observed player baseline across the ten roll, kick and wall probes was 3,212 of 4,096 bits. The observed Academy launch and release debits are historical measurements. BG_ForcePowerDrain recalculates those charges from ascent and rank, requiring a separate correction.

Yavin1b accepted 12 movement cases including front, crest, lost contact, four rebounds, dismount, reload and both lateral attacks. These clips passed before unifying the attachment physics. The fixture used a staff stance and did not verify single-hilt equipment.

The first wide review found incomplete dependency lists for SpawnToPoint, WalkMove and Friction. Fresh translation units resolved the fields and traction calls with unchanged token fingerprints. Affected axes were reviewed again before publication.

### Multiplayer levitation cost

Both MP variants sample vertical speed when spending Levitation, divide the positive ascent tier by rank and spend nothing on descent. A released jump stops extension without imposing a new velocity cap. Remaining restrictions are tracked separately. In 85f5846 and d71d53e bg_saber.c BG_ForcePowerDrain replaces even explicit nonzero costs. For rank three the front launch and rebound release each cost six at 420 and 336 units/s. The periodic drain is a separate deadline. The prior 5 and 10 observed on 6b7c9a14c do not establish parity. No change to stored-charge ForceJump.

### Academy wall contact

Both Academy variants test the same wall slope, alignment, approach, release timer and crest clearance. SP probes 16 units and MP probes eight. Native movement still owns trace contents and response. PM_AdjustAngleForWallJump keeps contact above 100 ms remaining. At 100 ms release begins. PM_AdjustAngleForWallRunUp accepts a ledge past half the wall probe only when the downward trace has clear starting space and a walkable normal above 0.7. Existing native assertions now exercise the shared predicates. The earlier SP implementation is e74c14aae and the MP caller is 6b7c9a14c.

### Attached motion

Academy PMF_STUCK_TO_WALL suppresses both gravity and projection in AirMove and SlideMove. SP samples wall_direction and MP the validated rebound interval. Each uses its own release deadline. Interrupted SP orders clear the held pose before physics. In e74c14aae and 2e4d86aaa the lateral pull was followed by ordinary air gravity. The 6b7c9a14c Yavin1b probe recorded −12.8 vertical velocity against an upright wall during an apparent hold. The fixture now checks zero on the first attached sample independently of animation and distinguishes the positive velocity after losing contact. An initial SP grab traces 16 units against solids. Attached movement uses the player mask for 128 units. Existing rebound clips are eligible when a new jump is pressed, under the rank, height and energy gates.

### Saber movement clip sets

The four movement paths share 50 Outcast spins. The Academy branches recognize 39 more clips. Six leaping transitions count as spins but only the campaign speed decision exempts them. PM_SpinningSaberAnim and BG_SpinningSaberAnim were compared by clip identity in 85f5846 and d71d53e. The verified Academy and campaign sets agree with OpenJK. Keep the movement classifier independent of the contact sweep and preserve the restrictions previously distributed across f10838cc7 and 753a9b495.

### Campaign saber speed

Both SP titles sample attack, live leg spin and backward input before forced saber commands. Academy truncates Rage recovery before its equipped hilt modifiers. MP keeps its independent predicted speed path. The two ClientThink_real callers calculate ClientAlterSpeed before G_CheckClampUcmd. JKX passes the limit from Think through EvaluateControls to AdjustSpeed. Weapon changes no longer hide a spin. SaberSweepTest covers unarmed spinning, backward Soulcal and recovery truncation. Source and fixture scope only.

### Roll commands and recovery

Both campaigns test the crouched hull after movement, then force cardinal motion with neutral upmove on the next command. Academy uses the live staff kata window and separate torso and leg clocks for get-up rolls. Both MP paths now use the corresponding special-attack clip set. PM_TryRoll and PM_CrashLand use an airborne interval above 500 ms for a landing roll. PM_SetAnimFinal shortens the normal-rate hold by 1 ms. The two Academy modes share the open 250–700 ms Soulcal interval. Only accepted paths clear the active swing. OpenJK's no_rolls check stays in place. The PM_CheckRollGetup direction gate preserves diagonal precedence at zero levitation. PM_CmdForRoll handles all eight get-up clips and the timed dual-versus-staff loss. The special attack tests cover 11 Outcast clips, 49 Academy MP clips and 68 Academy SP clips. The follow-on roll stab belongs to weapon arbitration. Source comparison pending live checks.

### Academy lateral saber input

Academy SP requires a genuine jump in the first 50 ms or a grounded command. MP checks lateral attack, upward speed, height, available Force and the equipped style. The normal MP aerial uses the legs and staff butterflies use a timed second lift. Raven d71d53e G_TryingCartwheel accepted 250 ms. OpenJK 260c59c2 narrows that to 50 ms and retains PMF_JUMPING. A walk off a ledge must fail. Grounded staff reserves the lateral attack before a normal jump at rank three. The codemp PM_SaberAttackForMovement path uses the 70-unit ground gate and spends ten points. The existing five-bit jump field admits Academy IDs 30 and 31 while Outcast keeps its old range. Scope covers default controls and currently equipped styles. The optional Force-focus input scheme, separate hilt override fields and combo arbitration remain equipment and input dependencies. Live probes pending.

### Third movement batch

Release a536a5126 matched the staged DLL SHA-256 `9AC9B084F0D78D62B9D50127B562ABD8B50057F5AB08458F7542EFED4FA0C390` built before commit. Four native fixtures passed. Pit sampled 31.4, 95.0, 189.5 and 380.3 units for ranks zero through three and passed flip restore. Yavin1b passed 15 of 17 cases including zero vertical drift while attached, mid-rebound restore, running and landing rolls. The profile carried a staff into the two single-hilt probes, producing left and right butterflies. Separate explicit equipment checks are required.

Two initial MP client loads timed out before the start marker. On retry the Academy server and owner agreed on 71 front-run and 95 samples for each side rebound. Both staff directions reached all three views with 190 lateral and 250 left or 350 right vertical speed. Single left and dual right launches spent 10 and reached the correct velocity, but the owner lost the recovery deadline on replay and copied the legs to the torso. Frame 1349 lost the 21668 ms deadline after a 21568 ms launch. Those cases failed.

### Academy aerial recovery replay

LaunchSaberAttack reapplies the 100 ms delay on the original command, retaining a longer existing delay. The legs-only aerial has no held saber move to suppress another cut. The single and dual MP probes now check every held trigger and reject premature cuts. The staff still owns both channels. No wire fields changed.

### Jump interruption and wall energy

SP rejects jump during knockdown and live recovery. Both MP command paths sample flip state once per replay frame and life. Direct flips skip directional replacement but retain the high-rank velocity choice. Raven and OpenJK exempt SP levitation from the ordinary availability check and clamp the debit at zero. Explicit rebound and long-leap minimums still apply. Academy distinguishes ground kicks, hilt strikes and recovery clips and gates acrobatics during Rage recovery. MP uses the clip identity, not a phase percentage. Academy aerial kicks still require their attack producer. Scripted push and controlled non-player views need separate integration. The live fixture now explicitly selects each hilt.

### MP base speed and landing stance

Both MP paths take the integral base speed from replicated server settings. Outcast resets the next Speed ramp using the sum of absolute horizontal components. On touchdown both titles cancel older shots, keep same-tick shots and select the ranged weapon ready pose. JK2MP PM_WalkMove evaluates its 200-unit threshold before swimming or jumping. A velocity of (-120, -120, 0) retains the ramp. JK3MP does not use this reset. The server-only 317 speed probe checks client replay. The third jump fires during descent. PM_CrashLand restores WeaponReadyAnim before PM_Weapon, superseding the earlier idle-pistol expectation. The native Q4 server-info channel carries the setting.

### Use timing and campaign lean

SP spends the 250 ms Use timer even on a miss. MP uses a strict server deadline 100 ms after each attempt. Outcast consumes Use before motion and Academy after motion. Both campaigns trace a four-unit lean step up to 32. Academy keeps a stationary offset with Use and checks a third-person dodge against held poses and usable targets. Outcast eases back when lateral input ends. The campaign spawn latch waits for the first living command with primary attack released. Full restore and MP do not arm it. Existing Q4 activation routes remain responsible for supported targets. The native input probe adds Use behind its existing cheat gate. Siege dispensers, class-specific targets and jetpack activation remain dependencies.

### Four variant landing and use qualification

The staged and linked game DLLs matched SHA-256 B4FE55B4930E2AFDFD97D8934B64521F47146D05B901E9F91260D0B064A0478E at 6af9b27f5. Four native fixtures passed. Both campaigns suppressed Use during lean and resumed held switch activation at 256 ms intervals. Both MP servers repeated Use at 112 ms without duplicate client activation. In --landing the server and owner agreed on all six contacts, a 31.62 unit hop and two 121.96 unit Outcast or 140.35 unit Academy jumps. Both resumed normal legs at +144 ms with an independent pistol torso. A 16 ms input could miss a frame, 48 ms could exceed the short-hop threshold, and the longer Academy descent needed a later shot. Only test inputs and sample times changed.

Ten explicit equipment probes on Yavin1b passed including both single aerials, both staff butterflies and a wall run exhausting three remaining points. Academy MP single left and dual right now agree across authority, owner and observer without an extra cut. These checks cover selected commands and poses, not complete saber combat.

### Flight dispatch and native launch pads

Both SP titles use air steering and traced push-off in zero gravity. MP flight serves spectators and Grip victims. Academy distinguishes pure vertical input, boost and the server spectator lock. The lifted body keeps its collision and cannot steer. Native spectator cameras retain their eye-centred hull. The SP pad callback replaces Force ascent and tracks the new departure until impact. Converting retail push entities remains a separate world dependency. Flight dispatch remains partial for the SP X-wing cheat and unsupported flight actors. Academy MP real clients return FLY_NONE in PM_SetSpecialMoveValues. The other branches require a non-player MP vehicle or flying NPC, which the arena converter and player-only prediction do not supply.

Both pinned PM_FlyMove implementations refresh jumpZStart on every ordinary zero-gravity command. Both retain this at OpenJK 260c59c2. The campaign path records world Z in that branch because projecting onto a zero gravity normal loses the height. Zero still denotes an untracked departure. The normal gravity path keeps its existing projection. SP possessed droid jump vetoes and double-tap jet flight require the missing viewEntity possession mechanism. Neither a signed gravity inversion nor a controllable fighter exists in the player solver.

### Ramp takeoff and initial wall probes

All four PM_CheckJump paths assign vertical launch speed. The MP branches now use the same projection as the campaigns in 45a5adec1, preserving lateral motion. Outcast MP probes player solids. Academy MP probes solids and checks the inclusive 0 to 0.4 normal Z range on the initial run, before spending energy. Flips do not require that slope. JK2MP bg_pmove.c lines 987 and 1268 and Academy d71d53e lines 2110 through 2157 and 2621 define those decisions. The sustained run trace is unchanged. MP Rage level allocation in 443ba3550 cannot supply an active or recovering Rage timer. Private duel setup, Outcast walker state, Academy class and vehicle multipliers, throws and Dodge timing still need action producers. Normal player jumps cannot exercise charged forceJumpFlip because both BG_CycleForce paths exclude Levitation.

### Weapon gait and stationary turns

PM_Footsteps selects by weapon, direction, stance and active blades. Both Academy modes and campaign Jedi share style clips, with MP one-blade and Speed decisions before the converted clip fallback. MP locomotion scales legs independently of the torso. Keep the OpenJK g_fixRunWalkAnims default for non-saber weapons. Outcast MP runs with RUN1. Academy MP selects RUN2 with one blade and RUN1 for staff Speed. Both SP actors may overlay a stationary turn on the pelvis subtree when cg_turnAnims is enabled. Academy jetpack infantry select direction once per jump and preserve Force landing poses. The MP player path still lacks a jetpack item, fuel timer and PM_JETPACK producer. Source and compile evidence only until batch qualification.

### NPC shoves and fatal falls

SP predicts fatal NPC falls before native displacement. A threatened Academy rocketeer may recover instead. Both SP consumers project a pending shove into actor-relative axes before movement and consume the first command beyond expiry before clearing it. The old HeadsIntoFatalFall from 7636a7e78 tested falling volumes only. PM_GroundTraceMissed also predicts architecture and unsupported pits. Respect jump pads, protected jumps, Desann, and Academy jet recovery before committing. Native AI physics drives the remaining descent. Only the legs switch to FALLDEATH1, with DEATH1 if the rig lacks this clip. The existing falling voice binding remains actor dependent. In Academy SP, NPC_reactions.cpp contains a commented pushVec write, so only the consumer is shared. In Academy MP, NPC_move.c calls NAVNEW_AvoidCollision and g_navnew.c can shove after avoidance fails. The non-player navigator is absent from current MP maps. Its slot-zero exception would still allow other human slots, which require an authoritative command producer. Client bots use a separate usercmd path.

### Live gait batch at a6e0ba6a6

The linked and staged game modules matched SHA-256 50BC2733366CAE21417F69B8CECF929F11D4B98F90521E91F67A8BF5C258FB8D. All four native fixtures passed. Fresh diagnostics on Actor.cpp and Anim_Blend.cpp showed no errors. Anim.h alone reached the error limit without the normal Game_local.h include context. Both SP gait suites passed, including three Outcast attack speeds and dual and staff Academy locomotion. Both Outcast MP clients retained poses and the owner emitted four RUN1 contacts. Academy MP retained the dual run but the owner's footstep assertion failed. Its separate wall check agreed at frame 589, with 86 energy.

The rocket officer entered caution at 16256 until 21782. The original fixture removed him at 21200, before the final 500 ms acquisition window. Give both troopers 16 seconds as in e9256cb07 for the ground case, retaining every hit and posture assertion.

### Player and thrown object impacts

On-foot campaign slide contacts and the Academy server test speed and airborne time before breakable impact. Outcast MP instead runs DoImpact on the outbound physical hilt after its existing radius test. Only authority deals damage. Keep slide continuation when the struck brush breaks. Native map conversion retains material and flags for new breakables. Outcast uses bit 4, Academy uses bit 8 and MP considers low-health brushes. At 85f5846, w_saber.c checks radius before G_RunObject. A blocked or sliced saber cannot crush the target again. The hilt has mass ten, attributes damage to itself and respects the player-zero threshold. Academy g_object.c exempts the saber. Outcast stationary sentries and ordinary explosive launches fall below the magnitude threshold. Exceptional redirected and bounced trajectories lack the original trDelta in native projectile contacts. Vehicle-specific impacts remain separate from player sliding. [V2](jkx-vehicle-source-inventory.md#v2-vehicle-hulls-and-impacts) shares fragile brush classification between ClientImpact and Academy campaign mounts. Player thresholds and slide continuation are unchanged.

### Continuous movement across a model change

At 71a04a0d5 the linked and staged game DLLs matched SHA-256 7C647F025564CF7E71FB37E4C8D1F3E909F78BC7DBE3A7D3F926D22ADE4484AD. All four native fixtures passed. The Academy rocket officer chose BOTH_FORCEJUMPLEFT1, made six hover decisions and reduced target health from 500 to 260. The ground trooper fired two guided rockets and reached 380.

The first Academy two-client run missed the entire 1000 ms window between owner samples at 42080 and 43088. A hitch that ends on standing cannot legitimately replay the old clip. Begin timing after two moving samples and assert unique post-switch contacts on server and owner independently. In the rerun both recorded the same five RUN_DUAL contacts on FFA2. Outcast produced ten RUN1 contacts on authority and five on the loading client. Both continued cleanly after the load, with no attempt to replay discarded cycles. The earlier multiplayer batch passed both landing probes, both kick decisions and the Academy wall run.

### Standing slopes and replay

Both campaign titles select standing stances using the equipped ankle bindings. Academy MP additionally walks back down the slope pose levels and suppresses velocity on accepted returns. A local life and frame sample preserves this decision through replay, with no wire fields. Academy MP d71d53e bg_pmove.c 4959 through 5016 and 5134 through 5155 keep coasting poses above the five-unit threshold. Stationary disruptor legs use TORSO_WEAPONREADY4 in both MP games. Academy swimmers change at 60 horizontal units per second. Outcast requires BOTH_SWIM1, absent from the staged library. Preserve its existing fallback. The last airborne MP reruns confirmed the Outcast hilt state sequence 1, 2, 0 on both peers. They did not exercise a physical crush hit.

Academy SP TorsoAgainstWindTest at bg_panimate.cpp 4498 through 4527 needs an outdoor gust over 1000, facing dot over 0.65, an eligible actor and an exception for t2_wedge. OpenJK retains those gates. Jaden has BOTH_WIND starting at 20973. Missing world weather sources, CS_WORLD_FX zones and the R_IsOutside cache block the pose and its related acceleration branch. Vegetation wind and AddWindImpulse have no gameplay exposure query.

The character inventory fixture passed against the installed game. It now checks 30 Outcast and 60 Academy slope bindings per respective library and verifies their animation files. This is binding evidence only.

### Depth transitions and hazard loops

Depth transitions are evaluated once, with separate surface and head cues. Campaign ladders suppress feedback and Academy MP also tests the entry speed for a splash. The MP server selects one loop per player, preferring Academy interactions to hazard damage. PM_WaterEvents can emit both clearance and exit on a single depth change. Native bubbles and air supply remain separate. The authority broadcasts changes on the ambient channel and clears it on spectator entry, noclip or reset. Late joins during an active loop remain unverified. Academy Siege does not yet publish the hack, healing or supply deadlines. Decision fixtures cover the priority order independently of those producers.

### Stride contacts and dry Academy landings

PM_Footsteps advances an eight-bit contact cycle separately from Q4 view bob. SP treats input stops, ladders, knee height and quiet alerts separately. MP water sounds use the crossing during movement, dry contacts remain animation events. PM_CrashLandEffect runs before the fall decision. At 300 units per second in either vertical direction, dry Academy contacts request an effect for dirt, sand, gravel, mud or snow. Native conversion keeps the step category on the collision material. Existing cooked generic contacts cannot distinguish mixed categories. Sand Creature vibration detection needs a separate ground-only listener. The fixtures check cycle crossing, vertical threshold, surface classification and water exclusion.

### Dedicated server hazard changes

idEntity::StartSoundShader sends EVENT_STARTSOUNDSHADER before checking local playback. The authority records the broadcast even on a silent dedicated server so an unchanged hazard cannot restart every frame and leaving sends a stop. ClientSoundChange rejects replay, holds an unchanged cue and orders stop before replacement. The six assertions cover both MP variants through this shared selector. Joining during a loop remains dependent on native event delivery.

### Campaign landing cue and local event order

The SP movement owner resolves landing severity, alert radius, view drop and sound before stride. The active weapon consumes the command through the native trigger path. Neither SP ClientEvents applies fall damage a second time. In both g_active.cpp releases, ClientEvents comments out its fall cases. PM_Weapon has at most one ordinary primary or alternate shot per command. Think and UpdateWeapon provide direct delivery. Saber traces and vehicle weapon events have separate owners. CrashLandSP uses the tracked drop or depth-adjusted entry speed, the pad override, roll reduction and then Academy waist-depth damping. SURF_NODAMAGE retains sound. Short drops and the spawn grace period preserve stride. Camera displacement and NPC alerts vary by severity. Boundary assertions include pad, crouch, roll, depth, rank and no-damage contacts.

### Restricted takeoff and Force ascent poses

All four PM_WalkMove paths try jumping after PM_CheckDuck has retained a short hull under insufficient standing clearance. Free movement admits that jump without enlarging the hull. Forced crouch and VR crouch keep native restrictions. The SP selector leaves existing flips and Academy timed air kicks in control. Academy MP reserves zero in Raven coordinates on ordinary and forward wall takeoffs. Both MP games can change an expired directional jump into its FORCELAND animation while still ascending. Capture the second hold once, retain the original command identity, and release it on a competing pose or touchdown. These changes do not add snapshot fields.

### P3 through P5 remaining inputs

The December 19 review compares the original SP and MP command paths, OpenJK and the unified JKX game. The following 14 applicable outcomes remain partial or missing. A missing input is a reason to retain the gap. It gives no implementation credit. The reviewed dependencies are grouped by consumer.

| Consumer | Variant | Missing input and boundary |
|---|---|---|
| `player.speed-modifiers` | JK2MP | Replicated g_speed and Force Speed execute. MP Rage activation and recovery deadlines, private-duel startup and usingATST are absent. Force allocation alone cannot drive those modifiers. |
| `player.speed-modifiers` | JK3MP | Replicated g_speed executes. MP Rage and recovery, private-duel startup, Siege class speed, dragging via bodyGrabIndex and non-player navigation are missing. Neither saber choice nor team membership supplies these timers. |
| `player.push-command` | JK3MP | NAVNEW_PushBlocker excludes slot zero in d71d53e8 and excludes all real clients in OpenJK. No NPC navigator writes pushVec to a nonzero client slot. Bot user commands do not provide this source. |
| `player.force-jump` | JK2SP, JK3SP | A blocked stand can retain a short hull on takeoff. SP rejects a second flip on ascent. At rank two or higher a directional jump pose can still be selected above 150 units per second. Academy preserves timed air kicks. NPC class vetoes on a possessed actor require a viewEntity control handoff, which the SP player command path lacks. |
| `player.force-jump` | JK2MP | PM_CheckJump and ascent admission run. METROID_JUMP excludes an ordinary button charge. The non-instant bot path needs forceJumpChargeTime and a charged levitation request before forceJumpFlip can be set. No equivalent charge input is produced by JKX arena bots. |
| `player.force-jump` | JK3MP | PM_CheckJump and height admission use the Academy zero marker. Late alt-kick and expired kick conversion require PM_CheckAltKickAttack and active air-kick state. Charged levitation, pre/post thrown, Siege class limits, Ysalamiri and mounted states lack their MP producers. |
| `player.flight-dispatch` | JK2SP | Native flying droids use MOVETYPE_FLY. The fly_xwing cheat dispatch requires G_PilotXWing and a controlled vehicleModel. No Outcast fighter controller exists. |
| `player.flight-dispatch` | JK3SP | Ground mounts, hover, flying droids and rocket pilot control exist. VH_FIGHTER, autonomous Remote and possession of flying NPCs require those vehicle, actor and control owners. The commented ICARUS MT_FLYSWIM setter cannot supply them. |
| `player.flight-dispatch` | JK3MP | PM_SetSpecialMoveValues returns FLY_NONE immediately for clients. Non-player EF2_FLYING and fighter or hover solvers have no networked vehicle or MP NPC controller. |
| `player.collision-impact` | JK2MP | The outbound hilt uses the shared contact path. DoImpact reads the current flight segment trDelta at contact. G_BounceObject replaces it for the next segment. Native contacts do not preserve that segment base velocity for every bounce or redirect. |
| `player.hazard-loop` | JK3MP | Dedicated frying loops and cue priority are implemented. The timed-use writer in g_trigger.c and HI_HEALTHDISP and HI_AMMODISP consumers in g_utils.c have no Siege interaction owner to publish the three priority timers. |
| `player.jetpack-pose` | JK3MP | PmoveSingle selects side-first thrust clips only after jetPackOn sets PM_JETPACK. No MP jetpack activation, fuel, toggle lock or predicted thrust exists. Neither SP rocket troopers nor spectator flight own this state. |
| `player.wind-pose` | JK3SP | TorsoAgainstWindTest requires outdoor exposure and a gameplay gust above 1000, facing dot above 0.65 and a map exception. The retail BOTH_WIND clip alone does not supply WE_IsOutside or weather zones. Renderer vegetation wind is unrelated. |

Sources for follow-up include the two ai_main.c charge paths and w_force.c METROID_JUMP guards, Academy g_navnew.c NAVNEW_PushBlocker, g_active.c G_SetClientSound, PM_SetSpecialMoveValues and bg_panimate.cpp TorsoAgainstWindTest. The SDK's body contact, controller and animation channels execute the requests. Renderer wind, spectator movement and instantaneous player velocities do not have the state those retail decisions consume.

### P3 through P5 integrated checks

Release build at `de385948f`, LLVM 23.1.7. SHA-256 `3A37B0B715CF29D37EEBFC71EAB7FB581AAEB1C004A33F4D185437024A17FEFF` matches the linked DLL under builddir/content/jkx, its published name and .install/jkx/game_x64.dll. All four native fixtures passed. The staged character audit covered 114 roles and all six Jaden families. The Outcast step audit checked 14 authored SP sets and the separate MP contact thresholds. The run used isolated profiles, muted Vulkan windows and dedicated loopback for MP.

- The Yavin1b low ceiling held the short hull. The legs crouched independently before a full-body jump pose accompanied a ceiling-limited rise of 9.4 units at 100 energy. A separate jump reached 96.2 units, spent 10 and ended in a landing roll. The pad, running roll and blocked stand cases passed. With cg_footsteps zero, the temporary water volumes emitted enter, submerge and two exit sounds. Level three added four run, three walk and two wading samples on the same 0 → 1 → 3 → 0 transitions.
- Kejim ascent at 90 and 180 degrees applied 1.42 and 1.28 units respectively for the maximum eight-unit terrain correction. Outcast saber attacks capped forward run at 250, 212 and 175. Academy dual and staff used their own running clips and 212 during attacks.
- MP scopes passed for both titles. In the first Academy landing run, a 32 ms input spanned three commands and rose 67.30 units. The shallow-hop fixture now requests one tick. Both authorities and owners measured 31.62 units, followed by two 121.96-unit Outcast or 140.35-unit Academy jumps. Both returned to standing after the 130 ms hold, including a pistol shot on descent.
- Two-client Outcast model replacement produced five matching contacts. On Academy FFA2, the owner skipped from 40624 to 40896 during the model load. It recovered the first 40656 contact 240 ms late and matched the five subsequent contacts. Six distinct contacts on each side, no duplicates. Academy dual jump spent 25, with two launches at 250. These runs do not establish synchronized audio during cold loads.
- All 27 Pit cases and 34 standard Academy cases passed. High and early Pit shelves put the right foot over support and the left over the drop. Both reached LEGS_S1_RUP5, then BOTH_STAND1 after stepping onto flat support. Academy sampled 31.4, 95.0, 189.2 and 378.8 units of rise at ranks zero through three. All six Jaden bodies completed their right flip. A reload preserved the active rebound deadline and energy.
- Both campaigns produced five switch activations 256 ms apart. The rocket officer reached Z1122 in a run with 97 airborne samples above Z920. Its five height decisions include descent, so the fixture measures lift during combat rather than demanding a high endpoint. The officer reduced health from 500 to 264 and the grounded trooper from 500 to 260.
- The two MP roll fixtures returned 1020 ms on server, owner and observer. The Outcast contact produced a kick and the Academy contact an ordinary jump. Academy front wall and left rebound matched across authority and owner. Outcast right and Academy left wall runs and dismounts matched through 1031 and 857 replayed samples respectively. The dedicated hazard selector has native decision coverage only. No live Siege dispenser, weather reaction, projectile crush or soft-terrain mark is claimed.

### Academy MP run and walk selection

`player.mp-runwalk-fix.mp.1` · Raven d71d53e lets a stored saber style influence gun locomotion in PM_Footsteps. OpenJK 14cea1563 separates forward melee walking and 1e8a7998c adds the synchronized correction. The switch is absent in both SP variants and Outcast MP.

[BodyLegClip](../../src/game/jkx/gamesys/PlayerAnimation.inl "idPlayer::BodyLegClip") uses [UseSaberGaitJK3MP](../../src/game/jkx/movement/Gait.h "UseSaberGaitJK3MP") for Academy MP only. Native network cvars deliver g_fixRunWalkAnims at join and on edits. The default retains the previous equipped-saber check. Legacy mode also admits a gun with stored active blade state. The shared stride, touchdown and saber gait consumers keep their existing direction and clip availability checks. No snapshot or save fields change.

Release compilation passed. Four directional fixed and legacy cases and an FFA2 owner and observer check are queued for P8.

### Campaign command order

`player.command-sequence.sp.review1` · In both pinned Pmove implementations (Outcast 85f5846 and Academy d71d53e), the lean, saber and optics filters precede the respawn check. PM_Weapon runs before PM_Use. Both ClientThink_real callers process firing events before Use. OpenJK retains that sequence.

[Think](../../src/game/Player.cpp "idPlayer::Think") now evaluates the filtered primary command. [UpdateWeapon](../../src/game/Player.cpp "idPlayer::UpdateWeapon") calls [CampaignUse](../../src/game/Player.cpp "idPlayer::CampaignUse") after combat even without an equipped weapon. A focused Q4 GUI or interactive entity can itself consume attack, so explicit Use takes priority there. Multiplayer retains its own command replay. This row concerns the human campaign input path. Vehicle commands and controlled NPC producers retain their separate dependencies.

Release compilation passed. Pending P8 checks cover held primary, lean cancellation and repeated Use on both campaigns.

### Player gaze and recovery

Raven 85f5846 and d71d53e SP g_active.cpp choose an enemy before a usable item. [UpdatePlayerLookEnemy](../../src/game/jkx/weapon/WeaponSaber.cpp "UpdatePlayerLookEnemy") keeps the item spawn reference separate from combat focus. [FindLookItem](../../src/game/jkx/sp/Look.inl "FindLookItem") checks eligibility, view direction, distance, key priority, PVS and visibility. Academy excludes recent corpses while blocking and checks Rage and occupied saber slots. A forced target clears stale item focus. [PlayerLookAngles](../../src/game/jkx/sp/Look.inl "PlayerLookAngles") drives cervical and cranial joints with a one-second release and blends the chest after aim correction. Scripted interest points and non-actor turret targets need separate producers.

In MP, Outcast w_saber.c and cg_players.c use upper lumbar for torso clips. The native converter now rebinds Kyle and bot meshes at that joint. Academy retains lower lumbar. [AdjustBodyAngles](../../src/game/Player.cpp "idPlayer::AdjustBodyAngles") routes MP into [ApplyBodyPoseMP](../../src/game/jkx/mp/Pose.inl "jkxMultiplayerPlayer::ApplyBodyPoseMP"). Outcast dedicated aim uses full pitch, client swing uses a reduced pitch, and velocity lean follows world X. Academy distributes the corrected turn across the spine and clamps neck motion after smoothing. Raven and OpenJK server code copy origin into the empty look vector. JKX follows the client neutral yaw because the Q4 animator also supplies the rendered pose. Only Academy sends an enemy reference, bound to both player lives and spawn identity, including late join. MP NPC poses require an NPC producer. Exact server bolt timing remains open.

Academy MP w_force.c G_SpecialRollGetup and WP_ForcePowersUpdate test axial input before vertical recovery. [AdjustClientSpeed](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::AdjustClientSpeed") reads the original command before movement filtering. A held upmove recovers for 500 ms without lift. Without input the fallback waits strictly beyond four seconds. The MP roll reuses the SP command windows and the existing legs-only bit for these otherwise full-body ordinals. Outcast retains its rank and impulse rules.

Release compilation passed. P8 will check the native combat policy, item selection, gait, remote pose channels and recovery. No new live credit yet.

### Academy held actors and recovery

Academy SP d71d53e g_svcmds.cpp G_GrabEntity, G_ReleaseEntity and Svcmd_Grab_f maintain a pair by target name. [Grab_f](../../src/game/jkx/jk3sp/Grab.inl "Grab_f") stores reciprocal spawn generations and excludes the holder from collision. ClientAlterSpeed applies 30% before backward and recovery modifiers. [BodyDragUpdate](../../src/game/jkx/jk3sp/Grab.inl "BodyDragUpdate") uses the native AF forearm, pulls beyond 12 units and releases beyond 64. Native constraints and AF activation replace Ghoul2 bone kicks and joint unlocking. Saved dictionaries carry the references. No new save fields.

The SP BG_IK_MoveLimb call through PM_IKUpdate is disabled in Raven bg_pangles.cpp and OpenJK for ragdoll support. MP g_cmds.c places the sole paired hand and throw writers behind the non-final build guard. OpenJK removed those debug commands. Neither living arm path earns implementation credit. Academy's optional MP broken-arm combat state is a separate dependency.

At P7 creature capture remained blocked. See [N15](#n15-monster-capture) for the new owners. SP AI_Rancor.cpp and AI_Wampa.cpp create the hold before g_active.cpp can attach the player to a hand or gut, restrict input and release on death. MP NPC_AI_Rancor.c supplies the monster flag and look target consumed in g_active.c and cg_players.c. JKX lacks these captor profiles, rigs and combat producers. A gaze event cannot substitute for a captor.

For playable knockdowns, PM_AdjustAnglesForKnockdown in both Academy SP sources suppresses actions while permitting turn during roll and Force recovery. [UpdateParryFall](../../src/game/jkx/weapon/WeaponSaber.cpp "UpdateParryFall") preserves paired and cinematic owners before applying those gates. Ordinary recoveries lock facing. Special release thresholds are 300 and 550 ms. Native boundary and carry-speed checks passed. Live mid-grab restoration remains unverified.

### Player spawn and late admission

ClientUserinfoChanged in 85f5846 and d71d53e resets an invalid handicap to 100. OpenJK later clamps the low end to one. [CampaignUserInfo](../../src/game/Player.cpp "CampaignUserInfo") preserves Raven's range and uses a non-archived SP setting independent of Q4's MP damage multiplier. [RestorePersistantInfo](../../src/game/Player.cpp "idPlayer::RestorePersistantInfo") respects carried health on Outcast and Academy KEEP_PREV starts. Ordinary Academy starts refill health and armor. Saved inventory and the spawn dictionary restore the cap without a refill. Q4 keeps its connection and disambiguation rules. Neither campaign has an active consumer for OpenJK's later display-name cleanup.

Outcast w_saber.c and Academy w_saber.c evaluate blade samples before the subsequent animation update. Q4 owns the joint clock and uses command-time reconstruction on replay. [WriteInitialDeathPose](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::WriteInitialDeathPose") preserves the selected clip and start time for late joiners. A separate nine-byte reliable event leaves the existing snapshot unchanged. Outcast can seek its fallback once if the health snapshot arrived first. Academy's optional g_armBreakage needs cumulative limb damage and replication. Raven updates the death pose before checking dismemberment while the shared JKX sweep keeps the pre-damage hit joint. Both remain combat dependencies. No claim of identical bolt timing.

P8 checks on the linked 6DD9A0E65423 build passed both native fixtures. Pit and Yavin1b began with 17 health, with zero and 17 armor respectively. Raising the cap left current health intact, invalid settings reset to 100, and loading restored 41 health with a 63 cap. The Academy character swap preserved current health.

### P8 campaign qualification

Windows LLVM 23.1.7 Release, staged from the P6–P7 working tree committed through e606a6790. SHA-256 of both the linked and staged game module was 6DD9A0E65423D5C5CA4A363BAB1EF6245C62048C5B09749BA57D5244C51CAE11. The checks used isolated profiles, muted 720p clients and the secondary display. This is branch evidence, independent of the approved dashboard baseline.

| Fixture | Recorded result |
|---|---|
| jkx_campaign_look on Pit and Yavin1b | Key → supply after the wall hid the key → enemy → clear. Relative yaw changed from −17.85 to +21.22 to +48.35 degrees. A solid-only Q4 hull permits sight. |
| jkx_campaign_lean on Pit and Yavin1b | Both switches fired five times at 256 ms intervals. Academy held each dodge, then cleared both animation channels after interruption and release. |
| jkx_campaign_grab | Outcast ignored the command on Academy actors. Academy retained the first target on failed lookup, replaced it, restored the second reciprocal pair after save/load and released on removal. This checks living ownership, not articulated corpse motion. |
| jkx_characters --equipment | Yavin1b switched Twi'lek → human → Zabrak during saber → Bryar → saber changes. Both models and equipment resolved again after each pending switch. |
| jkx_player_gait --stairs | Kejim Post passed the 90° and 180° ascents with maximum applied corrections of 1.42 and 1.28 units. |
| jkx_mp_prediction | Before the separate blend review, two-client Academy runs with deliberately opposite client settings produced only gait 1 with the fix and gait 2 without it on authority, owner and observer. Outcast admitted three engage taunts, Academy two staff taunts, with recovery on all peers. |
| Retail MP arenas | Imperial Labs clients and server agreed on Tavion red and Morgan blue, voices and 73-joint rigs. Academy FFA2 loaded 16 rendered pickup types and passed spawn and jump checks. |

The native converter refreshed 22 animation outputs. The footstep inventory verified independent Outcast MP bindings. No campaign geometry or light grids changed.

### Pickup identity and multiplayer blending

The campaign selection query uses inv_bacta and the goggles' inv_name because idInventory::GetPersistantData and category grants preserve inventory keys and can omit classname. [CanLookAtItem](../../src/game/jkx/sp/Look.inl "CanLookAtItem") tests carried inventory without granting the item.

Raven 85f5846 CG_SetLerpFrameAnimation and Academy d71d53e cg_players.c select a 200 ms blend on either side of a flip. Other client transitions default to 150 ms in Outcast and 100 ms in Academy. [BodyBlendMP](../../src/game/jkx/mp/Animation.h "BodyBlendMP") reads both clips at channel admission. cg_animBlend controls client interpolation only. WP_SaberPositionUpdate and G_UpdateClientAnims use 150 ms on authority. Q4 listen servers use that same authoritative animator. Immediate weapon events, meditation release, admitted idle frames, death and saber locks keep their existing timing. SP retains its prior channel policy.

Both native suites passed against the final Release build. The linked and staged game DLLs have SHA-256 7C1BFBBC3586198819AF9192A3FB890E2F08AA537CC22E9A7005E216253F3E03.
Both campaign gaze probes selected the newly spawned refill, then released it and returned to neutral after all five bacta slots filled.

### Integrated player checks at 35cb38c35

The final two-client gesture probes on the 7C1BFBBC3586 build repeated the Outcast engage and Academy staff cases on server, owner and observer. Outcast reported lower lumbar on legs, upper lumbar and Motion on torso, with no autonomous enemy target. Academy reported all three on torso and tracked slot zero. In separate backward flip runs both peers selected BOTH_FLIP_BACK1 for 47 samples. Start times agreed at 15248 ms in Outcast and 9856 ms in Academy. This establishes clip admission and recovery for the exercised inputs. It does not measure continuous joint equivalence against Ghoul2. The SP health and reciprocal grab save probes passed again on this build. The register records these runs independently of baseline certification.

The final campaign probe also switched Yavin1b → Pit → Yavin1b in one process. It measured 38 health and no shields in Outcast, then 72 health and 72 shields in Academy. All six Academy families passed the model swap and restore fixture. The fresh resolver also located the grab registration in InitConsoleCommands and the MP channel table in ExportBotBody. Additional dependencies in unchanged SDK functions resolve to native templates, including Min, Max, Square, collection access and declaration registration. These add no gameplay credit.

### Outcast authoritative skeletal channels

The registered decision is application of MP player state to authoritative channels. Raven 85f5846 w_saber.c WP_SaberPositionUpdate reads the bolt at 2166 before finalUpdate at 2358. JKX [Think](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::Think") calls [UpdateHandMount](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::UpdateHandMount") before the weapon state thread, then [PresentBlade](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::PresentBlade") reads the hilt transform. The static physics setter resolves the owner's joint. Command replay uses [ReadReplayBlade](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::ReadReplayBlade"). The authority uses root, upper lumbar and Motion, including lock frames. This resolves the earlier question about sampling a newly accepted saber attack too early.

The native gait blend can contribute 1/150 of an incoming clip on the first frame. Preserve that clock. Do not shift the whole actor by a tick. The Outcast 250 ms raising guard and moving bolt lead in w_saber.c affect contact eligibility and sweep positions independently. Compare a moving draw against a stationary target in the combat campaign before changing either rule. No exact contact-coordinate equivalence is claimed.

### W8 wind pose

Academy SP d71d53e TorsoAgainstWindTest and OpenJK agree on player and controlled actor eligibility. A gust strictly over 1000 and a facing dot strictly above 0.65 request BOTH_WIND with 400 ms of torso blending. Preserve the authored t2_wedge exception, saber readiness, post-shot interval and script ownership. Release the controlled pose when control ends. Ordinary AI does not enter this path. The 10-frame, 5 fps non-looping clip is available on 55 staged humanoid bindings. Skip unsupported rigs. The earlier P3–P5 missing input is now supplied by [weather](jkx-world-source-inventory.md#w8-academy-wind-reaction).

The policy fixture checks facing and weapon boundaries. In W9 test crossing the gust boundary while walking, firing and holding a saber, including direct NPC control and release. Source and asset checks do not establish playback.

### MP zero gravity

Both original MP bg_pmove.c implementations call PM_CheckJump before air friction. CheckJump and AirMove now request PushOffMP through the same command path. Both trace eight units back and accept fraction one, adding twice 225 along view. Academy tests the up threshold on the ground only. Outcast requires it in air too. Air clears the up command without a ground jump event. Ground latches jump before AirMove. The legs hold can outlive horizontal floor contact. CrashLand skips ballistic damage at zero acceleration. Positive gravity, SP flight and separate PM_FLOAT dispatch retain their existing owners.

The combat policy fixture checks held input, the up threshold, refusal and trace endpoints. [Arena gravity](jkx-world-source-inventory.md#w8-arena-gravity) tracks the live check. Negative gravity with an inverted native hull is outside this zero-acceleration check.

### A7 jetpack pose and supply audio

Academy MP feeds the active equipment state into [JumpPose](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::JumpPose"). Lateral input wins over back and forward. Flight uses native player hull distance, gravity and air control. The pose owner stays separate from SP rocket trooper animation. Check directional changes, ground release and DEMP under server correction at A9. The equipment fixtures passed in Release. The optional saber spin variation remains outside the directional decision.

[Supply audio](../../src/game/jkx/jk3mp/Dispenser.inl "jkxMultiplayerPlayer::UpdateDispenserSoundJK3MP") feeds the existing client sound arbitration. The hacking loop still needs an MP objective to supply a timed use and cancellation. See [A7](jkx-weapon-source-inventory.md#a7-holdable-ownership-and-expiry).

### F4 movement and holds

Both SP ClientThink paths update active Force powers before Pmove. A sustained ascent first pays on the following eligible command. Releasing the button does not bypass the post-move height cap. The SP Speed correction scales physics integration, preserving the command clock. Original Outcast bg_pmove.cpp limits compensation to an unlocked player or Tavion. OpenJK expands NPC compensation. JKX retains its existing OpenJK NPC policy. Academy also compensates Rage translation once while keeping turn rate separate.

MP landing resolution uses pre-step velocity and water, crouch, roll, levitation height and the Academy knockdown and Siege thresholds. EndMove owns damage and attribution. Native CrashLand keeps camera response. F9 should compare drops with and without a Force launch, pusher attribution and zero-gravity contact.

Possessed campaign NPC vetoes require viewEntity controls. Academy mounted and thrown restrictions need those MP states. Recheck Rage recovery in F6. Private-duel startup, carrying a body and mounted speed remain under their respective mode and actor owners. See [F4](jkx-force-source-inventory.md#f4-jump-and-speed).
### F6 player restrictions

Both campaigns preserve Heal pulse deadlines on interruption. Both arenas suppress horizontal input speed while dodging. Outcast stacks Rage with Speed while Academy prioritizes Speed and gates forward wall runs during recovery. See [F6](jkx-force-source-inventory.md#f6-enhancements).

### F9 campaign power ownership

Restore the two-sided channel link after object fixup, before sampling fresh input. Academy level transfer preserves its reserve configuration. See [F9](jkx-force-source-inventory.md#f9-persistence-and-defense).

### S1 equipped saber movement

Academy SP and MP check both equipped hilts for jump, wall, cartwheel and roll restrictions while wielding the saber. The converted keys use retail spelling such as `noFlips`. Keep campaign script overrides such as `no_flips` independent. A dark second blade still supplies equipment flags and movement scale. Test paired hilt restrictions, ordinary weapon switching and the replayed post-roll speed against the original base. Outcast keeps its existing inputs. See [S1 activation](jkx-saber-source-inventory.md#s1-blade-activation-and-travel) for source and qualification status.

### S2 saber animation ownership

The grounded player resolves ready style after scripted, Force, attack and gait decisions. Outcast MP keeps standing legs on stand2 while the torso follows the committed style. Academy observes authored ready clips on the actual model and preserves its attack channel during a paired throw. See [S2 stance checks](jkx-saber-source-inventory.md#s2-stance-and-style-restrictions) for the four-variant regression queue.

### N2 arena blockers

The Academy server now passes a failed NPC bypass to the same timed projection as the Outcast campaign. The command owner checks that the original body is still on the approach, tests both sides and consumes the first command beyond expiry before clearing the vector. Arena movement uses base speed after projection. Raven d71d53e excluded only client zero in NAVNEW_PushBlocker. Maintained OpenJK excludes all player slots, including bots. JKX follows that correction. The commented-out velocity addition in NPC_reactions is not an active producer. Verify the NPC recipient and both player slots independently at N9.

### N15 monster capture

The earlier missing-owner finding is historical. [Capture](../../src/game/jkx/ai/Capture.inl) records reciprocal spawn IDs and drives the living player through native joint binding. The campaign uses the holder facing except for the Sand Creature. The server uses hand or mouth axes. [Player commands](../../src/game/Player.cpp "MonsterInputJK3") suppress ordinary input while attached. Native bind snapshots keep their wire format. N18 must compare remote pose and command replay. N19 must check interrupted releases, hanging saber contact, collision restoration, death and mid-hold save/load.

### N1 Academy arena gaze split

[Humanoid look ownership](jkx-npc-source-inventory.md#n1-humanoid-look-ownership) uses the player pose's existing asymmetric yaw clamp and 10/30/60 joint weights. ApplyBodyPoseMP retains its spine correction. NPCs use the neutral base and the existing target event. The arena replication fixture checks the split for all three infantry profiles on two clients. No player snapshot fields changed.

### G0 on-foot speed input

The two campaign paths now sample [g_speed before penalties](jkx-systems-source-inventory.md#g0-campaign-base-speed) even with no saber equipped. Multiplayer continues replaying the published speed.

### G0 difficulty and stepping

[Campaign difficulty and Academy switches](jkx-systems-source-inventory.md#g0-campaign-difficulty-and-academy-switches) documents the Master health cap, saved selection, and Academy SP and MP step eligibility. Keep NPC monster physics separate.

See [G0 arena respawn and combat settings](jkx-systems-source-inventory.md#g0-arena-respawn-and-combat-settings) for dead input delivery, duel eligibility, falls and Academy wound timing.

See [G0 campaign channel and mode settings](jkx-systems-source-inventory.md#g0-campaign-channel-and-mode-settings) for split requests, combat gates and unchanged arena paths.

Arena nickname suffixes respect byte and display bounds. Campaign identities retain local validation. See [R0 admission](jkx-network-source-inventory.md#r0-reconnect-and-retained-names).

Gait, launch and roll history now require matching instance, frame and lifetime. See [R2 arena command ownership](jkx-network-source-inventory.md#r2-arena-command-ownership).

### R2 pending input

Both arena players now reject a pending impulse or scoped charge from another native instance even before life changes. The accepted movement caps are unchanged. See [R2 replay across native instances](jkx-network-source-inventory.md#r2-replay-across-native-instances).

### R5 use ray

[Fixed-gun handoff](jkx-network-source-inventory.md#fixed-gun-handoff-results) records the gameplay eye and server aim separately from the rendered view. The extra d_predictionLog fields leave use repetition and trace order unchanged.

### R2 Use versus tracked aim

[Command angle evidence](jkx-network-source-inventory.md#r2-angled-use-regression) covers the four-way player.view-input decision. The mode-specific hull predicate cannot identify an input layout. Keep the existing SP, saber, mounted and cinematic clamps and route bit 12 through the session variant.

### V8 vehicle damage

[Pilot death](jkx-vehicle-source-inventory.md#v8-vehicle-damage) evaluates the occupied Academy SP speeder before native player death suppresses knockback. The selected runaway velocity and deadline belong to the mount. Other actors and arena deaths retain their own paths.

### V9 exceptional flight

Arena forced turns own the occupied fighter command and pilot facing. Check restored steering after the travel deadline at V10. See [vehicle evidence](jkx-vehicle-source-inventory.md#v9-exceptional-flight).

## X4 actor poses

- **Campaign clocks.** Raven 85f5846 and d71d53e8 PM_GetTimeScaleMod leave actors on simulation time during Matrix shots. The camera lifetime added after 73816182f and bdbd27ab9 supplies the missing gate, including a start at zero and extended falls. Speed compensation resumes on new animation requests after expiry. Retain Outcast's unlocked player and boss rules and Academy's wider actor set and long-leap exception. OpenJK expands the earlier Outcast policy.
- **Arena holds.** S4 (62a302064) already routes melee and staff aerial attacks through contact. Academy PM_CrashLand selects the matching Force landing for front, back, right and left from the playing legs. Take both channels only for a matching upper kick. Ground support releases the pose without clearing the combat cooldown. Check independent torso, short drops and interrupted attacks.
- **Academy arena binding.** CG_G2AnimEntModelLoad has a live counterpart. ExportArenaNPC binds the selected rig before idAI::SpawnNetworkReplica and jkxNPC::ReadFromSnapshot restores the channels. Check a Reborn entering visibility after spawn. Player rig selection remains independent.
- **Academy arena animation and look.** G_BreakArm and G_UpdateClientAnims feed the existing limb damage and death path from 2525f4f4b. Play pain and fall feedback only on the original injury. Apply pending death before cutting and evaluate that frame before reading cut joints. Frozen matches shift injury, pose and gaze clocks. Check lethal same-frame attacks and rejoin without duplicate pain. Compare active players and NPCs using the gaze and droid paths in the presentation and NPC inventories. No new player snapshot fields.

## X4 mounted poses and holds

- **Academy campaign.** PM_LockedAnim covers all five Wampa victim clips. The ALL blend from b60db7846 masked the checks on individual channels. Start the legs and synchronize the torso, keep the idle deadline at least 100 ms ahead and add 500 ms after release while NPC thinking resumes. PM_WeaponWampa reads the torso. Preserve the existing Rancor and arena poses. Native Actor export appends missing holds to humanoids with the matching library. Use convert_yavin.py capture-bindings to republish generated declarations.
- **Academy arena.** BG_InGrappleMove covers grab, miss and the two pairs. The S4 player contact path already handles reciprocal spawn identity and timing. After first submission inspect both channels. Rebase late presentation to the original grapple beat, guard against previous-life events and keep kicks separate. Still partial for NPC receivers. ExportArenaMedia must expose the victim and miss aliases on the 40 compatible profiles before ThinkJK3MP can coordinate input, damage and release. Verify a stormtrooper and rejection on an R5.
- **Bounds.** PM_CheckDuck tests a 16-unit radius standing hull on speeders and animals. Q4 bound players bypass ordinary CheckDuck. Evaluate excludes rider and mount, suppresses collision for 200 ms after the last obstruction and restores the normal hull on detach. The native clip keeps its bounds when contents are disabled. Direct bounds queries can therefore differ. The older PRETHROWN and POSTTHROWN producers were debug-only. Both titles retain native standing clearance.

## X4 actor scale and arena receivers

Academy MP only. Raven d71d53e8 `w_saber.c` G_GrabSomeMofos and the continuation of the hold accept a living ET_NPC client. OpenJK 260c59c2 retains that path. G_CanBeEnemy handles duel exclusion before team and friendly fire. The campaign Kyle pair, Wampa and Outcast paths have separate owners.

- Extend e73f17def through GrabContactMP and UpdatePairMP. Validate reciprocal actor references, animation ownership, separation and height before each damage beat. Continue pending script facing after release and keep a flying saber advancing independently. Match pause shifts both grapple clocks. A replacement animation must not receive the abandoned pair's remaining damage.
- ExportArenaMedia appends victim, miss and dead-flop aliases after the existing actor clips when compatible. Preserve the NPC pose snapshot format. Check a waiting stormtrooper for shared start time, punch release and 1300 ms knockdown. Reject incompatible rigs such as R5. Exercise the knee branch and mid-pair interruption separately.

## X4 event dispatch and animation cues

See [event ownership and source comparison](jkx-presentation-source-inventory.md#x4-event-dispatch-and-animation-cues) and [qualification](jkx-sourcemap-qualification.md#x4-event-dispatch-and-animation-cues).

- Outcast arena `DoImpact` (85f5846, g_active.c and w_saber.c) uses a mass-ten linear outbound saber. Apply zero-gravity drag only after free non-steering travel. Steering replaces the velocity after testing the old segment. Preserve fractional force on movable nondamageable contacts, integer damage and the player-zero gate. Verify 500 → 487.5 in zero gravity and unchanged speed under gravity. Academy arena does not inherit Outcast hilt damage.
- Academy arena `G_SetClientSound` consumes `isHacking` before heal, supply and fry. The missing producer was `Touch_Multi` with authored use time. Keep class, team, held use and facing gates before timed activation. Cancel on release, target loss, departure, death or a raw angle delta over ten degrees. Keep the 60-second cap and strict expiration. Shift active deadlines while paused. Existing dispenser timers and Outcast fry decisions retain their owners. See 121445e0d and e73f17def. Reconvert timed trigger scenes for the new property. Team balance and scripted activation remain separate.
- Compare `CG_TransitionPlayerState` in both arenas. Distinguish changed payloads in the same frame from exact repeats. A later button refresh can shorten the initial console pose. Native event transport and replay stay unchanged. Verify rejected predicted hops under packet loss before closing the remaining prediction work.

## X8 navigation and orders

X8.2 follows 058dd9a6e. In d71d53e8 codemp/game/g_navnew.c NAVNEW_PushBlocker only excludes client zero despite the comment protecting the player. OpenJK bbaaa481 corrects this for all player slots. JKX preserves that correction through PushBlockerAllowed and the NPC type gate. Real clients and player-command bots never acquire a shove from this path. This deliberate difference from the original release remains visible in the source comparison.

The on-foot NPC owner applies G_AddPushVecToUcmd's last projected command before clearing an expired push. ShiftNPCTimersJK3MP now shifts pushVecTime across match pauses while leaving it outside TIMER_Clear2. CheckNPCClocksJK3MP checks the positive deadline and a subsequent behavior reset. JK2SP uses the existing campaign movement clock. JK3SP has no active writer, and JK2MP has no corresponding NPC navigator. Retest a blocked follower, a pause and two real client slots on the same server.

## X8 capture and release victims

Raven d71d53e8 PM_AdjustAnglesForHeldByMonster and BG_AttachToRancor use separate campaign and arena transforms. History 60f881dea and 4211ec74b connects the reciprocal spawn identities to Q4 joint binding. Campaign uses the displaced mouth, hanging weapon restrictions and separate Rancor legs. Arena uses the raw jaw and hand tag, reconstructs the view including roll from native bind snapshots and clears it on release. Reject a replacement bind and clear reciprocal state on removal. No added wire or save fields. Check hand to mouth, pause, reload, death, respawn, disconnect, late join and AF handoff.

## X9 React and counter

Both SP releases and OpenJK check PM_GentCantJump and PM_ForceJumpingUp during remote control. Follow rank-four possession through BeginRemoteView, MouseCamera command transfer, ControlCommand and EndControl. Keep scripted exit separate. Share class vetoes, ascent and release state, without charging an NPC the player's levitation debit. Native movement still owns contact and landing.

Academy MP checks both hilts through ForceUse and BeginMove. Native mounted control bypasses on-foot movement. The debugThrow producer for pre/post throw is outside the final build. Retail vehicle-specific movement remains with its vehicle owner.

Both MP titles apply the accepted private duel countdown before BG_AdjustClientSpeed. Invitations alone leave movement enabled. Academy converts the active Siege class multiplier into integer base speed before applying movement modifiers and clears class speed with ownership. Keep predicted command replay and authority on the same base. Outcast's cheat-only usingATST mode has no ordinary arena producer. Snapshot reception retains the observer ReceiveCharge dependency from d58d1d1bc. No wire fields changed.

Check possession release, held ascent, saved control, countdown equality and a replay after Siege class replacement during grouped qualification.

## X10 flight and recovery

PM_SetSpecialMoveValues is a dispatch decision. JK2SP uses NPC fly/swim before the separate vehicleModel cheat branch. Its G_PilotXWing needs an Outcast mesh, custom gravity, AT-ST side weapon handoff and a second invocation to clear the state. The JK2SP player and converter own that dependency. JK2MP has no new dispatch. Academy SP and MP select native actor flight or the fighter and hover solvers. Real arena players return FLY_NONE before NPC handling. Check a pilot, an on-foot player and Boba in the same instance. Campaign remote possession still needs the flying Remote actor and command owner for a take-control and release check.

The local view publishes axis coefficients only for the live pilot. MouseMove and pending late look use the same sign-preserving rate. Archived settings are untouched. AllowsPresentationLook already excludes a mounted player. Check seat loss, respawn and spectator takeover against the ordinary pitch limit.

### L6 shared movement

ReportTouch calls AddTouchEnt (613e8b6cf). CheckDuck, CheckJump and
GetViewHeight use PlayerPosture (f9c73e619). The shared posture query
retains separate campaign animation and multiplayer replay inputs.
Only include paths change. The original prediction and saved posture
owners remain in place.

## XL3 Local motion

Both games ship noMotion.cfg and restoreMotion.cfg. [BobCycle](../../src/game/Player.cpp "idPlayer::BobCycle") gates the five run and bob pitch, roll and vertical contributions on the local JKX preference across all four variants. Native synced movement values, step smoothing and landing offsets stay intact. Check motion on and off during the [Setup live pass](jkx-presentation-source-inventory.md#xl3-video-options-and-language).

## XL10 integration

Academy SP now applies a validated live character draft before entering saber creation. See [XL10-19](jkx-presentation-source-inventory.md#xl10-campaign-character).

### XL311 Campaign prompts and movement decisions

JK2SP and JK3MP NAVNEW_PushBlocker compare a vector with zero. A cleared value stored in the dictionary no longer blocks another shove. Keep the OpenJK bbaaa481 player slot correction over the Academy release. AI_Move calls the navigation decision after native steering and AddPushVecToUcmd projects the movement delta. Academy SP has the consumer without the active navigation writer. Outcast MP has no corresponding writer. ShiftNPCTimersJK3MP moves an existing deadline across server pause. The native fixture checks counts 30 and 31 and the pause shift. Recheck two players and an NPC after pause in a live session. See the vehicle review for mounted orientation.

### XL320 Classic motion and shared decisions

Fighter drag uses the vehicle clock and retains water friction. Confirm late hyperspace transfer reconciliation without changing rider prediction. Both campaign character settings remain title scoped.

### XL330 Classic menus and combat

Academy captive release tests absolute victim bounds and rejects an initially overlapping hull. Verify hanging idle, attack and death poses on release.

### XL340 Creation and flight

Flight dispatch preserves the rider boundary in Academy MP. Eject during forced steering and check the last orientation until the deadline. Campaign NPC_Begin starts the knockback window for a new fighter. Check dry and submerged drag separately.

### XL370 Campaign saves and arena contacts

Academy arena player victims keep SeverLimbMP. NPCs use their own death snapshot and event gate, without changing player snapshots or campaign saves. Check early events before death and a late join with the same model on each client.

### XL380 Host controls and body queue

Record the death attachment once on the authoritative player before the normal death callback. Outcast uses flight rank and Academy also checks retrieval. Only the matching corpse sequence renders the attachment. Check a new life equipped with a different weapon.

### XL390 Video warning and flight replay

Academy MP attack takeoffs use cg_jumpSounds and one jump voice per fresh life and command. Check dual takeoffs and correction replay. Outcast keeps unconditional jump audio. Authoritative rejection of predicted cues remains separate.

### XL405 More Video and arena admission

CG_Player returns before hidden animation cues. Academy CG_PlayerAnimEventDo supplies lower-channel contacts. ServiceAnims admits Academy NPC legs and CallFrameCommands permits their two named heavy contacts on replicas. PlayerFootsteps suppresses hidden NPC presentation in both campaigns and Academy MP. Only the authority runs the AI callback. Check heavy and light steps across a network and during channel replacement.

### XL406 Driver info and script assignments

Academy arena g_ICARUScb.c Q3_SetAnimUpper and Q3_SetAnimLower admit the global animTable name before BG_SetAnim can fail. The server checks all 1,543 Raven d71d53e names without case sensitivity and resolves the canonical clip against the receiver. A recognized but unavailable clip still replaces the assigned channel task without changing its hold or broadcasting a pose. Reject names present only in a local animation bank. Keep the droid fallback and paired-task release from XL404. Other variants retain their own paths. Check the named wait, replacement and late join during a held pose.

### XL411 Server information and frame events

CG_PlayerAnimSounds and CG_PlayerAnimEvents allow exact keys or crossed keys within three frames of an endpoint. After a loop only the outgoing tail and exact arrival qualify. Converted reversed ranges run in playback order. CallFrameCommands filters only imported presentation events on campaign actors and Academy arena actors. Preserve authoritative footstep callbacks. Check channel replacement, network playback and contact depth separately. Missing Outcast samples and the Academy t1_sour cast remain separate. Arena CGAME ignores FIRE and MOVE.

### XL413 Classic favorites and actor feedback

Both campaign PM_Footsteps paths retain an active blade during ordinary throws. Academy selects reverse single, dual and staff walks and RUNBACK2. Preserve the signed library rate for explicit clips and exclude reverse-authored playback from foot-slide scaling in PM_SetAnimFinal order. Check scripted backing and a moving throw. Boot-depth and low-stance contact measurements remain open.

### XL415 Server browser and vehicle effects

Academy MP PM_SetWaterLevel probes one unit above the feet, halfway to viewheight and at viewheight. Reuse the result during the second PM_HoverTrace. Apply PM_Friction water drag, sub-unit sinking, PM_WaterMove input scaling, swim cap and gravity suppression independently from campaign buoyancy. Check shallow departures, immersion, prediction correction and knockback. Deep-water ledge jumps still require movement timer replay.

### XL416 Classic host and simulation

Academy MP PM_CheckWaterJump checks the lower obstruction and rejects any upper contents in the pinned release. OpenJK narrows the latter mask. ProcessGroundJK3MP and FinishHoverJK3MP handle launch, timed gravity, support and release. A separate hull event synchronizes the expiry on change and initial active visibility without extending snapshots. Check correction, pause, initial visibility, landing and stale reset with two clients. This does not resolve RMG or other vehicle families.

### XL417 Classic play and solo

Academy MP only. OpenJK codemp/game/NPC_spawn.c SP_NPC_Jedi extends the explicit profile path with RANDOM before MASTER and TRAINER. Following 44e1d65a4 and b990cdfbf, the converter resolves the twelve modular profiles and jkxNPCSpawner draws once before retries. Check repeated activation and remote appearance. NPC_stats.c species tint and per-hand random saber color replication remain separate presentation work for the arena actor owner. Compare jedi_zf2 on a joining peer.

### XL419 Classic demos and actor dispatch

Academy MP only. OpenJK enables CLASS_ATST pursuit that Raven left disabled. Native arena conversion selects the autonomous AT-ST rig for unflagged aliases. Bit 1 remains vehicle-owned. ThinkJK3MP dispatches idle, patrol, turn or hunt outside scripted orders, retains pursuit through sight loss and cancels chasing on command. NPC_WeaponsForTeam grants no gun. Re-export arena actors and check remote pursuit and cancellation.

### XL420 Multiplayer modes and event dispatch

Outcast and Academy MP use one per-life and command takeoff admission including Academy saber hops. Preserve immediate prediction, suppress local echoes and let each Academy listener choose cg_jumpSounds. Native EVENT_JUMP carries the spawn ID but no command time. Network prediction must distinguish loss from authoritative rejection before cancelling speculative voice. Check an impaired replay with a newer accepted jump.

Outcast G_PilotXWing uses the shipped models/map_objects/ships/x_wing.md3. Its player-owned WP_ATST_SIDE handoff, zero-gravity state and exit restoration remain actionable under player flight. Academy's YT-1300.veh names a missing models/players/YT-1300/model.glm. The vehicle converter must resolve that rig before checking turret tags. Raven d71d53e8 SP_terrain configures RMG inputs while OpenJK codemp/game/g_misc.c frees the entity. Validate the original generated terrain contact separately from supported static map collision.

### XL422 Controls and contact effects

Academy MP PM_Weapon selects BOTH_ATTACK4 for a scoped disruptor shot before the usual weapon animation. Boba_FireDecide shares the torso request with ordinary infantry and grenadiers only on actual firing. A cancelled guided attempt still has no discharge. Refresh the humanoid library before checking scoped shots, a cancelled hard guided attempt and two-client infantry WEAPON_CUE and E11_LAUNCH at 2300 plus or minus 2 with damage 10. Keep profile credit pending that existing gate.

### XL424 Arena controls and NPC playback

Both campaigns select the controlled humanoid's weapon and backward gait before applying the existing travel conversion. ControlCommand bypasses normal AI animation travel. PM_SetAnimFinal in Academy cuts the blend on reverse clips including BOTH_WALKBACK_STAFF. Match rate when a looping torso rejoins the same leg phase without changing attack channels. Still measure 64 ms contact and the previous 3.70 unit transient boot dip with jkx_npc_stride.py.

### XL425 Controls and actor effects

Academy SP and MP select DEADFLOP positioning from the sampled pose with respective face-up thresholds above 0.1 and zero. Native AF retains the current fall sample. Check newly exported modelDefs and late-join poses. Live-player broadsword simulation remains separate. SP preserves model overlay SOUNDCHAN alongside SOUND at the same sample per NPC_stats.cpp. Check trooper armor clanks and companion clips on fresh assets. The alternate BOTH_CIN_13 FIRE library still needs its cast.

### XL427 Player Setup and shared effects

Outcast CG_PlayerAnimSounds reserves the first matching cue per body pass before the probability draw. cg_reliableAnimSounds defaults to 1 and exact-only mode skips recovered cues. Academy CG_PlayerAnimEvents and both arena paths retain their existing handling. Check a skipped frame with two eligible cues. Missing shadowtrooper death and stormtrooper bodyfall samples still need voice asset review.

Academy PM_Friction shares dry drag, knockback exclusion and additive water drag across modes. Campaign hover samples retain 1, 14 and 28 units on a 32-unit chassis, the 100 ms spawn window and airborne coefficient 0.1. Compare NPC_Begin and NPC_ParseParms. Check deep water and ledge recovery against PM_WaterMove before closing SP. CG_OffsetThirdPersonView carries the final lateral offset once into the next damped frame. Check repeated same-tick aim and the next frame under joystick strafe.

### XL428 Classic Setup and arena callbacks

Academy campaign PM_WaterMove and PM_CheckWaterJump now sample a forward ledge, apply depth-dependent launch and swim acceleration, and recover on descent or support. Both variants share the half-speed limit, landing test and native step. Campaign expiry uses the saved spawn arguments. MP retains its own probes and correction. Check a deep-water turn, shallow rejection, recoil expiry, a mid-jump restore and a corrected MP command.

### XL429 Academy Profile and flight

Controlled SP flight now separates timed Academy possession from script and Outcast camera steering. Native physics still owns collision. Check pitch, water drag, gravity and release. Outcast X-wing control needs a vehicle owner for side guns, gravity and camera restoration.

### XL430 Multiplayer titles and NPC cues

Academy arena NPCs resolve animation sound events by model folder. Stormtroopers inherit the skeleton bank by include. Cultists, Reborn and Tuskens use standalone banks with the existing locomotion slots preserved. The NPC path has no player corpse queue. Missing Outcast shadowtrooper death samples and Academy hand-loss impacts still need source assets and a clip playback check.

### XL431 Academy Mods and arena feedback

PM_SetSpecialMoveValues dispatch in Academy SP now covers the active fighter, hover, flying NPC and timed possession paths reviewed in XL429. Verify possession expiry and release. Outcast G_PilotXWing still needs side gun, gravity and camera handoff by the vehicle owner.

Release build and staged game DLL SHA-256 C60029B3533E1A746B21B59F585F45E6FDD0E37EF28A69CE55A34AE8F77E69C5. Native combat policy, RBSP, Raven text, BSE, 163 interaction checks and 169 scene checks passed. Source evidence only for gameplay until grouped Vulkan qualification.

### XL432 Classic notices and impact feedback

Academy MP player_die and slide impacts retain the hull on delayed falls across seat changes, credit the immediate ram pilot and resolve recent pushers on eligible world or self deaths. Crew explosion attribution includes the deadline and pauses with the match. ET_TERRAIN remains unsupported.

Release compiled and the staged DLL matched the linked module. Native UI, combat policy and effect fixtures passed. Checked both Classic controls exports, 228 bindings, eight language tables and Academy melee declarations and graphs in the staged runtime. The broader sound check still needs the separate deployable bank. Pending grouped Vulkan checks cover acknowledgement, droid deaths, melee contact, falling poses and driver changes during delayed deaths.

### XL434 Connection and campaign effects

Both campaigns scale direct NPC input by the largest command axis. Grounded backwards running slows only in Outcast. Grounded humanoids retry standing under clearance and hand back the crouch hull on release. Academy keeps crouched idle and suppresses stalled strides after one second while physics continues. Airborne momentum and pilot ownership stay separate. Ankle drift and remote pose measurements remain open.

Release build and staged DLL digests agree. Passed 178 retained scene checks and 163 interaction checks, native RBSP, gait, seat aiming, combat policy, saber sweep, Raven text and BSE math. Pending live checks cover connection failover and cancellation, control release at low ceilings, Base tube timing and linked missiles under packet delay.

### XL435 Downloads and actor presentation

Both campaign ICARUS paths now accept computed Q3_Face holds in seconds including fractional GETs. Academy SP SET_NO_ANGLES clears five procedural joints and blocks fresh head, spine and leg offsets while preserving expression channels, IK and AF. No change to MP dispatch. SET_SKIN and runtime skin dependency discovery remain open.

Release and staged DLL match (AC7D8BF4). Passed 182 retained scene checks, 163 interaction checks, packaged UI validation, all 15 language tables, Raven text, RBSP, combat policy, BSE math and saber sweep. Pending grouped Vulkan checks for Classic package transfers, scripted gaze release during dialogue and reload, turret expiry after PVS re-entry and all three Post runner activations.

### XL438 Paint clock and world effects

Grounded Academy SP forward, reverse and crouched walks retain steering through a held BOTH_CROUCH1 and retry after clearance. The native NPC frame dispatcher avoids repeating frame zero across ticks at a stalled clock. Recheck the next cycle, boot contact and sound availability separately. Correction to XL437 follows idAI::DirectionalTurnToward in AI_Move.cpp, which already consumes face_move_direction.

Release build and staged DLL match (AB43E5D5D461). Passed 215 retained model checks, 163 input checks, saber sweep, combat policy, native RBSP, Raven text and BSE math fixtures. Live Vulkan qualification remains pending.

### XL439 Server dialogs and combat timing

Academy MP CG_PlayerAnimation applies Force Speed to leg cycles and Rage to leg and torso cycles. ThinkJK3MP now retimes saber NPCs' live in-place loops, excluding locked and mounted actors. AI snapshots transmit an effective start through the existing start and rate fields to preserve phase, with integer millisecond quantization. No change to root travel or SP. Check late PVS entry, speed transitions, 64 ms contact and boot clearance. Phase alone does not establish a planted foot.

Release build, DLL 5399707EBFB9. The 215 retained model checks, 163 input checks, arena frame audit, saber sweep, combat policy, native BSP, Raven text and BSE math fixtures passed. The wider retained session gate stops at its existing connect.rui allowlist. Live matches and visual comparison remain pending.

### XL440 Classic list controls and actor feedback

Changes in the shared MP player entry points only record or consume presentation history. The player decisions retain their existing owners, save fields and wire layout. See [the command and body checks](jkx-presentation-source-inventory.md#xl440-classic-list-controls-and-actor-feedback).

Release DLL D48A79471B46 matched the staged module. Passed 169 scrollbar checks, 215 retained model checks, combat policy, saber sweep, BSE math, BSP and Raven text fixtures. Live visual, sound and impaired-network checks remain pending.

### XL441 Feeder scrolling and Outcast flight

Outcast SP fly_xwing selects FLY_VEHICLE through the player, separate from NPC FLY_NORMAL. PilotXWingJK2SP owns entry, side-gun reserve, a generation-checked visual ship and exit. MovePlayer selects FlyMove before normal locomotion with command throttle, steering, friction and gravity below cruise. Native SlideMove retains hull collision. Camera, bank and main versus rocket requests follow the same pilot. The command cannot select Academy or MP. Check toggle, obstruction, water, weapon charge, camera, death and mid-flight reload. No fighter HUD or general vehicle parity claim. Compare 85f5846 PM_SetSpecialMoveValues, PM_FlyVehicleMove, ClientThink, G_PilotXWing and CG_Player. The JK3SP possession path remains independent.

Outcast escort and player ship use the same unit-scale converted models/map_objects/ships/x_wing.lwo. The PK3 model path already belongs to native setup. Fighter and bomber effect bindings remain scene-specific. Check escort placement and missing-model rejection.

Release DLL B2E95702DBB1 matches the staged module. Passed 177 scrollbar and 215 retained model checks, Classic arena frame checks, combat policy, saber sweep, BSE math, BSP and Raven text fixtures. Live Vulkan, network and reload checks remain pending.

### XL442 Arena settings and actor feedback

Academy SP grounded humanoids sample minor radius 16 LOS alerts every 50 ms for crouch (1 in 20), backward walk and friendly forward walk (1 in 10). Accepted running rolls submit radius 128 once. Landing and forced evasions are separate. No stride sound change. Check NPC hearing, sand creature contact and boot placement. Outcast and arena actors lack this branch.

Outcast and Academy MP LaunchSaberAttack route lunge, flip and leap through listener jump feedback. Academy adds aerial and wall launch decisions. Match jumpMoveTime to the accepted command for positive snapshot recovery. StartSpecial retains campaign playback. No wire additions. Check listener preferences, loss, replays and simultaneous attack cues. Rejected prediction and unmarked delayed hops need acceptance history.

Release DLL B5BF76CF4321 matched the staged module. Passed 177 scrollbar and 215 retained model checks, the focused Classic layout assertions, combat policy, saber sweep, BSE math, BSP, Raven text and native Academy environment curve and waterfall fixtures. The broader UI gate stops on the existing connect.rui allowlist omission before the setup checks. Live playback and impaired replay remain pending.

### CL4 shared ascent

PM_CheckJump in Outcast 85f5846 SP/MP (758/849) and Academy d71d53e8 SP/MP (1363/1996) agrees on the powered portion. [ForceAscentSpeed](../../src/game/jkx/common/movement/Ascent.h "ForceAscentSpeed") uses one height and strength table with the original operation order. History 2bec083148 and ac92948539 separates SP frame-end cap and coast from held MP prediction. At 64 units without energy the rank-one campaign ascent ends while MP can coast at 225. Preserve Academy foot correction, wall eligibility, NPC control, release and drain clocks at their callers. CL4 compared 10,752 powered samples in sixteenth-unit steps across ranks 1–3. The combat policy fixture checks depletion, release and cap boundaries. Check live takeoff, landing and replay at CL11.

### CL7 movement and replay

Both arena players use the same rejected-input state, impulse edge, ascent drain and directional jump selection (ac92948539 and 3c3ff8c649). Keep Academy's zero-height adjustment in the shared calculation. Only Outcast records a wall-flip contact. [KickFlipContact](../../src/game/jkx/jk2mp/KickFlip.h "KickFlipContact") and the resulting damage and knockdown rules stay with its producer. The four-variant veto fixture also rejects both campaigns. No player field or snapshot bit changed.
