# JKX gameplay sourcemap

Review baseline `b8d3fe851`. JK2SP `260c59c2` · JK2MP `85f5846` · JK3SP `260c59c2` · JK3MP `260c59c2`

[60% review criteria](roadmap/jkx.md#phase-3--60-architecture-review) · [Refresh and local reports](#reproduction) · [Campaign evidence](jkx-sp-sourcemap.md) · [Multiplayer evidence](jkx-mp-sourcemap.md)

## Milestone

Pending means the responsibility register is incomplete. Only approved scope unlocks milestone percentages. Each variant must reach 60% independently and pass the roadmap's gameplay and system gates.

| Variant | Cited | Cross-linked¹ | Reviewed / eligible | Assigned | Unassigned | Implementation | Verified / implemented | Verified / scope | Change | 60% score |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| JK2SP | 1,607 | 496 | 542 / 3,504 | 643 | 2,861 | Pending | Pending | Pending | — | Pending |
| JK2MP | 838 | 264 | 418 / 3,382 | 443 | 2,939 | Pending | Pending | Pending | — | Pending |
| JK3SP | 1,602 | — | 581 / 4,675 | 711 | 3,964 | Pending | Pending | Pending | — | Pending |
| JK3MP | 1,557 | — | 633 / 6,006 | 737 | 5,269 | Pending | Pending | Pending | — | Pending |

¹ Cross-linked counts distinct Outcast definitions listed with JKX functions in numbered SP rows or MP decision, partial and native mappings. This includes adjacent responsibilities and partial ports. Each definition counts once even when several reports cite it. Academy lacks this structured pairing import. Cited includes name candidates. Assigned counts distinct source definitions attached to registered responsibilities, including unresolved candidates. Reviewed counts semantic dispositions imported from the JK2MP crosswalk plus explicit definition reviews, counted once. Other prose findings await indexing. An unassigned definition may already have working code.

Excluded parser captures named `if` in column order: 0, 3, 1, 9. Inactive definitions: 0, 3, 0, 0.

## Responsibility discovery

Discovery counts eligible retail definitions with a reviewed mapping, a supporting role, a verified native owner or a justified exclusion. New proposals and unresolved definitions stay in scope. A consolidated scope review establishes a source assignment only. Assignments without a scope or source review remain unresolved. Each definition counts once. Native here counts standalone replacements only. Mapped Q4 and mixed decisions appear under [decision ownership](#decision-ownership).

| Variant | Eligible | Mapped | Supporting | Native | Excluded | New | Unresolved | Discovery |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 3,504 | 622 | 151 | 35 | 15 | 1 | 2,680 | 23.5% |
| JK2MP | 3,382 | 442 | 104 | 50 | 27 | 1 | 2,758 | 18.4% |
| JK3SP | 4,675 | 677 | 183 | 34 | 18 | 1 | 3,762 | 19.5% |
| JK3MP | 6,006 | 730 | 167 | 48 | 21 | 1 | 5,039 | 16.1% |

### Consolidated proposals

Of 142 reviewed proposals, 139 retained independent responsibility IDs and 3 joined other responsibilities. New decisions enter the register open. Scope review grants no implementation or playback credit.

| Subsystem | Independent | Joined | Original definitions |
|---|---:|---:|---:|
| [Player](jkx-player-source-inventory.md#scope-player-channel-holds) | 19 | 1 | 70 |
| [Combat](jkx-combat-source-inventory.md#scope-combat-accuracy) | 9 | 0 | 27 |
| [World](jkx-world-source-inventory.md#scope-world-actor-animation-request) | 13 | 1 | 38 |
| [Presentation](jkx-presentation-source-inventory.md#scope-presentation-actor-health-bars) | 33 | 1 | 84 |
| [Systems](jkx-systems-source-inventory.md#scope-systems-campaign-start) | 6 | 0 | 21 |
| [NPC](jkx-npc-source-inventory.md#scope-npc-alert-renewal) | 12 | 0 | 35 |
| [Saber](jkx-saber-source-inventory.md#scope-saber-hilt-break) | 5 | 0 | 7 |
| [Weapon](jkx-weapon-source-inventory.md#scope-weapon-detpack-cleanup) | 8 | 0 | 18 |
| [Mission](jkx-mission-source-inventory.md#scope-mission-guilt-deadline) | 4 | 0 | 10 |
| [Network](jkx-network-source-inventory.md#scope-network-password-advertisement) | 4 | 0 | 7 |
| [Modes](jkx-modes-source-inventory.md#scope-modes-auto-team) | 13 | 0 | 26 |
| [Bots](jkx-bots-source-inventory.md#scope-bots-delayed-entry) | 7 | 0 | 13 |
| [Vehicle](jkx-vehicle-source-inventory.md#scope-vehicle-death-delay) | 6 | 0 | 12 |

Each independent responsibility counts once per variant. Pending scope stays in the implementation denominator until a source or exclusion is established.

| Variant | Source identified | Excluded | Pending scope |
|---|---:|---:|---:|
| JK2SP | 65 | 67 | 7 |
| JK2MP | 60 | 70 | 9 |
| JK3SP | 88 | 48 | 3 |
| JK3MP | 97 | 33 | 9 |

### Pending source review

The first two columns count unexamined definitions. Native and mixed leads come from related definitions or callers. Documented dependencies and proposals stay pending even when a caller changes. The register contains 1 distinct proposal ID. Several definitions can support one proposal. No pending entry earns gameplay credit.

| Variant | Native or mixed leads | Other leads | Proposal definitions | Documented dependencies |
|---|---:|---:|---:|---:|
| JK2SP | 0 | 2,670 | 1 | 10 |
| JK2MP | 0 | 2,748 | 1 | 10 |
| JK3SP | 0 | 3,752 | 1 | 10 |
| JK3MP | 1 | 5,030 | 1 | 8 |

### Registered progress by subsystem

Cells show **discovery · implementation · runtime verification**. Discovery uses the primary source file's subsystem. Implementation counts completed individual outcomes divided by applicable registered outcomes. Verification counts baseline passes divided by implemented outcomes. N/A means the denominator is zero. These provisional figures do not unlock the weighted milestone.

| Subsystem | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---:|---:|---:|---:|
| Player | 70.0% · 60.4% · 0.0% | 56.2% · 40.0% · 0.0% | 52.9% · 45.9% · 0.0% | 46.9% · 32.7% · 0.0% |
| Combat | 66.7% · 40.0% · 0.0% | 57.1% · 7.7% · 0.0% | 65.2% · 18.8% · 0.0% | 58.1% · 13.3% · 0.0% |
| World | 19.9% · 50.0% · 0.0% | 23.1% · 6.2% · 0.0% | 18.5% · 19.6% · 0.0% | 18.2% · 14.3% · 0.0% |
| Presentation | 14.1% · 36.1% · 0.0% | 16.2% · 12.5% · 0.0% | 13.5% · 21.4% · 0.0% | 12.9% · 5.2% · 0.0% |
| Systems | 27.4% · 56.2% · 0.0% | 7.5% · 40.0% · 0.0% | 8.6% · 43.8% · 0.0% | 7.2% · 40.0% · 0.0% |
| Npc | 18.2% · 59.0% · 0.0% | N/A · 100.0% · 0.0% | 16.9% · 44.0% · 0.0% | 24.4% · 0.0% · N/A |
| Jedi | 98.2% · 95.1% · 0.0% | N/A · 0.0% · N/A | 64.3% · 46.3% · 0.0% | N/A · 0.0% · N/A |
| Saber | 92.3% · 75.8% · 0.0% | 84.8% · 49.2% · 0.0% | 23.5% · 43.3% · 0.0% | 16.3% · 8.5% · 0.0% |
| Weapon | 33.3% · 75.0% · 0.0% | 56.7% · 67.3% · 0.0% | 31.4% · 68.8% · 0.0% | 48.2% · 43.6% · 0.0% |
| Force | N/A · 43.5% · 0.0% | 71.0% · 30.0% · 0.0% | N/A · 46.4% · 0.0% | 67.2% · 18.8% · 0.0% |
| Mission | 9.2% · 75.4% · 0.0% | N/A · 0.0% · N/A | 12.4% · 65.9% · 0.0% | 4.7% · 0.0% · N/A |
| Network | 16.4% · N/A · N/A | 25.4% · 57.1% · 0.0% | 16.2% · N/A · N/A | 23.2% · 26.3% · 0.0% |
| Modes | 40.0% · N/A · N/A | 56.1% · 13.0% · 0.0% | 40.0% · N/A · N/A | 60.0% · 21.1% · 0.0% |
| Bots | N/A · N/A · N/A | 8.2% · 27.3% · 0.0% | N/A · N/A · N/A | 8.3% · 17.6% · 0.0% |
| Vehicle | 10.0% · 50.0% · 0.0% | N/A · 0.0% · N/A | 13.7% · 40.0% · 0.0% | 11.5% · 0.0% · N/A |
| All | 23.5% · 63.9% · 0.0% | 18.4% · 34.2% · 0.0% | 19.5% · 45.4% · 0.0% | 16.1% · 15.2% · 0.0% |

## JKX reverse discovery

Of 2,313 indexed functions under `src/game/jkx/`, 680 have an owner or block link. Reverse triage covers 1,634 functions, including 1,633 without those links. 0 have neither. A function can contain several decisions. These figures describe traceability only.

| Variant | Linked | JKX decisions | Supporting | Mixed | Pending | Registered IDs | Proposed IDs |
|---|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 442 | 561 | 342 | 94 | 0 | 149 | 53 |
| JK2MP | 221 | 241 | 118 | 13 | 0 | 63 | 15 |
| JK3SP | 448 | 750 | 354 | 92 | 0 | 169 | 73 |
| JK3MP | 262 | 286 | 125 | 17 | 0 | 75 | 19 |

Run `--discover-jkx` for the local function inventory, Git line attribution and caller leads. Only explicit review records identify JKX policy. Links, file locations and lexical calls do not establish ownership or behavior. Unlisted variants remain unassessed by this pass.

Of 6 consolidated JKX proposals, 5 have independent scope, 1 join another responsibility and 0 are unscored JKX extensions. Scope review grants no implementation credit.

Across titles, 1,044 functions supply JKX decisions, 466 support them, 113 involve mixed policy and 11 need further investigation. Pending entries without a known variant contribute only to the overall count. Linked functions can also have reverse findings.

JKX decisions touch 218 registered responsibilities and 94 proposals outside the scored register. Each row counts distinct JKX decision functions. Proposal names use the subsystem prefix in the first column.

| Subsystem | JK2SP | JK2MP | JK3SP | JK3MP | Pending proposals |
|---|---:|---:|---:|---:|---|
| player | 19 | 15 | 33 | 15 | — |
| combat | 14 | 0 | 14 | 0 | — |
| world | 26 | 4 | 5 | 4 | `beam-train`, `maglock`, `turret-disruption`, `turret-splash`, `weapon-toss` |
| presentation | 22 | 16 | 28 | 16 | `actor-wind`, `blast-wind`, `boss-frame`, `charge-light`, `classic-dispatch`, `emplaced-health`, `inventory-command`, `muzzle-charge`, `objective-notice`, `selection-portrait`, `selector-timing`, `shield-impact`, `tier-statistics`, `vehicle-gauges`, `weapon-discharge` |
| systems | 4 | 4 | 6 | 4 | `actor-title`, `campaign-boundary`, `force-use-stats`, `map-title`, `variant-dispatch` |
| npc | 110 | 2 | 162 | 2 | `boba-flame`, `boba-knockdown`, `boba-survival`, `footstep-alert`, `hazard-throw`, `howler-contact`, `howler-pain`, `howler-sonic`, `howler-voice`, `jet-cycle`, `jet-jump`, `mouse-death`, `mouse-motor`, `mouse-remote`, `opponent-memory`, `portable-deploy`, `probe-chatter`, `probe-route-height`, `probe-spawn`, `saber-flight-alert`, `saboteur-cloak`, `scout-arrival`, `seeker-acquisition`, `seeker-fire`, `specialist-reaction`, `troop-flank` |
| jedi | 66 | 0 | 85 | 0 | `destroyer`, `kyle-grab`, `power-arbitration`, `power-choice`, `pursuit-speech`, `scepter-contact`, `special-phase`, `support-jump`, `victory` |
| saber | 151 | 51 | 173 | 61 | `attack-motion`, `dual-attack`, `flight-gesture`, `hilt-swat`, `kata`, `lock-loss-voice`, `mp-loadout`, `pain-voice`, `style-persistence` |
| weapon | 62 | 64 | 75 | 70 | `academy-melee`, `mp-holdable-grant`, `npc-charge`, `pull-disarm` |
| force | 35 | 26 | 60 | 36 | `hold-immunity`, `selector-cycle`, `team-power-scaling` |
| mission | 45 | 0 | 54 | 0 | `academy-force-ranks`, `alignment-summary`, `camera-destruction`, `crystal-property`, `location`, `loop-sound`, `named-kill`, `named-removal`, `runner-switch`, `score-crossfade`, `score-exit`, `score-start`, `score-threat`, `summary-speaker` |
| network | 0 | 29 | 0 | 30 | — |
| modes | 0 | 2 | 0 | 14 | `siege-brush-damage`, `siege-pain-trigger` |
| bots | 0 | 28 | 0 | 34 | `camp-hold`, `team-aid` |
| vehicle | 7 | 0 | 55 | 0 | — |

### Unresolved JKX callers

- `vehicle/Boarding.h` · `VehicleVariant` — No production reference to the vehicle variant wrapper. Assertions alone cannot establish gameplay dispatch.
- `weapon/SaberMoveController.cpp` · `jkxSaberMoveController::ProbeVictims` — Diagnostic probe only. No ordinary combat consumer established.
- `weapon/SaberMoveController.cpp` · `jkxSaberMoveController::Start` — No verified runtime call to the start-quadrant wrapper. AttackMoveForQuad is consumed directly.
- `weapon/SaberMoveData.h` · `SpecialDamageWindow` — No production caller of aggregate special damage window. Direct flip checks reviewed separately.
- `weapon/SaberPresentation.h` · `jkxSaberPresentation@2`, `operator=` — Deleted copy operations enforce render handle ownership and have no runtime caller.
- `weapon/SaberSweep.h` · `SaberQuadrantName`, `SaberStrikeEnd`, `TraceSaberSweep` — No active gameplay callers found for quadrant naming, opposite endpoint or generic sweep template.
- `weapon/WeaponPresentation.h` · `jkxWeaponPresentation@2`, `operator=` — Copy operations are deleted. No executable caller or retail copy behavior.

## Subsystems

Each cell shows raw citations · reviewed / eligible definitions by primary source file · implemented / registered outcome weight by responsibility. A dash means no budget registered. Partial, missing, blocked and open outcomes earn no implementation credit. A narrow pilot can cover its entire budget while most of a subsystem remains unreviewed.

| Subsystem | Responsibilities | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---:|---:|---:|---:|---:|
| [Player](jkx-player-source-inventory.md) | 55 | 161 · 96/243 · 28/47 | 82 · 62/203 · 20/48 | 154 · 98/361 · 25.13/56 | 89 · 75/341 · 18/53 |
| [Combat](jkx-combat-source-inventory.md) | 16 | 25 · 13/42 · 5.5/14 | 14 · 9/28 · 0.5/12 | 25 · 14/46 · 2.5/15 | 17 · 13/43 · 1.5/14 |
| [World](jkx-world-source-inventory.md) | 35 | 138 · 35/291 · 21.33/41 | 124 · 23/160 · 2/30 | 144 · 38/340 · 10/44 | 131 · 30/280 · 5/33 |
| [Presentation](jkx-presentation-source-inventory.md) | 63 | 271 · 54/818 · 12/35 | 232 · 72/687 · 5.5/45 | 271 · 57/897 · 8.5/41 | 234 · 64/875 · 1.83/55 |
| [Systems](jkx-systems-source-inventory.md) | 14 | 79 · 15/230 · 8.5/16 | 50 · 11/1060 · 3.5/9 | 115 · 15/778 · 6.5/16 | 60 · 26/1272 · 3.5/9 |
| [Npc](jkx-npc-source-inventory.md) | 80 | 603 · 107/703 · 43.17/74 | 0 · N/A · 1/1 | 543 · 121/907 · 35.67/85 | 609 · 157/726 · 0/72 |
| [Jedi](jkx-jedi-source-inventory.md) | 38 | 56 · 55/56 · 39/41 | 0 · N/A · 0/1 | 52 · 54/84 · 19/41 | 0 · N/A · 0/39 |
| [Saber](jkx-saber-source-inventory.md) | 63 | 65 · 60/65 · 47.5/63 | 23 · 39/46 · 30.5/62 | 86 · 68/307 · 29.5/68 | 51 · 49/326 · 6.5/72 |
| [Weapon](jkx-weapon-source-inventory.md) | 46 | 94 · 45/174 · 30/40 | 76 · 59/120 · 33/49 | 90 · 48/194 · 33/48 | 77 · 69/164 · 24/55 |
| [Force](jkx-force-source-inventory.md) | 23 | 0 · N/A · 8/20 | 22 · 44/62 · 7/27 | 0 · N/A · 11.67/25 | 21 · 44/67 · 5.33/29 |
| [Mission](jkx-mission-source-inventory.md) | 46 | 66 · 56/800 · 37.83/50 | 0 · N/A · 0/2 | 61 · 54/581 · 37.78/62 | 56 · 21/767 · 0/24 |
| [Network](jkx-network-source-inventory.md) | 15 | 34 · 3/67 · — | 28 · 12/71 · 8/14 | 35 · 4/80 · — | 28 · 15/112 · 5/20 |
| [Modes](jkx-modes-source-inventory.md) | 30 | 5 · 2/5 · — | 6 · 8/41 · 3/24 | 5 · 2/5 · — | 6 · 10/40 · 7/37 |
| [Bots](jkx-bots-source-inventory.md) | 30 | 0 · N/A · — | 181 · 79/904 · 9/33 | 0 · N/A · — | 175 · 55/915 · 6/34 |
| [Vehicle](jkx-vehicle-source-inventory.md) | 16 | 10 · 1/10 · 2/4 | 0 · N/A · 0/1 | 21 · 8/95 · 12/23 | 3 · 5/78 · 0/18 |

Vehicles, customization and loadouts require explicit scope review before approval.

## Outcast crosswalk coverage

Each row counts distinct retail definitions paired with JKX in that report. A function can appear in several reports. The milestone counts it once. Assignment links a function to a responsibility. Review also includes partial and native findings. Neither establishes gameplay verification. Unnumbered findings and name candidates remain outside this table.

| Report | Paired | Assigned | Unassigned | Reviewed |
|---|---:|---:|---:|---:|
| [MP crosswalk](../../tools/jkx/jk2mp_crosswalk.txt) | 264 | 232 | 32 | 264 |
| [Combat](jkx-combat-source-inventory.md) | 5 | 5 | 0 | 5 |
| [Force](jkx-force-source-inventory.md) | 30 | 30 | 0 | 30 |
| [Jedi](jkx-jedi-source-inventory.md) | 57 | 57 | 0 | 57 |
| [Mission](jkx-mission-source-inventory.md) | 65 | 62 | 3 | 60 |
| [Npc](jkx-npc-source-inventory.md) | 84 | 84 | 0 | 83 |
| [Player](jkx-player-source-inventory.md) | 13 | 13 | 0 | 13 |
| [Presentation](jkx-presentation-source-inventory.md) | 28 | 26 | 2 | 26 |
| [Saber](jkx-saber-source-inventory.md) | 226 | 226 | 0 | 215 |
| [Systems](jkx-systems-source-inventory.md) | 17 | 16 | 1 | 16 |
| [Weapon](jkx-weapon-source-inventory.md) | 49 | 48 | 1 | 48 |
| [World](jkx-world-source-inventory.md) | 22 | 22 | 0 | 22 |

## Registered outcome weight

Recorded evidence comes from earlier reports. Only a passing run for the review baseline counts as verified. Fixture links identify available checks.

| Variant | Budget | Implemented | Partial | Missing | Blocked | Open | Recorded | Verified | Failed | Stale |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 445 | 282.83 | 57.67 | 16 | 1.5 | 87 | 56.5 | 0 | 0 | 0 |
| JK2MP | 358 | 123 | 110.5 | 40.33 | 0 | 84.17 | 57.5 | 0 | 0 | 0 |
| JK3SP | 524 | 231.24 | 129.92 | 52.33 | 1 | 109.5 | 46.43 | 0 | 0 | 0 |
| JK3MP | 564 | 83.67 | 173.67 | 182 | 0 | 124.67 | 39.83 | 0 | 0 | 0 |

## Outcast SP outcome audit

These are unweighted counts of individual JK2SP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|
| Player | 29 | 2 | 0 | 0 | 17 | 5 | 0 |
| Combat | 6 | 3 | 0 | 0 | 6 | 0 | 0 |
| World | 22 | 5 | 3 | 0 | 14 | 2 | 0 |
| Presentation | 13 | 4 | 2 | 0 | 17 | 2 | 0 |
| Systems | 9 | 1 | 0 | 0 | 6 | 2 | 0 |
| Npc | 46 | 7 | 12 | 1 | 12 | 13 | 0 |
| Jedi | 39 | 2 | 0 | 0 | 0 | 9 | 0 |
| Saber | 47 | 12 | 0 | 0 | 3 | 15 | 0 |
| Weapon | 30 | 5 | 0 | 0 | 5 | 5 | 0 |
| Force | 10 | 13 | 0 | 0 | 0 | 1 | 0 |
| Mission | 43 | 3 | 1 | 0 | 10 | 1 | 0 |
| Vehicle | 1 | 1 | 0 | 0 | 0 | 0 | 0 |
| Total | 295 | 58 | 18 | 1 | 90 | 55 | 0 |

## Outcast MP outcome audit

These are unweighted counts of individual JK2MP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|
| Player | 20 | 8 | 4 | 0 | 18 | 2 | 0 |
| Combat | 1 | 5 | 0 | 0 | 7 | 0 | 0 |
| World | 2 | 4 | 14 | 0 | 12 | 0 | 0 |
| Presentation | 6 | 22 | 4 | 0 | 16 | 2 | 0 |
| Systems | 4 | 1 | 1 | 0 | 4 | 1 | 0 |
| Npc | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| Jedi | 0 | 0 | 1 | 0 | 0 | 0 | 0 |
| Saber | 30 | 24 | 1 | 0 | 6 | 15 | 0 |
| Weapon | 33 | 12 | 1 | 0 | 3 | 17 | 0 |
| Force | 9 | 12 | 9 | 0 | 0 | 9 | 0 |
| Mission | 0 | 1 | 1 | 0 | 0 | 0 | 0 |
| Network | 8 | 3 | 0 | 0 | 3 | 1 | 0 |
| Modes | 3 | 4 | 6 | 0 | 10 | 1 | 0 |
| Bots | 9 | 18 | 0 | 0 | 6 | 2 | 0 |
| Vehicle | 0 | 0 | 0 | 0 | 1 | 0 | 0 |
| Total | 126 | 114 | 42 | 0 | 86 | 50 | 0 |

## Academy SP outcome audit

These are unweighted counts of individual JK3SP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|
| Player | 28 | 12 | 0 | 0 | 21 | 9 | 0 |
| Combat | 3 | 6 | 0 | 0 | 7 | 0 | 0 |
| World | 9 | 4 | 19 | 0 | 14 | 4 | 0 |
| Presentation | 9 | 7 | 2 | 1 | 23 | 2 | 0 |
| Systems | 7 | 2 | 1 | 0 | 6 | 3 | 0 |
| Npc | 40 | 12 | 27 | 0 | 12 | 2 | 0 |
| Jedi | 19 | 22 | 0 | 0 | 0 | 0 | 0 |
| Saber | 29 | 30 | 2 | 0 | 6 | 3 | 0 |
| Weapon | 33 | 11 | 0 | 0 | 4 | 6 | 0 |
| Force | 13 | 15 | 0 | 0 | 0 | 5 | 0 |
| Mission | 58 | 11 | 4 | 0 | 15 | 14 | 0 |
| Vehicle | 6 | 2 | 0 | 0 | 7 | 1 | 0 |
| Total | 254 | 134 | 55 | 1 | 115 | 49 | 0 |

## Academy MP outcome audit

These are unweighted counts of individual JK3MP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|
| Player | 18 | 12 | 2 | 0 | 23 | 0 | 0 |
| Combat | 2 | 4 | 0 | 0 | 9 | 1 | 0 |
| World | 5 | 4 | 13 | 0 | 13 | 3 | 0 |
| Presentation | 3 | 22 | 8 | 0 | 25 | 1 | 0 |
| Systems | 4 | 2 | 1 | 0 | 3 | 1 | 0 |
| Npc | 0 | 1 | 66 | 0 | 9 | 0 | 0 |
| Jedi | 0 | 0 | 39 | 0 | 0 | 0 | 0 |
| Saber | 6 | 50 | 9 | 0 | 6 | 2 | 0 |
| Weapon | 24 | 22 | 2 | 0 | 7 | 3 | 0 |
| Force | 6 | 19 | 7 | 0 | 0 | 5 | 0 |
| Mission | 0 | 2 | 21 | 0 | 2 | 0 | 0 |
| Network | 5 | 6 | 2 | 0 | 6 | 1 | 0 |
| Modes | 8 | 12 | 6 | 0 | 12 | 5 | 0 |
| Bots | 6 | 23 | 0 | 0 | 5 | 3 | 0 |
| Vehicle | 0 | 0 | 6 | 0 | 6 | 0 | 0 |
| Total | 87 | 179 | 182 | 0 | 126 | 25 | 0 |

## Decision ownership

Count each registered outcome once, including partial work. Q4 owns inherited decisions, JKX owns mod decisions even when calling native services, and Q4+JKX means both supply rules. Retain and extract subdivide the mixed column. SDK share counts Q4 and mixed among attributed outcomes only. Missing and unresolved stay visible. Exclusions are omitted. These unweighted counts measure neither code volume nor parity.

| Variant | Q4 | Q4+JKX | JKX | Missing | Unresolved | Retain | Extract | SDK share |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 31 | 22 | 300 | 18 | 91 | 22 | 0 | 15.0% |
| JK2MP | 49 | 17 | 173 | 42 | 87 | 14 | 3 | 27.6% |
| JK3SP | 28 | 30 | 329 | 55 | 117 | 30 | 0 | 15.0% |
| JK3MP | 40 | 31 | 195 | 182 | 126 | 31 | 0 | 26.7% |

Generate the local reports for per-responsibility decisions. Cells give Q4 / Q4+JKX / JKX counts. A dash means no attributed outcomes.

| Subsystem | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---|---|---|---|
| [Bots](jkx-bots-source-inventory.md) | — | 3 / 4 / 20 | — | 2 / 3 / 24 |
| [Combat](jkx-combat-source-inventory.md) | 3 / 1 / 5 | 5 / 1 / 0 | 3 / 1 / 5 | 4 / 1 / 1 |
| [Force](jkx-force-source-inventory.md) | 0 / 0 / 23 | 0 / 0 / 21 | 0 / 0 / 28 | 0 / 0 / 25 |
| [Jedi](jkx-jedi-source-inventory.md) | 0 / 0 / 41 | — | 0 / 0 / 41 | — |
| [Mission](jkx-mission-source-inventory.md) | 1 / 5 / 40 | 1 / 0 / 0 | 1 / 6 / 62 | 1 / 0 / 1 |
| [Modes](jkx-modes-source-inventory.md) | — | 5 / 1 / 1 | — | 1 / 12 / 7 |
| [Network](jkx-network-source-inventory.md) | — | 4 / 2 / 4 | — | 4 / 2 / 5 |
| [Npc](jkx-npc-source-inventory.md) | 0 / 1 / 52 | 0 / 0 / 1 | 0 / 1 / 50 | 0 / 0 / 1 |
| [Player](jkx-player-source-inventory.md) | 15 / 5 / 11 | 18 / 3 / 7 | 14 / 7 / 19 | 17 / 5 / 8 |
| [Presentation](jkx-presentation-source-inventory.md) | 4 / 0 / 13 | 5 / 0 / 23 | 4 / 0 / 12 | 5 / 0 / 20 |
| [Saber](jkx-saber-source-inventory.md) | 0 / 0 / 59 | 0 / 0 / 54 | 0 / 0 / 59 | 0 / 0 / 56 |
| [Systems](jkx-systems-source-inventory.md) | 3 / 5 / 2 | 3 / 0 / 2 | 3 / 5 / 1 | 3 / 0 / 3 |
| [Vehicle](jkx-vehicle-source-inventory.md) | 0 / 0 / 2 | — | 0 / 1 / 7 | — |
| [Weapon](jkx-weapon-source-inventory.md) | 2 / 3 / 30 | 1 / 5 / 39 | 0 / 3 / 41 | 0 / 6 / 40 |
| [World](jkx-world-source-inventory.md) | 3 / 2 / 22 | 4 / 1 / 1 | 3 / 6 / 4 | 3 / 2 / 4 |

### Academy ownership planning

One plan per applicable responsibility. Confirmed requires a matching observed path. Expected records a proposed owner supported by retail evidence. Undecided leaves the choice open. Plans contribute zero coverage or verification credit.

| Variant | Confirmed Q4 | Confirmed mixed | Confirmed JKX | Expected Q4 | Expected mixed | Expected JKX | Undecided |
|---|---:|---:|---:|---:|---:|---:|---:|
| JK3SP | 3 | 5 | 26 | 0 | 0 | 1 | 396 |
| JK3MP | 3 | 0 | 1 | 0 | 1 | 2 | 453 |

## Semantic blocks

941 explicit mappings · 810 whole function · 131 partial function · 88 common · 446 specialized.

2,970 indexed symbols · 57,570 syntactic selections including function bodies. These are unreviewed working-reference and JKX candidates.

1293 unchanged | 269 relocated | 0 modified | 0 extracted | 0 ambiguous | 0 missing | 0 unavailable

0 invalidated review axes across 0 responsibilities. Prior evidence stays in the register.

| Variant | Explicit | Owner candidate | Ambiguous | Unmapped | Excluded |
|---|---:|---:|---:|---:|---:|
| jk2mp | 193 | 0 | 0 | 101 | 276 |
| jk2sp | 274 | 0 | 0 | 88 | 208 |
| jk3mp | 213 | 0 | 0 | 247 | 110 |
| jk3sp | 298 | 0 | 0 | 133 | 139 |

Each row counts responsibilities once. An explicit range can cover only part of one decision. Candidates include owner-only suggestions. No candidate changes implementation or review scores.


## Source reconciliation

Schema 4 tracks three independent reviews per variant. Counts below are pending records, including exclusions. Existing implementation scores and historical gameplay observations remain separate. A pending review neither grants nor removes credit.

| Variant | Structure | Call tree | Behavior | Any pending | Of which excluded |
|---|---:|---:|---:|---:|---:|
| JK2SP | 148 | 147 | 147 | 149 | 71 |
| JK2MP | 148 | 146 | 147 | 148 | 73 |
| JK3SP | 150 | 146 | 147 | 150 | 49 |
| JK3MP | 148 | 147 | 146 | 149 | 34 |

Use `python tools/jkx/sourcemap.py --audit` for the queue keyed by variant and responsibility. Each axis starts as `pending`. Replace only reviewed axes with an object containing `result`, `notes` and an `evidence` report heading (file.md#anchor). For excluded rows confirm the exclusion with result `excluded`. Reopen a review by resetting that axis to `pending`.

- **Structure** adds `bindings` mapping every source symbol to an array of resolved JKX or SDK symbols. Use direct, split, merged, mixed, native or missing. An empty array records a missing path.
- **Call tree** records matched, adapted, different or missing. Compare ordered calls, title dispatch, early returns and state changes against the release and clean OpenJK.
- **Behavior** records matched, partial, different or missing. Account for each outcome and distinguish source conclusions from live evidence. Update the existing outcome fields separately.

## Responsibility evidence

570 responsibilities across 15 subsystems. Recorded revisions identify the report containing the observation. Open entries require comparison even if the variants share a function name.

## Function source map

Use the [source map generator](../../tools/jkx/sourcemap_browser.py) after the inventory refresh below. It writes an offline browser and JSON index to `.tmp/sourcemap/sourcemap.html` and `.tmp/sourcemap/sourcemap.json`. Search by responsibility, file, function or JKX owner. Filter SP and MP separately. The comparison never changes scores.

The implementation view follows a function or a block from its reference to JKX. Shared decisions default to JK2 and JKX with JK3 expandable. Specialized pairs show all three columns. An owner candidate is a starting point for review. Equal tokens or a shared owner never collapse a pair automatically. The source panes use clean OpenJK or Raven JK2MP where available, and label unmatched local definitions as working references.

Add a `blockMap` array to a responsibility. For `saber.chain-link`, set `subsystem` to `saber` and `responsibility` to `chain-link`. These must match the parent area and ID. Keep the block ID stable across renames and moves. Give each decision a unique `label` within its `mode` (sp or mp), a `relationship`, stable `id` and arrays of `jk2` and/or `jk3` and `jkx` endpoints. Use both titles for common logic. Each endpoint names a registered `symbol`. For reference spans use unique trimmed `first` and `last` lines inside the function, inclusive. Omit both for the entire definition. Multiple entries may cover distinct decisions in one function. See `saber.bounce`, `force.speed` and `mission.signal`. Mapping locations alone leaves the three reconciliation reviews pending.

### Block maintenance

Start the named `jkx` service with LLVM 23.1.7 and the active compilation database. Use clangd-resolverator `1d0454d` or a compatible revision. Run from the workspace root.

- Seed new JKX targets with `symbol` and optional first/last lines and clangd `kind` (default If, or Statements for a contiguous selection). Run `--migrate` once. This also upgrades schemas 2 and 3. Existing descriptors stay pinned. Use `variants` to narrow affected reviews when a block shows both source contexts but only one variant executes it.
- Run `--generate-candidates` to regenerate .tmp/sourcemap/candidates.json. The syntax cache keys include source bytes, indexed lines and parser code. Tree-sitter ranks matching syntax kinds by tokens, numeric shape and identifier overlap. The browser lists up to three suggestions. Working references may differ from the pinned releases. Check the original and OpenJK comparisons before accepting a correspondence.
- Run `--check-blocks` before and after refactoring. Inspect `--affected` or `--affected --location src/game/jkx/sp/script/AffectEvents.inl:32` for reverse lookup. The local blocks.json contains direct callers, current ranges and causal paths. Only resolved USRs between registered targets propagate automatically. Inspect indirect calls, macro changes, unresolved locals and inactive branches separately.
- Checks reject stale or unavailable targets. Generation displays affected axes as pending and preserves the prior evidence. After reviewing every listed impact and updating evidence, run `--reconcile BLOCK_ID --notes "review findings" --evidence report.md#heading`. This records the prior descriptor and impacts. It does not award review credit. Rebind deleted, ambiguous and extracted selections manually after checking callers.

The generator reads pinned Git objects from the grayj mirrors of the Raven releases (Jedi-Outcast 85f5846 and Jedi-Academy d71d53e), independently of working edits. These mirrors have no independent publisher checksum here. Compare the first OpenJK imports (a09d4827 for Outcast, 14cea156 for Academy) with clean 260c59c2 before attributing a change. JK2MP has no OpenJK counterpart. Local edits have a separate diff.

For JK2MP, JK2MV `7d60145` pins MVSDK `4c7c463` for game, cgame and UI. Use this as a supplementary basejk reference. The map compares complete multi-version functions. Trace the 1.04 path through MV_SetGamePlay, including weaponData and forcePowerNeeded. A direct version marker cannot detect all indirect differences. Raven remains the scored source and botlib has no corresponding MVSDK tree.

Shared edit means identical SP bodies changed to another identical pair. Diverged and converged describe changes in token equality. For example, INV_SecurityKeyCheck changed the loop bound from <= 4 to < MAX_SECURITY_KEYS (5) in both titles. WP_ForcePowerDrain lost an Academy cheat check between the mirror and first import. Neither observation establishes a later bug fix. Check signatures, callers, macro values, build conditions and changed callees before sharing policy. Unmatched names can indicate renames or splits. No name match establishes equivalence.

## Reproduction

The detailed function indexes, source links, ownership tables and per-outcome evidence are local reports in `.tmp/sourcemap/`. The two campaign and multiplayer logs preserve historical observations. Record new evidence by responsibility in the register and the affected subsystem.

Run `--discover` to refresh `.tmp/sourcemap/discovery.json` and the linked review queue in `.tmp/sourcemap/discovery.md` independently of the live block check. Start with `.tmp/sourcemap/native.md` for direct Q4 and mixed ownership leads, then caller leads. The local file lists every eligible definition by variant, path, symbol and overload. Its queue groups pending definitions by file stem and function name. Candidate callers use unambiguous lexical names within one variant. Review the actual dispatch before assigning credit.

Edit the [register](../../tools/jkx/sourcemap.json). From the repository root with the local reference trees and inventory parser dependencies installed, run

```text
python tools/jkx/gameplay_inventory.py --write
python tools/jkx/jk2mp_crosswalk.py --write
python tools/jkx/sourcemap.py --discover
python tools/jkx/sourcemap.py --check-blocks
python tools/jkx/sourcemap.py --write
python tools/jkx/sourcemap.py --check
```

For the optional source map, use full local Git histories. If the Academy mirror is absent, run `git clone --bare https://github.com/grayj/Jedi-Academy.git .tmp/references/academy-archive.git` once. Run `python tools/jkx/sourcemap_browser.py` from the repository root. The existing Outcast mirror can stay sparse. The generator accepts `--academy` and `--outcast` mirror paths.

To include JK2MV, run `git clone --bare https://github.com/mvdevs/mvsdk.git .tmp/references/mvsdk.git` once and generate with `python tools/jkx/sourcemap_browser.py --mvsdk .tmp/references/mvsdk.git`.

Use `--audit` to export per-definition assignments and scope hashes to `.tmp/jkx-sourcemap-audit.json`. Approve only a reviewed, complete allocation. See the [scoring rules](roadmap/jkx.md#scoring-rules).
