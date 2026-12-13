# JKX gameplay parity

Review baseline `b4bde12f9`. JK2SP `260c59c2` · JK2MP `85f5846` · JK3SP `260c59c2` · JK3MP `260c59c2`

[60% review criteria](roadmap/jkx.md#phase-3--60-architecture-review) · [Source inventory](jkx-gameplay-inventory.md) · [Outcast MP review](jkx-jk2mp-crosswalk.md) · [Campaign evidence](jkx-sp-parity.md) · [Multiplayer evidence](jkx-mp-parity.md)

## Milestone

Pending means the responsibility register is incomplete. Only reviewed scope unlocks implementation percentages. Each variant must reach 60% independently and pass the roadmap's gameplay and system gates.

| Variant | Cited | Cross-linked¹ | Reviewed / eligible | Assigned | Unassigned | Implementation | Verified / implemented | Verified / scope | Change | 60% score |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| JK2SP | 1,606 | 497 | 15 / 3,487 | 16 | 3,471 | Pending | Pending | Pending | — | Pending |
| JK2MP | 675 | 175 | 189 / 3,382 | 12 | 3,370 | Pending | Pending | Pending | — | Pending |
| JK3SP | 1,584 | — | 3 / 4,649 | 16 | 4,633 | Pending | Pending | Pending | — | Pending |
| JK3MP | 1,398 | — | 0 / 6,005 | 16 | 5,989 | Pending | Pending | Pending | — | Pending |

¹ Cross-linked counts distinct Outcast definitions listed with JKX functions in numbered SP rows or MP decision, partial and native mappings. This includes adjacent responsibilities and partial ports. Each definition counts once even when several reports cite it. Academy lacks this structured pairing import. Cited includes name candidates. Assigned counts distinct source definitions attached to registered responsibilities, including unresolved candidates. Reviewed counts semantic dispositions imported from the JK2MP crosswalk plus explicit definition reviews, counted once. Other prose findings await indexing. An unassigned definition may already have working code.

Excluded parser captures named `if` in column order: 0, 3, 1, 9. Inactive definitions: 0, 2, 0, 0.

## Subsystems

Each cell shows raw citations · reviewed / eligible definitions by primary source file · implemented / registered outcome weight by responsibility. A dash means no budget registered. Partial, missing, blocked and open outcomes earn no implementation credit. A narrow pilot can cover its entire budget while most of a subsystem remains unreviewed.

| Subsystem | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---:|---:|---:|---:|
| [Player](jkx-player-source-inventory.md) | 161 · 1/243 · 1/2 | 82 · 40/203 · 1/2 | 155 · 0/387 · 0/2 | 90 · 0/367 · 0/2 |
| [Combat](jkx-combat-source-inventory.md) | 25 · 1/42 · 1/1 | 14 · 0/28 · 0/1 | 25 · 0/46 · 0/1 | 17 · 0/43 · 0/1 |
| [World](jkx-world-source-inventory.md) | 136 · 1/291 · 2/2 | 124 · 0/160 · 0/2 | 151 · 0/385 · 0/2 | 131 · 0/316 · 0/2 |
| [Presentation](jkx-presentation-source-inventory.md) | 271 · 2/817 · 3/4 | 232 · 24/687 · 1/2 | 271 · 2/896 · 2/4 | 234 · 0/875 · 0/2 |
| [Systems](jkx-systems-source-inventory.md) | 81 · 1/214 · 1/1 | 49 · 0/1060 · — | 117 · 0/776 · 0/1 | 62 · 0/1288 · 0/1 |
| [Npc](jkx-npc-source-inventory.md) | 612 · 1/713 · 2/2 | 0 · N/A · — | 539 · 0/908 · 0/2 | 609 · 0/726 · 0/2 |
| [Jedi](jkx-jedi-source-inventory.md) | 56 · 2/56 · 2/2 | 0 · N/A · — | 52 · 0/84 · 0/2 | 0 · N/A · 0/2 |
| [Saber](jkx-saber-source-inventory.md) | 65 · 4/65 · 1.5/4 | 23 · 36/46 · 2.5/4 | 83 · 0/307 · 0/4 | 48 · 0/326 · 0/4 |
| [Weapon](jkx-weapon-source-inventory.md) | 94 · 1/174 · 1/1 | 76 · 42/120 · 0/1 | 90 · 0/194 · 0/1 | 77 · 0/164 · 0/1 |
| [Force](jkx-force-source-inventory.md) | 0 · N/A · 1.67/4 | 22 · 39/62 · 2.33/4 | 0 · N/A · 0/4 | 21 · 0/67 · 0/4 |
| [Mission](jkx-mission-source-inventory.md) | 66 · 1/800 · 1.33/2 | 0 · N/A · — | 61 · 1/581 · 2/2 | 56 · 0/767 · — |
| [Network](jkx-network-source-inventory.md) | 34 · 0/67 · — | 28 · 7/71 · 1/3 | 35 · 0/80 · — | 28 · 0/112 · 0/3 |
| [Modes](jkx-modes-source-inventory.md) | 5 · 0/5 · — | 6 · 0/41 · 0/2 | 5 · 0/5 · — | 6 · 0/40 · 0/2 |
| [Bots](jkx-bots-source-inventory.md) | 0 · N/A · — | 19 · 1/904 · 1/2 | 0 · N/A · — | 19 · 0/914 · 0/2 |

Vehicles, customization and loadouts require explicit scope review before approval.

## Registered outcome weight

Recorded evidence comes from earlier reports. Only a passing run for the review baseline counts as verified. Fixture links identify available checks.

| Variant | Budget | Implemented | Partial | Missing | Blocked | Open | Recorded | Verified | Failed | Stale |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 25 | 17.5 | 3.5 | 0 | 0 | 4 | 3.5 | 0 | 0 | 0 |
| JK2MP | 23 | 8.83 | 3.5 | 3 | 0 | 7.67 | 6.83 | 0 | 0 | 0 |
| JK3SP | 25 | 4 | 0 | 0 | 1 | 20 | 4 | 0 | 0 | 0 |
| JK3MP | 28 | 0 | 0 | 4 | 0 | 24 | 0 | 0 | 0 | 0 |

## Responsibility evidence

### bots.idle

goal — Select the reachable weighted idle destination · items — Honor possession and camper eligibility

- [JK2SP](jkx-bots-source-inventory.md#outcast-mp-bot-dispatch) · N/A. SP companions use NPC decisions, outside MP bot idle selection.
- [JK2MP](jkx-bots-source-inventory.md#first-jk2mp-idle-destination-implementation) · specialized · [`GetBestIdleGoal`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3403) → [`GetBestIdleGoal`](../../src/game/jkx/jk2mp/BotRoute.cpp#L60). goal implemented, items missing. FFA Raven selected index 87 four times. Item possession and camper checks remain open. [goal recorded · 2553c3136](jkx-mp-parity.md#imperial-labs-bot-qualification-2026-12-13)
- [JK3SP](jkx-bots-source-inventory.md#outcast-mp-bot-dispatch) · N/A. SP companions use NPC decisions, outside MP bot idle selection.
- [JK3MP](jkx-bots-source-inventory.md#four-way-source-candidates) · unresolved · [`GetBestIdleGoal`](../../references/OpenJK/codemp/game/ai_main.c#L3607) → unassigned. goal missing, items missing. The Outcast route policy is disabled for Academy. Compare callers before sharing it.

### player.force-jump

ascent — Extend held ascent at the selected rank · restrictions — Apply variant-specific eligibility and interruption rules

- [JK2SP](jkx-sp-parity.md#player-force-jump-and-elevated-landing) · specialized · [`PM_CheckJump`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L600) → [`ExtendForceJump`](../../src/game/jkx/gamesys/ForceJump.inl#L79). ascent implemented, restrictions partial. Pit measured four rank heights. Audit the remaining interruption cases separately. [Fixture](../../tools/tests/force_jump_runtime.py) [ascent recorded · 20583a745](jkx-sp-parity.md#player-force-jump-and-elevated-landing)
- [JK2MP](jkx-jk2mp-crosswalk.md#gameplay-implications) · specialized · [`PM_CheckJump`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/bg_pmove.c#L630) → [`jkxMultiplayerPlayer::CheckGroundJump`](../../src/game/jkx/mp/Player.cpp#L714). ascent implemented, restrictions partial. Server and owner exercised ranks 1–3. Mode restrictions remain open. [Fixture](../../tools/tests/jkx_mp_prediction.py) [ascent recorded · 2553c3136](jkx-mp-parity.md#ranked-saber-flight-and-held-jump)
- [JK3SP](jkx-player-source-inventory.md#four-way-source-candidates) · unresolved · [`PM_CheckJump`](../../references/OpenJK/code/game/bg_pmove.cpp#L1062) → unassigned. ascent open, restrictions open. Compare Academy acrobatics and jump gates.
- [JK3MP](jkx-player-source-inventory.md#four-way-source-candidates) · unresolved · [`PM_CheckJump`](../../references/OpenJK/codemp/game/bg_pmove.c#L1757) → unassigned. ascent open, restrictions open. Review prediction and vehicle restrictions.

### saber.contact

damage — Apply a held blade hit to a player · timing — Match all damage and reaction windows

- [JK2SP](jkx-sp-parity.md#player-saber-contact-in-pit) · common · [`WP_SaberDamageTrace`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2517), [`WP_SaberApplyDamage`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L746) → [`jkxSaberMoveController::ResolveContacts`](../../src/game/jkx/weapon/SaberMoveController.cpp#L3278). damage implemented, timing partial. Pit recorded player health losses. Shared damage delivery leaves window parity separate. [damage recorded · 20583a745](jkx-sp-parity.md#player-saber-contact-in-pit)
- [JK2MP](jkx-jk2mp-crosswalk.md#gameplay-implications) · common · [`CheckSaberDamage`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L1011) → [`jkxSaberMoveController::ResolveContacts`](../../src/game/jkx/weapon/SaberMoveController.cpp#L3278). damage implemented, timing partial. Server and victim both reached 74 HP. Speculative reactions can precede correction. [damage recorded · 2553c3136](jkx-mp-parity.md#free-for-all-saber-contact)
- [JK3SP](jkx-saber-source-inventory.md#four-way-source-candidates) · unresolved · [`WP_SaberDamageTrace`](../../references/OpenJK/code/game/wp_saber.cpp#L4499), [`WP_SaberApplyDamage`](../../references/OpenJK/code/game/wp_saber.cpp#L1326) → unassigned. damage open, timing open. Separate dual and staff contact rules from single saber evidence.
- [JK3MP](jkx-saber-source-inventory.md#four-way-source-candidates) · unresolved · [`CheckSaberDamage`](../../references/OpenJK/codemp/game/w_saber.c#L3835) → unassigned. damage open, timing open. Review authoritative multi-blade contact and prediction.

### saber.guard-clip

clip — Represent guarding with a collision volume

- [JK2SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberInitBladeData`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L406) → unassigned. clip open. Verify guard lifetime independently of MP.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`WP_SaberInitBladeData`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_saber.c#L81) → [`jkxSaberMoveController::UpdateGuardClip`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1624). clip implemented. Q4 guard clip replaces the hidden server entity. No credit for parry decisions.
- [JK3SP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberInitBladeData`](../../references/OpenJK/code/game/wp_saber.cpp#L838) → unassigned. clip open. Review per-blade guard lifetime.
- [JK3MP](jkx-saber-source-inventory.md) · unresolved · [`WP_SaberInitBladeData`](../../references/OpenJK/codemp/game/w_saber.c#L580) → unassigned. clip open. Review replicated guard ownership.

### force.heal

restore — Restore health using the selected rank · limits — Apply activation and interruption restrictions

- [JK2SP](jkx-force-source-inventory.md) · specialized · [`ForceHeal`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6583) → [`idPlayer::ForceHeal`](../../src/game/jkx/gamesys/PlayerForce.inl#L99). restore implemented, limits partial. F05 starts a healing budget and spends it in ticks. Rank one meditates.
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`ForceHeal`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L936) → [`ForceHeal`](../../src/game/jkx/jk2mp/ForcePowers.h#L32). restore implemented, limits open. The paired clients recovered 10, 25 and 50 health. Global power usability is separate. [restore recorded · 2553c3136](jkx-mp-parity.md#ranked-heal-and-speed-recovery)
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`ForceHeal`](../../references/OpenJK/code/game/wp_saber.cpp#L10196) → unassigned. restore open, limits open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`ForceHeal`](../../references/OpenJK/codemp/game/w_force.c#L1087) → unassigned. restore open, limits open. Review the retail caller and variant-specific rules before assigning credit.

### force.speed

duration — Set the Speed deadline · cancel — Enforce early cancellation timing · expiry — Restore normal movement at expiry

- [JK2SP](jkx-force-source-inventory.md) · specialized · [`ForceSpeed`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L6557) → [`idPlayer::ForceSpeed`](../../src/game/jkx/gamesys/PlayerForce.inl#L120). duration implemented, cancel open, expiry open. F06 separates the deadline from movement rate and time scaling.
- [JK2MP](jkx-mp-parity.md#ranked-heal-and-speed-recovery) · specialized · [`ForceSpeed`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L1283) → [`ForceSpeed`](../../src/game/jkx/jk2mp/ForcePowers.h#L48). duration implemented, cancel implemented, expiry open. Ranks lasted 10, 15 and 20 seconds. An early cancel failed. Sustained movement at natural expiry remains open. [duration recorded, cancel recorded · 2553c3136](jkx-mp-parity.md#ranked-heal-and-speed-recovery)
- [JK3SP](jkx-force-source-inventory.md) · unresolved · [`ForceSpeed`](../../references/OpenJK/code/game/wp_saber.cpp#L10049) → unassigned. duration open, cancel open, expiry open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-force-source-inventory.md) · unresolved · [`ForceSpeed`](../../references/OpenJK/codemp/game/w_force.c#L1447) → unassigned. duration open, cancel open, expiry open. Review the retail caller and variant-specific rules before assigning credit.

### combat.shields

split — Split incoming damage between ordinary shields and health

- [JK2SP](jkx-combat-source-inventory.md) · specialized · [`CheckArmor`](../../references/OpenJK/codeJK2/game/g_combat.cpp#L4303) → [`SplitShieldDamage`](../../src/game/jkx/weapon/JK2CombatPolicy.h#L225). split implemented. D01 distinguishes armor above half health, rounded absorption at or below half and the one-point exception.
- [JK2MP](jkx-combat-source-inventory.md) · unresolved · [`CheckArmor`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_combat.c#L1633) → unassigned. split open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-combat-source-inventory.md) · unresolved · [`CheckArmor`](../../references/OpenJK/code/game/g_combat.cpp#L4832) → unassigned. split open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-combat-source-inventory.md) · unresolved · [`CheckArmor`](../../references/OpenJK/codemp/game/g_combat.c#L2926) → unassigned. split open. Review the retail caller and variant-specific rules before assigning credit.

### weapon.bolt-launch

launch — Launch an ordinary blaster bolt through the projectile system

- [JK2SP](jkx-weapon-source-inventory.md) · native · [`CreateMissile`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L82) → [`jkxBoltProjectile::Launch`](../../src/game/jkx/weapon/BoltProjectile.cpp#L169). launch implemented. W05 delegates flight and collision to Q4. Damage, impact effects and special missiles are separate.
- [JK2MP](jkx-weapon-source-inventory.md) · unresolved · [`CreateMissile`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_missile.c#L275) → unassigned. launch open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-weapon-source-inventory.md) · unresolved · [`CreateMissile`](../../references/OpenJK/code/game/g_weapon.cpp#L126) → unassigned. launch open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-weapon-source-inventory.md) · unresolved · [`CreateMissile`](../../references/OpenJK/codemp/game/g_missile.c#L297) → unassigned. launch open. Review the retail caller and variant-specific rules before assigning credit.

### npc.leader

distance — Follow a leader within the desired distance · combat — Keep the leader while selecting an opponent

- [JK2SP](jkx-npc-source-inventory.md) · specialized · [`NPC_BSFollowLeader`](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp#L543) → [`jkxNPC::FollowingLeader`](../../src/game/jkx/ai/NPC.cpp#L1577). distance implemented, combat implemented. N03 separates follow, back-away, visibility and opponent decisions for Jan. This does not establish obstacle recovery.
- [JK2MP](jkx-npc-source-inventory.md) · N/A. Outcast MP bot steering has no SP NPC behavior dispatch.
- [JK3SP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSFollowLeader`](../../references/OpenJK/code/game/NPC_behavior.cpp#L748) → unassigned. distance open, combat open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-npc-source-inventory.md) · unresolved · [`NPC_BSFollowLeader`](../../references/OpenJK/codemp/game/NPC_behavior.c#L542) → unassigned. distance open, combat open. Review the retail caller and variant-specific rules before assigning credit.

### jedi.cloak

switch — Enter and leave cloak · timing — Set the two-second transition deadline

- [JK2SP](jkx-sp-parity.md#shadowtrooper-cloak-decisions-and-item-channel-audio) · specialized · [`Jedi_Cloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L182), [`Jedi_Decloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L197) → [`jkxJedi::SetCloaked`](../../src/game/jkx/ai/Jedi.cpp#L385). switch implemented, timing implemented. M082 merges the state changes. Actor eligibility is separate.
- [JK2MP](jkx-jedi-source-inventory.md) · N/A. Outcast MP bot steering has no SP NPC behavior dispatch.
- [JK3SP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Cloak`](../../references/OpenJK/code/game/AI_Jedi.cpp#L578), [`Jedi_Decloak`](../../references/OpenJK/code/game/AI_Jedi.cpp#L593) → unassigned. switch open, timing open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-jedi-source-inventory.md) · unresolved · [`Jedi_Cloak`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L804), [`Jedi_Decloak`](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L823) → unassigned. switch open, timing open. Review the retail caller and variant-specific rules before assigning credit.

### world.shield-station

packet — Transfer a station packet and decrement the reservoir · debounce — Enforce the transfer interval

- [JK2SP](jkx-world-source-inventory.md) · specialized · [`shield_power_converter_use`](../../references/OpenJK/codeJK2/game/g_misc.cpp#L1845) → [`jkxFloorStation::Event_Use`](../../src/game/jkx/entity/FloorStation.cpp#L49). packet implemented, debounce implemented. E04 keeps station_remaining and station_next_ms independent of the audio loop.
- [JK2MP](jkx-world-source-inventory.md) · unresolved · [`shield_power_converter_use`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_misc.c#L749) → unassigned. packet open, debounce open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3SP](jkx-world-source-inventory.md) · unresolved · [`shield_power_converter_use`](../../references/OpenJK/code/game/g_misc.cpp#L2021) → unassigned. packet open, debounce open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-world-source-inventory.md) · unresolved · [`shield_power_converter_use`](../../references/OpenJK/codemp/game/g_misc.c#L1281) → unassigned. packet open, debounce open. Review the retail caller and variant-specific rules before assigning credit.

### systems.station-stop

reschedule — Replace a pending station sound stop without extending the transfer deadline

- [JK2SP](jkx-systems-source-inventory.md) · native · [`TIMER_Set`](../../references/OpenJK/codeJK2/game/G_Timer.cpp#L340) → [`jkxFloorStation::Event_Use`](../../src/game/jkx/entity/FloorStation.cpp#L49). reschedule implemented. S03 maps this named timer use to a posted Q4 event. No credit for other timers.
- [JK2MP](jkx-systems-source-inventory.md) · N/A. The SP named TIMER_Set service is absent in Outcast MP. Station transfer behavior stays in world.shield-station.
- [JK3SP](jkx-systems-source-inventory.md) · unresolved · [`TIMER_Set`](../../references/OpenJK/code/game/G_Timer.cpp#L331) → unassigned. reschedule open. Review the retail caller and variant-specific rules before assigning credit.
- [JK3MP](jkx-systems-source-inventory.md) · unresolved · [`TIMER_Set`](../../references/OpenJK/codemp/game/g_timer.c#L151) → unassigned. reschedule open. Review the retail caller and variant-specific rules before assigning credit.

### mission.objectives

show — Display a mission objective · complete — Mark it complete · isolate — Reject objectives belonging to another campaign

- [JK2SP](jkx-mission-source-inventory.md) · common · [`Q3_SetObjective`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L722) → [`idPlayer::SetObjective`](../../src/game/jkx/sp/script/Objectives.inl#L43). show implemented, complete implemented, isolate open. M12 dispatches converted objective names and updates player state.
- [JK2MP](jkx-mission-source-inventory.md) · N/A. Campaign objective progression is outside multiplayer match scoring.
- [JK3SP](jkx-mission-source-inventory.md#academy-objective-tables) · common · [`Q3_SetObjective`](../../references/OpenJK/code/game/Q3_Interface.cpp#L751) → [`idPlayer::SetObjective`](../../src/game/jkx/sp/script/Objectives.inl#L43). show implemented, complete implemented, isolate implemented. Yavin OBJ2 changed from state 1 to 3 and rejected a Kejim objective. [show recorded, complete recorded, isolate recorded · 20583a745](jkx-sp-parity.md#mission-owned-yavin-objectives)
- [JK3MP](jkx-mission-source-inventory.md) · N/A. Campaign objective progression is outside multiplayer match scoring.

### presentation.dials

gauges — Draw graphical health and Force meters · timing — Match warning and animation timing

- [JK2SP](jkx-presentation-source-inventory.md) · specialized · [`CG_DrawStats`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L1209) → [`jkxClassicHud::DrawHUDJK2`](../../src/game/jkx/hud/ClassicHudJK2.cpp#L187). gauges implemented, timing open. C01 samples gameplay values for the Classic dials. [gauges recorded · 20583a745](jkx-sp-parity.md#classic-hud-qualification-on-12-december-2026)
- [JK2MP](jkx-jk2mp-crosswalk.md) · specialized · [`CG_DrawStats`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_draw.c#L1563) → [`jkxClassicHud::DrawHUDJK2`](../../src/game/jkx/hud/ClassicHudJK2.cpp#L187). gauges implemented, timing open. The FFA test compared 44 health and 17 Force samples. [gauges recorded · 2553c3136](jkx-mp-parity.md#loopback-evidence-december-13-2026)
- [JK3SP](jkx-sp-parity.md#academy-graphical-hud) · specialized · [`CG_DrawStats`](../../references/OpenJK/code/cgame/cg_draw.cpp#L2348) → [`jkxClassicHud::DrawHUDJK3`](../../src/game/jkx/hud/ClassicHudJK3.cpp#L235). gauges implemented, timing open. Academy uses signed rectangles and four ticks per gauge. [gauges recorded · 20583a745](jkx-sp-parity.md#academy-graphical-hud)
- [JK3MP](jkx-presentation-source-inventory.md) · unresolved · [`CG_DrawStats`](../../references/OpenJK/codemp/cgame/cg_draw.c#L2781) → unassigned. gauges open, timing open. Review the retail caller and variant-specific rules before assigning credit.

### presentation.datapad

pages — Browse mission, weapons and Force pages · fourth — Show the title-specific fourth page

- [JK2SP](jkx-presentation-source-inventory.md) · specialized · [`CG_DrawDataPadHUD`](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp#L824) → [`jkxDatapad::HandleDatapadInput`](../../src/game/jkx/sp/hud/Datapad.cpp#L167). pages implemented, fourth implemented. C03 includes the Outcast Inventory page and edge-triggered input.
- [JK2MP](jkx-presentation-source-inventory.md) · N/A. The campaign datapad is absent from the MP match interface.
- [JK3SP](jkx-sp-parity.md#academy-classic-datapad) · specialized · [`CG_DrawDataPadHUD`](../../references/OpenJK/code/cgame/cg_draw.cpp#L1966) → [`jkxDatapad::HandleDatapadInput`](../../src/game/jkx/sp/hud/Datapad.cpp#L167). pages implemented, fourth blocked. Yavin captures cover three pages. Moves awaits dual-saber and staff demonstrations. [pages recorded · 20583a745](jkx-sp-parity.md#academy-classic-datapad)
- [JK3MP](jkx-presentation-source-inventory.md) · N/A. The campaign datapad is absent from the MP match interface.

### network.command-replay

replay — Replay unacknowledged movement commands · triggers — Predict trigger interaction · recoil — Reconcile speculative recoil

- [JK2SP](jkx-network-source-inventory.md) · N/A. Network command reconciliation requires a multiplayer session.
- [JK2MP](jkx-jk2mp-crosswalk.md) · native · [`CG_PredictPlayerState`](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L568) → [`jkxMultiplayerPlayer::ClientPredictionThink`](../../src/game/jkx/mp/Player.cpp#L1189). replay implemented, triggers open, recoil partial. Q4 buffers commands. Trigger prediction and speculative recoil remain open.
- [JK3SP](jkx-network-source-inventory.md) · N/A. Network command reconciliation requires a multiplayer session.
- [JK3MP](jkx-network-source-inventory.md) · unresolved · [`CG_PredictPlayerState`](../../references/OpenJK/codemp/cgame/cg_predict.c#L927) → unassigned. replay open, triggers open, recoil open. Review the retail caller and variant-specific rules before assigning credit.

### modes.duel-rotation

rotation — Apply retail tournament rotation after a duel

- [JK2SP](jkx-modes-source-inventory.md) · N/A. Tournament rotation is outside campaign duel AI.
- [JK2MP](jkx-modes-source-inventory.md) · unresolved · [`CheckTournament`](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_main.c#L1592) → unassigned. rotation missing. Q4 session lifecycle does not establish Jedi duel rotation.
- [JK3SP](jkx-modes-source-inventory.md) · N/A. Tournament rotation is outside campaign duel AI.
- [JK3MP](jkx-modes-source-inventory.md) · unresolved · [`CheckTournament`](../../references/OpenJK/codemp/game/g_main.c#L2271) → unassigned. rotation missing. Academy rotation and Power Duel rules remain unported.

## Reproduction

Edit the [register](../../tools/jkx/parity.json). From the repository root with the local reference trees and inventory parser dependencies installed, run

```text
python tools/jkx/gameplay_inventory.py
python tools/jkx/jk2mp_crosswalk.py
python tools/jkx/parity.py --write
python tools/jkx/parity.py --check
```

Use `--audit` to export per-definition assignments and scope hashes to `.tmp/jkx-parity-audit.json`. Approve only a reviewed, complete allocation. See the [scoring rules](roadmap/jkx.md#scoring-rules).
