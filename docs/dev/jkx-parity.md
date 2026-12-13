# JKX gameplay parity

Review baseline `c3629edb8`. JK2SP `260c59c2` · JK2MP `85f5846` · JK3SP `260c59c2` · JK3MP `260c59c2`

[60% review criteria](roadmap/jkx.md#phase-3--60-architecture-review) · [Source inventory](jkx-gameplay-inventory.md) · [Outcast MP review](jkx-jk2mp-crosswalk.md) · [Campaign evidence](jkx-sp-parity.md) · [Multiplayer evidence](jkx-mp-parity.md)

## Milestone

Pending means the responsibility register is incomplete. Only reviewed scope unlocks implementation percentages. Each variant must reach 60% independently and pass the roadmap's gameplay and system gates.

| Variant | Cited | Cross-linked¹ | Reviewed / eligible | Assigned | Unassigned | Implementation | Verified / implemented | Verified / scope | Change | 60% score |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| JK2SP | 1,606 | 497 | 60 / 3,487 | 63 | 3,424 | Pending | Pending | Pending | — | Pending |
| JK2MP | 675 | 175 | 197 / 3,382 | 59 | 3,323 | Pending | Pending | Pending | — | Pending |
| JK3SP | 1,584 | — | 11 / 4,649 | 69 | 4,580 | Pending | Pending | Pending | — | Pending |
| JK3MP | 1,398 | — | 3 / 6,005 | 81 | 5,924 | Pending | Pending | Pending | — | Pending |

¹ Cross-linked counts distinct Outcast definitions listed with JKX functions in numbered SP rows or MP decision, partial and native mappings. This includes adjacent responsibilities and partial ports. Each definition counts once even when several reports cite it. Academy lacks this structured pairing import. Cited includes name candidates. Assigned counts distinct source definitions attached to registered responsibilities, including unresolved candidates. Reviewed counts semantic dispositions imported from the JK2MP crosswalk plus explicit definition reviews, counted once. Other prose findings await indexing. An unassigned definition may already have working code.

Excluded parser captures named `if` in column order: 0, 3, 1, 9. Inactive definitions: 0, 2, 0, 0.

## Subsystems

Each cell shows raw citations · reviewed / eligible definitions by primary source file · implemented / registered outcome weight by responsibility. A dash means no budget registered. Partial, missing, blocked and open outcomes earn no implementation credit. A narrow pilot can cover its entire budget while most of a subsystem remains unreviewed.

| Subsystem | Responsibilities | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---:|---:|---:|---:|---:|
| [Player](jkx-player-source-inventory.md) | [6](#player-evidence) | 161 · 9/243 · 7.33/10 | 82 · 40/203 · 4/10 | 155 · 0/387 · 0/10 | 90 · 0/367 · 0/10 |
| [Combat](jkx-combat-source-inventory.md) | [3](#combat-evidence) | 25 · 3/42 · 4/4 | 14 · 0/28 · 0/4 | 25 · 0/46 · 0/4 | 17 · 0/43 · 0/4 |
| [World](jkx-world-source-inventory.md) | [6](#world-evidence) | 136 · 4/291 · 5/9 | 124 · 0/160 · 0/9 | 151 · 2/385 · 4.5/12 | 131 · 0/316 · 0/9 |
| [Presentation](jkx-presentation-source-inventory.md) | [3](#presentation-evidence) | 271 · 2/817 · 3/4 | 232 · 24/687 · 2/4 | 271 · 2/896 · 2/4 | 234 · 0/875 · 0/4 |
| [Systems](jkx-systems-source-inventory.md) | [3](#systems-evidence) | 81 · 4/214 · 3.5/5 | 49 · 0/1060 · 0/1 | 117 · 1/776 · 1.5/5 | 62 · 0/1288 · 0/2 |
| [Npc](jkx-npc-source-inventory.md) | [5](#npc-evidence) | 612 · 5/713 · 6/6 | 0 · N/A · — | 539 · 0/908 · 0/6 | 609 · 0/726 · 0/6 |
| [Jedi](jkx-jedi-source-inventory.md) | [6](#jedi-evidence) | 56 · 7/56 · 7/7 | 0 · N/A · — | 52 · 0/84 · 0/7 | 0 · N/A · 0/7 |
| [Saber](jkx-saber-source-inventory.md) | [7](#saber-evidence) | 65 · 9/65 · 5.5/10 | 23 · 36/46 · 8.5/12 | 83 · 0/307 · 0/10 | 48 · 0/326 · 0/12 |
| [Weapon](jkx-weapon-source-inventory.md) | [12](#weapon-evidence) | 94 · 9/174 · 13/15 | 76 · 45/120 · 11/21 | 90 · 0/194 · 0/15 | 77 · 0/164 · 0/21 |
| [Force](jkx-force-source-inventory.md) | [13](#force-evidence) | 0 · N/A · 5.67/12 | 22 · 39/62 · 7/19 | 0 · N/A · 0/17 | 21 · 0/67 · 0/19 |
| [Mission](jkx-mission-source-inventory.md) | [8](#mission-evidence) | 66 · 8/800 · 11.33/15 | 0 · N/A · 0/1 | 61 · 6/581 · 7/15 | 56 · 0/767 · 0/13 |
| [Network](jkx-network-source-inventory.md) | [2](#network-evidence) | 34 · 0/67 · — | 28 · 7/71 · 1/3 | 35 · 0/80 · — | 28 · 2/112 · 0/6 |
| [Modes](jkx-modes-source-inventory.md) | [1](#modes-evidence) | 5 · 0/5 · — | 6 · 0/41 · 0/2 | 5 · 0/5 · — | 6 · 0/40 · 0/2 |
| [Bots](jkx-bots-source-inventory.md) | [6](#bots-evidence) | 0 · N/A · — | 19 · 6/904 · 7/11 | 0 · N/A · — | 19 · 1/914 · 0/11 |

Vehicles, customization and loadouts require explicit scope review before approval.

## Registered outcome weight

Recorded evidence comes from earlier reports. Only a passing run for the review baseline counts as verified. Fixture links identify available checks.

| Variant | Budget | Implemented | Partial | Missing | Blocked | Open | Recorded | Verified | Failed | Stale |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 97 | 71.33 | 9.83 | 0 | 0 | 15.83 | 12.5 | 0 | 0 | 0 |
| JK2MP | 97 | 40.5 | 9.5 | 13 | 0 | 34 | 27.5 | 0 | 0 | 0 |
| JK3SP | 105 | 15 | 2 | 0 | 1 | 87 | 14 | 0 | 0 | 0 |
| JK3MP | 126 | 0 | 0 | 9 | 0 | 117 | 0 | 0 | 0 | 0 |

## Responsibility evidence

81 responsibilities across 14 subsystems. Recorded revisions identify the report containing the observation. Open entries require comparison even if the variants share a function name.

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

[Back to subsystems](#subsystems) · 6 registered

#### jedi.attack

decision — Request an attack independently of controller admission

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_AttackDecide`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3500) → [`jkxJedi::AttackDecide`](../../src/game/jkx/ai/Jedi.cpp#L1917). decision implemented. M108 leaves move acceptance to the saber controller.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_AttackDecide`](../../references/OpenJK/code/game/AI_Jedi.cpp#L5252) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_AttackDecide`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4289) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.cloak

switch — Enter and leave cloak · timing — Set the two-second transition deadline

- [JK2SP](jkx-sp-parity.md#shadowtrooper-cloak-decisions-and-item-channel-audio) · specialized · [`Jedi_Cloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L182), [`Jedi_Decloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L197) → [`jkxJedi::SetCloaked`](../../src/game/jkx/ai/Jedi.cpp#L385). switch implemented, timing implemented. M082 merges the state changes. Actor eligibility is separate.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bot steering has no SP NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Cloak`](../../references/OpenJK/code/game/AI_Jedi.cpp#L578), [`Jedi_Decloak`](../../references/OpenJK/code/game/AI_Jedi.cpp#L593) → unassigned. switch open, timing open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Cloak`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L804), [`Jedi_Decloak`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L823) → unassigned. switch open, timing open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.distance

decision — Allow the distance phase to request an attack

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_CombatDistance`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L768) → [`jkxJedi::CombatDistance`](../../src/game/jkx/ai/Jedi.cpp#L5542). decision implemented. M094 keeps this request through final arbitration.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CombatDistance`](../../references/OpenJK/code/game/AI_Jedi.cpp#L1351) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CombatDistance`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1418) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.evade

decision — Choose a defensive response or leave the active action alone

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_EvasionSaber`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2593) → [`jkxJedi::EvasionSaber`](../../src/game/jkx/ai/Jedi.cpp#L3059). decision implemented. M105 considers Lightning, thrown blades and approach direction.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_EvasionSaber`](../../references/OpenJK/code/game/AI_Jedi.cpp#L4117) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_EvasionSaber`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3325) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.hunt

decision — End the decision tick on a successful hunt

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_Hunt`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L609) → [`jkxJedi::Hunt`](../../src/game/jkx/ai/Jedi.cpp#L5466). decision implemented. M090 distinguishes a hunt from an attempted jump.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Hunt`](../../references/OpenJK/code/game/AI_Jedi.cpp#L1034) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Hunt`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1257) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.timers

decision — Update roam, strafe and saber events before distance arbitration

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_CombatTimersUpdate`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3237) → [`jkxJedi::CombatTimersUpdate`](../../src/game/jkx/ai/Jedi.cpp#L5511). decision implemented. M098 consolidates the timer phase.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CombatTimersUpdate`](../../references/OpenJK/code/game/AI_Jedi.cpp#L4967) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CombatTimersUpdate`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4012) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

### Mission evidence

[Back to subsystems](#subsystems) · 8 registered

#### mission.affect

receiver — Resolve a single actor through the script alias · insert — Suspend the prior actor callback on INSERT

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`CSequencer::Affect`](../../references/OpenJK/codeJK2/icarus/Sequencer.cpp#L2128) → [`idEntity::Event_InsertAffect`](../../src/game/jkx/sp/script/AffectEvents.inl#L123). receiver implemented, insert implemented. M05 and M06 distinguish alias dispatch, prior thread suspension and named USE fan-out.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP does not run the campaign ICARUS sequencer.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`CSequencer::Affect`](../../references/OpenJK/code/icarus/Sequencer.cpp#L2239) → unassigned. receiver open, insert open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`CSequencer::Affect`](../../references/OpenJK/codemp/icarus/Sequencer.cpp#L2132) → unassigned. receiver open, insert open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.camera

move — Send scripted destinations to native camera interpolation · pan — Honor the complete retail pan direction contract

- [JK2SP](jkx-mission-source-inventory.md) · native · [`CGCam_Move`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L183), [`CGCam_Pan`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L226) → [`idThread::Event_CameraPan`](../../src/game/script/Script_Thread.cpp#L1973). move implemented, pan partial. M15 confirms endpoints alone cannot qualify pan interpolation.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast multiplayer has no campaign ICARUS task interpreter.
- [JK3SP](jkx-mission-source-inventory.md#academy-camera-and-visibility-adapters) · native · [`CGCam_Move`](../../references/OpenJK/code/cgame/cg_camera.cpp#L187), [`CGCam_Pan`](../../references/OpenJK/code/cgame/cg_camera.cpp#L230) → [`idThread::Event_CameraVector`](../../src/game/script/Script_Thread.cpp#L1985). move implemented, pan partial. The mixed-title run exercised camera requests. Exact interpolation remains separate. [move recorded · 20583a745](jkx-sp-parity.md#academy-camera-and-mixed-actor-qualification)
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`CGCam_Move`](../../references/OpenJK/codemp/icarus/Q3_Interface.cpp#L744), [`CGCam_Pan`](../../references/OpenJK/codemp/icarus/Q3_Interface.cpp#L739) → unassigned. move open, pan open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.objectives

show — Display a mission objective · complete — Mark it complete · isolate — Reject objectives belonging to another campaign

- [JK2SP](jkx-mission-source-inventory.md) · common · [`Q3_SetObjective`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L722) → [`idPlayer::SetObjective`](../../src/game/jkx/sp/script/Objectives.inl#L43). show implemented, complete implemented, isolate open. M12 dispatches converted objective names and updates player state.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Campaign objective progression is outside multiplayer match scoring.
- [JK3SP](jkx-mission-source-inventory.md#academy-objective-tables) · common · [`Q3_SetObjective`](../../references/OpenJK/code/game/Q3_Interface.cpp#L751) → [`idPlayer::SetObjective`](../../src/game/jkx/sp/script/Objectives.inl#L43). show implemented, complete implemented, isolate implemented. Yavin OBJ2 changed from state 1 to 3 and rejected a Kejim objective. [show recorded, complete recorded, isolate recorded · 20583a745](jkx-sp-parity.md#mission-owned-yavin-objectives)
- [JK3MP](jkx-mission-source-inventory.md) · N/A. Campaign objective progression is outside multiplayer match scoring.

#### mission.relay

forward — Use the authored target and retain the activator

- [JK2SP](jkx-mission-source-inventory.md) · native · [`target_relay_use`](../../references/OpenJK/codeJK2/game/g_target.cpp#L426) → [`jkxRelay::Event_UseGo`](../../src/game/jkx/sp/script/Relay.cpp#L65). forward implemented. M03 covers the relay. Multi-stage counter behavior needs separate review.
- [JK2MP](jkx-mission-source-inventory.md) · unresolved · [`target_relay_use`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_target.c#L368) → unassigned. forward open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`target_relay_use`](../../references/OpenJK/code/game/g_target.cpp#L424) → unassigned. forward open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`target_relay_use`](../../references/OpenJK/codemp/game/g_target.c#L502) → unassigned. forward open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.runner

delay — Schedule script execution with the activator · limits — Honor runner limits and cooldowns

- [JK2SP](jkx-mission-source-inventory.md) · native · [`target_scriptrunner_use`](../../references/OpenJK/codeJK2/game/g_target.cpp#L799) → [`jkxScriptRunner::Event_Run`](../../src/game/jkx/sp/script/ScriptRunner.cpp#L80). delay implemented, limits implemented. M02 passes the activator through the delayed Q4 event.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP has no campaign target_scriptrunner_use dispatch.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`target_scriptrunner_use`](../../references/OpenJK/code/game/g_target.cpp#L798) → unassigned. delay open, limits open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`target_scriptrunner_use`](../../references/OpenJK/codemp/game/g_target.c#L857) → unassigned. delay open, limits open. Review the retail caller and variant-specific rules before assigning credit.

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

#### mission.voice

dispatch — Schedule actor dialogue without extending an unrelated animation wait · audio — Match retail voice attenuation and mix

- [JK2SP](jkx-mission-source-inventory.md) · common · [`CTaskManager::Sound`](../../references/OpenJK/codeJK2/icarus/TaskManager.cpp#L1217) → [`idEntity::Event_StartSoundShader`](../../src/game/Entity.cpp#L6310). dispatch implemented, audio open. Kejim emitted nine cues and showed Jan and Kyle facial motion. Audio was muted. [Fixture](../../tools/tests/jkx_yavin_opening.py) [dispatch recorded · 20583a745](jkx-sp-parity.md#2026-12-12-yavin-cinematic-qualification)
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast multiplayer has no campaign ICARUS task interpreter.
- [JK3SP](jkx-mission-source-inventory.md) · common · [`CTaskManager::Sound`](../../references/OpenJK/code/icarus/TaskManager.cpp#L1216) → [`idEntity::Event_StartSoundShader`](../../src/game/Entity.cpp#L6310). dispatch implemented, audio open. Both language runs resolved the 19 opening lines. The former 51-second animation delay was absent. [Fixture](../../tools/tests/jkx_yavin_opening.py) [dispatch recorded · 20583a745](jkx-sp-parity.md#2026-12-12-yavin-cinematic-qualification)
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`CTaskManager::Sound`](../../references/OpenJK/codemp/icarus/TaskManager.cpp#L1215) → unassigned. dispatch open, audio open. Review the retail caller and variant-specific rules before assigning credit.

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

[Back to subsystems](#subsystems) · 5 registered

#### npc.advance

request — Advance under a scripted fight order

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_BSAdvanceFight`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L48) → [`jkxNPC::UpdateAdvanceFight`](../../src/game/jkx/ai/NPC_Weapon.cpp#L1037). request implemented. N04 separates advancing and cinematic fire permission.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSAdvanceFight`](../../references/OpenJK/code/game/NPC_behavior.cpp#L52) → unassigned. request open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSAdvanceFight`](../../references/OpenJK/codemp/game/NPC_behavior.c#L49) → unassigned. request open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.fire-lane

request — Check muzzle clearance before infantry fire

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_BSST_Attack`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L2399) → [`jkxNPC::UpdateInfantryCombat`](../../src/game/jkx/ai/Squad.cpp#L700). request implemented. N12 separates clearance, cover fire and the squad maneuver.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSST_Attack`](../../references/OpenJK/code/game/AI_Stormtrooper.cpp#L2258) → unassigned. request open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSST_Attack`](../../references/OpenJK/codemp/game/NPC_AI_Stormtrooper.c#L2445) → unassigned. request open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.investigate

request — Handle a suspicious infantry alert

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_ST_InvestigateEvent`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L760) → [`jkxStormtrooper::InvestigateEvent`](../../src/game/jkx/ai/Stormtrooper.cpp#L190). request implemented. N11 separates investigation from immediate acquisition.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_ST_InvestigateEvent`](../../references/OpenJK/code/game/AI_Stormtrooper.cpp#L875) → unassigned. request open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_ST_InvestigateEvent`](../../references/OpenJK/codemp/game/NPC_AI_Stormtrooper.c#L800) → unassigned. request open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.leader

distance — Follow a leader within the desired distance · combat — Keep the leader while selecting an opponent

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_BSFollowLeader`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L543) → [`jkxNPC::FollowingLeader`](../../src/game/jkx/ai/NPC.cpp#L1577). distance implemented, combat implemented. N03 separates follow, back-away, visibility and opponent decisions for Jan. This does not establish obstacle recovery.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bot steering has no SP NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSFollowLeader`](../../references/OpenJK/code/game/NPC_behavior.cpp#L748) → unassigned. distance open, combat open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSFollowLeader`](../../references/OpenJK/codemp/game/NPC_behavior.c#L542) → unassigned. distance open, combat open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.orders

request — Keep an authored order distinct from the current SDK action

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_BehaviorSet_Default`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1220) → [`jkxNPC::SetBehaviorOrder`](../../src/game/jkx/ai/NPC.cpp#L2117). request implemented. N02 separates authored orders from the active movement and animation states.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BehaviorSet_Default`](../../references/OpenJK/code/game/NPC.cpp#L1314) → unassigned. request open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BehaviorSet_Default`](../../references/OpenJK/codemp/game/NPC.c#L907) → unassigned. request open. Review the retail caller and variant-specific rules before assigning credit.

### Player evidence

[Back to subsystems](#subsystems) · 6 registered

#### player.air-move

integrate — Integrate airborne velocity after movement requests

- [JK2SP](jkx-player-source-inventory.md) · native · [`PM_AirMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1735) → [`idPhysics_Player::AirMove`](../../src/game/physics/Physics_Player.cpp#L750). integrate implemented. P02 uses Q4 contacts and command axes.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_AirMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1480) → [`idPhysics_Player::AirMove`](../../src/game/physics/Physics_Player.cpp#L750). integrate implemented. The native player physics integrates the command. No credit for separate Force eligibility.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_AirMove`](../../references/OpenJK/code/game/bg_pmove.cpp#L2867) → unassigned. integrate open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_AirMove`](../../references/OpenJK/codemp/game/bg_pmove.c#L3037) → unassigned. integrate open. Review the retail caller and variant-specific rules before assigning credit.

#### player.force-jump

ascent — Extend held ascent at the selected rank · restrictions — Apply variant-specific eligibility and interruption rules

- [JK2SP](jkx-sp-parity.md#player-force-jump-and-elevated-landing) · specialized · [`PM_CheckJump`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L600) → [`ExtendForceJump`](../../src/game/jkx/gamesys/ForceJump.inl#L79). ascent implemented, restrictions partial. Pit measured four rank heights. Audit the remaining interruption cases separately. [Fixture](../../tools/tests/force_jump_runtime.py) [ascent recorded · 20583a745](jkx-sp-parity.md#player-force-jump-and-elevated-landing)
- [JK2MP](jkx-jk2mp-crosswalk.md#gameplay-implications) · specialized · [`PM_CheckJump`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L630) → [`jkxMultiplayerPlayer::CheckGroundJump`](../../src/game/jkx/mp/Player.cpp#L714). ascent implemented, restrictions partial. Server and owner exercised ranks 1–3. Mode restrictions remain open. [Fixture](../../tools/tests/jkx_mp_prediction.py) [ascent recorded · 2553c3136](jkx-mp-parity.md#ranked-saber-flight-and-held-jump)
- [JK3SP](jkx-player-source-inventory.md#four-way-source-candidates) · unresolved · [`PM_CheckJump`](../../references/OpenJK/code/game/bg_pmove.cpp#L1062) → unassigned. ascent open, restrictions open. Compare Academy acrobatics and jump gates.
- [JK3MP](jkx-player-source-inventory.md#four-way-source-candidates) · unresolved · [`PM_CheckJump`](../../references/OpenJK/codemp/game/bg_pmove.c#L1757) → unassigned. ascent open, restrictions open. Review prediction and vehicle restrictions.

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

#### player.walk-move

integrate — Integrate ground movement and step across obstacles

- [JK2SP](jkx-player-source-inventory.md) · native · [`PM_WalkMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1854) → [`idPhysics_Player::WalkMove`](../../src/game/physics/Physics_Player.cpp#L796). integrate implemented. P02 uses Q4 contacts and command axes.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_WalkMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1555) → [`idPhysics_Player::WalkMove`](../../src/game/physics/Physics_Player.cpp#L796). integrate implemented. The native player physics integrates the command. No credit for separate Force eligibility.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_WalkMove`](../../references/OpenJK/code/game/bg_pmove.cpp#L3058) → unassigned. integrate open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_WalkMove`](../../references/OpenJK/codemp/game/bg_pmove.c#L3274) → unassigned. integrate open. Review the retail caller and variant-specific rules before assigning credit.

### Presentation evidence

[Back to subsystems](#subsystems) · 3 registered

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

#### presentation.match-board

rows — Draw local scores and spectator rows · awards — Show retail tournament awards

- [JK2SP](jkx-presentation-source-inventory.md) · N/A. This check concerns multiplayer session rules only.
- [JK2MP](jkx-presentation-source-inventory.md) · native · [`CG_DrawScoreboard`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3415) → [`jkxClassicMatchHud::DrawScoreboard`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L270). rows implemented, awards missing. FFA showed tied standings and local highlighting. Late Duel join produced a spectator row. [rows recorded · 2553c3136](jkx-mp-parity.md#loopback-evidence-december-13-2026)
- [JK3SP](jkx-presentation-source-inventory.md) · N/A. This check concerns multiplayer session rules only.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawScoreboard`](../../references/OpenJK/codemp/cgame/cg_draw.c#L6653) → unassigned. rows open, awards open. Review the retail caller and variant-specific rules before assigning credit.

### Saber evidence

[Back to subsystems](#subsystems) · 7 registered

#### saber.contact

damage — Apply a held blade hit to a player · timing — Match all damage and reaction windows

- [JK2SP](jkx-sp-parity.md#player-saber-contact-in-pit) · common · [`WP_SaberDamageTrace`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2517), [`WP_SaberApplyDamage`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L746) → [`jkxSaberMoveController::ResolveContacts`](../../src/game/jkx/weapon/SaberMoveController.cpp#L3278). damage implemented, timing partial. Pit recorded player health losses. Shared damage delivery leaves window parity separate. [damage recorded · 20583a745](jkx-sp-parity.md#player-saber-contact-in-pit)
- [JK2MP](jkx-jk2mp-crosswalk.md#gameplay-implications) · common · [`CheckSaberDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1011) → [`jkxSaberMoveController::ResolveContacts`](../../src/game/jkx/weapon/SaberMoveController.cpp#L3278). damage implemented, timing partial. Server and victim both reached 74 HP. Speculative reactions can precede correction. [damage recorded · 2553c3136](jkx-mp-parity.md#free-for-all-saber-contact)
- [JK3SP](jkx-saber-source-inventory.md#four-way-source-candidates) · unresolved · [`WP_SaberDamageTrace`](../../references/OpenJK/code/game/wp_saber.cpp#L4499), [`WP_SaberApplyDamage`](../../references/OpenJK/code/game/wp_saber.cpp#L1326) → unassigned. damage open, timing open. Separate dual and staff contact rules from single saber evidence.
- [JK3MP](jkx-saber-source-inventory.md#four-way-source-candidates) · unresolved · [`CheckSaberDamage`](../../references/OpenJK/codemp/game/w_saber.c#L3835) → unassigned. damage open, timing open. Review authoritative multi-blade contact and prediction.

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

#### saber.lock-entry

admit — Admit a compatible blade lock · align — Match all orientation and clearance exceptions

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`WP_SabersCheckLock`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2078) → [`jkxSaberMoveController::BeginSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2481). admit implemented, align partial. Pit established paired lock entry and restored contest frames. [admit recorded · 20583a745](jkx-sp-parity.md#player-saber-contact-in-pit)
- [JK2MP](jkx-saber-source-inventory.md) · specialized · [`WP_SabersCheckLock`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L660) → [`SaberLockMode`](../../src/game/jkx/jk2mp/SaberContact.h#L272). admit implemented, align partial. The server admitted a top lock at 23,808 ms. Both clients followed BF2/BF1. [admit recorded · 2553c3136](jkx-mp-parity.md#jk2mp-paired-duel-contest)
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SabersCheckLock`](../../references/OpenJK/code/game/wp_saber.cpp#L3571) → unassigned. admit open, align open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`WP_SabersCheckLock`](../../references/OpenJK/codemp/game/w_saber.c#L1459) → unassigned. admit open, align open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.lunge

lunge — Choose the fast crouching lunge and apply forward launch

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`PM_SaberLungeAttackMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1320) → [`jkxWeaponSaber::SelectSpecial`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2212). lunge implemented. M007 separates player selection and Jedi positional requests.
- [JK2MP](jkx-saber-source-inventory.md) · specialized · [`PM_SaberLungeAttackMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L973) → [`jkxWeaponSaber::SelectSpecial`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2212). lunge implemented. Server and owner selected BOTH_LUNGE2_B__T_ under impairment. [lunge recorded · 2553c3136](jkx-mp-parity.md#grounded-saber-special-movement)
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberLungeAttackMove`](../../references/OpenJK/code/game/bg_panimate.cpp#L2484) → unassigned. lunge open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberLungeAttackMove`](../../references/OpenJK/codemp/game/bg_saber.c#L1776) → unassigned. lunge open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.mp-reach

rear — Trace the 128-unit rear client hull · front — Trace the 200-unit forward client hull

- [JK2SP](jkx-saber-source-inventory.md) · N/A. This row measures the MP client hull queries. SP target selection is separate.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PM_CanBackstab`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L860), [`PM_SomeoneInFront`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L947) → [`TraceSaberOpponent`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2199). rear implemented, front implemented. Both sweeps ignore the wielder and use yaw-only facing. The attack choice itself is separate.
- [JK3SP](jkx-saber-source-inventory.md) · N/A. Academy SP uses the campaign target selection path.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_CanBackstab`](../../references/OpenJK/codemp/game/bg_saber.c#L1565), [`PM_SomeoneInFront`](../../references/OpenJK/codemp/game/bg_saber.c#L1745) → unassigned. rear open, front open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.transition

range — Recognize the inclusive transition move range

- [JK2SP](jkx-saber-source-inventory.md) · common · [`PM_SaberInTransition`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L626) → [`jkxSaberMoveController::Phase`](../../src/game/jkx/weapon/SaberMoveController.cpp#L369). range implemented. M018 maps move predicates to the controller phase.
- [JK2MP](jkx-jk2mp-crosswalk.md) · common · [`PM_SaberInTransition`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L542) → [`jkxSaberMoveController::Phase`](../../src/game/jkx/weapon/SaberMoveController.cpp#L369). range implemented. The MP comparison confirms the LS_T1_BR__R through LS_T1_BL__L range.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberInTransition`](../../references/OpenJK/code/game/bg_panimate.cpp#L1362) → unassigned. range open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberInTransition`](../../references/OpenJK/codemp/game/bg_panimate.c#L1622) → unassigned. range open. Review the retail caller and variant-specific rules before assigning credit.

### Systems evidence

[Back to subsystems](#subsystems) · 3 registered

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

### Weapon evidence

[Back to subsystems](#subsystems) · 12 registered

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

#### weapon.detpack

mount — Attach a charge · remote — Detonate owned charges on alternate fire

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_DropDetPack`](../../references/OpenJK/codeJK2/game/wp_det_pack.cpp#L63) → [`jkxWeaponDetPack::ProcessTrigger`](../../src/game/jkx/weapon/WeaponDetPack.cpp#L37). mount implemented, remote implemented. W18 routes alternate input to already placed projectiles.
- [JK2MP](jkx-weapon-source-inventory.md) · specialized · [`WP_DropDetPack`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2407) → [`jkxDeployedCharge::Launch`](../../src/game/jkx/weapon/DeployedCharge.cpp#L79). mount implemented, remote open. The later fixture closed the 256–272 ms arming delay. Remote detonation is a separate check. [mount recorded · 2553c3136](jkx-mp-parity.md#deployment-reconciliation)
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_DropDetPack`](../../references/OpenJK/code/game/wp_det_pack.cpp#L61) → unassigned. mount open, remote open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_DropDetPack`](../../references/OpenJK/codemp/game/g_weapon.c#L2994) → unassigned. mount open, remote open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.disruptor

release — Release scoped charge into native hitscan · penetration — Match penetration through all target types

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_DisruptorAltFire`](../../references/OpenJK/codeJK2/game/wp_disruptor.cpp#L167) → [`jkxWeaponDisruptor::DisruptorAltFire`](../../src/game/jkx/weapon/WeaponDisruptor.cpp#L58). release implemented, penetration partial. W10 prepares penetration separately from beam rendering.
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_DisruptorAltFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L522) → unassigned. release open, penetration open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_DisruptorAltFire`](../../references/OpenJK/code/game/wp_disruptor.cpp#L146) → unassigned. release open, penetration open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_DisruptorAltFire`](../../references/OpenJK/codemp/game/g_weapon.c#L712) → unassigned. release open, penetration open. Review the retail caller and variant-specific rules before assigning credit.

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

#### weapon.sentry

spawn — Deploy a single authoritative sentry · repeat — Refuse duplicate placement without losing the pickup

- [JK2SP](jkx-weapon-source-inventory.md) · N/A. This check covers MP holdable requests and reconciliation. Campaign inventory uses separate rules.
- [JK2MP](jkx-weapon-source-inventory.md) · specialized · [`ItemUse_Sentry`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_items.c#L982) → [`jkxMultiplayerPlayer::UseSentry`](../../src/game/jkx/mp/Player.cpp#L1554). spawn implemented, repeat implemented. All peers saw entity 46. Only the server fired. [spawn recorded, repeat recorded · 2553c3136](jkx-mp-parity.md#personal-sentry-deployment-and-reconciliation)
- [JK3SP](jkx-weapon-source-inventory.md) · N/A. This check covers MP holdable requests and reconciliation. Campaign inventory uses separate rules.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`ItemUse_Sentry`](../../references/OpenJK/codemp/game/g_items.c#L1050) → unassigned. spawn open, repeat open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.thermal

warning — Delay the warning and timed explosion · impact — Detonate the impact throw without a timed warning

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_FireThermalDetonator`](../../references/OpenJK/codeJK2/game/wp_thermal.cpp#L269) → [`jkxThermalProjectile::ThermalThink`](../../src/game/jkx/weapon/ThermalProjectile.cpp#L48). warning implemented, impact implemented. Pit timed throws warned after 4,320 ms. Alternate throws detonated on impact. [warning recorded, impact recorded · 20583a745](jkx-sp-parity.md#thermal-detonator-projectile)
- [JK2MP](jkx-weapon-source-inventory.md) · specialized · [`WP_FireThermalDetonator`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1730) → [`jkxThermalProjectile::Explode`](../../src/game/jkx/weapon/ThermalProjectile.cpp#L90). warning implemented, impact implemented. The timed throw warned at 3,008 ms and exploded at 3,520 ms. The impact throw ended after 544 ms. [warning recorded, impact recorded · 2553c3136](jkx-mp-parity.md#jk2mp-thermal-timing-and-terminal-snapshots)
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireThermalDetonator`](../../references/OpenJK/code/game/wp_thermal.cpp#L299) → unassigned. warning open, impact open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireThermalDetonator`](../../references/OpenJK/codemp/game/g_weapon.c#L2069) → unassigned. warning open, impact open. Review the retail caller and variant-specific rules before assigning credit.

### World evidence

[Back to subsystems](#subsystems) · 6 registered

#### world.activate

targets — Forward the original activator to named targets

- [JK2SP](jkx-world-source-inventory.md) · native · [`G_UseTargets`](../../references/OpenJK/codeJK2/game/g_utils.cpp#L590) → [`idEntity::ActivateNamedTargets`](../../src/game/jkx/sp/script/AffectEvents.inl#L136). targets implemented. E02 handles named activation separately from touch filtering.
- [JK2MP](jkx-world-source-inventory.md) · unresolved · [`G_UseTargets`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L299) → unassigned. targets open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-world-source-inventory.md) · unresolved · [`G_UseTargets`](../../references/OpenJK/code/game/g_utils.cpp#L659) → unassigned. targets open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-world-source-inventory.md) · unresolved · [`G_UseTargets`](../../references/OpenJK/codemp/game/g_utils.c#L618) → unassigned. targets open. Review the retail caller and variant-specific rules before assigning credit.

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

#### world.effects

emit — Spawn the supported environmental runners · presentation — Reproduce image orientation and audio

- [JK2SP](jkx-world-source-inventory.md) · unresolved · [`SP_fx_runner`](../../references/OpenJK/codeJK2/game/g_fx.cpp#L230) → unassigned. emit open, presentation open. Review the retail caller and variant-specific rules before assigning credit.
- [JK2MP](jkx-world-source-inventory.md) · unresolved · [`SP_fx_runner`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_misc.c#L1501) → unassigned. emit open, presentation open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-world-source-inventory.md#academy-interactive-trees-and-effects) · native · [`SP_fx_runner`](../../references/OpenJK/code/game/g_fx.cpp#L234) → [`rvEffect::Spawn`](../../src/game/Effect.cpp#L41). emit implemented, presentation partial. Yavin1b had runners 570, 618, 10 and 591. Orientation and interpolation are approximations. Sound was unqualified. [Fixture](../../tools/tests/jkx_yavin_companion.py) [emit recorded · 20583a745](jkx-sp-parity.md#2026-12-12--yavin1b-saber-input)
- [JK3MP](jkx-world-source-inventory.md) · unresolved · [`SP_fx_runner`](../../references/OpenJK/codemp/game/g_misc.c#L2504) → unassigned. emit open, presentation open. Review the retail caller and variant-specific rules before assigning credit.

#### world.shield-station

packet — Transfer a station packet and decrement the reservoir · debounce — Enforce the transfer interval

- [JK2SP](jkx-world-source-inventory.md) · specialized · [`shield_power_converter_use`](../../references/OpenJK/codeJK2/game/g_misc.cpp#L1845) → [`jkxFloorStation::Event_Use`](../../src/game/jkx/entity/FloorStation.cpp#L49). packet implemented, debounce implemented. E04 keeps station_remaining and station_next_ms independent of the audio loop.
- [JK2MP](jkx-world-source-inventory.md) · unresolved · [`shield_power_converter_use`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_misc.c#L749) → unassigned. packet open, debounce open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-world-source-inventory.md) · unresolved · [`shield_power_converter_use`](../../references/OpenJK/code/game/g_misc.cpp#L2021) → unassigned. packet open, debounce open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-world-source-inventory.md) · unresolved · [`shield_power_converter_use`](../../references/OpenJK/codemp/game/g_misc.c#L1281) → unassigned. packet open, debounce open. Review the retail caller and variant-specific rules before assigning credit.

#### world.tree-passage

passage — Open the blocked route after a scripted collision change · second — Route the companion across the second fallen tree

- [JK2SP](jkx-world-source-inventory.md) · N/A. These tree crossing outcomes depend on the Academy Yavin1b encounters.
- [JK2MP](jkx-world-source-inventory.md) · N/A. Outcast multiplayer has no campaign ICARUS task interpreter.
- [JK3SP](jkx-mission-source-inventory.md#dynamic-callback-linkage-and-tree-solidity) · specialized · [`Q3_SetSolid`](../../references/OpenJK/code/game/Q3_Interface.cpp#L5624) → [`idEntity::Event_MakeNonSolid`](../../src/game/jkx/sp/script/PropertyEvents.inl#L70). passage implemented, second open. The first route opened and Rosh advanced after the player moved clear. The test did not cover continuous traversal or his second crossing. [Fixture](../../tools/tests/jkx_yavin_companion.py) [passage recorded · 20583a745](jkx-sp-parity.md#2026-12-12--yavin1b-saber-input)
- [JK3MP](jkx-world-source-inventory.md) · N/A. Yavin1b campaign crossings are outside Academy match rules.

## Reproduction

Edit the [register](../../tools/jkx/parity.json). From the repository root with the local reference trees and inventory parser dependencies installed, run

```text
python tools/jkx/gameplay_inventory.py
python tools/jkx/jk2mp_crosswalk.py
python tools/jkx/parity.py --write
python tools/jkx/parity.py --check
```

Use `--audit` to export per-definition assignments and scope hashes to `.tmp/jkx-parity-audit.json`. Approve only a reviewed, complete allocation. See the [scoring rules](roadmap/jkx.md#scoring-rules).
