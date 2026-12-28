# Outcast and JKX damage and death

[Gameplay inventory](jkx-sourcemap.md#subsystems) · [SP evidence](jkx-sp-sourcemap.md)

## Q6 arsenal and equipment audio

The shared Mark drop exporter takes the asset source and work
and output budgets so either title can resolve the pickup recording
independently. The three ammunition classes still come from the
same supply definitions. The title-specific drop rules, pickup
amounts and item models are unchanged. See [audio ownership](jkx-presentation-source-inventory.md#q6-arsenal-and-equipment-audio).

## Blast exposure and falloff

The four `G_RadiusDamage` paths measure distance to the nearest point of the victim bounds, discard distances at or beyond the radius and apply linear falloff. Compare [Outcast SP](../../references/OpenJK/codeJK2/game/g_combat.cpp#L5463), [Outcast MP](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L2701), [Academy SP](../../references/OpenJK/code/game/g_combat.cpp#L6850) and [Academy MP](../../references/OpenJK/codemp/game/g_combat.c#L5613).

JKX explosives such as trip mines call [RadiusDamage](../../src/game/Game_local.cpp "idGameLocal::RadiusDamage"). Native Q4 supplies this distance rule. Q4 tests the clip bounds center against the world before [CanDamage](../../src/game/Entity.cpp "idEntity::CanDamage") probes alternate points. Raven can try alternate points after a blocked midpoint. Partial cover may therefore suppress a blast. This source comparison credits only linear falloff. Per-weapon tuning, self damage and runtime cover checks remain separate.

Source comparison against OpenJK 260c59c2. Read each row from the retail decision to the JKX owner. Runtime status is recorded separately.

| ID | Outcast SP | JKX | State and execution |
|---|---|---|---|
| D01 | [`G_Damage`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4794), [`CheckArmor`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4303) | [`idPlayer::CalcDamagePoints`](../../src/game/Player.cpp "idPlayer::CalcDamagePoints"), [`SplitShieldDamage`](../../src/game/jkx/weapon/JK2CombatPolicy.h "SplitShieldDamage"), [`idPlayer::DamageAtContact`](../../src/game/Player.cpp "idPlayer::DamageAtContact") | Honor noArmor first. Ordinary shields above half max health absorb up to available armor. At or below half, round 40% up. One point spends one shield and still costs one health. shieldSpent and healthDamage are separate integer outputs. |
| D02 | [`G_GetHitLocation`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L1232) | [`idActor::Damage`](../../src/game/Actor.cpp "idActor::Damage"), [`idActor::GetDamageForLocation`](../../src/game/Actor.cpp "idActor::GetDamageForLocation") | Q4 joint handles identify posed regions. Damage scaling belongs to the actor or weapon path. A joint index is not a retail surface number. |
| D03 | [`G_Dismember`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L1780) | [`jkxSeveredLimb::RecordLocationDamage`](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::RecordLocationDamage"), [`jkxSeveredLimb::Capture`](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::Capture"), [`jkxSeveredLimb::Detach`](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::Detach@1") | Accumulate by hit location, retain the pose before detachment and hand motion to Q4 physics. World impact and travel are distinct from joint-local transforms. |
| D04 | [`player_die`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L3335) | [`idPlayer::Killed`](../../src/game/Player.cpp "idPlayer::Killed"), [`jkxNPC::Killed`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Killed") | Death splits into controlled player and NPC callbacks. Check the attacker, damage and location before cleanup. Corpses remain separate physics targets. |

## Limits and verification

The ordinary shield policy is covered by JK2CombatPolicyTest. The player AT-ST override in CheckArmor requires a playable walker. Galak has a separate shield path and cannot establish the walker rule. Pose and dismemberment still require actor-specific observation.

Shield feedback follows absorption. A positive armorSave in a JK2 world selects the supplied world contact, a direct projectile origin, a valid world joint or the native bounds fallback in that order. ShieldContactPoint returns world units. AddShieldHit stores the result relative to a render joint for 500 ms. Neither operation changes health or armor. This separation is source-reviewed only.

## Additional responsibility checks

These are source comparisons. An entry naming a native service identifies where execution occurs. It does not qualify every caller or asset.

| ID | Outcast | JKX or SDK | Decision and limits |
|---|---|---|---|
| DX01 | [`G_Damage`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4794) | [`idDeclModelDef::LoadAnimationLibrary`](../../src/game/anim/Anim_Blend.cpp "idDeclModelDef::LoadAnimationLibrary"), [`SaberDamageForTrace`](../../src/game/jkx/weapon/SaberMoveController.cpp "SaberDamageForTrace") | Independent prerequisites. A valid pose requires name-indexed animations. Body intervals require named mesh surfaces. In the new MD5 parse staging structure the lexer consumed name but never retained it. The renderer returned null and the saber body scan discarded the triangles. Preserve the metadata in both ordinary and refined mesh construction. Cache parser key 0x00020004 invalidates prior unnamed output without changing the serialized layout. |

## Academy comparison

Outcast [`CheckArmor`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4303) and Academy [`CheckArmor`](../../references/OpenJK/code/game/g_combat.cpp#L4832). Specialized. Academy adds a damage type argument and vehicle and assassin droid branches before ordinary absorption. Source review only.

### Ordinary shield damage · 2026-12-12

Both SP CheckArmor implementations use full protection over half maximum health and round 40% up below it. The single-point hit still spends a shield point and passes damage. Shared jkx::SplitShieldDamage retains the existing arithmetic and native fixtures. Compare [Outcast](../../references/OpenJK/codeJK2/game/g_combat.cpp) with [Academy](../../references/OpenJK/code/game/g_combat.cpp). Academy mod-specific exceptions and NPC shield behavior are outside that common branch.

## Four-way source candidates

Generate the [local source and ownership tables](jkx-sourcemap.md#reproduction) for this subsystem. Name matches require semantic review.

[Academy arsenal baseline](jkx-weapon-source-inventory.md#academy-arsenal-baseline). Concussion alternate damage, Tusken strike windows and Noghri gas ticks need independent hit and interruption checks.

Academy SetDefenseTimers uses class and evasion to compute duration before setting defense debounce, parry expiry and rethink time. Actual blade contact remains with the shared resolver.

See [mobile vehicle ownership and outstanding dependencies](jkx-vehicle-source-inventory.md#state-and-consumers).

[Academy vehicle impacts](jkx-vehicle-source-inventory.md#posed-impact-and-ramp-traversal) measure target health and primary reserve separately.

[Vehicle contact](jkx-vehicle-source-inventory.md#v2-vehicle-hulls-and-impacts) separates the campaign throw from extra direct knockback. The server attributes arena damage to the pilot or the unoccupied mount.

[Legacy walker arms](jkx-vehicle-source-inventory.md#legacy-walker-component-state) preserve the independent joint thresholds and native render mask across reload.

### Academy runtime ownership

The campaign branch of [player damage](../../src/game/Player.cpp) calls [SplitShieldDamage](../../src/game/jkx/weapon/JK2CombatPolicy.h "SplitShieldDamage") after Force mitigation when armor is allowed. Both campaigns use full protection above half maximum health and round 40% upward otherwise. Native actor damage groups map the supplied joint to a region. This comparison excludes vehicle armor, exceptional droids and complete per-model coverage. Death cleanup remains partial.

## Academy multiplayer shields

Both MP g_combat.c CheckArmor implementations absorb the full ordinary hit up to remaining armor. The half absorption flag rounds up and the half reduction flag halves shield expenditure after clamping. The two SP titles instead use the campaign threshold and one-point exception. [Damage calculation](../../src/game/Player.cpp "idPlayer::CalcDamagePoints") selects the MP rule for Academy after the noArmor bypass. JK2MP retains its previous implementation pending independent regression work. The native fixture checks low, depleted and odd shield values. Half reduction has no current Academy on-foot caller.

The separate jk3/pit_mp_contact fixture uses the existing prediction arena geometry with Academy title and FFA starting gear. Earlier FFA2 trials left the archived dark configuration on client two. The fixture explicitly selects the retail default for both participants to isolate medium cuts. With latency 100, a 60-point hit at 24288 ms spent 25 armor and 35 health. The second at 25424 ms spent 60 health. The target matched the server at 109, 74 and 14 health. Neither client applied damage locally. The FFA spawn bonus decays independently before combat.
The sustained idle test at latency 100 observed eight consecutive server contacts 352 ms apart. Each spent one shield and zero health, replacing the previous one-point health leak. The 16 ms tick puts the next eligible contact just beyond the 350 ms deadline.

### Academy Power Duel partners

Academy's OnSameTeam compares duel roles before ordinary team rules. The two seated partners share the [Q4 team-damage gate](../../src/game/Player.cpp "idPlayer::CalcDamagePoints") including armor protection when friendly fire is off. Neither the lone duelist nor queued observers join that pair. Native tests check both partner orders and reject the opponent. Direct partner damage and other consumers such as Force targeting remain unqualified.

## Outcast multiplayer reconciliation

Both MP CheckArmor implementations can spend one shield point for a one-point ordinary hit and leave health untouched. [CalcDamagePoints](../../src/game/Player.cpp "idPlayer::CalcDamagePoints") selects CheckArmorMP for JK3MP alone. Campaign SplitShieldDamage is also excluded in MP. In standard JK2MP the SDK clamps protection to damage minus one, so even a fully shielded player can lose health. This is a source comparison of the ordinary branch, excluding invulnerability and alternate rulesets.

[Damage](../../src/game/Player.cpp "idPlayer::Damage") calls Pain on surviving health loss and [Killed](../../src/game/Player.cpp "idPlayer::Killed") on death. Snapshot health loss can invoke Pain remotely. Raven CG_PainEvent selects four health bands and suppresses repeat voice within 500 ms. Q4 uses its own pain policy. Native death handles weapon drops, score notification and respawn delay. The full player_die cleanup and hit region paths remain unqualified.

## Outcast single-player reconciliation

Outcast G_CheckForStrongAttackMomentum uses elapsed startup and remaining return time. [CheckForStrongAttackMomentum](../../src/game/jkx/ai/JediTactics.h "CheckForStrongAttackMomentum") applies the 750 ms gates to the saber wound response. Player damage still enters native pain handling. The subsequent saber branch covers only one part of PlayerPain. This is a source comparison without a new damage replay.

## Four-way combat consolidation

Raven release baselines are Jedi-Outcast 85f5846 and Jedi-Academy d71d53e. Compare OpenJK 260c59c2 for both campaigns and Academy MP. Outcast MP uses its release tree directly. The notes describe source inspection and proposed regression cases. No runtime or fixture results were added.

Follow the incoming hit into [CalcDamagePoints](../../src/game/Player.cpp "idPlayer::CalcDamagePoints"). A valid joint may affect damage before Force mitigation. A bypass skips armor entirely. The shield result separates health damage from shield expenditure. In particular, Raven SP can debit one point in both pools. Those two values are not complementary in every branch.


### Combat shields

**JK2SP, JK3SP** CheckArmor compares stock against half maximum health. The campaign branch calls SplitShieldDamage after Force mitigation. The one-point exception precedes ordinary clamping. Above half, protection consumes the hit up to remaining stock. At equality the ordinary rule rounds 40 percent up. One point consumes one shield but still reaches health. Compare 1 and 5 damage with 50 and 51 shields at 100 maximum health.

**JK2MP** Outcast MP routes to native tier armor or g_armorProtectionMP. The latter preserves at least one health damage from a positive hit. Raven permits complete absorption. Check a five-point hit with five shields under each native ruleset before changing this branch.

**JK3MP** Academy MP calls CheckArmorMP. It requests half absorption for damage_baton and passes false for half reduction. The ordinary split matches. Raven halves armor expenditure after clamping for the sniper discount. This caller does not request it. Compare remaining shields and health independently on a discounted hit.

The comparison covers ordinary player armor. Vehicle shield failure, AT-ST armor and class exceptions have different owners. The recovered comments at the dispatch explain the two independent MP flags and the SP one-point quirk.

### Combat hit-region

**JK2SP, JK3SP** Raven separates a point relative to the target from an exact model surface. Native GetDamageForLocation consumes a supplied joint. SaberDamageForTrace reads the contacted surface separately. An invalid joint keeps the base amount. The saber trace can still identify a limb when cuts are disabled. Compare one torso and one hand contact before testing cut eligibility.

**JK2MP** Outcast MP G_GetHitLocation classifies an impact point. The native joint lookup needs a supplied joint. Saber contact has its own surface path. An unlocated impact cannot recover a region from position alone here. Compare a limb hit with and without a valid joint.

**JK3MP** Academy MP can also use a named surface. Native joint scale, the blaster bypass and saber surface selection are separate paths. A selected region does not guarantee a damage multiplier. ApplySaberDamage uses four quarters for a multiplayer wielder. Compare the selected location separately from health loss.

OpenJK removes the unused radius calculation in the SP point classifier. Its Academy SP surface filter replaces a repeated R2D2 test with R5D2. Compare those two droids separately before extending humanoid evidence to mechanical rigs.

### Combat pain

**JK2SP, JK3SP** Raven PlayerPain combines sound, pain animation and interrupt rules. DamageAtContact saves the old debounce before native Pain. Only a saber weapon and saber damage request ReactToSaberWound. Compare a second strike during debounce, a melee hit and a crush. Raven also considers blood damage, camera and weapon. OpenJK parenthesizes the Academy test without changing precedence.

**JK2MP, JK3MP** CG_PainEvent limits voice cues to once per 500 ms and selects by remaining health at 25, 50 and 75. Native Pain sets pain_delay and calls PlayPainSound with damage. ReactToSaberWound declines MP. The actor method alone does not establish client event timing, health bands or twitch direction. Compare two nonlethal hits 499 and 500 ms apart on a remote player.

### Combat momentum

**JK2SP, JK3SP** Raven requires attack power above level two and a torso clip still matching the move. JKX tests matching commitment and styles 3 or 4 before the timer checks. Startup requires more than 750 ms elapsed. Return requires more than 750 ms remaining. Compare both sides of equality, a replaced torso and a powerful move outside those styles. A style number alone does not prove animation power.

**JK2MP** CheckSaberDamage tests the active attack and saberAttackWound before assigning damage. JKX resolves a sweep and applies victim samples. The campaign pain interrupt exits in MP. The 750 ms SP rule is not an MP requirement. Compare attack contact and resulting reaction independently.

**JK3MP** Academy MP also distinguishes staff, dual and special cuts. OpenJK adds handling for stale blade history. The registered contact counterpart is not a pain interrupt. Check attack phase and blade history before comparing reactions. Do not infer the SP momentum gate from a strong hit.

The MP source entries are contact comparisons only. Their implementation outcomes remain open. The SP timing helper is shared by the player and Jedi wound paths.

### Combat detach

**JK2SP, JK3SP** CanSever checks the cut. ApplySaberDamage saves the pose before DamageAtContact can replace it. RecordLocationDamage accumulates actual health loss. The ordinary contact path needs a lethal hit and captured joints before Detach. Raven CG_Limb hides the old surface on first draw. JKX resolves a matching body and piece before substitution and copies joint transforms into the detached actor. Compare repeated cuts and incompatible model pairs without treating a missing mesh as a failed contact.

**JK2MP** Outcast MP LimbThink uses a server deadline and gravity trajectory. The shared saber path has a capture and rigid-body handoff, but it does not establish a replicated playerlimb. MP outcomes stay open. Check the owning client and a remote peer for a single body substitution and consistent cleanup.

**JK3MP** Academy MP selects mass and bounce by body part. OpenJK checks nonempty limb and cap names before touching NPC surfaces. The JKX rigid body uses a fixed bounce and its removal starts at rest. Do not infer remote pose ownership from a local cut. Check a head and torso on separate clients before crediting the MP path.

The [damage handoff](../../src/game/jkx/weapon/SaberMoveController.cpp "ApplySaberDamage") preserves the pre-hit pose separately from the damage accumulator. The [full detachment overload](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::Detach@2") owns the body and piece. Capture retains the Raven unrestricted dismemberment threshold. OpenJK Academy uses debug_subdivision in the eligibility helpers. Academy modular torso descendants and the SP limb alert are separate from physical flight.

### Combat death

**JK2SP** Raven player_die handles both players and NPCs. Player Killed clears camera ownership, rejects a second death and records the opponent before campaign objectives, weapon release and corpse handling. Compare a second fatal callback during a scripted camera. NPC group, drop and death-pose decisions remain separate.

**JK3SP** Academy also reaches ResetMovementJK3 before the repeated-death guard. Campaign-only pending objectives stay behind CampaignTitle. The native player releases its weapon and selects a death pose. OpenJK adds a pickuppable-saber branch. Check a death during a wall move with a dropped saber before treating this as full Academy item cleanup.

**JK2MP** MP Killed chooses a killer and method before PlayerDeath. It uses native respawn deadlines, including overtime adjustment. Compare a direct kill and a world death during a recent push. A scored death does not establish retail flag return or drop timing.

**JK3MP** Academy MP reaches the same server death hook. Raven also handles no-drop flag return, vehicle and mode-specific cases. OpenJK adds a missing-attacker guard. Check repeat damage, a carrier dying in a no-drop volume and Power Duel replacement separately. The shared respawn timer alone cannot establish those outcomes.

Only the common player cleanup is mapped here. The MP scoring consumer and scripted NPC death callbacks belong to their own subsystems. This pass preserves all earlier runtime observations and adds compilation evidence only.

## Lethal hit discovery

The Raven g_combat variants choose death animations from hit location, momentum and interrupted action. Rolling, spinning, airborne and downed deaths require separate decisions. Academy SP also checks get-up rolls. The SP ledge dive checks support near the victim. [NPC death](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Killed") reaches [SDK death](../../src/game/ai/AI.cpp "idAI::Killed") with authored, crouched and rig-available death choices. Player ragdoll fallback and random selection from death1 through death25 give no evidence for the retail pose or ledge tests.

Both MP releases calculate killer-facing yaw. The warm resolver traced [player death](../../src/game/Player.cpp "idPlayer::Killed") to [LookAtKiller](../../src/game/Player.cpp "idPlayer::LookAtKiller"). The inherited 9453fe45b attacker, inflictor and forward fallback supplies this decision. Q4 applies yaw directly and tracks the killer separately. Death drops require another review. The SDK DropWeapon call observes no-drop and fixed-loadout restrictions. SP checks class and primed thermals, and OpenJK Academy 260c59c2 adds a collectible saber path relative to d71d53e. MP checks weapon and powerup eligibility with Academy Siege suppression. SP key drops distinguish goodie and security keys and stop their velocity. Check Academy message transfer and duplicate prevention against the converted def_security_key drop.

The SP and Academy MP NPC paths also schedule class effects, try BSET_VICTORY on the winner and alert eligible allies by distance and visibility. Check SP sight traces separately. Victim death scripts, Jedi opponent tracking and generic alert storage do not establish those reactions. SP team protection uses noDamageTeam for nonclients and Academy has a free-player exception. Removing protection on friendly death has its own mission consequence. Slow death checks the surviving Jedi and timescale, with an Academy camera veto.

[Sever eligibility](../../src/game/jkx/entity/SeveredLimb.cpp "jkxSeveredLimb::CanSever") and SP hit joints support the existing detach review. MP g_dismember probability, Academy arm injury reset and Siege CFL_HEAVYMELEE eligibility need independent verification. Both MP near-capture helpers are disabled.

## Weapon statistics discovery

Raven g_weapon checks damageable living clients, self and allies before crediting accuracy. Academy MP already guards the attacker in d71d53e. SP additionally filters weapons and means of death. Q4 projectile collision credits the original owner on eligible first impacts through WeaponHit. That accounting leaves the retail eligibility tests open. SP weapon damage credit infers a weapon and adds 30 on a kill, distinct from time carried or enemy count. MP impact rounding differs between Outcast integer conversion and Academy floor or ceiling. Preserve Q4 transport. Academy owner cleanup frees charges without the deferred explosions of DetonateDetPacks.

## Client death and team discovery

Both SP respawn paths request session recovery. Inherited [EvaluateControls](../../src/game/Player.cpp "idPlayer::EvaluateControls") drives delayed forceRespawn and the died session command. The mapped boundary ends before checkpoint selection. Academy MP ClientRespawn includes Siege waits and Power Duel elimination. Native CheckRespawns alone cannot establish those rules. Siege team reassignment, round timers and teammate health and ammunition transmission require separate consumers.

The resolver traced [AutoJoinTeam](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::AutoJoinTeam") from join, spawn and user-info paths. The 9453fe45b team census counts active nonspectators. Raven also excludes ignoreClient and Siege can count desired teams. Retail score tiebreaks differ from the Q4 Marine default. [CheckVote](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::CheckVote") uses a fixed electorate. Academy vote withdrawal and team ballot changes need separate checks on disconnect and transfer. Force disable masks gate Jedi versus mercenary splitting. Jedi Master holder searches and death transfers remain mode responsibilities. The SP Outcast team stub and empty drivable walker death hook supply no active policy.

## Client rig discovery

Outcast SP checks a model whitelist and Academy checks the animation library. Review binding separately from appearance, particularly Academy Hoth2 and Hoth3 torso_g1 and lower_e1 substitutions. [Academy MP model setup](../../src/game/jkx/mp/Character.inl "jkxMultiplayerPlayer::SetupGameModelMP") selects a converted roster by variant. Verify Outcast network appearance and Academy bone channel timing independently. Weapon slot removal and saber model setup support the blade attachment review. Re-reading each named Academy SP hilt is a distinct lifecycle operation. All findings here are source review only.

## Consolidated discovery scope

### Scope combat-accuracy

**Credit eligible hits to weapon accuracy** · `combat.accuracy`

Q4 projectile WeaponHit accounting has its own ownership and impact checks. Raven filters attacks and living enemy targets independently of combat.hit-region or actual damage amount.

- **JK2SP** · applies · Outcast W_AccuracyLoggableWeapon selects weapon and damage types before hit accounting. `game/g_weapon.cpp:LogAccuracyHit`, `game/g_weapon.cpp:W_AccuracyLoggableWeapon`
- **JK2MP** · applies · LogAccuracyHit rejects self, teammate and dead client hits before incrementing shot accuracy. `game/g_weapon.c:LogAccuracyHit`
- **JK3SP** · applies · Academy combines W_AccuracyLoggableWeapon filtering with LogAccuracyHit target checks. `game/g_weapon.cpp:LogAccuracyHit`, `game/g_weapon.cpp:W_AccuracyLoggableWeapon`
- **JK3MP** · applies · Academy LogAccuracyHit checks attacker validity and client allegiance before hit credit. `game/g_weapon.c:LogAccuracyHit`

Discovery evidence in [weapon statistics discovery](jkx-combat-source-inventory.md#weapon-statistics-discovery).

### Scope combat-arm-injury

**Break and restore the injured arm of a living combatant** · `combat.arm-injury`

combat.hit-region locates the hit and combat.detach removes a limb. Academy G_BreakArm instead retains an injury bit consumed by G_UpdateClientAnims and saber transitions.

- **JK2SP** · excluded · Outcast SP pain and severing lack the replicated cumulative arm injury.
- **JK2MP** · excluded · Outcast MP dismemberment does not write a persistent brokenLimbs arm state.
- **JK3SP** · excluded · Academy SP location damage lacks the codemp arm break and animation state.
- **JK3MP** · applies · G_Damage with g_armBreakage sums hand and arm damage to 80, checks right before left and clears injury through G_BreakArm on death. `game/g_client.c:G_BreakArm`

Discovery evidence in [lethal hit discovery](jkx-combat-source-inventory.md#lethal-hit-discovery).

### Scope combat-campaign-score

**Credit campaign score to the responsible actor** · `combat.campaign-score`

SP AddScore writes persistent client points on kills or target_score activation. modes.scoring owns match points and rank changes. Enemy kill counts alone cannot represent negative adjustments.

- **JK2SP** · applies · Outcast g_combat credits kills and subtracts penalties from client score. `game/g_combat.cpp:AddScore`
- **JK2MP** · excluded · Outcast MP AddScore feeds modes.scoring and match ranking.
- **JK3SP** · applies · Academy SP target_score and deaths feed the persistent AddScore path. `game/g_combat.cpp:AddScore`
- **JK3MP** · excluded · Academy MP AddScore is already in modes.scoring.

Discovery evidence in [local frame and collision discovery](jkx-systems-source-inventory.md#local-frame-and-collision-discovery).

### Scope combat-campaign-team

**Resolve campaign allies and protected nonclient targets** · `combat.campaign-team`

SP OnSameTeam gates friendly damage and hit attribution. This precedes combat.shields and differs from session-team membership.

- **JK2SP** · applies · Outcast OnSameTeam checks actor allegiance and noDamageTeam before friendly damage. `game/g_combat.cpp:OnSameTeam`
- **JK2MP** · excluded · Outcast MP g_team uses match team membership for allied damage.
- **JK3SP** · applies · Academy SP OnSameTeam also handles the free-team player exception. `game/g_combat.cpp:OnSameTeam`
- **JK3MP** · excluded · Academy MP g_team uses mode and session rules rather than campaign noDamageTeam policy.

Discovery evidence in [lethal hit discovery](jkx-combat-source-inventory.md#lethal-hit-discovery).

### Scope combat-death-drops

**Choose equipment to leave behind on death** · `combat.death-drops`

Resolverator traces idPlayer::Killed from damage and explicit kills. Its DropWeapon restrictions and JKX Force disarm tossing are separate from Raven death inventory filtering. combat.death ends at lethal dispatch and release.

- **JK2SP** · applies · Outcast SP TossClientItems checks the actor and primed thermal state before dropping equipment. `game/g_combat.cpp:TossClientItems`
- **JK2MP** · applies · Outcast TossClientItems chooses eligible weapons and powerups during player death. `game/g_combat.c:TossClientItems`
- **JK3SP** · applies · Academy SP TossClientItems checks held equipment, with a collectible saber path in OpenJK. `game/g_combat.cpp:TossClientItems`
- **JK3MP** · applies · Academy TossClientItems checks Siege restrictions before ordinary equipment drops. `game/g_combat.c:TossClientItems`

Discovery evidence in [lethal hit discovery](jkx-combat-source-inventory.md#lethal-hit-discovery).

### Scope combat-death-pose

**Choose a death animation from the hit and interrupted action** · `combat.death-pose`

Resolverator locates idAI::Killed and idPlayer::Killed. Authored or random rig-compatible deaths and ragdoll fallback do not settle hit direction and interrupted pose selection. combat.death handles the lethal transition.

- **JK2SP** · applies · Outcast G_CheckSpecialDeathAnim examines active movement before ordinary death choices. `game/g_combat.cpp:G_PickDeathAnim`, `game/g_combat.cpp:G_CheckSpecialDeathAnim`
- **JK2MP** · applies · Outcast player_die requests G_PickDeathAnim before checking dismemberment. `game/g_combat.c:G_PickDeathAnim`
- **JK3SP** · applies · Academy adds get-up roll handling in G_CheckSpecialDeathAnim. `game/g_combat.cpp:G_PickDeathAnim`, `game/g_combat.cpp:G_CheckSpecialDeathAnim`
- **JK3MP** · applies · Academy G_CheckSpecialDeathAnim and G_PickDeathAnim select the death pose before playback. `game/g_combat.c:G_PickDeathAnim`, `game/g_combat.c:G_CheckSpecialDeathAnim`

Discovery evidence in [lethal hit discovery](jkx-combat-source-inventory.md#lethal-hit-discovery).

### Scope combat-ledge-dive

**Redirect lethal impulses toward a reachable ledge** · `combat.ledge-dive`

The SP G_CheckLedgeDive probes for a drop and can redirect motion. This changes displacement independently of the selected death pose or combat.momentum contact test.

- **JK2SP** · applies · Outcast death checks 128 units along velocity and saber impulses probe 72 along push direction. `game/g_combat.cpp:G_CheckLedgeDive`
- **JK2MP** · excluded · Outcast MP G_PickDeathAnim does not perform the SP ledge dive probes.
- **JK3SP** · applies · Academy SP g_combat and wp_saber call G_CheckLedgeDive with distinct velocity and push probes. `game/g_combat.cpp:G_CheckLedgeDive`
- **JK3MP** · excluded · Academy MP special death selection omits the SP forced cliff trajectory checks.

Discovery evidence in [lethal hit discovery](jkx-combat-source-inventory.md#lethal-hit-discovery).

### Scope combat-overmax-decay

**Reduce excess resources on whole-second ticks** · `combat.overmax-decay`

ClientTimerActions retains fractional time across commands. combat.shields splits incoming damage and systems.weapon-use-time counts equipped seconds. Neither determines passive decay.

- **JK2SP** · excluded · Outcast SP ClientTimerActions records weapon-use seconds without overcharge decay.
- **JK2MP** · applies · Outcast MP decrements health and armor above maximum each accumulated second. `game/g_active.c:ClientTimerActions`
- **JK3SP** · applies · Academy SP wp_saber sets FL_OVERCHARGED_HEALTH and ClientTimerActions decrements health only until the flag clears. `game/g_active.cpp:ClientTimerActions`
- **JK3MP** · applies · Academy MP compares both health and armor to STAT_MAX_HEALTH on each elapsed second. `game/g_active.c:ClientTimerActions`

Discovery evidence in [native active client discovery](jkx-player-source-inventory.md#native-active-client-discovery).

### Scope combat-siege-heavy-melee

**Apply Siege heavy melee damage and cutting exceptions** · `combat.siege-heavy-melee`

G_HeavyMelee tests the assigned class at strike and damage resolution. modes.siege-class chooses equipment and combat.detach resolves a cut after eligibility.

- **JK2SP** · excluded · Outcast SP melee damage has no Siege class gate.
- **JK2MP** · excluded · Outcast Saga lacks the Siege class CFL_HEAVYMELEE flag.
- **JK3SP** · excluded · Academy SP actor melee overrides do not read Siege classes.
- **JK3MP** · applies · G_HeavyMelee requires GT_SIEGE and a valid class flag for melee damage exceptions and dismemberment eligibility. `game/g_combat.c:G_HeavyMelee`

Discovery evidence in [lethal hit discovery](jkx-combat-source-inventory.md#lethal-hit-discovery).

## JKX reverse discovery of allied damage and death

[AreAllies](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::AreAllies") handles a same-team Jedi locked onto the player. [ReceivesAlliedHit](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ReceivesAlliedHit") selects the marine-team damage exception. These decisions precede distinct direct and splash reactions. [Killed](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Killed") restores charm before Academy checks the victim team for the local kill counter. Check a charmed enemy killed before expiry as a separate case from an ordinary friendly kill. This source review establishes no gameplay result.

## Retail-first discovery

### Retail first equipment

Separate weapon eligibility, attack arbitration and the effects of a confirmed hit. A shared animator or projectile owner supplies only part of those decisions.

- excluded · JK3MP × 1 · `DismembermentTest`. Standalone limb destruction test loop without an active match callback.
- supporting `combat.detach` · JK2MP × 1, JK2SP × 1, JK3MP × 3, JK3SP × 3 · `DismembermentByNum`, `G_GetRootSurfNameWithVariant`, `G_RemoveWeaponsWithLimbs`. Resolve body surfaces or attachment bolts for severing and remove equipment invalidated by limb loss.
- new `combat.object-destruction` · JK2MP × 2, JK2SP × 5, JK3MP × 2, JK3SP × 5 · `ExplodeDeath`, `ExplodeDeath_Wait`, `ObjectDie`. Handle object death and immediate or scheduled explosion callbacks.
- new `combat.damage-impulse` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `G_ApplyKnockback`. G_ApplyKnockback uses the incoming direction and impulse to alter target velocity and movement timing. This is independent of strong saber momentum.
- new `combat.knockdown-entry` · JK2SP × 2, JK3MP × 2, JK3SP × 1 · `G_CheckKnockdown`, `G_InKnockDown`, `G_Knockdown`. Check and apply knockdown before later get-up selection.
- supporting `combat.hit-region` · JK2MP × 1, JK3MP × 1 · `G_GetHitQuad`. Classify the direction of the incoming hit before choosing a reaction.
- new `combat.limb-contact` · JK2MP × 1, JK3MP × 1 · `LimbTouch`. Handle detached limb contact after native launch.
- unresolved · JK2MP × 1, JK3MP × 1 · `RaySphereIntersections`. The geometric intersection helper needs an active combat caller before assigning a shield or location test.
- new `presentation.score-plum` · JK2MP × 1, JK3MP × 1 · `ScorePlum`. Send the scoring player a transient points event when points are awarded.
- supporting `combat.ledge-dive` · JK2SP × 1, JK3SP × 1 · `G_CheckForLedge`. G_CheckLedgeDive probes for a viable fall before choosing a ledge death.
- supporting `combat.campaign-team` · JK2SP × 1, JK3SP × 1 · `G_FriendlyFireReaction`. G_Damage checks player control and hostility before handling damage from a teammate.
- supporting `weapon.noghri` · JK3SP × 1 · `G_ImmuneToGas`. Filter target classes before applying the poison cloud effect.
- new `combat.npc-pain-pose` · JK2SP × 1, JK3SP × 1 · `G_PickPainAnim`. NPC_ChoosePainAnimation selects wound feedback from the hit region.
- excluded · JK2SP × 1, JK3SP × 1 · `G_SetMissionStatusText`. Calls assigning death-specific mission text are commented out in each campaign death path.
- new `combat.corpse-damage` · JK2MP × 3, JK3MP × 3 · `BodyRid`, `GibEntity`, `body_die`. Resolve damage to a dead body, gibbing and removal after lethal damage has already been processed.
- new `combat.region-multiplier` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `G_LocationBasedDamageModifier`, `G_NonLocationSpecificDamage`. Choose whether a hit receives location scaling and apply the regional damage modifier after region identification.

## Retail-first scope review

### Scope combat-body-drag

**Release a dragged body outside reach** · `combat.body-drag`

Native ragdoll handling and player.drag-target are related. This update decides when to break an existing link.

- **JK2SP** · excluded · Corpse movement from damage or Force impulses has no retained drag target whose distance triggers release.
- **JK2MP** · excluded · Corpse movement from damage or Force impulses has no retained drag target whose distance triggers release.
- **JK3SP** · applies · G_BodyDragUpdate - Ragdoll update checks the grab distance and breaks the victim link outside reach. `game/g_main.cpp:G_BodyDragUpdate`
- **JK3MP** · excluded · ClientThink_real retains a distance check, but TryUse compiles out the ET_BODY acquisition under #if 0. No active drag establishes the index.

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope combat-campaign-suicide

**Allow campaign suicide** · `combat.campaign-suicide`

idPlayer::Damage handles lethal results. The campaign command gate precedes that path.

- **JK2SP** · applies · Cmd_Kill_f - ClientCommand allows the campaign player to trigger the suicide path. `game/g_cmds.cpp:Cmd_Kill_f`
- **JK2MP** · excluded · multiplayer uses a separate command and inventory path from SP.
- **JK3SP** · applies · Cmd_Kill_f - ClientCommand allows the campaign player to trigger the suicide path. `game/g_cmds.cpp:Cmd_Kill_f`
- **JK3MP** · excluded · multiplayer uses a separate command and inventory path from SP.

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay).

### Scope combat-corpse-damage

**Damage or remove a corpse** · `combat.corpse-damage`

Corpse lifetime after death differs from idPlayer lethal damage and corpse queue allocation.

- **JK2SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK2MP** · applies · BodyRid - Resolve damage to a dead body, gibbing and removal after lethal damage has already been processed. `game/g_combat.c:BodyRid`, `game/g_combat.c:GibEntity`, `game/g_combat.c:body_die`
- **JK3SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK3MP** · applies · BodyRid - Resolve damage to a dead body, gibbing and removal after lethal damage has already been processed. `game/g_combat.c:BodyRid`, `game/g_combat.c:GibEntity`, `game/g_combat.c:body_die`

Discovery evidence in [retail first equipment](jkx-combat-source-inventory.md#retail-first-equipment).

### Scope combat-corpse-queue

**Recycle multiplayer corpse slots** · `combat.corpse-queue`

Q4 respawn and presentation must be checked for slot reuse and sinking independently of corpse damage.

- **JK2SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK2MP** · applies · BodySink - Initialize and recycle MP corpse slots during respawn or team transition, with timed sinking and removal. `game/g_client.c:BodySink`, `game/g_client.c:CopyToBodyQue`, `game/g_client.c:InitBodyQue`
- **JK3SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK3MP** · applies · BodySink - Initialize and recycle MP corpse slots during respawn or team transition, with timed sinking and removal. `game/g_client.c:BodySink`, `game/g_client.c:CopyToBodyQue`, `game/g_client.c:InitBodyQue`, `game/g_client.c:MaintainBodyQueue`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope combat-damage-impulse

**Apply hit knockback and movement lock** · `combat.damage-impulse`

idPlayer::Damage reaches native motion. This concerns victim impulse, separate from combat.momentum on saber contact.

- **JK2SP** · applies · G_ApplyKnockback - G_ApplyKnockback uses the incoming direction and impulse to alter target velocity and movement timing. `game/g_combat.cpp:G_ApplyKnockback`
- **JK2MP** · applies · G_ApplyKnockback - G_ApplyKnockback uses the incoming direction and impulse to alter target velocity and movement timing. `game/g_combat.c:G_ApplyKnockback`
- **JK3SP** · applies · G_ApplyKnockback - G_ApplyKnockback uses the incoming direction and impulse to alter target velocity and movement timing. `game/g_combat.cpp:G_ApplyKnockback`
- **JK3MP** · applies · G_ApplyKnockback - G_ApplyKnockback uses the incoming direction and impulse to alter target velocity and movement timing. `game/g_combat.c:G_ApplyKnockback`

Discovery evidence in [retail first equipment](jkx-combat-source-inventory.md#retail-first-equipment).

### Scope combat-environment

**Apply water and hazard damage** · `combat.environment`

idPlayer damage intake is downstream. World exposure, air deadlines and damage cadence need their own checks.

- **JK2SP** · applies · P_WorldEffects - Client frame processing applies recurring drowning or damaging-liquid exposure independently of impact damage. `game/g_active.cpp:P_WorldEffects`
- **JK2MP** · applies · P_WorldEffects - Client frame processing applies recurring drowning or damaging-liquid exposure independently of impact damage. `game/g_active.c:P_WorldEffects`
- **JK3SP** · applies · P_WorldEffects - Client frame processing applies recurring drowning or damaging-liquid exposure independently of impact damage. `game/g_active.cpp:P_WorldEffects`
- **JK3MP** · applies · P_WorldEffects - Client frame processing applies recurring drowning or damaging-liquid exposure independently of impact damage. `game/g_active.c:P_WorldEffects`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope combat-knockdown-entry

**Initiate knockdown on qualifying impact** · `combat.knockdown-entry`

jkxMultiplayerPlayer::KnockDown and SP reactions precede player.get-up. Audit initiation predicates separately.

- **JK2SP** · applies · G_CheckKnockdown - Check and apply knockdown before later get-up selection. `game/g_combat.cpp:G_CheckKnockdown`, `game/g_combat.cpp:G_Knockdown`
- **JK2MP** · applies · ForceThrow gates entry into HANDEXTEND_KNOCKDOWN by proximity and target state. The independent kick-flip case belongs to player.kick-flip-contact. `game/w_force.c:ForceThrow`
- **JK3SP** · applies · G_CheckKnockdown - Check and apply knockdown before later get-up selection. `game/g_combat.cpp:G_CheckKnockdown`
- **JK3MP** · applies · G_Knockdown enters the state whose animation G_InKnockDown recognizes. `game/g_combat.c:G_InKnockDown`, `game/g_combat.c:G_Knockdown`

Discovery evidence in [retail first equipment](jkx-combat-source-inventory.md#retail-first-equipment).

### Scope combat-limb-contact

**Hand detached limbs to native collision** · `combat.limb-contact` → `combat.detach`

The registered LimbTouch callbacks do nothing. Keep this as negative evidence under the existing limb physics outcome in combat.detach.

- **JK2SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK2MP** · applies · the limb registers LimbTouch but its empty body adds no custom hit reaction after detachment. `game/g_combat.c:LimbTouch`
- **JK3SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK3MP** · applies · the limb registers LimbTouch but its empty body adds no custom hit reaction after detachment. `game/g_combat.c:LimbTouch`

Discovery evidence in [retail first equipment](jkx-combat-source-inventory.md#retail-first-equipment).

### Scope combat-npc-pain-pose

**Choose NPC pain animation by hit region** · `combat.npc-pain-pose`

Actor wound pose selection differs from the player wound path in combat.pain.

- **JK2SP** · applies · G_PickPainAnim - NPC_ChoosePainAnimation selects wound feedback from the hit region. `game/g_combat.cpp:G_PickPainAnim`
- **JK2MP** · excluded · The server has no campaign NPC pain selector. PM_PainAnim classifies poses and G_GetHitLocation feeds death and dismemberment.
- **JK3SP** · applies · G_PickPainAnim - NPC_ChoosePainAnimation selects wound feedback from the hit region. `game/g_combat.cpp:G_PickPainAnim`
- **JK3MP** · excluded · NPC_reactions comments out the G_PickPainAnim branch and selects from generic pain clips.

Discovery evidence in [retail first equipment](jkx-combat-source-inventory.md#retail-first-equipment).

### Scope combat-object-destruction

**Resolve explosive object destruction** · `combat.object-destruction`

Native entity death dispatch alone does not determine explosion delay or target activation.

- **JK2SP** · applies · ExplodeDeath@1 - Handle object death and immediate or scheduled explosion callbacks. `game/g_combat.cpp:ExplodeDeath@1`, `game/g_combat.cpp:ExplodeDeath@2`, `game/g_combat.cpp:ExplodeDeath_Wait`, `game/g_combat.cpp:GoExplodeDeath`, `game/g_combat.cpp:ObjectDie`
- **JK2MP** · applies · ExplodeDeath - Handle object death and immediate or scheduled explosion callbacks. `game/g_combat.c:ExplodeDeath`, `game/g_combat.c:ObjectDie`
- **JK3SP** · applies · ExplodeDeath@1 - Handle object death and immediate or scheduled explosion callbacks. `game/g_combat.cpp:ExplodeDeath@1`, `game/g_combat.cpp:ExplodeDeath@2`, `game/g_combat.cpp:ExplodeDeath_Wait`, `game/g_combat.cpp:GoExplodeDeath`, `game/g_combat.cpp:ObjectDie`
- **JK3MP** · applies · ExplodeDeath - Handle object death and immediate or scheduled explosion callbacks. `game/g_combat.c:ExplodeDeath`, `game/g_combat.c:ObjectDie`

Discovery evidence in [retail first equipment](jkx-combat-source-inventory.md#retail-first-equipment).

### Scope combat-ragdoll-response

**Switch a body to ragdoll simulation** · `combat.ragdoll-response`

Q4 articulated physics provides execution. Rig admission and position adjustment precede the handoff.

- **JK2SP** · excluded · Death uses selected animations and corpse physics. Neither path switches the Ghoul2 skeleton to a simulated ragdoll.
- **JK2MP** · excluded · Death uses selected animations and corpse physics. Neither path switches the Ghoul2 skeleton to a simulated ragdoll.
- **JK3SP** · applies · EffectorCollision - Rig eligibility, pose preparation and effector correction determine the transition from animated body to simulation. `game/g_main.cpp:EffectorCollision`, `game/g_main.cpp:G_RagAnimForPositioning`, `game/g_main.cpp:G_RagDoll`, `game/g_main.cpp:G_RagWantsHumanoidsOnly`
- **JK3MP** · excluded · Server combat does not initiate a campaign ragdoll. CG_RagDoll selects client physics under presentation.client-ragdoll.

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope combat-reattach

**Reattach lost limbs and restore caps** · `combat.reattach`

A remote model refresh must reverse surface state left by combat.detach.

- **JK2SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK2MP** · applies · CG_ReattachLimb - Restore a severed limb and hide the matching cap surfaces on reattachment. `cgame/cg_event.c:CG_ReattachLimb`
- **JK3SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK3MP** · applies · CG_ReattachLimb - Restore a severed limb and hide the matching cap surfaces on reattachment. `cgame/cg_event.c:CG_ReattachLimb`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope combat-region-multiplier

**Scale damage by hit region** · `combat.region-multiplier`

combat.hit-region locates the wound. Damage scaling and nonlocation exceptions are subsequent decisions.

- **JK2SP** · applies · G_NonLocationSpecificDamage - Choose whether a hit receives location scaling and apply the regional damage modifier after region identification. `game/g_combat.cpp:G_NonLocationSpecificDamage`
- **JK2MP** · excluded · G_Damage does not apply the campaign region multiplier. G_GetHitLocation supplies death, dismemberment and disruptor hit handling.
- **JK3SP** · applies · G_NonLocationSpecificDamage - Choose whether a hit receives location scaling and apply the regional damage modifier after region identification. `game/g_combat.cpp:G_NonLocationSpecificDamage`
- **JK3MP** · applies · G_LocationBasedDamageModifier - Choose whether a hit receives location scaling and apply the regional damage modifier after region identification. `game/g_combat.c:G_LocationBasedDamageModifier`

Discovery evidence in [retail first equipment](jkx-combat-source-inventory.md#retail-first-equipment).

## Retail-first implementation review

Source comparison against `3f31f11e2`. Each block names the primary implementation under review. The linked scope lists the retail functions and variant exclusions. A primary owner does not establish a one-to-one binding for every helper. Runtime tests and unconfirmed axes remain separate.

### Implementation combat-body-drag

[Release a dragged body outside reach](#scope-combat-body-drag)

- **JK3SP** · missing. Academy g_main calls G_BodyDragUpdate only through heldByClient. JKX ragdoll and Force impulses do not maintain the paired held-client pointers or test distance to break a corpse grip. The debug dragger has no campaign ownership.

### Implementation combat-campaign-suicide

[Allow campaign suicide](#scope-combat-campaign-suicide)

- **JK2SP, JK3SP** · partial · `combat.campaign-suicide.sp.owner1` · `src/game/Player.cpp:idPlayer::Kill`. Cmd_Kill_f reaches Kill and routes a living player through damage_suicide after clearing godmode. SP eligibility and forced-undying exceptions differ.

### Implementation combat-corpse-damage

[Damage or remove a corpse](#scope-combat-corpse-damage)

- **JK2MP, JK3MP** · partial · `combat.corpse-damage.mp.owner1` · `src/game/Player.cpp:idPlayer::Killed`. MP Killed flags gibDeath for lethal overkill or Quad. UpdateDeathShader disables damage as sinking starts. This covers lethal gibs, not subsequent body_die damage on an independent corpse.

### Implementation combat-corpse-queue

[Recycle multiplayer corpse slots](#scope-combat-corpse-queue)

- **JK2MP, JK3MP** · partial · `combat.corpse-queue.mp.owner1` · `src/game/Player.cpp:idPlayer::UpdateDeathShader`. UpdateDeathShader starts timed corpse sinking and disables collision when g_corpseSink allows it (afd128e62). The player owns the corpse, without a separate rolling BodyQue after respawn.

### Implementation combat-damage-impulse

[Apply hit knockback and movement lock](#scope-combat-damage-impulse)

- **JK2SP, JK3SP** · partial · `combat.damage-impulse.sp.owner1` · `src/game/Player.cpp:idPlayer::Damage`. Damage reads knockback and team overrides, pushes velocity and sets 50 to 200 ms recovery. Rank-three Protect gates the push. NPC paths and all Raven exceptions remain separate.
- **JK2MP, JK3MP** · partial · `combat.damage-impulse.mp.owner2` · `src/game/Player.cpp:idPlayer::Damage`. Player damage scales knockback, applies the server push multiplier and limits control for 50 to 200 ms. Raven weapon-specific exceptions remain to compare.

### Implementation combat-environment

[Apply water and hazard damage](#scope-combat-environment)

- **JK2SP, JK3SP** · partial · `combat.environment.sp.owner1` · `src/game/Player.cpp:idPlayer::UpdateAir`. UpdateAir consumes submerged head time, ramps drowning damage and resets on surfacing. Lava, slime and immunity deadlines are outside this comparison.
- **JK2MP, JK3MP** · partial · `combat.environment.mp.owner2` · `src/game/Player.cpp:idPlayer::UpdateAir`. UpdateAir consumes submerged head time, ramps drowning damage and resets on surfacing. Lava, slime and immunity deadlines are outside this comparison.

### Implementation combat-knockdown-entry

[Initiate knockdown on qualifying impact](#scope-combat-knockdown-entry)

- **JK2SP** · missing. G_CheckKnockdown accepts grounded humanoids hit by explosive or radius damage. Player and actor damage apply impulses without that fall-selection branch. Parry, staff and landing knockdowns have separate triggers.
- **JK3SP** · partial · `combat.knockdown-entry.sp.owner1` · `src/game/jkx/ai/NPC_Weapon.cpp:jkxNPC::StaffKnockdown`. The staff contact path rejects active falls and selected rolls before initiating knockdown. This covers a weapon case, not every damage source.
- **JK3MP** · partial · `combat.knockdown-entry.mp.owner2` · `src/game/jkx/mp/Player.cpp:jkxMultiplayerPlayer::KnockDown`. ForceKickFlip enters predicted Knockdown with a deadline. Weapon and general damage entry conditions require separate comparison.

Additional variants reviewed against `2909bd671`

- **JK2MP** · partial · `combat.knockdown-entry.mp.owner1` · `src/game/jkx/mp/Player.cpp:jkxMultiplayerPlayer::ApplyThrow`. ForceThrow calls ApplyThrow after target trace. ThrowKnockdown requires rank 3, weaker defense and distance at most 128, then starts QuickKnockdown for 1100 ms (2ace42277). The rank passed here lacks the retail Absorb conversion.

### Implementation combat-npc-pain-pose

[Choose NPC pain animation by hit region](#scope-combat-npc-pain-pose)

- **JK2SP, JK3SP** · partial · `combat.npc-pain-pose.sp.owner1` · `src/game/Actor.cpp:idActor::Pain`. idAI::Pain invokes idActor::Pain, choosing available pain_type_damageGroup then type or group fallbacks. This differs from G_PickPainAnim hit-location tables. Jedi choose separate flinch clips.

### Implementation combat-object-destruction

[Resolve explosive object destruction](#scope-combat-object-destruction)

- **JK2SP** · missing. CeilingTurret::Killed fires targets only when a damaged model exists. Retail turret death otherwise calls ObjectDie to fire targets and free itself. The deferred cargo barrel callback also lacks an import.
- **JK2MP** · inactive. CODE-mp at 85f5846 has a single ObjectDie invocation inside ExplodeDeath. Its only external invocation is commented at g_items.c:939, with no callback assignment or other actor calling either function. This chain is unreachable.
- **JK3SP** · missing. The Academy actor and scenery import omits object_cargo_barrel1, so GoExplodeDeath cannot be scheduled from its delayed callback. CeilingTurret::Spawn rejects GAME_JK3 before a no-wreck ObjectDie branch could run.
- **JK3MP** · missing. codemp g_turret.c and g_turret_G2.c call ObjectDie when no wreck remains. Neither misc_turret nor misc_turretG2 is imported by ReadAcademyScenery. CeilingTurret rejects MP, and SiegeBrush target activation is unrelated to turret removal.

### Implementation combat-ragdoll-response

[Switch a body to ragdoll simulation](#scope-combat-ragdoll-response)

- **JK3SP** · partial · `combat.ragdoll-response.sp.owner1` · `src/game/Actor.cpp:idActor::StartRagdoll`. Killed can start native articulated simulation from the actor pose. Raven effector collision recovery and per-rig gating remain unverified.

### Implementation combat-reattach

[Reattach lost limbs and restore caps](#scope-combat-reattach)

- **JK3MP** · missing. Retail cg_players calls CG_ReattachLimb when a living actor still carries the missing-limb marker. JKX Detach sets suppressSurfaceMask on the body and detached model without a replicated limb marker, matching live-player transition or cap reset in the MP client.
- **JK2MP** · missing. Retail cg_players calls CG_ReattachLimb when a living actor still carries the missing-limb marker. JKX Detach sets suppressSurfaceMask on the body and detached model without a replicated limb marker, matching live-player transition or cap reset in the MP client.

### Implementation combat-region-multiplier

[Scale damage by hit region](#scope-combat-region-multiplier)

- **JK2SP, JK3SP** · partial · `combat.region-multiplier.sp.owner1` · `src/game/jkx/weapon/BoltProjectile.cpp:jkxBoltProjectile::BlasterDamage`. Actor and player hit paths select BlasterDamage for JKX bolts. It uses surface quarters or joint ancestry for head, hand and leg scaling. Other weapon exemptions remain unverified.
- **JK3MP** · partial · `combat.region-multiplier.mp.owner2` · `src/game/jkx/weapon/BoltProjectile.cpp:jkxBoltProjectile::BlasterDamage`. Actor and player hit paths select BlasterDamage for JKX bolts. It uses surface quarters or joint ancestry for head, hand and leg scaling. Other weapon exemptions remain unverified.

## Open outcome review at d4b7b7584

These findings trace the remaining open outcomes to active callers or missing dependencies. Each block identifies the primary owner for comparison. Source findings do not establish runtime verification.

### Review combat-detach

- **JK2MP, JK3MP** · Capture the limb before detachment · partial; Hand the detached limb to native physics · partial · `src/game/jkx/entity/SeveredLimb.cpp:jkxSeveredLimb::Capture` · `combat.detach.mp.1`. ApplySaberDamage captures valid hit locations before damage and passes lethal poses to Detach for rigid-body flight (dee84145d). Model and severability gates remain. Rest cleanup and fixed bounce differ from LimbThink, and remote substitution is unverified. [Prior evidence](#combat-detach)

### Review combat-momentum

- **JK2MP, JK3MP** · Test strong attack momentum on contact · partial · `src/game/jkx/weapon/SaberMoveController.cpp:jkxSaberMoveController::ResolveContacts` · `combat.momentum.mp.review1`. ResolveContacts tests strike damage and uses SaberRecoil to bounce body parries or weaker clashes while sparing strong clashes. This does not establish CheckSaberDamage phase and stale-blade exceptions across all styles. [Prior evidence](#combat-momentum)

### Review combat-accuracy

- **JK2SP, JK3SP** · Credit eligible hits to weapon accuracy · partial · `src/game/Projectile.cpp:idProjectile::Collide@2` · `combat.accuracy.sp.review1`. Collide credits player hits on AI through AddProjectileHits but excludes a redirected bolt from a different shooter (afd122d62). No full W_AccuracyLoggableWeapon weapon and damage filter here. [Prior evidence](#scope-combat-accuracy)
- **JK2MP, JK3MP** · Credit eligible hits to weapon accuracy · partial · `src/game/Projectile.cpp:idProjectile::Collide@2` · `combat.accuracy.mp.review2`. Collide sends WeaponHit the first-hit and original-shooter test. The native stat event tracks weapon hits but is not the full LogAccuracyHit victim and weapon eligibility check. [Prior evidence](#scope-combat-accuracy)

### Review combat-arm-injury

- **JK3MP** · Break and restore the injured arm of a living combatant · missing. MP injury handling lacks a persistent brokenLimbs mask and G_BreakArm clearing and offhand suppression. A lethal sever cannot restore an arm on a living player. [Prior evidence](#scope-combat-arm-injury)

### Review combat-campaign-score

- **JK2SP, JK3SP** · Credit campaign score to the responsible actor · missing. AI death announces the kill and checks objectives. No SP client score award or penalty equivalent to AddScore was found. PlayerDeath scoring belongs to MP. [Prior evidence](#scope-combat-campaign-score)

### Review combat-campaign-team

- **JK2SP, JK3SP** · Resolve campaign allies and protected nonclient targets · partial · `src/game/Actor.cpp:idActor::Damage` · `combat.campaign-team.sp.review1`. Damage compares actor teams and dispatches OnFriendlyFire with a JKX allied Jedi exception (7c368c593). This is narrower than OnSameTeam for nonclient targets protected by noDamageTeam. [Prior evidence](#scope-combat-campaign-team)

### Review combat-death-drops

- **JK2SP, JK3SP** · Choose equipment to leave behind on death · partial · `src/game/ai/AI.cpp:idAI::Killed` · `combat.death-drops.sp.review1`. Killed enumerates def_drops and handles recovered weapons and the conditional E11 drop. These authored slots do not implement every TossClientItems weapon, ammo and inventory exception. [Prior evidence](#scope-combat-death-drops)
- **JK2MP, JK3MP** · Choose equipment to leave behind on death · partial · `src/game/Player.cpp:idPlayer::DropWeapon` · `combat.death-drops.mp.review2`. Killed calls DropWeapon outside noDrop, subject to buying and fixed loadout rules plus def_dropItem. It does not enumerate the Raven inventory and powerup drop list. [Prior evidence](#scope-combat-death-drops)

### Review combat-death-pose

- **JK2SP, JK3SP** · Choose a death animation from the hit and interrupted action · partial · `src/game/ai/AI.cpp:idAI::Killed` · `combat.death-pose.sp.review1`. Killed selects an authored death clip, a crouched option or a random available death variant before ragdoll. The selection lacks the full hit and interrupted-action table. [Prior evidence](#scope-combat-death-pose)
- **JK2MP, JK3MP** · Choose a death animation from the hit and interrupted action · missing. Player Killed enters ragdoll or the native death path. UpdateAnimState delegates dead MP players to idActor without Raven hit-specific and interrupted-action death selection. [Prior evidence](#scope-combat-death-pose)

### Review combat-ledge-dive

- **JK2SP, JK3SP** · Redirect lethal impulses toward a reachable ledge · missing. Damage applies knockback and Killed selects the death response without probing alternative ledge destinations or redirecting the lethal impulse as G_CheckLedgeDive does. [Prior evidence](#scope-combat-ledge-dive)

### Review combat-overmax-decay

- **JK2MP, JK3MP** · Reduce excess resources on whole-second ticks · partial · `src/game/Player.cpp:idPlayer::UpdatePowerUps` · `combat.overmax-decay.mp.review1`. Think calls UpdatePowerUps with separate health and armor pulses and Classic exceptions. Retail accumulates whole seconds and tests both values against maximum health each tick. [Prior evidence](#scope-combat-overmax-decay)
- **JK3SP** · Reduce excess resources on whole-second ticks · partial · `src/game/Player.cpp:idPlayer::UpdatePowerUps` · `combat.overmax-decay.sp.review2`. Think calls UpdatePowerUps with separate pulse and powerup rules. It does not use the FL_OVERCHARGED_HEALTH gate and residual-second accounting of ClientTimerActions. [Prior evidence](#scope-combat-overmax-decay)

### Review combat-siege-heavy-melee

- **JK3MP** · Apply Siege heavy melee damage and cutting exceptions · missing. The Siege loadout and melee attack paths have no CFL_HEAVYMELEE eligibility query for the class-specific damage and dismemberment exceptions. [Prior evidence](#scope-combat-siege-heavy-melee)

## Combat entry points

C0 baseline at `52c844f67`. Compare Raven Outcast `85f5846` (`code` and `CODE-mp`), Academy `d71d53e` (`code` and `codemp`) and OpenJK `260c59c2` for the maintained paths. All use `game/g_combat` for the damage transaction. Source review alone gives no new gameplay verification.

| Scope | Retail decision | JKX entry and risk |
|---|---|---|
| Both campaigns | OnSameTeam and G_Damage distinguish direct hits, player safety and friendly splash. CheckArmor spends a point on a one-point hit without shielding health. | [Actor damage](../../src/game/Actor.cpp "idActor::Damage") and [player damage](../../src/game/Player.cpp "idPlayer::DamageAtContact") take separate team branches. Check both receivers. |
| Both multiplayer titles | CheckArmor normally absorbs the full hit up to remaining shields. Weapon flags can reduce eligible damage before clamping. | [CalcDamagePoints](../../src/game/Player.cpp "idPlayer::CalcDamagePoints") also serves damage previews. At intake only Academy used CheckArmorMP from `4ec362205`. Preserve the distinction between computing a split and charging inventory. |
| Outcast MP | G_GetHitLocation supports death and sever choices. Its presence does not imply Academy's live damage modifier. | Keep contact classification independent from health scaling. |
| Academy MP | G_LocationBasedDamageModifier precedes armor. G_HeavyMelee depends on Siege class flags. G_BreakArm requires optional cumulative injury. | Check the hit point at the caller, active class at the server and remote presentation after injury and death. |

Native Q4 owns collision results, authoritative player entry, movement impulses and replication. JKX determines which retail rules apply. Qualification must distinguish a rejected hit, a hit absorbed in full and a hit that spends shields while still damaging health.

### Shield transaction

The campaign lightning definition now follows the zero damage flags in Raven and OpenJK Lightning rather than forcing an armor bypass. A low-shield one-point hit spends one shield and still costs one health. This is separate from the shield flash. Grip and drain retain their own flags.

In both MP releases the self-hit adjustment comes before CheckArmor and leaves the original push intact. The direct baton, bowcaster, flechette pellet and moving rocket request half absorption. An exploded rocket does not. Neither shipped sniper requests the commented armor discount. DEMP2 spends shields before reducing the remaining positive health cost to a third with a minimum of one. The native MP player type now selects this calculation in both games. [DamageFlagsMP](../../src/game/jkx/mp/Player.cpp "jkx::DamageFlagsMP") identifies the direct-hit exceptions. The player damage preview remains free of inventory writes. No change to hit classification in this batch.

Release compilation covered the new shield sequences in SaberSweepTest and the self-hit and DEMP assertions in JK2CombatPolicyTest. Runtime qualification pending.

### Protection and actor hits

The SP health gate runs after the shield transaction. A friendly actor targeting the player can hurt them, an accidental shot cannot, and self hits remain eligible. Direct player-team hits on NPCs and allied splash have distinct health results. [AlliedSplashDamage](../../src/game/jkx/ai/NPC.cpp "jkxNPC::AlliedSplashDamage") preserves virtual pain handling and restores the previous splash context on return. The Jedi-only DamageFrom wrapper folded into Damage. Probe and ground droid DEMP modifiers now share the NPC class decision with Sentry and Interrogator. Academy adds the hazard trooper saber and corrosive exceptions.

Raven breakables translate team strings in both campaigns. The nonclient early damage rejection is commented out in each G_Damage. OnSameTeam still matters for opponent selection. Treating every protected nonclient as damage immune would incorrectly suppress chain explosions. Academy's free-team hostile player needs a separate allegiance producer. No new team value is inferred from native marine or strogg slots.

Both multiplayer titles retain push before protection. Spawn protection defaults to 3000 ms and ends on attack. Existing prediction scenarios set the window to zero so an immediate shot remains a valid damage check. Siege explosives against saber users take the actual three-quarter multiplier. Saber hits below 100 against other loadouts scale by four up to 100. Spawn reset changes no Force loadout, reconnect, fall or style policy. The MP radius path retains its existing dispatch.

**Blocked grant.** G_HeavyMelee in Academy requires a valid Siege class with CFL_HEAVYMELEE. The shipped wookie.scl comments out the grant because of damage to walls. ReadSiege resolves map themes without assigning a class to a player. A positive custom-class test needs class assignment and the dismemberment consumer. No actor receives the flag merely by joining a Siege team.

The C1 Release build includes team, droid, hazard, spawn and Siege decision checks. These are source and compilation results. Live testing is tracked separately.
Both native executables returned zero at the C1 boundary. Fresh clangd diagnostics reported no errors in the nine edited translation units.

### Regional contact and arm injury

The native damage call now carries a point, joint or explicit saber region only for that contact. The two campaign paths and Academy MP can resolve posed hits, while Outcast MP uses its positional grid. The MP grid retains the original center-cell fallthrough. Outcast MP has no live location multiplier. Its debug trace records the region, while selecting death animations from that region belongs to the death review. A region produced by a blade sweep is separate from the decision to use that region.

In SP the actor and player paths apply G_NonLocationSpecificDamage exclusions and round the eligible health remainder upward. The original saber sweep supplies a weight once. The existing bolt surface lookup remains available to campaign bolts. Academy checks Rage survival after the final weight. For Academy MP, the server applies G_LocationBasedDamageModifier before armor. Disabled scaling, a missing point, idle saber contact and explicit bypass leave the incoming value intact.

Academy MP tracks confirmed arm and hand damage separately per side. The optional g_armBreakage switch defaults off. At 80 points the right side takes precedence and staff users are exempt. Injury affects attack speed, saber damage, usable equipment and held powers. The server sends a life-tagged reliable event including initial join state. No field was inserted into the player snapshot. Death suppresses the injury and a new life clears the totals. Animation bindings require an Academy character declaration refresh. Disabled retail bone overrides remain inactive. The independent saber contest rank still depends on a contest resolver.

Both campaign and multiplayer builds retain native collision, hit confirmation and animation ownership. New fixtures exercise directional bins, multipliers, bypass, Rage survival, threshold ordering and stale life rejection. A live match with ordinary contact does not verify arm breakage.

### Combat qualification at b4ad5bcaf

Release game module SHA-256 `cfb0b0ed651c86b4b82a5cadebe70352050ee7c26c8705690f8b049f96da9d1c` matched both DLL outputs under builddir/content/jkx and the staged .install/jkx/game_x64.dll. The initial package still contained the old lightning bypass. Rebuilding jkx-pack explicitly, installing and reading the packaged declaration confirmed its removal before the campaign damage tests. Native player-bindings refreshed the two Jaden pain animations. Maps, collision, saves and lighting were unchanged.

All four variants used the staged runtime, isolated profiles, muted 720p windows and the secondary display. Both native executables passed. Fresh diagnostics reported no errors in the edited translation units. These checks are recorded for this revision separately from baseline certification.

| Block and scope | Input | Observed |
|---|---|---|
| combat.shields.sp.1 and sp.2, both campaigns | Pit and Yavin1b, 100 health, 10 incoming with 10 or 80 armor | Health and armor ended at 94/6 and 100/70. One point against 10 armor yielded 99/9. |
| combat.hit-region.sp.1 and combat.region-multiplier.sp.owner1 | Same 10 point hit with 10 armor at cranium | Both campaigns spent four armor, then doubled six health damage, ending at 88/6. |
| combat.shields.mp.1 and mp.2, JK2MP | Pit listen server with armor, ordinary hit then baton definition | First hit spent ten armor without health loss. The 22 point declaration split 11/11. The native weapon value differs from Raven's 20. This case checks the split only. |
| combat.shields.mp.1 and mp.2, JK3MP | Academy contact arena with 25 shields, two clients | An idle hit spent one armor. A 60 point cut spent the other 24 plus 36 health. Both peers reached a minimum of 11 health. |
| combat.hit-region.mp.1 and combat.arm-injury.mp.1, JK3MP | Listen server, enabled breakage, upper arm then hand | After 25 armor the first hit dealt 79. The next hand point triggered one right-arm event and BOTH_PAIN3. Another point did not repeat the event. Remote injury replay and join during injury were not exercised live. |
| MP eligibility, JK2MP | Two clients, identical Pit saber contact setup, protection off and extended to 60 seconds | Unprotected health went 100 → 40 → −20. With protection, three 60 point strikes and two idle contacts left both views of the target at 100. |

Reproduce with tools/tests/jkx_campaign_damage.py and tools/tests/jkx_mp_prediction.py using two clients and --contact, then repeat with --protected-contact or --academy-contact. The listen-server joint test uses world damage so it cannot establish the Academy player-versus-player regional multiplier. Its numeric decisions, team policy, droid exceptions and Rage survival have fixture coverage. Companion reactions, the independent saber contest, class grants and region-driven Outcast MP death presentation have no fresh live evidence here.

### Reaction and death review

The four variants enter C3 at the damage transaction documented above. In both campaigns G_CheckKnockdown consumes the explosive hit and G_CheckLedgeDive uses different ranges for saber push and lethal velocity. In MP the command path also owns knockdown. Native projectile, hitscan and radius impulses must be checked before supplying velocity from damage.

For C4 compare PlayerPain and G_PickPainAnim separately from CG_PainEvent. For C5 follow player_die through G_PickDeathAnim, G_Dismember, CG_Limb and the living player restoration path. Keep death drops, corpse recycling, score and environmental damage with their own register IDs. A native ragdoll alone does not establish a match for the Academy effector callbacks.

### Impulse and fall entry

Both campaign releases double G_ApplyKnockback strength up to 120, weaken horizontal velocity under gravity and reflect downward hits. The SP class, pose and weapon gates precede this step. An immediate blast and a direct projectile using the same declaration have different timing. The original actor origin sits 24 units above the feet. Add the separate 24 units of blast lift only once. The native actor damage path now scopes blast context and the lethal push to the current call. A dead actor or a loose weapon can still take native physics impulses.

G_CheckKnockdown checks ground support, view, strength and upward velocity. Its fall selection shares the staff reaction with the original 300 strength for a weapon blow. Academy Jedi can resist. The two campaign versions of G_CheckLedgeDive trace along the incoming push for 72 units or along velocity for 128 on death. A shallow or obstructed drop cannot redirect the body. Apply the result after the native body switch. A bound falling voice and the appropriate rig are still required.

For MP player hits the active calculation is in G_Damage. G_ApplyKnockback is a separate DoImpact helper. Use the pre-armor value capped at 200 with the server push multiplier and keep a running movement timer. Academy scales saber velocity separately and tests its integer setting before locking movement. Do not double the self push when self damage is halved. Neither title gives ordinary shots a generic Force knockdown. Outcast uses its 1100 ms throw reaction. Academy uses a 700 ms deadline and shorter reach against stronger defense.

The Academy MP Rancor and alternate concussion attack need their own producers. Per-blade knockback modifiers need a hilt value associated with the striking blade. These are dependencies of those specific attacks. C3 does not assign an inferred class, active Absorb or custom saber flag. The native combat policy and saber sweep fixtures passed in Release. Live qualification follows the combined reaction batch.

### Pain and momentum

C4 compares Raven Outcast 85f5846 and Academy d71d53e8 with OpenJK 260c59c2. Both campaign PlayerPain paths allow a repeat reaction above ten damage. JKX follows the OpenJK Outcast full-body correction and Academy torso ownership. Blood feedback, the strict 500 ms voice boundary, scripted speech, gas and crouch exceptions are separate from pose selection. Player and Jedi check that the torso still owns the attack before applying title-specific power and the 750 ms strong swing window. NPCs use the struck region when their rig supplies the clip.

Multiplayer damage feedback accumulates by frame. Life-tagged health events separate the server debounce from the client 500 ms replay filter. Academy keeps small nicks. Outcast retains the snapshot and old-sounds paths. Academy's default d_saberSPStyleDamage path scales traced contact by attack power, length, fraction and mode before rounding up. The alternate ramp retains its own guard decision. Both apply the non-saber modifier before Siege rules.

Release compilation and the combat and saber fixtures passed. The native converter refreshed 22 Outcast declarations and Academy character bindings. Kyle and Jaden each resolve 25 numbered death clips. Live contact and feedback checks follow at the campaign boundary.

### Lethal handoff

C5 follows the two releases of player_die and G_PickDeathAnim through the actor's current channels. G_CheckSpecialDeathAnim applies to SP and Academy MP. Outcast MP goes directly to hit selection. JKX resolves a single pose before Killed can replace the animator or physics owner. Campaign calls preserve authored finisher and guilt poses, query ledge clearance and deliver the selected launch after the native handoff. The Q4 collision solver retains its own friction and gravity. The server sends a life-tagged pose to peers and late joiners. Campaign grip and lightning release on death. Both multiplayer releases prime the victim's planted charges once. The later OpenJK Siege team-change removal belongs to a different death cause.

D03 separates cut eligibility, pose capture and flight. The server sends the accepted location, point and launch vector. Each observer resolves the compatible cut mesh before replacing surfaces. Client rigid bodies use the retail launch-relative lifetimes of 4–8 seconds in Outcast and 8–16 in Academy. Native collision response replaces exact retail bounce counts. Respawn and authoritative life changes restore the original surface mask. A missing optional cap no longer rejects the entire limb. Cuts still require an authored root, a matching component and an addressable surface. The 32-surface mask limits repeated substitutions. Campaign limbs retain the enemy alert through settlement. This review covers the mapped pose and flight decisions. It does not establish multiplayer corpse recutting or vehicle-part support.

Academy's G_RagDoll and SpeederNPC.c at d71d53e8 distinguish a forced simulation from an inhibited death. The compatible NPC AF checks the time gate, joint contacts and airborne speed, with native constraints handling impacts. A displaced pilot sets noRagTime to -1. Ordinary unobstructed deaths retain their terminal-frame transfer. The player definition has no validated family-specific AF binding. Effector accumulation and held-corpse dragging depend on additional rig and grab ownership. Keep ragdoll-response partial.

### Academy body transfer

The follow-up to dc047c2aa resolved the suspected rig dependency. All six staged Jaden families, Jaden's base model and Academy Reborn have the same 54 joint names, parents and reference transforms. The existing jk3_humanoid AF covers that set. The player validates the equipped skeleton against Jaden and reuses the humanoid hinge definitions. The shared actor selects the current authored frame on immediate takeover or the terminal frame on normal completion. An active reciprocal grab can cause early takeover and transfers collision ownership to the new body. Invalid or distant grips release. An exact death AF is unloaded after returning to live player physics.

Raven's G_RagDoll and G_RagAnimForPositioning supply the entry and pose decisions. Q4 constraints resolve collisions and drag. The scored decision is switching the body to simulation. Numerical matching of Ghoul2 effector sums and collision trajectories is outside that claim. The forced-entry fixture checks every joint at the actual transfer.
### Combat qualification at 3c29b34aa

The Release game module under builddir/content/jkx and .install/jkx/game_x64.dll both produced SHA-256 `96E391F753490BC9D59A704A1B36E816FEA3F556388CB57EE4C2DE080F0064E3`. The loader copy needs the jkx-mod dependency before jkx-stage and install. The combat policy and saber sweep executables passed. Automated sessions used isolated writable profiles and the single staged install. The native roster refresh validated 84 Outcast meshes and 28 bot entries, then 138 Academy meshes and 43 bot entries.

| Check | Observation |
|---|---|
| jkx_campaign_damage.py | Pit and Yavin1b each chose BOTH_DEATH17 once after lethal lightning. Forced Academy takeover at frame 0 retained all 54 joints with maximum position error 0.000492 and axis error 0.000004. Both MP armor checks and Academy's arm injury check passed. |
| jkx_vehicle_course.py --transfer left | The prior pilot died at 6912 ms and held the authored frame with noRagTime -1. No AF started for that pilot. |
| jkx_mp_prediction.py --getup quick | Outcast entered BOTH_FORCE_GETUP_B3 at 20528 ms, with a rise of 200 and recovery observed at 21136 ms. |
| --contact and --limb-contact | Outcast medium dealt 60 twice. Both observers received health 40 in the 50 band. The strong cut dealt 100 and both observers displayed region 13 with pose 14 at 21888 ms. |
| --academy-contact --contact | Mode 1 sent six contacts and ended on 92 health. The victim received 111 → 93 in one snapshot. Both peers also received the intervening 99 health pain event. The fixture checks the 16 ms hit chain and each shield split. |
| --academy-contact --contact --limb-contact --saber-damage-mode 0 | Both clients observed pain at 46 health and a fatal region 13 cut at 20320 ms, pose 11. Both MP tests compare point, launch velocity and a single presentation per peer. |
| --academy-contact --idle-blade | Mode 1 produced no hit. Mode 2 spent one shield point twice, 352 ms apart. The observer received the fast ready stance in both trials. |
| --respawn | Outcast and Academy advanced from life 2 to 3 with death events scoped to the old life. A cold Outcast client initially timed out before gameplay. Both reruns passed. |
| --death-packs | At dc047c2aa each server primed one planted charge on death. No extra remote command was sent. |

The cut trials exercise model substitution and launch. A second pair of trials inspected the victim before and after respawn in the same client slot. Both titles showed a left-arm replacement and saved mask in life 2. Both keys were gone in life 3 with positive health. Individual bounces were not measured. Campaign cliff launches, NPC pain coverage across the roster and every special death pose were not live-qualified. These observations remain recorded against their tested revision, separate from the dashboard's fixed baseline.

## Remaining combat review

At `cdadb644a` the register has 11 C6 outcomes, 11 C7 outcomes and nine C8 outcomes requiring work. JK2MP object destruction is inactive because its only external call is commented out. Keep the separate Academy Siege heavy melee blocker visible. Count implementation and observed gameplay independently. For C6 compare the four radius and hit paths before changing the shared projectile, then check SP breakable and MP turret callbacks separately.

### Campaign kill command

Both Raven SP releases and OpenJK check the five-second respawn window in `Cmd_Kill_f` before clearing god mode. The shared [Kill](../../src/game/Player.cpp "idPlayer::Kill") now uses the saved spawn stamp, reports early rejection through localized feedback and sends zero health directly to Killed. Ordinary damage mitigation cannot cancel an accepted command. The multiplayer spectator, delay and damage branches retain their order. The LocationDamage fixture checks elapsed times 4999 and 5000 ms. Live command checks are pending.

### Blast cover, hit credit and sentry destruction

Raven JK2 `85f5846` and Academy `d71d53e` use midpoint plus four XY probes in CanDamage. OpenJK retains those trace decisions. [RadiusDamagePoints](../../src/game/Game_local.cpp "idGameLocal::RadiusDamagePoints") tests cover independently of Q4 physical push. The SP solid and brush rules differ. MP requires a clear offset trace. Academy SP vehicles moving away above 300 units per second reduce the blast. Native bounds, collision and existing self-damage policy remain in use.

Both campaigns separate player hit eligibility from mission weapon statistics. The original owner and converted shot identity matter even after a weapon change. MP credits the current owner once across direct and splash hits. Check the pre-damage target so lethal shots still count. Shot and hit counters have no new mission menu consumer.

SP_PAS assigns turret_die to deployed sentries in both games. [Killed](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::Killed") disables further hits before optional splash and activates targets before removal. The wreck path remains separate. No cargo barrel placements or supporting Elite Force models were found in the eight archives. The delayed barrel path remains unsupported. JK2MP has no live ObjectDie caller. Academy MP requires a no-wreck G2 turret (turbo flag 8). None of the six Desert or two Hoth G2 placements sets it. The custom turret path still needs its own spawner and damage owner.

Pending checks include the RadiusTest and AccuracyTest fixtures, both campaign sentry commands and server hit credit for two Academy pistol shots.

### Exposure, timed decay and campaign score

Both MP ClientTimerActions compare health and armor to maximum health on each elapsed second. Spawn-relative elapsed intervals retain the remainder across pickups. Academy SP instead marks only excess health granted by rank-three Drain and clears that mark on a subsequent tick at or below maximum. The campaign uses saved actor arguments and the existing spawn stamp. Outcast SP keeps the existing powerup path.

P_WorldEffects tests SP eye immersion outside cameras and MP head immersion. The shared clock resets on surfacing and advances from the prior deadline. Drowning suppresses same-frame sizzle. Lava and slime use SP and MP rates and distinct pain gates. Q4 provides volume queries, damage and sound. The native material converter retains slime contents. Exposure covers living players. NPC weather, poison and space triggers have separate producers. No playable suit or swamp trooper grant was found for the corresponding policy inputs.

Both campaign death handlers charge self and friendly kills to the attacker and world kills to the victim. The relay awards its activator after the use callback. Saved PERS_SCORE is local to the level and independent of MP stats and enemy counts. Neither travel string exports it. The campaign score fixture checks repeated lethal requests, named clients, target use and reload. The native movement and material fixtures check liquid exposure and timing. Live checks are pending.

### Transfers and corpse lifetime

The original campaign TossClientItems inspects held equipment before death pose replacement. The shared death path samples the hit region and primed throw, distinguishes a full disruptor shot from other alternate hits, and passes weapon loss to the existing saber owners. NPC drops use fixed quantities. The Academy OpenJK optional collectible saber setting is absent in the original release. Unsupported Mark carriers, standalone no-drop volumes and unavailable hilt metadata limit the corresponding branches.

Both MP releases consider the pending weapon while lowering the pistol. Reserve eligibility precedes the full pickup quantity. The native item owner supplies motion, touch and expiry. Force Boon uses remaining whole seconds outside team deathmatch. Academy additionally excludes Siege and rejects explosive pickups at capacity. Missing old pistol and concussion slots, other timed pickup producers and converted no-drop volumes limit coverage.

The server copies each outgoing body once before resetting the player. Eight native slots per arena retain a separate physics body and replicate the pose, skin, tint and limb state. The original disabled GibEntity path remains disabled. Body damage clamps at -39, with disintegration allowed on a queued body or after the player grace period. Outcast sinks after 45 seconds. Academy fades after 30 seconds and unlinks 18 seconds later. Matching clients need the new body entity definition and event. Alignment-specific effects and hilt attachments remain presentation dependencies.

The previous body-drag entry predates `4d8949d5a` and `3c29b34aa`. Resolverator traced UpdateAnimationControllers into the Academy grab owner. Both saved references must agree. On a dead AF target G_BodyDragUpdate pulls horizontally above 12 units and releases above 64. The Q4 forearm constraint supplies the wrist goal. This is a reconciliation of existing code.

### Death drop entry points

Both campaign kill commands and ICARUS kills bypass the usual lethal damage trace. They now sample equipment before replacing the pose. A second script kill on a dead actor exits before the transfer. The explicit suicide cooldown remains in force.

Both MP player_die paths (Outcast 85f5846 game/g_combat.c lines 1470–1504 and Academy d71d53e8 codemp/game/g_combat.c lines 2624–2662) distinguish explicit suicide from ordinary self damage. For CTF the server resets the carried enemy flag before native drop handling on suicide, a falling death or no-drop. Other deaths retain ordinary flag loss. Qualification uses duplicate scripted kills and a primed thermal in both campaigns, the native death policy fixture and a four-client CTF match.

### Combat qualification December 2026

These results supersede the pending checks above. Recorded observations use the staged Release runtime, isolated profiles and muted secondary-monitor Vulkan clients at 720p. They do not certify every branch or change the approved baseline.

* At `82770c61f` (game DLL SHA-256 `EE10CA2F261D9B138E6BAF4D92AC8706729CCE4A9DF8CC286FC48B8588035600`), Pit and Yavin1b each activated one portable sentry target and removed the sentry. Outcast also removed an empty sentry and retained the wreck variant. Both campaigns reproduced NPC score 4, 2, 4, 5, 4 and player score 1, −1, 1, 1, 1, 0 including restore and suicide. Hazard score was −1. Paired actor references survived a save cycle. The 64-unit drag release remains source and fixture evidence only.
* On the same build each campaign transferred E-11 ammo 15, DEMP2 ammo 10 and thermal ammo 4 on damage, with one live primed thermal at speed 135. Each MP server dropped weapon 11 with count 3 and primed one planted charge. Respawn copied matching poses on server and client (Outcast 1, Academy 12). Largest player baselines used 3,084 and 3,171 of 4,096 bits respectively. Two Academy pistol hits advanced hit credit from one to two.
* At `9e21ee4a2` the linked and staged DLLs matched SHA-256 `E6AA2139B0EDECA10A027C2C7C8ACECAA440B13E08B1EC0B48ACDD1065DBB483`. Both campaigns repeated the same quantities with two scripted kills on the DEMP2 carrier and command suicide on the player. Four Academy CTF1 clients completed capture and observed server returns to q3_flag_2 on suicide without a defender bonus and q3_flag_144 on falling death after 3,008 ms. Ordinary enemy kills and Outcast CTF returns have policy fixture coverage only.
* Saber sweep, combat policy and converter material fixtures passed. Live checks used jkx_object_destruction, jkx_campaign_score, jkx_campaign_grab, jkx_campaign_drops and jkx_mp_prediction. Separate from Vulkan results, the first Pit OpenGL run faulted before sentry setup in igxe2hpgicd64.dll at offset 0x13cdd9. The dump is retained locally. The underlying fault remains unresolved.

Four death-drop outcomes stay partial pending SP carrier and loose ammo definitions, hilt data, MP timed pickup producers, Academy weapon slots and no-drop conversion. The Academy MP ObjectDie path depends on the absent turbo G2 turret spawner, articulated laser cannon, paired muzzles and damage owner. The eight checked Siege placements lack turbo flag 8. The Siege heavy melee flag has no active granting class in the checked content. The commented Wookiee entry cannot exercise it. Outcast MP ObjectDie remains inactive.

### W2 death transfer

Rechecked all four TossClientItems paths against 82770c61f. [Launch and reclaim](jkx-world-source-inventory.md#w2-launch-and-reclaim) now preserves campaign owner identity and orientation, and checks MP no-drop contents before weapon and flag handoff. Mark carriers, remaining timed powerups and unsupported equipment definitions keep death transfer partial. Verify with the W9 disarm and death fixtures.

### W6 Academy MP object retirement

The no-wreck turbo branch of codemp/game/g_turret_G2.c calls ObjectDie. The server delivers the attacker to targets and checks entity identity before removal. Neither turret exercises ExplodeDeath. See [arena turrets](jkx-world-source-inventory.md#w6-arena-turrets) for respawn and live checks.

### W8 campaign cannon contacts

The campaign ion shield returns from projectile collision before ordinary impact damage and accuracy credit. The DEMP2 exception reaches normal contact evaluation. Both MP variants have no cannon spawn dispatch. Recheck ordinary hit credit and reflected versus absorbed shots at W9. See [campaign machinery](jkx-world-source-inventory.md#w8-campaign-machinery).

### W8 acid damage

Academy SP P_WorldEffects requests one point of slime damage after drowning and liquid hazards. As in G_Damage, hazard trooper immunity preserves the sizzle check. A native solid and actor trace limits the posed mesh test. Only a contact spawns the upward effect. All eligible slime hits update the saved deadline using precipitation gravity, irrespective of exposure indoors. See [W8](jkx-world-source-inventory.md#w8-acid-exposure-and-protection) for qualification.

### Detached part motion after combat

The W8 [campaign scheduling](jkx-world-source-inventory.md#w8-campaign-limb-scheduling) and [arena motion](jkx-world-source-inventory.md#w8-arena-fragment-motion) findings supersede the earlier rigid-body description for MP. SP retains native body motion. MP uses the event's pose and launch state with client-only box sweeps. Earlier two-peer contact results establish delivery on that build only. The new flight paths need fresh W9 checks.

### W8 Outcast multiplayer fragment authority

The successful life gate in [SeverLimbMP](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::SeverLimbMP") now launches [server contact simulation](jkx-world-source-inventory.md#w8-authoritative-outcast-limb-contacts) before client presentation. Outcast uses slot and life as a common seed for the lifetime and spin draws. No native packet layout change. Academy retains client ex-physics. W9 must check attribution and absence of duplicate hits on a listen server.

### W8 Outcast fragment baseline

DetachMP retains the original surface mask on the dead player even when no loose part survives. Reattach still restores the player on respawn. Impact damage stays with the server proxy. See [scope and outstanding checks](jkx-world-source-inventory.md#w8-outcast-fragment-baseline).

### W8 Outcast fragment visibility

Raven 85f5846 cg_ents.c:510–549 requires a dead owner for a new copy. Existing viewers may keep an independent piece after the owner respawns. A new viewer must never duplicate a respawned or reused slot. See [retail gates and qualification](jkx-world-source-inventory.md#w8-outcast-fragment-visibility).

### W8 Arena hilt handoff

The first accepted multiplayer death now [hands off the mid-flight hilt](jkx-world-source-inventory.md#w8-discarded-arena-hilts) before clearing Force state. A subsequent death or spectator transition cannot release the same flight twice. Ordinary power cleanup on noclip remains independent. Check lethal interruption and slot reuse in W9.

### A4 direct-fire integration

A scoped campaign beam retains the contact joint without the location multiplier. In MP a full-charge kill enters the existing body event immediately. Ordinary postmortem hits still need the cooldown. Check one event per life and no copied corpse. See [A4 weapon evidence](jkx-weapon-source-inventory.md#a4-direct-fire-and-penetration). Live verification remains scheduled for A9.

### A6 Siege heavy melee

The explicit CFL_HEAVYMELEE grant now travels from native class conversion through selection and reset to [the server eligibility check](../../src/game/jkx/jk3mp/Siege.h "HeavyMeleeJK3MP"). Academy G_HeavyMelee affects punches, protected brush eligibility and lethal dismemberment requests. The shipped Wookiee comment grants nothing. Parser and strike fixtures exercised explicit grants and ordinary damage. A9 still needs a controlled class change and lethal contact check. See [A6](jkx-weapon-source-inventory.md#a6-melee-and-specialist-weapons).
### F6 defensive powers

Both MP damage paths halve active Rage damage before armor. After armor, Protect computes the chargeable cap and reserve shortfall. A client-sourced Rage hit also gets rank reduction and a one-health floor. Academy exempts unprotected damage. SP Academy grants Absorb reserve on an actual hostile cast, never a second time on the resulting raw damage. See [F6](jkx-force-source-inventory.md#f6-enhancements).

### Private duel boundaries

Both MP titles reject third-party player damage and non-saber damage inside the pair before knockback. DEMP electrification runs first. World damage remains eligible. Campaigns bypass the gate. See [pair authority](jkx-modes-source-inventory.md#private-duel-authority).

See [G0 arena respawn and combat settings](jkx-systems-source-inventory.md#g0-arena-respawn-and-combat-settings) for dead input delivery, duel eligibility, falls and Academy wound timing.

See [G2 campaign rebound clock](jkx-systems-source-inventory.md#g2-campaign-rebound-clock) for moving drops, gravity changes and the saved limb contact interval.

See [G0 campaign channel and mode settings](jkx-systems-source-inventory.md#g0-campaign-channel-and-mode-settings) for split requests, combat gates and unchanged arena paths.

See [G2 campaign segment sampling](jkx-systems-source-inventory.md#g2-campaign-segment-sampling) for item flight, thermal Force redirection and native trajectory consumers.

Incoming damage direction includes pending airborne gravity. The existing hit and accuracy owners remain authoritative. See [G2 impact time and remote rest](jkx-systems-source-inventory.md#g2-impact-time-and-remote-rest).

See [limb sampling](jkx-systems-source-inventory.md#g2-campaign-objects-and-observer-dependency) for gravity changes after dismemberment, rethrow and rebound.

Arena corrections reject stale local movement while retaining server attack poses. See [R2 arena command ownership](jkx-network-source-inventory.md#r2-arena-command-ownership).

## G3 paused pain gates

[End-frame cooldowns](jkx-systems-source-inventory.md#g3-pain-clocks-on-match-pause) preserve the pending damage and voice interval while Q4 suspends both arena simulations. Damage application and event serialization stay with their existing owners.

### V8 vehicle damage

[Vehicle damage](jkx-vehicle-source-inventory.md#v8-vehicle-damage) reuses the SP shield split and MP armor decisions. Arena contact supplies the ray for a native fighter mesh trace. Only a confirmed surface can accrue direct component damage. Ejection precedes protected suicide damage. Flag carriers use the existing suicide return branch.

### V9 exceptional flight

Delayed fighter destruction continues flight. Arena collision keeps damage and other-body velocity on authority. Check the terminal event and receiver at V10. See [vehicle evidence](jkx-vehicle-source-inventory.md#v9-exceptional-flight).

### V10 mounted death

Rechecked the campaign suicide decision and the arena private duel guard after [Academy pilot death](jkx-modes-source-inventory.md#v10-mounted-death). The SP spawn grace period and item drop order precede the modified branch. Academy pilot command acceptance bypasses hidden-seat damage protection only for the explicit kill request.

### D6 special FFA rules

Apply hunter protection at the existing team-damage gate unless the attack bypasses that protection. With friendly fire, an ordinary hunter killing another hunter awards the current Master. Check the separate victim, killer and beneficiary identities before the objective drops. See [mode decisions and pending live checks](jkx-modes-source-inventory.md#d6-special-ffa-rules).

## X0 item feedback

- `combat.death-drops` — Campaign TossClientItems shares launch draws and Mark I/II randomized ammunition. Disarm restrictions gate saber drops. Outcast Mark media comes from jk2-mark-media. Academy needs independent Mark pickup declarations and the equipment owner must check dropped hilt identity and color through pickup. In both arenas the current weapon, reserve, no-drop, flag return and timed powerup paths now have A1 and A7 producers. Check occupied slots and residual timers at death before OwnerDied.

## X0 pickup follow-up

- `combat.death-drops` Mark I and II retain the two random count draws and now select title-qualified ammo definitions. Academy NPCs resolve authored colors before creating hilts. The optional OpenJK saber exchange copies actual blade zero and the hilt key through the drop. Outcast retains its own lost weapon path.

TossClientItems and NPC_ParseParms distinguish saberColor2 on blade two from saber2Color on the second hilt. Test named and random blades through death and exchange with g_saberPickuppableDroppedSabers enabled, then repeat with it disabled. Refresh duelist profiles and campaign-beasts. Academy has the three pickup models and w_pkup audio, but lacks both Mark actor GLMs and their rigs. The character conversion owner needs a valid rig before an Academy-only Mark encounter can be qualified.

[Batch qualification](jkx-sourcemap-qualification.md#x0-pickup-follow-up) records executable checks separately.

### DB10 inline reconciliation

Three mappings reference `BossEffect`. The two scepter paths
(`jedi.scepter-contact.sp.inline` and `jedi.scepter-slam.sp.candidate`)
consume the Academy list. `npc.galak-dying.sp.n17b` consumes the Outcast
mech list. The native exporter shares the sound binding operation across
both lists. Each combat decision retains its own title.

`jedi.scepter-contact.sp.inline` target 5 supports [Tavion's JK3SP contact decision](jkx-jedi-source-inventory.md#review-jedi-scepter-contact). Commit `6927e9b7f` changed the body, structure and dependencies of [BossEffect](../../src/tools/q3converter/Q3BossEffects.inl "BossEffect"). Its sound stage previously decoded and wrote a private WAV for each cue and reference index. It now writes the sample path returned by [BindCampaignSound](../../src/tools/q3converter/Q3Convert.cpp "BindCampaignSound") into the sound shader. The resolver selects a retail member and publishes or reuses its title-relative wave. A failed binding still aborts the export. Commit `c679c2eab` also changed [BossMaterial](../../src/tools/q3converter/Q3BossEffects.inl "BossMaterial") to bind retail images and diagnose conflicting shaders.

[ExportBossEffects](../../src/tools/q3converter/Q3BossEffects.inl "ExportBossEffects") reads the Academy scepter list for [duelist conversion](../../src/tools/q3converter/Q3Duelists.inl) and the Outcast mech list for [Galak conversion](../../src/tools/q3converter/Q3Academy.cpp). Both banks depend on the media change. Only Academy's duelist definitions bind `fx_scepterImpact` and `fx_scepterSlam` for [ScepterDamageJK3](../../src/game/jkx/jk3sp/ai/JediSpecial.inl "jkxJedi::ScepterDamageJK3"). [InSpecialMoveJK3](../../src/game/jkx/jk3sp/ai/JediSpecial.inl "jkxJedi::InSpecialMoveJK3") still schedules the held beam and latched slam separately. The shared converter adds no Outcast or multiplayer execution of this contact rule.

Refresh target 5 with its previous descriptor retained and keep the JK3SP participant set. Check the generated sound shaders, material references and effect playback in loose and packed exports for both titles. Contact timing and hit-window parity remain partial. This source review establishes no new runtime coverage.

### L6 environment dispatch

UpdateAir supplies the title and mode to WorldEffects (90e6d6a91).
The shared calculation keeps the existing mouth and water-level inputs.
Leave the posed hit-location exclusion and Academy vehicle blast adjustment
in their existing files until their narrower paths are separately traced.

### L6 shared air and hazard execution

UpdateAir calls ApplyWorldEffects. DrowningSound retains the campaign and
arena sound channels. Server authority, air deadlines and the player
damage path remain unchanged (90e6d6a91).

### XL260 Classic previews and actor dispatch

Academy MP BrushDamageAllowed classifies kicks, creature melee and the vehicle slide together with punches for G_HeavyMelee restrictions. Vehicle projectiles use a different damage method. SiegeXL covers the classification. Check direct versus splash damage on protected objectives. The two campaign means-of-death tables remain separate work.

### XL290 Classic campaign and actor bindings

SaberDamageForTrace removes live player body candidates during the optional Academy MP saber priority phase only. The normal pass retains the existing shared damage and hit-region rules. Verify wall occlusion and opponents standing behind a guard.

### XL370 Campaign saves and arena contacts

Academy arena beast cuts pass currentOrigin to G_Dismember. The radial term is zero. Retain velocity and add ten vertical units for head and waist. DetachMP applies local censorship and rig checks. The contact fixture covers lift, invalid regions, duplicates and payload lengths. Check an obstructed release and a moving victim on two clients.

### XL380 Host controls and body queue

Both CG_BodyQueueCopy implementations drop weapons above the sidearm cutoff. Capture the bound primary before the SDK death handoff, omit thrown hilts and keep body damage independent. On visibility re-entry replay the 40-byte attachment event with the queue sequence. The snapshot layout is unchanged. Check duplicate delivery, cut limbs and late observers.

### XL402 Campaign sound and arena options

Boba_FireDecide gates a four-second ignition with right-hand effect, repeated left-hand 128-unit swept damage and 20 to 30 points. Direct Academy NPC flame hits carrying noTeam bypass the Horde AI team rejection in idActor::Damage. Other monster and projectile paths keep their guards. The converted fthrw pulse schedules 30 births at 10 ms intervals with material selection and bounce, and only MP decays spin. Check replicated contact and ignition with fresh assets. Academy omits combustfire.mp3, so sound verification still requires that sample.

### XL412 Classic passwords and world effects

Academy DeathFX selects explosions/droidexplosion1 for the Interrogator in SP and MP. Export the graph with its own sound and material dependencies. Scripted Academy SP humanoid kills now retain normal articulated figure eligibility, with removal and unsupported rigs excluded. Check single burst, sound and airborne death. Academy Mark I and II still need their missing model sources.

### XL418 Move demonstrations and effects

Academy SP NPC_stats.cpp customRGBA now passes the species name through combat and scene definitions. The NPC rolls one of 48 authored RGB entries across six palettes at spawn. Existing SP_NPC_Jedi explicit choices, twelve random profiles and player-family rerolls stay with the spawner. Check regenerated students and Academy1 scene actors across save/load. MP random tint and independent hilt colors need synchronized appearance state.

### XL425 Controls and actor effects

Academy SP and MP select DEADFLOP positioning from the sampled pose with respective face-up thresholds above 0.1 and zero. Native AF retains the current fall sample. Check newly exported modelDefs and late-join poses. Live-player broadsword simulation remains separate. SP preserves model overlay SOUNDCHAN alongside SOUND at the same sample per NPC_stats.cpp. Check trooper armor clanks and companion clips on fresh assets. The alternate BOTH_CIN_13 FIRE library still needs its cast.

### XL432 Classic notices and impact feedback

Academy MP player_die and slide impacts retain the hull on delayed falls across seat changes, credit the immediate ram pilot and resolve recent pushers on eligible world or self deaths. Crew explosion attribution includes the deadline and pauses with the match. ET_TERRAIN remains unsupported.

Release compiled and the staged DLL matched the linked module. Native UI, combat policy and effect fixtures passed. Checked both Classic controls exports, 228 bindings, eight language tables and Academy melee declarations and graphs in the staged runtime. The broader sound check still needs the separate deployable bank. Pending grouped Vulkan checks cover acknowledgement, droid deaths, melee contact, falling poses and driver changes during delayed deaths.

### XL433 Retry dialogs and contact effects

CG_General samples each cap before recentering a detached piece. Both MP clients use posed triangles and negative Y. Only moving Outcast pieces repeat after a strict 400 ms delay. Academy G_SetOrigin clears trDelta. Late Outcast observers skip initial puffs. Secondary general models remain separate.

Release DLL matched the staged module. Passed 175 retained scene checks, 163 interaction checks, native RBSP and ICARUS fixtures, combat policy, saber sweep, Raven text and BSE math. Staged both banks and checked nine contact graphs, 22 declarations and 240 weighted triangles on 15 rigs. Pending Vulkan checks include password retries and cancellation, cuts during late joins, custom hilt contacts, safe removal across orders and scripted jets.

### XL436 Classic video and character surfaces

CG_General in CODE-mp and codemp submits the model and specialized state. CG_Mover owns arbitrary secondary brush models. Following XL433 smoke and XL435 warning overlays, Academy corpse shells now use the death-time Force side and shared disintegration frame. Both arenas retain the sequenced weapon event. Academy adds a separate sequenced side event even for unarmed bodies. Verify opaque skin fade, attachment alignment and PVS return.

Release build, 198 UI model checks, 163 interaction checks and focused native fixtures passed. Pending grouped Vulkan review of menu alignment, flares, scripted skin changes, corpse fade and Siege particle playback.

### XL437 Saber setup and actor effects

Academy MP can start a separate visual rig for a dead player and a copied listen-server body. Contact, velocity and pose selection share the body helpers. Visual AF never replaces the authoritative hull, transfers collision impulses or registers contacts. Stale, hidden, respawned and removed actors drop the visual pose. Verify both solvers and remote life changes. The ownerRagging handoff still needs outgoing-life correlation across snapshots.

Release build and staged DLL match (FF014470FF66). Passed 201 retained model checks, 163 input checks, saber sweep, combat policy, native RBSP, Raven text and BSE math fixtures. Live Vulkan qualification remains pending.

### XL440 Classic list controls and actor feedback

Academy MP CG_BodyQueueCopy samples local ragdoll state at respawn. Capture the outgoing presentation before replacing the player. Require a matching spawn, life, arena, model, pose and copy time between death and transition. A skipped life or stale owner retains ordinary contact checks. No new snapshot fields. Check both snapshot orders and loss of visibility.

Release DLL D48A79471B46 matched the staged module. Passed 169 scrollbar checks, 215 retained model checks, combat policy, saber sweep, BSE math, BSP and Raven text fixtures. Live visual, sound and impaired-network checks remain pending.

### XL441 Feeder scrolling and Outcast flight

Death releases the visual ship without reselecting a weapon. See [Outcast flight](jkx-player-source-inventory.md#xl441-feeder-scrolling-and-outcast-flight).

Release DLL B2E95702DBB1 matches the staged module. Passed 177 scrollbar and 215 retained model checks, Classic arena frame checks, combat policy, saber sweep, BSE math, BSP and Raven text fixtures. Live Vulkan, network and reload checks remain pending.

### XL442 Arena settings and actor feedback

Outcast and Academy MP LaunchSaberAttack route lunge, flip and leap through listener jump feedback. Academy adds aerial and wall launch decisions. Match jumpMoveTime to the accepted command for positive snapshot recovery. StartSpecial retains campaign playback. No wire additions. Check listener preferences, loss, replays and simultaneous attack cues. Rejected prediction and unmarked delayed hops need acceptance history. The combat rules and resource accounting retain their owners.

Release DLL B5BF76CF4321 matched the staged module. Passed 177 scrollbar and 215 retained model checks, the focused Classic layout assertions, combat policy, saber sweep, BSE math, BSP, Raven text and native Academy environment curve and waterfall fixtures. The broader UI gate stops on the existing connect.rui allowlist omission before the setup checks. Live playback and impaired replay remain pending.

### CL8 Academy corpse pose

Actor and arena Corpse use the same immediate handoff predicate and pelvis sample. G_RagAnimForPositioning uses a 0.1 dead zone while CG_RagAnimForPositioning switches at zero. Keep campaign inhibition, solver input and arena replica lifetime separate.
