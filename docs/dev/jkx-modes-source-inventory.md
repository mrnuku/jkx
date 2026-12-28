# Match rules

## Spawn and session discovery

All four `g_client` implementations rebase `SetClientViewAngle` on current command angles. Resolverator confirms that `SpawnToPoint` reaches [SetViewAngles](../../src/game/Player.cpp "idPlayer::SetViewAngles") and `UpdateDeltaViewAngles`. The Q4 owner stores degree offsets. Raven subtracts short angles. The reviewed operation is keeping facing stable on the next command. This does not cover scripted view restrictions.

Both campaigns initialize a fresh entity or reuse a restored client in `ClientBegin`. Compare callback timing across `SpawnPlayer` and `InitFromSaveGame` before assigning the entire function. Full shutdown calls [MapClear](../../src/game/Game_local.cpp "idGameLocal::MapClear") with client removal enabled, replacing SP disconnect cleanup. Local map restart preserves clients. SP session writes start at TEAM_FREE and include objectives. MP session initialization and reads instead support `modes.session`, including spectator state. The distinction matters when following the four `G_ReadSessionData` implementations.

Both SP selectors prefer a named spawn target and otherwise retry the random choice when it matches the nearest spot. Occupancy can exclude candidates. The default SP [SelectSpawnPoint](../../src/game/Game_local.cpp "idGameLocal::SelectSpawnPoint") returns the first start. Later overlap handling cannot establish equivalent candidate rejection. Trace any conversion or transition overrides under `systems.campaign-start`. Start entity registration also precaches the baton or saber, with additional Academy hilt dependencies.

Both MP titles alias ordinary starts to deathmatch starts and read bot and human restrictions. Academy exports those restrictions in [WriteMap](../../src/tools/q3converter/Q3Map.cpp "WriteMap") and filters both classes in [Duel.inl](../../src/game/jkx/jk3mp/Duel.inl). Check Outcast separately. Q4's ordinary pool collects deathmatch points and can prefer distance from the last killer. Academy alone caps the sorted pool at 128 here. Neither this ranking nor telefrag filtering establishes the local first-spawn flag preference. Spectators take a random Q4 point where Raven requests intermission coordinates. The proposed entries await comparison through the actual spawn callers. No live match credit.

ClientSpawn also exists in SP. Team membership, scoring and match termination require MP game rules. Q4 owns session lifecycle. See the individual findings below for rotation, team scoring and respawn coverage.

## Four-way source candidates

Generate the [local source and ownership tables](jkx-sourcemap.md#reproduction) for this subsystem. Name matches require semantic review.

## Academy multiplayer specialization

JK2MP duel rotation cannot represent the one-versus-two admission in G_PowerDuelCount. Siege class admission precedes loadout assignment. SiegeObjectiveCompleted operates on server round state. SP campaign objectives remain independent. Tatooine City advertises FFA and Team FFA, Bespin Courtyard supports both duel variants, Imperial Drop Zone supports CTF and Korriban supplies six objectives.

### Power Duel admission and health

Only Academy MP has these roles. Neither campaign has a match queue and Outcast MP seats two opponents. Academy's G_InitSessionData counts spectators when assigning new arrivals to double, single, double and then single. AddPowerDuelPlayers counts active seats separately and waits until both roles can be filled. [NextPowerDuelPlayer](../../src/game/jkx/jk3mp/PowerDuel.h "NextPowerDuelPlayer") selects the oldest eligible candidate from the ordered queue. Callers must exclude dedicated followers and scoreboard spectators first.

ClientSpawn sets the lone player's current and maximum health from tournament wins. [PowerDuelHealth](../../src/game/jkx/jk3mp/PowerDuel.h "PowerDuelHealth") truncates after interpolation, giving 132 at two wins out of seven with the default 150 to 90 range. A disabled win limit gives 150 regardless of the configured range. Partners receive 100. Native fixtures cover these decisions, skipped roles and incomplete lineups. Cmd_DuelTeam_f requires a five-second switch deadline, death under the old active role and clearing both records on a change.

In casual Academy Duel, serverInfo `si_powerDuel 1` selects [three-seat admission](../../src/game/mp/Duel.cpp "rvDuelGameState::AddPowerDuelPlayers"). Q4 filters spectators and maintains queue order. JKX counts eligible arrivals, assigns roles and supplies the role-specific spawn class and health. Configured start and end values are limited to 1–999. The assignment point differs from retail session creation for clients that join as observers. Switching rules during an active match is unqualified.

The staged `--academy-spawn duel8 --power-duel --clients 4 --latency 100` run put slot 1 at source 100 with 150 current and maximum health. Slots 0 and 2 started at 99 and 98 with 100 each. Armor was zero. All clients reported the same three seats and slot 3 remained an observer. The first client reported no occupied seats while waiting for partners. The following checks cover role changes and elimination separately.

### Power Duel role changes

Academy MP alone exposes Cmd_DuelTeam_f. Neither SP nor Outcast MP has this role assignment. [DuelTeamCommand](../../src/game/jkx/jk3mp/DuelTeam.inl "jkxMultiplayerPlayer::DuelTeamCommand") echoes the authoritative role on query. A request for `free`, `single` or `double` goes to [ChangeDuelTeam](../../src/game/jkx/jk3mp/DuelResult.inl "rvDuelGameState::ChangeDuelTeam"). Free is a deliberate opt-out and differs from an unassigned arrival. The server rejects malformed requests, unchanged selections, intermission changes and switches before the five-second deadline. A live switch kills the current contender under the original role before resetting wins and losses. The eliminated seat remains occupied until rotation. The new role cannot collect a delayed loss for the previous role. The native fixture checks both sides of the millisecond deadline and invalid roles. Retail refusal messages and role menu integration remain open.

The staged four-client `--power-roles` fixture on duel8 at 100 ms recorded slot 3 opting out at 54,448 ms and reselecting single at 60,208 ms. Neither a duplicate, an invalid name nor an early double request changed that sequence. Slot 1 switched from single to double at 62,896 ms. Slots 0 and 2 received a win each. Slot 1 waited at 0–0 while slot 3 took the lone seat. All clients confirmed their own role and the new seats. Switching an already eliminated partner and switching during countdown remain unverified.

### Power Duel eliminations

Academy MP player_die ends the contest on the lone player's death or the last partner's death. [PlayerDeath](../../src/game/mp/Duel.cpp "rvDuelGameState::PlayerDeath") records eliminated seats on the server. An eliminated partner cannot respawn while the other still plays. The first terminal result stays fixed until review. [AdjustTournamentScoresJK3](../../src/game/jkx/mp/DuelResult.inl "rvDuelGameState::AdjustTournamentScoresJK3") counts only living winners and defeated members of the losing side. NEXTGAME yields eliminated seats to the existing queue. Ordinary Duel retains the two-seat score and vitality comparison. Neither campaign has these rules.

Native ranking tests exercise duplicate death notifications, a single surviving partner, lone elimination and loser removal. A time limit ends the round even on tied scores. Withdrawals require separate checks.

The four-client duel8 `--power-rounds` fixture at 100 ms used the ordinary kill command to control death order. The pair won round one and the queued lone challenger replaced the loser. In round two the first partner's death left play live. The second partner's death awarded the lone winner one win and each defeated partner one loss. All four clients agreed on the lineup through review and restart. The returning winner held 144 health out of 144. The initial run had drained to 134 despite zero damage. UserInfoChanged had restored the definition's 100 cap, so spawn now sets the per-life maxhealth value as well. This exercise covers elimination outcomes independently of combat damage.

Academy's CheckExitRules lets Power Duel time out even when scores are equal. BeginIntermission skips the ordinary Duel score adjustment. RemovePowerDuelLosers rotates defeated players if any, otherwise it removes sortedClients[0]. SortRanks puts the active lone contestant first regardless of frags. JKX records that seat on the accepted review transition and releases it in [NewState](../../src/game/mp/Duel.cpp "rvDuelGameState::NewState") without changing wins or losses. The native fixture checks that the pair remains seated. The staged duel8 `--power-timeout` test used four clients with 100 ms latency and a one-minute limit. All four observed live → review → live, slot 1 yielding to slot 3, seats 0 and 2 retained, and zero wins and losses throughout. The companion `--power-partial` run eliminated slot 0 before timeout, with slot 3 requesting double. All four clients saw the lone slot 1 and surviving partner 2 remain, slot 3 replace only the defeated partner and no round award.

### Power Duel departures

Academy's ClientDisconnect limits automatic wins to ordinary Duel. CheckTournament reopens Power Duel admission when one side is empty. Losing one of two partners leaves the existing contest running. Neither SP nor JK2MP has this rule. [EnoughClientsToPlay](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::EnoughClientsToPlay") lets Academy keep the live phase with remaining contestants. The native last-human abort, countdown quorum and managed-match policy still apply. [AddPowerDuelPlayers](../../src/game/mp/Duel.cpp "rvDuelGameState::AddPowerDuelPlayers") requests one Q4 spawn pass for a newly complete live lineup without awarding deaths. Retail G_CanResetDuelists checks that all three players are living before G_ResetDuelists performs a scoring-suppressed reset. JKX guards against resetting an eliminated seat. Mixed elimination and disconnects need separate checks.

Before this change the four-client `--power-drop 1` run saw phase 3 → 5 → 3 after a lone disconnect. Q4 had entered match review before the waiting challenger could take the vacancy. After the change, all three remaining clients stayed in phase 3 across 23 samples at 100 ms latency. Slots 0, 2 and 3 each spawned once with unchanged standings. In a separate `--power-drop 0` run slot 3 had selected double before slot 0 disconnected. The vacancy stayed open and nobody respawned or received a point. These checks cover immediate recovery, not subsequent elimination with a short roster.

### Academy Duel arena conversion

2026-12-16. The two SP titles use campaign starts and Outcast MP uses deathmatch starts for tournament play. Academy MP SelectDuelSpawnPoint looks for info_player_duel in regular Duel, info_player_duel1 for the lone duelist and info_player_duel2 for the pair. It falls back to deathmatch starts. Native conversion now retains each distinct class as an editable player start. The BSP mixed-start fixture and the [arena staging check](../../tools/build/convert_jk3_arena.py) compare roles and source identity independently of game-rule execution.

| Retail arena | First result in the isolated conversion profile |
|---|---|
| duel1 | Bespin sky s_bespin names the absent li_bespin.tga for both emission and editor preview |
| duel2 | t_floor_sides has a scaled, double-modulated environment pass rejected by the material planner |
| duel3 | Surface trim trace failed on s_vjun_light_strip2 |
| duel4 | Sky emission image s_space unavailable |
| duel5 | env_glass_opaque failed material planning |
| duel6 | ground_plants failed material planning |
| duel7 | chain vertex deformation unsupported |
| duel8 | Abandoned City compiled without a leak. The initial conversion retained eight deathmatch starts and lost five Duel starts. The revised conversion passed all 13 role and position checks, including source IDs 5, 6, 98, 99 and 100. |

The regenerated Duel arena has 2,277 reachable AAS areas. The initial campaign devmap bake failed because the map contains no single-player start. [Arena staging](../../tools/build/convert_jk3_arena.py) selects the declared MP mode and starts a loopback listen server through the shared bake helper. The staged game_mp module loaded jk3/duel8 and baked one bounce at surface detail 3. All 7,540 probes were valid and publication wrote 101 arena files plus shared images. This qualifies the map load and lighting only.

The first seven failures occurred before dmap. Each has a separate scene log. Abandoned City has 84 converted route points. Its 69 breakables and two speakers still require gameplay conversion. Retaining spawn markers does not establish Power Duel admission or rotation.

### Academy Duel starts

Neither SP client spawn path has competitive Duel roles. Outcast MP uses its normal spawn pool and grants 125% health and 25% armor. Academy ClientSpawn selects regular Duel starts and grants exactly 100 health with zero armor. The first Abandoned City control trace showed 125 HP at frame 552, inherited from FFA.

[SelectSpawnPoint](../../src/game/Game_local.cpp "idGameLocal::SelectSpawnPoint") retains Q4 spectator routing, instance checks, hull occupancy and distance sorting. [ArenaStartsJK3MP](../../src/game/jkx/jk3mp/Duel.inl) tries the authored regular Duel points before deathmatch points, using the player's previous origin rather than the killer. The native spawn-height adjustment remains. No bot or human exclusion flags occur on duel8. The native converter now preserves them. [SpawnToPoint](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::SpawnToPoint") applies the Duel weapon mask and resources independently of FFA. This does not cover Power Duel health, team admission or round rotation.

Two staged Duel clients at 100 ms selected distinct source starts 5 and 6 from two candidates. Both began with 100 health, no armor and no pistol under a Duel-only pistol restriction. Client and server jump frames matched at 903 and 2045. FFA2 retained selective filtering and the Outcast charge regression matched all three release frames.

### Academy Duel queue

Both multiplayer AddTournamentPlayer implementations stop at two occupied seats. Outcast uses spectatorTime and Academy uses spectatorNum. Neither gives a new person priority over an active bot. Neither campaign has a queue. On 223fe50fb the automated Duel8 observer entered active play during warmup and displaced Tavion. Q4 accepts initial auto-join even with an explicit spectator preference. The observer now opts out of auto-join, and the bot fixture allows bot-only matches. [Run](../../src/game/mp/Duel.cpp "rvDuelGameState::Run") respects occupied Academy seats at setup when casual server policy permits bot-only play. Servers requiring a human still need Q4 promotion to avoid permanent warmup. Managed matches and other variants retain their own policy.

Both MP versions of CheckTournament call AddTournamentPlayer when fewer than two contestants are playing. Academy excludes pending and active intermissions. Neither campaign has tournament seating. The upstream casual Duel queue fills seats only during setup. In a no-warmup match the first arrival could reach live play alone. The three-client control on Abandoned City recorded slot 0 playing with slots 1 and 2 spectating at 30368 ms.

[Run](../../src/game/mp/Duel.cpp "rvDuelGameState::Run") now lets Academy fill empty seats from Q4’s waiting list during casual live play. It leaves occupied seats alone. Managed competitions retain native authority. Outcast activation remains separate. Q4 still owns the queue, forfeit handling and round restart. Later findings cover Academy session results, tied-score rotation and initial Power Duel admission separately.

The initial live admission fix exposed a second spawn when Q4 restarted the map. All three slots received loadouts, consuming both authored starts before the challenger could spawn. [NewState](../../src/game/mp/GameState.cpp "rvGameState::NewState") now checks the existing Duel respawn veto before releasing spectators.

The three-client duel8 fixture at 100 ms verified local spectator flags for seats 0/1 then 0/2 after slot 1 forfeited. Only 0 and 2 received fresh server starts after review. The challenger used fallback start 4 during setup, followed by authored starts 5 and 6 for live play. The client roster dump omitted slot 2 on one restart even on that client. The initial local-state checks passed before the command finished. The subsequent two-round check traced the omission to an engine error from the SDK marine weapon table when the challenger used Academy melee slot 12. The earlier post-report connection is therefore unqualified. [Roster reporting](../../src/game/gamesys/SysCmds.cpp "Cmd_OpenQ4ReportMPState_f") now queries the JKX reserve owner for weapons with ammunition and reports zero on melee. The rerun at 100 ms recorded the promoted challenger with weapon mask 0x1000, current slot 12 and zero ammo. The harness now rejects engine errors before accepting completion markers. Full roster presentation remains unverified. A saved team-damage setting from Team FFA previously prevented Q4 accepting Duel rules. The isolated harness now explicitly sets this off outside team-damage tests. Interactive server settings remain unchanged.

The subsequent [population check](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::EnoughClientsToPlay") allows a live casual Academy Duel to continue with one ranked contestant. The native active-human requirement remains. [Promotion](../../src/game/mp/Duel.cpp "rvDuelGameState::PromoteFromQueue") requests a respawn for the new entrant alone. The ranking fixture exercises a vacancy with casual and managed matches in both MP titles. In the 100 ms duel8 check slot 1 disconnected. Only slot 2 spawned afterwards, on start 6. Slot 0 stayed in live play and changed from −1 frags and no wins to zero frags and one win.

### Academy Duel results

Neither campaign has tournament standings. Outcast MP AdjustTournamentScores takes the first two ranked players. Academy CheckExitRules permits time to expire with equal frags in ordinary Duel. AdjustTournamentScores and RemoveDuelDrawLoser compare health plus armor when scores match, then keep the first ranked player. SortRanks compares equal scores as equal, so the exact order can depend on the retail sort implementation. JKX preserves ascending slot order for exact ties.

[Result selection](../../src/game/jkx/mp/DuelResult.h "DuelLoserJK3MP") feeds both the review award and the next-game queue. A successful casual review transition captures the final totals before spectator cleanup. The Q4 forfeit command takes priority over a score tie. Managed competitions retain native authority. The [native fixture](../../tools/tests/native/JK2CombatPolicyTest.cpp) checks unequal scores, unequal vitality, reversed slots, forfeit and invalid participants. The three-client duel8 run at 100 ms recorded a single 1–0 win for slot 1 after slot 0 conceded. Each client verified its own win/loss counts after restart and slots 1 and 2 were seated.

A second staged three-client run with --duel-draw used a one-minute limit and 100 ms latency. Both scores were zero with 100 combined health and armor apiece. The server recorded exactly one result, kept slot 0, retired slot 1 and admitted slot 2. Each local record matched before and after restart. Unequal scores and unequal vitality have deterministic checks only. The native ranking, match commands and managed Duel result contracts passed.

Academy ClientDisconnect clears round frags and awards a win to the remaining contestant regardless of rank during live Duel. Outcast awards a win only when the trailing contestant leaves and does not clear the survivor's score there. Neither campaign has tournament disconnects. The [server hook](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::DisconnectClient") runs the [Academy decision](../../src/game/jkx/mp/DuelDisconnect.inl "DuelDisconnectJK3MP") before deleting the departing player. The player destructor also runs during teardown and only releases the seat. Q4 retains population checks and promotion.

The three-client control at 100 ms recorded slot 1 on −1 frags when the leader disconnected. The next match reset frags but left wins at zero. With the correction, slot 1 received one win, reset to zero frags and faced slot 2. A second run dropped only the waiting challenger and both records stayed at zero. This first correction still allowed Q4 to restart the round on population loss. Remaining work includes intermission departures, scoreboard presentation and comparing exact ties with retail across platforms.

### Academy Duel tournament

Both MP implementations use duel_fraglimit (default 10, zero disables the limit). DuelLimitHit checks connected records including the waiting line. ExitLevel keeps the map until the win limit, then DuelResetWinsLosses clears all connected records before advancing. Neither SP campaign uses this decision. Only casual Academy Duel currently has the prerequisite awards.

[Win check](../../src/game/jkx/mp/DuelResult.inl "DuelLimitHit") gates the Q4 intermission map offer and rotation. [Reset](../../src/game/jkx/mp/DuelResult.inl "DuelResetWinsLosses") runs when leaving review. A deciding disconnect win must not also award a review win. The Q4 standings range limits this implementation to 100 wins. Native checks cover disabled, below, equal and above-limit counts. Actual changes between different Duel maps, queue persistence across those maps and the disconnect at the threshold still require qualification.

The staged three-client duel8 series at 100 ms used duel_fraglimit 2. Slot 0 conceded to slot 1, then slot 2 entered with melee equipment and conceded to slot 1. All three clients saw the first win persist, the second win and both losses during final review, then zero records after the single tournament reset. The server retained slot 1 and returned slot 0 to the other seat. The isolated fixture disables map rotation.

### Tatooine City conversion

The native converter now resolves the mp/ prefix inside Academy archives, verifies BSP identity and emits DM and Team DM declarations. Academy arena worldspawn carries the title without SP player substitution. Existing pickup coverage yielded 29 items on FFA3. Additional item classes, moving platforms and complete mode filtering still require review.

The first dmap reached the void from entity 114, baked_md3_13 (wall_tanks02) at (2912, -300, -64.000008). The three-point trace ends at (2952, -256, -76). Preserve maps/jk3/ffa3.lin in the conversion profile. No flood suppression or geometry edits were applied.

The emission reader now accepts PNG. The opaque environment backing and its mask retain their order through the native cubemap path. A single depth-writing vertex grate with inverse alpha uses perforated coverage. FFA1 names a nonexistent ylight_blue_red emission image. Only when an explicit emission lookup fails may the converter use the authored editor image, with a warning. A missing editor image still fails conversion.

### Korriban Tombs qualification

The approved emission fallback selected ylight_red.jpg on FFA1. The next blocker is factory/glass_b, a two-sided lightingDiffuse layer with a scaled, alpha-blended reflection. FFA2 then passed normal flood checks. Dmap emitted 86 unbounded brush warnings while generating navigation. Its aas32 has 5,565 reachable areas. The editable source has 16 deathmatch starts, 35 converted pickups and 1,707 waypoints. The one-bounce bake at surface-light level 3 produced 1,558 valid probes. The dedicated loopback exercised entry and movement only.

Run tools/build/convert_jk3_arena.py with --academy pointing to GameData/base, --q4 pointing to the Q4 install, --map ffa2 and the steps scene, compile, grid and publish in order. Publication refuses an existing installed map. The native converter expects unused output paths.

The three MD3 pickup reflections reference cubeMap stems without extensions. Arena publication now includes their 18 native face images and checks local logs for missing Academy textures, cubemaps and light images. A zero-impairment client passed this check. All 502 published file hashes matched the FFA2 receipt.

## Academy Team FFA starts

Academy MP g_client.c registers info_player_start_red and info_player_start_blue through SP_info_player_deathmatch. The general info_player_start also delegates there. Native [PlayerStartClass](../../src/tools/q3converter/Q3Map.cpp) retains those identities and writes nobots and nohumans on Academy DM, Team FFA and Duel starts. The Q3BspTest mixed fixture checks zero, negative and positive flags and isolation from Outcast. Rechecking source identities and positions against staged geometry counted 17 starts on FFA2, 13 on Duel8 and 45 on CTF1 including the general starts. This is conversion evidence only.

Academy ClientSpawn passes ps.origin to SelectRandomFurthestSpawnPoint on dedicated servers. Outcast MP also passes the previous origin but has no red and blue Team FFA pools. Neither campaign enters this selector. JKX previously used Q4's last killer and omitted info_player_start. [ArenaStartsJK3MP](../../src/game/jkx/jk3mp/Duel.inl) tries team or duel roles first. It combines ordinary and aliased deathmatch starts if that fails, checks native occupancy and participant restrictions, then falls back to the first general start if all are blocked. [SelectSpawnPoint](../../src/game/Game_local.cpp "idGameLocal::SelectSpawnPoint") retains the Q4 sort and further-half draw with the Academy 128-candidate cap. Local listen-server initial flags, tied distances and all-blocked source order across aliases remain unqualified.

At 100 ms FFA2 selected source 256 from 17 and matched jump frame 1023, all three pistol launches and the saber chain. Team FFA selected 255 and 253 before restart and 251 and 256 from 17 and 16 candidates on restart. Both jumps matched frames 880 and 2058. The earlier team trial missed slot 1's jump on the server. An independent two-client Duel8 trial also missed the slot 0 jump on the server despite client input on frame 754. The new server async statistics showed repeated commands for up to 52 consecutive frames in the passing team run. These gaps require separate timing investigation. Three-client Duel8 rotation passed at 100 ms, promoting slot 2 to source 5 with slot 1 on source 6.

Academy ClientSpawn gives non-Siege Team FFA players the same ordinary equipment as free-for-all. [SpawnToPoint](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::SpawnToPoint") extends the inventory reset to GAME_TDM only for Academy. Both SP loadouts, Outcast MP and the prediction arsenal keep their earlier behavior. Q4 owns the native Team DM session and player slots. JKX owns the starting inventory and Force restrictions.

FFA2 with two clients at latency 100 produced mask 5 and 100 ammo for both players in lives 2 and 4 across the match start. Server and client agreed on jump frames 1005 and 2192. This does not qualify scoring, death or match completion.

## Capture the Flag arenas

### Academy arena lighting

The SP first-frame hook does not run in MP. On Imperial Drop Zone, 134 of 154 sampled render-thread stacks during the unindexed bake were in the same interaction-list search. [Draw](../../src/game/Game_local.cpp "idGameLocal::Draw") now initializes Q4's existing interaction table once on Academy MP views. Remote clients can initialize before replicated lights arrive and grow the table through native light insertion. The dedicated server has no view. This is native execution with a JKX lifecycle decision, outside retail scoring credit.

A staged listen server built 131,095 interactions in 744 ms with a 1,890,360-byte table. Startup through probe 225 took roughly 84 seconds instead of 400 with unchanged settings 0x2c9562f1. The arena helper accepts --timeout for long phases and rejects nonpositive budgets. Both FFA2 clients at 100 ms allocated one table, and the dedicated server allocated none. Jump, saber, pistol and 16 pickup type checks passed. The native deferred-light interaction table fixture passed.

### Flag scoring

On 181eaa063 the four-client CTF1 trial at 100 ms observed each team switching from initial to respawn points. Client-side waitMsec had previously missed the Q4 respawn gate on slot 3. A server-side 4,500 ms console wait also ended after only 210 command frames, before the rider landed. The fixture now issues the ordinary respawn press after each server life passes 3,000 ms dead and samples game frames for the lift and fall windows. The runner gained 110 points and the other red player 25. The blue defender recovered the dropped flag for ten, rode the lift and died 3,008 ms after entering the fall volume. Positions use server cheat placement. These checks cover scoring and interaction rather than autonomous flag capture.

Both MP versions award 10 for stealing or returning a flag, 100 for capturing, 25 for teammates, and two independent 10-point assists within 10 seconds. [AwardCapture](../../src/game/mp/ClassicRules.cpp "rvClassicRules::AwardCapture") routes Academy through CaptureBonusJK3MP, excluding the scorer from assists. Both g_items.c implementations schedule Team_DroppedFlagThink after 30 seconds despite the unused 40-second header constant. Keep the native 30-second reset.

[Frag bonuses](../../src/game/mp/ClassicRules.cpp "rvClassicRules::AwardFragBonuses") retain server event ordering and use Academy values of 20 for a carrier, 5 for recent danger, 10 for base defense and 2 for protecting the carrier. Academy uses native PVS with the retail strict 1,000-unit radius and the two distinct distance inputs left by g_team.c. Server timestamps clear on team switch, disconnect and score reset. Outcast dispatch stays unchanged. Native policy checks cover capture, stacked assists and the strict deadline. Q4 still owns flag state, replication, individual score caps and team totals. No live claims for carrier deaths, assist delivery or flag visuals.

### Team positions

Both MP versions enter ClientBegin with TEAM_BEGIN and switch to TEAM_ACTIVE during ClientSpawn. Neither SP campaign uses these pools. Academy [SelectSpawnPoint](../../src/game/Game_local.cpp "idGameLocal::SelectSpawnPoint") now takes the first 32 free positions in the corresponding team_CTF_*player or *spawn pool and prefers the first matching position if all are occupied. Joining a team or spectating resets the role. The server consumes it on actual spawn, with the Academy arena inventory. A missing Academy CTF role falls back to general starts ranked from the world origin as in g_team.c.

Imperial Drop Zone passed dmap with 9,734 reachable AAS areas and 45 unbounded brush warnings. The two- and four-client checks in jkx_mp_prediction.py use --academy-spawn ctf1 to compare the server's team, pool, life and equipment across a death. The one-bounce maximum-detail bake completed with 7,215 valid probes, zero invalid probes and 1,810 arena files published plus shared images.

Staged Release, 100 ms latency, two and four clients. Each team used its initial player pool then its repeat spawn pool with a new lifetime, unchanged weapons and 100 ammo. The dedicated console's developer-only [teleport](../../src/game/gamesys/SysCmds.cpp "Cmd_Teleport_f") accepts a server-side client slot or name under net_allowCheats. The fixture placed a red runner at the authored blue flag and then the red base. Native touches awarded +10 and +100, a red teammate received +25, and both blue players received zero. The server recorded 1–0 in both runs. These are controlled flag contacts, not a played route. A second two-client run followed the blue flag through base → taken → base → taken → dropped → base. After a controlled carrier death the defender touched the actual dropped entity, earned 10 and restored the original base entity. Both MP g_items.c LaunchItem functions schedule Team_DroppedFlagThink at 30 seconds, matching rvItemCTFFlag::Spawn despite an unused 40-second header constant. Timed return, carrier frag awards, assists and remote presentation still require live qualification.


Both MP g_team.c implementations select red or blue player starts for TEAM_BEGIN and spawn positions thereafter. ClientSpawn sets TEAM_ACTIVE. The two campaign variants have no competitive CTF. The Academy arena importer accepts maps without a deathmatch start, preserves all four source roles in arena_start on native info_player_team entities and binds red to Marine and blue to Strogg. Flag entities use native rvItemCTFFlag with Academy base models from bg_misc.c. Q4 handles pickup and return in Item.cpp. Runtime role selection, dropped and carried visuals, timings, assists and score policy still require review. No CTF match credit from conversion.

Native RBSP and Raven text fixtures check mode parsing, team mappings, source roles and campaign isolation. The first conversion sweep stopped before dmap in all five cases. CTF1 failed trimming textures/mp/s_redstrip. CTF2, CTF3, CTF4 and CTF5 rejected turret_top, t_rockwall1_clip (q3map_forcemeta), env_glass and env_siding respectively. A persisted MP bake setting obscured the first four errors. Conversion and dmap now explicitly request SP, and the arena grid still requests MP.

The CTF1 export subsequently passed the curved red strip using the existing 8/64 sampling settings. Surface traces bound the native grid by available work and the refined counter capacity instead of rejecting an axis over 127 segments. The run exported 208 curved masks and found 177 route nodes before the animated blue flag failed static import. CTF3 advanced past the compiler-only q3map_forceMeta and q3map_clipModel directives to an unsupported ground_plants shader. Native RBSP and material fixtures passed, including rejection of an underfunded trace. No dmap or live CTF result at this stage.

### Imperial Drop Zone conversion

The Academy arena exporter now retains the original flag MD3 files and rebinds their materials via BindMd3Frames. A binary comparison against assets1.pk3 found only shader name changes. Each flag has two surfaces, 151 vertices and 188 triangles per frame. Blue retains 61 frames and red one, despite the static export counters logging zero for this path. This establishes asset preservation only. CG_Item's 0.7 render scale and carried flag presentation need a live check.

Staged Release scene and dmap commands for ctf1 validated both flag positions, 23 initial and 21 repeat starts (red 15/12, blue 8/9), 177 route nodes and 780 surface projectors. Dmap finished without a pointfile, reporting 9,734 reachable AAS32 areas and 45 unbounded warnings. CTF3 progressed past both compiler directives to textures/yavin/ground_plants. No fallback arena was published.

### Academy spawn occupancy

Outcast MP g_client.c ClientBegin also unlinks the joining player before evaluating starts. In the two-client Pit bacta fixture, slot 1 observed from y -1032 beside slot 0 at y -1128. At frame 2478 slot 1 joined at -1128 and slot 0 immediately fell to -999 health. The sole-self exception now applies to both multiplayer player definitions. Native blocking of any other body remains intact. This is separate from the Academy-only ranked pool and team selection below.

At initial integration Academy MP ClientBegin unlinks the joining player before ClientSpawn selects a start. Q4 ServerSpectate restores the player hull at the previous observer position first. [SpotWouldTelefrag](../../src/game/Game_local.cpp "idGameLocal::SpotWouldTelefrag") now ignores a sole self match for Academy MP. A second body still blocks the position. This first correction left Outcast unchanged.

On 39664b0c2 the two-start Academy contact fixture recorded 9,999 telefrag damage on entry. Two 100 ms reruns observed the joining player's own hull on duel_start_0 and duel_start_1 respectively. Both clients entered opposite positions without a telefrag. Both trials failed the later melee contact assertion at 30 units of separation.

The two-client Outcast Pit bacta retest at 100 ms recorded a sole self match for slot 0. Slot 1 joined at the opposite start. Its observer origin coincided with the first player this time, so that draw did not repeat the precise failed ordering. Both retained independent pickup state. The updated fixture waits for 100 health in the pickup life before admitting the second player, excluding earlier spectator readings. Server and owner retained at 100, consumed once from 79 and rejected empty use. Both clients acknowledged all three decisions.

## Siege spawn groups

2026-12-18. Rechecked `modes.siege-round.mp.8` after 7d990b519 extended the shared [start export loop](../../src/tools/q3converter/Q3Map.cpp "WriteMap"). The additional spawn flag read requires an Academy scene with multiplayer disabled. Siege still calls PlayerStartClass with multiplayer enabled and reaches the existing team, startoff and spawn group writes. The native RBSP fixture passed both Siege team roles, the inactive stage2 group and absence of keep_prev in MP. This refreshes source reconciliation only. Existing live Korriban evidence retains its original date.

Academy MP alone uses SP_info_player_siegeteam1 and SP_info_player_siegeteam2. They set genericValue1 from startoff and install SiegePointUse. SelectRandomTeamSpawnPoint filters occupied and inactive spots, prefers idealclass when available and falls back to the first matching point when the pool is empty. The two campaign paths and Outcast MP have no Siege ruleset.

The converter recognizes Siege independently of FFA, CTF and team deathmatch. It maps the team markers to native info_player_team, preserving arena_start, source_targetname, startoff, pose and source identity. The Raven text and RBSP fixtures cover exclusive Siege metadata, variant isolation, both sides and an initially disabled group. This verifies import policy only. The runtime still needs Siege dispatch, relay toggles, class preference, wave timing and round logic.

Korriban Valley starts with spawnset1 enabled (15 red and 16 blue). Spawnset2 has the same counts, spawnset3 has 16 per side. The first objective targets spawnrelay1, which toggles groups one and two. Spawnrelay2 links groups two and three. No retail bot route is required.

First staged Korriban scene export stopped at shader 44, textures/korriban/chain, due to unsupported deformVertexes autoSprite2. No map was emitted. This run establishes neither a leak nor successful compilation.

Korriban shader 44 now passes native material parsing. All 43 source chain faces are independent four-vertex, six-index quads. Academy Autosprite2Deform and Q4 R_TubeDeform pivot the quad around its long axis. Native export selects discrete deform tube, retaining the GE128 depth mask and diffuse receiver. Material fixtures distinguish ordinary sprites and axial cutouts. The following failure was shader 57, textures/crystallava/terrain_0, at the compiler directive q3map_tcGen. In-game deformation still requires a compiled map.

Korriban shader 57 passed conversion after validating q3map_tcGen ivector as a compile-time projection. The original BSP supplies ST coordinates. Native fixtures require a single diffuse layer with no extra transform and reject an empty axis. The next shader, textures/korterra1/terrain_0to2, uses a second diffuse layer weighted by vertex alpha. Its 155 source vertices include both zero and full weights.

Korriban now passes scene conversion and native dmap without a leak. The isolated compile validated 95 starts, produced 22,596 reachable areas and logged 30 unbounded brush warnings. No grid or live round is claimed. The nine paired terrain shaders use the source triangle's alpha gradient on 1,280 brush sides. Native dmap evaluates the brush-local vertexBlend epair after clipping and emits grayscale weights for complementary diffuse vertexColor and inverseVertexColor stages. The source lightmap and RGB lighting are discarded. Native material tests reject this use of alphaGen vertex without a brush weight producer.

The proc contains 6,447 weighted vertices across those nine materials. Of 2,795 with an exact source position and shader match, 2,784 match a source alpha byte exactly and six differ by more than one. A single projected gradient per face cannot represent every discontinuity. Visual seams, editor retention of side-indexed brush epairs and the remaining unbounded warnings still need review. The compile does not qualify objective chains or reinforcement waves.

The Academy Siege map declaration now also advertises Q4 Team DM as the host session. [SiegeJK3MP](../../src/game/jkx/jk3mp/Siege.h) checks the active variant, game type and Siege marker on the replicated si_map declaration. This selects spawn and population rules only. Team scores and player equipment still follow the native team and Academy Team FFA paths pending objective and class integration. No new snapshot fields.

[SelectSpawnPoint](../../src/game/Game_local.cpp "idGameLocal::SelectSpawnPoint") delegates CTF and Siege to the [team pool](../../src/game/jkx/mp/CTF.inl). Siege uses the same side for initial joins and respawns, skips disabled points, caps the available pool at 32 and retains the first matching point as fallback. [Event_Teleport](../../src/game/Misc.cpp "idPlayerStart::Event_Teleport") handles server activation as SiegePointUse on these two roles only. No idealclass keys occur on Korriban. The converter helper rejected a repeat with stale outputs and accepted a fresh conversion with the same map SHA-256. A muted 720p listen session registered 46 red and 48 blue starts, selected q3_start_595 from 15 enabled red candidates and entered play.

The maintained siege-starts check in [convert_jk3_arena.py](../../tools/build/convert_jk3_arena.py) activated the points directly and changed teams. Slot zero entered as red at 74 (15 candidates), switched to blue at 159 (16), then returned to red at 44 (16). All three matched the corresponding source groups. This checks point use independently of objective relays. A two-client CTF1 run at 100 ms passed initial and respawn roles, capture, drop, recovery, lift travel and the 3,008 ms fall deadline.

### Academy Siege rules import

Academy MP InitSiegeMode resolves the Teams aliases before looking up RequiredObjectives, Timed and UseTeam. The two campaign variants and Outcast MP have no equivalent Siege group lookup. [ReadSiege](../../src/tools/q3converter/Q3Arena.cpp) imports objective numbers, final flags and target names alongside the team data into the native map declaration. Timed stays in seconds until runtime. Two-pass parsing permits reordered groups. The Raven text fixture checks side isolation, missing closing braces, all three final values and refusal on non-Siege arenas.

A fresh Korriban conversion produced Siege3_Jedi and Siege3_DarkJedi, limits of 1,800 and zero seconds, six objective entries per team, and siegeend for both round targets. Objective 1 names spawnrelay1, 6 names obj1_complete_imperial. The first five have final -1 and the last has final 1. The source map hash remained unchanged. This establishes import only. The runtime still needs to enforce these rules, and the converter does not yet resolve team classes, briefings or announcements.

### Siege target execution

[UseTargets](../../src/game/jkx/mp/SiegeTarget.inl "jkxSiegeTarget::UseTargets") implements the Academy MP siegeTriggerUse reveal-only first use for STARTOFFRADAR, followed on completion by the .siege target then the entity target. Q4 owns EV_Activate dispatch, safe references and deferred entity removal. JKX owns side and objective lookup, activation order, re-entry exclusion and counter state. The map-local name lookup also serves campaign scripts without starting an interpreter or changing SP relay admission. Both campaigns and JK2MP lack this Siege state. Only the ordinary and one-shot relay forms used on Korriban are qualified for import. Team-filtered and random relay spawn flags require additional handling. Objective completion is latched locally pending replicated status and round arbitration.

The staged Korriban map imported six objectives, 26 relays and two counters. The siege-objectives listen test activated gateopen (586), then the three crystal objectives and the valley door relay (223) directly. Objective 1 revealed 4, 3 and 2 before registering its own completion. The counter fell to 2, 1 and 0 as objectives 2 through 4 completed. Starts 79, 51 and 38 belonged to the three successive groups with 15, 16 and 16 candidates. The test did not require a bot or a campaign interpreter.

Three unresolved targets were observed during this run. The crystals group lacks misc_siege_item instances 316, 378 and 419. The cyrstalsinplace target lacks breakable 585 and crystalsinplacelaser lacks effect 294. Consequently, physically destroying the gate, carrying crystals and opening the valley door through normal play remain unverified. Triggering relay 223 separately qualifies the spawn switch only.

### Korriban gate and valley door

The native converter now emits 37 editable [Siege breakables](jkx-world-source-inventory.md#siege-brush-interaction). The isolated compile retained 22,596 reachable areas. The 720p listen test used the SDK damage command on brush 579. A Bryar hit and 1,499 scaled saber damage left it closed. The final point cleared collision and hid the gate at 2,480 ms, firing gateopen. The fixture still activated the three crystal objectives directly. Their counter reached zero, relay 291 used brush 585 at 8,256 ms, and the valley door cleared collision at 13,264 ms (5,008 ms for a five-second delay). Its own valleydoorrelay revealed objective 5 and switched the third spawn group without the old direct trigger of 223. The original fixture rejected the additional reveal. The revised check requires that reveal after the door opens. All three group selections passed (175, 50, 619).

The unresolved target warnings now identify crystals, crystalsinplacelaser, scepter, advance_2 and destroygateprint. These require item, FX, delay and print handling. World-attributed diagnostic damage does not establish direct player contact, defender immunity, crystal delivery or remote client synchronization. No final grid was baked.

## Academy match outcome reconciliation

[Spawn selection](../../src/game/Game_local.cpp "idGameLocal::SelectSpawnPoint") ranks Academy FFA candidates from the player origin even with a live last killer. The joining body is ignored independently of the fallback when the entire pool is blocked. Duel prefers the authored role and falls back to ordinary starts. Power Duel admission requires one lone and two paired players. The recorded duel8 lineup establishes admission independently of timeout and disconnect rotation.

[CTF starts](../../src/game/jkx/mp/CTF.inl) choose initial or repeat roles and collect up to 32 unoccupied starts before the first matching fallback. The two Imperial Drop Zone runs together cover pickup, death drop, defender return and capture. This credits ordinary flag transitions only. Timed return and the full assist matrix still need independent evidence.

The gate and valley door run supersedes the earlier missing brush 585 observation. Server-side brush removal is separate from objective delivery. The counter test invoked crystal objectives directly. Neither transporting items nor completing a timed round follows from that run.

## Outcast multiplayer reconciliation

The [spawn occupancy check](../../src/game/Game_local.cpp "idGameLocal::SpotWouldTelefrag") compensates for the restored player hull on both MP paths. Raven ClientBegin unlinks the entrant. Other players still block the spot.

[PlayerDeath](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::PlayerDeath") updates native match scores for kills and suicides. [Deathmatch](../../src/game/mp/GameState.cpp "rvDMGameState::Run") evaluates frag and time limits and handles ties through Q4 review and sudden death. Raven AddScore and CheckExitRules include mode-specific rules. Partial credit covers the common match path only. Academy Duel rotation and CTF fixtures give no Outcast match evidence.

## Four-way spawn decisions

Source review against Raven 85f5846 and d71d53e, OpenJK 260c59c2 and native Q4 9453fe45b. The rows below concern multiplayer starts. SP map placement and campaign transitions do not participate. Historical runs above have not been repeated. Each heading gives the suffix of the modes responsibility.

### Modes start-occupancy

**JK2MP, JK3MP** Both ClientBegin implementations unlink the joining entity before ClientSpawn. SpotWouldTelefrag rejects any client in the translated bounds. OpenJK retains that decision. Q4 restores a play hull before selection, so JKX discounts a sole overlap with the joining player. The joining body alone does not disqualify a start. A second body still blocks it. Check self alone and self plus another player before the exhausted-pool fallback. This finding covers the joining-player exception, not the contents of every hull.

modes.start-occupancy.mp.1 combines the effect of unlinking and occupancy testing at one native query. PlayersTouchingBounds uses the actual player hull. The separate fallback may still choose a blocked start.

### Modes academy-ffa-starts

**JK3MP** Raven ClientSpawn reserves a first local start then retries disallowed bot or human choices. SelectRandomFurthestSpawnPoint retains 64 free deathmatch starts and samples the far half relative to the old origin. OpenJK raises the cap to 128 and prefers team starts in Team FFA. JKX follows the 128 cap and team preference. It filters eligibility before ranking. On exhaustion it can return the first ordinary spot saved before the restriction check. Compare a restricted first spot, all occupied starts, the initial local spawn and more than 64 free starts.

modes.academy-ffa-starts.mp.1 maps ranking and the second block maps pool construction. Do not attribute the red and blue preference to the original release. The Q4 last-killer reference is bypassed for these Academy arenas.

### Modes duel-start

**JK3MP** ClientSpawn requests the single, lone or double pool. SelectDuelSpawnPoint retries deathmatch when there is no free role start, then takes the first ordinary start on exhaustion. OpenJK retains the retry and expands the sorted pool to 128. JKX uses contender zero for lone and clears the first rejected role start before trying ordinary starts and their alias. Check both roles when role starts are blocked and when ordinary starts are restricted. Equal-distance ordering remains unqualified.

modes.duel-start.mp.1 covers the final sort and distance selection. The second block implements the retry. Native player placement supplies the spawn height independently of the Raven origin offset.

### Modes respawn

**JK2MP** Outcast respawn copies the corpse, unlinks the old body, calls ClientSpawn and emits a teleport event. ClientSpawn advances the life counter and starts with five quarters of maximum health and one quarter armor. JKX resets prediction and uses the same server arena fractions after native spawning. Check held jump and fire through a death, including body and teleport ordering. A clean inventory does not establish those side effects.

**JK3MP** Academy ClientSpawn branches for Siege class values and Duel health with no armor. Ordinary health below or at 100 scales by 1.25, then caps the bonus at 125 up to a base of 125. Higher bases start at their maximum. JKX uses separate Duel health but scales ordinary arena health by five quarters even above a base of 100. At 120 this gives 150 instead of 125 if that base is admitted. Check custom caps and Siege overrides separately from the standard 100 start.

modes.respawn.mp.1 compares life setup. The second Outcast block covers placement and the Academy block includes role-dependent health. Preserve the campaign inventory boundary. See [network rejoin](jkx-network-source-inventory.md#network-rejoin) for spectator exit.

### Modes scoring

**JK2MP** Outcast AddScore rejects missing clients and warmup before changing personal score, adding Team FFA credit and recalculating ranks. Q4 PlayerDeath decides attribution before separate clamped player and team writes. The SDK suppresses warmup and countdown unless si_warmupScoring permits them. Compare a warmup kill under both settings and a team suicide. No immediate Raven rank recalculation is implied by a native score write.

**JK3MP** Academy AddScore preserves the warmup guard and additionally suppresses Team FFA credit under g_dontPenalizeTeam. OpenJK reads level.gametype. JKX inherits separate Q4 player and team updates from PlayerDeath. The commented Siege early return is not an active exclusion. No equivalent of the Academy team-penalty switch was established in these score writers. Check personal and team deltas on team change and during countdown.

modes.scoring.mp.1 covers the death path. The Q4 score clamps, separate flag-mode bonus handling and configurable suppression already exist at 9453fe45b. Objective-specific credit must be traced at its own caller.

### Modes exit

**JK2MP** CheckExitRules processes intermission first, defers tied games before time and frag checks and checks the player count before frag limits. Q4 Run delays a frag win and can transition to overtime or sudden death. Compare a tie on time expiry and a frag lead erased during FRAGLIMIT_DELAY. Waiting for an untied score and starting a native overtime period are distinct policies.

**JK3MP** Academy also checks escape outcomes, exempts Siege from ordinary time checks and permits timed Duel and Power Duel decisions through a tie. OpenJK compares fractional timelimit values. JKX tests Power Duel and the Academy duel limit before ordinary DM review. Compare a timed tied Duel, a Power Duel elimination and a deathmatch tie within the last review delay. The deathmatch branch supplies no Siege escape result.

modes.exit.mp.1 covers rvDMGameState::Run. Native review and timeout transitions remain distinct from campaign exit scripts and from flag capture limits.

### Modes session

**JK2MP** Outcast writes the gametype and connected slots at exit and shutdown. Its ten per-slot values include team, follow target, tournament record, leader and Force selection. No corresponding end-to-end Raven session writer was located. Native map restart clears ready state. Compare team, follow target, wins and selected power across a map change independently of same-map respawn.

**JK3MP** Academy adds duel role, desired Siege team, class and two saber names to the connected-client save. OpenJK changes spectator ordering and serializes an address in place of the two saber strings. No JKX round trip for this combined session was found. Check a queued duelist and Siege class across map changes. Rebuilding userinfo on reconnect does not establish preservation of the old session.

Missing refers to the linked per-client and per-session contract. Neither idPlayer::SavePersistantInfo nor competition-series persistence was counted as a substitute. Retain the native ownership of connection data.

### Modes holocron

**JK2MP** Outcast dispatches HolocronUpdate from the Force update. Carried powers become known at rank three. Removal clears grants and stops affected active powers while preserving baseline jump and saber exceptions. JKX has no Holocron mode tick. Check pickup, loss during activation and the saber-only minimum ranks once that mode exists.

**JK3MP** In d71d53e codemp/game/w_force.c both the definition at 4869 and call at 5264 are commented out. OpenJK restores the updater and its mode guard before the seeker update. The missing Academy updater is an OpenJK comparison. Verify carriage bits and granted ranks after removing a power. Do not infer an active original callback from the gametype enum.

There is no JKX target block for this mode. A normal Force allocation or Force Boon pickup does not track individual holocron possession.

### Modes jedi-master

**JK2MP** Outcast gives the Master high ranks with team, Drain and Absorb exclusions. It limits Mind Trick to rank two because opponents lack Sight and must be able to find the central target. Other players lose active powers except levitation. JKX lacks the Master ownership tick. On transfer check the previous owner stops active powers while retaining the jump floor.

**JK3MP** Raven d71d53e calls JediMasterUpdate but comments out the Master grant branch, leaving the levitation-only path active. OpenJK reactivates the Master test and special grants. No corresponding JKX mode owner exists. Test both sides of a transfer against the chosen reference. Applying the OpenJK Master grants would differ from the pinned Academy function.

The tactical reason for limiting concealment comes from Raven JediMasterUpdate. It belongs to this mode and should not become a general Mind Trick cap.

## Tournament decisions

Both SP campaigns exclude match seats, series standings and competitive role changes. The tournament spelling differs between Outcast and Academy. The Academy-specific hooks below are guarded separately from managed Q4 matches.

### Modes duel-limit

**JK2MP** Outcast scans connected wins against a nonzero limit. ExitLevel restarts once below it, otherwise clears wins and losses and advances. The JKX series gate is limited to casual Academy Duel. Outcast does not get its connected-player series reset from this route. Check two consecutive rounds and a deciding win with the same challenger.

**JK3MP** Academy ExitLevel extends the connected-player limit rule to Power Duel. OpenJK retains the restart guard. JKX gates the review map offer and tests the limit again before resetting standings and consulting NextMap. The Q4 next-game state replaces map_restart. Compare a zero limit and a deciding win across a map change. Verify the queue separately from the reset of active player standings.

modes.duel-limit.mp.1 through .3 cover the predicate, the connected record reset and the transition. Raven explains the restart as handing the vacant seat to the next spectator. JKX rotates at NEXTGAME before the warmup reset.

### Modes duel-result

**JK2MP** Outcast awards the first two connected ranked slots a win and a loss without comparing vitality. During live play a departure by the second ranked client grants the leader a win. JKX limits the Raven standings and disconnect hooks to Academy. Check the departure of each ranked slot separately. Generic Q4 scoring cannot substitute for these session counters.

**JK3MP** Academy compares score then health plus armor. On a complete draw it retains the first ranked client. ClientDisconnect can credit either remaining duelist outside warmup and intermission. OpenJK preserves the draw decision. JKX resolves review before spectator cleanup, honors a recorded forfeit and uses slot order on a complete tie. Live departure clears the survivor score and awards a win. Compare reordered equal scores, a late disconnect and review entry for duplicate awards.

modes.duel-result.mp.1 to .4 separate selection, removal, review and live departure. The disconnect hook precedes entity deletion and excludes Power Duel. The slot fallback is an approximation of sortedClients order.

### Modes duel-rotation

**JK2MP** CheckTournament avoids the empty restart frames before connection and pulls a spectator below two playing clients. Generic Q4 setup promotion exists but the live vacant-seat branch is Academy only. Check an Outcast challenger arriving after a solo start and preserve the leading player.

**JK3MP** Raven CheckTournament skips intermission and queued review. AddTournamentPlayer skips talk and recent entrants and chooses the earliest spectatorTime. OpenJK drops those two filters and compares spectatorNum. JKX queues eligible arrivals, fills vacancies before base state transitions and can prefer humans during setup. A casual live vacancy never displaces a seated bot. Compare simultaneous joins, a talking spectator and a late replacement.

modes.duel-rotation.mp.1 follows queue construction and admission. The second block is the Academy live decision. The generic tournament infrastructure remains useful without establishing an Outcast port.

### Modes power-duel-switch

**JK3MP** Raven Cmd_DuelTeam_f accepts free, single and double, skips an unchanged choice, processes live suicide under the previous role and then clears standings. Its spectator-only restriction and five-second debounce are inactive. OpenJK activates the debounce. JKX validates the role and deadline, refuses to commit if a live kill fails and starts the five-second timer after success. This follows OpenJK. Compare changes at 4999 and 5000 ms and a refused live kill for retained standings.

modes.power-duel-switch.mp.1 maps authority. [DuelTeamCommand](../../src/game/jkx/jk3mp/DuelTeam.inl "jkxMultiplayerPlayer::DuelTeamCommand") sends a single role byte. ServerReceiveEvent validates its size and calls the same owner used by the local server. The old role owns any elimination.

### Modes power-duel

**JK3MP** Raven counts spectators to balance new roles, then counts active seats for admission. One lone and two doubles must be available. A death ends the round on loss of the lone player or both partners. JKX marks seats on death and resolves records at review. JKX uses fixed seats and a queue. Living winners and eliminated losers are evaluated later than in player_die. A role change or departure between death and review can change the eligible record. Check both winning sides, a disconnect during elimination and an intact lineup at timeout.

The modes.power-duel.mp blocks follow ten decisions.

- **1–2.** G_InitSessionData favors doubles when none exist or lone count exceeds half the doubles. JKX assigns unassigned roles while processing the queue. OpenJK replaces earliest spectator time with highest queue number. Raven's G_CanResetDuelists requires all three players alive, active and assigned. JKX uses the elimination flags and a server respawn pass instead of three suppressed suicides. Check a stale or spectating seat before reset. Lone health scales from start to end with wins and falls back to 150 without a limit.
- **3–5.** RemovePowerDuelLosers removes dead or marked losers, falling back to the first ranked client when nobody died. JKX uses seat zero for the lone player, retains the lineup through review and rotates at NEXTGAME. The mapping to SortRanks covers this ordering only. CheckTournament can fill vacancies but one surviving partner still represents the paired side.
- **6–8.** Disconnect clears role, queue position, seat and switch deadline. The forfeit fragment in Raven CheckExitRules containing merge markers is inside a comment. Do not treat it as an executable win. Active elimination and timeout are distinct. An eliminated player must stay out until rotation.
- **9–10.** Raven credits living winners and dead or marked losers during death processing. JKX checks the retained seat and role at review. Raven compares duel teams while JKX recognizes the two distinct partner seats for Force targeting and damage. Compare a waiting player sharing a role with the seated pair.

### Modes ctf

**JK2MP** Q4 selects team or forward starts. Flag touches enter native item handling and the death path consults frag bonuses. Raven separates initial and repeat starts. Q4 uses its own ranked spawn fallback and the active ruleset controls awards. The Classic Threewave path permits both assists even for the scorer.

**JK3MP** Academy chooses the team pool before deathmatch fallback. Native flag and death events call the Academy scoring branches. Start and repeat roles filter up to 32 unoccupied choices, retaining the first matching point on exhaustion. The assist policy follows OpenJK. The native pickup path lacks its explicit closer-enemy and queued-intermission tests.

Both Raven g_team.c releases award 100 to the capturer and 25 to each other teammate. They then allow even the scorer one 10-point assist within ten seconds, testing a return before a carrier frag. Academy OpenJK Team_TouchOurFlag skips the scorer for assists and tests both windows independently. A teammate with both credits therefore gets 45 instead of 35. JKX CaptureBonusJK3MP follows that revision.

GiveToPlayer rejects spectators and inactive play. Returning a dropped friendly flag awards the return, resets it and declines inventory pickup. A valid home capture resets the enemy flag and enters FlagCaptured. Enemy pickup establishes the carrier. AwardFlagPickup adds the Academy ten points only on its Academy route. Historical match evidence above does not exercise overlapping assists.

### Modes siege-round

**JK3MP** Conversion reads map definitions and emits team starts. Server activation routes objectives, relays and counters through UseTargets. Delayed brush death and start toggling use independent native events. The local completion latch ends the JKX path. Raven updates side totals, announces progress and ends the round on a final objective or sufficient completions. Round timing, reinforcement and the timed return leg lack an equivalent here.

- ReadSiege retains themes, timing, goals and up to sixteen objective definitions per side. The first activation of a hidden objective only reveals it. Later activation requires definition metadata, fires the definition group before the entity group and checks lifetime before latching. The SiegeObjectiveCompleted binding ends at that latch. Raven excludes final -1 from the count and treats final 1 as decisive.
- Counters fire the secondary group while positive, then the primary at zero. Raven bounceCount reuse is absent. SiegeBrush checks damage and defers removal when requested. Its hide and target events cover only part of Raven's blast and crush behavior.
- Both team start constructors share the converter spawn loop. Activation toggles availability on the server. An empty eligible pool can still fall back to the first point. Raven's preferred class branch counts class matches but indexes ordinary spots. OpenJK indexes classSpots. JKX has no preferred class selection.

### Modes siege-class

**JK3MP** Cmd_SiegeClass_f resolves team and class, attempts SetTeam and validates legality before applying the switch. No JKX client command reaches an equivalent admission or equipment path. Raven allows pending spectators, preserves score around suicide to release flags and calls ClientBegin for eligible previous spectators after temporary spectating. OpenJK enables a five-second switch guard commented out in the release. Importing team names supplies neither class validation nor kit grants.

## Frame and lifetime discovery

This source pass compares the two Raven game trees at `85f5846` and `d71d53e` with OpenJK `260c59c2` and inherited openQ4 `9453fe45b`. Only the definitions selected by native discovery are counted. The register keeps every new proposal pending.

The SP and Outcast MP console wrappers format arguments before forwarding them. The inherited [Printf](../../src/game/Game_local.cpp "idGameLocal::Printf") and [Error](../../src/game/Game_local.cpp "idGameLocal::Error") handle output and error delivery. The original Outcast MP wrappers use unbounded formatting. Q4 bounds the buffer and can downgrade declaration validation errors. The review covers delivery only, including no claim of matching fatal error levels.

Both campaigns keep a parallel INUS bitset. Resolverator traced Spawn to [RegisterEntity](../../src/game/Game_local.cpp "idGameLocal::RegisterEntity") and entity destruction to [UnregisterEntity](../../src/game/Game_local.cpp "idGameLocal::UnregisterEntity"). Q4 clears the slot and generation and updates the free index. [SaveGame](../../src/game/Game_local.cpp "idGameLocal::SaveGame") pairs each slot with its spawn ID. Restoring those references replaces reconstructing in-use bits. The debug consistency assertion only checks the duplicated retail state. The separate LCKD payload stores player lock. JKX sets `script_player_locked` in [PlayerEvents](../../src/game/jkx/script/PlayerDispatch.inl), and idEntity saves and restores spawnArgs. Check a locked save and a reused entity slot independently.

The SP frame also polls voice volume and named locations for pending tasks, advances model frames outside shader control and refreshes alerts. A stationary thermal and a pushed key can repopulate cleared events, and lit saber visibility is renewed. Compare the first tick across an alert clear before granting renewal credit. On guilt timer expiry both campaigns can stop scripting, delay respawn by two seconds and make allies vulnerable. The failure text differs. Test expiration during active dialogue separately from ordinary death. The indexed Outcast SP and Academy MP deferred navigation builders have an architectural replacement in [LoadMap](../../src/game/Game_local.cpp "idGameLocal::LoadMap"), which consumes prebuilt AAS data. This only accounts for making navigation available. Failed-edge updates, dynamic path changes and actor policy require separate review.

## Match lifecycle discovery

The multiplayer `g_log` weapon counters aggregate diagnostics by attacker, weapon and damage type. LOGGING_WEAPONS guards the increments. Clearing them on slot changes and timestamped G_LogPrintf output do not award points. LogExit additionally queues intermission and remains in scope. StripEd and StringEd marker wrappers support localized messages. Inspect the final translated text separately from the format token.

Both MP games count participants, choose follow slots, sort scores and derive vote eligibility together. Resolverator traced [UpdatePlayerRanks](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::UpdatePlayerRanks") to CommonRun, disconnect and scoreboard paths. [ScoreIsTied](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::ScoreIsTied") reads team totals or scans eligible players directly to avoid stale ranks. Raven first requires two players. Check an empty team match, negative frags and a score change on the final tick. Classic [DrawScoreboard](../../src/game/jkx/mp/hud/ClassicHud.cpp "jkxClassicMatchHud::DrawScoreboard") reads match rows without reproducing the retail score request and broadcast protocol. Ranking side effects remain a separate proposal.

Resolverator traced [CheckVote](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::CheckVote") to multiplayer Run. Q4 freezes voter count, validates kick identity and waits two seconds after passage. Compare disconnect and slot reuse before execution. Raven also runs independent red and blue ballots with leader selection. Academy has a separate team execution deadline. Global voting cannot establish team-vote parity. Both games advertise password requirements on cvar changes. OpenJK Academy also replaces percent signs. Check the advertised state and Outcast team shader remap notifications separately from native cvar storage.

Q4 [Run](../../src/game/mp/GameState.cpp "rvGameState::Run") schedules GAMEREVIEW and NEXTGAME. Raven moves clients to the intermission origin, releases follow state and tests readiness and rotation. Compare a dead player, a follower and a late joiner through review. Academy also ejects vehicle occupants. Free flight via [SpectateFreeFly](../../src/game/Player.cpp "idPlayer::SpectateFreeFly") cannot prove this transition. Inherited [PromoteFromQueue](../../src/game/mp/Duel.cpp "rvDuelGameState::PromoteFromQueue") fills empty seats in order. Academy Power Duel admission caps each role. Raven additionally removes a role when more than three players are active. This does not resolve Outcast tournament rotation or exceptional overfill. Siege selects a team and class start then falls back to general spawns. Preserve the retail vertical offset as a separate check.

Private challenged duels are distinct from tournament seats. Both retail command handlers trace a challenge in eligible matches. The player weapon-selection impulse reaches [ToggleSaber](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::ToggleSaber"). MP consumes a toggle while the hilt is away. Academy can knock the thrown hilt down and checks grip before relighting. Test both while airborne and held. Outcast item checks include deployment traces. [Holdable checks](../../src/game/jkx/mp/Holdable.h) cover equipment eligibility and health limits. Verify obstructed placement separately.

## Team and flag discovery

Both MP references publish flag status through config strings. Resolverator confirmed Pickup, Spawn and ResetFlag reach [SetFlagState](../../src/game/mp/GameState.cpp "rvCTFGameState::SetFlagState"). Q4 replicates the server state. [ResetFlag](../../src/game/Item.cpp "rvItemCTFFlag::ResetFlag") clears possession, removes dropped tokens and restores bases per powerup. Compare a capture with the other flag absent before assuming retail two-flag reset. [GameStateChanged](../../src/game/mp/GameState.cpp "rvCTFGameState::GameStateChanged") compares old and new states and schedules listener-relative announcements. Raven uses global team events including a ten-second repeat gate on take. Exercise a drop and rapid retake with a spectator. Actor-attributed messages, lead changes and periodic team location reports require separate checks.

Outcast's team predicate feeds target filtering. [OnSameTeam](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::OnSameTeam") adds paired combatants in Power Duel. Opposing teams and descriptive team names also feed scoring and reports. Player damage calls [NoteDamage](../../src/game/mp/ClassicRules.cpp "rvClassicRules::NoteDamage") to timestamp an enemy hit on a flag carrier. The inherited rule needs classic flag rules unless Academy CTF enables it explicitly. Verify a protection award on either side of the time limit. No live match credit is implied.

## Consolidated discovery scope

### Scope modes-auto-team

**Choose the smaller team and break ties by score** · `modes.auto-team`

Resolverator traces idMultiplayerGame::AutoJoinTeam to JoinTeam, Spawn and UserInfoChanged. Native player counting does not establish the Raven lower-score tiebreak and final blue choice.

- **JK2SP** · excluded · Outcast SP PickTeam always returns TEAM_FREE.
- **JK2MP** · applies · Outcast PickTeam compares TeamCount before blue and red teamScores on automatic admission. `game/g_client.c:PickTeam`
- **JK3SP** · excluded · Academy campaign NPC allegiance is authored without competitive team totals.
- **JK3MP** · applies · Academy PickTeam breaks size ties by score with blue as the equal-score default. `game/g_client.c:PickTeam`

Discovery evidence in [client death and team discovery](jkx-combat-source-inventory.md#client-death-and-team-discovery).

### Scope modes-force-team-eligibility

**Classify Force users before assigning a side and loadout** · `modes.force-team-eligibility`

WP_HasForcePowers has a visible classification boundary at Levitation rank two. ClientSpawn consumes it to select a side and inventory after the independent server-wide mode veto.

- **JK2SP** · excluded · Outcast SP Force ranks do not choose a multiplayer side.
- **JK2MP** · excluded · Outcast MP lacks the g_jediVmerc assignment pass.
- **JK3SP** · excluded · Academy SP Levitation progression does not classify the player as a mercenary.
- **JK3MP** · applies · WP_HasForcePowers ignores rank-one Levitation alone when ClientSpawn considers SetTeam or the saber-only loadout. `game/w_force.c:WP_HasForcePowers`

Discovery evidence in [equipment utility discovery](jkx-weapon-source-inventory.md#equipment-utility-discovery).

### Scope modes-initial-start

**Prefer the marked first start for a local player** · `modes.initial-start`

ClientSpawn latches initialSpawn before trying a marked origin. modes.start-occupancy covers blocking only. Normal distance selection runs on fallback and later lives.

- **JK2SP** · excluded · Outcast campaign entry follows authored spawn targets without a local-client first-life latch.
- **JK2MP** · applies · Outcast SelectInitialSpawnPoint checks the marked spot, then ClientSpawn retries prohibited participant types. `game/g_client.c:SelectInitialSpawnPoint`
- **JK3SP** · excluded · Academy campaign starts use transition targets rather than localClient and initialSpawn.
- **JK3MP** · applies · Academy SelectInitialSpawnPoint passes team and bot eligibility to the fallback outside dedicated Duel and Siege paths. `game/g_client.c:SelectInitialSpawnPoint`

Discovery evidence in [spawn and session discovery](jkx-modes-source-inventory.md#spawn-and-session-discovery).

### Scope modes-intermission-pose

**Move clients to the intermission camera and release follow state** · `modes.intermission-pose`

MoveClientToIntermission releases follow and clears combat state on entry. modes.exit determines when limits end play. Spectator spawning only reuses the camera.

- **JK2SP** · excluded · Outcast SP mission completion uses script and camera ownership rather than match intermission.
- **JK2MP** · applies · Outcast BeginIntermission relocates clients and clears transient player effects. `game/g_main.c:MoveClientToIntermission`
- **JK3SP** · excluded · Academy SP mission transitions do not convert match clients to intermission observers.
- **JK3MP** · applies · Academy MoveClientToIntermission leaves follow and resets combat presentation before review. `game/g_main.c:MoveClientToIntermission`

Discovery evidence in [match lifecycle discovery](jkx-modes-source-inventory.md#match-lifecycle-discovery).

### Scope modes-intermission-ready

**Latch each client’s request to leave intermission** · `modes.intermission-ready`

ClientIntermissionThink tracks fresh button edges and suppresses firing and speech. CheckIntermissionExit consumes readyToExit separately from entry positioning and score limits.

- **JK2SP** · excluded · Outcast ClientCinematicThink handles scripted cinematics without an intermission electorate.
- **JK2MP** · applies · Outcast latches attack or use-holdable presses until the exit review. `game/g_active.c:ClientIntermissionThink`
- **JK3SP** · excluded · Academy ClientCinematicThink does not vote for a multiplayer level exit.
- **JK3MP** · applies · Academy keeps readyToExit true after the first qualifying button edge. `game/g_active.c:ClientIntermissionThink`

Discovery evidence in [native active client discovery](jkx-player-source-inventory.md#native-active-client-discovery).

### Scope modes-jedi-mercenary

**Disable incompatible Jedi versus mercenary rules** · `modes.jedi-mercenary`

AllForceDisabled checks the server mask alongside game type and saber-only policy. This can switch off g_jediVmerc before any individual team or weapon assignment.

- **JK2SP** · excluded · Outcast SP Force availability cannot disable a server match setting.
- **JK2MP** · excluded · Outcast MP does not expose the Academy Jedi versus mercenary compatibility switch.
- **JK3SP** · excluded · Academy campaign Force restrictions do not run the competitive mode veto.
- **JK3MP** · applies · Academy ClientSpawn disables g_jediVmerc for Holocron, Jedi Master, saber-only or a fully disabled Force mask. `game/g_client.c:AllForceDisabled`

Discovery evidence in [client death and team discovery](jkx-combat-source-inventory.md#client-death-and-team-discovery).

### Scope modes-outcast-ffa-starts

**Filter and rank ordinary Outcast multiplayer starts** · `modes.outcast-ffa-starts`

Outcast retries participant exclusions after selection, then uses distance from the avoid point on ordinary spawns. modes.academy-ffa-starts explicitly excludes this path. Initial and spectator starts have separate precedence.

- **JK2SP** · excluded · Outcast SP SelectSpawnPoint resolves named campaign entry points.
- **JK2MP** · applies · SelectSpawnPoint calls SelectRandomFurthestSpawnPoint for ordinary starts with FL_NO_BOTS and FL_NO_HUMANS retries in ClientSpawn. `game/g_client.c:SP_info_player_start`, `game/g_client.c:SP_info_player_deathmatch`, `game/g_client.c:SelectSpawnPoint`, `game/g_client.c:SelectRandomFurthestSpawnPoint`
- **JK3SP** · excluded · Academy SP entry does not rank FFA spawns against the previous player origin.
- **JK3MP** · excluded · Academy team-aware selection and participant filtering are already in modes.academy-ffa-starts.

Discovery evidence in [spawn and session discovery](jkx-modes-source-inventory.md#spawn-and-session-discovery).

### Scope modes-private-duel

**Challenge and accept a private duel inside an eligible match** · `modes.private-duel`

Cmd_EngageDuel_f traces an opponent and checks an outstanding invitation. modes.duel-start and modes.duel-rotation govern tournaments rather than an in-match challenge.

- **JK2SP** · excluded · Outcast SP saber locks do not initiate private multiplayer duels.
- **JK2MP** · applies · Outcast g_active dispatches the duel command to the targeted player challenge path. `game/g_cmds.c:Cmd_EngageDuel_f`
- **JK3SP** · excluded · Academy scripted duel encounters do not use a client challenge handshake.
- **JK3MP** · applies · Academy Cmd_EngageDuel_f checks match eligibility before accepting the target’s challenge. `game/g_cmds.c:Cmd_EngageDuel_f`

Discovery evidence in [match lifecycle discovery](jkx-modes-source-inventory.md#match-lifecycle-discovery).

### Scope modes-rank-refresh

**Recompute ranks, ties, default follow targets and electorates** · `modes.rank-refresh`

Resolverator traced UpdatePlayerRanks to CommonRun, disconnect and scoreboard consumers. CalculateRanks additionally rebuilds voting and spectator lists after membership or score changes. modes.scoring covers the points awarded.

- **JK2SP** · excluded · Outcast SP AddScore has no connected-client rank or voting lists.
- **JK2MP** · applies · Outcast CalculateRanks updates follow slots and voting-client counts alongside standings. `game/g_main.c:CalculateRanks`
- **JK3SP** · excluded · Academy SP progression has no sorted multiplayer roster or follow slots.
- **JK3MP** · applies · Academy CalculateRanks reconciles tied standings and participant eligibility across match changes. `game/g_main.c:CalculateRanks`

Discovery evidence in [match lifecycle discovery](jkx-modes-source-inventory.md#match-lifecycle-discovery).

### Scope modes-spectator-start

**Place joining spectators at intermission origin and facing** · `modes.spectator-start`

ClientSpawn selects the spectator branch before team, initial and ordinary spawn selection. FindIntermissionPoint supplies the pose without invoking MoveClientToIntermission. Current idGameLocal::SelectSpawnPoint returns a random spot for spectators.

- **JK2SP** · excluded · Outcast campaign camera ownership lacks TEAM_SPECTATOR joins.
- **JK2MP** · applies · Outcast SelectSpectatorSpawnPoint resolves intermission position and angles before CTF and Saga branches. `game/g_client.c:SelectSpectatorSpawnPoint`
- **JK3SP** · excluded · Academy campaign scripted views do not spawn competitive spectators.
- **JK3MP** · applies · Academy SelectSpectatorSpawnPoint precedes Siege and Duel spawn routing. `game/g_client.c:SelectSpectatorSpawnPoint`

Discovery evidence in [spawn and session discovery](jkx-modes-source-inventory.md#spawn-and-session-discovery).

### Scope modes-team-status

**Refresh teammate locations and send timed team updates** · `modes.team-status`

CheckTeamStatus resolves locations and calls TeamplayInfoMessage on TEAM_LOCATION_UPDATE_TIME. This differs from rank sorting and the Siege-only extended stat viewer.

- **JK2SP** · excluded · Outcast SP NPC teams have no client team overlay feed.
- **JK2MP** · applies · Outcast G_RunFrame polls connected red and blue clients for location and team overlay updates. `game/g_team.c:CheckTeamStatus`
- **JK3SP** · excluded · Academy SP companions do not consume multiplayer TeamplayInfoMessage updates.
- **JK3MP** · applies · Academy CheckTeamStatus updates location indexes or zero before issuing team information. `game/g_team.c:CheckTeamStatus`

Discovery evidence in [team and flag discovery](jkx-modes-source-inventory.md#team-and-flag-discovery).

### Scope modes-team-vote

**Resolve team ballots by team electorate and deadline** · `modes.team-vote`

Both G_RunFrame loops check red and blue separately. Native CheckVote handles a global electorate. presentation.vote draws feedback without deciding the result.

- **JK2SP** · excluded · Outcast campaign squad leaders do not depend on team votes.
- **JK2MP** · applies · Outcast CheckTeamVote compares team counts, expires ballots and can execute SetLeader. `game/g_main.c:CheckTeamVote`
- **JK3SP** · excluded · Academy campaign teammates do not elect leaders by client ballot.
- **JK3MP** · applies · Academy CheckTeamVote resolves team majorities and G_ClearTeamVote removes the prior team ballot. `game/g_main.c:CheckTeamVote`, `game/g_client.c:G_ClearTeamVote`

Discovery evidence in [client death and team discovery](jkx-combat-source-inventory.md#client-death-and-team-discovery), [match lifecycle discovery](jkx-modes-source-inventory.md#match-lifecycle-discovery).

### Scope modes-vote-withdrawal

**Withdraw a departing client’s active global ballot** · `modes.vote-withdrawal`

G_ClearVote subtracts the recorded side and updates the configstring. This is separate from changing rank electorate totals or resolving a team vote. Resolverator traced the native global CheckVote loop from Run.

- **JK2SP** · excluded · Outcast SP has no active server ballots to withdraw.
- **JK2MP** · excluded · Outcast retains EF_VOTED across spawn without a pers.vote tally reversal on disconnect.
- **JK3SP** · excluded · Academy SP has no global vote counter on campaign transitions.
- **JK3MP** · applies · Academy SetTeam and ClientDisconnect call G_ClearVote to retract a live yes or no vote. `game/g_client.c:G_ClearVote`

Discovery evidence in [client death and team discovery](jkx-combat-source-inventory.md#client-death-and-team-discovery).

## JKX reverse scope

### Reverse modes-siege-brush-damage

**Reject protected or ineligible hits on destructible objectives** · `modes.siege-brush-damage`

jkxSiegeBrush::Damage filters attacking team and damage type before idEntity damage. world.breakable-brush owns destruction and combat.siege-heavy-melee covers a class exception. The reverse target is Academy MP only.

- **JK2SP** · applies · G_Damage checks the saber-only and heavy damage flags on campaign targets. `game/g_combat.cpp:G_Damage`
- **JK2MP** · applies · G_Damage rejects allied teamnodmg hits unless g_ff_objectives permits them. No Academy class test follows. `game/g_combat.c:G_Damage`
- **JK3SP** · applies · G_Damage retains the campaign heavy-weapon and saber-only filters. `game/g_combat.cpp:G_Damage`
- **JK3MP** · applies · G_Damage handles teamnodmg and weapon restrictions including non-client ownership. JKX checks player teams and a damage-definition list. `game/g_combat.c:G_Damage`

JKX caller evidence in `reverseDiscovery` under `modes.siege-brush-damage` covers `jk3mp`.

### Reverse modes-siege-pain-trigger

**Fire a breakable brush pain target before destruction** · `modes.siege-pain-trigger`

ApplyDamage calls jkxSiegeBrush::Pain separately from Killed. Its debounce and attacker selection can trigger targets while collision remains intact. SP activators require distinct bindings.

- **JK2SP** · applies · funcBBrushPain fires paintarget with the stored activator and invokes the pain behavior. `game/g_breakable.cpp:funcBBrushPain`
- **JK2MP** · excluded · Outcast MP registers an empty BreakableBrushPain callback. Its destruction target is distinct.
- **JK3SP** · applies · funcBBrushPain checks the pain deadline before activation and BSET_PAIN. `game/g_breakable.cpp:funcBBrushPain`
- **JK3MP** · applies · funcBBrushPain prefers the activator and falls back to a client attacker. JKX requires a player attacker. `game/g_mover.c:funcBBrushPain`

JKX caller evidence in `reverseDiscovery` under `modes.siege-pain-trigger` covers `jk3mp`.

## Retail-first discovery

### Retail first netplay

Trace game rules and client protocol consumers independently. Native snapshot delivery cannot establish retail scoring, command acceptance or team policy.

- excluded · JK2SP × 1, JK3SP × 1 · `G_InitWorldSession`. Both campaign G_InitWorldSession implementations are empty. They do not execute the MP gametype reset rule.
- supporting `modes.session` · JK2MP × 1, JK3MP × 1 · `G_InitWorldSession`. Check whether saved session metadata remains valid before loading per-client session data.
- supporting `modes.team-status` · JK2MP × 4, JK3MP × 4 · `SortClients`, `Team_GetLocation`, `Team_GetLocationMsg`, `TeamplayInfoMessage`. Locate teammates and construct the team status payload or its client ordering.
- new `modes.team-spawn` · JK2MP × 1 · `SelectSagaSpawnPoint`. Outcast ClientSpawn resolves the Saga faction start appropriate to the team.
- supporting `modes.ctf` · JK2MP × 12, JK3MP × 11 · `OtherTeamName`, `TeamColorString`, `Team_InitGame`. Initialize team flag state, register CTF starts, handle dropped flag cleanup and route team-item touches. Formatting and gesture helpers only support those transitions.

## Retail-first scope review

### Scope modes-chat

**Route chat to eligible recipients** · `modes.chat`

Native multiplayer chat can carry text. Recipient filtering precedes Classic HUD display.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · applies · Cmd_GameCommand_f - Route text or fixed command messages to all players, allies or an addressed client. `game/g_cmds.c:Cmd_GameCommand_f`, `game/g_cmds.c:Cmd_Say_f`, `game/g_cmds.c:Cmd_Tell_f`, `game/g_cmds.c:G_Say`, `game/g_cmds.c:G_SayTo`
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · Cmd_GameCommand_f - Route text or fixed command messages to all players, allies or an addressed client. `game/g_cmds.c:Cmd_GameCommand_f`, `game/g_cmds.c:Cmd_SayTeam_f`, `game/g_cmds.c:Cmd_Say_f`, `game/g_cmds.c:Cmd_Tell_f`, `game/g_cmds.c:G_Say`, `game/g_cmds.c:G_SayTo`, `game/g_svcmds.c:Svcmd_Say_f`

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay).

### Scope modes-dispenser-transfer

**Choose a dispenser recipient and grant supplies** · `modes.dispenser-transfer`

Use on a teammate is distinct from weapon.dispenser item spawning and from health pickup caps.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · excluded · the Outcast holdable table does not supply the Academy health or ammo dispenser.
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · G_CanUseDispOn - Check recipient eligibility and grant health or ammunition on dispenser use. `game/g_utils.c:G_CanUseDispOn`, `game/g_utils.c:G_UseDispenserOn`

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope modes-intermission-camera

**Choose the intermission camera and facing** · `modes.intermission-camera`

Q4 match transitions still need a camera. Selecting an authored point precedes placing clients under modes.intermission-pose.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · applies · FindIntermissionPoint - Choose intermission origin, fallback spawn and target-facing view before applying the player pose. `game/g_main.c:FindIntermissionPoint`
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · FindIntermissionPoint - Choose intermission origin, fallback spawn and target-facing view before applying the player pose. `game/g_main.c:FindIntermissionPoint`

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope modes-map-rotation

**Choose a compatible next map** · `modes.map-rotation`

Native map cycling and arena declarations are inputs. Eligibility is separate from a Duel win limit.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · applies · G_DoesMapSupportGametype - Parse arena mode eligibility and choose a compatible next map for rotation or a vote. `game/g_bot.c:G_DoesMapSupportGametype`, `game/g_bot.c:G_GetArenaInfoByMap`, `game/g_bot.c:G_GetMapTypeBits`, `game/g_bot.c:G_LoadArenas`, `game/g_bot.c:G_LoadArenasFromFile`, `game/g_bot.c:G_RefreshNextMap`
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · BG_GetGametypeForString - Convert an arena mode string for game-type caching and vote validation. `game/bg_misc.c:BG_GetGametypeForString`, `game/g_bot.c:G_DoesMapSupportGametype`, `game/g_bot.c:G_GetArenaInfoByMap`, `game/g_bot.c:G_GetMapTypeBits`, `game/g_bot.c:G_LoadArenas`, `game/g_bot.c:G_LoadArenasFromFile`, `game/g_bot.c:G_RefreshNextMap`

Discovery evidence in [retail first botlib](jkx-bots-source-inventory.md#retail-first-botlib), [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope modes-master-saber

**Spawn and recover the master saber** · `modes.master-saber`

Native item activation would need neutral hilt ownership and respawn independent of modes.jedi-master power restrictions.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · applies · JMSaberThink - Install the neutral saber pickup and maintain its touch and respawn behavior. `game/g_client.c:JMSaberThink`, `game/g_client.c:JMSaberTouch`, `game/g_client.c:SP_info_jedimaster_start`
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · JMSaberThink - Install the neutral saber pickup and maintain its touch and respawn behavior. `game/g_client.c:JMSaberThink`, `game/g_client.c:JMSaberTouch`, `game/g_client.c:SP_info_jedimaster_start`, `game/g_client.c:SelectRandomDeathmatchSpawnPoint`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope modes-match-identity

**Cache level and game type identity** · `modes.match-identity`

JKX title dispatch derives a variant. Match name and game type caching has separate consumers.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · excluded · G_RegisterCvars validates g_gametype and G_InitBots reads mapname from server information. No Academy level-wide map name and game type cache is populated.
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · G_CacheGametype - Resolve level and gametype strings for match consumers before mode-specific checks. `game/g_main.c:G_CacheGametype`, `game/g_main.c:G_CacheMapname`

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope modes-match-vote

**Accept a global vote and count ballots** · `modes.match-vote`

Q4 voting is a candidate. Global request eligibility differs from team voting and client withdrawal.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · applies · Cmd_CallVote_f - Check permitted vote commands, ballot eligibility and rule-limit changes separately from team votes. `game/g_cmds.c:Cmd_CallVote_f`, `game/g_cmds.c:Cmd_Vote_f`
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · Cmd_CallVote_f - Check permitted vote commands, ballot eligibility and rule-limit changes separately from team votes. `game/g_cmds.c:Cmd_CallVote_f`, `game/g_cmds.c:Cmd_Vote_f`, `game/g_cmds.c:G_VoteCapturelimit`, `game/g_cmds.c:G_VoteFraglimit`, `game/g_cmds.c:G_VoteTimelimit`, `game/g_cmds.c:G_VoteWarmup`, `game/g_cmds.c:Svcmd_ToggleAllowVote_f`

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay).

### Scope modes-objective-award

**Award points to the winning objective team** · `modes.objective-award`

SiegeTarget activates targets. Team victory payout belongs to the scoring path.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · applies · AddSagaWinningTeamPoints - Credit eligible members of the winning side independently of round activation. `game/g_saga.c:AddSagaWinningTeamPoints`
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · AddSiegeWinningTeamPoints - Credit eligible members of the winning side independently of round activation. `game/g_saga.c:AddSiegeWinningTeamPoints`

Discovery evidence in [retail first encounters](jkx-systems-source-inventory.md#retail-first-encounters).

### Scope modes-objective-notice

**Notify clients of completed objectives** · `modes.objective-notice`

SiegeTarget server activation precedes client visibility and payload selection.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · applies · BroadcastObjectiveCompletion - Select the receiving clients and transmit the completed team objective. `game/g_saga.c:BroadcastObjectiveCompletion`
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · BroadcastObjectiveCompletion - Select the receiving clients and transmit the completed team objective. `game/g_saga.c:BroadcastObjectiveCompletion`

Discovery evidence in [retail first encounters](jkx-systems-source-inventory.md#retail-first-encounters).

### Scope modes-saga-notice

**Broadcast Saga objective and round results** · `modes.saga-notice`

Saga-specific message encoding covers both objective and round results. SiegeTarget provides no Outcast message contract.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · applies · SagaBroadcast_OBJECTIVECOMPLETE - Notify the team and client of objective and round completion through the Saga message path. `game/g_saga.c:SagaBroadcast_OBJECTIVECOMPLETE`, `game/g_saga.c:SagaBroadcast_ROUNDOVER`
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · excluded · Academy uses the Siege message contract under modes.objective-notice.

Discovery evidence in [retail first encounters](jkx-systems-source-inventory.md#retail-first-encounters).

### Scope modes-saga-round

**Run Outcast Saga objectives and rounds** · `modes.saga-round`

Academy SiegeTarget is gated by SiegeJK3MP. The Saga script graph and finish decision require separate review.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · applies · InitSagaMode - Load the map .saga file only for GT_SAGA and advance the corresponding team objective chain to the winning condition. `game/g_saga.c:InitSagaMode`, `game/g_saga.c:SP_info_saga_objective`, `game/g_saga.c:SagaObjectiveCompleted`, `game/g_saga.c:SagaRoundComplete`, `game/g_saga.c:StripTabs`, `game/g_saga.c:UseSagaTarget`, `game/g_saga.c:sagaTriggerUse`
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · excluded · Academy runs the separate Siege state machine.

Discovery evidence in [retail first encounters](jkx-systems-source-inventory.md#retail-first-encounters).

### Scope modes-siege-carry

**Transfer a carried Siege item** · `modes.siege-carry`

SiegeTarget handles activation counts. Carrier ownership and detachment require an item path.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · excluded · Outcast Saga uses its own objective graph without Academy Siege classes and carried items.
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · SP_misc_siege_item - Bind a mission item to an eligible carrier and manage its use and release separately from objective counters. `game/g_saga.c:SP_misc_siege_item`, `game/g_saga.c:SiegeItemRemoveOwner`, `game/g_saga.c:SiegeItemThink`, `game/g_saga.c:SiegeItemTouch`, `game/g_saga.c:SiegeItemUse`

Discovery evidence in [retail first encounters](jkx-systems-source-inventory.md#retail-first-encounters).

### Scope modes-siege-definitions

**Load Siege teams and class equipment** · `modes.siege-definitions`

SiegeSpawnRole selects a spawn role. Class definition lookup is upstream of client loadout validation.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · excluded · Outcast Saga uses its own objective graph without Academy Siege classes and carried items.
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · BG_PrecacheSabersForSiegeTeam - Parse class files, team themes, Force selections and equipment tables before validating a client class. `game/bg_saga.c:BG_PrecacheSabersForSiegeTeam`, `game/bg_saga.c:BG_SiegeFindTeamForTheme`, `game/bg_saga.c:BG_SiegeFindThemeForTeam`, `game/bg_saga.c:BG_SiegeGetPairedValue`, `game/bg_saga.c:BG_SiegeLoadClasses`, `game/bg_saga.c:BG_SiegeLoadTeams`, `game/bg_saga.c:BG_SiegeParseClassFile`, `game/bg_saga.c:BG_SiegeParseTeamFile`, `game/bg_saga.c:BG_SiegeSetTeamTheme`, `game/bg_saga.c:BG_SiegeStripTabs`, `game/bg_saga.c:BG_SiegeTranslateForcePowers`, `game/bg_saga.c:BG_SiegeTranslateGenericTable`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope modes-siege-item-damage

**Resolve Siege item pain and death** · `modes.siege-item-damage`

SiegeBrush handles brush damage. Carried objective entities have a different damage lifetime.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · excluded · Outcast Saga uses its own objective graph without Academy Siege classes and carried items.
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · SiegeItemDie - Respond to damage or destruction of the carried or loose objective object independently of a brush target. `game/g_saga.c:SiegeItemDie`, `game/g_saga.c:SiegeItemPain`

Discovery evidence in [retail first encounters](jkx-systems-source-inventory.md#retail-first-encounters).

### Scope modes-siege-item-return

**Return a Siege item to its origin** · `modes.siege-item-return`

A carried item reset has its own origin, timing and effect independent of SiegeTarget completion.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · excluded · Outcast Saga uses its own objective graph without Academy Siege classes and carried items.
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · SiegeItemRespawnEffect - Reset the objective item at its authored point and emit respawn feedback. `game/g_saga.c:SiegeItemRespawnEffect`, `game/g_saga.c:SiegeItemRespawnOnOriginalSpot`

Discovery evidence in [retail first encounters](jkx-systems-source-inventory.md#retail-first-encounters).

### Scope modes-siege-repair

**Repair eligible Siege targets** · `modes.siege-repair`

SiegeBrush damage and breakage do not establish class-gated repair.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · excluded · Outcast Saga uses its own objective graph without Academy Siege classes and carried items.
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · TryHeal - Siege use checks which damaged targets the acting class can repair before restoring health. `game/g_utils.c:TryHeal`

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope modes-siege-round-spawn

**Release queued Siege reinforcements** · `modes.siege-round-spawn`

SiegeSpawnRole determines placement. Reinforcement deadlines determine when spawning is allowed.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · excluded · Outcast Saga uses its own objective graph without Academy Siege classes and carried items.
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · SiegeRespawn - At round start, switch to siegeDesiredTeam when it differs from sessionTeam and call ClientSpawn otherwise. `game/g_saga.c:SiegeRespawn`

Discovery evidence in [retail first encounters](jkx-systems-source-inventory.md#retail-first-encounters).

### Scope modes-siege-switch

**Transfer teams between Siege rounds** · `modes.siege-switch`

Changing team membership on round turnover differs from choosing spawn roles and ordinary team commands.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · excluded · Outcast Saga uses its own objective graph without Academy Siege classes and carried items.
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · SiegeClearSwitchData - Carry side-switch state into the next round and clear it after assignment. `game/g_saga.c:SiegeClearSwitchData`, `game/g_saga.c:SiegeDoTeamAssign`, `game/g_saga.c:SiegeTeamSwitch`

Discovery evidence in [retail first encounters](jkx-systems-source-inventory.md#retail-first-encounters).

### Scope modes-siege-undo

**Revoke Siege objective completion** · `modes.siege-undo`

SiegeTarget guards completed activations. Reopening authored objectives needs its own transition.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · excluded · Outcast Saga uses its own objective graph without Academy Siege classes and carried items.
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · SP_info_siege_decomplete - Reverse an already completed objective when the authored decomplete trigger fires. `game/g_saga.c:SP_info_siege_decomplete`, `game/g_saga.c:decompTriggerUse`

Discovery evidence in [retail first encounters](jkx-systems-source-inventory.md#retail-first-encounters).

### Scope modes-spectator-follow

**Enter and cycle spectator follow** · `modes.spectator-follow`

Native spectating is a candidate for following. Classic HUD reads the viewed actor after target selection.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · applies · SpectatorClientEndFrame - ClientEndFrame copies the followed player state or leaves follow mode if the subject is no longer valid. `game/g_active.c:SpectatorClientEndFrame`, `game/g_cmds.c:Cmd_FollowCycle_f`, `game/g_cmds.c:Cmd_Follow_f`
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · SpectatorClientEndFrame - ClientEndFrame copies the followed player state or leaves follow mode if the subject is no longer valid. `game/g_active.c:SpectatorClientEndFrame`, `game/g_cmds.c:Cmd_FollowCycle_f`, `game/g_cmds.c:Cmd_FollowNext_f`, `game/g_cmds.c:Cmd_FollowPrev_f`, `game/g_cmds.c:Cmd_Follow_f`

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay), [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope modes-suicide

**Admit a multiplayer suicide request** · `modes.suicide`

Match command restrictions are independent of idPlayer lethal damage.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · applies · Cmd_Kill_f - Apply match and spectator restrictions before resolving an intentional self-kill. `game/g_cmds.c:Cmd_Kill_f`
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · Cmd_Kill_f delegates directly to G_Kill for suicide eligibility and execution. `game/g_cmds.c:Cmd_Kill_f`, `game/g_cmds.c:G_Kill`

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay).

### Scope modes-team-change

**Request or force a team change** · `modes.team-change`

Native team membership and notices differ from modes.auto-team tie breaking.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · applies · BroadcastTeamChange - Validate a requested team switch and broadcast the resulting team or spectator transition. `game/g_cmds.c:BroadcastTeamChange`, `game/g_cmds.c:Cmd_Team_f`, `game/g_svcmds.c:Svcmd_ForceTeam_f`
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · BroadcastTeamChange - Validate a requested team switch and broadcast the resulting team or spectator transition. `game/g_cmds.c:BroadcastTeamChange`, `game/g_cmds.c:Cmd_Team_f`, `game/g_svcmds.c:Svcmd_ForceTeam_f`

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay).

### Scope modes-team-leader

**Select and replace a team leader** · `modes.team-leader`

Team leader choice governs command authority after team changes, separately from voting.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · applies · TeamLeader - SetTeam searches current team leadership before transferring leader status. `game/g_client.c:TeamLeader`, `game/g_main.c:CheckTeamLeader`, `game/g_main.c:PrintTeam`, `game/g_main.c:SetLeader`
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · TeamLeader - SetTeam searches current team leadership before transferring leader status. `game/g_client.c:TeamLeader`, `game/g_main.c:CheckTeamLeader`, `game/g_main.c:PrintTeam`, `game/g_main.c:SetLeader`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion), [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope modes-team-spawn

**Select authored team and Saga starts** · `modes.team-spawn`

SiegeSpawnRole and FFA placement require distinct evidence for authored team filtering outside ordinary CTF.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · applies · SP_info_player_imperial - Register faction and team starts for subsequent spawn selection. `game/g_client.c:SP_info_player_imperial`, `game/g_client.c:SP_info_player_rebel`, `game/g_team.c:SelectSagaSpawnPoint`
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · SP_info_player_start_blue - Register faction and team starts for subsequent spawn selection. `game/g_client.c:SP_info_player_start_blue`, `game/g_client.c:SP_info_player_start_red`

Discovery evidence in [retail first netplay](jkx-modes-source-inventory.md#retail-first-netplay), [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope modes-team-task

**Publish Outcast team task changes** · `modes.team-task`

Userinfo synchronization is only transport for an Outcast client task selection.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · applies · Cmd_TeamTask_f - Store the Outcast team task in userinfo and notify the client-info consumer. `game/g_cmds.c:Cmd_TeamTask_f`
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · excluded · Cmd_TeamTask_f is compiled out and the command table entry is commented out.

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay).

### Scope modes-voice-command

**Route voice commands and taunts** · `modes.voice-command`

Bot chat and native text routing do not establish client voice recipients or restrictions.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · applies · Cmd_VoiceTaunt_f - Route Outcast team, tell or taunt cues and Academy team voice events separately from text chat. `game/g_cmds.c:Cmd_VoiceTaunt_f`, `game/g_cmds.c:Cmd_VoiceTell_f`, `game/g_cmds.c:Cmd_Voice_f`, `game/g_cmds.c:G_Voice`, `game/g_cmds.c:G_VoiceTo`
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · Cmd_VoiceCommand_f - Route Outcast team, tell or taunt cues and Academy team voice events separately from text chat. `game/g_cmds.c:Cmd_VoiceCommand_f`

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay).

### Scope modes-vote-kick

**Resolve a kick vote target** · `modes.vote-kick`

Q4 ballot counting is downstream of name and slot validation.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · applies · Cmd_CallVote_f accepts kick and clientkick inline. `game/g_cmds.c:Cmd_CallVote_f`
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · G_VoteClientkick - Resolve a valid client slot or matching name before queuing a kick vote. `game/g_cmds.c:G_VoteClientkick`, `game/g_cmds.c:G_VoteKick`

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay).

### Scope modes-vote-map

**Validate map and game type votes** · `modes.vote-map`

Native voting accepts a request before map compatibility and next-map handling are reconciled.

- **JK2SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK2MP** · applies · Cmd_CallVote_f validates nextmap and preserves rotation across map changes. `game/g_cmds.c:Cmd_CallVote_f`
- **JK3SP** · excluded · campaign scripts and objectives do not use team match rules.
- **JK3MP** · applies · G_VoteGametype - Validate arena and mode requests or prepare nextmap and restart commands before voting. `game/g_cmds.c:G_VoteGametype`, `game/g_cmds.c:G_VoteMap`, `game/g_cmds.c:G_VoteMapRestart`, `game/g_cmds.c:G_VoteNextmap`

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay).

## Retail-first implementation review

Source comparison against `3f31f11e2`. Each block names the primary implementation under review. The linked scope lists the retail functions and variant exclusions. A primary owner does not establish a one-to-one binding for every helper. Runtime tests and unconfirmed axes remain separate.

### Implementation modes-chat

[Route chat to eligible recipients](#scope-modes-chat)

- **JK2MP, JK3MP** · partial · `modes.chat.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::ProcessChatMessage`. Reliable chat requests reach ProcessChatMessage, which filters global, spectator and team recipients and muted senders. Direct tell and fixed command routing need comparison.

### Implementation modes-dispenser-transfer

[Choose a dispenser recipient and grant supplies](#scope-modes-dispenser-transfer)

- **JK3MP** · missing. ApplyImpulseCommand handles personal medical items without an aimed dispenser transfer to another player.

### Implementation modes-intermission-camera

[Choose the intermission camera and facing](#scope-modes-intermission-camera)

- **JK2MP, JK3MP** · missing. Arena conversion omits info_player_intermission and the match interface supplies no target-facing intermission camera selection. Ordinary spectator spawns do not implement FindIntermissionPoint.

### Implementation modes-map-rotation

[Choose a compatible next map](#scope-modes-map-rotation)

- **JK2MP, JK3MP** · partial · `modes.map-rotation.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::PickMap`. Server setup calls PickMap to validate si_map against the requested gametype via native map declarations, retaining supported maps. The retail nextmap rotation sequence remains unverified.

### Implementation modes-master-saber

[Spawn and recover the master saber](#scope-modes-master-saber)

- **JK3MP** · missing. JMSaberThink maintains a neutral pickup and its return deadline. JKX MP saber flight (88b7e2fb4) returns a thrown hilt to its owner. No Master mode transfers neutral ownership on touch.
- **JK2MP** · missing. JMSaberThink maintains a neutral pickup and its return deadline. JKX MP saber flight (88b7e2fb4) returns a thrown hilt to its owner. No Master mode transfers neutral ownership on touch.

### Implementation modes-match-identity

[Cache level and game type identity](#scope-modes-match-identity)

- **JK3MP** · partial · `modes.match-identity.mp.owner1` · `src/game/Game_local.cpp:idGameLocal::SetGameType`. SetGameType resets to GAME_SP and delegates non-singleplayer serverInfo types to mpGame.SetGameType. No equivalent map display-name cache established.

### Implementation modes-match-vote

[Accept a global vote and count ballots](#scope-modes-match-vote)

- **JK2MP, JK3MP** · partial · `modes.match-vote.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::ServerCallVote`. The server validates vote requests and starts a native ballot. The Raven command allowlist, vote limit changes and thresholds are separate comparisons.

### Implementation modes-objective-award

[Award points to the winning objective team](#scope-modes-objective-award)

- **JK2MP** · missing. SagaRoundComplete calls AddSagaWinningTeamPoints for the winning side and adds the final objective bonus only to the winner. The only objective chain in JKX is the Academy SiegeTarget path (4810a7b07). Outcast has no Saga mode entry.
- **JK3MP** · missing. SiegeTarget::UseTargets activates target chains without awarding team victory points. Native frag scoring is independent.

### Implementation modes-objective-notice

[Notify clients of completed objectives](#scope-modes-objective-notice)

- **JK2MP** · missing. BroadcastObjectiveCompletion checks the scoring client and team before broadcasting even when no individual award applies. The only objective chain in JKX is the Academy SiegeTarget path (4810a7b07). Outcast has no Saga mode entry.
- **JK3MP** · missing. SiegeTarget records completion and emits a diagnostic line, without broadcasting the objective to the required client recipients.

### Implementation modes-saga-notice

[Broadcast Saga objective and round results](#scope-modes-saga-notice)

- **JK2MP** · missing. SagaBroadcast_OBJECTIVECOMPLETE and SagaBroadcast_ROUNDOVER send broadcast events with team and client fields. JKX has no Saga event producer. The only objective chain in JKX is the Academy SiegeTarget path (4810a7b07). Outcast has no Saga mode entry.

### Implementation modes-saga-round

[Run Outcast Saga objectives and rounds](#scope-modes-saga-round)

- **JK2MP** · missing. InitSagaMode reads the map .saga file in GT_SAGA. No JKX loader initializes the required team objective chain or its win condition. The only objective chain in JKX is the Academy SiegeTarget path (4810a7b07). Outcast has no Saga mode entry.

### Implementation modes-siege-carry

[Transfer a carried Siege item](#scope-modes-siege-carry)

- **JK3MP** · missing. The Siege target counter and brush path have no item carrier handoff, release or attached objective state.

### Implementation modes-siege-definitions

[Load Siege teams and class equipment](#scope-modes-siege-definitions)

- **JK3MP** · partial · `modes.siege-definitions.mp.owner1` · `src/tools/q3converter/Q3Convert.cpp:PublishMultiplayerArena`. PublishMultiplayerArena writes Siege theme names and objective counts. Reading a theme does not yet resolve .team or .scl class equipment.

### Implementation modes-siege-item-damage

[Resolve Siege item pain and death](#scope-modes-siege-item-damage)

- **JK3MP** · missing. Damageable misc_siege_item installs SiegeItemDie. ReadSiege supplies objective targets and solid brushes, with no loose or carried item owner to take damage and invoke item death.

### Implementation modes-siege-item-return

[Return a Siege item to its origin](#scope-modes-siege-item-return)

- **JK3MP** · missing. SiegeItemRespawnEffect uses the item return position. ReadSiege imports named targets and brushes, with no carried item, saved home transform or timed respawn effect.

### Implementation modes-siege-repair

[Repair eligible Siege targets](#scope-modes-siege-repair)

- **JK3MP** · missing. SiegeBrush::Event_Use and Damage handle activation and destruction without a class-qualified repair transfer.

### Implementation modes-siege-round-spawn

[Release queued Siege reinforcements](#scope-modes-siege-round-spawn)

- **JK3MP** · missing. SiegeSpawnRole filters placement. The ordinary respawn path lacks a Siege reinforcement release wave.

### Implementation modes-siege-switch

[Transfer teams between Siege rounds](#scope-modes-siege-switch)

- **JK3MP** · missing. SwitchToTeam handles individual native team changes. No Siege second-round side swap and round assignment state accompanies it.

### Implementation modes-siege-undo

[Revoke Siege objective completion](#scope-modes-siege-undo)

- **JK3MP** · missing. SiegeTarget::Event_Activate refuses completed objectives. UseTargets marks completion without an inverse authored decomplete transition.

### Implementation modes-spectator-follow

[Enter and cycle spectator follow](#scope-modes-spectator-follow)

- **JK2MP, JK3MP** · partial · `modes.spectator-follow.mp.owner1` · `src/game/Player.cpp:idPlayer::SpectateCycle`. UpdateSpectating cycles valid client targets and supports free view. Raven follow alias and team restrictions remain to check.

### Implementation modes-suicide

[Admit a multiplayer suicide request](#scope-modes-suicide)

- **JK2MP, JK3MP** · partial · `modes.suicide.mp.owner1` · `src/game/Player.cpp:idPlayer::Kill`. WantKilled calls idPlayer::Kill. Spectators enter free view and living players receive damage_suicide. Compare private duel and Siege eligibility separately.

### Implementation modes-team-change

[Request or force a team change](#scope-modes-team-change)

- **JK2MP** · partial · `modes.team-change.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::SwitchToTeam`. Native team changes broadcast switches and coordinate player state. Outcast request cooldown and command restrictions are separate.
- **JK3MP** · partial · `modes.team-change.mp.owner2` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::SwitchToTeam`. SwitchToTeam resets Academy CTF client rules before ordinary team transition and notification. Check forced and pending changes independently.

### Implementation modes-team-leader

[Select and replace a team leader](#scope-modes-team-leader)

- **JK2MP, JK3MP** · missing. idMultiplayerGame::TeamLeader returns the leading side by score. No elected team member or automatic replacement for a departing leader is maintained.

### Implementation modes-team-spawn

[Select authored team and Saga starts](#scope-modes-team-spawn)

- **JK2MP** · missing. SP_info_player_imperial and rebel starts are gated on GT_SAGA. Q3Map imports deathmatch, CTF and Siege starts without these Saga faction classes.
- **JK3MP** · partial · `modes.team-spawn.mp.owner1` · `src/game/jkx/mp/CTF.inl:SelectRandomTeamSpawnPoint`. SelectSpawnPoint invokes SelectRandomTeamSpawnPoint for Academy Siege or CTF, filtering roles and occupied starts. Team FFA and all remaining fallback rules need comparison.

### Implementation modes-team-task

[Publish Outcast team task changes](#scope-modes-team-task)

- **JK2MP** · missing. Cmd_TeamTask_f writes the teamtask userinfo key. Native team changes and bot orders do not publish or consume a player task key.

### Implementation modes-voice-command

[Route voice commands and taunts](#scope-modes-voice-command)

- **JK2MP, JK3MP** · partial · `modes.voice-command.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::ProcessVoiceChat`. Native voice requests select team or match delivery and play indexed chat. Raven directed voice tells and taunt choice need separate checks.

### Implementation modes-vote-kick

[Resolve a kick vote target](#scope-modes-vote-kick)

- **JK2MP, JK3MP** · partial · `modes.vote-kick.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::ServerCallPackedVote`. Packed vote intake rejects invalid kick slots and the local host before voting. Resolve Raven name-based selection and target replacement separately.

### Implementation modes-vote-map

[Validate map and game type votes](#scope-modes-vote-map)

- **JK2MP, JK3MP** · partial · `modes.vote-map.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::ServerCallPackedVote`. Packed vote intake validates map and mode through MPVoteMapSupportsGameType. Raven nextmap retention and restart arguments still need review.

## Open outcome review at d4b7b7584

These findings trace the remaining open outcomes to active callers or missing dependencies. Each block identifies the primary owner for comparison. Source findings do not establish runtime verification.

### Review modes-auto-team

- **JK2MP, JK3MP** · Choose the smaller team and break ties by score · partial · `src/game/MultiplayerGame.cpp:idMultiplayerGame::AutoJoinTeam` · `modes.auto-team.mp.review1`. AutoJoinTeam counts active players for admission but ties favor Marine without the retail score comparison. [Prior evidence](#scope-modes-auto-team)

### Review modes-force-team-eligibility

- **JK3MP** · missing. WP_HasForcePowers ignores rank-one Levitation alone when deciding team reassignment in ClientSpawn. JKX validates the Force budget without a Jedi versus mercenary role gate or reassignment. [Prior evidence](#scope-modes-force-team-eligibility)

### Review modes-initial-start

- **JK2MP** · Prefer the marked first start for a local player · missing. SelectSpawnPoint lacks the marked first deathmatch spot and the participant-specific retry. [Prior evidence](#scope-modes-initial-start)
- **JK3MP** · Prefer the marked first start for a local player · partial · `src/game/jkx/jk3mp/Duel.inl:CollectArenaStarts` · `modes.initial-start.mp.review1`. CollectArenaStarts filters occupancy and participant flags. Its role preference and CTF initial starts do not implement a marked first FFA spot. [Prior evidence](#scope-modes-initial-start)

### Review modes-intermission-pose

- **JK2MP, JK3MP** · Move clients to the intermission camera and release follow state · partial · `src/game/mp/GameState.cpp:rvGameState::NewState` · `modes.intermission-pose.mp.review1`. GAMEREVIEW clears ready and carry-over state and forces spectating. It lacks retail placement and effect cleanup at the authored camera. [Prior evidence](#scope-modes-intermission-pose)

### Review modes-intermission-ready

- **JK2MP, JK3MP** · Latch each client’s request to leave intermission · partial · `src/game/MultiplayerGame.cpp:idMultiplayerGame::ServerReviewAdvanceTime` · `modes.intermission-ready.mp.review1`. ServerReviewAdvanceTime latches attack through ServerMarkReviewReady during review. Holdable use and exit timing differ. [Prior evidence](#scope-modes-intermission-ready)

### Review modes-jedi-mercenary

- **JK3MP** · missing. ClientSpawn disables g_jediVmerc for Holocron, Jedi Master, saber-only or a disabled Force mask. The JKX match selector has no Jedi versus mercenary option to restrict. [Prior evidence](#scope-modes-jedi-mercenary)

### Review modes-outcast-ffa-starts

- **JK2MP** · Filter and rank ordinary Outcast multiplayer starts · partial · `src/game/Game_local.cpp:idGameLocal::SelectSpawnPoint` · `modes.outcast-ffa-starts.mp.review1`. The SDK sorts a spawn pool and samples the far half with last-killer bias. Academy participant filtering does not run on this branch. [Prior evidence](#scope-modes-outcast-ffa-starts)

### Review modes-private-duel

- **JK2MP, JK3MP** · Challenge and accept a private duel inside an eligible match · missing. Dedicated Duel contenders have no corresponding in-match targeted challenge command, acceptance deadline or private combat state. [Prior evidence](#scope-modes-private-duel)

### Review modes-rank-refresh

- **JK2MP, JK3MP** · Recompute ranks, ties, default follow targets and electorates · partial · `src/game/MultiplayerGame.cpp:idMultiplayerGame::UpdatePlayerRanks` · `modes.rank-refresh.mp.review1`. UpdatePlayerRanks refreshes standings. Follow slots and the electorate are managed separately without the retail rank-triggered updates. [Prior evidence](#scope-modes-rank-refresh)

### Review modes-spectator-start

- **JK2MP, JK3MP** · Place joining spectators at intermission origin and facing · partial · `src/game/Game_local.cpp:idGameLocal::SelectSpawnPoint` · `modes.spectator-start.mp.review1`. SelectSpawnPoint supplies spectator placement from spawnSpots without resolving the authored intermission camera and facing. [Prior evidence](#scope-modes-spectator-start)

### Review modes-team-status

- **JK2MP, JK3MP** · Refresh teammate locations and send timed team updates · partial · `src/game/MultiplayerGame.cpp:idMultiplayerGame::PublishRemasteredCompetitive` · `modes.team-status.mp.review1`. PublishRemasteredCompetitive resolves teammate locations for native HUD tiles from player positions. No retail periodic server team-overlay payload follows. [Prior evidence](#scope-modes-team-status)

### Review modes-team-vote

- **JK2MP, JK3MP** · Resolve team ballots by team electorate and deadline · missing. CheckVote handles a global ballot. Independent team electorates, deadlines and leader election are absent. [Prior evidence](#scope-modes-team-vote)

### Review modes-vote-withdrawal

- **JK3MP** · Withdraw a departing client’s active global ballot · missing. CheckVote uses the captured electorate. Team departure does not retract a cast yes or no from the active tallies. [Prior evidence](#scope-modes-vote-withdrawal)

### Review modes-siege-brush-damage

- **JK2SP, JK3SP** · Reject protected or ineligible hits on destructible objectives · partial · `src/game/Misc.cpp:idDamagable::Damage` · `modes.siege-brush-damage.sp.review1`. Q3Convert emits campaign saber and heavy restrictions into named damage filters. Damage checks splash and filter keys without the complete retail means-of-death classification. [Prior evidence](#reverse-modes-siege-brush-damage)
- **JK2MP** · missing. G_Damage tests teamnodmg against g_ff_objectives. The Academy SiegeBrush filter does not register Outcast Saga targets. The only objective chain in JKX is the Academy SiegeTarget path (4810a7b07). Outcast has no Saga mode entry. [Prior evidence](#reverse-modes-siege-brush-damage)
- **JK3MP** · Reject protected or ineligible hits on destructible objectives · partial · `src/game/jkx/mp/SiegeBrush.cpp:jkxSiegeBrush::Damage` · `modes.siege-brush-damage.mp.review2`. The Korriban path (d18648548) gates team and heavy hits before native damage. Its damage-name list covers a subset of retail damage classes. [Prior evidence](#reverse-modes-siege-brush-damage)

### Review modes-siege-pain-trigger

- **JK2SP, JK3SP** · Fire a breakable brush pain target before destruction · partial · `src/game/Misc.cpp:idDamagable::Damage` · `modes.siege-pain-trigger.sp.review1`. Nonlethal health loss activates named targets for the converter-supported shield links. General pain behavior scripts and debounce remain absent. [Prior evidence](#reverse-modes-siege-pain-trigger)
- **JK3MP** · Fire a breakable brush pain target before destruction · partial · `src/game/jkx/mp/SiegeBrush.cpp:jkxSiegeBrush::Pain` · `modes.siege-pain-trigger.mp.review2`. Pain checks player damage, wait and debounce before routing the named target. No general ICARUS pain behavior runs here. [Prior evidence](#reverse-modes-siege-pain-trigger)

### Committed stance on respawn

P0, modes.respawn.mp.1 and .3. Outcast 85f5846 ClientSpawn retains ps.fd, while the pending cycle lives outside that data. WP_ForcePowersUpdate caps the committed preference by offense. JKX 44bce91d9 remembered the stance only for Academy. [SpawnToPoint](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::SpawnToPoint") now restores Outcast's committed stance after bot grants. First spawn uses the configured default. Spectator, Speed and queue resets retain their existing owners. No snapshot change.

Release compiled. Combat policy checks cover default, cap and queue reset. Deferred loopback check `--respawn` commits strong before death and expects strong with no pending cycle on the next life.

### Held respawn press

In both MP titles, ClientSpawn sets PMF_RESPAWNED. PmoveSingle clears it when a living command no longer holds attack or use-holdable. PM_CheckJump and ordinary PM_Weapon reject before execution. Saber throw selection precedes this test. JKX samples primary before the first spawn Think. The raw press survives Q4's weapon-change mask. Immediate item impulses respect it, while held world use has separate semantics. A release lets an already-held jump proceed on that command. The existing attack rejection bit carries the veto and the current life distinguishes it from later test denials.

Release D4562B9DFFC7 passed both dedicated loopbacks. Outcast retained strong style 3 after Speed and death. Academy logged 66 authority and 61 fresh client samples with jump and primary suppressed. Both peers first jumped on command 828 and selected death pose 3. Peak player baselines remained 3084 and 3171 bits of 4096. Siege class ownership remains independent.

Three Academy clients also passed spectator exit from standing and crouching, slot reuse and reconnect on the same build. Both server and client observed 100 Force and a cleared Speed deadline on return. SpawnVitalsMP in 77372b79f fixes the previously recorded ordinary cap mismatch. Static checks include 99, 100, 101, 124, 125 and 150 health and separate Duel values. In Outcast, rejecting attack and jump at command 616 restored the ammunition before the next accepted shot at 831. These results cover ordinary respawn. The independent [Siege class grant](jkx-systems-source-inventory.md#academy-siege-class-grant-dependency) still needs a validated class.

The final shared actor build 5CBE2ABB0BE2 repeated both dedicated respawn checks. Outcast retained strong style 3 after death. Academy sampled 66 server and 58 client frames under suppression. Both peers first admitted the held jump on command 942. Baselines remained 3,084 and 3,171 bits respectively out of 4,096.

### Respawn dependencies outside resource reset

The ordinary respawn rule covers resources and transient power state. Recheck two other decisions in their own systems.

- Presentation entity events. In 85f5846 and d71d53e, respawn emits EV_PLAYER_TELEPORT_IN after ClientSpawn. CG_EntityEvent starts positional telein and traces 4,096 units down for the spawn effect. OpenJK Academy moves the event inside ClientSpawn. The inherited fx_spawn precedes KillBox, suppresses repeats for a second and also runs on other entries to SpawnToPoint. Neither original signal nor media is reproduced there.
- Combat protection. Both g_main.c files default g_spawnInvulnerability to 3,000 ms. ClientSpawn sets EF_INVULNERABLE and invulnerableTimer. G_Damage checks the attacking client, expiry and DAMAGE_NO_PROTECTION, and g_active cancels on offensive actions. Horde rally protection has different admission and cancellation. The missing rule cannot be inferred from initial armor or Force values.

After the campaign expression changes, Release EE1556364104 repeated both respawn loopbacks. Outcast retained strong style 3. Academy recorded 65 server and 59 client samples with agreement at command 939. Peak baselines stayed at 3,084 and 3,171 bits.

### W8 Siege profiles

The earlier theme-only finding for `modes.siege-definitions.mp.owner1` is superseded for class lookup. Academy d71d53e and OpenJK codemp/game/bg_saga.c resolve UseTeam, numbered slots and ClassInfo by internal names. ReadSiegeTeam stops at the first missing slot. ReadSiegeClass preserves independent health defaults, explicit zero starting armor, holdable bits and both ammo flags. BindSiegeClasses rejects missing or ambiguous dependencies before publishing either side. ReadMultiplayerArena and PublishMultiplayerArena retain the existing loading-title behavior.

Run `openq4-q3-raven-text-test --siege-profiles` with the original class, team and mission files as individual arguments. The native fixture read 57 classes, 10 teams and all 36 selected slots across three missions. Each side resolved six classes.

| Mission | Extra ammo slots | E-Web slots |
|---|---:|---:|
| Desert | 7 | 1 |
| Hoth | 6 | 1 |
| Korriban | 3 | 0 |

This tests profile parsing and binding. Map declaration publication and server grants still need integrated qualification. Class weapons, Force powers, saber precache, admission, respawn and reserve replication remain open. See [World dependencies](jkx-world-source-inventory.md#w8-siege-class-dependencies).

[W8 weapon identity](jkx-world-source-inventory.md#w8-siege-weapon-identity) extends the profile export with the source weapon mask and global class index. Equipment admission is a separate outcome.

### W8 class admission

The spawn path now resolves the requested siegeclass inside the active team and uses its first slot for an absent or illegal name, following BG_SiegeCheckClassLegality. The server applies class health, armor, seeker, portable shield, medpac, binoculars, sentry and E-Web as available. Spectators receive no class. A team change resolves the new team's slots on spawn. See [World checks](jkx-world-source-inventory.md#w8-siege-class-admission).

This only covers the spawn portion of modes.siege-class. Raven Cmd_SiegeClass_f can initiate a team change, handle spectator deferral and restore the score around suicide. OpenJK enables a five-second guard that was commented out in the original. These switches, weapons and reserves, class powers, big medpac, jetpack, cloak, dispensers and client cap replication still need their own checks. Existing maps require the new Siege class declarations.

### W8 Siege weapon grants

Team admission now supplies supported weapons and their shared ammunition pools. One of 36 authored slots needs an additional weapon. Class switching, powers, unsupported holdables and integrated qualification are still partial. See [class fixture results](jkx-world-source-inventory.md#w8-siege-starting-weapons).

### Private duel authority

Both pinned Cmd_EngageDuel_f implementations (85f5846 and d71d53e8) require a live, nearby saber opponent. OpenJK Academy comments out the busy and cooldown checks. Both JKX arenas retain the release checks. The server traces the challenge, checks reciprocal identity and starts both countdowns. The final five-second assignment on the accepting actor is intentional. The first expired two-second deadline draws both sabers. Match pauses shift deadlines. Range loss cancels the pair. Death resolution awards the survivor health and preserves overheal.

[EngageDuelMP](../../src/game/jkx/mp/PrivateDuel.inl "jkxMultiplayerPlayer::EngageDuelMP") owns eligibility and acceptance. Reliable player events carry state to both clients and late joiners. Campaigns, tournament rotation and snapshot layout are unchanged. The registered outcome covers challenging and accepting. Spectator cleanup, simultaneous deaths, third-party interference and late joins still require live checks.

### Private duel qualification

Release build of 87e0524ef. The staged game DLL and linked module shared SHA-256 `945FA27C0B46241BFF714F4D9D9AEA667EF7B5244F25F3C1032950FD3AF3BE91`. The two-client Vulkan loopback ran muted at 720p on the secondary display with isolated profiles. Run `tools/tests/jkx_mp_prediction.py --private-duel` and repeat with `--academy-contact`.

| Fixture | Invite expires (ms) | Acceptor deadline (ms) | Challenger deadline (ms) |
|---|---:|---:|---:|
| Outcast Pit MP | 28200 | 28472 | 25472 |
| Academy contact | 26424 | 26744 | 23744 |

Both peers observed identical deadlines, reciprocal opponent slots and both countdowns clearing on saber activation. These are server simulation timestamps. The trials ended at the draw and did not verify damage, victory, simultaneous death, abandonment, spectators or third-party interference.

All five native suites passed (combat policy, saber sweep, BSE particle math, BSP and Raven text). Fresh clangd diagnostics reported no errors across nine translation units. The inventory checked 1,941 files without issues. Sourcemap validation used fresh affected targets and cached unchanged targets. The full pre-change resolver scan was stopped before completion.

### S9 private duel resolution

Raven JK2MP g_active.c 1156–1220 and Academy g_active.c 2463–2531 check both participants before declaring a winner. [Private duel execution](../../src/game/jkx/mp/PrivateDuel.inl) lets the authority observe the complete death frame, resolves simultaneous deaths as a draw and restores a living winner up to maximum health without stripping overhealth. Distance, disconnect and spectator exits clear ownership. Third parties remain excluded. Localized messages use the existing match event path. This mode consumes the shared [saber feedback](jkx-saber-source-inventory.md#s9-blades-and-duel-feedback) and leaves player snapshot layout unchanged.

Two-client Vulkan runs passed Outcast victory and spectator exit, plus Academy simultaneous death and disconnect. Both clients cleared the duel. Native policy checks cover third-party exclusion and the 1024-unit separation threshold. A live third participant and distance abort remain unverified. See [S9 qualification](jkx-saber-source-inventory.md#s9-campaign-qualification).

## R4 match data

[R4 Siege teammate reports](jkx-network-source-inventory.md#siege-teammate-reports) carry CFL_STATVIEWER through declaration export, class assignment and owner restore. Clear it on class loss. D8 must verify role switching with freshly converted classes. [R4 standings](jkx-network-source-inventory.md#requested-standings) consume existing counters without changing scoring or award policy.

See [G0 arena respawn and combat settings](jkx-systems-source-inventory.md#g0-arena-respawn-and-combat-settings) for dead input delivery, duel eligibility, falls and Academy wound timing.

### G0 arena metadata

[Source order](jkx-systems-source-inventory.md#g0-arena-source-order) adds rotation keys beside the map name. Authored mode flags, Siege classes and objectives are unchanged.

### G0 rotation consumers

Jedi-Outcast 85f5846 g_bot.c:207,320,1177 and Jedi-Academy d71d53e8 g_bot.c:213,317,1309 load arenas with bots enabled. OpenJK g_bot.c:222 retains forward selection. [SelectArena](../../src/game/mp/MapDatabaseHost.cpp "mpMapDatabaseHost::SelectArena") chooses the next installed supported ordinal for this title, wrapping to the first and staying on a sole compatible entry. A global map restart resamples g_autoMapCycle. A mid-map notice alone does not. A game type vote forces selection even when automatic rotation is off. Native explicit playlists, picks, queues and managed matches retain precedence. An unsupported mode cannot load an incompatible arena. Test prediction against actual advance with sparse ordinals, another title, one supported entry and a forced mode change. Existing maps require regenerated map definitions. Siege bot removal and vote fraglimit policy remain with D. See [settings](jkx-systems-source-inventory.md#g0-arena-warmup-team-labels-and-rotation).

### G0 arena declaration refresh

Run `python tools/build/refresh_arena_defs.py --q4 <Q4-root> --retail <GameData/base> --title jk2 ffa_raven` or use `--title jk3 ffa2 ctf1 duel8` with the Academy base. Both use the native arena-def command and the scene loader's source BSP check, as in 8e2564526. An isolated conversion profile receives the new definitions outside the live declaration search path. The helper requires a native receipt and an exact old body with only optional loading title and source order metadata absent. It copies native output unchanged. Unrelated map edits and conflicts stop publication.

Vulkan conversion on the B580 produced source ordinals 14 for Imperial Labs, 16 for Korriban Tombs, 0 for Imperial Drop Zone and 12 for Abandoned City. All four staged definitions matched their converter outputs byte for byte. Wrong title and edited name controls were refused. No geometry, AAS or lighting changes. This tests map identity for modes.map-rotation, without evidence for automatic selection itself.

### G0 two-client rotation

On the [G0 Vulkan build](jkx-systems-source-inventory.md#g0-two-client-arena-checks), set automatic rotation at startup, with explicit playlists and map picks disabled. A profile-only map database excluded unrelated maps. The eligible Team DM maps requested 8–16 players to distinguish Raven ordering from a player-count filter. Changing g_autoMapCycle mid-map left the forecast intact. Both clients followed FFA2 (16) to CTF1 (0) and back to FFA2, on the same connection. FFA Raven (14) restarted in place with two players. Server predictions matched actual advances. Evidence is under .tmp/jkx/foundations/<arena>/0-0-0/g0/. The CTF1 client logs warn about missing neutral flag strip images. This run exercised Team DM only. Game type votes and explicit playlist precedence need separate coverage.

## G0 Academy Duel admission

[Academy Duel settings](jkx-systems-source-inventory.md#g0-academy-duel-and-public-settings) apply to both queue promotion and human replacement. Skipped challengers keep their position. Power Duel, managed seats and bots retain separate admission. A native packed vote with an explicit limit overrides automatic correction.

### V10 mounted death

Academy codemp/game/g_cmds.c G_Kill applies duel restrictions, then enters player_die directly. The pilot ejection in g_combat.c therefore runs even when a hidden seat protects the player from ordinary hits. After WantKilled and AllowKillCommandMP accept the command, [Kill](../../src/game/Player.cpp "idPlayer::Kill") now shares the existing private duel direct death path for Academy mobile pilots. Outcast keeps its existing arena check. Campaign suicide returns through its own path. Siege and private duel eligibility remain separate reviews.

Tested with the [fighter loopback](../../tools/tests/jkx_fighter_mp.py) using --observer --death --latency 0 --loss-ms 0 and Vulkan. On 4A93A4D5E9F5 there was no release. With E28E5334B875 the dedicated server admitted player1 at 49232, then forced one exit at 55264. Health was negative and both clients saw the pilot detached at X 231.52 while the fighter remained at X 578.

### D0 session identity

The JK2MP 85f5846 and JK3MP d71d53e8 releases use competitive client sessions. JK2SP and JK3SP use G_ReadSessionData for campaign objectives instead (c35233567 and f04c8c80c). Their save layouts and objective transfer remain independent. This pass covers modes.match-identity, modes.session, modes.spectator-start and modes.spectator-follow. No SP implementation credit comes from arena changes.

- **Identity, native.** OpenJK 38e3edc4 added G_CacheMapname for two forms of the map path. Neither is a display title. 0af61e4d added named game types. [LoadMap](../../src/game/Game_local.cpp "idGameLocal::LoadMap") retains the map filename. [SetGameType](../../src/game/Game_local.cpp "idGameLocal::SetGameType") starts from SP and delegates multiplayer validation and DM fallback to Q4. The Academy path consumes the active arena name on transition. No second path cache is required.
- **Session, partial.** Both releases serialize the connected client in G_WriteSessionData. Q4 owns connection slots, native match reset and userinfo. Building on the committed stance handoff in 13bc5b3c9, [SaveDuelSession](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::SaveDuelSession") captures casual human duel wins, losses and the Academy Power Duel role before the old game state disappears. [RestoreDuelSession](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::RestoreDuelSession") consumes the record once after restart or retained admission. Disconnect clears it. A different server run, title, mode or alternate ruleset rejects it. No snapshot or save fields were added. D1 owns team leadership, D5 queue order and D8 Siege class continuity. Check retained and reused client slots across a level change in each mode.
- **Spectator start, common.** Both SelectSpectatorSpawnPoint callers use FindIntermissionPoint before ordinary team routing. [WriteSpectatorStart](../../src/tools/q3converter/Q3Map.cpp "WriteSpectatorStart") emits the first generic camera and its target positions in BSP order on arena conversion. [FindIntermissionPointMP](../../src/game/Player.cpp "FindIntermissionPointMP") samples at most 32 targets as in G_PickTarget. Without a camera the spectator takes one of the farther half of up to 128 unobstructed starts relative to the world origin, with the retail nine-unit lift. Q4 owns the spawn pool, overlap query and camera. Explicit spectator starts bypass its additional hull lift. Existing maps need reconversion to gain camera metadata. D9 and D10 own Siege winning-team views, target2 and round transitions.
- **Follow, partial.** [ServerSpectatorFollow](../../src/game/Player.cpp "idPlayer::ServerSpectatorFollow") validates target identity before the arena userinfo change. Q4 retains disclosure and request limits. Casual arena volunteers use the normal spectator transition, counting a Duel forfeit. Follow without arguments releases the camera. [UpdateSpectating](../../src/game/Player.cpp "idPlayer::UpdateSpectating") cycles on a fresh attack press, allows jump release in the same command and rechecks the selected spawn ID. Native managed matches and Tourney retain their own gates. Check the separate team follow1 and follow2 aliases at D1 and Power Duel rotation at D5. JK2MP losses remain server-side. The additional OpenJK target cooldown checks require separate comparison before adoption.

#### D0 qualification

Release build fd7c9f997 passed the combat policy, saber sweep, Raven text, BSP and material fixtures. New cases cover four-way camera conversion, target limits, stable start ordering, and one-shot session consumption with server, title, mode and Power Duel mismatches. Both mp_match_spectator_follow_contract.py and mp_match_demo_follow_contract.py passed after isolating the demo camera filters from unrelated player input. The command fixture simulates userinfo admission. It does not prove a live transition.

Fresh LLVM 23.1.7 resolver diagnostics passed for the changed translation units. Standalone MultiplayerGame.h diagnostics stopped at clangd's error limit. Its consuming translation units and the Release build passed. Register review found 8,811 resolved targets with no modified, missing or ambiguous bindings.

At the multiplayer gate run Vulkan FFA Raven and FFA2 with reconverted cameras. Check initial spectator origin, target direction, voluntary entry and release, target replacement and denied disclosure. Exercise retained Duel records across travel, restart and disconnect. No live verification credited here.

### D1 spawns and teams

The 85f5846 JK2MP and d71d53e8 JK3MP ClientSpawn paths select starts before the first movement frame. Neither SP path uses competitive team requests. Both campaigns keep SelectCampaignStart and their once-only activation semantics. JKX history bf250a34f and fd7c9f997 supplied the earlier arena and spectator paths.

- **Initial and ordinary starts, common.** [SelectSpawnPoint](../../src/game/Game_local.cpp "idGameLocal::SelectSpawnPoint") consumes the local first-start opportunity once, outside dedicated team pools and Academy Duel. [ArenaStartMP](../../src/game/jkx/mp/ArenaStart.inl "ArenaStartMP") reads both deathmatch spellings in authored order. Use the first marked, unoccupied point or rank by distance, keeping equal ranges stable. Correction to D0 above: the active furthest selector uses **64** slots in both releases. The 128-entry constant belongs to the unused random selector. Q4 owns instance isolation, hull overlap and the final foot-origin lift. Participant exclusions apply after ranking. On an entirely forbidden far half, check remaining ranked starts and defer if none are legal. The converter keeps source roles, flags and restrictions. [Event_ActivateSpawnTargets](../../src/game/Misc.cpp "idPlayerStart::Event_ActivateSpawnTargets") sends the named group on each playable server spawn.
- **Team starts, specialized.** Academy uses the assigned Power Duel role. Explicit Team FFA points are an OpenJK extension. Both CTF modes distinguish first life from respawn and rearm on team changes. [SelectRandomTeamSpawnPoint](../../src/game/jkx/mp/CTF.inl "SelectRandomTeamSpawnPoint") filters disabled Siege points and preserves the g_team.c quirk of counting ideal-class matches but indexing the unpartitioned prefix. D8 must check this with live class changes. Outcast retains Imperial and Rebel metadata and ordinary non-Saga aliases. The Saga ruleset owner must provide active sides and phase selection before SelectSagaSpawnPoint can be qualified.
- **Team requests.** [AutoJoinTeam](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::AutoJoinTeam") excludes the applicant, favors the smaller roster, then lower score and finally blue. [RequestTeamMP](../../src/game/jkx/mp/ArenaTeam.inl "idMultiplayerGame::RequestTeamMP") handles voluntary and forced requests. Both use native userinfo admission and disclosure. Outcast charges unchanged voluntary requests against five seconds. Academy's release disables this clock, unlike OpenJK. Power Duel membership stays with its queue. The first two playing slots drive follow1 and follow2 before scoreboard sorting. Stock team locks, balancing and non-damaging withdrawal remain native. D5 must verify Duel losses and D8 delayed Siege transitions. Remote scoreboard-only display still needs a presentation consumer. Recheck team leadership and admission across retained sessions before closing team-change.
- **Jedi versus Mercenary, Academy MP only.** [CheckForceTeamJK3MP](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::CheckForceTeamJK3MP") evaluates the pending allocation before choosing the start. WP_HasForcePowers ignores level-one levitation. The first playing slot determines the Force side, and only incoming Force users move. The spawn kit, BG_CanItemBeGrabbed role filter and power restrictions read the same ranks carried by existing snapshots. Siege keeps class authority. Check combined settings, team alignment on reassignment and disabled pistol handling in live matches. No new SP save or snapshot fields.

#### D1 qualification

Release source 28a8fbd52 with register 3234cd8 compiled the game module, client and dedicated executables. The five native checks passed (combat policy, saber sweep, Raven text, BSP and materials). The new fixtures exercise initial-start eligibility, restrictions, stable capacity, class-prefix choice, request clocks, balancing, aliases and Force-side kits. Both spectator and demo follow contracts passed. Fresh LLVM 23.1.7 diagnostics found no errors in the consuming translation units. Several include fragments and MultiplayerGame.h depend on their enclosing translation units for declarations and still report standalone diagnostics.

The dashboard records implementation only. At the grouped Vulkan gate, reconvert test arenas with the new metadata and trace a local first start, occupied point, bot exclusion, named callback, team and observer changes, CTF death and rejoin, and both Force-side kits with two clients. Confirm that a refused request leaves the old team intact and that SP start targets remain single-use. The added one-byte team request uses a new event after the existing event IDs and requires matching clients and server. No live match or SP regression was run in D1.

### D2 match results

JK2MP 85f5846 and JK3MP d71d53e8 use g_combat.c AddScore, g_main.c CalculateRanks, CheckExitRules and CheckIntermissionExit, g_active.c ClientIntermissionThink and g_bot.c arena loading. These decisions are absent from the SP competitive scope. Campaign death, mission transitions, cameras and save state keep their existing consumers. The managed and Arena campaign guards preserve native match control.

- **Scoring and ranks.** [PlayerDeath](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::PlayerDeath") changes the score beneficiary for 1v1 self and world deaths while keeping the original killer for events. Academy paired kills incur a penalty. Siege has no Team DM frag award. On a living team withdrawal Outcast charges the old team, Academy protects it. A genuine fresh admission clears personal and objective counters. [UpdatePlayerRanks](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::UpdatePlayerRanks") refreshes after settlement. In Power Duel, move the lone contender ahead of the pair in native and Classic results. Q4 owns score storage, participant eligibility and the warmup override. D4 owns the voting electorate, D5 the Duel queue and D8 Siege class switches. Jedi Master needs a role owner before its exceptional score grants can be tested.
- **Suicide.** Both kill commands use the actual client, including no-argument listen-server requests. [AllowKillCommandMP](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::AllowKillCommandMP") rejects review, dead and observing callers before the existing Duel restrictions. [Kill](../../src/game/Player.cpp "idPlayer::Kill") enters lethal resolution directly so spawn protection and private-duel damage filters cannot swallow an admitted request. D8 must recheck delayed Siege spectators when that lifecycle exists.
- **Exit.** [CheckExitRulesMP](../../src/game/mp/GameState.cpp "rvGameState::CheckExitRulesMP") checks ties before the clock, then population and the active frag or capture limit. Academy has separate timed Duel and Power Duel decisions. Once queued, ordinary results wait one second and do not reopen for late damage. Siege objectives and direct forfeits have their own end paths. Native Q4 owns the phase change and packet transport. The dual-title casual Duel series gates rotation on the win limit. Only Academy compares vitality on tied scores. Follow up the Q4 next-game contender replacement versus Raven's review-time replacement at D5.
- **Camera and readiness.** Both releases resolve one generic point and facing per review. [EnterIntermissionMP](../../src/game/Player.cpp "idPlayer::EnterIntermissionMP") releases follow ownership, freezes movement and caches the selected view for subsequent clients. Academy also releases a vehicle as in OpenJK. No multiplayer start targets fire during review. D9 needs an authoritative winning side for OpenJK Siege camera selection and target2. [ServerReviewAdvanceTime](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::ServerReviewAdvanceTime") reads fresh human attack requests independently of the frozen pose. Local item input uses the existing reliable request. Wait at least five seconds, then advance for all ready, or ten seconds after first partial readiness. No ready humans means no automatic deadline. Between Duel bouts wait strictly more than four seconds. The Academy debug skip retains the five-second minimum. The native scoreboard has no replicated 16-slot ready mask.
- **Compatible map rotation.** History 8e2564526 and d98f49238 already established source order and the actual server consumer beyond PickMap. [ReadArena](../../src/tools/q3converter/Q3Arena.cpp "ReadArena") restores substring rules, including powerduel admitting Duel, explicit ffa admitting Team FFA and an absent type admitting only FFA among supported modes. Keep the OpenJK 142e0b71 standalone team extension on Academy. Both titles import CTF declarations and flag models. [SelectArena](../../src/game/mp/MapDatabaseHost.cpp "mpMapDatabaseHost::SelectArena") keeps Siege separate from Team FFA despite their shared transport. Q4 still owns installed-map discovery, explicit playlists, picks, queues and duplicate advance suppression. OpenJK 0af61e4d added named mode aliases outside the release. D4 must test the vote parser and forced change with an incompatible current map. G0 two-client evidence predates this pass.

#### D2 qualification

Release source 62124372b and register d3385c4 compiled the game module, client and dedicated executables. Fresh LLVM 23.1.7 diagnostics found no errors in consuming translation units. GameState.h and MultiplayerGame.h still report standalone include-context errors. Native combat policy, saber sweep, Raven text, BSP and material fixtures passed. Ranking, match summary, match polish, spectator follow and demo follow contracts passed. The fixtures cover scoring decisions, Power Duel ordering, tie exceptions, deadlines, held input, camera isolation and arena parsing. The spectator contract distinguishes the forward declaration from the review predicate definition, and the countdown damage check follows DamageAtContact.

Ten D2 variant outcomes are implemented and six remain partial. No gameplay verification was added. At the grouped Vulkan gate exercise both titles with a human, a spectator and a bot, including held attack across review, a fresh item edge, last-ready disconnect, camera agreement, delayed arrival, a tied clock and one map advance. Run the Academy Duel series with the scripted attack pulse on the final review. Verify automatic Team FFA never selects Korriban. Check class and observer transitions again after D8, and keep both campaign end paths independent.

### D3 communication

The earlier scope and implementation notes describe the pre-D3 baseline. Both SP titles have campaign dialogue and scripted orders. Neither enters the arena command table, client team session or network team overlay. The shared layer here is multiplayer. Managed matches and arena campaigns retain native disclosure and moderation rules.

- **Chat.** Raven `G_SayTo` restricts spectator speech in Outcast tournament games. Academy removes that restriction and treats Siege respawn waits specially. [ProcessChatMessage](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::ProcessChatMessage") keeps native mute, flood and team handling. [ProcessArenaTell](../../src/game/jkx/mp/ArenaChat.inl "idMultiplayerGame::ProcessArenaTell") checks the current destination spawn ID, recipient eligibility and the echo path. Both releases let the order index reach one past seven strings. Follow OpenJK's bounded lookup. The appended private request leaves old identifiers unchanged and never falls back to public chat. Q4 still owns outbound delivery.
- **Status.** Both releases wait strictly over 1,000 ms in `CheckTeamStatus`. Despite the top-eight comment, the sending loop scans slots and the compiled limit is 32. [ServerFrame](../../src/game/mp/TeamInfo.cpp "rvTeamInfo::ServerFrame") keeps the existing Q4 origin and vital packet, with the host and local player available directly. The client resolves names through the native location and PVS path from 861cce604. Follow OpenJK Academy's correction to send a spectator the followed side only. Recheck the side before reusing a cached record, including the ammo trailer. The ordinary Q4 spectator feed and 500 ms interval remain outside casual JK arenas.
- **Leadership.** Outcast promotes a first joiner or a human replacing a bot. Academy skips that join promotion. Both `CheckTeamLeader` loops run on leaving a side, even if the first found a human. Consequently the first bot and a later human can both be marked. [UpdateLeaderMP](../../src/game/jkx/mp/ArenaTeam.inl "idMultiplayerGame::UpdateLeaderMP") keeps that quirk. Neither retail disconnect function calls this election. Follow D4 for vote execution and announcements.
- **Task scope correction.** The previous Academy exclusion described OpenJK. Raven 85f5846 and d71d53e8 both dispatch `Cmd_TeamTask_f` after the intermission gate. OpenJK b319c52f disables Academy's entry. [Cmd_TeamTask_f](../../src/game/gamesys/SysCmds.cpp "Cmd_TeamTask_f") accepts one integer through native userinfo in both games. This adds one applicable Academy outcome. Task publication alone does not establish bot response.
- **Voice.** [VoiceChat](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::VoiceChat") retains the native low indices and adds bounded command tokens. Outcast uses team, public, directed and contextual taunt routes. Its client disables the voice-bank loader, so routing alone gives no sound. Academy uses a world cue plus the teammate radio channel. Check the original 29 cues against the converted MP voice banks and localized captions before claiming audible coverage. The converter owns those dependencies. Outcast praise needs a real award deadline from match awards. Verify the winning teammate and expiry when that producer lands.
- **Qualification queue.** Exercise both casual team games with opposing players, a bot, a free observer and a following observer. Verify private echo, stale slot rejection, no private replay lines, one update after 1,000 ms, changing follow targets, task propagation, dual-flag replacement and leadership retention across rotation. Exercise Outcast Duel spectator silence and Academy Siege temporary spectators again at D5 and D8. The Siege gate currently uses the native waiting player state. Leadership notices still need a localized team string.

#### D3 batch evidence

At `097d2bdd1`, LLVM 23.1.7 Release linked the unified module. The combat policy fixture compiled the chat, leader, follow, deadline and voice assertions. All five focused native targets passed, including saber sweep and three converter regressions. Eight offline checks passed for ranking, summary, match polish, spectator follow, demo follow, client options, moderation and identity. The client options and moderation contracts now check the arena reader and both R0 admission and name branches (8d8f20779, ae318c249). Fresh clangd diagnostics were clean for the compiled units. Standalone parsing of MultiplayerGame.h, ArenaChat.inl and ArenaTeam.inl lacks the enclosing unit's declarations. The staged diff passed formatting and whitespace checks. The register review covered 45 changed bindings with no outstanding affected fingerprints in this batch. No live match credit until grouped Vulkan qualification.

### D4 voting

This review supersedes the earlier native-only vote findings. Neither single-player campaign runs an arena electorate. Both multiplayer titles enter [CheckVote](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::CheckVote") from Run. The unified SDK baseline 22159d559 freezes a human electorate, uses a configurable percentage and executes after two seconds. Managed matches still cancel inherited ballots and non-arena owners retain their existing policy.

- **Global vote.** Raven 85f5846 and d71d53e8 `CalculateRanks`, `Cmd_CallVote_f`, `Cmd_Vote_f` and `CheckVote` count current eligible humans. [CheckArenaVoteMP](../../src/game/jkx/mp/ArenaVote.inl "idMultiplayerGame::CheckArenaVoteMP") samples the current roster, including Academy Duel and Power Duel observers. Both legacy and packed requests use 30 seconds. Expiry wins over a simultaneous majority. The first strict yes majority schedules execution once, strictly after another three seconds. Keep the existing Q4 flood, cooldown, server limits and managed-match boundaries. Neither pin increments the checked per-client vote counters. Outcast retains the second-character uppercase and numeric test, so use lowercase `yes`. Academy uses OpenJK's corrected first-character test.
- **Withdrawal.** Both releases reject at the truncated half of the population. For Academy use the OpenJK fixes in 98d07f18 and 11b2ef66. [WithdrawVoteMP](../../src/game/jkx/mp/ArenaVote.inl "idMultiplayerGame::WithdrawVoteMP") subtracts the recorded choice once on voluntary spectate or disconnect. A side switch keeps the global choice. Recount handles players already waiting for respawn. Fail an empty Academy vote and round the no threshold up for odd populations. Outcast keeps its release totals. A passed vote cannot be edited during the delay.
- **Team vote.** [ProcessTeamVoteMP](../../src/game/jkx/mp/ArenaTeamVote.inl "idMultiplayerGame::ProcessTeamVoteMP") accepts the current side's leader nomination by name or slot. The two sides have independent deadlines and counts. Check session membership even during temporary spectating. Academy clears the old side's choice. [CheckTeamVotesMP](../../src/game/jkx/mp/ArenaTeamVote.inl "idMultiplayerGame::CheckTeamVotesMP") verifies occupant identity and side before calling D3 SetLeaderMP in Outcast. Academy's release comments out that call. Later OpenJK's separate team execution path is outside this release decision. Native chat carries localized side notices. Replicated team tally widgets and specific refusal messages remain presentation work.
- **Options.** [VoteFieldsMP](../../src/game/jkx/mp/ArenaVoteLimits.inl "VoteFieldsMP") keeps native server flags and the existing field payloads. Outcast treats nonzero `g_allowVote` as enabled. Academy adopts OpenJK's ten-option mask with -1 enabling all, equivalent to Raven's original default of 1 before masks. Warmup uses a new single-value selector. Outcast samples it at the next eligible worldspawn. Academy stores the setting but its release worldspawn branch is commented out. Native wire widths still constrain numeric ranges.
- **Targets.** [VoteKickNameMP](../../src/game/jkx/mp/ArenaVoteTargets.inl "VoteKickNameMP") handles name lookup and the Academy sanitized fallback. Both kick spellings resolve to the existing slot and spawn identity, so the server receives one kick operation. The original alias cannot be distinguished on the wire. Retain listen-host protection and reject stale occupants. [VoteArenaFieldsMP](../../src/game/jkx/mp/ArenaVoteTargets.inl "VoteArenaFieldsMP") requires installed geometry, matching title, explicit source mode and catalog eligibility. Reject a Duel proposal for a DM-only declaration even where Q4 can run the layout. Validate both intake and execution. D5 and D8 must replicate a ruleset change atomically before accepting Power Duel or Siege by number. Check both aliases against the requested mode and unchanged settings on rejection. Saga, Holocron, Jedi Master and CTY require their respective match rules.

#### D4 batch evidence

At `ef73b9487` the LLVM 23.1.7 Release module linked (SHA-256 prefix `C983C4C9E15A9289`). All five native fixture targets passed. Seven offline contracts passed covering the electorate, request validation, player targets, casual flow, spectator casting, map database and round restart. The map contract now checks the G0 `rescanSI mapRestart` boundary from 3394ce4a2. The electorate fixture runs production legacy and packed intake state, casting and resolution against controlled membership and time. It covers late admission, both Duel observer rules, duplicates, withdrawal, odd thresholds, timeout, delayed execution and slot replacement. Two simultaneous side ballots run beside a global vote with controlled nomination and notice callbacks. The stale nominee cannot acquire leadership. The test does not measure network delivery or parse a live name.

Fresh clangd diagnostics passed for the consuming game and fixture translation units. Isolated MultiplayerGame.h and the four vote implementation includes still depend on enclosing declarations. Staged formatting and whitespace checks passed. The scoped sourcemap review refreshed 19 changed bindings with no outstanding affected fingerprints. At grouped Vulkan qualification verify both titles' team and global notice recipients, warmup on the next map, a disconnected kick target, and the difference between a source-supported map and a layout that merely fits. No live verification credited here.

### D5 Duel rules

The Outcast tournament in `85f5846` and Academy Duel in `d71d53e8` share regular seats. Neither SP tree runs these client sessions or the tournament frame. Power Duel requires Academy MP and the server selector. Keep managed competition, stock Q4 and campaign matches outside this turnover policy. The G0 settings, D0 session identity and D2 review and scoring decisions remain prerequisites.

- **Admission and rotation.** Compare both `g_session.c` initial pairs, `g_main.c` AddTournamentPlayer, CheckTournament and CheckIntermissionExit. [Run](../../src/game/mp/Duel.cpp "rvDuelGameState::Run") now rotates once strictly after two seconds, before the next-round deadline. [EnoughClientsToPlay](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::EnoughClientsToPlay") extends the vacancy rule from d1563ab1e to Outcast. Outcast requires a remaining player. Academy waits out queued intermission. Both keep Q4's active-human requirement unless the server permits bots alone. Managed Duel still rotates at NEXTGAME.
- **Eligibility.** Use server queue order and explicit spectator intent. A rejected challenger retains priority. Academy's original 500 ms, talking and high-ping tests apply to waiting challengers. OpenJK 260c59c2 uses spectator order without the first two checks. JKX uses the original delay and native chat state, which cannot identify every client UI that might assert BUTTON_TALK. [RestoreQueueMP](../../src/game/mp/Duel.cpp "rvDuelGameState::RestoreQueueMP") restores a retained human seat or queue position on matching server sessions. It never evicts an active player for a late arrival. Q4 recreates bots independently on map loads.
- **Results.** Both releases check live duelists for a win limit during frag checks and connected standings for ExitLevel. The shared native restart retains standings between rounds. [AdjustTournamentScoresJK3](../../src/game/jkx/mp/DuelResult.inl "rvDuelGameState::AdjustTournamentScoresJK3") also handles Outcast, which skips Academy's health plus armor tiebreak. Follow both `g_client.c` ClientDisconnect paths before seat cleanup. Outcast awards a win for a departing second rank and retains the survivor's score. Academy awards either departure and clears the survivor's score. Equal scores use initial slot order for disconnects. Check both departures with and without a waiting challenger.
- **Power Duel.** Academy `g_combat.c` player_die and G_AddPowerDuelScore/LoserScore settle at death. [PlayerDeath](../../src/game/mp/Duel.cpp "rvDuelGameState::PlayerDeath") checks for a connected living partner even if the other seat has emptied. The deciding death latches before scoring. A fallen partner cannot earn a win. Review never repeats that award. A scoreless timeout removes the lone player when nobody fell. The original seats determine the result before Cmd_DuelTeam_f resets the new role's record. Retain the OpenJK five-second cooldown and reject a switch before an occupied seat has spawned. Check a role change on each side and a removal between death and turnover.
- **Boundary.** Q4 owns slot lifetime, native match phases and transport. JKX decides rules and the review lineup. No new save or wire fields. Power Duel remains selectable via `si_powerDuel`. D8 owns atomic rule selection for D4 ballots. The converted map declaration currently folds Power Duel into Duel and the packed game-type index carries no additional selector. Verify distinct source flags and both seat counts on an accepted restart before enabling those votes.

#### D5 batch evidence

At `46932b075` the LLVM 23.1.7 Release module linked with SHA-256 prefix `A8594791A55E0842`. Five native fixture targets passed. The combat policy target includes the D5 admission, timer, disconnect, award and role assertions. Seven offline contracts passed covering ranking, managed Duel results and queues, summary, polish, spectator follow and demo follow. The expanded ranking contract exercises production Duel state with controlled clients and clocks. It checks both regular titles at 2000 and 2001 ms, reverse-order session restoration, chat deferral, live vacancies, both terminal roles, replacement and the result latch through disconnect. Its scoring callback counts settlements. The separate policy assertions check the award predicates. Neither simulates a networked scoreboard.

Fresh resolver diagnostics reported no errors across the staged units. Scoped block review finished with no outstanding affected fingerprints. At campaign close verify the staged Vulkan clients observe the same lineup, role switches, awards and next-map standings as the server. No live verification credited.

### D6 special FFA rules

**Source boundary.** Outcast MP `85f5846` implements Holocron and Jedi Master. Academy MP `d71d53e8` retains definitions but explicitly rejects both in `codemp/game/g_main.c` G_InitGame. The selectable Academy behavior follows OpenJK `260c59c2` instead. Neither campaign enters this FFA dispatch. SP inventory holocrons and cinematic saber props have separate owners. Select with map-latched `si_jkRules` (0 ordinary, 1 Holocron, 2 Master). [ActiveSpecialRulesMP](../../src/game/jkx/mp/ArenaSpecial.inl "ActiveSpecialRulesMP") excludes managed, campaign and prediction-arsenal sessions. No new game type index.

- **World.** The native [ExportArenaItems](../../src/tools/q3converter/Q3Convert.cpp "ExportArenaItems") preserves authored `misc_holocron` and `info_jedimaster_start`, power index, origin and the corresponding world mesh. Explicit .arena flags remain distinct from FFA. All 18 model paths were present for each game. Source inspection found 16 holocrons and one hilt in Outcast ffa_bespin, 19 and one in ffa_yavin. Academy's stock MP maps inspected lack both. OpenJK G_InitGame supplies a missing hilt from deathmatch starts. No generated holocron positions. Existing compiled maps need a new entity export.
- **Carrying.** Compare g_misc.c HolocronTouch, HolocronThink and w_force.c HolocronUpdate. [Pickup](../../src/game/jkx/mp/ArenaRelic.cpp "jkxArenaRelic::Pickup") rejects duplicate powers and evicts the oldest at the carry limit (default three). Ties use power order. The previous owner waits five seconds for an evicted item. Unlimited carry uses held count for regeneration. [ApplySpecialForceMP](../../src/game/jkx/mp/SpecialForce.inl "jkxMultiplayerPlayer::ApplySpecialForceMP") restores held ranks after the life marker and before command replay. Level one jump and offense survive loss. Saber-only play also keeps defense. Academy returns to an allowed stance after losing offense.
- **Master.** Compare g_client.c JMSaberTouch, JMSaberThink and ThrowSaberToAttacker, w_force.c JediMasterUpdate and g_combat.c player_die. [TakeMasterSaberMP](../../src/game/jkx/mp/SpecialForce.inl "jkxMultiplayerPlayer::TakeMasterSaberMP") replaces the arsenal and restores at least 200 health and 100 Force. Team powers, Drain and Absorb are unavailable. Mind Trick stops at two. Ordinary players retain jump. Respect friendly fire between hunters and [redirect credit](../../src/game/jkx/mp/ArenaSpecial.inl "MasterCreditMP") to the Master when applicable. Distinguish held blade thresholds per title, thrown bypass, ordinary drops and emplaced use. [Release](../../src/game/jkx/mp/ArenaRelic.cpp "jkxArenaRelic::Release") runs after attribution and before slot removal. Native Q4 item physics handles flight and contact, with 20 seconds to return a hilt and 30 for a holocron.
- **Academy Jedi versus mercenary.** The shared spawn and pickup callers consume [JediVsMercJK3MP](../../src/game/jkx/mp/Player.cpp "JediVsMercJK3MP"). Disable incompatible loadouts for all-powers-disabled, saber-only, Siege and either new mode. Preserve the operator's latched preference instead of Raven's global cvar write. D1 team admission retains the earlier raw-setting check.
- **Networking.** Revision 2 uses the existing connect capability check for Academy and for Outcast with special rules requested. Ordinary Outcast retains its existing layout. Both peers select from the replicated map settings, independent of the timing of the managed match view. Before predicted state, Holocron carries an 18-bit mask and five-bit selection, Master carries one role bit. Item readiness and position use Q4's existing physics snapshots. JKX owns the rules, Q4 owns collision, transport and lifecycle.

**Qualification handoff.** Grouped campaign qualification must verify a new entity export, a server and two clients with matching revision, rejection of older clients, transfer on death with and without a flying saber, disconnect recovery, restart, duplicate denial, oldest eviction and timed returns. Use a fixture with authored Academy holocrons. B-series targeting owns bot priority. The presentation owner should check the Master announcement and carried indicators separately. No gameplay verification credited here.

#### D6 batch evidence

At `93cd67ad2` LLVM 23.1.7 linked the client, dedicated server and unified Release module (module SHA-256 prefix `A75A8EF1616B4C48`). All five native targets passed, including special rule exclusions, held and unheld ranks, regeneration, Master damage and credit, eviction ordering, cooldown boundaries and converter eligibility. Nine offline contracts passed covering ranking, userinfo, casual rules and match flow, summary, weapon switching, polish, spectator follow and demo follow. The weapon contract now checks the unified FireWeapon guard from `6e141c629` and the restoring view-model clear from `ed9e6458a`. Neither source change was introduced by D6.

Warm diagnostics passed for consuming translation units. Isolated ForceLoadout.inl, SpecialForce.inl and ThrownContact.h depend on enclosing declarations. Scoped reconciliation reviewed 80 changed bindings including four signature rebindings, with no affected fingerprints outstanding. Staged formatting and whitespace checks passed. These checks cover source decisions and compilation only. Connected play, actual converted placements, wire round trips and visible objective feedback remain unverified.

### D7 team objectives

**Scope.** The two SP games have no competitive flag roles, Saga/Siege round score or multiplayer teammate dispenser. SP script objectives retain their campaign owner. MP uses the existing Q4 team slots, reliable messages, stat transport and native player physics. No save or packet changes.

**Flag scoring.** Compare JK2MP 85f5846 and JK3MP d71d53e8 g_team.c with OpenJK 260c59c2. The earlier Academy-only conclusion is superseded. Both MP titles already use the four converted spawn roles via 28a8fbd52. [SelectRandomTeamSpawnPoint](../../src/game/jkx/mp/CTF.inl "SelectRandomTeamSpawnPoint") samples up to 32 unoccupied matches, then accepts the first blocked match or falls back to a DM start if the role is absent. Q4 owns feet placement and overlap queries.

Both titles now give 10 for stealing or recovering a flag, 100 for capturing, 25 for teammates, and 20 for killing a carrier. [AwardFragBonuses](../../src/game/mp/ClassicRules.cpp "rvClassicRules::AwardFragBonuses") prioritizes carrier, eight-second danger, base and escort. Preserve Raven's repeated danger test and the retained base vector in the escort check. Native PVS and instance guards constrain defense. [CaptureAssistsMP](../../src/game/jkx/mp/Flag.h "CaptureAssistsMP") follows both releases for Outcast, allowing even the scorer one ten-second assist, return first. OpenJK Academy omits the scorer and tests both windows independently. Keep the two implementations of that decision explicit. Paused frames shift the server clock. Raven awards replace stock proximity medals for these sessions. Match and disconnect clear ownership.

**Round credit.** Both g_saga.c paths run targets before scoring. The common [CompleteObjectiveMP](../../src/game/jkx/mp/Objective.inl "idMultiplayerGame::CompleteObjectiveMP") rechecks the active round and side mask after nested activations. Bonus objectives skip the count. An explicit final or reaching the quota ends scoring. Ordinary completions give the same-side activator 3 in Saga or 20 in Siege. The winning side instead gets 5 or 10 apiece plus 5 or 30 for a valid finisher. Q4 carries personal points, a team win and the localized side and index via CenterPrint. Gameplay state resets with team scores.

**Supplies.** The Academy-only TryUse path in 49403b611 already consumed g_utils.c G_CanUseDispOn and G_UseDispenserOn. [DispenserTransferJK3MP](../../src/game/jkx/jk3mp/Dispenser.h "DispenserTransferJK3MP") preserves simultaneous four-point healing and normal-shot supply, supplier-owned strict deadline, zero-cost pistol and the recipient's 500 ms feedback. Neither SP nor Outcast MP enters that dispatch.

**Remaining checks.** D8 owns conversion of Saga objectives and declarations to the shared target input. Run both a teammate completion and an opposing activator through it. D10 owns the per-side authored notice, activator, audio, timed wins, undo, side exchange and late joins. Check two clients for duplicate rewards when nested targets finish and a second trigger fires. At grouped qualification verify both CTF pools, drop and reset, return plus carrier kill across pause, and Academy supply while switching recipients. No live match credit here.

**D7 qualification.** Release 22eabd28f compiled with LLVM 23.1.7. Five native tests passed including new D7 assertions on assist precedence, deadlines, point allocation and combined supply. Nine offline multiplayer contracts passed after updating the polish assertion to trace both callers into MPFormatNotice. Fresh diagnostics were clean for the changed translation units and the policy driver. Standalone MultiplayerGame.h, Objective.inl and Dispenser.inl depend on enclosing declarations. Scoped block review retained 85 earlier sharing entries before the targeted CTF updates, with zero affected bindings left. No live or campaign-wide validation claimed.

### D8 Saga and Siege admission

**Scope and history.** Follow 85f5846 CODE-mp/game/g_saga.c and g_team.c, Academy release d71d53e8 codemp/game/g_saga.c, bg_saga.c and g_cmds.c, and OpenJK 260c59c2. Neither SP tree routes campaign objectives through competitive matches. This extends the D1 spawn roles (28a8fbd52), D2 and D4 map policy (62124372b and ef73b9487) and D7 team awards (22eabd28f). Native Q4 owns placement, team admission checks, reliable delivery, countdown transitions and the restart. JKX selects the retail metadata, faction, result and equipment.

**Outcast.** [ReadSaga](../../src/tools/q3converter/Q3Arena.cpp "ReadSaga") requires the map definition below 8192 bytes and uses Imperial and Rebel sections rather than Academy theme lookup. Native lexer whitespace handling covers StripTabs. Convert info_saga_objective to the same target receiver as Siege. Run definition and entity targets before committing the objective. Final and quota decisions and the score remain in D7. [SelectRandomTeamSpawnPoint](../../src/game/jkx/mp/CTF.inl "SelectRandomTeamSpawnPoint") resolves both lives from the same faction pool. Only normal DM starts can serve as fallback inside Saga. Keep vote and rotation candidates in the same objective mode. There is no stock .saga in the installed inputs. Qualify against a custom map with both factions and a chain of optional and required objectives.

**Result delivery.** [ObjectiveMessageMP](../../src/game/jkx/mp/ObjectiveNotice.inl "ObjectiveMessageMP") uses the credited side's objective and the viewer's message and sound. Round messages come from the viewer's own section. Exclude voluntary spectators. Carry actor attribution alongside the objective within the native short, suppressing the losing finisher's credit. The two clients consume different presentation paths, console in Saga and localized notice in Siege. The native converter binds 38 additional Academy strings and exports available sounds. Missing Outcast prototype clips and Academy 40MOM011 through 014 remain source asset dependencies. Do not synthesize replacements. Reconvert the scene before checking audio and text on both clients.

**Academy.** [ChangeSiegeClassJK3MP](../../src/game/jkx/jk3mp/SiegeAdmission.inl "ChangeSiegeClassJK3MP") routes changed userinfo through live class lookup and team checks, preserves score and releases the previous life. Invalid live requests retain the previous selection. Ordinary spawning still checks the team and falls back to its first class. Follow Raven's disabled five-second class switch assignment, distinct from the active round countdown. Validate both named hilts during map load. The class supplies health, armor, owned weapons, ammo, holdables, Force ranks and style. Unsupported custom ranks above three require a separate snapshot decision under networking. Keep rejecting them before publication.

[SiegeRespawnJK3MP](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::SiegeRespawnJK3MP") commits the accepted side before native respawn. Hold waiting recruits apart from voluntary spectators. Recheck both teams before starting and on the deadline frame. Fire the round target after the wave and score reset. Native readiness remains additive for configured warmup. The three source missions start in spectator view. Custom preround_state 1 permits practice but Q4 still restarts the match at release. D10 must check retention on an active-start fixture alongside timed round changes and undo. No wire or save layout change.

**Qualification handoff.** Verify class requests before admission, refused team change, active switch and carried item release, score preservation, departure at countdown expiry, and remote notices after activation. D9 owns the item interactions. Use fresh class and sound declarations, with no Siege bots.

**D8 offline qualification.** LLVM 23.1.7 Release 2021480bd built the game, client and dedicated server. Five native fixtures and nine multiplayer contracts passed. The native Raven text test accepted a synthetic Outcast definition and rejected malformed and oversized inputs. Its --siege-profiles run resolved 57 classes, ten teams and three Academy missions. Desert, Hoth and Korriban each exposed six slots per team. All 36 kits had a selected weapon and no unsupported weapon bit, superseding the earlier Desert concussion finding. The BSP fixture checks the 119-key table. Neither test establishes playback or a live match.

Fresh resolver diagnostics passed on all changed translation units. Several standalone includes and MultiplayerGame.h require their enclosing translation units. Scoped reconciliation retained 80 prior sharing records, rebound five team spawn mappings and ended with no affected fingerprints. Formatting and whitespace checks passed. Group live tests at campaign close on the staged Vulkan runtime with fresh content.

### D9 Siege interactions

**Source comparison.** Outcast MP G_Damage checks teamnodmg for a player hit even outside Saga. Academy MP restricts that policy to Siege, resolves NPC and vehicle teams and permits a hostile gun operator. Both respect g_ff_objectives. The campaigns route through jkxBreakableBrush and the Academy campaign checks NPC_targetname. The older idDamagable mapping covers a narrower path. Review history includes 909887a74 for campaign orders and bc64ae027, 99bf96141 and 7d5fca981 for arena brush execution.

**Shared boundary.** Native entity damage supplies health and dispatches pain and death. Both campaigns and Academy MP use the same brush pain deadline. Campaign funcBBrushPain uses the brush activator while Academy MP can fall back to a client attacker. Outcast MP has no corresponding pain callback. The M3 campaign target and script paths precede debris. Academy MP invokes supplied script functions but the arena importer still needs to bind arbitrary retail pain behavior scripts. Check a translated pain script, a simultaneous paintarget and two hits inside wait. The weapons owner must compare remaining damage declarations against each title's heavy means before closing the filter matrix.

**Academy MP only.** The pinned g_saga.c item decisions and g_trigger.c delivery gate drive jkxSiegeItem. Pickup checks a live eligible participant, ownership, round and team. Target2 defaults to once per item lifetime. A matching goal consumes the item and runs target3 and the ordinary trigger chain. Named activation and start-off-radar are separate. The server checks death, instance loss, invalid carriers, no-drop volumes and the strict twenty-second deadline. OpenJK's placement checks try the elevated and rear positions before giving up. The fifty-millisecond step uses native hull traces. Delivery and death retire the item before another activation can consume it. Snapshot visibility includes only the networked objective and its current carrier within the same instance beyond normal PVS. The client attaches the model to the left hand and draws the Classic item radar and optional health bar. The separate first-person spinning model remains a presentation check.

The w_force.c carrier restriction takes priority over faster class regeneration at 7000 ms, prevents Speed and interrupts sustained Speed and Mind Trick. Retain the OpenJK fixed-step recovery cadence. Siege classes have neutral alignment so the existing class payload carries the restriction without growing the other player packets. Class exit clears the link. TryHeal checks the receiver's required class, damage and cooldown. A scoped technician skips boarding and can repair a walker. Native vehicle and emplacement receivers retain their own health and links.

**Dependencies and live gate.** The converter audit found nine Korriban items, thirteen Desert items and one Hoth item, with six delivery triggers across the three maps. Reconvert before qualification. The native effects owner needs to translate the authored deathfx and respawnfx graphs and check destruction and both endpoints of a return. Metadata alone earns no effect credit. At the campaign boundary check Korriban with human clients, carrier death and disconnect, wrong team and wrong goal, a remote observer beyond PVS, recharge and return under pause, and repaired linked health. Check JK2MP friendly brush hits and both SP paintarget paths separately. No live verification is implied.

**D9 offline qualification.** LLVM 23.1.7 Release 121445e0d built the unified game, client and dedicated server. Five native fixtures passed, including the Siege brush, carrier and item decision assertions and BSP export checks. The first BSP run exposed an obsolete vehicle key order expectation. The corrected fixture checks the emitted repair sound as well. Nine multiplayer contracts passed covering ranking, userinfo, casual rules and match flow, summary, weapon switching, polish, spectator follow and demo follow. Fresh resolver diagnostics found no errors in the consuming translation units. Several inline fragments require their parent includes and report missing context when opened alone. The scoped register check reviewed 117 existing endpoints and reported zero remaining affected blocks. These results establish neither live interactions nor complete retail visual equivalence.

### D10 Siege round transitions

**Retail boundaries.** The original Academy MP g_saga.c (d71d53e8) and OpenJK read Timed in seconds, giving side two precedence. SiegeCheckTimers expires strictly after the deadline and awards the opposing team. Neither campaign has Siege. Outcast MP Saga shares target-before-credit ordering and the upstream caller controls repeat use. The completion bit describes an objective for clients and rollback. A local one-shot veto, previously recorded for SiegeTarget, incorrectly suppressed both titles' repeat uses. Trigger delays, one-shot callers and reentry guards remain effective.

**Round and assignment.** Building on 22eabd28f and 2021480bd, the native team session starts the clock after admission, shifts the start during pause and checks expiry before allowing review. The credited side receives the team and winner awards once. An original enemy activator can still run the authored chain. A timeout uses the first connected player. A named roundover_target hands exit to target_siege_end. As in SiegeRoundComplete, a missing target key exits directly without scheduling a timed replay. Korriban uses siegeend and 1800 seconds, Hoth siegeend and 1200, Desert siegeisover and 1200. Refresh older conversions before running because they omitted the receivers.

With g_siegeTeamSwitch enabled the first timed result retains at least one millisecond. NEXTGAME swaps participating sides without a withdrawal and skips rotation for the return leg. A class legal by name survives, otherwise the last matching role or the first kit wins. The native roster is committed before userinfo callbacks and checked against occupant lifetimes. The second result releases rotation and clears the time override. Untimed maps have no beat-time rematch. Native reliable synchronized settings carry masks, clock, time override and winning side to late joiners. Existing player and game state payload layouts are unchanged. Display of the complete Siege objective screen remains separate from this state transfer.

**Reversal.** Only Academy MP maps import info_siege_decomplete. A completed bit can be cleared once before round end. A bonus goal never subtracts from the quota. Score, prior announcements and the revealed radar state stay intact. The three retail maps supply no reversal trigger, so use the native fixture for its admission and accounting checks. The gameplay check needs an authored receiver. Desert's separate radar icon receivers are outside the objective count.

**Qualification handoff.** Test Korriban with human clients, both timeout directions, a final objective at the deadline, late joins in each leg, voluntary observers and disconnect during review. Check Q4 shutdown and map rotation with team switching disabled and compare Outcast Saga and ordinary Team FFA. Later reinforcement scheduling is distinct from the opening release.

### D10 Siege reinforcements

The opening release in 2021480bd and the paired round clocks in 4bf1454c0 do not schedule subsequent deaths. The Academy release and OpenJK G_RunFrame test the reinforcement deadline strictly and schedule the next interval from the actual check. ClientThink_real accepts a request after the death pose or forces one after another second. ClientRespawn holds that recruit for the next wave. Both campaigns and Outcast MP keep their ordinary respawn paths. The original g_siegeRespawn is tracked, archived and advertised at 20 seconds. OpenJK omits the server-info flag. JKX follows the release registration.

The server checks empty waves during warmup as well as play, rebases deadlines during pause and releases only previously queued players. A request on the wave tick waits another interval. Native spectator placement and a lifetime-checked player reference replace the temporary spectator sentinel. Clear the entry on departure, team withdrawal or restart. A disabled wave releases waiting players. Active-group selection and class assignment run again at release. The Classic presentation owner still needs the original mp_timer frame and deathtimer field for the private EV_SIEGESPEC countdown. Check a queued player and a voluntary observer side by side.

**Live gate.** Use two human clients in Korriban. Check a death on either side of the wave tick, a disabled interval, pause and resume, blocked and enabled starts, a replacement client using a vacated slot and a class change between request and release. Keep this distinct from the opening countdown and the second-leg clock.

The former supporting entry for Academy MP ClientRespawn under modes.respawn remains relevant to [normal respawn and Power Duel](jkx-combat-source-inventory.md#client-death-and-team-discovery). D10 maps its Siege waiting branch directly to modes.siege-round. This moves the classification without adding another scored outcome.

**D10 offline qualification.** LLVM 23.1.7 Release built 4bf1454c0 and adaee0312. All five native fixtures and nine multiplayer contracts passed on each stage. The native policy checks cover competing Timed fields, deadline equality, both winners, switch eligibility and class fallback, rollback, bonus goals, empty waves and the forced request threshold. Converter fixtures exercise end and reversal export. The Raven text profile check resolved 57 classes, ten teams and three maps with all 36 selected kits supported. Fresh clangd diagnostics reported zero errors for the consuming translation units. Isolated fragments and the SDK multiplayer header require the including context. Scoped block checks finished without invalidations. Neither compiled fixtures nor synchronized settings establish live delivery. Keep the two-leg Vulkan session, observer checks and private countdown presentation open.

### Retained arena membership

D0 follow-up to the [session baseline](#d0-session-identity). Compare Raven JK2MP `85f5846` and JK3MP `d71d53e8` in `game/g_session.c`, `g_cmds.c`, `g_active.c` and `g_main.c`. Both campaigns read objective sessions separately and have no arena spectator slots. The JKX history at `fd7c9f997`, `28a8fbd52`, `46932b075` and `adaee0312` traces spectator commands, team requests, Duel rotation and Siege reinforcement respectively. This review supersedes the D0 reservation for those consumers.

* Both releases retain player preferences within the same game type. Q4 owns connections, userinfo, native admission and team assignment. JKX now checks the Raven rules inside that game type too. A server run, title, mode, special rule, client generation or bot identity change invalidates the retained record. [SaveDuelSession](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::SaveDuelSession") captures the outgoing seats and views before restart. The previous D1, D5 and D8 consumers own team leadership, Duel results and queue positions, Power Duel roles and Siege class requests. Force and equipment preferences still flow through userinfo. Managed matches retain native policy.
* Both arena titles preserve a voluntary spectator's direct choice separately from ranked aliases and scoreboard mode. A previous spawn ID identifies the old target. Re-entry checks the corresponding connection and native disclosure rules again before switching cameras. Manual input cancels a late restore. The native implementation needs no new save or packet fields. OpenJK's session IP bookkeeping is unnecessary with native server connections.
* Raven cycles from the signed session cursor, including −1 and −2, with wrap at server capacity. JKX bounds the scan even if neither alias can be reached as a slot, preserving the intent of OpenJK's loop protection. Academy counts spectators in Duel rank slots. A rank alone never grants camera access. Siege reinforcement waiting suppresses manual attack and jump transitions. Ordinary client release and camera rate limits remain native.
* Regression checks cover same-type rule changes, slot reuse, queue carry, alias wrap, rank filtering and disclosure. The two-client foundations probe checks direct follow across a server restart, free camera on jump and fresh admission after disconnect. A retained in-place restart and a reconnect are separate scenarios. Neither proves a different-map asynchronous return or a live Siege wave.

#### D0 restart qualification

JKX `d9c52410b`, Release, LLVM 23.1.7. The linked, packaged and staged game DLLs matched SHA-256 `7769ea781def49fe46c03e5bcb074f7c31dbde1093266128401efc83cdb958f5`. Fresh resolver diagnostics reported no errors. The native `openq4-jk2-combat-policy` and `mp_match_spectator_follow_contract.py` checks passed.

The first Raven probe lost the followed camera at restart. Q4 initially re-enters active players as spectators. The handoff now waits for target readiness before checking camera permission. The fixture asks the owner to play, completes the retry in one life and records the returning client's view before requesting play again.

| Two-client Vulkan run, 1280×720, no induced impairment | Server and client jump retry | Observer slot 1 |
|---|---:|---|
| `--foundations jk2/ffa_raven` | 1609 | Followed 0 before and after restart, jumped to free view, rejoined independently |
| `--foundations jk3/ffa2` | 1663 | Followed 0 before and after restart, jumped to free view, rejoined independently |

Both runs of `tools/tests/jkx_mp_prediction.py` rejected a wrong-case password before identity assignment, retained distinct full-length names and displayed both score rows. Logs are local under `.tmp/jkx/foundations/<arena>/0-0-0/`. Cross-map target loading order, bot replacement and live Siege waiting remain outside this two-client check.

### H24 configuration handoff

The Siege class slot selects forced appearance as well as equipment. A live matching class request does not rejoin the team. Spectator admission remains separate. Check a forced skin on both a local and remote occupant after a class change. See [H24 configuration](jkx-presentation-source-inventory.md#h24-configuration) for source review and pending live checks.

### H26 direct return from follow

Both MP ClientSpawn implementations set ps.clientNum to the spawning slot before choosing weapons. StopFollowing also restores that identity for free camera. Single-player camera handoffs have no roster slot. In JKX, [ServerSpectate](../../src/game/Player.cpp "idPlayer::ServerSpectate") calls [Spectate](../../src/game/Player.cpp "idPlayer::Spectate") before SpawnFromSpawnSpot. The D0 follow cleanup in d9c52410b cleared retained keys but a direct team free skipped the free-camera reset. When returning to play, restore the player’s own slot and clear the previous slot and spawn ID before the next snapshot. Leave the existing Q4 reliable event and bounded spectator field intact. The Academy class cleanup still runs only on entry to spectating.

Use the [H26 fixture](../../tools/tests/jkx_match_presentation.py) with and without --follow-free. Verify that client 2 follows 0, then reports only its own slot in the active HUD before reconnect. The earlier stale slot alone did not establish a stale rendered camera.

## X4 damage and corpse cleanup

Academy MP suicide has a live reinforcement guard. The original d71d53e8 Cmd_Kill_f and OpenJK G_Kill reject nonplaying clients. The command path and WantKilled both consult AllowKillCommandMP. SiegeWaitJK3MP already calls ServerSpectate with the team retained until release (88b4b9264, d9c52410b). This closes the missing producer in the D8 review. Native Kill remains the death owner. Check a queued client, the same player after wave release and intermission separately from Duel veto fixtures. This is a source reconciliation.

## X6 menu capture and conditions

Academy g_cmds refuses a spectator switch during tempSpectate. RequestTeamMP applies the existing reinforcement wait to spectator requests while preserving automatic team selection and ordinary server admission. Outcast has no Siege queue. Check both actions on the class page and spectator refusal during a pending wave. See [menu ownership](jkx-presentation-source-inventory.md#x6-menu-capture-and-conditions).

## X7 server and match setup

Reviewed Raven JK2MP 85f5846 CODE-mp/game and JK3MP d71d53e codemp/game against OpenJK codemp. No campaign or JK2MP random terrain branch. Git history d98f49238, 62124372b, ef73b9487, 2021480bd and 938df5d0f.

modes.map-rotation JK3MP. Source implemented for supported modes. Both g_bot.c G_RefreshNextMap (207/213, OpenJK 222) advance in arena order, wrap and stay on a sole map. G_GetMapTypeBits maps explicit ffa to Team, duel to Duel and Academy Power Duel. Absent type defaults to FFA, OpenJK accepts team too. UI_MapCountByGameType separately groups Team, JediMaster and Holocron under FFA in both pins. MPMapSupportsGameType now requires authored Duel on converted arena declarations, preserving stock Q4 DM inheritance. mpMapDatabaseHost::NextArena extracted from SelectArena, also invoked by idMultiplayerGame::PickMap for incompatible converted arenas, replacing cross-title random fallback. EarlierArenaMP/SameArenaRuleMP keep ordinal wrap and Saga/Siege separation. Forced mode votes and normal automatic rotation share this path, native queue, picks and operator playlists keep precedence. Check jk3/ffa2 DM-only refusal for Duel vs jk2/ffa_raven DM+Duel, no crossing titles, forced wrap and one-map stay. JK2MP shares fixes.

modes.vote-map both MP. g_cmds.c Cmd_CallVote_f validates numeric GT and preserves nextmap on explicit map change, rejects unset nextmap, quotes restart argument. OpenJK G_VoteGametype + BG_GetGametypeForString adds names, G_VoteMapRestart defaults Academy 5 and clamps 0..60. SV_MapRestart_f uses seconds after vote execution. idMultiplayerGame::CallVote_f, ServerCallVote, ExecuteVote, Run, MapRestart, Clear use existing single-value vote path for restart seconds, validated by VoteRestartSecondsMP and jkx::RestartSecondsMP. Preserve explicit zero, JK2MP absent zero, reject injection/overflow. Pending delay drops on map lifecycle or managed takeover. Packed native UI restart unchanged. VoteNextArenaMP + mpMapDatabaseHost::VoteRotation + jkx::VoteRotationMP reject implicit database fallback alone when automatic cycling disabled. Map votes do not mutate playlist cvars. Academy 4/powerduel and 3/duel use VoteDuelModeJK3MP + jkx::DuelChangeMP to recheck selector and installed destination before changing si_powerDuel and native Duel. rvDuelGameState::PowerDuel reads serverInfo. Siege token already exists. Keep partial for actual unsupported rulesets (Holocron, JediMaster, CTY, JK2MP Saga transition require mode selector/admission owners, no alias to DM/CTF/TDM). Reject invalid modes per pins rather than OpenJK FFA fallback. Verify delayed execution, duplicate rejection, nextmap off and explicit playlists, three-client 4 → 3 teams and stale admission. No wire layout changes or equivalent CS_WARMUP countdown UI added.

## X7 commands and announcements

Checked Raven JK2MP 85f5846 CODE-mp versus JK3MP d71d53e codemp and maintained OpenJK codemp. History 3e425b0d5 H20, ef73b9487 D4, 577ffa895, e6fa7b2e2. No campaign equivalent.

- modes.voice-command JK2MP source implemented. g_cmds.c Cmd_VoiceTaunt_f prefers retort, last kill, first rewarded teammate then global taunt. ArenaVoice.inl VoiceTauntJK2MP already consumes voiceRewardUntil strictly after current time. New producers idMultiplayerGame::PlayerDeath, rvClassicRules::AwardFragBonuses and AwardCapture set it for baton/rapid enemy kills, defense, assists and captures per g_combat.c:1402–1428 and g_team.c:370,444,465,720,751,761. A carrier frag alone starts an assist window, no reward. ArenaVoice.h VoiceFragRewardJK2MP/VoiceRewardUntilJK2MP keep lastKillTime zero sentinel, <3000, +2000. Player.cpp life reset and Hazard.inl pause shift both deadlines. CG_LoadVoiceChats is commented at cg_main.c:887 so no client sound/caption or acceptance event. Verify ARENA_VOICE token=praise before deadline and taunt at equality, sender with no recent victim.
- modes.voice-command JK3MP source implemented. Both Cmd_VoiceCommand_f versions whitelist names and reject temporary and ordinary spectators on team servers. RouteVoiceMP now supplies private rejection notice. ReceiveArenaVoice resolves speaker bank using snd_death and adds EV_VOICECMD_SOUND localized teammate-only PrintChatLine including sender with OpenJK colour reset. Retain teammate-only radio, spatial world channel, 1000ms radar pulse, native mute and instance filtering. Pinned cg_event.c cg_stringEdVoiceChatTable maps att_attack to VC_ATT rather than VC_ATT_POSITION. VoiceLabelJK3MP matches all 29 labels, Q3VoiceMenu.inl VoiceMenuJK3MP imports extra VC_SPOT_AIR at #str_91206042 without adding an unauthored button. Installed jk3mp_team.sndshd has 57 banks of 29 cues. Verify voice_cmd spot_air with speaker, teammate, opponent and spectator. Both pins allow commands before intermission gate, OpenJK adds CMD_NOINTERMISSION. Native indexed VCHAT unchanged.
- modes.team-leader JK2MP/JK3MP source implemented per pin. g_cmds.c SetTeam promotes Outcast humans over bots, Academy join SetLeader commented. g_main.c CheckTeamLeader chooses first human and first occupied slot on both pins, even if distinct (OpenJK makes second pass conditional). TeamLeadersMP, UpdateLeaderMP, PromoteLeaderMP and teamLeadersMP_t::Replace preserve this. CheckTeamVotesMP rechecks spawn ID and team and only executes on Outcast per g_main.c CheckTeamVote. Academy SetLeader is commented out there too unlike OpenJK. idMultiplayerGame::SetLeaderMP now sends successful leadership notice only to that team via localized chat. PublishLeaderMP uses server-owned teamLeader userinfo. Verify mixed human/bot replacement, both team ballots, nominee disconnect/reuse and opponent exclusion. Leadership notices reuse native chat.

The team ballot publishes changed nominee generation, side, deadline and counts privately. Eligibility is checked on the server and the local HUD verifies the nominee and viewer before display. Check late join, side switch, replacement and cancellation in addition to passing votes.

## X7 follow scores and rotation

Reviewed JK2MP 85f5846 CODE-mp/game and JK3MP d71d53e codemp/game against OpenJK codemp/game. These are server arena decisions only. Git history reviewed includes 62124372b, 097d2bdd1, d9c52410b, ef73b9487, 2021480bd, 88b4b9264 and fa5d17b26.

* modes.rank-refresh, both titles. g_combat.c AddScore refreshes g_main.c CalculateRanks immediately outside warmup. rvClassicRules::AwardFlagPickup, AwardFlagReturn and AwardCapture now refresh arena UpdatePlayerRanks on successful changes, capture also UpdateTeamRanks after the complete assist transaction. idMultiplayerGame::PlayerDeath refreshes team rank on teamFrag, StartVoluntarySpectate and SwitchToTeam refresh it on withdrawal. Existing rank ordering preserves ties and lone Power Duel precedence. PerfectScoreMP supplies team rank interpretation. Native positional GetRank remains for Q4, player follow and ArenaVoterMP / CheckArenaVoteMP / CheckTeamVotesMP calculate eligible actors separately including Academy duel spectators. Source covered for represented consumers. Verify same-frame objective and death ranks, tie, spectator, ballot withdrawals with bots.
* modes.scoring, both titles. g_combat.c AddScore/player_die, g_team.c pickups and assists. Current MasterCreditMP looks up the Master before jkxArenaRelic::Release, so the historical missing owner is present. D6ModeTest covers MasterFragMP (no Master excludes bystander credits). Academy Master is selectable via JKX rules despite release startup exclusion. Duel opponent credit on suicide/world, team penalty, Siege personal credit (early return commented in Raven), TDM team score and Academy g_dontPenalizeTeam via ChargeTeamExitMP remain. Outcast debits a live TDM exit. No point arithmetic changes. Preserve ScoringSuppressed operator si_warmupScoring override and native clamps. Check ArenaScoreTest, D6ModeTest and TDM exit, Master and CTF reward order in play.
* modes.team-change, both titles. g_cmds.c Cmd_Team_f, SetTeam and BroadcastTeamChange map to RequestTeamMP, CheckTeamAdmissionMP, UpdateLeaderMP, SwitchToTeam and StartVoluntarySpectate. Retained Outcast five-second gate including unchanged requests and active duel loss. Academy release has no switch timer (OpenJK re-enables it), vetoes active Duel/Power Duel manual changes and suppresses Siege announcements. SiegeWaitingJK3MP tracks desired side and next wave. Rank refresh changes above only. Check leader and vote withdrawal, repeated requests, forced switches and deferred Siege role.
* modes.team-spawn, both titles. g_client.c SpotWouldTelefrag, g_team.c SelectRandomTeamSpawnPoint, SelectCTFSpawnPoint and Outcast SelectSagaSpawnPoint. Game_local.cpp SpotWouldTelefrag now checks the fixed 30x30x64 unraised reference hull via linked BODY/CORPSE in instance, excluding self and including Academy NPCs without health filtering. Native Q4 retains its player-specific check. CollectArenaStarts and SagaFallbackMP exclude only faction markers from the Saga DM fallback because Q3Map.cpp emits arena_start even on regular starts. First/spawn, 32 candidate limit, first exhausted, Academy enabled Siege and idealclass count indexing the ordinary pool preserved. Q3Convert.cpp and Q3Map.cpp export raw start position, idPlayerStart::Spawn does not raise it. idPlayer::SelectSpawnPoint lowers only marked q3_source_entity arena starts for live players toward raw +9 -24 feet with a standing hull sweep against solid and playerclip, retaining floor clearance. Native authored Q4 starts unaffected. Check d_predictionLog JKX_CTF_START, JKX_SAGA_START, JKX_SIEGE_START for both side pools, respawns, missing Saga faction, disabled/exhausted starts, crouching/linked NPC/corpse and shallow floor. Verify resulting feet separately.

## X7 flags and objectives

Academy MP d71d53e8 and OpenJK 260c59c2 supply the Siege decisions here. Outcast MP 85f5846 has a separate Saga notice path and both campaigns keep their own breakable logic. This extends the D9 work in 121445e0d, 7d5fca981 and 99bf96141. See [arena presentation](jkx-presentation-source-inventory.md#x7-flags-and-objectives) and [qualification](jkx-sourcemap-qualification.md#x7-flags-and-objectives).

* **Brush damage and pain.** G_Damage accepts direct rockets, homing rockets and repeater alternate shots on heavy brushes but omits their splash means. Q4 shares declarations across both cases. Collide deals direct damage before Explode stops the missile and schedules radius damage. Use that phase distinction only for the affected definitions. The weapon owner must still check custom means, heavy melee and vehicle attacks. Preserve funcBBrushPain target order, raw wait units and single use. Freeze positive deadlines across match pauses. The ICARUS importer still needs arbitrary pain scripts for custom brushes. Test a script together with a pain target across pause and wait -1.
* **Item death.** SiegeItemDie prevents repeated damage before effects and target4. Native conversion imports the Desert console explosion with seven stages and its two steam choices. Q4 uses the native shake midpoint and selects a steam sample per explosion. Korriban's coffin has no death effect. Test simultaneous lethal hits and one terminal callback.
* **Item return.** SiegeItemThink and SiegeItemRespawnEffect sample the carried origin, including death before the next think. JKX converts from Q4 feet to Raven's actor origin before checking no-drop and placement. Keep the strict 20-second timeout. Fire target5 at the old location even without media and guard against removal before proceeding. Convert Korriban's drain, crystal and scepter return effects for both endpoints. Check death, disconnect, no-drop, timeout and callback removal independently. Existing converted maps need a fresh entity export for new media bindings.

## XL160 Free modes

- Both MP titles carry free, Holocron and Jedi Master selections through VOTE_GAMETYPE. Academy also accepts mode names. CallVote_f, ServerCallVote and ExecuteVote validate the installed title, DM eligibility, rotation and vote limits. NextArena filters by the active rule. MapRestart reloads even on the same map when si_jkRules changes. Neither campaign enters this chain.
- Outcast checks explicit type tokens. Academy retains the OpenJK FFA to Master map expansion with EnsureMasterSaber. No staged Academy Holocron declarations were established. Saga and CTY vote handling remain open. Arena policy fixtures passed. Check same-map restart and rotation on connected clients at qualification.

## XL180 Siege hull damage

Academy MP G_Damage and g_vehicles accept surface and terminal vehicle bursts against heavy-only Siege brushes. Keep the vehicle as the surface attacker and attribute the final burst to the world. The arena fixtures cover both and reject unrelated damage. Campaign weapon filters and Outcast MP remain independent. Check splash attribution on protected objectives live.

## XL220 Team rule votes

Following ee1b56b1f, both games distinguish ordinary Team FFA from the objective modes sharing Q4 TDM. The retained proposal checks eligible installed arenas and execution resolves eligibility again. A Team FFA vote can leave Siege or Saga. Outcast’s numeric Saga request requires an installed eligible map and its retail menu stays unavailable. Academy only removes bots on entering Siege. CTY lacks a dedicated match owner. Native policy checks passed. Exercise vote expiry and map changes with clients at qualification.

### XL250 arena mode votes

Cmd_CallVote_f and G_VoteGametype replace g_gametype as one value. A successful JKX packed vote now also clears incompatible relic and Power Duel settings. Ordinary FFA validates against the normal destination. Named selections retain only their applicable selector. Keep the existing server vote delay and wire format. Check Master to Team FFA to DM and Power Duel to Siege to Duel. CTY still needs its rules owner. D4TargetTest passed.

### XL260 Classic previews and actor dispatch

An explicit Power Duel single or double request from an eligible spectator now requests native play intent before updating role and deadlines. Respect admission lock, scoreboard and ranked follow. Check both roles against locked admission, subsequent elimination and disconnect. D5PowerTest covers the intent gate. For objective filtering see [melee damage](jkx-combat-source-inventory.md#xl260-classic-previews-and-actor-dispatch).

### XL270 Classic navigation and creature effects

Outcast CTY requires a map declaring both CTF and CTY, native CTF and the latched si_jkCTY server setting. Managed matches and arena campaigns cannot select this override. Cmd_CallVote_f requests 7 and 8 distinguish ordinary CTF and CTY. Admission, execution and rotation recheck installed map eligibility. The Academy numeric 9 request follows its FFA fallback. No new snapshot field or browser mode. Verify a queued ballot after a map change, carrier Force suppression and flag returns. Re-export Outcast map declarations and Classic team media first.

Both SP games evaluate the direct heavy gun filter separately from saber eligibility after scripted changes. G_RadiusDamage starts with radius damage. The campaign brush fixture checked AT-ST direct and splash definitions, mounted guns, ordinary turrets, panel, portable and turbo exceptions and saber damage. See [impact order](jkx-weapon-source-inventory.md#xl270-classic-navigation-and-creature-effects). Live direct fire and splash remain pending.

### XL280 Classic saves and runner effects

ClassicScoreRowsMP and CanGrabArenaItem use the timed Ysalamiri flag independently of the carried CTY objective. A carrier continues to suppress Force and receive view feedback until drop. Compare the roster and pickup before and after the timed effect expires and again after returning the flag. See [CTY presentation](jkx-presentation-source-inventory.md#xl280-classic-saves-and-runner-effects).

### XL300 Classic confirmation and campaign callbacks

UI_MapCountByGameType and Cmd_CallVote_f admit the eligible current map. Both arena titles allow that standalone reload through the Classic list and both vote handlers. Retain the stock combined-field exclusion, installed map and mode checks, and managed-match ownership. Check live execution, restart arguments and rotation preservation.

### XL320 Classic motion and shared decisions

Both g_cmds map votes preserve nextmap even when the caller names the current arena. ExecuteVote now uses the same full map session command as ExecutePackedVote under the native managed and campaign exclusions. Verify the following rotation and same-map reload with both vote forms. The native host defaults match the 10/5 cap presets. Quick Game layout remains partial.

### XL403 Campaign options and advanced host

Host setup follows Outcast inline team damage, saber and vote controls and Academy advancedcreateserver.menu. The latter uses converted blendbox and back-button art, native password and rate settings, team, lock and vote decisions. Preserve custom masks when disabling votes. Dedicated uses the native toggle. Download, ping bounds and reconnect controls need equivalent server policy. Re-export classic-controls for 6 JO and 34 JA labels and check both host paths after starting a match. Named campaign AFFECT PLAY_ROFF attaches literal tracks to props and movers in either title, rolls back failed callback dependencies and checks the active campaign before dispatch. Check pipes1 through pipes3 in artus_mine. Both MP readers distinguish operand spelling, accept a single v2 sample and split control bytes per CROFFSystem. Only Academy tries the scripts fallback. Nonmover replication and remote late joins remain open. Silent voice cues retain timed cleanup in both campaigns. Academy FLUSH still requires a live receiver.

### XL412 Classic passwords and world effects

Academy MP Q3_Play and G_RunRoff feed named brush tracks. Siege brushes admit EV_StartNamedRoff, retain authoritative completion, stop on break and replay active seeds or final pose on visibility acknowledgement. No extra snapshot bits. Check replacement, cancellation, reset and late join using a named brush fixture. No shipped arena caller confirmed.

### XL420 Multiplayer modes and event dispatch

Outcast and Academy MP use one per-life and command takeoff admission including Academy saber hops. Preserve immediate prediction, suppress local echoes and let each Academy listener choose cg_jumpSounds. Native EVENT_JUMP carries the spawn ID but no command time. Network prediction must distinguish loss from authoritative rejection before cancelling speculative voice. Check an impaired replay with a newer accepted jump.

### XL423 Classic navigation and actor fields

Academy MP CheckExitRules diagnoses time, both team limits, duel wins and ordinary kills once at the queued end. Capture and active Power Duel elimination are silent. Raven d_powerDuelPrint initializes modificationCount. OpenJK tracks changes publicly. Preserve the release behavior. Check tied and final frames. Registration and server change handling remain partial.

### XL431 Academy Mods and arena feedback

Academy MP CG_General smooths fallers and physical Siege items at half scaled time between snapshots. Snap on movers and large discontinuities, suppress an unresolved or mind-tricked carrier and seed a first-person drop at the carrier. Q4 retains authoritative bounds. Test slow motion, platform support, late owner arrival and concealment. Detached limb smoke still needs its bolt.

Release build and staged game DLL SHA-256 C60029B3533E1A746B21B59F585F45E6FDD0E37EF28A69CE55A34AE8F77E69C5. Native combat policy, RBSP, Raven text, BSE, 163 interaction checks and 169 scene checks passed. Source evidence only for gameplay until grouped Vulkan qualification.

### XL436 Classic video and character surfaces

Academy MP g_saga sends one Siege destruction cue. Its client effect graph chooses steam or steam2 independently at each of five console births over 150 ms. Preserve single-choice Korriban respawns. Probe head, impact and R5 timeout graphs use runner attenuation in all variants, including the shorter Outcast MP range. Other scheduler and ambient graphs remain under review.

Release build, 198 UI model checks, 163 interaction checks and focused native fixtures passed. Pending grouped Vulkan review of menu alignment, flares, scripted skin changes, corpse fade and Siege particle playback.

### XL437 Saber setup and actor effects

Academy MP can start a separate visual rig for a dead player and a copied listen-server body. Contact, velocity and pose selection share the body helpers. Visual AF never replaces the authoritative hull, transfers collision impulses or registers contacts. Stale, hidden, respawned and removed actors drop the visual pose. Verify both solvers and remote life changes. The ownerRagging handoff still needs outgoing-life correlation across snapshots.

Release build and staged DLL match (FF014470FF66). Passed 201 retained model checks, 163 input checks, saber sweep, combat policy, native RBSP, Raven text and BSE math fixtures. Live Vulkan qualification remains pending.

### XL440 Classic list controls and actor feedback

Changes in the shared MP player entry points only record or consume presentation history. The modes decisions retain their existing owners, save fields and wire layout. See [the command and body checks](jkx-presentation-source-inventory.md#xl440-classic-list-controls-and-actor-feedback).

Release DLL D48A79471B46 matched the staged module. Passed 169 scrollbar checks, 215 retained model checks, combat policy, saber sweep, BSE math, BSP and Raven text fixtures. Live visual, sound and impaired-network checks remain pending.

### XL441 Feeder scrolling and Outcast flight

Match and intermission policies remain unchanged. The new pilot branch requires Outcast SP. See [Outcast flight](jkx-player-source-inventory.md#xl441-feeder-scrolling-and-outcast-flight).

Release DLL B2E95702DBB1 matches the staged module. Passed 177 scrollbar and 215 retained model checks, Classic arena frame checks, combat policy, saber sweep, BSE math, BSP and Raven text fixtures. Live Vulkan, network and reload checks remain pending.

### XL442 Arena settings and actor feedback

Outcast and Academy MP LaunchSaberAttack route lunge, flip and leap through listener jump feedback. Academy adds aerial and wall launch decisions. Match jumpMoveTime to the accepted command for positive snapshot recovery. StartSpecial retains campaign playback. No wire additions. Check listener preferences, loss, replays and simultaneous attack cues. Rejected prediction and unmarked delayed hops need acceptance history. The modes rules and resource accounting retain their owners.

Release DLL B5BF76CF4321 matched the staged module. Passed 177 scrollbar and 215 retained model checks, the focused Classic layout assertions, combat policy, saber sweep, BSE math, BSP, Raven text and native Academy environment curve and waterfall fixtures. The broader UI gate stops on the existing connect.rui allowlist omission before the setup checks. Live playback and impaired replay remain pending.

### CL9 shared arena entry points

Both games reach team spawn selection, duel limit, result, reset and disconnect handling. Keep Academy vitality and Power Duel rules behind their existing checks. Saga and Siege dispatch objective groups through UseTargets. ProtectedBrush runs before the title split, with Academy NPC and user exceptions behind that split. Preserve the individual Saga and Siege mapping scopes, class registrations and cvar order. See 2021480bda, a27d7a8551, 65a6e76f66 and a252f29e70.
