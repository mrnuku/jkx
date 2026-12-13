# Bots and navigation

## Current FFA evidence

See the [six dedicated trials and subsequent checks](jkx-mp-parity.md#imperial-labs-ffa-trials-2026-12-13) for outcomes, build differences and open routes. See the [function review](jkx-jk2mp-crosswalk.md#ai_main) for the current tactical ownership. The original baseline below predates the FFA implementation.

## Outcast MP bot dispatch

Scope is the server bot client. Neither campaign Jedi nor stormtrooper AI produces its commands. The client runs through the same [player definition selection](../../src/game/Player.cpp#L22887) as a human. The initial 179-definition audit missed the conditional dispatch. The refreshed index includes 180 game-side definitions excluding botlib. The rows below compare responsibilities, not a percentage of functions ported.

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

At this first milestone the trail only scored goals. Later [ordered traversal](#ordered-traversal), [recovery](#blocked-trail-decisions) and [camping](#ffa-camping) added the persistent route cursor and deadlines. Q4 controls path corners and local steering. See [jump classification](#jump-classification) for the later load rule. No Academy policy is enabled.

## FFA decision ownership

Both multiplayer trees split the condition and braces in `StandardBotAI` across Force jump preprocessor directives. The inventory recovers the charged-jump definition from the default branch and keeps the original unexpanded symbols. The table includes every JK2MP definition from ai_main, ai_util, ai_wpnav and g_bot. A matching Academy name remains a candidate.

| Source family | Definitions | FFA responsibility | Boundary |
|---|---:|---|---|
| ai_main | 107 | Frame scheduling, perception, goals, movement, inventory, combat and user commands | CTF, Saga, Jedi Master and commander orders are separate modes |
| ai_util | 12 | Personality, attachments, chat and group parsing | Native storage replaces bot allocation helpers |
| ai_wpnav | 34 | Item association, reachability and directed trail choices | Editing belongs to NetRadiant and native conversion |
| g_bot | 27 | Arena metadata, roster lookup, queued client admission and population | Q4 manages server slots and map lifecycle |

Outcast defines BOT_THINK_TIME as zero. The elapsed frame drives the residual check, then connected bots emit input in a separate loop. Skill reaction, aim and destination timers still apply. The old 25-second probe verifies the initial goal only. The staged map at this baseline lacks the retail pickups and cannot establish item-aware choices.

### FFA arena equipment

Native arena conversion added 36 pickups across 15 retail classes. The incremental import checked the retail BSP against the entity inventory SHA-256 and retained the entire existing map, including all 214 editable waypoints. The compile reported 507 inside leaves. The first bake exposed missing joints on three weapon meshes. Arena pickups now initialize the model definition pose. Inventory-aware goal selection, seeker and portable shield behavior need separate qualification.

The corrected one-bounce bake accepted all 2,496 probes. A 25-second two-slot dedicated run showed both players at weapon mask 5 and 100 blaster rounds. Both picked up large shields to reach 125 armor. Slot 1 picked up bolts at 10,496 ms and the flechette at 10,816 ms, changing its mask to 133. It approached waypoint 87 to 0.2 units. This establishes pickup execution, not tactical choice or a full match.

### Outcast personality conversion

Run `tools/build/stage_jk2_bots.py --q4 <Q4> --retail-base <GameData/base> --x <secondary-x>` after staging the converter. The native `jk2-bots` command reads the effective archive roster through the stop marker. It creates 28 personality declarations plus a roster, preserving names, model and skin identifiers, colors, weights, attachments, chat groups and Force configurations. All 28 model.glm and selected skin paths resolved in the source archives. These checks do not establish animated player models or voices on connected clients.

The dedicated server selected Chiss and Jedi without Q4 name substitution. Hyphenated bot identifiers require quoted declaration names. The parser accepts the separated Beloved Killed group and Lando's trailing punctuation. Gran has no chat section. Selection and supported Force ranks are wired. Chat delivery, combat preferences and relationships require their own decisions.

### Server command ownership

The Outcast FFA path retains one server command per frame. The JKX input state carries the impulse sequence bit through empty commands and rejects a second impulse in the same frame. Spawn resets per-life tactical state. Q4 buying, arsenal selection and character chat no longer run in this branch. Perception, movement and firing are audited separately.

### FFA goal eligibility

CalculateWeightGoals associates an item at its authored origin with the nearest visible waypoint under 64 units away and less than 15 units above or below it. NearestVisible uses Q4 PVS and a box trace. BotHasAssociated checks the actual slot, reserve above ten, holdable flags and Boon lifetime. The existing trail weights stay editable. Camper type two bypasses random navigation. Shortcuts and recovery remain under review.

In the 25-second Galak and Desann run, Galak came within 1.0 unit of waypoint 87, took bolts at 10,528 ms and the flechette at 10,928 ms, then selected the repeater at 37. The closest recorded gap to 37 was 217.4 units. Selection passed, arrival remains unverified.

## Imperial Labs perception and ranged command ownership

JK2MP StandardBotAI now owns target retention, reaction, equipment selection and primary fire requests. Native steering executes the route. In a 25-second staged run SP-597 acquired Ak-Buz at 9072 ms, picked up the flechette at 11168 ms and fired at frames 788, 893, 1030 and 1301. The authoritative log records five projectiles per shot, 150 to 110 reserve and a death. Projectile lead, alternate modes, explosive avoidance and exact hearing remain partial. No Academy claim.

## Imperial Labs saber and Force requests

The supported subset of StandardBotAI submits melee within 128, steers saber throws below 800, and requests lightning, grip, telepathy, push, pull, speed and healing through ordinary commands. Ak-Buz started rank 2 lightning at 10560 ms, stopped at 11024 ms with 50 energy, and entered BOTH_A2_TL_BR at 11360 ms. SP-597 gripped at 12432 ms. Bacta and sentry input rules are source-only. Sidestep timing, defense and unsupported equipment remain partial.

## Outcast bot social state

FFA clients keep attachments, a revenge target and pending dialogue independently of per-life movement. Level-two attachments exclude bot targets. Native kill and death notifications select JKB lines with frequency gating, victim and killer substitution and a 45 ms per character typing delay plus 1300-1500 ms. Visible combat interrupts pending lines. Two auto-filled slots traversed Imperial Labs in the staged smoke. Chat delivery and repeated revenge events require separate evidence.

## Roster bodies and delayed speech

Native conversion resolved 28 distinct humanoid meshes and skin bindings against the same animation library. The generated player definitions inherit multiplayer controls and specify each body and blade color. The impaired client loaded Desann and Reelo via replicated entity definitions. Rodian fins retain the single premultiplied pass as an ambient approximation. Native material fixtures passed, including scroll preservation. The preceding 100 ms run delivered delayed chat on the client after a kill and a respawn. Per-model voices and visual verification across all skins remain open.

## Separate navigation jumps from speed chaining

Outcast FFA no longer calls the discretionary Q4 strafe-jump launch on clear walk routes. Required traversal and obstruction jumps remain available. Comparing the first 6000 frames of two Desann and Reelo sessions on Imperial Labs, positive jump presses fell from 51 and 34 to 13 and 10. The routes and engagements differed, so this measures observed frequency only.

## Arena pickup placement and display

JK2MP FinishSpawningItem uses a floor-based 16-unit hull and spawn flag 1 for suspended items. CG_Item rotates placed weapons and powerups once per 2048 ms and leaves other pickups still, with class-dependent vertical offsets. The arena subclass uses the source entity number for phase and rendered bounds for weapon centering. This is source evidence. Exact pivot and floor gaps remain unmeasured.

## Directed trail choices

CheckForShorterRoutes resolves editable neighbor names after reconstructing the main chain, checks the required jump rank, compares the remaining trail with a 64-unit margin and applies the 3000 ms switch delay. A native route must exist to the intermediate goal. In the Luke and Chiss trial the server loaded 282 directed links. Chiss requested 24 to 141 toward 87 at 12912 ms and picked up the flechette at 20512 ms. Reconsideration runs at roam selection rather than every waypoint touch. Force launch timing remains open.

## FFA seeker deployment

Raven ItemUse_Seeker and SeekerDroneUpdate now map to pickup ownership on jkxMultiplayerPlayer and a server-owned jkxSeekerDrone. Bots and humans use the same impulse. The client follows the replicated owner and deadline. Orbit, firing and expiry are implemented in source and compiled. Live seeker damage and remote presentation remain pending.

## Portable shield ownership

PlaceShield, CreateShield, ShieldGoSolid and ShieldThink use jkxPortableShield, native hull traces and a replicated collision field. Server verifies placement and consumes the carried item on success. Source comparison and Release build only. Owner passage, expiry and obstruction still need a live test. The blue field has a native additive presentation. Retail damage material, audio and moving platform attachment remain open.

## FFA retreat routing

BotIsAChickenWuss and GetIdealDestination distinguish health, melee specialization, Bryar use, weapon range and nearby saber threats. During retreat a visible target permits shield use. BotRoute checks ownership of both additional holdables and compares adjacent trail points. The ten-second hold preserves the selected retreat across brief visibility loss and recrossing 400 units. Close separation still takes priority. Level flag 4 disables fear-based retreat. The native policy checks cover distance thresholds and expiry. Q4 owns local path execution.

## Ranged fire and aim requests

BotWeaponCanLead, BotAimLeading and ShouldSecondaryFire use the Raven skill threshold, velocity cap, per-weapon factors, alternate costs and charge release decisions. JK2CombatPolicyTest passed the health, distance, ammunition, charge and lock thresholds. Exact reacquisition of a lost lock, explosive obstruction checks and detpack traps remain open. The six baseline matches predate this change.

## Imperial Labs verification coverage

The game-side bot crosswalk now accounts for 180 indexed definitions. Two bounded decisions, 48 partial paths and 11 native delegations have source counterparts. Three capabilities are marked missing, one callback is inactive and 115 definitions are still open. The loopback harness checks 28 identities, 36 pickups, authored trail weights and shortcut edges. The opt-in client pose samples compare item offsets and yaw after the physics step.

## Retail bot voice selection

CG_LoadClientInfo resolves a model-specific sounds.cfg or the model name, with the corresponding generic male or female fallback per missing cue. ExportBotVoice produced 28 voice profiles, 308 shader bindings and 367 distinct WAV samples. jkxMultiplayerPlayer loads the network character profile on spawn. Quoting shader names corrected the declaration parser for hyphenated identities. The muted sessions verify declaration loading only. Audible mixing and individual cue consumers remain unverified.

## Idle destination lifetime

Outcast `GetIdealDestination` fills an empty destination. `WPTouchRoutine` releases it within 32 units and delays ordinary acquisition by 3500 ms. JKX keeps this waypoint across native path legs, checks touch against the player origin and resets route state on spawn. A blocked directed trail on replanning delays selection by 10000 ms per `StandardBotAI`. Q4 still selects fallback roaming and steers around obstacles. The separate 500 ms hazard escape remains open. Camper type 2 bypasses the random item-search roll.

## Ordered traversal

The FFA route cursor advances on actual waypoint touch. The final item survives adjacent legs and directed shortcuts. During the item cooldown the bot continues along the trail. Endpoints and rejected directions reverse traversal. Combat pursuit can release the cursor. Native Q4 paths supply local steering. Imperial Labs has no authored Force jumps or camp flags. Rank and direction boundaries are covered by the native combat policy fixture.

## Blocked trail decisions

Outcast checks the last sight deadline before refreshing it. A clear trace or NOVIS extends it by 1500 ms. Each leg has 10000 ms to finish. On loss JKX seeks a visible replacement, excluding the failed point on the first attempt. A hostile portable shield reverses direction and suppresses item selection for 5000 ms. A native path rejection uses the inaccessible trail rule, with an independent 10000 ms acquisition delay. The two mover flags check 64 units down and refresh a 500 ms movement hold. Q4 remains responsible for collision and steering. The native policy fixture checks deadline equality, shield rejection, NOVIS and both mover polarities.

## FFA camping

Use the existing NetRadiant waypoint flags. Bit 2048 selects standing and 8192 selects crouching. The standing bit wins if both are set. A ranged bot with camping enabled and a valid nonzero previous point can camp on touch. Type 1 needs a retreat reason. Type 2 can camp without one. The native player command turns toward the previous point, holds within 64 units and requests crouch where applicable. A visible enemy, switching to melee, disabling `bot_camp`, expiry or respawn releases the hold. Rank-one healing requires an active camp without an enemy. JKX keeps Q4 input and movement execution.

The [bot harness](../../tools/tests/jkx_mp_bots.py) accepts `--route-fixture stand`, `crouch` or `blocked` for dedicated runs. It derives a temporary native entity string from the staged map, changes waypoint flags only in the isolated server profile and removes the file at shutdown. These cases are separate from regular Imperial Labs evidence. No authored geometry or map file changes.

## Jump classification

JK2MP LoadPathData runs CalculateJumpRoutes after resolving the chain. JumpRequirement preserves the 999 exclusion above 128 units from either neighbor. PassWayCheck tests it only for ascents over 64. A descending approach stays usable. Explicit editor ranks override automatic classification. The native converter already preserves numbered shortcut markers. CanForceJumpTo belongs to CalculatePaths when saving new editor links, outside runtime traversal.

## FFA hazard escape

GetNearestBadThing compares current distances in the native instance, with PVS and solid sight checks. Full range applies to deployed charges, thermals and flechette grenades. Other splash projectiles and enemy sentries compete at half the current best distance. Own rockets and own sentries are excluded. EscapeHazard suspends item goals, cancels camping and checks the opposite ordered neighbor before Q4 steering. Reverse holds last 500 to 1000 ms, with a further 4000 ms scan delay. The 1500 ms return gate is independent. Projectile retaliation and deliberate destruction of threats are separate combat work.

## FFA shield interception

WPOrgVisible and NearestVisible share TraceWaypoint. The Q4 field uses solid contents, so an owner hit requires tracing the remaining segment past that field. An ordinary obstruction behind it keeps the normal visibility deadline. Non-owner fields block acquisition and reverse active legs, clearing pending movement holds and suppressing goal selection for five seconds. The controlled field fixture tests interception separately from bot placement.

<!-- variants -->
## Decision ownership

See [ownership rules and totals](jkx-parity.md#decision-ownership). Follow each responsibility to its source and evidence. A dash indicates exclusion.

| Responsibility | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---|---|---|---|
| [bots.aim](jkx-parity.md#botsaim) | — | JKX | — | Unresolved |
| [bots.attachment](jkx-parity.md#botsattachment) | — | JKX | — | Unresolved |
| [bots.chat](jkx-parity.md#botschat) | — | JKX | — | Unresolved |
| [bots.dispatch](jkx-parity.md#botsdispatch) | — | JKX | — | Unresolved |
| [bots.duel](jkx-parity.md#botsduel) | — | JKX | — | Unresolved |
| [bots.equipment](jkx-parity.md#botsequipment) | — | JKX | — | Unresolved |
| [bots.fire](jkx-parity.md#botsfire) | — | JKX | — | Unresolved |
| [bots.frame](jkx-parity.md#botsframe) | — | Q4 | — | Unresolved |
| [bots.goal-items](jkx-parity.md#botsgoal-items) | — | JKX | — | Unresolved |
| [bots.idle](jkx-parity.md#botsidle) | — | Q4+JKX | — | Missing |
| [bots.join](jkx-parity.md#botsjoin) | — | fill Q4, roster JKX | — | Unresolved |
| [bots.jump](jkx-parity.md#botsjump) | — | JKX | — | Unresolved |
| [bots.nearest](jkx-parity.md#botsnearest) | — | JKX | — | Unresolved |
| [bots.perception](jkx-parity.md#botsperception) | — | JKX | — | Unresolved |
| [bots.progress](jkx-parity.md#botsprogress) | — | Q4+JKX | — | Unresolved |
| [bots.reset](jkx-parity.md#botsreset) | — | JKX | — | Unresolved |
| [bots.roster](jkx-parity.md#botsroster) | — | JKX | — | Unresolved |
| [bots.route-load](jkx-parity.md#botsroute-load) | — | JKX | — | Missing |
| [bots.senses](jkx-parity.md#botssenses) | — | Q4+JKX | — | Unresolved |
| [bots.shortcuts](jkx-parity.md#botsshortcuts) | — | JKX | — | Unresolved |
| [bots.trail](jkx-parity.md#botstrail) | — | JKX | — | Unresolved |
| [bots.weapon](jkx-parity.md#botsweapon) | — | JKX | — | Unresolved |

### Mixed decisions

- `bots.idle` JK2MP · extract — JKX ranks weighted waypoints. The SDK roam selector can choose a fallback when no route succeeds.
- `bots.progress` JK2MP · extract — JKX retains the final item, governs arrival and selects retreat points. SDK progress and give-up rules govern path replacement.
- `bots.senses` JK2MP · intentional — Q4 decides which noises enter bot memory. JKX filters them by range, age and concealment.

### Academy ownership planning

Unlisted applicable plans remain undecided. Forecasts add no coverage.

## Four-way source candidates

Exact leaf names from citations, entry points and four-way matches. Body compares retail tokens across populated columns only. The JKX column includes resident SDK definitions. A dash means no same-name hit. Read the ownership findings above for split functions. All candidates remain unresolved unless reviewed explicitly. See [mode findings](jkx-mp-parity.md).

| Function | JK2SP | JK2MP | JK3SP | JK3MP | JKX / SDK | Body |
|---|---|---|---|---|---|---|
| `AcceptBotCommand` | - | [ai_wpnav.c L2258](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L2258) | - | [ai_wpnav.c L3428](../../references/OpenJK/codemp/game/ai_wpnav.c#L3428) | - | different tokens |
| `AddBotToSpawnQueue` | - | [g_bot.c L649](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L649) | - | [g_bot.c L764](../../references/OpenJK/codemp/game/g_bot.c#L764) | - | different tokens |
| `AltFiring` | - | [ai_main.c L5284](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5284) | - | [ai_main.c L5537](../../references/OpenJK/codemp/game/ai_main.c#L5537) | - | same tokens |
| `AngleDifference` | - | [ai_main.c L415](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L415) | - | [ai_main.c L441](../../references/OpenJK/codemp/game/ai_main.c#L441) | - | same tokens |
| `B_Alloc` | - | [ai_util.c L25](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L25) | - | [ai_util.c L48](../../references/OpenJK/codemp/game/ai_util.c#L48) | - | different tokens |
| `B_CleanupAlloc` | - | [ai_util.c L142](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L142) | - | [ai_util.c L165](../../references/OpenJK/codemp/game/ai_util.c#L165) | - | different tokens |
| `B_Free` | - | [ai_util.c L82](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L82) | - | [ai_util.c L105](../../references/OpenJK/codemp/game/ai_util.c#L105) | - | different tokens |
| `B_InitAlloc` | - | [ai_util.c L133](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L133) | - | [ai_util.c L156](../../references/OpenJK/codemp/game/ai_util.c#L156) | - | same tokens |
| `B_TempAlloc` | - | [ai_util.c L14](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L14) | - | [ai_util.c L37](../../references/OpenJK/codemp/game/ai_util.c#L37) | - | same tokens |
| `B_TempFree` | - | [ai_util.c L19](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L19) | - | [ai_util.c L42](../../references/OpenJK/codemp/game/ai_util.c#L42) | - | same tokens |
| `BotAI` | - | [ai_main.c L671](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L671) | - | [ai_main.c L727](../../references/OpenJK/codemp/game/ai_main.c#L727) | - | different tokens |
| `BotAILoadMap` | - | [ai_main.c L940](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L940) | - | [ai_main.c L997](../../references/OpenJK/codemp/game/ai_main.c#L997) | - | same tokens |
| `BotAIRegularUpdate` | - | [ai_main.c L637](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L637) | - | [ai_main.c L693](../../references/OpenJK/codemp/game/ai_main.c#L693) | - | different tokens |
| `BotAISetup` | - | [ai_main.c L7005](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L7005) | - | [ai_main.c L7609](../../references/OpenJK/codemp/game/ai_main.c#L7609) | - | different tokens |
| `BotAISetupClient` | - | [ai_main.c L794](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L794) | - | [ai_main.c L850](../../references/OpenJK/codemp/game/ai_main.c#L850) | - | different tokens |
| `BotAIShutdown` | - | [ai_main.c L7047](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L7047) | - | [ai_main.c L7657](../../references/OpenJK/codemp/game/ai_main.c#L7657) | - | different tokens |
| `BotAIShutdownClient` | - | [ai_main.c L865](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L865) | - | [ai_main.c L922](../../references/OpenJK/codemp/game/ai_main.c#L922) | - | different tokens |
| `BotAIStartFrame` | - | [ai_main.c L6935](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L6935) | - | [ai_main.c L7526](../../references/OpenJK/codemp/game/ai_main.c#L7526) | - | different tokens |
| `BotAI_GetClientState` | - | [ai_main.c L341](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L341) | - | [ai_main.c L367](../../references/OpenJK/codemp/game/ai_main.c#L367) | - | same tokens |
| `BotAI_GetEntityState` | - | [ai_main.c L361](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L361) | - | [ai_main.c L387](../../references/OpenJK/codemp/game/ai_main.c#L387) | - | same tokens |
| `BotAI_GetSnapshotEntity` | - | [ai_main.c L378](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L378) | - | [ai_main.c L404](../../references/OpenJK/codemp/game/ai_main.c#L404) | - | different tokens |
| `BotAI_Print` | - | [ai_main.c L322](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L322) | - | [ai_main.c L348](../../references/OpenJK/codemp/game/ai_main.c#L348) | - | same tokens |
| `BotAimLeading` | - | [ai_main.c L4411](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4411) | - | [ai_main.c L4642](../../references/OpenJK/codemp/game/ai_main.c#L4642) | [Bot.cpp L101](../../src/game/jkx/jk2mp/ai/Bot.cpp#L101) | same tokens |
| `BotAimOffsetGoalAngles` | - | [ai_main.c L4490](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4490) | - | [ai_main.c L4722](../../references/OpenJK/codemp/game/ai_main.c#L4722) | - | same tokens |
| `BotCTFGuardDuty` | - | [ai_main.c L1341](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1341) | - | [ai_main.c L1457](../../references/OpenJK/codemp/game/ai_main.c#L1457) | - | different tokens |
| `BotCanHear` | - | [ai_main.c L1842](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1842) | - | [ai_main.c L1969](../../references/OpenJK/codemp/game/ai_main.c#L1969) | - | same tokens |
| `BotChangeViewAngle` | - | [ai_main.c L433](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L433) | - | [ai_main.c L459](../../references/OpenJK/codemp/game/ai_main.c#L459) | - | same tokens |
| `BotChangeViewAngles` | - | [ai_main.c L460](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L460) | - | [ai_main.c L486](../../references/OpenJK/codemp/game/ai_main.c#L486) | - | different tokens |
| `BotCheckDetPacks` | - | [ai_main.c L5503](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5503) | - | [ai_main.c L5761](../../references/OpenJK/codemp/game/ai_main.c#L5761) | - | same tokens |
| `BotDamageNotification` | - | [ai_main.c L1770](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1770) | - | [ai_main.c L1885](../../references/OpenJK/codemp/game/ai_main.c#L1885) | - | different tokens |
| `BotDeathNotify` | - | [ai_main.c L5176](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5176) | - | [ai_main.c L5425](../../references/OpenJK/codemp/game/ai_main.c#L5425) | [BotPersonality.cpp L138](../../src/game/jkx/jk2mp/ai/BotPersonality.cpp#L138) | same tokens |
| `BotDefendFlag` | - | [ai_main.c L2369](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2369) | - | [ai_main.c L2555](../../references/OpenJK/codemp/game/ai_main.c#L2555) | - | same tokens |
| `BotDoChat` | - | [ai_util.c L328](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L328) | - | [ai_util.c L348](../../references/OpenJK/codemp/game/ai_util.c#L348) | [BotPersonality.cpp L113](../../src/game/jkx/jk2mp/ai/BotPersonality.cpp#L113) | different tokens |
| `BotDoTeamplayAI` | - | [ai_main.c L3973](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3973) | - | [ai_main.c L4191](../../references/OpenJK/codemp/game/ai_main.c#L4191) | - | same tokens |
| `BotEntityInfo` | - | [ai_main.c L397](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L397) | - | [ai_main.c L423](../../references/OpenJK/codemp/game/ai_main.c#L423) | - | different tokens |
| `BotFallbackNavigation` | - | [ai_main.c L4826](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4826) | - | [ai_main.c L5064](../../references/OpenJK/codemp/game/ai_main.c#L5064) | - | different tokens |
| `BotGetEnemyFlag` | - | [ai_main.c L2402](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2402) | - | [ai_main.c L2589](../../references/OpenJK/codemp/game/ai_main.c#L2589) | - | same tokens |
| `BotGetFlagBack` | - | [ai_main.c L2435](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2435) | - | [ai_main.c L2623](../../references/OpenJK/codemp/game/ai_main.c#L2623) | - | same tokens |
| `BotGetFlagHome` | - | [ai_main.c L2563](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2563) | - | [ai_main.c L2754](../../references/OpenJK/codemp/game/ai_main.c#L2754) | - | same tokens |
| `BotGetWeaponRange` | - | [ai_main.c L2156](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2156) | - | [ai_main.c L2288](../../references/OpenJK/codemp/game/ai_main.c#L2288) | - | different tokens |
| `BotGuardFlagCarrier` | - | [ai_main.c L2499](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2499) | - | [ai_main.c L2689](../../references/OpenJK/codemp/game/ai_main.c#L2689) | - | same tokens |
| `BotHasAssociated` | - | [ai_main.c L3347](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3347) | - | [ai_main.c L3548](../../references/OpenJK/codemp/game/ai_main.c#L3548) | [BotRoute.cpp L140](../../src/game/jkx/jk2mp/BotRoute.cpp#L140) | same tokens |
| `BotInputToUserCommand` | - | [ai_main.c L512](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L512) | - | [ai_main.c L553](../../references/OpenJK/codemp/game/ai_main.c#L553) | - | different tokens |
| `BotIsAChickenWuss` | - | [ai_main.c L2191](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2191) | - | [ai_main.c L2325](../../references/OpenJK/codemp/game/ai_main.c#L2325) | [BotTactics.h L178](../../src/game/jkx/jk2mp/ai/BotTactics.h#L178) | different tokens |
| `BotLibSetup` | - | [be_interface.cpp L103](../../.tmp/references/Jedi-Outcast/CODE-mp/botlib/be_interface.cpp#L103) | - | [be_interface.cpp L125](../../references/OpenJK/codemp/botlib/be_interface.cpp#L125) | - | same tokens |
| `BotLovedOneDied` | - | [ai_main.c L5099](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5099) | - | [ai_main.c L5350](../../references/OpenJK/codemp/game/ai_main.c#L5350) | - | different tokens |
| `BotMindTricked` | - | [ai_main.c L269](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L269) | - | [ai_main.c L295](../../references/OpenJK/codemp/game/ai_main.c#L295) | - | same tokens |
| `BotOrder` | - | [ai_main.c L175](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L175) | - | [ai_main.c L201](../../references/OpenJK/codemp/game/ai_main.c#L201) | - | different tokens |
| `BotReplyGreetings` | - | [ai_main.c L5397](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5397) | - | [ai_main.c L5653](../../references/OpenJK/codemp/game/ai_main.c#L5653) | - | same tokens |
| `BotReportStatus` | - | [ai_main.c L159](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L159) | - | [ai_main.c L184](../../references/OpenJK/codemp/game/ai_main.c#L184) | - | different tokens |
| `BotResetState` | - | [ai_main.c L898](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L898) | - | [ai_main.c L955](../../references/OpenJK/codemp/game/ai_main.c#L955) | - | different tokens |
| `BotScanForLeader` | - | [ai_main.c L5365](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5365) | - | [ai_main.c L5620](../../references/OpenJK/codemp/game/ai_main.c#L5620) | - | same tokens |
| `BotScheduleBotThink` | - | [ai_main.c L753](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L753) | - | [ai_main.c L809](../../references/OpenJK/codemp/game/ai_main.c#L809) | - | same tokens |
| `BotSelectChoiceWeapon` | - | [ai_main.c L5001](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5001) | - | [ai_main.c L5251](../../references/OpenJK/codemp/game/ai_main.c#L5251) | - | same tokens |
| `BotSelectIdealWeapon` | - | [ai_main.c L4913](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4913) | - | [ai_main.c L5158](../../references/OpenJK/codemp/game/ai_main.c#L5158) | [BotCombat.cpp L81](../../src/game/jkx/jk2mp/ai/BotCombat.cpp#L81) | same tokens |
| `BotSelectMelee` | - | [ai_main.c L5038](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5038) | - | [ai_main.c L5289](../../references/OpenJK/codemp/game/ai_main.c#L5289) | - | same tokens |
| `BotSelectWeapon` | - | [ai_main.c L150](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L150) | - | [ai_main.c L174](../../references/OpenJK/codemp/game/ai_main.c#L174) | - | different tokens |
| `BotStraightTPOrderCheck` | - | [ai_main.c L121](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L121) | - | [ai_main.c L145](../../references/OpenJK/codemp/game/ai_main.c#L145) | - | same tokens |
| `BotSurfaceNear` | - | [ai_main.c L5600](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5600) | - | [ai_main.c L5868](../../references/OpenJK/codemp/game/ai_main.c#L5868) | - | different tokens |
| `BotTrace_Duck` | - | [ai_main.c L1602](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1602) | - | [ai_main.c L1726](../../references/OpenJK/codemp/game/ai_main.c#L1726) | - | different tokens |
| `BotTrace_Jump` | - | [ai_main.c L1539](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1539) | - | [ai_main.c L1662](../../references/OpenJK/codemp/game/ai_main.c#L1662) | - | different tokens |
| `BotTrace_Strafe` | - | [ai_main.c L1459](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1459) | - | [ai_main.c L1580](../../references/OpenJK/codemp/game/ai_main.c#L1580) | - | different tokens |
| `BotTryAnotherWeapon` | - | [ai_main.c L4869](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4869) | - | [ai_main.c L5107](../../references/OpenJK/codemp/game/ai_main.c#L5107) | - | different tokens |
| `BotUpdateInput` | - | [ai_main.c L608](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L608) | - | [ai_main.c L664](../../references/OpenJK/codemp/game/ai_main.c#L664) | - | different tokens |
| `BotUseInventoryItem` | - | [ai_main.c L5556](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5556) | - | [ai_main.c L5815](../../references/OpenJK/codemp/game/ai_main.c#L5815) | - | different tokens |
| `BotUtilizePersonality` | - | [ai_util.c L614](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L614) | - | [ai_util.c L634](../../references/OpenJK/codemp/game/ai_util.c#L634) | - | different tokens |
| `BotWaypointRender` | - | [ai_wpnav.c L218](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L218) | - | [ai_wpnav.c L243](../../references/OpenJK/codemp/game/ai_wpnav.c#L243) | - | different tokens |
| `BotWeaponBlockable` | - | [ai_main.c L5621](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5621) | - | [ai_main.c L5890](../../references/OpenJK/codemp/game/ai_main.c#L5890) | - | different tokens |
| `BotWeaponCanLead` | - | [ai_main.c L4375](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4375) | - | [ai_main.c L4618](../../references/OpenJK/codemp/game/ai_main.c#L4618) | [BotTactics.h L133](../../src/game/jkx/jk2mp/ai/BotTactics.h#L133) | different tokens |
| `BotWeaponSelectable` | - | [ai_main.c L4902](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4902) | - | [ai_main.c L5141](../../references/OpenJK/codemp/game/ai_main.c#L5141) | - | different tokens |
| `CTFFlagMovement` | - | [ai_main.c L5425](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5425) | - | [ai_main.c L5682](../../references/OpenJK/codemp/game/ai_main.c#L5682) | - | different tokens |
| `CTFTakesPriority` | - | [ai_main.c L2660](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2660) | - | [ai_main.c L2852](../../references/OpenJK/codemp/game/ai_main.c#L2852) | - | different tokens |
| `CalculateJumpRoutes` | - | [ai_wpnav.c L1584](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1584) | - | [ai_wpnav.c L1965](../../references/OpenJK/codemp/game/ai_wpnav.c#L1965) | - | same tokens |
| `CalculatePaths` | [g_navigator.cpp L848](../../references/OpenJK/codeJK2/game/g_navigator.cpp#L848) | [ai_wpnav.c L1261](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1261) | - | [ai_wpnav.c L1635](../../references/OpenJK/codemp/game/ai_wpnav.c#L1635) | - | different tokens |
| `CalculateSagaGoals` | - | [ai_wpnav.c L1366](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1366) | - | - | - | unresolved |
| `CalculateWeightGoals` | - | [ai_wpnav.c L1489](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1489) | - | [ai_wpnav.c L1870](../../references/OpenJK/codemp/game/ai_wpnav.c#L1870) | - | different tokens |
| `CanForceJumpTo` | - | [ai_wpnav.c L1187](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1187) | - | [ai_wpnav.c L1561](../../references/OpenJK/codemp/game/ai_wpnav.c#L1561) | - | different tokens |
| `CanGetToVector` | - | [ai_wpnav.c L712](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L712) | - | [ai_wpnav.c L829](../../references/OpenJK/codemp/game/ai_wpnav.c#L829) | - | different tokens |
| `CanGetToVectorTravel` | - | [ai_wpnav.c L726](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L726) | - | [ai_wpnav.c L844](../../references/OpenJK/codemp/game/ai_wpnav.c#L844), [ai_wpnav.c L900](../../references/OpenJK/codemp/game/ai_wpnav.c#L900) | - | ambiguous |
| `CheckForFriendInLOF` | - | [ai_main.c L5318](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5318) | - | [ai_main.c L5573](../../references/OpenJK/codemp/game/ai_main.c#L5573) | - | different tokens |
| `CheckForFunc` | - | [ai_main.c L1013](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1013) | - | [ai_main.c L1084](../../references/OpenJK/codemp/game/ai_main.c#L1084) | [BotRoute.cpp L252](../../src/game/jkx/jk2mp/BotRoute.cpp#L252) | different tokens |
| `CheckForShorterRoutes` | - | [ai_main.c L1179](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1179) | - | [ai_main.c L1294](../../references/OpenJK/codemp/game/ai_main.c#L1294) | [BotRoute.cpp L185](../../src/game/jkx/jk2mp/BotRoute.cpp#L185) | same tokens |
| `CombatBotAI` | - | [ai_main.c L4686](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4686) | - | [ai_main.c L4920](../../references/OpenJK/codemp/game/ai_main.c#L4920) | [Bot.cpp L111](../../src/game/jkx/jk2mp/ai/Bot.cpp#L111) | same tokens |
| `CommanderBotAI` | - | [ai_main.c L4080](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4080) | - | [ai_main.c L4300](../../references/OpenJK/codemp/game/ai_main.c#L4300) | - | different tokens |
| `CommanderBotCTFAI` | - | [ai_main.c L3743](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3743) | - | [ai_main.c L3959](../../references/OpenJK/codemp/game/ai_main.c#L3959) | - | same tokens |
| `CommanderBotSagaAI` | - | [ai_main.c L3908](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3908) | - | - | - | unresolved |
| `CommanderBotTeamplayAI` | - | [ai_main.c L3987](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3987) | - | [ai_main.c L4206](../../references/OpenJK/codemp/game/ai_main.c#L4206) | - | same tokens |
| `ConnectTrail` | - | [ai_wpnav.c L782](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L782) | - | [ai_wpnav.c L1016](../../references/OpenJK/codemp/game/ai_wpnav.c#L1016) | - | ambiguous |
| `CreateNewWP` | - | [ai_wpnav.c L365](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L365) | - | [ai_wpnav.c L390](../../references/OpenJK/codemp/game/ai_wpnav.c#L390) | - | different tokens |
| `CreateNewWP_FromObject` | - | [ai_wpnav.c L394](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L394) | - | [ai_wpnav.c L422](../../references/OpenJK/codemp/game/ai_wpnav.c#L422) | - | different tokens |
| `CreateNewWP_InTrail` | - | [ai_wpnav.c L543](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L543) | - | [ai_wpnav.c L578](../../references/OpenJK/codemp/game/ai_wpnav.c#L578) | - | different tokens |
| `DoorBlockingSection` | - | [ai_wpnav.c L1075](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1075) | - | [ai_wpnav.c L1435](../../references/OpenJK/codemp/game/ai_wpnav.c#L1435) | - | different tokens |
| `EntityVisibleBox` | - | [ai_main.c L2892](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2892) | - | [ai_main.c L3084](../../references/OpenJK/codemp/game/ai_main.c#L3084) | - | different tokens |
| `FlagObjects` | - | [ai_wpnav.c L1883](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1883) | - | [ai_wpnav.c L2265](../../references/OpenJK/codemp/game/ai_wpnav.c#L2265) | - | different tokens |
| `G_AddBot` | - | [g_bot.c L714](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L714) | - | [g_bot.c L826](../../references/OpenJK/codemp/game/g_bot.c#L826) | - | different tokens |
| `G_AddRandomBot` | - | [g_bot.c L372](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L372) | - | [g_bot.c L419](../../references/OpenJK/codemp/game/g_bot.c#L419) | - | different tokens |
| `G_BotConnect` | - | [g_bot.c L690](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L690) | - | [g_bot.c L803](../../references/OpenJK/codemp/game/g_bot.c#L803) | - | different tokens |
| `G_CheckBotSpawn` | - | [g_bot.c L620](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L620) | - | [g_bot.c L735](../../references/OpenJK/codemp/game/g_bot.c#L735) | - | different tokens |
| `G_CheckMinimumPlayers` | - | [g_bot.c L532](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L532) | - | [g_bot.c L607](../../references/OpenJK/codemp/game/g_bot.c#L607) | - | different tokens |
| `G_CountBotPlayers` | - | [g_bot.c L497](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L497) | - | [g_bot.c L563](../../references/OpenJK/codemp/game/g_bot.c#L563) | - | different tokens |
| `G_CountHumanPlayers` | - | [g_bot.c L471](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L471) | - | [g_bot.c L537](../../references/OpenJK/codemp/game/g_bot.c#L537) | - | different tokens |
| `G_DoesMapSupportGametype` | - | [g_bot.c L162](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L162) | - | [g_bot.c L177](../../references/OpenJK/codemp/game/g_bot.c#L177) | - | different tokens |
| `G_GetArenaInfoByMap` | - | [g_bot.c L329](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L329) | - | [g_bot.c L375](../../references/OpenJK/codemp/game/g_bot.c#L375) | - | different tokens |
| `G_GetBotInfoByName` | - | [g_bot.c L1144](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L1144) | - | [g_bot.c L1273](../../references/OpenJK/codemp/game/g_bot.c#L1273) | - | different tokens |
| `G_GetBotInfoByNumber` | - | [g_bot.c L1130](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L1130) | - | [g_bot.c L1260](../../references/OpenJK/codemp/game/g_bot.c#L1260) | - | different tokens |
| `G_GetMapTypeBits` | - | [g_bot.c L128](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L128) | - | [g_bot.c L132](../../references/OpenJK/codemp/game/g_bot.c#L132) | - | different tokens |
| `G_InitBots` | - | [g_bot.c L1167](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L1167) | - | [g_bot.c L1296](../../references/OpenJK/codemp/game/g_bot.c#L1296) | - | different tokens |
| `G_LoadArenas` | - | [g_bot.c L286](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L286) | - | [g_bot.c L305](../../references/OpenJK/codemp/game/g_bot.c#L305) | - | different tokens |
| `G_LoadArenasFromFile` | - | [g_bot.c L105](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L105) | - | [g_bot.c L109](../../references/OpenJK/codemp/game/g_bot.c#L109) | - | different tokens |
| `G_LoadBots` | - | [g_bot.c L1087](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L1087) | - | [g_bot.c L1219](../../references/OpenJK/codemp/game/g_bot.c#L1219) | - | different tokens |
| `G_LoadBotsFromFile` | - | [g_bot.c L1059](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L1059) | - | [g_bot.c L1191](../../references/OpenJK/codemp/game/g_bot.c#L1191) | - | different tokens |
| `G_ParseInfos` | - | [g_bot.c L49](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L49) | - | [g_bot.c L52](../../references/OpenJK/codemp/game/g_bot.c#L52) | - | different tokens |
| `G_RefreshNextMap` | - | [g_bot.c L207](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L207) | - | [g_bot.c L222](../../references/OpenJK/codemp/game/g_bot.c#L222) | - | different tokens |
| `G_RemoveQueuedBotBegin` | - | [g_bot.c L673](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L673) | - | [g_bot.c L787](../../references/OpenJK/codemp/game/g_bot.c#L787) | - | same tokens |
| `G_RemoveRandomBot` | - | [g_bot.c L442](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L442) | - | [g_bot.c L506](../../references/OpenJK/codemp/game/g_bot.c#L506) | - | different tokens |
| `G_SpawnBots` | - | [g_bot.c L1001](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L1001) | - | [g_bot.c L1137](../../references/OpenJK/codemp/game/g_bot.c#L1137) | - | different tokens |
| `G_TestLine` | - | [ai_wpnav.c L206](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L206) | - | [ai_wpnav.c L231](../../references/OpenJK/codemp/game/ai_wpnav.c#L231) | - | same tokens |
| `GetBestIdleGoal` | - | [ai_main.c L3403](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3403) | - | [ai_main.c L3607](../../references/OpenJK/codemp/game/ai_main.c#L3607) | [BotRoute.cpp L207](../../src/game/jkx/jk2mp/BotRoute.cpp#L207) | same tokens |
| `GetClosestSpawn` | - | [ai_wpnav.c L2182](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L2182) | - | [ai_wpnav.c L3352](../../references/OpenJK/codemp/game/ai_wpnav.c#L3352) | - | different tokens |
| `GetFlagStr` | - | [ai_wpnav.c L19](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L19) | - | [ai_wpnav.c L44](../../references/OpenJK/codemp/game/ai_wpnav.c#L44) | - | different tokens |
| `GetIdealDestination` | - | [ai_main.c L3467](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3467) | - | [ai_main.c L3673](../../references/OpenJK/codemp/game/ai_main.c#L3673) | [Bot.cpp L71](../../src/game/jkx/jk2mp/ai/Bot.cpp#L71) | different tokens |
| `GetLoveLevel` | - | [ai_main.c L5052](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5052) | - | [ai_main.c L5304](../../references/OpenJK/codemp/game/ai_main.c#L5304) | - | different tokens |
| `GetNearestBadThing` | - | [ai_main.c L2258](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2258) | - | [ai_main.c L2419](../../references/OpenJK/codemp/game/ai_main.c#L2419) | [BotRoute.cpp L389](../../src/game/jkx/jk2mp/BotRoute.cpp#L389) | different tokens |
| `GetNearestVisibleWP` | - | [ai_main.c L1045](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1045) | - | [ai_main.c L1135](../../references/OpenJK/codemp/game/ai_main.c#L1135) | - | different tokens |
| `GetNearestVisibleWPToItem` | - | [ai_wpnav.c L1448](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1448) | - | [ai_wpnav.c L1829](../../references/OpenJK/codemp/game/ai_wpnav.c#L1829) | - | different tokens |
| `GetNewFlagPoint` | - | [ai_main.c L2596](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2596) | - | [ai_main.c L2787](../../references/OpenJK/codemp/game/ai_main.c#L2787) | - | different tokens |
| `GetNextSpawnInIndex` | - | [ai_wpnav.c L2216](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L2216) | - | [ai_wpnav.c L3386](../../references/OpenJK/codemp/game/ai_wpnav.c#L3386) | - | different tokens |
| `GetObjectThatTargets` | - | [ai_wpnav.c L1347](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1347) | - | [ai_wpnav.c L1727](../../references/OpenJK/codemp/game/ai_wpnav.c#L1727) | - | same tokens |
| `GetPairedValue` | - | [ai_util.c L236](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L236) | - | [ai_util.c L256](../../references/OpenJK/codemp/game/ai_util.c#L256) | - | same tokens |
| `GetValueGroup` | - | [ai_util.c L160](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L160) | - | [ai_util.c L183](../../references/OpenJK/codemp/game/ai_util.c#L183) | - | different tokens |
| `InFieldOfVision` | - | [ai_main.c L1929](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1929) | - | [ai_main.c L2058](../../references/OpenJK/codemp/game/ai_main.c#L2058) | - | same tokens |
| `IsTeamplay` | - | [ai_main.c L326](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L326) | - | [ai_main.c L352](../../references/OpenJK/codemp/game/ai_main.c#L352) | - | different tokens |
| `JMTakesPriority` | - | [ai_main.c L3273](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3273) | - | [ai_main.c L3472](../../references/OpenJK/codemp/game/ai_main.c#L3472) | - | different tokens |
| `KeepAltFromFiring` | - | [ai_main.c L5301](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5301) | - | [ai_main.c L5555](../../references/OpenJK/codemp/game/ai_main.c#L5555) | - | same tokens |
| `KeepPrimFromFiring` | - | [ai_main.c L5267](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5267) | - | [ai_main.c L5519](../../references/OpenJK/codemp/game/ai_main.c#L5519) | - | same tokens |
| `LoadPathData` | - | [ai_wpnav.c L1638](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1638) | - | [ai_wpnav.c L2019](../../references/OpenJK/codemp/game/ai_wpnav.c#L2019) | [BotRoute.cpp L576](../../src/game/jkx/jk2mp/BotRoute.cpp#L576) | different tokens |
| `LoadPath_ThisLevel` | - | [ai_wpnav.c L2132](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L2132) | - | [ai_wpnav.c L3282](../../references/OpenJK/codemp/game/ai_wpnav.c#L3282) | - | different tokens |
| `MeleeCombatHandling` | - | [ai_main.c L4096](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4096) | - | [ai_main.c L4317](../../references/OpenJK/codemp/game/ai_main.c#L4317) | - | different tokens |
| `MoveTowardIdealAngles` | - | [ai_main.c L1448](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1448) | - | [ai_main.c L1567](../../references/OpenJK/codemp/game/ai_main.c#L1567) | - | same tokens |
| `NodeHere` | - | [ai_wpnav.c L688](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L688) | - | [ai_wpnav.c L805](../../references/OpenJK/codemp/game/ai_wpnav.c#L805) | - | same tokens |
| `NotWithinRange` | - | [ai_wpnav.c L673](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L673) | - | [ai_wpnav.c L790](../../references/OpenJK/codemp/game/ai_wpnav.c#L790) | - | same tokens |
| `NumBots` | - | [ai_main.c L406](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L406) | - | [ai_main.c L432](../../references/OpenJK/codemp/game/ai_main.c#L432) | [Bot.cpp L11294](../../src/game/bots/Bot.cpp#L11294) | same tokens |
| `OpposingEnds` | - | [ai_wpnav.c L1059](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1059) | - | [ai_wpnav.c L1419](../../references/OpenJK/codemp/game/ai_wpnav.c#L1419) | - | same tokens |
| `OrgVisible` | - | [ai_main.c L954](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L954) | - | [ai_main.c L1013](../../references/OpenJK/codemp/game/ai_main.c#L1013) | - | different tokens |
| `OrgVisibleBox` | - | [ai_main.c L999](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L999) | - | [ai_main.c L1060](../../references/OpenJK/codemp/game/ai_main.c#L1060) | - | different tokens |
| `OrgVisibleCurve` | - | [ai_wpnav.c L1164](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1164) | - | [ai_wpnav.c L1538](../../references/OpenJK/codemp/game/ai_wpnav.c#L1538) | - | different tokens |
| `ParseEmotionalAttachments` | - | [ai_util.c L517](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L517) | - | [ai_util.c L537](../../references/OpenJK/codemp/game/ai_util.c#L537) | - | same tokens |
| `PassLovedOneCheck` | - | [ai_main.c L1971](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1971) | - | [ai_main.c L2102](../../references/OpenJK/codemp/game/ai_main.c#L2102) | [BotPersonality.cpp L105](../../src/game/jkx/jk2mp/ai/BotPersonality.cpp#L105) | different tokens |
| `PassStandardEnemyChecks` | - | [ai_main.c L1652](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1652) | - | [ai_main.c L1777](../../references/OpenJK/codemp/game/ai_main.c#L1777) | - | different tokens |
| `PassWayCheck` | - | [ai_main.c L1089](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1089) | - | [ai_main.c L1188](../../references/OpenJK/codemp/game/ai_main.c#L1188) | [BotTactics.h L101](../../src/game/jkx/jk2mp/ai/BotTactics.h#L101) | different tokens |
| `PlayerIntroSound` | - | [g_bot.c L347](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L347) | - | [g_bot.c L393](../../references/OpenJK/codemp/game/g_bot.c#L393) | - | different tokens |
| `PlayersInGame` | - | [ai_main.c L768](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L768) | - | [ai_main.c L824](../../references/OpenJK/codemp/game/ai_main.c#L824) | - | same tokens |
| `PrimFiring` | - | [ai_main.c L5250](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5250) | - | [ai_main.c L5501](../../references/OpenJK/codemp/game/ai_main.c#L5501) | - | same tokens |
| `ReadChatGroups` | - | [ai_util.c L574](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L574) | - | [ai_util.c L594](../../references/OpenJK/codemp/game/ai_util.c#L594) | - | different tokens |
| `RemoveColorEscapeSequences` | - | [ai_main.c L649](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L649) | - | [ai_main.c L705](../../references/OpenJK/codemp/game/ai_main.c#L705) | - | different tokens |
| `RemoveWP` | - | [ai_wpnav.c L447](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L447) | - | [ai_wpnav.c L475](../../references/OpenJK/codemp/game/ai_wpnav.c#L475) | - | different tokens |
| `RemoveWP_InTrail` | - | [ai_wpnav.c L475](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L475) | - | [ai_wpnav.c L510](../../references/OpenJK/codemp/game/ai_wpnav.c#L510) | - | different tokens |
| `RepairPaths` | - | [ai_wpnav.c L1122](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1122) | - | [ai_wpnav.c L1482](../../references/OpenJK/codemp/game/ai_wpnav.c#L1482) | - | different tokens |
| `SaberCombatHandling` | - | [ai_main.c L4180](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4180) | - | [ai_main.c L4402](../../references/OpenJK/codemp/game/ai_main.c#L4402) | - | different tokens |
| `SagaTakesPriority` | - | [ai_main.c L3107](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3107) | - | - | - | unresolved |
| `Saga_CountDefenders` | - | [ai_main.c L3056](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3056) | - | - | - | unresolved |
| `Saga_CountTeammates` | - | [ai_main.c L3083](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3083) | - | - | - | unresolved |
| `Saga_DefendFromAttackers` | - | [ai_main.c L3009](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3009) | - | - | - | unresolved |
| `Saga_TargetClosestObjective` | - | [ai_main.c L2910](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2910) | - | - | - | unresolved |
| `SavePathData` | - | [ai_wpnav.c L2002](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L2002) | - | [ai_wpnav.c L2384](../../references/OpenJK/codemp/game/ai_wpnav.c#L2384) | - | different tokens |
| `ScanForEnemies` | - | [ai_main.c L2028](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2028) | - | [ai_main.c L2158](../../references/OpenJK/codemp/game/ai_main.c#L2158) | [BotCombat.cpp L10](../../src/game/jkx/jk2mp/ai/BotCombat.cpp#L10) | different tokens |
| `ShouldSecondaryFire` | - | [ai_main.c L4606](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4606) | - | [ai_main.c L4839](../../references/OpenJK/codemp/game/ai_main.c#L4839) | [BotTactics.h L156](../../src/game/jkx/jk2mp/ai/BotTactics.h#L156) | same tokens |
| `StandardBotAI` | - | [ai_main.c L5647](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5647) | - | [ai_main.c L5966](../../references/OpenJK/codemp/game/ai_main.c#L5966) | [Bot.cpp L135](../../src/game/jkx/jk2mp/ai/Bot.cpp#L135) | ambiguous |
| `StrafeTracing` | - | [ai_main.c L5202](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5202) | - | [ai_main.c L5452](../../references/OpenJK/codemp/game/ai_main.c#L5452) | - | different tokens |
| `Svcmd_AddBot_f` | - | [g_bot.c L907](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L907) | - | [g_bot.c L1043](../../references/OpenJK/codemp/game/g_bot.c#L1043) | - | different tokens |
| `Svcmd_BotList_f` | - | [g_bot.c L966](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L966) | - | [g_bot.c L1102](../../references/OpenJK/codemp/game/g_bot.c#L1102) | - | different tokens |
| `TeleportToWP` | - | [ai_wpnav.c L618](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L618) | - | [ai_wpnav.c L735](../../references/OpenJK/codemp/game/ai_wpnav.c#L735) | - | different tokens |
| `TotalTrailDistance` | - | [ai_main.c L1115](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1115) | - | [ai_main.c L1224](../../references/OpenJK/codemp/game/ai_main.c#L1224) | [BotRoute.cpp L171](../../src/game/jkx/jk2mp/BotRoute.cpp#L171) | different tokens |
| `TransferWPData` | - | [ai_wpnav.c L343](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L343) | - | [ai_wpnav.c L368](../../references/OpenJK/codemp/game/ai_wpnav.c#L368) | - | different tokens |
| `UpdateEventTracker` | - | [ai_main.c L1909](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1909) | - | [ai_main.c L2037](../../references/OpenJK/codemp/game/ai_main.c#L2037) | - | same tokens |
| `WPConstantRoutine` | - | [ai_main.c L1263](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1263) | - | [ai_main.c L1384](../../references/OpenJK/codemp/game/ai_main.c#L1384) | - | different tokens |
| `WPFlagsModify` | - | [ai_wpnav.c L662](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L662) | - | [ai_wpnav.c L779](../../references/OpenJK/codemp/game/ai_wpnav.c#L779) | - | different tokens |
| `WPOrgVisible` | - | [ai_main.c L968](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L968) | - | [ai_main.c L1028](../../references/OpenJK/codemp/game/ai_main.c#L1028) | [BotRoute.cpp L259](../../src/game/jkx/jk2mp/BotRoute.cpp#L259) | different tokens |
| `WPTouchRoutine` | - | [ai_main.c L1357](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1357) | - | [ai_main.c L1476](../../references/OpenJK/codemp/game/ai_main.c#L1476) | - | different tokens |
| `WaitingForNow` | - | [ai_main.c L2116](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2116) | - | [ai_main.c L2246](../../references/OpenJK/codemp/game/ai_main.c#L2246) | - | same tokens |
| `trap_Cvar_VariableValue` | - | [g_bot.c L35](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L35), [ui_syscalls.c L44](../../.tmp/references/Jedi-Outcast/CODE-mp/ui/ui_syscalls.c#L44) | [ui_syscalls.cpp L28](../../references/OpenJK/code/ui/ui_syscalls.cpp#L28) | [g_bot.c L40](../../references/OpenJK/codemp/game/g_bot.c#L40), [ui_syscalls.c L62](../../references/OpenJK/codemp/ui/ui_syscalls.c#L62) | - | ambiguous |
