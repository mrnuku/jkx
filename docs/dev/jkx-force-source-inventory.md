# Outcast and JKX Force power function and variable crosswalk

## Classic Outcast multiplayer HUD

December 13 qualification. Two-client Pit MP FFA and impaired Duel rendered Classic and Stock, two scoreboard rows and scaled dials. The SP gauge fixture produced eight fresh Pit and Yavin1b captures. See [loopback evidence and open cases](jkx-mp-parity.md#loopback-evidence-december-13-2026).

The Classic scoreboard reads the native ranked and unranked lists, local highlight, ping and minutes. Team grouping uses session teams and carrier labels use native flag state. The tournament bracket and retail awards remain unqualified.

Native Q4 HUD publications feed Classic clocks, score gaps, respawn, chat, vote and frag rows. Source integration is partial. No extra snapshot fields. The Release module linked before live qualification.

Player presentation is partial. JK2MP uses the shared Outcast dials, predicted Force and style, sighted player labels, holdable icons and lock feedback. Release linked with LLVM 23.1.7. Live visibility and input still require qualification.

JK2MP dispatch now bypasses the campaign gate only for Classic presentation. The viewed multiplayer actor supplies replicated Force and style. Campaign message lights, datapad and boss state stay out of multiplayer. LLVM 23 Release module linked. Live overlay qualification pending.

Source audit. The campaign gate excludes JK2MP. Outcast health, armor, ammo ticks, stance images, seven power icons, selector strips, zoom and crosshair assets already exist. Match text, status icons and scoreboard ownership require separate MP paths. Preserve native announcements, font localization and input. Check presentation independently of weapon and Force simulation.

[JK2MP function crosswalk](jkx-jk2mp-crosswalk.md)

## Three-player DM rematch

After adding the three-spawn map declaration, --fanout at 150 ms, 10 ms jitter and 2% loss reached both targets for the first 50 ticks. The second player died on tick 50. The first received all 75 hits and finished at 12 HP. The caster and authority matched at 32,544–33,744 ms and 24 Force. All three peers released both shock overlays.

## Lightning victim death

Rank three started at 20,000 and 21,440 ms in the two impaired respawn cases. Both owners matched authority through 1,200 ms of casting with 24 Force left. At 100 ms delay the two clients cleared the overlay at 21,920 and 21,904 ms. At 150 ms they cleared it at 23,440 and 23,456 ms. Health can go negative on the final damage tick.

## Kick follow-through

A successful Force wall flip against another player produces one authoritative impact cue. The live 100 ms fixture entered BOTH_KNOCKDOWN1 and the 150 ms fixture retained standing movement.

## Rank-three Lightning projectile ownership

In JK2MP w_force.c ForceShootLightning, the area pass excludes an entity owned by the caster except WP_THERMAL. JKX now checks idProjectile::GetOwner and jkxThermalProjectile before applying damage to visible candidates. Lower ranks retain their single trace. The native policy fixture covers all four ownership and projectile-kind combinations. Eligibility still requires a damageable entity. The thermal exception alone cannot turn a non-damageable projectile into a target.

## Rank-three target enumeration

The three-client --fanout fixture verifies ForceShootLightning can strike two visible opponents on each active server tick. The two victims reached 25 HP on the same tick. The caster spent energy once per tick, independent of victim count. This covers the unobstructed damage path only.

## Lightning victim feedback

JK2MP w_force.c ForceLightningDamage renews electrifyTime to now + 800 ms only below 400 ms remaining. JKX applies this on the server after victim eligibility, including lethal hits. The local and remote victim use snapshot time independently of caster input replay. The CG_Player overlay and crackle reuse the SP presentation helper with a separate per-frame random stream. The separate one-in-three body hit cue remains unresolved. Outcast assets0.pk3 contains lightninghit1 through lightninghit3 MP3s but the source requests lightninghit.wav.

## JK2MP Lightning presentation

Retail ForceLightning in CODE-mp/game/w_force.c starts the body sound. CG_Player in cgame/cg_players.c uses the left hand and selects a wide effect above level two. JKX previously consumed the MP energy and set the gesture but only the SP player tick requested arcs. jkxMultiplayerPlayer::Present now uses the gesture clock and actual rank with the same hand and occlusion traces as SP. Release, respawn and entity destruction free the light. The victim electrifyTime refresh from ForceLightningDamage still needs MP presentation work. The damage definition’s electrocute key alone does not populate the MP player overlay.

## JK2MP Push during a saber lock

PushSaberLock supplies two pressure hits per rank. Client replay keeps pending pressure separate from authoritative hits and uses the existing impulse acknowledgement for rejection. The staged rank-three duel observed two 20-point costs, a 1500 ms cooldown each and one predicted break. Native checks exercise the intermediate snapshot with three hits remaining.

## JK2MP knockdown recovery

CODE-mp/game/w_force.c:4378–4418 resets zoom and advances expired knockdowns. A rank above one and nonzero vertical input take precedence over ForceThrow’s quickerGetup. UpdateKnockdown returns a single vertical launch of 300 for Force recovery or 200 for quick recovery. Ordinary recovery adds no velocity. JK2CombatPolicyTest checks equality at both deadlines, negative vertical input, rank-one denial and all three recovery durations.

## JK2MP reciprocal Grip

Raven w_force.c DoGripAction stops a victim's own active Grip on the first rank-two squeeze. jkxMultiplayerPlayer::DoGripAction already calls StopGrip on that victim. Two impaired Pit MP runs reversed the caster order. Only authority logged lift, damage and squeeze, and both participants spent 30 Force once each.

## JK2MP timed Speed and saber flight

WP_ForcePowersUpdate in CODE-mp/game/w_force.c:4738–4768 expires a power after its deadline and excludes saber flight from regeneration. SpeedActive now governs movement scale and cast eligibility. BeginMove clears expired Speed and gates recovery on flight.rank until catch. The same prediction state drives the server and local command replay. No new snapshot fields.

## JK2MP Pull disarm

ForceThrow in CODE-mp/game/w_force.c checks a non-team victim within 256 units, draws 1 through 10 and accepts 3/7/10 outcomes at ranks 1/2/3 unless an effective counter meets the attacking rank. ApplyThrow owns the server draw. Movement reduces a rank-three defense to two. The shared input path still predicts only the caster gesture and cost. Native policy checks cover roll boundaries, full counters and range.

## JK2MP Heal and Speed arbitration

Raven w_force.c ForceHeal and ForceSpeed use bg_pmove.c forcePowerNeeded. The shared JK2MP decisions debit 25 or 50 points on authority and replay. Only authority changes health. Speed cancellation is allowed strictly after 1,500 ms even with fewer than 50 points. Native fixtures cover health limits, insufficient energy and the cancellation boundary. Two-client --recovery exercises all three ranks under impairment. Server test rank overrides now reach the same selection and movement scale paths as authored ranks.

## JK2MP Grip retention and control

ForceGrip uses the initial 256-unit eye trace. DoGripAction follows the selected life. Ranks one and two require horizontal facing and line of sight, while rank three keeps the distance rule and steers toward the view target. The server schedules lift every 300 ms, damage every second and one 20/40 squeeze after three seconds. Native collision-aware flight uses the player hull with movement input cleared. The snapshot carries lift and victim slowdown separately. StopGrip clears the lift and handles the shorter Push escape cooldown. No SP state was added.

## Lightning release ordering

WP_ForcePowersUpdate checks the held button before WP_ForcePowerRun. Releasing immediately stops further drains and damage even with time remaining on the 500 ms deadline. Native tests cover release before expiry. The impaired rank-two fixture requires a burst shorter than 500 ms.

## JK2MP Lightning

WP_ForcePowerStart and ForcePowerRun map to RunLightning. The one-point activation cost precedes the 25-point sustain check. Only ranks two and three extend the burst while held. ForceShootLightning uses a 2048-unit trace from the multiplayer body origin or a rank-three 300-unit bounds, cone, PVS and visibility query. ForceLightningDamage applies server damage through a separate armor-eligible definition. Grip and Lightning use the retail held torso gesture. The isolated fixture feeds native command buttons through the cheat-gated in_forceProbe.

## JK2MP Push while locked

A valid Push inside a live saber lock spends 20 and sets a 1500 ms deadline. It bypasses the normal hand gesture and shove. The multiplayer player predicts the cost, while the paired controller applies the server pressure. The staged impaired contest consumed three rank-three requests without a normal Push.

## JK2MP resisted Push and Pull

Raven ForceThrow and CanCounterThrow map to jkxMultiplayerPlayer::ForceThrow, ApplyThrow and CanThrow. Rank one traces 512 units. Higher ranks check the 60 or 180 degree arc followed by the shared forward, bounds, PVS and sight checks. Command replay spends 20 and predicts hand and recovery deadlines. Only the server evaluates defense, Grip interruption and displacement. Moving costs one defense rank. Native checks cover partial resistance and the close knockdown boundary. Weapon stripping, projectile interactions, knockdown recovery and live Grip interruption remain open.

## JK2MP Mind Trick and trace space

Raven w_force.c ForceTelepathy uses a 256-unit aimed trace at rank one, the 512-unit half-width box at rank two and potentially visible clients at rank three. WP_ForcePowerStart sets 20, 25 and 30 second deadlines. JKX records the viewer mask and cancellation time with the predicted resources. The server validates each viewer lifetime and removes witnesses of recent danger individually. Q4 provides visibility sets and traces. Force Seeing, Ysalamiri and flag restrictions depend on future powers and game modes. The live test covers one opposing viewer. Multiple simultaneous viewers and reveal by firing still need gameplay evidence.

## JK2MP command ownership

Q4 transports impulses as EVENT_IMPULSE and held actions as button bits. The network player replays recorded impulses only before the server acknowledgement. At 100 ms configured latency speed activated and cancelled once on both sides (45 energy), rejecting a stop after 500 ms. The client replayed 3,487 movement ticks. The two-client Push probe spent 20 once and matched the displaced target position. Heal and other target effects remain unqualified. Push, pull, grip and mind trick start with the rank-one targeted path. Higher ranks, counter rules, target effects and cast animation parity remain open.

## Multiplayer prediction ownership

JK2MP bg_pmove.c:665 spends five energy on a 200 ms rank-one or 300 ms higher-rank interval. w_force.c:3671 is commented out. Avoid charging twice. Academy needs separate availability, duration and target rules. Rage, protect, absorb, team heal, team Force, drain and sight have no equivalent in the current Outcast player loadout.

Source review, 2026-12-08. Behavior was compared at JKX `4b56f3502` against local OpenJK `260c59c2` in the Outcast single-player configuration. JKX names and links below follow the refactored source. The retail enum contains eight general powers and three saber powers before the Academy-only section. JKX exposes seven selectable general powers and handles Jump through movement input. The enum ordinal, binding index, actor rank and selected-power string serve different purposes. [`forcePowers_t`](../../references/OpenJK/code/qcommon/q_shared.h#L762) · [`JK2_FORCE_BINDINGS`](../../src/game/Player.cpp#L112)

## Function crosswalk

Rows pair responsibilities. Multiple entries in one cell indicate split ownership. These are source findings. Existing runtime evidence is linked below.

| ID | Responsibility | Outcast SP | JKX | Relationship |
|---|---|---|---|---|
| F01 | Initialize ranks and resource | [`WP_InitForcePowers`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L8428) | [`FindJK2ForceBinding`](../../src/game/Player.cpp#L124), [`GetForcePower`](../../src/game/jkx/gamesys/ForceBindings.h#L14) | Distributed. JKX reads actor definitions and player keys. Binding-table lookup resolves input only. |
| F02 | Availability and usability | [`WP_ForcePowerAvailable`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7721), [`WP_ForcePowerUsable`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7741) | [`CanUseJK2Force`](../../src/game/Player.cpp#L172), [`TriggerJK2ForceBinding`](../../src/game/jkx/gamesys/PlayerForce.inl#L24), [`StartForcePower`](../../src/game/jkx/ai/Jedi.cpp#L3948) | Partial. Shared camera/life checks, rank, reserve and per-power exclusions live at different call sites. |
| F03 | Start, tick and stop | [`WP_ForcePowerStart`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7662), [`WP_ForcePowerRun`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7968), [`WP_ForcePowerStop`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7790), [`WP_ForcePowersUpdate`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L8324) | [`UpdateJK2ForceBinding`](../../src/game/jkx/gamesys/PlayerForce.inl#L66), [`StartForcePower`](../../src/game/jkx/ai/Jedi.cpp#L3948), [`UpdateForcePower`](../../src/game/jkx/ai/Jedi.cpp#L4132), [`EndForceChannel`](../../src/game/jkx/ai/Jedi.cpp#L4096) | Split by controller. EndForceChannel covers channelled NPC powers. It also releases the sound and target after an interrupted cast. |
| F04 | Spend and regenerate | [`WP_ForcePowerDrain`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7639), [`WP_ForcePowerRegenerate`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7615) | [`GetForcePower`](../../src/game/jkx/gamesys/ForceBindings.h#L14), [`GetForcePowerRegenDebounceTime`](../../src/game/Player.cpp#L133), [`UpdateForcePower`](../../src/game/jkx/ai/Jedi.cpp#L4132) | The player helpers are readers. The writes occur in player movement and the individual powers. Outcast explicitly exempts NPCs from ordinary power drain. |
| F05 | Heal | [`ForceHeal`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6583), [`WP_ForcePowerRun`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7968) | [`ForceHeal`](../../src/game/jkx/gamesys/PlayerForce.inl#L99), [`UpdateJK2ForceHeal`](../../src/game/jkx/gamesys/PlayerForce.inl#L135) | Heal starts a point budget, then ticks health and energy. Rank one holds a full-body meditation until interrupted or finished. |
| F06 | Speed | [`ForceSpeed`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6557) | [`ForceSpeed`](../../src/game/jkx/gamesys/PlayerForce.inl#L120), [`ForceSpeedScale`](../../src/game/jkx/weapon/ForceSpeed.h#L6), [`PlayerForceTimeScale`](../../src/game/jkx/weapon/ForceSpeed.h#L10), [`ForceMovementRate`](../../src/game/jkx/weapon/ForceSpeed.h#L17), [`StartForcePower`](../../src/game/jkx/ai/Jedi.cpp#L3948) | Activation, deadline calculation and native time/movement consumers have distinct owners. |
| F07 | Push and Pull | [`ForceThrow`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5605) | [`ForceThrow`](../../src/game/Player.cpp#L184), [`ApplyJK2ForceThrow`](../../src/game/Player.cpp#L148), [`ReceiveForceThrow`](../../src/game/jkx/ai/Jedi.cpp#L3879), [`ApplyThrowVelocity`](../../src/game/jkx/ai/Jedi.cpp#L3893), [`ThrowLooseTarget`](../../src/game/jkx/gamesys/ForceThrowLoose.inl#L32) | Shared retail decision split by caster and target type. Loose items, articulated corpses and severed limbs use native physics. |
| F08 | Throw resistance and knockdown | [`WP_ResistForcePush`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5431), [`WP_ForceKnockdown`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5491) | [`ResistJediThrow`](../../src/game/jkx/ai/Jedi.cpp#L3751), [`PlayerResistsThrow`](../../src/game/jkx/ai/Jedi.cpp#L3692), [`PlayThrowResistance`](../../src/game/jkx/ai/Jedi.cpp#L3815), [`ApplyThrowVelocity`](../../src/game/jkx/ai/Jedi.cpp#L3893) | Resistance decisions, pose and impulse are separate. A resistance pose alone does not establish a knockdown. |
| F09 | Mind Trick / Telepathy | [`ForceTelepathy`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6710), [`WP_CheckBreakControl`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6669) | [`ForceTelepathy`](../../src/game/jkx/gamesys/PlayerForce.inl#L280), [`ClearJK2MindTrick`](../../src/game/jkx/gamesys/PlayerForce.inl#L265), [`ResistMindTrick`](../../src/game/jkx/ai/Jedi.cpp#L5242) | Ranks one and two confuse, rank three can charm an armed enemy, and a distant surface can distract. Possession is a separate above-rank-three path. |
| F10 | Grip acquisition and maintenance | [`ForceGrip`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6894), [`WP_ForcePowerRun`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7968) | [`UpdateJK2ForceGrip`](../../src/game/jkx/gamesys/PlayerForce.inl#L180), [`StartForcePower`](../../src/game/jkx/ai/Jedi.cpp#L3948), [`UpdateForcePower`](../../src/game/jkx/ai/Jedi.cpp#L4132), [`StartGripHold`](../../src/game/jkx/weapon/ForceGrip.h#L19), [`UpdateGripHold`](../../src/game/jkx/weapon/ForceGrip.h#L49) | Input and tactical intent differ. The two casters share the positional hold on the victim. |
| F11 | Grip escape and release | [`WP_ForcePowerStop`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7790), [`WP_ForcePowerRun`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7968) | [`StopJK2ForceGrip`](../../src/game/jkx/gamesys/PlayerForce.inl#L166), [`RepelGrip`](../../src/game/jkx/ai/Jedi.cpp#L3635), [`BreakGrip`](../../src/game/jkx/ai/Jedi.cpp#L3655), [`ReleaseGripTarget`](../../src/game/jkx/ai/Jedi.cpp#L4080), [`ReleaseGripHold`](../../src/game/jkx/weapon/ForceGrip.h#L119) | Includes separate caster and victim state. The target reference alone cannot establish that the hold is active. |
| F12 | Lightning cast, targeting and damage | [`ForceLightning`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7112), [`ForceShootLightning`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7264), [`ForceLightningDamage`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7166) | [`UpdateJK2ForceLightning`](../../src/game/jkx/gamesys/PlayerForce.inl#L377), [`UpdateForcePower`](../../src/game/jkx/ai/Jedi.cpp#L4132), [`ShootNarrowLightning`](../../src/game/jkx/weapon/ForceLightning.h#L60), [`ShootWideLightning`](../../src/game/jkx/weapon/ForceLightning.h#L91), [`ForceLightningDamage`](../../src/game/jkx/weapon/ForceLightning.h#L21) | Player and NPC choose cast timing. Rank-sensitive traces and damage have narrower owners than the retail dispatcher. |
| F13 | Levitation and locomotion | [`PM_CheckJump`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L600), [`ForceJumpCharge`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7405), [`WP_GetVelocityForForceJump`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7440), [`ForceJump`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7510) | [`ExtendForceJump`](../../src/game/jkx/gamesys/ForceJump.inl#L79), [`SelectRisingPose`](../../src/game/jkx/gamesys/ForceJump.inl#L61), [`UpdateAcrobatics`](../../src/game/jkx/gamesys/ForceJump.inl#L141), [`LandFromJump`](../../src/game/jkx/gamesys/ForceJump.inl#L34) | Related paths, not four aliases. Player held ascent uses native velocity and support. The retail charged launch calculation is a separate operation. |
| F14 | Jedi power choice | [`Jedi_CombatDistance`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L768), [`Jedi_AttackDecide`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3500) | [`CombatDistance`](../../src/game/jkx/ai/Jedi.cpp#L5542), [`TryForcePower`](../../src/game/jkx/ai/Jedi.cpp#L3505), [`ForceTrace`](../../src/game/jkx/ai/Jedi.cpp#L3494), [`StartForcePower`](../../src/game/jkx/ai/Jedi.cpp#L3948) | Choice and visibility checks lead to a request. Cast acceptance and presentation are later steps. |
| F15 | Cast and victim presentation | [`CG_ForcePushBlur`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L3153) | [`ForceHandOrigin`](../../src/game/jkx/weapon/ForcePresentation.h#L24), [`DrawForceGlow`](../../src/game/jkx/weapon/ForcePresentation.h#L40), [`PresentForceGlow`](../../src/game/jkx/weapon/ForcePresentation.h#L82), [`PresentJK2ForceLightning`](../../src/game/jkx/gamesys/PlayerForce.inl#L417), [`PresentForceArc`](../../src/game/jkx/weapon/ForcePresentation.h#L138) | Blur maps to hand/body puffs. The lightning omni light is a JKX enhancement with its own lifetime. |
| F16 | Saber Throw, Defense and Offense | [`WP_SaberThrow`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4364), [`WP_SaberStartMissileBlockCheck`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4824), [`PM_WeaponLightsaber`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6704) | [`LaunchSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp#L753), [`UpdateThrownSaber`](../../src/game/jkx/ai/Jedi.cpp#L4445), [`SaberStartMissileBlockCheck`](../../src/game/jkx/ai/Jedi.cpp#L3332) | The three saber ranks are part of the retail power enum. See the saber report for move, lock, flight and contact owners. |

## Variable crosswalk

A quoted JKX key is part of an actor dictionary or a console interface. A C++ local can be renamed independently of saved keys, scripts, actor definitions and bindings. Deadlines below use milliseconds of game time.

| Retail state or input | JKX name and owner | Meaning and naming decision |
|---|---|---|
| [`forcePowersKnown`](../../references/OpenJK/code/qcommon/q_shared.h#L1838) | [`binding.powerLevelKey`](../../src/game/Player.cpp#L15625) | The binding field names the dictionary key; a positive value at that key unlocks the power. Keep the distinction between known and currently usable. |
| [`forcePowerLevel`](../../references/OpenJK/code/qcommon/q_shared.h#L1850) | [`force_grip_level`](../../src/game/Player.cpp#L118) | Per-power rank array versus named actor keys. NPC rank and saber style are separate concepts. |
| [`forcePowersActive`](../../references/OpenJK/code/qcommon/q_shared.h#L1650) | [`npc_force_channel`](../../src/game/jkx/ai/Jedi.cpp#L869) | Retail active bit set versus NPC channel identity plus tactical phase, target and deadlines. JKX permits other timed effects alongside the channel. |
| [`forcePower`](../../references/OpenJK/code/qcommon/q_shared.h#L1841) | [`forcePower`](../../src/game/jkx/gamesys/ForceBindings.h#L15) | Spendable points. The archived JKX cvar `selectedForcePower` stores the selected name (default `push`). Actor and transition dictionaries store numeric points in `forcePower`, defaulting to 100. The former jump-only fallback keys had no active writers. |
| [`forcePowerMax`](../../references/OpenJK/code/qcommon/q_shared.h#L1842) | [`JK2_FORCE_MAX_ENERGY`](../../src/game/jkx/gamesys/ForceBindings.h#L12) | Retail per-actor capacity versus JKX nominal capacity and an overcharge allowance. |
| [`forcePowerRegenDebounceTime`](../../references/OpenJK/code/qcommon/q_shared.h#L1843) | [`force_regen_at`](../../src/game/Player.cpp#L134) | Earliest regeneration time. Jedi also use npc_force_regen. Keep the player and NPC writers visible. |
| [`forcePowerDuration`](../../references/OpenJK/code/qcommon/q_shared.h#L1839) | [`force_speed_until`](../../src/game/jkx/gamesys/PlayerForce.inl#L130) | Per-power absolute deadline. Other examples are force_lightning_until and force_grip_end; none is a duration in milliseconds remaining. |
| [`forcePowerDebounce`](../../references/OpenJK/code/qcommon/q_shared.h#L1840) | [`force_lightning_tick`](../../src/game/jkx/gamesys/PlayerForce.inl#L392) | Per-power scheduling in retail; JKX separates damage ticks, input cooldowns and regeneration. lightningDebounce is a recast deadline. |
| [`forceGripEntityNum`](../../references/OpenJK/code/qcommon/q_shared.h#L1853) | [`force_grip_target`](../../src/game/jkx/gamesys/PlayerForce.inl#L225) | Caster-owned identity. JKX stores a generation-checked spawn ID; NPCs use npc_force_target. Retain the identity type. |
| [`forceGripOrg`](../../references/OpenJK/code/qcommon/q_shared.h#L1854) | [`force_grip_anchor`](../../src/game/jkx/weapon/ForceGrip.h#L21) | World-space target anchor. force_grip_velocity is instead a velocity on the victim. |
| [`ps.forceHealCount`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7674) | [`force_heal_remaining`](../../src/game/jkx/gamesys/PlayerForce.inl#L136) | Retail increments delivered points; JKX decrements remaining points. A straight rename reverses the meaning. |
| [`forceJumpZStart`](../../references/OpenJK/code/qcommon/q_shared.h#L1851) | [`jump_start_height`](../../src/game/jkx/gamesys/ForceJump.inl#L57) | Vertical takeoff reference. JKX projects the physics origin onto the gravity-relative up axis. |
| [`forceJumpCharge`](../../references/OpenJK/code/qcommon/q_shared.h#L1852) | [`jump_extend`](../../src/game/jkx/gamesys/ForceJump.inl#L58) | Retail charge accumulator versus a boolean allowing continued player ascent. There is no one-to-one field here. |
| [`NPC->confusionTime`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6839) | [`mind_trick_until`](../../src/game/jkx/gamesys/PlayerForce.inl#L339) | Victim deadline. The caster separately holds mind_trick_target. Charm and possession have additional state in Outcast. |
| [`ps.weaponTime`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1951) | [`force_weapon_until`](../../src/game/Player.cpp#L181) | Retail weapon timer has several owners. JKX key is an absolute Force gesture lockout. |
| [`forcePowerNeeded`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L126) | [`JK2_FORCE_SPEED_COST`](../../src/game/Player.cpp#L93) | Indexed default cost versus named policy constants. Keep activation costs separate from upkeep. |

### Local variables in rank-three Lightning

Instant-shot evasion is owned by [jkxJedi::DodgeEvasion](jkx-jedi-source-inventory.md#m099). Force Lightning and hitscan weapons both call this actor decision.

| Outcast local | JKX local | What the value measures |
|---|---|---|
| `self`, `traceEnt` | `caster`, `target` | The acting entity and one candidate from the area query. In this branch the candidate can be rejected before the visibility trace. |
| `ent_org`, `dir`, `dot` | `destination`, `direction`, `dot` | The target bounds center, normalized direction to it, and alignment with caster facing. The cone accepts a dot product of at least 0.5. |
| `v`, `dist` | `bounds.ShortestDistance( center )`, `distance` | Range to the nearest point of the bounds. Reuse the Q4 bounds operation. Measuring to `destination` instead would alter damage on large targets. |
| `center` | `center`, `hand` | The retail search starts at the actor origin. JKX offsets its search origin 24 units along gravity-relative up and traces visibility from the hand. Outcast’s standing hull extends 24 units below its actor origin; the native JKX player origin is at the feet. This offset reconstructs the standing caster’s retail origin. Retail also traces visibility from the hand. |

[Outcast hull bottom](../../references/OpenJK/codeJK2/game/bg_public.h#L51) · [Outcast wide Lightning](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7264) · [JKX wide Lightning](../../src/game/jkx/weapon/ForceLightning.h#L91)

## Naming decisions

| Candidate | Recommendation |
|---|---|
| `GetForcePower`, `GetForcePowerRegenDebounceTime` | The accessors read points and the absolute regeneration deadline, respectively. `ForcePowerDrain` and `ForcePowerRegenerate` imply mutations and belong on the writers. |
| `ForceHeal`, `ForceSpeed` | Separate player entry points own each activation. Both check cast eligibility and paired saber locks. |
| `ForceTelepathy` | `ForceTelepathy` is the retail gameplay term. Preserve the player-facing Mind Trick label, binding and localization. |
| `ForceThrow`, `ApplyJK2ForceThrow`, `ThrowLooseTarget` | The player dispatcher implements `ForceThrow`. Retain target-specific names for the application helpers. The boolean `pull` already matches retail. |
| `ForceLightningDamage`, `ShootNarrowLightning`, `ShootWideLightning` | `ForceLightningDamage` owns damage application. Keep the shape-qualified helpers; retail `ForceShootLightning` owns the choice between them. |
| `rank`, `energy`, `now`, `until`, `targetId` | Player Throw, Grip, Telepathy and Lightning use `powerLevel`. Grip and Telepathy identify the victim by `targetSpawnId`. Lightning stores its absolute deadline in `lightningEndTime`. Keep `energy` for the local points balance and `now` for sampled game time. |
| `PlayForceCue`, `ClearForceArc`, `forceArcHandle` | Keep native presentation and resource-lifetime names. A render handle is independent of the gameplay power and its cooldown. |

## Behavior findings and evidence

- **Power selection and points, staged Pit.** Cycling from Heal selected Speed at 100 points. Casting spent 50. A save/load restored the 50-point balance after an intervening edit to 9, with Speed selected. Regeneration returned the balance to 100; selecting Heal and casting raised health from 50 to 60.

- **After the action rename, staged Pit.** The Classic HUD centered Speed and the isolated config archived `selectedForcePower "speed"`. The Heal, Speed and save/load checks above passed again. Tavion resisted Mind Trick with 80 points left on the caster. Wide Lightning hit two forward targets on four ticks, taking both from 100 health to 84 while the rear control stayed at 100. In the third-party Push fixture the first run failed to establish its prerequisite saber lock. The rerun entered the lock and all three casts exercised the held-lock response.
- **Heal, verified in Pit.** With the saber equipped, rank one extinguished the blade and held `BOTH_FORCEHEAL_START` on torso and legs past the end of the clip. Movement interrupted Heal, both channels played `BOTH_FORCEHEAL_STOP`, then returned to standing. Rank three healed on the move-capable path without the meditation requirement. [Player cast](../../src/game/Player.cpp#L15703) · [Pose ownership](../../src/game/Player.cpp#L11225)
- **Telepathy, verified in Pit.** An armed stormtrooper changed sides for 50 points at rank three. The native leader and expiry survived save/load and cleared after 15 seconds. Casting rank two at a distant wall raised separate sound and sight alerts at the point of impact, both with radius 512. Tavion resisted a targeted cast. [Player cast](../../src/game/Player.cpp#L15891) · [Team and leader restoration](../../src/game/jkx/ai/NPC.cpp#L48) · [Runtime fixture](../../tools/tests/force_cast_runtime.py)
- **Telepathy responses and effects.** Jan and Luke now select their retail idle or combat response, subject to speech debounce and current speech. The export reads samples from the retail voice directories. The touch effect uses the animated organic eye or distant surface normal. Its native BSE emitter uses the retail whiteGlow image and distraction sound. Jan's staged response spent one point and played one line. Luke's retail voice bundle supplies neither the idle SOUND nor the combat COVER samples.
- **Rank-four control.** The retail cheat `setForceMindTrick 4` enables a 30-second camera and input transfer to an eligible enemy, including Jedi. Player movement and attack commands drive the possessed actor through its native collision and weapon. The player body remains vulnerable. The existing camera save record preserves the target and angles. The camera's saved entity dictionary holds its deadline. In the Pit fixture the stormtrooper moved and fired its E-11 while Kyle stayed in place. Reload restored both positions and the shot count. Jump, recast, victim death and timeout released control. Tavion ignited her saber and chained attacks on player input, then resumed her own AI and holstered the blade when released.
- **Deferred to campaign conversion.** The retail callbacks are `bespin_undercity/ugnaught_open_combustion_door`, `cairn_assembly/trickme`, and `doom_detention/officer_mindtricked`. Qualify each through its authored mission when that map is ported.
- **Lightning lifetime.** Previously reproduced in Pit2. A saber hit replaced Tavion’s cast with pain and left the audio loop alive. Commit `4b56f3502` cleans up the channel even after the pose changes. The copied quicksave and a fresh cast were checked before that commit. [`EndForceChannel`](../../src/game/jkx/ai/Jedi.cpp#L4096), [`UpdateForcePower`](../../src/game/jkx/ai/Jedi.cpp#L4132)
- Existing subsystem evidence covers [Grip lift and release](jkx-sp-parity.md#grip-lift-carry-and-release), [rank-three Lightning](jkx-sp-parity.md#rank-three-force-lightning-cone-and-damage), [Speed during saber combat](jkx-sp-parity.md#force-speed-during-saber-combat-on-pit) and [player jump and elevated landing](jkx-sp-parity.md#player-force-jump-and-elevated-landing). The [saber crosswalk](jkx-saber-source-inventory.md) indexes the three saber powers in greater detail. The [weapon crosswalk](jkx-weapon-source-inventory.md#shared-firing-path) identifies the shooter, muzzle and projectile owners on the other side of a missile interception.

## Definition indexes

These indexes enumerate definitions in the retail Force implementation block and the JKX dedicated Force helper files. The tables above link the additional entry points embedded in player, Jedi, movement and presentation code. This is a naming inventory, not a count of passed gameplay tests.

### Outcast gameplay

- **wp_saber.cpp** (25). [`WP_DropWeapon`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5353), [`WP_KnockdownTurret`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5407), [`WP_ResistForcePush`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5431), [`WP_ForceKnockdown`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5491), [`ForceThrow`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5605), [`ForceSpeed`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6557), [`ForceHeal`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6583), [`WP_CheckBreakControl`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6669), [`ForceTelepathy`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6710), [`ForceGrip`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6894), [`ForceLightning`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7112), [`ForceLightningDamage`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7166), [`ForceShootLightning`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7264), [`ForceJumpCharge`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7405), [`WP_GetVelocityForForceJump`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7440), [`ForceJump`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7510), [`WP_ForcePowerRegenerate`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7615), [`WP_ForcePowerDrain`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7639), [`WP_ForcePowerStart`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7662), [`WP_ForcePowerAvailable`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7721), [`WP_ForcePowerUsable`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7741), [`WP_ForcePowerStop`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7790), [`WP_ForcePowerRun`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7968), [`WP_ForcePowersUpdate`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L8324), [`WP_InitForcePowers`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L8428).

### JKX helper definitions

- **ForceJump.inl** (8). [`SetJumpPose`](../../src/game/jkx/gamesys/ForceJump.inl#L6), [`JumpCameraAllowsFlip`](../../src/game/jkx/gamesys/ForceJump.inl#L19), [`ForceLandingClip`](../../src/game/jkx/gamesys/ForceJump.inl#L24), [`LandFromJump`](../../src/game/jkx/gamesys/ForceJump.inl#L34), [`SelectRisingPose`](../../src/game/jkx/gamesys/ForceJump.inl#L61), [`ExtendForceJump`](../../src/game/jkx/gamesys/ForceJump.inl#L79), [`JumpTrace`](../../src/game/jkx/gamesys/ForceJump.inl#L135), [`UpdateAcrobatics`](../../src/game/jkx/gamesys/ForceJump.inl#L141).
- **ForceThrowLoose.inl** (3). [`IsLooseForceTarget`](../../src/game/jkx/gamesys/ForceThrowLoose.inl#L2), [`FindAimedLooseTarget`](../../src/game/jkx/gamesys/ForceThrowLoose.inl#L8), [`ThrowLooseTarget`](../../src/game/jkx/gamesys/ForceThrowLoose.inl#L32).
- **ForceGrip.h** (7). [`GripJoint`](../../src/game/jkx/weapon/ForceGrip.h#L9), [`StartGripHold`](../../src/game/jkx/weapon/ForceGrip.h#L19), [`GripVictimPose`](../../src/game/jkx/weapon/ForceGrip.h#L28), [`UpdateGripHold`](../../src/game/jkx/weapon/ForceGrip.h#L49), [`TurnGrippedNPC`](../../src/game/jkx/weapon/ForceGrip.h#L83), [`RecoverPlayerGripPose`](../../src/game/jkx/weapon/ForceGrip.h#L99), [`ReleaseGripHold`](../../src/game/jkx/weapon/ForceGrip.h#L119).
- **ForceLightning.h** (4). [`LightningHand`](../../src/game/jkx/weapon/ForceLightning.h#L11), [`ForceLightningDamage`](../../src/game/jkx/weapon/ForceLightning.h#L21), [`ShootNarrowLightning`](../../src/game/jkx/weapon/ForceLightning.h#L60), [`ShootWideLightning`](../../src/game/jkx/weapon/ForceLightning.h#L91).
- **ForceSpeed.h** (3). [`ForceSpeedScale`](../../src/game/jkx/weapon/ForceSpeed.h#L6), [`PlayerForceTimeScale`](../../src/game/jkx/weapon/ForceSpeed.h#L10), [`ForceMovementRate`](../../src/game/jkx/weapon/ForceSpeed.h#L17).
- **ForcePresentation.h** (8). [`PlayForceCue`](../../src/game/jkx/weapon/ForcePresentation.h#L5), [`FirstPersonForceView`](../../src/game/jkx/weapon/ForcePresentation.h#L20), [`ForceHandOrigin`](../../src/game/jkx/weapon/ForcePresentation.h#L24), [`ClearForceGlows`](../../src/game/jkx/weapon/ForcePresentation.h#L30), [`DrawForceGlow`](../../src/game/jkx/weapon/ForcePresentation.h#L40), [`PresentForceGlow`](../../src/game/jkx/weapon/ForcePresentation.h#L82), [`ClearForceArc`](../../src/game/jkx/weapon/ForcePresentation.h#L131), [`PresentForceArc`](../../src/game/jkx/weapon/ForcePresentation.h#L138).

PlayerForce.inl owns selected-power input and active updates in the Player.cpp translation unit. Grip target identifiers persist across frames. Activation and release continue to use the same event handlers and absolute deadlines.

## Academy comparison

Outcast [`WP_InitForcePowers`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L8428) and Academy [`WP_InitForcePowers`](../../references/OpenJK/code/game/wp_saber.cpp#L14386). Exclusive Academy powers include Protect, Absorb, Drain and Sight. Do not pass Academy masks to Outcast. Source review only.

### Academy initial ranks · 2026-12-12

The two builds of [q_shared.h](../../references/OpenJK/code/qcommon/q_shared.h) share the base Force ordering, then diverge under JK2_MODE. Player setup maps the authored fields by name rather than by table index. The Academy-only setters in [PlayerEvents.inl](../../src/game/jkx/sp/script/PlayerEvents.inl) accept rank zero for initialization only. Yavin1's runner successfully cleared absorb and restored saber throw rank one after reloading. The ordinary controls remain single-saber controls.

<!-- variants -->
## Decision ownership

See [ownership rules and totals](jkx-parity.md#decision-ownership). Follow each responsibility to its source and evidence. A dash indicates exclusion.

| Responsibility | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---|---|---|---|
| [force.absorb](jkx-parity.md#forceabsorb) | — | Missing | Unresolved | Unresolved |
| [force.button](jkx-parity.md#forcebutton) | Unresolved | — | Unresolved | — |
| [force.cast-glow](jkx-parity.md#forcecast-glow) | JKX | Unresolved | Unresolved | Unresolved |
| [force.charged-jump](jkx-parity.md#forcecharged-jump) | Unresolved | Unresolved | Unresolved | Unresolved |
| [force.counter](jkx-parity.md#forcecounter) | JKX | JKX | Unresolved | Unresolved |
| [force.dispatch](jkx-parity.md#forcedispatch) | — | JKX | — | Unresolved |
| [force.drain](jkx-parity.md#forcedrain) | — | Missing | Unresolved | Unresolved |
| [force.eligibility](jkx-parity.md#forceeligibility) | JKX | JKX | Unresolved | Unresolved |
| [force.grip](jkx-parity.md#forcegrip) | JKX | JKX | Unresolved | Unresolved |
| [force.heal](jkx-parity.md#forceheal) | JKX | restore JKX, limits Unresolved | Unresolved | Unresolved |
| [force.initial](jkx-parity.md#forceinitial) | JKX | JKX | Unresolved | Unresolved |
| [force.lifecycle](jkx-parity.md#forcelifecycle) | JKX | JKX | Unresolved | Unresolved |
| [force.lightning](jkx-parity.md#forcelightning) | JKX | JKX | Unresolved | Unresolved |
| [force.protect](jkx-parity.md#forceprotect) | — | Missing | Unresolved | Unresolved |
| [force.rage](jkx-parity.md#forcerage) | — | Missing | Unresolved | Unresolved |
| [force.reserve](jkx-parity.md#forcereserve) | JKX | JKX | Unresolved | Unresolved |
| [force.seeing](jkx-parity.md#forceseeing) | — | Missing | Unresolved | Unresolved |
| [force.speed](jkx-parity.md#forcespeed) | duration JKX, cancel Unresolved, expiry Unresolved | JKX | Unresolved | Unresolved |
| [force.team-energy](jkx-parity.md#forceteam-energy) | — | Missing | — | Unresolved |
| [force.team-heal](jkx-parity.md#forceteam-heal) | — | Missing | — | Unresolved |
| [force.throw](jkx-parity.md#forcethrow) | JKX | JKX | Unresolved | Unresolved |
| [force.trick](jkx-parity.md#forcetrick) | rank JKX, cancel Unresolved, counters JKX | JKX | Unresolved | Unresolved |

### Academy ownership planning

Unlisted applicable plans remain undecided. Forecasts add no coverage.

## Four-way source candidates

Exact leaf names from citations, entry points and four-way matches. Body compares retail tokens across populated columns only. The JKX column includes resident SDK definitions. A dash means no same-name hit. Read the ownership findings above for split functions. All candidates remain unresolved unless reviewed explicitly. See [mode findings](jkx-mp-parity.md).

| Function | JK2SP | JK2MP | JK3SP | JK3MP | JKX / SDK | Body |
|---|---|---|---|---|---|---|
| `CG_ForcePushBlur` | [cg_players.cpp L3153](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L3153) | [cg_players.c L2996](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_players.c#L2996) | [cg_players.cpp L4159](../../references/OpenJK/code/cgame/cg_players.cpp#L4159) | [cg_players.c L4835](../../references/OpenJK/codemp/cgame/cg_players.c#L4835) | - | different tokens |
| `ForceGrip` | [wp_saber.cpp L6894](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6894) | [w_force.c L1221](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1221) | [wp_saber.cpp L10516](../../references/OpenJK/code/game/wp_saber.cpp#L10516) | [w_force.c L1374](../../references/OpenJK/codemp/game/w_force.c#L1374) | [Player.cpp L2240](../../src/game/jkx/mp/Player.cpp#L2240) | different tokens |
| `ForceHeal` | [wp_saber.cpp L6583](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6583) | [w_force.c L936](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L936) | [wp_saber.cpp L10196](../../references/OpenJK/code/game/wp_saber.cpp#L10196) | [w_force.c L1087](../../references/OpenJK/codemp/game/w_force.c#L1087) | [PlayerForce.inl L99](../../src/game/jkx/gamesys/PlayerForce.inl#L99), [ForcePowers.h L32](../../src/game/jkx/jk2mp/ForcePowers.h#L32) | different tokens |
| `ForceJump` | [wp_saber.cpp L7510](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7510) | [w_force.c L2118](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2118) | [wp_saber.cpp L12415](../../references/OpenJK/code/game/wp_saber.cpp#L12415) | [w_force.c L2316](../../references/OpenJK/codemp/game/w_force.c#L2316) | - | different tokens |
| `ForceJumpCharge` | [wp_saber.cpp L7405](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7405) | [w_force.c L1973](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1973) | [wp_saber.cpp L12310](../../references/OpenJK/code/game/wp_saber.cpp#L12310) | [w_force.c L2171](../../references/OpenJK/codemp/game/w_force.c#L2171) | - | different tokens |
| `ForceLightning` | [wp_saber.cpp L7112](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7112) | [w_force.c L1458](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1458) | [wp_saber.cpp L10910](../../references/OpenJK/code/game/wp_saber.cpp#L10910) | [w_force.c L1628](../../references/OpenJK/codemp/game/w_force.c#L1628) | - | different tokens |
| `ForceLightningDamage` | [wp_saber.cpp L7166](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7166) | [w_force.c L1497](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1497) | [wp_saber.cpp L10983](../../references/OpenJK/code/game/wp_saber.cpp#L10983) | [w_force.c L1666](../../references/OpenJK/codemp/game/w_force.c#L1666) | [Player.cpp L2380](../../src/game/jkx/mp/Player.cpp#L2380), [ForceLightning.h L21](../../src/game/jkx/weapon/ForceLightning.h#L21) | different tokens |
| `ForceShootLightning` | [wp_saber.cpp L7264](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7264) | [w_force.c L1556](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1556) | [wp_saber.cpp L11156](../../references/OpenJK/code/game/wp_saber.cpp#L11156) | [w_force.c L1756](../../references/OpenJK/codemp/game/w_force.c#L1756) | [Player.cpp L2412](../../src/game/jkx/mp/Player.cpp#L2412) | different tokens |
| `ForceSpeed` | [wp_saber.cpp L6557](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6557) | [w_force.c L1283](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1283) | [wp_saber.cpp L10049](../../references/OpenJK/code/game/wp_saber.cpp#L10049) | [w_force.c L1447](../../references/OpenJK/codemp/game/w_force.c#L1447) | [PlayerForce.inl L120](../../src/game/jkx/gamesys/PlayerForce.inl#L120), [ForcePowers.h L48](../../src/game/jkx/jk2mp/ForcePowers.h#L48) | different tokens |
| `ForceTelepathy` | [wp_saber.cpp L6710](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6710) | [w_force.c L2223](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2223) | [wp_saber.cpp L10309](../../references/OpenJK/code/game/wp_saber.cpp#L10309) | [w_force.c L2581](../../references/OpenJK/codemp/game/w_force.c#L2581) | [PlayerForce.inl L280](../../src/game/jkx/gamesys/PlayerForce.inl#L280), [Player.cpp L2120](../../src/game/jkx/mp/Player.cpp#L2120) | different tokens |
| `ForceThrow` | [wp_saber.cpp L5605](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5605) | [w_force.c L2531](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2531) | [wp_saber.cpp L8945](../../references/OpenJK/code/game/wp_saber.cpp#L8945) | [w_force.c L2914](../../references/OpenJK/codemp/game/w_force.c#L2914) | [Player.cpp L1876](../../src/game/jkx/mp/Player.cpp#L1876), [Player.cpp L184](../../src/game/Player.cpp#L184) | different tokens |
| `Jedi_AttackDecide` | [AI_Jedi.cpp L3500](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3500) | - | [AI_Jedi.cpp L5252](../../references/OpenJK/code/game/AI_Jedi.cpp#L5252) | [NPC_AI_Jedi.c L4289](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4289) | - | different tokens |
| `Jedi_CombatDistance` | [AI_Jedi.cpp L768](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L768) | - | [AI_Jedi.cpp L1351](../../references/OpenJK/code/game/AI_Jedi.cpp#L1351) | [NPC_AI_Jedi.c L1418](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1418) | - | different tokens |
| `PM_CheckJump` | [bg_pmove.cpp L600](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L600) | [bg_pmove.c L630](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L630) | [bg_pmove.cpp L1062](../../references/OpenJK/code/game/bg_pmove.cpp#L1062) | [bg_pmove.c L1757](../../references/OpenJK/codemp/game/bg_pmove.c#L1757) | - | different tokens |
| `PM_WeaponLightsaber` | [bg_pmove.cpp L6704](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6704) | [bg_saber.c L1143](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L1143) | [bg_pmove.cpp L11916](../../references/OpenJK/code/game/bg_pmove.cpp#L11916) | [bg_saber.c L2777](../../references/OpenJK/codemp/game/bg_saber.c#L2777) | - | different tokens |
| `WP_CheckBreakControl` | [wp_saber.cpp L6669](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6669) | - | [wp_saber.cpp L10267](../../references/OpenJK/code/game/wp_saber.cpp#L10267) | - | - | same tokens |
| `WP_DropWeapon` | [wp_saber.cpp L5353](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5353) | - | [wp_saber.cpp L8239](../../references/OpenJK/code/game/wp_saber.cpp#L8239) | - | - | different tokens |
| `WP_ForceKnockdown` | [wp_saber.cpp L5491](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5491) | - | [wp_saber.cpp L8495](../../references/OpenJK/code/game/wp_saber.cpp#L8495) | - | - | different tokens |
| `WP_ForcePowerAvailable` | [wp_saber.cpp L7721](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7721) | [w_force.c L567](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L567) | [wp_saber.cpp L12797](../../references/OpenJK/code/game/wp_saber.cpp#L12797) | [w_force.c L620](../../references/OpenJK/codemp/game/w_force.c#L620) | - | different tokens |
| `WP_ForcePowerDrain` | [wp_saber.cpp L7639](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7639) | - | [wp_saber.cpp L12637](../../references/OpenJK/code/game/wp_saber.cpp#L12637) | - | - | same tokens |
| `WP_ForcePowerRegenerate` | [wp_saber.cpp L7615](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7615) | [w_force.c L706](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L706) | [wp_saber.cpp L12613](../../references/OpenJK/code/game/wp_saber.cpp#L12613) | [w_force.c L850](../../references/OpenJK/codemp/game/w_force.c#L850) | - | different tokens |
| `WP_ForcePowerRun` | [wp_saber.cpp L7968](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7968) | [w_force.c L3605](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L3605) | [wp_saber.cpp L13343](../../references/OpenJK/code/game/wp_saber.cpp#L13343) | [w_force.c L4135](../../references/OpenJK/codemp/game/w_force.c#L4135) | - | ambiguous |
| `WP_ForcePowerStart` | [wp_saber.cpp L7662](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7662) | [w_force.c L727](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L727) | [wp_saber.cpp L12660](../../references/OpenJK/code/game/wp_saber.cpp#L12660) | [w_force.c L872](../../references/OpenJK/codemp/game/w_force.c#L872) | - | different tokens |
| `WP_ForcePowerStop` | [wp_saber.cpp L7790](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7790) | [w_force.c L3152](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L3152) | [wp_saber.cpp L12964](../../references/OpenJK/code/game/wp_saber.cpp#L12964) | [w_force.c L3679](../../references/OpenJK/codemp/game/w_force.c#L3679) | - | ambiguous |
| `WP_ForcePowerUsable` | [wp_saber.cpp L7741](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7741) | [w_force.c L601](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L601) | [wp_saber.cpp L12818](../../references/OpenJK/code/game/wp_saber.cpp#L12818) | [w_force.c L659](../../references/OpenJK/codemp/game/w_force.c#L659) | - | different tokens |
| `WP_ForcePowersUpdate` | [wp_saber.cpp L8324](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L8324) | [w_force.c L4310](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L4310) | [wp_saber.cpp L14246](../../references/OpenJK/code/game/wp_saber.cpp#L14246) | [w_force.c L4969](../../references/OpenJK/codemp/game/w_force.c#L4969) | - | ambiguous |
| `WP_GetVelocityForForceJump` | [wp_saber.cpp L7440](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7440) | [w_force.c L2033](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2033) | [wp_saber.cpp L12345](../../references/OpenJK/code/game/wp_saber.cpp#L12345) | [w_force.c L2231](../../references/OpenJK/codemp/game/w_force.c#L2231) | - | different tokens |
| `WP_InitForcePowers` | [wp_saber.cpp L8428](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L8428) | [w_force.c L139](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L139) | [wp_saber.cpp L14386](../../references/OpenJK/code/game/wp_saber.cpp#L14386) | [w_force.c L158](../../references/OpenJK/codemp/game/w_force.c#L158) | - | different tokens |
| `WP_KnockdownTurret` | [wp_saber.cpp L5407](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5407) | - | [wp_saber.cpp L8296](../../references/OpenJK/code/game/wp_saber.cpp#L8296) | - | - | same tokens |
| `WP_ResistForcePush` | [wp_saber.cpp L5431](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5431) | - | [wp_saber.cpp L8409](../../references/OpenJK/code/game/wp_saber.cpp#L8409) | [NPC_AI_Jedi.c L223](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L223) | - | different tokens |
| `WP_SaberStartMissileBlockCheck` | [wp_saber.cpp L4824](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4824) | - | [wp_saber.cpp L7392](../../references/OpenJK/code/game/wp_saber.cpp#L7392) | [w_saber.c L5456](../../references/OpenJK/codemp/game/w_saber.c#L5456) | - | different tokens |
| `WP_SaberThrow` | [wp_saber.cpp L4364](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4364) | - | [wp_saber.cpp L6986](../../references/OpenJK/code/game/wp_saber.cpp#L6986) | - | - | different tokens |
