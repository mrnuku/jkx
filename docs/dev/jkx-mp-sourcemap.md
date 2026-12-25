# Multiplayer sourcemap

> Archived evidence through 2026-12-13. Source locations reflect the recorded revisions. For current results see the [dashboard](jkx-sourcemap.md) and its subsystem links.

## Bot clients

The [FFA inventory](jkx-bots-source-inventory.md#ffa-decision-ownership) includes the conditional dispatcher and separates twelve additional decisions from server command execution. The initial route test predates retail item association.

See the [server bot crosswalk](jkx-bots-source-inventory.md#outcast-mp-bot-dispatch) for the Imperial Labs baseline, native navigation and missing Outcast decisions.

### Imperial Labs bot qualification, 2026-12-13

The [editable waypoint import](jkx-bots-source-inventory.md#editable-bot-trail) compiled without a leak. One bounce at surface light detail 3 baked 2,496 of 2,496 valid probes in one area. The staged dedicated server loaded the packed grid and read 214 trail points. Run `python tools/tests/jkx_mp_bots.py --q4 "<Quake 4>" --x <secondary-x>` after staging.

Anderson and Sorg joined at skill 3. In 25 seconds four accepted idle goals from trail indices 0, 114, 156 and 71 all selected index 87 at score 8, matching an independent calculation over the map. The first two approaches reduced 3D distance from 1,288.3 to 8.3 and 1,216.1 to 51.8 units respectively before the next selection or end of sampling. This measures a reachable idle goal. The bots can revisit the same destination because the [item eligibility and shortcut rules](jkx-bots-source-inventory.md#first-jk2mp-idle-destination-implementation) remain incomplete. No combat or pickup parity inferred.

## JK2 arena starts

The native `jkxQ3Convert --namespace jk2 scene` path preserves deathmatch and single-player starts separately. For world scenes with deathmatch starts it looks up the source BSP basename in the effective retail arena scripts and verifies the BSP bytes before attaching DM, Duel or Team DM metadata. [Arena and route decoding](../../src/tools/q3converter/Q3Arena.cpp) and [scene publication](../../src/tools/q3converter/Q3Convert.cpp) generate the mapDef, title, waypoint editor definition and trail at source export. The game has no PK3 or WNT dependency for this.

A fresh December 13 native export of Imperial Labs into the isolated profile reproduced the staged map's entire 214-point trail and nine player starts as text, plus identical entity provenance. The mapDef matched after replacing the comparison namespace. The playable scene, fitted lights and grid were left in place. Native tests cover invalid route data, duplicate metadata, directional flags, Force-jump annotations and mixed starts.

On December 13, 2026, Imperial Labs retained eight deathmatch starts and one single-player start. The staged two-client FFA check reached distinct authored starts. The PROC, CM, grid metadata and packed lighting hashes stayed identical. Reproduce with `python tools/tests/jkx_mp_prediction.py --q4 <base> --x <secondary-x> --clients 2 --hud ffa --hud-arena ffa_raven`. Retail pickups, movers, bots and additional modes require separate qualification.

## Classic Outcast multiplayer HUD

### Loopback evidence, December 13, 2026

The presentation comparison covers 139 retail definitions in five client files. Twenty-four now have partial presentation mappings. Several retail functions share a draw owner. This measures review coverage only.

- Run `python tools/tests/jkx_mp_prediction.py --q4 <base> --x <secondary-x> --clients 2 --hud ffa`. Repeat with `--hud duel --latency 150 --jitter 10 --drop 2`. Both use the staged Pit MP arena. Refresh an existing conversion with `python tools/jkx/stage_mp_icons.py <GameData/base> --q4 <Q4-root>` for the native Outcast HUD materials and images.
- FFA at 1280×720 showed chat from both clients, the match clock, tied standings, two live rows and local highlighting. The last local movement samples agreed with health and Force on 44 and 17 idle HUD samples respectively. The input sequence toggled Stock and returned to Classic. Stock briefly displayed an old fight announcement.
- The first late Duel join produced a spectator row. With native warmup enabled both players occupied active rows under impairment. At 125% scale the score now clears the right dial. One impaired board capture showed transient dark polygons in the scene behind the panel. Cause unresolved.
- Open checks include remote follow resources, changed ammunition, concealment, interrupted casts, pickups, deaths, match end, reconnect and team/flag play. Text ping and loss do not reproduce the retail graph. Separate team votes, award and powerup timing, center notifications and mode-specific statistics lack complete Classic paths. Holocron, Jedi Master, unimplemented powers and Academy MP remain deferred.


The Classic scoreboard reads the native ranked and unranked lists, local highlight, ping and minutes. Team grouping uses session teams and carrier labels use native flag state. The tournament bracket and retail awards remain unqualified.

Native Q4 HUD publications feed Classic clocks, score gaps, respawn, chat, vote and frag rows. Source integration is partial. No extra snapshot fields. The Release module linked before live qualification.

Player presentation is partial. JK2MP uses the shared Outcast dials, predicted Force and style, sighted player labels, holdable icons and lock feedback. Release linked with LLVM 23.1.7. Live visibility and input still require qualification.

JK2MP dispatch now bypasses the campaign gate only for Classic presentation. The viewed multiplayer actor supplies replicated Force and style. Campaign message lights, datapad and boss state stay out of multiplayer. LLVM 23 Release module linked. Live overlay qualification pending.

Source audit. The campaign gate excludes JK2MP. Outcast health, armor, ammo ticks, stance images, seven power icons, selector strips, zoom and crosshair assets already exist. Match text, status icons and scoreboard ownership require separate MP paths. Preserve native announcements, font localization and input. Check presentation independently of weapon and Force simulation.

[JK2MP function crosswalk](../../tools/jkx/jk2mp_crosswalk.txt)

See the [JK2MP semantic crosswalk](../../tools/jkx/jk2mp_crosswalk.txt) for per-function decisions, partial implementations, Q4 replacements and outstanding work. The runtime evidence below applies to the specific scenarios recorded.

## Two-client charged releases

The --charge fixture now designates only the last connected client as shooter. At 150 ms latency, 10 ms jitter and 2% loss the server and shooter matched charge starts at 22,544, 26,016 and 29,472 ms and releases on frames 1,465, 1,679 and 1,895. Remaining reserves were 294, 285 and 270. The observer logged one Bowcaster and one DEMP2 pose. Bryar uses a separate path without that pose diagnostic, leaving observer playback unverified.

## Released cut eligibility during replay

A snapshot could advance the wound deadline while the pending blade still held its original full-damage eligibility. The client now also checks the replayed sample before requesting an earlier recoil. The policy fixture replays the same command with three histories, yielding 60, 0 and 5. All five Release checks passed. The two-client 100 ms mutual run with 10 ms jitter and 2% loss matched server recoil at 21,056–21,406 ms on 13 and 12 view samples. One client first predicted 21,072 ms. This run checks ordinary contact after the change. It does not attribute earlier speculative differences to the cooldown case.

## Spectate and rejoin during gameplay

At 150 ms latency, 10 ms jitter and 2% loss, the three-client --reconnect check kept the match active throughout. Speed on slot 2 cleared on the server at 33,392 ms and on the client at 33,776 ms, ahead of the scheduled 47,496 ms expiry. Return to play started life 3 with 100 HP, 100 Force and no Speed. Reconnection started a new lifetime sequence with the same clean state. This supersedes the older one-client test for active-match coverage.

## Lightning death and fresh life

The two-client --shock-respawn fixture passed at 100 and 150 ms with 10 ms jitter and 2% packet loss. Both runs delivered 67 server hits. The victim reached 0 and -1 HP respectively. The 150 ms run initially failed because the evidence reader dropped the negative final health. Parsing signed HP recovered the terminal hit from the same logs. Server and victim resumed on life 5 with 100 HP, 100 Force and Speed off. Both clients cleared life 4 effects once and observed at least one second of life 5 without replaying the cast or shock. Q4 normally enforces 3,000 ms before respawn, longer than the 800 ms shock deadline. This covers ordinary respawn, leaving forced replacement during an active effect unverified.

## Wall flip impact qualification

The earlier positive knockdown and impact cue gaps are closed. Two clients at 100 and 150 ms with 10 ms jitter and 2% loss each started the same server-selected sample once. At 21,456 ms punch2 accompanied a knockdown, 80 HP and vertical speed 200. At 22,512 ms punch1 accompanied a standing hit. The baseline peaked at 3,125 of 4,096 bits. Both tests checked displacement and landing. Lethal and already downed impacts remain source-only. Private challenges and environmental kill credit belong to later game mode work.

## First-tick sweep qualification

Five native continuity assertions cover a snapshot seed, a later adjacent sample, an old sample, a skipped command and uninitialized history. All five Release suite checks passed. The two-client mutual fixture passed at 50, 100 and 150 ms with 10 ms jitter and 2% loss at 20,080, 20,592 and 21,632 ms. Both owners showed exact return timing at the draw boundary in 22/21, 3/3 and 4/9 samples respectively. The 100 ms crossing was on the first replayed tick on both clients. Earlier estimates can still differ before newer input arrives. This series does not guarantee exact timing for arbitrary network schedules.

## Movement before a remote strike

Late movement can begin during a torso-only windup. Previously the speculative strike held the legs until the start of the cut. Replay now permits the movement command during that windup and preserves full-body ownership. Six native boundary assertions and the five Release suite checks passed. The staged 100 ms leap used BOTH_FORCELEAP2_T__B_ at 21,280–22,747 ms on both clients and server. Two 150 ms mutual contacts at 22,336 and 21,616 ms reached the exact view clock on both owners. One owner also made a later speculative one-tick adjustment in each run. Both owners matched at 100 ms. A 50 ms repeat missed the exact slot 1 clock at 19,584 ms. A further 150 ms attempt produced two 60-point body traces at 23,536 ms instead of a server clash and cannot qualify the mutual case.

## Recoil sampling at the client view

Q4 may replay snapshots between simulation ticks. The opt-in JKX_SABER_VIEW trace reads the actual torso channel at the view overlay boundary. At 150 ms with 10 ms jitter and 2% loss, server contact at 22,080 ms required swept blades at separation 21.849. Both clients rendered a return pose at the view boundary (20 and 16 samples), but both ended up predicting 22,096 ms. Neither displayed the exact authoritative phase. This fails the unchanged timing assertion. A view sample records the animation selected at draw time, without proving that the body was visible in first person.

## Lock and shared-code regression check

On the first 100 ms tap run, four rolls declined entry. The next eligible attempts failed pose and range checks, and the fixture expired without a lock. A repeat with 10 ms jitter and 2% loss entered a live lock and both peers received the release at 38,640 ms. The predicted winner and remote owner shared BOTH_A3_T__B_ until 39,315 ms, and the other release ended at 39,740 ms. Player baseline peaked at 3,165 of 4,096 bits. Five Release suite checks passed. The isolated Classic check switched through Yavin1b, Pit2, Kejim Post and Pit with 27 fresh captures. This checks map loading and UI input after shared saber changes. It does not qualify every SP combat branch.

## Replay and clash presentation checks

The 21,360 and 21,376 ms contacts were a strike and an idle sample. The earlier test required a draw at the first point even when both were received before drawing. The shared display slot matches Raven. Eight synthetic sequences in tools/tests/jkx_mp_clash_frames.py check isolated, coalesced, stale, expired and absent draws. The repeated impaired mutual fixture passed at 50, 100 and 150 ms with 10 ms jitter and 2% loss at contacts 19,824, 20,128 and 21,120 ms respectively. The 100 ms run replayed a guard at 0.0947 before a predicted moving body sample. At 150 ms both owners visibly recoiled once for four and sixteen pose samples, then corrected at 21,456 ms with 14 ms remaining, too late for another in-window sample on the exact clock. Both confirmations arrived after expiry by 82 and 66 ms. The exact animation phase remains sensitive to late input. This series had one contact per checked window. The same-tick overwrite case has deterministic coverage only. Largest measured baseline 3,092 of 4,096 bits.

## Delayed blade interception and released recoil

At 22,336 ms a speculative body hit prevented rechecking a guard. The server guard fraction was 0.0767 against a local hip sample at 0.30. Replay now compares guard order, rebuilds wound deadlines and seeks an existing matching return without a second bind. At 100 ms one-way latency, 10 ms jitter and 2% loss the 21,552–21,902 ms mutual return had 20 and 19 visible owner samples, including eight and nine with exact corrected timing. Styles, rejection and held defense passed separately at the same impairment. Five suite checks passed. At 150 ms the 21,360 ms contact produced an owner retime from 21,376 ms after a replay interception at 0.1254 before the speculative 0.9549 body fraction. The first-flash assertion failed when a second idle event arrived before drawing. Earlier repeats include a late return and an absent remote pose at contact. Keep these timing cases open pending repeat qualification.

## Motion replay and recoil timing

The mutual fixture now correlates position snapshots and replay ticks by player lifetime under both diagnostic switches. Despite close position agreement before the deadline, both exact owner checks at 22,544 ms failed. One owner started the correct return 32 ms late and the other never started it. Confirmation arrived 130 and 114 ms after expiry. This isolates a gap between movement replay and new-frame blade samples.

## Delayed mutual approach commands

The 150 ms mutual run with server contact at 21,472 ms failed owner recoil timing on both peers. Attack input was relayed at contact and +64 ms. Both clients presented the remote strike at +80 ms. The first client logged no relayed forward input for the approach. The second received it at +304 ms. The first recoil snapshots reached presentation at +512 ms, 162 ms beyond the deadline. Both received the clash at the server point and drew it for eight and seven frames. The missing command trace does not rule out displacement data in earlier snapshots. No playback extension or assertion relaxation was applied.

## Opponent destruction of a portable sentry

The initial E-11 burst left the sentry alive. The --sentry destroy fixture uses one primary rocket from the opponent. At 100 and 150 ms one-way latency, 10 ms jitter and 2% loss, the first sentry reached −50 health after 2,032 and 1,920 ms respectively. The server removed it on the lethal frame. Both clients played one explosion and received a new spawn ID on redeployment. The 150 ms trace also verified the firing frame, one round spent, one authoritative projectile and stale model and clip cleanup. Direct E-11 impacts remain unverified.

## Personal sentry lifetime and presentation

The server already applied blast damage but clients missed the explosion. Two staged Pit clients with 10 ms jitter and 2% loss each started one effect per destroyed sentry. At 100 ms one-way latency, --sentry exhaust fired 39 times and began shutdown after 10,080 ms. Earlier expiry setups allowed fire from below the walkway. With the divider reaching the lower floor, --sentry expiry at 150 ms fired zero times and began shutdown after 60,032 ms. Both runs destroyed the first instance 2,000 ms later. Both clients observed deletion before the new spawn in the reused slot. The server removed the replacement on owner disconnect. The traces establish eventual removal, not frame-exact client deletion. Direct lethal hits and audible sound remain unverified.

## Personal sentry deployment and reconciliation

The baseline use_sentry produced no MP server request. An early test spawn fell 184 units below the opponent and a second placement had inconsistent pickup coverage. The maintained Pit fixture uses two upper walkway spawns. At 100 ms one-way latency, 10 ms jitter and 2% loss, --sentry clear delivered a single entity 46 on all peers. The replacement pickup was retained and a duplicate deployment was refused. Only the server fired. Target health reached 50 on server and victim. Both --sentry blocked requests left the pickup intact and health at 100. At 150 ms with the same jitter and loss, --sentry reject predicted success locally. The first server acknowledgement restored possession with no deployment on both clients. The retry produced one instance and seven server shots. Both health minima were 79. Both successful runs removed the entity when its owner disconnected. This supersedes the earlier unqualified placement finding. The cases exercise deathmatch inventory. Mode restrictions and complete sentry AI parity remain separate.

## Electrobinoculars and weapon changes

The original use_electrobinoculars command produced no server request. With --binoculars pickup at 150 ms one-way latency, 10 ms jitter and 2% loss, the first implementation made six local presentation changes for four transitions. A snapshot from the E-11 arrived after the local Disruptor selection. Rejecting optics from a different weapon slot prevented three stale snapshots from reopening the view on the repeat. Both client and server rejected saber use, agreed on three E-11 toggles and kept Disruptor zoom locked on the final request. Both entries reached 40 degrees. The empty run at 100 ms rejected all five requests. The separate --scope run at 100 ms matched frame 790 and cost six on both peers. Sound dispatch was tested muted. Other holdables, including personal sentry placement, need their own qualification.

## Medpac possession and consumption

Before the change the two-client Pit fixture ended at 80 HP after three use_bacta commands. Initial integration queued use behind the test waits and disconnected on an implicit sound declaration. The command now inserts the impulse immediately and the server broadcasts an explicit retail sound shader. With 100 and 150 ms one-way latency, 10 ms jitter and 2% loss, both clients acknowledged all three requests. Full health retained the pickup, rank-two Lightning left 81 or 80 HP, one use restored exactly 19 or 20 HP and the empty request changed nothing. No client granted a pickup or healed locally. Muted runs establish network delivery only, not audibility.

## Frame-by-frame held contact

At 50 ms a body hit preceded a clash by one tick, exposing an incorrect fixture assumption that both attackers were still eligible. The schedule check now accounts for confirmed wound deadlines. The rerun matched at 20064–20414 with 78 and 94 ms remaining. At 100 ms one-way latency, 10 ms jitter and 2% loss, the paired cuts traced every 16 ms from 21472 through contact at 21552. Both owners reconciled at 21872, 30 ms before expiry. The 150 ms run confirmed a clash at 21584 and both clients drew it. Exact owner recoil still failed with confirmations at 22000 and 22016, after expiry at 21934. Both were ready on the next sample. The 100 ms idle fixture delivered 13 hits for 5 each, spaced 208 ms apart (superseding the 256 ms observation). Body damage replicated 100 to 40 to 35 to -25. Both clients matched the circular tap release at 38688–39028. All five automated checks passed. The staged SP loading and HUD smoke produced 27 fresh captures across Yavin1b, Pit2, Kejim Post and Pit. This does not qualify SP saber combat.

## Recoil receipt and expiry diagnosis

The 150 ms mutual probe at 21120–21470 failed exact owner timing. Slot zero saw the ordinary return, then correction 98 ms after expiry. Slot one predicted the right response 16 ms late and received confirmation 82 ms after expiry. Both next-frame poses were ready without stale attacks. The fixture checks cleanup independently and still fails both timing assertions. At 50 and 100 ms the fresh runs instead failed the contact prerequisite. Both damaged bodies. At 100 ms the hilts passed within two units at 20384, between staggered tests at 20368 and 20416. This is a separate scheduling discrepancy.

## Lightning and planted detpacks

The --charge-guard run mounts a detpack, steps back into cone range and casts rank-three Lightning. Before correction, entity 42 lost 5 HP at 13120–13184 ms. After correction, the server excluded that visible charge at 5 HP on all 75 ticks of 13728–14928 ms. Server and client agreed on 24 Force left at 100 ms one-way latency, 10 ms jitter and 2% packet loss. Native tests cover foreign ownership and the thermal exception. Those two branches still lack live projectile evidence. The three-client regression at 150 ms still reached both victims on every tick from 33472 through 34656 ms, leaving each at 25 HP.

## Rank-three Lightning against two live targets

The Pit-derived --fanout arena adds three inward-facing spawns. At 150 ms one-way latency, 10 ms jitter and 2% packet loss, three muted staged clients saw one cast and six independent victim overlay lifecycles across the peers. Server and caster agreed on 54224–55424 ms and 24 Force left. Both targets fell from 100 to 25 HP over 75 consecutive simultaneous hits each. The largest player baseline used 3079 of 4096 bits. The two-client rank-two regression at 100 ms ended after 304 ms at 80 Force with 19 hits. Team filtering and owned projectile eligibility are separate cases.

## Lightning victim lifecycle

Two muted staged clients, 150 ms one-way delay, 10 ms jitter and 2% loss. Ranks one through three delivered 32, 20 and 67 server hits to 52, 70 and 0 HP. Caster/victim overlay frames were 42/41, 27/28 and 60/60. Each client cleared the overlay once, including after lethal damage. The fixture checks the strict refresh threshold against every hit, unique presentation frames and victim lifetime. This verifies material assignment and expiry. All five automated checks passed. The staged Classic SP input smoke produced 27 fresh captures across Yavin1b, Pit2, Kejim Post and Pit. Audibility, the separate body impact cue, mid-effect respawn, multiple victims and team filtering remain unqualified.

## Lightning caster feedback

Two muted clients at 150 ms one-way latency, 10 ms jitter and 2% loss exercised all ranks. Rank one ran for 512 ms to 67 Force with 8/7 caster/observer pulses. Rank two released after 320 ms at 79 Force with 5/4 pulses. The final rank-three run exhausted the usable reserve after 1200 ms at 24 Force. Each client requested 69 arcs across 23 pulses and the server alone recorded 67 hits. Each cast produced one accepted sound request and one light cleanup per client. Muted runs establish neither audibility nor visual quality. The final staged definition precached the Force assets, damage definition, arc effect and light material. The largest player baseline was 3047/4096 bits. All five automated checks passed. The staged Classic SP input smoke entered Yavin1b, Pit2, Kejim Post and Pit with 27 fresh captures. That check covers loading and HUD input only. Multi-target, friendly fire and victim overlays remain separate checks.

## Predicted remote attack progression

Two staged clients with 10 ms jitter and 2% loss passed mutual recoil at 50 ms one-way delay (21760–22110) and 100 ms (22016–22366). Both 100 ms corrections arrived with only 14 ms left. At 150 ms the first observed remote strikes correctly used 21968–22268 but became visible at 22096 and 22128, after server contact at 22080. Both clients drew the clash. The owner recoil check failed with confirmation at 22528 and 22544 after expiry at 22430. The check remains enabled. A separate 150 ms style cycle passed. Remote predictions for moves 6, 8 and 5 matched server intervals 22320–22620, 26848–27115 and 30304–30554, with the final fast chain left to the server. All five automated suite checks passed and the largest observed player baseline in these runs was 3055/4096 bits.

## First held cut rejection

The staged two-client --reject-saber probe held attack for 1500 ms, released and retried. At 50 ms one-way latency frame 1318 was denied during predicted windup. At 150 ms frame 1411 was denied after local prediction had advanced to strike. Both used 10 ms jitter and 2% loss. Neither owner showed another active cut after the first veto and neither peer observed the denied attack. Retry moves 21/7/28 and 23/9/30 matched the server and observing client respectively. Peak baseline was 3047/4096 bits. Five automated checks passed. The 150 ms simultaneous attack test still fails both owner timing checks and remains separate from rejection.

## Force Push and deadline releases

At 150 ms one-way latency, 10 ms jitter and 2% loss, the owner previously received release three at 36816 after its deadline of 36772. The first pressure replay counted Push one tick late and started the animation twice. After correcting impulse order the server and caster both recorded 20 energy per cast, with 80 then 60 remaining. The server and remote used 41920–42260 for the clockwise break. The owner predicted 41936–42276, matching the 16 ms offset in its reliable impulse. The losing player recovered from release six. A separate lock entered at 36112 and expired at 46112. Both clients bound BOTH_K1_S1_T_ for both fighters through 46762. The counterclockwise tap regression matched on both clients from 37280 through 37620. The largest observed baseline was 3136 of 4096 bits. Five automated checks passed.

## Tap-driven lock release under delay

The first slot-one release snapshot could arrive after its entire 340 ms animation had expired locally. A 150 ms one-way counterclockwise test then reproduced the same omission on the remote peer. With tap prediction and separate remote presentation timing, both peers selected BOTH_CCWCIRCLEBREAK once on both channels for server time 38416–38756. Confirmation reached the owner at 38816. The losing player entered knockdown through 39516 and recovered. This staged run used 10 ms jitter and 2% loss and peaked at 3128/4096 baseline bits. All five automated checks passed. This result covers tap-driven release. Simultaneous-cut recoil timing remains open.

## Lock-entry feedback

At 100 ms one-way delay, 10 ms jitter and 2% loss, the dedicated server sent two clash events and each peer received both once. The second accompanied lock entry at 32656 and produced six and seven draw calls on the two clients. The tap fixture later failed the slot one unlock check. The server released at 37312 with release four ending at 37652. The other peer observed that release. The winner did not log its own playback. The cause of the missing playback needs direct timing evidence. All five native checks passed. The staged Classic SP input smoke entered Yavin1b, Pit2, Kejim Post and Pit with 27 captures.

## Clash effect qualification

Staged two-client mutual horizontal cuts with 10 ms jitter and 2% packet loss produced matching server and client event identities and positions. For 50, 100 and 150 ms one-way delay respectively, contact times were 21504, 21328 and 21632. Client draw counts were 7/8, 7/7 and 7/7. Both logged positional block sound requests. Muted testing did not establish audibility. The full 50 ms probe passed. At 100 ms slot zero predicted the correct clip 176 ms late and the authoritative deadline was already past on receipt. At 150 ms both owner timing checks failed. Those failures remain separate from successful feedback. The largest observed mutual baseline was 3055/4096 bits.

## Clash return ownership

At 100 ms one-way delay, 10 ms jitter and 2% loss the 22272–22622 return corrected both local move 29 poses to move 26 at 22608 and 22592. This passed the owner and observer checks with very little visible recovery. At 150 ms the 21136–21486 return reached the clients at 21536 and 21552. Both stopped the speculative return but neither could show the expired recoil. A 75 ms run also missed both owner poses. Separate probes logged another contact 336 or 16 ms after the first. Its trace type needs checking. Five native checks passed. The owner assertions remain active.

## Recoil reconciliation

After the clock correction the two-client mutual guard check passed at zero added delay and at 50 ms with 10 ms jitter and 2% loss. At 100 ms with the same jitter and loss the authoritative and observed returns ran from 20112 to 20462, but local clients were in ordinary move 29 when the first move 26 snapshot arrived at 20480 and 20464. Both owner checks failed. Five native suite checks and the staged Classic SP input smoke passed, with 27 captures on Yavin1b, Pit2, Kejim Post and Pit. SP coverage here is limited to map loading and HUD input.

## Simultaneous medium cuts

Before the correction two committed horizontal cuts intercepted at 20352 ms, emitted a clash and both continued. After separating the recoil decision from parry playback, the rank-two defense probe at zero added delay observed one clash and both BOTH_R2__R_S1 returns at 17616–17966. Both owners and observers converged. At 100 ms delay, 10 ms jitter and 2% loss the same server and remote checks passed at 20368–20718 but both owners missed their return. At 50 ms one run missed blade contact. Starting forward input before strike entry produced a clash at 19584–19934. Slot zero predicted move 26 at 19712 and rejected the earlier correction at presentation time 19888. Keep both owner assertions active. Held and released guards and paired tap locks passed at 100 ms with jitter and loss. Five native checks passed.

## JK2MP aerial attacks

Before the change the strong leap and rising medium flip gave ordinary overhead cuts at 11168 and 20736 ms. With 100 ms latency, 10 ms jitter and 2% loss the staged Pit MP fixture observed a rising flip slash at 20352–22302 and a mid-cut flip stab at 20512–22446. Both reached Z 293.14 after 496 ms and returned to 192.25. The other client saw the corresponding clips. Strong leap ran from 11200 to 12667, reached Z 244.75 after 352 ms and continued off the platform to Z 8.25. Empty forward space retained the normal cut. All four passed, with a largest baseline of 3055/4096 bits. Five native suite checks passed. The staged Classic SP input smoke recorded 27 fresh captures across Yavin1b, Pit2, Kejim Post and Pit. These cases measure selection and motion, leaving aerial damage against moving targets unqualified.

## Grounded saber special movement

The initial fast crouched forward probe played BOTH_A1_T__B_. It now plays BOTH_LUNGE2_B__T_. At 100 ms latency the server and client ran it from 11088 to 11855, switching forward from 127 at 11344 to zero at 11360. Y changed from −1117.5 to −1089.7 with Z 192.25. At 150 ms all logged new-frame Y and Z samples matched during 11440–12207. Both runs used 10 ms jitter and 2% loss. The two-client crouched and fast rear probes at 100 ms matched start and end times and recorded suppressed movement throughout their active intervals. Native checks exercise the 500 ms boundary and unchanged ordinary inputs. All five JKX checks passed. The staged Classic SP input smoke entered Yavin1b, Pit2, Kejim Post and Pit, producing 27 fresh captures. This verifies map and UI operation, leaving detailed SP combat outside the smoke.

## Rear attack selection

The isolated Pit MP rear fixture reverses the two spawn angles. Earlier centered back input at 85.8 units separation started BOTH_A2_T__B_. At 100 ms latency, 10 ms jitter and 2% loss, server, attacker and observer now agreed on fast stab (20928–22262), medium back (20640–22040), strong back (20352–21752) and crouched back (20304–22304). With nobody behind, the normal Pit MP fixture used the overhead (20000–20200). These qualify clip selection and deadlines. Movement restrictions during specials require a separate check. Fixed the styles check variable that shadowed the Python time module when compiling the arena.

## Synchronized neutral styles

Pit MP initially produced move 8 on all three neutral starts. With command-seeded selection the 100 ms run picked 4, 5 and 8. At 150 ms it picked 9, 5 and 7 from commands 22128, 26160 and 30192. Command times were 16 ms earlier than move start. Both runs used 10 ms jitter and 2% loss. Server and owner matched all strike start and end times through the fast chain. The observer presented each strike with matching deadlines and style. At 100 ms held overhead contact used the recorded forward input to branch into BOTH_T2_T__BR at 21712–21979. The suite validates command selection separately from move replication.

## Ranked guards and lock follow-up

Pit MP loopback with two clients at 100 ms latency, 10 ms jitter and 2% loss. At 714347309, lock Push spent 20 three times on each peer. Timeout declined an equal-offense body block at 33552, admitted a blade clash at 33872 and both released at 44212. Disconnect admitted a body block at 32848 and the survivor regained control. Highest observed baseline in this lock set was 3136 bits.

After block clock replay, all three throw ranks passed with one outbound, return and catch per peer, a single replicated parry and 100 health. Largest observed baseline was 3530 of 4096 bits. The initial centered held run returned a right transition instead of the expected top-right. The released run missed all three active sweep samples and only parried later. Offset the attacking player left for 90 ms before the approach and hold forward through contact for the held case. Both clients then matched the server on BOTH_T2_T__TR at 22416–22583 and BOTH_R2_TR_S1 at 21712–22262. This confirms those specific inputs. The earlier neutral versus forward command at contact was not recorded. Five JKX checks passed. The staged Classic SP input smoke entered Yavin1b, Pit2, Kejim Post and Pit in that order and recorded 27 fresh captures. This checks map loading and UI transitions only.

## Body parry and blade lock admission

Corrected the previous 80% blanket roll. Enumerating all 100 ordered draw pairs per branch yielded 80 direct candidates, 20 equal-rank body candidates, 20 at +1 and 84 at +2. The +2 branch consumed 120 draws, the others 100. Reciprocal idle contact no longer suppresses a strike. All five JKX checks passed. Staged Pit MP at 100 ms latency, 10 ms jitter and 2% loss logged direct contact for clockwise, counterclockwise and overhead taps at 30864, 30480 and 30928 respectively. Both clients agreed on release pairs 3/6, 4/7 and 1/5. These runs qualify direction when entry succeeds. They cannot establish why the earlier clockwise attempt produced an overhead lock. Body trace odds and reciprocal arbitration have deterministic coverage only.

## Held contact and wound clocks

Staged Pit MP, two clients at 100 ms latency, 10 ms jitter and 2% loss. A medium cut previously dealt 100 and 55 on consecutive sweeps. With JK2MP wound clocks, two separate cuts at 22096 and 22928 dealt 60 each, taking the target from 100 to 40 to −20. An idle blade produced ten five-point contacts at 256 ms intervals, ending at 50. Both victim clients replicated the server minimum. Held, released and approach guard scenarios delivered all three, one and four defensive clips respectively. The held bounce began at 21776 and the released return at 22288. The largest observed Duel baseline used 3128 of 4096 bits. Matching JKX peers are required for the three additional trace deadlines. Counterclockwise release passed. A clockwise attempt led to an overhead lock after recoil and failed the directional assertion. Body parry versus direct clash lock odds remain under review.

## Circular lock recovery

Pit MP two-client Duel, 100 ms latency, 10 ms jitter and 2% packet loss. A 64 ms diagonal input at attack start produced opposite circular locks. Clockwise released as 3/6 and counterclockwise as 4/7, once on each peer. The losing owner and authority began BOTH_GETUP1 at 39200 and 37808 ms respectively and cleared it at 40208 and 38816 ms. Both clients showed the fall and normal recovery on torso and legs. The largest observed player baseline was 3040 of 4096 bits across these two runs. No damage occurred on lock entry. At the same impairment, overhead taps and a three-Push victory both released as 1/5. Push energy reconciled at 80, 60 and 40. The ten-second draw released as 2/2. An earlier tap run entered a circular lock. The pressure test now derives its expected result from the actual entry clips, while each diagonal test requires its specific direction.

## Held guards and command-frame recoil

Before correction a medium cut triggered the SP knockaway and the defender missed its first short parry. An intermediate owner received the 200 ms counter after it ended. Another predicted it 48 ms late because the sweep clock started when the local model appeared. The staged two-client Pit MP fixture now checks exact owner and remote move, timing, actual defender clips and return to idle. With 10 ms jitter and 2% loss, held attack at 50 ms selected BOTH_T2_T___R at 21712–21912 and release at 100 ms selected BOTH_R2_TR_S1 at 22480–23030. Both defenders presented both 150 ms parries. The thrown guard at 100 ms turned on both peers at +128 ms with 100 health. At 100 ms the unguarded target and server agreed on a lethal hit. Both clients observed the overhead Duel lock releases 1 and 5 with deadlines 39667 and 40092. The native policy fixture checks all 900 rank and draw combinations and random call counts. Different target inputs that are still in transit can produce a different speculative outcome. Circular lock losses, lower defense ranks in live play and repeated held damage remain separate qualification cases.

## Crossing targets in Pit MP

Two local clients with 10 ms jitter and 2% loss. At 150 ms latency both thrower and server turned at +128 ms on outbound contact and confirmed catch at +192. At 100 ms both turned at +512, server hit at +688 and caught at +800. Each run delivered one 30-point hit, matching energy and one outbound, return and caught presentation per peer. Stationary guard at 100 ms turned at +128 with 100 HP and a single 150 ms parry. The fixture releases both command queues together to remove a 250 ms log polling skew. A late strafe that was still stationary on the owner when the server hit remains a prediction limit. Earlier runs saw up to 144 ms turn delay even with enhanced replay. No timing assertion was relaxed.

## Moving opponent replay

Legacy replay left a crossing opponent behind the displayed throw. With 150 ms latency, 10 ms jitter and 2% loss the server turned after 176 ms and the owner after 512 ms even with blade reach prediction. Automatic JK2MP replay follows received movement commands through the native Q4 movement path. Pending direction changes remain unknowable until received. The lag compensation source contract and native fixture passed after updating their rail penetration extraction to follow the current multiplayer branch.

## Force-assisted and quick recovery

Previously a rank-three Push at frame 1457 permitted a cut at frame 1548 without a get-up. Under 100 ms latency the Force-assisted fixture recovered from 24,880 to 25,696 ms, with launch speed 300. Under 150 ms latency the quick fixture recovered from 24,992 to 25,600 ms with launch speed 200. Both used 10 ms jitter and 2% loss. Server and victim agreed on both transitions and blocked input, then accepted a later strike. Both clients and server showed the selected get-up on legs and torso. Ordinary recovery has native branch coverage. Scope interruption and recovery audio still require live checks.

## Player-assisted flip correction

The pre-fix flip at 22,384 ms left the other player standing at 100 HP. With --kick at 100 and 150 ms latency, 10 ms jitter and 2% loss, both clients and server agreed on BOTH_WALL_FLIP_BACK1 at 21,104 and 21,680 ms respectively. Each server recorded one 20-point impact, victim HP 80 and upward speed 200. No client applied a kick. Target and authority agreed on landing after displacement. The 100 ms run landed below the platform at Z 8.25 with 75 HP after falling. Both live rolls had no knockdown. Native tests cover the roll boundary and strength truncation. An earlier 50 ms run had unsolicited jumps before the approach and did not qualify. A live positive roll, punch sound, private challenges and environmental kill credit remain open.

## Reciprocal rank-two Grip

The staged --reciprocal 2 run at 100 ms and --reciprocal 1 at 150 ms, both with 10 ms jitter and 2% loss, reversed the first caster. Slot 1 led by 96 ms, then slot 0 by 80 ms. The server applied one squeeze at +3008 ms and stopped the answering Grip immediately. The initiating Grip ended at +4016 ms. Both clients displayed both holds and the correct choke. Server and owners agreed on 94/72 HP (initiator/responder), floor Z 192.25 and recovering energy. This covers two opposing casters, leaving contention for one victim by multiple casters separate.

## Natural Speed expiry and flight regeneration

Before correction Speed refunded a point at frame 1895, exactly 30,320 ms, and left the deadline in snapshots. The --expiry runs at ranks 1/2/3 used 50/100/150 ms latency, 10 ms jitter and 2% loss. Server and owner held 50 energy through the last active tick, cleared the deadline and recovered to 51 on frames 1204/1549/1884. Both recorded peak walking displacement of 3.1 units per tick under Speed and 2.6 after expiry. This covers walking, with sustained running acceleration still separate. Ranked --mobility verified 80 energy until catch and subsequent regeneration. Under the edge of Pit brush 61 at Y=-1128, rank three stopped at Z=565.75 with jump held on both peers, a rise of 373.5. The unobstructed test now walks backward for 150 ms before the jump. With the original height assertions, both peers reached 127.07/221.41/415.56 at ranks 1/2/3. No map or hull change.

## Duel forfeit during a live lock

Previously a 50-point body hit on the lock tick at 34,768 ms killed a partner at 5 HP. After the paired damage exclusion, both clients received the contest that began at 32,672 ms. With 100 ms latency, 10 ms jitter and 2% loss, client 2 reconnected during the lock. Only jk2/pit_mp loaded in the qualifying run. No stale contest crossed the restart. After Next Game, client 1 moved 49.8 units and both server and client recorded a new strike and recovery. The disconnect fixture pins map rotation after an earlier automatic stock rotation invalidated a run. This tests a fresh duel life, not same-life release.

## Empty weapon reconciliation

Initial two-client failures after the last shot included the repeater instead of the flechette on rocket exhaustion, and a server rocket against an owner flechette after the fifth mine. With one rocket left, an unaffordable guided request was silently ignored and the next attack spent the rocket. The JKX weapon state now owns the change after cooldown and considers both minimum cost and requested mode. At 100 ms latency, 10 ms jitter and 2% loss, --empty 8, 9 and 10 counted 10 rockets, 10 thermals and 5 mines. --empty 8 --last-alt kept the last rocket after nine launches. Each case had one selection request per owner and server, zero client launches, one owner and observer cue per projectile and one subsequent flechette shot costing ten bolts. Peak observed player baseline was 2951/4096 bits. Cue counts measure dispatch with audio muted. The staged SP regression entered Yavin1b, Pit2, Kejim Post and Pit in one process and completed the Classic HUD and datapad fixture with 27 captures. This checks map entry and interface operation only.

## Force Pull and server-owned pickups

The staged --disarm and --pull 3 runs used two clients at 100 ms latency, 10 ms jitter and 2% packet loss. A moving rank-three defender countered at rank two, lost the E-11 and retained 200 rounds. The server alone spawned and granted the pickup. The caster recovered to 300 and both authority and victim recorded slot 7 firing after the correction. A stationary rank-three counter retained the E-11 and both sides measured 17 units of displacement. Peak player baseline was 2951 of 4096 bits. Other tossed weapon types and delayed self-pickup have policy coverage only.

## Ranked saber flight and held jump

Before correction the rank-one server fixture threw at rank three and jumped at rank two. The staged --mobility runs used ranks 1/2/3 with 100/50/150 ms latency respectively, 10 ms jitter and 2% loss. Server and owner observed 0/1/4 outbound steering updates, 80 energy immediately after launch, return and catch, then 127.07/221.41/415.56 units of vertical travel and 30/30/45 jump expenditure. The two-client --throw-guard run at 100 ms showed one BOTH_P1_S1_BR on the defender. Server return started at 128 ms and owner return at 144 ms. The largest player baseline was 3434 of 4096 bits.

## Ranked Heal and Speed recovery

The --recovery fixture first reproduced rank-one test loadouts healing 52 to 77 and scheduling 15 seconds of Speed because those powers ignored the server rank override. The corrected two-client runs at 50/100/150 ms latency, 10 ms jitter and 2% loss healed 52→62, 49→74 and 46→96 respectively. Speed deadlines were 10/15/20 seconds. The 500 ms cancel request failed and the subsequent request succeeded without further cost. Server and owner matched at common frames 1720/1782/1844 with 45/46/45 energy after regeneration. This verifies activation and explicit cancellation, leaving natural expiry and movement speed under sustained travel separate.

## Empty detpack selection and player contact

The two-client --packs run with 150 ms latency, 10 ms jitter and 2% loss verified five server mounts, no player impact damage before detonation, switching away and back with zero ammo, one server detonation of five charges, five observer placements and one observer remote cue. Server and owner fired the automatic flechette replacement on frame 2349 with 390 left. The thrower steps clear after placement because the earlier stationary case killed both players when all five exploded. The later empty weapon checks above cover the other three explosive slots. The 100 ms rerun after the selection change also passed the five-pack test.

## Deployment reconciliation

The deployment fixture passed with one client at zero impairment and two at 100 ms latency, 10 ms jitter and 2% loss. The two-client server, owner and observer agreed on pack and mine deadlines 30008, 35112 and 36936 ms, origins and axes. Previously clients armed 256–272 ms late. Neither client mounted a charge from local collision. First visibility after attachment and moving masters still need dedicated cases.

## JK2MP thermal timing and terminal snapshots

The staged two-client deployment fixture at 100 ms latency, 10 ms jitter and 2% loss previously started the warning at 2,800 ms on a nearby impact. The corrected timed throw warned at 3,008 ms and exploded at 3,520 ms. The impact throw ended after 544 ms. Both clients observed one terminal snapshot transition per spawn ID. The largest player baseline used 2,951 of 4,096 bits. Charge mount deadlines still differed by 256–272 ms on clients.

## Explosive release and deployment

Previously the local detpack remote cue fired four times on a 90 ms press because a pre-command snapshot restored the previous deadline. One- and two-client --deploy tests at 100 ms latency, 10 ms jitter and 2% loss produced one cue for each of six actions per peer. The server alone launched five projectiles, attached a detpack and both mine types, and triggered one remote pack. Owner reserves ended at eight thermals, four packs and three mines. The observer spent no ammo. The two-client run recorded one proximity trigger on authority only. Cue logs verify dispatch, not audible output. The owner lacked one local pack attachment log, and client attachment times differed. Snapshot pose and fuse parity remain open.

## Rocket prediction and the model offset

Initially the owner and server spent four rockets on two shots during a single 1700 ms console hold. With release semantics, the owner still aimed 24 units high until GetEyePosition accounted for the smoothed render origin. At 100 ms latency, 10 ms jitter and 2% loss, two-client runs measured 320 ms (no feedback), 672 ms (feedback only) and 1648 ms (feedback and guidance). Each launched once on authority for two rockets, with a single remote pose and matching victim health. The long run verified elapsed time against both peers’ actual command frames. Console wait duration can differ from simulated time. The 11-action arsenal rerun and five native tests passed. No moving pursuit or audio claim.

## Ranged switches and projectile authority

At 100 ms latency, 10 ms jitter and 2% loss, --arsenal exercised eleven primary and alternate actions across seven weapons. Each side logged one fresh firing pose per action and the same reserves after every switch. Only the server launched projectiles, with fifteen distinct spawn IDs including five primary flechettes and two alternate grenades. The Disruptor used hitscan. The rejected E-11 press recovered 298 to 300 before retry at frame 910. This fixture covers ammunition and launches, leaving damage, target guidance and remote presentation to separate checks.

## Forced jump and fire rejection

Previously a held E-11 trigger restarted after each correction and spent the same cell four times locally. The --reject-input fixture holds fire for 950 ms and jump for another 420 ms. At 0, 100 and 150 ms, the client returned to the original floor with full Force and ammo before release, stopped firing on veto receipt and completed one jump and one server launch on retry. Impaired runs used 10 ms jitter and 2% loss. At 150 ms a second legal speculative shot preceded receipt. This qualifies the injected server refusal and pose count. It does not establish audio deduplication for every weapon.

## Secondary display loopback

The Windows fixture locates its own dedicated console by PID and places it below the two game windows using the requested secondary display X coordinate. Windows reported both clients and the dedicated console on the secondary display during a rank-one Lightning rerun at 100 ms latency, 10 ms jitter and 2% loss. Both peers agreed on the 512 ms burst, 67 Force and 52 victim HP.

## Grip and Push escape

Three impaired two-client runs (100 ms latency, 10 ms jitter, 2% loss) matched activation, 30 Force drain, recovery and 3000 ms cooldown. Rank one released at 1472 ms without lifting, leaving 96 HP. Ranks two and three ended at 4016 ms, leaving 72 and 52 HP. Server and victim peak rises were 77.23/83.28 and 16.55/16.86 units respectively. Both landed back at takeoff height. The transient height difference is still measurable. A rank-two Push interrupted Grip 416 ms into a separate run. The server applied one displacement and a 1000 ms cooldown. Five tests passed. Baseline 2948/4096 bits. Moving-target steering, disconnect during lift and simultaneous grips still need live checks.

## Lightning button release correction

The earlier 944 ms rank-two result included an erroneous 500 ms tail. WP_ForcePowersUpdate stops a released power before the next tick. With a shorter 320 ms wall-clock hold, both peers now report 256 ms of simulation, 16 authoritative hits, 83 Force and the same 1500 ms cooldown under 100 ms latency, 10 ms jitter and 2% loss. The target finished at 76 HP.

## Lightning activation, release and depletion

Two .install clients at 100 ms latency, 10 ms jitter and 2% loss agreed on start and stop ticks, energy and cooldown for all three ranks. Rank one ran 512 ms to 67 Force with 32 server hits. Rank two released early at 944 ms with 40 Force and 59 hits. Sustained ranks two and three ran 1200 ms to 24 Force and killed the target in 67 hits. The receiving client observed the final HP and caster torso pose. Only the server logged hits. Baseline 2914/4096 bits. Five JKX tests passed. Multi-target and friendly-fire gameplay, sounds and arc presentation remain unverified.

## Lock pressure and reliable impulse edges

The first Push could be consumed during rollback before dispatch. In the failing loopback trace command 1405 carried the new bit during replay. At the first fresh frame 1448, oldFlags already contained it. JKX local MP now compares consecutive fresh sequence bits independently of usercmd replay. Native coverage alternates old and new bits during replay and checks single dispatch. Multiple physical toggles between fresh commands remain unqualified.

The two-client --lock push fixture waits for a replicated lock and uses real impulses. Clean and 50 ms latency, 10 ms jitter, 2% drop runs each predicted and accepted three six-hit Pushes (80, 60, 40 Force) and both peers received matching releases 1 and 5. Largest baseline 2995/4096 bits. At 150 ms with jitter and loss --reject restored Speed energy by frame 575 after frame 553, then accepted the retry. Release build, fresh diagnostics and five JKX tests passed.

## Resisted Force throws

Two staged clients with 100 ms latency, 10 ms jitter and 2% drop passed --push 1, --pull 2 and --push 3. Each cast cost 20 once and triggered one server shove. Matching defense ranks left speed 16 and vertical boost 128, defender energy 100. Both peers measured 17 units from the pre-contact position in the expected direction. The original fixture included a spawn change. The first 400 ms Pull counter expired before display on the receiving client. Incoming hand poses now follow the received snapshot clock independently of command cooldowns. Both local torso clips were observed on rerun. Largest baseline 2914/4096 bits. Only the JKX MP extension changed, requiring matching peers.

## Mind Trick ranks

With 100 ms latency, 10 ms jitter and 2% packet loss, --trick 1, 2 and 3 each cost 20 on both peers. Deadlines were 20, 25 and 30 seconds from activation. A second input cancelled the power. The victim recorded one hide and one restore each time. Rank one originally failed on the caster. After correcting the trace origin both ends hit slot zero at fraction 0.316 and Z 260.25. The largest observed baseline used 2879 bits. Two clients exercise one viewer, with multi-slot selection checked in native policy tests.

## JK2MP paired Duel contest

The dedicated Pit MP fixture uses native Duel seats, warmup and a four-second countdown. In the 100 ms run with 10 ms jitter and 2% loss the server declined a lock at 23744 ms and began a top lock at 23808 ms. Both clients followed BF2/BF1 from frame 22 to 2. At 28176 ms the server selected the winning cut until 28851 and the loser knockdown until 29276. Both clients received the same two releases. The server alone applies velocity. A prior impaired run replicated a circle lock up to frame 27 before the timed fixture exited. The fixture now waits for each release instead of ending on the last tap.

Clean `--lock timeout` began at 20992 ms and released both players at 30992 ms. Neither gained a frame from holding attack. Both clients received release 2 until 31642 ms, with 100 HP on both sides at timeout.

## Free-for-all saber contact

The Release two-client contact fixture with 100 ms latency, 10 ms jitter and 2% loss displayed remote saber motion and both server and victim went from 100 to 74 HP. Largest observed baseline was 2,841 of 4,096 bits. The five JKX tests passed. Duel contest replication and gun stripping by Pull require separate checks.

## Replaying player contact and short guards

The earlier 50 ms guard reproduction turned the local hilt 320 ms after server contact and skipped the defender pose. RunSaberThrow now remembers the remote hull contact for the replayed command. Only the server chooses a guard or damage. At 100 ms latency, 10 ms jitter and 2% loss, both sides turned 128 ms after launch, caught at 18416 ms and agreed on 91 victim health. Two 150 ms guard runs with the same jitter and loss turned after 128 ms on server and owner. All three peers presented outbound, return and catch once. The defender sampled BOTH_P1_S1_BR once per contact and kept 100 health. Clean loopback also passed, with 144 ms locally versus 128 ms on the server and a one-tick catch difference.

The fixture compares contact timestamps and actual torso clips. The defender presents an expired guard on receipt, without extending simulation eligibility. Its presentation clock can lead the snapshot clock. Moving targets, rejected turns and intervening attack input still need separate tests.

## JK2MP thrown saber qualification

With 100 ms latency, 10 ms jitter and 2% loss, --throw logged launch at 8608 ms with 80 energy on both peers, first steering at 8672, return at 9120, catch at 9424 and readiness after 9724. The owner and server agreed on all four outbound steering ticks. The native policy fixture covers ranks 1–3, steering cadence, fast return, range, release, timeout, insufficient power, catch and rethrow delay.

At 50 ms, 10 ms jitter and 2% loss, --throw --clients 2 recorded one server contact at 18816 ms and 91 health on both server and victim after SDK protection. With --throw-guard the server bound a lower parry at 18192 and kept 100 health. Every peer recorded outbound, returning and held once per run. These checks cover state transitions. The server's 64 ms return could fit between snapshots. The last turning point and time now survive the catch for Q4 presentation interpolation. In the exposed case the owner entered return at 19152, 336 ms after server contact. Earlier client body prediction reversed the hilt twice during correction. The following correction supersedes this result for stationary targets. No world-object damage or duel-mode exceptions were qualified.

## JK2MP loopback qualification

Run [the fixture](../../tools/tests/jkx_mp_prediction.py) with the Quake 4 asset directory in `--q4` and the secondary screen origin in `--x`. Use `--compile` once after changing Pit. The isolated clients use native movement and attack probes, a loopback-only non-pure server and a fixed network impairment seed. The harness closes the processes after reading the logs. The original Pit and Pit2 maps stay intact.

| Case | Observed result | Limits |
|---|---|---|
| One client, clean | Matching jump start frame 530, apex Z 403.97 and 90 remaining Force. Speed left 45, E-11 left 297. | Single rank-two loadout |
| Two clients, 50 ms latency, 10 ms jitter and 2% loss | Client one replayed 6671 ticks, client two 3182. Matching move 8 strike windows 17488–17788 and 27312–27612 ms. Both reached 297 ammo. Client two started the jump on frame 1137, server 1138, both reached Z 413.66. | Presentation checks sample the held strike. No winner or damage-balance claim. |
| One client, 150 ms | 8433 replay ticks. Both peers recorded frame 563, apex Z 397.43, 45 Force after Speed, 297 E-11 ammo and move 8 from 18240 to 18540 ms. | No added jitter or loss |
| Push, 100 ms | One command on each peer, 80 energy remaining, target Y displacement −289.2 on server and receiving client including subsequent fall. | Direct target at rank one |
| Held contact | At 38.5 units separation, native solid boxes collapsed the wrist trace. Posed combat restored server hits. Victim and server both reached 57 health and a repeat reached 24. | Health depends on contact timing. Require a positive damage pass, remote move and matching health. The severability marker is conditional. A later lethal exchange reached zero on both peers. |
| Directional flips | Two clients at 50 ms, 10 ms jitter and 2% loss agreed on four clip starts and both channels with the server. | E-11 held |
| Saber acrobatics at the same impairment | --acrobatics back, front, left, right, runleft and runright matched clip starts, apex and minimum energy between client and server. Both runs dismounted after 464 ms. | Use --compile once for the side wall fixture and once for front. Player kick damage and knockdown remain open. |
| Style changes, two clients, 50 ms latency, 10 ms jitter and 2% loss | --styles issued _impulse59 during two swings. Server, owner and observer saw medium, strong and fast cuts in sequence. | First local strike showed two start times, 19040 and 18848. Style order passed, phase reconciliation requires a separate check. |
| Rejected Speed, 150 ms latency, 10 ms jitter and 2% loss | Client predicted 50 energy on frame 590. Server rejected its first reliable Force event on server frame 589. Client restored 100 and zero Speed by frame 615. Both accepted frame 698. | Explicit fault injection with cheats and prediction logging enabled. The two clocks advance independently. |
| Respawn, 50 ms | After Speed and a native kill command, both endpoints went from life 2 to 3 with 100 health, 100 Force and a cleared Speed deadline. | Same connection |
| Spectate and reconnect | After the native spectator cooldown the state reports showed spectating 1, 0, 0. Server slot zero connected twice and resumed play with 100 health, full Force and no Speed. | One client, clean loopback |
| SP smoke | Yavin1b, Pit2, Kejim Post and Pit loaded in that order. Classic input fixture completed with 27 captures. | Covers map startup and HUD input, not full mission or combat progression. |

One impaired run ended with 298 E-11 ammo on client two and 297 on the server. At frame 1505 a stale snapshot cleared the predicted deadline. The owner now accepts native ammo, reserves and attack deadlines against the last non-duplicated command time. With the same loss, jitter and latency settings a subsequent correction adjusted 23406 to 23422 ms. Both clients and server reached 297, with 5553 and 1766 client replay ticks. This run measured 2602 of 4096 baseline bits. The impairment seed fixes packet draws, while scheduling and spawn assignment can vary.

The style test exposed two independent acknowledgments. In the first impaired reproduction, snapshots preceding auto-ignition restarted the windup ten times. A separate two-client run showed blade travel on/off/on/off/on for a single toggle and attack. Slot selection travels as a reliable event and ignition travels with the attack command. Both must be acknowledged before overwriting local blade state. The existing sequence and processed command fields cover both without increasing the snapshot payload.

A recovery ending at 27139 ms reappeared on the owner immediately before a fast cut at 27552 ms. The local weapon initially bound the strong clip while the server selected fast. Local presentation now checks the last new frame during rollback. Remote moves use server snapshot time because applying the owner's presentation clock to observers dropped short attacks. The fixture checks the first presented style after each recovery, including changes applied by replay.

After correction, two clients at 50 ms latency, 10 ms jitter and 2% loss showed the same four cuts on server, owner and observer. Server and owner recorded one windup per style, blade on/off/on and matching primary strikes at 20560–20860, 25008–25275 and 28496–28796 ms. The fast follow-up ran from 28800 to 29050 ms. At 100 ms with the same jitter and loss, a rejected Speed recovered by client frame 554 after prediction on 536 and the retry succeeded. Peak measured baseline was 2743 of 4096 bits.

Reliable Q4 impulses can arrive on the other side of a regeneration boundary. A run showed 45 energy locally versus 44 on the server at Speed activation. The fixture compares settled energy on the latest common active frame. Exact instantaneous agreement is still open. Retain the native event timestamp policy.

The original open list included jump and shot rejection, alternate fire and charge correction, projectile and deployable counts, high-rank and sustained Force actions and gun disarms. Later entries above give the tested cases for those items. Subsequent checks above cover wall kicks against players, held defense, lock interruption and moving-target throw corrections. Circular lock losses still need live qualification. The multiplayer loadout is a fixture. Academy MP remains disabled pending weapon and Force mappings, vehicle ownership, saber configurations and staff and dual transitions.

## Pit loopback bootstrap

The staged dedicated server accepted two local clients with player_outcast_mp and Kyle's cervical lean binding. Both completed the movement probe on jk2/pit_mp. This establishes connection and spawn only. Missing Q4 teleport, raise, fall, run_jump and soft_land aliases were observed. The generated arena preserves Pit world brushes and six lights, removing campaign entities.

## Multiplayer prediction ownership

Use the existing Q4 command frame and snapshot baseline. Replay owner movement, costs and action timers. Keep hit validation, target mutation, deaths and entity creation on the server. Present each accepted command event once per player life. JK2MP is the initial target. JK3MP stays disabled. The staged checks below cover a subset of those decisions.

## Source review

OpenJK 260c59c2 supplies JK2SP, JK3SP and JK3MP. The Raven mirror at 85f5846 supplies JK2MP. The local JK2SP AI_Jedi, g_combat, g_svcmds, g_weapon and wp_saber contain diagnostics. Compare clean revisions before treating differing bodies as retail changes.

| Decision | Comparison | Current owner and status |
|---|---|---|
| Saber input | All four have PM_WeaponLightsaber. MP puts it in shared bg_saber.c for prediction and server simulation. | Player input and Jedi intent feed the JKX saber controller. Held strikes and remote pose binding have loopback coverage. Rank-three flight has loopback coverage. Duel lock progress and releases are authoritative and replicated. Private challenges remain absent. |
| Jedi and infantry dispatch | Both campaigns and Academy MP contain Jedi_Combat and NPC_BehaviorSet_Stormtrooper. Outcast MP has no same-name entry. | Keep tactical decisions distinct from campaign scripting. Academy MP NPC execution unverified. |
| Force and weapons | ForceThrow and FireWeapon exist in all four. Matching inputs do not establish matching cooldowns, damage or authority. | Speed, Push and E-11 primary have JK2MP loopback evidence. NPC coverage is SP only. |
| Mission | Academy MP contains ICARUS support. Outcast MP does not ship an ICARUS tree here. | Shared translator remains usable independently of campaign progression. MP script bindings unresolved. |
| Networking | [Prediction](jkx-network-source-inventory.md) and snapshots | Native Q4 transport with a JK2MP-specific entity payload. Both endpoints require the same JKX module. |
| Game modes | [Match rules](jkx-modes-source-inventory.md) and [bots](jkx-bots-source-inventory.md) | MP-exclusive decisions still open. |

The [inventory](jkx-sourcemap.md#subsystems) generates a local gameplay-inventory.variants.json beside the symbol index. It records source spans, text digests, ordered calls and locals, and candidate callers by spelling. Macros, duplicate static names and conditional builds require human review. Classify decisions as common, parameterized, specialized, exclusive, native or unresolved. Source similarity alone establishes no MP gameplay parity.

## Runtime boundary

The map retains its title in either mode. CampaignTitle returns unset for MP, while entity overrides and projectile inheritance use the effective title. Worldspawn suppresses converted campaign startup in network sessions. The Release combat-policy target compiles assertions for four variants, both unset cases and mixed-title inheritance. See the loopback results for the tested subset.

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

Five Release JKX native tests passed including the variant assertions. The [staged transition and mixed-actor checks](jkx-sp-sourcemap.md#unified-module-qualification-2026-12-12) exercise the SP side. No network session was run. Campaign suppression in MP has source and dispatch coverage only. Snapshot replication of title overrides, authoritative combat, prediction, mode rules, respawn and bot navigation still need multiplayer implementation or qualification.

## Imperial Labs FFA inventory

Outcast ClientSpawn selects Bryar when allowed and adds saber or baton by proficiency. Ordinary DM now starts from that loadout with 100 blaster rounds. The synthetic prediction world explicitly selects the full arsenal. The native item touch path admits health, shields, ammo, weapons, sentry, bacta and temporary Force Boon. Boon recovery is server-side and needs client reconciliation checks. At this stage portable shield and seeker use were missing. See the later deployment findings below.

## Outcast FFA roster

The dedicated server selects Outcast names from native declarations and resolves per-bot Force ranks before starting gear. Existing Q4 slot allocation and userinfo publication remain in charge. Before the roster body import the network player model came from player_outcast_mp. Source asset availability does not verify remote visual identity.

Outcast DM bot commands preserve Q4's impulse edge protocol. The dedicated server allocates slots, evaluates movement, handles respawn and submits the command. No client prediction or wire fields were added.

Outcast FFA idle choices now check native pickup visibility and the same slot and reserve mapping used on touch. Destination scoring and physical traversal are tested separately.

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

BotIsAChickenWuss and GetIdealDestination now distinguish health, melee specialization, Bryar use, weapon range and nearby saber threats. During retreat a visible target permits shield use. BotRoute checks ownership of both additional holdables, compares adjacent trail points and leaves traversal to Q4. The ten-second hold retains retreat intent. Exact waypoint persistence, map-level retreat bans and platform behavior are still open. Source and build checked separately from the six long trials.

## Ranged fire and aim requests

BotWeaponCanLead, BotAimLeading and ShouldSecondaryFire use the Raven skill threshold, velocity cap, per-weapon factors, alternate costs and charge release decisions. JK2CombatPolicyTest passed the health, distance, ammunition, charge and lock thresholds. Exact reacquisition of a lost lock, explosive obstruction checks and detpack traps remain open. The six baseline matches predate this change.

## Imperial Labs verification coverage

The game-side bot crosswalk now accounts for 180 indexed definitions. Two bounded decisions, 48 partial paths and 11 native delegations have source counterparts. Three capabilities are marked missing, one callback is inactive and 115 definitions are still open. The loopback harness checks 28 identities, 36 pickups, authored trail weights and shortcut edges. The opt-in client pose samples compare item offsets and yaw after the physics step.

## Retail bot voice selection

CG_LoadClientInfo resolves a model-specific sounds.cfg or the model name, with the corresponding generic male or female fallback per missing cue. ExportBotVoice produced 28 voice profiles, 308 shader bindings and 367 distinct WAV samples. jkxMultiplayerPlayer loads the network character profile on spawn. Quoting shader names corrected the declaration parser for hyphenated identities. The muted sessions verify declaration loading only. Audible mixing and individual cue consumers remain unverified.

## Imperial Labs FFA trials, 2026-12-13

The six runs used the staged dedicated server, the converted 214-point trail and the one-bounce maximum-detail grid. Each measured at least 18,750 server ticks. The counts cover the full server log including client join time. Impaired runs included one idle human client in play, with 15 ms jitter and 2% packet loss. Death notifications include that client's deaths. No result here establishes parity by win rate.

| Bots | Client delay | Pickups | Shots | Saber hit records | Cast records | Deaths | Chat |
|---|---:|---:|---:|---:|---:|---:|---:|
| Desann, Reelo before steering change | 100 ms | 65 | 83 | 23 | 8 | 15 | 9 |
| Desann, Reelo after steering change | 100 ms | 68 | 88 | 39 | 3 | 17 | 5 |
| Luke, Chiss | dedicated only | 44 | 22 | 14 | 12 | 6 | 4 |
| Desann, Reelo, Kyle, Chiss | dedicated only | 71 | 109 | 150 | 26 | 41 | 21 |
| Tavion, Jan, Galak, Lando | 150 ms | 84 | 272 | 181 | 22 | 49 | 12 |
| Luke, Reborn, Reelo, Krussk | dedicated only | 81 | 85 | 169 | 28 | 40 | 16 |

- The first two runs counted 263 and 64 positive jump inputs respectively. Different engagements prevent a controlled comparison. The four later runs included the directed shortcut and pickup presentation changes. The harness checked accepted shortcuts against authored edges and the remaining trail distance.
- In the first four-bot run Chiss stayed within 64 horizontal units for 10.5 seconds around frames 4785–5443. The trace shows swings, a clash, an elevation change and death at 85,376 ms. That interval includes combat. Separately, repeated searches for points 37, 87 and 170 sometimes ended after the native 12-second goal deadline. Two runs returned to trail point 80 near y=1196 while trying to reach 87 near y=990. These goals also succeeded on other attempts. Route persistence and recovery remain partial.
- The six long runs predate portable deployment, retreat and alternate fire. A later four-bot 65-second check at 100 ms logged 44 retreat choices, 23 pickups, 13 shots, 26 saber hit records and nine deaths. At frame 3057 the server accepted slot zero's alternate Bowcaster input, consuming five rounds and creating one projectile.
- Client transforms sampled 480 ms apart covered 15 types. Ten stayed fixed including all three ammo types. Four weapons and Force Boon rotated from 50.6 to 135.0 degrees. This matches the retail period of 2,048 ms. Measured blaster ammo bottom was 0.02 units above the floor. The sentry model bounds extended about eight units below the floor and instant health about three. Bounds alone do not establish mesh penetration. Client join emitted transient NULL joint warnings for weapon world models, including the pistol. Exact ownership remains unresolved.
- In the hyphenated roster check SP-597 collected a portable shield at 12,192 ms and requested it at 36,544 ms. The server created a 270 by 198 field at 37,056 ms. The initial client lacked its packaged material. After adding the declaration to the Meson package, the staged PK4 matched the source bytes and the client loaded the material in a 45-second 100 ms run. That run did not deploy another field. Deployment damage, owner passage, seeker combat, Force Boon reconciliation, audible voices and the complete roster in remote play still need qualification.

Reproduce with [the bot harness](../../tools/tests/jkx_mp_bots.py), passing the installed Q4 directory, secondary display x coordinate, bot count, names and `--seconds 300`. Add `--observe --latency 150` for the connected trial. Roster and item conversion remain in the native tool. The replay fixtures retain their explicit arsenal. Team objectives, duel rotation and Academy bot dispatch are separate work.

## Imperial Labs destination lifetime

The staged JKX module for `e63e3248a` matched the JKX build output (SHA-256 prefix `D42C244C15D4`). Discarded an earlier observation using an old mod DLL. The [bot harness](../../tools/tests/jkx_mp_bots.py) now checks the staged DLL against the JKX build and checks for the timestamped search trace. Use `--observe --bots 4 --seconds 65 --names Desann Tavion Reelo Chiss` with the normal Q4 base and secondary display arguments. The muted 1280×720 client showed 60 FPS at the harness cap and 26 lights in the observed frame.

The 4083 measured server ticks and initial join produced 15 pickup records, nine bot deaths and three shortcut requests. Checking the full trace recorded seven resumed routes and three waypoint touches. Slot 3 chose 193 → 58 → 87 at 9472 ms and resumed toward 87 from 58 at 11488 ms. Slot 2 touched 87 at 31.006 units at 12016 ms. Its next search was at 15520 ms after the 15516 ms deadline. Slot 3 touched at 52752 ms and searched at 56256 ms. No early re-selection was detected. These observations cover destination lifetime only. The 10000 ms directional rejection deadline has a native policy fixture only. Ordered traversal, general stuck recovery, hazard escape and camp behavior remain partial.

## Imperial Labs ordered traversal

A 30-second four-bot run with the connected 720p client (Desann, Tavion, Reelo, Chiss) checked 84 adjacent steps, six shortcuts, 68 route resumptions and one destination touch. Slot 1 followed 101 to 98 in reverse order, took the authored link to 89 at 28000 ms, stepped to 88 then 87, and touched at 31728 ms from 29.09 units. It proceeded to 86 during the item cooldown. The native policy checks cover both endpoints, one-way flags and the rank threshold above 64 units of rise. The map contains no annotated Force jump.

## Imperial Labs blocked-route regression

The 40-second four-bot observation on the staged JKX module recorded 151 ordered legs, ten shortcuts and 17 pickup records. One shield field spawned but no waypoint drop was recorded. This run exercises ordinary steering with visibility checks active. It cannot establish shield interception or recovery after a timeout. The native combat policy fixture covers timestamp boundaries, shield classification, sight renewal and waiting for moving platforms.

## Imperial Labs camping and obstruction checks

The 40-second four-bot observation with 100 ms simulated latency, jitter and packet loss had 127 ordered legs, six shortcuts, two destination touches and 14 pickup records. Slot 0 dropped waypoint 170 at 25968 ms after the travel deadline of 25952 ms, reacquired 172 and stepped back to 171 at 28336 ms. Slot 2 repeatedly reacquired 145 while switching between combat and travel. No camping was expected on the unchanged map.

Controlled server runs used `--bots 2 --names Reelo TK-421` and temporary waypoint flags. Both 12-second runs with `--route-fixture stand` and `--route-fixture crouch` produced two holds facing the previous point within five degrees with the matching vertical input. These runs verified entry and stance, leaving natural expiry to the policy check. In the 18-second `--route-fixture blocked` run both bots waited for an absent platform. At 11040 and 11184 ms they dropped 160 and 174, reacquired 161 and 175 respectively and continued away from the obstruction. The server entity overlay was removed. Actual hostile shield interception remains unobserved.

## Retreat continuity and camp expiry

Before the hold correction, slot 2 requested 145 to 144 twelve times from 37120 to 39392 ms. The caller recomputed the 400-unit transition even during an existing retreat and cleared it during brief occlusion. JKX now preserves the chosen retreat until the hold ends or close separation takes priority. The policy test covers both sides of 400 and a close interruption. A fresh 40-second 100 ms run with the same four names recorded 153 ordered legs, seven shortcuts, two touches and 21 pickup records. No bot repeated a directed leg in a 2500 ms window. Encounters were randomized, so this is a regression observation rather than a deterministic replay.

The 50-second crouch fixture recorded four aligned holds. Reelo left point 2 at 40560 ms after a deadline of 40549 ms. TK-421 left 161 at 45136 ms after a deadline of 45120 ms. Both resumed on the first tick strictly after expiry. This qualifies natural expiry in the isolated fixture. The original map still has no camp points.

### JK2MP waypoint jump classification

Native policy fixtures cover both neighbors, strict 128 and 64 boundaries, descent and unflagged terrain. The staged Imperial Labs jump fixture raised one endpoint 129 units and marked a shortcut 999. The server classified one exclusion and retained all 282 shortcuts over 756 frames. This checks route loading, not physical ascent.

### Imperial Labs hazard escape

The first sentry fixture put both bots beyond half range before the initial 4000 ms scan gate opened. Joining after that gate let both bots collect and deploy sentries through normal commands. At 5584 ms slot 0 reversed 114 to 113 with a 516 ms direction hold and stepped to 112 at 6160 ms. Slot 1 retained its direction at 5600 ms. The two-bot run covered 752 frames. The sentry exchanges had no suspended destination. Restoring a saved item goal and individual explosive types still need live evidence.

### Imperial Labs shield interception

The isolated server fixture placed a native unowned field across the 6 to 7 leg. The non-owner branch dropped 7 at 1040 ms and moved 6 to 5 at 1056 ms with no item destination. The first subsequent search was at 7376 ms, beyond the 6040 ms gate. This qualifies interception and reversal. A player-owned field with a second obstruction behind it remains source-reviewed only.

On the ordinary staged arena, Desann, Tavion, Reelo and Chiss ran for 2511 measured frames with a connected 720p client at 100 ms latency, 15 ms jitter and 2 percent loss. The harness counted 121 ordered legs, eight shortcuts, 106 resumed routes and six bot deaths. No field was deployed during that run. No map or lighting change was needed.

### Join-Multi input ownership

The launcher applies the newest Pit or Kejim SP keyboard and controller bindings after the normal JKX configs, without importing unbindall or profile settings. Direct Force actions and style changes use MP impulses 54 through 59. Selected Force taps use the local impulse path and held powers use the player's selection with the held Force button. The JKX module allows the gameplay camera toggle in MP.

A staged client on Imperial Labs connected to a local server with cheats disabled. Binding queries resolved Q, L, F, X, Ctrl, F6 and both lightning keys. The camera switched to third person and Force selection changed from push to pull. These observations verify binding resolution and toggles. Physical key presses, held-power timing under latency and style transitions need separate checks.

## Gameplay implications


- Local command replay, held and thrown blades, Force actions and ranged fire have working paths. Team powers, Seeing, Rage, Protect, Absorb and Drain leave missing attacks and counters even when individual actions work.
- Review neutral quadrant selection, bottom starts, strong chain limits and broken parries at MP callers. Helper differences alone cannot establish that a live duel diverges.
- The [MP test record](jkx-mp-sourcemap.md) documents prior runtime results. The [loopback harness](../../tools/tests/jkx_mp_prediction.py) covers rear and aerial attacks, locks, guards, charges and power use under impairment. A successful shot leaves hit balance open. Bryar observer playback and speculative recoil timing remain separate evidence gaps.
