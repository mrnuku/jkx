# JKX gameplay sourcemap

Review baseline `b8d3fe851`. JK2SP `260c59c2` · JK2MP `85f5846` · JK3SP `260c59c2` · JK3MP `260c59c2`

[60% review criteria](roadmap/jkx.md#phase-3--60-architecture-review) · [Refresh and local reports](#reproduction) · [Campaign evidence](jkx-sp-sourcemap.md) · [Multiplayer evidence](jkx-mp-sourcemap.md)

## Milestone

Pending means the responsibility register is incomplete. Only approved scope unlocks milestone percentages. Each variant must reach 60% independently and pass the roadmap's gameplay and system gates.

| Variant | Cited | Cross-linked¹ | Reviewed / eligible | Assigned | Unassigned | Implementation | Verified / implemented | Verified / scope | Change | 60% score |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| JK2SP | 1,607 | 496 | 630 / 3,574 | 2,065 | 1,509 | Pending | Pending | Pending | — | Pending |
| JK2MP | 838 | 281 | 460 / 3,382 | 1,362 | 2,020 | Pending | Pending | Pending | — | Pending |
| JK3SP | 1,602 | — | 703 / 4,678 | 2,939 | 1,739 | Pending | Pending | Pending | — | Pending |
| JK3MP | 1,557 | — | 718 / 6,006 | 2,884 | 3,122 | Pending | Pending | Pending | — | Pending |

¹ Cross-linked counts distinct Outcast definitions listed with JKX functions in numbered SP rows or MP decision, partial and native mappings. This includes adjacent responsibilities and partial ports. Each definition counts once even when several reports cite it. Academy lacks this structured pairing import. Cited includes name candidates. Assigned counts distinct source definitions attached to registered responsibilities, including unresolved candidates. Reviewed counts semantic dispositions imported from the JK2MP crosswalk plus explicit definition reviews, counted once. Other prose findings await indexing. An unassigned definition may already have working code.

Excluded parser captures named `if` in column order: 0, 3, 1, 9. Inactive definitions: 0, 3, 0, 0.

## Responsibility discovery

Discovery counts eligible retail definitions with a reviewed mapping, a supporting role, a verified native owner or a justified exclusion. New proposals and unresolved definitions stay in scope. A consolidated scope review establishes a source assignment only. Assignments without a scope or source review remain unresolved. Each definition counts once. Native here counts standalone replacements only. Mapped Q4 and mixed decisions appear under [decision ownership](#decision-ownership).

| Variant | Eligible | Mapped | Supporting | Native | Excluded | New | Unresolved | Discovery |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 3,574 | 2,063 | 820 | 35 | 633 | 0 | 23 | 99.4% |
| JK2MP | 3,382 | 1,362 | 433 | 50 | 1,438 | 0 | 99 | 97.1% |
| JK3SP | 4,678 | 2,936 | 1,254 | 34 | 427 | 0 | 27 | 99.4% |
| JK3MP | 6,006 | 2,883 | 1,018 | 48 | 1,987 | 0 | 70 | 98.8% |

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
| JK2SP | 507 | 369 | 0 |
| JK2MP | 336 | 540 | 0 |
| JK3SP | 663 | 213 | 0 |
| JK3MP | 673 | 203 | 0 |

#### Implementation of consolidated proposals

Only source-identified outcomes enter this table. It includes both native-first and retail-first proposals. A partial match identifies a working subset. Blocked outcomes need additional evidence. Inactive retail branches remain uncredited.

| Variant | Sourced outcomes | Implemented | Partial | Missing | Blocked | Inactive | Open |
|---|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 507 | 178 | 212 | 97 | 0 | 20 | 0 |
| JK2MP | 336 | 104 | 154 | 69 | 1 | 8 | 0 |
| JK3SP | 663 | 197 | 268 | 174 | 2 | 22 | 0 |
| JK3MP | 673 | 136 | 197 | 314 | 3 | 23 | 0 |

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
| Player | 97.1% · 93.2% · 0.0% | 99.0% · 91.1% · 0.0% | 98.3% · 90.0% · 0.0% | 99.7% · 75.7% · 0.0% |
| Combat | 100.0% · 95.5% · 0.0% | 96.4% · 90.0% · 0.0% | 100.0% · 96.0% · 0.0% | 97.7% · 95.7% · 0.0% |
| World | 100.0% · 94.4% · 0.0% | 100.0% · 93.1% · 0.0% | 100.0% · 86.5% · 0.0% | 100.0% · 80.7% · 0.0% |
| Presentation | 98.7% · 12.1% · 0.0% | 91.4% · 6.6% · 0.0% | 98.8% · 10.9% · 0.0% | 96.0% · 4.3% · 0.0% |
| Systems | 99.3% · 66.7% · 0.0% | 96.8% · 43.8% · 0.0% | 99.7% · 63.0% · 0.0% | 98.1% · 30.0% · 0.0% |
| Npc | 99.9% · 32.1% · 0.0% | N/A · 33.3% · 0.0% | 99.7% · 22.4% · 0.0% | 99.7% · 0.0% · N/A |
| Jedi | 100.0% · 89.1% · 0.0% | N/A · 0.0% · N/A | 100.0% · 38.6% · 0.0% | N/A · 0.0% · N/A |
| Saber | 100.0% · 68.4% · 0.0% | 100.0% · 43.8% · 0.0% | 99.7% · 25.0% · 0.0% | 100.0% · 6.5% · 0.0% |
| Weapon | 100.0% · 94.0% · 0.0% | 100.0% · 89.0% · 0.0% | 100.0% · 93.6% · 0.0% | 100.0% · 81.6% · 0.0% |
| Force | N/A · 88.5% · 0.0% | 100.0% · 88.9% · 0.0% | N/A · 84.4% · 0.0% | 100.0% · 82.1% · 0.0% |
| Mission | 100.0% · 42.7% · 0.0% | N/A · 25.0% · 0.0% | 100.0% · 46.0% · 0.0% | 99.7% · 0.0% · N/A |
| Network | 100.0% · 0.0% · N/A | 100.0% · 42.1% · 0.0% | 100.0% · 0.0% · N/A | 99.1% · 19.2% · 0.0% |
| Modes | 60.0% · 0.0% · N/A | 100.0% · 7.1% · 0.0% | 60.0% · 0.0% · N/A | 100.0% · 13.8% · 0.0% |
| Bots | N/A · N/A · N/A | 99.7% · 27.5% · 0.0% | N/A · N/A · N/A | 99.7% · 18.6% · 0.0% |
| Vehicle | 100.0% · 20.0% · 0.0% | N/A · 0.0% · N/A | 97.9% · 21.9% · 0.0% | 98.7% · 0.0% · N/A |
| All | 99.4% · 55.7% · 0.0% | 97.1% · 47.3% · 0.0% | 99.4% · 45.5% · 0.0% | 98.8% · 26.2% · 0.0% |

## JKX reverse discovery

Of 4,960 indexed functions under `src/game/jkx/`, 2,561 have an owner or block link. Reverse triage covers 1,632 functions, including 1,309 without those links. 1,090 have neither. A function can contain several decisions. These figures describe traceability only.

| Variant | Linked | JKX decisions | Supporting | Mixed | Pending | Registered IDs | Proposed IDs |
|---|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 1357 | 568 | 342 | 93 | 0 | 194 | 0 |
| JK2MP | 1027 | 251 | 118 | 13 | 0 | 78 | 0 |
| JK3SP | 1595 | 754 | 358 | 91 | 0 | 229 | 0 |
| JK3MP | 1312 | 291 | 125 | 17 | 0 | 93 | 0 |

Run `--discover-jkx` for the local function inventory, Git line attribution and caller leads. Only explicit review records identify JKX policy. Links, file locations and lexical calls do not establish ownership or behavior. Unlisted variants remain unassessed by this pass.

Of 100 consolidated JKX proposals, 81 have independent scope, 12 join another responsibility and 7 are unscored JKX extensions. Scope review grants no implementation credit.

Each independent JKX proposal has one retail scope decision per variant. A source identifies where to compare behavior. Pending scope remains open.

| Variant | Source identified | Excluded | Pending scope | Pending comparisons |
|---|---:|---:|---:|---|
| JK2SP | 54 | 27 | 0 | — |
| JK2MP | 20 | 61 | 0 | — |
| JK3SP | 74 | 7 | 0 | — |
| JK3MP | 53 | 28 | 0 | — |

Across titles, 1,044 functions supply JKX decisions, 465 support them, 112 involve mixed policy and 11 need further investigation. Pending entries without a known variant contribute only to the overall count. Linked functions can also have reverse findings.

JKX decisions touch 298 registered responsibilities and 0 proposals outside the scored register. Each row counts distinct JKX decision functions. Proposal names use the subsystem prefix in the first column.

| Subsystem | JK2SP | JK2MP | JK3SP | JK3MP | Pending proposals |
|---|---:|---:|---:|---:|---|
| player | 21 | 17 | 36 | 18 | — |
| combat | 15 | 0 | 15 | 0 | — |
| world | 27 | 4 | 7 | 5 | — |
| presentation | 23 | 16 | 26 | 16 | — |
| systems | 4 | 4 | 6 | 4 | — |
| npc | 108 | 2 | 159 | 2 | — |
| jedi | 66 | 0 | 85 | 0 | — |
| saber | 150 | 52 | 172 | 61 | — |
| weapon | 65 | 64 | 75 | 70 | — |
| force | 37 | 33 | 62 | 37 | — |
| mission | 45 | 0 | 56 | 0 | — |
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

Each cell shows raw citations · reviewed / eligible definitions by primary source file · implemented / registered outcome weight by responsibility. A dash means no budget registered. Partial, missing, blocked, inactive and open outcomes earn no implementation credit. A narrow pilot can cover its entire budget while most of a subsystem remains unreviewed.

| Subsystem | Responsibilities | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---:|---:|---:|---:|---:|
| [Player](jkx-player-source-inventory.md) | 79 | 161 · 99/243 · 54/58 | 82 · 65/203 · 49.33/54 | 154 · 103/361 · 67/75 | 89 · 79/341 · 51.33/68 |
| [Combat](jkx-combat-source-inventory.md) | 28 | 25 · 14/42 · 20/21 | 14 · 10/28 · 17/19 | 25 · 15/46 · 23/24 | 17 · 14/43 · 21/22 |
| [World](jkx-world-source-inventory.md) | 144 | 138 · 73/291 · 114/121 | 124 · 44/160 · 65/70 | 144 · 76/340 · 120/139 | 131 · 62/280 · 86.5/107 |
| [Presentation](jkx-presentation-source-inventory.md) | 276 | 271 · 70/818 · 20/173 | 232 · 82/687 · 12.5/194 | 271 · 76/897 · 20.5/192 | 234 · 79/875 · 8.83/230 |
| [Systems](jkx-systems-source-inventory.md) | 26 | 79 · 16/297 · 18/27 | 50 · 13/1060 · 6/15 | 115 · 16/778 · 17/27 | 60 · 28/1272 · 5.5/19 |
| [Npc](jkx-npc-source-inventory.md) | 242 | 603 · 123/703 · 58.17/186 | 0 · N/A · 1/3 | 543 · 156/907 · 50.67/240 | 609 · 177/726 · 0/197 |
| [Jedi](jkx-jedi-source-inventory.md) | 54 | 56 · 55/56 · 41/46 | 0 · N/A · 0/1 | 52 · 59/84 · 22/57 | 0 · N/A · 0/46 |
| [Saber](jkx-saber-source-inventory.md) | 126 | 65 · 61/65 · 52.5/77 | 23 · 39/46 · 32.5/74 | 86 · 73/307 · 31.5/125 | 51 · 50/326 · 8.5/125 |
| [Weapon](jkx-weapon-source-inventory.md) | 92 | 94 · 46/174 · 63/67 | 76 · 62/120 · 65/73 | 90 · 49/194 · 73/78 | 77 · 72/164 · 71/87 |
| [Force](jkx-force-source-inventory.md) | 32 | 0 · N/A · 20.33/23 | 22 · 45/62 · 29.33/33 | 0 · N/A · 24.33/29 | 21 · 44/67 · 29.67/36 |
| [Mission](jkx-mission-source-inventory.md) | 125 | 66 · 67/803 · 50.83/124 | 0 · N/A · 1/4 | 61 · 66/584 · 54.28/137 | 56 · 28/767 · 0/73 |
| [Network](jkx-network-source-inventory.md) | 23 | 34 · 3/67 · 0/1 | 28 · 12/71 · 8/19 | 35 · 4/80 · 0/1 | 28 · 15/112 · 5/27 |
| [Modes](jkx-modes-source-inventory.md) | 60 | 5 · 2/5 · 0/2 | 6 · 8/41 · 3/43 | 5 · 2/5 · 0/2 | 6 · 10/40 · 8/64 |
| [Bots](jkx-bots-source-inventory.md) | 39 | 0 · N/A · — | 181 · 80/904 · 11/40 | 0 · N/A · — | 175 · 55/915 · 8/43 |
| [Vehicle](jkx-vehicle-source-inventory.md) | 37 | 10 · 1/10 · 2/7 | 0 · N/A · 0/1 | 21 · 8/95 · 13/40 | 3 · 5/78 · 0/36 |

Vehicles, customization and loadouts require explicit scope review before approval.

## Outcast crosswalk coverage

Each row counts distinct retail definitions paired with JKX in that report. A function can appear in several reports. The milestone counts it once. Assignment links a function to a responsibility. Review also includes partial and native findings. Neither establishes gameplay verification. Unnumbered findings and name candidates remain outside this table.

| Report | Paired | Assigned | Unassigned | Reviewed |
|---|---:|---:|---:|---:|
| [MP crosswalk](../../tools/jkx/jk2mp_crosswalk.txt) | 281 | 252 | 29 | 281 |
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

Recorded evidence comes from earlier reports. Only a passing run for the review baseline counts as verified. Inactive identifies a source branch with no operative caller or no effect in the pinned variant. It stays in the denominator without credit. Use blocked when reachability is uncertain. An absent JKX prerequisite alone does not make retail behavior inactive.

| Variant | Budget | Implemented | Partial | Missing | Blocked | Inactive | Open | Recorded | Verified | Failed | Stale |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 933 | 513.83 | 278.67 | 120.5 | 0 | 20 | 0 | 91.5 | 0 | 0 | 0 |
| JK2MP | 643 | 300.67 | 242.67 | 88 | 1 | 10.67 | 0 | 82.83 | 0 | 0 | 0 |
| JK3SP | 1166 | 516.28 | 408.39 | 216.33 | 2 | 23 | 0 | 87.43 | 0 | 0 | 0 |
| JK3MP | 1180 | 303.33 | 344 | 503 | 4 | 25.67 | 0 | 70.17 | 0 | 0 | 0 |

## Outcast SP outcome audit

These are unweighted counts of individual JK2SP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Inactive | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Player | 55 | 3 | 0 | 0 | 1 | 0 | 9 | 0 |
| Combat | 21 | 1 | 0 | 0 | 0 | 0 | 8 | 0 |
| World | 117 | 2 | 0 | 0 | 5 | 0 | 19 | 0 |
| Presentation | 21 | 111 | 39 | 0 | 3 | 0 | 2 | 0 |
| Systems | 18 | 7 | 2 | 0 | 0 | 0 | 2 | 0 |
| Npc | 61 | 64 | 55 | 0 | 10 | 0 | 13 | 0 |
| Jedi | 41 | 5 | 0 | 0 | 0 | 0 | 9 | 0 |
| Saber | 52 | 23 | 1 | 0 | 0 | 0 | 15 | 0 |
| Weapon | 63 | 3 | 0 | 0 | 1 | 0 | 9 | 0 |
| Force | 23 | 3 | 0 | 0 | 0 | 0 | 1 | 0 |
| Mission | 56 | 52 | 23 | 0 | 0 | 0 | 1 | 0 |
| Network | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| Modes | 0 | 2 | 0 | 0 | 0 | 0 | 0 | 0 |
| Vehicle | 1 | 3 | 1 | 0 | 0 | 0 | 0 | 0 |
| Total | 529 | 280 | 121 | 0 | 20 | 0 | 88 | 0 |

## Outcast MP outcome audit

These are unweighted counts of individual JK2MP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Inactive | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Player | 51 | 2 | 0 | 0 | 3 | 0 | 9 | 0 |
| Combat | 18 | 1 | 0 | 0 | 1 | 0 | 10 | 0 |
| World | 67 | 3 | 1 | 1 | 0 | 0 | 3 | 0 |
| Presentation | 13 | 132 | 49 | 0 | 3 | 0 | 2 | 0 |
| Systems | 7 | 7 | 1 | 0 | 1 | 0 | 1 | 0 |
| Npc | 1 | 2 | 0 | 0 | 0 | 0 | 0 | 0 |
| Jedi | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 0 |
| Saber | 32 | 39 | 2 | 0 | 0 | 0 | 15 | 0 |
| Weapon | 65 | 5 | 0 | 0 | 3 | 0 | 23 | 0 |
| Force | 32 | 4 | 0 | 0 | 0 | 0 | 11 | 0 |
| Mission | 1 | 1 | 2 | 0 | 0 | 0 | 1 | 0 |
| Network | 8 | 9 | 2 | 0 | 0 | 0 | 1 | 0 |
| Modes | 3 | 20 | 19 | 0 | 0 | 0 | 1 | 0 |
| Bots | 11 | 20 | 9 | 0 | 0 | 0 | 2 | 0 |
| Vehicle | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 0 |
| Total | 309 | 245 | 87 | 1 | 11 | 0 | 79 | 0 |

## Academy SP outcome audit

These are unweighted counts of individual JK3SP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Inactive | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Player | 72 | 4 | 0 | 1 | 3 | 0 | 19 | 0 |
| Combat | 24 | 1 | 0 | 0 | 0 | 0 | 9 | 0 |
| World | 122 | 11 | 0 | 0 | 8 | 0 | 24 | 0 |
| Presentation | 21 | 119 | 52 | 0 | 1 | 0 | 2 | 0 |
| Systems | 17 | 7 | 3 | 0 | 0 | 0 | 3 | 0 |
| Npc | 55 | 91 | 90 | 0 | 10 | 0 | 2 | 0 |
| Jedi | 22 | 31 | 4 | 0 | 0 | 0 | 0 | 0 |
| Saber | 31 | 63 | 30 | 0 | 0 | 0 | 3 | 0 |
| Weapon | 73 | 3 | 0 | 1 | 1 | 0 | 10 | 0 |
| Force | 27 | 5 | 0 | 0 | 0 | 0 | 5 | 0 |
| Mission | 75 | 61 | 27 | 0 | 0 | 0 | 14 | 0 |
| Network | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| Modes | 0 | 2 | 0 | 0 | 0 | 0 | 0 | 0 |
| Vehicle | 7 | 14 | 11 | 0 | 0 | 0 | 1 | 0 |
| Total | 546 | 413 | 217 | 2 | 23 | 0 | 92 | 0 |

## Academy MP outcome audit

These are unweighted counts of individual JK3MP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Inactive | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Player | 53 | 9 | 2 | 1 | 5 | 0 | 6 | 0 |
| Combat | 22 | 1 | 0 | 0 | 0 | 0 | 12 | 0 |
| World | 88 | 14 | 3 | 2 | 2 | 0 | 5 | 0 |
| Presentation | 10 | 144 | 78 | 0 | 1 | 0 | 1 | 0 |
| Systems | 6 | 8 | 5 | 0 | 1 | 0 | 1 | 0 |
| Npc | 0 | 5 | 183 | 0 | 13 | 0 | 0 | 0 |
| Jedi | 0 | 0 | 46 | 0 | 0 | 0 | 0 | 0 |
| Saber | 8 | 73 | 42 | 0 | 1 | 0 | 2 | 0 |
| Weapon | 71 | 9 | 3 | 1 | 3 | 0 | 10 | 0 |
| Force | 32 | 7 | 0 | 0 | 0 | 0 | 7 | 0 |
| Mission | 0 | 2 | 72 | 0 | 0 | 0 | 0 | 0 |
| Network | 5 | 16 | 5 | 0 | 0 | 0 | 1 | 0 |
| Modes | 9 | 34 | 22 | 0 | 0 | 0 | 5 | 0 |
| Bots | 8 | 25 | 10 | 0 | 0 | 0 | 4 | 0 |
| Vehicle | 0 | 0 | 30 | 0 | 0 | 0 | 0 | 0 |
| Total | 312 | 347 | 501 | 4 | 26 | 0 | 54 | 0 |

## Decision ownership

Count each registered outcome once, including partial work. Q4 owns inherited decisions, JKX owns mod decisions even when calling native services, and Q4+JKX means both supply rules. Retain and extract subdivide the mixed column. SDK share counts Q4 and mixed among attributed outcomes only. Missing and unresolved stay visible. Exclusions are omitted. These unweighted counts measure neither code volume nor parity.

| Variant | Q4 | Q4+JKX | JKX | Missing | Unresolved | Retain | Extract | SDK share |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 107 | 68 | 634 | 121 | 20 | 68 | 0 | 21.6% |
| JK2MP | 151 | 54 | 348 | 87 | 13 | 51 | 3 | 37.1% |
| JK3SP | 95 | 78 | 785 | 217 | 26 | 78 | 0 | 18.1% |
| JK3MP | 145 | 68 | 446 | 501 | 30 | 68 | 0 | 32.3% |

Generate the local reports for per-responsibility decisions. Cells give Q4 / Q4+JKX / JKX counts. A dash means no attributed outcomes.

| Subsystem | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---|---|---|---|
| [Bots](jkx-bots-source-inventory.md) | — | 5 / 4 / 22 | — | 3 / 3 / 27 |
| [Combat](jkx-combat-source-inventory.md) | 0 / 1 / 21 | 0 / 1 / 18 | 0 / 2 / 23 | 0 / 1 / 22 |
| [Force](jkx-force-source-inventory.md) | 0 / 0 / 26 | 0 / 0 / 36 | 0 / 0 / 32 | 0 / 0 / 39 |
| [Jedi](jkx-jedi-source-inventory.md) | 0 / 0 / 46 | — | 0 / 0 / 53 | — |
| [Mission](jkx-mission-source-inventory.md) | 3 / 10 / 95 | 1 / 0 / 1 | 3 / 10 / 123 | 1 / 0 / 1 |
| [Modes](jkx-modes-source-inventory.md) | 0 / 2 / 0 | 21 / 1 / 1 | 0 / 2 / 0 | 16 / 13 / 14 |
| [Network](jkx-network-source-inventory.md) | 1 / 0 / 0 | 10 / 2 / 4 | 1 / 0 / 0 | 11 / 2 / 8 |
| [Npc](jkx-npc-source-inventory.md) | 9 / 5 / 111 | 0 / 1 / 2 | 9 / 7 / 129 | 0 / 0 / 5 |
| [Player](jkx-player-source-inventory.md) | 14 / 11 / 33 | 12 / 11 / 30 | 12 / 13 / 51 | 11 / 13 / 38 |
| [Presentation](jkx-presentation-source-inventory.md) | 64 / 7 / 61 | 89 / 6 / 50 | 56 / 8 / 76 | 91 / 6 / 57 |
| [Saber](jkx-saber-source-inventory.md) | 0 / 0 / 75 | 0 / 0 / 71 | 0 / 0 / 94 | 0 / 0 / 81 |
| [Systems](jkx-systems-source-inventory.md) | 9 / 10 / 6 | 8 / 3 / 3 | 9 / 10 / 5 | 8 / 3 / 3 |
| [Vehicle](jkx-vehicle-source-inventory.md) | 0 / 0 / 4 | — | 0 / 2 / 19 | — |
| [Weapon](jkx-weapon-source-inventory.md) | 6 / 6 / 54 | 2 / 9 / 59 | 4 / 5 / 67 | 2 / 9 / 69 |
| [World](jkx-world-source-inventory.md) | 1 / 16 / 102 | 3 / 16 / 51 | 1 / 19 / 113 | 2 / 18 / 82 |

### Academy ownership planning

One plan per applicable responsibility. Confirmed requires a matching observed path. Expected records a proposed owner supported by retail evidence. Undecided leaves the choice open. Plans contribute zero coverage or verification credit.

| Variant | Confirmed Q4 | Confirmed mixed | Confirmed JKX | Expected Q4 | Expected mixed | Expected JKX | Undecided |
|---|---:|---:|---:|---:|---:|---:|---:|
| JK3SP | 3 | 5 | 26 | 0 | 0 | 1 | 1038 |
| JK3MP | 3 | 0 | 1 | 0 | 1 | 2 | 1069 |

## Implementation sharing

Each JKX target has an independent review of which variants execute its decision. A repeated range can serve different decisions. Counts describe mapped targets, not unique functions, implementation credit or runtime verification.

Common covers all four variants. SP and MP cover both titles in one mode. JK2 and JK3 cover both modes of one title. Other covers the remaining combinations. Inactive means the mapped path cannot execute that decision in its indicated variants. It does not exclude the retail responsibility. Use `--inactive` instead of `--variants` only with evidence of the gate.

| Subsystem | Common | SP | MP | JK2 | JK3 | JK2SP | JK2MP | JK3SP | JK3MP | Other | Inactive | Pending |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Player | 100 | 119 | 107 | 1 | 25 | 4 | 16 | 58 | 47 | 8 | 0 | 0 |
| Combat | 28 | 42 | 41 | 0 | 0 | 0 | 0 | 12 | 13 | 7 | 0 | 0 |
| World | 409 | 467 | 224 | 0 | 71 | 50 | 27 | 149 | 260 | 200 | 4 | 0 |
| Presentation | 201 | 55 | 122 | 8 | 26 | 20 | 7 | 40 | 9 | 17 | 3 | 0 |
| Systems | 29 | 43 | 7 | 0 | 0 | 3 | 0 | 5 | 1 | 0 | 2 | 0 |
| Npc | 4 | 165 | 3 | 0 | 2 | 63 | 0 | 120 | 8 | 7 | 0 | 0 |
| Jedi | 0 | 94 | 0 | 0 | 0 | 6 | 0 | 31 | 0 | 0 | 0 | 0 |
| Saber | 151 | 64 | 90 | 0 | 15 | 8 | 9 | 37 | 15 | 2 | 4 | 0 |
| Weapon | 302 | 244 | 246 | 0 | 4 | 4 | 1 | 42 | 66 | 4 | 0 | 0 |
| Force | 31 | 111 | 150 | 1 | 1 | 0 | 4 | 58 | 14 | 5 | 0 | 0 |
| Mission | 6 | 233 | 4 | 0 | 0 | 5 | 0 | 35 | 2 | 0 | 0 | 0 |
| Network | 0 | 5 | 33 | 0 | 0 | 0 | 0 | 0 | 7 | 0 | 0 | 0 |
| Modes | 0 | 2 | 43 | 0 | 0 | 0 | 3 | 0 | 65 | 0 | 0 | 0 |
| Bots | 0 | 0 | 77 | 0 | 0 | 0 | 2 | 0 | 12 | 0 | 0 | 0 |
| Vehicle | 0 | 6 | 0 | 0 | 0 | 0 | 0 | 21 | 0 | 0 | 0 | 0 |
| Total | 1261 | 1650 | 1147 | 10 | 144 | 163 | 69 | 608 | 519 | 250 | 13 | 0 |

### Sharing by variant

Each active target counts once per participating variant. The same-mode column counts decisions also executed by the other title in that mode, including four-way decisions. Other sharing requires a different mode without that counterpart. Inactive and pending reviews contribute to neither the rows nor their totals.

| Variant | Active targets | Same mode across titles | Other sharing | This variant only |
|---|---:|---:|---:|---:|
| JK2SP | 3,319 | 3,140 | 16 | 163 |
| JK2MP | 2,508 | 2,423 | 16 | 69 |
| JK3SP | 3,907 | 3,140 | 159 | 608 |
| JK3MP | 3,315 | 2,423 | 373 | 519 |

### Candidate overlap

The local `.tmp/sourcemap/sharing.json` queue groups exact clangd ranges and lists each mapping, target number and applicable variants. A common address alone cannot establish shared behavior. Only resolved, non-provisional ranges enter the counts below.

Of 507 fully reviewed [four-variant ranges](jkx-implementation-sharing.md), 348 share every mapped decision, 94 mix common and narrower decisions, and 65 have no confirmed four-way decision.

Of 1,151 fully reviewed [SP ranges](jkx-implementation-sharing.md#campaign-scripting), both titles share every mapped decision in 987, some decisions in 94 and no confirmed decision in 70. These figures include decisions also used in multiplayer.

Of 857 fully reviewed [MP ranges](jkx-implementation-sharing.md#multiplayer-simulation), both titles share every mapped decision in 704, some decisions in 43 and no confirmed decision in 110. These figures include decisions also used in single-player.

| Mapped variants per distinct range | Ranges | With pending reviews |
|---|---:|---:|
| Common | 507 | 0 |
| SP | 1151 | 0 |
| MP | 857 | 0 |
| JK2 | 3 | 0 |
| JK3 | 48 | 0 |
| JK2SP | 109 | 0 |
| JK2MP | 16 | 0 |
| JK3SP | 340 | 0 |
| JK3MP | 260 | 0 |
| Other | 144 | 0 |


## Semantic blocks

2113 explicit mappings · 1996 whole function · 117 partial function · 336 common · 854 specialized.

10,205 indexed symbols · 115,982 syntactic selections including function bodies. These are unreviewed working-reference and JKX candidates.

3505 unchanged | 2329 relocated | 0 modified | 0 extracted | 0 ambiguous | 0 missing | 0 unavailable

0 invalidated review axes across 0 responsibilities. Prior evidence stays in the register.

| Variant | Explicit | Owner candidate | Ambiguous | Unmapped | Excluded |
|---|---:|---:|---:|---:|---:|
| jk2mp | 488 | 0 | 0 | 91 | 804 |
| jk2sp | 716 | 0 | 0 | 134 | 533 |
| jk3mp | 587 | 0 | 0 | 489 | 307 |
| jk3sp | 842 | 0 | 0 | 231 | 310 |

Each row counts responsibilities once. An explicit range can cover only part of one decision. Candidates include owner-only suggestions. No candidate changes implementation or review scores.

### Unmapped review

The four columns partition the unmapped total above. Pending means at least one axis still needs review. Reviewed rows with any blocked outcome count once under blocked. Mixed missing and inactive rows count under missing. No unmapped row earns implementation credit.

| Variant | Reviewed missing | Reviewed blocked | Retail inactive | Pending |
|---|---:|---:|---:|---:|
| jk2mp | 82 | 1 | 8 | 0 |
| jk2sp | 115 | 0 | 19 | 0 |
| jk3mp | 463 | 4 | 22 | 0 |
| jk3sp | 208 | 2 | 21 | 0 |


## Source reconciliation

Schema 5 tracks three independent reviews per variant. Counts below are pending records, including exclusions. Existing implementation scores and historical gameplay observations remain separate. A pending review neither grants nor removes credit.

| Variant | Structure | Call tree | Behavior | Any pending | Of which excluded |
|---|---:|---:|---:|---:|---:|
| JK2SP | 639 | 621 | 412 | 639 | 396 |
| JK2MP | 758 | 743 | 607 | 758 | 601 |
| JK3SP | 514 | 492 | 234 | 514 | 220 |
| JK3MP | 407 | 390 | 236 | 407 | 231 |

Use `python tools/jkx/sourcemap.py --audit` for the queue keyed by variant and responsibility. Each axis starts as `pending`. Replace only reviewed axes with an object containing `result`, `notes` and an `evidence` report heading (file.md#anchor). For excluded rows confirm the exclusion with result `excluded`. Reopen a review by resetting that axis to `pending`. For an ownerless blocked outcome, use `blocked` only on axes with an evidenced dependency preventing comparison. Identify the dependency and the unavailable decision in the notes. Leave uninvestigated axes pending.

- **Structure** adds `bindings` mapping every source symbol to an array of resolved JKX or SDK symbols. Explicit native endpoints outside the SDK delta are indexed directly from the referenced source files. Use direct, split, merged, mixed, native or missing. Empty arrays on a blocked structure record unavailable bindings without asserting absence.
- **Call tree** records matched, adapted, different or missing. Compare ordered calls, title dispatch, early returns and state changes against the release and clean OpenJK.
- **Behavior** records matched, partial, different or missing. Account for each outcome and distinguish source conclusions from live evidence. Update the existing outcome fields separately.

## Responsibility evidence

Follow [batched qualification](jkx-sourcemap-qualification.md) for implementation agent assignments, pending checks and separate compilation, fixture and gameplay evidence.

1383 responsibilities across 15 subsystems. Recorded revisions identify the report containing the observation. Open entries require comparison even if the variants share a function name.

## Function source map

Use the [source map generator](../../tools/jkx/sourcemap_browser.py) after the inventory refresh below. It writes an offline browser and JSON index to `.tmp/sourcemap/sourcemap.html` and `.tmp/sourcemap/sourcemap.json`. Search by responsibility, file, function or JKX owner. Filter SP and MP separately. The comparison never changes scores.

The implementation view follows a function or a block from its reference to JKX. Shared decisions default to JK2 and JKX with JK3 expandable. Specialized pairs show all three columns. An owner candidate is a starting point for review. Equal tokens or a shared owner never collapse a pair automatically. The source panes use clean OpenJK or Raven JK2MP where available, and label unmatched local definitions as working references.

Add a `blockMap` array to a responsibility. For `saber.chain-link`, set `subsystem` to `saber` and `responsibility` to `chain-link`. These must match the parent area and ID. Keep the block ID stable across renames and moves. Give each decision a unique `label` within its `mode` (sp or mp), a `relationship`, stable `id` and arrays of `jk2` and/or `jk3` and `jkx` endpoints. Use both titles for common logic. Each endpoint names a registered `symbol`. For reference spans use unique trimmed `first` and `last` lines inside the function, inclusive. Omit both for the entire definition. Multiple entries may cover distinct decisions in one function. See `saber.bounce`, `force.speed` and `mission.signal`. Mapping locations alone leaves the three reconciliation reviews pending.

### Block maintenance

Start the named `jkx` service with LLVM 23.1.7 and the active compilation database. Use clangd-resolverator `1d0454d` or a compatible revision. Run from the workspace root.

- Seed new JKX targets with `symbol` and optional first/last lines and clangd `kind` (default If, or Statements for a contiguous selection). Run `--migrate` once. This also upgrades schemas 2, 3 and 4. Existing descriptors stay pinned. Use `variants` to narrow affected reviews when a block shows both source contexts but only one variant executes it.
- Run `--generate-candidates` to regenerate .tmp/sourcemap/candidates.json. The syntax cache keys include source bytes, indexed lines and parser code. Tree-sitter ranks matching syntax kinds by tokens, numeric shape and identifier overlap. The browser lists up to three suggestions. Working references may differ from the pinned releases. Check the original and OpenJK comparisons before accepting a correspondence.
- Run `--check-blocks` before and after refactoring. Inspect `--affected` or `--affected --location src/game/jkx/sp/script/AffectEvents.inl:32` for reverse lookup. The local blocks.json contains direct callers, current ranges and causal paths. Only resolved USRs between registered targets propagate automatically. Inspect indirect calls, macro changes, unresolved locals and inactive branches separately.
- For each JKX endpoint, start with `sharing` set to `pending`. Trace actual callers and runtime gates, then run `--review-sharing BLOCK_ID --target 1 --variants jk2sp jk3sp --notes "dispatch and consumer" --evidence report.md#heading` with the exact participating variants. Target numbers start at one. Split divergent decisions before review. Changed targets and affected callers return to pending on reconciliation. Prior sharing reviews remain in block history.
- Checks reject stale or unavailable targets. Generation displays affected axes as pending and preserves the prior evidence. After reviewing every listed impact and updating evidence, run `--reconcile BLOCK_ID --notes "review findings" --evidence report.md#heading`. This records the prior descriptor and impacts. It does not award review credit. Rebind deleted, ambiguous and extracted selections manually after checking callers.

The generator reads pinned Git objects from the grayj mirrors of the Raven releases (Jedi-Outcast 85f5846 and Jedi-Academy d71d53e), independently of working edits. These mirrors have no independent publisher checksum here. Compare the first OpenJK imports (a09d4827 for Outcast, 14cea156 for Academy) with clean 260c59c2 before attributing a change. JK2MP has no OpenJK counterpart. Local edits have a separate diff.

For JK2MP, JK2MV `7d60145` pins MVSDK `4c7c463` for game, cgame and UI. Use this as a supplementary basejk reference. The map compares complete multi-version functions. Trace the 1.04 path through MV_SetGamePlay, including weaponData and forcePowerNeeded. A direct version marker cannot detect all indirect differences. Raven remains the scored source and botlib has no corresponding MVSDK tree.

Shared edit means identical SP bodies changed to another identical pair. Diverged and converged describe changes in token equality. For example, INV_SecurityKeyCheck changed the loop bound from <= 4 to < MAX_SECURITY_KEYS (5) in both titles. WP_ForcePowerDrain lost an Academy cheat check between the mirror and first import. Neither observation establishes a later bug fix. Check signatures, callers, macro values, build conditions and changed callees before sharing policy. Unmatched names can indicate renames or splits. No name match establishes equivalence.

## Reproduction

The detailed function indexes, source links, ownership tables and per-outcome evidence are local reports in `.tmp/sourcemap/`. The two campaign and multiplayer logs preserve historical observations. Record new evidence by responsibility in the register and the affected subsystem.

Run `--discover` to refresh `.tmp/sourcemap/discovery.json` and the linked review queue in `.tmp/sourcemap/discovery.md` independently of the live block check. Start with `.tmp/sourcemap/native.md` for direct Q4 and mixed ownership leads, then caller leads. The local file lists every eligible definition by variant, path, symbol and overload. Its queue groups pending definitions by file stem and function name. Candidate callers use unambiguous lexical names within one variant. Review the actual dispatch before assigning credit.

Edit the [subsystem register](../../tools/jkx/sourcemap/). From the repository root with the local reference trees and inventory parser dependencies installed, run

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
