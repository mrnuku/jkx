# JKX gameplay parity

Review baseline `b8d3fe851`. JK2SP `260c59c2` · JK2MP `85f5846` · JK3SP `260c59c2` · JK3MP `260c59c2`

[60% review criteria](roadmap/jkx.md#phase-3--60-architecture-review) · [Source inventory](jkx-gameplay-inventory.md) · [Outcast MP review](jkx-jk2mp-crosswalk.md) · [Campaign evidence](jkx-sp-parity.md) · [Multiplayer evidence](jkx-mp-parity.md)

## Milestone

Pending means the responsibility register is incomplete. Only reviewed scope unlocks implementation percentages. Each variant must reach 60% independently and pass the roadmap's gameplay and system gates.

| Variant | Cited | Cross-linked¹ | Reviewed / eligible | Assigned | Unassigned | Implementation | Verified / implemented | Verified / scope | Change | 60% score |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| JK2SP | 1,607 | 496 | 253 / 3,487 | 521 | 2,966 | Pending | Pending | Pending | — | Pending |
| JK2MP | 838 | 245 | 267 / 3,382 | 341 | 3,041 | Pending | Pending | Pending | — | Pending |
| JK3SP | 1,585 | — | 19 / 4,649 | 512 | 4,137 | Pending | Pending | Pending | — | Pending |
| JK3MP | 1,555 | — | 4 / 6,006 | 535 | 5,471 | Pending | Pending | Pending | — | Pending |

¹ Cross-linked counts distinct Outcast definitions listed with JKX functions in numbered SP rows or MP decision, partial and native mappings. This includes adjacent responsibilities and partial ports. Each definition counts once even when several reports cite it. Academy lacks this structured pairing import. Cited includes name candidates. Assigned counts distinct source definitions attached to registered responsibilities, including unresolved candidates. Reviewed counts semantic dispositions imported from the JK2MP crosswalk plus explicit definition reviews, counted once. Other prose findings await indexing. An unassigned definition may already have working code.

Excluded parser captures named `if` in column order: 0, 3, 1, 9. Inactive definitions: 0, 3, 0, 0.

## Subsystems

Each cell shows raw citations · reviewed / eligible definitions by primary source file · implemented / registered outcome weight by responsibility. A dash means no budget registered. Partial, missing, blocked and open outcomes earn no implementation credit. A narrow pilot can cover its entire budget while most of a subsystem remains unreviewed.

| Subsystem | Responsibilities | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---:|---:|---:|---:|---:|
| [Player](jkx-player-source-inventory.md) | [30](#player-evidence) | 161 · 23/243 · 9.33/32 | 82 · 41/203 · 21/33 | 155 · 1/387 · 0/33 | 90 · 0/367 · 0/33 |
| [Combat](jkx-combat-source-inventory.md) | [6](#combat-evidence) | 25 · 4/42 · 4/7 | 14 · 1/28 · 0/7 | 25 · 0/46 · 0/7 | 17 · 0/43 · 0/7 |
| [World](jkx-world-source-inventory.md) | [19](#world-evidence) | 136 · 18/291 · 16.33/27 | 124 · 0/160 · 0/17 | 151 · 3/385 · 4.5/30 | 131 · 0/316 · 0/19 |
| [Presentation](jkx-presentation-source-inventory.md) | [26](#presentation-evidence) | 271 · 18/817 · 11/18 | 232 · 25/687 · 3/27 | 271 · 4/896 · 2/18 | 234 · 0/875 · 0/27 |
| [Systems](jkx-systems-source-inventory.md) | [7](#systems-evidence) | 81 · 7/214 · 6.5/10 | 50 · 0/1060 · 0/5 | 118 · 1/776 · 1.5/10 | 63 · 0/1288 · 0/6 |
| [Npc](jkx-npc-source-inventory.md) | [41](#npc-evidence) | 613 · 63/713 · 39.5/51 | 0 · N/A · 0/1 | 539 · 4/908 · 2/48 | 609 · 0/726 · 0/51 |
| [Jedi](jkx-jedi-source-inventory.md) | [38](#jedi-evidence) | 56 · 39/56 · 39/41 | 0 · N/A · 0/1 | 52 · 0/84 · 0/41 | 0 · N/A · 0/41 |
| [Saber](jkx-saber-source-inventory.md) | [58](#saber-evidence) | 65 · 30/65 · 34.5/62 | 23 · 36/46 · 24.5/73 | 83 · 0/307 · 1/64 | 48 · 1/326 · 0/75 |
| [Weapon](jkx-weapon-source-inventory.md) | [28](#weapon-evidence) | 94 · 25/174 · 27/36 | 76 · 45/120 · 18/45 | 90 · 0/194 · 0/36 | 77 · 0/164 · 0/45 |
| [Force](jkx-force-source-inventory.md) | [22](#force-evidence) | 0 · N/A · 6.67/20 | 22 · 40/62 · 7/27 | 0 · N/A · 0/25 | 21 · 0/67 · 0/27 |
| [Mission](jkx-mission-source-inventory.md) | [28](#mission-evidence) | 66 · 24/800 · 31.33/43 | 0 · N/A · 0/2 | 61 · 6/581 · 9/43 | 56 · 0/767 · 0/33 |
| [Network](jkx-network-source-inventory.md) | [10](#network-evidence) | 34 · 1/67 · — | 28 · 8/71 · 7/11 | 35 · 0/80 · — | 28 · 2/112 · 0/14 |
| [Modes](jkx-modes-source-inventory.md) | [7](#modes-evidence) | 5 · 1/5 · — | 6 · 0/41 · 1/8 | 5 · 0/5 · — | 6 · 0/40 · 0/8 |
| [Bots](jkx-bots-source-inventory.md) | [22](#bots-evidence) | 0 · N/A · — | 181 · 71/904 · 9/27 | 0 · N/A · — | 175 · 1/915 · 0/27 |

Vehicles, customization and loadouts require explicit scope review before approval.

## Outcast crosswalk coverage

Each row counts distinct retail definitions paired with JKX in that report. A function can appear in several reports. The milestone counts it once. Assignment links a function to a responsibility. Review also includes partial and native findings. Neither establishes gameplay verification. Unnumbered findings and name candidates remain outside this table.

| Report | Paired | Assigned | Unassigned | Reviewed |
|---|---:|---:|---:|---:|
| [MP crosswalk](jkx-jk2mp-crosswalk.md) | 245 | 222 | 23 | 245 |
| [Combat](jkx-combat-source-inventory.md) | 5 | 5 | 0 | 4 |
| [Force](jkx-force-source-inventory.md) | 30 | 30 | 0 | 16 |
| [Jedi](jkx-jedi-source-inventory.md) | 57 | 57 | 0 | 39 |
| [Mission](jkx-mission-source-inventory.md) | 65 | 65 | 0 | 35 |
| [Npc](jkx-npc-source-inventory.md) | 84 | 84 | 0 | 61 |
| [Player](jkx-player-source-inventory.md) | 13 | 13 | 0 | 8 |
| [Presentation](jkx-presentation-source-inventory.md) | 28 | 28 | 0 | 11 |
| [Saber](jkx-saber-source-inventory.md) | 226 | 226 | 0 | 93 |
| [Systems](jkx-systems-source-inventory.md) | 14 | 14 | 0 | 6 |
| [Weapon](jkx-weapon-source-inventory.md) | 49 | 49 | 0 | 23 |
| [World](jkx-world-source-inventory.md) | 22 | 22 | 0 | 16 |

## Registered outcome weight

Recorded evidence comes from earlier reports. Only a passing run for the review baseline counts as verified. Fixture links identify available checks.

| Variant | Budget | Implemented | Partial | Missing | Blocked | Open | Recorded | Verified | Failed | Stale |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 347 | 225.17 | 29.5 | 0 | 1.5 | 90.83 | 53 | 0 | 0 | 0 |
| JK2MP | 284 | 90.5 | 62.5 | 15 | 0 | 116 | 55.5 | 0 | 0 | 0 |
| JK3SP | 355 | 20 | 2 | 2 | 1 | 330 | 16 | 0 | 0 | 0 |
| JK3MP | 413 | 0 | 0 | 12 | 0 | 401 | 0 | 0 | 0 | 0 |

## Decision ownership

Count each registered outcome once, including partial work. Q4 owns inherited decisions, JKX owns mod decisions even when calling native services, and Q4+JKX means both supply rules. Retain and extract subdivide the mixed column. SDK share counts Q4 and mixed among attributed outcomes only. Missing and unresolved stay visible. Exclusions are omitted. These unweighted counts measure neither code volume nor parity.

| Variant | Q4 | Q4+JKX | JKX | Missing | Unresolved | Retain | Extract | SDK share |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 11 | 11 | 235 | 0 | 93 | 11 | 0 | 8.6% |
| JK2MP | 25 | 6 | 124 | 14 | 117 | 3 | 3 | 20.0% |
| JK3SP | 0 | 8 | 14 | 2 | 334 | 8 | 0 | 36.4% |
| JK3MP | 0 | 0 | 0 | 10 | 403 | 0 | 0 | — |

Each subsystem links to its decision matrix. Cells give Q4 / Q4+JKX / JKX counts. A dash means no attributed outcomes.

| Subsystem | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---|---|---|---|
| [Bots](jkx-bots-source-inventory.md#decision-ownership) | — | 3 / 4 / 20 | — | — |
| [Combat](jkx-combat-source-inventory.md#decision-ownership) | 1 / 1 / 3 | — | — | — |
| [Force](jkx-force-source-inventory.md#decision-ownership) | 0 / 0 / 18 | 0 / 0 / 20 | — | — |
| [Jedi](jkx-jedi-source-inventory.md#decision-ownership) | 0 / 0 / 40 | — | — | — |
| [Mission](jkx-mission-source-inventory.md#decision-ownership) | 1 / 5 / 29 | — | 0 / 3 / 8 | — |
| [Modes](jkx-modes-source-inventory.md#decision-ownership) | — | 0 / 0 / 1 | — | — |
| [Network](jkx-network-source-inventory.md#decision-ownership) | — | 4 / 2 / 4 | — | — |
| [Npc](jkx-npc-source-inventory.md#decision-ownership) | 0 / 1 / 41 | — | 0 / 0 / 2 | — |
| [Player](jkx-player-source-inventory.md#decision-ownership) | 3 / 2 / 6 | 18 / 0 / 6 | — | — |
| [Presentation](jkx-presentation-source-inventory.md#decision-ownership) | 0 / 0 / 12 | 0 / 0 / 13 | 0 / 0 / 2 | — |
| [Saber](jkx-saber-source-inventory.md#decision-ownership) | 0 / 0 / 41 | 0 / 0 / 39 | 0 / 0 / 1 | — |
| [Systems](jkx-systems-source-inventory.md#decision-ownership) | 3 / 2 / 1 | — | 0 / 1 / 0 | — |
| [Weapon](jkx-weapon-source-inventory.md#decision-ownership) | 0 / 0 / 28 | 0 / 0 / 21 | — | — |
| [World](jkx-world-source-inventory.md#decision-ownership) | 3 / 0 / 16 | — | 0 / 4 / 1 | — |

### Academy ownership planning

One plan per applicable responsibility. Confirmed requires a matching observed path. Expected records a proposed owner supported by retail evidence. Undecided leaves the choice open. Plans contribute zero coverage or verification credit.

| Variant | Confirmed Q4 | Confirmed mixed | Confirmed JKX | Expected Q4 | Expected mixed | Expected JKX | Undecided |
|---|---:|---:|---:|---:|---:|---:|---:|
| JK3SP | 0 | 4 | 10 | 0 | 0 | 1 | 258 |
| JK3MP | 0 | 0 | 0 | 0 | 1 | 2 | 318 |

## Responsibility evidence

342 responsibilities across 14 subsystems. Recorded revisions identify the report containing the observation. Open entries require comparison even if the variants share a function name.

### Bots evidence

[Back to subsystems](#subsystems) · 22 registered

#### bots.aim

decision — Apply skill, turn speed and target leading to the view command

- [JK2SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK2MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · specialized · [`BotChangeViewAngles`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L460), [`BotAimLeading`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4411), [`BotAimOffsetGoalAngles`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4490) → [`jkxOutcastBot::StandardBotAI`](../../src/game/jkx/jk2mp/ai/Bot.cpp#L135). decision partial. Turn rates, bias and supported projectile leading use retail profile and velocity input. Verify accuracy distributions.
- [JK3SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK3MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · unresolved · [`BotChangeViewAngles`](../../references/OpenJK/codemp/game/ai_main.c#L486), [`BotAimLeading`](../../references/OpenJK/codemp/game/ai_main.c#L4642), [`BotAimOffsetGoalAngles`](../../references/OpenJK/codemp/game/ai_main.c#L4722) → unassigned. decision open. Academy dispatch remains disabled. Compare these candidates independently.

#### bots.attachment

decision — Account for relationships when selecting an opponent or avenging a death

- [JK2SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK2MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · specialized · [`PassLovedOneCheck`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1971), [`BotLovedOneDied`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5099), [`BotDeathNotify`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5176), [`ParseEmotionalAttachments`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L517) → [`jkxBotPersonality::PassLovedOneCheck`](../../src/game/jkx/jk2mp/ai/BotPersonality.cpp#L105). decision partial. FFA ignores attachment levels below two. Friend deaths accumulate revenge and improve aim. No team behavior.
- [JK3SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK3MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · unresolved · [`PassLovedOneCheck`](../../references/OpenJK/codemp/game/ai_main.c#L2102), [`BotLovedOneDied`](../../references/OpenJK/codemp/game/ai_main.c#L5350), [`BotDeathNotify`](../../references/OpenJK/codemp/game/ai_main.c#L5425), [`ParseEmotionalAttachments`](../../references/OpenJK/codemp/game/ai_util.c#L537) → unassigned. decision open. Academy dispatch remains disabled. Compare these candidates independently.

#### bots.chat

decision — Choose an eligible event line and address the correct player

- [JK2SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK2MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · specialized · [`BotReplyGreetings`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5397), [`BotDoChat`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L328), [`ReadChatGroups`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L574) → [`jkxBotPersonality::BotDoChat`](../../src/game/jkx/jk2mp/ai/BotPersonality.cpp#L113). decision partial. Native kill and death chat with chance, substitutions, delayed delivery and cancellation. Greetings and responses remain open.
- [JK3SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK3MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · unresolved · [`BotReplyGreetings`](../../references/OpenJK/codemp/game/ai_main.c#L5653), [`BotDoChat`](../../references/OpenJK/codemp/game/ai_util.c#L348), [`ReadChatGroups`](../../references/OpenJK/codemp/game/ai_util.c#L594) → unassigned. decision open. Academy dispatch remains disabled. Compare these candidates independently.

#### bots.dispatch

decision — Arbitrate FFA intent before submitting one player command

- [JK2SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK2MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · specialized · [`BotInputToUserCommand`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L512), [`BotUpdateInput`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L608), [`BotAI`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L671), [`StandardBotAI`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5647) → [`jkxOutcastBot::StandardBotAI`](../../src/game/jkx/jk2mp/ai/Bot.cpp#L135). decision partial. One JKX command owner per active FFA slot. Some tactical arbitration remains partial.
- [JK3SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK3MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · unresolved · [`BotInputToUserCommand`](../../references/OpenJK/codemp/game/ai_main.c#L553), [`BotUpdateInput`](../../references/OpenJK/codemp/game/ai_main.c#L664), [`BotAI`](../../references/OpenJK/codemp/game/ai_main.c#L727), [`StandardBotAI`](../../references/OpenJK/codemp/game/ai_main.c#L5966) → unassigned. decision open. Academy dispatch remains disabled. Compare these candidates independently.

#### bots.duel

rule — Choose a saber engagement and Force tactics

- [JK2SP](jkx-bots-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-bots-source-inventory.md) · specialized · [`SaberCombatHandling`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4180) → [`jkxOutcastBot::StandardBotAI`](../../src/game/jkx/jk2mp/ai/Bot.cpp#L135). rule partial. Outcast distance and Force requests now reach player input. Detailed defense remains partial.
- [JK3SP](jkx-bots-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-bots-source-inventory.md) · unresolved · [`SaberCombatHandling`](../../references/OpenJK/codemp/game/ai_main.c#L4402) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### bots.equipment

decision — Request an available holdable through player input

- [JK2SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK2MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · specialized · [`BotUseInventoryItem`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5556) → [`UseInventoryItem`](../../src/game/jkx/jk2mp/ai/Bot.cpp#L14). decision partial. Bacta, sentry, seeker and retreat shield requests use player impulses. Live coverage incomplete.
- [JK3SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK3MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · unresolved · [`BotUseInventoryItem`](../../references/OpenJK/codemp/game/ai_main.c#L5815) → unassigned. decision open. Academy dispatch remains disabled. Compare these candidates independently.

#### bots.fire

decision — Select a legal firing mode and sustain or release the trigger

- [JK2SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK2MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · specialized · [`ShouldSecondaryFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4606), [`CombatBotAI`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4686), [`PrimFiring`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5250), [`AltFiring`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5284) → [`jkxOutcastBot::StandardBotAI`](../../src/game/jkx/jk2mp/ai/Bot.cpp#L135). decision partial. Secondary range gates and charged releases use player buttons. Explosive threat evaluation incomplete.
- [JK3SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK3MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · unresolved · [`ShouldSecondaryFire`](../../references/OpenJK/codemp/game/ai_main.c#L4839), [`CombatBotAI`](../../references/OpenJK/codemp/game/ai_main.c#L4920), [`PrimFiring`](../../references/OpenJK/codemp/game/ai_main.c#L5501), [`AltFiring`](../../references/OpenJK/codemp/game/ai_main.c#L5537) → unassigned. decision open. Academy dispatch remains disabled. Compare these candidates independently.

#### bots.frame

command — Provide bot commands to the server · cadence — Match the Raven AI tick schedule

- [JK2SP](jkx-bots-source-inventory.md) · N/A. This check concerns multiplayer session rules only.
- [JK2MP](jkx-bots-source-inventory.md#outcast-mp-bot-dispatch) · native · [`BotAIStartFrame`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L6935) → [`rvBotManager::Think`](../../src/game/bots/Bot.cpp#L12960). command implemented, cadence partial. The native manager fills usercmd slots on its own schedule.
- [JK3SP](jkx-bots-source-inventory.md) · N/A. This check concerns multiplayer session rules only.
- [JK3MP](jkx-bots-source-inventory.md) · unresolved · [`BotAIStartFrame`](../../references/OpenJK/codemp/game/ai_main.c#L7526) → unassigned. command open, cadence open. Review the retail caller and variant-specific rules before assigning credit.

#### bots.goal-items

decision — Associate visible pickups with eligible trail goals

- [JK2SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK2MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · specialized · [`BotHasAssociated`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3347), [`GetNearestVisibleWPToItem`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1448), [`CalculateWeightGoals`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1489) → [`BotHasAssociated`](../../src/game/jkx/jk2mp/BotRoute.cpp#L140). decision partial. Native PVS, clearance and carried item checks include shield and seeker. Camper type 2 skips the random navigation roll.
- [JK3SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK3MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · unresolved · [`BotHasAssociated`](../../references/OpenJK/codemp/game/ai_main.c#L3548), [`GetNearestVisibleWPToItem`](../../references/OpenJK/codemp/game/ai_wpnav.c#L1829), [`CalculateWeightGoals`](../../references/OpenJK/codemp/game/ai_wpnav.c#L1870) → unassigned. decision open. Academy dispatch remains disabled. Compare these candidates independently.

#### bots.idle

goal — Select the reachable weighted idle destination · items — Honor possession and camper eligibility

- [JK2SP](jkx-bots-source-inventory.md#outcast-mp-bot-dispatch) · N/A. SP companions use NPC decisions, outside MP bot idle selection.
- [JK2MP](jkx-bots-source-inventory.md#first-jk2mp-idle-destination-implementation) · specialized · [`GetBestIdleGoal`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3403) → [`GetBestIdleGoal`](../../src/game/jkx/jk2mp/BotRoute.cpp#L207). goal implemented, items partial. Possession checks and the camper type 2 exception to random navigation are active. UpdateCamp handles standing and crouched holds on tagged points. [goal recorded · 2553c3136](jkx-mp-parity.md#imperial-labs-bot-qualification-2026-12-13)
- [JK3SP](jkx-bots-source-inventory.md#outcast-mp-bot-dispatch) · N/A. SP companions use NPC decisions, outside MP bot idle selection.
- [JK3MP](jkx-bots-source-inventory.md#four-way-source-candidates) · unresolved · [`GetBestIdleGoal`](../../references/OpenJK/codemp/game/ai_main.c#L3607) → unassigned. goal missing, items missing. The Outcast route policy is disabled for Academy. Compare callers before sharing it.

#### bots.join

fill — Fill server slots with bots · roster — Choose the retail roster

- [JK2SP](jkx-bots-source-inventory.md) · N/A. This check concerns multiplayer session rules only.
- [JK2MP](jkx-bots-source-inventory.md#outcast-mp-bot-dispatch) · native · [`G_CheckMinimumPlayers`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L532) → [`rvBotManager::CheckMinPlayers`](../../src/game/bots/Bot.cpp#L12468). fill implemented, roster implemented. Explicit names and automatic population use the retail roster through the Q4 manager.
- [JK3SP](jkx-bots-source-inventory.md) · N/A. This check concerns multiplayer session rules only.
- [JK3MP](jkx-bots-source-inventory.md) · unresolved · [`G_CheckMinimumPlayers`](../../references/OpenJK/codemp/game/g_bot.c#L607) → unassigned. fill open, roster open. Review the retail caller and variant-specific rules before assigning credit.

#### bots.jump

decision — Check jump eligibility and direction before committing to a link

- [JK2SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK2MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · specialized · [`PassWayCheck`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1089), [`CanForceJumpTo`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1187), [`CalculateJumpRoutes`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1584) → [`CheckForShorterRoutes`](../../src/game/jkx/jk2mp/BotRoute.cpp#L185). decision partial. Ordered jumps derive FJSR exclusions at load. Explicit shortcut markers survive. Editor-side creation of new neighbors is separate.
- [JK3SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK3MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · unresolved · [`PassWayCheck`](../../references/OpenJK/codemp/game/ai_main.c#L1188), [`CanForceJumpTo`](../../references/OpenJK/codemp/game/ai_wpnav.c#L1561), [`CalculateJumpRoutes`](../../references/OpenJK/codemp/game/ai_wpnav.c#L1965) → unassigned. decision open. Academy dispatch remains disabled. Compare these candidates independently.

#### bots.nearest

range — Check waypoint range and hull visibility · pvs — Filter through the retail PVS test

- [JK2SP](jkx-bots-source-inventory.md) · N/A. This check concerns multiplayer session rules only.
- [JK2MP](jkx-bots-source-inventory.md#outcast-mp-bot-dispatch) · specialized · [`GetNearestVisibleWP`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1045) → [`NearestVisible`](../../src/game/jkx/jk2mp/BotRoute.cpp#L97). range implemented, pvs implemented. Before the hull test the native Q4 PVS filters candidates for players and pickups.
- [JK3SP](jkx-bots-source-inventory.md) · N/A. This check concerns multiplayer session rules only.
- [JK3MP](jkx-bots-source-inventory.md) · unresolved · [`GetNearestVisibleWP`](../../references/OpenJK/codemp/game/ai_main.c#L1135) → unassigned. range open, pvs open. Review the retail caller and variant-specific rules before assigning credit.

#### bots.perception

rule — Select enemies while respecting concealment and relationships

- [JK2SP](jkx-bots-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-bots-source-inventory.md) · specialized · [`ScanForEnemies`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2028), [`BotMindTricked`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L269) → [`jkxBotCombat::ScanForEnemies`](../../src/game/jkx/jk2mp/ai/BotCombat.cpp#L10). rule partial. Visibility and Mind Trick checks include attachment exclusions. Hearing remains partial.
- [JK3SP](jkx-bots-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-bots-source-inventory.md) · unresolved · [`ScanForEnemies`](../../references/OpenJK/codemp/game/ai_main.c#L2158), [`BotMindTricked`](../../references/OpenJK/codemp/game/ai_main.c#L295) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### bots.progress

decision — Advance through waypoints and recover after losing the route

- [JK2SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK2MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · specialized · [`WPConstantRoutine`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1263), [`WPTouchRoutine`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1357), [`GetIdealDestination`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3467), [`GetNearestBadThing`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2258), [`WPOrgVisible`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L968), [`BotFallbackNavigation`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4826) → [`jkxBotRoute::UpdateDestination`](../../src/game/jkx/jk2mp/BotRoute.cpp#L492). decision partial. Touch advances the ordered trail. Reacquire on sight or travel expiry, trace past owned fields, reverse at a hostile shield and honor mover waits. Q4 path rejection uses the inaccessible trail cooldown. Visible splash threats and hostile sentries interrupt camping and suspend item goals. [Fixture](../../tools/tests/jkx_mp_bots.py) [decision recorded · e63e3248a](jkx-mp-parity.md#imperial-labs-destination-lifetime)
- [JK3SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK3MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · unresolved · [`WPConstantRoutine`](../../references/OpenJK/codemp/game/ai_main.c#L1384), [`WPTouchRoutine`](../../references/OpenJK/codemp/game/ai_main.c#L1476), [`GetIdealDestination`](../../references/OpenJK/codemp/game/ai_main.c#L3673), [`BotFallbackNavigation`](../../references/OpenJK/codemp/game/ai_main.c#L5064) → unassigned. decision open. Academy dispatch remains disabled. Compare these candidates independently.

#### bots.reset

decision — Clear obsolete life and client state on death or removal

- [JK2SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK2MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · specialized · [`BotAIShutdownClient`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L865), [`BotResetState`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L898) → [`jkxBot::Reset`](../../src/game/jkx/mp/ai/Bot.cpp#L10). decision partial. Fresh life state in rvBot::OnSpawn. Reconnect and personality lifetime require further checks.
- [JK3SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK3MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · unresolved · [`BotAIShutdownClient`](../../references/OpenJK/codemp/game/ai_main.c#L922), [`BotResetState`](../../references/OpenJK/codemp/game/ai_main.c#L955) → unassigned. decision open. Academy dispatch remains disabled. Compare these candidates independently.

#### bots.roster

decision — Resolve the named retail character and its skill profile

- [JK2SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK2MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · specialized · [`BotAISetupClient`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L794), [`BotUtilizePersonality`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L614), [`G_AddBot`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L714), [`G_LoadBots`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L1087) → [`jkxBotPersonality::Select`](../../src/game/jkx/jk2mp/ai/BotPersonality.cpp#L13). decision partial. Outcast roster selection and forceinfo are connected. Skill tuning and rig publication remain separate.
- [JK3SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK3MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · unresolved · [`BotAISetupClient`](../../references/OpenJK/codemp/game/ai_main.c#L850), [`BotUtilizePersonality`](../../references/OpenJK/codemp/game/ai_util.c#L634), [`G_AddBot`](../../references/OpenJK/codemp/game/g_bot.c#L826), [`G_LoadBots`](../../references/OpenJK/codemp/game/g_bot.c#L1219) → unassigned. decision open. Academy dispatch remains disabled. Compare these candidates independently.

#### bots.route-load

trail — Load ordered waypoint data into the server · links — Preserve authored shortcut links during import

- [JK2SP](jkx-bots-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK2MP](jkx-bots-source-inventory.md#editable-bot-trail) · specialized · [`LoadPathData`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1638) → [`jkxBotRoute::LoadPathData`](../../src/game/jkx/jk2mp/BotRoute.cpp#L576). trail implemented, links implemented. Native conversion retained 282 shortcut links. The server read 214 editable points. No shortcut selection credit. [Fixture](../../tools/tests/native/Q3RavenTextTest.cpp) [trail recorded · 2553c3136](jkx-mp-parity.md#imperial-labs-bot-qualification-2026-12-13)
- [JK3SP](jkx-bots-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK3MP](jkx-bots-source-inventory.md#outcast-mp-bot-dispatch) · specialized · [`LoadPathData`](../../references/OpenJK/codemp/game/ai_wpnav.c#L2019) → unassigned. trail missing, links missing. Academy has a separate LoadPathData entry. The current gameplay trail reader is gated to Outcast MP.

#### bots.senses

decision — React to audible events and retain an enemy through short occlusion

- [JK2SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK2MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · specialized · [`BotDamageNotification`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1770), [`BotCanHear`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1842), [`UpdateEventTracker`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1909) → [`jkxBotCombat::ScanForEnemies`](../../src/game/jkx/jk2mp/ai/BotCombat.cpp#L10). decision partial. FFA uses PVS, line of sight, facing or noise and a ten-second memory. Event-specific Raven hearing still partial.
- [JK3SP](jkx-bots-source-inventory.md#ffa-decision-ownership) · N/A. Campaign actors do not occupy server bot slots.
- [JK3MP](jkx-bots-source-inventory.md#ffa-decision-ownership) · unresolved · [`BotDamageNotification`](../../references/OpenJK/codemp/game/ai_main.c#L1885), [`BotCanHear`](../../references/OpenJK/codemp/game/ai_main.c#L1969), [`UpdateEventTracker`](../../references/OpenJK/codemp/game/ai_main.c#L2037) → unassigned. decision open. Academy dispatch remains disabled. Compare these candidates independently.

#### bots.shortcuts

rule — Choose a shorter directed waypoint path

- [JK2SP](jkx-bots-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-bots-source-inventory.md) · specialized · [`CheckForShorterRoutes`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1179) → [`CheckForShorterRoutes`](../../src/game/jkx/jk2mp/BotRoute.cpp#L185). rule partial. Directed neighbors use the 64-unit improvement gate and Force rank. Q4 validates the intermediate path.
- [JK3SP](jkx-bots-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-bots-source-inventory.md) · unresolved · [`CheckForShorterRoutes`](../../references/OpenJK/codemp/game/ai_main.c#L1294) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### bots.trail

length — Sum ordered trail distances with direction flags

- [JK2SP](jkx-bots-source-inventory.md) · N/A. This check concerns multiplayer session rules only.
- [JK2MP](jkx-bots-source-inventory.md#outcast-mp-bot-dispatch) · specialized · [`TotalTrailDistance`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1115) → [`TotalTrailDistance`](../../src/game/jkx/jk2mp/BotRoute.cpp#L171). length implemented. This computes the route cost. Actual steering stays with Q4.
- [JK3SP](jkx-bots-source-inventory.md) · N/A. This check concerns multiplayer session rules only.
- [JK3MP](jkx-bots-source-inventory.md) · unresolved · [`TotalTrailDistance`](../../references/OpenJK/codemp/game/ai_main.c#L1224) → unassigned. length open. Review the retail caller and variant-specific rules before assigning credit.

#### bots.weapon

rule — Apply Raven weapon weights when selecting a weapon

- [JK2SP](jkx-bots-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-bots-source-inventory.md) · specialized · [`BotSelectIdealWeapon`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4913) → [`jkxBotCombat::BotSelectIdealWeapon`](../../src/game/jkx/jk2mp/ai/BotCombat.cpp#L81). rule partial. JKB weights apply to usable inventory, with situation-dependent overrides.
- [JK3SP](jkx-bots-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-bots-source-inventory.md) · unresolved · [`BotSelectIdealWeapon`](../../references/OpenJK/codemp/game/ai_main.c#L5158) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

### Combat evidence

[Back to subsystems](#subsystems) · 6 registered

#### combat.death

rule — Dispatch lethal damage and release actor state

- [JK2SP](jkx-combat-source-inventory.md) · specialized · [`player_die`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L3335) → [`idPlayer::Killed`](../../src/game/Player.cpp#L14950). rule partial. D04. Death splits into controlled player and NPC callbacks. Check the attacker, damage and location before cleanup. Corpses remain separate physics targets.
- [JK2MP](jkx-combat-source-inventory.md) · unresolved · [`player_die`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L1233) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3SP](jkx-combat-source-inventory.md) · unresolved · [`player_die`](../../references/OpenJK/code/game/g_combat.cpp#L3610) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-combat-source-inventory.md) · unresolved · [`player_die`](../../references/OpenJK/codemp/game/g_combat.c#L2092) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### combat.detach

pose — Capture the limb before detachment · flight — Hand the detached limb to native physics

- [JK2SP](jkx-combat-source-inventory.md) · native · [`G_Dismember`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L1780), [`CG_Limb`](../../references/OpenJK/codeJK2/cgame/cg_ents.cpp#L1875), [`LimbThink`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L1520), [`G_Dismemberable`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L2077), [`G_Dismemberable2`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L2129) → [`jkxSeveredLimb::Capture`](../../src/game/jkx/entity/SeveredLimb.cpp#L211). pose implemented, flight implemented. D03 separates location accumulation, pose capture and detachment.
- [JK2MP](jkx-combat-source-inventory.md) · unresolved · [`G_Dismember`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L1897), [`LimbThink`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L1777) → unassigned. pose open, flight open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-combat-source-inventory.md) · unresolved · [`G_Dismember`](../../references/OpenJK/code/game/g_combat.cpp#L1966), [`CG_Limb`](../../references/OpenJK/code/cgame/cg_ents.cpp#L2037), [`LimbThink`](../../references/OpenJK/code/game/g_combat.cpp#L1607), [`G_Dismemberable`](../../references/OpenJK/code/game/g_combat.cpp#L2234), [`G_Dismemberable2`](../../references/OpenJK/code/game/g_combat.cpp#L2286) → unassigned. pose open, flight open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-combat-source-inventory.md) · unresolved · [`G_Dismember`](../../references/OpenJK/codemp/game/g_combat.c#L3341), [`LimbThink`](../../references/OpenJK/codemp/game/g_combat.c#L3298) → unassigned. pose open, flight open. Review the retail caller and variant-specific rules before assigning credit.

#### combat.hit-region

region — Select a damage region on the posed actor

- [JK2SP](jkx-combat-source-inventory.md) · native · [`G_GetHitLocation`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L1232), [`G_GetHitLocFromSurfName`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L810) → [`idActor::GetDamageForLocation`](../../src/game/Actor.cpp#L3710). region implemented. D02 uses Q4 joint handles. Weapon multipliers are separate.
- [JK2MP](jkx-combat-source-inventory.md) · unresolved · [`G_GetHitLocation`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L151) → unassigned. region open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-combat-source-inventory.md) · unresolved · [`G_GetHitLocation`](../../references/OpenJK/code/game/g_combat.cpp#L1319), [`G_GetHitLocFromSurfName`](../../references/OpenJK/code/game/g_combat.cpp#L877) → unassigned. region open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-combat-source-inventory.md) · unresolved · [`G_GetHitLocation`](../../references/OpenJK/codemp/game/g_combat.c#L65), [`G_GetHitLocFromSurfName`](../../references/OpenJK/codemp/game/g_combat.c#L3689) → unassigned. region open. Review the retail caller and variant-specific rules before assigning credit.

#### combat.momentum

rule — Test strong attack momentum on contact

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`G_CheckForStrongAttackMomentum`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4183) → [`CheckForStrongAttackMomentum`](../../src/game/jkx/ai/JediTactics.h#L639). rule open. Compare momentum eligibility for strong cuts independently of damage scaling and guard power.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`CheckSaberDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1011) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`G_CheckForStrongAttackMomentum`](../../references/OpenJK/code/game/g_combat.cpp#L4697) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`CheckSaberDamage`](../../references/OpenJK/codemp/game/w_saber.c#L3835) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.

#### combat.pain

rule — Handle the player's reaction to a nonlethal wound

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`PlayerPain`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4213) → [`jkxWeaponSaber::ReactToSaberWound`](../../src/game/jkx/weapon/WeaponSaber.cpp#L288). rule open. Trace a nonlethal wound through the player reaction. NPC pain fixtures exercise a different actor path.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`CG_PainEvent`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_event.c#L595) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PlayerPain`](../../references/OpenJK/code/game/g_combat.cpp#L4727) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`CG_PainEvent`](../../references/OpenJK/codemp/cgame/cg_event.c#L686) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.

#### combat.shields

split — Split incoming damage between ordinary shields and health

- [JK2SP](jkx-combat-source-inventory.md) · specialized · [`CheckArmor`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4303), [`G_Damage`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4794) → [`SplitShieldDamage`](../../src/game/jkx/weapon/JK2CombatPolicy.h#L225). split implemented. D01 distinguishes armor above half health, rounded absorption at or below half and the one-point exception.
- [JK2MP](jkx-combat-source-inventory.md) · unresolved · [`CheckArmor`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L1633), [`G_Damage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L2172) → unassigned. split open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-combat-source-inventory.md) · unresolved · [`CheckArmor`](../../references/OpenJK/code/game/g_combat.cpp#L4832), [`G_Damage`](../../references/OpenJK/code/game/g_combat.cpp#L5487) → unassigned. split open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-combat-source-inventory.md) · unresolved · [`CheckArmor`](../../references/OpenJK/codemp/game/g_combat.c#L2926), [`G_Damage`](../../references/OpenJK/codemp/game/g_combat.c#L4425) → unassigned. split open. Review the retail caller and variant-specific rules before assigning credit.

### Force evidence

[Back to subsystems](#subsystems) · 22 registered

#### force.absorb

activate — Activate Absorb against an incoming power

- [JK2SP](jkx-force-source-inventory.md) · N/A. Outcast SP has no ForceAbsorb action in its retail Force repertoire.
- [JK2MP](jkx-jk2mp-crosswalk.md#gameplay-implications) · specialized · [`ForceAbsorb`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1375), [`WP_AbsorbConversion`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L654) → unassigned. activate missing. Absorb cannot counter Grip or Lightning.
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`ForceAbsorb`](../../references/OpenJK/code/game/wp_saber.cpp#L12144) → unassigned. activate open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`ForceAbsorb`](../../references/OpenJK/codemp/game/w_force.c#L1545), [`WP_AbsorbConversion`](../../references/OpenJK/codemp/game/w_force.c#L791) → unassigned. activate open. Review the retail caller and variant-specific rules before assigning credit.

#### force.button

rule — Start or release a bound player power

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`PM_CheckForceUseButton`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L8393) → [`idPlayer::UseJK2ForceBinding`](../../src/game/jkx/gamesys/PlayerForce.inl#L41). rule open. M129. Trace the campaign button edge through the selected binding.
- [JK2MP](jkx-saber-source-inventory.md) · N/A. This outcome concerns campaign actors or script state.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_CheckForceUseButton`](../../references/OpenJK/code/game/bg_pmove.cpp#L14216) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · N/A. This outcome concerns campaign actors or script state.

#### force.cast-glow

rule — Show the cast effect on the hand and affected body

- [JK2SP](jkx-force-source-inventory.md) · specialized · [`CG_ForcePushBlur`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L3153) → [`PresentForceGlow`](../../src/game/jkx/weapon/ForcePresentation.h#L82). rule implemented. F15. Blur maps to hand/body puffs. The lightning omni light is a JKX enhancement with its own lifetime.
- [JK2MP](jkx-force-source-inventory.md) · unresolved · [`CG_ForcePushBlur`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_players.c#L2996) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`CG_ForcePushBlur`](../../references/OpenJK/code/cgame/cg_players.cpp#L4159) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`CG_ForcePushBlur`](../../references/OpenJK/codemp/cgame/cg_players.c#L4835) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### force.charged-jump

rule — Translate stored jump charge into launch velocity

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`ForceJumpCharge`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7405), [`WP_GetVelocityForForceJump`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7440), [`ForceJump`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7510) → [`jkxJedi::JumpWithClearance`](../../src/game/jkx/ai/Jedi.cpp#L2862). rule open. M125. Compare the NPC launch with player held ascent separately.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`ForceJumpCharge`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1973), [`WP_GetVelocityForForceJump`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2033), [`ForceJump`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2118) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`ForceJumpCharge`](../../references/OpenJK/code/game/wp_saber.cpp#L12310), [`WP_GetVelocityForForceJump`](../../references/OpenJK/code/game/wp_saber.cpp#L12345), [`ForceJump`](../../references/OpenJK/code/game/wp_saber.cpp#L12415) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`ForceJumpCharge`](../../references/OpenJK/codemp/game/w_force.c#L2171), [`WP_GetVelocityForForceJump`](../../references/OpenJK/codemp/game/w_force.c#L2231), [`ForceJump`](../../references/OpenJK/codemp/game/w_force.c#L2316) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### force.counter

rule — Decide whether a target resists a throw or falls

- [JK2SP](jkx-force-source-inventory.md) · specialized · [`WP_ResistForcePush`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5431), [`WP_ForceKnockdown`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5491) → [`jkxJedi::ResistJediThrow`](../../src/game/jkx/ai/Jedi.cpp#L3751). rule partial. F08. Resistance decisions, pose and impulse are separate. A resistance pose alone does not establish a knockdown.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`CanCounterThrow`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2487) → [`ThrowDefense`](../../src/game/jkx/jk2mp/ForcePowers.h#L164). rule partial. Moving defense and rank handled. Full state restrictions open. Rank-matched resistance retained 100 defender energy with one shove per cast. [Fixture](../../tools/tests/jkx_mp_prediction.py) [rule recorded · 2553c3136](jkx-mp-parity.md#resisted-force-throws)
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`WP_ResistForcePush`](../../references/OpenJK/code/game/wp_saber.cpp#L8409), [`WP_ForceKnockdown`](../../references/OpenJK/code/game/wp_saber.cpp#L8495) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`CanCounterThrow`](../../references/OpenJK/codemp/game/w_force.c#L2761) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### force.dispatch

rule — Route a selected power to its activation policy in multiplayer

- [JK2SP](jkx-force-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`WP_DoSpecificPower`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L3799) → [`jkxMultiplayerPlayer::ApplyForceImpulse`](../../src/game/jkx/mp/Player.cpp#L1779). rule partial. Existing actions dispatch by impulse. Full selected-power menu unavailable.
- [JK3SP](jkx-force-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`WP_DoSpecificPower`](../../references/OpenJK/codemp/game/w_force.c#L4369) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### force.drain

activate — Activate Drain and transfer victim resources

- [JK2SP](jkx-force-source-inventory.md) · N/A. Outcast SP has no ForceDrain action in its retail Force repertoire.
- [JK2MP](jkx-jk2mp-crosswalk.md#gameplay-implications) · specialized · [`ForceDrain`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1679), [`ForceDrainDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1715), [`ForceShootDrain`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1830) → unassigned. activate missing. Activation and the victim transfer path remain missing.
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`ForceDrain`](../../references/OpenJK/code/game/wp_saber.cpp#L11555) → unassigned. activate open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`ForceDrain`](../../references/OpenJK/codemp/game/w_force.c#L1876), [`ForceDrainDamage`](../../references/OpenJK/codemp/game/w_force.c#L1912), [`ForceShootDrain`](../../references/OpenJK/codemp/game/w_force.c#L2038) → unassigned. activate open. Review the retail caller and variant-specific rules before assigning credit.

#### force.eligibility

rule — Reject powers when resources or actor state prohibit use

- [JK2SP](jkx-force-source-inventory.md) · specialized · [`WP_ForcePowerAvailable`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7721), [`WP_ForcePowerUsable`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7741) → [`CanUseJK2Force`](../../src/game/Player.cpp#L172). rule partial. F02. Partial. Shared camera/life checks, rank, reserve and per-power exclusions live at different call sites.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`WP_ForcePowerAvailable`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L567), [`WP_ForcePowerUsable`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L601), [`ForcePowerUsableOn`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L536) → [`jkxMultiplayerPlayer::ApplyForceImpulse`](../../src/game/jkx/mp/Player.cpp#L1779). rule partial. Individual energy checks. No full mode-dependent policy. Busy and resource gates exist. Ysalamiri and full gametype restrictions outstanding. Target filtering per action. Team and immunity interactions incomplete.
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`WP_ForcePowerAvailable`](../../references/OpenJK/code/game/wp_saber.cpp#L12797), [`WP_ForcePowerUsable`](../../references/OpenJK/code/game/wp_saber.cpp#L12818) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`WP_ForcePowerAvailable`](../../references/OpenJK/codemp/game/w_force.c#L620), [`WP_ForcePowerUsable`](../../references/OpenJK/codemp/game/w_force.c#L659), [`ForcePowerUsableOn`](../../references/OpenJK/codemp/game/w_force.c#L543) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### force.grip

hold — Acquire and sustain a Grip target · resist — Handle all counters and team exceptions

- [JK2SP](jkx-force-source-inventory.md) · specialized · [`ForceGrip`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6894), [`WP_ForcePowerRun`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7968), [`WP_ForcePowerStop`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7790) → [`idPlayer::UpdateJK2ForceGrip`](../../src/game/jkx/gamesys/PlayerForce.inl#L180). hold implemented, resist partial. F10 and F11 separate the caster clock and held victim reference.
- [JK2MP](jkx-force-source-inventory.md) · specialized · [`ForceGrip`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1221), [`WP_ForcePowerRun`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L3605), [`WP_ForcePowerStop`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L3152), [`DoGripAction`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L3279) → [`jkxMultiplayerPlayer::ForceGrip`](../../src/game/jkx/mp/Player.cpp#L2240). hold implemented, resist partial. Three impaired runs exercised rank-dependent lift, squeeze and release. Absorb and team interactions remain missing. [hold recorded · 2553c3136](jkx-mp-parity.md#grip-and-push-escape)
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`ForceGrip`](../../references/OpenJK/code/game/wp_saber.cpp#L10516), [`WP_ForcePowerRun`](../../references/OpenJK/code/game/wp_saber.cpp#L13343), [`WP_ForcePowerStop`](../../references/OpenJK/code/game/wp_saber.cpp#L12964) → unassigned. hold open, resist open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`ForceGrip`](../../references/OpenJK/codemp/game/w_force.c#L1374), [`WP_ForcePowerRun`](../../references/OpenJK/codemp/game/w_force.c#L4135), [`WP_ForcePowerStop`](../../references/OpenJK/codemp/game/w_force.c#L3679), [`DoGripAction`](../../references/OpenJK/codemp/game/w_force.c#L3805) → unassigned. hold open, resist open. Review the retail caller and variant-specific rules before assigning credit.

#### force.heal

restore — Restore health using the selected rank · limits — Apply activation and interruption restrictions

- [JK2SP](jkx-force-source-inventory.md) · specialized · [`ForceHeal`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6583) → [`idPlayer::ForceHeal`](../../src/game/jkx/gamesys/PlayerForce.inl#L99). restore implemented, limits partial. F05 starts a healing budget and spends it in ticks. Rank one meditates.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`ForceHeal`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L936) → [`ForceHeal`](../../src/game/jkx/jk2mp/ForcePowers.h#L32). restore implemented, limits open. The paired clients recovered 10, 25 and 50 health. Global power usability is separate. [restore recorded · 2553c3136](jkx-mp-parity.md#ranked-heal-and-speed-recovery)
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`ForceHeal`](../../references/OpenJK/code/game/wp_saber.cpp#L10196) → unassigned. restore open, limits open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`ForceHeal`](../../references/OpenJK/codemp/game/w_force.c#L1087) → unassigned. restore open, limits open. Review the retail caller and variant-specific rules before assigning credit.

#### force.initial

rule — Initialize known powers and ranks

- [JK2SP](jkx-force-source-inventory.md) · specialized · [`WP_InitForcePowers`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L8428) → [`FindJK2ForceBinding`](../../src/game/Player.cpp#L124). rule partial. F01. Distributed. JKX reads actor definitions and player keys. Binding-table lookup resolves input only.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`WP_InitForcePowers`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L139), [`WP_SpawnInitForcePowers`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L427) → [`jkxMultiplayerPlayer::ForceRank`](../../src/game/jkx/mp/Player.cpp#L2114). rule partial. Rank lookup exists. Multiplayer loadout legalization, side and class selection incomplete. Spawn resets prediction state. Mode-specific grants incomplete.
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`WP_InitForcePowers`](../../references/OpenJK/code/game/wp_saber.cpp#L14386) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`WP_InitForcePowers`](../../references/OpenJK/codemp/game/w_force.c#L158), [`WP_SpawnInitForcePowers`](../../references/OpenJK/codemp/game/w_force.c#L423) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### force.lifecycle

rule — Start, update and stop active powers on interruption

- [JK2SP](jkx-force-source-inventory.md) · specialized · [`WP_ForcePowerStart`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7662), [`WP_ForcePowerRun`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7968), [`WP_ForcePowerStop`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7790), [`WP_ForcePowersUpdate`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L8324) → [`idPlayer::UpdateJK2ForceBinding`](../../src/game/jkx/gamesys/PlayerForce.inl#L66). rule partial. F03. Split by controller. EndForceChannel covers channelled NPC powers. It also releases the sound and target after an interrupted cast.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`WP_ForcePowerStart`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L727), [`WP_ForcePowerRun`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L3605), [`WP_ForcePowerStop`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L3152), [`WP_ForcePowerInUse`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L591), [`WP_ForcePowersUpdate`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L4310) → [`jkxMultiplayerPlayer::ApplyForceImpulse`](../../src/game/jkx/mp/Player.cpp#L1779). rule partial. Distributed starts and cooldowns for supported actions only. Sustained Grip and Lightning. Drain and passive powers incomplete. Grip cleanup and separate timed expiries. Full power matrix unavailable. Individual deadlines and active fields replace part of the retail mask. Per-command simulation plus held powers and end-of-move recovery. Mode updates incomplete.
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`WP_ForcePowerStart`](../../references/OpenJK/code/game/wp_saber.cpp#L12660), [`WP_ForcePowerRun`](../../references/OpenJK/code/game/wp_saber.cpp#L13343), [`WP_ForcePowerStop`](../../references/OpenJK/code/game/wp_saber.cpp#L12964), [`WP_ForcePowersUpdate`](../../references/OpenJK/code/game/wp_saber.cpp#L14246) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`WP_ForcePowerStart`](../../references/OpenJK/codemp/game/w_force.c#L872), [`WP_ForcePowerRun`](../../references/OpenJK/codemp/game/w_force.c#L4135), [`WP_ForcePowerStop`](../../references/OpenJK/codemp/game/w_force.c#L3679), [`WP_ForcePowerInUse`](../../references/OpenJK/codemp/game/w_force.c#L649), [`WP_ForcePowersUpdate`](../../references/OpenJK/codemp/game/w_force.c#L4969) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### force.lightning

fan — Hit multiple eligible targets at rank three · defense — Resolve all defensive powers

- [JK2SP](jkx-force-source-inventory.md) · specialized · [`ForceLightning`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7112), [`ForceShootLightning`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7264), [`ForceLightningDamage`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7166) → [`idPlayer::UpdateJK2ForceLightning`](../../src/game/jkx/gamesys/PlayerForce.inl#L377). fan implemented, defense partial. Two receivers took four damage per sampled tick. F12 shares the wide query between player and Jedi. [fan recorded · 20583a745](jkx-sp-parity.md#rank-three-force-lightning-cone-and-damage)
- [JK2MP](jkx-force-source-inventory.md) · specialized · [`ForceLightning`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1458), [`ForceShootLightning`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1556), [`ForceLightningDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1497) → [`jkxMultiplayerPlayer::ForceShootLightning`](../../src/game/jkx/mp/Player.cpp#L2412). fan implemented, defense partial. Three clients observed one cast against two recipients. Absorb remains missing. [fan recorded · 2553c3136](jkx-mp-parity.md#rank-three-lightning-against-two-live-targets)
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`ForceLightning`](../../references/OpenJK/code/game/wp_saber.cpp#L10910), [`ForceShootLightning`](../../references/OpenJK/code/game/wp_saber.cpp#L11156), [`ForceLightningDamage`](../../references/OpenJK/code/game/wp_saber.cpp#L10983) → unassigned. fan open, defense open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`ForceLightning`](../../references/OpenJK/codemp/game/w_force.c#L1628), [`ForceShootLightning`](../../references/OpenJK/codemp/game/w_force.c#L1756), [`ForceLightningDamage`](../../references/OpenJK/codemp/game/w_force.c#L1666) → unassigned. fan open, defense open. Review the retail caller and variant-specific rules before assigning credit.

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

#### force.reserve

rule — Spend energy and honor the regeneration delay

- [JK2SP](jkx-force-source-inventory.md) · specialized · [`WP_ForcePowerDrain`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7639), [`WP_ForcePowerRegenerate`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L7615) → [`jkxJedi::UpdateForcePower`](../../src/game/jkx/ai/Jedi.cpp#L4132). rule partial. F04. The player helpers are readers. The writes occur in player movement and the individual powers. Outcast explicitly exempts NPCs from ordinary power drain.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`WP_ForcePowerRegenerate`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L706), [`BG_ForcePowerDrain`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L22) → [`jkxMultiplayerPlayer::BeginMove`](../../src/game/jkx/mp/Player.cpp#L1059). rule partial. Energy recovers with action gates. Check mode and artifact modifiers. Per-action costs distributed among MP policies. Full power table absent. Energy remained at 80 until the hilt returned and then regenerated. [Fixture](../../tools/tests/jkx_mp_prediction.py) [rule recorded · 2553c3136](jkx-mp-parity.md#natural-speed-expiry-and-flight-regeneration)
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`WP_ForcePowerDrain`](../../references/OpenJK/code/game/wp_saber.cpp#L12637), [`WP_ForcePowerRegenerate`](../../references/OpenJK/code/game/wp_saber.cpp#L12613) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`WP_ForcePowerRegenerate`](../../references/OpenJK/codemp/game/w_force.c#L850), [`BG_ForcePowerDrain`](../../references/OpenJK/codemp/game/bg_saber.c#L55) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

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

- [JK2SP](jkx-force-source-inventory.md) · specialized · [`ForceThrow`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5605), [`G_Throw`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L308) → [`ApplyJK2ForceThrow`](../../src/game/Player.cpp#L148). impulse implemented, loose implemented, counters partial. F07 and F08 split caster intent, target resistance and native impulse.
- [JK2MP](jkx-force-source-inventory.md) · specialized · [`ForceThrow`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2531) → [`jkxMultiplayerPlayer::ForceThrow`](../../src/game/jkx/mp/Player.cpp#L1876). impulse implemented, loose partial, counters partial. An impaired two-client Pull disarmed the E-11 carrier. The server granted the pickup. Other world objects and counters remain partial. [impulse recorded · 2553c3136](jkx-mp-parity.md#force-pull-and-server-owned-pickups)
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`ForceThrow`](../../references/OpenJK/code/game/wp_saber.cpp#L8945), [`G_Throw`](../../references/OpenJK/code/game/wp_saber.cpp#L478) → unassigned. impulse open, loose open, counters open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`ForceThrow`](../../references/OpenJK/codemp/game/w_force.c#L2914), [`G_Throw`](../../references/OpenJK/codemp/game/g_utils.c#L336) → unassigned. impulse open, loose open, counters open. Review the retail caller and variant-specific rules before assigning credit.

#### force.trick

rank — Choose the effect by rank · cancel — Restore the affected player on cancellation · counters — Respect immunity and team rules

- [JK2SP](jkx-force-source-inventory.md) · specialized · [`ForceTelepathy`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6710), [`WP_CheckBreakControl`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6669) → [`idPlayer::ForceTelepathy`](../../src/game/jkx/gamesys/PlayerForce.inl#L280). rank implemented, cancel open, counters partial. F09 distinguishes confusion, charm and distraction. Jedi resistance is separate.
- [JK2MP](jkx-force-source-inventory.md) · specialized · [`ForceTelepathy`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2223), [`WP_AddAsMindtricked`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L2198), [`G_IsMindTricked`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L3485), [`RemoveTrickedEnt`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L3529), [`WP_UpdateMindtrickEnts`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L3557) → [`jkxMultiplayerPlayer::ForceTelepathy`](../../src/game/jkx/mp/Player.cpp#L2120). rank implemented, cancel implemented, counters partial. The three ranks used 20 Force with 20, 25 and 30 second deadlines. Victim visibility restored once. Seeing and team cases remain open. [rank recorded, cancel recorded · 2553c3136](jkx-mp-parity.md#mind-trick-ranks)
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`ForceTelepathy`](../../references/OpenJK/code/game/wp_saber.cpp#L10309), [`WP_CheckBreakControl`](../../references/OpenJK/code/game/wp_saber.cpp#L10267) → unassigned. rank open, cancel open, counters open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`ForceTelepathy`](../../references/OpenJK/codemp/game/w_force.c#L2581), [`WP_AddAsMindtricked`](../../references/OpenJK/codemp/game/w_force.c#L2360), [`G_IsMindTricked`](../../references/OpenJK/codemp/game/w_force.c#L4015), [`RemoveTrickedEnt`](../../references/OpenJK/codemp/game/w_force.c#L4059), [`WP_UpdateMindtrickEnts`](../../references/OpenJK/codemp/game/w_force.c#L4087) → unassigned. rank open, cancel open, counters open. Review the retail caller and variant-specific rules before assigning credit.

### Jedi evidence

[Back to subsystems](#subsystems) · 38 registered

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

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_CheckAmbushPlayer`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4599), [`Jedi_WaitingAmbush`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4677) → [`jkxJedi::CheckAmbushPlayer`](../../src/game/jkx/ai/Jedi.cpp#L294). decision implemented. M114 The ambush check owns eligibility while the actor is waiting.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CheckAmbushPlayer`](../../references/OpenJK/code/game/AI_Jedi.cpp#L6180), [`Jedi_WaitingAmbush`](../../references/OpenJK/code/game/AI_Jedi.cpp#L6262) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CheckAmbushPlayer`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5434), [`Jedi_WaitingAmbush`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5530) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.attack

decision — Request an attack independently of controller admission

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_AttackDecide`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3500) → [`jkxJedi::AttackDecide`](../../src/game/jkx/ai/Jedi.cpp#L1917). decision implemented. M108 leaves move acceptance to the saber controller.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_AttackDecide`](../../references/OpenJK/code/game/AI_Jedi.cpp#L5252) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_AttackDecide`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4289) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.block-choice

decision — Choose a defense from the incoming blade before contact

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_SaberBlockGo`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1791), [`Jedi_SaberBlock`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2369) → [`jkxJedi::SaberBlockGo`](../../src/game/jkx/ai/Jedi.cpp#L2294). decision implemented. M104 Read the incoming blade before choosing a defense. Contact resolution has a different owner.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_SaberBlockGo`](../../references/OpenJK/code/game/AI_Jedi.cpp#L2948), [`Jedi_SaberBlock`](../../references/OpenJK/code/game/AI_Jedi.cpp#L3839) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_SaberBlockGo`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L2454), [`Jedi_SaberBlock`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3088) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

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

- [JK2SP](jkx-sp-parity.md#shadowtrooper-cloak-decisions-and-item-channel-audio) · specialized · [`Jedi_Cloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L182), [`Jedi_Decloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L197), [`Jedi_CheckCloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L211) → [`jkxJedi::SetCloaked`](../../src/game/jkx/ai/Jedi.cpp#L385). switch implemented, timing implemented. M082 merges the state changes. Actor eligibility is separate.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bot steering has no SP NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Cloak`](../../references/OpenJK/code/game/AI_Jedi.cpp#L578), [`Jedi_Decloak`](../../references/OpenJK/code/game/AI_Jedi.cpp#L593), [`Jedi_CheckCloak`](../../references/OpenJK/code/game/AI_Jedi.cpp#L607) → unassigned. switch open, timing open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Cloak`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L804), [`Jedi_Decloak`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L823), [`Jedi_CheckCloak`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L840) → unassigned. switch open, timing open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.combat-order

pursuit — Evaluate a blocked approach before committing to attack · flight — Allow a falling hunt without a second launch

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_Combat`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4299), [`Jedi_Attack`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4959), [`NPC_BSJedi_Default`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L5231), [`NPC_BehaviorSet_Jedi`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1467) → [`jkxJedi::Combat`](../../src/game/jkx/ai/Jedi.cpp#L5603). pursuit implemented, flight implemented. M111 The bridge test queried navigation while falling and did not relaunch Luke. [pursuit recorded, flight recorded · 20583a745](jkx-sp-parity.md#held-saber-lock-and-flight-qualification-2026-12-07)
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Combat`](../../references/OpenJK/code/game/AI_Jedi.cpp#L5798), [`Jedi_Attack`](../../references/OpenJK/code/game/AI_Jedi.cpp#L6585), [`NPC_BSJedi_Default`](../../references/OpenJK/code/game/AI_Jedi.cpp#L7602), [`NPC_BehaviorSet_Jedi`](../../references/OpenJK/code/game/NPC.cpp#L1583) → unassigned. pursuit open, flight open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Combat`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5123), [`Jedi_Attack`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5814), [`NPC_BSJedi_Default`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L6267), [`NPC_BehaviorSet_Jedi`](../../references/OpenJK/codemp/game/NPC.c#L1142) → unassigned. pursuit open, flight open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.cone

decision — Filter opponents by the search cone

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_FindEnemyInCone`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2888) → [`FindEnemyInCone`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1521). decision implemented. M106 Candidate selection checks the cone before adopting an opponent.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_FindEnemyInCone`](../../references/OpenJK/code/game/AI_Jedi.cpp#L4470) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_FindEnemyInCone`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3631) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.confusion-cue

rule — Respond vocally to a resisted mind trick

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`NPC_Jedi_PlayConfusionSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L163) → [`jkxJedi::ResistMindTrick`](../../src/game/jkx/ai/Jedi.cpp#L5242). rule implemented. Protected casts produced no response. Tavion and Desann chose confusion lines. Reborn selected both taunt and gloat across separate runs. [rule recorded · 20583a745](jkx-sp-parity.md#jedi-resistance-to-mind-trick)
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots use a separate decision loop.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`NPC_Jedi_PlayConfusionSound`](../../references/OpenJK/code/game/AI_Jedi.cpp#L199) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`NPC_Jedi_PlayConfusionSound`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L168) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### jedi.deflect-cue

rule — Select a voice response to a deflection

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_PlayDeflectSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L150) → [`jkxJedi::PlayDeflectSound`](../../src/game/jkx/ai/Jedi.cpp#L5218). rule partial. Tavion suppressed speech during cooldown and played deflect2 and deflect3 against Grip with three-second deadlines. Ordinary missile reflection does not request this speech. Hilt playback remains open. [rule recorded · 20583a745](jkx-sp-parity.md#jedi-deflection-speech)
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots use a separate decision loop.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_PlayDeflectSound`](../../references/OpenJK/code/game/AI_Jedi.cpp#L186) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_PlayDeflectSound`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L155) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### jedi.direction

decision — Release a rejected lateral step after applying direction timers

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_DebounceDirectionChanges`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3052), [`Jedi_TimersApply`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3183) → [`jkxJedi::TimersApply`](../../src/game/jkx/ai/Jedi.cpp#L5586). decision implemented. M097 Apply held directions and release a rejected lateral step.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_DebounceDirectionChanges`](../../references/OpenJK/code/game/AI_Jedi.cpp#L4728), [`Jedi_TimersApply`](../../references/OpenJK/code/game/AI_Jedi.cpp#L4907) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_DebounceDirectionChanges`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3821), [`Jedi_TimersApply`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3952) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.distance

decision — Allow the distance phase to request an attack

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_CombatDistance`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L768), [`Jedi_Retreat`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L656), [`Jedi_Advance`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L668) → [`jkxJedi::CombatDistance`](../../src/game/jkx/ai/Jedi.cpp#L5542). decision implemented. M094 keeps this request through final arbitration.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CombatDistance`](../../references/OpenJK/code/game/AI_Jedi.cpp#L1351), [`Jedi_Retreat`](../../references/OpenJK/code/game/AI_Jedi.cpp#L1117), [`Jedi_Advance`](../../references/OpenJK/code/game/AI_Jedi.cpp#L1129) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CombatDistance`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1418), [`Jedi_Retreat`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1304), [`Jedi_Advance`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1316) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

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

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_Hunt`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L609), [`Jedi_HoldPosition`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L558), [`Jedi_Move`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L577), [`Jedi_Jump`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3634), [`Jedi_TryJump`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3880), [`Jedi_Jumping`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4017), [`Jedi_CheckJumps`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4186) → [`jkxJedi::Hunt`](../../src/game/jkx/ai/Jedi.cpp#L5466). decision implemented. M090 distinguishes a hunt from an attempted jump.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Hunt`](../../references/OpenJK/code/game/AI_Jedi.cpp#L1034), [`Jedi_HoldPosition`](../../references/OpenJK/code/game/AI_Jedi.cpp#L991), [`Jedi_Move`](../../references/OpenJK/code/game/AI_Jedi.cpp#L1010), [`Jedi_CheckJumps`](../../references/OpenJK/code/game/AI_Jedi.cpp#L5568) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Hunt`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1257), [`Jedi_HoldPosition`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1204), [`Jedi_Move`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1223), [`Jedi_Jump`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4445), [`Jedi_TryJump`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4691), [`Jedi_Jumping`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4839), [`Jedi_CheckJumps`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5010) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.idle

decision — Consider speech or style changes during combat inactivity

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_CombatIdle`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3437) → [`jkxJedi::CombatIdle`](../../src/game/jkx/ai/Jedi.cpp#L5336). decision implemented. M107 Inaction can lead to speech or style decisions.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CombatIdle`](../../references/OpenJK/code/game/AI_Jedi.cpp#L5176) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CombatIdle`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4225) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.pain

decision — Classify a damaging hit before starting pain recovery

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`NPC_Jedi_Pain`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4498), [`NPC_ChoosePainAnimation`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L219) → [`jkxJedi::Pain`](../../src/game/jkx/ai/Jedi.cpp#L813). decision implemented. M112 Damage classification, pain animation and subsequent recovery are distinct.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`NPC_Jedi_Pain`](../../references/OpenJK/code/game/AI_Jedi.cpp#L6024), [`NPC_ChoosePainAnimation`](../../references/OpenJK/code/game/NPC_reactions.cpp#L217) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`NPC_Jedi_Pain`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5326), [`NPC_ChoosePainAnimation`](../../references/OpenJK/codemp/game/NPC_reactions.c#L221) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.parry-delay

decision — Write the selected defensive delay to the actor

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_ReCalcParryTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1611) → [`jkxJedi::SetDefenseTimers`](../../src/game/jkx/ai/Jedi.cpp#L2565). decision implemented. M101 Choose a delay, then store the actor’s defensive deadlines.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_ReCalcParryTime`](../../references/OpenJK/code/game/AI_Jedi.cpp#L2645) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_ReCalcParryTime`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L2278) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.patrol

watch — Track a distant visible player before acquisition

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_Patrol`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4691), [`Jedi_CheckDanger`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4579) → [`jkxJedi::CheckForEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1037). watch implemented. M113 The Reborn fixture exercised the persistent gaze target. [watch recorded · 20583a745](jkx-sp-parity.md#jedi-patrol-gaze-and-acquisition-order)
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Patrol`](../../references/OpenJK/code/game/AI_Jedi.cpp#L6276), [`Jedi_CheckDanger`](../../references/OpenJK/code/game/AI_Jedi.cpp#L6160) → unassigned. watch open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Patrol`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5544), [`Jedi_CheckDanger`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5414) → unassigned. watch open. Review the retail caller and variant-specific rules before assigning credit.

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

#### jedi.resistance-cue

rule — Play the cue for resisting a Force throw

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_PlayBlockedPushSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L137) → [`jkxJedi::PlayThrowResistance`](../../src/game/jkx/ai/Jedi.cpp#L3815). rule implemented. Luke resisted Pull at 5184 ms with a 522 ms cue. The speech reservation lasts three seconds independently of the weapon hold. [rule recorded · 20583a745](jkx-sp-parity.md#jedi-resistance-to-another-jedis-push-or-pull)
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots use a separate decision loop.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_PlayBlockedPushSound`](../../references/OpenJK/code/game/AI_Jedi.cpp#L173) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_PlayBlockedPushSound`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L142) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### jedi.shadow-assets

rule — Prepare the Shadow Trooper's appearance

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`NPC_ShadowTrooper_Precache`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L105) → [`ExportJK2Duelist`](../../src/tools/q3converter/Q3Convert.cpp#L22213). rule implemented. Both variants spawned on all three difficulties with the expected ranks, 200 health, Lightning and separate voice bindings. This check covers the bindings only. [rule recorded · 20583a745](jkx-sp-parity.md#shadowtrooper-actor-prerequisites)
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots use a separate decision loop.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`NPC_ShadowTrooper_Precache`](../../references/OpenJK/code/game/AI_Jedi.cpp#L116) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`NPC_ShadowTrooper_Precache`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L108) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### jedi.spawn

rule — Bind the authored duelist to its spawn definition

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`SP_NPC_Luke`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1766), [`SP_NPC_Desann`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1850), [`SP_NPC_Tavion`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1796), [`SP_NPC_Reborn`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2331), [`SP_NPC_ShadowTrooper`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L2368), [`SP_NPC_Jedi`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1901) → [`ExportJK2Duelist`](../../src/tools/q3converter/Q3Convert.cpp#L22213). rule open. The three named Pit duelists received rank-three offense and defense in the refreshed declarations. Compare all remaining spawn properties and generic templates.
- [JK2MP](jkx-saber-source-inventory.md) · N/A. Outcast MP bots use a separate decision loop.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`SP_NPC_Luke`](../../references/OpenJK/code/game/NPC_spawn.cpp#L2212), [`SP_NPC_Desann`](../../references/OpenJK/code/game/NPC_spawn.cpp#L2361), [`SP_NPC_Tavion`](../../references/OpenJK/code/game/NPC_spawn.cpp#L2267), [`SP_NPC_Reborn`](../../references/OpenJK/code/game/NPC_spawn.cpp#L3187), [`SP_NPC_ShadowTrooper`](../../references/OpenJK/code/game/NPC_spawn.cpp#L3538), [`SP_NPC_Jedi`](../../references/OpenJK/code/game/NPC_spawn.cpp#L2508) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`SP_NPC_Luke`](../../references/OpenJK/codemp/game/NPC_spawn.c#L2364), [`SP_NPC_Desann`](../../references/OpenJK/codemp/game/NPC_spawn.c#L2788), [`SP_NPC_Tavion`](../../references/OpenJK/codemp/game/NPC_spawn.c#L2394), [`SP_NPC_Reborn`](../../references/OpenJK/codemp/game/NPC_spawn.c#L3453), [`SP_NPC_ShadowTrooper`](../../references/OpenJK/codemp/game/NPC_spawn.c#L3490), [`SP_NPC_Jedi`](../../references/OpenJK/codemp/game/NPC_spawn.c#L2841) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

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

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_AdjustSaberAnimLevel`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L682), [`Jedi_CheckDecreaseSaberAnimLevel`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L751) → [`jkxJedi::AdjustSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp#L2078). decision implemented. M093 Style selection observes actor restrictions and a change debounce.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_AdjustSaberAnimLevel`](../../references/OpenJK/code/game/AI_Jedi.cpp#L1147), [`Jedi_CheckDecreaseSaberAnimLevel`](../../references/OpenJK/code/game/AI_Jedi.cpp#L1233) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_AdjustSaberAnimLevel`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1331), [`Jedi_CheckDecreaseSaberAnimLevel`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1400) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.taunt

decision — Suppress chatter while team speech is on cooldown

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_BattleTaunt`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L339) → [`jkxJedi::BattleTaunt`](../../src/game/jkx/ai/Jedi.cpp#L5284). decision implemented. M087 Chatter and team speech deadlines can suppress a taunt.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_BattleTaunt`](../../references/OpenJK/code/game/AI_Jedi.cpp#L754) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_BattleTaunt`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L985) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

#### jedi.timers

decision — Update roam, strafe and saber events before distance arbitration

- [JK2SP](jkx-jedi-source-inventory.md) · specialized · [`Jedi_CombatTimersUpdate`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3237), [`Jedi_ClearTimers`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L112), [`NPC_SetMiscDefaultData`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L191) → [`jkxJedi::CombatTimersUpdate`](../../src/game/jkx/ai/Jedi.cpp#L5511). decision implemented. M098 consolidates the timer phase.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CombatTimersUpdate`](../../references/OpenJK/code/game/AI_Jedi.cpp#L4967), [`Jedi_ClearTimers`](../../references/OpenJK/code/game/AI_Jedi.cpp#L129), [`NPC_SetMiscDefaultData`](../../references/OpenJK/code/game/NPC_spawn.cpp#L243) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_CombatTimersUpdate`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4012), [`Jedi_ClearTimers`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L115), [`NPC_SetMiscDefaultData`](../../references/OpenJK/codemp/game/NPC_spawn.c#L228) → unassigned. decision open. Review the retail caller and variant-specific rules before assigning credit.

### Mission evidence

[Back to subsystems](#subsystems) · 28 registered

#### mission.affect

receiver — Resolve a single actor through the script alias · insert — Suspend the prior actor callback on INSERT

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`CSequencer::Affect`](../../references/OpenJK/codeJK2/icarus/Sequencer.cpp#L2128), [`Q3_Use`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L4247), [`CSequencer::Flush`](../../references/OpenJK/codeJK2/icarus/Sequencer.cpp#L128) → [`idEntity::Event_InsertAffect`](../../src/game/jkx/sp/script/AffectEvents.inl#L123). receiver implemented, insert implemented. M05 and M06 distinguish alias dispatch, prior thread suspension and named USE fan-out.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP does not run the campaign ICARUS sequencer.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`CSequencer::Affect`](../../references/OpenJK/code/icarus/Sequencer.cpp#L2239), [`CSequencer::Flush`](../../references/OpenJK/code/icarus/Sequencer.cpp#L149) → unassigned. receiver open, insert open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`CSequencer::Affect`](../../references/OpenJK/codemp/icarus/Sequencer.cpp#L2132), [`Q3_Use`](../../references/OpenJK/codemp/game/g_ICARUScb.c#L999), [`CSequencer::Flush`](../../references/OpenJK/codemp/icarus/Sequencer.cpp#L125) → unassigned. receiver open, insert open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.animation

upper — Schedule a scripted upper-body animation

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`Q3_SetAnimUpper`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L2068) → [`jkxNPC::Event_PlayUpperAnim`](../../src/game/jkx/ai/NPC.cpp#L1861). upper implemented. M09 The actor channel and hold duration are distinct from the task deadline.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`Q3_SetAnimUpper`](../../references/OpenJK/code/game/Q3_Interface.cpp#L1996) → unassigned. upper open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`Q3_SetAnimUpper`](../../references/OpenJK/codemp/game/g_ICARUScb.c#L2405) → unassigned. upper open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.camera

move — Send scripted destinations to native camera interpolation · pan — Honor the complete retail pan direction contract

- [JK2SP](jkx-mission-source-inventory.md) · native · [`CGCam_Move`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L183), [`CGCam_Pan`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L226), [`CGCam_Enable`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L77), [`CGCam_Disable`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L136), [`CGCam_Zoom`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L360) → [`idThread::Event_CameraPan`](../../src/game/script/Script_Thread.cpp#L1973). move implemented, pan partial. M15 confirms endpoints alone cannot qualify pan interpolation.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast multiplayer has no campaign ICARUS task interpreter.
- [JK3SP](jkx-mission-source-inventory.md#academy-camera-and-visibility-adapters) · native · [`CGCam_Move`](../../references/OpenJK/code/cgame/cg_camera.cpp#L187), [`CGCam_Pan`](../../references/OpenJK/code/cgame/cg_camera.cpp#L230), [`CGCam_Enable`](../../references/OpenJK/code/cgame/cg_camera.cpp#L77), [`CGCam_Disable`](../../references/OpenJK/code/cgame/cg_camera.cpp#L136), [`CGCam_Zoom`](../../references/OpenJK/code/cgame/cg_camera.cpp#L364) → [`idThread::Event_CameraVector`](../../src/game/script/Script_Thread.cpp#L1985). move implemented, pan partial. The mixed-title run exercised camera requests. Exact interpolation remains separate. [move recorded · 20583a745](jkx-sp-parity.md#academy-camera-and-mixed-actor-qualification)
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`CGCam_Move`](../../references/OpenJK/codemp/icarus/Q3_Interface.cpp#L744), [`CGCam_Pan`](../../references/OpenJK/codemp/icarus/Q3_Interface.cpp#L739), [`CGCam_Enable`](../../references/OpenJK/codemp/icarus/Q3_Interface.cpp#L724), [`CGCam_Disable`](../../references/OpenJK/codemp/icarus/Q3_Interface.cpp#L729), [`CGCam_Zoom`](../../references/OpenJK/codemp/icarus/Q3_Interface.cpp#L734) → unassigned. move open, pan open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.camera-follow

aim — Follow a group center · track — Track position through camera corners

- [JK2SP](jkx-mission-source-inventory.md) · native · [`CGCam_Follow`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L436), [`CGCam_Track`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L527), [`CGCam_FollowUpdate`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L657), [`CGCam_TrackUpdate`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L878), [`SP_misc_camera_focus`](../../references/OpenJK/codeJK2/game/g_camera.cpp#L73), [`SP_misc_camera_track`](../../references/OpenJK/codeJK2/game/g_camera.cpp#L189), [`SP_cam_point`](../../references/OpenJK/codeJK2/game/g_camera.cpp#L257) → [`idThread::Event_CameraFollow`](../../src/game/script/Script_Thread.cpp#L2055). aim implemented, track implemented. M16 The follow and track operations control different parts of the view.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`CGCam_Follow`](../../references/OpenJK/code/cgame/cg_camera.cpp#L472), [`CGCam_Track`](../../references/OpenJK/code/cgame/cg_camera.cpp#L562), [`CGCam_FollowUpdate`](../../references/OpenJK/code/cgame/cg_camera.cpp#L692), [`CGCam_TrackUpdate`](../../references/OpenJK/code/cgame/cg_camera.cpp#L913), [`SP_misc_camera_focus`](../../references/OpenJK/code/game/g_camera.cpp#L68), [`SP_misc_camera_track`](../../references/OpenJK/code/game/g_camera.cpp#L184), [`SP_cam_point`](../../references/OpenJK/code/game/g_camera.cpp#L252) → unassigned. aim open, track open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`CGCam_Follow`](../../references/OpenJK/codemp/icarus/Q3_Interface.cpp#L754), [`CGCam_Track`](../../references/OpenJK/codemp/icarus/Q3_Interface.cpp#L759) → unassigned. aim open, track open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.captions

display — Present dialogue cues independently of script waits · cancel — Cancel every cue correctly across camera changes

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`CG_CaptionText`](../../references/OpenJK/codeJK2/cgame/cg_text.cpp#L221), [`CG_DrawCaptionText`](../../references/OpenJK/codeJK2/cgame/cg_text.cpp#L388), [`CG_CaptionText_f`](../../references/OpenJK/codeJK2/cgame/cg_servercmds.cpp#L234) → [`idPlayerView::SingleView`](../../src/game/PlayerView.cpp#L726). display implemented, cancel open. M24 Kejim exported 59 cues. Export counts alone do not establish cancellation timing.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · common · [`CG_CaptionText`](../../references/OpenJK/code/cgame/cg_text.cpp#L224), [`CG_DrawCaptionText`](../../references/OpenJK/code/cgame/cg_text.cpp#L392), [`CG_CaptionText_f`](../../references/OpenJK/code/cgame/cg_servercmds.cpp#L181) → [`idPlayerView::SingleView`](../../src/game/PlayerView.cpp#L726). display implemented, cancel open. Both language runs resolved the 19 opening lines. Complete font coverage remains open. [display recorded · 20583a745](jkx-sp-parity.md#2026-12-12-yavin-cinematic-qualification)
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

#### mission.ignition

rule — Accept a scripted blade activation

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`Q3_SetSaberActive`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L6258) → [`jkxJedi::IgniteBlade`](../../src/game/jkx/ai/Jedi.cpp#L5324). rule open. Check whether scripted activation obeys blade ownership and held state.
- [JK2MP](jkx-saber-source-inventory.md) · N/A. This outcome concerns campaign actors or script state.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`Q3_SetSaberActive`](../../references/OpenJK/code/game/Q3_Interface.cpp#L6393) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · N/A. This outcome concerns campaign actors or script state.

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

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`Q3_SetMusicState`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L4029), [`G_DynamicMusicUpdate`](../../references/OpenJK/codeJK2/game/g_main.cpp#L196) → [`FormatMusicStateSet`](../../src/tools/q3converter/Q3Icarus.cpp#L2030). policy implemented. M13 The forced cue is separate from dynamic threat selection.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`Q3_SetMusicState`](../../references/OpenJK/code/game/Q3_Interface.cpp#L3922), [`G_DynamicMusicUpdate`](../../references/OpenJK/code/game/g_main.cpp#L249) → unassigned. policy open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`Q3_SetMusicState`](../../references/OpenJK/codemp/game/g_ICARUScb.c#L3957) → unassigned. policy open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.navigation

goal — Submit an actor navigation goal

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`Q3_SetNavGoal`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L1937) → [`jkxNPC::Event_StartNavGoal`](../../src/game/jkx/ai/NPC.cpp#L2703). goal implemented. M09 The event accepts a script request. Movement completion remains a separate decision.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`Q3_SetNavGoal`](../../references/OpenJK/code/game/Q3_Interface.cpp#L1861) → unassigned. goal open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`Q3_SetNavGoal`](../../references/OpenJK/codemp/game/g_ICARUScb.c#L2276) → unassigned. goal open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.objectives

show — Display a mission objective · complete — Mark it complete · isolate — Reject objectives belonging to another campaign

- [JK2SP](jkx-mission-source-inventory.md) · common · [`Q3_SetObjective`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L722), [`OBJ_SetPendingObjectives`](../../references/OpenJK/codeJK2/game/g_objectives.cpp#L44), [`OBJ_SaveMissionObjectives`](../../references/OpenJK/codeJK2/game/g_objectives.cpp#L63), [`OBJ_LoadMissionObjectives`](../../references/OpenJK/codeJK2/game/g_objectives.cpp#L93) → [`idPlayer::SetObjective`](../../src/game/jkx/sp/script/Objectives.inl#L43). show implemented, complete implemented, isolate open. M12 dispatches converted objective names and updates player state.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Campaign objective progression is outside multiplayer match scoring.
- [JK3SP](jkx-mission-source-inventory.md#academy-objective-tables) · common · [`Q3_SetObjective`](../../references/OpenJK/code/game/Q3_Interface.cpp#L751), [`OBJ_SetPendingObjectives`](../../references/OpenJK/code/game/g_objectives.cpp#L42), [`OBJ_SaveMissionObjectives`](../../references/OpenJK/code/game/g_objectives.cpp#L61), [`OBJ_LoadMissionObjectives`](../../references/OpenJK/code/game/g_objectives.cpp#L91) → [`idPlayer::SetObjective`](../../src/game/jkx/sp/script/Objectives.inl#L43). show implemented, complete implemented, isolate implemented. Yavin OBJ2 changed from state 1 to 3 and rejected a Kejim objective. [show recorded, complete recorded, isolate recorded · 20583a745](jkx-sp-parity.md#mission-owned-yavin-objectives)
- [JK3MP](jkx-mission-source-inventory.md) · N/A. Campaign objective progression is outside multiplayer match scoring.

#### mission.parameters

slot — Distinguish source parameter slots from float variables

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`Q3_SetParm`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L4108), [`CTaskManager::Set`](../../references/OpenJK/codeJK2/icarus/TaskManager.cpp#L1501) → [`FormatSourceParmSet`](../../src/tools/q3converter/Q3Icarus.cpp#L844). slot implemented. M08 The adapter interprets SET in the context of its receiver.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`Q3_SetParm`](../../references/OpenJK/code/game/Q3_Interface.cpp#L4061), [`CTaskManager::Set`](../../references/OpenJK/code/icarus/TaskManager.cpp#L1499) → unassigned. slot open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`Q3_SetParm`](../../references/OpenJK/codemp/game/g_ICARUScb.c#L4014), [`CTaskManager::Set`](../../references/OpenJK/codemp/icarus/TaskManager.cpp#L1499) → unassigned. slot open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.relay

forward — Use the authored target and retain the activator

- [JK2SP](jkx-mission-source-inventory.md) · native · [`target_relay_use`](../../references/OpenJK/codeJK2/game/g_target.cpp#L426), [`target_counter_use`](../../references/OpenJK/codeJK2/game/g_target.cpp#L581) → [`jkxRelay::Event_UseGo`](../../src/game/jkx/sp/script/Relay.cpp#L65). forward implemented. M03 covers the relay. Multi-stage counter behavior needs separate review.
- [JK2MP](jkx-mission-source-inventory.md) · unresolved · [`target_relay_use`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_target.c#L368) → unassigned. forward open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`target_relay_use`](../../references/OpenJK/code/game/g_target.cpp#L424), [`target_counter_use`](../../references/OpenJK/code/game/g_target.cpp#L579) → unassigned. forward open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`target_relay_use`](../../references/OpenJK/codemp/game/g_target.c#L502), [`target_counter_use`](../../references/OpenJK/codemp/game/g_target.c#L629) → unassigned. forward open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.remote-view

steer — Steer a remote actor · restore — Release its private view on exit

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`Q3_SetViewEntity`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L3261), [`G_SetViewEntity`](../../references/OpenJK/codeJK2/game/g_active.cpp#L192), [`G_ClearViewEntity`](../../references/OpenJK/codeJK2/game/g_active.cpp#L166) → [`idPlayer::BeginRemoteView`](../../src/game/jkx/sp/camera/PlayerViewControl.inl#L144). steer implemented, restore implemented. M20 Camera origin follows the remote actor without cancelling the world cinematic.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`Q3_SetViewEntity`](../../references/OpenJK/code/game/Q3_Interface.cpp#L3160), [`G_SetViewEntity`](../../references/OpenJK/code/game/g_active.cpp#L240), [`G_ClearViewEntity`](../../references/OpenJK/code/game/g_active.cpp#L214) → unassigned. steer open, restore open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`Q3_SetViewEntity`](../../references/OpenJK/codemp/game/g_ICARUScb.c#L3337) → unassigned. steer open, restore open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.roff

move — Advance native mover transforms for an active clip · events — Deliver all notetracks

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`CTaskManager::Play`](../../references/OpenJK/codeJK2/icarus/TaskManager.cpp#L1614), [`Q3_Play`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L9182), [`G_LoadRoff`](../../references/OpenJK/codeJK2/game/g_roff.cpp#L416), [`G_Roff`](../../references/OpenJK/codeJK2/game/g_roff.cpp#L483), [`G_RoffNotetrackCallback`](../../references/OpenJK/codeJK2/game/g_roff.cpp#L36) → [`idMover::UpdateRoff`](../../src/game/Mover.cpp#L1470). move implemented, events open. M10 Clip decoding alone leaves notetrack behavior open.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`CTaskManager::Play`](../../references/OpenJK/code/icarus/TaskManager.cpp#L1612), [`G_LoadRoff`](../../references/OpenJK/code/game/g_roff.cpp#L641), [`G_Roff`](../../references/OpenJK/code/game/g_roff.cpp#L717), [`G_RoffNotetrackCallback`](../../references/OpenJK/code/game/g_roff.cpp#L41) → unassigned. move open, events open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`CTaskManager::Play`](../../references/OpenJK/codemp/icarus/TaskManager.cpp#L1612), [`Q3_Play`](../../references/OpenJK/codemp/game/g_ICARUScb.c#L545) → unassigned. move open, events open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.runner

delay — Schedule script execution with the activator · limits — Honor runner limits and cooldowns

- [JK2SP](jkx-mission-source-inventory.md) · native · [`target_scriptrunner_use`](../../references/OpenJK/codeJK2/game/g_target.cpp#L799), [`ICARUS_RunScript`](../../references/OpenJK/codeJK2/game/g_ICARUS.cpp#L90), [`CSequencer::Run`](../../references/OpenJK/codeJK2/icarus/Sequencer.cpp#L330), [`scriptrunner_run`](../../references/OpenJK/codeJK2/game/g_target.cpp#L724) → [`jkxScriptRunner::Event_Run`](../../src/game/jkx/sp/script/ScriptRunner.cpp#L80). delay implemented, limits implemented. M02 passes the activator through the delayed Q4 event.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP has no campaign target_scriptrunner_use dispatch.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`target_scriptrunner_use`](../../references/OpenJK/code/game/g_target.cpp#L798), [`CSequencer::Run`](../../references/OpenJK/code/icarus/Sequencer.cpp#L383), [`scriptrunner_run`](../../references/OpenJK/code/game/g_target.cpp#L722) → unassigned. delay open, limits open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`target_scriptrunner_use`](../../references/OpenJK/codemp/game/g_target.c#L857), [`ICARUS_RunScript`](../../references/OpenJK/codemp/icarus/GameInterface.cpp#L87), [`CSequencer::Run`](../../references/OpenJK/codemp/icarus/Sequencer.cpp#L327), [`scriptrunner_run`](../../references/OpenJK/codemp/game/g_target.c#L772) → unassigned. delay open, limits open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.security-view

enter — Select a private security camera · exit — Exit the view and activate the exit target

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`security_panel_use`](../../references/OpenJK/codeJK2/game/g_mover.cpp#L2546), [`SP_misc_camera`](../../references/OpenJK/codeJK2/game/g_misc.cpp#L679), [`G_SetViewEntity`](../../references/OpenJK/codeJK2/game/g_active.cpp#L192) → [`idPlayer::BeginSecurityCamera`](../../src/game/jkx/sp/camera/PlayerViewControl.inl#L1). enter implemented, exit implemented. M19 Security camera availability and view ownership are independent of global cinematic mode.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`security_panel_use`](../../references/OpenJK/code/game/g_mover.cpp#L2609), [`SP_misc_camera`](../../references/OpenJK/code/game/g_misc.cpp#L888), [`G_SetViewEntity`](../../references/OpenJK/code/game/g_active.cpp#L240) → unassigned. enter open, exit open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · N/A. The scoped campaign interaction is outside the Academy multiplayer match interface.

#### mission.shake

rule — Apply camera shake for the scripted duration

- [JK2SP](jkx-mission-source-inventory.md) · unresolved · [`CGCam_Shake`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L1225) → [`idThread::Event_CameraShake`](../../src/game/script/Script_Thread.cpp#L2013). rule open. M17. The native thread event takes milliseconds. Compare the authored amplitude and expiry.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. This outcome concerns campaign actors or script state.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`CGCam_Shake`](../../references/OpenJK/code/cgame/cg_camera.cpp#L1356) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · N/A. This outcome concerns campaign actors or script state.

#### mission.signal

consume — Latch a case-sensitive signal until its first consumer · persist — Preserve an unconsumed signal across a save

- [JK2SP](jkx-mission-source-inventory.md) · common · [`CTaskManager::Signal`](../../references/OpenJK/codeJK2/icarus/TaskManager.cpp#L1592), [`CTaskManager::WaitSignal`](../../references/OpenJK/codeJK2/icarus/TaskManager.cpp#L1163) → [`idEntity::Event_ScriptSignal`](../../src/game/jkx/sp/script/AffectEvents.inl#L16). consume implemented, persist open. World keys preserve signal names. The first waiter consumes the latch.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast multiplayer has no campaign ICARUS task interpreter.
- [JK3SP](jkx-mission-source-inventory.md#yavin-script-dispatch-and-waits--2026-12-12) · common · [`CTaskManager::Signal`](../../references/OpenJK/code/icarus/TaskManager.cpp#L1590), [`CTaskManager::WaitSignal`](../../references/OpenJK/code/icarus/TaskManager.cpp#L1162) → [`idEntity::Event_ScriptSignal`](../../src/game/jkx/sp/script/AffectEvents.inl#L16). consume implemented, persist open. The post-reload probe checked duplicate publication and case sensitivity. An already pending signal at save time remains unverified.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`CTaskManager::Signal`](../../references/OpenJK/codemp/icarus/TaskManager.cpp#L1590), [`CTaskManager::WaitSignal`](../../references/OpenJK/codemp/icarus/TaskManager.cpp#L1161) → unassigned. consume open, persist open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.skip

callback — Dispatch the registered skip callback once · exit — Exit the cinematic scope into the playable map

- [JK2SP](jkx-mission-source-inventory.md) · common · [`Q3_SetCinematicSkipScript`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L4699) → [`idGameLocal::SetCinematicSkipScript`](../../src/game/Game_local.cpp#L9572). callback implemented, exit implemented. M18 scopes the callback and cancels outstanding cinematic work.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast multiplayer has no campaign ICARUS task interpreter.
- [JK3SP](jkx-mission-source-inventory.md) · common · [`Q3_SetCinematicSkipScript`](../../references/OpenJK/code/game/Q3_Interface.cpp#L4777) → [`idGameLocal::SetCinematicSkipScript`](../../src/game/Game_local.cpp#L9572). callback implemented, exit implemented. Each of three authored skip routes reached Yavin1b with Rosh at 100 health. [Fixture](../../tools/tests/jkx_yavin_opening.py) [callback recorded, exit recorded · 20583a745](jkx-sp-parity.md#2026-12-12-yavin-cinematic-qualification)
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

- [JK2SP](jkx-mission-source-inventory.md) · native · [`Touch_Multi`](../../references/OpenJK/codeJK2/game/g_trigger.cpp#L164), [`multi_trigger_run`](../../references/OpenJK/codeJK2/game/g_trigger.cpp#L61) → [`idTrigger_Multi::Event_Touch`](../../src/game/Trigger.cpp#L731). touch implemented. M22 Native trigger filtering precedes named activation.
- [JK2MP](jkx-mission-source-inventory.md) · unresolved · [`Touch_Multi`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_trigger.c#L130) → unassigned. touch open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`Touch_Multi`](../../references/OpenJK/code/game/g_trigger.cpp#L181), [`multi_trigger_run`](../../references/OpenJK/code/game/g_trigger.cpp#L64) → unassigned. touch open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`Touch_Multi`](../../references/OpenJK/codemp/game/g_trigger.c#L371), [`multi_trigger_run`](../../references/OpenJK/codemp/game/g_trigger.c#L53) → unassigned. touch open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.variables

rule — Retain named script values for the map lifetime

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`Q3_DeclareVariable`](../../references/OpenJK/codeJK2/game/Q3_Registers.cpp#L72), [`Q3_GetFloatVariable`](../../references/OpenJK/codeJK2/game/Q3_Registers.cpp#L152), [`Q3_SetFloatVariable`](../../references/OpenJK/codeJK2/game/Q3_Registers.cpp#L232) → [`idEntity::Event_FloatVar`](../../src/game/jkx/sp/script/VariableEvents.inl#L27). rule partial. MX01. Partial. World spawnArgs hold map-lifetime icarus_var_ floats. Declaration initializes zero only once. An undeclared update fails. String and vector registers cannot be inferred from this mapping.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. This outcome concerns campaign actors or script state.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`CQuake3GameInterface::DeclareVariable`](../../references/OpenJK/code/game/Q3_Interface.cpp#L11120), [`CQuake3GameInterface::GetFloatVariable`](../../references/OpenJK/code/game/Q3_Interface.cpp#L7070), [`CQuake3GameInterface::SetFloatVariable`](../../references/OpenJK/code/game/Q3_Interface.cpp#L7150) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · N/A. This outcome concerns campaign actors or script state.

#### mission.voice

dispatch — Schedule actor dialogue without extending an unrelated animation wait · audio — Match retail voice attenuation and mix

- [JK2SP](jkx-mission-source-inventory.md) · common · [`CTaskManager::Sound`](../../references/OpenJK/codeJK2/icarus/TaskManager.cpp#L1217), [`Q3_PlaySound`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L1006) → [`idEntity::Event_StartSoundShader`](../../src/game/Entity.cpp#L6310). dispatch implemented, audio open. Kejim emitted nine cues and showed Jan and Kyle facial motion. Audio was muted. [Fixture](../../tools/tests/jkx_yavin_opening.py) [dispatch recorded · 20583a745](jkx-sp-parity.md#2026-12-12-yavin-cinematic-qualification)
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast multiplayer has no campaign ICARUS task interpreter.
- [JK3SP](jkx-mission-source-inventory.md) · common · [`CTaskManager::Sound`](../../references/OpenJK/code/icarus/TaskManager.cpp#L1216) → [`idEntity::Event_StartSoundShader`](../../src/game/Entity.cpp#L6310). dispatch implemented, audio open. Both language runs resolved the 19 opening lines. The former 51-second animation delay was absent. [Fixture](../../tools/tests/jkx_yavin_opening.py) [dispatch recorded · 20583a745](jkx-sp-parity.md#2026-12-12-yavin-cinematic-qualification)
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`CTaskManager::Sound`](../../references/OpenJK/codemp/icarus/TaskManager.cpp#L1215), [`Q3_PlaySound`](../../references/OpenJK/codemp/game/g_ICARUScb.c#L418) → unassigned. dispatch open, audio open. Review the retail caller and variant-specific rules before assigning credit.

#### mission.wait

wait — Schedule a timed script wait · tasks — Complete every asynchronous task type

- [JK2SP](jkx-mission-source-inventory.md) · specialized · [`CTaskManager::Wait`](../../references/OpenJK/codeJK2/icarus/TaskManager.cpp#L1079), [`CTaskManager::Completed`](../../references/OpenJK/codeJK2/icarus/TaskManager.cpp#L929), [`Q3_TaskIDComplete`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L567) → [`idThread::WaitSec`](../../src/game/script/Script_Thread.cpp#L1196). wait implemented, tasks partial. M07 WaitSec handles elapsed time. Navigation and mover status depend on different completion tokens.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Outcast MP lacks this campaign script path.
- [JK3SP](jkx-mission-source-inventory.md) · unresolved · [`CTaskManager::Wait`](../../references/OpenJK/code/icarus/TaskManager.cpp#L1078), [`CTaskManager::Completed`](../../references/OpenJK/code/icarus/TaskManager.cpp#L928), [`Q3_TaskIDComplete`](../../references/OpenJK/code/game/Q3_Interface.cpp#L615) → unassigned. wait open, tasks open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-mission-source-inventory.md) · unresolved · [`CTaskManager::Wait`](../../references/OpenJK/codemp/icarus/TaskManager.cpp#L1077), [`CTaskManager::Completed`](../../references/OpenJK/codemp/icarus/TaskManager.cpp#L927), [`Q3_TaskIDComplete`](../../references/OpenJK/codemp/icarus/Q3_Interface.cpp#L152) → unassigned. wait open, tasks open. Review the retail caller and variant-specific rules before assigning credit.

### Modes evidence

[Back to subsystems](#subsystems) · 7 registered

#### modes.duel-rotation

rotation — Apply retail tournament rotation after a duel

- [JK2SP](jkx-modes-source-inventory.md) · N/A. Tournament rotation is outside campaign duel AI.
- [JK2MP](jkx-modes-source-inventory.md) · unresolved · [`CheckTournament`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_main.c#L1592) → unassigned. rotation missing. Q4 session lifecycle does not establish Jedi duel rotation.
- [JK3SP](jkx-modes-source-inventory.md) · N/A. Tournament rotation is outside campaign duel AI.
- [JK3MP](jkx-modes-source-inventory.md) · unresolved · [`CheckTournament`](../../references/OpenJK/codemp/game/g_main.c#L2271) → unassigned. rotation missing. Academy rotation and Power Duel rules remain unported.

#### modes.exit

rule — Resolve the retail score and time limits

- [JK2SP](jkx-modes-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-modes-source-inventory.md) · unresolved · [`CheckExitRules`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_main.c#L1478) → unassigned. rule open. Compare the Q4 end conditions with Raven overtime and team rules.
- [JK3SP](jkx-modes-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-modes-source-inventory.md) · unresolved · [`CheckExitRules`](../../references/OpenJK/codemp/game/g_main.c#L1915) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### modes.holocron

rule — Grant powers from held holocrons

- [JK2SP](jkx-modes-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · exclusive · [`HolocronUpdate`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L4162) → unassigned. rule missing. No Holocron mode grants.
- [JK3SP](jkx-modes-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-modes-source-inventory.md) · unresolved · [`HolocronUpdate`](../../references/OpenJK/codemp/game/w_force.c#L4731) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### modes.jedi-master

rule — Enforce the Jedi Master power rules

- [JK2SP](jkx-modes-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · exclusive · [`JediMasterUpdate`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L4255) → unassigned. rule missing. No Jedi Master mode power rules.
- [JK3SP](jkx-modes-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-modes-source-inventory.md) · unresolved · [`JediMasterUpdate`](../../references/OpenJK/codemp/game/w_force.c#L4833) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### modes.respawn

rule — Reset resources and transient power state on ordinary respawn

- [JK2SP](jkx-modes-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-modes-source-inventory.md) · specialized · [`ClientSpawn`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c#L1536), [`respawn`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c#L767) → [`jkxMultiplayerPlayer::SpawnToPoint`](../../src/game/jkx/mp/Player.cpp#L283). rule implemented. The new life clears shock, Grip, pending traces and held commands. Two impaired runs reached life 5 with 100 HP, 100 Force and Speed off. [Fixture](../../tools/tests/jkx_mp_prediction.py) [rule recorded · 2553c3136](jkx-mp-parity.md#lightning-death-and-fresh-life)
- [JK3SP](jkx-modes-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-modes-source-inventory.md) · unresolved · [`ClientSpawn`](../../references/OpenJK/codemp/game/g_client.c#L3090) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### modes.scoring

rule — Apply mode-specific score changes

- [JK2SP](jkx-modes-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-modes-source-inventory.md) · specialized · [`AddScore`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L540) → unassigned. rule missing. Q4 publishes match standings. Retail scoring decisions remain unported.
- [JK3SP](jkx-modes-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-modes-source-inventory.md) · unresolved · [`AddScore`](../../references/OpenJK/codemp/game/g_combat.c#L456) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### modes.session

rule — Preserve match membership across level changes

- [JK2SP](jkx-modes-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-modes-source-inventory.md) · unresolved · [`G_WriteClientSessionData`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_session.c#L23), [`G_WriteSessionData`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_session.c#L194) → unassigned. rule open. Review spectator state and team persistence independently of campaign travel.
- [JK3SP](jkx-modes-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-modes-source-inventory.md) · unresolved · [`G_WriteClientSessionData`](../../references/OpenJK/codemp/game/g_session.c#L46), [`G_WriteSessionData`](../../references/OpenJK/codemp/game/g_session.c#L276) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

### Network evidence

[Back to subsystems](#subsystems) · 10 registered

#### network.command-events

rule — Deliver player events and optional payloads

- [JK2SP](jkx-network-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_AddEvent`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L178), [`PM_AddEventWithParm`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L182) → [`jkxMultiplayerPlayer::ClientReceiveEvent`](../../src/game/jkx/mp/Player.cpp#L390). rule implemented. Q4 entity events and command replay replace predictable event rings. Native event payloads carry action data. Event coverage varies by action.
- [JK3SP](jkx-network-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-network-source-inventory.md) · unresolved · [`PM_AddEvent`](../../references/OpenJK/codemp/game/bg_pmove.c#L882), [`PM_AddEventWithParm`](../../references/OpenJK/codemp/game/bg_pmove.c#L886) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### network.command-phases

rule — Bracket predicted physics with command decisions

- [JK2SP](jkx-network-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PmoveSingle`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L4208) → [`jkxMultiplayerPlayer::BeginMove`](../../src/game/jkx/mp/Player.cpp#L1059). rule partial. BeginMove and EndMove wrap native movement. Retail event sequence only partly mapped.
- [JK3SP](jkx-network-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-network-source-inventory.md) · unresolved · [`PmoveSingle`](../../references/OpenJK/codemp/game/bg_pmove.c#L10167) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### network.command-replay

replay — Replay unacknowledged movement commands · triggers — Predict trigger interaction · recoil — Reconcile speculative recoil

- [JK2SP](jkx-network-source-inventory.md) · N/A. Network command reconciliation requires a multiplayer session.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`CG_PredictPlayerState`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L568) → [`jkxMultiplayerPlayer::ClientPredictionThink`](../../src/game/jkx/mp/Player.cpp#L1244). replay implemented, triggers open, recoil partial. Q4 buffers commands. Trigger prediction and speculative recoil remain open.
- [JK3SP](jkx-network-source-inventory.md) · N/A. Network command reconciliation requires a multiplayer session.
- [JK3MP](jkx-network-source-inventory.md) · unresolved · [`CG_PredictPlayerState`](../../references/OpenJK/codemp/cgame/cg_predict.c#L927) → unassigned. replay open, triggers open, recoil open. Review the retail caller and variant-specific rules before assigning credit.

#### network.command-rng

rule — Reproduce randomized move choices during replay

- [JK2SP](jkx-network-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PM_irand_timesync`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L5) → [`SaberCommandIndex`](../../src/game/jkx/jk2mp/SaberAttack.h#L7). rule partial. Command-seeded low bits used for neutral and bounce choices. Draw order across chains open. Server and owner matched strike deadlines for three styles under impairment. [Fixture](../../tools/tests/jkx_mp_prediction.py) [rule recorded · 2553c3136](jkx-mp-parity.md#synchronized-neutral-styles)
- [JK3SP](jkx-network-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-network-source-inventory.md) · unresolved · [`PM_irand_timesync`](../../references/OpenJK/codemp/game/bg_saber.c#L38) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### network.integrate

rule — Integrate the buffered movement command

- [JK2SP](jkx-network-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`Pmove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L4493) → [`idPhysics_Player::MovePlayer`](../../src/game/physics/Physics_Player.cpp#L1654). rule implemented. Q4 command simulation replaces retail substep loop.
- [JK3SP](jkx-network-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-network-source-inventory.md) · unresolved · [`Pmove`](../../references/OpenJK/codemp/game/bg_pmove.c#L11172) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### network.rejoin

rule — Clear predicted powers after spectating and rejoining

- [JK2SP](jkx-network-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-network-source-inventory.md) · specialized · [`SetTeam`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_cmds.c#L590), [`ClientBegin`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_client.c#L1386) → [`jkxMultiplayerPlayer::SpawnToPoint`](../../src/game/jkx/mp/Player.cpp#L283). rule implemented. A new life resets predicted state and increments the lifetime counter. The three-peer GAMEON run supersedes the earlier one-client check. [Fixture](../../tools/tests/jkx_mp_prediction.py) [rule recorded · 2553c3136](jkx-mp-parity.md#spectate-and-rejoin-during-gameplay)
- [JK3SP](jkx-network-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-network-source-inventory.md) · unresolved · [`SetTeam`](../../references/OpenJK/codemp/game/g_cmds.c#L637), [`ClientBegin`](../../references/OpenJK/codemp/game/g_client.c#L2606) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### network.remote-pose

rule — Smooth remote player motion between updates

- [JK2SP](jkx-network-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`CG_InterpolatePlayerState`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L189) → [`idPlayer::NonLocalClientPredictionThink`](../../src/game/Player.cpp#L20458). rule implemented. Native remote smoothing and prediction.
- [JK3SP](jkx-network-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-network-source-inventory.md) · unresolved · [`CG_InterpolatePlayerState`](../../references/OpenJK/codemp/cgame/cg_predict.c#L449) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### network.snapshot

rule — Reconstruct player state from the network payload

- [JK2SP](jkx-network-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`CG_EntityStateToPlayerState`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L425) → [`jkxMultiplayerPlayer::ReadFromSnapshot`](../../src/game/jkx/mp/Player.cpp#L459). rule implemented. Q4 player payload plus JKX state replace entityState reconstruction.
- [JK3SP](jkx-network-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-network-source-inventory.md) · unresolved · [`CG_EntityStateToPlayerState`](../../references/OpenJK/codemp/cgame/cg_predict.c#L743) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### network.solids

rule — Include linked contents and solids in client prediction queries

- [JK2SP](jkx-network-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`CG_BuildSolidList`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L26), [`CG_ClipMoveToEntities`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L65), [`CG_Trace`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L130), [`CG_PointContents`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L147) → [`idPlayer::LocalClientPredictionThink`](../../src/game/Player.cpp#L20204). rule implemented. Q4 uses linked clip models in the predicted world. Clip world queries include linked entities. Native swept collision query. Q4 contents queries replace snapshot iteration.
- [JK3SP](jkx-network-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-network-source-inventory.md) · unresolved · [`CG_BuildSolidList`](../../references/OpenJK/codemp/cgame/cg_predict.c#L67), [`CG_ClipMoveToEntities`](../../references/OpenJK/codemp/cgame/cg_predict.c#L232), [`CG_Trace`](../../references/OpenJK/codemp/cgame/cg_predict.c#L373), [`CG_PointContents`](../../references/OpenJK/codemp/cgame/cg_predict.c#L407) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### network.vehicle-replay

pilot — Replay mounted movement from the vehicle snapshot · transfer — Reconcile the mount and dismount ownership change

- [JK2SP](jkx-network-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK2MP](jkx-network-source-inventory.md) · N/A. Outcast MP lacks the Academy pilot prediction branch.
- [JK3SP](jkx-network-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK3MP](jkx-network-source-inventory.md#multiplayer-prediction-ownership) · specialized · [`CG_PredictPlayerState`](../../references/OpenJK/codemp/cgame/cg_predict.c#L927), [`CG_Piloting`](../../references/OpenJK/codemp/cgame/cg_predict.c#L39) → unassigned. pilot missing, transfer missing. Academy calls Pmove on cg_vehPmove while piloting. JKX lacks the separate predicted vehicle owner and handoff.

### Npc evidence

[Back to subsystems](#subsystems) · 41 registered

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

- [JK2SP](jkx-npc-source-inventory.md) · common · [`G_CheckAlertEvents`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L498), [`AddSoundEvent`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L599), [`AddSightEvent`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L646), [`G_GetLightLevel`](../../references/OpenJK/codeJK2/game/NPC_senses.cpp#L413) → [`CheckAlertEvents`](../../src/game/jkx/ai/AlertEvents.cpp#L121). senses implemented. N09 Equal severity favors sound across senses.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md#shared-alerts-and-squad-contact--2026-12-12) · common · [`G_CheckAlertEvents`](../../references/OpenJK/code/game/NPC_senses.cpp#L628), [`AddSoundEvent`](../../references/OpenJK/code/game/NPC_senses.cpp#L758), [`AddSightEvent`](../../references/OpenJK/code/game/NPC_senses.cpp#L812), [`G_GetLightLevel`](../../references/OpenJK/code/game/NPC_senses.cpp#L502) → [`CheckAlertEvents`](../../src/game/jkx/ai/AlertEvents.cpp#L121). senses implemented. Ordinary listeners share event ranking. Academy ground-only queries remain unresolved.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`G_CheckAlertEvents`](../../references/OpenJK/codemp/game/NPC_senses.c#L499), [`AddSoundEvent`](../../references/OpenJK/codemp/game/NPC_senses.c#L601), [`AddSightEvent`](../../references/OpenJK/codemp/game/NPC_senses.c#L645), [`G_GetLightLevel`](../../references/OpenJK/codemp/game/NPC_senses.c#L409) → unassigned. senses open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.avoidance

rule — Steer around a blocker on an active route

- [JK2SP](jkx-npc-source-inventory.md) · native · [`NAVNEW_SidestepBlocker`](../../references/OpenJK/codeJK2/game/g_navnew.cpp#L243), [`CNavigator::RouteBlocked`](../../references/OpenJK/codeJK2/game/g_navigator.cpp#L2130) → [`GetObstacles`](../../src/game/ai/AI_pathing.cpp#L503). rule implemented. NX02. Native avoidance. AAS supplies the route and obstacle paths steer around blockers. The debug goal, seek position and slide contact are independent observations. A slide contact alone cannot establish route failure.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots use a separate decision loop.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`STEER::AvoidCollisions`](../../references/OpenJK/code/game/g_navigator.cpp#L5366) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NAVNEW_SidestepBlocker`](../../references/OpenJK/codemp/game/g_navnew.c#L244) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### npc.cinematic

rule — Give cinematic orders priority over ordinary AI

- [JK2SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSCinematic`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L232), [`NPC_ApplyScriptFlags`](../../references/OpenJK/codeJK2/game/NPC.cpp#L872) → [`jkxNPC::CinematicOwnsBehavior`](../../src/game/jkx/ai/NPC.cpp#L1164). rule open. N04. Check script flags and ownership through interruption.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots use a separate decision loop.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSCinematic`](../../references/OpenJK/code/game/NPC_behavior.cpp#L234), [`NPC_ApplyScriptFlags`](../../references/OpenJK/code/game/NPC.cpp#L975) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSCinematic`](../../references/OpenJK/codemp/game/NPC_behavior.c#L231), [`NPC_ApplyScriptFlags`](../../references/OpenJK/codemp/game/NPC.c#L620) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### npc.droid-pain

rule — React to damage on ground droids

- [JK2SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_Droid_Pain`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L287) → [`jkxGroundDroid::Damage`](../../src/game/jkx/ai/GroundDroid.cpp#L11). rule open. N18. The common damage path is separate from Gonk battery transfer.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots use a separate decision loop.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_Droid_Pain`](../../references/OpenJK/code/game/AI_Droid.cpp#L286) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_Droid_Pain`](../../references/OpenJK/codemp/game/NPC_AI_Droid.c#L295) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### npc.droid-patrol

patrol — Dispatch ground droid patrol · others — Cover all neutral droid variants

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_BehaviorSet_Droid`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1494), [`NPC_BSDroid_Default`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L548), [`Droid_Patrol`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L120), [`Droid_Run`](../../references/OpenJK/codeJK2/game/AI_Droid.cpp#L190) → [`jkxGroundDroid::UsesDroidBehavior`](../../src/game/jkx/ai/GroundDroid.cpp#L38). patrol implemented, others partial. N17 The authored Gonk patrol establishes the supported branch only. [Fixture](../../tools/tests/kejim_npc_runtime.py) [patrol recorded · 20583a745](jkx-sp-parity.md#kejim-post-gonk-and-shared-ground-droid-behavior)
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BehaviorSet_Droid`](../../references/OpenJK/code/game/NPC.cpp#L1632), [`NPC_BSDroid_Default`](../../references/OpenJK/code/game/AI_Droid.cpp#L551), [`Droid_Patrol`](../../references/OpenJK/code/game/AI_Droid.cpp#L119), [`Droid_Run`](../../references/OpenJK/code/game/AI_Droid.cpp#L189) → unassigned. patrol open, others open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BehaviorSet_Droid`](../../references/OpenJK/codemp/game/NPC.c#L1169), [`NPC_BSDroid_Default`](../../references/OpenJK/codemp/game/NPC_AI_Droid.c#L619), [`Droid_Patrol`](../../references/OpenJK/codemp/game/NPC_AI_Droid.c#L124), [`Droid_Run`](../../references/OpenJK/codemp/game/NPC_AI_Droid.c#L197) → unassigned. patrol open, others open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.duel-fire

rule — Withhold fire into a saber duel

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`NPC_BSST_Attack`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L2399), [`NPC_BSEmplaced`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1656) → [`jkxNPC::EnemyInSaberDuel`](../../src/game/jkx/ai/NPC_Weapon.cpp#L865). rule open. Check mounted and mobile firing lanes independently when an ally enters a saber duel.
- [JK2MP](jkx-saber-source-inventory.md) · N/A. Outcast MP bots use a separate decision loop.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`NPC_BSST_Attack`](../../references/OpenJK/code/game/AI_Stormtrooper.cpp#L2258), [`NPC_BSEmplaced`](../../references/OpenJK/code/game/NPC_behavior.cpp#L2002) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`NPC_BSST_Attack`](../../references/OpenJK/codemp/game/NPC_AI_Stormtrooper.c#L2445), [`NPC_BSEmplaced`](../../references/OpenJK/codemp/game/NPC_behavior.c#L1671) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### npc.fire-lane

request — Check muzzle clearance before infantry fire

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_BSST_Attack`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L2399), [`ST_ResolveBlockedShot`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1351), [`ST_CheckFireState`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1402) → [`jkxNPC::UpdateInfantryCombat`](../../src/game/jkx/ai/Squad.cpp#L700). request implemented. N12 separates clearance, cover fire and the squad maneuver.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSST_Attack`](../../references/OpenJK/code/game/AI_Stormtrooper.cpp#L2258), [`ST_ResolveBlockedShot`](../../references/OpenJK/code/game/AI_Stormtrooper.cpp#L1455), [`ST_CheckFireState`](../../references/OpenJK/code/game/AI_Stormtrooper.cpp#L1506) → unassigned. request open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSST_Attack`](../../references/OpenJK/codemp/game/NPC_AI_Stormtrooper.c#L2445), [`ST_ResolveBlockedShot`](../../references/OpenJK/codemp/game/NPC_AI_Stormtrooper.c#L1395), [`ST_CheckFireState`](../../references/OpenJK/codemp/game/NPC_AI_Stormtrooper.c#L1447) → unassigned. request open. Review the retail caller and variant-specific rules before assigning credit.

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

- [JK2SP](jkx-npc-source-inventory.md) · native · [`NPC_ReachedGoal`](../../references/OpenJK/codeJK2/game/NPC_goal.cpp#L140), [`NAV_HitNavGoal`](../../references/OpenJK/codeJK2/game/g_nav.cpp#L156), [`NPC_MoveToGoal`](../../references/OpenJK/codeJK2/game/NPC_move.cpp#L402) → [`jkxNPC::NavGoalOverlapsAt`](../../src/game/jkx/ai/NPC.cpp#L2537). radius implemented. N07 The AAS destination and the authored completion radius are distinct.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_ReachedGoal`](../../references/OpenJK/code/game/NPC_goal.cpp#L138), [`NAV_HitNavGoal`](../../references/OpenJK/code/game/g_navnew.cpp#L38), [`NPC_MoveToGoal`](../../references/OpenJK/code/game/NPC_move.cpp#L762) → unassigned. radius open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_ReachedGoal`](../../references/OpenJK/codemp/game/NPC_goal.c#L139), [`NAV_HitNavGoal`](../../references/OpenJK/codemp/game/g_nav.c#L189), [`NPC_MoveToGoal`](../../references/OpenJK/codemp/game/NPC_move.c#L402) → unassigned. radius open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.gonk

transfer — Apply separate donor and recipient battery balances

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_Use`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L976) → [`jkxGonk::TransferCharge`](../../src/game/jkx/ai/Gonk.cpp#L76). transfer implemented. N18 Kejim exercised the interaction separately from Gonk patrol. [Fixture](../../tools/tests/kejim_npc_runtime.py) [transfer recorded · 20583a745](jkx-sp-parity.md#kejim-post-gonk-and-shared-ground-droid-behavior)
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_Use`](../../references/OpenJK/code/game/NPC_reactions.cpp#L1061) → unassigned. transfer open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_Use`](../../references/OpenJK/codemp/game/NPC_reactions.c#L1026) → unassigned. transfer open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.group

refresh — Resolve live members and select a commander

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`AI_GetGroup`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L424), [`AI_RefreshGroup`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L709), [`AI_SetNewGroupCommander`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L531), [`AI_GroupUpdateSquadstates`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L689), [`AI_ValidateGroupMember`](../../references/OpenJK/codeJK2/game/AI_Utils.cpp#L324) → [`Refresh`](../../src/game/jkx/ai/Squad.cpp#L43). refresh implemented. N15 Membership uses live spawn identities.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`AI_GetGroup`](../../references/OpenJK/code/game/AI_Utils.cpp#L430), [`AI_RefreshGroup`](../../references/OpenJK/code/game/AI_Utils.cpp#L715), [`AI_SetNewGroupCommander`](../../references/OpenJK/code/game/AI_Utils.cpp#L537), [`AI_GroupUpdateSquadstates`](../../references/OpenJK/code/game/AI_Utils.cpp#L695), [`AI_ValidateGroupMember`](../../references/OpenJK/code/game/AI_Utils.cpp#L321) → unassigned. refresh open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`AI_GetGroup`](../../references/OpenJK/codemp/game/NPC_AI_Utils.c#L430), [`AI_RefreshGroup`](../../references/OpenJK/codemp/game/NPC_AI_Utils.c#L727), [`AI_SetNewGroupCommander`](../../references/OpenJK/codemp/game/NPC_AI_Utils.c#L540), [`AI_GroupUpdateSquadstates`](../../references/OpenJK/codemp/game/NPC_AI_Utils.c#L705), [`AI_ValidateGroupMember`](../../references/OpenJK/codemp/game/NPC_AI_Utils.c#L330) → unassigned. refresh open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.interrogator

hunt — Match pursuit and melee · parts — Match moving parts

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`Interrogator_Hunt`](../../references/OpenJK/codeJK2/game/AI_Interrogator.cpp#L307), [`Interrogator_Melee`](../../references/OpenJK/codeJK2/game/AI_Interrogator.cpp#L362) → [`jkxInterrogator::Hunt`](../../src/game/jkx/ai/Interrogator.cpp#L45). hunt partial, parts open. N22 The comparison covers only part of the pursuit and melee family.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`Interrogator_Hunt`](../../references/OpenJK/code/game/AI_Interrogator.cpp#L305), [`Interrogator_Melee`](../../references/OpenJK/code/game/AI_Interrogator.cpp#L360) → unassigned. hunt open, parts open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`Interrogator_Hunt`](../../references/OpenJK/codemp/game/NPC_AI_Interrogator.c#L312), [`Interrogator_Melee`](../../references/OpenJK/codemp/game/NPC_AI_Interrogator.c#L367) → unassigned. hunt open, parts open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.interrogator-death

rule — Handle destruction of an interrogator

- [JK2SP](jkx-npc-source-inventory.md) · unresolved · [`Interrogator_die`](../../references/OpenJK/codeJK2/game/AI_Interrogator.cpp#L57) → [`jkxInterrogator::ThinkNPC`](../../src/game/jkx/ai/Interrogator.cpp#L70). rule open. N22. Compare the death path separately from melee reach and animated parts.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots use a separate decision loop.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`Interrogator_die`](../../references/OpenJK/code/game/AI_Interrogator.cpp#L55) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`Interrogator_die`](../../references/OpenJK/codemp/game/NPC_AI_Interrogator.c#L56) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### npc.investigate

request — Handle a suspicious infantry alert

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_ST_InvestigateEvent`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L760), [`NPC_BSST_Sleep`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L472), [`NPC_BSST_Patrol`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1071), [`NPC_BSST_Investigate`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L972) → [`jkxStormtrooper::InvestigateEvent`](../../src/game/jkx/ai/Stormtrooper.cpp#L190). request implemented. N11 separates investigation from immediate acquisition.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_ST_InvestigateEvent`](../../references/OpenJK/code/game/AI_Stormtrooper.cpp#L875), [`NPC_BSST_Sleep`](../../references/OpenJK/code/game/AI_Stormtrooper.cpp#L485), [`NPC_BSST_Patrol`](../../references/OpenJK/code/game/AI_Stormtrooper.cpp#L1196), [`NPC_BSST_Investigate`](../../references/OpenJK/code/game/AI_Stormtrooper.cpp#L1097) → unassigned. request open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_ST_InvestigateEvent`](../../references/OpenJK/codemp/game/NPC_AI_Stormtrooper.c#L800), [`NPC_BSST_Sleep`](../../references/OpenJK/codemp/game/NPC_AI_Stormtrooper.c#L469), [`NPC_BSST_Patrol`](../../references/OpenJK/codemp/game/NPC_AI_Stormtrooper.c#L1111), [`NPC_BSST_Investigate`](../../references/OpenJK/codemp/game/NPC_AI_Stormtrooper.c#L1012) → unassigned. request open. Review the retail caller and variant-specific rules before assigning credit.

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

#### npc.navigation-fire

rule — Allow fire during eligible scripted movement

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_CheckAttack`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2086), [`UpdateGoal`](../../references/OpenJK/codeJK2/game/NPC_goal.cpp#L266) → [`idAI::AllowNavGoalCombat`](../../src/game/ai/AI_States.cpp#L1082). rule partial. NX03. The scripted navigation decision governs whether to mix fire with movement. The hold-position rule can choose ranged fire. A nonnegative readyTime replaces the ordinary action timer check. A forced action has separate simple-think and enemy checks.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots use a separate decision loop.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_CheckAttack`](../../references/OpenJK/code/game/NPC_combat.cpp#L2306), [`UpdateGoal`](../../references/OpenJK/code/game/NPC_goal.cpp#L177) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_CheckAttack`](../../references/OpenJK/codemp/game/NPC_combat.c#L2194), [`UpdateGoal`](../../references/OpenJK/codemp/game/NPC_goal.c#L265) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### npc.noclip-order

travel — Cross an obstruction and return to grounded travel

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_BSNoClip`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1175) → [`jkxNPC::CustomMove`](../../src/game/jkx/ai/NPC.cpp#L219). travel implemented. N05 The script fixture crosses a floor and returns to ordinary movement. [travel recorded · 20583a745](jkx-sp-parity.md#default-npc-behavior-dispatch)
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSNoClip`](../../references/OpenJK/code/game/NPC_behavior.cpp#L1223) → unassigned. travel open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSNoClip`](../../references/OpenJK/codemp/game/NPC_behavior.c#L1181) → unassigned. travel open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.orders

request — Keep an authored order distinct from the current SDK action

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_BehaviorSet_Default`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1220), [`NPC_RunBehavior`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1622), [`NPC_ExecuteBState`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1775), [`NPC_BSDefault`](../../references/OpenJK/codeJK2/game/AI_Default.cpp#L729) → [`jkxNPC::SetBehaviorOrder`](../../src/game/jkx/ai/NPC.cpp#L2117). request implemented. N02 separates authored orders from the active movement and animation states.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BehaviorSet_Default`](../../references/OpenJK/code/game/NPC.cpp#L1314), [`NPC_RunBehavior`](../../references/OpenJK/code/game/NPC.cpp#L1856), [`NPC_ExecuteBState`](../../references/OpenJK/code/game/NPC.cpp#L2161), [`NPC_BSDefault`](../../references/OpenJK/code/game/AI_Default.cpp#L726) → unassigned. request open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BehaviorSet_Default`](../../references/OpenJK/codemp/game/NPC.c#L907), [`NPC_RunBehavior`](../../references/OpenJK/codemp/game/NPC.c#L1322), [`NPC_ExecuteBState`](../../references/OpenJK/codemp/game/NPC.c#L1517), [`NPC_BSDefault`](../../references/OpenJK/codemp/game/NPC_AI_Default.c#L720) → unassigned. request open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.pain

source — Classify the attacker · callback — Dispatch an eligible pain callback

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_CheckAttacker`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L69), [`NPC_GetPainChance`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L176), [`NPC_Pain`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L360) → [`jkxNPC::ActivatePainBehavior`](../../src/game/jkx/ai/NPC.cpp#L2203). source implemented, callback implemented. N14 Source selection, pain chance and speech are distinct.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_CheckAttacker`](../../references/OpenJK/code/game/NPC_reactions.cpp#L67), [`NPC_GetPainChance`](../../references/OpenJK/code/game/NPC_reactions.cpp#L174), [`NPC_Pain`](../../references/OpenJK/code/game/NPC_reactions.cpp#L408) → unassigned. source open, callback open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_CheckAttacker`](../../references/OpenJK/codemp/game/NPC_reactions.c#L62), [`NPC_GetPainChance`](../../references/OpenJK/codemp/game/NPC_reactions.c#L171), [`NPC_Pain`](../../references/OpenJK/codemp/game/NPC_reactions.c#L378) → unassigned. source open, callback open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.portable-target

track — Find and track a deployable sentry target

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`pas_find_enemies`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1073), [`pas_fire`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1027), [`place_portable_assault_sentry`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1481), [`pas_think`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L1237) → [`jkxPortableSentry::Track`](../../src/game/jkx/ai/PortableSentry.cpp#L207). track implemented. N26 Owner placement and target tracking are separate.
- [JK2MP](jkx-npc-source-inventory.md) · unresolved · [`pas_find_enemies`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_items.c#L522), [`pas_fire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_items.c#L486), [`pas_think`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_items.c#L677) → unassigned. track open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`pas_find_enemies`](../../references/OpenJK/code/game/g_turret.cpp#L1460), [`pas_fire`](../../references/OpenJK/code/game/g_turret.cpp#L1414), [`place_portable_assault_sentry`](../../references/OpenJK/code/game/g_turret.cpp#L1868), [`pas_think`](../../references/OpenJK/code/game/g_turret.cpp#L1624) → unassigned. track open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`pas_find_enemies`](../../references/OpenJK/codemp/game/g_items.c#L570), [`pas_fire`](../../references/OpenJK/codemp/game/g_items.c#L544), [`pas_think`](../../references/OpenJK/codemp/game/g_items.c#L731) → unassigned. track open. Review the retail caller and variant-specific rules before assigning credit.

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

#### npc.probe-hunt

rule — Pursue an unseen target

- [JK2SP](jkx-npc-source-inventory.md) · unresolved · [`ImperialProbe_Hunt`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L240) → [`jkxImperialProbe::Hunt`](../../src/game/jkx/ai/ImperialProbe.cpp#L179). rule open. N20. Route selection is separate from combat-height correction.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots use a separate decision loop.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`ImperialProbe_Hunt`](../../references/OpenJK/code/game/AI_ImperialProbe.cpp#L240) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`ImperialProbe_Hunt`](../../references/OpenJK/codemp/game/NPC_AI_ImperialProbe.c#L229) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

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

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_CheckSurrender`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1357), [`NPC_Surrender`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L1333) → [`jkxStormtrooper::CheckSurrender`](../../src/game/jkx/ai/Stormtrooper.cpp#L425). disarm implemented. N08 An unarmed officer may still retain the current enemy.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_CheckSurrender`](../../references/OpenJK/code/game/NPC_behavior.cpp#L1573), [`NPC_Surrender`](../../references/OpenJK/code/game/NPC_behavior.cpp#L1504) → unassigned. disarm open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_CheckSurrender`](../../references/OpenJK/codemp/game/NPC_behavior.c#L1363), [`NPC_Surrender`](../../references/OpenJK/codemp/game/NPC_behavior.c#L1339) → unassigned. disarm open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.transfer

transfer — Hand a squad maneuver to a different member

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`ST_TransferMoveGoal`](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp#L1584) → [`jkxNPC::TransferMoveGoal`](../../src/game/jkx/ai/Squad.cpp#L355). transfer implemented. N16 Reservation ownership follows the maneuver.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots do not use campaign NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`ST_TransferMoveGoal`](../../references/OpenJK/code/game/AI_Stormtrooper.cpp#L1704) → unassigned. transfer open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`ST_TransferMoveGoal`](../../references/OpenJK/codemp/game/NPC_AI_Stormtrooper.c#L1631) → unassigned. transfer open. Review the retail caller and variant-specific rules before assigning credit.

#### npc.voice

rule — Debounce squad speech independently of pain

- [JK2SP](jkx-npc-source-inventory.md) · unresolved · [`G_AddVoiceEvent`](../../references/OpenJK/codeJK2/game/NPC_sounds.cpp#L48) → [`jkxNPC::PlayCombatVoice`](../../src/game/jkx/ai/NPC.cpp#L1052). rule open. N14. Compare channel ownership and interruption deadlines.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bots use a separate decision loop.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`G_AddVoiceEvent`](../../references/OpenJK/code/game/NPC_sounds.cpp#L46) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`G_AddVoiceEvent`](../../references/OpenJK/codemp/game/NPC_sounds.c#L45) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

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

[Back to subsystems](#subsystems) · 30 registered

#### player.acceleration

rule — Accelerate along the requested direction

- [JK2SP](jkx-player-source-inventory.md) · unresolved · [`PM_Accelerate`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L351) → [`idPhysics_Player::Accelerate`](../../src/game/physics/Physics_Player.cpp#L114). rule open. Q4 supplies the physics operation. Compare campaign entry conditions and state changes separately.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_Accelerate`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L320) → [`idPhysics_Player::Accelerate`](../../src/game/physics/Physics_Player.cpp#L114). rule implemented. Q4 integrates acceleration.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_Accelerate`](../../references/OpenJK/code/game/bg_pmove.cpp#L732) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_Accelerate`](../../references/OpenJK/codemp/game/bg_pmove.c#L1102) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### player.air-move

integrate — Integrate airborne velocity after movement requests

- [JK2SP](jkx-player-source-inventory.md) · native · [`PM_AirMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1735) → [`idPhysics_Player::AirMove`](../../src/game/physics/Physics_Player.cpp#L750). integrate implemented. P02 uses Q4 contacts and command axes.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_AirMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1480) → [`idPhysics_Player::AirMove`](../../src/game/physics/Physics_Player.cpp#L750). integrate implemented. The native player physics integrates the command. No credit for separate Force eligibility.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_AirMove`](../../references/OpenJK/code/game/bg_pmove.cpp#L2867) → unassigned. integrate open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_AirMove`](../../references/OpenJK/codemp/game/bg_pmove.c#L3037) → unassigned. integrate open. Review the retail caller and variant-specific rules before assigning credit.

#### player.animation-loop

rule — Repeat the authored suffix of a looping animation

- [JK2SP](jkx-player-source-inventory.md) · native · [`G_ParseAnimationFile`](../../references/OpenJK/codeJK2/game/NPC_stats.cpp#L348), [`PM_SetAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2716) → [`idMD5Anim::ConvertTimeToFrame`](../../src/game/anim/Anim.cpp#L1246). rule implemented. PX02. Native animation equivalent. The lazy loader supplies sourceLoopFrames. Infinite cycles with a nonnegative loop count repeat the tail, with zero meaning the whole clip. Source frame counts and playback time in milliseconds are different quantities.
- [JK2MP](jkx-player-source-inventory.md) · unresolved · [`PM_SetAnim`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L960) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`G_ParseAnimationFile`](../../references/OpenJK/code/game/NPC_stats.cpp#L879), [`PM_SetAnim`](../../references/OpenJK/code/game/bg_panimate.cpp#L5055) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_SetAnim`](../../references/OpenJK/codemp/game/bg_panimate.c#L2992) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### player.command-scale

native — Normalize movement command magnitude

- [JK2SP](jkx-player-source-inventory.md) · unresolved · [`PM_CmdScale`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L382) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_CmdScale`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L370) → [`idPhysics_Player::CmdScale`](../../src/game/physics/Physics_Player.cpp#L66). native implemented. The JK2MP semantic review delegates this operation to Q4.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_CmdScale`](../../references/OpenJK/code/game/bg_pmove.cpp#L763) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_CmdScale`](../../references/OpenJK/codemp/game/bg_pmove.c#L1168) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.

#### player.commands

rule — Apply movement restrictions without consuming weapon input

- [JK2SP](jkx-player-source-inventory.md) · specialized · [`ClientThink_real`](../../references/OpenJK/codeJK2/game/g_active.cpp#L1983) → [`idPlayer::Think`](../../src/game/Player.cpp#L13972). rule implemented. P01. The player consumes usercmd each frame. JKX applies restrictions to moveInput while preserving usercmd for weapon and gesture decisions. Q4 owns physics integration.
- [JK2MP](jkx-player-source-inventory.md) · unresolved · [`ClientThink_real`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_active.c#L993) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`ClientThink_real`](../../references/OpenJK/code/game/g_active.cpp#L4755) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`ClientThink_real`](../../references/OpenJK/codemp/game/g_active.c#L1867) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### player.dead

rule — Apply dead-player movement

- [JK2SP](jkx-player-source-inventory.md) · unresolved · [`PM_DeadMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2043) → [`idPhysics_Player::DeadMove`](../../src/game/physics/Physics_Player.cpp#L902). rule open. Q4 supplies the physics operation. Compare campaign entry conditions and state changes separately.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_DeadMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1715) → [`idPhysics_Player::DeadMove`](../../src/game/physics/Physics_Player.cpp#L902). rule implemented. Native dead movement.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_DeadMove`](../../references/OpenJK/code/game/bg_pmove.cpp#L3338) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_DeadMove`](../../references/OpenJK/codemp/game/bg_pmove.c#L3462) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### player.duck

native — Check crouch and standing headroom

- [JK2SP](jkx-player-source-inventory.md) · unresolved · [`PM_CheckDuck`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3443) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_CheckDuck`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2387) → [`idPhysics_Player::CheckDuck`](../../src/game/physics/Physics_Player.cpp#L1250). native implemented. The JK2MP semantic review delegates this operation to Q4.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_CheckDuck`](../../references/OpenJK/code/game/bg_pmove.cpp#L5684) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_CheckDuck`](../../references/OpenJK/codemp/game/bg_pmove.c#L4410) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.

#### player.flight

rule — Integrate unrestricted flight

- [JK2SP](jkx-player-source-inventory.md) · unresolved · [`PM_FlyMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1655) → [`idPhysics_Player::FlyMove`](../../src/game/physics/Physics_Player.cpp#L719). rule open. Q4 supplies the physics operation. Compare campaign entry conditions and state changes separately.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_FlyMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1439) → [`idPhysics_Player::FlyMove`](../../src/game/physics/Physics_Player.cpp#L719). rule implemented. Q4 flight movement.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_FlyMove`](../../references/OpenJK/code/game/bg_pmove.cpp#L2768) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_FlyMove`](../../references/OpenJK/codemp/game/bg_pmove.c#L2990) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### player.force-jump

ascent — Extend held ascent at the selected rank · restrictions — Apply variant-specific eligibility and interruption rules

- [JK2SP](jkx-sp-parity.md#player-force-jump-and-elevated-landing) · specialized · [`PM_CheckJump`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L600), [`PM_ForceJumpAnimForJumpAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2810), [`PM_JumpForDir`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L543), [`PM_ForceJumpingUp`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L489), [`PM_CrashLand`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2514) → [`ExtendForceJump`](../../src/game/jkx/gamesys/ForceJump.inl#L79). ascent implemented, restrictions partial. Pit measured four rank heights. Audit the remaining interruption cases separately. [Fixture](../../tools/tests/force_jump_runtime.py) [ascent recorded · 20583a745](jkx-sp-parity.md#player-force-jump-and-elevated-landing)
- [JK2MP](jkx-jk2mp-crosswalk.md#gameplay-implications) · specialized · [`PM_CheckJump`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L630), [`PM_JumpForDir`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L479), [`PM_ForceJumpingUp`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L437), [`PM_CrashLand`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1896) → [`jkxMultiplayerPlayer::CheckGroundJump`](../../src/game/jkx/mp/Player.cpp#L768). ascent implemented, restrictions partial. Server and owner exercised ranks 1–3. Mode restrictions remain open. [Fixture](../../tools/tests/jkx_mp_prediction.py) [ascent recorded · 2553c3136](jkx-mp-parity.md#ranked-saber-flight-and-held-jump)
- [JK3SP](jkx-player-source-inventory.md#four-way-source-candidates) · unresolved · [`PM_CheckJump`](../../references/OpenJK/code/game/bg_pmove.cpp#L1062), [`PM_ForceJumpAnimForJumpAnim`](../../references/OpenJK/code/game/bg_pmove.cpp#L4467), [`PM_JumpForDir`](../../references/OpenJK/code/game/bg_pmove.cpp#L1007), [`PM_ForceJumpingUp`](../../references/OpenJK/code/game/bg_pmove.cpp#L953), [`PM_CrashLand`](../../references/OpenJK/code/game/bg_pmove.cpp#L3967) → unassigned. ascent open, restrictions open. Compare Academy acrobatics and jump gates.
- [JK3MP](jkx-player-source-inventory.md#four-way-source-candidates) · unresolved · [`PM_CheckJump`](../../references/OpenJK/codemp/game/bg_pmove.c#L1757), [`PM_JumpForDir`](../../references/OpenJK/codemp/game/bg_pmove.c#L1277), [`PM_ForceJumpingUp`](../../references/OpenJK/codemp/game/bg_pmove.c#L1235), [`PM_CrashLand`](../../references/OpenJK/codemp/game/bg_pmove.c#L3701) → unassigned. ascent open, restrictions open. Review prediction and vehicle restrictions.

#### player.friction

rule — Apply friction according to support and water state

- [JK2SP](jkx-player-source-inventory.md) · unresolved · [`PM_Friction`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L262) → [`idPhysics_Player::Friction`](../../src/game/physics/Physics_Player.cpp#L553). rule open. Q4 supplies the physics operation. Compare campaign entry conditions and state changes separately.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_Friction`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L249) → [`idPhysics_Player::Friction`](../../src/game/physics/Physics_Player.cpp#L553). rule implemented. Native surface and water friction.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_Friction`](../../references/OpenJK/code/game/bg_pmove.cpp#L565) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_Friction`](../../references/OpenJK/codemp/game/bg_pmove.c#L969) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### player.get-up

rule — Select a legal recovery from a knockdown

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`PM_InKnockDown`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3699), [`PM_InKnockDownOnGround`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3716), [`PM_CrouchGetup`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3754), [`PM_GettingUpFromKnockDown`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3785) → [`KnockdownRecovery`](../../src/game/jkx/weapon/SaberMoveData.h#L330). rule open. Compare crouched, grounded and rising poses with input restrictions during recovery.
- [JK2MP](jkx-network-source-inventory.md#knockdown-phases) · specialized · [`PM_InKnockDown`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L324), [`WP_ForcePowersUpdate`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L4310) → [`UpdateKnockdown`](../../src/game/jkx/jk2mp/ForcePowers.h#L122). rule implemented. After knockdown expires, upward input and rank above one take precedence over quick and ordinary recovery. At 100 and 150 ms, server and victim agreed on blocked input, recovery and a later strike. Ordinary recovery has native coverage only. [Fixture](../../tools/tests/jkx_mp_prediction.py) [rule recorded · 2553c3136](jkx-mp-parity.md#force-assisted-and-quick-recovery)
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_InKnockDown`](../../references/OpenJK/code/game/bg_pmove.cpp#L6014), [`PM_InKnockDownOnGround`](../../references/OpenJK/code/game/bg_pmove.cpp#L6089), [`PM_CrouchGetup`](../../references/OpenJK/code/game/bg_pmove.cpp#L6160), [`PM_GettingUpFromKnockDown`](../../references/OpenJK/code/game/bg_pmove.cpp#L6379) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_InKnockDown`](../../references/OpenJK/codemp/game/bg_panimate.c#L1235), [`WP_ForcePowersUpdate`](../../references/OpenJK/codemp/game/w_force.c#L4969) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### player.ground-ik

rule — Release joint adjustments when a special pose takes over

- [JK2SP](jkx-player-source-inventory.md) · unresolved · [`BG_G2SetBoneAngles`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L45) → [`idIK_Walk::Evaluate`](../../src/game/IK.cpp#L567). rule open. PX03. JKX enhancement. Native walk IK owns grounded leg adjustments. Clearing joint modifications must follow animation ownership changes. This is separate from view angles and collision bounds.
- [JK2MP](jkx-player-source-inventory.md) · unresolved · [`CG_G2SetBoneAngles`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_players.c#L2065) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`BG_G2SetBoneAngles`](../../references/OpenJK/code/game/bg_pangles.cpp#L370) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`CG_G2SetBoneAngles`](../../references/OpenJK/codemp/cgame/cg_players.c#L3411) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### player.look

rule — Choose an actor for automatic facing

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`G_ChooseLookEnemy`](../../references/OpenJK/codeJK2/game/g_active.cpp#L305) → [`UpdatePlayerLookEnemy`](../../src/game/jkx/weapon/WeaponSaber.cpp#L119). rule open. Compare look target selection independently of the rear strike trace.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`CG_G2PlayerAngles`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_players.c#L2220) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`G_ChooseLookEnemy`](../../references/OpenJK/code/game/g_active.cpp#L365) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`CG_G2PlayerAngles`](../../references/OpenJK/codemp/cgame/cg_players.c#L4238) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.

#### player.move-timers

native — Advance physics timers separately from weapon deadlines

- [JK2SP](jkx-player-source-inventory.md) · unresolved · [`PM_DropTimers`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L8459) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_DropTimers`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L3754) → [`idPhysics_Player::DropTimers`](../../src/game/physics/Physics_Player.cpp#L1623). native implemented. The JK2MP semantic review delegates this operation to Q4.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_DropTimers`](../../references/OpenJK/code/game/bg_pmove.cpp#L14320) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_DropTimers`](../../references/OpenJK/codemp/game/bg_pmove.c#L7769) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.

#### player.mover-push

rule — Avoid integrating platform displacement twice on wake

- [JK2SP](jkx-player-source-inventory.md) · unresolved · [`G_RunMover`](../../references/OpenJK/codeJK2/game/g_mover.cpp#L557) → [`idPhysics_Monster::SetPushed`](../../src/game/physics/Physics_Monster.cpp#L1050). rule open. PX04. A dormant monster skips physics evaluation. The translated hull must not integrate the same push again on wake. This Q4 safeguard is independent of route selection.
- [JK2MP](jkx-player-source-inventory.md) · N/A. This outcome concerns campaign actors or script state.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`G_RunMover`](../../references/OpenJK/code/game/g_mover.cpp#L565) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · N/A. This outcome concerns campaign actors or script state.

#### player.noclip

rule — Integrate movement without collision

- [JK2SP](jkx-player-source-inventory.md) · unresolved · [`PM_NoclipMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2068) → [`idPhysics_Player::NoclipMove`](../../src/game/physics/Physics_Player.cpp#L926). rule open. Q4 supplies the physics operation. Compare campaign entry conditions and state changes separately.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_NoclipMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1740) → [`idPhysics_Player::NoclipMove`](../../src/game/physics/Physics_Player.cpp#L926). rule implemented. Q4 noclip.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_NoclipMove`](../../references/OpenJK/code/game/bg_pmove.cpp#L3374) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_NoclipMove`](../../references/OpenJK/codemp/game/bg_pmove.c#L3487) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### player.roll

admit — Check pose and camera before rolling · clear — Test the hull and drop · enemy — Match the live opponent clearance exception

- [JK2SP](jkx-sp-parity.md#roll-admission-p04) · specialized · [`PM_TryRoll`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2370) → [`TryRoll`](../../src/game/jkx/gamesys/Roll.inl#L1). admit implemented, clear implemented, enemy open. P04 shares a 192-unit sweep and 256-unit drop check across running and landing. The enemy bypass is open.
- [JK2MP](jkx-player-source-inventory.md) · unresolved · [`PM_TryRoll`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1820) → unassigned. admit open, clear open, enemy open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_TryRoll`](../../references/OpenJK/code/game/bg_pmove.cpp#L3782) → unassigned. admit open, clear open, enemy open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_TryRoll`](../../references/OpenJK/codemp/game/bg_pmove.c#L3567) → unassigned. admit open, clear open, enemy open. Review the retail caller and variant-specific rules before assigning credit.

#### player.slide

rule — Clip velocity and report contacts during a slide

- [JK2SP](jkx-player-source-inventory.md) · unresolved · [`PM_SlideMove`](../../references/OpenJK/codeJK2/game/bg_slidemove.cpp#L47), [`PM_ClipVelocity`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L234), [`PM_AddTouchEnt`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L197) → [`idPhysics_Player::SlideMove`](../../src/game/physics/Physics_Player.cpp#L232). rule open. Q4 supplies the physics operation. Compare campaign entry conditions and state changes separately.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_SlideMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_slidemove.c#L25), [`PM_ClipVelocity`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L222), [`PM_AddTouchEnt`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L192) → [`idPhysics_Player::SlideMove`](../../src/game/physics/Physics_Player.cpp#L232). rule implemented. Native multi-plane contact integration. Slide solver clips velocity against native contact planes. Native collision contacts replace the pmove touch list.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_SlideMove`](../../references/OpenJK/code/game/bg_slidemove.cpp#L54), [`PM_ClipVelocity`](../../references/OpenJK/code/game/bg_pmove.cpp#L509), [`PM_AddTouchEnt`](../../references/OpenJK/code/game/bg_pmove.cpp#L472) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_SlideMove`](../../references/OpenJK/codemp/game/bg_slidemove.c#L650), [`PM_ClipVelocity`](../../references/OpenJK/codemp/game/bg_pmove.c#L925), [`PM_AddTouchEnt`](../../references/OpenJK/codemp/game/bg_pmove.c#L896) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### player.speed-modifiers

rule — Apply class, roll and active power modifiers in multiplayer

- [JK2SP](jkx-player-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`BG_AdjustClientSpeed`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L4025) → [`jkxMultiplayerPlayer::ForceSpeedScale`](../../src/game/jkx/mp/Player.cpp#L1514). rule partial. Speed multiplier implemented. Carry, roll and class modifiers require review. Walking dropped from 3.1 to 2.6 units per tick at expiry. Sustained running remains open. [Fixture](../../tools/tests/jkx_mp_prediction.py) [rule recorded · 2553c3136](jkx-mp-parity.md#natural-speed-expiry-and-flight-regeneration)
- [JK3SP](jkx-player-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`BG_AdjustClientSpeed`](../../references/OpenJK/codemp/game/bg_pmove.c#L8346) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### player.step

rule — Test the stepped path around a low obstruction

- [JK2SP](jkx-player-source-inventory.md) · unresolved · [`PM_StepSlideMove`](../../references/OpenJK/codeJK2/game/bg_slidemove.cpp#L280) → [`idPhysics_Player::SlideMove`](../../src/game/physics/Physics_Player.cpp#L232). rule open. Q4 supplies the physics operation. Compare campaign entry conditions and state changes separately.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_StepSlideMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_slidemove.c#L213) → [`idPhysics_Player::SlideMove`](../../src/game/physics/Physics_Player.cpp#L232). rule implemented. Q4 step and slide share a solver.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_StepSlideMove`](../../references/OpenJK/code/game/bg_slidemove.cpp#L338) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_StepSlideMove`](../../references/OpenJK/codemp/game/bg_slidemove.c#L877) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### player.stride

cycle — Advance the stride cycle · audio — Match footstep cadence in every movement state

- [JK2SP](jkx-player-source-inventory.md) · native · [`PM_Footsteps`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4862) → [`idPlayer::BobCycle`](../../src/game/Player.cpp#L10868). cycle implemented, audio open. P06 separates stride from leg clips and AI hearing. An alert does not establish audible timing.
- [JK2MP](jkx-player-source-inventory.md) · unresolved · [`PM_Footsteps`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2530) → unassigned. cycle open, audio open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_Footsteps`](../../references/OpenJK/code/game/bg_pmove.cpp#L7931) → unassigned. cycle open, audio open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_Footsteps`](../../references/OpenJK/codemp/game/bg_pmove.c#L5179) → unassigned. cycle open, audio open. Review the retail caller and variant-specific rules before assigning credit.

#### player.support

rule — Distinguish walkable support from lost ground

- [JK2SP](jkx-player-source-inventory.md) · unresolved · [`PM_GroundTrace`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3131), [`PM_GroundTraceMissed`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2860) → [`idPhysics_Player::CheckGround`](../../src/game/physics/Physics_Player.cpp#L1126). rule open. Q4 supplies the physics operation. Compare campaign entry conditions and state changes separately.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_GroundTrace`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2236), [`PM_GroundTraceMissed`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2168) → [`idPhysics_Player::CheckGround`](../../src/game/physics/Physics_Player.cpp#L1126). rule implemented. Native ground contact and walkability. Native support loss detection. Jump poses tracked separately.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_GroundTrace`](../../references/OpenJK/code/game/bg_pmove.cpp#L5135), [`PM_GroundTraceMissed`](../../references/OpenJK/code/game/bg_pmove.cpp#L4778) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_GroundTrace`](../../references/OpenJK/codemp/game/bg_pmove.c#L4109), [`PM_GroundTraceMissed`](../../references/OpenJK/codemp/game/bg_pmove.c#L4021) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### player.swim

rule — Sample immersion and integrate swimming

- [JK2SP](jkx-player-source-inventory.md) · unresolved · [`PM_WaterMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1477) → [`idPhysics_Player::WaterMove`](../../src/game/physics/Physics_Player.cpp#L649). rule open. Q4 supplies the physics operation. Compare campaign entry conditions and state changes separately.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_WaterMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1366), [`PM_SetWaterLevel`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2343) → [`idPhysics_Player::WaterMove`](../../src/game/physics/Physics_Player.cpp#L649). rule implemented. Q4 swimming. Native water sampling.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_WaterMove`](../../references/OpenJK/code/game/bg_pmove.cpp#L2552) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_WaterMove`](../../references/OpenJK/codemp/game/bg_pmove.c#L2821), [`PM_SetWaterLevel`](../../references/OpenJK/codemp/game/bg_pmove.c#L4253) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### player.touchdown

impact — Handle landing impact · pose — Recover the grounded animation

- [JK2SP](jkx-player-source-inventory.md) · native · [`PM_CrashLand`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2514), [`PM_GetLandingAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2293) → [`idPlayer::CrashLand`](../../src/game/Player.cpp#L10656). impact implemented, pose implemented. P05 splits fall damage and LandFromJump. Pit returned to a ground gait on all five shelves. [pose recorded · 20583a745](jkx-sp-parity.md#player-force-jump-and-elevated-landing)
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_CrashLand`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1896) → [`idPlayer::CrashLand`](../../src/game/Player.cpp#L10656). impact implemented, pose open. Q4 handles impact. MP roll and animation thresholds require comparison.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_CrashLand`](../../references/OpenJK/code/game/bg_pmove.cpp#L3967), [`PM_GetLandingAnim`](../../references/OpenJK/code/game/bg_pmove.cpp#L3588) → unassigned. impact open, pose open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_CrashLand`](../../references/OpenJK/codemp/game/bg_pmove.c#L3701) → unassigned. impact open, pose open. Review the retail caller and variant-specific rules before assigning credit.

#### player.unstick

rule — Recover from a solid start

- [JK2SP](jkx-player-source-inventory.md) · unresolved · [`PM_CorrectAllSolid`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L2766) → [`idPhysics_Player::CorrectAllSolid`](../../src/game/physics/Physics_Player.cpp#L1098). rule open. Q4 supplies the physics operation. Compare campaign entry conditions and state changes separately.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_CorrectAllSolid`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2124) → [`idPhysics_Player::CorrectAllSolid`](../../src/game/physics/Physics_Player.cpp#L1098). rule implemented. Native overlap recovery.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_CorrectAllSolid`](../../references/OpenJK/code/game/bg_pmove.cpp#L4378) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_CorrectAllSolid`](../../references/OpenJK/codemp/game/bg_pmove.c#L3977) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### player.view-input

native — Consume view input under native angle constraints

- [JK2SP](jkx-player-source-inventory.md) · unresolved · [`PM_UpdateViewAngles`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L400) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_UpdateViewAngles`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L3789), [`PM_SetPMViewAngle`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L513) → [`idPlayer::UpdateViewAngles`](../../src/game/Player.cpp#L11154). native implemented. The JK2MP semantic review delegates this operation to Q4.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_UpdateViewAngles`](../../references/OpenJK/code/game/bg_pangles.cpp#L1371) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_UpdateViewAngles`](../../references/OpenJK/codemp/game/bg_pmove.c#L7827), [`PM_SetPMViewAngle`](../../references/OpenJK/codemp/game/bg_pmove.c#L1311) → unassigned. native open. Review the retail caller and variant-specific rules before assigning credit.

#### player.walk-move

integrate — Integrate ground movement and step across obstacles

- [JK2SP](jkx-player-source-inventory.md) · native · [`PM_WalkMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1854) → [`idPhysics_Player::WalkMove`](../../src/game/physics/Physics_Player.cpp#L796). integrate implemented. P02 uses Q4 contacts and command axes.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_WalkMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1555) → [`idPhysics_Player::WalkMove`](../../src/game/physics/Physics_Player.cpp#L796). integrate implemented. The native player physics integrates the command. No credit for separate Force eligibility.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_WalkMove`](../../references/OpenJK/code/game/bg_pmove.cpp#L3058) → unassigned. integrate open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_WalkMove`](../../references/OpenJK/codemp/game/bg_pmove.c#L3274) → unassigned. integrate open. Review the retail caller and variant-specific rules before assigning credit.

#### player.wall-facing

rule — Adjust yaw while running along a wall

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`PM_AdjustAngleForWallRun`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L111) → [`UpdateAcrobatics`](../../src/game/jkx/gamesys/ForceJump.inl#L141). rule open. Compare trace clearance and yaw steering independently of the jump decision.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PM_AdjustAngleForWallRun`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L528) → [`jkxMultiplayerPlayer::AdjustAngleForWallRun`](../../src/game/jkx/mp/Player.cpp#L805). rule partial. Side probes and facing implemented. Both wall runs exercised, angle edge cases open.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_AdjustAngleForWallRun`](../../references/OpenJK/code/game/bg_pangles.cpp#L468) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_AdjustAngleForWallRun`](../../references/OpenJK/codemp/game/bg_pmove.c#L1325) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### player.wall-slowfall

gate — Require more than 500 ms left on either wall run

- [JK2SP](jkx-player-source-inventory.md) · N/A. The dedicated MP slow-fall gate is outside campaign movement.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PM_DoSlowFall`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L162) → [`jkxMultiplayerPlayer::DoSlowFall`](../../src/game/jkx/mp/Player.cpp#L696). gate implemented. Exactly 500 ms is outside the qualifying interval.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_CheckJump`](../../references/OpenJK/code/game/bg_pmove.cpp#L1062) → unassigned. gate open. Academy campaign movement sets PMF_SLOW_MO_FALL during acrobatics. Check whether wall runs use the same remaining-time gate as MP.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_DoSlowFall`](../../references/OpenJK/codemp/game/bg_pmove.c#L336) → unassigned. gate open. Review the retail caller and variant-specific rules before assigning credit.

#### player.water-exit

rule — Check clearance and integrate a water exit

- [JK2SP](jkx-player-source-inventory.md) · unresolved · [`PM_CheckWaterJump`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1395), [`PM_WaterJumpMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L1456) → [`idPhysics_Player::CheckWaterJump`](../../src/game/physics/Physics_Player.cpp#L1525). rule open. Q4 supplies the physics operation. Compare campaign entry conditions and state changes separately.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`PM_CheckWaterJump`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1295), [`PM_WaterJumpMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L1347) → [`idPhysics_Player::CheckWaterJump`](../../src/game/physics/Physics_Player.cpp#L1525). rule implemented. Native clearance and water exit test. Native water exit integration.
- [JK3SP](jkx-player-source-inventory.md) · unresolved · [`PM_CheckWaterJump`](../../references/OpenJK/code/game/bg_pmove.cpp#L2470), [`PM_WaterJumpMove`](../../references/OpenJK/code/game/bg_pmove.cpp#L2531) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-player-source-inventory.md) · unresolved · [`PM_CheckWaterJump`](../../references/OpenJK/codemp/game/bg_pmove.c#L2750), [`PM_WaterJumpMove`](../../references/OpenJK/codemp/game/bg_pmove.c#L2802) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

### Presentation evidence

[Back to subsystems](#subsystems) · 26 registered

#### presentation.active-powers

rule — Display powers currently active on the viewed player

- [JK2SP](jkx-presentation-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`CG_DrawActivePowers`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2871) → [`jkxClassicMatchHud::DrawPlayer`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L87). rule partial. Available player and held item state only. Retail timing unverified.
- [JK3SP](jkx-presentation-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawActivePowers`](../../references/OpenJK/codemp/cgame/cg_draw.c#L5715) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### presentation.credits

rule — Draw the campaign credits

- [JK2SP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawInformation`](../../references/OpenJK/codeJK2/cgame/cg_info.cpp#L385), [`CG_Credits_Draw`](../../references/OpenJK/codeJK2/cgame/cg_credits.cpp#L486) → unassigned. rule open. CX07. Loading and credits sit outside in-game Classic HUD ownership. No Outcast credits parity established.
- [JK2MP](jkx-presentation-source-inventory.md) · N/A. This outcome concerns campaign actors or script state.
- [JK3SP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawInformation`](../../references/OpenJK/code/cgame/cg_info.cpp#L795), [`CG_Credits_Draw`](../../references/OpenJK/code/cgame/cg_credits.cpp#L504) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-presentation-source-inventory.md) · N/A. This outcome concerns campaign actors or script state.

#### presentation.datapad

pages — Browse mission, weapons and Force pages · fourth — Show the title-specific fourth page

- [JK2SP](jkx-presentation-source-inventory.md) · specialized · [`CG_DrawDataPadHUD`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L824), [`CG_DrawDataPadWeaponSelect`](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L1453), [`CG_DrawDataPadForceSelect`](../../references/OpenJK/codeJK2/cgame/cg_main.cpp#L3634) → [`jkxDatapad::HandleDatapadInput`](../../src/game/jkx/sp/hud/Datapad.cpp#L167). pages implemented, fourth implemented. C03 includes the Outcast Inventory page and edge-triggered input.
- [JK2MP](jkx-presentation-source-inventory.md) · N/A. The campaign datapad is absent from the MP match interface.
- [JK3SP](jkx-sp-parity.md#academy-classic-datapad) · specialized · [`CG_DrawDataPadHUD`](../../references/OpenJK/code/cgame/cg_draw.cpp#L1966), [`CG_DrawDataPadWeaponSelect`](../../references/OpenJK/code/cgame/cg_weapons.cpp#L1442), [`CG_DrawDataPadForceSelect`](../../references/OpenJK/code/cgame/cg_main.cpp#L4167) → [`jkxDatapad::HandleDatapadInput`](../../src/game/jkx/sp/hud/Datapad.cpp#L167). pages implemented, fourth blocked. Yavin captures cover three pages. Moves awaits dual-saber and staff demonstrations. [pages recorded · 20583a745](jkx-sp-parity.md#academy-classic-datapad)
- [JK3MP](jkx-presentation-source-inventory.md) · N/A. The campaign datapad is absent from the MP match interface.

#### presentation.dials

gauges — Draw graphical health and Force meters · timing — Match warning and animation timing

- [JK2SP](jkx-presentation-source-inventory.md) · specialized · [`CG_DrawStats`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1209), [`CG_DrawActiveFrame`](../../references/OpenJK/codeJK2/cgame/cg_view.cpp#L1819), [`CG_DrawHUD`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L748), [`CG_DrawAmmo`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L344) → [`jkxClassicHud::DrawHUDJK2`](../../src/game/jkx/hud/ClassicHudJK2.cpp#L187). gauges implemented, timing open. C01 samples gameplay values for the Classic dials. [gauges recorded · 20583a745](jkx-sp-parity.md#classic-hud-qualification-on-12-december-2026)
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`CG_DrawStats`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L1563), [`CG_DrawActiveFrame`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_view.c#L1492), [`CG_DrawHUD`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L1055), [`CG_DrawAmmo`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L878), [`CG_DrawHUDLeftFrame1`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L541), [`CG_DrawHUDLeftFrame2`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L553), [`CG_DrawHUDRightFrame1`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L855), [`CG_DrawHUDRightFrame2`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L867), [`CG_DrawForcePower`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L1010) → [`jkxClassicHud::DrawHUDJK2`](../../src/game/jkx/hud/ClassicHudJK2.cpp#L187). gauges implemented, timing open. The FFA test compared 44 health and 17 Force samples. [gauges recorded · 2553c3136](jkx-mp-parity.md#loopback-evidence-december-13-2026)
- [JK3SP](jkx-sp-parity.md#academy-graphical-hud) · specialized · [`CG_DrawStats`](../../references/OpenJK/code/cgame/cg_draw.cpp#L2348), [`CG_DrawActiveFrame`](../../references/OpenJK/code/cgame/cg_view.cpp#L1991), [`CG_DrawHUD`](../../references/OpenJK/code/cgame/cg_draw.cpp#L1825), [`CG_DrawAmmo`](../../references/OpenJK/code/cgame/cg_draw.cpp#L319) → [`jkxClassicHud::DrawHUDJK3`](../../src/game/jkx/hud/ClassicHudJK3.cpp#L235). gauges implemented, timing open. Academy uses signed rectangles and four ticks per gauge. [gauges recorded · 20583a745](jkx-sp-parity.md#academy-graphical-hud)
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawStats`](../../references/OpenJK/codemp/cgame/cg_draw.c#L2781), [`CG_DrawActiveFrame`](../../references/OpenJK/codemp/cgame/cg_view.c#L2417), [`CG_DrawHUD`](../../references/OpenJK/codemp/cgame/cg_draw.c#L1323), [`CG_DrawAmmo`](../../references/OpenJK/codemp/cgame/cg_draw.c#L875), [`CG_DrawForcePower`](../../references/OpenJK/codemp/cgame/cg_draw.c#L1027) → unassigned. gauges open, timing open. Review the retail caller and variant-specific rules before assigning credit.

#### presentation.disconnect

rule — Signal interrupted command delivery

- [JK2SP](jkx-presentation-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`CG_DrawDisconnect`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2302) → [`jkxClassicMatchHud::DrawMatch`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L152). rule partial. Native match publications. Partial layout and lifecycle coverage.
- [JK3SP](jkx-presentation-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawDisconnect`](../../references/OpenJK/codemp/cgame/cg_draw.c#L4245) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### presentation.effect-player

rule — Start a converted effect on the client

- [JK2SP](jkx-presentation-source-inventory.md) · native · [`CFxScheduler::RegisterEffect`](../../references/OpenJK/codeJK2/cgame/FxScheduler.cpp#L172), [`CPrimitiveTemplate::ParseFloat`](../../references/OpenJK/codeJK2/cgame/FxTemplate.cpp#L192), [`CParticle::Update`](../../references/OpenJK/codeJK2/cgame/FxPrimitives.cpp#L157), [`FX_AddPrimitive`](../../references/OpenJK/codeJK2/cgame/FxUtil.cpp#L370) → [`rvEffect::Play`](../../src/game/Effect.cpp#L156). rule implemented. CX05. Native effect dispatch. A Q4 effect declaration and active client instance replace the retail scheduler for converted effects. Missing primitive definitions cannot be recovered by dispatch.
- [JK2MP](jkx-presentation-source-inventory.md) · unresolved · [`trap_FX_PlayEffectID`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_syscalls.c#L525) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3SP](jkx-presentation-source-inventory.md) · unresolved · [`CFxScheduler::RegisterEffect`](../../references/OpenJK/code/cgame/FxScheduler.cpp#L418), [`CPrimitiveTemplate::ParseFloat`](../../references/OpenJK/code/cgame/FxTemplate.cpp#L196), [`CParticle::Update`](../../references/OpenJK/code/cgame/FxPrimitives.cpp#L161), [`FX_AddPrimitive`](../../references/OpenJK/code/cgame/FxUtil.cpp#L387) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`trap_FX_PlayEffectID`](../../references/OpenJK/codemp/cgame/cg_syscalls.c#L449) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### presentation.effect-sound

rule — Select effect audio channels and stop their loops

- [JK2SP](jkx-presentation-source-inventory.md) · unresolved · [`SFxHelper::PlaySound`](../../references/OpenJK/codeJK2/cgame/FxSystem.cpp#L105) → [`idSound::Event_Trigger`](../../src/game/Sound.cpp#L142). rule open. CX06. Adjacent native service. A triggered world speaker is not equivalent to every effect sound. Channel choice and loop teardown need per-effect review.
- [JK2MP](jkx-presentation-source-inventory.md) · unresolved · [`trap_S_StartSound`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_syscalls.c#L162) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3SP](jkx-presentation-source-inventory.md) · unresolved · [`SFxHelper::PlaySound`](../../references/OpenJK/code/cgame/FxSystem.cpp#L107) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`trap_S_StartSound`](../../references/OpenJK/codemp/cgame/cg_syscalls.c#L156) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### presentation.flags

rule — Draw flag possession in team modes

- [JK2SP](jkx-presentation-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`CG_DrawFlagStatus`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3715) → [`jkxClassicMatchHud::DrawMatch`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L152). rule partial. Native match publications. Partial layout and lifecycle coverage.
- [JK3SP](jkx-presentation-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawFlagStatus`](../../references/OpenJK/codemp/cgame/cg_draw.c#L6931) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### presentation.flight-sound

rule — Select travelling spin or return hum and update its position

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`CG_General`](../../references/OpenJK/codeJK2/cgame/cg_ents.cpp#L354) → [`UpdateFlightSound`](../../src/game/jkx/weapon/SaberBlade.h#L244). rule implemented. Both throw paths update the emitter by position, rank and return state. Later mixer traces supersede the earlier gap. Player and Desann outbound and returning saves recovered one playing voice at the sampled checkpoints. Sample phase was outside the check. [Fixture](../../tools/tests/saber_contact_runtime.py) [rule recorded · 20583a745](jkx-sp-parity.md#held-saber-hum)
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`CG_General`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_ents.c#L488) → unassigned. rule open. Check the moving hilt sound owner and return-state selection in this variant.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`CG_General`](../../references/OpenJK/code/cgame/cg_ents.cpp#L315) → unassigned. rule open. Check the moving hilt sound owner and return-state selection in this variant.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`CG_General`](../../references/OpenJK/codemp/cgame/cg_ents.c#L862) → unassigned. rule open. Check the moving hilt sound owner and return-state selection in this variant.

#### presentation.fragments

rule — Update transient debris after impact

- [JK2SP](jkx-presentation-source-inventory.md) · native · [`CG_AddFragment`](../../references/OpenJK/codeJK2/cgame/cg_localents.cpp#L195), [`CG_Chunks`](../../references/OpenJK/codeJK2/cgame/cg_effects.cpp#L402) → [`idAF::StartFromCurrentPose`](../../src/game/AF.cpp#L1118). rule partial. CX04. Partial, for actor remains only. Ragdoll state and detachable surfaces use live native pose data. Debris lifetime is separate from death.
- [JK2MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_AddFragment`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_localents.c#L227) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3SP](jkx-presentation-source-inventory.md) · unresolved · [`CG_AddFragment`](../../references/OpenJK/code/cgame/cg_localents.cpp#L198), [`CG_Chunks`](../../references/OpenJK/code/cgame/cg_effects.cpp#L401) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_AddFragment`](../../references/OpenJK/codemp/cgame/cg_localents.c#L249), [`CG_Chunks`](../../references/OpenJK/codemp/cgame/cg_effects.c#L801) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### presentation.goggles

ownership — Check goggles ownership · empty — Stop illumination at battery depletion

- [JK2SP](jkx-presentation-source-inventory.md) · specialized · [`CG_ToggleLAGoggles`](../../references/OpenJK/codeJK2/cgame/cg_consolecmds.cpp#L145), [`CG_DrawBatteryCharge`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L715) → [`idPlayerView::UpdateGogglesBattery`](../../src/game/jkx/gamesys/LightAmpGoggles.inl#L2). ownership implemented, empty implemented. C04 Battery units and drain timestamps have separate meanings.
- [JK2MP](jkx-presentation-source-inventory.md) · N/A. The campaign item interface is separate from MP holdable commands.
- [JK3SP](jkx-presentation-source-inventory.md) · unresolved · [`CG_ToggleLAGoggles`](../../references/OpenJK/code/cgame/cg_consolecmds.cpp#L157), [`CG_DrawBatteryCharge`](../../references/OpenJK/code/cgame/cg_draw.cpp#L1624) → unassigned. ownership open, empty open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-presentation-source-inventory.md) · N/A. The scoped campaign interaction is outside the Academy multiplayer match interface.

#### presentation.hit-feedback

rule — Compare damage direction and view response

- [JK2SP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DamageFeedback`](../../references/OpenJK/codeJK2/cgame/cg_playerstate.cpp#L117) → [`idPlayerView::AddShieldHit`](../../src/game/jkx/gamesys/ShieldImpact.inl#L3). rule open. CX02. Additional JKX feedback. Contact is in world space at hit time, then stored relative to a posed joint. It supplements view damage feedback and does not replace the retail directional decision.
- [JK2MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DamageFeedback`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_playerstate.c#L83) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3SP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DamageFeedback`](../../references/OpenJK/code/cgame/cg_playerstate.cpp#L120) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DamageFeedback`](../../references/OpenJK/codemp/cgame/cg_playerstate.c#L106) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### presentation.impact

decal — Place a decal along the impact normal

- [JK2SP](jkx-presentation-source-inventory.md) · native · [`CG_ImpactMark`](../../references/OpenJK/codeJK2/cgame/cg_marks.cpp#L131), [`CG_EntityEvent`](../../references/OpenJK/codeJK2/cgame/cg_event.cpp#L258), [`CG_MissileHitWall`](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L2749), [`CG_MissileHitPlayer`](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L2861), [`FX_BlasterWeaponHitWall`](../../references/OpenJK/codeJK2/cgame/FX_Blaster.cpp#L86), [`FX_BryarAltHitWall`](../../references/OpenJK/codeJK2/cgame/FX_BryarPistol.cpp#L146), [`FX_BowcasterHitWall`](../../references/OpenJK/codeJK2/cgame/FX_Bowcaster.cpp#L71), [`FX_RepeaterHitWall`](../../references/OpenJK/codeJK2/cgame/FX_HeavyRepeater.cpp#L52) → [`ProjectWeaponMark`](../../src/game/jkx/weapon/WeaponFire.cpp#L500). decal implemented. C05 Surface eligibility precedes native decal lifetime.
- [JK2MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_ImpactMark`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_marks.c#L110), [`CG_EntityEvent`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_event.c#L973), [`CG_MissileHitWall`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L1741), [`CG_MissileHitPlayer`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L1833), [`FX_BlasterWeaponHitWall`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_blaster.c#L45), [`FX_BryarAltHitWall`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_bryarpistol.c#L90), [`FX_BowcasterHitWall`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_bowcaster.c#L29), [`FX_RepeaterHitWall`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_heavyrepeater.c#L29) → unassigned. decal open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-presentation-source-inventory.md) · unresolved · [`CG_ImpactMark`](../../references/OpenJK/code/cgame/cg_marks.cpp#L133), [`CG_EntityEvent`](../../references/OpenJK/code/cgame/cg_event.cpp#L265), [`CG_MissileHitWall`](../../references/OpenJK/code/cgame/cg_weapons.cpp#L2917), [`CG_MissileHitPlayer`](../../references/OpenJK/code/cgame/cg_weapons.cpp#L3043), [`FX_BlasterWeaponHitWall`](../../references/OpenJK/code/cgame/FX_Blaster.cpp#L96), [`FX_BryarAltHitWall`](../../references/OpenJK/code/cgame/FX_BryarPistol.cpp#L148), [`FX_BowcasterHitWall`](../../references/OpenJK/code/cgame/FX_Bowcaster.cpp#L72), [`FX_RepeaterHitWall`](../../references/OpenJK/code/cgame/FX_HeavyRepeater.cpp#L54) → unassigned. decal open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_ImpactMark`](../../references/OpenJK/codemp/cgame/cg_marks.c#L131), [`CG_EntityEvent`](../../references/OpenJK/codemp/cgame/cg_event.c#L1297), [`CG_MissileHitWall`](../../references/OpenJK/codemp/cgame/cg_weapons.c#L1980), [`CG_MissileHitPlayer`](../../references/OpenJK/codemp/cgame/cg_weapons.c#L2088), [`FX_BlasterWeaponHitWall`](../../references/OpenJK/codemp/cgame/fx_blaster.c#L67), [`FX_BryarAltHitWall`](../../references/OpenJK/codemp/cgame/fx_bryarpistol.c#L113), [`FX_BowcasterHitWall`](../../references/OpenJK/codemp/cgame/fx_bowcaster.c#L51), [`FX_RepeaterHitWall`](../../references/OpenJK/codemp/cgame/fx_heavyrepeater.c#L51) → unassigned. decal open. Review the retail caller and variant-specific rules before assigning credit.

#### presentation.inventory

rule — Show selection of a multiplayer holdable

- [JK2SP](jkx-presentation-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`CG_DrawInvenSelect`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L1370) → [`jkxClassicMatchHud::DrawPlayer`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L87). rule partial. Available player and held item state only. Retail timing unverified.
- [JK3SP](jkx-presentation-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawInvenSelect`](../../references/OpenJK/codemp/cgame/cg_draw.c#L1680) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### presentation.lagometer

stats — Show native connection statistics · graph — Draw the retail sample history

- [JK2SP](jkx-presentation-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`CG_DrawLagometer`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2354) → [`jkxClassicMatchHud::DrawMatch`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L152). stats implemented, graph missing. Native text ping and loss are available. The historical graph is missing.
- [JK3SP](jkx-presentation-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawLagometer`](../../references/OpenJK/codemp/cgame/cg_draw.c#L4297) → unassigned. stats open, graph open. Review the retail caller and variant-specific rules before assigning credit.

#### presentation.light-styles

rule — Evaluate animated world light styles independently of charge lights

- [JK2SP](jkx-presentation-source-inventory.md) · unresolved · [`CG_AddTempLight`](../../references/OpenJK/codeJK2/cgame/cg_effects.cpp#L122), [`CG_RunLightStyles`](../../references/OpenJK/codeJK2/cgame/cg_lights.cpp#L57) → [`G_UpdateClassicLights`](../../src/game/ClassicLights.cpp#L788). rule open. CX03. Distinct ownership. A held charge updates an actor light. Classic flashes and map light reloads do not implement arbitrary light-style sequences. Lighting unchanged in this pass.
- [JK2MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_RunLightStyles`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_light.c#L33) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3SP](jkx-presentation-source-inventory.md) · unresolved · [`CG_AddTempLight`](../../references/OpenJK/code/cgame/cg_effects.cpp#L121), [`CG_RunLightStyles`](../../references/OpenJK/code/cgame/cg_lights.cpp#L57) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_RunLightStyles`](../../references/OpenJK/codemp/cgame/cg_light.c#L55) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### presentation.loading

screen — Reproduce the retail loading presentation

- [JK2SP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawInformation`](../../references/OpenJK/codeJK2/cgame/cg_info.cpp#L385) → unassigned. screen open. CX07 covers only the gameplay HUD boundary. Loading presentation remains unresolved.
- [JK2MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawInformation`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_info.c#L101) → unassigned. screen open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawInformation`](../../references/OpenJK/code/cgame/cg_info.cpp#L795) → unassigned. screen open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawInformation`](../../references/OpenJK/codemp/cgame/cg_info.c#L131) → unassigned. screen open. Review the retail caller and variant-specific rules before assigning credit.

#### presentation.low-ammo

rule — Warn the viewed player about ammunition depletion

- [JK2SP](jkx-presentation-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`CG_DrawAmmoWarning`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3554) → [`jkxClassicMatchHud::DrawPlayer`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L87). rule partial. Available player and held item state only. Retail timing unverified.
- [JK3SP](jkx-presentation-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawAmmoWarning`](../../references/OpenJK/codemp/cgame/cg_draw.c#L6750) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### presentation.match-board

rows — Draw local scores and spectator rows · awards — Show retail tournament awards

- [JK2SP](jkx-presentation-source-inventory.md) · N/A. This check concerns multiplayer session rules only.
- [JK2MP](jkx-presentation-source-inventory.md) · native · [`CG_DrawScoreboard`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3415), [`CG_DrawIntermission`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3488) → [`jkxClassicMatchHud::DrawScoreboard`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L270). rows implemented, awards missing. FFA showed tied standings and local highlighting. Late Duel join produced a spectator row. [rows recorded · 2553c3136](jkx-mp-parity.md#loopback-evidence-december-13-2026)
- [JK3SP](jkx-presentation-source-inventory.md) · N/A. This check concerns multiplayer session rules only.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawScoreboard`](../../references/OpenJK/codemp/cgame/cg_draw.c#L6653), [`CG_DrawIntermission`](../../references/OpenJK/codemp/cgame/cg_draw.c#L6662) → unassigned. rows open, awards open. Review the retail caller and variant-specific rules before assigning credit.

#### presentation.match-summary

rule — Show standings and elapsed match time

- [JK2SP](jkx-presentation-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`CG_DrawMiniScoreboard`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L1639), [`CG_DrawTimer`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L1875), [`CG_DrawUpperRight`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2135) → [`jkxClassicMatchHud::DrawMatch`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L152). rule partial. Native match publications. Partial layout and lifecycle coverage. The FFA capture showed the clock and tied standings. [Fixture](../../tools/tests/jkx_mp_prediction.py) [rule recorded · 2553c3136](jkx-mp-parity.md#loopback-evidence-december-13-2026)
- [JK3SP](jkx-presentation-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawMiniScoreboard`](../../references/OpenJK/codemp/cgame/cg_draw.c#L2895), [`CG_DrawTimer`](../../references/OpenJK/codemp/cgame/cg_draw.c#L3805), [`CG_DrawUpperRight`](../../references/OpenJK/codemp/cgame/cg_draw.c#L4073) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### presentation.picture

draw — Draw a material in the supplied screen rectangle

- [JK2SP](jkx-presentation-source-inventory.md) · native · [`CG_DrawPic`](../../references/OpenJK/codeJK2/cgame/cg_drawtools.cpp#L64), [`CG_DrawStringExt`](../../references/OpenJK/codeJK2/cgame/cg_drawtools.cpp#L168) → [`jkxClassicHud::ClassicPic`](../../src/game/jkx/hud/ClassicHud.cpp#L14). draw implemented. CX01 This compares primitive drawing only. Font metrics need separate review.
- [JK2MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawPic`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_drawtools.c#L133), [`CG_DrawStringExt`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_drawtools.c#L211) → unassigned. draw open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawPic`](../../references/OpenJK/code/cgame/cg_drawtools.cpp#L100), [`CG_DrawStringExt`](../../references/OpenJK/code/cgame/cg_drawtools.cpp#L204) → unassigned. draw open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawPic`](../../references/OpenJK/codemp/cgame/cg_drawtools.c#L143), [`CG_DrawStringExt`](../../references/OpenJK/codemp/cgame/cg_drawtools.c#L221) → unassigned. draw open. Review the retail caller and variant-specific rules before assigning credit.

#### presentation.reticle

project — Project a world-space trace to the screen · color — Classify the target independently of projection

- [JK2SP](jkx-presentation-source-inventory.md) · specialized · [`CG_ScanForCrosshairEntity`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1684), [`CG_DrawCrosshair`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1318) → [`idPlayer::DrawReticle`](../../src/game/jkx/gamesys/Crosshair.inl#L43). project implemented, color implemented. C02 The drawing path uses separate projection and color decisions.
- [JK2MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_ScanForCrosshairEntity`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3042), [`CG_DrawCrosshair`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2567) → unassigned. project open, color open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-presentation-source-inventory.md) · unresolved · [`CG_ScanForCrosshairEntity`](../../references/OpenJK/code/cgame/cg_draw.cpp#L2924), [`CG_DrawCrosshair`](../../references/OpenJK/code/cgame/cg_draw.cpp#L2544) → unassigned. project open, color open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_ScanForCrosshairEntity`](../../references/OpenJK/codemp/cgame/cg_draw.c#L6080), [`CG_DrawCrosshair`](../../references/OpenJK/codemp/cgame/cg_draw.c#L4906) → unassigned. project open, color open. Review the retail caller and variant-specific rules before assigning credit.

#### presentation.rocket-lock

rule — Show the rocket acquisition sequence

- [JK2SP](jkx-presentation-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`CG_DrawRocketLocking`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L2917) → [`jkxClassicMatchHud::DrawPlayer`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L87). rule partial. Available player and held item state only. Retail timing unverified.
- [JK3SP](jkx-presentation-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawRocketLocking`](../../references/OpenJK/codemp/cgame/cg_draw.c#L5763) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### presentation.spectate

rule — Distinguish free camera from following a player

- [JK2SP](jkx-presentation-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`CG_DrawSpectator`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3266), [`CG_DrawFollow`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3503) → [`jkxClassicMatchHud::DrawMatch`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L152). rule partial. Native match publications. Partial layout and lifecycle coverage. The late Duel join established a scoreboard row only. Followed resources remain open. [Fixture](../../tools/tests/jkx_mp_prediction.py)
- [JK3SP](jkx-presentation-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawSpectator`](../../references/OpenJK/codemp/cgame/cg_draw.c#L6431), [`CG_DrawFollow`](../../references/OpenJK/codemp/cgame/cg_draw.c#L6677) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### presentation.vote

rule — Draw active votes and remaining time

- [JK2SP](jkx-presentation-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`CG_DrawVote`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3312) → [`jkxClassicMatchHud::DrawMatch`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L152). rule partial. Native match publications. Partial layout and lifecycle coverage.
- [JK3SP](jkx-presentation-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawVote`](../../references/OpenJK/codemp/cgame/cg_draw.c#L6513) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### presentation.warmup

rule — Show warmup and the countdown into play

- [JK2SP](jkx-presentation-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`CG_DrawWarmup`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L3589) → [`jkxClassicMatchHud::DrawMatch`](../../src/game/jkx/jk2mp/hud/ClassicHud.cpp#L152). rule partial. Native match publications. Partial layout and lifecycle coverage.
- [JK3SP](jkx-presentation-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawWarmup`](../../references/OpenJK/codemp/cgame/cg_draw.c#L6785) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

### Saber evidence

[Back to subsystems](#subsystems) · 58 registered

#### saber.accumulate

victim — Combine samples per victim in one damage pass

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`WP_SaberDamageAdd`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L957) → [`AddSaberDamage`](../../src/game/jkx/weapon/SaberMoveController.cpp#L616). victim implemented. M028 Keep the first valid hit location distinct from the critical location. [victim recorded · 20583a745](jkx-sp-parity.md#galak-mech-shield-and-saber-contact)
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`CheckSaberDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1011) → unassigned. victim open. MP calls G_Damage on contact. Compare repeated samples and per-target limits with campaign accumulation.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberDamageAdd`](../../references/OpenJK/code/game/wp_saber.cpp#L1713) → unassigned. victim open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberDamageAdd`](../../references/OpenJK/codemp/game/w_saber.c#L3507) → unassigned. victim open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.attack-window

rule — Determine when a moving blade counts as an attack in multiplayer

- [JK2SP](jkx-saber-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`SaberAttacking`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L488) → [`SaberTraceDamage`](../../src/game/jkx/jk2mp/SaberContact.h#L38). rule partial. Swing and idle damage windows exist. Exact attack classification open. The 100 ms run delivered thirteen idle hits at five damage each, 208 ms apart. This does not qualify every attack. [Fixture](../../tools/tests/jkx_mp_prediction.py) [rule recorded · 2553c3136](jkx-mp-parity.md#frame-by-frame-held-contact)
- [JK3SP](jkx-saber-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`SaberAttacking`](../../references/OpenJK/codemp/game/w_saber.c#L1050) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### saber.blade

rule — Construct the visible blade from the animated hilt

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`CG_DoSaber`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4190), [`CG_AddSaberBlade`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4405) → [`jkxSaberPresentation::Present`](../../src/game/jkx/weapon/SaberPresentation.cpp#L30). rule open. Compare extension, shortening and active blade visibility against the rendered pose.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`CG_DoSaber`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_players.c#L3260), [`CG_AddSaberBlade`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_players.c#L3483) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`CG_DoSaber`](../../references/OpenJK/code/cgame/cg_players.cpp#L5746), [`CG_AddSaberBlade`](../../references/OpenJK/code/cgame/cg_players.cpp#L6739) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`CG_DoSaber`](../../references/OpenJK/codemp/cgame/cg_players.c#L5359), [`CG_AddSaberBlade`](../../references/OpenJK/codemp/cgame/cg_players.c#L6031) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### saber.blade-history

history — Reset previous blade endpoints at discontinuities

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`WP_SaberUpdateOldBladeData`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L535), [`WP_SaberUpdate`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5140) → [`jkxSaberMoveController::ClearBladeHistory`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1462). history implemented. M024 The old endpoints belong to the wielder, separate from the guard volume.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberPositionUpdate`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L2042) → unassigned. history open. Check pose discontinuities against the MP socket update.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberUpdateOldBladeData`](../../references/OpenJK/code/game/wp_saber.cpp#L1042), [`WP_SaberUpdate`](../../references/OpenJK/code/game/wp_saber.cpp#L7858) → unassigned. history open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberPositionUpdate`](../../references/OpenJK/codemp/game/w_saber.c#L8091) → unassigned. history open. Check pose discontinuities against the MP socket update.

#### saber.bolt-guard

bolt — Map incoming missiles to defensive moves

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`WP_MissileBlockForBlock`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4580), [`WP_SaberBlockNonRandom`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4603), [`WP_SaberBlock`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4723), [`WP_SaberStartMissileBlockCheck`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4824), [`G_ReflectMissile`](../../references/OpenJK/codeJK2/game/g_missile.cpp#L135) → [`jkxWeaponSaber::GuardBolt`](../../src/game/jkx/weapon/WeaponSaber.cpp#L644). bolt implemented. M053 Projectile and melee guard identities require separate decisions.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`WP_MissileBlockForBlock`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L2462), [`WP_SaberBlockNonRandom`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L2485), [`WP_SaberBlock`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L2597), [`G_ReflectMissile`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_missile.c#L17) → unassigned. bolt open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_MissileBlockForBlock`](../../references/OpenJK/code/game/wp_saber.cpp#L7244), [`WP_SaberBlockNonRandom`](../../references/OpenJK/code/game/wp_saber.cpp#L7267), [`WP_SaberStartMissileBlockCheck`](../../references/OpenJK/code/game/wp_saber.cpp#L7392), [`G_ReflectMissile`](../../references/OpenJK/code/game/g_missile.cpp#L147) → unassigned. bolt open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`WP_MissileBlockForBlock`](../../references/OpenJK/codemp/game/w_saber.c#L9110), [`WP_SaberBlockNonRandom`](../../references/OpenJK/codemp/game/w_saber.c#L9133), [`WP_SaberBlock`](../../references/OpenJK/codemp/game/w_saber.c#L9206), [`WP_SaberStartMissileBlockCheck`](../../references/OpenJK/codemp/game/w_saber.c#L5456), [`G_ReflectMissile`](../../references/OpenJK/codemp/game/g_missile.c#L43) → unassigned. bolt open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.bounce

rule — Choose directional recoil for the incoming cut

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberBounceForAttack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L836) → [`SaberBounceForAttack`](../../src/game/jkx/weapon/SaberMoveData.h#L193). rule open. Compare the bounce quadrant with the incoming attack before the controller accepts recoil.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberInBounce`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L529) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberBounceForAttack`](../../references/OpenJK/code/game/bg_panimate.cpp#L1791) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberBounceForAttack`](../../references/OpenJK/codemp/game/bg_panimate.c#L1105) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### saber.broken-response

reaction — Map the defending quadrant to its broken response

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`PM_BrokenParryForParry`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L774), [`PM_BrokenParryForAttack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L739) → [`BrokenParryForParry`](../../src/game/jkx/weapon/SaberMoveData.h#L282). reaction implemented. M021 The parry mapping is distinct from an attacking bounce.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PM_BrokenParryForParry`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L830) → [`BrokenParryForParry`](../../src/game/jkx/weapon/SaberMoveData.h#L282). reaction partial. Retail MP uses top for the upper guard. Shared selection may also return bottom.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_BrokenParryForParry`](../../references/OpenJK/code/game/bg_panimate.cpp#L1729), [`PM_BrokenParryForAttack`](../../references/OpenJK/code/game/bg_panimate.cpp#L1694) → unassigned. reaction open. Review the retail caller and variant-specific rules before assigning credit.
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
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`saberBackToOwner`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1744) → [`jkxMultiplayerPlayer::RunSaberThrow`](../../src/game/jkx/mp/Player.cpp#L847). catch implemented. Catch at 9424 ms retained the MP cooldown until 9724 ms. SP permits the next cut sooner. [catch recorded · 2553c3136](jkx-mp-parity.md#jk2mp-thrown-saber-qualification)
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberCatch`](../../references/OpenJK/code/game/wp_saber.cpp#L6835) → unassigned. catch open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`saberBackToOwner`](../../references/OpenJK/codemp/game/w_saber.c#L6927) → unassigned. catch open. Compare the MP recovery deadline with SP catch behavior.

#### saber.chain-limit

rule — Stop or continue a sequence from style and cut angle

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberKataDone`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L989), [`PM_SaberAttackChainAngle`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L980) → [`jkxSaberMoveController::CanChain`](../../src/game/jkx/weapon/SaberMoveController.cpp#L291). rule open. Compare style-dependent termination, chain count and angular limits in CanChain.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PM_SaberKataDone`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L551) → [`jkxSaberMoveController::CanChain`](../../src/game/jkx/weapon/SaberMoveController.cpp#L291). rule partial. Strong chain test uses angle and count. MP uses command draws for strong 0–1 and medium 2–5. Verify reach per successor branch.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberKataDone`](../../references/OpenJK/code/game/bg_panimate.cpp#L1944), [`PM_SaberAttackChainAngle`](../../references/OpenJK/code/game/bg_panimate.cpp#L1935) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberKataDone`](../../references/OpenJK/codemp/game/bg_saber.c#L747) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### saber.chain-link

rule — Select a transition before the next cut

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberAnimTransitionAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1679), [`PM_SaberStartTransAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2112) → [`jkxSaberMoveController::Chain`](../../src/game/jkx/weapon/SaberMoveController.cpp#L286). rule open. Compare transition selection and the handling of an interrupted start.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PM_SaberAnimTransitionAnim`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L351) → [`jkxSaberMoveController::Successor`](../../src/game/jkx/weapon/SaberMoveController.cpp#L403). rule partial. Start, chain, transition and return split between controller and weapon. Check bottom fallback.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberStartTransAnim`](../../references/OpenJK/code/game/bg_panimate.cpp#L4450) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberAnimTransitionAnim`](../../references/OpenJK/codemp/game/bg_saber.c#L427) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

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

#### saber.damage-fx

rule — Present damage at an accepted contact

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberDamageEffects`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1268) → [`jkxWeaponSaber::PresentContact`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1901). rule open. Separate body-hit presentation from the clash flare and from the damage amount.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`CheckSaberDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1011) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberDamageEffects`](../../references/OpenJK/code/game/wp_saber.cpp#L2071) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`CheckSaberDamage`](../../references/OpenJK/codemp/game/w_saber.c#L3835) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.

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

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`PM_SaberMoveQuadrantForMovement`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6059), [`PM_SaberAttackForMovement`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1408), [`PM_NPCSaberAttackFromQuad`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5930), [`PM_AttackForEnemyPos`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1137), [`PM_AttackMoveForQuad`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L866) → [`jkxWeaponSaber::AdvanceSaberAttack`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2397). direction implemented, neutral open. M004 The SP replay advanced all seven directions. [direction recorded · 20583a745](jkx-sp-parity.md#held-saber-lock-and-flight-qualification-2026-12-07)
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PM_SaberMoveQuadrantForMovement`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L478), [`PM_SaberAttackForMovement`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L1022), [`PM_AttackMoveForQuad`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L321) → [`SaberStrikeDirection`](../../src/game/jkx/weapon/SaberSweep.h#L146). direction implemented, neutral partial. Directional signs agree. A left-ending neutral fallback still needs a caller check.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberMoveQuadrantForMovement`](../../references/OpenJK/code/game/bg_pmove.cpp#L9838), [`PM_SaberAttackForMovement`](../../references/OpenJK/code/game/bg_panimate.cpp#L3423), [`PM_NPCSaberAttackFromQuad`](../../references/OpenJK/code/game/bg_pmove.cpp#L9707), [`PM_AttackForEnemyPos`](../../references/OpenJK/code/game/bg_panimate.cpp#L2286), [`PM_AttackMoveForQuad`](../../references/OpenJK/code/game/bg_panimate.cpp#L1821) → unassigned. direction open, neutral open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberMoveQuadrantForMovement`](../../references/OpenJK/codemp/game/bg_saber.c#L653), [`PM_SaberAttackForMovement`](../../references/OpenJK/codemp/game/bg_saber.c#L2182), [`PM_AttackMoveForQuad`](../../references/OpenJK/codemp/game/bg_saber.c#L395) → unassigned. direction open, neutral open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.disarm

rule — Release the held hilt on disarm

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`WP_SaberDrop`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4303), [`WP_SaberLose`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4197) → [`jkxWeaponSaber::LoseHeldSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp#L877). rule implemented. Pit evidence covers the player path. Tavion won the lock at 43152 ms and disarmed the player. [Fixture](../../tools/tests/duelist_spawn_runtime.py) [rule recorded · 20583a745](jkx-sp-parity.md#disarm-during-a-normal-pit-duel)
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`saberBackToOwner`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1744) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberDrop`](../../references/OpenJK/code/game/wp_saber.cpp#L6922), [`WP_SaberLose`](../../references/OpenJK/code/game/wp_saber.cpp#L6735) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`saberBackToOwner`](../../references/OpenJK/codemp/game/w_saber.c#L6927) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.

#### saber.disarm-velocity

rule — Choose the release impulse from swing and block direction

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`PM_VelocityForSaberMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L320), [`PM_VelocityForBlockedMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L393) → [`CutDisarmVelocity`](../../src/game/jkx/weapon/SaberMoveData.h#L351). rule open. Compare disarm direction after a successful hit and after a blocked cut.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`CheckSaberDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1011) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_VelocityForSaberMove`](../../references/OpenJK/code/game/bg_panimate.cpp#L410), [`PM_VelocityForBlockedMove`](../../references/OpenJK/code/game/bg_panimate.cpp#L483) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`CheckSaberDamage`](../../references/OpenJK/codemp/game/w_saber.c#L3835) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.

#### saber.first-person

rule — Choose first-person saber presentation

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`CG_AddViewWeapon`](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L895) → [`jkxWeaponSaber::PresentFirstPersonHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1756). rule open. Check hilt orientation relative to the camera and its visibility during a throw.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`CG_AddViewWeapon`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L738) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`CG_AddViewWeapon`](../../references/OpenJK/code/cgame/cg_weapons.cpp#L971) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`CG_AddViewWeapon`](../../references/OpenJK/codemp/cgame/cg_weapons.c#L782) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### saber.flight-guard

guard — Gate thrown saber defense on rank, facing and cooldown · exceptions — Check all mode exceptions

- [JK2SP](jkx-saber-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`WP_SaberCanBlock`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L2690) → [`jkxMultiplayerPlayer::BlockThrownSaber`](../../src/game/jkx/mp/Player.cpp#L987). guard implemented, exceptions partial. The MP guard handles thrown blades. Missile counters need a separate comparison.
- [JK3SP](jkx-saber-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberCanBlock`](../../references/OpenJK/codemp/game/w_saber.c#L9282) → unassigned. guard open, exceptions open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.flight-hit

hit — Damage a moving player on outbound and returning contact · order — Resolve several recipients in retail order

- [JK2SP](jkx-saber-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK2MP](jkx-mp-parity.md#crossing-targets-in-pit-mp) · specialized · [`saberCheckRadiusDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1560), [`CheckThrownSaberDamaged`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1402), [`thrownSaberTouch`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1864) → [`jkxMultiplayerPlayer::CheckThrownSaberDamage`](../../src/game/jkx/mp/Player.cpp#L992). hit implemented, order open. Both crossing runs delivered a single 30-point hit. Multi-target order is open. [hit recorded · 2553c3136](jkx-mp-parity.md#crossing-targets-in-pit-mp)
- [JK3SP](jkx-saber-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`saberCheckRadiusDamage`](../../references/OpenJK/codemp/game/w_saber.c#L6096), [`CheckThrownSaberDamaged`](../../references/OpenJK/codemp/game/w_saber.c#L5858), [`thrownSaberTouch`](../../references/OpenJK/codemp/game/w_saber.c#L7090) → unassigned. hit open, order open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.flight-reflect

rule — Check missile reflection by a flying blade

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberInFlightReflectCheck`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3654) → [`ResolveFlightMissiles`](../../src/game/jkx/weapon/SaberMoveController.cpp#L3173). rule open. Verify missile eligibility while the blade is away from its owner.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberPositionUpdate`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L2042) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberInFlightReflectCheck`](../../references/OpenJK/code/game/wp_saber.cpp#L6064) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberPositionUpdate`](../../references/OpenJK/codemp/game/w_saber.c#L8091) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.

#### saber.flight-steering

steer — Steer a ranked MP throw · release — Turn back toward the owner

- [JK2SP](jkx-saber-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK2MP](jkx-mp-parity.md#jk2mp-thrown-saber-qualification) · specialized · [`saberFirstThrown`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1903), [`saberMoveBack`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1598) → [`jkxMultiplayerPlayer::RunSaberThrow`](../../src/game/jkx/mp/Player.cpp#L847). steer implemented, release implemented. The server and owner agreed on all four outbound steering ticks and the return deadline. [steer recorded, release recorded · 2553c3136](jkx-mp-parity.md#jk2mp-thrown-saber-qualification)
- [JK3SP](jkx-saber-source-inventory.md) · N/A. This responsibility concerns multiplayer match rules only.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`saberFirstThrown`](../../references/OpenJK/codemp/game/w_saber.c#L7127), [`saberMoveBack`](../../references/OpenJK/codemp/game/w_saber.c#L6134) → unassigned. steer open, release open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.flip

choose — Choose an aerial slash or stab · damage — Match the strike window against a moving target

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`PM_SaberFlipOverAttackMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1355), [`PM_AdjustAnglesForSpinningFlip`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L215) → [`FlipOverAttack`](../../src/game/jkx/weapon/SaberOffense.h#L33). choose implemented, damage open. M009 separates attack selection and velocity from Jedi tactics.
- [JK2MP](jkx-saber-source-inventory.md) · specialized · [`PM_SaberFlipOverAttackMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L887) → [`jkxWeaponSaber::SelectSpecial`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2212). choose implemented, damage open. The slash and stab reached Z 293.14 after 496 ms. Moving-target damage remains open. [choose recorded · 2553c3136](jkx-mp-parity.md#jk2mp-aerial-attacks)
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberFlipOverAttackMove`](../../references/OpenJK/code/game/bg_panimate.cpp#L2845), [`PM_AdjustAnglesForSpinningFlip`](../../references/OpenJK/code/game/bg_pangles.cpp#L590) → unassigned. choose open, damage open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberFlipOverAttackMove`](../../references/OpenJK/codemp/game/bg_saber.c#L1597) → unassigned. choose open, damage open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.guard-clip

clip — Represent guarding with a collision volume

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberInitBladeData`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L406) → unassigned. clip open. Verify guard lifetime independently of MP.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`WP_SaberInitBladeData`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L81) → [`jkxSaberMoveController::UpdateGuardClip`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1624). clip implemented. Q4 guard clip replaces the hidden server entity. No credit for parry decisions.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberInitBladeData`](../../references/OpenJK/code/game/wp_saber.cpp#L838) → unassigned. clip open. Review per-blade guard lifetime.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberInitBladeData`](../../references/OpenJK/codemp/game/w_saber.c#L580) → unassigned. clip open. Review replicated guard ownership.

#### saber.hilt-impact

rule — Handle thrown hilt impacts against world geometry

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`WP_SaberImpact`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3505) → [`jkx::HandleHiltImpact`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1434). rule implemented. Brush impact precedes defender checks. Both legs permit deflection. The staged panel took 20 hilt damage after the blade hit. A returning hilt against a qualified defender remains unobserved. The panel fixture distinguishes consecutive damage passes. [Fixture](../../tools/tests/saber_contact_runtime.py) [rule recorded · 20583a745](jkx-sp-parity.md#held-saber-hum)
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`thrownSaberTouch`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1864) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberImpact`](../../references/OpenJK/code/game/wp_saber.cpp#L5859) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`thrownSaberTouch`](../../references/OpenJK/codemp/game/w_saber.c#L7090) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.

#### saber.hum

rule — Choose the held sound and stop it during flight

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`CG_SaberHumSoundForEnt`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4079), [`CG_StopWeaponSounds`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4116) → [`UpdateHeldSaberHum`](../../src/game/jkx/weapon/SaberBlade.h#L205). rule implemented. Pit evidence covers the player path. The held channel stopped at 3408 ms and resumed after the catch at 5040 ms. [Fixture](../../tools/tests/saber_contact_runtime.py) [rule recorded · 20583a745](jkx-sp-parity.md#held-saber-hum)
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`CG_DoSaber`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_players.c#L3260) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`CG_StopWeaponSounds`](../../references/OpenJK/code/cgame/cg_players.cpp#L5458) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`CG_DoSaber`](../../references/OpenJK/codemp/cgame/cg_players.c#L5359) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.

#### saber.input

start — Accept attack input · chain — Apply the full set of chain restrictions

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`PM_WeaponLightsaber`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6704), [`PM_AdjustAttackStates`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L8543) → [`jkxWeaponSaber::AdvanceSaberAttack`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2397). start implemented, chain partial. M001 Player and NPC requests feed the same move controller.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PM_WeaponLightsaber`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L1143), [`PM_AdjustAttackStates`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L3820) → [`jkxWeaponSaber::AdvanceSaberAttack`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2397). start implemented, chain partial. Held and released inputs reach the controller. Chain gating requires review.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_WeaponLightsaber`](../../references/OpenJK/code/game/bg_pmove.cpp#L11916), [`PM_AdjustAttackStates`](../../references/OpenJK/code/game/bg_pmove.cpp#L14408) → unassigned. start open, chain open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_WeaponLightsaber`](../../references/OpenJK/codemp/game/bg_saber.c#L2777), [`PM_AdjustAttackStates`](../../references/OpenJK/codemp/game/bg_pmove.c#L8045) → unassigned. start open, chain open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.intercept

sweep — Check opposed blade sweeps before body reactions

- [JK2SP](jkx-saber-source-inventory.md) · native · [`WP_SabersIntersect`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1032), [`WP_SabersDistance`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1150), [`WP_SabersIntersection`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1234) → [`SaberIntercepts`](../../src/game/jkx/weapon/SaberSweep.h#L49). sweep implemented. M025 Native geometry supplies closest points and moving triangle checks.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`CheckSaberDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1011) → unassigned. sweep open. Check how the MP trace orders opposing blades and body hits during interpolation.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SabersIntersect`](../../references/OpenJK/code/game/wp_saber.cpp#L1796), [`WP_SabersDistance`](../../references/OpenJK/code/game/wp_saber.cpp#L1925), [`WP_SabersIntersection`](../../references/OpenJK/code/game/wp_saber.cpp#L2011) → unassigned. sweep open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`WP_SabersIntersect`](../../references/OpenJK/codemp/game/w_saber.c#L2830) → unassigned. sweep open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.knockaway

rule — Select a knockaway in response to a parry

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`PM_KnockawayForParry`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L810), [`WP_SaberKnockaway`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1429) → [`KnockAwayParry`](../../src/game/jkx/weapon/SaberMoveData.h#L278). rule implemented. The later bridge run covers a special attack. Luke knocked away Tavion’s lunge at 37248 ms and both reactions began on the same tick. [rule recorded · 20583a745](jkx-sp-parity.md#special-knockaway-and-player-takeoff-sound)
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`CheckSaberDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1011) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_KnockawayForParry`](../../references/OpenJK/code/game/bg_panimate.cpp#L1765), [`WP_SaberKnockaway`](../../references/OpenJK/code/game/wp_saber.cpp#L2408) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`CheckSaberDamage`](../../references/OpenJK/codemp/game/w_saber.c#L3835) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.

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

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`WP_SabersCheckLock`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2078), [`WP_SabersCheckLock2`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L1863) → [`jkxSaberMoveController::BeginSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2481). admit implemented, align partial. Pit established paired lock entry and restored contest frames. [admit recorded · 20583a745](jkx-sp-parity.md#player-saber-contact-in-pit)
- [JK2MP](jkx-saber-source-inventory.md) · specialized · [`WP_SabersCheckLock`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L660), [`WP_SabersCheckLock2`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L523) → [`SaberLockMode`](../../src/game/jkx/jk2mp/SaberContact.h#L272). admit implemented, align partial. The server admitted a top lock at 23,808 ms. Both clients followed BF2/BF1. [admit recorded · 2553c3136](jkx-mp-parity.md#jk2mp-paired-duel-contest)
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SabersCheckLock`](../../references/OpenJK/code/game/wp_saber.cpp#L3571), [`WP_SabersCheckLock2`](../../references/OpenJK/code/game/wp_saber.cpp#L3132) → unassigned. admit open, align open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`WP_SabersCheckLock`](../../references/OpenJK/codemp/game/w_saber.c#L1459), [`WP_SabersCheckLock2`](../../references/OpenJK/codemp/game/w_saber.c#L1215) → unassigned. admit open, align open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.lock-pose

pose — Set the paired animation frame

- [JK2SP](jkx-saber-source-inventory.md) · native · [`PM_SetAnimFrame`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6109), [`PM_AdjustAnglesForSaberLock`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L342), [`PM_SaberLockAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L3604) → [`jkxSaberMoveController::ShowFrame`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2448). pose implemented. M036 Q4 animation channels apply the requested frame.
- [JK2MP](jkx-mp-parity.md#jk2mp-paired-duel-contest) · native · [`PM_SetAnimFrame`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L561) → [`jkxSaberMoveController::ShowFrame`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2448). pose implemented. Both peers followed BF2 and BF1 from frame 22 to 2. [pose recorded · 2553c3136](jkx-mp-parity.md#jk2mp-paired-duel-contest)
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SetAnimFrame`](../../references/OpenJK/code/game/bg_pmove.cpp#L9888), [`PM_AdjustAnglesForSaberLock`](../../references/OpenJK/code/game/bg_pangles.cpp#L717), [`PM_SaberLockAnim`](../../references/OpenJK/code/game/bg_pmove.cpp#L5861) → unassigned. pose open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SetAnimFrame`](../../references/OpenJK/codemp/game/bg_saber.c#L841) → unassigned. pose open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.lock-pressure

tap — Advance the lock from contest input · sequence — Match every contest frame

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`PM_SaberLocked`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6426), [`G_SaberLockStrength`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6406) → [`jkxSaberMoveController::UpdateSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2939). tap implemented, sequence partial. M038 SP restores the contest and its deterministic draw state. [tap recorded · 20583a745](jkx-sp-parity.md#player-saber-contact-in-pit)
- [JK2MP](jkx-mp-parity.md#jk2mp-paired-duel-contest) · specialized · [`PM_SaberLocked`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L699) → [`jkxSaberMoveController::UpdateSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2939). tap implemented, sequence partial. Contest input affects both participants. Exact progression remains partial. [tap recorded · 2553c3136](jkx-mp-parity.md#jk2mp-paired-duel-contest)
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberLocked`](../../references/OpenJK/code/game/bg_pmove.cpp#L10500), [`G_SaberLockStrength`](../../references/OpenJK/code/game/bg_pmove.cpp#L10398) → unassigned. tap open, sequence open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberLocked`](../../references/OpenJK/codemp/game/bg_saber.c#L1343) → unassigned. tap open, sequence open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.lock-release

release — Release both fighters from a lock · interrupt — Match every interruption and loss

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`PM_SaberLockBreak`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6307), [`PM_SaberLockWinAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6133), [`PM_SaberLockLoseAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L6199) → [`jkxSaberMoveController::BreakSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2659). release implemented, interrupt partial. M041 A saved SP contest reproduced the winning tap.
- [JK2MP](jkx-mp-parity.md#tap-driven-lock-release-under-delay) · specialized · [`PM_SaberLockBreak`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L566) → [`jkxSaberMoveController::BreakSaberLock`](../../src/game/jkx/weapon/SaberMoveController.cpp#L2659). release implemented, interrupt partial. A delayed circular break played once per fighter. Other losses remain open. [release recorded · 2553c3136](jkx-mp-parity.md#tap-driven-lock-release-under-delay)
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberLockBreak`](../../references/OpenJK/code/game/bg_pmove.cpp#L10204), [`PM_SaberLockWinAnim`](../../references/OpenJK/code/game/bg_pmove.cpp#L9912), [`PM_SaberLockLoseAnim`](../../references/OpenJK/code/game/bg_pmove.cpp#L10004) → unassigned. release open, interrupt open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberLockBreak`](../../references/OpenJK/codemp/game/bg_saber.c#L1183), [`PM_SaberLockWinAnim`](../../references/OpenJK/codemp/game/bg_saber.c#L846), [`PM_SaberLockLoseAnim`](../../references/OpenJK/codemp/game/bg_saber.c#L949) → unassigned. release open, interrupt open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.lunge

lunge — Choose the fast crouching lunge and apply forward launch

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`PM_SaberLungeAttackMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1320) → [`jkxWeaponSaber::SelectSpecial`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2212). lunge implemented. M007 separates player selection and Jedi positional requests.
- [JK2MP](jkx-saber-source-inventory.md) · specialized · [`PM_SaberLungeAttackMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L973) → [`jkxWeaponSaber::SelectSpecial`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2212). lunge implemented. Server and owner selected BOTH_LUNGE2_B__T_ under impairment. [lunge recorded · 2553c3136](jkx-mp-parity.md#grounded-saber-special-movement)
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberLungeAttackMove`](../../references/OpenJK/code/game/bg_panimate.cpp#L2484) → unassigned. lunge open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberLungeAttackMove`](../../references/OpenJK/codemp/game/bg_saber.c#L1776) → unassigned. lunge open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.mount

rule — Attach the equipped hilt to the hand

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SetSaberModel`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L365), [`G_CreateG2AttachedWeaponModel`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L265) → [`jkxWeaponSaber::UpdateHandMount`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1946). rule open. Compare equipment binding, detach and reattachment after a catch.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberPositionUpdate`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L2042) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SetSaberModel`](../../references/OpenJK/code/game/wp_saber.cpp#L547), [`G_CreateG2AttachedWeaponModel`](../../references/OpenJK/code/game/wp_saber.cpp#L361) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`WP_SetSaberModel`](../../references/OpenJK/codemp/game/NPC_spawn.c#L103) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### saber.move-power

rule — Derive offensive power from the attacking animation

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`PM_PowerLevelForSaberAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L452), [`PM_AnimLevelForSaberAnim`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L427) → [`PowerLevelForSaberAnim`](../../src/game/jkx/weapon/SaberOffense.h#L159). rule open. Compare power and style lookups independently for ordinary and special animations.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`CheckSaberDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1011) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_PowerLevelForSaberAnim`](../../references/OpenJK/code/game/bg_panimate.cpp#L550), [`PM_AnimLevelForSaberAnim`](../../references/OpenJK/code/game/bg_panimate.cpp#L517) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`CheckSaberDamage`](../../references/OpenJK/codemp/game/w_saber.c#L3835) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.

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

#### saber.phase

rule — Distinguish recoil from attack and recovery

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberInIdle`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L574), [`PM_SaberInAttack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L606), [`PM_SaberInTransition`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L626), [`PM_SaberInStart`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L634), [`PM_SaberInReturn`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L642), [`PM_SaberInBounce`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L666), [`PM_SaberInDeflect`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L690), [`PM_SaberInParry`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L698), [`PM_SaberInKnockaway`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L706), [`PM_SaberInReflect`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L714), [`PM_SaberInSpecial`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L723) → [`jkxSaberMoveController::Phase`](../../src/game/jkx/weapon/SaberMoveController.cpp#L369). rule open. Check each phase predicate separately. Recognizing recoil alone leaves parry and reflect classification open.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PM_SaberInBounce`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L529), [`PM_SaberInTransition`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L542), [`PM_SaberInStart`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L306), [`PM_SaberInParry`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L288), [`PM_SaberInReflect`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L297) → [`jkxSaberMoveController::Successor`](../../src/game/jkx/weapon/SaberMoveController.cpp#L403). rule partial. Recoil phase broader than retail. Release has a specific downward deflection exception.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberInIdle`](../../references/OpenJK/code/game/bg_panimate.cpp#L1200), [`PM_SaberInAttack`](../../references/OpenJK/code/game/bg_panimate.cpp#L1298), [`PM_SaberInTransition`](../../references/OpenJK/code/game/bg_panimate.cpp#L1362), [`PM_SaberInStart`](../../references/OpenJK/code/game/bg_panimate.cpp#L1370), [`PM_SaberInReturn`](../../references/OpenJK/code/game/bg_panimate.cpp#L1378), [`PM_SaberInBounce`](../../references/OpenJK/code/game/bg_panimate.cpp#L1402), [`PM_SaberInDeflect`](../../references/OpenJK/code/game/bg_panimate.cpp#L1426), [`PM_SaberInParry`](../../references/OpenJK/code/game/bg_panimate.cpp#L1434), [`PM_SaberInKnockaway`](../../references/OpenJK/code/game/bg_panimate.cpp#L1442), [`PM_SaberInReflect`](../../references/OpenJK/code/game/bg_panimate.cpp#L1450), [`PM_SaberInSpecial`](../../references/OpenJK/code/game/bg_panimate.cpp#L1459) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberInBounce`](../../references/OpenJK/codemp/game/bg_saber.c#L703), [`PM_SaberInTransition`](../../references/OpenJK/codemp/game/bg_panimate.c#L1622), [`PM_SaberInStart`](../../references/OpenJK/codemp/game/bg_panimate.c#L1203), [`PM_SaberInReturn`](../../references/OpenJK/codemp/game/bg_panimate.c#L1212), [`PM_SaberInDeflect`](../../references/OpenJK/codemp/game/bg_panimate.c#L1167), [`PM_SaberInParry`](../../references/OpenJK/codemp/game/bg_panimate.c#L1176), [`PM_SaberInKnockaway`](../../references/OpenJK/codemp/game/bg_panimate.c#L1185), [`PM_SaberInReflect`](../../references/OpenJK/codemp/game/bg_panimate.c#L1194) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### saber.playback

bind — Apply the move deadline, channel and blend · interrupt — Resolve all interrupt priorities

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`PM_SetSaberMove`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5716), [`WP_SetSaberMove`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L5134), [`PM_InAnimForSaberMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L514), [`PM_TorsoAnimLightsaber`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2767), [`PM_TorsoAnimation`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L3015), [`PM_SetAnimFinal`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L2221) → [`jkxSaberMoveController::SetSaberMove`](../../src/game/jkx/weapon/SaberMoveController.cpp#L105). bind implemented, interrupt partial. M002 The controller binds the requested clip on the actor.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PM_SetSaberMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L1706), [`PM_SetAnimFinal`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_panimate.c#L829) → [`jkxSaberMoveController::SetSaberMove`](../../src/game/jkx/weapon/SaberMoveController.cpp#L105). bind implemented, interrupt partial. MP interruption precedence remains unverified.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SetSaberMove`](../../references/OpenJK/code/game/bg_pmove.cpp#L9170), [`WP_SetSaberMove`](../../references/OpenJK/code/game/wp_saber.cpp#L7852), [`PM_InAnimForSaberMove`](../../references/OpenJK/code/game/bg_panimate.cpp#L1067), [`PM_TorsoAnimLightsaber`](../../references/OpenJK/code/game/bg_panimate.cpp#L5160), [`PM_TorsoAnimation`](../../references/OpenJK/code/game/bg_panimate.cpp#L5516), [`PM_SetAnimFinal`](../../references/OpenJK/code/game/bg_panimate.cpp#L4622) → unassigned. bind open, interrupt open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SetSaberMove`](../../references/OpenJK/codemp/game/bg_saber.c#L3741), [`PM_SetAnimFinal`](../../references/OpenJK/codemp/game/bg_panimate.c#L2882) → unassigned. bind open, interrupt open. Review the retail caller and variant-specific rules before assigning credit.

#### saber.rear

rule — Select the rear attack from target, posture and style

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`PM_CheckEnemyInBack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1055), [`PM_PickBackStab`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1094) → [`PlayerRearAttack`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2157). rule partial. The later controlled approach resolves the earlier empty observation. Tavion selected move 11 against a grounded secondary actor at 4560 ms and declined when support was lost. Ordinary duel frequency remains open. [rule recorded · 20583a745](jkx-sp-parity.md#secondary-rear-opponent-decision-and-playback)
- [JK2MP](jkx-saber-source-inventory.md) · specialized · [`PM_SaberAttackForMovement`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L1022) → [`RearSaberAttack`](../../src/game/jkx/jk2mp/SaberAttack.h#L41). rule implemented. Trace behind the player and use style and crouch on a client hit. All three styles and crouch agreed across peers. No rear target produced an overhead attack. [Fixture](../../tools/tests/jkx_mp_prediction.py) [rule recorded · 2553c3136](jkx-mp-parity.md#rear-attack-selection)
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_CheckEnemyInBack`](../../references/OpenJK/code/game/bg_panimate.cpp#L2073), [`PM_PickBackStab`](../../references/OpenJK/code/game/bg_panimate.cpp#L2117) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberAttackForMovement`](../../references/OpenJK/codemp/game/bg_saber.c#L2182) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.

#### saber.rear-facing

rule — Adjust facing during a rear attack

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`PM_AdjustAnglesForBackAttack`](../../references/OpenJK/codeJK2/game/bg_pangles.cpp#L302) → [`jkxJedi::RearAttackWatchPoint`](../../src/game/jkx/ai/Jedi.cpp#L1416). rule open. The secondary target trial established the chosen attack and clip. Measure commanded facing throughout the cut separately.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberAttackForMovement`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L1022) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_AdjustAnglesForBackAttack`](../../references/OpenJK/code/game/bg_pangles.cpp#L677) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberAttackForMovement`](../../references/OpenJK/codemp/game/bg_saber.c#L2182) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.

#### saber.recall

rule — Request a dropped hilt and reject an obstructed recall

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`WP_SaberPull`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4345) → [`jkxWeaponSaber::UpdateDroppedHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp#L932). rule implemented. Pit evidence covers the player path. Primary attack retrieved the airborne hilt. Alternate alone did not recall it. [Fixture](../../tools/tests/duelist_spawn_runtime.py) [rule recorded · 20583a745](jkx-sp-parity.md#disarmed-player-recalling-an-airborne-hilt)
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`saberBackToOwner`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1744) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberPull`](../../references/OpenJK/code/game/wp_saber.cpp#L6958) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`saberBackToOwner`](../../references/OpenJK/codemp/game/w_saber.c#L6927) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.

#### saber.return

exhaust — Drop the returning saber after exhausting its collision budget

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`WP_SaberReturn`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4281) → [`jkxJedi::UpdateThrownSaber`](../../src/game/jkx/ai/Jedi.cpp#L4445). exhaust implemented. M049 The wall fixture exhausted Desann’s return on contact 300. [exhaust recorded · 20583a745](jkx-sp-parity.md#returning-saber-against-a-solid-wall)
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`saberMoveBack`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1598) → unassigned. exhaust open. MP owner steering exists in retail. Confirm obstruction and exhaustion policy independently.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberReturn`](../../references/OpenJK/code/game/wp_saber.cpp#L6898) → unassigned. exhaust open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`saberMoveBack`](../../references/OpenJK/codemp/game/w_saber.c#L6134) → unassigned. exhaust open. MP owner steering exists in retail. Confirm obstruction and exhaustion policy independently.

#### saber.scorch

rule — Project marks from eligible blade contacts

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`CG_CreateSaberMarks`](../../references/OpenJK/codeJK2/cgame/cg_players.cpp#L4287) → [`jkxSaberPresentation::PresentScorch`](../../src/game/jkx/weapon/SaberPresentation.cpp#L373). rule open. Compare mark eligibility, endpoints and expiry independently of a clash flash.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`CG_CreateSaberMarks`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_players.c#L3394) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`CG_CreateSaberMarks`](../../references/OpenJK/code/cgame/cg_players.cpp#L5847) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`CG_CreateSaberMarks`](../../references/OpenJK/codemp/cgame/cg_players.c#L5501) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### saber.special-pose

rule — Classify a special torso pose independently of the current move

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`PM_InSpecialJump`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L455), [`PM_SpinningSaberAnim`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L4184), [`PM_SaberInSpecialAttack`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L587) → [`InSpecialJump`](../../src/game/jkx/weapon/SaberOffense.h#L82). rule open. Separate spinning and airborne animation tests from move classification.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`PM_WeaponLightsaber`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L1143) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_InSpecialJump`](../../references/OpenJK/code/game/bg_pmove.cpp#L892), [`PM_SpinningSaberAnim`](../../references/OpenJK/code/game/bg_pmove.cpp#L7022), [`PM_SaberInSpecialAttack`](../../references/OpenJK/code/game/bg_panimate.cpp#L1213) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_WeaponLightsaber`](../../references/OpenJK/codemp/game/bg_saber.c#L2777) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.

#### saber.stance

rule — Choose the stance while holstered or in flight in multiplayer

- [JK2SP](jkx-saber-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PM_GetSaberStance`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L147) → [`SaberDrawStyle`](../../src/game/jkx/mp/Player.h#L162). rule partial. Style replicated. Exact stance selection across holster and flight needs comparison.
- [JK3SP](jkx-saber-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_GetSaberStance`](../../references/OpenJK/codemp/game/bg_pmove.c#L276) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### saber.strong-leap

leap — Launch the strong overhead attack · moving — Match damage against a moving target

- [JK2SP](jkx-saber-source-inventory.md#forward-leap-selection-across-titles) · parameterized · [`PM_SaberJumpAttackMove`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L1335) → [`StrongJumpAttack`](../../src/game/jkx/weapon/SaberOffense.h#L13). leap implemented, moving open. Ordinary strong leap uses 200 forward and 180 upward. Entry conditions need separate comparison.
- [JK2MP](jkx-saber-source-inventory.md#forward-leap-selection-across-titles) · specialized · [`PM_SaberJumpAttackMove`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L988) → [`jkxWeaponSaber::SelectSpecial`](../../src/game/jkx/weapon/WeaponSaber.cpp#L2212). leap implemented, moving open. The client saw the strong leap reach Z 244.75. Launch sets forward 300 and vertical 280. [leap recorded · 2553c3136](jkx-mp-parity.md#jk2mp-aerial-attacks)
- [JK3SP](jkx-saber-source-inventory.md#forward-leap-selection-across-titles) · parameterized · [`PM_SaberJumpForwardAttackMove`](../../references/OpenJK/code/game/bg_panimate.cpp#L2639) → [`StrongJumpAttack`](../../src/game/jkx/weapon/SaberOffense.h#L13). leap implemented, moving open. Ordinary strong leap uses 200 forward and 180 upward. Entry conditions need separate comparison.
- [JK3MP](jkx-saber-source-inventory.md#forward-leap-selection-across-titles) · specialized · [`PM_SaberJumpAttackMove`](../../references/OpenJK/codemp/game/bg_saber.c#L1888) → unassigned. leap missing, moving open. The 300 forward and 280 upward launch belongs to the MP selector. Academy MP dispatch remains disabled.

#### saber.style-cycle

rule — Cycle through available saber styles

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`Svcmd_SaberAttackCycle_f`](../../references/OpenJK/codeJK2/game/g_svcmds.cpp#L298) → [`jkxWeaponSaber::StorePlayerStyle`](../../src/game/jkx/weapon/WeaponSaber.cpp#L1542). rule open. Check learned styles and wraparound independently of stance playback.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`Cmd_SaberAttackCycle_f`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_cmds.c#L1946) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`Svcmd_SaberAttackCycle_f`](../../references/OpenJK/code/game/g_svcmds.cpp#L364) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`Cmd_SaberAttackCycle_f`](../../references/OpenJK/codemp/game/g_cmds.c#L2757) → unassigned. rule open. Inspect the related MP path for this campaign decision. A direct counterpart is unresolved.

#### saber.throw

launch — Launch an equipped saber · optics — Reject active optical zoom

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`WP_SaberLaunch`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4077), [`WP_RunSaber`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3923), [`WP_SaberThrow`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L4364) → [`jkxWeaponSaber::LaunchSaber`](../../src/game/jkx/weapon/WeaponSaber.cpp#L753). launch implemented, optics implemented. M047 Clear vision allowed launch. Goggles retained the blade and 100 Force. [launch recorded, optics recorded · 20583a745](jkx-sp-parity.md#player-saber-launch-and-optics)
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`saberFirstThrown`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1903) → [`jkxMultiplayerPlayer::RunSaberThrow`](../../src/game/jkx/mp/Player.cpp#L847). launch implemented, optics open. Both peers launched at 8608 ms with 80 energy. Interrupted launches remain open. [launch recorded · 2553c3136](jkx-mp-parity.md#jk2mp-thrown-saber-qualification)
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberLaunch`](../../references/OpenJK/code/game/wp_saber.cpp#L6575), [`WP_RunSaber`](../../references/OpenJK/code/game/wp_saber.cpp#L6409), [`WP_SaberThrow`](../../references/OpenJK/code/game/wp_saber.cpp#L6986) → unassigned. launch open, optics open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`saberFirstThrown`](../../references/OpenJK/codemp/game/w_saber.c#L7127) → unassigned. launch open, optics open. Check MP launch restrictions and optics.

#### saber.throw-target

seek — Rate candidates from the flying blade

- [JK2SP](jkx-saber-source-inventory.md) · specialized · [`WP_SaberFindEnemy`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3855), [`WP_SaberValidateEnemy`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3806), [`WP_SaberRateEnemy`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L3844) → [`ThrownSaberEnemy`](../../src/game/jkx/weapon/SaberBlade.h#L51). seek implemented. M052 The designated enemy can receive a close-range visibility exception.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`saberFirstThrown`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1903) → unassigned. seek open. Inspect MP steering before deciding whether SP automatic targeting applies.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberFindEnemy`](../../references/OpenJK/code/game/wp_saber.cpp#L6317), [`WP_SaberValidateEnemy`](../../references/OpenJK/code/game/wp_saber.cpp#L6253), [`WP_SaberRateEnemy`](../../references/OpenJK/code/game/wp_saber.cpp#L6306) → unassigned. seek open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`saberFirstThrown`](../../references/OpenJK/codemp/game/w_saber.c#L7127) → unassigned. seek open. Inspect MP steering before deciding whether SP automatic targeting applies.

#### saber.transition

range — Recognize the inclusive transition move range

- [JK2SP](jkx-saber-source-inventory.md) · common · [`PM_SaberInTransition`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L626), [`PM_SaberInTransitionAny`](../../references/OpenJK/codeJK2/game/bg_panimate.cpp#L650) → [`jkxSaberMoveController::Phase`](../../src/game/jkx/weapon/SaberMoveController.cpp#L369). range implemented. M018 maps move predicates to the controller phase.
- [JK2MP](jkx-jk2mp-crosswalk.md) · common · [`PM_SaberInTransition`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_saber.c#L542) → [`jkxSaberMoveController::Phase`](../../src/game/jkx/weapon/SaberMoveController.cpp#L369). range implemented. The MP comparison confirms the LS_T1_BR__R through LS_T1_BL__L range.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberInTransition`](../../references/OpenJK/code/game/bg_panimate.cpp#L1362), [`PM_SaberInTransitionAny`](../../references/OpenJK/code/game/bg_panimate.cpp#L1386) → unassigned. range open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`PM_SaberInTransition`](../../references/OpenJK/codemp/game/bg_panimate.c#L1622) → unassigned. range open. Review the retail caller and variant-specific rules before assigning credit.

### Systems evidence

[Back to subsystems](#subsystems) · 7 registered

#### systems.client-frame

rule — Use native collision and simulation time for client presentation

- [JK2SP](jkx-presentation-source-inventory.md) · native · [`CG_Trace`](../../references/OpenJK/codeJK2/cgame/cg_predict.cpp#L151), [`CG_TransitionSnapshot`](../../references/OpenJK/codeJK2/cgame/cg_snapshot.cpp#L119), [`cgi_Milliseconds`](../../references/OpenJK/codeJK2/cgame/cg_syscalls.cpp#L54) → [`idClip::GetTraceClipModels`](../../src/game/physics/Clip.cpp#L1575). rule implemented. CX08. Native replacement. SP consumes Q4 collision and the current frame time. Snapshot translation and the cgame syscall ABI are outside this SP port.
- [JK2MP](jkx-presentation-source-inventory.md) · N/A. This outcome concerns campaign actors or script state.
- [JK3SP](jkx-presentation-source-inventory.md) · unresolved · [`CG_Trace`](../../references/OpenJK/code/cgame/cg_predict.cpp#L179), [`CG_TransitionSnapshot`](../../references/OpenJK/code/cgame/cg_snapshot.cpp#L126), [`cgi_Milliseconds`](../../references/OpenJK/code/cgame/cg_syscalls.cpp#L55) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-presentation-source-inventory.md) · N/A. This outcome concerns campaign actors or script state.

#### systems.entity-parser

rule — Read grouped values as well as flat entity fields

- [JK2SP](jkx-systems-source-inventory.md) · unresolved · [`CGenericParser2::Parse`](../../references/OpenJK/codeJK2/game/genericparser2.cpp#L289), [`G_Alloc`](../../references/OpenJK/codeJK2/game/g_mem.cpp#L39) → [`entityView_t::Parse`](../../src/tools/q3converter/Q3Entities.cpp#L112). rule open. SX01. Native service boundary. Entity parsing operates on BSP key/value text. The retail generic parser accepts nested groups, so this is not a replacement for all its consumers. Game allocation follows idTech 4.
- [JK2MP](jkx-systems-source-inventory.md) · unresolved · [`G_Alloc`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mem.c#L16) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3SP](jkx-systems-source-inventory.md) · unresolved · [`CGenericParser2::Parse`](../../references/OpenJK/code/game/genericparser2.cpp#L290), [`G_Alloc`](../../references/OpenJK/code/game/g_mem.cpp#L38) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-systems-source-inventory.md) · unresolved · [`G_Alloc`](../../references/OpenJK/codemp/game/g_mem.c#L50) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### systems.frame

tick — Dispatch entity simulation and queued events each frame

- [JK2SP](jkx-systems-source-inventory.md) · native · [`G_RunFrame`](../../references/OpenJK/codeJK2/game/g_main.cpp#L1255), [`G_RunThink`](../../references/OpenJK/codeJK2/game/g_main.cpp#L958) → [`idGameLocal::RunFrame`](../../src/game/Game_local.cpp#L5294). tick implemented. S01 uses simulation milliseconds. No equivalence claimed for every callback order.
- [JK2MP](jkx-systems-source-inventory.md) · unresolved · [`G_RunFrame`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_main.c#L1958), [`G_RunThink`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_main.c#L1929) → unassigned. tick open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-systems-source-inventory.md) · unresolved · [`G_RunFrame`](../../references/OpenJK/code/game/g_main.cpp#L1900), [`G_RunThink`](../../references/OpenJK/code/game/g_main.cpp#L1062) → unassigned. tick open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-systems-source-inventory.md) · unresolved · [`G_RunFrame`](../../references/OpenJK/codemp/game/g_main.c#L2919), [`G_RunThink`](../../references/OpenJK/codemp/game/g_main.c#L2823) → unassigned. tick open. Review the retail caller and variant-specific rules before assigning credit.

#### systems.lifetime

rule — Resolve a deferred reference after slot reuse

- [JK2SP](jkx-systems-source-inventory.md) · native · [`G_Spawn`](../../references/OpenJK/codeJK2/game/g_utils.cpp#L730), [`G_FreeEntity`](../../references/OpenJK/codeJK2/game/g_utils.cpp#L819) → [`idGameLocal::SpawnEntityDef`](../../src/game/Game_local.cpp#L7743). rule implemented. S02. Entity indices can be reused. Retain the spawn identity across a deferred action and validate it before using the target.
- [JK2MP](jkx-systems-source-inventory.md) · unresolved · [`G_Spawn`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L431), [`G_FreeEntity`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L550) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3SP](jkx-systems-source-inventory.md) · unresolved · [`G_Spawn`](../../references/OpenJK/code/game/g_utils.cpp#L772), [`G_FreeEntity`](../../references/OpenJK/code/game/g_utils.cpp#L865) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-systems-source-inventory.md) · unresolved · [`G_Spawn`](../../references/OpenJK/codemp/game/g_utils.c#L808), [`G_FreeEntity`](../../references/OpenJK/codemp/game/g_utils.c#L936) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### systems.save

restore — Restore campaign objects and references · tasks — Preserve all pending script tasks

- [JK2SP](jkx-systems-source-inventory.md) · native · [`WriteLevel`](../../references/OpenJK/codeJK2/game/g_savegame.cpp#L991), [`ReadLevel`](../../references/OpenJK/codeJK2/game/g_savegame.cpp#L1027), [`ICARUS_Init`](../../references/OpenJK/codeJK2/game/g_ICARUS.cpp#L128) → [`idGameLocal::SaveGame`](../../src/game/Game_local.cpp#L1393). restore implemented, tasks open. S04 uses the native object graph. Task-specific restoration needs separate evidence.
- [JK2MP](jkx-systems-source-inventory.md) · N/A. Single-player save restoration is outside the match snapshot protocol.
- [JK3SP](jkx-systems-source-inventory.md) · native · [`WriteLevel`](../../references/OpenJK/code/game/g_savegame.cpp#L1253), [`ReadLevel`](../../references/OpenJK/code/game/g_savegame.cpp#L1290) → [`idGameLocal::SaveGame`](../../src/game/Game_local.cpp#L1393). restore implemented, tasks open. The staged Yavin1b run restored Jaden. Active script task restoration remains open. [restore recorded · 20583a745](jkx-sp-parity.md#academy-camera-and-mixed-actor-qualification)
- [JK3MP](jkx-systems-source-inventory.md) · N/A. Single-player save restoration is outside the match snapshot protocol.

#### systems.station-stop

reschedule — Replace a pending station sound stop without extending the transfer deadline

- [JK2SP](jkx-systems-source-inventory.md) · native · [`TIMER_Set`](../../references/OpenJK/codeJK2/game/G_Timer.cpp#L340), [`TIMER_Done`](../../references/OpenJK/codeJK2/game/G_Timer.cpp#L376) → [`jkxFloorStation::Event_Use`](../../src/game/jkx/entity/FloorStation.cpp#L49). reschedule implemented. S03 maps this named timer use to a posted Q4 event. No credit for other timers.
- [JK2MP](jkx-systems-source-inventory.md) · N/A. The SP named TIMER_Set service is absent in Outcast MP. Station transfer behavior stays in world.shield-station.
- [JK3SP](jkx-systems-source-inventory.md) · unresolved · [`TIMER_Set`](../../references/OpenJK/code/game/G_Timer.cpp#L331), [`TIMER_Done`](../../references/OpenJK/code/game/G_Timer.cpp#L367) → unassigned. reschedule open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-systems-source-inventory.md) · unresolved · [`TIMER_Set`](../../references/OpenJK/codemp/game/g_timer.c#L151), [`TIMER_Done`](../../references/OpenJK/codemp/game/g_timer.c#L187) → unassigned. reschedule open. Review the retail caller and variant-specific rules before assigning credit.

#### systems.travel

inventory — Carry player inventory across campaign travel · transient — Clear transient selections on every transition

- [JK2SP](jkx-systems-source-inventory.md) · native · [`G_WriteSessionData`](../../references/OpenJK/codeJK2/game/g_session.cpp#L217) → [`idPlayer::SavePersistantInfo`](../../src/game/Player.cpp#L4379). inventory implemented, transient open. S05 The native persistent dictionary has a different lifetime from HUD state.
- [JK2MP](jkx-systems-source-inventory.md) · unresolved · [`G_WriteSessionData`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_session.c#L194) → unassigned. inventory open, transient open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-systems-source-inventory.md) · unresolved · [`G_WriteSessionData`](../../references/OpenJK/code/game/g_session.cpp#L233) → unassigned. inventory open, transient open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-systems-source-inventory.md) · unresolved · [`G_WriteSessionData`](../../references/OpenJK/codemp/game/g_session.c#L276) → unassigned. inventory open, transient open. Review the retail caller and variant-specific rules before assigning credit.

### Weapon evidence

[Back to subsystems](#subsystems) · 28 registered

#### weapon.baton

hit — Apply a close strike and timed shock

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_FireStunBaton`](../../references/OpenJK/codeJK2/game/wp_stun_baton.cpp#L32) → [`jkxWeaponFire::FireStunBaton`](../../src/game/jkx/weapon/WeaponFire.cpp#L383). hit implemented. W19 routes NPC and player strikes to one trace. The Kejim Post fixture measured a 1,500 ms shock. [hit recorded · 20583a745](jkx-sp-parity.md#stun-baton)
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireStunBaton`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2497) → unassigned. hit open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireStunBaton`](../../references/OpenJK/code/game/wp_stun_baton.cpp#L30) → unassigned. hit open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireStunBaton`](../../references/OpenJK/codemp/game/g_weapon.c#L3391) → unassigned. hit open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.binoculars

zoom — Toggle optics with the pickup · switch — Reject stale optics after weapon change

- [JK2SP](jkx-weapon-source-inventory.md) · N/A. This check covers MP holdable requests and reconciliation. Campaign inventory uses separate rules.
- [JK2MP](jkx-weapon-source-inventory.md) · specialized · [`ItemUse_Binoculars`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_items.c#L439) → [`jkxMultiplayerPlayer::UseBinoculars`](../../src/game/jkx/mp/Player.cpp#L1645). zoom implemented, switch implemented. Both peers reached 40 degrees. Stale E-11 snapshots no longer reopened the Disruptor view. [zoom recorded, switch recorded · 2553c3136](jkx-mp-parity.md#electrobinoculars-and-weapon-changes)
- [JK3SP](jkx-weapon-source-inventory.md) · N/A. This check covers MP holdable requests and reconciliation. Campaign inventory uses separate rules.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`ItemUse_Binoculars`](../../references/OpenJK/codemp/game/g_items.c#L495) → unassigned. zoom open, switch open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.blaster

profile — Select the E-11 firing profile

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_FireBlaster`](../../references/OpenJK/codeJK2/game/wp_blaster_rifle.cpp#L106), [`WP_FireBlasterMissile`](../../references/OpenJK/codeJK2/game/wp_blaster_rifle.cpp#L36) → [`jkxWeaponE11::FireProfile`](../../src/game/jkx/weapon/WeaponE11.cpp#L8). profile implemented. W09 leaves cadence and ammunition to shared weapon code.
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireBlaster`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L375), [`WP_FireBlasterMissile`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L294) → unassigned. profile open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireBlaster`](../../references/OpenJK/code/game/wp_blaster_rifle.cpp#L115), [`WP_FireBlasterMissile`](../../references/OpenJK/code/game/wp_blaster_rifle.cpp#L35) → unassigned. profile open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireBlaster`](../../references/OpenJK/codemp/game/g_weapon.c#L522), [`WP_FireBlasterMissile`](../../references/OpenJK/codemp/game/g_weapon.c#L430) → unassigned. profile open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.bolt-launch

launch — Launch an ordinary blaster bolt through the projectile system

- [JK2SP](jkx-weapon-source-inventory.md) · native · [`CreateMissile`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L82) → [`jkxBoltProjectile::Launch`](../../src/game/jkx/weapon/BoltProjectile.cpp#L169). launch implemented. W05 delegates flight and collision to Q4. Damage, impact effects and special missiles are separate.
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`CreateMissile`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_missile.c#L275) → unassigned. launch open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`CreateMissile`](../../references/OpenJK/code/game/g_weapon.cpp#L126) → unassigned. launch open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`CreateMissile`](../../references/OpenJK/codemp/game/g_missile.c#L297) → unassigned. launch open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.bowcaster

center — Keep a single bolt on aim yaw · fan — Center the odd volley at five-degree intervals

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_BowcasterMainFire`](../../references/OpenJK/codeJK2/game/wp_bowcaster.cpp#L35), [`WP_BowcasterAltFire`](../../references/OpenJK/codeJK2/game/wp_bowcaster.cpp#L131) → [`jkxWeaponFire::BowcasterDirection`](../../src/game/jkx/weapon/WeaponFire.cpp#L193). center implemented, fan implemented. Five Pit single shots preserved yaw. Three- and five-bolt fans retained their spacing. [center recorded, fan recorded · 20583a745](jkx-sp-parity.md#bowcaster-single-shot-and-volley-spread)
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_BowcasterMainFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L787), [`WP_BowcasterAltFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L763), [`WP_FireBowcaster`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L869) → unassigned. center open, fan open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_BowcasterMainFire`](../../references/OpenJK/code/game/wp_bowcaster.cpp#L34), [`WP_BowcasterAltFire`](../../references/OpenJK/code/game/wp_bowcaster.cpp#L136) → unassigned. center open, fan open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_BowcasterMainFire`](../../references/OpenJK/codemp/game/g_weapon.c#L1028), [`WP_BowcasterAltFire`](../../references/OpenJK/codemp/game/g_weapon.c#L1006), [`WP_FireBowcaster`](../../references/OpenJK/codemp/game/g_weapon.c#L1115) → unassigned. center open, fan open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.bryar

release — Release a charged alternate shot · remote — Present the released shot to an observer

- [JK2SP](jkx-sp-parity.md#bryar-pistol) · specialized · [`WP_FireBryarPistol`](../../references/OpenJK/codeJK2/game/wp_bryar_pistol.cpp#L36) → [`jkxWeaponBryar::FireBryarPistol`](../../src/game/jkx/weapon/WeaponBryar.cpp#L48). release implemented, remote open. W08 separates held charge from impact presentation.
- [JK2MP](jkx-weapon-source-inventory.md) · specialized · [`WP_FireBryarPistol`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L167) → [`jkxWeaponBryar::FireBryarPistol`](../../src/game/jkx/weapon/WeaponBryar.cpp#L48). release implemented, remote open. The server and shooter matched charge release. The Bryar observer pose lacks a diagnostic. [release recorded · 2553c3136](jkx-mp-parity.md#two-client-charged-releases)
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireBryarPistol`](../../references/OpenJK/code/game/wp_blaster_pistol.cpp#L34) → unassigned. release open, remote open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireBryarPistol`](../../references/OpenJK/codemp/game/g_weapon.c#L254) → unassigned. release open, remote open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.charge

rule — Advance charge steps and apply release costs in multiplayer

- [JK2SP](jkx-weapon-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PM_DoChargedWeapons`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2789) → [`jkxMultiplayerPlayer::HoldCharge`](../../src/game/jkx/mp/Player.cpp#L660). rule partial. Charge steps and release costs implemented. All cancellation paths unproven. Server and owner agreed on all three charge starts and releases. Bryar observer playback remains open. [Fixture](../../tools/tests/jkx_mp_prediction.py) [rule recorded · 2553c3136](jkx-mp-parity.md#two-client-charged-releases)
- [JK3SP](jkx-weapon-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`PM_DoChargedWeapons`](../../references/OpenJK/codemp/game/bg_pmove.c#L6006) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### weapon.demp

charge — Pass the charge count to the shot · radius — Match the expanding damage wave

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_DEMP2_AltFire`](../../references/OpenJK/codeJK2/game/wp_demp2.cpp#L196), [`DEMP2_AltRadiusDamage`](../../references/OpenJK/codeJK2/game/wp_demp2.cpp#L88), [`WP_DEMP2_MainFire`](../../references/OpenJK/codeJK2/game/wp_demp2.cpp#L36) → [`jkxWeaponDEMP2::ProcessTrigger`](../../src/game/jkx/weapon/WeaponDEMP2.cpp#L24). charge implemented, radius open. W13 The retail damage formula requires more than a shot-power argument.
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_DEMP2_AltFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1148), [`DEMP2_AltRadiusDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L997), [`WP_DEMP2_MainFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L974), [`DEMP2_AltDetonate`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1122), [`WP_FireDEMP2`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1222) → unassigned. charge open, radius open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_DEMP2_AltFire`](../../references/OpenJK/code/game/wp_demp2.cpp#L197), [`DEMP2_AltRadiusDamage`](../../references/OpenJK/code/game/wp_demp2.cpp#L88), [`WP_DEMP2_MainFire`](../../references/OpenJK/code/game/wp_demp2.cpp#L34) → unassigned. charge open, radius open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_DEMP2_AltFire`](../../references/OpenJK/codemp/game/g_weapon.c#L1419), [`DEMP2_AltRadiusDamage`](../../references/OpenJK/codemp/game/g_weapon.c#L1247), [`WP_DEMP2_MainFire`](../../references/OpenJK/codemp/game/g_weapon.c#L1225), [`DEMP2_AltDetonate`](../../references/OpenJK/codemp/game/g_weapon.c#L1393), [`WP_FireDEMP2`](../../references/OpenJK/codemp/game/g_weapon.c#L1489) → unassigned. charge open, radius open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.depletion

replace — Select an affordable replacement · remote — Keep a deployed remote selectable with zero reserve

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`CG_OutOfAmmoChange`](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L2524), [`CG_CheckAmmo`](../../references/OpenJK/codeJK2/cgame/cg_playerstate.cpp#L39) → [`SelectReplacement`](../../src/game/jkx/weapon/WeaponFire.cpp#L435). replace implemented, remote implemented. W21 The remote exception belongs to selection, independently of actual detonation.
- [JK2MP](jkx-mp-parity.md#empty-weapon-reconciliation) · specialized · [`CG_OutOfAmmoChange`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_weapons.c#L1506), [`CG_CheckAmmo`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_playerstate.c#L17) → [`jkxWeaponFire::OutOfAmmoChange`](../../src/game/jkx/weapon/WeaponFire.cpp#L470). replace implemented, remote implemented. The empty explosive checks selected flechette. The pack run also switched back with no ammo. [replace recorded · 2553c3136](jkx-mp-parity.md#empty-weapon-reconciliation) [remote recorded · 2553c3136](jkx-mp-parity.md#empty-detpack-selection-and-player-contact)
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`CG_OutOfAmmoChange`](../../references/OpenJK/code/cgame/cg_weapons.cpp#L2670), [`CG_CheckAmmo`](../../references/OpenJK/code/cgame/cg_playerstate.cpp#L42) → unassigned. replace open, remote open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`CG_OutOfAmmoChange`](../../references/OpenJK/codemp/cgame/cg_weapons.c#L1763), [`CG_CheckAmmo`](../../references/OpenJK/codemp/cgame/cg_playerstate.c#L38) → unassigned. replace open, remote open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.detpack

mount — Attach a charge · remote — Detonate owned charges on alternate fire

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_DropDetPack`](../../references/OpenJK/codeJK2/game/wp_det_pack.cpp#L63), [`WP_FireDetPack`](../../references/OpenJK/codeJK2/game/wp_det_pack.cpp#L108), [`charge_stick`](../../references/OpenJK/codeJK2/game/wp_det_pack.cpp#L36) → [`jkxWeaponDetPack::ProcessTrigger`](../../src/game/jkx/weapon/WeaponDetPack.cpp#L37). mount implemented, remote implemented. W18 routes alternate input to already placed projectiles.
- [JK2MP](jkx-weapon-source-inventory.md) · specialized · [`WP_DropDetPack`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2407), [`charge_stick`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2185), [`DetPackBlow`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2267), [`drop_charge`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2306), [`BlowDetpacks`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2378) → [`jkxDeployedCharge::Launch`](../../src/game/jkx/weapon/DeployedCharge.cpp#L79). mount implemented, remote implemented. The later fixture closed the arming delay. The five-pack run confirmed one server detonation and one observer cue at zero reserve. [mount recorded · 2553c3136](jkx-mp-parity.md#deployment-reconciliation) [remote recorded · 2553c3136](jkx-mp-parity.md#empty-detpack-selection-and-player-contact)
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_DropDetPack`](../../references/OpenJK/code/game/wp_det_pack.cpp#L61), [`WP_FireDetPack`](../../references/OpenJK/code/game/wp_det_pack.cpp#L107), [`charge_stick`](../../references/OpenJK/code/game/wp_det_pack.cpp#L34) → unassigned. mount open, remote open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_DropDetPack`](../../references/OpenJK/codemp/game/g_weapon.c#L2994), [`charge_stick`](../../references/OpenJK/codemp/game/g_weapon.c#L2728), [`DetPackBlow`](../../references/OpenJK/codemp/game/g_weapon.c#L2835), [`drop_charge`](../../references/OpenJK/codemp/game/g_weapon.c#L2877), [`BlowDetpacks`](../../references/OpenJK/codemp/game/g_weapon.c#L2946) → unassigned. mount open, remote open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.disruptor

release — Release scoped charge into native hitscan · penetration — Match penetration through all target types

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_DisruptorAltFire`](../../references/OpenJK/codeJK2/game/wp_disruptor.cpp#L167), [`WP_DisruptorMainFire`](../../references/OpenJK/codeJK2/game/wp_disruptor.cpp#L57) → [`jkxWeaponDisruptor::DisruptorAltFire`](../../src/game/jkx/weapon/WeaponDisruptor.cpp#L58). release implemented, penetration partial. W10 prepares penetration separately from beam rendering.
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_DisruptorAltFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L522), [`WP_DisruptorMainFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L407), [`WP_FireDisruptor`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L736) → unassigned. release open, penetration open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_DisruptorAltFire`](../../references/OpenJK/code/game/wp_disruptor.cpp#L146), [`WP_DisruptorMainFire`](../../references/OpenJK/code/game/wp_disruptor.cpp#L34) → unassigned. release open, penetration open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_DisruptorAltFire`](../../references/OpenJK/codemp/game/g_weapon.c#L712), [`WP_DisruptorMainFire`](../../references/OpenJK/codemp/game/g_weapon.c#L553), [`WP_FireDisruptor`](../../references/OpenJK/codemp/game/g_weapon.c#L973) → unassigned. release open, penetration open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.flechette

pellets — Fire six primary pellets · grenades — Launch two alternate grenades

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_FlechetteMainFire`](../../references/OpenJK/codeJK2/game/wp_flechette.cpp#L36), [`WP_FlechetteAltFire`](../../references/OpenJK/codeJK2/game/wp_flechette.cpp#L253) → [`jkxWeaponFlechette::FireProfile`](../../src/game/jkx/weapon/WeaponFlechette.cpp#L11). pellets implemented, grenades implemented. W14 Projectile divergence and bounce handling remain separate.
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FlechetteMainFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1246), [`WP_FlechetteAltFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1429), [`WP_CreateFlechetteBouncyThing`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1387), [`WP_FireFlechette`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1453) → unassigned. pellets open, grenades open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FlechetteMainFire`](../../references/OpenJK/code/game/wp_flechette.cpp#L34), [`WP_FlechetteAltFire`](../../references/OpenJK/code/game/wp_flechette.cpp#L253) → unassigned. pellets open, grenades open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FlechetteMainFire`](../../references/OpenJK/codemp/game/g_weapon.c#L1513), [`WP_FlechetteAltFire`](../../references/OpenJK/codemp/game/g_weapon.c#L1685), [`WP_CreateFlechetteBouncyThing`](../../references/OpenJK/codemp/game/g_weapon.c#L1643), [`WP_FireFlechette`](../../references/OpenJK/codemp/game/g_weapon.c#L1709) → unassigned. pellets open, grenades open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.medpac

injured — Consume one pickup and cap health · reject — Retain at full health and reject empty use

- [JK2SP](jkx-weapon-source-inventory.md) · N/A. This check covers MP holdable requests and reconciliation. Campaign inventory uses separate rules.
- [JK2MP](jkx-weapon-source-inventory.md) · specialized · [`ItemUse_MedPack`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_items.c#L1072) → [`jkxMultiplayerPlayer::UseMedPack`](../../src/game/jkx/mp/Player.cpp#L1694). injured implemented, reject implemented. Two clients restored 19 or 20 HP. Full and empty requests had no effect. [injured recorded, reject recorded · 2553c3136](jkx-mp-parity.md#medpac-possession-and-consumption)
- [JK3SP](jkx-weapon-source-inventory.md) · N/A. This check covers MP holdable requests and reconciliation. Campaign inventory uses separate rules.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`ItemUse_MedPack`](../../references/OpenJK/codemp/game/g_items.c#L1196) → unassigned. injured open, reject open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.mine

arm — Mount and arm a planted mine · limit — Retire the oldest mine on the eleventh placement

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_PlaceLaserTrap`](../../references/OpenJK/codeJK2/game/wp_trip_mine.cpp#L282), [`WP_RemoveOldTraps`](../../references/OpenJK/codeJK2/game/wp_trip_mine.cpp#L220), [`laserTrapThink`](../../references/OpenJK/codeJK2/game/wp_trip_mine.cpp#L134), [`WP_prox_mine_think`](../../references/OpenJK/codeJK2/game/wp_trip_mine.cpp#L85) → [`jkxDeployedCharge::Launch`](../../src/game/jkx/weapon/DeployedCharge.cpp#L79). arm implemented, limit implemented. W17 separates the thrower limit from the beam and proximity tests.
- [JK2MP](jkx-weapon-source-inventory.md) · specialized · [`WP_PlaceLaserTrap`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2073), [`laserTrapThink`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1923), [`laserTrapExplode`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1842), [`laserTrapDelayedExplode`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1882), [`touchLaserTrap`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1897), [`laserTrapStick`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1958), [`TrapThink`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2010), [`CreateLaserTrap`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2017) → [`jkxDeployedCharge::Launch`](../../src/game/jkx/weapon/DeployedCharge.cpp#L79). arm implemented, limit open. The later deployment fixture aligned deadlines, origins and axes across three participants. [arm recorded · 2553c3136](jkx-mp-parity.md#deployment-reconciliation)
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_PlaceLaserTrap`](../../references/OpenJK/code/game/wp_trip_mine.cpp#L281), [`WP_RemoveOldTraps`](../../references/OpenJK/code/game/wp_trip_mine.cpp#L219), [`laserTrapThink`](../../references/OpenJK/code/game/wp_trip_mine.cpp#L132), [`WP_prox_mine_think`](../../references/OpenJK/code/game/wp_trip_mine.cpp#L83) → unassigned. arm open, limit open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_PlaceLaserTrap`](../../references/OpenJK/codemp/game/g_weapon.c#L2616), [`laserTrapThink`](../../references/OpenJK/codemp/game/g_weapon.c#L2450), [`laserTrapExplode`](../../references/OpenJK/codemp/game/g_weapon.c#L2327), [`laserTrapDelayedExplode`](../../references/OpenJK/codemp/game/g_weapon.c#L2365), [`touchLaserTrap`](../../references/OpenJK/codemp/game/g_weapon.c#L2379), [`laserTrapStick`](../../references/OpenJK/codemp/game/g_weapon.c#L2485), [`TrapThink`](../../references/OpenJK/codemp/game/g_weapon.c#L2554), [`CreateLaserTrap`](../../references/OpenJK/codemp/game/g_weapon.c#L2560) → unassigned. arm open, limit open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.missile-impact

rule — Resolve an impact along a moving missile path

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`G_MissileImpact`](../../references/OpenJK/codeJK2/game/g_missile.cpp#L550), [`WP_Explode`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L141), [`G_RunMissile`](../../references/OpenJK/codeJK2/game/g_missile.cpp#L1166), [`G_ExplodeMissile`](../../references/OpenJK/codeJK2/game/g_missile.cpp#L773) → [`idProjectile::Collide`](../../src/game/Projectile.cpp#L952). rule open. M140. Compare collision, redirection and explosion order.
- [JK2MP](jkx-saber-source-inventory.md) · unresolved · [`G_MissileImpact`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_missile.c#L314), [`G_RunMissile`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_missile.c#L590), [`G_ExplodeMissile`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_missile.c#L200) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`G_MissileImpact`](../../references/OpenJK/code/game/g_missile.cpp#L635), [`WP_Explode`](../../references/OpenJK/code/game/g_weapon.cpp#L185), [`G_RunMissile`](../../references/OpenJK/code/game/g_missile.cpp#L1285), [`G_ExplodeMissile`](../../references/OpenJK/code/game/g_missile.cpp#L872) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`G_MissileImpact`](../../references/OpenJK/codemp/game/g_missile.c#L362), [`WP_Explode`](../../references/OpenJK/codemp/game/g_weapon.c#L347), [`G_RunMissile`](../../references/OpenJK/codemp/game/g_missile.c#L815), [`G_ExplodeMissile`](../../references/OpenJK/codemp/game/g_missile.c#L221) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### weapon.mounted-fx

rule — Track mounted projectile effects independently of the vehicle muzzle

- [JK2SP](jkx-weapon-source-inventory.md) · unresolved · [`FX_ATSTMainProjectileThink`](../../references/OpenJK/codeJK2/cgame/FX_ATSTMain.cpp#L35), [`FX_EmplacedProjectileThink`](../../references/OpenJK/codeJK2/cgame/FX_Emplaced.cpp#L35) → [`rvVehicleController::Drive`](../../src/game/vehicle/VehicleController.cpp#L50). rule open. WX03. A mounted gun can derive its muzzle from the Q4 vehicle. This does not supply a playable AT-ST or its separate side weapons.
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireEmplacedMissile`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L331) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`FX_ATSTMainProjectileThink`](../../references/OpenJK/code/cgame/FX_ATSTMain.cpp#L36), [`FX_EmplacedProjectileThink`](../../references/OpenJK/code/cgame/FX_Emplaced.cpp#L36) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireEmplacedMissile`](../../references/OpenJK/codemp/game/g_weapon.c#L493) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### weapon.muzzle

socket — Resolve the equipped muzzle in world space · clear — Move obstructed shot starts back toward the shooter

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`CalcMuzzlePoint`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L372), [`WP_TraceSetStart`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L48) → [`jkxNPC::GetAttachedMuzzle`](../../src/game/jkx/ai/NPC_Weapon.cpp#L684). socket implemented, clear implemented. W04 Model attachment lookup and launch clearance are independent.
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`CalcMuzzlePoint`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2636), [`WP_TraceSetStart`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1330) → unassigned. socket open, clear open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`CalcMuzzlePoint`](../../references/OpenJK/code/game/g_weapon.cpp#L449), [`WP_TraceSetStart`](../../references/OpenJK/code/game/g_weapon.cpp#L91) → unassigned. socket open, clear open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`CalcMuzzlePoint`](../../references/OpenJK/codemp/game/g_weapon.c#L3639), [`WP_TraceSetStart`](../../references/OpenJK/codemp/game/g_weapon.c#L1592) → unassigned. socket open, clear open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.npc-fire

profile — Share the attack profile with NPC shooters

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`FireWeapon`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L470), [`NPC_AimAdjust`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L2923), [`WeaponThink`](../../references/OpenJK/codeJK2/game/NPC_combat.cpp#L976) → [`jkxNPC::AttackRanged`](../../src/game/jkx/ai/NPC_Weapon.cpp#L198). profile implemented. W03 The SDK attack entry remains separate from player input.
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`FireWeapon`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2710) → unassigned. profile open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`FireWeapon`](../../references/OpenJK/code/game/g_weapon.cpp#L1187), [`NPC_AimAdjust`](../../references/OpenJK/code/game/NPC_combat.cpp#L3218), [`WeaponThink`](../../references/OpenJK/code/game/NPC_combat.cpp#L1188) → unassigned. profile open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`FireWeapon`](../../references/OpenJK/codemp/game/g_weapon.c#L4491), [`NPC_AimAdjust`](../../references/OpenJK/codemp/game/NPC_combat.c#L3058), [`WeaponThink`](../../references/OpenJK/codemp/game/NPC_combat.c#L1052) → unassigned. profile open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.pickup

grant — Map a weapon pickup to the inventory ammo class

- [JK2SP](jkx-weapon-source-inventory.md) · native · [`Pickup_Weapon`](../../references/OpenJK/codeJK2/game/g_items.cpp#L252), [`Add_Ammo2`](../../references/OpenJK/codeJK2/game/g_items.cpp#L132) → [`jkxArsenalPickup::GiveToPlayer`](../../src/game/jkx/weapon/ArsenalPickup.cpp#L25). grant implemented. W20 The runtime inventory uses native slots rather than retail enum ordinals.
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`Pickup_Weapon`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_items.c#L1219) → unassigned. grant open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`Pickup_Weapon`](../../references/OpenJK/code/game/g_items.cpp#L449), [`Add_Ammo2`](../../references/OpenJK/code/game/g_items.cpp#L138) → unassigned. grant open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`Pickup_Weapon`](../../references/OpenJK/codemp/game/g_items.c#L2215) → unassigned. grant open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.repeater

mode — Select the firing profile · arc — Apply the alternate launch component

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_RepeaterMainFire`](../../references/OpenJK/codeJK2/game/wp_repeater.cpp#L36), [`WP_RepeaterAltFire`](../../references/OpenJK/codeJK2/game/wp_repeater.cpp#L84) → [`jkxWeaponRepeater::FireProfile`](../../src/game/jkx/weapon/WeaponRepeater.cpp#L11). mode implemented, arc implemented. W12 The profile and projectile finalization own separate decisions.
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_RepeaterMainFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L893), [`WP_RepeaterAltFire`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L913), [`WP_FireRepeater`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L941) → unassigned. mode open, arc open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_RepeaterMainFire`](../../references/OpenJK/code/game/wp_repeater.cpp#L34), [`WP_RepeaterAltFire`](../../references/OpenJK/code/game/wp_repeater.cpp#L84) → unassigned. mode open, arc open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_RepeaterMainFire`](../../references/OpenJK/codemp/game/g_weapon.c#L1139), [`WP_RepeaterAltFire`](../../references/OpenJK/codemp/game/g_weapon.c#L1159), [`WP_FireRepeater`](../../references/OpenJK/codemp/game/g_weapon.c#L1193) → unassigned. mode open, arc open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.rocket

lock — Acquire a guided target · release — Launch on release using the acquired target

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_FireRocket`](../../references/OpenJK/codeJK2/game/wp_rocket_launcher.cpp#L142), [`rocketThink`](../../references/OpenJK/codeJK2/game/wp_rocket_launcher.cpp#L36) → [`jkxWeaponRocket::UpdateLock`](../../src/game/jkx/weapon/WeaponRocket.cpp#L48). lock implemented, release implemented. W15 The native guided projectile receives the selected target.
- [JK2MP](jkx-mp-parity.md#rocket-prediction-and-the-model-offset) · specialized · [`WP_FireRocket`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1573), [`rocketThink`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1478) → [`jkxWeaponRocket::UpdateLock`](../../src/game/jkx/weapon/WeaponRocket.cpp#L48). lock implemented, release implemented. At 320, 672 and 1648 ms the fixture distinguished no feedback, feedback alone and guidance. Each release launched once. [lock recorded, release recorded · 2553c3136](jkx-mp-parity.md#rocket-prediction-and-the-model-offset)
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireRocket`](../../references/OpenJK/code/game/wp_rocket_launcher.cpp#L173), [`rocketThink`](../../references/OpenJK/code/game/wp_rocket_launcher.cpp#L34) → unassigned. lock open, release open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireRocket`](../../references/OpenJK/codemp/game/g_weapon.c#L1909), [`rocketThink`](../../references/OpenJK/codemp/game/g_weapon.c#L1734) → unassigned. lock open, release open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.seeker

rule — Update the personal seeker independently of a placed sentry

- [JK2SP](jkx-weapon-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · exclusive · [`SeekerDroneUpdate`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L4002) → unassigned. rule missing. Sentry deployable does not provide a player-following seeker.
- [JK3SP](jkx-weapon-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`SeekerDroneUpdate`](../../references/OpenJK/codemp/game/w_force.c#L4572) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### weapon.sentry

spawn — Deploy a single authoritative sentry · repeat — Refuse duplicate placement without losing the pickup

- [JK2SP](jkx-weapon-source-inventory.md) · N/A. This check covers MP holdable requests and reconciliation. Campaign inventory uses separate rules.
- [JK2MP](jkx-weapon-source-inventory.md) · specialized · [`ItemUse_Sentry`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_items.c#L982) → [`jkxMultiplayerPlayer::UseSentry`](../../src/game/jkx/mp/Player.cpp#L1613). spawn implemented, repeat implemented. All peers saw entity 46. Only the server fired. [spawn recorded, repeat recorded · 2553c3136](jkx-mp-parity.md#personal-sentry-deployment-and-reconciliation)
- [JK3SP](jkx-weapon-source-inventory.md) · N/A. This check covers MP holdable requests and reconciliation. Campaign inventory uses separate rules.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`ItemUse_Sentry`](../../references/OpenJK/codemp/game/g_items.c#L1050) → unassigned. spawn open, repeat open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.switch

select — Lower and raise on a requested switch · windows — Match exact interrupt and timing windows

- [JK2SP](jkx-weapon-source-inventory.md) · unresolved · [`PM_BeginWeaponChange`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5508), [`PM_FinishWeaponChange`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L5596) → unassigned. select open, windows open. Review the retail caller and variant-specific rules before assigning credit.
- [JK2MP](jkx-mp-parity.md#ranged-switches-and-projectile-authority) · native · [`PM_BeginWeaponChange`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2729), [`PM_FinishWeaponChange`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L2761) → [`idPlayer::ScheduleWeaponSwitch`](../../src/game/Player.cpp#L8101). select implemented, windows open. The server and client matched reserves across seven weapons. The SDK owns lowering and raising. [select recorded · 2553c3136](jkx-mp-parity.md#ranged-switches-and-projectile-authority)
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`PM_BeginWeaponChange`](../../references/OpenJK/code/game/bg_pmove.cpp#L8881), [`PM_FinishWeaponChange`](../../references/OpenJK/code/game/bg_pmove.cpp#L8963) → unassigned. select open, windows open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`PM_BeginWeaponChange`](../../references/OpenJK/codemp/game/bg_pmove.c#L5798), [`PM_FinishWeaponChange`](../../references/OpenJK/codemp/game/bg_pmove.c#L5833) → unassigned. select open, windows open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.terminal-fx

rule — Choose terminal effects for explosives and instant hits

- [JK2SP](jkx-weapon-source-inventory.md) · unresolved · [`FX_FlechetteWeaponHitWall`](../../references/OpenJK/codeJK2/cgame/FX_Flechette.cpp#L54), [`FX_RocketHitWall`](../../references/OpenJK/codeJK2/cgame/FX_RocketLauncher.cpp#L53), [`FX_DEMP2_AltDetonate`](../../references/OpenJK/codeJK2/cgame/FX_DEMP2.cpp#L91), [`FX_DisruptorAltShot`](../../references/OpenJK/codeJK2/cgame/FX_Disruptor.cpp#L52) → [`idProjectile::Explode`](../../src/game/Projectile.cpp#L2111). rule open. WX02. Separate native owners for detonations and instant shots. These are execution boundaries only. In particular, a direct hit does not verify the alt detonation wave or beam lifetime.
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`FX_FlechetteWeaponHitWall`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_flechette.c#L28), [`FX_RocketHitWall`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_rocketlauncher.c#L29), [`FX_DEMP2_AltDetonate`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_demp2.c#L240), [`FX_DisruptorAltShot`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/fx_disruptor.c#L41) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`FX_FlechetteWeaponHitWall`](../../references/OpenJK/code/cgame/FX_Flechette.cpp#L55), [`FX_RocketHitWall`](../../references/OpenJK/code/cgame/FX_RocketLauncher.cpp#L53), [`FX_DEMP2_AltDetonate`](../../references/OpenJK/code/cgame/FX_DEMP2.cpp#L92), [`FX_DisruptorAltShot`](../../references/OpenJK/code/cgame/FX_Disruptor.cpp#L53) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`FX_FlechetteWeaponHitWall`](../../references/OpenJK/codemp/cgame/fx_flechette.c#L50), [`FX_RocketHitWall`](../../references/OpenJK/codemp/cgame/fx_rocketlauncher.c#L51), [`FX_DEMP2_AltDetonate`](../../references/OpenJK/codemp/cgame/fx_demp2.c#L262), [`FX_DisruptorAltShot`](../../references/OpenJK/codemp/cgame/fx_disruptor.c#L63) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### weapon.thermal

warning — Delay the warning and timed explosion · impact — Detonate the impact throw without a timed warning

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`WP_FireThermalDetonator`](../../references/OpenJK/codeJK2/game/wp_thermal.cpp#L269), [`WP_ThermalThink`](../../references/OpenJK/codeJK2/game/wp_thermal.cpp#L218), [`thermalDetonatorExplode`](../../references/OpenJK/codeJK2/game/wp_thermal.cpp#L36) → [`jkxThermalProjectile::ThermalThink`](../../src/game/jkx/weapon/ThermalProjectile.cpp#L48). warning implemented, impact implemented. Pit timed throws warned after 4,320 ms. Alternate throws detonated on impact. [warning recorded, impact recorded · 20583a745](jkx-sp-parity.md#thermal-detonator-projectile)
- [JK2MP](jkx-weapon-source-inventory.md) · specialized · [`WP_FireThermalDetonator`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1730), [`thermalDetonatorExplode`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1679), [`thermalThinkStandard`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L1716) → [`jkxThermalProjectile::Explode`](../../src/game/jkx/weapon/ThermalProjectile.cpp#L90). warning implemented, impact implemented. The timed throw warned at 3,008 ms and exploded at 3,520 ms. The impact throw ended after 544 ms. [warning recorded, impact recorded · 2553c3136](jkx-mp-parity.md#jk2mp-thermal-timing-and-terminal-snapshots)
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireThermalDetonator`](../../references/OpenJK/code/game/wp_thermal.cpp#L299), [`WP_ThermalThink`](../../references/OpenJK/code/game/wp_thermal.cpp#L227), [`thermalDetonatorExplode`](../../references/OpenJK/code/game/wp_thermal.cpp#L34) → unassigned. warning open, impact open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`WP_FireThermalDetonator`](../../references/OpenJK/codemp/game/g_weapon.c#L2069), [`thermalDetonatorExplode`](../../references/OpenJK/codemp/game/g_weapon.c#L2019), [`thermalThinkStandard`](../../references/OpenJK/codemp/game/g_weapon.c#L2055) → unassigned. warning open, impact open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.trigger

poll — Read firing input and respect the weapon deadline · restrictions — Match all mode and holdable restrictions

- [JK2SP](jkx-weapon-source-inventory.md) · specialized · [`PM_Weapon`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L7956) → [`jkxWeapon::State_Idle`](../../src/game/jkx/weapon/Weapon.cpp#L111). poll implemented, restrictions open. W02 Weapon states can specialize the shared firing loop.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PM_Weapon`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L3149) → [`idPlayer::Weapon_Combat`](../../src/game/Player.cpp#L8806). poll implemented, restrictions partial. Existing weapons consume input. Mode gates and remaining holdables are partial.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`PM_Weapon`](../../references/OpenJK/code/game/bg_pmove.cpp#L13327) → unassigned. poll open, restrictions open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`PM_Weapon`](../../references/OpenJK/codemp/game/bg_pmove.c#L6660) → unassigned. poll open, restrictions open. Review the retail caller and variant-specific rules before assigning credit.

#### weapon.usability

rule — Check inventory and clearance before deploying an item in multiplayer

- [JK2SP](jkx-weapon-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`PM_ItemUsable`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L3034) → [`jkxMultiplayerPlayer::UseSentry`](../../src/game/jkx/mp/Player.cpp#L1613). rule partial. Sentry clearance, medpack and binocular gates exist. Seeker and shield checks outstanding.
- [JK3SP](jkx-weapon-source-inventory.md) · N/A. This outcome belongs to multiplayer sessions.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`PM_ItemUsable`](../../references/OpenJK/codemp/game/bg_pmove.c#L6265) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

### World evidence

[Back to subsystems](#subsystems) · 19 registered

#### world.activate

targets — Forward the original activator to named targets

- [JK2SP](jkx-world-source-inventory.md) · native · [`G_UseTargets`](../../references/OpenJK/codeJK2/game/g_utils.cpp#L590) → [`idEntity::ActivateNamedTargets`](../../src/game/jkx/sp/script/AffectEvents.inl#L136). targets implemented. E02 handles named activation separately from touch filtering.
- [JK2MP](jkx-world-source-inventory.md) · unresolved · [`G_UseTargets`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_utils.c#L299) → unassigned. targets open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-world-source-inventory.md) · unresolved · [`G_UseTargets`](../../references/OpenJK/code/game/g_utils.cpp#L659) → unassigned. targets open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-world-source-inventory.md) · unresolved · [`G_UseTargets`](../../references/OpenJK/codemp/game/g_utils.c#L618) → unassigned. targets open. Review the retail caller and variant-specific rules before assigning credit.

#### world.ammo-station

rule — Distribute one ammo packet among eligible pools

- [JK2SP](jkx-world-source-inventory.md) · unresolved · [`ammo_power_converter_use`](../../references/OpenJK/codeJK2/game/g_misc.cpp#L2031) → [`jkxFloorStation::Event_Use`](../../src/game/jkx/entity/FloorStation.cpp#L49). rule open. E04. A four-unit transfer can replenish three pools. Check the individual caps.
- [JK2MP](jkx-world-source-inventory.md) · unresolved · [`ammo_power_converter_use`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_misc.c#L945) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3SP](jkx-world-source-inventory.md) · unresolved · [`ammo_power_converter_use`](../../references/OpenJK/code/game/g_misc.cpp#L2377) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-world-source-inventory.md) · unresolved · [`ammo_power_converter_use`](../../references/OpenJK/codemp/game/g_misc.c#L1804) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### world.battery

rule — Reject a full battery and clamp a successful pickup

- [JK2SP](jkx-systems-source-inventory.md) · specialized · [`G_SpawnItem`](../../references/OpenJK/codeJK2/game/g_items.cpp#L1028), [`Pickup_Battery`](../../references/OpenJK/codeJK2/game/g_items.cpp#L228) → [`idItem::Spawn`](../../src/game/Item.cpp#L685). rule implemented. SX03. For cargo_battery and rack_energy variants, a missing usable trace hull selects a 15-unit pickup radius. A full JKX battery rejects pickup. Otherwise charge caps at 2500 and the HUD deadline advances 3000 ms. Source review only.
- [JK2MP](jkx-systems-source-inventory.md) · N/A. This outcome concerns campaign actors or script state.
- [JK3SP](jkx-systems-source-inventory.md) · unresolved · [`G_SpawnItem`](../../references/OpenJK/code/game/g_items.cpp#L1354), [`Pickup_Battery`](../../references/OpenJK/code/game/g_items.cpp#L234) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-systems-source-inventory.md) · N/A. This outcome concerns campaign actors or script state.

#### world.beam

clock — Keep emission timing independent of beam visibility

- [JK2SP](jkx-world-source-inventory.md) · specialized · [`fx_target_beam_fire`](../../references/OpenJK/codeJK2/game/g_fx.cpp#L563), [`fx_target_beam_use`](../../references/OpenJK/codeJK2/game/g_fx.cpp#L641) → [`jkxFixedBeam::Think`](../../src/game/jkx/entity/FixedBeam.cpp#L55). clock implemented. E06 Next fire and visibility deadlines use simulation time.
- [JK2MP](jkx-world-source-inventory.md) · N/A. This campaign entity has no corresponding Outcast MP dispatch.
- [JK3SP](jkx-world-source-inventory.md) · unresolved · [`fx_target_beam_fire`](../../references/OpenJK/code/game/g_fx.cpp#L1011), [`fx_target_beam_use`](../../references/OpenJK/code/game/g_fx.cpp#L1091) → unassigned. clock open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-world-source-inventory.md) · N/A. The scoped campaign interaction is outside the Academy multiplayer match interface.

#### world.binary-mover

reverse — Allow mover state to reverse travel · wait — Respect the waiting state

- [JK2SP](jkx-world-source-inventory.md) · native · [`Use_BinaryMover`](../../references/OpenJK/codeJK2/game/g_mover.cpp#L949), [`SP_func_door`](../../references/OpenJK/codeJK2/game/g_mover.cpp#L1424) → [`idMover_Binary::Use_BinaryMover`](../../src/game/Mover.cpp#L4131). reverse implemented, wait implemented. E03 delegates movement and collision to Q4.
- [JK2MP](jkx-world-source-inventory.md) · unresolved · [`Use_BinaryMover`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mover.c#L563), [`SP_func_door`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mover.c#L906) → unassigned. reverse open, wait open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-world-source-inventory.md) · unresolved · [`Use_BinaryMover`](../../references/OpenJK/code/game/g_mover.cpp#L957), [`SP_func_door`](../../references/OpenJK/code/game/g_mover.cpp#L1446) → unassigned. reverse open, wait open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-world-source-inventory.md) · unresolved · [`Use_BinaryMover`](../../references/OpenJK/codemp/game/g_mover.c#L893), [`SP_func_door`](../../references/OpenJK/codemp/game/g_mover.c#L1414) → unassigned. reverse open, wait open. Review the retail caller and variant-specific rules before assigning credit.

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

- [JK2SP](jkx-world-source-inventory.md) · specialized · [`emplaced_gun_use`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L746), [`RunEmplacedWeapon`](../../references/OpenJK/codeJK2/game/g_active.cpp#L1779), [`ExitEmplacedWeapon`](../../references/OpenJK/codeJK2/game/g_active.cpp#L1681) → [`jkxEmplaced::AddDriver`](../../src/game/jkx/vehicle/Emplaced.cpp#L56). mount implemented, control implemented. E07 This row covers gun mounting, not a fully playable vehicle roster.
- [JK2MP](jkx-world-source-inventory.md) · unresolved · [`emplaced_gun_use`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_weapon.c#L2910) → unassigned. mount open, control open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-world-source-inventory.md) · unresolved · [`emplaced_gun_use`](../../references/OpenJK/code/game/g_emplaced.cpp#L517), [`RunEmplacedWeapon`](../../references/OpenJK/code/game/g_emplaced.cpp#L1086), [`ExitEmplacedWeapon`](../../references/OpenJK/code/game/g_emplaced.cpp#L893) → unassigned. mount open, control open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-world-source-inventory.md) · unresolved · [`emplaced_gun_use`](../../references/OpenJK/codemp/game/g_weapon.c#L4740) → unassigned. mount open, control open. Review the retail caller and variant-specific rules before assigning credit.

#### world.goodie-key

rule — Grant a goodie key

- [JK2SP](jkx-world-source-inventory.md) · unresolved · [`INV_GoodieKeyGive`](../../references/OpenJK/codeJK2/game/g_inventory.cpp#L34) → unassigned. rule open. E08. Security panel checks alone do not establish this inventory grant.
- [JK2MP](jkx-world-source-inventory.md) · N/A. This outcome concerns campaign actors or script state.
- [JK3SP](jkx-world-source-inventory.md) · unresolved · [`INV_GoodieKeyGive`](../../references/OpenJK/code/game/g_inventory.cpp#L31) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-world-source-inventory.md) · N/A. This outcome concerns campaign actors or script state.

#### world.loose-object

rule — Transfer a detached part into world motion

- [JK2SP](jkx-world-source-inventory.md) · native · [`G_RunObject`](../../references/OpenJK/codeJK2/game/g_object.cpp#L93), [`G_BounceObject`](../../references/OpenJK/codeJK2/game/g_object.cpp#L37) → [`jkxSeveredLimb::Capture`](../../src/game/jkx/entity/SeveredLimb.cpp#L211). rule partial. E11. Native equivalent for detached parts only. A spawned limb uses Q4 physics. This says nothing about scripted object trajectories or the full retail object roster.
- [JK2MP](jkx-world-source-inventory.md) · unresolved · [`G_RunObject`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_object.c#L161), [`G_BounceObject`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_object.c#L103) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3SP](jkx-world-source-inventory.md) · unresolved · [`G_RunObject`](../../references/OpenJK/code/game/g_object.cpp#L91), [`G_BounceObject`](../../references/OpenJK/code/game/g_object.cpp#L36) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-world-source-inventory.md) · unresolved · [`G_RunObject`](../../references/OpenJK/codemp/game/g_object.c#L94), [`G_BounceObject`](../../references/OpenJK/codemp/game/g_object.c#L36) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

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

#### world.spawn

rule — Resolve the entity class independently of the source index

- [JK2SP](jkx-world-source-inventory.md) · native · [`G_SpawnGEntityFromSpawnVars`](../../references/OpenJK/codeJK2/game/g_spawn.cpp#L915) → [`idGameLocal::SpawnEntityDef`](../../src/game/Game_local.cpp#L7743). rule implemented. E01. Retail classname dispatch becomes a converted entityDef and Q4 spawnclass. q3_source_entity is a source index, never a live entity slot.
- [JK2MP](jkx-world-source-inventory.md) · unresolved · [`G_SpawnGEntityFromSpawnVars`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_spawn.c#L419) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3SP](jkx-world-source-inventory.md) · unresolved · [`G_SpawnGEntityFromSpawnVars`](../../references/OpenJK/code/game/g_spawn.cpp#L1086) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-world-source-inventory.md) · unresolved · [`G_SpawnGEntityFromSpawnVars`](../../references/OpenJK/codemp/game/g_spawn.c#L889) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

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

#### world.turret-death

rule — Stop tracking and firing on destruction

- [JK2SP](jkx-npc-source-inventory.md) · unresolved · [`turret_die`](../../references/OpenJK/codeJK2/game/g_turret.cpp#L59) → [`jkxCeilingTurret::Killed`](../../src/game/jkx/ai/CeilingTurret.cpp#L429). rule open. N25. The death callback is separate from target acquisition.
- [JK2MP](jkx-npc-source-inventory.md) · unresolved · [`turret_die`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_items.c#L908) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`turret_die`](../../references/OpenJK/code/game/g_turret.cpp#L71) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`turret_die`](../../references/OpenJK/codemp/game/g_items.c#L963) → unassigned. rule open. Compare the variant's caller, decision and result before assigning credit.

#### world.usable

use — Apply the authored cooldown · occupied — Retry solid restoration while occupied

- [JK2SP](jkx-world-source-inventory.md) · specialized · [`func_usable_use`](../../references/OpenJK/codeJK2/game/g_usable.cpp#L96), [`func_wait_return_solid`](../../references/OpenJK/codeJK2/game/g_usable.cpp#L32) → [`idStaticEntity::Event_Activate`](../../src/game/Misc.cpp#L2717). use implemented, occupied open. E10 The retry clock and use cooldown are distinct.
- [JK2MP](jkx-world-source-inventory.md) · unresolved · [`func_usable_use`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mover.c#L2008), [`func_wait_return_solid`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_mover.c#L1969) → unassigned. use open, occupied open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-world-source-inventory.md) · unresolved · [`func_usable_use`](../../references/OpenJK/code/game/g_usable.cpp#L94), [`func_wait_return_solid`](../../references/OpenJK/code/game/g_usable.cpp#L29) → unassigned. use open, occupied open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-world-source-inventory.md) · unresolved · [`func_usable_use`](../../references/OpenJK/codemp/game/g_mover.c#L3070), [`func_wait_return_solid`](../../references/OpenJK/codemp/game/g_mover.c#L3015) → unassigned. use open, occupied open. Review the retail caller and variant-specific rules before assigning credit.

## Reproduction

Edit the [register](../../tools/jkx/parity.json). From the repository root with the local reference trees and inventory parser dependencies installed, run

```text
python tools/jkx/gameplay_inventory.py --write
python tools/jkx/jk2mp_crosswalk.py
python tools/jkx/parity.py --write
python tools/jkx/parity.py --check
```

Use `--audit` to export per-definition assignments and scope hashes to `.tmp/jkx-parity-audit.json`. Approve only a reviewed, complete allocation. See the [scoring rules](roadmap/jkx.md#scoring-rules).
