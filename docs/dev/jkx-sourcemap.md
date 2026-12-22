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
| JK2SP | 507 | 260 | 166 | 59 | 0 | 22 | 0 |
| JK2MP | 336 | 118 | 142 | 67 | 1 | 8 | 0 |
| JK3SP | 663 | 346 | 205 | 83 | 1 | 28 | 0 |
| JK3MP | 673 | 231 | 197 | 219 | 2 | 24 | 0 |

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
| World | 100.0% · 95.2% · 0.0% | 100.0% · 93.1% · 0.0% | 100.0% · 87.2% · 0.0% | 100.0% · 82.6% · 0.0% |
| Presentation | 98.7% · 12.1% · 0.0% | 91.4% · 6.6% · 0.0% | 98.8% · 11.4% · 0.0% | 96.0% · 4.3% · 0.0% |
| Systems | 99.3% · 66.7% · 0.0% | 96.8% · 43.8% · 0.0% | 99.7% · 63.0% · 0.0% | 98.1% · 30.0% · 0.0% |
| Npc | 99.9% · 78.4% · 0.0% | N/A · 100.0% · 0.0% | 99.7% · 70.7% · 0.0% | 99.7% · 27.9% · 0.0% |
| Jedi | 100.0% · 93.5% · 0.0% | N/A · 100.0% · 0.0% | 100.0% · 61.4% · 0.0% | N/A · 34.8% · 0.0% |
| Saber | 100.0% · 100.0% · 0.0% | 100.0% · 100.0% · 0.0% | 99.7% · 100.0% · 0.0% | 100.0% · 99.2% · 0.0% |
| Weapon | 100.0% · 97.0% · 0.0% | 100.0% · 91.8% · 0.0% | 100.0% · 94.9% · 0.0% | 100.0% · 82.8% · 0.0% |
| Force | N/A · 100.0% · 0.0% | 100.0% · 97.2% · 0.0% | N/A · 100.0% · 0.0% | 100.0% · 87.2% · 0.0% |
| Mission | 100.0% · 42.7% · 0.0% | N/A · 25.0% · 0.0% | 100.0% · 46.0% · 0.0% | 99.7% · 0.0% · N/A |
| Network | 100.0% · 0.0% · N/A | 100.0% · 42.1% · 0.0% | 100.0% · 0.0% · N/A | 99.1% · 19.2% · 0.0% |
| Modes | 60.0% · 0.0% · N/A | 100.0% · 9.5% · 0.0% | 60.0% · 0.0% · N/A | 100.0% · 15.4% · 0.0% |
| Bots | N/A · N/A · N/A | 99.7% · 27.5% · 0.0% | N/A · N/A · N/A | 99.7% · 18.6% · 0.0% |
| Vehicle | 100.0% · 20.0% · 0.0% | N/A · 0.0% · N/A | 97.9% · 21.9% · 0.0% | 98.7% · 0.0% · N/A |
| All | 99.4% · 68.3% · 0.0% | 97.1% · 55.0% · 0.0% | 99.4% · 64.9% · 0.0% | 98.8% · 42.4% · 0.0% |

## JKX reverse discovery

Of 6,453 indexed functions under `src/game/jkx/`, 3,352 have an owner or block link. Reverse triage covers 1,631 functions, including 1,252 without those links. 1,849 have neither. A function can contain several decisions. These figures describe traceability only.

| Variant | Linked | JKX decisions | Supporting | Mixed | Pending | Registered IDs | Proposed IDs |
|---|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 1699 | 568 | 341 | 93 | 0 | 194 | 0 |
| JK2MP | 1128 | 251 | 118 | 13 | 0 | 78 | 0 |
| JK3SP | 2113 | 754 | 357 | 91 | 0 | 229 | 0 |
| JK3MP | 1731 | 291 | 126 | 17 | 0 | 93 | 0 |

Run `--discover-jkx` for the local function inventory, Git line attribution and caller leads. Only explicit review records identify JKX policy. Links, file locations and lexical calls do not establish ownership or behavior. Unlisted variants remain unassessed by this pass.

Of 100 consolidated JKX proposals, 81 have independent scope, 12 join another responsibility and 7 are unscored JKX extensions. Scope review grants no implementation credit.

Each independent JKX proposal has one retail scope decision per variant. A source identifies where to compare behavior. Pending scope remains open.

| Variant | Source identified | Excluded | Pending scope | Pending comparisons |
|---|---:|---:|---:|---|
| JK2SP | 54 | 27 | 0 | — |
| JK2MP | 20 | 61 | 0 | — |
| JK3SP | 74 | 7 | 0 | — |
| JK3MP | 53 | 28 | 0 | — |

Across titles, 1,044 functions supply JKX decisions, 464 support them, 112 involve mixed policy and 11 need further investigation. Pending entries without a known variant contribute only to the overall count. Linked functions can also have reverse findings.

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
| [World](jkx-world-source-inventory.md) | 144 | 138 · 73/291 · 115/121 | 124 · 44/160 · 65/70 | 144 · 76/340 · 121/139 | 131 · 62/280 · 88/107 |
| [Presentation](jkx-presentation-source-inventory.md) | 276 | 271 · 70/818 · 20/173 | 232 · 82/687 · 12.5/194 | 271 · 76/897 · 21.5/192 | 234 · 79/875 · 8.83/230 |
| [Systems](jkx-systems-source-inventory.md) | 26 | 79 · 16/297 · 18/27 | 50 · 13/1060 · 6/15 | 115 · 16/778 · 17/27 | 60 · 28/1272 · 5.5/19 |
| [Npc](jkx-npc-source-inventory.md) | 242 | 603 · 123/703 · 145.17/186 | 0 · N/A · 3/3 | 543 · 156/907 · 169.67/240 | 609 · 177/726 · 54.33/197 |
| [Jedi](jkx-jedi-source-inventory.md) | 54 | 56 · 55/56 · 43/46 | 0 · N/A · 1/1 | 52 · 59/84 · 35/57 | 0 · N/A · 16/46 |
| [Saber](jkx-saber-source-inventory.md) | 126 | 65 · 61/65 · 77/77 | 23 · 39/46 · 74/74 | 86 · 73/307 · 125/125 | 51 · 50/326 · 124/125 |
| [Weapon](jkx-weapon-source-inventory.md) | 92 | 94 · 46/174 · 65/67 | 76 · 62/120 · 67/73 | 90 · 49/194 · 74/78 | 77 · 72/164 · 72/87 |
| [Force](jkx-force-source-inventory.md) | 32 | 0 · N/A · 23/23 | 22 · 45/62 · 32/33 | 0 · N/A · 29/29 | 21 · 44/67 · 31.67/36 |
| [Mission](jkx-mission-source-inventory.md) | 125 | 66 · 67/803 · 50.83/124 | 0 · N/A · 1/4 | 61 · 66/584 · 54.28/137 | 56 · 28/767 · 0/73 |
| [Network](jkx-network-source-inventory.md) | 23 | 34 · 3/67 · 0/1 | 28 · 12/71 · 8/19 | 35 · 4/80 · 0/1 | 28 · 15/112 · 5/27 |
| [Modes](jkx-modes-source-inventory.md) | 60 | 5 · 2/5 · 0/2 | 6 · 8/41 · 4/43 | 5 · 2/5 · 0/2 | 6 · 10/40 · 9/64 |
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
| JK2SP | 933 | 633 | 212 | 66 | 0 | 22 | 0 | 92.5 | 0 | 0 | 0 |
| JK2MP | 643 | 350.83 | 196.5 | 84 | 1 | 10.67 | 0 | 84.83 | 0 | 0 | 0 |
| JK3SP | 1166 | 749.44 | 295.22 | 91.33 | 1 | 29 | 0 | 93.43 | 0 | 0 | 0 |
| JK3MP | 1180 | 494.67 | 330.33 | 324.33 | 3 | 27.67 | 0 | 74.17 | 0 | 0 | 0 |

## Outcast SP outcome audit

These are unweighted counts of individual JK2SP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Inactive | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Player | 55 | 3 | 0 | 0 | 1 | 0 | 9 | 0 |
| Combat | 21 | 1 | 0 | 0 | 0 | 0 | 8 | 0 |
| World | 118 | 1 | 0 | 0 | 5 | 0 | 20 | 0 |
| Presentation | 21 | 111 | 39 | 0 | 3 | 0 | 2 | 0 |
| Systems | 18 | 7 | 2 | 0 | 0 | 0 | 2 | 0 |
| Npc | 149 | 28 | 1 | 0 | 12 | 0 | 13 | 0 |
| Jedi | 43 | 3 | 0 | 0 | 0 | 0 | 9 | 0 |
| Saber | 76 | 0 | 0 | 0 | 0 | 0 | 16 | 0 |
| Weapon | 65 | 1 | 0 | 0 | 1 | 0 | 9 | 0 |
| Force | 26 | 0 | 0 | 0 | 0 | 0 | 2 | 0 |
| Mission | 56 | 52 | 23 | 0 | 0 | 0 | 1 | 0 |
| Network | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| Modes | 0 | 2 | 0 | 0 | 0 | 0 | 0 | 0 |
| Vehicle | 1 | 3 | 1 | 0 | 0 | 0 | 0 | 0 |
| Total | 649 | 213 | 66 | 0 | 22 | 0 | 91 | 0 |

## Outcast MP outcome audit

These are unweighted counts of individual JK2MP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Inactive | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Player | 51 | 2 | 0 | 0 | 3 | 0 | 9 | 0 |
| Combat | 18 | 1 | 0 | 0 | 1 | 0 | 10 | 0 |
| World | 67 | 3 | 1 | 1 | 0 | 0 | 3 | 0 |
| Presentation | 13 | 132 | 49 | 0 | 3 | 0 | 2 | 0 |
| Systems | 7 | 7 | 1 | 0 | 1 | 0 | 1 | 0 |
| Npc | 3 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| Jedi | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| Saber | 73 | 0 | 0 | 0 | 0 | 0 | 16 | 0 |
| Weapon | 67 | 3 | 0 | 0 | 3 | 0 | 23 | 0 |
| Force | 35 | 1 | 0 | 0 | 0 | 0 | 13 | 0 |
| Mission | 1 | 1 | 2 | 0 | 0 | 0 | 1 | 0 |
| Network | 8 | 9 | 2 | 0 | 0 | 0 | 1 | 0 |
| Modes | 4 | 20 | 18 | 0 | 0 | 0 | 1 | 0 |
| Bots | 11 | 20 | 9 | 0 | 0 | 0 | 2 | 0 |
| Vehicle | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 0 |
| Total | 359 | 199 | 83 | 1 | 11 | 0 | 82 | 0 |

## Academy SP outcome audit

These are unweighted counts of individual JK3SP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Inactive | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Player | 72 | 5 | 0 | 0 | 3 | 0 | 19 | 0 |
| Combat | 24 | 1 | 0 | 0 | 0 | 0 | 9 | 0 |
| World | 123 | 10 | 0 | 0 | 8 | 0 | 25 | 0 |
| Presentation | 22 | 119 | 51 | 0 | 1 | 0 | 2 | 0 |
| Systems | 17 | 7 | 3 | 0 | 0 | 0 | 3 | 0 |
| Npc | 174 | 56 | 0 | 0 | 16 | 0 | 6 | 0 |
| Jedi | 35 | 22 | 0 | 0 | 0 | 0 | 0 | 0 |
| Saber | 124 | 0 | 0 | 0 | 0 | 0 | 3 | 0 |
| Weapon | 74 | 2 | 0 | 1 | 1 | 0 | 10 | 0 |
| Force | 32 | 0 | 0 | 0 | 0 | 0 | 7 | 0 |
| Mission | 75 | 61 | 27 | 0 | 0 | 0 | 14 | 0 |
| Network | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| Modes | 0 | 2 | 0 | 0 | 0 | 0 | 0 | 0 |
| Vehicle | 7 | 14 | 11 | 0 | 0 | 0 | 1 | 0 |
| Total | 779 | 300 | 92 | 1 | 29 | 0 | 99 | 0 |

## Academy MP outcome audit

These are unweighted counts of individual JK3MP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Inactive | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Player | 53 | 10 | 2 | 0 | 5 | 0 | 6 | 0 |
| Combat | 22 | 1 | 0 | 0 | 0 | 0 | 12 | 0 |
| World | 90 | 12 | 3 | 2 | 2 | 0 | 5 | 0 |
| Presentation | 10 | 144 | 78 | 0 | 1 | 0 | 1 | 0 |
| Systems | 6 | 8 | 5 | 0 | 1 | 0 | 1 | 0 |
| Npc | 56 | 42 | 88 | 0 | 15 | 0 | 0 | 0 |
| Jedi | 16 | 28 | 2 | 0 | 0 | 0 | 0 | 0 |
| Saber | 123 | 0 | 0 | 0 | 1 | 0 | 3 | 0 |
| Weapon | 72 | 8 | 3 | 1 | 3 | 0 | 10 | 0 |
| Force | 34 | 5 | 0 | 0 | 0 | 0 | 10 | 0 |
| Mission | 0 | 2 | 72 | 0 | 0 | 0 | 0 | 0 |
| Network | 5 | 16 | 5 | 0 | 0 | 0 | 1 | 0 |
| Modes | 10 | 34 | 21 | 0 | 0 | 0 | 5 | 0 |
| Bots | 8 | 25 | 10 | 0 | 0 | 0 | 4 | 0 |
| Vehicle | 0 | 0 | 30 | 0 | 0 | 0 | 0 | 0 |
| Total | 505 | 335 | 319 | 3 | 28 | 0 | 58 | 0 |

## Decision ownership

Count each registered outcome once, including partial work. Q4 owns inherited decisions, JKX owns mod decisions even when calling native services, and Q4+JKX means both supply rules. Retain and extract subdivide the mixed column. SDK share counts Q4 and mixed among attributed outcomes only. Missing and unresolved stay visible. Exclusions are omitted. These unweighted counts measure neither code volume nor parity.

| Variant | Q4 | Q4+JKX | JKX | Missing | Unresolved | Retain | Extract | SDK share |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 100 | 74 | 688 | 66 | 22 | 74 | 0 | 20.2% |
| JK2MP | 151 | 53 | 353 | 83 | 13 | 50 | 3 | 36.6% |
| JK3SP | 88 | 85 | 906 | 92 | 30 | 85 | 0 | 16.0% |
| JK3MP | 145 | 80 | 615 | 319 | 31 | 80 | 0 | 26.8% |

Generate the local reports for per-responsibility decisions. Cells give Q4 / Q4+JKX / JKX counts. A dash means no attributed outcomes.

| Subsystem | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---|---|---|---|
| [Bots](jkx-bots-source-inventory.md) | — | 5 / 4 / 22 | — | 3 / 3 / 27 |
| [Combat](jkx-combat-source-inventory.md) | 0 / 1 / 21 | 0 / 1 / 18 | 0 / 2 / 23 | 0 / 1 / 22 |
| [Force](jkx-force-source-inventory.md) | 0 / 0 / 26 | 0 / 0 / 36 | 0 / 0 / 32 | 0 / 0 / 39 |
| [Jedi](jkx-jedi-source-inventory.md) | 0 / 0 / 46 | 0 / 0 / 1 | 0 / 0 / 57 | 0 / 0 / 44 |
| [Mission](jkx-mission-source-inventory.md) | 3 / 10 / 95 | 1 / 0 / 1 | 3 / 10 / 123 | 1 / 0 / 1 |
| [Modes](jkx-modes-source-inventory.md) | 0 / 2 / 0 | 21 / 1 / 2 | 0 / 2 / 0 | 16 / 13 / 15 |
| [Network](jkx-network-source-inventory.md) | 1 / 0 / 0 | 10 / 2 / 4 | 1 / 0 / 0 | 11 / 2 / 8 |
| [Npc](jkx-npc-source-inventory.md) | 2 / 11 / 164 | 0 / 0 / 3 | 2 / 13 / 215 | 0 / 11 / 87 |
| [Player](jkx-player-source-inventory.md) | 14 / 11 / 33 | 12 / 11 / 30 | 12 / 14 / 51 | 11 / 14 / 38 |
| [Presentation](jkx-presentation-source-inventory.md) | 64 / 7 / 61 | 89 / 6 / 50 | 56 / 8 / 77 | 91 / 6 / 57 |
| [Saber](jkx-saber-source-inventory.md) | 0 / 0 / 76 | 0 / 0 / 73 | 0 / 0 / 124 | 0 / 0 / 123 |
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
| Player | 62 | 44 | 16 | 1 | 8 | 2 | 0 | 21 | 16 | 5 | 0 | 321 |
| Combat | 14 | 13 | 24 | 0 | 0 | 0 | 0 | 4 | 4 | 2 | 0 | 83 |
| World | 74 | 70 | 29 | 0 | 33 | 12 | 24 | 35 | 42 | 45 | 2 | 1564 |
| Presentation | 168 | 35 | 54 | 4 | 11 | 10 | 5 | 29 | 6 | 15 | 1 | 173 |
| Systems | 21 | 31 | 6 | 0 | 0 | 2 | 0 | 5 | 1 | 0 | 2 | 22 |
| Npc | 2 | 72 | 3 | 0 | 12 | 21 | 0 | 35 | 29 | 38 | 1 | 987 |
| Jedi | 0 | 27 | 0 | 0 | 4 | 1 | 0 | 4 | 16 | 13 | 0 | 333 |
| Saber | 63 | 29 | 11 | 0 | 76 | 5 | 11 | 23 | 21 | 6 | 1 | 576 |
| Weapon | 32 | 15 | 25 | 0 | 0 | 3 | 0 | 16 | 2 | 2 | 0 | 848 |
| Force | 9 | 24 | 17 | 0 | 1 | 0 | 2 | 4 | 3 | 1 | 0 | 370 |
| Mission | 0 | 144 | 0 | 0 | 0 | 4 | 0 | 18 | 0 | 0 | 0 | 124 |
| Network | 0 | 5 | 11 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 0 | 27 |
| Modes | 0 | 0 | 28 | 0 | 0 | 0 | 2 | 0 | 33 | 0 | 0 | 53 |
| Bots | 0 | 0 | 39 | 0 | 0 | 0 | 1 | 0 | 7 | 0 | 0 | 44 |
| Vehicle | 0 | 2 | 0 | 0 | 0 | 0 | 0 | 15 | 0 | 0 | 0 | 12 |
| Total | 445 | 511 | 263 | 5 | 145 | 60 | 45 | 209 | 182 | 127 | 7 | 5537 |

### Sharing by variant

Each active target counts once per participating variant. The same-mode column counts decisions also executed by the other title in that mode, including four-way decisions. Other sharing requires a different mode without that counterpart. Inactive and pending reviews contribute to neither the rows nor their totals.

| Variant | Active targets | Same mode across titles | Other sharing | This variant only |
|---|---:|---:|---:|---:|
| JK2SP | 1,142 | 1,070 | 12 | 60 |
| JK2MP | 768 | 714 | 9 | 45 |
| JK3SP | 1,430 | 1,070 | 151 | 209 |
| JK3MP | 1,158 | 714 | 262 | 182 |

### Candidate overlap

The local `.tmp/sourcemap/sharing.json` queue groups exact clangd ranges and lists each mapping, target number and applicable variants. A common address alone cannot establish shared behavior. Only resolved, non-provisional ranges enter the counts below.

Of 123 fully reviewed [four-variant ranges](jkx-implementation-sharing.md), 96 share every mapped decision, 16 mix common and narrower decisions, and 11 have no confirmed four-way decision.

Of 370 fully reviewed [SP ranges](jkx-implementation-sharing.md#campaign-scripting), both titles share every mapped decision in 322, some decisions in 22 and no confirmed decision in 26. These figures include decisions also used in multiplayer.

Of 216 fully reviewed [MP ranges](jkx-implementation-sharing.md#multiplayer-simulation), both titles share every mapped decision in 179, some decisions in 7 and no confirmed decision in 30. These figures include decisions also used in single-player.

| Mapped variants per distinct range | Ranges | With pending reviews |
|---|---:|---:|
| Common | 526 | 403 |
| SP | 1403 | 1033 |
| MP | 925 | 709 |
| JK2 | 3 | 2 |
| JK3 | 101 | 66 |
| JK2SP | 112 | 78 |
| JK2MP | 18 | 3 |
| JK3SP | 460 | 345 |
| JK3MP | 456 | 350 |
| Other | 242 | 193 |


## Semantic blocks

2531 explicit mappings · 2416 whole function · 115 partial function · 395 common · 1019 specialized.

10,407 indexed symbols · 118,990 syntactic selections including function bodies. These are unreviewed working-reference and JKX candidates.

4021 unchanged | 3407 relocated | 84 modified | 3 extracted | 0 ambiguous | 21 missing | 0 unavailable

3579 invalidated review axes across 802 responsibilities. Prior evidence stays in the register.

| Variant | Explicit | Owner candidate | Ambiguous | Unmapped | Excluded |
|---|---:|---:|---:|---:|---:|
| jk2mp | 491 | 0 | 0 | 88 | 804 |
| jk2sp | 766 | 0 | 0 | 84 | 533 |
| jk3mp | 753 | 0 | 0 | 323 | 307 |
| jk3sp | 958 | 0 | 0 | 115 | 310 |

Each row counts responsibilities once. An explicit range can cover only part of one decision. Candidates include owner-only suggestions. No candidate changes implementation or review scores.

### Unmapped review

The four columns partition the unmapped total above. Pending means at least one axis still needs review. Reviewed rows with any blocked outcome count once under blocked. Mixed missing and inactive rows count under missing. No unmapped row earns implementation credit.

| Variant | Reviewed missing | Reviewed blocked | Retail inactive | Pending |
|---|---:|---:|---:|---:|
| jk2mp | 79 | 1 | 8 | 0 |
| jk2sp | 63 | 0 | 21 | 0 |
| jk3mp | 297 | 3 | 23 | 0 |
| jk3sp | 89 | 1 | 25 | 0 |

43,242 dependent paths are listed in `.tmp/sourcemap/blocks.json`. The direct findings follow.

- jk2mp bots.library-lifetime · pending behavior, callTree via bots.library-lifetime.mp.owner1 · runtime requalification required
- jk3mp bots.library-lifetime · pending behavior, callTree via bots.library-lifetime.mp.owner1 · runtime requalification required
- jk2mp bots.reset · pending behavior, callTree via bots.reset.mp.2 · runtime requalification required
- jk3mp bots.reset · pending behavior, callTree via bots.reset.mp.2 · runtime requalification required
- jk2mp bots.roster · pending behavior, callTree, structure via bots.roster.mp.1 · runtime requalification required
- jk3mp bots.roster · pending behavior, callTree, structure via bots.roster.mp.5 · runtime requalification required
- jk3mp jedi.patrol · pending behavior, callTree via jedi.patrol.mp.j2 · runtime requalification required
- jk2sp jedi.power-choice · pending behavior, callTree, structure via jedi.power-choice.sp.review1 · runtime requalification required
- jk3sp jedi.power-choice · pending behavior, callTree, structure via jedi.power-choice.sp.review1 · runtime requalification required
- jk2sp jedi.pursuit-speech · pending behavior, callTree, structure via jedi.pursuit-speech.sp.review1 · runtime requalification required
- jk3sp jedi.pursuit-speech · pending behavior, callTree, structure via jedi.pursuit-speech.sp.review1 · runtime requalification required
- jk3sp jedi.rage-transition · pending behavior, callTree, structure via jedi.rage-transition.sp.j6 · runtime requalification required
- jk3sp jedi.special-phase · pending behavior, callTree, structure via jedi.special-phase.sp.inline · runtime requalification required
- jk2mp mission.trigger · pending behavior, callTree, structure via mission.trigger.mp.1 · runtime requalification required
- jk3mp mission.trigger · pending behavior, callTree, structure via mission.trigger.mp.1 · runtime requalification required
- jk2sp mission.trigger · pending behavior, callTree, structure via mission.trigger.sp.1 · runtime requalification required
- jk3sp mission.trigger · pending behavior, callTree, structure via mission.trigger.sp.1 · runtime requalification required
- jk3sp npc.animation-events · pending behavior, callTree via npc.animation-events.sp.owner1 · runtime requalification required
- jk2sp npc.animation-events · pending behavior, callTree, structure via npc.animation-events.sp.owner2 · runtime requalification required
- jk3mp npc.droid-patrol · pending behavior, callTree, structure via npc.droid-patrol.mp.n12a · runtime requalification required
- jk3mp npc.droid-patrol · pending behavior, callTree, structure via npc.droid-patrol.mp.n18b · runtime requalification required
- jk3mp npc.follow-route · pending behavior, callTree, structure via npc.follow-route.mp.n7 · runtime requalification required
- jk2sp npc.follow-route · pending behavior, callTree, structure via npc.follow-route.sp.n7 · runtime requalification required
- jk3sp npc.follow-route · pending behavior, callTree, structure via npc.follow-route.sp.n7 · runtime requalification required
- jk3mp npc.rancor-contact · pending behavior, callTree, structure via npc.rancor-contact.mp.n15b · runtime requalification required
- jk3sp npc.rancor-contact · pending behavior, callTree, structure via npc.rancor-contact.sp.n15b · runtime requalification required
- jk2sp npc.spawn-effects · pending behavior, callTree via npc.spawn-effects.sp.owner1 · runtime requalification required
- jk3sp npc.spawn-effects · pending behavior, callTree via npc.spawn-effects.sp.owner1 · runtime requalification required
- jk3mp npc.specialist-astromech · pending behavior, callTree, structure via npc.specialist-astromech.mp.n18b · runtime requalification required
- jk3mp npc.wampa-contact · pending behavior, callTree, structure via npc.wampa-contact.mp.n15b · runtime requalification required
- jk3sp npc.wampa-contact · pending behavior, callTree, structure via npc.wampa-contact.sp.n15b · runtime requalification required
- jk2mp player.stride · pending behavior, callTree, structure via player.stride.mp.audio · runtime requalification required
- jk3mp player.stride · pending behavior, callTree, structure via player.stride.mp.audio · runtime requalification required
- jk2sp player.stride · pending behavior, callTree, structure via player.stride.sp.audio · runtime requalification required
- jk2sp presentation.animation-cues · pending behavior, callTree, structure via presentation.animation-cues.sp.owner1 · runtime requalification required
- jk3sp presentation.animation-cues · pending behavior, callTree, structure via presentation.animation-cues.sp.owner1 · runtime requalification required
- jk2mp presentation.auto-switch · pending behavior via presentation.auto-switch.mp.native · runtime requalification required
- jk3mp presentation.auto-switch · pending behavior via presentation.auto-switch.mp.native · runtime requalification required
- jk2sp presentation.client-reset · pending behavior, callTree via presentation.client-reset.sp.owner1 · runtime requalification required
- jk3sp presentation.client-reset · pending behavior, callTree via presentation.client-reset.sp.owner1 · runtime requalification required
- jk2mp presentation.crosshair-choice · pending behavior, callTree, structure via presentation.crosshair-choice.mp.owner1 · runtime requalification required
- jk3mp presentation.crosshair-choice · pending behavior, callTree, structure via presentation.crosshair-choice.mp.owner1 · runtime requalification required
- jk2mp presentation.demo-list · pending behavior, callTree, structure via presentation.demo-list.mp.native · runtime requalification required
- jk3mp presentation.demo-list · pending behavior, callTree, structure via presentation.demo-list.mp.native · runtime requalification required
- jk2mp presentation.menu-actions · pending behavior, callTree, structure via presentation.menu-actions.mp.owner1 · runtime requalification required
- jk3mp presentation.menu-actions · pending behavior, callTree, structure via presentation.menu-actions.mp.owner1 · runtime requalification required
- jk2mp presentation.menu-model-choice · pending behavior, callTree, structure via presentation.menu-model-choice.mp.owner1 · runtime requalification required
- jk3mp presentation.menu-model-choice · pending behavior, callTree, structure via presentation.menu-model-choice.mp.owner1 · runtime requalification required
- jk2mp presentation.menu-override · pending behavior, callTree, structure via presentation.menu-override.mp.owner1 · runtime requalification required
- jk3mp presentation.menu-override · pending behavior, callTree, structure via presentation.menu-override.mp.owner1 · runtime requalification required
- jk2mp presentation.menu-script-state · pending behavior, callTree, structure via presentation.menu-script-state.mp.owner1 · runtime requalification required
- jk3mp presentation.menu-script-state · pending behavior, callTree, structure via presentation.menu-script-state.mp.owner1 · runtime requalification required
- jk3mp presentation.quick-chat · pending behavior, callTree via presentation.quick-chat.mp.native · runtime requalification required
- jk2mp presentation.server-command-dispatch · pending behavior, callTree via presentation.server-command-dispatch.mp.owner2 · runtime requalification required
- jk3mp presentation.server-command-dispatch · pending behavior, callTree via presentation.server-command-dispatch.mp.owner2 · runtime requalification required
- jk2mp presentation.server-join · pending behavior, callTree, structure via presentation.server-join.mp.native · runtime requalification required
- jk3mp presentation.server-join · pending behavior, callTree, structure via presentation.server-join.mp.native · runtime requalification required
- jk2mp presentation.server-refresh · pending behavior, callTree, structure via presentation.server-refresh.mp.native · runtime requalification required
- jk3mp presentation.server-refresh · pending behavior, callTree, structure via presentation.server-refresh.mp.native · runtime requalification required
- jk2mp presentation.server-status · pending behavior, callTree, structure via presentation.server-status.mp.native · runtime requalification required
- jk3mp presentation.server-status · pending behavior, callTree, structure via presentation.server-status.mp.native · runtime requalification required
- jk2sp presentation.state-transition · pending behavior, callTree, structure via presentation.state-transition.sp.review1 · runtime requalification required
- jk3sp presentation.state-transition · pending behavior, callTree, structure via presentation.state-transition.sp.review1 · runtime requalification required
- jk3sp presentation.use-hint · pending behavior, callTree via presentation.use-hint.sp.owner1 · runtime requalification required
- jk2mp presentation.world-speaker · pending behavior, callTree, structure via presentation.world-speaker.mp.owner2 · runtime requalification required
- jk3mp presentation.world-speaker · pending behavior, callTree, structure via presentation.world-speaker.mp.owner2 · runtime requalification required
- jk2sp presentation.world-speaker · pending behavior, callTree, structure via presentation.world-speaker.sp.owner1 · runtime requalification required
- jk3sp presentation.world-speaker · pending behavior, callTree, structure via presentation.world-speaker.sp.owner1 · runtime requalification required
- jk3sp saber.activation · pending behavior, callTree via saber.activation.sp.owner1 · runtime requalification required
- jk2mp saber.bounce · pending behavior, callTree via saber.bounce.mp.2 · runtime requalification required
- jk3mp saber.bounce · pending behavior, callTree via saber.bounce.mp.2 · runtime requalification required
- jk3sp saber.configuration-command · pending behavior, callTree via saber.configuration-command.sp.owner2 · runtime requalification required
- jk2mp saber.flip · pending behavior, callTree via saber.flip.mp.1 · runtime requalification required
- jk3mp saber.flip · pending behavior, callTree via saber.flip.mp.1 · runtime requalification required
- jk2sp saber.flip · pending behavior, callTree via saber.flip.sp.2 · runtime requalification required
- jk3sp saber.flip · pending behavior, callTree via saber.flip.sp.2 · runtime requalification required
- jk2sp saber.flip · pending behavior, callTree via saber.flip.sp.s42 · runtime requalification required
- jk3sp saber.inverted-attack · pending behavior, callTree via saber.inverted-attack.sp.s43 · runtime requalification required
- jk3sp saber.kata · pending behavior, callTree via saber.kata.sp.review1 · runtime requalification required
- jk3sp saber.kata · pending behavior, callTree via saber.kata.sp.s43 · runtime requalification required
- jk2sp saber.kick-contact · pending behavior, callTree via saber.kick-contact.sp.s42 · runtime requalification required
- jk3sp saber.kick-contact · pending behavior, callTree via saber.kick-contact.sp.s43 · runtime requalification required
- jk3sp saber.kick-selection · pending behavior, callTree via saber.kick-selection.sp.s43 · runtime requalification required
- jk2mp saber.lunge · pending behavior, callTree via saber.lunge.mp.1 · runtime requalification required
- jk3mp saber.lunge · pending behavior, callTree via saber.lunge.mp.1 · runtime requalification required
- jk2sp saber.lunge · pending behavior, callTree via saber.lunge.sp.1 · runtime requalification required
- jk3sp saber.lunge · pending behavior, callTree via saber.lunge.sp.2 · runtime requalification required
- jk2mp saber.mp-ground-distance · pending behavior, callTree via saber.mp-ground-distance.mp.1 · runtime requalification required
- jk3mp saber.mp-ground-distance · pending behavior, callTree via saber.mp-ground-distance.mp.1 · runtime requalification required
- jk2mp saber.mp-toggle · pending behavior, callTree via saber.mp-toggle.mp.review1 · runtime requalification required
- jk3mp saber.mp-toggle · pending behavior, callTree via saber.mp-toggle.mp.review1 · runtime requalification required
- jk3sp saber.paired-jump · pending behavior, callTree via saber.paired-jump.sp.owner1 · runtime requalification required
- jk3mp saber.profile-damage · pending behavior, callTree, structure via saber.profile-damage.mp.s53 · runtime requalification required
- jk3sp saber.profile-damage · pending behavior, callTree, structure via saber.profile-damage.sp.s53 · runtime requalification required
- jk3sp saber.profile-throw · pending behavior, callTree via saber.profile-throw.sp.owner1 · runtime requalification required
- jk3sp saber.special-cost · pending behavior, callTree via saber.special-cost.sp.owner1 · runtime requalification required
- jk3sp saber.special-cost · pending behavior, callTree via saber.special-cost.sp.s43 · runtime requalification required
- jk3sp saber.special-input · pending behavior, callTree via saber.special-input.sp.owner1 · runtime requalification required
- jk3sp saber.special-input · pending behavior, callTree via saber.special-input.sp.s43 · runtime requalification required
- jk3sp saber.stab-down · pending behavior, callTree via saber.stab-down.sp.owner1 · runtime requalification required
- jk3sp saber.stab-down · pending behavior, callTree via saber.stab-down.sp.s43 · runtime requalification required
- jk2mp saber.strong-leap · pending behavior, callTree via saber.strong-leap.mp.1 · runtime requalification required
- jk3mp saber.strong-leap · pending behavior, callTree via saber.strong-leap.mp.1 · runtime requalification required
- jk2sp saber.strong-leap · pending behavior, callTree via saber.strong-leap.sp.1 · runtime requalification required
- jk3sp saber.strong-leap · pending behavior, callTree via saber.strong-leap.sp.1 · runtime requalification required
- jk2sp saber.strong-leap · pending behavior, callTree via saber.strong-leap.sp.s42 · runtime requalification required
- jk3sp saber.style-cycle · pending behavior, callTree via saber.style-cycle.sp.2 · runtime requalification required
- jk3mp saber.transition-damage · pending behavior, callTree, structure via saber.transition-damage.mp.s53 · runtime requalification required
- jk3sp saber.transition-damage · pending behavior, callTree, structure via saber.transition-damage.sp.s53 · runtime requalification required
- jk2mp systems.level-startup · pending behavior, callTree via systems.level-startup.mp.owner2 · runtime requalification required
- jk3mp systems.level-startup · pending behavior, callTree via systems.level-startup.mp.owner2 · runtime requalification required
- jk2sp systems.level-startup · pending behavior, callTree via systems.level-startup.sp.owner1 · runtime requalification required
- jk3sp systems.level-startup · pending behavior, callTree via systems.level-startup.sp.owner1 · runtime requalification required
- jk2mp weapon.item-precache · pending behavior, callTree, structure via weapon.item-precache.mp.owner1 · runtime requalification required
- jk3mp weapon.item-precache · pending behavior, callTree, structure via weapon.item-precache.mp.owner1 · runtime requalification required
- jk2mp world.ammo-station · pending behavior, callTree via world.ammo-station.mp.w5 · runtime requalification required
- jk3mp world.ammo-station · pending behavior, callTree via world.ammo-station.mp.w5 · runtime requalification required
- jk2sp world.gravity-target · pending behavior, callTree, structure via world.gravity-target.sp.w7 · runtime requalification required
- jk3sp world.gravity-target · pending behavior, callTree, structure via world.gravity-target.sp.w7 · runtime requalification required
- jk2mp world.health-station · pending behavior, callTree via world.health-station.mp.w5 · runtime requalification required
- jk3mp world.health-station · pending behavior, callTree via world.health-station.mp.w5 · runtime requalification required
- jk3mp world.level-defaults · pending behavior, callTree via world.level-defaults.mp.distance · runtime requalification required
- jk2mp world.level-defaults · pending behavior, callTree, structure via world.level-defaults.mp.gravity · runtime requalification required
- jk3mp world.level-defaults · pending behavior, callTree, structure via world.level-defaults.mp.gravity · runtime requalification required
- jk3mp world.light-switch · pending behavior, callTree via world.light-switch.mp.w8 · runtime requalification required
- jk2mp world.shield-station · pending behavior, callTree via world.shield-station.mp.w5 · runtime requalification required
- jk3mp world.shield-station · pending behavior, callTree via world.shield-station.mp.w5 · runtime requalification required
- jk2mp world.speaker · pending behavior, callTree via world.speaker.mp.broadcast · runtime requalification required
- jk3mp world.speaker · pending behavior, callTree via world.speaker.mp.broadcast · runtime requalification required
- jk2mp world.target-teleport · pending behavior, callTree, structure via world.target-teleport.mp.w7 · runtime requalification required
- jk3mp world.target-teleport · pending behavior, callTree, structure via world.target-teleport.mp.w7 · runtime requalification required
- jk2sp world.target-teleport · pending behavior, callTree, structure via world.target-teleport.sp.w7 · runtime requalification required
- jk3sp world.target-teleport · pending behavior, callTree, structure via world.target-teleport.sp.w7 · runtime requalification required
- jk2mp world.teleporter · pending behavior, callTree, structure via world.teleporter.mp.w7 · runtime requalification required
- jk3mp world.teleporter · pending behavior, callTree, structure via world.teleporter.mp.w7 · runtime requalification required
- jk2sp world.teleporter · pending behavior, callTree, structure via world.teleporter.sp.w7 · runtime requalification required
- jk3sp world.teleporter · pending behavior, callTree, structure via world.teleporter.sp.w7 · runtime requalification required
- jk3mp world.trigger-rearm · pending behavior, callTree, structure via world.trigger-rearm.mp.owner2 · runtime requalification required
- jk2sp world.trigger-rearm · pending behavior, callTree, structure via world.trigger-rearm.sp.owner1 · runtime requalification required
- jk3sp world.trigger-rearm · pending behavior, callTree, structure via world.trigger-rearm.sp.owner1 · runtime requalification required

## Source reconciliation

Schema 5 tracks three independent reviews per variant. Counts below are pending records, including exclusions. Existing implementation scores and historical gameplay observations remain separate. A pending review neither grants nor removes credit.

| Variant | Structure | Call tree | Behavior | Any pending | Of which excluded |
|---|---:|---:|---:|---:|---:|
| JK2SP | 584 | 952 | 865 | 959 | 396 |
| JK2MP | 755 | 942 | 849 | 944 | 601 |
| JK3SP | 431 | 934 | 834 | 940 | 220 |
| JK3MP | 403 | 783 | 688 | 787 | 231 |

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

Follow [register checkout and publication](jkx-sourcemap-qualification.md#register-checkout-and-publication) to initialize the register submodule and publish its changes. Historical evidence retains its original JKX commit IDs. Run `python tools/jkx/sourcemap_commits.py REVISION` to translate one, or `python tools/jkx/sourcemap_commits.py --check` to verify the evidence against full JKX history.

The detailed function indexes, source links, ownership tables and per-outcome evidence are local reports in `.tmp/sourcemap/`. The two campaign and multiplayer logs preserve historical observations. Record new evidence by responsibility in the register and the affected subsystem.

Run `--discover` to refresh `.tmp/sourcemap/discovery.json` and the linked review queue in `.tmp/sourcemap/discovery.md` independently of the live block check. Start with `.tmp/sourcemap/native.md` for direct Q4 and mixed ownership leads, then caller leads. The local file lists every eligible definition by variant, path, symbol and overload. Its queue groups pending definitions by file stem and function name. Candidate callers use unambiguous lexical names within one variant. Review the actual dispatch before assigning credit.

Edit the subsystem register in `tools/jkx/sourcemap/`. From the repository root with the local reference trees and inventory parser dependencies installed, run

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
