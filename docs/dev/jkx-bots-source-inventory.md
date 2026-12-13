# Bots and navigation

## Outcast MP bot dispatch

Scope is the server bot client. Neither campaign Jedi nor stormtrooper AI produces its commands. The client runs through the same [player definition selection](../../src/game/Player.cpp#L22887) as a human. The four Raven game-side bot files have 179 indexed definitions at the initial audit. That count excludes botlib and misses at least `StandardBotAI` in the conditional C source. The rows below compare responsibilities, not a percentage of functions ported.

| JK2MP source | JKX owner or dependency | Baseline before waypoint import |
|---|---|---|
| [G_CheckMinimumPlayers](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L532), [G_AddBot](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L714) | [rvBotManager::CheckMinPlayers](../../src/game/bots/Bot.cpp#L12339), [AddBot](../../src/game/bots/Bot.cpp#L11449) | Native. Server fills slots and requires generated navigation. No Raven roster selection. |
| [BotAISetupClient](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L794), [BotUtilizePersonality](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L614), [BotDoChat](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L328) | [rvBot::Init](../../src/game/bots/Bot.cpp#L865), [BotCharacter](../../src/game/bots/BotCharacter.cpp) | Partial. Native character and skill. Raven personalities, attachments, chat groups and model selection missing. |
| [BotAIStartFrame](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L6935), [BotAI](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L671), [BotUpdateInput](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L608) | [rvBotManager::Think](../../src/game/bots/Bot.cpp#L12831) → [rvBot::Think](../../src/game/bots/Bot.cpp#L10202) | Native. Fills server usercmd slots each frame. Raven think scheduling and input smoothing differ. |
| [LoadPathData](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1638), [CalculateWeightGoals](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1489), [CalculateJumpRoutes](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1584) | [EnsureNavMesh](../../src/game/bots/Bot.cpp#L11389) | Native collision graph. No authored trail, item association or Force-jump classification. Academy has its [own loader](../../references/OpenJK/codemp/game/ai_wpnav.c#L2019). |
| [GetBestIdleGoal](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3403), [TotalTrailDistance](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1115), [CheckForShorterRoutes](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1179) | [PickRoamGoal](../../src/game/bots/Bot.cpp#L3562) | Specialized. Native patrol costs and novelty omit Raven trail weights, one-way checks and shortcuts. Compare [Academy](../../references/OpenJK/codemp/game/ai_main.c#L3607) separately. |
| [StandardBotAI](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5647), [ScanForEnemies](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2028), [BotMindTricked](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L269) | [UpdateEnemy](../../src/game/bots/Bot.cpp#L1904) | Partial. Native perception. Mind Trick awareness, loved-one exclusions, Jedi Master, Saga and Raven squad orders unqualified. |
| [BotSelectIdealWeapon](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4913), [SaberCombatHandling](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4180) | [UpdateWeapon](../../src/game/bots/Bot.cpp#L8837), [BotCombat](../../src/game/bots/BotCombat.cpp) | Missing Raven weapon weights, saber engagement and Force tactics. Executing a player command does not establish AI choice parity. |

### Imperial Labs baseline, 2026-12-13

Before importing routes, the staged dedicated server on `jk2/ffa_raven` generated 3,089 nodes and 21,092 links in one connected component. With `bot_minPlayers 2` Voss and Marsh joined at skill 3 and both changed position in authoritative movement samples. This establishes movement only. The retail archive contains a separate 214-point trail.

### Editable bot trail

[Stage the exported arena](../../tools/build/stage_jk2_arena.py) with `python tools/build/stage_jk2_arena.py --retail-base "<Outcast>/GameData/base" ffa_raven --bake "<Quake 4>" --x <secondary-x>`. The optional bake uses the configured Windows development runtime, dmap and one bounce at surface light level 3. MP bots generate their own navmesh. The initial import reads the highest priority retail `botroutes/<arena>.wnt` alongside the verified BSP. Subsequent runs respect the map's `bot_levelFlags` marker, including deletion of the entire trail.

In NetRadiant open `maps/jk2/ffa_raven.map` and select a green `bot_waypoint`. The point origin is Raven player height (24 units above the floor). Follow `target` for the main chain. To insert a point, redirect its predecessor to the new name and set the new point's target to the old successor. Leave the final target empty. Numbered targets are directed shortcuts. `forceJumpN` preserves an annotated link. Distances are derived from the edited coordinates. Set bit 65536 of `flags` and a positive `weight` for an idle destination.

Imperial Labs imported 214 points, 213 successive links, 282 directed shortcuts and ten weighted destinations. Level flags 3 disable looking ahead for view angles and suppress enemy selection during fallback in Raven. Storing those flags and shortcut links alone gives no behavior credit. [Import checks](../../tools/tests/jkx_bot_waypoints.py) cover links, malformed references, duplicate names and edits. The map compiled with 507 interior leaves.

<!-- variants -->
## Four-way source candidates

Exact leaf names from citations, entry points and four-way matches. Body compares retail tokens across populated columns only. The JKX column includes resident SDK definitions. A dash means no same-name hit. Read the ownership findings above for split functions. All candidates remain unresolved unless reviewed explicitly. See [mode findings](jkx-mp-parity.md).

| Function | JK2SP | JK2MP | JK3SP | JK3MP | JKX / SDK | Body |
|---|---|---|---|---|---|---|
| `BotAI` | - | [ai_main.c L671](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L671) | - | [ai_main.c L727](../../references/OpenJK/codemp/game/ai_main.c#L727) | - | different tokens |
| `BotAIStartFrame` | - | [ai_main.c L6935](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L6935) | - | [ai_main.c L7526](../../references/OpenJK/codemp/game/ai_main.c#L7526) | - | different tokens |
| `BotLibSetup` | - | [be_interface.cpp L103](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_interface.cpp#L103) | - | [be_interface.cpp L125](../../references/OpenJK/codemp/botlib/be_interface.cpp#L125) | - | same tokens |
