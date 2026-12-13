# Lightsaber source inventory and function crosswalk

## Replayed cooldowns

A released cut needs both the recorded damaging sample and a replayed value above idle damage before a later guard observation can retime the cut. Replay at 164 ms with an attack wound through 200 ms suppresses a ray when idle is on cooldown and yields 5 when idle is available. Neither qualifies. The same guard with no attack wound yields 60 at style two.

## Crossings at the acknowledgement boundary

The previous replay implementation erased the prior local command and required the prior remote sample to postdate the snapshot. That excluded a swept crossing on the very next command. At 100 ms one-way latency both clients used the 20,576 ms snapshot to intercept at 20,592 ms with separation 13.17. The direct proximity test alone would have missed that contact.

## Windup versus strike ownership

The speculative channel release uses the original windup start, strike start and whether the windup held both channels. A moving command in the windup can restore locomotion early only when that windup left the legs available. Committed full-body specials keep both channels.

## Rendered return sampling

Compare JKX_SABER_VIEW with the simulation-only SABER_POSE and pre-animation JKX_CUT traces. The mutual fixture now requires an in-window owner return at the view boundary. It continues to require matching command timing independently.

## JK2MP clash flare ownership

Raven CODE-mp/cgame/cg_event.c EV_SABER_BLOCK requests a sound per impact and assigns g_saberFlashPos and g_saberFlashTime once per event. CG_SaberClashFlare in cg_draw.c reads the latest pair. JKX keeps this single screen flare. The network fixture now tests that an earlier point cannot remain on screen after a later receipt in the same tick.

## Replaying simultaneous released cuts

The server and replay share the blade bounds, closest-point test and continuous guard sweep. The current ray wins over later moving samples. A body before a guard retains priority and a tie goes to the guard. The owner can revise an unconfirmed miss or hit from its current released ordinary cut, including its own recovery. Replay cannot create damage, a lock or a clash effect. Held chains, Force speed and unrelated actions are excluded from this correction.

## Mutual recoil at 150 ms remains open

A repeat with 10 ms jitter and 2% loss produced two direct 60-point trace interceptions at 21,472 ms. Both server actors entered BOTH_R2__R_S1 through 21,822 ms. Both owners instead had move 29 starting at 21,696 ms. First authoritative recoil receipt was at local presentation time 21,984 ms on both clients. The exact owner assertion remains enabled.

## JK2MP held sweep scheduling

JK2MP G_RunFrame (g_main.c 2052) updates each active player via WP_SaberPositionUpdate. w_saber.c checks the current blade first and saves both endpoints even when wound timers suppress damage. The old JKX slot modulo gate omitted both sweeps at 20384 ms in a 100 ms run while the hilts passed within two units. In JKX each continuous MP pose now updates the sample history. The owner and authority evaluate the existing wound rules every tick. Only eligible samples trace. SP keeps its 50 ms interval. The local prediction queue still covers 64 ticks. A changed server sweep schedule does not give a client missing opponent input.

## Remote committed windups

An expired remote move 22 still posed BOTH_S2_S1__R at time 20096 after its deadlines of 19984 and 20000. AdvanceRemoteWindup uses the controller’s mandatory PHASE_START successor on the first eligible simulation tick. A late observation seeks the clip and blend. Repeated copies of the same windup cannot rewind the strike. A new authoritative channel mask can restore the legs independently. No extra swing sound, damage or speculative chain is emitted. The mutual probe checks stale windups, clip and frame timing alongside the existing owner recoil gate.

## Rejected attack versus unseen opponent

At 150 ms one-way delay a predicted cut entered its strike before the windup was rejected. Frame 1439 still reported BOTH_A2_BR_TL after the veto. Tracking the initiating input fixed this in the two-client rejection probe. The separate mutual-cut failure persists. At 21136 both local opponents still appeared in BOTH_STAND. The server sampled two running strikes. One owner selected the right recovery 48 ms late and the other selected the opposite quadrant. The first authoritative recovery snapshots reached the clients at 21600 and 21584, after the 21486 deadline. The simultaneous-strike check remains strict.

## MP pressure replay and expiry

PredictLockBreak consumes at most one advance per tick from snapshot hits, queued attack edges and replayed Force Push impulses. A partially consumed Push can still win on the next tick. PredictLockPose uses the lower slot’s orientation for both sides on timeout and seeks an existing matching animation on a timing correction. The server still owns lock resolution. Two-client Push and expiry probes passed with 150 ms one-way delay, jitter and loss.

## JK2MP break presentation

PredictLockPose replays outstanding local attack edges against the last lock frame. LockTapTime accounts for the lower slot resolving before the higher slot samples input. The preview only controls playback. ReadLock aligns remote breaks to the snapshot clock while the server owns contest outcome, displacement and recovery. No added wire or save fields. The 150 ms two-client counterclockwise test matched both channel names and server interval on both peers.

## Confirmed blade contact presentation

A direct held interception or paired lock entry publishes the confirmed world point through jkxMultiplayerPlayer. SP retains local BladeClashEffect. The client starts the existing flare and spatial saber_block cue on receipt. Neither depends on predicted guard eligibility. An additional impact within the recovery window requires a separate idle trace in the mutual fixture. CheckSaberDamage in w_saber.c permits a five-damage sample during attack cooldown when saberIdleWound has expired. The earlier unclassified extra impacts lack retained trace proof.

## Recovery ownership

ReadHeldMove uses the predicted source strike to distinguish a corrected bounce quadrant from a stale unrelated attack. The mutual guard fixture also checks that no expired speculative return survives a correction. See [measurements](jkx-mp-parity.md#clash-return-ownership).

## Owner correction during return

The network owner can receive the authoritative start of a matching recovery after predicting a later start. Retiming the current pose preserves the blend. The simultaneous medium case converged at 50 ms. See [the unqualified expired case](jkx-mp-parity.md#recoil-reconciliation).

## JK2MP strikes against a busy blade

Raven w_saber.c CheckSaberDamage sets BLOCKED_ATK_BOUNCE on the attacking blade below strong style even when WP_SaberCanBlock does not start a parry. After the lock attempt, damage above five against defense at or below attack style also gives the other wielder a 300 ms attack wound. ResolveContacts now collects both strike reactions after PrepareSaberDamage, then binds each striking owner once. Ordinary body parries retain their own recoil rule. Ready and transition poses do not gain a fabricated strike. The client predicts its own interception. The server owns opposing wounds and paired locks. See [multiplayer evidence](jkx-mp-parity.md#simultaneous-medium-cuts).

## JK2MP aerial selection

PM_CheckJump in bg_pmove.c allows an active basic strike under 500 ms to become a medium flip or a forward strong leap. PM_SaberAttackForMovement in bg_saber.c also permits a rising forward medium flip. JKX uses the native player jump and hull query, selecting the flip variant deterministically from the command. The staged aerial probes exercised both flip clips, strong leap and ordinary overhead fallback. See [measurements](jkx-mp-parity.md#jk2mp-aerial-attacks).

## JK2MP special movement

SelectSpecial accepts a fast lunge from forward crouch with an available weapon. PM_SaberLungeAttackMove supplies 150 horizontal speed with zero vertical impulse. SpecialSaberInput follows PmoveSingle, forcing forward movement until the last 500 ms of the lunge and clearing the other axes. Rear attacks suppress all three axes. BeginMove applies this policy to native Q4 movement commands. EndMove restores the launch velocity on its original replay frame without restarting animation or sound. Aerial move selection and velocity still require separate verification.

## Rear attacks against players

Raven PM_CanBackstab tests a 30 by 30 by 16 hull 128 units behind the actor. TraceSaberOpponent uses Q4 MASK_PLAYERSOLID at the converted actor origin. RearSaberAttack selects fast stab, medium or strong back swing, or crouched back swing. An empty trace falls through to the normal overhead. This replaces the campaign look-target and AI-only check for JK2MP.

## Command-seeded JK2MP cuts

Raven bg_saber.c PM_SaberAttackForMovement selects from LS_A_TL2BR through LS_A_TR2BL on neutral input from ready. PM_irand_timesync uses an exclusive upper bound. NeutralSaberAttack and AttackBounce use the low 16 bits after advancing native idRandom from the user command time. MP forward input bypasses SP enemy-dependent auto aim. SP selection remains unchanged.

## Replayed saber defense

SaberRecoil is shared by the server, local swing and replay. A body parry starts the attacker's block timer on a damaging cut. Direct clash starts it for styles below strong. ForceRank now resolves the defense rank from the same server test loadout used for throw. At 100 ms latency, 10 ms jitter and 2% packet loss each of the three ranks showed a single 150 ms lower-right parry without damage. The server and local owner turned the blade at +128, +112 and +128 ms respectively.

## JK2MP duel admission

CheckSaberDamage in CODE-mp/game/w_saber.c (1184–1202 and 1362–1372) rolls for lock eligibility after a block. SaberLockChance uses a one-based roll below nine for a direct blade clash, below three on a blocked body trace, and an extra first roll below nine when the defender has two more offense ranks. SaberLockTrace prevents an earlier reciprocal idle sample consuming the strike. Q4 owns the native sweep. Paired animation and contest remain server decisions.

## JK2MP held trace and wound clocks

CODE-mp/game/bg_panimate.c BG_SaberInAttack and w_saber.c CheckSaberDamage select the seven cuts and seven specials by move. SaberTraceDamage selects 35/60/100 for the three styles. An expired idle timer allows 5 even during attack cooldown and advances on a miss. PrepareDuelDamage takes the first body before an interception. Damage starts a 100 ms delay and a block starts 300 ms. SaberBodyDamage handles back cuts, jump attacks and opponents without saber offense. MP uses neutral hit location and a fixed amount, preserving SP location and depth accumulation. The current blade is tested first, followed by Q4 posed sweep sampling for missed attacks. This preserves native geometry and the existing 64 ms sample cadence at 16 ms ticks. It does not duplicate Raven’s interpolated ray geometry. Team modes, dual blades, AT-ST and Jedi Master modifiers are outside this fixture.

## JK2MP circular lock defeat

Raven CODE-mp/game/bg_saber.c PM_SaberLockBreak records LS_H1_BL when the winner used BOTH_CWCIRCLELOCK and LS_H1_BR for BOTH_CCWCIRCLELOCK. In bg_pmove.c HANDEXTEND_KNOCKDOWN takes both channels with BOTH_KNOCKDOWN1. ReleaseDuel preserves the broken move under that pose. The two circular losses use the remaining values 6 and 7 in the existing three-bit JKX release field. Both overhead losses keep value 5. The existing hand state owns the 1100 ms fall and UpdateKnockdown selects the recovery. The former BOTH_KNOCKDOWN4 release alone skipped this input restriction and get-up phase. SP lock execution and save data are unchanged.

## JK2MP held defense and recoil

Raven CODE-mp/game/w_saber.c CheckSaberDamage tests a body contact through WP_SaberCanBlock as well as handling explicit blade interceptions. CheckBodyParry chooses the first eligible body point ahead of a blade, and SaberBlockMove shares the thrown and held facing and eligibility checks. Only the server consumes defense draws. Ordinary JK2MP blocks skip SP knockaway, disarm and parry knockdown. AttackBounce follows bg_saber.c BLOCKED_ATK_BOUNCE for held directional transitions and released returns. Circular lock losses assign BLOCKED_PARRY_BROKEN in PM_SaberLockBreak and require separate qualification. The MP sweep interval is anchored to the command frame and slot. Non-striking samples respect the strict 200 ms idle deadline. Retail attack wound gating and full damage values remain separate from this reaction check.

## JK2MP thrown blade reach

RunSaberThrow now predicts outbound radius contact with the same target, distance and sight filters as CheckThrownSaberDamage. The client remembers the observed turn command and position for replay. Only authority checks guard, damages, sets the wound deadline or resolves a returning hit. JKX_REACH records target X, velocity, gap and replay budget under prediction logging. In Pit MP a running target triggered return at 42.6 units on the outbound pass, and took a separate returning hit at 29.8 units in the second scenario.

## JK2MP throw energy

The launch trace reported 80 Force but the movement trace already reported 81 on frame 604 at 9,664 ms. BeginMove now checks flight.rank after RunSaberThrow. The ranked --mobility fixture checks every new frame from launch through outbound and return for 80 energy, then requires regeneration between catch and jump.

## JK2MP duel lock entry

Raven CODE-mp/game/w_saber.c returns from the damage trace when a lock succeeds. PrepareSaberDamage now excludes the paired player even when body contact precedes interception. Other victims and SP retain the existing fraction test. SaberSweepTest covers early contact and broken guard.

## First JK2MP steering decision

Raven w_saber.c schedules saberFirstThrown at level.time + FRAMETIME. g_local.h defines 100 ms. This supersedes the earlier JKX 50 ms schedule and historical 64 ms observation. Subsequent outbound and return decisions use a strict deadline. The native fixture checks equality and the following millisecond. Live ranked throws through catch and a two-client parry passed. High-speed return with attack held remains native-fixture evidence.

## JK2MP Push during a paired contest

Raven ForceThrow adds two saberLockHits per rank. ClientThink_real consumes pending groups of three even without a new button edge. PushSaberLock validates an active frame, and SaberLockPressure advances the pair on the server. Held attack alone still adds nothing. The JKX lock payload now reserves four bits for queued hits. The SP stalemate rule in AllowForceThrow stays separate.

## JK2MP duel decision and execution

CODE-mp/game/w_saber.c WP_SabersCheckLock and WP_SabersCheckLock2 supply the mode gate, cut order, 16-unit height limit, facing threshold and midpoint frames. ClientThink_real counts three rising edges per PM_SaberLocked advance at offense plus one. The server owns both clocks and pushes on PM_SaberLockBreak. Q4 hull alignment, frame blending, animation channels and physics execute the requests. Native tests cover direction, distance boundaries and tap accounting. Direct saber interceptions use the retail eight-in-ten roll. The separate body-trace block chance, complete roll exclusions, ring-out credit and recovery animation timing remain unqualified.

## JK2MP held-hilt ownership

Raven CODE-mp/game/w_saber.c WP_SabersCheckLock requires a tournament or reciprocal duel. JKX excludes ordinary DM before drawing lock rolls. Duel and Tourney supply the seated modes. Private challenges remain absent. Broken guards and knockaways retain the held saber in MP. Force Pull also excludes it in retail because g_combat.c TossClientWeapon rejects weapons through WP_BRYAR_PISTOL, including WP_SABER. Jedi Master death is a separate mode rule. Native policy checks cover mode selection and hilt retention. A live broken guard remains unobserved.

## JK2MP flight and thrown defense

Raven PM_WeaponLightsaber, saberFirstThrown and saberBackToOwner map to [saberThrow_t](../../src/game/jkx/jk2mp/SaberThrow.h) and [RunSaberThrow](../../src/game/jkx/mp/Player.cpp#L453). The launch costs 20 Force. The hilt uses the animated hand, command aim and native world traces. The server owns player contact, a 500 ms wound deadline and the 30-point damage request. BlockThrownSaber maps the thrown branch of WP_SaberCanBlock and WP_SaberBlockNonRandom to the held controller. MP parries use the 150 ms SABER_BLOCK_DUR. [Loopback evidence and open cases](jkx-mp-parity.md) cover authoritative guard choice and the matching defender torso clip. QueueNetworkGuard and PresentNetworkGuard handle an expired pose without replaying the server contact. Academy requires separate saber configuration and per-blade activation rules.

## JK2MP style cycling

Cmd_SaberAttackCycle_f and WP_SaberPositionUpdate map to saberStyle_t and PredictImpulse. A second request advances the queue. The draw level changes immediately and execution waits for recovery. The --styles two-client run observed BOTH_A2__R__L, BOTH_A3__R__L and BOTH_A1__R__L in order at all endpoints. The follow-up [MP trace](jkx-mp-parity.md) verifies one primary strike and windup per style after separating reliable toggle acknowledgment from attack time. ReadHeldMove checks recovery against local presentation time for the owner and server time for observers. The fixture uses _impulse59 and leaves SP saberStyle and interactive bindings unchanged.

## JK2MP held moves and contact

The JK2MP owner starts cuts through the shared controller. Snapshots carry move, timing, style, channel choice, rate and chain count. Remote poses bind without invoking swing audio during snapshot reads. Only the server submits blade sweeps. Free-for-all players can oppose each other even when the SDK team number matches. The Pit contact check reproduced the solid player box shortening the blade to 0.1 units with no hit. Using native posed combat instead yielded a cut at 17904 ms and health 100 to 57 on both the server and victim. This exercises the shared contact rules. Retail MP damage balance, paired contests and disarms remain open.

## Multiplayer prediction ownership

JK2MP PM_WeaponLightsaber (bg_saber.c:1143) selects moves during command simulation. Keep contacts and paired lock outcomes authoritative. Academy needs both saber definitions, blade activation masks, staff and dual styles and configuration-dependent transitions before enabling prediction.

This report follows Jedi Outcast single-player from input or NPC intent through pose, blade contact and outcome. Use the crosswalk to find the corresponding implementation, and the two definition indexes to work backward from a file or function. Behavior inventory reviewed 2026-12-02 at openQ4 `16bd2e869` and local OpenJK `260c59c2`. The OpenJK reference had local edits in AI_Jedi.cpp, g_combat.cpp, g_svcmds.cpp, g_weapon.cpp and wp_saber.cpp. JKX symbol names and links were refreshed on 2026-12-07. OpenJK links refer to the reviewed local reference, including its diagnostics.

[State machine](#following-a-swing-through-the-state-machine) · [Functional crosswalk](#functional-crosswalk) · [Outcast definitions](#outcast-sp-definition-index) · [JKX definitions](#jkx-definition-index) · [Coverage and counts](#inventory-coverage) · [Naming review](#saber-naming-review)

For Force spending, casting, targeting and Jedi power selection, see the [Force power function and variable crosswalk](jkx-force-source-inventory.md).

## Where to start

| Question | Outcast SP | JKX |
|---|---|---|
| Who decides to attack? | [`PM_WeaponLightsaber`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6704), [`Jedi_AttackDecide`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3500) | [`jkxWeaponSaber::AdvanceSaberAttack`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2397), [`jkxJedi::AttackDecide`](../../src/game/jkx/ai/Jedi.cpp#L1917) |
| Who commits the move and animates it? | [`PM_SetSaberMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5716), [`PM_SaberAnimTransitionAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1679) | [`jkxSaberMoveController::MayStart`](../../src/game/jkx/weapon/SaberMoveController.cpp#L118), [`jkxSaberMoveController::BindPose`](../../src/game/jkx/weapon/SaberMoveController.cpp#L171), [`jkxSaberMoveController::Successor`](../../src/game/jkx/weapon/SaberMoveController.cpp#L403) |
| Who decides to evade or counter? | [`Jedi_EvasionSaber`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2593), [`Jedi_SaberBlockGo`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1791) | [`jkxJedi::ReadIncomingSwing`](../../src/game/jkx/ai/Jedi.cpp#L2201), [`jkxJedi::SaberBlockGo`](../../src/game/jkx/ai/Jedi.cpp#L2294), [`jkxJedi::CanCounter`](../../src/game/jkx/ai/Jedi.cpp#L1907) |
| Who decides whether a sweep hit, and how much damage to apply? | [`WP_SaberDamageTrace`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2517), [`WP_SaberDamageAdd`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L957), [`WP_SaberApplyDamage`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L746) | [`TraceSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1162), [`PrepareSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1263), [`jkxSaberMoveController::ResolveContacts`](../../src/game/jkx/weapon/SaberMoveController.cpp#L3278) |
| Who owns a lock after blades meet? | [`WP_SabersCheckLock`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2078), [`PM_SaberLocked`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6426), [`PM_SaberLockBreak`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6307) | [`jkxSaberMoveController::BeginSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2481), [`jkxSaberMoveController::UpdateSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2939), [`jkxSaberMoveController::BreakSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2659) |
| What changes when the hilt leaves the hand? | [`WP_SaberLaunch`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4077), [`WP_RunSaber`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3923), [`WP_SaberCatch`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4233) | [`jkxWeaponSaber::LaunchSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp#L753), [`jkxWeaponSaber::RunThrownSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1046), [`jkxJedi::UpdateThrownSaber`](../../src/game/jkx/ai/Jedi.cpp#L4445), [`TraceSaberCatch`](../../src/game/jkx/weapon/SaberBlade.h#L342) |
| Where does the rendered blade come from? | [`CG_DoSaber`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4190), [`CG_AddSaberBlade`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4405) | [`jkxSaberPresentation::Present`](../../src/game/jkx/weapon/SaberPresentation.cpp#L30), [`jkxSaberPresentation::PresentTrail`](../../src/game/jkx/weapon/SaberPresentation.cpp#L264) |

## Following a swing through the state machine

1. **Request.** Outcast selects a direction from input or an NPC attack decision. In JKX the player weapon reads the user command; the NPC evaluates predicted reach, aggression, timers and the incoming swing in [Combat](../../src/game/jkx/ai/Jedi.cpp#L5501). An NPC can approach, evade or wait without requesting an attack. [UpdatePhase](../../src/game/jkx/ai/Jedi.cpp#L3336) consumes the surviving request.
2. **Commit.** A basic cut usually follows ready → directional start → strike. A held attack can chain through a quadrant transition into another strike; release normally leads through the authored return to ready. Specials, recoil and guard have their own successors. The [phase classifier](../../src/game/jkx/weapon/SaberMoveController.cpp#L353) groups retail move IDs more coarsely than the individual Outcast predicates. The [successor function](../../src/game/jkx/weapon/SaberMoveController.cpp#L387) consults the current row, requested quadrant, style and player/NPC intent.
3. **Interrupt.** [MayStart](../../src/game/jkx/weapon/SaberMoveController.cpp#L112) distinguishes a predicted guard request, confirmed blade contact, a jump attack and a parry counter. Each has a different rule while a move is committed. A paired lock or a weapon hold also gates new requests. A legal selection still needs a playable actor animation.
4. **Resolve contact.** The player and NPC submit posed blades. [RunFrame](../../src/game/Game_local.cpp#L5046) resolves the submissions before servicing queued events. A sampled body hit, a guard intercept and a lock have different outcomes. In Outcast, [WP_SaberClearDamageForEntNum](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L716) can clear previously accumulated victim damage. [ClearDamageForEnt](../../src/game/jkx/weapon/SaberMoveController.cpp#L1212) removes the successfully parried victim from that pass before damage is applied. The remaining victims retain their own contact fractions.
5. **Leave the held state.** Thrown hilts have their own flight, drop, pickup and return paths on both actor types. Paired locks have two participants and their own frame progression and release. A camera flare or blade trail belongs to presentation and is insufficient evidence of health loss or a change of combat state.

## Reading the pairings

- **Data equivalence.** The move IDs in [wp_saber.h](../../references/OpenJK/codeJK2/game/wp_saber.h#L128) and [SaberMoveData.h](../../src/game/jkx/weapon/SaberMoveData.h#L28) index the same move rows. Compare Outcast’s [move data](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L81) and [quadrant transitions](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L236) with the JKX [move data](../../src/game/jkx/weapon/SaberMoveData.cpp#L27) and [transitions](../../src/game/jkx/weapon/SaberMoveData.cpp#L150). The local [table check](../../tools/tests/saber_move_data.py) passed for all 118 move IDs and rows, all 64 transition cells, seven lock entries, 50 spin clips, 24 special-jump clips, 11 special-attack clips and 33 flip/roll poses. All 420 distinct move clips resolved for each of ten staged player/NPC declarations.
- **Functional correspondence.** A row identifies the owners of the same responsibility. Some retail routines split across player input, Jedi decisions, and the shared controller. A grouped row covers the combined responsibility. It does not imply identical branches, random draws, timing or physical results. In particular, JKX collects multiple wielder submissions and resolves contact after actor updates. Its posed triangles, Q4 physics and renderer are different implementations.
- **NPC scope.** All 55 Outcast AI_Jedi behavior definitions have a row. The additional local `DuelTraceEnabled` is instrumentation. Dispatch, pain from other actors, scripted changes, missile reflection, boss shields and NPC creation live outside AI_Jedi.cpp. Those files appear in the indexes too.
- **Presentation and adjacent behavior.** JKX’s blade halo and horizontal streak have no literal retail effect counterpart. Retail style cycling also crosses a configuration boundary in JKX: [the L binding](../../content/jkx/controls.cfg) changes `saberStyle`, while the weapon persists it. The shadowtrooper precache row is partial: the prior audit records the separate Force-crystal drop dependency. See the [Jedi evidence](jkx-sp-parity.md#active-ai_jedi-source-inventory) and [held/thrown audit](jkx-sp-parity.md#held-and-thrown-saber-gameplay-audit-2026-11-29) for tested behaviors and limits.

Held recoil is selected during contact resolution. The player weapon and Jedi consume the resulting move. The [walkway evidence](jkx-sp-parity.md#contact-driven-recoil-2026-12-07) distinguishes the impact from the attack cooldown.

Combat now permits Hunt while falling, refreshes the native enemy position after CombatDistance and expires blocked timed strafes in ApplyStrafe. The [navigation checks](jkx-sp-parity.md#jedi-combat-navigation-corrections-2026-12-07) separate observed decisions from the enemy-memory condition covered in the policy fixture.

The held contact resolver emits feedback for each intercepted pair independently of the selected defender pose. See the [contact fixture and Pit findings](jkx-sp-parity.md#clash-feedback-and-paired-lock-evidence-2026-12-07).

The [held, lock and flight qualification](jkx-sp-parity.md#held-saber-lock-and-flight-qualification-2026-12-07) identifies the measured lock plane, returning hilt impact and Galak shield cases, including the two antenna fixture gates.

## Functional crosswalk

Each ID links back from either definition index. Within the NPC rows, a function such as `Jedi_Move` contributes a route request while the JKX actor and native navigation carry it out. Pairings for Force powers cover the parts used by duelists.

### Move selection, animation and transitions

| ID | Outcast definition(s) | JKX implementation(s) |
|---|---|---|
| <a id="m001"></a>M001 | [`PM_WeaponLightsaber`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6704) | [`jkxWeaponSaber::State_Idle`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2091), [`jkxWeaponSaber::State_Fire`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2136), [`jkxWeaponSaber::AdvanceSaberAttack`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2397), [`jkxSaberMoveController::MayStart`](../../src/game/jkx/weapon/SaberMoveController.cpp#L118), [`jkxSaberMoveController::Successor`](../../src/game/jkx/weapon/SaberMoveController.cpp#L403), [`jkxJedi::StartMove`](../../src/game/jkx/ai/Jedi.cpp#L559) |
| <a id="m002"></a>M002 | [`PM_SetSaberMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5716), [`WP_SetSaberMove`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5134) | [`jkxSaberMoveController::SetSaberMove`](../../src/game/jkx/weapon/SaberMoveController.cpp#L105), [`jkxSaberMoveController::BindPose`](../../src/game/jkx/weapon/SaberMoveController.cpp#L171), [`jkxSaberMoveController::PlaySwingSound`](../../src/game/jkx/weapon/SaberMoveController.cpp#L148), [`idPlayer::StartSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl#L49), [`jkxJedi::StartMove`](../../src/game/jkx/ai/Jedi.cpp#L559) |
| <a id="m003"></a>M003 | [`PM_NPCSaberAttackFromQuad`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5930) | [`jkxJedi::SaberAttackFromQuad`](../../src/game/jkx/ai/Jedi.cpp#L1857), [`JediAttackFromQuad`](../../src/game/jkx/ai/JediTactics.h#L165) |
| <a id="m004"></a>M004 | [`PM_SaberMoveQuadrantForMovement`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6059), [`PM_SaberAttackForMovement`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1408) | [`AimedPlayerCut`](../../src/game/jkx/weapon/WeaponSaber.cpp#L165), [`jkxWeaponSaber::AdvanceSaberAttack`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2397), [`jkxJedi::SaberAttackForMovement`](../../src/game/jkx/ai/Jedi.cpp#L1868) |
| <a id="m005"></a>M005 | [`PM_AttackForEnemyPos`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1137) | [`AimedPlayerCut`](../../src/game/jkx/weapon/WeaponSaber.cpp#L165), [`jkxJedi::AttackForEnemyPos`](../../src/game/jkx/ai/Jedi.cpp#L1785) |
| <a id="m006"></a>M006 | [`PM_CheckEnemyInBack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1055), [`PM_PickBackStab`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1094) | [`PlayerRearAttack`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2157), [`JediPickBackStab`](../../src/game/jkx/ai/JediTactics.h#L112) |
| <a id="m007"></a>M007 | [`PM_SaberLungeAttackMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1320) | [`jkxWeaponSaber::SelectSpecial`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2212), [`JediPositionalLunge`](../../src/game/jkx/ai/JediTactics.h#L89) |
| <a id="m008"></a>M008 | [`PM_SaberJumpAttackMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1335) | [`StrongJumpAttack`](../../src/game/jkx/weapon/SaberOffense.h#L13), [`jkxJedi::CanStrongJump`](../../src/game/jkx/ai/Jedi.cpp#L1988) |
| <a id="m009"></a>M009 | [`PM_SaberFlipOverAttackMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1355) | [`FlipOverAttack`](../../src/game/jkx/weapon/SaberOffense.h#L33), [`jkxJedi::ChooseFlipAttack`](../../src/game/jkx/ai/Jedi.cpp#L1943), [`FlipOverVelocity`](../../src/game/jkx/weapon/SaberOffense.h#L20) |
| <a id="m010"></a>M010 | [`PM_SaberKataDone`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L989), [`PM_SaberAttackChainAngle`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L980) | [`jkxSaberMoveController::CanChain`](../../src/game/jkx/weapon/SaberMoveController.cpp#L291), [`jkxSaberMoveController::Successor`](../../src/game/jkx/weapon/SaberMoveController.cpp#L403) |
| <a id="m011"></a>M011 | [`PM_SaberAnimTransitionAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1679), [`PM_SaberStartTransAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2112) | [`jkxSaberMoveController::Chain`](../../src/game/jkx/weapon/SaberMoveController.cpp#L286), [`jkxSaberMoveController::Start`](../../src/game/jkx/weapon/SaberMoveController.cpp#L281), [`jkxSaberMoveController::Successor`](../../src/game/jkx/weapon/SaberMoveController.cpp#L403) |
| <a id="m012"></a>M012 | [`PM_AttackMoveForQuad`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L866) | [`jkxSaberMoveController::AttackMoveForQuad`](../../src/game/jkx/weapon/SaberMoveController.cpp#L272) |
| <a id="m013"></a>M013 | [`PM_PowerLevelForSaberAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L452), [`PM_AnimLevelForSaberAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L427) | [`PowerLevelForSaberAnim`](../../src/game/jkx/weapon/SaberOffense.h#L159) |
| <a id="m014"></a>M014 | [`PM_VelocityForSaberMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L320), [`PM_VelocityForBlockedMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L393) | [`CutDisarmVelocity`](../../src/game/jkx/weapon/SaberMoveData.h#L351) |
| <a id="m015"></a>M015 | [`PM_InAnimForSaberMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L514) | [`jkxSaberMoveController::Clip`](../../src/game/jkx/weapon/SaberMoveController.cpp#L312) |
| <a id="m016"></a>M016 | [`PM_TorsoAnimLightsaber`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2767), [`PM_TorsoAnimation`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L3015), [`PM_SetAnimFinal`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2221) | [`jkxSaberMoveController::BindPose`](../../src/game/jkx/weapon/SaberMoveController.cpp#L171), [`idPlayer::StartSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl#L49), [`idPlayer::StopSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl#L69) |
| <a id="m017"></a>M017 | [`PM_InSpecialJump`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L455), [`PM_SpinningSaberAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4184), [`PM_SaberInSpecialAttack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L587) | [`InSpecialJump`](../../src/game/jkx/weapon/SaberOffense.h#L82), [`SpinningSaberAnim`](../../src/game/jkx/weapon/SaberOffense.h#L57), [`SaberInSpecialAttack`](../../src/game/jkx/weapon/SaberOffense.h#L44) |
| <a id="m018"></a>M018 | [`PM_SaberInIdle`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L574), [`PM_SaberInAttack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L606), [`PM_SaberInTransition`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L626), [`PM_SaberInStart`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L634), [`PM_SaberInReturn`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L642), [`PM_SaberInBounce`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L666), [`PM_SaberInDeflect`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L690), [`PM_SaberInParry`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L698), [`PM_SaberInKnockaway`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L706), [`PM_SaberInReflect`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L714), [`PM_SaberInSpecial`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L723) | [`jkxSaberMoveController::Phase`](../../src/game/jkx/weapon/SaberMoveController.cpp#L369), [`jkxSaberMoveController::Phase`](../../src/game/jkx/weapon/SaberMoveController.cpp#L494) |
| <a id="m019"></a>M019 | [`PM_SaberInTransitionAny`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L650) | [`SaberInTransitionAny`](../../src/game/jkx/weapon/SaberMoveData.h#L249) |
| <a id="m020"></a>M020 | [`PM_SaberInBrokenParry`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L678) | [`SaberInBrokenParry`](../../src/game/jkx/weapon/SaberMoveData.h#L203) |
| <a id="m021"></a>M021 | [`PM_BrokenParryForAttack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L739), [`PM_BrokenParryForParry`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L774) | [`BrokenParryForParry`](../../src/game/jkx/weapon/SaberMoveData.h#L282) |
| <a id="m022"></a>M022 | [`PM_KnockawayForParry`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L810), [`WP_SaberKnockaway`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1429) | [`KnockAwayParry`](../../src/game/jkx/weapon/SaberMoveData.h#L278) |
| <a id="m023"></a>M023 | [`PM_SaberBounceForAttack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L836) | [`SaberBounceForAttack`](../../src/game/jkx/weapon/SaberMoveData.h#L193) |

### Blade sampling, defense, damage and locks

| ID | Outcast definition(s) | JKX implementation(s) |
|---|---|---|
| <a id="m024"></a>M024 | [`WP_SaberInitBladeData`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L406), [`WP_SaberUpdateOldBladeData`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L535) | [`jkxSaberMoveController::ClearBladeHistory`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1462), [`jkxSaberMoveController::SubmitBlade`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1752) |
| <a id="m025"></a>M025 | [`WP_SabersIntersect`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1032), [`WP_SabersDistance`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1150), [`WP_SabersIntersection`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1234) | [`SaberClosestPoints`](../../src/game/jkx/weapon/SaberSweep.h#L27), [`SaberIntercepts`](../../src/game/jkx/weapon/SaberSweep.h#L49), [`HeldGuardsMeet`](../../src/game/jkx/weapon/SaberMoveController.cpp#L676), [`SweepTrianglesMeet`](../../src/game/jkx/weapon/SaberSweep.h#L81) |
| <a id="m026"></a>M026 | [`WP_SaberDamageTrace`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2517) | [`jkxWeaponSaber::TraceBlade`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1890), [`jkxJedi::UpdateBlade`](../../src/game/jkx/ai/Jedi.cpp#L5153), [`TraceSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1162), [`SampleMovingBlade`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1078), [`jkxSaberMoveController::ResolveContacts`](../../src/game/jkx/weapon/SaberMoveController.cpp#L3278) |
| <a id="m027"></a>M027 | [`WP_SaberDamageForTrace`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1453) | [`SaberDamageForTrace`](../../src/game/jkx/weapon/SaberMoveController.cpp#L862), [`TraceSaberBody`](../../src/game/jkx/weapon/SaberModelTrace.h#L6), [`AddSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp#L616) |
| <a id="m028"></a>M028 | [`WP_SaberDamageAdd`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L957) | [`AddSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp#L616), [`TraceSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1162) |
| <a id="m029"></a>M029 | [`WP_SaberApplyDamage`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L746) | [`PrepareSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1263), [`ApplySaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1334), [`jkxSaberMoveController::ResolveContacts`](../../src/game/jkx/weapon/SaberMoveController.cpp#L3278) |
| <a id="m030"></a>M030 | [`WP_GetSaberDeflectionAngle`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L588) | [`DeflectionDot`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1848), [`DeflectionMove`](../../src/game/jkx/weapon/SaberMoveData.h#L208), [`DecideGuards`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1917) |
| <a id="m031"></a>M031 | [`WP_SaberParry`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2452) | [`DecideGuards`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1917), [`jkxJedi::PlayBladeReaction`](../../src/game/jkx/ai/Jedi.cpp#L3187), [`jkxWeaponSaber::PlayBladeReaction`](../../src/game/jkx/weapon/WeaponSaber.cpp#L709) |
| <a id="m032"></a>M032 | [`WP_BrokenParryKnockDown`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2483) | [`ParryKnockdown`](../../src/game/jkx/weapon/SaberMoveData.h#L315), [`jkxJedi::PlayParryKnockdown`](../../src/game/jkx/ai/Jedi.cpp#L710), [`jkxWeaponSaber::PlayParryKnockdown`](../../src/game/jkx/weapon/WeaponSaber.cpp#L341) |
| <a id="m033"></a>M033 | [`WP_SaberDamageEffects`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1268) | [`jkxWeaponSaber::PresentContact`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1901), [`PlaySaberEntitySparks`](../../src/game/jkx/weapon/SaberOffense.h#L211), [`BladeClashEffect`](../../src/game/jkx/weapon/SaberPresentation.cpp#L472) |
| <a id="m034"></a>M034 | [`WP_SabersCheckLock`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2078) | [`LockLeadCut`](../../src/game/jkx/weapon/SaberLock.h#L24), [`LockForCut`](../../src/game/jkx/weapon/SaberLock.h#L77), [`GuardLockEligible`](../../src/game/jkx/weapon/SaberLock.h#L42), [`jkxSaberMoveController::BeginSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2481) |
| <a id="m035"></a>M035 | [`WP_SabersCheckLock2`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1863) | [`jkxSaberMoveController::BeginSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2481), [`AlignLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2157), [`LockPair`](../../src/game/jkx/weapon/SaberLock.h#L62), [`LockClip`](../../src/game/jkx/weapon/SaberLock.h#L56) |
| <a id="m036"></a>M036 | [`PM_SetAnimFrame`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6109), [`PM_AdjustAnglesForSaberLock`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L342) | [`jkxSaberMoveController::ShowFrame`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2448), [`AlignLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2157) |
| <a id="m037"></a>M037 | [`PM_SaberLockAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3604) | [`SaberLockAnim`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2147) |
| <a id="m038"></a>M038 | [`PM_SaberLocked`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6426) | [`jkxSaberMoveController::UpdateSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2939), [`jkxSaberMoveController::Pressure`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2607), [`AdvanceLockFrame`](../../src/game/jkx/weapon/SaberLock.h#L109) |
| <a id="m039"></a>M039 | [`G_SaberLockStrength`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6406) | [`SaberLockStrength`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1998) |
| <a id="m040"></a>M040 | [`PM_SaberLockWinAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6133), [`PM_SaberLockLoseAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6199) | [`LockRelease`](../../src/game/jkx/weapon/SaberLock.h#L150), [`LockFinisher`](../../src/game/jkx/weapon/SaberLock.h#L132), [`jkxSaberMoveController::PlayLockRelease`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2644) |
| <a id="m041"></a>M041 | [`PM_SaberLockBreak`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6307) | [`jkxSaberMoveController::BreakSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2659), [`jkxSaberMoveController::PlayLockRelease`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2644) |
| <a id="m042"></a>M042 | [`WP_SaberUpdate`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5140) | [`jkxWeaponSaber::TraceBlade`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1890), [`jkxJedi::UpdateBlade`](../../src/game/jkx/ai/Jedi.cpp#L5153), [`jkxSaberMoveController::ResolveContacts`](../../src/game/jkx/weapon/SaberMoveController.cpp#L3278) |

### Attachments, throw, return and projectile defense

| ID | Outcast definition(s) | JKX implementation(s) |
|---|---|---|
| <a id="m043"></a>M043 | [`WP_SetSaberModel`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L365), [`G_CreateG2AttachedWeaponModel`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L265) | [`jkxWeaponSaber::UpdateHandMount`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1946), [`jkxJedi::ReadBladeSocket`](../../src/game/jkx/ai/Jedi.cpp#L5079), [`jkxWeaponSaber::ReadBladeSocket`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2032), [`ExportJK2JediHilts`](../../src/tools/q3converter/Q3Convert.cpp#L22468) |
| <a id="m044"></a>M044 | [`WP_SaberImpact`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3505) | [`jkx::HandleHiltImpact`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1434), [`jkxSaberMoveController::SubmitThrow`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1468) |
| <a id="m045"></a>M045 | [`WP_SaberInFlightReflectCheck`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3654) | [`ResolveFlightMissiles`](../../src/game/jkx/weapon/SaberMoveController.cpp#L3173) |
| <a id="m046"></a>M046 | [`WP_RunSaber`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3923), [`WP_SaberThrow`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4364) | [`jkxWeaponSaber::RunThrownSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1046), [`jkxJedi::UpdateThrownSaber`](../../src/game/jkx/ai/Jedi.cpp#L4445) |
| <a id="m047"></a>M047 | [`WP_SaberLaunch`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4077) | [`jkxWeaponSaber::LaunchSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp#L753), [`jkxJedi::SaberThrowButton`](../../src/game/jkx/ai/Jedi.cpp#L1208), [`ClearSaberLaunch`](../../src/game/jkx/weapon/SaberBlade.h#L41) |
| <a id="m048"></a>M048 | [`WP_SaberCatch`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4233) | [`TraceSaberCatch`](../../src/game/jkx/weapon/SaberBlade.h#L342), [`jkxWeaponSaber::ClearThrow`](../../src/game/jkx/weapon/WeaponSaber.cpp#L984), [`jkxJedi::ClearThrownSaber`](../../src/game/jkx/ai/Jedi.cpp#L4260) |
| <a id="m049"></a>M049 | [`WP_SaberReturn`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4281) | [`jkxWeaponSaber::ReturnSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp#L975), [`jkxJedi::UpdateThrownSaber`](../../src/game/jkx/ai/Jedi.cpp#L4445) |
| <a id="m050"></a>M050 | [`WP_SaberDrop`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4303), [`WP_SaberLose`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4197) | [`jkxJedi::LoseHeldSaber`](../../src/game/jkx/ai/Jedi.cpp#L4329), [`jkxWeaponSaber::LoseHeldSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp#L877), [`jkxWeaponSaber::DropHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp#L902), [`jkxJedi::DropThrownHilt`](../../src/game/jkx/ai/Jedi.cpp#L4349) |
| <a id="m051"></a>M051 | [`WP_SaberPull`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4345) | [`jkxJedi::UpdateDroppedHilt`](../../src/game/jkx/ai/Jedi.cpp#L4380), [`jkxWeaponSaber::UpdateDroppedHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp#L932), [`jkxJedi::RequestsHiltPickup`](../../src/game/jkx/ai/Jedi.cpp#L4370) |
| <a id="m052"></a>M052 | [`WP_SaberFindEnemy`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3855), [`WP_SaberValidateEnemy`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3806), [`WP_SaberRateEnemy`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3844) | [`jkxWeaponSaber::ThrowTarget`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1016), [`ThrownSaberEnemy`](../../src/game/jkx/weapon/SaberBlade.h#L51) |
| <a id="m053"></a>M053 | [`WP_MissileBlockForBlock`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4580), [`WP_SaberBlockNonRandom`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4603), [`WP_SaberBlock`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4723) | [`jkxWeaponSaber::GuardBolt`](../../src/game/jkx/weapon/WeaponSaber.cpp#L644), [`TrySaberBoltParry`](../../src/game/ai/AI.h#L453), [`jkxJedi::TrySaberBoltParry`](../../src/game/jkx/ai/Jedi.cpp#L3390), [`jkxSaberMoveController::Defense`](../../src/game/jkx/weapon/SaberMoveController.cpp#L479) |
| <a id="m054"></a>M054 | [`WP_SaberStartMissileBlockCheck`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4824), [`G_ReflectMissile`](../../references/OpenJK/codeJK2/game/g_missile.cpp#L135) | [`idPlayer::TrySaberGuard`](../../src/game/jkx/weapon/PlayerSaber.inl#L1), [`TrySaberBoltParry`](../../src/game/ai/AI.h#L453), [`jkxJedi::TrySaberBoltParry`](../../src/game/jkx/ai/Jedi.cpp#L3390), [`jkxSaberMoveController::ReflectedBoltDirection`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1573) |

### Presentation, wounds, player integration and actor dispatch

| ID | Outcast definition(s) | JKX implementation(s) |
|---|---|---|
| <a id="m055"></a>M055 | [`CG_SaberHumSoundForEnt`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4079), [`CG_StopWeaponSounds`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4116) | [`SaberHumSample`](../../src/game/jkx/weapon/SaberBlade.h#L191), [`UpdateHeldSaberHum`](../../src/game/jkx/weapon/SaberBlade.h#L205), [`StopFlightSound`](../../src/game/jkx/weapon/SaberBlade.h#L231) |
| <a id="m056"></a>M056 | [`CG_DoSaber`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4190), [`CG_AddSaberBlade`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4405) | [`jkxSaberPresentation::Present`](../../src/game/jkx/weapon/SaberPresentation.cpp#L30), [`jkxSaberPresentation::PresentTrail`](../../src/game/jkx/weapon/SaberPresentation.cpp#L264), [`PresentSaberBlade`](../../src/game/jkx/weapon/SaberBlade.h#L466) |
| <a id="m057"></a>M057 | [`CG_CreateSaberMarks`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4287) | [`jkxSaberPresentation::PresentScorch`](../../src/game/jkx/weapon/SaberPresentation.cpp#L373) |
| <a id="m058"></a>M058 | [`CG_CheckSaberInWater`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4373) | [`jkxWeaponSaber::AdjustSaberAttackStates`](../../src/game/jkx/weapon/WeaponSaber.cpp#L370), [`jkxWeaponSaber::PresentBlade`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1787), [`jkxJedi::ThinkNPC`](../../src/game/jkx/ai/Jedi.cpp#L5746) |
| <a id="m059"></a>M059 | [`CG_SaberClashFlare`](../../references/OpenJK/codeJK2/cgame/cg_view.cpp#L1511) | [`BladeClashEffect`](../../src/game/jkx/weapon/SaberPresentation.cpp#L472), [`DrawBladeClash`](../../src/game/jkx/weapon/SaberPresentation.cpp#L505) |
| <a id="m060"></a>M060 | [`CG_AddViewWeapon`](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L895) | [`jkxWeaponSaber::PresentFirstPersonHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1756) |
| <a id="m061"></a>M061 | [`CG_Limb`](../../references/OpenJK/codeJK2/cgame/cg_ents.cpp#L1875), [`G_Dismember`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L1780), [`LimbThink`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L1520) | [`jkxSeveredLimb::Detach`](../../src/game/jkx/entity/SeveredLimb.cpp#L253), [`jkxSeveredLimb::Detach`](../../src/game/jkx/entity/SeveredLimb.cpp#L260), [`jkxSeveredLimb::Think`](../../src/game/jkx/entity/SeveredLimb.cpp#L427) |
| <a id="m062"></a>M062 | [`G_Dismemberable`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L2077), [`G_Dismemberable2`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L2129) | [`jkxSeveredLimb::CanSever`](../../src/game/jkx/entity/SeveredLimb.cpp#L140) |
| <a id="m063"></a>M063 | [`G_GetHitLocFromSurfName`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L810) | [`jkxSeveredLimb::MapTraceSurfaces`](../../src/game/jkx/entity/SeveredLimb.cpp#L118), [`HumanoidHitWeight`](../../src/game/jkx/weapon/HitLocation.h#L88) |
| <a id="m064"></a>M064 | [`G_CheckForStrongAttackMomentum`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4183) | [`CheckForStrongAttackMomentum`](../../src/game/jkx/ai/JediTactics.h#L639) |
| <a id="m065"></a>M065 | [`PlayerPain`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4213) | [`jkxWeaponSaber::ReactToSaberWound`](../../src/game/jkx/weapon/WeaponSaber.cpp#L288) |
| <a id="m066"></a>M066 | [`G_ChooseLookEnemy`](../../references/OpenJK/codeJK2/game/g_active.cpp#L305) | [`UpdatePlayerLookEnemy`](../../src/game/jkx/weapon/WeaponSaber.cpp#L119) |
| <a id="m067"></a>M067 | [`PM_AdjustAnglesForSpinningFlip`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L215) | [`jkxJedi::UpdateSpinFlip`](../../src/game/jkx/ai/Jedi.cpp#L1451), [`jkxJedi::ApplySpecialMoveDelta`](../../src/game/jkx/ai/Jedi.cpp#L1356) |
| <a id="m068"></a>M068 | [`PM_AdjustAnglesForBackAttack`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L302) | [`jkxJedi::RearAttackWatchPoint`](../../src/game/jkx/ai/Jedi.cpp#L1416) |
| <a id="m069"></a>M069 | [`PM_CheckJump`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L600), [`PM_GetLandingAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2293) | [`SelectRisingPose`](../../src/game/jkx/gamesys/ForceJump.inl#L61), [`ExtendForceJump`](../../src/game/jkx/gamesys/ForceJump.inl#L79), [`LandFromJump`](../../src/game/jkx/gamesys/ForceJump.inl#L34), [`UpdateAcrobatics`](../../src/game/jkx/gamesys/ForceJump.inl#L141) |
| <a id="m070"></a>M070 | [`PM_ForceJumpAnimForJumpAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2810), [`PM_JumpForDir`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L543) | [`DirectionalJumpClip`](../../src/game/jkx/gamesys/Jump.h#L5), [`SelectRisingPose`](../../src/game/jkx/gamesys/ForceJump.inl#L61) |
| <a id="m071"></a>M071 | [`PM_AdjustAngleForWallRun`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L111) | [`UpdateAcrobatics`](../../src/game/jkx/gamesys/ForceJump.inl#L141), [`jkxJedi::UpdateWallRun`](../../src/game/jkx/ai/Jedi.cpp#L5696) |
| <a id="m072"></a>M072 | [`PM_BeginWeaponChange`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5508), [`PM_FinishWeaponChange`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5596) | [`jkxWeaponSaber::State_Raise`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2071), [`jkxWeaponSaber::State_Lower`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2077) |
| <a id="m073"></a>M073 | [`Q3_SetSaberActive`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L6258) | [`jkxJedi::IgniteBlade`](../../src/game/jkx/ai/Jedi.cpp#L5324), [`jkxWeaponSaber::ToggleSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp#L596), [`ToggleSaber`](../../src/game/Weapon.h#L201) |
| <a id="m074"></a>M074 | [`Svcmd_SaberAttackCycle_f`](../../references/OpenJK/codeJK2/game/g_svcmds.cpp#L298) | [`jkxWeaponSaber::StorePlayerStyle`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1542), [`jkxWeaponSaber::RestorePlayerStyle`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1546) |
| <a id="m075"></a>M075 | [`SP_NPC_Luke`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1766), [`SP_NPC_Desann`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1850), [`SP_NPC_Tavion`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1796), [`SP_NPC_Reborn`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2331), [`SP_NPC_ShadowTrooper`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2368), [`SP_NPC_Jedi`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1901) | [`ExportJK2Duelist`](../../src/tools/q3converter/Q3Convert.cpp#L22213), [`jkxJedi::Spawn`](../../src/game/jkx/ai/Jedi.cpp#L201) |
| <a id="m076"></a>M076 | [`NPC_RunBehavior`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1622), [`NPC_ExecuteBState`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1775) | [`jkxJedi::ThinkNPC`](../../src/game/jkx/ai/Jedi.cpp#L5746) |
| <a id="m077"></a>M077 | [`NPC_SetMiscDefaultData`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L191), [`Jedi_ClearTimers`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L112) | [`jkxJedi::Spawn`](../../src/game/jkx/ai/Jedi.cpp#L201), [`jkxJedi::Event_PostSpawn`](../../src/game/jkx/ai/Jedi.cpp#L264) |

### Jedi decisions, squad-independent movement and reactions

| ID | Outcast definition(s) | JKX implementation(s) |
|---|---|---|
| <a id="m078"></a>M078 | [`NPC_ShadowTrooper_Precache`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L105) | [`ExportJK2Duelist`](../../src/tools/q3converter/Q3Convert.cpp#L22213), [`jkxJedi::SetCloaked`](../../src/game/jkx/ai/Jedi.cpp#L385) |
| <a id="m079"></a>M079 | [`Jedi_PlayBlockedPushSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L137) | [`jkxJedi::PlayThrowResistance`](../../src/game/jkx/ai/Jedi.cpp#L3815) |
| <a id="m080"></a>M080 | [`Jedi_PlayDeflectSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L150) | [`jkxJedi::PlayDeflectSound`](../../src/game/jkx/ai/Jedi.cpp#L5218) |
| <a id="m081"></a>M081 | [`NPC_Jedi_PlayConfusionSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L163) | [`jkxJedi::ResistMindTrick`](../../src/game/jkx/ai/Jedi.cpp#L5242) |
| <a id="m082"></a>M082 | [`Jedi_Cloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L182), [`Jedi_Decloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L197) | [`jkxJedi::SetCloaked`](../../src/game/jkx/ai/Jedi.cpp#L385) |
| <a id="m083"></a>M083 | [`Jedi_CheckCloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L211) | [`jkxJedi::CheckCloak`](../../src/game/jkx/ai/Jedi.cpp#L401) |
| <a id="m084"></a>M084 | [`Jedi_Aggression`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L234) | [`jkxJedi::Aggression`](../../src/game/jkx/ai/Jedi.cpp#L610) |
| <a id="m085"></a>M085 | [`Jedi_AggressionErosion`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L271) | [`JediRoamAggression`](../../src/game/jkx/ai/JediTactics.h#L79), [`jkxJedi::UpdateGloat`](../../src/game/jkx/ai/Jedi.cpp#L1277) |
| <a id="m086"></a>M086 | [`NPC_Jedi_RateNewEnemy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L296) | [`jkxJedi::RateNewEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1326) |
| <a id="m087"></a>M087 | [`Jedi_BattleTaunt`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L339) | [`jkxJedi::BattleTaunt`](../../src/game/jkx/ai/Jedi.cpp#L5284) |
| <a id="m088"></a>M088 | [`Jedi_ClearPathToSpot`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L379) | [`jkxJedi::ClearPathToSpot`](../../src/game/jkx/ai/Jedi.cpp#L4636) |
| <a id="m089"></a>M089 | [`NPC_MoveDirClear`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L437) | [`jkxJedi::StrafeDestination`](../../src/game/jkx/ai/Jedi.cpp#L1545), [`jkxJedi::ClearPathToSpot`](../../src/game/jkx/ai/Jedi.cpp#L4636) |
| <a id="m090"></a>M090 | [`Jedi_HoldPosition`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L558), [`Jedi_Move`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L577), [`Jedi_Hunt`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L609) | [`jkxJedi::Hunt`](../../src/game/jkx/ai/Jedi.cpp#L5466), [`jkxJedi::MoveToEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1490), [`jkxJedi::TryJumpChase`](../../src/game/jkx/ai/Jedi.cpp#L4877) |
| <a id="m091"></a>M091 | [`Jedi_Retreat`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L656), [`Jedi_Advance`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L668) | [`jkxJedi::TryFootwork`](../../src/game/jkx/ai/Jedi.cpp#L1641) |
| <a id="m092"></a>M092 | [`Jedi_Strafe`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1098) | [`jkxJedi::RequestStrafe`](../../src/game/jkx/ai/Jedi.cpp#L1562), [`jkxJedi::ApplyStrafe`](../../src/game/jkx/ai/Jedi.cpp#L1592) |
| <a id="m093"></a>M093 | [`Jedi_AdjustSaberAnimLevel`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L682), [`Jedi_CheckDecreaseSaberAnimLevel`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L751) | [`jkxJedi::AdjustSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp#L2078), [`jkxJedi::CheckDecreaseSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp#L2170) |
| <a id="m094"></a>M094 | [`Jedi_CombatDistance`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L768) | [`jkxJedi::CombatDistance`](../../src/game/jkx/ai/Jedi.cpp#L5542), [`jkxJedi::Combat`](../../src/game/jkx/ai/Jedi.cpp#L5603), [`jkxJedi::EnemyDistance`](../../src/game/jkx/ai/Jedi.cpp#L595), [`jkxJedi::TryFootwork`](../../src/game/jkx/ai/Jedi.cpp#L1641) |
| <a id="m095"></a>M095 | [`Jedi_SetEnemyInfo`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2965) | [`PredictedEnemyPosition`](../../src/game/jkx/ai/Jedi.cpp#L585), [`jkxJedi::EnemyDistance`](../../src/game/jkx/ai/Jedi.cpp#L595) |
| <a id="m096"></a>M096 | [`Jedi_FaceEnemy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2998) | [`jkxJedi::FaceDuelOpponent`](../../src/game/jkx/ai/Jedi.cpp#L1435) |
| <a id="m097"></a>M097 | [`Jedi_DebounceDirectionChanges`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3052), [`Jedi_TimersApply`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3183) | [`jkxJedi::TimersApply`](../../src/game/jkx/ai/Jedi.cpp#L5586), [`jkxJedi::TryFootwork`](../../src/game/jkx/ai/Jedi.cpp#L1641), [`jkxJedi::ApplyStrafe`](../../src/game/jkx/ai/Jedi.cpp#L1592) |
| <a id="m098"></a>M098 | [`Jedi_CombatTimersUpdate`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3237) | [`jkxJedi::CombatTimersUpdate`](../../src/game/jkx/ai/Jedi.cpp#L5511), [`jkxJedi::ConsumeSaberEvents`](../../src/game/jkx/ai/Jedi.cpp#L2092), [`jkxJedi::Aggression`](../../src/game/jkx/ai/Jedi.cpp#L610) |
| <a id="m099"></a>M099 | [`Jedi_DodgeEvasion`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1188) | [`jkxJedi::DodgeEvasion`](../../src/game/jkx/ai/Jedi.cpp#L3249) |
| <a id="m100"></a>M100 | [`Jedi_CheckFlipEvasions`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1370) | [`jkxJedi::EvasionJumpClear`](../../src/game/jkx/ai/Jedi.cpp#L2619), [`jkxJedi::JumpOffRunningWall`](../../src/game/jkx/ai/Jedi.cpp#L2704), [`JediWallMove`](../../src/game/jkx/ai/JediTactics.h#L744), [`JediButterfly`](../../src/game/jkx/ai/JediTactics.h#L766) |
| <a id="m101"></a>M101 | [`Jedi_ReCalcParryTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1611) | [`jkxJedi::SetDefenseTimers`](../../src/game/jkx/ai/Jedi.cpp#L2565), [`JediReCalcParryTime`](../../src/game/jkx/ai/JediTactics.h#L226) |
| <a id="m102"></a>M102 | [`Jedi_QuickReactions`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1749) | [`jkxJedi::QuickReactions`](../../src/game/jkx/ai/Jedi.cpp#L2192) |
| <a id="m103"></a>M103 | [`Jedi_SaberBusy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1761) | [`JediSaberBusy`](../../src/game/jkx/ai/JediTactics.h#L515) |
| <a id="m104"></a>M104 | [`Jedi_SaberBlockGo`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1791), [`Jedi_SaberBlock`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2369) | [`jkxJedi::SaberBlockGo`](../../src/game/jkx/ai/Jedi.cpp#L2294), [`jkxJedi::ReadIncomingSwing`](../../src/game/jkx/ai/Jedi.cpp#L2201) |
| <a id="m105"></a>M105 | [`Jedi_EvasionSaber`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2593) | [`jkxJedi::EvasionSaber`](../../src/game/jkx/ai/Jedi.cpp#L3059), [`jkxJedi::SaberBlockGo`](../../src/game/jkx/ai/Jedi.cpp#L2294) |
| <a id="m106"></a>M106 | [`Jedi_FindEnemyInCone`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2888) | [`FindEnemyInCone`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1521) |
| <a id="m107"></a>M107 | [`Jedi_CombatIdle`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3437) | [`jkxJedi::CombatIdle`](../../src/game/jkx/ai/Jedi.cpp#L5336) |
| <a id="m108"></a>M108 | [`Jedi_AttackDecide`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3500) | [`jkxJedi::AttackDecide`](../../src/game/jkx/ai/Jedi.cpp#L1917), [`jkxJedi::CanCounter`](../../src/game/jkx/ai/Jedi.cpp#L1907) |
| <a id="m109"></a>M109 | [`Jedi_CheckEnemyMovement`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4066) | [`jkxJedi::CheckEnemyMovement`](../../src/game/jkx/ai/Jedi.cpp#L5372) |
| <a id="m110"></a>M110 | [`Jedi_Jump`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3634), [`Jedi_TryJump`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3880), [`Jedi_Jumping`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4017), [`Jedi_CheckJumps`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4186) | [`jkxJedi::TryJumpChase`](../../src/game/jkx/ai/Jedi.cpp#L4877), [`jkxJedi::JumpTrajectoryClear`](../../src/game/jkx/ai/Jedi.cpp#L2673), [`jkxJedi::JumpWithClearance`](../../src/game/jkx/ai/Jedi.cpp#L2862), [`jkxJedi::ApplyJumpCommand`](../../src/game/jkx/ai/Jedi.cpp#L2999), [`jkxJedi::Jumping`](../../src/game/jkx/ai/Jedi.cpp#L4697) |
| <a id="m111"></a>M111 | [`Jedi_Combat`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4299), [`Jedi_Attack`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4959), [`NPC_BSJedi_Default`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L5231) | [`jkxJedi::Combat`](../../src/game/jkx/ai/Jedi.cpp#L5603), [`jkxJedi::ThinkNPC`](../../src/game/jkx/ai/Jedi.cpp#L5746), [`jkxJedi::ReconsiderEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1216) |
| <a id="m112"></a>M112 | [`NPC_Jedi_Pain`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4498) | [`jkxJedi::Pain`](../../src/game/jkx/ai/Jedi.cpp#L813), [`jkxJedi::ReactToPainSource`](../../src/game/jkx/ai/Jedi.cpp#L848), [`jkxJedi::CheckPainActions`](../../src/game/jkx/ai/Jedi.cpp#L699) |
| <a id="m113"></a>M113 | [`Jedi_CheckDanger`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4579), [`Jedi_Patrol`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4691) | [`jkxJedi::CheckForEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1037), [`jkxJedi::ReconsiderEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1216) |
| <a id="m114"></a>M114 | [`Jedi_CheckAmbushPlayer`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4599), [`Jedi_WaitingAmbush`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4677) | [`jkxJedi::CheckAmbushPlayer`](../../src/game/jkx/ai/Jedi.cpp#L294) |
| <a id="m115"></a>M115 | [`Jedi_Ambush`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4666) | [`jkxJedi::ReleaseCeilingHold`](../../src/game/jkx/ai/Jedi.cpp#L334) |
| <a id="m116"></a>M116 | [`Jedi_CanPullBackSaber`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4845) | [`jkxJedi::RequestsHiltPickup`](../../src/game/jkx/ai/Jedi.cpp#L4370), [`jkxJedi::UpdateDroppedHilt`](../../src/game/jkx/ai/Jedi.cpp#L4380), [`jkxWeaponSaber::UpdateDroppedHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp#L932) |
| <a id="m117"></a>M117 | [`NPC_BSJedi_FollowLeader`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4872) | [`jkxJedi::FindFollowerEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1165), [`jkxJedi::FollowLeaderJump`](../../src/game/jkx/ai/Jedi.cpp#L4705) |

### Force interactions during duels

| ID | Outcast definition(s) | JKX implementation(s) |
|---|---|---|
| <a id="m118"></a>M118 | [`WP_ResistForcePush`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5431), [`WP_ForceKnockdown`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5491) | [`jkxJedi::ResistJediThrow`](../../src/game/jkx/ai/Jedi.cpp#L3751), [`jkxJedi::PlayThrowResistance`](../../src/game/jkx/ai/Jedi.cpp#L3815), [`jkxJedi::ReceiveForceThrow`](../../src/game/jkx/ai/Jedi.cpp#L3879) |
| <a id="m119"></a>M119 | [`G_Throw`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L308), [`ForceThrow`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5605) | [`ForceThrow`](../../src/game/Player.cpp#L185), [`jkxJedi::ApplyThrowVelocity`](../../src/game/jkx/ai/Jedi.cpp#L3893), [`jkxJedi::ReceiveForceThrow`](../../src/game/jkx/ai/Jedi.cpp#L3879) |
| <a id="m120"></a>M120 | [`ForceSpeed`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6557) | [`ForceSpeedScale`](../../src/game/jkx/weapon/ForceSpeed.h#L6), [`PlayerForceTimeScale`](../../src/game/jkx/weapon/ForceSpeed.h#L10) |
| <a id="m121"></a>M121 | [`ForceHeal`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6583) | [`idPlayer::UpdateJK2ForceHeal`](../../src/game/jkx/gamesys/PlayerForce.inl#L135), [`idPlayer::ForceHeal`](../../src/game/jkx/gamesys/PlayerForce.inl#L99) |
| <a id="m122"></a>M122 | [`ForceTelepathy`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6710), [`WP_CheckBreakControl`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6669) | [`idPlayer::ForceTelepathy`](../../src/game/jkx/gamesys/PlayerForce.inl#L280), [`jkxJedi::ResistMindTrick`](../../src/game/jkx/ai/Jedi.cpp#L5242) |
| <a id="m123"></a>M123 | [`ForceGrip`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6894) | [`idPlayer::UpdateJK2ForceGrip`](../../src/game/jkx/gamesys/PlayerForce.inl#L180), [`UpdateGripHold`](../../src/game/jkx/weapon/ForceGrip.h#L49), [`jkxJedi::BreakGrip`](../../src/game/jkx/ai/Jedi.cpp#L3655) |
| <a id="m124"></a>M124 | [`ForceLightning`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7112), [`ForceLightningDamage`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7166), [`ForceShootLightning`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7264) | [`idPlayer::UpdateJK2ForceLightning`](../../src/game/jkx/gamesys/PlayerForce.inl#L377), [`ForceLightningDamage`](../../src/game/jkx/weapon/ForceLightning.h#L21), [`ShootNarrowLightning`](../../src/game/jkx/weapon/ForceLightning.h#L60), [`ShootWideLightning`](../../src/game/jkx/weapon/ForceLightning.h#L91) |
| <a id="m125"></a>M125 | [`ForceJumpCharge`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7405), [`WP_GetVelocityForForceJump`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7440), [`ForceJump`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7510) | [`ExtendForceJump`](../../src/game/jkx/gamesys/ForceJump.inl#L79), [`jkxJedi::JumpWithClearance`](../../src/game/jkx/ai/Jedi.cpp#L2862) |
| <a id="m126"></a>M126 | [`WP_ForcePowerStart`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7662), [`WP_ForcePowerStop`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7790), [`WP_ForcePowerRun`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7968), [`WP_ForcePowersUpdate`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L8324) | [`jkxJedi::StartForcePower`](../../src/game/jkx/ai/Jedi.cpp#L3948), [`jkxJedi::EndForceChannel`](../../src/game/jkx/ai/Jedi.cpp#L4096), [`jkxJedi::UpdateForcePower`](../../src/game/jkx/ai/Jedi.cpp#L4132), [`idPlayer::UpdateJK2ForceBinding`](../../src/game/jkx/gamesys/PlayerForce.inl#L66) |
| <a id="m127"></a>M127 | [`PM_ForceJumpingUp`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L489), [`PM_CrashLand`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2514) | [`ExtendForceJump`](../../src/game/jkx/gamesys/ForceJump.inl#L79), [`LandFromJump`](../../src/game/jkx/gamesys/ForceJump.inl#L34) |
| <a id="m128"></a>M128 | [`PM_InKnockDown`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3699), [`PM_InKnockDownOnGround`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3716), [`PM_CrouchGetup`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3754), [`PM_GettingUpFromKnockDown`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3785) | [`KnockdownRecovery`](../../src/game/jkx/weapon/SaberMoveData.h#L330), [`UpdateParryFall`](../../src/game/jkx/weapon/WeaponSaber.cpp#L230) |
| <a id="m129"></a>M129 | [`PM_CheckForceUseButton`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L8393) | [`idPlayer::UseJK2ForceBinding`](../../src/game/jkx/gamesys/PlayerForce.inl#L41), [`idPlayer::ReleaseJK2ForceBinding`](../../src/game/jkx/gamesys/PlayerForce.inl#L60) |
| <a id="m130"></a>M130 | [`PM_AdjustAttackStates`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L8543) | [`jkxWeaponSaber::AdjustSaberAttackStates`](../../src/game/jkx/weapon/WeaponSaber.cpp#L370) |
| <a id="m131"></a>M131 | [`WP_ForcePowerRegenerate`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7615) | [`idPlayer::Move`](../../src/game/Player.cpp#L13182), [`jkxJedi::UpdateForcePower`](../../src/game/jkx/ai/Jedi.cpp#L4132) |
| <a id="m132"></a>M132 | [`WP_ForcePowerDrain`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7639) | [`SpendSaberThrowForce`](../../src/game/jkx/weapon/WeaponSaber.cpp#L748), [`ExtendForceJump`](../../src/game/jkx/gamesys/ForceJump.inl#L79), [`jkxJedi::UpdateForcePower`](../../src/game/jkx/ai/Jedi.cpp#L4132) |

### Other NPCs, missiles, level entities and HUD

| ID | Outcast definition(s) | JKX implementation(s) |
|---|---|---|
| <a id="m133"></a>M133 | [`NPC_CheckEnemyStealth`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L501) | [`jkxNPC::CheckEnemyStealth`](../../src/game/jkx/ai/NPC.cpp#L1657) |
| <a id="m134"></a>M134 | [`NPC_BSST_Attack`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L2399), [`NPC_BSEmplaced`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1656) | [`jkxNPC::EnemyInSaberDuel`](../../src/game/jkx/ai/NPC_Weapon.cpp#L865), [`jkxNPC::InfantryShotAvailable`](../../src/game/jkx/ai/NPC_Weapon.cpp#L889) |
| <a id="m135"></a>M135 | [`NPC_Surrender`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1333), [`NPC_CheckSurrender`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1357) | [`SurrenderToOpponent`](../../src/game/jkx/ai/SquadTactics.h#L21), [`jkxStormtrooper::CheckSurrender`](../../src/game/jkx/ai/Stormtrooper.cpp#L425), [`CanYieldWeapon`](../../src/game/jkx/ai/SquadTactics.h#L8) |
| <a id="m136"></a>M136 | [`AI_ValidateGroupMember`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L324), [`AI_RefreshGroup`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L709) | [`AllowsSquadWeapon`](../../src/game/jkx/ai/SquadTactics.h#L87), [`EnemyMorale`](../../src/game/jkx/ai/SquadTactics.h#L120) |
| <a id="m137"></a>M137 | [`ST_Commander`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1715) | [`jkxNPC::AssignManeuver`](../../src/game/jkx/ai/Squad.cpp#L561), [`UnderFirePointFlags`](../../src/game/jkx/ai/SquadTactics.h#L92), [`EnemyMorale`](../../src/game/jkx/ai/SquadTactics.h#L120) |
| <a id="m138"></a>M138 | [`NPC_BSFollowLeader`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L543) | [`jkxJedi::FindFollowerEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1165), [`jkxJedi::FollowLeaderJump`](../../src/game/jkx/ai/Jedi.cpp#L4705) |
| <a id="m139"></a>M139 | [`CG_DrawHUD`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L748), [`CG_DrawAmmo`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L344) | [`DrawClassicHud`](../../src/game/jkx/hud/ClassicHud.cpp#L55) |
| <a id="m140"></a>M140 | [`G_MissileImpact`](../../references/OpenJK/codeJK2/game/g_missile.cpp#L550), [`G_RunMissile`](../../references/OpenJK/codeJK2/game/g_missile.cpp#L1166) | [`idProjectile::Collide`](../../src/game/Projectile.cpp#L952), [`idProjectile::RedirectSaberBolt`](../../src/game/Projectile.cpp#L2085) |
| <a id="m141"></a>M141 | [`G_Damage`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4794) | [`idPlayer::DamageAtContact`](../../src/game/Player.cpp#L15338), [`ApplySaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1334), [`SaberDamage`](../../src/game/jkx/ai/GalakShield.h#L13) |
| <a id="m142"></a>M142 | [`SP_func_breakable`](../../references/OpenJK/codeJK2/game/g_breakable.cpp#L382) | [`PrepareCampaignRunners`](../../src/tools/q3converter/Q3Convert.cpp#L3003), [`WriteCollisionMap`](../../src/tools/q3converter/Q3Map.cpp#L1406) |

## Inventory coverage

The index includes C/C++ definitions (including inline and static functions) in dedicated saber/Jedi and severed-limb files, plus functions in mixed files with saber, Jedi, dismemberment, retail move/guard or saber-animation references. It includes adjacent Force helpers, converter functions, engine integration and declaration/data-only headers. The inventory used a C++ syntax tree plus a second signature scan for top-level definitions interrupted by preprocessor branches. Counts are source definitions, including overloads and conditional code. The shared OpenJK client/UI/renderer sources have their own index because compilation for both titles does not establish that Outcast calls a particular routine. Generic callees with no saber-specific role, Jedi Academy gameplay, multiplayer, generated map/animation output and retail asset binaries are outside the definition count.

**Index key.** An M-number is a reviewed functional pairing. “Calls” names a same-side dependency with a pairing and does not assign that pairing to its caller. A dash means no function-level equivalent was established here. Such entries include SDK glue, diagnostics, optional UI, enhancements and unresolved comparisons. A dash alone is not evidence that a gameplay feature is missing. Headers with declarations only are listed beside implementations; definitions carry the source links.

| Source set | Files | Definitions | Definitions with a reviewed pairing |
|---|---:|---:|---:|
| Outcast SP title source | 88 | 395 | 226 |
| openQ4 / JKX | 67 | 727 | 257 |
| OpenJK shared client, UI and renderer candidates | 15 | 63 | 0 |

## Outcast SP definition index

### [cgame/animtable.h](../../references/OpenJK/codeJK2/cgame/animtable.h)

Declaration, data table or other file-level reference.

### [cgame/cg_camera.cpp](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 77 | [`CGCam_Enable`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L77) | Calls [`WP_ForcePowerStop`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7790), [`WP_SaberCatch`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4233) |

### [cgame/cg_consolecmds.cpp](../../references/OpenJK/codeJK2/cgame/cg_consolecmds.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 97 | [`CG_ToggleBinoculars`](../../references/OpenJK/codeJK2/cgame/cg_consolecmds.cpp#L97) | — |
| 145 | [`CG_ToggleLAGoggles`](../../references/OpenJK/codeJK2/cgame/cg_consolecmds.cpp#L145) | — |

### [cgame/cg_draw.cpp](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 344 | [`CG_DrawAmmo`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L344) | [M139](#m139) |
| 748 | [`CG_DrawHUD`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L748) | [M139](#m139) |
| 1684 | [`CG_ScanForCrosshairEntity`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1684) | — |
| 2256 | [`CG_Draw2D`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L2256) | Calls [`CG_SaberClashFlare`](../../references/OpenJK/codeJK2/cgame/cg_view.cpp#L1511) |

### [cgame/cg_ents.cpp](../../references/OpenJK/codeJK2/cgame/cg_ents.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 174 | [`CG_AddRefEntWithTransportEffect`](../../references/OpenJK/codeJK2/cgame/cg_ents.cpp#L174) | — |
| 354 | [`CG_General`](../../references/OpenJK/codeJK2/cgame/cg_ents.cpp#L354) | Calls [`CG_AddSaberBlade`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4405), [`CG_CheckSaberInWater`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4373), [`CG_SaberHumSoundForEnt`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4079) |
| 856 | [`CG_Item`](../../references/OpenJK/codeJK2/cgame/cg_ents.cpp#L856) | — |
| 1875 | [`CG_Limb`](../../references/OpenJK/codeJK2/cgame/cg_ents.cpp#L1875) | [M061](#m061) |

### [cgame/cg_event.cpp](../../references/OpenJK/codeJK2/cgame/cg_event.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 90 | [`CG_ItemPickup`](../../references/OpenJK/codeJK2/cgame/cg_event.cpp#L90) | — |
| 258 | [`CG_EntityEvent`](../../references/OpenJK/codeJK2/cgame/cg_event.cpp#L258) | — |

### [cgame/cg_info.cpp](../../references/OpenJK/codeJK2/cgame/cg_info.cpp)

Declaration, data table or other file-level reference.

### [cgame/cg_local.h](../../references/OpenJK/codeJK2/cgame/cg_local.h)

Declaration, data table or other file-level reference.

### [cgame/cg_main.cpp](../../references/OpenJK/codeJK2/cgame/cg_main.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 485 | [`CG_GetCameraPos`](../../references/OpenJK/codeJK2/cgame/cg_main.cpp#L485) | — |
| 1729 | [`CG_Init`](../../references/OpenJK/codeJK2/cgame/cg_main.cpp#L1729) | — |

### [cgame/cg_media.h](../../references/OpenJK/codeJK2/cgame/cg_media.h)

Declaration, data table or other file-level reference.

### [cgame/cg_players.cpp](../../references/OpenJK/codeJK2/cgame/cg_players.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 1872 | [`CG_G2ClientSpineAngles`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L1872) | Calls [`PM_SpinningSaberAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4184) |
| 4053 | [`CG_GetPlayerLightLevel`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4053) | — |
| 4079 | [`CG_SaberHumSoundForEnt`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4079) | [M055](#m055) |
| 4116 | [`CG_StopWeaponSounds`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4116) | [M055](#m055) |
| 4190 | [`CG_DoSaber`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4190) | [M056](#m056) |
| 4287 | [`CG_CreateSaberMarks`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4287) | [M057](#m057) |
| 4373 | [`CG_CheckSaberInWater`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4373) | [M058](#m058) |
| 4405 | [`CG_AddSaberBlade`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4405) | [M056](#m056) |
| 4782 | [`CG_Player`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4782) | Calls [`CG_AddSaberBlade`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4405), [`CG_CheckSaberInWater`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4373), [`CG_StopWeaponSounds`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4116) |

### [cgame/cg_predict.cpp](../../references/OpenJK/codeJK2/cgame/cg_predict.cpp)

Declaration, data table or other file-level reference.

### [cgame/cg_scoreboard.cpp](../../references/OpenJK/codeJK2/cgame/cg_scoreboard.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 158 | [`CG_MissionCompletion`](../../references/OpenJK/codeJK2/cgame/cg_scoreboard.cpp#L158) | — |

### [cgame/cg_view.cpp](../../references/OpenJK/codeJK2/cgame/cg_view.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 705 | [`CG_OffsetThirdPersonView`](../../references/OpenJK/codeJK2/cgame/cg_view.cpp#L705) | — |
| 1008 | [`CG_OffsetFirstPersonView`](../../references/OpenJK/codeJK2/cgame/cg_view.cpp#L1008) | Calls [`PM_InKnockDown`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3699) |
| 1511 | [`CG_SaberClashFlare`](../../references/OpenJK/codeJK2/cgame/cg_view.cpp#L1511) | [M059](#m059) |
| 1570 | [`CG_CalcViewValues`](../../references/OpenJK/codeJK2/cgame/cg_view.cpp#L1570) | — |
| 1819 | [`CG_DrawActiveFrame`](../../references/OpenJK/codeJK2/cgame/cg_view.cpp#L1819) | Calls [`CG_AddViewWeapon`](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L895) |

### [cgame/cg_weapons.cpp](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 47 | [`CG_RegisterWeapon`](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L47) | — |
| 895 | [`CG_AddViewWeapon`](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L895) | [M060](#m060) |
| 1266 | [`CG_WeaponCheck`](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L1266) | — |
| 2027 | [`CG_WeaponSelectable`](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L2027) | — |
| 2384 | [`CG_Weapon_f`](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L2384) | — |
| 2597 | [`CG_FireWeapon`](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L2597) | — |

### [game/AI_Default.cpp](../../references/OpenJK/codeJK2/game/AI_Default.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 326 | [`NPC_BSStandAndShoot`](../../references/OpenJK/codeJK2/game/AI_Default.cpp#L326) | — |
| 525 | [`NPC_BSPointShoot`](../../references/OpenJK/codeJK2/game/AI_Default.cpp#L525) | — |

### [game/AI_GalakMech.cpp](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 595 | [`NPC_BSGM_Attack`](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp#L595) | Calls [`G_Damage`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4794) |

### [game/AI_Grenadier.cpp](../../references/OpenJK/codeJK2/game/AI_Grenadier.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 479 | [`NPC_BSGrenadier_Attack`](../../references/OpenJK/codeJK2/game/AI_Grenadier.cpp#L479) | — |

### [game/AI_ImperialProbe.cpp](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 288 | [`ImperialProbe_FireBlaster`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L288) | — |

### [game/AI_Jedi.cpp](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 30 | [`DuelTraceEnabled`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L30) | — |
| 105 | [`NPC_ShadowTrooper_Precache`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L105) | [M078](#m078) |
| 112 | [`Jedi_ClearTimers`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L112) | [M077](#m077) |
| 137 | [`Jedi_PlayBlockedPushSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L137) | [M079](#m079) |
| 150 | [`Jedi_PlayDeflectSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L150) | [M080](#m080) |
| 163 | [`NPC_Jedi_PlayConfusionSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L163) | [M081](#m081) |
| 182 | [`Jedi_Cloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L182) | [M082](#m082) |
| 197 | [`Jedi_Decloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L197) | [M082](#m082) |
| 211 | [`Jedi_CheckCloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L211) | [M083](#m083) |
| 234 | [`Jedi_Aggression`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L234) | [M084](#m084) |
| 271 | [`Jedi_AggressionErosion`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L271) | [M085](#m085) |
| 296 | [`NPC_Jedi_RateNewEnemy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L296) | [M086](#m086) |
| 339 | [`Jedi_BattleTaunt`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L339) | [M087](#m087) |
| 379 | [`Jedi_ClearPathToSpot`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L379) | [M088](#m088) |
| 437 | [`NPC_MoveDirClear`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L437) | [M089](#m089) |
| 558 | [`Jedi_HoldPosition`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L558) | [M090](#m090) |
| 577 | [`Jedi_Move`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L577) | [M090](#m090) |
| 609 | [`Jedi_Hunt`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L609) | [M090](#m090) |
| 656 | [`Jedi_Retreat`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L656) | [M091](#m091) |
| 668 | [`Jedi_Advance`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L668) | [M091](#m091) |
| 682 | [`Jedi_AdjustSaberAnimLevel`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L682) | [M093](#m093) |
| 751 | [`Jedi_CheckDecreaseSaberAnimLevel`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L751) | [M093](#m093) |
| 768 | [`Jedi_CombatDistance`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L768) | [M094](#m094) |
| 1098 | [`Jedi_Strafe`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1098) | [M092](#m092) |
| 1188 | [`Jedi_DodgeEvasion`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1188) | [M099](#m099) |
| 1370 | [`Jedi_CheckFlipEvasions`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1370) | [M100](#m100) |
| 1611 | [`Jedi_ReCalcParryTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1611) | [M101](#m101) |
| 1749 | [`Jedi_QuickReactions`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1749) | [M102](#m102) |
| 1761 | [`Jedi_SaberBusy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1761) | [M103](#m103) |
| 1791 | [`Jedi_SaberBlockGo`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1791) | [M104](#m104) |
| 2369 | [`Jedi_SaberBlock`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2369) | [M104](#m104) |
| 2593 | [`Jedi_EvasionSaber`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2593) | [M105](#m105) |
| 2888 | [`Jedi_FindEnemyInCone`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2888) | [M106](#m106) |
| 2965 | [`Jedi_SetEnemyInfo`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2965) | [M095](#m095) |
| 2998 | [`Jedi_FaceEnemy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2998) | [M096](#m096) |
| 3052 | [`Jedi_DebounceDirectionChanges`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3052) | [M097](#m097) |
| 3183 | [`Jedi_TimersApply`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3183) | [M097](#m097) |
| 3237 | [`Jedi_CombatTimersUpdate`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3237) | [M098](#m098) |
| 3437 | [`Jedi_CombatIdle`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3437) | [M107](#m107) |
| 3500 | [`Jedi_AttackDecide`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3500) | [M108](#m108) |
| 3634 | [`Jedi_Jump`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3634) | [M110](#m110) |
| 3880 | [`Jedi_TryJump`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3880) | [M110](#m110) |
| 4017 | [`Jedi_Jumping`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4017) | [M110](#m110) |
| 4066 | [`Jedi_CheckEnemyMovement`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4066) | [M109](#m109) |
| 4186 | [`Jedi_CheckJumps`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4186) | [M110](#m110) |
| 4299 | [`Jedi_Combat`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4299) | [M111](#m111) |
| 4498 | [`NPC_Jedi_Pain`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4498) | [M112](#m112) |
| 4579 | [`Jedi_CheckDanger`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4579) | [M113](#m113) |
| 4599 | [`Jedi_CheckAmbushPlayer`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4599) | [M114](#m114) |
| 4666 | [`Jedi_Ambush`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4666) | [M115](#m115) |
| 4677 | [`Jedi_WaitingAmbush`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4677) | [M114](#m114) |
| 4691 | [`Jedi_Patrol`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4691) | [M113](#m113) |
| 4845 | [`Jedi_CanPullBackSaber`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4845) | [M116](#m116) |
| 4872 | [`NPC_BSJedi_FollowLeader`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4872) | [M117](#m117) |
| 4959 | [`Jedi_Attack`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4959) | [M111](#m111) |
| 5231 | [`NPC_BSJedi_Default`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L5231) | [M111](#m111) |

### [game/AI_Mark1.cpp](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 141 | [`Mark1Dead_FireRocket`](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L141) | — |
| 186 | [`Mark1Dead_FireBlaster`](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L186) | — |
| 439 | [`Mark1_FireBlaster`](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L439) | — |
| 569 | [`Mark1_FireRocket`](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L569) | — |

### [game/AI_Mark2.cpp](../../references/OpenJK/codeJK2/game/AI_Mark2.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 158 | [`Mark2_FireBlaster`](../../references/OpenJK/codeJK2/game/AI_Mark2.cpp#L158) | — |

### [game/AI_Remote.cpp](../../references/OpenJK/codeJK2/game/AI_Remote.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 253 | [`Remote_Fire`](../../references/OpenJK/codeJK2/game/AI_Remote.cpp#L253) | — |

### [game/AI_Seeker.cpp](../../references/OpenJK/codeJK2/game/AI_Seeker.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 273 | [`Seeker_Fire`](../../references/OpenJK/codeJK2/game/AI_Seeker.cpp#L273) | — |

### [game/AI_Sentry.cpp](../../references/OpenJK/codeJK2/game/AI_Sentry.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 130 | [`Sentry_Fire`](../../references/OpenJK/codeJK2/game/AI_Sentry.cpp#L130) | — |

### [game/AI_Stormtrooper.cpp](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 501 | [`NPC_CheckEnemyStealth`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L501) | [M133](#m133) |
| 1715 | [`ST_Commander`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1715) | [M137](#m137) |
| 2399 | [`NPC_BSST_Attack`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L2399) | [M134](#m134) |

### [game/AI_Utils.cpp](../../references/OpenJK/codeJK2/game/AI_Utils.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 324 | [`AI_ValidateGroupMember`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L324) | [M136](#m136) |
| 709 | [`AI_RefreshGroup`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L709) | [M136](#m136) |

### [game/NPC.cpp](../../references/OpenJK/codeJK2/game/NPC.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 89 | [`CorpsePhysics`](../../references/OpenJK/codeJK2/game/NPC.cpp#L89) | — |
| 151 | [`NPC_RemoveBody`](../../references/OpenJK/codeJK2/game/NPC.cpp#L151) | — |
| 1622 | [`NPC_RunBehavior`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1622) | [M076](#m076) |
| 1775 | [`NPC_ExecuteBState`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1775) | [M076](#m076) |
| 1993 | [`NPC_Think`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1993) | Calls [`NPC_ExecuteBState`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1775) |
| 2130 | [`NPC_InitAI`](../../references/OpenJK/codeJK2/game/NPC.cpp#L2130) | — |

### [game/NPC_behavior.cpp](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 543 | [`NPC_BSFollowLeader`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L543) | [M138](#m138) |
| 1333 | [`NPC_Surrender`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1333) | [M135](#m135) |
| 1357 | [`NPC_CheckSurrender`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1357) | [M135](#m135) |
| 1656 | [`NPC_BSEmplaced`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1656) | [M134](#m134) |

### [game/NPC_combat.cpp](../../references/OpenJK/codeJK2/game/NPC_combat.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 147 | [`G_AttackDelay`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L147) | — |
| 347 | [`G_SetEnemy`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L347) | Calls [`G_CreateG2AttachedWeaponModel`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L265), [`NPC_Jedi_RateNewEnemy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L296) |
| 564 | [`ChangeWeapon`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L564) | — |
| 817 | [`NPC_ChangeWeapon`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L817) | Calls [`G_CreateG2AttachedWeaponModel`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L265) |
| 1196 | [`NPC_AttackDebounceForWeapon`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L1196) | — |
| 1235 | [`NPC_MaxDistSquaredForWeapon`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L1235) | — |
| 1324 | [`NPC_EnemyTooFar`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L1324) | — |
| 2332 | [`IdealDistance`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2332) | — |

### [game/NPC_reactions.cpp](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 69 | [`NPC_CheckAttacker`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L69) | — |
| 219 | [`NPC_ChoosePainAnimation`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L219) | Calls [`G_CheckForStrongAttackMomentum`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4183), [`PM_InKnockDown`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3699), [`PM_SaberInSpecialAttack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L587) |
| 976 | [`NPC_Use`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L976) | Calls [`Jedi_Ambush`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4666), [`Jedi_WaitingAmbush`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4677) |

### [game/NPC_spawn.cpp](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 90 | [`NPC_PainFunc`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L90) | — |
| 191 | [`NPC_SetMiscDefaultData`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L191) | [M077](#m077) |
| 401 | [`NPC_WeaponsForTeam`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L401) | — |
| 624 | [`NPC_SetWeapons`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L624) | — |
| 1722 | [`SP_NPC_Kyle`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1722) | Calls [`WP_SetSaberModel`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L365) |
| 1766 | [`SP_NPC_Luke`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1766) | [M075](#m075) |
| 1796 | [`SP_NPC_Tavion`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1796) | [M075](#m075) |
| 1850 | [`SP_NPC_Desann`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1850) | [M075](#m075) |
| 1901 | [`SP_NPC_Jedi`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1901) | [M075](#m075) |
| 2331 | [`SP_NPC_Reborn`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2331) | [M075](#m075) |
| 2368 | [`SP_NPC_ShadowTrooper`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2368) | [M075](#m075) |
| 2792 | [`NPC_Spawn_f`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2792) | Calls [`NPC_ShadowTrooper_Precache`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L105) |

### [game/NPC_stats.cpp](../../references/OpenJK/codeJK2/game/NPC_stats.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 215 | [`TranslateSaberColor`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L215) | — |
| 672 | [`NPC_PrecacheWeapons`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L672) | — |
| 1061 | [`NPC_ParseParms`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L1061) | — |

### [game/NPC_utils.cpp](../../references/OpenJK/codeJK2/game/NPC_utils.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 209 | [`NPC_UpdateAngles`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L209) | — |

### [game/Q3_Interface.cpp](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 1494 | [`Blocked_Mover`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L1494) | Calls [`G_Damage`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4794) |
| 3311 | [`Q3_SetWeapon`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L3311) | Calls [`G_CreateG2AttachedWeaponModel`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L265), [`WP_SaberInitBladeData`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L406) |
| 5317 | [`Q3_SetDismemberable`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L5317) | — |
| 6258 | [`Q3_SetSaberActive`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L6258) | [M073](#m073) |
| 6529 | [`Q3_Set`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L6529) | Calls [`Q3_SetSaberActive`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L6258) |
| 7730 | [`Q3_RemoveEnt`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L7730) | — |
| 7896 | [`Q3_GetFloat`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L7896) | — |

### [game/Q3_Interface.h](../../references/OpenJK/codeJK2/game/Q3_Interface.h)

Declaration, data table or other file-level reference.

### [game/anims.h](../../references/OpenJK/codeJK2/game/anims.h)

Declaration, data table or other file-level reference.

### [game/b_local.h](../../references/OpenJK/codeJK2/game/b_local.h)

Declaration, data table or other file-level reference.

### [game/bg_misc.cpp](../../references/OpenJK/codeJK2/game/bg_misc.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 557 | [`PlayerStateToEntityState`](../../references/OpenJK/codeJK2/game/bg_misc.cpp#L557) | — |

### [game/bg_pangles.cpp](../../references/OpenJK/codeJK2/game/bg_pangles.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 111 | [`PM_AdjustAngleForWallRun`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L111) | [M071](#m071) |
| 215 | [`PM_AdjustAnglesForSpinningFlip`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L215) | [M067](#m067) |
| 302 | [`PM_AdjustAnglesForBackAttack`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L302) | [M068](#m068) |
| 342 | [`PM_AdjustAnglesForSaberLock`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L342) | [M036](#m036) |

### [game/bg_panimate.cpp](../../references/OpenJK/codeJK2/game/bg_panimate.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 320 | [`PM_VelocityForSaberMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L320) | [M014](#m014) |
| 393 | [`PM_VelocityForBlockedMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L393) | [M014](#m014) |
| 427 | [`PM_AnimLevelForSaberAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L427) | [M013](#m013) |
| 452 | [`PM_PowerLevelForSaberAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L452) | [M013](#m013) |
| 514 | [`PM_InAnimForSaberMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L514) | [M015](#m015) |
| 574 | [`PM_SaberInIdle`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L574) | [M018](#m018) |
| 587 | [`PM_SaberInSpecialAttack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L587) | [M017](#m017) |
| 606 | [`PM_SaberInAttack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L606) | [M018](#m018) |
| 626 | [`PM_SaberInTransition`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L626) | [M018](#m018) |
| 634 | [`PM_SaberInStart`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L634) | [M018](#m018) |
| 642 | [`PM_SaberInReturn`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L642) | [M018](#m018) |
| 650 | [`PM_SaberInTransitionAny`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L650) | [M019](#m019) |
| 666 | [`PM_SaberInBounce`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L666) | [M018](#m018) |
| 678 | [`PM_SaberInBrokenParry`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L678) | [M020](#m020) |
| 690 | [`PM_SaberInDeflect`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L690) | [M018](#m018) |
| 698 | [`PM_SaberInParry`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L698) | [M018](#m018) |
| 706 | [`PM_SaberInKnockaway`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L706) | [M018](#m018) |
| 714 | [`PM_SaberInReflect`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L714) | [M018](#m018) |
| 723 | [`PM_SaberInSpecial`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L723) | [M018](#m018) |
| 739 | [`PM_BrokenParryForAttack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L739) | [M021](#m021) |
| 774 | [`PM_BrokenParryForParry`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L774) | [M021](#m021) |
| 810 | [`PM_KnockawayForParry`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L810) | [M022](#m022) |
| 836 | [`PM_SaberBounceForAttack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L836) | [M023](#m023) |
| 866 | [`PM_AttackMoveForQuad`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L866) | [M012](#m012) |
| 980 | [`PM_SaberAttackChainAngle`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L980) | [M010](#m010) |
| 989 | [`PM_SaberKataDone`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L989) | [M010](#m010) |
| 1055 | [`PM_CheckEnemyInBack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1055) | [M006](#m006) |
| 1094 | [`PM_PickBackStab`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1094) | [M006](#m006) |
| 1137 | [`PM_AttackForEnemyPos`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1137) | [M005](#m005) |
| 1320 | [`PM_SaberLungeAttackMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1320) | [M007](#m007) |
| 1335 | [`PM_SaberJumpAttackMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1335) | [M008](#m008) |
| 1355 | [`PM_SaberFlipOverAttackMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1355) | [M009](#m009) |
| 1408 | [`PM_SaberAttackForMovement`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1408) | [M004](#m004) |
| 1679 | [`PM_SaberAnimTransitionAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1679) | [M011](#m011) |
| 2112 | [`PM_SaberStartTransAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2112) | [M011](#m011) |
| 2221 | [`PM_SetAnimFinal`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2221) | [M016](#m016) |
| 2767 | [`PM_TorsoAnimLightsaber`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2767) | [M016](#m016) |
| 3015 | [`PM_TorsoAnimation`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L3015) | [M016](#m016) |
| 3700 | [`PM_GetTurnAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L3700) | — |
| 3772 | [`PM_TurnAnimForLegsAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L3772) | — |
| 3960 | [`PM_InDeathAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L3960) | — |

### [game/bg_pmove.cpp](../../references/OpenJK/codeJK2/game/bg_pmove.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 455 | [`PM_InSpecialJump`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L455) | [M017](#m017) |
| 489 | [`PM_ForceJumpingUp`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L489) | [M127](#m127) |
| 543 | [`PM_JumpForDir`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L543) | [M070](#m070) |
| 600 | [`PM_CheckJump`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L600) | [M069](#m069) |
| 1477 | [`PM_WaterMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1477) | Calls [`PM_CheckJump`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L600) |
| 1735 | [`PM_AirMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1735) | Calls [`PM_CheckJump`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L600) |
| 2175 | [`PM_DamageForDelta`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2175) | — |
| 2293 | [`PM_GetLandingAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2293) | [M069](#m069) |
| 2370 | [`PM_TryRoll`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2370) | Calls [`PM_SaberInAttack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L606), [`PM_SaberInSpecialAttack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L587), [`PM_SaberInStart`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L634) |
| 2514 | [`PM_CrashLand`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2514) | [M127](#m127) |
| 2810 | [`PM_ForceJumpAnimForJumpAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2810) | [M070](#m070) |
| 2860 | [`PM_GroundTraceMissed`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2860) | Calls [`PM_ForceJumpAnimForJumpAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2810), [`PM_InSpecialJump`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L455) |
| 3443 | [`PM_CheckDuck`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3443) | Calls [`PM_GettingUpFromKnockDown`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3785), [`PM_InKnockDown`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3699) |
| 3604 | [`PM_SaberLockAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3604) | [M037](#m037) |
| 3645 | [`PM_InSaberAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3645) | — |
| 3699 | [`PM_InKnockDown`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3699) | [M128](#m128) |
| 3716 | [`PM_InKnockDownOnGround`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3716) | [M128](#m128) |
| 3754 | [`PM_CrouchGetup`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3754) | [M128](#m128) |
| 3785 | [`PM_GettingUpFromKnockDown`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3785) | [M128](#m128) |
| 4184 | [`PM_SpinningSaberAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4184) | [M017](#m017) |
| 4251 | [`PM_SpinningAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4251) | Calls [`PM_SpinningSaberAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4184) |
| 4512 | [`PM_AdjustStandAnimForSlope`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4512) | — |
| 4862 | [`PM_Footsteps`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4862) | Calls [`PM_ForceJumpingUp`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L489), [`PM_InKnockDown`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3699), [`PM_SaberInBrokenParry`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L678) |
| 5508 | [`PM_BeginWeaponChange`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5508) | [M072](#m072) |
| 5596 | [`PM_FinishWeaponChange`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5596) | [M072](#m072) |
| 5716 | [`PM_SetSaberMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5716) | [M002](#m002) |
| 5930 | [`PM_NPCSaberAttackFromQuad`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5930) | [M003](#m003) |
| 6059 | [`PM_SaberMoveQuadrantForMovement`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6059) | [M004](#m004) |
| 6109 | [`PM_SetAnimFrame`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6109) | [M036](#m036) |
| 6133 | [`PM_SaberLockWinAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6133) | [M040](#m040) |
| 6199 | [`PM_SaberLockLoseAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6199) | [M040](#m040) |
| 6307 | [`PM_SaberLockBreak`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6307) | [M041](#m041) |
| 6406 | [`G_SaberLockStrength`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6406) | [M039](#m039) |
| 6426 | [`PM_SaberLocked`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6426) | [M038](#m038) |
| 6704 | [`PM_WeaponLightsaber`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6704) | [M001](#m001) |
| 7956 | [`PM_Weapon`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L7956) | Calls [`PM_BeginWeaponChange`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5508), [`PM_FinishWeaponChange`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5596), [`PM_InKnockDown`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3699) |
| 8393 | [`PM_CheckForceUseButton`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L8393) | [M129](#m129) |
| 8502 | [`PM_SetSpecialMoveValues`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L8502) | — |
| 8543 | [`PM_AdjustAttackStates`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L8543) | [M130](#m130) |

### [game/bg_public.h](../../references/OpenJK/codeJK2/game/bg_public.h)

Declaration, data table or other file-level reference.

### [game/g_active.cpp](../../references/OpenJK/codeJK2/game/g_active.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 305 | [`G_ChooseLookEnemy`](../../references/OpenJK/codeJK2/game/g_active.cpp#L305) | [M066](#m066) |
| 588 | [`DoImpact`](../../references/OpenJK/codeJK2/game/g_active.cpp#L588) | Calls [`G_Damage`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4794) |
| 1078 | [`G_MatchPlayerWeapon`](../../references/OpenJK/codeJK2/game/g_active.cpp#L1078) | Calls [`G_CreateG2AttachedWeaponModel`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L265), [`WP_SaberInitBladeData`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L406) |
| 1241 | [`ClientEvents`](../../references/OpenJK/codeJK2/game/g_active.cpp#L1241) | Calls [`WP_SaberDamageTrace`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2517), [`WP_SaberUpdateOldBladeData`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L535) |
| 1327 | [`G_CheckClampUcmd`](../../references/OpenJK/codeJK2/game/g_active.cpp#L1327) | Calls [`PM_AdjustAngleForWallRun`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L111), [`PM_AdjustAnglesForBackAttack`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L302), [`PM_AdjustAnglesForSaberLock`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L342) |
| 1681 | [`ExitEmplacedWeapon`](../../references/OpenJK/codeJK2/game/g_active.cpp#L1681) | Calls [`G_CreateG2AttachedWeaponModel`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L265) |
| 1983 | [`ClientThink_real`](../../references/OpenJK/codeJK2/game/g_active.cpp#L1983) | Calls [`G_ChooseLookEnemy`](../../references/OpenJK/codeJK2/game/g_active.cpp#L305), [`G_Damage`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4794), [`PM_AdjustAnglesForSpinningFlip`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L215) |
| 2913 | [`ClientThink`](../../references/OpenJK/codeJK2/game/g_active.cpp#L2913) | Calls [`PM_CheckForceUseButton`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L8393) |

### [game/g_breakable.cpp](../../references/OpenJK/codeJK2/game/g_breakable.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 382 | [`SP_func_breakable`](../../references/OpenJK/codeJK2/game/g_breakable.cpp#L382) | [M142](#m142) |

### [game/g_client.cpp](../../references/OpenJK/codeJK2/game/g_client.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 54 | [`SP_info_player_deathmatch`](../../references/OpenJK/codeJK2/game/g_client.cpp#L54) | — |
| 689 | [`Player_RestoreFromPrevLevel`](../../references/OpenJK/codeJK2/game/g_client.cpp#L689) | — |
| 806 | [`G_StandardHumanoid`](../../references/OpenJK/codeJK2/game/g_client.cpp#L806) | — |
| 1341 | [`G_PilotXWing`](../../references/OpenJK/codeJK2/game/g_client.cpp#L1341) | — |
| 1519 | [`ClientSpawn`](../../references/OpenJK/codeJK2/game/g_client.cpp#L1519) | Calls [`G_CreateG2AttachedWeaponModel`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L265), [`WP_SaberInitBladeData`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L406) |

### [game/g_cmds.cpp](../../references/OpenJK/codeJK2/game/g_cmds.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 995 | [`G_Victory`](../../references/OpenJK/codeJK2/game/g_cmds.cpp#L995) | — |

### [game/g_combat.cpp](../../references/OpenJK/codeJK2/game/g_combat.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 114 | [`TossClientItems`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L114) | Calls [`WP_SaberLose`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4197) |
| 351 | [`G_CheckVictoryScript`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L351) | — |
| 767 | [`G_JediInRoom`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L767) | — |
| 810 | [`G_GetHitLocFromSurfName`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L810) | [M063](#m063) |
| 1520 | [`LimbThink`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L1520) | [M061](#m061) |
| 1780 | [`G_Dismember`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L1780) | [M061](#m061) |
| 2077 | [`G_Dismemberable`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L2077) | [M062](#m062) |
| 2129 | [`G_Dismemberable2`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L2129) | [M062](#m062) |
| 2149 | [`G_DoDismemberment`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L2149) | Calls [`G_Dismember`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L1780), [`G_Dismemberable2`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L2129) |
| 3335 | [`player_die`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L3335) | Calls [`Jedi_WaitingAmbush`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4677), [`PM_InKnockDown`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3699) |
| 4183 | [`G_CheckForStrongAttackMomentum`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4183) | [M064](#m064) |
| 4213 | [`PlayerPain`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4213) | [M065](#m065) |
| 4382 | [`G_Knockdown`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4382) | Calls [`PM_InKnockDown`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3699), [`PM_SpinningSaberAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4184) |
| 4664 | [`G_TrackWeaponUsage`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4664) | — |
| 4794 | [`G_Damage`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4794) | [M141](#m141) |

### [game/g_functions.cpp](../../references/OpenJK/codeJK2/game/g_functions.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 186 | [`GEntity_BlockedFunc`](../../references/OpenJK/codeJK2/game/g_functions.cpp#L186) | — |

### [game/g_functions.h](../../references/OpenJK/codeJK2/game/g_functions.h)

Declaration, data table or other file-level reference.

### [game/g_itemLoad.cpp](../../references/OpenJK/codeJK2/game/g_itemLoad.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 86 | [`IT_Name`](../../references/OpenJK/codeJK2/game/g_itemLoad.cpp#L86) | — |
| 297 | [`IT_Tag`](../../references/OpenJK/codeJK2/game/g_itemLoad.cpp#L297) | — |

### [game/g_items.cpp](../../references/OpenJK/codeJK2/game/g_items.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 252 | [`Pickup_Weapon`](../../references/OpenJK/codeJK2/game/g_items.cpp#L252) | Calls [`G_CreateG2AttachedWeaponModel`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L265), [`WP_SaberInitBladeData`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L406) |

### [game/g_items.h](../../references/OpenJK/codeJK2/game/g_items.h)

Declaration, data table or other file-level reference.

### [game/g_local.h](../../references/OpenJK/codeJK2/game/g_local.h)

Declaration, data table or other file-level reference.

### [game/g_main.cpp](../../references/OpenJK/codeJK2/game/g_main.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 196 | [`G_DynamicMusicUpdate`](../../references/OpenJK/codeJK2/game/g_main.cpp#L196) | — |
| 555 | [`G_InitCvars`](../../references/OpenJK/codeJK2/game/g_main.cpp#L555) | — |
| 910 | [`G_CheckSpecialPersistentEvents`](../../references/OpenJK/codeJK2/game/g_main.cpp#L910) | — |
| 1172 | [`G_PlayerGuiltDeath`](../../references/OpenJK/codeJK2/game/g_main.cpp#L1172) | — |

### [game/g_missile.cpp](../../references/OpenJK/codeJK2/game/g_missile.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 135 | [`G_ReflectMissile`](../../references/OpenJK/codeJK2/game/g_missile.cpp#L135) | [M054](#m054) |
| 353 | [`G_BounceMissile`](../../references/OpenJK/codeJK2/game/g_missile.cpp#L353) | — |
| 444 | [`G_MissileImpacted`](../../references/OpenJK/codeJK2/game/g_missile.cpp#L444) | Calls [`G_Damage`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4794) |
| 550 | [`G_MissileImpact`](../../references/OpenJK/codeJK2/game/g_missile.cpp#L550) | [M140](#m140) |
| 910 | [`G_RollMissile`](../../references/OpenJK/codeJK2/game/g_missile.cpp#L910) | Calls [`G_MissileImpact`](../../references/OpenJK/codeJK2/game/g_missile.cpp#L550) |
| 1166 | [`G_RunMissile`](../../references/OpenJK/codeJK2/game/g_missile.cpp#L1166) | [M140](#m140) |

### [game/g_mover.cpp](../../references/OpenJK/codeJK2/game/g_mover.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 1142 | [`Blocked_Door`](../../references/OpenJK/codeJK2/game/g_mover.cpp#L1142) | Calls [`G_Damage`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4794) |

### [game/g_nav.cpp](../../references/OpenJK/codeJK2/game/g_nav.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 540 | [`NAV_TestBypass`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L540) | — |
| 574 | [`NAV_Bypass`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L574) | — |
| 681 | [`NAV_ResolveBlock`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L681) | — |
| 700 | [`NAV_TrueCollision`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L700) | — |
| 809 | [`NAV_ResolveEntityCollision`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L809) | — |
| 951 | [`NAV_TestBestNode`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L951) | — |

### [game/g_navnew.cpp](../../references/OpenJK/codeJK2/game/g_navnew.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 243 | [`NAVNEW_SidestepBlocker`](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L243) | — |
| 368 | [`NAVNEW_Bypass`](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L368) | — |
| 405 | [`NAVNEW_CheckDoubleBlock`](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L405) | — |
| 420 | [`NAVNEW_ResolveEntityCollision`](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L420) | — |
| 594 | [`NAVNEW_MoveToGoal`](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L594) | — |

### [game/g_public.h](../../references/OpenJK/codeJK2/game/g_public.h)

Declaration, data table or other file-level reference.

### [game/g_savegame.cpp](../../references/OpenJK/codeJK2/game/g_savegame.cpp)

Declaration, data table or other file-level reference.

### [game/g_session.cpp](../../references/OpenJK/codeJK2/game/g_session.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 46 | [`G_WriteClientSessionData`](../../references/OpenJK/codeJK2/game/g_session.cpp#L46) | — |
| 112 | [`G_ReadSessionData`](../../references/OpenJK/codeJK2/game/g_session.cpp#L112) | — |

### [game/g_shared.h](../../references/OpenJK/codeJK2/game/g_shared.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 564 | [`sg_export`](../../references/OpenJK/codeJK2/game/g_shared.h#L564) | — |
| 583 | [`sg_import`](../../references/OpenJK/codeJK2/game/g_shared.h#L583) | — |
| 806 | [`sg_export`](../../references/OpenJK/codeJK2/game/g_shared.h#L806) | — |
| 868 | [`sg_import`](../../references/OpenJK/codeJK2/game/g_shared.h#L868) | — |

### [game/g_svcmds.cpp](../../references/OpenJK/codeJK2/game/g_svcmds.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 178 | [`G_GetSelfForPlayerCmd`](../../references/OpenJK/codeJK2/game/g_svcmds.cpp#L178) | — |
| 193 | [`Svcmd_SaberColor_f`](../../references/OpenJK/codeJK2/game/g_svcmds.cpp#L193) | — |
| 298 | [`Svcmd_SaberAttackCycle_f`](../../references/OpenJK/codeJK2/game/g_svcmds.cpp#L298) | [M074](#m074) |
| 383 | [`Svcmd_SetForceAll_f`](../../references/OpenJK/codeJK2/game/g_svcmds.cpp#L383) | — |
| 391 | [`Svcmd_SetSaberAll_f`](../../references/OpenJK/codeJK2/game/g_svcmds.cpp#L391) | — |

### [game/g_turret.cpp](../../references/OpenJK/codeJK2/game/g_turret.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 122 | [`turret_fire`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L122) | — |
| 1027 | [`pas_fire`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1027) | — |
| 1916 | [`panel_turret_shoot`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1916) | — |

### [game/g_weapon.cpp](../../references/OpenJK/codeJK2/game/g_weapon.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 372 | [`CalcMuzzlePoint`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L372) | — |
| 470 | [`FireWeapon`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L470) | — |
| 746 | [`emplaced_gun_use`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L746) | — |

### [game/g_weaponLoad.cpp](../../references/OpenJK/codeJK2/game/g_weaponLoad.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 378 | [`WPN_WeaponType`](../../references/OpenJK/codeJK2/game/g_weaponLoad.cpp#L378) | — |

### [game/surfaceflags.h](../../references/OpenJK/codeJK2/game/surfaceflags.h)

Declaration, data table or other file-level reference.

### [game/w_local.h](../../references/OpenJK/codeJK2/game/w_local.h)

Declaration, data table or other file-level reference.

### [game/weapons.h](../../references/OpenJK/codeJK2/game/weapons.h)

Declaration, data table or other file-level reference.

### [game/wp_atst.cpp](../../references/OpenJK/codeJK2/game/wp_atst.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 33 | [`WP_ATSTMainFire`](../../references/OpenJK/codeJK2/game/wp_atst.cpp#L33) | — |
| 68 | [`WP_ATSTSideAltFire`](../../references/OpenJK/codeJK2/game/wp_atst.cpp#L68) | — |
| 125 | [`WP_ATSTSideFire`](../../references/OpenJK/codeJK2/game/wp_atst.cpp#L125) | — |

### [game/wp_blaster_rifle.cpp](../../references/OpenJK/codeJK2/game/wp_blaster_rifle.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 36 | [`WP_FireBlasterMissile`](../../references/OpenJK/codeJK2/game/wp_blaster_rifle.cpp#L36) | — |

### [game/wp_bot_laser.cpp](../../references/OpenJK/codeJK2/game/wp_bot_laser.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 33 | [`WP_BotLaser`](../../references/OpenJK/codeJK2/game/wp_bot_laser.cpp#L33) | — |

### [game/wp_bowcaster.cpp](../../references/OpenJK/codeJK2/game/wp_bowcaster.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 35 | [`WP_BowcasterMainFire`](../../references/OpenJK/codeJK2/game/wp_bowcaster.cpp#L35) | — |
| 131 | [`WP_BowcasterAltFire`](../../references/OpenJK/codeJK2/game/wp_bowcaster.cpp#L131) | — |

### [game/wp_bryar_pistol.cpp](../../references/OpenJK/codeJK2/game/wp_bryar_pistol.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 36 | [`WP_FireBryarPistol`](../../references/OpenJK/codeJK2/game/wp_bryar_pistol.cpp#L36) | — |

### [game/wp_demp2.cpp](../../references/OpenJK/codeJK2/game/wp_demp2.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 36 | [`WP_DEMP2_MainFire`](../../references/OpenJK/codeJK2/game/wp_demp2.cpp#L36) | — |
| 196 | [`WP_DEMP2_AltFire`](../../references/OpenJK/codeJK2/game/wp_demp2.cpp#L196) | — |

### [game/wp_det_pack.cpp](../../references/OpenJK/codeJK2/game/wp_det_pack.cpp)

Declaration, data table or other file-level reference.

### [game/wp_disruptor.cpp](../../references/OpenJK/codeJK2/game/wp_disruptor.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 57 | [`WP_DisruptorMainFire`](../../references/OpenJK/codeJK2/game/wp_disruptor.cpp#L57) | Calls [`G_Damage`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4794), [`Jedi_DodgeEvasion`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1188) |
| 167 | [`WP_DisruptorAltFire`](../../references/OpenJK/codeJK2/game/wp_disruptor.cpp#L167) | Calls [`G_Damage`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4794), [`Jedi_DodgeEvasion`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1188) |

### [game/wp_emplaced_gun.cpp](../../references/OpenJK/codeJK2/game/wp_emplaced_gun.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 33 | [`WP_EmplacedFire`](../../references/OpenJK/codeJK2/game/wp_emplaced_gun.cpp#L33) | — |

### [game/wp_flechette.cpp](../../references/OpenJK/codeJK2/game/wp_flechette.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 36 | [`WP_FlechetteMainFire`](../../references/OpenJK/codeJK2/game/wp_flechette.cpp#L36) | — |

### [game/wp_melee.cpp](../../references/OpenJK/codeJK2/game/wp_melee.cpp)

Declaration, data table or other file-level reference.

### [game/wp_repeater.cpp](../../references/OpenJK/codeJK2/game/wp_repeater.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 36 | [`WP_RepeaterMainFire`](../../references/OpenJK/codeJK2/game/wp_repeater.cpp#L36) | — |
| 84 | [`WP_RepeaterAltFire`](../../references/OpenJK/codeJK2/game/wp_repeater.cpp#L84) | — |

### [game/wp_rocket_launcher.cpp](../../references/OpenJK/codeJK2/game/wp_rocket_launcher.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 142 | [`WP_FireRocket`](../../references/OpenJK/codeJK2/game/wp_rocket_launcher.cpp#L142) | — |

### [game/wp_saber.cpp](../../references/OpenJK/codeJK2/game/wp_saber.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 265 | [`G_CreateG2AttachedWeaponModel`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L265) | [M043](#m043) |
| 308 | [`G_Throw`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L308) | [M119](#m119) |
| 365 | [`WP_SetSaberModel`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L365) | [M043](#m043) |
| 406 | [`WP_SaberInitBladeData`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L406) | [M024](#m024) |
| 535 | [`WP_SaberUpdateOldBladeData`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L535) | [M024](#m024) |
| 560 | [`WPDEBUG_SaberColor`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L560) | — |
| 588 | [`WP_GetSaberDeflectionAngle`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L588) | [M030](#m030) |
| 716 | [`WP_SaberClearDamageForEntNum`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L716) | — |
| 746 | [`WP_SaberApplyDamage`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L746) | [M029](#m029) |
| 957 | [`WP_SaberDamageAdd`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L957) | [M028](#m028) |
| 1032 | [`WP_SabersIntersect`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1032) | [M025](#m025) |
| 1150 | [`WP_SabersDistance`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1150) | [M025](#m025) |
| 1234 | [`WP_SabersIntersection`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1234) | [M025](#m025) |
| 1268 | [`WP_SaberDamageEffects`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1268) | [M033](#m033) |
| 1429 | [`WP_SaberKnockaway`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1429) | [M022](#m022) |
| 1453 | [`WP_SaberDamageForTrace`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1453) | [M027](#m027) |
| 1863 | [`WP_SabersCheckLock2`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1863) | [M035](#m035) |
| 2078 | [`WP_SabersCheckLock`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2078) | [M034](#m034) |
| 2452 | [`WP_SaberParry`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2452) | [M031](#m031) |
| 2483 | [`WP_BrokenParryKnockDown`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2483) | [M032](#m032) |
| 2517 | [`WP_SaberDamageTrace`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2517) | [M026](#m026) |
| 3505 | [`WP_SaberImpact`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3505) | [M044](#m044) |
| 3654 | [`WP_SaberInFlightReflectCheck`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3654) | [M045](#m045) |
| 3806 | [`WP_SaberValidateEnemy`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3806) | [M052](#m052) |
| 3844 | [`WP_SaberRateEnemy`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3844) | [M052](#m052) |
| 3855 | [`WP_SaberFindEnemy`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3855) | [M052](#m052) |
| 3923 | [`WP_RunSaber`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3923) | [M046](#m046) |
| 4077 | [`WP_SaberLaunch`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4077) | [M047](#m047) |
| 4197 | [`WP_SaberLose`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4197) | [M050](#m050) |
| 4233 | [`WP_SaberCatch`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4233) | [M048](#m048) |
| 4281 | [`WP_SaberReturn`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4281) | [M049](#m049) |
| 4303 | [`WP_SaberDrop`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4303) | [M050](#m050) |
| 4345 | [`WP_SaberPull`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4345) | [M051](#m051) |
| 4364 | [`WP_SaberThrow`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4364) | [M046](#m046) |
| 4580 | [`WP_MissileBlockForBlock`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4580) | [M053](#m053) |
| 4603 | [`WP_SaberBlockNonRandom`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4603) | [M053](#m053) |
| 4723 | [`WP_SaberBlock`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4723) | [M053](#m053) |
| 4824 | [`WP_SaberStartMissileBlockCheck`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4824) | [M054](#m054) |
| 5134 | [`WP_SetSaberMove`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5134) | [M002](#m002) |
| 5140 | [`WP_SaberUpdate`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5140) | [M042](#m042) |
| 5353 | [`WP_DropWeapon`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5353) | — |
| 5407 | [`WP_KnockdownTurret`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5407) | — |
| 5431 | [`WP_ResistForcePush`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5431) | [M118](#m118) |
| 5491 | [`WP_ForceKnockdown`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5491) | [M118](#m118) |
| 5605 | [`ForceThrow`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5605) | [M119](#m119) |
| 6557 | [`ForceSpeed`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6557) | [M120](#m120) |
| 6583 | [`ForceHeal`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6583) | [M121](#m121) |
| 6669 | [`WP_CheckBreakControl`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6669) | [M122](#m122) |
| 6710 | [`ForceTelepathy`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6710) | [M122](#m122) |
| 6894 | [`ForceGrip`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6894) | [M123](#m123) |
| 7112 | [`ForceLightning`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7112) | [M124](#m124) |
| 7166 | [`ForceLightningDamage`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7166) | [M124](#m124) |
| 7264 | [`ForceShootLightning`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7264) | [M124](#m124) |
| 7405 | [`ForceJumpCharge`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7405) | [M125](#m125) |
| 7440 | [`WP_GetVelocityForForceJump`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7440) | [M125](#m125) |
| 7510 | [`ForceJump`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7510) | [M125](#m125) |
| 7615 | [`WP_ForcePowerRegenerate`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7615) | [M131](#m131) |
| 7639 | [`WP_ForcePowerDrain`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7639) | [M132](#m132) |
| 7662 | [`WP_ForcePowerStart`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7662) | [M126](#m126) |
| 7721 | [`WP_ForcePowerAvailable`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7721) | — |
| 7741 | [`WP_ForcePowerUsable`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7741) | — |
| 7790 | [`WP_ForcePowerStop`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7790) | [M126](#m126) |
| 7968 | [`WP_ForcePowerRun`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7968) | [M126](#m126) |
| 8324 | [`WP_ForcePowersUpdate`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L8324) | [M126](#m126) |
| 8428 | [`WP_InitForcePowers`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L8428) | — |

### [game/wp_saber.h](../../references/OpenJK/codeJK2/game/wp_saber.h)

Declaration, data table or other file-level reference.

### [game/wp_stun_baton.cpp](../../references/OpenJK/codeJK2/game/wp_stun_baton.cpp)

Declaration, data table or other file-level reference.

### [game/wp_thermal.cpp](../../references/OpenJK/codeJK2/game/wp_thermal.cpp)

Declaration, data table or other file-level reference.

### [game/wp_trip_mine.cpp](../../references/OpenJK/codeJK2/game/wp_trip_mine.cpp)

Declaration, data table or other file-level reference.


## Saber naming review

Reviewed all 253 paired JKX definitions against their Outcast functions on December 7, 2026. The JKX index records **38 renamed**, **12 already aligned**, and **203 retained with a reason**. Overloads count separately. Entries marked “Calls” are callers outside that count. Each M-number still identifies the original behavioral comparison.

The December 8 [Jedi audit](jkx-jedi-source-inventory.md) subsequently renamed three decision owners and extracted shared chase-jump facing. The December 7 totals above describe that earlier revision.

| Why a name was retained | How to read the pairing |
|---|---|
| SDK dispatch or integration | The name identifies a callback, state, or operation on an SDK object. For example, player movement provides a hook for Force regeneration. |
| Component of paired rule | The helper performs one part of the retail routine. Its verb identifies what the caller receives. For example, `MayStart` checks eligibility and `Pressure` reads one fighter's lock input. |
| Combined rules | The function handles several retail branches. Both overloads of `Phase` group move IDs classified by multiple Outcast predicates. |
| Shared contact pass | JKX collects actors' sweeps, resolves the exchange, then applies its outcomes. `SubmitBlade` queues the sweep and `ResolveContacts` owns the batch. |
| Presentation, geometry, physics, or asset conversion | The name identifies the specific animation, native trace, physics query, or offline asset operation. |
| Explicit target or multiple effects | `FaceDuelOpponent` takes an explicit target alongside the existing no-argument `FaceEnemy` call. `PlayThrowResistance` handles pose, movement penalties and sound together. |

Field and local names follow their stored values. `saberAttackChainCount` counts successive attacks; `saberLockTime` is an absolute deadline. `dirInc` is the swing sampling increment and `tipDmgMod` scales a tip sample. JKX keeps separate fields for Q4 animation timestamps and per-pass collision fractions. See the [parity audit](jkx-sp-parity.md#held-and-thrown-saber-gameplay-audit-2026-11-29) for the earlier spelling of renamed symbols.

## JKX definition index

### [src/framework/UsercmdGen.cpp](../../src/framework/UsercmdGen.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 1454 | [`idUsercmdGenLocal::CmdButtons`](../../src/framework/UsercmdGen.cpp#L1454) | — |
| 1568 | [`idUsercmdGenLocal::MakeCurrent`](../../src/framework/UsercmdGen.cpp#L1568) | — |
| 2556 | [`idUsercmdGenLocal::TriggerImpulse`](../../src/framework/UsercmdGen.cpp#L2556) | — |

### [src/framework/UsercmdGen.h](../../src/framework/UsercmdGen.h)

Declaration, data table or other file-level reference.

### [src/game/Actor.cpp](../../src/game/Actor.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 2456 | [`UsesGroundGait`](../../src/game/Actor.cpp#L2456) | — |
| 2734 | [`idActor::Teleport`](../../src/game/Actor.cpp#L2734) | — |
| 2971 | [`idActor::UpdateAnimState`](../../src/game/Actor.cpp#L2971) | — |
| 3156 | [`idActor::Damage`](../../src/game/Actor.cpp#L3156) | — |

### [src/game/Entity.cpp](../../src/game/Entity.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 6384 | [`idEntity::Event_SetWorldOrigin`](../../src/game/Entity.cpp#L6384) | — |
| 6395 | [`idEntity::Event_SetOrigin`](../../src/game/Entity.cpp#L6395) | — |

### [src/game/Game_local.cpp](../../src/game/Game_local.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 1395 | [`idGameLocal::SaveGame`](../../src/game/Game_local.cpp#L1395) | Calls [`jkxWeaponSaber::StorePlayerStyle`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1542) |
| 3307 | [`idGameLocal::InitFromSaveGame`](../../src/game/Game_local.cpp#L3307) | — |
| 5288 | [`idGameLocal::MenuFrame`](../../src/game/Game_local.cpp#L5288) | Calls [`jkxSaberMoveController::ResolveContacts`](../../src/game/jkx/weapon/SaberMoveController.cpp#L3278) |
| 5296 | [`idGameLocal::RunFrame`](../../src/game/Game_local.cpp#L5296) | Calls [`jkxSaberMoveController::ResolveContacts`](../../src/game/jkx/weapon/SaberMoveController.cpp#L3278) |
| 8974 | [`idGameLocal::RadiusDamage`](../../src/game/Game_local.cpp#L8974) | — |
| 12633 | [`idGameLocal::HitScan`](../../src/game/Game_local.cpp#L12633) | Calls [`jkxJedi::DodgeEvasion`](../../src/game/jkx/ai/Jedi.cpp#L3249) |

### [src/game/Player.cpp](../../src/game/Player.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 72 | [`IsJK2ForceWorld`](../../src/game/Player.cpp#L72) | — |
| 125 | [`FindJK2ForceBinding`](../../src/game/Player.cpp#L125) | — |
| 14 | [`GetForcePower`](../../src/game/jkx/gamesys/ForceBindings.h#L14) | — |
| 134 | [`GetForcePowerRegenDebounceTime`](../../src/game/Player.cpp#L134) | — |
| 143 | [`IsJK2ForceThrowTarget`](../../src/game/Player.cpp#L143) | — |
| 149 | [`ApplyJK2ForceThrow`](../../src/game/Player.cpp#L149) | Calls [`jkxJedi::ReceiveForceThrow`](../../src/game/jkx/ai/Jedi.cpp#L3879) |
| 173 | [`CanUseJK2Force`](../../src/game/Player.cpp#L173) | — |
| 179 | [`StartJK2ForceGesture`](../../src/game/Player.cpp#L179) | — |
| 185 | [`ForceThrow`](../../src/game/Player.cpp#L185) | [M119](#m119) · Retained · SDK integration |
| 2156 | [`idPlayer::SetWeapon`](../../src/game/Player.cpp#L2156) | — |
| 3185 | [`idPlayer::Save`](../../src/game/Player.cpp#L3185) | — |
| 3484 | [`idPlayer::Restore`](../../src/game/Player.cpp#L3484) | — |
| 4380 | [`idPlayer::SavePersistantInfo`](../../src/game/Player.cpp#L4380) | Calls [`jkxWeaponSaber::StorePlayerStyle`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1542) |
| 4437 | [`idPlayer::RestorePersistantInfo`](../../src/game/Player.cpp#L4437) | Calls [`jkxWeaponSaber::RestorePlayerStyle`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1546) |
| 31 | [`WeaponHudIcon`](../../src/game/jkx/hud/ClassicHud.cpp#L31) | — |
| 8083 | [`idPlayer::Reload`](../../src/game/Player.cpp#L8083) | — |
| 12344 | [`idPlayer::PerformImpulse`](../../src/game/Player.cpp#L12344) | Calls [`idPlayer::ForceHeal`](../../src/game/jkx/gamesys/PlayerForce.inl#L99), [`ForceThrow`](../../src/game/Player.cpp#L185), [`idPlayer::ForceTelepathy`](../../src/game/jkx/gamesys/PlayerForce.inl#L280) |
| 32 | [`idPlayer::BodyLegClip`](../../src/game/jkx/gamesys/PlayerAnimation.inl#L32) | — |
| 177 | [`idPlayer::UpdateAnimState`](../../src/game/jkx/gamesys/PlayerAnimation.inl#L177) | — |
| 13182 | [`idPlayer::Move`](../../src/game/Player.cpp#L13182) | [M131](#m131) · Retained · SDK dispatch |
| 13973 | [`idPlayer::Think`](../../src/game/Player.cpp#L13973) | Calls [`jkxWeaponSaber::AdjustSaberAttackStates`](../../src/game/jkx/weapon/WeaponSaber.cpp#L370) |
| 14660 | [`Cmd_OpenQ4TestInput_f`](../../src/game/Player.cpp#L14660) | — |
| 14785 | [`idPlayer::ApplyTestInput`](../../src/game/Player.cpp#L14785) | — |
| 14951 | [`idPlayer::Killed`](../../src/game/Player.cpp#L14951) | — |
| 15338 | [`idPlayer::DamageAtContact`](../../src/game/Player.cpp#L15338) | [M141](#m141) · Retained · SDK integration |
| 15827 | [`idPlayer::Teleport`](../../src/game/Player.cpp#L15827) | — |
| 1 | [`idPlayer::CycleJK2ForceSelection`](../../src/game/jkx/gamesys/PlayerForce.inl#L1) | — |
| 24 | [`idPlayer::TriggerJK2ForceBinding`](../../src/game/jkx/gamesys/PlayerForce.inl#L24) | — |
| 41 | [`idPlayer::UseJK2ForceBinding`](../../src/game/jkx/gamesys/PlayerForce.inl#L41) | [M129](#m129) · Retained · SDK integration |
| 60 | [`idPlayer::ReleaseJK2ForceBinding`](../../src/game/jkx/gamesys/PlayerForce.inl#L60) | [M129](#m129) · Retained · SDK integration |
| 66 | [`idPlayer::UpdateJK2ForceBinding`](../../src/game/jkx/gamesys/PlayerForce.inl#L66) | [M126](#m126) · Retained · SDK integration |
| 99 | [`idPlayer::ForceHeal`](../../src/game/jkx/gamesys/PlayerForce.inl#L99) | [M121](#m121) · Retained · SDK integration |
| 135 | [`idPlayer::UpdateJK2ForceHeal`](../../src/game/jkx/gamesys/PlayerForce.inl#L135) | [M121](#m121) · Retained · SDK integration |
| 159 | [`CanGripJK2Actor`](../../src/game/jkx/gamesys/PlayerForce.inl#L159) | — |
| 166 | [`idPlayer::StopJK2ForceGrip`](../../src/game/jkx/gamesys/PlayerForce.inl#L166) | — |
| 180 | [`idPlayer::UpdateJK2ForceGrip`](../../src/game/jkx/gamesys/PlayerForce.inl#L180) | [M123](#m123) · Retained · SDK integration |
| 159 | [`CanGripJK2Actor`](../../src/game/jkx/gamesys/PlayerForce.inl#L159) | — |
| 265 | [`idPlayer::ClearJK2MindTrick`](../../src/game/jkx/gamesys/PlayerForce.inl#L265) | — |
| 280 | [`idPlayer::ForceTelepathy`](../../src/game/jkx/gamesys/PlayerForce.inl#L280) | [M122](#m122) · Retained · SDK integration |
| 377 | [`idPlayer::UpdateJK2ForceLightning`](../../src/game/jkx/gamesys/PlayerForce.inl#L377) | [M124](#m124) · Retained · SDK integration |
| 413 | [`idPlayer::FreeJK2ForceLightning`](../../src/game/jkx/gamesys/PlayerForce.inl#L413) | — |
| 417 | [`idPlayer::PresentJK2ForceLightning`](../../src/game/jkx/gamesys/PlayerForce.inl#L417) | — |
| 1 | [`idPlayer::TrySaberGuard`](../../src/game/jkx/weapon/PlayerSaber.inl#L1) | [M054](#m054) · Retained · SDK integration |
| 18 | [`idPlayer::TrySaberMeleeParry`](../../src/game/jkx/weapon/PlayerSaber.inl#L18) | Calls [`BladeClashEffect`](../../src/game/jkx/weapon/SaberPresentation.cpp#L472), [`idPlayer::TrySaberGuard`](../../src/game/jkx/weapon/PlayerSaber.inl#L1) |
| 49 | [`idPlayer::StartSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl#L49) | [M002](#m002), [M016](#m016) · Retained · SDK integration |
| 69 | [`idPlayer::StopSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl#L69) | [M016](#m016) · Retained · SDK integration |
| 3 | [`idPlayer::Event_SetActor`](../../src/game/jkx/sp/script/PlayerEvents.inl#L3) | — |
| 21839 | [`idPlayer::Event_GuiltDeath`](../../src/game/Player.cpp#L21839) | — |
| 21964 | [`idPlayer::CanShowWeaponViewmodel`](../../src/game/Player.cpp#L21964) | — |
| 22879 | [`idPlayer::GetSpawnClassname`](../../src/game/Player.cpp#L22879) | — |

### [src/game/Player.h](../../src/game/Player.h)

Declaration, data table or other file-level reference.

### [src/game/PlayerView.cpp](../../src/game/PlayerView.cpp)

Declaration, data table or other file-level reference.

### [src/game/Projectile.cpp](../../src/game/Projectile.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 457 | [`idProjectile::Launch`](../../src/game/Projectile.cpp#L457) | — |
| 952 | [`idProjectile::Collide`](../../src/game/Projectile.cpp#L952) | [M140](#m140) · Retained · SDK dispatch |
| 2085 | [`idProjectile::RedirectSaberBolt`](../../src/game/Projectile.cpp#L2085) | [M140](#m140) · Retained · SDK integration |

### [src/game/Projectile.h](../../src/game/Projectile.h)

Declaration, data table or other file-level reference.

### [src/game/Weapon.cpp](../../src/game/Weapon.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 4094 | [`rvWeapon::AttackWithAmmoCost`](../../src/game/Weapon.cpp#L4094) | — |

### [src/game/Weapon.h](../../src/game/Weapon.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 201 | [`ToggleSaber`](../../src/game/Weapon.h#L201) | [M073](#m073) · Retained · SDK integration |

### [src/game/ai/AI.cpp](../../src/game/ai/AI.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 1615 | [`idAI::Think`](../../src/game/ai/AI.cpp#L1615) | — |
| 2546 | [`idAI::Killed`](../../src/game/ai/AI.cpp#L2546) | — |
| 2962 | [`idAI::ClearEnemy`](../../src/game/ai/AI.cpp#L2962) | — |
| 3223 | [`idAI::SetEnemy`](../../src/game/ai/AI.cpp#L3223) | — |
| 3818 | [`idAI::DirectDamage`](../../src/game/ai/AI.cpp#L3818) | — |
| 3924 | [`idAI::AttackMelee`](../../src/game/ai/AI.cpp#L3924) | — |
| 4188 | [`idAI::UpdateChatter`](../../src/game/ai/AI.cpp#L4188) | — |
| 5899 | [`idAI::ScriptedBegin`](../../src/game/ai/AI.cpp#L5899) | — |

### [src/game/ai/AI.h](../../src/game/ai/AI.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 442 | [`TrySaberMeleeParry`](../../src/game/ai/AI.h#L442) | — |
| 453 | [`TrySaberBoltParry`](../../src/game/ai/AI.h#L453) | [M053](#m053), [M054](#m054) · Retained · SDK integration |

### [src/game/ai/AI_Move.cpp](../../src/game/ai/AI_Move.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 26 | [`ApplyDuelistMovement`](../../src/game/ai/AI_Move.cpp#L26) | Calls [`jkxJedi::ApplySpecialMoveDelta`](../../src/game/jkx/ai/Jedi.cpp#L1356) |
| 1676 | [`AvoidsEnemySaber`](../../src/game/ai/AI_Move.cpp#L1676) | — |
| 1684 | [`idAI::EvaluateCombatPoint`](../../src/game/ai/AI_Move.cpp#L1684) | — |
| 1722 | [`idAI::FindCombatPoint`](../../src/game/ai/AI_Move.cpp#L1722) | — |

### [src/game/gamesys/SysCmds.cpp](../../src/game/gamesys/SysCmds.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 932 | [`GiveJK2Category`](../../src/game/gamesys/SysCmds.cpp#L932) | — |
| 1215 | [`LitSaberInFlight`](../../src/game/gamesys/SysCmds.cpp#L1215) | — |
| 1219 | [`Cmd_AdjustOptics_f`](../../src/game/gamesys/SysCmds.cpp#L1219) | — |
| 1258 | [`Cmd_UseLightAmpGoggles_f`](../../src/game/gamesys/SysCmds.cpp#L1258) | — |
| 4479 | [`Cmd_TestHitMaterials_f`](../../src/game/gamesys/SysCmds.cpp#L4479) | Calls [`jkxSaberMoveController::BeginSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2481), [`TraceSaberBody`](../../src/game/jkx/weapon/SaberModelTrace.h#L6) |

### [src/game/jkx/ai/AlertEvents.cpp](../../src/game/jkx/ai/AlertEvents.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 34 | [`ThrownSaberAlert`](../../src/game/jkx/ai/AlertEvents.cpp#L34) | — |

### [src/game/jkx/ai/AlertEvents.h](../../src/game/jkx/ai/AlertEvents.h)

Declaration, data table or other file-level reference.

### [src/game/jkx/ai/GalakMech.cpp](../../src/game/jkx/ai/GalakMech.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 42 | [`jkxGalakMech::Damage`](../../src/game/jkx/ai/GalakMech.cpp#L42) | — |
| 61 | [`jkxGalakMech::AdjustHealthByDamage`](../../src/game/jkx/ai/GalakMech.cpp#L61) | Calls [`SaberDamage`](../../src/game/jkx/ai/GalakShield.h#L13) |

### [src/game/jkx/ai/GalakShield.h](../../src/game/jkx/ai/GalakShield.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 13 | [`SaberDamage`](../../src/game/jkx/ai/GalakShield.h#L13) | [M141](#m141) · Retained · geometry or physics |

### [src/game/jkx/ai/Jedi.cpp](../../src/game/jkx/ai/Jedi.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 43 | [`JediRandomInt`](../../src/game/jkx/ai/Jedi.cpp#L43) | — |
| 47 | [`jkxJedi::CombatPhase`](../../src/game/jkx/ai/Jedi.cpp#L47) | — |
| 71 | [`jkxJedi::State_Legs_SaberDuck`](../../src/game/jkx/ai/Jedi.cpp#L71) | — |
| 91 | [`jkxJedi::LateralEvasionActive`](../../src/game/jkx/ai/Jedi.cpp#L91) | — |
| 98 | [`WallRunSide`](../../src/game/jkx/ai/Jedi.cpp#L98) | — |
| 105 | [`jkxJedi::State_Legs_SaberEvasion`](../../src/game/jkx/ai/Jedi.cpp#L105) | — |
| 114 | [`jkxJedi::State_Legs_JediJump`](../../src/game/jkx/ai/Jedi.cpp#L114) | — |
| 162 | [`jkxJedi::State_Legs_SaberSpin`](../../src/game/jkx/ai/Jedi.cpp#L162) | — |
| 167 | [`jkxJedi::State_Legs_SaberPain`](../../src/game/jkx/ai/Jedi.cpp#L167) | — |
| 173 | [`jkxJedi::State_Legs_ForceThrow`](../../src/game/jkx/ai/Jedi.cpp#L173) | — |
| 182 | [`jkxJedi::State_Torso_SaberMove`](../../src/game/jkx/ai/Jedi.cpp#L182) | — |
| 201 | [`jkxJedi::Spawn`](../../src/game/jkx/ai/Jedi.cpp#L201) | [M075](#m075), [M077](#m077) · Retained · SDK dispatch |
| 258 | [`jkxJedi::~jkxJedi`](../../src/game/jkx/ai/Jedi.cpp#L258) | Calls [`jkxJedi::ClearThrownSaber`](../../src/game/jkx/ai/Jedi.cpp#L4260) |
| 264 | [`jkxJedi::Event_PostSpawn`](../../src/game/jkx/ai/Jedi.cpp#L264) | [M077](#m077) · Retained · SDK dispatch |
| 294 | [`jkxJedi::CheckAmbushPlayer`](../../src/game/jkx/ai/Jedi.cpp#L294) | [M114](#m114) · Already aligned |
| 334 | [`jkxJedi::ReleaseCeilingHold`](../../src/game/jkx/ai/Jedi.cpp#L334) | [M115](#m115) · Retained · component of paired rule |
| 342 | [`jkxJedi::Save`](../../src/game/jkx/ai/Jedi.cpp#L342) | — |
| 358 | [`jkxJedi::Restore`](../../src/game/jkx/ai/Jedi.cpp#L358) | — |
| 381 | [`jkxJedi::IsShadowtrooper`](../../src/game/jkx/ai/Jedi.cpp#L381) | — |
| 385 | [`jkxJedi::SetCloaked`](../../src/game/jkx/ai/Jedi.cpp#L385) | [M078](#m078), [M082](#m082) · Retained · combined rules |
| 401 | [`jkxJedi::CheckCloak`](../../src/game/jkx/ai/Jedi.cpp#L401) | [M083](#m083) · Already aligned |
| 414 | [`jkxJedi::OnDeath`](../../src/game/jkx/ai/Jedi.cpp#L414) | Calls [`jkxSaberMoveController::ClearBladeHistory`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1462), [`jkxJedi::ClearThrownSaber`](../../src/game/jkx/ai/Jedi.cpp#L4260), [`jkxJedi::DropThrownHilt`](../../src/game/jkx/ai/Jedi.cpp#L4349) |
| 456 | [`jkxJedi::RejectPhase`](../../src/game/jkx/ai/Jedi.cpp#L456) | — |
| 463 | [`jkxJedi::StartPhase`](../../src/game/jkx/ai/Jedi.cpp#L463) | Calls [`jkxJedi::EnemyDistance`](../../src/game/jkx/ai/Jedi.cpp#L595), [`jkxJedi::FaceDuelOpponent`](../../src/game/jkx/ai/Jedi.cpp#L1435), [`jkxJedi::MoveToEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1490) |
| 559 | [`jkxJedi::StartMove`](../../src/game/jkx/ai/Jedi.cpp#L559) | [M001](#m001), [M002](#m002) · Retained · combined rules |
| 585 | [`PredictedEnemyPosition`](../../src/game/jkx/ai/Jedi.cpp#L585) | [M095](#m095) · Retained · geometry or physics |
| 595 | [`jkxJedi::EnemyDistance`](../../src/game/jkx/ai/Jedi.cpp#L595) | [M094](#m094), [M095](#m095) · Retained · component of paired rule |
| 610 | [`jkxJedi::Aggression`](../../src/game/jkx/ai/Jedi.cpp#L610) | [M084](#m084), [M098](#m098) · Renamed in the December 8 Jedi audit |
| 620 | [`InChaseRoll`](../../src/game/jkx/ai/Jedi.cpp#L620) | — |
| 628 | [`ProtectedPainLegs`](../../src/game/jkx/ai/Jedi.cpp#L628) | — |
| 682 | [`jkxJedi::HasProtectedPainPose`](../../src/game/jkx/ai/Jedi.cpp#L682) | Calls [`SaberInSpecialAttack`](../../src/game/jkx/weapon/SaberOffense.h#L44), [`CheckForStrongAttackMomentum`](../../src/game/jkx/ai/JediTactics.h#L639) |
| 699 | [`jkxJedi::CheckPainActions`](../../src/game/jkx/ai/Jedi.cpp#L699) | [M112](#m112) · Retained · component of paired rule |
| 704 | [`PainOnLegsOnly`](../../src/game/jkx/ai/Jedi.cpp#L704) | — |
| 710 | [`jkxJedi::PlayParryKnockdown`](../../src/game/jkx/ai/Jedi.cpp#L710) | [M032](#m032) · Retained · presentation |
| 730 | [`jkxJedi::PlaySaberPain`](../../src/game/jkx/ai/Jedi.cpp#L730) | — |
| 768 | [`jkxJedi::Damage`](../../src/game/jkx/ai/Jedi.cpp#L768) | — |
| 774 | [`jkxJedi::AreAllies`](../../src/game/jkx/ai/Jedi.cpp#L774) | — |
| 784 | [`jkxJedi::ReceivesAlliedHit`](../../src/game/jkx/ai/Jedi.cpp#L784) | — |
| 789 | [`jkxJedi::AlliedSplashDamage`](../../src/game/jkx/ai/Jedi.cpp#L789) | — |
| 794 | [`jkxJedi::AdjustHealthByDamage`](../../src/game/jkx/ai/Jedi.cpp#L794) | — |
| 801 | [`jkxJedi::DamageFrom`](../../src/game/jkx/ai/Jedi.cpp#L801) | — |
| 813 | [`jkxJedi::Pain`](../../src/game/jkx/ai/Jedi.cpp#L813) | [M112](#m112) · Retained · SDK dispatch |
| 828 | [`jkxJedi::PlayPainSound`](../../src/game/jkx/ai/Jedi.cpp#L828) | — |
| 848 | [`jkxJedi::ReactToPainSource`](../../src/game/jkx/ai/Jedi.cpp#L848) | [M112](#m112) · Retained · component of paired rule |
| 1019 | [`jkxJedi::ReadLitThrow`](../../src/game/jkx/ai/Jedi.cpp#L1019) | — |
| 1037 | [`jkxJedi::CheckForEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1037) | [M113](#m113) · Retained · component of paired rule |
| 1165 | [`jkxJedi::FindFollowerEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1165) | [M117](#m117), [M138](#m138) · Retained · combined rules |
| 1208 | [`jkxJedi::SaberThrowButton`](../../src/game/jkx/ai/Jedi.cpp#L1208) | [M047](#m047) · Retained · component of paired rule |
| 1216 | [`jkxJedi::ReconsiderEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1216) | [M111](#m111), [M113](#m113) · Retained · combined rules |
| 1240 | [`jkxJedi::RecordOpponentDeath`](../../src/game/jkx/ai/Jedi.cpp#L1240) | — |
| 1252 | [`jkxJedi::BehaviorInterval`](../../src/game/jkx/ai/Jedi.cpp#L1252) | — |
| 1256 | [`jkxJedi::VictorySpeech`](../../src/game/jkx/ai/Jedi.cpp#L1256) | — |
| 1277 | [`jkxJedi::UpdateGloat`](../../src/game/jkx/ai/Jedi.cpp#L1277) | [M085](#m085) · Retained · component of paired rule |
| 1326 | [`jkxJedi::RateNewEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1326) | [M086](#m086) · Renamed from `RateEnemy` |
| 1356 | [`jkxJedi::ApplySpecialMoveDelta`](../../src/game/jkx/ai/Jedi.cpp#L1356) | [M067](#m067) · Retained · component of paired rule |
| 1416 | [`jkxJedi::RearAttackWatchPoint`](../../src/game/jkx/ai/Jedi.cpp#L1416) | [M068](#m068) · Retained · component of paired rule |
| 1435 | [`jkxJedi::FaceDuelOpponent`](../../src/game/jkx/ai/Jedi.cpp#L1435) | [M096](#m096) · Retained · explicit target |
| 1444 | [`jkxJedi::CanMove`](../../src/game/jkx/ai/Jedi.cpp#L1444) | — |
| 1451 | [`jkxJedi::UpdateSpinFlip`](../../src/game/jkx/ai/Jedi.cpp#L1451) | [M067](#m067) · Retained · component of paired rule |
| 1481 | [`jkxJedi::HoldingStrongGrip`](../../src/game/jkx/ai/Jedi.cpp#L1481) | — |
| 1486 | [`jkxJedi::CanTurn`](../../src/game/jkx/ai/Jedi.cpp#L1486) | — |
| 1490 | [`jkxJedi::MoveToEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1490) | [M090](#m090) · Retained · SDK dispatch |
| 1505 | [`jkxJedi::UpdateRunStatus`](../../src/game/jkx/ai/Jedi.cpp#L1505) | — |
| 1531 | [`jkxJedi::Rank`](../../src/game/jkx/ai/Jedi.cpp#L1531) | — |
| 1545 | [`jkxJedi::StrafeDestination`](../../src/game/jkx/ai/Jedi.cpp#L1545) | [M089](#m089) · Retained · geometry or physics |
| 1562 | [`jkxJedi::RequestStrafe`](../../src/game/jkx/ai/Jedi.cpp#L1562) | [M092](#m092) · Retained · component of paired rule |
| 1592 | [`jkxJedi::ApplyStrafe`](../../src/game/jkx/ai/Jedi.cpp#L1592) | [M092](#m092), [M097](#m097) · Retained · component of paired rule |
| 1641 | [`jkxJedi::TryFootwork`](../../src/game/jkx/ai/Jedi.cpp#L1641) | [M091](#m091), [M094](#m094), [M097](#m097) · Retained · combined rules |
| 1785 | [`jkxJedi::AttackForEnemyPos`](../../src/game/jkx/ai/Jedi.cpp#L1785) | [M005](#m005) · Renamed from `AttackForEnemyPosition` |
| 1857 | [`jkxJedi::SaberAttackFromQuad`](../../src/game/jkx/ai/Jedi.cpp#L1857) | [M003](#m003) · Renamed from `AttackFromQuad` |
| 1868 | [`jkxJedi::SaberAttackForMovement`](../../src/game/jkx/ai/Jedi.cpp#L1868) | [M004](#m004) · Renamed from `MovingAttack` |
| 1907 | [`jkxJedi::CanCounter`](../../src/game/jkx/ai/Jedi.cpp#L1907) | [M108](#m108) · Retained · component of paired rule |
| 1917 | [`jkxJedi::AttackDecide`](../../src/game/jkx/ai/Jedi.cpp#L1917) | [M108](#m108) · Renamed from `AttackRequest` |
| 1943 | [`jkxJedi::ChooseFlipAttack`](../../src/game/jkx/ai/Jedi.cpp#L1943) | [M009](#m009) · Retained · component of paired rule |
| 1964 | [`jkxJedi::CanFlipOver`](../../src/game/jkx/ai/Jedi.cpp#L1964) | — |
| 1988 | [`jkxJedi::CanStrongJump`](../../src/game/jkx/ai/Jedi.cpp#L1988) | [M008](#m008) · Retained · component of paired rule |
| 2019 | [`jkxJedi::TryAttack`](../../src/game/jkx/ai/Jedi.cpp#L2019) | Calls [`jkxJedi::AdjustSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp#L2078), [`jkxJedi::SaberAttackFromQuad`](../../src/game/jkx/ai/Jedi.cpp#L1857), [`jkxJedi::CanCounter`](../../src/game/jkx/ai/Jedi.cpp#L1907) |
| 2067 | [`jkxJedi::FixedSaberStyle`](../../src/game/jkx/ai/Jedi.cpp#L2067) | — |
| 2078 | [`jkxJedi::AdjustSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp#L2078) | [M093](#m093) · Renamed from `AdjustSaberStyle` |
| 2088 | [`jkxJedi::RecordSaberEvent`](../../src/game/jkx/ai/Jedi.cpp#L2088) | — |
| 2092 | [`jkxJedi::ConsumeSaberEvents`](../../src/game/jkx/ai/Jedi.cpp#L2092) | [M098](#m098) · Retained · component of paired rule |
| 2162 | [`jkxJedi::WeaponBusy`](../../src/game/jkx/ai/Jedi.cpp#L2162) | — |
| 2170 | [`jkxJedi::CheckDecreaseSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp#L2170) | [M093](#m093) · Renamed from `UpdateSaberStyle` |
| 2192 | [`jkxJedi::QuickReactions`](../../src/game/jkx/ai/Jedi.cpp#L2192) | [M102](#m102) · Renamed from `HasQuickReactions` |
| 2201 | [`jkxJedi::ReadIncomingSwing`](../../src/game/jkx/ai/Jedi.cpp#L2201) | [M104](#m104) · Retained · component of paired rule |
| 2275 | [`SpecialOnlySaberPose`](../../src/game/jkx/ai/Jedi.cpp#L2275) | — |
| 2282 | [`SpecialAttackPose`](../../src/game/jkx/ai/Jedi.cpp#L2282) | — |
| 2294 | [`jkxJedi::SaberBlockGo`](../../src/game/jkx/ai/Jedi.cpp#L2294) | [M104](#m104), [M105](#m105) · Renamed from `BlockIncomingSwing` |
| 2565 | [`jkxJedi::SetDefenseTimers`](../../src/game/jkx/ai/Jedi.cpp#L2565) | [M101](#m101) · Retained · component of paired rule |
| 2619 | [`jkxJedi::EvasionJumpClear`](../../src/game/jkx/ai/Jedi.cpp#L2619) | [M100](#m100) · Retained · geometry or physics |
| 2673 | [`jkxJedi::JumpTrajectoryClear`](../../src/game/jkx/ai/Jedi.cpp#L2673) | [M110](#m110) · Retained · geometry or physics |
| 2704 | [`jkxJedi::JumpOffRunningWall`](../../src/game/jkx/ai/Jedi.cpp#L2704) | [M100](#m100) · Retained · component of paired rule |
| 2760 | [`jkxJedi::PlayJumpTakeoff`](../../src/game/jkx/ai/Jedi.cpp#L2760) | — |
| 2790 | [`jkxJedi::JumpOffGroundActor`](../../src/game/jkx/ai/Jedi.cpp#L2790) | Calls [`jkxJedi::ReactToPainSource`](../../src/game/jkx/ai/Jedi.cpp#L848) |
| 2836 | [`jkxJedi::JumpFromSupport`](../../src/game/jkx/ai/Jedi.cpp#L2836) | — |
| 2862 | [`jkxJedi::JumpWithClearance`](../../src/game/jkx/ai/Jedi.cpp#L2862) | [M110](#m110), [M125](#m125) · Retained · component of paired rule |
| 2999 | [`jkxJedi::ApplyJumpCommand`](../../src/game/jkx/ai/Jedi.cpp#L2999) | [M110](#m110) · Retained · component of paired rule |
| 3036 | [`jkxJedi::LockInput`](../../src/game/jkx/ai/Jedi.cpp#L3036) | — |
| 3045 | [`jkxJedi::PushLockOpponent`](../../src/game/jkx/ai/Jedi.cpp#L3045) | Calls [`jkxJedi::StartForcePower`](../../src/game/jkx/ai/Jedi.cpp#L3948) |
| 3050 | [`jkxJedi::RequestEvasionPush`](../../src/game/jkx/ai/Jedi.cpp#L3050) | Calls [`jkxJedi::StartForcePower`](../../src/game/jkx/ai/Jedi.cpp#L3948) |
| 3059 | [`jkxJedi::EvasionSaber`](../../src/game/jkx/ai/Jedi.cpp#L3059) | [M105](#m105) · Renamed in the December 8 Jedi audit |
| 3178 | [`jkxJedi::CanGuardHeldBlade`](../../src/game/jkx/ai/Jedi.cpp#L3178) | Calls [`jkxJedi::QuickReactions`](../../src/game/jkx/ai/Jedi.cpp#L2192) |
| 3187 | [`jkxJedi::PlayBladeReaction`](../../src/game/jkx/ai/Jedi.cpp#L3187) | [M031](#m031) · Retained · presentation |
| 3201 | [`jkxJedi::TrySaberMeleeParry`](../../src/game/jkx/ai/Jedi.cpp#L3201) | Calls [`BladeClashEffect`](../../src/game/jkx/weapon/SaberPresentation.cpp#L472), [`jkxJedi::CanCounter`](../../src/game/jkx/ai/Jedi.cpp#L1907), [`jkxJedi::QuickReactions`](../../src/game/jkx/ai/Jedi.cpp#L2192) |
| 3249 | [`jkxJedi::DodgeEvasion`](../../src/game/jkx/ai/Jedi.cpp#L3249) | [M099](#m099) · Renamed in the December 8 Jedi audit |
| 3390 | [`jkxJedi::TrySaberBoltParry`](../../src/game/jkx/ai/Jedi.cpp#L3390) | [M053](#m053), [M054](#m054) · Retained · component of paired rule |
| 3446 | [`jkxJedi::UpdatePhase`](../../src/game/jkx/ai/Jedi.cpp#L3446) | Calls [`jkxJedi::SaberAttackFromQuad`](../../src/game/jkx/ai/Jedi.cpp#L1857), [`jkxSaberMoveController::ClearBladeHistory`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1462), [`SaberInBrokenParry`](../../src/game/jkx/weapon/SaberMoveData.h#L203) |
| 3494 | [`jkxJedi::ForceTrace`](../../src/game/jkx/ai/Jedi.cpp#L3494) | — |
| 3505 | [`jkxJedi::TryForcePower`](../../src/game/jkx/ai/Jedi.cpp#L3505) | Calls [`jkxJedi::EnemyDistance`](../../src/game/jkx/ai/Jedi.cpp#L595), [`jkxJedi::StartForcePower`](../../src/game/jkx/ai/Jedi.cpp#L3948) |
| 3616 | [`jkxJedi::ResistLightning`](../../src/game/jkx/ai/Jedi.cpp#L3616) | Calls [`jkxJedi::PlayDeflectSound`](../../src/game/jkx/ai/Jedi.cpp#L5218) |
| 3630 | [`jkxJedi::ResistPoseUsesBothChannels`](../../src/game/jkx/ai/Jedi.cpp#L3630) | — |
| 3635 | [`jkxJedi::RepelGrip`](../../src/game/jkx/ai/Jedi.cpp#L3635) | Calls [`jkxJedi::PlayDeflectSound`](../../src/game/jkx/ai/Jedi.cpp#L5218) |
| 3648 | [`jkxJedi::PushGripCaster`](../../src/game/jkx/ai/Jedi.cpp#L3648) | Calls [`jkxJedi::StartForcePower`](../../src/game/jkx/ai/Jedi.cpp#L3948) |
| 3655 | [`jkxJedi::BreakGrip`](../../src/game/jkx/ai/Jedi.cpp#L3655) | [M123](#m123) · Retained · component of paired rule |
| 3673 | [`jkxJedi::HoldForceThrow`](../../src/game/jkx/ai/Jedi.cpp#L3673) | — |
| 3692 | [`jkxJedi::PlayerResistsThrow`](../../src/game/jkx/ai/Jedi.cpp#L3692) | — |
| 3751 | [`jkxJedi::ResistJediThrow`](../../src/game/jkx/ai/Jedi.cpp#L3751) | [M118](#m118) · Retained · combined rules |
| 3815 | [`jkxJedi::PlayThrowResistance`](../../src/game/jkx/ai/Jedi.cpp#L3815) | [M079](#m079), [M118](#m118) · Retained · pose, movement and sound |
| 3866 | [`jkxJedi::ReactToProtectedThrowTargets`](../../src/game/jkx/ai/Jedi.cpp#L3866) | Calls [`jkxJedi::PlayThrowResistance`](../../src/game/jkx/ai/Jedi.cpp#L3815) |
| 3879 | [`jkxJedi::ReceiveForceThrow`](../../src/game/jkx/ai/Jedi.cpp#L3879) | [M118](#m118), [M119](#m119) · Retained · component of paired rule |
| 3893 | [`jkxJedi::ApplyThrowVelocity`](../../src/game/jkx/ai/Jedi.cpp#L3893) | [M119](#m119) · Retained · combined rules |
| 3948 | [`jkxJedi::StartForcePower`](../../src/game/jkx/ai/Jedi.cpp#L3948) | [M126](#m126) · Already aligned |
| 4080 | [`jkxJedi::ReleaseGripTarget`](../../src/game/jkx/ai/Jedi.cpp#L4080) | — |
| 4096 | [`jkxJedi::EndForceChannel`](../../src/game/jkx/ai/Jedi.cpp#L4096) | [M126](#m126) · Retained · component of paired rule |
| 4132 | [`jkxJedi::UpdateForcePower`](../../src/game/jkx/ai/Jedi.cpp#L4132) | [M126](#m126), [M131](#m131), [M132](#m132) · Retained · component of paired rule |
| 4237 | [`jkxJedi::TransferHeldHilt`](../../src/game/jkx/ai/Jedi.cpp#L4237) | Calls [`UpdateHeldSaberHum`](../../src/game/jkx/weapon/SaberBlade.h#L205) |
| 4256 | [`jkxJedi::SaberInFlight`](../../src/game/jkx/ai/Jedi.cpp#L4256) | — |
| 4260 | [`jkxJedi::ClearThrownSaber`](../../src/game/jkx/ai/Jedi.cpp#L4260) | [M048](#m048) · Retained · component of paired rule |
| 4286 | [`SlapsThrownSaber`](../../src/game/jkx/ai/Jedi.cpp#L4286) | — |
| 4298 | [`jkxJedi::KnocksAwayFlyingBlade`](../../src/game/jkx/ai/Jedi.cpp#L4298) | — |
| 4309 | [`jkxJedi::KnockAwayThrow`](../../src/game/jkx/ai/Jedi.cpp#L4309) | Calls [`jkxJedi::DropThrownHilt`](../../src/game/jkx/ai/Jedi.cpp#L4349) |
| 4316 | [`jkxJedi::DeflectThrownHilt`](../../src/game/jkx/ai/Jedi.cpp#L4316) | Calls [`BladeClashEffect`](../../src/game/jkx/weapon/SaberPresentation.cpp#L472), [`jkxJedi::PlayDeflectSound`](../../src/game/jkx/ai/Jedi.cpp#L5218) |
| 4329 | [`jkxJedi::LoseHeldSaber`](../../src/game/jkx/ai/Jedi.cpp#L4329) | [M050](#m050) · Retained · component of paired rule |
| 4349 | [`jkxJedi::DropThrownHilt`](../../src/game/jkx/ai/Jedi.cpp#L4349) | [M050](#m050) · Retained · component of paired rule |
| 4370 | [`jkxJedi::RequestsHiltPickup`](../../src/game/jkx/ai/Jedi.cpp#L4370) | [M051](#m051), [M116](#m116) · Retained · combined rules |
| 4380 | [`jkxJedi::UpdateDroppedHilt`](../../src/game/jkx/ai/Jedi.cpp#L4380) | [M051](#m051), [M116](#m116) · Retained · combined rules |
| 4432 | [`jkxJedi::ThrowViewAngles`](../../src/game/jkx/ai/Jedi.cpp#L4432) | — |
| 4441 | [`jkxJedi::ThrownSaberAim`](../../src/game/jkx/ai/Jedi.cpp#L4441) | — |
| 4445 | [`jkxJedi::UpdateThrownSaber`](../../src/game/jkx/ai/Jedi.cpp#L4445) | [M046](#m046), [M049](#m049) · Retained · combined rules |
| 4594 | [`jkxJedi::PresentThrownHilt`](../../src/game/jkx/ai/Jedi.cpp#L4594) | Calls [`jkxJedi::ClearThrownSaber`](../../src/game/jkx/ai/Jedi.cpp#L4260), [`jkxSaberMoveController::SubmitThrow`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1468) |
| 4636 | [`jkxJedi::ClearPathToSpot`](../../src/game/jkx/ai/Jedi.cpp#L4636) | [M088](#m088), [M089](#m089) · Renamed from `ClearWalkToEnemy` |
| 4669 | [`jkxJedi::FaceChaseGoal`](../../src/game/jkx/ai/Jedi.cpp#L4669) | — |
| 4669 | [`jkxJedi::FaceChaseGoal`](../../src/game/jkx/ai/Jedi.cpp#L4669) | — |
| 4697 | [`jkxJedi::Jumping`](../../src/game/jkx/ai/Jedi.cpp#L4697) | [M110](#m110) · Ongoing chase-jump facing |
| 4705 | [`jkxJedi::FollowLeaderJump`](../../src/game/jkx/ai/Jedi.cpp#L4705) | [M117](#m117), [M138](#m138) · Retained · component of paired rule |
| 4796 | [`jkxJedi::ApplyChaseCommand`](../../src/game/jkx/ai/Jedi.cpp#L4796) | — |
| 4804 | [`ChaseWallLanding`](../../src/game/jkx/ai/Jedi.cpp#L4804) | — |
| 4832 | [`PreferredChaseArc`](../../src/game/jkx/ai/Jedi.cpp#L4832) | — |
| 4877 | [`jkxJedi::TryJumpChase`](../../src/game/jkx/ai/Jedi.cpp#L4877) | [M090](#m090), [M110](#m110) · Retained · component of paired rule |
| 5079 | [`jkxJedi::ReadBladeSocket`](../../src/game/jkx/ai/Jedi.cpp#L5079) | [M043](#m043) · Retained · presentation |
| 5096 | [`jkxJedi::MaxBladeLength`](../../src/game/jkx/ai/Jedi.cpp#L5096) | — |
| 5100 | [`jkxJedi::ReadBlade`](../../src/game/jkx/ai/Jedi.cpp#L5100) | — |
| 5100 | [`jkxJedi::ReadBlade`](../../src/game/jkx/ai/Jedi.cpp#L5100) | — |
| 5113 | [`jkxJedi::PresentBlade`](../../src/game/jkx/ai/Jedi.cpp#L5113) | Calls [`jkxSaberPresentation::PresentScorch`](../../src/game/jkx/weapon/SaberPresentation.cpp#L373) |
| 5125 | [`jkxJedi::CurrentBladeLength`](../../src/game/jkx/ai/Jedi.cpp#L5125) | — |
| 5130 | [`jkxJedi::UpdateBladeTravel`](../../src/game/jkx/ai/Jedi.cpp#L5130) | — |
| 5153 | [`jkxJedi::UpdateBlade`](../../src/game/jkx/ai/Jedi.cpp#L5153) | [M026](#m026), [M042](#m042) · Retained · component of paired rule |
| 5218 | [`jkxJedi::PlayDeflectSound`](../../src/game/jkx/ai/Jedi.cpp#L5218) | [M080](#m080) · Already aligned |
| 5231 | [`jkxJedi::PlayLockPushedVoice`](../../src/game/jkx/ai/Jedi.cpp#L5231) | — |
| 5242 | [`jkxJedi::ResistMindTrick`](../../src/game/jkx/ai/Jedi.cpp#L5242) | [M081](#m081), [M122](#m122) · Retained · component of paired rule |
| 5261 | [`jkxJedi::PursuitSpeech`](../../src/game/jkx/ai/Jedi.cpp#L5261) | — |
| 5284 | [`jkxJedi::BattleTaunt`](../../src/game/jkx/ai/Jedi.cpp#L5284) | [M087](#m087) · Already aligned |
| 5309 | [`jkxJedi::PlayBladeSwitchSound`](../../src/game/jkx/ai/Jedi.cpp#L5309) | — |
| 5324 | [`jkxJedi::IgniteBlade`](../../src/game/jkx/ai/Jedi.cpp#L5324) | [M073](#m073) · Retained · component of paired rule |
| 5336 | [`jkxJedi::CombatIdle`](../../src/game/jkx/ai/Jedi.cpp#L5336) | [M107](#m107) · Already aligned |
| 5372 | [`jkxJedi::CheckEnemyMovement`](../../src/game/jkx/ai/Jedi.cpp#L5372) | [M109](#m109) · Already aligned |
| 5466 | [`jkxJedi::Hunt`](../../src/game/jkx/ai/Jedi.cpp#L5466) | [M090](#m090) · Extracted decision phase |
| 5511 | [`jkxJedi::CombatTimersUpdate`](../../src/game/jkx/ai/Jedi.cpp#L5511) | [M098](#m098) · Extracted decision phase |
| 5542 | [`jkxJedi::CombatDistance`](../../src/game/jkx/ai/Jedi.cpp#L5542) | [M094](#m094) · Extracted decision phase |
| 5586 | [`jkxJedi::TimersApply`](../../src/game/jkx/ai/Jedi.cpp#L5586) | [M097](#m097) · Extracted decision phase |
| 5603 | [`jkxJedi::Combat`](../../src/game/jkx/ai/Jedi.cpp#L5603) | [M094](#m094), [M111](#m111) · Renamed from `CombatDecisions` |
| 5696 | [`jkxJedi::UpdateWallRun`](../../src/game/jkx/ai/Jedi.cpp#L5696) | [M071](#m071) · Retained · component of paired rule |
| 5746 | [`jkxJedi::ThinkNPC`](../../src/game/jkx/ai/Jedi.cpp#L5746) | [M058](#m058), [M076](#m076), [M111](#m111) · Retained · SDK dispatch |
| 6220 | [`jkxJedi::GetWatchPoint`](../../src/game/jkx/ai/Jedi.cpp#L6220) | Calls [`jkxJedi::RearAttackWatchPoint`](../../src/game/jkx/ai/Jedi.cpp#L1416) |

### [src/game/jkx/ai/Jedi.h](../../src/game/jkx/ai/Jedi.h)

Declaration, data table or other file-level reference.

### [src/game/jkx/ai/JediTactics.h](../../src/game/jkx/ai/JediTactics.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 9 | [`JediRankStyle`](../../src/game/jkx/ai/JediTactics.h#L9) | — |
| 23 | [`JediOpeningStyle`](../../src/game/jkx/ai/JediTactics.h#L23) | — |
| 42 | [`JediSaberStyle`](../../src/game/jkx/ai/JediTactics.h#L42) | — |
| 61 | [`JediLockInput`](../../src/game/jkx/ai/JediTactics.h#L61) | — |
| 79 | [`JediRoamAggression`](../../src/game/jkx/ai/JediTactics.h#L79) | [M085](#m085) · Retained · component of paired rule |
| 89 | [`JediPositionalLunge`](../../src/game/jkx/ai/JediTactics.h#L89) | [M007](#m007) · Retained · component of paired rule |
| 95 | [`JediRearTraceRange`](../../src/game/jkx/ai/JediTactics.h#L95) | — |
| 112 | [`JediPickBackStab`](../../src/game/jkx/ai/JediTactics.h#L112) | [M006](#m006) · Already aligned |
| 122 | [`JediRequestsGroundedSaber`](../../src/game/jkx/ai/JediTactics.h#L122) | — |
| 126 | [`JediAllowsLocomotion`](../../src/game/jkx/ai/JediTactics.h#L126) | — |
| 142 | [`JediRearAttack`](../../src/game/jkx/ai/JediTactics.h#L142) | — |
| 159 | [`JediUsesAttackQuadrant`](../../src/game/jkx/ai/JediTactics.h#L159) | — |
| 165 | [`JediAttackFromQuad`](../../src/game/jkx/ai/JediTactics.h#L165) | [M003](#m003) · Retained · component of paired rule |
| 185 | [`JediBreakGrip`](../../src/game/jkx/ai/JediTactics.h#L185) | — |
| 191 | [`JediLateralFlip`](../../src/game/jkx/ai/JediTactics.h#L191) | — |
| 202 | [`JediTimerActive`](../../src/game/jkx/ai/JediTactics.h#L202) | — |
| 207 | [`JediWalkButton`](../../src/game/jkx/ai/JediTactics.h#L207) | — |
| 226 | [`JediReCalcParryTime`](../../src/game/jkx/ai/JediTactics.h#L226) | [M101](#m101) · Renamed from `JediParryDelay` |
| 262 | [`JediCloseDefense`](../../src/game/jkx/ai/JediTactics.h#L262) | — |
| 284 | [`JediFailedStrafe`](../../src/game/jkx/ai/JediTactics.h#L284) | — |
| 305 | [`JediJumpGuard`](../../src/game/jkx/ai/JediTactics.h#L305) | — |
| 316 | [`JediStrongJump`](../../src/game/jkx/ai/JediTactics.h#L316) | — |
| 326 | [`JediFlipTarget`](../../src/game/jkx/ai/JediTactics.h#L326) | — |
| 333 | [`JediTryFlipAttack`](../../src/game/jkx/ai/JediTactics.h#L333) | — |
| 339 | [`JediInPowerRange`](../../src/game/jkx/ai/JediTactics.h#L339) | — |
| 344 | [`JediHoldThrow`](../../src/game/jkx/ai/JediTactics.h#L344) | — |
| 348 | [`JediReleaseThrow`](../../src/game/jkx/ai/JediTactics.h#L348) | — |
| 353 | [`JediFlipYaw`](../../src/game/jkx/ai/JediTactics.h#L353) | — |
| 363 | [`JediRangedOpportunity`](../../src/game/jkx/ai/JediTactics.h#L363) | — |
| 374 | [`JediGripThrower`](../../src/game/jkx/ai/JediTactics.h#L374) | — |
| 380 | [`JediChooseHandPower`](../../src/game/jkx/ai/JediTactics.h#L380) | — |
| 385 | [`JediCanStartChannel`](../../src/game/jkx/ai/JediTactics.h#L385) | — |
| 394 | [`JediMatchSpeed`](../../src/game/jkx/ai/JediTactics.h#L394) | — |
| 420 | [`JediTauntResponse`](../../src/game/jkx/ai/JediTactics.h#L420) | — |
| 429 | [`JediGripTaunt`](../../src/game/jkx/ai/JediTactics.h#L429) | — |
| 438 | [`JediHitGloat`](../../src/game/jkx/ai/JediTactics.h#L438) | — |
| 446 | [`JediAttackVoice`](../../src/game/jkx/ai/JediTactics.h#L446) | — |
| 452 | [`JediTauntEvent`](../../src/game/jkx/ai/JediTactics.h#L452) | — |
| 466 | [`JediPursuitSpeech`](../../src/game/jkx/ai/JediTactics.h#L466) | — |
| 479 | [`JediCombatIdle`](../../src/game/jkx/ai/JediTactics.h#L479) | — |
| 502 | [`JediSwingApproaches`](../../src/game/jkx/ai/JediTactics.h#L502) | — |
| 515 | [`JediSaberBusy`](../../src/game/jkx/ai/JediTactics.h#L515) | [M103](#m103) · Already aligned |
| 521 | [`JediLowJump`](../../src/game/jkx/ai/JediTactics.h#L521) | — |
| 529 | [`JediEvasionCharge`](../../src/game/jkx/ai/JediTactics.h#L529) | — |
| 535 | [`JediCanUseWall`](../../src/game/jkx/ai/JediTactics.h#L535) | — |
| 542 | [`JediLandingKnockdown`](../../src/game/jkx/ai/JediTactics.h#L542) | — |
| 552 | [`JediJumpOffDirection`](../../src/game/jkx/ai/JediTactics.h#L552) | — |
| 565 | [`JediTakeoffClip`](../../src/game/jkx/ai/JediTactics.h#L565) | Calls [`DirectionalJumpClip`](../../src/game/jkx/gamesys/Jump.h#L5) |
| 572 | [`JediLandingClip`](../../src/game/jkx/ai/JediTactics.h#L572) | — |
| 593 | [`JediChaseLanding`](../../src/game/jkx/ai/JediTactics.h#L593) | — |
| 610 | [`JediFacingCommand`](../../src/game/jkx/ai/JediTactics.h#L610) | — |
| 621 | [`JediFacingEnemy`](../../src/game/jkx/ai/JediTactics.h#L621) | — |
| 633 | [`JediRecentOpponent`](../../src/game/jkx/ai/JediTactics.h#L633) | — |
| 639 | [`CheckForStrongAttackMomentum`](../../src/game/jkx/ai/JediTactics.h#L639) | [M064](#m064) · Renamed from `StrongAttackMomentum` |
| 653 | [`ThrowRadius`](../../src/game/jkx/ai/JediTactics.h#L653) | — |
| 658 | [`JediThrowStrength`](../../src/game/jkx/ai/JediTactics.h#L658) | — |
| 668 | [`ForceThrowHold`](../../src/game/jkx/ai/JediTactics.h#L668) | — |
| 673 | [`JediPainDefenseDelay`](../../src/game/jkx/ai/JediTactics.h#L673) | — |
| 686 | [`JediRetryFollowJump`](../../src/game/jkx/ai/JediTactics.h#L686) | — |
| 691 | [`JediHuntResult`](../../src/game/jkx/ai/JediTactics.h#L691) | — |
| 712 | [`JediChaseStep`](../../src/game/jkx/ai/JediTactics.h#L712) | — |
| 725 | [`JediJumpFloorProbe`](../../src/game/jkx/ai/JediTactics.h#L725) | — |
| 733 | [`JediWallJumpEligible`](../../src/game/jkx/ai/JediTactics.h#L733) | — |
| 744 | [`JediWallMove`](../../src/game/jkx/ai/JediTactics.h#L744) | [M100](#m100) · Retained · component of paired rule |
| 766 | [`JediButterfly`](../../src/game/jkx/ai/JediTactics.h#L766) | [M100](#m100) · Retained · component of paired rule |
| 775 | [`JediDuckDuration`](../../src/game/jkx/ai/JediTactics.h#L775) | — |
| 791 | [`JediGuardSide`](../../src/game/jkx/ai/JediTactics.h#L791) | — |
| 823 | [`JediLateralCommand`](../../src/game/jkx/ai/JediTactics.h#L823) | — |
| 842 | [`JediAttackStrafe`](../../src/game/jkx/ai/JediTactics.h#L842) | — |
| 847 | [`JediLockPressChance`](../../src/game/jkx/ai/JediTactics.h#L847) | — |
| 857 | [`JediAttackRequest`](../../src/game/jkx/ai/JediTactics.h#L857) | — |

### [src/game/jkx/ai/MouseDroid.cpp](../../src/game/jkx/ai/MouseDroid.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 53 | [`jkxMouseDroid::Pain`](../../src/game/jkx/ai/MouseDroid.cpp#L53) | — |

### [src/game/jkx/ai/NPC.cpp](../../src/game/jkx/ai/NPC.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 32 | [`jkxNPC::PlayNumberedVoice`](../../src/game/jkx/ai/NPC.cpp#L32) | Inherited Jedi speech playback |
| 391 | [`jkxNPC::ForcedMarch`](../../src/game/jkx/ai/NPC.cpp#L391) | — |
| 1215 | [`jkxNPC::NearestVisibleEnemy`](../../src/game/jkx/ai/NPC.cpp#L1215) | — |
| 1250 | [`jkxNPC::RecordPlayerOpponent`](../../src/game/jkx/ai/NPC.cpp#L1250) | — |
| 1657 | [`jkxNPC::CheckEnemyStealth`](../../src/game/jkx/ai/NPC.cpp#L1657) | [M133](#m133) · Already aligned |
| 1742 | [`jkxNPC::CheckForEnemy`](../../src/game/jkx/ai/NPC.cpp#L1742) | — |
| 2239 | [`jkxNPC::Event_SetActor`](../../src/game/jkx/ai/NPC.cpp#L2239) | — |
| 3187 | [`jkxNPC::ApplySaberShoveDelta`](../../src/game/jkx/ai/NPC.cpp#L3187) | — |

### [src/game/jkx/ai/NPC.h](../../src/game/jkx/ai/NPC.h)

Declaration, data table or other file-level reference.

### [src/game/jkx/ai/NPCPain.h](../../src/game/jkx/ai/NPCPain.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 14 | [`NPCPainChance`](../../src/game/jkx/ai/NPCPain.h#L14) | — |

### [src/game/jkx/ai/NPC_Weapon.cpp](../../src/game/jkx/ai/NPC_Weapon.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 37 | [`jkxNPC::UpdateFollowerAim`](../../src/game/jkx/ai/NPC_Weapon.cpp#L37) | — |
| 517 | [`jkxNPC::EnsureWeaponAttachment`](../../src/game/jkx/ai/NPC_Weapon.cpp#L517) | — |
| 865 | [`jkxNPC::EnemyInSaberDuel`](../../src/game/jkx/ai/NPC_Weapon.cpp#L865) | [M134](#m134) · Retained · component of paired rule |
| 889 | [`jkxNPC::InfantryShotAvailable`](../../src/game/jkx/ai/NPC_Weapon.cpp#L889) | [M134](#m134) · Retained · component of paired rule |

### [src/game/jkx/ai/Squad.cpp](../../src/game/jkx/ai/Squad.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 561 | [`jkxNPC::AssignManeuver`](../../src/game/jkx/ai/Squad.cpp#L561) | [M137](#m137) · Retained · component of paired rule |

### [src/game/jkx/ai/SquadTactics.h](../../src/game/jkx/ai/SquadTactics.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 8 | [`CanYieldWeapon`](../../src/game/jkx/ai/SquadTactics.h#L8) | [M135](#m135) · Retained · component of paired rule |
| 21 | [`SurrenderToOpponent`](../../src/game/jkx/ai/SquadTactics.h#L21) | [M135](#m135) · Retained · component of paired rule |
| 87 | [`AllowsSquadWeapon`](../../src/game/jkx/ai/SquadTactics.h#L87) | [M136](#m136) · Retained · component of paired rule |
| 92 | [`UnderFirePointFlags`](../../src/game/jkx/ai/SquadTactics.h#L92) | [M137](#m137) · Retained · component of paired rule |
| 120 | [`EnemyMorale`](../../src/game/jkx/ai/SquadTactics.h#L120) | [M136](#m136), [M137](#m137) · Retained · component of paired rule |

### [src/game/jkx/ai/Stormtrooper.cpp](../../src/game/jkx/ai/Stormtrooper.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 425 | [`jkxStormtrooper::CheckSurrender`](../../src/game/jkx/ai/Stormtrooper.cpp#L425) | [M135](#m135) · Already aligned |

### [src/game/jkx/entity/Maglock.cpp](../../src/game/jkx/entity/Maglock.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 72 | [`jkxMaglock::Damage`](../../src/game/jkx/entity/Maglock.cpp#L72) | — |

### [src/game/jkx/entity/SeveredLimb.cpp](../../src/game/jkx/entity/SeveredLimb.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 30 | [`CutPart`](../../src/game/jkx/entity/SeveredLimb.cpp#L30) | — |
| 74 | [`VisibleCutSurface`](../../src/game/jkx/entity/SeveredLimb.cpp#L74) | — |
| 89 | [`CutSurfaceMask`](../../src/game/jkx/entity/SeveredLimb.cpp#L89) | — |
| 118 | [`jkxSeveredLimb::MapTraceSurfaces`](../../src/game/jkx/entity/SeveredLimb.cpp#L118) | [M063](#m063) · Retained · geometry or physics |
| 140 | [`jkxSeveredLimb::CanSever`](../../src/game/jkx/entity/SeveredLimb.cpp#L140) | [M062](#m062) · Retained · geometry or physics |
| 192 | [`jkxSeveredLimb::RecordLocationDamage`](../../src/game/jkx/entity/SeveredLimb.cpp#L192) | — |
| 211 | [`jkxSeveredLimb::Capture`](../../src/game/jkx/entity/SeveredLimb.cpp#L211) | — |
| 253 | [`jkxSeveredLimb::Detach`](../../src/game/jkx/entity/SeveredLimb.cpp#L253) | [M061](#m061) · Retained · geometry or physics |
| 260 | [`jkxSeveredLimb::Detach`](../../src/game/jkx/entity/SeveredLimb.cpp#L260) | [M061](#m061) · Retained · geometry or physics |
| 421 | [`jkxSeveredLimb::GetPhysicsToVisualTransform`](../../src/game/jkx/entity/SeveredLimb.cpp#L421) | — |
| 427 | [`jkxSeveredLimb::Think`](../../src/game/jkx/entity/SeveredLimb.cpp#L427) | [M061](#m061) · Retained · SDK dispatch |
| 435 | [`jkxSeveredLimb::Save`](../../src/game/jkx/entity/SeveredLimb.cpp#L435) | — |
| 447 | [`jkxSeveredLimb::Restore`](../../src/game/jkx/entity/SeveredLimb.cpp#L447) | — |

### [src/game/jkx/entity/SeveredLimb.h](../../src/game/jkx/entity/SeveredLimb.h)

Declaration, data table or other file-level reference.

### [src/game/jkx/sp/hud/Datapad.cpp](../../src/game/jkx/sp/hud/Datapad.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 40 | [`UpdateDatapadSelection`](../../src/game/jkx/sp/hud/Datapad.cpp#L40) | — |

### [src/game/jkx/hud/ClassicHudJK2.cpp](../../src/game/jkx/hud/ClassicHudJK2.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 55 | [`DrawClassicHud`](../../src/game/jkx/hud/ClassicHud.cpp#L55) | [M139](#m139) · Retained · SDK integration |

### [src/game/jkx/gamesys/ForceJump.inl](../../src/game/jkx/gamesys/ForceJump.inl)

| Line | Definition | Crosswalk |
|---:|---|---|
| 6 | [`SetJumpPose`](../../src/game/jkx/gamesys/ForceJump.inl#L6) | — |
| 19 | [`JumpCameraAllowsFlip`](../../src/game/jkx/gamesys/ForceJump.inl#L19) | — |
| 24 | [`ForceLandingClip`](../../src/game/jkx/gamesys/ForceJump.inl#L24) | — |
| 34 | [`LandFromJump`](../../src/game/jkx/gamesys/ForceJump.inl#L34) | [M069](#m069), [M127](#m127) · Retained · component of paired rule |
| 61 | [`SelectRisingPose`](../../src/game/jkx/gamesys/ForceJump.inl#L61) | [M069](#m069), [M070](#m070) · Retained · combined rules |
| 79 | [`ExtendForceJump`](../../src/game/jkx/gamesys/ForceJump.inl#L79) | [M069](#m069), [M125](#m125), [M127](#m127), [M132](#m132) · Retained · combined rules |
| 135 | [`JumpTrace`](../../src/game/jkx/gamesys/ForceJump.inl#L135) | — |
| 141 | [`UpdateAcrobatics`](../../src/game/jkx/gamesys/ForceJump.inl#L141) | [M069](#m069), [M071](#m071) · Retained · combined rules |

### [src/game/jkx/gamesys/Jump.h](../../src/game/jkx/gamesys/Jump.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 5 | [`DirectionalJumpClip`](../../src/game/jkx/gamesys/Jump.h#L5) | [M070](#m070) · Retained · component of paired rule |

### [src/game/jkx/weapon/Blaster.h](../../src/game/jkx/weapon/Blaster.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 9 | [`ExplodesOnSaberGuard`](../../src/game/jkx/weapon/Blaster.h#L9) | — |
| 16 | [`SaberMissileWeapon`](../../src/game/jkx/weapon/Blaster.h#L16) | — |

### [src/game/jkx/weapon/ForceGrip.h](../../src/game/jkx/weapon/ForceGrip.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 9 | [`GripJoint`](../../src/game/jkx/weapon/ForceGrip.h#L9) | — |
| 19 | [`StartGripHold`](../../src/game/jkx/weapon/ForceGrip.h#L19) | — |
| 28 | [`GripVictimPose`](../../src/game/jkx/weapon/ForceGrip.h#L28) | — |
| 49 | [`UpdateGripHold`](../../src/game/jkx/weapon/ForceGrip.h#L49) | [M123](#m123) · Retained · component of paired rule |
| 83 | [`TurnGrippedNPC`](../../src/game/jkx/weapon/ForceGrip.h#L83) | — |
| 119 | [`ReleaseGripHold`](../../src/game/jkx/weapon/ForceGrip.h#L119) | — |

### [src/game/jkx/weapon/ForceLightning.h](../../src/game/jkx/weapon/ForceLightning.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 11 | [`LightningHand`](../../src/game/jkx/weapon/ForceLightning.h#L11) | — |
| 21 | [`ForceLightningDamage`](../../src/game/jkx/weapon/ForceLightning.h#L21) | [M124](#m124) · Retained · component of paired rule |
| 60 | [`ShootNarrowLightning`](../../src/game/jkx/weapon/ForceLightning.h#L60) | [M124](#m124) · Retained · component of paired rule |
| 91 | [`ShootWideLightning`](../../src/game/jkx/weapon/ForceLightning.h#L91) | [M124](#m124) · Retained · component of paired rule |

### [src/game/jkx/weapon/ForcePresentation.h](../../src/game/jkx/weapon/ForcePresentation.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 5 | [`PlayForceCue`](../../src/game/jkx/weapon/ForcePresentation.h#L5) | — |
| 131 | [`ClearForceArc`](../../src/game/jkx/weapon/ForcePresentation.h#L131) | — |
| 138 | [`PresentForceArc`](../../src/game/jkx/weapon/ForcePresentation.h#L138) | — |

### [src/game/jkx/weapon/ForceSpeed.h](../../src/game/jkx/weapon/ForceSpeed.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 6 | [`ForceSpeedScale`](../../src/game/jkx/weapon/ForceSpeed.h#L6) | [M120](#m120) · Retained · component of paired rule |
| 10 | [`PlayerForceTimeScale`](../../src/game/jkx/weapon/ForceSpeed.h#L10) | [M120](#m120) · Retained · presentation |
| 17 | [`ForceMovementRate`](../../src/game/jkx/weapon/ForceSpeed.h#L17) | Calls [`PlayerForceTimeScale`](../../src/game/jkx/weapon/ForceSpeed.h#L10) |

### [src/game/jkx/weapon/HitLocation.h](../../src/game/jkx/weapon/HitLocation.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 88 | [`HumanoidHitWeight`](../../src/game/jkx/weapon/HitLocation.h#L88) | [M063](#m063) · Retained · geometry or physics |

### [src/game/jkx/weapon/JK2CombatPolicy.h](../../src/game/jkx/weapon/JK2CombatPolicy.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 7 | [`ReflectSaberBolt`](../../src/game/jkx/weapon/JK2CombatPolicy.h#L7) | — |
| 123 | [`GiveWeaponName`](../../src/game/jkx/weapon/JK2CombatPolicy.h#L123) | — |
| 180 | [`SaberFlightSpeed`](../../src/game/jkx/weapon/JK2CombatPolicy.h#L180) | — |

### [src/game/jkx/weapon/LooseSaber.cpp](../../src/game/jkx/weapon/LooseSaber.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 9 | [`CopyHiltState`](../../src/game/jkx/weapon/LooseSaber.cpp#L9) | — |
| 16 | [`jkxLooseSaber::Release`](../../src/game/jkx/weapon/LooseSaber.cpp#L16) | — |
| 40 | [`jkxLooseSaber::Take`](../../src/game/jkx/weapon/LooseSaber.cpp#L40) | — |
| 60 | [`jkxLooseSaber::Spawn`](../../src/game/jkx/weapon/LooseSaber.cpp#L60) | — |
| 65 | [`TraceHiltCheckpoint`](../../src/game/jkx/weapon/LooseSaber.cpp#L65) | — |
| 73 | [`jkxLooseSaber::Save`](../../src/game/jkx/weapon/LooseSaber.cpp#L73) | — |
| 78 | [`jkxLooseSaber::Restore`](../../src/game/jkx/weapon/LooseSaber.cpp#L78) | — |
| 83 | [`jkxLooseSaber::Finish`](../../src/game/jkx/weapon/LooseSaber.cpp#L83) | — |
| 99 | [`jkxLooseSaber::PositionModel`](../../src/game/jkx/weapon/LooseSaber.cpp#L99) | — |
| 115 | [`jkxLooseSaber::Think`](../../src/game/jkx/weapon/LooseSaber.cpp#L115) | Calls [`jkx::HandleHiltImpact`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1434), [`TraceSaberCatch`](../../src/game/jkx/weapon/SaberBlade.h#L342) |

### [src/game/jkx/weapon/LooseSaber.h](../../src/game/jkx/weapon/LooseSaber.h)

Declaration, data table or other file-level reference.

### [src/game/jkx/weapon/SaberBlade.h](../../src/game/jkx/weapon/SaberBlade.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 11 | [`OutcastActorOrigin`](../../src/game/jkx/weapon/SaberBlade.h#L11) | — |
| 17 | [`SaberWristObstructed`](../../src/game/jkx/weapon/SaberBlade.h#L17) | — |
| 22 | [`TraceHeldBlade`](../../src/game/jkx/weapon/SaberBlade.h#L22) | — |
| 35 | [`SaberThrowHand`](../../src/game/jkx/weapon/SaberBlade.h#L35) | — |
| 41 | [`ClearSaberLaunch`](../../src/game/jkx/weapon/SaberBlade.h#L41) | [M047](#m047) · Retained · geometry or physics |
| 51 | [`ThrownSaberEnemy`](../../src/game/jkx/weapon/SaberBlade.h#L51) | [M052](#m052) · Retained · combined rules |
| 109 | [`HasEquippedSaber`](../../src/game/jkx/weapon/SaberBlade.h#L109) | — |
| 118 | [`BounceReturningHilt`](../../src/game/jkx/weapon/SaberBlade.h#L118) | — |
| 158 | [`ReturningHiltDistance`](../../src/game/jkx/weapon/SaberBlade.h#L158) | — |
| 162 | [`HiltSpinSpeed`](../../src/game/jkx/weapon/SaberBlade.h#L162) | — |
| 167 | [`FlyingHiltAngles`](../../src/game/jkx/weapon/SaberBlade.h#L167) | — |
| 174 | [`LooseHiltAngles`](../../src/game/jkx/weapon/SaberBlade.h#L174) | — |
| 179 | [`SetLooseHiltSpin`](../../src/game/jkx/weapon/SaberBlade.h#L179) | — |
| 191 | [`SaberHumSample`](../../src/game/jkx/weapon/SaberBlade.h#L191) | [M055](#m055) · Retained · presentation |
| 205 | [`UpdateHeldSaberHum`](../../src/game/jkx/weapon/SaberBlade.h#L205) | [M055](#m055) · Retained · presentation |
| 231 | [`StopFlightSound`](../../src/game/jkx/weapon/SaberBlade.h#L231) | [M055](#m055) · Retained · presentation |
| 244 | [`UpdateFlightSound`](../../src/game/jkx/weapon/SaberBlade.h#L244) | Calls [`SaberHumSample`](../../src/game/jkx/weapon/SaberBlade.h#L191) |
| 275 | [`PlayHiltSound`](../../src/game/jkx/weapon/SaberBlade.h#L275) | — |
| 293 | [`StepDroppedHilt`](../../src/game/jkx/weapon/SaberBlade.h#L293) | Calls [`jkx::HandleHiltImpact`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1434) |
| 342 | [`TraceSaberCatch`](../../src/game/jkx/weapon/SaberBlade.h#L342) | [M048](#m048) · Retained · geometry or physics |
| 349 | [`HasActiveSaber`](../../src/game/jkx/weapon/SaberBlade.h#L349) | — |
| 353 | [`SaberHiltDefinition`](../../src/game/jkx/weapon/SaberBlade.h#L353) | — |
| 357 | [`SaberHiltSocket`](../../src/game/jkx/weapon/SaberBlade.h#L357) | — |
| 372 | [`InitDisarmAngles`](../../src/game/jkx/weapon/SaberBlade.h#L372) | — |
| 387 | [`SaberFlightModel`](../../src/game/jkx/weapon/SaberBlade.h#L387) | — |
| 410 | [`ClearSaberLight`](../../src/game/jkx/weapon/SaberBlade.h#L410) | — |
| 417 | [`PresentSaberLight`](../../src/game/jkx/weapon/SaberBlade.h#L417) | — |
| 457 | [`ClearSaberBlade`](../../src/game/jkx/weapon/SaberBlade.h#L457) | — |
| 466 | [`PresentSaberBlade`](../../src/game/jkx/weapon/SaberBlade.h#L466) | [M056](#m056) · Retained · presentation |

### [src/game/jkx/weapon/SaberBodyTrace.h](../../src/game/jkx/weapon/SaberBodyTrace.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 7 | [`SaberClashForSweep`](../../src/game/jkx/weapon/SaberBodyTrace.h#L7) | WP_SaberDamageTrace contact feedback |
| 14 | [`SaberDamageBeforeGuard`](../../src/game/jkx/weapon/SaberBodyTrace.h#L14) | — |
| 21 | [`SaberBoundsDamage`](../../src/game/jkx/weapon/SaberBodyTrace.h#L21) | — |
| 36 | [`ContactDistance`](../../src/game/jkx/weapon/SaberBodyTrace.h#L36) | — |
| 52 | [`Set`](../../src/game/jkx/weapon/SaberBodyTrace.h#L52) | — |
| 73 | [`Outside`](../../src/game/jkx/weapon/SaberBodyTrace.h#L73) | — |
| 82 | [`ContactDistance`](../../src/game/jkx/weapon/SaberBodyTrace.h#L82) | — |
| 105 | [`SaberBodyIntervals`](../../src/game/jkx/weapon/SaberBodyTrace.h#L105) | — |

### [src/game/jkx/weapon/SaberClash.h](../../src/game/jkx/weapon/SaberClash.h)

Declaration, data table or other file-level reference.

### [src/game/jkx/weapon/SaberLock.h](../../src/game/jkx/weapon/SaberLock.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 24 | [`LockLeadCut`](../../src/game/jkx/weapon/SaberLock.h#L24) | [M034](#m034) · Retained · component of paired rule |
| 36 | [`ClashPower`](../../src/game/jkx/weapon/SaberLock.h#L36) | — |
| 42 | [`GuardLockEligible`](../../src/game/jkx/weapon/SaberLock.h#L42) | [M034](#m034) · Retained · component of paired rule |
| 56 | [`LockClip`](../../src/game/jkx/weapon/SaberLock.h#L56) | [M035](#m035) · Retained · component of paired rule |
| 62 | [`LockPair`](../../src/game/jkx/weapon/SaberLock.h#L62) | [M035](#m035) · Retained · component of paired rule |
| 77 | [`LockForCut`](../../src/game/jkx/weapon/SaberLock.h#L77) | [M034](#m034) · Retained · component of paired rule |
| 103 | [`LockStep`](../../src/game/jkx/weapon/SaberLock.h#L103) | — |
| 109 | [`AdvanceLockFrame`](../../src/game/jkx/weapon/SaberLock.h#L109) | [M038](#m038) · Retained · component of paired rule |
| 132 | [`LockFinisher`](../../src/game/jkx/weapon/SaberLock.h#L132) | [M040](#m040) · Retained · combined rules |
| 150 | [`LockRelease`](../../src/game/jkx/weapon/SaberLock.h#L150) | [M040](#m040) · Retained · combined rules |

### [src/game/jkx/weapon/SaberModelTrace.h](../../src/game/jkx/weapon/SaberModelTrace.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 6 | [`TraceSaberBody`](../../src/game/jkx/weapon/SaberModelTrace.h#L6) | [M027](#m027) · Retained · geometry or physics |

### [src/game/jkx/weapon/SaberMoveController.cpp](../../src/game/jkx/weapon/SaberMoveController.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 35 | [`AdjustSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp#L35) | Calls [`PlayerForceTimeScale`](../../src/game/jkx/weapon/ForceSpeed.h#L10) |
| 50 | [`jkx::MeleeParryClip`](../../src/game/jkx/weapon/SaberMoveController.cpp#L50) | — |
| 80 | [`idPlayer::Event_SaberHandFinisher`](../../src/game/jkx/weapon/SaberMoveController.cpp#L80) | — |
| 99 | [`jkxSaberMoveController::Reset`](../../src/game/jkx/weapon/SaberMoveController.cpp#L99) | — |
| 105 | [`jkxSaberMoveController::SetSaberMove`](../../src/game/jkx/weapon/SaberMoveController.cpp#L105) | [M002](#m002) · Renamed from `SetMove` |
| 114 | [`jkxSaberMoveController::Committed`](../../src/game/jkx/weapon/SaberMoveController.cpp#L114) | — |
| 118 | [`jkxSaberMoveController::MayStart`](../../src/game/jkx/weapon/SaberMoveController.cpp#L118) | [M001](#m001) · Retained · component of paired rule |
| 148 | [`jkxSaberMoveController::PlaySwingSound`](../../src/game/jkx/weapon/SaberMoveController.cpp#L148) | [M002](#m002) · Retained · presentation |
| 171 | [`jkxSaberMoveController::BindPose`](../../src/game/jkx/weapon/SaberMoveController.cpp#L171) | [M002](#m002), [M016](#m016) · Retained · presentation |
| 216 | [`jkxSaberMoveController::Save`](../../src/game/jkx/weapon/SaberMoveController.cpp#L216) | — |
| 238 | [`jkxSaberMoveController::Restore`](../../src/game/jkx/weapon/SaberMoveController.cpp#L238) | — |
| 272 | [`jkxSaberMoveController::AttackMoveForQuad`](../../src/game/jkx/weapon/SaberMoveController.cpp#L272) | [M012](#m012) · Renamed from `Cut` |
| 281 | [`jkxSaberMoveController::Start`](../../src/game/jkx/weapon/SaberMoveController.cpp#L281) | [M011](#m011) · Retained · component of paired rule |
| 286 | [`jkxSaberMoveController::Chain`](../../src/game/jkx/weapon/SaberMoveController.cpp#L286) | [M011](#m011) · Retained · component of paired rule |
| 291 | [`jkxSaberMoveController::CanChain`](../../src/game/jkx/weapon/SaberMoveController.cpp#L291) | [M010](#m010) · Retained · combined rules |
| 312 | [`jkxSaberMoveController::Clip`](../../src/game/jkx/weapon/SaberMoveController.cpp#L312) | [M015](#m015) · Retained · component of paired rule |
| 328 | [`jkxSaberMoveController::Rate`](../../src/game/jkx/weapon/SaberMoveController.cpp#L328) | — |
| 345 | [`jkxSaberMoveController::FullBody`](../../src/game/jkx/weapon/SaberMoveController.cpp#L345) | — |
| 369 | [`jkxSaberMoveController::Phase`](../../src/game/jkx/weapon/SaberMoveController.cpp#L369) | [M018](#m018) · Retained · combined rules |
| 394 | [`jkxSaberMoveController::Special`](../../src/game/jkx/weapon/SaberMoveController.cpp#L394) | — |
| 403 | [`jkxSaberMoveController::Successor`](../../src/game/jkx/weapon/SaberMoveController.cpp#L403) | [M001](#m001), [M010](#m010), [M011](#m011) · Retained · combined rules |
| 468 | [`jkxSaberMoveController::Reflect`](../../src/game/jkx/weapon/SaberMoveController.cpp#L468) | — |
| 479 | [`jkxSaberMoveController::Defense`](../../src/game/jkx/weapon/SaberMoveController.cpp#L479) | [M053](#m053) · Retained · combined rules |
| 490 | [`jkxSaberMoveController::Bounce`](../../src/game/jkx/weapon/SaberMoveController.cpp#L490) | Calls [`SaberBounceForAttack`](../../src/game/jkx/weapon/SaberMoveData.h#L193) |
| 494 | [`jkxSaberMoveController::Phase`](../../src/game/jkx/weapon/SaberMoveController.cpp#L494) | [M018](#m018) · Retained · combined rules |
| 498 | [`jkxSaberMoveController::TracePose`](../../src/game/jkx/weapon/SaberMoveController.cpp#L498) | — |
| 513 | [`LockCutForPose`](../../src/game/jkx/weapon/SaberMoveController.cpp#L513) | — |
| 525 | [`SaberTimeSlowed`](../../src/game/jkx/weapon/SaberMoveController.cpp#L525) | — |
| 612 | [`CompareWielders`](../../src/game/jkx/weapon/SaberMoveController.cpp#L612) | — |
| 616 | [`AddSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp#L616) | [M027](#m027), [M028](#m028) · Renamed from `AddBodySample` |
| 655 | [`SweepTriangles`](../../src/game/jkx/weapon/SaberMoveController.cpp#L655) | — |
| 680 | [`NeedsGuardSweep`](../../src/game/jkx/weapon/SaberMoveController.cpp#L680) | — |
| 676 | [`HeldGuardsMeet`](../../src/game/jkx/weapon/SaberMoveController.cpp#L676) | [M025](#m025) · Retained · geometry or physics |
| 720 | [`CollectHeldGuards`](../../src/game/jkx/weapon/SaberMoveController.cpp#L720) | Calls [`HeldGuardsMeet`](../../src/game/jkx/weapon/SaberMoveController.cpp#L676), [`SaberClosestPoints`](../../src/game/jkx/weapon/SaberSweep.h#L27) |
| 753 | [`SaberTraceRadius`](../../src/game/jkx/weapon/SaberMoveController.cpp#L753) | — |
| 770 | [`~saberTracePose_t`](../../src/game/jkx/weapon/SaberMoveController.cpp#L770) | — |
| 774 | [`Bind`](../../src/game/jkx/weapon/SaberMoveController.cpp#L774) | Calls [`jkxSeveredLimb::MapTraceSurfaces`](../../src/game/jkx/entity/SeveredLimb.cpp#L118) |
| 812 | [`Trace`](../../src/game/jkx/weapon/SaberMoveController.cpp#L812) | — |
| 862 | [`SaberDamageForTrace`](../../src/game/jkx/weapon/SaberMoveController.cpp#L862) | [M027](#m027) · Renamed from `SampleRay` |
| 1073 | [`SaberSweepDirection`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1073) | — |
| 1078 | [`SampleMovingBlade`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1078) | [M026](#m026) · Retained · geometry or physics |
| 1129 | [`FindHiltShove`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1129) | — |
| 1162 | [`TraceSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1162) | [M026](#m026), [M028](#m028) · Renamed from `CollectPass` |
| 1263 | [`PrepareSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1263) | [M029](#m029) · Renamed from `PrepareDamage` |
| 1316 | [`ClearDamageForEnt`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1316) | WP_SaberClearDamageForEntNum |
| 1334 | [`ApplySaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1334) | [M029](#m029), [M141](#m141) · Renamed from `ApplyPass` |
| 1423 | [`jkx::ThrownAimPoint`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1423) | — |
| 1434 | [`jkx::HandleHiltImpact`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1434) | [M044](#m044) · Retained · shared contact pass |
| 1462 | [`jkxSaberMoveController::ClearBladeHistory`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1462) | [M024](#m024) · Retained · shared contact pass |
| 1468 | [`jkxSaberMoveController::SubmitThrow`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1468) | [M044](#m044) · Retained · shared contact pass |
| 1521 | [`FindEnemyInCone`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1521) | [M106](#m106) · Renamed from `FindReflectionTarget` |
| 1553 | [`ApplyReflectionSpread`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1553) | Calls [`SaberInTransitionAny`](../../src/game/jkx/weapon/SaberMoveData.h#L249), [`SaberInSpecialAttack`](../../src/game/jkx/weapon/SaberOffense.h#L44) |
| 1573 | [`jkxSaberMoveController::ReflectedBoltDirection`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1573) | [M054](#m054) · Retained · shared contact pass |
| 1624 | [`jkxSaberMoveController::UpdateGuardClip`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1624) | — |
| 1752 | [`jkxSaberMoveController::SubmitBlade`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1752) | [M024](#m024) · Retained · shared contact pass |
| 1848 | [`DeflectionDot`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1848) | [M030](#m030) · Retained · geometry or physics |
| 1917 | [`DecideGuards`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1917) | [M030](#m030), [M031](#m031) · Retained · shared contact pass |
| 1982 | [`HeldController`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1982) | — |
| 1998 | [`SaberLockStrength`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1998) | [M039](#m039) · Renamed from `LockStrength` |
| 2013 | [`PlayLockExertion`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2013) | — |
| 2048 | [`PlaySaberPainVoice`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2048) | — |
| 2064 | [`PlayLockLossVoice`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2064) | — |
| 2078 | [`PlayLockReaction`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2078) | — |
| 2101 | [`StandingTop`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2101) | — |
| 2109 | [`LockBodyFraction`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2109) | — |
| 2147 | [`SaberLockAnim`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2147) | [M037](#m037) · Renamed from `PlayingLockPose` |
| 2157 | [`AlignLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2157) | [M035](#m035), [M036](#m036) · Retained · component of paired rule |
| 2212 | [`jkxSaberMoveController::ProbeVictims`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2212) | Calls [`TraceSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1162), [`HeldGuardsMeet`](../../src/game/jkx/weapon/SaberMoveController.cpp#L676), [`SaberClosestPoints`](../../src/game/jkx/weapon/SaberSweep.h#L27) |
| 2401 | [`jkxSaberMoveController::Discontinuity`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2401) | Calls [`jkxSaberMoveController::ClearBladeHistory`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1462), [`jkxSaberMoveController::UpdateSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2939) |
| 2413 | [`jkxSaberMoveController::InKnockaway`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2413) | — |
| 2419 | [`jkxSaberMoveController::IsPaired`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2419) | — |
| 2428 | [`jkxSaberMoveController::AllowForceThrow`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2428) | Calls [`jkxSaberMoveController::BreakSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2659) |
| 2440 | [`jkxSaberMoveController::RestoreLockPose`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2440) | Calls [`SaberLockAnim`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2147), [`jkxSaberMoveController::ShowFrame`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2448) |
| 2448 | [`jkxSaberMoveController::ShowFrame`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2448) | [M036](#m036) · Retained · presentation |
| 2460 | [`DisarmHeldSaber`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2460) | — |
| 2473 | [`RejectLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2473) | — |
| 2481 | [`jkxSaberMoveController::BeginSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2481) | [M034](#m034), [M035](#m035) · Renamed from `BeginPair` |
| 2607 | [`jkxSaberMoveController::Pressure`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2607) | [M038](#m038) · Retained · component of paired rule |
| 2635 | [`LockReleaseDuration`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2635) | — |
| 2644 | [`jkxSaberMoveController::PlayLockRelease`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2644) | [M040](#m040), [M041](#m041) · Retained · presentation |
| 2659 | [`jkxSaberMoveController::BreakSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2659) | [M041](#m041) · Renamed from `FinishPair` |
| 2939 | [`jkxSaberMoveController::UpdateSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2939) | [M038](#m038) · Renamed from `HoldPair` |
| 3173 | [`ResolveFlightMissiles`](../../src/game/jkx/weapon/SaberMoveController.cpp#L3173) | [M045](#m045) · Retained · shared contact pass |
| 3278 | [`jkxSaberMoveController::ResolveContacts`](../../src/game/jkx/weapon/SaberMoveController.cpp#L3278) | [M026](#m026), [M029](#m029), [M042](#m042) · Retained · shared contact pass |

### [src/game/jkx/weapon/SaberMoveController.h](../../src/game/jkx/weapon/SaberMoveController.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 21 | [`FlyingHiltMask`](../../src/game/jkx/weapon/SaberMoveController.h#L21) | — |
| 33 | [`Current`](../../src/game/jkx/weapon/SaberMoveController.h#L33) | — |
| 71 | [`PairedWith`](../../src/game/jkx/weapon/SaberMoveController.h#L71) | — |
| 74 | [`Paired`](../../src/game/jkx/weapon/SaberMoveController.h#L74) | — |
| 98 | [`StartTime`](../../src/game/jkx/weapon/SaberMoveController.h#L98) | — |
| 102 | [`EndTime`](../../src/game/jkx/weapon/SaberMoveController.h#L102) | — |
| 106 | [`LockWeaponUntil`](../../src/game/jkx/weapon/SaberMoveController.h#L106) | — |
| 112 | [`Blocking`](../../src/game/jkx/weapon/SaberMoveController.h#L112) | — |
| 117 | [`Play`](../../src/game/jkx/weapon/SaberMoveController.h#L117) | Calls [`jkxSaberMoveController::BindPose`](../../src/game/jkx/weapon/SaberMoveController.cpp#L171), [`jkxSaberMoveController::MayStart`](../../src/game/jkx/weapon/SaberMoveController.cpp#L118), [`jkxSaberMoveController::PlaySwingSound`](../../src/game/jkx/weapon/SaberMoveController.cpp#L148) |

### [src/game/jkx/weapon/SaberMoveData.cpp](../../src/game/jkx/weapon/SaberMoveData.cpp)

Declaration, data table or other file-level reference.

### [src/game/jkx/weapon/SaberMoveData.h](../../src/game/jkx/weapon/SaberMoveData.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 179 | [`FrontalSaberCut`](../../src/game/jkx/weapon/SaberMoveData.h#L179) | — |
| 193 | [`SaberBounceForAttack`](../../src/game/jkx/weapon/SaberMoveData.h#L193) | [M023](#m023) · Renamed from `BounceForAttack` |
| 203 | [`SaberInBrokenParry`](../../src/game/jkx/weapon/SaberMoveData.h#L203) | [M020](#m020) · Renamed from `InBrokenParry` |
| 208 | [`DeflectionMove`](../../src/game/jkx/weapon/SaberMoveData.h#L208) | [M030](#m030) · Retained · component of paired rule |
| 225 | [`GuardSkillDraw`](../../src/game/jkx/weapon/SaberMoveData.h#L225) | — |
| 233 | [`WeakGuardBreak`](../../src/game/jkx/weapon/SaberMoveData.h#L233) | — |
| 249 | [`SaberInTransitionAny`](../../src/game/jkx/weapon/SaberMoveData.h#L249) | [M019](#m019) · Already aligned |
| 256 | [`CanStartJumpAttack`](../../src/game/jkx/weapon/SaberMoveData.h#L256) | Calls [`SaberInTransitionAny`](../../src/game/jkx/weapon/SaberMoveData.h#L249) |
| 261 | [`AttackingAtClash`](../../src/game/jkx/weapon/SaberMoveData.h#L261) | Calls [`SaberInTransitionAny`](../../src/game/jkx/weapon/SaberMoveData.h#L249) |
| 265 | [`DefendingAtClash`](../../src/game/jkx/weapon/SaberMoveData.h#L265) | — |
| 269 | [`AttackAgainstGuard`](../../src/game/jkx/weapon/SaberMoveData.h#L269) | — |
| 274 | [`CanDeflectCut`](../../src/game/jkx/weapon/SaberMoveData.h#L274) | — |
| 278 | [`KnockAwayParry`](../../src/game/jkx/weapon/SaberMoveData.h#L278) | [M022](#m022) · Retained · component of paired rule |
| 282 | [`BrokenParryForParry`](../../src/game/jkx/weapon/SaberMoveData.h#L282) | [M021](#m021) · Renamed from `BrokenParryForGuard` |
| 302 | [`CanDisarmOnParry`](../../src/game/jkx/weapon/SaberMoveData.h#L302) | — |
| 307 | [`BrokenGuardDisarm`](../../src/game/jkx/weapon/SaberMoveData.h#L307) | — |
| 315 | [`ParryKnockdown`](../../src/game/jkx/weapon/SaberMoveData.h#L315) | [M032](#m032) · Retained · component of paired rule |
| 330 | [`KnockdownRecovery`](../../src/game/jkx/weapon/SaberMoveData.h#L330) | [M128](#m128) · Retained · combined rules |
| 351 | [`CutDisarmVelocity`](../../src/game/jkx/weapon/SaberMoveData.h#L351) | [M014](#m014) · Retained · geometry or physics |
| 360 | [`SpecialDamageWindow`](../../src/game/jkx/weapon/SaberMoveData.h#L360) | — |

### [src/game/jkx/weapon/SaberOffense.h](../../src/game/jkx/weapon/SaberOffense.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 13 | [`StrongJumpAttack`](../../src/game/jkx/weapon/SaberOffense.h#L13) | [M008](#m008) · Retained · combined rules |
| 20 | [`FlipOverVelocity`](../../src/game/jkx/weapon/SaberOffense.h#L20) | [M009](#m009) · Retained · geometry or physics |
| 29 | [`FlipOverMove`](../../src/game/jkx/weapon/SaberOffense.h#L29) | — |
| 33 | [`FlipOverAttack`](../../src/game/jkx/weapon/SaberOffense.h#L33) | [M009](#m009) · Retained · combined rules |
| 40 | [`SaberContactTolerance`](../../src/game/jkx/weapon/SaberOffense.h#L40) | — |
| 44 | [`SaberInSpecialAttack`](../../src/game/jkx/weapon/SaberOffense.h#L44) | [M017](#m017) · Renamed from `SpecialAttackClip` |
| 57 | [`SpinningSaberAnim`](../../src/game/jkx/weapon/SaberOffense.h#L57) | [M017](#m017) · Renamed from `SpinningSaberPose` |
| 82 | [`InSpecialJump`](../../src/game/jkx/weapon/SaberOffense.h#L82) | [M017](#m017) · Renamed from `SpecialJumpPose` |
| 100 | [`SaberSweepUsesArc`](../../src/game/jkx/weapon/SaberOffense.h#L100) | Calls [`SaberInTransitionAny`](../../src/game/jkx/weapon/SaberMoveData.h#L249), [`SaberInSpecialAttack`](../../src/game/jkx/weapon/SaberOffense.h#L44), [`InSpecialJump`](../../src/game/jkx/weapon/SaberOffense.h#L82) |
| 108 | [`SpinFlipOrRollPose`](../../src/game/jkx/weapon/SaberOffense.h#L108) | Calls [`SpinningSaberAnim`](../../src/game/jkx/weapon/SaberOffense.h#L57) |
| 152 | [`MasterSaberDefender`](../../src/game/jkx/weapon/SaberOffense.h#L152) | — |
| 159 | [`PowerLevelForSaberAnim`](../../src/game/jkx/weapon/SaberOffense.h#L159) | [M013](#m013) · Renamed from `SaberPosePower` |
| 188 | [`BreaksOrdinaryGuard`](../../src/game/jkx/weapon/SaberOffense.h#L188) | Calls [`PowerLevelForSaberAnim`](../../src/game/jkx/weapon/SaberOffense.h#L159), [`SaberInSpecialAttack`](../../src/game/jkx/weapon/SaberOffense.h#L44) |
| 204 | [`TryBladeParry`](../../src/game/jkx/weapon/SaberOffense.h#L204) | — |
| 211 | [`PlaySaberEntitySparks`](../../src/game/jkx/weapon/SaberOffense.h#L211) | [M033](#m033) · Retained · presentation |
| 242 | [`Begin`](../../src/game/jkx/weapon/SaberOffense.h#L242) | — |
| 252 | [`IsActive`](../../src/game/jkx/weapon/SaberOffense.h#L252) | — |
| 256 | [`Cancel`](../../src/game/jkx/weapon/SaberOffense.h#L256) | — |
| 260 | [`Save`](../../src/game/jkx/weapon/SaberOffense.h#L260) | — |
| 265 | [`Restore`](../../src/game/jkx/weapon/SaberOffense.h#L265) | — |

### [src/game/jkx/weapon/SaberPresentation.cpp](../../src/game/jkx/weapon/SaberPresentation.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 11 | [`jkxSaberPresentation::~jkxSaberPresentation`](../../src/game/jkx/weapon/SaberPresentation.cpp#L11) | — |
| 21 | [`jkxSaberPresentation::Clear`](../../src/game/jkx/weapon/SaberPresentation.cpp#L21) | — |
| 30 | [`jkxSaberPresentation::Present`](../../src/game/jkx/weapon/SaberPresentation.cpp#L30) | [M056](#m056) · Retained · presentation |
| 90 | [`jkxSaberPresentation::ClearTrail`](../../src/game/jkx/weapon/SaberPresentation.cpp#L90) | — |
| 98 | [`jkxSaberPresentation::ClearBladeLight`](../../src/game/jkx/weapon/SaberPresentation.cpp#L98) | — |
| 102 | [`jkxSaberPresentation::ClearBladeHalo`](../../src/game/jkx/weapon/SaberPresentation.cpp#L102) | — |
| 109 | [`jkxSaberPresentation::PresentBladeHalo`](../../src/game/jkx/weapon/SaberPresentation.cpp#L109) | — |
| 197 | [`jkxSaberPresentation::ClearBladeStreak`](../../src/game/jkx/weapon/SaberPresentation.cpp#L197) | — |
| 204 | [`jkxSaberPresentation::PresentBladeStreak`](../../src/game/jkx/weapon/SaberPresentation.cpp#L204) | — |
| 264 | [`jkxSaberPresentation::PresentTrail`](../../src/game/jkx/weapon/SaberPresentation.cpp#L264) | [M056](#m056) · Retained · presentation |
| 373 | [`jkxSaberPresentation::PresentScorch`](../../src/game/jkx/weapon/SaberPresentation.cpp#L373) | [M057](#m057) · Retained · presentation |
| 472 | [`BladeClashEffect`](../../src/game/jkx/weapon/SaberPresentation.cpp#L472) | [M033](#m033), [M059](#m059) · Retained · presentation |
| 477 | [`ClearBladeClash`](../../src/game/jkx/weapon/SaberPresentation.cpp#L477) | — |
| 505 | [`DrawBladeClash`](../../src/game/jkx/weapon/SaberPresentation.cpp#L505) | [M059](#m059) · Retained · presentation |

### [src/game/jkx/weapon/SaberPresentation.h](../../src/game/jkx/weapon/SaberPresentation.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 7 | [`jkxSaberPresentation`](../../src/game/jkx/weapon/SaberPresentation.h#L7) | — |
| 16 | [`IsVisible`](../../src/game/jkx/weapon/SaberPresentation.h#L16) | — |
| 20 | [`BladeHandle`](../../src/game/jkx/weapon/SaberPresentation.h#L20) | — |
| 28 | [`jkxSaberPresentation`](../../src/game/jkx/weapon/SaberPresentation.h#L28) | — |

### [src/game/jkx/weapon/SaberSweep.h](../../src/game/jkx/weapon/SaberSweep.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 19 | [`SaberClampFraction`](../../src/game/jkx/weapon/SaberSweep.h#L19) | — |
| 27 | [`SaberClosestPoints`](../../src/game/jkx/weapon/SaberSweep.h#L27) | [M025](#m025) · Retained · geometry or physics |
| 49 | [`SaberIntercepts`](../../src/game/jkx/weapon/SaberSweep.h#L49) | [M025](#m025) · Retained · geometry or physics |
| 64 | [`SeparatedTriangles`](../../src/game/jkx/weapon/SaberSweep.h#L64) | — |
| 81 | [`SweepTrianglesMeet`](../../src/game/jkx/weapon/SaberSweep.h#L81) | [M025](#m025) · Retained · geometry or physics |
| 103 | [`SaberOffenseSupported`](../../src/game/jkx/weapon/SaberSweep.h#L103) | — |
| 107 | [`SaberStyleIndex`](../../src/game/jkx/weapon/SaberSweep.h#L107) | — |
| 111 | [`SaberStyleDamageDef`](../../src/game/jkx/weapon/SaberSweep.h#L111) | — |
| 118 | [`SaberDamageScale`](../../src/game/jkx/weapon/SaberSweep.h#L118) | — |
| 141 | [`SaberQuadrantName`](../../src/game/jkx/weapon/SaberSweep.h#L141) | — |
| 146 | [`SaberStrikeDirection`](../../src/game/jkx/weapon/SaberSweep.h#L146) | — |
| 159 | [`SaberStrikeEnd`](../../src/game/jkx/weapon/SaberSweep.h#L159) | — |
| 163 | [`SaberBladeLengthAt`](../../src/game/jkx/weapon/SaberSweep.h#L163) | — |
| 176 | [`FlipDamageWindow`](../../src/game/jkx/weapon/SaberSweep.h#L176) | — |
| 183 | [`TraceSaberSweep`](../../src/game/jkx/weapon/SaberSweep.h#L183) | — |

### [src/game/jkx/weapon/WeaponFire.cpp](../../src/game/jkx/weapon/WeaponFire.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 46 | [`jkxWeaponFire::Equipped`](../../src/game/jkx/weapon/WeaponFire.cpp#L46) | — |
| 470 | [`jkxWeaponFire::OutOfAmmoChange`](../../src/game/jkx/weapon/WeaponFire.cpp#L470) | — |

### [src/game/jkx/weapon/WeaponSaber.cpp](../../src/game/jkx/weapon/WeaponSaber.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 25 | [`ValidLookCorpse`](../../src/game/jkx/weapon/WeaponSaber.cpp#L25) | — |
| 36 | [`SaberLookEnemy`](../../src/game/jkx/weapon/WeaponSaber.cpp#L36) | — |
| 86 | [`PlayerLookEnemy`](../../src/game/jkx/weapon/WeaponSaber.cpp#L86) | — |
| 98 | [`KeepLookEnemy`](../../src/game/jkx/weapon/WeaponSaber.cpp#L98) | — |
| 119 | [`UpdatePlayerLookEnemy`](../../src/game/jkx/weapon/WeaponSaber.cpp#L119) | [M066](#m066) · Retained · component of paired rule |
| 152 | [`PlayerSaberOpticsActive`](../../src/game/jkx/weapon/WeaponSaber.cpp#L152) | — |
| 157 | [`DownForSaberAttack`](../../src/game/jkx/weapon/WeaponSaber.cpp#L157) | — |
| 165 | [`AimedPlayerCut`](../../src/game/jkx/weapon/WeaponSaber.cpp#L165) | [M004](#m004), [M005](#m005) · Retained · combined rules |
| 230 | [`UpdateParryFall`](../../src/game/jkx/weapon/WeaponSaber.cpp#L230) | [M128](#m128) · Retained · component of paired rule |
| 288 | [`jkxWeaponSaber::ReactToSaberWound`](../../src/game/jkx/weapon/WeaponSaber.cpp#L288) | [M065](#m065) · Retained · component of paired rule |
| 341 | [`jkxWeaponSaber::PlayParryKnockdown`](../../src/game/jkx/weapon/WeaponSaber.cpp#L341) | [M032](#m032) · Retained · presentation |
| 350 | [`jkxWeaponSaber::PlayThrowReaction`](../../src/game/jkx/weapon/WeaponSaber.cpp#L350) | Calls [`jkxSaberMoveController::UpdateSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2939), [`idPlayer::StartSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl#L49), [`idPlayer::StopSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl#L69) |
| 370 | [`jkxWeaponSaber::AdjustSaberAttackStates`](../../src/game/jkx/weapon/WeaponSaber.cpp#L370) | [M058](#m058), [M130](#m130) · Renamed from `FilterSaberInput` |
| 404 | [`PlayerBlocking`](../../src/game/jkx/weapon/WeaponSaber.cpp#L404) | — |
| 411 | [`PlayerThrowForward`](../../src/game/jkx/weapon/WeaponSaber.cpp#L411) | — |
| 419 | [`SaberTint`](../../src/game/jkx/weapon/WeaponSaber.cpp#L419) | — |
| 455 | [`jkxWeaponSaber::~jkxWeaponSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp#L455) | Calls [`jkxWeaponSaber::ClearThrow`](../../src/game/jkx/weapon/WeaponSaber.cpp#L984) |
| 463 | [`jkxWeaponSaber::Spawn`](../../src/game/jkx/weapon/WeaponSaber.cpp#L463) | — |
| 472 | [`jkxWeaponSaber::ReleaseLooseHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp#L472) | Calls [`jkxWeaponSaber::ClearThrow`](../../src/game/jkx/weapon/WeaponSaber.cpp#L984), [`jkxWeaponSaber::DropHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp#L902) |
| 488 | [`jkxWeaponSaber::CleanupWeapon`](../../src/game/jkx/weapon/WeaponSaber.cpp#L488) | Calls [`jkxWeaponSaber::ClearThrow`](../../src/game/jkx/weapon/WeaponSaber.cpp#L984) |
| 499 | [`jkxWeaponSaber::Think`](../../src/game/jkx/weapon/WeaponSaber.cpp#L499) | Calls [`jkxSaberMoveController::UpdateSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2939), [`StopFlightSound`](../../src/game/jkx/weapon/SaberBlade.h#L231), [`idPlayer::StopSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl#L69) |
| 596 | [`jkxWeaponSaber::ToggleSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp#L596) | [M073](#m073) · Retained · component of paired rule |
| 636 | [`jkxWeaponSaber::InterceptsMelee`](../../src/game/jkx/weapon/WeaponSaber.cpp#L636) | Calls [`SaberIntercepts`](../../src/game/jkx/weapon/SaberSweep.h#L49), [`jkxWeaponSaber::TraceBlade`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1890) |
| 644 | [`jkxWeaponSaber::GuardBolt`](../../src/game/jkx/weapon/WeaponSaber.cpp#L644) | [M053](#m053) · Retained · component of paired rule |
| 655 | [`jkxWeaponSaber::DeflectBolt`](../../src/game/jkx/weapon/WeaponSaber.cpp#L655) | Calls [`jkxSaberMoveController::ReflectedBoltDirection`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1573), [`idPlayer::TrySaberGuard`](../../src/game/jkx/weapon/PlayerSaber.inl#L1) |
| 696 | [`jkxWeaponSaber::HoldingGuard`](../../src/game/jkx/weapon/WeaponSaber.cpp#L696) | — |
| 700 | [`jkxWeaponSaber::CanGuardHeldBlade`](../../src/game/jkx/weapon/WeaponSaber.cpp#L700) | — |
| 709 | [`jkxWeaponSaber::PlayBladeReaction`](../../src/game/jkx/weapon/WeaponSaber.cpp#L709) | [M031](#m031) · Retained · presentation |
| 720 | [`jkxWeaponSaber::PlayGuard`](../../src/game/jkx/weapon/WeaponSaber.cpp#L720) | — |
| 726 | [`PlayerBlocksSaberLaunch`](../../src/game/jkx/weapon/WeaponSaber.cpp#L726) | — |
| 732 | [`jkxWeaponSaber::UsingForceInFlight`](../../src/game/jkx/weapon/WeaponSaber.cpp#L732) | — |
| 748 | [`SpendSaberThrowForce`](../../src/game/jkx/weapon/WeaponSaber.cpp#L748) | [M132](#m132) · Retained · component of paired rule |
| 753 | [`jkxWeaponSaber::LaunchSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp#L753) | [M047](#m047) · Renamed from `StartThrow` |
| 814 | [`ForceGestureOwnsTorso`](../../src/game/jkx/weapon/WeaponSaber.cpp#L814) | — |
| 844 | [`jkxWeaponSaber::ReleaseGuidingPose`](../../src/game/jkx/weapon/WeaponSaber.cpp#L844) | Calls [`idPlayer::StopSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl#L69) |
| 854 | [`jkxWeaponSaber::UpdateGuidingPose`](../../src/game/jkx/weapon/WeaponSaber.cpp#L854) | Calls [`SaberInBrokenParry`](../../src/game/jkx/weapon/SaberMoveData.h#L203), [`idPlayer::StartSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl#L49) |
| 877 | [`jkxWeaponSaber::LoseHeldSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp#L877) | [M050](#m050) · Retained · component of paired rule |
| 894 | [`jkxWeaponSaber::KnockAwayThrow`](../../src/game/jkx/weapon/WeaponSaber.cpp#L894) | Calls [`jkxWeaponSaber::DropHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp#L902) |
| 902 | [`jkxWeaponSaber::DropHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp#L902) | [M050](#m050) · Retained · component of paired rule |
| 932 | [`jkxWeaponSaber::UpdateDroppedHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp#L932) | [M051](#m051), [M116](#m116) · Retained · combined rules |
| 975 | [`jkxWeaponSaber::ReturnSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp#L975) | [M049](#m049) · Renamed from `ReturnThrow` |
| 984 | [`jkxWeaponSaber::ClearThrow`](../../src/game/jkx/weapon/WeaponSaber.cpp#L984) | [M048](#m048) · Retained · component of paired rule |
| 1016 | [`jkxWeaponSaber::ThrowTarget`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1016) | [M052](#m052) · Retained · combined rules |
| 1036 | [`jkxWeaponSaber::ReadThrow`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1036) | — |
| 1046 | [`jkxWeaponSaber::RunThrownSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1046) | [M046](#m046) · Renamed from `UpdateThrow` |
| 1323 | [`jkxWeaponSaber::PresentFlyingHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1323) | Calls [`jkxWeaponSaber::ClearThrow`](../../src/game/jkx/weapon/WeaponSaber.cpp#L984) |
| 1343 | [`jkxWeaponSaber::InterruptMoveForForceThrow`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1343) | — |
| 1527 | [`jkxWeaponSaber::StopSwing`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1527) | Calls [`idPlayer::StopSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl#L69) |
| 1542 | [`jkxWeaponSaber::StorePlayerStyle`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1542) | [M074](#m074) · Retained · component of paired rule |
| 1546 | [`jkxWeaponSaber::RestorePlayerStyle`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1546) | [M074](#m074) · Retained · component of paired rule |
| 1553 | [`jkxWeaponSaber::SaveEquipped`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1553) | — |
| 1561 | [`jkxWeaponSaber::RestoreEquipped`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1561) | Calls [`jkxWeaponSaber::RestorePlayerStyle`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1546) |
| 1584 | [`jkxWeaponSaber::BindRestoredModels`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1584) | — |
| 1597 | [`jkxWeaponSaber::Save`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1597) | — |
| 1632 | [`jkxWeaponSaber::Restore`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1632) | — |
| 1683 | [`jkxWeaponSaber::CurrentBladeLength`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1683) | — |
| 1687 | [`jkxWeaponSaber::SetBladeTravel`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1687) | Calls [`idPlayer::StartSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl#L49), [`idPlayer::StopSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl#L69) |
| 1727 | [`jkxWeaponSaber::ClearBlade`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1727) | Calls [`jkxSaberMoveController::ClearBladeHistory`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1462), [`idPlayer::StopSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl#L69), [`UpdateHeldSaberHum`](../../src/game/jkx/weapon/SaberBlade.h#L205) |
| 1748 | [`jkxWeaponSaber::ClearFirstPersonHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1748) | — |
| 1756 | [`jkxWeaponSaber::PresentFirstPersonHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1756) | [M060](#m060) · Retained · presentation |
| 1787 | [`jkxWeaponSaber::PresentBlade`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1787) | [M058](#m058) · Retained · presentation |
| 1880 | [`jkxWeaponSaber::ReadAttackingBlade`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1880) | Calls [`jkxWeaponSaber::TraceBlade`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1890) |
| 1890 | [`jkxWeaponSaber::TraceBlade`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1890) | [M026](#m026), [M042](#m042) · Retained · component of paired rule |
| 1901 | [`jkxWeaponSaber::PresentContact`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1901) | [M033](#m033) · Retained · presentation |
| 1937 | [`jkxWeaponSaber::OffenseRank`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1937) | — |
| 1946 | [`jkxWeaponSaber::UpdateHandMount`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1946) | [M043](#m043) · Retained · presentation |
| 2032 | [`jkxWeaponSaber::ReadBladeSocket`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2032) | [M043](#m043) · Retained · presentation |
| 2071 | [`jkxWeaponSaber::State_Raise`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2071) | [M072](#m072) · Retained · SDK dispatch |
| 2077 | [`jkxWeaponSaber::State_Lower`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2077) | [M072](#m072) · Retained · SDK dispatch |
| 2091 | [`jkxWeaponSaber::State_Idle`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2091) | [M001](#m001) · Retained · SDK dispatch |
| 2136 | [`jkxWeaponSaber::State_Fire`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2136) | [M001](#m001) · Retained · SDK dispatch |
| 2157 | [`PlayerRearAttack`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2157) | [M006](#m006) · Retained · presentation |
| 2212 | [`jkxWeaponSaber::SelectSpecial`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2212) | [M007](#m007) · Retained · combined rules |
| 2326 | [`jkxWeaponSaber::StartSpecial`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2326) | — |
| 2360 | [`jkxWeaponSaber::StartMove`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2360) | Calls [`idPlayer::StartSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl#L49) |
| 2397 | [`jkxWeaponSaber::AdvanceSaberAttack`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2397) | [M001](#m001), [M004](#m004) · Renamed from `AdvancePlayerAttack` |

### [src/game/jkx/weapon/WeaponSaber.h](../../src/game/jkx/weapon/WeaponSaber.h)

Declaration, data table or other file-level reference.

### [src/tools/q3converter/Q3Convert.cpp](../../src/tools/q3converter/Q3Convert.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 3003 | [`PrepareCampaignRunners`](../../src/tools/q3converter/Q3Convert.cpp#L3003) | [M142](#m142) · Retained · asset conversion |
| 15022 | [`ExportSkeletal`](../../src/tools/q3converter/Q3Convert.cpp#L15022) | — |
| 16267 | [`AppendDismemberProbabilities`](../../src/tools/q3converter/Q3Convert.cpp#L16267) | — |
| 16277 | [`ReadTrooperRank`](../../src/tools/q3converter/Q3Convert.cpp#L16277) | — |
| 18050 | [`ExportJK2ForceAudio`](../../src/tools/q3converter/Q3Convert.cpp#L18050) | — |
| 21526 | [`ExportClassicDatapad`](../../src/tools/q3converter/Q3Convert.cpp#L21526) | — |
| 21833 | [`ExportClassicHud`](../../src/tools/q3converter/Q3Convert.cpp#L21833) | — |
| 22028 | [`ExportJK2DirectionalSaber`](../../src/tools/q3converter/Q3Convert.cpp#L22028) | — |
| 22065 | [`ReadJK2SaberTag`](../../src/tools/q3converter/Q3Convert.cpp#L22065) | — |
| 22107 | [`AppendJK2SaberTag`](../../src/tools/q3converter/Q3Convert.cpp#L22107) | — |
| 22117 | [`ExportJK2WeaponPresentation`](../../src/tools/q3converter/Q3Convert.cpp#L22117) | — |
| 22172 | [`ExportJK2SaberContacts`](../../src/tools/q3converter/Q3Convert.cpp#L22172) | — |
| 22213 | [`ExportJK2Duelist`](../../src/tools/q3converter/Q3Convert.cpp#L22213) | [M075](#m075), [M078](#m078) · Retained · asset conversion |
| 22468 | [`ExportJK2JediHilts`](../../src/tools/q3converter/Q3Convert.cpp#L22468) | [M043](#m043) · Retained · asset conversion |
| 22520 | [`ExportJK2PlayerSaber`](../../src/tools/q3converter/Q3Convert.cpp#L22520) | — |
| 22641 | [`ExportJK2SaberStyles`](../../src/tools/q3converter/Q3Convert.cpp#L22641) | — |
| 22681 | [`ExportJK2KylePresentation`](../../src/tools/q3converter/Q3Convert.cpp#L22681) | — |
| 22999 | [`ExportJK2PlayerBowcaster`](../../src/tools/q3converter/Q3Convert.cpp#L22999) | — |
| 23866 | [`ExportJK2PlayerDisruptor`](../../src/tools/q3converter/Q3Convert.cpp#L23866) | — |
| 24853 | [`ConvertWithNamespace`](../../src/tools/q3converter/Q3Convert.cpp#L24853) | Calls [`ExportJK2Duelist`](../../src/tools/q3converter/Q3Convert.cpp#L22213), [`ExportJK2JediHilts`](../../src/tools/q3converter/Q3Convert.cpp#L22468) |

### [src/tools/q3converter/Q3Icarus.cpp](../../src/tools/q3converter/Q3Icarus.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 1018 | [`FormatActorSet`](../../src/tools/q3converter/Q3Icarus.cpp#L1018) | — |

### [src/tools/q3converter/Q3Map.cpp](../../src/tools/q3converter/Q3Map.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 1406 | [`WriteCollisionMap`](../../src/tools/q3converter/Q3Map.cpp#L1406) | [M142](#m142) · Retained · asset conversion |

### [src/tools/q3converter/Q3Map.h](../../src/tools/q3converter/Q3Map.h)

Declaration, data table or other file-level reference.


## Shared OpenJK source candidates

OpenJK also compiles shared UI code with `JK2_MODE`. Menu construction and model preview code in this index can contain Academy-specific branches. Treat these as shared source candidates, not retail Outcast duel decisions.

### [qcommon/msg.cpp](../../references/OpenJK/code/qcommon/msg.cpp)

Declaration, data table or other file-level reference.

### [qcommon/q_shared.h](../../references/OpenJK/code/qcommon/q_shared.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| 1135 | [`ActiveManualOnly`](../../references/OpenJK/code/qcommon/q_shared.h#L1135) | — |
| 1211 | [`sg_export`](../../references/OpenJK/code/qcommon/q_shared.h#L1211) | — |
| 1292 | [`sg_import`](../../references/OpenJK/code/qcommon/q_shared.h#L1292) | — |
| 1493 | [`sg_export`](../../references/OpenJK/code/qcommon/q_shared.h#L1493) | — |
| 1525 | [`sg_import`](../../references/OpenJK/code/qcommon/q_shared.h#L1525) | — |
| 1682 | [`SaberStaff`](../../references/OpenJK/code/qcommon/q_shared.h#L1682) | — |
| 1683 | [`SaberActive`](../../references/OpenJK/code/qcommon/q_shared.h#L1683) | — |
| 1684 | [`SetSaberLength`](../../references/OpenJK/code/qcommon/q_shared.h#L1684) | — |
| 1692 | [`SaberLength`](../../references/OpenJK/code/qcommon/q_shared.h#L1692) | — |
| 1701 | [`SaberLengthMax`](../../references/OpenJK/code/qcommon/q_shared.h#L1701) | — |
| 1720 | [`SaberBladeActivate`](../../references/OpenJK/code/qcommon/q_shared.h#L1720) | — |
| 1730 | [`SaberActivate`](../../references/OpenJK/code/qcommon/q_shared.h#L1730) | — |
| 1738 | [`SaberDeactivate`](../../references/OpenJK/code/qcommon/q_shared.h#L1738) | — |
| 1743 | [`SaberActivateTrail`](../../references/OpenJK/code/qcommon/q_shared.h#L1743) | — |
| 1751 | [`SaberDeactivateTrail`](../../references/OpenJK/code/qcommon/q_shared.h#L1751) | — |
| 1759 | [`SaberDisarmBonus`](../../references/OpenJK/code/qcommon/q_shared.h#L1759) | — |
| 1788 | [`SaberParryBonus`](../../references/OpenJK/code/qcommon/q_shared.h#L1788) | — |
| 1902 | [`sg_export`](../../references/OpenJK/code/qcommon/q_shared.h#L1902) | — |
| 2071 | [`sg_import`](../../references/OpenJK/code/qcommon/q_shared.h#L2071) | — |
| 2455 | [`sg_export`](../../references/OpenJK/code/qcommon/q_shared.h#L2455) | — |
| 2511 | [`sg_import`](../../references/OpenJK/code/qcommon/q_shared.h#L2511) | — |

### [qcommon/qcommon.h](../../references/OpenJK/code/qcommon/qcommon.h)

Declaration, data table or other file-level reference.

### [rd-common/tr_public.h](../../references/OpenJK/code/rd-common/tr_public.h)

Declaration, data table or other file-level reference.

### [rd-common/tr_types.h](../../references/OpenJK/code/rd-common/tr_types.h)

Declaration, data table or other file-level reference.

### [rd-vanilla/tr_WorldEffects.cpp](../../references/OpenJK/code/rd-vanilla/tr_WorldEffects.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 2156 | [`R_GetChanceOfSaberFizz`](../../references/OpenJK/code/rd-vanilla/tr_WorldEffects.cpp#L2156) | — |

### [rd-vanilla/tr_WorldEffects.h](../../references/OpenJK/code/rd-vanilla/tr_WorldEffects.h)

Declaration, data table or other file-level reference.

### [rd-vanilla/tr_init.cpp](../../references/OpenJK/code/rd-vanilla/tr_init.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 1979 | [`GetRefAPI`](../../references/OpenJK/code/rd-vanilla/tr_init.cpp#L1979) | — |
| 1979 | [`refexport_t* QDECL GetRefAPI ( int apiVersion, refimport_t *refimp )`](../../references/OpenJK/code/rd-vanilla/tr_init.cpp#L1979) | — |

### [rd-vanilla/tr_main.cpp](../../references/OpenJK/code/rd-vanilla/tr_main.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 1261 | [`R_AddEntitySurfaces`](../../references/OpenJK/code/rd-vanilla/tr_main.cpp#L1261) | — |

### [rd-vanilla/tr_surface.cpp](../../references/OpenJK/code/rd-vanilla/tr_surface.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 1152 | [`RB_SurfaceSaberGlow`](../../references/OpenJK/code/rd-vanilla/tr_surface.cpp#L1152) | — |
| 1946 | [`RB_SurfaceEntity`](../../references/OpenJK/code/rd-vanilla/tr_surface.cpp#L1946) | — |

### [ui/ui_atoms.cpp](../../references/OpenJK/code/ui/ui_atoms.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 256 | [`UI_Init`](../../references/OpenJK/code/ui/ui_atoms.cpp#L256) | — |

### [ui/ui_main.cpp](../../references/OpenJK/code/ui/ui_main.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 824 | [`CreateNextSaveName`](../../references/OpenJK/code/ui/ui_main.cpp#L824) | — |
| 895 | [`UI_RunMenuScript`](../../references/OpenJK/code/ui/ui_main.cpp#L895) | — |
| 1880 | [`UI_FeederSelection`](../../references/OpenJK/code/ui/ui_main.cpp#L1880) | — |
| 3044 | [`Asset_Parse`](../../references/OpenJK/code/ui/ui_main.cpp#L3044) | — |
| 4360 | [`UI_UpdateSaberCvars`](../../references/OpenJK/code/ui/ui_main.cpp#L4360) | — |
| 4370 | [`UI_UpdateFightingStyleChoices`](../../references/OpenJK/code/ui/ui_main.cpp#L4370) | — |
| 4771 | [`UI_DemoSetForceLevels`](../../references/OpenJK/code/ui/ui_main.cpp#L4771) | — |
| 4881 | [`UI_RecordWeapons`](../../references/OpenJK/code/ui/ui_main.cpp#L4881) | — |
| 5348 | [`UI_UpdateFightingStyle`](../../references/OpenJK/code/ui/ui_main.cpp#L5348) | — |
| 6215 | [`UI_GetSaberCvars`](../../references/OpenJK/code/ui/ui_main.cpp#L6215) | — |
| 6227 | [`UI_ResetSaberCvars`](../../references/OpenJK/code/ui/ui_main.cpp#L6227) | — |
| 6306 | [`UI_UpdateSaberType`](../../references/OpenJK/code/ui/ui_main.cpp#L6306) | — |
| 6317 | [`UI_UpdateSaberHilt`](../../references/OpenJK/code/ui/ui_main.cpp#L6317) | — |

### [ui/ui_saber.cpp](../../references/OpenJK/code/ui/ui_saber.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 54 | [`UI_CacheSaberGlowGraphics`](../../references/OpenJK/code/ui/ui_saber.cpp#L54) | — |
| 70 | [`UI_ParseLiteral`](../../references/OpenJK/code/ui/ui_saber.cpp#L70) | — |
| 90 | [`UI_SaberParseParm`](../../references/OpenJK/code/ui/ui_saber.cpp#L90) | — |
| 169 | [`UI_SaberProperNameForSaber`](../../references/OpenJK/code/ui/ui_saber.cpp#L169) | — |
| 174 | [`UI_SaberModelForSaber`](../../references/OpenJK/code/ui/ui_saber.cpp#L174) | — |
| 179 | [`UI_SaberSkinForSaber`](../../references/OpenJK/code/ui/ui_saber.cpp#L179) | — |
| 184 | [`UI_SaberTypeForSaber`](../../references/OpenJK/code/ui/ui_saber.cpp#L184) | — |
| 189 | [`UI_SaberNumBladesForSaber`](../../references/OpenJK/code/ui/ui_saber.cpp#L189) | — |
| 205 | [`UI_SaberShouldDrawBlade`](../../references/OpenJK/code/ui/ui_saber.cpp#L205) | — |
| 235 | [`UI_SaberBladeLengthForSaber`](../../references/OpenJK/code/ui/ui_saber.cpp#L235) | — |
| 262 | [`UI_SaberBladeRadiusForSaber`](../../references/OpenJK/code/ui/ui_saber.cpp#L262) | — |
| 289 | [`UI_SaberLoadParms`](../../references/OpenJK/code/ui/ui_saber.cpp#L289) | — |
| 341 | [`UI_DoSaber`](../../references/OpenJK/code/ui/ui_saber.cpp#L341) | — |
| 444 | [`TranslateSaberColor`](../../references/OpenJK/code/ui/ui_saber.cpp#L444) | — |
| 477 | [`TranslateSaberType`](../../references/OpenJK/code/ui/ui_saber.cpp#L477) | — |
| 530 | [`UI_SaberDrawBlade`](../../references/OpenJK/code/ui/ui_saber.cpp#L530) | — |
| 758 | [`UI_GetSaberForMenu`](../../references/OpenJK/code/ui/ui_saber.cpp#L758) | — |
| 806 | [`UI_SaberDrawBlades`](../../references/OpenJK/code/ui/ui_saber.cpp#L806) | — |
| 861 | [`UI_SaberAttachToChar`](../../references/OpenJK/code/ui/ui_saber.cpp#L861) | — |

### [ui/ui_shared.cpp](../../references/OpenJK/code/ui/ui_shared.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| 4858 | [`ItemParse_isSaber`](../../references/OpenJK/code/ui/ui_shared.cpp#L4858) | — |
| 4884 | [`ItemParse_isSaber2`](../../references/OpenJK/code/ui/ui_shared.cpp#L4884) | — |
| 7130 | [`Item_Model_Paint`](../../references/OpenJK/code/ui/ui_shared.cpp#L7130) | — |

### [ui/ui_shared.h](../../references/OpenJK/code/ui/ui_shared.h)

Declaration, data table or other file-level reference.

## Supporting files

Authored JKX assets, bindings, and developer fixtures are indexed separately from runtime functions. A fixture name or asset reference does not establish equivalence. Generated actor declarations are checked by the move-table fixture above.

### Assets and controls

- [content/jkx/controls.cfg](../../content/jkx/controls.cfg)
- [content/jkx/def/classic_hud.def](../../content/jkx/def/classic_hud.def)
- [content/jkx/def/galak_mech.def](../../content/jkx/def/galak_mech.def)
- [content/jkx/def/jan.def](../../content/jkx/def/jan.def)
- [content/jkx/def/script_runner.def](../../content/jkx/def/script_runner.def)
- [content/jkx/effects/blaster_deflect.fx](../../content/jkx/effects/blaster_deflect.fx)
- [content/jkx/effects/saber_contact.fx](../../content/jkx/effects/saber_contact.fx)
- [content/jkx/effects/saber_entity_sparks.fx](../../content/jkx/effects/saber_entity_sparks.fx)
- [content/jkx/effects/saber_flesh_smoke.fx](../../content/jkx/effects/saber_flesh_smoke.fx)
- [content/jkx/materials/classic_hud.mtr](../../content/jkx/materials/classic_hud.mtr)
- [content/jkx/materials/saber.mtr](../../content/jkx/materials/saber.mtr)
- [content/jkx/strings/english_jkx.lang](../../content/jkx/strings/english_jkx.lang)
- [content/jkx/textures/effects/saber_filament.tga](../../content/jkx/textures/effects/saber_filament.tga)

### Tests and evidence tools

- [tools/tests/duelist_spawn_runtime.py](../../tools/tests/duelist_spawn_runtime.py)
- [tools/tests/force_jump_runtime.py](../../tools/tests/force_jump_runtime.py)
- [tools/tests/jedi_bolt_target.py](../../tools/tests/jedi_bolt_target.py)
- [tools/tests/native/JK2CombatPolicyTest.cpp](../../tools/tests/native/JK2CombatPolicyTest.cpp)
- [tools/tests/native/SaberSweepTest.cpp](../../tools/tests/native/SaberSweepTest.cpp)
- [tools/tests/pit_battle_report.py](../../tools/tests/pit_battle_report.py)
- [tools/tests/pit_saber_exchange.py](../../tools/tests/pit_saber_exchange.py)
- [tools/tests/saber_body_intervals.py](../../tools/tests/saber_body_intervals.py)
- [tools/tests/saber_contact_runtime.py](../../tools/tests/saber_contact_runtime.py)
- [tools/tests/saber_cut_markers.py](../../tools/tests/saber_cut_markers.py)
- [tools/tests/saber_fixture.py](../../tools/tests/saber_fixture.py)
- [tools/tests/saber_glm_replay.py](../../tools/tests/saber_glm_replay.py)
- [tools/tests/saber_hit_markers.py](../../tools/tests/saber_hit_markers.py)
- [tools/tests/saber_lock_restore.py](../../tools/tests/saber_lock_restore.py)
- [tools/tests/saber_lock_timeout.py](../../tools/tests/saber_lock_timeout.py)
- [tools/tests/saber_maglock_doors.py](../../tools/tests/saber_maglock_doors.py)
- [tools/tests/saber_maglock_gallery.py](../../tools/tests/saber_maglock_gallery.py)
- [tools/tests/saber_move_data.py](../../tools/tests/saber_move_data.py)
- [tools/tests/saber_move_restore.py](../../tools/tests/saber_move_restore.py)
- [tools/tests/saber_only_brush.py](../../tools/tests/saber_only_brush.py)
- [tools/tests/saber_pose_replay.py](../../tools/tests/saber_pose_replay.py)
- [tools/tests/saber_return_portal.py](../../tools/tests/saber_return_portal.py)
- [tools/tests/saber_skinning_replay.py](../../tools/tests/saber_skinning_replay.py)

## Developer fixture and staging entry points

These Python functions operate on the combat implementation from outside the game. A staging or replay function has no retail gameplay equivalent. Line links refer to the fixtures themselves.

- [tools/build/stage_pit_duelists.py](../../tools/build/stage_pit_duelists.py) — [`limb_assets`](../../tools/build/stage_pit_duelists.py#L11), [`publish`](../../tools/build/stage_pit_duelists.py#L86), [`stage_jedi_voices`](../../tools/build/stage_pit_duelists.py#L151), [`build_pit_navigation`](../../tools/build/stage_pit_duelists.py#L193), [`check_pit_navigation`](../../tools/build/stage_pit_duelists.py#L214), [`crc`](../../tools/build/stage_pit_duelists.py#L217), [`run`](../../tools/build/stage_pit_duelists.py#L263)
- [tools/tests/duelist_spawn_runtime.py](../../tools/tests/duelist_spawn_runtime.py) — [`schedule_reserve_checkpoint`](../../tools/tests/duelist_spawn_runtime.py#L14), [`watch`](../../tools/tests/duelist_spawn_runtime.py#L22), [`schedule_loose_hilt`](../../tools/tests/duelist_spawn_runtime.py#L48), [`watch`](../../tools/tests/duelist_spawn_runtime.py#L56), [`check_kejim_routes`](../../tools/tests/duelist_spawn_runtime.py#L126), [`check_combat_route_trace`](../../tools/tests/duelist_spawn_runtime.py#L186), [`check_guard_follow`](../../tools/tests/duelist_spawn_runtime.py#L204), [`check_crossed_guard`](../../tools/tests/duelist_spawn_runtime.py#L224), [`check_player_parry_timing`](../../tools/tests/duelist_spawn_runtime.py#L258), [`check_player_knockaway`](../../tools/tests/duelist_spawn_runtime.py#L294), [`check_knockaway_restore`](../../tools/tests/duelist_spawn_runtime.py#L326), [`sequence`](../../tools/tests/duelist_spawn_runtime.py#L336), [`check_player_broken_guard`](../../tools/tests/duelist_spawn_runtime.py#L354), [`check_player_guard_disarm`](../../tools/tests/duelist_spawn_runtime.py#L376), [`main`](../../tools/tests/duelist_spawn_runtime.py#L401), [`transitions`](../../tools/tests/duelist_spawn_runtime.py#L2128), [`hilt_samples`](../../tools/tests/duelist_spawn_runtime.py#L2699), [`blade_samples`](../../tools/tests/duelist_spawn_runtime.py#L2772)
- [tools/tests/force_jump_runtime.py](../../tools/tests/force_jump_runtime.py) — [`run`](../../tools/tests/force_jump_runtime.py#L12), [`case`](../../tools/tests/force_jump_runtime.py#L21)
- [tools/tests/jedi_bolt_target.py](../../tools/tests/jedi_bolt_target.py) — [`main`](../../tools/tests/jedi_bolt_target.py#L10)
- [tools/tests/pit_battle_report.py](../../tools/tests/pit_battle_report.py) — [`observe`](../../tools/tests/pit_battle_report.py#L22), [`sample`](../../tools/tests/pit_battle_report.py#L31), [`read_battle`](../../tools/tests/pit_battle_report.py#L35), [`main`](../../tools/tests/pit_battle_report.py#L71)
- [tools/tests/pit_saber_exchange.py](../../tools/tests/pit_saber_exchange.py) — [`check_player_pass_damage`](../../tools/tests/pit_saber_exchange.py#L20), [`check_shielded_contact`](../../tools/tests/pit_saber_exchange.py#L36), [`pit_fixture_script`](../../tools/tests/pit_saber_exchange.py#L78), [`battle_clock`](../../tools/tests/pit_saber_exchange.py#L218), [`watch`](../../tools/tests/pit_saber_exchange.py#L231), [`report_swing_reach`](../../tools/tests/pit_saber_exchange.py#L273), [`check_fast_player_sweeps`](../../tools/tests/pit_saber_exchange.py#L296), [`check_pit_force_speed`](../../tools/tests/pit_saber_exchange.py#L329), [`check_torso_power`](../../tools/tests/pit_saber_exchange.py#L357), [`check_player_style_contact`](../../tools/tests/pit_saber_exchange.py#L403), [`wound_timing_commands`](../../tools/tests/pit_saber_exchange.py#L423), [`report_wound_timing`](../../tools/tests/pit_saber_exchange.py#L440), [`wound_replay_commands`](../../tools/tests/pit_saber_exchange.py#L466), [`desann_guard_commands`](../../tools/tests/pit_saber_exchange.py#L537), [`report_desann_guard`](../../tools/tests/pit_saber_exchange.py#L553), [`neutral_aim_commands`](../../tools/tests/pit_saber_exchange.py#L571), [`check_swing_audio`](../../tools/tests/pit_saber_exchange.py#L611), [`check_neutral_aim`](../../tools/tests/pit_saber_exchange.py#L634), [`check_natural_lock_restore`](../../tools/tests/pit_saber_exchange.py#L679), [`report_wound_trials`](../../tools/tests/pit_saber_exchange.py#L742), [`check_hilt_rebounds`](../../tools/tests/pit_saber_exchange.py#L839), [`check_wound_movement`](../../tools/tests/pit_saber_exchange.py#L860), [`check_pain_reload`](../../tools/tests/pit_saber_exchange.py#L877), [`check_wounded_replay`](../../tools/tests/pit_saber_exchange.py#L902), [`check_player_finisher_health`](../../tools/tests/pit_saber_exchange.py#L929), [`report_player_lock_results`](../../tools/tests/pit_saber_exchange.py#L945), [`check_npc_lock_finishers`](../../tools/tests/pit_saber_exchange.py#L970), [`report_battle_timeout`](../../tools/tests/pit_saber_exchange.py#L996), [`check_force_during_throw`](../../tools/tests/pit_saber_exchange.py#L1025), [`check_throw_tracking`](../../tools/tests/pit_saber_exchange.py#L1043), [`check_flight_strafe`](../../tools/tests/pit_saber_exchange.py#L1096), [`check_guided_release`](../../tools/tests/pit_saber_exchange.py#L1106), [`check_flight_reload`](../../tools/tests/pit_saber_exchange.py#L1148), [`distance_requests`](../../tools/tests/pit_saber_exchange.py#L1158), [`outcome`](../../tools/tests/pit_saber_exchange.py#L1164), [`check_dropped_hilt_reload`](../../tools/tests/pit_saber_exchange.py#L1186), [`outcome`](../../tools/tests/pit_saber_exchange.py#L1194), [`report_jedi_decisions`](../../tools/tests/pit_saber_exchange.py#L1223), [`check_wall_chase`](../../tools/tests/pit_saber_exchange.py#L1551), [`check_player_jump_attack`](../../tools/tests/pit_saber_exchange.py#L1588), [`check_player_lunge`](../../tools/tests/pit_saber_exchange.py#L1620), [`check_lunge_travel`](../../tools/tests/pit_saber_exchange.py#L1642), [`check_rear_attacks`](../../tools/tests/pit_saber_exchange.py#L1664), [`report_ledge_exchange`](../../tools/tests/pit_saber_exchange.py#L1741), [`check_npc_grip`](../../tools/tests/pit_saber_exchange.py#L1776), [`angle_error`](../../tools/tests/pit_saber_exchange.py#L1813), [`check_lightning_resistance`](../../tools/tests/pit_saber_exchange.py#L1860), [`check_npc_lightning`](../../tools/tests/pit_saber_exchange.py#L1874), [`check_attack_voices`](../../tools/tests/pit_saber_exchange.py#L1905), [`check_hilt_deflection_voices`](../../tools/tests/pit_saber_exchange.py#L1931), [`report_deflections`](../../tools/tests/pit_saber_exchange.py#L1951), [`check_single_frame_recoil`](../../tools/tests/pit_saber_exchange.py#L1971), [`check_parry_fall`](../../tools/tests/pit_saber_exchange.py#L1986), [`check_held_disarm`](../../tools/tests/pit_saber_exchange.py#L2008), [`report_held_fire`](../../tools/tests/pit_saber_exchange.py#L2070), [`report_attack_playback`](../../tools/tests/pit_saber_exchange.py#L2087), [`resumed_gait`](../../tools/tests/pit_saber_exchange.py#L2241), [`check_blade_length`](../../tools/tests/pit_saber_exchange.py#L2572), [`blade_intervals`](../../tools/tests/pit_saber_exchange.py#L2582), [`report_running_cut_phase`](../../tools/tests/pit_saber_exchange.py#L2628), [`report_matched_blades`](../../tools/tests/pit_saber_exchange.py#L2659), [`describe`](../../tools/tests/pit_saber_exchange.py#L2668), [`main`](../../tools/tests/pit_saber_exchange.py#L2674), [`yaw`](../../tools/tests/pit_saber_exchange.py#L4162), [`before_catch`](../../tools/tests/pit_saber_exchange.py#L4302)
- [tools/tests/saber_body_intervals.py](../../tools/tests/saber_body_intervals.py) — [`main`](../../tools/tests/saber_body_intervals.py#L9)
- [tools/tests/saber_contact_runtime.py](../../tools/tests/saber_contact_runtime.py) — [`deflection_cases`](../../tools/tests/saber_contact_runtime.py#L283), [`check_catch_attack`](../../tools/tests/saber_contact_runtime.py#L306), [`check_brush_throw`](../../tools/tests/saber_contact_runtime.py#L400), [`check_maglock_face`](../../tools/tests/saber_contact_runtime.py#L469), [`check_maglock_release`](../../tools/tests/saber_contact_runtime.py#L576), [`holstered_commands`](../../tools/tests/saber_contact_runtime.py#L653), [`check_holstered_recovery`](../../tools/tests/saber_contact_runtime.py#L681), [`check_throw_ranks`](../../tools/tests/saber_contact_runtime.py#L725), [`check_consecutive_cuts`](../../tools/tests/saber_contact_runtime.py#L780), [`main`](../../tools/tests/saber_contact_runtime.py#L808), [`acceleration`](../../tools/tests/saber_contact_runtime.py#L1666), [`parts`](../../tools/tests/saber_contact_runtime.py#L1677), [`masks`](../../tools/tests/saber_contact_runtime.py#L1682), [`visible`](../../tools/tests/saber_contact_runtime.py#L1686), [`check_region_counts`](../../tools/tests/saber_contact_runtime.py#L1862)
- [tools/tests/saber_cut_markers.py](../../tools/tests/saber_cut_markers.py) — [`main`](../../tools/tests/saber_cut_markers.py#L10)
- [tools/tests/saber_fixture.py](../../tools/tests/saber_fixture.py) — [`main`](../../tools/tests/saber_fixture.py#L11)
- [tools/tests/saber_glm_replay.py](../../tools/tests/saber_glm_replay.py) — [`asset`](../../tools/tests/saber_glm_replay.py#L13), [`integer`](../../tools/tests/saber_glm_replay.py#L23), [`name_at`](../../tools/tests/saber_glm_replay.py#L27), [`source_surfaces`](../../tools/tests/saber_glm_replay.py#L31), [`source_axes`](../../tools/tests/saber_glm_replay.py#L78), [`replay`](../../tools/tests/saber_glm_replay.py#L83)
- [tools/tests/saber_hit_markers.py](../../tools/tests/saber_hit_markers.py) — [`u32`](../../tools/tests/saber_hit_markers.py#L10), [`name`](../../tools/tests/saber_hit_markers.py#L14), [`member`](../../tools/tests/saber_hit_markers.py#L18), [`verify`](../../tools/tests/saber_hit_markers.py#L27)
- [tools/tests/saber_lock_restore.py](../../tools/tests/saber_lock_restore.py) — [`unranked_reborn`](../../tools/tests/saber_lock_restore.py#L12), [`schedule_contact`](../../tools/tests/saber_lock_restore.py#L29), [`watch`](../../tools/tests/saber_lock_restore.py#L36), [`check_sweeps`](../../tools/tests/saber_lock_restore.py#L68), [`check_falling_hilt`](../../tools/tests/saber_lock_restore.py#L108), [`check_grounded_follow`](../../tools/tests/saber_lock_restore.py#L127), [`main`](../../tools/tests/saber_lock_restore.py#L140)
- [tools/tests/saber_lock_timeout.py](../../tools/tests/saber_lock_timeout.py) — [`check_winner_followup`](../../tools/tests/saber_lock_timeout.py#L9), [`main`](../../tools/tests/saber_lock_timeout.py#L59)
- [tools/tests/saber_maglock_doors.py](../../tools/tests/saber_maglock_doors.py) — [`brush_entry`](../../tools/tests/saber_maglock_doors.py#L23), [`check_map`](../../tools/tests/saber_maglock_doors.py#L42), [`lump`](../../tools/tests/saber_maglock_doors.py#L43), [`rows`](../../tools/tests/saber_maglock_doors.py#L47), [`main`](../../tools/tests/saber_maglock_doors.py#L84)
- [tools/tests/saber_maglock_gallery.py](../../tools/tests/saber_maglock_gallery.py) — [`vec`](../../tools/tests/saber_maglock_gallery.py#L21), [`entity`](../../tools/tests/saber_maglock_gallery.py#L25), [`dot`](../../tools/tests/saber_maglock_gallery.py#L30), [`__init__`](../../tools/tests/saber_maglock_gallery.py#L35), [`row`](../../tools/tests/saber_maglock_gallery.py#L43), [`model`](../../tools/tests/saber_maglock_gallery.py#L47), [`texture_matrix`](../../tools/tests/saber_maglock_gallery.py#L51), [`extract`](../../tools/tests/saber_maglock_gallery.py#L74), [`rotate`](../../tools/tests/saber_maglock_gallery.py#L107), [`point`](../../tools/tests/saber_maglock_gallery.py#L110), [`check_standing_cuts`](../../tools/tests/saber_maglock_gallery.py#L207), [`main`](../../tools/tests/saber_maglock_gallery.py#L226), [`run`](../../tools/tests/saber_maglock_gallery.py#L241)
- [tools/tests/saber_move_data.py](../../tools/tests/saber_move_data.py) — [`uncomment`](../../tools/tests/saber_move_data.py#L7), [`rows`](../../tools/tests/saber_move_data.py#L11), [`check_lock_entries`](../../tools/tests/saber_move_data.py#L16), [`audit`](../../tools/tests/saber_move_data.py#L55), [`identities`](../../tools/tests/saber_move_data.py#L60), [`transitions`](../../tools/tests/saber_move_data.py#L71)
- [tools/tests/saber_move_restore.py](../../tools/tests/saber_move_restore.py) — [`wait_for_recoil`](../../tools/tests/saber_move_restore.py#L11), [`watch`](../../tools/tests/saber_move_restore.py#L19), [`redirected_bolt_defs`](../../tools/tests/saber_move_restore.py#L57), [`main`](../../tools/tests/saber_move_restore.py#L71), [`verify_jedi_guard`](../../tools/tests/saber_move_restore.py#L358), [`verify_guard`](../../tools/tests/saber_move_restore.py#L383), [`verify_missiles`](../../tools/tests/saber_move_restore.py#L421), [`verify`](../../tools/tests/saber_move_restore.py#L432)
- [tools/tests/saber_only_brush.py](../../tools/tests/saber_only_brush.py) — [`main`](../../tools/tests/saber_only_brush.py#L14), [`outputs`](../../tools/tests/saber_only_brush.py#L34), [`publish`](../../tools/tests/saber_only_brush.py#L48), [`run`](../../tools/tests/saber_only_brush.py#L54)
- [tools/tests/saber_pose_replay.py](../../tools/tests/saber_pose_replay.py) — [`f32`](../../tools/tests/saber_pose_replay.py#L9), [`retail_plane_distance`](../../tools/tests/saber_pose_replay.py#L13), [`sub`](../../tools/tests/saber_pose_replay.py#L15), [`det`](../../tools/tests/saber_pose_replay.py#L18), [`product`](../../tools/tests/saber_pose_replay.py#L21), [`length`](../../tools/tests/saber_pose_replay.py#L24), [`load_mesh`](../../tools/tests/saber_pose_replay.py#L41), [`dot`](../../tools/tests/saber_pose_replay.py#L59), [`cross`](../../tools/tests/saber_pose_replay.py#L64), [`normalize`](../../tools/tests/saber_pose_replay.py#L68), [`skin_joint_local`](../../tools/tests/saber_pose_replay.py#L73), [`radius_interval`](../../tools/tests/saber_pose_replay.py#L93), [`compare_actor`](../../tools/tests/saber_pose_replay.py#L133), [`audit_armed_damage`](../../tools/tests/saber_pose_replay.py#L204)
- [tools/tests/saber_return_portal.py](../../tools/tests/saber_return_portal.py) — [`main`](../../tools/tests/saber_return_portal.py#L12), [`run`](../../tools/tests/saber_return_portal.py#L43)
- [tools/tests/saber_skinning_replay.py](../../tools/tests/saber_skinning_replay.py) — [`dot`](../../tools/tests/saber_skinning_replay.py#L11), [`transform`](../../tools/tests/saber_skinning_replay.py#L18), [`bind_matrices`](../../tools/tests/saber_skinning_replay.py#L22), [`aggregate`](../../tools/tests/saber_skinning_replay.py#L39), [`compose`](../../tools/tests/saber_skinning_replay.py#L43), [`vertices`](../../tools/tests/saber_skinning_replay.py#L48), [`compare`](../../tools/tests/saber_skinning_replay.py#L67)

PlayerSaber.inl groups the human guard and pose adapters. The shared controller still owns the move. No NPC request, guard priority or timer changed in the extraction.

## Posed contact regression check

SaberDamageForTrace consumes named surfaces from the trace mesh. In [Model_md5.cpp](../../src/renderer/Model_md5.cpp) preserve name through R_ParseMD5MeshData and BuildFromParsedMesh, including refinedParsed. A valid blade clash can occur even if all body intervals fail. Run tools/tests/duel_model_contract.py against the two Pit battle logs. It requires both actors to bind clips and matches positive location, health loss, tick and victim to a distinct attacker.

## Academy comparison

Outcast [`PM_WeaponLightsaber`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6704) and Academy [`PM_WeaponLightsaber`](../../references/OpenJK/code/game/bg_pmove.cpp#L11916). Specialized. Academy supports staff and dual styles. Do not equate style indexes with the held move. Source review only.

### Forward leap selection across titles

M008 covers the Outcast SP launch. The Academy SP equivalent is `PM_SaberJumpForwardAttackMove` in `code/game/bg_panimate.cpp`. The table generated from matching names misses this pairing. See the [four source definitions and JKX owners](jkx-parity.md#saberstrong-leap).

Both campaigns give the ordinary forward leap 200 units per second along view yaw and 180 upward. Both multiplayer selectors use 300 forward and 280 upward. JKX uses `StrongJumpAttack` in SP and the JK2MP branch of `SelectSpecial` for the networked attack. The impaired Outcast MP fixture covers launch and movement. Academy equivalence here is limited to the SP launch values.

Academy reads per-hilt `jumpAtkFwdMove` before applying these defaults. Cancellation returns `LS_NONE` in SP and `LS_A_T2B` in MP. The SP selector also chooses the dual attack or one of two staff directions. JKX still needs these decisions. Keep them separate from moving-target damage qualification and from the disabled Academy MP dispatch.

### Deferred Academy Moves page

With Academy saber support, restore the Moves tab for Acrobatics, Fast, Medium, Strong, Dual and Staff. Check learned-style availability, localized instructions, preview model and animation, hilt and blade attachments, and jump, roll and saber sounds. Until then neither mouse nor keyboard selects that page.

<!-- variants -->
## Decision ownership

See [ownership rules and totals](jkx-parity.md#decision-ownership). Follow each responsibility to its source and evidence. A dash indicates exclusion.

| Responsibility | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---|---|---|---|
| [saber.accumulate](jkx-parity.md#saberaccumulate) | JKX | Unresolved | Unresolved | Unresolved |
| [saber.attack-window](jkx-parity.md#saberattack-window) | — | JKX | — | Unresolved |
| [saber.blade](jkx-parity.md#saberblade) | Unresolved | Unresolved | Unresolved | Unresolved |
| [saber.blade-history](jkx-parity.md#saberblade-history) | JKX | Unresolved | Unresolved | Unresolved |
| [saber.bolt-guard](jkx-parity.md#saberbolt-guard) | JKX | Unresolved | Unresolved | Unresolved |
| [saber.bounce](jkx-parity.md#saberbounce) | Unresolved | Unresolved | Unresolved | Unresolved |
| [saber.broken-response](jkx-parity.md#saberbroken-response) | JKX | JKX | Unresolved | Unresolved |
| [saber.broken-state](jkx-parity.md#saberbroken-state) | JKX | JKX | Unresolved | Unresolved |
| [saber.catch](jkx-parity.md#sabercatch) | JKX | JKX | Unresolved | Unresolved |
| [saber.chain-limit](jkx-parity.md#saberchain-limit) | Unresolved | JKX | Unresolved | Unresolved |
| [saber.chain-link](jkx-parity.md#saberchain-link) | Unresolved | JKX | Unresolved | Unresolved |
| [saber.clash](jkx-parity.md#saberclash) | feedback JKX, visibility Unresolved | feedback JKX, visibility Unresolved | Unresolved | Unresolved |
| [saber.contact](jkx-parity.md#sabercontact) | JKX | JKX | Unresolved | Unresolved |
| [saber.damage-fx](jkx-parity.md#saberdamage-fx) | Unresolved | Unresolved | Unresolved | Unresolved |
| [saber.deflect](jkx-parity.md#saberdeflect) | JKX | Unresolved | Unresolved | Unresolved |
| [saber.depth](jkx-parity.md#saberdepth) | JKX | Unresolved | Unresolved | Unresolved |
| [saber.direction](jkx-parity.md#saberdirection) | direction JKX, neutral Unresolved | JKX | Unresolved | Unresolved |
| [saber.disarm](jkx-parity.md#saberdisarm) | JKX | Unresolved | Unresolved | Unresolved |
| [saber.disarm-velocity](jkx-parity.md#saberdisarm-velocity) | Unresolved | Unresolved | Unresolved | Unresolved |
| [saber.first-person](jkx-parity.md#saberfirst-person) | Unresolved | Unresolved | Unresolved | Unresolved |
| [saber.flight-guard](jkx-parity.md#saberflight-guard) | — | JKX | — | Unresolved |
| [saber.flight-hit](jkx-parity.md#saberflight-hit) | — | hit JKX, order Unresolved | — | Unresolved |
| [saber.flight-reflect](jkx-parity.md#saberflight-reflect) | Unresolved | Unresolved | Unresolved | Unresolved |
| [saber.flight-steering](jkx-parity.md#saberflight-steering) | — | JKX | — | Unresolved |
| [saber.flip](jkx-parity.md#saberflip) | choose JKX, damage Unresolved | choose JKX, damage Unresolved | Unresolved | Unresolved |
| [saber.guard-clip](jkx-parity.md#saberguard-clip) | Unresolved | JKX | Unresolved | Unresolved |
| [saber.hilt-impact](jkx-parity.md#saberhilt-impact) | JKX | Unresolved | Unresolved | Unresolved |
| [saber.hum](jkx-parity.md#saberhum) | JKX | Unresolved | Unresolved | Unresolved |
| [saber.input](jkx-parity.md#saberinput) | JKX | JKX | Unresolved | Unresolved |
| [saber.intercept](jkx-parity.md#saberintercept) | JKX | Unresolved | Unresolved | Unresolved |
| [saber.knockaway](jkx-parity.md#saberknockaway) | JKX | Unresolved | Unresolved | Unresolved |
| [saber.knockdown](jkx-parity.md#saberknockdown) | JKX | Unresolved | Unresolved | Unresolved |
| [saber.leap-override](jkx-parity.md#saberleap-override) | — | — | Missing | Missing |
| [saber.liquid](jkx-parity.md#saberliquid) | JKX | Unresolved | Unresolved | Unresolved |
| [saber.lock-entry](jkx-parity.md#saberlock-entry) | JKX | JKX | Unresolved | Unresolved |
| [saber.lock-pose](jkx-parity.md#saberlock-pose) | JKX | JKX | Unresolved | Unresolved |
| [saber.lock-pressure](jkx-parity.md#saberlock-pressure) | JKX | JKX | Unresolved | Unresolved |
| [saber.lock-release](jkx-parity.md#saberlock-release) | JKX | JKX | Unresolved | Unresolved |
| [saber.lunge](jkx-parity.md#saberlunge) | JKX | JKX | Unresolved | Unresolved |
| [saber.mount](jkx-parity.md#sabermount) | Unresolved | Unresolved | Unresolved | Unresolved |
| [saber.move-power](jkx-parity.md#sabermove-power) | Unresolved | Unresolved | Unresolved | Unresolved |
| [saber.mp-ground-distance](jkx-parity.md#sabermp-ground-distance) | — | JKX | — | Unresolved |
| [saber.mp-reach](jkx-parity.md#sabermp-reach) | — | JKX | — | Unresolved |
| [saber.parry](jkx-parity.md#saberparry) | JKX | Unresolved | Unresolved | Unresolved |
| [saber.phase](jkx-parity.md#saberphase) | Unresolved | JKX | Unresolved | Unresolved |
| [saber.playback](jkx-parity.md#saberplayback) | JKX | JKX | Unresolved | Unresolved |
| [saber.rear](jkx-parity.md#saberrear) | JKX | JKX | Unresolved | Unresolved |
| [saber.rear-facing](jkx-parity.md#saberrear-facing) | Unresolved | Unresolved | Unresolved | Unresolved |
| [saber.recall](jkx-parity.md#saberrecall) | JKX | Unresolved | Unresolved | Unresolved |
| [saber.return](jkx-parity.md#saberreturn) | JKX | Unresolved | Unresolved | Unresolved |
| [saber.scorch](jkx-parity.md#saberscorch) | Unresolved | Unresolved | Unresolved | Unresolved |
| [saber.special-pose](jkx-parity.md#saberspecial-pose) | Unresolved | Unresolved | Unresolved | Unresolved |
| [saber.stance](jkx-parity.md#saberstance) | — | JKX | — | Unresolved |
| [saber.strong-leap](jkx-parity.md#saberstrong-leap) | leap JKX, moving Unresolved | leap JKX, moving Unresolved | leap JKX, moving Unresolved | leap Missing, moving Unresolved |
| [saber.style-cycle](jkx-parity.md#saberstyle-cycle) | Unresolved | Unresolved | Unresolved | Unresolved |
| [saber.throw](jkx-parity.md#saberthrow) | JKX | launch JKX, optics Unresolved | Unresolved | Unresolved |
| [saber.throw-target](jkx-parity.md#saberthrow-target) | JKX | Unresolved | Unresolved | Unresolved |
| [saber.transition](jkx-parity.md#sabertransition) | JKX | JKX | Unresolved | Unresolved |

### Academy ownership planning

Unlisted applicable plans remain undecided. Forecasts add no coverage.

- `saber.strong-leap` JK3SP · Confirmed JKX — Academy SP uses the shared ordinary strong launch rule.
- `saber.strong-leap` JK3MP · Expected JKX — The MP selector requests the 300 forward and 280 vertical launch. Academy dispatch is absent.
- `saber.leap-override` JK3SP · Expected JKX — Academy SP can replace the leap or cancel with LS_NONE before the staff and dual checks.
- `saber.leap-override` JK3MP · Expected JKX — Academy MP selects a replacement or falls back to LS_A_T2B.

## Four-way source candidates

Exact leaf names from citations, entry points and four-way matches. Body compares retail tokens across populated columns only. The JKX column includes resident SDK definitions. A dash means no same-name hit. Read the ownership findings above for split functions. All candidates remain unresolved unless reviewed explicitly. See [mode findings](jkx-mp-parity.md).

| Function | JK2SP | JK2MP | JK3SP | JK3MP | JKX / SDK | Body |
|---|---|---|---|---|---|---|
| `AI_RefreshGroup` | [AI_Utils.cpp L709](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L709) | - | [AI_Utils.cpp L715](../../references/OpenJK/code/game/AI_Utils.cpp#L715) | [NPC_AI_Utils.c L727](../../references/OpenJK/codemp/game/NPC_AI_Utils.c#L727) | - | different tokens |
| `AI_ValidateGroupMember` | [AI_Utils.cpp L324](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L324) | - | [AI_Utils.cpp L321](../../references/OpenJK/code/game/AI_Utils.cpp#L321) | [NPC_AI_Utils.c L330](../../references/OpenJK/codemp/game/NPC_AI_Utils.c#L330) | - | different tokens |
| `Asset_Parse` | - | [ui_main.c L599](../../.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_main.c#L599) | [ui_main.cpp L3044](../../references/OpenJK/code/ui/ui_main.cpp#L3044) | [ui_main.c L1083](../../references/OpenJK/codemp/ui/ui_main.c#L1083) | - | different tokens |
| `Blocked_Door` | [g_mover.cpp L1142](../../references/OpenJK/codeJK2/game/g_mover.cpp#L1142) | [g_mover.c L732](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mover.c#L732) | [g_mover.cpp L1150](../../references/OpenJK/code/game/g_mover.cpp#L1150) | [g_mover.c L1048](../../references/OpenJK/codemp/game/g_mover.c#L1048) | - | different tokens |
| `Blocked_Mover` | [Q3_Interface.cpp L1494](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L1494) | - | [Q3_Interface.cpp L1416](../../references/OpenJK/code/game/Q3_Interface.cpp#L1416) | [g_ICARUScb.c L653](../../references/OpenJK/codemp/game/g_ICARUScb.c#L653) | - | different tokens |
| `CGCam_Enable` | [cg_camera.cpp L77](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L77) | - | [cg_camera.cpp L77](../../references/OpenJK/code/cgame/cg_camera.cpp#L77) | [Q3_Interface.cpp L724](../../references/OpenJK/codemp/icarus/Q3_Interface.cpp#L724) | - | different tokens |
| `CG_AddRefEntWithTransportEffect` | [cg_ents.cpp L174](../../references/OpenJK/codeJK2/cgame/cg_ents.cpp#L174) | - | [cg_ents.cpp L203](../../references/OpenJK/code/cgame/cg_ents.cpp#L203) | - | - | same tokens |
| `CG_AddSaberBlade` | [cg_players.cpp L4405](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4405) | [cg_players.c L3483](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_players.c#L3483) | [cg_players.cpp L6739](../../references/OpenJK/code/cgame/cg_players.cpp#L6739) | [cg_players.c L6031](../../references/OpenJK/codemp/cgame/cg_players.c#L6031) | - | ambiguous |
| `CG_AddViewWeapon` | [cg_weapons.cpp L895](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L895) | [cg_weapons.c L738](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L738) | [cg_weapons.cpp L971](../../references/OpenJK/code/cgame/cg_weapons.cpp#L971) | [cg_weapons.c L782](../../references/OpenJK/codemp/cgame/cg_weapons.c#L782) | - | ambiguous |
| `CG_CalcViewValues` | [cg_view.cpp L1570](../../references/OpenJK/codeJK2/cgame/cg_view.cpp#L1570) | [cg_view.c L1174](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_view.c#L1174) | [cg_view.cpp L1579](../../references/OpenJK/code/cgame/cg_view.cpp#L1579) | [cg_view.c L1507](../../references/OpenJK/codemp/cgame/cg_view.c#L1507) | - | ambiguous |
| `CG_CheckSaberInWater` | [cg_players.cpp L4373](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4373) | - | [cg_players.cpp L5933](../../references/OpenJK/code/cgame/cg_players.cpp#L5933) | - | - | different tokens |
| `CG_CreateSaberMarks` | [cg_players.cpp L4287](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4287) | [cg_players.c L3394](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_players.c#L3394) | [cg_players.cpp L5847](../../references/OpenJK/code/cgame/cg_players.cpp#L5847) | [cg_players.c L5501](../../references/OpenJK/codemp/cgame/cg_players.c#L5501) | - | different tokens |
| `CG_DoSaber` | [cg_players.cpp L4190](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4190) | [cg_players.c L3260](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_players.c#L3260) | [cg_players.cpp L5746](../../references/OpenJK/code/cgame/cg_players.cpp#L5746) | [cg_players.c L5359](../../references/OpenJK/codemp/cgame/cg_players.c#L5359) | - | different tokens |
| `CG_Draw2D` | [cg_draw.cpp L2256](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L2256) | [cg_draw.c L3802](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3802) | [cg_draw.cpp L3910](../../references/OpenJK/code/cgame/cg_draw.cpp#L3910) | [cg_draw.c L7946](../../references/OpenJK/codemp/cgame/cg_draw.c#L7946) | - | different tokens |
| `CG_DrawActiveFrame` | [cg_view.cpp L1819](../../references/OpenJK/codeJK2/cgame/cg_view.cpp#L1819) | [cg_view.c L1492](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_view.c#L1492) | [cg_view.cpp L1991](../../references/OpenJK/code/cgame/cg_view.cpp#L1991) | [cg_view.c L2417](../../references/OpenJK/codemp/cgame/cg_view.c#L2417) | - | ambiguous |
| `CG_DrawAmmo` | [cg_draw.cpp L344](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L344) | [cg_draw.c L878](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L878) | [cg_draw.cpp L319](../../references/OpenJK/code/cgame/cg_draw.cpp#L319) | [cg_draw.c L875](../../references/OpenJK/codemp/cgame/cg_draw.c#L875) | - | different tokens |
| `CG_DrawHUD` | [cg_draw.cpp L748](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L748) | [cg_draw.c L1055](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L1055) | [cg_draw.cpp L1825](../../references/OpenJK/code/cgame/cg_draw.cpp#L1825) | [cg_draw.c L1323](../../references/OpenJK/codemp/cgame/cg_draw.c#L1323) | - | different tokens |
| `CG_EntityEvent` | [cg_event.cpp L258](../../references/OpenJK/codeJK2/cgame/cg_event.cpp#L258) | [cg_event.c L973](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_event.c#L973) | [cg_event.cpp L265](../../references/OpenJK/code/cgame/cg_event.cpp#L265) | [cg_event.c L1297](../../references/OpenJK/codemp/cgame/cg_event.c#L1297) | - | different tokens |
| `CG_FireWeapon` | [cg_weapons.cpp L2597](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L2597) | [cg_weapons.c L1610](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L1610) | [cg_weapons.cpp L2743](../../references/OpenJK/code/cgame/cg_weapons.cpp#L2743) | [cg_weapons.c L1831](../../references/OpenJK/codemp/cgame/cg_weapons.c#L1831) | - | different tokens |
| `CG_G2ClientSpineAngles` | [cg_players.cpp L1872](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L1872) | [cg_players.c L2097](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_players.c#L2097) | [cg_players.cpp L2022](../../references/OpenJK/code/cgame/cg_players.cpp#L2022) | - | - | different tokens |
| `CG_General` | [cg_ents.cpp L354](../../references/OpenJK/codeJK2/cgame/cg_ents.cpp#L354) | [cg_ents.c L488](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_ents.c#L488) | [cg_ents.cpp L315](../../references/OpenJK/code/cgame/cg_ents.cpp#L315) | [cg_ents.c L862](../../references/OpenJK/codemp/cgame/cg_ents.c#L862) | - | different tokens |
| `CG_GetCameraPos` | [cg_main.cpp L485](../../references/OpenJK/codeJK2/cgame/cg_main.cpp#L485) | - | [cg_main.cpp L505](../../references/OpenJK/code/cgame/cg_main.cpp#L505) | - | - | same tokens |
| `CG_GetPlayerLightLevel` | [cg_players.cpp L4053](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4053) | - | [cg_players.cpp L5425](../../references/OpenJK/code/cgame/cg_players.cpp#L5425) | - | - | different tokens |
| `CG_Init` | [cg_main.cpp L1729](../../references/OpenJK/codeJK2/cgame/cg_main.cpp#L1729) | [cg_main.c L2340](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_main.c#L2340) | [cg_main.cpp L2108](../../references/OpenJK/code/cgame/cg_main.cpp#L2108) | [cg_main.c L2402](../../references/OpenJK/codemp/cgame/cg_main.c#L2402) | - | different tokens |
| `CG_Item` | [cg_ents.cpp L856](../../references/OpenJK/codeJK2/cgame/cg_ents.cpp#L856) | [cg_ents.c L1322](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_ents.c#L1322) | [cg_ents.cpp L897](../../references/OpenJK/code/cgame/cg_ents.cpp#L897) | [cg_ents.c L1889](../../references/OpenJK/codemp/cgame/cg_ents.c#L1889) | - | different tokens |
| `CG_ItemPickup` | [cg_event.cpp L90](../../references/OpenJK/codeJK2/cgame/cg_event.cpp#L90) | [cg_event.c L509](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_event.c#L509) | [cg_event.cpp L92](../../references/OpenJK/code/cgame/cg_event.cpp#L92) | [cg_event.c L597](../../references/OpenJK/codemp/cgame/cg_event.c#L597) | - | different tokens |
| `CG_Limb` | [cg_ents.cpp L1875](../../references/OpenJK/codeJK2/cgame/cg_ents.cpp#L1875) | - | [cg_ents.cpp L2037](../../references/OpenJK/code/cgame/cg_ents.cpp#L2037) | - | - | different tokens |
| `CG_MissionCompletion` | [cg_scoreboard.cpp L158](../../references/OpenJK/codeJK2/cgame/cg_scoreboard.cpp#L158) | - | - | - | - | unresolved |
| `CG_OffsetFirstPersonView` | [cg_view.cpp L1008](../../references/OpenJK/codeJK2/cgame/cg_view.cpp#L1008) | [cg_view.c L699](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_view.c#L699) | [cg_view.cpp L1062](../../references/OpenJK/code/cgame/cg_view.cpp#L1062) | [cg_view.c L923](../../references/OpenJK/codemp/cgame/cg_view.c#L923) | - | different tokens |
| `CG_OffsetThirdPersonView` | [cg_view.cpp L705](../../references/OpenJK/codeJK2/cgame/cg_view.cpp#L705) | [cg_view.c L501](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_view.c#L501) | [cg_view.cpp L735](../../references/OpenJK/code/cgame/cg_view.cpp#L735) | [cg_view.c L627](../../references/OpenJK/codemp/cgame/cg_view.c#L627) | - | different tokens |
| `CG_Player` | [cg_players.cpp L4782](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4782) | [cg_players.c L4133](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_players.c#L4133) | [cg_players.cpp L6819](../../references/OpenJK/code/cgame/cg_players.cpp#L6819) | [cg_players.c L8445](../../references/OpenJK/codemp/cgame/cg_players.c#L8445) | - | ambiguous |
| `CG_RegisterWeapon` | [cg_weapons.cpp L47](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L47) | [cg_weaponinit.c L14](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weaponinit.c#L14) | [cg_weapons.cpp L48](../../references/OpenJK/code/cgame/cg_weapons.cpp#L48) | [cg_weaponinit.c L36](../../references/OpenJK/codemp/cgame/cg_weaponinit.c#L36) | - | different tokens |
| `CG_SaberClashFlare` | [cg_view.cpp L1511](../../references/OpenJK/codeJK2/cgame/cg_view.cpp#L1511) | [cg_draw.c L2764](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2764) | [cg_view.cpp L1520](../../references/OpenJK/code/cgame/cg_view.cpp#L1520) | [cg_draw.c L5339](../../references/OpenJK/codemp/cgame/cg_draw.c#L5339) | - | different tokens |
| `CG_SaberHumSoundForEnt` | [cg_players.cpp L4079](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4079) | - | - | - | - | unresolved |
| `CG_ScanForCrosshairEntity` | [cg_draw.cpp L1684](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1684) | [cg_draw.c L3042](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3042) | [cg_draw.cpp L2924](../../references/OpenJK/code/cgame/cg_draw.cpp#L2924) | [cg_draw.c L6080](../../references/OpenJK/codemp/cgame/cg_draw.c#L6080) | - | different tokens |
| `CG_StopWeaponSounds` | [cg_players.cpp L4116](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4116) | - | [cg_players.cpp L5458](../../references/OpenJK/code/cgame/cg_players.cpp#L5458) | - | - | different tokens |
| `CG_ToggleBinoculars` | [cg_consolecmds.cpp L97](../../references/OpenJK/codeJK2/cgame/cg_consolecmds.cpp#L97) | [cg_event.c L398](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_event.c#L398) | [cg_consolecmds.cpp L98](../../references/OpenJK/code/cgame/cg_consolecmds.cpp#L98) | [cg_event.c L458](../../references/OpenJK/codemp/cgame/cg_event.c#L458) | - | different tokens |
| `CG_ToggleLAGoggles` | [cg_consolecmds.cpp L145](../../references/OpenJK/codeJK2/cgame/cg_consolecmds.cpp#L145) | - | [cg_consolecmds.cpp L157](../../references/OpenJK/code/cgame/cg_consolecmds.cpp#L157) | - | - | different tokens |
| `CG_WeaponCheck` | [cg_weapons.cpp L1266](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L1266) | [cg_weapons.c L989](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L989) | [cg_weapons.cpp L1384](../../references/OpenJK/code/cgame/cg_weapons.cpp#L1384) | [cg_weapons.c L1041](../../references/OpenJK/codemp/cgame/cg_weapons.c#L1041) | - | different tokens |
| `CG_WeaponSelectable` | [cg_weapons.cpp L2027](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L2027) | [cg_weapons.c L1005](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L1005) | [cg_weapons.cpp L2069](../../references/OpenJK/code/cgame/cg_weapons.cpp#L2069) | [cg_weapons.c L1057](../../references/OpenJK/codemp/cgame/cg_weapons.c#L1057) | - | different tokens |
| `CG_Weapon_f` | [cg_weapons.cpp L2384](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L2384) | [cg_weapons.c L1365](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L1365) | [cg_weapons.cpp L2517](../../references/OpenJK/code/cgame/cg_weapons.cpp#L2517) | [cg_weapons.c L1517](../../references/OpenJK/codemp/cgame/cg_weapons.c#L1517) | - | different tokens |
| `CalcMuzzlePoint` | [g_weapon.cpp L372](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L372) | [g_weapon.c L2636](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2636) | [g_weapon.cpp L449](../../references/OpenJK/code/game/g_weapon.cpp#L449) | [g_weapon.c L3639](../../references/OpenJK/codemp/game/g_weapon.c#L3639) | - | different tokens |
| `ChangeWeapon` | [NPC_combat.cpp L564](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L564) | - | [NPC_combat.cpp L683](../../references/OpenJK/code/game/NPC_combat.cpp#L683) | [NPC_combat.c L594](../../references/OpenJK/codemp/game/NPC_combat.c#L594) | - | different tokens |
| `ClientEvents` | [g_active.cpp L1241](../../references/OpenJK/codeJK2/game/g_active.cpp#L1241) | [g_active.c L723](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_active.c#L723) | [g_active.cpp L1760](../../references/OpenJK/code/game/g_active.cpp#L1760) | [g_active.c L929](../../references/OpenJK/codemp/game/g_active.c#L929) | - | different tokens |
| `ClientSpawn` | [g_client.cpp L1519](../../references/OpenJK/codeJK2/game/g_client.cpp#L1519) | [g_client.c L1536](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c#L1536) | [g_client.cpp L2119](../../references/OpenJK/code/game/g_client.cpp#L2119) | [g_client.c L3090](../../references/OpenJK/codemp/game/g_client.c#L3090) | - | different tokens |
| `ClientThink` | [g_active.cpp L2913](../../references/OpenJK/codeJK2/game/g_active.cpp#L2913) | [g_active.c L1652](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_active.c#L1652) | [g_active.cpp L5549](../../references/OpenJK/code/game/g_active.cpp#L5549) | [g_active.c L3550](../../references/OpenJK/codemp/game/g_active.c#L3550) | - | different tokens |
| `ClientThink_real` | [g_active.cpp L1983](../../references/OpenJK/codeJK2/game/g_active.cpp#L1983) | [g_active.c L993](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_active.c#L993) | [g_active.cpp L4755](../../references/OpenJK/code/game/g_active.cpp#L4755) | [g_active.c L1867](../../references/OpenJK/codemp/game/g_active.c#L1867) | - | ambiguous |
| `CorpsePhysics` | [NPC.cpp L89](../../references/OpenJK/codeJK2/game/NPC.cpp#L89) | - | [NPC.cpp L89](../../references/OpenJK/code/game/NPC.cpp#L89) | [NPC.c L61](../../references/OpenJK/codemp/game/NPC.c#L61) | - | different tokens |
| `CreateNextSaveName` | - | - | [ui_main.cpp L824](../../references/OpenJK/code/ui/ui_main.cpp#L824) | - | - | unresolved |
| `DoImpact` | [g_active.cpp L588](../../references/OpenJK/codeJK2/game/g_active.cpp#L588) | [g_active.c L187](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_active.c#L187) | [g_active.cpp L739](../../references/OpenJK/code/game/g_active.cpp#L739) | [g_active.c L225](../../references/OpenJK/codemp/game/g_active.c#L225) | - | different tokens |
| `DuelTraceEnabled` | [AI_Jedi.cpp L30](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L30) | - | - | - | - | unresolved |
| `ExitEmplacedWeapon` | [g_active.cpp L1681](../../references/OpenJK/codeJK2/game/g_active.cpp#L1681) | - | [g_emplaced.cpp L893](../../references/OpenJK/code/game/g_emplaced.cpp#L893) | - | - | different tokens |
| `FireWeapon` | [g_weapon.cpp L470](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L470) | [g_weapon.c L2710](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2710) | [g_weapon.cpp L1187](../../references/OpenJK/code/game/g_weapon.cpp#L1187) | [g_weapon.c L4491](../../references/OpenJK/codemp/game/g_weapon.c#L4491) | [Player.cpp L6242](../../src/game/Player.cpp#L6242) | different tokens |
| `ForceGrip` | [wp_saber.cpp L6894](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6894) | [w_force.c L1221](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1221) | [wp_saber.cpp L10516](../../references/OpenJK/code/game/wp_saber.cpp#L10516) | [w_force.c L1374](../../references/OpenJK/codemp/game/w_force.c#L1374) | [Player.cpp L2241](../../src/game/jkx/mp/Player.cpp#L2241) | different tokens |
| `ForceHeal` | [wp_saber.cpp L6583](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6583) | [w_force.c L936](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L936) | [wp_saber.cpp L10196](../../references/OpenJK/code/game/wp_saber.cpp#L10196) | [w_force.c L1087](../../references/OpenJK/codemp/game/w_force.c#L1087) | [PlayerForce.inl L99](../../src/game/jkx/gamesys/PlayerForce.inl#L99), [ForcePowers.h L32](../../src/game/jkx/jk2mp/ForcePowers.h#L32) | different tokens |
| `ForceJump` | [wp_saber.cpp L7510](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7510) | [w_force.c L2118](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2118) | [wp_saber.cpp L12415](../../references/OpenJK/code/game/wp_saber.cpp#L12415) | [w_force.c L2316](../../references/OpenJK/codemp/game/w_force.c#L2316) | - | different tokens |
| `ForceJumpCharge` | [wp_saber.cpp L7405](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7405) | [w_force.c L1973](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1973) | [wp_saber.cpp L12310](../../references/OpenJK/code/game/wp_saber.cpp#L12310) | [w_force.c L2171](../../references/OpenJK/codemp/game/w_force.c#L2171) | - | different tokens |
| `ForceLightning` | [wp_saber.cpp L7112](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7112) | [w_force.c L1458](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1458) | [wp_saber.cpp L10910](../../references/OpenJK/code/game/wp_saber.cpp#L10910) | [w_force.c L1628](../../references/OpenJK/codemp/game/w_force.c#L1628) | - | different tokens |
| `ForceLightningDamage` | [wp_saber.cpp L7166](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7166) | [w_force.c L1497](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1497) | [wp_saber.cpp L10983](../../references/OpenJK/code/game/wp_saber.cpp#L10983) | [w_force.c L1666](../../references/OpenJK/codemp/game/w_force.c#L1666) | [Player.cpp L2401](../../src/game/jkx/mp/Player.cpp#L2401), [ForceLightning.h L21](../../src/game/jkx/weapon/ForceLightning.h#L21) | different tokens |
| `ForceShootLightning` | [wp_saber.cpp L7264](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7264) | [w_force.c L1556](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1556) | [wp_saber.cpp L11156](../../references/OpenJK/code/game/wp_saber.cpp#L11156) | [w_force.c L1756](../../references/OpenJK/codemp/game/w_force.c#L1756) | [Player.cpp L2433](../../src/game/jkx/mp/Player.cpp#L2433) | different tokens |
| `ForceSpeed` | [wp_saber.cpp L6557](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6557) | [w_force.c L1283](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1283) | [wp_saber.cpp L10049](../../references/OpenJK/code/game/wp_saber.cpp#L10049) | [w_force.c L1447](../../references/OpenJK/codemp/game/w_force.c#L1447) | [PlayerForce.inl L120](../../src/game/jkx/gamesys/PlayerForce.inl#L120), [ForcePowers.h L48](../../src/game/jkx/jk2mp/ForcePowers.h#L48) | different tokens |
| `ForceTelepathy` | [wp_saber.cpp L6710](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6710) | [w_force.c L2223](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2223) | [wp_saber.cpp L10309](../../references/OpenJK/code/game/wp_saber.cpp#L10309) | [w_force.c L2581](../../references/OpenJK/codemp/game/w_force.c#L2581) | [PlayerForce.inl L280](../../src/game/jkx/gamesys/PlayerForce.inl#L280), [Player.cpp L2121](../../src/game/jkx/mp/Player.cpp#L2121) | different tokens |
| `ForceThrow` | [wp_saber.cpp L5605](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5605) | [w_force.c L2531](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2531) | [wp_saber.cpp L8945](../../references/OpenJK/code/game/wp_saber.cpp#L8945) | [w_force.c L2914](../../references/OpenJK/codemp/game/w_force.c#L2914) | [Player.cpp L1877](../../src/game/jkx/mp/Player.cpp#L1877), [Player.cpp L185](../../src/game/Player.cpp#L185) | different tokens |
| `GEntity_BlockedFunc` | [g_functions.cpp L186](../../references/OpenJK/codeJK2/game/g_functions.cpp#L186) | - | [g_functions.cpp L192](../../references/OpenJK/code/game/g_functions.cpp#L192) | - | - | ambiguous |
| `G_AttackDelay` | [NPC_combat.cpp L147](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L147) | - | [NPC_combat.cpp L191](../../references/OpenJK/code/game/NPC_combat.cpp#L191) | [NPC_combat.c L139](../../references/OpenJK/codemp/game/NPC_combat.c#L139) | - | different tokens |
| `G_BounceMissile` | [g_missile.cpp L353](../../references/OpenJK/codeJK2/game/g_missile.cpp#L353) | [g_missile.c L133](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_missile.c#L133) | [g_missile.cpp L365](../../references/OpenJK/code/game/g_missile.cpp#L365) | [g_missile.c L154](../../references/OpenJK/codemp/game/g_missile.c#L154) | - | different tokens |
| `G_CheckClampUcmd` | [g_active.cpp L1327](../../references/OpenJK/codeJK2/game/g_active.cpp#L1327) | - | [g_active.cpp L2454](../../references/OpenJK/code/game/g_active.cpp#L2454) | - | - | different tokens |
| `G_CheckForStrongAttackMomentum` | [g_combat.cpp L4183](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4183) | - | [g_combat.cpp L4697](../../references/OpenJK/code/game/g_combat.cpp#L4697) | - | - | same tokens |
| `G_CheckSpecialPersistentEvents` | [g_main.cpp L910](../../references/OpenJK/codeJK2/game/g_main.cpp#L910) | - | [g_main.cpp L1014](../../references/OpenJK/code/game/g_main.cpp#L1014) | - | - | different tokens |
| `G_CheckVictoryScript` | [g_combat.cpp L351](../../references/OpenJK/codeJK2/game/g_combat.cpp#L351) | - | [g_combat.cpp L405](../../references/OpenJK/code/game/g_combat.cpp#L405) | [g_combat.c L2002](../../references/OpenJK/codemp/game/g_combat.c#L2002) | - | same tokens |
| `G_ChooseLookEnemy` | [g_active.cpp L305](../../references/OpenJK/codeJK2/game/g_active.cpp#L305) | - | [g_active.cpp L365](../../references/OpenJK/code/game/g_active.cpp#L365) | - | - | different tokens |
| `G_CreateG2AttachedWeaponModel` | [wp_saber.cpp L265](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L265) | - | [wp_saber.cpp L361](../../references/OpenJK/code/game/wp_saber.cpp#L361) | - | - | different tokens |
| `G_Damage` | [g_combat.cpp L4794](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4794) | [g_combat.c L2172](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L2172) | [g_combat.cpp L5487](../../references/OpenJK/code/game/g_combat.cpp#L5487) | [g_combat.c L4425](../../references/OpenJK/codemp/game/g_combat.c#L4425) | - | different tokens |
| `G_Dismember` | [g_combat.cpp L1780](../../references/OpenJK/codeJK2/game/g_combat.cpp#L1780) | [g_combat.c L1897](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L1897) | [g_combat.cpp L1966](../../references/OpenJK/code/game/g_combat.cpp#L1966) | [g_combat.c L3341](../../references/OpenJK/codemp/game/g_combat.c#L3341) | - | different tokens |
| `G_Dismemberable` | [g_combat.cpp L2077](../../references/OpenJK/codeJK2/game/g_combat.cpp#L2077) | - | [g_combat.cpp L2234](../../references/OpenJK/code/game/g_combat.cpp#L2234) | - | - | different tokens |
| `G_Dismemberable2` | [g_combat.cpp L2129](../../references/OpenJK/codeJK2/game/g_combat.cpp#L2129) | - | [g_combat.cpp L2286](../../references/OpenJK/code/game/g_combat.cpp#L2286) | - | - | different tokens |
| `G_DynamicMusicUpdate` | [g_main.cpp L196](../../references/OpenJK/codeJK2/game/g_main.cpp#L196) | - | [g_main.cpp L249](../../references/OpenJK/code/game/g_main.cpp#L249) | - | - | different tokens |
| `G_GetHitLocFromSurfName` | [g_combat.cpp L810](../../references/OpenJK/codeJK2/game/g_combat.cpp#L810) | - | [g_combat.cpp L877](../../references/OpenJK/code/game/g_combat.cpp#L877) | [g_combat.c L3689](../../references/OpenJK/codemp/game/g_combat.c#L3689) | - | ambiguous |
| `G_GetSelfForPlayerCmd` | [g_svcmds.cpp L178](../../references/OpenJK/codeJK2/game/g_svcmds.cpp#L178) | - | [g_svcmds.cpp L167](../../references/OpenJK/code/game/g_svcmds.cpp#L167) | - | - | same tokens |
| `G_InitCvars` | [g_main.cpp L555](../../references/OpenJK/codeJK2/game/g_main.cpp#L555) | - | [g_main.cpp L614](../../references/OpenJK/code/game/g_main.cpp#L614) | - | - | different tokens |
| `G_JediInRoom` | [g_combat.cpp L767](../../references/OpenJK/codeJK2/game/g_combat.cpp#L767) | - | [g_combat.cpp L834](../../references/OpenJK/code/game/g_combat.cpp#L834) | - | - | same tokens |
| `G_Knockdown` | [g_combat.cpp L4382](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4382) | - | [g_combat.cpp L4979](../../references/OpenJK/code/game/g_combat.cpp#L4979) | [g_combat.c L4383](../../references/OpenJK/codemp/game/g_combat.c#L4383) | - | different tokens |
| `G_MatchPlayerWeapon` | [g_active.cpp L1078](../../references/OpenJK/codeJK2/game/g_active.cpp#L1078) | - | [g_active.cpp L1621](../../references/OpenJK/code/game/g_active.cpp#L1621) | - | - | different tokens |
| `G_MissileImpact` | [g_missile.cpp L550](../../references/OpenJK/codeJK2/game/g_missile.cpp#L550) | [g_missile.c L314](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_missile.c#L314) | [g_missile.cpp L635](../../references/OpenJK/code/game/g_missile.cpp#L635) | [g_missile.c L362](../../references/OpenJK/codemp/game/g_missile.c#L362) | - | different tokens |
| `G_MissileImpacted` | [g_missile.cpp L444](../../references/OpenJK/codeJK2/game/g_missile.cpp#L444) | - | [g_missile.cpp L501](../../references/OpenJK/code/game/g_missile.cpp#L501) | - | - | different tokens |
| `G_PilotXWing` | [g_client.cpp L1341](../../references/OpenJK/codeJK2/game/g_client.cpp#L1341) | - | - | - | - | unresolved |
| `G_PlayerGuiltDeath` | [g_main.cpp L1172](../../references/OpenJK/codeJK2/game/g_main.cpp#L1172) | - | [g_main.cpp L1256](../../references/OpenJK/code/game/g_main.cpp#L1256) | - | - | different tokens |
| `G_ReadSessionData` | [g_session.cpp L112](../../references/OpenJK/codeJK2/game/g_session.cpp#L112) | [g_session.c L52](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_session.c#L52) | [g_session.cpp L115](../../references/OpenJK/code/game/g_session.cpp#L115) | [g_session.c L97](../../references/OpenJK/codemp/game/g_session.c#L97) | - | different tokens |
| `G_ReflectMissile` | [g_missile.cpp L135](../../references/OpenJK/codeJK2/game/g_missile.cpp#L135) | [g_missile.c L17](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_missile.c#L17) | [g_missile.cpp L147](../../references/OpenJK/code/game/g_missile.cpp#L147) | [g_missile.c L43](../../references/OpenJK/codemp/game/g_missile.c#L43) | - | different tokens |
| `G_RollMissile` | [g_missile.cpp L910](../../references/OpenJK/codeJK2/game/g_missile.cpp#L910) | - | [g_missile.cpp L1029](../../references/OpenJK/code/game/g_missile.cpp#L1029) | - | - | different tokens |
| `G_RunMissile` | [g_missile.cpp L1166](../../references/OpenJK/codeJK2/game/g_missile.cpp#L1166) | [g_missile.c L590](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_missile.c#L590) | [g_missile.cpp L1285](../../references/OpenJK/code/game/g_missile.cpp#L1285) | [g_missile.c L815](../../references/OpenJK/codemp/game/g_missile.c#L815) | - | different tokens |
| `G_SaberLockStrength` | [bg_pmove.cpp L6406](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6406) | - | [bg_pmove.cpp L10398](../../references/OpenJK/code/game/bg_pmove.cpp#L10398) | - | - | different tokens |
| `G_SetEnemy` | [NPC_combat.cpp L347](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L347) | [g_items.c L509](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_items.c#L509) | [NPC_combat.cpp L403](../../references/OpenJK/code/game/NPC_combat.cpp#L403) | [NPC_combat.c L373](../../references/OpenJK/codemp/game/NPC_combat.c#L373) | - | different tokens |
| `G_StandardHumanoid` | [g_client.cpp L806](../../references/OpenJK/codeJK2/game/g_client.cpp#L806) | - | [g_client.cpp L895](../../references/OpenJK/code/game/g_client.cpp#L895) | - | - | different tokens |
| `G_Throw` | [wp_saber.cpp L308](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L308) | - | [wp_saber.cpp L478](../../references/OpenJK/code/game/wp_saber.cpp#L478) | [g_utils.c L336](../../references/OpenJK/codemp/game/g_utils.c#L336) | - | different tokens |
| `G_TrackWeaponUsage` | [g_combat.cpp L4664](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4664) | - | [g_combat.cpp L5311](../../references/OpenJK/code/game/g_combat.cpp#L5311) | - | - | different tokens |
| `G_Victory` | [g_cmds.cpp L995](../../references/OpenJK/codeJK2/game/g_cmds.cpp#L995) | - | [g_cmds.cpp L1000](../../references/OpenJK/code/game/g_cmds.cpp#L1000) | - | - | different tokens |
| `G_WriteClientSessionData` | [g_session.cpp L46](../../references/OpenJK/codeJK2/game/g_session.cpp#L46) | [g_session.c L23](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_session.c#L23) | [g_session.cpp L45](../../references/OpenJK/code/game/g_session.cpp#L45) | [g_session.c L46](../../references/OpenJK/codemp/game/g_session.c#L46) | - | different tokens |
| `IT_Name` | [g_itemLoad.cpp L86](../../references/OpenJK/codeJK2/game/g_itemLoad.cpp#L86) | - | [g_itemLoad.cpp L95](../../references/OpenJK/code/game/g_itemLoad.cpp#L95) | - | - | different tokens |
| `IT_Tag` | [g_itemLoad.cpp L297](../../references/OpenJK/codeJK2/game/g_itemLoad.cpp#L297) | - | [g_itemLoad.cpp L307](../../references/OpenJK/code/game/g_itemLoad.cpp#L307) | - | - | different tokens |
| `IdealDistance` | [NPC_combat.cpp L2332](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2332) | - | [NPC_combat.cpp L2552](../../references/OpenJK/code/game/NPC_combat.cpp#L2552) | [NPC_combat.c L2441](../../references/OpenJK/codemp/game/NPC_combat.c#L2441) | - | different tokens |
| `ImperialProbe_FireBlaster` | [AI_ImperialProbe.cpp L288](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L288) | - | [AI_ImperialProbe.cpp L287](../../references/OpenJK/code/game/AI_ImperialProbe.cpp#L287) | [NPC_AI_ImperialProbe.c L277](../../references/OpenJK/codemp/game/NPC_AI_ImperialProbe.c#L277) | - | different tokens |
| `ItemParse_isSaber` | - | - | [ui_shared.cpp L4858](../../references/OpenJK/code/ui/ui_shared.cpp#L4858) | [ui_shared.c L8292](../../references/OpenJK/codemp/ui/ui_shared.c#L8292) | - | different tokens |
| `ItemParse_isSaber2` | - | - | [ui_shared.cpp L4884](../../references/OpenJK/code/ui/ui_shared.cpp#L4884) | [ui_shared.c L8320](../../references/OpenJK/codemp/ui/ui_shared.c#L8320) | - | different tokens |
| `Item_Model_Paint` | - | [ui_shared.c L4357](../../.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_shared.c#L4357) | [ui_shared.cpp L7130](../../references/OpenJK/code/ui/ui_shared.cpp#L7130) | [ui_shared.c L5242](../../references/OpenJK/codemp/ui/ui_shared.c#L5242) | - | different tokens |
| `Jedi_AdjustSaberAnimLevel` | [AI_Jedi.cpp L682](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L682) | - | [AI_Jedi.cpp L1147](../../references/OpenJK/code/game/AI_Jedi.cpp#L1147) | [NPC_AI_Jedi.c L1331](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1331) | - | different tokens |
| `Jedi_Advance` | [AI_Jedi.cpp L668](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L668) | - | [AI_Jedi.cpp L1129](../../references/OpenJK/code/game/AI_Jedi.cpp#L1129) | [NPC_AI_Jedi.c L1316](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1316) | - | different tokens |
| `Jedi_Aggression` | [AI_Jedi.cpp L234](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L234) | - | [AI_Jedi.cpp L638](../../references/OpenJK/code/game/AI_Jedi.cpp#L638) | [NPC_AI_Jedi.c L868](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L868) | - | different tokens |
| `Jedi_AggressionErosion` | [AI_Jedi.cpp L271](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L271) | - | [AI_Jedi.cpp L675](../../references/OpenJK/code/game/AI_Jedi.cpp#L675) | [NPC_AI_Jedi.c L905](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L905) | - | different tokens |
| `Jedi_Ambush` | [AI_Jedi.cpp L4666](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4666) | - | [AI_Jedi.cpp L6247](../../references/OpenJK/code/game/AI_Jedi.cpp#L6247) | [NPC_AI_Jedi.c L5516](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5516) | - | different tokens |
| `Jedi_Attack` | [AI_Jedi.cpp L4959](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4959) | - | [AI_Jedi.cpp L6585](../../references/OpenJK/code/game/AI_Jedi.cpp#L6585) | [NPC_AI_Jedi.c L5814](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5814) | - | different tokens |
| `Jedi_AttackDecide` | [AI_Jedi.cpp L3500](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3500) | - | [AI_Jedi.cpp L5252](../../references/OpenJK/code/game/AI_Jedi.cpp#L5252) | [NPC_AI_Jedi.c L4289](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4289) | - | different tokens |
| `Jedi_BattleTaunt` | [AI_Jedi.cpp L339](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L339) | - | [AI_Jedi.cpp L754](../../references/OpenJK/code/game/AI_Jedi.cpp#L754) | [NPC_AI_Jedi.c L985](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L985) | - | different tokens |
| `Jedi_CanPullBackSaber` | [AI_Jedi.cpp L4845](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4845) | - | [AI_Jedi.cpp L6439](../../references/OpenJK/code/game/AI_Jedi.cpp#L6439) | [NPC_AI_Jedi.c L5699](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5699) | - | different tokens |
| `Jedi_CheckAmbushPlayer` | [AI_Jedi.cpp L4599](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4599) | - | [AI_Jedi.cpp L6180](../../references/OpenJK/code/game/AI_Jedi.cpp#L6180) | [NPC_AI_Jedi.c L5434](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5434) | - | different tokens |
| `Jedi_CheckCloak` | [AI_Jedi.cpp L211](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L211) | - | [AI_Jedi.cpp L607](../../references/OpenJK/code/game/AI_Jedi.cpp#L607) | [NPC_AI_Jedi.c L840](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L840) | - | different tokens |
| `Jedi_CheckDanger` | [AI_Jedi.cpp L4579](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4579) | - | [AI_Jedi.cpp L6160](../../references/OpenJK/code/game/AI_Jedi.cpp#L6160) | [NPC_AI_Jedi.c L5414](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5414) | - | different tokens |
| `Jedi_CheckDecreaseSaberAnimLevel` | [AI_Jedi.cpp L751](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L751) | - | [AI_Jedi.cpp L1233](../../references/OpenJK/code/game/AI_Jedi.cpp#L1233) | [NPC_AI_Jedi.c L1400](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1400) | - | different tokens |
| `Jedi_CheckEnemyMovement` | [AI_Jedi.cpp L4066](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4066) | - | [AI_Jedi.cpp L5419](../../references/OpenJK/code/game/AI_Jedi.cpp#L5419) | [NPC_AI_Jedi.c L4889](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4889) | - | different tokens |
| `Jedi_CheckFlipEvasions` | [AI_Jedi.cpp L1370](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1370) | - | [AI_Jedi.cpp L2313](../../references/OpenJK/code/game/AI_Jedi.cpp#L2313) | [NPC_AI_Jedi.c L1952](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1952) | - | different tokens |
| `Jedi_CheckJumps` | [AI_Jedi.cpp L4186](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4186) | - | [AI_Jedi.cpp L5568](../../references/OpenJK/code/game/AI_Jedi.cpp#L5568) | [NPC_AI_Jedi.c L5010](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5010) | - | different tokens |
| `Jedi_ClearPathToSpot` | [AI_Jedi.cpp L379](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L379) | - | [AI_Jedi.cpp L812](../../references/OpenJK/code/game/AI_Jedi.cpp#L812) | [NPC_AI_Jedi.c L1025](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1025) | - | different tokens |
| `Jedi_ClearTimers` | [AI_Jedi.cpp L112](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L112) | - | [AI_Jedi.cpp L129](../../references/OpenJK/code/game/AI_Jedi.cpp#L129) | [NPC_AI_Jedi.c L115](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L115) | - | different tokens |
| `Jedi_Cloak` | [AI_Jedi.cpp L182](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L182) | - | [AI_Jedi.cpp L578](../../references/OpenJK/code/game/AI_Jedi.cpp#L578) | [NPC_AI_Jedi.c L804](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L804) | - | different tokens |
| `Jedi_Combat` | [AI_Jedi.cpp L4299](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4299) | - | [AI_Jedi.cpp L5798](../../references/OpenJK/code/game/AI_Jedi.cpp#L5798) | [NPC_AI_Jedi.c L5123](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5123) | - | different tokens |
| `Jedi_CombatDistance` | [AI_Jedi.cpp L768](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L768) | - | [AI_Jedi.cpp L1351](../../references/OpenJK/code/game/AI_Jedi.cpp#L1351) | [NPC_AI_Jedi.c L1418](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1418) | - | different tokens |
| `Jedi_CombatIdle` | [AI_Jedi.cpp L3437](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3437) | - | [AI_Jedi.cpp L5176](../../references/OpenJK/code/game/AI_Jedi.cpp#L5176) | [NPC_AI_Jedi.c L4225](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4225) | - | different tokens |
| `Jedi_CombatTimersUpdate` | [AI_Jedi.cpp L3237](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3237) | - | [AI_Jedi.cpp L4967](../../references/OpenJK/code/game/AI_Jedi.cpp#L4967) | [NPC_AI_Jedi.c L4012](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4012) | - | different tokens |
| `Jedi_DebounceDirectionChanges` | [AI_Jedi.cpp L3052](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3052) | - | [AI_Jedi.cpp L4728](../../references/OpenJK/code/game/AI_Jedi.cpp#L4728) | [NPC_AI_Jedi.c L3821](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3821) | - | different tokens |
| `Jedi_Decloak` | [AI_Jedi.cpp L197](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L197) | - | [AI_Jedi.cpp L593](../../references/OpenJK/code/game/AI_Jedi.cpp#L593) | [NPC_AI_Jedi.c L823](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L823) | - | different tokens |
| `Jedi_DodgeEvasion` | [AI_Jedi.cpp L1188](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1188) | [w_force.c L4818](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L4818) | [AI_Jedi.cpp L2092](../../references/OpenJK/code/game/AI_Jedi.cpp#L2092) | [w_force.c L5490](../../references/OpenJK/codemp/game/w_force.c#L5490) | - | different tokens |
| `Jedi_EvasionSaber` | [AI_Jedi.cpp L2593](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2593) | - | [AI_Jedi.cpp L4117](../../references/OpenJK/code/game/AI_Jedi.cpp#L4117) | [NPC_AI_Jedi.c L3325](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3325) | - | different tokens |
| `Jedi_FaceEnemy` | [AI_Jedi.cpp L2998](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2998) | - | [AI_Jedi.cpp L4639](../../references/OpenJK/code/game/AI_Jedi.cpp#L4639) | [NPC_AI_Jedi.c L3744](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3744) | - | different tokens |
| `Jedi_FindEnemyInCone` | [AI_Jedi.cpp L2888](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2888) | - | [AI_Jedi.cpp L4470](../../references/OpenJK/code/game/AI_Jedi.cpp#L4470) | [NPC_AI_Jedi.c L3631](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3631) | - | different tokens |
| `Jedi_HoldPosition` | [AI_Jedi.cpp L558](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L558) | - | [AI_Jedi.cpp L991](../../references/OpenJK/code/game/AI_Jedi.cpp#L991) | [NPC_AI_Jedi.c L1204](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1204) | - | different tokens |
| `Jedi_Hunt` | [AI_Jedi.cpp L609](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L609) | - | [AI_Jedi.cpp L1034](../../references/OpenJK/code/game/AI_Jedi.cpp#L1034) | [NPC_AI_Jedi.c L1257](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1257) | - | different tokens |
| `Jedi_Jump` | [AI_Jedi.cpp L3634](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3634) | - | - | [NPC_AI_Jedi.c L4445](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4445) | - | different tokens |
| `Jedi_Jumping` | [AI_Jedi.cpp L4017](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4017) | - | - | [NPC_AI_Jedi.c L4839](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4839) | - | different tokens |
| `Jedi_Move` | [AI_Jedi.cpp L577](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L577) | - | [AI_Jedi.cpp L1010](../../references/OpenJK/code/game/AI_Jedi.cpp#L1010) | [NPC_AI_Jedi.c L1223](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1223) | - | different tokens |
| `Jedi_Patrol` | [AI_Jedi.cpp L4691](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4691) | - | [AI_Jedi.cpp L6276](../../references/OpenJK/code/game/AI_Jedi.cpp#L6276) | [NPC_AI_Jedi.c L5544](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5544) | - | different tokens |
| `Jedi_PlayBlockedPushSound` | [AI_Jedi.cpp L137](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L137) | - | [AI_Jedi.cpp L173](../../references/OpenJK/code/game/AI_Jedi.cpp#L173) | [NPC_AI_Jedi.c L142](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L142) | - | different tokens |
| `Jedi_PlayDeflectSound` | [AI_Jedi.cpp L150](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L150) | - | [AI_Jedi.cpp L186](../../references/OpenJK/code/game/AI_Jedi.cpp#L186) | [NPC_AI_Jedi.c L155](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L155) | - | different tokens |
| `Jedi_QuickReactions` | [AI_Jedi.cpp L1749](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1749) | - | [AI_Jedi.cpp L2800](../../references/OpenJK/code/game/AI_Jedi.cpp#L2800) | [NPC_AI_Jedi.c L2412](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L2412) | - | different tokens |
| `Jedi_ReCalcParryTime` | [AI_Jedi.cpp L1611](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1611) | - | [AI_Jedi.cpp L2645](../../references/OpenJK/code/game/AI_Jedi.cpp#L2645) | [NPC_AI_Jedi.c L2278](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L2278) | - | different tokens |
| `Jedi_Retreat` | [AI_Jedi.cpp L656](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L656) | - | [AI_Jedi.cpp L1117](../../references/OpenJK/code/game/AI_Jedi.cpp#L1117) | [NPC_AI_Jedi.c L1304](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1304) | - | different tokens |
| `Jedi_SaberBlock` | [AI_Jedi.cpp L2369](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2369) | - | [AI_Jedi.cpp L3839](../../references/OpenJK/code/game/AI_Jedi.cpp#L3839) | [NPC_AI_Jedi.c L3088](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3088) | - | different tokens |
| `Jedi_SaberBlockGo` | [AI_Jedi.cpp L1791](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1791) | - | [AI_Jedi.cpp L2948](../../references/OpenJK/code/game/AI_Jedi.cpp#L2948) | [NPC_AI_Jedi.c L2454](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L2454) | - | different tokens |
| `Jedi_SaberBusy` | [AI_Jedi.cpp L1761](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1761) | - | [AI_Jedi.cpp L2812](../../references/OpenJK/code/game/AI_Jedi.cpp#L2812) | [NPC_AI_Jedi.c L2424](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L2424) | - | different tokens |
| `Jedi_SetEnemyInfo` | [AI_Jedi.cpp L2965](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2965) | - | [AI_Jedi.cpp L4547](../../references/OpenJK/code/game/AI_Jedi.cpp#L4547) | [NPC_AI_Jedi.c L3708](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3708) | - | different tokens |
| `Jedi_Strafe` | [AI_Jedi.cpp L1098](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1098) | - | [AI_Jedi.cpp L1998](../../references/OpenJK/code/game/AI_Jedi.cpp#L1998) | [NPC_AI_Jedi.c L1855](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1855) | - | different tokens |
| `Jedi_TimersApply` | [AI_Jedi.cpp L3183](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3183) | - | [AI_Jedi.cpp L4907](../../references/OpenJK/code/game/AI_Jedi.cpp#L4907) | [NPC_AI_Jedi.c L3952](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3952) | - | different tokens |
| `Jedi_TryJump` | [AI_Jedi.cpp L3880](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3880) | - | - | [NPC_AI_Jedi.c L4691](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4691) | - | different tokens |
| `Jedi_WaitingAmbush` | [AI_Jedi.cpp L4677](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4677) | - | [AI_Jedi.cpp L6262](../../references/OpenJK/code/game/AI_Jedi.cpp#L6262) | [NPC_AI_Jedi.c L5530](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5530) | - | same tokens |
| `LimbThink` | [g_combat.cpp L1520](../../references/OpenJK/codeJK2/game/g_combat.cpp#L1520) | [g_combat.c L1777](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L1777) | [g_combat.cpp L1607](../../references/OpenJK/code/game/g_combat.cpp#L1607) | [g_combat.c L3298](../../references/OpenJK/codemp/game/g_combat.c#L3298) | - | different tokens |
| `Mark1Dead_FireBlaster` | [AI_Mark1.cpp L186](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L186) | - | [AI_Mark1.cpp L187](../../references/OpenJK/code/game/AI_Mark1.cpp#L187) | [NPC_AI_Mark1.c L189](../../references/OpenJK/codemp/game/NPC_AI_Mark1.c#L189) | - | different tokens |
| `Mark1Dead_FireRocket` | [AI_Mark1.cpp L141](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L141) | - | [AI_Mark1.cpp L142](../../references/OpenJK/code/game/AI_Mark1.cpp#L142) | [NPC_AI_Mark1.c L142](../../references/OpenJK/codemp/game/NPC_AI_Mark1.c#L142) | - | different tokens |
| `Mark1_FireBlaster` | [AI_Mark1.cpp L439](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L439) | - | [AI_Mark1.cpp L440](../../references/OpenJK/code/game/AI_Mark1.cpp#L440) | [NPC_AI_Mark1.c L442](../../references/OpenJK/codemp/game/NPC_AI_Mark1.c#L442) | - | different tokens |
| `Mark1_FireRocket` | [AI_Mark1.cpp L569](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp#L569) | - | [AI_Mark1.cpp L570](../../references/OpenJK/code/game/AI_Mark1.cpp#L570) | [NPC_AI_Mark1.c L573](../../references/OpenJK/codemp/game/NPC_AI_Mark1.c#L573) | - | different tokens |
| `Mark2_FireBlaster` | [AI_Mark2.cpp L158](../../references/OpenJK/codeJK2/game/AI_Mark2.cpp#L158) | - | [AI_Mark2.cpp L159](../../references/OpenJK/code/game/AI_Mark2.cpp#L159) | [NPC_AI_Mark2.c L156](../../references/OpenJK/codemp/game/NPC_AI_Mark2.c#L156) | - | different tokens |
| `NAVNEW_Bypass` | [g_navnew.cpp L368](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L368) | - | - | [g_navnew.c L369](../../references/OpenJK/codemp/game/g_navnew.c#L369) | - | different tokens |
| `NAVNEW_CheckDoubleBlock` | [g_navnew.cpp L405](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L405) | - | - | [g_navnew.c L406](../../references/OpenJK/codemp/game/g_navnew.c#L406) | - | same tokens |
| `NAVNEW_MoveToGoal` | [g_navnew.cpp L594](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L594) | - | - | [g_navnew.c L600](../../references/OpenJK/codemp/game/g_navnew.c#L600) | - | different tokens |
| `NAVNEW_ResolveEntityCollision` | [g_navnew.cpp L420](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L420) | - | - | [g_navnew.c L421](../../references/OpenJK/codemp/game/g_navnew.c#L421) | - | different tokens |
| `NAVNEW_SidestepBlocker` | [g_navnew.cpp L243](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L243) | - | - | [g_navnew.c L244](../../references/OpenJK/codemp/game/g_navnew.c#L244) | - | different tokens |
| `NAV_Bypass` | [g_nav.cpp L574](../../references/OpenJK/codeJK2/game/g_nav.cpp#L574) | - | - | [g_nav.c L611](../../references/OpenJK/codemp/game/g_nav.c#L611) | - | different tokens |
| `NAV_ResolveBlock` | [g_nav.cpp L681](../../references/OpenJK/codeJK2/game/g_nav.cpp#L681) | - | - | [g_nav.c L718](../../references/OpenJK/codemp/game/g_nav.c#L718) | - | different tokens |
| `NAV_ResolveEntityCollision` | [g_nav.cpp L809](../../references/OpenJK/codeJK2/game/g_nav.cpp#L809) | - | - | [g_nav.c L846](../../references/OpenJK/codemp/game/g_nav.c#L846) | - | different tokens |
| `NAV_TestBestNode` | [g_nav.cpp L951](../../references/OpenJK/codeJK2/game/g_nav.cpp#L951) | - | - | [g_nav.c L993](../../references/OpenJK/codemp/game/g_nav.c#L993) | - | ambiguous |
| `NAV_TestBypass` | [g_nav.cpp L540](../../references/OpenJK/codeJK2/game/g_nav.cpp#L540) | - | - | [g_nav.c L577](../../references/OpenJK/codemp/game/g_nav.c#L577) | - | different tokens |
| `NAV_TrueCollision` | [g_nav.cpp L700](../../references/OpenJK/codeJK2/game/g_nav.cpp#L700) | - | - | [g_nav.c L737](../../references/OpenJK/codemp/game/g_nav.c#L737) | - | different tokens |
| `NPC_AttackDebounceForWeapon` | [NPC_combat.cpp L1196](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L1196) | - | [NPC_combat.cpp L1424](../../references/OpenJK/code/game/NPC_combat.cpp#L1424) | [NPC_combat.c L1258](../../references/OpenJK/codemp/game/NPC_combat.c#L1258) | - | different tokens |
| `NPC_BSEmplaced` | [NPC_behavior.cpp L1656](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1656) | - | [NPC_behavior.cpp L2002](../../references/OpenJK/code/game/NPC_behavior.cpp#L2002) | [NPC_behavior.c L1671](../../references/OpenJK/codemp/game/NPC_behavior.c#L1671) | - | different tokens |
| `NPC_BSFollowLeader` | [NPC_behavior.cpp L543](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L543) | - | [NPC_behavior.cpp L748](../../references/OpenJK/code/game/NPC_behavior.cpp#L748) | [NPC_behavior.c L542](../../references/OpenJK/codemp/game/NPC_behavior.c#L542) | - | different tokens |
| `NPC_BSGM_Attack` | [AI_GalakMech.cpp L595](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp#L595) | - | - | [NPC_AI_GalakMech.c L614](../../references/OpenJK/codemp/game/NPC_AI_GalakMech.c#L614) | - | different tokens |
| `NPC_BSGrenadier_Attack` | [AI_Grenadier.cpp L479](../../references/OpenJK/codeJK2/game/AI_Grenadier.cpp#L479) | - | [AI_Grenadier.cpp L478](../../references/OpenJK/code/game/AI_Grenadier.cpp#L478) | [NPC_AI_Grenadier.c L480](../../references/OpenJK/codemp/game/NPC_AI_Grenadier.c#L480) | - | different tokens |
| `NPC_BSJedi_Default` | [AI_Jedi.cpp L5231](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L5231) | - | [AI_Jedi.cpp L7602](../../references/OpenJK/code/game/AI_Jedi.cpp#L7602) | [NPC_AI_Jedi.c L6267](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L6267) | - | different tokens |
| `NPC_BSJedi_FollowLeader` | [AI_Jedi.cpp L4872](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4872) | - | [AI_Jedi.cpp L6467](../../references/OpenJK/code/game/AI_Jedi.cpp#L6467) | [NPC_AI_Jedi.c L5727](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5727) | - | different tokens |
| `NPC_BSPointShoot` | [AI_Default.cpp L525](../../references/OpenJK/codeJK2/game/AI_Default.cpp#L525) | - | [AI_Default.cpp L521](../../references/OpenJK/code/game/AI_Default.cpp#L521) | [NPC_AI_Default.c L515](../../references/OpenJK/codemp/game/NPC_AI_Default.c#L515) | - | different tokens |
| `NPC_BSST_Attack` | [AI_Stormtrooper.cpp L2399](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L2399) | - | [AI_Stormtrooper.cpp L2258](../../references/OpenJK/code/game/AI_Stormtrooper.cpp#L2258) | [NPC_AI_Stormtrooper.c L2445](../../references/OpenJK/codemp/game/NPC_AI_Stormtrooper.c#L2445) | - | different tokens |
| `NPC_BSStandAndShoot` | [AI_Default.cpp L326](../../references/OpenJK/codeJK2/game/AI_Default.cpp#L326) | - | [AI_Default.cpp L323](../../references/OpenJK/code/game/AI_Default.cpp#L323) | [NPC_AI_Default.c L316](../../references/OpenJK/codemp/game/NPC_AI_Default.c#L316) | - | different tokens |
| `NPC_ChangeWeapon` | [NPC_combat.cpp L817](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L817) | - | [NPC_combat.cpp L1025](../../references/OpenJK/code/game/NPC_combat.cpp#L1025) | [NPC_combat.c L860](../../references/OpenJK/codemp/game/NPC_combat.c#L860) | - | different tokens |
| `NPC_CheckAttacker` | [NPC_reactions.cpp L69](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L69) | - | [NPC_reactions.cpp L67](../../references/OpenJK/code/game/NPC_reactions.cpp#L67) | [NPC_reactions.c L62](../../references/OpenJK/codemp/game/NPC_reactions.c#L62) | - | different tokens |
| `NPC_CheckEnemyStealth` | [AI_Stormtrooper.cpp L501](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L501) | - | [AI_Stormtrooper.cpp L514](../../references/OpenJK/code/game/AI_Stormtrooper.cpp#L514) | [NPC_AI_Stormtrooper.c L517](../../references/OpenJK/codemp/game/NPC_AI_Stormtrooper.c#L517) | - | different tokens |
| `NPC_CheckSurrender` | [NPC_behavior.cpp L1357](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1357) | - | [NPC_behavior.cpp L1573](../../references/OpenJK/code/game/NPC_behavior.cpp#L1573) | [NPC_behavior.c L1363](../../references/OpenJK/codemp/game/NPC_behavior.c#L1363) | - | different tokens |
| `NPC_ChoosePainAnimation` | [NPC_reactions.cpp L219](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L219) | - | [NPC_reactions.cpp L217](../../references/OpenJK/code/game/NPC_reactions.cpp#L217) | [NPC_reactions.c L221](../../references/OpenJK/codemp/game/NPC_reactions.c#L221) | - | different tokens |
| `NPC_EnemyTooFar` | [NPC_combat.cpp L1324](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L1324) | - | [NPC_combat.cpp L1527](../../references/OpenJK/code/game/NPC_combat.cpp#L1527) | [NPC_combat.c L1427](../../references/OpenJK/codemp/game/NPC_combat.c#L1427) | - | different tokens |
| `NPC_ExecuteBState` | [NPC.cpp L1775](../../references/OpenJK/codeJK2/game/NPC.cpp#L1775) | - | [NPC.cpp L2161](../../references/OpenJK/code/game/NPC.cpp#L2161) | [NPC.c L1517](../../references/OpenJK/codemp/game/NPC.c#L1517) | - | different tokens |
| `NPC_InitAI` | [NPC.cpp L2130](../../references/OpenJK/codeJK2/game/NPC.cpp#L2130) | - | [NPC.cpp L2535](../../references/OpenJK/code/game/NPC.cpp#L2535) | [NPC.c L1921](../../references/OpenJK/codemp/game/NPC.c#L1921) | - | different tokens |
| `NPC_Jedi_Pain` | [AI_Jedi.cpp L4498](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4498) | - | [AI_Jedi.cpp L6024](../../references/OpenJK/code/game/AI_Jedi.cpp#L6024) | [NPC_AI_Jedi.c L5326](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5326) | - | different tokens |
| `NPC_Jedi_PlayConfusionSound` | [AI_Jedi.cpp L163](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L163) | - | [AI_Jedi.cpp L199](../../references/OpenJK/code/game/AI_Jedi.cpp#L199) | [NPC_AI_Jedi.c L168](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L168) | - | different tokens |
| `NPC_Jedi_RateNewEnemy` | [AI_Jedi.cpp L296](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L296) | - | [AI_Jedi.cpp L689](../../references/OpenJK/code/game/AI_Jedi.cpp#L689) | [NPC_AI_Jedi.c L919](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L919) | - | different tokens |
| `NPC_MaxDistSquaredForWeapon` | [NPC_combat.cpp L1235](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L1235) | - | [NPC_combat.cpp L1471](../../references/OpenJK/code/game/NPC_combat.cpp#L1471) | [NPC_combat.c L1299](../../references/OpenJK/codemp/game/NPC_combat.c#L1299) | - | different tokens |
| `NPC_MoveDirClear` | [AI_Jedi.cpp L437](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L437) | - | [AI_Jedi.cpp L870](../../references/OpenJK/code/game/AI_Jedi.cpp#L870) | [NPC_AI_Jedi.c L1083](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1083) | - | different tokens |
| `NPC_PainFunc` | [NPC_spawn.cpp L90](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L90) | - | [NPC_spawn.cpp L59](../../references/OpenJK/code/game/NPC_spawn.cpp#L59) | [NPC_spawn.c L116](../../references/OpenJK/codemp/game/NPC_spawn.c#L116) | - | different tokens |
| `NPC_ParseParms` | [NPC_stats.cpp L1061](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L1061) | - | [NPC_stats.cpp L1933](../../references/OpenJK/code/game/NPC_stats.cpp#L1933) | [NPC_stats.c L966](../../references/OpenJK/codemp/game/NPC_stats.c#L966) | - | different tokens |
| `NPC_PrecacheWeapons` | [NPC_stats.cpp L672](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L672) | - | [NPC_stats.cpp L1367](../../references/OpenJK/code/game/NPC_stats.cpp#L1367) | [NPC_stats.c L541](../../references/OpenJK/codemp/game/NPC_stats.c#L541) | - | different tokens |
| `NPC_RemoveBody` | [NPC.cpp L151](../../references/OpenJK/codeJK2/game/NPC.cpp#L151) | - | [NPC.cpp L205](../../references/OpenJK/code/game/NPC.cpp#L205) | [NPC.c L130](../../references/OpenJK/codemp/game/NPC.c#L130) | - | different tokens |
| `NPC_RunBehavior` | [NPC.cpp L1622](../../references/OpenJK/codeJK2/game/NPC.cpp#L1622) | - | [NPC.cpp L1856](../../references/OpenJK/code/game/NPC.cpp#L1856) | [NPC.c L1322](../../references/OpenJK/codemp/game/NPC.c#L1322) | - | different tokens |
| `NPC_SetMiscDefaultData` | [NPC_spawn.cpp L191](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L191) | - | [NPC_spawn.cpp L243](../../references/OpenJK/code/game/NPC_spawn.cpp#L243) | [NPC_spawn.c L228](../../references/OpenJK/codemp/game/NPC_spawn.c#L228) | - | different tokens |
| `NPC_SetWeapons` | [NPC_spawn.cpp L624](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L624) | - | [NPC_spawn.cpp L922](../../references/OpenJK/code/game/NPC_spawn.cpp#L922) | [NPC_spawn.c L759](../../references/OpenJK/codemp/game/NPC_spawn.c#L759) | - | different tokens |
| `NPC_ShadowTrooper_Precache` | [AI_Jedi.cpp L105](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L105) | - | [AI_Jedi.cpp L116](../../references/OpenJK/code/game/AI_Jedi.cpp#L116) | [NPC_AI_Jedi.c L108](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L108) | - | different tokens |
| `NPC_Spawn_f` | [NPC_spawn.cpp L2792](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2792) | - | [NPC_spawn.cpp L4084](../../references/OpenJK/code/game/NPC_spawn.cpp#L4084) | [NPC_spawn.c L4101](../../references/OpenJK/codemp/game/NPC_spawn.c#L4101) | - | different tokens |
| `NPC_Surrender` | [NPC_behavior.cpp L1333](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1333) | - | [NPC_behavior.cpp L1504](../../references/OpenJK/code/game/NPC_behavior.cpp#L1504) | [NPC_behavior.c L1339](../../references/OpenJK/codemp/game/NPC_behavior.c#L1339) | - | different tokens |
| `NPC_Think` | [NPC.cpp L1993](../../references/OpenJK/codeJK2/game/NPC.cpp#L1993) | - | [NPC.cpp L2365](../../references/OpenJK/code/game/NPC.cpp#L2365) | [NPC.c L1766](../../references/OpenJK/codemp/game/NPC.c#L1766) | - | different tokens |
| `NPC_UpdateAngles` | [NPC_utils.cpp L209](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L209) | - | [NPC_utils.cpp L210](../../references/OpenJK/code/game/NPC_utils.cpp#L210) | [NPC_utils.c L204](../../references/OpenJK/codemp/game/NPC_utils.c#L204) | - | different tokens |
| `NPC_Use` | [NPC_reactions.cpp L976](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L976) | - | [NPC_reactions.cpp L1061](../../references/OpenJK/code/game/NPC_reactions.cpp#L1061) | [NPC_reactions.c L1026](../../references/OpenJK/codemp/game/NPC_reactions.c#L1026) | - | different tokens |
| `NPC_WeaponsForTeam` | [NPC_spawn.cpp L401](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L401) | - | [NPC_spawn.cpp L696](../../references/OpenJK/code/game/NPC_spawn.cpp#L696) | [NPC_spawn.c L525](../../references/OpenJK/codemp/game/NPC_spawn.c#L525) | - | different tokens |
| `PM_AdjustAngleForWallRun` | [bg_pangles.cpp L111](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L111) | [bg_pmove.c L528](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L528) | [bg_pangles.cpp L468](../../references/OpenJK/code/game/bg_pangles.cpp#L468) | [bg_pmove.c L1325](../../references/OpenJK/codemp/game/bg_pmove.c#L1325) | - | different tokens |
| `PM_AdjustAnglesForBackAttack` | [bg_pangles.cpp L302](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L302) | - | [bg_pangles.cpp L677](../../references/OpenJK/code/game/bg_pangles.cpp#L677) | - | - | different tokens |
| `PM_AdjustAnglesForSaberLock` | [bg_pangles.cpp L342](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L342) | - | [bg_pangles.cpp L717](../../references/OpenJK/code/game/bg_pangles.cpp#L717) | - | - | same tokens |
| `PM_AdjustAnglesForSpinningFlip` | [bg_pangles.cpp L215](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L215) | - | [bg_pangles.cpp L590](../../references/OpenJK/code/game/bg_pangles.cpp#L590) | - | - | different tokens |
| `PM_AdjustAttackStates` | [bg_pmove.cpp L8543](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L8543) | [bg_pmove.c L3820](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L3820) | [bg_pmove.cpp L14408](../../references/OpenJK/code/game/bg_pmove.cpp#L14408) | [bg_pmove.c L8045](../../references/OpenJK/codemp/game/bg_pmove.c#L8045) | - | different tokens |
| `PM_AdjustStandAnimForSlope` | [bg_pmove.cpp L4512](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4512) | - | [bg_pmove.cpp L7443](../../references/OpenJK/code/game/bg_pmove.cpp#L7443) | [bg_pmove.c L4798](../../references/OpenJK/codemp/game/bg_pmove.c#L4798) | - | different tokens |
| `PM_AirMove` | [bg_pmove.cpp L1735](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1735) | [bg_pmove.c L1480](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1480) | [bg_pmove.cpp L2867](../../references/OpenJK/code/game/bg_pmove.cpp#L2867) | [bg_pmove.c L3037](../../references/OpenJK/codemp/game/bg_pmove.c#L3037) | - | ambiguous |
| `PM_AnimLevelForSaberAnim` | [bg_panimate.cpp L427](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L427) | - | [bg_panimate.cpp L517](../../references/OpenJK/code/game/bg_panimate.cpp#L517) | - | - | different tokens |
| `PM_AttackForEnemyPos` | [bg_panimate.cpp L1137](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1137) | - | [bg_panimate.cpp L2286](../../references/OpenJK/code/game/bg_panimate.cpp#L2286) | - | - | different tokens |
| `PM_AttackMoveForQuad` | [bg_panimate.cpp L866](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L866) | [bg_saber.c L321](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L321) | [bg_panimate.cpp L1821](../../references/OpenJK/code/game/bg_panimate.cpp#L1821) | [bg_saber.c L395](../../references/OpenJK/codemp/game/bg_saber.c#L395) | - | same tokens |
| `PM_BeginWeaponChange` | [bg_pmove.cpp L5508](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5508) | [bg_pmove.c L2729](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2729) | [bg_pmove.cpp L8881](../../references/OpenJK/code/game/bg_pmove.cpp#L8881) | [bg_pmove.c L5798](../../references/OpenJK/codemp/game/bg_pmove.c#L5798) | - | different tokens |
| `PM_BrokenParryForAttack` | [bg_panimate.cpp L739](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L739) | - | [bg_panimate.cpp L1694](../../references/OpenJK/code/game/bg_panimate.cpp#L1694) | - | - | same tokens |
| `PM_BrokenParryForParry` | [bg_panimate.cpp L774](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L774) | [bg_saber.c L830](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L830) | [bg_panimate.cpp L1729](../../references/OpenJK/code/game/bg_panimate.cpp#L1729) | [bg_saber.c L1537](../../references/OpenJK/codemp/game/bg_saber.c#L1537) | - | different tokens |
| `PM_CheckDuck` | [bg_pmove.cpp L3443](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3443) | [bg_pmove.c L2387](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2387) | [bg_pmove.cpp L5684](../../references/OpenJK/code/game/bg_pmove.cpp#L5684) | [bg_pmove.c L4410](../../references/OpenJK/codemp/game/bg_pmove.c#L4410) | - | different tokens |
| `PM_CheckEnemyInBack` | [bg_panimate.cpp L1055](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1055) | - | [bg_panimate.cpp L2073](../../references/OpenJK/code/game/bg_panimate.cpp#L2073) | - | - | different tokens |
| `PM_CheckForceUseButton` | [bg_pmove.cpp L8393](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L8393) | - | [bg_pmove.cpp L14216](../../references/OpenJK/code/game/bg_pmove.cpp#L14216) | - | - | different tokens |
| `PM_CheckJump` | [bg_pmove.cpp L600](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L600) | [bg_pmove.c L630](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L630) | [bg_pmove.cpp L1062](../../references/OpenJK/code/game/bg_pmove.cpp#L1062) | [bg_pmove.c L1757](../../references/OpenJK/codemp/game/bg_pmove.c#L1757) | - | different tokens |
| `PM_CrashLand` | [bg_pmove.cpp L2514](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2514) | [bg_pmove.c L1896](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1896) | [bg_pmove.cpp L3967](../../references/OpenJK/code/game/bg_pmove.cpp#L3967) | [bg_pmove.c L3701](../../references/OpenJK/codemp/game/bg_pmove.c#L3701) | - | different tokens |
| `PM_CrouchGetup` | [bg_pmove.cpp L3754](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3754) | - | [bg_pmove.cpp L6160](../../references/OpenJK/code/game/bg_pmove.cpp#L6160) | - | - | different tokens |
| `PM_DamageForDelta` | [bg_pmove.cpp L2175](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2175) | - | [bg_pmove.cpp L3464](../../references/OpenJK/code/game/bg_pmove.cpp#L3464) | - | - | different tokens |
| `PM_FinishWeaponChange` | [bg_pmove.cpp L5596](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5596) | [bg_pmove.c L2761](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2761) | [bg_pmove.cpp L8963](../../references/OpenJK/code/game/bg_pmove.cpp#L8963) | [bg_pmove.c L5833](../../references/OpenJK/codemp/game/bg_pmove.c#L5833) | - | different tokens |
| `PM_Footsteps` | [bg_pmove.cpp L4862](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4862) | [bg_pmove.c L2530](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2530) | [bg_pmove.cpp L7931](../../references/OpenJK/code/game/bg_pmove.cpp#L7931) | [bg_pmove.c L5179](../../references/OpenJK/codemp/game/bg_pmove.c#L5179) | - | ambiguous |
| `PM_ForceJumpAnimForJumpAnim` | [bg_pmove.cpp L2810](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2810) | - | [bg_pmove.cpp L4467](../../references/OpenJK/code/game/bg_pmove.cpp#L4467) | - | - | same tokens |
| `PM_ForceJumpingUp` | [bg_pmove.cpp L489](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L489) | [bg_pmove.c L437](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L437) | [bg_pmove.cpp L953](../../references/OpenJK/code/game/bg_pmove.cpp#L953) | [bg_pmove.c L1235](../../references/OpenJK/codemp/game/bg_pmove.c#L1235) | - | different tokens |
| `PM_GetLandingAnim` | [bg_pmove.cpp L2293](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2293) | - | [bg_pmove.cpp L3588](../../references/OpenJK/code/game/bg_pmove.cpp#L3588) | - | - | different tokens |
| `PM_GetTurnAnim` | [bg_panimate.cpp L3700](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L3700) | - | [bg_panimate.cpp L6422](../../references/OpenJK/code/game/bg_panimate.cpp#L6422) | - | - | different tokens |
| `PM_GettingUpFromKnockDown` | [bg_pmove.cpp L3785](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3785) | - | [bg_pmove.cpp L6379](../../references/OpenJK/code/game/bg_pmove.cpp#L6379) | - | - | different tokens |
| `PM_GroundTraceMissed` | [bg_pmove.cpp L2860](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2860) | [bg_pmove.c L2168](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2168) | [bg_pmove.cpp L4778](../../references/OpenJK/code/game/bg_pmove.cpp#L4778) | [bg_pmove.c L4021](../../references/OpenJK/codemp/game/bg_pmove.c#L4021) | - | different tokens |
| `PM_InAnimForSaberMove` | [bg_panimate.cpp L514](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L514) | - | [bg_panimate.cpp L1067](../../references/OpenJK/code/game/bg_panimate.cpp#L1067) | - | - | different tokens |
| `PM_InDeathAnim` | [bg_panimate.cpp L3960](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L3960) | - | [bg_panimate.cpp L6663](../../references/OpenJK/code/game/bg_panimate.cpp#L6663) | - | - | different tokens |
| `PM_InKnockDown` | [bg_pmove.cpp L3699](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3699) | [bg_panimate.c L324](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L324) | [bg_pmove.cpp L6014](../../references/OpenJK/code/game/bg_pmove.cpp#L6014) | [bg_panimate.c L1235](../../references/OpenJK/codemp/game/bg_panimate.c#L1235) | - | different tokens |
| `PM_InKnockDownOnGround` | [bg_pmove.cpp L3716](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3716) | - | [bg_pmove.cpp L6089](../../references/OpenJK/code/game/bg_pmove.cpp#L6089) | - | - | different tokens |
| `PM_InSaberAnim` | [bg_pmove.cpp L3645](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3645) | [bg_panimate.c L315](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L315) | [bg_pmove.cpp L5916](../../references/OpenJK/code/game/bg_pmove.cpp#L5916) | [bg_panimate.c L1226](../../references/OpenJK/codemp/game/bg_panimate.c#L1226) | - | different tokens |
| `PM_InSpecialJump` | [bg_pmove.cpp L455](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L455) | - | [bg_pmove.cpp L892](../../references/OpenJK/code/game/bg_pmove.cpp#L892) | - | - | different tokens |
| `PM_JumpForDir` | [bg_pmove.cpp L543](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L543) | [bg_pmove.c L479](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L479) | [bg_pmove.cpp L1007](../../references/OpenJK/code/game/bg_pmove.cpp#L1007) | [bg_pmove.c L1277](../../references/OpenJK/codemp/game/bg_pmove.c#L1277) | - | different tokens |
| `PM_KnockawayForParry` | [bg_panimate.cpp L810](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L810) | - | [bg_panimate.cpp L1765](../../references/OpenJK/code/game/bg_panimate.cpp#L1765) | - | - | same tokens |
| `PM_NPCSaberAttackFromQuad` | [bg_pmove.cpp L5930](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5930) | - | [bg_pmove.cpp L9707](../../references/OpenJK/code/game/bg_pmove.cpp#L9707) | - | - | different tokens |
| `PM_PickBackStab` | [bg_panimate.cpp L1094](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1094) | - | [bg_panimate.cpp L2117](../../references/OpenJK/code/game/bg_panimate.cpp#L2117) | - | - | different tokens |
| `PM_PowerLevelForSaberAnim` | [bg_panimate.cpp L452](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L452) | - | [bg_panimate.cpp L550](../../references/OpenJK/code/game/bg_panimate.cpp#L550) | - | - | different tokens |
| `PM_SaberAnimTransitionAnim` | [bg_panimate.cpp L1679](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1679) | [bg_saber.c L351](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L351) | - | [bg_saber.c L427](../../references/OpenJK/codemp/game/bg_saber.c#L427) | - | different tokens |
| `PM_SaberAttackChainAngle` | [bg_panimate.cpp L980](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L980) | - | [bg_panimate.cpp L1935](../../references/OpenJK/code/game/bg_panimate.cpp#L1935) | [bg_saber.c L738](../../references/OpenJK/codemp/game/bg_saber.c#L738) | - | same tokens |
| `PM_SaberAttackForMovement` | [bg_panimate.cpp L1408](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1408) | [bg_saber.c L1022](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L1022) | [bg_panimate.cpp L3423](../../references/OpenJK/code/game/bg_panimate.cpp#L3423) | [bg_saber.c L2182](../../references/OpenJK/codemp/game/bg_saber.c#L2182) | - | different tokens |
| `PM_SaberBounceForAttack` | [bg_panimate.cpp L836](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L836) | - | [bg_panimate.cpp L1791](../../references/OpenJK/code/game/bg_panimate.cpp#L1791) | [bg_panimate.c L1105](../../references/OpenJK/codemp/game/bg_panimate.c#L1105) | - | same tokens |
| `PM_SaberFlipOverAttackMove` | [bg_panimate.cpp L1355](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1355) | [bg_saber.c L887](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L887) | [bg_panimate.cpp L2845](../../references/OpenJK/code/game/bg_panimate.cpp#L2845) | [bg_saber.c L1597](../../references/OpenJK/codemp/game/bg_saber.c#L1597) | - | different tokens |
| `PM_SaberInAttack` | [bg_panimate.cpp L606](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L606) | - | [bg_panimate.cpp L1298](../../references/OpenJK/code/game/bg_panimate.cpp#L1298) | - | - | different tokens |
| `PM_SaberInBounce` | [bg_panimate.cpp L666](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L666) | [bg_saber.c L529](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L529) | [bg_panimate.cpp L1402](../../references/OpenJK/code/game/bg_panimate.cpp#L1402) | [bg_saber.c L703](../../references/OpenJK/codemp/game/bg_saber.c#L703) | - | same tokens |
| `PM_SaberInBrokenParry` | [bg_panimate.cpp L678](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L678) | [bg_saber.c L820](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L820) | [bg_panimate.cpp L1414](../../references/OpenJK/code/game/bg_panimate.cpp#L1414) | [bg_saber.c L1523](../../references/OpenJK/codemp/game/bg_saber.c#L1523) | - | different tokens |
| `PM_SaberInDeflect` | [bg_panimate.cpp L690](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L690) | - | [bg_panimate.cpp L1426](../../references/OpenJK/code/game/bg_panimate.cpp#L1426) | [bg_panimate.c L1167](../../references/OpenJK/codemp/game/bg_panimate.c#L1167) | - | same tokens |
| `PM_SaberInIdle` | [bg_panimate.cpp L574](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L574) | - | [bg_panimate.cpp L1200](../../references/OpenJK/code/game/bg_panimate.cpp#L1200) | - | - | same tokens |
| `PM_SaberInKnockaway` | [bg_panimate.cpp L706](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L706) | - | [bg_panimate.cpp L1442](../../references/OpenJK/code/game/bg_panimate.cpp#L1442) | [bg_panimate.c L1185](../../references/OpenJK/codemp/game/bg_panimate.c#L1185) | - | same tokens |
| `PM_SaberInParry` | [bg_panimate.cpp L698](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L698) | [bg_panimate.c L288](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L288) | [bg_panimate.cpp L1434](../../references/OpenJK/code/game/bg_panimate.cpp#L1434) | [bg_panimate.c L1176](../../references/OpenJK/codemp/game/bg_panimate.c#L1176) | - | same tokens |
| `PM_SaberInReflect` | [bg_panimate.cpp L714](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L714) | [bg_panimate.c L297](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L297) | [bg_panimate.cpp L1450](../../references/OpenJK/code/game/bg_panimate.cpp#L1450) | [bg_panimate.c L1194](../../references/OpenJK/codemp/game/bg_panimate.c#L1194) | - | same tokens |
| `PM_SaberInReturn` | [bg_panimate.cpp L642](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L642) | - | [bg_panimate.cpp L1378](../../references/OpenJK/code/game/bg_panimate.cpp#L1378) | [bg_panimate.c L1212](../../references/OpenJK/codemp/game/bg_panimate.c#L1212) | - | different tokens |
| `PM_SaberInSpecial` | [bg_panimate.cpp L723](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L723) | - | [bg_panimate.cpp L1459](../../references/OpenJK/code/game/bg_panimate.cpp#L1459) | - | - | different tokens |
| `PM_SaberInSpecialAttack` | [bg_panimate.cpp L587](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L587) | - | [bg_panimate.cpp L1213](../../references/OpenJK/code/game/bg_panimate.cpp#L1213) | - | - | different tokens |
| `PM_SaberInStart` | [bg_panimate.cpp L634](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L634) | [bg_panimate.c L306](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L306) | [bg_panimate.cpp L1370](../../references/OpenJK/code/game/bg_panimate.cpp#L1370) | [bg_panimate.c L1203](../../references/OpenJK/codemp/game/bg_panimate.c#L1203) | - | same tokens |
| `PM_SaberInTransition` | [bg_panimate.cpp L626](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L626) | [bg_saber.c L542](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L542) | [bg_panimate.cpp L1362](../../references/OpenJK/code/game/bg_panimate.cpp#L1362) | [bg_panimate.c L1622](../../references/OpenJK/codemp/game/bg_panimate.c#L1622) | - | same tokens |
| `PM_SaberInTransitionAny` | [bg_panimate.cpp L650](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L650) | - | [bg_panimate.cpp L1386](../../references/OpenJK/code/game/bg_panimate.cpp#L1386) | - | - | same tokens |
| `PM_SaberJumpAttackMove` | [bg_panimate.cpp L1335](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1335) | [bg_saber.c L988](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L988) | - | [bg_saber.c L1888](../../references/OpenJK/codemp/game/bg_saber.c#L1888) | - | different tokens |
| `PM_SaberKataDone` | [bg_panimate.cpp L989](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L989) | [bg_saber.c L551](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L551) | [bg_panimate.cpp L1944](../../references/OpenJK/code/game/bg_panimate.cpp#L1944) | [bg_saber.c L747](../../references/OpenJK/codemp/game/bg_saber.c#L747) | - | different tokens |
| `PM_SaberLockAnim` | [bg_pmove.cpp L3604](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3604) | - | [bg_pmove.cpp L5861](../../references/OpenJK/code/game/bg_pmove.cpp#L5861) | - | - | same tokens |
| `PM_SaberLockBreak` | [bg_pmove.cpp L6307](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6307) | [bg_saber.c L566](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L566) | [bg_pmove.cpp L10204](../../references/OpenJK/code/game/bg_pmove.cpp#L10204) | [bg_saber.c L1183](../../references/OpenJK/codemp/game/bg_saber.c#L1183) | - | different tokens |
| `PM_SaberLockLoseAnim` | [bg_pmove.cpp L6199](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6199) | - | [bg_pmove.cpp L10004](../../references/OpenJK/code/game/bg_pmove.cpp#L10004) | [bg_saber.c L949](../../references/OpenJK/codemp/game/bg_saber.c#L949) | - | different tokens |
| `PM_SaberLockWinAnim` | [bg_pmove.cpp L6133](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6133) | - | [bg_pmove.cpp L9912](../../references/OpenJK/code/game/bg_pmove.cpp#L9912) | [bg_saber.c L846](../../references/OpenJK/codemp/game/bg_saber.c#L846) | - | different tokens |
| `PM_SaberLocked` | [bg_pmove.cpp L6426](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6426) | [bg_saber.c L699](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L699) | [bg_pmove.cpp L10500](../../references/OpenJK/code/game/bg_pmove.cpp#L10500) | [bg_saber.c L1343](../../references/OpenJK/codemp/game/bg_saber.c#L1343) | - | ambiguous |
| `PM_SaberLungeAttackMove` | [bg_panimate.cpp L1320](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1320) | [bg_saber.c L973](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L973) | [bg_panimate.cpp L2484](../../references/OpenJK/code/game/bg_panimate.cpp#L2484) | [bg_saber.c L1776](../../references/OpenJK/codemp/game/bg_saber.c#L1776) | - | different tokens |
| `PM_SaberMoveQuadrantForMovement` | [bg_pmove.cpp L6059](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6059) | [bg_saber.c L478](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L478) | [bg_pmove.cpp L9838](../../references/OpenJK/code/game/bg_pmove.cpp#L9838) | [bg_saber.c L653](../../references/OpenJK/codemp/game/bg_saber.c#L653) | - | same tokens |
| `PM_SaberStartTransAnim` | [bg_panimate.cpp L2112](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2112) | - | [bg_panimate.cpp L4450](../../references/OpenJK/code/game/bg_panimate.cpp#L4450) | - | - | different tokens |
| `PM_SetAnimFinal` | [bg_panimate.cpp L2221](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2221) | [bg_panimate.c L829](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L829) | [bg_panimate.cpp L4622](../../references/OpenJK/code/game/bg_panimate.cpp#L4622) | [bg_panimate.c L2882](../../references/OpenJK/codemp/game/bg_panimate.c#L2882) | - | different tokens |
| `PM_SetAnimFrame` | [bg_pmove.cpp L6109](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6109) | [bg_saber.c L561](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L561) | [bg_pmove.cpp L9888](../../references/OpenJK/code/game/bg_pmove.cpp#L9888) | [bg_saber.c L841](../../references/OpenJK/codemp/game/bg_saber.c#L841) | - | different tokens |
| `PM_SetSaberMove` | [bg_pmove.cpp L5716](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5716) | [bg_saber.c L1706](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L1706) | [bg_pmove.cpp L9170](../../references/OpenJK/code/game/bg_pmove.cpp#L9170) | [bg_saber.c L3741](../../references/OpenJK/codemp/game/bg_saber.c#L3741) | - | different tokens |
| `PM_SetSpecialMoveValues` | [bg_pmove.cpp L8502](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L8502) | - | [bg_pmove.cpp L14363](../../references/OpenJK/code/game/bg_pmove.cpp#L14363) | [bg_pmove.c L459](../../references/OpenJK/codemp/game/bg_pmove.c#L459) | - | different tokens |
| `PM_SpinningAnim` | [bg_pmove.cpp L4251](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4251) | [bg_panimate.c L439](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L439) | [bg_pmove.cpp L7130](../../references/OpenJK/code/game/bg_pmove.cpp#L7130) | [bg_panimate.c L1357](../../references/OpenJK/codemp/game/bg_panimate.c#L1357) | - | different tokens |
| `PM_SpinningSaberAnim` | [bg_pmove.cpp L4184](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4184) | - | [bg_pmove.cpp L7022](../../references/OpenJK/code/game/bg_pmove.cpp#L7022) | - | - | different tokens |
| `PM_TorsoAnimLightsaber` | [bg_panimate.cpp L2767](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2767) | - | [bg_panimate.cpp L5160](../../references/OpenJK/code/game/bg_panimate.cpp#L5160) | - | - | different tokens |
| `PM_TorsoAnimation` | [bg_panimate.cpp L3015](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L3015) | - | [bg_panimate.cpp L5516](../../references/OpenJK/code/game/bg_panimate.cpp#L5516) | - | - | different tokens |
| `PM_TryRoll` | [bg_pmove.cpp L2370](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2370) | [bg_pmove.c L1820](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1820) | [bg_pmove.cpp L3782](../../references/OpenJK/code/game/bg_pmove.cpp#L3782) | [bg_pmove.c L3567](../../references/OpenJK/codemp/game/bg_pmove.c#L3567) | - | different tokens |
| `PM_TurnAnimForLegsAnim` | [bg_panimate.cpp L3772](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L3772) | - | [bg_panimate.cpp L6482](../../references/OpenJK/code/game/bg_panimate.cpp#L6482) | - | - | different tokens |
| `PM_VelocityForBlockedMove` | [bg_panimate.cpp L393](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L393) | - | [bg_panimate.cpp L483](../../references/OpenJK/code/game/bg_panimate.cpp#L483) | - | - | same tokens |
| `PM_VelocityForSaberMove` | [bg_panimate.cpp L320](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L320) | - | [bg_panimate.cpp L410](../../references/OpenJK/code/game/bg_panimate.cpp#L410) | - | - | same tokens |
| `PM_WaterMove` | [bg_pmove.cpp L1477](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1477) | [bg_pmove.c L1366](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1366) | [bg_pmove.cpp L2552](../../references/OpenJK/code/game/bg_pmove.cpp#L2552) | [bg_pmove.c L2821](../../references/OpenJK/codemp/game/bg_pmove.c#L2821) | - | different tokens |
| `PM_Weapon` | [bg_pmove.cpp L7956](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L7956) | [bg_pmove.c L3149](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L3149) | [bg_pmove.cpp L13327](../../references/OpenJK/code/game/bg_pmove.cpp#L13327) | [bg_pmove.c L6660](../../references/OpenJK/codemp/game/bg_pmove.c#L6660) | - | ambiguous |
| `PM_WeaponLightsaber` | [bg_pmove.cpp L6704](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6704) | [bg_saber.c L1143](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L1143) | [bg_pmove.cpp L11916](../../references/OpenJK/code/game/bg_pmove.cpp#L11916) | [bg_saber.c L2777](../../references/OpenJK/codemp/game/bg_saber.c#L2777) | - | different tokens |
| `Pickup_Weapon` | [g_items.cpp L252](../../references/OpenJK/codeJK2/game/g_items.cpp#L252) | [g_items.c L1219](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_items.c#L1219) | [g_items.cpp L449](../../references/OpenJK/code/game/g_items.cpp#L449) | [g_items.c L2215](../../references/OpenJK/codemp/game/g_items.c#L2215) | - | different tokens |
| `PlayerPain` | [g_combat.cpp L4213](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4213) | - | [g_combat.cpp L4727](../../references/OpenJK/code/game/g_combat.cpp#L4727) | - | - | different tokens |
| `PlayerStateToEntityState` | [bg_misc.cpp L557](../../references/OpenJK/codeJK2/game/bg_misc.cpp#L557) | - | [bg_misc.cpp L613](../../references/OpenJK/code/game/bg_misc.cpp#L613) | - | - | different tokens |
| `Player_RestoreFromPrevLevel` | [g_client.cpp L689](../../references/OpenJK/codeJK2/game/g_client.cpp#L689) | - | [g_client.cpp L682](../../references/OpenJK/code/game/g_client.cpp#L682) | - | - | different tokens |
| `Q3_GetFloat` | [Q3_Interface.cpp L7896](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L7896) | - | - | [g_ICARUScb.c L1207](../../references/OpenJK/codemp/game/g_ICARUScb.c#L1207), [Q3_Interface.cpp L916](../../references/OpenJK/codemp/icarus/Q3_Interface.cpp#L916) | - | ambiguous |
| `Q3_RemoveEnt` | [Q3_Interface.cpp L7730](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L7730) | - | [Q3_Interface.cpp L6751](../../references/OpenJK/code/game/Q3_Interface.cpp#L6751) | [g_ICARUScb.c L1080](../../references/OpenJK/codemp/game/g_ICARUScb.c#L1080) | - | different tokens |
| `Q3_Set` | [Q3_Interface.cpp L6529](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L6529) | - | - | [g_ICARUScb.c L5873](../../references/OpenJK/codemp/game/g_ICARUScb.c#L5873), [Q3_Interface.cpp L406](../../references/OpenJK/codemp/icarus/Q3_Interface.cpp#L406) | - | ambiguous |
| `Q3_SetDismemberable` | [Q3_Interface.cpp L5317](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L5317) | - | [Q3_Interface.cpp L5399](../../references/OpenJK/code/game/Q3_Interface.cpp#L5399) | [g_ICARUScb.c L4949](../../references/OpenJK/codemp/game/g_ICARUScb.c#L4949) | - | different tokens |
| `Q3_SetSaberActive` | [Q3_Interface.cpp L6258](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L6258) | - | [Q3_Interface.cpp L6393](../../references/OpenJK/code/game/Q3_Interface.cpp#L6393) | [g_ICARUScb.c L5721](../../references/OpenJK/codemp/game/g_ICARUScb.c#L5721) | - | different tokens |
| `Q3_SetWeapon` | [Q3_Interface.cpp L3311](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L3311) | - | [Q3_Interface.cpp L3277](../../references/OpenJK/code/game/Q3_Interface.cpp#L3277) | [g_ICARUScb.c L3352](../../references/OpenJK/codemp/game/g_ICARUScb.c#L3352) | - | different tokens |
| `Remote_Fire` | [AI_Remote.cpp L253](../../references/OpenJK/codeJK2/game/AI_Remote.cpp#L253) | - | [AI_Remote.cpp L254](../../references/OpenJK/code/game/AI_Remote.cpp#L254) | [NPC_AI_Remote.c L251](../../references/OpenJK/codemp/game/NPC_AI_Remote.c#L251) | - | different tokens |
| `SP_NPC_Desann` | [NPC_spawn.cpp L1850](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1850) | - | [NPC_spawn.cpp L2361](../../references/OpenJK/code/game/NPC_spawn.cpp#L2361) | [NPC_spawn.c L2788](../../references/OpenJK/codemp/game/NPC_spawn.c#L2788) | - | different tokens |
| `SP_NPC_Jedi` | [NPC_spawn.cpp L1901](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1901) | - | [NPC_spawn.cpp L2508](../../references/OpenJK/code/game/NPC_spawn.cpp#L2508) | [NPC_spawn.c L2841](../../references/OpenJK/codemp/game/NPC_spawn.c#L2841) | - | different tokens |
| `SP_NPC_Kyle` | [NPC_spawn.cpp L1722](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1722) | - | [NPC_spawn.cpp L2163](../../references/OpenJK/code/game/NPC_spawn.cpp#L2163) | [NPC_spawn.c L2320](../../references/OpenJK/codemp/game/NPC_spawn.c#L2320) | - | different tokens |
| `SP_NPC_Luke` | [NPC_spawn.cpp L1766](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1766) | - | [NPC_spawn.cpp L2212](../../references/OpenJK/code/game/NPC_spawn.cpp#L2212) | [NPC_spawn.c L2364](../../references/OpenJK/codemp/game/NPC_spawn.c#L2364) | - | different tokens |
| `SP_NPC_Reborn` | [NPC_spawn.cpp L2331](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2331) | - | [NPC_spawn.cpp L3187](../../references/OpenJK/code/game/NPC_spawn.cpp#L3187) | [NPC_spawn.c L3453](../../references/OpenJK/codemp/game/NPC_spawn.c#L3453) | - | different tokens |
| `SP_NPC_ShadowTrooper` | [NPC_spawn.cpp L2368](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2368) | - | [NPC_spawn.cpp L3538](../../references/OpenJK/code/game/NPC_spawn.cpp#L3538) | [NPC_spawn.c L3490](../../references/OpenJK/codemp/game/NPC_spawn.c#L3490) | - | different tokens |
| `SP_NPC_Tavion` | [NPC_spawn.cpp L1796](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1796) | - | [NPC_spawn.cpp L2267](../../references/OpenJK/code/game/NPC_spawn.cpp#L2267) | [NPC_spawn.c L2394](../../references/OpenJK/codemp/game/NPC_spawn.c#L2394) | - | different tokens |
| `SP_func_breakable` | [g_breakable.cpp L382](../../references/OpenJK/codeJK2/game/g_breakable.cpp#L382) | [g_mover.c L1760](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mover.c#L1760) | [g_breakable.cpp L386](../../references/OpenJK/code/game/g_breakable.cpp#L386) | [g_mover.c L2751](../../references/OpenJK/codemp/game/g_mover.c#L2751) | - | different tokens |
| `SP_info_player_deathmatch` | [g_client.cpp L54](../../references/OpenJK/codeJK2/game/g_client.cpp#L54) | [g_client.c L20](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c#L20) | [g_client.cpp L70](../../references/OpenJK/code/game/g_client.cpp#L70) | [g_client.c L110](../../references/OpenJK/codemp/game/g_client.c#L110) | - | different tokens |
| `ST_Commander` | [AI_Stormtrooper.cpp L1715](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1715) | - | [AI_Stormtrooper.cpp L1853](../../references/OpenJK/code/game/AI_Stormtrooper.cpp#L1853) | [NPC_AI_Stormtrooper.c L1760](../../references/OpenJK/codemp/game/NPC_AI_Stormtrooper.c#L1760) | - | different tokens |
| `Seeker_Fire` | [AI_Seeker.cpp L273](../../references/OpenJK/codeJK2/game/AI_Seeker.cpp#L273) | - | [AI_Seeker.cpp L308](../../references/OpenJK/code/game/AI_Seeker.cpp#L308) | [NPC_AI_Seeker.c L312](../../references/OpenJK/codemp/game/NPC_AI_Seeker.c#L312) | - | different tokens |
| `Sentry_Fire` | [AI_Sentry.cpp L130](../../references/OpenJK/codeJK2/game/AI_Sentry.cpp#L130) | - | [AI_Sentry.cpp L130](../../references/OpenJK/code/game/AI_Sentry.cpp#L130) | [NPC_AI_Sentry.c L132](../../references/OpenJK/codemp/game/NPC_AI_Sentry.c#L132) | - | different tokens |
| `Svcmd_SaberAttackCycle_f` | [g_svcmds.cpp L298](../../references/OpenJK/codeJK2/game/g_svcmds.cpp#L298) | - | [g_svcmds.cpp L364](../../references/OpenJK/code/game/g_svcmds.cpp#L364) | - | - | different tokens |
| `Svcmd_SaberColor_f` | [g_svcmds.cpp L193](../../references/OpenJK/codeJK2/game/g_svcmds.cpp#L193) | - | [g_svcmds.cpp L257](../../references/OpenJK/code/game/g_svcmds.cpp#L257) | - | - | different tokens |
| `Svcmd_SetForceAll_f` | [g_svcmds.cpp L383](../../references/OpenJK/codeJK2/game/g_svcmds.cpp#L383) | - | [g_svcmds.cpp L631](../../references/OpenJK/code/game/g_svcmds.cpp#L631) | - | - | different tokens |
| `Svcmd_SetSaberAll_f` | [g_svcmds.cpp L391](../../references/OpenJK/codeJK2/game/g_svcmds.cpp#L391) | - | [g_svcmds.cpp L647](../../references/OpenJK/code/game/g_svcmds.cpp#L647) | - | - | different tokens |
| `TossClientItems` | [g_combat.cpp L114](../../references/OpenJK/codeJK2/game/g_combat.cpp#L114) | [g_combat.c L637](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L637) | [g_combat.cpp L128](../../references/OpenJK/code/game/g_combat.cpp#L128) | [g_combat.c L587](../../references/OpenJK/codemp/game/g_combat.c#L587) | - | different tokens |
| `TranslateSaberColor` | [NPC_stats.cpp L215](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L215) | - | [NPC_stats.cpp L270](../../references/OpenJK/code/game/NPC_stats.cpp#L270), [ui_saber.cpp L444](../../references/OpenJK/code/ui/ui_saber.cpp#L444) | [bg_saberLoad.c L168](../../references/OpenJK/codemp/game/bg_saberLoad.c#L168) | - | ambiguous |
| `TranslateSaberType` | - | - | [ui_saber.cpp L477](../../references/OpenJK/code/ui/ui_saber.cpp#L477) | [bg_saberLoad.c L210](../../references/OpenJK/codemp/game/bg_saberLoad.c#L210) | - | different tokens |
| `UI_CacheSaberGlowGraphics` | - | - | [ui_saber.cpp L54](../../references/OpenJK/code/ui/ui_saber.cpp#L54) | [ui_saber.c L56](../../references/OpenJK/codemp/ui/ui_saber.c#L56) | - | different tokens |
| `UI_DemoSetForceLevels` | - | - | [ui_main.cpp L4771](../../references/OpenJK/code/ui/ui_main.cpp#L4771) | - | - | unresolved |
| `UI_DoSaber` | - | - | [ui_saber.cpp L341](../../references/OpenJK/code/ui/ui_saber.cpp#L341) | [ui_saber.c L244](../../references/OpenJK/codemp/ui/ui_saber.c#L244) | - | different tokens |
| `UI_FeederSelection` | - | [ui_main.c L5512](../../.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_main.c#L5512) | [ui_main.cpp L1880](../../references/OpenJK/code/ui/ui_main.cpp#L1880) | [ui_main.c L8763](../../references/OpenJK/codemp/ui/ui_main.c#L8763) | - | different tokens |
| `UI_GetSaberCvars` | - | - | [ui_main.cpp L6215](../../references/OpenJK/code/ui/ui_main.cpp#L6215) | [ui_main.c L5418](../../references/OpenJK/codemp/ui/ui_main.c#L5418) | - | different tokens |
| `UI_GetSaberForMenu` | - | - | [ui_saber.cpp L758](../../references/OpenJK/code/ui/ui_saber.cpp#L758) | [ui_saber.c L578](../../references/OpenJK/codemp/ui/ui_saber.c#L578) | - | different tokens |
| `UI_Init` | - | - | [ui_atoms.cpp L256](../../references/OpenJK/code/ui/ui_atoms.cpp#L256) | [ui_main.c L9832](../../references/OpenJK/codemp/ui/ui_main.c#L9832) | - | different tokens |
| `UI_ParseLiteral` | - | - | [ui_saber.cpp L70](../../references/OpenJK/code/ui/ui_saber.cpp#L70) | - | - | unresolved |
| `UI_RecordWeapons` | - | - | [ui_main.cpp L4881](../../references/OpenJK/code/ui/ui_main.cpp#L4881) | - | - | unresolved |
| `UI_ResetSaberCvars` | - | - | [ui_main.cpp L6227](../../references/OpenJK/code/ui/ui_main.cpp#L6227) | - | - | unresolved |
| `UI_RunMenuScript` | - | [ui_main.c L3870](../../.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_main.c#L3870) | [ui_main.cpp L895](../../references/OpenJK/code/ui/ui_main.cpp#L895) | [ui_main.c L5903](../../references/OpenJK/codemp/ui/ui_main.c#L5903) | - | ambiguous |
| `UI_SaberAttachToChar` | - | - | [ui_saber.cpp L861](../../references/OpenJK/code/ui/ui_saber.cpp#L861) | [ui_saber.c L702](../../references/OpenJK/codemp/ui/ui_saber.c#L702) | - | different tokens |
| `UI_SaberBladeLengthForSaber` | - | - | [ui_saber.cpp L235](../../references/OpenJK/code/ui/ui_saber.cpp#L235) | [ui_saber.c L147](../../references/OpenJK/codemp/ui/ui_saber.c#L147) | - | different tokens |
| `UI_SaberBladeRadiusForSaber` | - | - | [ui_saber.cpp L262](../../references/OpenJK/code/ui/ui_saber.cpp#L262) | [ui_saber.c L174](../../references/OpenJK/codemp/ui/ui_saber.c#L174) | - | different tokens |
| `UI_SaberDrawBlade` | - | - | [ui_saber.cpp L530](../../references/OpenJK/code/ui/ui_saber.cpp#L530) | [ui_saber.c L342](../../references/OpenJK/codemp/ui/ui_saber.c#L342) | - | different tokens |
| `UI_SaberDrawBlades` | - | - | [ui_saber.cpp L806](../../references/OpenJK/code/ui/ui_saber.cpp#L806) | [ui_saber.c L635](../../references/OpenJK/codemp/ui/ui_saber.c#L635) | - | different tokens |
| `UI_SaberLoadParms` | - | - | [ui_saber.cpp L289](../../references/OpenJK/code/ui/ui_saber.cpp#L289) | [ui_saber.c L236](../../references/OpenJK/codemp/ui/ui_saber.c#L236) | - | different tokens |
| `UI_SaberModelForSaber` | - | - | [ui_saber.cpp L174](../../references/OpenJK/code/ui/ui_saber.cpp#L174) | [ui_saber.c L72](../../references/OpenJK/codemp/ui/ui_saber.c#L72) | - | different tokens |
| `UI_SaberNumBladesForSaber` | - | - | [ui_saber.cpp L189](../../references/OpenJK/code/ui/ui_saber.cpp#L189) | [ui_saber.c L87](../../references/OpenJK/codemp/ui/ui_saber.c#L87) | - | different tokens |
| `UI_SaberParseParm` | - | - | [ui_saber.cpp L90](../../references/OpenJK/code/ui/ui_saber.cpp#L90) | - | - | unresolved |
| `UI_SaberProperNameForSaber` | - | - | [ui_saber.cpp L169](../../references/OpenJK/code/ui/ui_saber.cpp#L169) | [ui_saber.c L201](../../references/OpenJK/codemp/ui/ui_saber.c#L201) | - | different tokens |
| `UI_SaberShouldDrawBlade` | - | - | [ui_saber.cpp L205](../../references/OpenJK/code/ui/ui_saber.cpp#L205) | [ui_saber.c L104](../../references/OpenJK/codemp/ui/ui_saber.c#L104) | - | different tokens |
| `UI_SaberSkinForSaber` | - | - | [ui_saber.cpp L179](../../references/OpenJK/code/ui/ui_saber.cpp#L179) | [ui_saber.c L77](../../references/OpenJK/codemp/ui/ui_saber.c#L77) | - | different tokens |
| `UI_SaberTypeForSaber` | - | - | [ui_saber.cpp L184](../../references/OpenJK/code/ui/ui_saber.cpp#L184) | [ui_saber.c L82](../../references/OpenJK/codemp/ui/ui_saber.c#L82) | - | different tokens |
| `UI_UpdateFightingStyle` | - | - | [ui_main.cpp L5348](../../references/OpenJK/code/ui/ui_main.cpp#L5348) | - | - | unresolved |
| `UI_UpdateFightingStyleChoices` | - | - | [ui_main.cpp L4370](../../references/OpenJK/code/ui/ui_main.cpp#L4370) | - | - | unresolved |
| `UI_UpdateSaberCvars` | - | - | [ui_main.cpp L4360](../../references/OpenJK/code/ui/ui_main.cpp#L4360) | [ui_main.c L5246](../../references/OpenJK/codemp/ui/ui_main.c#L5246) | - | different tokens |
| `UI_UpdateSaberHilt` | - | - | [ui_main.cpp L6317](../../references/OpenJK/code/ui/ui_main.cpp#L6317) | [ui_main.c L5355](../../references/OpenJK/codemp/ui/ui_main.c#L5355) | - | different tokens |
| `UI_UpdateSaberType` | - | - | [ui_main.cpp L6306](../../references/OpenJK/code/ui/ui_main.cpp#L6306) | [ui_main.c L5343](../../references/OpenJK/codemp/ui/ui_main.c#L5343) | - | different tokens |
| `WPDEBUG_SaberColor` | [wp_saber.cpp L560](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L560) | - | [wp_saber.cpp L1088](../../references/OpenJK/code/game/wp_saber.cpp#L1088) | [w_saber.c L2793](../../references/OpenJK/codemp/game/w_saber.c#L2793) | - | same tokens |
| `WPN_WeaponType` | [g_weaponLoad.cpp L378](../../references/OpenJK/codeJK2/game/g_weaponLoad.cpp#L378) | - | [g_weaponLoad.cpp L459](../../references/OpenJK/code/game/g_weaponLoad.cpp#L459) | - | - | different tokens |
| `WP_ATSTMainFire` | [wp_atst.cpp L33](../../references/OpenJK/codeJK2/game/wp_atst.cpp#L33) | - | [wp_atst.cpp L30](../../references/OpenJK/code/game/wp_atst.cpp#L30) | - | - | different tokens |
| `WP_ATSTSideAltFire` | [wp_atst.cpp L68](../../references/OpenJK/codeJK2/game/wp_atst.cpp#L68) | - | [wp_atst.cpp L67](../../references/OpenJK/code/game/wp_atst.cpp#L67) | - | - | different tokens |
| `WP_ATSTSideFire` | [wp_atst.cpp L125](../../references/OpenJK/codeJK2/game/wp_atst.cpp#L125) | - | [wp_atst.cpp L124](../../references/OpenJK/code/game/wp_atst.cpp#L124) | - | - | different tokens |
| `WP_BotLaser` | [wp_bot_laser.cpp L33](../../references/OpenJK/codeJK2/game/wp_bot_laser.cpp#L33) | - | [wp_bot_laser.cpp L28](../../references/OpenJK/code/game/wp_bot_laser.cpp#L28) | - | - | different tokens |
| `WP_BowcasterAltFire` | [wp_bowcaster.cpp L131](../../references/OpenJK/codeJK2/game/wp_bowcaster.cpp#L131) | [g_weapon.c L763](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L763) | [wp_bowcaster.cpp L136](../../references/OpenJK/code/game/wp_bowcaster.cpp#L136) | [g_weapon.c L1006](../../references/OpenJK/codemp/game/g_weapon.c#L1006) | - | different tokens |
| `WP_BowcasterMainFire` | [wp_bowcaster.cpp L35](../../references/OpenJK/codeJK2/game/wp_bowcaster.cpp#L35) | [g_weapon.c L787](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L787) | [wp_bowcaster.cpp L34](../../references/OpenJK/code/game/wp_bowcaster.cpp#L34) | [g_weapon.c L1028](../../references/OpenJK/codemp/game/g_weapon.c#L1028) | - | different tokens |
| `WP_BrokenParryKnockDown` | [wp_saber.cpp L2483](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2483) | - | [wp_saber.cpp L4073](../../references/OpenJK/code/game/wp_saber.cpp#L4073) | - | - | different tokens |
| `WP_CheckBreakControl` | [wp_saber.cpp L6669](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6669) | - | [wp_saber.cpp L10267](../../references/OpenJK/code/game/wp_saber.cpp#L10267) | - | - | same tokens |
| `WP_DEMP2_AltFire` | [wp_demp2.cpp L196](../../references/OpenJK/codeJK2/game/wp_demp2.cpp#L196) | [g_weapon.c L1148](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1148) | [wp_demp2.cpp L197](../../references/OpenJK/code/game/wp_demp2.cpp#L197) | [g_weapon.c L1419](../../references/OpenJK/codemp/game/g_weapon.c#L1419) | - | different tokens |
| `WP_DEMP2_MainFire` | [wp_demp2.cpp L36](../../references/OpenJK/codeJK2/game/wp_demp2.cpp#L36) | [g_weapon.c L974](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L974) | [wp_demp2.cpp L34](../../references/OpenJK/code/game/wp_demp2.cpp#L34) | [g_weapon.c L1225](../../references/OpenJK/codemp/game/g_weapon.c#L1225) | - | different tokens |
| `WP_DisruptorAltFire` | [wp_disruptor.cpp L167](../../references/OpenJK/codeJK2/game/wp_disruptor.cpp#L167) | [g_weapon.c L522](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L522) | [wp_disruptor.cpp L146](../../references/OpenJK/code/game/wp_disruptor.cpp#L146) | [g_weapon.c L712](../../references/OpenJK/codemp/game/g_weapon.c#L712) | - | different tokens |
| `WP_DisruptorMainFire` | [wp_disruptor.cpp L57](../../references/OpenJK/codeJK2/game/wp_disruptor.cpp#L57) | [g_weapon.c L407](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L407) | [wp_disruptor.cpp L34](../../references/OpenJK/code/game/wp_disruptor.cpp#L34) | [g_weapon.c L553](../../references/OpenJK/codemp/game/g_weapon.c#L553) | - | different tokens |
| `WP_DropWeapon` | [wp_saber.cpp L5353](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5353) | - | [wp_saber.cpp L8239](../../references/OpenJK/code/game/wp_saber.cpp#L8239) | - | - | different tokens |
| `WP_EmplacedFire` | [wp_emplaced_gun.cpp L33](../../references/OpenJK/codeJK2/game/wp_emplaced_gun.cpp#L33) | - | [wp_emplaced_gun.cpp L67](../../references/OpenJK/code/game/wp_emplaced_gun.cpp#L67) | - | - | different tokens |
| `WP_FireBlasterMissile` | [wp_blaster_rifle.cpp L36](../../references/OpenJK/codeJK2/game/wp_blaster_rifle.cpp#L36) | [g_weapon.c L294](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L294) | [wp_blaster_rifle.cpp L35](../../references/OpenJK/code/game/wp_blaster_rifle.cpp#L35) | [g_weapon.c L430](../../references/OpenJK/codemp/game/g_weapon.c#L430) | - | different tokens |
| `WP_FireBryarPistol` | [wp_bryar_pistol.cpp L36](../../references/OpenJK/codeJK2/game/wp_bryar_pistol.cpp#L36) | [g_weapon.c L167](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L167) | [wp_blaster_pistol.cpp L34](../../references/OpenJK/code/game/wp_blaster_pistol.cpp#L34) | [g_weapon.c L254](../../references/OpenJK/codemp/game/g_weapon.c#L254) | - | different tokens |
| `WP_FireRocket` | [wp_rocket_launcher.cpp L142](../../references/OpenJK/codeJK2/game/wp_rocket_launcher.cpp#L142) | [g_weapon.c L1573](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1573) | [wp_rocket_launcher.cpp L173](../../references/OpenJK/code/game/wp_rocket_launcher.cpp#L173) | [g_weapon.c L1909](../../references/OpenJK/codemp/game/g_weapon.c#L1909) | - | different tokens |
| `WP_FlechetteMainFire` | [wp_flechette.cpp L36](../../references/OpenJK/codeJK2/game/wp_flechette.cpp#L36) | [g_weapon.c L1246](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1246) | [wp_flechette.cpp L34](../../references/OpenJK/code/game/wp_flechette.cpp#L34) | [g_weapon.c L1513](../../references/OpenJK/codemp/game/g_weapon.c#L1513) | - | different tokens |
| `WP_ForceKnockdown` | [wp_saber.cpp L5491](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5491) | - | [wp_saber.cpp L8495](../../references/OpenJK/code/game/wp_saber.cpp#L8495) | - | - | different tokens |
| `WP_ForcePowerAvailable` | [wp_saber.cpp L7721](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7721) | [w_force.c L567](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L567) | [wp_saber.cpp L12797](../../references/OpenJK/code/game/wp_saber.cpp#L12797) | [w_force.c L620](../../references/OpenJK/codemp/game/w_force.c#L620) | - | different tokens |
| `WP_ForcePowerDrain` | [wp_saber.cpp L7639](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7639) | - | [wp_saber.cpp L12637](../../references/OpenJK/code/game/wp_saber.cpp#L12637) | - | - | same tokens |
| `WP_ForcePowerRegenerate` | [wp_saber.cpp L7615](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7615) | [w_force.c L706](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L706) | [wp_saber.cpp L12613](../../references/OpenJK/code/game/wp_saber.cpp#L12613) | [w_force.c L850](../../references/OpenJK/codemp/game/w_force.c#L850) | - | different tokens |
| `WP_ForcePowerRun` | [wp_saber.cpp L7968](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7968) | [w_force.c L3605](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L3605) | [wp_saber.cpp L13343](../../references/OpenJK/code/game/wp_saber.cpp#L13343) | [w_force.c L4135](../../references/OpenJK/codemp/game/w_force.c#L4135) | - | ambiguous |
| `WP_ForcePowerStart` | [wp_saber.cpp L7662](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7662) | [w_force.c L727](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L727) | [wp_saber.cpp L12660](../../references/OpenJK/code/game/wp_saber.cpp#L12660) | [w_force.c L872](../../references/OpenJK/codemp/game/w_force.c#L872) | - | different tokens |
| `WP_ForcePowerStop` | [wp_saber.cpp L7790](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7790) | [w_force.c L3152](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L3152) | [wp_saber.cpp L12964](../../references/OpenJK/code/game/wp_saber.cpp#L12964) | [w_force.c L3679](../../references/OpenJK/codemp/game/w_force.c#L3679) | - | ambiguous |
| `WP_ForcePowerUsable` | [wp_saber.cpp L7741](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7741) | [w_force.c L601](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L601) | [wp_saber.cpp L12818](../../references/OpenJK/code/game/wp_saber.cpp#L12818) | [w_force.c L659](../../references/OpenJK/codemp/game/w_force.c#L659) | - | different tokens |
| `WP_ForcePowersUpdate` | [wp_saber.cpp L8324](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L8324) | [w_force.c L4310](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L4310) | [wp_saber.cpp L14246](../../references/OpenJK/code/game/wp_saber.cpp#L14246) | [w_force.c L4969](../../references/OpenJK/codemp/game/w_force.c#L4969) | - | ambiguous |
| `WP_GetSaberDeflectionAngle` | [wp_saber.cpp L588](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L588) | - | [wp_saber.cpp L1116](../../references/OpenJK/code/game/wp_saber.cpp#L1116) | [w_saber.c L1931](../../references/OpenJK/codemp/game/w_saber.c#L1931) | - | different tokens |
| `WP_GetVelocityForForceJump` | [wp_saber.cpp L7440](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7440) | [w_force.c L2033](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2033) | [wp_saber.cpp L12345](../../references/OpenJK/code/game/wp_saber.cpp#L12345) | [w_force.c L2231](../../references/OpenJK/codemp/game/w_force.c#L2231) | - | different tokens |
| `WP_InitForcePowers` | [wp_saber.cpp L8428](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L8428) | [w_force.c L139](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L139) | [wp_saber.cpp L14386](../../references/OpenJK/code/game/wp_saber.cpp#L14386) | [w_force.c L158](../../references/OpenJK/codemp/game/w_force.c#L158) | - | different tokens |
| `WP_KnockdownTurret` | [wp_saber.cpp L5407](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5407) | - | [wp_saber.cpp L8296](../../references/OpenJK/code/game/wp_saber.cpp#L8296) | - | - | same tokens |
| `WP_MissileBlockForBlock` | [wp_saber.cpp L4580](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4580) | [w_saber.c L2462](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L2462) | [wp_saber.cpp L7244](../../references/OpenJK/code/game/wp_saber.cpp#L7244) | [w_saber.c L9110](../../references/OpenJK/codemp/game/w_saber.c#L9110) | - | same tokens |
| `WP_RepeaterAltFire` | [wp_repeater.cpp L84](../../references/OpenJK/codeJK2/game/wp_repeater.cpp#L84) | [g_weapon.c L913](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L913) | [wp_repeater.cpp L84](../../references/OpenJK/code/game/wp_repeater.cpp#L84) | [g_weapon.c L1159](../../references/OpenJK/codemp/game/g_weapon.c#L1159) | - | different tokens |
| `WP_RepeaterMainFire` | [wp_repeater.cpp L36](../../references/OpenJK/codeJK2/game/wp_repeater.cpp#L36) | [g_weapon.c L893](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L893) | [wp_repeater.cpp L34](../../references/OpenJK/code/game/wp_repeater.cpp#L34) | [g_weapon.c L1139](../../references/OpenJK/codemp/game/g_weapon.c#L1139) | - | different tokens |
| `WP_ResistForcePush` | [wp_saber.cpp L5431](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5431) | - | [wp_saber.cpp L8409](../../references/OpenJK/code/game/wp_saber.cpp#L8409) | [NPC_AI_Jedi.c L223](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L223) | - | different tokens |
| `WP_RunSaber` | [wp_saber.cpp L3923](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3923) | - | [wp_saber.cpp L6409](../../references/OpenJK/code/game/wp_saber.cpp#L6409) | - | - | different tokens |
| `WP_SaberApplyDamage` | [wp_saber.cpp L746](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L746) | - | [wp_saber.cpp L1326](../../references/OpenJK/code/game/wp_saber.cpp#L1326) | [w_saber.c L3556](../../references/OpenJK/codemp/game/w_saber.c#L3556) | - | different tokens |
| `WP_SaberBlock` | [wp_saber.cpp L4723](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4723) | [w_saber.c L2597](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L2597) | - | [w_saber.c L9206](../../references/OpenJK/codemp/game/w_saber.c#L9206) | - | different tokens |
| `WP_SaberBlockNonRandom` | [wp_saber.cpp L4603](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4603) | [w_saber.c L2485](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L2485) | [wp_saber.cpp L7267](../../references/OpenJK/code/game/wp_saber.cpp#L7267) | [w_saber.c L9133](../../references/OpenJK/codemp/game/w_saber.c#L9133) | - | different tokens |
| `WP_SaberCatch` | [wp_saber.cpp L4233](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4233) | - | [wp_saber.cpp L6835](../../references/OpenJK/code/game/wp_saber.cpp#L6835) | - | - | different tokens |
| `WP_SaberClearDamageForEntNum` | [wp_saber.cpp L716](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L716) | - | [wp_saber.cpp L1248](../../references/OpenJK/code/game/wp_saber.cpp#L1248) | - | - | different tokens |
| `WP_SaberDamageAdd` | [wp_saber.cpp L957](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L957) | - | [wp_saber.cpp L1713](../../references/OpenJK/code/game/wp_saber.cpp#L1713) | [w_saber.c L3507](../../references/OpenJK/codemp/game/w_saber.c#L3507) | - | different tokens |
| `WP_SaberDamageEffects` | [wp_saber.cpp L1268](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1268) | - | [wp_saber.cpp L2071](../../references/OpenJK/code/game/wp_saber.cpp#L2071) | - | - | different tokens |
| `WP_SaberDamageForTrace` | [wp_saber.cpp L1453](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1453) | - | [wp_saber.cpp L2447](../../references/OpenJK/code/game/wp_saber.cpp#L2447) | - | - | different tokens |
| `WP_SaberDamageTrace` | [wp_saber.cpp L2517](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2517) | - | [wp_saber.cpp L4499](../../references/OpenJK/code/game/wp_saber.cpp#L4499) | - | - | different tokens |
| `WP_SaberDrop` | [wp_saber.cpp L4303](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4303) | - | [wp_saber.cpp L6922](../../references/OpenJK/code/game/wp_saber.cpp#L6922) | - | - | different tokens |
| `WP_SaberFindEnemy` | [wp_saber.cpp L3855](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3855) | - | [wp_saber.cpp L6317](../../references/OpenJK/code/game/wp_saber.cpp#L6317) | - | - | different tokens |
| `WP_SaberImpact` | [wp_saber.cpp L3505](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3505) | - | [wp_saber.cpp L5859](../../references/OpenJK/code/game/wp_saber.cpp#L5859) | - | - | different tokens |
| `WP_SaberInFlightReflectCheck` | [wp_saber.cpp L3654](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3654) | - | [wp_saber.cpp L6064](../../references/OpenJK/code/game/wp_saber.cpp#L6064) | - | - | different tokens |
| `WP_SaberInitBladeData` | [wp_saber.cpp L406](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L406) | [w_saber.c L81](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L81) | [wp_saber.cpp L838](../../references/OpenJK/code/game/wp_saber.cpp#L838) | [w_saber.c L580](../../references/OpenJK/codemp/game/w_saber.c#L580) | - | different tokens |
| `WP_SaberKnockaway` | [wp_saber.cpp L1429](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1429) | - | [wp_saber.cpp L2408](../../references/OpenJK/code/game/wp_saber.cpp#L2408) | - | - | different tokens |
| `WP_SaberLaunch` | [wp_saber.cpp L4077](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4077) | - | [wp_saber.cpp L6575](../../references/OpenJK/code/game/wp_saber.cpp#L6575) | - | - | different tokens |
| `WP_SaberLose` | [wp_saber.cpp L4197](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4197) | - | [wp_saber.cpp L6735](../../references/OpenJK/code/game/wp_saber.cpp#L6735) | - | - | different tokens |
| `WP_SaberParry` | [wp_saber.cpp L2452](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2452) | - | [wp_saber.cpp L4029](../../references/OpenJK/code/game/wp_saber.cpp#L4029) | - | - | different tokens |
| `WP_SaberPull` | [wp_saber.cpp L4345](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4345) | - | [wp_saber.cpp L6958](../../references/OpenJK/code/game/wp_saber.cpp#L6958) | - | - | same tokens |
| `WP_SaberRateEnemy` | [wp_saber.cpp L3844](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3844) | - | [wp_saber.cpp L6306](../../references/OpenJK/code/game/wp_saber.cpp#L6306) | - | - | same tokens |
| `WP_SaberReturn` | [wp_saber.cpp L4281](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4281) | - | [wp_saber.cpp L6898](../../references/OpenJK/code/game/wp_saber.cpp#L6898) | - | - | different tokens |
| `WP_SaberStartMissileBlockCheck` | [wp_saber.cpp L4824](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4824) | - | [wp_saber.cpp L7392](../../references/OpenJK/code/game/wp_saber.cpp#L7392) | [w_saber.c L5456](../../references/OpenJK/codemp/game/w_saber.c#L5456) | - | different tokens |
| `WP_SaberThrow` | [wp_saber.cpp L4364](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4364) | - | [wp_saber.cpp L6986](../../references/OpenJK/code/game/wp_saber.cpp#L6986) | - | - | different tokens |
| `WP_SaberUpdate` | [wp_saber.cpp L5140](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5140) | - | [wp_saber.cpp L7858](../../references/OpenJK/code/game/wp_saber.cpp#L7858) | - | - | different tokens |
| `WP_SaberUpdateOldBladeData` | [wp_saber.cpp L535](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L535) | - | [wp_saber.cpp L1042](../../references/OpenJK/code/game/wp_saber.cpp#L1042) | - | - | different tokens |
| `WP_SaberValidateEnemy` | [wp_saber.cpp L3806](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3806) | - | [wp_saber.cpp L6253](../../references/OpenJK/code/game/wp_saber.cpp#L6253) | - | - | different tokens |
| `WP_SabersCheckLock` | [wp_saber.cpp L2078](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2078) | [w_saber.c L660](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L660) | [wp_saber.cpp L3571](../../references/OpenJK/code/game/wp_saber.cpp#L3571) | [w_saber.c L1459](../../references/OpenJK/codemp/game/w_saber.c#L1459) | - | different tokens |
| `WP_SabersCheckLock2` | [wp_saber.cpp L1863](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1863) | [w_saber.c L523](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L523) | [wp_saber.cpp L3132](../../references/OpenJK/code/game/wp_saber.cpp#L3132) | [w_saber.c L1215](../../references/OpenJK/codemp/game/w_saber.c#L1215) | - | different tokens |
| `WP_SabersDistance` | [wp_saber.cpp L1150](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1150) | - | [wp_saber.cpp L1925](../../references/OpenJK/code/game/wp_saber.cpp#L1925) | - | - | different tokens |
| `WP_SabersIntersect` | [wp_saber.cpp L1032](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1032) | - | [wp_saber.cpp L1796](../../references/OpenJK/code/game/wp_saber.cpp#L1796) | [w_saber.c L2830](../../references/OpenJK/codemp/game/w_saber.c#L2830) | - | different tokens |
| `WP_SabersIntersection` | [wp_saber.cpp L1234](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1234) | - | [wp_saber.cpp L2011](../../references/OpenJK/code/game/wp_saber.cpp#L2011) | - | - | different tokens |
| `WP_SetSaberModel` | [wp_saber.cpp L365](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L365) | - | [wp_saber.cpp L547](../../references/OpenJK/code/game/wp_saber.cpp#L547) | [NPC_spawn.c L103](../../references/OpenJK/codemp/game/NPC_spawn.c#L103) | - | different tokens |
| `WP_SetSaberMove` | [wp_saber.cpp L5134](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5134) | - | [wp_saber.cpp L7852](../../references/OpenJK/code/game/wp_saber.cpp#L7852) | - | - | same tokens |
| `emplaced_gun_use` | [g_weapon.cpp L746](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L746) | [g_weapon.c L2910](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2910) | [g_emplaced.cpp L517](../../references/OpenJK/code/game/g_emplaced.cpp#L517) | [g_weapon.c L4740](../../references/OpenJK/codemp/game/g_weapon.c#L4740) | - | different tokens |
| `panel_turret_shoot` | [g_turret.cpp L1916](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1916) | - | [g_turret.cpp L2303](../../references/OpenJK/code/game/g_turret.cpp#L2303) | - | - | different tokens |
| `pas_fire` | [g_turret.cpp L1027](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1027) | [g_items.c L486](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_items.c#L486) | [g_turret.cpp L1414](../../references/OpenJK/code/game/g_turret.cpp#L1414) | [g_items.c L544](../../references/OpenJK/codemp/game/g_items.c#L544) | - | different tokens |
| `player_die` | [g_combat.cpp L3335](../../references/OpenJK/codeJK2/game/g_combat.cpp#L3335) | [g_combat.c L1233](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L1233) | [g_combat.cpp L3610](../../references/OpenJK/code/game/g_combat.cpp#L3610) | [g_combat.c L2092](../../references/OpenJK/codemp/game/g_combat.c#L2092) | - | different tokens |
| `sg_export` | [ai.h L117](../../references/OpenJK/codeJK2/game/ai.h#L117), [ai.h L160](../../references/OpenJK/codeJK2/game/ai.h#L160), [anims.h L1412](../../references/OpenJK/codeJK2/game/anims.h#L1412), [b_public.h L142](../../references/OpenJK/codeJK2/game/b_public.h#L142), [b_public.h L348](../../references/OpenJK/codeJK2/game/b_public.h#L348), [bg_public.h L454](../../references/OpenJK/codeJK2/game/bg_public.h#L454), [bg_public.h L485](../../references/OpenJK/codeJK2/game/bg_public.h#L485), [g_local.h L143](../../references/OpenJK/codeJK2/game/g_local.h#L143), [g_local.h L248](../../references/OpenJK/codeJK2/game/g_local.h#L248), [g_shared.h L156](../../references/OpenJK/codeJK2/game/g_shared.h#L156), [g_shared.h L223](../../references/OpenJK/codeJK2/game/g_shared.h#L223), [g_shared.h L338](../../references/OpenJK/codeJK2/game/g_shared.h#L338), [g_shared.h L487](../../references/OpenJK/codeJK2/game/g_shared.h#L487), [g_shared.h L528](../../references/OpenJK/codeJK2/game/g_shared.h#L528), [g_shared.h L564](../../references/OpenJK/codeJK2/game/g_shared.h#L564), [g_shared.h L623](../../references/OpenJK/codeJK2/game/g_shared.h#L623), [g_shared.h L659](../../references/OpenJK/codeJK2/game/g_shared.h#L659), [g_shared.h L806](../../references/OpenJK/codeJK2/game/g_shared.h#L806), [g_shared.h L940](../../references/OpenJK/codeJK2/game/g_shared.h#L940), [g_shared.h L1268](../../references/OpenJK/codeJK2/game/g_shared.h#L1268) | - | [ai.h L127](../../references/OpenJK/code/game/ai.h#L127), [ai.h L170](../../references/OpenJK/code/game/ai.h#L170), [b_public.h L161](../../references/OpenJK/code/game/b_public.h#L161), [b_public.h L386](../../references/OpenJK/code/game/b_public.h#L386), [bg_public.h L468](../../references/OpenJK/code/game/bg_public.h#L468), [bg_public.h L550](../../references/OpenJK/code/game/bg_public.h#L550), [g_local.h L99](../../references/OpenJK/code/game/g_local.h#L99), [g_local.h L186](../../references/OpenJK/code/game/g_local.h#L186), [g_local.h L301](../../references/OpenJK/code/game/g_local.h#L301), [g_savegame.cpp L678](../../references/OpenJK/code/game/g_savegame.cpp#L678), [g_shared.h L125](../../references/OpenJK/code/game/g_shared.h#L125), [g_shared.h L292](../../references/OpenJK/code/game/g_shared.h#L292), [g_shared.h L451](../../references/OpenJK/code/game/g_shared.h#L451), [g_shared.h L492](../../references/OpenJK/code/game/g_shared.h#L492), [g_shared.h L530](../../references/OpenJK/code/game/g_shared.h#L530), [g_shared.h L589](../../references/OpenJK/code/game/g_shared.h#L589), [g_shared.h L624](../../references/OpenJK/code/game/g_shared.h#L624), [g_shared.h L794](../../references/OpenJK/code/game/g_shared.h#L794), [g_shared.h L941](../../references/OpenJK/code/game/g_shared.h#L941), [g_shared.h L1284](../../references/OpenJK/code/game/g_shared.h#L1284), [g_vehicles.h L470](../../references/OpenJK/code/game/g_vehicles.h#L470), [g_vehicles.h L526](../../references/OpenJK/code/game/g_vehicles.h#L526), [g_vehicles.h L559](../../references/OpenJK/code/game/g_vehicles.h#L559), [g_vehicles.h L696](../../references/OpenJK/code/game/g_vehicles.h#L696), [ghoul2_shared.h L62](../../references/OpenJK/code/game/ghoul2_shared.h#L62), [ghoul2_shared.h L216](../../references/OpenJK/code/game/ghoul2_shared.h#L216), [ghoul2_shared.h L382](../../references/OpenJK/code/game/ghoul2_shared.h#L382), [ghoul2_shared.h L516](../../references/OpenJK/code/game/ghoul2_shared.h#L516), [ghoul2_shared.h L723](../../references/OpenJK/code/game/ghoul2_shared.h#L723), [ghoul2_shared.h L764](../../references/OpenJK/code/game/ghoul2_shared.h#L764), [FxScheduler.h L589](../../references/OpenJK/code/cgame/FxScheduler.h#L589) | - | - | ambiguous |
| `sg_import` | [ai.h L126](../../references/OpenJK/codeJK2/game/ai.h#L126), [ai.h L182](../../references/OpenJK/codeJK2/game/ai.h#L182), [anims.h L1422](../../references/OpenJK/codeJK2/game/anims.h#L1422), [b_public.h L165](../../references/OpenJK/codeJK2/game/b_public.h#L165), [b_public.h L453](../../references/OpenJK/codeJK2/game/b_public.h#L453), [bg_public.h L464](../../references/OpenJK/codeJK2/game/bg_public.h#L464), [bg_public.h L494](../../references/OpenJK/codeJK2/game/bg_public.h#L494), [g_local.h L157](../../references/OpenJK/codeJK2/game/g_local.h#L157), [g_local.h L270](../../references/OpenJK/codeJK2/game/g_local.h#L270), [g_shared.h L179](../../references/OpenJK/codeJK2/game/g_shared.h#L179), [g_shared.h L231](../../references/OpenJK/codeJK2/game/g_shared.h#L231), [g_shared.h L390](../../references/OpenJK/codeJK2/game/g_shared.h#L390), [g_shared.h L503](../../references/OpenJK/codeJK2/game/g_shared.h#L503), [g_shared.h L535](../../references/OpenJK/codeJK2/game/g_shared.h#L535), [g_shared.h L583](../../references/OpenJK/codeJK2/game/g_shared.h#L583), [g_shared.h L632](../../references/OpenJK/codeJK2/game/g_shared.h#L632), [g_shared.h L674](../../references/OpenJK/codeJK2/game/g_shared.h#L674), [g_shared.h L868](../../references/OpenJK/codeJK2/game/g_shared.h#L868), [g_shared.h L946](../../references/OpenJK/codeJK2/game/g_shared.h#L946), [g_shared.h L1449](../../references/OpenJK/codeJK2/game/g_shared.h#L1449) | - | [ai.h L136](../../references/OpenJK/code/game/ai.h#L136), [ai.h L192](../../references/OpenJK/code/game/ai.h#L192), [b_public.h L184](../../references/OpenJK/code/game/b_public.h#L184), [b_public.h L508](../../references/OpenJK/code/game/b_public.h#L508), [bg_public.h L478](../../references/OpenJK/code/game/bg_public.h#L478), [bg_public.h L561](../../references/OpenJK/code/game/bg_public.h#L561), [g_local.h L111](../../references/OpenJK/code/game/g_local.h#L111), [g_local.h L201](../../references/OpenJK/code/game/g_local.h#L201), [g_local.h L323](../../references/OpenJK/code/game/g_local.h#L323), [g_shared.h L147](../../references/OpenJK/code/game/g_shared.h#L147), [g_shared.h L349](../../references/OpenJK/code/game/g_shared.h#L349), [g_shared.h L467](../../references/OpenJK/code/game/g_shared.h#L467), [g_shared.h L499](../../references/OpenJK/code/game/g_shared.h#L499), [g_shared.h L549](../../references/OpenJK/code/game/g_shared.h#L549), [g_shared.h L598](../../references/OpenJK/code/game/g_shared.h#L598), [g_shared.h L638](../../references/OpenJK/code/game/g_shared.h#L638), [g_shared.h L860](../../references/OpenJK/code/game/g_shared.h#L860), [g_shared.h L947](../../references/OpenJK/code/game/g_shared.h#L947), [g_shared.h L1473](../../references/OpenJK/code/game/g_shared.h#L1473), [g_vehicles.h L480](../../references/OpenJK/code/game/g_vehicles.h#L480), [g_vehicles.h L535](../../references/OpenJK/code/game/g_vehicles.h#L535), [g_vehicles.h L569](../../references/OpenJK/code/game/g_vehicles.h#L569), [g_vehicles.h L743](../../references/OpenJK/code/game/g_vehicles.h#L743), [ghoul2_shared.h L73](../../references/OpenJK/code/game/ghoul2_shared.h#L73), [ghoul2_shared.h L292](../../references/OpenJK/code/game/ghoul2_shared.h#L292), [ghoul2_shared.h L391](../../references/OpenJK/code/game/ghoul2_shared.h#L391), [ghoul2_shared.h L544](../../references/OpenJK/code/game/ghoul2_shared.h#L544), [ghoul2_shared.h L729](../../references/OpenJK/code/game/ghoul2_shared.h#L729), [ghoul2_shared.h L781](../../references/OpenJK/code/game/ghoul2_shared.h#L781), [FxScheduler.h L601](../../references/OpenJK/code/cgame/FxScheduler.h#L601) | - | - | ambiguous |
| `turret_fire` | [g_turret.cpp L122](../../references/OpenJK/codeJK2/game/g_turret.cpp#L122) | - | [g_turret.cpp L165](../../references/OpenJK/code/game/g_turret.cpp#L165) | [g_turret.c L150](../../references/OpenJK/codemp/game/g_turret.c#L150) | - | different tokens |
