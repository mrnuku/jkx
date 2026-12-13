# Outcast and JKX damage and death

[Gameplay inventory](jkx-gameplay-inventory.md) · [SP evidence](jkx-sp-parity.md)

Source comparison against OpenJK 260c59c2. Read each row from the retail decision to the JKX owner. Runtime status is recorded separately.

| ID | Outcast SP | JKX | State and execution |
|---|---|---|---|
| D01 | [`G_Damage`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4794), [`CheckArmor`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4303) | [`idPlayer::CalcDamagePoints`](../../src/game/Player.cpp#L15195), [`SplitShieldDamage`](../../src/game/jkx/weapon/JK2CombatPolicy.h#L225), [`idPlayer::DamageAtContact`](../../src/game/Player.cpp#L15337) | Honor noArmor first. Ordinary shields above half max health absorb up to available armor. At or below half, round 40% up. One point spends one shield and still costs one health. shieldSpent and healthDamage are separate integer outputs. |
| D02 | [`G_GetHitLocation`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L1232) | [`idActor::Damage`](../../src/game/Actor.cpp#L3156), [`idActor::GetDamageForLocation`](../../src/game/Actor.cpp#L3710) | Q4 joint handles identify posed regions. Damage scaling belongs to the actor or weapon path. A joint index is not a retail surface number. |
| D03 | [`G_Dismember`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L1780) | [`jkxSeveredLimb::RecordLocationDamage`](../../src/game/jkx/entity/SeveredLimb.cpp#L192), [`jkxSeveredLimb::Capture`](../../src/game/jkx/entity/SeveredLimb.cpp#L211), [`jkxSeveredLimb::Detach`](../../src/game/jkx/entity/SeveredLimb.cpp#L253) | Accumulate by hit location, retain the pose before detachment and hand motion to Q4 physics. World impact and travel are distinct from joint-local transforms. |
| D04 | [`player_die`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L3335) | [`idPlayer::Killed`](../../src/game/Player.cpp#L14950), [`jkxNPC::Killed`](../../src/game/jkx/ai/NPC.cpp#L136) | Death splits into controlled player and NPC callbacks. Check the attacker, damage and location before cleanup. Corpses remain separate physics targets. |

## Limits and verification

The ordinary shield policy is covered by JK2CombatPolicyTest. The player AT-ST override in CheckArmor requires a playable walker. Galak has a separate shield path and cannot establish the walker rule. Pose and dismemberment still require actor-specific observation.

Shield feedback follows absorption. A positive armorSave in a JK2 world selects the supplied world contact, a direct projectile origin, a valid world joint or the native bounds fallback in that order. ShieldContactPoint returns world units. AddShieldHit stores the result relative to a render joint for 500 ms. Neither operation changes health or armor. This separation is source-reviewed only.

## Additional responsibility checks

These are source comparisons. An entry naming a native service identifies where execution occurs. It does not qualify every caller or asset.

| ID | Outcast | JKX or SDK | Decision and limits |
|---|---|---|---|
| DX01 | [`G_Damage`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4794) | [`idDeclModelDef::LoadAnimationLibrary`](../../src/game/anim/Anim_Blend.cpp#L3065), [`SaberDamageForTrace`](../../src/game/jkx/weapon/SaberMoveController.cpp#L862) | Independent prerequisites. A valid pose requires name-indexed animations. Body intervals require named mesh surfaces. In the new MD5 parse staging structure the lexer consumed name but never retained it. The renderer returned null and the saber body scan discarded the triangles. Preserve the metadata in both ordinary and refined mesh construction. Cache parser key 0x00020004 invalidates prior unnamed output without changing the serialized layout. |

## Academy comparison

Outcast [`CheckArmor`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4303) and Academy [`CheckArmor`](../../references/OpenJK/code/game/g_combat.cpp#L4832). Specialized. Academy adds a damage type argument and vehicle and assassin droid branches before ordinary absorption. Source review only.

### Ordinary shield damage · 2026-12-12

Both SP CheckArmor implementations use full protection over half maximum health and round 40% up below it. The single-point hit still spends a shield point and passes damage. Shared jkx::SplitShieldDamage retains the existing arithmetic and native fixtures. Compare [Outcast](../../references/OpenJK/codeJK2/game/g_combat.cpp) with [Academy](../../references/OpenJK/code/game/g_combat.cpp). Academy mod-specific exceptions and NPC shield behavior are outside that common branch.

<!-- variants -->
## Decision ownership

See [ownership rules and totals](jkx-parity.md#decision-ownership). Follow each responsibility to its source and evidence. A dash indicates exclusion.

| Responsibility | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---|---|---|---|
| [combat.death](jkx-parity.md#combatdeath) | Q4+JKX | Unresolved | Unresolved | Unresolved |
| [combat.detach](jkx-parity.md#combatdetach) | JKX | Unresolved | Unresolved | Unresolved |
| [combat.hit-region](jkx-parity.md#combathit-region) | Q4 | Unresolved | Unresolved | Unresolved |
| [combat.momentum](jkx-parity.md#combatmomentum) | Unresolved | Unresolved | Unresolved | Unresolved |
| [combat.pain](jkx-parity.md#combatpain) | Unresolved | Unresolved | Unresolved | Unresolved |
| [combat.shields](jkx-parity.md#combatshields) | JKX | Unresolved | Unresolved | Unresolved |

### Mixed decisions

- `combat.death` JK2SP · intentional — Q4 dispatches death. JKX clears remote control and records Jedi opponent deaths.

### Academy ownership planning

Unlisted applicable plans remain undecided. Forecasts add no coverage.

## Four-way source candidates

Exact leaf names from citations, entry points and four-way matches. Body compares retail tokens across populated columns only. The JKX column includes resident SDK definitions. A dash means no same-name hit. Read the ownership findings above for split functions. All candidates remain unresolved unless reviewed explicitly. See [mode findings](jkx-mp-parity.md).

| Function | JK2SP | JK2MP | JK3SP | JK3MP | JKX / SDK | Body |
|---|---|---|---|---|---|---|
| `AddScore` | [g_combat.cpp L97](../../references/OpenJK/codeJK2/game/g_combat.cpp#L97) | [g_combat.c L540](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L540) | [g_combat.cpp L111](../../references/OpenJK/code/game/g_combat.cpp#L111) | [g_combat.c L456](../../references/OpenJK/codemp/game/g_combat.c#L456) | - | different tokens |
| `CanDamage` | [g_combat.cpp L5408](../../references/OpenJK/codeJK2/game/g_combat.cpp#L5408) | [g_combat.c L2646](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L2646) | [g_combat.cpp L6780](../../references/OpenJK/code/game/g_combat.cpp#L6780) | [g_combat.c L5558](../../references/OpenJK/codemp/game/g_combat.c#L5558) | [Entity.cpp L4363](../../src/game/Entity.cpp#L4363), [Player.cpp L22548](../../src/game/Player.cpp#L22548) | different tokens |
| `CheckArmor` | [g_combat.cpp L4303](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4303) | [g_combat.c L1633](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L1633) | [g_combat.cpp L4832](../../references/OpenJK/code/game/g_combat.cpp#L4832) | [g_combat.c L2926](../../references/OpenJK/codemp/game/g_combat.c#L2926) | - | different tokens |
| `ExplodeDeath` | [g_combat.cpp L290](../../references/OpenJK/codeJK2/game/g_combat.cpp#L290), [g_combat.cpp L335](../../references/OpenJK/codeJK2/game/g_combat.cpp#L335) | [g_combat.c L474](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L474) | [g_combat.cpp L344](../../references/OpenJK/code/game/g_combat.cpp#L344), [g_combat.cpp L389](../../references/OpenJK/code/game/g_combat.cpp#L389) | [g_combat.c L388](../../references/OpenJK/codemp/game/g_combat.c#L388) | - | ambiguous |
| `G_ApplyKnockback` | [g_combat.cpp L4517](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4517) | [g_combat.c L1682](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L1682) | [g_combat.cpp L5154](../../references/OpenJK/code/game/g_combat.cpp#L5154) | [g_combat.c L2981](../../references/OpenJK/codemp/game/g_combat.c#L2981) | - | different tokens |
| `G_Damage` | [g_combat.cpp L4794](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4794) | [g_combat.c L2172](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L2172) | [g_combat.cpp L5487](../../references/OpenJK/code/game/g_combat.cpp#L5487) | [g_combat.c L4425](../../references/OpenJK/codemp/game/g_combat.c#L4425) | - | different tokens |
| `G_Dismember` | [g_combat.cpp L1780](../../references/OpenJK/codeJK2/game/g_combat.cpp#L1780) | [g_combat.c L1897](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L1897) | [g_combat.cpp L1966](../../references/OpenJK/code/game/g_combat.cpp#L1966) | [g_combat.c L3341](../../references/OpenJK/codemp/game/g_combat.c#L3341) | - | different tokens |
| `G_GetHitLocation` | [g_combat.cpp L1232](../../references/OpenJK/codeJK2/game/g_combat.cpp#L1232) | [g_combat.c L151](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L151) | [g_combat.cpp L1319](../../references/OpenJK/code/game/g_combat.cpp#L1319) | [g_combat.c L65](../../references/OpenJK/codemp/game/g_combat.c#L65) | - | different tokens |
| `G_PickDeathAnim` | [g_combat.cpp L2836](../../references/OpenJK/codeJK2/game/g_combat.cpp#L2836) | [g_combat.c L893](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L893) | [g_combat.cpp L3072](../../references/OpenJK/code/game/g_combat.cpp#L3072) | [g_combat.c L1388](../../references/OpenJK/codemp/game/g_combat.c#L1388) | - | different tokens |
| `G_RadiusDamage` | [g_combat.cpp L5463](../../references/OpenJK/codeJK2/game/g_combat.cpp#L5463) | [g_combat.c L2701](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L2701) | [g_combat.cpp L6850](../../references/OpenJK/code/game/g_combat.cpp#L6850) | [g_combat.c L5613](../../references/OpenJK/codemp/game/g_combat.c#L5613) | - | different tokens |
| `LimbThink` | [g_combat.cpp L1520](../../references/OpenJK/codeJK2/game/g_combat.cpp#L1520) | [g_combat.c L1777](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L1777) | [g_combat.cpp L1607](../../references/OpenJK/code/game/g_combat.cpp#L1607) | [g_combat.c L3298](../../references/OpenJK/codemp/game/g_combat.c#L3298) | - | different tokens |
| `ObjectDie` | [g_combat.cpp L273](../../references/OpenJK/codeJK2/game/g_combat.cpp#L273) | [g_combat.c L13](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L13) | [g_combat.cpp L328](../../references/OpenJK/code/game/g_combat.cpp#L328) | [g_combat.c L41](../../references/OpenJK/codemp/game/g_combat.c#L41) | - | different tokens |
| `OnSameTeam` | [g_combat.cpp L381](../../references/OpenJK/codeJK2/game/g_combat.cpp#L381) | [g_team.c L186](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_team.c#L186) | [g_combat.cpp L435](../../references/OpenJK/code/game/g_combat.cpp#L435) | [g_team.c L206](../../references/OpenJK/codemp/game/g_team.c#L206) | - | different tokens |
| `TossClientItems` | [g_combat.cpp L114](../../references/OpenJK/codeJK2/game/g_combat.cpp#L114) | [g_combat.c L637](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L637) | [g_combat.cpp L128](../../references/OpenJK/code/game/g_combat.cpp#L128) | [g_combat.c L587](../../references/OpenJK/codemp/game/g_combat.c#L587) | - | different tokens |
| `player_die` | [g_combat.cpp L3335](../../references/OpenJK/codeJK2/game/g_combat.cpp#L3335) | [g_combat.c L1233](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L1233) | [g_combat.cpp L3610](../../references/OpenJK/code/game/g_combat.cpp#L3610) | [g_combat.c L2092](../../references/OpenJK/codemp/game/g_combat.c#L2092) | - | different tokens |
