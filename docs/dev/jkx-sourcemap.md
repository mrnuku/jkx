# JKX gameplay sourcemap

Review baseline `b8d3fe851`. JK2SP `260c59c2` · JK2MP `85f5846` · JK3SP `260c59c2` · JK3MP `260c59c2`

[60% review criteria](roadmap/jkx.md#phase-3--60-architecture-review) · [Refresh and local reports](#reproduction) · [Campaign evidence](jkx-sp-sourcemap.md) · [Multiplayer evidence](jkx-mp-sourcemap.md)

## Milestone

Pending means the responsibility register is incomplete. Only approved scope unlocks milestone percentages. Each variant must reach 60% independently and pass the roadmap's gameplay and system gates.

| Variant | Cited | Cross-linked¹ | Reviewed / eligible | Assigned | Unassigned | Implementation | Verified / implemented | Verified / scope | Change | 60% score |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| JK2SP | 1,607 | 496 | 592 / 3,504 | 691 | 2,813 | Pending | Pending | Pending | — | Pending |
| JK2MP | 838 | 264 | 436 / 3,382 | 460 | 2,922 | Pending | Pending | Pending | — | Pending |
| JK3SP | 1,602 | — | 666 / 4,675 | 792 | 3,883 | Pending | Pending | Pending | — | Pending |
| JK3MP | 1,557 | — | 688 / 6,006 | 789 | 5,217 | Pending | Pending | Pending | — | Pending |

¹ Cross-linked counts distinct Outcast definitions listed with JKX functions in numbered SP rows or MP decision, partial and native mappings. This includes adjacent responsibilities and partial ports. Each definition counts once even when several reports cite it. Academy lacks this structured pairing import. Cited includes name candidates. Assigned counts distinct source definitions attached to registered responsibilities, including unresolved candidates. Reviewed counts semantic dispositions imported from the JK2MP crosswalk plus explicit definition reviews, counted once. Other prose findings await indexing. An unassigned definition may already have working code.

Excluded parser captures named `if` in column order: 0, 3, 1, 9. Inactive definitions: 0, 3, 0, 0.

## Responsibility discovery

Discovery counts eligible retail definitions with a reviewed mapping, a supporting role, a verified native owner or a justified exclusion. New proposals and unresolved definitions stay in scope. A consolidated scope review establishes a source assignment only. Assignments without a scope or source review remain unresolved. Each definition counts once. Native here counts standalone replacements only. Mapped Q4 and mixed decisions appear under [decision ownership](#decision-ownership).

| Variant | Eligible | Mapped | Supporting | Native | Excluded | New | Unresolved | Discovery |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 3,504 | 689 | 743 | 35 | 627 | 1,162 | 248 | 59.8% |
| JK2MP | 3,382 | 460 | 413 | 50 | 1,427 | 813 | 219 | 69.5% |
| JK3SP | 4,675 | 789 | 1,158 | 34 | 420 | 1,978 | 296 | 51.4% |
| JK3MP | 6,006 | 788 | 958 | 48 | 1,975 | 1,945 | 292 | 62.8% |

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

The first two columns count unexamined definitions. Native and mixed leads come from related definitions or callers. Documented dependencies and proposals stay pending even when a caller changes. The register contains 662 distinct proposal IDs. Several definitions can support one proposal. No pending entry earns gameplay credit.

| Variant | Native or mixed leads | Other leads | Proposal definitions | Documented dependencies |
|---|---:|---:|---:|---:|
| JK2SP | 0 | 225 | 1,162 | 23 |
| JK2MP | 0 | 120 | 813 | 99 |
| JK3SP | 0 | 269 | 1,978 | 27 |
| JK3MP | 0 | 222 | 1,945 | 70 |

### Retail-first proposals

Counts use the proposed decision's subsystem. A proposal with definitions in several variants counts once in the last column. A blank source path in another variant does not establish an exclusion. Run `--discover` for the individual anchors and reasons.

| Subsystem | JK2SP | JK2MP | JK3SP | JK3MP | Distinct IDs |
|---|---:|---:|---:|---:|---:|
| player | 12 | 7 | 18 | 15 | 24 |
| combat | 7 | 7 | 9 | 9 | 13 |
| world | 17 | 3 | 21 | 12 | 23 |
| presentation | 84 | 118 | 122 | 149 | 205 |
| systems | 9 | 6 | 9 | 10 | 11 |
| npc | 90 | 0 | 129 | 104 | 145 |
| jedi | 0 | 0 | 7 | 1 | 7 |
| saber | 1 | 3 | 46 | 43 | 56 |
| weapon | 24 | 21 | 25 | 30 | 42 |
| force | 1 | 4 | 2 | 4 | 6 |
| mission | 61 | 1 | 61 | 42 | 66 |
| network | 1 | 5 | 1 | 7 | 8 |
| modes | 0 | 16 | 0 | 25 | 28 |
| bots | 0 | 5 | 0 | 7 | 7 |
| vehicle | 4 | 0 | 19 | 17 | 21 |

### Registered progress by subsystem

Cells show **discovery · implementation · runtime verification**. Discovery uses the primary source file's subsystem. Implementation counts completed individual outcomes divided by applicable registered outcomes. Verification counts baseline passes divided by implemented outcomes. N/A means the denominator is zero. These provisional figures do not unlock the weighted milestone.

| Subsystem | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---:|---:|---:|---:|
| Player | 85.6% · 60.4% · 0.0% | 83.7% · 40.0% · 0.0% | 77.3% · 45.9% · 0.0% | 71.8% · 32.7% · 0.0% |
| Combat | 76.2% · 40.0% · 0.0% | 67.9% · 7.7% · 0.0% | 80.4% · 18.8% · 0.0% | 72.1% · 13.3% · 0.0% |
| World | 22.3% · 45.8% · 0.0% | 24.4% · 5.7% · 0.0% | 20.6% · 18.0% · 0.0% | 20.4% · 12.5% · 0.0% |
| Presentation | 59.4% · 29.5% · 0.0% | 64.2% · 11.5% · 0.0% | 62.3% · 18.0% · 0.0% | 71.4% · 4.7% · 0.0% |
| Systems | 84.8% · 52.9% · 0.0% | 55.2% · 40.0% · 0.0% | 45.4% · 41.2% · 0.0% | 53.7% · 40.0% · 0.0% |
| Npc | 51.5% · 50.5% · 0.0% | N/A · 50.0% · 0.0% | 52.7% · 35.1% · 0.0% | 56.6% · 0.0% · N/A |
| Jedi | 100.0% · 84.8% · 0.0% | N/A · 0.0% · N/A | 88.1% · 38.0% · 0.0% | N/A · 0.0% · N/A |
| Saber | 100.0% · 71.2% · 0.0% | 89.1% · 47.6% · 0.0% | 38.4% · 39.7% · 0.0% | 35.6% · 7.9% · 0.0% |
| Weapon | 46.0% · 69.8% · 0.0% | 71.7% · 64.7% · 0.0% | 46.4% · 64.7% · 0.0% | 61.6% · 41.4% · 0.0% |
| Force | N/A · 40.0% · 0.0% | 79.0% · 28.1% · 0.0% | N/A · 43.3% · 0.0% | 77.6% · 17.1% · 0.0% |
| Mission | 61.4% · 63.2% · 0.0% | N/A · 0.0% · N/A | 39.6% · 58.0% · 0.0% | 60.9% · 0.0% · N/A |
| Network | 67.2% · N/A · N/A | 52.1% · 57.1% · 0.0% | 66.2% · N/A · N/A | 54.5% · 26.3% · 0.0% |
| Modes | 60.0% · 0.0% · N/A | 97.6% · 12.5% · 0.0% | 60.0% · 0.0% · N/A | 100.0% · 20.0% · 0.0% |
| Bots | N/A · N/A · N/A | 93.3% · 25.7% · 0.0% | N/A · N/A · N/A | 91.6% · 16.7% · 0.0% |
| Vehicle | 60.0% · 50.0% · 0.0% | N/A · 0.0% · N/A | 60.0% · 40.0% · 0.0% | 53.8% · 0.0% · N/A |
| All | 59.8% · 57.3% · 0.0% | 69.5% · 32.6% · 0.0% | 51.4% · 40.4% · 0.0% | 62.8% · 13.9% · 0.0% |

## JKX reverse discovery

Of 2,313 indexed functions under `src/game/jkx/`, 680 have an owner or block link. Reverse triage covers 1,634 functions, including 1,633 without those links. 0 have neither. A function can contain several decisions. These figures describe traceability only.

| Variant | Linked | JKX decisions | Supporting | Mixed | Pending | Registered IDs | Proposed IDs |
|---|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 442 | 561 | 342 | 94 | 0 | 193 | 0 |
| JK2MP | 221 | 241 | 118 | 13 | 0 | 73 | 0 |
| JK3SP | 448 | 750 | 354 | 92 | 0 | 227 | 0 |
| JK3MP | 262 | 286 | 125 | 17 | 0 | 88 | 0 |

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
| [Player](jkx-player-source-inventory.md) | 55 | 161 · 98/243 · 28/47 | 82 · 64/203 · 20/48 | 154 · 102/361 · 25.13/56 | 89 · 79/341 · 18/53 |
| [Combat](jkx-combat-source-inventory.md) | 16 | 25 · 14/42 · 5.5/14 | 14 · 10/28 · 0.5/12 | 25 · 15/46 · 2.5/15 | 17 · 14/43 · 1.5/14 |
| [World](jkx-world-source-inventory.md) | 40 | 138 · 42/291 · 21.33/45 | 124 · 25/160 · 2/33 | 144 · 45/340 · 10/48 | 131 · 36/280 · 5/38 |
| [Presentation](jkx-presentation-source-inventory.md) | 71 | 271 · 70/818 · 12/43 | 232 · 81/687 · 5.5/49 | 271 · 76/897 · 8.5/49 | 234 · 77/875 · 1.83/61 |
| [Systems](jkx-systems-source-inventory.md) | 15 | 79 · 15/230 · 8.5/17 | 50 · 11/1060 · 3.5/9 | 115 · 15/778 · 6.5/17 | 60 · 26/1272 · 3.5/9 |
| [Npc](jkx-npc-source-inventory.md) | 103 | 603 · 121/703 · 43.17/87 | 0 · N/A · 1/2 | 543 · 155/907 · 35.67/108 | 609 · 177/726 · 0/85 |
| [Jedi](jkx-jedi-source-inventory.md) | 47 | 56 · 55/56 · 39/46 | 0 · N/A · 0/1 | 52 · 59/84 · 19/50 | 0 · N/A · 0/45 |
| [Saber](jkx-saber-source-inventory.md) | 70 | 65 · 61/65 · 47.5/67 | 23 · 39/46 · 30.5/64 | 86 · 73/307 · 29.5/74 | 51 · 50/326 · 6.5/77 |
| [Weapon](jkx-weapon-source-inventory.md) | 50 | 94 · 46/174 · 30/43 | 76 · 62/120 · 33/51 | 90 · 49/194 · 33/51 | 77 · 72/164 · 24/58 |
| [Force](jkx-force-source-inventory.md) | 26 | 0 · N/A · 8/22 | 22 · 44/62 · 7/29 | 0 · N/A · 11.67/27 | 21 · 44/67 · 5.33/32 |
| [Mission](jkx-mission-source-inventory.md) | 58 | 66 · 64/800 · 37.83/61 | 0 · N/A · 0/3 | 61 · 63/581 · 37.78/74 | 56 · 28/767 · 0/30 |
| [Network](jkx-network-source-inventory.md) | 15 | 34 · 3/67 · — | 28 · 12/71 · 8/14 | 35 · 4/80 · — | 28 · 15/112 · 5/20 |
| [Modes](jkx-modes-source-inventory.md) | 32 | 5 · 2/5 · 0/2 | 6 · 8/41 · 3/25 | 5 · 2/5 · 0/2 | 6 · 10/40 · 7/39 |
| [Bots](jkx-bots-source-inventory.md) | 32 | 0 · N/A · — | 181 · 80/904 · 9/35 | 0 · N/A · — | 175 · 55/915 · 6/36 |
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
| JK2SP | 498 | 282.83 | 57.67 | 16 | 1.5 | 140 | 56.5 | 0 | 0 | 0 |
| JK2MP | 376 | 123 | 110.5 | 40.33 | 0 | 102.17 | 57.5 | 0 | 0 | 0 |
| JK3SP | 594 | 231.24 | 129.92 | 52.33 | 1 | 179.5 | 46.43 | 0 | 0 | 0 |
| JK3MP | 615 | 83.67 | 173.67 | 182 | 0 | 175.67 | 39.83 | 0 | 0 | 0 |

## Outcast SP outcome audit

These are unweighted counts of individual JK2SP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|
| Player | 29 | 2 | 0 | 0 | 17 | 5 | 0 |
| Combat | 6 | 3 | 0 | 0 | 6 | 0 | 0 |
| World | 22 | 5 | 3 | 0 | 18 | 2 | 0 |
| Presentation | 13 | 4 | 2 | 0 | 25 | 2 | 0 |
| Systems | 9 | 1 | 0 | 0 | 7 | 2 | 0 |
| Npc | 46 | 7 | 12 | 1 | 25 | 13 | 0 |
| Jedi | 39 | 2 | 0 | 0 | 5 | 9 | 0 |
| Saber | 47 | 12 | 0 | 0 | 7 | 15 | 0 |
| Weapon | 30 | 5 | 0 | 0 | 8 | 5 | 0 |
| Force | 10 | 13 | 0 | 0 | 2 | 1 | 0 |
| Mission | 43 | 3 | 1 | 0 | 21 | 1 | 0 |
| Modes | 0 | 0 | 0 | 0 | 2 | 0 | 0 |
| Vehicle | 1 | 1 | 0 | 0 | 0 | 0 | 0 |
| Total | 295 | 58 | 18 | 1 | 143 | 55 | 0 |

## Outcast MP outcome audit

These are unweighted counts of individual JK2MP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|
| Player | 20 | 8 | 4 | 0 | 18 | 2 | 0 |
| Combat | 1 | 5 | 0 | 0 | 7 | 0 | 0 |
| World | 2 | 4 | 14 | 0 | 15 | 0 | 0 |
| Presentation | 6 | 22 | 4 | 0 | 20 | 2 | 0 |
| Systems | 4 | 1 | 1 | 0 | 4 | 1 | 0 |
| Npc | 1 | 0 | 0 | 0 | 1 | 0 | 0 |
| Jedi | 0 | 0 | 1 | 0 | 0 | 0 | 0 |
| Saber | 30 | 24 | 1 | 0 | 8 | 15 | 0 |
| Weapon | 33 | 12 | 1 | 0 | 5 | 17 | 0 |
| Force | 9 | 12 | 9 | 0 | 2 | 9 | 0 |
| Mission | 0 | 1 | 1 | 0 | 1 | 0 | 0 |
| Network | 8 | 3 | 0 | 0 | 3 | 1 | 0 |
| Modes | 3 | 4 | 6 | 0 | 11 | 1 | 0 |
| Bots | 9 | 18 | 0 | 0 | 8 | 2 | 0 |
| Vehicle | 0 | 0 | 0 | 0 | 1 | 0 | 0 |
| Total | 126 | 114 | 42 | 0 | 104 | 50 | 0 |

## Academy SP outcome audit

These are unweighted counts of individual JK3SP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|
| Player | 28 | 12 | 0 | 0 | 21 | 9 | 0 |
| Combat | 3 | 6 | 0 | 0 | 7 | 0 | 0 |
| World | 9 | 4 | 19 | 0 | 18 | 4 | 0 |
| Presentation | 9 | 7 | 2 | 1 | 31 | 2 | 0 |
| Systems | 7 | 2 | 1 | 0 | 7 | 3 | 0 |
| Npc | 40 | 12 | 27 | 0 | 35 | 2 | 0 |
| Jedi | 19 | 22 | 0 | 0 | 9 | 0 | 0 |
| Saber | 29 | 30 | 2 | 0 | 12 | 3 | 0 |
| Weapon | 33 | 11 | 0 | 0 | 7 | 6 | 0 |
| Force | 13 | 15 | 0 | 0 | 2 | 5 | 0 |
| Mission | 58 | 11 | 4 | 0 | 27 | 14 | 0 |
| Modes | 0 | 0 | 0 | 0 | 2 | 0 | 0 |
| Vehicle | 6 | 2 | 0 | 0 | 7 | 1 | 0 |
| Total | 254 | 134 | 55 | 1 | 185 | 49 | 0 |

## Academy MP outcome audit

These are unweighted counts of individual JK3MP outcomes. Open means the comparison is unresolved. Recorded and verified are evidence counts within the implemented column. Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.

| Subsystem | Implemented | Partial | Missing | Blocked | Open | Recorded | Verified |
|---|---:|---:|---:|---:|---:|---:|---:|
| Player | 18 | 12 | 2 | 0 | 23 | 0 | 0 |
| Combat | 2 | 4 | 0 | 0 | 9 | 1 | 0 |
| World | 5 | 4 | 13 | 0 | 18 | 3 | 0 |
| Presentation | 3 | 22 | 8 | 0 | 31 | 1 | 0 |
| Systems | 4 | 2 | 1 | 0 | 3 | 1 | 0 |
| Npc | 0 | 1 | 66 | 0 | 22 | 0 | 0 |
| Jedi | 0 | 0 | 39 | 0 | 6 | 0 | 0 |
| Saber | 6 | 50 | 9 | 0 | 11 | 2 | 0 |
| Weapon | 24 | 22 | 2 | 0 | 10 | 3 | 0 |
| Force | 6 | 19 | 7 | 0 | 3 | 5 | 0 |
| Mission | 0 | 2 | 21 | 0 | 8 | 0 | 0 |
| Network | 5 | 6 | 2 | 0 | 6 | 1 | 0 |
| Modes | 8 | 12 | 6 | 0 | 14 | 5 | 0 |
| Bots | 6 | 23 | 0 | 0 | 7 | 3 | 0 |
| Vehicle | 0 | 0 | 6 | 0 | 6 | 0 | 0 |
| Total | 87 | 179 | 182 | 0 | 177 | 25 | 0 |

## Decision ownership

Count each registered outcome once, including partial work. Q4 owns inherited decisions, JKX owns mod decisions even when calling native services, and Q4+JKX means both supply rules. Retain and extract subdivide the mixed column. SDK share counts Q4 and mixed among attributed outcomes only. Missing and unresolved stay visible. Exclusions are omitted. These unweighted counts measure neither code volume nor parity.

| Variant | Q4 | Q4+JKX | JKX | Missing | Unresolved | Retain | Extract | SDK share |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 31 | 22 | 300 | 18 | 144 | 22 | 0 | 15.0% |
| JK2MP | 49 | 17 | 173 | 42 | 105 | 14 | 3 | 27.6% |
| JK3SP | 28 | 30 | 329 | 55 | 187 | 30 | 0 | 15.0% |
| JK3MP | 40 | 31 | 195 | 182 | 177 | 31 | 0 | 26.7% |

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
| JK3SP | 3 | 5 | 26 | 0 | 0 | 1 | 466 |
| JK3MP | 3 | 0 | 1 | 0 | 1 | 2 | 504 |

## Semantic blocks

941 explicit mappings · 810 whole function · 131 partial function · 88 common · 446 specialized.

3,168 indexed symbols · 62,183 syntactic selections including function bodies. These are unreviewed working-reference and JKX candidates.

1293 unchanged | 269 relocated | 0 modified | 0 extracted | 0 ambiguous | 0 missing | 0 unavailable

0 invalidated review axes across 0 responsibilities. Prior evidence stays in the register.

| Variant | Explicit | Owner candidate | Ambiguous | Unmapped | Excluded |
|---|---:|---:|---:|---:|---:|
| jk2mp | 193 | 0 | 0 | 119 | 334 |
| jk2sp | 274 | 0 | 0 | 141 | 231 |
| jk3mp | 213 | 0 | 0 | 298 | 135 |
| jk3sp | 298 | 0 | 0 | 203 | 145 |

Each row counts responsibilities once. An explicit range can cover only part of one decision. Candidates include owner-only suggestions. No candidate changes implementation or review scores.


## Source reconciliation

Schema 4 tracks three independent reviews per variant. Counts below are pending records, including exclusions. Existing implementation scores and historical gameplay observations remain separate. A pending review neither grants nor removes credit.

| Variant | Structure | Call tree | Behavior | Any pending | Of which excluded |
|---|---:|---:|---:|---:|---:|
| JK2SP | 224 | 223 | 223 | 225 | 94 |
| JK2MP | 224 | 222 | 223 | 224 | 131 |
| JK3SP | 226 | 222 | 223 | 226 | 55 |
| JK3MP | 224 | 223 | 222 | 225 | 59 |

Use `python tools/jkx/sourcemap.py --audit` for the queue keyed by variant and responsibility. Each axis starts as `pending`. Replace only reviewed axes with an object containing `result`, `notes` and an `evidence` report heading (file.md#anchor). For excluded rows confirm the exclusion with result `excluded`. Reopen a review by resetting that axis to `pending`.

- **Structure** adds `bindings` mapping every source symbol to an array of resolved JKX or SDK symbols. Use direct, split, merged, mixed, native or missing. An empty array records a missing path.
- **Call tree** records matched, adapted, different or missing. Compare ordered calls, title dispatch, early returns and state changes against the release and clean OpenJK.
- **Behavior** records matched, partial, different or missing. Account for each outcome and distinguish source conclusions from live evidence. Update the existing outcome fields separately.

## Responsibility evidence

646 responsibilities across 15 subsystems. Recorded revisions identify the report containing the observation. Open entries require comparison even if the variants share a function name.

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
