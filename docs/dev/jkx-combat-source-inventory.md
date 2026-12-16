# Outcast and JKX damage and death

[Gameplay inventory](jkx-sourcemap.md#subsystems) · [SP evidence](jkx-sp-sourcemap.md)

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
