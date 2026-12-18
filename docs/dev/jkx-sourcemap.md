# JKX gameplay sourcemap

Review baseline `b8d3fe851`. JK2SP `260c59c2` · JK2MP `85f5846` · JK3SP `260c59c2` · JK3MP `260c59c2`

[60% review criteria](roadmap/jkx.md#phase-3--60-architecture-review) · [Refresh and local reports](#reproduction) · [Campaign evidence](jkx-sp-sourcemap.md) · [Multiplayer evidence](jkx-mp-sourcemap.md)

## Milestone

Pending means the responsibility register is incomplete. Only approved scope unlocks milestone percentages. Each variant must reach 60% independently and pass the roadmap's gameplay and system gates.

| Variant | Cited | Cross-linked¹ | Reviewed / eligible | Assigned | Unassigned | Implementation | Verified / implemented | Verified / scope | Change | 60% score |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| JK2SP | 1,607 | 496 | 592 / 3,504 | 1,991 | 1,513 | Pending | Pending | Pending | — | Pending |
| JK2MP | 838 | 264 | 436 / 3,382 | 1,360 | 2,022 | Pending | Pending | Pending | — | Pending |
| JK3SP | 1,602 | — | 666 / 4,675 | 2,934 | 1,741 | Pending | Pending | Pending | — | Pending |
| JK3MP | 1,557 | — | 688 / 6,006 | 2,881 | 3,125 | Pending | Pending | Pending | — | Pending |

¹ Cross-linked counts distinct Outcast definitions listed with JKX functions in numbered SP rows or MP decision, partial and native mappings. This includes adjacent responsibilities and partial ports. Each definition counts once even when several reports cite it. Academy lacks this structured pairing import. Cited includes name candidates. Assigned counts distinct source definitions attached to registered responsibilities, including unresolved candidates. Reviewed counts semantic dispositions imported from the JK2MP crosswalk plus explicit definition reviews, counted once. Other prose findings await indexing. An unassigned definition may already have working code.

Excluded parser captures named `if` in column order: 0, 3, 1, 9. Inactive definitions: 0, 3, 0, 0.

## Responsibility discovery

Discovery counts eligible retail definitions with a reviewed mapping, a supporting role, a verified native owner or a justified exclusion. New proposals and unresolved definitions stay in scope. A consolidated scope review establishes a source assignment only. Assignments without a scope or source review remain unresolved. Each definition counts once. Native here counts standalone replacements only. Mapped Q4 and mixed decisions appear under [decision ownership](#decision-ownership).

| Variant | Eligible | Mapped | Supporting | Native | Excluded | New | Unresolved | Discovery |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 3,504 | 1,989 | 824 | 35 | 633 | 0 | 23 | 99.3% |
| JK2MP | 3,382 | 1,360 | 435 | 50 | 1,438 | 0 | 99 | 97.1% |
| JK3SP | 4,675 | 2,931 | 1,256 | 34 | 427 | 0 | 27 | 99.4% |
| JK3MP | 6,006 | 2,880 | 1,021 | 48 | 1,987 | 0 | 70 | 98.8% |

### Consolidated proposals

Of 892 reviewed proposals, 876 retained independent responsibility IDs and 16 joined other responsibilities. New decisions enter the register open. Scope review grants no implementation or playback credit.

| Subsystem | Independent | Joined | Original definitions |
|---|---:|---:|---:|
| [Player](jkx-player-source-inventory.md#scope-player-channel-holds) | 43 | 1 | 174 |
| [Combat](jkx-combat-source-inventory.md#scope-combat-accuracy) | 21 | 1 | 83 |
| [World](jkx-world-source-inventory.md#scope-world-actor-animation-request) | 117 | 5 | 786 |
| [Presentation](jkx-presentation-source-inventory.md#scope-presentation-actor-health-bars) | 238 | 1 | 2404 |
| [Systems](jkx-systems-source-inventory.md#scope-systems-campaign-start) | 17 | 0 | 112 |
| [NPC](jkx-npc-source-inventory.md#scope-npc-alert-renewal) | 151 | 6 | 1010 |
| [Jedi](jkx-jedi-source-inventory.md#scope-jedi-kata-choice) | 7 | 0 | 12 |
| [Saber](jkx-saber-source-inventory.md#scope-saber-hilt-break) | 61 | 0 | 449 |
| [Weapon](jkx-weapon-source-inventory.md#scope-weapon-detpack-cleanup) | 50 | 0 | 337 |
| [Force](jkx-force-source-inventory.md#scope-force-holocron-grant) | 6 | 0 | 34 |
| [Mission](jkx-mission-source-inventory.md#scope-mission-guilt-deadline) | 71 | 0 | 965 |
| [Network](jkx-network-source-inventory.md#scope-network-password-advertisement) | 12 | 0 | 47 |
| [Modes](jkx-modes-source-inventory.md#scope-modes-auto-team) | 41 | 0 | 157 |
| [Bots](jkx-bots-source-inventory.md#scope-bots-delayed-entry) | 14 | 0 | 134 |
| [Vehicle](jkx-vehicle-source-inventory.md#scope-vehicle-death-delay) | 27 | 2 | 160 |

Each independent responsibility counts once per variant. Pending scope stays in the implementation denominator until a source or exclusion is established.

| Variant | Source identified | Excluded | Pending scope |
|---|---:|---:|---:|
| JK2SP | 436 | 269 | 171 |
| JK2MP | 297 | 392 | 187 |
| JK3SP | 628 | 159 | 89 |
| JK3MP | 634 | 116 | 126 |

#### Implementation of consolidated proposals

Only source-identified outcomes enter this table. It includes both native-first and retail-first proposals. A partial match identifies a working subset. Blocked outcomes depend on another system or an inactive path. Runtime verification is counted separately.

| Variant | Sourced outcomes | Implemented | Partial | Missing | Blocked | Open |
|---|---:|---:|---:|---:|---:|---:|
| JK2SP | 436 | 13 | 202 | 113 | 21 | 87 |
| JK2MP | 297 | 4 | 111 | 60 | 60 | 62 |
| JK3SP | 628 | 13 | 263 | 187 | 54 | 111 |
| JK3MP | 634 | 6 | 148 | 212 | 145 | 123 |

### Pending source review

The first two columns count unexamined definitions. Native and mixed leads come from related definitions or callers. Documented dependencies and proposals stay pending even when a caller changes. The register contains 0 distinct proposal IDs. Several definitions can support one proposal. No pending entry earns gameplay credit.

| Variant | Native or mixed leads | Other leads | Proposal definitions | Documented dependencies |
|---|---:|---:|---:|---:|
| JK2SP | 0 | 0 | 0 | 23 |
| JK2MP | 0 | 0 | 0 | 99 |
| JK3SP | 0 | 0 | 0 | 27 |
| JK3MP | 0 | 0 | 0 | 70 |

### Registered progress by subsystem

Cells show **discovery · implementation · runtime verification**. Discovery uses the primary source file's subsystem. Implementation counts completed individual outcomes divided by applicable registered outcomes. Verification counts baseline passes divided by implemented outcomes. N/A means the denominator is zero. These provisional figures do not unlock the weighted milestone.

| Subsystem | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---:|---:|---:|---:|
| Player | 97.1% · 43.9% · 0.0% | 99.0% · 28.2% · 0.0% | 98.3% · 35.0% · 0.0% | 99.7% · 23.4% · 0.0% |
| Combat | 100.0% · 25.0% · 0.0% | 96.4% · 4.2% · 0.0% | 100.0% · 12.0% · 0.0% | 97.7% · 8.0% · 0.0% |
| World | 100.0% · 16.8% · 0.0% | 100.0% · 1.5% · 0.0% | 100.0% · 7.3% · 0.0% | 100.0% · 4.2% · 0.0% |
| Presentation | 98.7% · 7.7% · 0.0% | 91.4% · 3.5% · 0.0% | 98.8% · 5.8% · 0.0% | 96.0% · 2.4% · 0.0% |
| Systems | 99.1% · 44.4% · 0.0% | 96.8% · 31.6% · 0.0% | 99.7% · 37.0% · 0.0% | 98.1% · 30.0% · 0.0% |
| Npc | 99.9% · 24.2% · 0.0% | N/A · 16.7% · 0.0% | 99.7% · 16.7% · 0.0% | 99.7% · 0.0% · N/A |
| Jedi | 100.0% · 79.6% · 0.0% | N/A · 0.0% · N/A | 100.0% · 33.3% · 0.0% | N/A · 0.0% · N/A |
| Saber | 100.0% · 53.4% · 0.0% | 100.0% · 33.3% · 0.0% | 99.7% · 23.4% · 0.0% | 100.0% · 4.7% · 0.0% |
| Weapon | 100.0% · 42.9% · 0.0% | 100.0% · 43.4% · 0.0% | 100.0% · 41.2% · 0.0% | 100.0% · 27.3% · 0.0% |
| Force | N/A · 37.0% · 0.0% | 100.0% · 24.3% · 0.0% | N/A · 40.6% · 0.0% | 100.0% · 15.0% · 0.0% |
| Mission | 100.0% · 33.3% · 0.0% | N/A · 0.0% · N/A | 100.0% · 35.9% · 0.0% | 99.7% · 0.0% · N/A |
| Network | 100.0% · 0.0% · N/A | 100.0% · 38.1% · 0.0% | 100.0% · 0.0% · N/A | 99.1% · 19.2% · 0.0% |
| Modes | 60.0% · 0.0% · N/A | 100.0% · 7.0% · 0.0% | 60.0% · 0.0% · N/A | 100.0% · 12.3% · 0.0% |
| Bots | N/A · N/A · N/A | 99.7% · 22.0% · 0.0% | N/A · N/A · N/A | 99.7% · 14.0% · 0.0% |
| Vehicle | 100.0% · 20.0% · 0.0% | N/A · 0.0% · N/A | 97.9% · 18.8% · 0.0% | 98.7% · 0.0% · N/A |
| All | 99.3% · 29.3% · 0.0% | 97.1% · 16.2% · 0.0% | 99.4% · 21.3% · 0.0% | 98.8% · 7.3% · 0.0% |

## JKX reverse discovery

Of 2,313 indexed functions under `src/game/jkx/`, 766 have an owner or block link. Reverse triage covers 1,634 functions, including 1,547 without those links. 0 have neither. A function can contain several decisions. These figures describe traceability only.

| Variant | Linked | JKX decisions | Supporting | Mixed | Pending | Registered IDs | Proposed IDs |
|---|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 481 | 561 | 342 | 94 | 0 | 193 | 0 |
| JK2MP | 231 | 241 | 118 | 13 | 0 | 73 | 0 |
| JK3SP | 514 | 750 | 354 | 92 | 0 | 227 | 0 |
| JK3MP | 283 | 286 | 125 | 17 | 0 | 88 | 0 |

Run `--discover-jkx` for the local function inventory, Git line attribution and caller leads. Only explicit review records identify JKX policy. Links, file locations and lexical calls do not establish ownership or behavior. Unlisted variants remain unassessed by this pass.

Of 100 consolidated JKX proposals, 81 have independent scope, 12 join another responsibility and 7 are unscored JKX extensions. Scope review grants no implementation credit.

Each independent JKX proposal has one retail scope decision per variant. A source identifies where to compare behavior. Pending scope remains open.

| Variant | Source identified | Excluded | Pending scope | Pending comparisons |
|---|---:|---:|---:|---|
| JK2SP | 52 | 27 | 2 | [`mission.score-crossfade`](jkx-mission-source-inventory.md#reverse-mission-score-crossfade), [`mission.score-exit`](jkx-mission-source-inventory.md#reverse-mission-score-exit) |
| JK2MP | 20 | 61 | 0 | — |
| JK3SP | 72 | 7 | 2 | [`mission.score-crossfade`](jkx-mission-source-inventory.md#reverse-mission-score-crossfade), [`mission.score-exit`](jkx-mission-source-inventory.md#reverse-mission-score-exit) |
| JK3MP | 53 | 26 | 2 | [`force.hold-immunity`](jkx-force-source-inventory.md#reverse-force-hold-immunity), [`weapon.npc-charge`](jkx-weapon-source-inventory.md#reverse-weapon-npc-charge) |

Across titles, 1,044 functions supply JKX decisions, 466 support them, 113 involve mixed policy and 11 need further investigation. Pending entries without a known variant contribute only to the overall count. Linked functions can also have reverse findings.

JKX decisions touch 296 registered responsibilities and 0 proposals outside the scored register. Each row counts distinct JKX decision functions. Proposal names use the subsystem prefix in the first column.

| Subsystem | JK2SP | JK2MP | JK3SP | JK3MP | Pending proposals |
|---|---:|---:|---:|---:|---|
| player | 19 | 15 | 36 | 15 | — |
| combat | 15 | 0 | 15 | 0 | — |
| world | 26 | 4 | 5 | 4 | — |
| presentation | 23 | 16 | 26 | 16 | — |
| systems | 4 | 4 | 6 | 4 | — |
| npc | 108 | 2 | 159 | 2 | — |
| jedi | 66 | 0 | 85 | 0 | — |
| saber | 150 | 51 | 172 | 61 | — |
| weapon | 62 | 64 | 75 | 70 | — |
| force | 35 | 26 | 60 | 36 | — |
| mission | 46 | 0 | 56 | 0 | — |
| network | 0 | 29 | 0 | 30 | — |
| modes | 0 | 2 | 0 | 14 | — |
| bots | 0 | 28 | 0 | 34 | — |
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
| [Player](jkx-player-source-inventory.md) | 79 | 161 · 98/243 · 28/65 | 82 · 64/203 · 20/69 | 154 · 102/361 · 25.13/75 | 89 · 79/341 · 18/75 |
| [Combat](jkx-combat-source-inventory.md) | 28 | 25 · 14/42 · 5.5/23 | 14 · 10/28 · 0.5/23 | 25 · 15/46 · 2.5/24 | 17 · 14/43 · 1.5/24 |
| [World](jkx-world-source-inventory.md) | 144 | 138 · 42/291 · 24.33/146 | 124 · 25/160 · 2/134 | 144 · 45/340 · 12/149 | 131 · 36/280 · 6/140 |
| [Presentation](jkx-presentation-source-inventory.md) | 276 | 271 · 70/818 · 15/208 | 232 · 81/687 · 7.5/228 | 271 · 76/897 · 12.5/224 | 234 · 77/875 · 4.83/250 |
| [Systems](jkx-systems-source-inventory.md) | 26 | 79 · 15/230 · 11.5/27 | 50 · 11/1060 · 5.5/18 | 115 · 15/778 · 9.5/27 | 60 · 26/1272 · 5.5/19 |
| [Npc](jkx-npc-source-inventory.md) | 242 | 603 · 121/703 · 45.17/194 | 0 · N/A · 1/6 | 543 · 155/907 · 37.67/246 | 609 · 177/726 · 0/210 |
| [Jedi](jkx-jedi-source-inventory.md) | 54 | 56 · 55/56 · 39/49 | 0 · N/A · 0/1 | 52 · 59/84 · 19/57 | 0 · N/A · 0/52 |
| [Saber](jkx-saber-source-inventory.md) | 126 | 65 · 61/65 · 47.5/89 | 23 · 39/46 · 30.5/91 | 86 · 73/307 · 29.5/125 | 51 · 50/326 · 6.5/130 |
| [Weapon](jkx-weapon-source-inventory.md) | 92 | 94 · 46/174 · 30/70 | 76 · 62/120 · 33/76 | 90 · 49/194 · 33/80 | 77 · 72/164 · 24/88 |
| [Force](jkx-force-source-inventory.md) | 32 | 0 · N/A · 8/24 | 22 · 44/62 · 7/34 | 0 · N/A · 11.67/29 | 21 · 44/67 · 5.33/37 |
| [Mission](jkx-mission-source-inventory.md) | 125 | 66 · 64/800 · 39.83/128 | 0 · N/A · 0/4 | 61 · 63/581 · 39.78/141 | 56 · 28/767 · 0/73 |
| [Network](jkx-network-source-inventory.md) | 23 | 34 · 3/67 · 0/1 | 28 · 12/71 · 8/21 | 35 · 4/80 · 0/1 | 28 · 15/112 · 5/27 |
| [Modes](jkx-modes-source-inventory.md) | 60 | 5 · 2/5 · 0/2 | 6 · 8/41 · 3/44 | 5 · 2/5 · 0/2 | 6 · 10/40 · 7/64 |
| [Bots](jkx-bots-source-inventory.md) | 39 | 0 · N/A · — | 181 · 80/904 · 9/41 | 0 · N/A · — | 175 · 55/915 · 6/43 |
| [Vehicle](jkx-vehicle-source-inventory.md) | 37 | 10 · 1/10 · 2/7 | 0 · N/A · 0/1 | 21 · 8/95 · 12/40 | 3 · 5/78 · 0/37 |

Vehicles, customization and loadouts require explicit scope review before approval.

## Outcast crosswalk coverage

Each row counts distinct retail definitions paired with JKX in that report. A function can appear in several reports. The milestone counts it once. Assignment links a function to a responsibility. Review also includes partial and native findings. Neither establishes gameplay verification. Unnumbered findings and name candidates remain outside this table.

| Report | Paired | Assigned | Unassigned | Reviewed |
|---|---:|---:|---:|---:|
| [MP crosswalk](../../tools/jkx/jk2mp_crosswalk.txt) | 264 | 235 | 29 | 264 |
| [Combat](jkx-combat-source-inventory.md) | 5 | 5 | 0 | 5 |
| [Force](jkx-force-source-inventory.md) | 30 | 30 | 0 | 30 |
| [Jedi](jkx-jedi-source-inventory.md) | 57 | 57 | 0 | 57 |
| [Mission](jkx-mission-source-inventory.md) | 65 | 62 | 3 | 60 |
| [Npc](jkx-npc-source-inventory.md) | 84 | 84 | 0 | 83 |
| [Player](jkx-player-source-inventory.md) | 13 | 13 | 0 | 13 |
| [Presentation](jkx-presentation-source-inventory.md) | 28 | 26 | 2 | 26 |
| [Saber](jkx-saber-source-inventory.md) | 226 | 226 | 0 | 215 |
| [Systems](jkx-systems-source-inventory.md) | 17 | 16 | 1 | 16 |
| [Weapon](jkx-weapon-source-inventory.md) | 49 | 49 | 0 | 48 |
| [World](jkx-world-source-inventory.md) | 22 | 22 | 0 | 22 |

## Registered outcome weight

Recorded evidence comes from earlier reports. Only a passing run for the review baseline counts as verified. Fixture links identify available checks.

| Variant | Budget | Implemented | Partial | Missing | Blocked | Open | Recorded | Verified | Failed | Stale |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 1033 | 295.83 | 259.67 | 129 | 22.5 | 326 | 56.5 | 0 | 0 | 0 |
| JK2MP | 791 | 127 | 221.5 | 100.33 | 60 | 282.17 | 57.5 | 0 | 0 | 0 |
| JK3SP | 1220 | 244.24 | 392.92 | 239.33 | 55 | 288.5 | 46.43 | 0 | 0 | 0 |
| JK3MP | 1269 | 89.67 | 321.67 | 394 | 145 | 318.67 | 39.83 | 0 | 0 | 0 |

## Outcast SP outcome audit

These are unweighted counts of individual JK2SP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|
| Player | 29 | 11 | 2 | 1 | 23 | 5 | 0 |
| Combat | 6 | 8 | 2 | 0 | 8 | 0 | 0 |
| World | 25 | 31 | 39 | 0 | 54 | 2 | 0 |
| Presentation | 16 | 58 | 18 | 13 | 104 | 2 | 0 |
| Systems | 12 | 7 | 0 | 0 | 8 | 2 | 0 |
| Npc | 48 | 49 | 41 | 6 | 54 | 13 | 0 |
| Jedi | 39 | 2 | 0 | 0 | 8 | 9 | 0 |
| Saber | 47 | 13 | 0 | 0 | 28 | 15 | 0 |
| Weapon | 30 | 25 | 4 | 0 | 11 | 5 | 0 |
| Force | 10 | 13 | 1 | 0 | 3 | 1 | 0 |
| Mission | 45 | 40 | 24 | 0 | 26 | 1 | 0 |
| Network | 0 | 0 | 0 | 1 | 0 | 0 | 0 |
| Modes | 0 | 0 | 0 | 0 | 2 | 0 | 0 |
| Vehicle | 1 | 3 | 0 | 1 | 0 | 0 | 0 |
| Total | 308 | 260 | 131 | 22 | 329 | 55 | 0 |

## Outcast MP outcome audit

These are unweighted counts of individual JK2MP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|
| Player | 20 | 12 | 7 | 0 | 32 | 2 | 0 |
| Combat | 1 | 9 | 0 | 2 | 12 | 0 | 0 |
| World | 2 | 5 | 36 | 15 | 78 | 0 | 0 |
| Presentation | 8 | 87 | 25 | 33 | 78 | 2 | 0 |
| Systems | 6 | 5 | 1 | 0 | 7 | 1 | 0 |
| Npc | 1 | 0 | 0 | 0 | 5 | 0 | 0 |
| Jedi | 0 | 0 | 1 | 0 | 0 | 0 | 0 |
| Saber | 30 | 26 | 2 | 0 | 32 | 15 | 0 |
| Weapon | 33 | 29 | 1 | 4 | 9 | 17 | 0 |
| Force | 9 | 12 | 13 | 0 | 3 | 9 | 0 |
| Mission | 0 | 1 | 2 | 0 | 1 | 0 | 0 |
| Network | 8 | 7 | 1 | 0 | 5 | 1 | 0 |
| Modes | 3 | 13 | 9 | 6 | 12 | 1 | 0 |
| Bots | 9 | 19 | 4 | 0 | 9 | 2 | 0 |
| Vehicle | 0 | 0 | 0 | 0 | 1 | 0 | 0 |
| Total | 130 | 225 | 102 | 60 | 284 | 50 | 0 |

## Academy SP outcome audit

These are unweighted counts of individual JK3SP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|
| Player | 28 | 23 | 4 | 3 | 22 | 9 | 0 |
| Combat | 3 | 13 | 0 | 2 | 7 | 0 | 0 |
| World | 11 | 21 | 71 | 6 | 42 | 4 | 0 |
| Presentation | 13 | 79 | 24 | 27 | 82 | 2 | 0 |
| Systems | 10 | 8 | 1 | 0 | 8 | 3 | 0 |
| Npc | 42 | 72 | 76 | 3 | 59 | 2 | 0 |
| Jedi | 19 | 25 | 4 | 0 | 9 | 0 | 0 |
| Saber | 29 | 52 | 29 | 0 | 14 | 3 | 0 |
| Weapon | 33 | 29 | 4 | 6 | 8 | 6 | 0 |
| Force | 13 | 16 | 1 | 0 | 2 | 5 | 0 |
| Mission | 60 | 48 | 27 | 0 | 32 | 14 | 0 |
| Network | 0 | 0 | 0 | 1 | 0 | 0 | 0 |
| Modes | 0 | 0 | 0 | 0 | 2 | 0 | 0 |
| Vehicle | 6 | 11 | 1 | 7 | 7 | 1 | 0 |
| Total | 267 | 397 | 242 | 55 | 294 | 49 | 0 |

## Academy MP outcome audit

These are unweighted counts of individual JK3MP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|
| Player | 18 | 20 | 5 | 4 | 30 | 0 | 0 |
| Combat | 2 | 10 | 0 | 2 | 11 | 1 | 0 |
| World | 6 | 15 | 50 | 7 | 64 | 3 | 0 |
| Presentation | 6 | 92 | 40 | 46 | 69 | 1 | 0 |
| Systems | 6 | 6 | 1 | 4 | 3 | 1 | 0 |
| Npc | 0 | 1 | 110 | 50 | 53 | 0 | 0 |
| Jedi | 0 | 0 | 40 | 0 | 12 | 0 | 0 |
| Saber | 6 | 62 | 39 | 1 | 21 | 2 | 0 |
| Weapon | 24 | 39 | 6 | 9 | 10 | 3 | 0 |
| Force | 6 | 20 | 10 | 0 | 4 | 5 | 0 |
| Mission | 0 | 2 | 63 | 0 | 9 | 0 | 0 |
| Network | 5 | 12 | 3 | 0 | 6 | 1 | 0 |
| Modes | 8 | 24 | 16 | 3 | 14 | 5 | 0 |
| Bots | 6 | 24 | 5 | 1 | 7 | 3 | 0 |
| Vehicle | 0 | 0 | 6 | 18 | 7 | 0 | 0 |
| Total | 93 | 327 | 394 | 145 | 320 | 25 | 0 |

## Decision ownership

Count each registered outcome once, including partial work. Q4 owns inherited decisions, JKX owns mod decisions even when calling native services, and Q4+JKX means both supply rules. Retain and extract subdivide the mixed column. SDK share counts Q4 and mixed among attributed outcomes only. Missing and unresolved stay visible. Exclusions are omitted. These unweighted counts measure neither code volume nor parity.

| Variant | Q4 | Q4+JKX | JKX | Missing | Unresolved | Retain | Extract | SDK share |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 84 | 41 | 443 | 131 | 351 | 41 | 0 | 22.0% |
| JK2MP | 124 | 27 | 203 | 102 | 345 | 24 | 3 | 42.7% |
| JK3SP | 85 | 49 | 529 | 242 | 350 | 49 | 0 | 20.2% |
| JK3MP | 128 | 43 | 249 | 394 | 465 | 43 | 0 | 40.7% |

Generate the local reports for per-responsibility decisions. Cells give Q4 / Q4+JKX / JKX counts. A dash means no attributed outcomes.

| Subsystem | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---|---|---|---|
| [Bots](jkx-bots-source-inventory.md) | — | 4 / 4 / 20 | — | 3 / 3 / 24 |
| [Combat](jkx-combat-source-inventory.md) | 6 / 2 / 6 | 9 / 1 / 0 | 7 / 2 / 7 | 8 / 1 / 3 |
| [Force](jkx-force-source-inventory.md) | 0 / 0 / 23 | 0 / 0 / 21 | 0 / 0 / 29 | 0 / 0 / 26 |
| [Jedi](jkx-jedi-source-inventory.md) | 0 / 0 / 41 | — | 0 / 0 / 44 | — |
| [Mission](jkx-mission-source-inventory.md) | 2 / 6 / 77 | 1 / 0 / 0 | 3 / 7 / 98 | 1 / 0 / 1 |
| [Modes](jkx-modes-source-inventory.md) | — | 14 / 1 / 1 | — | 10 / 13 / 9 |
| [Network](jkx-network-source-inventory.md) | — | 8 / 2 / 4 | — | 8 / 2 / 7 |
| [Npc](jkx-npc-source-inventory.md) | 6 / 3 / 88 | 0 / 0 / 1 | 8 / 3 / 102 | 0 / 0 / 1 |
| [Player](jkx-player-source-inventory.md) | 17 / 6 / 17 | 20 / 3 / 9 | 16 / 8 / 27 | 20 / 5 / 13 |
| [Presentation](jkx-presentation-source-inventory.md) | 30 / 3 / 41 | 54 / 2 / 39 | 31 / 5 / 56 | 57 / 2 / 39 |
| [Saber](jkx-saber-source-inventory.md) | 0 / 0 / 60 | 0 / 0 / 56 | 0 / 0 / 81 | 0 / 0 / 68 |
| [Systems](jkx-systems-source-inventory.md) | 6 / 9 / 4 | 6 / 3 / 2 | 6 / 9 / 3 | 6 / 3 / 3 |
| [Vehicle](jkx-vehicle-source-inventory.md) | 0 / 0 / 4 | — | 0 / 2 / 15 | — |
| [Weapon](jkx-weapon-source-inventory.md) | 6 / 6 / 43 | 4 / 9 / 49 | 4 / 5 / 53 | 3 / 10 / 50 |
| [World](jkx-world-source-inventory.md) | 11 / 6 / 39 | 4 / 2 / 1 | 10 / 8 / 14 | 12 / 4 / 5 |

### Academy ownership planning

One plan per applicable responsibility. Confirmed requires a matching observed path. Expected records a proposed owner supported by retail evidence. Undecided leaves the choice open. Plans contribute zero coverage or verification credit.

| Variant | Confirmed Q4 | Confirmed mixed | Confirmed JKX | Expected Q4 | Expected mixed | Expected JKX | Undecided |
|---|---:|---:|---:|---:|---:|---:|---:|
| JK3SP | 3 | 5 | 26 | 0 | 0 | 1 | 1092 |
| JK3MP | 3 | 0 | 1 | 0 | 1 | 2 | 1158 |

## Semantic blocks

1397 explicit mappings · 1266 whole function · 131 partial function · 177 common · 613 specialized.

9,845 indexed symbols · 110,280 syntactic selections including function bodies. These are unreviewed working-reference and JKX candidates.

1749 unchanged | 269 relocated | 0 modified | 0 extracted | 0 ambiguous | 0 missing | 0 unavailable

0 invalidated review axes across 0 responsibilities. Prior evidence stays in the register.

| Variant | Explicit | Owner candidate | Ambiguous | Unmapped | Excluded |
|---|---:|---:|---:|---:|---:|
| jk2mp | 308 | 0 | 0 | 419 | 656 |
| jk2sp | 485 | 4 | 0 | 461 | 433 |
| jk3mp | 366 | 1 | 0 | 798 | 218 |
| jk3sp | 559 | 15 | 0 | 553 | 256 |

Each row counts responsibilities once. An explicit range can cover only part of one decision. Candidates include owner-only suggestions. No candidate changes implementation or review scores.


## Source reconciliation

Schema 4 tracks three independent reviews per variant. Counts below are pending records, including exclusions. Existing implementation scores and historical gameplay observations remain separate. A pending review neither grants nor removes credit.

| Variant | Structure | Call tree | Behavior | Any pending | Of which excluded |
|---|---:|---:|---:|---:|---:|
| JK2SP | 961 | 960 | 649 | 962 | 296 |
| JK2MP | 961 | 959 | 789 | 961 | 453 |
| JK3SP | 963 | 959 | 525 | 963 | 166 |
| JK3MP | 961 | 960 | 600 | 962 | 142 |

Use `python tools/jkx/sourcemap.py --audit` for the queue keyed by variant and responsibility. Each axis starts as `pending`. Replace only reviewed axes with an object containing `result`, `notes` and an `evidence` report heading (file.md#anchor). For excluded rows confirm the exclusion with result `excluded`. Reopen a review by resetting that axis to `pending`.

- **Structure** adds `bindings` mapping every source symbol to an array of resolved JKX or SDK symbols. Use direct, split, merged, mixed, native or missing. An empty array records a missing path.
- **Call tree** records matched, adapted, different or missing. Compare ordered calls, title dispatch, early returns and state changes against the release and clean OpenJK.
- **Behavior** records matched, partial, different or missing. Account for each outcome and distinguish source conclusions from live evidence. Update the existing outcome fields separately.

## Responsibility evidence

1383 responsibilities across 15 subsystems. Recorded revisions identify the report containing the observation. Open entries require comparison even if the variants share a function name.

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
