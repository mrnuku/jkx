# Multiplayer parity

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
