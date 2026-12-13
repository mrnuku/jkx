# JKX gameplay parity

Review baseline `9e5ea47e0`. JK2SP `260c59c2` · JK2MP `85f5846` · JK3SP `260c59c2` · JK3MP `260c59c2`

[60% review criteria](roadmap/jkx.md#phase-3--60-architecture-review) · [Source inventory](jkx-gameplay-inventory.md) · [Outcast MP review](jkx-jk2mp-crosswalk.md) · [Campaign evidence](jkx-sp-parity.md) · [Multiplayer evidence](jkx-mp-parity.md)

## Milestone

Pending means the responsibility register is incomplete. Only reviewed scope unlocks implementation percentages. Each variant must reach 60% independently and pass the roadmap's gameplay and system gates.

| Variant | Cited | Cross-linked¹ | Reviewed / eligible | Assigned | Unassigned | Implementation | Verified / implemented | Verified / scope | Change | 60% score |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| JK2SP | 1,606 | 497 | 223 / 3,487 | 233 | 3,254 | Pending | Pending | Pending | — | Pending |
| JK2MP | 675 | 175 | 198 / 3,382 | 114 | 3,268 | Pending | Pending | Pending | — | Pending |
| JK3SP | 1,584 | — | 19 / 4,649 | 236 | 4,413 | Pending | Pending | Pending | — | Pending |
| JK3MP | 1,398 | — | 4 / 6,005 | 236 | 5,769 | Pending | Pending | Pending | — | Pending |

¹ Cross-linked counts distinct Outcast definitions listed with JKX functions in numbered SP rows or MP decision, partial and native mappings. This includes adjacent responsibilities and partial ports. Each definition counts once even when several reports cite it. Academy lacks this structured pairing import. Cited includes name candidates. Assigned counts distinct source definitions attached to registered responsibilities, including unresolved candidates. Reviewed counts semantic dispositions imported from the JK2MP crosswalk plus explicit definition reviews, counted once. Other prose findings await indexing. An unassigned definition may already have working code.

Excluded parser captures named `if` in column order: 0, 3, 1, 9. Inactive definitions: 0, 2, 0, 0.

## Subsystems

Each cell shows raw citations · reviewed / eligible definitions by primary source file · implemented / registered outcome weight by responsibility. A dash means no budget registered. Partial, missing, blocked and open outcomes earn no implementation credit. A narrow pilot can cover its entire budget while most of a subsystem remains unreviewed.

| Subsystem | Responsibilities | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---:|---:|---:|---:|---:|
| [Player](jkx-player-source-inventory.md) | [11](#player-evidence) | 161 · 21/243 · 7.33/14 | 82 · 40/203 · 9/15 | 155 · 1/387 · 0/15 | 90 · 0/367 · 0/15 |
| [Combat](jkx-combat-source-inventory.md) | [3](#combat-evidence) | 25 · 3/42 · 4/4 | 14 · 0/28 · 0/4 | 25 · 0/46 · 0/4 | 17 · 0/43 · 0/4 |
| [World](jkx-world-source-inventory.md) | [13](#world-evidence) | 136 · 16/291 · 14.33/21 | 124 · 0/160 · 0/13 | 151 · 3/385 · 4.5/24 | 131 · 0/316 · 0/15 |
| [Presentation](jkx-presentation-source-inventory.md) | [9](#presentation-evidence) | 271 · 13/817 · 9/11 | 232 · 25/687 · 3/11 | 271 · 4/896 · 2/11 | 234 · 0/875 · 0/11 |
| [Systems](jkx-systems-source-inventory.md) | [4](#systems-evidence) | 81 · 6/214 · 4.5/7 | 49 · 0/1060 · 0/3 | 117 · 1/776 · 1.5/7 | 62 · 0/1288 · 0/4 |
| [Npc](jkx-npc-source-inventory.md) | [33](#npc-evidence) | 612 · 60/713 · 38.5/43 | 0 · N/A · 0/1 | 539 · 4/908 · 2/40 | 609 · 0/726 · 0/43 |
| [Jedi](jkx-jedi-source-inventory.md) | [33](#jedi-evidence) | 56 · 35/56 · 36/36 | 0 · N/A · 0/1 | 52 · 0/84 · 0/36 | 0 · N/A · 0/36 |
| [Saber](jkx-saber-source-inventory.md) | [35](#saber-evidence) | 65 · 21/65 · 29.5/41 | 23 · 36/46 · 23.5/50 | 83 · 0/307 · 1/43 | 48 · 1/326 · 0/52 |
| [Weapon](jkx-weapon-source-inventory.md) | [22](#weapon-evidence) | 94 · 24/174 · 27/33 | 76 · 45/120 · 18/39 | 90 · 0/194 · 0/33 | 77 · 0/164 · 0/39 |
| [Force](jkx-force-source-inventory.md) | [13](#force-evidence) | 0 · N/A · 5.67/12 | 22 · 39/62 · 7/19 | 0 · N/A · 0/17 | 21 · 0/67 · 0/19 |
| [Mission](jkx-mission-source-inventory.md) | [25](#mission-evidence) | 66 · 23/800 · 31.33/40 | 0 · N/A · 0/2 | 61 · 6/581 · 9/40 | 56 · 0/767 · 0/33 |
| [Network](jkx-network-source-inventory.md) | [2](#network-evidence) | 34 · 0/67 · — | 28 · 7/71 · 1/3 | 35 · 0/80 · — | 28 · 2/112 · 0/6 |
| [Modes](jkx-modes-source-inventory.md) | [1](#modes-evidence) | 5 · 1/5 · — | 6 · 0/41 · 0/2 | 5 · 0/5 · — | 6 · 0/40 · 0/2 |
| [Bots](jkx-bots-source-inventory.md) | [6](#bots-evidence) | 0 · N/A · — | 19 · 6/904 · 7/11 | 0 · N/A · — | 19 · 1/914 · 0/11 |

Vehicles, customization and loadouts require explicit scope review before approval.

## Registered outcome weight

Recorded evidence comes from earlier reports. Only a passing run for the review baseline counts as verified. Fixture links identify available checks.

| Variant | Budget | Implemented | Partial | Missing | Blocked | Open | Recorded | Verified | Failed | Stale |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 262 | 207.17 | 17.5 | 0 | 1.5 | 35.83 | 42 | 0 | 0 | 0 |
| JK2MP | 174 | 68.5 | 18.5 | 14 | 0 | 73 | 43.5 | 0 | 0 | 0 |
| JK3SP | 270 | 20 | 2 | 2 | 1 | 245 | 16 | 0 | 0 | 0 |
| JK3MP | 290 | 0 | 0 | 12 | 0 | 278 | 0 | 0 | 0 | 0 |

## Responsibility evidence

210 responsibilities across 14 subsystems. Recorded revisions identify the report containing the observation. Open entries require comparison even if the variants share a function name.

### Bots evidence

[Back to subsystems](#subsystems) · 6 registered

#### bots.frame

command — Provide bot commands to the server · cadence — Match the Raven AI tick schedule

- [JK2SP](jkx-bots-source-inventory.md) · N/A. This check concerns multiplayer session rules only.
- [JK2MP](jkx-bots-source-inventory.md#outcast-mp-bot-dispatch) · native · [`BotAIStartFrame`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L6935) → [`rvBotManager::Think`](../../src/game/bots/Bot.cpp#L12841). command implemented, cadence partial. The native manager fills usercmd slots on its own schedule.
- [JK3SP](jkx-bots-source-inventory.md) · N/A. This check concerns multiplayer session rules only.
- [JK3MP](jkx-bots-source-inventory.md) · unresolved · [`BotAIStartFrame`](../../references/OpenJK/codemp/game/ai_main.c#L7526) → unassigned. command open, cadence open. Review the retail caller and variant-specific rules before assigning credit.

#### bots.idle

goal — Select the reachable weighted idle destination · items — Honor possession and camper eligibility

- [JK2SP](jkx-bots-source-inventory.md#outcast-mp-bot-dispatch) · N/A. SP companions use NPC decisions, outside MP bot idle selection.
- [JK2MP](jkx-bots-source-inventory.md#first-jk2mp-idle-destination-implementation) · specialized · [`GetBestIdleGoal`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3403) → [`GetBestIdleGoal`](../../src/game/jkx/jk2mp/BotRoute.cpp#L60). goal implemented, items missing. FFA Raven selected index 87 four times. Item possession and camper checks remain open. [goal recorded · 2553c3136](jkx-mp-parity.md#imperial-labs-bot-qualification-2026-12-13)
- [JK3SP](jkx-bots-source-inventory.md#outcast-mp-bot-dispatch) · N/A. SP companions use NPC decisions, outside MP bot idle selection.
- [JK3MP](jkx-bots-source-inventory.md#four-way-source-candidates) · unresolved · [`GetBestIdleGoal`](../../references/OpenJK/codemp/game/ai_main.c#L3607) → unassigned. goal missing, items missing. The Outcast route policy is disabled for Academy. Compare callers before sharing it.

#### bots.join

fill — Fill server slots with bots · roster — Choose the retail roster

- [JK2SP](jkx-bots-source-inventory.md) · N/A. This check concerns multiplayer session rules only.
- [JK2MP](jkx-bots-source-inventory.md#outcast-mp-bot-dispatch) · native · [`G_CheckMinimumPlayers`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L532) → [`rvBotManager::CheckMinPlayers`](../../src/game/bots/Bot.cpp#L12349). fill implemented, roster missing. The server uses the Q4 population manager. Raven roster selection is missing.
- [JK3SP](jkx-bots-source-inventory.md) · N/A. This check concerns multiplayer session rules only.
- [JK3MP](jkx-bots-source-inventory.md) · unresolved · [`G_CheckMinimumPlayers`](../../references/OpenJK/codemp/game/g_bot.c#L607) → unassigned. fill open, roster open. Review the retail caller and variant-specific rules before assigning credit.

#### bots.nearest

range — Check waypoint range and hull visibility · pvs — Filter through the retail PVS test

- [JK2SP](jkx-bots-source-inventory.md) · N/A. This check concerns multiplayer session rules only.
- [JK2MP](jkx-bots-source-inventory.md#outcast-mp-bot-dispatch) · specialized · [`GetNearestVisibleWP`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1045) → [`GetNearestVisibleWP`](../../src/game/jkx/jk2mp/BotRoute.cpp#L29). range implemented, pvs missing. The 800-unit search uses native hull traces. The separate PVS filter is missing.
- [JK3SP](jkx-bots-source-inventory.md) · N/A. This check concerns multiplayer session rules only.
- [JK3MP](jkx-bots-source-inventory.md) · unresolved · [`GetNearestVisibleWP`](../../references/OpenJK/codemp/game/ai_main.c#L1135) → unassigned. range open, pvs open. Review the retail caller and variant-specific rules before assigning credit.

#### bots.route-load

trail — Load ordered waypoint data into the server · links — Preserve authored shortcut links during import

- [JK2SP](jkx-bots-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK2MP](jkx-bots-source-inventory.md#editable-bot-trail) · specialized · [`LoadPathData`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1638) → [`jkxBotRoute::LoadPathData`](../../src/game/jkx/jk2mp/BotRoute.cpp#L98). trail implemented, links implemented. Native conversion retained 282 shortcut links. The server read 214 editable points. No shortcut selection credit. [Fixture](../../tools/tests/native/Q3RavenTextTest.cpp) [trail recorded · 2553c3136](jkx-mp-parity.md#imperial-labs-bot-qualification-2026-12-13)
- [JK3SP](jkx-bots-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK3MP](jkx-bots-source-inventory.md#outcast-mp-bot-dispatch) · specialized · [`LoadPathData`](../../references/OpenJK/codemp/game/ai_wpnav.c#L2019) → unassigned. trail missing, links missing. Academy has a separate LoadPathData entry. The current gameplay trail reader is gated to Outcast MP.

#### bots.trail

length — Sum ordered trail distances with direction flags

- [JK2SP](jkx-bots-source-inventory.md) · N/A. This check concerns multiplayer session rules only.
- [JK2MP](jkx-bots-source-inventory.md#outcast-mp-bot-dispatch) · specialized · [`TotalTrailDistance`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1115) → [`TotalTrailDistance`](../../src/game/jkx/jk2mp/BotRoute.cpp#L48). length implemented. This computes the route cost. Actual steering stays with Q4.
- [JK3SP](jkx-bots-source-inventory.md) · N/A. This check concerns multiplayer session rules only.
- [JK3MP](jkx-bots-source-inventory.md) · unresolved · [`TotalTrailDistance`](../../references/OpenJK/codemp/game/ai_main.c#L1224) → unassigned. length open. Review the retail caller and variant-specific rules before assigning credit.

### Combat evidence

[Back to subsystems](#subsystems) · 3 registered

#### combat.detach

pose — Capture the limb before detachment · flight — Hand the detached limb to native physics

- [JK2SP](jkx-combat-source-inventory.md) · native · [`G_Dismember`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L1780) → [`jkxSeveredLimb::Capture`](../../src/game/jkx/entity/SeveredLimb.cpp#L211). pose implemented, flight implemented. D03 separates location accumulation, pose capture and detachment.
- [JK2MP](jkx-combat-source-inventory.md) · unresolved · [`G_Dismember`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L1897) → unassigned. pose open, flight open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-combat-source-inventory.md) · unresolved · [`G_Dismember`](../../references/OpenJK/code/game/g_combat.cpp#L1966) → unassigned. pose open, flight open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-combat-source-inventory.md) · unresolved · [`G_Dismember`](../../references/OpenJK/codemp/game/g_combat.c#L3341) → unassigned. pose open, flight open. Review the retail caller and variant-specific rules before assigning credit.

#### combat.hit-region

region — Select a damage region on the posed actor

- [JK2SP](jkx-combat-source-inventory.md) · native · [`G_GetHitLocation`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L1232) → [`idActor::GetDamageForLocation`](../../src/game/Actor.cpp#L3710). region implemented. D02 uses Q4 joint handles. Weapon multipliers are separate.
- [JK2MP](jkx-combat-source-inventory.md) · unresolved · [`G_GetHitLocation`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L151) → unassigned. region open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-combat-source-inventory.md) · unresolved · [`G_GetHitLocation`](../../references/OpenJK/code/game/g_combat.cpp#L1319) → unassigned. region open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-combat-source-inventory.md) · unresolved · [`G_GetHitLocation`](../../references/OpenJK/codemp/game/g_combat.c#L65) → unassigned. region open. Review the retail caller and variant-specific rules before assigning credit.

#### combat.shields

split — Split incoming damage between ordinary shields and health

- [JK2SP](jkx-combat-source-inventory.md) · specialized · [`CheckArmor`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4303) → [`SplitShieldDamage`](../../src/game/jkx/weapon/JK2CombatPolicy.h#L225). split implemented. D01 distinguishes armor above half health, rounded absorption at or below half and the one-point exception.
- [JK2MP](jkx-combat-source-inventory.md) · unresolved · [`CheckArmor`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L1633) → unassigned. split open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-combat-source-inventory.md) · unresolved · [`CheckArmor`](../../references/OpenJK/code/game/g_combat.cpp#L4832) → unassigned. split open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-combat-source-inventory.md) · unresolved · [`CheckArmor`](../../references/OpenJK/codemp/game/g_combat.c#L2926) → unassigned. split open. Review the retail caller and variant-specific rules before assigning credit.

### Force evidence

[Back to subsystems](#subsystems) · 13 registered

#### force.absorb

activate — Activate Absorb against an incoming power

- [JK2SP](jkx-force-source-inventory.md) · N/A. Outcast SP has no ForceAbsorb action in its retail Force repertoire.
- [JK2MP](jkx-jk2mp-crosswalk.md#gameplay-implications) · specialized · [`ForceAbsorb`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1375) → unassigned. activate missing. Absorb cannot counter Grip or Lightning.
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`ForceAbsorb`](../../references/OpenJK/code/game/wp_saber.cpp#L12144) → unassigned. activate open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`ForceAbsorb`](../../references/OpenJK/codemp/game/w_force.c#L1545) → unassigned. activate open. Review the retail caller and variant-specific rules before assigning credit.

#### force.drain

activate — Activate Drain and transfer victim resources

- [JK2SP](jkx-force-source-inventory.md) · N/A. Outcast SP has no ForceDrain action in its retail Force repertoire.
- [JK2MP](jkx-jk2mp-crosswalk.md#gameplay-implications) · specialized · [`ForceDrain`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1679) → unassigned. activate missing. Activation and the victim transfer path remain missing.
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`ForceDrain`](../../references/OpenJK/code/game/wp_saber.cpp#L11555) → unassigned. activate open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`ForceDrain`](../../references/OpenJK/codemp/game/w_force.c#L1876) → unassigned. activate open. Review the retail caller and variant-specific rules before assigning credit.

#### force.grip

hold — Acquire and sustain a Grip target · resist — Handle all counters and team exceptions

- [JK2SP](jkx-force-source-inventory.md) · specialized · [`ForceGrip`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6894) → [`idPlayer::UpdateJK2ForceGrip`](../../src/game/jkx/gamesys/PlayerForce.inl#L180). hold implemented, resist partial. F10 and F11 separate the caster clock and held victim reference.
- [JK2MP](jkx-force-source-inventory.md) · specialized · [`ForceGrip`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1221) → [`jkxMultiplayerPlayer::ForceGrip`](../../src/game/jkx/mp/Player.cpp#L2083). hold implemented, resist partial. Three impaired runs exercised rank-dependent lift, squeeze and release. Absorb and team interactions remain missing. [hold recorded · 2553c3136](jkx-mp-parity.md#grip-and-push-escape)
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`ForceGrip`](../../references/OpenJK/code/game/wp_saber.cpp#L10516) → unassigned. hold open, resist open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`ForceGrip`](../../references/OpenJK/codemp/game/w_force.c#L1374) → unassigned. hold open, resist open. Review the retail caller and variant-specific rules before assigning credit.

#### force.heal

restore — Restore health using the selected rank · limits — Apply activation and interruption restrictions

- [JK2SP](jkx-force-source-inventory.md) · specialized · [`ForceHeal`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6583) → [`idPlayer::ForceHeal`](../../src/game/jkx/gamesys/PlayerForce.inl#L99). restore implemented, limits partial. F05 starts a healing budget and spends it in ticks. Rank one meditates.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`ForceHeal`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L936) → [`ForceHeal`](../../src/game/jkx/jk2mp/ForcePowers.h#L32). restore implemented, limits open. The paired clients recovered 10, 25 and 50 health. Global power usability is separate. [restore recorded · 2553c3136](jkx-mp-parity.md#ranked-heal-and-speed-recovery)
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`ForceHeal`](../../references/OpenJK/code/game/wp_saber.cpp#L10196) → unassigned. restore open, limits open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`ForceHeal`](../../references/OpenJK/codemp/game/w_force.c#L1087) → unassigned. restore open, limits open. Review the retail caller and variant-specific rules before assigning credit.

#### force.lightning

fan — Hit multiple eligible targets at rank three · defense — Resolve all defensive powers

- [JK2SP](jkx-force-source-inventory.md) · specialized · [`ForceLightning`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7112) → [`idPlayer::UpdateJK2ForceLightning`](../../src/game/jkx/gamesys/PlayerForce.inl#L377). fan implemented, defense partial. Two receivers took four damage per sampled tick. F12 shares the wide query between player and Jedi. [fan recorded · 20583a745](jkx-sp-parity.md#rank-three-force-lightning-cone-and-damage)
- [JK2MP](jkx-force-source-inventory.md) · specialized · [`ForceLightning`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1458) → [`jkxMultiplayerPlayer::ForceShootLightning`](../../src/game/jkx/mp/Player.cpp#L2255). fan implemented, defense partial. Three clients observed one cast against two recipients. Absorb remains missing. [fan recorded · 2553c3136](jkx-mp-parity.md#rank-three-lightning-against-two-live-targets)
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`ForceLightning`](../../references/OpenJK/code/game/wp_saber.cpp#L10910) → unassigned. fan open, defense open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`ForceLightning`](../../references/OpenJK/codemp/game/w_force.c#L1628) → unassigned. fan open, defense open. Review the retail caller and variant-specific rules before assigning credit.

#### force.protect

activate — Reduce incoming damage through Force Protect

- [JK2SP](jkx-force-source-inventory.md) · N/A. Outcast SP has no ForceProtect action in its retail Force repertoire.
- [JK2MP](jkx-jk2mp-crosswalk.md#gameplay-implications) · specialized · [`ForceProtect`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1339) → unassigned. activate missing. No Protect activation or incoming damage reduction.
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`ForceProtect`](../../references/OpenJK/code/game/wp_saber.cpp#L12068) → unassigned. activate open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`ForceProtect`](../../references/OpenJK/codemp/game/w_force.c#L1509) → unassigned. activate open. Review the retail caller and variant-specific rules before assigning credit.

#### force.rage

activate — Enter the Rage boost and recovery cycle

- [JK2SP](jkx-force-source-inventory.md) · N/A. Outcast SP has no ForceRage action in its retail Force repertoire.
- [JK2MP](jkx-jk2mp-crosswalk.md#gameplay-implications) · specialized · [`ForceRage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1411) → unassigned. activate missing. Boost and recovery remain missing.
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`ForceRage`](../../references/OpenJK/code/game/wp_saber.cpp#L12225) → unassigned. activate open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`ForceRage`](../../references/OpenJK/codemp/game/w_force.c#L1581) → unassigned. activate open. Review the retail caller and variant-specific rules before assigning credit.

#### force.seeing

activate — Activate Seeing to counter Mind Trick

- [JK2SP](jkx-force-source-inventory.md) · N/A. Outcast SP has no ForceSeeing action in its retail Force repertoire.
- [JK2MP](jkx-jk2mp-crosswalk.md#gameplay-implications) · specialized · [`ForceSeeing`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1312) → unassigned. activate missing. Trick concealment lacks the Seeing counter.
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`ForceSeeing`](../../references/OpenJK/code/game/wp_saber.cpp#L12042) → unassigned. activate open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`ForceSeeing`](../../references/OpenJK/codemp/game/w_force.c#L1482) → unassigned. activate open. Review the retail caller and variant-specific rules before assigning credit.

#### force.speed

duration — Set the Speed deadline · cancel — Enforce early cancellation timing · expiry — Restore normal movement at expiry

- [JK2SP](jkx-force-source-inventory.md) · specialized · [`ForceSpeed`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6557) → [`idPlayer::ForceSpeed`](../../src/game/jkx/gamesys/PlayerForce.inl#L120). duration implemented, cancel open, expiry open. F06 separates the deadline from movement rate and time scaling.
- [JK2MP](jkx-mp-parity.md#ranked-heal-and-speed-recovery) · specialized · [`ForceSpeed`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1283) → [`ForceSpeed`](../../src/game/jkx/jk2mp/ForcePowers.h#L48). duration implemented, cancel implemented, expiry implemented. All ranks cleared the deadline before regeneration resumed. Walking displacement fell from 3.1 to 2.6 units per tick. Sustained running acceleration remains open. [duration recorded, cancel recorded · 2553c3136](jkx-mp-parity.md#ranked-heal-and-speed-recovery) [expiry recorded · 2553c3136](jkx-mp-parity.md#natural-speed-expiry-and-flight-regeneration)
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`ForceSpeed`](../../references/OpenJK/code/game/wp_saber.cpp#L10049) → unassigned. duration open, cancel open, expiry open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`ForceSpeed`](../../references/OpenJK/codemp/game/w_force.c#L1447) → unassigned. duration open, cancel open, expiry open. Review the retail caller and variant-specific rules before assigning credit.

#### force.team-energy

activate — Replenish teammates’ Force energy

- [JK2SP](jkx-force-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK2MP](jkx-jk2mp-crosswalk.md#gameplay-implications) · specialized · [`ForceTeamForceReplenish`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1127) → unassigned. activate missing. No multiplayer team energy transfer.
- [JK3SP](jkx-force-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`ForceTeamForceReplenish`](../../references/OpenJK/codemp/game/w_force.c#L1275) → unassigned. activate open. Review the retail caller and variant-specific rules before assigning credit.

#### force.team-heal

activate — Restore nearby teammates’ health

- [JK2SP](jkx-force-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK2MP](jkx-jk2mp-crosswalk.md#gameplay-implications) · specialized · [`ForceTeamHeal`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1027) → unassigned. activate missing. No multiplayer team healing action.
- [JK3SP](jkx-force-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`ForceTeamHeal`](../../references/OpenJK/codemp/game/w_force.c#L1170) → unassigned. activate open. Review the retail caller and variant-specific rules before assigning credit.

#### force.throw

impulse — Apply Push or Pull to an eligible target · loose — Transfer loose world objects · counters — Handle every resistance case

- [JK2SP](jkx-force-source-inventory.md) · specialized · [`ForceThrow`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5605) → [`ApplyJK2ForceThrow`](../../src/game/Player.cpp#L148). impulse implemented, loose implemented, counters partial. F07 and F08 split caster intent, target resistance and native impulse.
- [JK2MP](jkx-force-source-inventory.md) · specialized · [`ForceThrow`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2531) → [`jkxMultiplayerPlayer::ForceThrow`](../../src/game/jkx/mp/Player.cpp#L1796). impulse implemented, loose partial, counters partial. An impaired two-client Pull disarmed the E-11 carrier. The server granted the pickup. Other world objects and counters remain partial. [impulse recorded · 2553c3136](jkx-mp-parity.md#force-pull-and-server-owned-pickups)
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`ForceThrow`](../../references/OpenJK/code/game/wp_saber.cpp#L8945) → unassigned. impulse open, loose open, counters open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`ForceThrow`](../../references/OpenJK/codemp/game/w_force.c#L2914) → unassigned. impulse open, loose open, counters open. Review the retail caller and variant-specific rules before assigning credit.

#### force.trick

rank — Choose the effect by rank · cancel — Restore the affected player on cancellation · counters — Respect immunity and team rules

- [JK2SP](jkx-force-source-inventory.md) · specialized · [`ForceTelepathy`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6710) → [`idPlayer::ForceTelepathy`](../../src/game/jkx/gamesys/PlayerForce.inl#L280). rank implemented, cancel open, counters partial. F09 distinguishes confusion, charm and distraction. Jedi resistance is separate.
- [JK2MP](jkx-force-source-inventory.md) · specialized · [`ForceTelepathy`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2223) → [`jkxMultiplayerPlayer::ForceTelepathy`](../../src/game/jkx/mp/Player.cpp#L1963). rank implemented, cancel implemented, counters partial. The three ranks used 20 Force with 20, 25 and 30 second deadlines. Victim visibility restored once. Seeing and team cases remain open. [rank recorded, cancel recorded · 2553c3136](jkx-mp-parity.md#mind-trick-ranks)
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`ForceTelepathy`](../../references/OpenJK/code/game/wp_saber.cpp#L10309) → unassigned. rank open, cancel open, counters open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`ForceTelepathy`](../../references/OpenJK/codemp/game/w_force.c#L2581) → unassigned. rank open, cancel open, counters open. Review the retail caller and variant-specific rules before assigning credit.

### Jedi evidence

[Back to subsystems](#subsystems) · 33 registered

#### jedi.aggression

decision — Clamp aggression within actor-specific bounds

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_Aggression`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L234) → [`jkxJedi::Aggression`](../../src/game/jkx/ai/Jedi.cpp#L610). decision implemented. M084 Adjust mutable aggression within the actor’s allowed range.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Aggression`](../../references/OpenJK/code/game/AI_Jedi.cpp#L638) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Aggression`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L868) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.ambush-drop

drop — Release a ceiling hold on assignment

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_Ambush`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4666) → [`jkxJedi::ReleaseCeilingHold`](../../src/game/jkx/ai/Jedi.cpp#L334). drop implemented. M115 The assigned Luke target triggered the Reborn drop without the acquisition delay. [drop recorded · 20583a745](jkx-sp-parity.md#ceiling-ambush-with-an-externally-assigned-enemy)
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Ambush`](../../references/OpenJK/code/game/AI_Jedi.cpp#L6247) → unassigned. drop open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Ambush`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5516) → unassigned. drop open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.ambush-watch

decision — Watch for an eligible target from concealment

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_CheckAmbushPlayer`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4599) → [`jkxJedi::CheckAmbushPlayer`](../../src/game/jkx/ai/Jedi.cpp#L294). decision implemented. M114 The ambush check owns eligibility while the actor is waiting.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CheckAmbushPlayer`](../../references/OpenJK/code/game/AI_Jedi.cpp#L6180) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CheckAmbushPlayer`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5434) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.attack

decision — Request an attack independently of controller admission

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_AttackDecide`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3500) → [`jkxJedi::AttackDecide`](../../src/game/jkx/ai/Jedi.cpp#L1917). decision implemented. M108 leaves move acceptance to the saber controller.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_AttackDecide`](../../references/OpenJK/code/game/AI_Jedi.cpp#L5252) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_AttackDecide`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4289) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.block-choice

decision — Choose a defense from the incoming blade before contact

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_SaberBlockGo`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1791) → [`jkxJedi::SaberBlockGo`](../../src/game/jkx/ai/Jedi.cpp#L2294). decision implemented. M104 Read the incoming blade before choosing a defense. Contact resolution has a different owner.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_SaberBlockGo`](../../references/OpenJK/code/game/AI_Jedi.cpp#L2948) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_SaberBlockGo`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L2454) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.busy

decision — Use the playing torso and remaining time to assess readiness

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_SaberBusy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1761) → [`JediSaberBusy`](../../src/game/jkx/ai/JediTactics.h#L515). decision implemented. M103 Busy-state checks consult the current move and animation.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_SaberBusy`](../../references/OpenJK/code/game/AI_Jedi.cpp#L2812) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_SaberBusy`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L2424) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.clear-path

decision — Check clearance before direct pursuit

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_ClearPathToSpot`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L379) → [`jkxJedi::ClearPathToSpot`](../../src/game/jkx/ai/Jedi.cpp#L4636). decision implemented. M088 Test whether the direct approach has clearance and support.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_ClearPathToSpot`](../../references/OpenJK/code/game/AI_Jedi.cpp#L812) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_ClearPathToSpot`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1025) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.cloak

switch — Enter and leave cloak · timing — Set the two-second transition deadline

- [JK2SP](jkx-sp-parity.md#shadowtrooper-cloak-decisions-and-item-channel-audio) · specialized · [`Jedi_Cloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L182), [`Jedi_Decloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L197) → [`jkxJedi::SetCloaked`](../../src/game/jkx/ai/Jedi.cpp#L385). switch implemented, timing implemented. M082 merges the state changes. Actor eligibility is separate.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bot steering has no SP NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Cloak`](../../references/OpenJK/code/game/AI_Jedi.cpp#L578), [`Jedi_Decloak`](../../references/OpenJK/code/game/AI_Jedi.cpp#L593) → unassigned. switch open, timing open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Cloak`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L804), [`Jedi_Decloak`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L823) → unassigned. switch open, timing open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.combat-order

pursuit — Evaluate a blocked approach before committing to attack · flight — Allow a falling hunt without a second launch

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_Combat`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4299) → [`jkxJedi::Combat`](../../src/game/jkx/ai/Jedi.cpp#L5603). pursuit implemented, flight implemented. M111 The bridge test queried navigation while falling and did not relaunch Luke. [pursuit recorded, flight recorded · 20583a745](jkx-sp-parity.md#held-saber-lock-and-flight-qualification-2026-12-07)
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Combat`](../../references/OpenJK/code/game/AI_Jedi.cpp#L5798) → unassigned. pursuit open, flight open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Combat`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5123) → unassigned. pursuit open, flight open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.cone

decision — Filter opponents by the search cone

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_FindEnemyInCone`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2888) → [`FindEnemyInCone`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1521). decision implemented. M106 Candidate selection checks the cone before adopting an opponent.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_FindEnemyInCone`](../../references/OpenJK/code/game/AI_Jedi.cpp#L4470) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_FindEnemyInCone`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3631) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.direction

decision — Release a rejected lateral step after applying direction timers

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_DebounceDirectionChanges`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3052), [`Jedi_TimersApply`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3183) → [`jkxJedi::TimersApply`](../../src/game/jkx/ai/Jedi.cpp#L5586). decision implemented. M097 Apply held directions and release a rejected lateral step.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_DebounceDirectionChanges`](../../references/OpenJK/code/game/AI_Jedi.cpp#L4728), [`Jedi_TimersApply`](../../references/OpenJK/code/game/AI_Jedi.cpp#L4907) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_DebounceDirectionChanges`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3821), [`Jedi_TimersApply`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3952) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.distance

decision — Allow the distance phase to request an attack

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_CombatDistance`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L768) → [`jkxJedi::CombatDistance`](../../src/game/jkx/ai/Jedi.cpp#L5542). decision implemented. M094 keeps this request through final arbitration.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CombatDistance`](../../references/OpenJK/code/game/AI_Jedi.cpp#L1351) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CombatDistance`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1418) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.dodge

react — Select a hitscan dodge using the shooter and hit location

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_DodgeEvasion`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1188) → [`jkxJedi::DodgeEvasion`](../../src/game/jkx/ai/Jedi.cpp#L3249). react implemented. M099 Two posed thoracic shots elicited a grounded Reborn dodge. [react recorded · 20583a745](jkx-sp-parity.md#jedi-disruptor-torso-dodge)
- [JK2MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_DodgeEvasion`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L4818) → unassigned. react open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_DodgeEvasion`](../../references/OpenJK/code/game/AI_Jedi.cpp#L2092) → unassigned. react open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_DodgeEvasion`](../../references/OpenJK/codemp/game/w_force.c#L5490) → unassigned. react open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.enemy-motion

decision — Respond to approach while another action restricts attacks

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_CheckEnemyMovement`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4066) → [`jkxJedi::CheckEnemyMovement`](../../src/game/jkx/ai/Jedi.cpp#L5372). decision implemented. M109 Respond to enemy movement while other actions constrain attacks.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CheckEnemyMovement`](../../references/OpenJK/code/game/AI_Jedi.cpp#L5419) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CheckEnemyMovement`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4889) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.enemy-rating

decision — Rate a new enemy before ordinary pressure decisions

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`NPC_Jedi_RateNewEnemy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L296) → [`jkxJedi::RateNewEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1326). decision implemented. M086 Rate a newly acquired opponent before ordinary combat.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`NPC_Jedi_RateNewEnemy`](../../references/OpenJK/code/game/AI_Jedi.cpp#L689) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`NPC_Jedi_RateNewEnemy`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L919) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.erosion

decision — Lower aggression while roaming

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_AggressionErosion`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L271) → [`JediRoamAggression`](../../src/game/jkx/ai/JediTactics.h#L79). decision implemented. M085 Roaming and post-kill behavior can each lower aggression.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_AggressionErosion`](../../references/OpenJK/code/game/AI_Jedi.cpp#L675) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_AggressionErosion`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L905) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.evade

decision — Choose a defensive response or leave the active action alone

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_EvasionSaber`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2593) → [`jkxJedi::EvasionSaber`](../../src/game/jkx/ai/Jedi.cpp#L3059). decision implemented. M105 considers Lightning, thrown blades and approach direction.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_EvasionSaber`](../../references/OpenJK/code/game/AI_Jedi.cpp#L4117) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_EvasionSaber`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3325) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.facing

decision — Turn toward the opponent unless facing is reserved

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_FaceEnemy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2998) → [`jkxJedi::FaceDuelOpponent`](../../src/game/jkx/ai/Jedi.cpp#L1435). decision implemented. M096 Turn toward the opponent unless another action owns facing.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_FaceEnemy`](../../references/OpenJK/code/game/AI_Jedi.cpp#L4639) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_FaceEnemy`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3744) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.flip-clearance

decision — Check the trajectory before an evasive flip

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_CheckFlipEvasions`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1370) → [`jkxJedi::EvasionJumpClear`](../../src/game/jkx/ai/Jedi.cpp#L2619). decision implemented. M100 Acrobatics require a legal choice and a clear trajectory.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CheckFlipEvasions`](../../references/OpenJK/code/game/AI_Jedi.cpp#L2313) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CheckFlipEvasions`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1952) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.follow

enemy — Acquire an opponent while following · jump — Jump toward the leader

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`NPC_BSJedi_FollowLeader`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4872) → [`jkxJedi::FindFollowerEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1165). enemy implemented, jump implemented. M117 The follower owns the tactical decision. Route execution stays native.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`NPC_BSJedi_FollowLeader`](../../references/OpenJK/code/game/AI_Jedi.cpp#L6467) → unassigned. enemy open, jump open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`NPC_BSJedi_FollowLeader`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5727) → unassigned. enemy open, jump open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.hilt-pursuit

seek — Select a grounded weapon while still recoiling

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_CanPullBackSaber`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4845) → [`jkxJedi::RequestsHiltPickup`](../../src/game/jkx/ai/Jedi.cpp#L4370). seek implemented. M116 The Reborn selected the settled hilt twice before pain replaced recoil. [seek recorded · 20583a745](jkx-sp-parity.md#reborn-selects-a-settled-hilt-while-still-recoiling)
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CanPullBackSaber`](../../references/OpenJK/code/game/AI_Jedi.cpp#L6439) → unassigned. seek open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CanPullBackSaber`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5699) → unassigned. seek open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.hunt

decision — End the decision tick on a successful hunt

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_Hunt`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L609) → [`jkxJedi::Hunt`](../../src/game/jkx/ai/Jedi.cpp#L5466). decision implemented. M090 distinguishes a hunt from an attempted jump.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Hunt`](../../references/OpenJK/code/game/AI_Jedi.cpp#L1034) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Hunt`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1257) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.idle

decision — Consider speech or style changes during combat inactivity

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_CombatIdle`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3437) → [`jkxJedi::CombatIdle`](../../src/game/jkx/ai/Jedi.cpp#L5336). decision implemented. M107 Inaction can lead to speech or style decisions.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CombatIdle`](../../references/OpenJK/code/game/AI_Jedi.cpp#L5176) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CombatIdle`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4225) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.pain

decision — Classify a damaging hit before starting pain recovery

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`NPC_Jedi_Pain`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4498) → [`jkxJedi::Pain`](../../src/game/jkx/ai/Jedi.cpp#L813). decision implemented. M112 Damage classification, pain animation and subsequent recovery are distinct.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`NPC_Jedi_Pain`](../../references/OpenJK/code/game/AI_Jedi.cpp#L6024) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`NPC_Jedi_Pain`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5326) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.parry-delay

decision — Write the selected defensive delay to the actor

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_ReCalcParryTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1611) → [`jkxJedi::SetDefenseTimers`](../../src/game/jkx/ai/Jedi.cpp#L2565). decision implemented. M101 Choose a delay, then store the actor’s defensive deadlines.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_ReCalcParryTime`](../../references/OpenJK/code/game/AI_Jedi.cpp#L2645) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_ReCalcParryTime`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L2278) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.patrol

watch — Track a distant visible player before acquisition

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_Patrol`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4691) → [`jkxJedi::CheckForEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1037). watch implemented. M113 The Reborn fixture exercised the persistent gaze target. [watch recorded · 20583a745](jkx-sp-parity.md#jedi-patrol-gaze-and-acquisition-order)
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Patrol`](../../references/OpenJK/code/game/AI_Jedi.cpp#L6276) → unassigned. watch open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Patrol`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5544) → unassigned. watch open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.prediction

decision — Predict enemy position and measure world-space reach

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_SetEnemyInfo`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2965) → [`PredictedEnemyPosition`](../../src/game/jkx/ai/Jedi.cpp#L585). decision implemented. M095 Predict the opponent and measure reach in world space.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_SetEnemyInfo`](../../references/OpenJK/code/game/AI_Jedi.cpp#L4547) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_SetEnemyInfo`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3708) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.quick-reaction

decision — Check actor and rank eligibility for quick reactions

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_QuickReactions`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1749) → [`jkxJedi::QuickReactions`](../../src/game/jkx/ai/Jedi.cpp#L2192). decision implemented. M102 Rank and actor rules influence reaction eligibility.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_QuickReactions`](../../references/OpenJK/code/game/AI_Jedi.cpp#L2800) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_QuickReactions`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L2412) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.step

decision — Validate a step before issuing the goal

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`NPC_MoveDirClear`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L437) → [`jkxJedi::StrafeDestination`](../../src/game/jkx/ai/Jedi.cpp#L1545). decision implemented. M089 Validate an intended step before submitting a native movement goal.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`NPC_MoveDirClear`](../../references/OpenJK/code/game/AI_Jedi.cpp#L870) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`NPC_MoveDirClear`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1083) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.strafe

decision — Request lateral movement independently of execution

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_Strafe`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1098) → [`jkxJedi::RequestStrafe`](../../src/game/jkx/ai/Jedi.cpp#L1562). decision implemented. M092 Choose a lateral order separately from executing it.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Strafe`](../../references/OpenJK/code/game/AI_Jedi.cpp#L1998) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Strafe`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1855) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.style

decision — Restrict saber style selection by actor

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_AdjustSaberAnimLevel`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L682) → [`jkxJedi::AdjustSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp#L2078). decision implemented. M093 Style selection observes actor restrictions and a change debounce.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_AdjustSaberAnimLevel`](../../references/OpenJK/code/game/AI_Jedi.cpp#L1147) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_AdjustSaberAnimLevel`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1331) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.taunt

decision — Suppress chatter while team speech is on cooldown

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_BattleTaunt`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L339) → [`jkxJedi::BattleTaunt`](../../src/game/jkx/ai/Jedi.cpp#L5284). decision implemented. M087 Chatter and team speech deadlines can suppress a taunt.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_BattleTaunt`](../../references/OpenJK/code/game/AI_Jedi.cpp#L754) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_BattleTaunt`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L985) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.timers

decision — Update roam, strafe and saber events before distance arbitration

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_CombatTimersUpdate`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3237) → [`jkxJedi::CombatTimersUpdate`](../../src/game/jkx/ai/Jedi.cpp#L5511). decision implemented. M098 consolidates the timer phase.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CombatTimersUpdate`](../../references/OpenJK/code/game/AI_Jedi.cpp#L4967) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CombatTimersUpdate`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4012) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

### Mission evidence

[Back to subsystems](#subsystems) · 25 registered

#### mission.affect

receiver — Resolve a single actor through the script alias · insert — Suspend the prior actor callback on INSERT

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`CSequencer::Affect`](../../references/OpenJK/codeJK2/icarus/Sequencer.cpp#L2128) → [`idEntity::Event_InsertAffect`](../../src/game/jkx/sp/script/AffectEvents.inl#L123). receiver implemented, insert implemented. M05 and M06 distinguish alias dispatch, prior thread suspension and named USE fan-out.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP does not run the campaign ICARUS sequencer.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`CSequencer::Affect`](../../references/OpenJK/code/icarus/Sequencer.cpp#L2239) → unassigned. receiver open, insert open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`CSequencer::Affect`](../../references/OpenJK/codemp/icarus/Sequencer.cpp#L2132) → unassigned. receiver open, insert open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.animation

upper — Schedule a scripted upper-body animation

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`Q3_SetAnimUpper`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L2068) → [`jkxNPC::Event_PlayUpperAnim`](../../src/game/jkx/ai/NPC.cpp#L1861). upper implemented. M09 The actor channel and hold duration are distinct from the task deadline.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`Q3_SetAnimUpper`](../../references/OpenJK/code/game/Q3_Interface.cpp#L1996) → unassigned. upper open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`Q3_SetAnimUpper`](../../references/OpenJK/codemp/game/g_ICARUScb.c#L2405) → unassigned. upper open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.camera

move — Send scripted destinations to native camera interpolation · pan — Honor the complete retail pan direction contract

- [JK2SP](jkx-mission-source-inventory.md) · native · [`CGCam_Move`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L183), [`CGCam_Pan`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L226) → [`idThread::Event_CameraPan`](../../src/game/script/Script_Thread.cpp#L1973). move implemented, pan partial. M15 confirms endpoints alone cannot qualify pan interpolation.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast multiplayer has no campaign ICARUS task interpreter.
- [JK3SP](jkx-mission-source-inventory.md#academy-camera-and-visibility-adapters) · native · [`CGCam_Move`](../../references/OpenJK/code/cgame/cg_camera.cpp#L187), [`CGCam_Pan`](../../references/OpenJK/code/cgame/cg_camera.cpp#L230) → [`idThread::Event_CameraVector`](../../src/game/script/Script_Thread.cpp#L1985). move implemented, pan partial. The mixed-title run exercised camera requests. Exact interpolation remains separate. [move recorded · 20583a745](jkx-sp-parity.md#academy-camera-and-mixed-actor-qualification)
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`CGCam_Move`](../../references/OpenJK/codemp/icarus/Q3_Interface.cpp#L744), [`CGCam_Pan`](../../references/OpenJK/codemp/icarus/Q3_Interface.cpp#L739) → unassigned. move open, pan open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.camera-follow

aim — Follow a group center · track — Track position through camera corners

- [JK2SP](jkx-mission-source-inventory.md) · native · [`CGCam_Follow`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L436), [`CGCam_Track`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L527) → [`idThread::Event_CameraFollow`](../../src/game/script/Script_Thread.cpp#L2055). aim implemented, track implemented. M16 The follow and track operations control different parts of the view.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`CGCam_Follow`](../../references/OpenJK/code/cgame/cg_camera.cpp#L472), [`CGCam_Track`](../../references/OpenJK/code/cgame/cg_camera.cpp#L562) → unassigned. aim open, track open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`CGCam_Follow`](../../references/OpenJK/codemp/icarus/Q3_Interface.cpp#L754), [`CGCam_Track`](../../references/OpenJK/codemp/icarus/Q3_Interface.cpp#L759) → unassigned. aim open, track open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.captions

display — Present dialogue cues independently of script waits · cancel — Cancel every cue correctly across camera changes

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`CG_CaptionText`](../../references/OpenJK/codeJK2/cgame/cg_text.cpp#L221), [`CG_DrawCaptionText`](../../references/OpenJK/codeJK2/cgame/cg_text.cpp#L388) → [`idPlayerView::SingleView`](../../src/game/PlayerView.cpp#L726). display implemented, cancel open. M24 Kejim exported 59 cues. Export counts alone do not establish cancellation timing.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · common · [`CG_CaptionText`](../../references/OpenJK/code/cgame/cg_text.cpp#L224), [`CG_DrawCaptionText`](../../references/OpenJK/code/cgame/cg_text.cpp#L392) → [`idPlayerView::SingleView`](../../src/game/PlayerView.cpp#L726). display implemented, cancel open. Both language runs resolved the 19 opening lines. Complete font coverage remains open. [display recorded · 20583a745](jkx-sp-parity.md#2026-12-12-yavin-cinematic-qualification)
- [JK3MP](jkx-mission-source-inventory.md) · N/A. The scoped campaign interaction is outside the Academy multiplayer match interface.

#### mission.change-level

queue — Queue the compiled destination map

- [JK2SP](jkx-mission-source-inventory.md) · native · [`target_level_change_use`](../../references/OpenJK/codeJK2/game/g_target.cpp#L922) → [`idTarget_SessionCommand::Event_Activate`](../../src/game/Target.cpp#L180). queue implemented. M23 Artus Mine remains an explicit campaign boundary.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · native · [`target_level_change_use`](../../references/OpenJK/code/game/g_target.cpp#L1006) → [`idTarget_SessionCommand::Event_Activate`](../../src/game/Target.cpp#L180). queue implemented. Normal completion and three authored skips reached Yavin1b. [queue recorded · 20583a745](jkx-sp-parity.md#2026-12-12-yavin-cinematic-qualification)
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`target_level_change_use`](../../references/OpenJK/codemp/game/g_target.c#L963) → unassigned. queue open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.fade

fade — Translate a scripted camera fade

- [JK2SP](jkx-mission-source-inventory.md) · native · [`CGCam_Fade`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L395) → [`FormatCamera`](../../src/tools/q3converter/Q3Icarus.cpp#L1362). fade implemented. M17 Video playback uses separate events.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`CGCam_Fade`](../../references/OpenJK/code/cgame/cg_camera.cpp#L431) → unassigned. fade open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · N/A. The scoped campaign interaction is outside the Academy multiplayer match interface.

#### mission.look

watch — Set a script-owned look target

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`Q3_LookTarget`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L5860) → [`jkxNPC::Event_LookTarget`](../../src/game/jkx/ai/NPC.cpp#L1899). watch implemented. M09 The actor receives a target rather than a fixed world angle.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`Q3_LookTarget`](../../references/OpenJK/code/game/Q3_Interface.cpp#L5942) → unassigned. watch open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`Q3_LookTarget`](../../references/OpenJK/codemp/game/g_ICARUScb.c#L5353) → unassigned. watch open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.mover-tags

resolve — Move to a resolved tag · duplicates — Disambiguate duplicate owner-qualified tags

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`TAG_Find`](../../references/OpenJK/codeJK2/game/g_ref.cpp#L139), [`TAG_GetOrigin`](../../references/OpenJK/codeJK2/game/g_ref.cpp#L256) → [`idMover::Event_MoveToTagParameter`](../../src/game/Mover.cpp#L1448). resolve implemented, duplicates open. MX05 Repeated owner-local names still need a fixture.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`TAG_Find`](../../references/OpenJK/code/game/g_ref.cpp#L139), [`TAG_GetOrigin`](../../references/OpenJK/code/game/g_ref.cpp#L258) → unassigned. resolve open, duplicates open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`TAG_Find`](../../references/OpenJK/codemp/game/g_misc.c#L3128), [`TAG_GetOrigin`](../../references/OpenJK/codemp/game/g_misc.c#L3265) → unassigned. resolve open, duplicates open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.music

policy — Select a forced cinematic music state

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`Q3_SetMusicState`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L4029) → [`FormatMusicStateSet`](../../src/tools/q3converter/Q3Icarus.cpp#L2030). policy implemented. M13 The forced cue is separate from dynamic threat selection.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`Q3_SetMusicState`](../../references/OpenJK/code/game/Q3_Interface.cpp#L3922) → unassigned. policy open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`Q3_SetMusicState`](../../references/OpenJK/codemp/game/g_ICARUScb.c#L3957) → unassigned. policy open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.navigation

goal — Submit an actor navigation goal

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`Q3_SetNavGoal`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L1937) → [`jkxNPC::Event_StartNavGoal`](../../src/game/jkx/ai/NPC.cpp#L2703). goal implemented. M09 The event accepts a script request. Movement completion remains a separate decision.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`Q3_SetNavGoal`](../../references/OpenJK/code/game/Q3_Interface.cpp#L1861) → unassigned. goal open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`Q3_SetNavGoal`](../../references/OpenJK/codemp/game/g_ICARUScb.c#L2276) → unassigned. goal open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.objectives

show — Display a mission objective · complete — Mark it complete · isolate — Reject objectives belonging to another campaign

- [JK2SP](jkx-mission-source-inventory.md) · common · [`Q3_SetObjective`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L722) → [`idPlayer::SetObjective`](../../src/game/jkx/sp/script/Objectives.inl#L43). show implemented, complete implemented, isolate open. M12 dispatches converted objective names and updates player state.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Campaign objective progression is outside multiplayer match scoring.
- [JK3SP](jkx-mission-source-inventory.md#academy-objective-tables) · common · [`Q3_SetObjective`](../../references/OpenJK/code/game/Q3_Interface.cpp#L751) → [`idPlayer::SetObjective`](../../src/game/jkx/sp/script/Objectives.inl#L43). show implemented, complete implemented, isolate implemented. Yavin OBJ2 changed from state 1 to 3 and rejected a Kejim objective. [show recorded, complete recorded, isolate recorded · 20583a745](jkx-sp-parity.md#mission-owned-yavin-objectives)
- [JK3MP](jkx-mission-source-inventory.md) · N/A. Campaign objective progression is outside multiplayer match scoring.

#### mission.parameters

slot — Distinguish source parameter slots from float variables

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`Q3_SetParm`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L4108), [`CTaskManager::Set`](../../references/OpenJK/codeJK2/icarus/TaskManager.cpp#L1501) → [`FormatSourceParmSet`](../../src/tools/q3converter/Q3Icarus.cpp#L844). slot implemented. M08 The adapter interprets SET in the context of its receiver.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`Q3_SetParm`](../../references/OpenJK/code/game/Q3_Interface.cpp#L4061), [`CTaskManager::Set`](../../references/OpenJK/code/icarus/TaskManager.cpp#L1499) → unassigned. slot open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`Q3_SetParm`](../../references/OpenJK/codemp/game/g_ICARUScb.c#L4014), [`CTaskManager::Set`](../../references/OpenJK/codemp/icarus/TaskManager.cpp#L1499) → unassigned. slot open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.relay

forward — Use the authored target and retain the activator

- [JK2SP](jkx-mission-source-inventory.md) · native · [`target_relay_use`](../../references/OpenJK/codeJK2/game/g_target.cpp#L426) → [`jkxRelay::Event_UseGo`](../../src/game/jkx/sp/script/Relay.cpp#L65). forward implemented. M03 covers the relay. Multi-stage counter behavior needs separate review.
- [JK2MP](jkx-mission-source-inventory.md) · unresolved · [`target_relay_use`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_target.c#L368) → unassigned. forward open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`target_relay_use`](../../references/OpenJK/code/game/g_target.cpp#L424) → unassigned. forward open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`target_relay_use`](../../references/OpenJK/codemp/game/g_target.c#L502) → unassigned. forward open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.remote-view

steer — Steer a remote actor · restore — Release its private view on exit

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`Q3_SetViewEntity`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L3261) → [`idPlayer::BeginRemoteView`](../../src/game/jkx/sp/camera/PlayerViewControl.inl#L144). steer implemented, restore implemented. M20 Camera origin follows the remote actor without cancelling the world cinematic.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`Q3_SetViewEntity`](../../references/OpenJK/code/game/Q3_Interface.cpp#L3160) → unassigned. steer open, restore open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`Q3_SetViewEntity`](../../references/OpenJK/codemp/game/g_ICARUScb.c#L3337) → unassigned. steer open, restore open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.roff

move — Advance native mover transforms for an active clip · events — Deliver all notetracks

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`CTaskManager::Play`](../../references/OpenJK/codeJK2/icarus/TaskManager.cpp#L1614) → [`idMover::UpdateRoff`](../../src/game/Mover.cpp#L1470). move implemented, events open. M10 Clip decoding alone leaves notetrack behavior open.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`CTaskManager::Play`](../../references/OpenJK/code/icarus/TaskManager.cpp#L1612) → unassigned. move open, events open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`CTaskManager::Play`](../../references/OpenJK/codemp/icarus/TaskManager.cpp#L1612) → unassigned. move open, events open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.runner

delay — Schedule script execution with the activator · limits — Honor runner limits and cooldowns

- [JK2SP](jkx-mission-source-inventory.md) · native · [`target_scriptrunner_use`](../../references/OpenJK/codeJK2/game/g_target.cpp#L799) → [`jkxScriptRunner::Event_Run`](../../src/game/jkx/sp/script/ScriptRunner.cpp#L80). delay implemented, limits implemented. M02 passes the activator through the delayed Q4 event.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP has no campaign target_scriptrunner_use dispatch.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`target_scriptrunner_use`](../../references/OpenJK/code/game/g_target.cpp#L798) → unassigned. delay open, limits open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`target_scriptrunner_use`](../../references/OpenJK/codemp/game/g_target.c#L857) → unassigned. delay open, limits open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.security-view

enter — Select a private security camera · exit — Exit the view and activate the exit target

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`security_panel_use`](../../references/OpenJK/codeJK2/game/g_mover.cpp#L2546), [`SP_misc_camera`](../../references/OpenJK/codeJK2/game/g_misc.cpp#L679), [`G_SetViewEntity`](../../references/OpenJK/codeJK2/game/g_active.cpp#L192) → [`idPlayer::BeginSecurityCamera`](../../src/game/jkx/sp/camera/PlayerViewControl.inl#L1). enter implemented, exit implemented. M19 Security camera availability and view ownership are independent of global cinematic mode.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`security_panel_use`](../../references/OpenJK/code/game/g_mover.cpp#L2609), [`SP_misc_camera`](../../references/OpenJK/code/game/g_misc.cpp#L888), [`G_SetViewEntity`](../../references/OpenJK/code/game/g_active.cpp#L240) → unassigned. enter open, exit open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · N/A. The scoped campaign interaction is outside the Academy multiplayer match interface.

#### mission.signal

consume — Latch a case-sensitive signal until its first consumer · persist — Preserve an unconsumed signal across a save

- [JK2SP](jkx-mission-source-inventory.md) · common · [`CTaskManager::Signal`](../../references/OpenJK/codeJK2/icarus/TaskManager.cpp#L1592), [`CTaskManager::WaitSignal`](../../references/OpenJK/codeJK2/icarus/TaskManager.cpp#L1163) → [`idEntity::Event_ScriptSignal`](../../src/game/jkx/sp/script/AffectEvents.inl#L16). consume implemented, persist open. World keys preserve signal names. The first waiter consumes the latch.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast multiplayer has no campaign ICARUS task interpreter.
- [JK3SP](jkx-mission-source-inventory.md#yavin-script-dispatch-and-waits--2026-12-12) · common · [`CTaskManager::Signal`](../../references/OpenJK/code/icarus/TaskManager.cpp#L1590), [`CTaskManager::WaitSignal`](../../references/OpenJK/code/icarus/TaskManager.cpp#L1162) → [`idEntity::Event_ScriptSignal`](../../src/game/jkx/sp/script/AffectEvents.inl#L16). consume implemented, persist open. The post-reload probe checked duplicate publication and case sensitivity. An already pending signal at save time remains unverified.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`CTaskManager::Signal`](../../references/OpenJK/codemp/icarus/TaskManager.cpp#L1590), [`CTaskManager::WaitSignal`](../../references/OpenJK/codemp/icarus/TaskManager.cpp#L1161) → unassigned. consume open, persist open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.skip

callback — Dispatch the registered skip callback once · exit — Exit the cinematic scope into the playable map

- [JK2SP](jkx-mission-source-inventory.md) · common · [`Q3_SetCinematicSkipScript`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L4699) → [`idGameLocal::SetCinematicSkipScript`](../../src/game/Game_local.cpp#L9563). callback implemented, exit implemented. M18 scopes the callback and cancels outstanding cinematic work.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast multiplayer has no campaign ICARUS task interpreter.
- [JK3SP](jkx-mission-source-inventory.md) · common · [`Q3_SetCinematicSkipScript`](../../references/OpenJK/code/game/Q3_Interface.cpp#L4777) → [`idGameLocal::SetCinematicSkipScript`](../../src/game/Game_local.cpp#L9563). callback implemented, exit implemented. Each of three authored skip routes reached Yavin1b with Rosh at 100 health. [Fixture](../../tools/tests/jkx_yavin_opening.py) [callback recorded, exit recorded · 20583a745](jkx-sp-parity.md#2026-12-12-yavin-cinematic-qualification)
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`Q3_SetCinematicSkipScript`](../../references/OpenJK/codemp/game/g_ICARUScb.c#L4380) → unassigned. callback open, exit open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.spawn

spawn — Create an actor with authored aliases and initial behavior

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`NPC_Spawn_Go`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1150), [`G_ActivateBehavior`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L871) → [`jkxCinematicSpawner::Event_Activate`](../../src/game/jkx/sp/script/CinematicSpawner.cpp#L31). spawn implemented. M04 Cinematic spawning copies parameters before starting the actor script.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`NPC_Spawn_Go`](../../references/OpenJK/code/game/NPC_spawn.cpp#L1792), [`G_ActivateBehavior`](../../references/OpenJK/code/game/NPC_utils.cpp#L897) → unassigned. spawn open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`NPC_Spawn_Go`](../../references/OpenJK/codemp/game/NPC_spawn.c#L1748), [`G_ActivateBehavior`](../../references/OpenJK/codemp/game/NPC_utils.c#L873) → unassigned. spawn open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.task-save

restore — Restore the script thread and its scheduling state · pending — Resume every pending callback after reload

- [JK2SP](jkx-mission-source-inventory.md) · native · [`CSequencer::Save`](../../references/OpenJK/codeJK2/icarus/Sequencer.cpp#L2324), [`CSequencer::Load`](../../references/OpenJK/codeJK2/icarus/Sequencer.cpp#L2410) → [`idThread::Restore`](../../src/game/script/Script_Thread.cpp#L517). restore implemented, pending open. M21 Interpreter serialization and task-specific persistence require different checks.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`CSequencer::Save`](../../references/OpenJK/code/icarus/Sequencer.cpp#L2445), [`CSequencer::Load`](../../references/OpenJK/code/icarus/Sequencer.cpp#L2521) → unassigned. restore open, pending open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`CSequencer::Save`](../../references/OpenJK/codemp/icarus/Sequencer.cpp#L2336), [`CSequencer::Load`](../../references/OpenJK/codemp/icarus/Sequencer.cpp#L2399) → unassigned. restore open, pending open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.trigger

touch — Apply touch gating before script dispatch

- [JK2SP](jkx-mission-source-inventory.md) · native · [`Touch_Multi`](../../references/OpenJK/codeJK2/game/g_trigger.cpp#L164) → [`idTrigger_Multi::Event_Touch`](../../src/game/Trigger.cpp#L731). touch implemented. M22 Native trigger filtering precedes named activation.
- [JK2MP](jkx-mission-source-inventory.md) · unresolved · [`Touch_Multi`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_trigger.c#L130) → unassigned. touch open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`Touch_Multi`](../../references/OpenJK/code/game/g_trigger.cpp#L181) → unassigned. touch open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`Touch_Multi`](../../references/OpenJK/codemp/game/g_trigger.c#L371) → unassigned. touch open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.voice

dispatch — Schedule actor dialogue without extending an unrelated animation wait · audio — Match retail voice attenuation and mix

- [JK2SP](jkx-mission-source-inventory.md) · common · [`CTaskManager::Sound`](../../references/OpenJK/codeJK2/icarus/TaskManager.cpp#L1217) → [`idEntity::Event_StartSoundShader`](../../src/game/Entity.cpp#L6310). dispatch implemented, audio open. Kejim emitted nine cues and showed Jan and Kyle facial motion. Audio was muted. [Fixture](../../tools/tests/jkx_yavin_opening.py) [dispatch recorded · 20583a745](jkx-sp-parity.md#2026-12-12-yavin-cinematic-qualification)
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast multiplayer has no campaign ICARUS task interpreter.
- [JK3SP](jkx-mission-source-inventory.md) · common · [`CTaskManager::Sound`](../../references/OpenJK/code/icarus/TaskManager.cpp#L1216) → [`idEntity::Event_StartSoundShader`](../../src/game/Entity.cpp#L6310). dispatch implemented, audio open. Both language runs resolved the 19 opening lines. The former 51-second animation delay was absent. [Fixture](../../tools/tests/jkx_yavin_opening.py) [dispatch recorded · 20583a745](jkx-sp-parity.md#2026-12-12-yavin-cinematic-qualification)
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`CTaskManager::Sound`](../../references/OpenJK/codemp/icarus/TaskManager.cpp#L1215) → unassigned. dispatch open, audio open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.wait

wait — Schedule a timed script wait · tasks — Complete every asynchronous task type

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`CTaskManager::Wait`](../../references/OpenJK/codeJK2/icarus/TaskManager.cpp#L1079), [`CTaskManager::Completed`](../../references/OpenJK/codeJK2/icarus/TaskManager.cpp#L929) → [`idThread::WaitSec`](../../src/game/script/Script_Thread.cpp#L1196). wait implemented, tasks partial. M07 WaitSec handles elapsed time. Navigation and mover status depend on different completion tokens.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`CTaskManager::Wait`](../../references/OpenJK/code/icarus/TaskManager.cpp#L1078), [`CTaskManager::Completed`](../../references/OpenJK/code/icarus/TaskManager.cpp#L928) → unassigned. wait open, tasks open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`CTaskManager::Wait`](../../references/OpenJK/codemp/icarus/TaskManager.cpp#L1077), [`CTaskManager::Completed`](../../references/OpenJK/codemp/icarus/TaskManager.cpp#L927) → unassigned. wait open, tasks open. Review the retail caller and variant-specific rules before assigning credit.

### Modes evidence

[Back to subsystems](#subsystems) · 1 registered

#### modes.duel-rotation

rotation — Apply retail tournament rotation after a duel

- [JK2SP](jkx-modes-source-inventory.md) · N/A. Tournament rotation is outside campaign duel AI.
- [JK2MP](jkx-modes-source-inventory.md) · unresolved · [`CheckTournament`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_main.c#L1592) → unassigned. rotation missing. Q4 session lifecycle does not establish Jedi duel rotation.
- [JK3SP](jkx-modes-source-inventory.md) · N/A. Tournament rotation is outside campaign duel AI.
- [JK3MP](jkx-modes-source-inventory.md) · unresolved · [`CheckTournament`](../../references/OpenJK/codemp/game/g_main.c#L2271) → unassigned. rotation missing. Academy rotation and Power Duel rules remain unported.

### Network evidence

[Back to subsystems](#subsystems) · 2 registered

#### network.command-replay

replay — Replay unacknowledged movement commands · triggers — Predict trigger interaction · recoil — Reconcile speculative recoil

- [JK2SP](jkx-network-source-inventory.md) · N/A. Network command reconciliation requires a multiplayer session.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`CG_PredictPlayerState`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L568) → [`jkxMultiplayerPlayer::ClientPredictionThink`](../../src/game/jkx/mp/Player.cpp#L1189). replay implemented, triggers open, recoil partial. Q4 buffers commands. Trigger prediction and speculative recoil remain open.
- [JK3SP](jkx-network-source-inventory.md) · N/A. Network command reconciliation requires a multiplayer session.
- [JK3MP](jkx-network-source-inventory.md) · unresolved · [`CG_PredictPlayerState`](../../references/OpenJK/codemp/cgame/cg_predict.c#L927) → unassigned. replay open, triggers open, recoil open. Review the retail caller and variant-specific rules before assigning credit.

#### network.vehicle-replay

pilot — Replay mounted movement from the vehicle snapshot · transfer — Reconcile the mount and dismount ownership change

- [JK2SP](jkx-network-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK2MP](jkx-network-source-inventory.md) · N/A. Outcast MP lacks the Academy pilot prediction branch.
- [JK3SP](jkx-network-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK3MP](jkx-network-source-inventory.md#multiplayer-prediction-ownership) · specialized · [`CG_PredictPlayerState`](../../references/OpenJK/codemp/cgame/cg_predict.c#L927), [`CG_Piloting`](../../references/OpenJK/codemp/cgame/cg_predict.c#L39) → unassigned. pilot missing, transfer missing. Academy calls Pmove on cg_vehPmove while piloting. JKX lacks the separate predicted vehicle owner and handoff.

### Npc evidence

[Back to subsystems](#subsystems) · 33 registered

#### npc.advance

request — Advance under a scripted fight order

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_BSAdvanceFight`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L48) → [`jkxNPC::UpdateAdvanceFight`](../../src/game/jkx/ai/NPC_Weapon.cpp#L1037). request implemented. N04 separates advancing and cinematic fire permission.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSAdvanceFight`](../../references/OpenJK/code/game/NPC_behavior.cpp#L52) → unassigned. request open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSAdvanceFight`](../../references/OpenJK/codemp/game/NPC_behavior.c#L49) → unassigned. request open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.aim

adjust — Update aim independently of weapon spread

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_AimAdjust`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2923) → [`jkxNPC::UpdateFollowerAim`](../../src/game/jkx/ai/NPC_Weapon.cpp#L37). adjust implemented. N13 Followers adjust aim before projectile-specific spread.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_AimAdjust`](../../references/OpenJK/code/game/NPC_combat.cpp#L3218) → unassigned. adjust open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_AimAdjust`](../../references/OpenJK/codemp/game/NPC_combat.c#L3058) → unassigned. adjust open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.alert-pool

senses — Rank ordinary sound and sight events independently

- [JK2SP](jkx-npc-source-inventory.md) · common · [`G_CheckAlertEvents`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L498), [`AddSoundEvent`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L599), [`AddSightEvent`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L646) → [`CheckAlertEvents`](../../src/game/jkx/ai/AlertEvents.cpp#L121). senses implemented. N09 Equal severity favors sound across senses.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md#shared-alerts-and-squad-contact--2026-12-12) · common · [`G_CheckAlertEvents`](../../references/OpenJK/code/game/NPC_senses.cpp#L628), [`AddSoundEvent`](../../references/OpenJK/code/game/NPC_senses.cpp#L758), [`AddSightEvent`](../../references/OpenJK/code/game/NPC_senses.cpp#L812) → [`CheckAlertEvents`](../../src/game/jkx/ai/AlertEvents.cpp#L121). senses implemented. Ordinary listeners share event ranking. Academy ground-only queries remain unresolved.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`G_CheckAlertEvents`](../../references/OpenJK/codemp/game/NPC_senses.c#L499), [`AddSoundEvent`](../../references/OpenJK/codemp/game/NPC_senses.c#L601), [`AddSightEvent`](../../references/OpenJK/codemp/game/NPC_senses.c#L645) → unassigned. senses open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.droid-patrol

patrol — Dispatch ground droid patrol · others — Cover all neutral droid variants

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_BehaviorSet_Droid`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1494), [`NPC_BSDroid_Default`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L548), [`Droid_Patrol`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L120), [`Droid_Run`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L190) → [`jkxGroundDroid::UsesDroidBehavior`](../../src/game/jkx/ai/GroundDroid.cpp#L38). patrol implemented, others partial. N17 The authored Gonk patrol establishes the supported branch only. [Fixture](../../tools/tests/kejim_npc_runtime.py) [patrol recorded · 20583a745](jkx-sp-parity.md#kejim-post-gonk-and-shared-ground-droid-behavior)
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BehaviorSet_Droid`](../../references/OpenJK/code/game/NPC.cpp#L1632), [`NPC_BSDroid_Default`](../../references/OpenJK/code/game/AI_Droid.cpp#L551), [`Droid_Patrol`](../../references/OpenJK/code/game/AI_Droid.cpp#L119), [`Droid_Run`](../../references/OpenJK/code/game/AI_Droid.cpp#L189) → unassigned. patrol open, others open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BehaviorSet_Droid`](../../references/OpenJK/codemp/game/NPC.c#L1169), [`NPC_BSDroid_Default`](../../references/OpenJK/codemp/game/NPC_AI_Droid.c#L619), [`Droid_Patrol`](../../references/OpenJK/codemp/game/NPC_AI_Droid.c#L124), [`Droid_Run`](../../references/OpenJK/codemp/game/NPC_AI_Droid.c#L197) → unassigned. patrol open, others open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.fire-lane

request — Check muzzle clearance before infantry fire

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_BSST_Attack`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L2399) → [`jkxNPC::UpdateInfantryCombat`](../../src/game/jkx/ai/Squad.cpp#L700). request implemented. N12 separates clearance, cover fire and the squad maneuver.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSST_Attack`](../../references/OpenJK/code/game/AI_Stormtrooper.cpp#L2258) → unassigned. request open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSST_Attack`](../../references/OpenJK/codemp/game/NPC_AI_Stormtrooper.c#L2445) → unassigned. request open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.flee

order — Run a flee order while preserving enemy ownership

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_StartFlee`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1571) → [`jkxNPC::UpdateFleeOrder`](../../src/game/jkx/ai/NPC.cpp#L745). order implemented. N08 Fleeing and surrender use separate decisions.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_StartFlee`](../../references/OpenJK/code/game/NPC_behavior.cpp#L1908) → unassigned. order open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_StartFlee`](../../references/OpenJK/codemp/game/NPC_behavior.c#L1581) → unassigned. order open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.flying-sentry

burst — Sequence windup, firing and recovery · interrupt — Respond to disruption

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`Sentry_Fire`](../../references/OpenJK/codeJK2/game/AI_Sentry.cpp#L130), [`Sentry_AttackDecision`](../../references/OpenJK/codeJK2/game/AI_Sentry.cpp#L472), [`NPC_Sentry_Pain`](../../references/OpenJK/codeJK2/game/AI_Sentry.cpp#L99) → [`jkxSentry::ThinkNPC`](../../src/game/jkx/ai/Sentry.cpp#L105). burst implemented, interrupt implemented. N23 This actor is distinct from the deployed sentry.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`Sentry_Fire`](../../references/OpenJK/code/game/AI_Sentry.cpp#L130), [`Sentry_AttackDecision`](../../references/OpenJK/code/game/AI_Sentry.cpp#L471), [`NPC_Sentry_Pain`](../../references/OpenJK/code/game/AI_Sentry.cpp#L99) → unassigned. burst open, interrupt open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`Sentry_Fire`](../../references/OpenJK/codemp/game/NPC_AI_Sentry.c#L132), [`Sentry_AttackDecision`](../../references/OpenJK/codemp/game/NPC_AI_Sentry.c#L474), [`NPC_Sentry_Pain`](../../references/OpenJK/codemp/game/NPC_AI_Sentry.c#L99) → unassigned. burst open, interrupt open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.galak

shield — Absorb the shield-depleting strike · campaign — Run the full scripted encounter

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_GalakMech_Init`](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp#L82), [`NPC_GM_Pain`](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp#L258), [`NPC_BSGM_Attack`](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp#L595) → [`jkxGalakMech::Damage`](../../src/game/jkx/ai/GalakMech.cpp#L42). shield implemented, campaign blocked. N24 The staged Pit mech resisted a throw while shielded and took reduced damage after depletion. Full doom_shields behavior remains deferred. [shield recorded · 20583a745](jkx-sp-parity.md#galak-mech-shield-and-saber-contact)
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · N/A. This campaign actor is exclusive to Outcast.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_GalakMech_Init`](../../references/OpenJK/codemp/game/NPC_AI_GalakMech.c#L77), [`NPC_GM_Pain`](../../references/OpenJK/codemp/game/NPC_AI_GalakMech.c#L256), [`NPC_BSGM_Attack`](../../references/OpenJK/codemp/game/NPC_AI_GalakMech.c#L614) → unassigned. shield open, campaign open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.goal-test

radius — Test native hull overlap with the requested goal

- [JK2SP](jkx-npc-source-inventory.md) · native · [`NPC_ReachedGoal`](../../references/OpenJK/codeJK2/game/NPC_goal.cpp#L140), [`NAV_HitNavGoal`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L156) → [`jkxNPC::NavGoalOverlapsAt`](../../src/game/jkx/ai/NPC.cpp#L2537). radius implemented. N07 The AAS destination and the authored completion radius are distinct.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_ReachedGoal`](../../references/OpenJK/code/game/NPC_goal.cpp#L138), [`NAV_HitNavGoal`](../../references/OpenJK/code/game/g_navnew.cpp#L38) → unassigned. radius open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_ReachedGoal`](../../references/OpenJK/codemp/game/NPC_goal.c#L139), [`NAV_HitNavGoal`](../../references/OpenJK/codemp/game/g_nav.c#L189) → unassigned. radius open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.gonk

transfer — Apply separate donor and recipient battery balances

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_Use`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L976) → [`jkxGonk::TransferCharge`](../../src/game/jkx/ai/Gonk.cpp#L76). transfer implemented. N18 Kejim exercised the interaction separately from Gonk patrol. [Fixture](../../tools/tests/kejim_npc_runtime.py) [transfer recorded · 20583a745](jkx-sp-parity.md#kejim-post-gonk-and-shared-ground-droid-behavior)
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_Use`](../../references/OpenJK/code/game/NPC_reactions.cpp#L1061) → unassigned. transfer open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_Use`](../../references/OpenJK/codemp/game/NPC_reactions.c#L1026) → unassigned. transfer open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.group

refresh — Resolve live members and select a commander

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`AI_GetGroup`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L424), [`AI_RefreshGroup`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L709), [`AI_SetNewGroupCommander`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L531) → [`Refresh`](../../src/game/jkx/ai/Squad.cpp#L43). refresh implemented. N15 Membership uses live spawn identities.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`AI_GetGroup`](../../references/OpenJK/code/game/AI_Utils.cpp#L430), [`AI_RefreshGroup`](../../references/OpenJK/code/game/AI_Utils.cpp#L715), [`AI_SetNewGroupCommander`](../../references/OpenJK/code/game/AI_Utils.cpp#L537) → unassigned. refresh open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`AI_GetGroup`](../../references/OpenJK/codemp/game/NPC_AI_Utils.c#L430), [`AI_RefreshGroup`](../../references/OpenJK/codemp/game/NPC_AI_Utils.c#L727), [`AI_SetNewGroupCommander`](../../references/OpenJK/codemp/game/NPC_AI_Utils.c#L540) → unassigned. refresh open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.interrogator

hunt — Match pursuit and melee · parts — Match moving parts

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`Interrogator_Hunt`](../../references/OpenJK/codeJK2/game/AI_Interrogator.cpp#L307), [`Interrogator_Melee`](../../references/OpenJK/codeJK2/game/AI_Interrogator.cpp#L362) → [`jkxInterrogator::Hunt`](../../src/game/jkx/ai/Interrogator.cpp#L45). hunt partial, parts open. N22 The comparison covers only part of the pursuit and melee family.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`Interrogator_Hunt`](../../references/OpenJK/code/game/AI_Interrogator.cpp#L305), [`Interrogator_Melee`](../../references/OpenJK/code/game/AI_Interrogator.cpp#L360) → unassigned. hunt open, parts open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`Interrogator_Hunt`](../../references/OpenJK/codemp/game/NPC_AI_Interrogator.c#L312), [`Interrogator_Melee`](../../references/OpenJK/codemp/game/NPC_AI_Interrogator.c#L367) → unassigned. hunt open, parts open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.investigate

request — Handle a suspicious infantry alert

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_ST_InvestigateEvent`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L760) → [`jkxStormtrooper::InvestigateEvent`](../../src/game/jkx/ai/Stormtrooper.cpp#L190). request implemented. N11 separates investigation from immediate acquisition.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_ST_InvestigateEvent`](../../references/OpenJK/code/game/AI_Stormtrooper.cpp#L875) → unassigned. request open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_ST_InvestigateEvent`](../../references/OpenJK/codemp/game/NPC_AI_Stormtrooper.c#L800) → unassigned. request open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.jump-order

launch — Follow an authored raised jump goal

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_BSJump`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L754) → [`jkxNPC::UpdateJumpOrder`](../../src/game/jkx/ai/NPC.cpp#L486). launch implemented. N05 Kejim checks cover raised goals and midair restoration. [launch recorded · 20583a745](jkx-sp-parity.md#default-npc-behavior-dispatch)
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSJump`](../../references/OpenJK/code/game/NPC_behavior.cpp#L839) → unassigned. launch open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSJump`](../../references/OpenJK/codemp/game/NPC_behavior.c#L749) → unassigned. launch open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.leader

distance — Follow a leader within the desired distance · combat — Keep the leader while selecting an opponent

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_BSFollowLeader`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L543) → [`jkxNPC::FollowingLeader`](../../src/game/jkx/ai/NPC.cpp#L1577). distance implemented, combat implemented. N03 separates follow, back-away, visibility and opponent decisions for Jan. This does not establish obstacle recovery.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bot steering has no SP NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSFollowLeader`](../../references/OpenJK/code/game/NPC_behavior.cpp#L748) → unassigned. distance open, combat open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSFollowLeader`](../../references/OpenJK/codemp/game/NPC_behavior.c#L542) → unassigned. distance open, combat open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.mouse

spawn — Activate the authored mouse spawner · touch — Respond to contact

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`SP_NPC_Droid_Mouse`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2696), [`NPC_Touch`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L522) → [`jkxMouseSpawner::Event_Activate`](../../src/game/jkx/ai/MouseSpawner.cpp#L23). spawn implemented, touch implemented. N19 The generator trigger spawned one mouse. The fixture also checked touch and reload. [Fixture](../../tools/tests/kejim_npc_runtime.py) [spawn recorded, touch recorded · 20583a745](jkx-sp-parity.md#kejim-post-mouse-droid-qualification)
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`SP_NPC_Droid_Mouse`](../../references/OpenJK/code/game/NPC_spawn.cpp#L3957), [`NPC_Touch`](../../references/OpenJK/code/game/NPC_reactions.cpp#L587) → unassigned. spawn open, touch open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`SP_NPC_Droid_Mouse`](../../references/OpenJK/codemp/game/NPC_spawn.c#L3857), [`NPC_Touch`](../../references/OpenJK/codemp/game/NPC_reactions.c#L552) → unassigned. spawn open, touch open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.noclip-order

travel — Cross an obstruction and return to grounded travel

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_BSNoClip`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1175) → [`jkxNPC::CustomMove`](../../src/game/jkx/ai/NPC.cpp#L219). travel implemented. N05 The script fixture crosses a floor and returns to ordinary movement. [travel recorded · 20583a745](jkx-sp-parity.md#default-npc-behavior-dispatch)
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSNoClip`](../../references/OpenJK/code/game/NPC_behavior.cpp#L1223) → unassigned. travel open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSNoClip`](../../references/OpenJK/codemp/game/NPC_behavior.c#L1181) → unassigned. travel open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.orders

request — Keep an authored order distinct from the current SDK action

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_BehaviorSet_Default`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1220) → [`jkxNPC::SetBehaviorOrder`](../../src/game/jkx/ai/NPC.cpp#L2117). request implemented. N02 separates authored orders from the active movement and animation states.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BehaviorSet_Default`](../../references/OpenJK/code/game/NPC.cpp#L1314) → unassigned. request open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BehaviorSet_Default`](../../references/OpenJK/codemp/game/NPC.c#L907) → unassigned. request open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.pain

source — Classify the attacker · callback — Dispatch an eligible pain callback

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_CheckAttacker`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L69), [`NPC_GetPainChance`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L176), [`NPC_Pain`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L360) → [`jkxNPC::ActivatePainBehavior`](../../src/game/jkx/ai/NPC.cpp#L2203). source implemented, callback implemented. N14 Source selection, pain chance and speech are distinct.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_CheckAttacker`](../../references/OpenJK/code/game/NPC_reactions.cpp#L67), [`NPC_GetPainChance`](../../references/OpenJK/code/game/NPC_reactions.cpp#L174), [`NPC_Pain`](../../references/OpenJK/code/game/NPC_reactions.cpp#L408) → unassigned. source open, callback open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_CheckAttacker`](../../references/OpenJK/codemp/game/NPC_reactions.c#L62), [`NPC_GetPainChance`](../../references/OpenJK/codemp/game/NPC_reactions.c#L171), [`NPC_Pain`](../../references/OpenJK/codemp/game/NPC_reactions.c#L378) → unassigned. source open, callback open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.portable-target

track — Find and track a deployable sentry target

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`pas_find_enemies`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1073), [`pas_fire`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1027) → [`jkxPortableSentry::Track`](../../src/game/jkx/ai/PortableSentry.cpp#L207). track implemented. N26 Owner placement and target tracking are separate.
- [JK2MP](jkx-npc-source-inventory.md) · unresolved · [`pas_find_enemies`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_items.c#L522), [`pas_fire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_items.c#L486) → unassigned. track open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`pas_find_enemies`](../../references/OpenJK/code/game/g_turret.cpp#L1460), [`pas_fire`](../../references/OpenJK/code/game/g_turret.cpp#L1414) → unassigned. track open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`pas_find_enemies`](../../references/OpenJK/codemp/game/g_items.c#L570), [`pas_fire`](../../references/OpenJK/codemp/game/g_items.c#L544) → unassigned. track open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.probe-drop

drop — Combine damage mode, remaining health and floor clearance

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_Probe_Pain`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L446) → [`ProbeDrops`](../../src/game/jkx/ai/ProbeFlight.h#L30). drop implemented. N21 The Kejim probe fixture exercised alternate DEMP2 near the ground. [drop recorded · 20583a745](jkx-sp-parity.md#imperial-probe-flight-on-kejim-post)
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_Probe_Pain`](../../references/OpenJK/code/game/AI_ImperialProbe.cpp#L445) → unassigned. drop open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_Probe_Pain`](../../references/OpenJK/codemp/game/NPC_AI_ImperialProbe.c#L441) → unassigned. drop open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.probe-fire

bolt — Aim the probe bolt from the gun toward the chest

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`ImperialProbe_FireBlaster`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L288) → [`jkxImperialProbe::FireBlaster`](../../src/game/jkx/ai/ImperialProbe.cpp#L125). bolt implemented. N20 The projectile owns subsequent obstruction checks.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`ImperialProbe_FireBlaster`](../../references/OpenJK/code/game/AI_ImperialProbe.cpp#L287) → unassigned. bolt open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`ImperialProbe_FireBlaster`](../../references/OpenJK/codemp/game/NPC_AI_ImperialProbe.c#L277) → unassigned. bolt open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.probe-height

height — Apply the combat-height dead band and correction cap

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`ImperialProbe_MaintainHeight`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L69) → [`ProbeCombatHeight`](../../src/game/jkx/ai/ProbeFlight.h#L10). height implemented. N20 Native policy bounds the correction at 16 units.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`ImperialProbe_MaintainHeight`](../../references/OpenJK/code/game/AI_ImperialProbe.cpp#L69) → unassigned. height open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`ImperialProbe_MaintainHeight`](../../references/OpenJK/codemp/game/NPC_AI_ImperialProbe.c#L69) → unassigned. height open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.probe-strafe

clear — Reject obstructed lateral flight

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`ImperialProbe_Strafe`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L202) → [`ProbeCanStrafe`](../../src/game/jkx/ai/ProbeFlight.h#L22). clear implemented. N20 Radar probes recorded rejected hull sweeps. [clear recorded · 20583a745](jkx-sp-parity.md#imperial-probe-flight-on-kejim-post)
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`ImperialProbe_Strafe`](../../references/OpenJK/code/game/AI_ImperialProbe.cpp#L202) → unassigned. clear open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`ImperialProbe_Strafe`](../../references/OpenJK/codemp/game/NPC_AI_ImperialProbe.c#L191) → unassigned. clear open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.remove-order

wait — Defer scripted removal while visible

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_BSRemove`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L942) → [`jkxNPC::Event_CheckRemoval`](../../src/game/jkx/ai/NPC.cpp#L350). wait implemented. N05 The actor remains visible until leaving the visibility set. [wait recorded · 20583a745](jkx-sp-parity.md#default-npc-behavior-dispatch)
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSRemove`](../../references/OpenJK/code/game/NPC_behavior.cpp#L1021) → unassigned. wait open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSRemove`](../../references/OpenJK/codemp/game/NPC_behavior.c#L941) → unassigned. wait open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.reserve

reserve — Reserve a reachable combat point for an assigned maneuver

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_FindCombatPoint`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2490), [`NPC_ReserveCombatPoint`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2748), [`ST_GetCPFlags`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1619) → [`jkxNPC::AssignManeuver`](../../src/game/jkx/ai/Squad.cpp#L561). reserve implemented. N16 The officer reserved point 1478 and retained that movement goal. [reserve recorded · dee9e10d7](jkx-npc-source-inventory.md#officer-order-evidence)
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_FindCombatPoint`](../../references/OpenJK/code/game/NPC_combat.cpp#L2721), [`NPC_ReserveCombatPoint`](../../references/OpenJK/code/game/NPC_combat.cpp#L3054), [`ST_GetCPFlags`](../../references/OpenJK/code/game/AI_Stormtrooper.cpp#L1737) → unassigned. reserve open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_FindCombatPoint`](../../references/OpenJK/codemp/game/NPC_combat.c#L2616), [`NPC_ReserveCombatPoint`](../../references/OpenJK/codemp/game/NPC_combat.c#L2882), [`ST_GetCPFlags`](../../references/OpenJK/codemp/game/NPC_AI_Stormtrooper.c#L1664) → unassigned. reserve open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.scout

delay — Apply the title-specific delay before scouting

- [JK2SP](jkx-npc-source-inventory.md#shared-alerts-and-squad-contact--2026-12-12) · parameterized · [`ST_Commander`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1715) → [`jkxNPC::Commander`](../../src/game/jkx/ai/Squad.cpp#L270). delay implemented. N15 Outcast waits ten seconds and tests the clear-shot timer.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md#shared-alerts-and-squad-contact--2026-12-12) · parameterized · [`ST_Commander`](../../references/OpenJK/code/game/AI_Stormtrooper.cpp#L1853) → [`jkxNPC::Commander`](../../src/game/jkx/ai/Squad.cpp#L270). delay implemented. Academy waits seven seconds. Native checks covered equality and the next millisecond. Live Academy squads are unverified.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`ST_Commander`](../../references/OpenJK/codemp/game/NPC_AI_Stormtrooper.c#L1760) → unassigned. delay open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.search

travel — Search over waypoint links · resume — Resume travel and pauses after reload

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_BSSearchStart`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1155), [`NPC_BSSearch`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L962) → [`jkxNPC::UpdateWaypointOrder`](../../src/game/jkx/ai/NPC.cpp#L919). travel implemented, resume implemented. N06 Native routes execute the selected search goal. [travel recorded, resume recorded · 20583a745](jkx-sp-parity.md#default-npc-behavior-dispatch)
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSSearchStart`](../../references/OpenJK/code/game/NPC_behavior.cpp#L1203), [`NPC_BSSearch`](../../references/OpenJK/code/game/NPC_behavior.cpp#L1040) → unassigned. travel open, resume open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSSearchStart`](../../references/OpenJK/codemp/game/NPC_behavior.c#L1153), [`NPC_BSSearch`](../../references/OpenJK/codemp/game/NPC_behavior.c#L960) → unassigned. travel open, resume open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.stealth

score — Allow partial detection to trigger investigation before acquisition

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_CheckEnemyStealth`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L501), [`NPC_CheckPlayerTeamStealth`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L727) → [`RateTrooperSight`](../../src/game/jkx/ai/StormtrooperTactics.h#L27). score implemented. N10 Infantry rates sight before selecting an opponent.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_CheckEnemyStealth`](../../references/OpenJK/code/game/AI_Stormtrooper.cpp#L514), [`NPC_CheckPlayerTeamStealth`](../../references/OpenJK/code/game/AI_Stormtrooper.cpp#L744) → unassigned. score open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_CheckEnemyStealth`](../../references/OpenJK/codemp/game/NPC_AI_Stormtrooper.c#L517), [`NPC_CheckPlayerTeamStealth`](../../references/OpenJK/codemp/game/NPC_AI_Stormtrooper.c#L761) → unassigned. score open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.surrender

disarm — Check surrender eligibility on weapon loss

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_CheckSurrender`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1357) → [`jkxStormtrooper::CheckSurrender`](../../src/game/jkx/ai/Stormtrooper.cpp#L425). disarm implemented. N08 An unarmed officer may still retain the current enemy.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_CheckSurrender`](../../references/OpenJK/code/game/NPC_behavior.cpp#L1573) → unassigned. disarm open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_CheckSurrender`](../../references/OpenJK/codemp/game/NPC_behavior.c#L1363) → unassigned. disarm open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.transfer

transfer — Hand a squad maneuver to a different member

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`ST_TransferMoveGoal`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1584) → [`jkxNPC::TransferMoveGoal`](../../src/game/jkx/ai/Squad.cpp#L355). transfer implemented. N16 Reservation ownership follows the maneuver.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`ST_TransferMoveGoal`](../../references/OpenJK/code/game/AI_Stormtrooper.cpp#L1704) → unassigned. transfer open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`ST_TransferMoveGoal`](../../references/OpenJK/codemp/game/NPC_AI_Stormtrooper.c#L1631) → unassigned. transfer open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.wander

edge — Choose a wandering waypoint edge

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_BSWander`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1208) → [`RandomWaypointEdge`](../../src/game/jkx/ai/Waypoints.cpp#L181). edge implemented. N06 Edge choice remains separate from path execution.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSWander`](../../references/OpenJK/code/game/NPC_behavior.cpp#L1256) → unassigned. edge open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSWander`](../../references/OpenJK/codemp/game/NPC_behavior.c#L1215) → unassigned. edge open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.weapon-recovery

find — Find a recoverable weapon · travel — Update the weapon goal

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_SearchForWeapons`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2813), [`NPC_CheckGetNewWeapon`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2885) → [`jkxNPC::UpdateWeaponGoal`](../../src/game/jkx/ai/NPC.cpp#L3045). find implemented, travel implemented. N08 Eligibility and travel have different owners.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_SearchForWeapons`](../../references/OpenJK/code/game/NPC_combat.cpp#L3124), [`NPC_CheckGetNewWeapon`](../../references/OpenJK/code/game/NPC_combat.cpp#L3189) → unassigned. find open, travel open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_SearchForWeapons`](../../references/OpenJK/codemp/game/NPC_combat.c#L2947), [`NPC_CheckGetNewWeapon`](../../references/OpenJK/codemp/game/NPC_combat.c#L3020) → unassigned. find open, travel open. Review the retail caller and variant-specific rules before assigning credit.

### Player evidence

[Back to subsystems](#subsystems) · 11 registered

#### player.air-move

integrate — Integrate airborne velocity after movement requests

- [JK2SP](jkx-player-source-inventory.md) · native · [`PM_AirMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1735) → [`idPhysics_Player::AirMove`](../../src/game/physics/Physics_Player.cpp#L750). integrate implemented. P02 uses Q4 contacts and command axes.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_AirMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1480) → [`idPhysics_Player::AirMove`](../../src/game/physics/Physics_Player.cpp#L750). integrate implemented. The native player physics integrates the command. No credit for separate Force eligibility.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_AirMove`](../../references/OpenJK/code/game/bg_pmove.cpp#L2867) → unassigned. integrate open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_AirMove`](../../references/OpenJK/codemp/game/bg_pmove.c#L3037) → unassigned. integrate open. Review the retail caller and variant-specific rules before assigning credit.

#### player.command-scale

native — Normalize movement command magnitude

- [JK2SP](jkx-player-source-inventory.md) · unresolved · [`PM_CmdScale`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L382) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_CmdScale`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L370) → [`idPhysics_Player::CmdScale`](../../src/game/physics/Physics_Player.cpp#L66). native implemented. The JK2MP semantic review delegates this operation to Q4.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_CmdScale`](../../references/OpenJK/code/game/bg_pmove.cpp#L763) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_CmdScale`](../../references/OpenJK/codemp/game/bg_pmove.c#L1168) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.

#### player.duck

native — Check crouch and standing headroom

- [JK2SP](jkx-player-source-inventory.md) · unresolved · [`PM_CheckDuck`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3443) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_CheckDuck`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2387) → [`idPhysics_Player::CheckDuck`](../../src/game/physics/Physics_Player.cpp#L1250). native implemented. The JK2MP semantic review delegates this operation to Q4.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_CheckDuck`](../../references/OpenJK/code/game/bg_pmove.cpp#L5684) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_CheckDuck`](../../references/OpenJK/codemp/game/bg_pmove.c#L4410) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.

#### player.force-jump

ascent — Extend held ascent at the selected rank · restrictions — Apply variant-specific eligibility and interruption rules

- [JK2SP](jkx-sp-parity.md#player-force-jump-and-elevated-landing) · specialized · [`PM_CheckJump`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L600) → [`ExtendForceJump`](../../src/game/jkx/gamesys/ForceJump.inl#L79). ascent implemented, restrictions partial. Pit measured four rank heights. Audit the remaining interruption cases separately. [Fixture](../../tools/tests/force_jump_runtime.py) [ascent recorded · 20583a745](jkx-sp-parity.md#player-force-jump-and-elevated-landing)
- [JK2MP](jkx-jk2mp-crosswalk.md#gameplay-implications) · specialized · [`PM_CheckJump`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L630) → [`jkxMultiplayerPlayer::CheckGroundJump`](../../src/game/jkx/mp/Player.cpp#L714). ascent implemented, restrictions partial. Server and owner exercised ranks 1–3. Mode restrictions remain open. [Fixture](../../tools/tests/jkx_mp_prediction.py) [ascent recorded · 2553c3136](jkx-mp-parity.md#ranked-saber-flight-and-held-jump)
- [JK3SP](jkx-player-source-inventory.md#four-way-source-candidates) · unresolved · [`PM_CheckJump`](../../references/OpenJK/code/game/bg_pmove.cpp#L1062) → unassigned. ascent open, restrictions open. Compare Academy acrobatics and jump gates.
- [JK3MP](jkx-player-source-inventory.md#four-way-source-candidates) · unresolved · [`PM_CheckJump`](../../references/OpenJK/codemp/game/bg_pmove.c#L1757) → unassigned. ascent open, restrictions open. Review prediction and vehicle restrictions.

#### player.move-timers

native — Advance physics timers separately from weapon deadlines

- [JK2SP](jkx-player-source-inventory.md) · unresolved · [`PM_DropTimers`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L8459) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_DropTimers`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L3754) → [`idPhysics_Player::DropTimers`](../../src/game/physics/Physics_Player.cpp#L1623). native implemented. The JK2MP semantic review delegates this operation to Q4.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_DropTimers`](../../references/OpenJK/code/game/bg_pmove.cpp#L14320) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_DropTimers`](../../references/OpenJK/codemp/game/bg_pmove.c#L7769) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.

#### player.roll

admit — Check pose and camera before rolling · clear — Test the hull and drop · enemy — Match the live opponent clearance exception

- [JK2SP](jkx-sp-parity.md#roll-admission-p04) · specialized · [`PM_TryRoll`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2370) → [`TryRoll`](../../src/game/jkx/gamesys/Roll.inl#L1). admit implemented, clear implemented, enemy open. P04 shares a 192-unit sweep and 256-unit drop check across running and landing. The enemy bypass is open.
- [JK2MP](jkx-player-source-inventory.md) · unresolved · [`PM_TryRoll`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1820) → unassigned. admit open, clear open, enemy open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_TryRoll`](../../references/OpenJK/code/game/bg_pmove.cpp#L3782) → unassigned. admit open, clear open, enemy open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_TryRoll`](../../references/OpenJK/codemp/game/bg_pmove.c#L3567) → unassigned. admit open, clear open, enemy open. Review the retail caller and variant-specific rules before assigning credit.

#### player.stride

cycle — Advance the stride cycle · audio — Match footstep cadence in every movement state

- [JK2SP](jkx-player-source-inventory.md) · native · [`PM_Footsteps`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4862) → [`idPlayer::BobCycle`](../../src/game/Player.cpp#L10868). cycle implemented, audio open. P06 separates stride from leg clips and AI hearing. An alert does not establish audible timing.
- [JK2MP](jkx-player-source-inventory.md) · unresolved · [`PM_Footsteps`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2530) → unassigned. cycle open, audio open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_Footsteps`](../../references/OpenJK/code/game/bg_pmove.cpp#L7931) → unassigned. cycle open, audio open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_Footsteps`](../../references/OpenJK/codemp/game/bg_pmove.c#L5179) → unassigned. cycle open, audio open. Review the retail caller and variant-specific rules before assigning credit.

#### player.touchdown

impact — Handle landing impact · pose — Recover the grounded animation

- [JK2SP](jkx-player-source-inventory.md) · native · [`PM_CrashLand`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2514) → [`idPlayer::CrashLand`](../../src/game/Player.cpp#L10656). impact implemented, pose implemented. P05 splits fall damage and LandFromJump. Pit returned to a ground gait on all five shelves. [pose recorded · 20583a745](jkx-sp-parity.md#player-force-jump-and-elevated-landing)
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_CrashLand`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1896) → [`idPlayer::CrashLand`](../../src/game/Player.cpp#L10656). impact implemented, pose open. Q4 handles impact. MP roll and animation thresholds require comparison.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_CrashLand`](../../references/OpenJK/code/game/bg_pmove.cpp#L3967) → unassigned. impact open, pose open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_CrashLand`](../../references/OpenJK/codemp/game/bg_pmove.c#L3701) → unassigned. impact open, pose open. Review the retail caller and variant-specific rules before assigning credit.

#### player.view-input

native — Consume view input under native angle constraints

- [JK2SP](jkx-player-source-inventory.md) · unresolved · [`PM_UpdateViewAngles`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L400) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_UpdateViewAngles`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L3789) → [`idPlayer::UpdateViewAngles`](../../src/game/Player.cpp#L11154). native implemented. The JK2MP semantic review delegates this operation to Q4.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_UpdateViewAngles`](../../references/OpenJK/code/game/bg_pangles.cpp#L1371) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_UpdateViewAngles`](../../references/OpenJK/codemp/game/bg_pmove.c#L7827) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.

#### player.walk-move

integrate — Integrate ground movement and step across obstacles

- [JK2SP](jkx-player-source-inventory.md) · native · [`PM_WalkMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1854) → [`idPhysics_Player::WalkMove`](../../src/game/physics/Physics_Player.cpp#L796). integrate implemented. P02 uses Q4 contacts and command axes.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_WalkMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1555) → [`idPhysics_Player::WalkMove`](../../src/game/physics/Physics_Player.cpp#L796). integrate implemented. The native player physics integrates the command. No credit for separate Force eligibility.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_WalkMove`](../../references/OpenJK/code/game/bg_pmove.cpp#L3058) → unassigned. integrate open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_WalkMove`](../../references/OpenJK/codemp/game/bg_pmove.c#L3274) → unassigned. integrate open. Review the retail caller and variant-specific rules before assigning credit.

#### player.wall-slowfall

gate — Require more than 500 ms left on either wall run

- [JK2SP](jkx-player-source-inventory.md) · N/A. The dedicated MP slow-fall gate is outside campaign movement.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PM_DoSlowFall`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L162) → [`jkxMultiplayerPlayer::DoSlowFall`](../../src/game/jkx/mp/Player.cpp#L642). gate implemented. Exactly 500 ms is outside the qualifying interval.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_CheckJump`](../../references/OpenJK/code/game/bg_pmove.cpp#L1062) → unassigned. gate open. Academy campaign movement sets PMF_SLOW_MO_FALL during acrobatics. Check whether wall runs use the same remaining-time gate as MP.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_DoSlowFall`](../../references/OpenJK/codemp/game/bg_pmove.c#L336) → unassigned. gate open. Review the retail caller and variant-specific rules before assigning credit.

### Presentation evidence

[Back to subsystems](#subsystems) · 9 registered

#### presentation.datapad

pages — Browse mission, weapons and Force pages · fourth — Show the title-specific fourth page

- [JK2SP](jkx-presentation-source-inventory.md) · specialized · [`CG_DrawDataPadHUD`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L824) → [`jkxDatapad::HandleDatapadInput`](../../src/game/jkx/sp/hud/Datapad.cpp#L167). pages implemented, fourth implemented. C03 includes the Outcast Inventory page and edge-triggered input.
- [JK2MP](jkx-presentation-source-inventory.md) · N/A. The campaign datapad is absent from the MP match interface.
- [JK3SP](jkx-sp-parity.md#academy-classic-datapad) · specialized · [`CG_DrawDataPadHUD`](../../references/OpenJK/code/cgame/cg_draw.cpp#L1966) → [`jkxDatapad::HandleDatapadInput`](../../src/game/jkx/sp/hud/Datapad.cpp#L167). pages implemented, fourth blocked. Yavin captures cover three pages. Moves awaits dual-saber and staff demonstrations. [pages recorded · 20583a745](jkx-sp-parity.md#academy-classic-datapad)
- [JK3MP](jkx-presentation-source-inventory.md) · N/A. The campaign datapad is absent from the MP match interface.

#### presentation.dials

gauges — Draw graphical health and Force meters · timing — Match warning and animation timing

- [JK2SP](jkx-presentation-source-inventory.md) · specialized · [`CG_DrawStats`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1209) → [`jkxClassicHud::DrawHUDJK2`](../../src/game/jkx/hud/ClassicHudJK2.cpp#L187). gauges implemented, timing open. C01 samples gameplay values for the Classic dials. [gauges recorded · 20583a745](jkx-sp-parity.md#classic-hud-qualification-on-12-december-2026)
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`CG_DrawStats`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L1563) → [`jkxClassicHud::DrawHUDJK2`](../../src/game/jkx/hud/ClassicHudJK2.cpp#L187). gauges implemented, timing open. The FFA test compared 44 health and 17 Force samples. [gauges recorded · 2553c3136](jkx-mp-parity.md#loopback-evidence-december-13-2026)
- [JK3SP](jkx-sp-parity.md#academy-graphical-hud) · specialized · [`CG_DrawStats`](../../references/OpenJK/code/cgame/cg_draw.cpp#L2348) → [`jkxClassicHud::DrawHUDJK3`](../../src/game/jkx/hud/ClassicHudJK3.cpp#L235). gauges implemented, timing open. Academy uses signed rectangles and four ticks per gauge. [gauges recorded · 20583a745](jkx-sp-parity.md#academy-graphical-hud)
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawStats`](../../references/OpenJK/codemp/cgame/cg_draw.c#L2781) → unassigned. gauges open, timing open. Review the retail caller and variant-specific rules before assigning credit.

#### presentation.goggles

ownership — Check goggles ownership · empty — Stop illumination at battery depletion

- [JK2SP](jkx-presentation-source-inventory.md) · specialized · [`CG_ToggleLAGoggles`](../../references/OpenJK/codeJK2/cgame/cg_consolecmds.cpp#L145), [`CG_DrawBatteryCharge`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L715) → [`idPlayerView::UpdateGogglesBattery`](../../src/game/jkx/gamesys/LightAmpGoggles.inl#L2). ownership implemented, empty implemented. C04 Battery units and drain timestamps have separate meanings.
- [JK2MP](jkx-presentation-source-inventory.md) · N/A. The campaign item interface is separate from MP holdable commands.
- [JK3SP](jkx-presentation-source-inventory.md) · unresolved · [`CG_ToggleLAGoggles`](../../references/OpenJK/code/cgame/cg_consolecmds.cpp#L157), [`CG_DrawBatteryCharge`](../../references/OpenJK/code/cgame/cg_draw.cpp#L1624) → unassigned. ownership open, empty open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-presentation-source-inventory.md) · N/A. The scoped campaign interaction is outside the Academy multiplayer match interface.

#### presentation.impact

decal — Place a decal along the impact normal

- [JK2SP](jkx-presentation-source-inventory.md) · native · [`CG_ImpactMark`](../../references/OpenJK/codeJK2/cgame/cg_marks.cpp#L131) → [`ProjectWeaponMark`](../../src/game/jkx/weapon/WeaponFire.cpp#L500). decal implemented. C05 Surface eligibility precedes native decal lifetime.
- [JK2MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_ImpactMark`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_marks.c#L110) → unassigned. decal open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-presentation-source-inventory.md) · unresolved · [`CG_ImpactMark`](../../references/OpenJK/code/cgame/cg_marks.cpp#L133) → unassigned. decal open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_ImpactMark`](../../references/OpenJK/codemp/cgame/cg_marks.c#L131) → unassigned. decal open. Review the retail caller and variant-specific rules before assigning credit.

#### presentation.lagometer

stats — Show native connection statistics · graph — Draw the retail sample history

- [JK2SP](jkx-presentation-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`CG_DrawLagometer`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2354) → [`jkxClassicMatchHud::DrawMatch`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L152). stats implemented, graph missing. Native text ping and loss are available. The historical graph is missing.
- [JK3SP](jkx-presentation-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawLagometer`](../../references/OpenJK/codemp/cgame/cg_draw.c#L4297) → unassigned. stats open, graph open. Review the retail caller and variant-specific rules before assigning credit.

#### presentation.loading

screen — Reproduce the retail loading presentation

- [JK2SP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawInformation`](../../references/OpenJK/codeJK2/cgame/cg_info.cpp#L385) → unassigned. screen open. CX07 covers only the gameplay HUD boundary. Loading presentation remains unresolved.
- [JK2MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawInformation`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_info.c#L101) → unassigned. screen open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawInformation`](../../references/OpenJK/code/cgame/cg_info.cpp#L795) → unassigned. screen open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawInformation`](../../references/OpenJK/codemp/cgame/cg_info.c#L131) → unassigned. screen open. Review the retail caller and variant-specific rules before assigning credit.

#### presentation.match-board

rows — Draw local scores and spectator rows · awards — Show retail tournament awards

- [JK2SP](jkx-presentation-source-inventory.md) · N/A. This check concerns multiplayer session rules only.
- [JK2MP](jkx-presentation-source-inventory.md) · native · [`CG_DrawScoreboard`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3415) → [`jkxClassicMatchHud::DrawScoreboard`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L270). rows implemented, awards missing. FFA showed tied standings and local highlighting. Late Duel join produced a spectator row. [rows recorded · 2553c3136](jkx-mp-parity.md#loopback-evidence-december-13-2026)
- [JK3SP](jkx-presentation-source-inventory.md) · N/A. This check concerns multiplayer session rules only.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawScoreboard`](../../references/OpenJK/codemp/cgame/cg_draw.c#L6653) → unassigned. rows open, awards open. Review the retail caller and variant-specific rules before assigning credit.

#### presentation.picture

draw — Draw a material in the supplied screen rectangle

- [JK2SP](jkx-presentation-source-inventory.md) · native · [`CG_DrawPic`](../../references/OpenJK/codeJK2/cgame/cg_drawtools.cpp#L64) → [`jkxClassicHud::ClassicPic`](../../src/game/jkx/hud/ClassicHud.cpp#L14). draw implemented. CX01 This compares primitive drawing only. Font metrics need separate review.
- [JK2MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawPic`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_drawtools.c#L133) → unassigned. draw open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawPic`](../../references/OpenJK/code/cgame/cg_drawtools.cpp#L100) → unassigned. draw open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawPic`](../../references/OpenJK/codemp/cgame/cg_drawtools.c#L143) → unassigned. draw open. Review the retail caller and variant-specific rules before assigning credit.

#### presentation.reticle

project — Project a world-space trace to the screen · color — Classify the target independently of projection

- [JK2SP](jkx-presentation-source-inventory.md) · specialized · [`CG_ScanForCrosshairEntity`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1684), [`CG_DrawCrosshair`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1318) → [`idPlayer::DrawReticle`](../../src/game/jkx/gamesys/Crosshair.inl#L43). project implemented, color implemented. C02 The drawing path uses separate projection and color decisions.
- [JK2MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_ScanForCrosshairEntity`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3042), [`CG_DrawCrosshair`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2567) → unassigned. project open, color open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-presentation-source-inventory.md) · unresolved · [`CG_ScanForCrosshairEntity`](../../references/OpenJK/code/cgame/cg_draw.cpp#L2924), [`CG_DrawCrosshair`](../../references/OpenJK/code/cgame/cg_draw.cpp#L2544) → unassigned. project open, color open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_ScanForCrosshairEntity`](../../references/OpenJK/codemp/cgame/cg_draw.c#L6080), [`CG_DrawCrosshair`](../../references/OpenJK/codemp/cgame/cg_draw.c#L4906) → unassigned. project open, color open. Review the retail caller and variant-specific rules before assigning credit.

### Saber evidence

[Back to subsystems](#subsystems) · 35 registered

#### saber.accumulate

victim — Combine samples per victim in one damage pass

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`WP_SaberDamageAdd`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L957) → [`AddSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp#L616). victim implemented. M028 Keep the first valid hit location distinct from the critical location. [victim recorded · 20583a745](jkx-sp-parity.md#galak-mech-shield-and-saber-contact)
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`CheckSaberDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1011) → unassigned. victim open. MP calls G_Damage on contact. Compare repeated samples and per-target limits with campaign accumulation.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberDamageAdd`](../../references/OpenJK/code/game/wp_saber.cpp#L1713) → unassigned. victim open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberDamageAdd`](../../references/OpenJK/codemp/game/w_saber.c#L3507) → unassigned. victim open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.blade-history

history — Reset previous blade endpoints at discontinuities

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`WP_SaberUpdateOldBladeData`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L535) → [`jkxSaberMoveController::ClearBladeHistory`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1462). history implemented. M024 The old endpoints belong to the wielder, separate from the guard volume.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberPositionUpdate`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L2042) → unassigned. history open. Check pose discontinuities against the MP socket update.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberUpdateOldBladeData`](../../references/OpenJK/code/game/wp_saber.cpp#L1042) → unassigned. history open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberPositionUpdate`](../../references/OpenJK/codemp/game/w_saber.c#L8091) → unassigned. history open. Check pose discontinuities against the MP socket update.

#### saber.bolt-guard

bolt — Map incoming missiles to defensive moves

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`WP_MissileBlockForBlock`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4580) → [`jkxWeaponSaber::GuardBolt`](../../src/game/jkx/weapon/WeaponSaber.cpp#L644). bolt implemented. M053 Projectile and melee guard identities require separate decisions.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`WP_MissileBlockForBlock`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L2462) → unassigned. bolt open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_MissileBlockForBlock`](../../references/OpenJK/code/game/wp_saber.cpp#L7244) → unassigned. bolt open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`WP_MissileBlockForBlock`](../../references/OpenJK/codemp/game/w_saber.c#L9110) → unassigned. bolt open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.broken-response

reaction — Map the defending quadrant to its broken response

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`PM_BrokenParryForParry`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L774) → [`BrokenParryForParry`](../../src/game/jkx/weapon/SaberMoveData.h#L282). reaction implemented. M021 The parry mapping is distinct from an attacking bounce.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PM_BrokenParryForParry`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L830) → [`BrokenParryForParry`](../../src/game/jkx/weapon/SaberMoveData.h#L282). reaction partial. Retail MP uses top for the upper guard. Shared selection may also return bottom.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_BrokenParryForParry`](../../references/OpenJK/code/game/bg_panimate.cpp#L1729) → unassigned. reaction open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_BrokenParryForParry`](../../references/OpenJK/codemp/game/bg_saber.c#L1537) → unassigned. reaction open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.broken-state

predicate — Recognize the broken parry range

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`PM_SaberInBrokenParry`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L678) → [`SaberInBrokenParry`](../../src/game/jkx/weapon/SaberMoveData.h#L203). predicate implemented. M020 The controller consults the move table.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PM_SaberInBrokenParry`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L820) → [`SaberInBrokenParry`](../../src/game/jkx/weapon/SaberMoveData.h#L203). predicate partial. JKX includes V1 as well as H1. MP consumer reachability remains open.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberInBrokenParry`](../../references/OpenJK/code/game/bg_panimate.cpp#L1414) → unassigned. predicate open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberInBrokenParry`](../../references/OpenJK/codemp/game/bg_saber.c#L1523) → unassigned. predicate open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.catch

catch — Apply the correct attack recovery deadline on catch

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`WP_SaberCatch`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4233) → [`jkxWeaponSaber::ClearThrow`](../../src/game/jkx/weapon/WeaponSaber.cpp#L984). catch implemented. M048 SP preserves the weapon timer. A 4832 ms catch allowed the next start at 4848 ms. [catch recorded · 20583a745](jkx-sp-parity.md#catch-recovery-and-mid-contact-steering)
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`saberBackToOwner`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1744) → [`jkxMultiplayerPlayer::RunSaberThrow`](../../src/game/jkx/mp/Player.cpp#L793). catch implemented. Catch at 9424 ms retained the MP cooldown until 9724 ms. SP permits the next cut sooner. [catch recorded · 2553c3136](jkx-mp-parity.md#jk2mp-thrown-saber-qualification)
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberCatch`](../../references/OpenJK/code/game/wp_saber.cpp#L6835) → unassigned. catch open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`saberBackToOwner`](../../references/OpenJK/codemp/game/w_saber.c#L6927) → unassigned. catch open. Compare the MP recovery deadline with SP catch behavior.

#### saber.clash

feedback — Present a confirmed clash independently of the chosen guard animation · visibility — Match retail visibility and timing

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`CG_SaberClashFlare`](../../references/OpenJK/codeJK2/cgame/cg_view.cpp#L1511) → [`BladeClashEffect`](../../src/game/jkx/weapon/SaberPresentation.cpp#L472). feedback implemented, visibility open. M059 Reciprocal sweeps of one pair share an effect.
- [JK2MP](jkx-mp-parity.md#clash-effect-qualification) · specialized · [`CG_SaberClashFlare`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2764) → [`BladeClashEffect`](../../src/game/jkx/weapon/SaberPresentation.cpp#L472). feedback implemented, visibility open. Mutual cuts produced matching event identities and positions. The flare visibility comparison is still open. [feedback recorded · 2553c3136](jkx-mp-parity.md#clash-effect-qualification)
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`CG_SaberClashFlare`](../../references/OpenJK/code/cgame/cg_view.cpp#L1520) → unassigned. feedback open, visibility open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`CG_SaberClashFlare`](../../references/OpenJK/codemp/cgame/cg_draw.c#L5339) → unassigned. feedback open, visibility open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.contact

damage — Apply a held blade hit to a player · timing — Match all damage and reaction windows

- [JK2SP](jkx-sp-parity.md#player-saber-contact-in-pit) · common · [`WP_SaberDamageTrace`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2517), [`WP_SaberApplyDamage`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L746) → [`jkxSaberMoveController::ResolveContacts`](../../src/game/jkx/weapon/SaberMoveController.cpp#L3278). damage implemented, timing partial. Pit recorded player health losses. Shared damage delivery leaves window parity separate. [damage recorded · 20583a745](jkx-sp-parity.md#player-saber-contact-in-pit)
- [JK2MP](jkx-jk2mp-crosswalk.md#gameplay-implications) · common · [`CheckSaberDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1011) → [`jkxSaberMoveController::ResolveContacts`](../../src/game/jkx/weapon/SaberMoveController.cpp#L3278). damage implemented, timing partial. Server and victim both reached 74 HP. Speculative reactions can precede correction. [damage recorded · 2553c3136](jkx-mp-parity.md#free-for-all-saber-contact)
- [JK3SP](jkx-saber-source-inventory.md#four-way-source-candidates) · unresolved · [`WP_SaberDamageTrace`](../../references/OpenJK/code/game/wp_saber.cpp#L4499), [`WP_SaberApplyDamage`](../../references/OpenJK/code/game/wp_saber.cpp#L1326) → unassigned. damage open, timing open. Separate dual and staff contact rules from single saber evidence.
- [JK3MP](jkx-saber-source-inventory.md#four-way-source-candidates) · unresolved · [`CheckSaberDamage`](../../references/OpenJK/codemp/game/w_saber.c#L3835) → unassigned. damage open, timing open. Review authoritative multi-blade contact and prediction.

#### saber.deflect

angle — Choose a deflection from the blade directions

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`WP_GetSaberDeflectionAngle`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L588) → [`DeflectionMove`](../../src/game/jkx/weapon/SaberMoveData.h#L208). angle implemented. M030 The angular decision precedes binding the recoil move.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`CheckSaberDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1011) → unassigned. angle open. Trace the MP block response to determine whether blade angle affects the reaction.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_GetSaberDeflectionAngle`](../../references/OpenJK/code/game/wp_saber.cpp#L1116) → unassigned. angle open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`WP_GetSaberDeflectionAngle`](../../references/OpenJK/codemp/game/w_saber.c#L1931) → unassigned. angle open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.depth

depth — Recover body intervals for contact depth

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`WP_SaberDamageForTrace`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1453) → [`TraceSaberBody`](../../src/game/jkx/weapon/SaberModelTrace.h#L6). depth implemented. M027 The posed-body query supplies the victim contribution.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`CheckSaberDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1011) → unassigned. depth open. Confirm the MP damage rule before applying any SP contact-depth assumption.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberDamageForTrace`](../../references/OpenJK/code/game/wp_saber.cpp#L2447) → unassigned. depth open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`CheckSaberDamage`](../../references/OpenJK/codemp/game/w_saber.c#L3835) → unassigned. depth open. Confirm the MP damage rule before applying any SP contact-depth assumption.

#### saber.direction

direction — Select the requested directional cut · neutral — Resolve the neutral fallback quadrant

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`PM_SaberMoveQuadrantForMovement`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6059), [`PM_SaberAttackForMovement`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1408) → [`jkxWeaponSaber::AdvanceSaberAttack`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2397). direction implemented, neutral open. M004 The SP replay advanced all seven directions. [direction recorded · 20583a745](jkx-sp-parity.md#held-saber-lock-and-flight-qualification-2026-12-07)
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PM_SaberMoveQuadrantForMovement`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L478), [`PM_SaberAttackForMovement`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L1022) → [`SaberStrikeDirection`](../../src/game/jkx/weapon/SaberSweep.h#L146). direction implemented, neutral partial. Directional signs agree. A left-ending neutral fallback still needs a caller check.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberMoveQuadrantForMovement`](../../references/OpenJK/code/game/bg_pmove.cpp#L9838), [`PM_SaberAttackForMovement`](../../references/OpenJK/code/game/bg_panimate.cpp#L3423) → unassigned. direction open, neutral open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberMoveQuadrantForMovement`](../../references/OpenJK/codemp/game/bg_saber.c#L653), [`PM_SaberAttackForMovement`](../../references/OpenJK/codemp/game/bg_saber.c#L2182) → unassigned. direction open, neutral open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.flight-guard

guard — Gate thrown saber defense on rank, facing and cooldown · exceptions — Check all mode exceptions

- [JK2SP](jkx-saber-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`WP_SaberCanBlock`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L2690) → [`jkxMultiplayerPlayer::BlockThrownSaber`](../../src/game/jkx/mp/Player.cpp#L933). guard implemented, exceptions partial. The MP guard handles thrown blades. Missile counters need a separate comparison.
- [JK3SP](jkx-saber-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberCanBlock`](../../references/OpenJK/codemp/game/w_saber.c#L9282) → unassigned. guard open, exceptions open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.flight-hit

hit — Damage a moving player on outbound and returning contact · order — Resolve several recipients in retail order

- [JK2SP](jkx-saber-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK2MP](jkx-mp-parity.md#crossing-targets-in-pit-mp) · specialized · [`saberCheckRadiusDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1560), [`CheckThrownSaberDamaged`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1402) → [`jkxMultiplayerPlayer::CheckThrownSaberDamage`](../../src/game/jkx/mp/Player.cpp#L938). hit implemented, order open. Both crossing runs delivered a single 30-point hit. Multi-target order is open. [hit recorded · 2553c3136](jkx-mp-parity.md#crossing-targets-in-pit-mp)
- [JK3SP](jkx-saber-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`saberCheckRadiusDamage`](../../references/OpenJK/codemp/game/w_saber.c#L6096), [`CheckThrownSaberDamaged`](../../references/OpenJK/codemp/game/w_saber.c#L5858) → unassigned. hit open, order open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.flight-steering

steer — Steer a ranked MP throw · release — Turn back toward the owner

- [JK2SP](jkx-saber-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK2MP](jkx-mp-parity.md#jk2mp-thrown-saber-qualification) · specialized · [`saberFirstThrown`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1903), [`saberMoveBack`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1598) → [`jkxMultiplayerPlayer::RunSaberThrow`](../../src/game/jkx/mp/Player.cpp#L793). steer implemented, release implemented. The server and owner agreed on all four outbound steering ticks and the return deadline. [steer recorded, release recorded · 2553c3136](jkx-mp-parity.md#jk2mp-thrown-saber-qualification)
- [JK3SP](jkx-saber-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`saberFirstThrown`](../../references/OpenJK/codemp/game/w_saber.c#L7127), [`saberMoveBack`](../../references/OpenJK/codemp/game/w_saber.c#L6134) → unassigned. steer open, release open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.flip

choose — Choose an aerial slash or stab · damage — Match the strike window against a moving target

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`PM_SaberFlipOverAttackMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1355) → [`FlipOverAttack`](../../src/game/jkx/weapon/SaberOffense.h#L33). choose implemented, damage open. M009 separates attack selection and velocity from Jedi tactics.
- [JK2MP](jkx-saber-source-inventory.md) · specialized · [`PM_SaberFlipOverAttackMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L887) → [`jkxWeaponSaber::SelectSpecial`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2212). choose implemented, damage open. The slash and stab reached Z 293.14 after 496 ms. Moving-target damage remains open. [choose recorded · 2553c3136](jkx-mp-parity.md#jk2mp-aerial-attacks)
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberFlipOverAttackMove`](../../references/OpenJK/code/game/bg_panimate.cpp#L2845) → unassigned. choose open, damage open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberFlipOverAttackMove`](../../references/OpenJK/codemp/game/bg_saber.c#L1597) → unassigned. choose open, damage open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.guard-clip

clip — Represent guarding with a collision volume

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberInitBladeData`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L406) → unassigned. clip open. Verify guard lifetime independently of MP.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`WP_SaberInitBladeData`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L81) → [`jkxSaberMoveController::UpdateGuardClip`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1624). clip implemented. Q4 guard clip replaces the hidden server entity. No credit for parry decisions.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberInitBladeData`](../../references/OpenJK/code/game/wp_saber.cpp#L838) → unassigned. clip open. Review per-blade guard lifetime.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberInitBladeData`](../../references/OpenJK/codemp/game/w_saber.c#L580) → unassigned. clip open. Review replicated guard ownership.

#### saber.input

start — Accept attack input · chain — Apply the full set of chain restrictions

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`PM_WeaponLightsaber`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6704) → [`jkxWeaponSaber::AdvanceSaberAttack`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2397). start implemented, chain partial. M001 Player and NPC requests feed the same move controller.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PM_WeaponLightsaber`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L1143) → [`jkxWeaponSaber::AdvanceSaberAttack`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2397). start implemented, chain partial. Held and released inputs reach the controller. Chain gating requires review.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_WeaponLightsaber`](../../references/OpenJK/code/game/bg_pmove.cpp#L11916) → unassigned. start open, chain open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_WeaponLightsaber`](../../references/OpenJK/codemp/game/bg_saber.c#L2777) → unassigned. start open, chain open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.intercept

sweep — Check opposed blade sweeps before body reactions

- [JK2SP](jkx-saber-source-inventory.md) · native · [`WP_SabersIntersect`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1032) → [`SaberIntercepts`](../../src/game/jkx/weapon/SaberSweep.h#L49). sweep implemented. M025 Native geometry supplies closest points and moving triangle checks.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`CheckSaberDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1011) → unassigned. sweep open. Check how the MP trace orders opposing blades and body hits during interpolation.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SabersIntersect`](../../references/OpenJK/code/game/wp_saber.cpp#L1796) → unassigned. sweep open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`WP_SabersIntersect`](../../references/OpenJK/codemp/game/w_saber.c#L2830) → unassigned. sweep open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.knockdown

fall — Resolve the knockdown following a broken parry

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`WP_BrokenParryKnockDown`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2483) → [`ParryKnockdown`](../../src/game/jkx/weapon/SaberMoveData.h#L315). fall implemented. M032 The decision is separate from the knockdown clip.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`CheckSaberDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1011) → unassigned. fall open. Check whether the MP guard break can request the SP knockdown.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_BrokenParryKnockDown`](../../references/OpenJK/code/game/wp_saber.cpp#L4073) → unassigned. fall open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`CheckSaberDamage`](../../references/OpenJK/codemp/game/w_saber.c#L3835) → unassigned. fall open. Check whether the MP guard break can request the SP knockdown.

#### saber.leap-override

replace — Apply a hilt-specific forward attack · cancel — Honor a disabled forward attack

- [JK2SP](jkx-saber-source-inventory.md) · N/A. This responsibility concerns Academy hilt configuration.
- [JK2MP](jkx-saber-source-inventory.md) · N/A. This responsibility concerns Academy hilt configuration.
- [JK3SP](jkx-saber-source-inventory.md#forward-leap-selection-across-titles) · specialized · [`PM_SaberJumpForwardAttackMove`](../../references/OpenJK/code/game/bg_panimate.cpp#L2639) → unassigned. replace missing, cancel missing. Academy SP can replace the move or return LS_NONE before the staff and dual checks.
- [JK3MP](jkx-saber-source-inventory.md#forward-leap-selection-across-titles) · specialized · [`PM_SaberJumpAttackMove`](../../references/OpenJK/codemp/game/bg_saber.c#L1888) → unassigned. replace missing, cancel missing. Academy MP can replace the move or fall back to LS_A_T2B.

#### saber.liquid

suppress — Suppress held attacks while the blade socket is submerged

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`CG_CheckSaberInWater`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4373) → [`jkxJedi::ThinkNPC`](../../src/game/jkx/ai/Jedi.cpp#L5746). suppress implemented. M058 The Pit fixture extinguished the held blade in lava and restored it after draining. [suppress recorded · 20583a745](jkx-sp-parity.md#jedi-saber-immersion-in-pit)
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberPositionUpdate`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L2042) → unassigned. suppress open. Check the MP liquid predicate independently of the campaign rule.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`CG_CheckSaberInWater`](../../references/OpenJK/code/cgame/cg_players.cpp#L5933) → unassigned. suppress open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberPositionUpdate`](../../references/OpenJK/codemp/game/w_saber.c#L8091) → unassigned. suppress open. Check the MP liquid predicate independently of the campaign rule.

#### saber.lock-entry

admit — Admit a compatible blade lock · align — Match all orientation and clearance exceptions

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`WP_SabersCheckLock`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2078) → [`jkxSaberMoveController::BeginSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2481). admit implemented, align partial. Pit established paired lock entry and restored contest frames. [admit recorded · 20583a745](jkx-sp-parity.md#player-saber-contact-in-pit)
- [JK2MP](jkx-saber-source-inventory.md) · specialized · [`WP_SabersCheckLock`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L660) → [`SaberLockMode`](../../src/game/jkx/jk2mp/SaberContact.h#L272). admit implemented, align partial. The server admitted a top lock at 23,808 ms. Both clients followed BF2/BF1. [admit recorded · 2553c3136](jkx-mp-parity.md#jk2mp-paired-duel-contest)
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SabersCheckLock`](../../references/OpenJK/code/game/wp_saber.cpp#L3571) → unassigned. admit open, align open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`WP_SabersCheckLock`](../../references/OpenJK/codemp/game/w_saber.c#L1459) → unassigned. admit open, align open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.lock-pose

pose — Set the paired animation frame

- [JK2SP](jkx-saber-source-inventory.md) · native · [`PM_SetAnimFrame`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6109) → [`jkxSaberMoveController::ShowFrame`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2448). pose implemented. M036 Q4 animation channels apply the requested frame.
- [JK2MP](jkx-mp-parity.md#jk2mp-paired-duel-contest) · native · [`PM_SetAnimFrame`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L561) → [`jkxSaberMoveController::ShowFrame`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2448). pose implemented. Both peers followed BF2 and BF1 from frame 22 to 2. [pose recorded · 2553c3136](jkx-mp-parity.md#jk2mp-paired-duel-contest)
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SetAnimFrame`](../../references/OpenJK/code/game/bg_pmove.cpp#L9888) → unassigned. pose open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SetAnimFrame`](../../references/OpenJK/codemp/game/bg_saber.c#L841) → unassigned. pose open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.lock-pressure

tap — Advance the lock from contest input · sequence — Match every contest frame

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`PM_SaberLocked`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6426) → [`jkxSaberMoveController::UpdateSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2939). tap implemented, sequence partial. M038 SP restores the contest and its deterministic draw state. [tap recorded · 20583a745](jkx-sp-parity.md#player-saber-contact-in-pit)
- [JK2MP](jkx-mp-parity.md#jk2mp-paired-duel-contest) · specialized · [`PM_SaberLocked`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L699) → [`jkxSaberMoveController::UpdateSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2939). tap implemented, sequence partial. Contest input affects both participants. Exact progression remains partial. [tap recorded · 2553c3136](jkx-mp-parity.md#jk2mp-paired-duel-contest)
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberLocked`](../../references/OpenJK/code/game/bg_pmove.cpp#L10500) → unassigned. tap open, sequence open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberLocked`](../../references/OpenJK/codemp/game/bg_saber.c#L1343) → unassigned. tap open, sequence open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.lock-release

release — Release both fighters from a lock · interrupt — Match every interruption and loss

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`PM_SaberLockBreak`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6307) → [`jkxSaberMoveController::BreakSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2659). release implemented, interrupt partial. M041 A saved SP contest reproduced the winning tap.
- [JK2MP](jkx-mp-parity.md#tap-driven-lock-release-under-delay) · specialized · [`PM_SaberLockBreak`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L566) → [`jkxSaberMoveController::BreakSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2659). release implemented, interrupt partial. A delayed circular break played once per fighter. Other losses remain open. [release recorded · 2553c3136](jkx-mp-parity.md#tap-driven-lock-release-under-delay)
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberLockBreak`](../../references/OpenJK/code/game/bg_pmove.cpp#L10204) → unassigned. release open, interrupt open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberLockBreak`](../../references/OpenJK/codemp/game/bg_saber.c#L1183) → unassigned. release open, interrupt open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.lunge

lunge — Choose the fast crouching lunge and apply forward launch

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`PM_SaberLungeAttackMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1320) → [`jkxWeaponSaber::SelectSpecial`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2212). lunge implemented. M007 separates player selection and Jedi positional requests.
- [JK2MP](jkx-saber-source-inventory.md) · specialized · [`PM_SaberLungeAttackMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L973) → [`jkxWeaponSaber::SelectSpecial`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2212). lunge implemented. Server and owner selected BOTH_LUNGE2_B__T_ under impairment. [lunge recorded · 2553c3136](jkx-mp-parity.md#grounded-saber-special-movement)
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberLungeAttackMove`](../../references/OpenJK/code/game/bg_panimate.cpp#L2484) → unassigned. lunge open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberLungeAttackMove`](../../references/OpenJK/codemp/game/bg_saber.c#L1776) → unassigned. lunge open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.mp-ground-distance

range — Check ground within 32 units for MP aerial selection

- [JK2SP](jkx-saber-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_GroundDistance`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L1006) → [`jkxWeaponSaber::SelectSpecial`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2212). range implemented. The selector only requires the threshold. A full floor-distance calculation is unnecessary.
- [JK3SP](jkx-saber-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_GroundDistance`](../../references/OpenJK/codemp/game/bg_saber.c#L1936) → unassigned. range open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.mp-reach

rear — Trace the 128-unit rear client hull · front — Trace the 200-unit forward client hull

- [JK2SP](jkx-saber-source-inventory.md) · N/A. This row measures the MP client hull queries. SP target selection is separate.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PM_CanBackstab`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L860), [`PM_SomeoneInFront`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L947) → [`TraceSaberOpponent`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2199). rear implemented, front implemented. Both sweeps ignore the wielder and use yaw-only facing. The attack choice itself is separate.
- [JK3SP](jkx-saber-source-inventory.md) · N/A. Academy SP uses the campaign target selection path.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_CanBackstab`](../../references/OpenJK/codemp/game/bg_saber.c#L1565), [`PM_SomeoneInFront`](../../references/OpenJK/codemp/game/bg_saber.c#L1745) → unassigned. rear open, front open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.parry

guard — Apply a confirmed interception response

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`WP_SaberParry`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2452) → [`DecideGuards`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1917). guard implemented. M031 Predicted threat handling remains in Jedi decision code.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`CheckSaberDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1011) → unassigned. guard open. Separate guard contact from a predicted defensive request.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberParry`](../../references/OpenJK/code/game/wp_saber.cpp#L4029) → unassigned. guard open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`CheckSaberDamage`](../../references/OpenJK/codemp/game/w_saber.c#L3835) → unassigned. guard open. Separate guard contact from a predicted defensive request.

#### saber.playback

bind — Apply the move deadline, channel and blend · interrupt — Resolve all interrupt priorities

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`PM_SetSaberMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5716) → [`jkxSaberMoveController::SetSaberMove`](../../src/game/jkx/weapon/SaberMoveController.cpp#L105). bind implemented, interrupt partial. M002 The controller binds the requested clip on the actor.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PM_SetSaberMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L1706) → [`jkxSaberMoveController::SetSaberMove`](../../src/game/jkx/weapon/SaberMoveController.cpp#L105). bind implemented, interrupt partial. MP interruption precedence remains unverified.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SetSaberMove`](../../references/OpenJK/code/game/bg_pmove.cpp#L9170) → unassigned. bind open, interrupt open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SetSaberMove`](../../references/OpenJK/codemp/game/bg_saber.c#L3741) → unassigned. bind open, interrupt open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.return

exhaust — Drop the returning saber after exhausting its collision budget

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`WP_SaberReturn`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4281) → [`jkxJedi::UpdateThrownSaber`](../../src/game/jkx/ai/Jedi.cpp#L4445). exhaust implemented. M049 The wall fixture exhausted Desann’s return on contact 300. [exhaust recorded · 20583a745](jkx-sp-parity.md#returning-saber-against-a-solid-wall)
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`saberMoveBack`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1598) → unassigned. exhaust open. MP owner steering exists in retail. Confirm obstruction and exhaustion policy independently.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberReturn`](../../references/OpenJK/code/game/wp_saber.cpp#L6898) → unassigned. exhaust open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`saberMoveBack`](../../references/OpenJK/codemp/game/w_saber.c#L6134) → unassigned. exhaust open. MP owner steering exists in retail. Confirm obstruction and exhaustion policy independently.

#### saber.strong-leap

leap — Launch the strong overhead attack · moving — Match damage against a moving target

- [JK2SP](jkx-saber-source-inventory.md#forward-leap-selection-across-titles) · parameterized · [`PM_SaberJumpAttackMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1335) → [`StrongJumpAttack`](../../src/game/jkx/weapon/SaberOffense.h#L13). leap implemented, moving open. Ordinary strong leap uses 200 forward and 180 upward. Entry conditions need separate comparison.
- [JK2MP](jkx-saber-source-inventory.md#forward-leap-selection-across-titles) · specialized · [`PM_SaberJumpAttackMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L988) → [`jkxWeaponSaber::SelectSpecial`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2212). leap implemented, moving open. The client saw the strong leap reach Z 244.75. Launch sets forward 300 and vertical 280. [leap recorded · 2553c3136](jkx-mp-parity.md#jk2mp-aerial-attacks)
- [JK3SP](jkx-saber-source-inventory.md#forward-leap-selection-across-titles) · parameterized · [`PM_SaberJumpForwardAttackMove`](../../references/OpenJK/code/game/bg_panimate.cpp#L2639) → [`StrongJumpAttack`](../../src/game/jkx/weapon/SaberOffense.h#L13). leap implemented, moving open. Ordinary strong leap uses 200 forward and 180 upward. Entry conditions need separate comparison.
- [JK3MP](jkx-saber-source-inventory.md#forward-leap-selection-across-titles) · specialized · [`PM_SaberJumpAttackMove`](../../references/OpenJK/codemp/game/bg_saber.c#L1888) → unassigned. leap missing, moving open. The 300 forward and 280 upward launch belongs to the MP selector. Academy MP dispatch remains disabled.

#### saber.throw

launch — Launch an equipped saber · optics — Reject active optical zoom

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`WP_SaberLaunch`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4077) → [`jkxWeaponSaber::LaunchSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp#L753). launch implemented, optics implemented. M047 Clear vision allowed launch. Goggles retained the blade and 100 Force. [launch recorded, optics recorded · 20583a745](jkx-sp-parity.md#player-saber-launch-and-optics)
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`saberFirstThrown`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1903) → [`jkxMultiplayerPlayer::RunSaberThrow`](../../src/game/jkx/mp/Player.cpp#L793). launch implemented, optics open. Both peers launched at 8608 ms with 80 energy. Interrupted launches remain open. [launch recorded · 2553c3136](jkx-mp-parity.md#jk2mp-thrown-saber-qualification)
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberLaunch`](../../references/OpenJK/code/game/wp_saber.cpp#L6575) → unassigned. launch open, optics open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`saberFirstThrown`](../../references/OpenJK/codemp/game/w_saber.c#L7127) → unassigned. launch open, optics open. Check MP launch restrictions and optics.

#### saber.throw-target

seek — Rate candidates from the flying blade

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`WP_SaberFindEnemy`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3855) → [`ThrownSaberEnemy`](../../src/game/jkx/weapon/SaberBlade.h#L51). seek implemented. M052 The designated enemy can receive a close-range visibility exception.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`saberFirstThrown`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1903) → unassigned. seek open. Inspect MP steering before deciding whether SP automatic targeting applies.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberFindEnemy`](../../references/OpenJK/code/game/wp_saber.cpp#L6317) → unassigned. seek open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`saberFirstThrown`](../../references/OpenJK/codemp/game/w_saber.c#L7127) → unassigned. seek open. Inspect MP steering before deciding whether SP automatic targeting applies.

#### saber.transition

range — Recognize the inclusive transition move range

- [JK2SP](jkx-saber-source-inventory.md) · common · [`PM_SaberInTransition`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L626) → [`jkxSaberMoveController::Phase`](../../src/game/jkx/weapon/SaberMoveController.cpp#L369). range implemented. M018 maps move predicates to the controller phase.
- [JK2MP](jkx-jk2mp-crosswalk.md) · common · [`PM_SaberInTransition`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L542) → [`jkxSaberMoveController::Phase`](../../src/game/jkx/weapon/SaberMoveController.cpp#L369). range implemented. The MP comparison confirms the LS_T1_BR__R through LS_T1_BL__L range.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberInTransition`](../../references/OpenJK/code/game/bg_panimate.cpp#L1362) → unassigned. range open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberInTransition`](../../references/OpenJK/codemp/game/bg_panimate.c#L1622) → unassigned. range open. Review the retail caller and variant-specific rules before assigning credit.

### Systems evidence

[Back to subsystems](#subsystems) · 4 registered

#### systems.frame

tick — Dispatch entity simulation and queued events each frame

- [JK2SP](jkx-systems-source-inventory.md) · native · [`G_RunFrame`](../../references/OpenJK/codeJK2/game/g_main.cpp#L1255) → [`idGameLocal::RunFrame`](../../src/game/Game_local.cpp#L5285). tick implemented. S01 uses simulation milliseconds. No equivalence claimed for every callback order.
- [JK2MP](jkx-systems-source-inventory.md) · unresolved · [`G_RunFrame`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_main.c#L1958) → unassigned. tick open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-systems-source-inventory.md) · unresolved · [`G_RunFrame`](../../references/OpenJK/code/game/g_main.cpp#L1900) → unassigned. tick open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-systems-source-inventory.md) · unresolved · [`G_RunFrame`](../../references/OpenJK/codemp/game/g_main.c#L2919) → unassigned. tick open. Review the retail caller and variant-specific rules before assigning credit.

#### systems.save

restore — Restore campaign objects and references · tasks — Preserve all pending script tasks

- [JK2SP](jkx-systems-source-inventory.md) · native · [`WriteLevel`](../../references/OpenJK/codeJK2/game/g_savegame.cpp#L991) → [`idGameLocal::SaveGame`](../../src/game/Game_local.cpp#L1393). restore implemented, tasks open. S04 uses the native object graph. Task-specific restoration needs separate evidence.
- [JK2MP](jkx-systems-source-inventory.md) · N/A. Single-player save restoration is outside the match snapshot protocol.
- [JK3SP](jkx-systems-source-inventory.md) · native · [`WriteLevel`](../../references/OpenJK/code/game/g_savegame.cpp#L1253) → [`idGameLocal::SaveGame`](../../src/game/Game_local.cpp#L1393). restore implemented, tasks open. The staged Yavin1b run restored Jaden. Active script task restoration remains open. [restore recorded · 20583a745](jkx-sp-parity.md#academy-camera-and-mixed-actor-qualification)
- [JK3MP](jkx-systems-source-inventory.md) · N/A. Single-player save restoration is outside the match snapshot protocol.

#### systems.station-stop

reschedule — Replace a pending station sound stop without extending the transfer deadline

- [JK2SP](jkx-systems-source-inventory.md) · native · [`TIMER_Set`](../../references/OpenJK/codeJK2/game/G_Timer.cpp#L340) → [`jkxFloorStation::Event_Use`](../../src/game/jkx/entity/FloorStation.cpp#L49). reschedule implemented. S03 maps this named timer use to a posted Q4 event. No credit for other timers.
- [JK2MP](jkx-systems-source-inventory.md) · N/A. The SP named TIMER_Set service is absent in Outcast MP. Station transfer behavior stays in world.shield-station.
- [JK3SP](jkx-systems-source-inventory.md) · unresolved · [`TIMER_Set`](../../references/OpenJK/code/game/G_Timer.cpp#L331) → unassigned. reschedule open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-systems-source-inventory.md) · unresolved · [`TIMER_Set`](../../references/OpenJK/codemp/game/g_timer.c#L151) → unassigned. reschedule open. Review the retail caller and variant-specific rules before assigning credit.

#### systems.travel

inventory — Carry player inventory across campaign travel · transient — Clear transient selections on every transition

- [JK2SP](jkx-systems-source-inventory.md) · native · [`G_WriteSessionData`](../../references/OpenJK/codeJK2/game/g_session.cpp#L217) → [`idPlayer::SavePersistantInfo`](../../src/game/Player.cpp#L4379). inventory implemented, transient open. S05 The native persistent dictionary has a different lifetime from HUD state.
- [JK2MP](jkx-systems-source-inventory.md) · unresolved · [`G_WriteSessionData`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_session.c#L194) → unassigned. inventory open, transient open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-systems-source-inventory.md) · unresolved · [`G_WriteSessionData`](../../references/OpenJK/code/game/g_session.cpp#L233) → unassigned. inventory open, transient open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-systems-source-inventory.md) · unresolved · [`G_WriteSessionData`](../../references/OpenJK/codemp/game/g_session.c#L276) → unassigned. inventory open, transient open. Review the retail caller and variant-specific rules before assigning credit.

### Weapon evidence

[Back to subsystems](#subsystems) · 22 registered

#### weapon.baton

hit — Apply a close strike and timed shock

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_FireStunBaton`](../../references/OpenJK/codeJK2/game/wp_stun_baton.cpp#L32) → [`jkxWeaponFire::FireStunBaton`](../../src/game/jkx/weapon/WeaponFire.cpp#L383). hit implemented. W19 routes NPC and player strikes to one trace. The Kejim Post fixture measured a 1,500 ms shock. [hit recorded · 20583a745](jkx-sp-parity.md#stun-baton)
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireStunBaton`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2497) → unassigned. hit open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireStunBaton`](../../references/OpenJK/code/game/wp_stun_baton.cpp#L30) → unassigned. hit open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireStunBaton`](../../references/OpenJK/codemp/game/g_weapon.c#L3391) → unassigned. hit open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.binoculars

zoom — Toggle optics with the pickup · switch — Reject stale optics after weapon change

- [JK2SP](jkx-weapon-source-inventory.md) · N/A. This check covers MP holdable requests and reconciliation. Campaign inventory uses separate rules.
- [JK2MP](jkx-weapon-source-inventory.md) · specialized · [`ItemUse_Binoculars`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_items.c#L439) → [`jkxMultiplayerPlayer::UseBinoculars`](../../src/game/jkx/mp/Player.cpp#L1586). zoom implemented, switch implemented. Both peers reached 40 degrees. Stale E-11 snapshots no longer reopened the Disruptor view. [zoom recorded, switch recorded · 2553c3136](jkx-mp-parity.md#electrobinoculars-and-weapon-changes)
- [JK3SP](jkx-weapon-source-inventory.md) · N/A. This check covers MP holdable requests and reconciliation. Campaign inventory uses separate rules.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`ItemUse_Binoculars`](../../references/OpenJK/codemp/game/g_items.c#L495) → unassigned. zoom open, switch open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.blaster

profile — Select the E-11 firing profile

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_FireBlaster`](../../references/OpenJK/codeJK2/game/wp_blaster_rifle.cpp#L106) → [`jkxWeaponE11::FireProfile`](../../src/game/jkx/weapon/WeaponE11.cpp#L8). profile implemented. W09 leaves cadence and ammunition to shared weapon code.
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireBlaster`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L375) → unassigned. profile open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireBlaster`](../../references/OpenJK/code/game/wp_blaster_rifle.cpp#L115) → unassigned. profile open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireBlaster`](../../references/OpenJK/codemp/game/g_weapon.c#L522) → unassigned. profile open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.bolt-launch

launch — Launch an ordinary blaster bolt through the projectile system

- [JK2SP](jkx-weapon-source-inventory.md) · native · [`CreateMissile`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L82) → [`jkxBoltProjectile::Launch`](../../src/game/jkx/weapon/BoltProjectile.cpp#L169). launch implemented. W05 delegates flight and collision to Q4. Damage, impact effects and special missiles are separate.
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`CreateMissile`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_missile.c#L275) → unassigned. launch open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`CreateMissile`](../../references/OpenJK/code/game/g_weapon.cpp#L126) → unassigned. launch open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`CreateMissile`](../../references/OpenJK/codemp/game/g_missile.c#L297) → unassigned. launch open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.bowcaster

center — Keep a single bolt on aim yaw · fan — Center the odd volley at five-degree intervals

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_BowcasterMainFire`](../../references/OpenJK/codeJK2/game/wp_bowcaster.cpp#L35) → [`jkxWeaponFire::BowcasterDirection`](../../src/game/jkx/weapon/WeaponFire.cpp#L193). center implemented, fan implemented. Five Pit single shots preserved yaw. Three- and five-bolt fans retained their spacing. [center recorded, fan recorded · 20583a745](jkx-sp-parity.md#bowcaster-single-shot-and-volley-spread)
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_BowcasterMainFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L787) → unassigned. center open, fan open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_BowcasterMainFire`](../../references/OpenJK/code/game/wp_bowcaster.cpp#L34) → unassigned. center open, fan open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_BowcasterMainFire`](../../references/OpenJK/codemp/game/g_weapon.c#L1028) → unassigned. center open, fan open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.bryar

release — Release a charged alternate shot · remote — Present the released shot to an observer

- [JK2SP](jkx-sp-parity.md#bryar-pistol) · specialized · [`WP_FireBryarPistol`](../../references/OpenJK/codeJK2/game/wp_bryar_pistol.cpp#L36) → [`jkxWeaponBryar::FireBryarPistol`](../../src/game/jkx/weapon/WeaponBryar.cpp#L48). release implemented, remote open. W08 separates held charge from impact presentation.
- [JK2MP](jkx-weapon-source-inventory.md) · specialized · [`WP_FireBryarPistol`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L167) → [`jkxWeaponBryar::FireBryarPistol`](../../src/game/jkx/weapon/WeaponBryar.cpp#L48). release implemented, remote open. The server and shooter matched charge release. The Bryar observer pose lacks a diagnostic. [release recorded · 2553c3136](jkx-mp-parity.md#two-client-charged-releases)
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireBryarPistol`](../../references/OpenJK/code/game/wp_blaster_pistol.cpp#L34) → unassigned. release open, remote open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireBryarPistol`](../../references/OpenJK/codemp/game/g_weapon.c#L254) → unassigned. release open, remote open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.demp

charge — Pass the charge count to the shot · radius — Match the expanding damage wave

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_DEMP2_AltFire`](../../references/OpenJK/codeJK2/game/wp_demp2.cpp#L196), [`DEMP2_AltRadiusDamage`](../../references/OpenJK/codeJK2/game/wp_demp2.cpp#L88) → [`jkxWeaponDEMP2::ProcessTrigger`](../../src/game/jkx/weapon/WeaponDEMP2.cpp#L24). charge implemented, radius open. W13 The retail damage formula requires more than a shot-power argument.
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_DEMP2_AltFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1148), [`DEMP2_AltRadiusDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L997) → unassigned. charge open, radius open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_DEMP2_AltFire`](../../references/OpenJK/code/game/wp_demp2.cpp#L197), [`DEMP2_AltRadiusDamage`](../../references/OpenJK/code/game/wp_demp2.cpp#L88) → unassigned. charge open, radius open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_DEMP2_AltFire`](../../references/OpenJK/codemp/game/g_weapon.c#L1419), [`DEMP2_AltRadiusDamage`](../../references/OpenJK/codemp/game/g_weapon.c#L1247) → unassigned. charge open, radius open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.depletion

replace — Select an affordable replacement · remote — Keep a deployed remote selectable with zero reserve

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`CG_OutOfAmmoChange`](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L2524) → [`SelectReplacement`](../../src/game/jkx/weapon/WeaponFire.cpp#L435). replace implemented, remote implemented. W21 The remote exception belongs to selection, independently of actual detonation.
- [JK2MP](jkx-mp-parity.md#empty-weapon-reconciliation) · specialized · [`CG_OutOfAmmoChange`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L1506) → [`jkxWeaponFire::OutOfAmmoChange`](../../src/game/jkx/weapon/WeaponFire.cpp#L470). replace implemented, remote implemented. The empty explosive checks selected flechette. The pack run also switched back with no ammo. [replace recorded · 2553c3136](jkx-mp-parity.md#empty-weapon-reconciliation) [remote recorded · 2553c3136](jkx-mp-parity.md#empty-detpack-selection-and-player-contact)
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`CG_OutOfAmmoChange`](../../references/OpenJK/code/cgame/cg_weapons.cpp#L2670) → unassigned. replace open, remote open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`CG_OutOfAmmoChange`](../../references/OpenJK/codemp/cgame/cg_weapons.c#L1763) → unassigned. replace open, remote open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.detpack

mount — Attach a charge · remote — Detonate owned charges on alternate fire

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_DropDetPack`](../../references/OpenJK/codeJK2/game/wp_det_pack.cpp#L63) → [`jkxWeaponDetPack::ProcessTrigger`](../../src/game/jkx/weapon/WeaponDetPack.cpp#L37). mount implemented, remote implemented. W18 routes alternate input to already placed projectiles.
- [JK2MP](jkx-weapon-source-inventory.md) · specialized · [`WP_DropDetPack`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2407) → [`jkxDeployedCharge::Launch`](../../src/game/jkx/weapon/DeployedCharge.cpp#L79). mount implemented, remote implemented. The later fixture closed the arming delay. The five-pack run confirmed one server detonation and one observer cue at zero reserve. [mount recorded · 2553c3136](jkx-mp-parity.md#deployment-reconciliation) [remote recorded · 2553c3136](jkx-mp-parity.md#empty-detpack-selection-and-player-contact)
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_DropDetPack`](../../references/OpenJK/code/game/wp_det_pack.cpp#L61) → unassigned. mount open, remote open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_DropDetPack`](../../references/OpenJK/codemp/game/g_weapon.c#L2994) → unassigned. mount open, remote open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.disruptor

release — Release scoped charge into native hitscan · penetration — Match penetration through all target types

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_DisruptorAltFire`](../../references/OpenJK/codeJK2/game/wp_disruptor.cpp#L167) → [`jkxWeaponDisruptor::DisruptorAltFire`](../../src/game/jkx/weapon/WeaponDisruptor.cpp#L58). release implemented, penetration partial. W10 prepares penetration separately from beam rendering.
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_DisruptorAltFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L522) → unassigned. release open, penetration open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_DisruptorAltFire`](../../references/OpenJK/code/game/wp_disruptor.cpp#L146) → unassigned. release open, penetration open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_DisruptorAltFire`](../../references/OpenJK/codemp/game/g_weapon.c#L712) → unassigned. release open, penetration open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.flechette

pellets — Fire six primary pellets · grenades — Launch two alternate grenades

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_FlechetteMainFire`](../../references/OpenJK/codeJK2/game/wp_flechette.cpp#L36), [`WP_FlechetteAltFire`](../../references/OpenJK/codeJK2/game/wp_flechette.cpp#L253) → [`jkxWeaponFlechette::FireProfile`](../../src/game/jkx/weapon/WeaponFlechette.cpp#L11). pellets implemented, grenades implemented. W14 Projectile divergence and bounce handling remain separate.
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FlechetteMainFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1246), [`WP_FlechetteAltFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1429) → unassigned. pellets open, grenades open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FlechetteMainFire`](../../references/OpenJK/code/game/wp_flechette.cpp#L34), [`WP_FlechetteAltFire`](../../references/OpenJK/code/game/wp_flechette.cpp#L253) → unassigned. pellets open, grenades open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FlechetteMainFire`](../../references/OpenJK/codemp/game/g_weapon.c#L1513), [`WP_FlechetteAltFire`](../../references/OpenJK/codemp/game/g_weapon.c#L1685) → unassigned. pellets open, grenades open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.medpac

injured — Consume one pickup and cap health · reject — Retain at full health and reject empty use

- [JK2SP](jkx-weapon-source-inventory.md) · N/A. This check covers MP holdable requests and reconciliation. Campaign inventory uses separate rules.
- [JK2MP](jkx-weapon-source-inventory.md) · specialized · [`ItemUse_MedPack`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_items.c#L1072) → [`jkxMultiplayerPlayer::UseMedPack`](../../src/game/jkx/mp/Player.cpp#L1635). injured implemented, reject implemented. Two clients restored 19 or 20 HP. Full and empty requests had no effect. [injured recorded, reject recorded · 2553c3136](jkx-mp-parity.md#medpac-possession-and-consumption)
- [JK3SP](jkx-weapon-source-inventory.md) · N/A. This check covers MP holdable requests and reconciliation. Campaign inventory uses separate rules.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`ItemUse_MedPack`](../../references/OpenJK/codemp/game/g_items.c#L1196) → unassigned. injured open, reject open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.mine

arm — Mount and arm a planted mine · limit — Retire the oldest mine on the eleventh placement

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_PlaceLaserTrap`](../../references/OpenJK/codeJK2/game/wp_trip_mine.cpp#L282) → [`jkxDeployedCharge::Launch`](../../src/game/jkx/weapon/DeployedCharge.cpp#L79). arm implemented, limit implemented. W17 separates the thrower limit from the beam and proximity tests.
- [JK2MP](jkx-weapon-source-inventory.md) · specialized · [`WP_PlaceLaserTrap`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2073) → [`jkxDeployedCharge::Launch`](../../src/game/jkx/weapon/DeployedCharge.cpp#L79). arm implemented, limit open. The later deployment fixture aligned deadlines, origins and axes across three participants. [arm recorded · 2553c3136](jkx-mp-parity.md#deployment-reconciliation)
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_PlaceLaserTrap`](../../references/OpenJK/code/game/wp_trip_mine.cpp#L281) → unassigned. arm open, limit open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_PlaceLaserTrap`](../../references/OpenJK/codemp/game/g_weapon.c#L2616) → unassigned. arm open, limit open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.muzzle

socket — Resolve the equipped muzzle in world space · clear — Move obstructed shot starts back toward the shooter

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`CalcMuzzlePoint`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L372), [`WP_TraceSetStart`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L48) → [`jkxNPC::GetAttachedMuzzle`](../../src/game/jkx/ai/NPC_Weapon.cpp#L684). socket implemented, clear implemented. W04 Model attachment lookup and launch clearance are independent.
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`CalcMuzzlePoint`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2636), [`WP_TraceSetStart`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1330) → unassigned. socket open, clear open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`CalcMuzzlePoint`](../../references/OpenJK/code/game/g_weapon.cpp#L449), [`WP_TraceSetStart`](../../references/OpenJK/code/game/g_weapon.cpp#L91) → unassigned. socket open, clear open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`CalcMuzzlePoint`](../../references/OpenJK/codemp/game/g_weapon.c#L3639), [`WP_TraceSetStart`](../../references/OpenJK/codemp/game/g_weapon.c#L1592) → unassigned. socket open, clear open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.npc-fire

profile — Share the attack profile with NPC shooters

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`FireWeapon`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L470) → [`jkxNPC::AttackRanged`](../../src/game/jkx/ai/NPC_Weapon.cpp#L198). profile implemented. W03 The SDK attack entry remains separate from player input.
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`FireWeapon`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2710) → unassigned. profile open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`FireWeapon`](../../references/OpenJK/code/game/g_weapon.cpp#L1187) → unassigned. profile open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`FireWeapon`](../../references/OpenJK/codemp/game/g_weapon.c#L4491) → unassigned. profile open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.pickup

grant — Map a weapon pickup to the inventory ammo class

- [JK2SP](jkx-weapon-source-inventory.md) · native · [`Pickup_Weapon`](../../references/OpenJK/codeJK2/game/g_items.cpp#L252) → [`jkxArsenalPickup::GiveToPlayer`](../../src/game/jkx/weapon/ArsenalPickup.cpp#L25). grant implemented. W20 The runtime inventory uses native slots rather than retail enum ordinals.
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`Pickup_Weapon`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_items.c#L1219) → unassigned. grant open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`Pickup_Weapon`](../../references/OpenJK/code/game/g_items.cpp#L449) → unassigned. grant open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`Pickup_Weapon`](../../references/OpenJK/codemp/game/g_items.c#L2215) → unassigned. grant open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.repeater

mode — Select the firing profile · arc — Apply the alternate launch component

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_RepeaterMainFire`](../../references/OpenJK/codeJK2/game/wp_repeater.cpp#L36), [`WP_RepeaterAltFire`](../../references/OpenJK/codeJK2/game/wp_repeater.cpp#L84) → [`jkxWeaponRepeater::FireProfile`](../../src/game/jkx/weapon/WeaponRepeater.cpp#L11). mode implemented, arc implemented. W12 The profile and projectile finalization own separate decisions.
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_RepeaterMainFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L893), [`WP_RepeaterAltFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L913) → unassigned. mode open, arc open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_RepeaterMainFire`](../../references/OpenJK/code/game/wp_repeater.cpp#L34), [`WP_RepeaterAltFire`](../../references/OpenJK/code/game/wp_repeater.cpp#L84) → unassigned. mode open, arc open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_RepeaterMainFire`](../../references/OpenJK/codemp/game/g_weapon.c#L1139), [`WP_RepeaterAltFire`](../../references/OpenJK/codemp/game/g_weapon.c#L1159) → unassigned. mode open, arc open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.rocket

lock — Acquire a guided target · release — Launch on release using the acquired target

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_FireRocket`](../../references/OpenJK/codeJK2/game/wp_rocket_launcher.cpp#L142), [`rocketThink`](../../references/OpenJK/codeJK2/game/wp_rocket_launcher.cpp#L36) → [`jkxWeaponRocket::UpdateLock`](../../src/game/jkx/weapon/WeaponRocket.cpp#L48). lock implemented, release implemented. W15 The native guided projectile receives the selected target.
- [JK2MP](jkx-mp-parity.md#rocket-prediction-and-the-model-offset) · specialized · [`WP_FireRocket`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1573), [`rocketThink`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1478) → [`jkxWeaponRocket::UpdateLock`](../../src/game/jkx/weapon/WeaponRocket.cpp#L48). lock implemented, release implemented. At 320, 672 and 1648 ms the fixture distinguished no feedback, feedback alone and guidance. Each release launched once. [lock recorded, release recorded · 2553c3136](jkx-mp-parity.md#rocket-prediction-and-the-model-offset)
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireRocket`](../../references/OpenJK/code/game/wp_rocket_launcher.cpp#L173), [`rocketThink`](../../references/OpenJK/code/game/wp_rocket_launcher.cpp#L34) → unassigned. lock open, release open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireRocket`](../../references/OpenJK/codemp/game/g_weapon.c#L1909), [`rocketThink`](../../references/OpenJK/codemp/game/g_weapon.c#L1734) → unassigned. lock open, release open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.sentry

spawn — Deploy a single authoritative sentry · repeat — Refuse duplicate placement without losing the pickup

- [JK2SP](jkx-weapon-source-inventory.md) · N/A. This check covers MP holdable requests and reconciliation. Campaign inventory uses separate rules.
- [JK2MP](jkx-weapon-source-inventory.md) · specialized · [`ItemUse_Sentry`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_items.c#L982) → [`jkxMultiplayerPlayer::UseSentry`](../../src/game/jkx/mp/Player.cpp#L1554). spawn implemented, repeat implemented. All peers saw entity 46. Only the server fired. [spawn recorded, repeat recorded · 2553c3136](jkx-mp-parity.md#personal-sentry-deployment-and-reconciliation)
- [JK3SP](jkx-weapon-source-inventory.md) · N/A. This check covers MP holdable requests and reconciliation. Campaign inventory uses separate rules.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`ItemUse_Sentry`](../../references/OpenJK/codemp/game/g_items.c#L1050) → unassigned. spawn open, repeat open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.switch

select — Lower and raise on a requested switch · windows — Match exact interrupt and timing windows

- [JK2SP](jkx-weapon-source-inventory.md) · unresolved · [`PM_BeginWeaponChange`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5508), [`PM_FinishWeaponChange`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5596) → unassigned. select open, windows open. Review the retail caller and variant-specific rules before assigning credit.
- [JK2MP](jkx-mp-parity.md#ranged-switches-and-projectile-authority) · native · [`PM_BeginWeaponChange`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2729), [`PM_FinishWeaponChange`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2761) → [`idPlayer::ScheduleWeaponSwitch`](../../src/game/Player.cpp#L8101). select implemented, windows open. The server and client matched reserves across seven weapons. The SDK owns lowering and raising. [select recorded · 2553c3136](jkx-mp-parity.md#ranged-switches-and-projectile-authority)
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`PM_BeginWeaponChange`](../../references/OpenJK/code/game/bg_pmove.cpp#L8881), [`PM_FinishWeaponChange`](../../references/OpenJK/code/game/bg_pmove.cpp#L8963) → unassigned. select open, windows open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`PM_BeginWeaponChange`](../../references/OpenJK/codemp/game/bg_pmove.c#L5798), [`PM_FinishWeaponChange`](../../references/OpenJK/codemp/game/bg_pmove.c#L5833) → unassigned. select open, windows open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.thermal

warning — Delay the warning and timed explosion · impact — Detonate the impact throw without a timed warning

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_FireThermalDetonator`](../../references/OpenJK/codeJK2/game/wp_thermal.cpp#L269) → [`jkxThermalProjectile::ThermalThink`](../../src/game/jkx/weapon/ThermalProjectile.cpp#L48). warning implemented, impact implemented. Pit timed throws warned after 4,320 ms. Alternate throws detonated on impact. [warning recorded, impact recorded · 20583a745](jkx-sp-parity.md#thermal-detonator-projectile)
- [JK2MP](jkx-weapon-source-inventory.md) · specialized · [`WP_FireThermalDetonator`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1730) → [`jkxThermalProjectile::Explode`](../../src/game/jkx/weapon/ThermalProjectile.cpp#L90). warning implemented, impact implemented. The timed throw warned at 3,008 ms and exploded at 3,520 ms. The impact throw ended after 544 ms. [warning recorded, impact recorded · 2553c3136](jkx-mp-parity.md#jk2mp-thermal-timing-and-terminal-snapshots)
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireThermalDetonator`](../../references/OpenJK/code/game/wp_thermal.cpp#L299) → unassigned. warning open, impact open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireThermalDetonator`](../../references/OpenJK/codemp/game/g_weapon.c#L2069) → unassigned. warning open, impact open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.trigger

poll — Read firing input and respect the weapon deadline · restrictions — Match all mode and holdable restrictions

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`PM_Weapon`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L7956) → [`jkxWeapon::State_Idle`](../../src/game/jkx/weapon/Weapon.cpp#L111). poll implemented, restrictions open. W02 Weapon states can specialize the shared firing loop.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PM_Weapon`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L3149) → [`idPlayer::Weapon_Combat`](../../src/game/Player.cpp#L8806). poll implemented, restrictions partial. Existing weapons consume input. Mode gates and remaining holdables are partial.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`PM_Weapon`](../../references/OpenJK/code/game/bg_pmove.cpp#L13327) → unassigned. poll open, restrictions open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`PM_Weapon`](../../references/OpenJK/codemp/game/bg_pmove.c#L6660) → unassigned. poll open, restrictions open. Review the retail caller and variant-specific rules before assigning credit.

### World evidence

[Back to subsystems](#subsystems) · 13 registered

#### world.activate

targets — Forward the original activator to named targets

- [JK2SP](jkx-world-source-inventory.md) · native · [`G_UseTargets`](../../references/OpenJK/codeJK2/game/g_utils.cpp#L590) → [`idEntity::ActivateNamedTargets`](../../src/game/jkx/sp/script/AffectEvents.inl#L136). targets implemented. E02 handles named activation separately from touch filtering.
- [JK2MP](jkx-world-source-inventory.md) · unresolved · [`G_UseTargets`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L299) → unassigned. targets open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-world-source-inventory.md) · unresolved · [`G_UseTargets`](../../references/OpenJK/code/game/g_utils.cpp#L659) → unassigned. targets open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-world-source-inventory.md) · unresolved · [`G_UseTargets`](../../references/OpenJK/codemp/game/g_utils.c#L618) → unassigned. targets open. Review the retail caller and variant-specific rules before assigning credit.

#### world.beam

clock — Keep emission timing independent of beam visibility

- [JK2SP](jkx-world-source-inventory.md) · specialized · [`fx_target_beam_fire`](../../references/OpenJK/codeJK2/game/g_fx.cpp#L563), [`fx_target_beam_use`](../../references/OpenJK/codeJK2/game/g_fx.cpp#L641) → [`jkxFixedBeam::Think`](../../src/game/jkx/entity/FixedBeam.cpp#L55). clock implemented. E06 Next fire and visibility deadlines use simulation time.
- [JK2MP](jkx-world-source-inventory.md) · N/A. This campaign entity has no corresponding Outcast MP dispatch.
- [JK3SP](jkx-world-source-inventory.md) · unresolved · [`fx_target_beam_fire`](../../references/OpenJK/code/game/g_fx.cpp#L1011), [`fx_target_beam_use`](../../references/OpenJK/code/game/g_fx.cpp#L1091) → unassigned. clock open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-world-source-inventory.md) · N/A. The scoped campaign interaction is outside the Academy multiplayer match interface.

#### world.binary-mover

reverse — Allow mover state to reverse travel · wait — Respect the waiting state

- [JK2SP](jkx-world-source-inventory.md) · native · [`Use_BinaryMover`](../../references/OpenJK/codeJK2/game/g_mover.cpp#L949) → [`idMover_Binary::Use_BinaryMover`](../../src/game/Mover.cpp#L4131). reverse implemented, wait implemented. E03 delegates movement and collision to Q4.
- [JK2MP](jkx-world-source-inventory.md) · unresolved · [`Use_BinaryMover`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mover.c#L563) → unassigned. reverse open, wait open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-world-source-inventory.md) · unresolved · [`Use_BinaryMover`](../../references/OpenJK/code/game/g_mover.cpp#L957) → unassigned. reverse open, wait open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-world-source-inventory.md) · unresolved · [`Use_BinaryMover`](../../references/OpenJK/codemp/game/g_mover.c#L893) → unassigned. reverse open, wait open. Review the retail caller and variant-specific rules before assigning credit.

#### world.breakable-brush

spawn — Retain the breakable damage brush · destroy — Remove its collision when destroyed

- [JK2SP](jkx-world-source-inventory.md) · unresolved · [`SP_func_breakable`](../../references/OpenJK/codeJK2/game/g_breakable.cpp#L382) → unassigned. spawn open, destroy open. Review the retail caller and variant-specific rules before assigning credit.
- [JK2MP](jkx-world-source-inventory.md) · unresolved · [`SP_func_breakable`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mover.c#L1760) → unassigned. spawn open, destroy open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-world-source-inventory.md#academy-interactive-trees-and-effects) · specialized · [`SP_func_breakable`](../../references/OpenJK/code/game/g_breakable.cpp#L386) → [`ReadAcademyScenery`](../../src/tools/q3converter/Q3Convert.cpp#L10415). spawn implemented, destroy implemented. Yavin1b brushes 329 and 326 fell below zero health and became hidden with zero contents. The fixture positioned the player for both strikes. [Fixture](../../tools/tests/jkx_yavin_companion.py) [spawn recorded, destroy recorded · 20583a745](jkx-sp-parity.md#2026-12-12--yavin1b-saber-input)
- [JK3MP](jkx-world-source-inventory.md) · unresolved · [`SP_func_breakable`](../../references/OpenJK/codemp/game/g_mover.c#L2751) → unassigned. spawn open, destroy open. Review the retail caller and variant-specific rules before assigning credit.

#### world.ceiling-turret

track — Acquire and track a target · fire — Fire from the hanging turret

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`turret_find_enemies`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L321), [`turret_aim`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L192), [`turret_fire`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L122) → [`jkxCeilingTurret::FindEnemies`](../../src/game/jkx/ai/CeilingTurret.cpp#L194). track implemented, fire implemented. N25 The Kejim fixture covers misc_turret, separately from mounted guns. [Fixture](../../tools/tests/kejim_npc_runtime.py) [track recorded, fire recorded · 20583a745](jkx-sp-parity.md#kejim-post-ceiling-guns)
- [JK2MP](jkx-world-source-inventory.md) · N/A. This campaign entity has no corresponding Outcast MP dispatch.
- [JK3SP](jkx-world-source-inventory.md) · unresolved · [`turret_find_enemies`](../../references/OpenJK/code/game/g_turret.cpp#L438), [`turret_aim`](../../references/OpenJK/code/game/g_turret.cpp#L282), [`turret_fire`](../../references/OpenJK/code/game/g_turret.cpp#L165) → unassigned. track open, fire open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-world-source-inventory.md) · unresolved · [`turret_find_enemies`](../../references/OpenJK/codemp/game/g_turret.c#L416), [`turret_aim`](../../references/OpenJK/codemp/game/g_turret.c#L250), [`turret_fire`](../../references/OpenJK/codemp/game/g_turret.c#L150) → unassigned. track open, fire open. Review the retail caller and variant-specific rules before assigning credit.

#### world.effects

emit — Spawn the supported environmental runners · presentation — Reproduce image orientation and audio

- [JK2SP](jkx-world-source-inventory.md) · unresolved · [`SP_fx_runner`](../../references/OpenJK/codeJK2/game/g_fx.cpp#L230) → unassigned. emit open, presentation open. Review the retail caller and variant-specific rules before assigning credit.
- [JK2MP](jkx-world-source-inventory.md) · unresolved · [`SP_fx_runner`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_misc.c#L1501) → unassigned. emit open, presentation open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-world-source-inventory.md#academy-interactive-trees-and-effects) · native · [`SP_fx_runner`](../../references/OpenJK/code/game/g_fx.cpp#L234) → [`rvEffect::Spawn`](../../src/game/Effect.cpp#L41). emit implemented, presentation partial. Yavin1b had runners 570, 618, 10 and 591. Orientation and interpolation are approximations. Sound was unqualified. [Fixture](../../tools/tests/jkx_yavin_companion.py) [emit recorded · 20583a745](jkx-sp-parity.md#2026-12-12--yavin1b-saber-input)
- [JK3MP](jkx-world-source-inventory.md) · unresolved · [`SP_fx_runner`](../../references/OpenJK/codemp/game/g_misc.c#L2504) → unassigned. emit open, presentation open. Review the retail caller and variant-specific rules before assigning credit.

#### world.emplacement

mount — Assign a gun driver · control — Separate command angles from vehicle orientation

- [JK2SP](jkx-world-source-inventory.md) · specialized · [`emplaced_gun_use`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L746) → [`jkxEmplaced::AddDriver`](../../src/game/jkx/vehicle/Emplaced.cpp#L56). mount implemented, control implemented. E07 This row covers gun mounting, not a fully playable vehicle roster.
- [JK2MP](jkx-world-source-inventory.md) · unresolved · [`emplaced_gun_use`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2910) → unassigned. mount open, control open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-world-source-inventory.md) · unresolved · [`emplaced_gun_use`](../../references/OpenJK/code/game/g_emplaced.cpp#L517) → unassigned. mount open, control open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-world-source-inventory.md) · unresolved · [`emplaced_gun_use`](../../references/OpenJK/codemp/game/g_weapon.c#L4740) → unassigned. mount open, control open. Review the retail caller and variant-specific rules before assigning credit.

#### world.racks

spawn — Lay out authored pickups · amount — Match ammo amounts for every variant

- [JK2SP](jkx-world-source-inventory.md) · specialized · [`SP_misc_model_gun_rack`](../../references/OpenJK/codeJK2/game/g_misc_model.cpp#L412), [`SP_misc_model_ammo_rack`](../../references/OpenJK/codeJK2/game/g_misc_model.cpp#L507) → [`PrepareRack`](../../src/tools/q3converter/Q3Convert.cpp#L2850). spawn implemented, amount open. E09 A successful conversion establishes placement only.
- [JK2MP](jkx-world-source-inventory.md) · N/A. This campaign entity has no corresponding Outcast MP dispatch.
- [JK3SP](jkx-world-source-inventory.md) · unresolved · [`SP_misc_model_gun_rack`](../../references/OpenJK/code/game/g_misc_model.cpp#L410), [`SP_misc_model_ammo_rack`](../../references/OpenJK/code/game/g_misc_model.cpp#L505) → unassigned. spawn open, amount open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-world-source-inventory.md) · N/A. The scoped campaign interaction is outside the Academy multiplayer match interface.

#### world.security-key

check — Reject a missing key without consuming the panel · consume — Consume one entry on success · types — Support every retail key category

- [JK2SP](jkx-world-source-inventory.md) · specialized · [`INV_SecurityKeyCheck`](../../references/OpenJK/codeJK2/game/g_inventory.cpp#L133), [`INV_SecurityKeyTake`](../../references/OpenJK/codeJK2/game/g_inventory.cpp#L105) → [`idStaticEntity::Event_Activate`](../../src/game/Misc.cpp#L2717). check implemented, consume implemented, types partial. E08 The usable panel resolves an inventory name and dispatches its target on success.
- [JK2MP](jkx-world-source-inventory.md) · N/A. This campaign entity has no corresponding Outcast MP dispatch.
- [JK3SP](jkx-world-source-inventory.md) · unresolved · [`INV_SecurityKeyCheck`](../../references/OpenJK/code/game/g_inventory.cpp#L129), [`INV_SecurityKeyTake`](../../references/OpenJK/code/game/g_inventory.cpp#L101) → unassigned. check open, consume open, types open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-world-source-inventory.md) · N/A. The scoped campaign interaction is outside the Academy multiplayer match interface.

#### world.shield-station

packet — Transfer a station packet and decrement the reservoir · debounce — Enforce the transfer interval

- [JK2SP](jkx-world-source-inventory.md) · specialized · [`shield_power_converter_use`](../../references/OpenJK/codeJK2/game/g_misc.cpp#L1845) → [`jkxFloorStation::Event_Use`](../../src/game/jkx/entity/FloorStation.cpp#L49). packet implemented, debounce implemented. E04 keeps station_remaining and station_next_ms independent of the audio loop.
- [JK2MP](jkx-world-source-inventory.md) · unresolved · [`shield_power_converter_use`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_misc.c#L749) → unassigned. packet open, debounce open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-world-source-inventory.md) · unresolved · [`shield_power_converter_use`](../../references/OpenJK/code/game/g_misc.cpp#L2021) → unassigned. packet open, debounce open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-world-source-inventory.md) · unresolved · [`shield_power_converter_use`](../../references/OpenJK/codemp/game/g_misc.c#L1281) → unassigned. packet open, debounce open. Review the retail caller and variant-specific rules before assigning credit.

#### world.trail

pulse — Advance an explosion trail pulse independently of damage

- [JK2SP](jkx-world-source-inventory.md) · specialized · [`fx_explosion_trail_use`](../../references/OpenJK/codeJK2/game/g_fx.cpp#L382), [`fx_explosion_trail_think`](../../references/OpenJK/codeJK2/game/g_fx.cpp#L327) → [`jkxHallTrailPulse::Event_Tick`](../../src/game/jkx/entity/HallTrailPulse.cpp#L78). pulse implemented. E05 The active pulse retains its position and direction.
- [JK2MP](jkx-world-source-inventory.md) · N/A. This campaign entity has no corresponding Outcast MP dispatch.
- [JK3SP](jkx-world-source-inventory.md) · unresolved · [`fx_explosion_trail_use`](../../references/OpenJK/code/game/g_fx.cpp#L830), [`fx_explosion_trail_think`](../../references/OpenJK/code/game/g_fx.cpp#L775) → unassigned. pulse open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-world-source-inventory.md) · N/A. The scoped campaign interaction is outside the Academy multiplayer match interface.

#### world.tree-passage

passage — Open the blocked route after a scripted collision change · second — Route the companion across the second fallen tree

- [JK2SP](jkx-world-source-inventory.md) · N/A. These tree crossing outcomes depend on the Academy Yavin1b encounters.
- [JK2MP](jkx-world-source-inventory.md) · N/A. Outcast multiplayer has no campaign ICARUS task interpreter.
- [JK3SP](jkx-mission-source-inventory.md#dynamic-callback-linkage-and-tree-solidity) · specialized · [`Q3_SetSolid`](../../references/OpenJK/code/game/Q3_Interface.cpp#L5624) → [`idEntity::Event_MakeNonSolid`](../../src/game/jkx/sp/script/PropertyEvents.inl#L70). passage implemented, second open. The first route opened and Rosh advanced after the player moved clear. The test did not cover continuous traversal or his second crossing. [Fixture](../../tools/tests/jkx_yavin_companion.py) [passage recorded · 20583a745](jkx-sp-parity.md#2026-12-12--yavin1b-saber-input)
- [JK3MP](jkx-world-source-inventory.md) · N/A. Yavin1b campaign crossings are outside Academy match rules.

#### world.usable

use — Apply the authored cooldown · occupied — Retry solid restoration while occupied

- [JK2SP](jkx-world-source-inventory.md) · specialized · [`func_usable_use`](../../references/OpenJK/codeJK2/game/g_usable.cpp#L96), [`func_wait_return_solid`](../../references/OpenJK/codeJK2/game/g_usable.cpp#L32) → [`idStaticEntity::Event_Activate`](../../src/game/Misc.cpp#L2717). use implemented, occupied open. E10 The retry clock and use cooldown are distinct.
- [JK2MP](jkx-world-source-inventory.md) · unresolved · [`func_usable_use`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mover.c#L2008), [`func_wait_return_solid`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mover.c#L1969) → unassigned. use open, occupied open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-world-source-inventory.md) · unresolved · [`func_usable_use`](../../references/OpenJK/code/game/g_usable.cpp#L94), [`func_wait_return_solid`](../../references/OpenJK/code/game/g_usable.cpp#L29) → unassigned. use open, occupied open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-world-source-inventory.md) · unresolved · [`func_usable_use`](../../references/OpenJK/codemp/game/g_mover.c#L3070), [`func_wait_return_solid`](../../references/OpenJK/codemp/game/g_mover.c#L3015) → unassigned. use open, occupied open. Review the retail caller and variant-specific rules before assigning credit.

## Reproduction

Edit the [register](../../tools/jkx/parity.json). From the repository root with the local reference trees and inventory parser dependencies installed, run

```text
python tools/jkx/gameplay_inventory.py
python tools/jkx/jk2mp_crosswalk.py
python tools/jkx/parity.py --write
python tools/jkx/parity.py --check
```

Use `--audit` to export per-definition assignments and scope hashes to `.tmp/jkx-parity-audit.json`. Approve only a reviewed, complete allocation. See the [scoring rules](roadmap/jkx.md#scoring-rules).
