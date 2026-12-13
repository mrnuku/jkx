# JKX gameplay parity

Review baseline `4656b782f`. JK2SP `260c59c2` · JK2MP `85f5846` · JK3SP `260c59c2` · JK3MP `260c59c2`

[60% review criteria](roadmap/jkx.md#phase-3--60-architecture-review) · [Source inventory](jkx-gameplay-inventory.md) · [Outcast MP review](jkx-jk2mp-crosswalk.md) · [Campaign evidence](jkx-sp-parity.md) · [Multiplayer evidence](jkx-mp-parity.md)

## Milestone

Pending means the responsibility register is incomplete. Only reviewed scope unlocks implementation percentages. Each variant must reach 60% independently and pass the roadmap's gameplay and system gates.

| Variant | Cited | Reviewed / eligible | Assigned | Unassigned¹ | Implementation | Verified / implemented | Verified / scope | Change | 60% score |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| JK2SP | 1,606 | 3 / 3,487 | 4 | 3,483 | Pending | Pending | Pending | — | Pending |
| JK2MP | 675 | 189 / 3,382 | 4 | 3,378 | Pending | Pending | Pending | — | Pending |
| JK3SP | 1,584 | 0 / 4,649 | 4 | 4,645 | Pending | Pending | Pending | — | Pending |
| JK3MP | 1,398 | 0 / 6,005 | 4 | 6,001 | Pending | Pending | Pending | — | Pending |

¹ Cited counts raw function starts linked in the fourteen reports, including name candidates. Assigned counts distinct source definitions attached to registered responsibilities, including unresolved candidates. Reviewed counts semantic dispositions imported from the JK2MP crosswalk plus explicit definition reviews, counted once. Other prose findings await indexing. An unassigned definition may already have working code.

Excluded parser captures named `if` in column order: 0, 3, 1, 9. Inactive definitions: 0, 2, 0, 0.

## Subsystems

Each cell shows raw citations · reviewed / eligible definitions by primary source file · implemented / registered outcome weight by responsibility. A dash means no budget registered. Partial, missing, blocked and open outcomes earn no implementation credit. A narrow pilot can cover its entire budget while most of a subsystem remains unreviewed.

| Subsystem | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---:|---:|---:|---:|
| [Player](jkx-player-source-inventory.md) | 161 · 1/243 · 1/2 | 82 · 40/203 · 1/2 | 155 · 0/387 · 0/2 | 90 · 0/367 · 0/2 |
| [Combat](jkx-combat-source-inventory.md) | 25 · 0/42 · — | 14 · 0/28 · — | 25 · 0/46 · — | 17 · 0/43 · — |
| [World](jkx-world-source-inventory.md) | 136 · 0/291 · — | 124 · 0/160 · — | 151 · 0/385 · — | 131 · 0/316 · — |
| [Presentation](jkx-presentation-source-inventory.md) | 271 · 0/817 · — | 232 · 24/687 · — | 271 · 0/896 · — | 234 · 0/875 · — |
| [Systems](jkx-systems-source-inventory.md) | 81 · 0/214 · — | 49 · 0/1060 · — | 117 · 0/776 · — | 62 · 0/1288 · — |
| [Npc](jkx-npc-source-inventory.md) | 612 · 0/713 · — | 0 · N/A · — | 539 · 0/908 · — | 609 · 0/726 · — |
| [Jedi](jkx-jedi-source-inventory.md) | 56 · 0/56 · — | 0 · N/A · — | 52 · 0/84 · — | 0 · N/A · — |
| [Saber](jkx-saber-source-inventory.md) | 65 · 2/65 · 1.5/4 | 23 · 36/46 · 2.5/4 | 83 · 0/307 · 0/4 | 48 · 0/326 · 0/4 |
| [Weapon](jkx-weapon-source-inventory.md) | 94 · 0/174 · — | 76 · 42/120 · — | 90 · 0/194 · — | 77 · 0/164 · — |
| [Force](jkx-force-source-inventory.md) | 0 · N/A · — | 22 · 39/62 · — | 0 · N/A · — | 21 · 0/67 · — |
| [Mission](jkx-mission-source-inventory.md) | 66 · 0/800 · — | 0 · N/A · — | 61 · 0/581 · — | 56 · 0/767 · — |
| [Network](jkx-network-source-inventory.md) | 34 · 0/67 · — | 28 · 7/71 · — | 35 · 0/80 · — | 28 · 0/112 · — |
| [Modes](jkx-modes-source-inventory.md) | 5 · 0/5 · — | 6 · 0/41 · — | 5 · 0/5 · — | 6 · 0/40 · — |
| [Bots](jkx-bots-source-inventory.md) | 0 · N/A · — | 19 · 1/904 · 1/2 | 0 · N/A · — | 19 · 0/914 · 0/2 |

Vehicles, customization and loadouts require explicit scope review before approval.

## Registered outcome weight

Recorded evidence comes from earlier reports. Only a passing run for the review baseline counts as verified. Fixture links identify available checks.

| Variant | Budget | Implemented | Partial | Missing | Blocked | Open | Recorded | Verified | Failed | Stale |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| JK2SP | 6 | 2.5 | 2.5 | 0 | 0 | 1 | 2.5 | 0 | 0 | 0 |
| JK2MP | 8 | 4.5 | 2.5 | 1 | 0 | 0 | 3.5 | 0 | 0 | 0 |
| JK3SP | 6 | 0 | 0 | 0 | 0 | 6 | 0 | 0 | 0 | 0 |
| JK3MP | 8 | 0 | 0 | 2 | 0 | 6 | 0 | 0 | 0 | 0 |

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

## Reproduction

Edit the [register](../../tools/jkx/parity.json). From the repository root with the local reference trees and inventory parser dependencies installed, run

```text
python tools/jkx/gameplay_inventory.py
python tools/jkx/jk2mp_crosswalk.py
python tools/jkx/parity.py --write
python tools/jkx/parity.py --check
```

Use `--audit` to export per-definition assignments and scope hashes to `.tmp/jkx-parity-audit.json`. Approve only a reviewed, complete allocation. See the [scoring rules](roadmap/jkx.md#scoring-rules).
