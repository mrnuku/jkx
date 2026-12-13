# Outcast and JKX player movement and pose

## Classic Outcast multiplayer HUD

December 13 qualification. Two-client Pit MP FFA and impaired Duel rendered Classic and Stock, two scoreboard rows and scaled dials. The SP gauge fixture produced eight fresh Pit and Yavin1b captures. See [loopback evidence and open cases](jkx-mp-parity.md#loopback-evidence-december-13-2026).

The Classic scoreboard reads the native ranked and unranked lists, local highlight, ping and minutes. Team grouping uses session teams and carrier labels use native flag state. The tournament bracket and retail awards remain unqualified.

Native Q4 HUD publications feed Classic clocks, score gaps, respawn, chat, vote and frag rows. Source integration is partial. No extra snapshot fields. The Release module linked before live qualification.

Player presentation is partial. JK2MP uses the shared Outcast dials, predicted Force and style, sighted player labels, holdable icons and lock feedback. Release linked with LLVM 23.1.7. Live visibility and input still require qualification.

JK2MP dispatch now bypasses the campaign gate only for Classic presentation. The viewed multiplayer actor supplies replicated Force and style. Campaign message lights, datapad and boss state stay out of multiplayer. LLVM 23 Release module linked. Live overlay qualification pending.

Source audit. The campaign gate excludes JK2MP. Outcast health, armor, ammo ticks, stance images, seven power icons, selector strips, zoom and crosshair assets already exist. Match text, status icons and scoreboard ownership require separate MP paths. Preserve native announcements, font localization and input. Check presentation independently of weapon and Force simulation.

[JK2MP function crosswalk](jkx-jk2mp-crosswalk.md)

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

[`ForceJumpVelocity`](../../src/game/jkx/jk2mp/Movement.h#L131) selects launch and drain from the current height above takeoff, command time in milliseconds and Force rank. Q4 integrates the resulting vertical speed.

[JK2MP ascent](../../src/game/jkx/jk2mp/Movement.h) is integrated through the network player. See [runtime checks](jkx-mp-parity.md).

## JK2MP ascent replay

One local client and the dedicated server activated levitation on frame 517, reached Z 400.71 from 192.25 and spent 10 energy. The client ran 475 replay ticks. Native rank 0-3 cost and release checks and the five-test JKX suite passed. Directional acrobatics and missing MP animation bindings remain open.

## Multiplayer prediction ownership

JK2MP PM_CheckJump uses takeoff height, command time and held input. The height limits are 32/96/192/384 units. Q4 supplies ground contacts and integration. Academy PM_CheckJump has additional wall and vehicle restrictions. Verify them before sharing acrobatic decisions.

[Gameplay inventory](jkx-gameplay-inventory.md) · [SP evidence](jkx-sp-parity.md)

Source comparison against OpenJK 260c59c2. Read each row from the retail decision to the JKX owner. Runtime status is recorded separately.

| ID | Outcast SP | JKX | State and execution |
|---|---|---|---|
| P01 | [`ClientThink_real`](../../references/OpenJK/codeJK2/game/g_active.cpp#L1983) | [`idPlayer::Think`](../../src/game/Player.cpp#L13973), [`idPlayer::Move`](../../src/game/Player.cpp#L13182) | The player consumes usercmd each frame. JKX applies restrictions to moveInput while preserving usercmd for weapon and gesture decisions. Q4 owns physics integration. |
| P02 | [`PM_WalkMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1854), [`PM_AirMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1735) | [`idPhysics_Player::WalkMove`](../../src/game/physics/Physics_Player.cpp#L796), [`idPhysics_Player::AirMove`](../../src/game/physics/Physics_Player.cpp#L750) | Native equivalent. Forward and right are command axes. Physics velocity is in world units per second. Ground contacts determine movement mode. |
| P03 | [`PM_CheckJump`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L600) | [`ExtendForceJump`](../../src/game/jkx/gamesys/ForceJump.inl#L79), [`UpdateAcrobatics`](../../src/game/jkx/gamesys/ForceJump.inl#L141) | Held ascent uses rank, energy and velocity. Camera and weapon eligibility gate acrobatics. Jump pose expiry is an absolute game time in ms. |
| P04 | [`PM_TryRoll`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2370) | [`TryRoll`](../../src/game/jkx/gamesys/Roll.inl#L1) | Running crouch and landing share a 192-unit hull sweep and a 256-unit drop check. roll_direction indexes local clips. roll_until is a deadline. See the eligibility difference below. |
| P05 | [`PM_CrashLand`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2514), [`PM_GetLandingAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2293) | [`idPlayer::CrashLand`](../../src/game/Player.cpp#L10657), [`LandFromJump`](../../src/game/jkx/gamesys/ForceJump.inl#L34) | Q4 resolves support and fall damage. The landing clip follows the air direction and the interrupted pose. |
| P06 | [`PM_Footsteps`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4862) | [`idPlayer::BobCycle`](../../src/game/Player.cpp#L10869), [`idPlayer::BodyLegClip`](../../src/game/jkx/gamesys/PlayerAnimation.inl#L32), [`PlayerFootstepAlert`](../../src/game/jkx/ai/AlertEvents.cpp#L46) | Stride, leg clip and the AI hearing event have separate consumers. An animation change alone does not demonstrate audible cadence. |

## Limits and verification

Baseline Move gated rolls on ordinary zoom but did not check all three optics flags or the saber startup move. Retail also bypasses the clearance trace for a live player enemy. JKX has no direct equivalent of that selected enemy for free player movement. Keep native clearance until that relationship is defined. Test both start paths, diagonal input and ledges.

P04 correction. Both entry paths now reject a new roll during a cut, startup, special torso animation, spinning legs or an active optic. The seven starts, all cuts, ready, recovery and independent vetoes are covered by SaberSweepTest. This tests the decision, not live clip timing.

## Additional responsibility checks

These are source comparisons. An entry naming a native service identifies where execution occurs. It does not qualify every caller or asset.

| ID | Outcast | JKX or SDK | Decision and limits |
|---|---|---|---|
| PX01 | [`PM_SaberInAttack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L606) | [`idDeclModelDef::LoadAnimationLibrary`](../../src/game/anim/Anim_Blend.cpp#L3065), [`idDeclModelDef::Parse`](../../src/game/anim/Anim_Blend.cpp#L3130), [`idDeclModelDef::RebuildAnimHashes`](../../src/game/anim/Anim_Blend.cpp#L2539) | Native dependency for animation-driven decisions. The default_imperial_model inherits base_security_officer_model, then replaces its mesh. Removing parent library clips invalidates both name-to-index chains. Rebuild once after the removals, before parsing overrides or querying clips. The officer fixture exercises this load. Neither clip numbers in the source files nor saved actor fields change. |

## Additional responsibility checks

These are source comparisons. An entry naming a native service identifies where execution occurs. It does not qualify every caller or asset.

| ID | Outcast | JKX or SDK | Decision and limits |
|---|---|---|---|
| PX02 | [`G_ParseAnimationFile`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L348), [`PM_SetAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2716) | [`idMD5Anim::ConvertTimeToFrame`](../../src/game/anim/Anim.cpp#L1246), [`idAnim::LoadLibraryAnim`](../../src/game/anim/Anim_Blend.cpp#L174) | Native animation equivalent. The lazy loader supplies sourceLoopFrames. Infinite cycles with a nonnegative loop count repeat the tail, with zero meaning the whole clip. Source frame counts and playback time in milliseconds are different quantities. |
| PX03 | [`BG_G2SetBoneAngles`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L45) | [`idIK_Walk::Evaluate`](../../src/game/IK.cpp#L567), [`idIK_Walk::ClearJointMods`](../../src/game/IK.cpp#L812) | JKX enhancement. Native walk IK owns grounded leg adjustments. Clearing joint modifications must follow animation ownership changes. This is separate from view angles and collision bounds. |
| PX04 | [`G_RunMover`](../../references/OpenJK/codeJK2/game/g_mover.cpp#L557) | [`idPhysics_Monster::SetPushed`](../../src/game/physics/Physics_Monster.cpp#L1050) | A dormant monster skips physics evaluation. The translated hull must not integrate the same push again on wake. This Q4 safeguard is independent of route selection. |

## Academy comparison

Outcast [`PM_JumpForDir`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L543) and Academy [`PM_JumpForDir`](../../references/OpenJK/code/game/bg_pmove.cpp#L1007). Common for directional jump selection. Forward/back precedes strafe. Charged acrobatics require a separate comparison. Source review only.

UsesJediMovementBounds selects the common single-player hull and view conventions. Title checks use resolved mission identity for world services, actor and weapon identity for held and launched saber paths. Existing score, presentation library, security and specialized droid content remains Outcast-only. This does not qualify Academy acrobatics.

### Shared directional jump selection · 2026-12-12

Both SP versions of `PM_JumpForDir` test forward, back, right and left in that order. Both use 420/590/840 charged strength and 96/192/384 nominal height in their respective wp_saber tables. [DirectionalJumpClip](../../src/game/jkx/gamesys/Jump.h) is shared by the player and Jedi takeoff selector. AI rank still owns flip eligibility. This is a source comparison. The title diagnostic now emits mission, effective actor and model independently. Outcast-only droid and turret spawns check their resolved identity, including a mouse created by its spawner.

### Yavin dependency audit · 2026-12-12

Academy [startgame](../../references/OpenJK/code/ui/ui_main.cpp#L1066) loads yavin1. Both maps have the same player start, with separate setup runners. A spawn test alone cannot establish campaign progression. [Source evidence](jkx-sp-parity.md#academy-mission-dependencies). Runtime pending.

### Classic presentation ownership

jkxClassicHud selects Classic using CampaignTitle and cg_hudStyle. Movement bounds and individual actor overrides no longer select the interface. jkxDatapad owns campaign page selection and mission rows. Stock rendering stays in idPlayer. SP dispatch is source-reviewed. MP overlays remain deferred.

### Academy graphical HUD

DrawHUDJK3 draws signed Academy menu rectangles and four tics per gauge. The two scanline items in retail hud.menu are commented out. Force ranks and equipped saber abilities supply the Force display. Staged Yavin1b showed the mirrored frames, single-saber style, inventory selection and a controlled rank-2 Mind Trick selection. Selection audio is registered and the tests are muted. invnext, invprev and invuse use existing supported items. Stock and MP bypass this draw path.

### Academy Classic datapad

Academy SP uses the map title to select Mission, Weapons and Force. Tab opens and resumes. Horizontal input skips Outcast Inventory and the unused Moves slot. The retained UI draws localized objectives and descriptions over animated Q4 materials. Yavin1b captures verified the rescue objective, available weapons and Force powers. Outcast keeps its own four pages.

<!-- variants -->
## Decision ownership

See [ownership rules and totals](jkx-parity.md#decision-ownership). Follow each responsibility to its source and evidence. A dash indicates exclusion.

| Responsibility | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---|---|---|---|
| [player.acceleration](jkx-parity.md#playeracceleration) | Unresolved | Q4 | Unresolved | Unresolved |
| [player.air-move](jkx-parity.md#playerair-move) | Q4+JKX | Q4 | Unresolved | Unresolved |
| [player.animation-loop](jkx-parity.md#playeranimation-loop) | Q4 | Unresolved | Unresolved | Unresolved |
| [player.command-scale](jkx-parity.md#playercommand-scale) | Unresolved | Q4 | Unresolved | Unresolved |
| [player.commands](jkx-parity.md#playercommands) | Q4+JKX | Unresolved | Unresolved | Unresolved |
| [player.dead](jkx-parity.md#playerdead) | Unresolved | Q4 | Unresolved | Unresolved |
| [player.duck](jkx-parity.md#playerduck) | Unresolved | Q4 | Unresolved | Unresolved |
| [player.flight](jkx-parity.md#playerflight) | Unresolved | Q4 | Unresolved | Unresolved |
| [player.force-jump](jkx-parity.md#playerforce-jump) | JKX | JKX | Unresolved | Unresolved |
| [player.friction](jkx-parity.md#playerfriction) | Unresolved | Q4 | Unresolved | Unresolved |
| [player.get-up](jkx-parity.md#playerget-up) | Unresolved | JKX | Unresolved | Unresolved |
| [player.ground-ik](jkx-parity.md#playerground-ik) | Unresolved | Unresolved | Unresolved | Unresolved |
| [player.look](jkx-parity.md#playerlook) | Unresolved | Unresolved | Unresolved | Unresolved |
| [player.move-timers](jkx-parity.md#playermove-timers) | Unresolved | Q4 | Unresolved | Unresolved |
| [player.mover-push](jkx-parity.md#playermover-push) | Unresolved | — | Unresolved | — |
| [player.noclip](jkx-parity.md#playernoclip) | Unresolved | Q4 | Unresolved | Unresolved |
| [player.roll](jkx-parity.md#playerroll) | admit JKX, clear JKX, enemy Unresolved | Unresolved | Unresolved | Unresolved |
| [player.slide](jkx-parity.md#playerslide) | Unresolved | Q4 | Unresolved | Unresolved |
| [player.speed-modifiers](jkx-parity.md#playerspeed-modifiers) | — | JKX | — | Unresolved |
| [player.step](jkx-parity.md#playerstep) | Unresolved | Q4 | Unresolved | Unresolved |
| [player.stride](jkx-parity.md#playerstride) | cycle Q4, audio Unresolved | Unresolved | Unresolved | Unresolved |
| [player.support](jkx-parity.md#playersupport) | Unresolved | Q4 | Unresolved | Unresolved |
| [player.swim](jkx-parity.md#playerswim) | Unresolved | Q4 | Unresolved | Unresolved |
| [player.touchdown](jkx-parity.md#playertouchdown) | JKX | impact Q4, pose Unresolved | Unresolved | Unresolved |
| [player.unstick](jkx-parity.md#playerunstick) | Unresolved | Q4 | Unresolved | Unresolved |
| [player.view-input](jkx-parity.md#playerview-input) | Unresolved | Q4 | Unresolved | Unresolved |
| [player.walk-move](jkx-parity.md#playerwalk-move) | Q4 | Q4 | Unresolved | Unresolved |
| [player.wall-facing](jkx-parity.md#playerwall-facing) | Unresolved | JKX | Unresolved | Unresolved |
| [player.wall-slowfall](jkx-parity.md#playerwall-slowfall) | — | JKX | Unresolved | Unresolved |
| [player.water-exit](jkx-parity.md#playerwater-exit) | Unresolved | Q4 | Unresolved | Unresolved |

### Mixed decisions

- `player.air-move` JK2SP · intentional — Q4 integrates air movement. JKX permits descending steps for Jedi hulls.
- `player.commands` JK2SP · intentional — Q4 dispatches the frame command. JKX restricts movement while retaining the original action input.

### Academy ownership planning

Unlisted applicable plans remain undecided. Forecasts add no coverage.

## Four-way source candidates

Exact leaf names from citations, entry points and four-way matches. Body compares retail tokens across populated columns only. The JKX column includes resident SDK definitions. A dash means no same-name hit. Read the ownership findings above for split functions. All candidates remain unresolved unless reviewed explicitly. See [mode findings](jkx-mp-parity.md).

| Function | JK2SP | JK2MP | JK3SP | JK3MP | JKX / SDK | Body |
|---|---|---|---|---|---|---|
| `BG_CanItemBeGrabbed` | [bg_misc.cpp L289](../../references/OpenJK/codeJK2/game/bg_misc.cpp#L289) | [bg_misc.c L1575](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_misc.c#L1575) | [bg_misc.cpp L338](../../references/OpenJK/code/game/bg_misc.cpp#L338) | [bg_misc.c L2068](../../references/OpenJK/codemp/game/bg_misc.c#L2068) | - | different tokens |
| `BG_G2SetBoneAngles` | [bg_pangles.cpp L45](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L45) | - | [bg_pangles.cpp L370](../../references/OpenJK/code/game/bg_pangles.cpp#L370) | - | - | different tokens |
| `BG_PlayerTouchesItem` | [bg_misc.cpp L655](../../references/OpenJK/codeJK2/game/bg_misc.cpp#L655) | [bg_misc.c L1391](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_misc.c#L1391) | [bg_misc.cpp L715](../../references/OpenJK/code/game/bg_misc.cpp#L715) | [bg_misc.c L1894](../../references/OpenJK/codemp/game/bg_misc.c#L1894) | - | different tokens |
| `ClientBegin` | [g_client.cpp L590](../../references/OpenJK/codeJK2/game/g_client.cpp#L590) | [g_client.c L1386](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c#L1386) | [g_client.cpp L580](../../references/OpenJK/code/game/g_client.cpp#L580) | [g_client.c L2606](../../references/OpenJK/codemp/game/g_client.c#L2606) | - | different tokens |
| `ClientCleanName` | [g_client.cpp L401](../../references/OpenJK/codeJK2/game/g_client.cpp#L401) | [g_client.c L880](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c#L880) | [g_client.cpp L378](../../references/OpenJK/code/game/g_client.cpp#L378) | [g_client.c L1385](../../references/OpenJK/codemp/game/g_client.c#L1385) | - | different tokens |
| `ClientConnect` | [g_client.cpp L534](../../references/OpenJK/codeJK2/game/g_client.cpp#L534) | [g_client.c L1295](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c#L1295) | [g_client.cpp L520](../../references/OpenJK/code/game/g_client.cpp#L520) | [g_client.c L2413](../../references/OpenJK/codemp/game/g_client.c#L2413) | - | different tokens |
| `ClientDisconnect` | [g_client.cpp L1826](../../references/OpenJK/codeJK2/game/g_client.cpp#L1826) | [g_client.c L1894](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c#L1894) | [g_client.cpp L2481](../../references/OpenJK/code/game/g_client.cpp#L2481) | [g_client.c L3898](../../references/OpenJK/codemp/game/g_client.c#L3898) | - | different tokens |
| `ClientEndFrame` | [g_active.cpp L3043](../../references/OpenJK/codeJK2/game/g_active.cpp#L3043) | [g_active.c L1732](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_active.c#L1732) | [g_active.cpp L5718](../../references/OpenJK/code/game/g_active.cpp#L5718) | [g_active.c L3710](../../references/OpenJK/codemp/game/g_active.c#L3710) | [Game_network.cpp L3686](../../src/game/Game_network.cpp#L3686), [MultiplayerGame.cpp L15880](../../src/game/MultiplayerGame.cpp#L15880) | different tokens |
| `ClientEvents` | [g_active.cpp L1241](../../references/OpenJK/codeJK2/game/g_active.cpp#L1241) | [g_active.c L723](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_active.c#L723) | [g_active.cpp L1760](../../references/OpenJK/code/game/g_active.cpp#L1760) | [g_active.c L929](../../references/OpenJK/codemp/game/g_active.c#L929) | - | different tokens |
| `ClientImpacts` | [g_active.cpp L784](../../references/OpenJK/codeJK2/game/g_active.cpp#L784) | [g_active.c L387](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_active.c#L387) | [g_active.cpp L1319](../../references/OpenJK/code/game/g_active.cpp#L1319) | [g_active.c L493](../../references/OpenJK/codemp/game/g_active.c#L493) | - | different tokens |
| `ClientSpawn` | [g_client.cpp L1519](../../references/OpenJK/codeJK2/game/g_client.cpp#L1519) | [g_client.c L1536](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c#L1536) | [g_client.cpp L2119](../../references/OpenJK/code/game/g_client.cpp#L2119) | [g_client.c L3090](../../references/OpenJK/codemp/game/g_client.c#L3090) | - | different tokens |
| `ClientThink` | [g_active.cpp L2913](../../references/OpenJK/codeJK2/game/g_active.cpp#L2913) | [g_active.c L1652](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_active.c#L1652) | [g_active.cpp L5549](../../references/OpenJK/code/game/g_active.cpp#L5549) | [g_active.c L3550](../../references/OpenJK/codemp/game/g_active.c#L3550) | - | different tokens |
| `ClientThink_real` | [g_active.cpp L1983](../../references/OpenJK/codeJK2/game/g_active.cpp#L1983) | [g_active.c L993](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_active.c#L993) | [g_active.cpp L4755](../../references/OpenJK/code/game/g_active.cpp#L4755) | [g_active.c L1867](../../references/OpenJK/codemp/game/g_active.c#L1867) | - | ambiguous |
| `ClientTimerActions` | [g_active.cpp L1180](../../references/OpenJK/codeJK2/game/g_active.cpp#L1180) | [g_active.c L672](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_active.c#L672) | [g_active.cpp L1687](../../references/OpenJK/code/game/g_active.cpp#L1687) | [g_active.c L804](../../references/OpenJK/codemp/game/g_active.c#L804) | - | different tokens |
| `ClientUserinfoChanged` | [g_client.cpp L470](../../references/OpenJK/codeJK2/game/g_client.cpp#L470) | [g_client.c L1111](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c#L1111) | [g_client.cpp L454](../../references/OpenJK/code/game/g_client.cpp#L454) | [g_client.c L2109](../../references/OpenJK/codemp/game/g_client.c#L2109) | - | different tokens |
| `DoImpact` | [g_active.cpp L588](../../references/OpenJK/codeJK2/game/g_active.cpp#L588) | [g_active.c L187](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_active.c#L187) | [g_active.cpp L739](../../references/OpenJK/code/game/g_active.cpp#L739) | [g_active.c L225](../../references/OpenJK/codemp/game/g_active.c#L225) | - | different tokens |
| `G_MoverTouchPushTriggers` | [g_active.cpp L1007](../../references/OpenJK/codeJK2/game/g_active.cpp#L1007) | [g_active.c L510](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_active.c#L510) | [g_active.cpp L1550](../../references/OpenJK/code/game/g_active.cpp#L1550) | [g_active.c L616](../../references/OpenJK/codemp/game/g_active.c#L616) | - | different tokens |
| `G_ParseAnimationFile` | [NPC_stats.cpp L348](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L348) | - | [NPC_stats.cpp L879](../../references/OpenJK/code/game/NPC_stats.cpp#L879) | - | - | different tokens |
| `G_RunMover` | [g_mover.cpp L557](../../references/OpenJK/codeJK2/game/g_mover.cpp#L557) | [g_mover.c L394](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mover.c#L394) | [g_mover.cpp L565](../../references/OpenJK/code/game/g_mover.cpp#L565) | [g_mover.c L509](../../references/OpenJK/codemp/game/g_mover.c#L509) | - | same tokens |
| `G_SetClientSound` | [g_active.cpp L577](../../references/OpenJK/codeJK2/game/g_active.cpp#L577) | [g_active.c L370](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_active.c#L370) | [g_active.cpp L697](../../references/OpenJK/code/game/g_active.cpp#L697) | [g_active.c L456](../../references/OpenJK/codemp/game/g_active.c#L456) | - | different tokens |
| `G_TouchTriggers` | [g_active.cpp L937](../../references/OpenJK/codeJK2/game/g_active.cpp#L937) | [g_active.c L425](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_active.c#L425) | [g_active.cpp L1480](../../references/OpenJK/code/game/g_active.cpp#L1480) | [g_active.c L531](../../references/OpenJK/codemp/game/g_active.c#L531) | - | different tokens |
| `PM_Accelerate` | [bg_pmove.cpp L351](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L351) | [bg_pmove.c L320](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L320) | [bg_pmove.cpp L732](../../references/OpenJK/code/game/bg_pmove.cpp#L732) | [bg_pmove.c L1102](../../references/OpenJK/codemp/game/bg_pmove.c#L1102) | - | different tokens |
| `PM_AddEvent` | [bg_pmove.cpp L154](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L154) | [bg_pmove.c L178](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L178) | [bg_pmove.cpp L232](../../references/OpenJK/code/game/bg_pmove.cpp#L232) | [bg_pmove.c L882](../../references/OpenJK/codemp/game/bg_pmove.c#L882) | - | different tokens |
| `PM_AddTouchEnt` | [bg_pmove.cpp L197](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L197) | [bg_pmove.c L192](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L192) | [bg_pmove.cpp L472](../../references/OpenJK/code/game/bg_pmove.cpp#L472) | [bg_pmove.c L896](../../references/OpenJK/codemp/game/bg_pmove.c#L896) | - | different tokens |
| `PM_AdjustAngleForWallRun` | [bg_pangles.cpp L111](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L111) | [bg_pmove.c L528](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L528) | [bg_pangles.cpp L468](../../references/OpenJK/code/game/bg_pangles.cpp#L468) | [bg_pmove.c L1325](../../references/OpenJK/codemp/game/bg_pmove.c#L1325) | - | different tokens |
| `PM_AdjustAttackStates` | [bg_pmove.cpp L8543](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L8543) | [bg_pmove.c L3820](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L3820) | [bg_pmove.cpp L14408](../../references/OpenJK/code/game/bg_pmove.cpp#L14408) | [bg_pmove.c L8045](../../references/OpenJK/codemp/game/bg_pmove.c#L8045) | - | different tokens |
| `PM_AirMove` | [bg_pmove.cpp L1735](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1735) | [bg_pmove.c L1480](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1480) | [bg_pmove.cpp L2867](../../references/OpenJK/code/game/bg_pmove.cpp#L2867) | [bg_pmove.c L3037](../../references/OpenJK/codemp/game/bg_pmove.c#L3037) | - | ambiguous |
| `PM_AnimLength` | [bg_panimate.cpp L2038](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2038) | [bg_panimate.c L507](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L507) | [bg_panimate.cpp L4376](../../references/OpenJK/code/game/bg_panimate.cpp#L4376) | [bg_panimate.c L1601](../../references/OpenJK/codemp/game/bg_panimate.c#L1601) | - | different tokens |
| `PM_AttackMoveForQuad` | [bg_panimate.cpp L866](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L866) | [bg_saber.c L321](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L321) | [bg_panimate.cpp L1821](../../references/OpenJK/code/game/bg_panimate.cpp#L1821) | [bg_saber.c L395](../../references/OpenJK/codemp/game/bg_saber.c#L395) | - | same tokens |
| `PM_BeginWeaponChange` | [bg_pmove.cpp L5508](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5508) | [bg_pmove.c L2729](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2729) | [bg_pmove.cpp L8881](../../references/OpenJK/code/game/bg_pmove.cpp#L8881) | [bg_pmove.c L5798](../../references/OpenJK/codemp/game/bg_pmove.c#L5798) | - | different tokens |
| `PM_BrokenParryForParry` | [bg_panimate.cpp L774](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L774) | [bg_saber.c L830](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L830) | [bg_panimate.cpp L1729](../../references/OpenJK/code/game/bg_panimate.cpp#L1729) | [bg_saber.c L1537](../../references/OpenJK/codemp/game/bg_saber.c#L1537) | - | different tokens |
| `PM_CheckDuck` | [bg_pmove.cpp L3443](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3443) | [bg_pmove.c L2387](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2387) | [bg_pmove.cpp L5684](../../references/OpenJK/code/game/bg_pmove.cpp#L5684) | [bg_pmove.c L4410](../../references/OpenJK/codemp/game/bg_pmove.c#L4410) | - | different tokens |
| `PM_CheckJump` | [bg_pmove.cpp L600](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L600) | [bg_pmove.c L630](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L630) | [bg_pmove.cpp L1062](../../references/OpenJK/code/game/bg_pmove.cpp#L1062) | [bg_pmove.c L1757](../../references/OpenJK/codemp/game/bg_pmove.c#L1757) | - | different tokens |
| `PM_CheckWaterJump` | [bg_pmove.cpp L1395](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1395) | [bg_pmove.c L1295](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1295) | [bg_pmove.cpp L2470](../../references/OpenJK/code/game/bg_pmove.cpp#L2470) | [bg_pmove.c L2750](../../references/OpenJK/codemp/game/bg_pmove.c#L2750) | - | different tokens |
| `PM_ClipVelocity` | [bg_pmove.cpp L234](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L234) | [bg_pmove.c L222](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L222) | [bg_pmove.cpp L509](../../references/OpenJK/code/game/bg_pmove.cpp#L509) | [bg_pmove.c L925](../../references/OpenJK/codemp/game/bg_pmove.c#L925) | - | different tokens |
| `PM_CmdScale` | [bg_pmove.cpp L382](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L382) | [bg_pmove.c L370](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L370) | [bg_pmove.cpp L763](../../references/OpenJK/code/game/bg_pmove.cpp#L763) | [bg_pmove.c L1168](../../references/OpenJK/codemp/game/bg_pmove.c#L1168) | - | different tokens |
| `PM_CorrectAllSolid` | [bg_pmove.cpp L2766](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2766) | [bg_pmove.c L2124](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2124) | [bg_pmove.cpp L4378](../../references/OpenJK/code/game/bg_pmove.cpp#L4378) | [bg_pmove.c L3977](../../references/OpenJK/codemp/game/bg_pmove.c#L3977) | - | different tokens |
| `PM_CrashLand` | [bg_pmove.cpp L2514](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2514) | [bg_pmove.c L1896](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1896) | [bg_pmove.cpp L3967](../../references/OpenJK/code/game/bg_pmove.cpp#L3967) | [bg_pmove.c L3701](../../references/OpenJK/codemp/game/bg_pmove.c#L3701) | - | different tokens |
| `PM_DeadMove` | [bg_pmove.cpp L2043](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2043) | [bg_pmove.c L1715](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1715) | [bg_pmove.cpp L3338](../../references/OpenJK/code/game/bg_pmove.cpp#L3338) | [bg_pmove.c L3462](../../references/OpenJK/codemp/game/bg_pmove.c#L3462) | - | same tokens |
| `PM_DoChargedWeapons` | [bg_pmove.cpp L7577](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L7577) | [bg_pmove.c L2789](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2789) | [bg_pmove.cpp L12893](../../references/OpenJK/code/game/bg_pmove.cpp#L12893) | [bg_pmove.c L6006](../../references/OpenJK/codemp/game/bg_pmove.c#L6006) | - | different tokens |
| `PM_DropTimers` | [bg_pmove.cpp L8459](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L8459) | [bg_pmove.c L3754](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L3754) | [bg_pmove.cpp L14320](../../references/OpenJK/code/game/bg_pmove.cpp#L14320) | [bg_pmove.c L7769](../../references/OpenJK/codemp/game/bg_pmove.c#L7769) | - | different tokens |
| `PM_FinishWeaponChange` | [bg_pmove.cpp L5596](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5596) | [bg_pmove.c L2761](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2761) | [bg_pmove.cpp L8963](../../references/OpenJK/code/game/bg_pmove.cpp#L8963) | [bg_pmove.c L5833](../../references/OpenJK/codemp/game/bg_pmove.c#L5833) | - | different tokens |
| `PM_FlyMove` | [bg_pmove.cpp L1655](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1655) | [bg_pmove.c L1439](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1439) | [bg_pmove.cpp L2768](../../references/OpenJK/code/game/bg_pmove.cpp#L2768) | [bg_pmove.c L2990](../../references/OpenJK/codemp/game/bg_pmove.c#L2990) | - | different tokens |
| `PM_Footsteps` | [bg_pmove.cpp L4862](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4862) | [bg_pmove.c L2530](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2530) | [bg_pmove.cpp L7931](../../references/OpenJK/code/game/bg_pmove.cpp#L7931) | [bg_pmove.c L5179](../../references/OpenJK/codemp/game/bg_pmove.c#L5179) | - | ambiguous |
| `PM_ForceJumpingUp` | [bg_pmove.cpp L489](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L489) | [bg_pmove.c L437](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L437) | [bg_pmove.cpp L953](../../references/OpenJK/code/game/bg_pmove.cpp#L953) | [bg_pmove.c L1235](../../references/OpenJK/codemp/game/bg_pmove.c#L1235) | - | different tokens |
| `PM_Friction` | [bg_pmove.cpp L262](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L262) | [bg_pmove.c L249](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L249) | [bg_pmove.cpp L565](../../references/OpenJK/code/game/bg_pmove.cpp#L565) | [bg_pmove.c L969](../../references/OpenJK/codemp/game/bg_pmove.c#L969) | - | different tokens |
| `PM_GetLandingAnim` | [bg_pmove.cpp L2293](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2293) | - | [bg_pmove.cpp L3588](../../references/OpenJK/code/game/bg_pmove.cpp#L3588) | - | - | different tokens |
| `PM_GroundTrace` | [bg_pmove.cpp L3131](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3131) | [bg_pmove.c L2236](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2236) | [bg_pmove.cpp L5135](../../references/OpenJK/code/game/bg_pmove.cpp#L5135) | [bg_pmove.c L4109](../../references/OpenJK/codemp/game/bg_pmove.c#L4109) | - | different tokens |
| `PM_GroundTraceMissed` | [bg_pmove.cpp L2860](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2860) | [bg_pmove.c L2168](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2168) | [bg_pmove.cpp L4778](../../references/OpenJK/code/game/bg_pmove.cpp#L4778) | [bg_pmove.c L4021](../../references/OpenJK/codemp/game/bg_pmove.c#L4021) | - | different tokens |
| `PM_InKnockDown` | [bg_pmove.cpp L3699](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3699) | [bg_panimate.c L324](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L324) | [bg_pmove.cpp L6014](../../references/OpenJK/code/game/bg_pmove.cpp#L6014) | [bg_panimate.c L1235](../../references/OpenJK/codemp/game/bg_panimate.c#L1235) | - | different tokens |
| `PM_InOnGroundAnim` | [bg_panimate.cpp L3865](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L3865) | [bg_panimate.c L452](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L452) | [bg_panimate.cpp L6573](../../references/OpenJK/code/game/bg_panimate.cpp#L6573) | [bg_panimate.c L1370](../../references/OpenJK/codemp/game/bg_panimate.c#L1370) | - | different tokens |
| `PM_InSaberAnim` | [bg_pmove.cpp L3645](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3645) | [bg_panimate.c L315](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L315) | [bg_pmove.cpp L5916](../../references/OpenJK/code/game/bg_pmove.cpp#L5916) | [bg_panimate.c L1226](../../references/OpenJK/codemp/game/bg_panimate.c#L1226) | - | different tokens |
| `PM_JumpForDir` | [bg_pmove.cpp L543](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L543) | [bg_pmove.c L479](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L479) | [bg_pmove.cpp L1007](../../references/OpenJK/code/game/bg_pmove.cpp#L1007) | [bg_pmove.c L1277](../../references/OpenJK/codemp/game/bg_pmove.c#L1277) | - | different tokens |
| `PM_JumpingAnim` | [bg_pmove.cpp L4021](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4021) | [bg_panimate.c L385](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L385) | [bg_pmove.cpp L6828](../../references/OpenJK/code/game/bg_pmove.cpp#L6828) | [bg_panimate.c L1303](../../references/OpenJK/codemp/game/bg_panimate.c#L1303) | - | different tokens |
| `PM_LandingAnim` | [bg_pmove.cpp L4056](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4056) | [bg_panimate.c L420](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L420) | [bg_pmove.cpp L6858](../../references/OpenJK/code/game/bg_pmove.cpp#L6858) | [bg_panimate.c L1338](../../references/OpenJK/codemp/game/bg_panimate.c#L1338) | - | different tokens |
| `PM_NoclipMove` | [bg_pmove.cpp L2068](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2068) | [bg_pmove.c L1740](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1740) | [bg_pmove.cpp L3374](../../references/OpenJK/code/game/bg_pmove.cpp#L3374) | [bg_pmove.c L3487](../../references/OpenJK/codemp/game/bg_pmove.c#L3487) | - | different tokens |
| `PM_PainAnim` | [bg_pmove.cpp L3976](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3976) | [bg_panimate.c L356](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L356) | [bg_pmove.cpp L6742](../../references/OpenJK/code/game/bg_pmove.cpp#L6742) | [bg_panimate.c L1275](../../references/OpenJK/codemp/game/bg_panimate.c#L1275) | - | different tokens |
| `PM_RunningAnim` | [bg_pmove.cpp L4132](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4132) | [bg_pmove.c L2510](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2510) | [bg_pmove.cpp L6948](../../references/OpenJK/code/game/bg_pmove.cpp#L6948) | [bg_pmove.c L4598](../../references/OpenJK/codemp/game/bg_pmove.c#L4598) | - | different tokens |
| `PM_SaberAttackForMovement` | [bg_panimate.cpp L1408](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1408) | [bg_saber.c L1022](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L1022) | [bg_panimate.cpp L3423](../../references/OpenJK/code/game/bg_panimate.cpp#L3423) | [bg_saber.c L2182](../../references/OpenJK/codemp/game/bg_saber.c#L2182) | - | different tokens |
| `PM_SaberFlipOverAttackMove` | [bg_panimate.cpp L1355](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1355) | [bg_saber.c L887](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L887) | [bg_panimate.cpp L2845](../../references/OpenJK/code/game/bg_panimate.cpp#L2845) | [bg_saber.c L1597](../../references/OpenJK/codemp/game/bg_saber.c#L1597) | - | different tokens |
| `PM_SaberInAttack` | [bg_panimate.cpp L606](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L606) | - | [bg_panimate.cpp L1298](../../references/OpenJK/code/game/bg_panimate.cpp#L1298) | - | - | different tokens |
| `PM_SaberInBounce` | [bg_panimate.cpp L666](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L666) | [bg_saber.c L529](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L529) | [bg_panimate.cpp L1402](../../references/OpenJK/code/game/bg_panimate.cpp#L1402) | [bg_saber.c L703](../../references/OpenJK/codemp/game/bg_saber.c#L703) | - | same tokens |
| `PM_SaberInBrokenParry` | [bg_panimate.cpp L678](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L678) | [bg_saber.c L820](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L820) | [bg_panimate.cpp L1414](../../references/OpenJK/code/game/bg_panimate.cpp#L1414) | [bg_saber.c L1523](../../references/OpenJK/codemp/game/bg_saber.c#L1523) | - | different tokens |
| `PM_SaberInParry` | [bg_panimate.cpp L698](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L698) | [bg_panimate.c L288](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L288) | [bg_panimate.cpp L1434](../../references/OpenJK/code/game/bg_panimate.cpp#L1434) | [bg_panimate.c L1176](../../references/OpenJK/codemp/game/bg_panimate.c#L1176) | - | same tokens |
| `PM_SaberInReflect` | [bg_panimate.cpp L714](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L714) | [bg_panimate.c L297](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L297) | [bg_panimate.cpp L1450](../../references/OpenJK/code/game/bg_panimate.cpp#L1450) | [bg_panimate.c L1194](../../references/OpenJK/codemp/game/bg_panimate.c#L1194) | - | same tokens |
| `PM_SaberInStart` | [bg_panimate.cpp L634](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L634) | [bg_panimate.c L306](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L306) | [bg_panimate.cpp L1370](../../references/OpenJK/code/game/bg_panimate.cpp#L1370) | [bg_panimate.c L1203](../../references/OpenJK/codemp/game/bg_panimate.c#L1203) | - | same tokens |
| `PM_SaberInTransition` | [bg_panimate.cpp L626](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L626) | [bg_saber.c L542](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L542) | [bg_panimate.cpp L1362](../../references/OpenJK/code/game/bg_panimate.cpp#L1362) | [bg_panimate.c L1622](../../references/OpenJK/codemp/game/bg_panimate.c#L1622) | - | same tokens |
| `PM_SaberKataDone` | [bg_panimate.cpp L989](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L989) | [bg_saber.c L551](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L551) | [bg_panimate.cpp L1944](../../references/OpenJK/code/game/bg_panimate.cpp#L1944) | [bg_saber.c L747](../../references/OpenJK/codemp/game/bg_saber.c#L747) | - | different tokens |
| `PM_SaberLockBreak` | [bg_pmove.cpp L6307](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6307) | [bg_saber.c L566](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L566) | [bg_pmove.cpp L10204](../../references/OpenJK/code/game/bg_pmove.cpp#L10204) | [bg_saber.c L1183](../../references/OpenJK/codemp/game/bg_saber.c#L1183) | - | different tokens |
| `PM_SaberLocked` | [bg_pmove.cpp L6426](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6426) | [bg_saber.c L699](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L699) | [bg_pmove.cpp L10500](../../references/OpenJK/code/game/bg_pmove.cpp#L10500) | [bg_saber.c L1343](../../references/OpenJK/codemp/game/bg_saber.c#L1343) | - | ambiguous |
| `PM_SaberLungeAttackMove` | [bg_panimate.cpp L1320](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1320) | [bg_saber.c L973](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L973) | [bg_panimate.cpp L2484](../../references/OpenJK/code/game/bg_panimate.cpp#L2484) | [bg_saber.c L1776](../../references/OpenJK/codemp/game/bg_saber.c#L1776) | - | different tokens |
| `PM_SaberMoveQuadrantForMovement` | [bg_pmove.cpp L6059](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6059) | [bg_saber.c L478](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L478) | [bg_pmove.cpp L9838](../../references/OpenJK/code/game/bg_pmove.cpp#L9838) | [bg_saber.c L653](../../references/OpenJK/codemp/game/bg_saber.c#L653) | - | same tokens |
| `PM_SetAnim` | [bg_panimate.cpp L2716](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2716) | [bg_panimate.c L960](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L960) | [bg_panimate.cpp L5055](../../references/OpenJK/code/game/bg_panimate.cpp#L5055) | [bg_panimate.c L2992](../../references/OpenJK/codemp/game/bg_panimate.c#L2992) | - | different tokens |
| `PM_SetAnimFinal` | [bg_panimate.cpp L2221](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2221) | [bg_panimate.c L829](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L829) | [bg_panimate.cpp L4622](../../references/OpenJK/code/game/bg_panimate.cpp#L4622) | [bg_panimate.c L2882](../../references/OpenJK/codemp/game/bg_panimate.c#L2882) | - | different tokens |
| `PM_SetAnimFrame` | [bg_pmove.cpp L6109](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6109) | [bg_saber.c L561](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L561) | [bg_pmove.cpp L9888](../../references/OpenJK/code/game/bg_pmove.cpp#L9888) | [bg_saber.c L841](../../references/OpenJK/codemp/game/bg_saber.c#L841) | - | different tokens |
| `PM_SetLegsAnimTimer` | [bg_panimate.cpp L2052](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2052) | [bg_panimate.c L778](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L778) | [bg_panimate.cpp L4390](../../references/OpenJK/code/game/bg_panimate.cpp#L4390) | [bg_panimate.c L2668](../../references/OpenJK/codemp/game/bg_panimate.c#L2668) | - | different tokens |
| `PM_SetMovementDir` | [bg_pmove.cpp L417](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L417) | [bg_pmove.c L404](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L404) | [bg_pmove.cpp L798](../../references/OpenJK/code/game/bg_pmove.cpp#L798) | [bg_pmove.c L1202](../../references/OpenJK/codemp/game/bg_pmove.c#L1202) | - | same tokens |
| `PM_SetSaberMove` | [bg_pmove.cpp L5716](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5716) | [bg_saber.c L1706](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L1706) | [bg_pmove.cpp L9170](../../references/OpenJK/code/game/bg_pmove.cpp#L9170) | [bg_saber.c L3741](../../references/OpenJK/codemp/game/bg_saber.c#L3741) | - | different tokens |
| `PM_SetTorsoAnimTimer` | [bg_panimate.cpp L2084](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2084) | [bg_panimate.c L794](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L794) | [bg_panimate.cpp L4422](../../references/OpenJK/code/game/bg_panimate.cpp#L4422) | [bg_panimate.c L2688](../../references/OpenJK/codemp/game/bg_panimate.c#L2688) | - | different tokens |
| `PM_SlideMove` | [bg_slidemove.cpp L47](../../references/OpenJK/codeJK2/game/bg_slidemove.cpp#L47) | [bg_slidemove.c L25](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_slidemove.c#L25) | [bg_slidemove.cpp L54](../../references/OpenJK/code/game/bg_slidemove.cpp#L54) | [bg_slidemove.c L650](../../references/OpenJK/codemp/game/bg_slidemove.c#L650) | - | ambiguous |
| `PM_SpinningAnim` | [bg_pmove.cpp L4251](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4251) | [bg_panimate.c L439](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L439) | [bg_pmove.cpp L7130](../../references/OpenJK/code/game/bg_pmove.cpp#L7130) | [bg_panimate.c L1357](../../references/OpenJK/codemp/game/bg_panimate.c#L1357) | - | different tokens |
| `PM_StepSlideMove` | [bg_slidemove.cpp L280](../../references/OpenJK/codeJK2/game/bg_slidemove.cpp#L280) | [bg_slidemove.c L213](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_slidemove.c#L213) | [bg_slidemove.cpp L338](../../references/OpenJK/code/game/bg_slidemove.cpp#L338) | [bg_slidemove.c L877](../../references/OpenJK/codemp/game/bg_slidemove.c#L877) | - | ambiguous |
| `PM_TryRoll` | [bg_pmove.cpp L2370](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2370) | [bg_pmove.c L1820](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1820) | [bg_pmove.cpp L3782](../../references/OpenJK/code/game/bg_pmove.cpp#L3782) | [bg_pmove.c L3567](../../references/OpenJK/codemp/game/bg_pmove.c#L3567) | - | different tokens |
| `PM_UpdateViewAngles` | [bg_pangles.cpp L400](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L400) | [bg_pmove.c L3789](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L3789) | [bg_pangles.cpp L1371](../../references/OpenJK/code/game/bg_pangles.cpp#L1371) | [bg_pmove.c L7827](../../references/OpenJK/codemp/game/bg_pmove.c#L7827) | - | ambiguous |
| `PM_Use` | [bg_pmove.cpp L5903](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5903) | [bg_pmove.c L2490](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2490) | [bg_pmove.cpp L9680](../../references/OpenJK/code/game/bg_pmove.cpp#L9680) | [bg_pmove.c L4557](../../references/OpenJK/codemp/game/bg_pmove.c#L4557) | - | different tokens |
| `PM_WalkMove` | [bg_pmove.cpp L1854](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1854) | [bg_pmove.c L1555](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1555) | [bg_pmove.cpp L3058](../../references/OpenJK/code/game/bg_pmove.cpp#L3058) | [bg_pmove.c L3274](../../references/OpenJK/codemp/game/bg_pmove.c#L3274) | - | different tokens |
| `PM_WaterEvents` | [bg_pmove.cpp L5405](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5405) | [bg_pmove.c L2693](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2693) | [bg_pmove.cpp L8733](../../references/OpenJK/code/game/bg_pmove.cpp#L8733) | [bg_pmove.c L5702](../../references/OpenJK/codemp/game/bg_pmove.c#L5702) | - | different tokens |
| `PM_WaterJumpMove` | [bg_pmove.cpp L1456](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1456) | [bg_pmove.c L1347](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1347) | [bg_pmove.cpp L2531](../../references/OpenJK/code/game/bg_pmove.cpp#L2531) | [bg_pmove.c L2802](../../references/OpenJK/codemp/game/bg_pmove.c#L2802) | - | different tokens |
| `PM_WaterMove` | [bg_pmove.cpp L1477](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1477) | [bg_pmove.c L1366](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1366) | [bg_pmove.cpp L2552](../../references/OpenJK/code/game/bg_pmove.cpp#L2552) | [bg_pmove.c L2821](../../references/OpenJK/codemp/game/bg_pmove.c#L2821) | - | different tokens |
| `PM_Weapon` | [bg_pmove.cpp L7956](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L7956) | [bg_pmove.c L3149](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L3149) | [bg_pmove.cpp L13327](../../references/OpenJK/code/game/bg_pmove.cpp#L13327) | [bg_pmove.c L6660](../../references/OpenJK/codemp/game/bg_pmove.c#L6660) | - | ambiguous |
| `PM_WeaponLightsaber` | [bg_pmove.cpp L6704](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6704) | [bg_saber.c L1143](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L1143) | [bg_pmove.cpp L11916](../../references/OpenJK/code/game/bg_pmove.cpp#L11916) | [bg_saber.c L2777](../../references/OpenJK/codemp/game/bg_saber.c#L2777) | - | different tokens |
| `P_DamageFeedback` | [g_active.cpp L421](../../references/OpenJK/codeJK2/game/g_active.cpp#L421) | [g_active.c L22](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_active.c#L22) | [g_active.cpp L483](../../references/OpenJK/code/game/g_active.cpp#L483) | [g_active.c L53](../../references/OpenJK/codemp/game/g_active.c#L53) | - | different tokens |
| `P_WorldEffects` | [g_active.cpp L478](../../references/OpenJK/codeJK2/game/g_active.cpp#L478) | [g_active.c L103](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_active.c#L103) | [g_active.cpp L541](../../references/OpenJK/code/game/g_active.cpp#L541) | [g_active.c L146](../../references/OpenJK/codemp/game/g_active.c#L146) | - | different tokens |
| `Pmove` | [bg_pmove.cpp L8716](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L8716) | [bg_pmove.c L4493](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L4493) | [bg_pmove.cpp L14723](../../references/OpenJK/code/game/bg_pmove.cpp#L14723) | [bg_pmove.c L11172](../../references/OpenJK/codemp/game/bg_pmove.c#L11172) | - | different tokens |
| `SP_info_player_deathmatch` | [g_client.cpp L54](../../references/OpenJK/codeJK2/game/g_client.cpp#L54) | [g_client.c L20](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c#L20) | [g_client.cpp L70](../../references/OpenJK/code/game/g_client.cpp#L70) | [g_client.c L110](../../references/OpenJK/codemp/game/g_client.c#L110) | - | different tokens |
| `SP_info_player_start` | [g_client.cpp L76](../../references/OpenJK/codeJK2/game/g_client.cpp#L76) | [g_client.c L36](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c#L36) | [g_client.cpp L98](../../references/OpenJK/code/game/g_client.cpp#L98) | [g_client.c L127](../../references/OpenJK/codemp/game/g_client.c#L127) | - | different tokens |
| `SelectNearestDeathmatchSpawnPoint` | [g_client.cpp L172](../../references/OpenJK/codeJK2/game/g_client.cpp#L172) | [g_client.c L375](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c#L375) | [g_client.cpp L192](../../references/OpenJK/code/game/g_client.cpp#L192) | [g_client.c L613](../../references/OpenJK/codemp/game/g_client.c#L613) | - | different tokens |
| `SelectRandomDeathmatchSpawnPoint` | [g_client.cpp L212](../../references/OpenJK/codeJK2/game/g_client.cpp#L212) | [g_client.c L407](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c#L407) | [g_client.cpp L232](../../references/OpenJK/code/game/g_client.cpp#L232) | [g_client.c L645](../../references/OpenJK/codemp/game/g_client.c#L645) | - | different tokens |
| `SelectSpawnPoint` | [g_client.cpp L269](../../references/OpenJK/codeJK2/game/g_client.cpp#L269) | [g_client.c L505](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c#L505) | [g_client.cpp L289](../../references/OpenJK/code/game/g_client.cpp#L289) | [g_client.c L903](../../references/OpenJK/codemp/game/g_client.c#L903) | [Game_local.cpp L10579](../../src/game/Game_local.cpp#L10579), [Player.cpp L3983](../../src/game/Player.cpp#L3983) | different tokens |
| `SetClientViewAngle` | [g_client.cpp L331](../../references/OpenJK/codeJK2/game/g_client.cpp#L331) | [g_client.c L748](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c#L748) | [g_client.cpp L351](../../references/OpenJK/code/game/g_client.cpp#L351) | [g_client.c L1171](../../references/OpenJK/codemp/game/g_client.c#L1171) | - | different tokens |
| `SpotWouldTelefrag` | [g_client.cpp L100](../../references/OpenJK/codeJK2/game/g_client.cpp#L100) | [g_client.c L345](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c#L345) | [g_client.cpp L120](../../references/OpenJK/code/game/g_client.cpp#L120) | [g_client.c L555](../../references/OpenJK/codemp/game/g_client.c#L555) | [Game_local.cpp L10562](../../src/game/Game_local.cpp#L10562) | different tokens |
