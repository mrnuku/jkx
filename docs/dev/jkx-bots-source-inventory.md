# Bots and navigation

## Native population discovery

Both MP game trees use `BotAISetup`, `BotAIShutdown` and `NumBots`. The Q4 manager already provided [Init](../../src/game/bots/Bot.cpp "rvBotManager::Init"), [Shutdown](../../src/game/bots/Bot.cpp "rvBotManager::Shutdown") and [NumBots](../../src/game/bots/Bot.cpp "rvBotManager::NumBots") at `9453fe45b`. Game initialization and shutdown own the manager. Map shutdown separately resets routes. Counting active slots replaces the bot-state counter. This accounts for lifetime and counting only. Botlib cvars, tournament restart details and debug editing have no implied parity.

The server's [CheckMinPlayers](../../src/game/bots/Bot.cpp "rvBotManager::CheckMinPlayers") counts connected players and active bots directly. `G_CountBotPlayers` can also filter teams and count due queued spawns. [AddBot](../../src/game/bots/Bot.cpp "rvBotManager::AddBot") chooses a JKX profile and requests a native client slot immediately. Keep both paths attached to population and roster decisions. Outcast delegates removal to Q4's [PickBotToRemove](../../src/game/bots/Bot.cpp "rvBotManager::PickBotToRemove"), which ranks candidates instead of taking the first eligible slot. Academy explicitly bypasses it for `RemovalCandidateJK3`. Neither title receives new gameplay credit.

In both MP references `GetNearestVisibleWP` calls `OrgVisibleBox`. JKX [NearestVisible](../../src/game/jkx/mp/BotRoute.cpp "NearestVisible") checks range and PVS, then [TraceWaypoint](../../src/game/jkx/mp/BotRoute.cpp "TraceWaypoint") interprets Q4 sweeps, including portable shield ownership. This supports `bots.nearest`. Verify start-solid rejection and Academy's random-map point trace separately. The native sweep alone cannot establish those decisions.

## Current FFA evidence

See the [six dedicated trials and subsequent checks](jkx-mp-sourcemap.md#imperial-labs-ffa-trials-2026-12-13) for outcomes, build differences and open routes. See the [function review](../../tools/jkx/jk2mp_crosswalk.txt) for the current tactical ownership. The original baseline below predates the FFA implementation.

## Outcast MP bot dispatch

Scope is the server bot client. Neither campaign Jedi nor stormtrooper AI produces its commands. The client runs through the same [player definition selection](../../src/game/Player.cpp) as a human. The initial 179-definition audit missed the conditional dispatch. The refreshed index includes 180 game-side definitions excluding botlib. The rows below compare responsibilities, not a percentage of functions ported.

| JK2MP source | JKX owner or dependency | Baseline before waypoint import |
|---|---|---|
| [G_CheckMinimumPlayers](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L532), [G_AddBot](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_bot.c#L714) | [rvBotManager::CheckMinPlayers](../../src/game/bots/Bot.cpp), [AddBot](../../src/game/bots/Bot.cpp) | Native. Server fills slots and requires generated navigation. No Raven roster selection. |
| [BotAISetupClient](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L794), [BotUtilizePersonality](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L614), [BotDoChat](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_util.c#L328) | [rvBot::Init](../../src/game/bots/Bot.cpp), [BotCharacter](../../src/game/bots/BotCharacter.cpp) | Partial. Native character and skill. Raven personalities, attachments, chat groups and model selection missing. |
| [BotAIStartFrame](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L6935), [BotAI](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L671), [BotUpdateInput](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L608) | [rvBotManager::Think](../../src/game/bots/Bot.cpp) → [rvBot::Think](../../src/game/bots/Bot.cpp) | Native. Fills server usercmd slots each frame. Raven think scheduling and input smoothing differ. |
| [LoadPathData](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1638), [CalculateWeightGoals](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1489), [CalculateJumpRoutes](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_wpnav.c#L1584) | [EnsureNavMesh](../../src/game/bots/Bot.cpp) | Native collision graph. No authored trail, item association or Force-jump classification. Academy has its [own loader](../../references/OpenJK/codemp/game/ai_wpnav.c#L2019). |
| [GetBestIdleGoal](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L3403), [TotalTrailDistance](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1115), [CheckForShorterRoutes](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L1179) | [PickRoamGoal](../../src/game/bots/Bot.cpp) | Specialized. Native patrol costs and novelty omit Raven trail weights, one-way checks and shortcuts. Compare [Academy](../../references/OpenJK/codemp/game/ai_main.c#L3607) separately. |
| [StandardBotAI](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L5647), [ScanForEnemies](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L2028), [BotMindTricked](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L269) | [UpdateEnemy](../../src/game/bots/Bot.cpp) | Partial. Native perception. Mind Trick awareness, loved-one exclusions, Jedi Master, Saga and Raven squad orders unqualified. |
| [BotSelectIdealWeapon](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4913), [SaberCombatHandling](../../.tmp/references/Jedi-Outcast/CODE-mp/game/ai_main.c#L4180) | [UpdateWeapon](../../src/game/bots/Bot.cpp), [BotCombat](../../src/game/bots/BotCombat.cpp) | Missing Raven weapon weights, saber engagement and Force tactics. Executing a player command does not establish AI choice parity. |

### Imperial Labs baseline, 2026-12-13

Before importing routes, the staged dedicated server on `jk2/ffa_raven` generated 3,089 nodes and 21,092 links in one connected component. With `bot_minPlayers 2` Voss and Marsh joined at skill 3 and both changed position in authoritative movement samples. This establishes movement only. The retail archive contains a separate 214-point trail.

### Editable bot trail

Use the native scene command for fresh exports, for example `jkxQ3Convert --namespace jk2 scene "<source>/ffa_raven.bsp" 0 ffa_raven "<Outcast>/GameData/base" trim-lights 8 64 surface-lights group-points brush-world`. The [native reader](../../src/tools/q3converter/Q3Arena.cpp) imports the effective retail `botroutes/<arena>.wnt` during export. The converter refuses occupied scene outputs. NetRadiant owns subsequent edits.

For an already staged scene use [the bake helper](../../tools/build/bake_jk2_arena.py) with `python tools/build/bake_jk2_arena.py ffa_raven --q4 "<Quake 4>" --x <secondary-x>`. It only runs dmap and one bounce at surface light detail 3. It does not read retail archives, regenerate declarations or modify the map. Multiplayer bots generate their own navmesh.

In NetRadiant open `maps/jk2/ffa_raven.map` and select a green `bot_waypoint`. The point origin is Raven player height (24 units above the floor). Follow `target` for the main chain. To insert a point, redirect its predecessor to the new name and set the new point's target to the old successor. Leave the final target empty. Numbered targets are directed shortcuts. `forceJumpN` preserves an annotated link. Distances are derived from the edited coordinates. Set bit 65536 of `flags` and a positive `weight` for an idle destination.

Imperial Labs imported 214 points, 213 successive links, 282 directed shortcuts and ten weighted destinations. Level flags 3 disable looking ahead for view angles and suppress enemy selection during fallback in Raven. Storing those flags and shortcut links alone gives no behavior credit. [Native import checks](../../tools/tests/native/Q3RavenTextTest.cpp) cover links, malformed references and duplicate arena metadata. The map compiled with 507 interior leaves.

### First JK2MP idle destination implementation

[LoadPathData](../../src/game/jkx/mp/BotRoute.cpp) reads a single directed trail from map entities, rejecting broken links, duplicate predecessors, cycles and disconnected points. [GetNearestVisibleWP](../../src/game/jkx/mp/BotRoute.cpp) uses Raven's 800-unit search limit and native hull traces. Retail also checks PVS. [TotalTrailDistance](../../src/game/jkx/mp/BotRoute.cpp) sums adjacent distances subject to directional flags. [GetBestIdleGoal](../../src/game/jkx/mp/BotRoute.cpp) uses the four-in-ten random navigation branch for 5–15 seconds, goal flags, weights, first-best ties and whole 10,000-unit penalties. [PickRoamGoal](../../src/game/jkx/mp/BotRoute.cpp) requests a native path to the selected destination. The server falls through to ordinary patrol when there is no suitable destination or path.

At this first milestone the trail only scored goals. Later [ordered traversal](#ordered-traversal), [recovery](#blocked-trail-decisions) and [camping](#ffa-camping) added the persistent route cursor and deadlines. Q4 controls path corners and local steering. See [jump classification](#jump-classification) for the later load rule. No Academy policy is enabled.

## FFA decision ownership

Academy MP ai_main.c calls BotAI → StandardBotAI before BotUpdateInput → BotInputToUserCommand (7583–7597). [UsesArenaCommands](../../src/game/jkx/mp/ai/Bot.cpp "jkxBot::UsesArenaCommands") selects the shared JKX command loop instead of Q4 purchasing and combat for FFA. The bot retains native movement execution and server slot lifecycle. Academy BotSelectIdealWeapon tests primary energy, including zero for the pistol, retains the 700-unit thermal limit and switches at 300 units. The melee preference inherits WP_STUN_BATON in ai_util.c. Academy uses admitted player ranks, never the Outcast rank override. Route retention, Force and saber responses still need independent comparison. The [loopback fixture](../../tools/tests/jkx_mp_bots.py) checks all FFA2 waypoint imports and distinct sampled command frames per bot. Team coordination is outside this FFA decision.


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

## Four-way source candidates

Generate the [local source and ownership tables](jkx-sourcemap.md#reproduction) for this subsystem. Name matches require semantic review.

## Bot gait and stopping

2026-12-15. JK2MP bg_pmove.c PM_Footsteps returns on zero directional input, choosing idle only below 5 horizontal units/s. The JK3MP branch has the same threshold with additional slope, creature and equipment decisions. Both SP titles use command release for players. Bots submit ordinary player commands. [BodyLegClip](../../src/game/jkx/gamesys/PlayerAnimation.inl "idPlayer::BodyLegClip") keeps the last locomotion request during MP deceleration. Movement integration remains native. All 28 staged Outcast bot models inherit Kyle's corrected looping bindings.

[FFA Raven bot fixture](../../tools/tests/jkx_mp_bots.py) with --gait --seconds 17 --observe released input twice using bot_pause. TK-421 and Ugnaught produced 17 full-frame wraps, 28 coasting samples and two run-to-stance transitions on the server. The connected client recorded eight wraps, eight coasting samples and one transition after joining. At 11.061 units/s the observed bot still had RUN1, then STAND1 at 1.475 on the next tick. A separate 30-second two-bot run passed normal route and observer checks. JK3MP remains source-only.

## Academy multiplayer specialization

Academy CTFTakesPriority and CommanderBotCTFAI arbitrate team orders separately from FFA pickup goals. The retail archive has 20 WNT files. Siege ships NAV data but no WNT and skips automatic minimum-player population. Siege bot trials remain deferred.

## Academy arena import

The SP titles do not load multiplayer trails. JK2MP and JK3MP read ordered points and directed neighbor slots in LoadPathData. The shared native [reader](../../src/tools/q3converter/Q3Arena.cpp "ReadBotRoute") resolves Academy routes under botroutes/mp after the source BSP matches the retail bytes. The FFA3 conversion matched 555 points, 554 successive links and 1,555 ordered shortcut destinations against the original route. This checks import only. Server consumption, jump decisions and bot navigation remain unqualified.

Outcast regression at 226c3c4f9 used the 25-second FFA Raven server fixture. Desann and Jedi spawned, traversed 46 ordered legs, took two shortcuts and collected four pickups across 1,592 frames. No combat occurred during the sample.

## Academy bot roster

Neither campaign reads bots.txt. Both MP games load a roster before G_AddBot sends userinfo and BotAISetupClient calls BotUtilizePersonality. Academy retains both saber and color pairs alongside model and JKB data. Its installed assets1.pk3 contains 43 entries for 41 distinct models. Reborn Twin and Reborn Master share reborn_twin, and Mercenary and Lannik Racto share human_merc. No scripts/*.bot additions were found in assets0 through assets3.

[ExportBotRoster](../../src/tools/q3converter/Q3Convert.cpp "ExportBotRoster") shares the retail text reader and emits title-specific declarations. Academy uses underscored declaration keys for multiword names, preserving display names. Its sounds.cfg supplies a short directory, while Outcast supplies a relative path. The default Academy voice lookup checks sounds_default.cfg when sounds.cfg is absent. The native exporter shares each unique model once and keeps per-profile equipment and speech separate. The [staging helper](../../tools/build/stage_jk2_bots.py) accepts --title jk3 and checks declaration counts, both hilt/color pairs, voice coverage and animation bank identity. The Release build and native BSP and material fixtures passed. The initial conversion left team skins, connected clients and tactics open.

[SelectProfile](../../src/game/jkx/mp/ai/Bot.cpp "jkxBot::SelectProfile") owns the server's one-pass unused-name selection. The structural move preserves the exact Outcast candidate order, explicit name filter and one RandomInt draw per eligible candidate. Force rank application and relationships remain separate from admission.

[FillUserInfoJK3](../../src/game/jkx/mp/ai/Bot.cpp "jkxBot::FillUserInfoJK3") sets the two saber and color requests from G_AddBot and supplies the JKB forceinfo request used by WP_InitForcePowers. Players and bots use the same allocation limits. A bot from the previous title needs a new profile if its name no longer exists. rvBotManager retains slot ownership and JKX selects the roster, independently of native Q4 character selection. The harness option --academy checks the network definition, death voice and paired hilts by slot on FFA2. It does not qualify navigation or combat.

[StandardBotAI](../../src/game/jkx/mp/ai/Bot.cpp "jkxBot::StandardBotAI") now shares the command owner with BeginFrame. Both MP ai_main.c implementations schedule StandardBotAI every frame (BOT_THINK_TIME zero), scan, arbitrate inventory and submit intents to player execution. Neither SP NPC dispatcher uses this command loop. This extraction retains the existing Outcast order, random draws and deadlines. It does not enable Academy bot decisions or imply equivalent power, weapon or team policy.

The Academy human mercenary skin specifies head_cap_torso_off,*off. Retail rd-vanilla/tr_skin.cpp ignores a double-off binding and the GLM supplies no default shader. [ExportLimbMeshes](../../src/tools/q3converter/Q3SkeletalExport.inl "ExportLimbMeshes") now keeps the limb geometry and omits the expressly hidden cap. Missing shaders without a suppression directive remain errors. The native GLM fixture distinguishes both cases. This covers binding selection only, without evidence of in-match dismemberment.

The Academy stormpilot helmet in players.shader combines an opaque base, a source-alpha environment image and a lightingSpecular detail image. [PlanMaterial](../../src/tools/q3converter/Q3Material.cpp "PlanMaterial") preserves that order through Q4 cube reflection with source alpha and a textured native specular interaction. The staging helper follows all six cube faces. The native material fixture and generated helmet declaration verified both passes. [ExportBotBody](../../src/tools/q3converter/Q3Convert.cpp "ExportBotBody") enables Academy's existing actor material policy for its MP rigs, including Boba Fett's translucent right chest. Outcast keeps its existing policy. These are native approximations, without visual equivalence claims.

### Academy FFA command qualification
Both MP ai_main.c versions test a six-unit box 2,048 units along the bot view. PrimFiring and AltFiring treat release as the firing edge during a charge. [CheckForFriendInLOF](../../src/game/jkx/mp/ai/Bot.cpp "jkxBot::CheckForFriendInLOF") checks the first native solid hit after Academy bot intent and before movement. Friendly seats or protected roster friends withhold the shot. Held charges keep their trigger. A team ally at 50 health or less takes priority over replenishing Force at or below 50 when the caster has strictly more energy than the cost. Team eligibility, cooldown, resource use and target acceptance stay with the player. JK2MP dispatch is unchanged and campaign NPCs use independent obstruction checks. Native policy checks cover firing edges and aid thresholds. Live holds, interruptions at automatic charge expiry and friendly support remain unverified.


All four Raven spawn parsers treat a scalar angle as yaw (F_ANGLEHACK). Native Q4 reserves −1 and −2 for vertical orientation. [ExportArenaItems](../../src/tools/q3converter/Q3Convert.cpp "ExportArenaItems") normalizes only those two pickup values. The first FFA2 observer run showed large shield 18 at yaw 180 with zero vertical model offset, while shield 26 had the expected 7. A native scene refresh changed only one map line, from −1 to 359. The bot fixture checks orientation, pickup offsets, rotation rates and missing joints independently of its roster checks. Q4 declaration identifiers compare in lowercase while the model and voice paths retain their emitted spellings.

The two MP ai_main.c versions agree on GetBestIdleGoal, BotHasAssociated and BotSelectIdealWeapon. Neither SP title uses this population or command loop. [Think](../../src/game/bots/Bot.cpp "rvBotManager::Think") supplies one Q4 usercmd per active bot per server frame, with navigation and pause gates. Raven uses BOT_THINK_TIME zero and calls BotUpdateInput every frame. The initial run used Q4's two-second population polling, reserved a public slot and discounted spectators. Siege suppression is still required when that mode becomes available.

FFA2 loaded 1,707 points and 8,236 directed shortcuts. [GetBestIdleGoal](../../src/game/jkx/mp/BotRoute.cpp "GetBestIdleGoal") discounts one point per 10,000 units of reachable trail, checks possession, skips random navigation for camper type 2 and otherwise samples a 5–15 s deadline. Logs show routes 1129 → 978 and 581 → 253. [BotSelectIdealWeapon](../../src/game/jkx/mp/ai/BotCombat.cpp "jkxBotCombat::BotSelectIdealWeapon") uses owned slots and strict preference improvement, including the 700-unit thermal limit and 300-unit saber switch. The 500 ms JKX retry differs from Raven's virtual weapon guard.

[CombatBotAI](../../src/game/jkx/mp/ai/BotCombat.cpp "CombatBotAI") now checks alternate energy using the same FireRule as the player. Both MP ShouldSecondaryFire implementations compare ammo to altEnergyPerShot before checking charge release. At 299 units the Academy pistol can start and release on zero ammo while Outcast needs two. At 599 units the Academy repeater needs 15 bolts while Outcast needs eight. The native combat policy fixture checks these boundaries. Live alternate-fire timing and resource changes remain to be verified.

Staged FFA2, one bounce at maximum surface-light detail, 1,558 valid probes of 2,586. The native exporter and staging checks resolved 43 personalities, 41 distinct humanoid meshes, 408 voice samples and 1,950 files including declarations. The observer saw shield 18 at yaw 359 with a 7-unit offset. All nine stationary and seven rotating item types passed with no missing joint buffers.

Two 25-second FFA2 observer checks ran with [jkx_mp_bots.py](../../tools/tests/jkx_mp_bots.py). Explicit Alora and Boba Fett at zero latency matched both model and voice bindings and both hilt slots, with 66 command samples, four weighted goals and one pickup. No attack occurred. Automatic population at 100 ms latency, 15 ms jitter and 2% packet loss selected Swamptrooper, Lannik Racto, Chewbacca and Jan Ors. All four matched remotely. Across the server log, including startup, there were 117 command samples, six goals, four target changes and 15 distinct saber attack starts. Slot 1 acquired slot 3 at 6,032 ms, activated rank-two Lightning at 6,272 and ended it at 6,576 with 80 energy. Slot 3 cast Pull and both entered style 6 and 7 windups at 7,968. No ranged shot, death or chat occurred. Voice bindings were checked by name in muted sessions. The short runs do not establish full-match behavior.

The staged Outcast FFA Raven regression passed 1,587 sampled frames and 29 ordered legs with Lieutenant_Cabbel and Desann. Ten stationary and five rotating pickup types passed. Neither bot acquired a target during this short sample.

### Academy team targets

Both MP ai_main.c versions reject OnSameTeam in PassStandardEnemyChecks and ScanForEnemies before testing attachments. Both SP games instead use NPC hostility. [UsesArenaCommands](../../src/game/jkx/mp/ai/Bot.cpp "jkxBot::UsesArenaCommands") extends Academy bot commands to Team FFA. Q4 assigns teams and executes movement. [ScanForEnemies](../../src/game/jkx/mp/ai/BotCombat.cpp "jkxBotCombat::ScanForEnemies") excludes teammates before considering the previous target, visibility or sound. The ten-second search therefore cannot preserve an ally as an enemy. Outcast keeps its existing FFA dispatch. Raven's 128-unit switching margin is represented, but hidden-enemy danger time, obstruction by friends during firing and coordinated team orders need separate comparison.

FFA2 five-minute run on cabe35382 with a connected, stationary player, no impairment and skill 3 yielded nine pickups, 25 shot events and 14 saber starts. Alora killed Boba Fett at 171488 ms. He respawned in life 5 with weapon mask 4097 and 100 ammo. Her chat followed at 173424 ms. The longest stationary interval (44.6 seconds inside 72 units) matched a standing camp at waypoint 1419 from 37424 to 81766 ms. The later 241–243 travel deadlines expired successively before he reached 253. This is evidence for one encounter, not general route completion.

The 95-second Team FFA run on 93b1bb775 split Alora and Tavion against Boba Fett and Stormtrooper. All four positive target transitions crossed team boundaries. Tavion killed Boba Fett at 28480 ms and they reacquired at 97024 and 98400 ms. The observer saw all four profiles and pickup poses. Gameplay assertions passed but client teardown exceeded ten seconds and skipped server shutdown. The harness now signals both processes before waiting. A second five-minute FFA run (Stormtrooper and Jan Ors, 100 ms latency, 15 ms jitter, 2% loss) yielded 669 waypoint steps and six pickups without any acquisition. Their minimum separation after startup was 474.6 units, including 464.5 vertically. The longest stop was Jan's 9.6 seconds before waypoint 783 timed out.

Six staged FFA2 trials completed 300 seconds of server ticks each before the Duel bot changes. Each used named skill-three bots, a stationary connected player and the matching staged module. Network impairment applies to the human client, not the server's bot input. The impaired runs included 15 ms jitter and 2% loss. These counts include startup through shutdown, which can add events after the harness prints its summary.

| Bots | Latency ms | Pickups | Shot events | Distinct saber starts | Death notices | Chat |
|---|---:|---:|---:|---:|---:|---:|
| Alora, Boba Fett | 0 | 10 | 25 | 14 | 1 | 1 |
| Stormtrooper, Jan Ors | 100 | 6 | 0 | 0 | 0 | 0 |
| Tavion, Luke Skywalker | 150 | 7 | 0 | 9 | 1 | 0 |
| Alora, Boba Fett, Tavion, Stormtrooper | 0 | 18 | 339 | 36 | 7 | 4 |
| Swamptrooper, Lannik Racto, Chewbacca, Jan Ors | 100 | 8 | 147 | 42 | 3 | 0 |
| Chiss, Reborn Twin, Jedi, Noghri | 150 | 23 | 10 | 207 | 9 | 5 |

All six clients resolved the requested profiles and sampled the 16 pickup types without missing joint buffers. There were 5,500 command samples. These are periodic samples, not a count of simulated frames. Death notifications include the observing player, whom Luke killed at 239824 ms. Four-bot runs at 0 and 150 ms had no intervals over seven seconds inside 72 units. At 100 ms Lannik spent eleven seconds without a target near (-4401, 1452, -576). Chewbacca stalled for 27.5 seconds on top of the player. Frame 18000 places their feet 74.25 units apart vertically with overlapping horizontal bounds. Saber animations continued without resolving the overlap. Both movement failures remain open. No result here qualifies the later defense or friendly obstruction changes.

### Academy population decisions

Academy's active G_CheckMinimumPlayers in g_bot.c:607–649 precedes a commented team-specific implementation. It counts all connected clients, takes at most one action every ten seconds outside intermission, and searches spectator slots first. G_RemoveRandomBot walks in ascending order and skips followers. Outcast uses its own mode branches, and neither campaign supplies client slots. [CheckMinPlayers](../../src/game/bots/Bot.cpp "rvBotManager::CheckMinPlayers") keeps Outcast on its existing SDK schedule and applies the Academy policy through [BotPopulation.h](../../src/game/jkx/jk3mp/ai/BotPopulation.h). Native managed-match admission and private slot reservations remain. Q4 creates the bot immediately, without a separate pending spawn queue. The native combat policy fixture checks initial and recurring deadlines, intermission, first eligible slot and spectator exclusions. The later [Siege spawn pass](jkx-modes-source-inventory.md#siege-spawn-groups) excludes Academy Siege from automatic population, as in G_CheckMinimumPlayers. A native policy fixture checks suppression at the first eligible deadline. No live Siege bots were used.

### Academy flag destinations

Q4's [BotObjectiveFindFlag](../../src/game/bots/BotObjective.cpp "BotObjectiveFindFlag") exposes the authoritative live flag and permanent base separately to route callers. This extraction changes linkage only. Hidden bases remain reachable while a flag is carried. Both MP ai_main.c versions call CTFTakesPriority before general pursuit in GetIdealDestination. Both distinguish current and original flag points. Neither campaign has team flag bots.

The two MP CommanderBotCTFAI implementations alternate attackers and defenders, switching alternate attacking slots to retrieval when the opposing side has the flag. With both flags held, retrieval comes first. [Role selection](../../src/game/jkx/mp/ai/BotFlag.h) covers this order, escort assignments and the carrier's lone-retriever exception in deterministic fixtures. Academy enables these rules in GAME_CTF. Native Outcast CTF dispatch remains unchanged. JKX currently orders eligible team bots by client slot, without Raven's leader election, leader-last squad order or forced orders.

[CTFTakesPriority](../../src/game/jkx/mp/BotRoute.cpp "jkxBotRoute::CTFTakesPriority") lets hazard escape and camping retain ownership, then routes toward the nearest clear flag point or resamples a moving carrier every one to five seconds. The command owner can aim and attack while following the trail. Base roles preserve their prior destination inside 256 units. The initial pistol gathering window uses ordinary item search, with up to five seconds to continue a weighted goal. Exact gather fallback, dropped flag tracking, obstacle recovery and a full bot capture require qualification.

The first CTF1 trial on 08601acf2 associated blue with waypoint 0 and red with 103. Scanning in trail order attempted a sweep from red to blue, beyond Q4's 4096-unit bound. [FlagPoint](../../src/game/jkx/mp/BotRoute.cpp "FlagPoint") now tests nearest points first, retaining trail-order ties and dividing long bounds traces into native segments. The fixture rejects oversized translations. Separately, points 11 and 28 repeatedly expired while waiting for movers. The converted map lacked four start-open doors and two platforms, and the source-target aliases on its triggers were campaign-only.

### Academy Duel bot decisions

Academy's ai_main.c sets saber weight 13 after personality loading for Duel and Power Duel and bypasses emotional attachments in PassLovedOneCheck and death reactions. Outcast does this for GT_TOURNAMENT. SP companions do not occupy competitive seats. [UsesArenaCommands](../../src/game/jkx/mp/ai/Bot.cpp "jkxBot::UsesArenaCommands") enables Academy GAME_DUEL alone in addition to the prior arena modes. [BotSelectIdealWeapon](../../src/game/jkx/mp/ai/BotCombat.cpp "jkxBotCombat::BotSelectIdealWeapon") applies that weight during selection. [PassLovedOneCheck](../../src/game/jkx/mp/ai/BotPersonality.cpp "jkxBotPersonality::PassLovedOneCheck") allows rival roster friends to fight. The existing player team test still excludes paired allies.

StandardBotAI reaches SaberCombatHandling at up to 128 units in both references. JKX requests primary attacks inside that band and can request throws outside it, after reaction and Force checks. The initial command path lacked defensive holds, staff restrictions and stance tactics. Q4 owns client allocation and command submission. Server decisions and remote models can be checked with jkx_mp_bots.py --academy --duel or --power-duel --bots 3 on Duel8. On fa793db92 both 35-second samples kept the observer spectating and resolved every remote bot model. Tavion and Luke had 30 attack starts and one death. Kyle and Luke paired against 150-health Tavion had 33 starts and one death. Each test recorded six positive enemy selections without targeting spectators or paired allies. Neither establishes series rotation.

Both MP references cycle a single saber by opponent health (>75 with rank three, >40 with rank two or better, otherwise fast) and resample the strong preference after 3–15 seconds. Academy excludes paired stances and rejects a new staff throw, but may steer a saber already in flight beyond 300 units. The [Academy decisions](../../src/game/jkx/mp/ai/BotSaber.h) issue ordinary player requests. SP Jedi retain their own choice of styles. JK2MP remains on its previously qualified command path.

[SaberCombatHandlingJK3](../../src/game/jkx/mp/ai/Bot.cpp "SaberCombatHandling") compares floor support at both actors and a midpoint using native traces. Within 128 units on level support, defense switches at 500–2,000 ms intervals and suppresses primary fire against blockable weapons. Unequal support within 56 units cancels the hold. Native misses are unsupported. Side choice alternates every 500–1,800 ms, with native ledge checks still owning the final step. Policy fixtures cover health, style, blocking and throw boundaries. Special retreat windows, saber lock input, exact random sequencing and live timing remain open.

### Multiplayer mover traversal

Both MP StandardBotAI implementations check WPFLAG_WAITFORFUNC at the waypoint and later check WaitingForNow under the rider. SP has no multiplayer waypoint loop. On authored maps both MP implementations retain a visible waypoint for 1,500 ms and cap travel at 10 seconds. Academy’s 5,000 ms visibility and extra jump requests belong to randomly generated terrain. WaitingForNow withholds movement strictly inside 16 horizontal units when the full gap exceeds 100 and a mover is below the bot. The separate 64-unit noUseTime rule remains open.

On 223fe50fb the rebuilt CTF1 trial ran 145 seconds with four bots and a client. It recorded eight flag orders, four enemy selections, five pickups and 38 shots without oversized traces. No bot died. Of 234 waypoint drops, 142 came from slot 3 alternating between points 12 and 13 while standing at z 72.25. Slot 0 also dropped targets while rising. [UpdateDestination](../../src/game/jkx/mp/BotRoute.cpp "jkxBotRoute::UpdateDestination") evaluates the rider separately from the destination. [PickRoamGoal](../../src/game/jkx/mp/BotRoute.cpp "jkxBotRoute::PickRoamGoal") preserves the waypoint during waits. Departures within one native node search radius can take a direct walk leg from the mover only after Q4 validates the floor and hull. Graph routing still owns other travel. Boundary tests exercise strict horizontal and full-distance limits and absent support.

On fa793db92 the next 145-second CTF1 trial counted 358 ordered steps, seven enemy selections and 653 drops, including 517 alternating between 12 and 13 for slot 3. Point 11 was selected and dropped in a single frame at 31,136 ms. The newly selected point had not run its mover wait yet. The same wait is now evaluated before path lookup. Short boarding legs require the same native support proof as departures. A graph rejection while riding keeps the original sight and travel deadlines instead of resetting them by selecting another point. Imperial Labs passed the observer check on fa793db92 with closest goal distance 25.9 units for slot 0.

On 181eaa063 the same trial reduced drops from 653 to 40. Two bots died and 105 shots were accepted, but slot 3 stayed within 72 units for 69.6 seconds. NavMesh diagnosed a pain floor between the boarding point and the adjacent route node. [GatherHazards](../../src/game/bots/NavMesh.cpp "rvNavMesh::GatherHazards") treats positive blocking damage as a floor risk. For Academy only, [IsRouteLift](../../src/game/jkx/jk3mp/BotRoute.inl "jkxBotRoute::IsRouteLift") distinguishes an authored ride by two non-overlapping 64-unit WAITFORFUNC trace bands above the translated stops. This changes the navigation cost classification only. Native obstruction damage, flagged crushers, lethal volumes below moving floors and actual hazard triggers remain active. CTF1 expects doors 17, 204, 205 and 208 as ride surfaces. Doors 203 and 209 are crushers.

The 145-second CTF1 trial on 27cd66d3c classified all four lifts correctly but slot 3 spent 101.2 seconds near z 72.25. With [Academy MP brush travel](jkx-world-source-inventory.md#academy-multiplayer-lifts) restored on the same map, slot 3 boarded at 70.25, advanced from waypoint 11 to 10 at 22,496 ms and from 10 to 9 at 26,192 ms. The rider passed z 1,047 above the upper stop. Across four bots, no live sample sequence stayed within 72 units of its starting position for over four seconds. The run logged 263 ordered steps, 23 drops, 70 shots and one death. This qualifies the observed ride, leaving other route failures open.

## Academy team body selection

[SetupGameModelMP](../../src/game/jkx/mp/Character.inl "jkxMultiplayerPlayer::SetupGameModelMP") derives a bot's family from its networked entity definition. Server Spawn precedes team assignment. The initial Boba Fett model was red, then changed to blue on admission. The fixture checks the original identity and both hilts at spawn and separately requires the final color, voice and skeleton on both peers. FFA2 Team FFA with a connected observer over 45 simulated seconds verified red Alora and Tavion, blue Boba Fett and Stormtrooper, two enemy selections and 12 shots. No deaths occurred in that sample.

CTF1 with the same four bots passed the body checks at 55 seconds but failed the combat assertion. At 145 seconds the unchanged assertion passed with three enemy selections, 16 shots, three pickups and six flag orders. First engagement was at 66,160 ms. Slot 1 missed the 36 to 37 approach twice in the short run and timed out once at 47,792 ms in the long run before recovering at 52,608 ms. Route recovery remains separate from skin qualification.

## Arena route progress

Both MP versions of `StandardBotAI` use a 32-unit waypoint touch and call `BotTrace_Jump` to check a short obstruction before requesting a jump. Campaign NPCs have no equivalent client route. In [Think](../../src/game/bots/Bot.cpp "rvBot::Think") JKX replaces a local path at each new goal, while Q4 measures progress by corner index and remaining distance. On CTF1 the old path's 900 ms unstick window expired at 10,980 ms but Boba Fett reached point 30 at 10,864 ms and jumped on the next walking leg at 10,896 ms. A changed roam goal now starts its own progress sample. Replanning to the same point keeps the failure counter. Native traversal links, authored jumps and full 3D arrival distance are unchanged. Q4 recovery remains distinct from Raven's obstacle traces.

Two 65-second CTF1 four-bot observer trials counted 158 then one server jump starts and 171 then 298 ordered steps across the captured logs. Slot 1 traversed 36 through 37 in 1,008 ms after the change versus 4,192 ms and three recovery jumps in the instrumented baseline. Drops remained (11 then 12). These are separate live runs with different encounters. The regression checks the recovery deadline against the selected goal, independently of total jumps or combat outcomes. FFA Raven with two bots passed, including a 2.1-unit closest approach to goal 87.

## Academy bot decision reconciliation

Academy FFA reaches the shared MP bot command and route owners. A jk2mp source path alone cannot establish title exclusion. Neither SP companion path supplies match commands. The [FFA2 observations](#academy-ffa-command-qualification) include a life reset and subsequent kill chat. The [team run](#academy-team-body-selection) checks four selected identities after assignment.

| Decision | Authored Academy arenas | Current boundary |
|---|---|---|
| GetNearestVisibleWP | Below 800 units, in PVS and visible by box trace | [NearestVisible](../../src/game/jkx/mp/BotRoute.cpp "NearestVisible") applies the same bounds through Q4. Random terrain rules are separate. |
| TotalTrailDistance | Sum ordered edges, reject an opposing one-way flag | [Trail cost](../../src/game/jkx/mp/BotRoute.cpp "TotalTrailDistance") uses the same interval. The jump block inside the retail sum is disabled. PassWayCheck still runs. |
| CheckForShorterRoutes | Require a saving greater than 64 unless the current path is invalid | JKX also skips negative candidate lengths and a recently blocked point. These can change the next waypoint. |
| Goal and item selection | Find the closest visible point within 64 with less than 15 vertical separation | Visibility and possession checks exist for a subset of equipment. [UseInventoryItem](../../src/game/jkx/mp/ai/Bot.cpp "UseInventoryItem") checks 50 health for the ordinary medpac. Academy checks 75 for small and 50 for large. Bots can delay healing at 51 through 75. |
| Perception and aiming | BotCanHear considers event type and deadlines before visibility. BotAimLeading adjusts aim for motion. | The shared scanner uses native noise and a 500 ms window. Skill and lead affect commands. Event-specific retention and turn timing remain partial. |
| Life and personality | BotResetState, PassLovedOneCheck and BotDeathNotify separate tactical state from relationships. | OnSpawn resets commands and routing. Duel bypasses the loved-opponent filter. [BotDoChat](../../src/game/jkx/mp/ai/BotPersonality.cpp "jkxBotPersonality::BotDoChat") checks probability and substitutes names but lacks the retail language gate. Reused slots and chained revenge remain open. |

The historical FFA2 run on cabe35382 demonstrates a respawn and a chat line. It cannot establish the selection probability, every waypoint decision or Siege behavior.

### Bots join

**JK2MP** Q4 manager checks public capacity and minimum population before consuming commands. AddBot resolves an explicit name or samples unused profiles. Raven polls every ten seconds and balances team counts separately. Native two-second backoff and slot limits can change join times.

**JK3MP** Manager counts connections including spectators, skips intermission and Siege and prefers spectator removals. Ten-second polling survives. Unlike the Raven release, OpenJK and JKX allow zero humans before first spawn. A joining human can displace an extra bot. Native public slots still limit admission.

Block history shows Academy polling in 93b1bb775 and Siege exclusion in 517e36b5f. SP NPC population does not consult the MP server minimum.

### Bots frame

**JK2MP, JK3MP** Both BotAIStartFrame loops use BOT_THINK_TIME zero, accumulate elapsed time and submit connected commands in a second pass. OpenJK changes the trap interface. Q4 refreshes population and navigation before iterating live command slots. The native server supplies per-frame calls but can return without a command buffer. No equivalent residual scheduler or guarantee of a separate all-client submission pass.

The manager loop predates arena policy (22159d559). Do not attribute its scheduling to StandardBotAI.

### Bots dispatch

**JK2MP, JK3MP** Raven brackets decisions with delta-angle adjustment and converts delayed jumps and respawn buttons in BotUpdateInput. The native slot clears command edges first. Arena profile lookup gates StandardBotAI, friendly fire checks, camping and route selection before native steering. One command owner in Outcast FFA and Academy arena modes. No direct botlib input buffer. OpenJK normalizes projected Academy movement components differently from the release. Native steering does not establish identical command magnitudes.

Block history separates command edges (6cce1ca4d), Academy FFA (efaf91ff9), Duel (e39e22e0b) and shared decision execution (32e5ce342).

### Bots reset

**JK2MP, JK3MP** Raven preserves slot settings, entry time and navigation handles on map reset, then frees client state on shutdown. Q4 disconnect tears down the bot. Init clears personality references on reuse. OnSpawn resets commands and route. Death can retain dialogue and revenge while a new occupant clears them. A respawn is a different boundary from BotResetState on map load. Rejoin continuity remains unproven.

Shutdown includes inherited navigation cleanup (b42821814). The command reset came later in 6cce1ca4d.

### Bots roster

**JK2MP, JK3MP** Raven loads the bot list then binds a personality at client setup. Native import resolves the list and personality before play. AddBot selects a valid profile and the spawn path publishes userinfo. Unused-profile sampling and exact names share an owner. Academy requires a player definition and exports paired hilts, colors and Force choices. Authored data alone cannot verify skill curves or remote skin coverage.

Import history separates personality parsing (f589e822e), Academy team skins (243c23fb7) and loadout publication (bb1855eaf).

### Bots chat

**JK2MP, JK3MP** Imported chat groups feed death notifications. BotDoChat checks pending speech, chance and group availability before substitution. UpdateChat sends through the server only if combat has not resumed. Raven delays by 45 ms per character plus 1300–1500 ms. Both retail language checks (sp_language and se_language) and the response greeting chain are absent. Event delivery is only a comparison point for BotReplyGreetings.

### Bots attachment

**JK2MP, JK3MP** Enemy scans consult the personality before retaining opponents. A death can switch the revenge target or raise hatred to the profile threshold. Slot reuse clears stale references. Both retail games discount weak FFA bonds. Academy bypasses attachments for duel opponents. The fixed level-two test lacks the team-sensitive relationship branch. OpenJK changes the Academy mode lookup while keeping the duel exclusion.

The file remains under jk2mp but the Duel exception arrived with e39e22e0b. The decision is shared with a mode-specific exception.

### Bots route-load

**JK2MP, JK3MP** Both Raven loaders read waypoint files and resolve directed links. JKX imports those files once and reconstructs the chain from editable targets at server startup. The ordered chain and shortcut ranks survive conversion. An incomplete chain is cleared instead of being walked. OpenJK changes temporary buffer accounting and filesystem calls. No runtime WNT reader is required.

History separates the native importer (2553c3136) from Academy enabling shared route use (efaf91ff9). This judgment covers ordered points and directed edges on authored routes.

### Bots nearest

**JK2MP, JK3MP** Both releases tighten the current best range before tracing a 15 by 15 by 1 half-extent box. Native PVS precedes the sweep and recovery can skip the last rejected point. Ordinary searches start at 800 units. Shield ownership affects Q4 visibility. Academy random-map PVS exceptions do not generalize to these authored maps.

The tracing change in d52016705 explains why an owned field need not force reversal.

### Bots trail

**JK2MP, JK3MP** Idle selection and shortcut comparison sum distToNext from the lower index up to but excluding the upper index. A direction conflict returns minus one before summing that edge. Raven disables rank checks in this loop. JKX validates links separately. The valid authored-chain calculation agrees in both directions. Academy random-map exemptions and invalid array entries are outside this calculation.

The shared cost function predates Academy support (ccc001f65, 64c51cb33). OpenJK renames the random-map selector.

### Bots shortcuts

**JK2MP, JK3MP** On touch the ordered destination fixes direction. Compare neighbor costs after the switch delay. A strictly greater than 64 unit saving or an unreachable current route permits replacement if rank suffices. JKX skips negative neighbor costs and the avoided point before switching for three seconds. Raven compares the returned length directly, so an invalid negative length can pass its numeric test. Native path acceptance remains separate.

Review against CheckForShorterRoutes in both ai_main releases. OpenJK retains the comparison. Recovery was extended in 5b921bcd1.

### Bots progress

**JK2MP, JK3MP** Raven separates continuous travel, touch and fallback. JKX arbitrates pursuit and hazard escape before the ordered handoff. Wait state and visibility deadlines can hold or drop the leg before direction reversal. Duck requests last 100 ms. Touch can start a pickup wait, shortcut or next leg. A blocked leg can reverse direction. Native roaming and platform recovery replace the retail fallback search and do not prove equal paths.

Track hazards (1d447173f), mover alignment (fa793db92) and wait checks on handoff (181eaa063) separately. Academy marked lift handling arrived in 27cd66d3c.

### Bots jump

**JK2MP, JK3MP** Raven calculates rise against both neighboring points and checks direction and levitation during traversal. JKX computes a missing rank only after the ordered chain is known. Both releases replace each ordered rise tier above 128 with 999. Explicit editor ranks including zero survive. A rise up to 64 ignores rank after direction checks. Runtime graph generation and CanForceJumpTo geometry searches are absent. LoadPathData consumes supplied shortcuts instead.

The per-leg gate (f548ef5b1) predates ordered jump classification (e18a7357e). The shortcut import is a dependency boundary only.

### Bots goal-items

**JK2MP, JK3MP** CalculateWeightGoals associates item origins with a visible waypoint before idle scoring. JKX requires distance below 64 and vertical separation below 15, using authored positions independent of visual bobbing. Raven checks weapons, holdables, active powerups and an ammo threshold above ten. JKX also declines hidden or unsupported items and uses weapon reserves. Not all retail tags are represented.

History links static item association to 0fb5847c4 and inventory filtering to b6bee9ea6.

### Bots idle

**JK2MP, JK3MP** A type-two camper bypasses random navigation. Otherwise four of ten draws suspend goal scoring for a five to fifteen second interval. Eligible goals compete on weight less one point per full 10000 trail units. Strict improvement preserves earlier ties and unreachable trails are skipped. Q4 path selection and supported inventory still restrict the result. OpenJK retains the Academy scoring loop.

### Bots academy-ctf

**JK3MP** Raven assigns orders to squad members and treats humans as attackers. JKX counts same-instance slots and assigns alternating roles before ordinary pursuit. A carrier can retrieve when nobody else attacks. Moving carrier targets refresh after one to five seconds and static goals after half a second. A missing or directionally unreachable point declines priority. Client ordering cannot reproduce every commander assignment.

08601acf2 introduced Academy flag routing in the shared trail owner. The Outcast exclusion reflects the scope of this Academy outcome, despite the retail precedent.

### Bots perception

**JK2MP, JK3MP** Both scans reject allies and protected friends before choosing a visible candidate. JKX checks instance, spawn identity, active trick state and recent sound before PVS and visible aim point. Retained targets require a challenger more than 128 units closer. Raven checks a tricked noise source for proximity or very recent danger. JKX reduces hearing range but has no corresponding danger-time override. Jedi Master priority is outside the arena implementation.

Team exclusions reached the shared scan in 0698b2397. The file location under jk2mp does not limit this rule to Outcast.

### Bots senses

**JK2MP, JK3MP** Raven tracks events, footsteps and other sounds separately. Q4 refreshes world noise and records loudness per slot. JKX uses a 500 ms window at 256 or 512 units with quarter range under Mind Trick. JKX can remember a target for ten seconds without firing blindly. Native OnDamaged records an attacker on rvBot, but that is not the JKX targetId consumed by the arena scan. No equivalent transfer of Raven lastAttacked rights was found.

The native producer (22159d559) and attacker memory (ebc89d140) are separate from the arena selection decision. The OnDamaged link records that boundary only.

### Bots weapon

**JK2MP, JK3MP** Both Raven implementations rank usable owned weapons, limit thermal preference to an opponent below 700 units and reconsider saber choice either side of 300 units. JKX uses the profile weights and a fixed slot order before requesting an impulse. Strict greater-than scoring keeps the first tie. The ranged fallback checks actual inventory. Retail virtual selection state and native switch deadlines are distinct and unsupported weapons cannot win.

The e39e22e0b Duel change touches shared selection. It does not imply a separate Academy weapon preference table.

### Bots duel

**JK2MP** Raven tests the ground beneath both fighters and the intervening space before defense and strafing. Outcast arena commands arbitrate reaction and Force before close attack or ranged throw. The shared loop requests a strike within 128 or throws between 128 and 800 units. The Academy timed defense branch is inactive for Outcast. This does not reproduce Raven’s Outcast floor-dependent guard cycle.

**JK3MP** Academy probes support under both actors and the midpoint. Stance requests spare dual and staff. Defense toggles after 500–2000 ms on common support. Force can preempt attack and staff cannot initiate a throw. OpenJK groups the timer, kata and spin alternatives under the short-range enemy-saber check. The release allows some outside it. JKX checks a blockable weapon and timed guard instead, so neither expression is fully represented.

Shared command arbitration moved in 32e5ce342. Academy guard and style choices entered in 1a8d7ea07. Force competes at the caller, outside the retail saber routine.

### Bots aim

**JK2MP, JK3MP** Profile accuracy divided by skill gates velocity leading at eight or below. JKX samples pitch and yaw error every 500 ms, then caps turn rate by frame duration and writes angles relative to the player delta. Perfect aim zeroes the spread and revenge reduces it. Raven adds a minimum error when aiming by sound at a tricked opponent. JKX retains ordinary spread there. OpenJK changes the view trap without replacing this policy.

The shared aim path dates to 32e5ce342. Angular intent and native command encoding use different spaces.

### Bots fire

**JK2MP, JK3MP** After reaction and alignment, both titles check alternate cost and range. Held rockets release after five seconds or 750 ms of lock. The shared path encodes charge release through button state. Academy checks the lane before submission. Raven distinguishes held and releasing attacks. JKX implements selected alternates and uses a separate close rocket safety gate. Academy can veto fire across a friend, but explosive splash safety and every retail charge transition remain unproven.

History separates player-rule costs (b0efcf9c9) from Academy firing lanes and charge recognition (ff4632a53). OpenJK retains the secondary selection thresholds.

### Bots equipment

**JK2MP** Raven checks medpac, seeker, sentry and retreat shield. The JKX loop requests a single impulse after the use deadline. The 50-health threshold agrees. A visible retreat checks shield before seeker and sentry in JKX, reversing their priority when several items qualify.

**JK3MP** Academy checks the small medpac at 75 and the large one at 50 before seeker, sentry and shield. JKX requests one supported item through the shared command edge. A single 50-health gate delays small medpac use at 51–75 health. A visible retreat can consume a shield before seeker or sentry. OpenJK retains the two retail thresholds.

32e5ce342 consolidated the command producer. The shared implementation does not imply identical retail inventory policy.

## Server cadence and population leads

Both MP `ai_main.c` implementations set `BOT_THINK_TIME` to zero. `BotScheduleBotThink` distributes a zero residual across active slots. [Think](../../src/game/bots/Bot.cpp "rvBotManager::Think") supplies the inherited server frame at `9453fe45b`. The client command policy remains under `bots.frame`. The separate `BotWaypointRender` path requires edit mode and broadcasts debug markers. Neither SP tree schedules simulated multiplayer clients.

The manager calls [CheckMinPlayers](../../src/game/bots/Bot.cpp "rvBotManager::CheckMinPlayers") before the active bot loop. The inherited Outcast path skips human spectators, whereas Raven counts connected nonbots matching the requested team. Academy counts connections including spectators. Raven `d71d53e` clamps the human total to one in the caller, while OpenJK `260c59c2` and JKX allow an empty server. [SelectProfile](../../src/game/jkx/mp/ai/Bot.cpp "jkxBot::SelectProfile") samples valid unused names across all active slots. Retail `G_AddRandomBot` filters duplicates by requested team when supplied. Compare the same identity on opposing teams and first fill with zero humans.

`G_CheckBotSpawn` also starts due slots after polling. Client disconnect calls `G_RemoveQueuedBotBegin`. JKX allocates immediately through AddBot. Keep delayed entry proposed until a queued start followed by disconnect and slot reuse can be checked. A successful immediate join gives no evidence for that sequence.

## Route and threat leads

Both MP trees probe 64 units down for a `func_` entity. JKX [CheckForFunc](../../src/game/jkx/mp/BotRoute.cpp "CheckForFunc") tests Q4 mover types. Resolverator traced UpdateMoverWait and PickRoamGoal to that test. Exercise both wait flags on a moving lift and a nonmoving brush. [WPOrgVisible](../../src/game/jkx/mp/BotRoute.cpp "WPOrgVisible") uses the shared shield-aware sweep. Academy checks separate solid and player-solid masks and permits a teammate's field. JKX checks ownership in TraceWaypoint. Compare owner, teammate and hostile blockers.

Resolverator traced EscapeHazard to [GetNearestBadThing](../../src/game/jkx/mp/BotRoute.cpp "GetNearestBadThing"). Q4 provides PVS and collision. JKX ranks visible threats from an initial 800-unit search. Academy additionally handles friendly sentries, team rocket and charge exceptions and close projectile push requests. Check those independently of escape direction. Both retail enemy filters test connected, solid, damageable opponents, fallback flags and concealment. [ScanForEnemies](../../src/game/jkx/mp/ai/BotCombat.cpp "jkxBotCombat::ScanForEnemies") combines native match admission with JKX team, instance, relationship and trick checks. A successful acquisition leaves fallback and danger-time semantics unverified.

Both retail range helpers feed retreat and separation. Academy adds unarmed melee. [GetIdealDestination](../../src/game/jkx/mp/ai/Bot.cpp "GetIdealDestination") uses slot groups and retains a retreat deadline. Raven sets the calculation deadline before ordinary health and weapon tests. JKX starts its ten-second hold on a positive retreat. Academy also suppresses retreat against flag carriers and during Rage. Compare a healthy first check followed by a low-health tick and repeat while raging. Keep retreat as separate proposed scope.

## Objective priority leads

Resolverator traced [CTFTakesPriority](../../src/game/jkx/mp/BotRoute.cpp "jkxBotRoute::CTFTakesPriority") to rvBot::Think. The shared policy consumes native flag state, chooses a role, allows early weapon collection and refreshes the waypoint on changes. Compare Outcast attack, recovery and escort destinations independently of Academy. Both retail CTF and CTY defenders can satisfy the camper disposition test without retreat. JKX CampPose receives personality and retreat only. Test a normal camper defending a marked point with a ranged weapon while healthy.

Both MP `JMTakesPriority` paths direct nonmasters to the Master or dropped saber. Outcast Saga and Academy Siege each arbitrate objectives after initial weapon collection. Neither SP companion orders nor Q4 flag roles supply these objective identities. Keep the three proposals separate pending mode state, authored destinations and team-order tests. Siege automatic population remains suppressed. These are source findings only.

## Consolidated discovery scope

### Scope bots-delayed-entry

**Start queued bots at their deadlines and cancel disconnected slots** · `bots.delayed-entry`

Resolverator traces rvBotManager::AddBot from CheckMinPlayers and Cmd_AddBot_f. bots.join covers admission, but timing a later ClientBegin and removing stale starts change when occupied slots enter play.

- **JK2SP** · excluded · Outcast campaign NPC spawners never enqueue bot client slots.
- **JK2MP** · applies · BotAIStartFrame polls G_CheckBotSpawn after allocation. ClientDisconnect removes queued entries. `game/g_bot.c:G_CheckBotSpawn`, `game/g_bot.c:G_RemoveQueuedBotBegin`
- **JK3SP** · excluded · Academy campaign companions spawn as NPCs without a multiplayer ClientBegin queue.
- **JK3MP** · applies · G_CheckBotSpawn also checks pending ClientBegin after minimum-player polling, including manually queued bots. `game/g_bot.c:G_CheckBotSpawn`, `game/g_bot.c:G_RemoveQueuedBotBegin`

Discovery evidence in [server cadence and population leads](jkx-bots-source-inventory.md#server-cadence-and-population-leads).

### Scope bots-guard-camp

**Permit flag defenders to camp without retreating** · `bots.guard-camp`

Both ai_main implementations test guard duty at the camp waypoint. JKX CampPose receives retreat and personality but no defender role. bots.idle scores destinations before arrival.

- **JK2SP** · excluded · Outcast NPC combat points lack competitive flag roles.
- **JK2MP** · applies · BotCTFGuardDuty tests CTF or CTY and CTFSTATE_DEFENDER before the waypoint camp check. `game/ai_main.c:BotCTFGuardDuty`
- **JK3SP** · excluded · Academy SP sentries do not receive CTFSTATE_DEFENDER orders.
- **JK3MP** · applies · The CTFSTATE_DEFENDER exception in BotCTFGuardDuty still requires a camp flag and eligible camper. `game/ai_main.c:BotCTFGuardDuty`

Discovery evidence in [objective priority leads](jkx-bots-source-inventory.md#objective-priority-leads).

### Scope bots-master-pursuit

**Chase the Master or the unclaimed saber** · `bots.master-pursuit`

JMTakesPriority changes bot destinations after objective checks. modes.jedi-master manages possession and powers, not the pursuing bot goal.

- **JK2SP** · excluded · Outcast SP saber pickups have no competitive Master holder.
- **JK2MP** · applies · Outcast checks JMTakesPriority after Saga orders when no hazard has priority. `game/ai_main.c:JMTakesPriority`
- **JK3SP** · excluded · Academy campaign Jedi are NPC classes without GT_JEDIMASTER ownership.
- **JK3MP** · applies · Academy checks JMTakesPriority after Siege goals and selects the holder or saber destination. `game/ai_main.c:JMTakesPriority`

Discovery evidence in [objective priority leads](jkx-bots-source-inventory.md#objective-priority-leads).

### Scope bots-outcast-ctf

**Prioritize Outcast flag assignments against combat** · `bots.outcast-ctf`

Outcast CTFTakesPriority chooses an AI goal before ordinary routing. bots.academy-ctf explicitly scopes its commander and priority outcomes to Academy. modes.ctf handles actual flag events.

- **JK2SP** · excluded · Outcast SP allies lack competitive flag assignments.
- **JK2MP** · applies · CTFTakesPriority consumes flag locations and role state to redirect the Outcast bot before ordinary objectives. `game/ai_main.c:CTFTakesPriority`
- **JK3SP** · excluded · Academy SP follow orders have no flag-carrier role.
- **JK3MP** · excluded · Academy CTFTakesPriority and CommanderBotCTFAI are already scoped to bots.academy-ctf.

Discovery evidence in [objective priority leads](jkx-bots-source-inventory.md#objective-priority-leads).

### Scope bots-retreat

**Select and hold a retreat destination under threat** · `bots.retreat`

JKX BotIsAChickenWuss and RetreatToItem affect route choice and camping. bots.progress handles reaching or losing the selected route. Hold result 2 suppresses direction oscillation.

- **JK2SP** · excluded · Outcast NPC fleeing does not use a bot waypoint retreat deadline.
- **JK2MP** · applies · Outcast checks the map veto, Master exception, hold deadline, health and weapon range. `game/ai_main.c:BotIsAChickenWuss`
- **JK3SP** · excluded · Academy NPC escape scoring runs outside BotIsAChickenWuss.
- **JK3MP** · applies · Academy adds the carrier and active Rage vetoes to BotIsAChickenWuss before normal retreat. `game/ai_main.c:BotIsAChickenWuss`

Discovery evidence in [route and threat leads](jkx-bots-source-inventory.md#route-and-threat-leads).

### Scope bots-saga-orders

**Assign Outcast Saga attack and defense goals** · `bots.saga-orders`

SagaTakesPriority permits an early Bryar weapon search before choosing Saga objectives. bots.goal-items only associates items with waypoints. The source branch does not establish available Saga maps.

- **JK2SP** · excluded · Outcast scripted objectives have no GT_SAGA bot orders.
- **JK2MP** · applies · GT_SAGA permits SagaTakesPriority before Jedi Master and ordinary destination checks. `game/ai_main.c:SagaTakesPriority`
- **JK3SP** · excluded · Academy campaign progression lacks Saga waypoint roles.
- **JK3MP** · excluded · Academy substitutes GT_SIEGE objectives via SiegeTakesPriority.

Discovery evidence in [objective priority leads](jkx-bots-source-inventory.md#objective-priority-leads).

### Scope bots-siege-orders

**Assign Academy Siege attack and defense goals** · `bots.siege-orders`

SiegeTakesPriority changes bot objectives after initial weapon gathering. modes.siege-round decides round progress. Disabled automatic population and absent retail routes constrain qualification.

- **JK2SP** · excluded · Outcast campaign objectives do not use Siege teams.
- **JK2MP** · excluded · Outcast uses GT_SAGA objective flags in SagaTakesPriority.
- **JK3SP** · excluded · Academy campaign mission targets bypass SiegeTakesPriority.
- **JK3MP** · applies · GT_SIEGE allows SiegeTakesPriority in the destination pass even though automatic bot population is suppressed. `game/ai_main.c:SiegeTakesPriority`

Discovery evidence in [objective priority leads](jkx-bots-source-inventory.md#objective-priority-leads).

## Reverse discovery of route and command ownership

In [UsesArenaCommands](../../src/game/jkx/mp/ai/Bot.cpp "jkxBot::UsesArenaCommands"), TDM, CTF and Duel require JK3MP. The adjacent UsesRoutes permits JK2MP route loading. In rvBot::Think the arena command gate precedes CTFTakesPriority, so finding flag points in a loaded route cannot establish Outcast CTF tactics. The JK3MP FlagPoint review applies only to Academy. Check an Outcast carrier and a dropped flag through actual commands before qualifying bots.outcast-ctf. The [reverse register](../../tools/jkx/sourcemap-db/) records per-function history and callers, including the shared retreat checks. This is source evidence.

## JKX reverse scope

### Reverse bots-camp-hold

**Hold an occupied camp waypoint until interrupted** · `bots.camp-hold`

UpdateCamp and its pose and deadline helpers govern the stationary hold after arrival. bots.idle scores destinations and bots.guard-camp covers the missing flag-defender exception.

- **JK2SP** · excluded · Outcast campaign sentries do not enter a client bot waypoint camp.
- **JK2MP** · applies · WPTouchRoutine sets wpCamping and StandardBotAI faces the previous point during the hold. `game/ai_main.c:WPTouchRoutine`, `game/ai_main.c:StandardBotAI`
- **JK3SP** · excluded · Academy NPC combat points lack bot camper personalities and trail index checks.
- **JK3MP** · applies · Academy also checks the previous point and weapon at arrival, then updates or abandons the current camp. `game/ai_main.c:WPTouchRoutine`, `game/ai_main.c:StandardBotAI`

JKX caller evidence in `reverseDiscovery` under `bots.camp-hold` covers `jk2mp`, `jk3mp`.

### Reverse bots-team-aid

**Choose team healing or Force support for a friendly in the firing line** · `bots.team-aid`

CheckForFriendInLOF delegates to BotTeamPowerJK3. Aid selection precedes the server recipient and payment decisions of force.team-heal and force.team-energy.

- **JK2SP** · excluded · Outcast allies use NPC behavior rather than client bot team commands.
- **JK2MP** · applies · StandardBotAI tests low friendly health before low energy. The JKX caller currently gates aid to Academy. `game/ai_main.c:StandardBotAI`, `game/ai_main.c:CheckForFriendInLOF`
- **JK3SP** · excluded · Academy companion assistance has no team bot line-of-fire command.
- **JK3MP** · applies · StandardBotAI considers a teammate at 50 or less and requires more than the power cost. `game/ai_main.c:StandardBotAI`, `game/ai_main.c:CheckForFriendInLOF`

JKX caller evidence in `reverseDiscovery` under `bots.team-aid` covers `jk3mp`.

## Retail-first discovery

### Retail first botlib

Separate bot library services from the tactical choices that feed player commands. Native navigation alone establishes no personality, targeting or chat policy.

- new `bots.library-lifetime` · JK2MP × 2, JK3MP × 2 · `AAS_DumpBSPData`, `AAS_FreeBSPEntities`. AAS_Shutdown releases cached BSP entities. This is level cleanup rather than trail selection.
- excluded · JK2MP × 19, JK3MP × 19 · `AAS_BSPEntityInRange`, `AAS_NextBSPEntity`, `PrintContents`. Q3 botlib BSP epair, leaf and collision access serves the AAS map import. Neither game calls BotLibLoadMap to populate this database for StandardBotAI.
- excluded · JK2MP × 28, JK3MP × 28 · `AAS_AddTeleporterPortals@1`, `AAS_FloodCluster_r`, `AAS_UpdatePortal`. AAS_InitClustering constructs connected clusters and portal boundaries for Q3 AAS files. Raven clients follow ordered waypoints without invoking the BotLibLoadMap import.
- excluded · JK2MP × 19, JK3MP × 19 · `AAS_ClearShownDebugLines`, `AAS_PermanentLine`, `AAS_ShowReachableAreas`. BotExportTest renders diagnostic areas, reach links and debug polygons. StandardBotAI never uses these primitives to navigate.
- new `bots.library-lifetime` · JK2MP × 2, JK3MP × 2 · `AAS_EntityInfo`, `AAS_InvalidateEntities`. AAS_Setup invalidates reserved entity slots and BotEntityInfo wraps their exported query. The query alone does not prove a live tactical consumer.
- excluded · JK2MP × 13, JK3MP × 13 · `AAS_BestReachableEntityArea`, `AAS_EntityType`, `AAS_UpdateEntity`. Updating and enumerating Q3 AAS entity links depends on BotLibUpdateEntity. No active MP game invocation supplies this table to Raven navigation.
- new `bots.library-lifetime` · JK2MP × 1, JK3MP × 1 · `AAS_DumpAASData`. AAS_Shutdown releases the optional navigation file lumps.
- excluded · JK2MP × 7, JK3MP × 7 · `AAS_DData`, `AAS_LoadAASLump`, `AAS_WriteAASLump`. Endian conversion and lump I/O serve Q3 AAS file import and export. The selected MP game code loads waypoint trails instead.
- new `bots.library-lifetime` · JK2MP × 3, JK3MP × 3 · `AAS_Error`, `AAS_Setup`, `AAS_Shutdown`. Export_BotLibSetup initializes botlib slot capacity and shutdown releases the allocated world. This is lifetime infrastructure only.
- excluded · JK2MP × 14, JK3MP × 9 · `AAS_ContinueInit`, `AAS_ModelFromIndex`, `AAS_UpdateStringIndexes`. Optional AAS map startup, indexing and frame continuation rely on BotLibLoadMap or BotLibStartFrame. Neither MP game submits these from BotAIStartFrame.
- excluded · JK2MP × 19, JK3MP × 18 · `AAS_Accelerate`, `AAS_HorizontalVelocityForJump`, `AAS_WeaponJumpZVelocity`. AAS_PredictClientMovement simulates bbox travel and special jumps for botlib reachability. MP bot steering instead constructs EA commands for player movement.
- excluded · JK2MP × 8, JK3MP × 8 · `AAS_KeepEdge`, `AAS_OptimizeArea`, `AAS_OptimizeStore`. AAS_Optimize prunes faces and edges for an AAS file rewrite. Raven waypoint loading does not generate Q3 AAS files.
- excluded · JK2MP × 53, JK3MP × 53 · `AAS_AllocReachability`, `AAS_FreeReachability`, `VectorMiddle`. AAS_InitReachability generates Q3 area links and special traversal flags from imported geometry. MP waypoint neighbors come from .wnt data or Raven path construction.
- new `bots.library-lifetime` · JK2MP × 5, JK3MP × 5 · `AAS_FreeAllClusterAreaCache`, `AAS_FreeOldestCache`, `AAS_FreeRoutingCaches`. Routing cache disposal supports AAS_Shutdown even when no goal lookup occurs.
- excluded · JK2MP × 46, JK3MP × 46 · `AAS_AllocRoutingCache`, `AAS_InitRoutingUpdate`, `DistancePointToLine`. Q3 portal routing uses area costs, reversed edges and optional cache files. The MP game dispatch contains no AAS route requests and does not run BotLibLoadMap.
- new `bots.library-lifetime` · JK2MP × 1, JK3MP × 1 · `AAS_ShutdownAlternativeRouting`. AAS_Shutdown disposes alternate-route working memory.
- excluded · JK2MP × 3, JK3MP × 3 · `AAS_AltRoutingFloodCluster_r`, `AAS_AlternativeRouteGoals`, `AAS_InitAlternativeRouting`. Alternative routing floods AAS clusters for detours. Neither MP game requests AAS_AlternativeRouteGoals from its waypoint search.
- new `bots.library-lifetime` · JK2MP × 2, JK3MP × 2 · `AAS_FreeAASLinkHeap`, `AAS_FreeAASLinkedEntities`. The AAS shutdown path releases entity link storage before clearing the world.
- excluded · JK2MP × 26, JK3MP × 26 · `AAS_AASLinkEntity`, `AAS_InitAASLinkedEntities`, `AAS_UnlinkFromAreas`. Point, hull and entity sampling traverse the optional Q3 AAS tree. No Raven map import or movement request establishes that tree for MP bots.
- excluded · JK2MP × 19, JK3MP × 19 · `BotCharacterFromHandle`, `BotLoadCharacter`, `CheckCharacteristicIndex`. Botlib numeric character characteristics and skill interpolation have no BotLoadCharacter game caller. Raven reads .jkb personality groups instead.
- excluded · JK2MP × 60, JK3MP × 60 · `AllocConsoleMessage`, `BotLoadMatchTemplates`, `UnifyWhiteSpaces`. BotSetupChatAI is disabled in Export_BotLibSetup. Chat templates, match queues and synonym expansion belong to that unused subsystem. Raven emits selected .jkb chat with EA_Say.
- excluded · JK2MP × 2, JK3MP × 2 · `GeneticParentsAndChildSelection`, `GeneticSelection`. Genetic parent selection has no game-side training or interbreeding request in either MP tree.
- supporting `bots.reset` · JK2MP × 6, JK3MP × 6 · `BotAllocGoalState`, `BotGoalStateFromHandle`, `BotResetGoalState`. BotAISetupClient allocates a goal handle, BotResetState clears avoidance and BotAIShutdownClient frees it. This does not imply use of fuzzy goal selection.
- excluded · JK2MP × 37, JK3MP × 37 · `AddLevelItemToList`, `BotInitLevelItems`, `RemoveLevelItemFromList`. BotSetupGoalAI is disabled and the isolated BotAIRegularUpdate wrapper has no call site. Raven item association and idle goals bypass botlib item lists, avoid stacks and fuzzy goal choice.
- supporting `bots.reset` · JK2MP × 5, JK3MP × 5 · `BotAllocMoveState`, `BotMoveStateFromHandle`, `BotResetMoveState`. Raven creates, resets and releases the client movement handle even though actual steering uses elementary actions.
- excluded · JK2MP × 62, JK3MP × 61 · `AngleDiff`, `BotReachabilityTime`, `VectorDistanceSquared`. BotSetupMoveAI is disabled and there is no BotMoveToGoal game call. Reach avoidance, mover boarding and BotTravel primitives belong to that unused Q3 planner.
- supporting `bots.reset` · JK2MP × 5, JK3MP × 5 · `BotAllocWeaponState`, `BotFreeWeaponWeights`, `BotWeaponStateFromHandle`. BotAISetupClient, BotResetState and shutdown manage an allocated weapon handle separately from the .jkb preference table.
- excluded · JK2MP × 9, JK3MP × 9 · `BotChooseBestFightWeapon`, `BotShutdownWeaponAI`, `WeaponWeightIndex`. BotSetupWeaponAI is disabled and game code never calls BotChooseBestFightWeapon. Raven weapon priorities use its own bot state.
- excluded · JK2MP × 24, JK3MP × 24 · `BotShutdownWeights`, `InterbreedWeightConfigs`, `WriteWeightConfig`. Reading, evaluating and evolving fuzzy weights requires Q3 item or weapon weight configuration. Raven initializes neither weight consumer.
- supporting `bots.chat` · JK2MP × 2, JK3MP × 2 · `EA_Say`, `EA_SayTeam`. EA_Say and EA_SayTeam send the prepared bot line through server client commands.
- supporting `bots.frame` · JK2MP × 4, JK3MP × 4 · `EA_GetInput`, `EA_ResetInput`, `EA_Setup`, `EA_Shutdown`. EA buffers per-client intent and exports a reset and read boundary for BotUpdateInput.
- supporting `bots.frame` · JK2MP × 13, JK3MP × 13 · `EA_Alt_Attack`, `EA_MoveBack`, `EA_View`. StandardBotAI and BotUpdateInput accumulate action flags, weapon choice, movement and view for the outgoing usercmd. MoveBack also occurs in the Academy path.
- excluded · JK2MP × 15, JK3MP × 15 · `EA_Action`, `EA_MoveDown`, `EA_Walk`. These optional elementary-action exports have no direct game requests in the MP AI. They cannot establish bot inventory, respawn or messaging policy.
- excluded · JK2MP × 4, JK3MP × 4 · `BotExportTest`, `Export_BotLibLoadMap`, `Export_BotLibStartFrame`, `Export_BotLibUpdateEntity`. These engine dispatch hooks expose optional botlib AAS updates and diagnostics. MP game code does not invoke them to update its trail.
- new `bots.library-lifetime` · JK2MP × 12, JK3MP × 12 · `BotLibSetup`, `Init_AAS_Export`, `ValidEntityNumber`. GetBotLibAPI binds the export tables and the game initializes and closes botlib around command generation. Table registration alone does not qualify every API.
- excluded · JK2MP × 5, JK3MP × 5 · `CRC_ContinueProcessString`, `CRC_ProcessByte`, `CRC_Value`. CRC utilities process bytes for library checksums, independent of waypoint acceptance and bot decisions.
- new `bots.library-lifetime` · JK2MP × 13, JK3MP × 13 · `LibVar`, `LibVarGetString`, `LibVarValue`. LibVar supplies library initialization settings including maxclients and maxentities. Its name lookup and storage carry no combat choices.
- excluded · JK2MP × 7, JK3MP × 7 · `Log_Close`, `Log_Open`, `Log_WriteTimeStamped`. Botlib log formatting and file lifecycle are diagnostic only.
- excluded · JK2MP × 21, JK3MP × 21 · `AvailableMemory@1`, `GetHunkMemory@1`, `UnlinkMemoryBlock`. Botlib allocation wrappers, memory tracking and optional diagnostics belong to the engine allocator boundary, not a game client decision.
- excluded · JK2MP × 82, JK3MP × 82 · `BuiltinFunction`, `PC_ExpectTokenString`, `UnreadSignToken`. PC source handles, macro expansion, includes and conditional evaluation implement the Q3 parser API. They parse tokens before gameplay interpretation and have no independent MP decision.
- excluded · JK2MP × 38, JK3MP × 38 · `EndOfScript`, `PS_ReadPrimitive`, `StripSingleQuotes`. PS script tokenization, whitespace handling, number parsing and punctuation rules are the lexer underneath the optional botlib parser API.
- excluded · JK2MP × 9, JK3MP × 9 · `FindField`, `ReadStructure`, `WriteStructure`. ReadStructure and WriteStructure serialize descriptor-based library structures for the disabled Q3 bot configuration loaders.
- supporting `bots.reset` · JK2MP × 1, JK3MP × 1 · `BotAILoadMap`. G_InitGame resets in-use bot states and reestablishes setupcount on a new map.
- excluded · JK2MP × 6, JK3MP × 6 · `BotAIRegularUpdate`, `BotChangeViewAngle`, `BotSelectMelee`. No active MP caller uses the legacy snapshot wrapper chain, periodic entity-item update, single-axis turn helper or explicit melee selector. BotAI reads the current client and StandardBotAI selects weapons directly.
- excluded · JK3MP × 1 · `BotAI_Print`. BotAI and setup diagnostics only.
- supporting `bots.frame` · JK2MP × 2, JK3MP × 2 · `BotAI_GetClientState`, `RemoveColorEscapeSequences`. BotAI copies player state and sanitizes received server commands before the decision tick.
- new `bots.detonation` · JK2MP × 1, JK3MP × 1 · `BotCheckDetPacks`. StandardBotAI checks ownership of an existing detpack and the proximity of the enemy and self before ordering remote detonation.
- new `bots.trap-placement` · JK2MP × 1, JK3MP × 1 · `BotSurfaceNear`. StandardBotAI probes 64 units forward for a planting surface before choosing a trip mine or detpack.
- supporting `bots.perception` · JK3MP × 1 · `BotPVSCheck`. Academy bot_pvstype on RMG uses a 5000-unit cap instead of the usual InPVS query for enemy and waypoint searches.
- supporting `bots.perception` · JK2MP × 3, JK3MP × 3 · `EntityVisibleBox`, `InFieldOfVision`, `OrgVisible`. Enemy scans and objective targeting filter field of view, point visibility and hull clearance before accepting candidates.
- supporting `bots.attachment` · JK2MP × 2, JK3MP × 2 · `GetLoveLevel`, `IsTeamplay`. CheckForFriendInLOF and leader selection distinguish personal relationships from team membership.
- supporting `bots.aim` · JK2MP × 3, JK3MP × 3 · `AngleDifference`, `BotWeaponCanLead`, `MoveTowardIdealAngles`. BotChangeViewAngles and StandardBotAI use bounded turning and weapon-specific target lead.
- supporting `bots.jump` · JK2MP × 1, JK3MP × 1 · `BotTrace_Jump`. StandardBotAI probes forward and elevated hull clearance before attempting to jump an obstruction.
- supporting `bots.progress` · JK2MP × 3, JK3MP × 3 · `BotTrace_Duck`, `BotTrace_Strafe`, `StrafeTracing`. StandardBotAI checks duck and sidestep paths when a direct forward step is obstructed.
- supporting `bots.duel` · JK2MP × 1, JK3MP × 1 · `BotWeaponBlockable`. StandardBotAI suppresses a defensive saber attack only when the opposing weapon can be blocked.
- new `bots.melee-approach` · JK2MP × 1, JK3MP × 1 · `MeleeCombatHandling`. A close-range attack checks support at the enemy, bot and intervening midpoint before committing to movement.
- supporting `bots.fire` · JK2MP × 2, JK3MP × 2 · `KeepAltFromFiring`, `KeepPrimFromFiring`. The friendly-fire veto clears uncharged input but holds existing charges to avoid firing on button release.
- supporting `bots.weapon` · JK2MP × 4, JK3MP × 4 · `BotSelectChoiceWeapon`, `BotSelectWeapon`, `BotTryAnotherWeapon`, `BotWeaponSelectable`. BotSelectIdealWeapon and StandardBotAI restrict requests to affordable owned choices and try another weapon if the preferred one fails.
- supporting `bots.join` · JK2MP × 1, JK3MP × 1 · `PlayersInGame`. BotAISetupClient counts existing participants for entry handling.
- unresolved · JK2MP × 3, JK3MP × 3 · `BotOrder`, `BotReportStatus`, `BotStraightTPOrderCheck`. BotOrder validates leader authority and can report or override team assignments. No executable caller found in either MP game tree. Verify any external command binding.
- excluded · JK3MP × 1 · `Bot_SetForcedMovement`. Academy Cmd_BotMoveForward_f and related developer controls toggle forced axes outside autonomous steering.
- new `bots.team-squad` · JK2MP × 4, JK3MP × 4 · `BotDoTeamplayAI`, `BotScanForLeader`, `CommanderBotAI`, `CommanderBotTeamplayAI`. StandardBotAI elects or follows a squad leader. The commander picks teammate support and a forced regroup clears leadership. Separate from CTF destinations.
- supporting `bots.outcast-ctf` · JK2MP × 8 · `BotDefendFlag`, `BotGuardFlagCarrier`, `GetNewFlagPoint`. CommanderBotCTFAI and CTFTakesPriority coordinate flag movement, acquisition, recovery, delivery and guarding the carrier through updated goal points.
- supporting `bots.academy-ctf` · JK3MP × 7 · `BotDefendFlag`, `BotGetFlagHome`, `GetNewFlagPoint`. CommanderBotCTFAI and CTFTakesPriority coordinate flag movement, acquisition, recovery, delivery and guarding the carrier through updated goal points.
- supporting `bots.saga-orders` · JK2MP × 6 · `CalculateSagaGoals`, `Saga_CountTeammates`, `Saga_TargetClosestObjective`. SagaTakesPriority uses team and defender counts and the waypoint goals linked to objective entities to choose assault or defense.
- supporting `bots.siege-orders` · JK3MP × 6 · `CalculateSiegeGoals`, `Siege_CountTeammates`, `Siege_TargetClosestObjective`. SiegeTakesPriority uses team and defender counts and the waypoint goals linked to objective entities to choose assault or defense.
- supporting `bots.roster` · JK2MP × 3, JK3MP × 3 · `B_TempAlloc`, `B_TempFree`, `GetPairedValue`. BotUtilizePersonality reads group values using temporary scratch storage shared with BotDoChat.
- new `bots.library-lifetime` · JK2MP × 4, JK3MP × 4 · `B_Alloc`, `B_CleanupAlloc`, `B_Free`, `B_InitAlloc`. G_InitGame and shutdown bracket bot and waypoint allocation with bulk cleanup. These allocation helpers do not select a personality.
- excluded · JK2MP × 2, JK3MP × 5 · `CreateAsciiNodeTableRepresentation`, `G_DebugNodeFile`, `GetFlagStr`. Waypoint rendering, diagnostic traces and ASCII node dumps visualize editor or RMG state without supplying a route.
- new `bots.rmg-trail` · JK3MP × 10 · `BeginAutoPathRoutine`, `G_NodeClearForNext`, `G_RecursiveConnection`. LoadPath_ThisLevel can construct a generated-map trail using node matching, recursive connection and reverse attachment. Distinct from loading authored .wnt data.
- supporting `bots.jump` · JK2MP × 1, JK3MP × 1 · `OrgVisibleCurve`. CanForceJumpTo tests curved clearance before accepting a jump connection.
- supporting `bots.route-load` · JK2MP × 3, JK3MP × 3 · `CreateNewWP_FromObject`, `GetObjectThatTargets`, `LoadPath_ThisLevel`. G_InitBots loads authored points, materializes waypoint records and resolves targeting links for objective flags.
- new `bots.rmg-trail` · JK3MP × 6 · `CreateNewWP`, `OpposingEnds`, `RepairPaths`. RMG initialization creates and prunes points, flags map objects and marks broken or door-obstructed sections during repair.
- excluded · JK2MP × 21, JK3MP × 17 · `AcceptBotCommand`, `GetNextSpawnInIndex`, `WPFlagsModify`. AcceptBotCommand and SavePathData author, insert, remove and repair waypoint trails. The ConnectTrail search belongs to editor repair. Academy behind-the-scenes RMG repair follows a separate flagging branch.
- supporting `bots.delayed-entry` · JK2MP × 1, JK3MP × 1 · `AddBotToSpawnQueue`. G_AddBot enqueues a client slot for delayed entry.
- new `modes.map-rotation` · JK2MP × 6, JK3MP × 6 · `G_DoesMapSupportGametype`, `G_LoadArenas`, `G_RefreshNextMap`. Parse arena mode eligibility and choose a compatible next map for rotation or a vote.
- supporting `bots.roster` · JK2MP × 4, JK3MP × 4 · `G_GetBotInfoByName`, `G_GetBotInfoByNumber`, `G_LoadBotsFromFile`, `G_ParseInfos`. Read arena and roster info blocks and resolve a named or indexed bot definition.
- excluded · JK2MP × 1, JK3MP × 1 · `Svcmd_BotList_f`. Administrative bot catalog listing with no allocation or AI request.
- supporting `bots.join` · JK2MP × 5, JK3MP × 5 · `G_InitBots`, `PlayerIntroSound`, `trap_Cvar_VariableValue`. G_InitGame and addbot use roster settings and optional queued introductions to populate a match.

## Retail-first scope review

### Scope bots-detonation

**Time remote charge detonations** · `bots.detonation`

StandardBotAI weapon choice and player detpack firing do not settle when the bot triggers a placed charge.

- **JK2SP** · excluded · campaign NPCs run actor AI outside multiplayer bot slots.
- **JK2MP** · applies · BotCheckDetPacks - StandardBotAI checks ownership of an existing detpack and the proximity of the enemy and self before ordering remote detonation. `game/ai_main.c:BotCheckDetPacks`
- **JK3SP** · excluded · campaign NPCs run actor AI outside multiplayer bot slots.
- **JK3MP** · applies · BotCheckDetPacks - StandardBotAI checks ownership of an existing detpack and the proximity of the enemy and self before ordering remote detonation. `game/ai_main.c:BotCheckDetPacks`

Discovery evidence in [retail first botlib](jkx-bots-source-inventory.md#retail-first-botlib).

### Scope bots-library-lifetime

**Initialize and release bot library state** · `bots.library-lifetime`

rvBotManager has a different resource lifetime from the Raven export and AAS tables. Combat pathfinding is separate.

- **JK2SP** · excluded · campaign NPCs run actor AI outside multiplayer bot slots.
- **JK2MP** · applies · Export_BotLibSetup initializes slot capacity and shutdown releases AAS data. No tactical routing inferred. `botlib/be_aas_bspq3.cpp:AAS_DumpBSPData`, `botlib/be_aas_bspq3.cpp:AAS_FreeBSPEntities`, `botlib/be_aas_entity.cpp:AAS_EntityInfo`, `botlib/be_aas_entity.cpp:AAS_InvalidateEntities`, `botlib/be_aas_file.cpp:AAS_DumpAASData`, `botlib/be_aas_main.cpp:AAS_Error`, `botlib/be_aas_main.cpp:AAS_Setup`, `botlib/be_aas_main.cpp:AAS_Shutdown`, `botlib/be_aas_route.cpp:AAS_FreeAllClusterAreaCache`, `botlib/be_aas_route.cpp:AAS_FreeAllPortalCache`, `botlib/be_aas_route.cpp:AAS_FreeOldestCache`, `botlib/be_aas_route.cpp:AAS_FreeRoutingCache`, `botlib/be_aas_route.cpp:AAS_FreeRoutingCaches`, `botlib/be_aas_routealt.cpp:AAS_ShutdownAlternativeRouting`, `botlib/be_aas_sample.cpp:AAS_FreeAASLinkHeap`, `botlib/be_aas_sample.cpp:AAS_FreeAASLinkedEntities`, `botlib/be_interface.cpp:BotLibSetup`, `botlib/be_interface.cpp:Export_BotLibSetup`, `botlib/be_interface.cpp:Export_BotLibShutdown`, `botlib/be_interface.cpp:Export_BotLibVarGet`, `botlib/be_interface.cpp:Export_BotLibVarSet`, `botlib/be_interface.cpp:GetBotLibAPI`, `botlib/be_interface.cpp:Init_AAS_Export`, `botlib/be_interface.cpp:Init_AI_Export`, `botlib/be_interface.cpp:Init_EA_Export`, `botlib/be_interface.cpp:Sys_MilliSeconds`, `botlib/be_interface.cpp:ValidClientNumber`, `botlib/be_interface.cpp:ValidEntityNumber`, `botlib/l_libvar.cpp:LibVar`, `botlib/l_libvar.cpp:LibVarAlloc`, `botlib/l_libvar.cpp:LibVarChanged`, `botlib/l_libvar.cpp:LibVarDeAlloc`, `botlib/l_libvar.cpp:LibVarDeAllocAll`, `botlib/l_libvar.cpp:LibVarGet`, `botlib/l_libvar.cpp:LibVarGetString`, `botlib/l_libvar.cpp:LibVarGetValue`, `botlib/l_libvar.cpp:LibVarSet`, `botlib/l_libvar.cpp:LibVarSetNotModified`, `botlib/l_libvar.cpp:LibVarString`, `botlib/l_libvar.cpp:LibVarStringValue`, `botlib/l_libvar.cpp:LibVarValue`, `game/ai_util.c:B_Alloc`, `game/ai_util.c:B_CleanupAlloc`, `game/ai_util.c:B_Free`, `game/ai_util.c:B_InitAlloc`
- **JK3SP** · excluded · campaign NPCs run actor AI outside multiplayer bot slots.
- **JK3MP** · applies · Export_BotLibSetup installs tables and initializes AAS capacity even though StandardBotAI navigates waypoint trails. `botlib/be_aas_bspq3.cpp:AAS_DumpBSPData`, `botlib/be_aas_bspq3.cpp:AAS_FreeBSPEntities`, `botlib/be_aas_entity.cpp:AAS_EntityInfo`, `botlib/be_aas_entity.cpp:AAS_InvalidateEntities`, `botlib/be_aas_file.cpp:AAS_DumpAASData`, `botlib/be_aas_main.cpp:AAS_Error`, `botlib/be_aas_main.cpp:AAS_Setup`, `botlib/be_aas_main.cpp:AAS_Shutdown`, `botlib/be_aas_route.cpp:AAS_FreeAllClusterAreaCache`, `botlib/be_aas_route.cpp:AAS_FreeAllPortalCache`, `botlib/be_aas_route.cpp:AAS_FreeOldestCache`, `botlib/be_aas_route.cpp:AAS_FreeRoutingCache`, `botlib/be_aas_route.cpp:AAS_FreeRoutingCaches`, `botlib/be_aas_routealt.cpp:AAS_ShutdownAlternativeRouting`, `botlib/be_aas_sample.cpp:AAS_FreeAASLinkHeap`, `botlib/be_aas_sample.cpp:AAS_FreeAASLinkedEntities`, `botlib/be_interface.cpp:BotLibSetup`, `botlib/be_interface.cpp:Export_BotLibSetup`, `botlib/be_interface.cpp:Export_BotLibShutdown`, `botlib/be_interface.cpp:Export_BotLibVarGet`, `botlib/be_interface.cpp:Export_BotLibVarSet`, `botlib/be_interface.cpp:GetBotLibAPI`, `botlib/be_interface.cpp:Init_AAS_Export`, `botlib/be_interface.cpp:Init_AI_Export`, `botlib/be_interface.cpp:Init_EA_Export`, `botlib/be_interface.cpp:Sys_MilliSeconds`, `botlib/be_interface.cpp:ValidClientNumber`, `botlib/be_interface.cpp:ValidEntityNumber`, `botlib/l_libvar.cpp:LibVar`, `botlib/l_libvar.cpp:LibVarAlloc`, `botlib/l_libvar.cpp:LibVarChanged`, `botlib/l_libvar.cpp:LibVarDeAlloc`, `botlib/l_libvar.cpp:LibVarDeAllocAll`, `botlib/l_libvar.cpp:LibVarGet`, `botlib/l_libvar.cpp:LibVarGetString`, `botlib/l_libvar.cpp:LibVarGetValue`, `botlib/l_libvar.cpp:LibVarSet`, `botlib/l_libvar.cpp:LibVarSetNotModified`, `botlib/l_libvar.cpp:LibVarString`, `botlib/l_libvar.cpp:LibVarStringValue`, `botlib/l_libvar.cpp:LibVarValue`, `game/ai_util.c:B_Alloc`, `game/ai_util.c:B_CleanupAlloc`, `game/ai_util.c:B_Free`, `game/ai_util.c:B_InitAlloc`

Discovery evidence in [retail first botlib](jkx-bots-source-inventory.md#retail-first-botlib).

### Scope bots-mass-removal

**Remove bots on a successful Siege vote** · `bots.mass-removal`

RemovalCandidateJK3 handles population pressure. CheckVote instead evicts every connected bot when switching to Siege.

- **JK2SP** · excluded · campaign NPCs run actor AI outside multiplayer bot slots.
- **JK2MP** · excluded · CheckVote targets Siege specifically while Outcast has Saga.
- **JK3SP** · excluded · campaign NPCs run actor AI outside multiplayer bot slots.
- **JK3MP** · applies · G_KickAllBots - Server issues kick commands for bot slots as a group instead of choosing an individual replacement. `game/g_main.c:G_KickAllBots`

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope bots-melee-approach

**Check footing for close melee** · `bots.melee-approach`

StandardBotAI reaches SaberFloor, but the unarmed approach checks its own path and midpoint.

- **JK2SP** · excluded · campaign NPCs run actor AI outside multiplayer bot slots.
- **JK2MP** · applies · MeleeCombatHandling - A close-range attack checks support at the enemy, bot and intervening midpoint before committing to movement. `game/ai_main.c:MeleeCombatHandling`
- **JK3SP** · excluded · campaign NPCs run actor AI outside multiplayer bot slots.
- **JK3MP** · applies · MeleeCombatHandling - A close-range attack checks support at the enemy, bot and intervening midpoint before committing to movement. `game/ai_main.c:MeleeCombatHandling`

Discovery evidence in [retail first botlib](jkx-bots-source-inventory.md#retail-first-botlib).

### Scope bots-rmg-trail

**Generate procedural bot trails** · `bots.rmg-trail`

BotRoute consumes imported waypoints. RMG path creation is a separate producer.

- **JK2SP** · excluded · campaign NPCs run actor AI outside multiplayer bot slots.
- **JK2MP** · excluded · LoadPath_ThisLevel consumes a stored waypoint file. Outcast does not build an automatic random-map trail from generated landmarks.
- **JK3SP** · excluded · campaign NPCs run actor AI outside multiplayer bot slots.
- **JK3MP** · applies · BeginAutoPathRoutine - LoadPath_ThisLevel can construct a generated-map trail using node matching, recursive connection and reverse attachment. `game/ai_wpnav.c:BeginAutoPathRoutine`, `game/ai_wpnav.c:CreateNewWP`, `game/ai_wpnav.c:CreateNewWP_InsertUnder`, `game/ai_wpnav.c:DoorBlockingSection`, `game/ai_wpnav.c:FlagObjects`, `game/ai_wpnav.c:G_BackwardAttachment`, `game/ai_wpnav.c:G_NearestNodeToPoint`, `game/ai_wpnav.c:G_NodeClearFlags`, `game/ai_wpnav.c:G_NodeClearForNext`, `game/ai_wpnav.c:G_NodeMatchingXY`, `game/ai_wpnav.c:G_NodeMatchingXY_BA`, `game/ai_wpnav.c:G_RMGPathing`, `game/ai_wpnav.c:G_RecursiveConnection`, `game/ai_wpnav.c:OpposingEnds`, `game/ai_wpnav.c:RemoveWP`, `game/ai_wpnav.c:RepairPaths`

Discovery evidence in [retail first botlib](jkx-bots-source-inventory.md#retail-first-botlib).

### Scope bots-team-squad

**Coordinate team leaders and followers** · `bots.team-squad`

BotTeamPowerJK3 selects aid. Team command and following decisions also apply away from the flag.

- **JK2SP** · excluded · campaign NPCs run actor AI outside multiplayer bot slots.
- **JK2MP** · applies · BotDoTeamplayAI - StandardBotAI elects or follows a squad leader. `game/ai_main.c:BotDoTeamplayAI`, `game/ai_main.c:BotScanForLeader`, `game/ai_main.c:CommanderBotAI`, `game/ai_main.c:CommanderBotTeamplayAI`
- **JK3SP** · excluded · campaign NPCs run actor AI outside multiplayer bot slots.
- **JK3MP** · applies · BotDoTeamplayAI - StandardBotAI elects or follows a squad leader. `game/ai_main.c:BotDoTeamplayAI`, `game/ai_main.c:BotScanForLeader`, `game/ai_main.c:CommanderBotAI`, `game/ai_main.c:CommanderBotTeamplayAI`

Discovery evidence in [retail first botlib](jkx-bots-source-inventory.md#retail-first-botlib).

### Scope bots-trap-placement

**Check a surface before planting a trap** · `bots.trap-placement`

Bot weapon choice precedes placement. The proximity test belongs to bot intent, separate from player mine contact.

- **JK2SP** · excluded · campaign NPCs run actor AI outside multiplayer bot slots.
- **JK2MP** · applies · BotSurfaceNear - StandardBotAI probes 64 units forward for a planting surface before choosing a trip mine or detpack. `game/ai_main.c:BotSurfaceNear`
- **JK3SP** · excluded · campaign NPCs run actor AI outside multiplayer bot slots.
- **JK3MP** · applies · BotSurfaceNear - StandardBotAI probes 64 units forward for a planting surface before choosing a trip mine or detpack. `game/ai_main.c:BotSurfaceNear`

Discovery evidence in [retail first botlib](jkx-bots-source-inventory.md#retail-first-botlib).

## Retail-first implementation review

Source comparison against `3f31f11e2`. Each block names the primary implementation under review. The linked scope lists the retail functions and variant exclusions. A primary owner does not establish a one-to-one binding for every helper. Runtime tests and unconfirmed axes remain separate.

### Implementation bots-detonation

[Time remote charge detonations](#scope-bots-detonation)

- **JK2MP, JK3MP** · missing. StandardBotAI chooses attack buttons but never checks the proximity of an enemy to an owned detpack before detonation. Player remote execution does not supply bot intent.

### Implementation bots-library-lifetime

[Initialize and release bot library state](#scope-bots-library-lifetime)

- **JK2MP, JK3MP** · partial · `bots.library-lifetime.mp.owner1` · `src/game/bots/Bot.cpp:rvBotManager::Init`. Game initialization calls botManager.Init, resetting bot slots, loaded characters and navigation flags. Shutdown releases the manager. No equivalence claimed for individual botlib AAS exports.

### Implementation bots-mass-removal

[Remove bots on a successful Siege vote](#scope-bots-mass-removal)

- **JK3MP** · missing. CheckMinimumPlayersJK3 can suppress automatic population. No accepted Siege vote calls RemoveAll to kick already connected bots.

### Implementation bots-melee-approach

[Check footing for close melee](#scope-bots-melee-approach)

- **JK2MP, JK3MP** · missing. StandardBotAI uses SaberFloor midpoint checks only inside SaberCombatHandlingJK3 for a saber user. The separate unarmed melee approach has no matching support test.

### Implementation bots-rmg-trail

[Generate procedural bot trails](#scope-bots-rmg-trail)

- **JK3MP** · missing. LoadPath_ThisLevel calls BeginAutoPathRoutine for RMG with bot_normgpath cleared. The default skips generation. JKX imports authored .wnt nodes and has no random terrain trail producer even when no path is supplied.

### Implementation bots-team-squad

[Coordinate team leaders and followers](#scope-bots-team-squad)

- **JK2MP, JK3MP** · missing. rvBotManager invokes StandardBotAI for target scanning and weapon choice. BotRoute assigns CTF orders, but no team leader scan or teamplay commander squad assignment runs in that branch.

### Implementation bots-trap-placement

[Check a surface before planting a trap](#scope-bots-trap-placement)

- **JK2MP, JK3MP** · missing. StandardBotAI uses range and aim in its attack choice without a BotSurfaceNear placement gate. A player mine trace occurs after that decision.

## Open outcome review at d4b7b7584

These findings trace the remaining open outcomes to active callers or missing dependencies. Each block identifies the primary owner for comparison. Source findings do not establish runtime verification.

### Review bots-delayed-entry

- **JK2MP, JK3MP** · Start queued bots at their deadlines and cancel disconnected slots · missing. rvBotManager::AddBot allocates a client through the engine and enters ServerClientBegin. Population deadlines schedule additions but no per-slot pending begin time survives allocation for disconnect to cancel. [Prior evidence](#scope-bots-delayed-entry)

### Review bots-guard-camp

- **JK2MP** · missing. BotCTFGuardDuty requires the defender assignment in CTF or CTY. UsesArenaCommands (0a1aa6681) admits the Academy CTF path only, so Outcast waypoint camping cannot consume this order. [Prior evidence](#scope-bots-guard-camp)
- **JK3MP** · Permit flag defenders to camp without retreating · missing. UpdateCamp passes camper preference and retreat to CampPose. A regular camper on defense has no BotCTFGuardDuty exception and can decline a marked post while healthy. [Prior evidence](#scope-bots-guard-camp)

### Review bots-master-pursuit

- **JK3MP** · missing. With no immediate hazard, JMTakesPriority redirects pursuit to the Master or loose saber after Siege orders. The arena controller has no Master role or neutral saber destination. [Prior evidence](#scope-bots-master-pursuit)
- **JK2MP** · missing. With no immediate hazard, JMTakesPriority redirects pursuit to the Master or loose saber after Saga orders. The arena controller has no Master role or neutral saber destination. [Prior evidence](#scope-bots-master-pursuit)

### Review bots-outcast-ctf

- **JK2MP** · Prioritize Outcast flag assignments against combat · partial · `src/game/bots/BotObjective.cpp:BotFindCTFObjective` · `bots.outcast-ctf.mp.review1`. Outcast CTF bypasses the Academy command branch in rvBot::Think. UpdateGoal reaches BotFindObjective and BotFindCTFObjective for flag and carrier orders under SDK priorities. Raven CTFTakesPriority does not arbitrate against ordinary combat here. [Prior evidence](#scope-bots-outcast-ctf)

### Review bots-retreat

- **JK2MP, JK3MP** · Select and hold a retreat destination under threat · partial · `src/game/jkx/mp/ai/Bot.cpp:GetIdealDestination` · `bots.retreat.mp.review1`. StandardBotAI calls GetIdealDestination with the level veto, 40 health threshold and weapon matchup. It retains item intent for ten seconds after retreat, whereas Raven sets the calculation deadline even on a negative evaluation and exempts Rage. [Prior evidence](#scope-bots-retreat)

### Review bots-saga-orders

- **JK2MP** · missing. SagaTakesPriority can replace ordinary destinations after hazard handling. Outcast bot orders have no Saga objective waypoint supplier. The only objective chain in JKX is the Academy SiegeTarget path (4810a7b07). Outcast has no Saga mode entry. [Prior evidence](#scope-bots-saga-orders)

### Review bots-siege-orders

- **JK3MP** · missing. SiegeTakesPriority runs before normal destination selection independently of minimum population. JKX flag routing (08601acf2) consumes CTF goals only. There is no Siege objective to waypoint assignment for a manually added bot. [Prior evidence](#scope-bots-siege-orders)

### Review bots-camp-hold

- **JK2MP, JK3MP** · Hold an occupied camp waypoint until interrupted · partial · `src/game/jkx/mp/BotRoute.cpp:jkxBotRoute::UpdateCamp` · `bots.camp-hold.mp.review1`. UpdateCamp turns toward the prior point inside 64 units and holds movement or crouch until visibility or expiry (ffa6ce147). It writes commands each frame instead of renewing one-second beStill and duckTime deadlines, so residual holds differ after interruption. [Prior evidence](#reverse-bots-camp-hold)

### Review bots-team-aid

- **JK2MP** · Choose team healing or Force support for a friendly in the firing line · missing. The JK3MP guard in CheckForFriendInLOF returns before selecting either team power for Outcast. Team play also bypasses the arena command controller. [Prior evidence](#reverse-bots-team-aid)
- **JK3MP** · Choose team healing or Force support for a friendly in the firing line · partial · `src/game/jkx/mp/ai/Bot.cpp:jkxBot::CheckForFriendInLOF` · `bots.team-aid.mp.review1`. After the friendly trace, BotTeamPowerJK3 checks health at most 50 before Force at most 50 and requires energy above the rank cost. CheckForFriendInLOF submits the impulse with a one-second cooldown (ff4632a53). Raven selects a power directly and the impulse can lose arbitration. [Prior evidence](#reverse-bots-team-aid)

## Bot Heal reserve

Academy StandardBotAI (codemp/game/ai_main.c) checks for energy strictly above forcePowerNeeded. [UseForce](../../src/game/jkx/mp/ai/BotForce.inl "UseForce") passes the MP variant to [BotMayHeal](../../src/game/jkx/mp/ai/BotTactics.h "BotMayHeal"). Below 50 health, ranks two and three can request Heal in combat. Rank one requires camping without an enemy. The shared [cost table](../../src/game/jkx/mp/ForcePowers.h "ForceHealCost") keeps Outcast at 25 and uses 65/60/50 in Academy. Native assertions distinguish exact cost from one point above.

### Client slot reuse

Both StandardBotAI implementations forget a disconnected revenge target (Outcast ai_main.c 5768, Academy 6199). In JKX 0a4ae8e64 the personality cleanup ran when a bot joined. The native disconnect path from 22159d559 cleared only the Q4 grudge. Calling Reset from the validated disconnect callback also covers a human taking another human's slot. The rule clears matching hate counters and preserves other relationships. Pending chat already contains substituted names. Tactical target handles carry a spawn ID.

OnSpawn clears tactical and route state for a fresh life. The Q4 manager owns slot setup, character release and map-specific navigation and command cleanup (ccc001f65). BotAILoadMap's reset is distinct from ordinary death. The matching and unrelated slot fixture checks are independent of any chosen combat style.

### Reconnecting human slot

On the isolated Outcast loopback, JKX_BOT_FORGET reported slot 2 before the human rejoined. The rejoined player returned to 100 health, no active Speed and 100 energy. A separate native fixture checked that unrelated rivalries survived.

### W8 Academy multiplayer voices

The native roster exporter now publishes a separate team sound declaration. Staging verifies all 29 calls per voice and checks that every referenced sample is present. See [speaker coverage and pending live checks](jkx-world-source-inventory.md#w8-academy-speaker-voice-banks).

### F4 waypoint jumps

The earlier charged-bot finding missed the second timer assignment in StandardBotAI (Outcast ai_main.c around 6712 and Academy around 7295). Both games convert remaining charge time to a half-duration jump hold and clear it before the later Force selection block. The waypoint controller now requests that hold, including preparation, shortcut and forward-movement gates. It does not grant levitation. Check the first rising waypoint and an explicitly marked neighbor with and without sufficient rank in F9.

### J9 observer population

The Academy server counted the observer in CheckMinPlayers and removed
slot zero at 40064 ms. This was the apparent command stall at frame
2504. Observed anonymous Academy trials now issue one bare addbot per
requested slot, preserving random selection without automatic removal.
Unobserved population retains the minimum-player rule. Fail on a lost
bot slot. A staged Vulkan FFA2 rerun with Alora and Rosh recorded 74
command samples, 12 cuts, five casts and one bot death over 30 seconds.

### B0 Bot lifetime

This review supersedes the earlier missing findings for delayed entry and Siege removal. Both SP trees exclude arena bot clients. Neither campaign enters the server admission or AI frame paths. The original Outcast MP release at 85f5846 and Academy MP at d71d53e8 share the following order in game/g_bot.c and game/ai_main.c. OpenJK codemp retains the queue but differs on individual inputs.

- **Roster and join.** [AddBot](../../src/game/bots/Bot.cpp "rvBotManager::AddBot") retains the slot and exact-character checks traced through 83495b095 and 6e2435d26. BotAISetupClient starts with weapon and reaction defaults, then applies the personality and Duel saber preference. Native conversion now records the personality path. [FillIdentity](../../src/game/jkx/mp/ai/BotPersonality.cpp "jkxBotPersonality::FillIdentity") publishes the release handicap bands. Neither original g_client.c consumes these as Q4 output damage. OpenJK's explicit 100 outside these bands differs from the original omission. The two installed rosters require regeneration. The profile owner still needs fractional skills, alternate display names distinct from profile keys and custom bot-file dependency checks. Verify visible identity over respawn and server rollover.
- **Population.** [CheckMinPlayers](../../src/game/bots/Bot.cpp "rvBotManager::CheckMinPlayers") polls at ten seconds outside intermission before processing due entries. Outcast uses a target per side in team matches, leaves one slot per pool and removes Duel spectators first. Academy totals connections, excludes Siege and skips following spectators for removal. Native private slots and managed-match policy still bound admission. The native roster sampler selects unused converted characters and does not reproduce Raven's random stream.
- **Delayed entry.** [QueueBegin](../../src/game/bots/Bot.cpp "rvBotManager::QueueBegin") separates allocation and userinfo from [ServerClientBegin](../../src/game/Game_network.cpp "idGameLocal::ServerClientBegin") entity creation. Both MP paths reserve an identity once, process the 16 slots in queue order at or after their deadlines and begin immediately on overflow. Disconnect cancels the reservation before slot reuse. The native server owns cross-map client carryover, with no pending deadline transferred to the next map. No new wire fields.
- **Frame and dispatch.** Both releases define BOT_THINK_TIME as zero. [Think](../../src/game/bots/Bot.cpp "rvBotManager::Think") gathers each connected bot's decision before publishing the server frame's commands. [UsesArenaCommands](../../src/game/jkx/mp/ai/Bot.cpp "jkxBot::UsesArenaCommands") routes DM, team, Duel and capture through one arena tactical owner. Outcast now bypasses SDK combat there too. Both dead paths draw before requesting attack. Outcast suppresses the request during pending chat. Academy's original disabled this gate and later OpenJK restored it. B1–B5 own remaining tactical decisions. Check team starting gear and command acceptance independently.
- **Mass removal.** Only Academy's accepted Siege mode ballot reaches the Siege branch of [ExecuteVote](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::ExecuteVote"). The server rechecks an installed eligible destination, inserts slot kicks before the native restart and leaves the configured population intact. Check a denied vote and an accepted vote with connected and waiting bots. Siege navigation remains excluded.

B6 owns live verification through the staged Vulkan runtime. Exercise both arena titles, a delayed disconnect followed by a human reusing the slot, the exact due frame, explicit sides, Duel respawn with pending chat and the Siege transition. Historical FFA captures predate these changes.

#### B0 offline qualification

Release 938df5d0f with register f0ee7ac passed the arena combat policy, Raven text, BSP, material and saber sweep suites. The fixtures cover queue capacity, exact deadlines and cancellation, four-way mode selection, respawn chat timing, personality defaults and Siege vote eligibility. Twelve offline contracts passed including bot goals, vote security, electorate and userinfo. LLVM 23.1.7 reported no errors in the consuming translation units. Standalone ArenaVoteTargets.inl lacks six declarations supplied by its parent. No live or renewed baseline credit. B6 must refresh the roster data before testing.

### B1 Authored trail choices

Outcast MP 85f5846 and Academy MP d71d53e8 share the authored route decisions in game/ai_wpnav.c and game/ai_main.c. Both campaigns use NPC navigation and never run the arena command loop. Git history 2553c3136 and ccc001f65 established the waypoint import, e76f58a29 traced the handoff and 2bec08314 separated charged jumps. This review supersedes the earlier item, shortcut and fallback observations for the paths below.

- **Goal items and idle.** Both LoadPathData implementations run CalculateWeightGoals. [AssociateItems](../../src/game/jkx/mp/BotRoute.cpp "AssociateItems") binds placed items in slot order per active instance. The last nonzero assignment wins. The clearweight default clears authored weights first. The nearest point must be strictly within 64 units and less than 15 units apart vertically. Native PVS and a box with a one-unit vertical half extent stand in for the retail flat sweep. [GetBestIdleGoal](../../src/game/jkx/mp/BotRoute.cpp "GetBestIdleGoal") checks ownership including hidden respawning items, then applies the integer penalty per 10,000 units. The first tie wins. Unequipped goals persist until the next destination decision. The MP inventory owner must establish safe possession tests for ammo_force and Academy ammo_all before closing idle items. The latter has a negative retail tag. Compare full and empty reserves without indexing that tag.
- **Jump and shortcuts.** [ReadBotRoute](../../src/tools/q3converter/Q3Arena.cpp "ReadBotRoute") parses every suffix but both releases assign 999 even for a zero suffix. Imported lengths apply only to unchanged ordered links with matching endpoint coordinates. Both server paths keep explicitly edited jump requirements and classify rises over 128 units at flagged points. CanForceJumpTo feeds editor path generation, outside the shipped LoadPathData path. [CheckForShorterRoutes](../../src/game/jkx/mp/BotRoute.cpp "CheckForShorterRoutes") compares signed remaining distances using the strict 64-unit margin. A blocked length of minus one still participates. The original direction survives the switch and StandardBotAI steps from the switched cursor in the same frame. Eligible jumps use effective rank and the shared charge ceiling. Native failed-leg avoidance retains a one-point exclusion.
- **Progress.** [UpdateDestination](../../src/game/jkx/mp/BotRoute.cpp "jkxBotRoute::UpdateDestination") renews travel time on touch. WaitingForNow prioritizes the narrow ride test over the wider two-second use exclusion. A NOMOVEFUNC touch inhibits incidental use for four seconds. The command owner samples incidental use separately from holdables. [BotFallbackNavigation](../../src/game/jkx/mp/BotRoute.cpp "jkxBotRoute::BotFallbackNavigation") retains combat aim or probes a 16-unit step and turns on obstruction. Q4 owns collision, steering and navigation for maps with no trail. Both pins exclude friendly sentries and friendly rockets with the strict positive teammate slot check. Later OpenJK also exempts friendly charges and thermals. The original releases govern here. B2 owns projectile-owner acquisition within 512 units. B3 owns the 700 ms defensive Push request for eligible close projectiles.
- **Academy procedural dependency.** Raven g_main.c registers RMG as inactive. SP_terrain in g_misc.c registers terrain bounds and collision before G_InitBots reaches LoadPath_ThisLevel. Only RMG with bot_normgpath cleared uses generated paths. OpenJK frees the terrain entity. JKX currently loads authored nodes only. The Academy terrain importer and collision owner must supply linked terrain and spawn or flag anchors. Check both bot_normgpath values on the same generated layout and verify repair, neighbor links and distances. Empty authored trails cannot qualify generation.

B6 owns live verification. Refresh the authored route data, trace a pickup respawn and a blocked leg, inspect a shortcut overshoot, then compare lift approach and departure on FFA Raven and FFA2. Earlier route samples do not establish this revision's behavior.

#### B1 offline qualification

Release 9c7a68c0b and register bd333b9 passed the native combat policy, Raven text, BSP, material and saber sweep suites. The new cases check title-specific pickup tags, ammo thresholds, integer penalties, zero and nonzero jump suffixes, authored leg invalidation, charge ceilings, signed shortcut comparisons, lift use windows, rocket ownership and fallback choices. The bot goal contract passed and the updated Python harness compiled. Fresh LLVM 23.1.7 diagnostics were clear for the changed translation units. B6 still needs the regenerated routes and live movement traces. Offline results do not qualify path reachability or combat outcomes.

### B2 Arena awareness

Outcast 85f5846 and Academy d71d53e8, game/ai_main.c and game/ai_util.c, supply the MP decisions below. OpenJK codemp restores Academy chat calls and Master selection. The two campaign trees retain separate NPC alert, relationship and speech systems. No arena commands, character saves or snapshot fields cross that boundary.

- **Perception.** [ScanForEnemies](../../src/game/jkx/mp/ai/BotCombat.cpp "jkxBotCombat::ScanForEnemies") compares against the last eye distance with a strict 128-unit improvement. Both variants require PVS, sight or hearing and a clear trace for a new scan target. A tricked observer can acquire by sound within 256 units or after danger less than 100 ms ago. For an existing enemy, Outcast retains through 256 units or 150 ms of danger, Academy through 64 units. Sight renews ten seconds of memory. [StandardBotAI](../../src/game/jkx/mp/ai/Bot.cpp "jkxBot::StandardBotAI") requires the reflex deadline to have passed for direct combat. B3 owns aiming while tricked and charge continuation under occlusion.
- **Senses.** Both server paths use Force, stride and then the two-slot predictable event cursor. Mind Trick quarters audible range. [NoticeAttacker](../../src/game/jkx/mp/ai/Bot.cpp "jkxBot::NoticeAttacker") can remember an eligible unseen attacker after damage or a damaging missile within 512 units, without granting direct fire. This supersedes SDK noise and attack selection for arena bots. The MP event owner still needs unrelated pickup and weapon-switch cursor changes. Compare a shot followed by a switch in the same tick against each retail event ring before closing senses.
- **Attachment and chat.** [BotDeathNotify](../../src/game/jkx/mp/ai/BotPersonality.cpp "jkxBotPersonality::BotDeathNotify") checks the last damaging lifetime, the bot's claim and authored relationships. A newer human hit cancels a stale bot claim. Duel ignores attachments. Both variants use the converted profile, English language gate and bot_chat setting. [UpdateChat](../../src/game/jkx/mp/ai/BotPersonality.cpp "jkxBotPersonality::UpdateChat") suspends movement while typing, interrupts on sight and allows up to four successful greeting replies through Q4 chat.

B6 live checks remain pending in both titles. Trace occlusion, damage from behind, Mind Trick boundaries, a kill after another player's hit, a recycled slot and interrupted greeting replies.

#### B2 offline qualification

At dc87e14ed the LLVM 23.1.7 Release game module, client and dedicated build passed. Combat policy compiled B2 hearing, perception and personality assertions. The five native checks (combat policy, saber sweep, Raven text, BSP and materials) and mp_bot_goal_contracts passed. The Team FFA trace check accepted an opposing notice and rejected a same-side notice in synthetic input. Fresh resolver diagnostics found no errors in consuming translation units. Isolated Enhancement.inl and BotHearing.inl lacked surrounding type declarations. The refreshed register reported zero affected mappings. This is offline evidence only.

### B3 Arena combat

The relevant callers in Outcast 85f5846 and Academy d71d53e8 are the multiplayer StandardBotAI loops in game/ai_main.c. Academy game/ai_util.c copies baton preference to melee, also seen in OpenJK. Both SP titles have NPC weapon and movement paths with no arena bot command owner. The history at 7ce6b6c37 and dc87e14ed explains the previous Academy-only friend gate and the separate visible and remembered target state.

- **Weapons and items.** [BotSelectIdealWeapon](../../src/game/jkx/mp/ai/BotCombat.cpp "jkxBotCombat::BotSelectIdealWeapon") ranks affordable weapons in retail order against the previous target sample. Empty ammo takes the first usable slot. Native idealWeapon tracks a pending switch. Academy slots 13–15 use impulses 64–66 on the server for bots, keeping Q4 reload and cycling intact. Holdables compete for one command edge. Outcast uses its medpac at 50 health. Academy tries small at 75, then large at 50. Both consider seeker and sentry before a retreat shield, then draw for use.
- **Aim and shots.** [BotChangeViewAngles](../../src/game/jkx/mp/ai/BotAim.inl "BotChangeViewAngles") carries turn velocity across combat and camp commands. Academy scales the low-skill combat turn. Sampled spread accounts for movement, revenge and Mind Trick. A brief occlusion preserves charging and permits aiming at a visible last sighting. [CombatBotAI](../../src/game/jkx/mp/ai/BotCombat.cpp "CombatBotAI") checks the firing cone, thermal release, alternate costs and retained rocket lock. Both MP pins call CheckForFriendInLOF. A charged release counts as firing, so the bot holds that button when a friend intervenes. Player code remains responsible for ammo, contacts and damage.
- **Footing and retreat.** [MeleeCombatHandling](../../src/game/jkx/mp/ai/Bot.cpp "MeleeCombatHandling") uses three native 56-unit hull traces before overriding a route at close range. At equal floor heights the forward command closes distance. A failed support test leaves pathfinding in control. Both retail functions clear the calculation deadline on a negative evaluation. Outcast checks the Master's weapon matchup. Academy checks carriers before holding direction and Rage after that hold, and compares time since electrification against 16 seconds.
- **Explosives.** [BotSurfaceNear](../../src/game/jkx/mp/ai/BotTraps.inl "BotSurfaceNear") checks 64 units ahead after losing sight. Forced trap choice requires more than one shot. Movement stops for the placement hold. [BotCheckDetPacks](../../src/game/jkx/mp/ai/BotTraps.inl "BotCheckDetPacks") checks the first owned pack, distance to both players and a clear trace from the enemy. A fresh plant permits a short guess. Only the player's alternate attack can set the charge off.

B6 must compare selected and accepted impulses, ammo, shots and damage for both titles, including a friend crossing a charged shot, losing rocket lock, a ledge interrupting approach, item contention and a fresh pack behind cover. Native roaming and hazard steering remain separate from combat aim.

#### B3 offline qualification

At 1e6363247 with register c7a8343 the LLVM 23.1.7 Release module, client and dedicated build passed. Combat policy compiled 68 B3 assertions covering aim, engagement, traps and weapon policies. All five focused tests passed (combat policy, saber sweep, Raven text, BSP and materials), as did mp_bot_goal_contracts. The Outcast MP crosswalk resolved 3,385 definitions. Fresh resolver diagnostics found no errors in consuming translation units. Isolated BotAim.inl and BotTraps.inl lack their surrounding declarations. The register refresh found zero affected mappings after review. B6 still owns live player-command acceptance, movement and actual hit results.

### B4 Position and roles

Outcast 85f5846 and Academy d71d53e8 game/ai_main.c supply the MP decisions below. Neither SP variant enters rvBot::Think. The SP NPC, save and client replay paths stay separate. JKX owns server tactics and Q4 submits commands.

- **Guard and hold.** WPTouchRoutine and [UpdateCamp](../../src/game/jkx/mp/BotRoute.cpp "jkxBotRoute::UpdateCamp") allow a CTF defender to camp without retreating. The authored previous point anchors a 30–45 second assignment. Inside 64 units the short stationary and crouch deadlines refresh independently. Standing still includes the final millisecond, ducking excludes it. Seeing an enemy interrupts the assignment. Hazard escape preserves the reentry deadline. CTY remains outside this mode set.
- **Saber.** [SaberCombatHandling](../../src/game/jkx/mp/ai/Bot.cpp "SaberCombatHandling") shares close approach, style changes, throwing and the half-chance lock press. Outcast probes at 64 units. Academy also checks the remaining samples through 192 and handles its disarmed saber. Keep the release retreat deadline independent of distance and weapon. Academy alone can opt into private challenges via bot_honorableduelacceptance. Within 400 units and a 100-degree cone the bot holsters first and validates the challenger against the intended opponent's spawn and life before answering. The short challenge hold lasts 100 ms.
- **Powers.** [UseForce](../../src/game/jkx/mp/ai/BotForce.inl "UseForce") selects legal requests independently of saber choice. Outcast checks facing for projectile Push. Academy can break Grip or repel an incoming explosive before alignment selection and considers Absorb while shocked or gripped. Skilled bots receive a 700 ms Push opportunity inside 256 units before friendly missile filtering. RunHeldPowers retains authoritative activation.
- **Master.** [JMTakesPriority](../../src/game/jkx/mp/BotRoute.cpp "jkxBotRoute::JMTakesPriority") routes to a visible waypoint near the holder or dropped saber. A visible loose saber strictly inside 256 units allows direct pursuit. Recheck ownership before routing and release the goal when carrying. Academy's original disabled the carrier scan and self exemption. Follow OpenJK's restoration here, consistent with Outcast and D6.

#### B4 offline qualification

JKX 3cf8474f9 and register 126a2d0 passed the Release build, combat policy (camp interruption, challenge and lock decisions, Force priority and Master approach boundaries), saber sweep, Raven text, BSP and material fixtures. The bot goal contract passed. Fresh LLVM 23.1.7 diagnostics covered the consuming translation units. BotForce.inl and BotChallenge.inl depend on their enclosing declarations. The refreshed Outcast MP crosswalk resolved 3,385 definitions and the block review left zero affected mappings.

B6 owns live verification of CTF interruption, challenge acceptance, lock input, power activation and Master transfer in both applicable MP paths. Academy private challenge acceptance requires enabling the opt-in setting. Neither campaign has an arena bot command path.

### B5 Team decisions

Comparing game/ai_main.c in Outcast 85f5846 and Academy d71d53e8 with OpenJK codemp confirms common decisions for team play and CTF. Both SP variants remain outside the arena bot command loop. The MP player owns accepted casts, Q4 supplies flag state, traces and command delivery, and JKX owns the decisions below. No new snapshot or save fields.

- **Aid.** f12941e95 introduced Academy firing-lane checks. B4 already reached the selector from both MP titles, superseding the earlier Academy-only finding. [CheckForFriendInLOF](../../src/game/jkx/mp/ai/Bot.cpp "jkxBot::CheckForFriendInLOF") checks a 2048-unit firing lane, stops a hostile cast on an interrupted shot and can assist without firing in team play. Health at most 50 precedes energy at most 50. Selection needs more than the rank cost (50, 33, 25), the server accepts exact payment. The shared selector returns the power directly. Both require release before another press. Academy alone enforces a two-second per-power cooldown.
- **Squads.** [CommanderBotAI](../../src/game/jkx/mp/ai/BotSquad.inl "CommanderBotAI") orders actual followers. Team play keeps one leader in slot order and sends one available assistant to the lowest health below 50, considering humans too. Regroup draws 1–4 of 10 after the deadline, suppresses leadership for 500 ms and resets the interval to 45–65 seconds. [FollowLeaderMP](../../src/game/jkx/mp/BotRoute.cpp "jkxBotRoute::FollowLeaderMP") tries a live revenge target before the leader. A reachable waypoint spends the 5–10 second destination timer. Close saber and melee steering can override this route. BotOrder has no live retail caller in either pin. No new player command is exposed.
- **Flags.** [CommanderBotCTFAI](../../src/game/jkx/mp/BotRoute.cpp "jkxBotRoute::CommanderBotCTFAI") alternates followers then assigns the leader. Homebound carriers skip an alternating slot. Both releases count attackers across teams and presume humans attack. [CTFTakesPriority](../../src/game/jkx/mp/BotRoute.cpp "jkxBotRoute::CTFTakesPriority") replaces the historical SDK objective attribution for Outcast. Both check the initial one-second pistol gather and five-second weighted pursuit windows before redirecting bots to guard, retrieve or return. A missing carrier releases its route. Dropped flags update the authored base point using the 128-unit test. Neither release populates wantFlag. JKX rechecks the dropped item and box trace within 256 units before direct steering. CTY remains a separate mode dependency.

#### B5 offline qualification

JKX 0949a6cce and register c4a22dd passed the LLVM 23.1.7 Release build, fresh clangd error checks and bot goal contracts. The combat policy fixture includes B5AidTest, B5TeamTest and B5FlagTest for release and reserve thresholds, regroup timing, assistance, carrier changes, weapon windows and dropped flag distances. Saber sweep, Raven text, BSP and material fixtures also passed. The refreshed Outcast MP crosswalk resolved 3,385 definitions. No affected fingerprint remained after review.

B6 owns live verification of aid recipients, squad movement, close combat during escort and flag reassignment after carrier loss. The staged CTF1 arena covers Academy. Outcast CTF still needs a staged arena with both flags and a bot trail.

### B6 Objective orders

Outcast 85f5846 game/ai_main.c SagaTakesPriority and Academy d71d53e8 codemp/game/ai_main.c SiegeTakesPriority agree on the following server decisions, also present in OpenJK. The two mode-specific register IDs cover the same implementation. SP objectives never participate.

- **Orders.** [CommanderBotAI](../../src/game/jkx/mp/ai/BotSquad.inl "CommanderBotAI") uses the D8 objective round gate before ordinary team play. Both titles read the converted siegeN_attackers fields. Defenders count themselves before comparing with one third of the team, including humans. Forced orders take precedence. The commander includes existing orders and stops only after exceeding half the team.
- **Binding.** CalculateSagaGoals and CalculateSiegeGoals walk backwards from the objective marker. Restore BSP order before taking the first matching link. Abort the scan at 2,048 links. Use the actual entity bounds and native activation capability. Store a spawn-checked objective reference. A later weighted pickup on the same waypoint replaces the association in Raven spawn order. The native converter already carries side, source links and waypoint flags.
- **Travel.** [ObjectiveTakesPriorityMP](../../src/game/jkx/mp/BotRoute.cpp "jkxBotRoute::ObjectiveTakesPriorityMP") follows hazard and camp checks. Preserve a usable destination or choose the closest matching waypoint. Defend against the nearest living opponent when no attack point is available. The first second allows weapon gathering, and the pistol chase window ends at 15 seconds. Failed routes release their destination.
- **Interaction.** A visible damageable objective inside 1,024 units of waypoint distance can receive a shot request. Reject melee after that choice. Otherwise touch inside 128 units. [BotShootGoalMP](../../src/game/jkx/mp/ai/Bot.cpp "BotShootGoalMP") keeps opponents within 256 units ahead of brush targets and checks a 30-degree cone and native visibility. The same player commands, ally checks and collision triggers execute the action. No bot-only damage, SP save fields or replicated orders were added.
- **Route dependency.** Neither installed retail archive set supplies a Saga or Siege trail. The map author must provide connected bot_waypoint entities and reachable objective links before a manual bot can demonstrate a change of orders in play. Verify reassignment after objective removal and side reversal. Keep automatic Siege population disabled. Use human clients for live Siege rules.

#### B6 qualification

The native combat policy, saber sweep, Raven text, BSP and material fixtures passed, along with ten bot, match and switching contracts. Synthetic Saga and Siege chains cover decisions only. Neither campaign has an SP consumer for these orders.

Dedicated server plus muted 720p Vulkan observer, 25-second samples using jkx_mp_bots.py in the isolated prediction profiles. Linked and staged Release game DLL SHA-256 1C187449604A7016768A523233842DE2CD8B7710CB151CEE73F834A7639F1BC4.

| Arena | Observed | Still to check |
|---|---|---|
| FFA2 | Five pickups, no targets | Opponent acquisition and human command comparison |
| Team FFA2 | Four targets, eleven shots, one chat event | Aid and regroup |
| CTF1 | Both sides split attack and defense across points 0 and 103, twelve shots | Carrier loss, escort, return and capture |
| Power Duel | Three bots, five target selections and one death | Role rotation |
| Duel8 | Fatal implicit shutdown cue with Desann and Weequay | [Corrected export and connected retest](jkx-saber-source-inventory.md#b6-multiplayer-hilt-sounds). Challenger rotation remains open |
| FFA Raven | Twelve pickups and 28 shots, no accepted idle goal | B1 item binding and B5 squad destination trace |

After the converter fix the staged and linked DLL SHA-256 was CA223E7476049507371158FB6BD20CA0FCEA3D0ED97652FB37025E3C1283C5E6. Duel8 passed the forced death check. Raven with fixed Desann, Luke, Lando and Galak slots recorded 133 searches without a weighted candidate. Lando resumed destination 193 at 64 ms without a traced selection. Keep the failed assertions until the route owner can distinguish pickup choices from other orders and verify the chosen item's eligibility and trail score. These observer runs do not establish complete matches.

### Sparse arena entity slots

Both MP versions of CalculateWeightGoals visit all authored pickups in slot order. Saga and Siege also walk target links, and BotCheckDetPacks takes the first owned charge. OpenJK retains those lookup requirements. No SP bot runs these decisions.

The native SkipEntityIndex reserves a slot without increasing num_entities. RegisterEntity increments the count by one after a gap. On Imperial Labs the 214 editor waypoints introduced in ccc001f65 precede all 36 pickups. The scan added in e6aa4bf38 could therefore stop before any pickup. This also affects goal chains and planted charges. Scan normal entity slots in ascending order, keeping the native instance, spawn, ownership, visibility and inventory tests. No change to SDK allocation, collision, saves or snapshots.

The diagnostic build showed nonrandom searches at 48 ms without a single weighted binding. Its separate follow marker confirmed Lando's attachment to Luke. The fixed build immediately bound the bowcaster to 205, the repeater to 37 and the flechette to 87. The isolated server retained weapon mask 16 and Force mask 8 from a restrictions test, inhibiting the two blasters and Force Boon. The observer disconnected when a deployable used an implicit sound. Recheck all 15 weighted entries and independent follow orders with the default server masks and published sound declarations. Objective traversal still requires authored trails. Check detonation with a charge planted after inhibited map entities.

### Arena sound declarations

The four-bot Raven run reached the portable shield attach cue and the server rejected its implicit declaration in WriteDecl. The WAV and converted declaration were both present. The SDK scans the sound directory without recursion. Keep the existing cue keys, samples and flags, and export jk2_deployables.sndshd, jk3_deployables.sndshd and jk3_melee.sndshd directly under sound. No protocol change.

For existing development installs use `python tools/tests/jkx_mp_sound_decls.py --publish` to move unchanged outputs after verifying their conversion receipts. Without that option the test only checks declarations and WAVs. The staged content passed six Outcast and nine Academy deployable declarations plus Academy's four-sample punch. The dedicated server and Vulkan observer both requested sound/jk2/deployables/attach during the rerun, with the shield field established at 24,880 ms and no disconnect. Academy cue playback remains a separate check.

### Arena route retest

The linked, direct-run and installed Release DLLs matched SHA-256 4FB4432CB8E5886D1DC7A18CA8E10F5ADF4D419E0A4F18E4D23289D56F982B42. Both checks used the isolated prediction profiles, dedicated server and 720p Vulkan observer for 25 seconds of server ticks with jkx_mp_bots.py --observe --seconds 25. Five native fixtures and the bot goal contract passed. Eight reviewed bindings retained their MP callers and sharing. No SP decision or score changed.

- **Raven** with --bots 4 --names Desann Luke Lando Galak. All 15 weighted items reached the association scan. The fixture independently checked authored distances, inventory candidates, score penalties and destination precedence. It recorded 115 ordered legs, four shortcuts, 80 resumes, four follow orders, 12 pickups, 21 shots and two deaths. Slot 2 followed slot 1 at 64 ms. This closes the missing route evidence above.
- **FFA2** with --academy --names Reelo "Jedi Trainer". Three idle destinations, 62 command samples and two pickups, including the rocket launcher. A previous run ended before the shield taken at 10,624 ms could respawn and settle for a client pose sample. Give the observer extra time if necessary without extending the scoring window. The rerun sampled entity 18 at 359 degrees. One target and no shots were recorded, so this run verifies navigation only.

Aggregate and Force ammunition eligibility, human command comparisons, a sparse-slot detonation and live objective traversal remain separate from these results.

### Inventory and hearing

Outcast 85f5846 and Academy d71d53e8 agree on the MP BotHasAssociated and BotCanHear decisions. OpenJK codemp preserves the cursor behavior. Neither SP tree uses these server bot events. The changes extend the waypoint association from e6aa4bf38 and hearing from dc87e14ed.

- **B1 inventory.** [BotHasAssociated](../../src/game/jkx/mp/BotRoute.cpp "BotHasAssociated") checks the corresponding ammo pool above ten, including ammo_force. Both bg_itemlist tables discourage placing that pickup but specify the energy cell model and 100 units. The converter supports it with the ordinary 40-second ammo delay. [ForceAmmoMP](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::ForceAmmoMP") uses the free native inventory slot 12 and refuses a conflicting ammo_types definition. Spawn clears that reserve independently of Force energy. Q4 already sends the 16 ammo slots to their owner. Academy's dispenser-only ammo_all has tag -1. Retail indexing with that tag has no defined result. JKX keeps it out of idle goals and still grants it through the dispenser. No synthetic aggregate reserve.
- **B2 inventory events.** Both Touch_Item paths force weapon, ammo, health and armor events into the predictable ring, skip powerups and read cg_predictItems for flags and holdables. The client now supplies that preference in native userinfo. Missing keys default to false. [BotPickupSoundMP](../../src/game/jkx/mp/ai/BotHearing.inl "BotPickupSoundMP") runs after successful grants, including loose weapons and Academy dispenser pickups. Selected item uses and placement failures follow the command path, distinct from generic use. Full-health bacta rejection stays silent.
- **B2 weapon events.** PM_BeginWeaponChange changes the cursor on accepted drop. Charge starts, empty-weapon handling, scope changes and remote detonation enter on the command that caused them. Charged jump grants a separate 100 ms Force hearing window. Outcast PM_Animate queues the gesture, while Academy G_SetTauntAnim emits an external event. The server tracker still reads the next slot. A shot then a switch exposes the shot for that tick, while a later pickup only affects the next tracker pass. No changes to emitter playback, SP alerts, snapshots or command replay.

The implementation review covers the registered decisions. Check live pickup selection and simultaneous events separately. The two staged FFA maps do not establish coverage for the discouraged Force ammunition placement.

#### Inventory and hearing qualification

Release 7cc99575c, register 0c83c3e. The linked, build and staged game DLLs shared SHA-256 `5400a455a31c33343c7ca9e6f2b6d939379bd4c8be252ae9425b5ef6c3382b70`. Fresh LLVM 23.1.7 diagnostics found no errors. The Raven text, Q3 BSP, combat policy, Q3 material and saber sweep fixtures passed, as did mp_bot_goal_contracts.py and mp_weapon_switch_contract.py. Controlled checks cover the ten-round threshold, invalid ammo index and same-tick shot then switch.

Both 25-second jkx_mp_bots.py --observe checks passed with the isolated prediction profiles, staged dedicated server and muted 720p Vulkan observer on Arc B580.

- Academy FFA2 with Reelo and Jedi Trainer recorded 66 command samples, two destinations and 12 shots. Trainer took a bowcaster and small shield before targeting Reelo.
- Outcast FFA Raven with Desann, Luke, Lando and Galak recorded 19 pickups, seven target events, 17 shots, nine hits, one bot death and one shield deployment. All four moved over 700 units in a single life.

These sessions exercise the command paths. They cannot isolate hearing from sight or prove Force ammo routing. Check occluded listeners with controlled event order and an explicit ammo_force placement before assigning live credit.

### Roster identity

This review supersedes the B0 alternate name, skill and file dependency findings. Both releases (85f5846 and d71d53e8) and OpenJK separate the requested bot from the name shown to other players. Neither SP tree uses g_bot.c server clients.

- [Cmd_AddBot_f](../../src/game/gamesys/SysCmds.cpp "Cmd_AddBot_f") follows Svcmd_AddBot_f for manual arena opponents. The default skill is four. The server accepts fractional levels within its supported 1 to 5 range. [AddBot](../../src/game/bots/Bot.cpp "rvBotManager::AddBot") keeps the profile chosen before the native slot reservation from 938df5d0f. An explicit alias takes precedence over funname, then the roster name. Q4 owns the cleaned display name, queue and client lifetime. Rejoin checks the retained key against the destination roster. Disconnect clears it.
- [SpawnPlayer](../../src/game/Game_local.cpp "idGameLocal::SpawnPlayer") uses the server profile for the model. Weapon weights, camper policy, own chat groups and saber setup follow that key. References to *other* players still use their displayed names. BotAISetupClient consumes skill rounded to two decimals. The unrounded input selects the handicap band. The native integer character table stays separate. Academy Force bonuses compare fractional skill at the original thresholds.
- [ExportBotRoster](../../src/tools/q3converter/Q3Convert.cpp "ExportBotRoster") moves G_LoadBots to native conversion. Use `jkxQ3Convert --title jk3 jk3-bots <base> [primary-member]` or the jk2 equivalent. A primary override replaces botfiles/bots.txt and retains supplemental scripts/*.bot lists. Validate unique declaration keys, model and skin sources even on cache hits, and personality files before body export. Duplicate or unsafe keys fail explicitly. Stock staging checks the 28 and 43 entry sets independently. The matching jk2-bots-stage and jk3-bots-stage commands write roster declarations under bot-stage in the isolated conversion profile. The staging helper validates installed voice groups and profile fields before copying native outputs unchanged. Existing custom definitions that conflict stop publication.
- **Open dispatch check.** BotInputToUserCommand samples nearby use after tactics in both releases. JKX currently samples inside ApplyTraversal. Early returns for chat and planting can bypass that draw. Check noUseTime, lifts and the final command on stationary frames separately under bots.dispatch. The roster change preserves that ordering.

Run jkx_mp_bots.py with --observe --aliases and --names to verify the server profile, display name and skill together. Recheck rejoin and slot reuse across maps separately.

#### Roster identity qualification

Release a6d831750 with register 6fa20c1. Linked, build and staged game DLL SHA-256 `DF0369F99CA9BB1DC933008EF27F2597584D0C0242429267499EEFEBA3D22961`. LLVM 23.1.7 diagnostics found no errors. Five native suites passed (Raven text, BSP, material, combat policy and saber sweep), along with the bot goal contract and two roster publication tests. Custom primary and additional lists have parser fixture coverage. Only the stock archives were staged.

The first refresh rejected the pre-numbered Outcast voice bank. Native candidate generation and staged validation then verified 28 Outcast profiles, 84 meshes and 367 voice samples, plus 43 Academy profiles, 138 meshes and 715 samples. All previous stock roster fields survived. Academy's team bank resolved 1,653 calls.

Muted 720p Vulkan observer on Arc B580, isolated prediction profiles, 25 seconds each with `jkx_mp_bots.py --observe --aliases`. Client SetClipModel records show the requested Alias0 through Alias1 or Alias3 in the matching slots.

- FFA2 with Reelo and Jedi Trainer at 2.25 and 2.75 verified both network characters, two pickups and 66 command samples. No shots in this run.
- FFA Raven with Desann, Luke, Lando and Galak at 2.25 through 3.75 in half-level steps recorded 41 shots, 13 pickups and two deaths. Desann and Lando retained both profile and skill in server identity traces after death.

The ordinary addbot console summary rounds to one decimal. Use the two-decimal JKX_BOT_IDENTITY for comparison. These cases do not verify cross-map rejoin, delayed alias reuse, every playable skin or exact combat timing.

### Final arena command

This closes the ordering finding above for bots.dispatch and the action dependency in B1 traversal. Outcast 85f5846 and Academy d71d53e8 run BotAI for connected clients before BotUpdateInput and BotInputToUserCommand. OpenJK codemp retains that split. Neither SP variant publishes bot client commands. The native server supplies the command buffer. JKX owns arbitration and eligibility in the arena branches.

- [Think](../../src/game/bots/Bot.cpp "rvBotManager::Think") gathers each connected bot's tactics before [FinishCommand](../../src/game/jkx/mp/BotRoute.cpp "jkxBotRoute::FinishCommand") publishes the intent into its native slot. Early returns from chat, planting and camp no longer skip the switch probe from 9c7a68c0b. Draw once in slot order only when the deadline has passed. Rolls one through four of ten request use. Holdable selection remains independent. Native pause suppresses input. The player still applies its 100 ms delay and validates targets.
- WaitingForNow inhibits use for two seconds on the wider lift approach. WPFLAG_NOMOVEFUNC touch inhibits it for four. Academy's extra 500 and 5000 ms writes are debug passenger controls behind bot_getinthecarrr and FINAL_BUILD guards. They never govern ordinary emplaced controls.
- [ApplyTraversal](../../src/game/jkx/mp/BotRoute.cpp "jkxBotRoute::ApplyTraversal") collects waypoint and saber jump intent before command publication. Ordinary requests respect the player jump-held flag. Held jumps still request forward input. EA_ResetInput and EA_Jump suppress consecutive jump actions even when an independent EA_Crouch canceled the last jump's vertical axis. Reset clears the history on a new life. Both death paths ask for EA_Attack, so the separate EA_Respawn hack cannot suppress that attack.
- B1 through B5 own the tactical inputs. Native Q4 retains signed movement projection, weapon impulses, hull movement and command processing. Those adaptations preclude inferring byte-identical retail commands from a shared decision. No change to client replay, campaign state or network layout.

Run mp_bot_goal_contracts.py for server order and the combat policy fixture for cooldown, roll and jump boundaries. Use jkx_mp_bots.py --observe --command-use for per-slot draw and button checks.

#### Final command qualification

Release cd40c894f with register bcdc6e4, DLL SHA-256 `61523272B0C268F1D0E93CAB806613D082E45498216B65F4F40951C56001BE8A` at link output, direct run and stage. Warm diagnostics, combat policy and mp_bot_goal_contracts passed. Staged dedicated matches used the isolated prediction profiles with muted 720p Vulkan observers on Arc B580, 25-second harness windows and --observe --aliases --command-use.

| Map | Slots | Checked use rolls | Pickups | Shots | Deaths |
|---|---:|---:|---:|---:|---:|
| Academy FFA2 | 2 | 3,994 | 2 | 0 | 0 |
| Outcast FFA Raven | 4 | 7,124 | 17 | 13 | 1 |

Every participating slot produced rolls. No duplicate slot and frame pairs or roll-to-button discrepancies occurred. The server continued recording briefly after each measurement. All recorded deadlines were zero, so these runs cannot establish lift suppression. The deadline equality and jump plus crouch cases have deterministic coverage only. FFA2 does not qualify weapon timing in this run.

### H24 configuration handoff

The Classic host menu selects from the converted bot roster by name, skill and team. It submits to the existing native bot manager. Siege and managed matches remain outside this path. See [H24 configuration](jkx-presentation-source-inventory.md#h24-configuration) for source review and pending live checks.

## X7 server and match setup

bots.rmg-trail JK3MP stays missing producer. ai_wpnav.c LoadPath_ThisLevel:3355 and OpenJK:3290 call BeginAutoPathRoutine only for RMG and bot_normgpath 0 (default 1). Spawn anchors and linked ET_TERRAIN absolute bounds and trace results feed G_RMGPathing grid, high/solid cell rejection and recursive joins. JKX Q3Convert.cpp imports authored botroutes/*.wnt, jkxBotRoute::LoadPathData consumes those. No RMG terrain collision/anchor producer in world.random-map-spawn. Owner terrain generation/conversion then bot route graph. Verify default authored path and forced automatic trail with blocked/high cells and separated anchors on an actual generated terrain. No guessed grid for stock maps.

### XL300 Classic confirmation and campaign callbacks

ServerCallVote now permits a standalone arena map reload. The bot-removal branch and its permission checks remain independent. Check the removal ballot alongside a same-map vote.

### XL320 Classic motion and shared decisions

ExecuteVote keeps mass removal independent of the named arena reload branch. No bot slot, team or removal eligibility changed. Recheck a removal vote before a same-level vote.

### CL7 shared arena bots

Both titles enter the server command loop before publication. Shared navigation, engagement, weapon choice, personality and roster helpers now live under mp. Preserve roster aliases and fractional skill (a6d831750d), squad and attachment checks, random draws, ability-specific healing and ammunition costs. Bot profile data still comes from the title's native import. Neither campaign enters this command path.

The Academy route work in 7e22325754 predates 0949a6ccee. [FlagOrder](../../src/game/jkx/mp/BotRoute.cpp "FlagOrder") now feeds CommanderBotCTFAI and CTFTakesPriority in both arenas. Compare ai_main.c at 85f5846 lines 2660 and 3743 and d71d53e8 lines 2779 and 3887. Count teammates on the bot's side but attackers across the field, including humans. Record each title through its own CTF responsibility. Keep the paired WAITFORFUNC lift check in jk3mp, where 0a7a11c8f3 and GatherHazards distinguish boarding from crusher damage.
