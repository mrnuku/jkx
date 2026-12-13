# Bots and navigation

## Outcast MP bot dispatch

Scope is the server bot client. Neither campaign Jedi nor stormtrooper AI produces its commands. The client runs through the same [player definition selection](../../src/game/Player.cpp#L22887) as a human. The four Raven game-side bot files have 179 indexed definitions at the initial audit. That count excludes botlib and misses at least `StandardBotAI` in the conditional C source. The rows below compare responsibilities, not a percentage of functions ported.

| JK2MP source | JKX owner or dependency | Baseline before waypoint import |
|---|---|---|
| [G_CheckMinimumPlayers](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L532), [G_AddBot](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L714) | [rvBotManager::CheckMinPlayers](../../src/game/bots/Bot.cpp#L12349), [AddBot](../../src/game/bots/Bot.cpp#L11459) | Native. Server fills slots and requires generated navigation. No Raven roster selection. |
| [BotAISetupClient](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L794), [BotUtilizePersonality](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L614), [BotDoChat](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L328) | [rvBot::Init](../../src/game/bots/Bot.cpp#L865), [BotCharacter](../../src/game/bots/BotCharacter.cpp) | Partial. Native character and skill. Raven personalities, attachments, chat groups and model selection missing. |
| [BotAIStartFrame](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L6935), [BotAI](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L671), [BotUpdateInput](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L608) | [rvBotManager::Think](../../src/game/bots/Bot.cpp#L12841) → [rvBot::Think](../../src/game/bots/Bot.cpp#L10208) | Native. Fills server usercmd slots each frame. Raven think scheduling and input smoothing differ. |
| [LoadPathData](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1638), [CalculateWeightGoals](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1489), [CalculateJumpRoutes](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1584) | [EnsureNavMesh](../../src/game/bots/Bot.cpp#L11396) | Native collision graph. No authored trail, item association or Force-jump classification. Academy has its [own loader](../../references/OpenJK/codemp/game/ai_wpnav.c#L2019). |
| [GetBestIdleGoal](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3403), [TotalTrailDistance](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1115), [CheckForShorterRoutes](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1179) | [PickRoamGoal](../../src/game/bots/Bot.cpp#L3563) | Specialized. Native patrol costs and novelty omit Raven trail weights, one-way checks and shortcuts. Compare [Academy](../../references/OpenJK/codemp/game/ai_main.c#L3607) separately. |
| [StandardBotAI](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5647), [ScanForEnemies](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2028), [BotMindTricked](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L269) | [UpdateEnemy](../../src/game/bots/Bot.cpp#L1904) | Partial. Native perception. Mind Trick awareness, loved-one exclusions, Jedi Master, Saga and Raven squad orders unqualified. |
| [BotSelectIdealWeapon](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4913), [SaberCombatHandling](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4180) | [UpdateWeapon](../../src/game/bots/Bot.cpp#L8843), [BotCombat](../../src/game/bots/BotCombat.cpp) | Missing Raven weapon weights, saber engagement and Force tactics. Executing a player command does not establish AI choice parity. |

### Imperial Labs baseline, 2026-12-13

Before importing routes, the staged dedicated server on `jk2/ffa_raven` generated 3,089 nodes and 21,092 links in one connected component. With `bot_minPlayers 2` Voss and Marsh joined at skill 3 and both changed position in authoritative movement samples. This establishes movement only. The retail archive contains a separate 214-point trail.

### Editable bot trail

Use the native scene command for fresh exports, for example `jkxQ3Convert --namespace jk2 scene "<source>/ffa_raven.bsp" 0 ffa_raven "<Outcast>/GameData/base" trim-lights 8 64 surface-lights group-points brush-world`. The [native reader](../../src/tools/q3converter/Q3Arena.cpp) imports the effective retail `botroutes/<arena>.wnt` during export. The converter refuses occupied scene outputs. NetRadiant owns subsequent edits.

For an already staged scene use [the bake helper](../../tools/build/bake_jk2_arena.py) with `python tools/build/bake_jk2_arena.py ffa_raven --q4 "<Quake 4>" --x <secondary-x>`. It only runs dmap and one bounce at surface light detail 3. It does not read retail archives, regenerate declarations or modify the map. Multiplayer bots generate their own navmesh.

In NetRadiant open `maps/jk2/ffa_raven.map` and select a green `bot_waypoint`. The point origin is Raven player height (24 units above the floor). Follow `target` for the main chain. To insert a point, redirect its predecessor to the new name and set the new point's target to the old successor. Leave the final target empty. Numbered targets are directed shortcuts. `forceJumpN` preserves an annotated link. Distances are derived from the edited coordinates. Set bit 65536 of `flags` and a positive `weight` for an idle destination.

Imperial Labs imported 214 points, 213 successive links, 282 directed shortcuts and ten weighted destinations. Level flags 3 disable looking ahead for view angles and suppress enemy selection during fallback in Raven. Storing those flags and shortcut links alone gives no behavior credit. [Native import checks](../../tools/tests/native/Q3RavenTextTest.cpp) cover links, malformed references and duplicate arena metadata. The map compiled with 507 interior leaves.

### First JK2MP idle destination implementation

[LoadPathData](../../src/game/jkx/jk2mp/BotRoute.cpp#L98) reads a single directed trail from map entities, rejecting broken links, duplicate predecessors, cycles and disconnected points. [GetNearestVisibleWP](../../src/game/jkx/jk2mp/BotRoute.cpp#L29) uses Raven's 800-unit search limit and native hull traces. Retail also checks PVS. [TotalTrailDistance](../../src/game/jkx/jk2mp/BotRoute.cpp#L48) sums adjacent distances subject to directional flags. [GetBestIdleGoal](../../src/game/jkx/jk2mp/BotRoute.cpp#L60) uses the four-in-ten random navigation branch for 5–15 seconds, goal flags, weights, first-best ties and whole 10,000-unit penalties. [PickRoamGoal](../../src/game/jkx/jk2mp/BotRoute.cpp#L157) requests a native path to the selected destination. The server falls through to ordinary patrol when there is no suitable destination or path.

This is partial. Q4 controls path corners and local steering. The ordered trail scores goals without forcing a bot through every point. Raven's camper exception, item possession, jump classification, shortcut decisions, level flags, current waypoint persistence and destination timers remain open. No Academy policy is enabled.

<!-- variants -->
## Four-way source candidates

Exact leaf names from citations, entry points and four-way matches. Body compares retail tokens across populated columns only. The JKX column includes resident SDK definitions. A dash means no same-name hit. Read the ownership findings above for split functions. All candidates remain unresolved unless reviewed explicitly. See [mode findings](jkx-mp-parity.md).

| Function | JK2SP | JK2MP | JK3SP | JK3MP | JKX / SDK | Body |
|---|---|---|---|---|---|---|
| `BotAI` | - | [ai_main.c L671](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L671) | - | [ai_main.c L727](../../references/OpenJK/codemp/game/ai_main.c#L727) | - | different tokens |
| `BotAISetupClient` | - | [ai_main.c L794](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L794) | - | [ai_main.c L850](../../references/OpenJK/codemp/game/ai_main.c#L850) | - | different tokens |
| `BotAIStartFrame` | - | [ai_main.c L6935](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L6935) | - | [ai_main.c L7526](../../references/OpenJK/codemp/game/ai_main.c#L7526) | - | different tokens |
| `BotDoChat` | - | [ai_util.c L328](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L328) | - | [ai_util.c L348](../../references/OpenJK/codemp/game/ai_util.c#L348) | - | different tokens |
| `BotLibSetup` | - | [be_interface.cpp L103](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_interface.cpp#L103) | - | [be_interface.cpp L125](../../references/OpenJK/codemp/botlib/be_interface.cpp#L125) | - | same tokens |
| `BotMindTricked` | - | [ai_main.c L269](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L269) | - | [ai_main.c L295](../../references/OpenJK/codemp/game/ai_main.c#L295) | - | same tokens |
| `BotSelectIdealWeapon` | - | [ai_main.c L4913](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4913) | - | [ai_main.c L5158](../../references/OpenJK/codemp/game/ai_main.c#L5158) | - | same tokens |
| `BotUpdateInput` | - | [ai_main.c L608](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L608) | - | [ai_main.c L664](../../references/OpenJK/codemp/game/ai_main.c#L664) | - | different tokens |
| `BotUtilizePersonality` | - | [ai_util.c L614](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L614) | - | [ai_util.c L634](../../references/OpenJK/codemp/game/ai_util.c#L634) | - | different tokens |
| `CalculateJumpRoutes` | - | [ai_wpnav.c L1584](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1584) | - | [ai_wpnav.c L1965](../../references/OpenJK/codemp/game/ai_wpnav.c#L1965) | - | same tokens |
| `CalculateWeightGoals` | - | [ai_wpnav.c L1489](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1489) | - | [ai_wpnav.c L1870](../../references/OpenJK/codemp/game/ai_wpnav.c#L1870) | - | different tokens |
| `CheckForShorterRoutes` | - | [ai_main.c L1179](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1179) | - | [ai_main.c L1294](../../references/OpenJK/codemp/game/ai_main.c#L1294) | - | same tokens |
| `G_AddBot` | - | [g_bot.c L714](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L714) | - | [g_bot.c L826](../../references/OpenJK/codemp/game/g_bot.c#L826) | - | different tokens |
| `G_CheckMinimumPlayers` | - | [g_bot.c L532](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L532) | - | [g_bot.c L607](../../references/OpenJK/codemp/game/g_bot.c#L607) | - | different tokens |
| `GetBestIdleGoal` | - | [ai_main.c L3403](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3403) | - | [ai_main.c L3607](../../references/OpenJK/codemp/game/ai_main.c#L3607) | [BotRoute.cpp L60](../../src/game/jkx/jk2mp/BotRoute.cpp#L60) | same tokens |
| `LoadPathData` | - | [ai_wpnav.c L1638](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1638) | - | [ai_wpnav.c L2019](../../references/OpenJK/codemp/game/ai_wpnav.c#L2019) | [BotRoute.cpp L98](../../src/game/jkx/jk2mp/BotRoute.cpp#L98) | different tokens |
| `SaberCombatHandling` | - | [ai_main.c L4180](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4180) | - | [ai_main.c L4402](../../references/OpenJK/codemp/game/ai_main.c#L4402) | - | different tokens |
| `ScanForEnemies` | - | [ai_main.c L2028](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2028) | - | [ai_main.c L2158](../../references/OpenJK/codemp/game/ai_main.c#L2158) | - | different tokens |
| `TotalTrailDistance` | - | [ai_main.c L1115](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1115) | - | [ai_main.c L1224](../../references/OpenJK/codemp/game/ai_main.c#L1224) | [BotRoute.cpp L48](../../src/game/jkx/jk2mp/BotRoute.cpp#L48) | different tokens |
