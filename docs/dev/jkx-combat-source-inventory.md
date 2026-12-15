# Outcast and JKX damage and death

[Gameplay inventory](jkx-parity.md#subsystems) · [SP evidence](jkx-sp-parity.md)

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

Generate the [local source and ownership tables](jkx-parity.md#reproduction) for this subsystem. Name matches require semantic review.

[Academy arsenal baseline](jkx-weapon-source-inventory.md#academy-arsenal-baseline). Concussion alternate damage, Tusken strike windows and Noghri gas ticks need independent hit and interruption checks.

Academy SetDefenseTimers uses class and evasion to compute duration before setting defense debounce, parry expiry and rethink time. Actual blade contact remains with the shared resolver.

See [mobile vehicle ownership and outstanding dependencies](jkx-vehicle-source-inventory.md#state-and-consumers).

[Academy vehicle impacts](jkx-vehicle-source-inventory.md#posed-impact-and-ramp-traversal) measure target health and primary reserve separately.

[Legacy walker arms](jkx-vehicle-source-inventory.md#legacy-walker-component-state) preserve the independent joint thresholds and native render mask across reload.

### Academy runtime ownership

The campaign branch of [player damage](../../src/game/Player.cpp) calls [SplitShieldDamage](../../src/game/jkx/weapon/JK2CombatPolicy.h "SplitShieldDamage") after Force mitigation when armor is allowed. Both campaigns use full protection above half maximum health and round 40% upward otherwise. Native actor damage groups map the supplied joint to a region. This comparison excludes vehicle armor, exceptional droids and complete per-model coverage. Death cleanup remains partial.
