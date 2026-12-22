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
| JK3SP | 663 | 339 | 207 | 88 | 1 | 28 | 0 |
| JK3MP | 673 | 226 | 198 | 223 | 2 | 24 | 0 |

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
| Presentation | 98.7% · 12.1% · 0.0% | 91.4% · 6.6% · 0.0% | 98.8% · 10.9% · 0.0% | 96.0% · 4.3% · 0.0% |
| Systems | 99.3% · 66.7% · 0.0% | 96.8% · 43.8% · 0.0% | 99.7% · 63.0% · 0.0% | 98.1% · 30.0% · 0.0% |
| Npc | 99.9% · 78.4% · 0.0% | N/A · 100.0% · 0.0% | 99.7% · 70.7% · 0.0% | 99.7% · 26.9% · 0.0% |
| Jedi | 100.0% · 89.1% · 0.0% | N/A · 0.0% · N/A | 100.0% · 38.6% · 0.0% | N/A · 0.0% · N/A |
| Saber | 100.0% · 100.0% · 0.0% | 100.0% · 100.0% · 0.0% | 99.7% · 97.6% · 0.0% | 100.0% · 96.8% · 0.0% |
| Weapon | 100.0% · 97.0% · 0.0% | 100.0% · 91.8% · 0.0% | 100.0% · 94.9% · 0.0% | 100.0% · 82.8% · 0.0% |
| Force | N/A · 100.0% · 0.0% | 100.0% · 97.2% · 0.0% | N/A · 100.0% · 0.0% | 100.0% · 87.2% · 0.0% |
| Mission | 100.0% · 42.7% · 0.0% | N/A · 25.0% · 0.0% | 100.0% · 46.0% · 0.0% | 99.7% · 0.0% · N/A |
| Network | 100.0% · 0.0% · N/A | 100.0% · 42.1% · 0.0% | 100.0% · 0.0% · N/A | 99.1% · 19.2% · 0.0% |
| Modes | 60.0% · 0.0% · N/A | 100.0% · 9.5% · 0.0% | 60.0% · 0.0% · N/A | 100.0% · 15.4% · 0.0% |
| Bots | N/A · N/A · N/A | 99.7% · 27.5% · 0.0% | N/A · N/A · N/A | 99.7% · 18.6% · 0.0% |
| Vehicle | 100.0% · 20.0% · 0.0% | N/A · 0.0% · N/A | 97.9% · 21.9% · 0.0% | 98.7% · 0.0% · N/A |
| All | 99.4% · 68.1% · 0.0% | 97.1% · 54.8% · 0.0% | 99.4% · 63.4% · 0.0% | 98.8% · 40.7% · 0.0% |

## JKX reverse discovery

Of 6,130 indexed functions under `src/game/jkx/`, 3,137 have an owner or block link. Reverse triage covers 1,632 functions, including 1,272 without those links. 1,721 have neither. A function can contain several decisions. These figures describe traceability only.

| Variant | Linked | JKX decisions | Supporting | Mixed | Pending | Registered IDs | Proposed IDs |
|---|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 1639 | 568 | 342 | 93 | 0 | 194 | 0 |
| JK2MP | 1124 | 251 | 118 | 13 | 0 | 78 | 0 |
| JK3SP | 2002 | 754 | 358 | 91 | 0 | 229 | 0 |
| JK3MP | 1583 | 291 | 125 | 17 | 0 | 93 | 0 |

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
| [World](jkx-world-source-inventory.md) | 144 | 138 · 73/291 · 115/121 | 124 · 44/160 · 65/70 | 144 · 76/340 · 121/139 | 131 · 62/280 · 88/107 |
| [Presentation](jkx-presentation-source-inventory.md) | 276 | 271 · 70/818 · 20/173 | 232 · 82/687 · 12.5/194 | 271 · 76/897 · 20.5/192 | 234 · 79/875 · 8.83/230 |
| [Systems](jkx-systems-source-inventory.md) | 26 | 79 · 16/297 · 18/27 | 50 · 13/1060 · 6/15 | 115 · 16/778 · 17/27 | 60 · 28/1272 · 5.5/19 |
| [Npc](jkx-npc-source-inventory.md) | 242 | 603 · 123/703 · 145.17/186 | 0 · N/A · 3/3 | 543 · 156/907 · 169.67/240 | 609 · 177/726 · 52.33/197 |
| [Jedi](jkx-jedi-source-inventory.md) | 54 | 56 · 55/56 · 41/46 | 0 · N/A · 0/1 | 52 · 59/84 · 22/57 | 0 · N/A · 0/46 |
| [Saber](jkx-saber-source-inventory.md) | 126 | 65 · 61/65 · 77/77 | 23 · 39/46 · 74/74 | 86 · 73/307 · 122/125 | 51 · 50/326 · 121/125 |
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
| JK2SP | 933 | 631 | 214 | 66 | 0 | 22 | 0 | 92.5 | 0 | 0 | 0 |
| JK2MP | 643 | 349.83 | 196.5 | 85 | 1 | 10.67 | 0 | 84.83 | 0 | 0 | 0 |
| JK3SP | 1166 | 732.44 | 306.22 | 97.33 | 1 | 29 | 0 | 93.43 | 0 | 0 | 0 |
| JK3MP | 1180 | 473.67 | 303.33 | 372.33 | 3 | 27.67 | 0 | 74.17 | 0 | 0 | 0 |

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
| Jedi | 41 | 5 | 0 | 0 | 0 | 0 | 9 | 0 |
| Saber | 76 | 0 | 0 | 0 | 0 | 0 | 16 | 0 |
| Weapon | 65 | 1 | 0 | 0 | 1 | 0 | 9 | 0 |
| Force | 26 | 0 | 0 | 0 | 0 | 0 | 2 | 0 |
| Mission | 56 | 52 | 23 | 0 | 0 | 0 | 1 | 0 |
| Network | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| Modes | 0 | 2 | 0 | 0 | 0 | 0 | 0 | 0 |
| Vehicle | 1 | 3 | 1 | 0 | 0 | 0 | 0 | 0 |
| Total | 647 | 215 | 66 | 0 | 22 | 0 | 91 | 0 |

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
| Jedi | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 0 |
| Saber | 73 | 0 | 0 | 0 | 0 | 0 | 16 | 0 |
| Weapon | 67 | 3 | 0 | 0 | 3 | 0 | 23 | 0 |
| Force | 35 | 1 | 0 | 0 | 0 | 0 | 13 | 0 |
| Mission | 1 | 1 | 2 | 0 | 0 | 0 | 1 | 0 |
| Network | 8 | 9 | 2 | 0 | 0 | 0 | 1 | 0 |
| Modes | 4 | 20 | 18 | 0 | 0 | 0 | 1 | 0 |
| Bots | 11 | 20 | 9 | 0 | 0 | 0 | 2 | 0 |
| Vehicle | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 0 |
| Total | 358 | 199 | 84 | 1 | 11 | 0 | 82 | 0 |

## Academy SP outcome audit

These are unweighted counts of individual JK3SP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Inactive | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Player | 72 | 5 | 0 | 0 | 3 | 0 | 19 | 0 |
| Combat | 24 | 1 | 0 | 0 | 0 | 0 | 9 | 0 |
| World | 123 | 10 | 0 | 0 | 8 | 0 | 25 | 0 |
| Presentation | 21 | 119 | 52 | 0 | 1 | 0 | 2 | 0 |
| Systems | 17 | 7 | 3 | 0 | 0 | 0 | 3 | 0 |
| Npc | 174 | 56 | 0 | 0 | 16 | 0 | 6 | 0 |
| Jedi | 22 | 31 | 4 | 0 | 0 | 0 | 0 | 0 |
| Saber | 121 | 2 | 1 | 0 | 0 | 0 | 3 | 0 |
| Weapon | 74 | 2 | 0 | 1 | 1 | 0 | 10 | 0 |
| Force | 32 | 0 | 0 | 0 | 0 | 0 | 7 | 0 |
| Mission | 75 | 61 | 27 | 0 | 0 | 0 | 14 | 0 |
| Network | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| Modes | 0 | 2 | 0 | 0 | 0 | 0 | 0 | 0 |
| Vehicle | 7 | 14 | 11 | 0 | 0 | 0 | 1 | 0 |
| Total | 762 | 311 | 98 | 1 | 29 | 0 | 99 | 0 |

## Academy MP outcome audit

These are unweighted counts of individual JK3MP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Inactive | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Player | 53 | 10 | 2 | 0 | 5 | 0 | 6 | 0 |
| Combat | 22 | 1 | 0 | 0 | 0 | 0 | 12 | 0 |
| World | 90 | 12 | 3 | 2 | 2 | 0 | 5 | 0 |
| Presentation | 10 | 144 | 78 | 0 | 1 | 0 | 1 | 0 |
| Systems | 6 | 8 | 5 | 0 | 1 | 0 | 1 | 0 |
| Npc | 54 | 41 | 91 | 0 | 15 | 0 | 0 | 0 |
| Jedi | 0 | 0 | 46 | 0 | 0 | 0 | 0 | 0 |
| Saber | 120 | 2 | 1 | 0 | 1 | 0 | 3 | 0 |
| Weapon | 72 | 8 | 3 | 1 | 3 | 0 | 10 | 0 |
| Force | 34 | 5 | 0 | 0 | 0 | 0 | 10 | 0 |
| Mission | 0 | 2 | 72 | 0 | 0 | 0 | 0 | 0 |
| Network | 5 | 16 | 5 | 0 | 0 | 0 | 1 | 0 |
| Modes | 10 | 34 | 21 | 0 | 0 | 0 | 5 | 0 |
| Bots | 8 | 25 | 10 | 0 | 0 | 0 | 4 | 0 |
| Vehicle | 0 | 0 | 30 | 0 | 0 | 0 | 0 | 0 |
| Total | 484 | 308 | 367 | 3 | 28 | 0 | 58 | 0 |

## Decision ownership

Count each registered outcome once, including partial work. Q4 owns inherited decisions, JKX owns mod decisions even when calling native services, and Q4+JKX means both supply rules. Retain and extract subdivide the mixed column. SDK share counts Q4 and mixed among attributed outcomes only. Missing and unresolved stay visible. Exclusions are omitted. These unweighted counts measure neither code volume nor parity.

| Variant | Q4 | Q4+JKX | JKX | Missing | Unresolved | Retain | Extract | SDK share |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 100 | 74 | 688 | 66 | 22 | 74 | 0 | 20.2% |
| JK2MP | 151 | 53 | 352 | 84 | 13 | 50 | 3 | 36.7% |
| JK3SP | 88 | 85 | 900 | 98 | 30 | 85 | 0 | 16.1% |
| JK3MP | 145 | 80 | 567 | 367 | 31 | 80 | 0 | 28.4% |

Generate the local reports for per-responsibility decisions. Cells give Q4 / Q4+JKX / JKX counts. A dash means no attributed outcomes.

| Subsystem | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---|---|---|---|
| [Bots](jkx-bots-source-inventory.md) | — | 5 / 4 / 22 | — | 3 / 3 / 27 |
| [Combat](jkx-combat-source-inventory.md) | 0 / 1 / 21 | 0 / 1 / 18 | 0 / 2 / 23 | 0 / 1 / 22 |
| [Force](jkx-force-source-inventory.md) | 0 / 0 / 26 | 0 / 0 / 36 | 0 / 0 / 32 | 0 / 0 / 39 |
| [Jedi](jkx-jedi-source-inventory.md) | 0 / 0 / 46 | — | 0 / 0 / 53 | — |
| [Mission](jkx-mission-source-inventory.md) | 3 / 10 / 95 | 1 / 0 / 1 | 3 / 10 / 123 | 1 / 0 / 1 |
| [Modes](jkx-modes-source-inventory.md) | 0 / 2 / 0 | 21 / 1 / 2 | 0 / 2 / 0 | 16 / 13 / 15 |
| [Network](jkx-network-source-inventory.md) | 1 / 0 / 0 | 10 / 2 / 4 | 1 / 0 / 0 | 11 / 2 / 8 |
| [Npc](jkx-npc-source-inventory.md) | 2 / 11 / 164 | 0 / 0 / 3 | 2 / 13 / 215 | 0 / 11 / 84 |
| [Player](jkx-player-source-inventory.md) | 14 / 11 / 33 | 12 / 11 / 30 | 12 / 14 / 51 | 11 / 14 / 38 |
| [Presentation](jkx-presentation-source-inventory.md) | 64 / 7 / 61 | 89 / 6 / 50 | 56 / 8 / 76 | 91 / 6 / 57 |
| [Saber](jkx-saber-source-inventory.md) | 0 / 0 / 76 | 0 / 0 / 73 | 0 / 0 / 123 | 0 / 0 / 122 |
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
| Combat | 8 | 13 | 23 | 0 | 0 | 0 | 0 | 4 | 4 | 2 | 0 | 90 |
| World | 72 | 59 | 29 | 0 | 33 | 12 | 24 | 35 | 42 | 45 | 2 | 1577 |
| Presentation | 166 | 36 | 56 | 4 | 11 | 10 | 5 | 25 | 6 | 15 | 1 | 173 |
| Systems | 17 | 26 | 6 | 0 | 0 | 2 | 0 | 5 | 1 | 0 | 1 | 32 |
| Npc | 2 | 74 | 3 | 0 | 15 | 21 | 0 | 33 | 33 | 38 | 1 | 967 |
| Jedi | 0 | 32 | 0 | 0 | 0 | 4 | 0 | 7 | 0 | 0 | 0 | 88 |
| Saber | 72 | 42 | 16 | 0 | 83 | 5 | 11 | 57 | 25 | 6 | 1 | 459 |
| Weapon | 34 | 17 | 25 | 0 | 2 | 3 | 0 | 13 | 2 | 2 | 0 | 845 |
| Force | 9 | 24 | 16 | 0 | 1 | 0 | 2 | 4 | 3 | 1 | 0 | 371 |
| Mission | 0 | 144 | 0 | 0 | 0 | 4 | 0 | 18 | 0 | 0 | 0 | 124 |
| Network | 0 | 5 | 11 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 0 | 27 |
| Modes | 0 | 0 | 28 | 0 | 0 | 0 | 2 | 0 | 33 | 0 | 0 | 53 |
| Bots | 0 | 0 | 39 | 0 | 0 | 0 | 1 | 0 | 7 | 0 | 0 | 44 |
| Vehicle | 0 | 2 | 0 | 0 | 0 | 0 | 0 | 15 | 0 | 0 | 0 | 12 |
| Total | 442 | 518 | 268 | 5 | 153 | 63 | 45 | 237 | 174 | 114 | 6 | 5183 |

### Sharing by variant

Each active target counts once per participating variant. The same-mode column counts decisions also executed by the other title in that mode, including four-way decisions. Other sharing requires a different mode without that counterpart. Inactive and pending reviews contribute to neither the rows nor their totals.

| Variant | Active targets | Same mode across titles | Other sharing | This variant only |
|---|---:|---:|---:|---:|
| JK2SP | 1,136 | 1,061 | 12 | 63 |
| JK2MP | 770 | 716 | 9 | 45 |
| JK3SP | 1,457 | 1,061 | 159 | 237 |
| JK3MP | 1,147 | 716 | 257 | 174 |

### Candidate overlap

The local `.tmp/sourcemap/sharing.json` queue groups exact clangd ranges and lists each mapping, target number and applicable variants. A common address alone cannot establish shared behavior. Only resolved, non-provisional ranges enter the counts below.

Of 120 fully reviewed [four-variant ranges](jkx-implementation-sharing.md), 94 share every mapped decision, 15 mix common and narrower decisions, and 11 have no confirmed four-way decision.

Of 377 fully reviewed [SP ranges](jkx-implementation-sharing.md#campaign-scripting), both titles share every mapped decision in 327, some decisions in 20 and no confirmed decision in 30. These figures include decisions also used in multiplayer.

Of 220 fully reviewed [MP ranges](jkx-implementation-sharing.md#multiplayer-simulation), both titles share every mapped decision in 181, some decisions in 9 and no confirmed decision in 30. These figures include decisions also used in single-player.

| Mapped variants per distinct range | Ranges | With pending reviews |
|---|---:|---:|
| Common | 521 | 401 |
| SP | 1372 | 995 |
| MP | 923 | 703 |
| JK2 | 3 | 2 |
| JK3 | 88 | 47 |
| JK2SP | 112 | 77 |
| JK2MP | 18 | 3 |
| JK3SP | 433 | 305 |
| JK3MP | 358 | 260 |
| Other | 210 | 160 |


## Semantic blocks

2481 explicit mappings · 2366 whole function · 115 partial function · 395 common · 1007 specialized.

10,365 indexed symbols · 118,422 syntactic selections including function bodies. These are unreviewed working-reference and JKX candidates.

3896 unchanged | 3237 relocated | 75 modified | 0 extracted | 0 ambiguous | 0 missing | 0 unavailable

3451 invalidated review axes across 786 responsibilities. Prior evidence stays in the register.

| Variant | Explicit | Owner candidate | Ambiguous | Unmapped | Excluded |
|---|---:|---:|---:|---:|---:|
| jk2mp | 490 | 0 | 0 | 89 | 804 |
| jk2sp | 766 | 0 | 0 | 84 | 533 |
| jk3mp | 708 | 0 | 0 | 368 | 307 |
| jk3sp | 953 | 0 | 0 | 120 | 310 |

Each row counts responsibilities once. An explicit range can cover only part of one decision. Candidates include owner-only suggestions. No candidate changes implementation or review scores.

### Unmapped review

The four columns partition the unmapped total above. Pending means at least one axis still needs review. Reviewed rows with any blocked outcome count once under blocked. Mixed missing and inactive rows count under missing. No unmapped row earns implementation credit.

| Variant | Reviewed missing | Reviewed blocked | Retail inactive | Pending |
|---|---:|---:|---:|---:|
| jk2mp | 80 | 1 | 8 | 0 |
| jk2sp | 63 | 0 | 21 | 0 |
| jk3mp | 342 | 3 | 23 | 0 |
| jk3sp | 94 | 1 | 25 | 0 |

26,751 dependent paths are listed in `.tmp/sourcemap/blocks.json`. The direct findings follow.

- jk2mp world.shield-station Â· pending behavior, callTree via world.shield-station.mp.w5 Â· runtime requalification required
- jk3mp world.shield-station Â· pending behavior, callTree via world.shield-station.mp.w5 Â· runtime requalification required
- jk2sp player.stride Â· pending behavior, callTree, structure via player.stride.sp.audio Â· runtime requalification required
- jk2mp player.stride Â· pending behavior, callTree, structure via player.stride.mp.audio Â· runtime requalification required
- jk3mp player.stride Â· pending behavior, callTree, structure via player.stride.mp.audio Â· runtime requalification required
- jk2sp systems.save Â· pending behavior, callTree via systems.save.sp.1 Â· runtime requalification required
- jk3sp systems.save Â· pending behavior, callTree via systems.save.sp.1 Â· runtime requalification required
- jk3sp weapon.noghri Â· pending behavior, callTree via weapon.noghri.sp.1 Â· runtime requalification required
- jk3mp world.ceiling-turret Â· pending behavior, callTree via world.ceiling-turret.mp.w6 Â· runtime requalification required
- jk2sp mission.trigger Â· pending behavior, callTree, structure via mission.trigger.sp.1 Â· runtime requalification required
- jk3sp mission.trigger Â· pending behavior, callTree, structure via mission.trigger.sp.1 Â· runtime requalification required
- jk2mp mission.trigger Â· pending behavior, callTree, structure via mission.trigger.mp.1 Â· runtime requalification required
- jk3mp mission.trigger Â· pending behavior, callTree, structure via mission.trigger.mp.1 Â· runtime requalification required
- jk2sp systems.lifetime Â· pending behavior, callTree via systems.lifetime.sp.1 Â· runtime requalification required
- jk3sp systems.lifetime Â· pending behavior, callTree via systems.lifetime.sp.1 Â· runtime requalification required
- jk2mp systems.lifetime Â· pending behavior, callTree via systems.lifetime.mp.1 Â· runtime requalification required
- jk3mp systems.lifetime Â· pending behavior, callTree via systems.lifetime.mp.1 Â· runtime requalification required
- jk2sp systems.client-frame Â· pending behavior, callTree via systems.client-frame.sp.2 Â· runtime requalification required
- jk3sp systems.client-frame Â· pending behavior, callTree via systems.client-frame.sp.2 Â· runtime requalification required
- jk2mp systems.client-frame Â· pending behavior, callTree via systems.client-frame.mp.2 Â· runtime requalification required
- jk3mp systems.client-frame Â· pending behavior, callTree via systems.client-frame.mp.2 Â· runtime requalification required
- jk2mp world.ammo-station Â· pending behavior, callTree via world.ammo-station.mp.w5 Â· runtime requalification required
- jk3mp world.ammo-station Â· pending behavior, callTree via world.ammo-station.mp.w5 Â· runtime requalification required
- jk2mp bots.roster Â· pending behavior, callTree, structure via bots.roster.mp.1 Â· runtime requalification required
- jk3mp bots.roster Â· pending behavior, callTree, structure via bots.roster.mp.5 Â· runtime requalification required
- jk2mp bots.reset Â· pending behavior, callTree via bots.reset.mp.2 Â· runtime requalification required
- jk3mp bots.reset Â· pending behavior, callTree via bots.reset.mp.2 Â· runtime requalification required
- jk2sp combat.radius Â· pending behavior, callTree via combat.radius.sp.1 Â· runtime requalification required
- jk3sp combat.radius Â· pending behavior, callTree via combat.radius.sp.1 Â· runtime requalification required
- jk2mp combat.radius Â· pending behavior, callTree via combat.radius.mp.1 Â· runtime requalification required
- jk3mp combat.radius Â· pending behavior, callTree via combat.radius.mp.1 Â· runtime requalification required
- jk2sp world.teleporter Â· pending behavior, callTree, structure via world.teleporter.sp.w7 Â· runtime requalification required
- jk3sp world.teleporter Â· pending behavior, callTree, structure via world.teleporter.sp.w7 Â· runtime requalification required
- jk2mp world.teleporter Â· pending behavior, callTree, structure via world.teleporter.mp.w7 Â· runtime requalification required
- jk3mp world.teleporter Â· pending behavior, callTree, structure via world.teleporter.mp.w7 Â· runtime requalification required
- jk2sp presentation.state-transition Â· pending behavior, callTree, structure via presentation.state-transition.sp.review1 Â· runtime requalification required
- jk3sp presentation.state-transition Â· pending behavior, callTree, structure via presentation.state-transition.sp.review1 Â· runtime requalification required
- jk2mp combat.accuracy Â· pending behavior, callTree via combat.accuracy.mp.review2 Â· runtime requalification required
- jk3mp combat.accuracy Â· pending behavior, callTree via combat.accuracy.mp.review2 Â· runtime requalification required
- jk2sp world.turret-splash Â· pending behavior, callTree via world.turret-splash.sp.w6 Â· runtime requalification required
- jk3sp world.turret-splash Â· pending behavior, callTree via world.turret-splash.sp.w6 Â· runtime requalification required
- jk3mp world.turret-splash Â· pending behavior, callTree via world.turret-splash.mp.w6 Â· runtime requalification required
- jk2sp systems.cvar-registration Â· pending behavior, callTree via systems.cvar-registration.sp.owner1 Â· runtime requalification required
- jk3sp systems.cvar-registration Â· pending behavior, callTree via systems.cvar-registration.sp.owner1 Â· runtime requalification required
- jk2mp systems.cvar-registration Â· pending behavior, callTree via systems.cvar-registration.mp.owner2 Â· runtime requalification required
- jk3mp systems.cvar-registration Â· pending behavior, callTree via systems.cvar-registration.mp.owner2 Â· runtime requalification required
- jk2mp systems.entity-occupancy Â· pending behavior, callTree via systems.entity-occupancy.mp.owner2 Â· runtime requalification required
- jk3mp systems.entity-occupancy Â· pending behavior, callTree via systems.entity-occupancy.mp.owner2 Â· runtime requalification required
- jk2sp systems.level-startup Â· pending behavior, callTree via systems.level-startup.sp.owner1 Â· runtime requalification required
- jk3sp systems.level-startup Â· pending behavior, callTree via systems.level-startup.sp.owner1 Â· runtime requalification required
- jk2mp systems.level-startup Â· pending behavior, callTree via systems.level-startup.mp.owner2 Â· runtime requalification required
- jk3mp systems.level-startup Â· pending behavior, callTree via systems.level-startup.mp.owner2 Â· runtime requalification required
- jk2sp world.crystal-crate Â· pending behavior, callTree via world.crystal-crate.sp.w5 Â· runtime requalification required
- jk3sp world.crystal-crate Â· pending behavior, callTree via world.crystal-crate.sp.w5 Â· runtime requalification required
- jk2sp world.gravity-target Â· pending behavior, callTree, structure via world.gravity-target.sp.w7 Â· runtime requalification required
- jk3sp world.gravity-target Â· pending behavior, callTree, structure via world.gravity-target.sp.w7 Â· runtime requalification required
- jk2mp world.health-station Â· pending behavior, callTree via world.health-station.mp.w5 Â· runtime requalification required
- jk3mp world.health-station Â· pending behavior, callTree via world.health-station.mp.w5 Â· runtime requalification required
- jk2sp world.level-defaults Â· pending behavior, callTree via world.level-defaults.sp.owner1 Â· runtime requalification required
- jk3sp world.level-defaults Â· pending behavior, callTree via world.level-defaults.sp.owner1 Â· runtime requalification required
- jk2mp world.level-defaults Â· pending behavior, callTree via world.level-defaults.mp.owner2 Â· runtime requalification required
- jk3mp world.level-defaults Â· pending behavior, callTree via world.level-defaults.mp.owner2 Â· runtime requalification required
- jk3mp world.level-defaults Â· pending behavior, callTree via world.level-defaults.mp.distance Â· runtime requalification required
- jk2mp world.level-defaults Â· pending behavior, callTree, structure via world.level-defaults.mp.gravity Â· runtime requalification required
- jk3mp world.level-defaults Â· pending behavior, callTree, structure via world.level-defaults.mp.gravity Â· runtime requalification required
- jk3mp world.light-switch Â· pending behavior, callTree via world.light-switch.mp.w8 Â· runtime requalification required
- jk3mp world.map-turret Â· pending behavior, callTree via world.map-turret.mp.w6 Â· runtime requalification required
- jk2mp world.speaker Â· pending behavior, callTree via world.speaker.mp.broadcast Â· runtime requalification required
- jk3mp world.speaker Â· pending behavior, callTree via world.speaker.mp.broadcast Â· runtime requalification required
- jk2sp world.target-teleport Â· pending behavior, callTree, structure via world.target-teleport.sp.w7 Â· runtime requalification required
- jk3sp world.target-teleport Â· pending behavior, callTree, structure via world.target-teleport.sp.w7 Â· runtime requalification required
- jk2mp world.target-teleport Â· pending behavior, callTree, structure via world.target-teleport.mp.w7 Â· runtime requalification required
- jk3mp world.target-teleport Â· pending behavior, callTree, structure via world.target-teleport.mp.w7 Â· runtime requalification required
- jk2sp world.trigger-rearm Â· pending behavior, callTree, structure via world.trigger-rearm.sp.owner1 Â· runtime requalification required
- jk3sp world.trigger-rearm Â· pending behavior, callTree, structure via world.trigger-rearm.sp.owner1 Â· runtime requalification required
- jk3mp world.trigger-rearm Â· pending behavior, callTree, structure via world.trigger-rearm.mp.owner2 Â· runtime requalification required
- jk3mp world.turret-respawn Â· pending behavior, callTree via world.turret-respawn.mp.w6 Â· runtime requalification required
- jk2mp bots.library-lifetime Â· pending behavior, callTree via bots.library-lifetime.mp.owner1 Â· runtime requalification required
- jk3mp bots.library-lifetime Â· pending behavior, callTree via bots.library-lifetime.mp.owner1 Â· runtime requalification required
- jk2sp saber.kick-contact Â· pending behavior, callTree via saber.kick-contact.sp.s42 Â· runtime requalification required
- jk3sp saber.kick-contact Â· pending behavior, callTree via saber.kick-contact.sp.s43 Â· runtime requalification required
- jk2mp weapon.item-precache Â· pending behavior, callTree via weapon.item-precache.mp.owner1 Â· runtime requalification required
- jk3mp weapon.item-precache Â· pending behavior, callTree via weapon.item-precache.mp.owner1 Â· runtime requalification required
- jk3sp npc.animation-events Â· pending behavior, callTree via npc.animation-events.sp.owner1 Â· runtime requalification required
- jk2sp npc.animation-events Â· pending behavior, callTree, structure via npc.animation-events.sp.owner2 Â· runtime requalification required
- jk2sp npc.follow-route Â· pending behavior, callTree, structure via npc.follow-route.sp.n7 Â· runtime requalification required
- jk3sp npc.follow-route Â· pending behavior, callTree, structure via npc.follow-route.sp.n7 Â· runtime requalification required
- jk3mp npc.follow-route Â· pending behavior, callTree, structure via npc.follow-route.mp.n7 Â· runtime requalification required
- jk2sp npc.spawn-effects Â· pending behavior, callTree via npc.spawn-effects.sp.owner1 Â· runtime requalification required
- jk3sp npc.spawn-effects Â· pending behavior, callTree via npc.spawn-effects.sp.owner1 Â· runtime requalification required
- jk2sp presentation.animation-cues Â· pending behavior, callTree, structure via presentation.animation-cues.sp.owner1 Â· runtime requalification required
- jk3sp presentation.animation-cues Â· pending behavior, callTree, structure via presentation.animation-cues.sp.owner1 Â· runtime requalification required
- jk2mp presentation.auto-switch Â· pending behavior via presentation.auto-switch.mp.native Â· runtime requalification required
- jk3mp presentation.auto-switch Â· pending behavior via presentation.auto-switch.mp.native Â· runtime requalification required
- jk2sp presentation.client-reset Â· pending behavior, callTree via presentation.client-reset.sp.owner1 Â· runtime requalification required
- jk3sp presentation.client-reset Â· pending behavior, callTree via presentation.client-reset.sp.owner1 Â· runtime requalification required
- jk2mp presentation.crosshair-choice Â· pending behavior, callTree, structure via presentation.crosshair-choice.mp.owner1 Â· runtime requalification required
- jk3mp presentation.crosshair-choice Â· pending behavior, callTree, structure via presentation.crosshair-choice.mp.owner1 Â· runtime requalification required
- jk2mp presentation.demo-list Â· pending behavior, callTree, structure via presentation.demo-list.mp.native Â· runtime requalification required
- jk3mp presentation.demo-list Â· pending behavior, callTree, structure via presentation.demo-list.mp.native Â· runtime requalification required
- jk2mp presentation.menu-actions Â· pending behavior, callTree, structure via presentation.menu-actions.mp.owner1 Â· runtime requalification required
- jk3mp presentation.menu-actions Â· pending behavior, callTree, structure via presentation.menu-actions.mp.owner1 Â· runtime requalification required
- jk2mp presentation.menu-model-choice Â· pending behavior, callTree, structure via presentation.menu-model-choice.mp.owner1 Â· runtime requalification required
- jk3mp presentation.menu-model-choice Â· pending behavior, callTree, structure via presentation.menu-model-choice.mp.owner1 Â· runtime requalification required
- jk2mp presentation.menu-override Â· pending behavior, callTree, structure via presentation.menu-override.mp.owner1 Â· runtime requalification required
- jk3mp presentation.menu-override Â· pending behavior, callTree, structure via presentation.menu-override.mp.owner1 Â· runtime requalification required
- jk2mp presentation.menu-script-state Â· pending behavior, callTree, structure via presentation.menu-script-state.mp.owner1 Â· runtime requalification required
- jk3mp presentation.menu-script-state Â· pending behavior, callTree, structure via presentation.menu-script-state.mp.owner1 Â· runtime requalification required
- jk3mp presentation.quick-chat Â· pending behavior, callTree via presentation.quick-chat.mp.native Â· runtime requalification required
- jk2mp presentation.server-command-dispatch Â· pending behavior, callTree via presentation.server-command-dispatch.mp.owner2 Â· runtime requalification required
- jk3mp presentation.server-command-dispatch Â· pending behavior, callTree via presentation.server-command-dispatch.mp.owner2 Â· runtime requalification required
- jk2mp presentation.server-join Â· pending behavior, callTree, structure via presentation.server-join.mp.native Â· runtime requalification required
- jk3mp presentation.server-join Â· pending behavior, callTree, structure via presentation.server-join.mp.native Â· runtime requalification required
- jk2mp presentation.server-refresh Â· pending behavior, callTree, structure via presentation.server-refresh.mp.native Â· runtime requalification required
- jk3mp presentation.server-refresh Â· pending behavior, callTree, structure via presentation.server-refresh.mp.native Â· runtime requalification required
- jk2mp presentation.server-status Â· pending behavior, callTree, structure via presentation.server-status.mp.native Â· runtime requalification required
- jk3mp presentation.server-status Â· pending behavior, callTree, structure via presentation.server-status.mp.native Â· runtime requalification required
- jk3sp presentation.use-hint Â· pending behavior, callTree via presentation.use-hint.sp.owner1 Â· runtime requalification required
- jk2sp presentation.world-speaker Â· pending behavior, callTree, structure via presentation.world-speaker.sp.owner1 Â· runtime requalification required
- jk3sp presentation.world-speaker Â· pending behavior, callTree, structure via presentation.world-speaker.sp.owner1 Â· runtime requalification required
- jk2mp presentation.world-speaker Â· pending behavior, callTree, structure via presentation.world-speaker.mp.owner2 Â· runtime requalification required
- jk3mp presentation.world-speaker Â· pending behavior, callTree, structure via presentation.world-speaker.mp.owner2 Â· runtime requalification required

## Source reconciliation

Schema 5 tracks three independent reviews per variant. Counts below are pending records, including exclusions. Existing implementation scores and historical gameplay observations remain separate. A pending review neither grants nor removes credit.

| Variant | Structure | Call tree | Behavior | Any pending | Of which excluded |
|---|---:|---:|---:|---:|---:|
| JK2SP | 586 | 949 | 860 | 956 | 396 |
| JK2MP | 754 | 946 | 854 | 948 | 601 |
| JK3SP | 428 | 917 | 816 | 923 | 220 |
| JK3MP | 396 | 745 | 651 | 749 | 231 |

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
