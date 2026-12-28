# Lightsaber source inventory and function crosswalk

## L4 arena facing

Both arena players and Academy NPC defense consume SaberBlockFacing in
mp/SaberFacing.h (`ee8a8fe35`). Rank three uses 0.3 for a posed Academy
defender and 0.05 otherwise. Thrown blades or Academy attack strength
relax the threshold once. Outcast flight state stays with its own owner.

## L2 Academy ownership

The [Academy hilt helpers](../../src/game/jkx/jk3/weapon/SaberEquipment.h)
validate definition names, resolve styles, attacks and movement restrictions,
and bind both hilts. Warm references at `8cc44ce43` trace `BindSabersJK3`
from campaign `SetSaber` and arena `BindPlayerSabers` (`82d631320`,
`cc7259804`). SP retains primary blade state and cvar restoration. MP keeps
admission, packed equipment and replay. Shared AI, weapon and presentation
callers still select equipment at runtime. The include alone enables no rule.

`880d85d73` added a separate [snapshot width](../../src/game/jkx/mp/SaberSnapshot.h).
Both player prediction and held saber snapshots read and write three bits for
JK3MP and two otherwise. Keep this helper available to both MP titles.
The 14-bit Academy loadout and second-blade flag are independent fields.
No save or wire change. Recheck both arena round trips at L7.

## Q6 reverse decision review

The following JK2SP and JK3SP paths retain their existing owners after
`51804b07f`. The actor's title selects the fallback sample bank.

- **Playback and pain.** After a successful animation bind, `Play` calls
  [`PlaySwingSound`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::PlaySwingSound")
  for length above one. The `saber.playback` helper preserves the Academy
  profile override and now uses numbered `saberhup` samples even for cue one.
  Lock progression calls [`PlayLockExertion`](../../src/game/jkx/weapon/SaberMoveController.cpp "PlayLockExertion")
  for nonnegative pressure without a win (`saber.lock-release`). Player jump and pushed
  samples change banks while NPC voice gates remain. Lock reactions,
  losses and player parry falls still use [`PlaySaberPainVoice`](../../src/game/jkx/weapon/SaberMoveController.cpp "PlaySaberPainVoice")
  for `combat.pain`, retaining 25-point tiers and a 500 ms deadline.
- **Hum and switching.** For `saber.hum`, held and returning hilts use
  [`SaberHumSample`](../../src/game/jkx/weapon/SaberBlade.h "SaberHumSample")
  as support. MP returns `saber_hum` before the SP class and team choices.
  [`PlayBladeSwitchSound`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayBladeSwitchSound")
  handles `IgniteBlade` and scripted shutdown. Academy profile overrides and marine
  cues still precede enemy on and off samples.
- **Disarm.** [`DropThrownHilt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::DropThrownHilt")
  plays shutdown on disarm or death before setting dropped motion.
  The mixed `saber.disarm` path retains native physics and JKX spin and
  release state. [`jkxLooseSaber::Think`](../../src/game/jkx/weapon/LooseSaber.cpp "jkxLooseSaber::Think")
  uses `SaberCatchSample` after hand clearance or after more than 15 seconds
  settled with a living owner. The first path calls `Finish(true)` and
  the timeout calls `Finish(false)`.

The SP voice findings do not establish exclusive reach. In `UpdateSaberLock`,
predicting clients return before pressure resolution. Both JK2MP and JK3MP
servers can supply pressure and reach exertion and the opponent's pain
reaction. The parry fall remains SP only. Review server playback and client
audibility separately before extending the recorded SP evidence.

## Q6 contact and crawl audio

For `saber.wall-sound`, both titles resolve the selected wall impact
under their own `weapons/saber` directory. Position still comes from
the actor in SP and the contact in MP. Academy MP still keeps a
per-blade deadline. For `saber.fall-sound` the profile and Sith sword
branches precede the same three-way fallback as before.

For `saber.dead-hilt`, the server selects the grouped bounce shader
from the same actor title as the hilt model before spawning. The
existing MP collision response broadcasts the chosen bank. No change
to snapshot data, rebound eligibility or trajectory. Both banks can
coexist in one installation. Loose stages can refresh the native
banks with `stage_pit_duelists.py --contact-audio jk2` or `jk3`,
plus the corresponding `--retail` and `--q4` directories.

## Q6 retail saber samples

The Academy animation bank, Moves previews, clash shader and direct
flight and wall sounds use the same decoded samples under
`sound/jk3/weapons/saber/`. The retail MP3 or WAV member determines the
path. The shader still owns distance, random selection and looping.
The installed media volume supplies the PCM. Loose exports use the
same paths.

For `saber.hum`, `UpdateFlightSound` still calls `FlightSound` with the
original hilt, rank and return state. Only the Academy MP spin fallback
and SP Sith sword sample names changed. For `saber.wall-sound`,
`PresentScorch` still requests `SaberWallSound` with the same actor,
blade index and contact. Only Academy MP tracks the cooldown per blade.
Retain SP actor versus MP contact positioning. Outcast bindings,
timing and combat decisions remain unchanged. The Q6 archive comparison
verified identical sample bytes. It does not establish live MP playback.

## Q6 direct flight and impact playback

The follow-up removes the shortened Outcast WAV names. Both titles
use their own `weapons/saber/saberspin` family. SP selects the
numbered cue by rank and MP selects the unnumbered cue. Explicit
hilt sounds, return loops and the Academy Sith sword keep precedence.
`PlaySaberFeedbackMP` still separates clashes from hits, checks the
viewer instance, and prefers the hilt override. Only the Outcast
fallback addresses the individual `weapons/saber/saberhit.wav`;
Academy keeps its randomized shader. Preserve each mapped caller's
existing variant scope, event ordering and deduplication.

## Q6 gameplay sound bindings

The [gameplay sound review](jkx-presentation-source-inventory.md#q6-gameplay-sound-bindings)
covers the nine swing choices, class hum, switch, catches and clash
recovery. The Outcast player bank still defines `saber_swing`,
`saber_block`, `saber_on`, `saber_off` and looping `saber_hum`. Its sample
paths now use the same weapon directory as the direct readers. Both
titles retain the original one-based swing draw. A configured Academy
hilt can still override it.

## Blade animation and optional HDR presentation

Both OpenJK SP versions of `CG_DoSaber` vary core and glow radii independently and widen short blades. JKX samples smooth waves from simulation time and actor identity instead of drawing random numbers per view. At full extension the white core varies by up to 9.5% and the colored layers by up to 4.5%. The short-blade multiplier is bounded and uses extension before wall clipping. The light retains its material hum with up to 2.4% additional modulation. Bound render updates reuse the same sampling rule.

These are JKX presentation choices. With HDR scene rendering, tone mapping and bloom active, `g_weaponBloom 1` halves the added motion halo and changes the nominal white core width from 1.85 to 1.55. Both paths use the rounded free tip, a more saturated edge and wider diffuse spill. Blade reach, sweep history and contact decisions stay independent of the renderer. See the [bolt comparison settings](jkx-weapon-source-inventory.md#optional-hdr-bolt-presentation).

First shimmer pass (before amplitude and rate tuning). Vulkan comparison at 1920×1080 on Pit2 and Yavin1b, with bloom disabled and with the HDR preset, used 180 fixed ticks per take. Start, swing and return animations and durations matched the preceding build. At row 540 on Pit2, 34 idle samples across the blade above red channel 200 spanned 10–13 pixels without bloom and 18–24 with HDR bloom. The earlier cores stayed at 14 and 28 pixels respectively. This measures the displayed highlight at one view, not collision radius.

Reduced shimmer pass. Pit2 idle, Vulkan at 1920×1080, 51 samples per side at 30 Hz from the encoded comparison. Measured the median red-channel 200 crossing width across 210 rows, correcting for the blade angle. Mean absolute frame-to-frame change divided by mean width fell from 12.6% to 5.3% without bloom and from 13.1% to 5.1% with HDR bloom. This checks presentation only.

## SP phase and transition review

The native discovery review traced `Phase` through guard and contact users and `Chain` through Successor. Both SP `PM_SaberInAttack` predicates accept ordinary cuts. Academy also lists dual, staff and aerial specials beyond Outcast's back and jumping attacks. Preserve the existing partial behavior review. Q4 channel playback cannot decide membership in the attack or return sets. The reviewed assignments cover both chain and phase consumers without adding a second discovery count.

Source review on 2026-12-16 checked the original JK2 and JK3 SP tables and both clean OpenJK trees. The registered phase predicate bodies in each title agree with their original releases. The identical `PM_SaberInTransitionAny` bodies call different return tests.

- **Narrow transition.** [Phase](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Phase@1") and both retail predicates include exactly `LS_T1_BR__R` through `LS_T1_BL__L`. Start and return moves are separate.
- **Combined transition.** Both releases combine start, transition and return. Outcast compares both return bounds to `LS_R_TL2BR`. Academy extends through `LS_R_T2B`. [SaberInTransitionAny](../../src/game/jkx/weapon/SaberMoveData.h "SaberInTransitionAny") originally applied Outcast’s upper bound to both titles. The SP correction passes the wielder’s variant to the combined predicate, including separate decisions for the two sides of a clash. Both jump gates, slowed arc sweeps, committed transition damage, guard reactions and reflection spread use the same return range. Neither MP variant opts into Academy SP rules.

The Release SaberSweepTest checks every return, the 499/500 ms interruption boundary, clash power 2 versus 3 and attacks against a ready guard. These checks cover eligibility only. Live damage, interruption and spread remain unverified.
- **Phase versus predicates.** Comparing named cases gives seven Outcast special moves and 51 Academy special moves. Each title also treats its specials as attacks. JKX separates ordinary strikes from specials, recognizes all 51 names across the two special ranges and uses one guard phase for several defensive families. Retail bounce includes deflections except straight down, while the deflection predicate includes down. JKX puts all of them in recoil and [Successor](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Successor") separately tests downward release. Ready, draw and putaway have no dedicated idle phase. These distinctions require inspecting the consumer before replacing any predicate with a phase comparison. The merged classification is partial as a substitute for all eleven predicates. No new gameplay observation is claimed.

## Shared SP broken response audit

Source review on 2026-12-16 separates the two decisions in M021. Both Raven SP releases use identical response mappings. The first Outcast OpenJK import `a09d4827` changes the attacking top case. OpenJK `260c59c2` retains that change in codeJK2 only.

- **Defender**. Both releases and clean OpenJK map a ready guard to H bottom and all four diagonal guards to their corresponding H moves. Only the upper guard draws one binary choice between H bottom and top. All other inputs return none. JKX passes the held guard and a two-way random callback to [BrokenParryForParry](../../src/game/jkx/weapon/SaberMoveData.h "BrokenParryForParry") after the fall and guard checks. The native SaberSweepTest covers eight guard inputs, including both upper draws.
- **Attacker**. On a successful knockaway, [ResolveContacts](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ResolveContacts") adds the starting quadrant to `LS_V1_BR` before checking clip availability. Seven directions agree. For `Q_T`, both original releases and Academy OpenJK choose `LS_V1_B_`. JKX chooses `LS_V1_T_`, matching Outcast OpenJK. These bind different reflected clips. The defender fixture cannot verify this branch. The registered behavior remains partial against the releases. Contact admission and in-game playback were not tested here.

## Shared SP bounce and broken state

Source review on 2026-12-16 covers the two lookup decisions. Both Raven releases (JK2 `85f5846`, JK3 `d71d53e`) agree with their first OpenJK imports and OpenJK `260c59c2` in both function bodies.

- `saber.bounce`. Raven reads the current move’s starting quadrant in `PM_SaberBounceForAttack`. JKX reads it in [Bounce](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Bounce") or from the captured swing in [ResolveContacts](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ResolveContacts"). The seven contiguous quadrants BR through BL index the seven recoil moves in the same order. Bottom also selects BR. Invalid directions return `LS_NONE`. This covers the directional lookup only. The caller decides whether a clash requests it.
- `saber.broken-state` (M020). Both SP versions test two inclusive ranges. The last V move immediately precedes the first H move in both retail headers and JKX. The combined interval therefore admits exactly the same named moves. K moves remain outside. JKX player and Jedi callers consult the predicate during attack and guard decisions. This establishes predicate equivalence independently of differences in the surrounding state machines.

The existing native SaberSweepTest executable passed its eight recoil cases and broken-range boundary checks. No new in-game observation is claimed.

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

ReadHeldMove uses the predicted source strike to distinguish a corrected bounce quadrant from a stale unrelated attack. The mutual guard fixture also checks that no expired speculative return survives a correction. See [measurements](jkx-mp-sourcemap.md#clash-return-ownership).

## Owner correction during return

The network owner can receive the authoritative start of a matching recovery after predicting a later start. Retiming the current pose preserves the blend. The simultaneous medium case converged at 50 ms. See [the unqualified expired case](jkx-mp-sourcemap.md#recoil-reconciliation).

## JK2MP strikes against a busy blade

Raven w_saber.c CheckSaberDamage sets BLOCKED_ATK_BOUNCE on the attacking blade below strong style even when WP_SaberCanBlock does not start a parry. After the lock attempt, damage above five against defense at or below attack style also gives the other wielder a 300 ms attack wound. ResolveContacts now collects both strike reactions after PrepareSaberDamage, then binds each striking owner once. Ordinary body parries retain their own recoil rule. Ready and transition poses do not gain a fabricated strike. The client predicts its own interception. The server owns opposing wounds and paired locks. See [multiplayer evidence](jkx-mp-sourcemap.md#simultaneous-medium-cuts).

## JK2MP aerial selection

PM_CheckJump in bg_pmove.c allows an active basic strike under 500 ms to become a medium flip or a forward strong leap. PM_SaberAttackForMovement in bg_saber.c also permits a rising forward medium flip. JKX uses the native player jump and hull query, selecting the flip variant deterministically from the command. The staged aerial probes exercised both flip clips, strong leap and ordinary overhead fallback. See [measurements](jkx-mp-sourcemap.md#jk2mp-aerial-attacks).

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

Raven PM_WeaponLightsaber, saberFirstThrown and saberBackToOwner map to [saberThrow_t](../../src/game/jkx/mp/SaberThrow.h) and [RunSaberThrow](../../src/game/jkx/mp/Player.cpp). The launch costs 20 Force. The hilt uses the animated hand, command aim and native world traces. The server owns player contact, a 500 ms wound deadline and the 30-point damage request. BlockThrownSaber maps the thrown branch of WP_SaberCanBlock and WP_SaberBlockNonRandom to the held controller. MP parries use the 150 ms SABER_BLOCK_DUR. [Loopback evidence and open cases](jkx-mp-sourcemap.md) cover authoritative guard choice and the matching defender torso clip. QueueNetworkGuard and PresentNetworkGuard handle an expired pose without replaying the server contact. Academy requires separate saber configuration and per-blade activation rules.

## JK2MP style cycling

Cmd_SaberAttackCycle_f and WP_SaberPositionUpdate map to saberStyle_t and PredictImpulse. A second request advances the queue. The draw level changes immediately and execution waits for recovery. The --styles two-client run observed BOTH_A2__R__L, BOTH_A3__R__L and BOTH_A1__R__L in order at all endpoints. The follow-up [MP trace](jkx-mp-sourcemap.md) verifies one primary strike and windup per style after separating reliable toggle acknowledgment from attack time. ReadHeldMove checks recovery against local presentation time for the owner and server time for observers. The fixture uses _impulse59 and leaves SP saberStyle and interactive bindings unchanged.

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
| Who decides to attack? | [`PM_WeaponLightsaber`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6704), [`Jedi_AttackDecide`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3500) | [`jkxWeaponSaber::AdvanceSaberAttack`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::AdvanceSaberAttack"), [`jkxJedi::AttackDecide`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::AttackDecide") |
| Who commits the move and animates it? | [`PM_SetSaberMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5716), [`PM_SaberAnimTransitionAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1679) | [`jkxSaberMoveController::MayStart`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::MayStart"), [`jkxSaberMoveController::BindPose`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::BindPose"), [`jkxSaberMoveController::Successor`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Successor") |
| Who decides to evade or counter? | [`Jedi_EvasionSaber`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2593), [`Jedi_SaberBlockGo`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1791) | [`jkxJedi::ReadIncomingSwing`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReadIncomingSwing"), [`jkxJedi::SaberBlockGo`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberBlockGo"), [`jkxJedi::CanCounter`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CanCounter") |
| Who decides whether a sweep hit, and how much damage to apply? | [`WP_SaberDamageTrace`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2517), [`WP_SaberDamageAdd`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L957), [`WP_SaberApplyDamage`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L746) | [`TraceSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp "TraceSaberDamage"), [`PrepareSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp "PrepareSaberDamage"), [`jkxSaberMoveController::ResolveContacts`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ResolveContacts") |
| Who owns a lock after blades meet? | [`WP_SabersCheckLock`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2078), [`PM_SaberLocked`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6426), [`PM_SaberLockBreak`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6307) | [`jkxSaberMoveController::BeginSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::BeginSaberLock"), [`jkxSaberMoveController::UpdateSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::UpdateSaberLock"), [`jkxSaberMoveController::BreakSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::BreakSaberLock") |
| What changes when the hilt leaves the hand? | [`WP_SaberLaunch`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4077), [`WP_RunSaber`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3923), [`WP_SaberCatch`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4233) | [`jkxWeaponSaber::LaunchSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::LaunchSaber"), [`jkxWeaponSaber::RunThrownSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::RunThrownSaber"), [`jkxJedi::UpdateThrownSaber`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateThrownSaber"), [`TraceSaberCatch`](../../src/game/jkx/weapon/SaberBlade.h "TraceSaberCatch") |
| Where does the rendered blade come from? | [`CG_DoSaber`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4190), [`CG_AddSaberBlade`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4405) | [`jkxSaberPresentation::Present`](../../src/game/jkx/weapon/SaberPresentation.cpp "jkxSaberPresentation::Present"), [`jkxSaberPresentation::PresentTrail`](../../src/game/jkx/weapon/SaberPresentation.cpp "jkxSaberPresentation::PresentTrail") |

## Following a swing through the state machine

1. **Request.** Outcast selects a direction from input or an NPC attack decision. In JKX the player weapon reads the user command; the NPC evaluates predicted reach, aggression, timers and the incoming swing in [Combat](../../src/game/jkx/ai/Jedi.cpp). An NPC can approach, evade or wait without requesting an attack. [UpdatePhase](../../src/game/jkx/ai/Jedi.cpp) consumes the surviving request.
2. **Commit.** A basic cut usually follows ready → directional start → strike. A held attack can chain through a quadrant transition into another strike; release normally leads through the authored return to ready. Specials, recoil and guard have their own successors. The [phase classifier](../../src/game/jkx/weapon/SaberMoveController.cpp) groups retail move IDs more coarsely than the individual Outcast predicates. The [successor function](../../src/game/jkx/weapon/SaberMoveController.cpp) consults the current row, requested quadrant, style and player/NPC intent.
3. **Interrupt.** [MayStart](../../src/game/jkx/weapon/SaberMoveController.cpp) distinguishes a predicted guard request, confirmed blade contact, a jump attack and a parry counter. Each has a different rule while a move is committed. A paired lock or a weapon hold also gates new requests. A legal selection still needs a playable actor animation.
4. **Resolve contact.** The player and NPC submit posed blades. [RunFrame](../../src/game/Game_local.cpp) resolves the submissions before servicing queued events. A sampled body hit, a guard intercept and a lock have different outcomes. In Outcast, [WP_SaberClearDamageForEntNum](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L716) can clear previously accumulated victim damage. [ClearDamageForEnt](../../src/game/jkx/weapon/SaberMoveController.cpp) removes the successfully parried victim from that pass before damage is applied. The remaining victims retain their own contact fractions.
5. **Leave the held state.** Thrown hilts have their own flight, drop, pickup and return paths on both actor types. Paired locks have two participants and their own frame progression and release. A camera flare or blade trail belongs to presentation and is insufficient evidence of health loss or a change of combat state.

## Reading the pairings

- **Data equivalence.** The move IDs in [wp_saber.h](../../references/OpenJK/codeJK2/game/wp_saber.h#L128) and [SaberMoveData.h](../../src/game/jkx/weapon/SaberMoveData.h) index the same move rows. Compare Outcast’s [move data](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L81) and [quadrant transitions](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L236) with the JKX [move data](../../src/game/jkx/weapon/SaberMoveData.cpp) and [transitions](../../src/game/jkx/weapon/SaberMoveData.cpp). The local [table check](../../tools/tests/saber_move_data.py) passed for all 118 move IDs and rows, all 64 transition cells, seven lock entries, 50 spin clips, 24 special-jump clips, 11 special-attack clips and 33 flip/roll poses. All 420 distinct move clips resolved for each of ten staged player/NPC declarations.
- **Functional correspondence.** A row identifies the owners of the same responsibility. Some retail routines split across player input, Jedi decisions, and the shared controller. A grouped row covers the combined responsibility. It does not imply identical branches, random draws, timing or physical results. In particular, JKX collects multiple wielder submissions and resolves contact after actor updates. Its posed triangles, Q4 physics and renderer are different implementations.
- **NPC scope.** All 55 Outcast AI_Jedi behavior definitions have a row. The additional local `DuelTraceEnabled` is instrumentation. Dispatch, pain from other actors, scripted changes, missile reflection, boss shields and NPC creation live outside AI_Jedi.cpp. Those files appear in the indexes too.
- **Presentation and adjacent behavior.** JKX’s blade halo and horizontal streak have no literal retail effect counterpart. Retail style cycling also crosses a configuration boundary in JKX: [the L binding](../../content/jkx/controls.cfg) changes `saberStyle`, while the weapon persists it. The shadowtrooper precache row is partial: the prior audit records the separate Force-crystal drop dependency. See the [Jedi evidence](jkx-sp-sourcemap.md#active-ai_jedi-source-inventory) and [held/thrown audit](jkx-sp-sourcemap.md#held-and-thrown-saber-gameplay-audit-2026-11-29) for tested behaviors and limits.

Held recoil is selected during contact resolution. The player weapon and Jedi consume the resulting move. The [walkway evidence](jkx-sp-sourcemap.md#contact-driven-recoil-2026-12-07) distinguishes the impact from the attack cooldown.

Combat now permits Hunt while falling, refreshes the native enemy position after CombatDistance and expires blocked timed strafes in ApplyStrafe. The [navigation checks](jkx-sp-sourcemap.md#jedi-combat-navigation-corrections-2026-12-07) separate observed decisions from the enemy-memory condition covered in the policy fixture.

The held contact resolver emits feedback for each intercepted pair independently of the selected defender pose. See the [contact fixture and Pit findings](jkx-sp-sourcemap.md#clash-feedback-and-paired-lock-evidence-2026-12-07).

The [held, lock and flight qualification](jkx-sp-sourcemap.md#held-saber-lock-and-flight-qualification-2026-12-07) identifies the measured lock plane, returning hilt impact and Galak shield cases, including the two antenna fixture gates.

## Functional crosswalk

Each ID links back from either definition index. Within the NPC rows, a function such as `Jedi_Move` contributes a route request while the JKX actor and native navigation carry it out. Pairings for Force powers cover the parts used by duelists.

### Move selection, animation and transitions

| ID | Outcast definition(s) | JKX implementation(s) |
|---|---|---|
| <a id="m001"></a>M001 | [`PM_WeaponLightsaber`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6704) | [`jkxWeaponSaber::State_Idle`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::State_Idle"), [`jkxWeaponSaber::State_Fire`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::State_Fire"), [`jkxWeaponSaber::AdvanceSaberAttack`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::AdvanceSaberAttack"), [`jkxSaberMoveController::MayStart`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::MayStart"), [`jkxSaberMoveController::Successor`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Successor"), [`jkxJedi::StartMove`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::StartMove") |
| <a id="m002"></a>M002 | [`PM_SetSaberMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5716), [`WP_SetSaberMove`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5134) | [`jkxSaberMoveController::SetSaberMove`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::SetSaberMove"), [`jkxSaberMoveController::BindPose`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::BindPose"), [`jkxSaberMoveController::PlaySwingSound`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::PlaySwingSound"), [`idPlayer::StartSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl "idPlayer::StartSaberAttackPose"), [`jkxJedi::StartMove`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::StartMove") |
| <a id="m003"></a>M003 | [`PM_NPCSaberAttackFromQuad`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5930) | [`jkxJedi::SaberAttackFromQuad`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberAttackFromQuad"), [`JediAttackFromQuad`](../../src/game/jkx/ai/JediTactics.h "JediAttackFromQuad") |
| <a id="m004"></a>M004 | [`PM_SaberMoveQuadrantForMovement`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6059), [`PM_SaberAttackForMovement`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1408) | [`AimedPlayerCut`](../../src/game/jkx/weapon/WeaponSaber.cpp "AimedPlayerCut"), [`jkxWeaponSaber::AdvanceSaberAttack`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::AdvanceSaberAttack"), [`jkxJedi::SaberAttackForMovement`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberAttackForMovement") |
| <a id="m005"></a>M005 | [`PM_AttackForEnemyPos`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1137) | [`AimedPlayerCut`](../../src/game/jkx/weapon/WeaponSaber.cpp "AimedPlayerCut"), [`jkxJedi::AttackForEnemyPos`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::AttackForEnemyPos") |
| <a id="m006"></a>M006 | [`PM_CheckEnemyInBack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1055), [`PM_PickBackStab`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1094) | [`PlayerRearAttack`](../../src/game/jkx/weapon/WeaponSaber.cpp "PlayerRearAttack"), [`JediPickBackStab`](../../src/game/jkx/ai/JediTactics.h "JediPickBackStab") |
| <a id="m007"></a>M007 | [`PM_SaberLungeAttackMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1320) | [`jkxWeaponSaber::SelectSpecial`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::SelectSpecial"), [`JediPositionalLunge`](../../src/game/jkx/ai/JediTactics.h "JediPositionalLunge") |
| <a id="m008"></a>M008 | [`PM_SaberJumpAttackMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1335) | [`StrongJumpAttack`](../../src/game/jkx/weapon/SaberOffense.h "StrongJumpAttack"), [`jkxJedi::CanStrongJump`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CanStrongJump") |
| <a id="m009"></a>M009 | [`PM_SaberFlipOverAttackMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1355) | [`FlipOverAttack`](../../src/game/jkx/weapon/SaberOffense.h "FlipOverAttack"), [`jkxJedi::ChooseFlipAttack`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ChooseFlipAttack"), [`FlipOverVelocity`](../../src/game/jkx/weapon/SaberOffense.h "FlipOverVelocity") |
| <a id="m010"></a>M010 | [`PM_SaberKataDone`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L989), [`PM_SaberAttackChainAngle`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L980) | [`jkxSaberMoveController::CanChain`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::CanChain"), [`jkxSaberMoveController::Successor`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Successor") |
| <a id="m011"></a>M011 | [`PM_SaberAnimTransitionAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1679), [`PM_SaberStartTransAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2112) | [`jkxSaberMoveController::Chain`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Chain"), [`jkxSaberMoveController::Start`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Start"), [`jkxSaberMoveController::Successor`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Successor") |
| <a id="m012"></a>M012 | [`PM_AttackMoveForQuad`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L866) | [`jkxSaberMoveController::AttackMoveForQuad`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::AttackMoveForQuad") |
| <a id="m013"></a>M013 | [`PM_PowerLevelForSaberAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L452), [`PM_AnimLevelForSaberAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L427) | [`PowerLevelForSaberAnim`](../../src/game/jkx/weapon/SaberOffense.h "PowerLevelForSaberAnim") |
| <a id="m014"></a>M014 | [`PM_VelocityForSaberMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L320), [`PM_VelocityForBlockedMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L393) | [`CutDisarmVelocity`](../../src/game/jkx/weapon/SaberMoveData.h "CutDisarmVelocity") |
| <a id="m015"></a>M015 | [`PM_InAnimForSaberMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L514) | [`jkxSaberMoveController::Clip`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Clip") |
| <a id="m016"></a>M016 | [`PM_TorsoAnimLightsaber`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2767), [`PM_TorsoAnimation`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L3015), [`PM_SetAnimFinal`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2221) | [`jkxSaberMoveController::BindPose`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::BindPose"), [`idPlayer::StartSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl "idPlayer::StartSaberAttackPose"), [`idPlayer::StopSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl "idPlayer::StopSaberAttackPose") |
| <a id="m017"></a>M017 | [`PM_InSpecialJump`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L455), [`PM_SpinningSaberAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4184), [`PM_SaberInSpecialAttack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L587) | [`InSpecialJump`](../../src/game/jkx/weapon/SaberOffense.h "InSpecialJump"), [`SpinningSaberAnim`](../../src/game/jkx/weapon/SaberOffense.h "SpinningSaberAnim"), [`SaberInSpecialAttack`](../../src/game/jkx/weapon/SaberOffense.h "SaberInSpecialAttack") |
| <a id="m018"></a>M018 | [`PM_SaberInIdle`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L574), [`PM_SaberInAttack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L606), [`PM_SaberInTransition`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L626), [`PM_SaberInStart`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L634), [`PM_SaberInReturn`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L642), [`PM_SaberInBounce`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L666), [`PM_SaberInDeflect`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L690), [`PM_SaberInParry`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L698), [`PM_SaberInKnockaway`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L706), [`PM_SaberInReflect`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L714), [`PM_SaberInSpecial`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L723) | [`jkxSaberMoveController::Phase`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Phase@1"), [`jkxSaberMoveController::Phase`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Phase@2") |
| <a id="m019"></a>M019 | [`PM_SaberInTransitionAny`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L650) | [`SaberInTransitionAny`](../../src/game/jkx/weapon/SaberMoveData.h "SaberInTransitionAny") |
| <a id="m020"></a>M020 | [`PM_SaberInBrokenParry`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L678) | [`SaberInBrokenParry`](../../src/game/jkx/weapon/SaberMoveData.h "SaberInBrokenParry") |
| <a id="m021"></a>M021 | [`PM_BrokenParryForAttack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L739), [`PM_BrokenParryForParry`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L774) | [`BrokenParryForParry`](../../src/game/jkx/weapon/SaberMoveData.h "BrokenParryForParry"), [ResolveContacts](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ResolveContacts") |
| <a id="m022"></a>M022 | [`PM_KnockawayForParry`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L810), [`WP_SaberKnockaway`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1429) | [`CanKnockAwaySP`](../../src/game/jkx/sp/weapon/SaberGuard.h "CanKnockAwaySP") |
| <a id="m023"></a>M023 | [`PM_SaberBounceForAttack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L836) | [`SaberBounceForAttack`](../../src/game/jkx/weapon/SaberMoveData.h "SaberBounceForAttack") |

### Blade sampling, defense, damage and locks

| ID | Outcast definition(s) | JKX implementation(s) |
|---|---|---|
| <a id="m024"></a>M024 | [`WP_SaberInitBladeData`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L406), [`WP_SaberUpdateOldBladeData`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L535) | [`jkxSaberMoveController::ClearBladeHistory`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ClearBladeHistory"), [`jkxSaberMoveController::SubmitBlade`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::SubmitBlade") |
| <a id="m025"></a>M025 | [`WP_SabersIntersect`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1032), [`WP_SabersDistance`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1150), [`WP_SabersIntersection`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1234) | [`SaberClosestPoints`](../../src/game/jkx/weapon/SaberSweep.h "SaberClosestPoints"), [`SaberIntercepts`](../../src/game/jkx/weapon/SaberSweep.h "SaberIntercepts"), [`HeldGuardsMeet`](../../src/game/jkx/weapon/SaberMoveController.cpp "HeldGuardsMeet"), [`SweepTrianglesMeet`](../../src/game/jkx/weapon/SaberSweep.h "SweepTrianglesMeet") |
| <a id="m026"></a>M026 | [`WP_SaberDamageTrace`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2517) | [`jkxWeaponSaber::TraceBlade`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::TraceBlade"), [`jkxJedi::UpdateBlade`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateBlade"), [`TraceSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp "TraceSaberDamage"), [`SampleMovingBlade`](../../src/game/jkx/weapon/SaberMoveController.cpp "SampleMovingBlade"), [`jkxSaberMoveController::ResolveContacts`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ResolveContacts") |
| <a id="m027"></a>M027 | [`WP_SaberDamageForTrace`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1453) | [`SaberDamageForTrace`](../../src/game/jkx/weapon/SaberMoveController.cpp "SaberDamageForTrace"), [`TraceSaberBody`](../../src/game/jkx/weapon/SaberModelTrace.h "TraceSaberBody"), [`AddSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp "AddSaberDamage") |
| <a id="m028"></a>M028 | [`WP_SaberDamageAdd`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L957) | [`AddSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp "AddSaberDamage"), [`TraceSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp "TraceSaberDamage") |
| <a id="m029"></a>M029 | [`WP_SaberApplyDamage`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L746) | [`PrepareSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp "PrepareSaberDamage"), [`ApplySaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp "ApplySaberDamage"), [`jkxSaberMoveController::ResolveContacts`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ResolveContacts") |
| <a id="m030"></a>M030 | [`WP_GetSaberDeflectionAngle`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L588) | [`DeflectionDot`](../../src/game/jkx/weapon/SaberMoveController.cpp "DeflectionDot"), [`DeflectionMove`](../../src/game/jkx/weapon/SaberMoveData.h "DeflectionMove"), [`DecideGuards`](../../src/game/jkx/weapon/SaberMoveController.cpp "DecideGuards") |
| <a id="m031"></a>M031 | [`WP_SaberParry`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2452) | [`DecideGuards`](../../src/game/jkx/weapon/SaberMoveController.cpp "DecideGuards"), [`jkxJedi::PlayBladeReaction`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayBladeReaction"), [`jkxWeaponSaber::PlayBladeReaction`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::PlayBladeReaction") |
| <a id="m032"></a>M032 | [`WP_BrokenParryKnockDown`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2483) | [`ParryKnockdown`](../../src/game/jkx/weapon/SaberMoveData.h "ParryKnockdown"), [`jkxJedi::PlayParryKnockdown`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayParryKnockdown"), [`jkxWeaponSaber::PlayParryKnockdown`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::PlayParryKnockdown") |
| <a id="m033"></a>M033 | [`WP_SaberDamageEffects`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1268) | [`jkxWeaponSaber::PresentContact`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::PresentContact"), [`PlaySaberEntitySparks`](../../src/game/jkx/weapon/SaberOffense.h "PlaySaberEntitySparks"), [`BladeClashEffect`](../../src/game/jkx/weapon/SaberPresentation.cpp "BladeClashEffect") |
| <a id="m034"></a>M034 | [`WP_SabersCheckLock`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2078) | [`LockLeadCut`](../../src/game/jkx/weapon/SaberLock.h "LockLeadCut"), [`LockForCut`](../../src/game/jkx/weapon/SaberLock.h "LockForCut"), [`GuardLockEligible`](../../src/game/jkx/weapon/SaberLock.h "GuardLockEligible"), [`jkxSaberMoveController::BeginSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::BeginSaberLock") |
| <a id="m035"></a>M035 | [`WP_SabersCheckLock2`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1863) | [`jkxSaberMoveController::BeginSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::BeginSaberLock"), [`AlignLock`](../../src/game/jkx/weapon/SaberMoveController.cpp "AlignLock"), [`LockPair`](../../src/game/jkx/weapon/SaberLock.h "LockPair"), [`LockClip`](../../src/game/jkx/weapon/SaberLock.h "LockClip") |
| <a id="m036"></a>M036 | [`PM_SetAnimFrame`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6109), [`PM_AdjustAnglesForSaberLock`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L342) | [`jkxSaberMoveController::ShowFrame`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ShowFrame"), [`AlignLock`](../../src/game/jkx/weapon/SaberMoveController.cpp "AlignLock") |
| <a id="m037"></a>M037 | [`PM_SaberLockAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3604) | [`jkxSaberMoveController::PlayingLock`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::PlayingLock") |
| <a id="m038"></a>M038 | [`PM_SaberLocked`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6426) | [`jkxSaberMoveController::UpdateSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::UpdateSaberLock"), [`jkxSaberMoveController::Pressure`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Pressure"), [`AdvanceLockFrame`](../../src/game/jkx/weapon/SaberLock.h "AdvanceLockFrame") |
| <a id="m039"></a>M039 | [`G_SaberLockStrength`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6406) | [`SaberLockStrength`](../../src/game/jkx/weapon/SaberMoveController.cpp "SaberLockStrength") |
| <a id="m040"></a>M040 | [`PM_SaberLockWinAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6133), [`PM_SaberLockLoseAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6199) | [`LockRelease`](../../src/game/jkx/weapon/SaberLock.h "LockRelease"), [`LockFinisher`](../../src/game/jkx/weapon/SaberLock.h "LockFinisher"), [`jkxSaberMoveController::PlayLockRelease`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::PlayLockRelease") |
| <a id="m041"></a>M041 | [`PM_SaberLockBreak`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6307) | [`jkxSaberMoveController::BreakSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::BreakSaberLock"), [`jkxSaberMoveController::PlayLockRelease`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::PlayLockRelease") |
| <a id="m042"></a>M042 | [`WP_SaberUpdate`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5140) | [`jkxWeaponSaber::TraceBlade`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::TraceBlade"), [`jkxJedi::UpdateBlade`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateBlade"), [`jkxSaberMoveController::ResolveContacts`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ResolveContacts") |

### Attachments, throw, return and projectile defense

| ID | Outcast definition(s) | JKX implementation(s) |
|---|---|---|
| <a id="m043"></a>M043 | [`WP_SetSaberModel`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L365), [`G_CreateG2AttachedWeaponModel`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L265) | [`jkxWeaponSaber::UpdateHandMount`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::UpdateHandMount"), [`jkxJedi::ReadBladeSocket`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReadBladeSocket"), [`jkxWeaponSaber::ReadBladeSocket`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::ReadBladeSocket"), [`ExportJK2JediHilts`](../../src/tools/q3converter/Q3Convert.cpp "ExportJK2JediHilts") |
| <a id="m044"></a>M044 | [`WP_SaberImpact`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3505) | [`jkx::HandleHiltImpact`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkx::HandleHiltImpact"), [`jkxSaberMoveController::SubmitThrow`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::SubmitThrow") |
| <a id="m045"></a>M045 | [`WP_SaberInFlightReflectCheck`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3654) | [`ResolveFlightMissiles`](../../src/game/jkx/weapon/SaberMoveController.cpp "ResolveFlightMissiles") |
| <a id="m046"></a>M046 | [`WP_RunSaber`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3923), [`WP_SaberThrow`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4364) | [`jkxWeaponSaber::RunThrownSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::RunThrownSaber"), [`jkxJedi::UpdateThrownSaber`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateThrownSaber") |
| <a id="m047"></a>M047 | [`WP_SaberLaunch`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4077) | [`jkxWeaponSaber::LaunchSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::LaunchSaber"), [`jkxJedi::SaberThrowButton`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberThrowButton"), [`ClearSaberLaunch`](../../src/game/jkx/weapon/SaberBlade.h "ClearSaberLaunch") |
| <a id="m048"></a>M048 | [`WP_SaberCatch`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4233) | [`TraceSaberCatch`](../../src/game/jkx/weapon/SaberBlade.h "TraceSaberCatch"), [`jkxWeaponSaber::ClearThrow`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::ClearThrow"), [`jkxJedi::ClearThrownSaber`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ClearThrownSaber") |
| <a id="m049"></a>M049 | [`WP_SaberReturn`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4281) | [`jkxWeaponSaber::ReturnSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::ReturnSaber"), [`jkxJedi::UpdateThrownSaber`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateThrownSaber") |
| <a id="m050"></a>M050 | [`WP_SaberDrop`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4303), [`WP_SaberLose`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4197) | [`jkxJedi::LoseHeldSaber`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::LoseHeldSaber"), [`jkxWeaponSaber::LoseHeldSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::LoseHeldSaber"), [`jkxWeaponSaber::DropHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::DropHilt"), [`jkxJedi::DropThrownHilt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::DropThrownHilt") |
| <a id="m051"></a>M051 | [`WP_SaberPull`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4345) | [`jkxJedi::UpdateDroppedHilt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateDroppedHilt"), [`jkxWeaponSaber::UpdateDroppedHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::UpdateDroppedHilt"), [`jkxJedi::RequestsHiltPickup`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RequestsHiltPickup") |
| <a id="m052"></a>M052 | [`WP_SaberFindEnemy`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3855), [`WP_SaberValidateEnemy`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3806), [`WP_SaberRateEnemy`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3844) | [`jkxWeaponSaber::ThrowTarget`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::ThrowTarget"), [`ThrownSaberEnemy`](../../src/game/jkx/weapon/SaberBlade.h "ThrownSaberEnemy") |
| <a id="m053"></a>M053 | [`WP_MissileBlockForBlock`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4580), [`WP_SaberBlockNonRandom`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4603), [`WP_SaberBlock`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4723) | [`jkxWeaponSaber::GuardBolt`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::GuardBolt"), [`TrySaberBoltParry`](../../src/game/ai/AI.h "TrySaberBoltParry"), [`jkxJedi::TrySaberBoltParry`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TrySaberBoltParry"), [`jkxSaberMoveController::Defense`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Defense") |
| <a id="m054"></a>M054 | [`WP_SaberStartMissileBlockCheck`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4824), [`G_ReflectMissile`](../../references/OpenJK/codeJK2/game/g_missile.cpp#L135) | [`idPlayer::TrySaberGuard`](../../src/game/jkx/weapon/PlayerSaber.inl "idPlayer::TrySaberGuard"), [`TrySaberBoltParry`](../../src/game/ai/AI.h "TrySaberBoltParry"), [`jkxJedi::TrySaberBoltParry`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TrySaberBoltParry"), [`jkxSaberMoveController::ReflectedBoltDirection`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ReflectedBoltDirection") |

### Presentation, wounds, player integration and actor dispatch

| ID | Outcast definition(s) | JKX implementation(s) |
|---|---|---|
| <a id="m055"></a>M055 | [`CG_SaberHumSoundForEnt`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4079), [`CG_StopWeaponSounds`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4116) | [`SaberHumSample`](../../src/game/jkx/weapon/SaberBlade.h "SaberHumSample"), [`UpdateHeldSaberHum`](../../src/game/jkx/weapon/SaberBlade.h "UpdateHeldSaberHum"), [`StopFlightSound`](../../src/game/jkx/weapon/SaberBlade.h "StopFlightSound") |
| <a id="m056"></a>M056 | [`CG_DoSaber`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4190), [`CG_AddSaberBlade`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4405) | [`jkxSaberPresentation::Present`](../../src/game/jkx/weapon/SaberPresentation.cpp "jkxSaberPresentation::Present"), [`jkxSaberPresentation::PresentTrail`](../../src/game/jkx/weapon/SaberPresentation.cpp "jkxSaberPresentation::PresentTrail"), [`PresentSaberBlade`](../../src/game/jkx/weapon/SaberBlade.h "PresentSaberBlade") |
| <a id="m057"></a>M057 | [`CG_CreateSaberMarks`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4287) | [`jkxSaberPresentation::PresentScorch`](../../src/game/jkx/weapon/SaberPresentation.cpp "jkxSaberPresentation::PresentScorch") |
| <a id="m058"></a>M058 | [`CG_CheckSaberInWater`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4373) | [`jkxWeaponSaber::AdjustSaberAttackStates`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::AdjustSaberAttackStates"), [`jkxWeaponSaber::PresentBlade`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::PresentBlade"), [`jkxJedi::ThinkNPC`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ThinkNPC") |
| <a id="m059"></a>M059 | [`CG_SaberClashFlare`](../../references/OpenJK/codeJK2/cgame/cg_view.cpp#L1511) | [`BladeClashEffect`](../../src/game/jkx/weapon/SaberPresentation.cpp "BladeClashEffect"), [`DrawBladeClash`](../../src/game/jkx/weapon/SaberPresentation.cpp "DrawBladeClash") |
| <a id="m060"></a>M060 | [`CG_AddViewWeapon`](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L895) | [`jkxWeaponSaber::PresentFirstPersonHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::PresentFirstPersonHilt") |
| <a id="m061"></a>M061 | [`CG_Limb`](../../references/OpenJK/codeJK2/cgame/cg_ents.cpp#L1875), [`G_Dismember`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L1780), [`LimbThink`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L1520) | [`jkxSeveredLimb::Detach`](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::Detach@1"), [`jkxSeveredLimb::Detach`](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::Detach@2"), [`jkxSeveredLimb::Think`](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::Think") |
| <a id="m062"></a>M062 | [`G_Dismemberable`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L2077), [`G_Dismemberable2`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L2129) | [`jkxSeveredLimb::CanSever`](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::CanSever") |
| <a id="m063"></a>M063 | [`G_GetHitLocFromSurfName`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L810) | [`jkxSeveredLimb::MapTraceSurfaces`](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::MapTraceSurfaces"), [`HumanoidHitWeight`](../../src/game/jkx/weapon/HitLocation.h "HumanoidHitWeight") |
| <a id="m064"></a>M064 | [`G_CheckForStrongAttackMomentum`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4183) | [`CheckForStrongAttackMomentum`](../../src/game/jkx/ai/JediTactics.h "CheckForStrongAttackMomentum") |
| <a id="m065"></a>M065 | [`PlayerPain`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4213) | [`jkxWeaponSaber::PlayerPain`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::PlayerPain") |
| <a id="m066"></a>M066 | [`G_ChooseLookEnemy`](../../references/OpenJK/codeJK2/game/g_active.cpp#L305) | [`UpdatePlayerLookEnemy`](../../src/game/jkx/weapon/WeaponSaber.cpp "UpdatePlayerLookEnemy") |
| <a id="m067"></a>M067 | [`PM_AdjustAnglesForSpinningFlip`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L215) | [`jkxJedi::UpdateSpinFlip`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateSpinFlip"), [`jkxJedi::ApplySpecialMoveDelta`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ApplySpecialMoveDelta") |
| <a id="m068"></a>M068 | [`PM_AdjustAnglesForBackAttack`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L302) | [`jkxJedi::RearAttackWatchPoint`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RearAttackWatchPoint") |
| <a id="m069"></a>M069 | [`PM_CheckJump`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L600), [`PM_GetLandingAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2293) | [`SelectRisingPose`](../../src/game/jkx/sp/ForceJump.inl "SelectRisingPose"), [`ExtendForceJump`](../../src/game/jkx/sp/ForceJump.inl "ExtendForceJump"), [`LandFromJump`](../../src/game/jkx/sp/ForceJump.inl "LandFromJump"), [`UpdateAcrobatics`](../../src/game/jkx/sp/ForceJump.inl "UpdateAcrobatics") |
| <a id="m070"></a>M070 | [`PM_ForceJumpAnimForJumpAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2810), [`PM_JumpForDir`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L543) | [`DirectionalJumpClip`](../../src/game/jkx/gamesys/Jump.h "DirectionalJumpClip"), [`SelectRisingPose`](../../src/game/jkx/sp/ForceJump.inl "SelectRisingPose") |
| <a id="m071"></a>M071 | [`PM_AdjustAngleForWallRun`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L111) | [`UpdateAcrobatics`](../../src/game/jkx/sp/ForceJump.inl "UpdateAcrobatics"), [`jkxJedi::UpdateWallRun`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateWallRun") |
| <a id="m072"></a>M072 | [`PM_BeginWeaponChange`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5508), [`PM_FinishWeaponChange`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5596) | [`jkxWeaponSaber::State_Raise`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::State_Raise"), [`jkxWeaponSaber::State_Lower`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::State_Lower") |
| <a id="m073"></a>M073 | [`Q3_SetSaberActive`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L6258) | [`jkxJedi::IgniteBlade`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::IgniteBlade"), [`jkxWeaponSaber::ToggleSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::ToggleSaber"), [`ToggleSaber`](../../src/game/Weapon.h "ToggleSaber") |
| <a id="m074"></a>M074 | [`Svcmd_SaberAttackCycle_f`](../../references/OpenJK/codeJK2/game/g_svcmds.cpp#L298) | [`jkxWeaponSaber::StorePlayerStyle`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::StorePlayerStyle"), [`jkxWeaponSaber::RestorePlayerStyle`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::RestorePlayerStyle") |
| <a id="m075"></a>M075 | [`SP_NPC_Luke`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1766), [`SP_NPC_Desann`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1850), [`SP_NPC_Tavion`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1796), [`SP_NPC_Reborn`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2331), [`SP_NPC_ShadowTrooper`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2368), [`SP_NPC_Jedi`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1901) | [`ExportJK2Duelist`](../../src/tools/q3converter/Q3Convert.cpp "ExportJK2Duelist"), [`jkxJedi::Spawn`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Spawn") |
| <a id="m076"></a>M076 | [`NPC_RunBehavior`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1622), [`NPC_ExecuteBState`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1775) | [`jkxJedi::ThinkNPC`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ThinkNPC") |
| <a id="m077"></a>M077 | [`NPC_SetMiscDefaultData`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L191), [`Jedi_ClearTimers`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L112) | [`jkxJedi::Spawn`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Spawn"), [`jkxJedi::Event_PostSpawn`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Event_PostSpawn") |

### Jedi decisions, squad-independent movement and reactions

| ID | Outcast definition(s) | JKX implementation(s) |
|---|---|---|
| <a id="m078"></a>M078 | [`NPC_ShadowTrooper_Precache`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L105) | [`ExportJK2Duelist`](../../src/tools/q3converter/Q3Convert.cpp "ExportJK2Duelist"), [`jkxJedi::SetCloaked`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SetCloaked") |
| <a id="m079"></a>M079 | [`Jedi_PlayBlockedPushSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L137) | [`jkxJedi::PlayThrowResistance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayThrowResistance") |
| <a id="m080"></a>M080 | [`Jedi_PlayDeflectSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L150) | [`jkxJedi::PlayDeflectSound`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayDeflectSound") |
| <a id="m081"></a>M081 | [`NPC_Jedi_PlayConfusionSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L163) | [`jkxNPC::ResistMindTrick`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ResistMindTrick") |
| <a id="m082"></a>M082 | [`Jedi_Cloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L182), [`Jedi_Decloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L197) | [`jkxJedi::SetCloaked`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SetCloaked") |
| <a id="m083"></a>M083 | [`Jedi_CheckCloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L211) | [`jkxJedi::CheckCloak`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckCloak") |
| <a id="m084"></a>M084 | [`Jedi_Aggression`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L234) | [`jkxJedi::Aggression`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Aggression") |
| <a id="m085"></a>M085 | [`Jedi_AggressionErosion`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L271) | [`JediRoamAggression`](../../src/game/jkx/ai/JediRoam.h "JediRoamAggression"), [`jkxJedi::UpdateGloat`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateGloat") |
| <a id="m086"></a>M086 | [`NPC_Jedi_RateNewEnemy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L296) | [`jkxJedi::RateNewEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RateNewEnemy") |
| <a id="m087"></a>M087 | [`Jedi_BattleTaunt`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L339) | [`jkxJedi::BattleTaunt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::BattleTaunt") |
| <a id="m088"></a>M088 | [`Jedi_ClearPathToSpot`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L379) | [`jkxJedi::ClearPathToSpot`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ClearPathToSpot") |
| <a id="m089"></a>M089 | [`NPC_MoveDirClear`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L437) | [`jkxJedi::StrafeDestination`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::StrafeDestination"), [`jkxJedi::ClearPathToSpot`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ClearPathToSpot") |
| <a id="m090"></a>M090 | [`Jedi_HoldPosition`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L558), [`Jedi_Move`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L577), [`Jedi_Hunt`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L609) | [`jkxJedi::Hunt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Hunt"), [`jkxJedi::MoveToEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::MoveToEnemy"), [`jkxJedi::TryJumpChase`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TryJumpChase") |
| <a id="m091"></a>M091 | [`Jedi_Retreat`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L656), [`Jedi_Advance`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L668) | [`jkxJedi::TryFootwork`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TryFootwork") |
| <a id="m092"></a>M092 | [`Jedi_Strafe`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1098) | [`jkxJedi::RequestStrafe`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RequestStrafe"), [`jkxJedi::ApplyStrafe`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ApplyStrafe") |
| <a id="m093"></a>M093 | [`Jedi_AdjustSaberAnimLevel`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L682), [`Jedi_CheckDecreaseSaberAnimLevel`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L751) | [`jkxJedi::AdjustSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::AdjustSaberAnimLevel"), [`jkxJedi::CheckDecreaseSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckDecreaseSaberAnimLevel") |
| <a id="m094"></a>M094 | [`Jedi_CombatDistance`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L768) | [`jkxJedi::CombatDistance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CombatDistance"), [`jkxJedi::Combat`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Combat"), [`jkxJedi::EnemyDistance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::EnemyDistance"), [`jkxJedi::TryFootwork`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TryFootwork") |
| <a id="m095"></a>M095 | [`Jedi_SetEnemyInfo`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2965) | [`PredictedEnemyPosition`](../../src/game/jkx/ai/Jedi.cpp "PredictedEnemyPosition"), [`jkxJedi::EnemyDistance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::EnemyDistance") |
| <a id="m096"></a>M096 | [`Jedi_FaceEnemy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2998) | [`jkxJedi::FaceDuelOpponent`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::FaceDuelOpponent") |
| <a id="m097"></a>M097 | [`Jedi_DebounceDirectionChanges`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3052), [`Jedi_TimersApply`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3183) | [`jkxJedi::TimersApply`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TimersApply"), [`jkxJedi::TryFootwork`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TryFootwork"), [`jkxJedi::ApplyStrafe`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ApplyStrafe") |
| <a id="m098"></a>M098 | [`Jedi_CombatTimersUpdate`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3237) | [`jkxJedi::CombatTimersUpdate`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CombatTimersUpdate"), [`jkxJedi::ConsumeSaberEvents`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ConsumeSaberEvents"), [`jkxJedi::Aggression`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Aggression") |
| <a id="m099"></a>M099 | [`Jedi_DodgeEvasion`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1188) | [`jkxJedi::DodgeEvasion`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::DodgeEvasion") |
| <a id="m100"></a>M100 | [`Jedi_CheckFlipEvasions`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1370) | [`jkxJedi::EvasionJumpClear`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::EvasionJumpClear"), [`jkxJedi::JumpOffRunningWall`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::JumpOffRunningWall"), [`JediWallMove`](../../src/game/jkx/ai/JediTactics.h "JediWallMove"), [`JediButterfly`](../../src/game/jkx/ai/JediTactics.h "JediButterfly") |
| <a id="m101"></a>M101 | [`Jedi_ReCalcParryTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1611) | [`jkxJedi::SetDefenseTimers`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SetDefenseTimers"), [`JediReCalcParryTime`](../../src/game/jkx/ai/JediTactics.h "JediReCalcParryTime") |
| <a id="m102"></a>M102 | [`Jedi_QuickReactions`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1749) | [`jkxJedi::QuickReactions`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::QuickReactions") |
| <a id="m103"></a>M103 | [`Jedi_SaberBusy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1761) | [`JediSaberBusy`](../../src/game/jkx/ai/JediTactics.h "JediSaberBusy") |
| <a id="m104"></a>M104 | [`Jedi_SaberBlockGo`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1791), [`Jedi_SaberBlock`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2369) | [`jkxJedi::SaberBlockGo`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberBlockGo"), [`jkxJedi::ReadIncomingSwing`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReadIncomingSwing") |
| <a id="m105"></a>M105 | [`Jedi_EvasionSaber`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2593) | [`jkxJedi::EvasionSaber`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::EvasionSaber"), [`jkxJedi::SaberBlockGo`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberBlockGo") |
| <a id="m106"></a>M106 | [`Jedi_FindEnemyInCone`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2888) | [`FindEnemyInCone`](../../src/game/jkx/weapon/SaberMoveController.cpp "FindEnemyInCone") |
| <a id="m107"></a>M107 | [`Jedi_CombatIdle`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3437) | [`jkxJedi::CombatIdle`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CombatIdle") |
| <a id="m108"></a>M108 | [`Jedi_AttackDecide`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3500) | [`jkxJedi::AttackDecide`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::AttackDecide"), [`jkxJedi::CanCounter`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CanCounter") |
| <a id="m109"></a>M109 | [`Jedi_CheckEnemyMovement`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4066) | [`jkxJedi::CheckEnemyMovement`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckEnemyMovement") |
| <a id="m110"></a>M110 | [`Jedi_Jump`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3634), [`Jedi_TryJump`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3880), [`Jedi_Jumping`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4017), [`Jedi_CheckJumps`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4186) | [`jkxJedi::TryJumpChase`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TryJumpChase"), [`jkxJedi::JumpTrajectoryClear`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::JumpTrajectoryClear"), [`jkxJedi::JumpWithClearance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::JumpWithClearance"), [`jkxJedi::ApplyJumpCommand`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ApplyJumpCommand"), [`jkxJedi::Jumping`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Jumping") |
| <a id="m111"></a>M111 | [`Jedi_Combat`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4299), [`Jedi_Attack`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4959), [`NPC_BSJedi_Default`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L5231) | [`jkxJedi::Combat`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Combat"), [`jkxJedi::ThinkNPC`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ThinkNPC"), [`jkxJedi::ReconsiderEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReconsiderEnemy") |
| <a id="m112"></a>M112 | [`NPC_Jedi_Pain`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4498) | [`jkxJedi::Pain`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Pain"), [`jkxJedi::ReactToPainSource`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReactToPainSource"), [`jkxJedi::CheckPainActions`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckPainActions") |
| <a id="m113"></a>M113 | [`Jedi_CheckDanger`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4579), [`Jedi_Patrol`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4691) | [`jkxJedi::CheckForEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckForEnemy"), [`jkxJedi::ReconsiderEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReconsiderEnemy") |
| <a id="m114"></a>M114 | [`Jedi_CheckAmbushPlayer`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4599), [`Jedi_WaitingAmbush`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4677) | [`jkxJedi::CheckAmbushPlayer`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckAmbushPlayer") |
| <a id="m115"></a>M115 | [`Jedi_Ambush`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4666) | [`jkxJedi::ReleaseCeilingHold`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReleaseCeilingHold") |
| <a id="m116"></a>M116 | [`Jedi_CanPullBackSaber`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4845) | [`jkxJedi::RequestsHiltPickup`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RequestsHiltPickup"), [`jkxJedi::UpdateDroppedHilt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateDroppedHilt"), [`jkxWeaponSaber::UpdateDroppedHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::UpdateDroppedHilt") |
| <a id="m117"></a>M117 | [`NPC_BSJedi_FollowLeader`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4872) | [`jkxJedi::FindFollowerEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::FindFollowerEnemy"), [`jkxJedi::FollowLeaderJump`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::FollowLeaderJump") |

### Force interactions during duels

| ID | Outcast definition(s) | JKX implementation(s) |
|---|---|---|
| <a id="m118"></a>M118 | [`WP_ResistForcePush`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5431), [`WP_ForceKnockdown`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5491) | [`jkxJedi::ResistJediThrow`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ResistJediThrow"), [`jkxJedi::PlayThrowResistance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayThrowResistance"), [`jkxJedi::ReceiveForceThrow`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReceiveForceThrow") |
| <a id="m119"></a>M119 | [`G_Throw`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L308), [`ForceThrow`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5605) | [`ForceThrow`](../../src/game/jkx/sp/force/Throw.inl "ForceThrow"), [`jkxNPC::ApplyThrowVelocity`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ApplyThrowVelocity"), [`jkxJedi::ReceiveForceThrow`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReceiveForceThrow") |
| <a id="m120"></a>M120 | [`ForceSpeed`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6557) | [`ForceSpeedScale`](../../src/game/jkx/force/Speed.h "ForceSpeedScale"), [`PlayerForceTimeScale`](../../src/game/jkx/weapon/ForceSpeed.h "PlayerForceTimeScale") |
| <a id="m121"></a>M121 | [`ForceHeal`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6583) | [`idPlayer::UpdateJK2ForceHeal`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::UpdateJK2ForceHeal"), [`idPlayer::ForceHeal`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::ForceHeal") |
| <a id="m122"></a>M122 | [`ForceTelepathy`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6710), [`WP_CheckBreakControl`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6669) | [`idPlayer::ForceTelepathy`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::ForceTelepathy"), [`jkxNPC::ResistMindTrick`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ResistMindTrick") |
| <a id="m123"></a>M123 | [`ForceGrip`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6894) | [`idPlayer::UpdateJK2ForceGrip`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::UpdateJK2ForceGrip"), [`UpdateGripHold`](../../src/game/jkx/sp/weapon/ForceGrip.h "UpdateGripHold"), [`jkxJedi::BreakGrip`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::BreakGrip") |
| <a id="m124"></a>M124 | [`ForceLightning`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7112), [`ForceLightningDamage`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7166), [`ForceShootLightning`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7264) | [`idPlayer::UpdateJK2ForceLightning`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::UpdateJK2ForceLightning"), [`ForceLightningDamage`](../../src/game/jkx/sp/weapon/ForceLightning.h "ForceLightningDamage"), [`ShootNarrowLightning`](../../src/game/jkx/sp/weapon/ForceLightning.h "ShootNarrowLightning"), [`ShootWideLightning`](../../src/game/jkx/sp/weapon/ForceLightning.h "ShootWideLightning") |
| <a id="m125"></a>M125 | [`ForceJumpCharge`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7405), [`WP_GetVelocityForForceJump`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7440), [`ForceJump`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7510) | [`ExtendForceJump`](../../src/game/jkx/sp/ForceJump.inl "ExtendForceJump"), [`jkxJedi::JumpWithClearance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::JumpWithClearance") |
| <a id="m126"></a>M126 | [`WP_ForcePowerStart`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7662), [`WP_ForcePowerStop`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7790), [`WP_ForcePowerRun`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7968), [`WP_ForcePowersUpdate`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L8324) | [`jkxJedi::StartForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::StartForcePower"), [`jkxJedi::EndForceChannel`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::EndForceChannel"), [`jkxJedi::UpdateForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateForcePower"), [`idPlayer::UpdateJK2ForceBinding`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::UpdateJK2ForceBinding") |
| <a id="m127"></a>M127 | [`PM_ForceJumpingUp`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L489), [`PM_CrashLand`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2514) | [`ExtendForceJump`](../../src/game/jkx/sp/ForceJump.inl "ExtendForceJump"), [`LandFromJump`](../../src/game/jkx/sp/ForceJump.inl "LandFromJump") |
| <a id="m128"></a>M128 | [`PM_InKnockDown`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3699), [`PM_InKnockDownOnGround`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3716), [`PM_CrouchGetup`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3754), [`PM_GettingUpFromKnockDown`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3785) | [`KnockdownRecovery`](../../src/game/jkx/weapon/SaberMoveData.h "KnockdownRecovery"), [`UpdateParryFall`](../../src/game/jkx/weapon/WeaponSaber.cpp "UpdateParryFall") |
| <a id="m129"></a>M129 | [`PM_CheckForceUseButton`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L8393) | [`idPlayer::UseJK2ForceBinding`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::UseJK2ForceBinding"), [`idPlayer::ReleaseJK2ForceBinding`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::ReleaseJK2ForceBinding") |
| <a id="m130"></a>M130 | [`PM_AdjustAttackStates`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L8543) | [`jkxWeaponSaber::AdjustSaberAttackStates`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::AdjustSaberAttackStates") |
| <a id="m131"></a>M131 | [`WP_ForcePowerRegenerate`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7615) | [`idPlayer::Move`](../../src/game/Player.cpp "idPlayer::Move"), [`jkxJedi::UpdateForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateForcePower") |
| <a id="m132"></a>M132 | [`WP_ForcePowerDrain`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7639) | [`SpendSaberThrowForce`](../../src/game/jkx/weapon/WeaponSaber.cpp "SpendSaberThrowForce"), [`ExtendForceJump`](../../src/game/jkx/sp/ForceJump.inl "ExtendForceJump"), [`jkxJedi::UpdateForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateForcePower") |

### Other NPCs, missiles, level entities and HUD

| ID | Outcast definition(s) | JKX implementation(s) |
|---|---|---|
| <a id="m133"></a>M133 | [`NPC_CheckEnemyStealth`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L501) | [`jkxNPC::CheckEnemyStealth`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::CheckEnemyStealth") |
| <a id="m134"></a>M134 | [`NPC_BSST_Attack`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L2399), [`NPC_BSEmplaced`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1656) | [`jkxNPC::EnemyInSaberDuel`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::EnemyInSaberDuel"), [`jkxNPC::InfantryShotAvailable`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::InfantryShotAvailable") |
| <a id="m135"></a>M135 | [`NPC_Surrender`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1333), [`NPC_CheckSurrender`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1357) | [`SurrenderToOpponent`](../../src/game/jkx/ai/SquadTactics.h "SurrenderToOpponent"), [`jkxStormtrooper::CheckSurrender`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::CheckSurrender"), [`CanYieldWeapon`](../../src/game/jkx/ai/SquadTactics.h "CanYieldWeapon") |
| <a id="m136"></a>M136 | [`AI_ValidateGroupMember`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L324), [`AI_RefreshGroup`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L709) | [`AllowsSquadWeapon`](../../src/game/jkx/ai/SquadTactics.h "AllowsSquadWeapon"), [`EnemyMorale`](../../src/game/jkx/ai/SquadTactics.h "EnemyMorale") |
| <a id="m137"></a>M137 | [`ST_Commander`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1715) | [`jkxNPC::AssignManeuver`](../../src/game/jkx/ai/Squad.cpp "jkxNPC::AssignManeuver"), [`UnderFirePointFlags`](../../src/game/jkx/ai/SquadTactics.h "UnderFirePointFlags"), [`EnemyMorale`](../../src/game/jkx/ai/SquadTactics.h "EnemyMorale") |
| <a id="m138"></a>M138 | [`NPC_BSFollowLeader`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L543) | [`jkxJedi::FindFollowerEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::FindFollowerEnemy"), [`jkxJedi::FollowLeaderJump`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::FollowLeaderJump") |
| <a id="m139"></a>M139 | [`CG_DrawHUD`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L748), [`CG_DrawAmmo`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L344) | [`DrawClassicHud`](../../src/game/jkx/hud/ClassicHud.cpp "jkxClassicHud::DrawClassicHud") |
| <a id="m140"></a>M140 | [`G_MissileImpact`](../../references/OpenJK/codeJK2/game/g_missile.cpp#L550), [`G_RunMissile`](../../references/OpenJK/codeJK2/game/g_missile.cpp#L1166) | [`idProjectile::Collide`](../../src/game/Projectile.cpp "idProjectile::Collide@2"), [`idProjectile::RedirectSaberBolt`](../../src/game/Projectile.cpp "idProjectile::RedirectSaberBolt") |
| <a id="m141"></a>M141 | [`G_Damage`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4794) | [`idPlayer::DamageAtContact`](../../src/game/Player.cpp "idPlayer::DamageAtContact"), [`ApplySaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp "ApplySaberDamage"), [`SaberDamage`](../../src/game/jkx/sp/ai/GalakShield.h "SaberDamage") |
| <a id="m142"></a>M142 | [`SP_func_breakable`](../../references/OpenJK/codeJK2/game/g_breakable.cpp#L382) | [`PrepareCampaignRunners`](../../src/tools/q3converter/Q3Convert.cpp "PrepareCampaignRunners"), [`WriteMap`](../../src/tools/q3converter/Q3Map.cpp "WriteMap") |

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

Field and local names follow their stored values. `saberAttackChainCount` counts successive attacks; `saberLockTime` is an absolute deadline. `dirInc` is the swing sampling increment and `tipDmgMod` scales a tip sample. JKX keeps separate fields for Q4 animation timestamps and per-pass collision fractions. See the [sourcemap audit](jkx-sp-sourcemap.md#held-and-thrown-saber-gameplay-audit-2026-11-29) for the earlier spelling of renamed symbols.

## JKX definition index

### [src/framework/UsercmdGen.cpp](../../src/framework/UsercmdGen.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`idUsercmdGenLocal::CmdButtons`](../../src/framework/UsercmdGen.cpp) | — |
| — | [`idUsercmdGenLocal::MakeCurrent`](../../src/framework/UsercmdGen.cpp) | — |
| — | [`idUsercmdGenLocal::TriggerImpulse`](../../src/framework/UsercmdGen.cpp) | — |

### [src/framework/UsercmdGen.h](../../src/framework/UsercmdGen.h)

Declaration, data table or other file-level reference.

### [src/game/Actor.cpp](../../src/game/Actor.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`UsesGroundGait`](../../src/game/Actor.cpp "UsesGroundGait") | — |
| — | [`idActor::Teleport`](../../src/game/Actor.cpp "idActor::Teleport") | — |
| — | [`idActor::UpdateAnimState`](../../src/game/Actor.cpp "idActor::UpdateAnimState") | — |
| — | [`idActor::Damage`](../../src/game/Actor.cpp "idActor::Damage") | — |

### [src/game/Entity.cpp](../../src/game/Entity.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`idEntity::Event_SetWorldOrigin`](../../src/game/Entity.cpp "idEntity::Event_SetWorldOrigin") | — |
| — | [`idEntity::Event_SetOrigin`](../../src/game/Entity.cpp "idEntity::Event_SetOrigin") | — |

### [src/game/Game_local.cpp](../../src/game/Game_local.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`idGameLocal::SaveGame`](../../src/game/Game_local.cpp "idGameLocal::SaveGame") | Calls [`jkxWeaponSaber::StorePlayerStyle`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::StorePlayerStyle") |
| — | [`idGameLocal::InitFromSaveGame`](../../src/game/Game_local.cpp "idGameLocal::InitFromSaveGame") | — |
| — | [`idGameLocal::MenuFrame`](../../src/game/Game_local.cpp "idGameLocal::MenuFrame") | Calls [`jkxSaberMoveController::ResolveContacts`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ResolveContacts") |
| — | [`idGameLocal::RunFrame`](../../src/game/Game_local.cpp "idGameLocal::RunFrame") | Calls [`jkxSaberMoveController::ResolveContacts`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ResolveContacts") |
| — | [`idGameLocal::RadiusDamage`](../../src/game/Game_local.cpp "idGameLocal::RadiusDamage") | — |
| — | [`idGameLocal::HitScan`](../../src/game/Game_local.cpp "idGameLocal::HitScan") | Calls [`jkxJedi::DodgeEvasion`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::DodgeEvasion") |

### [src/game/Player.cpp](../../src/game/Player.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`IsJK2ForceWorld`](../../src/game/Player.cpp "IsJK2ForceWorld") | — |
| — | [`FindForceBinding`](../../src/game/jkx/gamesys/ForceBindings.h "FindForceBinding") | — |
| — | [`GetForcePower`](../../src/game/jkx/gamesys/ForceBindings.h "GetForcePower") | — |
| — | [`GetForcePowerRegenDebounceTime`](../../src/game/Player.cpp "GetForcePowerRegenDebounceTime") | — |
| — | [`ForceThrowable`](../../src/game/jkx/sp/force/Throw.inl "ForceThrowable") | — |
| — | [`ApplyForceThrow`](../../src/game/jkx/sp/force/Throw.inl "ApplyForceThrow") | Calls [`jkxJedi::ReceiveForceThrow`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReceiveForceThrow") |
| — | [`CanUseJK2Force`](../../src/game/jkx/sp/force/Throw.inl "CanUseJK2Force") | — |
| — | [`StartJK2ForceGesture`](../../src/game/jkx/sp/force/Throw.inl "StartJK2ForceGesture") | — |
| — | [`ForceThrow`](../../src/game/jkx/sp/force/Throw.inl "ForceThrow") | [M119](#m119) · Retained · SDK integration |
| — | [`idPlayer::SetWeapon`](../../src/game/Player.cpp "idPlayer::SetWeapon") | — |
| — | [`idPlayer::Save`](../../src/game/Player.cpp "idPlayer::Save") | — |
| — | [`idPlayer::Restore`](../../src/game/Player.cpp "idPlayer::Restore") | — |
| — | [`idPlayer::SavePersistantInfo`](../../src/game/Player.cpp "idPlayer::SavePersistantInfo") | Calls [`jkxWeaponSaber::StorePlayerStyle`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::StorePlayerStyle") |
| — | [`idPlayer::RestorePersistantInfo`](../../src/game/Player.cpp "idPlayer::RestorePersistantInfo") | Calls [`jkxWeaponSaber::RestorePlayerStyle`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::RestorePlayerStyle") |
| — | [`WeaponHudIcon`](../../src/game/jkx/hud/ClassicHud.cpp "jkxClassicHud::WeaponHudIcon") | — |
| — | [`idPlayer::Reload`](../../src/game/Player.cpp "idPlayer::Reload") | — |
| — | [`idPlayer::PerformImpulse`](../../src/game/Player.cpp "idPlayer::PerformImpulse") | Calls [`idPlayer::ForceHeal`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::ForceHeal"), [`ForceThrow`](../../src/game/jkx/sp/force/Throw.inl "ForceThrow"), [`idPlayer::ForceTelepathy`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::ForceTelepathy") |
| — | [`idPlayer::BodyLegClip`](../../src/game/jkx/gamesys/PlayerAnimation.inl "idPlayer::BodyLegClip") | — |
| — | [`idPlayer::UpdateAnimState`](../../src/game/jkx/gamesys/PlayerAnimation.inl "idPlayer::UpdateAnimState") | — |
| — | [`idPlayer::Move`](../../src/game/Player.cpp "idPlayer::Move") | [M131](#m131) · Retained · SDK dispatch |
| — | [`idPlayer::Think`](../../src/game/Player.cpp "idPlayer::Think") | Calls [`jkxWeaponSaber::AdjustSaberAttackStates`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::AdjustSaberAttackStates") |
| — | [`Cmd_OpenQ4TestInput_f`](../../src/game/Player.cpp "Cmd_OpenQ4TestInput_f") | — |
| — | [`idPlayer::ApplyTestInput`](../../src/game/Player.cpp "idPlayer::ApplyTestInput") | — |
| — | [`idPlayer::Killed`](../../src/game/Player.cpp "idPlayer::Killed") | — |
| — | [`idPlayer::DamageAtContact`](../../src/game/Player.cpp "idPlayer::DamageAtContact") | [M141](#m141) · Retained · SDK integration |
| — | [`idPlayer::Teleport`](../../src/game/Player.cpp "idPlayer::Teleport") | — |
| — | [`idPlayer::CycleJK2ForceSelection`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::CycleJK2ForceSelection") | — |
| — | [`idPlayer::TriggerJK2ForceBinding`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::TriggerJK2ForceBinding") | — |
| — | [`idPlayer::UseJK2ForceBinding`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::UseJK2ForceBinding") | [M129](#m129) · Retained · SDK integration |
| — | [`idPlayer::ReleaseJK2ForceBinding`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::ReleaseJK2ForceBinding") | [M129](#m129) · Retained · SDK integration |
| — | [`idPlayer::UpdateJK2ForceBinding`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::UpdateJK2ForceBinding") | [M126](#m126) · Retained · SDK integration |
| — | [`idPlayer::ForceHeal`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::ForceHeal") | [M121](#m121) · Retained · SDK integration |
| — | [`idPlayer::UpdateJK2ForceHeal`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::UpdateJK2ForceHeal") | [M121](#m121) · Retained · SDK integration |
| — | [`CanGripJK2Actor`](../../src/game/jkx/gamesys/PlayerForce.inl "CanGripJK2Actor") | — |
| — | [`idPlayer::StopJK2ForceGrip`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::StopJK2ForceGrip") | — |
| — | [`idPlayer::UpdateJK2ForceGrip`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::UpdateJK2ForceGrip") | [M123](#m123) · Retained · SDK integration |
| — | [`CanGripJK2Actor`](../../src/game/jkx/gamesys/PlayerForce.inl "CanGripJK2Actor") | — |
| — | [`idPlayer::ClearJK2MindTrick`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::ClearJK2MindTrick") | — |
| — | [`idPlayer::ForceTelepathy`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::ForceTelepathy") | [M122](#m122) · Retained · SDK integration |
| — | [`idPlayer::UpdateJK2ForceLightning`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::UpdateJK2ForceLightning") | [M124](#m124) · Retained · SDK integration |
| — | [`idPlayer::FreeJK2ForceLightning`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::FreeJK2ForceLightning") | — |
| — | [`idPlayer::PresentJK2ForceLightning`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::PresentJK2ForceLightning") | — |
| — | [`idPlayer::TrySaberGuard`](../../src/game/jkx/weapon/PlayerSaber.inl "idPlayer::TrySaberGuard") | [M054](#m054) · Retained · SDK integration |
| — | [`idPlayer::TrySaberMeleeParry`](../../src/game/jkx/weapon/PlayerSaber.inl "idPlayer::TrySaberMeleeParry") | Calls [`BladeClashEffect`](../../src/game/jkx/weapon/SaberPresentation.cpp "BladeClashEffect"), [`idPlayer::TrySaberGuard`](../../src/game/jkx/weapon/PlayerSaber.inl "idPlayer::TrySaberGuard") |
| — | [`idPlayer::StartSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl "idPlayer::StartSaberAttackPose") | [M002](#m002), [M016](#m016) · Retained · SDK integration |
| — | [`idPlayer::StopSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl "idPlayer::StopSaberAttackPose") | [M016](#m016) · Retained · SDK integration |
| — | [`idPlayer::Event_SetActor`](../../src/game/jkx/script/PlayerDispatch.inl "idPlayer::Event_SetActor") | — |
| — | [`idPlayer::Event_GuiltDeath`](../../src/game/Player.cpp "idPlayer::Event_GuiltDeath") | — |
| — | [`idPlayer::CanShowWeaponViewmodel`](../../src/game/Player.cpp "idPlayer::CanShowWeaponViewmodel") | — |
| — | [`idPlayer::GetSpawnClassname`](../../src/game/Player.cpp "idPlayer::GetSpawnClassname") | — |

### [src/game/Player.h](../../src/game/Player.h)

Declaration, data table or other file-level reference.

### [src/game/PlayerView.cpp](../../src/game/PlayerView.cpp)

Declaration, data table or other file-level reference.

### [src/game/Projectile.cpp](../../src/game/Projectile.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`idProjectile::Launch`](../../src/game/Projectile.cpp "idProjectile::Launch") | — |
| — | [`idProjectile::Collide`](../../src/game/Projectile.cpp "idProjectile::Collide@2") | [M140](#m140) · Retained · SDK dispatch |
| — | [`idProjectile::RedirectSaberBolt`](../../src/game/Projectile.cpp "idProjectile::RedirectSaberBolt") | [M140](#m140) · Retained · SDK integration |

### [src/game/Projectile.h](../../src/game/Projectile.h)

Declaration, data table or other file-level reference.

### [src/game/Weapon.cpp](../../src/game/Weapon.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`rvWeapon::AttackWithAmmoCost`](../../src/game/Weapon.cpp "rvWeapon::AttackWithAmmoCost") | — |

### [src/game/Weapon.h](../../src/game/Weapon.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`ToggleSaber`](../../src/game/Weapon.h "ToggleSaber") | [M073](#m073) · Retained · SDK integration |

### [src/game/ai/AI.cpp](../../src/game/ai/AI.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`idAI::Think`](../../src/game/ai/AI.cpp "idAI::Think") | — |
| — | [`idAI::Killed`](../../src/game/ai/AI.cpp "idAI::Killed") | — |
| — | [`idAI::ClearEnemy`](../../src/game/ai/AI.cpp "idAI::ClearEnemy") | — |
| — | [`idAI::SetEnemy`](../../src/game/ai/AI.cpp "idAI::SetEnemy") | — |
| — | [`idAI::DirectDamage`](../../src/game/ai/AI.cpp "idAI::DirectDamage") | — |
| — | [`idAI::AttackMelee`](../../src/game/ai/AI.cpp "idAI::AttackMelee") | — |
| — | [`idAI::UpdateChatter`](../../src/game/ai/AI.cpp "idAI::UpdateChatter") | — |
| — | [`idAI::ScriptedBegin`](../../src/game/ai/AI.cpp "idAI::ScriptedBegin") | — |

### [src/game/ai/AI.h](../../src/game/ai/AI.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`TrySaberMeleeParry`](../../src/game/ai/AI.h "TrySaberMeleeParry") | — |
| — | [`TrySaberBoltParry`](../../src/game/ai/AI.h "TrySaberBoltParry") | [M053](#m053), [M054](#m054) · Retained · SDK integration |

### [src/game/ai/AI_Move.cpp](../../src/game/ai/AI_Move.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`ApplyDuelistMovement`](../../src/game/ai/AI_Move.cpp "ApplyDuelistMovement") | Calls [`jkxJedi::ApplySpecialMoveDelta`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ApplySpecialMoveDelta") |
| — | [`AvoidsEnemySaber`](../../src/game/ai/AI_Move.cpp "AvoidsEnemySaber") | — |
| — | [`idAI::EvaluateCombatPoint`](../../src/game/ai/AI_Move.cpp "idAI::EvaluateCombatPoint") | — |
| — | [`idAI::FindCombatPoint`](../../src/game/ai/AI_Move.cpp "idAI::FindCombatPoint") | — |

### [src/game/gamesys/SysCmds.cpp](../../src/game/gamesys/SysCmds.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`GiveJK2Category`](../../src/game/gamesys/SysCmds.cpp "GiveJK2Category") | — |
| — | [`LitSaberInFlight`](../../src/game/gamesys/SysCmds.cpp "LitSaberInFlight") | — |
| — | [`Cmd_AdjustOptics_f`](../../src/game/gamesys/SysCmds.cpp "Cmd_AdjustOptics_f") | — |
| — | [`Cmd_UseLightAmpGoggles_f`](../../src/game/gamesys/SysCmds.cpp "Cmd_UseLightAmpGoggles_f") | — |
| — | [`Cmd_TestHitMaterials_f`](../../src/game/gamesys/SysCmds.cpp "Cmd_TestHitMaterials_f") | Calls [`jkxSaberMoveController::BeginSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::BeginSaberLock"), [`TraceSaberBody`](../../src/game/jkx/weapon/SaberModelTrace.h "TraceSaberBody") |

### [src/game/jkx/ai/AlertEvents.cpp](../../src/game/jkx/ai/AlertEvents.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`ThrownSaberAlert`](../../src/game/jkx/ai/AlertEvents.cpp "ThrownSaberAlert") | — |

### [src/game/jkx/ai/AlertEvents.h](../../src/game/jkx/ai/AlertEvents.h)

Declaration, data table or other file-level reference.

### [src/game/jkx/sp/ai/GalakMech.cpp](../../src/game/jkx/sp/ai/GalakMech.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`jkxGalakMech::Damage`](../../src/game/jkx/sp/ai/GalakMech.cpp "jkxGalakMech::Damage") | — |
| — | [`jkxGalakMech::AdjustHealthByDamage`](../../src/game/jkx/sp/ai/GalakMech.cpp "jkxGalakMech::AdjustHealthByDamage") | Calls [`SaberDamage`](../../src/game/jkx/sp/ai/GalakShield.h "SaberDamage") |

### [src/game/jkx/sp/ai/GalakShield.h](../../src/game/jkx/sp/ai/GalakShield.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`SaberDamage`](../../src/game/jkx/sp/ai/GalakShield.h "SaberDamage") | [M141](#m141) · Retained · geometry or physics |

### [src/game/jkx/ai/Jedi.cpp](../../src/game/jkx/ai/Jedi.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`JediRandomInt`](../../src/game/jkx/ai/Jedi.cpp "JediRandomInt") | — |
| — | [`jkxJedi::CombatPhase`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CombatPhase") | — |
| — | [`jkxJedi::State_Legs_SaberDuck`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::State_Legs_SaberDuck") | — |
| — | [`jkxJedi::LateralEvasionActive`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::LateralEvasionActive") | — |
| — | [`WallRunSide`](../../src/game/jkx/ai/Jedi.cpp "WallRunSide") | — |
| — | [`jkxJedi::State_Legs_SaberEvasion`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::State_Legs_SaberEvasion") | — |
| — | [`jkxJedi::State_Legs_JediJump`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::State_Legs_JediJump") | — |
| — | [`jkxJedi::State_Legs_SaberSpin`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::State_Legs_SaberSpin") | — |
| — | [`jkxJedi::State_Legs_SaberPain`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::State_Legs_SaberPain") | — |
| — | [`jkxJedi::State_Legs_ForceThrow`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::State_Legs_ForceThrow") | — |
| — | [`jkxJedi::State_Torso_SaberMove`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::State_Torso_SaberMove") | — |
| — | [`jkxJedi::Spawn`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Spawn") | [M075](#m075), [M077](#m077) · Retained · SDK dispatch |
| — | [`jkxJedi::~jkxJedi`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::~jkxJedi") | Calls [`jkxJedi::ClearThrownSaber`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ClearThrownSaber") |
| — | [`jkxJedi::Event_PostSpawn`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Event_PostSpawn") | [M077](#m077) · Retained · SDK dispatch |
| — | [`jkxJedi::CheckAmbushPlayer`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckAmbushPlayer") | [M114](#m114) · Already aligned |
| — | [`jkxJedi::ReleaseCeilingHold`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReleaseCeilingHold") | [M115](#m115) · Retained · component of paired rule |
| — | [`jkxJedi::Save`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Save") | — |
| — | [`jkxJedi::Restore`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Restore") | — |
| — | [`jkxJedi::IsShadowtrooper`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::IsShadowtrooper") | — |
| — | [`jkxJedi::SetCloaked`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SetCloaked") | [M078](#m078), [M082](#m082) · Retained · combined rules |
| — | [`jkxJedi::CheckCloak`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckCloak") | [M083](#m083) · Already aligned |
| — | [`jkxJedi::OnDeath`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::OnDeath") | Calls [`jkxSaberMoveController::ClearBladeHistory`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ClearBladeHistory"), [`jkxJedi::ClearThrownSaber`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ClearThrownSaber"), [`jkxJedi::DropThrownHilt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::DropThrownHilt") |
| — | [`jkxJedi::RejectPhase`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RejectPhase") | — |
| — | [`jkxJedi::StartPhase`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::StartPhase") | Calls [`jkxJedi::EnemyDistance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::EnemyDistance"), [`jkxJedi::FaceDuelOpponent`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::FaceDuelOpponent"), [`jkxJedi::MoveToEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::MoveToEnemy") |
| — | [`jkxJedi::StartMove`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::StartMove") | [M001](#m001), [M002](#m002) · Retained · combined rules |
| — | [`PredictedEnemyPosition`](../../src/game/jkx/ai/Jedi.cpp "PredictedEnemyPosition") | [M095](#m095) · Retained · geometry or physics |
| — | [`jkxJedi::EnemyDistance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::EnemyDistance") | [M094](#m094), [M095](#m095) · Retained · component of paired rule |
| — | [`jkxJedi::Aggression`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Aggression") | [M084](#m084), [M098](#m098) · Renamed in the December 8 Jedi audit |
| — | [`InChaseRoll`](../../src/game/jkx/ai/Jedi.cpp "InChaseRoll") | — |
| — | [`ProtectedPainLegs`](../../src/game/jkx/ai/Jedi.cpp "ProtectedPainLegs") | — |
| — | [`jkxJedi::HasProtectedPainPose`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::HasProtectedPainPose") | Calls [`SaberInSpecialAttack`](../../src/game/jkx/weapon/SaberOffense.h "SaberInSpecialAttack"), [`CheckForStrongAttackMomentum`](../../src/game/jkx/ai/JediTactics.h "CheckForStrongAttackMomentum") |
| — | [`jkxJedi::CheckPainActions`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckPainActions") | [M112](#m112) · Retained · component of paired rule |
| — | [`PainOnLegsOnly`](../../src/game/jkx/ai/Jedi.cpp "PainOnLegsOnly") | — |
| — | [`jkxJedi::PlayParryKnockdown`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayParryKnockdown") | [M032](#m032) · Retained · presentation |
| — | [`jkxJedi::PlaySaberPain`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlaySaberPain") | — |
| — | [`jkxJedi::Damage`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Damage") | — |
| — | [`jkxJedi::AreAllies`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::AreAllies") | — |
| — | [`jkxNPC::ReceivesAlliedHit`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ReceivesAlliedHit") | — |
| — | [`jkxNPC::AlliedSplashDamage`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::AlliedSplashDamage") | — |
| — | [`jkxJedi::RoshTwinPresentJK3SP`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RoshTwinPresentJK3SP") | — |
| — | [`jkxJedi::Pain`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Pain") | [M112](#m112) · Retained · SDK dispatch |
| — | [`jkxJedi::PlayPainSound`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayPainSound") | — |
| — | [`jkxJedi::ReactToPainSource`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReactToPainSource") | [M112](#m112) · Retained · component of paired rule |
| — | [`jkxJedi::ReadLitThrow`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReadLitThrow") | — |
| — | [`jkxJedi::CheckForEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckForEnemy") | [M113](#m113) · Retained · component of paired rule |
| — | [`jkxJedi::FindFollowerEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::FindFollowerEnemy") | [M117](#m117), [M138](#m138) · Retained · combined rules |
| — | [`jkxJedi::SaberThrowButton`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberThrowButton") | [M047](#m047) · Retained · component of paired rule |
| — | [`jkxJedi::ReconsiderEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReconsiderEnemy") | [M111](#m111), [M113](#m113) · Retained · combined rules |
| — | [`jkxJedi::RecordOpponentDeath`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RecordOpponentDeath") | — |
| — | [`jkxJedi::BehaviorInterval`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::BehaviorInterval") | — |
| — | [`jkxJedi::VictorySpeech`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::VictorySpeech") | — |
| — | [`jkxJedi::UpdateGloat`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateGloat") | [M085](#m085) · Retained · component of paired rule |
| — | [`jkxJedi::RateNewEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RateNewEnemy") | [M086](#m086) · Renamed from `RateEnemy` |
| — | [`jkxJedi::ApplySpecialMoveDelta`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ApplySpecialMoveDelta") | [M067](#m067) · Retained · component of paired rule |
| — | [`jkxJedi::RearAttackWatchPoint`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RearAttackWatchPoint") | [M068](#m068) · Retained · component of paired rule |
| — | [`jkxJedi::FaceDuelOpponent`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::FaceDuelOpponent") | [M096](#m096) · Retained · explicit target |
| — | [`jkxJedi::CanMove`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CanMove") | — |
| — | [`jkxJedi::UpdateSpinFlip`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateSpinFlip") | [M067](#m067) · Retained · component of paired rule |
| — | [`jkxJedi::HoldingStrongGrip`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::HoldingStrongGrip") | — |
| — | [`jkxJedi::CanTurn`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CanTurn") | — |
| — | [`jkxJedi::MoveToEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::MoveToEnemy") | [M090](#m090) · Retained · SDK dispatch |
| — | [`jkxJedi::UpdateRunStatus`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateRunStatus") | — |
| — | [`jkxJedi::Rank`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Rank") | — |
| — | [`jkxJedi::StrafeDestination`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::StrafeDestination") | [M089](#m089) · Retained · geometry or physics |
| — | [`jkxJedi::RequestStrafe`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RequestStrafe") | [M092](#m092) · Retained · component of paired rule |
| — | [`jkxJedi::ApplyStrafe`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ApplyStrafe") | [M092](#m092), [M097](#m097) · Retained · component of paired rule |
| — | [`jkxJedi::TryFootwork`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TryFootwork") | [M091](#m091), [M094](#m094), [M097](#m097) · Retained · combined rules |
| — | [`jkxJedi::AttackForEnemyPos`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::AttackForEnemyPos") | [M005](#m005) · Renamed from `AttackForEnemyPosition` |
| — | [`jkxJedi::SaberAttackFromQuad`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberAttackFromQuad") | [M003](#m003) · Renamed from `AttackFromQuad` |
| — | [`jkxJedi::SaberAttackForMovement`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberAttackForMovement") | [M004](#m004) · Renamed from `MovingAttack` |
| — | [`jkxJedi::CanCounter`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CanCounter") | [M108](#m108) · Retained · component of paired rule |
| — | [`jkxJedi::AttackDecide`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::AttackDecide") | [M108](#m108) · Renamed from `AttackRequest` |
| — | [`jkxJedi::ChooseFlipAttack`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ChooseFlipAttack") | [M009](#m009) · Retained · component of paired rule |
| — | [`jkxJedi::CanFlipOver`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CanFlipOver") | — |
| — | [`jkxJedi::CanStrongJump`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CanStrongJump") | [M008](#m008) · Retained · component of paired rule |
| — | [`jkxJedi::TryAttack`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TryAttack") | Calls [`jkxJedi::AdjustSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::AdjustSaberAnimLevel"), [`jkxJedi::SaberAttackFromQuad`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberAttackFromQuad"), [`jkxJedi::CanCounter`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CanCounter") |
| — | [`jkxJedi::FixedSaberStyle`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::FixedSaberStyle") | — |
| — | [`jkxJedi::AdjustSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::AdjustSaberAnimLevel") | [M093](#m093) · Renamed from `AdjustSaberStyle` |
| — | [`jkxJedi::RecordSaberEvent`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RecordSaberEvent") | — |
| — | [`jkxJedi::ConsumeSaberEvents`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ConsumeSaberEvents") | [M098](#m098) · Retained · component of paired rule |
| — | [`jkxJedi::WeaponBusy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::WeaponBusy") | — |
| — | [`jkxJedi::CheckDecreaseSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckDecreaseSaberAnimLevel") | [M093](#m093) · Renamed from `UpdateSaberStyle` |
| — | [`jkxJedi::QuickReactions`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::QuickReactions") | [M102](#m102) · Renamed from `HasQuickReactions` |
| — | [`jkxJedi::ReadIncomingSwing`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReadIncomingSwing") | [M104](#m104) · Retained · component of paired rule |
| — | [`SpecialAttackForVariant`](../../src/game/jkx/weapon/SaberOffense.h "SpecialAttackForVariant") | — |
| — | [`jkxJedi::SaberBlockGo`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberBlockGo") | [M104](#m104), [M105](#m105) · Renamed from `BlockIncomingSwing` |
| — | [`jkxJedi::SetDefenseTimers`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SetDefenseTimers") | [M101](#m101) · Retained · component of paired rule |
| — | [`jkxJedi::EvasionJumpClear`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::EvasionJumpClear") | [M100](#m100) · Retained · geometry or physics |
| — | [`jkxJedi::JumpTrajectoryClear`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::JumpTrajectoryClear") | [M110](#m110) · Retained · geometry or physics |
| — | [`jkxJedi::JumpOffRunningWall`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::JumpOffRunningWall") | [M100](#m100) · Retained · component of paired rule |
| — | [`jkxJedi::PlayJumpTakeoff`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayJumpTakeoff") | — |
| — | [`jkxJedi::JumpOffGroundActor`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::JumpOffGroundActor") | Calls [`jkxJedi::ReactToPainSource`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReactToPainSource") |
| — | [`jkxJedi::JumpFromSupport`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::JumpFromSupport") | — |
| — | [`jkxJedi::JumpWithClearance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::JumpWithClearance") | [M110](#m110), [M125](#m125) · Retained · component of paired rule |
| — | [`jkxJedi::ApplyJumpCommand`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ApplyJumpCommand") | [M110](#m110) · Retained · component of paired rule |
| — | [`jkxJedi::LockInput`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::LockInput") | — |
| — | [`jkxJedi::PushLockOpponent`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PushLockOpponent") | Calls [`jkxJedi::StartForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::StartForcePower") |
| — | [`jkxJedi::RequestEvasionPush`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RequestEvasionPush") | Calls [`jkxJedi::StartForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::StartForcePower") |
| — | [`jkxJedi::EvasionSaber`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::EvasionSaber") | [M105](#m105) · Renamed in the December 8 Jedi audit |
| — | [`jkxJedi::CanGuardHeldBlade`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CanGuardHeldBlade") | Calls [`jkxJedi::QuickReactions`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::QuickReactions") |
| — | [`jkxJedi::PlayBladeReaction`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayBladeReaction") | [M031](#m031) · Retained · presentation |
| — | [`jkxJedi::TrySaberMeleeParry`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TrySaberMeleeParry") | Calls [`BladeClashEffect`](../../src/game/jkx/weapon/SaberPresentation.cpp "BladeClashEffect"), [`jkxJedi::CanCounter`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CanCounter"), [`jkxJedi::QuickReactions`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::QuickReactions") |
| — | [`jkxJedi::DodgeEvasion`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::DodgeEvasion") | [M099](#m099) · Renamed in the December 8 Jedi audit |
| — | [`jkxJedi::TrySaberBoltParry`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TrySaberBoltParry") | [M053](#m053), [M054](#m054) · Retained · component of paired rule |
| — | [`jkxJedi::UpdatePhase`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdatePhase") | Calls [`jkxJedi::SaberAttackFromQuad`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberAttackFromQuad"), [`jkxSaberMoveController::ClearBladeHistory`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ClearBladeHistory"), [`SaberInBrokenParry`](../../src/game/jkx/weapon/SaberMoveData.h "SaberInBrokenParry") |
| — | [`jkxJedi::ForceTrace`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ForceTrace") | — |
| — | [`jkxJedi::TryForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TryForcePower") | Calls [`jkxJedi::EnemyDistance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::EnemyDistance"), [`jkxJedi::StartForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::StartForcePower") |
| — | [`jkxJedi::ResistLightning`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ResistLightning") | Calls [`jkxJedi::PlayDeflectSound`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayDeflectSound") |
| — | [`jkxJedi::ResistPoseUsesBothChannels`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ResistPoseUsesBothChannels") | — |
| — | [`jkxJedi::RepelGrip`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RepelGrip") | Calls [`jkxJedi::PlayDeflectSound`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayDeflectSound") |
| — | [`jkxJedi::PushGripCaster`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PushGripCaster") | Calls [`jkxJedi::StartForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::StartForcePower") |
| — | [`jkxJedi::BreakGrip`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::BreakGrip") | [M123](#m123) · Retained · component of paired rule |
| — | [`jkxJedi::HoldForceThrow`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::HoldForceThrow") | — |
| — | [`jkxJedi::PlayerResistsThrow`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayerResistsThrow") | — |
| — | [`jkxJedi::ResistJediThrow`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ResistJediThrow") | [M118](#m118) · Retained · combined rules |
| — | [`jkxJedi::PlayThrowResistance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayThrowResistance") | [M079](#m079), [M118](#m118) · Retained · pose, movement and sound |
| — | [`jkxJedi::ReactToProtectedThrowTargets`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReactToProtectedThrowTargets") | Calls [`jkxJedi::PlayThrowResistance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayThrowResistance") |
| — | [`jkxJedi::ReceiveForceThrow`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReceiveForceThrow") | [M118](#m118), [M119](#m119) · Retained · component of paired rule |
| — | [`jkxNPC::ApplyThrowVelocity`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ApplyThrowVelocity") | [M119](#m119) · Retained · combined rules |
| — | [`jkxJedi::StartForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::StartForcePower") | [M126](#m126) · Already aligned |
| — | [`jkxJedi::ReleaseGripTarget`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReleaseGripTarget") | — |
| — | [`jkxJedi::EndForceChannel`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::EndForceChannel") | [M126](#m126) · Retained · component of paired rule |
| — | [`jkxJedi::UpdateForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateForcePower") | [M126](#m126), [M131](#m131), [M132](#m132) · Retained · component of paired rule |
| — | [`jkxJedi::TransferHeldHilt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TransferHeldHilt") | Calls [`UpdateHeldSaberHum`](../../src/game/jkx/weapon/SaberBlade.h "UpdateHeldSaberHum") |
| — | [`jkxJedi::SaberInFlight`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberInFlight") | — |
| — | [`jkxJedi::ClearThrownSaber`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ClearThrownSaber") | [M048](#m048) · Retained · component of paired rule |
| — | [`SlapsThrownSaber`](../../src/game/jkx/ai/Jedi.cpp "SlapsThrownSaber") | — |
| — | [`jkxJedi::KnocksAwayFlyingBlade`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::KnocksAwayFlyingBlade") | — |
| — | [`jkxJedi::KnockAwayThrow`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::KnockAwayThrow") | Calls [`jkxJedi::DropThrownHilt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::DropThrownHilt") |
| — | [`jkxJedi::DeflectThrownHilt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::DeflectThrownHilt") | Calls [`BladeClashEffect`](../../src/game/jkx/weapon/SaberPresentation.cpp "BladeClashEffect"), [`jkxJedi::PlayDeflectSound`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayDeflectSound") |
| — | [`jkxJedi::LoseHeldSaber`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::LoseHeldSaber") | [M050](#m050) · Retained · component of paired rule |
| — | [`jkxJedi::DropThrownHilt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::DropThrownHilt") | [M050](#m050) · Retained · component of paired rule |
| — | [`jkxJedi::RequestsHiltPickup`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RequestsHiltPickup") | [M051](#m051), [M116](#m116) · Retained · combined rules |
| — | [`jkxJedi::UpdateDroppedHilt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateDroppedHilt") | [M051](#m051), [M116](#m116) · Retained · combined rules |
| — | [`jkxJedi::ThrowViewAngles`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ThrowViewAngles") | — |
| — | [`jkxJedi::ThrownSaberAim`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ThrownSaberAim") | — |
| — | [`jkxJedi::UpdateThrownSaber`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateThrownSaber") | [M046](#m046), [M049](#m049) · Retained · combined rules |
| — | [`jkxJedi::PresentThrownHilt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PresentThrownHilt") | Calls [`jkxJedi::ClearThrownSaber`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ClearThrownSaber"), [`jkxSaberMoveController::SubmitThrow`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::SubmitThrow") |
| — | [`jkxJedi::ClearPathToSpot`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ClearPathToSpot") | [M088](#m088), [M089](#m089) · Renamed from `ClearWalkToEnemy` |
| — | [`jkxJedi::FaceChaseGoal`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::FaceChaseGoal@1") | — |
| — | [`jkxJedi::FaceChaseGoal`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::FaceChaseGoal@1") | — |
| — | [`jkxJedi::Jumping`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Jumping") | [M110](#m110) · Ongoing chase-jump facing |
| — | [`jkxJedi::FollowLeaderJump`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::FollowLeaderJump") | [M117](#m117), [M138](#m138) · Retained · component of paired rule |
| — | [`jkxJedi::ApplyChaseCommand`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ApplyChaseCommand") | — |
| — | [`ChaseWallLanding`](../../src/game/jkx/ai/Jedi.cpp "ChaseWallLanding") | — |
| — | [`PreferredChaseArc`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::PreferredChaseArc") | — |
| — | [`jkxJedi::TryJumpChase`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TryJumpChase") | [M090](#m090), [M110](#m110) · Retained · component of paired rule |
| — | [`jkxJedi::ReadBladeSocket`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReadBladeSocket") | [M043](#m043) · Retained · presentation |
| — | [`jkxJedi::MaxBladeLength`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::MaxBladeLength") | — |
| — | [`jkxJedi::ReadBlade`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReadBlade@1") | — |
| — | [`jkxJedi::ReadBlade`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReadBlade@1") | — |
| — | [`jkxJedi::PresentBlade`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PresentBlade") | Calls [`jkxSaberPresentation::PresentScorch`](../../src/game/jkx/weapon/SaberPresentation.cpp "jkxSaberPresentation::PresentScorch") |
| — | [`jkxJedi::CurrentBladeLength`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CurrentBladeLength") | — |
| — | [`jkxJedi::UpdateBladeTravel`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateBladeTravel") | — |
| — | [`jkxJedi::UpdateBlade`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateBlade") | [M026](#m026), [M042](#m042) · Retained · component of paired rule |
| — | [`jkxJedi::PlayDeflectSound`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayDeflectSound") | [M080](#m080) · Already aligned |
| — | [`jkxJedi::PlayLockPushedVoice`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayLockPushedVoice") | — |
| — | [`jkxNPC::ResistMindTrick`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ResistMindTrick") | [M081](#m081), [M122](#m122) · Retained · component of paired rule |
| — | [`jkxJedi::PursuitSpeech`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PursuitSpeech") | — |
| — | [`jkxJedi::BattleTaunt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::BattleTaunt") | [M087](#m087) · Already aligned |
| — | [`jkxJedi::PlayBladeSwitchSound`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayBladeSwitchSound") | — |
| — | [`jkxJedi::IgniteBlade`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::IgniteBlade") | [M073](#m073) · Retained · component of paired rule |
| — | [`jkxJedi::CombatIdle`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CombatIdle") | [M107](#m107) · Already aligned |
| — | [`jkxJedi::CheckEnemyMovement`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckEnemyMovement") | [M109](#m109) · Already aligned |
| — | [`jkxJedi::Hunt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Hunt") | [M090](#m090) · Extracted decision phase |
| — | [`jkxJedi::CombatTimersUpdate`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CombatTimersUpdate") | [M098](#m098) · Extracted decision phase |
| — | [`jkxJedi::CombatDistance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CombatDistance") | [M094](#m094) · Extracted decision phase |
| — | [`jkxJedi::TimersApply`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TimersApply") | [M097](#m097) · Extracted decision phase |
| — | [`jkxJedi::Combat`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Combat") | [M094](#m094), [M111](#m111) · Renamed from `CombatDecisions` |
| — | [`jkxJedi::UpdateWallRun`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateWallRun") | [M071](#m071) · Retained · component of paired rule |
| — | [`jkxJedi::ThinkNPC`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ThinkNPC") | [M058](#m058), [M076](#m076), [M111](#m111) · Retained · SDK dispatch |
| — | [`jkxJedi::GetWatchPoint`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::GetWatchPoint") | Calls [`jkxJedi::RearAttackWatchPoint`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RearAttackWatchPoint") |

### [src/game/jkx/ai/Jedi.h](../../src/game/jkx/ai/Jedi.h)

Declaration, data table or other file-level reference.

### [src/game/jkx/ai/JediTactics.h](../../src/game/jkx/ai/JediTactics.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`JediRankStyle`](../../src/game/jkx/ai/JediTactics.h "JediRankStyle") | — |
| — | [`JediOpeningStyle`](../../src/game/jkx/ai/JediTactics.h "JediOpeningStyle") | — |
| — | [`JediSaberStyle`](../../src/game/jkx/ai/JediTactics.h "JediSaberStyle") | — |
| — | [`JediLockInput`](../../src/game/jkx/ai/JediTactics.h "JediLockInput") | — |
| — | [`JediRoamAggression`](../../src/game/jkx/ai/JediRoam.h "JediRoamAggression") | [M085](#m085) · Retained · component of paired rule |
| — | [`JediPositionalLunge`](../../src/game/jkx/ai/JediTactics.h "JediPositionalLunge") | [M007](#m007) · Retained · component of paired rule |
| — | [`JediRearTraceRange`](../../src/game/jkx/ai/JediTactics.h "JediRearTraceRange") | — |
| — | [`JediPickBackStab`](../../src/game/jkx/ai/JediTactics.h "JediPickBackStab") | [M006](#m006) · Already aligned |
| — | [`JediRequestsGroundedSaber`](../../src/game/jkx/ai/JediTactics.h "JediRequestsGroundedSaber") | — |
| — | [`JediAllowsLocomotion`](../../src/game/jkx/ai/JediTactics.h "JediAllowsLocomotion") | — |
| — | [`JediRearAttack`](../../src/game/jkx/ai/JediTactics.h "JediRearAttack") | — |
| — | [`JediUsesAttackQuadrant`](../../src/game/jkx/ai/JediTactics.h "JediUsesAttackQuadrant") | — |
| — | [`JediAttackFromQuad`](../../src/game/jkx/ai/JediTactics.h "JediAttackFromQuad") | [M003](#m003) · Retained · component of paired rule |
| — | [`JediBreakGrip`](../../src/game/jkx/ai/JediTactics.h "JediBreakGrip") | — |
| — | [`JediLateralFlip`](../../src/game/jkx/ai/JediTactics.h "JediLateralFlip") | — |
| — | [`JediTimerActive`](../../src/game/jkx/ai/JediTactics.h "JediTimerActive") | — |
| — | [`JediWalkButton`](../../src/game/jkx/ai/JediTactics.h "JediWalkButton") | — |
| — | [`JediReCalcParryTime`](../../src/game/jkx/ai/JediTactics.h "JediReCalcParryTime") | [M101](#m101) · Renamed from `JediParryDelay` |
| — | [`JediCloseDefense`](../../src/game/jkx/ai/JediTactics.h "JediCloseDefense") | — |
| — | [`JediFailedStrafe`](../../src/game/jkx/ai/JediTactics.h "JediFailedStrafe") | — |
| — | [`JediJumpGuard`](../../src/game/jkx/ai/JediTactics.h "JediJumpGuard") | — |
| — | [`JediStrongJump`](../../src/game/jkx/ai/JediTactics.h "JediStrongJump") | — |
| — | [`JediFlipTarget`](../../src/game/jkx/ai/JediTactics.h "JediFlipTarget") | — |
| — | [`JediTryFlipAttack`](../../src/game/jkx/ai/JediTactics.h "JediTryFlipAttack") | — |
| — | [`JediInPowerRange`](../../src/game/jkx/ai/JediTactics.h "JediInPowerRange") | — |
| — | [`JediHoldThrow`](../../src/game/jkx/ai/JediTactics.h "JediHoldThrow") | — |
| — | [`JediReleaseThrow`](../../src/game/jkx/ai/JediTactics.h "JediReleaseThrow") | — |
| — | [`JediFlipYaw`](../../src/game/jkx/ai/JediTactics.h "JediFlipYaw") | — |
| — | [`JediRangedOpportunity`](../../src/game/jkx/ai/JediTactics.h "JediRangedOpportunity") | — |
| — | [`JediGripThrower`](../../src/game/jkx/ai/JediTactics.h "JediGripThrower") | — |
| — | [`JediChooseHandPower`](../../src/game/jkx/ai/JediTactics.h "JediChooseHandPower") | — |
| — | [`JediCanStartChannel`](../../src/game/jkx/ai/JediTactics.h "JediCanStartChannel") | — |
| — | [`JediMatchSpeed`](../../src/game/jkx/ai/JediTactics.h "JediMatchSpeed") | — |
| — | [`JediTauntResponse`](../../src/game/jkx/ai/JediTactics.h "JediTauntResponse") | — |
| — | [`JediGripTaunt`](../../src/game/jkx/ai/JediTactics.h "JediGripTaunt") | — |
| — | [`JediHitGloat`](../../src/game/jkx/ai/JediTactics.h "JediHitGloat") | — |
| — | [`JediAttackVoice`](../../src/game/jkx/ai/JediTactics.h "JediAttackVoice") | — |
| — | [`JediTauntEvent`](../../src/game/jkx/ai/JediAggression.h "JediTauntEvent") | — |
| — | [`JediPursuitSpeech`](../../src/game/jkx/ai/JediTactics.h "JediPursuitSpeech") | — |
| — | [`JediCombatIdle`](../../src/game/jkx/ai/JediTactics.h "JediCombatIdle") | — |
| — | [`JediSwingApproaches`](../../src/game/jkx/ai/JediTactics.h "JediSwingApproaches") | — |
| — | [`JediSaberBusy`](../../src/game/jkx/ai/JediTactics.h "JediSaberBusy") | [M103](#m103) · Already aligned |
| — | [`JediLowJump`](../../src/game/jkx/ai/JediTactics.h "JediLowJump") | — |
| — | [`JediEvasionCharge`](../../src/game/jkx/ai/JediTactics.h "JediEvasionCharge") | — |
| — | [`JediCanUseWall`](../../src/game/jkx/ai/JediTactics.h "JediCanUseWall") | — |
| — | [`JediLandingKnockdown`](../../src/game/jkx/ai/JediTactics.h "JediLandingKnockdown") | — |
| — | [`JediJumpOffDirection`](../../src/game/jkx/ai/JediTactics.h "JediJumpOffDirection") | — |
| — | [`JediTakeoffClip`](../../src/game/jkx/ai/JediTactics.h "JediTakeoffClip") | Calls [`DirectionalJumpClip`](../../src/game/jkx/gamesys/Jump.h "DirectionalJumpClip") |
| — | [`JediLandingClip`](../../src/game/jkx/ai/JediTactics.h "JediLandingClip") | — |
| — | [`JediChaseLanding`](../../src/game/jkx/ai/JediTactics.h "JediChaseLanding") | — |
| — | [`JediFacingCommand`](../../src/game/jkx/ai/JediTactics.h "JediFacingCommand") | — |
| — | [`JediFacingEnemy`](../../src/game/jkx/ai/JediTactics.h "JediFacingEnemy") | — |
| — | [`JediRecentOpponent`](../../src/game/jkx/ai/JediTactics.h "JediRecentOpponent") | — |
| — | [`CheckForStrongAttackMomentum`](../../src/game/jkx/ai/JediTactics.h "CheckForStrongAttackMomentum") | [M064](#m064) · Renamed from `StrongAttackMomentum` |
| — | [`ThrowRadius`](../../src/game/jkx/ai/JediTactics.h "ThrowRadius") | — |
| — | [`JediThrowStrength`](../../src/game/jkx/ai/JediTactics.h "JediThrowStrength") | — |
| — | [`ForceThrowHold`](../../src/game/jkx/ai/JediTactics.h "ForceThrowHold") | — |
| — | [`JediPainDefenseDelay`](../../src/game/jkx/ai/JediTactics.h "JediPainDefenseDelay") | — |
| — | [`JediRetryFollowJump`](../../src/game/jkx/ai/JediTactics.h "JediRetryFollowJump") | — |
| — | [`JediHuntResult`](../../src/game/jkx/ai/JediTactics.h "JediHuntResult") | — |
| — | [`JediChaseStep`](../../src/game/jkx/ai/JediTactics.h "JediChaseStep") | — |
| — | [`JediJumpFloorProbe`](../../src/game/jkx/ai/JediJumpPolicy.h "JediJumpFloorProbe") | — |
| — | [`JediWallJumpEligible`](../../src/game/jkx/ai/JediTactics.h "JediWallJumpEligible") | — |
| — | [`JediWallMove`](../../src/game/jkx/ai/JediTactics.h "JediWallMove") | [M100](#m100) · Retained · component of paired rule |
| — | [`JediButterfly`](../../src/game/jkx/ai/JediTactics.h "JediButterfly") | [M100](#m100) · Retained · component of paired rule |
| — | [`JediDuckDuration`](../../src/game/jkx/ai/JediTactics.h "JediDuckDuration") | — |
| — | [`JediGuardSide`](../../src/game/jkx/ai/JediTactics.h "JediGuardSide") | — |
| — | [`JediLateralCommand`](../../src/game/jkx/ai/JediTactics.h "JediLateralCommand") | — |
| — | [`JediAttackStrafe`](../../src/game/jkx/ai/JediTactics.h "JediAttackStrafe") | — |
| — | [`JediLockPressChance`](../../src/game/jkx/ai/JediTactics.h "JediLockPressChance") | — |
| — | [`JediAttackRequest`](../../src/game/jkx/ai/JediTactics.h "JediAttackRequest") | — |

### [src/game/jkx/ai/MouseDroid.cpp](../../src/game/jkx/ai/MouseDroid.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`jkxMouseDroid::Pain`](../../src/game/jkx/ai/MouseDroid.cpp "jkxMouseDroid::Pain") | — |

### [src/game/jkx/ai/NPC.cpp](../../src/game/jkx/ai/NPC.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`jkxNPC::PlayNumberedVoice`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::PlayNumberedVoice") | Inherited Jedi speech playback |
| — | [`jkxNPC::ForcedMarch`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ForcedMarch") | — |
| — | [`jkxNPC::NearestVisibleEnemy`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::NearestVisibleEnemy") | — |
| — | [`jkxNPC::RecordPlayerOpponent`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::RecordPlayerOpponent") | — |
| — | [`jkxNPC::CheckEnemyStealth`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::CheckEnemyStealth") | [M133](#m133) · Already aligned |
| — | [`jkxNPC::CheckForEnemy`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::CheckForEnemy") | — |
| — | [`jkxNPC::Event_SetActor`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_SetActor") | — |
| — | [`jkxNPC::ApplySaberShoveDelta`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ApplySaberShoveDelta") | — |

### [src/game/jkx/ai/NPC.h](../../src/game/jkx/ai/NPC.h)

Declaration, data table or other file-level reference.

### [src/game/jkx/ai/NPCPain.h](../../src/game/jkx/ai/NPCPain.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`NPCPainChance`](../../src/game/jkx/ai/NPCPain.h "NPCPainChance") | — |

### [src/game/jkx/ai/NPC_Weapon.cpp](../../src/game/jkx/ai/NPC_Weapon.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`jkxNPC::UpdateFollowerAim`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::UpdateFollowerAim") | — |
| — | [`jkxNPC::EnsureWeaponAttachment`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::EnsureWeaponAttachment") | — |
| — | [`jkxNPC::EnemyInSaberDuel`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::EnemyInSaberDuel") | [M134](#m134) · Retained · component of paired rule |
| — | [`jkxNPC::InfantryShotAvailable`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::InfantryShotAvailable") | [M134](#m134) · Retained · component of paired rule |

### [src/game/jkx/ai/Squad.cpp](../../src/game/jkx/ai/Squad.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`jkxNPC::AssignManeuver`](../../src/game/jkx/ai/Squad.cpp "jkxNPC::AssignManeuver") | [M137](#m137) · Retained · component of paired rule |

### [src/game/jkx/ai/SquadTactics.h](../../src/game/jkx/ai/SquadTactics.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`CanYieldWeapon`](../../src/game/jkx/ai/SquadTactics.h "CanYieldWeapon") | [M135](#m135) · Retained · component of paired rule |
| — | [`SurrenderToOpponent`](../../src/game/jkx/ai/SquadTactics.h "SurrenderToOpponent") | [M135](#m135) · Retained · component of paired rule |
| — | [`AllowsSquadWeapon`](../../src/game/jkx/ai/SquadTactics.h "AllowsSquadWeapon") | [M136](#m136) · Retained · component of paired rule |
| — | [`UnderFirePointFlags`](../../src/game/jkx/ai/SquadTactics.h "UnderFirePointFlags") | [M137](#m137) · Retained · component of paired rule |
| — | [`EnemyMorale`](../../src/game/jkx/ai/SquadTactics.h "EnemyMorale") | [M136](#m136), [M137](#m137) · Retained · component of paired rule |

### [src/game/jkx/ai/Stormtrooper.cpp](../../src/game/jkx/ai/Stormtrooper.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`jkxStormtrooper::CheckSurrender`](../../src/game/jkx/ai/Stormtrooper.cpp "jkxStormtrooper::CheckSurrender") | [M135](#m135) · Already aligned |

### [src/game/jkx/entity/Maglock.cpp](../../src/game/jkx/entity/Maglock.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`jkxMaglock::Damage`](../../src/game/jkx/entity/Maglock.cpp "jkxMaglock::Damage") | — |

### [src/game/jkx/entity/SeveredLimb.cpp](../../src/game/jkx/entity/SeveredLimb.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`CutPart`](../../src/game/jkx/entity/SeveredLimb.cpp "CutPart") | — |
| — | [`VisibleCutSurface`](../../src/game/jkx/entity/SeveredLimb.cpp "VisibleCutSurface") | — |
| — | [`CutSurfaceMask`](../../src/game/jkx/entity/SeveredLimb.cpp "CutSurfaceMask") | — |
| — | [`jkxSeveredLimb::MapTraceSurfaces`](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::MapTraceSurfaces") | [M063](#m063) · Retained · geometry or physics |
| — | [`jkxSeveredLimb::CanSever`](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::CanSever") | [M062](#m062) · Retained · geometry or physics |
| — | [`jkxSeveredLimb::RecordLocationDamage`](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::RecordLocationDamage") | — |
| — | [`jkxSeveredLimb::Capture`](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::Capture") | — |
| — | [`jkxSeveredLimb::Detach`](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::Detach@1") | [M061](#m061) · Retained · geometry or physics |
| — | [`jkxSeveredLimb::Detach`](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::Detach@2") | [M061](#m061) · Retained · geometry or physics |
| — | [`jkxSeveredLimb::GetPhysicsToVisualTransform`](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::GetPhysicsToVisualTransform") | — |
| — | [`jkxSeveredLimb::Think`](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::Think") | [M061](#m061) · Retained · SDK dispatch |
| — | [`jkxSeveredLimb::Save`](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::Save") | — |
| — | [`jkxSeveredLimb::Restore`](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::Restore") | — |

### [src/game/jkx/entity/SeveredLimb.h](../../src/game/jkx/entity/SeveredLimb.h)

Declaration, data table or other file-level reference.

### [src/game/jkx/sp/hud/Datapad.cpp](../../src/game/jkx/sp/hud/Datapad.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`UpdateDatapadSelection`](../../src/game/jkx/sp/hud/Datapad.cpp "jkxDatapad::UpdateDatapadSelection") | — |

### [src/game/jkx/jk2/hud/ClassicHudJK2.cpp](../../src/game/jkx/jk2/hud/ClassicHudJK2.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`DrawClassicHud`](../../src/game/jkx/hud/ClassicHud.cpp "jkxClassicHud::DrawClassicHud") | [M139](#m139) · Retained · SDK integration |

### [src/game/jkx/sp/ForceJump.inl](../../src/game/jkx/sp/ForceJump.inl)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`SetJumpPose`](../../src/game/jkx/sp/ForceJump.inl "SetJumpPose") | — |
| — | [`JumpCameraAllowsFlip`](../../src/game/jkx/sp/ForceJump.inl "JumpCameraAllowsFlip") | — |
| — | [`ForceLandingClip`](../../src/game/jkx/sp/ForceJump.inl "ForceLandingClip") | — |
| — | [`LandFromJump`](../../src/game/jkx/sp/ForceJump.inl "LandFromJump") | [M069](#m069), [M127](#m127) · Retained · component of paired rule |
| — | [`SelectRisingPose`](../../src/game/jkx/sp/ForceJump.inl "SelectRisingPose") | [M069](#m069), [M070](#m070) · Retained · combined rules |
| — | [`ExtendForceJump`](../../src/game/jkx/sp/ForceJump.inl "ExtendForceJump") | [M069](#m069), [M125](#m125), [M127](#m127), [M132](#m132) · Retained · combined rules |
| — | [`JumpTrace`](../../src/game/jkx/sp/ForceJump.inl "JumpTrace") | — |
| — | [`UpdateAcrobatics`](../../src/game/jkx/sp/ForceJump.inl "UpdateAcrobatics") | [M069](#m069), [M071](#m071) · Retained · combined rules |

### [src/game/jkx/gamesys/Jump.h](../../src/game/jkx/gamesys/Jump.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`DirectionalJumpClip`](../../src/game/jkx/gamesys/Jump.h "DirectionalJumpClip") | [M070](#m070) · Retained · component of paired rule |

### [src/game/jkx/weapon/Blaster.h](../../src/game/jkx/weapon/Blaster.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`ExplodesOnSaberGuard`](../../src/game/jkx/weapon/Blaster.h "ExplodesOnSaberGuard") | — |
| — | [`SaberMissileWeapon`](../../src/game/jkx/weapon/Blaster.h "SaberMissileWeapon") | — |

### [src/game/jkx/sp/weapon/ForceGrip.h](../../src/game/jkx/sp/weapon/ForceGrip.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`GripJoint`](../../src/game/jkx/sp/weapon/ForceGrip.h "GripJoint") | — |
| — | [`StartGripHold`](../../src/game/jkx/sp/weapon/ForceGrip.h "StartGripHold") | — |
| — | [`GripVictimPose`](../../src/game/jkx/sp/weapon/ForceGrip.h "GripVictimPose") | — |
| — | [`UpdateGripHold`](../../src/game/jkx/sp/weapon/ForceGrip.h "UpdateGripHold") | [M123](#m123) · Retained · component of paired rule |
| — | [`TurnGrippedNPC`](../../src/game/jkx/sp/weapon/ForceGrip.h "TurnGrippedNPC") | — |
| — | [`ReleaseGripHold`](../../src/game/jkx/sp/weapon/ForceGrip.h "ReleaseGripHold") | — |

### [src/game/jkx/sp/weapon/ForceLightning.h](../../src/game/jkx/sp/weapon/ForceLightning.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`LightningHand`](../../src/game/jkx/sp/weapon/ForceLightning.h "LightningHand") | — |
| — | [`ForceLightningDamage`](../../src/game/jkx/sp/weapon/ForceLightning.h "ForceLightningDamage") | [M124](#m124) · Retained · component of paired rule |
| — | [`ShootNarrowLightning`](../../src/game/jkx/sp/weapon/ForceLightning.h "ShootNarrowLightning") | [M124](#m124) · Retained · component of paired rule |
| — | [`ShootWideLightning`](../../src/game/jkx/sp/weapon/ForceLightning.h "ShootWideLightning") | [M124](#m124) · Retained · component of paired rule |

### [src/game/jkx/weapon/ForcePresentation.h](../../src/game/jkx/weapon/ForcePresentation.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`PlayForceCue`](../../src/game/jkx/weapon/ForcePresentation.h "PlayForceCue") | — |
| — | [`ClearForceArc`](../../src/game/jkx/weapon/ForcePresentation.h "ClearForceArc") | — |
| — | [`PresentForceArc`](../../src/game/jkx/weapon/ForcePresentation.h "PresentForceArc") | — |

### [src/game/jkx/weapon/ForceSpeed.h](../../src/game/jkx/weapon/ForceSpeed.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`ForceSpeedScale`](../../src/game/jkx/force/Speed.h "ForceSpeedScale") | [M120](#m120) · Retained · component of paired rule |
| — | [`PlayerForceTimeScale`](../../src/game/jkx/weapon/ForceSpeed.h "PlayerForceTimeScale") | [M120](#m120) · Retained · presentation |
| — | [`ForceMovementRate`](../../src/game/jkx/weapon/ForceSpeed.h "ForceMovementRate") | Calls [`PlayerForceTimeScale`](../../src/game/jkx/weapon/ForceSpeed.h "PlayerForceTimeScale") |

### [src/game/jkx/weapon/HitLocation.h](../../src/game/jkx/weapon/HitLocation.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`HumanoidHitWeight`](../../src/game/jkx/weapon/HitLocation.h "HumanoidHitWeight") | [M063](#m063) · Retained · geometry or physics |

### [src/game/jkx/weapon/JK2CombatPolicy.h](../../src/game/jkx/weapon/JK2CombatPolicy.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`ReflectSaberBolt`](../../src/game/jkx/weapon/JK2CombatPolicy.h "ReflectSaberBolt") | — |
| — | [`SaberFlightSpeed`](../../src/game/jkx/weapon/JK2CombatPolicy.h "SaberFlightSpeed") | — |

### [src/game/jkx/weapon/WeaponIdentity.h](../../src/game/jkx/weapon/WeaponIdentity.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`GiveWeaponName`](../../src/game/jkx/weapon/WeaponIdentity.h "GiveWeaponName") | — |

### [src/game/jkx/weapon/LooseSaber.cpp](../../src/game/jkx/weapon/LooseSaber.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`CopyHiltState`](../../src/game/jkx/weapon/LooseSaber.cpp "CopyHiltState") | — |
| — | [`jkxLooseSaber::Release`](../../src/game/jkx/weapon/LooseSaber.cpp "jkxLooseSaber::Release") | — |
| — | [`jkxLooseSaber::Take`](../../src/game/jkx/weapon/LooseSaber.cpp "jkxLooseSaber::Take") | — |
| — | [`jkxLooseSaber::Spawn`](../../src/game/jkx/weapon/LooseSaber.cpp "jkxLooseSaber::Spawn") | — |
| — | [`TraceHiltCheckpoint`](../../src/game/jkx/weapon/LooseSaber.cpp "TraceHiltCheckpoint") | — |
| — | [`jkxLooseSaber::Save`](../../src/game/jkx/weapon/LooseSaber.cpp "jkxLooseSaber::Save") | — |
| — | [`jkxLooseSaber::Restore`](../../src/game/jkx/weapon/LooseSaber.cpp "jkxLooseSaber::Restore") | — |
| — | [`jkxLooseSaber::Finish`](../../src/game/jkx/weapon/LooseSaber.cpp "jkxLooseSaber::Finish") | — |
| — | [`jkxLooseSaber::PositionModel`](../../src/game/jkx/weapon/LooseSaber.cpp "jkxLooseSaber::PositionModel") | — |
| — | [`jkxLooseSaber::Think`](../../src/game/jkx/weapon/LooseSaber.cpp "jkxLooseSaber::Think") | Calls [`jkx::HandleHiltImpact`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkx::HandleHiltImpact"), [`TraceSaberCatch`](../../src/game/jkx/weapon/SaberBlade.h "TraceSaberCatch") |

### [src/game/jkx/weapon/LooseSaber.h](../../src/game/jkx/weapon/LooseSaber.h)

Declaration, data table or other file-level reference.

### [src/game/jkx/weapon/SaberBlade.h](../../src/game/jkx/weapon/SaberBlade.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`OutcastActorOrigin`](../../src/game/jkx/weapon/SaberBlade.h "OutcastActorOrigin") | — |
| — | [`SaberWristObstructed`](../../src/game/jkx/weapon/SaberBlade.h "SaberWristObstructed") | — |
| — | [`TraceHeldBlade`](../../src/game/jkx/weapon/SaberBlade.h "TraceHeldBlade") | — |
| — | [`SaberThrowHand`](../../src/game/jkx/weapon/SaberBlade.h "SaberThrowHand") | — |
| — | [`ClearSaberLaunch`](../../src/game/jkx/weapon/SaberBlade.h "ClearSaberLaunch") | [M047](#m047) · Retained · geometry or physics |
| — | [`ThrownSaberEnemy`](../../src/game/jkx/weapon/SaberBlade.h "ThrownSaberEnemy") | [M052](#m052) · Retained · combined rules |
| — | [`HasEquippedSaber`](../../src/game/jkx/weapon/SaberBlade.h "HasEquippedSaber") | — |
| — | [`BounceReturningHilt`](../../src/game/jkx/weapon/SaberBlade.h "BounceReturningHilt") | — |
| — | [`ReturningHiltDistance`](../../src/game/jkx/weapon/SaberBlade.h "ReturningHiltDistance") | — |
| — | [`HiltSpinSpeed`](../../src/game/jkx/weapon/SaberBlade.h "HiltSpinSpeed") | — |
| — | [`FlyingHiltAngles`](../../src/game/jkx/weapon/SaberBlade.h "FlyingHiltAngles") | — |
| — | [`LooseHiltAngles`](../../src/game/jkx/weapon/SaberBlade.h "LooseHiltAngles") | — |
| — | [`SetLooseHiltSpin`](../../src/game/jkx/weapon/SaberBlade.h "SetLooseHiltSpin") | — |
| — | [`SaberHumSample`](../../src/game/jkx/weapon/SaberBlade.h "SaberHumSample") | [M055](#m055) · Retained · presentation |
| — | [`UpdateHeldSaberHum`](../../src/game/jkx/weapon/SaberBlade.h "UpdateHeldSaberHum") | [M055](#m055) · Retained · presentation |
| — | [`StopFlightSound`](../../src/game/jkx/weapon/SaberBlade.h "StopFlightSound") | [M055](#m055) · Retained · presentation |
| — | [`UpdateFlightSound`](../../src/game/jkx/weapon/SaberBlade.h "UpdateFlightSound") | Calls [`SaberHumSample`](../../src/game/jkx/weapon/SaberBlade.h "SaberHumSample") |
| — | [`PlayHiltSound`](../../src/game/jkx/weapon/SaberBlade.h "PlayHiltSound") | — |
| — | [`StepDroppedHilt`](../../src/game/jkx/weapon/SaberBlade.h "StepDroppedHilt") | Calls [`jkx::HandleHiltImpact`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkx::HandleHiltImpact") |
| — | [`TraceSaberCatch`](../../src/game/jkx/weapon/SaberBlade.h "TraceSaberCatch") | [M048](#m048) · Retained · geometry or physics |
| — | [`HasActiveSaber`](../../src/game/jkx/weapon/SaberBlade.h "HasActiveSaber") | — |
| — | [`SaberHiltDefinition`](../../src/game/jkx/weapon/SaberBlade.h "SaberHiltDefinition") | — |
| — | [`SaberHiltSocket`](../../src/game/jkx/weapon/SaberBlade.h "SaberHiltSocket") | — |
| — | [`InitDisarmAngles`](../../src/game/jkx/weapon/SaberBlade.h "InitDisarmAngles") | — |
| — | [`SaberFlightModel`](../../src/game/jkx/weapon/SaberBlade.h "SaberFlightModel") | — |
| — | [`ClearSaberLight`](../../src/game/jkx/weapon/SaberBlade.h "ClearSaberLight") | — |
| — | [`PresentSaberLight`](../../src/game/jkx/weapon/SaberBlade.h "PresentSaberLight") | — |
| — | [`ClearSaberBlade`](../../src/game/jkx/weapon/SaberBlade.h "ClearSaberBlade") | — |
| — | [`PresentSaberBlade`](../../src/game/jkx/weapon/SaberBlade.h "PresentSaberBlade") | [M056](#m056) · Retained · presentation |

### [src/game/jkx/weapon/SaberBodyTrace.h](../../src/game/jkx/weapon/SaberBodyTrace.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`SaberClashForSweep`](../../src/game/jkx/weapon/SaberBodyTrace.h "SaberClashForSweep") | WP_SaberDamageTrace contact feedback |
| — | [`SaberDamageBeforeGuard`](../../src/game/jkx/weapon/SaberBodyTrace.h "SaberDamageBeforeGuard") | — |
| — | [`SaberBoundsDamage`](../../src/game/jkx/weapon/SaberBodyTrace.h "SaberBoundsDamage") | — |
| — | [`ContactDistance`](../../src/game/jkx/weapon/SaberBodyTrace.h "ContactDistance@1") | — |
| — | [`Set`](../../src/game/jkx/weapon/SaberBodyTrace.h "Set") | — |
| — | [`Outside`](../../src/game/jkx/weapon/SaberBodyTrace.h "Outside") | — |
| — | [`ContactDistance`](../../src/game/jkx/weapon/SaberBodyTrace.h "ContactDistance@2") | — |
| — | [`SaberBodyIntervals`](../../src/game/jkx/weapon/SaberBodyTrace.h "SaberBodyIntervals") | — |

### [src/game/jkx/weapon/SaberClash.h](../../src/game/jkx/weapon/SaberClash.h)

Declaration, data table or other file-level reference.

### [src/game/jkx/weapon/SaberLock.h](../../src/game/jkx/weapon/SaberLock.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`LockLeadCut`](../../src/game/jkx/weapon/SaberLock.h "LockLeadCut") | [M034](#m034) · Retained · component of paired rule |
| — | [`ClashPower`](../../src/game/jkx/weapon/SaberLock.h "ClashPower") | — |
| — | [`GuardLockEligible`](../../src/game/jkx/weapon/SaberLock.h "GuardLockEligible") | [M034](#m034) · Retained · component of paired rule |
| — | [`LockClip`](../../src/game/jkx/weapon/SaberLock.h "LockClip") | [M035](#m035) · Retained · component of paired rule |
| — | [`LockPair`](../../src/game/jkx/weapon/SaberLock.h "LockPair") | [M035](#m035) · Retained · component of paired rule |
| — | [`LockForCut`](../../src/game/jkx/weapon/SaberLock.h "LockForCut") | [M034](#m034) · Retained · component of paired rule |
| — | [`LockStep`](../../src/game/jkx/weapon/SaberLock.h "LockStep") | — |
| — | [`AdvanceLockFrame`](../../src/game/jkx/weapon/SaberLock.h "AdvanceLockFrame") | [M038](#m038) · Retained · component of paired rule |
| — | [`LockFinisher`](../../src/game/jkx/weapon/SaberLock.h "LockFinisher") | [M040](#m040) · Retained · combined rules |
| — | [`LockRelease`](../../src/game/jkx/weapon/SaberLock.h "LockRelease") | [M040](#m040) · Retained · combined rules |

### [src/game/jkx/weapon/SaberModelTrace.h](../../src/game/jkx/weapon/SaberModelTrace.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`TraceSaberBody`](../../src/game/jkx/weapon/SaberModelTrace.h "TraceSaberBody") | [M027](#m027) · Retained · geometry or physics |

### [src/game/jkx/weapon/SaberMoveController.cpp](../../src/game/jkx/weapon/SaberMoveController.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`AdjustSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp "AdjustSaberDamage") | Calls [`PlayerForceTimeScale`](../../src/game/jkx/weapon/ForceSpeed.h "PlayerForceTimeScale") |
| — | [`jkx::MeleeParryClip`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkx::MeleeParryClip") | — |
| — | [`idPlayer::Event_SaberHandFinisher`](../../src/game/jkx/weapon/SaberMoveController.cpp "idPlayer::Event_SaberHandFinisher") | — |
| — | [`jkxSaberMoveController::Reset`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Reset") | — |
| — | [`jkxSaberMoveController::SetSaberMove`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::SetSaberMove") | [M002](#m002) · Renamed from `SetMove` |
| — | [`jkxSaberMoveController::Committed`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Committed") | — |
| — | [`jkxSaberMoveController::MayStart`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::MayStart") | [M001](#m001) · Retained · component of paired rule |
| — | [`jkxSaberMoveController::PlaySwingSound`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::PlaySwingSound") | [M002](#m002) · Retained · presentation |
| — | [`jkxSaberMoveController::BindPose`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::BindPose") | [M002](#m002), [M016](#m016) · Retained · presentation |
| — | [`jkxSaberMoveController::Save`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Save") | — |
| — | [`jkxSaberMoveController::Restore`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Restore") | — |
| — | [`jkxSaberMoveController::AttackMoveForQuad`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::AttackMoveForQuad") | [M012](#m012) · Renamed from `Cut` |
| — | [`jkxSaberMoveController::Start`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Start") | [M011](#m011) · Retained · component of paired rule |
| — | [`jkxSaberMoveController::Chain`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Chain") | [M011](#m011) · Retained · component of paired rule |
| — | [`jkxSaberMoveController::CanChain`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::CanChain") | [M010](#m010) · Retained · combined rules |
| — | [`jkxSaberMoveController::Clip`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Clip") | [M015](#m015) · Retained · component of paired rule |
| — | [`jkxSaberMoveController::Rate`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Rate") | — |
| — | [`jkxSaberMoveController::FullBody`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::FullBody") | — |
| — | [`jkxSaberMoveController::Phase`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Phase@1") | [M018](#m018) · Retained · combined rules |
| — | [`jkxSaberMoveController::Special`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Special") | — |
| — | [`jkxSaberMoveController::Successor`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Successor") | [M001](#m001), [M010](#m010), [M011](#m011) · Retained · combined rules |
| — | [`MissileBlockSP`](../../src/game/jkx/sp/weapon/SaberMissile.inl "MissileBlockSP") | — |
| — | [`jkxSaberMoveController::Defense`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Defense") | [M053](#m053) · Retained · combined rules |
| — | [`jkxSaberMoveController::Bounce`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Bounce") | Calls [`SaberBounceForAttack`](../../src/game/jkx/weapon/SaberMoveData.h "SaberBounceForAttack") |
| — | [`jkxSaberMoveController::Phase`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Phase@2") | [M018](#m018) · Retained · combined rules |
| — | [`jkxSaberMoveController::TracePose`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::TracePose") | — |
| — | [`LockCutForPose`](../../src/game/jkx/weapon/SaberMoveController.cpp "LockCutForPose") | — |
| — | [`SaberTimeSlowed`](../../src/game/jkx/weapon/SaberMoveController.cpp "SaberTimeSlowed") | — |
| — | [`CompareWielders`](../../src/game/jkx/weapon/SaberMoveController.cpp "CompareWielders") | — |
| — | [`AddSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp "AddSaberDamage") | [M027](#m027), [M028](#m028) · Renamed from `AddBodySample` |
| — | [`SweepTriangles`](../../src/game/jkx/weapon/SaberMoveController.cpp "SweepTriangles") | — |
| — | [`NeedsGuardSweep`](../../src/game/jkx/weapon/SaberMoveController.cpp) | — |
| — | [`HeldGuardsMeet`](../../src/game/jkx/weapon/SaberMoveController.cpp "HeldGuardsMeet") | [M025](#m025) · Retained · geometry or physics |
| — | [`CollectHeldGuards`](../../src/game/jkx/weapon/SaberMoveController.cpp "CollectHeldGuards") | Calls [`HeldGuardsMeet`](../../src/game/jkx/weapon/SaberMoveController.cpp "HeldGuardsMeet"), [`SaberClosestPoints`](../../src/game/jkx/weapon/SaberSweep.h "SaberClosestPoints") |
| — | [`SaberTraceRadius`](../../src/game/jkx/weapon/SaberMoveController.cpp "SaberTraceRadius") | — |
| — | [`~saberTracePose_t`](../../src/game/jkx/weapon/SaberMoveController.cpp "~saberTracePose_t") | — |
| — | [`Bind`](../../src/game/jkx/weapon/SaberMoveController.cpp "Bind") | Calls [`jkxSeveredLimb::MapTraceSurfaces`](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::MapTraceSurfaces") |
| — | [`Trace`](../../src/game/jkx/weapon/SaberMoveController.cpp "Trace") | — |
| — | [`SaberDamageForTrace`](../../src/game/jkx/weapon/SaberMoveController.cpp "SaberDamageForTrace") | [M027](#m027) · Renamed from `SampleRay` |
| — | [`SaberSweepDirection`](../../src/game/jkx/weapon/SaberMoveController.cpp "SaberSweepDirection") | — |
| — | [`SampleMovingBlade`](../../src/game/jkx/weapon/SaberMoveController.cpp "SampleMovingBlade") | [M026](#m026) · Retained · geometry or physics |
| — | [`FindHiltShove`](../../src/game/jkx/weapon/SaberMoveController.cpp "FindHiltShove") | — |
| — | [`TraceSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp "TraceSaberDamage") | [M026](#m026), [M028](#m028) · Renamed from `CollectPass` |
| — | [`PrepareSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp "PrepareSaberDamage") | [M029](#m029) · Renamed from `PrepareDamage` |
| — | [`ClearDamageForEnt`](../../src/game/jkx/weapon/SaberMoveController.cpp "ClearDamageForEnt") | WP_SaberClearDamageForEntNum |
| — | [`ApplySaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp "ApplySaberDamage") | [M029](#m029), [M141](#m141) · Renamed from `ApplyPass` |
| — | [`jkx::ThrownAimPoint`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkx::ThrownAimPoint") | — |
| — | [`jkx::HandleHiltImpact`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkx::HandleHiltImpact") | [M044](#m044) · Retained · shared contact pass |
| — | [`jkxSaberMoveController::ClearBladeHistory`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ClearBladeHistory") | [M024](#m024) · Retained · shared contact pass |
| — | [`jkxSaberMoveController::SubmitThrow`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::SubmitThrow") | [M044](#m044) · Retained · shared contact pass |
| — | [`FindEnemyInCone`](../../src/game/jkx/weapon/SaberMoveController.cpp "FindEnemyInCone") | [M106](#m106) · Renamed from `FindReflectionTarget` |
| — | [`ApplyReflectionSpread`](../../src/game/jkx/weapon/SaberMoveController.cpp "ApplyReflectionSpread") | Calls [`SaberInTransitionAny`](../../src/game/jkx/weapon/SaberMoveData.h "SaberInTransitionAny"), [`SaberInSpecialAttack`](../../src/game/jkx/weapon/SaberOffense.h "SaberInSpecialAttack") |
| — | [`jkxSaberMoveController::ReflectedBoltDirection`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ReflectedBoltDirection") | [M054](#m054) · Retained · shared contact pass |
| — | [`jkxSaberMoveController::UpdateGuardClip`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::UpdateGuardClip") | — |
| — | [`jkxSaberMoveController::SubmitBlade`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::SubmitBlade") | [M024](#m024) · Retained · shared contact pass |
| — | [`DeflectionDot`](../../src/game/jkx/weapon/SaberMoveController.cpp "DeflectionDot") | [M030](#m030) · Retained · geometry or physics |
| — | [`DecideGuards`](../../src/game/jkx/weapon/SaberMoveController.cpp "DecideGuards") | [M030](#m030), [M031](#m031) · Retained · shared contact pass |
| — | [`HeldController`](../../src/game/jkx/weapon/SaberMoveController.cpp "HeldController") | — |
| — | [`SaberLockStrength`](../../src/game/jkx/weapon/SaberMoveController.cpp "SaberLockStrength") | [M039](#m039) · Renamed from `LockStrength` |
| — | [`PlayLockExertion`](../../src/game/jkx/weapon/SaberMoveController.cpp "PlayLockExertion") | — |
| — | [`PlaySaberPainVoice`](../../src/game/jkx/weapon/SaberMoveController.cpp "PlaySaberPainVoice") | — |
| — | [`PlayLockLossVoice`](../../src/game/jkx/weapon/SaberMoveController.cpp "PlayLockLossVoice") | — |
| — | [`PlayLockReaction`](../../src/game/jkx/weapon/SaberMoveController.cpp "PlayLockReaction") | — |
| — | [`StandingTop`](../../src/game/jkx/weapon/SaberMoveController.cpp "StandingTop") | — |
| — | [`LockBodyFraction`](../../src/game/jkx/weapon/SaberMoveController.cpp "LockBodyFraction") | — |
| — | [`jkxSaberMoveController::PlayingLock`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::PlayingLock") | [M037](#m037) · Renamed from `PlayingLockPose` |
| — | [`AlignLock`](../../src/game/jkx/weapon/SaberMoveController.cpp "AlignLock") | [M035](#m035), [M036](#m036) · Retained · component of paired rule |
| — | [`jkxSaberMoveController::ProbeVictims`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ProbeVictims") | Calls [`TraceSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp "TraceSaberDamage"), [`HeldGuardsMeet`](../../src/game/jkx/weapon/SaberMoveController.cpp "HeldGuardsMeet"), [`SaberClosestPoints`](../../src/game/jkx/weapon/SaberSweep.h "SaberClosestPoints") |
| — | [`jkxSaberMoveController::Discontinuity`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Discontinuity") | Calls [`jkxSaberMoveController::ClearBladeHistory`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ClearBladeHistory"), [`jkxSaberMoveController::UpdateSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::UpdateSaberLock") |
| — | [`jkxSaberMoveController::InKnockaway`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::InKnockaway") | — |
| — | [`jkxSaberMoveController::IsPaired`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::IsPaired") | — |
| — | [`jkxSaberMoveController::AllowForceThrow`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::AllowForceThrow") | Calls [`jkxSaberMoveController::BreakSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::BreakSaberLock") |
| — | [`jkxSaberMoveController::RestoreLockPose`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::RestoreLockPose") | Calls [`jkxSaberMoveController::PlayingLock`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::PlayingLock"), [`jkxSaberMoveController::ShowFrame`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ShowFrame") |
| — | [`jkxSaberMoveController::ShowFrame`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ShowFrame") | [M036](#m036) · Retained · presentation |
| — | [`DisarmHeldSaber`](../../src/game/jkx/weapon/SaberMoveController.cpp "DisarmHeldSaber") | — |
| — | [`RejectLock`](../../src/game/jkx/weapon/SaberMoveController.cpp "RejectLock") | — |
| — | [`jkxSaberMoveController::BeginSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::BeginSaberLock") | [M034](#m034), [M035](#m035) · Renamed from `BeginPair` |
| — | [`jkxSaberMoveController::Pressure`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Pressure") | [M038](#m038) · Retained · component of paired rule |
| — | [`LockReleaseDuration`](../../src/game/jkx/weapon/SaberMoveController.cpp "LockReleaseDuration") | — |
| — | [`jkxSaberMoveController::PlayLockRelease`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::PlayLockRelease") | [M040](#m040), [M041](#m041) · Retained · presentation |
| — | [`jkxSaberMoveController::BreakSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::BreakSaberLock") | [M041](#m041) · Renamed from `FinishPair` |
| — | [`jkxSaberMoveController::UpdateSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::UpdateSaberLock") | [M038](#m038) · Renamed from `HoldPair` |
| — | [`ResolveFlightMissiles`](../../src/game/jkx/weapon/SaberMoveController.cpp "ResolveFlightMissiles") | [M045](#m045) · Retained · shared contact pass |
| — | [`jkxSaberMoveController::ResolveContacts`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ResolveContacts") | [M026](#m026), [M029](#m029), [M042](#m042) · Retained · shared contact pass |

### [src/game/jkx/weapon/SaberMoveController.h](../../src/game/jkx/weapon/SaberMoveController.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`FlyingHiltMask`](../../src/game/jkx/weapon/SaberMoveController.h "FlyingHiltMask") | — |
| — | [`Current`](../../src/game/jkx/weapon/SaberMoveController.h "Current") | — |
| — | [`PairedWith`](../../src/game/jkx/weapon/SaberMoveController.h "PairedWith") | — |
| — | [`Paired`](../../src/game/jkx/weapon/SaberMoveController.h "Paired") | — |
| — | [`StartTime`](../../src/game/jkx/weapon/SaberMoveController.h "StartTime") | — |
| — | [`EndTime`](../../src/game/jkx/weapon/SaberMoveController.h "EndTime") | — |
| — | [`LockWeaponUntil`](../../src/game/jkx/weapon/SaberMoveController.h "LockWeaponUntil") | — |
| — | [`Blocking`](../../src/game/jkx/weapon/SaberMoveController.h "Blocking") | — |
| — | [`Play`](../../src/game/jkx/weapon/SaberMoveController.h "Play") | Calls [`jkxSaberMoveController::BindPose`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::BindPose"), [`jkxSaberMoveController::MayStart`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::MayStart"), [`jkxSaberMoveController::PlaySwingSound`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::PlaySwingSound") |

### [src/game/jkx/weapon/SaberMoveData.cpp](../../src/game/jkx/weapon/SaberMoveData.cpp)

Declaration, data table or other file-level reference.

### [src/game/jkx/weapon/SaberMoveData.h](../../src/game/jkx/weapon/SaberMoveData.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`FrontalSaberCut`](../../src/game/jkx/weapon/SaberMoveData.h "FrontalSaberCut") | — |
| — | [`SaberBounceForAttack`](../../src/game/jkx/weapon/SaberMoveData.h "SaberBounceForAttack") | [M023](#m023) · Renamed from `BounceForAttack` |
| — | [`SaberInBrokenParry`](../../src/game/jkx/weapon/SaberMoveData.h "SaberInBrokenParry") | [M020](#m020) · Renamed from `InBrokenParry` |
| — | [`DeflectionMove`](../../src/game/jkx/weapon/SaberMoveData.h "DeflectionMove") | [M030](#m030) · Retained · component of paired rule |
| — | [`GuardSkillDraw`](../../src/game/jkx/weapon/SaberMoveData.h "GuardSkillDraw") | — |
| — | [`WeakGuardBreak`](../../src/game/jkx/weapon/SaberMoveData.h "WeakGuardBreak") | — |
| — | [`SaberInTransitionAny`](../../src/game/jkx/weapon/SaberMoveData.h "SaberInTransitionAny") | [M019](#m019) · Already aligned |
| — | [`CanStartJumpAttack`](../../src/game/jkx/weapon/SaberMoveData.h "CanStartJumpAttack") | Calls [`SaberInTransitionAny`](../../src/game/jkx/weapon/SaberMoveData.h "SaberInTransitionAny") |
| — | [`AttackingAtClash`](../../src/game/jkx/weapon/SaberMoveData.h "AttackingAtClash") | Calls [`SaberInTransitionAny`](../../src/game/jkx/weapon/SaberMoveData.h "SaberInTransitionAny") |
| — | [`DefendingAtClash`](../../src/game/jkx/weapon/SaberMoveData.h "DefendingAtClash") | — |
| — | [`AttackAgainstGuard`](../../src/game/jkx/weapon/SaberMoveData.h "AttackAgainstGuard") | — |
| — | [`ResolveGuardSP`](../../src/game/jkx/sp/weapon/SaberGuard.inl "ResolveGuardSP") | — |
| — | [`CanKnockAwaySP`](../../src/game/jkx/sp/weapon/SaberGuard.h "CanKnockAwaySP") | [M022](#m022) · Retained · component of paired rule |
| — | [`BrokenParryForParry`](../../src/game/jkx/weapon/SaberMoveData.h "BrokenParryForParry") | [M021](#m021) · Renamed from `BrokenParryForGuard` |
| — | [`CanDisarmOnParry`](../../src/game/jkx/weapon/SaberMoveData.h "CanDisarmOnParry") | — |
| — | [`BrokenGuardDisarm`](../../src/game/jkx/weapon/SaberMoveData.h "BrokenGuardDisarm") | — |
| — | [`ParryKnockdown`](../../src/game/jkx/weapon/SaberMoveData.h "ParryKnockdown") | [M032](#m032) · Retained · component of paired rule |
| — | [`KnockdownRecovery`](../../src/game/jkx/weapon/SaberMoveData.h "KnockdownRecovery") | [M128](#m128) · Retained · combined rules |
| — | [`CutDisarmVelocity`](../../src/game/jkx/weapon/SaberMoveData.h "CutDisarmVelocity") | [M014](#m014) · Retained · geometry or physics |
| — | [`SpecialSaberPower`](../../src/game/jkx/weapon/SaberSweep.h "SpecialSaberPower") | — |

### [src/game/jkx/weapon/SaberOffense.h](../../src/game/jkx/weapon/SaberOffense.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`StrongJumpAttack`](../../src/game/jkx/weapon/SaberOffense.h "StrongJumpAttack") | [M008](#m008) · Retained · combined rules |
| — | [`FlipOverVelocity`](../../src/game/jkx/weapon/SaberOffense.h "FlipOverVelocity") | [M009](#m009) · Retained · geometry or physics |
| — | [`FlipOverMove`](../../src/game/jkx/weapon/SaberOffense.h "FlipOverMove") | — |
| — | [`FlipOverAttack`](../../src/game/jkx/weapon/SaberOffense.h "FlipOverAttack") | [M009](#m009) · Retained · combined rules |
| — | [`SaberContactTolerance`](../../src/game/jkx/weapon/SaberOffense.h "SaberContactTolerance") | — |
| — | [`SaberInSpecialAttack`](../../src/game/jkx/weapon/SaberOffense.h "SaberInSpecialAttack") | [M017](#m017) · Renamed from `SpecialAttackClip` |
| — | [`SpinningSaberAnim`](../../src/game/jkx/weapon/SaberOffense.h "SpinningSaberAnim") | [M017](#m017) · Renamed from `SpinningSaberPose` |
| — | [`InSpecialJump`](../../src/game/jkx/weapon/SaberOffense.h "InSpecialJump") | [M017](#m017) · Renamed from `SpecialJumpPose` |
| — | [`SaberSweepUsesArc`](../../src/game/jkx/weapon/SaberOffense.h "SaberSweepUsesArc") | Calls [`SaberInTransitionAny`](../../src/game/jkx/weapon/SaberMoveData.h "SaberInTransitionAny"), [`SaberInSpecialAttack`](../../src/game/jkx/weapon/SaberOffense.h "SaberInSpecialAttack"), [`InSpecialJump`](../../src/game/jkx/weapon/SaberOffense.h "InSpecialJump") |
| — | [`SpinFlipOrRollPose`](../../src/game/jkx/weapon/SaberOffense.h "SpinFlipOrRollPose") | Calls [`SpinningSaberAnim`](../../src/game/jkx/weapon/SaberOffense.h "SpinningSaberAnim") |
| — | [`MasterSaberDefender`](../../src/game/jkx/weapon/SaberOffense.h "MasterSaberDefender") | — |
| — | [`PowerLevelForSaberAnim`](../../src/game/jkx/weapon/SaberOffense.h "PowerLevelForSaberAnim") | [M013](#m013) · Renamed from `SaberPosePower` |
| — | [`BreaksOrdinaryGuard`](../../src/game/jkx/weapon/SaberOffense.h "BreaksOrdinaryGuard") | Calls [`PowerLevelForSaberAnim`](../../src/game/jkx/weapon/SaberOffense.h "PowerLevelForSaberAnim"), [`SaberInSpecialAttack`](../../src/game/jkx/weapon/SaberOffense.h "SaberInSpecialAttack") |
| — | [`TryBladeParry`](../../src/game/jkx/weapon/SaberOffense.h "TryBladeParry") | — |
| — | [`PlaySaberEntitySparks`](../../src/game/jkx/weapon/SaberOffense.h "PlaySaberEntitySparks") | [M033](#m033) · Retained · presentation |
| — | [`Begin`](../../src/game/jkx/weapon/SaberOffense.h "Begin") | — |
| — | [`IsActive`](../../src/game/jkx/weapon/SaberOffense.h "IsActive") | — |
| — | [`Cancel`](../../src/game/jkx/weapon/SaberOffense.h "Cancel") | — |
| — | [`Save`](../../src/game/jkx/weapon/SaberOffense.h "Save") | — |
| — | [`Restore`](../../src/game/jkx/weapon/SaberOffense.h "Restore") | — |

### [src/game/jkx/weapon/SaberPresentation.cpp](../../src/game/jkx/weapon/SaberPresentation.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`jkxSaberPresentation::~jkxSaberPresentation`](../../src/game/jkx/weapon/SaberPresentation.cpp "jkxSaberPresentation::~jkxSaberPresentation") | — |
| — | [`jkxSaberPresentation::Clear`](../../src/game/jkx/weapon/SaberPresentation.cpp "jkxSaberPresentation::Clear") | — |
| — | [`jkxSaberPresentation::Present`](../../src/game/jkx/weapon/SaberPresentation.cpp "jkxSaberPresentation::Present") | [M056](#m056) · Retained · presentation |
| — | [`jkxSaberPresentation::ClearTrail`](../../src/game/jkx/weapon/SaberPresentation.cpp "jkxSaberPresentation::ClearTrail") | — |
| — | [`jkxSaberPresentation::ClearBladeLight`](../../src/game/jkx/weapon/SaberPresentation.cpp "jkxSaberPresentation::ClearBladeLight") | — |
| — | [`jkxSaberPresentation::ClearBladeHalo`](../../src/game/jkx/weapon/SaberPresentation.cpp "jkxSaberPresentation::ClearBladeHalo") | — |
| — | [`jkxSaberPresentation::PresentBladeHalo`](../../src/game/jkx/weapon/SaberPresentation.cpp "jkxSaberPresentation::PresentBladeHalo") | — |
| — | [`jkxSaberPresentation::ClearBladeStreak`](../../src/game/jkx/weapon/SaberPresentation.cpp "jkxSaberPresentation::ClearBladeStreak") | — |
| — | [`jkxSaberPresentation::PresentBladeStreak`](../../src/game/jkx/weapon/SaberPresentation.cpp "jkxSaberPresentation::PresentBladeStreak") | — |
| — | [`jkxSaberPresentation::PresentTrail`](../../src/game/jkx/weapon/SaberPresentation.cpp "jkxSaberPresentation::PresentTrail") | [M056](#m056) · Retained · presentation |
| — | [`jkxSaberPresentation::PresentScorch`](../../src/game/jkx/weapon/SaberPresentation.cpp "jkxSaberPresentation::PresentScorch") | [M057](#m057) · Retained · presentation |
| — | [`BladeClashEffect`](../../src/game/jkx/weapon/SaberPresentation.cpp "BladeClashEffect") | [M033](#m033), [M059](#m059) · Retained · presentation |
| — | [`ClearBladeClash`](../../src/game/jkx/weapon/SaberPresentation.cpp "ClearBladeClash") | — |
| — | [`DrawBladeClash`](../../src/game/jkx/weapon/SaberPresentation.cpp "DrawBladeClash") | [M059](#m059) · Retained · presentation |

### [src/game/jkx/weapon/SaberPresentation.h](../../src/game/jkx/weapon/SaberPresentation.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`jkxSaberPresentation`](../../src/game/jkx/weapon/SaberPresentation.h "jkxSaberPresentation@1") | — |
| — | [`IsVisible`](../../src/game/jkx/weapon/SaberPresentation.h "IsVisible") | — |
| — | [`BladeHandle`](../../src/game/jkx/weapon/SaberPresentation.h "BladeHandle") | — |
| — | [`jkxSaberPresentation`](../../src/game/jkx/weapon/SaberPresentation.h "jkxSaberPresentation@2") | — |

### [src/game/jkx/weapon/SaberSweep.h](../../src/game/jkx/weapon/SaberSweep.h)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`SaberClampFraction`](../../src/game/jkx/weapon/SaberSweep.h "SaberClampFraction") | — |
| — | [`SaberClosestPoints`](../../src/game/jkx/weapon/SaberSweep.h "SaberClosestPoints") | [M025](#m025) · Retained · geometry or physics |
| — | [`SaberIntercepts`](../../src/game/jkx/weapon/SaberSweep.h "SaberIntercepts") | [M025](#m025) · Retained · geometry or physics |
| — | [`SeparatedTriangles`](../../src/game/jkx/weapon/SaberSweep.h "SeparatedTriangles") | — |
| — | [`SweepTrianglesMeet`](../../src/game/jkx/weapon/SaberSweep.h "SweepTrianglesMeet") | [M025](#m025) · Retained · geometry or physics |
| — | [`SaberOffenseSupported`](../../src/game/jkx/weapon/SaberSweep.h "SaberOffenseSupported") | — |
| — | [`SaberStyleIndex`](../../src/game/jkx/weapon/SaberSweep.h "SaberStyleIndex") | — |
| — | [`SaberStyleDamageDef`](../../src/game/jkx/weapon/SaberSweep.h "SaberStyleDamageDef") | — |
| — | [`SaberDamageScale`](../../src/game/jkx/weapon/SaberSweep.h "SaberDamageScale") | — |
| — | [`SaberArcIncrement`](../../src/game/jkx/weapon/SaberSweep.h "SaberArcIncrement") | — |
| — | [`SaberStrikeDirection`](../../src/game/jkx/weapon/SaberSweep.h "SaberStrikeDirection") | — |
| — | [`SaberArcFinished`](../../src/game/jkx/weapon/SaberSweep.h "SaberArcFinished") | — |
| — | [`SaberBladeLengthAt`](../../src/game/jkx/weapon/SaberSweep.h "SaberBladeLengthAt") | — |
| — | [`FlipDamageWindow`](../../src/game/jkx/weapon/SaberSweep.h "FlipDamageWindow") | — |
| — | [`HeldSweepContinuous`](../../src/game/jkx/weapon/SaberSweep.h "HeldSweepContinuous") | — |

### [src/game/jkx/weapon/WeaponFire.cpp](../../src/game/jkx/weapon/WeaponFire.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`jkxWeaponFire::Equipped`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::Equipped") | — |
| — | [`jkxWeaponFire::OutOfAmmoChange`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::OutOfAmmoChange") | — |

### [src/game/jkx/weapon/WeaponSaber.cpp](../../src/game/jkx/weapon/WeaponSaber.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`ValidLookCorpse`](../../src/game/jkx/weapon/WeaponSaber.cpp "ValidLookCorpse") | — |
| — | [`SaberLookEnemy`](../../src/game/jkx/weapon/WeaponSaber.cpp "SaberLookEnemy") | — |
| — | [`PlayerLookEnemy`](../../src/game/jkx/sp/LookEnemy.h "PlayerLookEnemy") | — |
| — | [`KeepLookEnemy`](../../src/game/jkx/weapon/WeaponSaber.cpp "KeepLookEnemy") | — |
| — | [`UpdatePlayerLookEnemy`](../../src/game/jkx/weapon/WeaponSaber.cpp "UpdatePlayerLookEnemy") | [M066](#m066) · Retained · component of paired rule |
| — | [`PlayerSaberOpticsActive`](../../src/game/jkx/weapon/WeaponSaber.cpp "PlayerSaberOpticsActive") | — |
| — | [`DownForSaberAttack`](../../src/game/jkx/weapon/WeaponSaber.cpp "DownForSaberAttack") | — |
| — | [`AimedPlayerCut`](../../src/game/jkx/weapon/WeaponSaber.cpp "AimedPlayerCut") | [M004](#m004), [M005](#m005) · Retained · combined rules |
| — | [`UpdateParryFall`](../../src/game/jkx/weapon/WeaponSaber.cpp "UpdateParryFall") | [M128](#m128) · Retained · component of paired rule |
| — | [`jkxWeaponSaber::PlayerPain`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::PlayerPain") | [M065](#m065) · Retained · component of paired rule |
| — | [`jkxWeaponSaber::PlayParryKnockdown`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::PlayParryKnockdown") | [M032](#m032) · Retained · presentation |
| — | [`jkxWeaponSaber::PlayThrowReaction`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::PlayThrowReaction") | Calls [`jkxSaberMoveController::UpdateSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::UpdateSaberLock"), [`idPlayer::StartSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl "idPlayer::StartSaberAttackPose"), [`idPlayer::StopSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl "idPlayer::StopSaberAttackPose") |
| — | [`jkxWeaponSaber::AdjustSaberAttackStates`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::AdjustSaberAttackStates") | [M058](#m058), [M130](#m130) · Renamed from `FilterSaberInput` |
| — | [`PlayerBlocking`](../../src/game/jkx/weapon/WeaponSaber.cpp "PlayerBlocking") | — |
| — | [`PlayerThrowForward`](../../src/game/jkx/weapon/WeaponSaber.cpp "PlayerThrowForward") | — |
| — | [`SaberTint`](../../src/game/jkx/weapon/WeaponSaber.cpp "SaberTint") | — |
| — | [`jkxWeaponSaber::~jkxWeaponSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::~jkxWeaponSaber") | Calls [`jkxWeaponSaber::ClearThrow`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::ClearThrow") |
| — | [`jkxWeaponSaber::Spawn`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::Spawn") | — |
| — | [`jkxWeaponSaber::ReleaseLooseHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::ReleaseLooseHilt") | Calls [`jkxWeaponSaber::ClearThrow`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::ClearThrow"), [`jkxWeaponSaber::DropHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::DropHilt") |
| — | [`jkxWeaponSaber::CleanupWeapon`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::CleanupWeapon") | Calls [`jkxWeaponSaber::ClearThrow`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::ClearThrow") |
| — | [`jkxWeaponSaber::Think`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::Think") | Calls [`jkxSaberMoveController::UpdateSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::UpdateSaberLock"), [`StopFlightSound`](../../src/game/jkx/weapon/SaberBlade.h "StopFlightSound"), [`idPlayer::StopSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl "idPlayer::StopSaberAttackPose") |
| — | [`jkxWeaponSaber::ToggleSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::ToggleSaber") | [M073](#m073) · Retained · component of paired rule |
| — | [`jkxWeaponSaber::InterceptsMelee`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::InterceptsMelee") | Calls [`SaberIntercepts`](../../src/game/jkx/weapon/SaberSweep.h "SaberIntercepts"), [`jkxWeaponSaber::TraceBlade`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::TraceBlade") |
| — | [`jkxWeaponSaber::GuardBolt`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::GuardBolt") | [M053](#m053) · Retained · component of paired rule |
| — | [`jkxWeaponSaber::DeflectBolt`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::DeflectBolt") | Calls [`jkxSaberMoveController::ReflectedBoltDirection`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ReflectedBoltDirection"), [`idPlayer::TrySaberGuard`](../../src/game/jkx/weapon/PlayerSaber.inl "idPlayer::TrySaberGuard") |
| — | [`jkxWeaponSaber::HoldingGuard`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::HoldingGuard") | — |
| — | [`jkxWeaponSaber::CanGuardHeldBlade`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::CanGuardHeldBlade") | — |
| — | [`jkxWeaponSaber::PlayBladeReaction`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::PlayBladeReaction") | [M031](#m031) · Retained · presentation |
| — | [`jkxWeaponSaber::PlayGuard`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::PlayGuard") | — |
| — | [`PlayerBlocksSaberLaunch`](../../src/game/jkx/weapon/WeaponSaber.cpp "PlayerBlocksSaberLaunch") | — |
| — | [`jkxWeaponSaber::UsingForceInFlight`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::UsingForceInFlight") | — |
| — | [`SpendSaberThrowForce`](../../src/game/jkx/weapon/WeaponSaber.cpp "SpendSaberThrowForce") | [M132](#m132) · Retained · component of paired rule |
| — | [`jkxWeaponSaber::LaunchSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::LaunchSaber") | [M047](#m047) · Renamed from `StartThrow` |
| — | [`ForceGestureOwnsTorso`](../../src/game/jkx/weapon/WeaponSaber.cpp "ForceGestureOwnsTorso") | — |
| — | [`jkxWeaponSaber::ReleaseGuidingPose`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::ReleaseGuidingPose") | Calls [`idPlayer::StopSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl "idPlayer::StopSaberAttackPose") |
| — | [`jkxWeaponSaber::UpdateGuidingPose`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::UpdateGuidingPose") | Calls [`SaberInBrokenParry`](../../src/game/jkx/weapon/SaberMoveData.h "SaberInBrokenParry"), [`idPlayer::StartSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl "idPlayer::StartSaberAttackPose") |
| — | [`jkxWeaponSaber::LoseHeldSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::LoseHeldSaber") | [M050](#m050) · Retained · component of paired rule |
| — | [`jkxWeaponSaber::KnockAwayThrow`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::KnockAwayThrow") | Calls [`jkxWeaponSaber::DropHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::DropHilt") |
| — | [`jkxWeaponSaber::DropHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::DropHilt") | [M050](#m050) · Retained · component of paired rule |
| — | [`jkxWeaponSaber::UpdateDroppedHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::UpdateDroppedHilt") | [M051](#m051), [M116](#m116) · Retained · combined rules |
| — | [`jkxWeaponSaber::ReturnSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::ReturnSaber") | [M049](#m049) · Renamed from `ReturnThrow` |
| — | [`jkxWeaponSaber::ClearThrow`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::ClearThrow") | [M048](#m048) · Retained · component of paired rule |
| — | [`jkxWeaponSaber::ThrowTarget`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::ThrowTarget") | [M052](#m052) · Retained · combined rules |
| — | [`jkxWeaponSaber::ReadThrow`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::ReadThrow") | — |
| — | [`jkxWeaponSaber::RunThrownSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::RunThrownSaber") | [M046](#m046) · Renamed from `UpdateThrow` |
| — | [`jkxWeaponSaber::PresentFlyingHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::PresentFlyingHilt") | Calls [`jkxWeaponSaber::ClearThrow`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::ClearThrow") |
| — | [`jkxWeaponSaber::InterruptMoveForForceThrow`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::InterruptMoveForForceThrow") | — |
| — | [`jkxWeaponSaber::StopSwing`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::StopSwing") | Calls [`idPlayer::StopSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl "idPlayer::StopSaberAttackPose") |
| — | [`jkxWeaponSaber::StorePlayerStyle`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::StorePlayerStyle") | [M074](#m074) · Retained · component of paired rule |
| — | [`jkxWeaponSaber::RestorePlayerStyle`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::RestorePlayerStyle") | [M074](#m074) · Retained · component of paired rule |
| — | [`jkxWeaponSaber::SaveEquipped`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::SaveEquipped") | — |
| — | [`jkxWeaponSaber::RestoreEquipped`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::RestoreEquipped") | Calls [`jkxWeaponSaber::RestorePlayerStyle`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::RestorePlayerStyle") |
| — | [`jkxWeaponSaber::BindRestoredModels`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::BindRestoredModels") | — |
| — | [`jkxWeaponSaber::Save`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::Save") | — |
| — | [`jkxWeaponSaber::Restore`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::Restore") | — |
| — | [`jkxWeaponSaber::CurrentBladeLength`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::CurrentBladeLength") | — |
| — | [`jkxWeaponSaber::SetBladeTravel`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::SetBladeTravel") | Calls [`idPlayer::StartSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl "idPlayer::StartSaberAttackPose"), [`idPlayer::StopSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl "idPlayer::StopSaberAttackPose") |
| — | [`jkxWeaponSaber::ClearBlade`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::ClearBlade") | Calls [`jkxSaberMoveController::ClearBladeHistory`](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ClearBladeHistory"), [`idPlayer::StopSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl "idPlayer::StopSaberAttackPose"), [`UpdateHeldSaberHum`](../../src/game/jkx/weapon/SaberBlade.h "UpdateHeldSaberHum") |
| — | [`jkxWeaponSaber::ClearFirstPersonHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::ClearFirstPersonHilt") | — |
| — | [`jkxWeaponSaber::PresentFirstPersonHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::PresentFirstPersonHilt") | [M060](#m060) · Retained · presentation |
| — | [`jkxWeaponSaber::PresentBlade`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::PresentBlade") | [M058](#m058) · Retained · presentation |
| — | [`jkxWeaponSaber::ReadAttackingBlade`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::ReadAttackingBlade") | Calls [`jkxWeaponSaber::TraceBlade`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::TraceBlade") |
| — | [`jkxWeaponSaber::TraceBlade`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::TraceBlade") | [M026](#m026), [M042](#m042) · Retained · component of paired rule |
| — | [`jkxWeaponSaber::PresentContact`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::PresentContact") | [M033](#m033) · Retained · presentation |
| — | [`jkxWeaponSaber::OffenseRank`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::OffenseRank") | — |
| — | [`jkxWeaponSaber::UpdateHandMount`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::UpdateHandMount") | [M043](#m043) · Retained · presentation |
| — | [`jkxWeaponSaber::ReadBladeSocket`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::ReadBladeSocket") | [M043](#m043) · Retained · presentation |
| — | [`jkxWeaponSaber::State_Raise`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::State_Raise") | [M072](#m072) · Retained · SDK dispatch |
| — | [`jkxWeaponSaber::State_Lower`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::State_Lower") | [M072](#m072) · Retained · SDK dispatch |
| — | [`jkxWeaponSaber::State_Idle`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::State_Idle") | [M001](#m001) · Retained · SDK dispatch |
| — | [`jkxWeaponSaber::State_Fire`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::State_Fire") | [M001](#m001) · Retained · SDK dispatch |
| — | [`PlayerRearAttack`](../../src/game/jkx/weapon/WeaponSaber.cpp "PlayerRearAttack") | [M006](#m006) · Retained · presentation |
| — | [`jkxWeaponSaber::SelectSpecial`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::SelectSpecial") | [M007](#m007) · Retained · combined rules |
| — | [`jkxWeaponSaber::StartSpecial`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::StartSpecial") | — |
| — | [`jkxWeaponSaber::StartMove`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::StartMove") | Calls [`idPlayer::StartSaberAttackPose`](../../src/game/jkx/weapon/PlayerSaber.inl "idPlayer::StartSaberAttackPose") |
| — | [`jkxWeaponSaber::AdvanceSaberAttack`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::AdvanceSaberAttack") | [M001](#m001), [M004](#m004) · Renamed from `AdvancePlayerAttack` |

### [src/game/jkx/weapon/WeaponSaber.h](../../src/game/jkx/weapon/WeaponSaber.h)

Declaration, data table or other file-level reference.

### [src/tools/q3converter/Q3Convert.cpp](../../src/tools/q3converter/Q3Convert.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`PrepareCampaignRunners`](../../src/tools/q3converter/Q3Convert.cpp "PrepareCampaignRunners") | [M142](#m142) · Retained · asset conversion |
| — | [`ExportSkeletal`](../../src/tools/q3converter/Q3SkeletalExport.inl "ExportSkeletal") | — |
| — | [`AppendDismemberProbabilities`](../../src/tools/q3converter/Q3Convert.cpp "AppendDismemberProbabilities") | — |
| — | [`ReadTrooperRank`](../../src/tools/q3converter/Q3Convert.cpp "ReadTrooperRank") | — |
| — | [`ExportJK2ForceAudio`](../../src/tools/q3converter/Q3Convert.cpp "ExportJK2ForceAudio") | — |
| — | [`ExportClassicDatapad`](../../src/tools/q3converter/Q3Convert.cpp "ExportClassicDatapad") | — |
| — | [`ExportClassicHud`](../../src/tools/q3converter/Q3Convert.cpp "ExportClassicHud") | — |
| — | [`ExportJK2DirectionalSaber`](../../src/tools/q3converter/Q3Convert.cpp "ExportJK2DirectionalSaber") | — |
| — | [`ReadJK2SaberTag`](../../src/tools/q3converter/Q3Convert.cpp "ReadJK2SaberTag") | — |
| — | [`AppendJK2SaberTag`](../../src/tools/q3converter/Q3Convert.cpp "AppendJK2SaberTag") | — |
| — | [`ExportJK2WeaponPresentation`](../../src/tools/q3converter/Q3Convert.cpp "ExportJK2WeaponPresentation") | — |
| — | [`ExportJK2SaberContacts`](../../src/tools/q3converter/Q3Convert.cpp "ExportJK2SaberContacts") | — |
| — | [`ExportJK2Duelist`](../../src/tools/q3converter/Q3Convert.cpp "ExportJK2Duelist") | [M075](#m075), [M078](#m078) · Retained · asset conversion |
| — | [`ExportJK2JediHilts`](../../src/tools/q3converter/Q3Convert.cpp "ExportJK2JediHilts") | [M043](#m043) · Retained · asset conversion |
| — | [`ExportJK2PlayerSaber`](../../src/tools/q3converter/Q3Convert.cpp "ExportJK2PlayerSaber") | — |
| — | [`ExportJK2SaberStyles`](../../src/tools/q3converter/Q3Convert.cpp "ExportJK2SaberStyles") | — |
| — | [`ExportJK2KylePresentation`](../../src/tools/q3converter/Q3Convert.cpp "ExportJK2KylePresentation") | — |
| — | [`ExportJK2PlayerBowcaster`](../../src/tools/q3converter/Q3Convert.cpp "ExportJK2PlayerBowcaster") | — |
| — | [`ExportJK2PlayerDisruptor`](../../src/tools/q3converter/Q3Convert.cpp "ExportJK2PlayerDisruptor") | — |
| — | [`ConvertWithNamespace`](../../src/tools/q3converter/Q3Convert.cpp "ConvertWithNamespace") | Calls [`ExportJK2Duelist`](../../src/tools/q3converter/Q3Convert.cpp "ExportJK2Duelist"), [`ExportJK2JediHilts`](../../src/tools/q3converter/Q3Convert.cpp "ExportJK2JediHilts") |

### [src/tools/q3converter/Q3Icarus.cpp](../../src/tools/q3converter/Q3Icarus.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`FormatActorSet`](../../src/tools/q3converter/Q3Icarus.cpp "FormatActorSet") | — |

### [src/tools/q3converter/Q3Map.cpp](../../src/tools/q3converter/Q3Map.cpp)

| Line | Definition | Crosswalk |
|---:|---|---|
| — | [`WriteMap`](../../src/tools/q3converter/Q3Map.cpp "WriteMap") | [M142](#m142) · Retained · asset conversion |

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

- [tools/build/stage_pit_duelists.py](../../tools/build/stage_pit_duelists.py) — [`limb_assets`](../../tools/build/stage_pit_duelists.py#L11), [`publish`](../../tools/build/stage_pit_duelists.py#L86), [`stage_jedi_voices`](../../tools/build/stage_pit_duelists.py#L247), [`build_pit_navigation`](../../tools/build/stage_pit_duelists.py#L289), [`check_pit_navigation`](../../tools/build/stage_pit_duelists.py#L310), [`crc`](../../tools/build/stage_pit_duelists.py#L313), [`run`](../../tools/build/stage_pit_duelists.py#L365)
- [tools/tests/duelist_spawn_runtime.py](../../tools/tests/duelist_spawn_runtime.py) — [`schedule_reserve_checkpoint`](../../tools/tests/duelist_spawn_runtime.py#L14), [`watch`](../../tools/tests/duelist_spawn_runtime.py#L22), [`schedule_loose_hilt`](../../tools/tests/duelist_spawn_runtime.py#L48), [`watch`](../../tools/tests/duelist_spawn_runtime.py#L56), [`check_kejim_routes`](../../tools/tests/duelist_spawn_runtime.py#L126), [`check_combat_route_trace`](../../tools/tests/duelist_spawn_runtime.py#L190), [`check_guard_follow`](../../tools/tests/duelist_spawn_runtime.py#L208), [`check_crossed_guard`](../../tools/tests/duelist_spawn_runtime.py#L228), [`check_player_parry_timing`](../../tools/tests/duelist_spawn_runtime.py#L262), [`check_player_knockaway`](../../tools/tests/duelist_spawn_runtime.py#L298), [`check_knockaway_restore`](../../tools/tests/duelist_spawn_runtime.py#L330), [`sequence`](../../tools/tests/duelist_spawn_runtime.py#L340), [`check_player_broken_guard`](../../tools/tests/duelist_spawn_runtime.py#L358), [`check_player_guard_disarm`](../../tools/tests/duelist_spawn_runtime.py#L380), [`main`](../../tools/tests/duelist_spawn_runtime.py#L405), [`transitions`](../../tools/tests/duelist_spawn_runtime.py#L2151), [`hilt_samples`](../../tools/tests/duelist_spawn_runtime.py#L2726), [`blade_samples`](../../tools/tests/duelist_spawn_runtime.py#L2799)
- [tools/tests/force_jump_runtime.py](../../tools/tests/force_jump_runtime.py) — [`run`](../../tools/tests/force_jump_runtime.py#L12), [`case`](../../tools/tests/force_jump_runtime.py#L21)
- [tools/tests/jedi_bolt_target.py](../../tools/tests/jedi_bolt_target.py) — [`main`](../../tools/tests/jedi_bolt_target.py#L10)
- [tools/tests/pit_battle_report.py](../../tools/tests/pit_battle_report.py) — [`observe`](../../tools/tests/pit_battle_report.py#L22), [`sample`](../../tools/tests/pit_battle_report.py#L31), [`read_battle`](../../tools/tests/pit_battle_report.py#L35), [`main`](../../tools/tests/pit_battle_report.py#L71)
- [tools/tests/pit_saber_exchange.py](../../tools/tests/pit_saber_exchange.py) — [`check_player_pass_damage`](../../tools/tests/pit_saber_exchange.py#L20), [`check_shielded_contact`](../../tools/tests/pit_saber_exchange.py#L36), [`pit_fixture_script`](../../tools/tests/pit_saber_exchange.py#L78), [`battle_clock`](../../tools/tests/pit_saber_exchange.py#L218), [`watch`](../../tools/tests/pit_saber_exchange.py#L231), [`report_swing_reach`](../../tools/tests/pit_saber_exchange.py#L273), [`check_fast_player_sweeps`](../../tools/tests/pit_saber_exchange.py#L296), [`check_pit_force_speed`](../../tools/tests/pit_saber_exchange.py#L329), [`check_torso_power`](../../tools/tests/pit_saber_exchange.py#L357), [`check_player_style_contact`](../../tools/tests/pit_saber_exchange.py#L403), [`wound_timing_commands`](../../tools/tests/pit_saber_exchange.py#L423), [`report_wound_timing`](../../tools/tests/pit_saber_exchange.py#L440), [`wound_replay_commands`](../../tools/tests/pit_saber_exchange.py#L466), [`desann_guard_commands`](../../tools/tests/pit_saber_exchange.py#L537), [`report_desann_guard`](../../tools/tests/pit_saber_exchange.py#L553), [`neutral_aim_commands`](../../tools/tests/pit_saber_exchange.py#L571), [`check_swing_audio`](../../tools/tests/pit_saber_exchange.py#L611), [`check_neutral_aim`](../../tools/tests/pit_saber_exchange.py#L633), [`check_natural_lock_restore`](../../tools/tests/pit_saber_exchange.py#L678), [`report_wound_trials`](../../tools/tests/pit_saber_exchange.py#L741), [`check_hilt_rebounds`](../../tools/tests/pit_saber_exchange.py#L838), [`check_wound_movement`](../../tools/tests/pit_saber_exchange.py#L859), [`check_pain_reload`](../../tools/tests/pit_saber_exchange.py#L876), [`check_wounded_replay`](../../tools/tests/pit_saber_exchange.py#L901), [`check_player_finisher_health`](../../tools/tests/pit_saber_exchange.py#L928), [`report_player_lock_results`](../../tools/tests/pit_saber_exchange.py#L944), [`check_npc_lock_finishers`](../../tools/tests/pit_saber_exchange.py#L969), [`report_battle_timeout`](../../tools/tests/pit_saber_exchange.py#L995), [`check_force_during_throw`](../../tools/tests/pit_saber_exchange.py#L1024), [`check_throw_tracking`](../../tools/tests/pit_saber_exchange.py#L1042), [`check_flight_strafe`](../../tools/tests/pit_saber_exchange.py#L1095), [`check_guided_release`](../../tools/tests/pit_saber_exchange.py#L1105), [`check_flight_reload`](../../tools/tests/pit_saber_exchange.py#L1147), [`distance_requests`](../../tools/tests/pit_saber_exchange.py#L1157), [`outcome`](../../tools/tests/pit_saber_exchange.py#L1163), [`check_dropped_hilt_reload`](../../tools/tests/pit_saber_exchange.py#L1185), [`outcome`](../../tools/tests/pit_saber_exchange.py#L1193), [`report_jedi_decisions`](../../tools/tests/pit_saber_exchange.py#L1222), [`check_wall_chase`](../../tools/tests/pit_saber_exchange.py#L1553), [`check_player_jump_attack`](../../tools/tests/pit_saber_exchange.py#L1590), [`check_player_lunge`](../../tools/tests/pit_saber_exchange.py#L1622), [`check_lunge_travel`](../../tools/tests/pit_saber_exchange.py#L1644), [`check_rear_attacks`](../../tools/tests/pit_saber_exchange.py#L1666), [`report_ledge_exchange`](../../tools/tests/pit_saber_exchange.py#L1743), [`check_npc_grip`](../../tools/tests/pit_saber_exchange.py#L1778), [`angle_error`](../../tools/tests/pit_saber_exchange.py#L1815), [`check_lightning_resistance`](../../tools/tests/pit_saber_exchange.py#L1862), [`check_npc_lightning`](../../tools/tests/pit_saber_exchange.py#L1876), [`check_attack_voices`](../../tools/tests/pit_saber_exchange.py#L1907), [`check_hilt_deflection_voices`](../../tools/tests/pit_saber_exchange.py#L1933), [`report_deflections`](../../tools/tests/pit_saber_exchange.py#L1953), [`check_single_frame_recoil`](../../tools/tests/pit_saber_exchange.py#L1973), [`check_parry_fall`](../../tools/tests/pit_saber_exchange.py#L1988), [`check_held_disarm`](../../tools/tests/pit_saber_exchange.py#L2010), [`report_held_fire`](../../tools/tests/pit_saber_exchange.py#L2072), [`report_attack_playback`](../../tools/tests/pit_saber_exchange.py#L2089), [`resumed_gait`](../../tools/tests/pit_saber_exchange.py#L2243), [`check_blade_length`](../../tools/tests/pit_saber_exchange.py#L2574), [`blade_intervals`](../../tools/tests/pit_saber_exchange.py#L2584), [`report_running_cut_phase`](../../tools/tests/pit_saber_exchange.py#L2630), [`report_matched_blades`](../../tools/tests/pit_saber_exchange.py#L2661), [`describe`](../../tools/tests/pit_saber_exchange.py#L2670), [`main`](../../tools/tests/pit_saber_exchange.py#L2676), [`yaw`](../../tools/tests/pit_saber_exchange.py#L4166), [`before_catch`](../../tools/tests/pit_saber_exchange.py#L4307)
- [tools/tests/saber_body_intervals.py](../../tools/tests/saber_body_intervals.py) — [`main`](../../tools/tests/saber_body_intervals.py#L9)
- [tools/tests/saber_contact_runtime.py](../../tools/tests/saber_contact_runtime.py) — [`deflection_cases`](../../tools/tests/saber_contact_runtime.py#L283), [`check_catch_attack`](../../tools/tests/saber_contact_runtime.py#L306), [`check_brush_throw`](../../tools/tests/saber_contact_runtime.py#L400), [`check_maglock_face`](../../tools/tests/saber_contact_runtime.py#L469), [`check_maglock_release`](../../tools/tests/saber_contact_runtime.py#L629), [`holstered_commands`](../../tools/tests/saber_contact_runtime.py#L712), [`check_holstered_recovery`](../../tools/tests/saber_contact_runtime.py#L740), [`check_throw_ranks`](../../tools/tests/saber_contact_runtime.py#L784), [`check_consecutive_cuts`](../../tools/tests/saber_contact_runtime.py#L839), [`main`](../../tools/tests/saber_contact_runtime.py#L867), [`acceleration`](../../tools/tests/saber_contact_runtime.py#L1736), [`parts`](../../tools/tests/saber_contact_runtime.py#L1747), [`masks`](../../tools/tests/saber_contact_runtime.py#L1752), [`visible`](../../tools/tests/saber_contact_runtime.py#L1756), [`check_region_counts`](../../tools/tests/saber_contact_runtime.py#L1932)
- [tools/tests/saber_cut_markers.py](../../tools/tests/saber_cut_markers.py) — [`main`](../../tools/tests/saber_cut_markers.py#L11)
- [tools/tests/saber_fixture.py](../../tools/tests/saber_fixture.py) — [`main`](../../tools/tests/saber_fixture.py#L11)
- [tools/tests/saber_glm_replay.py](../../tools/tests/saber_glm_replay.py) — [`asset`](../../tools/tests/saber_glm_replay.py#L13), [`integer`](../../tools/tests/saber_glm_replay.py#L23), [`name_at`](../../tools/tests/saber_glm_replay.py#L27), [`source_surfaces`](../../tools/tests/saber_glm_replay.py#L31), [`source_axes`](../../tools/tests/saber_glm_replay.py#L78), [`replay`](../../tools/tests/saber_glm_replay.py#L83)
- [tools/tests/saber_hit_markers.py](../../tools/tests/saber_hit_markers.py) — [`u32`](../../tools/tests/saber_hit_markers.py#L10), [`name`](../../tools/tests/saber_hit_markers.py#L14), [`member`](../../tools/tests/saber_hit_markers.py#L18), [`verify`](../../tools/tests/saber_hit_markers.py#L27)
- [tools/tests/saber_lock_restore.py](../../tools/tests/saber_lock_restore.py) — [`unranked_reborn`](../../tools/tests/saber_lock_restore.py#L12), [`schedule_contact`](../../tools/tests/saber_lock_restore.py#L29), [`watch`](../../tools/tests/saber_lock_restore.py#L36), [`check_sweeps`](../../tools/tests/saber_lock_restore.py#L68), [`check_falling_hilt`](../../tools/tests/saber_lock_restore.py#L108), [`check_grounded_follow`](../../tools/tests/saber_lock_restore.py#L127), [`main`](../../tools/tests/saber_lock_restore.py#L140)
- [tools/tests/saber_lock_timeout.py](../../tools/tests/saber_lock_timeout.py) — [`check_winner_followup`](../../tools/tests/saber_lock_timeout.py#L9), [`main`](../../tools/tests/saber_lock_timeout.py#L59)
- [tools/tests/saber_maglock_doors.py](../../tools/tests/saber_maglock_doors.py) — [`brush_entry`](../../tools/tests/saber_maglock_doors.py#L23), [`check_map`](../../tools/tests/saber_maglock_doors.py#L42), [`lump`](../../tools/tests/saber_maglock_doors.py#L43), [`rows`](../../tools/tests/saber_maglock_doors.py#L47), [`main`](../../tools/tests/saber_maglock_doors.py#L84)
- [tools/tests/saber_maglock_gallery.py](../../tools/tests/saber_maglock_gallery.py) — [`vec`](../../tools/tests/saber_maglock_gallery.py#L21), [`entity`](../../tools/tests/saber_maglock_gallery.py#L25), [`dot`](../../tools/tests/saber_maglock_gallery.py#L30), [`__init__`](../../tools/tests/saber_maglock_gallery.py#L35), [`row`](../../tools/tests/saber_maglock_gallery.py#L43), [`model`](../../tools/tests/saber_maglock_gallery.py#L47), [`texture_matrix`](../../tools/tests/saber_maglock_gallery.py#L51), [`extract`](../../tools/tests/saber_maglock_gallery.py#L74), [`rotate`](../../tools/tests/saber_maglock_gallery.py#L107), [`point`](../../tools/tests/saber_maglock_gallery.py#L110), [`check_standing_cuts`](../../tools/tests/saber_maglock_gallery.py#L207), [`main`](../../tools/tests/saber_maglock_gallery.py#L226), [`run`](../../tools/tests/saber_maglock_gallery.py#L241)
- [tools/tests/saber_move_data.py](../../tools/tests/saber_move_data.py) — [`uncomment`](../../tools/tests/saber_move_data.py#L7), [`rows`](../../tools/tests/saber_move_data.py#L11), [`check_lock_entries`](../../tools/tests/saber_move_data.py#L16), [`audit`](../../tools/tests/saber_move_data.py#L68), [`identities`](../../tools/tests/saber_move_data.py#L73), [`transitions`](../../tools/tests/saber_move_data.py#L93)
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

M008 covers the Outcast SP launch. The Academy SP equivalent is `PM_SaberJumpForwardAttackMove` in `code/game/bg_panimate.cpp`. The table generated from matching names misses this pairing. See the [four source definitions and JKX owners](jkx-sourcemap.md#saberstrong-leap).

Both campaigns launch the ordinary forward leap at 200 units per second along view yaw and 180 upward. Both multiplayer selectors use 300 forward and 280 upward. JKX uses StrongJumpAttack in SP and the shared network branch of SelectSpecial for MP. The impaired Outcast MP fixture covers launch and movement. Academy MP has the impulse but different admission rules. See [the launch review](#saber-strong-leap).

The per-hilt override is an [OpenJK extension](#saber-leap-override). Default Academy SP dual and staff selection now exists independently of those overrides.

### Deferred Academy Moves page

With Academy saber support, restore the Moves tab for Acrobatics, Fast, Medium, Strong, Dual and Staff. Check learned-style availability, localized instructions, preview model and animation, hilt and blade attachments, and jump, roll and saber sounds. Until then neither mouse nor keyboard selects that page.

## Four-way source candidates

Generate the [local source and ownership tables](jkx-sourcemap.md#reproduction) for this subsystem. Name matches require semantic review.

### Academy lateral attack and Speed leap

Academy bg_panimate.cpp selects CART_LEFT and ARIAL_RIGHT under legacy attack controls (lines 3605 and 3524). Only the grounded alternatives inside the comment blocks are inactive. The right aerial chains directly to LS_A_TR2BL. The three Academy rows follow the Outcast table without shifting its identities. The MP snapshot reader continues to cap legal values at LS_REFLECT_LL. The existing controller owns full-body playback. Staff, dual overrides and alternate Force Focus controls remain separate.

JK3SP movement asks jkxWeaponSaber::RestrictsMovement for per-actor and equipped saber restrictions on rolls, flips, wall moves and cartwheels. Full .sab binding and aggregation across two sabers remain open. The existing torso/legs controller and ground-gait IK gate continue to own playback and placement.

Academy Rage follow-up. Both SubmitBlade and SubmitThrow use AdjustSaberDamage. The held attack power, PM_SaberLockStrength and PM_SaberLockBreak disarm roll now consume separate active and recovery modifiers. No ranked dual-saber bonuses in the single-saber implementation. Native arithmetic verified. Lock outcomes are source comparisons.

### Academy saber configuration baseline

M043 covers one Outcast weapon mount. Outcast SP WP_SetSaberModel and MP WP_SaberPositionUpdate have no per-hilt .sab inventory. Academy SP [WP_SaberParseParms](../../references/OpenJK/code/game/wp_saberLoad.cpp#L1989) supplies blade defaults, [WP_SetSaber](../../references/OpenJK/code/game/wp_saberLoad.cpp#L2101) equips two slots and [WP_SaberStyleValidForSaber](../../references/OpenJK/code/game/wp_saberLoad.cpp#L270) filters active hilts. Academy MP bg_saberLoad.c has independent equipment and player-state ownership. No network coverage is inferred.

Retail base archives contain 30 definitions in 17 files, 21 model paths, five two-bladed staff definitions named dual_1 through dual_5, one sword and 24 single definitions including empty. Separate definition identity from mesh identity. Slot activation, current and extended lengths in game units, colors and pending stance belong to each wielder. The existing cinematic extraction only validates single_1. Attack transitions, multi-blade contacts and breakage are combat responsibilities.

### Academy SP catalog conversion

Native Q3Sabers.inl reads the effective ext_data/sabers archives. Running tools/build/convert_yavin.py sabers against installed Academy produced 29 native definitions from 30 entries in 17 files, 19 distinct rendered models and seven sounds. The empty entry has no drawable mesh. Yoda references a missing saber_yoda/saber_w.glm and remains unavailable. Blade transforms derive from each GLM. This verifies asset generation only.

### Academy SP equipment selection

Saber.inl validates both slots before replacing either. SaberAttackCycle selects the secondary hilt or staff blade before ordinary style cycling. Active style 6 or 7 requests the converted Academy stance. Existing attack playback still uses medium until the separate combat milestone. Single-style unlock filtering, NPC loadouts and breakage remain open. No MP snapshot fields changed.

### Academy SP blade presentation

The primary hilt uses the bound world model. PresentAdditionalBlades uses the equipped character's left hand and an independent native animator, or the staff's second socket on the right-hand model. Both use the shared blade renderer. The default 3-unit radius preserves the original widths. The second blade is visual only until contact accumulation supports multiple sweeps per actor.

### Academy SP equipment ownership follow-up

SaberCommand dispatches by the effective actor title and mode. The shared weapon retains the Outcast style cycle and one-argument color setting. The Academy command handles one-based hilt and blade indices, g_fighting_style, saved known single styles, and offhand or staff activation before cycling. Yavin starts with medium when no style is configured. The campaign unlock path and custom definitions with additional forbidden styles remain unverified. JK3MP receives no SP equipment state.

The converted Academy Reborn uses the retail reborn definition and its 32-unit blade. The GLM shared with Tavion is converted once. NPC dual equipment, cinematic substitution, breakage and the full attack sets remain open. The empty marker carries no drawable equipment. Source-only checks cover the player drop definition and disabled primary throw rejection.

### Academy SP combat inventory

The two SP bg_panimate tables agree on every field of 118 shared rows and all 64 quadrant transitions. Academy adds 44 identities including four mounted moves. Three already had JKX IDs. Preserve the existing IDs and compare by name. Shared data does not establish common PM_SetSaberMove behavior. JK2MP prediction keeps its own range and JK3MP bg_saber.c remains a separate reference. Before combat integration, selection substituted medium for styles 6 and 7, and SubmitBlade suppressed all further submissions from one controller per frame.

### Academy style playback

The common controller now resolves dual and staff attack groups directly. The table validator compares all 162 Academy rows and resolves 666 combat animations for each Jaden family and Academy Reborn. The four mounted identities are data only. Verified a right-to-left input cut, including windup and return, for dual and staff on Yavin1b. This replaces the earlier medium substitution. It does not establish strike damage.


### Academy blade passes and power windows

JK3SP selects SaberPowerJK3 for the equipped attack and animation time. JK2 keeps PowerLevelForSaberAnim. SubmitBlade associates the rendered segment, guard clip and saved sweep with the hilt and blade index. ResetBladeSample invalidates one segment without discarding its siblings. The expanded SP history changes the save layout. MP snapshots are unchanged.

Yavin1b real attack commands produced power 2 and base damage 5 on indices 0/8 and 0/1. This checks inputs to contact resolution, not final victim damage or independent clash outcomes. The sweep fixture checks timed special windows.


### Academy special requests

PM_CanDoKata and G_TryingKataAttack map to the JK3SP two-button request before throw, grounded direction and energy tests, then controller acceptance before payment. Crouch plus forward selects the dual or staff spin. Single-saber lunges retain the shared path. Authored kata overrides, full airborne special sequencing and target-conditioned finishers remain unqualified.


### Academy paired lock binding (M037)

WP_SabersCheckLock2 keeps the original poses for two single sabers. For Academy duels involving dual or staff, BeginSaberLock selects top or side clips by both styles and requires both animations before binding. G_CheckIncrementLockAnim maps to IncrementLockJK3. AdvanceLockJK3 offsets each side in its own direction. PlayingLock verifies the torso against the saved clip. The ordinary release uses the pair's winning and losing clips. The old hand finisher is restricted to the legacy path. Superbreak selection, natural entry frequency, mixed-title lock presentation and the full opponent matrix remain open.

The converted clip audit resolves 722 distinct bindings per Jaden family and Academy Reborn. A controlled staff versus single entry on Yavin1b resumed with a repeated frame and identical deadline after loading. Both actors played their paired break clips. This fixture requests entry explicitly, so it cannot establish natural lock arbitration.


### Academy timed attack movement

G_TryingJumpForwardAttack, PM_CheckJumpForwardAttackMove and G_CheckClampUcmd feed AdjustAttackJK3 and AttackMotionJK3. The actor's command is reserved for the current frame. The controller's accepted pose clock drives subsequent forward input and takeoff via native player physics. The fixture checks the move ID because Q4 abbreviates numeric suffixes in AnimName. Higher ranks are scoped to the test player.

Yavin1b logged the first dual takeoff at 400 ms, both staff butterfly variants at 1790 ms remaining across two trials, and staff kata at 2846 ms remaining. Each applied 250 units/s vertically and yielded a powered damage sample. The dual second launch requires support in its second window and was only checked in the native fixture. Camera offsets, roll cancellation and attack-specific hull adjustment remain open.


### Academy chain limits and paired targets

PM_SaberKataDone applies Rage recovery before active Rage or a primary hilt maxChain. CanChain uses the wielder supplied by both player and Jedi callers. The fallback medium draw and strong momentum rules are common for named cuts. Dual and staff ordinarily allow continued chaining. Native checks exercise conflicting overrides, finite limits and delegation.

PM_SetSaberMove and G_CheckEnemyPresence map to DualAttackJK3 for the human player. With the actor facing along X and opposing Reborn at ±72 on Y, a left input replaced the ordinary start with BOTH_A6_LR for 1000 ms. Both blades contributed powered samples. The test establishes selection, not damage to both targets. The front/back branch and grounded stab-down require further gameplay qualification.

Remaining differences include complete autonomous offhand and staff use by Jedi, knockdown recovery inhibition during a finisher, simultaneous multi-blade reaction arbitration, special kick and pull sequences, alternate hilt move overrides, flight while wielding a second saber and superbreak decisions. Academy MP combat remains outside this SP evidence.

Academy duelists retain multiple known styles and hilt identities from NPC_stats. Verify blade execution separately.

Jedi held submission uses the shared controller index layout for the 40 converted Academy profiles. Contact history stays in the controller. Offhand flight and disarm need separate runtime checks.

Academy flight treats only hilt zero as thrown. See [dual flight](jkx-jedi-source-inventory.md#dual-saber-flight) for NPC offhand control and collision ownership.

Boss Kyle grabs use the saved controller partner, clip, deadline and 150 ms damage debounce for PA_1 and PA_3. The victim owns damage windows and release. Timing under interruption, fatal blows and mid-pair reload need live evidence.

### Academy rider attacks

The four mounted moves use the held controller and blade resolver. The current seat is excluded from its own rider's victim list. See [hand changes, reload and contact evidence](jkx-vehicle-source-inventory.md#exposed-rider-saber).

Mounted Academy cuts retain priority over a grounded impact. See [armed Swoop recovery](jkx-vehicle-source-inventory.md#armed-swoop-recovery) for both hand variants and the interrupted terrain request.

## Campaign saber speed

SP g_active.cpp applies backward strike before spin and held attack. [MovementSpeed](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::MovementSpeed") reads the committed style, separate from a pending switch. Outcast uses its original strike set. Academy includes the additional attacks through hilt bash, six exempt leaping transitions and 33 additional spinning transitions. Dual and staff take medium penalties. Rage recovery precedes each equipped hilt's moveSpeedScale with integer truncation. Yavin1b verified both 212 forward cases, while the backward, leap and multiplier cases have native fixture coverage. Non-unit hilt declarations and held-client movement remain unverified. MP does not call this policy.

### Academy controller outcomes

The [move controller](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::SetSaberMove") owns playback after input selection. Academy’s inclusive transition range ends at `LS_T1_BL__L`. Its two broken-parry ranges are contiguous in the [shared enumeration](../../src/game/jkx/weapon/SaberMoveData.h "SaberInBrokenParry"). The two comparisons establish range membership only.

[Attack power](../../src/game/jkx/jk3sp/weapon/SaberCombat.h "SaberPowerJK3") feeds the sampled blade. Posed body intervals and per-victim accumulation precede damage. Earlier powered samples do not demonstrate final health loss or simultaneous reactions across both hilts. The paired lock reload above supports pose restoration and bilateral release. Orientation exceptions, every contest frame and interruption precedence remain partial.

The [Jedi flight review](jkx-jedi-source-inventory.md#academy-duel-outcomes) supersedes the earlier offhand caveat for mounting. Academy throws only the primary hilt. Disarm permutations remain separate.

## Academy multiplayer single saber

Both campaigns retain their blade-depth and special-move rules. Both multiplayer titles now enter the held controller through the MP player type and submit posed sweeps for the local client and server. The server owns wounds. The client restores snapshot deadlines and [replays](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::ReplaySaberWounds") unacknowledged contact decisions without applying damage. The attack end time is local replay metadata only.

Academy's codemp CheckSaberDamage and G_GetAttackDamage differ from JK2MP. Idle damage is one with a 350 ms deadline after contact. A miss does not write that deadline. Body hits also set a 100 ms attack deadline. Fast and medium ordinary cuts request 35 and 60, reduced to 24 and 30 against an equipped saber outside Siege. Strong attacks use the remaining animation time. Native fixtures cover these reductions, ramp samples, flip and lunge tail cutoffs and strict deadline boundaries. Saber blocks, special move eligibility, per-blade debouncing, Siege exceptions, disarmament and dual/staff behavior still require separate qualification.

Before the change FFA2 logged slot 2 input without a cut. With latency 100, both the local client and server recorded move 22 at 18208 ms, move 8 at 18448 and move 29 at 18752. The actual torso clips were BOTH_S2_S1__R, BOTH_A2__R__L and BOTH_R2__L_S1. This verifies a free swing. Damage to an opponent requires an independent check.

A second FFA2 run with two clients at latency 100 matched both owners through moves 20, 6 and 27. Medium style played BOTH_A2_BL_TR from 18720 to 19020 ms. Fast style played BOTH_A1_BL_TR from 44768 to 44935 ms. The snapshot high-water mark was 3121 of 4096 bits.
Outcast Pit contact regression at latency 100 preserved two medium 60-point hits at 21200 and 22480 ms and replicated the server health sequence from 100 to 40 to -20.

### Multiplayer stance requests

Academy MP uses Cmd_SaberAttackCycle_f on the equipped saber. The offhand toggles fast/dual immediately. The staff changes its blade mask immediately and queues medium/staff until recovery if busy. A fully extended staff blocks launch, and the second blade cannot ignite during flight. FFA2 with two clients at 100 ms verified ready cycles 6 → 1 → 6 and 7 → 2 → 7 on the server and owners. The observer saw staff masks 1/0 then 3/0. Busy staff, in-flight rejection, remote audio and Siege class limits remain unverified.

Both MP implementations of `Cmd_SaberAttackCycle_f` advance from the queued level when busy, otherwise the committed level, wrapping at saber offense. `WP_SaberPositionUpdate` commits on weapon recovery or death. The SP console commands use campaign equipment and learned styles instead. Academy MP additionally checks intermission, hilt capabilities, blade toggles and Siege class limits.

[ApplyImpulseCommand](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::ApplyImpulseCommand") uses the shared [style queue](../../src/game/jkx/mp/SaberStyle.h). This move keeps both two-bit fields and their order. The native fixture checks medium to queued strong, a second request to fast while still busy, release and offense-one wrap. Death timing and the additional Academy cases need separate qualification.

2026-12-15 Outcast Pit MP, two clients at 100 ms. After moving the header, both clients observed the same medium, strong and fast strike clips. The server and owner agreed on queued 2 to 3 and 3 to 1 transitions. Largest baseline stayed 3,084 of 4,096 bits. The native policy fixture passed before and after the move.

Academy single-hilt initialization follows codemp/game/w_force.c `WP_InitForcePowers` and g_client.c `ClientSpawn`. An unconfigured or invalid session starts fast. An existing stance is capped by current offense. [SpawnToPoint](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::SpawnToPoint") retains the committed level from the previous life before clearing prediction. Zero offense keeps a safe internal fast level with no owned saber. The previous initializer always picked medium above rank one. This changes neither Outcast initialization nor snapshot encoding. Cross-map session storage and death during a pending cycle remain unqualified.

2026-12-15 staged Academy checks at 100 ms. Both FFA2 clients entered fast and matched authoritative windup, attack and recovery clips and deadlines. The team-energy caster cycled to medium and retained it from life two to life three. The separate Pit contact fixture explicitly cycled to medium before closing. Both strikes dealt 60 before shields, taking the target from 110 HP and 25 shield to 75 HP and then 15 HP on server and recipient. The largest baseline was still 3,121 of 4,096 bits.

### Academy hilt ownership

Academy SP `WP_SetSaber` and MP `G_SetSaber` / `WP_SetSaber` resolve two slots and exclude a second hilt with a two-handed primary. Outcast uses its own single-hilt equipment. The shared [equipment binding](../../src/game/jkx/jk3/weapon/SaberEquipment.h) resolves converted models and writes the two names, maximum chain, active blade masks and per-blade colors. The campaign still owns saved choices, console rejection, learned styles and starting colors. MP requires separate userinfo validation, fallback to Kyle, team colors and snapshot authority. The structural extraction alone grants no MP coverage.

2026-12-15 staged extraction check. The Academy saber fixture passed dual, staff, color, toggle, saved equipment and invalid combination checks in Yavin1b. Pit kept Outcast presentation without Academy extras.

[Academy MP spawn selection](../../src/game/jkx/jk3mp/SaberLoadout.inl) follows codemp/game/g_client.c ClientSpawn and g_cmds.c G_SetSaber. The server resolves saber1, saber2, color1 and color2 against converted definitions. Kyle, nine single and five staff hilts are selectable. Missing or restricted hilts resolve to Kyle. A two-handed hilt in either slot removes the offhand. Team colors override ordinary colors. The campaign settings remain separate. Siege class overrides, menu selection and detailed combat behavior require separate checks.

FFA2 at 100 ms, two clients. Server and owners agreed on dual 21/7/28 and staff 18/4/25 windup, strike and recovery. The remote observer received staff move 4 with BOTH_A7_TL_BR ending at 45,260 ms. The offhand emitted blade 1 at length 40 and staff blade 2 at length 32. This verifies socket sampling and clip selection. It does not prove separate damage from each blade.

### Academy multiplayer paired contact

The [MP trace](../../src/game/jkx/jk3mp/SaberContact.h "SaberTraceDamageJK3MP") follows codemp CheckSaberDamage and BG_SaberInSpecial for the shared move range. Ordinary dual and staff swings peak at 70 halfway through the strike and shared special attacks peak at 90. Academy-only move selection, including kick, spin and kata exceptions, remains open. Outcast uses its own contact policy.

Before the change, four dual contacts each requested 35. With two clients at 100 ms on the Academy Pit contact fixture, --paired-contact dual observed 44/42/37/42 and staff observed 44/42/37/50. Each matched its strike window, attack deadline, shield split and replicated health. These checks cover paired equipment against a pistol user. They do not isolate which blade touched.

## Academy multiplayer idle cut

M004. After special selection, [AdvanceSaberAttack](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::AdvanceSaberAttack") requests the initial quadrant through [AimedPlayerCut](../../src/game/jkx/weapon/WeaponSaber.cpp "AimedPlayerCut") only for the ready fallback. Academy MP's PM_SaberAttackForMovement (`codemp/game/bg_saber.c`, lines 2522–2531) selects LS_A_T2B there. Outcast MP uses PM_irand_timesync in that branch. Both SP paths retain their existing opponent queries. Normal MP lateral and diagonal input agrees with PM_SaberMoveQuadrantForMovement. Dual opponent substitutions, chains and defended swings need their own checks.

Before the split, FFA2 slot 1 used command times 44032 and 44080 at 100 ms latency. The client chose move 8 and the server move 5. The first acknowledgment arrived at presentation time 44352 after the authoritative windup ended at 44246. The title-specific choice removes the command seed from Academy idle input. It cannot guarantee identical timestamps when commands arrive late.

Staged FFA2 with one local client and with two at 100 ms passed the stricter overhead assertion, phases 24 → 10 → 31 with identical animation deadlines on the successful runs. In a separate impaired run the same overhead began 112 ms early locally. The dual loadout also matched the overhead but failed the subsequent pistol frame comparison. JK2MP Pit's three style draws and strikes agreed, but its blade trace reported an extra active event (1,1,0,1). Keep the timing and activation assertions open.

### Academy held contact scope

[Hand binding](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::UpdateHandMount") is distinct from hilt legality and return. The shared [contact pass](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ResolveContacts") applies server damage. [ReplaySaberWounds](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::ReplaySaberWounds") reconstructs wound deadlines. The [paired contact runs](#academy-multiplayer-paired-contact) measured health changes without identifying the blade. Timing credit remains partial.

### Academy MP leap ownership clarification

The [forward leap](#forward-leap-selection-across-titles) gap concerns the movement request from PM_SaberJumpAttackMove. Academy MP player dispatch and ordinary held contact are active. Neither establishes the forward and vertical launch pair.

## Outcast multiplayer reconciliation

[SubmitBlade](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::SubmitBlade") rejects discontinuous history by frame and hilt displacement. [ResolveContacts](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ResolveContacts") runs local speculative bounce separately from the authoritative trace and body parry. Server response is established. Resolving all overlapping blade and body samples in retail order remains partial.

[RunSaberThrow](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::RunSaberThrow") turns at the outgoing hull contact as thrownSaberTouch does. Raven scans MAX_GENTITIES in saberCheckRadiusDamage. [CheckThrownSaberDamage](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::CheckThrownSaberDamage") scans clients only. The first accepted player starts the wound deadline. A non-player object cannot participate in this scan.

[Think](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::Think") applies network flight before choosing the held presentation. The held model follows the hand and the blade follows the animated socket. MP retains a broken guard's hilt. SP disarm and dropped-hilt recall cannot be inferred from this path. See [presentation differences](jkx-presentation-source-inventory.md#outcast-multiplayer-reconciliation).

## Outcast single-player reconciliation

Source review of JK2SP only. In the held path, fresh neutral input resolves to right while continuation can carry the last end quadrant. The controller reads the transition table before the next cut. Its phase and clip predicates separate recoil, special poses and offensive power. Directional bounce uses the incoming start quadrant. Full chain exceptions, blocked disarm impulses and moving-target strike windows remain open for comparison.

The guard collision owner is [UpdateGuardClip](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::UpdateGuardClip"). A disabled guard unlinks, a wide ready guard covers the defender, and the narrow case follows blade bounds. Flight checks missiles separately. Entity hits reach [PlaySaberEntitySparks](../../src/game/jkx/weapon/SaberOffense.h "PlaySaberEntitySparks"). Hand mounting, blade extension, scorch projection and local first-person visibility have separate presentation decisions.

Two differences remain measurable. Outcast CG_SaberClashFlare accepts ages 1–149 ms. [DrawBladeClash](../../src/game/jkx/weapon/SaberPresentation.cpp "DrawBladeClash") checks the same forward depth and solid occlusion but accepts 0–99 ms. Svcmd_SaberAttackCycle_f checks the equipped saber and pending style. The JK2SP console branch cycles three values directly. Neither discrepancy changes historical playback evidence.

### SP chain selection

Jedi-Outcast@85f5846 and Jedi-Academy@d71d53e code/game/bg_panimate.cpp select links in PM_SaberAnimTransitionAnim (1622–1782) and PM_SaberAnimTransitionMove (3400–3560). OpenJK@260c59c2 preserves the former and adds switch exits/defaults to the latter. PM_SaberKataDone (937–1001 and 1730–1857) and PM_SaberAttackChainAngle survive unchanged. The shared medium limit draws 2–5. Strong draws 2–3 with a named pair before testing momentum, or 0–1 without moves. The 215-degree boundary is intentional here. Academy checks recovery, active Rage and hilt limits before style, allowing unlimited dual and staff chains by default.

[Successor](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Successor") uses the requested intent, phase and transition table. At 95d93b942 the NPC release after recoil duplicates the unnamed draw and omits Academy overrides. PM_SaberStartTransAnim (2055–2091 and 3845–3915) scales playback, independently of selection. OpenJK extends the Academy speed override through BOTH_ROLL_STAB. The native Rate handles civilian and transition timing but lacks Academy fatigue, lance/trident and scepter modifiers. Exact command arbitration across player and NPC input remains a separate verification concern.

**2026-12-17 · Controller correction.** Both releases count an automatic NPC follow-up even on button release (PM_WeaponLightsaber, original Outcast 7254–7261 and Academy 12384–12391, OpenJK 7280–7287 and 12526–12533). The unnamed check now goes through CanChain and consumes a count on acceptance. A repeated ordinary cut keeps the second gate from the retail transition selector. PM_SetSaberMove checks PM_SaberInAttack after the reset cases. Academy adds the appended attacks, including kicks. Its recovery penalty excludes the later dual and staff parries. The civilian slowdown ends before bounce clips in both games. Lance and trident reuse civilian timing, and a mounted offhand scepter adds its own dual-style penalty.

The Release SaberSweepTest covers the policy boundaries including special identity, scepter stacking, guard ranges and per-hilt filtering. Staged and linked DLL SHA-256 4878F34D33F48C9D172431D8CCE38A92057E2A637A2FE26AE62CEFA6946347D3 passed the isolated muted Vulkan 720p Academy and Outcast saber configuration runs. Yavin1b exercised style changes, special moves, save/load and a paired lock. The jkx_academy_sabers.py --recovery fixture sets the recovery deadline directly. Dual start, strike and return all changed rate from 1 to 0.75 and back to 1. The strike durations were 300, 400 and 300 ms. Exact NPC draw sequences still require a shared random-stream replay. The 29 staged hilts are single, staff and Sith sword. No live lance, trident, broad, sai or claw evidence is claimed.

### SP damage effects

The original WP_SaberDamageEffects in code/game/wp_saber.cpp (Outcast 1222–1381 and Academy 1761–1981, same pins as above) groups entry and exit collisions per victim, records the first surface and promotes weak hits against ordinary hostile non-saber NPCs before depth scaling. OpenJK@260c59c2 fixes Outcast hit location indexing and extends Academy with configurable blade effects. Raven Academy WP_SabersDamageTrace 5106–5158 suppresses additional effects on non-primary broad, sai and claw blades independently per hilt. OpenJK also handles flare flags.

[SaberDamageForTrace](../../src/game/jkx/weapon/SaberMoveController.cpp "SaberDamageForTrace") integrates native posed surface intervals. Entity samples retain their own location and damage. Guard resolution can clear a victim before ApplySaberDamage emits the surviving hit. This intentionally avoids an extra confirmed body effect on a parry. Material, actor and bleed hints replace Ghoul2 class lists. At 95d93b942 secondary blade effects have no hilt filter. Academy invulnerable heavy-only brush and turbo-laser exceptions require their converted eligibility flags. No new OpenJK-only custom effect assets are assumed.

**2026-12-17 · Contact correction.** Native SP NPC class now selects the character effect without relying on a humanoid ragdoll name. That fixes organic actors such as the Academy Howler whose swept hit has no material. Ground droids, probes, sentries and interrogators retain sparks. Unported mechanical classes need native identities before their class-specific reactions can be exercised. The broad, sai and claw filter restarts at each eight-slot hilt boundary and leaves damage unchanged. Thrown primary blades keep their normal effects. No change to trace precision, MP commands or damage scaling.

Pit allied-contact initially reported eight strikes against seven counter increments. The eighth landed at 4384 ms after the second script sample but before the END marker. The regression now compares the counter delta only between samples and still checks every hit against health and surface multipliers. Both that saved log and the new live run passed all four multipliers. Reload restored the new run's 0 leg, 3 torso, 1 arm and 0 other counts. Luke–Tavion bridge and walkway runs recorded 303 and 562 matching committed torso samples. Bridge re-engagement landed at 3008 ms. The ordinary walkway run lacked a paired grounded ledge sample.

The Pit edge trace at 12832 ms recorded Luke guiding his flying hilt immediately after takeoff. Outcast PM_WeaponLightsaber permits this torso action during a flip. The verifier accepts BOTH_SABERPULL only on an intervening DUEL_HILT_GUIDE for that actor and tick. Replay accepted the recorded action and rejected both a different tick and incorrect legs.

The strict natural edge run did not reproduce reverse separation after the 6304 ms trade. All five paired grounded samples were level. The controlled fixture originally sampled Luke at 200 health before the skill adjustment to 250, so his first hit at 240 failed to trigger the setup. Sampling after initialization produced an 80-unit drop with Tavion below Luke at 6368 ms and a hit by Tavion at 8992 ms. This verifies recovery after controlled separation. Natural reproduction remains open.

### Saber input

**JK2SP, JK3SP** Weapon input enters AdvanceSaberAttack. Offense rank, active blade and mount gate the request before torso ownership and deadlines. Jedi intent enters separately. A lost torso ends the swing. A committed cut can convert to an eligible jump attack. Full PM_AdjustAttackStates precedence remains outside this weapon block.

**JK2MP, JK3MP** Fire advances held moves after the network correction guard. An idle client with a released button exits before choosing a new cut. An admitted attack can continue through Successor. The weapon gate alone does not reproduce every command rewrite, roll stab and kata override.

058a284f1 identifies the player boundary. Compare pinned Raven 85f5846 and d71d53e with OpenJK 260c59c2 separately. Academy MP OpenJK edits the roll and hilt-specific kata branches of PM_WeaponLightsaber. Replay a release on the first corrected ready frame and check that no new move starts.

### Saber direction

**JK2SP, JK3SP** SaberAttackForMovement and player input share the signed quadrant helper. Jedi intent can instead use enemy position or an authored continuation. A fresh player request seeds right before aim selection. Auto aim, an existing end quadrant and a new direction are distinct inputs.

**JK2MP** AimedPlayerCut draws a neutral opening from command time. AttackBounce passes right as the neutral seed. The helper preserves a left seed, but neither a fresh neutral opening nor a bounce supplies that seed. Neutral continuation passes the end directly.

**JK3MP** AimedPlayerCut opens overhead from ready. Subsequent directional requests use the same signed command helper. The Academy neutral cut agrees with PM_SaberAttackForMovement. Dual opponent substitutions still require separate comparison.

78cf7d852 traces the NPC helpers. 59b8d28ff seeds the MP choice and 9fc94e01a specializes Academy. Compare neutral input from ready and from a left-ending strike with the same command time.

### Saber playback

**JK2SP, JK3SP** MayStart precedes clip resolution and channel binding. BindPose records the accepted move and timing. SetSaberMove alone only writes the move and chain count. Missing clips or failed binds cannot commit playback. Stationary or full-body requests can own both channels. The surrounding generic torso animation paths are only partial counterparts.

**JK2MP, JK3MP** The same admission and native animator binding precede the predicted deadline. Reconciliation may replace the held pose. A rejected bind cannot become a committed attack. Overlapping higher priority animations and alternate stances still need independent interruption coverage.

4dee173ce introduced shared playback. 3aa4617aa traces the counter split and 25cef6c66 the style handling. Academy SP OpenJK adds explicit hilt ready, draw and putaway choices. Check the bound clip separately from the reported move when an override exists.

### Saber transition

**JK2MP, JK3MP** PM_WeaponLightsaber requires a sequential attack from a transition. Successor consults Phase before the next request. Both MP predicates and Phase include LS_T1_BR__R through LS_T1_BL__L, excluding adjacent starts and returns.

25cef6c66 retains the range across the Academy table expansion. The predicate alone gives no credit for the chosen successor.

### Saber chain-link

**JK2MP, JK3MP** PM_SaberAnimTransitionAnim resolves ready, repeat and change of direction. Successor uses the move table and Chain to connect end to start. Start and transition are mandatory follow-ups. JKX can reject a bottom request and uses chainIdle on rejection. Retail returning to ready includes an offset based on newmove. Compare actual callers before treating the offset as reachable.

4dee173ce and 3aa4617aa separate table lookup from stateful admission. Compare the next two moves after an identical repeat, a bottom end and a released attack.

### Saber chain-limit

**JK2SP, JK3SP** Successor tests CanChain before table lookup. Academy SP checks Rage recovery, active Rage and hilt maxChain before style rules. Medium draws 2–5. Strong distinguishes absent moves from named momentum and observes the 135–215 interval. Named character exceptions remain separate.

**JK2MP** PM_SaberKataDone has no move pair. Successor calls CanChain with named cuts on ordinary continuation. Raven uses a synchronized 0–1 limit for strong and 2–5 for medium. JKX uses the simulation RNG and tests named strong cuts against 2–3 plus angle.

**JK3MP** Raven gates mounted continuation before style exceptions and command-synchronized limits. JKX applies campaign overrides only to Academy SP. Unrestricted dual and staff continuation and named strong momentum bounds agree on foot. JKX uses game randomness for thresholds. No vehicle continuation guard here.

3aa4617aa traces the shared gate. OpenJK retains the d71d53e predicate apart from whitespace. At count one compare a named strong 90-degree turn and a 180-degree turn with identical command seed. Perturb unrelated simulation draws before replay. Track the first divergence from the prediction clock separately from 59b8d28ff bounce randomness.

### Saber phase

**JK2MP, JK3MP** Phase groups B1 and D1 reactions for playback. Successor handles the release edge separately. Both MP bounce predicates stop before D1 bottom. JKX includes it as recoil but returns ready on release. Parry, reflection and knockaway predicates also collapse into one guard phase.

Trace the held and released D1 bottom requests separately. Phase identity alone does not establish a repeated cut.

### Saber broken-state

**JK2MP** PM_WeaponLightsaber checks the held move before selecting a broken response. AdvanceSaberAttack consults the predicate during dropped-hilt recovery. Raven JK2MP recognizes H1 only. JKX also includes V1. Ordinary MP clash reachability remains separate.

**JK3MP** Academy checks V1 and H1 separately. The shared predicate uses their contiguous enum interval. V1_BR through H1_BL covers both inclusive ranges. This does not imply that MP can produce every pose.

4998a8d37 ties this predicate to disarm recovery. Inspect both ends of each interval and the first knockaway after H1.

### Saber broken-response

**JK2MP, JK3MP** PM_WeaponLightsaber can reuse a broken pose or choose PM_BrokenParryForParry. The JKX MP contact loop skips the campaign break roll before pose selection. Both MP references choose H1 top for upper guard. The SP random top or bottom helper is not proof of an MP response. The compared MP branch has no such selection.

72bcc0a3c and c8145321c identify the explicit bypass. Earlier JK2MP helper evidence remains historical. Force an upper guard break and check whether an H1 pose is requested before comparing its direction.

### Saber bounce

**JK2MP** PM_SaberInBounce classifies recoil. The actual held or released response lives in PM_WeaponLightsaber. Prediction and contact both call AttackBounce. Release chooses the return for the start quadrant. Holding preserves a changed direction or rerolls the repeated quadrant from command time.

**JK3MP** PM_SaberBounceForAttack chooses B1 by start quadrant. JKX uses the same held transition or released return route as Outcast. Academy bottom and bottom-right both select B1_BR in Raven. A direct transition can skip that pose. Check the contact type before applying the difference.

59b8d28ff traces the reroll and fb587ebb5 the speculative path. Compare held and released commands on the same intercepted cut and inspect the first clip. The JK2 predicate is indexed separately from its response.

### Saber lunge

**JK2SP** Crouched forward fast input requires stance or recent stillness. SP launches at 150 along yaw and 50 upward. A rejected bind prevents the impulse.

**JK3SP** SpecialAttackJK3 considers grounded dual and staff spins before the ordinary crouched fast lunge. The ordinary impulse agrees with Raven. Named actor and equipment spin overrides require separate comparisons.

**JK2MP** From ready, crouched fast forward input with no side movement and an expired attack delay requests a lunge. The launch sets 150 horizontal speed and preserves the previous jump reference.

**JK3MP** The same fast input test runs before airborne checks. Academy also considers staff and dual at this point. The shared 150 impulse does not cover the paired alternatives or the Academy Force cost gate.

e721676d0 traces predicted movement and 6aba22d4c the Academy campaign choices. Compare a grounded crouch attack at zero and sufficient energy with each hilt type.

### Saber flip

**JK2SP, JK3SP** SelectSpecial and Jedi requests use the same height adjustment before choosing stab or slash. View yaw contributes 150 forward. Vertical speed scales with target height and elevation, capped at 400. Impulse selection does not prove spinning view control or moving-target damage.

**JK2MP** Jump conversion and rising medium input require a nearby floor and player trace. Command time selects the clip. The 50 forward and relative height launch tracks the Outcast path. Moving contact remains open.

**JK3MP** JKX reuses the target-dependent Outcast request. Academy comments out the opponent trace and relative height adjustment. Raven sets 150 forward and 400 upward even without a target. JKX can reject an empty lane or launch at 50 with variable height.

32162ce16 shares campaign aim and 57a477781 traces target height. The angle comparison ends at the launch handoff. Compare a rising medium attack in an empty lane and facing a lower target, then measure yaw separately from the contact frame.

### Saber strong-leap

**JK2SP** A strong takeoff from an active cut can select StrongJumpAttack. The SP impulse is 200 forward and 180 up. Contact against a moving opponent remains unqualified.

**JK3SP** AdjustAttackJK3 records the paired jump frame. SelectSpecial chooses dual or a staff side before ordinary single launch. The common SP impulse applies to the single attack only. Dual and staff request their own animation. Moving-target damage remains open.

**JK2MP** SaberJumpAttack allows a forward strong takeoff from a basic cut under 500 ms. StartSpecial calls LaunchSaberAttack after binding. The native impulse is 300 forward and 280 up, with height recorded for landing.

**JK3MP** Academy allows a rising strong forward cut above 100 vertical speed with less than 32 clearance and sufficient Force. The JKX ready branch only admits medium. A strong mid-cut jump can still launch at 300 and 280. The inherited request misses the ready path and has no corresponding forward attack drain here.

ed940c299 traces SP launch, 723546bbb the paired frame and 5f6d58bea the MP request. Compare ready versus a 499 ms strike on identical takeoff, then inspect Force and jumpStart. The impulse alone cannot establish contact timing.

### Saber leap-override

**JK3SP** Raven d71d53e enters style selection directly. OpenJK 260c59c2 checks primary then secondary replacements first. No JKX per-hilt replacement or LS_NONE cancellation. This is a gap against OpenJK only.

**JK3MP** Raven d71d53e sets launch velocity directly. OpenJK tests both hilt overrides before default launch. The missing MP cancellation would select LS_A_T2B instead of the SP no-move result.

Use an explicit primary cancellation and a valid secondary replacement, then cancel both. Compare against the OpenJK branches separately from the original release.

### Saber rear

**JK2SP, JK3SP** Backward input consults the current look enemy before a rear trace. Fast stab eligibility depends on facing, distance and crouch. The player path is separate from enemy-directed Jedi choices.

**JK2MP** A backward command from ready sweeps a player hull 128 units behind the wielder. Fast selects stab and other levels select standing or crouched sweep.

**JK3MP** After the Academy backflip opportunity, PM_SaberAttackForMovement excludes staff from the medium-or-higher branch. JKX uses style one for the stab, so staff can receive a sweep instead. Compare a rear client with and without crouch.

fe49d37b6 traces campaign target selection and 8490db280 the independent MP hull.

### Saber rear-facing

**JK2SP, JK3SP** Jedi watch logic checks the actual legs pose and mirrors a live opponent around the eyes. PM_AdjustAnglesForBackAttack also handles player command angles. The watch target covers NPC orientation only. It cannot supply the controlled player backstab yaw adjustment.

eeabcdaeb traces the NPC flight exclusion. Both MP game/bg_saber.c PM_SaberAttackForMovement candidates concern selection. Their bg_pmove.c leg checks restrict movement without this SP enemy alignment. Turn the target during an SP backstab and compare player yaw to NPC gaze.

### Saber mp-ground-distance

**JK2MP, JK3MP** PM_GroundDistance returns a hull distance over 4096 units. SelectSpecial traces 32 along native gravity and rejects full fraction. The strict under-32 test agrees for the forward cuts. It cannot answer the Academy paired move checks up to 40 units.

5f6d58bea bounds the Outcast query. Compare heights 31, 32 and 40 before reusing this test elsewhere.

### Saber special-pose

**JK2SP, JK3SP** Sweep eligibility reads the live torso clip independently of slowed transitions and the current move. The named jump and spin lists can retain an arc when the move changes. Additional Academy clips need individual coverage.

**JK2MP, JK3MP** The MP weapon block sees animation restrictions. JKX SpecialSaberInput examines the move and start and end times instead. Timed movement suppression is not an independent torso predicate. Compare an interrupted cut with a continuing leg pose.

dbc09a3ab traces the named SP clip tests and e721676d0 the separate command restriction.

### Saber stance

**JK2MP** PM_GetSaberStance maps level to animation. UpdateAnimState reads the active network level on supported ground. Fast, medium and strong choose the corresponding torso clips when locomotion yields. Flight and holster precedence remain separate.

**JK3MP** Raven first returns BOTH_STAND1 for a lost or inactive saber. JKX checks equipped weapon, activation and support before level selection. Dual and staff clips exist. This branch does not explicitly test saberEntityNum loss before choosing the torso.

866affc89 traces the animation branch. SaberDrawStyle is a HUD consumer, while SaberStyle supplies the actual torso decision. Compare idle and returning flight with the same queued level.

### Saber style-cycle

**JK2SP, JK3SP** SaberCommand dispatches by actor. Outcast advances a three-value cvar. Academy toggles the second hilt or blade mask and otherwise scans known single styles. The three-style loop alone cannot establish validity for every hilt and learned style pair.

**JK2MP** ApplyImpulseCommand uses offense and busy state. A pending queue commits after recovery. A pending request should not replace the active style during the cut.

**JK3MP** The Academy impulse requires a saber and delegates paired configurations before the ordinary queue. Immediate offhand changes and queued staff changes are distinct. Siege restrictions remain separate.

53e2ec8de traces campaign configuration and d7d1675e4 the paired MP impulse. Request a style while busy and compare the active torso, pending HUD level and committed level after recovery.

#### Held saber discrepancy checks

These are source findings. The checks below have not been played in this pass.

| JKX block | Affected variant | Check at the first differing decision |
|---|---|---|
| `saber.chain-limit.mp.1` | Both MP | Hold command time constant and change unrelated simulation draws. Check the first accepted continuation and whether the client and server consume the same draw. |
| `saber.broken-response.mp.1` | Both MP | Trace a broken upper guard to the actual MP contact bypass before comparing H1 top. A campaign helper match cannot count as a multiplayer response. |
| `saber.flip.mp.1` | JK3MP | At over 100 upward speed within 32 units of the ground, request the medium cut without an opponent. Raven permits the flip. JKX requires a hit and otherwise loses the launch. |
| `saber.strong-leap.mp.1` | JK3MP | Repeat with strong from ready and during a cut. Record acceptance and Force debit separately from the launch vector. |
| `saber.rear.mp.1` | JK3MP | With a client behind the player and no backflip request, compare staff stab versus a sweep. |
| `saber.strong-leap.sp.1` | JK3SP | Inspect AdjustAttackJK3 manually when the included function changes. Its upmove consumption and jumpAttackFrame write precede the tracked selector. |

### Saber lock-entry

**JK2SP, JK3SP** ResolveContacts admits grounded enemies at 8 to 80 units with at most 18 units of height difference. Both clips must resolve before commitment. The first hull takes half the spacing error and the partner takes the traced remainder. Test obstruction on the first side and loss of either clip.

**JK2MP, JK3MP** The server checks the locking switch, duel mode and 16-unit height gate before pairing. The duel gate supplies false for the private route. Check mutual private duels and Academy Power Duel admission independently of ordinary tournament play.

JKX block history places the spacing correction in f59ccc0ec and paired Academy SP style selection in a0022ba57. Academy checks primary lockability. OpenJK also checks the active second hilt and existing lock animation. Those vetoes remain unconfirmed in JKX. The paired Academy style path requires two Academy SP actors. MP still uses legacy clips.

### Saber lock-pose

**JK2SP, JK3SP** The contest owner sets torso and leg frames and aligns the participants during the hold. Q4 channel frames are zero based. Check opposite frame directions after restoration for paired Academy styles.

**JK2MP, JK3MP** Raven stores saberLockFrame. JKX projects pending local input onto the replicated pose. Verify correction after rejected taps. Academy paired MP orientation is outstanding.

### Saber lock-pressure

**JK2SP** The lower entity advances the pair once per frame using attack edges or NPC input. Luke and Desann start at five. Other fighters depend on offense and difficulty. Check the Rage and recovery adjustment added in b676d69ca.

**JK3SP** The pair samples input before evaluating the last 500 ms of the contest. Academy combines active hilt bonuses, grip and actor modifiers before halving rounded up. JKX retains the unhalved Outcast calculation. Compare identical attack edges with two active hilts.

**JK2MP** ClientThink_real counts three presses per advance. PM_SaberLocked then applies offense plus one. JKX predicts the tap threshold and resolves on the server. Compare both clients at the third tap and deadline.

**JK3MP** ClientThink_real weights a press by style or Rage, recovery, hilt bonuses and optional randomness. One hit buys an advance. JKX spends three taps as in Outcast. A single heavy press can advance retail before JKX even when the frame step agrees.

Compare 85f5846 CODE-mp/game/g_active.c line 1351 and d71d53e codemp/game/g_active.c line 2930. JKX history 01ea591e9 and bd5b569d1 ties input accumulation to predicted presentation. Changing only frame playback would leave the server threshold intact.

### Saber lock-release

**JK2SP, JK3SP** BreakSaberLock distinguishes draw, stalemate and victory and clears linked histories. Paired styles bypass the ordinary finisher. Check death and hidden partners without clearing unrelated animation ownership.

**JK2MP, JK3MP** The server releases both participants and schedules the break pose and displacement. JKX df2c68326 provides the release table. Academy super breaks compare strength plus hits against zero in Raven and a random two to four in OpenJK. Neither choice follows from the Outcast table.

### Saber knockdown

**JK2SP, JK3SP** After an eligible upper parry or lower broken guard, the decision precedes actor-specific clip selection. JKX d87daab9c varies odds with style and disarm and chooses knockdown four when crouched, one otherwise. Check Academy super-break immunity.

Neither MP CheckSaberDamage candidate establishes this body fall. Academy saberCheckKnockdown_BrokenParry concerns the hilt.

### Saber knockaway

**JK2SP, JK3SP** The parry offset supplies the K1 response and the attack start supplies the opposing V1 move. JKX 9019548bf requires both clips. Compare a special attack and a missing defender clip.

**JK3MP** Academy MP can pair K1 with V1. ResolveContacts skips this campaign response in multiplayer. No equivalent pairing found in the bounce route.

The SP WP_SaberKnockaway candidate drops a flying hilt. Its connection to hilt loss is indirect and gives no credit for K1. Outcast MP selects a bounce.

### Saber deflect

**JK2SP, JK3SP** The angular test samples blade motion at contact before binding recoil. JKX aac7580d4 projects onto facing right and vertical at absolute dot 0.25 or higher. Check the top fallback and weak guard below threshold.

**JK3MP** Academy MP evaluates animation quadrants and power after checking ready state and blade freshness. The bounce path lacks the angular selection and 500 ms sample veto.

Outcast MP CheckSaberDamage requests a bounce without this angular decision.

### Saber parry

**JK2SP, JK3SP** Guard selection filters by facing above 0.2 unless the body path applies, then cancels intercepted damage per victim. Check Academy healing, cinematic and super-break exceptions independently of predicted evasion.

**JK2MP, JK3MP** The server considers body before blade interceptions and resolves competing attackers before selecting the guard move. Confirm simultaneous outgoing cuts and competing contacts separately from client defensive intent.

JKX block history 4a15a0b33, 876b2e7d1 and c8145321c separates contact arbitration from the earlier threat estimate.

### Saber disarm-velocity

**JK2SP, JK3SP** The cut uses the attacker view basis and end minus start plus twice forward. Knockaway instead uses the defender block quadrant. JKX 7c4f9f20d and ed8e48c33 distinguish the recipient and scale the blocked release by 250. Check reversed roles independently of lock release.

**JK3MP** Academy CheckSaberDamage can reach saberCheckKnockdown_BrokenParry and pass a motion delta to saberKnockOutOfHand. The JKX held-drop gate excludes multiplayer. Retail tests power and disarm bonuses and floors nonzero impulse magnitude at 20.

Outcast MP lacks this dropped guard path. See Academy d71d53e w_saber.c around line 6336.

### Saber contact

**JK2SP, JK3SP** ResolveContacts traces held passes before guard resolution, then prepares and applies surviving victim damage. The native pass keeps multiple blades separate. Check simultaneous body and guard hits before assuming identical interruption timing.

**JK2MP, JK3MP** The current blade trace precedes compensation on a miss. PrepareDuelDamage commits only the first eligible body and records wounds. Check simultaneous outgoing damage and blocked samples separately from client recoil. Academy and Outcast idle floors differ.

JKX history 4a15a0b33 introduced MP idle and hit handling. 72bcc0a3c separated recoil from parry playback. c8145321c added Academy wound timing.

### Saber guard-clip

**JK2SP, JK3SP, JK2MP, JK3MP** SubmitBlade updates a server-side clip per blade. Disabled blocks and knockdowns unlink it. Wide ready defense expands the actor hull eight units and shifts forward twelve. Raven uses an owned saber entity. Native clip links replace that proxy. Verify removal of the last offhand blade when switching gear.

JKX 05f4e3555 follows the posed blade for tight blocks. acb7e7b9b indexes guard history. The Academy MP initialization scan removes duplicate owners. A server collision clip does not require replication of a second entity.

### Saber mp-reach

**JK2MP** SelectSpecial sweeps a yaw-only box with half extents 15, 15 and 8, ignoring the wielder. The rear 128 and forward 200 unit traces reject non-client slots as in Raven.

**JK3MP** SelectSpecial uses the same rear and forward client traces. Academy accepts ET_NPC as well as ET_PLAYER. JKX 8490db280 rejects hits outside client slots. The distances match but an NPC alone cannot qualify.

### Saber blade-history

**JK2SP, JK3SP** SubmitBlade rejects repeated frames and tracks base and tip independently for each blade. A gap or excessive hilt displacement seeds a new sweep. JKX acb7e7b9b isolates blade histories. Rotation alone can move the tip by two blade lengths. Check a hilt swap at the same origin.

**JK2MP, JK3MP** Position updates preserve endpoints during wound cooldown. A new simulation frame is required for another sample. Compare the first replayed command and a teleport between attacks. Predicted frames cannot replace the authoritative continuity check.

### Saber intercept

**JK2SP, JK3SP** Guard contact rejects excessive separation before testing two swept triangles per blade if required. Both poses use current blade length. Verify near misses and slow motion separately from the contact point estimate.

**JK2MP, JK3MP** The sorted contact pass considers guard separation before body commitment. Academy explicitly calls WP_SabersIntersect on the indexed blade. Compare the native distance shortcut with a nonintersecting sweep before awarding the same outcome.

JKX e0d4c5cf7 concerns realistic-combat distance, bf2986482 the previous tip and fb587ebb5 replay geometry. These are distinct from guard pose selection.

### Saber depth

**JK2SP, JK3SP** TraceSaberBody supplies spans clipped to the wall. Positive depth contributes rounded-up damage and the first surface supplies hit metadata. The native posed mesh replaces Ghoul2. Compare overlapping surfaces and attacks starting inside the hull.

The two MP CheckSaberDamage candidates use hit amounts. Even if native traces produce intervals, PrepareDuelDamage computes from base damage. JKX d53bc1665 changes trace width independently of depth.

### Saber accumulate

**JK2SP, JK3SP** One pass sums contributions by entity. The first named location and severable hit are separate from maximum health fraction. Compare overlapping blades across independent passes. A stronger cap does not necessarily change the damage joint.

**JK3MP** Academy WP_SaberDamageAdd accumulates per victim with the first nonzero direction and point. JKX collects intermediate samples but PrepareDuelDamage resets all pending amounts. Only the first body receives recomputed damage. Repeated samples and a second victim can diverge.

Outcast MP delivers direct G_Damage. The JKX SP accumulation path dates to 6b376dd86. MP selection in 4a15a0b33 and c8145321c limits which totals reach damage.

### Saber attack-window

**JK2MP** CheckSaberDamage can still sample idle contact on attack cooldown. Strict idle expiry advances on a miss. JKX 94fc24a2b and 4a15a0b33 reserve 200 ms per idle trace. Check specials outside ordinary cuts and contact at equality.

**JK3MP** SubmitBlade dispatches through the MP player to SaberTraceDamageJK3MP. The attack wound gate precedes idle sampling. Dual and staff peaks use remaining time. Check moves outside the shared attack interval and broken limb speed scaling.

JKX c8145321c and 2563f35e6 implement Academy timing. OpenJK G_GetAttackDamage passes entity and weapon into speed adjustment and removes unused peak distance. Resolverator returned provisional inline Academy header blocks so the stable mapping anchors the caller.

### Saber move-power

**JK2SP** SubmitBlade reads the torso clip and its start and end times before Speed and Rage adjustments. Check a special clip playing outside its offensive interval.

**JK3SP** Academy SP uses the move, style and elapsed and remaining time before modifiers. JKX acb7e7b9b added the Academy power windows. Check an interrupted pose against its requested move.

**JK3MP** Academy CheckSaberDamage consults G_PowerLevelForSaberAnim for the attacking hilt and the defender. SubmitBlade selects SaberPowerJK3 only for Academy SP. The MP damage ramp is separate from clash strength. Audit per-hilt attacking and defending bonuses before sharing that rule.

Outcast MP passes saberAnimLevel directly. See Academy d71d53e codemp/game/w_saber.c lines 3820 and 4635 for the two power consumers.

### Saber throw

**JK2SP, JK3SP** LaunchSaber checks a fresh alternate input, equipment, optics, hand clearance, rank and 20 energy. RunThrownSaber owns subsequent movement. Academy also rejects competing kata input. Compare script locks and alternate control schemes independently of ordinary launch.

**JK2MP, JK3MP** RunSaberThrow checks hand and power ownership then launches at 400 units per second. saberFirstThrown is the subsequent think callback. JKX shares the 20-point debit and adds an Academy mask gate. Active optics rejection remains unconfirmed in this path.

JKX 6aba22d4c addresses competing Academy attack input. d7d1675e4 changes MP hilt availability. Neither establishes optical exclusion for MP.

### Saber catch

**JK2SP, JK3SP** Within 16 units the player checks start solid, clearance and broken parry before clearing flight and extending the blade. Test obstructed catches separately from expiration of a loose hilt. Clearing the presentation alone does not grant a catch.

**JK2MP, JK3MP** The returning state catches within 32 units and delays another throw by 300 ms. Presentation reconciles a predicted turn before removing the flying model. Compare a short out-and-back between snapshots against the catch deadline.

JKX aa06de461 relocates flight audio. cc223e284 preserves short network turns.

### Saber return

**JK2SP, JK3SP** ReturnSaber changes outbound state unless the parry is broken. The flight loop owns the collision budget and drops the hilt on exhaustion. The player starts with 300 bounces. Compare a returning obstruction with an ordinary brush hit and a disarm.

OpenJK expresses Academy returnDamage as SFL_RETURN_DAMAGE. Neither MP saberMoveBack candidate implements SP bounce exhaustion.

### Saber throw-target

**JK2SP, JK3SP** ThrowTarget sends only rank three through enemy selection. The preferred target precedes a PVS search within 400 units with origin and head visibility checks. Check an occluded head, distant rear targets and the aim fallback. Lower ranks do not acquire this way.

JKX bb5b7b5a8 introduced this player path. Both MP saberFirstThrown candidates use the owner aim trace.

### Saber bolt-guard

**JK2SP, JK3SP** Projectile collision dispatches player hits to DeflectBolt and AI hits to TrySaberBoltParry. The player can enter through manual guard or physical blade contact. A collider hit can bypass the manual wide-ready requirement. Compare missile eligibility and preemptive animation separately from direction selection.

**JK2MP, JK3MP** Server bolt collision reaches DeflectBolt for player contacts. Held guard contact is independent of thrown saber body defense. Check the multiplayer defense rank, shooter attribution and weapon exclusions against the retail missile handler. The campaign direction helper alone does not prove MP equivalence.

JKX 964b42caf concerns the manual guard window. It does not account for the complete missile scan.

### Saber flight-hit

**JK2MP, JK3MP** The command path passes a directly touched entity or scans clients within 50 units, reduced to 30 on the near return. Sight precedes block or damage. Clients predict the turn only. The server spends a 500 ms wound interval and deals 30 on an unblocked client. Check touch ordering against a second nearby client. Academy also handles non-client objects and thrown knockdown.

JKX 3cca1c450 added moving reach. Raven explains the proximity approximation in saberCheckRadiusDamage. Academy has no server Ghoul2 instance for the hilt.

### Saber flight-guard

**JK2MP, JK3MP** The server requests SaberBlockMove with thrown true and zero strength, then requires actual blade reaction playback. Defense ranks reduce facing thresholds by 0.25 for a throw. Compare a busy defender, an absent hilt and the Academy thrown knockdown branch.

JKX 876b2e7d1 connects replay deadlines and thrown defense.

### Saber flight-steering

**JK2MP** Rank two and three steer at 500 after strict 400 and 100 ms deadlines. Release after 500 ms or age over six seconds recalls the hilt. The shared return uses 700 or 1200 with rank three attack held. Check strict equality and the range gate independently.

**JK3MP** Academy preserves outbound cadence but returns at 900 for rank three and 700 otherwise, updating after zero or 50 ms respectively. JKX retains Outcast attack-dependent return and lacks reductions of 100, 150 and 200 below 256, 128 and 64 units. Compare the final approach before the catch.

OpenJK changes the saberMoveBack trace interface and uses a flag for return damage. The speed split is already present in Raven. JKX 802191c94 introduced the prediction path.

### Saber hilt-impact

**JK2SP, JK3SP** Breakables over 50 health take 20 unless glass. Other breakables take twice remaining health. Player impacts also emit sight and sound alerts. Compare a hard surface, glass and surviving brush before equating impact with a return.

**JK2MP, JK3MP** Outbound hull contact starts the turn and supplies the touched slot for the damage pass. Compare world collisions and Academy gravity after deflection. The client list cannot represent every breakable.

JKX 3bb0030ce routes SP alerts through the shared pool.

### Saber flight-reflect

**JK2SP, JK3SP** The flight pass checks missiles against moving geometry separately from a held guard. Compare missile exclusions, multiple candidates and owner transfer independently of a hilt impact.

**JK2MP, JK3MP** WP_SaberPositionUpdate alone does not establish reflection. G_MissileImpact handles CONTENTS_LIGHTSABER and the returning proxy carries those contents. JKX projects network flight for display. No matching remote collision guard was found in the held bolt path.

Compare Outcast 85f5846 g_missile.c line 432 and Academy d71d53e line 555. A direct saber hit can bypass the ordinary block deadline.

### Saber disarm

**JK2SP, JK3SP** Loss uses the hand as origin and passes velocity to DropHilt. A knocked-away throw instead starts at its current position. Check orientation before the first throw and again after catching. Academy equipment exceptions still need comparison.

**JK3MP** Academy saberKnockOutOfHand initiates a loose saber separate from saberBackToOwner. The MP held-drop gate rejects this transition. Ordinary return cannot model a disarm.

JKX e79f71eaa sets initial orientation and 2fb910183 retains caught orientation. Outcast MP saberBackToOwner is not a disarm. OpenJK removed optional immersion feedback from the SP drop.

### Saber recall

**JK2SP, JK3SP** The player checks broken parry before timeout, attack recall or overlap pickup. A blocked pull must leave the hilt loose. Check the settled timer beyond 15 seconds separately from directed recall and physical pickup.

**JK3MP** Academy DownedSaberThink waits for the knock deadline and attack before reactivation. JKX flight has no corresponding downed state. Neither a normal catch nor steering is a recall.

Outcast MP saberBackToOwner has no downed recall. OpenJK removed the optional immersion event from Academy SP WP_SaberPull.

### Saber liquid

**JK2SP** Raven samples the muzzle bolt for water or slime. JKX clears attack and alternate input at the held socket, retracts the player blade and gates Jedi requests using heldSaberInWater. Compare camera takeover with a missing socket and immersion during retraction.

**JK3SP** Raven samples the muzzle bolt for water or slime. JKX uses the held socket for player input and Jedi requests. OpenJK adds a saber-indexed SFL_ON_IN_WATER exception to Academy CG_CheckSaberInWater. The shared JKX point check has no equivalent early return.

The exception is specific to Academy. Compare 85f5846 and d71d53e with 260c59c2. Neither MP WP_SaberPositionUpdate candidate produces the SP socket flag. JKX PresentBlade itself has no SP gate, so suppression in MP needs independent review.

### Saber clash

**JK2SP, JK3SP** The SP impact sets the flash point. JKX tests forward depth and a solid trace before drawing in the active viewport. A 150 ms flash backdated by 50 ms has 100 ms of visible life. The shorter JKX counter preserves that window. Compare occluded and off-screen contacts separately.

**JK2MP, JK3MP** CG_EntityEvent starts the MP flash. JKX sends an instance event and uses real client time on receipt before DrawBladeClash. The 50 ms offset also applies in MP. Check successive accepted events in one presentation tick independently of recoil playback.

Producer evidence comes from 85f5846 wp_saber.cpp line 1397 and cg_event.c line 1472, and d71d53e wp_saber.cpp line 1998 and cg_event.c lines 2384 and 2431. JKX 1fde7d760 established the camera flare, 6ad6929fb added replication and 9dd984508 addressed receipt timing.

### Saber damage-fx

**JK2MP, JK3MP** CheckSaberDamage generates hit events. JKX consumes accepted samples and chooses flesh or mechanical effects before the positive damage check. The Academy SP extra-blade suppression does not apply to MP. Check remote impacts separately from clash messages.

The previously reviewed campaign mappings retain their original evidence. PresentContact skips actors. The accepted swept sample supplies the actor effect.

### Saber mount

**JK2SP, JK3SP** The weapon resolves its world model and hand binding. Changing the primary definition stops the old hum and replaces the blade socket. Additional blades resolve separately. Q4 uses animated joints instead of a Ghoul2 weapon index. Verify missing sockets and offhand replacement independently of the primary mount.

**JK2MP, JK3MP** The player equipment path supplies the hilt identity. UpdateHandMount consumes that identity and PresentAdditionalBlades handles secondary geometry. ClientSpawn and saber configuration are upstream inputs. This mapping credits attachment only, leaving loadout legality and replication separate.

JKX 53e2ec8de ties the equipped definition to model selection. 8649e198c also guards mounted ownership.

### Saber hum

**JK2SP** The player and Jedi supply a held model. UpdateHeldSaberHum starts a loop on BODY3 and clears the marker on stop. Verify dropping, swapping and a failed sound lookup without duplicating a channel.

**JK3SP** Despite its name, CG_StopWeaponSounds adds the primary loop if the second saber remains lit during a throw. JKX player Think requires held flight for the loop. Compare offhand-only flight with both blades off.

**JK2MP** CG_Player selects a listener-relative sound position. CG_DoSaber draws the blade. JKX attaches the loop to the weapon model. Compare a local hand with a followed client.

**JK3MP** CG_Player tests blade length per hilt and avoids a duplicate loop when both sounds match. JKX player Think supplies one held loop. Two different active hilt sounds cannot be established by this path.

The original MP CG_DoSaber candidates supply visual context only. Sound ownership is in CG_Player at 85f5846 cg_players.c line 5151 and d71d53e line 9963. Academy SP uses cg_players.cpp line 5438. JKX b7a44998d introduced secondary presentation.

### Saber blade

**Draw timing, 2026-12-18.** After Q4 samples the player and bound weapon, [UpdateHeldPresentation](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::UpdateHeldPresentation") places the clipped blade in the drawn hilt frame. [UpdateBoundBlade](../../src/game/jkx/weapon/SaberPresentation.cpp "jkxSaberPresentation::UpdateBoundBlade") updates the core, tip, halo, streak and light without replaying contacts or recording trail samples. A free tip uses the native `_roundbeam` model. A semicircle continues the transverse gradient of each layer without an overlapping sprite. Contact endpoints retain the flat `_beam` edge. This is native presentation and leaves combat ownership unchanged.

For a third-person player with an extended blade, enable `g_showPresentationPose 1` and alternate `openq4_testInput 840 right 127` and `openq4_testInput 840 left 127` twice, waiting 840 ms per input. The `bladeFrame` columns are real and simulation milliseconds, right input, hilt and blade-base errors relative to the drawn hand in world units, then actual blade-base, expected blade-base and camera X. Compare moving frames separately from idle.

Yavin1b quicksave, Vulkan 1080p, alternating sidesteps. Blade-base error at the 95th percentile fell from 2.119 units (394 moving frames) to 0.022 (293). Repeating with 1190 ms inputs produced 125–132 units of lateral camera travel per leg and 0.021 units at the 95th percentile across 447 moving frames. This tests the local third-person single blade only. Additional blades and remote players were not qualified here.

**JK2SP, JK3SP** The weapon derives extension and socket orientation before the shared presentation clips against posed models. The render path can disable extras independently. Native gradient geometry, halo and light replace retail drawing. Verify clipping across a second model and partial extension without inferring contact damage.

**JK2MP, JK3MP** Player presentation submits a primary blade and additional configured blades to the same renderer. Check staff extension and secondary lights on remote owners. Prediction and damage authority remain separate.

JKX b7a44998d added Academy offhand and staff geometry. c8145321c connected Academy MP contacts.

### Saber scorch

**JK2SP, JK3SP, JK2MP, JK3MP** Consecutive compatible surface hits form a segment in receiver space. Native decals project the burn before the heat layer. Raven backdates the glow. JKX materials use separate decalInfo lifetimes of ten and six seconds. Compare seams and moving receivers separately from the order of the layers.

The projected mark path predates the camera flare change in 1fde7d760. OpenJK Academy MP uses cg_marks in place of cg_addMarks. JKX honors g_decals and SURF_NOIMPACT.

### Saber first-person

**JK2SP, JK3SP** The local first-person view copies the animated hand model, permits the local view ID and applies the weapon depth hack. Cinematic, private camera, vehicle and spectator views clear it. Check the guiding hand separately when the saber leaves the hand. A replicated world model is not a local overlay.

**JK2MP, JK3MP** The retail view weapon path excludes spectators and intermission. JKX reuses the local animated hand and excludes spectators and remote owners. The generic MP CG_AddViewWeapon path does not prove a dedicated saber overlay. Check follow and intermission camera changes separately.

JKX 8649e198c added the mounted exclusion. The overlay changes visibility without changing the combat socket.

## Consolidated discovery scope

### Scope saber-hilt-break

**Replace a damaged saber hilt on qualifying surface hits** · `saber.hilt-break`

Blade damage to the hilt can replace equipment. Guard recovery cannot restore or test a broken hilt.

- **JK2SP** · excluded · The Academy campaign NPC hilt replacement branch is absent from this combat path.
- **JK2MP** · excluded · The Academy campaign NPC hilt replacement branch is absent from this combat path.
- **JK3SP** · applies · Replace a qualified NPC hilt after blade damage to the weapon surface. A broken parry is a different result. `game/wp_saberLoad.cpp:WP_BreakSaber`
- **JK3MP** · excluded · The Academy campaign NPC hilt replacement branch is absent from this combat path.

Discovery evidence in [equipment utility discovery](jkx-weapon-source-inventory.md#equipment-utility-discovery).

### Scope saber-hilt-reload

**Rebuild equipped hilts and learned styles after reload** · `saber.hilt-reload`

Reload must retain colors and union learned and single-blade styles across equipped hilts.

- **JK2SP** · excluded · This path reparses Academy SP equipment during player initialization and save restoration.
- **JK2MP** · excluded · This path reparses Academy SP equipment during player initialization and save restoration.
- **JK3SP** · applies · Reparse independently named hilts and refresh runtime equipment. `game/g_client.cpp:G_ReloadSaberData`
- **JK3MP** · excluded · This path reparses Academy SP equipment during player initialization and save restoration.

Discovery evidence in [client rig discovery](jkx-combat-source-inventory.md#client-rig-discovery).

### Scope saber-missile-deflection

**Redirect a deflected missile and transfer ownership where legal** · `saber.missile-deflection`

Deflection and targeted reflection have different velocity selection rules.

The `saber.missile-deflection.sp.impact` block follows the lightsaber branch of `G_MissileImpact` into `G_ReflectMissile`. Raven Outcast (`85f5846`) uses successive defense rolls. Academy (`d71d53e8`) excludes gas bombs and increases a nonzero block chance by twice the active Speed rank. OpenJK (`260c59c2`) retains that distinction. In JKX the direct bolt branch of `idProjectile::Collide` passes the Outcast weapon and difficulty decision to player or AI guard handling. This comparison concerns redirection eligibility only. It adds no credit for defensive move selection.

- **JK2SP** · applies · G_MissileImpact calls G_ReflectMissile. After choosing a return direction the latter preserves the original shooter and transfers eligible projectiles to the reflector. Guard selection remains under saber.bolt-guard. `game/g_missile.cpp:G_ReflectMissile`
  - JKX `bfbc90e79` · partial · Collide uses ReflectedBoltDirection after player or Jedi guards for rank-based head aim, shooter fallback and move scatter (10b284b1d). ResolveFlightMissiles applies 0.8 scatter and handles splash separately. RedirectSaberBolt preserves speed and the first shooter in lastEnemy, transfers projectile and clip ownership and Collide filters redirected accuracy (afd122d62). Ownerless bolts simply reverse, and the ForceThrow rocket homing cancellation path is not covered. `saber.missile-deflection.sp.decision`
- **JK2MP** · applies · Deflection redirects velocity and changes owner under weapon-specific exceptions. Flight reflection is only one possible caller. `game/g_missile.c:G_DeflectMissile`
- **JK3SP** · applies · G_MissileImpact calls G_ReflectMissile. After choosing a return direction the latter preserves the original shooter and transfers eligible projectiles to the reflector. Guard selection remains under saber.bolt-guard. `game/g_missile.cpp:G_ReflectMissile`
  - JKX `bfbc90e79` · partial · DeflectBolt and TrySaberBoltParry share held aim, while ResolveFlightMissiles applies flight scatter. RedirectSaberBolt keeps speed and the first shooter while transferring damage credit and clip ownership. Sabers use separate flight state. The held branch uses Outcast defense rolls without Speed. Academy G_MissileImpact forbids WP_NOGHRI_STICK, while Collide defaults unclassified nonsplash AI contacts to reflectable with no explicit gas check. `saber.missile-deflection.sp.decision`
- **JK3MP** · applies · Deflection redirects velocity and changes owner under weapon-specific exceptions. Flight reflection is only one possible caller. `game/g_missile.c:G_DeflectMissile`

Discovery evidence in [native mover and object discovery](jkx-player-source-inventory.md#native-mover-and-object-discovery).

### Scope saber-mp-toggle

**Admit or reject a multiplayer saber toggle** · `saber.mp-toggle`

The input handler can reject a toggle before a holster state is published.

- **JK2SP** · excluded · SP ignition follows the campaign weapon path outside the MP toggle command.
- **JK2MP** · applies · Holster input has flight, grip and weapon gates independent of replicating saber visibility. `game/g_cmds.c:Cmd_ToggleSaber_f`
- **JK3SP** · excluded · SP ignition follows the campaign weapon path outside the MP toggle command.
- **JK3MP** · applies · Holster input has flight, grip and weapon gates independent of replicating saber visibility. `game/g_cmds.c:Cmd_ToggleSaber_f`

Discovery evidence in [match lifecycle discovery](jkx-modes-source-inventory.md#match-lifecycle-discovery).

### Scope saber-profile-parse

**Resolve a named saber profile and its defaults** · `saber.profile-parse`

Profile lookup and keyword parsing are shared dependencies of several independent equipment decisions.

- **JK2SP** · excluded · Outcast has no Academy saber definition parser.
- **JK2MP** · excluded · Outcast has no Academy saber definition parser.
- **JK3SP** · applies · Resolve named saber blocks with defaults, color preservation and keyword dispatch. `game/wp_saberLoad.cpp:WP_SaberParseParms`
- **JK3MP** · applies · The MP parser resolves the requested block or its fallback for Siege and NPC loadouts. `game/bg_saberLoad.c:WP_SaberParseParms`

Discovery evidence in [equipment utility discovery](jkx-weapon-source-inventory.md#equipment-utility-discovery).

## Reverse discovery of MP steering and Siege contact

[SteeringSpeed](../../src/game/jkx/mp/SaberThrow.h "SteeringSpeed") receives time and attack input for both titles. Compare Academy saberBackToOwner at 256, 128 and 64 units. The shared return path lacks the approach reductions. [SaberBodyDamageJK3MP](../../src/game/jkx/jk3mp/SaberContact.h "SaberBodyDamageJK3MP") reduces ordinary attacks on saber users without a mode parameter. Check identical nonspecial cuts in FFA and Siege against the Siege exception in CheckSaberDamage. These findings require behavioral qualification.

## JKX reverse scope

### Reverse saber-attack-motion

**Constrain movement during Academy staff, dual and kata windows** · `saber.attack-motion`

AdjustAttackJK3 samples elapsed and remaining animation time to force movement and jump requests. This is downstream of attack selection and independent of saber.attack-window damage timing.

- **JK2SP** · excluded · Outcast SP G_CheckClampUcmd lacks Academy paired and style-special movement windows.
- **JK2MP** · excluded · Outcast MP command processing lacks the Academy kata and paired move identities.
Earlier supporting role under `player.commands` in the [command review](jkx-player-source-inventory.md#native-active-client-discovery). Modify player commands and angle ownership for locked poses before movement. Academy has additional class and attack gates.
- **JK3SP** · applies · G_CheckClampUcmd adjusts commands during staff jumps, dual sequences and style-specific leg animations. `game/g_active.cpp:G_CheckClampUcmd`
- **JK3MP** · applies · PmoveSingle invokes PM_MoveForKata to constrain commands during the active special. The MP windows require independent comparison. `game/bg_pmove.c:PmoveSingle`, `game/bg_pmove.c:PM_MoveForKata`

JKX caller evidence in `reverseDiscovery` under `saber.attack-motion` covers `jk3sp`.

### Reverse saber-dual-attack

**Replace a normal cut when dual hilts can hit opposite targets** · `saber.dual-attack` → `saber.direction`

DualAttackJK3 consults both hilt restrictions. This is a separate branch within saber.direction whose Academy comparison already names the dual substitutions.

- **JK2SP** · excluded · Outcast SP PM_SetSaberMove has no dual front-back or left-right substitution.
- **JK2MP** · excluded · Outcast MP movement cuts have no paired-hilt substitution.
- **JK3SP** · applies · PM_SetSaberMove can replace a pending cut with LS_DUAL_LR or LS_DUAL_FB after checking targets. `game/bg_pmove.cpp:PM_SetSaberMove`
- **JK3MP** · applies · PM_SaberAttackForMovement chooses the paired attack before playback. The SP replacement helper is not evidence for MP. `game/bg_saber.c:PM_SaberAttackForMovement`

JKX caller evidence in `reverseDiscovery` under `saber.dual-attack` covers `jk3sp`.

### Reverse saber-flight-gesture

**Arbitrate the saber guidance pose against active torso actions** · `saber.flight-gesture`

UpdateGuidingPose reserves the torso during an active Force gesture. saber.stance selects a resting stance and saber.throw starts flight. Guidance can change during an existing throw.

- **JK2SP** · applies · PM_WeaponLightsaber permits guidance after a Force animation falls below 300ms. `game/bg_pmove.cpp:PM_WeaponLightsaber`
- **JK2MP** · applies · PM_WeaponLightsaber overrides the torso with BOTH_SABERPULL and returns during flight. `game/bg_saber.c:PM_WeaponLightsaber`
- **JK3SP** · applies · PM_WeaponLightsaber also protects the Force pose until less than 300ms remains. `game/bg_pmove.cpp:PM_WeaponLightsaber`
- **JK3MP** · applies · PM_WeaponLightsaber allows a dual wielder to continue an offhand attack instead of always forcing the pull pose. `game/bg_saber.c:PM_WeaponLightsaber`

JKX caller evidence in `reverseDiscovery` under `saber.flight-gesture` covers `jk2sp`, `jk3sp`.

### Reverse saber-hilt-swat

**Let eligible campaign defenders slap a thrown hilt away** · `saber.hilt-swat`

SlapsThrownSaber gates named Jedi and shielded Galak in DeflectThrownHilt before the flight response. saber.hilt-impact handles geometry and saber.flight-guard owns competitive defense checks.

- **JK2SP** · applies · WP_SaberImpact checks named defenders and the Galak shield while WP_SaberDamageForTrace handles a blade hit. `game/wp_saber.cpp:WP_SaberImpact`, `game/wp_saber.cpp:WP_SaberDamageForTrace`
- **JK2MP** · excluded · Outcast MP checks a player block in WP_SaberCanBlock without named defender status.
- **JK3SP** · applies · WP_SaberImpact uses the boss flag, Boba or a shield. WP_SaberDamageForTrace has a different defender list. JKX still uses the Outcast list. `game/wp_saber.cpp:WP_SaberImpact`, `game/wp_saber.cpp:WP_SaberDamageForTrace`
- **JK3MP** · excluded · saberCheckKnockdown_Thrown contests defense against throw rank. It does not select campaign defenders by identity.

JKX caller evidence in `reverseDiscovery` under `saber.hilt-swat` covers `jk2sp`, `jk3sp`.

### Reverse saber-kata

**Choose a grounded kata instead of a saber throw** · `saber.kata`

TryingKataAttackJK3 and SpecialAttackJK3 share an input gate with LaunchSaber. Committing a style-specific kata is distinct from merely rejecting throw and from saber.chain-limit ending a sequence.

- **JK2SP** · excluded · Outcast PM_SaberKataDone limits a chain without selecting an Academy kata.
- **JK2MP** · excluded · Outcast MP lacks simultaneous paired attack and alternate kata activation.
- **JK3SP** · applies · G_TryingKataAttack and PM_CanDoKata separate throwing from style attacks. SP permits forward input while rejecting retreat. `game/wp_saber.cpp:G_TryingKataAttack`, `game/bg_pmove.cpp:PM_CanDoKata`, `game/bg_pmove.cpp:PM_WeaponLightsaber`
- **JK3MP** · applies · PM_CanDoKata rejects forward and backward input, airborne and secondary styles. PM_WeaponLightsaber selects the attack. `game/bg_saber.c:PM_CanDoKata`, `game/bg_saber.c:PM_WeaponLightsaber`

JKX caller evidence in `reverseDiscovery` under `saber.kata` covers `jk3sp`.

### Reverse saber-lock-loss-voice

**Allow a defeated NPC to speak a pushed line on lock loss** · `saber.lock-loss-voice`

PlayLockLossVoice reaches PlayLockPushedVoice. The speech deadline reset and fresh 500ms reservation can succeed or fail independently of the lock release pose.

- **JK2SP** · applies · PM_SaberLockBreak clears blockedSpeechDebounceTime before requesting a pushed voice for the losing NPC. `game/bg_pmove.cpp:PM_SaberLockBreak`
- **JK2MP** · excluded · Outcast MP lock pressure emits predictable pain rather than a defeated NPC speech request.
- **JK3SP** · applies · PM_SaberLockBreak retains the NPC voice event and 500ms reservation. `game/bg_pmove.cpp:PM_SaberLockBreak`
- **JK3MP** · excluded · Academy MP supports pushed events elsewhere but PM_SaberLockBreak lacks this losing NPC speech reset.

JKX caller evidence in `reverseDiscovery` under `saber.lock-loss-voice` covers `jk2sp`, `jk3sp`.

### Reverse saber-mp-loadout

**Validate multiplayer hilt pairs and team colors at spawn** · `saber.mp-loadout`

SpawnSabersJK3MP resolves userinfo to 15 hilt IDs, team colors and a legal pair. saber.profile-parse interprets definitions while saber.style-cycle changes active styles later.

- **JK2SP** · excluded · Outcast campaign does not negotiate two hilt slots through client userinfo.
- **JK2MP** · excluded · Outcast MP has no secondary hilt loadout despite its saber color settings.
- **JK3SP** · excluded · Campaign WP_SetSaber handles equipment changes without team-color and Siege enforcement.
- **JK3MP** · applies · ClientUserinfoChanged and ClientSpawn call G_SetSaber, which respects forced Siege loadouts and primary defaults. JKX paired selection alone does not establish Siege enforcement. `game/g_client.c:ClientUserinfoChanged`, `game/g_client.c:ClientSpawn`, `game/g_cmds.c:G_SetSaber`, `game/bg_saberLoad.c:WP_SetSaber`

JKX caller evidence in `reverseDiscovery` under `saber.mp-loadout` covers `jk3mp`.

### Reverse saber-pain-voice

**Debounce saber pain cues independently of pose interruption** · `saber.pain-voice` → `combat.pain`

PlaySaberPainVoice is a client feedback branch of combat.pain. Its separate timer and cue bands are audible during locks as well as damaging contact, without establishing a new damage decision.

- **JK2SP** · applies · PM_SaberLockBreak emits EV_PAIN and CG_EntityEvent checks the sound debounce and health bands. `game/bg_pmove.cpp:PM_SaberLockBreak`, `cgame/cg_event.cpp:CG_EntityEvent`
- **JK2MP** · applies · PM_SaberLocked generates predictable pain. CG_PainEvent debounces it for 500ms. `game/bg_saber.c:PM_SaberLocked`, `cgame/cg_event.c:CG_PainEvent`
- **JK3SP** · applies · CG_EntityEvent handles the lock pain event and chooses an available cue without requiring a new pose. `game/bg_pmove.cpp:PM_SaberLockBreak`, `cgame/cg_event.cpp:CG_EntityEvent`
- **JK3MP** · applies · PM_SaberLocked uses a fixed pain argument and CG_PainEvent applies the client cooldown. `game/bg_saber.c:PM_SaberLocked`, `cgame/cg_event.c:CG_PainEvent`

JKX caller evidence in `reverseDiscovery` under `saber.pain-voice` covers `jk2sp`, `jk3sp`.

### Reverse saber-style-persistence

**Restore the selected saber style after a level change** · `saber.style-persistence`

StorePlayerStyle supplies SaveGame and SavePersistantInfo from the Academy actor or Outcast style cvar. systems.travel handles inventory transport and saber.hilt-reload reparses a definition. MP session storage has a separate lifetime.

- **JK2SP** · applies · Player_RestoreFromPrevLevel decodes saberAnimLevel from the previous campaign state. `game/g_client.cpp:Player_RestoreFromPrevLevel`
- **JK2MP** · applies · G_WriteClientSessionData and G_ReadSessionData carry sess.saberLevel into the Force state. `game/g_session.c:G_WriteClientSessionData`, `game/g_session.c:G_ReadSessionData`
- **JK3SP** · applies · Player_RestoreFromPrevLevel restores style alongside the equipped Academy character. `game/g_client.cpp:Player_RestoreFromPrevLevel`
- **JK3MP** · applies · G_ReadSessionData restores the session level and ClientSpawn constrains it for dual or staff equipment. `game/g_session.c:G_WriteClientSessionData`, `game/g_session.c:G_ReadSessionData`, `game/g_client.c:ClientSpawn`

JKX caller evidence in `reverseDiscovery` under `saber.style-persistence` covers `jk2sp`, `jk3sp`.

## Retail-first discovery

### Retail first callers

These definitions already had candidate assignments. The findings below confirm only the source consumer or explain why it remains uncertain. They preserve the original comparison axes, implementation state and gameplay evidence.

- mapped `saber.damage-fx` · JK2SP × 1, JK3SP × 1 · `WP_SaberDamageEffects`. WP_SaberDamageForTrace invokes the collision effect path. G_PlayEffect uses collision position and normal, with Academy also checking g_saberNoEffects and nonzero effect. Other damage accumulation inside this function remains separate.
- mapped `saber.profile-parse` · JK3MP × 1 · `WP_SaberParseParms`. WP_SetSaber, NPC_ParseParms and BG_PrecacheSabersForSiegeTeam consume saber parsing. Defaults precede the requested-name lookup and fallback. The registered retail relationship is unresolved.
- mapped `saber.damage-fx` · JK3SP × 1 · `WP_SabersDamageTrace`. CG_Player and ClientEvents reach WP_SabersDamageTrace. It suppresses effects on demand, skips exhausted blades and clears transient suppression after dispatching individual blade traces. This does not assign all contact policy to damage feedback.

### Retail first equipment

Separate weapon eligibility, attack arbitration and the effects of a confirmed hit. A shared animator or projectile owner supplies only part of those decisions.

- new `player.network-pose` · JK2MP × 2, JK3MP × 3 · `G_G2ClientSpineAngles`, `G_G2NPCAngles`, `G_G2PlayerAngles`, `UpdateClientRenderinfo`. Render and server pose updates derive spine, neck and model axes from player or NPC state before attaching equipment.
- supporting `saber.lock-pose` · JK3MP × 1 · `G_SaberLockAnim`. Identify the active lock frame family including legacy lock animations.
- supporting `saber.knockaway` · JK3MP × 1 · `G_KnockawayForParry`. Translate the original parry direction to the corresponding knockaway.
- excluded · JK2SP × 1, JK3MP × 2, JK3SP × 1 · `G_DebugBoxLines`, `WPDEBUG_SaberColor`. Diagnostic saber color and guard bounds drawing do not choose hits.
- excluded · JK3MP × 1 · `SaberGotHit`. The assigned touch callback validates owner state and returns without dealing damage.
- new `saber.dead-hilt` · JK2MP × 3, JK3MP × 3 · `DeadSaberThink`, `MakeDeadSaber`, `SaberBounceSound`. Retire a discarded hilt after its corpse-like trajectory and align its resting pitch on contact.
- supporting `saber.guard-clip` · JK2MP × 1, JK3MP × 2 · `SaberUpdateSelf`, `SetSaberBoxSize`. Keep the linked saber volume owned by a valid player and update its extent from current blade state.
- supporting `saber.intercept` · JK3MP × 6 · `G_BuildSaberFaces`, `G_SabCol_PointRelativeToPlane`, `G_SaberFaceCollisionCheck`. G_SaberCollide tests blade faces and CheckSaberDamage consumes interpolated traces for opposed contacts.
- new `saber.kick-contact` · JK3MP × 5 · `G_CanBeEnemy`, `G_KickSomeMofos`, `G_TossTheMofo`. Validate the victim and trace kick contact before applying damage, toss and knockdown during WP_SaberPositionUpdate.
- new `saber.grapple` · JK3MP × 2 · `G_GrabSomeMofos`, `G_PrettyCloseIGuess`. Check hand proximity and animation progress before binding a grapple opponent.
- supporting `player.look` · JK3MP × 1 · `G_CheckLookTarget`. G_G2NPCAngles updates the NPC look target including mounted look-around choices.
- supporting `saber.attack-window` · JK3MP × 3 · `G_ClientIdleInWorld`, `G_GetAnimPoint`, `G_SaberInBackAttack`. CheckSaberDamage examines idle input, attack class and animation progress for damage eligibility.
- supporting `saber.contact` · JK3MP × 1 · `G_G2TraceCollide`. Refine candidate body contact against Ghoul2 surfaces in CheckSaberDamage.
- supporting `saber.parry` · JK3MP × 1 · `G_GetParryForBlock`. Convert an incoming block direction to the actual parry move.
- supporting `saber.missile-deflection` · JK2MP × 1, JK3MP × 1 · `RandFloat`. G_DeflectMissile and G_ReflectMissile use spread samples when redirecting projectiles.
- new `saber.activation` · JK3MP × 2, JK3SP × 1 · `WP_ActivateSaber`, `WP_DeactivateSaber`. Change the active blade state and play activation cues under Jedi tactics or forced deactivation.
- supporting `saber.mount` · JK3MP × 2, JK3SP × 1 · `WP_SaberAddG2Model`, `WP_SaberRemoveG2Model`, `WP_SetSaberEntModelSkin`. Update weapon model attachment or skin separately from blade traces.
- supporting `saber.accumulate` · JK2SP × 1, JK3MP × 2, JK3SP × 1 · `WP_SaberApplyDamage`, `WP_SaberClearDamage`, `WP_SaberClearDamageForEntNum`. Initialize and clear the hit set and apply accepted victims after tracing. Parry can invalidate a previously pending hit.
- excluded · JK3MP × 2 · `WP_SaberBladeLength`, `WP_SaberLength`. WP_SaberLength aggregates blade lengths but its active caller remains unlocated. Do not equate this pair with runtime reach selection.
- supporting `saber.clash` · JK3MP × 2, JK3SP × 3 · `WP_SaberBlockEffect`, `WP_SaberBlockSound`, `WP_SaberBounceSound`, `WP_SaberDoClash`. Present confirmed blade contacts through clash or block effects and selected sound.
- supporting `saber.damage-fx` · JK3MP × 1, JK3SP × 1 · `WP_SaberDoHit`, `WP_SaberHitSound`. Emit hit effects or impact audio following a confirmed contact.
- new `saber.splash` · JK3MP × 1, JK3SP × 1 · `WP_SaberRadiusDamage`. Apply optional blade-specific radius damage and knockback to nearby eligible actors in addition to the direct victim.
- new `saber.throw-knockdown` · JK3MP × 1 · `saberCheckKnockdown_Thrown`. Compare defense and throw levels for a possible thrown-hilt knockdown.
- supporting `saber.disarm` · JK3MP × 2 · `saberCheckKnockdown_Smashed`, `saberKnockDown`. Release the weapon on qualifying impact and switch to the downed hilt state.
- supporting `saber.recall` · JK3MP × 1 · `saberReactivate`. DownedSaberThink restores the saber when pickup or automatic return is allowed.
- excluded · JK3MP × 1 · `PM_CheckPullAttack`. Academy MP explicitly disables the pull attack inside the helper and returns LS_NONE even though PM_WeaponLightsaber calls it.
- new `saber.pull-attack` · JK3SP × 1 · `G_TryingPullAttack`. Gate the special Force pull attack and coordinate the puller and target commands during its approach.
- new `saber.backflip-attack` · JK3MP × 1 · `PM_SaberBackflipAttackMove`. Select a backward acrobatic attack in movement processing rather than an ordinary backward cut.
- supporting `saber.strong-leap` · JK3SP × 1 · `G_TryingJumpForwardAttack`. Check the forward jumping attack request before directional attack selection.
- supporting `saber.lunge` · JK3SP × 1 · `G_TryingLungeAttack`. Gate a lunge from the current input and movement state.
- new `saber.dual-mirror` · JK3MP × 2, JK3SP × 1 · `G_CheckEnemyPresence`, `PM_CanDoDualDoubleAttacks`, `PM_CheckEnemyPresence`. Check hilt permission and nearby opposing targets before substituting a dual directional attack.
- supporting `force.drain` · JK3SP × 6 · `FP_ForceDrainableEnt`, `ForceDrainGrabStart`, `WP_CheckForceDraineeStopMe`. Handle grab initiation, eligible victims, held drain damage and interruption through WP_ForcePowerRun.
- supporting `force.heal` · JK3SP × 2 · `FP_ForceHealInterval`, `WP_StartForceHealEffects`. Choose the heal tick interval and start the presentation on power activation.
- new `force.lightning-pose` · JK3SP × 2 · `ForceLightningAnim`, `ForceLightningCheck2Handed`. Resolve the casting animation and two-handed eligibility on activation and sustained use.
- supporting `saber.lock-pose` · JK3MP × 1, JK3SP × 2 · `BG_CheckIncrementLockAnim`, `G_CheckIncrementLockAnim`, `G_SaberLockAnim`. Choose which direction to step a paired lock frame in PM_SaberLocked.
- new `saber.special-cost` · JK3MP × 2, JK3SP × 3 · `BG_EnoughForcePowerForMove`, `G_DrainPowerForSpecialMove`, `PM_SaberPowerCheck`. Check available power and calculate the charge for a special saber move before execution.
- new `saber.cinematic-control` · JK3SP × 1 · `G_InCinematicSaberAnim`. Check cinematic saber poses during animation arbitration and blade contact, including when both actors are playing cinematic moves.
- new `player.cartwheel-input` · JK3SP × 1 · `G_TryingCartwheel`. PM_CheckJump and attack selection share the cartwheel input predicate.
- unresolved · JK3SP × 1 · `G_TryingJumpAttack`. No active G_TryingJumpAttack consumer confirmed. G_TryingJumpForwardAttack is a distinct predicate.
- new `saber.special-input` · JK3SP × 1 · `G_TryingSpecial`. PM_WeaponLightsaber distinguishes special attack input from ordinary attack or throw.
- supporting `force.counter` · JK3SP × 1 · `ShouldPlayerResistForceThrow`. Determine whether the player should resist the current throw.
- supporting `force.absorb` · JK3SP × 1 · `WP_AbsorbConversion`. Convert an incoming power effect through the active Absorb rank.
- supporting `force.lifecycle` · JK3SP × 2 · `WP_CheckForcedPowers`, `WP_DebounceForceDeactivateTime`. Reassert forced powers and control early deactivation timing during updates.
- supporting `force.throw` · JK2SP × 1, JK3SP × 3 · `WP_ForceForceThrow`, `WP_ForceThrowable`, `WP_KnockdownTurret`. ForceThrow evaluates eligible entities and turret toppling. Forced throw temporarily supplies ability access.
- new `saber.scripted-drop` · JK3SP × 1 · `WP_SetSaberOrigin`. The Q3 script setter rejects invalid saber entities and saber droids, launches a held hilt if needed, moves its trajectory base, drops it and clears NPC attack to prevent instant recall.
- new `saber.move-data-fix` · JK3MP × 1 · `BG_FixSaberMoveData`. OpenJK synchronizes a legacy move data correction via CS_LEGACY_FIXES on initialization and config changes. Separate release behavior from this optional fix.
- new `saber.active-hilt` · JK3MP × 1 · `BG_MySaber`. Resolve equipped hilt details for shared player speed and animation checks.
- new `saber.roll-stab` · JK3MP × 1 · `PM_CanDoRollStab`. PM_WeaponLightsaber checks a rolling attack transition and equipment restrictions before interrupting the roll.
- new `saber.kick-selection` · JK3MP × 2 · `PM_CheckAltKickAttack`, `PM_KickMoveForConditions`. PM_Weapon and saber input select a legal kick from the active movement and target conditions.
- new `saber.stab-down` · JK3MP × 1 · `PM_CheckStabDown`. PM_SaberAttackForMovement checks for a valid target below the player.
- supporting `saber.kata` · JK3MP × 2 · `PM_InSecondaryStyle`, `PM_SaberMoveOkayForKata`. PM_CanDoKata rejects incompatible move state or a secondary style before requesting a special.
- supporting `saber.chain-limit` · JK3MP × 1 · `PM_SaberAttackChainAngle`. PM_SaberKataDone compares the next cut direction to the prior one before continuing a chain.
- new `saber.paired-jump` · JK3MP × 2 · `PM_SaberDualJumpAttackMove`, `PM_SaberJumpAttackMove2`. Select dual or staff aerial strikes from equipment, direction and attack input.
- supporting `saber.lock-release` · JK3MP × 1 · `PM_SaberLockResultAnim`. PM_SaberLockBreak selects the paired win or loss result animation.
- supporting `saber.mp-ground-distance` · JK3MP × 1 · `PM_WalkableGroundDistance`. PM_CheckJump checks the distance to walkable support before an airborne move.
- new `saber.profile-effects` · JK3MP × 8, JK3SP × 8 · `Saber_ParseBladeEffect`, `Saber_ParseHitOtherEffect`, `Saber_ParseHitPersonEffect2`. Resolve blade, block, character hit and world hit effect overrides for both groups.
- new `saber.profile-poses` · JK3MP × 8, JK3SP × 8 · `Saber_ParseBowAnim`, `Saber_ParseMeditateAnim`, `Saber_ParseTauntAnim`. Resolve ready, draw, putaway and gesture animation overrides from the hilt keyword table.
- new `saber.profile-damage` · JK3MP × 8, JK3SP × 8 · `Saber_ParseDamageScale`, `Saber_ParseNoDismemberment`, `Saber_ParseTransitionDamage2`. Configure direct damage, dismemberment, knockback and transition contact rules for blade groups.
- supporting `saber.profile-parse` · JK3MP × 4, JK3SP × 4 · `Saber_ParseCustomSkin`, `Saber_ParseName`, `Saber_ParseSaberModel`, `Saber_ParseSaberType`. Resolve the named hilt type, model and skin during profile load.
- new `saber.trail-state` · JK3MP × 4 · `BG_BLADE_ActivateTrail`, `BG_BLADE_DeactivateTrail`, `BG_SI_ActivateTrail`, `BG_SI_DeactivateTrail`. Activate or stop per-blade trail histories separately from blade ignition.
- new `saber.blade-length` · JK3MP × 5 · `BG_SI_Length`, `BG_SI_SetDesiredLength`, `BG_SI_SetLengthGradual`. Set current and desired blade length and advance it gradually for visual extension or retraction.
- new `saber.activation` · JK3MP × 5, JK3SP × 1 · `BG_SI_Activate`, `BG_SI_BladeActivate`, `WP_SaberCanTurnOffSomeBlades`. Query or change active blade state, including restrictions on manual shutdown.
- new `saber.transition-damage` · JK3MP × 2, JK3SP × 2 · `WP_SaberBladeDoTransitionDamage`, `WP_SaberBladeUseSecondBladeStyle`. Select the applicable blade group when deciding whether transitions can inflict damage.
- supporting `saber.mp-loadout` · JK3MP × 3 · `WP_IsSaberTwoHanded`, `WP_SaberGetHiltInfo`, `WP_SaberValidForPlayerInMP`. Filter player hilt options by MP availability and two-handed classification.
- new `saber.configuration-command` · JK3MP × 2, JK3SP × 3 · `WP_RemoveSaber`, `WP_SaberSetColor`, `WP_SetSaber`. Change or remove an equipped saber or its color after resolving the requested definition.
- supporting `saber.profile-parse` · JK3MP × 14, JK3SP × 9 · `BG_ParseLiteral`, `TranslateSaberColor`, `WP_SaberSetupKeywordHash`. Load saber files, translate symbolic values, cache keyword lookup and handle default or allocated profile data for later hilt resolution.
- new `saber.menu-preview` · JK3MP × 2 · `UI_IsSaberTwoHanded`, `UI_SaberValidForPlayerInMP`. Check multiplayer hilt eligibility and two-handed constraints on the UI selection path.
- new `saber.menu-preview` · JK3MP × 15, JK3SP × 19 · `TranslateSaberColor`, `UI_SaberDrawBlade`, `UI_SaberTypeForSaber`. Parse menu-facing hilt geometry and colors, attach to the preview actor and draw eligible blades. The preview does not commit equipment.
- supporting `saber.move-power` · JK3MP × 1 · `G_SaberAttackPower`. Derive saber attack strength for the active animation independently of the damage window.
- new `saber.fall-sound` · JK3SP × 1 · `WP_SaberFallSound`. Dropped saber contacts trigger the configured hilt sound from g_items or wp_saber.
- new `saber.swing-sound` · JK3SP × 1 · `WP_SaberSwingSound`. Movement dispatch selects the swing speed cue for the active attack even without a hit.
- new `saber.wall-sound` · JK3SP × 1 · `WP_SaberBounceOnWallSound`. Play the configured wall bounce sound for a hilt collision separately from hit effects.
- new `saber.profile-sounds` · JK3MP × 25, JK3SP × 28 · `Saber_ParseBlock2Sound1`, `Saber_ParseFallSound3`, `Saber_ParseSwingSound3`. Configure hilt and secondary blade group contact sound choices independently of generic defaults.
- new `saber.profile-marks` · JK3MP × 6, JK3SP × 6 · `Saber_ParseG2MarksShader`, `Saber_ParseG2WeaponMarkShader2`, `Saber_ParseNoWallMarks2`. Read impact mark shader selections and wall mark suppression for each blade group.
- new `saber.profile-visibility` · JK3MP × 8, JK3SP × 8 · `Saber_ParseNoBlade`, `Saber_ParseNoDLight`, `Saber_ParseNoIdleEffect2`. Set blade, dynamic light, idle effect and clash flare suppression for each blade group.
- new `saber.profile-trail` · JK3MP × 2, JK3SP × 2 · `Saber_ParseTrailStyle`, `Saber_ParseTrailStyle2`. Select the trail style for each blade group.
- new `saber.profile-restrictions` · JK3MP × 12, JK3SP × 12 · `Saber_ParseNoBackAttack`, `Saber_ParseNoRollStab`, `Saber_ParseNoWallRuns`. Read hilt prohibitions on attacks, kicks and traversal. Parsing a limit alone does not establish that the consuming action consults it.
- new `saber.profile-speed` · JK3MP × 2, JK3SP × 2 · `Saber_ParseAnimSpeedScale`, `Saber_ParseMoveSpeedScale`. Resolve equipped hilt movement and animation speed multipliers.
- new `saber.profile-attacks` · JK3MP × 7, JK3SP × 7 · `Saber_ParseJumpAtkBackMove`, `Saber_ParseJumpAtkRightMove`, `Saber_ParseLungeAtkMove`. Select authored jump, kata and lunge attack substitutions before command-specific legality checks.
- new `saber.profile-splash` · JK3MP × 6, JK3SP × 6 · `Saber_ParseSplashDamage`, `Saber_ParseSplashKnockback2`, `Saber_ParseSplashRadius2`. Parse radius, knockback and damage for secondary and primary splash effects.
- new `saber.profile-throw` · JK3MP × 4, JK3SP × 4 · `Saber_ParseBounceOnWalls`, `Saber_ParseReturnDamage`, `Saber_ParseSingleBladeThrowable`, `Saber_ParseThrowable`. Set single-blade throw permission, return damage and wall bounce policy.
- new `saber.profile-lock` · JK3MP × 2, JK3SP × 2 · `Saber_ParseLockBonus`, `Saber_ParseLockable`. Set lock eligibility and contest bonus from the profile.
- new `saber.profile-chain` · JK3MP × 1, JK3SP × 1 · `Saber_ParseMaxChain`. Set the authored maximum attack chain independently of the style and angle chain rule.
- new `saber.profile-guard` · JK3MP × 9, JK3SP × 9 · `Saber_ParseAlwaysBlock`, `Saber_ParseBreakParryBonus2`, `Saber_ParseParryBonus`. Configure blocking, parry and disarm outcomes separately for supported blade groups.
- new `saber.profile-blades` · JK3MP × 23, JK3SP × 23 · `Saber_ParseBladeStyle2Start`, `Saber_ParseSaberLength3`, `Saber_ParseSaberRadius7`. Resolve blade count, group boundary, per-blade colors, lengths and radii.
- new `saber.profile-style` · JK3MP × 4, JK3SP × 4 · `Saber_ParseSaberStyle`, `Saber_ParseSaberStyleForbidden`, `Saber_ParseSaberStyleLearned`, `Saber_ParseSingleBladeStyle`. Read taught, forbidden and single-blade styles before active style selection.
- new `saber.profile-break` · JK3MP × 2, JK3SP × 2 · `Saber_ParseBrokenSaber1`, `Saber_ParseBrokenSaber2`. Read hilt replacement names for the break path.
- new `saber.profile-toggle` · JK3MP × 3, JK3SP × 3 · `Saber_ParseNoManualDeactivate`, `Saber_ParseNoManualDeactivate2`, `Saber_ParseOnInWater`. Set manual switch-off and submerged operation restrictions for the equipped blade groups.
- new `saber.profile-equipment` · JK3MP × 4, JK3SP × 4 · `Saber_ParseBoltToWrist`, `Saber_ParseForceRestrict`, `Saber_ParseNotInMP`, `Saber_ParseTwoHanded`. Read wrist attachment, multiplayer availability, Force restrictions and two-handed requirements before equipment selection.
- new `saber.broken-knockdown` · JK3MP × 1 · `saberCheckKnockdown_BrokenParry`. Compare the defender and attack after a broken parry before requesting knockdown.

## Retail-first scope review

### Scope saber-activation

**Activate or suppress individual blades** · `saber.activation`

BindSabersJK3 initializes blade masks. Runtime toggling must also respect manual restrictions.

- **JK2SP** · excluded · Outcast uses a single fixed hilt outside Academy selectable hilt and secondary blade data.
- **JK2MP** · excluded · Outcast uses a single fixed hilt outside Academy selectable hilt and secondary blade data.
- **JK3SP** · applies · WP_DeactivateSaber - Change the active blade state and play activation cues under Jedi tactics or forced deactivation. `game/wp_saber.cpp:WP_DeactivateSaber`, `game/wp_saberLoad.cpp:WP_SaberCanTurnOffSomeBlades`
- **JK3MP** · applies · BG_SI_Activate - Query or change active blade state, including restrictions on manual shutdown. `game/bg_saberLoad.c:BG_SI_Activate`, `game/bg_saberLoad.c:BG_SI_Active`, `game/bg_saberLoad.c:BG_SI_BladeActivate`, `game/bg_saberLoad.c:BG_SI_Deactivate`, `game/bg_saberLoad.c:WP_SaberCanTurnOffSomeBlades`, `game/w_saber.c:WP_ActivateSaber`, `game/w_saber.c:WP_DeactivateSaber`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-active-hilt

**Select the active hilt for gameplay queries** · `saber.active-hilt`

SaberDefinition resolves names. Equipped slot lookup also depends on active hand and owner.

- **JK2SP** · excluded · Outcast uses a single fixed hilt outside Academy selectable hilt and secondary blade data.
- **JK2MP** · excluded · Outcast uses a single fixed hilt outside Academy selectable hilt and secondary blade data.
- **JK3SP** · applies · PM_SetSaberMove reads the primary saber and tests dualSabers and the second hilt’s Active state before choosing ready animations. PM_CheckJump also consults per-hilt restrictions. `game/bg_pmove.cpp:PM_SetSaberMove`, `game/bg_pmove.cpp:PM_CheckJump`
- **JK3MP** · applies · BG_MySaber - Resolve equipped hilt details for shared player speed and animation checks. `game/bg_saber.c:BG_MySaber`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-backflip-attack

**Select a backward acrobatic attack** · `saber.backflip-attack`

SpecialAttackJK3 selects moves before playback. Rear attacks against a close opponent use another predicate.

- **JK2SP** · excluded · Backward acrobatics and LS_A_BACK are separate choices. The forward flip slash and flip stab do not implement an attacking backflip.
- **JK2MP** · excluded · Backward acrobatics and LS_A_BACK are separate choices. The forward flip slash and flip stab do not implement an attacking backflip.
- **JK3SP** · applies · PM_CheckBackflipAttackMove - Select a backward acrobatic attack in movement processing instead of an ordinary backward cut. `game/bg_panimate.cpp:PM_CheckBackflipAttackMove`, `game/bg_panimate.cpp:PM_SaberBackflipAttackMove`
- **JK3MP** · applies · PM_SaberBackflipAttackMove - Select a backward acrobatic attack in movement processing instead of an ordinary backward cut. `game/bg_saber.c:PM_SaberBackflipAttackMove`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion), [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-blade-length

**Advance blade extension and retraction** · `saber.blade-length`

SaberPresentation constructs the blade. Desired length changes precede its rendered endpoints.

- **JK2SP** · applies · CG_Player advances saberLength toward saberLengthMax or zero with frame time. CG_AddViewWeapon also adjusts extension in the view path. `cgame/cg_players.cpp:CG_Player`, `cgame/cg_weapons.cpp:CG_AddViewWeapon`
- **JK2MP** · applies · CG_AddSaberBlade advances the local extension from saberExtendTime and clamps at SABER_LENGTH_MAX. No Academy multi-blade configuration is required. `cgame/cg_players.c:CG_AddSaberBlade`
- **JK3SP** · applies · CG_Player steps each equipped blade toward its length limit or zero. The first-person weapon path also checks the primary blade. `cgame/cg_players.cpp:CG_Player`, `cgame/cg_weapons.cpp:CG_AddViewWeapon`
- **JK3MP** · applies · BG_SI_Length - Set current and desired blade length and advance it gradually for visual extension or retraction. `game/bg_saberLoad.c:BG_SI_Length`, `game/bg_saberLoad.c:BG_SI_LengthMax`, `game/bg_saberLoad.c:BG_SI_SetDesiredLength`, `game/bg_saberLoad.c:BG_SI_SetLength`, `game/bg_saberLoad.c:BG_SI_SetLengthGradual`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-broken-knockdown

**Disarm a player after a broken parry** · `saber.broken-knockdown`

Attack power, recent blade history and a chance roll govern hilt loss. This differs from knocking the actor down under saber.knockdown.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · excluded · BLOCKED_PARRY_BROKEN selects a reaction in PM_WeaponLightsaber. It does not detach the hilt into a recoverable disarmed state.
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · saberCheckKnockdown_BrokenParry compares saber power and recent positions before hilt loss. `game/w_saber.c:saberCheckKnockdown_BrokenParry`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-campaign-hilt-selection

**Apply initial campaign hilt choices** · `saber.campaign-hilt-selection`

SetSaber reads the character defaults and binds equipment. This precedes a later drop or console edit.

- **JK2SP** · excluded · Outcast uses a single fixed hilt outside Academy selectable hilt and secondary blade data.
- **JK2MP** · excluded · multiplayer uses a separate command and inventory path from SP.
- **JK3SP** · applies · G_SetSabersFromCVars - G_InitPlayerFromCvars and Pickup_Saber resolve the selected Academy hilt names into equipment. `game/g_client.cpp:G_SetSabersFromCVars`
- **JK3MP** · excluded · multiplayer uses a separate command and inventory path from SP.

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope saber-cinematic-control

**Protect cinematic saber actions** · `saber.cinematic-control`

Scripted poses affect blade contacts as well as actor animation ownership.

- **JK2SP** · excluded · Global in_camera restrictions interrupt control. There is no separate G_InCinematicSaberAnim gate protecting Academy scripted blade actions.
- **JK2MP** · excluded · Server duel and lock restrictions use combat state. Neither server submits the SP cinematic saber sequence.
- **JK3SP** · applies · G_InCinematicSaberAnim - Check cinematic saber poses during animation arbitration and blade contact, including when both actors are playing cinematic moves. `game/wp_saber.cpp:G_InCinematicSaberAnim`
- **JK3MP** · excluded · Server duel and lock restrictions use combat state. Neither server submits the SP cinematic saber sequence.

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-configuration-command

**Change equipped hilts and colors** · `saber.configuration-command`

SetSaber binds equipment. SP console commands differ from MP secondary hilt removal, whose color helper still lacks a verified caller.

- **JK2SP** · applies · Svcmd_SaberColor_f - Change the selected hilt, blade activation or color from a campaign console command. `game/g_svcmds.cpp:Svcmd_SaberColor_f`
- **JK2MP** · applies · ClientUserinfoChanged reads color1 and publishes it for client presentation. The path configures color only, without selectable Academy hilts. `game/g_client.c:ClientUserinfoChanged`
- **JK3SP** · applies · Svcmd_SaberBlade_f - Change the selected hilt, blade activation or color from a campaign console command. `game/g_svcmds.cpp:Svcmd_SaberBlade_f`, `game/g_svcmds.cpp:Svcmd_SaberColor_f`, `game/g_svcmds.cpp:Svcmd_Saber_f`, `game/wp_saberLoad.cpp:WP_RemoveSaber`, `game/wp_saberLoad.cpp:WP_SaberSetColor`, `game/wp_saberLoad.cpp:WP_SetSaber`
- **JK3MP** · applies · WP_SetSaber removes incompatible secondary equipment via WP_RemoveSaber. Verify WP_SaberSetColor caller apart. `game/bg_saberLoad.c:WP_RemoveSaber`, `game/bg_saberLoad.c:WP_SaberSetColor`

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay), [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-dead-hilt

**Simulate a discarded multiplayer hilt** · `saber.dead-hilt`

The dead hilt persists after active throw ownership ends. A recall decision handles a different entity state.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · applies · DeadSaberThink - Retire a discarded hilt after its corpse-like trajectory and align its resting pitch on contact. `game/w_saber.c:DeadSaberThink`, `game/w_saber.c:MakeDeadSaber`, `game/w_saber.c:SaberBounceSound`
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · DeadSaberThink - Retire a discarded hilt after its corpse-like trajectory and align its resting pitch on contact. `game/w_saber.c:DeadSaberThink`, `game/w_saber.c:MakeDeadSaber`, `game/w_saber.c:SaberBounceSound`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-drop-command

**Drop carried sabers on command** · `saber.drop-command`

Campaign command admission differs from disarming an opponent on contact.

- **JK2SP** · excluded · Outcast uses a single fixed hilt outside Academy selectable hilt and secondary blade data.
- **JK2MP** · excluded · Toggle and throw inputs affect the equipped saber. The MP command table has no drop-to-inventory saber command.
- **JK3SP** · applies · Cmd_SaberDrop_f - Player command drops one or both equipped Academy sabers. `game/g_cmds.cpp:Cmd_SaberDrop_f`
- **JK3MP** · excluded · Toggle and throw inputs affect the equipped saber. The MP command table has no drop-to-inventory saber command.

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay).

### Scope saber-dual-mirror

**Substitute an opposed dual attack** · `saber.dual-mirror`

DualAttackJK3 checks targets before selecting a move. Directional input alone cannot qualify the substitution.

- **JK2SP** · excluded · Outcast uses a single fixed hilt outside Academy selectable hilt and secondary blade data.
- **JK2MP** · excluded · Outcast uses a single fixed hilt outside Academy selectable hilt and secondary blade data.
- **JK3SP** · applies · PM_CanDoDualDoubleAttacks - Check hilt permission and nearby opposing targets before substituting a dual directional attack. `game/bg_pmove.cpp:PM_CanDoDualDoubleAttacks`, `game/wp_saber.cpp:G_CheckEnemyPresence`
- **JK3MP** · applies · PM_CanDoDualDoubleAttacks - Check hilt permission and nearby opposing targets before substituting a dual directional attack. `game/bg_saber.c:PM_CanDoDualDoubleAttacks`, `game/bg_saber.c:PM_CheckEnemyPresence`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion), [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-fall-sound

**Select a dropped hilt landing sound** · `saber.fall-sound`

Loose saber contact triggers a cue separately from damaging an actor.

- **JK2SP** · applies · WP_SaberImpact plays one of three bounce cues on the loose hilt. Academy adds hilt-specific overrides. `game/wp_saber.cpp:WP_SaberImpact`
- **JK2MP** · excluded · Despite its name, SaberBounceSound only copies the orientation and sets pitch to 90. Neither that touch callback nor the shutdown sound chooses a landing cue.
- **JK3SP** · applies · WP_SaberFallSound - Dropped saber contacts trigger the configured hilt sound from g_items or wp_saber. `game/wp_saber.cpp:WP_SaberFallSound`
- **JK3MP** · excluded · Despite its name, SaberBounceSound only copies the orientation and sets pitch to 90. Neither that touch callback nor the shutdown sound chooses a landing cue.

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-grapple

**Initiate and pair a grapple** · `saber.grapple`

Paired controller playback follows target admission and close-range grapple checks.

- **JK2SP** · excluded · Saber locks pair combatants by blade contact. No player grab request pairs grapple attacker and victim animations.
- **JK2MP** · excluded · Saber locks pair combatants by blade contact. No player grab request pairs grapple attacker and victim animations.
- **JK3SP** · applies · PM_AdjustAnglesForGrapple - Check and align a valid victim for the close-range grapple command. `game/bg_pangles.cpp:PM_AdjustAnglesForGrapple`, `game/bg_pmove.cpp:PM_TryGrab`, `game/g_active.cpp:G_GrabClient`
- **JK3MP** · applies · TryGrapple - Check stance, equipment and animation availability before initiating a melee grapple. `game/g_cmds.c:TryGrapple`, `game/w_saber.c:G_GrabSomeMofos`, `game/w_saber.c:G_PrettyCloseIGuess`

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay), [retail first motion](jkx-player-source-inventory.md#retail-first-motion), [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-guard-eligibility

**Open and clear defensive saber state** · `saber.guard-eligibility`

Guard admission precedes parry results and the guard collision representation.

- **JK2SP** · applies · PM_SetSaberMove installs the move’s blocking class. PM_WeaponLightsaber consumes or clears the blocked response. `game/bg_pmove.cpp:PM_SetSaberMove`, `game/bg_pmove.cpp:PM_WeaponLightsaber`
- **JK2MP** · applies · WP_SaberCanBlock rejects ineligible weapon and pose states. PM_WeaponLightsaber consumes pending block state and selects the reaction. `game/w_saber.c:WP_SaberCanBlock`, `game/bg_saber.c:PM_WeaponLightsaber`
- **JK3SP** · applies · PM_CheckClearSaberBlock - Clear obsolete block state and determine whether the current saber action permits defense. `game/bg_pmove.cpp:PM_CheckClearSaberBlock`, `game/bg_pmove.cpp:PM_SaberBlocking`
- **JK3MP** · applies · WP_SaberCanBlock rejects ineligible weapon and pose states. PM_WeaponLightsaber consumes pending block state and selects the reaction. `game/w_saber.c:WP_SaberCanBlock`, `game/bg_saber.c:PM_WeaponLightsaber`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope saber-hilt-pickup

**Copy and collect a dropped saber profile** · `saber.hilt-pickup`

SetSaber applies equipment after eligibility. Item state and replacement are separate from initial cvar choices.

- **JK2SP** · excluded · Outcast uses a single fixed hilt outside Academy selectable hilt and secondary blade data.
- **JK2MP** · excluded · Jedi Master transfers a mode-specific objective. It does not copy an arbitrary dropped campaign hilt profile.
- **JK3SP** · applies · G_CopySaberItemValues - Preserve the dropped saber properties and equip the selected hilt on weapon pickup. `game/g_items.cpp:G_CopySaberItemValues`, `game/g_items.cpp:G_DropSaberItem`, `game/g_items.cpp:Pickup_Saber`
- **JK3MP** · excluded · A knocked-down saber can return to its owner. Loadout saber selection and recovery do not allow another player to collect a copied campaign hilt profile.

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope saber-inverted-attack

**Attack from an inverted pose** · `saber.inverted-attack`

Academy special move arbitration must admit this upside-down case before playback.

- **JK2SP** · excluded · PM_WeaponLightsaber selects ordinary flips and rear attacks without a hanging inverted attack request.
- **JK2MP** · excluded · PM_WeaponLightsaber selects ordinary flips and rear attacks without a hanging inverted attack request.
- **JK3SP** · applies · PM_CheckUpsideDownAttack - PM_WeaponLightsaber can replace a ready attack with a hanging inverted special after checking style and geometry. `game/bg_pmove.cpp:PM_CheckUpsideDownAttack`
- **JK3MP** · excluded · LS_UPSIDE_DOWN_ATTACK appears in the move table and animation classification, but PM_SaberAttackForMovement does not select it from an inverted pose.

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope saber-kick-contact

**Resolve kick contact during an attack** · `saber.kick-contact`

WeaponMelee and movement kicks have other timings. This hit belongs to an active saber attack window.

- **JK2SP** · applies · PM_CheckJump tests the entity used for a wall kick, applies melee damage and throws the victim. This is a takeoff contact without the Academy limb sweep. `game/bg_pmove.cpp:PM_CheckJump`
- **JK2MP** · excluded · ClientThink_real consumes forceKickFlip after movement under player.kick-flip-contact. Outcast MP has no independent saber kick sweep.
- **JK3SP** · applies · G_KickTrace - Trace the current kick against a victim before choosing damage or a thrown death reaction. `game/g_active.cpp:G_KickTrace`
- **JK3MP** · applies · G_CanBeEnemy - Validate the victim and trace kick contact before applying damage, toss and knockdown during WP_SaberPositionUpdate. `game/w_saber.c:G_CanBeEnemy`, `game/w_saber.c:G_KickDownable`, `game/w_saber.c:G_KickSomeMofos`, `game/w_saber.c:G_KickTrace`, `game/w_saber.c:G_TossTheMofo`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion), [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-kick-selection

**Select a directional kick** · `saber.kick-selection`

SpecialAttackJK3 requests a move before the kick trace and reaction.

- **JK2SP** · excluded · Kick-off follows jump contact. Neither PM_WeaponLightsaber path selects a directional LS_KICK attack from saber input.
- **JK2MP** · excluded · Kick-off follows jump contact. Neither PM_WeaponLightsaber path selects a directional LS_KICK attack from saber input.
- **JK3SP** · applies · PM_AdjustAnglesForBFKick - G_CheckClampUcmd fixes orientation during the selected back-front kick. `game/bg_pangles.cpp:PM_AdjustAnglesForBFKick`, `game/bg_panimate.cpp:PM_KickMove`, `game/bg_pmove.cpp:G_CanKickEntity`, `game/bg_pmove.cpp:G_EnemyInKickRange`, `game/bg_pmove.cpp:G_PickAutoKick`, `game/bg_pmove.cpp:G_PickAutoMultiKick`, `game/bg_pmove.cpp:PM_CheckAltKickAttack`, `game/bg_pmove.cpp:PM_CheckKick`, `game/bg_pmove.cpp:PM_PickAutoKick`, `game/bg_pmove.cpp:PM_PickAutoMultiKick`, `game/bg_pmove.cpp:PM_TryAirKick`
- **JK3MP** · applies · BG_KickMove - Check eligible opponents and choose grounded, airborne or multi-target kicks before contact timing. `game/bg_panimate.c:BG_KickMove`, `game/bg_saber.c:PM_CheckAltKickAttack`, `game/bg_saber.c:PM_KickMoveForConditions`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion), [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-menu-preview

**Preview legal hilts and blades in menus** · `saber.menu-preview`

SaberPresentation in combat does not determine the menu preview or candidate list.

- **JK2SP** · excluded · Outcast uses a single fixed hilt outside Academy selectable hilt and secondary blade data.
- **JK2MP** · excluded · Outcast uses a single fixed hilt outside Academy selectable hilt and secondary blade data.
- **JK3SP** · applies · TranslateSaberColor - Parse menu-facing hilt geometry and colors, attach to the preview actor and draw eligible blades. `ui/ui_saber.cpp:TranslateSaberColor`, `ui/ui_saber.cpp:TranslateSaberType`, `ui/ui_saber.cpp:UI_CacheSaberGlowGraphics`, `ui/ui_saber.cpp:UI_DoSaber`, `ui/ui_saber.cpp:UI_GetSaberForMenu`, `ui/ui_saber.cpp:UI_ParseLiteral`, `ui/ui_saber.cpp:UI_SaberAttachToChar`, `ui/ui_saber.cpp:UI_SaberBladeLengthForSaber`, `ui/ui_saber.cpp:UI_SaberBladeRadiusForSaber`, `ui/ui_saber.cpp:UI_SaberDrawBlade`, `ui/ui_saber.cpp:UI_SaberDrawBlades`, `ui/ui_saber.cpp:UI_SaberLoadParms`, `ui/ui_saber.cpp:UI_SaberModelForSaber`, `ui/ui_saber.cpp:UI_SaberNumBladesForSaber`, `ui/ui_saber.cpp:UI_SaberParseParm`, `ui/ui_saber.cpp:UI_SaberProperNameForSaber`, `ui/ui_saber.cpp:UI_SaberShouldDrawBlade`, `ui/ui_saber.cpp:UI_SaberSkinForSaber`, `ui/ui_saber.cpp:UI_SaberTypeForSaber`
- **JK3MP** · applies · UI_CacheSaberGlowGraphics - Parse menu-facing hilt geometry and colors, attach to the preview actor and draw eligible blades. `ui/ui_saber.c:UI_CacheSaberGlowGraphics`, `ui/ui_saber.c:UI_DoSaber`, `ui/ui_saber.c:UI_GetSaberForMenu`, `ui/ui_saber.c:UI_IsSaberTwoHanded`, `ui/ui_saber.c:UI_SaberAttachToChar`, `ui/ui_saber.c:UI_SaberBladeLengthForSaber`, `ui/ui_saber.c:UI_SaberBladeRadiusForSaber`, `ui/ui_saber.c:UI_SaberDrawBlade`, `ui/ui_saber.c:UI_SaberDrawBlades`, `ui/ui_saber.c:UI_SaberLoadParms`, `ui/ui_saber.c:UI_SaberModelForSaber`, `ui/ui_saber.c:UI_SaberNumBladesForSaber`, `ui/ui_saber.c:UI_SaberProperNameForSaber`, `ui/ui_saber.c:UI_SaberShouldDrawBlade`, `ui/ui_saber.c:UI_SaberSkinForSaber`, `ui/ui_saber.c:UI_SaberTypeForSaber`, `ui/ui_saber.c:UI_SaberValidForPlayerInMP`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-move-data-fix

**Synchronize optional saber data corrections** · `saber.move-data-fix`

OpenJK permits a legacy move correction. JKX move data must be checked independently from the Raven baseline.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · excluded · OpenJK codemp legacy move data correction is specific to Academy.
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · OpenJK BG_FixSaberMoveData responds to the legacy fix setting, beyond Raven release data. `game/bg_saber.c:BG_FixSaberMoveData`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-paired-jump

**Choose a dual or staff aerial strike** · `saber.paired-jump`

LaunchSaberAttack applies the request. Selection depends on equipment before motion restrictions are applied.

- **JK2SP** · excluded · Outcast uses a single fixed hilt outside Academy selectable hilt and secondary blade data.
- **JK2MP** · excluded · Outcast uses a single fixed hilt outside Academy selectable hilt and secondary blade data.
- **JK3SP** · applies · PM_SaberJumpForwardAttackMove chooses LS_JUMPATTACK_DUAL or the left or right staff variant. `game/bg_panimate.cpp:PM_SaberJumpForwardAttackMove`
- **JK3MP** · applies · PM_SaberDualJumpAttackMove - Select dual or staff aerial strikes from equipment, direction and attack input. `game/bg_saber.c:PM_SaberDualJumpAttackMove`, `game/bg_saber.c:PM_SaberJumpAttackMove2`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-parry-counter

**Choose an attack after parrying** · `saber.parry-counter`

A successful defense can open a counter before ordinary directional attack selection.

- **JK2SP** · applies · PM_WeaponLightsaber uses the end quadrant of a parry or reflection for a direct attack. Compare diagonal cases per title because the MP tables choose different cuts. `game/bg_pmove.cpp:PM_WeaponLightsaber`
- **JK2MP** · applies · PM_WeaponLightsaber uses the end quadrant of a parry or reflection for a direct attack. Compare diagonal cases per title because the MP tables choose different cuts. `game/bg_saber.c:PM_WeaponLightsaber`
- **JK3SP** · applies · PM_CheckPlayerAttackFromParry - PM_SaberAttackForMovement checks the current parry for a counterattack opportunity. `game/bg_panimate.cpp:PM_CheckPlayerAttackFromParry`
- **JK3MP** · applies · PM_WeaponLightsaber uses the end quadrant of a parry or reflection for a direct attack. Compare diagonal cases per title because the MP tables choose different cuts. `game/bg_saber.c:PM_WeaponLightsaber`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope saber-profile-attacks

**Resolve authored special attack overrides** · `saber.profile-attacks`

SaberCatalog retains values for specific jump, kata and lunge substitutions. saber.leap-override only covers forward attacks.

- **JK2SP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK2MP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK3SP** · applies · wp_saberLoad dispatches Saber_ParseJumpAtkBackMove and Saber_ParseLungeAtkMove through the profile keyword table. `game/wp_saberLoad.cpp:Saber_ParseJumpAtkBackMove`, `game/wp_saberLoad.cpp:Saber_ParseJumpAtkFwdMove`, `game/wp_saberLoad.cpp:Saber_ParseJumpAtkLeftMove`, `game/wp_saberLoad.cpp:Saber_ParseJumpAtkRightMove`, `game/wp_saberLoad.cpp:Saber_ParseJumpAtkUpMove`, `game/wp_saberLoad.cpp:Saber_ParseKataMove`, `game/wp_saberLoad.cpp:Saber_ParseLungeAtkMove`
- **JK3MP** · applies · bg_saberLoad dispatches Saber_ParseJumpAtkBackMove and Saber_ParseLungeAtkMove through the profile keyword table. `game/bg_saberLoad.c:Saber_ParseJumpAtkBackMove`, `game/bg_saberLoad.c:Saber_ParseJumpAtkFwdMove`, `game/bg_saberLoad.c:Saber_ParseJumpAtkLeftMove`, `game/bg_saberLoad.c:Saber_ParseJumpAtkRightMove`, `game/bg_saberLoad.c:Saber_ParseJumpAtkUpMove`, `game/bg_saberLoad.c:Saber_ParseKataMove`, `game/bg_saberLoad.c:Saber_ParseLungeAtkMove`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-profile-blades

**Resolve per-blade geometry and colors** · `saber.profile-blades`

SaberCatalog checks blade count and BindSabersJK3 sets colors. Secondary geometry must be compared separately.

- **JK2SP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK2MP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK3SP** · applies · wp_saberLoad dispatches Saber_ParseBladeStyle2Start and Saber_ParseSaberRadius7 through the profile keyword table. `game/wp_saberLoad.cpp:Saber_ParseBladeStyle2Start`, `game/wp_saberLoad.cpp:Saber_ParseNumBlades`, `game/wp_saberLoad.cpp:Saber_ParseSaberColor`, `game/wp_saberLoad.cpp:Saber_ParseSaberColor2`, `game/wp_saberLoad.cpp:Saber_ParseSaberColor3`, `game/wp_saberLoad.cpp:Saber_ParseSaberColor4`, `game/wp_saberLoad.cpp:Saber_ParseSaberColor5`, `game/wp_saberLoad.cpp:Saber_ParseSaberColor6`, `game/wp_saberLoad.cpp:Saber_ParseSaberColor7`, `game/wp_saberLoad.cpp:Saber_ParseSaberLength`, `game/wp_saberLoad.cpp:Saber_ParseSaberLength2`, `game/wp_saberLoad.cpp:Saber_ParseSaberLength3`, `game/wp_saberLoad.cpp:Saber_ParseSaberLength4`, `game/wp_saberLoad.cpp:Saber_ParseSaberLength5`, `game/wp_saberLoad.cpp:Saber_ParseSaberLength6`, `game/wp_saberLoad.cpp:Saber_ParseSaberLength7`, `game/wp_saberLoad.cpp:Saber_ParseSaberRadius`, `game/wp_saberLoad.cpp:Saber_ParseSaberRadius2`, `game/wp_saberLoad.cpp:Saber_ParseSaberRadius3`, `game/wp_saberLoad.cpp:Saber_ParseSaberRadius4`, `game/wp_saberLoad.cpp:Saber_ParseSaberRadius5`, `game/wp_saberLoad.cpp:Saber_ParseSaberRadius6`, `game/wp_saberLoad.cpp:Saber_ParseSaberRadius7`
- **JK3MP** · applies · bg_saberLoad dispatches Saber_ParseBladeStyle2Start and Saber_ParseSaberRadius7 through the profile keyword table. `game/bg_saberLoad.c:Saber_ParseBladeStyle2Start`, `game/bg_saberLoad.c:Saber_ParseNumBlades`, `game/bg_saberLoad.c:Saber_ParseSaberColor`, `game/bg_saberLoad.c:Saber_ParseSaberColor2`, `game/bg_saberLoad.c:Saber_ParseSaberColor3`, `game/bg_saberLoad.c:Saber_ParseSaberColor4`, `game/bg_saberLoad.c:Saber_ParseSaberColor5`, `game/bg_saberLoad.c:Saber_ParseSaberColor6`, `game/bg_saberLoad.c:Saber_ParseSaberColor7`, `game/bg_saberLoad.c:Saber_ParseSaberLength`, `game/bg_saberLoad.c:Saber_ParseSaberLength2`, `game/bg_saberLoad.c:Saber_ParseSaberLength3`, `game/bg_saberLoad.c:Saber_ParseSaberLength4`, `game/bg_saberLoad.c:Saber_ParseSaberLength5`, `game/bg_saberLoad.c:Saber_ParseSaberLength6`, `game/bg_saberLoad.c:Saber_ParseSaberLength7`, `game/bg_saberLoad.c:Saber_ParseSaberRadius`, `game/bg_saberLoad.c:Saber_ParseSaberRadius2`, `game/bg_saberLoad.c:Saber_ParseSaberRadius3`, `game/bg_saberLoad.c:Saber_ParseSaberRadius4`, `game/bg_saberLoad.c:Saber_ParseSaberRadius5`, `game/bg_saberLoad.c:Saber_ParseSaberRadius6`, `game/bg_saberLoad.c:Saber_ParseSaberRadius7`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-profile-break

**Read or discard replacement hilt names** · `saber.profile-break`

SaberCatalog retains replacement names. SP assigns them while the MP keyword handlers intentionally leave assignments commented out.

- **JK2SP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK2MP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK3SP** · applies · wp_saberLoad assigns brokenSaber replacement names. `game/wp_saberLoad.cpp:Saber_ParseBrokenSaber1`, `game/wp_saberLoad.cpp:Saber_ParseBrokenSaber2`
- **JK3MP** · applies · Saber_ParseBrokenSaber1 and 2 consume names without storing them. `game/bg_saberLoad.c:Saber_ParseBrokenSaber1`, `game/bg_saberLoad.c:Saber_ParseBrokenSaber2`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-profile-chain

**Read the authored chain limit** · `saber.profile-chain`

BindSabersJK3 sets sab_maxChain. ChainRuleJK3 consumes that input after profile resolution.

- **JK2SP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK2MP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK3SP** · applies · wp_saberLoad dispatches Saber_ParseMaxChain through the profile keyword table. `game/wp_saberLoad.cpp:Saber_ParseMaxChain`
- **JK3MP** · applies · bg_saberLoad dispatches Saber_ParseMaxChain through the profile keyword table. `game/bg_saberLoad.c:Saber_ParseMaxChain`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-profile-damage

**Read blade damage modifiers** · `saber.profile-damage`

SaberCatalog keeps raw keys. Damage, knockback and dismemberment multipliers influence distinct contacts.

- **JK2SP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK2MP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK3SP** · applies · wp_saberLoad dispatches Saber_ParseDamageScale and Saber_ParseTransitionDamage2 through the profile keyword table. `game/wp_saberLoad.cpp:Saber_ParseDamageScale`, `game/wp_saberLoad.cpp:Saber_ParseDamageScale2`, `game/wp_saberLoad.cpp:Saber_ParseKnockbackScale`, `game/wp_saberLoad.cpp:Saber_ParseKnockbackScale2`, `game/wp_saberLoad.cpp:Saber_ParseNoDismemberment`, `game/wp_saberLoad.cpp:Saber_ParseNoDismemberment2`, `game/wp_saberLoad.cpp:Saber_ParseTransitionDamage`, `game/wp_saberLoad.cpp:Saber_ParseTransitionDamage2`
- **JK3MP** · applies · bg_saberLoad dispatches Saber_ParseDamageScale and Saber_ParseTransitionDamage2 through the profile keyword table. `game/bg_saberLoad.c:Saber_ParseDamageScale`, `game/bg_saberLoad.c:Saber_ParseDamageScale2`, `game/bg_saberLoad.c:Saber_ParseKnockbackScale`, `game/bg_saberLoad.c:Saber_ParseKnockbackScale2`, `game/bg_saberLoad.c:Saber_ParseNoDismemberment`, `game/bg_saberLoad.c:Saber_ParseNoDismemberment2`, `game/bg_saberLoad.c:Saber_ParseTransitionDamage`, `game/bg_saberLoad.c:Saber_ParseTransitionDamage2`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-profile-effects

**Choose profile contact effects** · `saber.profile-effects`

SaberCatalog preserves effect names before the blade presentation path selects a hit type.

- **JK2SP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK2MP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK3SP** · applies · wp_saberLoad dispatches Saber_ParseBladeEffect and Saber_ParseHitPersonEffect2 through the profile keyword table. `game/wp_saberLoad.cpp:Saber_ParseBladeEffect`, `game/wp_saberLoad.cpp:Saber_ParseBladeEffect2`, `game/wp_saberLoad.cpp:Saber_ParseBlockEffect`, `game/wp_saberLoad.cpp:Saber_ParseBlockEffect2`, `game/wp_saberLoad.cpp:Saber_ParseHitOtherEffect`, `game/wp_saberLoad.cpp:Saber_ParseHitOtherEffect2`, `game/wp_saberLoad.cpp:Saber_ParseHitPersonEffect`, `game/wp_saberLoad.cpp:Saber_ParseHitPersonEffect2`
- **JK3MP** · applies · bg_saberLoad dispatches Saber_ParseBladeEffect and Saber_ParseHitPersonEffect2 through the profile keyword table. `game/bg_saberLoad.c:Saber_ParseBladeEffect`, `game/bg_saberLoad.c:Saber_ParseBladeEffect2`, `game/bg_saberLoad.c:Saber_ParseBlockEffect`, `game/bg_saberLoad.c:Saber_ParseBlockEffect2`, `game/bg_saberLoad.c:Saber_ParseHitOtherEffect`, `game/bg_saberLoad.c:Saber_ParseHitOtherEffect2`, `game/bg_saberLoad.c:Saber_ParseHitPersonEffect`, `game/bg_saberLoad.c:Saber_ParseHitPersonEffect2`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-profile-equipment

**Apply hilt equipment restrictions** · `saber.profile-equipment`

ValidHilt and SetSaber choose equipment. Availability and wrist or hand restrictions need independent validation.

- **JK2SP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK2MP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK3SP** · applies · wrist and Force restrictions have handlers. Saber_ParseNotInMP only skips the line, so the profile parser alone does not enforce availability. `game/wp_saberLoad.cpp:Saber_ParseBoltToWrist`, `game/wp_saberLoad.cpp:Saber_ParseForceRestrict`, `game/wp_saberLoad.cpp:Saber_ParseNotInMP`, `game/wp_saberLoad.cpp:Saber_ParseTwoHanded`
- **JK3MP** · applies · wrist and Force restrictions have handlers. Saber_ParseNotInMP only skips the line, so the profile parser alone does not enforce availability. `game/bg_saberLoad.c:Saber_ParseBoltToWrist`, `game/bg_saberLoad.c:Saber_ParseForceRestrict`, `game/bg_saberLoad.c:Saber_ParseNotInMP`, `game/bg_saberLoad.c:Saber_ParseTwoHanded`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-profile-guard

**Read guard and parry modifiers** · `saber.profile-guard`

Hilt-specific block and disarm keys precede actual clashes in SaberMoveController.

- **JK2SP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK2MP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK3SP** · applies · wp_saberLoad dispatches Saber_ParseAlwaysBlock and Saber_ParseParryBonus through the profile keyword table. `game/wp_saberLoad.cpp:Saber_ParseAlwaysBlock`, `game/wp_saberLoad.cpp:Saber_ParseAlwaysBlock2`, `game/wp_saberLoad.cpp:Saber_ParseBlocking`, `game/wp_saberLoad.cpp:Saber_ParseBreakParryBonus`, `game/wp_saberLoad.cpp:Saber_ParseBreakParryBonus2`, `game/wp_saberLoad.cpp:Saber_ParseDisarmBonus`, `game/wp_saberLoad.cpp:Saber_ParseDisarmBonus2`, `game/wp_saberLoad.cpp:Saber_ParseDisarmable`, `game/wp_saberLoad.cpp:Saber_ParseParryBonus`
- **JK3MP** · applies · bg_saberLoad dispatches Saber_ParseAlwaysBlock and Saber_ParseParryBonus through the profile keyword table. `game/bg_saberLoad.c:Saber_ParseAlwaysBlock`, `game/bg_saberLoad.c:Saber_ParseAlwaysBlock2`, `game/bg_saberLoad.c:Saber_ParseBlocking`, `game/bg_saberLoad.c:Saber_ParseBreakParryBonus`, `game/bg_saberLoad.c:Saber_ParseBreakParryBonus2`, `game/bg_saberLoad.c:Saber_ParseDisarmBonus`, `game/bg_saberLoad.c:Saber_ParseDisarmBonus2`, `game/bg_saberLoad.c:Saber_ParseDisarmable`, `game/bg_saberLoad.c:Saber_ParseParryBonus`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-profile-lock

**Read lock eligibility and contest bonuses** · `saber.profile-lock`

A hilt can alter the lock decision before spatial and opponent checks.

- **JK2SP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK2MP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK3SP** · applies · wp_saberLoad dispatches Saber_ParseLockBonus and Saber_ParseLockable through the profile keyword table. `game/wp_saberLoad.cpp:Saber_ParseLockBonus`, `game/wp_saberLoad.cpp:Saber_ParseLockable`
- **JK3MP** · applies · bg_saberLoad dispatches Saber_ParseLockBonus and Saber_ParseLockable through the profile keyword table. `game/bg_saberLoad.c:Saber_ParseLockBonus`, `game/bg_saberLoad.c:Saber_ParseLockable`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-profile-marks

**Read blade mark shader choices** · `saber.profile-marks`

Hilt mark keys affect surface rendering independently of clash sparks and damage.

- **JK2SP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK2MP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK3SP** · applies · wp_saberLoad dispatches Saber_ParseG2MarksShader and Saber_ParseNoWallMarks2 through the profile keyword table. `game/wp_saberLoad.cpp:Saber_ParseG2MarksShader`, `game/wp_saberLoad.cpp:Saber_ParseG2MarksShader2`, `game/wp_saberLoad.cpp:Saber_ParseG2WeaponMarkShader`, `game/wp_saberLoad.cpp:Saber_ParseG2WeaponMarkShader2`, `game/wp_saberLoad.cpp:Saber_ParseNoWallMarks`, `game/wp_saberLoad.cpp:Saber_ParseNoWallMarks2`
- **JK3MP** · applies · bg_saberLoad dispatches Saber_ParseG2MarksShader and Saber_ParseNoWallMarks2 through the profile keyword table. `game/bg_saberLoad.c:Saber_ParseG2MarksShader`, `game/bg_saberLoad.c:Saber_ParseG2MarksShader2`, `game/bg_saberLoad.c:Saber_ParseG2WeaponMarkShader`, `game/bg_saberLoad.c:Saber_ParseG2WeaponMarkShader2`, `game/bg_saberLoad.c:Saber_ParseNoWallMarks`, `game/bg_saberLoad.c:Saber_ParseNoWallMarks2`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-profile-poses

**Resolve equipped gesture overrides** · `saber.profile-poses`

Profile animation choices can replace ready, gesture and putaway poses before playback.

- **JK2SP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK2MP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK3SP** · applies · wp_saberLoad dispatches Saber_ParseBowAnim and Saber_ParseTauntAnim through the profile keyword table. `game/wp_saberLoad.cpp:Saber_ParseBowAnim`, `game/wp_saberLoad.cpp:Saber_ParseDrawAnim`, `game/wp_saberLoad.cpp:Saber_ParseFlourishAnim`, `game/wp_saberLoad.cpp:Saber_ParseGloatAnim`, `game/wp_saberLoad.cpp:Saber_ParseMeditateAnim`, `game/wp_saberLoad.cpp:Saber_ParsePutawayAnim`, `game/wp_saberLoad.cpp:Saber_ParseReadyAnim`, `game/wp_saberLoad.cpp:Saber_ParseTauntAnim`
- **JK3MP** · applies · bg_saberLoad dispatches Saber_ParseBowAnim and Saber_ParseTauntAnim through the profile keyword table. `game/bg_saberLoad.c:Saber_ParseBowAnim`, `game/bg_saberLoad.c:Saber_ParseDrawAnim`, `game/bg_saberLoad.c:Saber_ParseFlourishAnim`, `game/bg_saberLoad.c:Saber_ParseGloatAnim`, `game/bg_saberLoad.c:Saber_ParseMeditateAnim`, `game/bg_saberLoad.c:Saber_ParsePutawayAnim`, `game/bg_saberLoad.c:Saber_ParseReadyAnim`, `game/bg_saberLoad.c:Saber_ParseTauntAnim`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-profile-restrictions

**Apply hilt movement and attack prohibitions** · `saber.profile-restrictions`

SaberCatalog stores restrictions. The downstream move selector may reject an otherwise legal action.

- **JK2SP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK2MP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK3SP** · applies · wp_saberLoad dispatches Saber_ParseNoBackAttack and Saber_ParseNoWallRuns through the profile keyword table. `game/wp_saberLoad.cpp:Saber_ParseNoBackAttack`, `game/wp_saberLoad.cpp:Saber_ParseNoCartwheels`, `game/wp_saberLoad.cpp:Saber_ParseNoFlips`, `game/wp_saberLoad.cpp:Saber_ParseNoKicks`, `game/wp_saberLoad.cpp:Saber_ParseNoMirrorAttacks`, `game/wp_saberLoad.cpp:Saber_ParseNoPullAttack`, `game/wp_saberLoad.cpp:Saber_ParseNoRollStab`, `game/wp_saberLoad.cpp:Saber_ParseNoRolls`, `game/wp_saberLoad.cpp:Saber_ParseNoStabDown`, `game/wp_saberLoad.cpp:Saber_ParseNoWallFlips`, `game/wp_saberLoad.cpp:Saber_ParseNoWallGrab`, `game/wp_saberLoad.cpp:Saber_ParseNoWallRuns`
- **JK3MP** · applies · bg_saberLoad dispatches Saber_ParseNoBackAttack and Saber_ParseNoWallRuns through the profile keyword table. `game/bg_saberLoad.c:Saber_ParseNoBackAttack`, `game/bg_saberLoad.c:Saber_ParseNoCartwheels`, `game/bg_saberLoad.c:Saber_ParseNoFlips`, `game/bg_saberLoad.c:Saber_ParseNoKicks`, `game/bg_saberLoad.c:Saber_ParseNoMirrorAttacks`, `game/bg_saberLoad.c:Saber_ParseNoPullAttack`, `game/bg_saberLoad.c:Saber_ParseNoRollStab`, `game/bg_saberLoad.c:Saber_ParseNoRolls`, `game/bg_saberLoad.c:Saber_ParseNoStabDown`, `game/bg_saberLoad.c:Saber_ParseNoWallFlips`, `game/bg_saberLoad.c:Saber_ParseNoWallGrab`, `game/bg_saberLoad.c:Saber_ParseNoWallRuns`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-profile-sounds

**Select hilt and blade group audio** · `saber.profile-sounds`

SaberCatalog checks sound dependencies. Secondary hit groups and swing choices require separate playback evidence.

- **JK2SP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK2MP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK3SP** · applies · wp_saberLoad dispatches Saber_ParseBlock2Sound1 and Saber_ParseSwingSound3 through the profile keyword table. `game/wp_saberLoad.cpp:Saber_ParseBlock2Sound1`, `game/wp_saberLoad.cpp:Saber_ParseBlock2Sound2`, `game/wp_saberLoad.cpp:Saber_ParseBlock2Sound3`, `game/wp_saberLoad.cpp:Saber_ParseBlockSound1`, `game/wp_saberLoad.cpp:Saber_ParseBlockSound2`, `game/wp_saberLoad.cpp:Saber_ParseBlockSound3`, `game/wp_saberLoad.cpp:Saber_ParseBounce2Sound1`, `game/wp_saberLoad.cpp:Saber_ParseBounce2Sound2`, `game/wp_saberLoad.cpp:Saber_ParseBounce2Sound3`, `game/wp_saberLoad.cpp:Saber_ParseBounceSound1`, `game/wp_saberLoad.cpp:Saber_ParseBounceSound2`, `game/wp_saberLoad.cpp:Saber_ParseBounceSound3`, `game/wp_saberLoad.cpp:Saber_ParseFallSound1`, `game/wp_saberLoad.cpp:Saber_ParseFallSound2`, `game/wp_saberLoad.cpp:Saber_ParseFallSound3`, `game/wp_saberLoad.cpp:Saber_ParseHit2Sound1`, `game/wp_saberLoad.cpp:Saber_ParseHit2Sound2`, `game/wp_saberLoad.cpp:Saber_ParseHit2Sound3`, `game/wp_saberLoad.cpp:Saber_ParseHitSound1`, `game/wp_saberLoad.cpp:Saber_ParseHitSound2`, `game/wp_saberLoad.cpp:Saber_ParseHitSound3`, `game/wp_saberLoad.cpp:Saber_ParseSoundLoop`, `game/wp_saberLoad.cpp:Saber_ParseSoundOff`, `game/wp_saberLoad.cpp:Saber_ParseSoundOn`, `game/wp_saberLoad.cpp:Saber_ParseSpinSound`, `game/wp_saberLoad.cpp:Saber_ParseSwingSound1`, `game/wp_saberLoad.cpp:Saber_ParseSwingSound2`, `game/wp_saberLoad.cpp:Saber_ParseSwingSound3`
- **JK3MP** · applies · bg_saberLoad dispatches Saber_ParseBlock2Sound1 and Saber_ParseSwingSound3 through the profile keyword table. `game/bg_saberLoad.c:Saber_ParseBlock2Sound1`, `game/bg_saberLoad.c:Saber_ParseBlock2Sound2`, `game/bg_saberLoad.c:Saber_ParseBlock2Sound3`, `game/bg_saberLoad.c:Saber_ParseBlockSound1`, `game/bg_saberLoad.c:Saber_ParseBlockSound2`, `game/bg_saberLoad.c:Saber_ParseBlockSound3`, `game/bg_saberLoad.c:Saber_ParseBounce2Sound1`, `game/bg_saberLoad.c:Saber_ParseBounce2Sound2`, `game/bg_saberLoad.c:Saber_ParseBounce2Sound3`, `game/bg_saberLoad.c:Saber_ParseBounceSound1`, `game/bg_saberLoad.c:Saber_ParseBounceSound2`, `game/bg_saberLoad.c:Saber_ParseBounceSound3`, `game/bg_saberLoad.c:Saber_ParseHit2Sound1`, `game/bg_saberLoad.c:Saber_ParseHit2Sound2`, `game/bg_saberLoad.c:Saber_ParseHit2Sound3`, `game/bg_saberLoad.c:Saber_ParseHitSound1`, `game/bg_saberLoad.c:Saber_ParseHitSound2`, `game/bg_saberLoad.c:Saber_ParseHitSound3`, `game/bg_saberLoad.c:Saber_ParseSoundLoop`, `game/bg_saberLoad.c:Saber_ParseSoundOff`, `game/bg_saberLoad.c:Saber_ParseSoundOn`, `game/bg_saberLoad.c:Saber_ParseSpinSound`, `game/bg_saberLoad.c:Saber_ParseSwingSound1`, `game/bg_saberLoad.c:Saber_ParseSwingSound2`, `game/bg_saberLoad.c:Saber_ParseSwingSound3`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-profile-speed

**Read hilt speed multipliers** · `saber.profile-speed`

Movement and playback scaling use different consumers after profile lookup.

- **JK2SP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK2MP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK3SP** · applies · wp_saberLoad dispatches Saber_ParseAnimSpeedScale and Saber_ParseMoveSpeedScale through the profile keyword table. `game/wp_saberLoad.cpp:Saber_ParseAnimSpeedScale`, `game/wp_saberLoad.cpp:Saber_ParseMoveSpeedScale`
- **JK3MP** · applies · bg_saberLoad dispatches Saber_ParseAnimSpeedScale and Saber_ParseMoveSpeedScale through the profile keyword table. `game/bg_saberLoad.c:Saber_ParseAnimSpeedScale`, `game/bg_saberLoad.c:Saber_ParseMoveSpeedScale`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-profile-splash

**Read blade splash parameters** · `saber.profile-splash`

Per-group radius and impulse values are inputs to the separate splash hit decision.

- **JK2SP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK2MP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK3SP** · applies · wp_saberLoad dispatches Saber_ParseSplashDamage and Saber_ParseSplashRadius2 through the profile keyword table. `game/wp_saberLoad.cpp:Saber_ParseSplashDamage`, `game/wp_saberLoad.cpp:Saber_ParseSplashDamage2`, `game/wp_saberLoad.cpp:Saber_ParseSplashKnockback`, `game/wp_saberLoad.cpp:Saber_ParseSplashKnockback2`, `game/wp_saberLoad.cpp:Saber_ParseSplashRadius`, `game/wp_saberLoad.cpp:Saber_ParseSplashRadius2`
- **JK3MP** · applies · bg_saberLoad dispatches Saber_ParseSplashDamage and Saber_ParseSplashRadius2 through the profile keyword table. `game/bg_saberLoad.c:Saber_ParseSplashDamage`, `game/bg_saberLoad.c:Saber_ParseSplashDamage2`, `game/bg_saberLoad.c:Saber_ParseSplashKnockback`, `game/bg_saberLoad.c:Saber_ParseSplashKnockback2`, `game/bg_saberLoad.c:Saber_ParseSplashRadius`, `game/bg_saberLoad.c:Saber_ParseSplashRadius2`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-profile-style

**Read taught and forbidden styles** · `saber.profile-style`

SetSaber binds known styles. Allowed and single-blade style data constrain subsequent cycling.

- **JK2SP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK2MP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK3SP** · applies · wp_saberLoad dispatches Saber_ParseSaberStyle and Saber_ParseSingleBladeStyle through the profile keyword table. `game/wp_saberLoad.cpp:Saber_ParseSaberStyle`, `game/wp_saberLoad.cpp:Saber_ParseSaberStyleForbidden`, `game/wp_saberLoad.cpp:Saber_ParseSaberStyleLearned`, `game/wp_saberLoad.cpp:Saber_ParseSingleBladeStyle`
- **JK3MP** · applies · bg_saberLoad dispatches Saber_ParseSaberStyle and Saber_ParseSingleBladeStyle through the profile keyword table. `game/bg_saberLoad.c:Saber_ParseSaberStyle`, `game/bg_saberLoad.c:Saber_ParseSaberStyleForbidden`, `game/bg_saberLoad.c:Saber_ParseSaberStyleLearned`, `game/bg_saberLoad.c:Saber_ParseSingleBladeStyle`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-profile-throw

**Read thrown hilt restrictions** · `saber.profile-throw`

Throw availability, return damage and bounce settings influence different phases after parsing.

- **JK2SP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK2MP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK3SP** · applies · wp_saberLoad dispatches Saber_ParseBounceOnWalls and Saber_ParseThrowable through the profile keyword table. `game/wp_saberLoad.cpp:Saber_ParseBounceOnWalls`, `game/wp_saberLoad.cpp:Saber_ParseReturnDamage`, `game/wp_saberLoad.cpp:Saber_ParseSingleBladeThrowable`, `game/wp_saberLoad.cpp:Saber_ParseThrowable`
- **JK3MP** · applies · bg_saberLoad dispatches Saber_ParseBounceOnWalls and Saber_ParseThrowable through the profile keyword table. `game/bg_saberLoad.c:Saber_ParseBounceOnWalls`, `game/bg_saberLoad.c:Saber_ParseReturnDamage`, `game/bg_saberLoad.c:Saber_ParseSingleBladeThrowable`, `game/bg_saberLoad.c:Saber_ParseThrowable`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-profile-toggle

**Read shutdown and water restrictions** · `saber.profile-toggle`

Initial blade masks alone do not resolve manual or submerged operation.

- **JK2SP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK2MP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK3SP** · applies · Saber_ParseOnInWater and the manual deactivation handlers supply blade restrictions. `game/wp_saberLoad.cpp:Saber_ParseNoManualDeactivate`, `game/wp_saberLoad.cpp:Saber_ParseNoManualDeactivate2`, `game/wp_saberLoad.cpp:Saber_ParseOnInWater`
- **JK3MP** · applies · manual deactivation flags are parsed, while Saber_ParseOnInWater only skips the line. `game/bg_saberLoad.c:Saber_ParseNoManualDeactivate`, `game/bg_saberLoad.c:Saber_ParseNoManualDeactivate2`, `game/bg_saberLoad.c:Saber_ParseOnInWater`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-profile-trail

**Select a blade trail style** · `saber.profile-trail`

Profile style choice precedes the timed trail activation in saber.trail-state.

- **JK2SP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK2MP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK3SP** · applies · wp_saberLoad dispatches Saber_ParseTrailStyle and Saber_ParseTrailStyle2 through the profile keyword table. `game/wp_saberLoad.cpp:Saber_ParseTrailStyle`, `game/wp_saberLoad.cpp:Saber_ParseTrailStyle2`
- **JK3MP** · applies · bg_saberLoad dispatches Saber_ParseTrailStyle and Saber_ParseTrailStyle2 through the profile keyword table. `game/bg_saberLoad.c:Saber_ParseTrailStyle`, `game/bg_saberLoad.c:Saber_ParseTrailStyle2`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-profile-visibility

**Read visual suppression flags** · `saber.profile-visibility`

Blade masking and effect suppression are separate from the equipped hilt and its geometry.

- **JK2SP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK2MP** · excluded · Outcast uses fixed saber data without Academy .sab profile keywords.
- **JK3SP** · applies · wp_saberLoad dispatches Saber_ParseNoBlade and Saber_ParseNoIdleEffect2 through the profile keyword table. `game/wp_saberLoad.cpp:Saber_ParseNoBlade`, `game/wp_saberLoad.cpp:Saber_ParseNoBlade2`, `game/wp_saberLoad.cpp:Saber_ParseNoClashFlare`, `game/wp_saberLoad.cpp:Saber_ParseNoClashFlare2`, `game/wp_saberLoad.cpp:Saber_ParseNoDLight`, `game/wp_saberLoad.cpp:Saber_ParseNoDLight2`, `game/wp_saberLoad.cpp:Saber_ParseNoIdleEffect`, `game/wp_saberLoad.cpp:Saber_ParseNoIdleEffect2`
- **JK3MP** · applies · bg_saberLoad dispatches Saber_ParseNoBlade and Saber_ParseNoIdleEffect2 through the profile keyword table. `game/bg_saberLoad.c:Saber_ParseNoBlade`, `game/bg_saberLoad.c:Saber_ParseNoBlade2`, `game/bg_saberLoad.c:Saber_ParseNoClashFlare`, `game/bg_saberLoad.c:Saber_ParseNoClashFlare2`, `game/bg_saberLoad.c:Saber_ParseNoDLight`, `game/bg_saberLoad.c:Saber_ParseNoDLight2`, `game/bg_saberLoad.c:Saber_ParseNoIdleEffect`, `game/bg_saberLoad.c:Saber_ParseNoIdleEffect2`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-pull-attack

**Coordinate a Force pull strike** · `saber.pull-attack`

The victim alignment and attack follow-up extend beyond ordinary Force displacement.

- **JK2SP** · excluded · Force pull resolves targets independently. No coordinated saber pull-strike move adjusts both actors for a paired attack.
- **JK2MP** · excluded · Force pull resolves targets independently. No coordinated saber pull-strike move adjusts both actors for a paired attack.
- **JK3SP** · applies · PM_AdjustAnglesToPuller - Gate the special Force pull attack and coordinate the puller and target commands during its approach. `game/bg_pangles.cpp:PM_AdjustAnglesToPuller`, `game/bg_panimate.cpp:PM_CheckPullAttack`, `game/g_active.cpp:G_PullAttack`, `game/wp_saber.cpp:G_TryingPullAttack`
- **JK3MP** · excluded · the PM_CheckPullAttack gameplay branch is compiled out.

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion), [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-ready-pose

**Select a saber-ready pose** · `saber.ready-pose`

SaberMoveController uses ready states. Authored stance selection differs from the MP holster and flight fallback.

- **JK2SP** · applies · PM_SetSaberMove chooses stance clips when entering ready and PM_Footsteps selects standing leg poses. `game/bg_pmove.cpp:PM_SetSaberMove`, `game/bg_pmove.cpp:PM_Footsteps`
- **JK2MP** · applies · BG_InSaberStandAnim - Resolve the saber-ready animation from current stance or style. `game/bg_panimate.c:BG_InSaberStandAnim`
- **JK3SP** · applies · PM_ReadyPoseForSaberAnimLevel - Resolve the saber-ready animation from current stance or style. `game/bg_pmove.cpp:PM_ReadyPoseForSaberAnimLevel`
- **JK3MP** · applies · BG_InSaberStandAnim - Resolve the saber-ready animation from current stance or style. `game/bg_panimate.c:BG_InSaberStandAnim`, `game/bg_panimate.c:BG_SaberStanceAnim`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope saber-roll-stab

**Convert an eligible roll into a stab** · `saber.roll-stab`

Movement owns the roll. Weapon interruption also checks the equipped saber restrictions.

- **JK2SP** · excluded · Roll recovery and flip stab have separate input branches. The saber move list has no LS_ROLL_STAB conversion during a roll.
- **JK2MP** · excluded · Roll recovery and flip stab have separate input branches. The saber move list has no LS_ROLL_STAB conversion during a roll.
- **JK3SP** · applies · PM_WeaponLightsaber tests both equipped hilts for SFL_NO_ROLL_STAB before setting LS_ROLL_STAB. `game/bg_pmove.cpp:PM_WeaponLightsaber`
- **JK3MP** · applies · PM_CanDoRollStab - PM_WeaponLightsaber checks a rolling attack transition and equipment restrictions before interrupting the roll. `game/bg_saber.c:PM_CanDoRollStab`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-scripted-drop

**Place and release a hilt by script** · `saber.scripted-drop`

A valid script request may launch a held hilt first and clear NPC input. Ordinary character relocation omits both actions.

- **JK2SP** · excluded · Q3_Set handles SET_SABERACTIVE and throw rank. Neither places a released saber at an authored origin.
- **JK2MP** · excluded · multiplayer uses a separate command and inventory path from SP.
- **JK3SP** · applies · WP_SetSaberOrigin - The Q3 script setter rejects invalid saber entities and saber droids, launches a held hilt if needed, moves its trajectory base, drops it and clears NPC attack to prevent instant recall. `game/wp_saber.cpp:WP_SetSaberOrigin`
- **JK3MP** · excluded · multiplayer uses a separate command and inventory path from SP.

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-special-cost

**Check and spend resources for a special** · `saber.special-cost`

Academy special requests require a cost gate independent of ordinary Force casting.

- **JK2SP** · excluded · Power expenditure for levitation or a throw is independent of the saber move. No per-special cost and drain policy guards kata or roll attacks.
- **JK2MP** · excluded · Power expenditure for levitation or a throw is independent of the saber move. No per-special cost and drain policy guards kata or roll attacks.
- **JK3SP** · applies · G_CostForSpecialMove - Check available power and calculate the charge for a special saber move before execution. `game/wp_saber.cpp:G_CostForSpecialMove`, `game/wp_saber.cpp:G_DrainPowerForSpecialMove`, `game/wp_saber.cpp:G_EnoughPowerForSpecialMove`
- **JK3MP** · applies · BG_EnoughForcePowerForMove - Check available power and calculate the charge for a special saber move before execution. `game/bg_saber.c:BG_EnoughForcePowerForMove`, `game/bg_saber.c:PM_SaberPowerCheck`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-special-input

**Distinguish a special request from a throw** · `saber.special-input`

SpecialAttackJK3 is downstream of input recognition and weapon state checks.

- **JK2SP** · excluded · Alternate fire requests throw or guidance. Attack direction selects special cuts without a Force Focus or attack-plus-alt kata discriminator.
- **JK2MP** · excluded · Alternate fire requests throw or guidance. Attack direction selects special cuts without a Force Focus or attack-plus-alt kata discriminator.
- **JK3SP** · applies · G_TryingSpecial - PM_WeaponLightsaber distinguishes special attack input from ordinary attack or throw. `game/wp_saber.cpp:G_TryingSpecial`
- **JK3MP** · applies · PM_CanDoKata tests simultaneous attack and alternate attack. PM_WeaponLightsaber arbitrates this against the throw request. `game/bg_saber.c:PM_CanDoKata`, `game/bg_saber.c:PM_WeaponLightsaber`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-splash

**Damage nearby victims from a blade impact** · `saber.splash`

Profile splash settings do not establish area victim filtering and damage.

- **JK2SP** · excluded · WP_SaberDamageTrace aggregates directly struck victims. It has no secondary radial damage request from a configured blade impact.
- **JK2MP** · excluded · WP_SaberPositionUpdate assigns splashMethodOfDeath on the flying entity. CheckThrownSaberDamaged checks individual contact and does not apply blade splash.
- **JK3SP** · applies · WP_SaberRadiusDamage - Apply optional blade-specific radius damage and knockback to nearby eligible actors in addition to the direct victim. `game/wp_saber.cpp:WP_SaberRadiusDamage`
- **JK3MP** · applies · WP_SaberRadiusDamage - Apply optional blade-specific radius damage and knockback to nearby eligible actors in addition to the direct victim. `game/w_saber.c:WP_SaberRadiusDamage`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-stab-down

**Attack a prone opponent from above** · `saber.stab-down`

Attack selection depends on target posture and alignment before controller playback.

- **JK2SP** · excluded · The downward flip stab attacks during a forward aerial. No prone-target stab-down eligibility test exists in the Outcast move selection path.
- **JK2MP** · excluded · The downward flip stab attacks during a forward aerial. No prone-target stab-down eligibility test exists in the Outcast move selection path.
- **JK3SP** · applies · PM_AdjustAnglesForStabDown - Apply the dedicated facing adjustment during the grounded finisher. `game/bg_pangles.cpp:PM_AdjustAnglesForStabDown`, `game/bg_panimate.cpp:PM_CheckStabDown`, `game/bg_panimate.cpp:PM_GoingToAttackDown`, `game/bg_panimate.cpp:PM_StabDownAnim`
- **JK3MP** · applies · BG_StabDownAnim - Test a downed target and recognize the resulting downward finisher independently of ordinary directional cuts. `game/bg_panimate.c:BG_StabDownAnim`, `game/bg_saber.c:PM_CheckStabDown`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion), [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-start-transition

**Scale saber startup and transition playback** · `saber.start-transition`

SaberStartTransAnimJK3 adjusts animation speed. Transition classification alone does not select a rate.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · applies · BG_SaberStartTransAnim - Adjust playback speed for saber starts and transitions before playback and frame-sensitive checks. `game/bg_panimate.c:BG_SaberStartTransAnim`
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · BG_SaberStartTransAnim - Adjust playback speed for saber starts and transitions before playback and frame-sensitive checks. `game/bg_panimate.c:BG_SaberStartTransAnim`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope saber-swing-sound

**Choose a swing cue by attack speed** · `saber.swing-sound`

The movement-triggered sound can fire without a confirmed blade contact.

- **JK2SP** · applies · PM_SetSaberMove chooses a saberhup range by swing class and draws a sample from that range. `game/bg_pmove.cpp:PM_SetSaberMove`
- **JK2MP** · applies · PM_SetSaberMove emits EV_SABER_ATTACK. CG_EntityEvent chooses a random saberhup sample without campaign speed buckets. `game/bg_saber.c:PM_SetSaberMove`, `cgame/cg_event.c:CG_EntityEvent`
- **JK3SP** · applies · WP_SaberSwingSound - Movement dispatch selects the swing speed cue for the active attack even without a hit. `game/wp_saber.cpp:WP_SaberSwingSound`
- **JK3MP** · applies · CG_EntityEvent resolves EV_SABER_ATTACK to a random saberhup or a client hilt swingSound override. `cgame/cg_event.c:CG_EntityEvent`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-throw-knockdown

**Knock down an intercepted thrown hilt** · `saber.throw-knockdown`

BlockThrownSaber can request defense. The subsequent throw-level contest determines the hilt outcome.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · excluded · thrownSaberTouch redirects the outgoing saber to saberBackToOwner. This return path does not create an intercepted, dropped hilt.
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · saberCheckKnockdown_Thrown - Compare defense and throw levels for a possible thrown-hilt knockdown. `game/w_saber.c:saberCheckKnockdown_Thrown`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-trail-state

**Enable and expire blade trails** · `saber.trail-state`

SaberPresentation rendering needs active trail lifetime independently of the configured trail style.

- **JK2SP** · applies · PM_SetSaberMove updates saberTrail.inAction and duration from trailLength. CG_AddSaberBlade consumes the trail state. `game/bg_pmove.cpp:PM_SetSaberMove`, `cgame/cg_players.cpp:CG_AddSaberBlade`
- **JK2MP** · applies · CG_AddSaberBlade reads replicated saberMove, Speed and flight state and suppresses stale trail segments after the two-second cutoff. `cgame/cg_players.c:CG_AddSaberBlade`
- **JK3SP** · applies · PM_SetSaberMove calls SaberActivateTrail or SaberDeactivateTrail using move data. `game/bg_pmove.cpp:PM_SetSaberMove`
- **JK3MP** · applies · BG_BLADE_ActivateTrail - Activate or stop per-blade trail histories separately from blade ignition. `game/bg_saberLoad.c:BG_BLADE_ActivateTrail`, `game/bg_saberLoad.c:BG_BLADE_DeactivateTrail`, `game/bg_saberLoad.c:BG_SI_ActivateTrail`, `game/bg_saberLoad.c:BG_SI_DeactivateTrail`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-transition-damage

**Enable contact damage during transitions** · `saber.transition-damage`

SaberBladeEffectsJK3 must distinguish a damaging transition from an ordinary phase classification.

- **JK2SP** · excluded · Outcast uses a single fixed hilt outside Academy selectable hilt and secondary blade data.
- **JK2MP** · excluded · Outcast uses a single fixed hilt outside Academy selectable hilt and secondary blade data.
- **JK3SP** · applies · WP_SaberBladeDoTransitionDamage - Select the applicable blade group when deciding whether transitions can inflict damage. `game/wp_saberLoad.cpp:WP_SaberBladeDoTransitionDamage`, `game/wp_saberLoad.cpp:WP_SaberBladeUseSecondBladeStyle`
- **JK3MP** · applies · WP_SaberBladeDoTransitionDamage - Select the applicable blade group when deciding whether transitions can inflict damage. `game/bg_saberLoad.c:WP_SaberBladeDoTransitionDamage`, `game/bg_saberLoad.c:WP_SaberBladeUseSecondBladeStyle`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope saber-wall-sound

**Play a hilt collision sound on walls** · `saber.wall-sound`

A bounce with no actor damage needs its own hilt sound choice.

- **JK2SP** · applies · WP_SaberDamageTrace chooses a saberbounce variant at a wall and CG_AddSaberBlade has a separate contact cue. `game/wp_saber.cpp:WP_SaberDamageTrace`, `cgame/cg_players.cpp:CG_AddSaberBlade`
- **JK2MP** · applies · CG_AddSaberBlade gates saberhitwall playback on a 100 ms contact debounce. Academy stores the deadline per blade. `cgame/cg_players.c:CG_AddSaberBlade`
- **JK3SP** · applies · WP_SaberBounceOnWallSound - Play the configured wall bounce sound for a hilt collision separately from hit effects. `game/wp_saber.cpp:WP_SaberBounceOnWallSound`
- **JK3MP** · applies · CG_AddSaberBlade gates saberhitwall playback on a 100 ms contact debounce. Academy stores the deadline per blade. `cgame/cg_players.c:CG_AddSaberBlade`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

## Retail-first implementation review

Source comparison against `3f31f11e2`. Each block names the primary implementation under review. The linked scope lists the retail functions and variant exclusions. A primary owner does not establish a one-to-one binding for every helper. Runtime tests and unconfirmed axes remain separate.

### Implementation saber-activation

[Activate or suppress individual blades](#scope-saber-activation)

- **JK3SP** · partial · `saber.activation.sp.owner1` · `src/game/jkx/jk3sp/weapon/Saber.inl:SaberCommandJK3`. The saber console path updates individual blade masks. Unconditional mask writes need checking against manual-deactivation restrictions.
- **JK3MP** · partial · `saber.activation.mp.owner2` · `src/game/jkx/jk3mp/SaberLoadout.inl:SetSecondBlade`. CyclePairedSaber and ReadSabersJK3MP call SetSecondBlade to switch the paired mask. Arbitrary per-blade activation is separate.

### Implementation saber-active-hilt

[Select the active hilt for gameplay queries](#scope-saber-active-hilt)

- **JK3MP** · partial · `saber.active-hilt.mp.owner1` · `src/game/jkx/jk3/weapon/EquippedSaber.inl:EquippedSaber`. PresentAdditionalBlades uses EquippedSaber for both slots, admitting mp_sabers on a network player. Other speed and attack consumers require separate comparison.

Additional variants reviewed against `2909bd671`

- **JK3SP** · partial · `saber.active-hilt.sp.owner1` · `src/game/jkx/jk3sp/weapon/Saber.inl:SaberStyleJK3`. jkxWeaponSaber::Think stores the style derived from sab_mask2 and the primary blade mask for UpdateAnimState (62ee35f41). RestrictsMovement reads both equipped definitions without checking each active mask. Per-hilt inactive restrictions remain unverified.

### Implementation saber-backflip-attack

[Select a backward acrobatic attack](#scope-saber-backflip-attack)

- **JK3SP, JK3MP** · missing. SelectSpecial covers aerial flips and a strong forward leap. A backflip movement pose does not request the dedicated backward saber attack in either selection branch.

### Implementation saber-blade-length

[Advance blade extension and retraction](#scope-saber-blade-length)

- **JK3MP** · partial · `saber.blade-length.mp.owner1` · `src/game/jkx/weapon/WeaponSaber.cpp:jkxWeaponSaber::CurrentBladeLength`. SetBladeTravel and CurrentBladeLength advance an extension fraction used by PresentBlade. The extra blades share this clock instead of independent desired lengths.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `saber.blade-length.sp.owner1` · `src/game/jkx/weapon/WeaponSaber.cpp:jkxWeaponSaber::CurrentBladeLength`. PresentBlade drives SetBladeTravel and CurrentBladeLength. The full travel lasts 1000 ms in third person and 600/300 ms extending/retracting in first person. The distinct retail camera and in-flight transitions are not all established.
- **JK2MP** · partial · `saber.blade-length.mp.owner2` · `src/game/jkx/weapon/WeaponSaber.cpp:jkxWeaponSaber::CurrentBladeLength`. PresentBlade uses the same camera-dependent 1000 or 600/300 ms travel clock as campaign play. It extends and clamps, but CG_AddSaberBlade starts at one unit and advances 0.05 units per ms independently of that camera policy.
- **JK3SP** · partial · `saber.blade-length.sp.owner1` · `src/game/jkx/weapon/WeaponSaber.cpp:jkxWeaponSaber::CurrentBladeLength`. PresentBlade applies saberLength and the primary activation mask. PresentAdditionalBlades uses the same elapsed travel fraction across slots, without the retail separate desired length and transition for each blade.

### Implementation saber-broken-knockdown

[Disarm a player after a broken parry](#scope-saber-broken-knockdown)

- **JK3MP** · missing. The MP blade contact path can request a broken reaction. It has no matching power and recent swing test that ejects the held hilt on a broken parry.

### Implementation saber-campaign-hilt-selection

[Apply initial campaign hilt choices](#scope-saber-campaign-hilt-selection)

2026-12-18 Yavin1b. Before the correction, the archived single_1 and none pair failed validation. The empty primary hilt made the right-hand attachment fail, returning from runner 319 before its first animation. With the same settings, the staged encounter created a cinematic_hand_prop and the same Jaden actor played BOTH_CIN_1 and BOTH_CIN_3 on both channels. The NULL alternative is source-matched. No changes to the player’s archived defaults are required.

- **JK3SP** · partial · `saber.campaign-hilt-selection.sp.owner1` · `src/game/jkx/jk3sp/weapon/Saber.inl:InitSabers`. For an unconfigured owner, InitSabers follows G_SetSabersFromCVars and treats none and NULL as an empty off hand before validating equipment. This keeps the primary hilt available to cinematic Jaden. Item replacement and invalid first-hilt fallback remain to check.

### Implementation saber-cinematic-control

[Protect cinematic saber actions](#scope-saber-cinematic-control)

- **JK3SP** · missing. G_InCinematicSaberAnim checks BS_CINEMATIC and BOTH_CIN_16 or BOTH_CIN_17. Neither paired contact nor damage paths test those poses. Suppressing input is a separate rule.

### Implementation saber-configuration-command

[Change equipped hilts and colors](#scope-saber-configuration-command)

- **JK2SP** · partial · `saber.configuration-command.sp.owner1` · `src/game/jkx/weapon/WeaponSaber.cpp:SaberCommand`. RegisterCommands routes saberColor to SaberCommand, which updates the Outcast color cvar. Verify validation and named-color conversion.
- **JK3SP** · partial · `saber.configuration-command.sp.owner2` · `src/game/jkx/jk3sp/weapon/Saber.inl:SaberCommandJK3`. SaberCommandJK3 routes equipment, blade mask and color edits to the active campaign actor. Confirm removal and invalid color behavior.
- **JK3MP** · partial · `saber.configuration-command.mp.owner3` · `src/game/jkx/jk3mp/SaberLoadout.inl:SpawnSabersJK3MP`. SpawnToPoint accepts userinfo hilts and colors via SpawnSabersJK3MP. The selection binds only legal pairs. WP_SaberSetColor has no proven direct retail MP caller.

Additional variants reviewed against `2909bd671`

- **JK2MP** · missing. Bot setup can write color1, but SpawnSabersJK3MP alone consumes that userinfo. The Outcast tint path uses saberColor and a saber_color spawn argument instead of publishing the selected userinfo color to peers.

### Implementation saber-dead-hilt

[Simulate a discarded multiplayer hilt](#scope-saber-dead-hilt)

- **JK2MP, JK3MP** · partial. The initial comparison found that BeginMove cleared prediction without leaving a hilt. [InterruptSaberThrow](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::InterruptSaberThrow") now hands off the in-flight pose and velocity before that reset. [MakeDeadSaber](../../src/game/jkx/mp/DeadSaber.cpp "jkxDeadSaber::MakeDeadSaber") creates a separate server entity. Independent snapshots carry model, skin, origin and angles. SP LooseSaber remains recoverable and has a different lifetime.
- **JK2MP** · Outcast uses its stock model and a six-unit cube. A disconnect or loss of throw rank drops the hilt. **JK3MP** · Academy keeps the primary model and skin with half the vertical extent. Disconnect clears invalid ownership and losing only throw rank recalls the weapon. Both drop on death, spectating and loss of offense.
- [World motion and qualification](jkx-world-source-inventory.md#w8-discarded-arena-hilts) records the initial missile gap. [Body defense](jkx-world-source-inventory.md#w8-discarded-hilt-defense) now handles absorption, deflection, reflection and cooldown with the existing guard snapshot. Live checks, private-duel filtering and Academy heavy-only target flags remain outstanding. The native saber-bounce command exported three byte-identical WAVs and the same sound shader in independent Outcast and Academy runs. The standard jk2-saber-contacts conversion includes the shared bank.

### Implementation saber-drop-command

[Drop carried sabers on command](#scope-saber-drop-command)

- **JK3SP** · missing. RegisterCommands exposes saber configuration, color, blade and cycle commands, without a Cmd_SaberDrop_f entry. Combat DropHilt has no equivalent command request.

### Implementation saber-dual-mirror

[Substitute an opposed dual attack](#scope-saber-dual-mirror)

- **JK3SP** · partial · `saber.dual-mirror.sp.owner1` · `src/game/jkx/jk3sp/weapon/Saber.inl:DualAttackJK3`. StartMove can substitute LS_DUAL_LR or LS_DUAL_FB when hostile actors are within 150 units on opposite sides and noMirrorAttacks permits it. Compare exact target filters.
- **JK3MP** · missing. The dual mirror lookup is Academy SP only and scans idAI. No predicted client-pair mirror substitution exists in the MP selection path.

### Implementation saber-fall-sound

[Select a dropped hilt landing sound](#scope-saber-fall-sound)

- **JK3SP** · partial · `saber.fall-sound.sp.owner1` · `src/game/jkx/weapon/SaberBlade.h:StepDroppedHilt`. LooseSaber and the player drop path call StepDroppedHilt, selecting one of three saber bounces after solid contact. No hilt-specific fallSound or sword sample fallback.

Additional variants reviewed against `2909bd671`

- **JK2SP** · implemented · `saber.fall-sound.sp.owner2` · `src/game/jkx/weapon/SaberBlade.h:StepDroppedHilt`. jkxWeaponSaber, jkxLooseSaber and jkxJedi call StepDroppedHilt. Solid impacts surviving HandleHiltImpact choose one of bounce1 through bounce3 at the impact point before either stopping or spinning (2818fa897). All three samples are staged.

### Implementation saber-grapple

[Initiate and pair a grapple](#scope-saber-grapple)

- **JK3SP, JK3MP** · missing. BeginKyleGrab is a named NPC action. Neither player special selection nor the MP punch path requests the player-initiated melee grapple and victim pair.

### Implementation saber-guard-eligibility

[Open and clear defensive saber state](#scope-saber-guard-eligibility)

- **JK3SP** · partial · `saber.guard-eligibility.sp.owner1` · `src/game/jkx/weapon/WeaponSaber.cpp:jkxWeaponSaber::CanGuardHeldBlade`. CanGuardHeldBlade checks weapon state, flight, owner and visibility before accepting a guard. Obsolete directional block expiry still requires comparison.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `saber.guard-eligibility.sp.owner2` · `src/game/jkx/weapon/SaberMoveController.cpp:jkxSaberMoveController::SubmitBlade`. SubmitBlade combines the current move blocking class with player CanGuardHeldBlade or Jedi defense eligibility. A BLK_NO move cannot guard. Exact expiry of stale blocked responses across interruptions remains unverified.
- **JK2MP, JK3MP** · partial · `saber.guard-eligibility.mp.owner1` · `src/game/jkx/mp/Player.cpp:jkxMultiplayerPlayer::SaberBlockMove`. Blade contacts and thrown defense query SaberBlockMove. It rejects attacks, flight, hand actions, busy phases and the block deadline before defense and facing checks. RecordSaberGuard and QueueNetworkGuard propagate accepted responses. Remaining blocked-state clearing cases are unverified.

### Implementation saber-hilt-pickup

[Copy and collect a dropped saber profile](#scope-saber-hilt-pickup)

- **JK3SP** · missing. LooseSaber::Take requires the same wielder and copies flight state only. It cannot exchange dropped hilt identity, color and item values with another actor.

### Implementation saber-inverted-attack

[Attack from an inverted pose](#scope-saber-inverted-attack)

- **JK3SP** · missing. SelectSpecial checks target and takeoff windows but has no hanging upside-down replacement attack.

### Implementation saber-kick-contact

[Resolve kick contact during an attack](#scope-saber-kick-contact)

- **JK3SP, JK3MP** · missing. Kick move IDs and animation classification exist, but no G_KickSomeMofos limb contact and toss dispatcher is connected to player saber playback. Jump collisions and NPC kicks are separate.

Additional variants reviewed against `2909bd671`

- **JK2SP** · missing. SP UpdateAcrobatics traces a surface and updates the jumper velocity. It never deals the 10-point melee hit or throws the entity used for takeoff. ForceKickFlip is on the separate multiplayer player.

### Implementation saber-kick-selection

[Select a directional kick](#scope-saber-kick-selection)

- **JK3SP, JK3MP** · missing. SelectSpecial includes rear, leap and flip choices, plus campaign kata and spin branches. It has no directional grounded or airborne player kick selector.

### Implementation saber-menu-preview

[Preview legal hilts and blades in menus](#scope-saber-menu-preview)

- **JK3SP, JK3MP** · implemented for standalone hilt and blade previews. See the [campaign chooser](#s9-academy-campaign-saber-chooser) and [arena editor](#s9-academy-arena-saber-editor) for input and navigation limits.

### Implementation saber-move-data-fix

[Synchronize optional saber data corrections](#scope-saber-move-data-fix)

- **JK3MP** · missing. The fixed SaberMoveData table does not apply the optional OpenJK legacy correction from a replicated fixes mask. This is separate from original Raven behavior.

### Implementation saber-paired-jump

[Choose a dual or staff aerial strike](#scope-saber-paired-jump)

- **JK3SP** · partial · `saber.paired-jump.sp.owner1` · `src/game/jkx/weapon/WeaponSaber.cpp:jkxWeaponSaber::SelectSpecial`. AdjustAttackJK3 reserves a jump command. SelectSpecial then selects the dual leap or random left and right staff strike. Check authored overrides and charge windows separately.
- **JK3MP** · missing. The network branch of SelectSpecial returns after rear, lunge, strong leap or flip tests, before the campaign dual or staff switch.

### Implementation saber-parry-counter

[Choose an attack after parrying](#scope-saber-parry-counter)

- **JK3SP** · partial · `saber.parry-counter.sp.owner1` · `src/game/jkx/weapon/SaberMoveController.cpp:jkxSaberMoveController::Successor`. Player attack chains call Successor with guard and no return intent. PHASE_GUARD maps a parry endQuad to AttackMoveForQuad. Remaining special-input precedence and controlled NPC cases unverified.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `saber.parry-counter.sp.owner2` · `src/game/jkx/weapon/SaberMoveController.cpp:jkxSaberMoveController::Successor`. AdvanceSaberAttack sends a chaining guard into Successor, which finds a cut starting at endQuad. The five player quadrants agree. The separate PM_NPCSaberAttackFromQuad decision for uncontrolled actors remains unverified.
- **JK2MP** · partial · `saber.parry-counter.mp.owner1` · `src/game/jkx/weapon/SaberMoveController.cpp:jkxSaberMoveController::Successor`. AdvanceSaberAttack reaches PHASE_GUARD in Successor. AttackMoveForQuad uses matching starts for every quadrant, while JK2MP swaps the upper diagonals, mapping TR to TL2BR and TL to TR2BL.
- **JK3MP** · partial · `saber.parry-counter.mp.owner2` · `src/game/jkx/weapon/SaberMoveController.cpp:jkxSaberMoveController::Successor`. AdvanceSaberAttack chains a guard via Successor. AttackMoveForQuad returns T2B, TR2BL, TL2BR, BR2TL and BL2TR from their corresponding end quadrants. The exact window for special requests replacing these counters remains unverified.

### Implementation saber-profile-attacks

[Resolve authored special attack overrides](#scope-saber-profile-attacks)

- **JK3SP, JK3MP** · missing. SaberCatalog copies hilt key strings. The attack selectors choose fixed clips by style and inputs without resolving the authored jump, kata or lunge move replacements.

### Implementation saber-profile-blades

[Resolve per-blade geometry and colors](#scope-saber-profile-blades)

- **JK3SP** · partial · `saber.profile-blades.sp.owner1` · `src/tools/q3converter/Q3Sabers.inl:SaberCatalog`. SaberCatalog validates one to eight blades and requires attachment tags. PresentAdditionalBlades reads per-blade length and radius. Verify secondary grouping and color precedence separately.
- **JK3MP** · partial · `saber.profile-blades.mp.owner2` · `src/tools/q3converter/Q3Sabers.inl:SaberCatalog`. SaberCatalog validates one to eight blades and requires attachment tags. PresentAdditionalBlades reads per-blade length and radius. Verify secondary grouping and color precedence separately.

### Implementation saber-profile-break

[Read or discard replacement hilt names](#scope-saber-profile-break)

- **JK3SP** · missing. SaberCatalog copies brokenSaber names as text. No hilt replacement follows a damageable surface hit in ApplySaberDamage.
- **JK3MP** · inactive. Both Academy MP brokenSaber parsers consume tokens but leave the assignments commented out. The original and OpenJK parser paths supply no replacement identity to exercise. SP breakage must be assessed separately.

### Implementation saber-profile-chain

[Read the authored chain limit](#scope-saber-profile-chain)

- **JK3SP** · partial · `saber.profile-chain.sp.owner1` · `src/game/jkx/jk3/weapon/SaberEquipment.h:BindSabersJK3`. BindSabersJK3 transfers maxChain from the primary profile. CanChain uses ChainRuleJK3 with rage and recovery. Verify dual hilt precedence.
- **JK3MP** · partial · `saber.profile-chain.mp.owner2` · `src/game/jkx/jk3/weapon/SaberEquipment.h:BindSabersJK3`. SpawnSabersJK3MP reaches BindSabersJK3 and stores sab_maxChain. CanChain reads the authored limit only in its JK3SP branch, leaving MP enforcement outstanding.

### Implementation saber-profile-damage

[Read blade damage modifiers](#scope-saber-profile-damage)

- **JK3SP, JK3MP** · missing. The converter retains raw modifiers. ApplySaberDamage uses computed contact damage without a per-group profile damageScale, knockbackScale or noDismemberment gate.

### Implementation saber-profile-effects

[Choose profile contact effects](#scope-saber-profile-effects)

- **JK3SP, JK3MP** · missing. SaberCatalog passes effect strings through. ApplySaberDamage uses built-in blade effect grouping without resolving profile hitPersonEffect or blockEffect replacements.

### Implementation saber-profile-equipment

[Apply hilt equipment restrictions](#scope-saber-profile-equipment)

- **JK3SP** · partial · `saber.profile-equipment.sp.owner1` · `src/game/jkx/jk3sp/weapon/Saber.inl:SetSaber`. SetSaber rejects incompatible two-handed and offhand combinations. Force restrictions and wrist attachment remain separate.
- **JK3MP** · partial · `saber.profile-equipment.mp.owner2` · `src/game/jkx/jk3mp/SaberLoadout.inl:PlayerHilt`. PlayerHilt rejects notInMP entries and two-handed offhands before SpawnSabersJK3MP binds a pair. The MP keyword parser skips notInMP, so compare list filtering independently.

### Implementation saber-profile-guard

[Read guard and parry modifiers](#scope-saber-profile-guard)

- **JK3SP, JK3MP** · missing. Guard eligibility and broken responses use actor state. No equipped-profile parryBonus or disarmBonus resolution was found in the active contact and lock paths.

### Implementation saber-profile-lock

[Read lock eligibility and contest bonuses](#scope-saber-profile-lock)

- **JK3SP, JK3MP** · missing. The shared lock entry and pressure paths do not apply the copied hilt lockability or lockBonus values.

### Implementation saber-profile-marks

[Read blade mark shader choices](#scope-saber-profile-marks)

- **JK3SP, JK3MP** · missing. SaberCatalog preserves mark names but the contact renderer does not resolve G2 mark shader overrides by blade group.

### Implementation saber-profile-poses

[Resolve equipped gesture overrides](#scope-saber-profile-poses)

- **JK3SP, JK3MP** · missing. UpdateAnimState chooses the ready pose from active style. It does not apply the authored ready, draw or gesture animation overrides from a saber profile.

### Implementation saber-profile-restrictions

[Apply hilt movement and attack prohibitions](#scope-saber-profile-restrictions)

- **JK3SP** · partial · `saber.profile-restrictions.sp.owner1` · `src/game/jkx/weapon/WeaponSaber.cpp:jkxWeaponSaber::RestrictsMovement`. RestrictsMovement checks both equipped slots and actor fallback flags. DualAttackJK3 and SpecialAttackJK3 also gate mirror attacks and stab-down. Verify remaining restrictions by move.
- **JK3MP** · missing. RestrictsMovement returns false outside JK3SP. MP BeginMove and SelectSpecial use their own movement rules without consulting the complete saber prohibition table.

### Implementation saber-profile-sounds

[Select hilt and blade group audio](#scope-saber-profile-sounds)

- **JK3SP** · partial · `saber.profile-sounds.sp.owner1` · `src/tools/q3converter/Q3Sabers.inl:SaberCatalog`. SaberCatalog resolves sound-prefixed references and writes conversion jobs. Hilt activation uses converted soundOn and soundOff, but attack cues still use Outcast samples.
- **JK3MP** · partial · `saber.profile-sounds.mp.owner2` · `src/tools/q3converter/Q3Sabers.inl:SaberCatalog`. SaberCatalog resolves sound-prefixed references and writes conversion jobs. Hilt activation uses converted soundOn and soundOff, but attack cues still use Outcast samples.

### Implementation saber-profile-speed

[Read hilt speed multipliers](#scope-saber-profile-speed)

- **JK3SP** · partial · `saber.profile-speed.sp.owner1` · `src/game/jkx/weapon/WeaponSaber.cpp:jkxWeaponSaber::MovementSpeed`. MovementSpeed multiplies equipped moveSpeedScale values for Academy movement. Start still computes saber animation speed independently of authored animSpeedScale.
- **JK3MP** · missing. MovementSpeed applies moveSpeedScale only inside AcademySaber, which requires JK3SP. BindPose never reads MP hilt animSpeedScale. Style-based Rate cannot substitute for these fields.

### Implementation saber-profile-splash

[Read blade splash parameters](#scope-saber-profile-splash)

- **JK3SP, JK3MP** · missing. SaberCatalog copies splash keys without deriving blade-group radius damage and impulse data in the runtime contact path.

### Implementation saber-profile-style

[Read taught and forbidden styles](#scope-saber-profile-style)

- **JK3SP** · partial · `saber.profile-style.sp.owner1` · `src/game/jkx/jk3sp/weapon/Saber.inl:SetSaber`. SetSaber initializes the single style and known style mask from actor values. The named forbidden and learned profile masks are not independently validated.
- **JK3MP** · partial · `saber.profile-style.mp.owner2` · `src/game/jkx/jk3mp/SaberLoadout.inl:SpawnSabersJK3MP`. SpawnSabersJK3MP resolves staff or dual from equipped hilts and otherwise uses offense rank (edc7b8d5c). Cycling fixes the staff single-blade stance to medium. General learned and forbidden masks are absent.

### Implementation saber-profile-throw

[Read thrown hilt restrictions](#scope-saber-profile-throw)

- **JK3SP** · partial · `saber.profile-throw.sp.owner1` · `src/game/jkx/jk3sp/weapon/Saber.inl:CanThrowSaber`. Launch requests consult CanThrowSaber for active primary, throwable and singleBladeThrowable. Return damage and wall bounce overrides remain separate.
- **JK3MP** · missing. RunSaberThrow checks sab_mask1 bit 2 and power rank, without applying the authored throwable, singleBladeThrowable, returnDamage or bounceOnWalls flags. SP hilt checks do not run here.

### Implementation saber-profile-toggle

[Read shutdown and water restrictions](#scope-saber-profile-toggle)

- **JK3SP, JK3MP** · missing. SaberCommandJK3 and CyclePairedSaber change blade masks without a noManualDeactivate gate. The Academy MP parser skips onInWater, unlike SP.

### Implementation saber-profile-trail

[Select a blade trail style](#scope-saber-profile-trail)

- **JK3SP, JK3MP** · missing. SaberPresentation selects jkx/saber/hot_trail. Copied trailStyle values do not choose a primary or secondary trail type.

### Implementation saber-profile-visibility

[Read visual suppression flags](#scope-saber-profile-visibility)

- **JK3SP, JK3MP** · missing. PresentBlade checks active blade masks and Sith sword identity. Neither is the hilt-authored noBlade, noDLight, noClashFlare or noIdleEffect policy for either blade group.

### Implementation saber-pull-attack

[Coordinate a Force pull strike](#scope-saber-pull-attack)

- **JK3SP** · missing. Force pull can move a target, but SelectSpecial and AdjustAttackJK3 do not coordinate a dedicated pull strike and the victim movement command.

### Implementation saber-ready-pose

[Select a saber-ready pose](#scope-saber-ready-pose)

- **JK2MP, JK3MP** · partial · `saber.ready-pose.mp.owner1` · `src/game/jkx/gamesys/PlayerAnimation.inl:idPlayer::UpdateAnimState`. UpdateAnimState reads the active style for a grounded saber, selects fast, slow, dual or staff stance with a stand fallback and allows supported walking clips. Verify all holstered and transition windows.
- **JK3SP** · partial · `saber.ready-pose.sp.owner2` · `src/game/jkx/gamesys/PlayerAnimation.inl:idPlayer::UpdateAnimState`. UpdateAnimState reads the active style for a grounded saber, selects fast, slow, dual or staff stance with a stand fallback and allows supported walking clips. Verify all holstered and transition windows.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `saber.ready-pose.sp.owner1` · `src/game/jkx/gamesys/PlayerAnimation.inl:idPlayer::UpdateAnimState`. UpdateAnimState reads saberStyle on an active grounded Outcast saber, picks fast, slow or stand and copies the pose to standing legs. The locomotion overrides and all return-to-ready windows remain unverified.

### Implementation saber-roll-stab

[Convert an eligible roll into a stab](#scope-saber-roll-stab)

- **JK3SP, JK3MP** · missing. LS_ROLL_STAB is recognized in attack classification. SelectSpecial does not convert an ongoing player roll into this move or check both hilt restrictions.

### Implementation saber-scripted-drop

[Place and release a hilt by script](#scope-saber-scripted-drop)

- **JK3SP** · missing. DropHilt handles flight and contact, but no Academy script setter launches a held saber, relocates the trajectory and clears the NPC attack button together.

### Implementation saber-special-cost

[Check and spend resources for a special](#scope-saber-special-cost)

- **JK3SP** · partial · `saber.special-cost.sp.owner1` · `src/game/jkx/weapon/WeaponSaber.cpp:jkxWeaponSaber::StartSpecial`. CanDoKataJK3 gates activation and StartSpecial deducts SABER_KATA_COST only after StartMove succeeds. Other special attack costs need separate checks.
- **JK3MP** · missing. MP SelectSpecial admits rear, lunge and jump moves without a per-special Force cost check. BeginMove suspends regeneration for special moves but does not pay the action cost.

### Implementation saber-special-input

[Distinguish a special request from a throw](#scope-saber-special-input)

- **JK3SP** · partial · `saber.special-input.sp.owner1` · `src/game/jkx/jk3sp/weapon/Saber.inl:SpecialAttackJK3`. TryingKataAttackJK3 detects the combined buttons and SpecialAttackJK3 distinguishes kata, grounded spin and stab-down requests. Other special input combinations remain to compare.

Additional variants reviewed against `2909bd671`

- **JK3MP** · missing. TryingKataAttackJK3 explicitly admits JK3SP only (6aba22d4c). SelectSpecial returns through the multiplayer attack branch before SpecialAttackJK3. No MP kata competes with the throw request on simultaneous buttons.

### Implementation saber-splash

[Damage nearby victims from a blade impact](#scope-saber-splash)

- **JK3SP, JK3MP** · missing. ApplySaberDamage resolves swept victims. No separate area query applies the configured radius and splash impulse at the blade contact.

### Implementation saber-stab-down

[Attack a prone opponent from above](#scope-saber-stab-down)

- **JK3SP** · partial · `saber.stab-down.sp.owner1` · `src/game/jkx/jk3sp/weapon/Saber.inl:SpecialAttackJK3`. SelectSpecial calls SpecialAttackJK3 for a grounded forward attack. It tests a grounded knocked-down opponent, height, distance and facing before choosing single, dual or staff. Verify lock-on and movement details.
- **JK3MP** · missing. The network SelectSpecial path handles rear and aerial attacks before the SP-only prone-target test. No MP stab-down request follows that test.

### Implementation saber-start-transition

[Scale saber startup and transition playback](#scope-saber-start-transition)

- **JK2MP** · partial · `saber.start-transition.mp.owner1` · `src/game/jkx/weapon/SaberMoveController.cpp:jkxSaberMoveController::BindPose`. BindPose applies Rate to the torso and synchronized legs. Fast and strong transition groups use distinct rates. Full BG_SaberStartTransAnim filtering and modifiers remain unverified.
- **JK3MP** · partial · `saber.start-transition.mp.owner1` · `src/game/jkx/weapon/SaberMoveController.cpp:jkxSaberMoveController::BindPose`. BindPose applies Rate to matching MP transition clips, but SaberStartTransAnimJK3 is SP-only and the MP branch lacks broken-arm adjustments.

### Implementation saber-swing-sound

[Choose a swing cue by attack speed](#scope-saber-swing-sound)

- **JK3SP** · partial · `saber.swing-sound.sp.owner1` · `src/game/jkx/weapon/SaberMoveController.cpp:jkxSaberMoveController::PlaySwingSound`. Successful controller playback calls PlaySwingSound, choosing an Outcast sample range from style and move. Academy hilt-specific swing audio is not consulted.

Additional variants reviewed against `2909bd671`

- **JK2SP** · implemented · `saber.swing-sound.sp.owner2` · `src/game/jkx/weapon/SaberMoveController.cpp:jkxSaberMoveController::PlaySwingSound`. Play requires successful animation binding and blade length above one. PlaySwingSound selects 1–3 on strong starts or specials, 4–6 on medium swings and 7–9 on strong or Desann swings (a6ee35dc0). The converter aliases saberhup1 to saber_swing.
- **JK2MP** · partial · `saber.swing-sound.mp.owner1` · `src/game/jkx/weapon/SaberMoveController.cpp:jkxSaberMoveController::PlaySwingSound`. The held controller emits a swing after binding the animation. PlaySwingSound uses SP style buckets and a strong windup cue instead of the MP EV_SABER_ATTACK draw over samples 1 through 8.
- **JK3MP** · partial · `saber.swing-sound.mp.owner1` · `src/game/jkx/weapon/SaberMoveController.cpp:jkxSaberMoveController::PlaySwingSound`. The shared PlaySwingSound uses SP move and style buckets instead of the MP 1–8 event draw. It never consults the active Academy hilt swingSound override.

### Implementation saber-throw-knockdown

[Knock down an intercepted thrown hilt](#scope-saber-throw-knockdown)

- **JK3MP** · missing. CheckThrownSaberDamage resolves BlockThrownSaber and starts return. It does not toss the hilt on higher defense or run the retail equal-rank 4-in-10 roll.

### Implementation saber-trail-state

[Enable and expire blade trails](#scope-saber-trail-state)

- **JK3SP** · partial · `saber.trail-state.sp.owner1` · `src/game/jkx/weapon/SaberPresentation.cpp:jkxSaberPresentation::PresentTrail`. Blade presentation calls PresentTrail with active state and retains samples per presentation object. Compare per-blade duration and interruption against the retail activation deadlines.
- **JK3MP** · partial · `saber.trail-state.mp.owner2` · `src/game/jkx/weapon/SaberPresentation.cpp:jkxSaberPresentation::PresentTrail`. Blade presentation calls PresentTrail with active state and retains samples per presentation object. Compare per-blade duration and interruption against the retail activation deadlines.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `saber.trail-state.sp.owner2` · `src/game/jkx/weapon/SaberPresentation.cpp:jkxSaberPresentation::PresentTrail`. PresentBlade enables the trail on a lit move outside NONE and START. PresentTrail clears inactive or discontinuous samples and records history at 16 ms intervals. It does not derive the active duration from move trailLength.
- **JK2MP** · partial · `saber.trail-state.mp.owner1` · `src/game/jkx/weapon/SaberPresentation.cpp:jkxSaberPresentation::PresentTrail`. PresentBlade feeds PresentTrail a phase-derived active bit. Sample clearing handles position jumps and inactive moves but lacks the separate MP Speed, flight and two-second stale-history conditions.

### Implementation saber-transition-damage

[Enable contact damage during transitions](#scope-saber-transition-damage)

- **JK3SP, JK3MP** · missing. SaberBladeEffects groups selected saber types for presentation. Contact handling does not consult the secondary blade boundary and transitionDamage flags for conditional transition hits.

### Implementation saber-wall-sound

[Play a hilt collision sound on walls](#scope-saber-wall-sound)

- **JK3SP** · missing. PresentContact selects saberhitwall or saberhit for a generic hit. There is no per-blade bounceSound then blockSound fallback for wall rebounds. Dropped-hilt audio is separate.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `saber.wall-sound.sp.owner1` · `src/game/jkx/weapon/WeaponSaber.cpp:jkxWeaponSaber::PresentContact`. PresentBlade calls PresentContact on new frames for the lit blade. It emits saberhitwall on world contact. The separate saberbounce variation from WP_SaberDamageTrace is absent.
- **JK2MP** · partial · `saber.wall-sound.mp.owner1` · `src/game/jkx/weapon/WeaponSaber.cpp:jkxWeaponSaber::PresentContact`. PresentContact chooses saberhitwall for world impacts. nextContactTime delays the next cue by 95 ms while striking or 150 ms otherwise, instead of the MP 100 ms wall interval.
- **JK3MP** · partial · `saber.wall-sound.mp.owner1` · `src/game/jkx/weapon/WeaponSaber.cpp:jkxWeaponSaber::PresentContact`. PresentContact emits saberhitwall on the primary trace. Its weapon-level 95/150 ms deadline is shared, without the MP 100 ms wall debounce for each blade.

## Open outcome review at d4b7b7584

These findings trace the remaining open outcomes to active callers or missing dependencies. Each block identifies the primary owner for comparison. Source findings do not establish runtime verification.

### Review saber-flip

The [Academy MP attack window](#saber-attack-window) and both aerial attacks track the dispatch in Player.h, the move-specific timing in [SaberTraceDamageJK3MP](../../src/game/jkx/jk3mp/SaberContact.h "SaberTraceDamageJK3MP") and the shared curve in [AttackDamageJK3MP](../../src/game/jkx/jk3mp/SaberContact.h "AttackDamageJK3MP"). A formula edit reopens behavior review for the flip and [strong leap](#review-saber-strong-leap). First contact against a crossing target still needs a gameplay trace.

- **JK2SP** · Match the strike window against a moving target · partial. PowerLevelForSaberAnim uses FlipDamageWindow for both aerial clips (c62283f90), power 3 from 300 ms elapsed while over 300 ms remain. Raven and OpenJK PM_PowerLevelForSaberAnim agree. SubmitBlade (acb7e7b9b) samples continuous poses every 50 ms, then ResolveContacts sweeps the arc against posed bodies. JKX requires consecutive submissions and bounded hilt travel. First damage on a crossing victim remains unmeasured. [Prior evidence](#saber-flip)
- **JK3SP** · Match the strike window against a moving target · partial. SaberPowerJK3 gives slash power 3 at elapsed >=550 and remaining >900 ms, stab at elapsed >250 and remaining >1200 ms. Raven and OpenJK PM_PowerLevelForSaberAnim agree. SubmitBlade (acb7e7b9b) samples continuous poses every 50 ms, then ResolveContacts sweeps the arc against posed bodies. JKX requires consecutive submissions and bounded hilt travel. First damage on a crossing victim remains unmeasured. [Prior evidence](#saber-flip)
- **JK2MP** · Match the strike window against a moving target · partial. Medium flips receive 60 on an eligible attack sample, without the campaign's 300 ms gating. SubmitBlade routes to SaberTraceDamage and PrepareDuelDamage (4a15a0b33) behind the strict attack wound deadline. Raven 85f5846 CheckSaberDamage retries shortened current rays after a miss. JKX sweeps between poses instead, so first contact on a crossing victim may differ. [Prior evidence](#saber-flip)
- **JK3MP** · Match the strike window against a moving target · partial. Medium flips use the 80-point half-time peak plus 5, falling to 2 at damage <=40 or <=40% time remaining. SubmitBlade calls SaberTraceDamageJK3MP (c8145321c). Raven and OpenJK default to G_SPSaberDamageTraceLerped, starting a moving sweep at the hilt. TraceSaberDamage tests the current blade first and skips the sweep on contact or damage <=5. Crossing hits can differ. [Prior evidence](#saber-flip)

### Review saber-throw

- **JK3MP** · Reject active optical zoom · missing. BinocularWeaponAllowed permits the Academy saber. RunSaberThrow processes BUTTON_ZOOM and the blade mask without checking predicted.usingBinoculars, leaving active optics outside its rejection conditions. [Prior evidence](#saber-throw)
- **JK2MP** · Reject active optical zoom · implemented. Raven 85f5846 ItemUse_Binoculars rejects WP_SABER or an unready weapon and PM_Weapon clears zoom for a saber. bg_saber.c checks throw eligibility without another zoom test. JKX 819742df6 enforces the exclusion in UseBinoculars and ScopeZoom via BinocularWeaponAllowed. Disruptor scope resets on other weapons and ReadFromSnapshot discards stale outgoing binoculars. RunSaberThrow requires a ready saber. This is upstream mutual exclusion on ordinary inputs, not an explicit throw veto or network interruption test. [Prior evidence](../../tools/jkx/jk2mp_crosswalk.txt)

### Review saber-clash

- **JK2MP** · Match retail visibility and timing · partial · `src/game/jkx/weapon/SaberPresentation.cpp:BladeClashEffect` · `saber.clash.mp.1`. The client instance event starts a real-time flash. DrawBladeClash checks depth and a solid trace and draws for 100 ms of the offset 150 ms envelope. Same-frame event coalescing and occlusion still need a matched trace. [Prior evidence](jkx-mp-sourcemap.md#clash-effect-qualification)

### Review saber-strong-leap

- **JK2SP** · Match damage against a moving target · partial. PowerLevelForSaberAnim gives BOTH_FORCELEAP2_T__B_ power 3 throughout the committed special (9fd2a07ac), without the flip's 300 ms exclusions. Raven and OpenJK PM_PowerLevelForSaberAnim agree. SubmitBlade (acb7e7b9b) samples continuous poses every 50 ms, then ResolveContacts sweeps the arc against posed bodies. JKX requires consecutive submissions and bounded hilt travel. First damage on a crossing victim remains unmeasured. [Prior evidence](#forward-leap-selection-across-titles)
- **JK3SP** · Match damage against a moving target · partial. SaberPowerJK3 gives the strong overhead power 3 from 550 ms elapsed with at least 400 ms remaining. Raven and OpenJK PM_PowerLevelForSaberAnim agree. SubmitBlade (acb7e7b9b) samples continuous poses every 50 ms, then ResolveContacts sweeps the arc against posed bodies. JKX requires consecutive submissions and bounded hilt travel. First damage on a crossing victim remains unmeasured. [Prior evidence](#forward-leap-selection-across-titles)
- **JK2MP** · Match damage against a moving target · partial. Strong attacks sample 100, and SaberBodyDamage adds 40 to the unblockable leap before any no-offense multiplier. SubmitBlade routes to SaberTraceDamage and PrepareDuelDamage (4a15a0b33) behind the strict attack wound deadline. Raven 85f5846 CheckSaberDamage retries shortened current rays after a miss. JKX sweeps between poses instead, so first contact on a crossing victim may differ. [Prior evidence](#forward-leap-selection-across-titles)
- **JK3MP** · Match damage against a moving target · partial. The single strong leap uses the 180-point peak at 65% elapsed plus 5, based on the controller deadline rather than a separate scaled torso timer. SubmitBlade calls SaberTraceDamageJK3MP (c8145321c). Raven and OpenJK default to G_SPSaberDamageTraceLerped, starting a moving sweep at the hilt. TraceSaberDamage tests the current blade first and skips the sweep on contact or damage <=5. Crossing hits can differ. [Prior evidence](#forward-leap-selection-across-titles)

### Review saber-hilt-break

- **JK3SP** · Replace a damaged saber hilt on qualifying surface hits · missing. The broken guard and disarm branches release equipment but do not evaluate WP_BreakSaber NPC hilt surface hits and substitute broken saber definitions. [Prior evidence](#scope-saber-hilt-break)

### Review saber-hilt-reload

- **JK3SP** · partial. `saber.hilt-reload.sp.boundary`. RestoreEquipped validates the weapon slot, restores the controller and later BindRestoredModels reinitializes presentation. EquippedSaber uses the saved primary or secondary name. CopySaberState returns immediately on self-copy. Neither that copy nor rebinding unions stylesLearned and singleBladeStyle as G_ReloadSaberData does. [Prior evidence](#scope-saber-hilt-reload)

### Review saber-missile-deflection

- **JK2MP, JK3MP** · Redirect a deflected missile and transfer ownership where legal · partial · `src/game/jkx/weapon/WeaponSaber.cpp:jkxWeaponSaber::DeflectBolt` · `saber.missile-deflection.mp.review1`. SubmitBlade links a server guard clip. TrySaberGuard excludes MP but DeflectBolt accepts guard-volume contacts and RedirectSaberBolt saves the original shooter and transfers ownership. Non-splash bolt filtering and Outcast reflection draws differ from MP G_DeflectMissile aim and exclusions. [Prior evidence](#scope-saber-missile-deflection)

### Review saber-mp-toggle

- **JK2MP** · Admit or reject a multiplayer saber toggle · partial · `src/game/jkx/weapon/WeaponSaber.cpp:jkxWeaponSaber::ToggleSaber` · `saber.mp-toggle.mp.review1`. The MP slot impulse acknowledges selection and ToggleSaber suppresses non-held changes. It does not duplicate every Cmd_ToggleSaber_f hand extension and duel restriction. [Prior evidence](#scope-saber-mp-toggle)
- **JK3MP** · Admit or reject a multiplayer saber toggle · partial · `src/game/jkx/weapon/WeaponSaber.cpp:jkxWeaponSaber::ToggleSaber` · `saber.mp-toggle.mp.review1`. The MP slot impulse reaches ToggleSaber. It consumes an in-flight request without the Academy saberKnockDown and lacks the forceGripCripple reactivation check. [Prior evidence](#scope-saber-mp-toggle)

### Review saber-profile-parse

- **JK3SP** · Resolve a named saber profile and its defaults · partial · `src/tools/q3converter/Q3Sabers.inl:SaberCatalog` · `saber.profile-parse.sp.review1`. SaberCatalog reads named .sab blocks, rejects duplicate names and emits hilt declarations. SaberDefinition and ValidHilt resolve them at equip. Generic property retention cannot establish all WP_SaberParseParms defaults and overrides. [Prior evidence](#scope-saber-profile-parse)
- **JK3MP** · Resolve a named saber profile and its defaults · partial · `src/tools/q3converter/Q3Sabers.inl:SaberCatalog` · `saber.profile-parse.mp.review2`. SaberCatalog reads named .sab blocks, rejects duplicate names and emits hilt declarations. SaberDefinition and ValidHilt resolve them at equip. Generic property retention cannot establish all WP_SaberParseParms defaults and overrides. [Prior evidence](#scope-saber-profile-parse)

### Review saber-attack-motion

- **JK3SP** · Constrain movement during Academy staff, dual and kata windows · partial · `src/game/jkx/jk3sp/weapon/Saber.inl:jkxWeaponSaber::AdjustAttackJK3`. Campaign input filtering calls AdjustAttackJK3 only on JK3SP. Matching special torso motion clamps commands and sets a timed jump. Coverage of the complete G_CheckClampUcmd move windows remains incomplete. Bound through `saber.attack-motion.sp.inline`. [Prior evidence](#reverse-saber-attack-motion)
  - JK3SP · direct · different. Campaign input reaches AdjustAttackJK3 for eligible held sabers and defers paired or locked control. G_CheckClampUcmd covers additional windows. OpenJK changes the impossible Raven grapple lower bound from 10500 to 1050 ms under an upper bound of 1150 ms. That fix is outside this mapped attack subset.
  - `G_CheckClampUcmd → AdjustAttackJK3`
- **JK3MP** · Constrain movement during Academy staff, dual and kata windows · missing. The AdjustAttackJK3 caller excludes multiplayer. Replaying a launch does not apply the PM_MoveForKata staff and dual command clamps. [Prior evidence](#reverse-saber-attack-motion)

### Review saber-flight-gesture

- **JK2SP, JK3SP** · Arbitrate the saber guidance pose against active torso actions · partial · `src/game/jkx/weapon/WeaponSaber.cpp:jkxWeaponSaber::UpdateGuidingPose` · `saber.flight-gesture.sp.review1`. Weapon Think calls UpdateGuidingPose during flight, after PresentNetworkFlight on MP. It preserves Force gestures and paired or broken parries and releases a settled hilt. The complete PM_WeaponLightsaber torso priority set remains unverified. [Prior evidence](#reverse-saber-flight-gesture)
- **JK2MP, JK3MP** · Arbitrate the saber guidance pose against active torso actions · partial · `src/game/jkx/weapon/WeaponSaber.cpp:jkxWeaponSaber::UpdateGuidingPose` · `saber.flight-gesture.mp.review2`. Weapon Think calls UpdateGuidingPose during flight, after PresentNetworkFlight on MP. It preserves Force gestures and paired or broken parries and releases a settled hilt. The complete PM_WeaponLightsaber torso priority set remains unverified. [Prior evidence](#reverse-saber-flight-gesture)

### Review saber-hilt-swat

- **JK2SP, JK3SP** · Let eligible campaign defenders slap a thrown hilt away · partial · `src/game/jkx/ai/Jedi.cpp:jkxJedi::DeflectThrownHilt` · `saber.hilt-swat.sp.review1`. RunThrownSaber and UpdateThrownSaber call DeflectThrownHilt for live Luke, Tavion, Desann and shielded Galak. The shared allowlist does not establish all separate trace, impact and returning hilt exceptions. [Prior evidence](#reverse-saber-hilt-swat)

### Review saber-kata

- **JK3SP** · Choose a grounded kata instead of a saber throw · partial · `src/game/jkx/jk3sp/weapon/Saber.inl:SpecialAttackJK3` · `saber.kata.sp.review1`. SelectSpecial uses SpecialAttackJK3, TryingKataAttackJK3 and CanDoKataJK3 to choose a grounded style kata on paired attack input. Full throw precedence and hilt-specific exclusions remain unestablished. [Prior evidence](#reverse-saber-kata)
- **JK3MP** · Choose a grounded kata instead of a saber throw · missing. SelectSpecial exits through multiplayer selection before the campaign kata branch. RunSaberThrow does not replace the launch with PM_CanDoKata on grounded paired input. [Prior evidence](#reverse-saber-kata)

### Review saber-lock-loss-voice

- **JK2SP, JK3SP** · Allow a defeated NPC to speak a pushed line on lock loss · implemented · `src/game/jkx/weapon/SaberMoveController.cpp:PlayLockLossVoice` · `saber.lock-loss-voice.sp.review1`. UpdateSaberLock selects pain or pushed 1 through 3 before resolving the finisher. PlayLockLossVoice admits a Jedi loser to PlayLockPushedVoice, which checks speech and health and sets the 500 ms debounce. This matches the PM_SaberLockBreak pushed-line opportunity. [Prior evidence](#reverse-saber-lock-loss-voice)

### Review saber-mp-loadout

- **JK3MP** · Validate multiplayer hilt pairs and team colors at spawn · partial · `src/game/jkx/jk3mp/SaberLoadout.inl:SpawnSabersJK3MP` · `saber.mp-loadout.mp.review1`. SpawnToPoint calls SpawnSabersJK3MP. PlayerHilt filters notInMP and two-handed offhands, and team play overrides both colors. The fixed indexed list and fallback do not cover unrestricted userinfo changes. [Prior evidence](#reverse-saber-mp-loadout)

### Review saber-style-persistence

- **JK2SP** · Restore the selected saber style after a level change · partial · `src/game/jkx/weapon/WeaponSaber.cpp:jkxWeaponSaber::RestorePlayerStyle` · `saber.style-persistence.sp.review1`. Player persistence calls StorePlayerStyle and RestorePlayerStyle for saberAnimLevel. Restoration writes the archived Outcast style without proving the retail offense and learned-style fallback. [Prior evidence](#reverse-saber-style-persistence)
- **JK3SP** · Restore the selected saber style after a level change · partial · `src/game/jkx/weapon/WeaponSaber.cpp:jkxWeaponSaber::RestorePlayerStyle` · `saber.style-persistence.sp.review1`. Player persistence uses CopySaberState on Academy store and restore, retaining the selected equipment state. The learned-style fallback for changed profiles remains unverified. [Prior evidence](#reverse-saber-style-persistence)
- **JK2MP** · Restore the selected saber style after a level change · missing. SpawnToPoint resets predicted.style to the default. Only Academy consumes the previous level. No Outcast G_WriteClientSessionData saber-style round trip was found. [Prior evidence](#reverse-saber-style-persistence)
- **JK3MP** · Restore the selected saber style after a level change · missing. SpawnToPoint passes the previous live style to SpawnSabersJK3MP for respawn. A new map loses predicted.life and no matching session transfer of the selected style was found. [Prior evidence](#reverse-saber-style-persistence)

### Spawn style ownership

P0, 2026-12-19. The [single-style clamp](../../src/game/jkx/mp/SaberStyle.h "SpawnSaberStyle") takes a preference and offense ceiling. The rename preserves Academy's fast fallback for invalid preferences and separate dual and staff branches at the caller. Release compilation passed. The native fixture checks invalid, normal and capped inputs at the P0 batch boundary.

### Retained multiplayer seats

Raven G_WriteClientSessionData and G_ReadSessionData carry the admitted saber level within the same game type. Earlier JKX commits 038caef1a and 44bce91d9 covered respawn on an existing player. On map travel Q4 replaces that player. [SetSaberSession](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::SetSaberSession") samples the previous human before removal, clears on disconnect and passes the level once to [SpawnToPoint](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::SpawnToPoint"). Server run, variant and rules must still match. No queue, pointer, wire field or campaign save carries over. Check both server and owning clients with the style travel fixture.

Release DLL 777631AA6ABA0E2A57519D78620006FFD570F1001771D117829F8A1A641DFB89 passed two-client nextMap travel in both games. Pit MP to FFA Raven retained levels 3 and 2. Academy contact to FFA2 retained levels 2 and 3. Server and owners agreed with empty queues, both bodies and voices rebound. Earlier premature reads saw the temporary Kyle shell because arming the arrival config executed it on the departure map. The fixture now waits for an active client report after the destination header.

Outcast WP_InitForcePowers falls back to fast on a fresh human session. The full-arsenal test arena retains its explicit medium baseline. Both MP releases call WP_SaberPositionUpdate on corpses before G_RunClient. A queued choice can therefore become the committed stance when the attack ends in death. The server and local owner apply this before the dead movement return. Follow views and intermissions skip it. The combat policy fixture separates death, ordinary completion, mode changes and offense caps.

### Campaign stance handoff

Raven SV_Player_EndOfLevelSave passes the committed selection. [StorePlayerStyle](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::StorePlayerStyle") reads the equipped move style on travel only. [RestorePlayerStyle](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::RestorePlayerStyle") retains Outcast's nonzero preference without applying the MP offense cap. An unset Outcast style means medium. Academy checks fast then strong before falling back to medium, carries late learned bits, and reconstructs dual or staff from the hilts and blade masks. The shipped five staff profiles teach staff. Savegame restoration on the same actor dictionary is separate from travel.

[CycleSaberStyleJK2](../../src/game/jkx/weapon/SaberSweep.h "CycleSaberStyleJK2") implements the Outcast pending preference increments in g_svcmds.cpp. The equipped weapon admits the preference after start, transition, strike or special playback. Native checks cover all four offense ranks. Rank one teaches medium first, regardless of its numeric index.

Release 58EE8451712201883DE84C4CAB22CE407EA6B21F352C3CD426EF5EF965AD85E6 passed both native exit fixtures. Pit retained level 3, saber off and throw rank 1, struck with BOTH_A3, and completed both throw and catch sequences. Yavin1b kept single_2 at level 3 with mask 142 after switching away from staff and gaining two styles. The next cycle selected fast. These checks cover active campaign travel separately from pending input and full-save restoration.

### Held blade discontinuities

Raven 85f5846 wp_saber.cpp 489 and w_saber.c 2312 and d71d53e wp_saber.cpp 872 and w_saber.c 8398 maintain old endpoints per blade. OpenJK retains that separation. JKX already invalidates ordinary teleports and primary model replacement. Delayed exit, a new actor model with identical joint indices, and changed secondary definitions with identical model paths can otherwise sweep from the old attachment.

InvalidateHeldPose unlinks only affected held guards, marking those frames and times invalid. The primary replay clock resets on a primary change or teleport. ReadReplayBlade waits for the admitted primary socket. A simple recolor leaves history alone. Thrown samples have no held frame and use a separate time. These resets preserve wounds, active moves and lock state. Simultaneous damage attribution belongs to the contact resolver.

The native fixture exercises indices 0, 7, 8 and 15, one-hilt changes, flight and recolor. No live teleport result is inferred.

### Blade-history regression evidence

At 04A77A30999D Yavin1b retained its world weapon across both body changes. In FFA2 the server, switching owner and observer retained the six active blends and clock on the model swap. The dual jump spent 25 energy and launched twice with matching 374.96 apex heights on the authority and player. Together with a135a7825 and the native index fixture this covers held-history reset ownership. None of the live samples measured independent delayed teleport contact or simultaneous damage.

### Galak contact fixture alignment

The old mixed and grazing launches missed the antenna on 5EFBEBBFD651. A prior pre-conversion log showed the same failure. The first mixed ray ended at local X −3.09 outside the antenna span from −11.00 to −4.82. The posed joint trace reproduced the arm and torso intersections. Only the two fixture platform offsets changed. On the repeat the mixed sweep hit the antenna before armor at 6160 and 6224 ms, reducing health from 926 to 925. Grazing hit only the antenna at 6160 and reduced health from 969 to 968. Both retained the down shield. Rear throw, stance, shield damage and recharge assertions passed unchanged.

### W8 saber precipitation

Raven 85f5846 WP_SaberDamageTrace in Outcast rolls length against 500 outdoors in rain. Academy d71d53e and OpenJK use mean precipitation gravity and WP_SabersDamageTrace suppresses extra effects on secondary broad, sai and claw blades. SubmitBlade calls SaberRainFizz only on a due SP sweep with a prior pose, after player or Jedi liquid handling. Use the actual clipped blade segment and the upward G_PlayEffect orientation. Mixed actors retain their equipment filter. MP has no corresponding roll. Check rain, snow, interior and one-unit blade cases with effects bound during W9.

### W8 Academy arena maglock contact

Academy d71d53e codemp/game/w_saber.c:3887, 4187 and 5595–5649 distinguish held and thrown blades. OpenJK 260c59c2 retains the distinction at 4152, 4533 and 5989–6045. [ArenaMaglock](../../src/game/jkx/weapon/SaberMoveController.cpp "ArenaMaglock") preserves held contact after depletion. The arena path applies ray damage and limb impairment before the wound deadline. Campaign face tests stay separate.

The original ThrownSaberLockJK3 pass checked locks after player candidates. S8 folds that receiver into [CheckThrownSaberDamage](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::CheckThrownSaberDamage") in entity order with radius, PVS and sight checks. A successful throw requests return, deals five points on the server and sets a 500 ms wound deadline. The lock snapshot keeps prediction independent of the receiver. Check repeated held hits and rejection of a second throw after depletion in W9. Projectile shield reflection belongs to weapon response.

### W8 Outcast fragment baseline

Joining peers restore a severed hand without replaying the blade clash. Live hand cuts retain their effect. See [scope and outstanding checks](jkx-world-source-inventory.md#w8-outcast-fragment-baseline).

### W8 Campaign hilt ownership

[PickupSaber](../../src/game/jkx/weapon/WeaponSaber.cpp "PickupSaber") uses the receiving SP player’s equipment. Outcast retains its ordinary weapon grant. Academy uses PickupHiltJK3 on a first grant or explicit saberType. InitSabers can reread player configuration on request. A named secondary retains the unchanged primary blade mask and colors. A changed definition still invalidates its held pose through BindSabersJK3. Academy multiplayer continues to supply the complete pair from its own loadout.

Raven d71d53e Pickup_Saber has no separate first-hilt override. The policy fixture records the second-slot case and both two-handed conditions. OpenJK 260c59c2 later adds first-hilt placement, busy checks and dropped-hilt swaps. These additions are outside the pinned behavior. Check [pickup evidence](jkx-world-source-inventory.md#w8-campaign-saber-pickups) separately from runtime contact and pose verification.

### A3 held missile dispatch

[BlockMissileMP](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::BlockMissileMP") distinguishes a body hit from a blade clip. Both arena titles use [MissileDefenseMP](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::MissileDefenseMP") and keep separate quadrant rules for busy Academy defenders. [DeflectBolt](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::DeflectBolt") remains the SP player path. This supersedes shared four-way ownership in the earlier held guard entries. It does not resolve a remote thrown saber crossing a missile. See [A3 contact checks](jkx-weapon-source-inventory.md#a3-bolt-contact-and-feedback).

### A4 direct-fire integration

MP disruptor interception reuses missile parry selection at defense rank three and stops the shot. Compare it with a reflectable bolt at the same guard angle. See [A4 weapon evidence](jkx-weapon-source-inventory.md#a4-direct-fire-and-penetration). Live verification remains scheduled for A9.

### F3 forced saber loss

[Campaign throws](jkx-force-source-inventory.md#f3-actor-throws) request a real loose hilt before applying recovery. Academy allows the living disarm path and retains launch restrictions. The staged Jaden definitions expose BOTH_LOSE_SABER across all six families. This establishes clip availability only. Playback and return are pending F9.

### F5 Grip and saber ownership

Academy MP blocks ignition during the lingering Grip cripple even when the input arrives separately from the forced holster. Once a held blade and hand are available, the server applies the 400 ms delay on successful shutdown. Academy SP deactivates the grabbed victim's blade through the campaign owner. Verify re-ignition after release and during weapon changes at F9. A thrown blade still needs the MP knockdown path.

### F8 casting interruption

The casting owner resets the equipped player saber or Jedi held controller when Raven requests LS_READY. Protect preserves the move. Arena get-up Push keeps the legs in recovery. Recheck switching during a swing and cinematic takeover in F9. See [F8](jkx-force-source-inventory.md#f8-presentation).

### F9 Lightning defense

Academy tests actual hilt availability and special move ownership before parry. Delay and damage reduction are separate decisions. See [F9](jkx-force-source-inventory.md#f9-persistence-and-defense).

### A2 roll-stab contact

The Academy arena roll-stab uses the existing held move. It has a 400 ms attack power window and a five-point minimum on the special damage ramp. The existing ramp retains its two-point default for other attacks. ARevisitRollTest checks trigger costs, style damage, deadlines and snapshot admissibility. [Live roll and replay evidence](jkx-weapon-source-inventory.md#a2-roll-stab) covers the request only.

### W8 NPC pickup integration

The [NPC grant checks](jkx-world-source-inventory.md#w8-npc-saber-grants) exercised the shared hilt builder, Academy color selection and preserved offhand blade index on reload. Blade index 8 uses the second tint when present. The default remains the primary tint. No multiplayer loadout or snapshot fields changed.

### Private duel boundaries

The held-blade pass checks mutual private opponents before admitting a lock in FFA. Tournament eligibility, the server lock switch and both SP paths retain their existing decisions. Contact replay and thrown blades also skip unrelated duelists. See [pair authority](jkx-modes-source-inventory.md#private-duel-authority).

### Saber campaign intake

At `9526dbfbc`, each row assigns **all** partial and missing outcomes of the listed `saber.` IDs to one [milestone](roadmap/jkx.md#saber-configuration-and-combat). Counts are outcomes per variant. Already implemented decisions stay in their row for regression checks. The maintainer’s local archive retains the original keys at `9526dbfbc:tools/jkx/sourcemap/saber.json`. Use the [register workflow](jkx-sourcemap-qualification.md#register-checkout-and-publication) for current keys. This baseline stays fixed through S9.

| Stage | JK2SP | JK2MP | JK3SP | JK3MP | Responsibility suffixes |
|---|---:|---:|---:|---:|---|
| S0 | 1 | 1 | 5 | 4 | `campaign-hilt-selection`, `configuration-command`, `hilt-reload`, `mp-loadout`, `profile-equipment`, `profile-parse` |
| S1 | 1 | 2 | 7 | 6 | `activation`, `active-hilt`, `blade-history`, `blade-length`, `cinematic-control`, `liquid`, `mp-toggle`, `profile-blades`, `profile-toggle` |
| S2 | 1 | 3 | 5 | 6 | `profile-poses`, `profile-restrictions`, `profile-style`, `ready-pose`, `stance`, `style-cycle`, `style-persistence` |
| S3 | 3 | 8 | 6 | 13 | `attack-motion`, `attack-window`, `chain-limit`, `chain-link`, `direction`, `input`, `move-data-fix`, `phase`, `playback`, `profile-chain`, `profile-speed`, `start-transition`, `transition` |
| S4 | 5 | 3 | 22 | 22 | `backflip-attack`, `dual-mirror`, `flip`, `grapple`, `inverted-attack`, `kata`, `kick-contact`, `kick-selection`, `leap-override`, `lunge`, `mount`, `mp-ground-distance`, `paired-jump`, `profile-attacks`, `pull-attack`, `rear-facing`, `rear`, `roll-stab`, `special-cost`, `special-input`, `special-pose`, `stab-down`, `strong-leap` |
| S5 | 1 | 1 | 6 | 9 | `accumulate`, `contact`, `depth`, `knockdown`, `move-power`, `mp-reach`, `profile-damage`, `profile-splash`, `splash`, `transition-damage` |
| S6 | 3 | 8 | 8 | 13 | `bolt-guard`, `bounce`, `broken-knockdown`, `broken-response`, `broken-state`, `deflect`, `guard-clip`, `guard-eligibility`, `intercept`, `knockaway`, `missile-deflection`, `parry-counter`, `parry`, `profile-guard` |
| S7 | 3 | 3 | 4 | 8 | `lock-entry`, `lock-loss-voice`, `lock-pose`, `lock-pressure`, `lock-release`, `profile-lock` |
| S8 | 3 | 5 | 16 | 18 | `catch`, `dead-hilt`, `disarm-velocity`, `disarm`, `drop-command`, `flight-gesture`, `flight-guard`, `flight-hit`, `flight-reflect`, `flight-steering`, `hilt-break`, `hilt-impact`, `hilt-pickup`, `hilt-swat`, `profile-break`, `profile-throw`, `recall`, `return`, `scripted-drop`, `throw-knockdown`, `throw-target`, `throw` |
| S9 | 3 | 7 | 14 | 16 | `blade`, `clash`, `damage-fx`, `fall-sound`, `first-person`, `hum`, `menu-preview`, `profile-effects`, `profile-marks`, `profile-sounds`, `profile-trail`, `profile-visibility`, `scorch`, `swing-sound`, `trail-state`, `wall-sound` |

### S0 hilt configuration

Source review and Release compilation, 2026-12-22. Intake covers eleven outcomes. Nine have implementation evidence. Both Academy `profile-equipment` outcomes remain partial. No runtime credit is claimed.

| Responsibility | Retail decision and JKX execution | Pending regression |
|---|---|---|
| `profile-parse` | Academy release `d71d53e` and OpenJK `260c59c2` load common hilt, sound, length, radius and color defaults. Native conversion now preserves authored order, repeated restrictions and blade minima. Use the maintained eight-blade limit. Missing default sounds get stable names without renumbering authored sounds. | Run Q3 Raven text fixtures, regenerate the Academy catalog and verify 29 usable conversions from 30 entries. The absent Yoda mesh remains a negative case. |
| `campaign-hilt-selection`, `hilt-reload` | SP `G_SetSabersFromCVars` and `G_ReloadSaberData` select the Reborn fallback, apply alignment color on travel and reload saved names with chain limits, colors and masks. Teach the pinned authored style. OpenJK's direct OR of the single-blade enum can instead teach an unrelated bit. Half-staff style selection stays separate. | Run the combat policy fixture and Yavin1b saber configuration save, reload and travel checks. |
| `configuration-command` | Outcast `85f5846` validates campaign colors. Arena `ClientUserinfoChanged` supplies the viewed slot's color1 through Q4 userinfo replication, including bots. Academy campaign commands remove hilts, reject unresolved requests before mutation and translate per-blade colors. Academy MP removes incompatible offhands and accepts live recolors without igniting a dark secondary. No independent live MP caller for `WP_SaberSetColor` was found. | Reject a missing second hilt with a pair equipped. Check Outcast team and FFA remote colors, Academy recolor and late join. |
| `mp-loadout` | Academy `G_SetSaber` class restrictions precede player requests. The native Siege importer now supplies class hilts, colors and stance. Follow the shipped Duel and Power Duel live change branch. OpenJK defers changes to spawn. Keep the 14-bit pair and color payload and separate secondary bit. | Refresh Korriban declarations and check class overrides, spawn, live Duel changes, deferred FFA changes and respawn. |
| `profile-equipment` | Both Academy modes consume repeated Force restrictions by name. SP checks occupied hands and the throwable half-staff exception. MP checks both lists with the primary model drawn. The general gesture switch remains independent. | With the switch off, deny Push and allow Pull on a restricted staff, then retest with only blade one active and after holstering. |

**Wrist binding dependency.** Neither installed Academy profile set exercises `boltToWrist`. The converted Reborn hand has an off surface named `r_hand_cap_r_arm_off`, not the `*r_hand_cap_r_arm` attachment requested by `wp_saber.cpp`. The native GLM converter and S1 hilt binding owner must expose the authored cap transform before wrist attachment can be credited in either mode. Check both cap orientations against the animated forearms using a wrist-equipped profile, including a remote player's left blade. A hand socket alone cannot qualify this case.

Run deterministic checks at the S0–S2 boundary and grouped Vulkan checks at S9. Keep the existing campaign saves and arena wire layout. See [Force activation](jkx-force-source-inventory.md#s0-saber-equipment).

### S1 blade activation and travel

Source review and Release compilation. The S1 intake has sixteen open outcomes. The two Academy `profile-speed` outcomes from S3 share the equipped-hilt lookup and are reviewed here. The original `blade-history` scores are unchanged. Git history `62ee35f41`, `2e4d86aaa` and `324a971db` traces the previous travel, script restrictions and replay boundaries.

| Scope | Decision and implementation | Pending regression |
|---|---|---|
| Both campaigns | Outcast and Academy use the active Ghoul2 body path in `CG_Player` in both views. The 600/300 ms alternative does not drive these characters. Use one second for either direction. Academy keeps per-blade signed finish times in saved actor keys, reverses from current progress and fully extends a winning super break. A campaign weapon change clears immediately. | Reverse at half extension, save and reload, compare first and third person and switch away. |
| Outcast arena | `CG_AddSaberBlade` starts at one, adds 0.05 units/ms up to 40 and clears on shutdown. A following viewer sees full extension without altering the player's collision sample. | Compare owner and follower at 0, 390 and 780 ms, including a timed drop. |
| Academy arena | `BG_SI_SetLengthGradual` steps from the endpoint by one unit and then adds at least 0.2 per update. Each blade retains its debounce across reversal. JKX samples once per new simulation time. | Compare unequal radii, lengths, mid-stroke reversals and duplicate replay frames. |
| Both arenas | Outcast `85f5846` and Academy `d71d53e` check flight before hand and weapon deadlines in `Cmd_ToggleSaber_f`. Academy guards reactivation during Grip and drops a live thrown saber on toggle. The server owns the detached hilt. Attack retrieval requires more than three seconds, automatic retrieval more than 23. The existing active bit, flight rank and entity replication carry the transition. | Verify rejection, 400 ms shutdown delay, both deadline edges, pause, disconnect, death and remote prediction. Inspect placement against a solid corner. The later OpenJK extra escape trace is outside the pinned rule. |
| Academy equipment | Campaign `g_svcmds.cpp` repairs a dark primary and cycles eligible blades with one cue. Arena cycles paired groups. OpenJK `260c59c2` adds manual shutdown restrictions per group and campaign-only `onInWater`. Resolve the flag on the actual hilt at the zero-based secondary boundary. Explicit blade debugging stays independent. | Exercise mixed groups in both modes and immerse two differently flagged hilts in SP. Shipped definitions do not cover every flag. |
| Academy movement | Active offhand determines ready style. Both equipped definitions constrain movement even with a dark offhand. Maintained OpenJK speed scales multiply for both hilts. MP applies movement scale after roll during replay. The controller applies animation scales in the retail attack-through-roll-stab range, with SP cheat override. | Compare dark offhand, script flags, roll, replay and normal versus special attack timing. See [player checks](jkx-player-source-inventory.md#s1-equipped-saber-movement). |
| Academy cinematic combat | `G_InCinematicSaberAnim` in `wp_saber.cpp` requires cinematic behavior and CIN 16 or 17. Preserve guard contact and trails, suppress ordinary shove, lock and parry decisions and constrain damage to nonlethal 0.1. | Use an armed cinematic pair and an ordinary control. The Yavin script disarms the pair and cannot qualify contact. |

The S0 wrist dependency remains open. Native `ReadJK2SaberTag` needs a rigid animated tag. The converted arm-cap surface alone provides no verified socket. Check the two forearm transforms with a wrist profile. For S8 check secondary thrown geometry independently. For S9 check corpse visibility after native weapon cleanup and death during extension.

The Release DLL and policy fixture linked. Deterministic activation, length and profile fixtures run at the S2 boundary. Grouped Vulkan gameplay checks remain pending at S9. No save layout or network payload changes.

### S2 stance and style restrictions

Source reconciliation for fifteen previously open outcomes, one JK2SP, three JK2MP, five JK3SP and six JK3MP. The four existing style persistence outcomes keep their original evidence. The checks below supersede the corresponding earlier partial findings for selection and vetoes. They do not establish attack execution or gameplay verification.

| Responsibility | Release, OpenJK and JKX decision | Qualification still required |
|---|---|---|
| `stance`, `ready-pose` | `PM_SetSaberMove`, `PM_Footsteps` and arena `PM_GetSaberStance` feed the existing player animation channels. Preserve gait and action priority. Outcast MP has fast torso fallback and standing medium legs. Academy uses fast for Tavion, medium for Desann, and dedicated dual and staff stances. A removed, downed or extinguished saber cannot request the active ready pose. Only the matching SP guide pose pulls stationary legs. An attacking Academy offhand retains its channel during flight. | Pit, Yavin1b, FFA Raven and FFA2. Compare stationary, walking, holstering, airborne, return from flight and disarm on owner and follower. |
| `profile-poses` | Academy release `d71d53e` lacks the eight maintained override fields. OpenJK `260c59c2` accepts ready, draw, putaway and five gesture clips. Native conversion retains names. The equipped animator validates primary then secondary before normal fallback. Custom taunt and gloat skip default style-based blade changes. Bow, meditation and flourish retain their own blade changes. Scripted AI idle selection is separate. | Stock profiles supply no custom clips. Use an override fixture with a missing primary clip and a valid secondary, including controlled Jedi and a remote player's gesture. |
| `profile-style`, SP `style-cycle` | Release `g_svcmds.cpp` 809–844 and `wp_saberLoad.cpp` 706–724 retain learned styles when equipment changes. `bg_pmove.cpp` 11902–11960 selects fast for an extinguished offhand and honors a single staff blade before applying the full hilt restriction. OpenJK adds ordered grant and veto masks. Exclusive saberStyle resets both. Keep the S0 release convention for style bits. Never OR a raw ordinal into knowledge. Voluntary requests defer during committed attacks, equipment corrections take priority. | Cycle dual to fast, test half-staff, save, reload, then travel with a single saber. Check strong → learned staff → fast in the campaign fixture. |
| Arena `style-cycle` | Outcast `85f5846` limits the style when temporary offense expires. Preserve `903454fab` death queue and `3e878042c` session ownership. Academy `g_cmds.c` 2585–2748, `g_active.c` 1932–1999 and `g_client.c` 3035–3056 separate immediate dual and queued staff changes. A returning single clamps to 1–3 before offense. Apply maintained active-hilt vetoes and paired Tavion exception. Siege class masks belong to the server. Clients wait for its existing snapshot rather than predicting an unavailable mask. | Check busy and lethal cycles, Enlightenment expiry, paired activation, respawn and Siege class limits. The wire layout is unchanged. |
| `profile-restrictions` | Both Academy loaders retain twelve flags. Check both hilts for jumps, wall moves and rolls. The controller rejects prohibited kicks, roll stabs, downward stabs, aerials and mirror attacks before playback. OpenJK SP `bg_panimate.cpp` also consumes rear and pull prohibitions. MP only parses those two. MP `bg_saber.c` 2242–2355 spends power and pushes sideways before testing the aerial veto. Keep the incoming vertical speed and omit the jump cue in that branch. Staff butterflies bypass the veto. | Test restricted movement and special requests separately from S3–S5 move generation. Replay the blocked aerial on both peers, checking power and vertical speed. |

S0–S2 boundary. Release client, dedicated server, game DLL and affected native targets compiled with LLVM 23.1.7. Fresh resolver diagnostics returned no errors for eight translation units. Combat policy, Raven text and saber sweep fixtures exited successfully. Linked game SHA-256 `260098679231EDAC45DE092B8354FFCACF2D920EE2CB1080DFD11BA64802B1F3`. Staging, catalog regeneration and grouped Vulkan gameplay checks remain pending at S9. No runtime score changes.

### S3 directional attacks and chains

Source review and Release compilation cover 28 outstanding S3 outcomes across eleven responsibilities. The two Academy hilt-speed outcomes were addressed in S1. Existing implementation scores for basic input and stance are retained. The register distinguishes implemented decisions from gameplay evidence.

| Decision | Reference and runtime owner | Qualification |
|---|---|---|
| Input, direction and chain-link | Outcast SP `bg_pmove.cpp` 7274–7437, Academy SP 12520–12725 and both `bg_panimate.cpp` selectors. [AdvanceSaberAttack](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::AdvanceSaberAttack") preserves committed cuts and follows authored neutral routes. Outcast answers parries from the end quadrant. Academy can choose by movement or aim. Academy uses offense for NPC choices, and checks crouched or low targets at short range. History `3aa4617aa` and `647aedd5c` established counting and return continuation. | Hold, release or change direction during each of seven starts. Check recoil, an interrupted windup, return-to-cut transitions and NPC selection with a downed target. |
| Arena phase and chain-limit | Raven `85f5846` CODE-mp/game/bg_saber.c 351–429, 529–551, 1510–1624 and `d71d53e` codemp/game/bg_saber.c 427–580, 747–837, 3530–3668. [SaberSuccessorMP](../../src/game/jkx/mp/SaberChain.h "SaberSuccessorMP") commits starts and transitions even after release. Both exclude the bottom deflection from bounce. High-parry replies differ. Outcast checks the count before movement. Academy checks the chosen cut, then rechecks repeated cuts. Local synchronized draws use the upper-exclusive Q_random range without mutating command time. Both cap the count at 16. | Compare neutral seeds and directional replays, held and released reactions, bottom deflection, knockaway, broken guard and mounted continuation. |
| Profile chain and momentum | Both Academy loaders bind the primary hilt's `maxChain`. Only SP applies it after Rage recovery and active Rage. The MP field has no consumer in Raven or OpenJK's kata selector. Both campaign paths and Academy MP retain the 215-degree table entry, restrictive 180-degree reversal and separate unnamed strong gate. Outcast SP's commented character exception is inactive. | Check opposite primary and offhand limits under normal play and Rage. Compare against unrestricted staff and dual chains in MP. |
| Playback, start-transition and move-data-fix | [BindPose](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::BindPose") separates controller commitment from visual duration. Outcast MP starts its rate multiplier at zero, making the transition adjustment ineffective. Academy uses hilt and broken-arm scaling. Retain the original half-frame Academy torso deduction, while OpenJK `260c59c2` uses one frame. OpenJK's optional lower guard clip pair correction is selected by synchronized `g_fixSaberMoveData`. The logical move stays unchanged. | Check commitment, early replacement, concurrent leg ownership, Rage and Speed playback on both peers. Toggle the correction and compare clipped guards with their logical replies. |
| Attack motion | SP `G_CheckClampUcmd` and Academy MP `PmoveSingle` and `PM_MoveForKata` have different movement windows. Campaign rear attacks retain vertical control. [BeginMove](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::BeginMove") uses the stored move and deadlines on replay for paired locks, timed forward bursts and the staff lift and roll exit. No save or snapshot layout change. | Check command replay across expiry and rejection. S4 owns initiating special attacks, costs, clearance and channel release including the Academy backflip selector. |
| Attack window | Outcast MP `w_saber.c` 488 tests the move alone. Academy requires firing for ordinary cuts and separately recognizes specials. [SubmitBlade](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::SubmitBlade") supplies the appropriate move to the wound and timed damage paths. | Check special boundaries and idle contact. S5 owns hit accumulation. S6 must check the Academy MP swept realistic-combat override independently of the campaign setting at `SaberTraceJK3`. |

LLVM 23.1.7 linked the Release game and combat-policy target. Fresh warm resolver diagnostics found no errors in the affected translation units. New `SaberChainTest`, `SaberInputSPTest`, `SaberInputMPTest` and `SaberPlaybackTest` fixtures compile against the production table. Execution is pending at the S5 batch boundary. Grouped Vulkan gameplay and prediction checks remain pending at S9. No runtime credit added.

### S4 specials and acrobatics

The S4 intake covers 52 previously open outcomes. Selection, commitment, reactions and cancellation account for 44. Eight depend on the S5 moving-contact work below. The same selection trace resolves two S5 reach findings early. Mount ownership was already scored and receives no additional credit.

| Source decision | Current owner and differences | Pending check |
|---|---|---|
| Raven Outcast and Academy SP `bg_panimate.cpp` rear attacks, `bg_pmove.cpp` weapon selection and `g_active.cpp` angle constraints | [PlayerRearAttack](../../src/game/jkx/weapon/WeaponSaber.cpp "PlayerRearAttack") considers the current actor before the second trace. Fast stab, crouched sweep and the Academy dual branch depend on style. Backstab yaw tracks the target within the command turn limit. [SelectSpecialJK3SP](../../src/game/jkx/jk3sp/weapon/Special.inl "SelectSpecialJK3SP") owns Academy free-lane flips, staff backflip, paired launches and hilt substitutions. Outcast requires a target for its flip. | Change the rear target between windup and attack. Compare grounded and airborne victims, spin angles and clips on both titles. |
| Academy `wp_saberLoad.cpp`, `bg_saberLoad.c`, kata, roll, pull and inverted attacks | [HiltAttackJK3](../../src/game/jkx/jk3/weapon/SaberEquipment.h "HiltAttackJK3") resolves seven author fields and 59 names. Explicit LS_NONE differs from omission. Both hilts can veto the roll stab under OpenJK rules. Campaign original controls charge for katas. The alternate scheme uses `_forceFocus` with `g_saberNewControlScheme`. The pull owner retains the victim spawn ID and checks pose, range and eligibility. Q4 owns collision and animation channels. | Exercise both control schemes, depleted power, interrupted roll, target removal, hilt override and upside-down window. Refresh Academy humanoid bindings and melee sounds through the converter before play. |
| Outcast `85f5846` and Academy `d71d53e` MP `bg_saber.c` and `bg_pmove.c` | [SaberTargetMP](../../src/game/jkx/mp/SaberTarget.inl "jkxSaberMoveController::SaberTargetMP") owns the 128-unit rear trace previously attributed to TraceSaberOpponent. Academy accepts NPCs. [SelectSaberSpecialMP](../../src/game/jkx/mp/SaberSpecial.inl "jkxMultiplayerPlayer::SelectSaberSpecialMP") uses the 200-unit forward trace only for Outcast. Academy comments out both forward target tests and the mid-cut jump conversion. Its flip launches at 150 forward and 400 vertical. Paired preparation uses the 40-unit hull window. Arena command replay restores the committed launch cost and motion. | Compare 32/40-unit boundaries, empty lane, paired takeoff, rejection and correction. Count one debit for each accepted special and none on a failed transition. |
| SP `PM_CheckJump`, `G_CheckClampUcmd`, Academy `G_KickTrace`, MP `w_saber.c` and `TryGrapple` | [UpdateSpecialContactJK3](../../src/game/jkx/weapon/SpecialContact.inl "UpdateSpecialContactJK3") keeps SP and server authority separate. Outcast wall kicks preserve the solid trace. Academy SP can choose a surrounding kick. MP uses directional kicks and gates unarmed specials on `g_debugMelee`. SP retains OpenJK `9671dd72`'s reachable 1150–1050 ms second hit in place of the impossible Raven 10500 lower bound. Arena poses use a 13-byte reliable event with life and deadlines, including late join. No new snapshot fields. Death animation stays with the SDK. | Trace each hit beat, miss, interruption and victim release. Reload a campaign pair mid-animation. Check connection during an MP pair and respawn before expiry. |
| Flip damage and moving strong leaps in all four variants | S5 owner [TraceSaberDamage](../../src/game/jkx/weapon/SaberMoveController.cpp "TraceSaberDamage") must resolve moving contact ordering. The Academy campaign now retains its special torso arc after move replacement. Campaign sweep continuity, Outcast arena shortened-ray retries and Academy arena hilt-first interpolation remain separate questions. | Cross two victims between consecutive samples and compare first victim, time and damage against the title-specific contact order. Keep all eight outcomes partial. |

History reviewed includes `19ab639eb`, `732fa87cc`, `70802dd00`, `727cb4258` and `cafccc500`. The S5 batch runs the combat policy, sweep and converter fixtures. S9 owns staged Vulkan checks including camera, movement friction, remote reactions and prediction. No live verification credited here.

### S5 sweeps and damage

This pass revisits contact timing, the eight moving flip and leap checks from S4, attack strength, accumulation, broken parries and custom Academy blade groups. The earlier MP fixture description above documents the previous first-body implementation.

| Source path | Decision and implementation | Qualification still due |
|---|---|---|
| Outcast `85f5846` and Academy `d71d53e` SP `ClientEvents`, `CG_Player`, `WP_SaberDamageTrace` and `WP_SaberApplyDamage` | [TraceDueSP](../../src/game/jkx/sp/weapon/SaberTrace.inl "TraceDueSP") admits every blade under the same actor deadline, including slowed time. [SampleMovingBlade](../../src/game/jkx/weapon/SaberMoveController.cpp "SampleMovingBlade") traces the base, radial samples starting at eight units with twelve-unit steps, then the tip. Preserve the signed tip weight before the weak-hit floor. Order newly admitted bodies within each ray and retain first entry to last exit. Q4 provides posed geometry and a common frame snapshot. JKX compares old and new points directly, avoiding the later OpenJK VectorCompare2 addition typo. | Cross two moving targets during a flip and leap, vary Force Speed, check guard clipping and actual damage order. Compare simultaneous reactions against Raven's serial pose updates. |
| Academy SP `WP_BrokenParryKnockDown` | [ParryFallSP](../../src/game/jkx/sp/weapon/SaberTrace.inl "ParryFallSP") prevents a fall from replacing either super-break pose. The loser also skips outgoing cuts. | Cross a broken guard during both clips and after recovery. |
| Outcast MP `w_saber.c` 1024–1120 and Academy MP `CheckSaberDamage`, `WP_SaberDamageAdd` | [PrepareDuelDamage](../../src/game/jkx/mp/SaberTrace.inl "PrepareDuelDamage") commits direct contacts after the closest body or guard wins each ray. Outcast retries a missed attack toward the hilt. Academy swept damage merges repeated victims across blades before scaling object damage. The server owns health. Prediction checks subsequent blades until one spends a wound. The native Siege class import supplies the attack multiplier on loadout changes. | Compare both direct and swept contacts, a miss on the first hilt, repeated cuts, prone stab windows, team contacts, class changes and replay under latency. Optional Academy interpolation debug modes remain outside the default comparison. |
| Academy MP `G_PowerLevelForSaberAnim`, `CheckSaberDamage` | [AttackClashJK3MP](../../src/game/jkx/weapon/SaberMoveController.cpp "AttackClashJK3MP") compares motion, limb penalties, pose and active hilt bonuses. The attacker loses a tied strength comparison in the breaking branch. Damage ramps remain independent. | Force equal strength and unequal hilt bonuses. Follow knockaways in S6. |
| Academy hilt definitions and OpenJK `260c59c2` `wp_saberLoad`, `bg_saberLoad`, `WP_SaberRadiusDamage` | The original arena code uses hilt-level flags and scaling. OpenJK expands the secondary blade rules. [SaberTransitionJK3](../../src/game/jkx/weapon/SaberImpact.inl "SaberTransitionJK3") checks group permission. SP scales totals and MP scales individual rays. [ResolveWallImpactJK3](../../src/game/jkx/weapon/SaberMoveController.cpp "ResolveWallImpactJK3") gates splash on an eligible wall rebound. The retail profiles inspected do not exercise custom radius values. | Use custom secondary group values and compare direct hits, walls, breakables and grounded actors. Specialist NPC capture must expose a held-victim query for Rancor and Wampa in SP and monster capture in MP. Check the same victim while held and after release. SP combat also needs explosive splash death attribution in place of the current no-knockback melee damage definition. |

**Batch evidence.** LLVM 23.1.7 Release linked the client, dedicated server and unified game DLL. Fresh resolver diagnostics reported no errors in the nine changed translation units. The native saber sweep, combat policy and Raven text executables returned zero. These checks cover ordering, depth, deadlines, guard and victim selection helpers, group flags, splash falloff and Siege parsing. They do not measure rendered contacts or network reconciliation. Vulkan gameplay checks remain queued for S9.

### S6 guards and missile defense

The S0 intake counts remain historical. This review covers the 32 S6 outcomes across 14 responsibilities. Source anchors use Raven 85f5846 and d71d53e8, checked against OpenJK 260c59c2 where applicable. Execution follows the controller history through c74b8bd3fa44, 2b0927a33 and 8d3c72a52.

| Decision | Source comparison and active owner | Pending regression |
|---|---|---|
| Guard volume and interception | Outcast MP `w_saber.c` uses eight-unit extents twenty units down the blade. Academy MP `WP_SabersIntersect` extends the swept blade by 16 and compares four triangle pairs. [GuardHit](../../src/game/jkx/weapon/SaberMoveController.cpp "GuardHit") uses a native oriented volume for the alternate direct trace. SP retains the skill and separation check. [GuardLinked](../../src/game/jkx/weapon/SaberMoveController.cpp "GuardLinked") evaluates knockdown and Academy blade-group exceptions before linking the Q4 clip. | Compare stationary, separating and crossing blades, an occluded body, knockdown and a secondary group with alwaysBlock2. |
| Campaign contact | Outcast `wp_saber.cpp` 3039–3102 excludes Tavion from the ordinary knockaway roll. Academy 4477–4702 incorporates actual hilt bonuses, secondary groups, defense and weapon loss. [ResolveGuardSP](../../src/game/jkx/sp/weapon/SaberGuard.inl "ResolveGuardSP") selects the two reactions independently. The SP clear gate releases an expired block before a counter. | Check missing clips on just one actor, offhand disarm, passive guard, shocks and the first legal counter frame. |
| Arena contact | Outcast `WP_SaberCanBlock` includes the attack-strength roll. Academy leaves that check commented out and adjusts the facing arc. [GuardClashJK3MP](../../src/game/jkx/jk3mp/SaberGuard.inl "GuardClashJK3MP") selects deflection, knockaway or break from both poses. Check the original quadrants before mirroring. The clash can roll a high break while PM preserves an existing pose. H1 is broken in both arenas, V1 additionally in Academy. [BrokenDisarmJK3MP](../../src/game/jkx/jk3mp/SaberGuard.inl "BrokenDisarmJK3MP") checks recent movement, power and bonus. The second active hilt follows OpenJK's corrected bonus handling. | Check 500 ms deflection expiry, stale swing rejection, Rank 3 defense, released and held bounce, dropped hilt and authoritative replay. |
| Missile approach | SP `WP_SaberStartMissileBlockCheck` and Academy MP separate anticipation from impact. Check closing direction and clearance before choosing the pose. Academy SP Use can request [DodgeMissileJK3](../../src/game/jkx/jk3sp/weapon/MissileDodge.inl "idPlayer::DodgeMissileJK3") using a native posed trace, Grip interruption and a 500 ms Speed duration. Normal ForceSpeed activation and cancellation retain their deadlines. Academy MP checks the authored `blocking` key before [IncomingMissileJK3MP](../../src/game/jkx/jk3mp/SaberMissile.inl "IncomingMissileJK3MP"). | Test receding and obstructed shots, primary blocking disabled, thrown saber, busy hands, missed posed trace, and the Speed hold extension. |
| Missile contact | Eye-relative cutoffs are −5/−22 in SP and 0/−20 in MP. [MissileDefenseMP](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::MissileDefenseMP") separates a physical blade collision from body defense. Reflection of one's own shot boosts speed by half. Deflection retains its speed. The projectile retains native Q4 collision and changes owner on redirect. | Compare own shots, third-party hits, depleted defense, incoming rear shots and repeated contact after redirect on server and client. |

**Evidence.** LLVM 23.1.7 Release linked the unified module, combat policy and saber sweep targets. Fresh diagnostics reported no errors in the seven changed translation units. No save or snapshot fields were added. The five guard and missile fixture includes await execution at the next batch boundary. S9 owns Vulkan SP and loopback qualification. The alternate Academy swept damage override identified at S4 is a damage-rate check, separate from guard acceptance.

### S7 locks and finishing reactions

Source review extends the contact and release paths from `bd5b569d1`, `df2c68326` and S6. The four references are Outcast `85f5846` and Academy `d71d53e8` SP and MP, with OpenJK `260c59c2` checked separately. Q4 owns collision, animation playback, damage execution and snapshot transport. JKX decides whether a contest starts, who advances and how both actors leave it.

| Decision | Source comparison and active owner | Pending regression |
|---|---|---|
| Entry and alignment | SP `wp_saber.cpp` and MP `w_saber.c` feed [BeginSaberLock](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::BeginSaberLock"). Outcast SP copies the attacker frame, Academy SP rounds opposite sides separately. SP scale offsets use the authored duelist dimensions. Both arenas face in yaw and reverse horizontal circles. Academy checks active hilts, distinct body and clash rolls, private opponents and Power Duel exclusion. | Compare scale overrides, clearance failure, secondary lockability, facing and top versus side starts. |
| Pressure | [Pressure](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::Pressure") separates SP strength from arena taps. Academy SP uses Raven’s rounded half strength in bg_pmove.cpp 10355–10403. OpenJK uses full strength. Outcast MP spends three taps. Academy MP banks style, Rage, recovery, hilt bonuses and server variation and consumes one hit per tick. Both MP powers add two hits per Push rank. | Test held versus rising attack, crossed taps, Rage recovery and a corrected predicted advance. Save during a campaign contest. |
| Paired pose | [ReadLock](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ReadLock") restores the frame before client replay. Academy arena reuses the otherwise inactive chain byte for orientation or an extended release under marker 7. Both peers need the updated build. The four-bit display reserve saturates at 15 while the authority retains the full bank. Outcast wire fields and SP save layout stay intact. | Compare both clients through lost snapshots, high bank, opponent removal, spectator transfer and interrupted release. |
| Outcome | [UpdateSaberLock](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::UpdateSaberLock") handles both partners before any terminal damage. Academy SP uses Raven’s boss exception without OpenJK’s later victory-strength roll. Academy MP bg_saber.c 1226 tests positive strength plus remaining hits. OpenJK 1187 compares against a random two to four. Outcast MP restores timed fall attribution. | Compare interrupted, tied and winning contests, paired loser hold, fall credit and disarm. Check the low-health roll once on the server and right-hand loss only with dismemberment enabled. |
| Winning blow | Only the winning special can submit its active strike during release. The common blade pass uses the clip window and hilt and the MP wound replay keeps the super-break classification. This also supplies the alternate Academy swept rate from S4/S6. | Compare before, inside and after the strike window with both hilts and realistic damage settings. Verify no replayed wound. |

The staged Jaden, alternate human and dual Reborn declarations resolved the 24 paired lock poses during asset inspection. That check does not establish in-game playback. S7 adds entry, pressure, release and converter fixtures for the batched gate. S9 owns Vulkan SP and MP qualification including the new damage declaration.

### S8 throw interception and recovery

**Baseline.** Compared Raven Outcast `85f5846` and Academy `d71d53e8` with OpenJK `260c59c2`. Followed the dropped-item and pickup paths from `d4426dd77` and `19ab639eb`, discarded arena hilt from `3be1fd040` and `10fecef58`, and the S6 and S7 guard and disarm consumers. The authoritative flight and a usable world pickup are separate objects. The crosswalk below supersedes the earlier missing-owner notes.

| Responsibility | Decision and observable result | Batch checks |
|---|---|---|
| Campaign flight | [RunThrownSaber](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::RunThrownSaber") and [UpdateThrownSaber](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateThrownSaber") apply rank, steering, return and catch checks. Academy wp_saber.cpp 5180, 5553–5660 and 5793 seed the previous homing target, check visibility and support authored return damage. Use the actual blade mask for the single-blade exception. A settled drop and a blocked hand are distinct from an expired owner. | Compare no target, a covered head, rear candidates, bounce exhaustion and an obstructed catch. Hold through 5 s NPC and 15 s player settlement and reload in flight. |
| Contact and defense | [ResolveFlightMissiles](../../src/game/jkx/weapon/SaberMoveController.cpp "ResolveFlightMissiles") considers opposing flight and individual missiles in proximity to the blade, including splash within 16 and interception within 32. Outcast keeps deterministic reversal when there is no shooter. [ResolveContacts](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::ResolveContacts") separates inbound hilt impact from attacking blade interception, checks automatic defenders and applies the Academy disarm bonus. | Exercise two bolts, shooter exclusion, reflected ownership, return, a boss, Boba, shield, glass and surviving brush. |
| Loss and break | Both SP titles derive cut impulse from the cut and blocked ejection from the opposite participant’s view. Academy wp_saber.cpp 6025 releases without paying attack cost. A primary loss retains the original owner. [ReplaceBrokenSaber](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReplaceBrokenSaber") handles a live NPC hilt surface hit, validates replacement models and separates secondary blade colors after the sword or one-in-51 check. | Reverse attacker and defender. Compare an ordinary parry with a qualified hilt surface. Check invalid replacements and retained style knowledge. |
| Scripted origin | Academy wp_saber.cpp 6079 and Q3_Interface.cpp 9066 send a world hilt pivot. [FormatSpatialSet](../../src/tools/q3converter/Q3Icarus.cpp "FormatSpatialSet") preserves the literal rather than moving the actor. Held weapons, detached weapons, holstered players and Jedi use their own state. The NPC releases attack and saber droids reject the request. | Compare a literal vector and string, invalid target, moving hilt, holstered player and next NPC tick. |
| Optional exchange | Release g_items.cpp 232 still uses the W8 rule. OpenJK g_cmds.cpp 1284 and g_items.cpp 255–434 add the default-off cheat g_saberPickuppableDroppedSabers and dropsaber. [DropSaberItemJK3](../../src/game/jkx/jk3sp/weapon/SaberDrop.inl "DropSaberItemJK3") uses native moveable items with a 500 ms delay, first-blade color, flags and count. A right-only command rebinds the remaining hilt as primary because JKX requires an equipped primary. Ordinary disarm never does this. | Compare default grants, both-hand order, right or left exchange, a staff replacing two hilts, death while detached and a second owner after the delay. |
| Arena trajectory | Outcast CODE-mp w_saber.c 1402–1596 and 1794–1857 versus Academy codemp w_saber.c 5467–5800, 6423–6487, 6542–6648 and 8006. [RunSaberThrow](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::RunSaberThrow") preserves paid launch, then orders direct and radius contacts by entity. Academy uses narrower physical flight, a steering probe and three near-hand speed reductions. Its binocular saber rejection is commented out in g_items.c and bg_pmove.c 7217 only checks disruptor alternate fire. The profile wall bounce belongs to held architecture contact. | Compare ready optics, alternate input, direct object versus nearby actor, PVS, 500 ms wound interval, turn and catch between snapshots, interrupted steering and pause. |
| Arena defense and retrieval | [UpdateFlightGuardMP](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::UpdateFlightGuardMP") links a separate server clip for the native projectile trace. [CheckThrownSaberDamage](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::CheckThrownSaberDamage") evaluates defense before damage. Academy can smash a flying hilt or knock it down on superior defense or four of ten equal-rank draws. Broken parry uses the S6 nonzero travel floor of 20 and OpenJK’s active second-hilt bonus. The recoverable missile and the four-second discarded hilt follow different timers. The latter respects private duels and Academy shield and heavy barriers. | Check blade versus body contact, rank differences, attack recall, timeout, duel isolation, shield, actor removal and reconnect. Verify that only the server creates an object. |
| Guiding torso | [UpdateGuidingPose](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::UpdateGuidingPose") yields to campaign Force animations during their protected interval and preserves the second-hand exception in Academy. Arena presentation reconstructs the trajectory from existing snapshots. | Compare pull onset, landed release, dual attacks and preserved offhand animation under correction. |

**Boundaries.** Campaign targeting derives Force knowledge from the available ranks. S9 presentation must check additional airborne blade submissions and per-hilt hit effects. Check a multi-bladed throw against a bolt outside the primary segment. N10–N19 own additional Academy MP NPC target producers and shield actors. Check their authoritative entity traces when available. Jedi Master mode needs its own match owner and throw override. The current review covers ordinary arena actors and supported damageable objects. Q4 owns trajectory collision, script events and transport. No save or snapshot fields were added. Compile-time checks and the Academy ICARUS fixture are part of the Saber batch. Vulkan qualification is pending.

### S9 blades and duel feedback

**Source comparison.** S9 follows the Raven JK2MP release 85f5846 and Academy release d71d53e8, the campaign references and OpenJK. Implementation credit below covers the named decision. A native effect or emitter still needs separate visual or audible qualification.

| Decision | Source, ownership and check |
|---|---|
| Trail and light | Both campaigns use move timing. MP also tests the displayed speed, flight and break state. [TrailDuration](../../src/game/jkx/weapon/SaberPresentation.cpp "TrailDuration") and [Present](../../src/game/jkx/weapon/SaberPresentation.cpp "jkxSaberPresentation::Present") separate visibility, light, history and hilt groups. Academy MP reads primary visibility for both groups. Check interrupted swings, the sword trail, dark blades and a second hilt in flight. Optional Academy MP stencil refraction requires renderer support. |
| Blade contact | [PresentScorch](../../src/game/jkx/weapon/SaberPresentation.cpp "jkxSaberPresentation::PresentScorch") keeps adjacent contact samples local to the same receiver. Raven code/cgame/cg_players.cpp 6312, CODE-mp cg_players.c 3658 and codemp/cgame/cg_players.c 6083 use 100 ms. Only Academy MP puts the debounce on each blade. A campaign attack rebound separately chooses bounce, block or ordinary weapon sound. [SaberHitMarksSP](../../src/game/jkx/weapon/SaberMoveController.cpp "SaberHitMarksSP") and [CompensateSaberHitMP](../../src/game/jkx/mp/SaberFeedback.inl "jkxMultiplayerPlayer::CompensateSaberHitMP") require valid posed surfaces. Native Q4 materials own the mark lifetime. The player offhand is a render entity without an overlay host. Presentation owns the receiver and a check for independent marks on both hilts. |
| Flight and view | Academy wp_saber.cpp 3922, 5083 and 5133 reset and apply damage per blade, retained in OpenJK at 4520, 5756 and 5812. [SubmitExtraThrow](../../src/game/jkx/weapon/SaberMoveController.cpp "jkxSaberMoveController::SubmitExtraThrow") submits other active segments of the primary hilt. One swat ends the pass. Check an off-axis bolt and a second victim, then a saved drop. NPC socket submission beyond the current two blades depends on the NPC rig owner. Camera checks distinguish local controls, spectator, mounted and third person. |
| Sound and asset binding | [SaberCatalog](../../src/tools/q3converter/Q3Sabers.inl "SaberCatalog") handles numbered cue banks and explicit loops. Academy SP uses the primary hum for either held hand. Academy MP suppresses duplicate samples across hands. OpenJK adds campaign spin and swing overrides beyond the release. The fall draw at wp_saber.cpp 5317 selects 1 through 7. The installed archives supply 1 through 6. Check a detached sword against the converter diagnostic for the missing seventh sample. |
| Arena feedback | CODE-mp cg_event.c 1432–1487 and Academy cg_event.c 2197–2402 separate hits from blocks. [SaberHitMP](../../src/game/jkx/mp/SaberFeedback.inl "jkxMultiplayerPlayer::SaberHitMP") sends 38 payload bytes through a new reliable entity event. Match module builds on both peers. Snapshot and save layouts are unchanged. Compare two victims on one tick, a stale life and an event before the spawn snapshot. Native smoke and sparks supply the burst count and contact class. Exact retail tier particle assets still belong to effect conversion. |
| Menu dependency | Both Academy UI implementations require a character preview scene and a pending hilt selection. The campaign summary and MP Force editor do not provide that scene. The presentation owner must supply the equipment editor and a preview actor before UI_SaberAttachToChar can be checked for a single hilt, a staff, two hands and cancel. Both menu outcomes remain missing. |

### S9 campaign qualification

At `b6eb8aa23`, 267 of the 273 unfinished outcomes from intake now have source implementations. S9 accounted for 38 of them (3 JK2SP, 7 JK2MP, 13 JK3SP, 15 JK3MP). The six remaining Academy entries cover three dependencies in both modes.

* **Equipment** needs a verified wrist socket from native model conversion. Check both forearm transforms with a wrist profile before enabling the binding.
* **Splash** needs the specialist NPC owner to classify creature victims at N10 and combat to distinguish explosive deaths in SP. Compare excluded and ordinary victims at the same radius and inspect the kill attribution.
* **Menu preview** needs the character editor scene described above. Check attach, replace and cancel with single, staff and dual configurations.

The LLVM 23.1.7 Release module in the build tree and staged runtime shared SHA-256 `A1ED7398356E9FF3BF3FCCA49D703D942AD6A437B84E3178596BEC4A50492326`. Fresh clangd diagnostics reported no errors in 12 translation units. Native combat policy, saber sweep, Q3 BSP and Raven text tests passed.

The following Vulkan checks used muted 720p clients on the secondary display with isolated profiles. These samples cover specific observations. They leave visual and audible fidelity, third-party live interference, acrobatics coverage and general gameplay verification open.

| Fixture | Observed result |
|---|---|
| Academy saber configuration and mixed Jedi | Yavin1b switched between dual and staff, changed colors and restored configuration and lock saves. The Pit guard passed. Pit2 ran Academy Luke against Outcast Tavion after native roster refresh. The roster check now distinguishes reused animation samples from duplicate voice bank entries. |
| MP contact, throw, lock and replay | The Outcast hit replicated health 40 from 100. Academy consumed shields before reaching 55 health. Outcast guard turned the throw after 144 ms. A rejected attack retried through start, attack and recovery. Both clients observed lock release and the Academy dual throw through outbound, returning and held states. |
| FFA Raven and FFA2 | Two clients per arena passed HUD, board, scale and Stock checks with 60 and 71 HUD samples respectively. The [private duel cases](jkx-modes-source-inventory.md#s9-private-duel-resolution) ran separately in the contact arena. |

The Academy dual throw initially never launched. The facing contact spawns are 96 units apart. The target half-width of 15 and the trace radius of 3 bring the first obstruction to 78, inside the required 80. The fixture backs away for 240 ms and settles for 500 ms before the same request. Both clients retained the offhand and observed phases 1, 2 and 0. No gameplay clearance rule changed.

## J5 arena NPC contact

See [J5 Jedi decisions](jkx-jedi-source-inventory.md#j5-attack-requests-and-contact).
Submitted Academy NPC samples reuse the server ray and wound rules. A separate
NPC contact pass keeps native player-pair lock handling restricted to player
controllers. Arm, hilt and blade transforms come from converted joints, with
no client damage authority. Check body parry and recoil in both directions
at J9. NPC blade locks, thrown-hilt smashes and networked impact effects
still need separate evidence.

## J9 Arena NPC contact and lock ownership

See [J9](jkx-jedi-source-inventory.md#j9-locks-recovery-and-replication).
The common controller handles paired entry, pressure, release and contact.
NPC guard and attacker paths use the same lock direction and chance draws
as the player, with arena eligibility from codemp w_saber.c 1335-1460,
2185 and 4244-4457. NPCs do not supply client idle input. Keep bot and
human prediction separate from authoritative AI pressure. Verify paired
animation frames and clash identity on both live clients after late join.

J9 Vulkan loopback on 66904d502 delivered eight Alora and Luke pressure
events to each peer. All sixteen sampled channels matched the last
received blend at sample time. Both peers saw the one post-join clash
once. Two earlier contacts stayed historical. The Academy player contact
test used at most 3173 of 4096 bits and replicated health down to 55.
The first JK2 Push attempt traced an ineligible body contact at 25232 ms
and timed out before lock entry. This does not qualify Push.

The extended Yavin1b matrix caught target_reborn_staff replacing
BOTH_A7_SOULCAL with BOTH_A7_KICK_F at 117280 ms against a 119326 ms
deadline. The jump_attack event fails the original early replacement
check. Compare Academy special-move interruption eligibility in the
Jedi attack and saber controller paths before changing that check.

### J9 staff interruption

The [Drain trace](jkx-jedi-source-inventory.md#j9-drain-and-committed-attacks)
shows the grab reset the staff move before kick selection. Enforce
weapon time at the incoming cast and leave the controller's interruption
and blade-contact rules unchanged.

## S9 Creature capture and splash

The early Academy archive d71d53e8 lacks WP_SaberRadiusDamage. Raven's later drop in OpenJK 14cea156 and 260c59c2 distinguish code/game/wp_saber.cpp:4474 from codemp/game/w_saber.c:3751. SP skips Rancor and Wampa victims. MP skips every held victim. JKX checks the reciprocal live capture before damage and impulse, keeping SP Sand Creature victims eligible. Outcast does not enter the Academy profile path. This closes the missing dependency of a9bc9adc4 at source level.

Arena players and NPCs share the impulse calculation. Native physics receives velocity and each actor owns its own recovery. See [arena throw recovery](jkx-npc-source-inventory.md#n9-arena-throw-recovery). Release 5C2314EF4646 matched the staged DLL. Combat policy and saber sweep fixtures passed. Live mid-capture splash and remote get-up playback remain unverified.

## S9 Reliable Push pressure

For saber.lock-pressure the Raven two-hits-per-rank rule stays separate from Q4 command delivery. RunFrame processes reliable events before the paired Think. Both MP players submit Push through ApplyImpulseCommand. Only attack taps sampled during Think need a slot-order adjustment. The old prediction put slot 1's winning preview 16 ms late after correcting for network delivery. Academy NPCs still submit authoritative pressure directly.

JK2MP Vulkan two-client Pit lower landing, build AA8C8913DC40. Three casts each spent 20 with 1500 ms cooldowns. The final debit gave 62 on the server and 63 on the owner across a regeneration pulse. Both had 63 at frame 2081. The updated checker passed the recorded logs for every debit, matched balances after delivery, release 1 at 33264 server and 33312 owner (16 ms after their respective casts), remote playback, release 5 and recovery. The prior fixture expected no regeneration despite WP_ForcePowersUpdate. No Academy live lock claim or new complete sequence credit.

The final D9E727F67933 linked and staged modules matched. A fresh two-client Vulkan run passed the complete Push fixture. Both peers spent to 80 and 71. BOTH_CCWCIRCLEBREAK started 16 ms after the winning cast on each peer, with releases 4 and 7 replicated. The largest player baseline used 3175 of 4096 bits.

## S0 Academy wrist tags

The S0 assumption that only the severed cap survives is superseded. The Academy GLM contains separate *r_hand_cap_r_arm and *l_hand_cap_l_arm attachment triangles. The off surface and arm-side dismemberment tags are unrelated. The early d71d53e8 SP hilt path uses the hand. OpenJK 260c59c2 SP wp_saber.cpp selects the cap bolt for boltToWrist, and MP uses the corresponding pre-added bolts on both peers. Neither installed .sab set requests this option.

The native ExportSightAttachment now records each triangle's three vertices and per-joint weights in the model's hitMarkers definition. Runs of tools/tests/saber_cut_markers.py with --academy checked both non-degenerate triangles against the right and left radius joints on Reborn and Kyle. The seven Outcast models retained all eight cut markers each. These were isolated marker exports. Existing installed models still require their marker refresh. No equipped weapon or live attachment credit is implied.

The remaining owner is saber.profile-equipment in both Academy modes. Resolve weighted points from the current actor pose, reconstruct the authored frame at vertex 2 and compare the hilt, rendered blade and contact origin during hand rotation and return. Exercise a custom profile on each arm, including a weighted rig and a missing tag. The native conversion alone cannot establish those results.

Release 565F83795F13 matched the staged DLL. The additional jedi_hf export retained its two rigid arm cut markers and the weighted wrist triangles. Vertex zero on the left retained 48/1023 on lradius and the rest on lradiusX. The right retained 79/1023 on rradius and the rest on rradiusX. All six wrists on the three tested Academy models referenced staged joints.

## S1 Wrist equipment and return

This supersedes the S0 wrist dependency for saber.profile-equipment. Raven d71d53e8 used the hand path. The later OpenJK 14cea156 and 260c59c2 paths select the side's cap attachment for boltToWrist in SP wp_saber.cpp and MP G_SaberModelSetup and CG_InitG2SaberData. Both Outcast variants retain their hand mounts. SP still uses handRPoint for flight, including the approach to a catch. A missing wrist socket cannot substitute a hand. Campaign G_BounceItem uses pitch 0 for wrist pickups and 90 for normal hilts before slope alignment. JKX limits this decision to dropped sabers. The original droppedSaber initialization also affected unrelated pickups, which remain an item review.

The [converted cap](#s0-academy-wrist-tags) supplies three weighted points. SampleSaberWrist and SaberWristBasis follow G2_ProcessSurfaceBolt2 at the simulation pose, predicted command pose or interpolated draw pose. Q4 owns the joint transforms, bound physics and presentation. The player retains its bind master and supplies the current local offset. SP NPCs bind at the forearm joint, refresh the local transform and sample the matching contact socket. Arena NPCs sample the world pose for both snapshots' presentation and authoritative combat. No additional saved fields or wire payloads are required. The S0 two-hand, multiplayer availability and Force restrictions are unchanged.

Run saber_cut_markers.py with --academy --publish-wrists before jkx_academy_sabers.py --wrists. These are custom inherited single_2 and single_3 profiles, since no shipped definition selects this option. Release 1272CFA9A78D, muted Vulkan Yavin1b, measured 163 primary wrist frames with maximum reported error 0.0000 during stance and a rightward attack. The second blade was submitted. Switching back to a normal hilt gave 56 frames with maximum error 0.086 units. The test compares the rendered mount and beam against the rendered skeleton. Independent offhand, NPC, replay, catch, slope settlement and missing-marker live comparisons remain open.

## S1 Wrist pose qualification

The dual-wrist fixture checks the rendered left hilt against the interpolated wrist, measures its distance from the hand, and checks the rendered beam against the animator's blade socket. Both traces must include rightward attack input. This diagnostic is gated by g_showPresentationPose.

Release A119D832FE6F on Vulkan Yavin1b recorded 246 paired frames. Maximum left error was 0.0005 units, minimum hand separation 5.4774 and maximum primary error 0.0000. The return to single_2 failed. At simulation time 19472 a second draw after the console switch used the old physics mount with the new profile (10.2847 beam error). Subsequent ordinary hand samples also reached 0.1039. Check both ownership and interpolated placement on a repeat run.

## S1 Bound profile presentation

UpdateHeldPresentation follows the profile that UpdateHandMount applied to the held model. This keeps the old render state coherent until the next simulation tick applies a command or snapshot change. Academy hand and wrist draws now both reconstruct the mount from the interpolated skeleton, leaving physics and replay contacts alone. Outcast retains the native bound model path from c0fb2cb46.

Release 465A14FF5D87 matched the staged DLL. The sweep fixture and five muted Vulkan Yavin1b runs passed. Across 1,364 offhand samples maximum error was 0.0005 units with at least 5.4759 units of hand separation. All 1,365 primary and 494 subsequent hand samples reported 0.0000 error. The final switch intervals were 48 ms in simulation time, so same-tick return remains source-reviewed only. Custom MP profiles still require a live replay check.

## S9 Preview attachment inputs

Raven d71d53e8 and OpenJK UI_SaberAttachToChar use *r_hand and *l_hand for Academy menu hilts. Existing hit markers export the third point only. [ExportSightAttachment](../../src/tools/q3converter/Q3SkeletalExport.inl "ExportSightAttachment") now also preserves the weighted triangle for each ordinary hand in both Academy modes. Cap sockets are separate. [AcademyBladeTag](../../src/tools/q3converter/Q3Convert.cpp "AcademyBladeTag") marks a successful legacy *flash fallback so UI_SaberDrawBlade can distinguish it from *blade1. Original missing-tag handling remains unchanged. Outcast keeps its fixed hilt and marker contract.

This completes converter inputs only. The presentation owner needs the independent menu actor, both hilt animators, legal profile selection and beam submission to the preview world. Check the different campaign and arena axes, legacy adjustments, noBlade filtering, category changes and cancel without equipment mutation. The Moves tab remains deferred until the demonstrations and their instructions and audio are ready. Neither preview earns implementation credit.

LLVM Release F6B6F2928D52, fresh converter diagnostics and native BSP checks passed. The staged Vulkan marker fixture verified both hand frames against existing hit origins and both wrist frames for all six Jaden families, Kyle and Reborn. All seven Outcast cut-marker rigs passed. The Academy catalog resolved 29 hilts, with legacy flash on empty and sith_sword only. This is asset evidence, not menu playback.

## S9 Menu blade parameters

Academy SP UI_SaberParseParm and MP WP_SaberParseParm take the first occurrence of each key. UI_SaberBladeLengthForSaber and UI_SaberBladeRadiusForSaber resolve numbered overrides including blade one, regardless of the order of the base setting. Both default to 40 and 3, with zero as the lower bound. OpenJK UI_SaberShouldDrawBlade checks noBlade2 starting at the zero-based bladeStyle2Start boundary. [SaberMenuBlades](../../src/tools/q3converter/Q3SaberProfile.inl "SaberMenuBlades") exports these fields independently. Visibility here is only the profile flag. The menu renderer still needs the model, type, blade length and category checks, including no projected blade on a Sith sword. Combat keeps its separate clamps and token order. No change to Outcast or to the two missing preview outcomes.

LLVM Release 42322AD22964 matched the staged module. Fresh diagnostics for Q3Academy and Q3RavenTextTest reported zero errors. Native Raven text and RBSP fixtures passed, including repeated dimensions, suffix one, negative radius, second style visibility and the ordinary gameplay minimums. A Vulkan native export on the installed Academy archives produced 34 menu blade records for 29 definitions. Filtering only the added menuBlade keys reproduced all previous catalog lines, and the jobs file matched byte for byte. This rechecks SaberCatalog for profile-parse, profile-blades and profile-sounds in both modes. Raw values are captured before defaults and blade limits. Added output keys follow the authored fields, preserving numbered sound jobs. The comparison used converter scratch output and did not publish new hilt declarations to the interactive profile.

## S9 Independent hand and blade submission

Academy menu scenes use UI_SaberAttachToChar on the two ordinary hand bolts even for a wrist-equipped gameplay actor. [SaberPreviewHandPose](../../src/game/jkx/weapon/SaberWrist.h "SaberPreviewHandPose") samples the weighted frame from an independent animator and clock. The gameplay callbacks still request cap tags at simulation or presentation time. [PresentSaberBlade](../../src/game/jkx/weapon/SaberBlade.h "PresentSaberBlade") and its matching clear operation take a render world, defaulting to gameRenderWorld for all four existing gameplay paths. Preview handles must stay in the scene that allocated them. No movement, contact or loadout decisions change.

## S9 Independent Academy saber preview

Raven d71d53e8 UI_GetSaberForMenu selects single_1 in campaign or kyle in arena for incompatible single and dual demonstrations, dual_1 for staff. [Draw](../../src/game/jkx/jk3/weapon/SaberPreview.cpp "jkxSaberPreview::Draw") duplicates the equipped character model, skin and tint with an isolated animation clock, independent renderer world and two independent hilt animators. [DrawHilt](../../src/game/jkx/jk3/weapon/SaberPreview.cpp "DrawHilt") reads weighted hands, authored blade sockets, menu lengths, radii, visibility and one color per hilt. [SaberMenuBlade](../../src/game/jkx/jk3/weapon/SaberMenuBlade.h "SaberMenuBlade") accounts for MP UI_G2_GETBOLT rotating the output frame. The effective blade direction is negative X in both titles' Academy modes. Legacy lateral offsets use opposite right vectors. The native sweep fixture covers the legacy shapes. Only blade one receives *flash fallback from conversion. Q4 owns rendering and animation. JKX owns category choice, sockets and blade placement. Outcast does not enter the preview.

The developer path g_showSaberPreview 1 through 5 exercises stances via idGameLocal::Draw. Zero releases the scene. The preview does not edit the equipped profile. SP presentation still owns Moves input, localized moves, animations and cues. MP presentation owns pending configuration, hologram selection, invalid selection feedback, cancel and apply. Check both through the real menu before crediting full implementation. Validate all MP hand frames and skin variants separately. The developer view uses the current player's colors and no combat trail, audio or lighting. A profile editor still needs its own pending colors and skin choices.

Release 36DADB936489FC92177A4B00C6BE729AD5CD77F6462F61659E8B8C09678A2432 matched the staged DLL. Fresh clangd checks and the sweep fixture passed. The isolated 720p Vulkan Yavin1b run academy-preview-1797974693120738900 captured five stance views with 1, 1, 1, 2 and 2 blades. The staff used the same color on both ends. The player retained single_2 and single_3 after closing the preview. The separate wrist regression measured 240 offhand samples with maximum error 0.0005, 240 primary and 98 restored hand samples at 0.0000. Pit passed the Outcast configuration probe. No MP menu rendering or player-facing Moves input was qualified. Refresh Academy sabers through convert_yavin.py sabers and hand markers through saber_cut_markers.py --academy --publish-wrists before running jkx_academy_sabers.py --preview.

## S9 Moves media

Academy SP `ui/datapadmoves.menu` uses its own datapad2 background. Native campaign-assets moves imports that page, 99 MENUS keys and ten interface and demonstration cues. This step supplies media only. MP loadout screens are independent. Check the generated declarations and play a demonstration before claiming runtime support.

### S9 Moves playback

[Academy Moves demonstrations](jkx-presentation-source-inventory.md#academy-moves-demonstrations) connects the SP menu to the shared preview. The selected style determines the demonstration hilts. Only the campaign page advances multipart moves and returns to stance on the UI clock. MP still uses the independent preview path without campaign input. The pending MP editor remains separate.

### S9 Academy multiplayer menu media

The native saber-menu pass imports ui/jamp/ingame_saber.menu dependencies. The background follows the menu_box_ingame shader to menu_box_dark. The title, selection highlight, six swatches and three selection sounds are independent of SP datapad assets. The four retail MENUS tables supply ten controls and fourteen hilt names. The remaining eleven locales carry the same keys in Classic tables. Run convert_yavin.py saber-menu to refresh only this bundle, or sabers to include it with hilt conversion. This stage supplies media only.

### S9 Academy arena saber editor

Raven ui/jamp/ingame_saber.menu opens standalone hilt views. UI_GetSaberCvars seeds a draft, the type buttons restore default hilts, and UI_UpdateSaberCvars publishes only on Apply. JKX shares the existing modal Force input route, with independent pending state in [SaberMenu](../../src/game/jkx/jk3mp/SaberMenu.cpp). Run `saberMenu` in Academy multiplayer outside Siege. Up and Down move between controls, Left and Right cycle values, Enter selects and Escape cancels. The class equipment rules retain Siege ownership.

The 15 stable hilt IDs still drive the server and snapshots. The menu rejects invalid and forbidden profiles before publishing the two names and colors. Team color overrides and spawn timing remain authoritative. FFA admits colors immediately and defers the hilt swap. The two preview hilts use the same blade placement and drawing code as campaign demonstrations. The original standalone model boxes use 75-degree fields of view. OpenJK restores the sideways spin omitted by the release G2 path. The Q4 render world uses a cropped projection and never modifies a player animator. The single-player character creation screen and the multiplayer front end are separate from this in-match editor.

The one-client FFA2 Vulkan check used a dedicated server and staged Release DLL 40CDB7412046B11F83CC268EEF1C38EE82C40F50FE49E6DFAB99ECA73F44ACF0. The first run exposed an uninitialized preview camera and missing MP close cleanup. After correction, screenshots showed independent green and red hilts and both ends of a staff. Cancel retained single_5 and blue. Apply persisted single_2 plus single_3 and then dual_2 on reopening. The live server kept single_5 and received green/red and orange/red. Its largest observed baseline was 3173 of 4096 bytes. No respawn, Siege override or second client was exercised by this fixture. The three selection sounds were muted. All fifteen staged language sets resolved the 25 labels each. Repeating Classic on Yavin1b and Pit produced 33 fresh captures including the six campaign categories and Outcast Inventory.

The same build passed the Vulkan FFA Raven regression with 24 matched HUD samples and four captures for Classic, scoreboard, scaling and Stock. The rendered Academy editor currently uses directional input. Direct pointer selection and the animated noise layer of the original title bar are still absent.

### S9 campaign saber media

Academy SP ui/saber.menu uses the original full-screen background, segmented hilt and color panels, style frame and menu borders. The native saber-menu export adds nine pictures, two scrolling panel materials shared with the arena, and 24 campaign labels in four retail locales. Eleven JKX tables and the Classic CJK font subsets cover the other languages. Release conversion succeeded in the staged runtime. Media alone earns no gameplay credit.

### S9 Academy campaign saber chooser

The Classic campaign `saberMenu` command uses ui/saber.menu's segmented boxes, localized hilt choices, five visible color swatches, fighting-style row and two model slots. UI_UpdateFightingStyleChoices gives Fast precedence over Strong. Story rewards reset the draft, while reopening existing equipment reads the saved hilts. Only a second upgrade permits type changes. The testUpgrade fixture requires cheats. Escape discards the draft to protect in-game equipment. Retail's main-menu escape calls updatesabercvars instead.

The campaign and arena share proper-name resolution, drawing primitives and the native preview world. The arena filters through multiplayer hilt admission. Campaign models use the selected definition directly and use OpenJK's corrected rotation. Final widget coordinates are applied without interpolating the box transition. Directional input and confirmation are available. Direct pointer operation and front-end new-game navigation remain separate. The preview responsibility covers rendering the selection, independent of campaign unlock routing.

Release DLL `115757445AEE6C3319349D2E0E9B7EAB45DD6F39C739BFB13F3412C1A2A30345` matched the linked module. Muted Vulkan 720p on the secondary display captured single, dual and staff on Yavin1b with `jkx_classic_runtime.py --saber-menu`. Cancelling a green single_2 preview retained the blue dual_2 staff. Confirming two single_2 hilts, then dual_2, then reopening and confirming again retained the staff. FFA2 loopback confirmed arena cancel, dual and staff on the same build. These command checks bypass live story reward delivery and physical key input. Shared editor routing now checks the SP draft before the MP command. The registered console name and MP admission policy are unchanged.

## R3 remote actors

Remote guard tests retain the emitter index across active blade samples and choose one nearest intercept. See [R3 pose and contact](jkx-network-source-inventory.md#pose-and-contact).

### G0 speed scaling

[Campaign base speed](jkx-systems-source-inventory.md#g0-campaign-base-speed) feeds ClientAlterSpeed before the integer spin, strike and retreat penalties. Academy hilt scaling still runs last.

### G0 Academy damage limits

[Campaign difficulty and Academy switches](jkx-systems-source-inventory.md#g0-campaign-difficulty-and-academy-switches) records the incoming and outgoing damage limits and their exceptions. These apply to Academy campaign attacks after the existing contact resolver.

See [G0 arena respawn and combat settings](jkx-systems-source-inventory.md#g0-arena-respawn-and-combat-settings) for dead input delivery, duel eligibility, falls and Academy wound timing.

See [G0 campaign channel and mode settings](jkx-systems-source-inventory.md#g0-campaign-channel-and-mode-settings) for split requests, combat gates and unchanged arena paths.

Predicted saber movement and view angles reject samples from an earlier arena. See [R2 arena command ownership](jkx-network-source-inventory.md#r2-arena-command-ownership).

## G0 Academy trace consumers

Academy w_saber.c (d71d53e8 lines 2217, 2568, 3599–3656, 4694 and 8962, OpenJK counterparts 2323, 2684, 3874, 5087 and 9415) separates direct face tests, posed refinement, box width and defense thresholds. JKX keeps Q4 actor bounds and posed meshes. Disabling refinement retains a held blade's hull hit. Replay uses the attacking blade index. Player and NPC facing checks use the same setting. Outcast 85f5846 w_saber.c:2816 keeps its fixed threshold.

G0TraceSettingsTest covers direct and swept widths, extra width, face gates and defense boundaries. Verify secondary-hilt guard replay and low-damage hull-only parries separately in live duels. [Remaining dependencies](jkx-systems-source-inventory.md#g0-academy-saber-trace-settings).

### R2 speed ownership

The pending impulse check in AdjustClientSpeed now rejects another arena's input before it can change local combat state. The independent profile speed and gait decisions are unchanged. See [R2](jkx-network-source-inventory.md#r2-replay-across-native-instances).

### V7 mounted weapons

Academy exposed riders enter the existing saber controller through seat input. Arena side cuts use rider yaw and mounted contact power. Release ends attack ownership. Verify both sides against a moving target and dismount during a swing at [V10](jkx-vehicle-source-inventory.md#v7-mounted-weapons). Outcast emplacements bypass mounted rider cuts.

### D6 special FFA rules

The Master doubles held damage above five in Outcast and above one in Academy. A Master throw bypasses the normal block decision. Suppress the generic dead hilt in this mode and verify that the objective takes over the in-flight position on a kill. See [mode decisions and pending live checks](jkx-modes-source-inventory.md#d6-special-ffa-rules).

### B6 Multiplayer hilt sounds

Desann and Weequay on Duel8 exposed a fatal WriteDecl for the implicit sound/jk3/sab_audio_2. The native saber export now declares each extensionless sound key against its existing WAV, matching the SP default. This changes neither the saber controller nor the wire format. Regenerate sound/jk3_sabers.sndshd alongside the hilt definitions. The catalog fixture checked 29 unique sound jobs against the generated declarations and installed samples.

The Vulkan observer and dedicated server both loaded the shutdown cue on demand. The observer stayed connected through a forced slot-zero death after joining. The cue appeared before the kill marker, so this checks sound resolution and death independently. Reproduce with jkx_mp_bots.py --academy --duel --observe --duel-death --names Desann Weequay --seconds 25.

### H24 configuration handoff

Arena team blade colors now honor the Academy Jedi versus Mercenary exemption. Campaign style-only rewards remain separate from hilt replacement. Check the first equipped blade after confirmation and the forced class restrictions after respawn. See [H24 configuration](jkx-presentation-source-inventory.md#h24-configuration) for source review and pending live checks.

#### H26 catalog binding review

The six Academy profile selections for blades, parsing and sounds share [SaberCatalog](../../src/tools/q3converter/Q3Sabers.inl "SaberCatalog"). `931536c9d` added a nullable shader destination so the MP client can resolve transmitted cues. Cinematic planning still omits that argument. The full export supplies it for the shared Academy asset set. The former four-argument definition is gone, but the catalog decision is still shared. See the [fingerprint review](jkx-sourcemap-qualification.md#h26-fingerprint-review) for retained evidence and gameplay checks.

## XL10 integration

Academy campaign character confirmation opens the existing single saber creation page. See [XL10-19](jkx-presentation-source-inventory.md#xl10-campaign-character).

### XL290 Classic campaign and actor bindings

Academy MP WP_SaberPositionUpdate gates reverse retries and signed half-angle traces on the weapon timer. g_saberTraceSaberFirst admits all or only duel priority when interpolation runs. Outcast keeps its own activation gate and shares the reverse sample loop. Native world clipping stays active throughout. Check duels, default traces and corrected remote hits.

### XL390 Video warning and flight replay

Academy MP attack takeoffs use cg_jumpSounds and one jump voice per fresh life and command. Check dual takeoffs and correction replay. Outcast keeps unconditional jump audio. Authoritative rejection of predicted cues remains separate.

### XL420 Multiplayer modes and event dispatch

Outcast and Academy MP use one per-life and command takeoff admission including Academy saber hops. Preserve immediate prediction, suppress local echoes and let each Academy listener choose cg_jumpSounds. Native EVENT_JUMP carries the spawn ID but no command time. Network prediction must distinguish loss from authoritative rejection before cancelling speculative voice. Check an impaired replay with a newer accepted jump.

### XL421 Classic bindings and script operands

SET resolves its destination before sampling RANDOM, tag transforms or mixed vector components in instruction order. Both campaigns and Academy MP accept string GET and TAG teleport operands. Academy SP uses the existing guarded saber origin event. No Outcast MP script dispatch or save changes. Check delayed workers and destination ownership live. Dynamic sound names still require media dependency resolution.

### XL429 Academy Profile and flight

Classic Academy MP now follows player.menu, player2.menu and saber.menu in RmlUi. Session routes Profile to game-owned team skin filtering, portrait paging and the six-family editor. Confirm publishes the selected character, then the saber menu validates hilt and color selections. Academy shares part editing and hilt labels with SP, not campaign state. Outcast keeps its own Play layout. Check real input, preview framing, userinfo and return from Setup in both titles.

### XL431 Academy Mods and arena feedback

Outcast and Academy MP use PM_SetSaberMove attack entry and CG_EntityEvent contact sounds. Skip unchanged moves and Academy individual kicks, preserve kick combinations, custom banks and SP choices. Restore eight swings, nine blocks and title-specific hits. Check detached ANY sounds against following weapon audio and remote event prediction. Other effect channels, RMG ranges and fixed trBase offsets remain separate.

Release build and staged game DLL SHA-256 C60029B3533E1A746B21B59F585F45E6FDD0E37EF28A69CE55A34AE8F77E69C5. Native combat policy, RBSP, Raven text, BSE, 163 interaction checks and 169 scene checks passed. Source evidence only for gameplay until grouped Vulkan qualification.

### XL437 Saber setup and actor effects

Academy jamp/saber.menu uses full-screen hilt motion, a hidden center frame, independent 16-unit scrollbars, saber-type cues and a right frame that opens tall before the first selection. Use the retained 100 ms color-panel timeline and the shared paint-step controller for primary Y. Only ingame_saber adds the popup offset. The SP creation screen restores both style panels. Check rapid reversals, profile re-entry, clipping and both input devices.

Academy MP can start a separate visual rig for a dead player and a copied listen-server body. Contact, velocity and pose selection share the body helpers. Visual AF never replaces the authoritative hull, transfers collision impulses or registers contacts. Stale, hidden, respawned and removed actors drop the visual pose. Verify both solvers and remote life changes. The ownerRagging handoff still needs outgoing-life correlation across snapshots.

Release build and staged DLL match (FF014470FF66). Passed 201 retained model checks, 163 input checks, saber sweep, combat policy, native RBSP, Raven text and BSE math fixtures. Live Vulkan qualification remains pending.

### XL439 Server dialogs and combat timing

Academy MP WP_SaberPositionUpdate uses sv_fps for held blade lead. Use the sum of absolute velocity components with a normalized direction and a 70-unit cap. Share the projected samples across authoritative and replay paths while keeping visual hilts and thrown sabers independent. Trace against solids before advancing the proxy. The synchronized setting does not set Q4 tick duration. Check a wall, a moving duel and reconciliation at different rates.

Release build, DLL 5399707EBFB9. The 215 retained model checks, 163 input checks, arena frame audit, saber sweep, combat policy, native BSP, Raven text and BSE math fixtures passed. The wider retained session gate stops at its existing connect.rui allowlist. Live matches and visual comparison remain pending.

### XL440 Classic list controls and actor feedback

Changes in the shared MP player entry points only record or consume presentation history. The saber decisions retain their existing owners, save fields and wire layout. See [the command and body checks](jkx-presentation-source-inventory.md#xl440-classic-list-controls-and-actor-feedback).

Release DLL D48A79471B46 matched the staged module. Passed 169 scrollbar checks, 215 retained model checks, combat policy, saber sweep, BSE math, BSP and Raven text fixtures. Live visual, sound and impaired-network checks remain pending.

### XL441 Feeder scrolling and Outcast flight

Normal exit requests a selectable saber unless weapon selection is locked. See [Outcast flight](jkx-player-source-inventory.md#xl441-feeder-scrolling-and-outcast-flight).

Release DLL B2E95702DBB1 matches the staged module. Passed 177 scrollbar and 215 retained model checks, Classic arena frame checks, combat policy, saber sweep, BSE math, BSP and Raven text fixtures. Live Vulkan, network and reload checks remain pending.

### XL442 Arena settings and actor feedback

Outcast and Academy MP LaunchSaberAttack route lunge, flip and leap through listener jump feedback. Academy adds aerial and wall launch decisions. Match jumpMoveTime to the accepted command for positive snapshot recovery. StartSpecial retains campaign playback. No wire additions. Check listener preferences, loss, replays and simultaneous attack cues. Rejected prediction and unmarked delayed hops need acceptance history. The saber rules and resource accounting retain their owners.

Release DLL B5BF76CF4321 matched the staged module. Passed 177 scrollbar and 215 retained model checks, the focused Classic layout assertions, combat policy, saber sweep, BSE math, BSP, Raven text and native Academy environment curve and waterfall fixtures. The broader UI gate stops on the existing connect.rui allowlist omission before the setup checks. Live playback and impaired replay remain pending.


### CL3 active contact decisions

The old twelve-ray sweep, synthetic quadrant helpers and aggregate attack window had only test callers. Check the consecutive-frame hilt gate in SubmitBlade and the arc increment and world, guard and endpoint exits in SampleMovingBlade. The hilt can advance at most 64 units per frame. Tip movement alone does not break history. Outcast flip power uses the playing clip and excludes the initial and final 300 ms. Other specials keep power while their pose plays.

M022 now follows ResolveGuardSP through AttackAgainstGuard and CanKnockAwaySP. Keep the original conditional draw in the caller. Academy MP recognizes the forward gesture before rejecting insufficient energy so the local warning can still flash. Fixtures cover the predicates and supplied roll values. Live feedback and random stream timing remain separate checks.

### CL7 contact and flight ownership

The shared controller checks lock distance for all four variants at entry. Only arena maintenance repeats this test for expiry. Holders may drop a hilt on campaign finishers. Both arena player paths require tournament or mutual duel for locks after Power Duel rejection. Keep the Academy NPC waiver separate (b0e0bdd2b8). Shared trace replay, recoil, return quadrants and launch speed no longer depend on Outcast damage policy. Both arenas use the thrown saber lifecycle (01e4f26721). Academy return velocity and timing remain distinct.

Only Outcast calls SaberJumpAttack inside SelectSaberSpecialMP. The cut conversion in 85f5846 bg_pmove.c lines 1224 and 1241 is commented out in Academy d71d53e8 lines 2583 and 2601. Academy requires a fresh attack. Preserve separate guards even where both games ultimately launch a cut (5f6d58beaf and 62a302064c).

### CL8 Academy hilt and strike ownership

EquippedSaber resolves the campaign player or the arena mp_sabers binding. KataJK3 chooses the fallback after the separate gesture and equipment gates. Compare d71d53e8 bg_pmove.cpp at 12279 and bg_saber.c at 3003. SaberMovePowerJK3 shares the base and matching special windows from bg_panimate.cpp at 514 and w_saber.c at 2859. Retain the distinct flip, dual spin startup, spin strength, roll, defense and default powers. See 90c80d4030, 6d6627bc1f and d6db5d2e4d.

### CL9 arena hilt separation

Academy owns partial ignition checks, the Force restriction on holstered hilts, flight sounds, smashing, deflection and knock-out. The shared SpinningHiltMP remains reachable from both games through PresentReturnPulse and the active flight presentation. Preserve the Outcast hand-distance branch and Academy returnDamage decision. The disarmed entity remains authoritative (01e4f26721).

### CL9 NPC blade ownership

Campaign mirror openings and arena attack intent now have independent Academy owners. Target lookup stays shared between multiplayer titles. Both Academy modes consume the hilt animation and taunt tables. The player gesture and animation dispatchers retain their Outcast fallback.

### CL10 arena target trace

Commit 1692aa07c6 moved the decision into the controller. After 403131d2ea the player wrapper only forwarded its four arguments. The player and NPC now call the controller directly. Both arenas keep the 128-unit rear obstruction test, Academy retains the paired 100-unit mirror tests, and Outcast's forward 200-unit trace remains separate. Check a teammate as first obstruction, an empty rear arc and an Academy NPC on each side.

### CL11 two-client contact

The [staged Outcast check](jkx-sourcemap-qualification.md#cl11-cleanup-qualification) reached 35 health. The first Academy capture skipped victim samples from frame 1390 to 1454 and from 1457 to 1592. Offline replay checked the uninterrupted server split history, same-life non-replay endpoints and both pain deliveries. Five Academy saber unit tests passed. No contact or health rule changed.

Two subsequent Academy runs produced no hits with force_allocation.rui open. The contact script now confirms that screen before driving the attacker. The final Vulkan --contact --academy-contact run on 72e89535afe5 reached 24 on authority and victim. The initial two hits spent 14 and 6 shield before a 9 health / 5 shield split. Largest baseline measured 3,352 of 4,096 bits.
