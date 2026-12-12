# Multiplayer parity

## Pit loopback bootstrap

The staged dedicated server accepted two local clients with player_outcast_mp and Kyle's cervical lean binding. Both completed the movement probe on jk2/pit_mp. This establishes connection and spawn only. Missing Q4 teleport, raise, fall, run_jump and soft_land aliases were observed. The generated arena preserves Pit world brushes and six lights, removing campaign entities.

## Multiplayer prediction ownership

Use the existing Q4 command frame and snapshot baseline. Replay owner movement, costs and action timers. Keep hit validation, target mutation, deaths and entity creation on the server. Present each accepted command event once per player life. JK2MP is the initial target. JK3MP stays disabled. These are source decisions, pending network qualification.

## Source review

OpenJK 260c59c2 supplies JK2SP, JK3SP and JK3MP. The Raven mirror at 85f5846 supplies JK2MP. The local JK2SP AI_Jedi, g_combat, g_svcmds, g_weapon and wp_saber contain diagnostics. Compare clean revisions before treating differing bodies as retail changes.

| Decision | Comparison | Current owner and status |
|---|---|---|
| Saber input | All four have PM_WeaponLightsaber. MP puts it in shared bg_saber.c for prediction and server simulation. | Player input and Jedi intent feed the JKX saber controller. Prediction and reconciliation unresolved. |
| Jedi and infantry dispatch | Both campaigns and Academy MP contain Jedi_Combat and NPC_BehaviorSet_Stormtrooper. Outcast MP has no same-name entry. | Keep tactical decisions distinct from campaign scripting. Academy MP NPC execution unverified. |
| Force and weapons | ForceThrow and FireWeapon exist in all four. Matching inputs do not establish matching cooldowns, damage or authority. | JKX player, NPC and weapon paths are SP evidence only. |
| Mission | Academy MP contains ICARUS support. Outcast MP does not ship an ICARUS tree here. | Shared translator remains usable independently of campaign progression. MP script bindings unresolved. |
| Networking | [Prediction](jkx-network-source-inventory.md) and snapshots | Native Q4 wire format. No Jedi client prediction qualification. |
| Game modes | [Match rules](jkx-modes-source-inventory.md) and [bots](jkx-bots-source-inventory.md) | MP-exclusive decisions still open. |

The [inventory](jkx-gameplay-inventory.md) generates a local gameplay-inventory.variants.json beside the symbol index. It records source spans, text digests, ordered calls and locals, and candidate callers by spelling. Macros, duplicate static names and conditional builds require human review. Classify decisions as common, parameterized, specialized, exclusive, native or unresolved. No MP gameplay is qualified.

## Runtime boundary

The map retains its title in either mode. CampaignTitle returns unset for MP, while entity overrides and projectile inheritance use the effective title. Worldspawn suppresses converted campaign startup in network sessions. The Release combat-policy target compiles assertions for four variants, both unset cases and mixed-title inheritance. Network sessions remain untested.

## Body and ownership review

Across the four retail roots the parser found 635 shared leaf names. Of these, 38 had identical body token streams, 560 differed and 37 were ambiguous. Across names with at least two variants the breakdown was 2,063 equal, 3,282 different, nine numeric-only and 328 ambiguous. A further 79 cross-group body matches with different names are review candidates, including SDK names. These are source comparisons only. Conditional builds and different enum values or helper implementations can change the result of identical code.

| Retail function | Ownership finding |
|---|---|
| PM_AttackMoveForQuad | All four map Q_B and Q_BR to LS_A_BR2TL. JKX AttackMoveForQuad searches the authored start quadrant. Check whether a caller can supply Q_B before changing behavior. |
| PM_SetSaberMove and PM_WeaponLightsaber | Four distinct bodies each. Keep common pose execution separate from variant input and prediction. |
| NPC_BehaviorSet_Stormtrooper | Identical dispatcher tokens in JK2SP, JK3SP and JK3MP. The called tactics still require comparison. |
| CG_PredictPlayerState | Both SP bodies match. Each MP body differs. Q4 prediction remains the integration point. |
| SP_func_door | Both SP bodies match. Each MP body differs. Preserve native movers and review MP eligibility at activation. |
| G_Damage, PM_CheckJump, WP_ForcePowerStart | Four distinct bodies each. Sharing resource mutation, animation or hull execution does not authorize sharing all decision rules. |
| BotAIStartFrame | Distinct MP implementations. Campaign Jedi pursuit is not a replacement for bot planning. |

## Qualification boundary, 2026-12-12

Five Release JKX native tests passed including the variant assertions. The [staged transition and mixed-actor checks](jkx-sp-parity.md#unified-module-qualification-2026-12-12) exercise the SP side. No network session was run. Campaign suppression in MP has source and dispatch coverage only. Snapshot replication of title overrides, authoritative combat, prediction, mode rules, respawn and bot navigation still need multiplayer implementation or qualification.
