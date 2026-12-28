# Outcast and JKX Force power function and variable crosswalk

## L4 arena Force ownership

Both arena players predict RunLightning in mp/HeldForce.h. Activation drains
before the reserve check and holding above rank one renews through the exact
deadline (`e262cb790`, `d89c0585a`). The server routes hits. ElectrifyTime
also serves Academy NPCs and only refreshes below 400 ms remaining.
Keep recipient immunity and two-handed damage at their existing guards.

Both w_force.c paths apply rank, resistance, distance and a 16 minimum
in ThrowSpeed (mp/Throw.h). Player and Academy AI pass different defenses
(`2ace422779`, `72ce1f7569`). Outcast requires rank three and a weaker
defense within 128 units. Academy separately tests seating and rank difference.
G_Throw mass scaling and hold time in force/ThrowImpulse.h also serve
Academy arena NPCs (`60f881dea`). Preserve the historical SP suffixes,
caller gravity, knockdown and recovery. No JK2MP mass rule is inferred.

## Q6 reverse decision review

For `force.lifecycle`, `51804b07f` changed the Lightning loop in
[`StartForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::StartForcePower").
JK2SP and JK3SP still share the Jedi cast owner. Autonomous requests
from `TryForcePower` and direct counters pass through the same rank,
hold and channel checks. Only Lightning above rank one starts the
powerup-channel loop. The caster's title selects the
`weapons/force/lightning2.wav` bank. This leaves MP casting and
the victim's [shock feedback](jkx-presentation-source-inventory.md#q6-reverse-decision-review) separate.

## Classic Outcast multiplayer HUD

December 13 qualification. Two-client Pit MP FFA and impaired Duel rendered Classic and Stock, two scoreboard rows and scaled dials. The SP gauge fixture produced eight fresh Pit and Yavin1b captures. See [loopback evidence and open cases](jkx-mp-sourcemap.md#loopback-evidence-december-13-2026).

The Classic scoreboard reads the native ranked and unranked lists, local highlight, ping and minutes. Team grouping uses session teams and carrier labels use native flag state. The tournament bracket and retail awards remain unqualified.

Native Q4 HUD publications feed Classic clocks, score gaps, respawn, chat, vote and frag rows. Source integration is partial. No extra snapshot fields. The Release module linked before live qualification.

Player presentation is partial. JK2MP uses the shared Outcast dials, predicted Force and style, sighted player labels, holdable icons and lock feedback. Release linked with LLVM 23.1.7. Live visibility and input still require qualification.

JK2MP dispatch now bypasses the campaign gate only for Classic presentation. The viewed multiplayer actor supplies replicated Force and style. Campaign message lights, datapad and boss state stay out of multiplayer. LLVM 23 Release module linked. Live overlay qualification pending.

Source audit. The campaign gate excludes JK2MP. Outcast health, armor, ammo ticks, stance images, seven power icons, selector strips, zoom and crosshair assets already exist. Match text, status icons and scoreboard ownership require separate MP paths. Preserve native announcements, font localization and input. Check presentation independently of weapon and Force simulation.

[JK2MP function crosswalk](../../tools/jkx/jk2mp_crosswalk.txt)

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

Source review, 2026-12-08. Behavior was compared at JKX `4b56f3502` against local OpenJK `260c59c2` in the Outcast single-player configuration. JKX names and links below follow the refactored source. The retail enum contains eight general powers and three saber powers before the Academy-only section. JKX exposes seven selectable general powers and handles Jump through movement input. The enum ordinal, binding index, actor rank and selected-power string serve different purposes. [`forcePowers_t`](../../references/OpenJK/code/qcommon/q_shared.h#L762) · [`JK2_FORCE_BINDINGS`](../../src/game/Player.cpp)

## Function crosswalk

Rows pair responsibilities. Multiple entries in one cell indicate split ownership. These are source findings. Existing runtime evidence is linked below.

| ID | Responsibility | Outcast SP | JKX | Relationship |
|---|---|---|---|---|
| F01 | Initialize ranks and resource | [`WP_InitForcePowers`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L8428) | [`FindForceBinding`](../../src/game/jkx/gamesys/ForceBindings.h "FindForceBinding"), [`GetForcePower`](../../src/game/jkx/gamesys/ForceBindings.h "GetForcePower") | Distributed. JKX reads actor definitions and player keys. Binding-table lookup resolves input only. |
| F02 | Availability and usability | [`WP_ForcePowerAvailable`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7721), [`WP_ForcePowerUsable`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7741) | [`CanUseJK2Force`](../../src/game/jkx/sp/force/Throw.inl "CanUseJK2Force"), [`TriggerJK2ForceBinding`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::TriggerJK2ForceBinding"), [`StartForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::StartForcePower") | Partial. Shared camera/life checks, rank, reserve and per-power exclusions live at different call sites. |
| F03 | Start, tick and stop | [`WP_ForcePowerStart`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7662), [`WP_ForcePowerRun`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7968), [`WP_ForcePowerStop`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7790), [`WP_ForcePowersUpdate`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L8324) | [`UpdateJK2ForceBinding`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::UpdateJK2ForceBinding"), [`StartForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::StartForcePower"), [`UpdateForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateForcePower"), [`EndForceChannel`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::EndForceChannel") | Split by controller. EndForceChannel covers channelled NPC powers. It also releases the sound and target after an interrupted cast. |
| F04 | Spend and regenerate | [`WP_ForcePowerDrain`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7639), [`WP_ForcePowerRegenerate`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7615) | [`GetForcePower`](../../src/game/jkx/gamesys/ForceBindings.h "GetForcePower"), [`GetForcePowerRegenDebounceTime`](../../src/game/Player.cpp "GetForcePowerRegenDebounceTime"), [`UpdateForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateForcePower") | The player helpers are readers. The writes occur in player movement and the individual powers. Outcast explicitly exempts NPCs from ordinary power drain. |
| F05 | Heal | [`ForceHeal`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6583), [`WP_ForcePowerRun`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7968) | [`ForceHeal`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::ForceHeal"), [`UpdateJK2ForceHeal`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::UpdateJK2ForceHeal") | Heal starts a point budget, then ticks health and energy. Rank one holds a full-body meditation until interrupted or finished. |
| F06 | Speed | [`ForceSpeed`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6557) | [`ForceSpeed`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::ForceSpeed"), [`ForceSpeedScale`](../../src/game/jkx/force/Speed.h "ForceSpeedScale"), [`PlayerForceTimeScale`](../../src/game/jkx/weapon/ForceSpeed.h "PlayerForceTimeScale"), [`ForceMovementRate`](../../src/game/jkx/weapon/ForceSpeed.h "ForceMovementRate"), [`StartForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::StartForcePower") | Activation, deadline calculation and native time/movement consumers have distinct owners. |
| F07 | Push and Pull | [`ForceThrow`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5605) | [`ForceThrow`](../../src/game/jkx/sp/force/Throw.inl "ForceThrow"), [`ApplyForceThrow`](../../src/game/jkx/sp/force/Throw.inl "ApplyForceThrow"), [`ReceiveForceThrow`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReceiveForceThrow"), [`ApplyThrowVelocity`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ApplyThrowVelocity"), [`ThrowLooseTarget`](../../src/game/jkx/sp/gamesys/ForceThrowLoose.inl "ThrowLooseTarget") | Shared retail decision split by caster and target type. Loose items, articulated corpses and severed limbs use native physics. |
| F08 | Throw resistance and knockdown | [`WP_ResistForcePush`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5431), [`WP_ForceKnockdown`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5491) | [`ResistJediThrow`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ResistJediThrow"), [`PlayerResistsThrow`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayerResistsThrow"), [`PlayThrowResistance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayThrowResistance"), [`ApplyThrowVelocity`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ApplyThrowVelocity") | Resistance decisions, pose and impulse are separate. A resistance pose alone does not establish a knockdown. |
| F09 | Mind Trick / Telepathy | [`ForceTelepathy`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6710), [`WP_CheckBreakControl`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6669) | [`ForceTelepathy`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::ForceTelepathy"), [`ClearJK2MindTrick`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::ClearJK2MindTrick"), [`ResistMindTrick`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ResistMindTrick") | Ranks one and two confuse, rank three can charm an armed enemy, and a distant surface can distract. Possession is a separate above-rank-three path. |
| F10 | Grip acquisition and maintenance | [`ForceGrip`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6894), [`WP_ForcePowerRun`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7968) | [`UpdateJK2ForceGrip`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::UpdateJK2ForceGrip"), [`StartForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::StartForcePower"), [`UpdateForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateForcePower"), [`StartGripHold`](../../src/game/jkx/sp/weapon/ForceGrip.h "StartGripHold"), [`UpdateGripHold`](../../src/game/jkx/sp/weapon/ForceGrip.h "UpdateGripHold") | Input and tactical intent differ. The two casters share the positional hold on the victim. |
| F11 | Grip escape and release | [`WP_ForcePowerStop`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7790), [`WP_ForcePowerRun`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7968) | [`StopJK2ForceGrip`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::StopJK2ForceGrip"), [`RepelGrip`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RepelGrip"), [`BreakGrip`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::BreakGrip"), [`ReleaseGripTarget`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReleaseGripTarget"), [`ReleaseGripHold`](../../src/game/jkx/sp/weapon/ForceGrip.h "ReleaseGripHold") | Includes separate caster and victim state. The target reference alone cannot establish that the hold is active. |
| F12 | Lightning cast, targeting and damage | [`ForceLightning`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7112), [`ForceShootLightning`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7264), [`ForceLightningDamage`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7166) | [`UpdateJK2ForceLightning`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::UpdateJK2ForceLightning"), [`UpdateForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateForcePower"), [`ShootNarrowLightning`](../../src/game/jkx/sp/weapon/ForceLightning.h "ShootNarrowLightning"), [`ShootWideLightning`](../../src/game/jkx/sp/weapon/ForceLightning.h "ShootWideLightning"), [`ForceLightningDamage`](../../src/game/jkx/sp/weapon/ForceLightning.h "ForceLightningDamage") | Player and NPC choose cast timing. Rank-sensitive traces and damage have narrower owners than the retail dispatcher. |
| F13 | Levitation and locomotion | [`PM_CheckJump`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L600), [`ForceJumpCharge`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7405), [`WP_GetVelocityForForceJump`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7440), [`ForceJump`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7510) | [`ExtendForceJump`](../../src/game/jkx/sp/ForceJump.inl "ExtendForceJump"), [`SelectRisingPose`](../../src/game/jkx/sp/ForceJump.inl "SelectRisingPose"), [`UpdateAcrobatics`](../../src/game/jkx/sp/ForceJump.inl "UpdateAcrobatics"), [`LandFromJump`](../../src/game/jkx/sp/ForceJump.inl "LandFromJump") | Related paths, not four aliases. Player held ascent uses native velocity and support. The retail charged launch calculation is a separate operation. |
| F14 | Jedi power choice | [`Jedi_CombatDistance`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L768), [`Jedi_AttackDecide`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3500) | [`CombatDistance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CombatDistance"), [`TryForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TryForcePower"), [`ForceTrace`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ForceTrace"), [`StartForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::StartForcePower") | Choice and visibility checks lead to a request. Cast acceptance and presentation are later steps. |
| F15 | Cast and victim presentation | [`CG_ForcePushBlur`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L3153) | [`ForceHandOrigin`](../../src/game/jkx/weapon/ForcePresentation.h "ForceHandOrigin"), [`DrawForceGlows`](../../src/game/jkx/weapon/ForcePresentation.h "DrawForceGlows"), [`PresentForceGlow`](../../src/game/jkx/weapon/ForcePresentation.h "PresentForceGlow"), [`PresentJK2ForceLightning`](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::PresentJK2ForceLightning"), [`PresentForceArc`](../../src/game/jkx/weapon/ForcePresentation.h "PresentForceArc") | Blur maps to hand/body puffs. The lightning omni light is a JKX enhancement with its own lifetime. |
| F16 | Saber Throw, Defense and Offense | [`WP_SaberThrow`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4364), [`WP_SaberStartMissileBlockCheck`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4824), [`PM_WeaponLightsaber`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6704) | [`LaunchSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::LaunchSaber"), [`UpdateThrownSaber`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateThrownSaber"), [`SaberStartMissileBlockCheck`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberStartMissileBlockCheck") | The three saber ranks are part of the retail power enum. See the saber report for move, lock, flight and contact owners. |

## Variable crosswalk

A quoted JKX key is part of an actor dictionary or a console interface. A C++ local can be renamed independently of saved keys, scripts, actor definitions and bindings. Deadlines below use milliseconds of game time.

| Retail state or input | JKX name and owner | Meaning and naming decision |
|---|---|---|
| [`forcePowersKnown`](../../references/OpenJK/code/qcommon/q_shared.h#L1838) | [`binding.powerLevelKey`](../../src/game/Player.cpp) | The binding field names the dictionary key; a positive value at that key unlocks the power. Keep the distinction between known and currently usable. |
| [`forcePowerLevel`](../../references/OpenJK/code/qcommon/q_shared.h#L1850) | [`force_grip_level`](../../src/game/Player.cpp) | Per-power rank array versus named actor keys. NPC rank and saber style are separate concepts. |
| [`forcePowersActive`](../../references/OpenJK/code/qcommon/q_shared.h#L1650) | [`npc_force_channel`](../../src/game/jkx/ai/Jedi.cpp) | Retail active bit set versus NPC channel identity plus tactical phase, target and deadlines. JKX permits other timed effects alongside the channel. |
| [`forcePower`](../../references/OpenJK/code/qcommon/q_shared.h#L1841) | [`forcePower`](../../src/game/jkx/gamesys/ForceBindings.h) | Spendable points. The archived JKX cvar `selectedForcePower` stores the selected name (default `push`). Actor and transition dictionaries store numeric points in `forcePower`, defaulting to 100. The former jump-only fallback keys had no active writers. |
| [`forcePowerMax`](../../references/OpenJK/code/qcommon/q_shared.h#L1842) | [`JK2_FORCE_MAX_ENERGY`](../../src/game/jkx/gamesys/ForceBindings.h) | Retail per-actor capacity versus JKX nominal capacity and an overcharge allowance. |
| [`forcePowerRegenDebounceTime`](../../references/OpenJK/code/qcommon/q_shared.h#L1843) | [`force_regen_at`](../../src/game/Player.cpp) | Earliest regeneration time. Jedi also use npc_force_regen. Keep the player and NPC writers visible. |
| [`forcePowerDuration`](../../references/OpenJK/code/qcommon/q_shared.h#L1839) | [`force_speed_until`](../../src/game/jkx/gamesys/PlayerForce.inl) | Per-power absolute deadline. Other examples are force_lightning_until and force_grip_end; none is a duration in milliseconds remaining. |
| [`forcePowerDebounce`](../../references/OpenJK/code/qcommon/q_shared.h#L1840) | [`force_lightning_tick`](../../src/game/jkx/gamesys/PlayerForce.inl) | Per-power scheduling in retail; JKX separates damage ticks, input cooldowns and regeneration. lightningDebounce is a recast deadline. |
| [`forceGripEntityNum`](../../references/OpenJK/code/qcommon/q_shared.h#L1853) | [`force_grip_target`](../../src/game/jkx/gamesys/PlayerForce.inl) | Caster-owned identity. JKX stores a generation-checked spawn ID; NPCs use npc_force_target. Retain the identity type. |
| [`forceGripOrg`](../../references/OpenJK/code/qcommon/q_shared.h#L1854) | [`force_grip_anchor`](../../src/game/jkx/sp/weapon/ForceGrip.h) | World-space target anchor. force_grip_velocity is instead a velocity on the victim. |
| [`ps.forceHealCount`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7674) | [`force_heal_remaining`](../../src/game/jkx/gamesys/PlayerForce.inl) | Retail increments delivered points; JKX decrements remaining points. A straight rename reverses the meaning. |
| [`forceJumpZStart`](../../references/OpenJK/code/qcommon/q_shared.h#L1851) | [`jump_start_height`](../../src/game/jkx/sp/ForceJump.inl) | Vertical takeoff reference. JKX projects the physics origin onto the gravity-relative up axis. |
| [`forceJumpCharge`](../../references/OpenJK/code/qcommon/q_shared.h#L1852) | [`jump_extend`](../../src/game/jkx/sp/ForceJump.inl) | Retail charge accumulator versus a boolean allowing continued player ascent. There is no one-to-one field here. |
| [`NPC->confusionTime`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6839) | [`mind_trick_until`](../../src/game/jkx/gamesys/PlayerForce.inl) | Victim deadline. The caster separately holds mind_trick_target. Charm and possession have additional state in Outcast. |
| [`ps.weaponTime`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1951) | [`force_weapon_until`](../../src/game/Player.cpp) | Retail weapon timer has several owners. JKX key is an absolute Force gesture lockout. |
| [`forcePowerNeeded`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L126) | [`JK2_FORCE_SPEED_COST`](../../src/game/Player.cpp) | Indexed default cost versus named policy constants. Keep activation costs separate from upkeep. |

### Local variables in rank-three Lightning

Instant-shot evasion is owned by [jkxJedi::DodgeEvasion](jkx-jedi-source-inventory.md#m099). Force Lightning and hitscan weapons both call this actor decision.

| Outcast local | JKX local | What the value measures |
|---|---|---|
| `self`, `traceEnt` | `caster`, `target` | The acting entity and one candidate from the area query. In this branch the candidate can be rejected before the visibility trace. |
| `ent_org`, `dir`, `dot` | `destination`, `direction`, `dot` | The target bounds center, normalized direction to it, and alignment with caster facing. The cone accepts a dot product of at least 0.5. |
| `v`, `dist` | `bounds.ShortestDistance( center )`, `distance` | Range to the nearest point of the bounds. Reuse the Q4 bounds operation. Measuring to `destination` instead would alter damage on large targets. |
| `center` | `center`, `hand` | The retail search starts at the actor origin. JKX offsets its search origin 24 units along gravity-relative up and traces visibility from the hand. Outcast’s standing hull extends 24 units below its actor origin; the native JKX player origin is at the feet. This offset reconstructs the standing caster’s retail origin. Retail also traces visibility from the hand. |

[Outcast hull bottom](../../references/OpenJK/codeJK2/game/bg_public.h#L51) · [Outcast wide Lightning](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7264) · [JKX wide Lightning](../../src/game/jkx/sp/weapon/ForceLightning.h "ShootWideLightning")

## Naming decisions

| Candidate | Recommendation |
|---|---|
| `GetForcePower`, `GetForcePowerRegenDebounceTime` | The accessors read points and the absolute regeneration deadline, respectively. `ForcePowerDrain` and `ForcePowerRegenerate` imply mutations and belong on the writers. |
| `ForceHeal`, `ForceSpeed` | Separate player entry points own each activation. Both check cast eligibility and paired saber locks. |
| `ForceTelepathy` | `ForceTelepathy` is the retail gameplay term. Preserve the player-facing Mind Trick label, binding and localization. |
| `ForceThrow`, `ApplyForceThrow`, `ThrowLooseTarget` | The player dispatcher implements `ForceThrow`. Retain target-specific names for the application helpers. The boolean `pull` already matches retail. |
| `ForceLightningDamage`, `ShootNarrowLightning`, `ShootWideLightning` | `ForceLightningDamage` owns damage application. Keep the shape-qualified helpers; retail `ForceShootLightning` owns the choice between them. |
| `rank`, `energy`, `now`, `until`, `targetId` | Player Throw, Grip, Telepathy and Lightning use `powerLevel`. Grip and Telepathy identify the victim by `targetSpawnId`. Lightning stores its absolute deadline in `lightningEndTime`. Keep `energy` for the local points balance and `now` for sampled game time. |
| `PlayForceCue`, `ClearForceArc`, `forceArcHandle` | Keep native presentation and resource-lifetime names. A render handle is independent of the gameplay power and its cooldown. |

## Behavior findings and evidence

- **Power selection and points, staged Pit.** Cycling from Heal selected Speed at 100 points. Casting spent 50. A save/load restored the 50-point balance after an intervening edit to 9, with Speed selected. Regeneration returned the balance to 100; selecting Heal and casting raised health from 50 to 60.

- **After the action rename, staged Pit.** The Classic HUD centered Speed and the isolated config archived `selectedForcePower "speed"`. The Heal, Speed and save/load checks above passed again. Tavion resisted Mind Trick with 80 points left on the caster. Wide Lightning hit two forward targets on four ticks, taking both from 100 health to 84 while the rear control stayed at 100. In the third-party Push fixture the first run failed to establish its prerequisite saber lock. The rerun entered the lock and all three casts exercised the held-lock response.
- **Heal, verified in Pit.** With the saber equipped, rank one extinguished the blade and held `BOTH_FORCEHEAL_START` on torso and legs past the end of the clip. Movement interrupted Heal, both channels played `BOTH_FORCEHEAL_STOP`, then returned to standing. Rank three healed on the move-capable path without the meditation requirement. [Player cast](../../src/game/Player.cpp) · [Pose ownership](../../src/game/Player.cpp)
- **Telepathy, verified in Pit.** An armed stormtrooper changed sides for 50 points at rank three. The native leader and expiry survived save/load and cleared after 15 seconds. Casting rank two at a distant wall raised separate sound and sight alerts at the point of impact, both with radius 512. Tavion resisted a targeted cast. [Player cast](../../src/game/Player.cpp) · [Team and leader restoration](../../src/game/jkx/ai/NPC.cpp) · [Runtime fixture](../../tools/tests/force_cast_runtime.py)
- **Telepathy responses and effects.** Jan and Luke now select their retail idle or combat response, subject to speech debounce and current speech. The export reads samples from the retail voice directories. The touch effect uses the animated organic eye or distant surface normal. Its native BSE emitter uses the retail whiteGlow image and distraction sound. Jan's staged response spent one point and played one line. Luke's retail voice bundle supplies neither the idle SOUND nor the combat COVER samples.
- **Rank-four control.** The retail cheat `setForceMindTrick 4` enables a 30-second camera and input transfer to an eligible enemy, including Jedi. Player movement and attack commands drive the possessed actor through its native collision and weapon. The player body remains vulnerable. The existing camera save record preserves the target and angles. The camera's saved entity dictionary holds its deadline. In the Pit fixture the stormtrooper moved and fired its E-11 while Kyle stayed in place. Reload restored both positions and the shot count. Jump, recast, victim death and timeout released control. Tavion ignited her saber and chained attacks on player input, then resumed her own AI and holstered the blade when released.
- **Deferred to campaign conversion.** The retail callbacks are `bespin_undercity/ugnaught_open_combustion_door`, `cairn_assembly/trickme`, and `doom_detention/officer_mindtricked`. Qualify each through its authored mission when that map is ported.
- **Lightning lifetime.** Previously reproduced in Pit2. A saber hit replaced Tavion’s cast with pain and left the audio loop alive. Commit `4b56f3502` cleans up the channel even after the pose changes. The copied quicksave and a fresh cast were checked before that commit. [`EndForceChannel`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::EndForceChannel"), [`UpdateForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateForcePower")
- Existing subsystem evidence covers [Grip lift and release](jkx-sp-sourcemap.md#grip-lift-carry-and-release), [rank-three Lightning](jkx-sp-sourcemap.md#rank-three-force-lightning-cone-and-damage), [Speed during saber combat](jkx-sp-sourcemap.md#force-speed-during-saber-combat-on-pit) and [player jump and elevated landing](jkx-sp-sourcemap.md#player-force-jump-and-elevated-landing). The [saber crosswalk](jkx-saber-source-inventory.md) indexes the three saber powers in greater detail. The [weapon crosswalk](jkx-weapon-source-inventory.md#shared-firing-path) identifies the shooter, muzzle and projectile owners on the other side of a missile interception.

## Definition indexes

These indexes enumerate definitions in the retail Force implementation block and the JKX dedicated Force helper files. The tables above link the additional entry points embedded in player, Jedi, movement and presentation code. This is a naming inventory, not a count of passed gameplay tests.

### Outcast gameplay

- **wp_saber.cpp** (25). [`WP_DropWeapon`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5353), [`WP_KnockdownTurret`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5407), [`WP_ResistForcePush`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5431), [`WP_ForceKnockdown`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5491), [`ForceThrow`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5605), [`ForceSpeed`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6557), [`ForceHeal`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6583), [`WP_CheckBreakControl`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6669), [`ForceTelepathy`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6710), [`ForceGrip`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6894), [`ForceLightning`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7112), [`ForceLightningDamage`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7166), [`ForceShootLightning`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7264), [`ForceJumpCharge`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7405), [`WP_GetVelocityForForceJump`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7440), [`ForceJump`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7510), [`WP_ForcePowerRegenerate`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7615), [`WP_ForcePowerDrain`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7639), [`WP_ForcePowerStart`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7662), [`WP_ForcePowerAvailable`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7721), [`WP_ForcePowerUsable`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7741), [`WP_ForcePowerStop`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7790), [`WP_ForcePowerRun`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7968), [`WP_ForcePowersUpdate`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L8324), [`WP_InitForcePowers`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L8428).

### JKX helper definitions

- **ForceJump.inl** (8). [`SetJumpPose`](../../src/game/jkx/sp/ForceJump.inl "SetJumpPose"), [`JumpCameraAllowsFlip`](../../src/game/jkx/sp/ForceJump.inl "JumpCameraAllowsFlip"), [`ForceLandingClip`](../../src/game/jkx/sp/ForceJump.inl "ForceLandingClip"), [`LandFromJump`](../../src/game/jkx/sp/ForceJump.inl "LandFromJump"), [`SelectRisingPose`](../../src/game/jkx/sp/ForceJump.inl "SelectRisingPose"), [`ExtendForceJump`](../../src/game/jkx/sp/ForceJump.inl "ExtendForceJump"), [`JumpTrace`](../../src/game/jkx/sp/ForceJump.inl "JumpTrace"), [`UpdateAcrobatics`](../../src/game/jkx/sp/ForceJump.inl "UpdateAcrobatics").
- **ForceThrowLoose.inl** (3). [`IsLooseForceTarget`](../../src/game/jkx/sp/gamesys/ForceThrowLoose.inl "IsLooseForceTarget"), [`FindAimedLooseTarget`](../../src/game/jkx/sp/gamesys/ForceThrowLoose.inl "FindAimedLooseTarget"), [`ThrowLooseTarget`](../../src/game/jkx/sp/gamesys/ForceThrowLoose.inl "ThrowLooseTarget").
- **ForceGrip.h** (7). [`GripJoint`](../../src/game/jkx/sp/weapon/ForceGrip.h "GripJoint"), [`StartGripHold`](../../src/game/jkx/sp/weapon/ForceGrip.h "StartGripHold"), [`GripVictimPose`](../../src/game/jkx/sp/weapon/ForceGrip.h "GripVictimPose"), [`UpdateGripHold`](../../src/game/jkx/sp/weapon/ForceGrip.h "UpdateGripHold"), [`TurnGrippedNPC`](../../src/game/jkx/sp/weapon/ForceGrip.h "TurnGrippedNPC"), [`RecoverPlayerGripPose`](../../src/game/jkx/sp/weapon/ForceGrip.h "RecoverPlayerGripPose"), [`ReleaseGripHold`](../../src/game/jkx/sp/weapon/ForceGrip.h "ReleaseGripHold").
- **ForceLightning.h** (4). [`LightningHand`](../../src/game/jkx/sp/weapon/ForceLightning.h "LightningHand"), [`ForceLightningDamage`](../../src/game/jkx/sp/weapon/ForceLightning.h "ForceLightningDamage"), [`ShootNarrowLightning`](../../src/game/jkx/sp/weapon/ForceLightning.h "ShootNarrowLightning"), [`ShootWideLightning`](../../src/game/jkx/sp/weapon/ForceLightning.h "ShootWideLightning").
- **ForceSpeed.h** (3). [`ForceSpeedScale`](../../src/game/jkx/force/Speed.h "ForceSpeedScale"), [`PlayerForceTimeScale`](../../src/game/jkx/weapon/ForceSpeed.h "PlayerForceTimeScale"), [`ForceMovementRate`](../../src/game/jkx/weapon/ForceSpeed.h "ForceMovementRate").
- **ForcePresentation.h** (8). [`PlayForceCue`](../../src/game/jkx/weapon/ForcePresentation.h "PlayForceCue"), [`FirstPersonForceView`](../../src/game/jkx/weapon/ForcePresentation.h "FirstPersonForceView"), [`ForceHandOrigin`](../../src/game/jkx/weapon/ForcePresentation.h "ForceHandOrigin"), [`ClearForceGlows`](../../src/game/jkx/weapon/ForcePresentation.h "ClearForceGlows"), [`DrawForceGlows`](../../src/game/jkx/weapon/ForcePresentation.h "DrawForceGlows"), [`PresentForceGlow`](../../src/game/jkx/weapon/ForcePresentation.h "PresentForceGlow"), [`ClearForceArc`](../../src/game/jkx/weapon/ForcePresentation.h "ClearForceArc"), [`PresentForceArc`](../../src/game/jkx/weapon/ForcePresentation.h "PresentForceArc").

PlayerForce.inl owns selected-power input and active updates in the Player.cpp translation unit. Grip target identifiers persist across frames. Activation and release continue to use the same event handlers and absolute deadlines.

## Academy comparison

Outcast [`WP_InitForcePowers`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L8428) and Academy [`WP_InitForcePowers`](../../references/OpenJK/code/game/wp_saber.cpp#L14386). Exclusive Academy powers include Protect, Absorb, Drain and Sight. Do not pass Academy masks to Outcast. Source review only.

### Academy initial ranks · 2026-12-12

The two builds of [q_shared.h](../../references/OpenJK/code/qcommon/q_shared.h) share the base Force ordering, then diverge under JK2_MODE. Player setup maps the authored fields by name rather than by table index. The Academy-only setters in [PlayerEvents.inl](../../src/game/jkx/script/PlayerDispatch.inl) accept rank zero for initialization only. Yavin1's runner successfully cleared absorb and restored saber throw rank one after reloading. The ordinary controls remain single-saber controls.

## Four-way source candidates

Generate the [local source and ownership tables](jkx-sourcemap.md#reproduction) for this subsystem. Name matches require semantic review.

The shared campaign jump path now lives under sp. Both original SP implementations select the directional flip at normal height. The MP command replay owner is unchanged.

Academy SP PM_CheckJump allows a straight forward rank-three jump within 250 game milliseconds of Speed activation. It stops Speed and spends 20 points once. Shared held ascent retains the original height and strength arrays.

The Academy player Speed activation records force_speed_started in game milliseconds. CanLongLeapJK3 checks the 250 ms window, levitation rank and remaining energy. Successful launch consumes 20 and ends Speed. The [runtime probe](jkx-sp-sourcemap.md#academy-movement-qualification) separates that expenditure from the initial Speed cost. MP prediction retains its existing state.

### Academy SP Force ownership baseline

Outcast and Academy SP use the same first eleven forcePowerNeeded values, including the three saber entries. Both exempt NPCs from ordinary WP_ForcePowerDrain. Academy adds Rage, Protect, Absorb, Drain and Seeing. Its WP_ForcePowersUpdate expires powers before running them and suppresses regeneration during active use. G_Damage applies defensive modifiers independently of cast selection. Jedi_CombatDistance chooses powers and AI_Jedi also reacts to incoming casts outside that phase.

JK2MP and JK3MP have their own w_force.c implementations and predicted commands. Their team powers, costs and network masks are separate from campaign activation. At 0c5485b48 the campaign selector has seven entries, scripts can only clear the five extra ranks and the player movement hook regenerates energy. These are source findings. Existing force.* dashboard IDs retain separate runtime grades.

F07 structural extraction keeps the original player call from PerformImpulse. ForceThrowable and ApplyForceThrow still run in the same order with the same target queries and resource writes.

Academy policy fixtures isolate internal IDs, costs, durations, integer Protect rounding, Absorb conversion, Rage drain intervals and early cancellation, and close versus ranged Drain. The common spend operation exempts NPCs. Existing network IDs and SP dictionaries retain ownership.

The campaign rank adapter accepts 0–3 from Academy ICARUS and stores ranks in the existing player dictionary. RegenerateForce retains Outcast cadence and honors active Academy powers and Rage exhaustion. No new MP state.

Yavin1b, tools/tests/jkx_academy_force.py, controlled rank 3. Protect, Absorb and Sight overlapped at 70, 40 and 20 energy. Rage refused at 20, cancelled both defenses at 100 and left 50. Early stop at 18000 with scheduled end 21752 set recovery to 24248 and prevented immediate reuse. This qualifies activation only.

Academy SP Drain and incoming powers. ForceDrainJK3 uses native traces and the actor's current aim. The controlled Yavin1b victim started at 8 Force and 500 HP. Two ticks removed 4 Force each and the next tick removed 4 HP. Caster health moved from 60 through 64, 68 and 72. Release expired without additional ticks after FORCE_STOP. Grip, incoming throw and lightning protection are source checks only. Grab escape, AI reactions and immunity exceptions remain partial.

### Academy power interactions and recovery

Academy SP uses the actor variant for power eligibility. PlayerForce.inl keeps the common Heal interruption and timing checks. FP_MaxForceHeal and WP_ForcePowerRun add 3/2/1 HP per four energy on easy/medium/hard, capped at 75/50/25 respectively. Native tests cover the difficulty mapping. NPCs use the 25 HP cap. ForceDrainEnt schedules close contact separately from ranged ticks. Absorb nullifies Drain without receiving energy. Ground droids, probes and the mech are excluded. Remaining work includes the full grab counter decision, special immunities, saber locks during sustained casts, detailed Rage combat modifiers and save/reload qualification.

For a character with assigned ranks use force_protect, force_absorb, force_rage, force_sight or force_drain. Release a console-held channel with forceStop. Generic force selection can hold Drain via the existing action. No menu, HUD or multiplayer rank changes.

The staged close grab test recorded 5 HP transfers at 22744, 23384 and 24072 ms and stopped at 27128 with zero energy. The medium Heal sample measured 75 HP and zero energy from 25 and 100. These use controlled grants. No new ranks are granted by Yavin's authored spawn.

Controlled damage on a second Yavin1b actor with both rank-three defenses active. The native damage command applied 20 tower-crush damage and then 10 lightning damage. HP went from 500 to 495 and stayed at 495. This verifies the damage hooks independently of caster targeting. It does not qualify every incoming throw, Grip or bolt interception.

### Academy SP escape and immunity follow-up

WP_CheckForceDraineeStopMe and WP_ForcePowerRun use separate inclusive draws. The ranged escape requires Push. A held Jedi can request a temporary rank-one push without writing a learned rank. A successful Drain escape sets a four-second cooldown. The source expression subtracts a Boolean from level time, so it does not enforce the minimum hold described in its comment. No synthetic grace period is added. Grip and lightning starts now cancel both defensive powers. Grab exclusions include armored and oversized targets. Jetpack launches and the destroyer self-destruct action depend on their respective actors.

In the staged medium Yavin1b probe an evasion-10 Reborn countered the first eligible cone tick at 31912 ms with BOTH_FORCEPUSH. No energy or HP transfer reached the counter. Bounds for Grip, grabbed Drain and ranged Drain have native checks. Named deflections and creature exclusions are source checks.

### Rage attack and recovery

Academy WP_SaberDamageTrace adjusts nonzero attack power before damage selection and adds five per Rage rank after time scaling, including outbound throws. Returning 0.1 contacts are exempt. Recovery reduces nonzero power to one and halves attack damage. The port scopes the penalty to the recovery window rather than a stale nonzero timestamp. PM_Weapon delay is 75% during Rage and 150% in recovery. Recovery reduces ground speed by a quarter and suppresses Force jump extension. JK2 and MP retain their profile values. The native policy fixture checks integer deadlines and idle, active and tired samples. The Yavin1b and Pit firing smoke checked normal profiles, not a timed Rage duel.

Sight follow-up. The two-area test retained Sight and Protect deadlines 20640 and 20592 with 50 energy across a real save/load. The closed gate hid the witness without Sight and the projection returned on load. See the presentation inventory. Neither Yavin map contains an inter-area portal.

### Save and restore

Native entity dictionaries already save campaign rank, deadlines, tick times and victim spawn IDs. Console channel input had no owner after loading. The academy_channel probe previously stopped before forceStop with only two post-marker ticks. Store the channel name in the saved player dictionary and resolve the binding on restore. Physical buttons remain live input. In the corrected run the caster healed 56, 60, 64, 68, 72, 76 and 80 at 208 ms intervals before release. No recast, duplicate transfer or new save format. Script-driven rank and active power restoration are covered separately in academy_sight.

### Reactive defenses and lightning

Academy SP ForceLightningDamage and NPC_senses InFOV use inclusive horizontal 20 and vertical 35 degree limits. Only a ready, parrying or returning saber with native guard eligibility can request the upper-left parry. Players and Jedi at lieutenant commander or above roll against three times Defense. Active rank-three Absorb skips the pose. Independent attack and parry deadlines prevent immediate reattack and missile guard. Boss resistance still admits zero or one damage before shield and Absorb checks. Outcast retains its existing resist path.

Native assertions exercise both angular boundaries. Live lightning exchanges against each rank, Galak shield interactions and randomized pain responses are unqualified. Jetpack escape and Cultist Destroyer death behavior depend on the corresponding Academy NPC implementations.

### Academy SP paired locks

ForceProtect, ForceAbsorb and ForceRage in wp_saber.cpp start the power before testing saberLockTime. ForcePowerStartJK3 now leaves both animation channels and movement hold to the paired contest while retaining resource and toggle rules. ForceSeeing has no lock test. Lightning rejects a new cast in a lock alongside existing Heal, Speed, Grip and Drain restrictions. Native checks cover gesture ownership. In jkx_force_lock.py the controlled Academy player override in Pit activated Protect 1, Absorb 2, Sight 3 and, after an explicit energy refill, Rage 1 against Tavion. Both channels retained BOTH_BF2LOCK across all four activations, with 32 contest ticks and one unchanged deadline. The fixture establishes an active opponent saber and initiates the lock directly. Natural lock entry and victory balance are separate checks.

### Protect damage exceptions

Academy g_combat.cpp G_Damage uses the active physical damage switch, not the disabled per-rank weapon table. The actor and player paths now pass the attacker for crush classification. World crush remains eligible. Actor crush, gas, poison, telefrag, suicide and fatal fall flags bypass Protect. Explicit unprotected and fatal impact flags also bypass Rage. Rank three suppresses native player damage knockback. Other ordinary JKX physical definitions retain the rank reduction. New nonphysical definitions should explicitly opt out via ignore_protect.

Yavin1b, guard starting at 500 HP with Protect and Absorb. World crush 20 and lightning 10 left 495 and 495. Noghri gas 20 then left 490 before the correction and 475 afterward. Actor crush, fatal falls and knockback have source evidence only.

### Sight objects and world hints

ReadAcademyScenery imports forcevisible on supported placed models, usable brushes and breakables. PresentSight follows CG_PlayerCanSeeCent and CG_AddForceSightShell. Marked objects bypass rank, distance and cone filtering. Ordinary pickups, floor stations and explosive objects use the rank-two gate. Rank one showed 2,888 blue hint pixels and no yellow pickup pixels behind the closed portal. Rank three showed the same hint and 180 yellow pickup pixels before and after save/load. Switching off removed both. Neither retail Yavin map contains a forcevisible key. The controlled prop and pickup are in jkx_force_portal.py.

Academy spin danger takes precedence over ordinary distance power selection. Existing JediForceJK3 and UpdateJediForceJK3 still own power decisions and sustained effects.

Academy Jedi arbitration and nine casting bindings are tracked in the Jedi crosswalk. Power execution stays with existing Force owners.

## Academy animal reactions and Mind Trick

Academy SP wp_saber.cpp uses 10/15/30 seconds for confusion and excludes armed potential pilots from rank-three charm when speeders are available. JKX checks living unoccupied speeders, equipment and Tusken/Noghri exceptions. Outcast retains its existing durations. Only the Academy rank-one animal branch passed a live save/load check. Higher ranks, pilot eligibility and MP equivalence remain unverified.

### Academy Force outcome review

The register separates the effect requested by each power from complete counter coverage. The Yavin1b Heal, Protect, Absorb and Drain observations and the Rage recovery checks above support their individual outcomes. Sight through a portal does not demonstrate a Mind Trick counter. Animal confusion does not establish possession recovery. Neither gets that credit.

Academy `ForceSpeed` and [ForceSpeed](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::ForceSpeed") scale a 10,000 ms simulation deadline by 0.75, 0.5 or 0.25. [ForceSpeed.h](../../src/game/jkx/weapon/ForceSpeed.h) stops applying Speed at expiry and evaluates Rage independently. Academy checks manual cancellation before the saber lock guard. JKX checks the pair first, so a locked player can miss an otherwise legal cancellation.

The shared player binding still routes Grip and Lightning through the historically named JK2 updates. Rank three selects the wide Lightning pass. [Throw resolution](../../src/game/jkx/sp/force/Throw.inl "ApplyForceThrow") covers actors and loose objects separately. These are source findings. The earlier playbacks retain their original scope and revision.

The [Academy initializer](../../references/OpenJK/code/game/wp_saber.cpp#L14386) also sets the resource maximum and regeneration rate, clears live target references and distinguishes ordinary level-one saber offense and defense from cheat grants. [Actor rank setters](../../src/game/jkx/script/PlayerDispatch.inl "idPlayer::Event_SetActor") account for the authored rank changes described under Academy initial ranks. They only cover part of initialization. The Yavin runner check does not qualify every fresh spawn or cheat grant.

## Academy multiplayer specialization

BG_LegalizedForcePowers validates rank, point cost and side before player initialization. Neither campaign ranks nor Outcast MP loadout defaults establish Academy legality.

[Spawn admission](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::SpawnToPoint") applies the server mastery budget to the requested 18 digits before deciding saber ownership. Both multiplayer bg_misc implementations use cumulative costs, progressively removing low ranks and draining throw or defense before offense. The shared calculation in ForceLoadout.h is only wired into Academy. Campaign initialization in both titles uses authored player ranks instead. Q4 transports userinfo and snapshots. JKX owns validation and the spawn boundary.

Native assertions cover alignment, team powers, disabled Speed, an over-budget rank-one allocation, malformed input, free saber and offense prerequisites. These checks do not qualify the configuration menu or activation of every power.

Both MP WP_InitForcePowers functions interpret zero server mastery as Jedi Master. Outcast uses a local fallback. Academy also resets the cvar for invalid ranks before BG_LegalizedForcePowers. Its bg_misc.c table grants 100 points at rank seven despite the old comment saying 50. Neither campaign has this server budget. [InitForcePowersMP](../../src/game/jkx/mp/ForceLoadout.inl "InitForcePowersMP") normalizes the setting at Academy spawn and keeps the shared zero-cost table entry intact.

On 1e8a6db10 with FFA2 and --academy-rank-reset the server reduced 032330000000001333 to 010000000000000000. After normalization the server and client retained the requested ranks, pistol and saber. Both recorded the same jump at frame 951 with an apex of 187.73 units. The baseline occupied 3,171 of 4,096 bits. A second FFA2 run with two model selections and rank reset at 100 ms passed both jump checks, both saber sequences, three pistol previews, handoffs and renders per shooter, and 16 pickup types per client. The separated shooters do not reproduce the earlier point-blank handoff failure.

### Team FFA alignment

Academy WP_InitForcePowers forces red to dark and blue to light when g_forceBasedTeams is enabled. Q4 MPMatchCommandSide identifies Marine as red and Strogg as blue. FFA2 with --academy-teams and latency 100 reversed the requested alignment on each client. The server and respective owners agreed on red 011110111000111111 and blue 111111000111001111, retaining only the matching team power. This tests allocation independently of activation.

### Academy multiplayer team powers

Both MP variants dispatch `ForceTeamHeal` and `ForceTeamForceReplenish` from game/w_force.c. Neither SP campaign uses this team allocation. Both MP tables in bg_pmove.c charge 50/33/25 points by rank. The radius is 256/384/512 world units by rank. Independently, one, two or more recipients get 50/33/25 each, capped at maximum. Academy rejects another cast through the 2,000 ms deadline. Outcast lacks that debounce and its activation remains unported.

[ForceTeamPower](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::ForceTeamPower") owns Academy approval on the server. Q4 carries the input and snapshots and supplies the PVS. The server filters by instance, team, life, capacity and radius before spending once. No eligible player means no cost or deadline. Alignment makes the two commands mutually exclusive per life. Recipient audiovisual events and exclusions such as private duels and Ysalamiri remain open.

Two-client Team DM, staged Academy Pit contact arena, 2026-12-15. The --team-power heal fixture raised 35 HP to 85. The energy fixture with 100 ms latency raised 23 Force to 73. Both recipients observed the server result in local state. Each rank-one caster retained 50 Force and the second request 500 ms later produced no second transfer. Empty selection and larger groups have policy checks only.

## Academy multiplayer Mind Trick

[ForceTelepathy](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::ForceTelepathy") shares the 256-unit direct query, victim mask, deadlines and command replay with Outcast MP. Both campaigns keep their own NPC influence paths. Academy MP follows codemp ForceTelepathy and InFieldOfVision. Rank two checks a 512-unit half-extent box with inclusive 90-degree pitch and yaw limits. Rank three uses 1,024 units without a PVS filter. Outcast retains its full rank-two arc and rank-three PVS. Q4 provides the traces and angles. Academy flag possession blocks activation and clears a running cast. CTF and team interactions still need live qualification.

Two clients at 100 ms on jk3/pit_mp_contact with --academy-contact --trick 1, 2 and 3. Each legalized loadout produced one predicted and authoritative cast, spent 20 points, set 20/25/30 second deadlines and changed the viewer's concealment once each way after cancellation. The native policy test checks the angle boundaries, rear and outside-box rejection. Live players faced each other.

The Outcast two-client rank-two regression also passed with a 3,084-bit baseline. Academy used 3,139 bits.

## Academy multiplayer Seeing

F6 supersedes the earlier Academy-only assessment. Both MP games charge 20 for 10/20/30 seconds. The five in Outcast w_force.c belongs to forcePowerMinRank, while BG_ForcePowerDrain reads forcePowerNeeded in bg_pmove.c. The [toggle](../../src/game/jkx/mp/Seeing.h "ForceSeeingMP") uses impulse 49 with local replay. [Viewer maintenance](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::UpdateMindTrickEnts") clears concealment on authority. Rifle evasion and sound are wired. Client aura and the brief Speed afterimage remain presentation work.

Two clients at 100 ms, --trick 3 --seeing 2. At 22,128 ms the caster hid from the viewer. At 22,416 ms the viewer activated Seeing, spent 20 points and the server cleared the viewer once. A second request at 22,912 ms was ignored. At 25,008 ms the viewer canceled with 80 remaining. Concealment stayed off. Native checks exercise the strict 1,500 ms boundary and insufficient energy.

At 150 ms with 10 ms jitter and 1% drop, rank-three Seeing also removed rank-two concealment once. The server and owner set a 30-second deadline and retained 80 energy on cancellation. Outcast rank-one Mind Trick still passed at 100 ms with a 3,084-bit baseline.

## Academy multiplayer regeneration

In Academy MP, `codemp/game/w_force.c` (WP_ForcePowersUpdate, lines 5419-5474) advances the previous deadline while it is strictly earlier than the current time, even at capacity. Active powers other than Drain, saber flight and BG_SaberInSpecial block this and reset the clock. [BeginMove](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::BeginMove") now uses [Academy's recovery policy](../../src/game/jkx/jk3mp/ForceRegen.h) for supported powers during authoritative and predicted movement. Boon grants six points per pulse. The lone duelist starts at 60% of the server interval, adds 30% times wins divided by the tournament limit, and uses 70% with no limit. Native fixtures cover deadline equality, catch-up, blocking, saturation, Boon, move ranges and the win modifier. Siege carriers and fast classes, Drain and remaining activation costs are open.

Outcast MP (`CODE-mp/game/w_force.c`, lines 4767-4800) schedules from the current tick. Both MP defaults are 200 ms. The SP paths in each game's `wp_saber.cpp` retain their own 100 ms Outcast and actor-specific Academy timing. JKX owns the MP recovery decision. Q4 provides server settings, time and replay. No snapshot fields changed.

Staged duel8 at 100 ms with three clients (`--power-regen`) recovered from 50 to 100 in exactly 50 authoritative pulses each. The two partners used 200 ms and the lone player used 120 ms. Exact predicted matches including time, next deadline and energy were 47/50, 47/50 and 48/50 in slot order. JK2MP Pit passed jump, Speed, E-11 and saber checks at 3084 bits. FFA2 slot 1 predicted a neutral swing 48 ms before the server and selected the opposite cut. The combat regression check failed and remains open.

## Power Duel Force targets

Academy's `codemp/game/g_team.c` OnSameTeam compares duel roles before checking team modes. [OnSameTeam](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::OnSameTeam") owns this relationship for multiplayer players independently of power-specific friendly-fire checks. Q4 runs this as a non-team Duel. JKX therefore compares the two active double seats when filtering living opponents. The three callers of [AimedPlayer](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::AimedPlayer") decide eligibility after the trace. In `codemp/game/w_force.c` ForceThrow (3198) and area Mind Trick (2724) exclude partners. Grip (1419) and Lightning (2094) honor friendly fire. The same partner check applies to Grip continuation. Those latter powers and friendly fire still require direct match checks. Both SP titles lack duel roles. Outcast MP retains its existing team checks including the unconditional friendly Grip exclusion, which still differs from CODE-mp/game/w_force.c line 1267 with friendly fire enabled. Team powers remain unavailable below GT_TEAM per BG_LegalizedForcePowers.

On staged duel8, three clients at 100 ms ran `--power-targets`. Slot 1 approached both doubles. Before the correction, slot 0's rank-three Mind Trick selected mask 6 on server and caster, including partner 2. Both now select only the lone opponent (mask 2) and spend 20 energy once. This checks victim selection, not synchronization of cast times.

### Academy MP initialization scope

WP_InitForcePowers and WP_SpawnInitForcePowers separate rank admission from transient state. JKX legalizes the loadout at spawn and serializes side and two bits per rank. The [rank reset](#academy-multiplayer-specialization) covers ordinary initialization. The [two team transfers](#academy-multiplayer-team-powers) are recorded separately and remain partial pending special exclusions. No Siege class or menu credit follows from these checks.

## Outcast multiplayer reconciliation

[ForceHeal](../../src/game/jkx/mp/ForcePowers.h "ForceHeal") in Outcast rejects invalid ranks, dead or full-health players and energy below 25. Accepted requests deduct 25 and cap healing at the health deficit. The paired rank observations establish healing amounts. Raven additionally calls WP_ForcePowerUsable. Full global activation and interruption behavior remains partial.

## Outcast single-player reconciliation

Outcast ForceSpeed rejects another activation during the timed effect. [ForceSpeed](../../src/game/jkx/gamesys/PlayerForce.inl "idPlayer::ForceSpeed") reserves early cancellation for Academy. Movement and time scaling revert once the deadline expires. Exact equality at a simulation tick remains untested.

PM_CheckForceUseButton reads the selection while held. JKX latches it on press and clears it on release, so a change during a hold can differ. Jedi jump clearance uses charged launch velocity but does not establish full player ForceJumpCharge equivalence. No new runtime observations.

## Force source consolidation across four variants

Raven Outcast 85f5846 and Academy d71d53e are the original references. OpenJK 260c59c2 covers both campaigns and Academy multiplayer. JKX git log -L identifies the decisions below. The checks described here are for later qualification. This pass used source comparison and compilation only.

### Force academy-allocation

Mapped blocks `force.academy-allocation.mp.1`, `force.academy-allocation.mp.2`.

**JK3MP** Academy SpawnToPoint runs the loadout adapter before choosing sabers. The adapter applies server rank, team alignment, free saber and disabled powers before publishing per-power spawn keys. The legalizer removes incompatible ranks, reduces overspend, then restores free levels and saber dependencies. Exhaustion order on malformed strings remains unqualified.

443ba3550 owns the budget and 8d42b69b1 the adapter. Raven WP_InitForcePowers defaults zero rank. OpenJK also handles negative and out-of-range values. JKX follows the later guard. Compare ranks −1, 0, 7 and 8 independently of the zero-index cost table.

### Force heal

Mapped blocks `force.heal.sp.1`, `force.heal.sp.2`, `force.heal.mp.1`.

**JK2SP** Outcast starts meditation at rank one and extinguishes the saber before the pose. JKX checks recent damage and attack buttons, then queues healing. Raven heals rank three immediately up to energy, cap and missing health. JKX still pays per pulse every 50 ms at rank three or 200 ms otherwise. Check an interruption after the first pulse.

**JK3SP** Academy checks weapon time except with no weapon and scales healing by difficulty. JKX checks buttons and recent damage, then uses HealAmountJK3 in the periodic update. The rank-three instant branch also becomes interruptible pulses. FP_MaxForceHeal has a separate NPC ceiling. Do not generalize the player result.

**JK2MP** Impulse 57 pays on both simulations and only authority adds health. Ranks give 10, 25 or 50 capped by missing health for 25 energy. Verify independent usable-state restrictions.

**JK3MP** See [ranked multiplayer Heal](#ranked-multiplayer-heal) for the correction to the former Outcast-only table.

JKX 2f656ea6c and 358aeedae split initiation and ticking. Raven ForceHeal explains why a meditation must stop an unfinished saber action. MP 7d6d8b9c1 is the shared award site. Compare each game/w_force.c ForceHeal with game/bg_pmove.c forcePowerNeeded.

### Force speed

Mapped blocks `force.speed.sp.2`, `force.speed.mp.1`.

**JK2SP** Outcast checks paired state, rank, expiration and cost before writing the scaled deadline and regen delay. An active cast cannot restart through this entry.

**JK3SP** Academy tests cancellation before charging. A new cast records start and a 500 or 1500 ms minimum according to other campaign powers. Check equality and the first millisecond after deactivation, including a depleted caster.

**JK2MP** Impulse 56 shares activation and replay. BeginMove clears expired speed. Rank duration is 10, 15 or 20 seconds. An active cast may cancel strictly after 1500 ms even with less than 50 energy.

**JK3MP** Academy uses the same 50-energy activation and strict cancellation deadline. Durations agree with WP_ForcePowerStart. The Raven Siege objective-item prohibition is absent in this shared helper.

cfa021dbd locates the replayable rule. SP stores scaled game time separately.

### Force team-heal

Mapped blocks `force.team-heal.mp.1`.

**JK2MP** Raven dispatches this team power. JKX PerformImpulse admits only Academy for the team pair. Outcast teammates receive no health from this path.

**JK3MP** The server filters teammates by instance, life, capacity, radius and PVS. The accepted count sets the award before any debit. Restore health up to its cap and set a two-second cooldown. Confirm no charge for zero recipients and check multi-recipient event feedback separately.

5b35a8b29 owns both recipient passes. Raven defers spending until someone can benefit. The original batched recipient event is separate from changing resources.

### Force team-energy

Mapped blocks `force.team-energy.mp.1`.

**JK2MP** Raven dispatches this team power. JKX PerformImpulse admits only Academy for the team pair. Outcast teammates receive no Force from this path.

**JK3MP** The server filters teammates by instance, life, capacity, radius and PVS. The accepted count sets the award before any debit. Restore Force up to its cap and set a two-second cooldown. Confirm no charge for zero recipients and check multi-recipient event feedback separately.

5b35a8b29 owns both recipient passes. Raven defers spending until someone can benefit. The original batched recipient event is separate from changing resources.

### Force initial

Mapped blocks `force.initial.sp.1`, `force.initial.mp.1`, `force.initial.mp.2`. For changes since this baseline see [F0 campaign ranks](#f0-campaign-ranks) and [F0 arena ranks](#f0-arena-ranks).

**JK2SP** Spawn arguments carry rank keys. Restore clamps jump and reads energy before setting a new clock-relative regen delay. Script setters can replace ranks. The old FindJK2ForceBinding candidate only finds names. NPC class grants in WP_InitForcePowers require a separate profile comparison.

**JK3SP** Restored spawn keys and Event_SetActor cover common ranks plus ForceRankJK3 names. Authored grants remain distinct from the MP cost table. Compare a restored rank against subsequent scripted reassignment.

**JK2MP** SpawnToPoint applies personality ranks for Outcast arena bots. ForceRank reads authored levels unless a valid test override is active. This does not validate arbitrary human Outcast userinfo using Raven’s point budget.

**JK3MP** SpawnToPoint initializes Academy ranks before SpawnSabersJK3MP and starting inventory. The server legalizes rank and alignment. The general respawn reset is distinct from initial point allocation.

65087a933 owns campaign restoration, cb9f684d8 authored setters and b097fec96 MP reset. A rank lookup is not a grant.

### Force eligibility

Mapped blocks `force.eligibility.sp.1`, `force.eligibility.sp.2`, `force.eligibility.mp.1`, `force.eligibility.mp.2`.

**JK2SP, JK3SP** Common checks reject dead, hidden, spectating or noclip players and camera, GUI and vehicle ownership. Individual powers check rank and cost. No single gate represents every power. Verify an exhausted player can still release an active channel.

**JK2MP, JK3MP** Impulse checks precede individual cost checks. RunHeldPowers handles separate sustained requests and orders Grip before Lightning. The per-victim Raven gate includes duel and suppression checks. A successful local request cannot prove target eligibility.

### Force lifecycle

Mapped blocks `force.lifecycle.sp.1`, `force.lifecycle.sp.2`, `force.lifecycle.mp.1`.

**JK2SP** Held selection derives command bits. Grip validates a target and unwinds on release or lost eligibility. The binding and the actual channel have separate lifetimes. Check interrupted Grip and direct button takeover.

**JK3SP** Start records per-power deadlines. Update stops expired or forbidden powers and ticks Rage. Stop releases power state. This path handles timed Academy powers. Drain and inherited held powers have independent teardown.

**JK2MP, JK3MP** ApplyForceImpulse handles taps while RunHeldPowers checks trick targets and hand ownership, then Grip and Lightning. StopGrip clears the held target. Replay separates command intent from server effects. A transition through knockdown or spectator state needs a channel-specific release check.

### Force dispatch

Mapped blocks `force.dispatch.mp.1`.

**JK2MP** Local edge queues one impulse for a selected tap while sustained bindings synthesize button bits. The seven selectable slots omit Raven’s additional team and alignment choices.

**JK3MP** Academy shares the selected binding loop. Seeing uses a dedicated impulse and team powers bypass it in PerformImpulse. Choosing an Academy-only power through the seven-slot list cannot reproduce the full retail selection. Check selection separately from direct binds.

370124aee identifies the held input loop and 6b9bf9d5b the impulse route.

### Force button

Mapped blocks `force.button.sp.1`.

**JK2SP** The initial down edge latches a selection. Direct Grip or Lightning clears the console latch. Release removes the held choice. Changing selection while held does not retrigger a tap. Verify direct takeover and release.

**JK3SP** Academy extends name lookup after the non-cycling jump slot. Drain uses a console channel and timed powers trigger directly. Direct input overrides the latched binding. Confirm held Drain cancellation separately from tap powers.

8a65869b4 anchors the shared latch and 2d81aaaa9 the extended name lookup.

### Force reserve

Mapped blocks `force.reserve.sp.1`, `force.reserve.sp.2`, `force.reserve.sp.3`, `force.reserve.mp.1`, `force.reserve.mp.2`, `force.reserve.mp.3`.

**JK2SP** Player regeneration gates new frames, life, deadline, time scale and flying saber. Jedi upkeep uses a separate actor update. One unit per eligible step. Compare elapsed deadlines during a held channel and after release.

**JK3SP** Academy additionally blocks active powers, Grip, healing and Lightning. ForcePowerDrain clamps player spending and recovery doubles the step during Rage fatigue. Actor spending cannot be inferred from player drain. Check interrupted casts and recovery at equality.

**JK2MP** BeginMove checks levitation, trick, Speed, saber flight and held powers before granting one pulse. An overdue pulse below capacity adds one or six with Boon and sets now plus interval. Spending remains action-specific.

**JK3MP** BeginMove also tests special saber moves and derives a lone-duelist interval. RegenerateForceJK3MP advances from the old deadline even at capacity. Blocked frames reset the deadline. Compare multiple overdue intervals with Boon and with a special move active.

2d81aaaa9 owns SP regen, 358aeedae Jedi upkeep and 985cfba13 the Academy replay clock. The named spend sites are examples, not exhaustive.

### Force charged-jump

Mapped blocks `force.charged-jump.sp.1`, `force.charged-jump.mp.1`.

**JK2SP, JK3SP** Both SP WP_ForcePowersUpdate paths bypass this routine for the human player. The button accumulator is commented out and AI supplies a requested charge. JumpWithClearance consumes a tactical charge and tests support. Human held ascent belongs to ExtendForceJump. Compare an NPC losing support before launch.

**JK2MP, JK3MP** Both MP sources define METROID_JUMP. The optional automatic charge branch is guarded, but selected Levitation can supply stored charge before release. BeginMove instead tracks held ascent from jumpStart. The linked block is the alternate live path. No stored-charge release velocity is demonstrated. Do not equate it with ordinary jump prediction.

78cf7d852 is AI clearance and f2ca53dbb is player ascent. OpenJK retains the SP split at codeJK2/game/wp_saber.cpp 8351 and code/game/wp_saber.cpp 14275. The MP header yielded a provisional clangd block, so the binding uses the compiled BeginMove caller.

### Force throw

Mapped blocks `force.throw.sp.1`, `force.throw.sp.2`, `force.throw.mp.1`, `force.throw.mp.2`.

**JK2SP, JK3SP** SP chooses a target before separating loose object, trooper, Jedi and rigid body. Absorb can reduce the effective Jedi request to zero. Native impulse uses the body center and bounded mass. A consumed attempt need not move a target.

**JK2MP, JK3MP** Both MP simulations pay 20 and request a gesture. Authority scans clients, restricting rank one to the aimed player and higher ranks by arc, PVS and trace. A close Pull can toss an equipped weapon. The client loop does not launch loose world items. Compare an enemy holding a weapon with the same item on the floor.

0a452145c selects SP targets, 6df3a4798 handles loose objects. 9f550f5d6 and 7f00cf001 divide MP scan from target mutation. The historical Outcast partial loose credit does not demonstrate a free item push.

### Force counter

Mapped blocks `force.counter.sp.1`, `force.counter.mp.1`.

**JK2SP, JK3SP** Jedi resistance checks facing, active movement and paired ownership before rank and random knockdown decisions. The resistance result can consume the attack even when the actor stays paired. Compare an unrelated caster with the actual lock partner.

**JK2MP** ApplyThrow derives moving defense, then requires CanThrow and ground for a counter gesture. Raven forbids airborne counters. JKX still uses defense rather than the accepted counter for knockdown. Compare grounded and airborne victims at equal distance.

**JK3MP** The same shared calculation lacks the Siege Pull orientation gate. Raven refuses a defender facing more than 60 degrees away. OpenJK reads level.gametype instead of the cvar and retains the angle. A grounded fleeing target may counter in JKX.

5e4f5aa36 and 2ace42277 distinguish SP resistance from the MP moving rank calculation.

### Force trick

Mapped blocks `force.trick.sp.1`, `force.trick.sp.2`, `force.trick.mp.1`, `force.trick.mp.2`.

**JK2SP** Rank four starts a timed remote camera. Its input handler detects a new recast edge, rank loss, deadline, jump or lost subject and clears control. The transition back to normal input belongs to the camera. ClearJK2MindTrick only clears target tags. Compare recast with the original held press.

**JK3SP** Academy also checks Sight and vehicle eligibility before NPC control. A timed remote view shares cancellation with Outcast. Rank three armed targets and vehicle handling differ from rank four possession. Check rank loss with an active camera.

**JK2MP** Rank one uses aim, higher levels use bounds and rank three includes PVS. The update removes stale recipients by spawn identity. Expiration or visible hostile action clears concealment. Verify slot reuse with a different spawn ID.

**JK3MP** Academy rejects a busy saber or flag carrier, chooses a rank radius and tests rank-two angles. Update removes a viewer with active Seeing. The per-viewer mask must clear only the revealing viewer. Compare two observers with different Sight deadlines.

63af3d598 owns onset and release of temporary control. d7b1f6448 is adjacent tag cleanup. 6b9bf9d5b connects MP Seeing to mask removal.

### Force grip

Mapped blocks `force.grip.sp.1`, `force.grip.sp.2`, `force.grip.sp.3`, `force.grip.mp.1`, `force.grip.mp.2`, `force.grip.mp.3`, `force.grip.mp.4`.

**JK2SP, JK3SP** The player checks eligibility and resistance before attaching a target. Rank one ends on a deadline while higher ranks require held input. UpdateGripHold can reject continuation. Check a lost target and a resisted start independently of the cast cue.

**JK2MP, JK3MP** RunHeldPowers prioritizes Grip. The aimed victim must pass teammate and prior-grip filters. Authority rechecks identity, distance, angle and trace before damage. Rank one does not move the victim. Higher ranks lift or steer and squeeze. Release and invalidation stop the grip with cooldown. The Academy MP active Absorb exemption is unresolved without that power.

2c2923497 handles SP attachment and upkeep. MP damage at 7f00cf001 and cleanup at dddb2faed are separate decisions.

### Force lightning

Mapped blocks `force.lightning.sp.1`, `force.lightning.sp.2`, `force.lightning.sp.3`, `force.lightning.mp.1`, `force.lightning.mp.2`, `force.lightning.mp.3`.

**JK2SP, JK3SP** The campaign channel suppresses competing powers, advances its tick and pays before choosing narrow or wide fire. The wide cone tests range, direction, visibility and obstruction, then resolves immunity and defense. Compare two eligible targets and one behind solid cover.

**JK2MP** Held input checks weapon timing and Grip first. Authority traces a ray below rank three or scans the visible fan above it. Damage checks instance and friendly fire. Full defensive power conversion is unavailable.

**JK3MP** The same scan reaches a one or two point damage roll without the Academy melee multiplier. Raven doubles rank-three two-handed Lightning with WP_MELEE and adjusts damage for Absorb. OpenJK also changes a fixed 100 cap to forcePowerMax. Compare melee and saber with identical draws.

6438c2a8f and 0a8d4362e split the SP traces. 5a73b003b and 9f550f5d6 locate their distinct damage owners.

### Force cast-glow

Mapped blocks `force.cast-glow.sp.1`, `force.cast-glow.mp.1`.

**JK2SP, JK3SP** Actor presentation checks push and grip deadlines and validates the victim owner before placing hand or body glow. Hidden actors, cinematics and missing views clear handles. First person excludes the victim body pass on the local actor. Compare release and camera takeover.

**JK2MP** The actor hook also runs in MP but reads campaign keys while MP writes predicted gesture and grip state. No corresponding MP timer bridge was found. Check a remote target during a push.

**JK3MP** The same hook lacks the predicted-state bridge. Raven additionally supports a render-to-texture path. No demonstrated transition from following the hand to a fixed expanding distortion. Compare the first 200 ms against later frames.

358aeedae anchors the SP reader. MP links identify the disconnected input boundary only.

### Force seeing

Mapped blocks `force.seeing.sp.1`, `force.seeing.mp.1`.

**JK3SP** Academy toggles a timed local reveal. The actor presentation path checks the local player and active rank before requesting Sight. Twenty energy buys 5, 10 or 20 seconds. Compare expiration and hidden targets with the independent Mind Trick exclusion.

**JK2MP** Outcast MP ForceSeeing checks health, early cancellation and usability. PerformImpulse restricts the Seeing command to Academy. No Outcast activation or corresponding reveal deadline.

**JK3MP** Impulse 49 sets a predicted deadline. The server removes a viewer from the caster mask on active Seeing. Twenty energy buys 10, 20 or 30 seconds. Cancellation requires more than 1500 ms. Verify a second observer stays concealed.

6b9bf9d5b connects prediction and per-viewer removal. Seeing is an MP power in both originals, independent of the Academy-only campaign ability.

### Force protect

Mapped blocks `force.protect.sp.1`.

**JK3SP** Academy cancels Rage before starting Protect. Player and actor damage call the same title-gated modifier after resolving the definition. Protection excludes telefrag, suicide, explicit bypass, certain crush and lethal landing cases. Compare one-point and larger hits at each rank with and without bypass.

**JK2MP, JK3MP** Both Raven MP variants cancel Rage and Absorb before starting Protect. Neither impulse nor held routing supplies a Protect activation. An allocated Academy MP level cannot reduce incoming damage. The campaign modifier explicitly requires JK3SP.

The timer begins at 2f656ea6c. c8b233374 owns damage eligibility. Check simultaneous defenses separately from MP mutual exclusion.

### Force absorb

Mapped blocks `force.absorb.sp.1`.

**JK3SP** The timed defense checks active rank on incoming throws, Lightning and Drain. A positive spend can restore energy and the residual level cannot go below zero. The damage callback treats hostile electrocution separately. Compare a zero spend against a charged attack with almost full energy.

**JK2MP, JK3MP** Retail MP WP_AbsorbConversion limits conversion to Lightning, Drain, Grip, Push and Pull with active Absorb. Neither JKX MP path starts it. No MP rank reduction or conversion gain follows allocation. Applying the campaign helper directly would miss MP eligibility and cap rules.

2d81aaaa9 owns residual rank. The OpenJK Academy Lightning consumer uses forcePowerMax where the release capped energy at 100.

### Force rage

Mapped blocks `force.rage.sp.1`.

**JK3SP** Academy rejects recovery and low health, requiring 25 for a player and ten for an NPC. Starting stops Protect and Absorb. The update removes two health at rank intervals. Ticks and eligible reduced hits preserve one health. Stop subtracts unused duration from ten seconds of recovery. Compare early cancellation against natural expiry.

**JK2MP, JK3MP** Raven MP checks the reactivation deadline and health before cancelling conflicting defenses. The JKX MP player has no equivalent active Rage path. No MP health ticks, boost or recovery lockout. Verify the effect on an actual attack independently of accepting a rank string.

358aeedae owns the stop deadline, distinct from the player regen delay. The campaign power guard prevents leaking these modifiers into MP.

### Force drain

Mapped blocks `force.drain.sp.1`.

**JK3SP** Academy requires 25 to initiate. A grounded, unlit close grab may be resisted. Rank one needs that grab, rank two can trace and rank three can fan after visibility checks. Transfer consumes available Force before health and postpones victim regeneration. The caster can reach 125 percent at rank three. Check interruption before the first delayed grab tick.

**JK2MP, JK3MP** Raven MP uses a held attack with hand, weapon, energy and debounce gates. Damage consumes victim Force and can heal the caster. RunHeldPowers serves Grip and Lightning only. Neither MP variant supplies Drain. The SP health fallback and overheal cannot be assumed for empty MP victims.

2f656ea6c owns selection and 358aeedae owns transfer. Keep the low-energy continuation check separate from the start minimum.

## Reverse discovery of MP interruption and recovery

[KeepGrip](../../src/game/jkx/mp/ForcePowers.h "KeepGrip") is shared by both titles through [DoGripAction](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::DoGripAction"). At rank three within 256 units, JKX previously ignored obstruction and facing. Outcast 85f5846 exempts both. Academy d71d53e and OpenJK retain the obstruction test. A wall should release Academy Grip. Check a covered target and a clear target behind the caster separately. The existing JK2CombatPolicyTest assertion covers Outcast. [ForceRegenIntervalJK3MP](../../src/game/jkx/jk3mp/ForceRegen.h "ForceRegenIntervalJK3MP") handles lone-duelist scaling but lacks Siege class rates. These are source findings without live qualification.

## JKX reverse scope

### Reverse force-hold-immunity

**Reject campaign actors immune to Force holds** · `force.hold-immunity`

CanHoldJK3 gates both Grip and Drain before attachment. The class list changes acquisition independently of force.grip sustain and force.drain transfer.

- **JK2SP** · applies · ForceGrip rejects armored Galak and large actors and branches for droids. Outcast lacks Academy Drain grabs. `game/wp_saber.cpp:ForceGrip`
- **JK2MP** · excluded · Outcast MP ForceGrip uses client target and resistance rules without the campaign class table.
- **JK3SP** · applies · ForceGrip and ForceDrain2 filter armored and monster classes. FP_ForceDrainGrippableEnt further restricts Drain victims. `game/wp_saber.cpp:ForceGrip`, `game/wp_saber.cpp:ForceDrain2`, `game/wp_saber.cpp:FP_ForceDrainGrippableEnt`
- **JK3MP** · excluded · ForceGrip calls ForcePowerUsableOn, which rejects vehicles and Siege NPCs. The Galak and droid switch in direct NPC mind trick handling does not gate Grip. General eligibility is covered by force.eligibility.

JKX caller evidence in `reverseDiscovery` under `force.hold-immunity` covers `jk3sp`.

### Reverse force-selector-cycle

**Cycle the active Force power in both directions** · `force.selector-cycle`

Cmd_ForceBinding_f delegates to CycleJK2ForceSelection. This changes the selected known power. presentation.selector-restore concerns restoring an earlier selection and force.button concerns activation.

- **JK2SP** · applies · CG_NextForcePower_f and its reverse wrap the selectable list and skip unavailable powers. `cgame/cg_main.cpp:CG_NextForcePower_f`, `cgame/cg_main.cpp:CG_PrevForcePower_f`
- **JK2MP** · applies · Both commands reject follow mode and call BG_CycleForce on snapshot state before copying a known power. `cgame/cg_main.c:CG_NextForcePower_f`, `cgame/cg_main.c:CG_PrevForcePower_f`, `game/bg_misc.c:BG_CycleForce`
- **JK3SP** · applies · Academy campaign commands scan the extended list and restore the old index when no alternative qualifies. `cgame/cg_main.cpp:CG_NextForcePower_f`, `cgame/cg_main.cpp:CG_PrevForcePower_f`
- **JK3MP** · applies · Academy checks spectator state and may route to inventory before BG_CycleForce. JKX requires living Classic multiplayer controls. `cgame/cg_main.c:CG_NextForcePower_f`, `cgame/cg_main.c:CG_PrevForcePower_f`, `game/bg_misc.c:BG_CycleForce`

JKX caller evidence in `reverseDiscovery` under `force.selector-cycle` covers `jk2mp`, `jk2sp`, `jk3mp`, `jk3sp`.

### Reverse force-team-power-scaling

**Scale team power range and payout by rank and recipients** · `force.team-power-scaling`

ForceTeamPower shares the same helpers for healing and energy. The rank-dependent range and shared payment gate constrain recipient eligibility before the capped health and energy writes of force.team-heal and force.team-energy. Reference the split amounts without counting a second resource transfer.

- **JK2SP** · excluded · Outcast campaign personal Heal lacks multiplayer team payout.
- **JK2MP** · applies · ForceTeamHeal and ForceTeamForceReplenish search 256, 384 or 512 units and split 50, 33 or 25 by recipient count. JKX PerformImpulse currently gates this path to Academy. `game/w_force.c:ForceTeamHeal`, `game/w_force.c:ForceTeamForceReplenish`
- **JK3SP** · excluded · Academy NPC linked healing uses encounter partners rather than a team radius and split.
- **JK3MP** · applies · Both team functions scale radius by rank and choose awards by eligible count. JKX checks enough energy and the cooldown before target collection. `game/w_force.c:ForceTeamHeal`, `game/w_force.c:ForceTeamForceReplenish`

JKX caller evidence in `reverseDiscovery` under `force.team-power-scaling` covers `jk3mp`.

## Retail-first discovery

### Retail first equipment

Separate weapon eligibility, attack arbitration and the effects of a confirmed hit. A shared animator or projectile owner supplies only part of those decisions.

- excluded · JK2MP × 1, JK3MP × 1 · `FX_ForceDrained`. The FX_ForceDrained call is commented out in each CG_EntityEvent path. The effect definition cannot prove drain feedback.
- supporting `weapon.seeker` · JK2MP × 1, JK3MP × 1 · `FindGenericEnemyIndex`. SeekerDroneUpdate searches for a valid enemy before firing.
- supporting `force.trick` · JK3MP × 1 · `ForceTelepathyCheckDirectNPCTarget`. Check the Academy directly aimed NPC before area mind trick resolution.
- supporting `force.throw` · JK2MP × 1, JK3MP × 1 · `GEntity_UseFunc`. Invoke the target use callback when ForceThrow activates a usable map entity.
- supporting `player.get-up` · JK3MP × 2 · `G_InGetUpAnim`, `G_SpecialRollGetup`. Force processing checks get-up state and lateral recovery input.
- new `player.wall-interruption` · JK3MP × 1 · `G_LetGoOfWall`. Damage or a Force throw can interrupt the current wall attachment.
- supporting `force.grip` · JK2MP × 1 · `InFront`. DoGripAction and seeker searches use the forward-facing predicate to restrict target acceptance.
- new `force.team-recipients` · JK2MP × 1, JK3MP × 1 · `WP_AddToClientBitflags`. Record successful recipients of team healing or Force replenishment for event delivery.
- supporting `player.network-appearance` · JK2MP × 1, JK3MP × 1 · `UI_SkinColor_HandleKey`. UI_OwnerDrawHandleKey changes the selected multiplayer appearance color.
- new `force.mp-presets` · JK2MP × 3, JK3MP × 3 · `UI_ForceConfigHandle`, `UI_SaveForceTemplate`, `UI_TranslateFCFIndex`. Translate selected Force configuration entries and save or reload a named template.
- new `force.mp-allocation-ui` · JK2MP × 2, JK3MP × 2 · `UI_DrawForceStars`, `UI_InitForceShaders`. Register the rank graphics and render the star display from current allocation.
- new `force.mp-validation` · JK2MP × 7, JK3MP × 8 · `UI_ForceMaxRank_HandleKey`, `UI_ReadLegalForce`, `UpdateForceUsed`. Process alignment, point budget and rank changes and submit the legalized Force settings to the server.

## Retail-first scope review

### Scope force-holocron-grant

**Grant a campaign holocron rank** · `force.holocron-grant`

Campaign Force ranks belong to player state. Multiplayer held holocrons have a different lifetime.

- **JK2SP** · applies · Pickup_Holocron - Apply an authored power rank on campaign holocron pickup separately from the MP Holocron mode. `game/g_items.cpp:Pickup_Holocron`
- **JK2MP** · excluded · multiplayer Holocron powers derive from held items instead of permanent campaign rank grants.
- **JK3SP** · applies · Pickup_Holocron - Apply an authored power rank on campaign holocron pickup separately from the MP Holocron mode. `game/g_items.cpp:Pickup_Holocron`
- **JK3MP** · excluded · multiplayer Holocron uses carried artifacts under its game type rules.

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope force-lightning-pose

**Choose one or two handed lightning** · `force.lightning-pose`

UpdateForcePose owns animation requests. Hand eligibility is separate from target selection in force.lightning.

- **JK2SP** · excluded · WP_ForcePowerRun maintains BOTH_FORCELIGHTNING_HOLD. It does not select between one- and two-handed casting.
- **JK2MP** · excluded · The server requests hand extension for lightning. Outcast prediction lacks the equipment-dependent two-handed pose branch.
- **JK3SP** · applies · ForceLightningAnim - Resolve the casting animation and two-handed eligibility on activation and sustained use. `game/wp_saber.cpp:ForceLightningAnim`, `game/wp_saber.cpp:ForceLightningCheck2Handed`
- **JK3MP** · applies · PM_Weapon selects BOTH_FORCE_2HANDEDLIGHTNING_HOLD or BOTH_FORCELIGHTNING_HOLD during the active lightning phase. `game/bg_pmove.c:PM_Weapon`

Discovery evidence in [retail first equipment](jkx-saber-source-inventory.md#retail-first-equipment).

### Scope force-mp-allocation-ui

**Draw Force allocation stars** · `force.mp-allocation-ui`

LegalizedForcePowers validates choices. Rendering rank costs has a different client consumer.

- **JK2SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK2MP** · applies · UI_DrawForceStars - Register the rank graphics and render the star display from current allocation. `ui/ui_force.c:UI_DrawForceStars`, `ui/ui_force.c:UI_InitForceShaders`
- **JK3SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK3MP** · applies · UI_DrawForceStars - Register the rank graphics and render the star display from current allocation. `ui/ui_force.c:UI_DrawForceStars`, `ui/ui_force.c:UI_InitForceShaders`

Discovery evidence in [retail first equipment](jkx-force-source-inventory.md#retail-first-equipment).

### Scope force-mp-presets

**Read and save Force presets** · `force.mp-presets`

MP ForceLoadout validates a submitted selection independently of preset files and translation.

- **JK2SP** · excluded · campaign Force progression comes from player and mission state, outside multiplayer presets.
- **JK2MP** · applies · UI_ForceConfigHandle - Translate selected Force configuration entries and save or reload a named template. `ui/ui_force.c:UI_ForceConfigHandle`, `ui/ui_force.c:UI_SaveForceTemplate`, `ui/ui_force.c:UI_TranslateFCFIndex`
- **JK3SP** · excluded · the campaign uses mission allocations instead of competitive Force presets.
- **JK3MP** · applies · UI_ForceConfigHandle - Translate selected Force configuration entries and save or reload a named template. `ui/ui_force.c:UI_ForceConfigHandle`, `ui/ui_force.c:UI_SaveForceTemplate`, `ui/ui_force.c:UI_TranslateFCFIndex`

Discovery evidence in [retail first equipment](jkx-force-source-inventory.md#retail-first-equipment).

### Scope force-mp-validation

**Legalize and commit multiplayer Force settings** · `force.mp-validation`

LegalizedForcePowers is shared. force.academy-allocation covers Academy cost and alignment only, leaving Outcast and request timing to check.

- **JK2SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK2MP** · applies · BG_LegalizedForcePowers - Enforce rank budget, team alignment and disabled powers on an incoming MP build string independently of the menu. `game/bg_misc.c:BG_LegalizedForcePowers`, `game/g_cmds.c:Cmd_ForceChanged_f`, `ui/ui_force.c:UI_ForceMaxRank_HandleKey`, `ui/ui_force.c:UI_ForcePowerRank_HandleKey`, `ui/ui_force.c:UI_ForceSide_HandleKey`, `ui/ui_force.c:UI_ReadLegalForce`, `ui/ui_force.c:UI_UpdateClientForcePowers`, `ui/ui_force.c:UI_UpdateForcePowers`, `ui/ui_force.c:UpdateForceUsed`
- **JK3SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK3MP** · applies · Cmd_ForceChanged_f - Reinitialize a spectator build immediately or notify an active player about delayed configuration changes. `game/g_cmds.c:Cmd_ForceChanged_f`, `ui/ui_force.c:UI_ForceMaxRank_HandleKey`, `ui/ui_force.c:UI_ForcePowerRank_HandleKey`, `ui/ui_force.c:UI_ForceSide_HandleKey`, `ui/ui_force.c:UI_JediNonJedi_HandleKey`, `ui/ui_force.c:UI_ReadLegalForce`, `ui/ui_force.c:UI_UpdateClientForcePowers`, `ui/ui_force.c:UI_UpdateForcePowers`, `ui/ui_force.c:UpdateForceUsed`

Discovery evidence in [retail first equipment](jkx-force-source-inventory.md#retail-first-equipment), [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay), [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope force-team-recipients

**Encode team power recipients** · `force.team-recipients`

ForceTeamPower grants resources. Recipient masks for event delivery are independent of grant scaling.

- **JK2SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK2MP** · applies · WP_AddToClientBitflags - Record successful recipients of team healing or Force replenishment for event delivery. `game/w_force.c:WP_AddToClientBitflags`
- **JK3SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK3MP** · applies · WP_AddToClientBitflags - Record successful recipients of team healing or Force replenishment for event delivery. `game/w_force.c:WP_AddToClientBitflags`

Discovery evidence in [retail first equipment](jkx-force-source-inventory.md#retail-first-equipment).

## Retail-first implementation review

Source comparison against `3f31f11e2`. Each block names the primary implementation under review. The linked scope lists the retail functions and variant exclusions. A primary owner does not establish a one-to-one binding for every helper. Runtime tests and unconfirmed axes remain separate.

### Implementation force-holocron-grant

[Grant a campaign holocron rank](#scope-force-holocron-grant)

- **JK2SP, JK3SP** · Before F8, neither native pickup conversion nor campaign grant dispatch supplied a tagged holocron. [F8](#f8-presentation) maps `force.holocron-grant.sp.1` to the item touch, grant and datapad paths. Model availability limits placement.

### Implementation force-lightning-pose

[Choose one or two handed lightning](#scope-force-lightning-pose)

- **JK3SP** · partial · `force.lightning-pose.sp.owner1` · `src/game/jkx/gamesys/PlayerAnimation.inl:idPlayer::UpdateForcePose`. UpdateForcePose chooses lightning start and hold from rank and current torso clip. It does not independently reproduce the Academy two-handed equipment predicate.

Additional variants reviewed against `2909bd671`

- **JK3MP** · missing. UpdateAnimState asks ForceHandPose for the network actor. Both lightningUntil and gripUntil return BOTH_FORCEGRIP_HOLD, so neither the single nor two-handed lightning hold is selected.

### Implementation force-mp-allocation-ui

[Draw Force allocation stars](#scope-force-mp-allocation-ui)

- **JK2MP, JK3MP** · initially missing. See [F0 allocation editor](#f0-allocation-editor) for the competitive rank editor and star shaders.

### Implementation force-mp-presets

[Read and save Force presets](#scope-force-mp-presets)

- **JK2MP, JK3MP** · [F0 multiplayer presets](#f0-multiplayer-presets) adds named template selection and persistence after the initial userinfo-only implementation.

### Implementation force-mp-validation

[Legalize and commit multiplayer Force settings](#scope-force-mp-validation)

- **JK2MP** · missing. SpawnToPoint applies Outcast bot ranks or default spawn settings. InitForcePowersMP is Academy-only and does not legalize human Outcast build requests.
- **JK3MP** · partial · `force.mp-validation.mp.owner1` · `src/game/jkx/mp/ForceLoadout.inl:InitForcePowersMP`. SpawnToPoint invokes InitForcePowersMP and LegalizedForcePowers with mastery cap, team side and disabled mask. Mid-session spectator updates and UI validation remain separate.

### Implementation force-team-recipients

[Encode team power recipients](#scope-force-team-recipients)

- **JK2MP** · missing. PerformImpulse gates ForceTeamPower to JK3MP, so Outcast cannot publish recipient masks through that path.
- **JK3MP** · missing. ForceTeamPower applies accepted grants and logs targets. It does not serialize the retail event recipient bitset alongside these changes.

## Open outcome review at d4b7b7584

These findings trace the remaining open outcomes to active callers or missing dependencies. Each block identifies the primary owner for comparison. Source findings do not establish runtime verification.

### Review force-hold-immunity

- **JK2SP** · Reject campaign actors immune to Force holds · partial · `src/game/jkx/gamesys/PlayerForce.inl:CanGripJK2Actor` · `force.hold-immunity.sp.review1`. UpdateJK2ForceGrip tests CanGripJK2Actor at acquisition and continuation, rejecting teammates, hidden, bound, immune and non-grippable actors. Class-specific eligibility also depends on converted flags. [Prior evidence](#reverse-force-hold-immunity)
- **JK3SP** · Reject campaign actors immune to Force holds · partial · `src/game/jkx/force/Powers.h:CanHoldJK3` · `force.hold-immunity.sp.review2`. Player grip and ForceDrainJK3 query CanHoldJK3 for emplacements, hazard troopers, Rancors and Wampas. Drain adds rocket troopers and other creature exclusions. The NPC caster and all authored classes remain unqualified. [Prior evidence](#reverse-force-hold-immunity)

### Review force-selector-cycle

- **JK2SP, JK3SP** · Cycle the active Force power in both directions · partial · `src/game/jkx/gamesys/PlayerForce.inl:idPlayer::CycleJK2ForceSelection` · `force.selector-cycle.sp.review1`. Cmd_ForceBinding_f sends forceNext and forcePrev to CycleJK2ForceSelection. It wraps over unlocked ranks, adding campaign powers only for Academy. The order and skip rules still need comparison to the retail selector. [Prior evidence](#reverse-force-selector-cycle)
- **JK2MP, JK3MP** · Cycle the active Force power in both directions · partial · `src/game/jkx/gamesys/PlayerForce.inl:idPlayer::CycleJK2ForceSelection` · `force.selector-cycle.mp.review2`. The console commands cycle unlocked ranks through CycleJK2ForceSelection only for an active Classic multiplayer HUD and a living participant. The list omits dedicated MP powers, including team grants. [Prior evidence](#reverse-force-selector-cycle)

### Review force-team-power-scaling

- **JK2MP** · Scale team power range and payout by rank and recipients · missing. Cmd_ForceTeamPower_f and PerformImpulse both require JK3MP. The shared scaling helpers have no Outcast MP team-power caller despite retail ForceTeamHeal and ForceTeamForceReplenish. [Prior evidence](#reverse-force-team-power-scaling)
- **JK3MP** · Scale team power range and payout by rank and recipients · implemented · `src/game/jkx/mp/Player.cpp:jkxMultiplayerPlayer::ForceTeamPower` · `force.team-power-scaling.mp.review1`. PerformImpulse reaches ForceTeamPower only on Academy MP. It counts eligible visible teammates within 256, 384 or 512 by rank before awarding 50, 33 or 25 for one, two or more recipients respectively. These match both retail team-power scale tables. [Prior evidence](#reverse-force-team-power-scaling)

## Shared Lightning fan

Raven's ForceShootLightning checks distance to the nearest point of the bounds and aim toward the center. Outcast 85f5846 and Academy d71d53e retain separate radii in SP and MP. OpenJK keeps these tests. JKX introduced MP range and projectile filters in e262cb790 and 9a5d68482. The SP and MP area passes now share [LightningTarget](../../src/game/jkx/force/Lightning.h "LightningTarget") and [LightningProjectileTarget](../../src/game/jkx/force/Lightning.h "LightningProjectileTarget"). The strict distance limits are 512 and 300 respectively. The cone includes 0.5. Both exclude the caster's projectiles except thermals. The SP positive range test rejects unordered inputs, which cannot describe a valid target.

The callers still own PVS setup, thermal identification, trace order, damage and prediction authority. The narrow ray and activation clocks are unchanged. The extracted predicates have no side effects or dispatch changes, so dependent command, contact and lifecycle callers retain their reviewed scope.

| Blocks | Variants | Compilation | Fixture | Live check |
|---|---|---|---|---|
| force.lightning.sp.2 and force.lightning.mp.2 | All four | Release linked | JK2CombatPolicyTest passed | Both SP and Outcast MP passed. Academy MP fan-out unverified |

## Campaign reserve

Raven WP_ForcePowerDrain is a balance operation in both SP trees. JKX also delays recovery after selected actions. The nine calls to [SpendForcePower](../../src/game/jkx/sp/force/Powers.inl "SpendForcePower") preserve the caller's sampled energy, clamp, callback ordering and 1000 ms recovery write. Speed, Heal, Throw, Telepathy, Lightning, jumps and Academy launches pay at the same points as before. Grip continues refreshing its own deadline. The separate Academy Drain path retains its own transfer rules.

[ForceHealAmount](../../src/game/jkx/sp/force/Powers.inl "ForceHealAmount") supplies both the initial budget and subsequent ticks. Outcast uses one point and Academy uses difficulty. Academy's [DebounceForceDeactivateTime](../../src/game/jkx/jk3sp/force/Powers.inl "DebounceForceDeactivateTime") checks the active toggles before setting the new deadline. Speed can start only once its old timer has expired. Thus including the previous Speed deadline cannot shorten its own lockout. JKX still counts Drain among active campaign powers, unlike the retail toggle list. See ce55996c64, 981fa72645, 2d81aaaa99 and c2df8c14b for the original paths.

| Blocks | Variants | Compilation | Fixture | Live check |
|---|---|---|---|---|
| force.reserve.sp.1, force.heal.sp.1 and force.lifecycle.sp.2 | Both SP, Academy toggles only | Release linked | Heal amount passed | See batch results below |

## Multiplayer recovery

Raven WP_ForcePowersUpdate and WP_ForcePowerRegenerate in both w_force.c files use a normal grant of one and a Force Boon grant of six. [ForcePowerRegenerate](../../src/game/jkx/mp/ForceRegen.h "ForcePowerRegenerate") caps the integrated grant at 100 energy. In [Outcast](../../src/game/jkx/jk2mp/ForceRegen.h "RegenerateForceJK2MP") only a strictly overdue, eligible command below capacity restarts the deadline from now. [Academy](../../src/game/jkx/jk3mp/ForceRegen.h "RegenerateForceJK3MP") advances even at capacity, catches up from its previous deadline and resets it while blocked. Compare cfa021dbd and 985cfba13. The existing BeginMove checks still own blocking, Boon expiry, special moves and lone-duelist scaling.

| Blocks | Variants | Compilation | Fixture | Live check |
|---|---|---|---|---|
| force.reserve.mp.1 and force.reserve.mp.3 | Both MP | Release linked | JK2CombatPolicyTest passed | Outcast recovery and Academy Power Duel passed |

## Multiplayer policy

Both multiplayer players consume [GripDuration](../../src/game/jkx/mp/ForcePowers.h "GripDuration"), [GripTransportSpeed](../../src/game/jkx/mp/ForcePowers.h "GripTransportSpeed") and [GripSqueeze](../../src/game/jkx/mp/ForcePowers.h "GripSqueeze") through ForceGrip and DoGripAction. Raven limits transport updates to reduce network traffic. Rank one holds for 5000 ms, ranks two and three for 4000 ms. The latter ranks allow one squeeze after 3000 ms. The hand state retains its wire values. MP Speed stays active at its deadline. Both titles retain the same Mind Trick duration and JKX recipient bit calculation. Eligibility and effect delivery remain with their callers. See dddb2faed, 76d54c8b6 and cfa021dbd.

The source review keeps two gameplay corrections separate from this move. See the [rank-three obstruction correction](#multiplayer-grip-obstruction). Raven ForceHeal and bg_pmove forcePowerNeeded give Academy 5/10/25 health at costs of 65/60/50, also present in OpenJK. Before the [Heal correction](#ranked-multiplayer-heal), JKX applied Outcast's 10/25/50 for 25 to both MP titles. Check each rank at cost minus one, exact cost and near the health cap on both prediction and authority before changing the Academy path.

| Blocks | Variants | Compilation | Fixture | Live check |
|---|---|---|---|---|
| force.grip.mp.1 and .4, force.trick.mp.1, force.speed.mp.1, force.eligibility.mp.1 | Both MP | Release linked | Native combat policy passed | Outcast Grip and Speed, Academy Mind Trick passed |

## Force selection

[FindForceBinding](../../src/game/jkx/gamesys/ForceBindings.h "FindForceBinding") resolves the same seven case-insensitive names for the Classic cycle and the MP held-action loop. The campaign adapter also accepts direct Jump and resolves Academy-only names after the common table misses. The cycle skips Jump. MP keeps the selector source, explicit button priority, new-frame edge and reliable impulse delivery from 370124aee and 4788b0bb1. The table is JKX input policy. Raven's rank initialization and power costs are separate decisions.

| Blocks | Variants | Compilation | Fixture | Live check |
|---|---|---|---|---|
| force.selector-cycle.sp.review1 and force.selector-cycle.mp.review2 | All four | Release linked | Source comparison of valid names, unknown names and Jump | Direct powers exercised. Generic MP selection button unverified |

## Force batch qualification

On 2026-12-19 the development build through a66989632 linked and staged the same JKX DLL (`4A16B2B8D97A08AA7F05CD0A53D7B31A6DD38632A4AA5B578494A99E53B33B72`). The Release native combat policy target compiled and passed, including rank, mask, radius, owner, clock and saturation checks. The gameplay scores stay unchanged by structural extraction.

Use `JKX_TEST_RENDER_API=vulkan` for the visible Force fixtures and MP prediction clients on this Intel machine. The initial Pit GL session failed before the cast in `igxe2hpgicd64.dll+0x13CDD9` with a read at 0x120. The isolated profile had shadow mapping enabled. The offset matches five earlier dumps. This does not isolate a particular rendering operation. Preserve the crash as a separate unresolved GL issue. The test selector retains the previous GL default and explicit renderer requests.

Run `python tools/tests/force_cast_runtime.py --q4 <base> --lightning both` to check the rank-three cone against two passive targets on level support. The first probe had a tokenized script path and unsupported target placement on Pit. The final fixture verifies script samples and rejects a target leaving world bounds. On Pit and Yavin1b, front health fell from 500 to 480, rear health stayed 500, energy sampled 90, 90, 94 and the recovery deadline was 900 ms after the next tick. The active timer cleared on release.

Outcast MP `--fanout` produced 65 simultaneous victim ticks. All three clients saw 22 pulses. The baseline used at most 2963 of 4096 bits in this session. This checks local fan-out and presentation without claiming Academy MP fan-out or packet-loss coverage.

The remaining loopback cases used `tools/tests/jkx_mp_prediction.py` with isolated clients and the same staged module.

| Variant and command | Observation |
|---|---|
| JK2MP `--recovery 3` | Heal took health from 49 to 99. Speed started and cancelled. Reconciliation reached 45 energy with Speed inactive and 99 health. |
| JK2MP `--grip 3` | Prediction and authority agreed on 16544 ms start, 20560 ms stop and 3000 ms cooldown. The lifted target ended at 52 health. |
| JK3MP `--academy-contact --trick 3` | The predicted mask replicated. The viewer entered concealment and exited it. |
| JK3MP `--academy-spawn duel8 --power-regen --clients 3` | All three server slots advanced from 51 to 100 one point at a time. Clients reproduced 49, 48 and 49 of 50 exact timing tuples at intervals of 200, 120 and 200 ms. Each exceeded the fixture threshold of 40. Four samples lacked an exact predicted match. |

The Academy Force fixture passed Protect, Absorb, Sight, Rage, Drain transfer, counter, Heal and autonomous casting checks. Outcast's 27 jump cases included a saved flip and ranks zero through three with measured rises of 31.4, 95.0, 189.2 and 380.0 units.

Yavin1b rank three rose 379.5 units and spent 65 energy. The Speed long leap reached BOTH_FORCELONGLEAP_LAND. The right wall rebound and its reload both reached a minimum of 85 energy and recovered to 95 on the ground. On Pit, Heal played the full-body start, stop and idle sequence. Mind Trick preserved the 22168 ms charm deadline across reload, expired normally and restored possession, firing and movement before release. These checks cover named commands and dedicated cast buttons. The generic MP Force button and Academy MP wide Lightning remain source-reviewed only.

## Ranked multiplayer Heal

Academy d71d53e code in w_force.c (ForceHeal) and bg_pmove.c (forcePowerNeeded) agrees with OpenJK. Impulse 57 now selects 5/10/25 health at 65/60/50 Force on both Academy simulations. Outcast retains 10/25/50 for 25. The server alone writes health. At the cap a partial award still consumes full cost. The native combat policy fixture covers rejection, exact cost and clipping. Broader WP_ForcePowerUsable checks remain partial.

## Multiplayer Grip obstruction

DoGripAction now uses the server trace before refreshing the victim state, moving or damaging the target. An intervening solid calls StopGrip with the existing 3000 ms cooldown at all Academy ranks. Outcast retains its rank-three exception. Both permit turning away at rank three within 256 units. The native policy checks isolate trace results from distance and facing. Active Absorb interactions remain separate.

## MP Heal and Grip qualification, 2026-12-19

Release game module SHA-256 `53780D71BB23BFB35CADCF4712DDE60F3461029D9BA8BC16694ABDFAD871F429` matched both the linked JKX output and the staged DLL. The native combat policy fixture passed. Two-client Vulkan loopback used isolated prediction profiles and the Outcast and Academy Pit fixtures. Academy waits for spawn overhealth to decay and applies 720 ms of Lightning input before Heal. Values below compare matching server and client frames after regeneration.

| Scenario | HP before and after Heal | Force immediately after cast | Reconciled frame and Force |
|---|---|---:|---|
| Academy recovery 1 | 35 to 40 | 35 | 3766, 67 |
| Academy recovery 2 | 35 to 45 | 40 | 3573, 70 |
| Academy recovery 3 | 35 to 60 | 50 | 3575, 80 |
| Outcast recovery 3 with Speed | 49 to 99 | 75 | 1635, 45 |

Clear-line rank-three Grip in each title lasted 4016 ms, consumed 30 Force and ended with a 3000 ms cooldown. The victim landed at 52 HP after one squeeze. The native assertions cover blocked traces, facing away, range and bot reserve thresholds. The live arena did not put a wall between players during Grip or force a bot Heal decision.

### Academy multiplayer Lightning holds

Academy PM_Weapon checks WP_MELEE and activeForcePass above rank two. The shared ForceHoldMP selector at 78b411652 applies this to Academy alone. The server and both clients agreed on the normal rank-three armed cast, normal rank-two melee cast and two-handed rank-three melee cast. The initial runs exposed late arc loads. Declaring the four Academy player dependencies at spawn cleared that failure in all three reruns on module 172021737700. Outcast rank-three Lightning and both titles’ rank-two Grip also passed the two-client checks. These observations cover poses and media loading only. Damage and Absorb have separate requirements.

### Campaign Lightning channels

Academy's ForceLightningAnim and ForceLightningCheck2Handed in game/wp_saber.cpp choose a hold immediately unless the chosen start is still active. Rank three accepts WP_NONE, melee or an extinguished saber. Outcast retains its explicit start. Both leave the legs available for movement. Player and Jedi now choose through the same decision and match release to the torso that still owns the cast. Superseding pain and script poses must survive. The bindings at 2524a366b and aafb2c142 previously selected the one-handed start on both titles. Damage, cost and emitter placement remain independent decisions.

The staged 871DE19330BA Pit and Yavin1b tests observed one-handed Outcast and two-handed Academy rank-three holds and matching releases. Neither took the legs. Both damaged the forward target from 500 to 480, left the rear target at 500 and regenerated from 90 to 94. This is pose evidence. The extra Academy two-hand damage and drain are outside this result.

### Levitation overrides

In both MP titles BG_ForcePowerDrain replaces a nonzero Levitation request with a velocity tier divided by rank. BeginMove and the Academy wall owner call the same debit. See [the ascent and replay evidence](jkx-player-source-inventory.md#multiplayer-levitation-cost). The charge-release path and the other Force costs remain separate.

### W3 door targets

Raven 85f5846 and d71d53e and the OpenJK SP and Academy MP counterparts require a stationary force-enabled door under direct aim. [ForceDoor](../../src/game/jkx/force/Door.h "ForceDoor") runs alongside existing loose-object and player handling. Only the server issues multiplayer activation. See [endpoint and test details](jkx-world-source-inventory.md#w3-force-door-activation). Other throw outcomes retain their existing evidence.

### W8 forced Protect

Academy SP NPCs knowing Protect enter WP_ForcePowerStart directly on outdoor acid exposure. StartTimedPowerJK3 shares the active deadline and sound with a voluntary activation. Input eligibility, gesture and toggle debounce remain on the command path. An already active NPC skips both refresh and damage. Players still request damage. See [W8](jkx-world-source-inventory.md#w8-acid-exposure-and-protection).

### F0 multiplayer presets

Both retail MP clients reserve index zero for Custom, keep a side-specific list and retry the opposite folder when a template is missing. JKX uses names instead of transient feeder offsets. [The preset command](../../src/game/jkx/mp/ForceTemplate.inl "Cmd_ForcePreset_f") lists imported and saved builds. Use `forcePreset load Knight`, `forcePreset save mybuild` and `forcePreset custom`. Saving writes the 18 requested ranks, side and mastery to a title-specific profile directory. Loading only changes userinfo. Server legalization and timing belong to `force.mp-validation`.

The native roster export imports both sides into title-specific declarations. The retail archives contain five light and five dark templates per title. Existing roster conversion and SP console registrations retain their roles. Build-time assertions cover invalid names, sides, ranks and line endings. F9 still needs both roster exports, a Custom → preset → Custom round trip, profile save/reload and rejection of a malformed file without changing the prior request.

### F0 arena ranks

Raven Outcast 85f5846 and Academy d71d53e share the 18-power order and cumulative budget. In both, zero mastery means rank seven. Only Academy writes back the repaired server setting. Outcast checks proficiency before free saber grants and any disable mask forces its baseline jump and saber kit. Academy restores disabled proficiency and defense separately before checking prerequisites. Preserve safe rejection of out-of-range levels even where the original trusted a digit.

[Spawn allocation](../../src/game/jkx/mp/ForceLoadout.inl "InitForcePowersMP") follows team and class selection. Outcast profile requests now use the same budget as human requests. The explicit test arsenal stays independent. Academy class powers replace personal requests, including neutral alignment and no automatic jump. Per-class levels above three cannot fit the existing two-bit field and fail arena export. Outside Siege, Academy bots get the retail post-budget skill grants. Regenerate Siege declarations before live use.

Q4 supplies userinfo, serverinfo and command replay. Outcast samples the replicated inputs on a new life. A late observer cannot recover a superseded request from those fields alone. Check this in F9 alongside death, reconnect, rejected edits, bot profiles and class changes. Academy retains the existing 37-bit allocation payload. The earlier Academy-only path in 443ba3550 predates this split. Source review and compilation are separate from fixture and live evidence.

### F0 campaign ranks

The initial comparison above predates the F0 changes. In Outcast 85f5846 and Academy d71d53e, WP_InitForcePowers resets the entry debounce. Academy ClientSpawn also refills the carried reserve with health and shields unless KEEP_PREV applies. Save restoration keeps the saved dictionary and deadline. Campaign progression uses neither MP budgets nor submitted presets.

[Script rank mapping](../../src/game/jkx/sp/script/ForceRanks.h "ForceRankSP") distinguishes NPC and player field names, checks integer levels and admits Academy offense through SS_STAFF. That exception permits a style ID without widening ordinary level tables. Outcast courtyard, Doom Comm and Cairn scripts require ranks above the previous converter caps. Jaden starts without throw until the Yavin scripts grant it. The allocation page now reads the player's own key.

Outcast's ten supported duelist definitions already encode the class table. Four additional Jedi profiles require the NPC asset producer before checking their class grants. Academy NPCs with authored pools now start at the configured maximum and honor their own recharge delay and increment after Drain. Active powers suspend recovery. The separate F1 reserve audit still covers individual spending and interrupt paths.

| Mapping | Input and expected result | Build | Fixture | Live check |
|---|---|---|---|---|
| force.initial.sp.1 JK2SP | Carry energy, clear entry deadline, accept throw rank 3 | Release | CampaignForceRanks passed | Kejim and Pit pending F9 |
| force.initial.sp.1 JK3SP | Refill on ordinary entry, preserve KEEP_PREV, teach throw by script | Release | CampaignForceRanks and SaberSweep passed | Regenerate Jaden and scripts, compare Yavin1b transition and save restore at F9 |
| force.reserve.sp.3 JK3SP | 200-point pool, two-point recovery every 50 ms, no early refill | Release | ForceReserve passed | Regenerate Academy duelist profiles and check Drain at F9 |

### F0 allocation editor

In either MP HUD, open `forceMenu` and use the arrows or D-pad to edit a local draft. Enter activates the selected row. Escape discards the draft. Siege uses class powers. The native jk2-bots and jk3-bots exports supply the star and circle artwork and 26 localized menu keys per title. DrawForceStarsMP uses the release sizes of 16 units in Outcast and 24 in Academy. OpenJK later used 16 in Academy.

The server validates the request at spawn or on a spectator edit. The late-observer limitation in the earlier F0 note is addressed by publishing Outcast's active ranks in server-owned `ui_forceActive`, keyed by spawn and life. This keeps edits for the next life separate from the current allocation. Academy retains its existing snapshot. Academy's UI_JediNonJedi_HandleKey still depends on the mode rules supplying a Jedi versus Mercenary role. Once available, check switching roles and revalidating the budget on each team.

| Mapping | Fixture evidence | Pending F9 live checks |
|---|---|---|
| force.mp-allocation-ui, both MP | ForceMenuTest checks paid and free ranks, dependencies and restrictions | Start with 7-1-010000000000000000 at mastery 7, select Heal and raise it once. Cancel must preserve the request. Apply must request 7-1-110000000000000000. Check disabled alignment and both HUD settings. |
| force.mp-validation, both MP | Local allocation fixtures cover the draft only | Verify respawn, spectator changes, bot profiles and Siege exclusion. Join late and reverse userinfo and snapshot arrival order. Reject a spoofed active allocation. |

### F1 input and reserves

This review supersedes the older recovery and selector notes above. The comparisons use the pinned Outcast and Academy releases, OpenJK's campaign and arena updates and JKX history at 38a6aae20, 76d54c8b6, cfa021dbd and 985cfba13. No gameplay session was used to award source credit.

| Path | Decision and implementation | Pending F9 observation |
|---|---|---|
| Campaign button | Outcast PM_CheckForceUseButton samples an instant action every command. Academy's PMF_USEFORCE_HELD requires release. Both refresh held channels. Academy useGivenForce also accepts the original numeric command indices. | Hold Push, switch to Grip, release and repeat with a direct channel. Verify only Academy suppresses the repeated tap. |
| Campaign eligibility | [ForceStartBlockedSP](../../src/game/jkx/sp/force/Eligibility.h "ForceStartBlockedSP") checks fresh casts. Academy adds locked torso and super-break checks, hand restrictions and Dark Rosh's twin dependency. One-handed Academy mounts are eligible. Outcast keeps its mount exclusion. | Impose a script lock mid-cast. Reject a new request and release the old one. Check Kyle, Jaden and an autonomous Jedi. |
| Campaign reserve | WP_ForcePowerDrain changes the balance. Generic spending no longer delays regeneration by a second. Recovery uses a strict deadline, active powers and guided flight. Academy also checks saber animation, Rage recovery and the NPC profile. Drain retains its own delay. | Sample the first eligible pulse and the exact boundary, then repeat during a saber special and after Drain. |
| Lightning | Both campaigns retain the last 500 ms of higher-rank Lightning after release. Rank one ends on its clip. The subsequent cooldown is 3000 ms at rank one and 1000 ms otherwise. | Run force_cast_runtime.py with Lightning on both campaigns. Check the last held deadline, release tail and rejected retry. Damage and tick review belongs to F5. |
| Arena input | WP_DoSpecificPower uses a release latch. Replaying a command cannot resubmit a reliable tap. Both arenas route team powers to ForceTeamPower and share rank radii and group payouts. Drain reuses the unused command bit 7. | Replay a held command across a correction, then switch powers and release. Verify remote team recipients separately in F7. |
| Arena eligibility | [StopIneligibleForceMP](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::StopIneligibleForceMP") runs before movement can exit early. Ysalamiri, falling and saber locks suppress casting. Lock Push remains legal. Academy also checks arms, emplacements and riders. Enlightenment lends matching and neutral levels without overwriting allocated ranks. | Pick up suppression during Grip. Verify victim release, one cooldown and no second debit. Let borrowed ranks expire during a cast and replay the boundary. |
| Arena reserve | Outcast advances a due clock even at capacity. Academy catches up pulses from its prior deadline and resets when blocked. Boon discounts the net update cost, leaving movement and generic commands at full cost. Academy Grip spends one point on a strictly overdue 100 ms clock before acting. | Compare zero latency with delayed replay and verify release on exhaustion. Reconvert Siege classes and check fast regeneration at one fifth of the ordinary interval. |

The shared Academy saber restriction setting defaults off. MP follows the release's primary-model check. SP tests actual hand occupancy. The Siege fast regeneration flag uses bit 10 of existing equipment flags. The snapshot width is unchanged. Check reordered equipment updates against the active life.

Release compilation and the native BSP, Raven text, saber sweep and combat policy fixtures passed. CampaignForceLifecycleTest, ForceEligibilityTest, ForceInputTest and ForceReserveMPTest exercise decision boundaries. They do not establish live input delivery, animation timing or remote state. F2 owns victim eligibility. F5 and F6 own the remaining MP Drain, defenses, Rage and Outcast Sight. F7 owns recipient events and mode-specific exceptions. Private duel, Holocron, Jedi Master and objective-carrier restrictions require their corresponding mode state before those branches can be qualified.

### F1 selector presentation

The selector follows the same filtered order as command cycling. Outcast SP keeps seven powers and its campaign artwork. Academy SP uses twelve powers, retaining the existing translated names for the original seven. Both MP selectors read the player's effective ranks in the fourteen-power arena order. Jump and passive saber skills stay outside the ring.

The native converter supplies the Academy campaign labels from the four retail menu tables and shares the Academy icons with MP. Outcast MP imports its own selector art. F9 must regenerate jk3-classic-hud, jk2-bots and jk3-bots, run tools/tests/jkx_classic_assets.py, and check wraparound, label, icon and cast agreement with sparse ranks in all four variants. Live presentation remains pending.

### F2 arena targets

Raven 85f5846 CODE-mp/game/w_force.c and d71d53e codemp/game/w_force.c put ForcePowerUsableOn between candidate collection and effect delivery. OpenJK keeps the Academy restrictions. The original Outcast rank-one throw bypasses the area immunity filter. Both direct player Mind Tricks bypass the area exclusions. Recent fire checks visibility before the fallback Ysalamiri reveal. Grip checks friendly fire when acquired, then checks suppression on each held update. The earlier Outcast Grip path in dddb2faed and Academy obstruction rule remain distinct.

CanCounterThrow checks the requested power, hand, weapon clock, energy, ground and recovery. Academy excludes charged shots and Siege pulls beyond 60 degrees on either side. ApplyThrow keeps the movement-adjusted defense rank for knockdown even when the counter is unavailable. The player command and authority paths share CanThrow. ForceTargetMPTest and PullDisarmMPTest cover the eligibility boundaries. F9 must check suppression during Grip, a counter while moving, the Siege yaw boundary and observer reveal across corrections. Check F5 Lightning damage and F7 recipients separately. Private duel, walker and vehicle exclusions require a replicated mode or actor before ForcePowerUsableOn can qualify them.

### F2 campaign targets

Raven 85f5846 code/game/wp_saber.cpp and d71d53e code/game/wp_saber.cpp resolve a human counter inside ForceThrow. OpenJK Academy extracts ShouldPlayerResistForceThrow and clamps a negative rank difference to zero. JKX keeps the release roll, where a weaker defender needs an existing push to succeed. The common InFront test ignores elevation. Academy blocks resistance during Rage recovery and a Drain grab. Only Outcast grants another push window on resistance. Academy uses the OpenJK safeguard for committed saber animations, addressing the release interruption FIXME.

Absorb awards energy once using the rank-indexed cost table in ForceThrow. The original rank reaches the counter. A frontal master avoids the animation. Outside the facing threshold, zero remaining ranks still deliver a tenth of the shove. Jedi reactions test lock ownership and the Academy medium-skill reroll separately. A counter releases a hold on the player before Dark Rosh protection. Forced ICARUS power requests and fake throws need a script producer. Check boss Kyle's saber transfer at F3.

ForceGrip first tries a visible enemy, then traces from the hand. Both the player and Jedi recheck GripVictimSP before moving a held actor. Academy checks solid cover between the hand and head, and limits the close Drain grab to 64 units. Wide Lightning checks visibility and the receiver's dodge capability. Mechanical identities include native subclasses and class metadata. Unconverted non-actor holds and pilot redirection still need their own receiver paths.

ThrowDefenseTest, ForceCounterSPTest and ForceTargetSPTest cover eligibility boundaries. At F9 test a protected actor behind another, a moving victim behind cover, rank-three absorption from front and rear, interruption during Drain, and restore with the same hold owner. Confirm the reaction and energy credit each occur once.

F2 Release compiled. The BSP, saber sweep, combat policy and Raven text executables passed, including the campaign and arena boundary assertions. Fresh diagnostics reported no errors. These checks do not qualify live acquisition, motion, saves or network replay.

### F3 actor throws

Raven 85f5846 and d71d53e, game/wp_saber.cpp (ForceThrow, WP_ForceKnockdown, G_Throw) and game/g_active.cpp (DoImpact), checked against OpenJK. Both campaigns filter the receiver before the counter and disarm attempt. Native actor physics receives the resulting impulse once. Academy limits airborne lift, protects key carriers and checks the lock opponent before interrupting a duel. Boba uses the same receiver path.

Boss Kyle bypasses normal resistance when his disarm is ready. A successful rank-three pull sends the hilt toward Kyle, extends the victim pose by 500 ms, reserves Kyle for two seconds and resets the 60–180 second cooldown. Failure to launch falls through to the shove. See ThrowActorTest.inl for eligibility and impulse boundaries. Mounted ejection, the scripted pull-attack producer and non-player impact handling require separate coverage. Live disarm and recovery checks remain queued for F9.

### F3 object and arena throws

Campaign ForceThrow in Raven 85f5846 and d71d53e and the corresponding OpenJK paths separate loose objects, rolling thermals, incoming missiles and departing missiles. Academy limits the latter to massive weapons. Its weak rocket direct-hit floor also applies after a Pull that leaves the trajectory alone. Static targets and doors keep authored use gates. Native physics owns motion. Particle pickup rotation, thermal yaw and NPC target metadata still need content checks.

Arena w_force.c (85f5846 lines 2661–3148 and d71d53e lines 3223–3815) filters by rank, line of sight and immunity before applying a response. Both gather items without a final impulse branch. Push reflects moving missiles, transfers ownership and boosts an own shot to 150% speed. Academy adds the eye retry, buttons and static activation. Absorb depends on F6 and mounted ejections require MP vehicles. No credit for complete resistance coverage.

ThrowObjectTest.inl and ThrowMPTest.inl cover classification, redirection, speed identity and visibility boundaries. F9 should check live transfer, damage attribution, rejected pulls, late join and instance transfer. The controller and native projectile share execution across all four variants.

The F2 and F3 Release builds and the BSP, saber sweep, combat policy and Raven text fixtures passed at both batch boundaries. The combat policy target compiles the new static assertions. These checks do not exercise live physics or remote delivery.

Remaining response checks by owner

- Campaign script binding must deliver a forced cast and fake throw before the Jedi resistance bypass can be verified. Test the same target under a normal cast.
- The NPC impact path needs the puller identity through collision. Check a pulled actor against its caster and an unrelated bystander.
- Vehicle control must provide an occupied receiver. Verify ejection and retained rider identity on supported mounts. Academy MP mounts remain outside on-foot execution.
- F6 must supply active arena Absorb. Test an incoming push at lower, equal and higher defense ranks.

### F4 jump and Speed

Raven 85f5846 and d71d53e and the corresponding OpenJK paths separate three inputs. SP WP_ForcePowersUpdate bypasses the commented player charge builder. Jedi submit a stored charge to ForceJump after evasion checks. Both campaign WP_ForcePowerDrain implementations exempt NPCs. Both MP builds define METROID_JUMP. A selected Levitation command can still charge through BUTTON_FORCEPOWER. Ordinary up input extends ascent separately. See [movement and holds](jkx-player-source-inventory.md#f4-movement-and-holds) and [bot commands](jkx-bots-source-inventory.md#f4-waypoint-jumps).

Across the four WP_GetVelocityForForceJump definitions the second velocity assignment discards the forward boost. Forward input still controls animation and diagonal lateral speed. The MP tap threshold is 265, its replacement is 625, and downward velocity is clamped at −30. The command history keeps charge and selection for replay without changing snapshot fields. Check raw selectedForcePower jump on a grounded and interrupted press at F9.

Speed checks expiry strictly past its deadline. Outcast SP runs to completion. Academy SP shares the cancellation gate with both MP variants but has its own deactivation time. Both MP activations use the 1500 ms minimum. The loop follows active state independently of the start cue. The native converter exports speedloop and jumpbuild with the Force bundle. Refresh that bundle before listening tests.

Release compilation and all four native fixtures passed. JumpSPTest, JumpMPTest, ChargedJumpTest and SpeedF4Test cover debit, release, velocity, bot hold conversion, landing thresholds and cancellation. F9 still needs measured travel with and without Speed, held release and depletion, landing attribution, command replay and loop recovery after a restore.

### F5 held powers

This review follows the campaign target work in 86a2c68b9 and arena eligibility in 314c7a443. The reference decisions are Raven 85f5846 and d71d53e in game/wp_saber.cpp and game/w_force.c. The matching OpenJK campaign and codemp paths retain the separation between activation, per-command upkeep and victim contact. Earlier live findings above describe their own builds.

- **Grip** retains SP actor ownership and a server-owned MP target. The campaign branches apply residual damage, Academy jet escape and Kyle's directional toss. MP checks player-solid obstruction, preserves the gasp threshold and grip sound deadline, and stops a cast on hand takeover. Academy cuts jetpack use and retries a legal saber holster with a 400 ms weapon delay. Thrown saber knockdown and vehicle or non-actor targets still need their own owners.
- **Lightning** charges activation separately from SP pulses. The active two-handed pose and cultist exception feed the wide damage calculation. MP checks expiry before renewing and Academy doubles rank-three bare-hand damage. Academy can play a numbered hit cue. Outcast's unnumbered sample is absent. F6 owns Absorb and the subsequent immunity window.
- **Drain** is absent in Outcast SP. Academy SP uses separate grab and ranged deadlines, a per-command ranged debit, a saber shutdown on grab and a rank-three overheal cap. The paired animation lock remains open. Both MP command paths dispatch through [RunHeldPowers](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::RunHeldPowers"). A narrow miss skips payment. An arc charges even without a hit. Outcast spends one and excludes teammates from the arc. Academy spends five and obeys friendly fire. The server transfers reserve and caps caster healing. Both WP_ForcePowersUpdate paths permit regeneration during solo Drain. Paid pulses defer regeneration by 500 ms for the caster and 800 ms for the victim. See [network restoration](jkx-network-source-inventory.md#f5-drain-transitions).

Release compilation and all four native suites passed. F5SPTest, F5MPTest, F5DrainTest and F5NetworkTest check deadlines, costs, caps, interruption and replay baselines. Fresh diagnostics reported no errors across nine translation units. At F9 refresh the native jk2-force-audio bundle, including the two authored Drain effects, before checking both MP ranks and sides with jkx_mp_prediction.py --drain and --academy-contact. Check SP release, grab, restoration and post-hit recovery in force_cast_runtime.py, duelist_spawn_runtime.py, jkx_academy_force.py and jkx_force_portal.py. Live qualification remains pending.
### F6 enhancements

Raven 85f5846 and d71d53e distinguish campaign healing from instant arena awards. The live paths are the player command, held update and authoritative damage calls. Prior F1–F5 notes describe the pre-F6 state.

- **Heal** follows SP wp_saber.cpp around 6496/7880 and 9454/12635. Rank one needs stillness, ranks one and two stop on combat, and a fresh cast keeps the previous pulse deadline. Academy ignores the weapon timer when unarmed. MP checks eligibility before spending 25 for Outcast or 65/60/50 for Academy, caps the award and leaves health to the server.
- **Rage** starts at ten health or above in MP. The first charge strictly after a drain deadline takes two health. Reaching exactly one allows one more pulse. A stop records ten seconds of recovery. The Outcast movement multiplier stacks with Speed. Academy picks Speed first and gates forward airborne wall starts during recovery. Both arenas reject health pickups while raging. Academy SP Jedi can commit aggression before discovering that Rage is unavailable.
- **Protect and Absorb** are exclusive with each other and Rage in MP. Protect draws every 300 ms. Absorb uses 300 ms in Outcast and 600 ms in Academy. Incoming Grip, throws, Lightning and Drain use residual rank, with the original integer order for the refund. Outcast Drain passes zero. Academy Lightning records a separate immunity deadline. SP does conversion at the hostile action, avoiding a second credit from raw damage as in the disabled g_combat.cpp branch. Protect II retains the pinned Academy full-body request.
- **Sight** uses the campaign rank and view filter for Academy. Both MP viewers can clear Mind Trick through the server mask. Rifle evasion has its own animation and deadline so meditation exit cannot be mistaken for a dodge.

F6 deterministic checks cover activation, interruption, timing boundaries, damage and correction. F9 must still exercise the rebuilt audio bundle, campaign saves during healing and Rage, arena correction under loss, remote rifle poses and loop cleanup. The SP completion voice and exact interruption of saber channels require separate presentation evidence.

### F7 telepathy and team powers

This replaces earlier missing-team and Academy-only assessments. Outcast 85f5846 and Academy d71d53e use separate campaign and arena decisions. The shared team entry first added for Academy in 5b35a8b29 now serves both titles.

| Path | Decision and observable result |
|---|---|
| SP wp_saber.cpp 6583 and 9528 | Test the remaining weapon lock against 800 ms. Run BSET_MINDTRICK before ordinary team and resistance responses. Outcast keeps its unarmed charge. Academy excludes dead actors, specialist rigs and Boba from the ordinary humanoid response. Its armed charm excludes Tuskens, Noghri and potential pilots. |
| SP g_active.cpp 2928 and 5629 | A timed possession can jump. Release strictly after its deadline or on a fresh Mind Trick before expiry. Untimed camera control retains jump-to-exit. The existing camera owns the actor reference and command handoff. |
| MP w_force.c 2223 and 2730 | Check both hands and weapons before cancellation. Outcast selects a direct target, box or PVS. Academy first tests the short ray at every rank. Its world impact uses the original 2048 multiplier on the 256-unit trace. A close hit gestures without spending. A distant rank-two or rank-three diversion spends 20 and uses the existing force_touch effect. |
| MP w_force.c 3556 and 4237 | Sight and suppression can end concealment for one viewer. Test recent danger from the retail actor origins with a solid trace. Keep the final active tick at equality. Held sabers still submit damage samples. |
| MP w_force.c 1027–1220 and 1347–1502 | Collect eligible teammates in PVS within 256/384/512 units. Heal requires a living injured ally. Replenishment checks only reserve, including a fallen ally. Award 50/33/25 by group size and spend only for a nonempty group. Only Academy starts an independent 2000 ms deadline per team power. |

The Release build and native BSP, Raven text, saber sweep and combat policy fixtures passed. F9 still owes live possession, two-client Sight, remote equipment concealment, team distribution and reconnect checks. Compare at least two beneficiaries and verify the deadline at equality and one tick later.

Remaining dependencies belong to specific owners. Siege needs a carried objective with the authored forcelimit flag before it can cancel an active Academy trick. Academy arena NPCs need an autonomous alert and charm receiver. Verify each against w_force.c with a carrier or actor once those entities exist. The campaign vehicle owner lacks timed NPC control for non-actor mounts. A controlled NPC can jump normally, without the player's extra acrobatics. The three Outcast callback placements are outside currently converted actor coverage. See the [mission note](jkx-mission-source-inventory.md#f7-mind-trick-callbacks). Opaque-skin blending and the separate confusion head effect remain presentation work.

### F8 presentation

Raven Outcast 85f5846 and Academy d71d53e remain the comparison pins. OpenJK retains the campaign Grip release difference and the two arena command paths. JKX keeps Q4 animation channels, item activation, actor presentation and command replay.

| Decision | Source and implementation |
|---|---|
| Selection | Both campaign cg_main.cpp implementations give a 130 ms transition when replacing another strip. Keep the actual weapon delay. Outcast uses button1 and Academy uses sub_select. Academy MP alone cycles inventory with Use or no active choices. |
| Arena dispatch | w_force.c 3799/4658 and 4506/5472 check reserve before latching. A failed reserve test can succeed later without a release. Active toggles can stop at zero reserve. Dedicated channels precede the selected request. Academy bots alone can repeat Push. Store the choice and incoming edge with the replay command and recompute the result. |
| Campaign channels | Outcast wp_saber.cpp 7845 passes a clip number as a mask and requests the Lightning torso release for Grip. OpenJK codeJK2 retains this at 7943. Academy 12427 releases Grip on both channels. Check the actual pose before replacing anything. Check Heal legs separately after pain takes the torso. Academy ranged Drain goes directly to the torso hold. Close Drain uses the grab start and both channels. |
| Equipment | Interrupt the current swing only where the cast resets the saber. Clear the cached request on initialization, death and cinematic takeover. Academy permits a torso Push while getting up and keeps the lower recovery. Pull leaves the get-up pose. Respect g_useWhileThrowing for the flying saber. |
| F15 | MP cg_players.c 2996/4731 and 4754/4914/9482 give paired 120 ms puffs, 55 units/s in opposite directions and doubled third-person Grip. The Academy server marks displaced victims for 600 ms. Follow the [presentation limits](jkx-presentation-source-inventory.md#f8-cast-effects) separately. |
| Campaign holocrons | Pickup_Holocron consumes even invalid or redundant grants. Read entity count separately from item quantity. Preserve known rank zero, notify on upgrades and use NPC rank keys where required. Native import recognizes nine classes per game. Only Outcast jump, speed, push and pull have matching MD3s in the installed archives. Missing authored models produce diagnostics. Recheck all nine with complete media before claiming asset coverage. |

Release compilation and all four native fixtures passed. F8SPTest, F8MPTest and F8GlowTest exercise channel ownership, reserve and latch boundaries, pose bits, variant deadlines and puff lifetime. Combat policy also checks rank admission and selector diversion. This is deterministic evidence. F9 still needs live save recovery during a cast, hand and equipment replacement, remote visibility under impairment, and the refreshed Outcast audio bundle. Private duels and restricted player flags require game-mode producers. Test those with a restricted opponent when available. The shipped Academy saber file contains no active forceRestrict rows. Custom rows require the equipment importer and a restricted-hilt fixture.

### F9 persistence and defense

The SP actor restores channel ownership after all entity references resolve. Validate the caster and victim generations, current rank, live channel and target owner before resuming a console hold. Physical buttons are sampled again. The restore path never replays an activation. Academy carries its maximum, regeneration rate and amount through level transfer (Raven d71d53e8, code/server/sv_ccmds.cpp 124–126 and code/game/g_client.cpp 708–711, 2283). Outcast retains a fixed maximum. No archive layout change.

Raven 85f5846 and d71d53e8, game/wp_saber.cpp, check jump start during Grip acquisition only. The held target normally leaves the floor. Resolve class resistance before team and Absorb checks. Academy Drain deliberately has no acquisition Absorb check at 10787. Check damage at the pulse. Stationary penalized throw resistance cues the defender for 600 ms, plus the caster hand in Outcast. Lightning keeps shock and hit feedback through full defense. Corpses and selected machines use 4000 ms instead of 500. Academy checks blade availability, knockdown and specials before its parry. See F9CounterTest and F9SPTest.

Both arenas feed throw, grip transport and lightning damage through the F6 server Absorb conversion. Rewind restores the selected-button latch from the last acknowledged frame in the same life and arena. Reevaluate presses against corrected resources. A rejected predicted hand raise must stop, while a newer unacknowledged one survives. Reliable sequenced impulses keep separate ownership. F9MPTest covers frame, life and instance mismatch. The network cannot identify a server-only latch difference without a replicated bit.

Remaining integrations and checks

- Campaign script request producers must distinguish forced and fake throws and provide pull-attack timing. Check normal, fake and forced knockdown with the same target. Academy vehicle ownership must expose the current pilot for Grip and mounted targeting. Check occupied and empty mounts.
- MP match rules own private duel pairs and Academy Jedi versus Mercenary team assignment. Validate third-party rejection and role changes on respawn. Academy loadout and vehicle owners must supply restricted classes, custom saber exclusions and mounted ejection.
- Siege item ownership must expose carrier forcelimit and independent MP actors must receive Trick diversions. Check pickup, drop and a nearby autonomous listener. The optional refractive half-shield needs a renderer distortion material and a comparison with the existing puff path.

### F9 remote visibility

In the two-client Outcast rank-three run the server accepted the trick at 31152 ms for viewer mask 1. Viewer zero never hid the caster. F7 introduced a timed fade in 5f34ee75a. Remote prediction visits include rewinds shorter than the fade interval. Resetting the alpha on every rewind makes a continuous half-second fade impossible.

Use the observed actor clock for the active deadline and realClientTime for the fade on clients. Keep the simulation clock on a listen server. A new viewer or actor life still invalidates the fade. No change to authority, eligibility or the replicated target mask. Regression checks use jkx_mp_prediction.py with --trick 3 and either --outcast-seeing or --seeing 3. Require the hidden event before issuing Seeing, then require reveal.

### F9 live qualification

Release, Vulkan, muted 1280×720 on the secondary display. All live runs used .install and isolated writable profiles. LLVM 23.1.7 diagnostics reported no errors in the five checked translation units. The combat policy, saber sweep, Q3 BSP and Raven text executables passed. This is recorded development evidence, separate from approved baseline passes.

The pre-format F9 candidate had matching staged and linked SHA-256 598ED4C479AA42D80808FA86C253733652B19199F1F33265C11A2516350A9F48. Grip restored at 80 energy with the original caster, victim and first deadline on Kejim Post and Yavin1b. Each pulse consumed 3 energy and removed 6 health. Release cleared both links. Random later pulse intervals can differ after load. The first fixture used asynchronous script samples that could run after save or release. The revised test watches actual tick changes.

The remote visibility correction in e7ea946c1 used matching staged and linked SHA-256 4E0A9F448A39309C14FE5B734CCD9DBB1044FFEE206B4508C73D7EFCF1F6D54F.

- Both two-client rank-three Mind Trick tests observed hidden then visible after Seeing. Outcast rejected Speed at frame 587 with 100 ms latency, 10 ms jitter and 1 percent loss. Correction was visible by frame 606. The retry was accepted on server frame 694.
- The original Pit triangle let a living target fall off the walkway before the last four Lightning ticks. The dedicated lower-landing test preserves the triangle, duration and assertions. Three clients observed 50 simultaneous hits until one victim died and 75 total on the survivor. No changes to knockback or map collision.
- FFA Raven matched both team bodies and voices across server and clients. Academy FFA2 recorded the same jump frame 1118 and 86.96 apex on both sides, three pistol projectiles and 16 pickup types. The largest observed player baselines were 3084 and 3171 bits out of 4096.
- Pit retained paired Protect, Absorb, Sight and Rage for 37 sampled ticks. Yavin1b exercised AI enhancement requests and Drain transfer from reserve to health. The restored player sample matched at 96 health, 50 energy and recovery deadline 23032.

From f4e9d949a to e7ea946c1, Force increased from 42 to 123 implemented outcomes of 133. The remaining ten are partial. Outcast SP moved from 10 to 26 of 26, Outcast MP from 9 to 35 of 36, Academy SP from 14 to 28 of 32 and Academy MP from 9 to 34 of 39. See [F9 dependencies](#f9-persistence-and-defense) for owners and checks.

The same corrected build repeated the two campaign Grip saves. Kejim restored deadline 9096 and Yavin1b restored 23880. Both resumed with 80 energy and 30 target health, then 77 and 24 at the first pulse. The portal fixture restored the same protection and sight clocks, with 395 red body pixels active and restored, zero closed or off. The hint and pickup regions now follow the visible station and floating E-11 at 720p, outside the swaying saber. All thresholds are unchanged. Drain resumed with health 48, 52 and 56. Team Energy on Academy raised 74 to the 100 cap.

Rank-two Grip raised the victim in both arenas and the server and victim logged crouch, stand and crouch. Outcast Drain made nine payments, ending at 91 against 64. Academy made eleven, ending at 45 against 56. Academy melee Lightning delivered 42 server hits. Both clients observed 22 pulses, with 65 and 66 presentation arcs. Team Heal raised 84 to 100. All 18 corrected-build runs passed. The first three-client attempt on the old upper walkway and superseded screen regions are excluded from this count.

### A5 Pull visibility

Academy MP publishes the distinction between Push and Pull to rocket acquisition, including counter throws. The existing throw deadline owns expiration. Test Push and Pull on the same target, then cloak after launch. See [weapon acquisition](jkx-weapon-source-inventory.md#a5-pull-and-cloak).

### F9 Grip Absorb

Academy MP d71d53e8, game/w_force.c ForcePowerUsableOn, checks active Absorb before taking the Grip cost and again during WP_ForcePowerRun. OpenJK retains this check. Outcast MP 85f5846 reaches DoGripAction and converts damage instead. The SP titles use their own acquisition and hold conversion.

The shared MP target query now admits a mutable recipient for server sound feedback. Academy alone rejects an absorbed Grip and uses the existing 400 ms victim debounce. Push, Pull and Lightning keep their prior conversion order. The player command and snapshot layouts are unchanged. Check the initial denial, cancellation and reactivation with jkx_mp_prediction.py --grip-absorb. Private challenges still need a native participant pair.

Two local Vulkan clients on build 26CF46AEE5DA passed the Absorb toggle test. Payment at 58112 ms prevented Grip. The caster spent 30 at 60352 ms after cancellation. Recasting Absorb at 60800 ms stopped Grip in that server frame with 65 energy, 98 victim health and a 3000 ms cooldown. The largest player baseline occupied 3171 of 4096 bits.

### F5 pilot Grip

Academy SP d71d53e8 and OpenJK code/game/wp_saber.cpp ForceGrip redirect a vehicle hit to its pilot. A concealed driver is protected. Outcast SP codeJK2/game/wp_saber.cpp has no vehicle substitution. Q4 owns the driver, visibility, seat binding and forced exit. The Academy caster reads seat zero on acquisition, checks the normal actor, resistance and Absorb rules before ejection, and keeps the victim on foot while held. The same acceptance and ejection checks cover Jedi casts. Sustain and restore cannot eject a second time. These checks do not change MP transport or the save layout.

On Vulkan 26CF46AEE5DA the Yavin1b probe rejected an empty swoop and a concealed driver at 100 energy, then ejected the exposed scout exactly once. The normal and restored branches both started at 80 energy and 100 health with deadline 30696, reached 77 and 94 at the next pulse and cleared ownership on release. The first fixture used unresolved script literals for dynamically spawned entities and was discarded. The corrected probe resolves them at runtime. Kejim and Yavin1b also resumed ordinary holds at their saved deadlines. Rank-three arena holds left both victims at 52 health. Outcast retained 70 caster energy and Academy finished at 34. Automated checks used isolated profiles and no campaign edits.

The integrated build 8BFF55B39CCC repeated the F5 pilot test and F9 Absorb toggle. The saved and uninterrupted pilot branches matched across two pulses to 74 energy and 88 health. The arena interruption occurred at 58016 ms on the second Absorb payment. The four native fixture executables passed and the staged DLL matched the linked module.

Release 88A1FD634D17 matched the staged DLL. The multiplayer toggle again stopped on the second payment. The isolated pilot check ran directly after the point shooter test. The acquisition deadline and first pulse matched before and after reload. The restored branch reached one more pulse before the wall-clock release command. This test checks each pulse and release ownership, not equal simulation duration. A fixed-tick comparison is still needed for end-of-hold timing.

### F5 fixed release check

On 88A1FD634D17 the Yavin pilot regression now releases through the script rank setter on the first frame at or after the saved first deadline plus 1050 ms. Both paths delivered hits at 30688 and 30960 ms and released at 31744 ms with 74 energy and 88 victim health. A previous run had equal hit and release frames but different unused next deadlines (32224 and 32406). GripTickDelay draws from the shared simulation random stream after a hit. Check the saved deadline, first hit frame, release frame, exact damage and reserve deltas, and each scheduled interval against its own next hit. Only already scheduled events have a saved deadline. Ordinary button release remains covered by the original F9 player fixtures.

### F3 scripted throws

Raven Academy d71d53e8 and OpenJK Q3_Interface.cpp route SET_FORCE_PUSH and SET_FORCE_PULL through Q3_SetForcePower. Only the text true sets the request. The power loop attempts Push before Pull and clears each bit after the attempt. SET_FORCE_PUSH_FAKE directly invokes ForceThrow with fake enabled, including when its value is false. Outcast 85f5846 and OpenJK codeJK2 expose the rank setters only. Neither arena runs this campaign command path.

The actor keeps pending requests in its saved spawn arguments. The real request remains visible during the responder's noResist decision. Jedi still process Absorb and ambush state. Fake Push invokes the hazard exception or the existing resistance reaction before Absorb. It does not launch actors, doors, missiles or loose objects. The player and NPC share the narrow and wide throw thresholds. Both campaign players wait for torso duration plus 500 ms before the next throw. The NPC request path uses the 200 ms delay. The separate saber pull-attack timer and mounted knockoff need their own owners. NPC loose-object and mover calls remain separate from this actor counter decision.

Vulkan Yavin1b, FC5C779E28BC, tools/tests/jkx_script_throw.py. The stationary Jedi showed resistance for the immediate fake push, a 600 ms body pulse and zero displacement. Cancelling before Think produced no impulse. Rank one Push moved the player 22.39 units forward and Pull moved the player 46.93 units back over twelve frames, with two distinct caster references. The initial sequential test attempted Pull while the player was still crouched after knockdown. The independent Pull test now allows full recovery. The existing Yavin Rosh probe verified one accepted rank-one request and one player impulse after cancellation. That probe does not establish a full puzzle playthrough.

The Siege Force review found no active JKX misc_siege_item carrier. The three Korriban crystals need the Siege owner to expose forcelimit on pickup and clear it on delivery, drop and death. Check Speed denial and cancellation, Telepathy payment followed by cancellation, and a 7000 ms regeneration interval even with fast regeneration. Academy d71d53e8 w_force.c sets the next deadline from now while OpenJK advances the old deadline. Class rank assignment and fast regeneration already flow from Siege equipment. Neither a CTF flag nor a class choice implies a crystal.

This supersedes the F9 forced/fake producer dependency and the F5 pilot check supersedes the earlier missing pilot lookup. The register now marks 127 of 133 Force outcomes implemented (26/26 JK2SP, 35/36 JK2MP, 32/32 JK3SP, 34/39 JK3MP). These counts measure the registered decisions, not complete gameplay qualification. Both arenas retain partial eligibility. Academy MP also retains partial throw and Trick counters, cast glow and loadout validation.

### F9 campaign and arena callers

Source review at `19ab639eb` traced the following paths through their active callers and saved state. Their source relationships and existing sharing remain unchanged.

- Campaign input resolves the seven common commands plus direct Jump first (`a66989632`). Only a miss can select an Academy-specific name (`2d81aaaa9`). Holding and restoring a selection use the same lookup. The cycle order remains title-specific. Academy solitary statics with flag 32 are eligible through direct aim and excluded from the area sweep (`737328e29`). The Academy test in `ForceThrowable` predates the dependency refresh.
- `StoreCampaignSelectors` still checks for a missing key or changed console choice, resolves the Force cursor and stores the inventory cursor. The calls to `FindKey` and `SelectedForcePower` remain in PlayerForce.inl even if a conditional reference is absent from the AST. Q4 owns dictionary persistence. Campaign selection stays outside both arena paths.
- On both Classic HUDs, MP consumes the viewed actor's sampled energy. The campaign calls to `GetForcePower` retain the default limit after `ef771bbc6`. The two-argument reserve helper used by gameplay can honor custom Academy maxima. The fixed 100-point dial and 200-point numeric ceiling remain a separate presentation difference. Test an overcharged custom maximum against each retail `CG_DrawForcePower` before crediting it.
- Both MP titles call `ForcePowerUsableOn` with a writable target after `19dee2134`. The new rejection cue is specific to Academy Grip. Team distribution still checks recipients first. Lightning and Drain use ordinary Absorb conversion. Aimed and area throws keep their own checks including Outcast's rank-one bypass. Pull disarm inherits no Grip veto.
- `8d4cb1266` specialized the shared eight-entry network queue with Drain samples. Sending replaces the current sample on a new server frame. Restoration filters by life, arena, snapshot time and alive state before replay. The Drain payload is unchanged. The arena Force menu reads the allocated side to choose localized alignment text (`55ee698db`). Drawing the menu does not mutate the allocation.

These findings cover call-tree and behavior impact only. The previous qualification evidence remains scoped to its recorded build.

The correct static StartTimedPowerJK3 signature takes campaignPower_t. Git blame traces that type to 8ae417da5. The previous index inferred int while parsing the inline fragment. CheckAcidRain passes Protect directly after the pain and exposure gates. Ordinary activation checks power eligibility first. Both reach the same duration, energy debit, campaign recording and sound path.

### F9 arena dependency audit

Private challenges need a reciprocal opponent and match lifetime in both arenas. Tournament participation alone cannot answer whether a third party may attack either duelist. Verify challenge acceptance, lock Push, Outcast-only throw, death, disconnect and return to normal targeting together with disruptor and inventory checks.

Academy MP still needs Jedi versus Mercenary admission and role reassignment, per-hilt restriction masks for custom sabers, Siege objective possession, allied NPC responses and mounted ejection. The forceRestrict token appeared only in format documentation in the surveyed retail saber files. Check each active hilt and the holstered case with a controlled restricted definition. Preserve the existing team-alignment path independently.

For cast-glow, the installed Academy assets include models/weaphits/testboom.md3 and effects/refraction. Pull direction already reaches the client. The missing owners are native half-shield conversion and a projected, screen-clamped distortion capture. Raven d71d53e8 cg_players.c follows the hand for less than 200 ms, then fixes the origin until 500 ms. Verify opposite Push and Pull scales across the 128, 256 and 512 distance boundaries, including the screen edge. Retain the puff path for body calls, Grip and disabled distortion.

### Private duel eligibility

Both MP variants retain levitation and saber skills, with Push reserved for a saber lock. Only Outcast also permits Throw. Check active powers as well as initiation. Actor targeting rejects duel participants. See [pair authority](jkx-modes-source-inventory.md#private-duel-authority). Other restricted-player and custom saber cases remain separate.

### S0 saber equipment

The Academy activation gates from `29667664f` and `8c9435e1f` now consult named saber restrictions separately from the server gesture switch. Preserve separate Push and Pull requests for SP players and Jedi. MP uses the arena power order including team powers. Existing stop paths do not reapply a start restriction. Outcast does not consult Academy equipment. See [S0 checks and dependencies](jkx-saber-source-inventory.md#s0-hilt-configuration).

See [G0 campaign channel and mode settings](jkx-systems-source-inventory.md#g0-campaign-channel-and-mode-settings) for split requests, combat gates and unchanged arena paths.

See [G2 campaign segment sampling](jkx-systems-source-inventory.md#g2-campaign-segment-sampling) for item flight, thermal Force redirection and native trajectory consumers.

The existing Force command ownership predicate now protects shared gait samples. See [R2 arena command ownership](jkx-network-source-inventory.md#r2-arena-command-ownership).

See [R4 scoreboard projection](jkx-network-source-inventory.md#r3-and-r4-remote-presentation) for shared dodge, throw and Grip deadlines and Academy's Pull bit.

### D6 special FFA rules

Both MP rank owners apply held powers after life restoration. Unlimited Holocron carry counts held powers for regeneration. A Master gains four per normal pulse. Test each title after losing an active power and after a delayed userinfo update. SP inventory grants stay separate. See [mode decisions and pending live checks](jkx-modes-source-inventory.md#d6-special-ffa-rules).

### H24 configuration handoff

Both Classic arena editors now browse the title's dark and light templates. An editor request changes the draft and Custom restores the pre-template allocation. Server restrictions and the existing spectator or respawn gate still decide the active powers. See [H24 configuration](jkx-presentation-source-inventory.md#h24-configuration) for source review and pending live checks.

## X3 Arena casting and counters

- **Eligibility.** Both releases check suppression, duel isolation, lock and fall state. Outcast keeps the private-duel Saber Throw exception. The 85f5846 `#mm` cheat turns a player into an AT-ST and has no ordinary arena producer in JKX. Academy d71d53e8 and OpenJK gate wall-bound hand attacks with g_debugMelee. WP_ForcePowerUsable checks saberHolstered even after switching weapons and tests the primary model even without a second hilt. Apply the server restriction and the individual hilt exclusions before payment. The Academy forceRestricted field has no assignment in either reference. The active trueNonJedi path starts at ClientSpawn.
- **Validation.** The server and preview paths in 28a8fbd52 and 2ecc29637 remain authoritative. The Academy editor exposes Jedi and Merc where UI_TrueJediEnabled allows it. UpdateForceUsed ignores first-rank jump and offense at menu open. WP_HasForcePowers ignores only free jump. Merc clears the draft and Jedi seeds both minima. Apply, discard and pending spawn retain their existing lifetimes. Native conversion reads JEDI_NONJEDI, YES and NO from four retail tables.
- **Throw and Grip.** After Absorb, release the debug wall hold without a rebound, remove its defense and respect BG_KnockDownable for emplacements and riders. The vehicle owner from bfec06e90 checks life, arena and seat. Request ordinary ejection of a speeder or animal pilot within 128 inclusive at residual rank three, even at equal defense. Grip requests it on acceptance without the throw distance test. Keep collision vetoes and exclude walkers.
- **Mind Trick.** Academy direct targets now include ordinary infantry beyond the Wampa and Jedi in 46912a3b2. Keep the script callback ahead of autonomous reactions. Check mechanical and named immunities, team, held weapon, rank and no-mind-trick flags. Confuse for five or ten seconds or charm for fifteen. The leader assignment does not order pursuit. Freeze timers during pause. Siege item state from 121445e0d still interrupts an ongoing cast. OpenJK's additional rocket lock clearing is absent in d71d53e8.
- **Casting.** For the Academy MP caster, reuse the native repeater crop from 7eeb0aed7 for the half-shield distortion. Follow the source for 200 ms. Vary alpha and scale over 500 ms and reverse expansion for Pull. Grip, displaced victims and disabled render-to-texture keep the existing puff paths. The original per-vertex texture turbulence remains a renderer difference. Check both directions, near and far, pause, third-person and observer views. No snapshot fields changed.

## X3 Throw receivers

For both campaigns compare 85f5846 wp_saber.cpp ForceThrow and Academy
d71d53e8 WP_ForceThrowable, ForceThrow and WP_CheckForcedPowers with
OpenJK 260c59c2. The shared [pose gate](../../src/game/jkx/sp/force/Throw.inl "AllowThrowPoseSP")
rejects optical views and the specified face-down recovery windows. Academy
also tests the pull attack deadline. Protected Jedi react during GatherThrowSP,
after decisions that can replace the cast with a solitary interaction or saber
attack. A successful NPC cast interrupts the old saber action. The scripted
bit remains visible to resistance checks until that attempt finishes.
The F3 request helpers moved to ThrowRequest.h for the shared player and
NPC order loop. MP prediction and arena impulses have separate owners.
See [script effects](jkx-mission-source-inventory.md#x3-scripted-force-orders).

## X6 menu capture and conditions

Both arena ingame_playerforce menus hide the two team powers in non-team play. DrawForceMenu now follows the same visibility predicate as focus and point accounting. No power costs or server grant rules changed. See [menu ownership](jkx-presentation-source-inventory.md#x6-menu-capture-and-conditions).

## Q6 datapad Force icons

The `force.holocron-grant.sp.1` consumer still filters by learned rank
before displaying a power. Only its Outcast image source moved to
`gfx/hud`. Academy keeps ForceIconJK3. Both Outcast selector paths keep
their existing timing and eligibility. See [Q6 Outcast datapad art](jkx-presentation-source-inventory.md#q6-outcast-datapad-art).

### L6 door visibility

ForceDoorVisible is target 4 in both force.throw.sp.1 and force.throw.mp.1.
The only calls are in ForceDoor under gameLocal.isMultiplayer (8dbcb22de,
7310df4b6). Both arena titles trace from the origin. Academy retries
from eye height when that fails. The campaign branch has its own aim
and visibility tests. The helper is MP-only even though its caller serves
both campaigns too. Keep this mixed header with its dispatcher.

## XL3 arena pause drafts

In both MP titles the [Classic pause strip](jkx-presentation-source-inventory.md#xl3-classic-pause) opens Player and Join using the existing legal Force draft, with publication disabled on entry. The existing Force entry points retain their previous publication behavior. No SP, cost or snapshot change. Release compilation passed. Verify unchanged team and Force userinfo before explicit application in grouped arena checks.

## XL9 multiplayer allocation

The [Classic Force allocation panel](jkx-presentation-source-inventory.md#xl9-force-allocation) shares draft editing across both multiplayer variants. Both use the existing server validation and keep their own rank artwork. Scrolling the preset list leaves the current draft unchanged.

## XL10 integration

Force menu input routes the Academy character draft without publishing a multiplayer allocation. See [XL10-19](jkx-presentation-source-inventory.md#xl10-campaign-character).

## XL80 template storage

Outcast and Academy UI_SaveForceTemplate and UI_ForceConfigHandle persist the current allocation before refreshing the list. Both MP menus and the console now call SaveTemplateMP. The native file writer validates a single filename and the 22-character request before choosing the title and side. The original filename limits are 18 characters in Outcast and 12 in Academy. Academy displays the overwrite hint. Save leaves server validation and loadout publication to Apply. SP has no such template action. Focus and hit tests passed. Check persistence after reopening each side and verify cancellation leaves the live loadout intact.

## XL100 Training ranks

Both PC multiplayer clients place the no-saber hint over Defense and Throw when the player lacks Saber Attack and free sabers are off. ShowPower now omits their stars and labels together. Focusable retains the purchasing restriction. No change to point costs, server admission or SP progression. The X6ArenaMenu fixture covers both list rectangles and prerequisite visibility. See [Force training](jkx-presentation-source-inventory.md#xl100-force-training) for the UI and live checks.

## XL110 Rank keys

Both PC multiplayer menus list Jump, Push, Pull, Speed and Sight before the two alignment groups and saber rows. Menu_SetNextCursorItem follows item declaration order. Skip locked, unavailable and opposing ranks without changing the saved Force indices. UI_ForcePowerRank_HandleKey accepts Backspace in Academy only. Character setup and editing retain their own input paths. Item_ListBox_HandleKey scrolls without applying on Home and End. Page Up and Page Down select by six complete rows, clamping the feeder at either end. H22, H24, ForceMenu and X6 fixtures cover keyboard order, both alignments, paging, masks and prerequisites. SP progression remains independent. See [training input](jkx-presentation-source-inventory.md#xl110-training-input).

## XL120 Force materials

Both MP variants retain the rank and preset logic from XL110. The RmlUi title, side, Apply and Save layers now resolve the original scrolling material, with separate 400 and 225 unit alignment strips. The staged document checks passed. Verify dark and light selection, focus pulse and template saving live.

### XL320 Classic motion and shared decisions

The arena ThinkJK3MP eye timer change applies after the same class and perception routing. Mind Trick gates and power decisions retain their callers. Holocron glow has no effect on granted ranks.

### XL390 Video warning and flight replay

Academy MP attack takeoffs use cg_jumpSounds and one jump voice per fresh life and command. Check dual takeoffs and correction replay. Outcast keeps unconditional jump audio. Authoritative rejection of predicted cues remains separate.

### XL412 Classic passwords and world effects

Outcast SP NPC_Jedi dispatch selects Jedi2 on zero and Jedi otherwise, with the trainer flag taking priority. Separate retail skins, head surfaces, saber colors and Force settings feed the existing actor. Check trainer Pull, both random choices and actor colors. Voice banks remain open.

### XL419 Classic demos and actor dispatch

Academy MP only. OpenJK enables CLASS_ATST pursuit that Raven left disabled. Native arena conversion selects the autonomous AT-ST rig for unflagged aliases. Bit 1 remains vehicle-owned. ThinkJK3MP dispatches idle, patrol, turn or hunt outside scripted orders, retains pursuit through sight loss and cancels chasing on command. NPC_WeaponsForTeam grants no gun. Re-export arena actors and check remote pursuit and cancellation.

### XL420 Multiplayer modes and event dispatch

Outcast and Academy MP use one per-life and command takeoff admission including Academy saber hops. Preserve immediate prediction, suppress local echoes and let each Academy listener choose cg_jumpSounds. Native EVENT_JUMP carries the spawn ID but no command time. Network prediction must distinguish loss from authoritative rejection before cancelling speculative voice. Check an impaired replay with a newer accepted jump.

### XL430 Multiplayer titles and NPC cues

Grounded NPC travel applies the duck cap after command scaling. Both Academy modes resolve the equipped crouch walks. Campaign holds BOTH_CROUCH1, arena uses BOTH_CROUCH1IDLE. Q4 owns collision and leg playback. Outcast retains its existing bindings and Outcast MP has no corresponding NPC path. Check 64 ms contact, boot clearance, reverse travel and remote playback.

### XL433 Retry dialogs and contact effects

Shared SP computed NPC orders reach AI_SetActor for firing, forced march, greetings, chatter and subtitles. Academy adds fire without animation, safe removal and Boba jet effects. NPC_BSRemove checks player visibility through later orders. Jet audio and paired loops stay separate from flight and fuel. Academy pose and skin overrides remain open.

Release DLL matched the staged module. Passed 175 retained scene checks, 163 interaction checks, native RBSP and ICARUS fixtures, combat policy, saber sweep, Raven text and BSE math. Staged both banks and checked nine contact graphs, 22 declarations and 240 weighted triangles on 15 rigs. Pending Vulkan checks include password retries and cancellation, cuts during late joins, custom hilt contacts, safe removal across orders and scripted jets.

### XL437 Saber setup and actor effects

Academy MP can start a separate visual rig for a dead player and a copied listen-server body. Contact, velocity and pose selection share the body helpers. Visual AF never replaces the authoritative hull, transfers collision impulses or registers contacts. Stale, hidden, respawned and removed actors drop the visual pose. Verify both solvers and remote life changes. The ownerRagging handoff still needs outgoing-life correlation across snapshots.

Release build and staged DLL match (FF014470FF66). Passed 201 retained model checks, 163 input checks, saber sweep, combat policy, native RBSP, Raven text and BSE math fixtures. Live Vulkan qualification remains pending.

### XL439 Server dialogs and combat timing

Academy MP CG_PlayerAnimation applies Force Speed to leg cycles and Rage to leg and torso cycles. ThinkJK3MP now retimes saber NPCs' live in-place loops, excluding locked and mounted actors. AI snapshots transmit an effective start through the existing start and rate fields to preserve phase, with integer millisecond quantization. No change to root travel or SP. Check late PVS entry, speed transitions, 64 ms contact and boot clearance. Phase alone does not establish a planted foot.

Release build, DLL 5399707EBFB9. The 215 retained model checks, 163 input checks, arena frame audit, saber sweep, combat policy, native BSP, Raven text and BSE math fixtures passed. The wider retained session gate stops at its existing connect.rui allowlist. Live matches and visual comparison remain pending.

### XL440 Classic list controls and actor feedback

Changes in the shared MP player entry points only record or consume presentation history. The force decisions retain their existing owners, save fields and wire layout. See [the command and body checks](jkx-presentation-source-inventory.md#xl440-classic-list-controls-and-actor-feedback).

Release DLL D48A79471B46 matched the staged module. Passed 169 scrollbar checks, 215 retained model checks, combat policy, saber sweep, BSE math, BSP and Raven text fixtures. Live visual, sound and impaired-network checks remain pending.

### XL442 Arena settings and actor feedback

Outcast and Academy MP LaunchSaberAttack route lunge, flip and leap through listener jump feedback. Academy adds aerial and wall launch decisions. Match jumpMoveTime to the accepted command for positive snapshot recovery. StartSpecial retains campaign playback. No wire additions. Check listener preferences, loss, replays and simultaneous attack cues. Rejected prediction and unmarked delayed hops need acceptance history. The force rules and resource accounting retain their owners.

Release DLL B5BF76CF4321 matched the staged module. Passed 177 scrollbar and 215 retained model checks, the focused Classic layout assertions, combat policy, saber sweep, BSE math, BSP, Raven text and native Academy environment curve and waterfall fixtures. The broader UI gate stops on the existing connect.rui allowlist omission before the setup checks. Live playback and impaired replay remain pending.

### CL4 levitation

[Shared ascent](jkx-player-source-inventory.md#cl4-shared-ascent) covers velocity and authored heights in all four variants. Resource drain and jump release stay with the campaign and prediction owners. No change to charged launches or Force allocation.

### CL9 arena Grip and hilt eligibility

The Academy arena owner now evaluates absorption before saber-special rejection and drains held Grip before action. The shared caster still supplies the same eligibility fields and command clock. Keep the deadline inclusive for absorption, strict for the debit, and preserve Outcast conversion during the action (ff0ab7e518).
