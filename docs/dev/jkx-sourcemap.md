# JKX gameplay sourcemap

Review baseline `b8d3fe851`. JK2SP `260c59c2` · JK2MP `85f5846` · JK3SP `260c59c2` · JK3MP `260c59c2`

[60% review criteria](roadmap/jkx.md#phase-3--60-architecture-review) · [Refresh and local reports](#reproduction) · [Campaign evidence](jkx-sp-sourcemap.md) · [Multiplayer evidence](jkx-mp-sourcemap.md)

## Milestone

Pending means the responsibility register is incomplete. Only approved scope unlocks milestone percentages. Each variant must reach 60% independently and pass the roadmap's gameplay and system gates.

| Variant | Cited | Cross-linked¹ | Reviewed / eligible | Assigned | Unassigned | Implementation | Verified / implemented | Verified / scope | Change | 60% score |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| JK2SP | 1,607 | 496 | 1,177 / 3,574 | 2,065 | 1,509 | Pending | Pending | Pending | — | Pending |
| JK2MP | 838 | 318 | 940 / 3,382 | 1,363 | 2,019 | Pending | Pending | Pending | — | Pending |
| JK3SP | 1,602 | — | 1,497 / 4,678 | 2,939 | 1,739 | Pending | Pending | Pending | — | Pending |
| JK3MP | 1,557 | — | 1,744 / 6,006 | 2,887 | 3,119 | Pending | Pending | Pending | — | Pending |

¹ Cross-linked counts distinct Outcast definitions listed with JKX functions in numbered SP rows or MP decision, partial and native mappings. This includes adjacent responsibilities and partial ports. Each definition counts once even when several reports cite it. Academy lacks this structured pairing import. Cited includes name candidates. Assigned counts distinct source definitions attached to registered responsibilities, including unresolved candidates. Reviewed counts semantic dispositions imported from the JK2MP crosswalk plus explicit definition reviews, counted once. Other prose findings await indexing. An unassigned definition may already have working code.

Excluded parser captures named `if` in column order: 0, 3, 1, 9. Inactive definitions: 0, 3, 0, 0.

## Responsibility discovery

Discovery counts eligible retail definitions with a reviewed mapping, a supporting role, a verified native owner or a justified exclusion. New proposals and unresolved definitions stay in scope. A consolidated scope review establishes a source assignment only. Assignments without a scope or source review remain unresolved. Each definition counts once. Native here counts standalone replacements only. Mapped Q4 and mixed decisions appear under [decision ownership](#decision-ownership).

| Variant | Eligible | Mapped | Supporting | Native | Excluded | New | Unresolved | Discovery |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 3,574 | 2,063 | 820 | 35 | 633 | 0 | 23 | 99.4% |
| JK2MP | 3,382 | 1,363 | 433 | 50 | 1,437 | 0 | 99 | 97.1% |
| JK3SP | 4,678 | 2,936 | 1,254 | 34 | 427 | 0 | 27 | 99.4% |
| JK3MP | 6,006 | 2,886 | 1,017 | 48 | 1,985 | 0 | 70 | 98.8% |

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
| JK2SP | 508 | 368 | 0 |
| JK2MP | 337 | 539 | 0 |
| JK3SP | 663 | 213 | 0 |
| JK3MP | 675 | 201 | 0 |

#### Implementation of consolidated proposals

Only source-identified outcomes enter this table. It includes both native-first and retail-first proposals. A partial match identifies a working subset. Blocked outcomes need additional evidence. Inactive retail branches remain uncredited.

| Variant | Sourced outcomes | Implemented | Partial | Missing | Blocked | Inactive | Open |
|---|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 509 | 390 | 85 | 4 | 4 | 26 | 0 |
| JK2MP | 337 | 248 | 68 | 2 | 5 | 14 | 0 |
| JK3SP | 664 | 493 | 128 | 3 | 5 | 35 | 0 |
| JK3MP | 676 | 482 | 140 | 12 | 12 | 30 | 0 |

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
| Player | 97.1% · 94.9% · 0.0% | 99.0% · 92.9% · 0.0% | 98.3% · 93.8% · 0.0% | 99.7% · 87.1% · 0.0% |
| Combat | 100.0% · 95.5% · 0.0% | 96.4% · 95.0% · 0.0% | 100.0% · 96.0% · 0.0% | 97.7% · 100.0% · 0.0% |
| World | 100.0% · 95.2% · 0.0% | 100.0% · 94.4% · 0.0% | 100.0% · 87.9% · 0.0% | 100.0% · 84.4% · 0.0% |
| Presentation | 98.7% · 57.7% · 0.0% | 91.4% · 58.1% · 0.0% | 98.8% · 52.8% · 0.0% | 96.0% · 54.7% · 0.0% |
| Systems | 99.3% · 96.3% · 0.0% | 96.8% · 81.2% · 0.0% | 99.7% · 96.3% · 0.0% | 98.1% · 80.0% · 0.0% |
| Npc | 99.9% · 88.0% · 0.0% | N/A · 100.0% · 0.0% | 99.7% · 86.2% · 0.0% | 99.7% · 75.7% · 0.0% |
| Jedi | 100.0% · 95.7% · 0.0% | N/A · 100.0% · 0.0% | 100.0% · 66.7% · 0.0% | N/A · 43.5% · 0.0% |
| Saber | 100.0% · 100.0% · 0.0% | 100.0% · 100.0% · 0.0% | 99.7% · 100.0% · 0.0% | 100.0% · 99.2% · 0.0% |
| Weapon | 100.0% · 97.0% · 0.0% | 100.0% · 94.5% · 0.0% | 100.0% · 96.2% · 0.0% | 100.0% · 92.0% · 0.0% |
| Force | N/A · 100.0% · 0.0% | 100.0% · 100.0% · 0.0% | N/A · 100.0% · 0.0% | 100.0% · 100.0% · 0.0% |
| Mission | 100.0% · 84.7% · 0.0% | N/A · 100.0% · 0.0% | 100.0% · 87.1% · 0.0% | 99.7% · 75.7% · 0.0% |
| Network | 100.0% · 100.0% · 0.0% | 100.0% · 100.0% · 0.0% | 100.0% · 100.0% · 0.0% | 99.1% · 92.3% · 0.0% |
| Modes | 60.0% · 50.0% · 0.0% | 100.0% · 97.6% · 0.0% | 60.0% · 50.0% · 0.0% | 100.0% · 95.5% · 0.0% |
| Bots | N/A · N/A · N/A | 99.7% · 100.0% · 0.0% | N/A · N/A · N/A | 99.7% · 97.7% · 0.0% |
| Vehicle | 100.0% · 80.0% · 0.0% | N/A · 0.0% · N/A | 97.9% · 50.0% · 0.0% | 98.7% · 43.3% · 0.0% |
| All | 99.4% · 85.9% · 0.0% | 97.1% · 84.6% · 0.0% | 99.4% · 82.6% · 0.0% | 98.8% · 78.2% · 0.0% |

## JKX reverse discovery

Of 8,909 indexed functions under `src/game/jkx/`, 4,885 have an owner or block link. Reverse triage covers 1,631 functions, including 1,173 without those links. 2,851 have neither. A function can contain several decisions. These figures describe traceability only.

| Variant | Linked | JKX decisions | Supporting | Mixed | Pending | Registered IDs | Proposed IDs |
|---|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 2200 | 570 | 341 | 93 | 0 | 195 | 0 |
| JK2MP | 1726 | 254 | 118 | 15 | 0 | 80 | 0 |
| JK3SP | 2772 | 754 | 357 | 91 | 0 | 229 | 0 |
| JK3MP | 2928 | 300 | 127 | 19 | 0 | 96 | 0 |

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
| presentation | 24 | 17 | 26 | 16 | — |
| systems | 5 | 4 | 6 | 4 | — |
| npc | 108 | 2 | 159 | 2 | — |
| jedi | 66 | 0 | 85 | 0 | — |
| saber | 150 | 52 | 172 | 61 | — |
| weapon | 65 | 64 | 75 | 70 | — |
| force | 37 | 33 | 62 | 37 | — |
| mission | 45 | 0 | 56 | 0 | — |
| network | 0 | 29 | 0 | 30 | — |
| modes | 0 | 3 | 0 | 14 | — |
| bots | 0 | 29 | 0 | 34 | — |
| vehicle | 7 | 0 | 55 | 9 | — |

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
| [Player](jkx-player-source-inventory.md) | 79 | 161 · 100/243 · 55/58 | 82 · 76/203 · 50.33/54 | 154 · 115/361 · 70/75 | 89 · 125/341 · 59.33/68 |
| [Combat](jkx-combat-source-inventory.md) | 28 | 25 · 20/42 · 20/21 | 14 · 11/28 · 18/19 | 25 · 21/46 · 23/24 | 17 · 17/43 · 22/22 |
| [World](jkx-world-source-inventory.md) | 144 | 138 · 73/291 · 115/121 | 124 · 49/160 · 66/70 | 144 · 76/340 · 122/139 | 131 · 67/280 · 90/107 |
| [Presentation](jkx-presentation-source-inventory.md) | 276 | 271 · 276/818 · 100/174 | 232 · 262/687 · 112/195 | 271 · 293/897 · 101/192 | 234 · 285/875 · 125/231 |
| [Systems](jkx-systems-source-inventory.md) | 26 | 79 · 45/297 · 26/27 | 50 · 243/1060 · 12/15 | 115 · 223/778 · 26/27 | 60 · 422/1272 · 15/19 |
| [Npc](jkx-npc-source-inventory.md) | 242 | 603 · 124/703 · 163.67/186 | 0 · N/A · 3/3 | 543 · 158/907 · 207.17/240 | 609 · 179/726 · 148.67/197 |
| [Jedi](jkx-jedi-source-inventory.md) | 54 | 56 · 55/56 · 44/46 | 0 · N/A · 1/1 | 52 · 59/84 · 38/57 | 0 · N/A · 20/46 |
| [Saber](jkx-saber-source-inventory.md) | 126 | 65 · 61/65 · 77/77 | 23 · 39/46 · 74/74 | 86 · 73/307 · 125/125 | 51 · 50/326 · 124/125 |
| [Weapon](jkx-weapon-source-inventory.md) | 92 | 94 · 49/174 · 65/67 | 76 · 62/120 · 69/73 | 90 · 56/194 · 75/78 | 77 · 82/164 · 80/87 |
| [Force](jkx-force-source-inventory.md) | 32 | 0 · N/A · 23/23 | 22 · 45/62 · 33/33 | 0 · N/A · 29/29 | 21 · 44/67 · 36/36 |
| [Mission](jkx-mission-source-inventory.md) | 125 | 66 · 368/803 · 105.17/124 | 0 · N/A · 4/4 | 61 · 407/584 · 117.67/137 | 56 · 322/767 · 55.5/73 |
| [Network](jkx-network-source-inventory.md) | 23 | 34 · 3/67 · 1/1 | 28 · 31/71 · 19/19 | 35 · 4/80 · 1/1 | 28 · 46/112 · 24/27 |
| [Modes](jkx-modes-source-inventory.md) | 60 | 5 · 2/5 · 1/2 | 6 · 11/41 · 42/43 | 5 · 2/5 · 1/2 | 6 · 12/40 · 62/65 |
| [Bots](jkx-bots-source-inventory.md) | 39 | 0 · N/A · — | 181 · 111/904 · 40/40 | 0 · N/A · — | 175 · 73/915 · 42/43 |
| [Vehicle](jkx-vehicle-source-inventory.md) | 37 | 10 · 1/10 · 6/7 | 0 · N/A · 0/1 | 21 · 10/95 · 23/40 | 3 · 20/78 · 16/36 |

Vehicles, customization and loadouts require explicit scope review before approval.

## Outcast crosswalk coverage

Each row counts distinct retail definitions paired with JKX in that report. A function can appear in several reports. The milestone counts it once. Assignment links a function to a responsibility. Review also includes partial and native findings. Neither establishes gameplay verification. Unnumbered findings and name candidates remain outside this table.

| Report | Paired | Assigned | Unassigned | Reviewed |
|---|---:|---:|---:|---:|
| [MP crosswalk](../../tools/jkx/jk2mp_crosswalk.txt) | 318 | 266 | 52 | 318 |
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
| JK2SP | 934 | 801.83 | 98.67 | 4 | 3.5 | 26 | 0 | 98.5 | 0 | 0 | 0 |
| JK2MP | 644 | 543.33 | 75 | 3 | 5 | 17.67 | 0 | 87.83 | 0 | 0 | 0 |
| JK3SP | 1166 | 958.83 | 163.67 | 3 | 4.5 | 36 | 0 | 108.43 | 0 | 0 | 0 |
| JK3MP | 1182 | 919.5 | 194.5 | 19.33 | 15 | 33.67 | 0 | 87.17 | 0 | 0 | 0 |

## Outcast SP outcome audit

These are unweighted counts of individual JK2SP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Inactive | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Player | 56 | 2 | 0 | 0 | 1 | 0 | 9 | 0 |
| Combat | 21 | 1 | 0 | 0 | 0 | 0 | 8 | 0 |
| World | 118 | 1 | 0 | 0 | 5 | 0 | 20 | 0 |
| Presentation | 101 | 62 | 4 | 1 | 7 | 0 | 2 | 0 |
| Systems | 26 | 1 | 0 | 0 | 0 | 0 | 2 | 0 |
| Npc | 168 | 9 | 0 | 2 | 12 | 0 | 13 | 0 |
| Jedi | 44 | 2 | 0 | 0 | 0 | 0 | 10 | 0 |
| Saber | 76 | 0 | 0 | 0 | 0 | 0 | 16 | 0 |
| Weapon | 65 | 1 | 0 | 0 | 1 | 0 | 9 | 0 |
| Force | 26 | 0 | 0 | 0 | 0 | 0 | 2 | 0 |
| Mission | 111 | 20 | 0 | 0 | 0 | 0 | 1 | 0 |
| Network | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| Modes | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| Vehicle | 4 | 0 | 0 | 1 | 0 | 0 | 4 | 0 |
| Total | 818 | 100 | 4 | 4 | 26 | 0 | 96 | 0 |

## Outcast MP outcome audit

These are unweighted counts of individual JK2MP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Inactive | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Player | 52 | 1 | 0 | 0 | 3 | 0 | 9 | 0 |
| Combat | 19 | 0 | 0 | 0 | 1 | 0 | 11 | 0 |
| World | 68 | 3 | 0 | 1 | 0 | 0 | 3 | 0 |
| Presentation | 115 | 67 | 3 | 3 | 10 | 0 | 3 | 0 |
| Systems | 13 | 2 | 0 | 0 | 1 | 0 | 2 | 0 |
| Npc | 3 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| Jedi | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| Saber | 73 | 0 | 0 | 0 | 0 | 0 | 16 | 0 |
| Weapon | 69 | 1 | 0 | 0 | 3 | 0 | 23 | 0 |
| Force | 36 | 0 | 0 | 0 | 0 | 0 | 13 | 0 |
| Mission | 4 | 0 | 0 | 0 | 0 | 0 | 1 | 0 |
| Network | 19 | 0 | 0 | 0 | 0 | 0 | 2 | 0 |
| Modes | 41 | 1 | 0 | 0 | 0 | 0 | 2 | 0 |
| Bots | 40 | 0 | 0 | 0 | 0 | 0 | 3 | 0 |
| Vehicle | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 0 |
| Total | 553 | 75 | 3 | 5 | 18 | 0 | 88 | 0 |

## Academy SP outcome audit

These are unweighted counts of individual JK3SP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Inactive | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Player | 75 | 2 | 0 | 0 | 3 | 0 | 19 | 0 |
| Combat | 24 | 1 | 0 | 0 | 0 | 0 | 9 | 0 |
| World | 124 | 9 | 0 | 0 | 8 | 0 | 25 | 0 |
| Presentation | 102 | 81 | 3 | 2 | 5 | 0 | 2 | 0 |
| Systems | 26 | 1 | 0 | 0 | 0 | 0 | 3 | 0 |
| Npc | 213 | 17 | 0 | 1 | 16 | 0 | 8 | 0 |
| Jedi | 38 | 19 | 0 | 0 | 0 | 0 | 0 | 0 |
| Saber | 124 | 0 | 0 | 0 | 0 | 0 | 3 | 0 |
| Weapon | 75 | 1 | 0 | 1 | 1 | 0 | 10 | 0 |
| Force | 32 | 0 | 0 | 0 | 0 | 0 | 7 | 0 |
| Mission | 142 | 21 | 0 | 0 | 0 | 0 | 14 | 0 |
| Network | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| Modes | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| Vehicle | 16 | 12 | 0 | 1 | 3 | 0 | 10 | 0 |
| Total | 993 | 165 | 3 | 5 | 36 | 0 | 110 | 0 |

## Academy MP outcome audit

These are unweighted counts of individual JK3MP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Inactive | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Player | 61 | 3 | 1 | 0 | 5 | 0 | 8 | 0 |
| Combat | 23 | 0 | 0 | 0 | 0 | 0 | 13 | 0 |
| World | 92 | 11 | 2 | 2 | 2 | 0 | 6 | 0 |
| Presentation | 128 | 92 | 3 | 5 | 6 | 0 | 1 | 0 |
| Systems | 16 | 3 | 0 | 0 | 1 | 0 | 1 | 0 |
| Npc | 153 | 22 | 11 | 1 | 15 | 0 | 0 | 0 |
| Jedi | 20 | 24 | 2 | 0 | 0 | 0 | 0 | 0 |
| Saber | 123 | 0 | 0 | 0 | 1 | 0 | 3 | 0 |
| Weapon | 80 | 2 | 0 | 1 | 4 | 0 | 10 | 0 |
| Force | 39 | 0 | 0 | 0 | 0 | 0 | 10 | 0 |
| Mission | 56 | 17 | 0 | 1 | 0 | 0 | 1 | 0 |
| Network | 24 | 2 | 0 | 0 | 0 | 0 | 1 | 0 |
| Modes | 63 | 3 | 0 | 0 | 0 | 0 | 9 | 0 |
| Bots | 42 | 0 | 0 | 1 | 0 | 0 | 11 | 0 |
| Vehicle | 13 | 13 | 0 | 4 | 0 | 0 | 2 | 0 |
| Total | 933 | 192 | 19 | 15 | 34 | 0 | 76 | 0 |

## Decision ownership

Count each registered outcome once, including partial work. Q4 owns inherited decisions, JKX owns mod decisions even when calling native services, and Q4+JKX means both supply rules. Retain and extract subdivide the mixed column. SDK share counts Q4 and mixed among attributed outcomes only. Missing and unresolved stay visible. Exclusions are omitted. These unweighted counts measure neither code volume nor parity.

| Variant | Q4 | Q4+JKX | JKX | Missing | Unresolved | Retain | Extract | SDK share |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 53 | 177 | 688 | 4 | 30 | 177 | 0 | 25.1% |
| JK2MP | 43 | 239 | 346 | 3 | 23 | 239 | 0 | 44.9% |
| JK3SP | 39 | 210 | 909 | 3 | 41 | 210 | 0 | 21.5% |
| JK3MP | 39 | 325 | 761 | 19 | 49 | 325 | 0 | 32.4% |

Generate the local reports for per-responsibility decisions. Cells give Q4 / Q4+JKX / JKX counts. A dash means no attributed outcomes.

| Subsystem | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---|---|---|---|
| [Bots](jkx-bots-source-inventory.md) | — | 1 / 8 / 31 | — | 1 / 9 / 32 |
| [Combat](jkx-combat-source-inventory.md) | 0 / 1 / 21 | 0 / 1 / 18 | 0 / 2 / 23 | 0 / 1 / 22 |
| [Force](jkx-force-source-inventory.md) | 0 / 0 / 26 | 0 / 0 / 36 | 0 / 0 / 32 | 0 / 0 / 39 |
| [Jedi](jkx-jedi-source-inventory.md) | 0 / 0 / 46 | 0 / 0 / 1 | 0 / 0 / 57 | 0 / 0 / 44 |
| [Mission](jkx-mission-source-inventory.md) | 0 / 14 / 117 | 0 / 1 / 3 | 0 / 14 / 149 | 0 / 7 / 66 |
| [Modes](jkx-modes-source-inventory.md) | 0 / 2 / 0 | 0 / 35 / 7 | 0 / 2 / 0 | 1 / 51 / 14 |
| [Network](jkx-network-source-inventory.md) | 0 / 1 / 0 | 2 / 14 / 3 | 0 / 1 / 0 | 2 / 18 / 6 |
| [Npc](jkx-npc-source-inventory.md) | 2 / 11 / 164 | 0 / 0 / 3 | 2 / 13 / 215 | 0 / 18 / 157 |
| [Player](jkx-player-source-inventory.md) | 14 / 11 / 33 | 12 / 11 / 30 | 12 / 14 / 51 | 11 / 14 / 39 |
| [Presentation](jkx-presentation-source-inventory.md) | 24 / 100 / 39 | 20 / 132 / 30 | 14 / 123 / 46 | 17 / 161 / 42 |
| [Saber](jkx-saber-source-inventory.md) | 0 / 0 / 76 | 0 / 0 / 73 | 0 / 0 / 124 | 0 / 0 / 123 |
| [Systems](jkx-systems-source-inventory.md) | 6 / 15 / 6 | 3 / 11 / 1 | 6 / 15 / 6 | 3 / 15 / 1 |
| [Vehicle](jkx-vehicle-source-inventory.md) | 0 / 0 / 4 | — | 0 / 2 / 26 | 0 / 3 / 23 |
| [Weapon](jkx-weapon-source-inventory.md) | 6 / 6 / 54 | 2 / 9 / 59 | 4 / 5 / 67 | 2 / 9 / 71 |
| [World](jkx-world-source-inventory.md) | 1 / 16 / 102 | 3 / 17 / 51 | 1 / 19 / 113 | 2 / 19 / 82 |

### Academy ownership planning

One plan per applicable responsibility. Confirmed requires a matching observed path. Expected records a proposed owner supported by retail evidence. Undecided leaves the choice open. Plans contribute zero coverage or verification credit.

| Variant | Confirmed Q4 | Confirmed mixed | Confirmed JKX | Expected Q4 | Expected mixed | Expected JKX | Undecided |
|---|---:|---:|---:|---:|---:|---:|---:|
| JK3SP | 5 | 26 | 32 | 0 | 0 | 1 | 1009 |
| JK3MP | 4 | 39 | 84 | 0 | 0 | 2 | 949 |

## Implementation sharing

Each JKX target has an independent review of which variants execute its decision. A repeated range can serve different decisions. Counts describe mapped targets, not unique functions, implementation credit or runtime verification.

Common covers all four variants. SP and MP cover both titles in one mode. JK2 and JK3 cover both modes of one title. Other covers the remaining combinations. Inactive means the mapped path cannot execute that decision in its indicated variants. It does not exclude the retail responsibility. Use `--inactive` instead of `--variants` only with evidence of the gate.

| Subsystem | Common | SP | MP | JK2 | JK3 | JK2SP | JK2MP | JK3SP | JK3MP | Other | Inactive | Pending |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Player | 101 | 117 | 108 | 1 | 39 | 4 | 17 | 65 | 91 | 8 | 0 | 4 |
| Combat | 26 | 43 | 38 | 0 | 0 | 0 | 0 | 12 | 12 | 7 | 0 | 9 |
| World | 452 | 473 | 239 | 0 | 73 | 50 | 27 | 159 | 256 | 206 | 4 | 12 |
| Presentation | 573 | 229 | 488 | 16 | 76 | 48 | 33 | 175 | 155 | 109 | 3 | 108 |
| Systems | 75 | 93 | 52 | 0 | 4 | 3 | 2 | 9 | 22 | 7 | 2 | 4 |
| Npc | 12 | 373 | 7 | 0 | 69 | 107 | 0 | 367 | 418 | 365 | 1 | 46 |
| Jedi | 0 | 122 | 5 | 0 | 11 | 6 | 0 | 88 | 90 | 66 | 0 | 34 |
| Saber | 181 | 86 | 139 | 0 | 137 | 10 | 15 | 106 | 94 | 6 | 0 | 48 |
| Weapon | 302 | 247 | 253 | 0 | 9 | 4 | 4 | 45 | 86 | 4 | 0 | 13 |
| Force | 29 | 133 | 151 | 1 | 1 | 0 | 4 | 78 | 41 | 5 | 0 | 13 |
| Mission | 16 | 406 | 10 | 0 | 0 | 4 | 3 | 94 | 111 | 366 | 0 | 21 |
| Network | 0 | 14 | 127 | 0 | 0 | 0 | 0 | 0 | 55 | 0 | 0 | 5 |
| Modes | 0 | 7 | 231 | 0 | 0 | 0 | 24 | 0 | 158 | 0 | 0 | 3 |
| Bots | 0 | 0 | 202 | 0 | 0 | 0 | 14 | 0 | 24 | 0 | 3 | 0 |
| Vehicle | 0 | 38 | 0 | 0 | 137 | 0 | 0 | 42 | 113 | 0 | 0 | 4 |
| Total | 1767 | 2381 | 2050 | 18 | 556 | 236 | 143 | 1240 | 1726 | 1149 | 13 | 324 |

### Sharing by variant

Each active target counts once per participating variant. The same-mode column counts decisions also executed by the other title in that mode, including four-way decisions. Other sharing requires a different mode without that counterpart. Inactive and pending reviews contribute to neither the rows nor their totals.

| Variant | Active targets | Same mode across titles | Other sharing | This variant only |
|---|---:|---:|---:|---:|
| JK2SP | 5,510 | 5,218 | 56 | 236 |
| JK2MP | 4,033 | 3,858 | 32 | 143 |
| JK3SP | 7,055 | 5,218 | 597 | 1,240 |
| JK3MP | 7,234 | 3,858 | 1,650 | 1,726 |

### Candidate overlap

The local `.tmp/sourcemap/sharing.json` queue groups exact clangd ranges and lists each mapping, target number and applicable variants. A common address alone cannot establish shared behavior. Only resolved, non-provisional ranges enter the counts below.

Of 700 fully reviewed [four-variant ranges](jkx-implementation-sharing.md), 471 share every mapped decision, 127 mix common and narrower decisions, and 102 have no confirmed four-way decision.

Of 1,692 fully reviewed [SP ranges](jkx-implementation-sharing.md#campaign-scripting), both titles share every mapped decision in 1,307, some decisions in 130 and no confirmed decision in 255. These figures include decisions also used in multiplayer.

Of 1,552 fully reviewed [MP ranges](jkx-implementation-sharing.md#multiplayer-simulation), both titles share every mapped decision in 1,200, some decisions in 81 and no confirmed decision in 271. These figures include decisions also used in single-player.

| Mapped variants per distinct range | Ranges | With pending reviews |
|---|---:|---:|
| Common | 708 | 8 |
| SP | 1702 | 10 |
| MP | 1561 | 9 |
| JK2 | 1 | 0 |
| JK3 | 166 | 3 |
| JK2SP | 100 | 1 |
| JK2MP | 26 | 0 |
| JK3SP | 554 | 3 |
| JK3MP | 863 | 4 |
| Other | 462 | 4 |


## Semantic blocks

3299 explicit mappings · 3178 whole function · 121 partial function · 604 common · 1227 specialized.

10,658 indexed symbols · 122,144 syntactic selections including function bodies. These are unreviewed working-reference and JKX candidates.

6082 unchanged | 5266 relocated | 254 modified | 1 extracted | 0 ambiguous | 0 missing | 0 unavailable

5406 invalidated review axes across 1145 responsibilities. Prior evidence stays in the register.

| Variant | Explicit | Owner candidate | Ambiguous | Unmapped | Excluded |
|---|---:|---:|---:|---:|---:|
| jk2mp | 561 | 0 | 0 | 19 | 803 |
| jk2sp | 819 | 0 | 0 | 32 | 532 |
| jk3mp | 1022 | 0 | 0 | 56 | 305 |
| jk3sp | 1034 | 0 | 0 | 39 | 310 |

Each row counts responsibilities once. An explicit range can cover only part of one decision. Candidates include owner-only suggestions. No candidate changes implementation or review scores.

### Unmapped review

The four columns partition the unmapped total above. Pending means at least one axis still needs review. Reviewed rows with any blocked outcome count once under blocked. Mixed missing and inactive rows count under missing. No unmapped row earns implementation credit.

| Variant | Reviewed missing | Reviewed blocked | Retail inactive | Pending |
|---|---:|---:|---:|---:|
| jk2mp | 2 | 5 | 12 | 0 |
| jk2sp | 4 | 3 | 25 | 0 |
| jk3mp | 16 | 13 | 27 | 0 |
| jk3sp | 3 | 4 | 32 | 0 |

291,484 dependent paths are listed in `.tmp/sourcemap/blocks.json`. The direct findings follow.

- jk3mp network.academy-owner · pending behavior, callTree via network.academy-owner.mp.foundations · runtime requalification required
- jk2sp vehicle.legacy · pending behavior, callTree via vehicle.legacy.sp.1 · runtime requalification required
- jk3sp vehicle.legacy · pending behavior, callTree via vehicle.legacy.sp.1 · runtime requalification required
- jk3sp mission.selection · pending behavior, callTree via mission.selection.sp.2 · runtime requalification required
- jk3sp mission.selection · pending behavior, callTree via mission.selection.sp.m13 · runtime requalification required
- jk2sp mission.model-frames · pending behavior, callTree via mission.model-frames.sp.1 · runtime requalification required
- jk3sp mission.model-frames · pending behavior, callTree via mission.model-frames.sp.1 · runtime requalification required
- jk2sp mission.model-frames · pending behavior, callTree via mission.model-frames.sp.m8 · runtime requalification required
- jk3sp mission.model-frames · pending behavior, callTree via mission.model-frames.sp.m8 · runtime requalification required
- jk2mp network.command-replay · pending behavior, callTree via network.command-replay.mp.foundations.jk2mp · runtime requalification required
- jk3mp network.command-replay · pending behavior, callTree via network.command-replay.mp.foundations.jk3mp · runtime requalification required
- jk2sp npc.advance · pending behavior, callTree via npc.advance.sp.1 · runtime requalification required
- jk3sp npc.advance · pending behavior, callTree via npc.advance.sp.1 · runtime requalification required
- jk3mp npc.advance · pending behavior, callTree via npc.advance.mp.x84 · runtime requalification required
- jk3mp jedi.hunt · pending behavior, callTree via jedi.hunt.mp.j2 · runtime requalification required
- jk3mp jedi.timers · pending behavior, callTree via jedi.timers.mp.j1t · runtime requalification required
- jk3mp jedi.distance · pending behavior, callTree via jedi.distance.mp.j2 · runtime requalification required
- jk3mp jedi.evade · pending behavior, callTree via jedi.evade.mp.j4 · runtime requalification required
- jk3mp jedi.attack · pending behavior, callTree via jedi.attack.mp.j5 · runtime requalification required
- jk3mp weapon.academy-mp-punch · pending behavior, callTree via weapon.academy-mp-punch.mp.1 · runtime requalification required
- jk2mp weapon.bryar · pending behavior, callTree via weapon.bryar.mp.1 · runtime requalification required
- jk3mp weapon.bryar · pending behavior, callTree via weapon.bryar.mp.2 · runtime requalification required
- jk2mp weapon.disruptor · pending behavior, callTree via weapon.disruptor.mp.1 · runtime requalification required
- jk3mp weapon.disruptor · pending behavior, callTree via weapon.disruptor.mp.1 · runtime requalification required
- jk2sp saber.lunge · pending behavior, callTree via saber.lunge.sp.1 · runtime requalification required
- jk3sp saber.lunge · pending behavior, callTree via saber.lunge.sp.2 · runtime requalification required
- jk2mp saber.lunge · pending behavior, callTree via saber.lunge.mp.1 · runtime requalification required
- jk3mp saber.lunge · pending behavior, callTree via saber.lunge.mp.1 · runtime requalification required
- jk2sp saber.flip · pending behavior, callTree via saber.flip.sp.2 · runtime requalification required
- jk3sp saber.flip · pending behavior, callTree via saber.flip.sp.2 · runtime requalification required
- jk2mp saber.flip · pending behavior, callTree via saber.flip.mp.1 · runtime requalification required
- jk3mp saber.flip · pending behavior, callTree via saber.flip.mp.1 · runtime requalification required
- jk2sp saber.flip · pending behavior, callTree via saber.flip.sp.s42 · runtime requalification required
- jk2sp saber.lock-entry · pending behavior, callTree via saber.lock-entry.sp.1 · runtime requalification required
- jk3sp saber.lock-entry · pending behavior, callTree via saber.lock-entry.sp.1 · runtime requalification required
- jk2mp saber.lock-entry · pending behavior, callTree via saber.lock-entry.mp.1 · runtime requalification required
- jk3mp saber.lock-entry · pending behavior, callTree via saber.lock-entry.mp.1 · runtime requalification required
- jk2mp presentation.match-board · pending behavior, callTree via presentation.match-board.mp.1 · runtime requalification required
- jk3mp presentation.match-board · pending behavior, callTree via presentation.match-board.mp.1 · runtime requalification required
- jk2mp presentation.match-board · pending behavior, callTree via presentation.match-board.mp.h19 · runtime requalification required
- jk3mp presentation.match-board · pending behavior, callTree via presentation.match-board.mp.h19 · runtime requalification required
- jk2sp world.effects · pending behavior, callTree via world.effects.sp.1 · runtime requalification required
- jk3sp world.effects · pending behavior, callTree via world.effects.sp.2 · runtime requalification required
- jk2mp world.effects · pending behavior, callTree via world.effects.mp.w8media · runtime requalification required
- jk3mp world.effects · pending behavior, callTree via world.effects.mp.w8media · runtime requalification required
- jk2mp force.team-heal · pending behavior, callTree via force.team-heal.mp.1 · runtime requalification required
- jk3mp force.team-heal · pending behavior, callTree via force.team-heal.mp.1 · runtime requalification required
- jk2mp force.team-energy · pending behavior, callTree via force.team-energy.mp.1 · runtime requalification required
- jk3mp force.team-energy · pending behavior, callTree via force.team-energy.mp.1 · runtime requalification required
- jk3sp force.seeing · pending behavior, callTree via force.seeing.sp.1 · runtime requalification required
- jk2sp npc.remove-order · pending behavior, callTree via npc.remove-order.sp.1 · runtime requalification required
- jk3sp npc.remove-order · pending behavior, callTree via npc.remove-order.sp.1 · runtime requalification required
- jk3mp npc.remove-order · pending behavior, callTree via npc.remove-order.mp.n9 · runtime requalification required
- jk2sp npc.pain · pending behavior, callTree via npc.pain.sp.n8 · runtime requalification required
- jk3sp npc.pain · pending behavior, callTree via npc.pain.sp.n8 · runtime requalification required
- jk2sp presentation.picture · pending behavior, callTree via presentation.picture.sp.2 · runtime requalification required
- jk3sp presentation.picture · pending behavior, callTree via presentation.picture.sp.2 · runtime requalification required
- jk2mp presentation.picture · pending behavior, callTree via presentation.picture.mp.2 · runtime requalification required
- jk3mp presentation.picture · pending behavior, callTree via presentation.picture.mp.2 · runtime requalification required
- jk2sp presentation.picture · pending behavior, callTree via presentation.picture.sp.h14 · runtime requalification required
- jk3sp presentation.picture · pending behavior, callTree via presentation.picture.sp.h14 · runtime requalification required
- jk2mp presentation.picture · pending behavior, callTree via presentation.picture.mp.h14 · runtime requalification required
- jk3mp presentation.picture · pending behavior, callTree via presentation.picture.mp.h14 · runtime requalification required
- jk3mp jedi.aggression · pending behavior, callTree via jedi.aggression.mp.j1 · runtime requalification required
- jk3mp jedi.erosion · pending behavior, callTree via jedi.erosion.mp.j1 · runtime requalification required
- jk3mp jedi.clear-path · pending behavior, callTree via jedi.clear-path.mp.j2 · runtime requalification required
- jk3mp jedi.style · pending behavior, callTree via jedi.style.mp.j5 · runtime requalification required
- jk3mp jedi.prediction · pending behavior, callTree via jedi.prediction.mp.j2 · runtime requalification required
- jk3mp jedi.busy · pending behavior, callTree via jedi.busy.mp.j4 · runtime requalification required
- jk3mp jedi.block-choice · pending behavior, callTree via jedi.block-choice.mp.j4 · runtime requalification required
- jk3mp jedi.idle · pending behavior, callTree via jedi.idle.mp.j5 · runtime requalification required
- jk3mp jedi.hilt-pursuit · pending behavior, callTree via jedi.hilt-pursuit.mp.j9 · runtime requalification required
- jk3mp jedi.patrol · pending behavior, callTree via jedi.patrol.mp.j2 · runtime requalification required
- jk3mp jedi.combat-order · pending behavior, callTree via jedi.combat-order.mp.j5 · runtime requalification required
- jk3mp saber.deflect · pending behavior, callTree via saber.deflect.mp.1 · runtime requalification required
- jk2sp saber.parry · pending behavior, callTree via saber.parry.sp.1 · runtime requalification required
- jk3sp saber.parry · pending behavior, callTree via saber.parry.sp.1 · runtime requalification required
- jk2mp saber.parry · pending behavior, callTree via saber.parry.mp.1 · runtime requalification required
- jk3mp saber.parry · pending behavior, callTree via saber.parry.mp.1 · runtime requalification required
- jk2mp saber.mp-ground-distance · pending behavior, callTree via saber.mp-ground-distance.mp.1 · runtime requalification required
- jk3mp saber.mp-ground-distance · pending behavior, callTree via saber.mp-ground-distance.mp.1 · runtime requalification required
- jk2sp saber.strong-leap · pending behavior, callTree via saber.strong-leap.sp.1 · runtime requalification required
- jk3sp saber.strong-leap · pending behavior, callTree via saber.strong-leap.sp.1 · runtime requalification required
- jk2mp saber.strong-leap · pending behavior, callTree via saber.strong-leap.mp.1 · runtime requalification required
- jk3mp saber.strong-leap · pending behavior, callTree via saber.strong-leap.mp.1 · runtime requalification required
- jk2sp saber.strong-leap · pending behavior, callTree via saber.strong-leap.sp.s42 · runtime requalification required
- jk2mp force.eligibility · pending behavior, callTree via force.eligibility.mp.2 · runtime requalification required
- jk3mp force.eligibility · pending behavior, callTree via force.eligibility.mp.2 · runtime requalification required
- jk2mp force.lifecycle · pending behavior, callTree via force.lifecycle.mp.1 · runtime requalification required
- jk3mp force.lifecycle · pending behavior, callTree via force.lifecycle.mp.1 · runtime requalification required
- jk2sp force.cast-glow · pending behavior, callTree via force.cast-glow.sp.1 · runtime requalification required
- jk3sp force.cast-glow · pending behavior, callTree via force.cast-glow.sp.1 · runtime requalification required
- jk2mp force.cast-glow · pending behavior, callTree via force.cast-glow.mp.1 · runtime requalification required
- jk3mp force.cast-glow · pending behavior, callTree via force.cast-glow.mp.1 · runtime requalification required
- jk2sp npc.navigation-fire · pending behavior, callTree via npc.navigation-fire.sp.n5 · runtime requalification required
- jk3sp npc.navigation-fire · pending behavior, callTree via npc.navigation-fire.sp.n5 · runtime requalification required
- jk2mp network.snapshot · pending behavior, callTree via network.snapshot.mp.1 · runtime requalification required
- jk3mp network.snapshot · pending behavior, callTree via network.snapshot.mp.1 · runtime requalification required
- jk3mp network.snapshot · pending behavior, callTree via network.snapshot.mp.foundations · runtime requalification required
- jk2mp force.dispatch · pending behavior, callTree via force.dispatch.mp.1 · runtime requalification required
- jk3mp force.dispatch · pending behavior, callTree via force.dispatch.mp.1 · runtime requalification required
- jk2mp modes.holocron · pending behavior, callTree via modes.holocron.mp.d6 · runtime requalification required
- jk3mp modes.holocron · pending behavior, callTree via modes.holocron.mp.d6 · runtime requalification required
- jk2mp combat.momentum · pending behavior, callTree via combat.momentum.mp.review1 · runtime requalification required
- jk3mp combat.momentum · pending behavior, callTree via combat.momentum.mp.review1 · runtime requalification required
- jk2sp jedi.deflect-cue · pending behavior, callTree via jedi.deflect-cue.sp.1 · runtime requalification required
- jk3sp jedi.deflect-cue · pending behavior, callTree via jedi.deflect-cue.sp.1 · runtime requalification required
- jk3mp npc.voice · pending behavior, callTree via npc.voice.mp.n9 · runtime requalification required
- jk2sp weapon.missile-impact · pending behavior, callTree via weapon.missile-impact.sp.1 · runtime requalification required
- jk3sp weapon.missile-impact · pending behavior, callTree via weapon.missile-impact.sp.1 · runtime requalification required
- jk2mp weapon.missile-impact · pending behavior, callTree via weapon.missile-impact.mp.1 · runtime requalification required
- jk3mp weapon.missile-impact · pending behavior, callTree via weapon.missile-impact.mp.1 · runtime requalification required
- jk3mp presentation.npc-death-effects · pending behavior, callTree via presentation.npc-death-effects.mp.h11 · runtime requalification required
- jk2mp presentation.proportional-text · pending behavior, callTree via presentation.proportional-text.mp.review1 · runtime requalification required
- jk3mp presentation.proportional-text · pending behavior, callTree via presentation.proportional-text.mp.review1 · runtime requalification required
- jk3sp presentation.proportional-text · pending behavior, callTree via presentation.proportional-text.sp.review2 · runtime requalification required
- jk2sp presentation.proportional-text · pending behavior, callTree via presentation.proportional-text.sp.h14 · runtime requalification required
- jk3sp presentation.proportional-text · pending behavior, callTree via presentation.proportional-text.sp.h14 · runtime requalification required
- jk2mp presentation.proportional-text · pending behavior, callTree via presentation.proportional-text.mp.h14 · runtime requalification required
- jk3mp presentation.proportional-text · pending behavior, callTree via presentation.proportional-text.mp.h14 · runtime requalification required
- jk2mp presentation.state-transition · pending behavior, callTree via presentation.state-transition.mp.h0 · runtime requalification required
- jk3mp presentation.state-transition · pending behavior, callTree via presentation.state-transition.mp.h0 · runtime requalification required
- jk2sp npc.enemy-assignment · pending behavior, callTree via npc.enemy-assignment.sp.n1 · runtime requalification required
- jk3sp npc.enemy-assignment · pending behavior, callTree via npc.enemy-assignment.sp.n1 · runtime requalification required
- jk3mp npc.enemy-assignment · pending behavior, callTree via npc.enemy-assignment.mp.n1 · runtime requalification required
- jk3mp npc.mp-flight-stop · pending behavior, callTree via npc.mp-flight-stop.mp.n18b · runtime requalification required
- jk2sp npc.officer-loss · pending behavior, callTree via npc.officer-loss.sp.n10 · runtime requalification required
- jk2mp systems.server-cvar-change · pending behavior, callTree via systems.server-cvar-change.mp.g0 · runtime requalification required
- jk3mp systems.server-cvar-change · pending behavior, callTree via systems.server-cvar-change.mp.g0 · runtime requalification required
- jk2sp systems.trajectory-sampling · pending behavior, callTree via systems.trajectory-sampling.sp.foundations · runtime requalification required
- jk3sp systems.trajectory-sampling · pending behavior, callTree via systems.trajectory-sampling.sp.foundations · runtime requalification required
- jk2mp systems.trajectory-sampling · pending behavior, callTree via systems.trajectory-sampling.mp.foundations · runtime requalification required
- jk3mp systems.trajectory-sampling · pending behavior, callTree via systems.trajectory-sampling.mp.foundations · runtime requalification required
- jk2sp weapon.ricochet-fx · pending behavior, callTree via weapon.ricochet-fx.sp.review1 · runtime requalification required
- jk3sp weapon.ricochet-fx · pending behavior, callTree via weapon.ricochet-fx.sp.review1 · runtime requalification required
- jk2mp weapon.ricochet-fx · pending behavior, callTree via weapon.ricochet-fx.mp.review2 · runtime requalification required
- jk3mp weapon.ricochet-fx · pending behavior, callTree via weapon.ricochet-fx.mp.review2 · runtime requalification required
- jk2sp combat.accuracy · pending behavior, callTree via combat.accuracy.sp.review1 · runtime requalification required
- jk3sp combat.accuracy · pending behavior, callTree via combat.accuracy.sp.review1 · runtime requalification required
- jk2mp combat.accuracy · pending behavior, callTree via combat.accuracy.mp.review2 · runtime requalification required
- jk3mp combat.accuracy · pending behavior, callTree via combat.accuracy.mp.review2 · runtime requalification required
- jk2sp combat.death-drops · pending behavior, callTree via combat.death-drops.sp.review1 · runtime requalification required
- jk3sp combat.death-drops · pending behavior, callTree via combat.death-drops.sp.review1 · runtime requalification required
- jk2mp combat.death-drops · pending behavior, callTree via combat.death-drops.mp.review2 · runtime requalification required
- jk3mp combat.death-drops · pending behavior, callTree via combat.death-drops.mp.review2 · runtime requalification required
- jk2sp combat.death-pose · pending behavior, callTree via combat.death-pose.sp.review1 · runtime requalification required
- jk3sp combat.death-pose · pending behavior, callTree via combat.death-pose.sp.review1 · runtime requalification required
- jk2mp combat.death-pose · pending behavior, callTree via combat.death-pose.mp.1 · runtime requalification required
- jk3mp combat.death-pose · pending behavior, callTree via combat.death-pose.mp.1 · runtime requalification required
- jk3mp combat.siege-heavy-melee · pending behavior, callTree via combat.siege-heavy-melee.mp.1 · runtime requalification required
- jk2mp world.item-launch · pending behavior, callTree via world.item-launch.mp.review2 · runtime requalification required
- jk3mp world.item-launch · pending behavior, callTree via world.item-launch.mp.review2 · runtime requalification required
- jk2sp world.use-trace · pending behavior, callTree via world.use-trace.sp.review1 · runtime requalification required
- jk3sp world.use-trace · pending behavior, callTree via world.use-trace.sp.review1 · runtime requalification required
- jk3mp world.use-trace · pending behavior, callTree via world.use-trace.mp.2 · runtime requalification required
- jk2mp world.weapon-toss · pending behavior, callTree via world.weapon-toss.mp.review1 · runtime requalification required
- jk3mp world.weapon-toss · pending behavior, callTree via world.weapon-toss.mp.review1 · runtime requalification required
- jk3sp npc.boba-flame · pending behavior, callTree via npc.boba-flame.sp.inline · runtime requalification required
- jk3sp npc.boba-survival · pending behavior, callTree via npc.boba-survival.sp.inline · runtime requalification required
- jk3sp npc.jet-jump · pending behavior, callTree via npc.jet-jump.sp.inline · runtime requalification required
- jk3sp npc.jet-jump · pending behavior, callTree via npc.jet-jump.sp.n16sp · runtime requalification required
- jk3sp npc.saboteur-cloak · pending behavior, callTree via npc.saboteur-cloak.sp.n10 · runtime requalification required
- jk2mp force.team-power-scaling · pending behavior, callTree via force.team-power-scaling.mp.review1 · runtime requalification required
- jk3mp force.team-power-scaling · pending behavior, callTree via force.team-power-scaling.mp.review1 · runtime requalification required
- jk2sp saber.hilt-swat · pending behavior, callTree via saber.hilt-swat.sp.review1 · runtime requalification required
- jk3sp saber.hilt-swat · pending behavior, callTree via saber.hilt-swat.sp.review1 · runtime requalification required
- jk2mp weapon.pull-disarm · pending behavior, callTree via weapon.pull-disarm.mp.review1 · runtime requalification required
- jk3mp weapon.pull-disarm · pending behavior, callTree via weapon.pull-disarm.mp.review1 · runtime requalification required
- jk2sp mission.named-kill · pending behavior, callTree via mission.named-kill.sp.review1 · runtime requalification required
- jk3sp mission.named-kill · pending behavior, callTree via mission.named-kill.sp.review1 · runtime requalification required
- jk2sp mission.named-kill · pending behavior, callTree via mission.named-kill.sp.m6 · runtime requalification required
- jk3sp mission.named-kill · pending behavior, callTree via mission.named-kill.sp.m6 · runtime requalification required
- jk3mp mission.named-kill · pending behavior, callTree via mission.named-kill.mp.m6 · runtime requalification required
- jk2sp presentation.shield-impact · pending behavior, callTree via presentation.shield-impact.sp.review1 · runtime requalification required
- jk3sp presentation.shield-impact · pending behavior, callTree via presentation.shield-impact.sp.review1 · runtime requalification required
- jk3sp jedi.destroyer · pending behavior, callTree via jedi.destroyer.sp.inline · runtime requalification required
- jk3mp jedi.power-arbitration · pending behavior, callTree via jedi.power-arbitration.mp.j6 · runtime requalification required
- jk3mp systems.timer-cleanup · pending behavior, callTree via systems.timer-cleanup.mp.foundations · runtime requalification required
- jk3mp systems.timer-expiry · pending behavior, callTree via systems.timer-expiry.mp.foundations · runtime requalification required
- jk2mp world.holocron · pending behavior, callTree via world.holocron.mp.x3 · runtime requalification required
- jk3mp world.holocron · pending behavior, callTree via world.holocron.mp.x3 · runtime requalification required
- jk2sp world.level-defaults · pending behavior, callTree, structure via world.level-defaults.sp.worldscript · runtime requalification required
- jk3sp world.level-defaults · pending behavior, callTree, structure via world.level-defaults.sp.worldscript · runtime requalification required
- jk3sp world.tie-bomb · pending behavior, callTree via world.tie-bomb.sp.w8 · runtime requalification required
- jk2sp mission.actor-relocation · pending behavior, callTree via mission.actor-relocation.sp.m4 · runtime requalification required
- jk3sp mission.actor-relocation · pending behavior, callTree via mission.actor-relocation.sp.m4 · runtime requalification required
- jk3mp mission.actor-relocation · pending behavior, callTree via mission.actor-relocation.mp.m4 · runtime requalification required
- jk2sp mission.allegiance · pending behavior, callTree via mission.allegiance.sp.m4 · runtime requalification required
- jk3sp mission.allegiance · pending behavior, callTree via mission.allegiance.sp.m4 · runtime requalification required
- jk2sp mission.cleanup-damage · pending behavior, callTree via mission.cleanup-damage.sp.m6 · runtime requalification required
- jk3sp mission.cleanup-damage · pending behavior, callTree via mission.cleanup-damage.sp.m6 · runtime requalification required
- jk2sp mission.enemy-orders · pending behavior, callTree via mission.enemy-orders.sp.m6 · runtime requalification required
- jk3sp mission.enemy-orders · pending behavior, callTree via mission.enemy-orders.sp.m6 · runtime requalification required
- jk2sp mission.model-playback · pending behavior, callTree via mission.model-playback.sp.w8clock1 · runtime requalification required
- jk3sp mission.model-playback · pending behavior, callTree via mission.model-playback.sp.w8clock1 · runtime requalification required
- jk2sp mission.movement-orders · pending behavior, callTree via mission.movement-orders.sp.m5 · runtime requalification required
- jk3sp mission.movement-orders · pending behavior, callTree via mission.movement-orders.sp.m5 · runtime requalification required
- jk2mp combat.reattach · pending behavior, callTree via combat.reattach.mp.1 · runtime requalification required
- jk3mp combat.reattach · pending behavior, callTree via combat.reattach.mp.1 · runtime requalification required
- jk2sp player.animation-timescale · pending behavior, callTree via player.animation-timescale.sp.owner1 · runtime requalification required
- jk3sp player.animation-timescale · pending behavior, callTree via player.animation-timescale.sp.owner1 · runtime requalification required
- jk3sp vehicle.ejection · pending behavior, callTree via vehicle.ejection.sp.owner1 · runtime requalification required
- jk3mp vehicle.ejection · pending behavior, callTree via vehicle.ejection.mp.v1 · runtime requalification required
- jk2mp modes.master-saber · pending behavior, callTree via modes.master-saber.mp.d6 · runtime requalification required
- jk3mp modes.master-saber · pending behavior, callTree via modes.master-saber.mp.d6 · runtime requalification required
- jk2mp modes.voice-command · pending behavior, callTree via modes.voice-command.mp.d3 · runtime requalification required
- jk3mp modes.voice-command · pending behavior, callTree via modes.voice-command.mp.d3 · runtime requalification required
- jk2mp force.mp-validation · pending behavior, callTree via force.mp-validation.mp.owner1 · runtime requalification required
- jk3mp force.mp-validation · pending behavior, callTree via force.mp-validation.mp.owner1 · runtime requalification required
- jk2mp force.team-recipients · pending behavior, callTree via force.team-recipients.mp.1 · runtime requalification required
- jk3mp force.team-recipients · pending behavior, callTree via force.team-recipients.mp.1 · runtime requalification required
- jk3sp saber.grapple · pending behavior, callTree, structure via saber.grapple.sp.s43 · runtime requalification required
- jk3sp saber.menu-preview · pending behavior, callTree via saber.menu-preview.sp.s9 · runtime requalification required
- jk3mp saber.menu-preview · pending behavior, callTree via saber.menu-preview.mp.s9 · runtime requalification required
- jk3sp saber.paired-jump · pending behavior, callTree via saber.paired-jump.sp.owner1 · runtime requalification required
- jk3sp saber.special-cost · pending behavior, callTree via saber.special-cost.sp.owner1 · runtime requalification required
- jk3sp saber.special-cost · pending behavior, callTree via saber.special-cost.sp.s43 · runtime requalification required
- jk3sp saber.trail-state · pending behavior, callTree via saber.trail-state.sp.owner1 · runtime requalification required
- jk3mp saber.trail-state · pending behavior, callTree via saber.trail-state.mp.owner2 · runtime requalification required
- jk2sp saber.trail-state · pending behavior, callTree via saber.trail-state.sp.owner2 · runtime requalification required
- jk2mp saber.trail-state · pending behavior, callTree via saber.trail-state.mp.owner1 · runtime requalification required
- jk3mp weapon.mp-concussion · pending behavior, callTree via weapon.mp-concussion.mp.1 · runtime requalification required
- jk3mp weapon.mp-concussion · pending behavior, callTree via weapon.mp-concussion.mp.2 · runtime requalification required
- jk2sp weapon.pickup-respawn · pending behavior, callTree via weapon.pickup-respawn.sp.owner1 · runtime requalification required
- jk3sp weapon.pickup-respawn · pending behavior, callTree via weapon.pickup-respawn.sp.owner1 · runtime requalification required
- jk2sp npc.anger-alert · pending behavior, callTree via npc.anger-alert.sp.n1 · runtime requalification required
- jk3sp npc.anger-alert · pending behavior, callTree via npc.anger-alert.sp.n1 · runtime requalification required
- jk3mp npc.anger-alert · pending behavior, callTree via npc.anger-alert.mp.n1 · runtime requalification required
- jk2sp npc.animation-events · pending behavior, callTree, structure via npc.animation-events.sp.owner2 · runtime requalification required
- jk3sp npc.boba-pain · pending behavior, callTree via npc.boba-pain.sp.n16sp · runtime requalification required
- jk3sp npc.boba-weapon · pending behavior, callTree via npc.boba-weapon.sp.candidate · runtime requalification required
- jk3sp npc.boba-weapon · pending behavior, callTree via npc.boba-weapon.sp.n16sp · runtime requalification required
- jk3mp npc.boba-weapon · pending behavior, callTree via npc.boba-weapon.mp.n16b · runtime requalification required
- jk3sp npc.civilian-default · pending behavior, callTree via npc.civilian-default.sp.n17b · runtime requalification required
- jk2sp npc.enemy-search · pending behavior, callTree via npc.enemy-search.sp.n4 · runtime requalification required
- jk3sp npc.enemy-search · pending behavior, callTree via npc.enemy-search.sp.n4 · runtime requalification required
- jk3mp npc.navigation-jump · pending behavior, callTree via npc.navigation-jump.mp.n3return · runtime requalification required
- jk3mp npc.server-saber-toggle · pending behavior, callTree via npc.server-saber-toggle.mp.n18b · runtime requalification required
- jk2sp npc.trooper-pain · pending behavior, callTree via npc.trooper-pain.sp.owner1 · runtime requalification required
- jk3sp npc.trooper-pain · pending behavior, callTree via npc.trooper-pain.sp.owner1 · runtime requalification required
- jk3sp npc.turret-enemy · pending behavior, callTree via npc.turret-enemy.sp.n17b · runtime requalification required
- jk3sp npc.tusken-reaction · pending behavior, callTree via npc.tusken-reaction.sp.n11b · runtime requalification required
- jk2sp npc.use-response · pending behavior, callTree via npc.use-response.sp.owner1 · runtime requalification required
- jk3sp npc.use-response · pending behavior, callTree via npc.use-response.sp.owner1 · runtime requalification required
- jk2sp npc.use-response · pending behavior, callTree via npc.use-response.sp.n9 · runtime requalification required
- jk3sp npc.use-response · pending behavior, callTree via npc.use-response.sp.n9 · runtime requalification required
- jk3mp npc.use-response · pending behavior, callTree via npc.use-response.mp.n9 · runtime requalification required
- jk2sp npc.visibility · pending behavior, callTree via npc.visibility.sp.owner1 · runtime requalification required
- jk3sp npc.visibility · pending behavior, callTree via npc.visibility.sp.owner1 · runtime requalification required
- jk2sp npc.visibility · pending behavior, callTree via npc.visibility.sp.n1 · runtime requalification required
- jk3sp npc.visibility · pending behavior, callTree via npc.visibility.sp.n1 · runtime requalification required
- jk2sp presentation.actor-shadow · pending behavior, callTree via presentation.actor-shadow.sp.h4 · runtime requalification required
- jk3sp presentation.actor-shadow · pending behavior, callTree via presentation.actor-shadow.sp.h4 · runtime requalification required
- jk2mp presentation.actor-shadow · pending behavior, callTree via presentation.actor-shadow.mp.h4 · runtime requalification required
- jk3mp presentation.actor-shadow · pending behavior, callTree via presentation.actor-shadow.mp.h4 · runtime requalification required
- jk2sp presentation.actor-shock · pending behavior, callTree via presentation.actor-shock.sp.owner1 · runtime requalification required
- jk3sp presentation.actor-shock · pending behavior, callTree via presentation.actor-shock.sp.owner1 · runtime requalification required
- jk2sp presentation.actor-shock · pending behavior, callTree via presentation.actor-shock.sp.h12 · runtime requalification required
- jk3sp presentation.actor-shock · pending behavior, callTree via presentation.actor-shock.sp.h12 · runtime requalification required
- jk2mp presentation.actor-shock · pending behavior, callTree via presentation.actor-shock.mp.h12 · runtime requalification required
- jk3mp presentation.actor-shock · pending behavior, callTree via presentation.actor-shock.mp.h12 · runtime requalification required
- jk2sp presentation.actor-splash · pending behavior, callTree via presentation.actor-splash.sp.h4 · runtime requalification required
- jk3sp presentation.actor-splash · pending behavior, callTree via presentation.actor-splash.sp.h4 · runtime requalification required
- jk2mp presentation.actor-splash · pending behavior, callTree via presentation.actor-splash.mp.h4 · runtime requalification required
- jk3mp presentation.actor-splash · pending behavior, callTree via presentation.actor-splash.mp.h4 · runtime requalification required
- jk2sp presentation.animated-prop · pending behavior, callTree via presentation.animated-prop.sp.h3 · runtime requalification required
- jk3sp presentation.animated-prop · pending behavior, callTree via presentation.animated-prop.sp.h3 · runtime requalification required
- jk2mp presentation.auto-switch · pending behavior, callTree via presentation.auto-switch.mp.native · runtime requalification required
- jk3mp presentation.auto-switch · pending behavior, callTree via presentation.auto-switch.mp.native · runtime requalification required
- jk2mp presentation.bot-list · pending behavior, callTree via presentation.bot-list.mp.h24 · runtime requalification required
- jk3mp presentation.bot-list · pending behavior, callTree via presentation.bot-list.mp.h24 · runtime requalification required
- jk3sp presentation.concussion-beam · pending behavior, callTree via presentation.concussion-beam.sp.owner1 · runtime requalification required
- jk2mp presentation.direct-chat · pending behavior, callTree via presentation.direct-chat.mp.h20 · runtime requalification required
- jk3mp presentation.direct-chat · pending behavior, callTree via presentation.direct-chat.mp.h20 · runtime requalification required
- jk2mp presentation.disintegration · pending behavior, callTree via presentation.disintegration.mp.h11 · runtime requalification required
- jk3mp presentation.disintegration · pending behavior, callTree via presentation.disintegration.mp.h11 · runtime requalification required
- jk2mp presentation.display-input · pending behavior, callTree via presentation.display-input.mp.h22 · runtime requalification required
- jk3mp presentation.display-input · pending behavior, callTree via presentation.display-input.mp.h22 · runtime requalification required
- jk2sp presentation.disruptor-beam · pending behavior, callTree via presentation.disruptor-beam.sp.owner1 · runtime requalification required
- jk3sp presentation.disruptor-beam · pending behavior, callTree via presentation.disruptor-beam.sp.owner1 · runtime requalification required
- jk2mp presentation.disruptor-beam · pending behavior, callTree via presentation.disruptor-beam.mp.owner2 · runtime requalification required
- jk3mp presentation.disruptor-beam · pending behavior, callTree via presentation.disruptor-beam.mp.owner2 · runtime requalification required
- jk2sp presentation.effect-bezier · pending behavior, callTree via presentation.effect-bezier.sp.h9 · runtime requalification required
- jk3sp presentation.effect-bezier · pending behavior, callTree via presentation.effect-bezier.sp.h9 · runtime requalification required
- jk2mp presentation.effect-bezier · pending behavior, callTree via presentation.effect-bezier.mp.h9 · runtime requalification required
- jk3mp presentation.effect-bezier · pending behavior, callTree via presentation.effect-bezier.mp.h9 · runtime requalification required
- jk2sp presentation.effect-trail · pending behavior, callTree via presentation.effect-trail.sp.owner1 · runtime requalification required
- jk3sp presentation.effect-trail · pending behavior, callTree via presentation.effect-trail.sp.owner1 · runtime requalification required
- jk2mp presentation.effect-trail · pending behavior, callTree via presentation.effect-trail.mp.owner1 · runtime requalification required
- jk3mp presentation.effect-trail · pending behavior, callTree via presentation.effect-trail.mp.owner1 · runtime requalification required
- jk2sp presentation.general-model · pending behavior, callTree via presentation.general-model.sp.owner1 · runtime requalification required
- jk3sp presentation.general-model · pending behavior, callTree via presentation.general-model.sp.owner1 · runtime requalification required
- jk2mp presentation.general-model · pending behavior, callTree via presentation.general-model.mp.owner2 · runtime requalification required
- jk3mp presentation.general-model · pending behavior, callTree via presentation.general-model.mp.owner2 · runtime requalification required
- jk2sp presentation.general-model · pending behavior, callTree via presentation.general-model.sp.h3 · runtime requalification required
- jk3sp presentation.general-model · pending behavior, callTree via presentation.general-model.sp.h3 · runtime requalification required
- jk2mp presentation.general-model · pending behavior, callTree via presentation.general-model.mp.h3 · runtime requalification required
- jk3mp presentation.general-model · pending behavior, callTree via presentation.general-model.mp.h3 · runtime requalification required
- jk3sp presentation.hilt-choice · pending behavior, callTree via presentation.hilt-choice.sp.h24 · runtime requalification required
- jk3mp presentation.hilt-choice · pending behavior, callTree via presentation.hilt-choice.mp.h24 · runtime requalification required
- jk3sp presentation.menu-actions · pending behavior, callTree via presentation.menu-actions.sp.owner2 · runtime requalification required
- jk2mp presentation.menu-actions · pending behavior, callTree via presentation.menu-actions.mp.h22 · runtime requalification required
- jk3mp presentation.menu-actions · pending behavior, callTree via presentation.menu-actions.mp.h22 · runtime requalification required
- jk2mp presentation.menu-conditions · pending behavior, callTree via presentation.menu-conditions.mp.h22 · runtime requalification required
- jk3mp presentation.menu-conditions · pending behavior, callTree via presentation.menu-conditions.mp.h22 · runtime requalification required
- jk2sp presentation.menu-focus · pending behavior, callTree via presentation.menu-focus.sp.h22 · runtime requalification required
- jk3sp presentation.menu-focus · pending behavior, callTree via presentation.menu-focus.sp.h22 · runtime requalification required
- jk2mp presentation.menu-focus · pending behavior, callTree via presentation.menu-focus.mp.h22 · runtime requalification required
- jk3mp presentation.menu-focus · pending behavior, callTree via presentation.menu-focus.mp.h22 · runtime requalification required
- jk3sp presentation.menu-layout · pending behavior, callTree via presentation.menu-layout.sp.x6 · runtime requalification required
- jk2sp presentation.menu-lifecycle · pending behavior, callTree via presentation.menu-lifecycle.sp.h22 · runtime requalification required
- jk3sp presentation.menu-lifecycle · pending behavior, callTree via presentation.menu-lifecycle.sp.h22 · runtime requalification required
- jk3sp presentation.menu-list · pending behavior, callTree via presentation.menu-list.sp.owner2 · runtime requalification required
- jk3mp presentation.menu-list · pending behavior, callTree via presentation.menu-list.mp.h23 · runtime requalification required
- jk3sp presentation.menu-option · pending behavior, callTree via presentation.menu-option.sp.h23 · runtime requalification required
- jk2mp presentation.menu-override · pending behavior, callTree via presentation.menu-override.mp.x6 · runtime requalification required
- jk3mp presentation.menu-override · pending behavior, callTree via presentation.menu-override.mp.x6 · runtime requalification required
- jk3sp presentation.menu-override · pending behavior, callTree via presentation.menu-override.sp.x6 · runtime requalification required
- jk3sp presentation.menu-paint · pending behavior, callTree via presentation.menu-paint.sp.x6 · runtime requalification required
- jk3mp presentation.menu-preview · pending behavior, callTree via presentation.menu-preview.mp.h23 · runtime requalification required
- jk2sp presentation.menu-script-state · pending behavior, callTree via presentation.menu-script-state.sp.native · runtime requalification required
- jk3sp presentation.menu-script-state · pending behavior, callTree via presentation.menu-script-state.sp.native · runtime requalification required
- jk3sp presentation.menu-sound · pending behavior, callTree via presentation.menu-sound.sp.owner1 · runtime requalification required
- jk2mp presentation.menu-sound · pending behavior, callTree via presentation.menu-sound.mp.h22 · runtime requalification required
- jk3mp presentation.menu-sound · pending behavior, callTree via presentation.menu-sound.mp.h22 · runtime requalification required
- jk3mp presentation.menu-text · pending behavior, callTree via presentation.menu-text.mp.h23 · runtime requalification required
- jk2sp presentation.mover-model · pending behavior, callTree via presentation.mover-model.sp.owner1 · runtime requalification required
- jk3sp presentation.mover-model · pending behavior, callTree via presentation.mover-model.sp.owner1 · runtime requalification required
- jk2mp presentation.mover-model · pending behavior, callTree via presentation.mover-model.mp.owner2 · runtime requalification required
- jk3mp presentation.mover-model · pending behavior, callTree via presentation.mover-model.mp.owner2 · runtime requalification required
- jk2sp presentation.mover-model · pending behavior, callTree via presentation.mover-model.sp.h3 · runtime requalification required
- jk3sp presentation.mover-model · pending behavior, callTree via presentation.mover-model.sp.h3 · runtime requalification required
- jk2mp presentation.mover-model · pending behavior, callTree via presentation.mover-model.mp.h3 · runtime requalification required
- jk3mp presentation.mover-model · pending behavior, callTree via presentation.mover-model.mp.h3 · runtime requalification required
- jk2mp presentation.network-model-reset · pending behavior, callTree via presentation.network-model-reset.mp.h1 · runtime requalification required
- jk3mp presentation.network-model-reset · pending behavior, callTree via presentation.network-model-reset.mp.h1 · runtime requalification required
- jk3mp presentation.npc-client-lifetime · pending behavior, callTree via presentation.npc-client-lifetime.mp.h1 · runtime requalification required
- jk2mp presentation.player-events · pending behavior, callTree via presentation.player-events.mp.h4 · runtime requalification required
- jk3mp presentation.player-events · pending behavior, callTree via presentation.player-events.mp.h4 · runtime requalification required
- jk2sp presentation.powerup-body · pending behavior, callTree via presentation.powerup-body.sp.owner1 · runtime requalification required
- jk3sp presentation.powerup-body · pending behavior, callTree via presentation.powerup-body.sp.owner1 · runtime requalification required
- jk2sp presentation.scene-dispatch · pending behavior, callTree via presentation.scene-dispatch.sp.owner1 · runtime requalification required
- jk3sp presentation.scene-dispatch · pending behavior, callTree via presentation.scene-dispatch.sp.owner1 · runtime requalification required
- jk2mp presentation.scene-dispatch · pending behavior, callTree via presentation.scene-dispatch.mp.owner2 · runtime requalification required
- jk3mp presentation.scene-dispatch · pending behavior, callTree via presentation.scene-dispatch.mp.owner2 · runtime requalification required
- jk2sp presentation.scene-dispatch · pending behavior, callTree via presentation.scene-dispatch.sp.h2 · runtime requalification required
- jk3sp presentation.scene-dispatch · pending behavior, callTree via presentation.scene-dispatch.sp.h2 · runtime requalification required
- jk2mp presentation.scene-dispatch · pending behavior, callTree via presentation.scene-dispatch.mp.h2 · runtime requalification required
- jk3mp presentation.scene-dispatch · pending behavior, callTree via presentation.scene-dispatch.mp.h2 · runtime requalification required
- jk2sp presentation.screenshot-format · pending behavior, callTree via presentation.screenshot-format.sp.native · runtime requalification required
- jk3sp presentation.screenshot-format · pending behavior, callTree via presentation.screenshot-format.sp.native · runtime requalification required
- jk3mp presentation.screenshot-format · pending behavior, callTree via presentation.screenshot-format.mp.native · runtime requalification required
- jk3mp presentation.siege-class · pending behavior, callTree via presentation.siege-class.mp.h21 · runtime requalification required
- jk3mp presentation.surface-debris · pending behavior, callTree via presentation.surface-debris.mp.x1 · runtime requalification required
- jk3sp presentation.vehicle-fx · pending behavior, callTree via presentation.vehicle-fx.sp.h13 · runtime requalification required
- jk3mp presentation.vehicle-fx · pending behavior, callTree via presentation.vehicle-fx.mp.h13 · runtime requalification required

## Source reconciliation

Schema 5 tracks three independent reviews per variant. Counts below are pending records, including exclusions. Existing implementation scores and historical gameplay observations remain separate. A pending review neither grants nor removes credit.

| Variant | Structure | Call tree | Behavior | Any pending | Of which excluded |
|---|---:|---:|---:|---:|---:|
| JK2SP | 447 | 1071 | 1062 | 1076 | 395 |
| JK2MP | 633 | 1002 | 998 | 1002 | 600 |
| JK3SP | 272 | 1081 | 1074 | 1084 | 220 |
| JK3MP | 258 | 1030 | 1028 | 1030 | 229 |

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
- For each JKX endpoint, start with `sharing` set to `pending`. Trace actual callers and runtime gates, then run `--review-sharing BLOCK_ID --target 1 --variants jk2sp jk3sp --notes "dispatch and consumer" --evidence report.md#heading` with the exact participating variants. Target numbers start at one. Split divergent decisions before review. A behavior change still propagates through callers. Sharing is reviewed separately per target. Recheck unresolved identities, structural edits, guards, title or mode dispatch and changed dependency edges, including directly affected destinations. A behavior-only fingerprint or transitive caller impact alone preserves sharing. Trace indirect gates manually and update their participating variants when reachability changes. Prior reviews remain in block history.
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
